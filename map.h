#pragma once

const int kMapChipSize = 64;
const int kMapWidth = 30;
const int kMapHeight = 17;

class Map {
public:
	void Initialize();
	void Update();
	void Draw() const;

	// チュートリアル用マップへ切り替え（tutorialStage: 1 または 2）
	void SetTutorialMap(int tutorialStage);

	// 通常フェーズ（0〜3）のマップへ切り替え
	void SetPhaseMap(int phase);

	// 弱点出現中（1:HP75%, 2:HP50%, 3:HP25%）の専用マップへ切り替え
	void SetWeaknessMap(int weakPhase);

	// 現在のマップ状態を取得
	bool IsTutorialMap() const { return isTutorialMap_; }
	int GetTutorialStage() const { return tutorialStage_; }

	// グリッド座標 (col, row) が壁（'1'）かどうか
	bool IsSolid(int col, int row) const;

	// グリッド座標 (col, row) が弱点タイル（'2'）かどうか
	bool IsWeaknessTile(int col, int row) const;

	// グリッド座標 (col, row) が次マップ進行タイル（'3'）かどうか
	bool IsNextMapTile(int col, int row) const;

	// ワールド座標 (x, y) が壁かどうか
	bool IsSolidWorld(float x, float y) const;

	// ワールド座標 (x, y) が次マップ進行タイル（'3'）かどうか
	bool IsNextMapTileWorld(float x, float y) const;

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
	bool isTutorialMap_ = false;
	int tutorialStage_ = 0;
	int shiftCount_ = 0;

	// 背景画像
	int backgroundTexture_ = -1;

	// 床の背景画像
	int floorTexture_ = -1;

    // 通常フェーズの壁画像
	int phaseWallTextures_[4] = { -1, -1, -1, -1 };

	// 弱点出現フェーズの壁画像
	int weakWallTextures_[3] = { -1, -1, -1 };

	// チュートリアル用の壁画像
	int tutorialWallTextures_[2] = { -1, -1 };

};