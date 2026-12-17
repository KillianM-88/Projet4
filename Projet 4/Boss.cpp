#include "Boss.h"
#include <cmath>

void updateBoss(
    Boss& boss,
    float deltaTime,
    const SDL_FRect& playerBounds,
    std::vector<Projectile>& enemyProjectiles)
{
    // Arrêter la mise à jour si le boss est mort
    if (!boss.isAlive)
    {
        return;
    }

    if (boss.isDying)
    {
        
        boss.deathTimer -= deltaTime;

        
        boss.bounds.y += 80.0f * deltaTime;

        if (boss.deathTimer <= 0.0f)
        {
            boss.isAlive = false;
            boss.isDying = false;
        }

        return;
    }

    if (boss.hitFlashTimer > 0.0f)
    {
        boss.hitFlashTimer -= deltaTime;
    }

    // Déplacement vertical du dragon
    boss.bounds.y += boss.velocityY * deltaTime;

    // Limites de déplacement
    constexpr float topLimit = 100.0f;
    constexpr float bottomLimit = 500.0f;

    // Limite supérieure
    if (boss.bounds.y <= topLimit)
    {
        boss.bounds.y = topLimit;
        boss.velocityY = std::abs(boss.velocityY);
    }
    // Limite inférieure
    else if (boss.bounds.y + boss.bounds.h >= bottomLimit)
    {
        boss.bounds.y = bottomLimit - boss.bounds.h;
        boss.velocityY = -std::abs(boss.velocityY);
    }

    // Changement de phase à 50 % des PV
    if (boss.phase == BossPhase::PhaseOne &&
        boss.health <= boss.maxHealth / 2)
    {
        boss.phase = BossPhase::PhaseTwo;

        // Augmentation de la vitesse de 50 %
        boss.velocityY *= 1.5f;

        SDL_Log("Boss Phase 2!");
    }

    // Gestion du délai entre les attaques
    if (!boss.isPreparingAttack)
    {
        boss.shotCooldown -= deltaTime;

        if (boss.shotCooldown <= 0.0f)
        {
            boss.isPreparingAttack = true;
            boss.attackWarningTimer = 0.5f;
        }
    }
    else
    {
        // Décompte de l'avertissement
        boss.attackWarningTimer -= deltaTime;

        if (boss.attackWarningTimer <= 0.0f)
        {
            boss.isPreparingAttack = false;

            // Centre du dragon
            const float bossX = boss.bounds.x + boss.bounds.w / 2.0f;
            const float bossY = boss.bounds.y + boss.bounds.h / 2.0f;

            // Direction vers le centre du joueur
            const float dx =
                (playerBounds.x + playerBounds.w / 2.0f) - bossX;

            const float dy =
                (playerBounds.y + playerBounds.h / 2.0f) - bossY;

            // Distance entre le joueur et le dragon
            const float distance = std::sqrt(dx * dx + dy * dy);

            // Taille et vitesse des projectiles
            constexpr float shotSize = 12.0f;
            constexpr float shotSpeed = 200.0f;

            // Délai avant le prochain avertissement
            boss.shotCooldown =
                (boss.phase == BossPhase::PhaseOne) ? 1.5f : 0.5f;

            // Éviter une division par zéro
            if (distance > 0.0f)
            {
                // Première phase : tir dirigé
                if (boss.phase == BossPhase::PhaseOne)
                {
                    Projectile shot{};

                    shot.bounds = {
                        bossX - shotSize / 2.0f,
                        bossY - shotSize / 2.0f,
                        shotSize,
                        shotSize
                    };

                    shot.velocityX = (dx / distance) * shotSpeed;
                    shot.velocityY = (dy / distance) * shotSpeed;

                    enemyProjectiles.push_back(shot);
                }
                else
                {
                    // Deuxième phase : tir en éventail
                    constexpr float pi = 3.14159265f;

                    // Angle dirigé vers le joueur
                    const float baseAngle = std::atan2(dy, dx);

                    // Création des cinq projectiles
                    for (int i = -2; i <= 2; ++i)
                    {
                        Projectile shot{};

                        // Position de départ du projectile
                        shot.bounds = {
                            bossX - shotSize / 2.0f,
                            bossY - shotSize / 2.0f,
                            shotSize,
                            shotSize
                        };

                        // Décalage de chaque projectile
                        const float angleOffset = i * 20.0f;

                        // Conversion en radians
                        const float angle =
                            baseAngle + angleOffset * pi / 180.0f;

                        // Calcul de la direction du projectile
                        shot.velocityX = std::cos(angle) * shotSpeed;
                        shot.velocityY = std::sin(angle) * shotSpeed;

                        // Ajout du projectile
                        enemyProjectiles.push_back(shot);
                    }
                }
            }
        }
    }
}