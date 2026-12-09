#include "screen.h"
#include <Novice.h>
#include "ScreenShake.h"

namespace {
	constexpr int kScreenWidth = 1920;
	constexpr int kScreenHeight = 1080;

	// 画像が設定されていない場合に表示する仮画面
	void DrawTemporaryScreen(const char* title, unsigned int backgroundColor) {
		Novice::DrawBox(0, 0, kScreenWidth, kScreenHeight, 0.0f, backgroundColor, kFillModeSolid);
		Novice::ScreenPrintf(kScreenWidth / 2 - 180, kScreenHeight / 2 - 30, "%s", title);
		Novice::ScreenPrintf(kScreenWidth / 2 - 220, kScreenHeight / 2 + 30, "SPACE / ENTER : DECIDE");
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
	}
}

int GameScreen::GetInputWait() const {
	return 30;
}

void GameScreen::Update(const char* keys, const char* preKeys) {

	if (type_ == Type::Title) {
		UpdateTitle(keys, preKeys);
	}

	if (timer_ < GetInputWait()) {
		++timer_;
		return;
	}

	if ((keys[DIK_SPACE] != 0 && preKeys[DIK_SPACE] == 0) ||
		(keys[DIK_RETURN] != 0 && preKeys[DIK_RETURN] == 0)) {
		isDecided_ = true;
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

		selectedMenu_ = 0;
	}

	if ((keys[DIK_DOWN] && !preKeys[DIK_DOWN]) ||
		(keys[DIK_S] && !preKeys[DIK_S])) {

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
		}
		else {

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

	if (texture != -1) {
		// 1920x1080の画像を画面左上から等倍で表示
		Novice::DrawSprite(0, 0, texture, 1.0f, 1.0f,0.0f, 0xFFFFFFFF);
	} else {
		DrawTemporaryScreen(temporaryTitle, backgroundColor);
	}
}

void GameScreen::DrawTitle() const {

	// ----------------------------
	// 背景アニメーション
	// ----------------------------

	// 使用するスプライトシート
	int textureIndex =
		titleAnimationFrame_ / kTitleFrames;

	// シート内のコマ番号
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