#include "perf.h"
#include "platform.h"
#include "gfx.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
	const char *NAMES[PERF_COUNT] = { "logique", "decor", "effets", "interface", "ecran" };

	int s_on = -1;
	double s_last = 0;
	double s_sum[PERF_COUNT] = {}, s_shown[PERF_COUNT] = {};   // seconds
	double s_frameMax = 0, s_frameStart = 0, s_shownMax = 0;
	int s_frames = 0, s_steps = 0, s_shownFps = 0, s_shownSteps = 0;
	double s_secondStart = 0, s_logStart = 0;
	// The log: sums over 5 s
	double s_logSum[PERF_COUNT] = {}, s_logMax = 0;
	int s_logFrames = 0, s_logSteps = 0;
	uint64_t s_logPixels = 0;
	char s_label[32] = "";

	// A 3x5 font: digits, then '.', ' ', 'L','D','E','I','C','F','M','S'
	const char *GLYPHS = "0123456789. LDEICFMS";
	const uint16_t FONT[] = {
		075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717,
		000002, 000000, 044447, 065556, 074647, 072227, 074447, 074644, 057555, 074717,
	};

	void DrawText(uint32_t *frame, int x, int y, const char *text, uint32_t colour)
	{
		for (; *text; text++, x += 4)
		{
			const char *g = strchr(GLYPHS, *text);
			if (g == nullptr) continue;
			uint16_t bits = FONT[g - GLYPHS];
			for (int row = 0; row < 5; row++)
				for (int col = 0; col < 3; col++)
					if (bits >> ((4 - row) * 3 + (2 - col)) & 1)
						for (int dy = 0; dy < 2; dy++)
							for (int dx = 0; dx < 2; dx++)
							{
								int px = x * 2 + col * 2 + dx, py = y + row * 2 + dy;
								if (px >= 0 && px < SCREEN_W && py >= 0 && py < SCREEN_H)
									frame[py * SCREEN_W + px] = colour;
							}
		}
	}
}

namespace
{
	PerfNumbers s_numbers = {}, s_adding = {};
	double s_numbersStart = 0, s_pictureEnd = 0;
	int s_pictures = 0;

	void Count(double now)
	{
		if (now - s_pictureEnd > 1) { s_numbersStart = now; s_adding = {}; s_pictures = 0; }   // the first one, or a loading
		else
		{
			const double ms = (now - s_pictureEnd) * 1000;
			if (ms > s_adding.longest) s_adding.longest = ms;
			s_pictures++;
		}
		s_pictureEnd = now;
		if (now - s_numbersStart < 0.5 || s_pictures == 0) return;
		s_numbers = { s_pictures / (now - s_numbersStart), s_adding.longest, s_adding.cpu / s_pictures, s_adding.gpu / s_pictures };
		s_adding = {};
		s_pictures = 0;
		s_numbersStart = now;
	}
}

PerfNumbers perf_numbers() { return s_numbers; }

bool perf_on()
{
	if (s_on < 0) s_on = getenv("RL_PERF") != nullptr ? 1 : 0;
	return s_on == 1;
}

// Per place: how many frames, how many too long, and the longest ones
namespace
{
	const bool COLLECT = GFX_DUAL_SCREEN;
	struct Place { double gpu, gpuMax, waited; char label[24]; int frames, slow, verySlow; double sum[PERF_COUNT], total; } s_places[24];
	struct Slow { double at, ms, part[PERF_COUNT]; char label[24]; } s_slowest[16];
	int s_placeCount = 0;
	double s_now[PERF_COUNT] = {}, s_lastEnd = 0, s_gpuNow = 0, s_waitedNow = 0;
	bool s_stereo = false;

	void Collect(double now)
	{
		const double ms = s_lastEnd > 0 ? (now - s_lastEnd) * 1000 : 0;   // from one picture to the next
		s_lastEnd = now;
		char label[24];
		snprintf(label, sizeof(label), "%.18s%s", s_label, s_stereo ? " 3D" : "");
		int p = 0;
		while (p < s_placeCount && strcmp(s_places[p].label, label) != 0) p++;
		if (p == s_placeCount && p < 24) strcpy(s_places[s_placeCount++].label, label);
		if (p < 24 && ms > 0)
		{
			Place &a = s_places[p];
			a.frames++;
			a.total += ms;
			a.gpu += s_gpuNow;
			a.waited += s_waitedNow;
			if (s_gpuNow > a.gpuMax) a.gpuMax = s_gpuNow;
			a.slow += ms > 25;
			a.verySlow += ms > 60;
			for (int i = 0; i < PERF_COUNT; i++) a.sum[i] += s_now[i] * 1000;
			int least = 0;
			for (int i = 1; i < 16; i++) if (s_slowest[i].ms < s_slowest[least].ms) least = i;
			if (ms > 25 && ms > s_slowest[least].ms)
			{
				Slow &w = s_slowest[least];
				w.at = now;
				w.ms = ms;
				for (int i = 0; i < PERF_COUNT; i++) w.part[i] = s_now[i] * 1000;
				strcpy(w.label, label);
			}
		}
		for (double &t : s_now) t = 0;
		s_waitedNow = 0;
	}
}

// The wait falls in the middle of a slot, which goes on without it
void perf_waited(double ms)
{
	s_last += ms / 1000;
	s_waitedNow += ms;
}

void perf_gpu(double ms, bool stereo)
{
	s_adding.gpu += ms;
	s_gpuNow = ms;
	s_stereo = stereo;
}

void perf_summary()
{
	if (!COLLECT) return;
	for (int p = 0; p < s_placeCount; p++)
	{
		const Place &a = s_places[p];
		if (a.frames == 0) continue;
		fprintf(stderr, "speed [%s] %d frames, %.1f/s, over 25 ms: %d, over 60 ms: %d |", a.label, a.frames,
			a.frames * 1000 / a.total, a.slow, a.verySlow);
		for (int i = 0; i < PERF_COUNT; i++) fprintf(stderr, " %s %.1f", NAMES[i], a.sum[i] / a.frames);
		fprintf(stderr, " | waiting %.1f | gpu %.1f, at most %.1f\n", a.waited / a.frames, a.gpu / a.frames, a.gpuMax);
	}
	for (const Slow &w : s_slowest)
	{
		if (w.ms <= 0) continue;
		fprintf(stderr, "slow [%s] at %.1f s: %.0f ms |", w.label, w.at, w.ms);
		for (int i = 0; i < PERF_COUNT; i++) fprintf(stderr, " %s %.0f", NAMES[i], w.part[i]);
		fprintf(stderr, "\n");
	}
}

void perf_start()
{
	s_last = s_frameStart = plat_time();
	if (!perf_on() && !COLLECT) return;
	if (s_secondStart == 0) s_secondStart = s_logStart = s_last;
}

void perf_mark(PerfSlot slot)
{
	const double now = plat_time();
	if (slot != PERF_PRESENT) s_adding.cpu += (now - s_last) * 1000;   // the present waits for the screen
	s_now[slot] += now - s_last;
	s_sum[slot] += now - s_last;
	s_logSum[slot] += now - s_last;
	s_last = now;
}

void perf_label(const char *label)
{
	snprintf(s_label, sizeof(s_label), "%s", label);
}

void perf_frame(int steps)
{
	Count(plat_time());
	if (COLLECT) Collect(plat_time());
	if (!perf_on()) return;
	double now = plat_time(), frame = now - s_frameStart;
	if (frame > s_frameMax) s_frameMax = frame;
	if (frame > s_logMax) s_logMax = frame;
	s_frames++;
	s_steps += steps;
	s_logFrames++;
	s_logSteps += steps;
	s_logPixels += gfx_pixels;
	gfx_pixels = 0;
	if (now - s_secondStart >= 1)
	{
		for (int i = 0; i < PERF_COUNT; i++)
		{
			s_shown[i] = s_frames > 0 ? s_sum[i] / s_frames : 0;
			s_sum[i] = 0;
		}
		s_shownFps = s_frames;
		s_shownSteps = s_steps;
		s_shownMax = s_frameMax;
		s_frames = s_steps = 0;
		s_frameMax = 0;
		s_secondStart = now;
	}
	if (now - s_logStart >= 5 && s_logFrames > 0)
	{
		double elapsed = now - s_logStart;
		fprintf(stderr, "perf [%s] %.1f img/s, %.1f pas/img, pire %.1f ms |", s_label,
		        s_logFrames / elapsed, (double) s_logSteps / s_logFrames, s_logMax * 1000);
		for (int i = 0; i < PERF_COUNT; i++)
		{
			fprintf(stderr, " %s %.1f", NAMES[i], s_logSum[i] / s_logFrames * 1000);
			s_logSum[i] = 0;
		}
		fprintf(stderr, " ms | %.0fk px/img\n", s_logPixels / 1000.0 / s_logFrames);
		s_logPixels = 0;
		fflush(stderr);
		s_logFrames = s_logSteps = 0;
		s_logMax = 0;
		s_logStart = now;
	}
}

void perf_draw(uint32_t *frame)
{
	if (!perf_on() || GFX_DUAL_SCREEN) return;   // the 3DS only writes the log
	// "F 45 S 1.3 M 31.0" then "L 4.1 D 12.0 E 0.5 I 3.2 C 6.0" (ms per frame)
	char line1[48], line2[64];
	snprintf(line1, sizeof(line1), "F %d S %.1f M %.1f", s_shownFps,
	         s_shownFps > 0 ? (double) s_shownSteps / s_shownFps : 0.0, s_shownMax * 1000);
	snprintf(line2, sizeof(line2), "L %.1f D %.1f E %.1f I %.1f C %.1f", s_shown[0] * 1000,
	         s_shown[1] * 1000, s_shown[2] * 1000, s_shown[3] * 1000, s_shown[4] * 1000);
	for (int y = 0; y < 24; y++)
		for (int x = 0; x < 260; x++)
			frame[(SCREEN_H - 24 + y) * SCREEN_W + x] = 0xFF000000u;
	DrawText(frame, 1, SCREEN_H - 23, line1, 0xFFFFFF00u);
	DrawText(frame, 1, SCREEN_H - 11, line2, 0xFFFFFFFFu);
}
