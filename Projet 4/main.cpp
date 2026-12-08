#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <algorithm>

#include "Player.h"

// Charge une planche une seule fois et indique le fichier en cas d'erreur.
SDL_Texture* loadTexture(SDL_Renderer* renderer, const char* path)
{
    SDL_Texture* texture = IMG_LoadTexture(renderer, path);

    if (texture == nullptr)
    {
        SDL_Log("Failed to load %s: %s", path, SDL_GetError());
        return nullptr;
    }

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    return texture;
}

// Choisit l'animation et aligne le dessin sur les pieds du joueur.
void drawPlayer(SDL_Renderer* renderer, const Player& player, float direction,
    SDL_Texture* idleTexture, SDL_Texture* walkTexture,
    SDL_Texture* jumpTexture)
{
    constexpr float cellSize = 128.0f;
    const Uint64 timeMs = SDL_GetTicks();

    SDL_Texture* currentTexture = idleTexture;
    int frameIndex = static_cast<int>((timeMs / 120) % 8);
    float feetY = cellSize;

    if (!player.isGrounded)
    {
        currentTexture = jumpTexture;

        // Cette valeur correspond à la vitesse de saut dans Player.cpp.
        constexpr float jumpSpeed = 500.0f;
        const float progress = std::clamp(
            (player.velocityY + jumpSpeed) / (2.0f * jumpSpeed),
            0.0f, 1.0f
        );

        frameIndex = static_cast<int>(progress * 12.0f + 0.5f);

        // Le bas du dessin change de hauteur dans les 13 cases de Jump.webp.
        constexpr float jumpFeetY[13] = {
            128, 128, 128, 128, 122, 116, 110,
            106, 111, 126, 128, 128, 128
        };

        feetY = jumpFeetY[frameIndex];
    }
    else if (direction != 0.0f)
    {
        currentTexture = walkTexture;
        frameIndex = static_cast<int>((timeMs / 100) % 8);
    }

    SDL_FRect source{
        frameIndex * cellSize, 0.0f, cellSize, cellSize
    };

    SDL_FRect destination{
        player.bounds.x + (player.bounds.w - cellSize) / 2.0f,
        player.bounds.y + player.bounds.h - feetY,
        cellSize,
        cellSize
    };

    SDL_RenderTexture(renderer, currentTexture, &source, &destination);
}

int main(int, char**)
{
    constexpr int width = 800;
    constexpr int height = 600;
    constexpr float groundHeight = 50.0f;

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

    SDL_Texture* idleTexture = loadTexture(renderer, "assets/sprites/Idle.png");
    SDL_Texture* walkTexture = loadTexture(renderer, "assets/sprites/walk.png");
    SDL_Texture* jumpTexture = loadTexture(renderer, "assets/sprites/Jump.png");

    if (!idleTexture || !walkTexture || !jumpTexture)
    {
        // Détruire le renderer libère aussi ses textures déjà chargées.
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_FRect ground{
        0.0f, height - groundHeight, static_cast<float>(width), groundHeight
    };

    Player player{};
    player.bounds = { 100.0f, ground.y - 32.0f, 40.0f, 32.0f };
    player.isGrounded = true;

    Uint64 previousTicks = SDL_GetTicksNS();
    bool running = true;

    while (running)
    {
        // Un nouvel appui sur Espace déclenche une seule demande de saut.
        bool jumpPressed = false;
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            else if (event.type == SDL_EVENT_KEY_DOWN &&
                event.key.scancode == SDL_SCANCODE_SPACE  &&
                !event.key.repeat)
            {
                jumpPressed = true;
            }
        }

        if (!running)
        {
            break;
        }

        const Uint64 currentTicks = SDL_GetTicksNS();
        const float deltaTime =
            static_cast<float>(currentTicks - previousTicks) / 1'000'000'000.0f;
        previousTicks = currentTicks;

        const bool* keyboard = SDL_GetKeyboardState(nullptr);
        float direction = 0.0f;

        // Cette position physique correspond à Q sur un clavier AZERTY.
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

        movePlayer(player, direction, deltaTime, static_cast<float>(width));
        updateJump(player, jumpPressed, deltaTime, ground.y);

        // Le dessin utilise la position du joueur après le déplacement et le saut.
        SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 105, 85, 75, 255);
        SDL_RenderFillRect(renderer, &ground);

        drawPlayer(renderer, player, direction, idleTexture, walkTexture, jumpTexture);

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyTexture(jumpTexture);
    SDL_DestroyTexture(walkTexture);
    SDL_DestroyTexture(idleTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}