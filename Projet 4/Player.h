#pragma once
#include <SDL3/SDL.h>

struct Player
{
	SDL_FRect bounds{};
	float velocityY = 0.0f;
	bool isGrounded = true;
	float facingX = 1.0f; // 1.0f pour la droite, -1.0f pour la gauche
};

void movePlayer(Player& player, float direction, float deltaTime, float screenWidth);
void updateJump(Player& player, bool jumpPressed, float deltaTime, float groundY);