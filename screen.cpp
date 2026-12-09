#include "screen.h"
#include <Novice.h>
#include "ScreenShake.h"
#include "SoundEffect.h"
#include <algorithm>
#include <cmath>

namespace {
	constexpr int kScreenWidth = 1920;
	constexpr int kScreenHeight = 1080;

	// 画像が設定されていない場合に表示する仮背景
	void DrawTemporaryBackground(const char* title, unsigned int backgroundColor) {
		Novice::DrawBox(0, 0, kScreenWidth, kScreenHeight, 0.0f, backgroundColor, kFillModeSolid);
		Novice::ScreenPrintf(kScreenWidth / 2 - 120, 260, "%s", title);
	}
}

void GameScreen::LoadResources(const char* titlePath, const char* gameClearPath, const char* gameOverPath) {
	if (titlePath != nullptr && titlePath[0] != '\0') {
		titleTexture_ = Novice::LoadTexture(titlePath);
	}
	if (gameClearPath != nullptr && gameClearPath[0] != '\0') {
		gameClearTexture_ = Novice::LoadTexture(gameClearPath);
	}
	if (gameOverPath != nullptr && gameOverPath[0] != '\0') {
		gameOverTexture_ = Novice::LoadTexture(gameOverPath);
	}

	// タイトルアニメーション
	titleTextures_[0] = Novice::LoadTexture(
		"./NoviceResources/Resources/Title1.png"
	);

	titleTextures_[1] = Novice::LoadTexture(
		"./NoviceResources/Resources/Title2.png"
	);

	// スタート
	titleMenuTextures_[0] = Novice::LoadTexture(
		"./NoviceResources/Resources/TitleStart.png"
	);

	// 終了
	titleMenuTextures_[1] = Novice::LoadTexture(
		"./NoviceResources/Resources/TitleExit.png"
	);

	// ゲームオーバーの文字
	gameOverTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/GameOver.png"
	);

	// ゲームクリアの文字
	gameClearTexture_ = Novice::LoadTexture(
		"./NoviceResources/Resources/GameClear.png"
	);

	// 再挑戦
	resultMenuTextures_[0] = Novice::LoadTexture(
		"./NoviceResources/Resources/ResultRetry.png"
	);

	// タイトルへ戻る
	resultMenuTextures_[1] = Novice::LoadTexture(
		"./NoviceResources/Resources/ResultTitle.png"
	);
}

void GameScreen::Start(Type type) {
	type_ = type;
	timer_ = 0;
	isDecided_ = false;

	if (type_ == Type::Title) {
		// アニメーションの初期化
		titleAnimationTimer_ = 0;
		titleAnimationFrame_ = 0;

		// スタートを初期選択
		selectedMenu_ = 0;

		// スタートは全体表示
		menuX_[0] = 1920.0f - kMenuWidth;

		// 終了は半分だけ表示
		menuX_[1] = 1920.0f - kMenuWidth / 2.0f;

		menuAlpha_[0] = 1.0f;
		menuAlpha_[1] = 0.4f;
	} else if (type_ == Type::GameClear || type_ == Type::GameOver) {
		// リトライを初期選択
		selectedResultMenu_ = 0;
	}
}

int GameScreen::GetInputWait() const {
	return 30;
}

void GameScreen::Update(const char* keys, const char* preKeys) {
	if (type_ == Type::Title) {
		UpdateTitle(keys, preKeys);
	} else if (type_ == Type::GameClear || type_ == Type::GameOver) {
		UpdateResult(keys, preKeys);
	}

	if (timer_ < GetInputWait()) {
		++timer_;
		return;
	}

	if ((keys[DIK_SPACE] != 0 && preKeys[DIK_SPACE] == 0) ||
		(keys[DIK_RETURN] != 0 && preKeys[DIK_RETURN] == 0)) {
		isDecided_ = true;
		SE::Play(SE::MenuDecide);
	}
}

void GameScreen::UpdateTitle(
	const char* keys,
	const char* preKeys
) {
	// ----------------------------
	// タイトルアニメーション
	// ----------------------------
	titleAnimationTimer_++;

	if (titleAnimationTimer_ >= kTitleInterval) {
		titleAnimationTimer_ = 0;
		titleAnimationFrame_++;

		// 2枚分のアニメーションをループ
		if (titleAnimationFrame_ >= kTitleFrames * 2) {
			titleAnimationFrame_ = 0;
		}
	}

	// ----------------------------
	// メニューの選択
	// ----------------------------
	if ((keys[DIK_UP] && !preKeys[DIK_UP]) ||
		(keys[DIK_W] && !preKeys[DIK_W])) {
		if (selectedMenu_ != 0) { SE::Play(SE::MenuSelect); }
		selectedMenu_ = 0;
	}

	if ((keys[DIK_DOWN] && !preKeys[DIK_DOWN]) ||
		(keys[DIK_S] && !preKeys[DIK_S])) {
		if (selectedMenu_ != 1) { SE::Play(SE::MenuSelect); }
		selectedMenu_ = 1;
	}

	// ----------------------------
	// メニューの移動と透明度
	// ----------------------------
	for (int i = 0; i < 2; i++) {
		float targetX;
		float targetAlpha;

		if (i == selectedMenu_) {
			// 選択中
			targetX = 1920.0f - kMenuWidth;
			targetAlpha = 1.0f;
		} else {
			// 未選択
			targetX = 1920.0f - kMenuWidth / 2.0f;
			targetAlpha = 0.4f;
		}

		// 滑らかに移動
		menuX_[i] +=
			(targetX - menuX_[i]) * kMenuMoveSpeed;

		// 滑らかに透明度を変更
		menuAlpha_[i] +=
			(targetAlpha - menuAlpha_[i]) * kMenuMoveSpeed;
	}
}

void GameScreen::UpdateResult(const char* keys, const char* preKeys) {
	if ((keys[DIK_UP] && !preKeys[DIK_UP]) ||
		(keys[DIK_W] && !preKeys[DIK_W])) {
		if (selectedResultMenu_ != 0) { SE::Play(SE::MenuSelect); }
		selectedResultMenu_ = 0;
	}

	if ((keys[DIK_DOWN] && !preKeys[DIK_DOWN]) ||
		(keys[DIK_S] && !preKeys[DIK_S])) {
		if (selectedResultMenu_ != 1) { SE::Play(SE::MenuSelect); }
		selectedResultMenu_ = 1;
	}
}

void GameScreen::Draw() const {
	// タイトル専用の描画
	if (type_ == Type::Title) {
		DrawTitle();
		return;
	}

	int texture = -1;
	const char* temporaryTitle = "TITLE";
	unsigned int backgroundColor = 0x202040FF;

	switch (type_) {
	case Type::Title:
		texture = titleTexture_;
		temporaryTitle = "TITLE";
		backgroundColor = 0x202040FF;
		break;
	case Type::GameClear:
		texture = gameClearTexture_;
		temporaryTitle = "GAME CLEAR";
		backgroundColor = 0x204020FF;
		break;
	case Type::GameOver:
		texture = gameOverTexture_;
		temporaryTitle = "GAME OVER";
		backgroundColor = 0x402020FF;
		break;
	}

	DrawResult(texture, temporaryTitle, backgroundColor);
}

void GameScreen::DrawTitle() const {
	// ----------------------------
	// 背景アニメーション
	// ----------------------------
	int textureIndex =
		titleAnimationFrame_ / kTitleFrames;

	int frame =
		titleAnimationFrame_ % kTitleFrames;

	Novice::DrawQuad(
		0, 0,
		1920, 0,
		0, 1080,
		1920, 1080,

		frame * kTitleFrameWidth,
		0,

		kTitleFrameWidth,
		kTitleFrameHeight,

		titleTextures_[textureIndex],
		0xFFFFFFFF
	);

	// ----------------------------
	// メニューの描画
	// ----------------------------
	for (int i = 0; i < 2; i++) {
		int x = static_cast<int>(menuX_[i]);
		int y = 640 + i * 210;

		unsigned int color =
			0xFFFFFF00 |
			static_cast<unsigned int>(
				menuAlpha_[i] * 255.0f
				);

		Novice::DrawSprite(
			x,
			y,
			titleMenuTextures_[i],
			1.0f,
			1.0f,
			0.0f,
			color
		);
	}
}

void GameScreen::DrawResult(int texture, const char* temporaryTitle, unsigned int backgroundColor) const {
	if (texture != -1) {
		Novice::DrawSprite(0, 0, texture, 1.0f, 1.0f, 0.0f, 0xFFFFFFFF);
	} else {
		DrawTemporaryBackground(temporaryTitle, backgroundColor);
	}

	const char* labels[2] = {
		"RETRY",
		"BACK TO TITLE"
	};

	const int boxWidth = 460;
	const int boxHeight = 84;
	const int boxX = kScreenWidth / 2 - boxWidth / 2;
	const int startY = 520;
	const int spacingY = 120;

	for (int i = 0; i < 2; ++i) {
		bool isSelected = (selectedResultMenu_ == i);
		int y = startY + i * spacingY;

		unsigned int boxColor = isSelected ? 0xFFFFFFFF : 0x202020CC;
		unsigned int borderColor = isSelected ? 0xFFE040FF : 0x888888FF;

		Novice::DrawBox(boxX, y, boxWidth, boxHeight, 0.0f, boxColor, kFillModeSolid);
		Novice::DrawBox(boxX, y, boxWidth, boxHeight, 0.0f, borderColor, kFillModeWireFrame);

		Novice::ScreenPrintf(
			boxX + 40,
			y + 32,
			"%s %s",
			isSelected ? ">" : " ",
			labels[i]
		);
	}

	Novice::ScreenPrintf(kScreenWidth / 2 - 220, 800, "W/S or UP/DOWN : SELECT   SPACE/ENTER : DECIDE");
}

// ==========================================
// ゲームオーバー演出の初期化
// ==========================================
void GameScreen::StartGameOver() {

	type_ = Type::GameOver;

	// 経過時間のリセット
	gameOverTimer_ = 0;

	// 黒背景と文字を透明にする
	gameOverAlpha_ = 0.0f;
	gameOverTextAlpha_ = 0.0f;

	// 再挑戦を初期選択
	selectedResultMenu_ = 0;

	// 決定状態をリセット
	isDecided_ = false;

	// 選択肢を画面右外に配置
	for (int i = 0; i < 2; i++) {

		resultMenuX_[i] = 1920.0f;
		resultMenuAlpha_[i] = 0.0f;
	}

	// カメラを通常状態に戻す
	ScreenShake::ResetCamera();
}

// ==========================================
// ゲームオーバー演出の更新
// ==========================================
void GameScreen::UpdateGameOver(
	const char* keys,
	const char* preKeys,
	float playerX,
	float playerY
) {

	gameOverTimer_++;

	// =================================
	// カメラのズーム
	// =================================

	float t = std::clamp(
		static_cast<float>(gameOverTimer_) / kZoomFrames,
		0.0f,
		1.0f
	);

	// EaseOutCubic
	float ease = 1.0f - powf(1.0f - t, 3.0f);

	// ズーム倍率
	float zoom =
		1.0f + (kGameOverZoom - 1.0f) * ease;

	// プレイヤーの位置へカメラを移動
	float cameraX =
		960.0f + (playerX - 960.0f) * ease;

	float cameraY =
		540.0f + (playerY - 540.0f) * ease;

	// 画面外が映らないように制限
	float halfWidth = 960.0f / zoom;
	float halfHeight = 540.0f / zoom;

	cameraX = std::clamp(
		cameraX,
		halfWidth,
		1920.0f - halfWidth
	);

	cameraY = std::clamp(
		cameraY,
		halfHeight,
		1080.0f - halfHeight
	);

	ScreenShake::SetCamera(
		cameraX,
		cameraY,
		zoom
	);

	// =================================
	// 黒背景のフェードイン
	// =================================

	gameOverAlpha_ = ease * 0.6f;

	// =================================
	// GAME OVERのフェードイン
	// =================================

	if (gameOverTimer_ >= kTextStart) {

		gameOverTextAlpha_ = std::clamp(
			gameOverTextAlpha_ + 0.025f,
			0.0f,
			1.0f
		);
	}

	// =================================
	// 選択肢の更新
	// =================================

	if (gameOverTimer_ >= kMenuStart) {

		// 上下キーで選択
		UpdateResult(keys, preKeys);

		for (int i = 0; i < 2; i++) {

			float targetX;
			float targetAlpha;

			if (selectedResultMenu_ == i) {

				// 選択中
				targetX = 1920.0f - kMenuWidth;
				targetAlpha = 1.0f;
			}
			else {

				// 非選択中
				targetX = 1920.0f - kMenuWidth / 2.0f;
				targetAlpha = 0.4f;
			}

			// スライド移動
			resultMenuX_[i] +=
				(targetX - resultMenuX_[i]) * 0.12f;

			// 透明度の変化
			resultMenuAlpha_[i] +=
				(targetAlpha - resultMenuAlpha_[i]) * 0.12f;
		}

		// 選択肢が出現してから決定可能にする
		if (gameOverTimer_ >= kMenuStart + 30) {

			if ((keys[DIK_SPACE] && !preKeys[DIK_SPACE]) ||
				(keys[DIK_RETURN] && !preKeys[DIK_RETURN])) {

				isDecided_ = true;
			}
		}
	}
}

// ==========================================
// ゲームオーバー演出の描画
// ==========================================
void GameScreen::DrawGameOver() const {

	// =================================
	// 半透明の黒背景
	// =================================

	unsigned int blackAlpha =
		static_cast<unsigned int>(
			gameOverAlpha_ * 255.0f
			);

	Novice::DrawBox(
		0, 0,
		1920, 1080,
		0.0f,
		blackAlpha,
		kFillModeSolid
	);

	// =================================
	// GAME OVERの文字
	// =================================

	if (gameOverTimer_ >= kTextStart) {

		unsigned int color =
			0xFFFFFF00 |
			static_cast<unsigned int>(
				gameOverTextAlpha_ * 255.0f
				);

		Novice::DrawSprite(
			100,
			180,
			gameOverTexture_,
			1.0f,
			1.0f,
			0.0f,
			color
		);
	}

	// =================================
	// 再挑戦・タイトルの選択肢
	// =================================

	if (gameOverTimer_ >= kMenuStart) {

		for (int i = 0; i < 2; i++) {

			unsigned int color =
				0xFFFFFF00 |
				static_cast<unsigned int>(
					resultMenuAlpha_[i] * 255.0f
					);

			Novice::DrawSprite(
				static_cast<int>(resultMenuX_[i]),
				640 + i * 210,
				resultMenuTextures_[i],
				1.0f,
				1.0f,
				0.0f,
				color
			);
		}
	}
}

// ==========================================
// ゲームクリア演出の初期化
// ==========================================
void GameScreen::StartGameClear() {

	// ゲームオーバーと共通の初期化処理
	StartGameOver();

	// 画面の種類だけ変更
	type_ = Type::GameClear;
}

// ==========================================
// ゲームクリア演出の更新
// ==========================================
void GameScreen::UpdateGameClear(
	const char* keys,
	const char* preKeys,
	float playerX,
	float playerY
) {

	// ズーム・フェード・選択肢の更新を再利用
	UpdateGameOver(
		keys,
		preKeys,
		playerX,
		playerY
	);

	// クリア時は背景を少し明るくする
	gameOverAlpha_ *= 0.5f;
}

// ==========================================
// ゲームクリア画面の描画
// ==========================================
void GameScreen::DrawGameClear() const {

	// =================================
	// 半透明の黒背景
	// =================================

	unsigned int blackAlpha =
		static_cast<unsigned int>(
			gameOverAlpha_ * 255.0f
			);

	Novice::DrawBox(
		0, 0,
		1920, 1080,
		0.0f,
		blackAlpha,
		kFillModeSolid
	);

	// =================================
	// GAME CLEARの文字
	// =================================

	if (gameOverTimer_ >= kTextStart) {

		unsigned int color =
			0xFFFFFF00u |
			static_cast<unsigned int>(
				gameOverTextAlpha_ * 255.0f
				);

		// 画像の横幅
		constexpr int kClearWidth = 1216;

		// 画面中央に配置
		int clearX = (1920 - kClearWidth) / 2;

		Novice::DrawSprite(
			clearX,
			100,
			gameClearTexture_,
			1.0f,
			1.0f,
			0.0f,
			color
		);
	}

	// =================================
	// 再挑戦・タイトルの選択肢
	// =================================

	if (gameOverTimer_ >= kMenuStart) {

		for (int i = 0; i < 2; i++) {

			unsigned int color =
				0xFFFFFF00u |
				static_cast<unsigned int>(
					resultMenuAlpha_[i] * 255.0f
					);

			Novice::DrawSprite(
				static_cast<int>(resultMenuX_[i]),
				640 + i * 210,
				resultMenuTextures_[i],
				1.0f,
				1.0f,
				0.0f,
				color
			);
		}
	}
}