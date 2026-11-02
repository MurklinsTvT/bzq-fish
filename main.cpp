#include"raylib.h"
#include"Fish.h"
#include"Globals.h"
#include <vector>//动态数组
#include <cstdlib>//随机数库
#include <ctime>//时间库
#include <iostream>
#include <fstream>
#include <string>

enum GameState { MENU, PLAYING };//定义游戏状态

int main() {

	InitWindow(1600, 900, "Fish Game");//初始化窗口

	SetTargetFPS(60);//设置帧率

	srand((unsigned)time(NULL));//设置随机数种子,敌鱼位置每次不一样

	LoadTextures();//调用加载图片函数

	GameState state = MENU;//菜单初始状态

	//读取用户名和最高关卡
	std::string username = "";
	int maxlevel = 1;

	std::ifstream inFile("user.txt");
	if (std::getline(inFile, username)) {

		if (!(inFile >> maxlevel)) {
			maxlevel = 1;
		}
		inFile.close();
	}
		

	std::vector<Fish*> fishes;//一个动态数组，储存鱼类对象

	int	level = 1;

	bool gameOver = false;
	bool gameWin = false;

	bool gameStarted = false;

	auto StartLevel = [&]() {
		for (auto p : fishes) delete p;
		fishes.clear();

		fishes.push_back(new PlayerFish(800, 400, 80.0f, 5.0f, 0));//玩家鱼

		for (int i = 0; i < MAX_ENEMIES; i++) {
			float randX, randY, randRadius;
			float randSpeed = 0.5f + (rand() % 15) * 0.1f;
			float randTexIndex = 1 + (rand() % 6);

			do {
				randX = (float)(rand() % 1600);
				randY = (float)(rand() % 900);

				randRadius = 20.0f + (float)(rand() % 100);

				float dx = randX - 800.0f;
				float dy = randY - 400.0f;
				float distance = dx * dx + dy * dy;

				if (distance > 300.0f * 300.0f) {
					break;
				}
			} while (true);

			fishes.push_back(new EnemyFish(randX, randY, randRadius, randSpeed, randTexIndex));
			}
		};

	StartLevel();

	while (!WindowShouldClose()) {	//循环是否关闭窗口

		if (state == MENU) {

			int key = GetCharPressed();

			while (key > 0) {

				if ((key >= 32) && (key <= 125) && (username.length() < 10)) {
					username += (char)key;
				}

				key = GetCharPressed();
			}

			if (IsKeyPressed(KEY_BACKSPACE)) {
				if (!username.empty()) {
					username.pop_back();
				}
			}

			Rectangle btnStart = { 600,550,400,80 };

			Vector2 mousePoint = GetMousePosition();

			bool hoverStart = CheckCollisionPointRec(mousePoint, btnStart);
			
			if ((hoverStart && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER)) && !username.empty()) {
				//保存名字到文件
				std::ofstream outFile("user.txt");

				if (outFile.is_open()) {
					outFile << username << "\n" << maxlevel;
					outFile.close();
				}

				//切换状态，初始化关卡
				if (!gameStarted) {
					StartLevel();
					gameStarted = true;
				}
				state = PLAYING;
			}
		}

		else if (state == PLAYING) {

			if (!gameOver && !gameWin) {

				for (auto p : fishes) {
					Fish& fish = *p;
					fish.update();
				}

				for (size_t i = 0; i < fishes.size(); i++) {

					if (!fishes[i]->collider.alive) continue;

					for (size_t j = 0; j < fishes.size(); j++) {

						if (i == j || !fishes[j]->collider.alive) continue;

						if (!fishes[i]->isPlayer && !fishes[j]->isPlayer) continue;

						if (CheckCollisionCircles(

							{ fishes[i]->transform.x,fishes[i]->transform.y }, fishes[i]->collider.radius,

							{ fishes[j]->transform.x,fishes[j]->transform.y }, fishes[j]->collider.radius))
						{
							bool eatenIsPlayer = fishes[j]->isPlayer;

							Fish& attacker = *fishes[i];
							Fish& victim = *fishes[j];

							if (attacker.Eat(victim)) {
								if (eatenIsPlayer) {
									gameOver = true;
									break;
								}
							}
						}
					}
					if (gameOver) break;
				}

				bool allDead = true;
				for (size_t i = 1; i < fishes.size(); i++) {
					if (fishes[i]->collider.alive) {
						allDead = false;
						break;
					}
				}
				if (allDead) {
					gameWin = true;
				}
			}
			else {
				if (IsKeyPressed(KEY_ESCAPE)) {
					break;
				}
				if (IsKeyPressed(KEY_R)) {
					if (gameWin) {
						level++;

						if (level > maxlevel) {
							maxlevel = level;

							std::ofstream outFile("user.txt");
							if (outFile.is_open()) {
								outFile << username << "\n" << maxlevel;
								outFile.close();
							}
						}
					}
					else if (gameOver) {
						level = 1;
					}

					StartLevel();
					gameWin = false;
					gameOver = false;
				}
			}
		}
		BeginDrawing();//开始画画  

		ClearBackground(BLUE);//设置背景颜色

		if (state == MENU) {

			DrawText("FISH GAME", 500, 200, 100, RAYWHITE);

			DrawText("Enter your name:", 600, 380, 40, RAYWHITE);

			DrawRectangle(600, 440, 400, 60, LIGHTGRAY);

			DrawText(username.c_str(), 620, 455, 40, BLACK);

			//按钮
			Rectangle btnStart = { 600,550,400,80 };

			bool hoverStart = CheckCollisionPointRec(GetMousePosition(), btnStart);

			if (username.empty()) {
				DrawRectangleRec(btnStart, GRAY);
				DrawText("PLEASE ENTER NAME", 620, 575, 30, DARKGRAY);
			}
			else if (hoverStart) {
				DrawRectangleRec(btnStart, DARKGREEN);
				DrawText("START", 720, 575, 40, WHITE);
			}
			else {
				DrawRectangleRec(btnStart, GREEN);
				DrawText("START", 720, 575, 40, WHITE);
			}
		}

		else if (state == PLAYING) {

			for (auto p : fishes) {
				Fish& fish = *p;
				fish.Draw();
			}

			DrawRectangle(10, 10, 320, 160, Fade(BLACK, 0.5f));

			DrawText(TextFormat("player:%s", username.c_str()), 20, 20, 40, WHITE);
			DrawText(TextFormat("Level:%d", level), 20, 70, 40, WHITE);

			DrawText(TextFormat("Max Lv:%d", maxlevel), 20, 120, 35, WHITE);

			if (gameOver) {

				DrawText("Game Over!", 300, 300, 200, RED);//游戏结束文字
				DrawText("Leave\n esc", 450, 600, 50, RED);
				DrawText("Restart\n    R", 900, 600, 50, RED);
			}
			else if (gameWin) {
				DrawText("Victory!", 450, 300, 200, RED);
				DrawText("Leave\n esc", 450, 600, 50, RED);
				DrawText("Restart\n    R", 900, 600, 50, RED);
			}
		}

		EndDrawing();//结束画画
	}

	for (auto p : fishes) {
		delete p;
	}

	for (int i = 0; i < 7; i++) {

		UnloadTexture(tex[i][0]);//卸载图片

		UnloadTexture(tex[i][1]);
	}

	return 0;

}