#pragma once
#include "map.h"
#include <algorithm>

class Enemy;

struct BeamSegment {

	float startX;
	float startY;

	float endX;
	float endY;

	float startX = 0.0f;
	float startY = 0.0f;

	float endX = 0.0f;
	float endY = 0.0f;
 
};

struct Bullet {
	static const int kMaxReflections = 5;

	// 最初のビーム + 反射後の5本

	BeamSegment segments[kMaxReflections + 1];

	// 実際に使用している線分の数
	int segmentCount;

	// 表示時間
	int timer;

	// 発射したフレームかどうか
	bool isNewShot = false;

	bool isActive;

	BeamSegment segments[kMaxReflections + 1] = {};

	// 実際に使用している線分の数
	int segmentCount = 0;

	// 表示時間
	int timer = 0;

	// 発射したフレームかどうか
	bool isNewShot = false;

	bool isActive = false;
};

class Player {
public:
	// 初期化
	void Initialize();

	// 更新
	void Update(
		const char* keys,
		const char* preKeys,
		const Map& map,
		Enemy enemies[],
		int enemyCount
	);
	// 描画
	void Draw();

	// マップ切り替え時に指定量だけ移動
	void ShiftBy(float offsetX, float offsetY, const Map& map);

	// マップ切り替え時に左側エリアの安全な空き位置へ移動（スタック防止）
	void WarpToLeftSafePosition(const Map& map, float spawnX = 180.0f, float spawnY = 500.0f);

	// 被弾時
	void OnHit() {
		if (invincibleTimer_ > 0 || isDead_) {
			return;
		}

		hp_--;
		invincibleTimer_ = invincibleDuration_;

		if (hp_ <= 0) {
			hp_ = 0;
			isDead_ = true;
		}
	}

	// 死亡したか
	bool IsDead() const { return isDead_; }

	// 弾の設定
	static const int kMaxBullets = 100;

	Bullet bullets_[kMaxBullets] = {};

	// ビームの最大射程
	float beamRange_ = 2000.0f;

	// ビームの初期の太さ
	float beamWidth_ = 12.0f;

	// ビームの表示時間
	int beamDuration_ = 8;

	// ビーム1ヒットあたりの攻撃力
	int beamDamage_ = 7;

	// 連射間隔
	int shotInterval_ = 15;

	// 次の発射までの時間
	int shotTimer_ = 0;

	// 最大反射回数
	int maxReflections_ = 5;

	// 座標・サイズ取得用ゲッター
	float GetX() const { return x_; }
	float GetY() const { return y_; }
	float GetWidth() const { return width_; }
	float GetHeight() const { return height_; }

private:
	// 指定矩形がマップの固体タイルと重なっているか判定
	bool IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const;

	// 描画
	void Draw();

	// マップ切り替え時に指定量だけ移動
	void ShiftBy(float offsetX, float offsetY, const Map& map);

	// マップ切り替え時に左エリアへワープ
	void WarpToLeftArea(const Map& map, float targetX = 180.0f, float targetY = 500.0f);

	// 弾の設定
	static const int kMaxBullets = 100;
	Bullet bullets_[kMaxBullets] = {};

	// ビームの最大射程
	float beamRange_ = 2000.0f;

	// ビームの初期の太さ
	float beamWidth_ = 12.0f;

	// ビームの表示時間
	int beamDuration_ = 8;

	// ビーム1ヒットあたりの攻撃力
	int beamDamage_ = 7;

	// 連射間隔
	int shotInterval_ = 15;

	// 次の発射までの時間
	int shotTimer_ = 0;

	// 最大反射回数
	int maxReflections_ = 5;

	// 座標・サイズ取得用ゲッター
	float GetX() const { return x_; }
	float GetY() const { return y_; }
	float GetWidth() const { return width_; }
	float GetHeight() const { return height_; }

	// 座標設定（ボス接近制限押し戻し用）
	void SetPosition(float x, float y) {
		x_ = std::clamp(x, 0.0f, 1920.0f - width_);
		y_ = std::clamp(y, 0.0f, 1080.0f - height_);
	}

	// 被弾時
	void OnHit() {
		if (invincibleTimer_ > 0 || isDead_) {
			return;
		}

		hp_--;
		invincibleTimer_ = invincibleDuration_;

		if (hp_ <= 0) {
			hp_ = 0;
			isDead_ = true;
		}
	}

	// 死亡したか
	bool IsDead() const { return isDead_; }

private:
	// プレイヤーの座標
	float x_ = 200.0f;
	float y_ = 500.0f;

	// プレイヤーのサイズ
	float width_ = 64.0f;
	float height_ = 64.0f;

	// 移動速度
	float speed_ = 15.0f;

	// 死亡フラグ
	bool isDead_ = false;

	// HP
	int maxHp_ = 5;
	int hp_ = 5;

	// 無敵時間
	int invincibleTimer_ = 0;
	int invincibleDuration_ = 60;

	// ジャンプ・重力
	float velocityY_ = 0.0f;
	float gravity_ = 1.0f;
	float jumpPower_ = -30.0f;

	// 地面にいるか
	bool isGround_ = false;

	int beamTexture_ = -1;

	float aimAngle_ = 0.0f;
	float aimDistance_ = 100.0f;
	float aimSpeed_ = 30.0f;

	int preMouseX_ = 0;
	int preMouseY_ = 0;
	float aimX_ = 960.0f;
	float aimY_ = 540.0f;
	bool isMouseWarped_ = false;
};