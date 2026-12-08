#pragma once

#include <SDL3/SDL.h>
#include <vector>

#include "Player.h"
#include "Enemy.h"
#include "Projectile.h"


struct SlimeTextures
{
    SDL_Texture* idle = nullptr;
    SDL_Texture* walk = nullptr;
    SDL_Texture* jump = nullptr;
};

bool loadSlimeTextures(SDL_Renderer* renderer, SlimeTextures& textures);

void drawScene(SDL_Renderer* renderer, const SDL_FRect& ground,
    const Player& player, const Enemy& enemy, const std::vector<Projectile>& projectiles, float direction, const SlimeTextures& textures);
