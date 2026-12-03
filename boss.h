#pragma once
#include "player.h"
#include "map.h"

class Boss {
public:
	// 初期化
	void Initialize();
	// 更新
	void Update(Player& player, Map& map);
	// 描画
	void Draw();

	// 生存しているか
	bool IsAlive() const { return isAlive_; }

	// 弱点（バリア）展開中か
	bool HasBarrier() const { return hasBarrier_; }

	// スタン中か
	bool IsStunned() const { return stunTimer_ > 0; }

	// 現在の弱点フェーズ（0:未発動, 1:75%弱点, 2:50%弱点, 3:25%弱点）
	int GetBarrierPhase() const { return barrierPhase_; }

	// 現在のHP行動フェーズ（0:100%〜75%超, 1:75%以下〜50%超, 2:50%以下〜25%超, 3:25%以下）
	int GetHpPhase() const { return hpPhase_; }

	// マップ変更時にボスを右側エリアの安全な位置へ配置（スタック防止）
	void NotifyMapChanged(const Map& map) {
		PlaceOnRightSafePosition(map);
	}

	// 弱点出現状態またはHPフェーズが切り替わった瞬間に true を返す
	bool ConsumeMapChangeRequest() {
		if (mapChangeRequested_) {
			mapChangeRequested_ = false;
			return true;
		}
		return false;
	}

private:
	enum class State {
		Normal,
		Charge,
		Attack,
		Cooldown,
		Stun
	};

	struct WeakSpot {
		int gridCol = -1;
		int gridRow = -1;
		float x = 0.0f;
		float y = 0.0f;
		float width = 64.0f;
		float height = 64.0f;
		int hp = 40;
		int maxHp = 40;
		int hitFlashTimer = 0;
		int hitCooldown = 0;
		bool isAlive = false;
	};

	static const int kMaxWeakSpots = 16;
	static const int kStunDurationFrames = 300; // 60fps換算で5秒
	static constexpr float kStunDamageMultiplier = 1.3f;

	void UpdateBehaviorByHp(const Map* map = nullptr);
	void StartWeakPhase(int phase, Player& player, Map& map);
	void SyncWeaknessesFromMap(const Map& map);
	int GetRemainingWeakCount() const;
	void PlaceOnRightSafePosition(const Map& map);
	bool IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const;
	bool ResolveMapCollisionX(float& boxX, float& boxY, float boxW, float boxH, float velX, const Map& map);
	bool ResolveMapCollisionY(float& boxX, float& boxY, float boxW, float boxH, float velY, const Map& map);
	void ResolveOverlapWithMap(float& boxX, float& boxY, float boxW, float boxH, const Map& map);
	void CancelHomingBulletsByBeam(const Player& player, float beamHalfWidth);
	void SanitizeState();

	float x_ = 1500.0f;
	float y_ = 400.0f;
	float width_ = 160.0f;
	float height_ = 160.0f;

	float minX_ = 1120.0f;
	float maxX_ = 1660.0f;

	float keepOutMarginX_ = 220.0f;
	float keepOutMarginY_ = 120.0f;

	float speedX_ = 0.0f;
	float speedY_ = 4.0f;

	int maxHp_ = 1000;
	int hp_ = 1000;
	bool isAlive_ = true;

	int hpPhase_ = 0;
	bool mapChangeRequested_ = false;
	bool pendingMapChangeAfterStun_ = false;
	int stunTimer_ = 0;

	int chargeDuration_ = 90;
	int attackDuration_ = 90;
	int cooldownDuration_ = 60;
	int normalDuration_ = 180;
	int burstCountPerShot_ = 1;

	bool hasBarrier_ = false;
	int barrierPhase_ = 0;
	int clearedBarrierCount_ = 0;
	bool phase1Triggered_ = false;
	bool phase2Triggered_ = false;
	bool phase3Triggered_ = false;
	int barrierTimer_ = 0;
	float barrierPadding_ = 24.0f;

	float barrierPlayerSpawnX_ = 180.0f;
	float barrierPlayerSpawnY_ = 520.0f;

	float rightSpawnX_ = 1480.0f;
	float rightSpawnY_ = 400.0f;

	WeakSpot weakSpots_[kMaxWeakSpots] = {};
	int weakSpotCount_ = 0;
	int weakMaxHpPerSpot_ = 40;

	int damageTimer_ = 0;

	State state_ = State::Normal;
	int stateTimer_ = 0;

	float beamHeight_ = 100.0f;

	struct HomingBullet {
		float x;
		float y;
		float velocityX;
		float velocityY;
		float radius;
		bool isActive;
	};

	static const int kMaxHomingBullets = 16;
	HomingBullet bullets_[kMaxHomingBullets] = {};

	float bulletSpeed_ = 8.0f;
	float bulletRadius_ = 20.0f;
	float homingStrength_ = 0.08f;

	int shootInterval_ = 15;
	int shootTimer_ = 0;

	float targetX_ = 0.0f;
	float targetY_ = 0.0f;
};