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

struct EnemyTextures
{
	SDL_Texture* bat = nullptr;
	SDL_Texture* goblin = nullptr;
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
SDL_Texture* loadStairsTexture(SDL_Renderer* renderer);
SDL_Texture* loadDoorTexture(SDL_Renderer* renderer);
bool loadEnemyTextures(SDL_Renderer* renderer, EnemyTextures& textures);

void drawHud(SDL_Renderer* renderer, const Player& player);

// plans et cameraX ajoutés : le parallax est dessiné dans drawScene
void drawScene(
    SDL_Renderer* renderer,
    const Ground& ground,
    const std::vector<Platform>& platforms,
	SDL_Texture* platformTexture,
    const std::vector<SDL_FRect>& stairs,
	SDL_Texture* stairsTexture,
    SDL_FRect doorBounds,
	SDL_Texture* doorTexture,
    const Player& player,
	const std::vector<Enemy>& enemies,
    const std::vector<Projectile>& projectiles,
    const std::vector<Projectile>& enemyProjectiles,
    float direction,
    const SlimeTextures& textures,
    const EnemyTextures& enemyTextures,
    const std::array<Layer, 5>& layers,
    double cameraX
);



