#include "Audio.h"

bool loadSound(Sound& sound, const char* path)
{

	if (!SDL_LoadWAV(path, &sound.spec, &sound.buffer, &sound.length))
	{
		SDL_Log("Failed to load sound %s: %s", path, SDL_GetError());
		return false;
	}

	sound.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sound.spec, nullptr, nullptr);
	if (!sound.stream)
	{
		SDL_Log("Failed to open audio stream for %s: %s", path, SDL_GetError());
		SDL_free(sound.buffer);
		sound.buffer = nullptr;
		return false;
	}

	SDL_ResumeAudioStreamDevice(sound.stream);
	return true;
}

void playSound(const Sound& sound)
{
	if (!sound.stream || !sound.buffer || sound.length == 0)
	{
		return;
	}
	SDL_ClearAudioStream(sound.stream);
	SDL_PutAudioStreamData(sound.stream, sound.buffer, static_cast<int>(sound.length));
}

void updateMusic(const Sound& music)
{
	if (!music.stream || !music.buffer || music.length == 0)
	{
		return;
	}

	if (SDL_GetAudioStreamQueued(music.stream) < static_cast<int>(music.length / 4))
	{
		SDL_PutAudioStreamData(music.stream, music.buffer, static_cast<int>(music.length));
	}
}

void freeSound(Sound& sound)
{
	if (sound.stream != nullptr)
	{
		SDL_DestroyAudioStream(sound.stream);
		sound.stream = nullptr;
	}

	if (sound.buffer != nullptr)
	{
		SDL_free(sound.buffer);
		sound.buffer = nullptr;
		sound.length = 0;
	}
}

bool loadGameAudio(GameAudio& audio)
{
	bool attackOk = loadSound(audio.attackSound, "assets/audio/shoot.wav");
	bool jumpOk   = loadSound(audio.jumpSound,   "assets/audio/shoot.wav");
	bool damageOk = loadSound(audio.damageSound, "assets/audio/shoot.wav");
	bool musicOk  = loadSound(audio.Music, "assets/audio/shoot.wav");

	return attackOk && jumpOk && damageOk && musicOk;
	// Plus tard : return attackOk && damageOk && jumpOk && musicOk;
}

void freeGameAudio(GameAudio& audio)
{
	freeSound(audio.attackSound);
	freeSound(audio.jumpSound);
	freeSound(audio.damageSound);
	freeSound(audio.Music);
}