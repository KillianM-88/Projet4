#pragma once
#include <SDL3/SDL.h>

struct Enemy
{
	SDL_FRect bounds{};
	float velocityX = -120.0f;
	int health = 3;
	bool isAlive = true;
};

void updateEnemy(Enemy& enemy, float deltaTime);