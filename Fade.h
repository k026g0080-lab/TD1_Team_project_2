#pragma once
#include <Novice.h>
#include <cmath>
#include <functional>

namespace Fade {

    // フェードの状態
    enum class State {
        None,
        FadeOut,
        FadeIn
    };

    inline State state = State::None;

    // 経過時間
    inline int timer = 0;

    // 黒色の透明度
    inline float alpha = 0.0f;

    // フェードにかかる時間
    inline constexpr int kFadeOutFrames = 30;
    inline constexpr int kFadeInFrames = 30;

    // 画面切り替え時に実行する処理
    inline std::function<void()> onSwitch;

    // フェード中か
    inline bool IsActive() {
        return state != State::None;
    }

    // フェード開始
    inline void Start(std::function<void()> action) {

        // 二重に開始しない
        if (IsActive()) {
            return;
        }

        state = State::FadeOut;
        timer = 0;
        alpha = 0.0f;

        onSwitch = action;
    }

    // 更新
    inline void Update() {

        if (state == State::None) {
            return;
        }

        timer++;

        if (state == State::FadeOut) {

            float t =
                static_cast<float>(timer) / kFadeOutFrames;

            // EaseInOut
            alpha = (1.0f - cosf(t * 3.14159265f)) / 2.0f;

            if (timer >= kFadeOutFrames) {

                alpha = 1.0f;

                // 真っ黒になった瞬間に画面を切り替える
                if (onSwitch) {
                    onSwitch();
                    onSwitch = nullptr;
                }

                state = State::FadeIn;
                timer = 0;
            }
        }

        else if (state == State::FadeIn) {

            float t =
                static_cast<float>(timer) / kFadeInFrames;

            alpha =
                (1.0f + cosf(t * 3.14159265f)) / 2.0f;

            if (timer >= kFadeInFrames) {

                alpha = 0.0f;
                timer = 0;
                state = State::None;
            }
        }
    }

    // 描画
    inline void Draw() {

        if (!IsActive()) {
            return;
        }

        unsigned int color =
            static_cast<unsigned int>(alpha * 255.0f);

        Novice::DrawBox(
            0, 0,
            1920, 1080,
            0.0f,
            color,
            kFillModeSolid
        );
    }
}