#include "Projectile.h"

void updateProjectile(Projectile& projectile, float deltaTime)
{
	projectile.animationTime += deltaTime;
	projectile.bounds.x += projectile.velocityX * deltaTime;
	projectile.bounds.y += projectile.velocityY * deltaTime;
}
