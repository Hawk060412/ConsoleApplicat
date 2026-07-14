#pragma once

#include "player.h"
#include "EnemyFactory.h"

class Gamemanager {
public:
	enum class Scene {
		Title,
		Playing,
		GameOver,
		GameClear,
		Exit
	};

	// シングルトン取得
	static Gamemanager& Instance();

	// 初期化
	void Initialize();

	// メインループ（ブロッキング）
	void RunLoop();

	// 既存互換メソッド
	void StartGame();
	void EndGame();
	void PauseGame();
	void ResumeGame();

	Scene GetScene() const;

	// コピー禁止
	Gamemanager(const Gamemanager&) = delete;
	Gamemanager& operator=(const Gamemanager&) = delete;

private:
	Gamemanager();
	~Gamemanager();

	void ChangeScene(Scene newScene);
	void ShowTitle();
	void ShowPlayingHeader();
	void ShowGameOver();
	void ShowGameClear();

	// 実際の戦闘処理（Playing シーンで呼ぶ）
	void RunBattle();

	Scene currentScene_;
	bool initialized_;
	bool running_;
};