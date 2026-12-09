#pragma once
#include <Novice.h>
#include <algorithm>

namespace DeathSlow {

    inline bool isActive = false;

    // 演出の経過時間
    inline int timer = 0;

    // ゲームの進行速度
    inline float timeScale = 1.0f;

    // フラッシュの透明度
    inline float flashAlpha = 0.0f;

    // 更新時間の蓄積
    inline float accumulator = 0.0f;

    // 演出設定
    inline constexpr int kFlashFrames = 12;
    inline constexpr int kSlowFrames = 60;
    inline constexpr int kRecoveryFrames = 30;

    // 死亡してから倒れ始めるまでの時間
    inline constexpr int kDownDelay = 15;

    // 倒れ始めてよいか
    inline bool CanDown() {

        return isActive && timer >= kDownDelay
            || timer >= kSlowFrames + kRecoveryFrames;
    }

    inline constexpr float kSlowSpeed = 0.25f;
    inline constexpr float kFlashAlpha = 0.65f;

    // 初期化
    inline void Initialize() {

        isActive = false;
        timer = 0;

        timeScale = 1.0f;
        flashAlpha = 0.0f;
        accumulator = 0.0f;
    }

    // 死亡演出開始
    inline void Start() {

        isActive = true;
        timer = 0;

        timeScale = kSlowSpeed;
        flashAlpha = kFlashAlpha;
        accumulator = 0.0f;
    }

    // 演出の更新
    inline void Update() {

        if (!isActive) {
            return;
        }

        timer++;

        // 白いフラッシュ
        float flashT = std::clamp(
            static_cast<float>(timer) / kFlashFrames,
            0.0f,
            1.0f
        );

        flashAlpha =
            kFlashAlpha * (1.0f - flashT) * (1.0f - flashT);

        // スローモーション
        if (timer <= kSlowFrames) {

            timeScale = kSlowSpeed;
        }
        else {

            // 徐々に通常速度へ戻す
            float t = std::clamp(
                static_cast<float>(timer - kSlowFrames)
                / kRecoveryFrames,
                0.0f,
                1.0f
            );

            timeScale =
                kSlowSpeed + (1.0f - kSlowSpeed) * t;
        }

        // 演出終了
        if (timer >= kSlowFrames + kRecoveryFrames) {

            isActive = false;
            timeScale = 1.0f;
            flashAlpha = 0.0f;
        }
    }

    // ゲームを更新するフレームか判定
    inline bool ShouldUpdate() {

        accumulator += timeScale;

        if (accumulator >= 1.0f) {

            accumulator -= 1.0f;

            return true;
        }

        return false;
    }

    // 白いフラッシュの描画
    inline void Draw() {

        if (flashAlpha <= 0.0f) {
            return;
        }

        unsigned int color =
            0xFFFFFF00 |
            static_cast<unsigned int>(flashAlpha * 255.0f);

        Novice::DrawBox(
            0, 0,
            1920, 1080,
            0.0f,
            color,
            kFillModeSolid
        );
    }
}