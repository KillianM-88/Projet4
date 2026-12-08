
#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <string>
#include "Renderer.h"

struct Calque {
    const char* file;
    double factor;
    SDL_Texture* texture = nullptr;
};

bool drawCalque(SDL_Renderer* rendu, const Calque& plan, double cameraX);
int moveCalque(SDL_Renderer* rendu);