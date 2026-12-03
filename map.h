#pragma once

const int kMapChipSize = 64;
const int kMapWidth = 30;
const int kMapHeight = 17;

class Map {
public:
	void Initialize();
	void Update();
	void Draw() const;

	// 通常フェーズ（0〜3）のマップへ切り替え
	void SetPhaseMap(int phase);

	// 弱点出現中（1:HP75%, 2:HP50%, 3:HP25%）の専用マップへ切り替え
	void SetWeaknessMap(int weakPhase);

	// グリッド座標 (col, row) が壁（'1'）かどうか
	bool IsSolid(int col, int row) const;

	// グリッド座標 (col, row) が弱点タイル（'2'）かどうか
	bool IsWeaknessTile(int col, int row) const;

	// ワールド座標 (x, y) が壁かどうか
	bool IsSolidWorld(float x, float y) const;

	// 現在のマップ上の弱点タイル（'2'）のワールド座標（左上）をすべて取得
	int FindAllWeaknessTileWorldPos(float outX[], float outY[], int maxCount) const;

	// 指定ワールド座標の弱点タイル（'2'）を通常床（'0'）へ戻す
	void ClearWeaknessTileAtWorldPos(float x, float y);

	// マップ上の弱点タイル（'2'）をすべて通常床（'0'）へ戻す
	void ClearWeaknessTiles();

	// マップが切り替わった累計回数
	int GetShiftCount() const { return shiftCount_; }

	// 矩形が壁にめり込んでいる場合、安全な位置へ押し戻す
	void ResolveOverlap(float& boxX, float& boxY, float boxW, float boxH) const;

private:
	int tiles_[kMapHeight][kMapWidth] = {};
	int currentPhase_ = 0;
	bool isWeaknessMap_ = false;
	int shiftCount_ = 0;
// マップチップの種類
enum MapChip {
	kEmpty = 0,
	kGround = 1
};

class Map {
public:
	// 初期化
	void Initialize();

	// 更新（定期的な地殻変動タイマー処理）
	void Update();

	// ランダムに地殻変動を起こす
	void TriggerCrustalShift();

	// マップの描画
	void Draw();

	// マップチップの当たり判定
	bool IsSolid(int mapX, int mapY) const;

	// ワールド座標から当たり判定を取得
	bool IsSolidWorld(float x, float y) const;

	// 地殻変動の回数を取得
	int GetShiftCount() const {
		return shiftCount_;
	}

private:
	// 地殻変動が発生した回数
	int shiftCount_ = 0;

	// 地殻変動のタイマー（60fps想定で 600 = 10秒ごとに変動）
	int shiftInterval_ = 3000;
	int shiftTimer_ = 3000;

	// 変動直後の画面フラッシュ・演出用タイマー
	int shiftEffectTimer_ = 0;

	// 初期マップデータ（リセットや基準用）
	const int initialMapData_[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 現在のマップデータ
	int mapData_[kMapHeight][kMapWidth] = {};
};