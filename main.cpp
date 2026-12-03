#include <Novice.h>
#include "player.h"
#include "map.h"
#include "boss.h"
#include "enemy.h"
#include "screen.h"
#include <cstdlib>
#include <cstring>


const char kWindowTitle[] = "タイトル";

const char kWindowTitle[] = "タイトル";
const int kEnemyCount = 3;


// 雑魚敵をランダムな位置に出現させる
enum class Scene {
	Title,
	Play,
	GameClear,
	GameOver
};

void SpawnEnemies(Enemy enemies[], int enemyCount, Map& map, Player& player) {
	for (int i = 0; i < enemyCount; i++) {
		float spawnX = 0.0f;
		float spawnY = 0.0f;
		bool foundPosition = false;

		for (int attempt = 0; attempt < 100; attempt++) {
			int mapX = 2 + rand() % 21;
			int mapY = 3 + rand() % 11;
			float x = static_cast<float>(mapX * kMapChipSize);
			float y = static_cast<float>(mapY * kMapChipSize);


			if (map.IsSolidWorld(x + 32.0f, y + 32.0f)) {
				continue;
			}

			float dx = x - player.GetX();
			float dy = y - player.GetY();

			if (dx * dx + dy * dy < 250.0f * 250.0f) {
				continue;
			}

			if (x > 1400.0f) {
				continue;
			}

			if (map.IsSolidWorld(x + 32.0f, y + 32.0f)) continue;

			float dx = x - player.GetX();
			float dy = y - player.GetY();
			if (dx * dx + dy * dy < 250.0f * 250.0f) continue;
			if (x > 1400.0f) continue;
      
			spawnX = x;
			spawnY = y;
			foundPosition = true;
			break;
		}


		if (foundPosition) {
			enemies[i].Initialize(spawnX, spawnY);
		}
	}
}

		if (foundPosition) enemies[i].Initialize(spawnX, spawnY);
	}
}

void ResetGame(Map& map, Player& player, Boss& boss, Enemy enemies[], int enemyCount) {
	map.Initialize();
	player.Initialize();
	boss.Initialize();
	for (int i = 0; i < enemyCount; i++) enemies[i] = Enemy();
	SpawnEnemies(enemies, enemyCount, map, player);
}

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Novice::Initialize(kWindowTitle, 1920, 1080);
	Novice::SetMouseCursorVisibility(0);

	Map map;
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };
	Player player;
	Boss boss;

	boss.Initialize();
	map.SetPhaseMap(boss.GetHpPhase());

	Enemy enemies[kEnemyCount];
	SpawnEnemies(enemies, kEnemyCount, map, player);

	int previousShiftCount = map.GetShiftCount();

	Enemy enemies[kEnemyCount];
	int previousShiftCount = 0;

	GameScreen screen;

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

		// 更新処理
		player.Update(
			keys,
			preKeys,
			map,
			enemies,
			kEnemyCount
		);

		boss.Update(player, map);

		// 弱点出現中なら75%/50%/25%専用マップへ、そうでなければ通常HPフェーズマップへ切り替え
		if (boss.ConsumeMapChangeRequest()) {
			if (boss.HasBarrier()) {
				map.SetWeaknessMap(boss.GetBarrierPhase());
			}
			else {
				map.SetPhaseMap(boss.GetHpPhase());
			}
		}

		for (int i = 0; i < kEnemyCount; i++) {
			enemies[i].Update(player);
		}

		map.Update();

		// マップシフト発生時にプレイヤーを移動し、雑魚敵を再配置
		if (previousShiftCount != map.GetShiftCount()) {
			previousShiftCount = map.GetShiftCount();
			player.ShiftBy(64.0f, 128.0f, map);
			SpawnEnemies(enemies, kEnemyCount, map, player);
		}

		// 描画処理
		map.Draw();
		player.Draw();

		for (int i = 0; i < kEnemyCount; i++) {
			enemies[i].Draw();
		switch (scene) {
		case Scene::Title:
			screen.Update(keys, preKeys);
			screen.Draw();
			if (screen.IsDecided()) {
				ResetGame(map, player, boss, enemies, kEnemyCount);
				previousShiftCount = map.GetShiftCount();
				scene = Scene::Play;
			}
			break;

		case Scene::Play:
			player.Update(keys, preKeys, map, enemies, kEnemyCount);
			boss.Update(player, map);
			for (int i = 0; i < kEnemyCount; i++) enemies[i].Update(player);
			map.Update();
			if (previousShiftCount != map.GetShiftCount()) {
				previousShiftCount = map.GetShiftCount();
				SpawnEnemies(enemies, kEnemyCount, map, player);
			}

			map.Draw();
			player.Draw();
			for (int i = 0; i < kEnemyCount; i++) enemies[i].Draw();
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
		if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) break;
	}

	Novice::Finalize();
	return 0;
}