#pragma once

#include <SDL3/SDL.h>
#include "Projectile.h"
#include <vector>

// Différentes phases du boss
enum class BossPhase
{
    PhaseOne,
    PhaseTwo
};

struct Boss
{
    SDL_FRect bounds{};

    int health = 40;
    int maxHealth = 40;

    bool isAlive = true;

    bool isDying = false;
    float deathTimer = 0.0f;

    float velocityY = 100.0f;
    float shotCooldown = 2.0f;

    BossPhase phase = BossPhase::PhaseOne;

    // Gestion de l'avertissement avant une attaque
    bool isPreparingAttack = false;
    float attackWarningTimer = 0.0f;

    // flash apres dégats
    float hitFlashTimer = 0.0f;

    bool isDying = false;
    float deathTimer = 0.0f;
};

void updateBoss(
    Boss& boss,
    float deltaTime,
    const SDL_FRect& playerBounds,
    std::vector<Projectile>& enemyProjectiles
);
