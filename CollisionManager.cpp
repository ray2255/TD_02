#include "CollisionManager.h"
#include "Player.h"
#include "Camera2D.h"
#include "Enemy.h"
#include <cmath>
#include "GameAudio.h"

namespace
{
	// 部位ごとのダメージ倍率を返す
	int GetPartDamage(int baseDamage, int partIndex)
	{
		float multiplier = 1.0f;

		if (partIndex == 3 || partIndex == 4)
		{
			multiplier = 1.5f;  // 頭・下アゴ
		}
		else if (partIndex >= 8 && partIndex <= 15)
		{
			multiplier = 0.5f;  // 前脚・爪・後脚
		}

		return static_cast<int>(std::lround(baseDamage * multiplier));
	}
}


void CollisionManager::CheckPlayerAndBoss(Player& player, Enemy& enemy)
{
	// プレイヤー死亡中、またはボスが死亡演出中・死亡済みなら判定を行わない
	if (player.IsDead() || enemy.state_ == EnemyState::Dying ||
		enemy.state_ == EnemyState::Dead)
	{
		return;
	}

	if (!player.IsHammerActive())
	{
		enemy.headHitThisSwing_ = false;
	}

	bool playedArmorBreak = false;


	bool playerArmorHit = false;
	bool playerFleshHit = false;

	auto playPartHit = [&](bool hasArmor) {
		bool& alreadPlayer = hasArmor ? playerArmorHit : playerFleshHit;
		if (alreadPlayer)
		{
			return;
		}
		const int sound = hasArmor ? GameAudio::armorHit : GameAudio::fleshHit;
		Novice::PlayAudio(sound, 0, 0.5f);
		alreadPlayer = true;
		};
	// =========================================================================
	// 1. プレイヤーの攻撃（ハンマー・銃弾） vs ボスの各部位の当たり判定
	// =========================================================================
		// プレイヤーの武器とボスの各部位を判定する
	for (int partIndex = 0; partIndex < kbossparts; ++partIndex)
	{
		BossParts& part = enemy.parts_[partIndex];
		// 無効な部位、HPが0の部位、当たり判定サイズがない部位はスキップ
		if (!part.isAlive || part.hp <= 0 ||
			part.size.x <= 0.0f || part.size.y <= 0.0f)
		{
			continue;
		}

		const Vector2 hitPos = enemy.GetPartHitPosition(part);

		const int armorBefore = part.armorHp;
		Vector2 contact{};

		if (player.CheckHammerHit(hitPos, part.size, partIndex, &contact))
		{
			const int hpBefore = part.hp;
			playPartHit(part.armorHp > 0);
			if (part.armorHp > 0)
			{
				const int damage = GetPartDamage(player.GetHammerDamage(10), partIndex);
				part.armorHp = part.armorHp > damage ? part.armorHp - damage : 0;
				part.isArmorNotBroken = (part.armorHp > 0);
				if (armorBefore > 0 && part.armorHp == 0)
				{
					part.armorBreakPoint = contact;
					part.armorBreakTimer = 22;
					if (!playedArmorBreak)
					{
						Novice::PlayAudio(GameAudio::armorBreak, 0, 0.50f);
						playedArmorBreak = true;
					}
				}
			}
			else
			{
				const int damage = GetPartDamage(player.GetHammerDamage(3), partIndex);
				part.hp = part.hp > damage ? part.hp - damage : 0;
				player.HealFromHammerHit();
			}
			part.hitPoint = contact;
			part.hitTimer = 10.0f;
			enemy.RecordPartHit(partIndex, hpBefore, contact, true);
			if (enemy.state_ == EnemyState::Dying) { return; }
		}

		// 同じ部位に重なった弾を一発ずつ処理する
		while (part.hp > 0 && player.CheckBulletHit(hitPos, part.size, &contact))
		{
			const int hpBefore = part.hp;
			playPartHit(part.armorHp > 0);
			if (part.armorHp > 0)
			{
				const int damage = GetPartDamage(3, partIndex);
				part.armorHp = part.armorHp > damage ? part.armorHp - damage : 0;
				part.isArmorNotBroken = (part.armorHp > 0);
				if (armorBefore > 0 && part.armorHp == 0)
				{
					part.armorBreakPoint = contact;
					part.armorBreakTimer = 22;
					if (!playedArmorBreak)
					{
						Novice::PlayAudio(GameAudio::armorBreak, 0, 0.50f);
						playedArmorBreak = true;
					}
				}
			}
			else
			{
				const int damage = GetPartDamage(25, partIndex);
				part.hp = part.hp > damage ? part.hp - damage : 0;
			}
			part.hitPoint = contact;
			part.hitTimer = 10.0f;
			enemy.RecordPartHit(partIndex, hpBefore, contact, false);
			if (enemy.state_ == EnemyState::Dying) { return; }
		}
	}
	// =========================================================================
	// 2. ボスの衝撃波（前脚叩きつけ時の地走り岩） vs プレイヤーの当たり判定
	// =========================================================================
	if (enemy.waveAge_ >= 0 && !enemy.waveHitPlayer_)
	{
		const Vector2 pos = player.GetHurtboxPosition();
		const Vector2 size = player.GetHurtboxSize();
		const float feetY = pos.y + size.y;

		const bool inWaveHeight =
			feetY >= enemy.kGroundY - enemy.kWaveHeight &&
			pos.y < enemy.kGroundY;

		if (inWaveHeight)
		{
			const float distance =
				static_cast<float>(enemy.waveAge_) * enemy.kWaveSpeed;

			for (int direction = -1; direction <= 1; direction += 2)
			{
				const float x =
					enemy.waveOrigin_.x + static_cast<float>(direction) * distance;

				if (x < 0.0f || x > kRoomWidth)
				{
					continue;
				}
				//転がる岩に当たったときのプレイヤーのノックバック　上に飛んでく
				if (pos.x < x + enemy.kWaveHalfWidth &&
					pos.x + size.x > x - enemy.kWaveHalfWidth)
				{
					enemy.waveHitPlayer_ = true;
					player.Damage(15, static_cast<float>(direction) * 8.0f, -15.0f);
					break;
				}
			}
		}
	}

	// =========================================================================
	// 3. ボスの通常攻撃（噛みつき・体当たり・尻尾・突進） vs プレイヤーの当たり判定
	// =========================================================================
	// ボスの攻撃円とプレイヤーの腰から足までの矩形を判定する
	const AttackHitbox& attack = enemy.attackHitbox_;
	if (enemy.state_ != EnemyState::Attack ||
		!attack.isActive || enemy.hasHitPlayer_)
	{
		return;
	}

	const Vector2 pos = player.GetHurtboxPosition();
	const Vector2 size = player.GetHurtboxSize();

	const float nearX = std::fmax(pos.x, std::fmin(attack.center.x, pos.x + size.x));
	const float nearY = std::fmax(pos.y, std::fmin(attack.center.y, pos.y + size.y));
	const float dx = attack.center.x - nearX;
	const float dy = attack.center.y - nearY;
	//通常攻撃を負った際のプレイヤーのノックバック　横に吹っ飛ぶ
	if (dx * dx + dy * dy <= attack.radius * attack.radius)
	{
		enemy.hasHitPlayer_ = true;

		const float knockbackX =
			player.GetCenter().x < attack.center.x ? -8.0f : 15.0f;

		player.Damage(10, knockbackX, -5.0f);
	}
}