#pragma once

#include "player.h"

class Enemy {
public:
	// shootDelay: 最初の弾を撃つまでのフレーム数
	void Initialize(float x, float y, int shootDelay = 60);

	void Update(Player& player, const Map& map);

	void Draw();

	bool IsAlive() const {
		return isAlive_;
	}

	// 生成に失敗した敵などを無効にする
	void Disable() {
		isAlive_ = false;
		for (int i = 0; i < kMaxBullets; i++) {
			bullets_[i].isActive = false;
		}
	}

	// HPを保ったまま別の場所へ移す（マップ切り替え用）
	void Relocate(float x, float y);

	float GetX() const { return x_; }
	float GetY() const { return y_; }

	// 指定座標が敵の内部にあるか調べる
	bool ContainsPoint(float x, float y) const {
		return isAlive_ &&
			x >= x_ &&
			x <= x_ + width_ &&
			y >= y_ &&
			y <= y_ + height_;
	}

	// プレイヤーのビームで敵弾を相殺する
	void CancelBulletsByBeam(const Player& player, float beamHalfWidth = 6.0f);

private:
	// 敵の位置とサイズ
	float x_ = 0.0f;
	float y_ = 0.0f;

	float width_ = 64.0f;
	float height_ = 64.0f;

	// HP（出現するまでは false）
	int hp_ = 30;
	bool isAlive_ = false;

	// 被弾演出
	int damageTimer_ = 0;

	// 雑魚敵の画像
	int enemyTexture_ = -1;
	int enemyBulletTexture_ = -1;

	// アニメーション管理
	int animationFrame_ = 0;
	int animationTimer_ = 0;

	// アニメーション設定
	static const int kEnemySpriteSize = 64;
	static const int kEnemyAnimationFrames = 6;

	int animationInterval_ = 6;

	// 攻撃用の弾
	struct EnemyBullet {
		float x = 0.0f;
		float y = 0.0f;
		float velocityX = 0.0f;
		float velocityY = 0.0f;
		float radius = 12.0f;
		bool isActive = false;
	};

	static const int kMaxBullets = 5;

	EnemyBullet bullets_[kMaxBullets]{};

	// 空中の往復移動
	float anchorX_ = 0.0f;    // 往復の中心
	float anchorY_ = 0.0f;
	float moveDirection_ = 1.0f;
	float moveSpeed_ = 2.5f;  // 横移動の速さ
	float moveRange_ = 128.0f; // 中心から左右に動く幅
	float floatHeight_ = 24.0f; // 上下に揺れる幅
	int floatTimer_ = 0;

	void Move(const Map& map);
	bool IsBlocked(float x, float y, const Map& map) const;

	// 攻撃設定
	float bulletSpeed_ = 6.0f;
	float bulletRadius_ = 12.0f;

	int shootInterval_ = 90;
	int shootTimer_ = 0;

	// ビームとの当たり判定
	bool CheckBeamCollision(
		float x1,
		float y1,
		float x2,
		float y2
	) const;
};