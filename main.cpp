#include <Novice.h>
#include "player.h"
#include "map.h"
#include "boss.h"
#include "enemy.h"
#include <cstdlib>
#include <cstring>

const char kWindowTitle[] = "タイトル";

// 雑魚敵の数
const int kEnemyCount = 3;

// 雑魚敵をランダムな位置に出現させる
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

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	Novice::Initialize(kWindowTitle, 1920, 1080);
	Novice::SetMouseCursorVisibility(0);

	Map map;
	map.Initialize();

	char keys[256] = { 0 };
	char preKeys[256] = { 0 };

	Player player;
	player.Initialize();

	Boss boss;
	boss.Initialize();
	map.SetPhaseMap(boss.GetHpPhase());
	player.WarpToLeftSafePosition(map, 180.0f, 500.0f);
	boss.NotifyMapChanged(map);

	Enemy enemies[kEnemyCount];
	SpawnEnemies(enemies, kEnemyCount, map, player);

	int previousShiftCount = map.GetShiftCount();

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
			player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
			boss.NotifyMapChanged(map);
		}

		for (int i = 0; i < kEnemyCount; i++) {
			enemies[i].Update(player);
		}

		map.Update();

		// マップシフト発生時にプレイヤーを左へ・ボスを右へ移動し、雑魚敵を再配置
		if (previousShiftCount != map.GetShiftCount()) {
			previousShiftCount = map.GetShiftCount();
			player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
			boss.NotifyMapChanged(map);
			SpawnEnemies(enemies, kEnemyCount, map, player);
		}

		// 描画処理
		map.Draw();
		player.Draw();

		for (int i = 0; i < kEnemyCount; i++) {
			enemies[i].Draw();
		}

		boss.Draw();

		Novice::EndFrame();

		if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
			break;
		}
	}

	Novice::Finalize();
	return 0;
}