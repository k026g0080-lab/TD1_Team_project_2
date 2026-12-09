#include "boss.h"
#include <Novice.h>
#include "Effect.h"
#include "ScreenShake.h"
#include "ClearEffect.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
	bool IsValidFloat(float v) {
		return std::isfinite(v) != 0;
	}

	bool IsValidMapConfig() {
		return (kMapChipSize > 0) && (kMapWidth > 0) && (kMapHeight > 0);
	}

	float DistanceSqPointToSegment(
		float px, float py,
		float ax, float ay,
		float bx, float by
	) {
		float abx = bx - ax;
		float aby = by - ay;
		float apx = px - ax;
		float apy = py - ay;

		float abLenSq = abx * abx + aby * aby;
		if (abLenSq <= 1e-6f) {
			return apx * apx + apy * apy;
		}

		float t = (apx * abx + apy * aby) / abLenSq;
		t = (std::max)(0.0f, (std::min)(1.0f, t));

		float closestX = ax + abx * t;
		float closestY = ay + aby * t;

		float dx = px - closestX;
		float dy = py - closestY;
		return dx * dx + dy * dy;
	}

	bool CheckSegmentToBox(float x1, float y1, float x2, float y2, float radius, float rx, float ry, float rw, float rh) {
		if (!IsValidFloat(x1) || !IsValidFloat(y1) || !IsValidFloat(x2) || !IsValidFloat(y2) ||
			!IsValidFloat(radius) || !IsValidFloat(rx) || !IsValidFloat(ry) || !IsValidFloat(rw) || !IsValidFloat(rh)) {
			return false;
		}
		if (radius < 0.0f || rw <= 0.0f || rh <= 0.0f) {
			return false;
		}

		float minX = rx - radius;
		float maxX = rx + rw + radius;
		float minY = ry - radius;
		float maxY = ry + rh + radius;

		float dx = x2 - x1;
		float dy = y2 - y1;

		float tMin = 0.0f;
		float tMax = 1.0f;

		if (std::abs(dx) < 1e-6f) {
			if (x1 < minX || x1 > maxX) {
				return false;
			}
		} else {
			float invDx = 1.0f / dx;
			float t1 = (minX - x1) * invDx;
			float t2 = (maxX - x1) * invDx;
			if (t1 > t2) {
				std::swap(t1, t2);
			}
			tMin = (std::max)(tMin, t1);
			tMax = (std::min)(tMax, t2);
			if (tMin > tMax) {
				return false;
			}
		}

		if (std::abs(dy) < 1e-6f) {
			if (y1 < minY || y1 > maxY) {
				return false;
			}
		} else {
			float invDy = 1.0f / dy;
			float t1 = (minY - y1) * invDy;
			float t2 = (maxY - y1) * invDy;
			if (t1 > t2) {
				std::swap(t1, t2);
			}
			tMin = (std::max)(tMin, t1);
			tMax = (std::min)(tMax, t2);
			if (tMin > tMax) {
				return false;
			}
		}

		return true;
	}

	bool CheckBoxToBox(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
		return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
	}

	// 点 (px, py) から線分 (x1, y1)-(x2, y2) までの最短距離
	float DistancePointToSegment(float px, float py, float x1, float y1, float x2, float y2) {
		float dx = x2 - x1;
		float dy = y2 - y1;
		float lenSq = dx * dx + dy * dy;
		float t = 0.0f;
		if (lenSq > 0.0f) {
			t = ((px - x1) * dx + (py - y1) * dy) / lenSq;
			t = (std::max)(0.0f, (std::min)(1.0f, t));
		}
		float cx = x1 + dx * t;
		float cy = y1 + dy * t;
		float ex = px - cx;
		float ey = py - cy;
		return std::sqrt(ex * ex + ey * ey);
	}

	// 太さを持つ線分をテクスチャ付き四角形で描画
	void DrawThickSegment(float x1, float y1, float x2, float y2, float thickness, int texture, unsigned int color) {
		if (texture < 0) {
			return;
		}
		float dx = x2 - x1;
		float dy = y2 - y1;
		float len = std::sqrt(dx * dx + dy * dy);
		if (len <= 0.0f) {
			return;
		}
		float nx = -dy / len * thickness * 0.5f;
		float ny = dx / len * thickness * 0.5f;
		ScreenShake::DrawQuad(
			static_cast<int>(x1 + nx), static_cast<int>(y1 + ny),
			static_cast<int>(x2 + nx), static_cast<int>(y2 + ny),
			static_cast<int>(x1 - nx), static_cast<int>(y1 - ny),
			static_cast<int>(x2 - nx), static_cast<int>(y2 - ny),
			0, 0, 1, 1, texture, color);
	}

	// ============================================================
	// 攻撃パターンの調整用パラメータ（HPフェーズ 0:100% / 1:75% / 2:50% / 3:25%）
	// ============================================================
	constexpr float kPi = 3.14159265f;

	// ワープで最低限離れる距離
	constexpr float kWarpMinDistance = 200.0f;

	// 弾の連射
	constexpr int kBulletRepeatGap = 6;        // 2連射のときの間隔（フレーム）
	constexpr int kBulletLifeFrames = 240;     // 弾の寿命
	constexpr float kBulletSpread = 0.30f;     // 多方向弾の角度間隔（ラジアン）

	// チャージビーム
	constexpr float kBeamLength = 2200.0f;
	constexpr float kBeamSweepOffset = 0.9f;   // 掃射の開始角度（真左からのずれ・ラジアン）
	constexpr float kBeamPlayerRadius = 28.0f; // ビーム当たり判定でのプレイヤー半径

	// 地面からの棘
	constexpr int kSpikeWaveCount[4] = { 1, 2, 3, 5 };       // 生える回数
	constexpr int kSpikeWarnFrames[4] = { 60, 60, 40, 30 };  // 予兆の長さ（短いほど速い）
	constexpr int kSpikeWaveGap[4] = { 0, 45, 40, 30 };      // 次の棘までの間隔
	constexpr int kSpikeRiseFrames = 1;                      // 瞬時に出現
	constexpr int kSpikeHoldFrames = 60;                     // 出っぱなしの時間（60 = 1秒）
	constexpr int kSpikeRetractFrames = 10;                  // 引っ込むまで
	constexpr float kSpikeWidth = 96.0f;
	constexpr float kSpikeHeight = 150.0f;

	// 時限爆弾（HP50%以降）
	constexpr int kBombCount[4] = { 0, 0, 3, 5 };
	constexpr int kBombFuseFrames = 480;       // 爆発までの時間（480 = 8秒）
	constexpr int kBombHp = 4;                 // 壊すのに必要なビーム命中数
	constexpr float kBombRadius = 36.0f;
	constexpr float kBombSpeed = 2.0f;
	constexpr float kBombHoming = 0.03f;
	constexpr float kBombSpread = 0.45f;
	constexpr float kExplosionRadius = 220.0f;
	constexpr int kExplosionFrames = 24;

	// 円形爆撃（HP75%以降）：予測円が満ちたら爆発する
	constexpr int kStrikeCount[4] = { 0, 3, 4, 6 };          // 落とす回数
	constexpr int kStrikeWarnFrames[4] = { 0, 75, 60, 45 };  // 予測円の長さ（短いほど速い）
	constexpr int kStrikeGap[4] = { 0, 35, 28, 20 };         // 次の爆撃までの間隔
	constexpr int kStrikeBlastFrames = 14;                   // 爆発の見た目の長さ
	constexpr float kStrikeRadius = 120.0f;                  // 爆撃の半径
}

void Boss::Initialize() {
	x_ = 1480.0f;
	y_ = 400.0f;
	width_ = 160.0f;
	height_ = 160.0f;

	minX_ = 1120.0f;
	maxX_ = 1660.0f;

	maxHp_ = (maxHp_ > 0) ? maxHp_ : 1000;
	hp_ = maxHp_;
	isAlive_ = true;
	damageTimer_ = 0;

	hpPhase_ = 0;
	mapChangeRequested_ = false;
	pendingMapChangeAfterStun_ = false;
	stunTimer_ = 0;

	chargeDuration_ = 90;
	attackDuration_ = 90;
	cooldownDuration_ = 60;
	normalDuration_ = 180;
	burstCountPerShot_ = 1;

	hasBarrier_ = false;
	barrierPhase_ = 0;
	clearedBarrierCount_ = 0;
	phase1Triggered_ = false;
	phase2Triggered_ = false;
	phase3Triggered_ = false;
	barrierTimer_ = 0;

	rightSpawnX_ = 1480.0f;
	rightSpawnY_ = 400.0f;

	weakSpotCount_ = 0;
	weakMaxHpPerSpot_ = 40;
	for (int i = 0; i < kMaxWeakSpots; i++) {
		weakSpots_[i] = WeakSpot{};
	}

	bulletSpeed_ = 8.0f;
	bulletRadius_ = 20.0f;
	homingStrength_ = 0.08f;
	shootInterval_ = 15;
	beamHeight_ = 100.0f;

	state_ = State::Normal;
	stateTimer_ = normalDuration_;

	shootTimer_ = 0;
	targetX_ = 0.0f;
	targetY_ = 0.0f;

	for (int i = 0; i < kMaxHomingBullets; i++) {
		bullets_[i].isActive = false;
	}

	attackType_ = AttackType::Bullets;
	lastAttackType_ = AttackType::Bullets;
	beamIsSweep_ = false;
	sweepFromAbove_ = true;
	repeatPending_ = 0;
	repeatTimer_ = 0;
	lastShiftCount_ = -1;
	warpEffectTimer_ = 0;
	ClearHazards();

	if (whiteTexture_ < 0) {
		whiteTexture_ = Novice::LoadTexture("./NoviceResources/white1x1.png");
	}

	// ボスの画像を読み込む
	if (bossTexture_ < 0) {
		bossTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/bossIdle.png"
		);
	}

	// ダウン開始画像
	if (downStartTexture_ < 0) {
		downStartTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossDownStart.png"
		);
	}

	// ダウン中画像
	if (downLoopTexture_ < 0) {
		downLoopTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossDownLoop.png"
		);
	}

	// バリア画像
	if (barrierTexture_ < 0) {
		barrierTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossBarrier.png"
		);
	}

	// ビーム発射時
	if (beamStartTexture_ < 0) {
		beamStartTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossBeamStart.png");
	}

	// ビーム発射中
	if (beamLoopTexture_ < 0) {
		beamLoopTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossBeamLoop.png");
	}

	// 弱点
	if (weakPointTexture_ < 0) {
		weakPointTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossWeakPoint.png");
	}

	// ボス弾
	if (bossBulletTexture_ < 0) {
		bossBulletTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossBullet.png");
	}

	// 棘の予告画像
	if (spikeWarningTexture_ < 0) {
		spikeWarningTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossSpikeWarning.png"
		);
	}

	// ビームの予告画像
	if (beamWarningTexture_ < 0) {
		beamWarningTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/BossBeamWarning.png"
		);
	}

	hpBar_.Initialize(
		"./NoviceResources/Resources/BossHPFrame.png",
		"./NoviceResources/Resources/BossHPGauge.png",
		"./NoviceResources/Resources/BossHPBack.png",
		800
	);

	bossWhiteTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/BossWhite.png"
	);

	downStartWhiteTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/BossDownStartWhite.png"
	);

	downLoopWhiteTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/BossDownLoopWhite.png"
	);

	if (spikeTexture_ < 0) spikeTexture_ = Novice::LoadTexture("./NoviceResources/Resources/BossSpike.png");
	if (bombTexture_ < 0) bombTexture_ = Novice::LoadTexture("./NoviceResources/Resources/BossBomb.png");
	if (hazardSmokeTexture_ < 0) hazardSmokeTexture_ = Novice::LoadTexture("./NoviceResources/Resources/SmokeLarge.png");

	// バリアの透明度と回転角度を初期化
	barrierAlpha_ = 0.0f;
	barrierAngle_ = 0.0f;

	// ボスの演出初期化
	wobbleAngle_ = 0.0f;

	hitEffectTimer_ = 0;
	hitShakeX_ = 0.0f;
	hitShakeY_ = 0.0f;

	// アニメーションの初期化
	animationFrame_ = 0;
	animationTimer_ = 0;

	UpdateBehaviorByHp(nullptr);

	mapChangeRequested_ = false;
	pendingMapChangeAfterStun_ = false;
}

void Boss::UpdateBehaviorByHp(const Map* map) {
	if (maxHp_ <= 0) {
		return;
	}

	float hpRatio = static_cast<float>(hp_) / static_cast<float>(maxHp_);
	int nextPhase = 0;

	if (hpRatio <= 0.25f) {
		nextPhase = 3; // HP 25%以下
	} else if (hpRatio <= 0.50f) {
		nextPhase = 2; // HP 50%以下（25%超）
	} else if (hpRatio <= 0.75f) {
		nextPhase = 1; // HP 75%以下（50%超）
	} else {
		nextPhase = 0; // HP 100% 〜 75%超
	}

	if (nextPhase != hpPhase_) {
		hpPhase_ = nextPhase;

		switch (hpPhase_) {
		case 0:
			bulletSpeed_ = 8.0f;
			homingStrength_ = 0.08f;
			shootInterval_ = 15;
			burstCountPerShot_ = 1;
			beamHeight_ = 100.0f;
			normalDuration_ = 180;
			chargeDuration_ = 90;
			attackDuration_ = 90;
			cooldownDuration_ = 60;
			break;

		case 1:
			bulletSpeed_ = 9.0f;
			homingStrength_ = 0.10f;
			shootInterval_ = 16;
			burstCountPerShot_ = 2; // 2方向
			beamHeight_ = 110.0f;
			normalDuration_ = 150;
			chargeDuration_ = 80;
			attackDuration_ = 95;
			cooldownDuration_ = 50;
			break;

		case 2:
			bulletSpeed_ = 11.5f;
			homingStrength_ = 0.12f;
			shootInterval_ = 24;
			burstCountPerShot_ = 2; // 2方向・高速・2連射
			beamHeight_ = 120.0f;
			normalDuration_ = 130;
			chargeDuration_ = 70;
			attackDuration_ = 100;
			cooldownDuration_ = 40;
			break;

		case 3:
			bulletSpeed_ = 13.0f;
			homingStrength_ = 0.12f;
			shootInterval_ = 24;
			burstCountPerShot_ = 3; // 3方向・高速・2連射
			beamHeight_ = 135.0f;
			normalDuration_ = 110;
			chargeDuration_ = 60;
			attackDuration_ = 110;
			cooldownDuration_ = 30;
			break;
		}

		if (!hasBarrier_) {
			if (stunTimer_ > 0 || state_ == State::Stun) {
				pendingMapChangeAfterStun_ = true;
			} else {
				mapChangeRequested_ = true;
				if (map != nullptr) {
					PlaceOnRightSafePosition(*map);
				}
			}
		}
	}
}

void Boss::SyncWeaknessesFromMap(const Map& map) {
	if (!IsValidMapConfig()) {
		return;
	}

	const float chipSize = static_cast<float>(kMapChipSize);

	for (int i = 0; i < weakSpotCount_; i++) {
		WeakSpot& spot = weakSpots_[i];
		if (!spot.isAlive) {
			continue;
		}

		if (spot.gridCol >= 0 && spot.gridRow >= 0) {
			if (!map.IsWeaknessTile(spot.gridCol, spot.gridRow)) {
				spot.isAlive = false;
				spot.hp = 0;
				continue;
			}
			spot.x = static_cast<float>(spot.gridCol) * chipSize;
			spot.y = static_cast<float>(spot.gridRow) * chipSize;
		}
		spot.width = chipSize;
		spot.height = chipSize;
	}
}

int Boss::GetRemainingWeakCount() const {
	int count = 0;
	for (int i = 0; i < weakSpotCount_; i++) {
		if (weakSpots_[i].isAlive) {
			count++;
		}
	}
	return count;
}

bool Boss::IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const {
	if (!IsValidMapConfig()) {
		return false;
	}
	const float fTile = static_cast<float>(kMapChipSize);
	const float eps = 0.001f;

	int leftCol = (std::max)(0, static_cast<int>(std::floor(boxX / fTile)));
	int rightCol = (std::min)(kMapWidth - 1, static_cast<int>(std::floor((boxX + boxW - eps) / fTile)));
	int topRow = (std::max)(0, static_cast<int>(std::floor(boxY / fTile)));
	int bottomRow = (std::min)(kMapHeight - 1, static_cast<int>(std::floor((boxY + boxH - eps) / fTile)));

	for (int r = topRow; r <= bottomRow; ++r) {
		for (int c = leftCol; c <= rightCol; ++c) {
			if (map.IsSolid(c, r)) {
				return true;
			}
		}
	}
	return false;
}

void Boss::PlaceOnRightSafePosition(const Map& map) {
	float candidateX = rightSpawnX_;
	float candidateY = rightSpawnY_;

	// 定位置が壁に重なるマップでは、定位置に一番近い空き位置を使う
	if (IsValidMapConfig() && IsBoxCollidingWithMap(candidateX, candidateY, width_, height_, map)) {
		float bestDistSq = -1.0f;
		for (float tryX = maxX_ - width_; tryX >= minX_; tryX -= 8.0f) {
			for (float tryY = 100.0f; tryY <= 900.0f - height_; tryY += 8.0f) {
				float dx = tryX - rightSpawnX_;
				float dy = tryY - rightSpawnY_;
				float distSq = dx * dx + dy * dy;
				if (bestDistSq >= 0.0f && distSq >= bestDistSq) {
					continue;
				}
				if (!IsBoxCollidingWithMap(tryX, tryY, width_, height_, map)) {
					candidateX = tryX;
					candidateY = tryY;
					bestDistSq = distSq;
				}
			}
		}
		if (bestDistSq < 0.0f) {
			ResolveOverlapWithMap(candidateX, candidateY, width_, height_, map);
		}
	}

	x_ = candidateX;
	y_ = candidateY;
	warpEffectTimer_ = 0;

	if (stunTimer_ > 0 || state_ == State::Stun) {
		state_ = State::Stun;
		stateTimer_ = stunTimer_;
	} else {
		state_ = State::Normal;
		stateTimer_ = normalDuration_;
	}
	shootTimer_ = 0;
}

void Boss::WarpToRandomPosition(const Player& player, const Map& map) {
	(void)player;

	if (!IsValidMapConfig()) {
		return;
	}

	// 毎回同じような場所にならないように、今の位置から離れた場所を優先する
	const float minDistances[2] = { kWarpMinDistance, 1.0f };

	for (float minDistance : minDistances) {
		float chosenX = x_;
		float chosenY = y_;
		int found = 0;

		for (float tryX = minX_; tryX <= maxX_ - width_; tryX += 16.0f) {
			for (float tryY = 100.0f; tryY <= 900.0f - height_; tryY += 16.0f) {
				float dx = tryX - x_;
				float dy = tryY - y_;
				if (dx * dx + dy * dy < minDistance * minDistance) {
					continue;
				}
				if (IsBoxCollidingWithMap(tryX, tryY, width_, height_, map)) {
					continue;
				}

				// 候補の中から均等な確率で1つ選ぶ
				found++;
				if (std::rand() % found == 0) {
					chosenX = tryX;
					chosenY = tryY;
				}
			}
		}

		if (found > 0) {
			warpFromX_ = x_ + width_ / 2.0f;
			warpFromY_ = y_ + height_ / 2.0f;
			warpEffectTimer_ = kWarpEffectFrames;

			// 移動先だけ保存する
			warpToX_ = chosenX;
			warpToY_ = chosenY;

			return;
		}
	}
}

void Boss::StartWeakPhase(int phase, Player& player, Map& map) {
	barrierPhase_ = phase;
	hasBarrier_ = true;
	barrierTimer_ = 0;
	stunTimer_ = 0;
	pendingMapChangeAfterStun_ = false;

	if (phase == 1) {
		weakMaxHpPerSpot_ = 35;
	} else if (phase == 2) {
		weakMaxHpPerSpot_ = 45;
	} else {
		weakMaxHpPerSpot_ = 55;
	}

	for (int i = 0; i < kMaxWeakSpots; i++) {
		weakSpots_[i] = WeakSpot{};
	}
	weakSpotCount_ = 0;

	if (IsValidMapConfig()) {
		map.SetWeaknessMap(barrierPhase_);

		const float chipSize = static_cast<float>(kMapChipSize);
		for (int r = 0; r < kMapHeight && weakSpotCount_ < kMaxWeakSpots; ++r) {
			for (int c = 0; c < kMapWidth && weakSpotCount_ < kMaxWeakSpots; ++c) {
				if (map.IsWeaknessTile(c, r)) {
					WeakSpot& spot = weakSpots_[weakSpotCount_];
					spot.gridCol = c;
					spot.gridRow = r;
					spot.x = static_cast<float>(c) * chipSize;
					spot.y = static_cast<float>(r) * chipSize;
					spot.width = chipSize;
					spot.height = chipSize;
					spot.maxHp = weakMaxHpPerSpot_;
					spot.hp = weakMaxHpPerSpot_;
					spot.hitFlashTimer = 0;
					spot.hitCooldown = 0;
					spot.isAlive = true;
					weakSpotCount_++;
				}
			}
		}

		PlaceOnRightSafePosition(map);
	}

	mapChangeRequested_ = false;
	(void)player;
}

void Boss::CancelHomingBulletsByBeam(const Player& player, float beamHalfWidth) {
	const int maxSegs = static_cast<int>(
		sizeof(player.bullets_[0].segments) / sizeof(player.bullets_[0].segments[0])
		);

	for (int b = 0; b < kMaxHomingBullets; b++) {
		HomingBullet& homing = bullets_[b];
		if (!homing.isActive) {
			continue;
		}

		bool canceled = false;

		for (int i = 0; i < Player::kMaxBullets; i++) {
			const Bullet& playerBullet = player.bullets_[i];
			if (!playerBullet.isActive) {
				continue;
			}

			float hitRadius = homing.radius + beamHalfWidth;
			float hitRadiusSq = hitRadius * hitRadius;

			int segCount = (std::max)(0, (std::min)(playerBullet.segmentCount, maxSegs));
			for (int j = 0; j < segCount; j++) {
				const BeamSegment& seg = playerBullet.segments[j];
				float distSq = DistanceSqPointToSegment(
					homing.x, homing.y,
					seg.startX, seg.startY,
					seg.endX, seg.endY
				);

				if (distSq <= hitRadiusSq) {
					homing.isActive = false;
					canceled = true;
					break;
				}
			}

			if (canceled) {
				break;
			}
		}
	}
}

bool Boss::TryStartWeakPhase(Player& player, Map& map) {
	if (hasBarrier_ || stunTimer_ > 0 || state_ == State::Stun || pendingMapChangeAfterStun_) {
		return false;
	}

	if (!phase1Triggered_ && hp_ <= (maxHp_ * 3) / 4) {
		phase1Triggered_ = true;
		StartWeakPhase(1, player, map);
		return true;
	}
	if (!phase2Triggered_ && hp_ <= maxHp_ / 2) {
		phase2Triggered_ = true;
		StartWeakPhase(2, player, map);
		return true;
	}
	if (!phase3Triggered_ && hp_ <= maxHp_ / 4) {
		phase3Triggered_ = true;
		StartWeakPhase(3, player, map);
		return true;
	}
	return false;
}

void Boss::SanitizeState() {
	if (!IsValidFloat(x_)) x_ = 1480.0f;
	if (!IsValidFloat(y_)) y_ = 400.0f;
	if (!IsValidFloat(width_) || width_ <= 0.0f) width_ = 160.0f;
	if (!IsValidFloat(height_) || height_ <= 0.0f) height_ = 160.0f;

	if (maxHp_ <= 0) maxHp_ = 1;
	hp_ = (std::max)(0, (std::min)(hp_, maxHp_));

	if (hp_ <= 0) {
		isAlive_ = false;
	}
	if (barrierTimer_ < 0) barrierTimer_ = 0;
	if (damageTimer_ < 0) damageTimer_ = 0;
	if (stunTimer_ < 0) stunTimer_ = 0;

	if (state_ == State::Stun && stunTimer_ <= 0) {
		state_ = State::Normal;
		stateTimer_ = normalDuration_;
	}

	for (int i = 0; i < weakSpotCount_; i++) {
		if (!IsValidFloat(weakSpots_[i].x)) weakSpots_[i].x = 0.0f;
		if (!IsValidFloat(weakSpots_[i].y)) weakSpots_[i].y = 0.0f;
		if (!IsValidFloat(weakSpots_[i].width) || weakSpots_[i].width <= 0.0f) weakSpots_[i].width = static_cast<float>(kMapChipSize);
		if (!IsValidFloat(weakSpots_[i].height) || weakSpots_[i].height <= 0.0f) weakSpots_[i].height = static_cast<float>(kMapChipSize);
		if (weakSpots_[i].maxHp <= 0) weakSpots_[i].maxHp = 1;
		weakSpots_[i].hp = (std::max)(0, (std::min)(weakSpots_[i].hp, weakSpots_[i].maxHp));
		if (weakSpots_[i].hitFlashTimer < 0) weakSpots_[i].hitFlashTimer = 0;
		if (weakSpots_[i].hitCooldown < 0) weakSpots_[i].hitCooldown = 0;
	}
}

void Boss::ResolveOverlapWithMap(float& boxX, float& boxY, float boxW, float boxH, const Map& map) {
	if (!IsValidMapConfig()) {
		return;
	}
	if (!IsValidFloat(boxX) || !IsValidFloat(boxY) || !IsValidFloat(boxW) || !IsValidFloat(boxH)) {
		return;
	}
	if (boxW <= 0.0f || boxH <= 0.0f) {
		return;
	}

	const float fTile = static_cast<float>(kMapChipSize);
	const float eps = 0.001f;

	for (int iter = 0; iter < 4; ++iter) {
		bool pushed = false;

		int leftCol = (std::max)(0, static_cast<int>(std::floor(boxX / fTile)));
		int rightCol = (std::min)(kMapWidth - 1, static_cast<int>(std::floor((boxX + boxW - eps) / fTile)));
		int topRow = (std::max)(0, static_cast<int>(std::floor(boxY / fTile)));
		int bottomRow = (std::min)(kMapHeight - 1, static_cast<int>(std::floor((boxY + boxH - eps) / fTile)));

		for (int r = topRow; r <= bottomRow; ++r) {
			for (int c = leftCol; c <= rightCol; ++c) {
				if (map.IsSolid(c, r)) {
					float tileLeft = static_cast<float>(c) * fTile;
					float tileRight = static_cast<float>(c + 1) * fTile;
					float tileTop = static_cast<float>(r) * fTile;
					float tileBottom = static_cast<float>(r + 1) * fTile;

					float overlapLeft = (boxX + boxW) - tileLeft;
					float overlapRight = tileRight - boxX;
					float overlapTop = (boxY + boxH) - tileTop;
					float overlapBottom = tileBottom - boxY;

					if (overlapLeft <= 0.0f || overlapRight <= 0.0f || overlapTop <= 0.0f || overlapBottom <= 0.0f) {
						continue;
					}

					float minOverlap = overlapLeft;
					int dir = 0;

					if (overlapRight < minOverlap) {
						minOverlap = overlapRight;
						dir = 1;
					}
					if (overlapTop < minOverlap) {
						minOverlap = overlapTop;
						dir = 2;
					}
					if (overlapBottom < minOverlap) {
						minOverlap = overlapBottom;
						dir = 3;
					}

					if (dir == 0) boxX -= overlapLeft;
					else if (dir == 1) boxX += overlapRight;
					else if (dir == 2) boxY -= overlapTop;
					else if (dir == 3) boxY += overlapBottom;

					pushed = true;
				}
			}
		}

		boxX = (std::max)(minX_, (std::min)(boxX, maxX_ - boxW));
		boxY = (std::max)(100.0f, (std::min)(boxY, 900.0f - boxH));

		if (!pushed) {
			break;
		}
	}

	if (IsBoxCollidingWithMap(boxX, boxY, boxW, boxH, map)) {
		const float step = fTile * 0.5f;
		for (int radius = 1; radius <= 12; ++radius) {
			float d = static_cast<float>(radius) * step;
			const float candX[4] = { boxX, boxX, boxX - d, boxX + d };
			const float candY[4] = { boxY - d, boxY + d, boxY, boxY };

			for (int k = 0; k < 4; ++k) {
				float tx = (std::max)(minX_, (std::min)(candX[k], maxX_ - boxW));
				float ty = (std::max)(100.0f, (std::min)(candY[k], 900.0f - boxH));
				if (!IsBoxCollidingWithMap(tx, ty, boxW, boxH, map)) {
					boxX = tx;
					boxY = ty;
					return;
				}
			}
		}
	}
}

void Boss::Update(Player& player, Map& map) {
	UpdateHazardParticles();
	SanitizeState();
	UpdateBehaviorByHp(&map);

	const float beamRadius = 10.0f;

	CancelHomingBulletsByBeam(player, beamRadius);

	if (!isAlive_) {
		return;
	}

	// HPバーの更新
	hpBar_.Update(hp_, maxHp_);

	// ボスの脈動
	wobbleAngle_ += wobbleSpeed_;

	if (wobbleAngle_ >= kPi * 2.0f) {
		wobbleAngle_ -= kPi * 2.0f;
	}

	// 被弾シェイク
	if (hitEffectTimer_ > 0) {

		float t = static_cast<float>(hitEffectTimer_)
			/ hitEffectDuration_;

		// 徐々に揺れを弱くする
		float power = hitShakePower_ * t;

		hitShakeX_ = sinf(hitEffectTimer_ * 2.5f) * power;
		hitShakeY_ = cosf(hitEffectTimer_ * 3.0f) * power;

		hitEffectTimer_--;
	} else {
		hitShakeX_ = 0.0f;
		hitShakeY_ = 0.0f;
	}

	// バリアのフェードインと回転
	if (hasBarrier_) {

		barrierAlpha_ += barrierFadeSpeed_;

		if (barrierAlpha_ > 1.0f) {
			barrierAlpha_ = 1.0f;
		}

		// バリアをゆっくり回転
		barrierAngle_ += barrierRotateSpeed_;

		if (barrierAngle_ >= kPi * 2.0f) {
			barrierAngle_ -= kPi * 2.0f;
		}
	} else {
		barrierAlpha_ = 0.0f;
		barrierAngle_ = 0.0f;
	}

	// ボスのアニメーション更新
	animationTimer_++;

	if (animationTimer_ >= animationInterval_) {

		animationTimer_ = 0;

		animationFrame_++;

		if (animationFrame_ >= kBossAnimationFrames) {
			animationFrame_ = 0;
		}
	}

	const bool hasValidMap = IsValidMapConfig();

	// マップが切り替わったら棘・爆弾を消す（プレイヤーがワープするため）
	if (map.GetShiftCount() != lastShiftCount_) {
		lastShiftCount_ = map.GetShiftCount();
		ClearHazards();
	}

	if (state_ != State::Stun) {
		stateTimer_--;
	}

	switch (state_) {
	case State::Normal:
		// その場で静止して、時間が来たら攻撃する
		if (stateTimer_ <= 0) {
			BeginNextAttack(player);
		}
		break;

	case State::Charge:

		if (stateTimer_ <= 0) {

			state_ = State::Attack;
			stateTimer_ = attackDuration_;

			// ビーム発射時のシェイク
			ScreenShake::Start(15.0f, 30);
		}
		break;

	case State::Attack:
		switch (attackType_) {
		case AttackType::Bullets:
			UpdateBulletAttack(player);
			break;
		case AttackType::Beam:
			UpdateBeamAttack(player);
			break;
		case AttackType::Spikes:
			UpdateSpikeAttack(player, map);
			break;
		case AttackType::Bombs:
			stateTimer_ = 0;
			break;
		case AttackType::Strikes:
			UpdateStrikeAttack(player);
			break;
		}

		if (stateTimer_ <= 0) {

			// ビームの消滅開始時に煙を生成
			if (attackType_ == AttackType::Beam) {

				float startX = GetBeamStartX();
				float startY = y_ + height_ / 2.0f;

				float endX = startX - kBeamLength;
				float endY = startY;

				SmokeEffect::SpawnBeam(
					startX,
					startY,
					endX,
					endY,
					beamHeight_
				);
			}

			state_ = State::Cooldown;
			stateTimer_ = cooldownDuration_;
		}
		break;

	case State::Cooldown:

		if (stateTimer_ <= 0) {
			// 攻撃が終わるたびにワープする
			if (hasValidMap) {
				WarpToRandomPosition(player, map);
			}
			state_ = State::Normal;
			stateTimer_ = normalDuration_;
		}
		break;

	case State::Stun:
		if (stunTimer_ > 0) {
			stunTimer_--;
		}
		stateTimer_ = stunTimer_;

		if (stunTimer_ <= 0) {
			stunTimer_ = 0;
			state_ = State::Normal;
			stateTimer_ = normalDuration_;
			shootTimer_ = 0;
			repeatPending_ = 0;

			if (pendingMapChangeAfterStun_) {
				pendingMapChangeAfterStun_ = false;
				if (hasValidMap) {
					map.SetPhaseMap(hpPhase_);
					PlaceOnRightSafePosition(map);
				}
				mapChangeRequested_ = true;
			}
		}
		break;
	}

	if (hasValidMap) {
		ResolveOverlapWithMap(x_, y_, width_, height_, map);
	}

	// 2. 追尾弾の更新とプレイヤーとの当たり判定
	for (int i = 0; i < kMaxHomingBullets; i++) {
		HomingBullet& bullet = bullets_[i];
		if (!bullet.isActive) {
			continue;
		}

		float playerX = player.GetX() + player.GetWidth() / 2.0f;
		float playerY = player.GetY() + player.GetHeight() / 2.0f;

		float dx = playerX - bullet.x;
		float dy = playerY - bullet.y;
		float length = std::sqrt(dx * dx + dy * dy);
		if (length > 0.0f) {
			dx /= length;
			dy /= length;

			bullet.velocityX += dx * homingStrength_;
			bullet.velocityY += dy * homingStrength_;

			float speed = std::sqrt(
				bullet.velocityX * bullet.velocityX +
				bullet.velocityY * bullet.velocityY
			);
			if (speed > 0.0f) {
				bullet.velocityX = bullet.velocityX / speed * bulletSpeed_;
				bullet.velocityY = bullet.velocityY / speed * bulletSpeed_;
			}
		}

		bullet.x += bullet.velocityX;
		bullet.y += bullet.velocityY;

		if (--bullet.life <= 0) {
			bullet.isActive = false;
			continue;
		}

		if (bullet.x < -100.0f ||
			bullet.x > 2020.0f ||
			bullet.y < -100.0f ||
			bullet.y > 1180.0f) {
			bullet.isActive = false;
			continue;
		}

		float playerLeft = player.GetX();
		float playerRight = player.GetX() + player.GetWidth();
		float playerTop = player.GetY();
		float playerBottom = player.GetY() + player.GetHeight();

		if (bullet.x + bullet.radius > playerLeft &&
			bullet.x - bullet.radius < playerRight &&
			bullet.y + bullet.radius > playerTop &&
			bullet.y - bullet.radius < playerBottom) {
			player.OnHit();
			bullet.isActive = false;
		}
	}

	CancelHomingBulletsByBeam(player, beamRadius);

	// 2.5 棘・爆弾・爆発の更新
	UpdateSpikes(player);
	UpdateStrikes(player);
	UpdateBombs(player, map);
	UpdateExplosions(player);

	// 3. 各種タイマー減少
	if (damageTimer_ > 0) damageTimer_--;
	if (warpEffectTimer_ > 0) {

		warpEffectTimer_--;

		// アニメーションの中間地点で瞬間移動
		if (warpEffectTimer_ == kWarpEffectFrames / 2) {

			x_ = warpToX_;
			y_ = warpToY_;
		}
	}
	for (int i = 0; i < weakSpotCount_; i++) {
		if (weakSpots_[i].hitFlashTimer > 0) weakSpots_[i].hitFlashTimer--;
		if (weakSpots_[i].hitCooldown > 0) weakSpots_[i].hitCooldown--;
	}

	// HP 75% / 50% / 25% 以下で弱点フェーズを1回ずつ発動
	TryStartWeakPhase(player, map);

	if (hasBarrier_) {
		barrierTimer_++;
		if (hasValidMap) {
			SyncWeaknessesFromMap(map);
		}
	} else {
		barrierTimer_ = 0;
	}

	// 3.5 プレイヤーのビームで 弾・爆弾 を破壊
	DestroyProjectilesByPlayerBeam(player);

	// 4. プレイヤーのビームとの当たり判定
	for (int i = 0; i < Player::kMaxBullets; i++) {
		Bullet& bullet = player.bullets_[i];
		if (!bullet.isActive || !bullet.isNewShot) {
			continue;
		}

		int segCount = bullet.segmentCount;
		if (segCount <= 0) {
			continue;
		}

		int maxSegs = static_cast<int>(
			sizeof(bullet.segments) / sizeof(bullet.segments[0])
			);
		if (segCount > maxSegs) {
			segCount = maxSegs;
		}

		bool wasBodyHit = false;

		for (int j = 0; j < segCount; j++) {
			const BeamSegment& seg = bullet.segments[j];

			if (hasBarrier_) {
				bool hitAnySpot = false;
				for (int w = 0; w < weakSpotCount_; w++) {
					WeakSpot& spot = weakSpots_[w];
					if (!spot.isAlive || spot.hitCooldown > 0) {
						continue;
					}

					if (CheckSegmentToBox(seg.startX, seg.startY, seg.endX, seg.endY, beamRadius, spot.x, spot.y, spot.width, spot.height)) {
						// 弱点への命中エフェクト
						HitEffect::SpawnOnBox(
							seg.startX, seg.startY,
							seg.endX, seg.endY,
							spot.x, spot.y,
							spot.width, spot.height,
							beamRadius
						);
						int dmg = (j > 0) ? 2 : 1;
						spot.hp -= dmg;
						spot.hitFlashTimer = 4;
						spot.hitCooldown = 6;
						hitAnySpot = true;

						if (spot.hp <= 0) {
							spot.hp = 0;
							spot.isAlive = false;

							// 弱点の中心で爆発
							DeathEffect::Spawn(
								spot.x + spot.width / 2.0f,
								spot.y + spot.height / 2.0f
							);
							if (hasValidMap && spot.gridCol >= 0 && spot.gridRow >= 0) {
								map.ClearWeaknessTileAtWorldPos(
									static_cast<float>(spot.gridCol) * kMapChipSize + kMapChipSize * 0.5f,
									static_cast<float>(spot.gridRow) * kMapChipSize + kMapChipSize * 0.5f
								);
							}
						}

						if (GetRemainingWeakCount() <= 0) {
							hasBarrier_ = false;

							// バリア破壊時のシェイク
							ScreenShake::Start(25.0f, 36);

							barrierPhase_ = 0;
							clearedBarrierCount_++;
							if (hasValidMap) {
								map.ClearWeaknessTiles();
							}
							state_ = State::Stun;
							stunTimer_ = kStunDurationFrames;
							stateTimer_ = stunTimer_;
							pendingMapChangeAfterStun_ = true;
							mapChangeRequested_ = false;
							repeatPending_ = 0;
							shootTimer_ = 0;
						}
						break;
					}
				}
				if (hitAnySpot) {
					j = segCount;
					break;
				}
			} else {
				// ボス本体との当たり判定
				bool isHit = CheckSegmentToBox(
					seg.startX,
					seg.startY,
					seg.endX,
					seg.endY,
					beamRadius,
					x_,
					y_,
					width_,
					height_
				);

				if (isHit && !wasBodyHit) {
					// ボスへの命中エフェクト
					HitEffect::SpawnOnBox(
						seg.startX, seg.startY,
						seg.endX, seg.endY,
						x_, y_,
						width_, height_,
						beamRadius
					);
					float multiplier = (stunTimer_ > 0 || state_ == State::Stun) ? kStunDamageMultiplier : 1.0f;
					int finalDamage = static_cast<int>(std::round(static_cast<float>(player.beamDamage_) * multiplier));
					if (player.beamDamage_ > 0 && finalDamage < 1) {
						finalDamage = 1;
					}

					hp_ -= finalDamage;
					damageTimer_ = 2;

					// 被弾演出を開始
					hitEffectTimer_ = hitEffectDuration_;

					UpdateBehaviorByHp(&map);

					if (hp_ <= 0) {
						hp_ = 0;
						isAlive_ = false;
						break;
					}

					// スタン中は弱点フェーズに入らず、スタン終了後にマップ切り替え＆弱点チェックへ進む
					if (TryStartWeakPhase(player, map)) {
						break;
					}
				}

				wasBodyHit = isHit;
			}
		}

		if (!isAlive_) {
			break;
		}
	}

	SanitizeState();
}

void Boss::Draw() {
	SanitizeState();

	// 撃破演出中か
	bool isDying = !isAlive_ &&
		ClearEffect::isActive &&
		!ClearEffect::isExploded;

	// 爆散後は描画しない
	if (!isAlive_ && !isDying) {
		return;
	}

	DrawSpikes();
	DrawStrikes();
	DrawBeamEffects();

	if (!isDying) {

		for (int i = 0; i < kMaxHomingBullets; i++) {
			const HomingBullet& bullet = bullets_[i];
			if (!bullet.isActive) {
				continue;
			}

			ScreenShake::DrawQuad(
				static_cast<int>(bullet.x - bullet.radius),
				static_cast<int>(bullet.y - bullet.radius),

				static_cast<int>(bullet.x + bullet.radius),
				static_cast<int>(bullet.y - bullet.radius),

				static_cast<int>(bullet.x - bullet.radius),
				static_cast<int>(bullet.y + bullet.radius),

				static_cast<int>(bullet.x + bullet.radius),
				static_cast<int>(bullet.y + bullet.radius),

				0, 0,
				40, 40,

				bossBulletTexture_,
				WHITE
			);
		}

		DrawBombs();
		DrawExplosions();
		DrawHazardParticles();

	}

	// ==========================================
	// ボス本体のアニメーション描画
	// ==========================================

// 通常時の画像設定
	int texture = bossTexture_;
	int spriteWidth = kBossSpriteSize;
	int spriteHeight = kBossSpriteSize;
	int srcX = animationFrame_ * kBossSpriteSize;

	// ダウン中
	if (stunTimer_ > 0 || state_ == State::Stun) {

		int elapsed = kStunDurationFrames - stunTimer_;

		const int startDuration =
			kDownStartFrames * kDownStartInterval;

		// ダウン開始アニメーション
		if (elapsed < startDuration) {

			texture = downStartTexture_;

			spriteWidth = kDownStartSpriteSize;
			spriteHeight = kDownStartSpriteSize;

			int frame = elapsed / kDownStartInterval;

			srcX = frame * spriteWidth;
		}

		// ダウン中のループアニメーション
		else {

			texture = downLoopTexture_;

			spriteWidth = kDownLoopSpriteSize;
			spriteHeight = kDownLoopSpriteSize;

			int loopElapsed = elapsed - startDuration;

			int frame =
				(loopElapsed / kDownLoopInterval)
				% kDownLoopFrames;

			srcX = frame * spriteWidth;
		}
	}

	// 横方向と縦方向を交互に伸縮
	float wobble = sinf(wobbleAngle_) * wobbleAmount_;

	float drawWidth = bossDrawSize_ * (1.0f + wobble);
	float drawHeight = bossDrawSize_ * (1.0f - wobble);

	// ワープ時の伸縮と発光
	float warpFlash = 0.0f;

	if (warpEffectTimer_ > 0) {

		// アニメーションの進行度
		float t = 1.0f -
			static_cast<float>(warpEffectTimer_) /
			static_cast<float>(kWarpEffectFrames);

		// 0 → 1 → 0
		float power = 1.0f - std::abs(1.0f - t * 2.0f);

		// 横方向に勢いよくつぶす
		float scaleX = 1.0f - std::pow(power, 2.0f);

		// 縦方向に大きく伸ばす
		float scaleY = 1.0f + power * 0.8f;

		// 消える直前と出現直後の弾力
		float bounce = std::sin(power * 6.283185f) * 0.2f;

		scaleX += bounce;
		scaleY -= bounce;

		// 横幅が負にならないようにする
		scaleX = (std::max)(0.0f, scaleX);

		drawWidth *= scaleX;
		drawHeight *= scaleY;

		// ワープ開始直後から急速に発光
		warpFlash = (std::min)(1.0f, power * 3.0f);
	}

	// シェイクを描画座標に反映
	float drawCenterX =
		x_ + width_ / 2.0f + hitShakeX_;

	float drawCenterY =
		y_ + height_ / 2.0f + hitShakeY_;

	// 撃破演出専用のシェイク
	if (isDying) {

		drawCenterX += ClearEffect::bossShakeX;
		drawCenterY += ClearEffect::bossShakeY;
	}

	// 描画座標
	int left = static_cast<int>(drawCenterX - drawWidth / 2.0f);
	int right = static_cast<int>(drawCenterX + drawWidth / 2.0f);
	int top = static_cast<int>(drawCenterY - drawHeight / 2.0f);
	int bottom = static_cast<int>(drawCenterY + drawHeight / 2.0f);

	// 基本色
	unsigned int color = WHITE;

	// ボスの画像描画
	ScreenShake::DrawQuad(
		left, top,
		right, top,
		left, bottom,
		right, bottom,

		srcX, 0,
		spriteWidth, spriteHeight,

		texture,
		color
	);

	// ==========================================
	// 撃破時の白い発光
	// ==========================================
	if (isDying) {

		// 現在のアニメーションに対応する白色画像
		int whiteTexture = bossWhiteTexture_;

		if (texture == downStartTexture_) {

			whiteTexture = downStartWhiteTexture_;
		}
		else if (texture == downLoopTexture_) {

			whiteTexture = downLoopWhiteTexture_;
		}

		// 白化の進行度を透明度に変換
		unsigned int alpha =
			static_cast<unsigned int>(
				ClearEffect::bossWhite * 255.0f
				);

		unsigned int flashColor =
			0xFFFFFF00u | alpha;

		// 通常合成で白色画像を重ねる
		Novice::SetBlendMode(kBlendModeNormal);

		ScreenShake::DrawQuad(
			left, top,
			right, top,
			left, bottom,
			right, bottom,

			srcX, 0,
			spriteWidth, spriteHeight,

			whiteTexture,
			flashColor
		);

		return;
	}

	// ワープ時の白い発光
	if (warpFlash > 0.0f) {

		unsigned int alpha =
			static_cast<unsigned int>(
				std::sqrt(warpFlash) * 255.0f
				);

		unsigned int flashColor =
			0xFFFFFF00u | alpha;

		Novice::SetBlendMode(kBlendModeAdd);

		// 重ねて描画することで発光を強める
		for (int i = 0; i < 8; i++) {

			ScreenShake::DrawQuad(
				left, top,
				right, top,
				left, bottom,
				right, bottom,

				srcX, 0,
				spriteWidth, spriteHeight,

				texture,
				flashColor
			);
		}

		Novice::SetBlendMode(kBlendModeNormal);
	}

	// 被弾時の発光点滅
	if (hitEffectTimer_ > 0 &&
		(hitEffectTimer_ / 2) % 2 == 0) {

		Novice::SetBlendMode(kBlendModeAdd);

		ScreenShake::DrawQuad(
			left, top,
			right, top,
			left, bottom,
			right, bottom,

			srcX, 0,
			spriteWidth, spriteHeight,

			texture,
			0xFFFFFFFF
		);

		Novice::SetBlendMode(kBlendModeNormal);
	}

	// ワープ演出：移動元では輪が縮み、移動先では輪が広がる
	if (warpEffectTimer_ > 0) {
		float rate = static_cast<float>(warpEffectTimer_) / static_cast<float>(kWarpEffectFrames);
		int fromR = static_cast<int>(width_ * 0.7f * rate);
		int toR = static_cast<int>(width_ * (0.5f + 0.6f * (1.0f - rate)));
		unsigned int ringColor = 0xCC66FF00u | static_cast<unsigned int>(255.0f * rate);

		ScreenShake::DrawEllipse(static_cast<int>(warpFromX_), static_cast<int>(warpFromY_),
			fromR, fromR, 0.0f, ringColor, kFillModeSolid);
		ScreenShake::DrawEllipse(static_cast<int>(x_ + width_ / 2.0f), static_cast<int>(y_ + height_ / 2.0f),
			toR, toR, 0.0f, ringColor, kFillModeWireFrame);
	}

	if (hasBarrier_) {

		// バリアの大きさ
		const float pad = barrierPadding_ +
			static_cast<float>(barrierPhase_ - 1) * 6.0f;

    // 最大透明度を反映
	unsigned int alpha =
		static_cast<unsigned int>(
			barrierAlpha_ * 255.0f
			);

		unsigned int barrierColor = 0xFFFFFF00u | alpha;

		// バリアの中心座標
		float centerX = x_ + width_ / 2.0f;
		float centerY = y_ + height_ / 2.0f;

		// バリアの半分の大きさ
		float halfW = bossDrawSize_ / 2.0f + pad;
		float halfH = bossDrawSize_ / 2.0f + pad;

		// 回転計算
		float c = cosf(barrierAngle_);
		float s = sinf(barrierAngle_);

		// 左上
		float ltX = centerX - halfW * c + halfH * s;
		float ltY = centerY - halfW * s - halfH * c;

		// 右上
		float rtX = centerX + halfW * c + halfH * s;
		float rtY = centerY + halfW * s - halfH * c;

		// 左下
		float lbX = centerX - halfW * c - halfH * s;
		float lbY = centerY - halfW * s + halfH * c;

		// 右下
		float rbX = centerX + halfW * c - halfH * s;
		float rbY = centerY + halfW * s + halfH * c;

		// 回転したバリア画像
		ScreenShake::DrawQuad(
			static_cast<int>(ltX), static_cast<int>(ltY),
			static_cast<int>(rtX), static_cast<int>(rtY),
			static_cast<int>(lbX), static_cast<int>(lbY),
			static_cast<int>(rbX), static_cast<int>(rbY),

			0, 0,
			528, 528,

			barrierTexture_,
			barrierColor
		);

		for (int i = 0; i < weakSpotCount_; i++) {
			const WeakSpot& spot = weakSpots_[i];
			if (!spot.isAlive) {
				continue;
			}

			ScreenShake::DrawQuad(
				static_cast<int>(spot.x),
				static_cast<int>(spot.y),

				static_cast<int>(spot.x + spot.width),
				static_cast<int>(spot.y),

				static_cast<int>(spot.x),
				static_cast<int>(spot.y + spot.height),

				static_cast<int>(spot.x + spot.width),
				static_cast<int>(spot.y + spot.height),

				0, 0,
				64, 64,

				weakPointTexture_,
				WHITE
			);

			int weakBarW = static_cast<int>(spot.width);
			int weakBarH = 8;
			int weakBarX = static_cast<int>(spot.x);
			int weakBarY = static_cast<int>(spot.y) - 16;
			float weakRatio = (spot.maxHp > 0)
				? (static_cast<float>(spot.hp) / static_cast<float>(spot.maxHp))
				: 0.0f;
			weakRatio = (std::max)(0.0f, (std::min)(1.0f, weakRatio));
			int curWeakW = static_cast<int>(static_cast<float>(weakBarW) * weakRatio);

			ScreenShake::DrawBox(weakBarX - 2, weakBarY - 2, weakBarW + 4, weakBarH + 4, 0.0f, BLACK, kFillModeSolid);
			ScreenShake::DrawBox(weakBarX, weakBarY, curWeakW, weakBarH, 0.0f, 0xFFAA00FF, kFillModeSolid);
		}

		Novice::ScreenPrintf(
			680,
			74,
			"WEAKNESSES REMAINING: %d / %d (HP %d%% STAGE)",
			GetRemainingWeakCount(),
			weakSpotCount_,
			(barrierPhase_ == 1) ? 75 : (barrierPhase_ == 2) ? 50 : 25
		);
	}

	// ボスHPバー
	int barX = 560;
	int barY = 40;
	int barHeight = 28;

	hpBar_.Draw(
		barX,
		barY,
		hasBarrier_
	);

	Novice::ScreenPrintf(barX, barY + barHeight + 8, "BOSS PHASE: %d (HP %d / %d)", hpPhase_ + 1, hp_, maxHp_);

	if (stunTimer_ > 0 || state_ == State::Stun) {
		float remainSec = static_cast<float>(stunTimer_) / 60.0f;
		Novice::ScreenPrintf(barX, barY + barHeight + 28, "STUNNED! DMG x1.3 (%.1fs)", remainSec);
	}
}
// ============================================================
// ここから攻撃パターン
// ============================================================

// 棘・爆弾・爆発をすべて消す
void Boss::ClearHazards() {
	for (auto& p : hazardParticles_) p.life = 0;
	for (int i = 0; i < kMaxSpikes; i++) {
		spikes_[i].isActive = false;
	}
	for (int i = 0; i < kMaxBombs; i++) {
		bombs_[i].isActive = false;
	}
	for (int i = 0; i < kMaxExplosions; i++) {
		explosions_[i].isActive = false;
	}
	for (int i = 0; i < kMaxStrikes; i++) {
		strikes_[i].isActive = false;
	}
	spikeRemaining_ = 0;
	spikeSpawnTimer_ = 0;
	strikeRemaining_ = 0;
	strikeSpawnTimer_ = 0;
	repeatPending_ = 0;
}

// 次の攻撃を選んで開始する
void Boss::BeginNextAttack(Player& player) {
	AttackType candidates[5];
	int n = 0;
	candidates[n++] = AttackType::Bullets;
	candidates[n++] = AttackType::Beam;
	candidates[n++] = AttackType::Spikes;
	if (hpPhase_ >= 1) {
		candidates[n++] = AttackType::Strikes; // HP75%以降
	}
	if (hpPhase_ >= 2) {
		candidates[n++] = AttackType::Bombs; // HP50%以降
	}

	// 同じ攻撃が連続しないようにする
	int index = std::rand() % n;
	if (n > 1 && candidates[index] == lastAttackType_) {
		index = (index + 1) % n;
	}
	attackType_ = candidates[index];
	lastAttackType_ = attackType_;

	switch (attackType_) {
	case AttackType::Bullets:
		state_ = State::Attack;
		stateTimer_ = attackDuration_;
		shootTimer_ = 0;
		repeatPending_ = 0;
		break;

	case AttackType::Beam:
		state_ = State::Charge; // 予兆 → Attack でビーム発射
		stateTimer_ = chargeDuration_;
		targetX_ = player.GetX() + player.GetWidth() / 2.0f;
		targetY_ = player.GetY() + player.GetHeight() / 2.0f;
		beamIsSweep_ = (hpPhase_ >= 3);          // HP25%以下は斜めから掃射
		sweepFromAbove_ = (std::rand() % 2) == 0; // 斜め上から or 斜め下から
		break;

	case AttackType::Spikes:
		state_ = State::Attack;
		stateTimer_ = 1000000; // 生やし終わるまで UpdateSpikeAttack が管理する
		spikeRemaining_ = kSpikeWaveCount[hpPhase_];
		spikeSpawnTimer_ = 0;
		break;

	case AttackType::Strikes:
		state_ = State::Attack;
		stateTimer_ = 1000000; // 落とし終わるまで UpdateStrikeAttack が管理する
		strikeRemaining_ = kStrikeCount[hpPhase_];
		strikeSpawnTimer_ = 0;
		break;

	case AttackType::Bombs:
		LaunchBombs(player);
		state_ = State::Cooldown;
		stateTimer_ = cooldownDuration_ + 60;
		break;
	}
}

// ---------------- 弾の連射 ----------------

// 弾を1回分（burstCountPerShot_ 方向）発射する
void Boss::FireBulletVolley(const Player& player) {
	float startX = x_;
	float startY = y_ + height_ / 2.0f;

	float playerX = player.GetX() + player.GetWidth() / 2.0f;
	float playerY = player.GetY() + player.GetHeight() / 2.0f;

	float baseAngle = std::atan2(playerY - startY, playerX - startX);
	int count = (std::max)(1, (std::min)(burstCountPerShot_, 3));

	for (int k = 0; k < count; k++) {
		float offset = (static_cast<float>(k) - static_cast<float>(count - 1) * 0.5f) * kBulletSpread;
		float angle = baseAngle + offset;

		for (int i = 0; i < kMaxHomingBullets; i++) {
			if (!bullets_[i].isActive) {
				bullets_[i].x = startX;
				bullets_[i].y = startY;
				bullets_[i].velocityX = std::cos(angle) * bulletSpeed_;
				bullets_[i].velocityY = std::sin(angle) * bulletSpeed_;
				bullets_[i].radius = bulletRadius_;
				bullets_[i].life = kBulletLifeFrames;
				bullets_[i].isActive = true;
				break;
			}
		}
	}
}

void Boss::UpdateBulletAttack(Player& player) {
	shootTimer_--;
	if (shootTimer_ <= 0) {
		FireBulletVolley(player);
		shootTimer_ = shootInterval_;

		// HP50%以降は同じ弾幕をもう1回すぐ撃つ（2連射）
		repeatPending_ = (hpPhase_ >= 2) ? 1 : 0;
		repeatTimer_ = kBulletRepeatGap;
	} else if (repeatPending_ > 0) {
		repeatTimer_--;
		if (repeatTimer_ <= 0) {
			FireBulletVolley(player);
			repeatPending_--;
		}
	}
}

// ---------------- チャージビーム ----------------

// ビームの現在の角度（π = 真左）
float Boss::GetBeamAngle() const {
	if (!beamIsSweep_ || state_ != State::Attack) {
		return kPi;
	}

	// 斜めから真正面へ向かって掃射する
	float total = static_cast<float>((std::max)(1, attackDuration_));
	float progress = 1.0f - static_cast<float>(stateTimer_) / total;
	progress = (std::max)(0.0f, (std::min)(1.0f, progress));

	float startOffset = sweepFromAbove_ ? kBeamSweepOffset : -kBeamSweepOffset;
	return kPi + startOffset * (1.0f - progress);
}

// ビームの発射位置を取得
float Boss::GetBeamStartX() const {

	return x_ + width_ / 2.0f
		- bossDrawSize_ / 2.0f
		- beamOffsetX_;
}

void Boss::UpdateBeamAttack(Player& player) {
	float startX = GetBeamStartX();
	float startY = y_ + height_ / 2.0f;
	float angle = GetBeamAngle();
	float endX = startX + std::cos(angle) * kBeamLength;
	float endY = startY + std::sin(angle) * kBeamLength;

	float playerX = player.GetX() + player.GetWidth() / 2.0f;
	float playerY = player.GetY() + player.GetHeight() / 2.0f;

	float dist = DistancePointToSegment(playerX, playerY, startX, startY, endX, endY);
	if (dist <= beamHeight_ * 0.5f + kBeamPlayerRadius) {
		player.OnHit();
	}
}

// ---------------- 地面から棘 ----------------

// プレイヤーの足元（の真下の床）に予兆つきの棘を1本出す
void Boss::SpawnSpike(const Player& player, const Map& map) {
	const float chip = static_cast<float>(kMapChipSize);

	float cx = player.GetX() + player.GetWidth() / 2.0f;
	cx = (std::max)(chip + kSpikeWidth * 0.5f, (std::min)(1920.0f - chip - kSpikeWidth * 0.5f, cx));

	// 足元から下へ向かって最初の壁（床）を探す
	float footY = player.GetY() + player.GetHeight();
	float groundY = 0.0f;
	bool found = false;
	for (float yy = footY; yy < 1080.0f; yy += 4.0f) {
		if (map.IsSolidWorld(cx, yy)) {
			groundY = std::floor(yy / chip) * chip;
			found = true;
			break;
		}
	}
	if (!found) {
		return;
	}

	for (int i = 0; i < kMaxSpikes; i++) {
		if (!spikes_[i].isActive) {
			spikes_[i].x = cx;
			spikes_[i].groundY = groundY;
			spikes_[i].timer = 0;
			spikes_[i].warnFrames = kSpikeWarnFrames[hpPhase_];
			spikes_[i].isActive = true;
			return;
		}
	}
}

// 棘攻撃の本体：指定回数、間隔をあけて棘を生やす
void Boss::UpdateSpikeAttack(Player& player, const Map& map) {
	if (spikeRemaining_ <= 0) {
		stateTimer_ = 0; // 生やし終わったら硬直へ
		return;
	}

	spikeSpawnTimer_--;
	if (spikeSpawnTimer_ <= 0) {
		SpawnSpike(player, map); // 毎回その時のプレイヤー位置を狙う
		spikeRemaining_--;
		spikeSpawnTimer_ = kSpikeWaveGap[hpPhase_];
	}
}

// 棘の現在の高さ（予兆中は0）
float Boss::GetSpikeHeight(const Spike& spike) const {
	int t = spike.timer - spike.warnFrames;
	if (t < 0) {
		return 0.0f;
	}
	if (t < kSpikeRiseFrames) {
		return kSpikeHeight * static_cast<float>(t + 1) / static_cast<float>(kSpikeRiseFrames);
	}
	t -= kSpikeRiseFrames;
	if (t < kSpikeHoldFrames) {
		return kSpikeHeight;
	}
	t -= kSpikeHoldFrames;
	if (t < kSpikeRetractFrames) {
		return kSpikeHeight * (1.0f - static_cast<float>(t) / static_cast<float>(kSpikeRetractFrames));
	}
	return 0.0f;
}

void Boss::UpdateSpikes(Player& player) {
	const int totalFrames = kSpikeRiseFrames + kSpikeHoldFrames + kSpikeRetractFrames;

	for (int i = 0; i < kMaxSpikes; i++) {
		Spike& spike = spikes_[i];
		if (!spike.isActive) {
			continue;
		}

		spike.timer++;

		// 棘の出現時間が終了したら無効化
		if (spike.timer >= spike.warnFrames + totalFrames) {
			spike.isActive = false;
			continue;
		}

		if (spike.timer == spike.warnFrames) {

			SpawnHazardParticles(
				spike.x,
				spike.groundY,
				false
			);

			// 棘の出現時のシェイク
			ScreenShake::Start(8.0f, 12);
		}

		float h = GetSpikeHeight(spike);
		if (h <= 0.0f) {
			continue;
		}

		// 見た目より少し狭めの当たり判定
		float hitW = kSpikeWidth * 0.8f;
		if (CheckBoxToBox(
			spike.x - hitW * 0.5f, spike.groundY - h, hitW, h,
			player.GetX(), player.GetY(), player.GetWidth(), player.GetHeight())) {
			player.OnHit();
		}
	}
}

// ---------------- 円形爆撃 ----------------

// プレイヤーの現在位置に予測円を1つ出す
void Boss::SpawnStrike(const Player& player) {
	float cx = player.GetX() + player.GetWidth() / 2.0f;
	float cy = player.GetY() + player.GetHeight() / 2.0f;

	for (int i = 0; i < kMaxStrikes; i++) {
		if (!strikes_[i].isActive) {
			strikes_[i].x = cx;
			strikes_[i].y = cy;
			strikes_[i].timer = 0;
			strikes_[i].warnFrames = kStrikeWarnFrames[hpPhase_];
			strikes_[i].isActive = true;
			return;
		}
	}
}

// 爆撃攻撃の本体：指定回数、間隔をあけて予測円を出す（毎回その時のプレイヤー位置を狙う）
void Boss::UpdateStrikeAttack(Player& player) {
	if (strikeRemaining_ <= 0) {
		stateTimer_ = 0; // 出し終わったら硬直へ
		return;
	}

	strikeSpawnTimer_--;
	if (strikeSpawnTimer_ <= 0) {
		SpawnStrike(player);
		strikeRemaining_--;
		strikeSpawnTimer_ = kStrikeGap[hpPhase_];
	}
}

void Boss::UpdateStrikes(Player& player) {
	for (int i = 0; i < kMaxStrikes; i++) {
		Strike& st = strikes_[i];
		if (!st.isActive) {
			continue;
		}

		st.timer++;

		// 予測円が満ちた瞬間だけダメージ判定
		if (st.timer == st.warnFrames) {
			float closestX = (std::max)(player.GetX(), (std::min)(st.x, player.GetX() + player.GetWidth()));
			float closestY = (std::max)(player.GetY(), (std::min)(st.y, player.GetY() + player.GetHeight()));
			float dx = st.x - closestX;
			float dy = st.y - closestY;
			if (dx * dx + dy * dy < kStrikeRadius * kStrikeRadius) {
				player.OnHit();
			}
		}

		if (st.timer >= st.warnFrames + kStrikeBlastFrames) {
			st.isActive = false;
		}
	}
}

// ---------------- 時限爆弾 ----------------

void Boss::LaunchBombs(const Player& player) {
	int n = (std::min)(kBombCount[hpPhase_], kMaxBombs);
	if (n <= 0) {
		return;
	}

	float startX = x_;
	float startY = y_ + height_ / 2.0f;
	float playerX = player.GetX() + player.GetWidth() / 2.0f;
	float playerY = player.GetY() + player.GetHeight() / 2.0f;
	float baseAngle = std::atan2(playerY - startY, playerX - startX);

	for (int k = 0; k < n; k++) {
		float angle = baseAngle + (static_cast<float>(k) - static_cast<float>(n - 1) * 0.5f) * kBombSpread;

		for (int i = 0; i < kMaxBombs; i++) {
			if (!bombs_[i].isActive) {
				bombs_[i].x = startX;
				bombs_[i].y = startY;
				bombs_[i].velocityX = std::cos(angle) * kBombSpeed;
				bombs_[i].velocityY = std::sin(angle) * kBombSpeed;
				bombs_[i].radius = kBombRadius;
				bombs_[i].timer = kBombFuseFrames;
				bombs_[i].hp = kBombHp;
				bombs_[i].isActive = true;
				break;
			}
		}
	}
}

void Boss::DetonateBomb(int index) {
	Bomb& bomb = bombs_[index];
	bomb.isActive = false;
	SpawnHazardParticles(bomb.x, bomb.y, true);

	// 爆発時のシェイク
	ScreenShake::Start(18.0f, 24);

	for (int i = 0; i < kMaxExplosions; i++) {
		if (!explosions_[i].isActive) {
			explosions_[i].x = bomb.x;
			explosions_[i].y = bomb.y;
			explosions_[i].timer = 0;
			explosions_[i].hasHit = false;
			explosions_[i].isActive = true;
			return;
		}
	}
}

void Boss::UpdateBombs(Player& player, const Map& map) {
	float playerX = player.GetX() + player.GetWidth() / 2.0f;
	float playerY = player.GetY() + player.GetHeight() / 2.0f;

	for (int i = 0; i < kMaxBombs; i++) {
		Bomb& bomb = bombs_[i];
		if (!bomb.isActive) {
			continue;
		}

		bomb.timer--;

		// ゆるくプレイヤーへ寄っていく
		float dx = playerX - bomb.x;
		float dy = playerY - bomb.y;
		float len = std::sqrt(dx * dx + dy * dy);
		if (len > 0.0f) {
			bomb.velocityX += dx / len * kBombHoming;
			bomb.velocityY += dy / len * kBombHoming;
			float speed = std::sqrt(bomb.velocityX * bomb.velocityX + bomb.velocityY * bomb.velocityY);
			if (speed > 0.0f) {
				bomb.velocityX = bomb.velocityX / speed * kBombSpeed;
				bomb.velocityY = bomb.velocityY / speed * kBombSpeed;
			}
		}

		// 壁で跳ね返る（壁の中にいるときは判定しない）
		bool inWall = map.IsSolidWorld(bomb.x, bomb.y);

		float nextX = bomb.x + bomb.velocityX;
		float edgeX = nextX + ((bomb.velocityX > 0.0f) ? bomb.radius : -bomb.radius);
		if (!inWall && map.IsSolidWorld(edgeX, bomb.y)) {
			bomb.velocityX = -bomb.velocityX;
		} else {
			bomb.x = nextX;
		}

		float nextY = bomb.y + bomb.velocityY;
		float edgeY = nextY + ((bomb.velocityY > 0.0f) ? bomb.radius : -bomb.radius);
		if (!inWall && map.IsSolidWorld(bomb.x, edgeY)) {
			bomb.velocityY = -bomb.velocityY;
		} else {
			bomb.y = nextY;
		}

		// プレイヤーに触れたらその場で爆発
		float closestX = (std::max)(player.GetX(), (std::min)(bomb.x, player.GetX() + player.GetWidth()));
		float closestY = (std::max)(player.GetY(), (std::min)(bomb.y, player.GetY() + player.GetHeight()));
		float cdx = bomb.x - closestX;
		float cdy = bomb.y - closestY;
		if (cdx * cdx + cdy * cdy < bomb.radius * bomb.radius) {
			DetonateBomb(i);
			continue;
		}

		// 時間切れで爆発
		if (bomb.timer <= 0) {
			DetonateBomb(i);
		}
	}
}

void Boss::UpdateExplosions(Player& player) {
	for (int i = 0; i < kMaxExplosions; i++) {
		Explosion& ex = explosions_[i];
		if (!ex.isActive) {
			continue;
		}

		// 爆発した最初のフレームだけダメージ判定
		if (!ex.hasHit) {
			ex.hasHit = true;

			float closestX = (std::max)(player.GetX(), (std::min)(ex.x, player.GetX() + player.GetWidth()));
			float closestY = (std::max)(player.GetY(), (std::min)(ex.y, player.GetY() + player.GetHeight()));
			float dx = ex.x - closestX;
			float dy = ex.y - closestY;
			if (dx * dx + dy * dy < kExplosionRadius * kExplosionRadius) {
				player.OnHit();
			}
		}

		ex.timer++;
		if (ex.timer >= kExplosionFrames) {
			ex.isActive = false;
		}
	}
}

// ---------------- プレイヤーのビームで 弾・爆弾 を壊す ----------------

void Boss::DestroyProjectilesByPlayerBeam(Player& player) {
	const float beamRadius = 10.0f;
	const int maxSegs = static_cast<int>(sizeof(player.bullets_[0].segments) / sizeof(player.bullets_[0].segments[0]));

	for (int i = 0; i < Player::kMaxBullets; i++) {
		const Bullet& shot = player.bullets_[i];
		if (!shot.isActive || !shot.isNewShot) {
			continue;
		}

		int segCount = (std::max)(0, (std::min)(shot.segmentCount, maxSegs));

		// 追尾弾：当たったら即破壊
		for (int b = 0; b < kMaxHomingBullets; b++) {
			HomingBullet& bullet = bullets_[b];
			if (!bullet.isActive) {
				continue;
			}
			for (int j = 0; j < segCount; j++) {
				const BeamSegment& seg = shot.segments[j];
				if (CheckSegmentToBox(seg.startX, seg.startY, seg.endX, seg.endY, beamRadius,
					bullet.x - bullet.radius, bullet.y - bullet.radius, bullet.radius * 2.0f, bullet.radius * 2.0f)) {
					bullet.isActive = false;
					break;
				}
			}
		}

		// 爆弾：1回のビームにつき1ダメージ。HPが0になったら壊れるが、その場で爆発する
		for (int b = 0; b < kMaxBombs; b++) {
			Bomb& bomb = bombs_[b];
			if (!bomb.isActive) {
				continue;
			}
			for (int j = 0; j < segCount; j++) {
				const BeamSegment& seg = shot.segments[j];
				if (CheckSegmentToBox(seg.startX, seg.startY, seg.endX, seg.endY, beamRadius,
					bomb.x - bomb.radius, bomb.y - bomb.radius, bomb.radius * 2.0f, bomb.radius * 2.0f)) {
					bomb.hp--;
					if (bomb.hp <= 0) {
						DetonateBomb(b);
					}
					break;
				}
			}
		}
	}
}

// ---------------- 描画 ----------------

void Boss::DrawBeamEffects() const {
	float centerY = y_ + height_ / 2.0f;
	float startX = GetBeamStartX();

	// ビームの発射予告
	if (state_ == State::Charge && attackType_ == AttackType::Beam) {

		// 通常ビームは真左
		float angle = kPi;

		// 掃射ビームの場合は開始角度に合わせる
		if (beamIsSweep_) {
			float startOffset =
				sweepFromAbove_ ? kBeamSweepOffset : -kBeamSweepOffset;

			angle += startOffset;
		}

		// 予告線の終点
		float endX = startX + cosf(angle) * kBeamLength;
		float endY = centerY + sinf(angle) * kBeamLength;

		// ビームの太さ
		float nx = -sinf(angle) * beamHeight_ / 2.0f;
		float ny = cosf(angle) * beamHeight_ / 2.0f;

		// 予告画像の描画
		ScreenShake::DrawQuad(
			static_cast<int>(startX + nx),
			static_cast<int>(centerY + ny),

			static_cast<int>(endX + nx),
			static_cast<int>(endY + ny),

			static_cast<int>(startX - nx),
			static_cast<int>(centerY - ny),

			static_cast<int>(endX - nx),
			static_cast<int>(endY - ny),

			0, 0,
			1920, 128,

			beamWarningTexture_,
			0xFFFFFF66
		);
	}

	// ビーム発射中か
	bool isBeamAttacking =
		state_ == State::Attack &&
		attackType_ == AttackType::Beam;

	// ビーム発射終了後の経過時間
	int endElapsed = cooldownDuration_ - stateTimer_;

	// 消滅アニメーションの再生時間
	const int endDuration =
		kBeamStartFrames * kBeamStartInterval;

	// ビーム消滅中か
	bool isBeamEnding =
		state_ == State::Cooldown &&
		attackType_ == AttackType::Beam &&
		endElapsed >= 0 &&
		endElapsed < endDuration;

	// ビーム発射中、または消滅中
	if (isBeamAttacking || isBeamEnding) {

		// 消滅中は真左に固定
		float angle = isBeamAttacking ?
			GetBeamAngle() : kPi;

		float endX = startX + cosf(angle) * kBeamLength;
		float endY = centerY + sinf(angle) * kBeamLength;

		int texture;
		int srcX;
		int srcWidth;
		int srcHeight;

		// 発射中
		if (isBeamAttacking) {

			int elapsed = attackDuration_ - stateTimer_;

			int frame =
				(elapsed / kBeamLoopInterval)
				% kBeamLoopFrames;

			texture = beamLoopTexture_;

			srcWidth = kBeamLoopWidth;
			srcHeight = kBeamLoopHeight;
			srcX = frame * srcWidth;
		}

		// 発射終了後
		else {

			int frame = endElapsed / kBeamStartInterval;

			texture = beamStartTexture_;

			srcWidth = kBeamStartWidth;
			srcHeight = kBeamStartHeight;
			srcX = frame * srcWidth;
		}

		// ビームの太さ
		float halfWidth = beamHeight_ * 0.5f;

		// ビームに対して垂直なベクトル
		float nx = -sinf(angle) * halfWidth;
		float ny = cosf(angle) * halfWidth;

		// 右から左向きの画像として描画
		ScreenShake::DrawQuad(
			static_cast<int>(endX + nx),
			static_cast<int>(endY + ny),

			static_cast<int>(startX + nx),
			static_cast<int>(centerY + ny),

			static_cast<int>(endX - nx),
			static_cast<int>(endY - ny),

			static_cast<int>(startX - nx),
			static_cast<int>(centerY - ny),

			srcX, 0,
			srcWidth, srcHeight,

			texture,
			WHITE
		);
	}
}

void Boss::DrawSpikes() const {
	for (int i = 0; i < kMaxSpikes; i++) {
		const Spike& spike = spikes_[i];
		if (!spike.isActive) {
			continue;
		}

		float left = spike.x - kSpikeWidth * 0.5f;

		// 棘の出現予告
		if (spike.timer < spike.warnFrames) {

			// 出現までの進行度
			float t = static_cast<float>(spike.timer) /
				static_cast<float>(spike.warnFrames);

			// 出現が近づくほど点滅を速くする
			float phase = 6.283185f *
				(t * 2.0f + t * t * 4.0f);

			// 透明度を変化させる
			float alpha =
				0.2f + 0.6f *
				(std::sin(phase) * 0.5f + 0.5f);

			unsigned int color =
				0xFFFFFF00u |
				static_cast<unsigned int>(alpha * 255.0f);

			// 予告の描画範囲
			float yleft = spike.x - kSpikeWidth / 2.0f;
			float right = spike.x + kSpikeWidth / 2.0f;

			float top = spike.groundY - 100.0f;
			float bottom = spike.groundY;

			ScreenShake::DrawQuad(
				static_cast<int>(yleft),
				static_cast<int>(top),

				static_cast<int>(right),
				static_cast<int>(top),

				static_cast<int>(yleft),
				static_cast<int>(bottom),

				static_cast<int>(right),
				static_cast<int>(bottom),

				0, 0,
				100, 100,

				spikeWarningTexture_,
				color
			);

			continue;
		}

		float h = GetSpikeHeight(spike);
		if (h <= 0.0f) {
			continue;
		}

		// 下に引っ込む時は画像を床面で切り取る
		int srcH = (std::max)(1, static_cast<int>(160.0f * h / kSpikeHeight));
		ScreenShake::DrawQuad(static_cast<int>(left), static_cast<int>(spike.groundY-h),
			static_cast<int>(left+kSpikeWidth), static_cast<int>(spike.groundY-h),
			static_cast<int>(left), static_cast<int>(spike.groundY),
			static_cast<int>(left+kSpikeWidth), static_cast<int>(spike.groundY),
			0, 0, 100, srcH, spikeTexture_, WHITE);
	}
}

void Boss::DrawStrikes() const {
	for (int i = 0; i < kMaxStrikes; i++) {
		const Strike& st = strikes_[i];
		if (!st.isActive) {
			continue;
		}

		int cx = static_cast<int>(st.x);
		int cy = static_cast<int>(st.y);
		int R = static_cast<int>(kStrikeRadius);

		if (st.timer < st.warnFrames) {
			float p = static_cast<float>(st.timer) / static_cast<float>((std::max)(1, st.warnFrames));

			// 爆発直前は点滅を速くして知らせる
			bool urgent = (st.warnFrames - st.timer) <= 15;
			bool blink = urgent && ((st.timer / 3) % 2 == 0);

			// 範囲の外周（予測線）
			ScreenShake::DrawEllipse(cx, cy, R, R, 0.0f,
				blink ? 0xFFAAAAFF : 0xFF0000CC, kFillModeWireFrame);

			// 十字の予測線
			int len = R + 24;
			ScreenShake::DrawLine(cx - len, cy, cx + len, cy, 0xFF0000AA);
			ScreenShake::DrawLine(cx, cy - len, cx, cy + len, 0xFF0000AA);

			// 内側から満ちていく円（満ちきった瞬間に爆発）
			int r = static_cast<int>(R * p);
			ScreenShake::DrawEllipse(cx, cy, r, r, 0.0f,
				blink ? 0xFF666688 : 0xFF000055, kFillModeSolid);
		} else {
			// 爆発
			float p = static_cast<float>(st.timer - st.warnFrames) / static_cast<float>(kStrikeBlastFrames);
			int r = static_cast<int>(R * (1.0f + 0.15f * p));
			unsigned int alpha = static_cast<unsigned int>(200.0f * (1.0f - p));
			ScreenShake::DrawEllipse(cx, cy, r, r, 0.0f, 0xFF880000u | alpha, kFillModeSolid);
		}
	}
}

void Boss::DrawBombs() const {
	for (int i = 0; i < kMaxBombs; i++) {
		const Bomb& bomb = bombs_[i];
		if (!bomb.isActive) {
			continue;
		}

		// 残り時間に応じて連続的に点滅周期を短縮
		float t = 1.0f - (std::min)(240, bomb.timer) / 240.0f;
		bool blink = bomb.timer < 240 && std::sin(6.2831853f * (2.0f*t + 10.0f*t*t)) > 0.0f;

		int cx = static_cast<int>(bomb.x);
		int cy = static_cast<int>(bomb.y);
		int r = static_cast<int>(bomb.radius);

		if (bomb.timer < 120) {
			// 爆発範囲の予告
			ScreenShake::DrawEllipse(cx, cy, static_cast<int>(kExplosionRadius), static_cast<int>(kExplosionRadius),
				0.0f, 0xFF000044, kFillModeWireFrame);
		}

		// 爆弾の画像描画
		ScreenShake::DrawQuad(
			cx - r, cy - r,
			cx + r, cy - r,
			cx - r, cy + r,
			cx + r, cy + r,
			0, 0,
			80, 80,
			bombTexture_,
			WHITE
		);

		// 爆発前の点滅演出
		if (blink) {

			Novice::SetBlendMode(kBlendModeAdd);

			ScreenShake::DrawQuad(
				cx - r, cy - r,
				cx + r, cy - r,
				cx - r, cy + r,
				cx + r, cy + r,
				0, 0,
				80, 80,
				bombTexture_,
				WHITE
			);

			Novice::SetBlendMode(kBlendModeNormal);
		}
	}
}

void Boss::DrawExplosions() const {
	for (int i = 0; i < kMaxExplosions; i++) {
		const Explosion& ex = explosions_[i];
		if (!ex.isActive) {
			continue;
		}

		float p = static_cast<float>(ex.timer) / static_cast<float>(kExplosionFrames);
		int r = static_cast<int>(kExplosionRadius * (0.3f + 0.7f * p));
		unsigned int alpha = static_cast<unsigned int>(170.0f * (1.0f - p));
		// 仮の加算発光。専用素材が来たらここを DrawQuad に変更
		Novice::SetBlendMode(kBlendModeAdd);
		ScreenShake::DrawEllipse(static_cast<int>(ex.x), static_cast<int>(ex.y), r, r, 0.0f, 0xFF880000u | (alpha / 2), kFillModeSolid);
		Novice::SetBlendMode(kBlendModeNormal);
	}
}

void Boss::SpawnHazardParticles(float x, float y, bool smoke) {
	auto random = []() { return static_cast<float>(std::rand()) / RAND_MAX; };
	int count = smoke ? 28 : 18;
	for (auto& p : hazardParticles_) {
		if (count <= 0) break;
		if (p.life > 0) continue;
		float a = random() * 6.2831853f;
		float speed = smoke ? 2.0f + random()*5.0f : 2.0f + random()*6.0f;
		p.x = x + (random()-0.5f)*(smoke ? 60.0f : kSpikeWidth);
		p.y = y - (smoke ? random()*30.0f : 3.0f);
		p.vx = smoke ? cosf(a)*speed : (random()-0.5f)*14.0f;
		p.vy = smoke ? sinf(a)*speed-1.0f : -speed-3.0f;
		p.size = smoke ? 48.0f+random()*70.0f : 4.0f+random()*10.0f;
		p.angle = a;
		p.spin = (random()-0.5f)*(smoke ? 0.04f : 0.3f);
		p.maxLife = smoke ? 75+std::rand()%65 : 24+std::rand()%20;
		p.life = p.maxLife;
		p.smoke = smoke;
		--count;
	}
}

void Boss::UpdateHazardParticles() {
	for (auto& p : hazardParticles_) {
		if (p.life <= 0) continue;
		--p.life;
		p.x += p.vx; p.y += p.vy; p.angle += p.spin;
		if (p.smoke) {
			p.vx *= 0.97f; p.vy *= 0.97f; p.vy -= 0.015f; p.size += 0.65f;
		} else {
			p.vy += 0.45f;
		}
	}
}

void Boss::DrawHazardParticles() const {
	for (const auto& p : hazardParticles_) {
		if (p.life <= 0) continue;
		float rate = static_cast<float>(p.life)/p.maxLife;
		if (!p.smoke) {
			unsigned int color = 0x776A6200u | static_cast<unsigned int>(255*rate);
			ScreenShake::DrawBox(static_cast<int>(p.x-p.size/2), static_cast<int>(p.y-p.size/2),
				static_cast<int>(p.size), static_cast<int>(p.size), p.angle, color, kFillModeSolid);
			continue;
		}
		float c = cosf(p.angle)*p.size/2, d = sinf(p.angle)*p.size/2;
		unsigned int color = 0xFFFFFF00u | static_cast<unsigned int>(65*rate);
		ScreenShake::DrawQuad(static_cast<int>(p.x-c+d), static_cast<int>(p.y-d-c),
			static_cast<int>(p.x+c+d), static_cast<int>(p.y+d-c),
			static_cast<int>(p.x-c-d), static_cast<int>(p.y-d+c),
			static_cast<int>(p.x+c-d), static_cast<int>(p.y+d+c),
			0, 0, 64, 64, hazardSmokeTexture_, color);
	}
}
