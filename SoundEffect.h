#pragma once
#include <Novice.h>
#include <cstdio>
#include <string>


//  音量は kVolumes、連打時の最小間隔（フレーム）は kMinIntervals で調整

namespace SE {

	// 音声ファイルを置くフォルダ
	inline const char* const kFolder = "./NoviceResources/Resources/";

	enum Id {
		// ---- プレイヤー ----
		PlayerShot,      // ビーム発射
		PlayerJump,      // ジャンプ
		PlayerWallJump,  // 壁ジャンプ
		PlayerHit,       // 被弾
		PlayerDead,      // 死亡
		PlayerLand,      // 着地

		// ---- ボス：被弾・状態 ----
		BossHit,         // ボス本体にビームが当たった
		BossDeath,       // ボス撃破
		BarrierStart,    // バリア展開（弱点フェーズ開始）
		WeakHit,         // 弱点にビームが当たった
		WeakBreak,       // 弱点が壊れた
		BarrierBreak,    // バリア全破壊（ダウン開始）
		BossWarp,        // ボスのワープ
		BossBulletBreak, // ボスの弾をビームで壊した

		// ---- ボス：攻撃 ----
		BossBullet,      // 弾の発射
		BeamCharge,      // ビームの予兆開始
		BeamFire,        // ビーム発射
		SpikeWarn,       // 棘の予兆
		SpikeRise,       // 棘が生える
		StrikeWarn,      // 円形爆撃の予測円
		StrikeBlast,     // 円形爆撃の爆発
		BombLaunch,      // 時限爆弾の発射
		BombHit,         // 時限爆弾にビームが当たった
		BombExplode,     // 時限爆弾の爆発

		// ---- 雑魚敵 ----
		EnemyShot,       // 雑魚敵の発射
		EnemyHit,        // 雑魚敵にビームが当たった
		EnemyDeath,      // 雑魚敵の撃破
		EnemyBulletBreak,// 雑魚敵の弾をビームで壊した

		// ---- システム ----
		MapShift,        // マップ切り替え
		MenuSelect,      // メニュー選択の移動
		MenuDecide,      // 決定
		StageAdvance,    // チュートリアルの次ステージへ
		GameClear,       // ゲームクリア
		GameOver,        // ゲームオーバー

		Count
	};

	// ファイル名（拡張子なし）
	inline const char* const kNames[Count] = {
		"PlayerShot",
		"PlayerJump",
		"PlayerWallJump",
		"PlayerHit",
		"PlayerDead",
		"PlayerLand",

		"BossHit",
		"BossDeath",
		"BarrierStart",
		"WeakHit",
		"WeakBreak",
		"BarrierBreak",
		"BossWarp",
		"BossBulletBreak",

		"BossBullet",
		"BeamCharge",
		"BeamFire",
		"SpikeWarn",
		"SpikeRise",
		"StrikeWarn",
		"StrikeBlast",
		"BombLaunch",
		"BombHit",
		"BombExplode",

		"EnemyShot",
		"EnemyHit",
		"EnemyDeath",
		"EnemyBulletBreak",

		"MapShift",
		"MenuSelect",
		"MenuDecide",
		"StageAdvance",
		"GameClear",
		"GameOver",
	};

	// 音量（0.0〜1.0）
	inline const float kVolumes[Count] = {
		0.4f, 1.5f, 1.5f, 0.8f, 0.9f, 0.4f,
		0.5f, 1.0f, 0.8f, 0.5f, 0.8f, 1.0f, 0.6f, 0.4f,
		0.5f, 0.7f, 0.8f, 0.6f, 0.7f, 0.6f, 0.8f, 0.6f, 0.5f, 0.9f,
		0.4f, 0.4f, 0.6f, 0.3f,
		0.7f, 0.5f, 0.7f, 0.7f, 0.9f, 0.9f,
	};

	// 同じ効果音を連続で鳴らさない最小間隔（フレーム。0なら制限なし）
	inline const int kMinIntervals[Count] = {
		0, 0, 0, 0, 0, 6,
		4, 0, 0, 3, 0, 0, 0, 2,
		3, 0, 0, 0, 0, 0, 0, 0, 3, 3,
		3, 3, 3, 2,
		0, 0, 0, 0, 0, 0,
	};

	inline int handles[Count] = {};
	inline int lastPlayFrame[Count] = {};
	inline int frameCounter = 0;
	inline bool isInitialized = false;

	inline bool FileExists(const std::string& path) {
		FILE* fp = nullptr;
		if (fopen_s(&fp, path.c_str(), "rb") != 0 || fp == nullptr) {
			return false;
		}
		fclose(fp);
		return true;
	}

	// 初期化（Novice::Initialize の後に1回呼ぶ）
	inline void Initialize() {
		if (isInitialized) {
			return;
		}
		isInitialized = true;

		const char* extensions[] = { ".wav", ".mp3", ".ogg" };

		for (int i = 0; i < Count; i++) {
			handles[i] = -1;
			lastPlayFrame[i] = -1000000;

			for (const char* ext : extensions) {
				std::string path = std::string(kFolder) + kNames[i] + ext;
				if (FileExists(path)) {
					handles[i] = Novice::LoadAudio(path.c_str());
					break;
				}
			}
		}
	}

	// 毎フレーム1回呼ぶ（連打制限用）
	inline void Update() {
		frameCounter++;
	}

	// 効果音を鳴らす（ファイルがなければ何もしない）
	inline void Play(Id id) {
		if (!isInitialized || id < 0 || id >= Count || handles[id] < 0) {
			return;
		}

		if (frameCounter - lastPlayFrame[id] < kMinIntervals[id]) {
			return;
		}
		lastPlayFrame[id] = frameCounter;

		Novice::PlayAudio(handles[id], false, kVolumes[id]);
	}
}