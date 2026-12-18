#pragma once

#include <SDL3/SDL.h>
#include <vector>
#include <string>

#include "Player.h"
#include "Parallax.h" // pour connaître le type Layer
#include "Enemy.h"
#include "Projectile.h"
#include "Level.h"
#include "Boss.h"


struct SlimeTextures
{
    SDL_Texture* idle = nullptr;
    SDL_Texture* walk = nullptr;
    SDL_Texture* jump = nullptr;
    SDL_Texture* waterball = nullptr;
};

struct EnemyTextures
{
    SDL_Texture* bat = nullptr;
    SDL_Texture* goblin = nullptr;
    SDL_Texture* fireball = nullptr;
};

struct BossTextures
{
    SDL_Texture* blue = nullptr;
    SDL_Texture* red = nullptr;
};

struct Ground
{
    SDL_FRect bounds{};
    SDL_Texture* texture = nullptr;
    float height = 48.0f;
};



// Déclarée ici pour que Parallax.cpp puisse charger ses images
SDL_Texture* loadTexture(SDL_Renderer* renderer, const char* path);

bool loadSlimeTextures(SDL_Renderer* renderer, SlimeTextures& textures);
bool loadGroundTexture(SDL_Renderer* renderer, Ground& ground);
SDL_Texture* loadPlatformTexture(SDL_Renderer* renderer);
SDL_Texture* loadDoorTexture(SDL_Renderer* renderer);
bool loadEnemyTextures(SDL_Renderer* renderer, EnemyTextures& textures);
bool loadBossTextures(SDL_Renderer* renderer, BossTextures& textures);

void drawHud(
    SDL_Renderer* renderer,
    const Player& player,
    float levelProgress,
    int currentLevel,
    const Boss& boss,
    const std::string& levelTitle
);


void drawDebug(SDL_Renderer* renderer, int distance, int cameraRight,
    int nextDistance, int enemyCount, int projectileCount, double averageMs);

void drawMainMenu(SDL_Renderer* renderer, int menuIndex, int level, bool loadError);
void drawControls(SDL_Renderer* renderer);
void drawPausedMenu(SDL_Renderer* renderer, int menuIndex);


// plans et cameraX ajoutés : le parallax est dessiné dans drawScene
void drawScene(
    SDL_Renderer* renderer,
    const Ground& ground,
    const std::vector<Platform>& platforms,
    const std::vector<Gap>& gaps,
    SDL_Texture* platformTexture,
    SDL_Texture* dungeonTexture,
    SDL_FRect doorBounds,
    SDL_Texture* doorTexture,
    const Player& player,
    const std::vector<Enemy>& enemies,
    const std::vector<Projectile>& projectiles,
    const std::vector<Projectile>& enemyProjectiles,
    float direction,
    const SlimeTextures& textures,
    const EnemyTextures& enemyTextures,
    const Boss& boss,
    const BossTextures& bossTextures,
    const std::array<Layer, 5>& layers,
    double cameraX,
    float levelProgress,
    int currentLevel,
    const std::string& levelTitle
);

void drawGameOver(
    SDL_Renderer* renderer,
    int menuIndex,
    const Player& player
);

void drawVictory(
    SDL_Renderer* renderer,
    int menuIndex,
    const Player& player
);
