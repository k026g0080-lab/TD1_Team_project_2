#pragma once
#include "player.h"
#include "map.h"
#include "HPBar.h"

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

#ifdef _DEBUG
	// デバッグ用：ボスを即座に撃破する
	void DebugKill() {
		hp_ = 0;
		isAlive_ = false;
	}
#endif

	// ボスの中心座標を取得
	float GetCenterX() const {
		return x_ + width_ / 2.0f;
	}

	float GetCenterY() const {
		return y_ + height_ / 2.0f;
	}

	// ボスの描画サイズを取得
	float GetDrawSize() const {
		return bossDrawSize_;
	}

	// ボスの白色シルエット画像
	int bossWhiteTexture_ = -1;

	int downStartWhiteTexture_ = -1;
	int downLoopWhiteTexture_ = -1;

	// 弱点（バリア）展開中か
	bool HasBarrier() const { return hasBarrier_; }

	// スタン中か
	bool IsStunned() const { return stunTimer_ > 0; }

	// HPバー
	HPBar hpBar_;

	// 現在の弱点フェーズ（0:未発動, 1:75%弱点, 2:50%弱点, 3:25%弱点）
	int GetBarrierPhase() const { return barrierPhase_; }

	// 現在のHP行動フェーズ（0:100%〜75%超, 1:75%以下〜50%超, 2:50%以下〜25%超, 3:25%以下）
	int GetHpPhase() const { return hpPhase_; }

	// マップ変更時にボスを定位置へ戻す（壁に重なる場合は一番近い空き位置）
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

	// HPが閾値（75% / 50% / 25%）を下回っていれば弱点フェーズを開始する。開始したら true
	bool TryStartWeakPhase(Player& player, Map& map);

	// 残っている弱点の数
	int GetRemainingWeakCount() const;
	void PlaceOnRightSafePosition(const Map& map);

	// 右側エリアのランダムな空き位置へワープする
	void WarpToRandomPosition(const Player& player, const Map& map);
	bool IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const;
	void ResolveOverlapWithMap(float& boxX, float& boxY, float boxW, float boxH, const Map& map);
	void CancelHomingBulletsByBeam(const Player& player, float beamHalfWidth);
	void SanitizeState();

	// ===== 攻撃パターン =====
	// 攻撃の種類（Normal → 攻撃 → Cooldown の「攻撃」の中身）
	enum class AttackType {
		Bullets, // 弾の連射（破壊可能）
		Beam,    // チャージビーム
		Spikes,  // 地面から棘
		Bombs,   // 時限爆弾（HP50%以降）
		Strikes  // 円形の爆撃（予測円が出てから爆発。HP75%以降）
	};

	// 円形爆撃（予測円 → 爆発）
	struct Strike {
		float x = 0.0f;       // 中心X
		float y = 0.0f;       // 中心Y
		int timer = 0;        // 出現してからの経過フレーム
		int warnFrames = 60;  // 予測円の表示時間
		bool isActive = false;
	};

	// 地面から生える棘
	struct Spike {
		float x = 0.0f;        // 中心X
		float groundY = 0.0f;  // 床の上面Y（棘の根元）
		int timer = 0;         // 出現してからの経過フレーム
		int warnFrames = 60;   // 予兆の長さ
		bool isActive = false;
	};

	// 時限爆弾（ゆっくり飛ぶ大きな弾）
	struct Bomb {
		float x = 0.0f;
		float y = 0.0f;
		float velocityX = 0.0f;
		float velocityY = 0.0f;
		float radius = 36.0f;
		int timer = 0; // 爆発までの残りフレーム
		int hp = 4;    // ビームを何発当てると壊れるか
		bool isActive = false;
	};

	// 爆発エフェクト兼ダメージ判定
	struct Explosion {
		float x = 0.0f;
		float y = 0.0f;
		int timer = 0;
		bool hasHit = false;
		bool isActive = false;
	};

	static const int kMaxSpikes = 16;
	static const int kMaxBombs = 8;
	static const int kMaxExplosions = 8;
	static const int kMaxStrikes = 12;

	// 次の攻撃を選んで開始する（Normal の終わりに呼ぶ）
	void BeginNextAttack(Player& player);

	// 攻撃ごとの更新（State::Attack 中に毎フレーム呼ぶ）
	void UpdateBulletAttack(Player& player);
	void UpdateBeamAttack(Player& player);
	void UpdateSpikeAttack(Player& player, const Map& map);
	void UpdateStrikeAttack(Player& player);

	// 円形爆撃の生成・更新
	void SpawnStrike(const Player& player);
	void UpdateStrikes(Player& player);

	// 弾・棘・爆弾の生成
	void FireBulletVolley(const Player& player);
	void SpawnSpike(const Player& player, const Map& map);
	void LaunchBombs(const Player& player);

	// 棘・爆弾・爆発の更新（攻撃状態に関係なく毎フレーム）
	void UpdateSpikes(Player& player);
	void UpdateBombs(Player& player, const Map& map);
	void UpdateExplosions(Player& player);
	void DetonateBomb(int index);

	// プレイヤーのビームで 弾 / 爆弾 を壊す
	void DestroyProjectilesByPlayerBeam(Player& player);

	// 棘・爆弾・爆発をすべて消す（マップ切り替え時など）
	void ClearHazards();

	// ビームの現在の角度（ラジアン。π = 真左）
	float GetBeamAngle() const;

	// ビームの発射位置
	float GetBeamStartX() const;

	// 棘の現在の高さ（予兆中・引っ込み後は 0）
	float GetSpikeHeight(const Spike& spike) const;

	// 攻撃まわりの描画
	void DrawBeamEffects() const;
	void DrawSpikes() const;
	void DrawStrikes() const;
	void DrawBombs() const;
	void DrawExplosions() const;

	// ボスの座標・サイズ
	float x_ = 1500.0f;
	float y_ = 400.0f;
	float width_ = 160.0f;
	float height_ = 160.0f;

	float minX_ = 1120.0f;
	float maxX_ = 1660.0f;

	int maxHp_ = 1500;
	int hp_ = 1500;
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

	// マップの '2' に配置される複数弱点
	WeakSpot weakSpots_[kMaxWeakSpots]{};
	int weakSpotCount_ = 0;
	int weakMaxHpPerSpot_ = 40;

	int damageTimer_ = 0;

	State state_ = State::Normal;
	int stateTimer_ = 0;

	float beamHeight_ = 100.0f;

	struct HomingBullet {
		float x = 0.0f;
		float y = 0.0f;
		float velocityX = 0.0f;
		float velocityY = 0.0f;
		float radius = 20.0f;
		int life = 0; // 残り寿命（フレーム）
		bool isActive = false;
	};

	static const int kMaxHomingBullets = 64;
	HomingBullet bullets_[kMaxHomingBullets]{};

	float bulletSpeed_ = 8.0f;
	float bulletRadius_ = 20.0f;
	float homingStrength_ = 0.08f;

	int shootInterval_ = 15;
	int shootTimer_ = 0;

	float targetX_ = 0.0f;
	float targetY_ = 0.0f;

	// ===== 攻撃パターン用 =====
	AttackType attackType_ = AttackType::Bullets;     // 今の攻撃
	AttackType lastAttackType_ = AttackType::Bullets; // 直前の攻撃（連続回避用）

	// 弾の2連射用
	int repeatPending_ = 0; // 追加で撃つ残り回数
	int repeatTimer_ = 0;   // 次の追加弾までのフレーム

	// ビーム掃射用（HP25%以下）
	bool beamIsSweep_ = false;
	bool sweepFromAbove_ = true; // true:斜め上から / false:斜め下から

	// 棘用
	Spike spikes_[kMaxSpikes]{};
	int spikeRemaining_ = 0;   // これから生やす回数
	int spikeSpawnTimer_ = 0;  // 次に生やすまでのフレーム

	// 円形爆撃用
	Strike strikes_[kMaxStrikes]{};
	int strikeRemaining_ = 0;   // これから落とす回数
	int strikeSpawnTimer_ = 0;  // 次に落とすまでのフレーム

	// 爆弾用
	Bomb bombs_[kMaxBombs]{};
	Explosion explosions_[kMaxExplosions]{};

	// マップ切り替え検知・描画用テクスチャ
	int lastShiftCount_ = -1;
	int whiteTexture_ = -1;

	// ワープ演出
	static const int kWarpEffectFrames = 20;
	int warpEffectTimer_ = 0;
	float warpFromX_ = 0.0f; // ワープ前の中心座標
	float warpFromY_ = 0.0f;
	float warpToX_ = 0.0f;
	float warpToY_ = 0.0f;

	// ボスの画像
	int bossTexture_ = -1;

	// ダウン・バリア画像
	int downStartTexture_ = -1;
	int downLoopTexture_ = -1;
	int barrierTexture_ = -1;

	// 攻撃・弱点リソース
	int beamStartTexture_ = -1;
	int beamLoopTexture_ = -1;
	int weakPointTexture_ = -1;
	int bossBulletTexture_ = -1;
	int spikeTexture_ = -1;
	int bombTexture_ = -1;
	int hazardSmokeTexture_ = -1;

	// 攻撃予告画像
	int spikeWarningTexture_ = -1;
	int beamWarningTexture_ = -1;

	struct HazardParticle {
		float x, y, vx, vy, size, angle, spin;
		int life, maxLife;
		bool smoke;
	};
	HazardParticle hazardParticles_[512]{};
	void SpawnHazardParticles(float x, float y, bool smoke);
	void UpdateHazardParticles();
	void DrawHazardParticles() const;

	// ビーム発射時
	static const int kBeamStartFrames = 5;
	static const int kBeamStartWidth = 1920;
	static const int kBeamStartHeight = 128;
	static const int kBeamStartInterval = 3;

	// ビーム発射中
	static const int kBeamLoopFrames = 6;
	static const int kBeamLoopWidth = 1920;
	static const int kBeamLoopHeight = 129;
	static const int kBeamLoopInterval = 4;

	// ダウン開始アニメーション
	static const int kDownStartFrames = 8;
	static const int kDownStartSpriteSize = 400;
	static const int kDownStartInterval = 5;

	// ダウン中アニメーション
	static const int kDownLoopFrames = 11;
	static const int kDownLoopSpriteSize = 400;
	static const int kDownLoopInterval = 6;

	// バリアのフェードイン
	float barrierAlpha_ = 0.0f;
	float barrierFadeSpeed_ = 0.05f;
	float barrierMaxAlpha_ = 0.35f;

	// バリアの回転
	float barrierAngle_ = 0.0f;
	float barrierRotateSpeed_ = 0.005f;

	// ボスの基本描画サイズ
	float bossDrawSize_ = 300.0f;

	// ビームの発射位置の微調整
	float beamOffsetX_ = 0.0f;

	// ぶよぶよする演出
	float wobbleAngle_ = 0.0f;
	float wobbleSpeed_ = 0.045f;
	float wobbleAmount_ = 0.035f;

	// 被弾シェイク
	int hitEffectTimer_ = 0;
	int hitEffectDuration_ = 12;

	float hitShakePower_ = 5.0f;
	float hitShakeX_ = 0.0f;
	float hitShakeY_ = 0.0f;

	// アニメーション管理
	int animationFrame_ = 0;
	int animationTimer_ = 0;

	// アニメーション設定
	static const int kBossSpriteSize = 400;
	static const int kBossAnimationFrames = 5;

	int animationInterval_ = 8;
};