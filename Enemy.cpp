#include "Enemy.h"
#include "Cooldown.h"
#include "Camera2D.h"
#include "GameAudio.h"
#include "DrawPart.h"
#include <random>
#include <string>
#include <cmath>
#include <Novice.h>
#define _USE_MATH_DEFINES
#include <math.h>

void Enemy::Initialize() {
	// 初期化処理
	worldPosition_ = { 440.0f, 244.0f };
	localPosition_ = { 0.0f, 0.0f };
	velocity_ = { 0.0f, 0.0f };
	localAngle = 0.0f;
	animTimer_ = 0.0f;
	walkPhase_ = 0.0f;
	footstepCooldown_ = 0;
	retreatWait_ = 0;
	facingRight_ = false;
	turnFrames_ = 0;
	gaitWeight_ = 0.0f;
	attackHitbox_ = {};
	hasHitPlayer_ = false;
	attackCooldown_ = Cooldown(120);
	slamCooldown_ = Cooldown(kSlamCooldownFrames);
	attackCooldown_.Start();
	wallShakeTimer_ = 0;
	actionFrame_ = 0;
	waveAge_ = -1;
	waveHitPlayer_ = false;
	bossHp_ = kBossMaxHp;
	headHits_ = 0;
	headHitThisSwing_ = false;
	rockTexture_ = Novice::LoadTexture("./Resources/images/enemy/rock1.png");

	
	// 状態とタイマーの初期化を追加
	state_ = EnemyState::Idle;
	currentAttack_ = EnemyAtteck::Normal;
	attackTimer_ = 0.0f;
	actionFrame_ = 0;
	// ボスの部位の初期化
	for (int i = 0; i < kbossparts; ++i) {
		parts_[i].isAlive = true;
		parts_[i].isArmorNotBroken = true;
		parts_[i].position = { 0.0f, 0.0f };
		parts_[i].localPosition = { 0.0f, 0.0f };
		parts_[i].size = { 0.0f, 0.0f };
		parts_[i].hitOffset = { 0.0f, 0.0f };
		parts_[i].angle = 0.0f;
		parts_[i].localAngle = 0.0f;
		worldPosition_.x = 800;
		parts_[i].hitTimer = 0;
		parts_[i].fleshHitTimer = 0;
		parts_[i].armorBreakTimer = 0;
		//体力の初期化
		parts_[i].maxHp = 1000;
		parts_[i].hp = parts_[i].maxHp;
		parts_[i].maxArmorHp = 300;
		parts_[i].armorHp = parts_[i].maxArmorHp;
	}
	int activeParts[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12 };
	for (int idx : activeParts) {
		parts_[idx].isAlive = true;
	}
	// テクスチャ読み込み
	static const char* const bodyFiles[kbossparts] = {
		"Body.png", "neck.png", "neck.png", "head1.png",
		"head2.png", "rexTail0.png", "rexTail2.png", "rexTail1.png",
		"rexArm1.png", "enemyArm2.png", "rexArm1.png", "enemyArm2.png",
		"rexFoot0.png", "rexFoot2.png", "rexFoot0.png", "rexFoot2.png"
	};

	// アーマー
	static const char* const armorFiles[kbossparts] = {
		"rexTorso.png", "rexNeckarmer.png", "rexNeckarmer.png", "rexhelm.png",
		"rexagithelm.png", "rexTailarmer2.png", "rexTailarmer4.png", "rexTailarmer3.png",
		"rexGauntret1.png", "Gauntret.png", "rexGauntret1.png", "Gauntret.png",
		"rexregins1.png", "rexregins0.png", "rexregins1.png", "rexregins0.png"
	};

	const std::string enemyDir = "./Resources/images/enemy/";

	for (int i = 0; i < kbossparts; ++i)
	{
		const bool isClaw = (i == 9 || i == 11);
		const std::string normalDir = isClaw ? enemyDir + "front/" : enemyDir;
		const std::string flashDir = enemyDir + "flash/";

		BossParts& part = parts_[i];
		part.bodyTexture = Novice::LoadTexture((normalDir + bodyFiles[i]).c_str());
		part.armorTexture = Novice::LoadTexture((normalDir + armorFiles[i]).c_str());
		part.bodyFlashTexture = Novice::LoadTexture((flashDir + bodyFiles[i]).c_str());
		part.armorFlashTexture = Novice::LoadTexture((flashDir + armorFiles[i]).c_str());
	}

	parts_[0].parentIndex = -1;
	parts_[0].baseLocalPosition = { 0.0f, 0.0f };
	parts_[0].localPosition = parts_[0].localPosition;
	parts_[0].size = { 460.0f, 310.0f };

	// 首・頭・アゴ
	parts_[1].parentIndex = 0;
	parts_[1].baseLocalPosition = { 50.0f, 20.0f };
	parts_[1].localPosition = parts_[1].baseLocalPosition;
	parts_[1].size = { 100.0f, 100.0f };


	parts_[2].parentIndex = 1;
	parts_[2].baseLocalPosition = { 45.0f, 20.0f };
	parts_[2].localPosition = parts_[2].baseLocalPosition;
	parts_[2].size = { 100.0f, 100.0f };

	parts_[3].parentIndex = 2;
	parts_[3].baseLocalPosition = { 160.0f,-80.0f };
	parts_[3].localPosition = parts_[3].baseLocalPosition;
	parts_[3].size = { 200.0f, 220.0f };

	parts_[4].parentIndex = 3;
	parts_[4].baseLocalPosition = { 0.0f, 0.0f };
	parts_[4].localPosition = parts_[4].baseLocalPosition;
	parts_[4].size = { 200.0f, 220.0f };

	// 尻尾
	parts_[5].parentIndex = 0;
	parts_[5].baseLocalPosition = { -350.0f, 40.0f };
	parts_[5].localPosition = parts_[5].baseLocalPosition;
	parts_[5].size = { 200.0f, 130.0f };

	parts_[6].parentIndex = 5;
	parts_[6].baseLocalPosition = { -140.0f, 0.0f };
	parts_[6].localPosition = parts_[6].baseLocalPosition;
	parts_[6].size = { 200.0f, 170.0f };

	parts_[7].parentIndex = 6;
	parts_[7].baseLocalPosition = { -160.0f, 0.0f };
	parts_[7].localPosition = parts_[7].baseLocalPosition;
	parts_[7].size = { 200.0f, 100.0f };

	// 右前脚
	parts_[8].parentIndex = 0;
	parts_[8].baseLocalPosition = { -50.0f, 66.0f };
	parts_[8].localPosition = parts_[8].baseLocalPosition;
	parts_[8].size = { 330.0f, 220.0f };

	parts_[9].parentIndex = 8;
	parts_[9].baseLocalPosition = { -130.0f, -155.0f };
	parts_[9].localPosition = parts_[9].baseLocalPosition;
	parts_[9].size = { 330.0f, 330.0f };

	// 左前脚
	parts_[10].parentIndex = 0;
	parts_[10].baseLocalPosition = { -50.0f, 66.0f };
	parts_[10].localPosition = parts_[10].baseLocalPosition;
	parts_[10].size = { 330.0f, 220.0f };

	parts_[11].parentIndex = 10;
	parts_[11].baseLocalPosition = { -130.0f, -155.0f };
	parts_[11].localPosition = parts_[11].baseLocalPosition;
	parts_[11].size = { 330.0f, 330.0f };

	// 後脚
	parts_[12].parentIndex = 0;
	parts_[12].baseLocalPosition = { -170.0f, 72.0f };
	parts_[12].localPosition = parts_[12].baseLocalPosition;
	parts_[12].size = { 330.0f, 220.0f };

	parts_[13].parentIndex = 12;
	parts_[13].baseLocalPosition = { 0.0f, -14.0f };
	parts_[13].localPosition = parts_[13].baseLocalPosition;
	parts_[13].size = { 300.0f, 150.0f };
	parts_[13].hitOffset = { 0.0f, 130.0f }; // ★下に40ずれる


	parts_[14].parentIndex = 0;
	parts_[14].baseLocalPosition = { -220.0f, 72.0f };
	parts_[14].localPosition = parts_[14].baseLocalPosition;
	parts_[14].size = { 330.0f, 220.0f };


	parts_[15].parentIndex = 14;
	parts_[15].baseLocalPosition = { 0.0f, -14.0f };
	parts_[15].localPosition = parts_[15].baseLocalPosition;
	parts_[15].size = { 330.0f, 150.0f };
	parts_[15].hitOffset = { 0.0f, 130.0f }; // ★下に40ずれる
}

void Enemy::Move(const Vector2& delta) {
	worldPosition_.x += delta.x;
	worldPosition_.y += delta.y;
}

void Enemy::Attack(EnemyAtteck attack)
{
	if (!attackCooldown_.IsReady())
	{
		return;
	}

	StartAttack(attack, false);
}

void Enemy::StartAttack(EnemyAtteck attack, bool followUp)
{
	isFollowUp_ = followUp;

	if (attack == EnemyAtteck::Rush)
	{
		rushStartX_ = worldPosition_.x;
		rushTargetX_ = facingRight_ ? kRoomWidth - 400.0f : 180.0f;
	}

	currentAttack_ = attack;

	// 攻撃状態にする
	state_ = EnemyState::Attack;

	// 攻撃タイマーをリセット
	attackTimer_ = 0.0f;

	actionFrame_ = 0;

	if (attack == EnemyAtteck::ForelegsSlam)
	{
		slamCooldown_.Start();

		// 踏ん張る位置は攻撃開始時に一度だけ記録する
		for (int i = 0; i < 2; ++i)
		{
			const int footIndex = (i == 0) ? 13 : 15;
			const BossParts& foot = parts_[footIndex];
			const float soleY = foot.armorHp > 0 ? 298.0f : 296.0f;

			slamFootOrigins_[i] = { foot.position.x, kGroundY - soleY };
		}
	}

	// クールダウン開始
	attackCooldown_.Start();
	//多段ヒット防止フラグリセット
	hasHitPlayer_ = false; // ★攻撃開始時にリセット
}

float Enemy::FacingX(float x) const
{
	if (!facingRight_)
	{
		return x;
	}

	// 胴体画像の中央を軸に左右反転する
	const float pivotX = worldPosition_.x + 230.0f;
	return 2.0f * pivotX - x;
}

Vector2 Enemy::GetPartHitPosition(const BossParts& part) const
{
	const float left = part.position.x + part.hitOffset.x;
	const float top = part.position.y + part.hitOffset.y;

	// 反転後の左端は、元の矩形の右端に対応する
	return { FacingX(facingRight_ ? left + part.size.x : left), top };
}

Vector2 Enemy::GetWallShakeOffset() const
{
	if (wallShakeTimer_ <= 0)
	{
		return { 0.0f, 0.0f };
	}

	const float power = static_cast<float>(wallShakeTimer_) / 12.0f;
	const float t = static_cast<float>(12 - wallShakeTimer_);

	return {
		cosf(t * 2.4f) * 10.0f * power,
		sinf(t * 2.0f) * 4.0f * power
	};
}

void Enemy::DrawShockwave(Vector2 camera) const
{
	if (waveAge_ < 0)
	{
		return;
	}

	const float distance = static_cast<float>(waveAge_) * kWaveSpeed;
	const int ground = static_cast<int>(waveOrigin_.y - camera.y);
	const unsigned int alpha =
		static_cast<unsigned int>(220 * (49 - waveAge_) / 49);

	for (int direction = -1; direction <= 1; direction += 2)
	{
		const float worldX =
			waveOrigin_.x + static_cast<float>(direction) * distance;

		if (worldX < 0.0f || worldX > kRoomWidth)
		{
			continue;
		}

		const int x = static_cast<int>(worldX - camera.x);

		const int back = x - direction * 18;

		// 岩の下端を地面に合わせる
		const float radius = kWaveHeight * 0.5f;
		const float rockScale = kWaveHeight / 94.0f;
		const Vector2 center = { worldX - camera.x, static_cast<float>(ground) - radius };

		const float angle = static_cast<float>(direction) * direction / radius;

		DrawPart(
			rockTexture_,
			120, 120, { 61.5f,62.5f },
			center,
			rockScale, rockScale,
			angle, 0xFFFFFFFFu | alpha
		);

		// 進行方向の後ろに砂煙を残す
		Novice::DrawLine(back, ground - 3,
			back - direction * 26, ground - 7, 0xFFF0C000u | alpha);
		Novice::DrawLine(back, ground - 9,
			back - direction * 14, ground - 15, 0xC29A7000u | alpha);
	}
}

void Enemy::Draw(Vector2 camera, bool showDebug) const {
	// 描画したい順番に番号を並べる（奥にしたい10〜13を先に書く）
	const int drawOrder[kbossparts] = {
		10, 11,12, 13,
		0, 1, 2, 3, 4, 5, 6, 7, 8, 9,14,15 // ※kbosspartsの数に合わせて残りを並べる
	};

	for (int i = 0; i < kbossparts; ++i) {
		int index = drawOrder[i];

		if (!parts_[index].isAlive) {
			continue;
		}

		// 本体
		// 各部位の元画像サイズ
		static constexpr int widths[kbossparts] = {
			460, 130, 130, 260, 260, 200, 230, 200,
			330, 330, 330, 330, 320, 320, 320, 320
		};
		static constexpr int heights[kbossparts] = {
			310, 130, 130, 220, 220, 200, 200, 200,
			220, 330, 220, 330, 300, 300, 300, 300
		};

		const BossParts& part = parts_[index];
		const Vector2 anchor = {
			FacingX(part.position.x) - camera.x,
			part.position.y - camera.y
		};

		const float scaleX = facingRight_ ? -1.0f : 1.0f;
		const float angle = facingRight_ ? -part.angle : part.angle;

		// 命中直後は白く光り、その後は元の色に戻る
		const float flashRate = part.hitTimer / 10.0f;
		const unsigned int flashAlpha =
			static_cast<unsigned int>(255.0f * flashRate * flashRate);
		const unsigned int flashColor = 0xFFFFFF00u | flashAlpha;

		// 本体
		DrawPart(part.bodyTexture, widths[index], heights[index],
			{ 0.0f, 0.0f }, anchor, scaleX, 1.0f, angle);

		if (flashAlpha > 0)
		{
			DrawPart(part.bodyFlashTexture, widths[index], heights[index],
				{ 0.0f, 0.0f }, anchor, scaleX, 1.0f, angle, flashColor);
		}

		// 装甲（耐久値が残っているときだけ描画）
		if (part.armorHp > 0)
		{
			const int armorWidth = (index == 5) ? 230 : widths[index];

			DrawPart(part.armorTexture, armorWidth, heights[index],
				{ 0.0f, 0.0f }, anchor, scaleX, 1.0f, angle);

			if (flashAlpha > 0)
			{
				DrawPart(part.armorFlashTexture, armorWidth, heights[index],
					{ 0.0f, 0.0f }, anchor, scaleX, 1.0f, angle, flashColor);
			}
		}
	}
	for (const BossParts& part : parts_)
	{
		
		if (part.fleshHitTimer > 0)
		{
			const Vector2 p = WorldToScreen(part.fleshHitPoint, camera);
			const float age = static_cast<float>(14 - part.fleshHitTimer);
			const unsigned int alpha =
				static_cast<unsigned int>(255 * part.fleshHitTimer / 14);

			for (int i = 0; i < 5; ++i)
			{
				const float spread = static_cast<float>(i - 2);
				const int x = static_cast<int>(p.x + spread * age * 1.6f);
				const int y = static_cast<int>(
					p.y - (3.6f - std::fabs(spread) * 0.6f) * age + 0.23f * age * age
					);

				Novice::DrawEllipse(x, y, 3, 2, 0.0f,
					0xAD394500u | alpha, kFillModeSolid);
			}
		}


		// 割れた装甲の破片を放射状に飛ばす
		if (part.armorBreakTimer > 0)
		{
			const Vector2 origin = WorldToScreen(part.armorBreakPoint, camera);
			const float age = static_cast<float>(22 - part.armorBreakTimer);
			const unsigned int alpha =
				static_cast<unsigned int>(255 * part.armorBreakTimer / 22);

			for (int i = 0; i < 7; ++i)
			{
				const float angle = static_cast<float>(i) * 6.28f / 7.0f;
				const float shardSpeed = 2.5f + static_cast<float>(i % 3);
				const float dx = cosf(angle);
				const float dy = sinf(angle);
				const int x = static_cast<int>(origin.x + dx * (6.0f + shardSpeed * age));
				const int y = static_cast<int>(
					origin.y + dy * (6.0f + shardSpeed * age) - 3.0f * age + 0.16f * age * age);

				const unsigned int color =((i % 2 == 0) ? 0xD5DBE300u : 0x8793A300u) | alpha;

				Novice::DrawTriangle(x - 4, y + 3, x + 5, y - 2,
					x, y - 5, color, kFillModeSolid);
			}
		}
	}

	DrawShockwave(camera);

	if (!showDebug)
	{
		return;
	}
	if (attackHitbox_.isActive) {
		Novice::DrawEllipse(
			static_cast<int>(attackHitbox_.center.x - camera.x),
			static_cast<int>(attackHitbox_.center.y - camera.y),
			static_cast<int>(attackHitbox_.radius),
			static_cast<int>(attackHitbox_.radius),
			0.0f,
			0xFF000088, // 半透明の赤
			kFillModeSolid
		);
	}
	// デバッグ用：当たり判定の枠表示
	for (int i = 0; i < kbossparts; ++i) {
		if (parts_[i].isAlive && parts_[i].size.x > 0.0f) {
			
			unsigned int color = (parts_[i].hitTimer > 0) ? 0xFF0000FF : 0x00FF00FF;
			const Vector2 hitPos = GetPartHitPosition(parts_[i]);

			Novice::DrawBox(
				static_cast<int>(hitPos.x - camera.x),
				static_cast<int>(hitPos.y - camera.y),
				static_cast<int>(parts_[i].size.x),
				static_cast<int>(parts_[i].size.y),
				0.0f,
				color, 
				kFillModeWireFrame
			);
		}
	}
}
int Enemy::CheckHitParts(const Vector2& attackPos, float attackRadius) {
	int hitIndex = -1;

	for (int i = 0; i < kbossparts; ++i) {
		// 死んでいる、または size が設定されていないパーツは飛ばす
		if (!parts_[i].isAlive || parts_[i].size.x <= 0.0f || parts_[i].size.y <= 0.0f) {
			continue;
		}

		float left = parts_[i].position.x + parts_[i].hitOffset.x;
		float right = left + parts_[i].size.x;
		float top = parts_[i].position.y + parts_[i].hitOffset.y;
		float bottom = top + parts_[i].size.y;

		if (attackPos.x + attackRadius >= left &&
			attackPos.x - attackRadius <= right &&
			attackPos.y + attackRadius >= top &&
			attackPos.y - attackRadius <= bottom) {

			// 弱点（頭など）に当たっていたら即決定して返す
			if (parts_[i].isWeakPoint) {
				return i;
			}
			hitIndex = i;
		}
	}
	if (hitIndex != -1) {
		parts_[hitIndex].hitTimer = 10;
	}

	
	return hitIndex;
}

void Enemy::ResetLocalPose()
{
	for (BossParts& part : parts_)
	{
		part.localPosition = part.baseLocalPosition;
		part.localAngle = 0.0f;
	}
}

void Enemy::UpdateSlamPose()
{
	++actionFrame_;
	ResetLocalPose();

	float lift = 0.0f;

	if (actionFrame_ <= 32)
	{
		// ゆっくり立ち上がる
		const float t = static_cast<float>(actionFrame_) / 32.0f;
		lift = t * t * (3.0f - 2.0f * t);
	}
	else if (actionFrame_ <= 46)
	{
		// 頂点で一瞬止まり、攻撃を予告する
		lift = 1.0f;
	}
	else if (actionFrame_ < 54)
	{
		// 加速しながら前脚を振り下ろす
		const float t = static_cast<float>(actionFrame_ - 46) / 8.0f;
		lift = 1.0f - t * t;
	}

	// 後脚の付け根の間を支点にして上半身を起こす
	const float bodyAngle = 0.1f * lift;
	const float c = std::cos(bodyAngle);
	const float s = std::sin(bodyAngle);

	const float hipX = 195.0f;
	const float hipY = 72.0f;

	// 振り下ろしで体重を前にかけ、着地後に元の姿勢へ戻す
	float press = 0.0f;
	if (actionFrame_ > 46 && actionFrame_ < 54)
	{
		const float t = static_cast<float>(actionFrame_ - 46) / 8.0f;
		press = t * t;
	}
	else if (actionFrame_ >= 54 && actionFrame_ < 72)
	{
		press = 1.0f - static_cast<float>(actionFrame_ - 54) / 18.0f;
	}

	const float shiftX = hipX - (hipX * c - hipY * s);
	float crouch = 0.0f;
	if (actionFrame_<=18)
	{
		const float t = static_cast<float>(actionFrame_) / 18.0f;
		crouch = 24.0f * std::sin(t * 3.14f);
	}
	const float shiftY = hipY - (hipX * s + hipY * c) - 12.0f * lift + 15.0f * press + crouch;


	parts_[0].localPosition = { -shiftX, shiftY };
	parts_[0].localAngle = -bodyAngle;
	parts_[4].localAngle = 0.22f * lift;

	// 後脚の太ももは少しだけ曲げ、足裏は地面に固定する
	for (int i = 0; i < 2; ++i)
	{
		const int thighIndex = (i == 0) ? 12 : 14;
		const int footIndex = thighIndex + 1;
		BossParts& thigh = parts_[thighIndex];
		BossParts& foot = parts_[footIndex];

		const float thighAngle = 0.14f * lift;
		thigh.localAngle = bodyAngle - thighAngle;

		// 今の胴体の姿勢から、太ももの付け根の位置を求める
		const float thighX = worldPosition_.x + shiftX
			- thigh.localPosition.x * c - thigh.localPosition.y * s;
		const float thighY = worldPosition_.y + shiftY
			- thigh.localPosition.x * s + thigh.localPosition.y * c;

		const float dx = slamFootOrigins_[i].x - thighX;
		const float dy = slamFootOrigins_[i].y - thighY;
		const float tc = std::cos(thighAngle);
		const float ts = std::sin(thighAngle);

		// 固定した足の位置を、太ももから見たローカル座標に戻す
		foot.localPosition = {
			-dx * tc - dy * ts,
			-dx * ts + dy * tc
		};

		// 親の回転を打ち消して足裏を水平に保つ
		foot.localAngle = thighAngle;
	}

	constexpr float kJumpHeight = 170.0f;
	float jumpHeight = 0.0f;
	if (actionFrame_ > 18 && actionFrame_ <= 40)
	{
		const float t = static_cast<float>(actionFrame_ - 18) / 22.0f;
		jumpHeight = kJumpHeight * (1.0f-(1.0f-t)* (1.0f-t));
	}
	else if (actionFrame_ > 40 && actionFrame_ < 54)
	{
		const float t = static_cast<float>(actionFrame_ - 40) / 14.0f;
		jumpHeight = kJumpHeight * (1.0f - t * t);
	}
	parts_[0].localPosition.y -= jumpHeight;

	const float tuck = kJumpHeight / kJumpHeight;
	parts_[8].localPosition.y -= 15.0f * tuck;
	parts_[10].localPosition.y -= 15.0f * tuck;
	parts_[13].localPosition.y -= 20.0f * tuck;
	parts_[15].localPosition.y -= 20.0f * tuck;


	if (actionFrame_ == 54)
	{
		// 接地した瞬間に一度だけ揺れと衝撃波を発生させる
		Novice::PlayAudio(GameAudio::slamLand, 0, 0.65f);
		wallShakeTimer_ = 12;
		waveOrigin_ = { FacingX(worldPosition_.x + 180.0f), kGroundY };
		waveAge_ = 0;
		Novice::PlayAudio(GameAudio::rockRoll, 0, 0.4f);
		waveHitPlayer_ = false;
	}

	if (actionFrame_ >= 85)
	{
		state_ = EnemyState::Idle;
		currentAttack_ = EnemyAtteck::Normal;
		attackTimer_ = 0.0f;
	}
}

void Enemy::UpdateReactionPose()
{
	++actionFrame_;
	ResetLocalPose();

	if (state_ == EnemyState::Stunned)
	{
		const float frame = static_cast<float>(actionFrame_);
		const float enter = std::fmin(frame / 10.0f, 1.0f);
		const float leave = std::fmin((100.0f - frame) / 15.0f, 1.0f);
		const float weight = std::fmax(0.0f, std::fmin(enter, leave));

		parts_[0].localPosition.y = 12.0f * weight;
		parts_[1].localPosition.y += 20.0f * weight;
		parts_[3].localPosition.y += 18.0f * weight;
		parts_[3].localAngle = sinf(frame * 0.22f) * 0.07f * weight;

		if (actionFrame_ >= 100)
		{
			state_ = EnemyState::Idle;
			attackCooldown_.Start();
		}
		return;
	}

	// 前脚が折れ、少し遅れて頭と尻尾が落ちる
	const float frame = static_cast<float>(actionFrame_);
	const float knees = std::fmin(frame / 28.0f, 1.0f);
	const float head = std::fmax(0.0f, std::fmin((frame - 18.0f) / 26.0f, 1.0f));
	const float tail = std::fmax(0.0f, std::fmin((frame - 32.0f) / 28.0f, 1.0f));

	parts_[0].localPosition.y += 38.0f * knees;
	parts_[8].localPosition.y -= 25.0f * knees;
	parts_[10].localPosition.y -= 25.0f * knees;
	parts_[12].localPosition.y -= 36.0f * knees;
	parts_[14].localPosition.y -= 36.0f * knees;
	parts_[1].localPosition.y += 32.0f * head;
	parts_[3].localPosition.y += 45.0f * head;
	parts_[4].localAngle = 0.28f * head;
	parts_[6].localPosition.y += 18.0f * tail;
	parts_[7].localPosition.y += 22.0f * tail;

	if (actionFrame_ == 44)
	{
		wallShakeTimer_ = 6;
	}
	if (actionFrame_ >= 95)
	{
		state_ = EnemyState::Dead;
	}
}


void Enemy::BeginReaction(EnemyState next)
{
	state_ = next;
	currentAttack_ = EnemyAtteck::Normal;
	attackHitbox_ = {};
	attackTimer_ = 0.0f;
	actionFrame_ = 0;
	turnFrames_ = 0;
	waveAge_ = -1;
	headHits_ = 0;
	attackCooldown_.Start();
}

void Enemy::RecordPartHit(int index, int hpBefore, Vector2 contact, bool hammer)
{
	BossParts& part = parts_[index];
	const int fleshDamage = hpBefore - part.hp;

	if (fleshDamage > 0)
	{
		part.fleshHitPoint = contact;
		part.fleshHitTimer = 14;
		bossHp_ = bossHp_ > fleshDamage ? bossHp_ - fleshDamage : 0;

		if (bossHp_ == 0)
		{
			BeginReaction(EnemyState::Dying);
			return;
		}
	}

	// 頭と下アゴは、同じハンマー攻撃ならまとめて一回と数える
	if ((index == 3 || index == 4) && state_ != EnemyState::Stunned)
	{
		if (hammer && headHitThisSwing_)
		{
			return;
		}

		if (hammer)
		{
			headHitThisSwing_ = true;
		}

		++headHits_;
		if (headHits_ >= kHeadHitsToStun)
		{
			BeginReaction(EnemyState::Stunned);
		}
	}
}

void Enemy::TryFollowUp(Vector2 playerCenter, bool underBelly, float torsoY)
{
	if (state_ != EnemyState::Attack || isFollowUp_)
	{
		return;
	}

	// 1段目の攻撃判定が終わってから、次の技を選ぶ
	const bool afterBite =
		currentAttack_ == EnemyAtteck::bite && attackTimer_ >= 0.84f;

	const bool afterBash =
		currentAttack_ == EnemyAtteck::ShoulderBash && actionFrame_ >= 40;

	if (!afterBite && !afterBash)
	{
		return;
	}

	// 左右どちらを向いていても、頭側と尻尾側を同じ基準で判定する
	const float x = FacingX(playerCenter.x) - worldPosition_.x;
	EnemyAtteck next = EnemyAtteck::Normal;

	if (underBelly && slamCooldown_.IsReady())
	{
		next = EnemyAtteck::ForelegsSlam;
	}
	else if (afterBite && x >= -85.0f && x <= 100.0f &&
		playerCenter.y >= torsoY + 100.0f)
	{
		next = EnemyAtteck::ShoulderBash;
	}
	else if (afterBash && x >= -375.0f && x <= -175.0f)
	{
		next = EnemyAtteck::bite;
	}
	else if (afterBite && x < -500.0f)
	{
		next = EnemyAtteck::Rush;
	}

	if (next == EnemyAtteck::Normal)
	{
		return;
	}

	ResetLocalPose();
	StartAttack(next, true);
}

void Enemy::Update(Vector2 playerCenter) {
	if (retreatWait_)
	{
		--retreatWait_;
	}

	// 攻撃が終わってから、次の攻撃までの時間を数える
	if (state_ != EnemyState::Attack)
	{
		attackCooldown_.Update();
	}
	// 叩きつけが終わってから専用のクールダウンを進める
	const bool performingSlam =
		state_ == EnemyState::Attack &&
		currentAttack_ == EnemyAtteck::ForelegsSlam;

	if (!performingSlam)
	{
		slamCooldown_.Update();
	}

	if (wallShakeTimer_ > 0)
	{
		--wallShakeTimer_;
	}

	attackHitbox_.isActive = false;

	
	
	//////////////////////////////////////////////////////////////
	//// キー入力結果を受け取る箱
	//char keys[256] = { 0 };
	//char preKeys[256] = { 0 };
	//Novice::GetHitKeyStateAll(keys);
	// デバッグ用：Aキーを押した瞬間に 0番の装甲耐久値を 0 にする
	//if (keys[DIK_A] && preKeys[DIK_A] == 0) {
	//	parts_[0].armorHp = 0;
	//}
	//if (keys[DIK_B] && preKeys[DIK_B] == 0) {
	//	Attack(EnemyAtteck::bite);
	//}
	//if (keys[DIK_V] && preKeys[DIK_V] == 0) {
	//	Attack(EnemyAtteck::Tellslam);
	//}
	//if (keys[DIK_N] && preKeys[DIK_N] == 0) {
	//	Attack(EnemyAtteck::Rush);
	//}
	////////////////////////////////////////////////

	const float previousX = worldPosition_.x;
	float moveX = 0.0f;

	if (waveAge_ >= 0)
	{
		++waveAge_;
		if (waveAge_ > 150)
		{
			waveAge_ = -1;
		}
	}

	const Vector2 torsoPos = GetPartHitPosition(parts_[0]);

	const bool underBelly =
		playerCenter.x >= torsoPos.x + 70.0f &&
		playerCenter.x <= torsoPos.x + parts_[0].size.x - 55.0f &&
		playerCenter.y >= torsoPos.y + parts_[0].size.y * 0.65f &&
		playerCenter.y <= kGroundY + 5.0f;
	TryFollowUp(playerCenter, underBelly, torsoPos.y);

	if ((state_ == EnemyState::Idle || state_ == EnemyState::Chase) &&
		underBelly && attackCooldown_.IsReady() && slamCooldown_.IsReady())
	{
		Attack(EnemyAtteck::ForelegsSlam);
	}

	if (state_ == EnemyState::Stunned || state_ == EnemyState::Dying)
	{
		UpdateReactionPose();
	}
	else if (state_ == EnemyState::Dead)
	{
		return;
	}
	else if (state_ == EnemyState::Attack &&
		currentAttack_ == EnemyAtteck::ForelegsSlam)
	{
		UpdateSlamPose();
	}
	else
	{

		// プレイヤーが胴体の反対側にしばらくいたら振り向く
		const float bodyCenterX = worldPosition_.x + 230.0f;
		const float playerOffset = playerCenter.x - bodyCenterX;
		const bool wantsTurn = facingRight_ ? playerOffset < -60.0f : playerOffset > 60;
		if (wantsTurn)
		{
			if (turnFrames_ < 300)
			{
				++turnFrames_;
			}

			if (turnFrames_ >= 300 && state_ != EnemyState::Attack)
			{
				facingRight_ = !facingRight_;
				turnFrames_ = 0;
			}
		}
		else
		{
			turnFrames_ = 0;
		}

		if (state_ != EnemyState::Attack)
		{
			// 現在のモデルは左向き。頭側と尻尾側で攻撃を選ぶ
			const float relativeX = FacingX(playerCenter.x) - worldPosition_.x;
			const bool playerBehind = relativeX > 240.0f;

			// 各攻撃が届く位置まで間合いを調整する
			const float targetOffset = playerBehind ? 650.0f : -275.0f;
			const float gap = relativeX - targetOffset;

			// 前肩に近いプレイヤーには肩で体当たりする
			const bool nearShoulder =
				relativeX >= -85.0f && relativeX <= 100.0f &&
				playerCenter.y >= torsoPos.y + 100.0f;

			const bool tooClose =
				std::fabs(playerOffset) < 340.0f &&
				playerCenter.y >= torsoPos.y + 100.0f &&
				playerCenter.y <= kGroundY + 5.0f;

			// プレイヤーと反対へ下がる。真下にいる場合は背中側へ下がる
			float away = facingRight_ ? -1.0f : 1.0f;
			if (playerOffset > 0.0f)
			{
				away = -1.0f;
			}
			else if (playerOffset < 0.0f)
			{
				away = 1.0f;
			}

			const float endX = worldPosition_.x + away * kRetreatDistance;
			const bool roomToRetreat =
				endX >= 180.0f && endX <= kRoomWidth - 400.0f;

			if (attackCooldown_.IsReady() && retreatWait_ == 0 &&
				tooClose && roomToRetreat)
			{
				retreatDirection_ = away;
				retreatWait_ = kRetreatCooldown;
				Attack(EnemyAtteck::RetreatDash);
			}
			else if (attackCooldown_.IsReady() && nearShoulder)
			{
				Attack(EnemyAtteck::ShoulderBash);
			}
			else if (attackCooldown_.IsReady() && std::fabs(gap) < 100.0f)
			{
				Attack(playerBehind ? EnemyAtteck::Tellslam : EnemyAtteck::bite);
			}
			else if (attackCooldown_.IsReady() && !playerBehind &&
				gap < -250.0f && gap > -650.0f)
			{
				Attack(EnemyAtteck::Rush);
			}
			else if (std::fabs(gap) > 55.0f)
			{
				state_ = EnemyState::Chase;
				moveX = gap < 0.0f ? -1.8f : 1.8f;
			}
			else
			{
				state_ = EnemyState::Idle;
			}
		}


		// 1. 先に「ローカル座標・角度」を更新する
		if (state_ != EnemyState::Attack) {
			animTimer_ += 0.03f;
			const float timer = animTimer_;


			// 基準の位置 + sinf(タイマー * 速さ) * 動きの大きさ
			parts_[0].localPosition.y = -sinf(timer * 2.0f) * 1.5f;
			parts_[0].localAngle = sinf(timer) * 0.006f;

			parts_[1].localAngle = sinf(timer * 2.0f) * 0.01f;
			parts_[2].localAngle = sinf(timer * 2.0f) * 0.02f;
			parts_[3].localAngle = sinf(timer * 2.0f) * 0.01f;

			parts_[5].localAngle = (15.0f * (float)M_PI / 180.0f) + sinf(timer * 1.5f) * 0.08f;
			parts_[6].localAngle = sinf(timer * 1.5f - 0.4f) * 0.12f;
			parts_[7].localAngle = sinf(timer * 1.5f - 0.8f) * 0.16f;


			//足
			// Y座標：基準より少し上（ - 15.0f）に固定して持ち上げる
			// 固定の持ち上げをやめ、歩行時の足の高さは後段で決める
			for (int i = 8; i < kbossparts; ++i)
			{
				parts_[i].localAngle = 0.0f;
			}
		}
		else {
			// 攻撃中のローカル座標・角度の更新
			attackTimer_ += 0.02f;

			switch (currentAttack_) {
				////////////////////////////////
				//☆噛みつき
				////////////////////////////////
			case EnemyAtteck::bite:

				// 1. 首の根元を少し左下に伸ばす
				parts_[1].localPosition.x = parts_[1].baseLocalPosition.x + sinf(attackTimer_ * (float)M_PI) * 40.0f;
				parts_[1].localPosition.y = parts_[1].baseLocalPosition.y + sinf(attackTimer_ * (float)M_PI) * 25.0f;

				// 2. 首の先もさらに左下に伸ばす
				parts_[2].localPosition.x = parts_[2].baseLocalPosition.x + sinf(attackTimer_ * (float)M_PI) * 45.0f;
				parts_[2].localPosition.y = parts_[2].baseLocalPosition.y + sinf(attackTimer_ * (float)M_PI) * 25.0f;

				// 3. 頭も左下に伸ばす
				parts_[3].localPosition.x = parts_[3].baseLocalPosition.x + sinf(attackTimer_ * (float)M_PI) * 55.0f;
				parts_[3].localPosition.y = parts_[3].baseLocalPosition.y + sinf(attackTimer_ * (float)M_PI) * 30.0f;

				// 4. 下アゴを開閉する
				parts_[4].localAngle = sinf(attackTimer_ * (float)M_PI) * 0.6f;


				// 攻撃終了
				if (attackTimer_ >= 1.0f) {
					state_ = EnemyState::Idle;
					currentAttack_ = EnemyAtteck::Normal;
					attackTimer_ = 0.0f;

					attackHitbox_ = {};
					hasHitPlayer_ = false;


					parts_[1].localPosition.x = parts_[1].baseLocalPosition.x;
					parts_[1].localPosition.y = parts_[1].baseLocalPosition.y;

					parts_[2].localPosition.x = parts_[2].baseLocalPosition.x;
					parts_[2].localPosition.y = parts_[2].baseLocalPosition.y;

					parts_[3].localPosition.x = parts_[3].baseLocalPosition.x;
					parts_[3].localPosition.y = parts_[3].baseLocalPosition.y;

					parts_[4].localAngle = 0.0f;
				}
				break;

			case EnemyAtteck::ShoulderBash:
			{
				++actionFrame_;
				float brace = 0.0f;

				if (actionFrame_ <= 20)
				{
					// 頭を引いて肩を落とす
					brace = static_cast<float>(actionFrame_) / 20.0f;
				}
				else if (actionFrame_ <= 28)
				{
					// 8フレームだけ前に踏み込む
					brace = static_cast<float>(28 - actionFrame_) / 8.0f;
					moveX = -10.0f;
				}

				parts_[0].localPosition.y = parts_[0].baseLocalPosition.y + 12.0f * brace;
				parts_[1].localPosition.x = parts_[1].baseLocalPosition.x - 22.0f * brace;
				parts_[8].localAngle = -0.16f * brace;
				parts_[10].localAngle = -0.16f * brace;

				if (actionFrame_ >= 53)
				{
					ResetLocalPose();
					state_ = EnemyState::Idle;
					currentAttack_ = EnemyAtteck::Normal;
					attackTimer_ = 0.0f;
				}
				break;
			}

				////////////////////////////////
				//尻尾攻撃
				////////////////////////////////
			case EnemyAtteck::Tellslam:

				parts_[5].localAngle = sinf(attackTimer_ * speed * (float)M_PI) * -0.30f;
				parts_[6].localAngle = sinf(attackTimer_ * speed * (float)M_PI - 0.4f) * -0.34f;
				parts_[7].localAngle = sinf(attackTimer_ * speed * (float)M_PI - 0.8f) * -0.38f;



				if (attackTimer_ >= 1.26f) {
					state_ = EnemyState::Idle;
					currentAttack_ = EnemyAtteck::Normal;
					attackTimer_ = 0.0f;



				}

				break;

			case EnemyAtteck::RetreatDash:
			{
				++actionFrame_;
				ResetLocalPose();

				if (actionFrame_ <= 6)
				{
					// 踏み切る前に胴体を少し沈める
					parts_[0].localPosition.y +=
						8.0f * static_cast<float>(actionFrame_) / 6.0f;
				}
				else if (actionFrame_ <= 42)
				{
					// 36フレームで加速してから減速する
					const float t = static_cast<float>(actionFrame_ - 6) / 36.0f;
					const float prev = static_cast<float>(actionFrame_ - 7) / 36.0f;

					const auto ease = [](float v)
						{
							return v * v * (3.0f - 2.0f * v);
						};

					const float dx =
						retreatDirection_ * kRetreatDistance * (ease(t) - ease(prev));

					moveX = facingRight_ ? -dx : dx;
					parts_[0].localPosition.y += 8.0f * (1.0f - t);
				}
				else if (actionFrame_ >= 54)
				{
					// 正面にプレイヤーが残っているときだけ、突進につなげる
					const float distanceAhead = facingRight_ ? playerOffset : -playerOffset;
					const bool inRange = distanceAhead >= 340.0f && distanceAhead <= 950.0f;

					static std::mt19937 rng{ std::random_device{}() };
					static std::bernoulli_distribution chooseRush(0.30);

					if (inRange && chooseRush(rng))
					{
						StartAttack(EnemyAtteck::Rush, true);
					}
					else
					{
						state_ = EnemyState::Idle;
						currentAttack_ = EnemyAtteck::Normal;
						attackTimer_ = 0.0f;
					}
				}

				break;
			}

				////////////////////////////////
				//☆突撃
				////////////////////////////////
			case EnemyAtteck::Rush:
				// 予備動作の後に加速し、終わり際に減速する
				if (attackTimer_ >= 0.40f && attackTimer_ < 1.65f)
				{
					// 最後の移動フレームで目標地点に到達する
					const float t = (attackTimer_ + 0.02f >= 1.65f)
						? 1.0f
						: (attackTimer_ - 0.40f) / (1.65f - 0.40f);

					// 出だしは加速し、目標地点の手前で減速する
					const float rate = t * t * (3.0f - 2.0f * t);
					const float nextX = rushStartX_ + (rushTargetX_ - rushStartX_) * rate;
					const float worldMoveX = nextX - worldPosition_.x;

					// 下の共通移動処理で使っている向きに合わせる
					moveX = facingRight_ ? -worldMoveX : worldMoveX;
				}

				float rushTime = attackTimer_ - 0.4f;
				float runSpeed = 9.0f; // 腕・脚の回転速度（お好みで調整）
				float cycle = rushTime * runSpeed;

				// 突進前に体を沈め、踏み出した瞬間に戻す
				if (attackTimer_ < 0.4f)
				{
					parts_[0].localPosition.y = 12.0f * sinf(attackTimer_ * (float)M_PI / 0.4f);
				}
				else
				{
					parts_[0].localPosition.y = 0.0f;
				}
				parts_[0].localAngle = sinf(attackTimer_ * (float)M_PI) * 0.03f;

				// 突進中は前脚を大きく回転させず、上下の動きを使う
				parts_[8].localAngle = 0.0f;
				parts_[9].localAngle = 0.0f;
				parts_[10].localAngle = 0.0f;
				parts_[11].localAngle = 0.0f;
				//足
				parts_[12].localAngle = sinf(attackTimer_ * speed * (float)M_PI) * 0.25f;
				parts_[13].localAngle = -sinf(attackTimer_ * speed * (float)M_PI) * 0.25f;



				parts_[1].localAngle = 0.1f + sinf(cycle * 2.0f) * 0.03f;
				parts_[2].localAngle = 0.1f + sinf(cycle * 2.0f - 0.3f) * 0.04f;
				parts_[3].localAngle = sinf(cycle * 2.0f - 0.6f) * 0.05f;

				parts_[5].localAngle = (15.0f * (float)M_PI / 180.0f) + sinf(attackTimer_ * 1.2f * (float)M_PI) * 0.12f;
				parts_[6].localAngle = sinf(attackTimer_ * 1.2f * (float)M_PI - 0.4f) * 0.16f;
				parts_[7].localAngle = sinf(attackTimer_ * 1.2f * (float)M_PI - 0.8f) * 0.20f;

				parts_[4].localAngle = 0.5f;



				if (attackTimer_ >= 3.00f) {
					state_ = EnemyState::Idle;
					currentAttack_ = EnemyAtteck::Normal;
					attackTimer_ = 0.0f;
					parts_[4].localAngle = 0.0f;
				}

				break;
			}
		}
		// 部屋の端で止め、実際の移動量から歩幅を決める
		worldPosition_.x = std::fmax(
			180.0f,
			std::fmin(worldPosition_.x + (facingRight_ ? -moveX : moveX), kRoomWidth - 400.0f)
		);
		const float actualMoveX = worldPosition_.x - previousX;
		constexpr float kStride = 88.0f;

		const float previousHalfStep = std::floor(walkPhase_ * 2.0f);
		walkPhase_ += (facingRight_ ? -actualMoveX : actualMoveX) / kStride;
		const bool footLanded = std::floor(walkPhase_ * 2.0f) != previousHalfStep;
		walkPhase_ -= std::floor(walkPhase_);
		if (footstepCooldown_ > 0)
		{
			--footstepCooldown_;
		}

		const float targetWeight = std::fabs(actualMoveX) > 0.01f ? 1.0f : 0.0f;
		gaitWeight_ += (targetWeight - gaitWeight_) * 0.2f;

		auto placeFoot = [&](int index, float offset, float lift)
			{
				float phase = walkPhase_ + offset;
				phase -= std::floor(phase);

				float footX = 0.0f;
				float footY = 0.0f;

				if (phase < 0.5f)
				{
					footX = (phase - 0.25f) * kStride;
				}
				else
				{
					// 踏み替える側の足だけ持ち上げる
					const float t = (phase - 0.5f) * 2.0f;
					const float smooth = t * t * (3.0f - 2.0f * t);
					footX = (0.25f - 0.5f * smooth) * kStride;
					const float arc = sinf(t * (float)M_PI);
					footY = -lift * arc * arc;
				}
				BossParts& foot = parts_[index];
				foot.localPosition.x = foot.baseLocalPosition.x + footX * gaitWeight_;
				foot.localPosition.y = foot.baseLocalPosition.y + footY * gaitWeight_;
			};


		const bool isRush = state_ == EnemyState::Attack &&
			currentAttack_ == EnemyAtteck::Rush;
		if ((state_ == EnemyState::Chase || isRush) && footLanded && std::fabs(actualMoveX) > 0.01f && footstepCooldown_ == 0)
		{
			Novice::PlayAudio(GameAudio::bossStep, 0, isRush ? 0.42f : 0.30f);
			footstepCooldown_ = 14;

		}


		// 前脚の付け根を毎回基準位置に戻す
		parts_[8].localPosition = parts_[8].baseLocalPosition;
		parts_[10].localPosition = parts_[10].baseLocalPosition;

		if (isRush)
		{
			// 前爪には歩行時の前後移動を適用しない
			parts_[9].localPosition = parts_[9].baseLocalPosition;
			parts_[11].localPosition = parts_[11].baseLocalPosition;

			if (attackTimer_ >= 0.40f && attackTimer_ < 1.65f)
			{
				const float t = (attackTimer_ - 0.40f) / 1.25f;
				const float envelope = sinf(t * 3.14159265f);
				const float wave = sinf(t * 3.14159265f * 8.0f);

				parts_[8].localPosition.y -= (18.0f + 14.0f * wave) * envelope;
				parts_[10].localPosition.y -= (18.0f - 14.0f * wave) * envelope;
			}
		}
		else
		{
			placeFoot(9, 0.0f, 11.0f);
			placeFoot(11, 0.5f, 11.0f);
		}

		// 後脚は今までどおり地面を蹴る
		placeFoot(13, 0.5f, 16.0f);
		placeFoot(15, 0.0f, 16.0f);
	}


	// 2. 最後に親子関係を計算して描画座標（position / angle）を確定させる
	for (int i = 0; i < kbossparts; ++i) {
		if (!parts_[i].isAlive) {
			continue;
		}

		int parent = parts_[i].parentIndex;
		//胴体
		if (parent == -1) {
			parts_[i].angle = -parts_[i].localAngle;
			parts_[i].position.x = worldPosition_.x - parts_[i].localPosition.x;
			parts_[i].position.y = worldPosition_.y + parts_[i].localPosition.y;
		}
		//それ以外
		else {
			// 親の傾きに、自分の曲げ角度を足し合わせる
			parts_[i].angle = parts_[parent].angle - parts_[i].localAngle;

			// 親が回転した分だけ関節の位置も一緒に回すためのサイン・コサイン
			float c = cosf(parts_[parent].angle);
			float s = sinf(parts_[parent].angle);

			// 親の現在地を基準に、回転させたズレ（localPosition）を足し引きして座標を確定させる
			// （※X軸は左向きをプラスとする座標系のため引き算になっている）
			parts_[i].position.x = parts_[parent].position.x - (parts_[i].localPosition.x * c + parts_[i].localPosition.y * s);
			parts_[i].position.y = parts_[parent].position.y + (-parts_[i].localPosition.x * s + parts_[i].localPosition.y * c);
		}
	}
	//あごのずれ直し
	// 下アゴ(parts_[4])の回転軸を「画像の左上」から「アゴの付け根」へずらす
	if (parts_[4].isAlive) {
		// 画像の左上(0,0)から見た「アゴの関節（回転させたい中心）」のピクセル座標
		const Vector2 jawPivot = { 180.0f, 120.0f };

		// 親（頭：parts_[3]）の回転に合わせた「関節のワールド座標」を計算
		float c3 = cosf(parts_[3].angle);
		float s3 = sinf(parts_[3].angle);
		float jointWorldX = parts_[3].position.x + (jawPivot.x * c3 - jawPivot.y * s3);
		float jointWorldY = parts_[3].position.y + (jawPivot.x * s3 + jawPivot.y * c3);

		// 下アゴ（parts_[4]）を回転させたとき、関節位置がズレないように左上座標を逆算
		float c4 = cosf(parts_[4].angle);
		float s4 = sinf(parts_[4].angle);
		parts_[4].position.x = jointWorldX - (jawPivot.x * c4 - jawPivot.y * s4);
		parts_[4].position.y = jointWorldY - (jawPivot.x * s4 + jawPivot.y * c4);
	}

	// 突進中に頭が壁へ到達したら、その場で減速後の動作へ移る
	if (state_ == EnemyState::Attack &&
		currentAttack_ == EnemyAtteck::Rush &&
		attackTimer_ >= 0.40f && attackTimer_ < 1.65f &&
		moveX != 0.0f)
	{
		const Vector2 headPos = GetPartHitPosition(parts_[3]);
		const float headFrontX =
			facingRight_ ? headPos.x + parts_[3].size.x : headPos.x;

		const bool hitWall = facingRight_
			? headFrontX >= kRoomWidth
			: headFrontX <= 0.0f;

		if (hitWall)
		{
			const float wallX = facingRight_ ? kRoomWidth : 0.0f;
			const float correctionX = wallX - headFrontX;

			// 骨格全体を同じ量だけ戻して、頭のめり込みを防ぐ
			worldPosition_.x += correctionX;
			for (BossParts& part : parts_)
			{
				part.position.x += correctionX;
			}

			attackTimer_ = 1.65f;
			attackHitbox_.isActive = false;
			wallShakeTimer_ = 12;
		}
	}

	// 骨格の更新後に、今のフレームの攻撃位置を決める
	auto setAttackCircle = [&](int index, Vector2 offset, float radius)
		{
			const BossParts& part = parts_[index];
			const float c = cosf(part.angle);
			const float s = sinf(part.angle);

			attackHitbox_.center = {
				FacingX(part.position.x + offset.x * c - offset.y * s),
				part.position.y + offset.x * s + offset.y * c
			};
			attackHitbox_.radius = radius;
			attackHitbox_.isActive = true;
		};

	if (state_ == EnemyState::Attack)
	{
		if (currentAttack_ == EnemyAtteck::bite &&
			attackTimer_ >= 0.38f && attackTimer_ < 0.64f)
		{
			setAttackCircle(3, { 100.0f, 150.0f }, 105.0f);
		}
		else if (currentAttack_ == EnemyAtteck::ShoulderBash &&
			actionFrame_ >= 21 && actionFrame_ <= 28)
		{
			// 踏み込んでいる間だけ前肩に攻撃判定を出す
			setAttackCircle(8, { 20.0f, 165.0f }, 95.0f);
		}
		else if (currentAttack_ == EnemyAtteck::Tellslam &&
			attackTimer_ >= 0.36f && attackTimer_ < 0.74f)
		{
			setAttackCircle(7, { 40.0f, 60.0f }, 100.0f);
		}
		else if (currentAttack_ == EnemyAtteck::Rush &&
			attackTimer_ >= 0.50f && attackTimer_ < 1.55f)
		{
			setAttackCircle(3, { 105.0f, 160.0f }, 145.0f);
		}
	}
	// デバッグ用：マウスカーソルが当たったら枠が赤くなるかテスト
	// 命中した部位の色を元に戻す
	for (BossParts& part : parts_)
	{
		if (part.hitTimer > 0.0f)
		{
			part.hitTimer -= 1.0f;
		}
		if (part.armorBreakTimer > 0)
		{
			--part.armorBreakTimer;
		}

		if (part.fleshHitTimer > 0)
		{
			--part.fleshHitTimer;
		}

	}
	
}