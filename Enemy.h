#pragma once
#include "Vector2.h"
#include "Cooldown.h"

enum class EnemyAtteck
{
	Normal,
	Rush,
	Tellslam,
	ForelegsSlam,
	ShoulderBash,
	RetreatDash,
	bite
};

enum class EnemyState
{
	Idle,
	Chase,
	Attack,
	Stunned,
	Dying,
	Dead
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

	int bodyFlashTexture = -1;   // 生身の白いシルエット
	int armorFlashTexture = -1;  // 装甲の白いシルエット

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

	Vector2 hitPoint{};
	Vector2 fleshHitPoint{};
	int fleshHitTimer = 0;
	Vector2 armorBreakPoint{};
	int armorBreakTimer = 0;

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
	void Update(Vector2 playerCenter);

	// 描画
	void Draw(Vector2 camera, bool showDebug) const;
	//移動
	void Move(const Vector2& delta);

	void Attack(EnemyAtteck attack);
	// 攻撃の当たり判定をチェックする関数
	int CheckHitParts(const Vector2& attackPos, float attackRadius);

	Vector2 GetWallShakeOffset()const;

	bool IsDeathFinished() const { return state_ == EnemyState::Dead; }

private:
	Vector2 worldPosition_ = { 0.0f, 0.0f };//ワールド座標

	Vector2 velocity_ = { 0.0f, 0.0f };//速度

	Vector2 localPosition_ = { 0.0f, 0.0f };//親からの相対座標

	float localAngle = 0.0f; // 親からの相対角度

	BossParts parts_[kbossparts] = {};

	float animTimer_ = 0.0f;
	// 攻撃のヒットボックス

	bool facingRight_ = false; // 向き 右:true 左:false

	static constexpr float kRetreatDistance = 288.0f;
	static constexpr int kRetreatCooldown = 420;
	int retreatWait_ = 0;
	float retreatDirection_ = 1.0f;
	int turnFrames_ = 0; // 背後に回られてから振り向くまでの時間

	float FacingX(float x)const;
	Vector2 GetPartHitPosition(const BossParts& part)const;

	float walkPhase_ = 0.0f;  // 実際に進んだ距離に合わせて足を動かす
	int footstepCooldown_ = 0;
	float gaitWeight_ = 0.0f; // 停止時に足をゆっくり元の位置へ戻す

	AttackHitbox attackHitbox_{}; // 現在の攻撃当たり判定（複数必要なら配列にする）
	bool hasHitPlayer_ = false; // 1回の攻撃で多段ヒットするのを防ぐフラグ

	// 行動状態
	EnemyState state_ = EnemyState::Idle;

	// 攻撃種類
	EnemyAtteck currentAttack_ = EnemyAtteck::Normal;
	bool isFollowUp_ = false;

	void StartAttack(EnemyAtteck attack, bool followUp);
	void TryFollowUp(Vector2 playerCenter, bool underBelly, float torsoY);
	// 攻撃クールダウン
	Cooldown attackCooldown_{ 120 };
	static constexpr int kSlamCooldownFrames = 240;
	Cooldown slamCooldown_{ kSlamCooldownFrames };
	Vector2 slamFootOrigins_[2]{};  // 立ち上がる直前の左右の足の位置

	// 攻撃アニメーションタイマー
	float attackTimer_ = 0.0f;

	float rushStartX_ = 0.0f;   // 突進開始時の胴体の座標
	float rushTargetX_ = 0.0f;  // 突進の目標座標
	static constexpr float kRushPassDistance_ = 350.0f; // プレイヤーを通り過ぎる距離

	float speed = 2.5f;

	int wallShakeTimer_ = 0; // 壁にぶつかったときの振動タイマー

	static constexpr float kGroundY = 600.0f;
	static constexpr float kWaveSpeed = 12.0f;
	static constexpr float kWaveHalfWidth = 18.0f;
	static constexpr float kWaveHeight = 34.0f;

	int actionFrame_ = 0;


	int rockTexture_ = -1;
	Vector2 waveOrigin_{};
	int waveAge_ = -1;// -1 は衝撃波が出ていない状態
	bool waveHitPlayer_ = false;

	void ResetLocalPose();
	void UpdateSlamPose();
	void DrawShockwave(Vector2 camera) const;
	

	static constexpr int kBossMaxHp = 300;
	static constexpr int kHeadHitsToStun = 5;

	int bossHp_ = kBossMaxHp;
	int headHits_ = 0;
	bool headHitThisSwing_ = false;

	void RecordPartHit(int index, int hpBefore, Vector2 contact, bool hammer);
	void BeginReaction(EnemyState next);
	void UpdateReactionPose();

};

