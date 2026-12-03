#pragma once
#include "Vector2.h"
#include "Cooldown.h"

enum class EnemyAtteck
{
	Normal,
	Rush,
	Tellslam,
	ForelegsSlam,
	bite
};

enum class EnemyState {
	Idle,
	Chase,
	Attack
};
struct AttackHitbox {
	Vector2 center;  // ワールド座標での中心
	float radius;    // 半径
	bool isActive;   // 判定が有効かどうか
};

struct BossParts
{
	int armorTexture; // 防護のテクスチャ
	int bodyTexture;  // 生身のテクスチャ

	bool isAlive;       // 部位が生きているか
	bool isArmorNotBroken; // 装甲が壊れていないか

	Vector2 position;      // 	最終的な描画位置
	Vector2 localPosition; // 親からの相対位置
	Vector2 baseLocalPosition; //基準となる位置(動きの最初の位置の基準)
	Vector2 size;
	Vector2 hitOffset;

	float angle;           // 最終的な描画角度（ワールド角度）
	float localAngle;      // 親からの相対角度（関節を曲げる角度）
	float length;

	float hitTimer;

	int parentIndex;

	//ボスの状態
	int hp ;
	int maxHp;
	int armorHp ;
	int maxArmorHp ;
	bool isWeakPoint ; // 頭などの急所フラグ（必要なら）


};
const int kbossparts = 16;//ボスの部位
class Enemy
{
	friend class CollisionManager;
public:
	// 初期化
	void Initialize();

	// 更新
	void Update();

	// 描画
	void Draw(Vector2 camera)const;
	//移動
	void Move(const Vector2& delta);

	void Attack(EnemyAtteck attack);
	// 攻撃の当たり判定をチェックする関数
	int CheckHitParts(const Vector2& attackPos, float attackRadius);
private:
	Vector2 worldPosition_ = { 0.0f, 0.0f };//ワールド座標

	Vector2 velocity_ = { 0.0f, 0.0f };//速度

	Vector2 localPosition_ = { 0.0f, 0.0f };//親からの相対座標

	float localAngle = 0.0f; // 親からの相対角度

	BossParts parts_[kbossparts] = {};

	float animTimer_ = 0.0f;
	// 攻撃のヒットボックス

	AttackHitbox attackHitbox_; // 現在の攻撃当たり判定（複数必要なら配列にする）
	bool hasHitPlayer_ = false; // 1回の攻撃で多段ヒットするのを防ぐフラグ

	// 行動状態
	EnemyState state_ = EnemyState::Idle;

	// 攻撃種類
	EnemyAtteck currentAttack_ = EnemyAtteck::Normal;

	// 攻撃クールダウン
	Cooldown attackCooldown_{ 120 };

	// 攻撃アニメーションタイマー
	float attackTimer_ = 0.0f;

	float speed = 2.5f;

	float groundY_ = 620.0f;//地面のY座標(仮)
};

