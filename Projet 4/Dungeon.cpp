#include "Dungeon.h"
#include <algorithm>
#include <cmath>

float calculateDungeonProgress(float playerX)
{
    constexpr float transitionStart = 800.0f;
    constexpr float transitionEnd = 2600.0f;

    const float transitionLength =
        transitionEnd - transitionStart;

    const float progress =
        (playerX - transitionStart) / transitionLength;

    return std::clamp(progress, 0.0f, 1.0f);

    const Uint8 alpha = static_cast<Uint8>(progress * 255.0f);
}

void drawDungeon(
    SDL_Renderer* renderer,
    SDL_Texture* dungeonTexture,
    double cameraX,
    float playerX)
{
    // Calcul de la progression du donjon
    const float progress = calculateDungeonProgress(playerX);

    if (progress <= 0.0f || dungeonTexture == nullptr)
    {
        return;
    }

    // Gestion de la transparence
    const Uint8 alpha =
        static_cast<Uint8>(progress * 255.0f);

    SDL_SetTextureBlendMode(
        dungeonTexture,
        SDL_BLENDMODE_BLEND
    );

    SDL_SetTextureAlphaMod(dungeonTexture, alpha);

    // Assombrissement du décor
    SDL_SetTextureColorMod(
        dungeonTexture,
        175, 175, 195
    );

    constexpr float tileSize = 16.0f;
    constexpr float displaySize = 48.0f;

    // Défilement du mur avec un effet de parallaxe
    const float scroll =
        static_cast<float>(cameraX) * 0.5f;

    const int firstColumn =
        static_cast<int>(std::floor(scroll / displaySize));

    // Construction du mur
    for (int row = 0; row < 13; ++row)
    {
        for (int col = firstColumn;
            col < firstColumn + 18; ++col)
        {
            const float x =
                col * displaySize - scroll;

            const float y =
                row * displaySize;

            // Variation fixe des briques
            const int variation =
                (col * 7 + row * 13 + col * row) % 5;

            int tileX = 8;
            int tileY = 2;

            if (variation == 0)
            {
                tileX = 9;
                tileY = 2;
            }
            else if (variation == 1)
            {
                tileX = 8;
                tileY = 3;
            }
            else if (variation == 2)
            {
                tileX = 9;
                tileY = 3;
            }
            else if (variation == 3)
            {
                tileX = 8;
                tileY = 5;
            }

            // Sélection de la texture
            SDL_FRect source{
                tileX * tileSize,
                tileY * tileSize,
                tileSize,
                tileSize
            };

            // Position à l'écran
            SDL_FRect destination{
                x,
                y,
                displaySize,
                displaySize
            };

            SDL_RenderTexture(
                renderer,
                dungeonTexture,
                &source,
                &destination
            );
        }
    }

    // Rétablissement des couleurs pour les décorations
    SDL_SetTextureColorMod(
        dungeonTexture,
        255, 255, 255
    );

    // Décorations du donjon
    for (int i = 0; i < 10; ++i)
    {
        const float decorationX =
            i * 384.0f - scroll;

        // Ignorer les décorations hors écran
        if (decorationX < -150.0f ||
            decorationX > 800.0f)
        {
            continue;
        }

        // Lampe murale
        SDL_FRect lampSource{
            160.0f,
            16.0f,
            32.0f,
            32.0f
        };

        SDL_FRect lampDestination{
            decorationX,
            110.0f,
            96.0f,
            96.0f
        };

        SDL_RenderTexture(
            renderer,
            dungeonTexture,
            &lampSource,
            &lampDestination
        );

        // Grille de prison
        SDL_FRect gridSource{
            160.0f,
            48.0f,
            32.0f,
            32.0f
        };

        SDL_FRect gridDestination{
            decorationX + 30.0f,
            260.0f,
            96.0f,
            96.0f
        };

        SDL_RenderTexture(
            renderer,
            dungeonTexture,
            &gridSource,
            &gridDestination
        );
    }
    // ==========================================
// PILIERS DU DONJON
// ==========================================

// Défilement légèrement plus rapide que le mur
    const float pillarScroll =
        static_cast<float>(cameraX) * 0.7f;

    SDL_SetTextureColorMod(
        dungeonTexture,
        150, 150, 175
    );

    for (int i = 0; i < 12; ++i)
    {
        const float pillarX =
            i * 384.0f - pillarScroll;

        // Ignorer les piliers hors écran
        if (pillarX < -96.0f || pillarX > 800.0f)
        {
            continue;
        }

        // Construction verticale du pilier
        for (int j = 0; j < 12; ++j)
        {
            SDL_FRect pillarSource{
                16.0f,
                32.0f,
                16.0f,
                16.0f
            };

            SDL_FRect pillarDestination{
                pillarX,
                j * 48.0f,
                48.0f,
                48.0f
            };

            SDL_RenderTexture(
                renderer,
                dungeonTexture,
                &pillarSource,
                &pillarDestination
            );
        }

        // Partie supérieure du pilier
        SDL_FRect topSource{
            16.0f,
            16.0f,
            48.0f,
            16.0f
        };

        SDL_FRect topDestination{
            pillarX - 12.0f,
            0.0f,
            72.0f,
            32.0f
        };

        SDL_RenderTexture(
            renderer,
            dungeonTexture,
            &topSource,
            &topDestination
        );

        // Base du pilier
        SDL_FRect bottomSource{
            16.0f,
            48.0f,
            48.0f,
            16.0f
        };

        SDL_FRect bottomDestination{
            pillarX - 12.0f,
            504.0f,
            72.0f,
            48.0f
        };

        SDL_RenderTexture(
            renderer,
            dungeonTexture,
            &bottomSource,
            &bottomDestination
        );
    }

    // ==========================================
    // CHAINES SUSPENDUES
    // ==========================================

    SDL_SetTextureColorMod(
        dungeonTexture,
        210, 210, 225
    );

    for (int i = 0; i < 12; ++i)
    {
        const float chainX =
            i * 384.0f - pillarScroll + 48.0f;

        // Ignorer les chaînes hors écran
        if (chainX < -336.0f || chainX > 800.0f)
        {
            continue;
        }

        // Alternance de la longueur des chaînes
        const float chainHeight =
            (i % 2 == 0) ? 110.0f : 150.0f;

        SDL_FRect chainSource{
            64.0f,
            192.0f,
            48.0f,
            16.0f
        };

        SDL_FRect chainDestination{
            chainX,
            0.0f,
            336.0f,
            chainHeight
        };

        SDL_RenderTexture(
            renderer,
            dungeonTexture,
            &chainSource,
            &chainDestination
        );
    }

    // Rétablissement des couleurs normales
    SDL_SetTextureColorMod(
        dungeonTexture,
        255, 255, 255
    );

    // Rétablissement de la transparence
    SDL_SetTextureAlphaMod(dungeonTexture, 255);
}

// Affichage du sol en pierre du donjon
void drawDungeonGround(
    SDL_Renderer* renderer,
    SDL_Texture* dungeonTexture,
    const SDL_FRect& groundBounds,
    const std::vector<Gap>& gaps,
    double cameraX,
    float playerX)
{
    // Progression de la transition vers le donjon
    const float progress = calculateDungeonProgress(playerX);

    if (progress <= 0.0f || dungeonTexture == nullptr)
    {
        return;
    }

    // Transparence progressive
    const Uint8 alpha =
        static_cast<Uint8>(progress * 255.0f);

    SDL_SetTextureBlendMode(
        dungeonTexture,
        SDL_BLENDMODE_BLEND
    );

    SDL_SetTextureAlphaMod(dungeonTexture, alpha);

    // Dimensions des tuiles
    constexpr float tileSize = 16.0f;
    constexpr float displaySize = 48.0f;
    constexpr float borderHeight = 12.0f;

    const float camera = static_cast<float>(cameraX);

    // Première colonne visible
    const int firstColumn =
        static_cast<int>(std::floor(camera / displaySize));

    // Parcours des tuiles visibles
    for (int col = firstColumn;
        col < firstColumn + 18; ++col)
    {
        const float worldX = col * displaySize;
        const float tileRight = worldX + displaySize;

        float visibleStart = worldX;

        // Parcours des trous et de la fin de la tuile
        for (std::size_t i = 0; i <= gaps.size(); ++i)
        {
            float visibleEnd = tileRight;

            if (i < gaps.size())
            {
                const Gap& gap = gaps[i];

                const float gapLeft = gap.x;
                const float gapRight = gap.x + gap.width;

                // Le trou ne touche pas cette tuile
                if (gapRight <= visibleStart ||
                    gapLeft >= tileRight)
                {
                    continue;
                }

                visibleEnd = std::min(tileRight, gapLeft);
            }

            // Largeur de la partie visible
            const float visibleWidth =
                visibleEnd - visibleStart;

            if (visibleWidth > 0.0f)
            {
                // Adaptation de la découpe à la texture
                const float sourceOffset =
                    (visibleStart - worldX) / displaySize
                    * tileSize;

                const float sourceWidth =
                    visibleWidth / displaySize * tileSize;

                // Position horizontale à l'écran
                const float screenX = visibleStart - camera;

                // Variation des briques
                const int variation = col % 3;

                float brickX = 128.0f;
                float brickY = 32.0f;

                if (variation == 1)
                {
                    brickX = 144.0f;
                }
                else if (variation == 2)
                {
                    brickY = 48.0f;
                }

                // Partie inférieure du sol
                SDL_FRect brickSource{
                    brickX + sourceOffset,
                    brickY,
                    sourceWidth,
                    tileSize
                };

                SDL_FRect brickDestination{
                    screenX,
                    groundBounds.y + borderHeight,
                    visibleWidth,
                    groundBounds.h - borderHeight
                };

                // Assombrissement des fondations
                SDL_SetTextureColorMod(
                    dungeonTexture,
                    210, 210, 230
                );

                SDL_RenderTexture(
                    renderer,
                    dungeonTexture,
                    &brickSource,
                    &brickDestination
                );

                // Bordure supérieure en pierre
                SDL_FRect borderSource{
                    32.0f + sourceOffset,
                    16.0f,
                    sourceWidth,
                    4.0f
                };

                SDL_FRect borderDestination{
                    screenX,
                    groundBounds.y,
                    visibleWidth,
                    borderHeight
                };

                // Bordure plus lumineuse
                SDL_SetTextureColorMod(
                    dungeonTexture,
                    255, 255, 255
                );

                SDL_RenderTexture(
                    renderer,
                    dungeonTexture,
                    &borderSource,
                    &borderDestination
                );
            }

            // Reprendre le dessin après le trou
            if (i < gaps.size())
            {
                visibleStart = std::max(
                    visibleStart,
                    gaps[i].x + gaps[i].width
                );
            }

            // La tuile est entièrement dessinée
            if (visibleStart >= tileRight)
            {
                break;
            }
        }
    }

    // Rétablissement des paramètres de la texture
    SDL_SetTextureAlphaMod(dungeonTexture, 255);

    SDL_SetTextureColorMod(
        dungeonTexture,
        255, 255, 255
    );
}