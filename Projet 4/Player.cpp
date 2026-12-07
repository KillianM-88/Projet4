#include "Player.h"
#include <algorithm>

void movePlayer(Player& player, float direction, float deltaTime, float screenWidth)
{
	
	constexpr float moveSpeed = 200.0f;
	
	player.bounds.x += direction * moveSpeed * deltaTime;

	const float maxX = screenWidth - player.bounds.w;
	player.bounds.x = std::clamp(player.bounds.x, 0.0f, maxX);
}

void updateJump(Player& player, bool jumpPressed, float deltaTime, float groundY)
{
    constexpr float jumpSpeed = 500.0f;
    constexpr float gravity = 1400.0f;

    if (jumpPressed && player.isGrounded)
    {
        // En SDL, une vitesse verticale négative fait monter le slime.
        player.velocityY = -jumpSpeed;
        player.isGrounded = false;
    }

    if (player.isGrounded)
    {
        return;
    }

    player.velocityY += gravity * deltaTime;
    player.bounds.y += player.velocityY * deltaTime;

    // À l’atterrissage, on pose les pieds du slime exactement sur le sol.
    if (player.bounds.y + player.bounds.h >= groundY)
    {
        player.bounds.y = groundY - player.bounds.h;
        player.velocityY = 0.0f;
        player.isGrounded = true;
    }
}