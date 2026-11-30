#pragma once

#include "raylib.h"

// 贴图资源：每种鱼都有「朝左 / 朝右」两张图，统一在这里加载与释放，
// 不再使用散落在全局的 tex[7][2]。
class Assets {
public:
	enum { SpeciesCount = 7, FacingCount = 2 };

	bool Load();
	void Unload();

	// species: 0~6；facing: 0 朝左，1 朝右
	const Texture2D& FishTexture(int species, int facing) const;

	bool IsReady() const { return m_ready; }

private:
	Texture2D m_fish[SpeciesCount][FacingCount]{};
	bool m_ready = false;
};
