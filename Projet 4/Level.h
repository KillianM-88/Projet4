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
	EnemySpecies species = EnemySpecies::Bat;
	int distance = 0;
	int entry = 0;
	std::string platformId;
};

struct Gap
{
	float x = 0.0f;
	float width = 0.0f;
};

bool loadEnemySpawns(const std::string& path, std::vector<EnemySpawn>& spawns);
bool loadPlatforms(const std::string& path, std::vector<Platform>& platforms);
bool loadDoorX(const std::string& path, float& doorX);
bool loadGaps(
	const std::string& path,
	std::vector<Gap>& gaps
	);

bool loadLevel(
	int currentLevel,
	std::vector<EnemySpawn>& spawns,
	std::vector<Platform>& platforms,
	std::vector<Gap>& gaps,
	float& doorX,
	std::string& levelTitle,
    std::string& levelEndWhen,
    float& scrollSpeed
);
