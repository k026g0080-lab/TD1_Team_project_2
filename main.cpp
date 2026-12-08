#include <Novice.h>
#include "player.h"
#include "map.h"
#include "boss.h"
#include "enemy.h"
#include "screen.h"
#include <cstdlib>
#include <cstring>
#include <ctime>

const char kWindowTitle[] = "タイトル";
const int kMaxEnemies = 8;
// 弱点フェーズごとの雑魚敵の数（0:なし, 1:HP75%, 2:HP50%, 3:HP25%）
const int kEnemyCountByPhase[4] = { 0, 3, 5, 8 };

enum class Scene {
	Title,
	Play,
	GameClear,
	GameOver
};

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
		} else {
			enemies[i].Disable();
		}
	}
}

// マップ切り替え時の雑魚敵の処理。新しい弱点フェーズなら出し直し、それ以外は移動だけ
void UpdateEnemiesOnMapShift(Enemy enemies[], const Map& map, const Player& player, const Boss& boss, int& spawnedPhase) {
	if (boss.HasBarrier() && boss.GetBarrierPhase() != spawnedPhase) {
		spawnedPhase = boss.GetBarrierPhase();
		SpawnEnemyWave(enemies, kEnemyCountByPhase[spawnedPhase], map, player);
	} else {
		RelocateEnemies(enemies, map, player);
	}
}

void ResetGame(Map& map, Player& player, Boss& boss, Enemy enemies[], int enemyCount) {
	map.Initialize();
	player.Initialize();
	boss.Initialize();

	map.SetPhaseMap(boss.GetHpPhase());

	// 開始時は雑魚敵なし
	for (int i = 0; i < enemyCount; i++) {
		enemies[i] = Enemy();
	}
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
				ResetGame(map, player, boss, enemies, kMaxEnemies);
				map.SetPhaseMap(boss.GetHpPhase());
				player.WarpToLeftSafePosition(map, 180.0f, 500.0f);
				boss.NotifyMapChanged(map);
				spawnedEnemyPhase = 0;
				previousShiftCount = map.GetShiftCount();
				scene = Scene::Play;
			}
			break;

		case Scene::Play:
			player.Update(keys, preKeys, map, enemies, kMaxEnemies);
			boss.Update(player, map);

			if (boss.ConsumeMapChangeRequest()) {
				if (boss.HasBarrier()) {
					map.SetWeaknessMap(boss.GetBarrierPhase());
				} else {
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

			if (!boss.IsAlive()) {
				screen.Start(GameScreen::Type::GameClear);
				scene = Scene::GameClear;
			} else if (player.IsDead()) {
				screen.Start(GameScreen::Type::GameOver);
				scene = Scene::GameOver;
			}
			break;

		case Scene::GameClear:
		case Scene::GameOver:
			screen.Update(keys, preKeys);
			screen.Draw();
			if (screen.IsDecided()) {
				screen.Start(GameScreen::Type::Title);
				scene = Scene::Title;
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