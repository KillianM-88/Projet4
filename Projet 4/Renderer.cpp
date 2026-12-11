#include "Renderer.h"
#include "Enemy.h"

#include <SDL3_image/SDL_image.h>
#include <algorithm>


// Hors du namespace : Parallax.cpp doit pouvoir l'utiliser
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
	void drawSprite(SDL_Renderer* renderer, SDL_Texture* texture, float cellsize, 
        int col, int row, const SDL_FRect& destination)
	{
        if (!texture) {
            return;
        }

		SDL_FRect source{
			col * cellsize, row * cellsize, cellsize, cellsize
		};

		SDL_RenderTexture(renderer, texture, &source, &destination);
	}

    void drawPlayer(SDL_Renderer* renderer, const Player& player,
        float direction, const SlimeTextures& textures, double cameraX)
    {
        constexpr float cellSize = 128.0f;
        const Uint64 timeMs = SDL_GetTicks();
        const Uint64 phase = (timeMs / 100);

        if (player.invincibilityTimer > 0.0f && phase % 2 == 0)
        {
            return;
        }

        SDL_Texture* currentTexture = textures.idle;
        int frameIndex = static_cast<int>((timeMs / 120) % 8);
        float feetY = cellSize;

        if (!player.isGrounded)
        {
            currentTexture = textures.jump;

            // Cette vitesse correspond à l'impulsion de saut dans Player.cpp.
            constexpr float jumpSpeed = 500.0f;
            const float progress = std::clamp(
                (player.velocityY + jumpSpeed) / (2.0f * jumpSpeed),
                0.0f, 1.0f
            );

            frameIndex = static_cast<int>(progress * 12.0f + 0.5f);

            // Position des pieds du slime dans les 13 images du saut.
            constexpr float jumpFeetY[13] = {
                128, 128, 128, 128, 122, 116, 110,
                106, 111, 126, 128, 128, 128
            };

            feetY = jumpFeetY[frameIndex];
        }
        else if (direction != 0.0f)
        {
            currentTexture = textures.walk;
            frameIndex = static_cast<int>((timeMs / 100) % 8);
        }

        SDL_FRect destination{
            player.bounds.x - static_cast<float>(cameraX) + (player.bounds.w - cellSize) / 2.0f,
            player.bounds.y + player.bounds.h - feetY,
            cellSize,
            cellSize
        };

        drawSprite(renderer, currentTexture, cellSize, frameIndex, 0, destination);
    }

    void drawBat(SDL_Renderer* renderer, const Enemy& enemy, SDL_Texture* batTexture, double cameraX)
    {
        constexpr float cellSize = 32.0f;
        int row = 3;
        int col = static_cast<int>((SDL_GetTicks() / 120) % 4);

		SDL_FRect destination{
			enemy.bounds.x - static_cast<float>(cameraX),
			enemy.bounds.y + enemy.bounds.h - cellSize,
			cellSize,
			cellSize
		};

        drawSprite(renderer, batTexture, cellSize, col, row, destination);
    }

	void drawEnemy(SDL_Renderer* renderer, const Enemy& enemy, const EnemyTextures& enemyTextures, double cameraX)
	{
		if (!enemy.isAlive)
		{
			return;
		}

		if (enemy.species == EnemySpecies::Bat)
		{
			drawBat(renderer, enemy, enemyTextures.bat, cameraX);
		}

	}
}

bool loadSlimeTextures(SDL_Renderer* renderer, SlimeTextures& textures)
{
    textures.idle = loadTexture(renderer, "assets/sprites/Idle.png");
    textures.walk = loadTexture(renderer, "assets/sprites/walk.png");
    textures.jump = loadTexture(renderer, "assets/sprites/Jump.png");

    return textures.idle && textures.walk && textures.jump;
}

bool loadGroundTexture(SDL_Renderer* renderer, Ground& ground)
{
	ground.texture = loadTexture(renderer, "assets/ground.png");
	return ground.texture;
}

bool loadPlatformTexture(SDL_Renderer* renderer, Platform& platform)
{
	platform.texture = loadTexture(renderer, "assets/platform.png");
	return platform.texture;
}

bool loadEnemyTextures(SDL_Renderer* renderer, EnemyTextures& textures)
{
	textures.bat = loadTexture(renderer, "assets/sprites/bat.png");

	return textures.bat;
}

void drawHud(SDL_Renderer* renderer, const Player& player)
{
	const float scale = 3.0f;
    const float scale_pos = 2.0f;

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_SetRenderScale(renderer, scale, scale);
    SDL_RenderDebugTextFormat(renderer, 20.0f / scale , 15.0f / scale, "HP : %d", player.health);
    SDL_RenderDebugTextFormat(renderer, 20.0f / scale, 42.0f / scale, "Score : %d", player.score);

    SDL_SetRenderScale(renderer, scale_pos, scale_pos);
    SDL_RenderDebugTextFormat(renderer, 562.0f / scale_pos, 15.0f / scale_pos, "Position : %d", static_cast<int>(player.bounds.x));
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);

}
void drawScene(
    SDL_Renderer* renderer,
    const Ground& ground,
    const Player& player,
    const Enemy& enemy,
    const EnemyTextures& enemyTextures,
    const std::vector<Projectile>& projectiles,
    float direction,
    const SlimeTextures& textures,
    const std::array<Layer, 5>& layers,
    double cameraX)

{
    SDL_SetRenderDrawColor(renderer, 20, 30, 48, 255);
    SDL_RenderClear(renderer);
    
    // Le parallax se dessine après le clear mais AVANT le sol et le joueur,
    // sinon il les recouvrirait (SDL dessine dans l'ordre des appels)
    drawLayers(renderer, layers, cameraX);

    if (ground.texture)
    {
        float tileW = 0.0f, tileH = 0.0f;
        SDL_GetTextureSize(ground.texture, &tileW, &tileH);

        float offset = std::fmod(static_cast<float>(cameraX), tileW);
        if (offset < 0.0f) offset += tileW;
        offset = std::floor(offset);

        for (float x = -offset; x < ground.bounds.w; x += tileW)
        {
            SDL_FRect destination{ x, ground.bounds.y, tileW, ground.bounds.h };
            SDL_RenderTexture(renderer, ground.texture, nullptr, &destination);
        }
    }
 

    SDL_FRect enemyScreen = enemy.bounds;
    enemyScreen.x -= static_cast<float>(cameraX);

	if (enemy.isAlive)
	{
		SDL_SetRenderDrawColor(renderer, 220, 70, 70, 255);
		SDL_RenderFillRect(renderer, &enemyScreen);
	}
   

    SDL_SetRenderDrawColor(renderer, 70, 220, 255, 255);
    for (const Projectile& projectile : projectiles)
    {
        SDL_FRect projScreen = projectile.bounds;
        projScreen.x -= static_cast<float>(cameraX);
        SDL_RenderFillRect(renderer, &projScreen);
    }

    drawPlayer(renderer, player, direction, textures, cameraX);
	drawHud(renderer, player);
    SDL_RenderPresent(renderer);
}