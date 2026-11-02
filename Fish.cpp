#include"Fish.h"
#include"Globals.h"
#include <cstdlib>

Fish::Fish(double startX, double startY, float r, float spd, int texIdx, bool isPlayerFlag ) {
	transform.x = startX;
	transform.y = startY;
	transform.speed = spd;

	sprite.texIndex = texIdx;
	sprite.fishead = 0;

	collider.radius = r;
	collider.alive = true;

	isPlayer = isPlayerFlag;
	if (!isPlayer) {
		vx = (rand() % 2 == 0 ? 1.0f : -1.0f) * transform.speed;
		vy = 0.0f;
	}
}

void Fish::Draw() {
	if (!collider.alive) return;//死了不画

	Texture2D currentTex = tex[sprite.texIndex][sprite.fishead];//根据鱼的索引和方向选择图片

	float scale = (collider.radius * 2.0f) / (float)currentTex.width;

	float drawWidth = currentTex.width * scale;
	float drawHeight = currentTex.height * scale;
	//  计算缩放后的实际宽高

	float drawX = transform.x - drawWidth / 2.0f;
	float drawY = transform.y - drawHeight / 2.0f;
	// 计算居中坐标（让图片中心对准碰撞圆心）

	DrawTextureEx(currentTex, { drawX, drawY }, 0.0f, scale, WHITE);

	DrawCircleLines((int)transform.x, (int)transform.y, collider.radius * 0.7f, RED);
	// 画出碰撞圈
}

bool Fish::Eat(Fish& other) {
	if (!collider.alive || !other.collider.alive) return false;
	if (collider.radius <= other.collider.radius) return false;

	other.collider.alive = false;
	collider.radius += other.collider.radius * 0.2f;
	return true;
}

PlayerFish::PlayerFish(double startX,double startY,float r,float spd,int Index)
	:Fish(startX,startY,r,spd,Index,true){}

void PlayerFish::update() {

	if (!collider.alive) return;

	float r = collider.radius * 0.7f;

		if (IsKeyDown(KEY_W)) {//iskeydown是raylib函数，判断按键是否按下
			transform.y -= transform.speed;
		}
		if (IsKeyDown(KEY_S)) {
			transform.y += transform.speed;
		}
		if (IsKeyDown(KEY_A)) {
			transform.x -= transform.speed;
			sprite.fishead = 0;
		}
		if (IsKeyDown(KEY_D)) {
			transform.x += transform.speed;
			sprite.fishead = 1;
		}

		if (transform.x < r) {
			transform.x = r;
		}
		if (transform.x > GetScreenWidth() - r) {
			transform.x = GetScreenWidth() - r;
		}
		if (transform.y < r) {
			transform.y = r;
		}
		if (transform.y > GetScreenHeight() - r) {
			transform.y = GetScreenHeight() - r;
		}
}
 EnemyFish::EnemyFish(double startX, double startY, float r, float spd, int Index)
	 :Fish(startX, startY, r, spd, Index, false) {}

 void EnemyFish::update() {
	 if (!collider.alive) return;

	 float r = collider.radius * 0.7f;

	 lifeTime += GetFrameTime();
	 if (lifeTime > 1.0f) {
		 transform.x += vx;
	 }

	 if (vx > 0) sprite.fishead = 1;
	 else if (vx < 0) sprite.fishead = 0;

	 if (transform.x < r) {
		 transform.x = r;
		 vx = -vx;
		 sprite.fishead = 1;
	 }

	 if (transform.x > GetScreenWidth() - r) {
		 transform.x = GetScreenWidth() - r;
		 vx = -vx;
		 sprite.fishead = 0;
	 }
 }

