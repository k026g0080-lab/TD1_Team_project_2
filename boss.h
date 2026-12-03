#pragma once
#include "player.h" // プレイヤーのビーム情報・座標を受け取るため
#include "map.h"    // マップの当たり判定・弱点タイル(2)を受け取るため

class Boss {
public:
	// 初期化
	void Initialize();

	// 更新（マップの当たり判定・プレイヤー接近制限・HP割合別行動・弱点ギミック・ビーム当たり判定を行う）
	void Update(Player& player, Map& map);

	// 描画
	void Draw();

	// 生存しているか
	bool IsAlive() const { return isAlive_; }

	// 弱点（バリア）展開中か
	bool HasBarrier() const { return hasBarrier_; }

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
	// ボスの行動パターン（ステート）
	enum class State {
		Normal,   // 通常移動
		Charge,   // チャージ中（予兆）
		Attack,   // 攻撃中
		Cooldown  // 攻撃後の硬直
	};

	// 各弱点タイル（2）ごとの状態
	struct WeakSpot {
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

	// HP割合（75% / 50% / 25%）に応じてフェーズと行動パターンを更新
	void UpdateBehaviorByHp(const Map* map = nullptr);

	// 弱点フェーズ（1:75%, 2:50%, 3:25%）を開始し、マップ上の全 '2' に弱点を配置
	void StartWeakPhase(int phase, Player& player, Map& map);

	// マップ上の弱点タイル '2' から全弱点座標を同期
	void SyncWeaknessesFromMap(const Map& map);

	// 残っている弱点の数
	int GetRemainingWeakCount() const;

	// マップ切替時にボスを右側エリアの安全な空き位置へ配置し、スタックを防ぐ
	void PlaceOnRightSafePosition(const Map& map);

	// 指定矩形がマップの固体タイルと重なっているか判定
	bool IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const;

	// 矩形とマップ壁の当たり判定・押し戻し（X軸・Y軸）
	bool ResolveMapCollisionX(float& boxX, float& boxY, float boxW, float boxH, float velX, const Map& map);
	bool ResolveMapCollisionY(float& boxX, float& boxY, float boxW, float boxH, float velY, const Map& map);

	// 静止中・重なり中に壁へめり込んだ場合の押し出し処理（スタック回避付き）
	void ResolveOverlapWithMap(float& boxX, float& boxY, float boxW, float boxH, const Map& map);

	// プレイヤーのビームでボスの追尾弾を相殺する
	void CancelHomingBulletsByBeam(const Player& player, float beamHalfWidth);

	// 内部状態の整合性チェック
	void SanitizeState();

	// ボスの座標・サイズ
	float x_ = 1500.0f;
	float y_ = 400.0f;
	float width_ = 160.0f;
	float height_ = 160.0f;

	// 横移動時のX座標可動範囲（右側エリア中心）
	float minX_ = 1120.0f;
	float maxX_ = 1660.0f;

	// プレイヤーがボスのそばに行けないようにする接近制限ライン（攻撃は通過する）
	float keepOutMarginX_ = 220.0f; // ボス左右の接近制限距離
	float keepOutMarginY_ = 120.0f; // ボス上下の接近制限距離

	// 移動用
	float speedX_ = 0.0f;
	float speedY_ = 4.0f;

	// ステータス
	int maxHp_ = 1000;
	int hp_ = 1000;
	bool isAlive_ = true;

	// HP割合（100% / 75% / 50% / 25%）ごとの行動フェーズ管理
	int hpPhase_ = 0;
	bool mapChangeRequested_ = false;
	int chargeDuration_ = 90;
	int attackDuration_ = 90;
	int cooldownDuration_ = 60;
	int normalDuration_ = 180;
	int burstCountPerShot_ = 1;

	// 弱点（バリア）ギミック用（HP 75% / 50% / 25% 以下で順次発動）
	bool hasBarrier_ = false;
	int barrierPhase_ = 0;          // 0:なし, 1:75%, 2:50%, 3:25%
	int clearedBarrierCount_ = 0;   // 完全破壊した弱点フェーズの数
	bool phase1Triggered_ = false;
	bool phase2Triggered_ = false;
	bool phase3Triggered_ = false;
	int barrierTimer_ = 0;
	float barrierPadding_ = 24.0f;

	// バリア突入時にプレイヤーを移動させる左エリアの基準座標
	float barrierPlayerSpawnX_ = 180.0f;
	float barrierPlayerSpawnY_ = 520.0f;

	// マップ切替時にボスを配置する右側エリアの基準座標
	float rightSpawnX_ = 1480.0f;
	float rightSpawnY_ = 400.0f;

	// マップの '2' に配置される複数弱点
	WeakSpot weakSpots_[kMaxWeakSpots] = {};
	int weakSpotCount_ = 0;
	int weakMaxHpPerSpot_ = 40;

	// ダメージ演出（被弾時に一瞬白く光らせる用）
	int damageTimer_ = 0;

	// ステート管理
	State state_ = State::Normal; // 現在の状態
	int stateTimer_ = 0;          // 状態ごとの残り時間フレーム

	// ビーム攻撃用
	float beamHeight_ = 100.0f;   // ボスビームの太さ（高さ）

	// 追尾弾用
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

	// 追尾弾の設定（HPフェーズ・バリアフェーズで変化）
	float bulletSpeed_ = 8.0f;
	float bulletRadius_ = 20.0f;
	float homingStrength_ = 0.08f;

	// 追尾弾の発射間隔
	int shootInterval_ = 15;
	int shootTimer_ = 0;

	// チャージ時のターゲット座標記録用
	float targetX_ = 0.0f;
	float targetY_ = 0.0f;
};