#pragma once
#include <Novice.h>
#include "ScreenShake.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

class HPBar {
private:

    // 画像
    int frameTexture_ = -1;
    int gaugeTexture_ = -1;
    int backTexture_ = -1;

    // 画像サイズ
    int width_ = 0;
    int height_ = 28;

    // 現在のHP割合
    float hpRate_ = 1.0f;

    // 白色ゲージの割合
    float damageRate_ = 1.0f;

    // 白色ゲージが減り始めるまでの時間
    int damageTimer_ = 0;
    int damageDelay_ = 30;

    // 白色ゲージの減少速度
    float damageSpeed_ = 0.08f;

    // バリア発光用
    float flashTimer_ = 0.0f;

    // ダメージ時のシェイク
    int shakeTimer_ = 0;
    int shakeDuration_ = 12;

    float shakePower_ = 5.0f;

    float shakeX_ = 0.0f;
    float shakeY_ = 0.0f;

public:

    void Initialize(
        const char* framePath,
        const char* gaugePath,
        const char* backPath,
        int width,
        int height = 28
    ) {
        frameTexture_ = Novice::LoadTexture(framePath);
        gaugeTexture_ = Novice::LoadTexture(gaugePath);
        backTexture_ = Novice::LoadTexture(backPath);

        width_ = width;
        height_ = height;

        hpRate_ = 1.0f;
        damageRate_ = 1.0f;
        damageTimer_ = 0;
        flashTimer_ = 0.0f;
        shakeTimer_ = 0;
        shakeX_ = 0.0f;
        shakeY_ = 0.0f;
    }

    void Update(int hp, int maxHp) {

        float newRate = maxHp > 0
            ? static_cast<float>(hp) / maxHp
            : 0.0f;

        newRate = std::clamp(newRate, 0.0f, 1.0f);

        // ダメージを受けた瞬間
        if (newRate < hpRate_) {
            damageTimer_ = damageDelay_;

            // シェイク開始
            shakeTimer_ = shakeDuration_;
        }

        // HPが回復した場合
        if (newRate > hpRate_) {
            damageRate_ = (std::max)(damageRate_, newRate);
        }

        hpRate_ = newRate;

        // 白色ゲージの待機時間
        if (damageTimer_ > 0) {
            damageTimer_--;
        }
        else {

            // 白色ゲージを現在のHPに近づける
            damageRate_ +=
                (hpRate_ - damageRate_) * damageSpeed_;

            if (std::abs(damageRate_ - hpRate_) < 0.001f) {
                damageRate_ = hpRate_;
            }
        }

        // バリアの発光時間
        flashTimer_ += 0.1f;

        if (flashTimer_ >= 6.283185f) {
            flashTimer_ -= 6.283185f;
        }

        // HPバーのシェイク
        if (shakeTimer_ > 0) {

            // 残り時間の割合
            float t =
                static_cast<float>(shakeTimer_) /
                shakeDuration_;

            // 徐々に揺れを弱くする
            float power = shakePower_ * t * t;

            shakeX_ =
                (rand() % 201 - 100) / 100.0f * power;

            shakeY_ =
                (rand() % 201 - 100) / 100.0f * power;

            shakeTimer_--;
        }
        else {
            shakeX_ = 0.0f;
            shakeY_ = 0.0f;
        }
    }

    void Draw(int x, int y, bool hasBarrier = false) const {

        // シェイクを描画座標に反映
        x += static_cast<int>(shakeX_);
        y += static_cast<int>(shakeY_);

        int hpWidth =
            static_cast<int>(width_ * hpRate_);

        int damageWidth =
            static_cast<int>(width_ * damageRate_);

        // ① 黒色背景
        ScreenShake::DrawSprite(
            x, y,
            backTexture_,
            1.0f, 1.0f,
            0.0f, WHITE
        );



        // ② ダメージを受けた部分の白色ゲージ
        if (damageWidth > hpWidth) {

            ScreenShake::DrawBox(
                x + hpWidth,
                y + 4,
                damageWidth - hpWidth,
                height_ - 8,
                0.0f,
                WHITE,
                kFillModeSolid
            );
        }

        // ③ 現在のHPゲージ
        if (hpWidth > 0) {

            ScreenShake::DrawQuad(
                x, y,
                x + hpWidth, y,
                x, y + height_,
                x + hpWidth, y + height_,

                0, 0,
                hpWidth, height_,

                gaugeTexture_,
                WHITE
            );
        }

        // ④ バリア中の白色発光
        if (hasBarrier && hpWidth > 0) {

            float flash =
                std::sin(flashTimer_) * 0.5f + 0.5f;

            unsigned int alpha =
                static_cast<unsigned int>(flash * 255.0f);

            ScreenShake::DrawBox(
                x,
                y + 4,
                hpWidth,
                height_ - 8,
                0.0f,
                0xFFFFFF00u | alpha,
                kFillModeSolid
            );
        }

        // ⑤ 最前面に外枠
        ScreenShake::DrawSprite(
            x, y,
            frameTexture_,
            1.0f, 1.0f,
            0.0f, WHITE
        );
    }
};