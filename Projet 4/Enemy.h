#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include "Projectile.h"

enum class EnemyType
{
    Straight,
    Oscillating,
    Aimed
};

enum class EnemySpecies
{
    Bat,
    Goblin
};

bool parseEnemyType(const std::string& typeName, EnemyType& type);
bool parseEnemySpecies(const std::string& speciesName, EnemySpecies& species);

struct Enemy
{
    SDL_FRect bounds{};
    float velocityX = -120.0f;
    float startY = 0.0f;
    float flightTime = 0.0f;
    int health = 3;
    bool isAlive = true;
    bool spawnSoundPlayed = false;

    EnemyType type = EnemyType::Straight;
    EnemySpecies species = EnemySpecies::Bat;

    float shotCooldown = 1.0f;

    bool patrolsPlatform = false;
    float patrolLeft = 0.0f;
    float patrolRight = 0.0f;

};

void updateEnemy(Enemy& enemy, float deltaTime,
    const SDL_FRect& playerBounds,
    std::vector<Projectile>& enemyProjectiles);
