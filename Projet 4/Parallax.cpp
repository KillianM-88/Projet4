#include "Parallax.h"
#include "Renderer.h" // nécessaire pour loadTexture (déclarée dans Renderer.h)

// width et height sont aussi dans Game.cpp, mais cachés dans son namespace :
// on les redéfinit ici avec les mêmes valeurs que la fenêtre
namespace
{
    constexpr int width = 800;
    constexpr int height = 600;
}

bool drawCalque(SDL_Renderer* rendu, const Calque& plan, double cameraX) {
    double offset = std::fmod(cameraX * plan.factor, width);
    if (offset < 0) offset += width;
    SDL_FRect destination{ static_cast<float>(-offset), 0, width, height };
    if (!SDL_RenderTexture(rendu, plan.texture, nullptr, &destination)) return false;
    destination.x += width;
    return SDL_RenderTexture(rendu, plan.texture, nullptr, &destination);
}

int moveCalque(SDL_Renderer* rendu) {
    std::array<Calque, 5> plans{ {
        {"background1.png", 0.10}, {"background2.png", 0.30},
        {"background3.png", 0.60}, {"background4.png", 1.00},
        {"background5.png", 1.50}
    } };
    const char* base = SDL_GetBasePath();
    if (!base) {
        SDL_Log("Dossier du jeu : %s", SDL_GetError());
        return 1;
    }
    for (auto& plan : plans) {
        const std::string chemin = std::string(base) + "assets/parallax/" + plan.file;
        plan.texture = loadTexture(rendu, chemin.c_str());
        if (!plan.texture) {
            SDL_Log("Chargement de %s : %s", chemin.c_str(), SDL_GetError());
            return 1;
        }
    }

    double cameraX = 0;
    Uint64 precedent = SDL_GetTicksNS();
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE))
                return 0;
        }
        const Uint64 maintenant = SDL_GetTicksNS();
        const double secondes = static_cast<double>(maintenant - precedent) / 1.0e9;
        precedent = maintenant;
        const bool* touches = SDL_GetKeyboardState(nullptr);
        const int direction = touches[SDL_SCANCODE_RIGHT] - touches[SDL_SCANCODE_LEFT];
        cameraX += direction * 200.0 * secondes;

        if (!SDL_RenderClear(rendu)) break;
        bool dessinOK = true;
        for (const auto& plan : plans) {
            if (!drawCalque(rendu, plan, cameraX)) {
                dessinOK = false;
                break;
            }
        }
        if (!dessinOK || !SDL_RenderPresent(rendu)) break;
        SDL_Delay(8);
    }
    SDL_Log("Dessin : %s", SDL_GetError());
    return 1;
}

// Charge les textures des 5 couches (une seule fois, avant la boucle du jeu)
bool loadCalques(SDL_Renderer* rendu, std::array<Calque, 5>& plans) {
    const char* base = SDL_GetBasePath(); // dossier de l'exe
    if (!base) return false;
    for (auto& plan : plans) {
        const std::string chemin = std::string(base) + "assets/parallax/" + plan.file;
        plan.texture = loadTexture(rendu, chemin.c_str());
        if (!plan.texture) return false; // image introuvable : on arrête
    }
    return true;
}

// Dessine les 5 couches dans l'ordre (la 1re au fond, la 5e devant)
bool drawCalques(SDL_Renderer* rendu, const std::array<Calque, 5>& plans, double cameraX) {
    for (const auto& plan : plans) {
        if (!drawCalque(rendu, plan, cameraX)) return false;
    }
    return true;
}

