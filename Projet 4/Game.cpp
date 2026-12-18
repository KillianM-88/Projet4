#include "Game.h"
#include "Player.h"
#include "Renderer.h"
#include "Enemy.h"
#include "Projectile.h"
#include "Parallax.h"
#include "Level.h"
#include "Dungeon.h"
#include "Boss.h"
#include "Audio.h"

#include <array>
#include <cstddef>
#include <vector>
#include <cmath>
#include <algorithm>
#include <string>

namespace
{
    constexpr int width = 800;
    constexpr int height = 600;

    // Gestion des entrées clavier
    bool readInput(float& direction, bool& jumpPressed,
        bool& jumpHeld, bool& shootPressed,
        GameState& gameState, int& menuIndex,
        GameState& previousState, bool& resetRequested, bool& reloadRequested, bool& debugMode)
    {
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                return false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                if (event.key.scancode == SDL_SCANCODE_F3 && gameState == GameState::PLAYING)
                {
                    debugMode = !debugMode;
                }

                if (event.key.scancode == SDL_SCANCODE_R &&
                    (gameState == GameState::MAINMENU || gameState == GameState::PAUSED))
                {
                    reloadRequested = true;
                    return true;
                }

                if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                {
                    if (gameState == GameState::MAINMENU)
                    {
                        return false;
                    }
                    else if (gameState == GameState::CONTROLS)
                    {
                        gameState = previousState;
                    }
                    else if (gameState == GameState::PLAYING)
                    {
                        gameState = GameState::PAUSED;
                        menuIndex = 0;
                    }
                    else if (gameState == GameState::PAUSED)
                    {
                        gameState = GameState::PLAYING;
                    }
                }
            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                if (gameState == GameState::MAINMENU)
                {
                    if (event.key.scancode == SDL_SCANCODE_DOWN)
                    {
                        ++menuIndex;

                        if (menuIndex > 2)
                        {
                            menuIndex = 0;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_UP)
                    {
                        --menuIndex;

                        if (menuIndex < 0)
                        {
                            menuIndex = 2;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_RETURN)
                    {
                        if (menuIndex == 0)
                        {
                            resetRequested = true;
                            gameState = GameState::PLAYING;
                        }
                        else if (menuIndex == 1)
                        {
                            previousState = gameState;
                            gameState = GameState::CONTROLS;
                        }
                        else if (menuIndex == 2)
                        {
                            return false;
                        }
                    }

                }
                else if (gameState == GameState::PAUSED)
                {
                    if (event.key.scancode == SDL_SCANCODE_DOWN)
                    {
                        ++menuIndex;

                        if (menuIndex > 2)
                        {
                            menuIndex = 0;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_UP)
                    {
                        --menuIndex;

                        if (menuIndex < 0)
                        {
                            menuIndex = 2;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_RETURN)
                    {
                        if (menuIndex == 0)
                        {
                            gameState = GameState::PLAYING;
                        }
                        else if (menuIndex == 1)
                        {
                            previousState = gameState;
                            gameState = GameState::CONTROLS;
                        }

                        else if (menuIndex == 2)
                        {
                            gameState = GameState::MAINMENU;
                            menuIndex = 0;
                        }
                    }
                }

                else if (gameState == GameState::GAME_OVER ||
                    gameState == GameState::VICTORY)
                {
                    if (event.key.scancode == SDL_SCANCODE_DOWN)
                    {
                        ++menuIndex;

                        if (menuIndex > 2)
                        {
                            menuIndex = 0;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_UP)
                    {
                        --menuIndex;

                        if (menuIndex < 0)
                        {
                            menuIndex = 2;
                        }
                    }

                    if (event.key.scancode == SDL_SCANCODE_RETURN)
                    {
                        if (menuIndex == 0)
                        {
                            resetRequested = true;
                            gameState = GameState::PLAYING;
                        }
                        else if (menuIndex == 1)
                        {
                            gameState = GameState::MAINMENU;
                        }
                        else if (menuIndex == 2)
                        {
                            return false;
                        }
                    }
                }

            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                if (event.key.scancode == SDL_SCANCODE_SPACE ||
                    event.key.scancode == SDL_SCANCODE_W)
                {
                    jumpPressed = true;


                }

                if (event.key.scancode == SDL_SCANCODE_F)
                {
                    shootPressed = true;
                }
            }
        }

        const bool* keyboard = SDL_GetKeyboardState(nullptr);

        // Vérifie si le joueur maintient la touche de saut
        jumpHeld = keyboard[SDL_SCANCODE_SPACE] ||
            keyboard[SDL_SCANCODE_W];

        if (keyboard[SDL_SCANCODE_A])
        {
            direction -= 1.0f;

        }

        if (keyboard[SDL_SCANCODE_D])
        {
            direction += 1.0f;
        }

        return true;

    }

    // Gestion des collisions entre le joueur et les plateformes
    void updatePlayerOnPlatforms(
        Player& player,
        bool jumpPressed,
        bool jumpHeld,
        float deltaTime,
        float groundY,
        const std::vector<Platform>& platforms,
        const std::vector<Gap>& gaps)
    {
        const float previousFeetY =
            player.bounds.y + player.bounds.h;

        constexpr float tolerance = 0.5f;
        const float playerCenterX = player.bounds.x + player.bounds.w / 2.0f;

        bool aboveGap = false;

        for (const Gap& gap : gaps)
        {
            if (playerCenterX >= gap.x &&
                playerCenterX < gap.x + gap.width)
            {
                aboveGap = true;
                break;
            }
        }

        // Vérifie si le joueur possède un support sous ses pieds
        bool hasSupport = !aboveGap &&
            previousFeetY >= groundY - tolerance;

        for (const Platform& platform : platforms)
        {
            const SDL_FRect& p = platform.bounds;

            const bool overlapsX =
                player.bounds.x < p.x + p.w &&
                player.bounds.x + player.bounds.w > p.x;

            if (overlapsX &&
                std::abs(previousFeetY - p.y) <= tolerance)
            {
                hasSupport = true;
                break;
            }
        }

        // Le joueur tombe lorsqu'il quitte une plateforme
        if (!hasSupport)
        {
            player.isGrounded = false;
        }

        // Gestion du saut variable et de la gravité
        updateJump(
            player,
            jumpPressed,
            jumpHeld,
            deltaTime,
            groundY,
            !aboveGap && previousFeetY <= groundY + tolerance
        );

        // Le joueur traverse les plateformes pendant la montée
        if (player.velocityY < 0.0f)
        {
            return;
        }

        const float currentFeetY =
            player.bounds.y + player.bounds.h;

        float landingY = groundY;
        bool landedOnPlatform = false;

        // Recherche de la plateforme sur laquelle atterrir
        for (const Platform& platform : platforms)
        {
            const SDL_FRect& p = platform.bounds;

            const bool overlapsX =
                player.bounds.x < p.x + p.w &&
                player.bounds.x + player.bounds.w > p.x;

            if (overlapsX &&
                previousFeetY <= p.y + tolerance &&
                currentFeetY >= p.y &&
                p.y < landingY)
            {
                landingY = p.y;
                landedOnPlatform = true;
            }
        }

        // Atterrissage sur une plateforme
        if (landedOnPlatform)
        {
            player.bounds.y = landingY - player.bounds.h;
            player.velocityY = 0.0f;
            player.isGrounded = true;
            player.jumpHoldTimer = 0.0f;
        }
    }

    void resetGame(
        Player& player,
        std::vector<Enemy>& enemies,
        std::vector<Projectile>& projectiles,
        std::vector<Projectile>& enemyProjectiles,
        std::size_t& nextSpawnIndex,
        const Ground& ground)
    {
        enemies.clear();
        projectiles.clear();
        enemyProjectiles.clear();

        nextSpawnIndex = 0;

        player = Player{};

        player.bounds = {
            0.0f,
            ground.bounds.y - 32.0f,
            40.0f,
            32.0f
        };

        player.isGrounded = true;
    }
    // Boucle principale du jeu
    void play(
        SDL_Renderer* renderer,
        const SlimeTextures& textures,
        const EnemyTextures& enemyTextures,
        const BossTextures& bossTextures,
        const GameAudio& audio)
    {
        // Initialisation du sol
        Ground ground{};

        ground.bounds = {
            0.0f,
            height - ground.height,
            static_cast<float>(width),
            ground.height
        };

        if (!loadGroundTexture(renderer, ground))
        {
            SDL_Log("Erreur de chargement du sol");
            return;
        }

        // Initialisation du joueur
        Player player{};

        player.bounds = {
            0.0f,
            ground.bounds.y - 32.0f,
            40.0f,
            32.0f
        };

        player.isGrounded = true;

        // Initialisation des cinq couches du parallax
        std::array<Layer, 5> layers{ {
            { "background1.png", 0.10 },
            { "background2.png", 0.30 },
            { "background3.png", 0.60 },
            { "background4.png", 1.00 },
            { "background5.png", 1.50 }
        } };

        if (!loadLayers(renderer, layers))
        {
            SDL_Log("Erreur de chargement du parallax");
            return;
        }

        // Numéro du niveau actuel
        constexpr int startingLevel = 1;
        int currentLevel = startingLevel;
        std::string levelTitle;
        std::string levelEndWhen;
        float scrollSpeed = 0.0f;
        double cameraX = 0.0;

        // Données du niveau
        std::vector<EnemySpawn> spawns;
        std::vector<Platform> platforms;
        std::vector<Gap> gaps;

        float doorX = 0.0f;

        bool loadError = false;
        bool debugMode = false;
        int renderFrames = 0;
        double renderTotal = 0.0;
        double averageMs = 0.0;
        Player levelStart{};

        // Chargement de la texture des plateformes
        SDL_Texture* platformTexture = loadPlatformTexture(renderer);

        if (!platformTexture)
        {
            SDL_Log("Erreur de chargement de la texture des plateformes");
            return;
        }

        // Chargement de la texture du donjon
        SDL_Texture* dungeonTexture = loadTexture(
            renderer,
            "assets/sprites/tilessets/dungeon.png"
        );

        if (!dungeonTexture)
        {
            SDL_Log("Erreur de chargement du donjon");
            return;
        }

        // Chargement de la texture de la porte
        SDL_Texture* doorTexture = loadDoorTexture(renderer);

        if (!doorTexture)
        {
            SDL_Log("Erreur de chargement de la texture de la porte");
            return;
        }

        // Position et dimensions de la porte
        SDL_FRect doorBounds = {
            doorX,
            ground.bounds.y - 96.0f,
            80.0f,
            96.0f
        };

        // Limite horizontale du niveau
        float levelendX = doorBounds.x + doorBounds.w;

        // Initialisation des différents tableaux dynamiques
        std::size_t nextSpawnIndex = 0;

        std::vector<Enemy> enemies;
        std::vector<Projectile> projectiles;
        std::vector<Projectile> enemyProjectiles;


        Uint64 previousTicks = SDL_GetTicksNS();

        GameState gameState = GameState::MAINMENU;
        GameState previousState = GameState::MAINMENU;
        int menuIndex = 0;


        // Dernière position sûre du joueur
        float lastSafeX = player.bounds.x;
        float lastSafeY = player.bounds.y;

        // Limites temporaires de l'arène
        constexpr float arenaStart = 4000.0f;
        constexpr float arenaEnd = 4800.0f;

        // État de verrouillage de l'arène
        bool arenaLocked = false;

        // Initialisation du boss
        Boss boss{};
        boss.isAlive = false;



        while (true)
        {
            // Gestion des entrées
            float direction = 0.0f;
            bool jumpPressed = false;
            bool jumpHeld = false;
            bool shootPressed = false;
            bool resetRequested = false;
            bool reloadRequested = false;

            if (!readInput(direction, jumpPressed, jumpHeld,
                shootPressed, gameState, menuIndex, previousState, resetRequested, reloadRequested, debugMode))
            {
                break;
            }

            if (!debugMode || resetRequested || reloadRequested)
            {
                renderFrames = 0;
                renderTotal = 0.0;
                averageMs = 0.0;
            }

            if (resetRequested || reloadRequested)
            {
                if (resetRequested)
                {
                    currentLevel = startingLevel;
                    levelStart = Player{};
                }

                menuIndex = 0;
                loadError = !loadLevel(currentLevel, spawns, platforms, gaps, doorX, levelTitle, levelEndWhen, scrollSpeed);
                if (loadError)
                {
                    gameState = GameState::MAINMENU;
                    continue;
                }

                gameState = GameState::PLAYING;
                arenaLocked = false;
                boss = Boss{};
                boss.isAlive = false;
                cameraX = 0.0;

                // Réinitialisation de la porte et des limites du niveau
                doorBounds.x = doorX;
                levelendX = doorBounds.x + doorBounds.w;

                // Réinitialisation du joueur et des projectiles
                resetGame(
                    player,
                    enemies,
                    projectiles,
                    enemyProjectiles,
                    nextSpawnIndex,
                    ground
                );

                // Réinitialisation de la position de réapparition
                lastSafeX = player.bounds.x;
                lastSafeY = player.bounds.y;

                player.health = levelStart.health;
                player.score = levelStart.score;
                previousTicks = SDL_GetTicksNS();
                SDL_Log("Niveau %d charge : %d ennemis", currentLevel, static_cast<int>(spawns.size()));
            }
            // Calcul du temps entre deux images
            const Uint64 currentTicks = SDL_GetTicksNS();

            const float deltaTime =
                static_cast<float>(currentTicks - previousTicks)
                / 1'000'000'000.0f;

            previousTicks = currentTicks;

            if (audio.Music.stream)
            {
                const bool paused = SDL_AudioStreamDevicePaused(audio.Music.stream);
                if (gameState == GameState::PLAYING && paused)
                {
                    SDL_ResumeAudioStreamDevice(audio.Music.stream);
                }
                else if (gameState != GameState::PLAYING && !paused)
                {
                    SDL_PauseAudioStreamDevice(audio.Music.stream);
                }
            }

            switch (gameState)
            {
            case GameState::MAINMENU:
            {
                drawMainMenu(renderer, menuIndex, currentLevel, loadError);
                break;

            }

            case GameState::CONTROLS:
            {
                drawControls(renderer);
                break;
            }

            case GameState::PLAYING:
            {
                updateMusic(audio.Music);
                // Gestion du temps d'invincibilité
                if (player.invincibilityTimer > 0.0f)
                {
                    player.invincibilityTimer -= deltaTime;
                }

                // Mémorisation de la direction du joueur
                if (direction != 0.0f)
                {
                    player.facingX = direction;
                }

                // Déplacement horizontal du joueur
                movePlayer(
                    player,
                    direction,
                    deltaTime,
                    levelendX
                );

                // Détection de l'entrée dans l'arène
                if (levelEndWhen == "bossDefeated" &&
                    !arenaLocked &&
                    player.bounds.x >= arenaStart)
                {
                    arenaLocked = true;

                    // Nettoyage avant le combat
                    enemies.clear();
                    projectiles.clear();
                    enemyProjectiles.clear();

                    // Empêcher de nouvelles apparitions classiques
                    nextSpawnIndex = spawns.size();

                    // Réinitialisation du boss
                    boss = Boss{};

                    // Position et dimensions du dragon
                    boss.bounds = {
                        4550.0f,
                        180.0f,
                        144.0f,
                        128.0f
                    };

                    boss.isAlive = true;

                    SDL_Log("Boss arena entered!");
                }

                // Empêcher le joueur de quitter l'arène
                if (arenaLocked)
                {
                    player.bounds.x = std::clamp(
                        player.bounds.x,
                        arenaStart,
                        arenaEnd - player.bounds.w
                    );
                }

                // Gestion du saut et des plateformes
                const bool wasGrounded = player.isGrounded;

                updatePlayerOnPlatforms(
                    player,
                    jumpPressed,
                    jumpHeld,
                    deltaTime,
                    ground.bounds.y,
                    platforms,
                    gaps
                );

                if (wasGrounded && !player.isGrounded && player.velocityY < 0.0f)
                {
                    playSound(audio.jumpSound);
                }

                // Mémorisation de la dernière position sûre
                if (player.isGrounded)
                {
                    bool safePosition = true;

                    // Marge de sécurité autour des trous
                    constexpr float safeMargin = 50.0f;

                    for (const Gap& gap : gaps)
                    {
                        if (player.bounds.x + player.bounds.w >
                            gap.x - safeMargin &&
                            player.bounds.x <
                            gap.x + gap.width + safeMargin)
                        {
                            safePosition = false;
                            break;
                        }
                    }

                    // Sauvegarde de la position
                    if (safePosition)
                    {
                        lastSafeX = player.bounds.x;
                        lastSafeY = player.bounds.y;
                    }
                }

                // Détection de la chute hors de l'écran
                if (player.bounds.y >= static_cast<float>(height))
                {
                    // Perte d'un point de vie
                    --player.health;

                    SDL_Log("Player fell! HP: %d", player.health);

                    // Défaite si le joueur n'a plus de vie
                    if (player.health <= 0)
                    {
                        menuIndex = 0;
                        gameState = GameState::GAME_OVER;
                        break;
                    }

                    // Réapparition à la dernière position sûre
                    player.bounds.x = lastSafeX;
                    player.bounds.y = lastSafeY;

                    // Réinitialisation de la chute et du saut
                    player.velocityY = 0.0f;
                    player.jumpHoldTimer = 0.0f;
                    player.isGrounded = true;

                    // Protection après la réapparition
                    player.invincibilityTimer = 1.0f;

                    SDL_Log("Player respawned at X: %.2f", lastSafeX);
                }

                // Gestion de la caméra
                if (arenaLocked)
                {
                    // Caméra fixe pendant le combat du boss
                    cameraX = arenaStart;
                }
                else
                {
                    // Caméra centrée sur le joueur
                    const double targetX = std::clamp(
                        player.bounds.x + player.bounds.w / 2.0 - width / 2.0,
                        0.0,
                        std::max(0.0, static_cast<double>(levelendX - width))
                    );

                    const double follow = 1.0 - std::exp(-scrollSpeed * deltaTime / 6.0);
                    cameraX += (targetX - cameraX) * follow;

                    if (std::abs(targetX - cameraX) < 0.1)
                    {
                        cameraX = targetX;
                    }
                }

                // Bord droit de la caméra
                const float cameraRight =
                    static_cast<float>(cameraX + width);

                // Longueur du niveau jusqu'à la porte
                const float levelLength = std::max(
                    1.0f,
                    levelendX - player.bounds.w - 4.0f
                );

                // Calcul de la progression du joueur
                float levelProgress = std::clamp(
                    player.bounds.x / levelLength,
                    0.0f,
                    1.0f
                );

                // Apparition des ennemis selon le défilement de la caméra
                while (nextSpawnIndex < spawns.size() &&
                    cameraRight >= spawns[nextSpawnIndex].distance)
                {
                    const EnemySpawn& spawn = spawns[nextSpawnIndex];

                    ++nextSpawnIndex;

                    // Recherche du support de l'ennemi
                    const SDL_FRect* support = nullptr;

                    // Dimensions de la hitbox selon l'espèce
                    const bool isGoblin = spawn.species == EnemySpecies::Goblin;

                    const float enemyWidth = isGoblin ? 32.0f : 36.0f;
                    const float enemyHeight = isGoblin ? 32.0f : 28.0f;

                    // Support de patrouille au sol
                    SDL_FRect groundSupport = {
                        0.0f,
                        ground.bounds.y,
                        levelendX,
                        ground.bounds.h
                    };

                    // Apparition sur le sol
                    if (spawn.platformId == "ground")
                    {
                        const float spawnPosition =
                            static_cast<float>(spawn.distance);

                        float leftLimit = 0.0f;
                        float rightLimit = levelendX;

                        bool validSpawn = true;

                        // Recherche des trous à gauche et à droite
                        for (const Gap& gap : gaps)
                        {
                            const float gapLeft = gap.x;
                            const float gapRight = gap.x + gap.width;

                            // Trou situé à gauche de l'ennemi
                            if (gapRight <= spawnPosition)
                            {
                                leftLimit = std::max(leftLimit, gapRight);
                            }
                            // Trou situé à droite de l'ennemi
                            else if (gapLeft > spawnPosition)
                            {
                                rightLimit = std::min(rightLimit, gapLeft);
                            }
                            // L'ennemi apparaît dans un trou
                            else
                            {
                                validSpawn = false;
                                break;
                            }
                        }

                        // Empêche une apparition dans le vide
                        if (!validSpawn)
                        {
                            SDL_Log("Enemy spawn inside gap at %d",
                                spawn.distance);

                            continue;
                        }

                        // Mémorisation des limites entre les trous
                        const float segmentLeft = leftLimit;
                        const float segmentRight = rightLimit;

                        // Séparation des zones de patrouille
                        // pour éviter la superposition des ennemis
                        for (const EnemySpawn& other : spawns)
                        {
                            // Ignorer les ennemis sur les plateformes
                            // et l'ennemi en cours de création
                            if (other.platformId != "ground" ||
                                &other == &spawn)
                            {
                                continue;
                            }

                            const float otherPosition =
                                static_cast<float>(other.distance);

                            // Ignorer les ennemis situés dans une autre zone
                            if (otherPosition < segmentLeft ||
                                otherPosition >= segmentRight)
                            {
                                continue;
                            }

                            // Empêcher deux apparitions identiques
                            if (otherPosition == spawnPosition)
                            {
                                if (&other < &spawn)
                                {
                                    validSpawn = false;
                                    break;
                                }

                                continue;
                            }

                            // Calcul du milieu entre les deux ennemis
                            const float middle =
                                (spawnPosition + otherPosition) / 2.0f;

                            // Limitation de la patrouille à gauche
                            if (otherPosition < spawnPosition)
                            {
                                leftLimit = std::max(
                                    leftLimit,
                                    middle + 4.0f
                                );
                            }
                            // Limitation de la patrouille à droite
                            else
                            {
                                rightLimit = std::min(
                                    rightLimit,
                                    middle - 4.0f
                                );
                            }
                        }

                        if (!validSpawn)
                        {
                            SDL_Log("Duplicate enemy spawn at %d",
                                spawn.distance);

                            continue;
                        }

                        // Création de la zone de patrouille au sol
                        groundSupport.x = leftLimit;
                        groundSupport.w = rightLimit - leftLimit;

                        support = &groundSupport;
                    }
                    else
                    {
                        // Apparition sur une plateforme
                        for (const Platform& platform : platforms)
                        {
                            if (platform.id == spawn.platformId)
                            {
                                support = &platform.bounds;
                                break;
                            }
                        }
                    }

                    // Vérification du support
                    if (support == nullptr)
                    {
                        SDL_Log("Unknown support: %s",
                            spawn.platformId.c_str());

                        continue;
                    }


                    const SDL_FRect& p = *support;

                    // Vérification de la largeur du support
                    if (p.w < enemyWidth)
                    {
                        SDL_Log("Support too narrow: %s",
                            spawn.platformId.c_str());

                        continue;
                    }

                    // Création de l'ennemi
                    Enemy newEnemy{};

                    newEnemy.type = spawn.type;
                    newEnemy.species = spawn.species;

                    // Limites de déplacement
                    newEnemy.patrolLeft = p.x;
                    newEnemy.patrolRight = p.x + p.w - enemyWidth;
                    newEnemy.patrolsPlatform = true;

                    const float spawnX = std::clamp(
                        isGoblin ? static_cast<float>(spawn.distance) : cameraRight,
                        newEnemy.patrolLeft,
                        newEnemy.patrolRight
                    );

                    float spawnY = p.y - enemyHeight;
                    if (!isGoblin)
                    {
                        const float top = 110.0f;
                        const float bottom = ground.bounds.y - 82.0f;
                        const float centerY = top + (bottom - top) * spawn.entry / 7.0f;
                        spawnY = centerY - enemyHeight / 2.0f;
                    }

                    newEnemy.bounds = { spawnX, spawnY, enemyWidth, enemyHeight };
                    newEnemy.startY = spawnY;

                    // Ajout de l'ennemi
                    enemies.push_back(newEnemy);

                    SDL_Log("Spawn at %d, entry %d, X = %.1f, Y = %.1f", spawn.distance, spawn.entry, spawnX, spawnY);
                }

                // Mise à jour de tous les ennemis
                for (Enemy& enemy : enemies)
                {
                    if (enemy.isAlive)
                    {
                        // Distance d'activation des ennemis
                        constexpr float activationMargin = 200.0f;

                        // Vérification de la proximité avec la caméra
                        const bool nearCamera =
                            enemy.bounds.x + enemy.bounds.w >=
                            static_cast<float>(cameraX) - activationMargin &&
                            enemy.bounds.x <=
                            cameraRight + activationMargin &&
                            enemy.bounds.y + enemy.bounds.h >=
                            -activationMargin &&
                            enemy.bounds.y <=
                            static_cast<float>(height) + activationMargin;

                        // Désactivation des tirs hors de la zone d'activation
                        if (enemy.type == EnemyType::Aimed && !nearCamera)
                        {
                            enemy.shotCooldown = 1.0f;
                            continue;
                        }

                        updateEnemy(
                            enemy,
                            deltaTime,
                            player.bounds,
                            enemyProjectiles
                        );

                        // Patrouille entre les limites de déplacement
                        if (enemy.patrolsPlatform)
                        {
                            if (enemy.velocityX < 0.0f &&
                                enemy.bounds.x <= enemy.patrolLeft)
                            {
                                enemy.bounds.x = enemy.patrolLeft;
                                enemy.velocityX = -enemy.velocityX;
                            }
                            else if (enemy.velocityX > 0.0f &&
                                enemy.bounds.x >= enemy.patrolRight)
                            {
                                enemy.bounds.x = enemy.patrolRight;
                                enemy.velocityX = -enemy.velocityX;
                            }
                        }
                    }
                }

                // Mise à jour du boss
                if (arenaLocked && boss.isAlive)
                {
                    const std::size_t shotsBefore = enemyProjectiles.size();

                    updateBoss(
                        boss,
                        deltaTime,
                        player.bounds,
                        enemyProjectiles
                    );

                    if (enemyProjectiles.size() > shotsBefore)
                    {
                        if (boss.phase == BossPhase::PhaseOne)
                        {
                            playSound(audio.dragonShot);
                        }
                        else
                        {
                            playSound(audio.dragonVolley);
                        }
                    }
                }

                // Mise à jour des projectiles ennemis
                for (auto it = enemyProjectiles.begin();
                    it != enemyProjectiles.end(); )
                {
                    updateProjectile(*it, deltaTime);

                    // Marge de suppression hors caméra
                    constexpr float projectileMargin = 200.0f;

                    // Limites de suppression des projectiles
                    const float cameraLeft =
                        static_cast<float>(cameraX) - projectileMargin;

                    const float cameraLimitRight =
                        cameraRight + projectileMargin;

                    const float cameraTop = -projectileMargin;

                    const float cameraBottom =
                        static_cast<float>(height) + projectileMargin;

                    // Suppression des projectiles trop éloignés de la caméra
                    if (it->bounds.x + it->bounds.w < cameraLeft ||
                        it->bounds.x > cameraLimitRight ||
                        it->bounds.y + it->bounds.h < cameraTop ||
                        it->bounds.y > cameraBottom)
                    {
                        it = enemyProjectiles.erase(it);
                        continue;
                    }

                    // Collision entre un projectile ennemi et le joueur
                    if (SDL_HasRectIntersectionFloat(
                        &it->bounds, &player.bounds))
                    {
                        if (player.health > 0 &&
                            player.invincibilityTimer <= 0.0f)
                        {
                            --player.health;

                            player.invincibilityTimer = 1.0f;

                            SDL_Log("Player health: %d", player.health);
                        }

                        it = enemyProjectiles.erase(it);
                    }
                    else
                    {
                        ++it;
                    }
                }

                // Création d'un projectile du joueur
                if (shootPressed)
                {
                    constexpr float shotSize = 8.0f;
                    constexpr float shotSpeed = 320.0f;

                    const bool* keyboard = SDL_GetKeyboardState(nullptr);

                    float aimY = 0.0f;

                    // Gestion des tirs en diagonale
                    if (keyboard[SDL_SCANCODE_UP])
                    {
                        aimY = -1.0f;
                    }
                    else if (keyboard[SDL_SCANCODE_DOWN])
                    {
                        aimY = 1.0f;
                    }

                    // Le tir part du côté où regarde le joueur
                    float startX = player.bounds.x + player.bounds.w;

                    if (player.facingX < 0.0f)
                    {
                        startX = player.bounds.x - shotSize;
                    }

                    const float startY =
                        player.bounds.y +
                        (player.bounds.h - shotSize) / 2.0f;

                    // Conservation de la vitesse en diagonale
                    float axisSpeed = shotSpeed;

                    if (aimY != 0.0f)
                    {
                        axisSpeed *= 0.70710678f;
                    }

                    Projectile projectile{};

                    projectile.bounds = {
                        startX,
                        startY,
                        shotSize,
                        shotSize
                    };

                    projectile.velocityX = player.facingX * axisSpeed;
                    projectile.velocityY = aimY * axisSpeed;

                    projectiles.push_back(projectile);
                    playSound(audio.attackSound);

                }

                // Mise à jour des projectiles du joueur
                for (auto it = projectiles.begin();
                    it != projectiles.end(); )
                {
                    // Mémorisation de la position précédente
                    const SDL_FRect previousBounds = it->bounds;

                    updateProjectile(*it, deltaTime);

                    // Position précédente et actuelle du bas du projectile
                    const float previousBottom =
                        previousBounds.y + previousBounds.h;

                    const float currentBottom =
                        it->bounds.y + it->bounds.h;

                    // Rebond uniquement lors du franchissement du sol
                    if (it->velocityY > 0.0f &&
                        previousBottom <= ground.bounds.y &&
                        currentBottom >= ground.bounds.y &&
                        currentBottom > previousBottom)
                    {
                        // Calcul du moment du contact avec le sol
                        const float contactTime =
                            (ground.bounds.y - previousBottom) /
                            (currentBottom - previousBottom);

                        // Position horizontale du projectile au contact
                        const float projectileCenterX =
                            previousBounds.x +
                            previousBounds.w / 2.0f +
                            (it->bounds.x - previousBounds.x) * contactTime;

                        bool aboveGap = false;

                        // Vérification de la présence d'un trou
                        for (const Gap& gap : gaps)
                        {
                            if (projectileCenterX >= gap.x &&
                                projectileCenterX < gap.x + gap.width)
                            {
                                aboveGap = true;
                                break;
                            }
                        }

                        // Rebond uniquement sur une partie solide
                        if (!aboveGap &&
                            projectileCenterX >= 0.0f &&
                            projectileCenterX < levelendX)
                        {
                            it->bounds.y = ground.bounds.y - it->bounds.h;

                            it->velocityY = -it->velocityY;
                        }
                    }

                    // Marge de suppression hors caméra
                    constexpr float projectileMargin = 200.0f;

                    // Suppression des projectiles trop éloignés
                    // ou tombés dans le vide
                    if (it->bounds.x + it->bounds.w <
                        static_cast<float>(cameraX) - projectileMargin ||
                        it->bounds.x > cameraRight + projectileMargin ||
                        it->bounds.y + it->bounds.h < -projectileMargin ||
                        it->bounds.y >= static_cast<float>(height))
                    {
                        it = projectiles.erase(it);
                        continue;
                    }

                    bool hitEnemy = false;

                    // Collision entre un projectile du joueur et le boss
                    if (arenaLocked && boss.isAlive && !boss.isDying &&
                        SDL_HasRectIntersectionFloat(
                            &it->bounds, &boss.bounds))
                    {
                        // Perte d'un point de vie
                        --boss.health;
                        boss.hitFlashTimer = 0.1f;

                        SDL_Log("Boss HP: %d / %d",
                            boss.health, boss.maxHealth);

                        // Vérification de la mort du boss
                        if (boss.health <= 0)
                        {

                            boss.isDying = true;
                            boss.deathTimer = 2.0f;

                            enemyProjectiles.clear();

                            // Récompense pour la victoire contre le boss
                            player.score += 1000;

                            SDL_Log("Boss defeated!");
                        }

                        // Suppression du projectile
                        it = projectiles.erase(it);
                        continue;
                    }

                    // Collision entre un projectile et les ennemis
                    for (Enemy& enemy : enemies)
                    {
                        if (enemy.isAlive &&
                            SDL_HasRectIntersectionFloat(
                                &it->bounds, &enemy.bounds))
                        {
                            --enemy.health;

                            enemy.isAlive = enemy.health > 0;

                            // Ajout du score après la mort d'un ennemi
                            if (!enemy.isAlive)
                            {
                                player.score += 100;

                                SDL_Log("Score: %d", player.score);
                            }

                            hitEnemy = true;

                            // Un projectile ne touche qu'un seul ennemi
                            break;
                        }
                    }

                    // Suppression du projectile après collision
                    if (hitEnemy)
                    {
                        it = projectiles.erase(it);
                    }
                    else
                    {
                        ++it;
                    }
                }

                // Collision directe entre le joueur et les ennemis
                if (player.health > 0 &&
                    player.invincibilityTimer <= 0.0f)
                {
                    for (const Enemy& enemy : enemies)
                    {
                        if (enemy.isAlive &&
                            SDL_HasRectIntersectionFloat(
                                &player.bounds, &enemy.bounds))
                        {
                            --player.health;
                            playSound(audio.damageSound);

                            player.invincibilityTimer = 1.0f;

                            SDL_Log("Player health: %d", player.health);

                            break;
                        }
                    }
                }

                // Collision directe entre le joueur et le boss
                if (arenaLocked &&
                    boss.isAlive &&
                    !boss.isDying &&
                    player.health > 0 &&
                    player.invincibilityTimer <= 0.0f &&
                    SDL_HasRectIntersectionFloat(
                        &player.bounds, &boss.bounds))
                {
                    --player.health;

                    player.invincibilityTimer = 1.0f;

                    SDL_Log("Player health: %d", player.health);
                }

                // Passage à l'écran de défaite
                if (player.health <= 0)
                {
                    menuIndex = 0;
                    gameState = GameState::GAME_OVER;
                    break;
                }

                // Victoire après la mort du dragon
                if (levelEndWhen == "bossDefeated" && arenaLocked && !boss.isAlive && player.health > 0)
                {
                    gameState = GameState::VICTORY;
                    menuIndex = 0;
                    break;
                }

                const bool doorVisible = levelEndWhen == "playerReachesDoor" && cameraRight >= doorX;
                int remainingEnemies = 0;
                bool waveFinished = false;

                if (doorVisible)
                {
                    const SDL_FRect lastScreen{
                        std::max(0.0f, levelendX - width), 0.0f,
                        std::min(levelendX, static_cast<float>(width)), static_cast<float>(height)
                    };

                    for (const Enemy& enemy : enemies)
                    {
                        if (enemy.isAlive && SDL_HasRectIntersectionFloat(&enemy.bounds, &lastScreen))
                        {
                            ++remainingEnemies;
                        }
                    }

                    waveFinished = nextSpawnIndex == spawns.size() && remainingEnemies == 0;
                }

                // Passage au niveau suivant
                if (waveFinished &&
                    player.bounds.x + player.bounds.w >= levelendX - 4.0f &&
                    player.isGrounded)
                {
                    levelStart = player;
                    currentLevel++;
                    renderFrames = 0;
                    renderTotal = 0.0;
                    averageMs = 0.0;

                    // Chargement du nouveau niveau
                    if (!loadLevel(currentLevel, spawns, platforms, gaps, doorX, levelTitle, levelEndWhen, scrollSpeed))
                    {
                        loadError = true;
                        menuIndex = 0;
                        gameState = GameState::MAINMENU;
                        break;
                    }

                    // Suppression des ennemis et projectiles du niveau précédent
                    enemies.clear();
                    projectiles.clear();
                    enemyProjectiles.clear();

                    nextSpawnIndex = 0;

                    // Repositionnement du joueur
                    cameraX = 0.0;
                    player.bounds.x = 0.0f;
                    player.bounds.y = ground.bounds.y - player.bounds.h;

                    // Réinitialisation du mouvement
                    player.velocityY = 0.0f;
                    player.isGrounded = true;
                    player.jumpHoldTimer = 0.0f;
                    player.facingX = 1.0f;

                    // Protection temporaire
                    player.invincibilityTimer = 1.0f;

                    // Mise à jour de la dernière position sûre
                    lastSafeX = player.bounds.x;
                    lastSafeY = player.bounds.y;

                    // Actualisation de la porte et des limites du niveau
                    doorBounds.x = doorX;
                    levelendX = doorBounds.x + doorBounds.w;

                    SDL_Log("Level %d loaded!", currentLevel);

                    break;
                }

                const SDL_FRect view{
                    static_cast<float>(cameraX), 0.0f,
                    static_cast<float>(width), static_cast<float>(height)
                };

                for (Enemy& enemy : enemies)
                {
                    if (enemy.isAlive && enemy.species == EnemySpecies::Goblin &&
                        !enemy.spawnSoundPlayed &&
                        SDL_HasRectIntersectionFloat(&view, &enemy.bounds))
                    {
                        playSound(audio.goblinSpawn);
                        enemy.spawnSoundPlayed = true;
                    }
                }

                // Affichage de toute la scène
                const Uint64 renderStart = debugMode ? SDL_GetTicksNS() : 0;
                drawScene(
                    renderer,
                    ground,
                    platforms,
                    gaps,
                    platformTexture,
                    dungeonTexture,
                    doorBounds,
                    doorTexture,
                    player,
                    enemies,
                    projectiles,
                    enemyProjectiles,
                    direction,
                    textures,
                    enemyTextures,
                    boss,
                    bossTextures,
                    layers,
                    cameraX,
                    levelProgress,
                    currentLevel,
                    levelTitle
                );

                if (doorVisible)
                {
                    SDL_FRect banner{ 176, 98, 448, 32 };
                    SDL_SetRenderDrawColor(renderer, 15, 23, 38, 255);
                    SDL_RenderFillRect(renderer, &banner);
                    SDL_SetRenderScale(renderer, 2.0f, 2.0f);
                    if (waveFinished)
                    {
                        SDL_SetRenderDrawColor(renderer, 100, 255, 160, 255);
                        SDL_RenderDebugText(renderer, 148, 53, "Porte ouverte");
                    }
                    else
                    {
                        SDL_SetRenderDrawColor(renderer, 255, 210, 90, 255);
                        SDL_RenderDebugTextFormat(renderer, 116, 53,
                            "Ennemis restants : %d", remainingEnemies + static_cast<int>(spawns.size() - nextSpawnIndex));
                    }
                    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
                }

                if (debugMode)
                {
                    int enemyCount = 0;
                    for (const Enemy& enemy : enemies)
                    {
                        if (enemy.isAlive)
                        {
                            ++enemyCount;
                        }
                    }
                    if (boss.isAlive && !boss.isDying)
                    {
                        ++enemyCount;
                    }

                    int nextDistance = -1;
                    if (nextSpawnIndex < spawns.size())
                    {
                        nextDistance = spawns[nextSpawnIndex].distance;
                    }

                    const int projectileCount = static_cast<int>(projectiles.size() + enemyProjectiles.size());
                    drawDebug(renderer, static_cast<int>(cameraX), static_cast<int>(cameraRight),
                        nextDistance, enemyCount, projectileCount, averageMs);
                }

                SDL_RenderPresent(renderer);

                if (debugMode)
                {
                    renderTotal += (SDL_GetTicksNS() - renderStart) / 1000000.0;
                    ++renderFrames;
                    if (renderFrames == 60)
                    {
                        averageMs = renderTotal / renderFrames;
                        SDL_Log("Niveau %d : rendu moyen sur 60 images = %.3f ms", currentLevel, averageMs);
                        renderFrames = 0;
                        renderTotal = 0.0;
                    }
                }

                break;
            }

            case GameState::PAUSED:
            {
                drawPausedMenu(renderer, menuIndex);
                break;
            }

            case GameState::GAME_OVER:
            {
                drawGameOver(renderer, menuIndex, player);
                break;
            }

            case GameState::VICTORY:
            {
                drawVictory(renderer, menuIndex, player);
                break;
            }
            }

            SDL_Delay(16);
        }
    }
}

// Initialisation et lancement du jeu
int Game::run()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
    {
        SDL_Log("SDL initialization failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    if (!SDL_CreateWindowAndRenderer(
        "Super Slime Adventure",
        width,
        height,
        0,
        &window,
        &renderer))
    {
        SDL_Log("Window creation failed: %s", SDL_GetError());

        SDL_Quit();

        return 1;
    }

    // Chargement des textures
    SlimeTextures textures{};
    EnemyTextures enemyTextures{};
    BossTextures bossTextures{};

    const bool loaded =
        loadSlimeTextures(renderer, textures);

    const bool enemyLoaded =
        loadEnemyTextures(renderer, enemyTextures);

    GameAudio audio{};
    loadGameAudio(audio);

    const bool bossLoaded =
        loadBossTextures(renderer, bossTextures);

    if (loaded && enemyLoaded && bossLoaded)
    {
        play(renderer, textures, enemyTextures, bossTextures, audio);
    }
    freeGameAudio(audio);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return loaded && enemyLoaded && bossLoaded ? 0 : 1;
}
