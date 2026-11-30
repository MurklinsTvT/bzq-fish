#include "Fish.h"

#include <cmath>
#include <cstdlib>

namespace {

// 判定圈相对绘制半径的比例 —— 难度主要就调这几个数
constexpr float kWildHitScale = 0.58f;   // 敌鱼判定圈：越小越不容易把玩家吃掉
constexpr float kPlayerHitScale = 0.84f; // 玩家吃鱼圈：越大越容易咬到小鱼
constexpr float kPlayerHurtScale = 0.50f; // 玩家死亡圈：越小越难被大鱼吃掉
constexpr float kEatSizeGap = 1.02f;     // 必须明显更大才算能吃
constexpr float kWakeDelay = 1.0f;       // 敌鱼出生后原地静止的时间（秒）

// 指数平滑：让加速、转向都带一点惯性，游起来更自然
float Smooth(float current, float target, float rate, float dt) {
	const float k = 1.0f - std::exp(-rate * dt);
	return current + (target - current) * k;
}

} // namespace

// ---------------------------------------------------------------------------
// Fish：公共部分的实现
// ---------------------------------------------------------------------------

Fish::Fish(int species, Vector2 center, float radius, float speed, int facing)
	: m_species(species),
	  m_position(center),
	  m_radius(radius),
	  m_speed(speed),
	  m_facing(facing >= 0 ? 1 : -1) {
}

float Fish::HitRadius() const {
	return m_radius * kWildHitScale;
}

float Fish::HurtRadius() const {
	// 野生鱼被吃时的判定圈和它咬别人时一样
	return HitRadius();
}

void Fish::MoveBy(Vector2 velocity, float dt) {
	m_velocity = velocity;
	m_position.x += velocity.x * dt;
	m_position.y += velocity.y * dt;
}

void Fish::ClampInside(Rectangle field) {
	const float half = BoundRadius();
	if (m_position.x < field.x + half) m_position.x = field.x + half;
	if (m_position.x > field.x + field.width - half) m_position.x = field.x + field.width - half;
	if (m_position.y < field.y + half) m_position.y = field.y + half;
	if (m_position.y > field.y + field.height - half) m_position.y = field.y + field.height - half;
}

void Fish::SetFacingFromVelocity() {
	if (std::fabs(m_velocity.x) > 15.0f) {
		m_facing = (m_velocity.x > 0.0f) ? 1 : -1;
	}
}

void Fish::AdvanceAnimation(float dt) {
	// 体型越大摆尾越慢，小鱼看起来更活泼
	m_animTime += dt * (2.6f - m_radius * 0.004f);
	if (m_growPulse > 0.0f) {
		m_growPulse -= dt * 2.2f;
		if (m_growPulse < 0.0f) m_growPulse = 0.0f;
	}
}

float Fish::SwimmingAngle() const {
	// 摆尾带来的轻微侧摆 + 上浮下潜时的倾斜
	float angle = std::sin(m_animTime * 4.2f) * 3.4f;
	angle += m_velocity.y * 0.045f;
	return angle;
}

void Fish::Draw(const Assets& assets, bool warnDanger) const {
	if (!m_alive) return;

	const Texture2D& texture = assets.FishTexture(m_species, m_facing);
	if (texture.width <= 0 || texture.height <= 0) return;

	// 按碰撞半径缩放贴图宽度，碰到的范围就是看到的鱼身
	const float scale = (m_radius * 2.0f) / (float)texture.width;
	const float bob = std::sin(m_animTime * 2.4f) * m_radius * 0.05f;

	const Rectangle source{ 0.0f, 0.0f, (float)texture.width, (float)texture.height };
	const Rectangle dest{
		m_position.x,
		m_position.y + bob,
		texture.width * scale,
		texture.height * scale
	};
	const Vector2 origin{ dest.width * 0.5f, dest.height * 0.5f };

	DrawTexturePro(texture, source, dest, origin, SwimmingAngle(), WHITE);

	// 危险提示环贴着鱼身画成椭圆，和贴图比例一致，不会显得离鱼很远
	if (warnDanger) {
		const float halfWidth = m_radius * 0.98f;
		const float halfHeight = halfWidth * ((float)texture.height / (float)texture.width) * 1.05f;
		const float alpha = 0.34f + 0.12f * std::sin(m_animTime * 3.0f);
		DrawEllipseLinesV(m_position, halfWidth, halfHeight, Fade(Color{ 255, 84, 84, 255 }, alpha));
	}

	if (m_growPulse > 0.01f) {
		const float grow = 1.0f + (1.0f - m_growPulse) * 0.28f;
		DrawCircleLinesV(m_position, m_radius * grow, Fade(RAYWHITE, 0.45f * m_growPulse));
	}
}

bool Fish::CanEat(const Fish& other) const {
	if (!m_alive || !other.m_alive) return false;
	if (&other == this) return false;
	return m_radius > other.m_radius * kEatSizeGap;
}

void Fish::Eat(Fish& prey) {
	if (!CanEat(prey)) return;

	prey.m_alive = false;
	m_radius += prey.m_radius * 0.18f;
	if (m_radius > 300.0f) m_radius = 300.0f;
	m_growPulse = 1.0f;
}

// ---------------------------------------------------------------------------
// PlayerFish：键盘控制 + 惯性
// ---------------------------------------------------------------------------

PlayerFish::PlayerFish(Vector2 center, float radius, float speed)
	: Fish(0, center, radius, speed, 1) {
}

float PlayerFish::HitRadius() const {
	// 玩家吃鱼的判定圈比敌鱼大：更容易咬到小鱼
	return Radius() * kPlayerHitScale;
}

float PlayerFish::HurtRadius() const {
	// 玩家的死亡圈比吃鱼圈小一大截：大鱼得真的压到身上才吃得掉你
	return Radius() * kPlayerHurtScale;
}

void PlayerFish::Update(float dt, Rectangle field) {
	if (!IsAlive()) return;

	AdvanceAnimation(dt);

	Vector2 direction{ 0.0f, 0.0f };
	if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) direction.y -= 1.0f;
	if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) direction.y += 1.0f;
	if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) direction.x -= 1.0f;
	if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction.x += 1.0f;

	const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
	Vector2 target{ 0.0f, 0.0f };
	if (length > 0.001f) {
		// 斜向不能比直向更快
		target.x = direction.x / length * Speed();
		target.y = direction.y / length * Speed();
	}

	const float rate = (length > 0.001f) ? 9.0f : 5.0f;
	Vector2 velocity = Velocity();
	velocity.x = Smooth(velocity.x, target.x, rate, dt);
	velocity.y = Smooth(velocity.y, target.y, rate, dt);

	MoveBy(velocity, dt);
	ClampInside(field);
	SetFacingFromVelocity();
}

// ---------------------------------------------------------------------------
// WildFish：自主巡游
// ---------------------------------------------------------------------------

WildFish::WildFish(int species, Vector2 center, float radius, float speed, int facing)
	: Fish(species, center, radius, speed, facing) {
	m_wanderPhase = (float)(rand() % 628) * 0.01f;
	m_wanderRate = 0.7f + (float)(rand() % 100) * 0.01f;
}

void WildFish::Update(float dt, Rectangle field) {
	if (!IsAlive()) return;

	// 出生后先原地待命一秒：不动、不摆尾，给玩家看清局势的时间
	if (m_wakeTimer < kWakeDelay) {
		m_wakeTimer += dt;
		return;
	}

	AdvanceAnimation(dt);
	m_wanderPhase += m_wanderRate * dt;

	// 水平匀速前进，纵向叠加正弦起伏，看起来像在海里游动
	const Vector2 velocity{
		Speed() * (float)Facing(),
		std::sin(m_wanderPhase) * Speed() * 0.55f
	};
	MoveBy(velocity, dt);

	// 撞到左右边界就掉头，撞到上下边界就把起伏方向反过来
	const float half = BoundRadius();
	Vector2 position = Center();

	if (position.x < field.x + half) {
		position.x = field.x + half;
		SetFacing(1);
	} else if (position.x > field.x + field.width - half) {
		position.x = field.x + field.width - half;
		SetFacing(-1);
	}

	if (position.y < field.y + half) {
		position.y = field.y + half;
		m_wanderPhase = -m_wanderPhase;
	} else if (position.y > field.y + field.height - half) {
		position.y = field.y + field.height - half;
		m_wanderPhase = -m_wanderPhase;
	}

	SetCenter(position);
}
