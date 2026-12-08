
#pragma once
class Parallax
{
};


#pragma once // évite d'inclure ce fichier deux fois (sinon Calque serait défini 2 fois)
#include <SDL3/SDL.h>
#include <array>
#include <cmath>
#include <string>
// On n'inclut JAMAIS un .cpp (Game.cpp / Renderer.cpp) : ils sont déjà compilés, ça créait des doublons.
// Renderer.h n'est plus inclus ici : il inclut déjà Parallax.h, sinon les deux s'inclueraient en boucle.

struct Calque {
    const char* file;
    double factor;
    SDL_Texture* texture = nullptr;
};

bool drawCalque(SDL_Renderer* rendu, const Calque& plan, double cameraX);
int moveCalque(SDL_Renderer* rendu);
// Charge les 5 images une seule fois, avant la boucle du jeu
bool loadCalques(SDL_Renderer* rendu, std::array<Calque, 5>& plans);
// Dessine les 5 couches, à appeler à chaque image
bool drawCalques(SDL_Renderer* rendu, const std::array<Calque, 5>& plans, double cameraX);

