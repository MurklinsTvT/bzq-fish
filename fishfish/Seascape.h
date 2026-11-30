#pragma once

#include "raylib.h"

#include <vector>

// 水草：一丛多片叶子，每片叶子沿正弦曲线逐段摆动，
// 越靠近叶尖摆幅越大，形成随水流飘荡的效果。
class WaterPlant {
public:
	WaterPlant() = default;
	WaterPlant(float baseX, float bottomY, float height, float swayPhase);

	void Update(float dt);
	void Draw() const;

private:
	struct Blade { // 单片叶子：纯数据
		float xOffset;
		float heightScale;
		float width;
		float phaseOffset;
		Color color;
	};

	enum { BladeCount = 4, Segments = 8 };

	Vector2 PointAt(const Blade& blade, float t) const;

	float m_baseX = 0.0f;
	float m_bottomY = 0.0f;
	float m_height = 80.0f;
	float m_phase = 0.0f;
	float m_swaySpeed = 0.8f;
	float m_time = 0.0f;
	Blade m_blades[BladeCount]{};
};

// 气泡：从水底缓缓升起，左右轻微摇摆，升到水面自动消失。
class Bubble {
public:
	Bubble() = default;
	Bubble(Vector2 start, float radius, float riseSpeed, float wobblePhase);

	void Update(float dt);
	void Draw() const;
	bool IsGone() const { return m_position.y + m_radius < 0.0f; }

private:
	Vector2 m_position{ 0.0f, 0.0f };
	float m_radius = 3.0f;
	float m_speed = 30.0f;
	float m_phase = 0.0f;
	float m_time = 0.0f;
};

// ============================================================================
// 【组合】Game 由 Seascape 组合而成：水草和气泡的生命周期完全跟着它走，
// 统一在这里创建（Build）、更新（Update）和绘制（DrawPlants / DrawBubbles）。
// 内部用 std::vector 管理数量不定的水草与气泡。
// ============================================================================
class Seascape {
public:
	void Build(int fieldWidth, int fieldHeight);
	void Update(float dt, int fieldWidth, int fieldHeight);
	void DrawPlants() const;
	void DrawBubbles() const;

	// 吃到鱼时在该位置炸出一串气泡
	void AddBubbles(Vector2 origin, int count, float spread, float size);

private:
	std::vector<WaterPlant> m_plants;
	std::vector<Bubble> m_bubbles;
	float m_bubbleTimer = 0.0f;
};
