#pragma once
#include <Novice.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "ScreenShake.h"

namespace HitEffect {

    // アニメーション設定
    constexpr int kMaxEffects = 128;
    constexpr int kSpriteSize = 48;
    constexpr int kFrameCount = 5;
    constexpr int kFrameInterval = 3;

    // 描画サイズ
    constexpr float kDrawSize = 24.0f;

    struct Effect {
        float x = 0.0f;
        float y = 0.0f;
        int timer = 0;
        bool isActive = false;
    };

    inline Effect effects[kMaxEffects]{};
    inline int texture = -1;

    // 初期化
    inline void Initialize() {

        if (texture < 0) {
            texture = Novice::LoadTexture(
                "./NoviceResources/Resources/HitEffect.png"
            );
        }

        for (int i = 0; i < kMaxEffects; i++) {
            effects[i] = {};
        }
    }

    // エフェクトの生成
    inline void Spawn(float x, float y) {

        for (int i = 0; i < kMaxEffects; i++) {

            if (!effects[i].isActive) {

                effects[i].x = x;
                effects[i].y = y;
                effects[i].timer = 0;
                effects[i].isActive = true;

                break;
            }
        }
    }

    // 線分と敵の当たり判定から命中位置を求める
    inline void SpawnOnBox(
        float startX, float startY,
        float endX, float endY,
        float x, float y,
        float width, float height,
        float radius
    ) {
        float dx = endX - startX;
        float dy = endY - startY;

        float tMin = 0.0f;
        float tMax = 1.0f;

        auto CheckAxis = [&](float start, float dir,
            float min, float max) {

                if (std::abs(dir) < 0.00001f) {
                    return start >= min && start <= max;
                }

                float t1 = (min - start) / dir;
                float t2 = (max - start) / dir;

                if (t1 > t2) {
                    std::swap(t1, t2);
                }

                tMin = (std::max)(tMin, t1);
                tMax = (std::min)(tMax, t2);

                return tMin <= tMax;
            };

        if (!CheckAxis(startX, dx,
            x - radius, x + width + radius)) {
            return;
        }

        if (!CheckAxis(startY, dy,
            y - radius, y + height + radius)) {
            return;
        }

        float hitX = startX + dx * tMin;
        float hitY = startY + dy * tMin;

        Spawn(hitX, hitY);
    }

    // 更新
    inline void Update() {

        for (int i = 0; i < kMaxEffects; i++) {

            if (!effects[i].isActive) {
                continue;
            }

            effects[i].timer++;

            if (effects[i].timer >=
                kFrameCount * kFrameInterval) {

                effects[i].isActive = false;
            }
        }
    }

    // 描画
    inline void Draw() {

        if (texture < 0) {
            return;
        }

        for (int i = 0; i < kMaxEffects; i++) {

            const Effect& effect = effects[i];

            if (!effect.isActive) {
                continue;
            }

            int frame = effect.timer / kFrameInterval;
            int srcX = frame * kSpriteSize;

            float halfSize = kDrawSize / 2.0f;

            int left = static_cast<int>(effect.x - halfSize);
            int right = static_cast<int>(effect.x + halfSize);
            int top = static_cast<int>(effect.y - halfSize);
            int bottom = static_cast<int>(effect.y + halfSize);

            ScreenShake::DrawQuad(
                left, top,
                right, top,
                left, bottom,
                right, bottom,

                srcX, 0,
                kSpriteSize, kSpriteSize,

                texture,
                WHITE
            );
        }
    }
}

namespace DeathEffect {

    // アニメーション設定
    constexpr int kMaxEffects = 32;
    constexpr int kSpriteSize = 80;
    constexpr int kFrameCount = 5;
    constexpr int kFrameInterval = 4;

    // 爆発の描画サイズ
    constexpr float kDrawSize = 120.0f;

    struct Effect {
        float x = 0.0f;
        float y = 0.0f;
        int timer = 0;
        bool isActive = false;
    };

    inline Effect effects[kMaxEffects]{};
    inline int texture = -1;

    // 初期化
    inline void Initialize() {

        if (texture < 0) {
            texture = Novice::LoadTexture(
                "./NoviceResources/Resources/DeathEffect.png"
            );
        }

        for (int i = 0; i < kMaxEffects; i++) {
            effects[i] = {};
        }
    }

    // 爆発の生成
    inline void Spawn(float x, float y) {

        for (int i = 0; i < kMaxEffects; i++) {

            if (!effects[i].isActive) {

                effects[i].x = x;
                effects[i].y = y;
                effects[i].timer = 0;
                effects[i].isActive = true;

                break;
            }
        }
    }

    // 更新
    inline void Update() {

        for (int i = 0; i < kMaxEffects; i++) {

            if (!effects[i].isActive) {
                continue;
            }

            effects[i].timer++;

            if (effects[i].timer >=
                kFrameCount * kFrameInterval) {

                effects[i].isActive = false;
            }
        }
    }

    // 描画
    inline void Draw() {

        if (texture < 0) {
            return;
        }

        for (int i = 0; i < kMaxEffects; i++) {

            const Effect& effect = effects[i];

            if (!effect.isActive) {
                continue;
            }

            int frame = effect.timer / kFrameInterval;
            int srcX = frame * kSpriteSize;

            float halfSize = kDrawSize / 2.0f;

            int left = static_cast<int>(effect.x - halfSize);
            int right = static_cast<int>(effect.x + halfSize);
            int top = static_cast<int>(effect.y - halfSize);
            int bottom = static_cast<int>(effect.y + halfSize);

            ScreenShake::DrawQuad(
                left, top,
                right, top,
                left, bottom,
                right, bottom,

                srcX, 0,
                kSpriteSize, kSpriteSize,

                texture,
                WHITE
            );
        }
    }
}

namespace SmokeEffect {

    constexpr int kMaxParticles = 512;

    // 発砲時の煙の数
    constexpr int kShotCount = 8;

    // ボスのビームに残る煙の間隔
    constexpr float kBeamSpacing = 30.0f;

    struct Particle {

        bool isActive = false;

        // 座標
        float x = 0.0f;
        float y = 0.0f;

        // 移動速度
        float velocityX = 0.0f;
        float velocityY = 0.0f;

        // 大きさ
        float size = 0.0f;

        // 回転
        float angle = 0.0f;
        float spin = 0.0f;

        // 透明度
        float alpha = 0.0f;

        // 揺れ
        float phase = 0.0f;
        float swaySpeed = 0.0f;
        float swayAmount = 0.0f;

        // 生存時間
        int timer = 0;
        int lifeTime = 0;

        // 使用する画像
        int textureIndex = 0;
    };

    inline Particle particles[kMaxParticles]{};

    inline int textures[2] = { -1, -1 };

    // 初期化
    inline void Initialize() {

        if (textures[0] < 0) {
            textures[0] = Novice::LoadTexture(
                "./NoviceResources/Resources/SmokeSmall.png"
            );
        }

        if (textures[1] < 0) {
            textures[1] = Novice::LoadTexture(
                "./NoviceResources/Resources/SmokeLarge.png"
            );
        }

        for (int i = 0; i < kMaxParticles; i++) {
            particles[i] = {};
        }
    }

    inline float Random(float min, float max) {

        float t = static_cast<float>(std::rand())
            / static_cast<float>(RAND_MAX);

        return min + (max - min) * t;
    }
    inline void Spawn(float x, float y,
        float dirX, float dirY, bool isBeam) {

        for (int i = 0; i < kMaxParticles; i++) {

            if (particles[i].isActive) {
                continue;
            }

            Particle& p = particles[i];

            p = {};
            p.isActive = true;

            p.x = x;
            p.y = y;

            // 大小の煙をランダムに選択
            p.textureIndex = std::rand() % 2;

            // 大きさ
            p.size = isBeam
                ? Random(32.0f, 96.0f)
                : Random(12.0f, 48.0f);

            // 移動速度
            p.velocityX = dirX * Random(0.3f, 1.5f)
                + Random(-0.5f, 0.5f);

            p.velocityY = dirY * Random(0.3f, 1.5f)
                - Random(0.2f, 0.8f);

            // 回転
            p.angle = Random(0.0f, 6.283185f);
            p.spin = Random(-0.012f, 0.012f);

            // 透明度
            p.alpha = isBeam
                ? Random(0.10f, 0.25f)
                : Random(0.15f, 0.30f);

            // 揺れ
            p.phase = Random(0.0f, 6.283185f);
            p.swaySpeed = Random(0.02f, 0.06f);
            p.swayAmount = Random(0.1f, 0.5f);

            // 生存時間
            p.lifeTime = isBeam
                ? static_cast<int>(Random(90.0f, 180.0f))
                : static_cast<int>(Random(45.0f, 90.0f));

            break;
        }
    }

    // 煙の更新
    inline void Update() {

        for (int i = 0; i < kMaxParticles; i++) {

            Particle& p = particles[i];

            if (!p.isActive) {
                continue;
            }

            // 経過時間
            p.timer++;

            // 生存時間を超えたら消す
            if (p.timer >= p.lifeTime) {
                p.isActive = false;
                continue;
            }

            // ふわふわした横揺れ
            p.phase += p.swaySpeed;

            float sway = std::sin(p.phase) * p.swayAmount;

            // 座標の更新
            p.x += p.velocityX + sway;
            p.y += p.velocityY;

            // 移動速度を徐々に落とす
            p.velocityX *= 0.98f;
            p.velocityY *= 0.98f;

            // 煙をゆっくり上昇させる
            p.velocityY -= 0.008f;

            // 回転
            p.angle += p.spin;
        }
    }

    // 煙の描画
    inline void Draw() {

        for (int i = 0; i < kMaxParticles; i++) {

            const Particle& p = particles[i];

            if (!p.isActive) {
                continue;
            }

            // 生存時間に対する進行度（0～1）
            float t = static_cast<float>(p.timer)
                / static_cast<float>(p.lifeTime);

            // 徐々に拡大
            float scale = 1.0f + t * 0.65f;

            float halfSize = p.size * scale / 2.0f;

            // 徐々に透明にする
            float alpha = p.alpha * (1.0f - t);

            unsigned int color =
                0xFFFFFF00 |
                static_cast<unsigned int>(alpha * 255.0f);

            // 回転計算
            float cosA = std::cos(p.angle);
            float sinA = std::sin(p.angle);

            // 左上
            float ltX = p.x - halfSize * cosA + halfSize * sinA;
            float ltY = p.y - halfSize * sinA - halfSize * cosA;

            // 右上
            float rtX = p.x + halfSize * cosA + halfSize * sinA;
            float rtY = p.y + halfSize * sinA - halfSize * cosA;

            // 左下
            float lbX = p.x - halfSize * cosA - halfSize * sinA;
            float lbY = p.y - halfSize * sinA + halfSize * cosA;

            // 右下
            float rbX = p.x + halfSize * cosA - halfSize * sinA;
            float rbY = p.y + halfSize * sinA + halfSize * cosA;

            // 元画像のサイズ
            int srcSize = p.textureIndex == 0 ? 32 : 64;

            if (textures[p.textureIndex] < 0) {
                continue;
            }

            ScreenShake::DrawQuad(
                static_cast<int>(ltX),
                static_cast<int>(ltY),

                static_cast<int>(rtX),
                static_cast<int>(rtY),

                static_cast<int>(lbX),
                static_cast<int>(lbY),

                static_cast<int>(rbX),
                static_cast<int>(rbY),

                0, 0,
                srcSize, srcSize,

                textures[p.textureIndex],
                color
            );
        }
    }

    // プレイヤーの発砲時の煙
    inline void SpawnShot(
        float x, float y,
        float dirX, float dirY
    ) {

        for (int i = 0; i < kShotCount; i++) {

            float spawnX = x + Random(-15.0f, 15.0f);
            float spawnY = y + Random(-15.0f, 15.0f);

            Spawn(
                spawnX,
                spawnY,
                dirX,
                dirY,
                false
            );
        }
    }

    // ボスのビームの軌跡に煙を生成
    inline void SpawnBeam(
        float startX, float startY,
        float endX, float endY,
        float beamWidth
    ) {

        float dx = endX - startX;
        float dy = endY - startY;

        // ビームの長さ
        float length = std::sqrt(dx * dx + dy * dy);

        if (length <= 0.0f) {
            return;
        }

        // ビームの方向
        float dirX = dx / length;
        float dirY = dy / length;

        // ビームに対して垂直な方向
        float normalX = -dirY;
        float normalY = dirX;

        for (float distance = 0.0f;
            distance <= length;
            distance += kBeamSpacing) {

            // ビームの幅の中でランダムにずらす
            float offset = Random(
                -beamWidth / 2.0f,
                beamWidth / 2.0f
            );

            float spawnX =
                startX + dirX * distance + normalX * offset;

            float spawnY =
                startY + dirY * distance + normalY * offset;

            // 画面外には生成しない
            if (spawnX < 0.0f || spawnX > 1920.0f ||
                spawnY < 0.0f || spawnY > 1080.0f) {
                continue;
            }

            Spawn(
                spawnX,
                spawnY,
                Random(-0.3f, 0.3f),
                Random(-0.3f, 0.3f),
                true
            );
        }
    }
}

namespace Effect {

    // 全エフェクトの初期化
    inline void Initialize() {

        HitEffect::Initialize();
        DeathEffect::Initialize();
        SmokeEffect::Initialize();
    }

    // 全エフェクトの更新
    inline void Update() {

        HitEffect::Update();
        DeathEffect::Update();
        SmokeEffect::Update();
    }

    // 全エフェクトの描画
    inline void Draw() {

        SmokeEffect::Draw();
        DeathEffect::Draw();
        HitEffect::Draw();
    }
}