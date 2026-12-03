#pragma once

// タイトル・ゲームクリア・ゲームオーバー画面
class GameScreen {
public:
	enum class Type {
		Title,
		GameClear,
		GameOver
	};

	// 画面画像を読み込む。

	void LoadResources(
		const char* titlePath = "",
		const char* gameClearPath = "",
		const char* gameOverPath = ""
	);

	// 表示する画面を切り替える
	void Start(Type type);

	// 更新
	void Update(const char* keys, const char* preKeys);

	// 描画
	void Draw() const;

	// 決定ボタンが押されたか
	bool IsDecided() const { return isDecided_; }

private:
	int GetInputWait() const;

	Type type_ = Type::Title;
	int timer_ = 0;
	bool isDecided_ = false;

	int titleTexture_ = -1;
	int gameClearTexture_ = -1;
	int gameOverTexture_ = -1;
};
