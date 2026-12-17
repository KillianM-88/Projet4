#pragma once
#include <SDL3/SDL.h>

inline constexpr float playerJumpSpeed = 820.0f;

struct Player
{

    SDL_FRect bounds{};
    float velocityY = 0.0f;
    bool isGrounded = true;
    float facingX = 1.0f;
    int health = 3;
    int score = 0; // Score du joueur

    float jumpHoldTimer = 0.0f;
    float invincibilityTimer = 0.0f;

	

};

void movePlayer(Player& player, float direction,
    float deltaTime, float levelendX);

void updateJump(Player& player, bool jumpPressed,
    bool jumpHeld, float deltaTime, float groundY,
    bool hasGround);