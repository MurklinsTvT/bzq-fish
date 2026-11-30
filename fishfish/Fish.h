#pragma once

#include "raylib.h"

#include "Assets.h"

// ============================================================================
// 【继承 / 多态】Fish 是抽象基类，只描述「一条鱼」共有的属性和共有行为：
//   位置、速度、体型、贴图、吃鱼规则、绘制……
// 具体「怎么游」由派生类实现：
//   PlayerFish —— 键盘控制、带惯性
//   WildFish   —— 自主巡游、出生先静止一秒
// 【依赖】Draw 通过 const Assets& 使用贴图资源，鱼本身并不拥有贴图。
// ============================================================================
class Fish {
public:
	Fish(int species, Vector2 center, float radius, float speed, int facing = 1);

	// 通过基类指针删除派生对象时，必须要有虚析构函数
	virtual ~Fish() = default;

	// 【纯虚函数】每条鱼自己决定怎么动，基类不提供实现
	virtual void Update(float dt, Rectangle field) = 0;

	// 绘制对所有鱼都一样，不必是虚函数
	void Draw(const Assets& assets, bool warnDanger = false) const;

	// 默认不是玩家鱼，PlayerFish 里覆盖成 true（比 dynamic_cast 更轻便）
	virtual bool IsPlayer() const { return false; }

	bool IsAlive() const { return m_alive; }
	Vector2 Center() const { return m_position; }
	float Radius() const { return m_radius; }

	// 【多态】主动去咬别人时用的判定圈。绘制出来的鱼身和判定圈并不一样大：
	// 基类（野生鱼）给一个偏小的判定圈；
	// PlayerFish 覆盖成偏大的，吃小鱼更宽容。
	virtual float HitRadius() const;

	// 【多态】被别人咬到时用的判定圈，也就是「死亡圈」，比 HitRadius 小。
	// 敌鱼默认跟 HitRadius 一样；PlayerFish 覆盖成明显更小的值——
	// 玩家只有真被贴住才会死，而不是擦一下边就没了。
	virtual float HurtRadius() const;

	// 体型明显大于对方才能吃掉
	bool CanEat(const Fish& other) const;
	void Eat(Fish& prey);

protected:
	// 派生类只能用这些受保护接口操作状态，数据成员本身仍然是 private
	void MoveBy(Vector2 velocity, float dt);
	void ClampInside(Rectangle field);
	void SetCenter(Vector2 center) { m_position = center; }
	void SetFacing(int facing) { m_facing = (facing >= 0) ? 1 : -1; }
	void SetFacingFromVelocity();
	void AdvanceAnimation(float dt);

	Vector2 Velocity() const { return m_velocity; }
	int Facing() const { return m_facing; }
	float Speed() const { return m_speed; }
	float AnimTime() const { return m_animTime; }

	// 贴边收缩用的半径：只跟绘制尺寸有关，和判定圈分开，
	// 这样判定圈改小之后鱼身也不会跑到画面外面去
	float BoundRadius() const { return m_radius * 0.78f; }

private:
	float SwimmingAngle() const;

	int m_species = 0;
	Vector2 m_position{ 0.0f, 0.0f };
	Vector2 m_velocity{ 0.0f, 0.0f };
	float m_radius = 20.0f;
	float m_speed = 60.0f;
	int m_facing = 1;         // 1 朝右，-1 朝左
	float m_animTime = 0.0f;  // 摆尾动画相位
	float m_growPulse = 0.0f; // 刚吃到鱼时的膨胀反馈
	bool m_alive = true;
};

// 玩家鱼：键盘控制，速度用指数平滑做出惯性
class PlayerFish : public Fish {
public:
	PlayerFish(Vector2 center, float radius, float speed);

	void Update(float dt, Rectangle field) override;
	bool IsPlayer() const override { return true; }
	float HitRadius() const override;
	float HurtRadius() const override;
};

// 野生鱼：匀速巡游 + 正弦上下起伏，撞墙掉头
class WildFish : public Fish {
public:
	WildFish(int species, Vector2 center, float radius, float speed, int facing);

	void Update(float dt, Rectangle field) override;

private:
	float m_wanderPhase = 0.0f; // 上下起伏的相位
	float m_wanderRate = 1.2f;  // 起伏快慢
	float m_wakeTimer = 0.0f;   // 出生后的静止待命计时
};
