#include "Audio.h"

#include "../platform.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Audio
{
	namespace
	{
		const int RATE = 22050;
		const int VOICES = 12;

		struct Clip
		{
			std::vector<int16_t> pcm;
			bool loop = false;
		};

		struct Voice
		{
			const Clip *clip = nullptr;
			size_t pos = 0;
			int gain = 256;   // /256, the distance
		};

		std::string g_dir;
		bool g_open = false;
		// Loaded on first use, kept. The file is read by plat_background:
		// clip and state are only touched under the audio lock
		struct Effect
		{
			std::string path;
			Clip *clip = nullptr;
			bool loaded = false, wanted = false;
			double asked = 0, used = 0;
			int gain = 256;
		};
		std::map<std::string, Effect *> g_sfx;
		int g_musicRequest = 0;   // the last PlayMusic/StopMusic; older loads are dropped
		struct MusicLoad { std::string path; bool loop; int request; };
		int g_loopRequest = 0;
		Clip *g_loop = nullptr;                 // owned, swapped under the lock
		std::string g_loopName;
		size_t g_loopPos = 0;
		// A song is 8 MB: read little by little, never whole (two of them at
		// a change of song did not fit in the 3DS's memory). The file is only
		// touched by plat_background's jobs, one at a time, and deleted there;
		// the counters only under the audio lock.
		struct Stream
		{
			static const uint32_t SIZE = 1 << 17;   // 6 s, the castle's loading takes less
			FILE *file = nullptr;
			uint32_t length = 0, at = 0;            // samples in the file, read so far
			uint32_t written = 0, played = 0;       // in the ring, ever growing
			bool loop = false, ended = false, filling = false;
			int16_t ring[SIZE];
			~Stream() { if (file != nullptr) fclose(file); }
		};
		Stream *g_music = nullptr;              // swapped under the lock
		std::string g_musicName;
		Voice g_voices[VOICES];
		int g_nextVoice = 0;
		int g_sfxGain = 256, g_musicGain = 160;   // /256
	float g_musicVolume = 0.625f, g_musicDuck = 1;

		Clip *Load(const std::string &path)
		{
			FILE *f = fopen(path.c_str(), "rb");
			if (f == nullptr) return nullptr;
			plat_file_raw(f);
			char magic[4];
			uint32_t head[3];
			Clip *c = nullptr;
			if (fread(magic, 1, 4, f) == 4 && memcmp(magic, "RLS1", 4) == 0 && fread(head, 4, 3, f) == 3)
			{
				// No room: no sound, rather than the end of the game
				void *room = malloc((size_t) head[1] * 2 + 65536);
				free(room);
				if (room == nullptr)
				{
					fprintf(stderr, "audio: no memory for %s\n", path.c_str());
					fclose(f);
					return nullptr;
				}
				c = new Clip();
				c->loop = head[2] != 0;
				c->pcm.resize(head[1]);
				if (fread(c->pcm.data(), 2, c->pcm.size(), f) != c->pcm.size())
				{
					delete c;
					c = nullptr;
				}
			}
			fclose(f);
			return c;
		}

		// The audio thread: music + every voice, clamped
		void Mix(int16_t *out, int frames)
		{
			for (int i = 0; i < frames; i++)
			{
				int acc = 0;
				if (g_music != nullptr && g_music->played != g_music->written)
					acc += g_music->ring[g_music->played++ % Stream::SIZE] * g_musicGain >> 8;
				if (g_loop != nullptr && !g_loop->pcm.empty())
				{
					if (g_loopPos >= g_loop->pcm.size()) g_loopPos = 0;
					acc += g_loop->pcm[g_loopPos++] * g_sfxGain >> 8;
				}
				for (Voice &v : g_voices)
				{
					if (v.clip == nullptr) continue;
					if (v.pos >= v.clip->pcm.size())
					{
						v.clip = nullptr;
						continue;
					}
					acc += (v.clip->pcm[v.pos++] * v.gain >> 8) * g_sfxGain >> 8;
				}
				out[i] = (int16_t) (acc > 32767 ? 32767 : acc < -32768 ? -32768 : acc);
			}
		}

		// (audio lock held) A free voice, else the oldest one started
		void Start(const Clip *clip, int gain)
		{
			int slot = -1;
			for (int i = 0; i < VOICES && slot < 0; i++)
				if (g_voices[i].clip == nullptr) slot = i;
			if (slot < 0) slot = g_nextVoice = (g_nextVoice + 1) % VOICES;
			g_voices[slot].clip = clip;
			g_voices[slot].pos = 0;
			g_voices[slot].gain = gain;
		}

		void LoadEffect(void *arg)
		{
			Effect *e = (Effect *) arg;
			Clip *clip = Load(e->path);
			plat_audio_lock();
			e->clip = clip;
			e->loaded = true;
			// Too late, it would no longer match what is seen
			if (clip != nullptr && e->wanted && plat_time() - e->asked < 0.25) Start(clip, e->gain);
			plat_audio_unlock();
		}

		// (a background job) Fills the free part of the ring
		void Fill(Stream *s)
		{
			for (;;)
			{
				plat_audio_lock();
				const uint32_t space = Stream::SIZE - (s->written - s->played), from = s->written % Stream::SIZE;
				plat_audio_unlock();
				uint32_t n = space < Stream::SIZE - from ? space : Stream::SIZE - from;
				if (n > 16384) n = 16384;
				if (n > s->length - s->at) n = s->length - s->at;
				const bool stop = n == 0 || fread(s->ring + from, 2, n, s->file) != n;
				if (!stop) s->at += n;
				plat_audio_lock();
				if (!stop) s->written += n;
				if (s->at == s->length && !s->loop) s->ended = true;
				if (stop && space > 0) s->ended = true;   // a card error: the song stops there
				plat_audio_unlock();
				if (s->at == s->length && s->loop && !stop && fseek(s->file, 16, SEEK_SET) == 0) s->at = 0;
				if (stop || s->ended) return;
			}
		}

		Stream *Open(const std::string &path, bool loop)
		{
			FILE *f = fopen(path.c_str(), "rb");
			if (f == nullptr) return nullptr;
			plat_file_raw(f);
			char magic[4];
			uint32_t head[3];
			if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "RLS1", 4) != 0 || fread(head, 4, 3, f) != 3 || head[1] == 0)
			{
				fclose(f);
				return nullptr;
			}
			Stream *s = new Stream();
			s->file = f;
			s->length = head[1];
			s->loop = loop;
			Fill(s);
			return s;
		}

		void CloseMusic(void *arg) { delete (Stream *) arg; }

		void FillMusic(void *)
		{
			// The song of now: the one of Update() may be gone since
			plat_audio_lock();
			Stream *s = g_music;
			plat_audio_unlock();
			if (s == nullptr) return;
			Fill(s);
			plat_audio_lock();
			s->filling = false;
			plat_audio_unlock();
		}

		// The effects heard longest ago leave when too many are kept (all of
		// them are 32 MB)
		void TrimEffects()
		{
#ifdef __3DS__
			const size_t MOST = (plat_old_3ds() ? 4 : 8) << 20;
#else
			const size_t MOST = 8 << 20;
#endif
			for (;;)
			{
				size_t total = 0;
				auto oldest = g_sfx.end();
				plat_audio_lock();
				for (auto it = g_sfx.begin(); it != g_sfx.end(); ++it)
				{
					const Effect *e = it->second;
					if (!e->loaded || e->clip == nullptr) continue;
					total += e->clip->pcm.size() * 2;
					bool playing = false;
					for (const Voice &v : g_voices) playing |= v.clip == e->clip;
					if (!playing && (oldest == g_sfx.end() || e->used < oldest->second->used)) oldest = it;
				}
				plat_audio_unlock();
				if (total <= MOST || oldest == g_sfx.end()) return;
				delete oldest->second->clip;   // only this thread starts voices on a loaded clip
				delete oldest->second;
				g_sfx.erase(oldest);
			}
		}

		void LoadMusic(void *arg)
		{
			MusicLoad *m = (MusicLoad *) arg;
			plat_audio_lock();
			bool current = m->request == g_musicRequest;
			plat_audio_unlock();
			Stream *clip = current ? Open(m->path, m->loop) : nullptr;
			plat_audio_lock();
			current = m->request == g_musicRequest;
			Stream *drop = clip;
			if (current)
			{
				drop = g_music;
				g_music = clip;
			}
			plat_audio_unlock();
			delete drop;
			delete m;
		}
	}

	void PlayLoop(const char *cue)
	{
		if (!g_open || g_loopName == (cue != nullptr ? cue : "")) return;
		g_loopName = cue != nullptr ? cue : "";
		plat_audio_lock();
		const int request = ++g_loopRequest;
		Clip *old = g_loop;
		g_loop = nullptr;
		g_loopPos = 0;
		plat_audio_unlock();
		delete old;
		if (cue == nullptr) return;
		plat_background([](void *arg)
		{
			MusicLoad *m = (MusicLoad *) arg;
			Clip *clip = Load(m->path);
			plat_audio_lock();
			if (m->request == g_loopRequest) std::swap(g_loop, clip);
			plat_audio_unlock();
			delete clip;
			delete m;
		}, new MusicLoad{ g_dir + "/sfx/" + cue + ".snd", true, request });
	}

	bool Init(const char *assetsDir)
	{
		g_dir = std::string(assetsDir) + "/audio";
		g_open = plat_audio_open(RATE, Mix) != 0;
		if (!g_open) fprintf(stderr, "audio: no sound device\n");
		return g_open;
	}

	void Quit()
	{
		plat_background_wait();
		if (g_open)
		{
			plat_audio_lock();
			for (Voice &v : g_voices) v.clip = nullptr;
			Stream *music = g_music;
			g_music = nullptr;
			g_loop = nullptr;
			plat_audio_unlock();
			delete music;
		}
		for (auto &it : g_sfx) { delete it.second->clip; delete it.second; }
		g_sfx.clear();
	}

	void PlaySound(const char *cue)
	{
		PlaySound3D(0, cue);
	}

	void PlaySound3D(float distance, const char *cue, const char *cue2, const char *cue3)
	{
		const int count = cue3 != nullptr ? 3 : cue2 != nullptr ? 2 : 1, pick = rand() % count;
		cue = pick == 0 ? cue : pick == 1 ? cue2 : cue3;
		// Full within a quarter of a room, a quarter left a room away
		float fade = 1 - (distance - 330) / 1320;
		const int gain = (int) (256 * (fade > 1 ? 1 : fade < 0.25f ? 0.25f : fade));
		if (!g_open || cue == nullptr) return;
		auto it = g_sfx.find(cue);
		if (it != g_sfx.end())
		{
			Effect *e = it->second;
			e->used = plat_time();
			plat_audio_lock();
			if (e->clip != nullptr) Start(e->clip, gain);   // null: a missing cue is not retried
			plat_audio_unlock();
			return;
		}
		Effect *e = new Effect();
		e->path = g_dir + "/sfx/" + cue + ".snd";
		e->wanted = true;
		e->asked = e->used = plat_time();
		e->gain = gain;
		TrimEffects();
		g_sfx[cue] = e;
		plat_background(LoadEffect, e);
	}

	void PlaySound(std::initializer_list<const char *> cues)
	{
		PlaySound3D(0, cues);
	}

	void PlaySound3D(float distance, std::initializer_list<const char *> cues)
	{
		const char *cue = cues.begin()[rand() % cues.size()];
		if (strcmp(cue, "Blank") != 0) PlaySound3D(distance, cue);
	}

	bool MusicEnded()
	{
		if (!g_open) return false;
		plat_audio_lock();
		const bool ended = g_music != nullptr && g_music->ended && g_music->played == g_music->written;
		plat_audio_unlock();
		return ended;
	}

	void PlaySound(const char *cue1, const char *cue2)
	{
		PlaySound(rand() % 2 == 0 ? cue1 : cue2);
	}

	void PlaySound(const char *cue1, const char *cue2, const char *cue3)
	{
		int r = rand() % 3;
		PlaySound(r == 0 ? cue1 : r == 1 ? cue2 : cue3);
	}

	void PlayMusic(const char *cue, bool loop)
	{
		if (!g_open || cue == nullptr || g_musicName == cue) return;
		plat_audio_lock();
		const int request = ++g_musicRequest;
		plat_audio_unlock();
		g_musicName = cue;
		plat_background(LoadMusic, new MusicLoad{ g_dir + "/music/" + cue + ".snd", loop, request });
	}

	void StopMusic()
	{
		if (!g_open) return;
		plat_audio_lock();
		g_musicRequest++;
		Stream *old = g_music;
		g_music = nullptr;
		plat_audio_unlock();
		if (old != nullptr) plat_background(CloseMusic, old);   // after its last Fill
		g_musicName.clear();
	}

	void Update()
	{
		if (!g_open) return;
		plat_audio_lock();
		Stream *s = g_music;
		const bool fill = s != nullptr && !s->ended && !s->filling && s->written - s->played < Stream::SIZE * 3 / 4;
		if (fill) s->filling = true;
		plat_audio_unlock();
		if (fill) plat_background(FillMusic, nullptr);
	}

	void SetVolumes(float sfx, float music)
	{
		plat_audio_lock();
		g_sfxGain = (int) (sfx * 256);
		g_musicVolume = music;
		g_musicGain = (int) (music * g_musicDuck * 256);
		plat_audio_unlock();
	}

	void DuckMusic(float gain)
	{
		plat_audio_lock();
		g_musicDuck = gain;
		g_musicGain = (int) (g_musicVolume * gain * 256);
		plat_audio_unlock();
	}
}
