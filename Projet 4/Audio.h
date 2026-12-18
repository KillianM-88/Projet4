#pragma once
#include <SDL3/SDL.h>
struct Sound
{
	SDL_AudioSpec spec{};
	Uint8* buffer = nullptr;
	Uint32 length = 0;
	SDL_AudioStream* stream = nullptr;
};

struct GameAudio
{
	Sound attackSound;
	Sound jumpSound;
	Sound damageSound;
	Sound Music;
	Sound goblinSpawn;
	Sound dragonShot;
	Sound dragonVolley;

	/*
	*
	Sound deathSound;
	Sound bossDeathSound;
	Sound bossAttackSound;
	Sound bossRoarSound;
	Sound backgroundMusic;*/
};

bool loadSound(Sound& sound, const char* path, float gain = 1.0f);
void playSound(const Sound& sound);
void updateMusic(const Sound& music);
void freeSound(Sound& sound);
bool loadGameAudio(GameAudio& audio);
void freeGameAudio(GameAudio& audio);
