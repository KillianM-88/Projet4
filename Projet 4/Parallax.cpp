#include "Parallax.h"
#include "Renderer.h" // nécessaire pour loadTexture (déclarée dans Renderer.h)

// width et height sont aussi dans Game.cpp, mais cachés dans son namespace :
// on les redéfinit ici avec les mêmes valeurs que la fenêtre
namespace
{
    constexpr int width = 800;
    constexpr int height = 600;
}

bool drawLayer(SDL_Renderer* renderer, const Layer& layer, double cameraX) {
    double offset = std::fmod(cameraX * layer.factor, width);
    if (offset < 0) offset += width;
    offset = std::floor(offset);
    SDL_FRect destination{ static_cast<float>(-offset), 0, width, height };
    if (!SDL_RenderTexture(renderer, layer.texture, nullptr, &destination)) return false;
    destination.x += width;
    return SDL_RenderTexture(renderer, layer.texture, nullptr, &destination);
}

int moveLayer(SDL_Renderer* renderer) {
    std::array<Layer, 5> layers{ {
        {"background1.png", 0.10}, {"background2.png", 0.30},
        {"background3.png", 0.60}, {"background4.png", 1.00},
        {"background5.png", 1.50}
    } };
    const char* base = SDL_GetBasePath();
    if (!base) {
        SDL_Log("Game directory: %s", SDL_GetError());
        return 1;
    }
    for (auto& layer : layers) {
        const std::string path = std::string(base) + "assets/parallax/" + layer.file;
        layer.texture = loadTexture(renderer, path.c_str());
        if (!layer.texture) {
            SDL_Log("Loading %s: %s", path.c_str(), SDL_GetError());
            return 1;
        }
    }

    double cameraX = 0;
    Uint64 previous = SDL_GetTicksNS();
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE))
                return 0;
        }
        const Uint64 now = SDL_GetTicksNS();
        const double seconds = static_cast<double>(now - previous) / 1.0e9;
        previous = now;
        const bool* keys = SDL_GetKeyboardState(nullptr);
        const int direction = keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT];
        cameraX += direction * 200.0 * seconds;

        if (!SDL_RenderClear(renderer)) break;
        bool drawOK = true;
        for (const auto& layer : layers) {
            if (!drawLayer(renderer, layer, cameraX)) {
                drawOK = false;
                break;
            }
        }
        if (!drawOK || !SDL_RenderPresent(renderer)) break;
        SDL_Delay(8);
    }
    SDL_Log("Draw: %s", SDL_GetError());
    return 1;
}

// Charge les textures des 5 couches (une seule fois, avant la boucle du jeu)
bool loadLayers(SDL_Renderer* renderer, std::array<Layer, 5>& layers) {
    const char* base = SDL_GetBasePath(); // dossier de l'exe
    if (!base) return false;
    for (auto& layer : layers) {
        const std::string path = std::string(base) + "assets/parallax/" + layer.file;
        layer.texture = loadTexture(renderer, path.c_str());
        if (!layer.texture) return false; // image introuvable : on arrête
    }
    return true;
}

// Dessine les 5 couches dans l'ordre (la 1re au fond, la 5e devant)
bool drawLayers(SDL_Renderer* renderer, const std::array<Layer, 5>& layers, double cameraX) {
    for (const auto& layer : layers) {
        if (!drawLayer(renderer, layer, cameraX)) return false;
    }
    return true;
}

