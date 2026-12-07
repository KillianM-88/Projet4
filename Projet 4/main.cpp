#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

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

        SDL_SetRenderDrawColor(renderer, 90, 220, 130, 255);
        SDL_RenderFillRect(renderer, &player.bounds);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}