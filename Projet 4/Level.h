#pragma once

#include "Enemy.h"
#include <string>
#include <vector>

struct Platform
{
	std::string id;
	SDL_FRect bounds{};
};

struct EnemySpawn
{
	EnemyType type{};
	int distance = 0;
	int entry = 0;
	std::string platformId;
};

bool loadEnemySpawns(const std::string& path, std::vector<EnemySpawn>& spawns);
bool loadPlatforms(const std::string& path, std::vector<Platform>& platforms);
bool loadStairs(const std::string& path, float groundY, std::vector<SDL_FRect>& stairs);
