#pragma once

#include <SDL3/SDL.h>
#include "Player.h"
#include "Parallax.h" // pour connaître le type Calque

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
void drawScene(SDL_Renderer* renderer, const SDL_FRect& ground,
    const Player& player, float direction, const SlimeTextures& textures,
    const std::array<Calque, 5>& plans, double cameraX);
