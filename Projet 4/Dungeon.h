#pragma once
#include <SDL3/SDL.h>
#include <vector>

#include "Level.h"

float calculateDungeonProgress(float playerX);

void drawDungeon(
    SDL_Renderer* renderer,
    SDL_Texture* dungeonTexture,
    double cameraX,
    float playerX
);

void drawDungeonGround(
    SDL_Renderer* renderer,
    SDL_Texture* dungeonTexture,
    const SDL_FRect& groundBounds,
    const std::vector<Gap>& gaps,
    double cameraX,
    float playerX
);
