#include "player.h"
#include "enemy.h"
#include "Effect.h"
#include "DeathSlow.h"
#include "ClearEffect.h"
#include <Novice.h>
#include "ScreenShake.h"
#define NOMINMAX
#include <Windows.h>
#include <algorithm>
#include <cmath>

// ==========================================
// 初期化
// ==========================================
void Player::Initialize() {
	x_ = 200.0f;
	y_ = 500.0f;

	velocityY_ = 0.0f;
	isGround_ = false;

	wallContact_ = 0;
	wallJumpLockTimer_ = 0;
	lastWallJumpDirX_ = 0;

	// 照準の初期位置（1920x1080の中央）
	aimX_ = 960.0f;
	aimY_ = 540.0f;
	Novice::GetMousePosition(&preMouseX_, &preMouseY_);
	isMouseWarped_ = false;

	// 弾を初期化
	for (int i = 0; i < kMaxBullets; i++) {
		bullets_[i] = {};
	}

	shotTimer_ = 0;
	isDead_ = false;
	isDown_ = false;
	downTimer_ = 0;
	hp_ = maxHp_;
	invincibleTimer_ = 0;

	beamTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerBeam.png"
	);

	// プレイヤー画像の読み込み
	idleTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerIdle.png"
	);

	runTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerRun.png"
	);

	backTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerBack.png"
	);

	jumpTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerJump.png"
	);

	// 壁張り付き画像
	wallTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerWall.png"
	);

	// マウスポインター画像
	mousePointerTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/MousePointer.png"
	);

	// 腕画像の読み込み
	armTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerArm.png"
	);

	// 発砲時の腕画像
	armShotTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/playerArmShot.png"
	);

	hpBar_.Initialize(
		"./NoviceResources/Resources/PlayerHPFrame.png",
		"./NoviceResources/Resources/PlayerHPGauge.png",
		"./NoviceResources/Resources/PlayerHPBack.png",
		300,
		28
	);

	// 死亡時の画像
	downTexture1_ = Novice::LoadTexture(
		"./NoviceResources/Resources/PlayerDown1.png"
	);

	downTexture2_ = Novice::LoadTexture(
		"./NoviceResources/Resources/PlayerDown2.png"
	);

	armShotTimer_ = 0;

	// アニメーションの初期化
	animationState_ = AnimationState::Idle;

	animationFrame_ = 0;
	animationTimer_ = 0;

	isFacingRight_ = true;
}

bool Player::IsBoxCollidingWithMap(float boxX, float boxY, float boxW, float boxH, const Map& map) const {
	if (kMapChipSize <= 0 || kMapWidth <= 0 || kMapHeight <= 0) {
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

void Player::WarpToLeftSafePosition(const Map& map, float spawnX, float spawnY) {
	float candidateX = std::clamp(spawnX, 32.0f, 720.0f - width_);
	float candidateY = std::clamp(spawnY, 80.0f, 1080.0f - height_ - 32.0f);

	if (kMapChipSize > 0 && kMapWidth > 0 && kMapHeight > 0) {
		bool found = false;
		const float stepX = static_cast<float>(kMapChipSize) * 0.5f;
		const float stepY = static_cast<float>(kMapChipSize) * 0.5f;

		for (int radiusStep = 0; radiusStep <= 14 && !found; ++radiusStep) {
			float tryX = std::clamp(candidateX + static_cast<float>(radiusStep) * stepX, 32.0f, 760.0f - width_);

			for (int offsetIdx = 0; offsetIdx <= 28; ++offsetIdx) {
				float dirSign = (offsetIdx % 2 == 0) ? 1.0f : -1.0f;
				float mag = static_cast<float>((offsetIdx + 1) / 2) * stepY;
				float tryY = std::clamp(candidateY + dirSign * mag, 80.0f, 1080.0f - height_ - 32.0f);

				if (!IsBoxCollidingWithMap(tryX, tryY, width_, height_, map)) {
					candidateX = tryX;
					candidateY = tryY;
					found = true;
					break;
				}
			}
		}

		if (!found) {
			map.ResolveOverlap(candidateX, candidateY, width_, height_);
			candidateX = std::clamp(candidateX, 32.0f, 1920.0f - width_ - 32.0f);
			candidateY = std::clamp(candidateY, 80.0f, 1080.0f - height_ - 32.0f);
		}
	}

	x_ = candidateX;
	y_ = candidateY;
	velocityY_ = 0.0f;
	isGround_ = false;
	wallContact_ = 0;
	wallJumpLockTimer_ = 0;
}

void Player::WarpToLeftArea(const Map& map, float targetX, float targetY) {
	float nextX = std::clamp(targetX, static_cast<float>(kMapChipSize), 1920.0f - width_ - static_cast<float>(kMapChipSize));
	float nextY = std::clamp(targetY, static_cast<float>(kMapChipSize * 2), 1080.0f - height_ - static_cast<float>(kMapChipSize * 2));

	auto isAreaFree = [&](float testX, float testY) {
		float left = testX + 2.0f;
		float right = testX + width_ - 2.0f;
		float top = testY + 2.0f;
		float bottom = testY + height_ - 2.0f;

		return !map.IsSolidWorld(left, top) &&
			!map.IsSolidWorld(right, top) &&
			!map.IsSolidWorld(left, bottom) &&
			!map.IsSolidWorld(right, bottom);
		};

	if (!isAreaFree(nextX, nextY)) {
		bool found = false;
		const float step = static_cast<float>(kMapChipSize) * 0.5f;

		for (int offsetStep = 1; offsetStep <= 20; ++offsetStep) {
			float upY = nextY - step * static_cast<float>(offsetStep);
			if (upY >= static_cast<float>(kMapChipSize * 2) && isAreaFree(nextX, upY)) {
				nextY = upY;
				found = true;
				break;
			}

			float downY = nextY + step * static_cast<float>(offsetStep);
			if (downY + height_ <= 1080.0f - static_cast<float>(kMapChipSize * 2) && isAreaFree(nextX, downY)) {
				nextY = downY;
				found = true;
				break;
			}
		}

		if (!found) {
			map.ResolveOverlap(nextX, nextY, width_, height_);
		}
	}

	x_ = std::clamp(nextX, 0.0f, 1920.0f - width_);
	y_ = std::clamp(nextY, 0.0f, 1080.0f - height_);
	velocityY_ = 0.0f;
	isGround_ = false;
	wallContact_ = 0;
	wallJumpLockTimer_ = 0;
}

void Player::ShiftBy(float offsetX, float offsetY, const Map& map) {
	x_ = std::clamp(x_ + offsetX, 0.0f, 1920.0f - width_);
	y_ = std::clamp(y_ + offsetY, 0.0f, 1080.0f - height_);
	velocityY_ = 0.0f;
	isGround_ = false;
	wallContact_ = 0;
	wallJumpLockTimer_ = 0;

	map.ResolveOverlap(x_, y_, width_, height_);
	if (IsBoxCollidingWithMap(x_, y_, width_, height_, map)) {
		WarpToLeftSafePosition(map, 180.0f, y_);
		return;
	}

	x_ = std::clamp(x_, 0.0f, 1920.0f - width_);
	y_ = std::clamp(y_, 0.0f, 1080.0f - height_);
}

void Player::UpdateDead(const Map& map) {

	// 発射済みのビームは時間経過で消す
	for (int i = 0; i < kMaxBullets; i++) {

		bullets_[i].isNewShot = false;

		if (bullets_[i].isActive) {

			bullets_[i].timer--;

			if (bullets_[i].timer <= 0) {
				bullets_[i].isActive = false;
			}
		}
	}

	// 既に地面に倒れている
	if (isDown_) {
		downTimer_++;
		return;
	}

	// 死亡時に地上にいる場合
	if (isGround_) {

		isDown_ = true;
		velocityY_ = 0.0f;

		return;
	}

	// 死亡後は重力によって落下
	velocityY_ += gravity_;

	velocityY_ = (std::min)(velocityY_, 24.0f);

	// 床をすり抜けないように1pxずつ移動
	float remaining = velocityY_;

	while (remaining > 0.0f) {

		float step = (std::min)(remaining, 1.0f);

		if (IsBoxCollidingWithMap(
			x_, y_ + step,
			width_, height_, map)) {

			velocityY_ = 0.0f;
			isGround_ = true;
			isDown_ = true;

			break;
		}

		y_ += step;
		remaining -= step;
	}
}

// 更新
void Player::Update(
	const char* keys,
	const char* preKeys,
	const Map& map,
	Enemy enemies[],
	int enemyCount
) {

	// HPバーの更新
	hpBar_.Update(hp_, maxHp_);

	// 死亡中は通常の操作を行わない
	if (isDead_) {

		// フラッシュが発生してから少し待つ
		if (!DeathSlow::CanDown()) {
			return;
		}

		// ダウン・落下処理
		UpdateDead(map);

		return;
	}

	// クリア演出中は操作を制限する
	bool canControl = !ClearEffect::isActive;

	// 発射フラグをリセット
	for (int i = 0; i < kMaxBullets; i++) {
		bullets_[i].isNewShot = false;
	}

	// 無敵時間を減らす
	if (invincibleTimer_ > 0) {
		invincibleTimer_--;
	}

	// 壁ジャンプ軌道ロックタイマーを減らす
	if (wallJumpLockTimer_ > 0) {
		wallJumpLockTimer_--;
	}

	if (IsBoxCollidingWithMap(x_, y_, width_, height_, map)) {
		WarpToLeftSafePosition(map, x_, y_);
	}

	while (map.IsSolidWorld(x_ + width_ / 2.0f, y_ + height_ / 2.0f) && y_ > kMapChipSize * 2) {
		y_ -= static_cast<float>(kMapChipSize);
		velocityY_ = 0.0f;
	}

	// 入力の取得
	int lStickX = 0;
	int lStickY = 0;
	Novice::GetAnalogInputLeft(0, &lStickX, &lStickY);

	int rStickX = 0;
	int rStickY = 0;
	Novice::GetAnalogInputRight(0, &rStickX, &rStickY);

	int mouseX = 0;
	int mouseY = 0;
	Novice::GetMousePosition(&mouseX, &mouseY);

	// クリア演出中は照準を固定
	if (!canControl) {

		mouseX = preMouseX_;
		mouseY = preMouseY_;

		rStickX = 0;
		rStickY = 0;
	}

	bool pressingLeft = canControl &&
		(keys[DIK_A] ||
			lStickX < -8000 ||
			Novice::IsPressButton(0, kPadButton2));

	bool pressingRight = canControl &&
		(keys[DIK_D] ||
			lStickX > 8000 ||
			Novice::IsPressButton(0, kPadButton3));

	// クリア時は壁ジャンプによる強制移動も解除
	if (!canControl) {
		wallJumpLockTimer_ = 0;
		wallContact_ = 0;
	}

	// -----------------------------------------
	// 1. プレイヤーの左右移動 & マップ（壁）との当たり判定
	// -----------------------------------------
	float previousX = x_;

	float moveX = 0.0f;
	if (wallJumpLockTimer_ <= 0) {
		if (pressingLeft) {
			moveX -= speed_;
		}
		if (pressingRight) {
			moveX += speed_;
		}
	} else {
		moveX = static_cast<float>(lastWallJumpDirX_) * wallJumpSpeedX_;
	}

	x_ += moveX;
	x_ = std::clamp(x_, 0.0f, 1920.0f - width_);

	float topY = y_ + 1.0f;
	float midY = y_ + height_ / 2.0f;
	float bottomY = y_ + height_ - 1.0f;

	if (moveX > 0.0f) {
		float rightX = x_ + width_;
		if (map.IsSolidWorld(rightX, topY) ||
			map.IsSolidWorld(rightX, midY) ||
			map.IsSolidWorld(rightX, bottomY)) {
			int mapX = static_cast<int>(std::floor(rightX / kMapChipSize));
			x_ = static_cast<float>(mapX * kMapChipSize) - width_;
		}
	} else if (moveX < 0.0f) {
		float leftX = x_;
		if (map.IsSolidWorld(leftX, topY) ||
			map.IsSolidWorld(leftX, midY) ||
			map.IsSolidWorld(leftX, bottomY)) {
			int mapX = static_cast<int>(std::floor(leftX / kMapChipSize));
			x_ = static_cast<float>((mapX + 1) * kMapChipSize);
		}
	}

	// 空中にいるときの壁張り付き判定（-1: 左壁, 0: なし, 1: 右壁）
	wallContact_ = 0;
	if (!isGround_) {
		const float wallCheckMargin = 2.0f;
		float checkRightX = x_ + width_ + wallCheckMargin;
		float checkLeftX = x_ - wallCheckMargin;

		bool touchRightWall =
			(checkRightX < 1920.0f) &&
			(map.IsSolidWorld(checkRightX, topY) ||
				map.IsSolidWorld(checkRightX, midY) ||
				map.IsSolidWorld(checkRightX, bottomY));

		bool touchLeftWall =
			(checkLeftX > 0.0f) &&
			(map.IsSolidWorld(checkLeftX, topY) ||
				map.IsSolidWorld(checkLeftX, midY) ||
				map.IsSolidWorld(checkLeftX, bottomY));

		if (touchRightWall && pressingRight) {
			wallContact_ = 1;
		} else if (touchLeftWall && pressingLeft) {
			wallContact_ = -1;
		}
	}

	// ジャンプ（地上ジャンプ / 壁ジャンプ）
	bool jumpTriggered = canControl &&
		((keys[DIK_SPACE] && !preKeys[DIK_SPACE]) ||
			Novice::IsTriggerButton(0, kPadButton10));
	if (jumpTriggered) {
		if (isGround_) {
			velocityY_ = jumpPower_;
			isGround_ = false;
			wallContact_ = 0;
			wallJumpLockTimer_ = 0;
			SE::Play(SE::PlayerJump);
		} else if (wallContact_ != 0) {
			int awayDir = -wallContact_;
			x_ = std::clamp(x_ + static_cast<float>(awayDir) * 4.0f, 0.0f, 1920.0f - width_);
			velocityY_ = wallJumpPowerY_;
			lastWallJumpDirX_ = awayDir;
			wallJumpLockTimer_ = wallJumpLockDuration_;
			wallContact_ = 0;
			SE::Play(SE::PlayerWallJump);
		}
	}

	// -----------------------------------------
	// 2. 重力 & 壁張り付き時の落下速度制限 & 床・天井判定
	// -----------------------------------------
	velocityY_ += gravity_;
	if (!isGround_ && wallContact_ != 0 && velocityY_ > wallSlideSpeed_) {
		velocityY_ = wallSlideSpeed_;
	}
	y_ += velocityY_;

	float leftX = x_ + 1.0f;
	float midX = x_ + width_ / 2.0f;
	float rightX = x_ + width_ - 1.0f;

	const bool wasGround = isGround_;
	const float fallSpeed = velocityY_;

	if (velocityY_ >= 0.0f) {
		float footY = y_ + height_;
		if (map.IsSolidWorld(leftX, footY) ||
			map.IsSolidWorld(midX, footY) ||
			map.IsSolidWorld(rightX, footY)) {
			int mapY = static_cast<int>(std::floor(footY / kMapChipSize));
			y_ = static_cast<float>(mapY * kMapChipSize) - height_;
			velocityY_ = 0.0f;
			isGround_ = true;

			// 空中から落ちて着地したときだけ鳴らす
			if (!wasGround && fallSpeed >= 5.0f) {
				SE::Play(SE::PlayerLand);
			}
			wallContact_ = 0;
			wallJumpLockTimer_ = 0;
		} else {
			isGround_ = false;
		}
	} else {
		float headY = y_;
		if (map.IsSolidWorld(leftX, headY) ||
			map.IsSolidWorld(midX, headY) ||
			map.IsSolidWorld(rightX, headY)) {
			int mapY = static_cast<int>(std::floor(headY / kMapChipSize));
			y_ = static_cast<float>((mapY + 1) * kMapChipSize);
			velocityY_ = 0.0f;
		}
	}

	if (y_ < 0.0f) {
		y_ = 0.0f;
		velocityY_ = 0.0f;
	}

	// -----------------------------------------
	// 3. 照準の操作
	// -----------------------------------------
	if (isMouseWarped_) {
		preMouseX_ = mouseX;
		preMouseY_ = mouseY;
		isMouseWarped_ = false;
	} else {
		int deltaMouseX = mouseX - preMouseX_;
		int deltaMouseY = mouseY - preMouseY_;

		if (deltaMouseX != 0 || deltaMouseY != 0) {
			aimX_ += static_cast<float>(deltaMouseX);
			aimY_ += static_cast<float>(deltaMouseY);
		}

		preMouseX_ = mouseX;
		preMouseY_ = mouseY;

		if (mouseX < 150 || mouseX > 1770 || mouseY < 150 || mouseY > 930) {
			HWND hwnd = GetActiveWindow();
			if (hwnd != nullptr) {
				POINT pt = { 960, 540 };
				ClientToScreen(hwnd, &pt);
				SetCursorPos(pt.x, pt.y);
				isMouseWarped_ = true;
			}
		}
	}

	if (std::abs(rStickX) > 10000) {
		aimX_ += (rStickX / 32767.0f) * aimSpeed_;
	}
	if (std::abs(rStickY) > 10000) {
		aimY_ += (rStickY / 32767.0f) * aimSpeed_;
	}

	aimX_ = std::clamp(aimX_, 0.0f, 1920.0f);
	aimY_ = std::clamp(aimY_, 0.0f, 1080.0f);

	// ==========================================
	// プレイヤーアニメーションの更新
	// ==========================================

	// プレイヤーの中心座標
	float playerCenterX = x_ + width_ / 2.0f;

	// 壁張り付き中は壁の方向を向く
	if (!isGround_ && wallContact_ != 0) {
		isFacingRight_ = (wallContact_ == 1);
	}
	// 通常時は照準の方向を向く
	else if (aimX_ > playerCenterX) {
		isFacingRight_ = true;
	} else if (aimX_ < playerCenterX) {
		isFacingRight_ = false;
	}

	// 実際の移動量
	float actualMoveX = x_ - previousX;

	// 移動しているか
	bool isMoving = std::abs(actualMoveX) > 0.01f;

	// 後退しているか
	bool isBackward =
		(isFacingRight_ && actualMoveX < -0.01f) ||
		(!isFacingRight_ && actualMoveX > 0.01f);

	// 次のアニメーション
	AnimationState nextState;

	// 空中を最優先
	if (!isGround_ && wallContact_ != 0) {
		nextState = AnimationState::Wall;
	}
	// 通常の空中状態
	else if (!isGround_) {
		nextState = AnimationState::Jump;
	} else if (isMoving && isBackward) {
		nextState = AnimationState::Back;
	} else if (isMoving) {
		nextState = AnimationState::Run;
	} else {
		nextState = AnimationState::Idle;
	}

	// 状態が切り替わった場合
	if (animationState_ != nextState) {
		animationState_ = nextState;
		animationFrame_ = 0;
		animationTimer_ = 0;
	}

	// コマ数と再生速度
	int frameCount = 1;
	int interval = 1;

	switch (animationState_) {
	case AnimationState::Idle:
		frameCount = kIdleFrames;
		interval = idleInterval_;
		break;

	case AnimationState::Run:
		frameCount = kRunFrames;
		interval = runInterval_;
		break;

	case AnimationState::Back:
		frameCount = kBackFrames;
		interval = backInterval_;
		break;

	case AnimationState::Jump:
		frameCount = kJumpFrames;
		interval = 1;
		break;

	case AnimationState::Wall:
		frameCount = 1;
		interval = 1;
		break;
	}

	// アニメーションの再生
	if (frameCount > 1) {
		animationTimer_++;

		if (animationTimer_ >= interval) {
			animationTimer_ = 0;
			animationFrame_++;

			if (animationFrame_ >= frameCount) {
				animationFrame_ = 0;
			}
		}
	} else {
		animationFrame_ = 0;
		animationTimer_ = 0;
	}

	// -----------------------------------------
	// 4. 射撃
	// -----------------------------------------
	if (shotTimer_ > 0) {
		shotTimer_--;
	}

	// 発砲演出の更新
	if (armShotTimer_ > 0) {
		armShotTimer_--;
	}

	if (canControl &&
		(Novice::IsPressMouse(0) ||
			Novice::IsPressButton(0, kPadButton9)) &&
		shotTimer_ <= 0) {

		float shoulderX, shoulderY;
		float angle;
		float centerX, centerY;
		float flipY;

		// 回転後の銃口座標を取得
		CalculateArm(
			shoulderX, shoulderY,
			angle,
			centerX, centerY,
			flipY
		);

		// 銃口が壁の内部にある場合は発射しない
		bool muzzleBlocked = map.IsSolidWorld(centerX, centerY);

		// 銃身の角度に合わせた発射方向
		float directionX = cosf(angle);
		float directionY = sinf(angle);

		float length = sqrtf(
			directionX * directionX +
			directionY * directionY
		);

		if (length > 0.0f && !muzzleBlocked) {
			directionX /= length;
			directionY /= length;

			for (int i = 0; i < kMaxBullets; i++) {
				if (bullets_[i].isActive) {
					continue;
				}

				Bullet& bullet = bullets_[i];

				bullet.segmentCount = 0;
				bullet.timer = beamDuration_;
				bullet.isActive = true;
				bullet.isNewShot = true;

				// 銃口周辺に煙を生成
				SmokeEffect::SpawnShot(
					centerX,
					centerY,
					directionX,
					directionY
				);

				float currentX = centerX;
				float currentY = centerY;

				float remainingRange = beamRange_;
				int reflectionCount = 0;

				while (bullet.segmentCount < Bullet::kMaxReflections + 1) {
					BeamSegment& segment = bullet.segments[bullet.segmentCount];

					segment.startX = currentX;
					segment.startY = currentY;
					segment.endX = currentX;
					segment.endY = currentY;

					bool hitWall = false;
					bool hitEnemy = false;
					bool hitScreenEdge = false;

					int hitEnemyIndex = -1;
					float traveled = 0.0f;

					while (traveled < remainingRange) {
						float step = 2.0f;
						if (step > remainingRange - traveled) {
							step = remainingRange - traveled;
						}

						float nextX = currentX + directionX * step;
						float nextY = currentY + directionY * step;

						if (nextX < 0.0f || nextX >= 1920.0f ||
							nextY < 0.0f || nextY >= 1080.0f) {
							hitScreenEdge = true;
							break;
						}

						if (map.IsSolidWorld(nextX, nextY)) {

							// 壁との接触地点に火花を生成
							HitEffect::Spawn(
								(currentX + nextX) / 2.0f,
								(currentY + nextY) / 2.0f
							);

							hitWall = true;
							break;
						}

						for (int enemyIndex = 0; enemyIndex < enemyCount; enemyIndex++) {
							if (enemies[enemyIndex].ContainsPoint(nextX, nextY)) {
								hitEnemy = true;
								hitEnemyIndex = enemyIndex;
								break;
							}
						}

						if (hitEnemy) {
							break;
						}

						currentX = nextX;
						currentY = nextY;
						traveled += step;

						segment.endX = currentX;
						segment.endY = currentY;
					}

					bullet.segmentCount++;
					remainingRange = beamRange_;

					if (hitScreenEdge || (!hitWall && !hitEnemy)) {
						break;
					}

					if (reflectionCount >= maxReflections_) {
						break;
					}

					bool hitX = map.IsSolidWorld(
						currentX + directionX * 2.0f,
						currentY
					);

					bool hitY = map.IsSolidWorld(
						currentX,
						currentY + directionY * 2.0f
					);

					if (hitEnemyIndex >= 0) {
						if (enemies[hitEnemyIndex].ContainsPoint(
							currentX + directionX * 2.0f,
							currentY
						)) {
							hitX = true;
						}

						if (enemies[hitEnemyIndex].ContainsPoint(
							currentX,
							currentY + directionY * 2.0f
						)) {
							hitY = true;
						}
					}

					if (hitX) {
						directionX *= -1.0f;
					}

					if (hitY) {
						directionY *= -1.0f;
					}

					if (!hitX && !hitY) {
						directionX *= -1.0f;
						directionY *= -1.0f;
					}

					reflectionCount++;
				}

				// 発砲演出を開始
				armShotTimer_ = armShotDuration_;
				SE::Play(SE::PlayerShot);

				shotTimer_ = shotInterval_;
				break;
				break;
			}
		}
	}

	// -----------------------------------------
	// 5. ビームの更新
	// -----------------------------------------
	for (int i = 0; i < kMaxBullets; i++) {
		if (!bullets_[i].isActive) {
			continue;
		}

		bullets_[i].timer--;
		if (bullets_[i].timer <= 0) {
			bullets_[i].isActive = false;
		}
	}
}

// 肩・腕の角度・銃口の座標を計算
void Player::CalculateArm(
	float& shoulderX,
	float& shoulderY,
	float& angle,
	float& muzzleX,
	float& muzzleY,
	float& flipY
) const {

	// 本体画像の拡大縮小率
	float scaleX = spriteWidth_ / kSpriteSize;
	float scaleY = spriteHeight_ / kSpriteSize;

	// 本体画像の左上座標
	float bodyX = x_ + width_ / 2.0f
		- spriteWidth_ / 2.0f;

	float bodyY = y_ + height_ - spriteHeight_;

	// 壁張り付き時の位置補正
	if (animationState_ == AnimationState::Wall) {

		if (wallContact_ == 1) {
			bodyX = x_ + width_ - spriteWidth_;
		} else if (wallContact_ == -1) {
			bodyX = x_;
		}
	}

	// 通常時の肩の位置
	float localShoulderX = bodyShoulderX_;
	float localShoulderY = bodyShoulderY_;

	// 壁張り付き時
	if (animationState_ == AnimationState::Wall) {
		localShoulderX = wallShoulderX_;
		localShoulderY = wallShoulderY_;
	}

	// ジャンプ時
	else if (animationState_ == AnimationState::Jump) {
		localShoulderX = jumpShoulderX_;
		localShoulderY = jumpShoulderY_;
	}

	// 肩のワールド座標
	shoulderX = bodyX +
		(isFacingRight_
			? localShoulderX
			: kSpriteSize - localShoulderX) * scaleX;

	shoulderY = bodyY + localShoulderY * scaleY;

	// 肩から照準への方向
	float dx = aimX_ - shoulderX;
	float dy = aimY_ - shoulderY;

	float targetAngle = atan2f(dy, dx);

	// 銃が逆さまにならないように反転
	flipY = (dx >= 0.0f) ? 1.0f : -1.0f;

	// 肩から銃口までの相対座標
	float localX =
		(armMuzzleX_ - armPivotX_) * scaleX;

	float localY =
		(armMuzzleY_ - armPivotY_) * scaleY * flipY;

	// 肩から照準までの距離
	float distance = sqrtf(dx * dx + dy * dy);

	// 銃身と肩の高さの差を補正
	float correction = 0.0f;

	if (distance > 0.001f) {
		correction = asinf(
			std::clamp(localY / distance, -1.0f, 1.0f)
		);
	}

	// 銃身の延長線が照準の中心を通る角度
	angle = targetAngle - correction;

	// 回転後の銃口座標
	muzzleX = shoulderX
		+ localX * cosf(angle)
		- localY * sinf(angle);

	muzzleY = shoulderY
		+ localX * sinf(angle)
		+ localY * cosf(angle);
}

// 腕の描画
void Player::DrawArm() {

	float shoulderX, shoulderY;
	float angle;
	float muzzleX, muzzleY;
	float flipY;

	CalculateArm(
		shoulderX, shoulderY,
		angle,
		muzzleX, muzzleY,
		flipY
	);

	float scaleX = spriteWidth_ / kSpriteSize;
	float scaleY = spriteHeight_ / kSpriteSize;

	// 回転前の画像の四隅
	float localX[4] = {
		-armPivotX_,
		kArmWidth - armPivotX_,
		-armPivotX_,
		kArmWidth - armPivotX_
	};

	float localY[4] = {
		-armPivotY_,
		-armPivotY_,
		kArmHeight - armPivotY_,
		kArmHeight - armPivotY_
	};

	int worldX[4];
	int worldY[4];

	float cosAngle = cosf(angle);
	float sinAngle = sinf(angle);

	// 肩を中心に四隅を回転
	for (int i = 0; i < 4; i++) {

		float px = localX[i] * scaleX;
		float py = localY[i] * scaleY * flipY;

		worldX[i] = static_cast<int>(
			shoulderX + px * cosAngle - py * sinAngle
			);

		worldY[i] = static_cast<int>(
			shoulderY + px * sinAngle + py * cosAngle
			);
	}

	// 発砲中はマズルフラッシュ付きの画像にする
	int texture = armTexture_;

	if (armShotTimer_ > 0) {
		texture = armShotTexture_;
	}

	ScreenShake::DrawQuad(
		worldX[0], worldY[0],
		worldX[1], worldY[1],
		worldX[2], worldY[2],
		worldX[3], worldY[3],
		0, 0,
		kArmWidth, kArmHeight,
		texture,
		WHITE
	);
}

// 描画
void Player::Draw() {

	if (isDead_ && DeathSlow::CanDown()) {

		int texture = isDown_
			? downTexture2_
			: downTexture1_;

		int left = static_cast<int>(
			x_ + width_ / 2.0f - spriteWidth_ / 2.0f
			);

		int right = left + static_cast<int>(spriteWidth_);

		int top = static_cast<int>(
			y_ + height_ - spriteHeight_
			);

		int bottom = top + static_cast<int>(spriteHeight_);

		// 死亡時の向きを維持
		if (!isFacingRight_) {
			std::swap(left, right);
		}

		ScreenShake::DrawQuad(
			left, top,
			right, top,
			left, bottom,
			right, bottom,

			0, 0,
			256, 256,

			texture,
			WHITE
		);

		// クリア演出中はHPバーを非表示
		if (!ClearEffect::HideUI()) {

			hpBar_.Draw(200, 40);
		}

		return;
	}

	// プレイヤー本体の描画
	int texture = idleTexture_;

	// 画像の切り出し位置
	int srcX = animationFrame_ * kSpriteSize;

	// 左右反転
	bool flipX = !isFacingRight_;

	// アニメーション画像の切り替え
	switch (animationState_) {
	case AnimationState::Idle:
		texture = idleTexture_;
		break;

	case AnimationState::Run:
		texture = runTexture_;
		break;

	case AnimationState::Back:
		texture = backTexture_;
		flipX = !isFacingRight_;
		break;

	case AnimationState::Jump:
		texture = jumpTexture_;
		srcX = 0;
		break;

	case AnimationState::Wall:
		texture = wallTexture_;
		srcX = 0;
		break;
	}

	// 描画座標
	int drawX = static_cast<int>(
		x_ + width_ / 2.0f - spriteWidth_ / 2.0f
		);

	// 壁張り付き時の描画位置補正
	if (animationState_ == AnimationState::Wall) {

		if (wallContact_ == 1) {
			// 右壁に画像の右端を合わせる
			drawX = static_cast<int>(
				x_ + width_ - spriteWidth_
				);
		} else if (wallContact_ == -1) {
			// 左壁に画像の左端を合わせる
			drawX = static_cast<int>(x_);
		}
	}

	int drawY = static_cast<int>(
		y_ + height_ - spriteHeight_
		);

	// 画像の四隅
	int left = drawX;
	int right = drawX + static_cast<int>(spriteWidth_);

	int top = drawY;
	int bottom = drawY + static_cast<int>(spriteHeight_);

	// 左右反転
	if (flipX) {
		std::swap(left, right);
	}

	// 無敵時間中は点滅
	if (invincibleTimer_ == 0 ||
		invincibleTimer_ % 10 < 5) {

		// 奥側の腕を先に描画
		DrawArm();

		// プレイヤー本体を描画
		ScreenShake::DrawQuad(
			left, top,
			right, top,
			left, bottom,
			right, bottom,
			srcX, 0,
			kSpriteSize, kSpriteSize,
			texture,
			WHITE
		);
	}

	for (int i = 0; i < kMaxBullets; i++) {
		if (!bullets_[i].isActive) {
			continue;
		}

		Bullet& bullet = bullets_[i];
		float t = static_cast<float>(bullet.timer) / beamDuration_;

		// 時間経過で透明度を下げる
		unsigned int alpha = static_cast<unsigned int>(
			255.0f * std::clamp(t, 0.0f, 1.0f)
			);

		unsigned int beamColor = 0xFFFFFF00 | alpha;

		float width = beamWidth_ * t;

		for (int j = 0; j < bullet.segmentCount; j++) {
			BeamSegment& segment = bullet.segments[j];

			float dx = segment.endX - segment.startX;
			float dy = segment.endY - segment.startY;
			float length = sqrtf(dx * dx + dy * dy);

			if (length <= 0.0f) {
				continue;
			}

			float normalX = -dy / length;
			float normalY = dx / length;
			float halfWidth = width / 2.0f;

			int leftTopX = static_cast<int>(segment.startX + normalX * halfWidth);
			int leftTopY = static_cast<int>(segment.startY + normalY * halfWidth);
			int rightTopX = static_cast<int>(segment.endX + normalX * halfWidth);
			int rightTopY = static_cast<int>(segment.endY + normalY * halfWidth);
			int leftBottomX = static_cast<int>(segment.startX - normalX * halfWidth);
			int leftBottomY = static_cast<int>(segment.startY - normalY * halfWidth);
			int rightBottomX = static_cast<int>(segment.endX - normalX * halfWidth);
			int rightBottomY = static_cast<int>(segment.endY - normalY * halfWidth);

			ScreenShake::DrawQuad(
				leftTopX, leftTopY,
				rightTopX, rightTopY,
				leftBottomX, leftBottomY,
				rightBottomX, rightBottomY,
				kBeamTextureWidth / 2 - 32, 0,
				64,
				kBeamTextureHeight,
				beamTexture_,
				beamColor
			);
		}
	}

	// プレイヤーHPバー
	hpBar_.Draw(200, 40);
}

// マウスポインターの描画
void Player::DrawMousePointer() {

	// クリア演出中はマウスポインターを非表示
	if (ClearEffect::HideUI()) {
		return;
	}

	Novice::DrawSprite(
		static_cast<int>(aimX_) - 38,
		static_cast<int>(aimY_) - 38,
		mousePointerTexture_,
		1.0f, 1.0f,
		0.0f,
		WHITE
	);
}