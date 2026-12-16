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
   
    // Gestion des entrées clavier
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

        // Vérifie si le joueur maintient la touche de saut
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

    // Gestion des collisions entre le joueur et les plateformes
    void updatePlayerOnPlatforms(
        Player& player,
        bool jumpPressed,
        bool jumpHeld,
        float deltaTime,
        float groundY,
        const std::vector<Platform>& platforms,
        const std::vector<SDL_FRect>& stairs)
    {
        const float previousFeetY =
            player.bounds.y + player.bounds.h;

        constexpr float tolerance = 0.5f;

        // Vérifie si le joueur possède un support sous ses pieds
        bool hasSupport = previousFeetY >= groundY - tolerance;

        for (const Platform& platform : platforms)
        {
            const SDL_FRect& p = platform.bounds;

            const bool overlapsX =
                player.bounds.x < p.x + p.w &&
                player.bounds.x + player.bounds.w > p.x;

            if (overlapsX &&
                std::abs(previousFeetY - p.y) <= tolerance)
            {
                hasSupport = true;
                break;
            }
        }

        for (const SDL_FRect& stair : stairs)
        {
            const bool overlapsX =
                player.bounds.x < stair.x + stair.w &&
                player.bounds.x + player.bounds.w > stair.x;

            if (overlapsX &&
                std::abs(previousFeetY - stair.y) <= tolerance)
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

        // Gestion du saut variable et de la gravité
        updateJump(
            player,
            jumpPressed,
            jumpHeld,
            deltaTime,
            groundY
        );

        // Le joueur traverse les plateformes pendant la montée
        if (player.velocityY < 0.0f)
        {
            return;
        }

        const float currentFeetY = 
            player.bounds.y + player.bounds.h;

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

		for (const SDL_FRect& stair : stairs)
		{
			const bool overlapsX =
				player.bounds.x < stair.x + stair.w &&
				player.bounds.x + player.bounds.w > stair.x;
			if (overlapsX &&
				previousFeetY <= stair.y + tolerance &&
				currentFeetY >= stair.y &&
				stair.y < landingY)
			{
				landingY = stair.y;
				landedOnPlatform = true;
			}
		}

        // Atterrissage sur une plateforme
        if (landedOnPlatform)
        {
            player.bounds.y = landingY - player.bounds.h;
            player.velocityY = 0.0f;
            player.isGrounded = true;
            player.jumpHoldTimer = 0.0f;
        }
    }

    // Boucle principale du jeu
    void play(SDL_Renderer* renderer,
        const SlimeTextures& textures,
        const EnemyTextures& enemyTextures)
    {
        // Initialisation du sol
        Ground ground{};

        ground.bounds = {
            0.0f,
            height - ground.height,
            static_cast<float>(width),
            ground.height
        };

        if (!loadGroundTexture(renderer, ground))
        {
            SDL_Log("Erreur de chargement du sol");
            return;
        }

        // Initialisation du joueur
        Player player{};

        player.bounds = {
            0.0f,
            ground.bounds.y - 32.0f,
            40.0f,
            32.0f
        };

        player.isGrounded = true;

        // Initialisation des cinq couches du parallax
        std::array<Layer, 5> layers{ {
            { "background1.png", 0.10 },
            { "background2.png", 0.30 },
            { "background3.png", 0.60 },
            { "background4.png", 1.00 },
            { "background5.png", 1.50 }
        } };

        if (!loadLayers(renderer, layers))
        {
            SDL_Log("Erreur de chargement du parallax");
            return;
        }

        // Chargement des apparitions des ennemis
        std::vector<EnemySpawn> spawns;

        if (!loadEnemySpawns("assets/levels/level01.txt", spawns))
        {
            return;
        }

        SDL_Log("Enemy spawns loaded: %d",
            static_cast<int>(spawns.size()));

        // Chargement des plateformes
        std::vector<Platform> platforms;

        if (!loadPlatforms("assets/levels/level01.txt", platforms))
        {
            return;
        }

		SDL_Texture* platformTexture = loadPlatformTexture(renderer);
		if (!platformTexture)
		{
			SDL_Log("Erreur de chargement de la texture des plateformes");
			return;
		}

        SDL_Log("Platforms loaded: %d",
            static_cast<int>(platforms.size()));

        // Chargement des escaliers

        std::vector<SDL_FRect> stairs;
		constexpr float width_stairs = 64.0f;
		constexpr float height_stairs = 32.0f;

		if (!loadStairs("assets/levels/level01.txt", ground.bounds.y, stairs))
        {
            return;
        }

        SDL_Texture* stairsTexture = loadStairsTexture(renderer);
        if (!stairsTexture)
        {
            SDL_Log("Erreur de chargement de la texture des escaliers");
            return;
        }

        // Chargement de la porte
        SDL_Texture* doorTexture = loadDoorTexture(renderer);
		const float levelendX = stairs.back().x + stairs.back().w;
		SDL_FRect doorBounds = { levelendX - 64.0f, stairs.back().y - 64.0f, 64.0f, 64.0f};
        if (!doorTexture)
        {
            SDL_Log("Erreur de chargement de la texture des portes");
            return;
        }

        // Initialisation des différents tableaux dynamiques
        std::size_t nextSpawnIndex = 0;

        std::vector<Enemy> enemies;
        std::vector<Projectile> projectiles;
        std::vector<Projectile> enemyProjectiles;

        Uint64 previousTicks = SDL_GetTicksNS();

        while (true)
        {
            // Gestion des entrées
            float direction = 0.0f;
            bool jumpPressed = false;
            bool jumpHeld = false;
            bool shootPressed = false;

            if (!readInput(direction, jumpPressed,
                jumpHeld, shootPressed))
            {
                break;
            }

            // Calcul du temps entre deux images
            const Uint64 currentTicks = SDL_GetTicksNS();

            const float deltaTime =
                static_cast<float>(currentTicks - previousTicks)
                / 1'000'000'000.0f;

            previousTicks = currentTicks;

            // Gestion du temps d'invincibilité
            if (player.invincibilityTimer > 0.0f)
            {
                player.invincibilityTimer -= deltaTime;
            }

            // Mémorisation de la direction du joueur
            if (direction != 0.0f)
            {
                player.facingX = direction;
            }

            // Déplacement horizontal du joueur
            movePlayer(
                player,
                direction,
                deltaTime,
                levelendX
            );

            // Gestion du saut et des plateformes
            updatePlayerOnPlatforms(
                player,
                jumpPressed,
                jumpHeld,
                deltaTime,
                ground.bounds.y,
                platforms,
				stairs
            );

            // Centrage de la caméra sur le joueur
            const double cameraX =
                std::min(static_cast<double>(levelendX - width), 
                    std::max(0.0, player.bounds.x + player.bounds.w / 2.0 - width / 2.0));

            const float cameraRight =
                static_cast<float>(cameraX + width);

            // Apparition des ennemis selon le défilement de la caméra
            while (nextSpawnIndex < spawns.size() &&
                cameraRight >= spawns[nextSpawnIndex].distance)
            {
                const EnemySpawn& spawn = spawns[nextSpawnIndex];

                ++nextSpawnIndex;

                // Recherche de la plateforme associée à l'ennemi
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
                    SDL_Log("Unknown platform: %s",
                        spawn.platformId.c_str());

                    continue;
                }

                // Taille adaptée au sprite de la chauve-souris
                constexpr float enemySize = 64.0f;

                const SDL_FRect& p = support->bounds;

                // Création de l'ennemi
                Enemy newEnemy{};

                newEnemy.type = spawn.type;
                newEnemy.species = EnemySpecies::Bat;

                constexpr float width_rect = 36.0f;
                constexpr float height_rect = 28.0f;

                if (p.w < width_rect)
                {
                    SDL_Log("Platform too narrow for enemy: %s",
                        support->id.c_str());

                    continue;
                }

                // Limites de déplacement sur la plateforme
                newEnemy.patrolLeft = p.x;
                newEnemy.patrolRight = p.x + p.w - width_rect;
                newEnemy.patrolsPlatform = true;

                // Position d'apparition de l'ennemi
                const float spawnX = std::clamp(
                    cameraRight,
                    newEnemy.patrolLeft,
                    newEnemy.patrolRight
                );

                newEnemy.bounds = {
                    spawnX,
                    p.y - height_rect,
                    width_rect,
                    height_rect
                };

                // Évite que l'ennemi oscillant traverse sa plateforme
                if (newEnemy.type == EnemyType::Oscillating)
                {
                    newEnemy.bounds.y -= 50.0f;
                }

                newEnemy.startY = newEnemy.bounds.y;

                enemies.push_back(newEnemy);

                SDL_Log("Spawn triggered at %d", spawn.distance);
            }

            // Mise à jour de tous les ennemis
            for (Enemy& enemy : enemies)
            {
                if (enemy.isAlive)
                {
                    updateEnemy(
                        enemy,
                        deltaTime,
                        player.bounds,
                        enemyProjectiles
                    );

                    // Patrouille entre les deux bords de la plateforme
                    if (enemy.patrolsPlatform)
                    {
                        if (enemy.velocityX < 0.0f &&
                            enemy.bounds.x <= enemy.patrolLeft)
                        {
                            enemy.bounds.x = enemy.patrolLeft;
                            enemy.velocityX = -enemy.velocityX;
                        }
                        else if (enemy.velocityX > 0.0f &&
                            enemy.bounds.x >= enemy.patrolRight)
                        {
                            enemy.bounds.x = enemy.patrolRight;
                            enemy.velocityX = -enemy.velocityX;
                        }
                    }
                }
            }

            // Mise à jour des projectiles ennemis
            for (auto it = enemyProjectiles.begin();
                it != enemyProjectiles.end(); )
            {
                updateProjectile(*it, deltaTime);

                // Collision entre un projectile ennemi et le joueur
                if (SDL_HasRectIntersectionFloat(
                    &it->bounds, &player.bounds))
                {
                    if (player.health > 0 &&
                        player.invincibilityTimer <= 0.0f)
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

            // Création d'un projectile du joueur
            if (shootPressed)
            {
                constexpr float shotSize = 8.0f;
                constexpr float shotSpeed = 320.0f;

                const bool* keyboard = SDL_GetKeyboardState(nullptr);

                float aimY = 0.0f;

                // Gestion des tirs en diagonale
                if (keyboard[SDL_SCANCODE_UP])
                {
                    aimY = -1.0f;
                }
                else if (keyboard[SDL_SCANCODE_DOWN])
                {
                    aimY = 1.0f;
                }

                // Le tir part du côté où regarde le joueur
                float startX = player.bounds.x + player.bounds.w;

                if (player.facingX < 0.0f)
                {
                    startX = player.bounds.x - shotSize;
                }

                const float startY =
                    player.bounds.y +
                    (player.bounds.h - shotSize) / 2.0f;

                // Conservation de la vitesse en diagonale
                float axisSpeed = shotSpeed;

                if (aimY != 0.0f)
                {
                    axisSpeed *= 0.70710678f;
                }

                Projectile projectile{};

                projectile.bounds = {
                    startX,
                    startY,
                    shotSize,
                    shotSize
                };

                projectile.velocityX = player.facingX * axisSpeed;
                projectile.velocityY = aimY * axisSpeed;

                projectiles.push_back(projectile);
            }

            // Mise à jour des projectiles du joueur
            for (auto it = projectiles.begin();
                it != projectiles.end(); )
            {
                updateProjectile(*it, deltaTime);

                // Rebond du projectile sur le sol
                if (it->velocityY > 0.0f &&
                    it->bounds.y + it->bounds.h >= ground.bounds.y)
                {
                    it->bounds.y = ground.bounds.y - it->bounds.h;
                    it->velocityY = -it->velocityY;
                }

                bool hitEnemy = false;

                // Collision entre un projectile et les ennemis
                for (Enemy& enemy : enemies)
                {
                    if (enemy.isAlive &&
                        SDL_HasRectIntersectionFloat(
                            &it->bounds, &enemy.bounds))
                    {
                        --enemy.health;

                        enemy.isAlive = enemy.health > 0;

                        // Ajout du score après la mort d'un ennemi
                        if (!enemy.isAlive)
                        {
                            player.score += 100;

                            SDL_Log("Score: %d", player.score);
                        }

                        hitEnemy = true;

                        // Un projectile ne touche qu'un seul ennemi
                        break;
                    }
                }

                // Suppression du projectile après collision
                if (hitEnemy)
                {
                    it = projectiles.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // Collision directe entre le joueur et les ennemis
            if (player.health > 0 &&
                player.invincibilityTimer <= 0.0f)
            {
                for (const Enemy& enemy : enemies)
                {
                    if (enemy.isAlive &&
                        SDL_HasRectIntersectionFloat(
                            &player.bounds, &enemy.bounds))
                    {
                        --player.health;

                        player.invincibilityTimer = 1.0f;

                        SDL_Log("Player health: %d", player.health);

                        break;
                    }
                }
            }

			// Vérification de la collision entre le joueur et la porte
			if (SDL_HasRectIntersectionFloat(&player.bounds, &doorBounds) &&
				player.isGrounded)
			{
				SDL_Log("Level completed!");
				break;
			}

            // Arrêt du jeu lorsque le joueur meurt
            if (player.health <= 0)
            {
                break;
            }

            // Affichage de toute la scène
            drawScene(
                renderer,
                ground,
                platforms,
                platformTexture,
                stairs,
                stairsTexture,
                doorBounds,
                doorTexture,
                player,
                enemies,
                projectiles,
                enemyProjectiles,
                direction,
                textures,
                enemyTextures,
                layers,
                cameraX
            );

            SDL_Delay(16);
        }
    }
}

// Initialisation et lancement du jeu
int Game::run()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(
        "Super Slime Bros",
        width,
        height,
        0,
        &window,
        &renderer))
    {
        SDL_Log("Window creation failed: %s", SDL_GetError());

        SDL_Quit();

        return 1;
    }

    // Chargement des textures du joueur et des ennemis
    SlimeTextures textures{};
    EnemyTextures enemyTextures{};

    const bool loaded = loadSlimeTextures(renderer, textures);
    const bool enemyLoaded = loadEnemyTextures(renderer, enemyTextures);

    if (loaded && enemyLoaded)
    {
        play(renderer, textures, enemyTextures);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return loaded && enemyLoaded ? 0 : 1;
}