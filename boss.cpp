#include "boss.h"
#include <Novice.h>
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
		}
		else {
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
		}
		else {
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
		Novice::DrawQuad(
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
	constexpr int kSpikeRiseFrames = 8;                      // 生えきるまで
	constexpr int kSpikeHoldFrames = 60;                     // 出っぱなしの時間（60 = 1秒）
	constexpr int kSpikeRetractFrames = 10;                  // 引っ込むまで
	constexpr float kSpikeWidth = 96.0f;
	constexpr float kSpikeHeight = 150.0f;

	// 時限爆弾（HP50%以降）
	constexpr int kBombCount[4] = { 0, 0, 3, 5 };
	constexpr int kBombFuseFrames = 480;       // 爆発までの時間（480 = 8秒）
	constexpr int kBombHp = 2;                 // 壊すのに必要なビーム命中数
	constexpr float kBombRadius = 36.0f;
	constexpr float kBombSpeed = 2.0f;
	constexpr float kBombHoming = 0.03f;
	constexpr float kBombSpread = 0.45f;
	constexpr float kExplosionRadius = 220.0f;
	constexpr int kExplosionFrames = 24;
}

void Boss::Initialize() {
	x_ = 1480.0f;
	y_ = 400.0f;
	width_ = 160.0f;
	height_ = 160.0f;

	minX_ = 1120.0f;
	maxX_ = 1660.0f;

	speedX_ = 0.0f;
	speedY_ = 4.0f;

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
	ClearHazards();

	if (whiteTexture_ < 0) {
		whiteTexture_ = Novice::LoadTexture("./NoviceResources/white1x1.png");
	}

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
	}
	else if (hpRatio <= 0.50f) {
		nextPhase = 2; // HP 50%以下（25%超）
	}
	else if (hpRatio <= 0.75f) {
		nextPhase = 1; // HP 75%以下（50%超）
	}
	else {
		nextPhase = 0; // HP 100% 〜 75%超
	}

	if (nextPhase != hpPhase_) {
		hpPhase_ = nextPhase;

		switch (hpPhase_) {
		case 0:
			speedX_ = 0.0f;
			speedY_ = (speedY_ < 0.0f) ? -4.0f : 4.0f;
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
			speedX_ = 0.0f;
			speedY_ = (speedY_ < 0.0f) ? -5.5f : 5.5f;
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
			speedX_ = (speedX_ < 0.0f) ? -3.0f : 3.0f;
			speedY_ = (speedY_ < 0.0f) ? -6.5f : 6.5f;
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
			speedX_ = (speedX_ < 0.0f) ? -4.5f : 4.5f;
			speedY_ = (speedY_ < 0.0f) ? -8.0f : 8.0f;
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
			if (stunTimer_ > 0) {
				pendingMapChangeAfterStun_ = true;
			}
			else {
				mapChangeRequested_ = true;
				if (map != nullptr) {
					PlaceOnRightSafePosition(*map);
				}
			}
		}
	}
}

// 弱点のサイズをタイルサイズに揃える
// （座標は StartWeakPhase で配置済み。壊した弱点のタイルは '0' に戻るため、
//   マップを再スキャンして配列の番号で座標を上書きすると、生き残りの弱点がずれてしまう）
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
	float minBoundX = (std::max)(1120.0f, minX_);
	float maxBoundX = (std::max)(minBoundX + width_, maxX_);

	float candidateX = (std::max)(minBoundX, (std::min)(rightSpawnX_, maxBoundX - width_));
	float candidateY = (std::max)(100.0f, (std::min)(rightSpawnY_, 900.0f - height_));

	if (IsValidMapConfig()) {
		bool found = false;
		const float stepX = static_cast<float>(kMapChipSize) * 0.5f;
		const float stepY = static_cast<float>(kMapChipSize) * 0.5f;

		for (int radiusStep = 0; radiusStep <= 16 && !found; ++radiusStep) {
			float xDirSign = (radiusStep % 2 == 0) ? -1.0f : 1.0f;
			float xMag = static_cast<float>((radiusStep + 1) / 2) * stepX;
			float tryX = (std::max)(minBoundX, (std::min)(candidateX + xDirSign * xMag, maxBoundX - width_));

			for (int offsetIdx = 0; offsetIdx <= 28; ++offsetIdx) {
				float yDirSign = (offsetIdx % 2 == 0) ? 1.0f : -1.0f;
				float yMag = static_cast<float>((offsetIdx + 1) / 2) * stepY;
				float tryY = (std::max)(100.0f, (std::min)(candidateY + yDirSign * yMag, 900.0f - height_));

				if (!IsBoxCollidingWithMap(tryX, tryY, width_, height_, map)) {
					candidateX = tryX;
					candidateY = tryY;
					found = true;
					break;
				}
			}
		}

		if (!found) {
			ResolveOverlapWithMap(candidateX, candidateY, width_, height_, map);
		}
	}

	x_ = candidateX;
	y_ = candidateY;

	if (stunTimer_ > 0) {
		state_ = State::Stun;
		stateTimer_ = stunTimer_;
	}
	else {
		state_ = State::Normal;
		stateTimer_ = normalDuration_;
	}
	shootTimer_ = 0;

	if (std::abs(speedY_) < 1.0f) {
		speedY_ = 4.0f;
	}
	if (hpPhase_ >= 2 && std::abs(speedX_) < 1.0f) {
		speedX_ = (hpPhase_ == 3) ? -4.5f : -3.0f;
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
	}
	else if (phase == 2) {
		weakMaxHpPerSpot_ = 45;
	}
	else {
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

// HPが閾値を下回っていれば弱点フェーズを開始する
bool Boss::TryStartWeakPhase(Player& player, Map& map) {
	if (hasBarrier_) {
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

	if (!IsValidFloat(speedX_)) speedX_ = 0.0f;
	if (!IsValidFloat(speedY_)) speedY_ = 4.0f;

	if (maxHp_ <= 0) maxHp_ = 1;
	hp_ = (std::max)(0, (std::min)(hp_, maxHp_));

	if (hp_ <= 0) {
		isAlive_ = false;
	}
	if (barrierTimer_ < 0) barrierTimer_ = 0;
	if (damageTimer_ < 0) damageTimer_ = 0;
	if (stunTimer_ < 0) stunTimer_ = 0;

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

bool Boss::ResolveMapCollisionX(float& boxX, float& boxY, float boxW, float boxH, float velX, const Map& map) {
	if (!IsValidMapConfig()) {
		return false;
	}
	if (!IsValidFloat(boxX) || !IsValidFloat(boxY) || !IsValidFloat(boxW) || !IsValidFloat(boxH) || !IsValidFloat(velX)) {
		return false;
	}
	if (boxW <= 0.0f || boxH <= 0.0f || velX == 0.0f) {
		return false;
	}

	bool hit = false;
	const float fTile = static_cast<float>(kMapChipSize);
	const float eps = 0.001f;

	int leftCol = static_cast<int>(std::floor(boxX / fTile));
	int rightCol = static_cast<int>(std::floor((boxX + boxW - eps) / fTile));
	int topRow = static_cast<int>(std::floor(boxY / fTile));
	int bottomRow = static_cast<int>(std::floor((boxY + boxH - eps) / fTile));

	leftCol = (std::max)(0, leftCol);
	rightCol = (std::min)(kMapWidth - 1, rightCol);
	topRow = (std::max)(0, topRow);
	bottomRow = (std::min)(kMapHeight - 1, bottomRow);

	if (leftCol > rightCol || topRow > bottomRow) {
		return false;
	}

	for (int r = topRow; r <= bottomRow; ++r) {
		for (int c = leftCol; c <= rightCol; ++c) {
			if (map.IsSolid(c, r)) {
				float tileLeft = static_cast<float>(c) * fTile;
				float tileRight = static_cast<float>(c + 1) * fTile;

				if (velX > 0.0f) {
					float candidateX = tileLeft - boxW;
					if (candidateX < boxX) {
						boxX = candidateX;
					}
					hit = true;
				}
				else if (velX < 0.0f) {
					float candidateX = tileRight;
					if (candidateX > boxX) {
						boxX = candidateX;
					}
					hit = true;
				}
			}
		}
	}

	return hit;
}

bool Boss::ResolveMapCollisionY(float& boxX, float& boxY, float boxW, float boxH, float velY, const Map& map) {
	if (!IsValidMapConfig()) {
		return false;
	}
	if (!IsValidFloat(boxX) || !IsValidFloat(boxY) || !IsValidFloat(boxW) || !IsValidFloat(boxH) || !IsValidFloat(velY)) {
		return false;
	}
	if (boxW <= 0.0f || boxH <= 0.0f || velY == 0.0f) {
		return false;
	}

	bool hit = false;
	const float fTile = static_cast<float>(kMapChipSize);
	const float eps = 0.001f;

	int leftCol = static_cast<int>(std::floor(boxX / fTile));
	int rightCol = static_cast<int>(std::floor((boxX + boxW - eps) / fTile));
	int topRow = static_cast<int>(std::floor(boxY / fTile));
	int bottomRow = static_cast<int>(std::floor((boxY + boxH - eps) / fTile));

	leftCol = (std::max)(0, leftCol);
	rightCol = (std::min)(kMapWidth - 1, rightCol);
	topRow = (std::max)(0, topRow);
	bottomRow = (std::min)(kMapHeight - 1, bottomRow);

	if (leftCol > rightCol || topRow > bottomRow) {
		return false;
	}

	for (int r = topRow; r <= bottomRow; ++r) {
		for (int c = leftCol; c <= rightCol; ++c) {
			if (map.IsSolid(c, r)) {
				float tileTop = static_cast<float>(r) * fTile;
				float tileBottom = static_cast<float>(r + 1) * fTile;

				if (velY > 0.0f) {
					float candidateY = tileTop - boxH;
					if (candidateY < boxY) {
						boxY = candidateY;
					}
					hit = true;
				}
				else if (velY < 0.0f) {
					float candidateY = tileBottom;
					if (candidateY > boxY) {
						boxY = candidateY;
					}
					hit = true;
				}
			}
		}
	}

	return hit;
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
	SanitizeState();
	UpdateBehaviorByHp(&map);

	const float beamRadius = 10.0f;

	CancelHomingBulletsByBeam(player, beamRadius);

	if (!isAlive_) {
		return;
	}

	const bool hasValidMap = IsValidMapConfig();

	stateTimer_--;

	switch (state_) {
	case State::Normal:
		if (speedX_ != 0.0f) {
			x_ += speedX_;
			if (hasValidMap && ResolveMapCollisionX(x_, y_, width_, height_, speedX_, map)) {
				speedX_ *= -1.0f;
			}
			if (x_ < minX_) {
				x_ = minX_;
				speedX_ = std::abs(speedX_);
			}
			else if (x_ + width_ > maxX_) {
				x_ = maxX_ - width_;
				speedX_ = -std::abs(speedX_);
			}
		}

		y_ += speedY_;
		if (hasValidMap && ResolveMapCollisionY(x_, y_, width_, height_, speedY_, map)) {
			speedY_ *= -1.0f;
		}

		if (y_ < 100.0f) {
			y_ = 100.0f;
			speedY_ = std::abs(speedY_);
		}
		else if (y_ + height_ > 900.0f) {
			y_ = 900.0f - height_;
			speedY_ = -std::abs(speedY_);
		}

		if (stateTimer_ <= 0) {
			BeginNextAttack(player);
		}
		break;

	case State::Charge:
		// ビームの予兆（Beam 攻撃のときだけ入る）
		if (stateTimer_ <= 0) {
			state_ = State::Attack;
			stateTimer_ = attackDuration_;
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
		}

		if (stateTimer_ <= 0) {
			state_ = State::Cooldown;
			stateTimer_ = cooldownDuration_;
		}
		break;

	case State::Cooldown:
		if (stateTimer_ <= 0) {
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
	UpdateBombs(player, map);
	UpdateExplosions(player);

	// 3. 各種タイマー減少
	if (damageTimer_ > 0) damageTimer_--;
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
	}
	else {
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
						int dmg = (j > 0) ? 2 : 1;
						spot.hp -= dmg;
						spot.hitFlashTimer = 4;
						spot.hitCooldown = 6;
						hitAnySpot = true;

						if (spot.hp <= 0) {
							spot.hp = 0;
							spot.isAlive = false;
							if (hasValidMap && spot.gridCol >= 0 && spot.gridRow >= 0) {
								map.ClearWeaknessTileAtWorldPos(
									static_cast<float>(spot.gridCol) * kMapChipSize + kMapChipSize * 0.5f,
									static_cast<float>(spot.gridRow) * kMapChipSize + kMapChipSize * 0.5f
								);
							}
						}

						if (GetRemainingWeakCount() <= 0) {
							hasBarrier_ = false;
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
						}
						break;
					}
				}
				if (hitAnySpot) {
					j = segCount;
					break;
				}
			}
			else {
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
					float multiplier = (stunTimer_ > 0) ? kStunDamageMultiplier : 1.0f;
					int finalDamage = static_cast<int>(std::round(static_cast<float>(player.beamDamage_) * multiplier));
					if (player.beamDamage_ > 0 && finalDamage < 1) {
						finalDamage = 1;
					}

					hp_ -= finalDamage;
					damageTimer_ = 2;
					UpdateBehaviorByHp(&map);

					if (hp_ <= 0) {
						hp_ = 0;
						isAlive_ = false;
						break;
					}

					// 閾値を跨いだ瞬間に弱点フェーズへ入る（通常マップを挟まない）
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

	if (!isAlive_) {
		return;
	}

	DrawSpikes();
	DrawBeamEffects();

	for (int i = 0; i < kMaxHomingBullets; i++) {
		const HomingBullet& bullet = bullets_[i];
		if (!bullet.isActive) {
			continue;
		}

		Novice::DrawEllipse(
			static_cast<int>(bullet.x),
			static_cast<int>(bullet.y),
			static_cast<int>(bullet.radius),
			static_cast<int>(bullet.radius),
			0.0f,
			RED,
			kFillModeSolid
		);
		Novice::DrawEllipse(
			static_cast<int>(bullet.x),
			static_cast<int>(bullet.y),
			8,
			8,
			0.0f,
			WHITE,
			kFillModeSolid
		);
	}

	DrawBombs();
	DrawExplosions();

	unsigned int color = 0x8800FFFF;
	if (damageTimer_ > 0) {
		color = WHITE;
	}
	else if (hpPhase_ == 1) {
		color = 0xAA00FFFF;
	}
	else if (hpPhase_ == 2) {
		color = 0xFF00AAFF;
	}
	else if (hpPhase_ == 3) {
		color = 0xFF2244FF;
	}

	Novice::DrawBox(
		static_cast<int>(x_),
		static_cast<int>(y_),
		static_cast<int>(width_),
		static_cast<int>(height_),
		0.0f,
		color,
		kFillModeSolid
	);

	Novice::DrawBox(
		static_cast<int>(x_ - keepOutMarginX_),
		static_cast<int>(y_ - keepOutMarginY_),
		static_cast<int>(width_ + keepOutMarginX_ * 2.0f),
		static_cast<int>(height_ + keepOutMarginY_ * 2.0f),
		0.0f,
		0xFF444466,
		kFillModeWireFrame
	);

	if (hasBarrier_) {
		const float pad = barrierPadding_ + static_cast<float>(barrierPhase_ - 1) * 6.0f;
		unsigned int outerBarrierColor = 0x00FFFFFF;
		if (barrierPhase_ == 2) outerBarrierColor = 0xFFAA00FF;
		else if (barrierPhase_ == 3) outerBarrierColor = 0xFF2288FF;

		Novice::DrawBox(
			static_cast<int>(x_ - pad),
			static_cast<int>(y_ - pad),
			static_cast<int>(width_ + pad * 2.0f),
			static_cast<int>(height_ + pad * 2.0f),
			0.0f,
			outerBarrierColor,
			kFillModeWireFrame
		);

		for (int i = 0; i < weakSpotCount_; i++) {
			const WeakSpot& spot = weakSpots_[i];
			if (!spot.isAlive) {
				continue;
			}

			unsigned int weakColor = (spot.hitFlashTimer > 0) ? WHITE : 0xFFDD00FF;
			Novice::DrawBox(
				static_cast<int>(spot.x),
				static_cast<int>(spot.y),
				static_cast<int>(spot.width),
				static_cast<int>(spot.height),
				0.0f,
				weakColor,
				kFillModeSolid
			);
			Novice::DrawBox(
				static_cast<int>(spot.x - 3.0f),
				static_cast<int>(spot.y - 3.0f),
				static_cast<int>(spot.width + 6.0f),
				static_cast<int>(spot.height + 6.0f),
				0.0f,
				RED,
				kFillModeWireFrame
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

			Novice::DrawBox(weakBarX - 2, weakBarY - 2, weakBarW + 4, weakBarH + 4, 0.0f, BLACK, kFillModeSolid);
			Novice::DrawBox(weakBarX, weakBarY, curWeakW, weakBarH, 0.0f, 0xFFAA00FF, kFillModeSolid);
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

	int barMaxWidth = 800;
	int barHeight = 24;
	int barX = (1920 - barMaxWidth) / 2;
	int barY = 40;

	Novice::DrawBox(barX - 4, barY - 4, barMaxWidth + 8, barHeight + 8, 0.0f, BLACK, kFillModeSolid);
	float hpRatio = (maxHp_ > 0)
		? (static_cast<float>(hp_) / static_cast<float>(maxHp_))
		: 0.0f;
	hpRatio = (std::max)(0.0f, (std::min)(1.0f, hpRatio));
	int currentBarWidth = static_cast<int>(static_cast<float>(barMaxWidth) * hpRatio);
	Novice::DrawBox(barX, barY, currentBarWidth, barHeight, 0.0f, RED, kFillModeSolid);

	int t75X = barX + (barMaxWidth * 3) / 4;
	int t50X = barX + barMaxWidth / 2;
	int t25X = barX + barMaxWidth / 4;
	Novice::DrawLine(t75X, barY - 4, t75X, barY + barHeight + 4, 0xFFD400);
	Novice::DrawLine(t50X, barY - 4, t50X, barY + barHeight + 4, 0xFFAA00);
	Novice::DrawLine(t25X, barY - 4, t25X, barY + barHeight + 4, 0xFF4444);

	Novice::ScreenPrintf(barX, barY + barHeight + 8, "BOSS PHASE: %d (HP %d / %d)", hpPhase_ + 1, hp_, maxHp_);
}