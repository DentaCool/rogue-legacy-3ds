/* Rogue Legacy C++ port - milestone 1: a generated castle, the starting
 * room with its walls, the player walking, jumping, colliding, and room
 * transitions through the door openings (see AGENTS.md).
 */
#include <cstdlib>
#include <ctime>
#include "RogueCastle/Game.h"
#include "RogueCastle/GameFlow.h"
#include "gfx.h"
#include "perf.h"
#include "Audio/Audio.h"
#include "platform.h"

#define TICK (1.0 / 60.0)   /* fixed game step */

/* Dev/test: F12 (platform_sdl) dumps the game state through this hook */
static RogueCastle::GameFlow *s_flow = nullptr;
void rlc_debug_dump(const char *path)
{
	if (s_flow != nullptr)
		s_flow->DebugDump(path);
}

int main(int argc, char **argv)
{
	const char *assets = argc > 1 ? argv[1] : "assets";
	uint32_t buttons = 0;
	double last, acc = 0.0, lastDraw;

	if (!plat_init())
	{
		fprintf(stderr, "platform init failed\n");
		return 1;
	}
#ifdef __3DS__
	assets = plat_assets();
#endif

	/* C#'s Random starts from the clock; the scripted tests stay repeatable */
	if (getenv("RL_SCRIPT") == nullptr) srand((unsigned) time(nullptr));

	/* Heir choice -> castle -> death -> manor -> heir choice (GameFlow) */
	RogueCastle::GameFlow flow;
	s_flow = &flow;
	/* Dev/test: RL_SAVE=<file> plays on another save (tests leave the real one alone) */
	const char *savePath = getenv("RL_SAVE") != nullptr ? getenv("RL_SAVE") : "save.txt";
	if (!flow.Init(assets, savePath))
		fprintf(stderr, "some content is missing (see assets/)\n");

	fprintf(stderr, "loaded in %.1f s\n", plat_time());
	last = plat_time();
	lastDraw = last;
	while (plat_poll(&buttons) && !flow.WantsQuit())
	{
		perf_start();
		double now = plat_time();
		const double elapsed = now - last;
		acc += elapsed;
		last = now;
		/* At most 4 logic steps per drawn frame: when drawing is slow the
		 * game slows down a little instead of spiralling into catch-up */
		if (acc > 4 * TICK)
			acc = 4 * TICK;

		/* Fixed 60 Hz logic, any number of steps per drawn frame. */
		int steps = 0;
#ifdef __3DS__
		/* The picture changes 59.83 times a second, not 60: counting real
		 * time gives a frame without a step, or with two, now and then,
		 * and the scrolling jerks. One step per refresh instead. */
		int refreshes = (int) (elapsed * 59.83 + 0.5);
		if (refreshes < 1) refreshes = 1;
		if (refreshes > 4) refreshes = 4;
		acc = (refreshes + 0.5) * TICK;
#endif
		while (acc >= TICK)
		{
			flow.Update(buttons, TICK);
			acc -= TICK;
			steps++;
		}
		Audio::Update();
		perf_mark(PERF_UPDATE);

		double drawElapsed = now - lastDraw;
		lastDraw = now;
		flow.Draw(plat_frame(), drawElapsed);
		/* The Vertigo trait: the whole world plays upside down. */
		if (flow.VertigoActive())
			gfx_flip_vertical(plat_frame());
		flow.DrawFps(plat_frame());
		perf_draw(plat_frame());
		perf_mark(PERF_HUD);
		plat_present();
		perf_mark(PERF_PRESENT);
		perf_frame(steps);
	}
	perf_summary();
	plat_quit();
	return 0;
}
