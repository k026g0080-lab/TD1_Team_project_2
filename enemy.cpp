#include "enemy.h"
#include <Novice.h>
#include "Effect.h"
#include "ScreenShake.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>

namespace {

	// 線分 AB と点 P (px, py) の最短距離の二乗を求める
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
		float ex = px - (x1 + dx * t);
		float ey = py - (y1 + dy * t);
		return std::sqrt(ex * ex + ey * ey);
	}
}

// 初期化
void Enemy::Initialize(float x, float y, int shootDelay) {
	Relocate(x, y);
	moveDirection_ = (std::rand() % 2 == 0) ? -1.0f : 1.0f;
	floatTimer_ = 0;

	hp_ = 30;
	isAlive_ = true;

	damageTimer_ = 0;
	shootTimer_ = shootDelay;

	// 雑魚敵の画像
	if (enemyTexture_ < 0) {
		enemyTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/EnemyIdle.png");
	}

	// 雑魚敵弾の画像
	if (enemyBulletTexture_ < 0) {
		enemyBulletTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/EnemyBullet.png");
	}

	// アニメーション初期化
	animationFrame_ = 0;
	animationTimer_ = 0;
}

void Enemy::Relocate(float x, float y) {
	x_ = x;
	y_ = y;
	anchorX_ = x;
	anchorY_ = y;

	for (int i = 0; i < kMaxBullets; i++) {
		bullets_[i].isActive = false;
	}
}

// 敵の四隅が壁に入るかどうか
bool Enemy::IsBlocked(float x, float y, const Map& map) const {
	float right = x + width_ - 0.001f;
	float bottom = y + height_ - 0.001f;
	return map.IsSolidWorld(x, y) ||
		map.IsSolidWorld(right, y) ||
		map.IsSolidWorld(x, bottom) ||
		map.IsSolidWorld(right, bottom);
}

// 出現した場所を中心に、左右に往復しながら上下に揺れる
void Enemy::Move(const Map& map) {
	float nextX = x_ + moveDirection_ * moveSpeed_;
	if (std::abs(nextX - anchorX_) > moveRange_ || IsBlocked(nextX, y_, map)) {
		moveDirection_ *= -1.0f; // 端か壁で折り返す
	} else {
		x_ = nextX;
	}

	floatTimer_++;
	float targetY = anchorY_ + std::sin(static_cast<float>(floatTimer_) * 0.05f) * floatHeight_;
	float nextY = y_ + (std::max)(-2.0f, (std::min)(2.0f, targetY - y_));
	if (!IsBlocked(x_, nextY, map)) {
		y_ = nextY;
	}
}

// ビームと敵の当たり判定
bool Enemy::CheckBeamCollision(
	float x1,
	float y1,
	float x2,
	float y2
) const {
	float minX = x_ - 10.0f;
	float maxX = x_ + width_ + 10.0f;

	float minY = y_ - 10.0f;
	float maxY = y_ + height_ + 10.0f;

	float dx = x2 - x1;
	float dy = y2 - y1;

	float tMin = 0.0f;
	float tMax = 1.0f;

	if (std::abs(dx) < 0.00001f) {
		if (x1 < minX || x1 > maxX) {
			return false;
		}
	} else {
		float t1 = (minX - x1) / dx;
		float t2 = (maxX - x1) / dx;

		if (t1 > t2) {
			std::swap(t1, t2);
		}

		tMin = (std::max)(tMin, t1);
		tMax = (std::min)(tMax, t2);

		if (tMin > tMax) {
			return false;
		}
	}

	if (std::abs(dy) < 0.00001f) {
		if (y1 < minY || y1 > maxY) {
			return false;
		}
	} else {
		float t1 = (minY - y1) / dy;
		float t2 = (maxY - y1) / dy;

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

// プレイヤーのビームで敵弾を相殺する
void Enemy::CancelBulletsByBeam(const Player& player, float beamHalfWidth) {
	const int maxSegs = static_cast<int>(
		sizeof(player.bullets_[0].segments) / sizeof(player.bullets_[0].segments[0])
		);

	for (int b = 0; b < kMaxBullets; b++) {
		EnemyBullet& enemyBullet = bullets_[b];
		if (!enemyBullet.isActive) {
			continue;
		}

		bool canceled = false;

		for (int i = 0; i < Player::kMaxBullets; i++) {
			const Bullet& playerBullet = player.bullets_[i];
			if (!playerBullet.isActive) {
				continue;
			}

			float hitRadius = enemyBullet.radius + beamHalfWidth;
			float hitRadiusSq = hitRadius * hitRadius;

			int segCount = (std::max)(0, (std::min)(playerBullet.segmentCount, maxSegs));
			for (int j = 0; j < segCount; j++) {
				const BeamSegment& seg = playerBullet.segments[j];
				float distSq = DistanceSqPointToSegment(
					enemyBullet.x, enemyBullet.y,
					seg.startX, seg.startY,
					seg.endX, seg.endY
				);

				if (distSq <= hitRadiusSq) {
					enemyBullet.isActive = false;
					SE::Play(SE::EnemyBulletBreak);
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

// 更新
void Enemy::Update(Player& player, const Map& map) {
	CancelBulletsByBeam(player, 6.0f);

	if (!isAlive_) {
		return;
	}

	if (damageTimer_ > 0) {
		damageTimer_--;
	}

	// --------------------------------
	// プレイヤーへの攻撃
	// --------------------------------
	shootTimer_--;

	if (shootTimer_ <= 0) {
		for (int i = 0; i < kMaxBullets; i++) {
			if (!bullets_[i].isActive) {
				float startX = x_ + width_ / 2.0f;
				float startY = y_ + height_ / 2.0f;

				float playerX = player.GetX() + player.GetWidth() / 2.0f;
				float playerY = player.GetY() + player.GetHeight() / 2.0f;

				float dx = playerX - startX;
				float dy = playerY - startY;
				float length = std::sqrt(dx * dx + dy * dy);

				if (length > 0.0f) {
					dx /= length;
					dy /= length;
				}

				bullets_[i].x = startX;
				bullets_[i].y = startY;
				bullets_[i].velocityX = dx * bulletSpeed_;
				bullets_[i].velocityY = dy * bulletSpeed_;
				bullets_[i].radius = bulletRadius_;
				bullets_[i].isActive = true;
				SE::Play(SE::EnemyShot);
				break;
			}
		}

		shootTimer_ = shootInterval_;
	}

	// --------------------------------
	// 敵の弾の更新
	// --------------------------------
	for (int i = 0; i < kMaxBullets; i++) {
		EnemyBullet& bullet = bullets_[i];
		if (!bullet.isActive) {
			continue;
		}

		bullet.x += bullet.velocityX;
		bullet.y += bullet.velocityY;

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

	// --------------------------------
	// プレイヤーのビームで敵の弾を消す
	// --------------------------------
	{
		const float beamRadius = 10.0f;

		for (int i = 0; i < Player::kMaxBullets; i++) {
			const Bullet& shot = player.bullets_[i];

			if (!shot.isActive || !shot.isNewShot) {
				continue;
			}

			int segCount = (std::max)(0, (std::min)(
				shot.segmentCount,
				static_cast<int>(sizeof(shot.segments) / sizeof(shot.segments[0]))
				));

			for (int k = 0; k < kMaxBullets; k++) {
				EnemyBullet& bullet = bullets_[k];

				if (!bullet.isActive) {
					continue;
				}

				for (int j = 0; j < segCount; j++) {
					const BeamSegment& seg = shot.segments[j];

					float dist = DistancePointToSegment(
						bullet.x, bullet.y,
						seg.startX, seg.startY,
						seg.endX, seg.endY
					);

					if (dist <= bullet.radius + beamRadius) {
						bullet.isActive = false;
						SE::Play(SE::EnemyBulletBreak);
						break;
					}
				}
			}
		}
	}

	// --------------------------------
	// プレイヤーのビームとの当たり判定
	// --------------------------------
	for (int i = 0; i < Player::kMaxBullets; i++) {
		Bullet& bullet = player.bullets_[i];
		if (!bullet.isActive || !bullet.isNewShot) {
			continue;
		}

		int count = bullet.segmentCount;
		count = (std::max)(0, (std::min)(
			count,
			static_cast<int>(
				sizeof(bullet.segments) / sizeof(bullet.segments[0])
				)
			));

		bool wasHit = false;

		for (int j = 0; j < count; j++) {
			BeamSegment& seg = bullet.segments[j];

			bool isHit = CheckBeamCollision(
				seg.startX,
				seg.startY,
				seg.endX,
				seg.endY
			);

			if (isHit && !wasHit) {

				// ビームの命中位置に火花を生成
				HitEffect::SpawnOnBox(
					seg.startX, seg.startY,
					seg.endX, seg.endY,
					x_, y_,
					width_, height_,
					10.0f
				);

				hp_ -= player.beamDamage_;
				damageTimer_ = 4;

				if (hp_ > 0) {
					SE::Play(SE::EnemyHit);
				}

				if (hp_ <= 0) {
					hp_ = 0;
					isAlive_ = false;
					SE::Play(SE::EnemyDeath);

					// 雑魚敵の中心で爆発
					DeathEffect::Spawn(
						x_ + width_ / 2.0f,
						y_ + height_ / 2.0f
					);

					for (int k = 0; k < kMaxBullets; k++) {
						bullets_[k].isActive = false;
					}
					break;
				}
			}

			wasHit = isHit;
		}

		if (!isAlive_) {
			break;
		}
	}

	// アニメーション更新
	animationTimer_++;

	if (animationTimer_ >= animationInterval_) {

		animationTimer_ = 0;

		animationFrame_++;

		if (animationFrame_ >= kEnemyAnimationFrames) {
			animationFrame_ = 0;
		}
	}

	// --------------------------------
	// 移動（ビームは移動前の位置で計算されているので、判定の後に動かす）
	// --------------------------------
	if (isAlive_) {
		Move(map);
	}
}

// 描画
void Enemy::Draw() {
	if (!isAlive_) {
		return;
	}

	// 被弾時の色
	unsigned int color =
		(damageTimer_ > 0) ? 0xFF7777FF : WHITE;

	// スプライトシートの切り出し位置
	int srcX = animationFrame_ * kEnemySpriteSize;

	// 雑魚敵本体
	Novice::DrawQuad(
		static_cast<int>(x_),
		static_cast<int>(y_),

		static_cast<int>(x_ + width_),
		static_cast<int>(y_),

		static_cast<int>(x_),
		static_cast<int>(y_ + height_),

		static_cast<int>(x_ + width_),
		static_cast<int>(y_ + height_),

		srcX, 0,
		kEnemySpriteSize, kEnemySpriteSize,

		enemyTexture_,
		color
	);

	int barWidth = static_cast<int>(width_);
	int barHeight = 6;

	Novice::DrawBox(
		static_cast<int>(x_),
		static_cast<int>(y_) - 12,
		barWidth,
		barHeight,
		0.0f,
		BLACK,
		kFillModeSolid
	);

	int hpWidth = static_cast<int>(
		barWidth * (static_cast<float>(hp_) / 30.0f)
		);

	Novice::DrawBox(
		static_cast<int>(x_),
		static_cast<int>(y_) - 12,
		hpWidth,
		barHeight,
		0.0f,
		GREEN,
		kFillModeSolid
	);

	for (int i = 0; i < kMaxBullets; i++) {
		const EnemyBullet& bullet = bullets_[i];
		if (!bullet.isActive) {
			continue;
		}

		Novice::DrawQuad(
			static_cast<int>(bullet.x - bullet.radius),
			static_cast<int>(bullet.y - bullet.radius),

			static_cast<int>(bullet.x + bullet.radius),
			static_cast<int>(bullet.y - bullet.radius),

			static_cast<int>(bullet.x - bullet.radius),
			static_cast<int>(bullet.y + bullet.radius),

			static_cast<int>(bullet.x + bullet.radius),
			static_cast<int>(bullet.y + bullet.radius),

			0, 0,
			24, 24,

			enemyBulletTexture_,
			WHITE
		);
	}
}