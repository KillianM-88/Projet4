#include "Player.h"
#include <algorithm>

void movePlayer(Player& player, float direction,
    float deltaTime, float levelendX)
{
    constexpr float moveSpeed = 200.0f;

    player.bounds.x += direction * moveSpeed * deltaTime;

	if (player.bounds.x < 0.0f)
	{
		player.bounds.x = 0.0f;
	}

	if (player.bounds.x + player.bounds.w > levelendX)
	{
		player.bounds.x = levelendX - player.bounds.w;
	}

}

void updateJump(Player& player, bool jumpPressed,
    bool jumpHeld, float deltaTime, float groundY,
    bool hasGround)
{
    constexpr float gravity = 1400.0f;
    constexpr float heldGravity = 700.0f;

    // Début du saut
    if (jumpPressed && player.isGrounded)
    {
        player.velocityY = -playerJumpSpeed;
        player.isGrounded = false;
        player.jumpHoldTimer = 0.18f;
    }

    if (player.isGrounded)
    {
        return;
    }

    // Si le joueur relâche rapidement la touche,
    // on réduit la hauteur du saut
    if (!jumpHeld && player.jumpHoldTimer > 0.0f)
    {
        player.velocityY = std::max(player.velocityY, -420.0f);
        player.jumpHoldTimer = 0.0f;
    }

    // Réduction temporaire de la gravité
    const float heldTime = std::min(deltaTime, player.jumpHoldTimer);

    player.jumpHoldTimer -= heldTime;

    player.velocityY += heldGravity * heldTime;
    player.velocityY += gravity * (deltaTime - heldTime);

    // Déplacement vertical
    player.bounds.y += player.velocityY * deltaTime;

    // Collision avec le sol
    if (hasGround &&
        player.velocityY >= 0.0f &&
        player.bounds.y + player.bounds.h >= groundY)
    {
        player.bounds.y = groundY - player.bounds.h;
        player.velocityY = 0.0f;
        player.isGrounded = true;
        player.jumpHoldTimer = 0.0f;
    }
}