#include "Assets.h"

#include <cstdio>

bool Assets::Load() {
	char path[64];
	int index = 1;
	for (int species = 0; species < SpeciesCount; ++species) {
		for (int facing = 0; facing < FacingCount; ++facing) {
			snprintf(path, sizeof(path), "RESOURCE/%d.png", index++);

			// 原图四周有大量透明留白，先裁掉再上传显存，
			// 这样「画出来的鱼身宽度」和「碰撞半径」才能真正对齐。
			Image image = LoadImage(path);
			ImageAlphaCrop(&image, 0.04f);
			m_fish[species][facing] = LoadTextureFromImage(image);
			UnloadImage(image);
		}
	}
	m_ready = true;
	return m_ready;
}

void Assets::Unload() {
	for (int species = 0; species < SpeciesCount; ++species) {
		for (int facing = 0; facing < FacingCount; ++facing) {
			UnloadTexture(m_fish[species][facing]);
			m_fish[species][facing] = Texture2D{};
		}
	}
	m_ready = false;
}

const Texture2D& Assets::FishTexture(int species, int facing) const {
	static const Texture2D empty{};
	if (species < 0 || species >= SpeciesCount) return empty;
	return m_fish[species][facing > 0 ? 1 : 0];
}
