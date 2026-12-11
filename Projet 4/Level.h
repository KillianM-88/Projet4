#pragma once

#include "Enemy.h"
#include <string>
#include <vector>

struct EnemySpawn
{
	EnemyType type{};
	int distance = 0;
	int entry = 0;
	std::string platformId;
};

