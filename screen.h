#pragma once

// タイトル・ゲームクリア・ゲームオーバー画面
class GameScreen {
public:
	enum class Type {
		Title,
		GameClear,
		GameOver
	};

	enum class ResultChoice {
		Retry,
		BackToTitle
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

	// タイトル画面で「終了」が選択されているか
	bool IsExitSelected() const {
		return selectedMenu_ == 1;
	}

	// ゲームクリア・ゲームオーバー画面で選択された項目を取得
	ResultChoice GetResultChoice() const {
		return selectedResultMenu_ == 0 ? ResultChoice::Retry : ResultChoice::BackToTitle;
	}

private:
	int GetInputWait() const;

	Type type_ = Type::Title;
	int timer_ = 0;
	bool isDecided_ = false;

	int titleTexture_ = -1;
	int gameClearTexture_ = -1;
	int gameOverTexture_ = -1;

	// タイトル画面の画像
	int titleTextures_[2] = { -1, -1 };

	// メニュー画像
	int titleMenuTextures_[2] = { -1, -1 };

	// タイトルアニメーション
	int titleAnimationTimer_ = 0;
	int titleAnimationFrame_ = 0;

	// アニメーション設定
	static constexpr int kTitleFrames = 5;
	static constexpr int kTitleInterval = 6;

	static constexpr int kTitleFrameWidth = 1920;
	static constexpr int kTitleFrameHeight = 1080;

	// タイトル選択中のメニュー（0：スタート / 1：終了）
	int selectedMenu_ = 0;

	// リザルト選択中のメニュー（0：リトライ / 1：タイトルに戻る）
	int selectedResultMenu_ = 0;

	// メニューの座標
	float menuX_[2] = { 0.0f, 0.0f };

	// メニューの透明度
	float menuAlpha_[2] = { 1.0f, 0.4f };

	// メニューの描画サイズ
	static constexpr int kMenuWidth = 448;
	static constexpr int kMenuHeight = 192;

	// メニューの移動速度
	static constexpr float kMenuMoveSpeed = 0.15f;

	void UpdateTitle(const char* keys, const char* preKeys);
	void UpdateResult(const char* keys, const char* preKeys);

	void DrawTitle() const;
	void DrawResult(int texture, const char* temporaryTitle, unsigned int backgroundColor) const;
};