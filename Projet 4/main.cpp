#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include "Player.h"

int main(int, char**)
{
    constexpr int width = 800;
    constexpr int height = 600;

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer("Shoot em up", width, height,
        0, &window, &renderer))
    {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Le sol occupe les 50 derniers pixels de la fenêtre.
    constexpr float groundHeight = 50.0f;
    SDL_FRect ground{ 0.0f, height - groundHeight,
                      static_cast<float>(width), groundHeight };

    Player player;
    player.bounds = { 100.0f, ground.y - 32.0f, 40.0f, 32.0f };

    Uint64 previousTicks = SDL_GetTicksNS();
    bool running = true;
	bool jumpPressed = false;

	SDL_Texture* slimeTexture = IMG_LoadTexture(renderer, "assets/sprites/Idle.png");

	if (slimeTexture == nullptr)
	{
		SDL_Log("Failed to load texture: %s", SDL_GetError());
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

    while (running)
    {
		bool jumpPressed = false;
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
			if (event.type == SDL_EVENT_KEY_DOWN &&
                event.key.scancode == SDL_SCANCODE_SPACE &&
				!event.key.repeat)
			{
				jumpPressed = true;
			}
        }

        if (!running)
        {
            break;
        }

        // Convertit le temps écoulé entre deux images en secondes.
        const Uint64 currentTicks = SDL_GetTicksNS();
        const float deltaTime =
            static_cast<float>(currentTicks - previousTicks) / 1'000'000'000.0f;
        previousTicks = currentTicks;

        const bool* keyboard = SDL_GetKeyboardState(nullptr);
        float direction = 0.0f;

        // Sur un clavier AZERTY, cette position correspond à la touche Q.
        if (keyboard[SDL_SCANCODE_A])
        {
            direction -= 1.0f;
        }

        if (keyboard[SDL_SCANCODE_D])
        {
            direction += 1.0f;
        }

        movePlayer(player, direction, deltaTime, static_cast<float>(width));
		updateJump(player, jumpPressed, deltaTime, ground.y);

        SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 105, 85, 75, 255);
        SDL_RenderFillRect(renderer, &ground);

        // Passe à l’image suivante toutes les 120 millisecondes.
        constexpr int frameCount = 8;
        constexpr int cellWidth = 128;
        const int frameIndex = static_cast<int>((SDL_GetTicks() / 120) % frameCount);

        // Découpe le slime visible à l’intérieur de la case actuelle.
        SDL_FRect source{
            static_cast<float>(frameIndex * cellWidth + 38),
            96.0f,
            48.0f,
            32.0f
        };

        // Centre le dessin sur le joueur et aligne ses pieds sur le bas de sa hitbox.
        SDL_FRect destination{
            player.bounds.x + (player.bounds.w - source.w) / 2.0f,
            player.bounds.y + player.bounds.h - source.h,
            source.w,
            source.h
        };

        SDL_RenderTexture(renderer, slimeTexture, &source, &destination);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_DestroyTexture(slimeTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}