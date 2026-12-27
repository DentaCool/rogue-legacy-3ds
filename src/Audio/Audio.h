// Sound (DS2DEngine SoundManager.cs, subset): plays the cues converted by
// tools/convert_audio.cpp (assets/audio/sfx/<Cue>.snd, assets/audio/music/
// <Cue>.snd: mono int16 at 22050 Hz). Sound effects are loaded on their
// first use and kept; the music track is loaded whole when it starts.
// Mixing runs in the platform's audio thread (plat_audio_open). Without a
// sound device or without the converted files, every call does nothing.
#pragma once

#include <initializer_list>

namespace Audio
{
	bool Init(const char *assetsDir);
	void Quit();

	// SoundManager.PlaySound(name): one of the names at random, like the
	// original's PlaySound("Attack1", "Attack2", "Attack3")
	void PlaySound(const char *cue);
	void PlaySound(const char *cue1, const char *cue2);
	void PlaySound(const char *cue1, const char *cue2, const char *cue3);
	// The longer lists; "Blank" is silence, as in the original's banks
	void PlaySound(std::initializer_list<const char *> cues);
	void PlaySound3D(float distance, std::initializer_list<const char *> cues);
	// SoundManager.Play3DSound: weaker with the distance to the hero (world
	// units; the C# turns the stereo off too)
	void PlaySound3D(float distance, const char *cue, const char *cue2 = nullptr, const char *cue3 = nullptr);
	// SoundManager.PlayMusic: changing to the same song keeps it playing
	void PlayMusic(const char *cue, bool loop = true);
	void StopMusic();
	// Every frame: the rest of the song, read from the disk as it plays
	void Update();
	// A song played once (loop false) that has ended, or no song at all
	bool MusicEnded();
	// One long sound over the music, around and around (the courtyard's rain);
	// nullptr stops it. Asking again for the same one keeps it playing.
	void PlayLoop(const char *cue);

	void DuckMusic(float gain);   // 0..1 of the chosen volume (the screens over the castle)
	void SetVolumes(float sfx, float music);   // 0..1 (GameConfig)
}
