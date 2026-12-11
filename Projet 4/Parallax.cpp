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

