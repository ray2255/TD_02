#pragma once
#include "Camera2D.h"
#include "Player.h"
#include <Novice.h>
#include <cmath>

class TrainingRoom
{
public:
	static constexpr float kFloorY = 600.0f;
	static constexpr float kSignCenterX = 480.0f;

	void LoadTextures()
	{
		background_ = Novice::LoadTexture("./Resources/Training/tutrialstage.png");
		bossBackground_ = Novice::LoadTexture("./Resources/UI/backgraund-action1.png");
		sign_ = Novice::LoadTexture("./Resources/Training/sign.png");
		pages_[0] = Novice::LoadTexture("./Resources/Training/tutrial0.png");
		pages_[1] = Novice::LoadTexture("./Resources/Training/tutrial1.png");
		pages_[2] = Novice::LoadTexture("./Resources/Training/tutrial2.png");
		pages_[3] = Novice::LoadTexture("./Resources/Training/tutrial3.png");
	}

	void Reset()
	{
		page_ = -1;
		glowFrame_ = 0;
	}

	bool CanRead(const Player& player) const
	{
		const Vector2 pos = player.GetHurtboxPosition();
		const Vector2 size = player.GetHurtboxSize();
		return std::fabs(pos.x + size.x * 0.5f - kSignCenterX) <= 135.0f &&
			std::fabs(pos.y + size.y - kFloorY) <= 100.0f;
	}

	// 読み始めたフレームと閉じたフレームも操作を看板に渡す
	bool HandleInput(Player& player, bool clicked, bool left, bool right, bool escape)
	{
		if (page_ < 0)
		{
			if (!clicked || !CanRead(player)) { return false; }
			page_ = 0;
		}
		else if (escape || (clicked && page_ == kPageCount - 1))
		{
			page_ = -1;
			player.SyncMouseAfterPause();
		}
		else if (left && page_ > 0)
		{
			--page_;
		}
		else if ((right || clicked) && page_ < kPageCount - 1)
		{
			++page_;
		}

		return true;
	}

	void UpdateGlow()
	{
		glowFrame_ = (glowFrame_ + 1) % 90;
	}

	void DrawWorld(Vector2 camera, bool showGlow,bool isBossBattle) const
	{
		// 草の上端をプレイヤーの接地位置に合わせる
		constexpr float scale = kRoomWidth / 1980.0f;
		const Vector2 bg = WorldToScreen({ 0.0f, kFloorY - 1073.0f * scale }, camera);
		
		const int texture = isBossBattle ? bossBackground_ : background_;
		const unsigned int clearColor = isBossBattle ? 0x496CE1FFu : 0x454545FFu;
		
		Novice::DrawBox(0, 0, 1920, 1080, 0.0f, clearColor, kFillModeSolid);
		Novice::DrawSprite(
			static_cast<int>(bg.x),
			static_cast<int>(bg.y),
			texture,
			scale,
			scale,
			0.0f,
			WHITE
		);
		if (isBossBattle)
		{
			return;
		}

		const Vector2 signPos = WorldToScreen({ kSignCenterX - 60.0f, kFloorY - 160.0f }, camera);
		const int x = static_cast<int>(signPos.x);
		const int y = static_cast<int>(signPos.y);
		if (showGlow && page_ < 0)
		{
			const float pulse = (1.0f + std::sin(glowFrame_ * 6.28f / 90.0f)) * 0.5f;
			const int extra = static_cast<int>(pulse * 7.0f);
			const unsigned int alpha = 32u + static_cast<unsigned int>(pulse * 36.0f);
			Novice::DrawEllipse(x + 60, y + 75, 82 + extra, 93 + extra,
				0.0f, 0xFFDA6800u | (alpha / 2u), kFillModeSolid);
			Novice::DrawEllipse(x + 60, y + 75, 72 + extra, 83 + extra,
				0.0f, 0xFFE99800u | alpha, kFillModeSolid);
		}
		Novice::DrawSprite(x, y, sign_, 1.0f, 1.0f, 0.0f, WHITE);
	}

	void DrawPage() const
	{
		if (page_ < 0) { return; }
		Novice::DrawBox(0, 0, 1920, 1080, 0.0f, 0x00000088, kFillModeSolid);
		Novice::DrawSprite(60, 240, pages_[page_], 1.0f, 1.0f, 0.0f, WHITE);
	}

private:
	int background_ = -1;
	int bossBackground_ = -1;
	int sign_ = -1;
	static constexpr int kPageCount = 4;
	int pages_[kPageCount]{ -1, -1, -1, -1 };
	int page_ = -1;
	int glowFrame_ = 0;
};
