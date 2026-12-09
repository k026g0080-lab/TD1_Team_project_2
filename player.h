#pragma once
#include "map.h"
#include "HPBar.h"
#include "SoundEffect.h"
#include "ClearEffect.h"
#include <algorithm>

class Enemy;

struct BeamSegment {
	float startX = 0.0f;
	float startY = 0.0f;
	float endX = 0.0f;
	float endY = 0.0f;
};

struct Bullet {
	static const int kMaxReflections = 5;

	// 最初のビーム + 反射後の5本
	BeamSegment segments[kMaxReflections + 1]{};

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

	void DrawMousePointer();

	// マップ切り替え時に指定量だけ移動
	void ShiftBy(float offsetX, float offsetY, const Map& map);

	// マップ切り替え時に左側エリアの安全な空き位置へ移動（スタック防止）
	void WarpToLeftSafePosition(const Map& map, float spawnX = 180.0f, float spawnY = 500.0f);

	// マップ切り替え時に左エリアへワープ
	void WarpToLeftArea(const Map& map, float targetX = 180.0f, float targetY = 500.0f);

	// 座標設定（ボス接近制限押し戻し用）
	void SetPosition(float x, float y) {
		x_ = std::clamp(x, 0.0f, 1920.0f - width_);
		y_ = std::clamp(y, 0.0f, 1080.0f - height_);
	}

	// 被弾時
	void OnHit() {
		if (invincibleTimer_ > 0 ||
			isDead_ ||
			ClearEffect::isActive) {

			return;
		}

		hp_--;
		invincibleTimer_ = invincibleDuration_;

		if (hp_ <= 0) {
			hp_ = 0;
			isDead_ = true;
			SE::Play(SE::PlayerDead);
		} else {
			SE::Play(SE::PlayerHit);
		}
	}

	// 死亡したか
	bool IsDead() const { return isDead_; }

	// 地面に倒れたか
	bool IsDown() const {
		return isDown_;
	}

	// 倒れてからの経過時間
	int GetDownTimer() const {
		return downTimer_;
	}

	// 座標・サイズ取得用ゲッター
	float GetX() const { return x_; }
	float GetY() const { return y_; }
	float GetWidth() const { return width_; }
	float GetHeight() const { return height_; }

	// 弾の設定
	static const int kMaxBullets = 100;
	Bullet bullets_[kMaxBullets]{};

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

private:
	// 指定矩形がマップの固体タイルと重なっているか判定
	bool IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const;

	// プレイヤーの座標
	float x_ = 200.0f;
	float y_ = 500.0f;

	// プレイヤーのサイズ（長方形気味に設定）
	float width_ = 48.0f;
	float height_ = 120.0f;

	// 移動速度
	float speed_ = 15.0f;

	// 死亡フラグ
	bool isDead_ = false;

	// 死亡演出
	bool isDown_ = false;
	int downTimer_ = 0;

	// ダウン画像
	int downTexture1_ = -1;
	int downTexture2_ = -1;

	// 死亡後の落下処理
	void UpdateDead(const Map& map);

	// HP
	int maxHp_ = 10;
	int hp_ = 10;
	// HPバー
	HPBar hpBar_;

	// 無敵時間
	int invincibleTimer_ = 0;
	int invincibleDuration_ = 60;

	// ジャンプ・重力
	float velocityY_ = 0.0f;
	float gravity_ = 1.0f;
	float jumpPower_ = -20.0f;

	// 地面にいるか
	bool isGround_ = false;

	// 壁張り付き・壁ジャンプ関連（-1: 左壁, 0: なし, 1: 右壁）
	int wallContact_ = 0;
	float wallSlideSpeed_ = 3.0f;
	float wallJumpSpeedX_ = 16.0f;
	float wallJumpPowerY_ = -15.0f;
	int wallJumpLockTimer_ = 0;
	int wallJumpLockDuration_ = 8;
	int lastWallJumpDirX_ = 0;

	int beamTexture_ = -1;

	// ==========================================
	// プレイヤーアニメーション
	// ==========================================

	// 画像ハンドル
	int idleTexture_ = -1;
	int runTexture_ = -1;
	int backTexture_ = -1;
	int jumpTexture_ = -1;
	int wallTexture_ = -1;
	int mousePointerTexture_ = -1;

	// 腕の画像
	int armTexture_ = -1;

	// 発砲時の腕の画像
	int armShotTexture_ = -1;

	// 発砲演出のタイマー
	int armShotTimer_ = 0;
	int armShotDuration_ = 4;

	// 弾道画像のサイズ
	static const int kBeamTextureWidth = 3840;
	static const int kBeamTextureHeight = 28;

	// 腕の画像サイズ
	static const int kArmWidth = 160;
	static const int kArmHeight = 60;

	// 腕画像内の肩の位置
	float armPivotX_ = 8.0f;
	float armPivotY_ = 48.0f;

	// 腕画像内の銃口の位置
	float armMuzzleX_ = 119.0f;
	float armMuzzleY_ = 26.0f;

	// 本体画像内の肩の位置
	float bodyShoulderX_ = 134.0f;
	float bodyShoulderY_ = 92.0f;

	// 壁張り付き時の肩の位置
	float wallShoulderX_ = 155.0f;
	float wallShoulderY_ = 112.0f;

	// ジャンプ時の肩の位置
	float jumpShoulderX_ = 128.0f;
	float jumpShoulderY_ = 88.0f;

	// 腕の座標計算
	void CalculateArm(
		float& shoulderX,
		float& shoulderY,
		float& angle,
		float& muzzleX,
		float& muzzleY,
		float& flipY
	) const;

	// 腕の描画
	void DrawArm();

	// アニメーションの状態
	enum class AnimationState {
		Idle,
		Run,
		Back,
		Jump,
		Wall // 壁張り付き
	};

	AnimationState animationState_ = AnimationState::Idle;

	// アニメーション管理
	int animationFrame_ = 0;
	int animationTimer_ = 0;

	// アニメーションのコマ数
	static const int kIdleFrames = 8;
	static const int kRunFrames = 8;
	static const int kBackFrames = 6;
	static const int kJumpFrames = 1;

	// アニメーションの再生速度
	int idleInterval_ = 8;
	int runInterval_ = 4;
	int backInterval_ = 5;

	// 元画像1コマのサイズ
	static const int kSpriteSize = 256;

	// 画面上での描画サイズ
	float spriteWidth_ = 192.0f;
	float spriteHeight_ = 192.0f;

	// 体の向き
	bool isFacingRight_ = true;

	float aimAngle_ = 0.0f;
	float aimDistance_ = 100.0f;
	float aimSpeed_ = 30.0f;

	int preMouseX_ = 0;
	int preMouseY_ = 0;
	float aimX_ = 960.0f;
	float aimY_ = 540.0f;
	bool isMouseWarped_ = false;
};