#include <iostream>
#include "Gamemanager.h"

int main() {
	// ゲームシーン管理のデモを実行
	Gamemanager::Instance().Initialize();
	Gamemanager::Instance().RunLoop();

	// RunLoop を抜けたらアプリ終了
	std::cout << "アプリケーションを終了します。" << std::endl;
	return 0;
}