#include "Game.h"
#include "Player.h"
#include "Renderer.h"
#include "Enemy.h"
#include "Projectile.h"
#include "Parallax.h"
#include"Level.h"

#include <vector>


namespace
{
    constexpr int width = 800;
    constexpr int height = 600;

    bool readInput(float& direction, bool& jumpPressed, bool& shootPressed)
    {
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                return false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN &&
                event.key.scancode == SDL_SCANCODE_SPACE &&
                !event.key.repeat)
            {
                jumpPressed = true;
            }

			if (event.type == SDL_EVENT_KEY_DOWN &&
				event.key.scancode == SDL_SCANCODE_F&&
                !event.key.repeat)
			{
				shootPressed = true;
			}
        }

        const bool* keyboard = SDL_GetKeyboardState(nullptr);

        // Sur un clavier AZERTY, ces positions correspondent à Q, D et Z.
        if (keyboard[SDL_SCANCODE_A])
        {
            direction -= 1.0f;
        }

        if (keyboard[SDL_SCANCODE_D])
        {
            direction += 1.0f;
        }

        if (keyboard[SDL_SCANCODE_W])
        {
            jumpPressed = true;
        }

        return true;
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

        Enemy enemy{};
        enemy.bounds = { 700.0f, ground.y - 32.0f, 32.0f, 32.0f };
        enemy.startY = enemy.bounds.y;
		if (!parseEnemyType("aimed", enemy.type))
        {
			SDL_Log("Unknown enemy type");
            return;
        }

       

        // Les 5 couches du parallax, avec leur vitesse de défilement
        std::array<Layer, 5> layers{ {
            {"background1.png", 0.10}, {"background2.png", 0.30},
            {"background3.png", 0.60}, {"background4.png", 1.00},
            {"background5.png", 1.50}
        } };
        // Chargées une seule fois ici, pas à chaque image
        if (!loadLayers(renderer, layers))
        {
            return;
        }

        double cameraX = 0.0;
        Uint64 previousTicks = SDL_GetTicksNS();

		std::vector<Projectile> projectiles;
		std::vector<Projectile> enemyProjectiles;

        enemy.type = EnemyType::Aimed;

        std::vector<EnemySpawn> spawns;

        if (!loadEnemySpawns("assets/levels/level01.txt", spawns))
        {
            return;
        }

        SDL_Log("Enemy spawns loaded: %d", static_cast<int>(spawns.size()));

        while (true)
        {

            float direction = 0.0f;
            bool jumpPressed = false;
            bool shootPressed = false;

            if (!readInput(direction, jumpPressed, shootPressed))
            {
                break;
            }

            const Uint64 currentTicks = SDL_GetTicksNS();

            const float deltaTime =
                static_cast<float>(currentTicks - previousTicks) / 1'000'000'000.0f;
            previousTicks = currentTicks;


			if (direction != 0.0f)
			{
				player.facingX = direction;
			}

            movePlayer(player, direction, deltaTime, static_cast<float>(width));
            updateJump(player, jumpPressed, deltaTime, ground.y);

			if (enemy.isAlive)
			{
				updateEnemy(enemy, deltaTime, player.bounds, enemyProjectiles);
			}

            for (auto it = enemyProjectiles.begin(); it != enemyProjectiles.end(); )
            {
                it->bounds.x += it->velocityX * deltaTime;
                it->bounds.y += it->velocityY * deltaTime;

                if (SDL_HasRectIntersectionFloat(&it->bounds, &player.bounds))
                {
                    SDL_Log("Enemy shot hit | HP: %d | Invincibility: %.2f",
                        player.health, player.invincibilityTimer);

                    if (player.health > 0 && player.invincibilityTimer <= 0.0f)
                    {
                        --player.health;
						SDL_Log("Player health : %d", player.health);
                        player.invincibilityTimer = 1.0f;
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

               // Le tir part du bord du slime la ou il regarde
				float startX = player.bounds.x + player.bounds.w;
				if (player.facingX < 0.0f)
				{
					startX = player.bounds.x - shotSize;
				}

                const float startY = player.bounds.y + (player.bounds.h - shotSize) / 2.0f;

				// en diagonale on garde la meme vitesse que a l'horizonale

				float axisSpeed = shotSpeed;
				if (aimY != 0.0f)
				{
					axisSpeed *= 0.70710678f; // 1/ racine(2)
				}

				Projectile projectile{};
				projectile.bounds = { startX, startY, shotSize, shotSize };
				projectile.velocityX = player.facingX * axisSpeed;
				projectile.velocityY = aimY * axisSpeed;
				projectiles.push_back(projectile);
				projectile.velocityY = -projectile.velocityY; // Inverser la direction verticale pour correspondre à l'orientation de l'écran
            }

            for (auto it = projectiles.begin(); it != projectiles.end(); )
            {
                updateProjectile(*it, deltaTime);

               if (it->velocityY > 0.0f && it->bounds.y + it->bounds.h >= ground.y)
				{
				   it->bounds.y = ground.y - it->bounds.h;
				   it->velocityY = -it->velocityY; // Inverser la direction verticale pour rebondir
				}

				if (enemy.isAlive && SDL_HasRectIntersectionFloat(&it->bounds, &enemy.bounds))
				{
                    --enemy.health;
					enemy.isAlive = enemy.health > 0;
					it = projectiles.erase(it);
				}
                else
                {
					++it;
                }
            }

            if (player.invincibilityTimer > 0.0f)
            {
                player.invincibilityTimer -= deltaTime;
            }
            
            if (enemy.isAlive && player.invincibilityTimer <= 0.0f && 
                SDL_HasRectIntersectionFloat(&player.bounds, &enemy.bounds))
            {
                
                --player.health;
                player.invincibilityTimer = 1.0f; // 1 seconde d'invincibilité après avoir été touché

				SDL_Log("Player health : %d", player.health);

            };
			if (player.health == 0)
			{
				// Le joueur est mort, on peut quitter la boucle de jeu
				break;
			}

            // Centre la caméra sur le milieu du joueur :
            // (player.bounds.x + player.bounds.w / 2.0f) = centre du slime dans le monde
            // - (width / 2.0f) = recule le bord gauche de la caméra de la moitié de l'écran (400 px)

            cameraX = player.bounds.x + (player.bounds.w / 2.0f) - (static_cast<float>(width) / 2.0f);
            drawScene(renderer, ground, player, enemy, projectiles, enemyProjectiles,
                direction, textures, layers, cameraX);
      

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

    SlimeTextures textures;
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