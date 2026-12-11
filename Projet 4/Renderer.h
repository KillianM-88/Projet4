#pragma once

#include <SDL3/SDL.h>
#include <vector>
#include "Player.h"
#include "Parallax.h" // pour connaître le type Layer
#include "Enemy.h"
#include "Projectile.h"
#include "Level.h"



struct SlimeTextures
{
    SDL_Texture* idle = nullptr;
    SDL_Texture* walk = nullptr;
    SDL_Texture* jump = nullptr;
};



// Déclarée ici pour que Parallax.cpp puisse charger ses images
SDL_Texture* loadTexture(SDL_Renderer* renderer, const char* path);

bool loadSlimeTextures(SDL_Renderer* renderer, SlimeTextures& textures);


// plans et cameraX ajoutés : le parallax est dessiné dans drawScene
void drawScene(
    SDL_Renderer* renderer,
    const SDL_FRect& ground,
    const std::vector<Platform>& platforms,
    const Player& player,
	const std::vector<Enemy>& enemies,
    const std::vector<Projectile>& projectiles,
    const std::vector<Projectile>& enemyProjectiles,
    float direction,
    const SlimeTextures& textures,
    const std::array<Layer, 5>& layers,
    double cameraX
);