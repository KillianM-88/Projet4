#include "Game.h"
#include "Player.h"
#include "Renderer.h"
#include "Enemy.h"
#include "Projectile.h"
#include "Parallax.h"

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


        // Les 5 couches du parallax, avec leur vitesse de défilement
        std::array<Layer, 5> layers{ {
            {"background1.png", 0.10}, {"background2.png", 0.30},
            {"background3.png", 0.60}, {"background4.png", 1.00},
            {"background5.png", 1.50}
        } };
        // Chargées une seule fois ici, pas à chaque image
        if (!loadLayers(renderer, layers))

        Enemy enemy{};
        enemy.bounds = { 700.0f, ground.y - 32.0f, 32.0f, 32.0f };

        // Chaque couche possède sa propre vitesse de défilement.
        std::array<Calque, 5> plans{ {
            {"background1.png", 0.10},
            {"background2.png", 0.30},
            {"background3.png", 0.60},
            {"background4.png", 1.00},
            {"background5.png", 1.50}
        } };

        if (!loadCalques(renderer, plans))

        {
            return;
        }

        double cameraX = 0.0;

        Uint64 previousTicks = SDL_GetTicksNS();

		std::vector<Projectile> projectiles;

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



            movePlayer(player, direction, deltaTime, static_cast<float>(width));
            updateJump(player, jumpPressed, deltaTime, ground.y);
			updateEnemy(enemy, deltaTime);


            // La caméra bouge avec A/D, 200 = vitesse (à changer si tu veux)
            cameraX += direction * 200.0 * deltaTime;
            
            drawScene(renderer, ground, player, direction, textures, layers, cameraX);

            if (shootPressed)
            {
                constexpr float shotSize = 8.0f;

                Projectile projectile{};
                projectile.bounds = {
                    player.bounds.x + player.bounds.w,
                    player.bounds.y + (player.bounds.h - shotSize) / 2.0f,
                    shotSize,
                    shotSize
                };

                projectiles.push_back(projectile);
            }

            for (Projectile& projectile : projectiles)
            {
                updateProjectile(projectile, deltaTime);
            }

            cameraX += direction * 200.0 * deltaTime;
            drawScene(renderer, ground, player, enemy, projectiles,
                direction, textures, plans, cameraX);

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

    if (!SDL_CreateWindowAndRenderer("Shoot em up", width, height, 0,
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

    // SDL libère aussi les textures associées au renderer.
    const int result = moveLayer(renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return loaded ? 0 : 1;
}