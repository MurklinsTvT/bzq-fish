#include "PlayerProfile.h"

#include <fstream>
#include <iostream>

void PlayerProfile::Load(const std::string& path) {
	m_name.clear();
	m_bestLevel = 1;

	std::ifstream input(path);
	if (!input.is_open()) {
		std::cout << "[profile] no save file \"" << path << "\", start from level 1" << std::endl;
		return;
	}

	std::getline(input, m_name);

	int best = 1;
	if (input >> best) {
		m_bestLevel = (best > 0) ? best : 1;
	}

	std::cout << "[profile] player \"" << m_name << "\", best level " << m_bestLevel << std::endl;
}

void PlayerProfile::Save(const std::string& path) const {
	std::ofstream output(path);
	if (!output.is_open()) {
		std::cout << "[profile] cannot write \"" << path << "\"" << std::endl;
		return;
	}

	output << m_name << "\n" << m_bestLevel << std::endl;
}

void PlayerProfile::RaiseBestLevel(int level) {
	if (level > m_bestLevel) {
		m_bestLevel = level;
	}
}
