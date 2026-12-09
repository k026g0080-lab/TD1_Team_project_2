#include "screen.h"
#include <Novice.h>
#include "ScreenShake.h"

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
	else if (type_ == Type::GameClear || type_ == Type::GameOver) {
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
	}
	else if (type_ == Type::GameClear || type_ == Type::GameOver) {
		UpdateResult(keys, preKeys);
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

void GameScreen::UpdateResult(const char* keys, const char* preKeys) {
	if ((keys[DIK_UP] && !preKeys[DIK_UP]) ||
		(keys[DIK_W] && !preKeys[DIK_W])) {
		selectedResultMenu_ = 0;
	}

	if ((keys[DIK_DOWN] && !preKeys[DIK_DOWN]) ||
		(keys[DIK_S] && !preKeys[DIK_S])) {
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
	}
	else {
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