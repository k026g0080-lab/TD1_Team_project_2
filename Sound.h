#pragma once
#include <Novice.h>

namespace Sound {

    // BGMの種類
    enum class BGM {
        Title,
        Tutorial,
        Boss,
        GameClear,
        GameOver,
        Count
    };

    // 音声ハンドル
    inline int bgmHandles[5] = {
        -1, -1, -1, -1, -1
    };

    // 現在再生している音声
    inline int playHandle = -1;

    // 現在のBGM
    inline int currentBGM = -1;

    // BGMの音量
    inline float bgmVolume = 0.5f;

    // ==========================================
    // 音声読み込み
    // ==========================================
    inline void Initialize() {

        bgmHandles[0] = Novice::LoadAudio(
            "./NoviceResources/Sounds/BGM_Title.mp3");

        bgmHandles[1] = Novice::LoadAudio(
            "./NoviceResources/Sounds/BGM_Tutorial.mp3");

        bgmHandles[2] = Novice::LoadAudio(
            "./NoviceResources/Sounds/BGM_Boss.mp3");

        bgmHandles[3] = Novice::LoadAudio(
            "./NoviceResources/Sounds/BGM_GameClear.mp3");

        bgmHandles[4] = Novice::LoadAudio(
            "./NoviceResources/Sounds/BGM_GameOver.mp3");
    }

    // ==========================================
    // BGM停止
    // ==========================================
    inline void StopBGM() {

        if (playHandle >= 0) {
            Novice::StopAudio(playHandle);
        }

        playHandle = -1;
        currentBGM = -1;
    }

    // ==========================================
    // BGM再生
    // ==========================================
    inline void PlayBGM(BGM bgm) {

        int index = static_cast<int>(bgm);

        // 同じBGMの二重再生を防止
        if (currentBGM == index &&
            playHandle >= 0 &&
            Novice::IsPlayingAudio(playHandle)) {
            return;
        }

        // 前のBGMを停止
        StopBGM();

        // 新しいBGMをループ再生
        playHandle = Novice::PlayAudio(
            bgmHandles[index],
            true,
            bgmVolume
        );

        currentBGM = index;
    }
}