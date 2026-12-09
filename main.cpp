#include <Novice.h>
#include "player.h"
#include "map.h"
#include "boss.h"
#include "enemy.h"
#include "screen.h"
#include "Effect.h"
#include "ScreenShake.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>

const char kWindowTitle[] = "跳射軌道";
const int kMaxEnemies = 8;
// 弱点フェーズごとの雑魚敵の数（0:なし, 1:HP75%, 2:HP50%, 3:HP25%）
const int kEnemyCountByPhase[4] = { 0, 3, 5, 8 };

enum class Scene {
	Title,
	Tutorial,
	Play,
	GameClear,
	GameOver
};

namespace {
	bool IsPlayerTouchingNextMapTile(const Player& player, const Map& map) {
		if (kMapChipSize <= 0) {
			return false;
		}

		const float fTile = static_cast<float>(kMapChipSize);
		const float eps = 0.001f;
		float left = player.GetX();
		float right = player.GetX() + player.GetWidth() - eps;
		float top = player.GetY();
		float bottom = player.GetY() + player.GetHeight() - eps;

		int leftCol = (std::max)(0, static_cast<int>(std::floor(left / fTile)));
		int rightCol = (std::min)(kMapWidth - 1, static_cast<int>(std::floor(right / fTile)));
		int topRow = (std::max)(0, static_cast<int>(std::floor(top / fTile)));
		int bottomRow = (std::min)(kMapHeight - 1, static_cast<int>(std::floor(bottom / fTile)));

		for (int r = topRow; r <= bottomRow; ++r) {
			for (int c = leftCol; c <= rightCol; ++c) {
				if (map.IsNextMapTile(c, r)) {
					return true;
				}
			}
		}
		return false;
	}

	bool IsPlayerShootingNextMapTile(const Player& player, const Map& map) {
		if (kMapChipSize <= 0) {
			return false;
		}

		const float fTile = static_cast<float>(kMapChipSize);
		for (int i = 0; i < Player::kMaxBullets; ++i) {
			const Bullet& bullet = player.bullets_[i];
			if (!bullet.isActive) {
				continue;
			}

			for (int j = 0; j < bullet.segmentCount; ++j) {
				const BeamSegment& seg = bullet.segments[j];
				float dx = seg.endX - seg.startX;
				float dy = seg.endY - seg.startY;
				float dist = std::sqrt(dx * dx + dy * dy);
				int steps = (std::max)(1, static_cast<int>(std::ceil(dist / 4.0f)));

				for (int s = 0; s <= steps; ++s) {
					float t = static_cast<float>(s) / static_cast<float>(steps);
					float px = seg.startX + dx * t;
					float py = seg.startY + dy * t;
					int col = static_cast<int>(std::floor(px / fTile));
					int row = static_cast<int>(std::floor(py / fTile));
					if (map.IsNextMapTile(col, row)) {
						return true;
					}
				}
			}
		}
		return false;
	}
}

// 雑魚敵の出現位置を探す。enemies[0]〜enemies[placedCount-1] とは重ならないようにする
bool FindEnemyPosition(const Map& map, const Player& player, const Enemy enemies[], int placedCount, float& outX, float& outY) {
	for (int attempt = 0; attempt < 300; attempt++) {
		int mapX = 2 + rand() % 20;
		int mapY = 3 + rand() % 11;
		float x = static_cast<float>(mapX * kMapChipSize);
		float y = static_cast<float>(mapY * kMapChipSize);

		if (map.IsSolidWorld(x + 32.0f, y + 32.0f)) {
			continue;
		}

		float dx = x - player.GetX();
		float dy = y - player.GetY();
		if (dx * dx + dy * dy < 350.0f * 350.0f) {
			continue;
		}

		bool tooClose = false;
		for (int i = 0; i < placedCount; i++) {
			float ex = x - enemies[i].GetX();
			float ey = y - enemies[i].GetY();
			if (enemies[i].IsAlive() && ex * ex + ey * ey < 128.0f * 128.0f) {
				tooClose = true;
				break;
			}
		}
		if (tooClose) {
			continue;
		}

		outX = x;
		outY = y;
		return true;
	}
	return false;
}

// 残っている雑魚敵を消して、新しく count 体出す
void SpawnEnemyWave(Enemy enemies[], int count, const Map& map, const Player& player) {
	for (int i = 0; i < kMaxEnemies; i++) {
		enemies[i] = Enemy();

		float x = 0.0f;
		float y = 0.0f;
		if (i < count && FindEnemyPosition(map, player, enemies, i, x, y)) {
			// 一斉に撃たないように、最初の発射タイミングをずらす
			enemies[i].Initialize(x, y, 60 + i * 11);
		}
	}
}

// 生き残っている雑魚敵を、新しいマップの空き位置へ移す
void RelocateEnemies(Enemy enemies[], const Map& map, const Player& player) {
	for (int i = 0; i < kMaxEnemies; i++) {
		if (!enemies[i].IsAlive()) {
			continue;
		}

		float x = 0.0f;
		float y = 0.0f;
		if (FindEnemyPosition(map, player, enemies, i, x, y)) {
			enemies[i].Relocate(x, y);
		}
		else {
			enemies[i].Disable();
		}
	}
}

// マップ切り替え時の雑魚敵の処理。新しい弱点フェーズなら出し直し、それ以外は移動だけ
void UpdateEnemiesOnMapShift(Enemy enemies[], const Map& map, const Player& player, const Boss& boss, int& spawnedPhase) {
	if (boss.HasBarrier() && boss.GetBarrierPhase() != spawnedPhase) {
		spawnedPhase = boss.GetBarrierPhase();
		SpawnEnemyWave(enemies, kEnemyCountByPhase[spawnedPhase], map, player);
	}
	else {
		RelocateEnemies(enemies, map, player);
	}
}

void ResetGame(Map& map, Player& player, Boss& boss, Enemy enemies[], int enemyCount) {
	map.Initialize();
	player.Initialize();
	boss.Initialize();

	// 全エフェクトの初期化
	Effect::Initialize();

	map.SetPhaseMap(boss.GetHpPhase());

	// 開始時は雑魚敵なし
	for (int i = 0; i < enemyCount; i++) {
		enemies[i] = Enemy();
	}
}

void LoadTutorialStage(Map& map, Player& player,
	Enemy enemies[], int enemyCount, int stage) {

	Effect::Initialize();

	player.Initialize();
	map.SetTutorialMap(stage);
	player.WarpToLeftSafePosition(map, 180.0f, 500.0f);

	for (int i = 0; i < enemyCount; i++) {
		enemies[i] = Enemy();
	}
}

void StartTutorial(Map& map, Player& player, Enemy enemies[], int enemyCount, int& tutorialStage) {
	map.Initialize();
	tutorialStage = 1;
	LoadTutorialStage(map, player, enemies, enemyCount, tutorialStage);
}

void StartMainPlay(Map& map, Player& player, Boss& boss, Enemy enemies[], int& spawnedEnemyPhase, int& previousShiftCount) {
	ResetGame(map, player, boss, enemies, kMaxEnemies);
	map.SetPhaseMap(boss.GetHpPhase());
	player.WarpToLeftSafePosition(map, 180.0f, 500.0f);
	boss.NotifyMapChanged(map);
	spawnedEnemyPhase = 0;
	previousShiftCount = map.GetShiftCount();
}

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Novice::Initialize(kWindowTitle, 1920, 1080);
	Novice::SetMouseCursorVisibility(0);

	std::srand(static_cast<unsigned int>(std::time(nullptr)));

	Map map;
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };
	Player player;
	Boss boss;

	boss.Initialize();
	map.SetPhaseMap(boss.GetHpPhase());
	player.WarpToLeftSafePosition(map, 180.0f, 500.0f);
	boss.NotifyMapChanged(map);

	Enemy enemies[kMaxEnemies];
	int spawnedEnemyPhase = 0;
	int tutorialStage = 1;
	GameScreen screen;

	ResetGame(map, player, boss, enemies, kMaxEnemies);
	int previousShiftCount = map.GetShiftCount();

	// 後から画像を用意したら、下の空文字列を画像ファイルのパスに変更してください。
	// 例: "Resources/title.png", "Resources/gameClear.png", "Resources/gameOver.png"
	screen.LoadResources(
		"", // タイトル画面画像
		"", // ゲームクリア画面画像
		""  // ゲームオーバー画面画像
	);

	screen.Start(GameScreen::Type::Title);
	Scene scene = Scene::Title;

	while (Novice::ProcessMessage() == 0) {
		Novice::BeginFrame();
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		switch (scene) {
		case Scene::Title:

			screen.Update(keys, preKeys);
			screen.Draw();

			if (screen.IsDecided()) {

				// 終了が選択されている場合
				if (screen.IsExitSelected()) {
					Novice::EndFrame();
					Novice::Finalize();
					return 0;
				}

				// スタートが選択されている場合
				StartTutorial(
					map,
					player,
					enemies,
					kMaxEnemies,
					tutorialStage
				);

				scene = Scene::Tutorial;
			}

			break;

		case Scene::Tutorial: {

			Effect::Update();

			player.Update(keys, preKeys, map, enemies, kMaxEnemies);
			ScreenShake::Update();
			map.Update();

			// R キーでチュートリアルをスキップして本編へ移行
			if (keys[DIK_R] != 0 && preKeys[DIK_R] == 0) {
				StartMainPlay(map, player, boss, enemies, spawnedEnemyPhase, previousShiftCount);
				scene = Scene::Play;
				break;
			}

			// '3' タイルに触れるかビームを当てたら次のマップへ進む
			bool advanceTriggered =
				IsPlayerTouchingNextMapTile(player, map) ||
				IsPlayerShootingNextMapTile(player, map);

			map.Draw();
			player.Draw();

			Effect::Draw();

			player.DrawMousePointer();

			if (tutorialStage == 1) {
				Novice::ScreenPrintf(80, 40, "[TUTORIAL 1/2] Touch or Shoot '3' to Go to Stage 2");
				Novice::ScreenPrintf(80, 70, "R : SKIP TO MAIN GAME");
			}
			else {
				Novice::ScreenPrintf(80, 40, "[TUTORIAL 2/2] Touch or Shoot '3' to Start Main Game");
				Novice::ScreenPrintf(80, 70, "R : SKIP TO MAIN GAME");
			}

			if (advanceTriggered) {
				if (tutorialStage == 1) {
					tutorialStage = 2;
					LoadTutorialStage(map, player, enemies, kMaxEnemies, tutorialStage);
				}
				else {
					StartMainPlay(map, player, boss, enemies, spawnedEnemyPhase, previousShiftCount);
					scene = Scene::Play;
				}
			}
			break;
		}

		case Scene::Play:

			// 画面シェイクの更新
			ScreenShake::Update();

			map.Draw();
			player.Draw();

			for (int i = 0; i < kMaxEnemies; i++) {
				enemies[i].Draw();
			}

			boss.Draw();

			Effect::Draw();

			player.DrawMousePointer();

			Effect::Update();

			player.Update(keys, preKeys, map, enemies, kMaxEnemies);
			boss.Update(player, map);

			if (boss.ConsumeMapChangeRequest()) {
				if (boss.HasBarrier()) {
					map.SetWeaknessMap(boss.GetBarrierPhase());
				}
				else {
					map.SetPhaseMap(boss.GetHpPhase());
				}
				player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
				boss.NotifyMapChanged(map);
			}

			for (int i = 0; i < kMaxEnemies; i++) {
				enemies[i].Update(player, map);
			}

			map.Update();

			if (previousShiftCount != map.GetShiftCount()) {
				previousShiftCount = map.GetShiftCount();

				player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
				boss.NotifyMapChanged(map);

				player.WarpToLeftArea(map);
				UpdateEnemiesOnMapShift(enemies, map, player, boss, spawnedEnemyPhase);
			}

			map.Draw();
			player.Draw();

			for (int i = 0; i < kMaxEnemies; i++) {
				enemies[i].Draw();
			}

			boss.Draw();

			Effect::Draw();

			// ポインターを最前面に描画
			player.DrawMousePointer();

			if (!boss.IsAlive()) {
				screen.Start(GameScreen::Type::GameClear);
				scene = Scene::GameClear;
			}
			else if (player.IsDead()) {
				screen.Start(GameScreen::Type::GameOver);
				scene = Scene::GameOver;
			}
			break;

		case Scene::GameClear:
		case Scene::GameOver:
			screen.Update(keys, preKeys);
			screen.Draw();
			if (screen.IsDecided()) {
				if (screen.GetResultChoice() == GameScreen::ResultChoice::Retry) {
					StartMainPlay(map, player, boss, enemies, spawnedEnemyPhase, previousShiftCount);
					scene = Scene::Play;
				}
				else {
					screen.Start(GameScreen::Type::Title);
					scene = Scene::Title;
				}
			}
			break;
		}

		Novice::EndFrame();
		if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
			break;
		}
	}

	Novice::Finalize();
	return 0;
}