#include "screen.h"
#include <Novice.h>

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
}


void GameScreen::Start(Type type) {
	type_ = type;
	timer_ = 0;
	isDecided_ = false;
}

int GameScreen::GetInputWait() const {
	return 30;
}

void GameScreen::Update(const char* keys, const char* preKeys) {
	if (timer_ < GetInputWait()) {
		++timer_;
		return;
	}

	if ((keys[DIK_SPACE] != 0 && preKeys[DIK_SPACE] == 0) ||
		(keys[DIK_RETURN] != 0 && preKeys[DIK_RETURN] == 0)) {
		isDecided_ = true;
	}
}

void GameScreen::Draw() const {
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