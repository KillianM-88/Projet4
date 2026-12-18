#pragma once
#include <SDL3/SDL.h>

struct Projectile
{
    SDL_FRect bounds{};
    float velocityX = 0.0f;
    float velocityY = 0.0f;
    float animationTime = 0.0f;
};

void updateProjectile(Projectile& projectile, float deltaTime);

