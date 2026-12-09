#pragma once
#include <cmath>
#include <Novice.h>

namespace ScreenShake {

    inline int timer = 0;
    inline int duration = 0;

    inline float power = 0.0f;

    inline int offsetX = 0;
    inline int offsetY = 0;

    // カメラのズーム設定
    inline float zoom = 1.0f;

    inline float cameraX = 960.0f;
    inline float cameraY = 540.0f;

    // カメラ設定
    inline void SetCamera(float x, float y, float scale) {

        cameraX = x;
        cameraY = y;
        zoom = scale;
    }

    // カメラを通常状態に戻す
    inline void ResetCamera() {

        cameraX = 960.0f;
        cameraY = 540.0f;
        zoom = 1.0f;
    }

    // 初期化
    inline void Initialize() {

        timer = 0;
        duration = 0;

        power = 0.0f;

        offsetX = 0;
        offsetY = 0;

        ResetCamera();
    }

    // シェイク開始
    inline void Start(float shakePower, int shakeDuration) {

        if (shakeDuration <= 0) {
            return;
        }

        // 現在の揺れの強さ
        float currentPower = 0.0f;

        if (timer > 0 && duration > 0) {

            float t =
                static_cast<float>(timer) / duration;

            currentPower = power * t * t;
        }

        // 強いシェイクを弱いシェイクで上書きしない
        if (currentPower > shakePower) {
            return;
        }

        power = shakePower;
        duration = shakeDuration;
        timer = shakeDuration;
    }

    // 更新
    inline void Update() {

        if (timer > 0) {

            float t =
                static_cast<float>(timer) / duration;

            // 徐々に揺れを弱くする
            float amplitude = power * t * t;

            offsetX = static_cast<int>(
                std::sin(timer * 2.3f) * amplitude
                );

            offsetY = static_cast<int>(
                std::cos(timer * 3.7f) * amplitude
                );

            timer--;
        }
        else {

            offsetX = 0;
            offsetY = 0;
        }
    }

    // 描画座標にシェイクを反映
    inline int X(int x) {
        return static_cast<int>(
            (x - cameraX) * zoom + 960.0f
            ) + offsetX;
    }

    inline int Y(int y) {
        return static_cast<int>(
            (y - cameraY) * zoom + 540.0f
            ) + offsetY;
    }

    inline void DrawQuad(
        int ltX, int ltY,
        int rtX, int rtY,
        int lbX, int lbY,
        int rbX, int rbY,
        int srcX, int srcY,
        int srcW, int srcH,
        int texture,
        unsigned int color
    ) {
        Novice::DrawQuad(
            X(ltX), Y(ltY),
            X(rtX), Y(rtY),
            X(lbX), Y(lbY),
            X(rbX), Y(rbY),
            srcX, srcY,
            srcW, srcH,
            texture,
            color
        );
    }

    inline void DrawSprite(
        int x, int y,
        int texture,
        float scaleX, float scaleY,
        float angle,
        unsigned int color
    ) {
        Novice::DrawSprite(
            X(x), Y(y),
            texture,
            scaleX * zoom,
            scaleY * zoom,
            angle,
            color
        );
    }

    inline void DrawBox(
        int x, int y,
        int width, int height,
        float angle,
        unsigned int color,
        FillMode fillMode
    ) {
        Novice::DrawBox(
            X(x), Y(y),
            static_cast<int>(width * zoom),
            static_cast<int>(height * zoom),
            angle,
            color,
            fillMode
        );
    }

    inline void DrawEllipse(
        int x, int y,
        int radiusX, int radiusY,
        float angle,
        unsigned int color,
        FillMode fillMode
    ) {
        Novice::DrawEllipse(
            X(x), Y(y),
            static_cast<int>(radiusX * zoom),
            static_cast<int>(radiusY * zoom),
            angle,
            color,
            fillMode
        );
    }

    inline void DrawLine(
        int x1, int y1,
        int x2, int y2,
        unsigned int color
    ) {
        Novice::DrawLine(
            X(x1), Y(y1),
            X(x2), Y(y2),
            color
        );
    }
}