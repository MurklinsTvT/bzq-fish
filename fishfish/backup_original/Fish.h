#pragma once
#include "raylib.h"

class FishTransform {
public:
	float x;
	float y;
	float speed;
};

class Sprite {
public:
	int texIndex;
	int fishead = 0;
};

class Collider {
public:
	float radius;
	bool alive;
};

class Fish {

public:

	FishTransform transform;
	Sprite sprite;
	Collider collider;

	bool isPlayer = false;
	float vx = 0.0f;
	float vy = 0.0f;
	float lifeTime = 0.0f;

	Fish() = default;

	Fish(double startX, double startY, float r, float spd, int texIdx, bool isPlayerFlag = false);

	virtual ~Fish() {};

	virtual void Draw();
	virtual void update()=0;

	bool Eat(Fish& other);
};

class PlayerFish : public Fish {
public:
	PlayerFish(double startX, double startY, float r, float spd, int Index);
	void update() override;
};

class EnemyFish :public Fish {
public:
	EnemyFish(double startX, double startY, float r, float spd, int Index);
	void update() override;
};