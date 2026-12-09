#pragma once
#include <Novice.h>
#include "ScreenShake.h"
#include <algorithm>
#include <cmath>

namespace ClearEffect {

    // クリア演出の状態
    inline bool isActive = false;

    // 経過時間
    inline int timer = 0;

    // 連鎖爆発の管理
    inline int chainExplosionTimer = 0;

    // 連鎖爆発が発生する間隔
    inline int chainExplosionInterval = 20;

    // ゲームの進行速度
    inline float timeScale = 1.0f;
    inline float accumulator = 0.0f;

    // フラッシュの透明度
    inline float flashAlpha = 0.0f;

    // ボスの白化の強さ
    inline float bossWhite = 0.0f;

    // ボス本体のシェイク
    inline float bossShakeX = 0.0f;
    inline float bossShakeY = 0.0f;

    // 爆散したか
    inline bool isExploded = false;

    // 衝撃波の中心座標
    inline float shockwaveX = 0.0f;
    inline float shockwaveY = 0.0f;

    // 衝撃波の設定
    inline constexpr int kShockwaveCount = 3;
    inline constexpr int kShockwaveDuration = 45;
    inline constexpr int kShockwaveInterval = 8;
    inline constexpr float kShockwaveMaxRadius = 2200.0f;

    // 爆散後の残光
    inline constexpr int kAfterGlowDuration = 180;
    inline constexpr float kAfterGlowRadius = 450.0f;
    inline constexpr int kAfterGlowLayers = 32;

    // ==========================================
    // 演出設定
    // ==========================================

    // 爆散までの時間
    inline constexpr int kExplosionFrame = 120;

    // 爆散後の待機時間
    inline constexpr int kWaitFrames = 240;

    // スロー解除にかかる時間
    inline constexpr int kRecoveryFrames = 60;

    // スロー中の速度
    inline constexpr float kSlowSpeed = 0.15f;

    // ボス本体の最大シェイク幅
    inline constexpr float kBossShakePower = 35.0f;

    // ==========================================
    // 初期化
    // ==========================================

    inline void Initialize() {

        isActive = false;
        isExploded = false;

        timer = 0;

        timeScale = 1.0f;
        accumulator = 0.0f;

        flashAlpha = 0.0f;
        bossWhite = 0.0f;

        bossShakeX = 0.0f;
        bossShakeY = 0.0f;

        chainExplosionTimer = 0;
        chainExplosionInterval = 20;

        shockwaveX = 0.0f;
        shockwaveY = 0.0f;
    }

    // ==========================================
    // クリア演出開始
    // ==========================================

    inline void Start() {

        Initialize();

        isActive = true;

        timeScale = kSlowSpeed;
        flashAlpha = 0.9f;
    }

    // ==========================================
    // 演出の更新
    // ==========================================

    inline void Update() {

        if (!isActive) {
            return;
        }

        timer++;

        // フラッシュを徐々に消す
        flashAlpha *= 0.85f;

        if (flashAlpha < 0.005f) {
            flashAlpha = 0.0f;
        }

        // 爆散するまで
        if (timer < kExplosionFrame) {

            float t = std::clamp(
                static_cast<float>(timer) /
                kExplosionFrame,
                0.0f,
                1.0f
            );

            // 徐々に真っ白になる
            bossWhite = std::clamp(t / 0.85f, 0.0f, 1.0f);

            // 徐々に激しく振動する
            float power =
                5.0f + kBossShakePower * t * t;

            bossShakeX =
                sinf(timer * 2.7f) * power;

            bossShakeY =
                cosf(timer * 3.9f) * power;

            timeScale = kSlowSpeed;
        }
        else {

            bossWhite = 1.0f;

            bossShakeX = 0.0f;
            bossShakeY = 0.0f;

            // 徐々に通常速度へ戻す
            float t = std::clamp(
                static_cast<float>(
                    timer - kExplosionFrame
                    ) / kRecoveryFrames,
                0.0f,
                1.0f
            );

            timeScale =
                kSlowSpeed +
                (1.0f - kSlowSpeed) * t;
        }
    }

    // ==========================================
    // ゲームの更新速度
    // ==========================================

    inline bool ShouldUpdate() {

        accumulator += timeScale;

        if (accumulator >= 1.0f) {

            accumulator -= 1.0f;

            return true;
        }

        return false;
    }

    // ==========================================
    // UIを非表示にするか
    // ==========================================

    inline bool HideUI() {

        return isActive;
    }

    // ==========================================
// 連鎖爆発の発生判定
// ==========================================
    inline bool ShouldChainExplode() {

        // クリア演出中でなければ発生しない
        if (!isActive || isExploded) {
            return false;
        }

        // 最初の20Fは爆発させない
        if (timer < 20 || timer >= kExplosionFrame) {
            return false;
        }

        // 大爆発までの進行度
        float t = static_cast<float>(timer) /
            static_cast<float>(kExplosionFrame);

        // 時間経過で爆発間隔を短くする
        chainExplosionInterval =
            static_cast<int>(20.0f - 18.0f * t);

        chainExplosionTimer++;

        if (chainExplosionTimer >= chainExplosionInterval) {

            chainExplosionTimer = 0;

            return true;
        }

        return false;
    }

    // ==========================================
    // 爆散するタイミングか
    // ==========================================

    inline bool ShouldExplode() {

        return isActive &&
            !isExploded &&
            timer >= kExplosionFrame;
    }

    // ==========================================
    // 爆散したことを記録
    // ==========================================

    inline void Explode() {

        isExploded = true;

        // 爆散時にもフラッシュ
        flashAlpha = 1.0f;
    }

    // ==========================================
    // 衝撃波の発生位置
    // ==========================================
    inline void SpawnShockwave(float x, float y) {

        shockwaveX = x;
        shockwaveY = y;
    }


    // ==========================================
    // クリア画面へ移行できるか
    // ==========================================

    inline bool CanShowResult() {

        return isActive &&
            isExploded &&
            timer >= kExplosionFrame + kWaitFrames;
    }

    // ==========================================
// 爆散後の残光
// ==========================================
    inline void DrawAfterGlow() {

        if (!isActive || !isExploded) {
            return;
        }

        // 爆散してからの経過時間
        int elapsed = timer - kExplosionFrame;

        if (elapsed < 0 ||
            elapsed >= kAfterGlowDuration) {
            return;
        }

        // 進行度
        float t =
            static_cast<float>(elapsed) /
            static_cast<float>(kAfterGlowDuration);

        // 徐々に光を弱くする
        float alpha = (1.0f - t) * (1.0f - t);

        // 徐々に光を小さくする
        float radius =
            kAfterGlowRadius * (1.0f - t * 0.8f);

        // 光をわずかに明滅させる
        float flicker =
            0.9f + sinf(elapsed * 0.35f) * 0.1f;

        alpha *= flicker;

        // 加算合成
        Novice::SetBlendMode(kBlendModeAdd);

        // 円を重ねて柔らかい光を作る
        for (int i = 0; i < kAfterGlowLayers; i++) {

            float ratio =
                static_cast<float>(i + 1) /
                static_cast<float>(kAfterGlowLayers);

            int r = static_cast<int>(radius * ratio);

            float layerAlpha = alpha * 0.08f;

            unsigned int a =
                static_cast<unsigned int>(
                    layerAlpha * 255.0f
                    );

            // 中心は白色、外側はオレンジ色
            unsigned int color;

            if (ratio < 0.3f) {
                color = 0xFFFFFF00u | a;
            }
            else if (ratio < 0.6f) {
                color = 0xFFDD8800u | a;
            }
            else {
                color = 0xFF883300u | a;
            }

            ScreenShake::DrawEllipse(
                static_cast<int>(shockwaveX),
                static_cast<int>(shockwaveY),
                r, r,
                0.0f,
                color,
                kFillModeSolid
            );
        }

        Novice::SetBlendMode(kBlendModeNormal);
    }

    // ==========================================
// 衝撃波の描画
// ==========================================
    inline void DrawShockwave() {

        if (!isActive || !isExploded) {
            return;
        }

        // 大爆発からの経過時間
        int elapsed = timer - kExplosionFrame;

        Novice::SetBlendMode(kBlendModeAdd);

        for (int i = 0; i < kShockwaveCount; i++) {

            // 衝撃波ごとに発生時間をずらす
            int waveTimer =
                elapsed - i * kShockwaveInterval;

            if (waveTimer < 0 ||
                waveTimer >= kShockwaveDuration) {
                continue;
            }

            // 進行度（0.0～1.0）
            float t =
                static_cast<float>(waveTimer) /
                static_cast<float>(kShockwaveDuration);

            // EaseOutCubic
            float ease =
                1.0f - powf(1.0f - t, 3.0f);

            // 衝撃波の半径
            float radius =
                20.0f + kShockwaveMaxRadius * ease;

            // 徐々に透明にする
            float alpha =
                (1.0f - t) * (1.0f - t);

            // 衝撃波ごとに透明度を下げる
            alpha *= 1.0f - i * 0.2f;

            // 衝撃波の太さ
            float thickness =
                20.0f * (1.0f - t) + 1.0f;

            // 複数の円を重ねて光の輪を作る
            for (int j = 0; j < 12; j++) {

                float offset =
                    thickness * j / 11.0f;

                float ringAlpha =
                    alpha * 0.35f *
                    (1.0f - j / 12.0f);

                unsigned int color =
                    0xFFFFFF00 |
                    static_cast<unsigned int>(
                        ringAlpha * 255.0f
                        );

                ScreenShake::DrawEllipse(
                    static_cast<int>(shockwaveX),
                    static_cast<int>(shockwaveY),
                    static_cast<int>(radius + offset),
                    static_cast<int>(radius + offset),
                    0.0f,
                    color,
                    kFillModeWireFrame
                );
            }
        }

        Novice::SetBlendMode(kBlendModeNormal);
    }

    // ==========================================
    // フラッシュ描画
    // ==========================================

    inline void Draw() {

        if (flashAlpha <= 0.0f) {
            return;
        }

        unsigned int color =
            0xFFFFFF00 |
            static_cast<unsigned int>(
                flashAlpha * 255.0f
                );

        Novice::DrawBox(
            0, 0,
            1920, 1080,
            0.0f,
            color,
            kFillModeSolid
        );
    }
}