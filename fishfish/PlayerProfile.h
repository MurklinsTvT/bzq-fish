#pragma once

#include <string>

// ============================================================================
// 【组合】Game 持有一个 PlayerProfile，负责玩家昵称与最高关卡。
// 【输入输出流】用 ifstream / ofstream 读写 user.txt 存档。
// ============================================================================
class PlayerProfile {
public:
	void Load(const std::string& path);
	void Save(const std::string& path) const;

	std::string& Name() { return m_name; }
	const std::string& Name() const { return m_name; }

	int BestLevel() const { return m_bestLevel; }
	void RaiseBestLevel(int level);

private:
	std::string m_name;
	int m_bestLevel = 1;
};
