#include "Enemy.h"

void updateEnemy(Enemy& enemy, float deltaTime)
{
	enemy.bounds.x += enemy.velocityX * deltaTime;
}
