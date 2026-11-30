#include "Seascape.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

float RandomRange(float minValue, float maxValue) {
	return minValue + (maxValue - minValue) * ((float)rand() / (float)RAND_MAX);
}

const Color kBladePalette[] = {
	Color{ 42, 122, 88, 255 },
	Color{ 58, 148, 100, 255 },
	Color{ 34, 104, 86, 255 },
	Color{ 76, 166, 116, 255 },
};

constexpr int kPlantCount = 16;
constexpr int kMaxBubbles = 160;

} // namespace

WaterPlant::WaterPlant(float baseX, float bottomY, float height, float swayPhase)
	: m_baseX(baseX), m_bottomY(bottomY), m_height(height), m_phase(swayPhase) {
	m_swaySpeed = RandomRange(0.6f, 1.15f);

	for (int i = 0; i < BladeCount; ++i) {
		Blade& blade = m_blades[i];
		blade.xOffset = RandomRange(-24.0f, 24.0f);
		blade.heightScale = RandomRange(0.6f, 1.0f);
		blade.width = RandomRange(9.0f, 17.0f);
		blade.phaseOffset = RandomRange(0.0f, 3.0f);
		blade.color = kBladePalette[(i + (int)RandomRange(0.0f, 3.99f)) % 4];
	}
}

void WaterPlant::Update(float dt) {
	m_time += dt;
}

Vector2 WaterPlant::PointAt(const Blade& blade, float t) const {
	// 摆幅随高度平方增长：根部不动，叶尖摆动最大
	const float sway = std::sin(m_time * m_swaySpeed + m_phase + blade.phaseOffset + t * 1.8f);
	const float bend = sway * 22.0f * t * t;
	return Vector2{
		m_baseX + blade.xOffset + bend,
		m_bottomY - blade.heightScale * m_height * t
	};
}

void WaterPlant::Draw() const {
	for (const Blade& blade : m_blades) {
		Vector2 previous = PointAt(blade, 0.0f);
		for (int i = 1; i <= Segments; ++i) {
			const float t = (float)i / (float)Segments;
			const Vector2 current = PointAt(blade, t);
			const float thickness = blade.width * (1.0f - 0.72f * t);
			// 叶尖略透明，水下层次更柔和
			DrawLineEx(previous, current, thickness, Fade(blade.color, 1.0f - 0.25f * t));
			previous = current;
		}
		DrawCircleV(previous, blade.width * 0.13f, Fade(blade.color, 0.75f));
	}
}

Bubble::Bubble(Vector2 start, float radius, float riseSpeed, float wobblePhase)
	: m_position(start), m_radius(radius), m_speed(riseSpeed), m_phase(wobblePhase) {}

void Bubble::Update(float dt) {
	m_time += dt;
	m_position.y -= m_speed * dt;
	m_position.x += std::sin(m_time * 2.2f + m_phase) * 14.0f * dt;
}

void Bubble::Draw() const {
	DrawCircleV(m_position, m_radius, Fade(Color{ 186, 232, 255, 255 }, 0.16f));
	DrawCircleLinesV(m_position, m_radius, Fade(WHITE, 0.45f));
	DrawCircleV(
		Vector2{ m_position.x - m_radius * 0.32f, m_position.y - m_radius * 0.32f },
		m_radius * 0.26f,
		Fade(WHITE, 0.75f));
}

// ---------------------------------------------------------------------------
// Seascape：水草 + 气泡的整体管理
// ---------------------------------------------------------------------------

void Seascape::Build(int fieldWidth, int fieldHeight) {
	m_plants.clear();
	m_plants.reserve(kPlantCount);
	for (int i = 0; i < kPlantCount; ++i) {
		const float x = 30.0f + i * (fieldWidth - 60.0f) / (kPlantCount - 1) + RandomRange(-26.0f, 26.0f);
		const float bottom = fieldHeight - 46.0f + RandomRange(-8.0f, 10.0f);
		m_plants.emplace_back(x, bottom, RandomRange(95.0f, 235.0f), RandomRange(0.0f, 6.28f));
	}

	m_bubbles.clear();
	m_bubbles.reserve(kMaxBubbles);
	m_bubbleTimer = 0.0f;
}

void Seascape::Update(float dt, int fieldWidth, int fieldHeight) {
	for (WaterPlant& plant : m_plants) {
		plant.Update(dt);
	}

	// 环境气泡：从水底不定期冒出
	m_bubbleTimer -= dt;
	if (m_bubbleTimer <= 0.0f) {
		m_bubbleTimer = RandomRange(0.12f, 0.45f);
		if ((int)m_bubbles.size() < kMaxBubbles) {
			m_bubbles.emplace_back(
				Vector2{ RandomRange(10.0f, fieldWidth - 10.0f), (float)fieldHeight - 40.0f },
				RandomRange(1.8f, 5.5f),
				RandomRange(18.0f, 52.0f),
				RandomRange(0.0f, 6.28f));
		}
	}

	for (Bubble& bubble : m_bubbles) {
		bubble.Update(dt);
	}

	// 升到水面（或超出屏幕顶部）的气泡及时回收，vector 不会无限增长
	m_bubbles.erase(
		std::remove_if(m_bubbles.begin(), m_bubbles.end(),
			[](const Bubble& bubble) { return bubble.IsGone(); }),
		m_bubbles.end());
}

void Seascape::DrawPlants() const {
	for (const WaterPlant& plant : m_plants) {
		plant.Draw();
	}
}

void Seascape::DrawBubbles() const {
	for (const Bubble& bubble : m_bubbles) {
		bubble.Draw();
	}
}

void Seascape::AddBubbles(Vector2 origin, int count, float spread, float size) {
	for (int i = 0; i < count; ++i) {
		const float angle = RandomRange(0.0f, 6.28f);
		const float distance = RandomRange(0.0f, spread);
		m_bubbles.emplace_back(
			Vector2{ origin.x + std::cos(angle) * distance, origin.y + std::sin(angle) * distance },
			RandomRange(size * 0.5f, size),
			RandomRange(30.0f, 80.0f),
			RandomRange(0.0f, 6.28f));
	}
}
