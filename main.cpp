#include <Novice.h>
#include <Xinput.h>
#pragma comment(lib, "xinput.lib")
#include "Player.h"
#include "Enemy.h"
#include "Camera2D.h"
#include "TrainingDummy.h"
#include "GameAudio.h"
#include "CollisionManager.h"
#include <cmath>
#include <cstring>
#include "TrainingRoom.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif

const char kWindowTitle[] = "1243_銃槌";

enum class GameScene
{
	Title,
	Training,
	BossBattle,
	Victory,
	Defeat
};



constexpr float kGameWidth = 1920.0f;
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

	// 1920 × 1080 の画面で、プレイヤーから最も遠い角までの距離
	const float farX = std::fmax(std::fabs(center.x), std::fabs(1920.0f - center.x));
	const float farY = std::fmax(std::fabs(center.y), std::fabs(1080.0f - center.y));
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

constexpr int screenWidth = 1920;
constexpr int screenHeight = 1080;

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, screenWidth, screenHeight);
	Novice::SetWindowMode(kFullscreen);
	

	Player player;
	TrainingDummy trainingDummy;
	TrainingRoom trainingRoom;
	GameScene scene = GameScene::Title;
	GameAudio::Load();
	GameAudio::PlayBgm(GameAudio::title, 0.35f);
	GameScene musicScene = scene;
	Vector2 camera = { 0.0f, kGroundCameraY };
	Vector2 viewCamera = camera;
	// Enemy生成
	Enemy enemy;

	
	const Vector2 dummyStart = { 800.0f, 440.0f };
	bool isTrainingDummyActive = false;
	bool isRunning = true;

	bool isPaused = false;
	bool showDebug = false;

	constexpr int kSlowMotionFrame = 300;
	constexpr int kWorldStep = 4;
	int slowMotionLeft = 0;
	int dummyRespawnTimer = 0;

	// キー入力結果を受け取る箱
	char keys[256] = {};
	char preKeys[256] = {};

	// 画像はゲーム起動時に1回だけ読み込む
	player.LoadTextures();
	trainingRoom.LoadTextures();

	// タイトルとポーズメニューの画像
	const int titleBackground = Novice::LoadTexture("./Resources/UI/gunmerTitle.png");
	const int titleLogo = Novice::LoadTexture("./Resources/UI/gunmer.png");
	const int pauseBackground = Novice::LoadTexture("./Resources/UI/menuScreen.png");
	const int startPlayTexture = Novice::LoadTexture("./Resources/UI/startplay.png");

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

	// ゲームオーバー画面の画像
	const int gameOverTexture =
		Novice::LoadTexture("./Resources/UI/GameOver1.png");

	const int victoryTexture = Novice::LoadTexture("./Resources/UI/victoryscreen0.png");

	const int retryTextures[2] = {
		Novice::LoadTexture("./Resources/UI/retry0.png"),
		Novice::LoadTexture("./Resources/UI/retry1.png")
	};

	bool wasMenuMouseDown = false;
	WORD previousPadButtons = 0;
	int menuIndex = 0;
	int prevMenuMouseX = 0;
	int prevMenuMouseY = 0;


	// タイトルから開始するときと、リトライするときに使う
	auto startStage = [&](GameScene nextScene)
		{
			player.Initialize();
			if (nextScene == GameScene::BossBattle)
			{
				enemy.Initialize();
			}
			isPaused = false;
			camera = { 0.0f, kGroundCameraY };
			viewCamera = camera;
			trainingDummy.Initialize(dummyStart);
			slowMotionLeft = 0;
			isTrainingDummyActive = (nextScene == GameScene::Training);
			trainingRoom.Reset();
			scene = nextScene;
		};

	
	int titleGlowFrame = 0;

	// ウィンドウの×ボタンが押されるまでループ
	while (isRunning && Novice::ProcessMessage() == 0)
	{
		// フレームの開始
		Novice::BeginFrame();

		// キー入力を受け取る
		std::memcpy(preKeys, keys, sizeof(keys));
		Novice::GetHitKeyStateAll(keys);
		// プレイ中にF5を押した瞬間だけ表示を切り替える
		if ((scene == GameScene::Training || scene == GameScene::BossBattle) &&
			keys[DIK_F5] && !preKeys[DIK_F5])
		{
			showDebug = !showDebug;
		}

		///
		/// ↓更新処理ここから
		/// 
		//コントローラを取得する
		XINPUT_STATE state{};
		const bool padConnected = XInputGetState(0, &state) == ERROR_SUCCESS;
		const WORD padButtons = padConnected ? state.Gamepad.wButtons : 0;

		// 今のフレームで新しく押されたボタンだけを取り出す
		const WORD pressedButtons =static_cast<WORD>(padButtons & ~previousPadButtons);

		previousPadButtons = padButtons;
		// メニュー用のマウス入力

		int menuMouseX = 0;
		int menuMouseY = 0;
		const bool mouseMoved = (menuMouseX != prevMenuMouseX) || (menuMouseY != prevMenuMouseY);
		Novice::GetMousePosition(&menuMouseX, &menuMouseY);

		const bool menuMouseDown = Novice::IsPressMouse(0) != 0;
		const bool menuClicked = menuMouseDown && !wasMenuMouseDown;
		wasMenuMouseDown = menuMouseDown;

		const bool enterPressed =
			(keys[DIK_RETURN] && !preKeys[DIK_RETURN]) ||
			(pressedButtons & XINPUT_GAMEPAD_A) != 0;

		const bool escapePressed =
			(keys[DIK_ESCAPE] && !preKeys[DIK_ESCAPE]) ||
			(pressedButtons & XINPUT_GAMEPAD_START) != 0;

		const bool retryPressed =
			(keys[DIK_R] && !preKeys[DIK_R]) ||
			(pressedButtons & XINPUT_GAMEPAD_X) != 0;

		const bool menuUpPressed =
			(keys[DIK_UP] && !preKeys[DIK_UP]) ||
			(pressedButtons & XINPUT_GAMEPAD_DPAD_UP) != 0;

		const bool menuDownPressed =
			(keys[DIK_DOWN] && !preKeys[DIK_DOWN]) ||
			(pressedButtons & XINPUT_GAMEPAD_DPAD_DOWN) != 0;

		// 元画像は1280×200、表示サイズは384×60
		constexpr int buttonW = 384;
		constexpr int buttonH = 60;
		constexpr int buttonX = (screenWidth - buttonW) / 2;

		auto drawMenuButton = [&](int index, int y, const int(&textures)[2]) -> bool
			{
				const bool hovered =
					menuMouseX >= buttonX && menuMouseX < buttonX + buttonW &&
					menuMouseY >= y && menuMouseY < y + buttonH;

				if (hovered && mouseMoved)
				{
					menuIndex = index;
				}

				const bool selected = (menuIndex == index);

				
				const int texture = textures[selected ? 1 : 0];
				Novice::DrawSprite(buttonX, y, texture, 0.30f, 0.30f, 0.0f, WHITE);

				
				return (hovered && menuClicked) || (selected && enterPressed);
			};

		
		//title中なら
		if (scene == GameScene::Title)
		{
			// 背景を画面全体に描画し、中央にロゴを重ねる
			Novice::DrawSprite(-30, 0, titleBackground, 1.0f, 1.0f, 0.0f, WHITE);
			Novice::DrawSprite(556, 23, titleLogo, 0.75f, 0.75f, 0.0f, WHITE);
			// 開始案内をゆっくり明滅させる
			constexpr int kGlowPeriod = 120;
			const float angle = 6.2831853f * static_cast<float>(titleGlowFrame) / kGlowPeriod;
			const float brightness = (1.0f + std::cos(angle)) * 0.5f;

			const unsigned int alpha = static_cast<unsigned int>(80.0f + 175.0f * brightness);
			const unsigned int color = 0xFFFFFF00u | alpha;

			Novice::DrawSprite(640, 850, startPlayTexture, 0.5f, 0.5f, 0.0f, color);

			titleGlowFrame = (titleGlowFrame + 1) % kGlowPeriod;

			bool anyKeyPressed = (pressedButtons & XINPUT_GAMEPAD_A) != 0;

			for (int i = 0; i < 256; ++i)
			{
				if (keys[i] && !preKeys[i])
				{
					anyKeyPressed = true;
					break;
				}
			}

			if (anyKeyPressed)
			{
				Novice::PlayAudio(GameAudio::start, 0, 0.45f);
				startStage(GameScene::Training);
			}
		}
		else if (scene == GameScene::Defeat)
		{
			Novice::DrawSprite(-30, 0, gameOverTexture, 1.0f, 1.0f, 0.0f, WHITE);

			if (menuUpPressed || menuDownPressed)
			{
				menuIndex = (menuIndex + 1) % 2;
			}
			const bool retryClicked = drawMenuButton(0, 540, retryTextures);
			const bool titleClicked = drawMenuButton(1, 650, backTitleTextures);

			if (retryClicked || retryPressed)
			{
				startStage(GameScene::BossBattle);
				player.SyncMouseAfterPause();
			}
			else if (titleClicked || enterPressed || escapePressed)
			{
				scene = GameScene::Title;
			}
		}
		else if (scene == GameScene::Victory)
		{
			// 勝利画面の背景を中央に表示する
			Novice::DrawSprite(-30, 0, victoryTexture, 1.0f, 1.0f, 0.0f, WHITE);

			if (menuUpPressed || menuDownPressed)
			{
				menuIndex = (menuIndex + 1) % 2;
			}
			const bool retryClicked = drawMenuButton(0, 540, retryTextures);
			const bool titleClicked = drawMenuButton(1, 650, backTitleTextures);

			if (retryClicked || retryPressed)
			{
				startStage(GameScene::BossBattle);
				player.SyncMouseAfterPause();
			}
			else if (titleClicked || escapePressed)
			{
				scene = GameScene::Title;
			}
		}
		else
		{
			// 看板の入力をプレイヤーの攻撃より先に処理する
			bool signClicked = menuClicked;

#ifdef  USE_IMGUI
			if (showDebug&&ImGui::GetIO().WantCaptureMouse)
			{
				signClicked = false;
			}
#endif 
			const bool padA = (pressedButtons & XINPUT_GAMEPAD_A) != 0;
			const bool padB = (pressedButtons & XINPUT_GAMEPAD_B) != 0;
			const bool dpadLeft = (pressedButtons & XINPUT_GAMEPAD_DPAD_LEFT) != 0;
			const bool dpadRight = (pressedButtons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0;

			const bool signHandled = !isPaused &&
				scene == GameScene::Training &&
				trainingRoom.HandleInput(
					player,
					signClicked || padA,
					(keys[DIK_LEFT] && !preKeys[DIK_LEFT]) || dpadLeft,
					(keys[DIK_RIGHT] && !preKeys[DIK_RIGHT]) || dpadRight,
					escapePressed || padB || padA
				);
			if (escapePressed && !signHandled)
			{
				isPaused = !isPaused;

				if (isPaused)
				{
					menuIndex = 0;
				}
				else
				{
					player.SyncMouseAfterPause();
				}
			}

			const bool updateGame = !isPaused && !signHandled;


			if (updateGame)
			{
				if (scene == GameScene::Training)
				{
					trainingRoom.UpdateGlow();
				}

				if (showDebug)
				{
					player.DebugGui();
				}

#ifdef USE_IMGUI
				if (showDebug && scene == GameScene::Training)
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

				viewCamera = camera;
				if (scene == GameScene::BossBattle)
				{
					const Vector2 shake = enemy.GetWallShakeOffset();
					viewCamera.x += shake.x;
					viewCamera.y += shake.y;
				}

				player.Update(keys, preKeys, worldSpeed, updateWorld, viewCamera);
				////////////////////////////////////////////////////////////////////
				if (scene == GameScene::BossBattle)
				{
					if (updateWorld)
					{
						enemy.Update(player.GetCenter());
					}

					CollisionManager::CheckPlayerAndBoss(player, enemy);
				}
				// ダミーの当たり判定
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
					// アーマーも体力もなくなったらカウント開始
					if (trainingDummy.IsArmorBreak() && trainingDummy.IsDead())
					{
						if (updateWorld)
						{
							++dummyRespawnTimer;
							if (dummyRespawnTimer >= 60) // 60フレーム（1秒）後に復活
							{
								trainingDummy.Initialize(dummyStart);
								dummyRespawnTimer = 0;
							}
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

			const bool isBossBattle = (scene == GameScene::BossBattle);
			const bool showSignGlow = scene == GameScene::Training && !isPaused && trainingRoom.CanRead(player);

			trainingRoom.DrawWorld(viewCamera, showSignGlow, isBossBattle);

			if (isTrainingDummyActive)
			{
				trainingDummy.Draw(viewCamera);
			}
			if (scene == GameScene::BossBattle)
			{
				enemy.Draw(viewCamera, showDebug);
			}
			player.Draw(viewCamera, showDebug);
			const int groundScreenY = static_cast<int>(600.0f - viewCamera.y);

			if (showDebug)
			{
				Novice::DrawLine(0, groundScreenY, 1920, groundScreenY, 0xFFFFFFFF);
			}
			
			DrawSlowMotionCircle(
				WorldToScreen(player.GetCenter(), viewCamera),
				slowMotionLeft,
				kSlowMotionFrame
			);

			player.DrawHUD();

			if (scene==GameScene::Training)
			{
				trainingRoom.DrawPage();
			}
			if (updateGame && slowMotionLeft > 0)
			{
				--slowMotionLeft;
			}

			/*if (slowMotionLeft > 0)
			{
				Novice::ScreenPrintf(20, 80, "Slow motion: %d", slowMotionLeft);
				--slowMotionLeft;
			}*/

			// 勝敗判定はボス戦だけ
			const float playerRight =
				player.GetHurtboxPosition().x + player.GetHurtboxSize().x;

			if (scene == GameScene::Training && updateGame&&playerRight >= kRoomWidth)
			{
				// 訓練場の右端に到達したらボス戦へ進む
				startStage(GameScene::BossBattle);
			}
			else if (scene == GameScene::BossBattle && player.IsDeathFinished())
			{
				menuIndex = 0;
				scene = GameScene::Defeat;
			}
			else if (scene == GameScene::BossBattle && !player.IsDead()&& enemy.IsDeathFinished())
			{
				menuIndex = 0;
				scene = GameScene::Victory;
			}
			else if (isPaused)
			{
				Novice::DrawSprite(-30, 0, pauseBackground, 1.0f, 1.0f, 0.0f, WHITE);
				if (menuUpPressed)
				{
					menuIndex = (menuIndex + 2) % 3;
				}
				if (menuDownPressed)
				{
					menuIndex = (menuIndex + 1) % 3;
				}

				const bool resumeClicked = drawMenuButton(0, 390, resumeTextures);
				const bool titleClicked = drawMenuButton(1, 500, backTitleTextures);
				const bool exitClicked = drawMenuButton(2, 610, exitTextures);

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
		if (scene != musicScene)
		{
			switch (scene)
			{
			case GameScene::Title:
				GameAudio::PlayBgm(GameAudio::title, 0.35f);
				break;

			case GameScene::BossBattle:
				GameAudio::PlayBgm(GameAudio::dragon, 0.35f);
				break;

			case GameScene::Defeat:
				GameAudio::PlayBgm(GameAudio::defeat, 0.30f);
				break;

			case GameScene::Training:
				GameAudio::PlayBgm(GameAudio::trainingBgm, 0.3f);
				break;

			case GameScene::Victory:
				GameAudio::PlayBgm(GameAudio::victory, 0.35f);
				break;
			}

			musicScene = scene;
		}



		// フレームの終了
		Novice::EndFrame();
	}

	// ライブラリの終了
	Novice::Finalize();

	return 0;
}