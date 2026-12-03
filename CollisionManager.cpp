#include "CollisionManager.h"
#include "Player.h"
#include "Enemy.h"
#include <cmath>

void CollisionManager::CheckPlayerAndBoss(Player& player, Enemy& enemy)
{
    if (player.IsDead())
    {
        return;
    }

    // プレイヤーの武器とボスの各部位を判定する
    for (int partIndex = 0; partIndex < kbossparts; ++partIndex)
    {
        BossParts& part = enemy.parts_[partIndex];
        if (!part.isAlive || part.hp <= 0 ||
            part.size.x <= 0.0f || part.size.y <= 0.0f)
        {
            continue;
        }

        const Vector2 hitPos = {
            part.position.x + part.hitOffset.x,
            part.position.y + part.hitOffset.y
        };

        if (player.CheckHammerHit(hitPos, part.size, partIndex))
        {
            if (part.armorHp > 0)
            {
                const int damage = player.GetHammerDamage(10);
                part.armorHp = part.armorHp > damage ? part.armorHp - damage : 0;
                part.isArmorNotBroken = (part.armorHp > 0);
            }
            else
            {
                const int damage = player.GetHammerDamage(3);
                part.hp = part.hp > damage ? part.hp - damage : 0;
                player.HealFromHammerHit();
            }

            part.hitTimer = 10.0f;
        }

        // 同じ部位に重なった弾を一発ずつ処理する
        while (part.hp > 0 && player.CheckBulletHit(hitPos, part.size))
        {
            if (part.armorHp > 0)
            {
                part.armorHp = part.armorHp > 3 ? part.armorHp - 3 : 0;
                part.isArmorNotBroken = (part.armorHp > 0);
            }
            else
            {
                part.hp = part.hp > 25 ? part.hp - 25 : 0;
            }

            part.hitTimer = 10.0f;
        }
    }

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

    if (dx * dx + dy * dy <= attack.radius * attack.radius)
    {
        enemy.hasHitPlayer_ = true;

        const float knockbackX =
            player.GetCenter().x < attack.center.x ? -8.0f : 8.0f;

        player.Damage(10, knockbackX, -5.0f);
    }
}