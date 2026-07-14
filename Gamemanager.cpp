#include "Gamemanager.h"
#include <iostream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <conio.h> // Windows の即時キー取得 (_getch)
#include "Enemy.h"

Gamemanager& Gamemanager::Instance() {
	static Gamemanager instance;
	return instance;
}

Gamemanager::Gamemanager()
	: currentScene_(Scene::Title)
	, initialized_(false)
	, running_(false) {
}

Gamemanager::~Gamemanager() {
}

void Gamemanager::Initialize() {
	if (initialized_) return;
	initialized_ = true;
	currentScene_ = Scene::Title;
}

void Gamemanager::RunLoop() {
	if (!initialized_) Initialize();
	running_ = true;

	while (running_) {
		switch (currentScene_) {
		case Scene::Title:
			ShowTitle();
			{
				int c = _getch(); // 任意キーで開始、'x'で終了
				if (c == 'x' || c == 'X') {
					ChangeScene(Scene::Exit);
				} else {
					StartGame();
				}
			}
			break;

		case Scene::Playing:
			ShowPlayingHeader();
			// 戦闘を実行（ブロッキング）。戦闘終了時に Scene を GameOver / GameClear に設定する。
			RunBattle();
			break;

		case Scene::GameOver:
			ShowGameOver();
			_getch(); // 任意キーでタイトルへ
			ChangeScene(Scene::Title);
			break;

		case Scene::GameClear:
			ShowGameClear();
			_getch(); // 任意キーでタイトルへ
			ChangeScene(Scene::Title);
			break;

		case Scene::Exit:
			running_ = false;
			break;
		}
	}
}

void Gamemanager::StartGame() {
	ChangeScene(Scene::Playing);
}

void Gamemanager::EndGame() {
	ChangeScene(Scene::Exit);
}

void Gamemanager::PauseGame() {
	// 将来拡張
}

void Gamemanager::ResumeGame() {
	// 将来拡張
}

Gamemanager::Scene Gamemanager::GetScene() const {
	return currentScene_;
}

void Gamemanager::ChangeScene(Scene newScene) {
	currentScene_ = newScene;
}

void Gamemanager::ShowTitle() {
	system("cls");
	std::cout << "==== タイトル ====" << std::endl;
	std::cout << "何かキーを押すとゲーム開始" << std::endl;
	std::cout << "'x' を押すと終了" << std::endl;
}

void Gamemanager::ShowPlayingHeader() {
	system("cls");
	std::cout << "---- ゲーム画面 ----" << std::endl;
	std::cout << "任意キーで1ターン進行します。" << std::endl;
	std::cout << "'q' を押すと強制ゲームオーバー, 'c' を押すと強制クリア（戦闘中の任意処理）" << std::endl;
	std::cout << std::endl;
}

void Gamemanager::ShowGameOver() {
	system("cls");
	std::cout << "**** GAME OVER ****" << std::endl;
	std::cout << "何かキーを押すとタイトルに戻ります。" << std::endl;
}

void Gamemanager::ShowGameClear() {
	system("cls");
	std::cout << "**** GAME CLEAR ****" << std::endl;
	std::cout << "何かキーを押すとタイトルに戻ります。" << std::endl;
}

void Gamemanager::RunBattle() {
	// ConsoleApplication2.cpp の戦闘ロジックを踏襲（インタラクティブ：キーでターン進行）
	const int numEnemies = 4;

	// 乱数エンジン（非決定的シード）
	std::random_device rd;
	std::mt19937 rng(rd());
	std::uniform_int_distribution<int> dist(1, 4);
	std::uniform_real_distribution<float> dist01(0.0f, 100.0f);

	// プレイヤー初期化
	player hero("勇者", 120, 25, 8, 12);

	for (int i = 0; i < numEnemies; ++i) {
		int id = dist(rng);
		Enemy* enemy = EnemyFactory::CreateEnemy(id);
		if (!enemy) {
			std::cerr << "Enemy ID " << id << " が見つかりませんでした。" << std::endl;
			continue;
		}

		std::cout << "\n--- 敵出現: " << enemy->Data.Name << " (ID:" << id << ") HP:" << enemy->Data.HP << " ATK:" << enemy->Data.ATK << " DEF:" << enemy->Data.DEF << " SPD:" << enemy->Data.SPD << " CritRate:" << std::fixed << std::setprecision(2) << enemy->Data.CriticalRate << "%) ---" << std::endl;

		// 戦闘用に敵HPをコピー（Enemy.Data はインスタンス固有）
		int enemyHP = enemy->Data.HP;

		int turn = 1;
		while (hero.HP > 0 && enemyHP > 0) {
			std::cout << "[ターン " << turn << "] プレス任意キーで実行..." << std::endl;

			int c = _getch(); // キーで1ターン進行
			// 戦闘中の即時コマンド（強制オーバー/クリア）
			if (c == 'q' || c == 'Q') {
				std::cout << "強制ゲームオーバーコマンドを受け付けました。" << std::endl;
				delete enemy;
				ChangeScene(Scene::GameOver);
				return;
			}
			if (c == 'c' || c == 'C') {
				std::cout << "強制ゲームクリアコマンドを受け付けました。" << std::endl;
				delete enemy;
				ChangeScene(Scene::GameClear);
				return;
			}

			// どちらが先行するか（SPDが高い方、同値ならランダム）
			bool heroFirst = false;
			if (hero.SPD > enemy->Data.SPD) heroFirst = true;
			else if (hero.SPD < enemy->Data.SPD) heroFirst = false;
			else heroFirst = (dist01(rng) < 50.0f);

			auto doAttack = [&](const std::string& attackerName, int atk, int def, float critRate, int& targetHP) {
				bool isCrit = (dist01(rng) < critRate);
				int damage = std::max(1, atk - def);
				if (isCrit) damage *= 2;
				targetHP -= damage;
				if (targetHP < 0) targetHP = 0;
				std::cout << attackerName << " の攻撃! ダメージ:" << damage << (isCrit ? " (クリティカル)" : "") << " 残HP:" << targetHP << std::endl;
			};

			if (heroFirst) {
				doAttack(hero.Name, hero.ATK, enemy->Data.DEF, 0.0f /*プレイヤーのクリ率固定0*/, enemyHP);
				if (enemyHP <= 0) break;
				doAttack(enemy->Data.Name, enemy->Data.ATK, hero.DEF, enemy->Data.CriticalRate, hero.HP);
			} else {
				doAttack(enemy->Data.Name, enemy->Data.ATK, hero.DEF, enemy->Data.CriticalRate, hero.HP);
				if (hero.HP <= 0) break;
				doAttack(hero.Name, hero.ATK, enemy->Data.DEF, 0.0f, enemyHP);
			}

			++turn;
		}

		if (hero.HP <= 0) {
			std::cout << "\n>> " << hero.Name << " は倒れた... ゲームオーバー" << std::endl;
			delete enemy;
			ChangeScene(Scene::GameOver);
			return;
		} else {
			std::cout << "\n>> " << enemy->Data.Name << " を撃破した！" << std::endl;
			// 敵撃破後は報酬などを表示（必要なら拡張）
		}

		delete enemy;
	}

	if (hero.HP > 0) {
		std::cout << "\n=== 全ての戦闘が終了しました ===" << std::endl;
		std::cout << hero.Name << " の残りHP: " << hero.HP << std::endl;
		ChangeScene(Scene::GameClear);
	}
}
