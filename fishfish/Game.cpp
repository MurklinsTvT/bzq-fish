#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <sstream>
#include <string>

namespace {

constexpr int kScreenWidth = 1600;
constexpr int kScreenHeight = 900;

constexpr float kPlayerStartRadius = 70.0f;
constexpr float kPlayerSpeed = 340.0f;
constexpr float kEnemyBaseSpeed = 85.0f;
constexpr int kBaseEnemies = 18;
constexpr int kMaxEnemies = 30;
constexpr float kSpawnSafeRadius = 380.0f;
constexpr float kMaxFrameTime = 0.05f;
constexpr int kMaxNameLength = 10;
constexpr const char* kProfilePath = "user.txt";

// 每种鱼的体型与速度系数（下标与 RESOURCE 贴图顺序一致）
struct SpeciesProfile {
	float sizeFactor;
	float speedFactor;
};

const SpeciesProfile kSpecies[Assets::SpeciesCount] = {
	{ 1.00f, 1.00f }, // 0 小丑鱼（玩家）
	{ 2.10f, 1.30f }, // 1 剑鱼
	{ 2.60f, 0.85f }, // 2 鲨鱼
	{ 1.50f, 1.00f }, // 3 黑鲷
	{ 0.46f, 1.20f }, // 4 条纹小鱼
	{ 0.70f, 1.05f }, // 5 橙蓝纹鱼
	{ 0.40f, 1.15f }, // 6 红鱼
};

float RandomRange(float minValue, float maxValue) {
	return minValue + (maxValue - minValue) * ((float)rand() / (float)RAND_MAX);
}

int RandomInt(int minValue, int maxValue) {
	return minValue + rand() % (maxValue - minValue + 1);
}

int CentredX(const char* text, int fontSize) {
	return (int)((kScreenWidth - MeasureText(text, fontSize)) * 0.5f);
}

void DrawCentredText(const char* text, int y, int fontSize, Color color) {
	DrawText(text, CentredX(text, fontSize), y, fontSize, color);
}

void DrawCentredTextWithShadow(const char* text, int y, int fontSize, Color color) {
	const int x = CentredX(text, fontSize);
	DrawText(text, x + 5, y + 5, fontSize, Fade(BLACK, 0.35f));
	DrawText(text, x, y, fontSize, color);
}

// 【输出流】用 ostringstream 拼装「标签 + 数值」的界面文字
void DrawLabelValue(int x, int y, const char* label, const std::string& value, Color color) {
	std::ostringstream line;
	line << label << value;
	DrawText(line.str().c_str(), x, y, 28, color);
}

} // namespace

Game::~Game() {
	ReleaseFishes();
}

// ---------------------------------------------------------------------------
// 主循环
// ---------------------------------------------------------------------------

int Game::Run() {
	SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
	InitWindow(kScreenWidth, kScreenHeight, "Fish Game");
	SetTargetFPS(60);
	SetExitKey(KEY_NULL); // 自己接管 ESC，避免和返回菜单冲突

	srand((unsigned)time(nullptr));

	m_assets.Load();
	m_profile.Load(kProfilePath);
	m_seascape.Build(kScreenWidth, kScreenHeight);
	ResetLevel();

	// 【输入输出流】控制台记录开局信息
	std::cout << "=== Fish Game start, " << Assets::SpeciesCount << " fish species loaded ===" << std::endl;

	while (!WindowShouldClose() && !m_quit) {
		float dt = GetFrameTime();
		if (dt > kMaxFrameTime) dt = kMaxFrameTime; // 防止卡顿后穿模
		m_time += dt;

		if (m_phase == Phase::Menu) {
			UpdateMenu(dt);
		} else {
			UpdatePlaying(dt);
		}
		m_seascape.Update(dt, kScreenWidth, kScreenHeight);

		BeginDrawing();
		ClearBackground(Color{ 8, 40, 74, 255 });
		DrawBackground();
		DrawSeabed();
		m_seascape.DrawPlants();
		m_seascape.DrawBubbles();

		if (m_phase == Phase::Menu) {
			DrawMenu();
		} else {
			DrawPlayfield();
			DrawHud();
			if (m_result != Result::None) DrawResultOverlay();
		}
		EndDrawing();
	}

	std::cout << "=== Fish Game exit ===" << std::endl;
	m_assets.Unload();
	CloseWindow();
	return 0;
}

// ---------------------------------------------------------------------------
// 流程
// ---------------------------------------------------------------------------

void Game::UpdateMenu(float dt) {
	(void)dt;

	int key = GetCharPressed();
	while (key > 0) {
		if (key >= 32 && key <= 125 && (int)m_profile.Name().size() < kMaxNameLength) {
			m_profile.Name() += (char)key;
		}
		key = GetCharPressed();
	}

	if (IsKeyPressed(KEY_BACKSPACE) && !m_profile.Name().empty()) {
		m_profile.Name().pop_back();
	}

	if (IsKeyPressed(KEY_ESCAPE)) {
		m_quit = true;
		return;
	}

	const bool clickedStart = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
		CheckCollisionPointRec(GetMousePosition(), StartButton());
	const bool pressedStart = IsKeyPressed(KEY_ENTER);

	if ((clickedStart || pressedStart) && !m_profile.Name().empty()) {
		m_profile.Save(kProfilePath);
		m_level = 1;
		ResetLevel();
		m_phase = Phase::Playing;
	}
}

void Game::UpdatePlaying(float dt) {
	const Rectangle field = FieldBounds();

	// 【多态】fish 是 Fish*，Update() 会自动调用 PlayerFish / WildFish 的实现
	for (Fish* fish : m_fishes) {
		fish->Update(dt, field);
	}

	if (m_result == Result::None) {
		ResolveEating();

		if (m_result == Result::None && CountWildAlive() == 0) {
			m_result = Result::Won;
			m_profile.RaiseBestLevel(m_level);
			m_profile.Save(kProfilePath);
			std::cout << "[level " << m_level << "] clear" << std::endl;
		}
		return;
	}

	// 结算界面
	if (IsKeyPressed(KEY_R)) {
		RestartLevel(m_result == Result::Won);
	} else if (IsKeyPressed(KEY_ESCAPE)) {
		m_phase = Phase::Menu;
		m_result = Result::None;
	}
}

void Game::RestartLevel(bool nextLevel) {
	if (nextLevel) {
		++m_level;
	} else {
		m_level = 1;
	}
	ResetLevel();
}

// ---------------------------------------------------------------------------
// 关卡
// ---------------------------------------------------------------------------

void Game::ResetLevel() {
	ReleaseFishes();
	m_result = Result::None;

	m_fishes.push_back(new PlayerFish(
		Vector2{ kScreenWidth * 0.5f, kScreenHeight * 0.5f },
		kPlayerStartRadius,
		kPlayerSpeed));

	// 关卡越高，敌人越多、游得越快
	const int enemyCount = std::min(kBaseEnemies + (m_level - 1) * 3, kMaxEnemies);
	SpawnEnemies(enemyCount);

	std::cout << "[level " << m_level << "] start with " << enemyCount << " wild fish" << std::endl;
}

void Game::ReleaseFishes() {
	// 虚析构函数保证 delete 基类指针时，派生类的析构函数也会被调用
	for (Fish* fish : m_fishes) {
		delete fish;
	}
	m_fishes.clear();
}

void Game::SpawnEnemies(int count) {
	const Vector2 playerStart{ kScreenWidth * 0.5f, kScreenHeight * 0.5f };
	const float levelSpeedScale = 1.0f + (m_level - 1) * 0.06f;

	for (int i = 0; i < count; ++i) {
		const int species = RandomInt(1, Assets::SpeciesCount - 1);
		const SpeciesProfile& profile = kSpecies[species];

		float radius = kPlayerStartRadius * profile.sizeFactor * RandomRange(0.85f, 1.15f);
		radius = std::min(radius, 190.0f);

		const float speed = kEnemyBaseSpeed * profile.speedFactor * RandomRange(0.85f, 1.3f) * levelSpeedScale;

		// 出生点：离玩家足够远（鱼越大退得越远），也尽量不和已有的鱼叠在一起。
		// 若这一局实在挤，就退而取采样到的「离玩家最远」的点，绝不会贴到玩家脸上。
		const float safeDistanceSq = (kSpawnSafeRadius + radius) * (kSpawnSafeRadius + radius);

		Vector2 position{ 0.0f, 0.0f };
		Vector2 farthest{ position };
		float farthestDistanceSq = -1.0f;
		bool placed = false;

		for (int attempt = 0; attempt < 64 && !placed; ++attempt) {
			const Vector2 candidate{
				RandomRange(radius, kScreenWidth - radius),
				RandomRange(radius, kScreenHeight - radius)
			};

			const float dx = candidate.x - playerStart.x;
			const float dy = candidate.y - playerStart.y;
			const float distanceSq = dx * dx + dy * dy;

			if (distanceSq > farthestDistanceSq) {
				farthestDistanceSq = distanceSq;
				farthest = candidate;
			}

			if (distanceSq < safeDistanceSq) continue;
			if (!IsSpotFree(candidate, radius)) continue;

			position = candidate;
			placed = true;
		}

		if (!placed) position = farthest;

		m_fishes.push_back(new WildFish(
			species,
			position,
			radius,
			speed,
			RandomInt(0, 1) == 0 ? -1 : 1));
	}
}

bool Game::IsSpotFree(Vector2 position, float radius) const {
	for (const Fish* other : m_fishes) {
		const float dx = position.x - other->Center().x;
		const float dy = position.y - other->Center().y;
		const float minGap = (radius + other->Radius()) * 0.85f;
		if (dx * dx + dy * dy < minGap * minGap) return false;
	}
	return true;
}

void Game::ResolveEating() {
	Fish* player = FindPlayer();
	if (!player || !player->IsAlive()) return;

	for (Fish* other : m_fishes) {
		if (!other->IsAlive() || other == player) continue;

		// ① 玩家去咬别人：用宽一点的「吃鱼圈」
		if (player->CanEat(*other) &&
			CheckCollisionCircles(player->Center(), player->HitRadius(),
				other->Center(), other->HitRadius())) {
			const Vector2 eatenAt = other->Center();
			const float eatenRadius = other->Radius();
			player->Eat(*other);
			m_seascape.AddBubbles(eatenAt, 8, eatenRadius * 0.6f, 4.0f);
			continue;
		}

		// ② 别人来咬玩家：用窄一点的「死亡圈」，大鱼必须真的贴上来
		if (other->CanEat(*player) &&
			CheckCollisionCircles(player->Center(), player->HurtRadius(),
				other->Center(), other->HitRadius())) {
			const Vector2 eatenAt = player->Center();
			other->Eat(*player);
			m_seascape.AddBubbles(eatenAt, 14, 40.0f, 6.0f);
			m_result = Result::Lost;
			std::cout << "[level " << m_level << "] player was eaten" << std::endl;
			break;
		}
	}
}

int Game::CountWildAlive() const {
	int alive = 0;
	for (const Fish* fish : m_fishes) {
		if (fish->IsAlive() && !fish->IsPlayer()) ++alive;
	}
	return alive;
}

// ---------------------------------------------------------------------------
// 绘制
// ---------------------------------------------------------------------------

void Game::DrawBackground() const {
	// 上方透进阳光，越深越暗
	DrawRectangleGradientV(0, 0, kScreenWidth, kScreenHeight,
		Color{ 64, 168, 200, 255 }, Color{ 6, 30, 66, 255 });

	// 缓慢摆动的光柱
	for (int i = 0; i < 5; ++i) {
		const float sway = std::sin(m_time * 0.22f + i * 1.3f) * 60.0f;
		const float baseX = 170.0f + i * 320.0f + sway;
		const float halfWidth = 70.0f + (i % 3) * 38.0f;
		DrawTriangle(
			Vector2{ baseX - halfWidth, -40.0f },
			Vector2{ baseX + halfWidth, -40.0f },
			Vector2{ baseX + 150.0f, (float)kScreenHeight },
			Fade(RAYWHITE, 0.05f));
	}

	// 水面附近的水雾
	DrawRectangleGradientV(0, 0, kScreenWidth, 260, Fade(RAYWHITE, 0.10f), Fade(RAYWHITE, 0.0f));
}

void Game::DrawSeabed() const {
	const int sandTop = kScreenHeight - 76;
	DrawRectangleGradientV(0, sandTop, kScreenWidth, 76,
		Color{ 52, 104, 96, 240 }, Color{ 20, 50, 56, 255 });

	for (int i = 0; i < 9; ++i) {
		const float centreX = 80.0f + i * 196.0f;
		DrawEllipse((int)centreX, sandTop + 4, 118.0f, 24.0f, Fade(Color{ 72, 128, 112, 255 }, 0.45f));
	}
}

void Game::DrawMenu() const {
	DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(Color{ 4, 22, 44, 255 }, 0.35f));

	DrawCentredTextWithShadow("FISH GAME", 136, 110, RAYWHITE);
	DrawCentredText("A SMALL FISH IN A BIG OCEAN", 272, 26, Fade(RAYWHITE, 0.65f));

	DrawCentredText("ENTER YOUR NAME", 398, 26, Fade(RAYWHITE, 0.8f));

	const Rectangle inputBox{ 570.0f, 440.0f, 460.0f, 64.0f };
	DrawRectangleRounded(inputBox, 0.3f, 8, Fade(BLACK, 0.30f));
	DrawRectangleRoundedLines(inputBox, 0.3f, 8, Fade(RAYWHITE, 0.35f));
	DrawText(m_profile.Name().c_str(), (int)inputBox.x + 22, (int)inputBox.y + 16, 34, RAYWHITE);

	// 光标闪烁
	if (((int)(m_time * 2.0f)) % 2 == 0) {
		const int caretX = (int)inputBox.x + 22 + MeasureText(m_profile.Name().c_str(), 34) + 2;
		DrawRectangle(caretX, (int)inputBox.y + 16, 3, 34, Fade(RAYWHITE, 0.8f));
	}

	const Rectangle button = StartButton();
	const bool hover = CheckCollisionPointRec(GetMousePosition(), button);
	const bool ready = !m_profile.Name().empty();

	Color buttonColor = Color{ 32, 138, 96, 255 };
	if (!ready) {
		buttonColor = Color{ 70, 78, 84, 255 };
	} else if (hover) {
		buttonColor = Color{ 46, 178, 118, 255 };
	}
	DrawRectangleRounded(button, 0.35f, 10, buttonColor);
	DrawRectangleRoundedLines(button, 0.35f, 10, Fade(RAYWHITE, 0.45f));

	if (ready) {
		DrawCentredText("START", (int)button.y + 20, 42, RAYWHITE);
	} else {
		DrawCentredText("TYPE A NAME FIRST", (int)button.y + 24, 30, Fade(RAYWHITE, 0.75f));
	}

	DrawCentredText("WASD / ARROWS  SWIM        EAT SMALLER FISH        R  RESTART", 668, 24, Fade(RAYWHITE, 0.7f));

	std::ostringstream best;
	best << "BEST LEVEL  " << m_profile.BestLevel();
	DrawCentredText(best.str().c_str(), 712, 28, Fade(GOLD, 0.9f));
}

void Game::DrawPlayfield() const {
	const Fish* player = FindPlayer();

	// 小鱼先画、大鱼后画，避免出现小鱼压在大鱼身上的错位感
	std::vector<const Fish*> ordered;
	ordered.reserve(m_fishes.size());
	for (const Fish* fish : m_fishes) {
		if (fish->IsAlive() && fish != player) ordered.push_back(fish);
	}
	std::sort(ordered.begin(), ordered.end(),
		[](const Fish* a, const Fish* b) { return a->Radius() < b->Radius(); });

	for (const Fish* fish : ordered) {
		// 比玩家大的鱼带红色警示环；结算界面就不再显示，避免画面太乱
		const bool danger = (player != nullptr) && (m_result == Result::None) &&
			fish->Radius() > player->Radius();
		fish->Draw(m_assets, danger);
	}
	if (player) {
		player->Draw(m_assets); // 玩家鱼永远在最上层
	}
}

void Game::DrawHud() const {
	DrawRectangleRounded(Rectangle{ 20.0f, 20.0f, 350.0f, 156.0f }, 0.25f, 8, Fade(BLACK, 0.35f));
	DrawLabelValue(40, 38, "PLAYER   ", m_profile.Name(), RAYWHITE);
	DrawLabelValue(40, 80, "LEVEL    ", std::to_string(m_level), RAYWHITE);
	DrawLabelValue(40, 122, "BEST     ", std::to_string(m_profile.BestLevel()), Fade(RAYWHITE, 0.72f));

	const Fish* player = FindPlayer();
	const std::string size = player ? std::to_string((int)player->Radius()) : "--";

	DrawRectangleRounded(Rectangle{ kScreenWidth - 330.0f, 20.0f, 310.0f, 104.0f }, 0.25f, 8, Fade(BLACK, 0.35f));
	DrawLabelValue((int)(kScreenWidth - 310.0f), 38, "FISH LEFT   ", std::to_string(CountWildAlive()), RAYWHITE);
	DrawLabelValue((int)(kScreenWidth - 310.0f), 80, "SIZE        ", size, Fade(RAYWHITE, 0.72f));

	DrawText("WASD / ARROWS  SWIM", 24, kScreenHeight - 34, 22, Fade(RAYWHITE, 0.45f));
}

void Game::DrawResultOverlay() const {
	DrawRectangle(0, 0, kScreenWidth, kScreenHeight, Fade(Color{ 2, 12, 24, 255 }, 0.62f));
	DrawRectangleRounded(Rectangle{ 340.0f, 220.0f, 920.0f, 460.0f }, 0.06f, 10, Fade(BLACK, 0.35f));

	const bool won = (m_result == Result::Won);
	const char* title = won ? "LEVEL CLEAR" : "GAME OVER";
	const Color titleColor = won ? GOLD : Color{ 255, 96, 96, 255 };

	DrawCentredTextWithShadow(title, 270, 120, titleColor);

	std::ostringstream note;
	if (won) {
		note << "LEVEL " << m_level << " DONE  -  PRESS R TO DIVE DEEPER";
	} else {
		note << "SOMETHING BIGGER ATE YOU AT LEVEL " << m_level;
	}
	DrawCentredText(note.str().c_str(), 430, 28, Fade(RAYWHITE, 0.85f));

	DrawCentredText("R  RESTART", 530, 44, RAYWHITE);
	DrawCentredText("ESC  BACK TO MENU", 606, 30, Fade(RAYWHITE, 0.7f));
}

// ---------------------------------------------------------------------------
// 辅助
// ---------------------------------------------------------------------------

Rectangle Game::FieldBounds() const {
	return Rectangle{ 0.0f, 0.0f, (float)kScreenWidth, (float)kScreenHeight };
}

Rectangle Game::StartButton() const {
	return Rectangle{ 600.0f, 560.0f, 400.0f, 76.0f };
}

Fish* Game::FindPlayer() {
	for (Fish* fish : m_fishes) {
		if (fish->IsPlayer()) return fish;
	}
	return nullptr;
}

const Fish* Game::FindPlayer() const {
	for (const Fish* fish : m_fishes) {
		if (fish->IsPlayer()) return fish;
	}
	return nullptr;
}
