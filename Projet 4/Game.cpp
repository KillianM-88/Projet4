#include "Game.h"
#include "Player.h"
#include "Renderer.h"
#include "Enemy.h"
#include "Projectile.h"
#include "Parallax.h"
#include "Level.h"

#include <array>
#include <cstddef>
#include <vector>
#include <cmath>
#include <algorithm>

namespace
{
    constexpr int width = 800;
    constexpr int height = 600;

    bool readInput(float& direction, bool& jumpPressed,
        bool& jumpHeld, bool& shootPressed)
    {
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                return false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                if (event.key.scancode == SDL_SCANCODE_SPACE ||
                    event.key.scancode == SDL_SCANCODE_W)
                {
                    jumpPressed = true;
                }

                if (event.key.scancode == SDL_SCANCODE_F)
                {
                    shootPressed = true;
                }
            }
        }

        const bool* keyboard = SDL_GetKeyboardState(nullptr);

        // Vérifie si le bouton de saut reste maintenu
        jumpHeld = keyboard[SDL_SCANCODE_SPACE] ||
            keyboard[SDL_SCANCODE_W];

        if (keyboard[SDL_SCANCODE_A])
        {
            direction -= 1.0f;
        }

        if (keyboard[SDL_SCANCODE_D])
        {
            direction += 1.0f;
        }

        return true;
    }

    void updatePlayerOnPlatforms(
        Player& player,
        bool jumpPressed,
        bool jumpHeld,
        float deltaTime,
        float groundY,
        const std::vector<Platform>& platforms)
    {
        const float previousFeetY = player.bounds.y + player.bounds.h;

        constexpr float tolerance = 0.5f;

        // Vérifie si le joueur possède un support sous ses pieds
        bool hasSupport = previousFeetY >= groundY - tolerance;

        for (const Platform& platform : platforms)
        {
            const SDL_FRect& p = platform.bounds;

            const bool overlapsX =
                player.bounds.x < p.x + p.w &&
                player.bounds.x + player.bounds.w > p.x;

            if (overlapsX && std::abs(previousFeetY - p.y) <= tolerance)
            {
                hasSupport = true;
                break;
            }
        }

        // Le joueur tombe lorsqu'il quitte une plateforme
        if (!hasSupport)
        {
            player.isGrounded = false;
        }

        // Gestion du saut et de la gravité
        updateJump(player, jumpPressed, jumpHeld, deltaTime, groundY);

        // Pendant la montée, le slime traverse les plateformes
        if (player.velocityY < 0.0f)
        {
            return;
        }

        const float currentFeetY = player.bounds.y + player.bounds.h;

        float landingY = groundY;
        bool landedOnPlatform = false;

        // Recherche de la plateforme sur laquelle atterrir
        for (const Platform& platform : platforms)
        {
            const SDL_FRect& p = platform.bounds;

            const bool overlapsX =
                player.bounds.x < p.x + p.w &&
                player.bounds.x + player.bounds.w > p.x;

            if (overlapsX &&
                previousFeetY <= p.y + tolerance &&
                currentFeetY >= p.y &&
                p.y < landingY)
            {
                landingY = p.y;
                landedOnPlatform = true;
            }
        }

        // Atterrissage sur la plateforme
        if (landedOnPlatform)
        {
            player.bounds.y = landingY - player.bounds.h;
            player.velocityY = 0.0f;
            player.isGrounded = true;
            player.jumpHoldTimer = 0.0f;
        }
    }

    void play(SDL_Renderer* renderer, const SlimeTextures& textures)
    {
        constexpr float groundHeight = 50.0f;
        SDL_FRect ground{
            0.0f, height - groundHeight, static_cast<float>(width), groundHeight
        };

        Player player{};
        player.bounds = { 100.0f, ground.y - 32.0f, 40.0f, 32.0f };
        player.isGrounded = true;

        std::array<Layer, 5> layers{ {
            { "background1.png", 0.10 },
            { "background2.png", 0.30 },
            { "background3.png", 0.60 },
            { "background4.png", 1.00 },
            { "background5.png", 1.50 }
        } };

        if (!loadLayers(renderer, layers))
        {
            return;
        }

        std::vector<EnemySpawn> spawns;
        if (!loadEnemySpawns("assets/levels/level01.txt", spawns))
        {
            return;
        }

        SDL_Log("Enemy spawns loaded: %d", static_cast<int>(spawns.size()));

        std::size_t nextSpawnIndex = 0;
        std::vector<Enemy> enemies;
        std::vector<Projectile> projectiles;
        std::vector<Projectile> enemyProjectiles;

		std::vector<Platform> platforms;

		if (!loadPlatforms("assets/levels/level01.txt", platforms))
		{
			return;
		}

		SDL_Log("Platforms loaded: %d", static_cast<int>(platforms.size()));


        Uint64 previousTicks = SDL_GetTicksNS();

        while (true)
        {
            float direction = 0.0f;
            bool jumpPressed = false;
			bool jumpHeld = false;
            bool shootPressed = false;

            if (!readInput(direction, jumpPressed, jumpHeld, shootPressed))
            {
                break;
            }

            const Uint64 currentTicks = SDL_GetTicksNS();
            const float deltaTime =
                static_cast<float>(currentTicks - previousTicks) / 1'000'000'000.0f;
            previousTicks = currentTicks;

            if (player.invincibilityTimer > 0.0f)
            {
                player.invincibilityTimer -= deltaTime;
            }

            if (direction != 0.0f)
            {
                player.facingX = direction;
            }

            movePlayer(player, direction, deltaTime, static_cast<float>(width));

            updatePlayerOnPlatforms(
                player,
                jumpPressed,
                jumpHeld,
                deltaTime,
                ground.y,
                platforms
            );

            // La caméra suit le centre du slime. Les deux bords sont en coordonnées du niveau.
            const double cameraX = player.bounds.x + player.bounds.w / 2.0 - width / 2.0;
            const float cameraRight = static_cast<float>(cameraX + width);

            // Plusieurs ennemis peuvent être prévus à la même distance.
            while (nextSpawnIndex < spawns.size() &&
                cameraRight >= spawns[nextSpawnIndex].distance)
            {
                const EnemySpawn& spawn = spawns[nextSpawnIndex];
                ++nextSpawnIndex;

                const Platform* support = nullptr;
                for (const Platform& platform : platforms)
                {
                    if (platform.id == spawn.platformId)
                    {
                        support = &platform;
                        break;
                    }
                }

                if (support == nullptr)
                {
                    SDL_Log("Unknown platform: %s", spawn.platformId.c_str());
                    continue;
                }

                constexpr float enemySize = 32.0f;
                const SDL_FRect& p = support->bounds;

                if (p.w < enemySize)
                {
                    SDL_Log("Platform too narrow for enemy: %s", support->id.c_str());
                    continue;
                }

                Enemy newEnemy{};
                newEnemy.type = spawn.type;
                newEnemy.patrolLeft = p.x;
                newEnemy.patrolRight = p.x + p.w - enemySize;
                newEnemy.patrolsPlatform = true;

                const float spawnX = std::clamp(cameraRight,
                    newEnemy.patrolLeft,
                    newEnemy.patrolRight);

                newEnemy.bounds = { spawnX, p.y - enemySize, enemySize, enemySize };

                // Pour ta version de Enemy.cpp utilisant startY + 50 * sin(...).
                if (newEnemy.type == EnemyType::Oscillating)
                {
                    newEnemy.bounds.y -= 50.0f;
                }

                newEnemy.startY = newEnemy.bounds.y;
                enemies.push_back(newEnemy);
            }

            // Chaque ennemi du niveau applique son propre comportement.
            for (Enemy& enemy : enemies)
            {
                if (enemy.isAlive)
                {
                    updateEnemy(enemy, deltaTime, player.bounds, enemyProjectiles);
                    if (enemy.patrolsPlatform)
                    {
                        if (enemy.velocityX < 0.0f && enemy.bounds.x <= enemy.patrolLeft)
                        {
                            enemy.bounds.x = enemy.patrolLeft;
                            enemy.velocityX = -enemy.velocityX;
                        }
                        else if (enemy.velocityX > 0.0f && enemy.bounds.x >= enemy.patrolRight)
                        {
                            enemy.bounds.x = enemy.patrolRight;
                            enemy.velocityX = -enemy.velocityX;
                        }
                    }
                }
            }

            for (auto it = enemyProjectiles.begin(); it != enemyProjectiles.end(); )
            {
                it->bounds.x += it->velocityX * deltaTime;
                it->bounds.y += it->velocityY * deltaTime;

                if (SDL_HasRectIntersectionFloat(&it->bounds, &player.bounds))
                {
                    if (player.health > 0 && player.invincibilityTimer <= 0.0f)
                    {
                        --player.health;
                        player.invincibilityTimer = 1.0f;
                        SDL_Log("Player health: %d", player.health);
                    }

                    it = enemyProjectiles.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            if (shootPressed)
            {
                constexpr float shotSize = 8.0f;
                constexpr float shotSpeed = 320.0f;

                const bool* keyboard = SDL_GetKeyboardState(nullptr);
                float aimY = 0.0f;

                if (keyboard[SDL_SCANCODE_UP])
                {
                    aimY = -1.0f;
                }
                else if (keyboard[SDL_SCANCODE_DOWN])
                {
                    aimY = 1.0f;
                }

                float startX = player.bounds.x + player.bounds.w;
                if (player.facingX < 0.0f)
                {
                    startX = player.bounds.x - shotSize;
                }

                const float startY =
                    player.bounds.y + (player.bounds.h - shotSize) / 2.0f;

                float axisSpeed = shotSpeed;
                if (aimY != 0.0f)
                {
                    axisSpeed *= 0.70710678f;
                }

                Projectile projectile{};
                projectile.bounds = { startX, startY, shotSize, shotSize };
                projectile.velocityX = player.facingX * axisSpeed;
                projectile.velocityY = aimY * axisSpeed;
                projectiles.push_back(projectile);
            }

            for (auto it = projectiles.begin(); it != projectiles.end(); )
            {
                updateProjectile(*it, deltaTime);

                if (it->velocityY > 0.0f && it->bounds.y + it->bounds.h >= ground.y)
                {
                    it->bounds.y = ground.y - it->bounds.h;
                    it->velocityY = -it->velocityY;
                }

                bool hitEnemy = false;

                for (Enemy& enemy : enemies)
                {
                    if (enemy.isAlive &&
                        SDL_HasRectIntersectionFloat(&it->bounds, &enemy.bounds))
                    {
                        --enemy.health;
                        enemy.isAlive = enemy.health > 0;
                        hitEnemy = true;
                        break; // Un projectile touche un seul ennemi.
                    }
                }

                if (hitEnemy)
                {
                    it = projectiles.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            if (player.health > 0 && player.invincibilityTimer <= 0.0f)
            {
                for (const Enemy& enemy : enemies)
                {
                    if (enemy.isAlive &&
                        SDL_HasRectIntersectionFloat(&player.bounds, &enemy.bounds))
                    {
                        --player.health;
                        player.invincibilityTimer = 1.0f;
                        SDL_Log("Player health: %d", player.health);
                        break;
                    }
                }
            }

            if (player.health <= 0)
            {
                break;
            }

            drawScene(renderer, ground, platforms, player, enemies, projectiles,
                enemyProjectiles, direction, textures, layers, cameraX);

            SDL_Delay(16);
        }
    }
}

int Game::run()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer("Super Slime Bros", width, height, 0,
        &window, &renderer))
    {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SlimeTextures textures{};
    const bool loaded = loadSlimeTextures(renderer, textures);

    if (loaded)
    {
        play(renderer, textures);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return loaded ? 0 : 1;
}