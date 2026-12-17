#include "Enemy.h"
#include <cmath>
#include <string>

bool parseEnemyType(const std::string& typeName, EnemyType& type)
{
    if (typeName == "aimed")
    {
        type = EnemyType::Aimed;
    }
    else if (typeName == "oscillating")
    {
        type = EnemyType::Oscillating;
    }
    else if (typeName == "straight")
    {
        type = EnemyType::Straight;
    }
    else
    {
        return false;
    }

    return true;
}

bool parseEnemySpecies(const std::string& speciesName, EnemySpecies& species)
{
	if (speciesName == "bat")
	{
		species = EnemySpecies::Bat;
	}
	else if (speciesName == "goblin")
	{
		species = EnemySpecies::Goblin;
	}
	else
	{
		return false;
	}
	return true;
}

void updateEnemy(Enemy& enemy, float deltaTime,
    const SDL_FRect& playerBounds,
    std::vector<Projectile>& enemyProjectiles)
{
    if (!enemy.isAlive)
        return;

    switch (enemy.type)
    {
    case EnemyType::Straight:
        enemy.bounds.x += enemy.velocityX * deltaTime;
        break;

    case EnemyType::Oscillating:
    {
        enemy.bounds.x += enemy.velocityX * deltaTime;

        if (enemy.species == EnemySpecies::Bat)
        {
            enemy.flightTime += deltaTime;
            enemy.bounds.y = enemy.startY + 50.0f * std::sin(enemy.flightTime * 2.0f);
        }
        break;
    }

    case EnemyType::Aimed:
    {
        enemy.shotCooldown -= deltaTime;
        if (enemy.shotCooldown > 0.0f)
            break;

        const float enemyX = enemy.bounds.x + enemy.bounds.w / 2.0f;
        const float enemyY = enemy.bounds.y + enemy.bounds.h / 2.0f;
        const float dx = (playerBounds.x + playerBounds.w / 2.0f) - enemyX;
        const float dy = (playerBounds.y + playerBounds.h / 2.0f) - enemyY;
        const float distance = std::sqrt(dx * dx + dy * dy);

        if (distance > 0.0f)
        {
            constexpr float shotSize = 8.0f;
            constexpr float shotSpeed = 120.0f;

            Projectile shot{};
            shot.bounds = {
                enemyX - shotSize / 2.0f, enemyY - shotSize / 2.0f,
                shotSize, shotSize
            };
            shot.velocityX = (dx / distance) * shotSpeed;
            shot.velocityY = (dy / distance) * shotSpeed;

            enemyProjectiles.push_back(shot);
            enemy.shotCooldown = 1.0f;
        }
        break;
    }
    } 
} 