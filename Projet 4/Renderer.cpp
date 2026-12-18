#include "Renderer.h"
#include "Enemy.h"
#include "Dungeon.h"

#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cmath>

// Hors du namespace pour permettre son utilisation dans Parallax.cpp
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

namespace
{
    // Dessine une image provenant d'une spritesheet
    void drawSprite(SDL_Renderer* renderer, SDL_Texture* texture,
        float cellSize, int col, int row, const SDL_FRect& destination)
    {
        if (!texture)
        {
            return;
        }

        SDL_FRect source{
            col * cellSize,
            row * cellSize,
            cellSize,
            cellSize
        };

        SDL_RenderTexture(renderer, texture, &source, &destination);
    }

    void drawProjectile(SDL_Renderer* renderer, const Projectile& shot,
        SDL_Texture* texture, double cameraX, bool isWater)
    {
        SDL_FRect bounds = shot.bounds;
        bounds.x -= static_cast<float>(cameraX);

        if (!texture)
        {
            SDL_RenderFillRect(renderer, &bounds);
            return;
        }

        const int columns = isWater ? 9 : 8;
        const int rows = isWater ? 5 : 1;
        const float fps = isWater ? 30.0f : 16.0f;
        const int frame = static_cast<int>(shot.animationTime * fps) % (columns * rows);
        const int col = frame % columns;
        const int row = frame / columns;

        const int x = col * texture->w / columns;
        const int y = row * texture->h / rows;
        SDL_FRect source{
            static_cast<float>(x),
            static_cast<float>(y),
            static_cast<float>((col + 1) * texture->w / columns - x),
            static_cast<float>((row + 1) * texture->h / rows - y)
        };

        const float size = bounds.w * 4.0f;
        SDL_FPoint head{ size * (isWater ? 0.78f : 0.72f), size * 0.5f };
        SDL_FRect destination{
            bounds.x + bounds.w / 2.0f - head.x,
            bounds.y + bounds.h / 2.0f - head.y,
            size, size
        };

        const double angle = std::atan2(shot.velocityY, shot.velocityX) * 180.0 / 3.14159265;
        SDL_RenderTextureRotated(renderer, texture, &source, &destination,
            angle, &head, SDL_FLIP_NONE);
    }

    // Affichage du joueur
    void drawPlayer(SDL_Renderer* renderer, const Player& player,
        float direction, const SlimeTextures& textures, double cameraX, const SDL_FRect& doorBounds)
    {
        constexpr float cellSize = 128.0f;

        const Uint64 timeMs = SDL_GetTicks();
        const Uint64 phase = timeMs / 100;

        // Clignotement pendant l'invincibilité
        if (player.invincibilityTimer > 0.0f && phase % 2 == 0)
        {
            return;
        }

        SDL_Texture* currentTexture = textures.idle;

        int frameIndex = static_cast<int>((timeMs / 120) % 8);
        float feetY = cellSize;

        // Animation du saut
        if (!player.isGrounded)
        {
            currentTexture = textures.jump;

            constexpr float jumpSpeed = playerJumpSpeed;

            const float progress = std::clamp(
                (player.velocityY + jumpSpeed) / (2.0f * jumpSpeed),
                0.0f,
                1.0f
            );

            frameIndex = static_cast<int>(progress * 12.0f + 0.5f);

            // Position des pieds du slime dans les 13 images du saut
            constexpr float jumpFeetY[13] = {
                128, 128, 128, 128, 122, 116, 110,
                106, 111, 126, 128, 128, 128
            };

            feetY = jumpFeetY[frameIndex];
        }
        // Animation de marche
        else if (direction != 0.0f)
        {
            currentTexture = textures.walk;
            frameIndex = static_cast<int>((timeMs / 100) % 8);
        }

        SDL_FRect destination{
            player.bounds.x - static_cast<float>(cameraX)
                + (player.bounds.w - cellSize) / 2.0f,
            player.bounds.y + player.bounds.h - feetY,
            cellSize,
            cellSize
        };

        float darkness = std::clamp((player.bounds.x + player.bounds.w - doorBounds.x) / doorBounds.w, 0.0f, 1.0f);
        const Uint8 shade = static_cast<Uint8>(255.0f * (1.0f - darkness * 0.85f));

        SDL_SetTextureColorMod(currentTexture, shade, shade, shade);
        drawSprite(renderer, currentTexture, cellSize,
            frameIndex, 0, destination);
        SDL_SetTextureColorMod(currentTexture, 255, 255, 255);
    }

    // Animation de la chauve-souris
    void drawBat(SDL_Renderer* renderer, const Enemy& enemy,
        SDL_Texture* batTexture, double cameraX)
    {
        constexpr float cellSize = 32.0f;

        int row = 3;
        if (enemy.velocityX > 0.0f)
        {
            row = 1;
        }

        int col = static_cast<int>((SDL_GetTicks() / 120) % 4);

        constexpr float drawSize = cellSize * 2.0f;
        SDL_FRect destination{
            enemy.bounds.x - static_cast<float>(cameraX) + (enemy.bounds.w - drawSize) / 2.0f,
            enemy.bounds.y + (enemy.bounds.h - drawSize) / 2.0f,
            drawSize,
            drawSize
        };


        drawSprite(renderer, batTexture, cellSize,
            col, row, destination);
    }


    void drawGoblin(SDL_Renderer* renderer, const Enemy& enemy,
        SDL_Texture* goblinTexture, double cameraX)
    {
        constexpr float cellSize = 64.0f;
        int row = 2;
        if (enemy.velocityX > 0.0f)
        {
            row = 3;
        }

        int col = static_cast<int>((SDL_GetTicks() / 120) % 6);
        constexpr float drawSize = cellSize * 2.0f;

        SDL_FRect destination{
            enemy.bounds.x - static_cast<float>(cameraX) + (enemy.bounds.w - drawSize) / 2.0f,
            enemy.bounds.y + enemy.bounds.h - drawSize + 42.0f,
            drawSize,
            drawSize
        };

        drawSprite(renderer, goblinTexture, cellSize,
            col, row, destination);
    }

    // Affichage et animation du dragon
    void drawBoss(
        SDL_Renderer* renderer,
        const Boss& boss,
        const BossTextures& bossTextures,
        double cameraX)
    {
        if (!boss.isAlive)
        {
            return;
        }

        // Dimensions d'une image du dragon
        constexpr float frameWidth = 144.0f;
        constexpr float frameHeight = 128.0f;

        // Animation du dragon
        const Uint64 timeMs = SDL_GetTicks();

        int frameIndex =
            static_cast<int>((timeMs / 150) % 3);

        // Texture de la première phase
        SDL_Texture* currentTexture = bossTextures.blue;

        if (boss.phase == BossPhase::PhaseTwo)
        {
            currentTexture = bossTextures.red;
        }

        // Orientation du dragon vers la gauche
        constexpr int row = 3;

        // Sélection de l'image dans la spritesheet
        SDL_FRect source{
            frameIndex * frameWidth,
            row * frameHeight,
            frameWidth,
            frameHeight
        };

        // Position du dragon à l'écran
        SDL_FRect destination{
            boss.bounds.x - static_cast<float>(cameraX),
            boss.bounds.y,
            boss.bounds.w,
            boss.bounds.h
        };

        // Clignotement avant une attaque
       // Disparition progressive du dragon
        if (boss.isDying)
        {
            const float progress = boss.deathTimer / 2.0f;

            const Uint8 opacity =
                static_cast<Uint8>(255.0f * progress);

            SDL_SetTextureAlphaMod(currentTexture, opacity);
        }
        // Clignotement avant une attaque
        else if (boss.isPreparingAttack)
        {
            const Uint64 flash = (timeMs / 100) % 2;

            if (flash == 0)
            {
                SDL_SetTextureAlphaMod(currentTexture, 100);
            }
        }

        // Affichage du dragon
        SDL_RenderTexture(
            renderer,
            currentTexture,
            &source,
            &destination
        );

        // Flash lumineux après un impact
        if (!boss.isDying && boss.hitFlashTimer > 0.0f)
        {
            SDL_SetTextureBlendMode(currentTexture, SDL_BLENDMODE_ADD);
            SDL_SetTextureAlphaMod(currentTexture, 255);

            SDL_RenderTexture(
                renderer,
                currentTexture,
                &source,
                &destination
            );

            SDL_SetTextureBlendMode(currentTexture, SDL_BLENDMODE_BLEND);
        }

        // Rétablissement de l'opacité normale
        SDL_SetTextureAlphaMod(currentTexture, 255);

    }

    // Affichage de l'ennemi selon son espèce
    void drawEnemy(SDL_Renderer* renderer, const Enemy& enemy,
        const EnemyTextures& enemyTextures, double cameraX)
    {
        if (!enemy.isAlive)
        {
            return;
        }

        if (enemy.species == EnemySpecies::Bat)
        {
            drawBat(renderer, enemy, enemyTextures.bat, cameraX);
        }

        else if (enemy.species == EnemySpecies::Goblin)
        {
            drawGoblin(renderer, enemy, enemyTextures.goblin, cameraX);
        }
    }
}

// Chargement des textures du joueur
bool loadSlimeTextures(SDL_Renderer* renderer, SlimeTextures& textures)
{
    textures.idle = loadTexture(renderer, "assets/sprites/Idle.png");
    textures.walk = loadTexture(renderer, "assets/sprites/walk.png");
    textures.jump = loadTexture(renderer, "assets/sprites/Jump.png");
    textures.waterball = loadTexture(renderer, "assets/sprites/waterball.png");

    return textures.idle && textures.walk && textures.jump;
}

// Chargement de la texture du sol
bool loadGroundTexture(SDL_Renderer* renderer, Ground& ground)
{
    ground.texture = loadTexture(renderer, "assets/ground.png");

    return ground.texture != nullptr;
}

SDL_Texture* loadPlatformTexture(SDL_Renderer* renderer)
{
    SDL_Texture* platformTexture = loadTexture(renderer, "assets/sprites/platform.png");
    return platformTexture;
}

SDL_Texture* loadDoorTexture(SDL_Renderer* renderer)
{
    SDL_Texture* doorTexture = loadTexture(renderer, "assets/sprites/door.png");
    return doorTexture;
}

// Chargement des textures des ennemis
bool loadEnemyTextures(SDL_Renderer* renderer, EnemyTextures& textures)
{
    textures.bat = loadTexture(renderer, "assets/sprites/bat.png");
    textures.goblin = loadTexture(renderer, "assets/sprites/goblin.png");
    textures.fireball = loadTexture(renderer, "assets/sprites/fireball.png");

    return textures.bat != nullptr && textures.goblin != nullptr;
}

// Chargement des textures du dragon
bool loadBossTextures(
    SDL_Renderer* renderer,
    BossTextures& textures)
{
    textures.blue = loadTexture(
        renderer,
        "assets/sprites/boss/dragon bleu.png"
    );

    textures.red = loadTexture(
        renderer,
        "assets/sprites/boss/dragon rouge.png"
    );

    return textures.blue && textures.red;
}

// Affichage de la vie, du score et de la position
void drawHud(
    SDL_Renderer* renderer,
    const Player& player,
    float levelProgress,
    int currentLevel,
    const Boss& boss,
    const std::string& levelTitle)
{
    const float scale = 3.0f;
    const float scalePos = 2.0f;

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_SetRenderScale(renderer, scale, scale);

    SDL_RenderDebugTextFormat(
        renderer,
        20.0f / scale,
        15.0f / scale,
        "HP : %d",
        player.health
    );

    SDL_RenderDebugTextFormat(
        renderer,
        20.0f / scale,
        42.0f / scale,
        "Score : %d",
        player.score
    );

    SDL_SetRenderScale(renderer, scalePos, scalePos);

    SDL_RenderDebugTextFormat(
        renderer,
        562.0f / scalePos,
        15.0f / scalePos,
        "Position : %d",
        static_cast<int>(player.bounds.x)
    );

    // Rétablissement de l'échelle normale
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    // Affichage de la barre de vie de Ragnarok
    if (currentLevel == 2 && boss.isAlive)
    {
        // Calcul du pourcentage de vie
        const float healthRatio =
            static_cast<float>(boss.health) / boss.maxHealth;

        // Fond de la barre de vie
        SDL_FRect bossBackground{
            250.0f,
            30.0f,
            300.0f,
            18.0f
        };

        SDL_SetRenderDrawColor(renderer, 45, 20, 25, 255);
        SDL_RenderFillRect(renderer, &bossBackground);

        // Barre de vie restante
        SDL_FRect bossBar = bossBackground;
        bossBar.w = bossBackground.w * healthRatio;

        if (boss.phase == BossPhase::PhaseOne)
        {
            // Première phase : bleu
            SDL_SetRenderDrawColor(renderer, 50, 150, 255, 255);
        }
        else
        {
            // Deuxième phase : rouge
            SDL_SetRenderDrawColor(renderer, 255, 50, 50, 255);
        }

        SDL_RenderFillRect(renderer, &bossBar);


        // Contour de la barre
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderRect(renderer, &bossBackground);

        // Affichage du nom du boss
        SDL_SetRenderScale(renderer, 2.0f, 2.0f);

        SDL_RenderDebugText(
            renderer,
            168.0f,
            4.0f,
            "RAGNAROK"
        );

        // Affichage des points de vie
        SDL_RenderDebugTextFormat(
            renderer,
            172.0f,
            26.0f,
            "%d / %d",
            boss.health,
            boss.maxHealth
        );

        // Rétablissement de l'échelle normale
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);


    }

    else
    {
        // Fond de la barre de progression
        SDL_FRect progressBackground{
            250.0f,
            20.0f,
            300.0f,
            15.0f
        };

        SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);
        SDL_RenderFillRect(renderer, &progressBackground);

        // Barre de progression du joueur
        SDL_FRect progressBar = progressBackground;

        progressBar.w = progressBackground.w * levelProgress;

        SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
        SDL_RenderFillRect(renderer, &progressBar);

        // Calcul du pourcentage
        int percentage =
            static_cast<int>(levelProgress * 100.0f);

        // Affichage du pourcentage
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_SetRenderScale(renderer, 2.0f, 2.0f);

        SDL_RenderDebugTextFormat(
            renderer,
            188.0f,
            22.0f,
            "%d%%",
            percentage
        );

        SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    }

    SDL_SetRenderScale(renderer, 2.0f, 2.0f);

    float titleX = 200.0f - levelTitle.size() * 4.0f;

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    SDL_RenderDebugText(
        renderer,
        titleX,
        35.0f,
        levelTitle.c_str()
    );

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

// Affichage de toute la scène
void drawScene(
    SDL_Renderer* renderer,
    const Ground& ground,
    const std::vector<Platform>& platforms,
    const std::vector<Gap>& gaps,
    SDL_Texture* platformTexture,
    SDL_Texture* dungeonTexture,
    SDL_FRect doorBounds,
    SDL_Texture* doorTexture,
    const Player& player,
    const std::vector<Enemy>& enemies,
    const std::vector<Projectile>& projectiles,
    const std::vector<Projectile>& enemyProjectiles,
    float direction,
    const SlimeTextures& textures,
    const EnemyTextures& enemyTextures,
    const Boss& boss,
    const BossTextures& bossTextures,
    const std::array<Layer, 5>& layers,
    double cameraX,
    float levelProgress,
    int currentLevel,
    const std::string& levelTitle)

{
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);

    // Affichage du parallax
    drawLayers(renderer, layers, cameraX);

    if (currentLevel == 2)
    {
        drawDungeon(
            renderer,
            dungeonTexture,
            cameraX,
            player.bounds.x
        );
    }

    // Affichage du sol texturé
    if (ground.texture)
    {
        float tileW = 0.0f;
        float tileH = 0.0f;

        SDL_GetTextureSize(ground.texture, &tileW, &tileH);

        if (tileW > 0.0f)
        {
            float offset = std::fmod(
                static_cast<float>(cameraX), tileW
            );

            if (offset < 0.0f)
            {
                offset += tileW;
            }

            offset = std::floor(offset);

            for (float x = -offset; x < ground.bounds.w; x += tileW)
            {
                const float worldX = x + static_cast<float>(cameraX);
                const float tileRight = worldX + tileW;
                float visibleStart = worldX;

                for (const Gap& gap : gaps)
                {
                    const float gapLeft = gap.x;
                    const float gapRight = gap.x + gap.width;

                    if (worldX < gapRight && tileRight > gapLeft)
                    {
                        const float visibleWidth = gapLeft - visibleStart;

                        if (visibleWidth > 0.0f)
                        {
                            SDL_FRect source{
                                visibleStart - worldX,
                                0.0f,
                                visibleWidth,
                                tileH
                            };

                            SDL_FRect destination{
                                visibleStart - static_cast<float>(cameraX),
                                ground.bounds.y,
                                visibleWidth,
                                ground.bounds.h
                            };

                            SDL_RenderTexture(
                                renderer,
                                ground.texture,
                                &source,
                                &destination
                            );
                        }

                        visibleStart = std::max(visibleStart, gapRight);


                    }
                }




                // Dessiner la partie restante de la tuile
                const float remainingWidth = tileRight - visibleStart;

                if (remainingWidth > 0.0f)
                {
                    SDL_FRect source{
                        visibleStart - worldX,
                        0.0f,
                        remainingWidth,
                        tileH
                    };

                    SDL_FRect destination{
                        visibleStart - static_cast<float>(cameraX),
                        ground.bounds.y,
                        remainingWidth,
                        ground.bounds.h
                    };

                    SDL_RenderTexture(
                        renderer,
                        ground.texture,
                        &source,
                        &destination
                    );
                }
            }

        }
    }

    // Apparition progressive du sol du donjon
    if (currentLevel == 2)
    {
        drawDungeonGround(
            renderer,
            dungeonTexture,
            ground.bounds,
            gaps,
            cameraX,
            player.bounds.x
        );
    }

    // Affichage des plateformes

    for (const Platform& platform : platforms)
    {
        SDL_FRect screenBounds = platform.bounds;

        screenBounds.x -= static_cast<float>(cameraX);
        screenBounds.y -= 5.0f; // Ajustement pour éviter un petit espace
        screenBounds.h += 5.0f; // Ajustement pour éviter un petit espace

        SDL_RenderTexture(renderer, platformTexture, nullptr, &screenBounds);
    }
    // Affichage de la porte uniquement au niveau 1
    if (currentLevel == 1)
    {
        SDL_FRect doorScreen = doorBounds;
        doorScreen.x -= static_cast<float>(cameraX);

        SDL_RenderTexture(
            renderer,
            doorTexture,
            nullptr,
            &doorScreen
        );
    }

    // Affichage de tous les ennemis
    for (const Enemy& enemy : enemies)
    {
        drawEnemy(renderer, enemy, enemyTextures, cameraX);
    }

    // Affichage du boss
    drawBoss(renderer, boss, bossTextures, cameraX);


    // Affichage des projectiles du joueur
    SDL_SetRenderDrawColor(renderer, 70, 220, 255, 255);

    for (const Projectile& projectile : projectiles)
    {
        drawProjectile(renderer, projectile, textures.waterball, cameraX, true);
    }

    // Affichage des projectiles ennemis
    SDL_SetRenderDrawColor(renderer, 255, 140, 50, 255);

    for (const Projectile& shot : enemyProjectiles)
    {
        drawProjectile(renderer, shot, enemyTextures.fireball, cameraX, false);
    }

    // Affichage du joueur
    drawPlayer(renderer, player, direction, textures, cameraX, doorBounds);

    // Affichage de l'interface
    drawHud(renderer, player, levelProgress, currentLevel, boss, levelTitle);
}

void drawDebug(SDL_Renderer* renderer, int distance, int cameraRight,
    int nextDistance, int enemyCount, int projectileCount, double averageMs)
{
    SDL_FRect panel{ 10, 474, 780, 116 };
    SDL_SetRenderDrawColor(renderer, 15, 23, 38, 255);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    SDL_RenderDebugTextFormat(renderer, 12, 256,
        "F3 | Distance : %d px | Bord droit : %d", distance, cameraRight);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    if (averageMs > 0.0)
    {
        SDL_RenderDebugTextFormat(renderer, 12, 243, "Rendu moyen (60 images) : %.3f ms", averageMs);
    }
    else
    {
        SDL_RenderDebugText(renderer, 12, 243, "Rendu moyen : mesure en cours...");
    }
    if (nextDistance >= 0)
    {
        SDL_RenderDebugTextFormat(renderer, 12, 269,
            "Prochaine apparition : %d px (dans %d px)", nextDistance, nextDistance - cameraRight);
    }
    else
    {
        SDL_RenderDebugText(renderer, 12, 269, "Prochaine apparition : aucune");
    }
    SDL_RenderDebugTextFormat(renderer, 12, 282,
        "Ennemis actifs : %d | Projectiles : %d", enemyCount, projectileCount);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}




// Affichage du menu principal
void drawMainMenu(SDL_Renderer* renderer, int menuIndex, int level, bool loadError)
{
    // Couleur de fond du menu
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);

    // Affichage du titre du jeu
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);

    SDL_RenderDebugText(renderer, 16.0f, 30.0f,
        "SUPER SLIME ADVENTURE");

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    // Affichage des trois options du menu
    const char* options[3] = {
        "Jouer",
        "Commandes",
        "Quitter"
    };

    SDL_SetRenderScale(renderer, 3.0f, 3.0f);

    for (int i = 0; i < 3; ++i)
    {
        if (i == menuIndex)
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }

        SDL_RenderDebugText(renderer, 100.0f,
            85.0f + i * 20.0f, options[i]);
    }

    // Rétablissement de l'échelle normale
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    if (loadError)
    {
        SDL_SetRenderDrawColor(renderer, 255, 130, 110, 255);
        SDL_RenderDebugText(renderer, 32, 215, "Erreur de chargement. Voir la console.");
        SDL_RenderDebugText(renderer, 32, 230, "Corrige le fichier TXT puis appuie sur R.");
    }
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    std::string message = "R : Recharger le niveau " + std::to_string(level);
    SDL_RenderDebugText(renderer, 96, 258, message.c_str());
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderPresent(renderer);
}

void drawControls(SDL_Renderer* renderer)
{
    // Couleur de fond du menu
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);
    // Affichage du titre du menu
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 64.0f, 30.0f,
        "COMMANDES");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    // Affichage des commandes
    const char* controls[6] = {
        "Q / D : Deplacer le joueur",
        "Z / SPACE : Sauter",
        "F : Tirer un projectile",
        "HAUT / BAS + F : Tir diagonal",
        "Appuyez sur ECHAP pour revenir au menu"
    };
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    for (int i = 0; i < 5; ++i)
    {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer, 20.0f,
            85.0f + i * 20.0f, controls[i]);
    }
    // Rétablissement de l'échelle normale
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    // Présentation du rendu
    SDL_RenderPresent(renderer);
}

void drawPausedMenu(SDL_Renderer* renderer, int menuIndex)
{
    // Couleur de fond du menu
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);
    // Affichage du titre du menu
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 64.0f, 30.0f,
        "PAUSE");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    // Affichage des options du menu
    const char* options[3] = {
        "Reprendre",
        "Commandes",
        "Quitter la partie"
    };
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    for (int i = 0; i < 3; ++i)
    {
        if (i == menuIndex)
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderDebugText(renderer, 100.0f,
            85.0f + i * 20.0f, options[i]);
    }
    // Rétablissement de l'échelle normale
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
    SDL_SetRenderDrawColor(renderer, 80, 210, 255, 255);
    SDL_RenderDebugText(renderer, 96, 258, "R : Recharger le niveau");
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderPresent(renderer);
}

void drawGameOver(SDL_Renderer* renderer,
    int menuIndex, const Player& player)
{
    // Couleur de fond du menu
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);
    // Affichage du titre du menu
    SDL_SetRenderDrawColor(renderer, 255, 60, 60, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 64.0f, 30.0f,
        "GAME OVER");

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    // Affichage du score final
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);

    SDL_RenderDebugTextFormat(
        renderer,
        90.0f,
        65.0f,
        "Score final : %d",
        player.score
    );




    // Affichage des options du menu
    const char* options[3] = {
        "Rejouer",
        "Retour au menu",
        "Quitter"
    };
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    for (int i = 0; i < 3; ++i)
    {
        if (i == menuIndex)
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderDebugText(renderer, 100.0f,
            85.0f + i * 20.0f, options[i]);
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderPresent(renderer);
}

void drawVictory(SDL_Renderer* renderer,
    int menuIndex, const Player& player)
{
    // Couleur de fond du menu
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);
    // Affichage du titre du menu
    SDL_SetRenderDrawColor(renderer, 60, 255, 60, 255);
    SDL_SetRenderScale(renderer, 4.0f, 4.0f);
    SDL_RenderDebugText(renderer, 64.0f, 30.0f,
        "VICTOIRE GG BG");

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    // Affichage du score final
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);

    SDL_RenderDebugTextFormat(
        renderer,
        90.0f,
        65.0f,
        "Score final : %d",
        player.score
    );




    // Affichage des options du menu
    const char* options[3] = {
        "Rejouer",
        "Retour au menu",
        "Quitter"
    };
    SDL_SetRenderScale(renderer, 3.0f, 3.0f);
    for (int i = 0; i < 3; ++i)
    {
        if (i == menuIndex)
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        }
        SDL_RenderDebugText(renderer, 100.0f,
            85.0f + i * 20.0f, options[i]);
    }
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    SDL_RenderPresent(renderer);
}
