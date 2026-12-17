#include "Level.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iomanip>

bool loadEnemySpawns(const std::string& path, std::vector<EnemySpawn>& spawns)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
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
		std::string speciesName;
        EnemySpawn spawn{};

        if (!(row >> equals >> speciesName >> typeName >> spawn.distance >> spawn.entry
            >> spawn.platformId) || equals != '=')
        {
            SDL_Log("%s, ligne %d : format attendu enemy.spawn = espece type distance entree support;", path.c_str(), lineNumber);
            return false;
        }

		if (!parseEnemySpecies(speciesName, spawn.species))
		{
			SDL_Log("%s, ligne %d : espece inconnue dans enemy.spawn : %s",
                path.c_str(), lineNumber, speciesName.c_str());
			return false;
		}

        if (!parseEnemyType(typeName, spawn.type))
        {
            SDL_Log("%s, ligne %d : type inconnu dans enemy.spawn : %s",
                path.c_str(), lineNumber, typeName.c_str());
            return false;
        }

        if (spawn.distance < 0)
        {
            SDL_Log("%s, ligne %d : distance negative dans enemy.spawn (%d)", path.c_str(), lineNumber, spawn.distance);
            return false;
        }

        if (spawn.entry < 0 || spawn.entry > 7)
        {
            SDL_Log("%s, ligne %d : entree %d invalide, valeur attendue de 0 a 7", path.c_str(), lineNumber, spawn.entry);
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
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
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
            equals != '=')
        {
            SDL_Log("%s, ligne %d : format attendu platform = id x y largeur hauteur;", path.c_str(), lineNumber);
            return false;
        }

        if (bounds.w <= 0.0f || bounds.h <= 0.0f)
        {
            SDL_Log("%s, ligne %d : platform %s, largeur et hauteur attendues > 0", path.c_str(), lineNumber, platform.id.c_str());
            return false;
        }

        loadedPlatforms.push_back(platform);
    }

    platforms.swap(loadedPlatforms);
    return true;
}

bool loadDoorX(const std::string& path, float& doorX)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line.substr(0, line.find(';')));
        std::string key;
        row >> key;
        if (key != "door.x")
        {
            continue;
        }
        char equals{};
        if (!(row >> equals >> doorX) || equals != '=' || doorX < 0.0f)
        {
            SDL_Log("%s, ligne %d : door.x attend un nombre >= 0 apres le signe =", path.c_str(), lineNumber);
            return false;
        }
        return true;
    }
    SDL_Log("%s : door.x manquant", path.c_str());
    return false;
}

bool loadGaps(const std::string& path, std::vector<Gap>& gaps)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
        return false;
    }

    std::vector<Gap> loadedGaps;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line.substr(0, line.find(';')));

        std::string key;
        row >> key;

        if (key != "gap")
        {
            continue;
        }

        char equals{};
        Gap gap{};
        

       if (!(row >> equals >> gap.x >> gap.width) || equals != '=')
        { 
        SDL_Log("%s, ligne %d : format attendu gap = x largeur;", path.c_str(), lineNumber);
        return false;
        }
       
       if (gap.x < 0.0f || gap.width <= 0.0f)
       {
           SDL_Log("%s, ligne %d : gap attend x >= 0 et largeur > 0", path.c_str(), lineNumber);
           return false;
       }

       loadedGaps.push_back(gap);
    }

    gaps.swap(loadedGaps);
    return true;
}

bool loadLevelTitle(const std::string& path, std::string& levelTitle)
{
    std::ifstream file(path);

    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
        return false;
    }

    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        ++lineNumber;

        std::istringstream row(line);

        std::string key;
        row >> key;

        if (key != "level.title")
        {
            continue;
        }

        // Lecture du signe égal
        char equals{};

        if (!(row >> equals) || equals != '=')
        {
            SDL_Log("%s, ligne %d : signe = attendu apres level.title",
                path.c_str(), lineNumber);
            return false;
        }

     
        row >> std::ws;

        if (row.peek() != '"' ||
            !(row >> std::quoted(levelTitle)) ||
            levelTitle.empty())
        {
            SDL_Log("%s, ligne %d : level.title attend un titre non vide entre guillemets",
                path.c_str(), lineNumber);
            return false;
        }

        // Chargement réussi
        return true;
    }

    SDL_Log("%s : level.title manquant", path.c_str());
    return false;
}

bool loadLevelEndWhen(const std::string& path, std::string& levelEndWhen)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key != "level.endWhen")
        {
            continue;
        }

        char equals{};

        row >> equals;
        row >> std::ws;
        std::getline(row, levelEndWhen, ';');
        if (equals != '=' || row.fail() || row.eof() ||
            (levelEndWhen != "playerReachesDoor" && levelEndWhen != "bossDefeated"))
        {
            SDL_Log("%s, ligne %d : format attendu level.endWhen = playerReachesDoor; ou level.endWhen = bossDefeated;", path.c_str(), lineNumber);
            return false;
        }
        return true;
    }

    SDL_Log("%s : level.endWhen manquant", path.c_str());
    return false;
}

bool loadScrollSpeed(const std::string& path, float& scrollSpeed)
{
    std::ifstream file(path);
    if (!file)
    {
        SDL_Log("Impossible d'ouvrir le fichier %s", path.c_str());
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key != "level.scrollSpeed")
        {
            continue;
        }

        char equals{};
        char end{};
        if (!(row >> equals >> scrollSpeed >> end) ||
            equals != '=' || end != ';' || scrollSpeed <= 0.0f)
        {
            SDL_Log("%s, ligne %d : format attendu level.scrollSpeed = vitesse; avec vitesse > 0", path.c_str(), lineNumber);
            return false;
        }
        return true;
    }

    SDL_Log("%s : level.scrollSpeed manquant", path.c_str());
    return false;
}

bool loadLevel(
    int currentLevel,
    std::vector<EnemySpawn>& spawns,
    std::vector<Platform>& platforms,
    std::vector<Gap>& gaps,
    float& doorX,
    std::string& levelTitle,
    std::string& levelEndWhen,
    float& scrollSpeed)
{
    // Construction du chemin du niveau
    const std::string levelPath =
        "assets/levels/level0" +
        std::to_string(currentLevel) +
        ".txt";

    // Vérification du fichier réellement chargé
    SDL_Log("Loading level: %s", levelPath.c_str());

    SDL_Log("Full path: %s",
        std::filesystem::absolute(levelPath).string().c_str());                                                                                     

    // Chargement des ennemis
    if (!loadEnemySpawns(levelPath, spawns))
    {
        return false;
    }
    // Chargement des plateformes
    if (!loadPlatforms(levelPath, platforms))
    {
        return false;
    }
    // Chargement des trous
    if (!loadGaps(levelPath, gaps))
    {
        return false;
    }
    // Chargement de la porte
    if (!loadDoorX(levelPath, doorX))
    {
        return false;
    }
    
    // Chargement du titre du niveau
    if (!loadLevelTitle(levelPath, levelTitle))
    {
        return false;
    }

    if (!loadLevelEndWhen(levelPath, levelEndWhen))
    {
        return false;
    }

    if (!loadScrollSpeed(levelPath, scrollSpeed))
    {
        return false;
    }

    SDL_Log("Level scrollSpeed: %.2f", scrollSpeed);
    SDL_Log("Level title: %s", levelTitle.c_str());
    SDL_Log("Level endWhen: %s", levelEndWhen.c_str());

    return true;

    
}