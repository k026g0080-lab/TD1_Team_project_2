#include <Novice.h>
#include "player.h"
#include "map.h"
#include "boss.h"
#include "enemy.h"
#include "screen.h"
#include "Effect.h"
#include "ScreenShake.h"
#include "SoundEffect.h"
#include "Sound.h"
#include "DeathSlow.h"
#include "Fade.h"
#include "ClearEffect.h"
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
  
// BGMの初期化
Sound::Initialize();

// 効果音の初期化
SE::Initialize();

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

	bool isGameOverStarted = false;

	// 死亡時のスロー演出が開始されたか
	bool isDeathSlowStarted = false;

	bool isClearStarted = false;

	bool isClearResultStarted = false;

	while (Novice::ProcessMessage() == 0) {
		Novice::BeginFrame();
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);
		SE::Update();

		// フェードの更新
		Fade::Update();

		// フェード中はキー入力を無効化
		if (Fade::IsActive()) {
			memset(keys, 0, sizeof(keys));
			memset(preKeys, 0, sizeof(preKeys));
		}

		switch (scene) {
		case Scene::Title:

			Sound::PlayBGM(Sound::BGM::Title);

			screen.Update(keys, preKeys);
			screen.Draw();

			if (screen.IsDecided() && !Fade::IsActive()) {

				// 終了が選択されている場合
				if (screen.IsExitSelected()) {

					Sound::StopBGM();

					Novice::EndFrame();
					Novice::Finalize();
					return 0;
				}

				// スタートが選択されている場合
				Fade::Start([&]() {

					StartTutorial(
						map,
						player,
						enemies,
						kMaxEnemies,
						tutorialStage
					);

					scene = Scene::Tutorial;
				});
			}

			break;

		case Scene::Tutorial: {

			// チュートリアルBGM
			Sound::PlayBGM(Sound::BGM::Tutorial);

			Effect::Update();

			player.Update(keys, preKeys, map, enemies, kMaxEnemies);
			ScreenShake::Update();
			map.Update();

			// R キーでチュートリアルをスキップして本編へ移行
			if (!Fade::IsActive() &&
				keys[DIK_R] != 0 &&
				preKeys[DIK_R] == 0) {

				Fade::Start([&]() {

					StartMainPlay(
						map,
						player,
						boss,
						enemies,
						spawnedEnemyPhase,
						previousShiftCount
					);

					scene = Scene::Play;
					});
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
			} else {
				Novice::ScreenPrintf(80, 40, "[TUTORIAL 2/2] Touch or Shoot '3' to Start Main Game");
				Novice::ScreenPrintf(80, 70, "R : SKIP TO MAIN GAME");
			}

			if (advanceTriggered && !Fade::IsActive()) {

				SE::Play(SE::StageAdvance);

				Fade::Start([&]() {

					if (tutorialStage == 1) {

						tutorialStage = 2;

						LoadTutorialStage(
							map,
							player,
							enemies,
							kMaxEnemies,
							tutorialStage
						);
					}

					else {

						StartMainPlay(
							map,
							player,
							boss,
							enemies,
							spawnedEnemyPhase,
							previousShiftCount
						);

						scene = Scene::Play;
					}
				});
			}
			break;
		}

		case Scene::Play:

			// 通常のボス戦中のみ再生
			if (!isClearStarted && !isDeathSlowStarted) {
				Sound::PlayBGM(Sound::BGM::Boss);
			}

			// 死亡・クリア演出の更新
			DeathSlow::Update();
			ClearEffect::Update();

			// 画面シェイクは毎フレーム更新
			ScreenShake::Update();

#ifdef _DEBUG
			// Kキーでボスを強制撃破
			if (keys[DIK_K] && !preKeys[DIK_K]) {
				if (boss.IsAlive() && !player.IsDead()) {
					boss.DebugKill();
				}
			}
#endif

			// ゲーム本体の更新速度を制御
			if (isClearStarted
				? ClearEffect::ShouldUpdate()
				: DeathSlow::ShouldUpdate()) {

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
					if (!player.IsDead()) {
						player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
					}
					boss.NotifyMapChanged(map);
				}

				for (int i = 0; i < kMaxEnemies; i++) {
					enemies[i].Update(player, map);
				}

				map.Update();

				if (previousShiftCount != map.GetShiftCount()) {
					previousShiftCount = map.GetShiftCount();

					if (!player.IsDead()) {
						player.WarpToLeftSafePosition(map, 180.0f, player.GetY());
					}

					boss.NotifyMapChanged(map);

					if (!player.IsDead()) {
						player.WarpToLeftArea(map);
					}

					UpdateEnemiesOnMapShift(
						enemies,
						map,
						player,
						boss,
						spawnedEnemyPhase
					);
				}
			}

			// ==========================================
			// クリア演出開始
			// ==========================================
			if (!boss.IsAlive() &&
				!player.IsDead() &&
				!isClearStarted) {

				isClearStarted = true;

				// ボス戦BGMを停止
				Sound::StopBGM();

				ClearEffect::Start();

				// 強烈な画面シェイク
				ScreenShake::Start(45.0f, 60);
			}

			// ==========================================
// ボスの連鎖爆発
// ==========================================
			if (ClearEffect::ShouldChainExplode()) {

				float size = boss.GetDrawSize();

				// ボス全身のランダムな位置
				float offsetX =
					(static_cast<float>(rand() % 1001) /
						1000.0f - 0.5f) * size * 0.8f;

				float offsetY =
					(static_cast<float>(rand() % 1001) /
						1000.0f - 0.5f) * size * 0.8f;

				// ボスの振動も爆発位置に反映
				float explosionX =
					boss.GetCenterX() +
					offsetX +
					ClearEffect::bossShakeX;

				float explosionY =
					boss.GetCenterY() +
					offsetY +
					ClearEffect::bossShakeY;

				// 小規模な爆発を生成
				DeathEffect::Spawn(
					explosionX,
					explosionY
				);

				// 爆発するたびに軽く画面を揺らす
				ScreenShake::Start(12.0f, 10);
			}

			// ==========================================
			// ボスの爆散
			// ==========================================
			if (ClearEffect::ShouldExplode()) {

				// 大量の破片と爆発を生成
				BossExplosionEffect::Spawn(
					boss.GetCenterX(),
					boss.GetCenterY(),
					boss.GetDrawSize()
				);

				// 大量の煙を生成
				SmokeEffect::SpawnExplosion(
					boss.GetCenterX(),
					boss.GetCenterY(),
					boss.GetDrawSize()
				);

				// ボスを消滅させる
				ClearEffect::Explode();

				// 衝撃波を発生させる
				ClearEffect::SpawnShockwave(
					boss.GetCenterX(),
					boss.GetCenterY()
				);

				// 爆散時の強烈な画面シェイク
				ScreenShake::Start(80.0f, 90);
			}

			// ==========================================
			// 死亡時のフラッシュ・スロー演出
			// ==========================================

			if (player.IsDead() &&
				!isDeathSlowStarted &&
				!isClearStarted) {

				isDeathSlowStarted = true;

				// ボス戦BGMを停止
				Sound::StopBGM();

				DeathSlow::Start();
			}

			// ==========================================
			// ゲームオーバー演出
			// ==========================================
			
			// 倒れてから2秒経過したら演出開始
			if (!isClearStarted &&
				player.IsDead() &&
				player.IsDown() &&
				player.GetDownTimer() >= 120 &&
				!isGameOverStarted) {

				isGameOverStarted = true;

				screen.StartGameOver();
        
        SE::Play(SE::GameOver);
			}

			// ゲームオーバー演出の更新
			if (isGameOverStarted) {

				screen.UpdateGameOver(
					keys,
					preKeys,
					player.GetX() + player.GetWidth() / 2.0f,
					player.GetY() + player.GetHeight() / 2.0f
				);

				if (screen.IsZoomFinished()) {
					Sound::PlayBGM(Sound::BGM::GameOver);
				}
			}

			// ==========================================
			// クリア画面の開始
			// ==========================================
			
			// ボスが爆散してから4秒経過
			if (ClearEffect::CanShowResult() &&
				!isClearResultStarted) {

				isClearResultStarted = true;

        screen.StartGameClear();
        SE::Play(SE::GameClear);
			}

			// ==========================================
			// クリア画面の更新
			// ==========================================
			if (isClearResultStarted) {

				screen.UpdateGameClear(
					keys,
					preKeys,
					player.GetX() + player.GetWidth() / 2.0f,
					player.GetY() + player.GetHeight() / 2.0f
				);

				// ↓ここから追加
				if (screen.IsZoomFinished()) {
					Sound::PlayBGM(Sound::BGM::GameClear);
				}
				// ↑ここまで追加
			}

			// 画面シェイクで背景の裏が見える部分を黒くする
			Novice::DrawBox(
				0, 0,
				1920, 1080,
				0.0f,
				BLACK,
				kFillModeSolid
			);

			map.Draw();
			player.Draw();

			for (int i = 0; i < kMaxEnemies; i++) {
				enemies[i].Draw();
			}

			boss.Draw();

			// 爆散後の残光
			ClearEffect::DrawAfterGlow();

			// 衝撃波
			ClearEffect::DrawShockwave();

			// 破片・爆発・煙
			Effect::Draw();

			// クリア演出の白いフラッシュ
			ClearEffect::Draw();

			// 死亡時の白いフラッシュ
			DeathSlow::Draw();

			// 生存中のみマウスポインターを表示
			if (!player.IsDead()) {
				player.DrawMousePointer();
			}

			// ==========================================
			// ゲームオーバー画面
			// ==========================================
			if (isGameOverStarted) {

				screen.DrawGameOver();

				// 選択肢が決定された
				if (screen.IsDecided() && !Fade::IsActive()) {

					Fade::Start([&]() {

						isGameOverStarted = false;
						isDeathSlowStarted = false;

						ScreenShake::Initialize();
						DeathSlow::Initialize();

						// 再挑戦
						if (screen.GetResultChoice() ==
							GameScreen::ResultChoice::Retry) {

							StartMainPlay(
								map,
								player,
								boss,
								enemies,
								spawnedEnemyPhase,
								previousShiftCount
							);

							scene = Scene::Play;
						}

						// タイトルへ戻る
						else {

							screen.Start(GameScreen::Type::Title);

							scene = Scene::Title;
						}
						});
				}
			}

			// ==========================================
			// ゲームクリア画面
			// ==========================================
			else if (isClearResultStarted) {

				screen.DrawGameClear();

				// 選択肢が決定された
				if (screen.IsDecided() && !Fade::IsActive()) {

					Fade::Start([&]() {

						// 各演出の状態をリセット
						isClearStarted = false;
						isClearResultStarted = false;
						isGameOverStarted = false;
						isDeathSlowStarted = false;

						// 各機能を初期化
						ClearEffect::Initialize();
						DeathSlow::Initialize();
						ScreenShake::Initialize();

						// 再挑戦
						if (screen.GetResultChoice() ==
							GameScreen::ResultChoice::Retry) {

							StartMainPlay(
								map,
								player,
								boss,
								enemies,
								spawnedEnemyPhase,
								previousShiftCount
							);

							scene = Scene::Play;
						}

						// タイトルへ戻る
						else {

							screen.Start(GameScreen::Type::Title);

							scene = Scene::Title;
						}
						});
				}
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
				} else {
					screen.Start(GameScreen::Type::Title);
					scene = Scene::Title;
				}
			}
			break;
					}

					// フェードを画面の最前面に描画
					Fade::Draw();

					Novice::EndFrame();
					if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
						break;
					}
				}

				Sound::StopBGM();

				Novice::Finalize();
				return 0;
			}