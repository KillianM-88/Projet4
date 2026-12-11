#pragma once
#include <SDL3/SDL.h>

enum class EnemySpecies
{
	Bat,
	Goblin
};

struct Enemy
{
	SDL_Texture* texture = nullptr;
	SDL_FRect bounds{};
	float velocityX = -120.0f;
	int health = 3;
	bool isAlive = true;
	EnemySpecies species = EnemySpecies::Bat;

};

void updateEnemy(Enemy& enemy, float deltaTime);