#pragma once
#include "map.h"
class Enemy;

struct BeamSegment {
    float startX;
    float startY;

    float endX;
    float endY;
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
    // player.h の public: の中に追加

   // 座標・サイズ取得用ゲッター
    float GetX() const { return x_; }
    float GetY() const { return y_; }
    float GetWidth() const { return width_; }
    float GetHeight() const { return height_; }

    // 被弾時
    void OnHit() {

        // 無敵中、または死亡済みなら処理しない
        if (invincibleTimer_ > 0 || isDead_) {
            return;
        }

        // HPを減らす
        hp_--;

        // 無敵時間を設定
        invincibleTimer_ = invincibleDuration_;

        // HPが0になったら死亡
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

    // プレイヤーの画像
    int idleTexture_ = -1;
    int runTexture_ = -1;
    int jumpTexture_ = -1;

    // アニメーションの状態
    enum class AnimationState {
        Idle,
        Run,
        Jump
    };

    AnimationState animationState_ = AnimationState::Idle;

    // アニメーション管理
    int animationFrame_ = 0;
    int animationTimer_ = 0;

    // コマの切り替え間隔
    int idleInterval_ = 8;
    int runInterval_ = 4;

    // スプライトシートの設定
    static const int kSpriteSize = 256;
    static const int kAnimationFrames = 8;

    // 描画サイズ
    float spriteWidth_ = 128.0f;
    float spriteHeight_ = 128.0f;

    // 体の向き
    bool isFacingRight_ = true;

    // 後退しているか
    bool isWalkingBackward_ = false;

    float aimAngle_ = 0.0f;
    float aimDistance_ = 100.0f; //標準の距離
    float aimSpeed_ = 30.0f;

    int preMouseX_ = 0;
    int preMouseY_ = 0;
    float aimX_ = 960.0f;
    float aimY_ = 540.0f;
    bool isMouseWarped_ = false;
};