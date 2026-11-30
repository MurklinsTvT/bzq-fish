#pragma once

#include "raylib.h"

#include <vector>

#include "Assets.h"
#include "Fish.h"
#include "PlayerProfile.h"
#include "Seascape.h"

// ============================================================================
// 整个游戏：窗口、关卡、输入、绘制、存档都收在类内部，外部只能调用 Run()。
// 【组合】Game 拥有 Assets（贴图）、Seascape（水草与气泡）、PlayerProfile（存档），
//        它们的生命周期与 Game 一致。
// 【vector】用 vector<Fish*> 保存数量不定的鱼，用基类指针实现多态调用。
// ============================================================================
class Game {
public:
	Game() = default;
	~Game();

	// 拷贝没有意义：Game 持有裸指针资源，禁止复制，避免重复 delete
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;

	int Run();

private:
	enum class Phase { Menu, Playing };
	enum class Result { None, Lost, Won };

	// 流程
	void UpdateMenu(float dt);
	void UpdatePlaying(float dt);
	void RestartLevel(bool nextLevel);

	// 关卡
	void ResetLevel();
	void SpawnEnemies(int count);
	void ReleaseFishes();
	bool IsSpotFree(Vector2 position, float radius) const;
	void ResolveEating();
	int CountWildAlive() const;

	// 绘制
	void DrawBackground() const;
	void DrawSeabed() const;
	void DrawMenu() const;
	void DrawPlayfield() const;
	void DrawHud() const;
	void DrawResultOverlay() const;

	// 辅助
	Rectangle FieldBounds() const;
	Rectangle StartButton() const;
	Fish* FindPlayer();
	const Fish* FindPlayer() const;

	Assets m_assets;
	Seascape m_seascape;
	PlayerProfile m_profile;

	std::vector<Fish*> m_fishes; // 存基类指针，调用 Update() 时自动分派到派生类

	Phase m_phase = Phase::Menu;
	Result m_result = Result::None;

	int m_level = 1;
	float m_time = 0.0f;
	bool m_quit = false;
};
