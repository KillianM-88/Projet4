#include "Level.h"
#include <fstream>
#include <sstream>

bool loadEnemySpawns(const std::string& path, std::vector<EnemySpawn>& spawns)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Cannot open level: %s", path.c_str());
        return false;
    }

    std::vector<EnemySpawn> loadedSpawns;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;

        // Le point-virgule termine la ligne dans notre format de niveau.
        std::istringstream row(line.substr(0, line.find(';')));
        std::string key;
        row >> key;

        if (key != "enemy.spawn")
        {
            continue;
        }

        char equals = '\0';
        std::string typeName;
        EnemySpawn spawn{};

        if (!(row >> equals >> typeName >> spawn.distance >> spawn.entry
            >> spawn.platformId) || equals != '=')
        {
            SDL_Log("Invalid enemy.spawn at line %d", lineNumber);
            return false;
        }

        if (!parseEnemyType(typeName, spawn.type))
        {
            SDL_Log("Unknown enemy type '%s' at line %d",
                typeName.c_str(), lineNumber);
            return false;
        }

        if (spawn.distance < 0 || spawn.entry < 0 || spawn.entry > 7)
        {
            SDL_Log("Invalid spawn distance or entry at line %d", lineNumber);
            return false;
        }

        loadedSpawns.push_back(spawn);
    }

    spawns.swap(loadedSpawns);
    return true;
}

bool loadPlatforms(const std::string& path, std::vector<Platform>& platforms)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Cannot open level: %s", path.c_str());
        return false;
    }

    std::vector<Platform> loadedPlatforms;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line.substr(0, line.find(';')));

        std::string key;
        row >> key;

        if (key != "platform")
        {
            continue;
        }

        char equals{};
        Platform platform{};
        SDL_FRect& bounds = platform.bounds;

        if (!(row >> equals >> platform.id >> bounds.x >> bounds.y
            >> bounds.w >> bounds.h) ||
            equals != '=' || bounds.w <= 0.0f || bounds.h <= 0.0f)
        {
            SDL_Log("Invalid platform at line %d", lineNumber);
            return false;
        }

        loadedPlatforms.push_back(platform);
    }

    platforms.swap(loadedPlatforms);
    return true;
}

bool loadStairs(const std::string& path, float groundY, std::vector<SDL_FRect>& stairs)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Cannot open level: %s", path.c_str());
        return false;
    }

    std::vector<SDL_FRect> loadedStairs;
    std::string line;
    int lineNumber = 0;

	float startX = -1.0f;
    int entry = 0;
	int stairs_number = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line.substr(0, line.find(';')));

        std::string key;
        row >> key;

		if (key == "stairs.start")
		{
			char equals{};
			if (!(row >> equals >> startX >> entry) || equals != '=' || startX < 0.0f || entry < 0 || entry > 7)
			{
				SDL_Log("Invalid stairs.start at line %d", lineNumber);
				return false;
			}
		}
        else if (key == "stairs.number")
        {
            char equals{};
            if (!(row >> equals >> stairs_number) || equals != '=' || stairs_number <= 0)
            {
                SDL_Log("Invalid stairs.number at line %d", lineNumber);
                return false;
            }
        }
	
    }

	if (startX < 0.0f || stairs_number <= 0)
	{
		SDL_Log("Missing stairs.start or stairs.number in level file");
		return false;
	}

	constexpr float stairWidth = 26.0f; 
	constexpr float stairHeight = 16.0f; 
    for (int i = 0; i < stairs_number; ++i)
    {
		SDL_FRect stair{};
		stair.x = startX + i * stairWidth;
		stair.y = groundY - (i + 1) * stairHeight;
		stair.w = stairWidth;
		stair.h = stairHeight;
		loadedStairs.push_back(stair);
	}
	stairs.swap(loadedStairs);
	return true;
}
