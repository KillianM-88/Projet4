#pragma once

enum class GameState
{
	MAINMENU,
	CONTROLS,
	PLAYING,
	PAUSED,
	GAME_OVER,
	VICTORY
};

class Game
{
public:
    int run();
};