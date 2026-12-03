#include <Novice.h>
#include "Player.h"
#include "Enemy.h"
#include "Camera2D.h"
#include "TrainingDummy.h"
#include "Enemy.h"
#include <cmath>
#include <cstring>
#ifdef USE_IMGUI
#include <imgui.h>
#endif

const char kWindowTitle[] = "LC1C_07_クギヤマ_ソラ_タイトル";

enum class GameScene
{
	Title,
	Training,
	BossBattle,
	Victory,
	Defeat
};

const int screenWidth = 1980;
const int screenHeight = 1080;

constexpr float kGameWidth = 1980.0f;
constexpr float kGameHeight = 1080.0f;


//スローモーションの視覚効果
void DrawSlowMotionCircle(Vector2 center, int framesLeft, int totalFrames)
{
	if (framesLeft <= 0)
	{
		return;
	}

	constexpr int kExpandFrames = 15;
	constexpr int kShrinkFrames = 15;

	const int elapsed = totalFrames - framesLeft;
	float radiusRate = 1.0f;

	if (elapsed < kExpandFrames)
	{
		// 広がる：0 → 1
		radiusRate = static_cast<float>(elapsed) / (kExpandFrames - 1);
	}
	else if (framesLeft <= kShrinkFrames)
	{
		// プレイヤーの位置に戻る：1 → 0
		radiusRate = static_cast<float>(framesLeft - 1) / (kShrinkFrames - 1);
	}

	// 円の広がり始めと止まり際を滑らかにする
	radiusRate = radiusRate * radiusRate * (3.0f - 2.0f * radiusRate);

	// 1280 × 720 の画面で、プレイヤーから最も遠い角までの距離
	const float farX = std::fmax(std::fabs(center.x), std::fabs(kGameWidth - center.x));
	const float farY = std::fmax(std::fabs(center.y), std::fabs(kGameHeight - center.y));
	const float maxRadius = std::sqrt(farX * farX + farY * farY) + 2.0f;

	const int radius = static_cast<int>(maxRadius * radiusRate);
	if (radius > 0)
	{
		Novice::DrawEllipse(
			static_cast<int>(center.x),
			static_cast<int>(center.y),
			radius, radius,
			0.0f, 0x00000066, kFillModeSolid
		);
	}
}

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, screenWidth, screenHeight);
	Novice::SetWindowMode(kFullscreen);
	

	Player player;
	TrainingDummy trainingDummy;
	GameScene scene = GameScene::Title;
	Vector2 camera = { 0.0f, 0.0f };
	// Enemy生成
	Enemy enemy;

	
	const Vector2 dummyStart = { 800.0f, 440.0f };
	bool isTrainingDummyActive = false;
	bool isRunning = true;

	bool isPaused = false;

	constexpr int kSlowMotionFrame = 300;
	constexpr int kWorldStep = 4;
	int slowMotionLeft = 0;

	// キー入力結果を受け取る箱
	char keys[256] = {};
	char preKeys[256] = {};

	// 画像はゲーム起動時に1回だけ読み込む
	player.LoadTextures();

	// タイトルとポーズメニューの画像
	const int titleBackground = Novice::LoadTexture("./Resources/UI/gunmerTitle.png");
	const int titleLogo = Novice::LoadTexture("./Resources/UI/gunmer.png");
	const int pauseBackground = Novice::LoadTexture("./Resources/UI/menuScreen.png");

	const int resumeTextures[2] = {
		Novice::LoadTexture("./Resources/UI/restart0.png"),
		Novice::LoadTexture("./Resources/UI/restart1.png")
	};
	const int backTitleTextures[2] = {
		Novice::LoadTexture("./Resources/UI/backTitle0.png"),
		Novice::LoadTexture("./Resources/UI/backTitle1.png")
	};
	const int exitTextures[2] = {
		Novice::LoadTexture("./Resources/UI/endgame0.png"),
		Novice::LoadTexture("./Resources/UI/endgame1.png")
	};

	bool wasMenuMouseDown = false;

	// タイトルから開始するときと、リトライするときに使う
	auto startStage = [&](GameScene nextScene)
		{
			player.Initialize();
			enemy.Initialize();
			isPaused = false;
			camera = { 0.0f, 0.0f };
			trainingDummy.Initialize(dummyStart);
			slowMotionLeft = 0;
			isTrainingDummyActive = (nextScene == GameScene::BossBattle);
			scene = nextScene;
		};

	


	// ウィンドウの×ボタンが押されるまでループ
	while (isRunning && Novice::ProcessMessage() == 0)
	{
		// フレームの開始
		Novice::BeginFrame();

		// キー入力を受け取る
		std::memcpy(preKeys, keys, sizeof(keys));
		Novice::GetHitKeyStateAll(keys);

		///
		/// ↓更新処理ここから
		/// 

		// メニュー用のマウス入力
		int menuMouseX = 0;
		int menuMouseY = 0;
		Novice::GetMousePosition(&menuMouseX, &menuMouseY);

		const bool menuMouseDown = Novice::IsPressMouse(0) != 0;
		const bool menuClicked = menuMouseDown && !wasMenuMouseDown;
		wasMenuMouseDown = menuMouseDown;


		const bool enterPressed = keys[DIK_RETURN] && !preKeys[DIK_RETURN];
		const bool escapePressed = keys[DIK_ESCAPE] && !preKeys[DIK_ESCAPE];
		const bool bossPressed = keys[DIK_B] && !preKeys[DIK_B];
		const bool retryPressed = keys[DIK_R] && !preKeys[DIK_R];

		if (scene == GameScene::Title)
		{
			// 背景を画面全体に描画し、中央にロゴを重ねる
			Novice::DrawSprite(0, 0,
				titleBackground,
				1.0f,1.0f,
				0.0f, WHITE);

			Novice::DrawSprite(371, 15, titleLogo,
				0.5f, 0.5f, 0.0f, WHITE);

			if (enterPressed)
			{
				startStage(GameScene::Training);
			}
			else if (bossPressed)
			{
				startStage(GameScene::BossBattle);
			}
			else if (escapePressed)
			{
				isRunning = false;
			}
		}
		else if (scene == GameScene::Victory || scene == GameScene::Defeat)
		{
			const bool won = (scene == GameScene::Victory);
			const unsigned int background = won ? 0x16382CFF : 0x381B24FF;

			Novice::DrawBox(0, 0, screenWidth, screenHeight, 0.0f, background, kFillModeSolid);
			Novice::ScreenPrintf(570, 270, won ? "VICTORY!" : "GAME OVER");
			Novice::ScreenPrintf(510, 350, "R     : Retry");
			Novice::ScreenPrintf(510, 380, "ENTER : Back to Title");

			if (retryPressed)
			{
				startStage(GameScene::BossBattle);
			}
			else if (enterPressed || escapePressed)
			{
				scene = GameScene::Title;
			}
		}
		else
		{
			// Training と BossBattle で共通のプレイヤー処理
			if (escapePressed)
			{
				isPaused = !isPaused;

				if (!isPaused)
				{
					player.SyncMouseAfterPause();
				}
			}

			if (!isPaused)
			{
				player.DebugGui();

#ifdef USE_IMGUI
				if (scene == GameScene::Training)
				{
					ImGui::Begin("Training Dummy Debug");

					if (!isTrainingDummyActive)
					{
						if (ImGui::Button("Spawn Dummy"))
						{
							trainingDummy.Initialize(dummyStart);
							isTrainingDummyActive = true;
						}
					}
					else
					{
						if (ImGui::Button("Reset Dummy"))
						{
							trainingDummy.Initialize(dummyStart);
						}

						if (ImGui::Button("Delete Dummy"))
						{
							isTrainingDummyActive = false;
						}
					}

					ImGui::Text("Active: %s", isTrainingDummyActive ? "Yes" : "No");
					ImGui::End();
				}
#endif

				// ジャスト回避とスローモーション
				if (player.ConsumePerfectDodge())
				{
					slowMotionLeft = kSlowMotionFrame;
				}

				const bool isSlowMotion = slowMotionLeft > 0;
				const float worldSpeed =
					isSlowMotion ? 1.0f / static_cast<float>(kWorldStep) : 1.0f;
				const bool updateWorld =
					!isSlowMotion || (kSlowMotionFrame - slowMotionLeft) % kWorldStep == 0;

				UpdateCamera(camera, player.GetCenter());
				player.Update(keys, preKeys, worldSpeed, updateWorld, camera);
				////////////////////////////////////////////////////////////////////
				if (scene == GameScene::Training && updateWorld)
				{
					enemy.Update();
				}
				// 当たり判定
				if (isTrainingDummyActive)
				{
					if (updateWorld)
					{
						trainingDummy.Update();
					}

					const Vector2 targetPos = trainingDummy.GetPosition();
					const Vector2 targetSize = trainingDummy.GetSize();

					if (player.CheckHammerHit(targetPos, targetSize))
					{
						if (trainingDummy.IsArmorBreak())
						{
							if (trainingDummy.DamageBody(player.GetHammerDamage(3)))
							{
								player.HealFromHammerHit();
							}
						}
						else
						{
							trainingDummy.DamageArmor(player.GetHammerDamage(10));
						}
					}

					if (player.CheckBulletHit(targetPos, targetSize))
					{
						if (trainingDummy.IsArmorBreak())
						{
							trainingDummy.DamageBody(25);
						}
						else
						{
							trainingDummy.DamageArmor(3);
						}
					}
				}

			}
			///
			/// ↑更新処理ここまで
			///

			///
			/// ↓描画処理ここから
			///

			if (isTrainingDummyActive)
			{
				trainingDummy.Draw(camera);
			}
			if (scene == GameScene::Training)
			{
				enemy.Draw();
			}
			player.Draw(camera);
			const int groundScreenY = static_cast<int>(600.0f - camera.y);
			Novice::DrawLine(0, groundScreenY, screenWidth, groundScreenY, 0xFFFFFFFF);
			DrawSlowMotionCircle(
				WorldToScreen(player.GetCenter(), camera),
				slowMotionLeft,
				kSlowMotionFrame
			);
			player.DrawHUD();
			if (!isPaused&&slowMotionLeft>0)
			{
				--slowMotionLeft;
			}
			/*if (slowMotionLeft > 0)
			{
				Novice::ScreenPrintf(20, 80, "Slow motion: %d", slowMotionLeft);
				--slowMotionLeft;
			}*/

			// 勝敗判定はボス戦だけ
			if (scene == GameScene::BossBattle && player.IsDead())
			{
				scene = GameScene::Defeat;
			}
			else if (scene == GameScene::BossBattle && trainingDummy.IsDefeated())
			{
				scene = GameScene::Victory;
			}
			else if (isPaused)
			{
				Novice::DrawSprite(0, 0, 
					pauseBackground,
					1.0f,1.0f,
					0.0f, WHITE);

				// 元画像は1280×200、表示サイズは384×60
				constexpr int buttonX = 448;
				constexpr int buttonW = 384;
				constexpr int buttonH = 60;

				auto drawMenuButton = [&](int y, const int(&textures)[2]) -> bool
					{
						const bool hovered =
							menuMouseX >= buttonX && menuMouseX < buttonX + buttonW &&
							menuMouseY >= y && menuMouseY < y + buttonH;

						const int texture = textures[hovered ? 1 : 0];
						Novice::DrawSprite(buttonX, y, texture, 0.30f, 0.30f, 0.0f, WHITE);

						return hovered && menuClicked;
					};

				const bool resumeClicked = drawMenuButton(260, resumeTextures);
				const bool titleClicked = drawMenuButton(350, backTitleTextures);
				const bool exitClicked = drawMenuButton(440, exitTextures);

				if (resumeClicked)
				{
					player.SyncMouseAfterPause();
					isPaused = false;
				}
				else if (titleClicked)
				{
					isPaused = false;
					scene = GameScene::Title;
				}
				else if (exitClicked)
				{
					isRunning = false;
				}
			}
		}
		///
		/// ↑描画処理ここまで
		/// 


		// フレームの終了
		Novice::EndFrame();
	}

	// ライブラリの終了
	Novice::Finalize();

	return 0;
}