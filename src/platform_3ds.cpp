/* New 3DS platform (libctru + citro2d).
 *
 * The GPU draws everything: see gfx_3ds.cpp.
 *
 * Files live in sdmc:/3ds/rogue-legacy/. env.txt there (KEY=value lines) sets
 * the RL_* development switches, log.txt receives stderr.
 */
#include "platform.h"
#include "gfx.h"
#include "gfx_3ds.h"
#include "perf.h"
#include <string>
#include <3ds.h>
#include <malloc.h>
#include <citro3d.h>
#include <exception>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define APP_DIR "sdmc:/3ds/rogue-legacy"

/* The default 32 KB is too small for the level builder */
u32 __stacksize__ = 1024 * 1024;
/* The textures and the sound buffers; the rest is the normal heap */
u32 __ctru_linear_heap_size = 90 * 1024 * 1024;

/* The New 3DS gives 124 MB, the old one's .cia asks for 80 (SystemMode, tools/old_3ds.sed).
 * Decided by the memory: the old one's .cia can then be tried on a New 3DS.
 * A .3dsx may get 64 MB, as the title that the Homebrew Launcher took the place of:
 * too little for the game (about 67), which then says so (plat_init) */
static bool isOld, tooSmall;
static s64 memoryGiven;
bool plat_old_3ds(void) { return isOld; }
extern "C" void __real___system_allocateHeaps(void);
extern "C" void __wrap___system_allocateHeaps(void)
{
	Handle limits;
	s64 most = 0;
	ResourceLimitType name = RESLIMIT_COMMIT;
	if (R_SUCCEEDED(svcGetResourceLimit(&limits, CUR_PROCESS_HANDLE)))
	{
		if (R_SUCCEEDED(svcGetResourceLimitLimitValues(&most, limits, &name, 1)) && most <= 100 * 1024 * 1024) isOld = true;
		svcCloseHandle(limits);
	}
	memoryGiven = most;
	tooSmall = isOld && most < 78 * 1024 * 1024;
	if (isOld) __ctru_linear_heap_size = (tooSmall ? 16 : 52) * 1024 * 1024;
	__real___system_allocateHeaps();
}

static u64 startTick;

/* Development switches, as in platform_sdl.cpp */
static uint32_t pulseButtons;
static double pulseAt, pulseEvery = 0.6, pulseNext, pulseUntil;

static void LoadEnv(void)
{
	char line[256];
	FILE *f = fopen("env.txt", "r");
	if (f == NULL) return;
	while (fgets(line, sizeof(line), f) != NULL)
	{
		line[strcspn(line, "\r\n")] = '\0';
		char *eq = strchr(line, '=');
		if (eq == NULL || line[0] == '#') continue;
		*eq = '\0';
		setenv(line, eq + 1, 1);
	}
	fclose(f);
}

/* abort() says nothing, and Luma then only shows the GPU thread losing its
 * stack: write why, and the code addresses on the stack (for addr2line) */
static void OnAbort(void)
{
	extern char __end__;
	const struct mallinfo heap = mallinfo();
	fprintf(stderr, "ABORT at %.1f s: %d KB used of the %lu KB heap, %d KB free in it, %lu KB linear free\n", plat_time(), (int) (heap.uordblks / 1024),
		(unsigned long) (envGetHeapSize() / 1024), (int) (heap.fordblks / 1024), (unsigned long) (linearSpaceFree() / 1024));
	uintptr_t here;
	const uintptr_t *sp = &here;
	int found = 0;
	for (int i = 0; i < 1000 && found < 80; i++)
	{
		if (sp[i] >= 0x100000 && sp[i] < (uintptr_t) &__end__) { fprintf(stderr, " %08lx", (unsigned long) sp[i]); found++; }
	}
	fprintf(stderr, "\n");
	fflush(stderr);
	fsync(fileno(stderr));
	abort();
}

/* The game files: on the SD card, or inside a .cia made for oneself
 * (tools/build_full_cia.sh) */
static const char *assetsDir = "assets";
const char *plat_assets(void) { return assetsDir; }

/* A text in place of the game, until START */
static void Explain(const char *text)
{
	consoleInit(GFX_TOP, NULL);
	fputs(text, stdout);
	while (aptMainLoop())
	{
		hidScanInput();
		if (hidKeysDown() & KEY_START) break;
		gfxFlushBuffers();
		gfxSwapBuffers();
		gspWaitForVBlank();
	}
	gfxExit();
}

int plat_init(void)
{
	std::set_terminate(OnAbort);
	const char *s;
	if (!isOld) osSetSpeedupEnable(true);   /* 804 MHz and the L2 cache */
	startTick = svcGetSystemTick();
	mkdir("sdmc:/3ds", 0777);
	mkdir(APP_DIR, 0777);
	if (chdir(APP_DIR) != 0) return 0;
	/* The log of the run before stays too: it is the one that tells about a crash */
	const std::string log = isOld ? "log-old3ds" : "log";
	remove((log + "-before.txt").c_str());
	rename((log + ".txt").c_str(), (log + "-before.txt").c_str());
	freopen((log + ".txt").c_str(), "w", stderr);
	setvbuf(stderr, NULL, _IOLBF, 512);
	LoadEnv();
	atexit([] { fprintf(stderr, "closed\n"); });   /* the last line of a run that ended well */

	bool isNew = false;
	APT_CheckNew3DS(&isNew);
	if (isOld) APT_SetAppCpuTimeLimit(70);   /* a share of the system's core, for JobMain */
	fprintf(stderr, "version " RL_VERSION ", new3ds %d, old mode %d, memory given %lu KB of %lu KB, heap %lu KB, linear free %lu KB\n", isNew, isOld,
		(unsigned long) (memoryGiven / 1024), (unsigned long) (osGetMemRegionSize(MEMREGION_APPLICATION) / 1024),
		(unsigned long) (envGetHeapSize() / 1024), (unsigned long) (linearSpaceFree() / 1024));

	if (R_SUCCEEDED(romfsInit()) && access("romfs:/assets/rooms.txt", R_OK) == 0) assetsDir = "romfs:/assets";
	fprintf(stderr, "game files: %s\n", assetsDir);

	gfxInitDefault();
	if (tooSmall)
	{
		fprintf(stderr, "not enough memory\n");
		Explain("\n Not enough memory.\n\n The Homebrew Launcher gives the game too\n little of it here. Install the .cia with\n FBI instead, from " APP_DIR ":\n\n"
			" New 3DS / New 2DS:\n   rogue-legacy.cia\n\n Old 3DS / 2DS:\n   rogue-legacy-old3ds.cia\n\n Then start it from the HOME menu.\n\n Press START to quit.\n");
		return 0;
	}
	/* Without the game files the game would crash later on: say so instead */
	if (access((std::string(assetsDir) + "/rooms.txt").c_str(), R_OK) != 0 || access((std::string(assetsDir) + "/playerSpritesheetBig.tex").c_str(), R_OK) != 0)
	{
		fprintf(stderr, "no game files in " APP_DIR "/assets\n");
		Explain("\n Game files not found.\n\n Make them from your copy of the game, on\n a computer:\n\n"
			" dentacool.github.io/rogue-legacy-3ds\n\n and unpack the zip onto the SD card, to get\n " APP_DIR "/assets\n\n Press START to quit.\n");
		return 0;
	}
	/* Shown while the game loads; the first frame replaces it */
	consoleInit(GFX_BOTTOM, NULL);
	printf("\x1b[14;15HLoading...");
	gfxFlushBuffers();
	gspWaitForVBlank();
	if (!gfx_gpu_init())
	{
		fprintf(stderr, "no GPU\n");
		return 0;
	}

	s = getenv("RL_BTN_PULSE");
	if (s != NULL) pulseButtons = (uint32_t) strtoul(s, NULL, 0);
	s = getenv("RL_BTN_PULSE_MS");
	if (s != NULL) pulseAt = atof(s) / 1000.0;
	s = getenv("RL_BTN_PULSE_EVERY");
	if (s != NULL) pulseEvery = atof(s) / 1000.0;
	return 1;
}

static void AudioClose(void);
static void JobsClose(void);
static double gpuTotal, gpuMax, cpuTotal;   /* for the summary in log.txt */
static int gpuFrames;
static u32 linearLeast = 0xFFFFFFFF;   /* the tightest moment */

void plat_quit(void)
{
	JobsClose();   /* the last save */
	AudioClose();
	const struct mallinfo heap = mallinfo();
	fprintf(stderr, "memory: at most %d KB used of the %lu KB heap, %lu KB linear free, %lu KB at least\n", (int) (heap.arena / 1024),
		(unsigned long) (envGetHeapSize() / 1024), (unsigned long) (linearSpaceFree() / 1024), (unsigned long) (linearLeast / 1024));
	if (gpuFrames > 0)
		fprintf(stderr, "gpu: drawing %.1f ms on average, %.1f ms at most, cpu side %.1f ms\n", gpuTotal / gpuFrames, gpuMax, cpuTotal / gpuFrames);
	/* Which step the closing reached, should it hang */
	fprintf(stderr, "closing: gpu\n");
	gfx_gpu_exit();
	fprintf(stderr, "closing: screens\n");
	gfxExit();
	/* No romfsExit: the song is still open, and exit() would crash closing it */
	fprintf(stderr, "closing: the game\n");
}

uint32_t *plat_frame(void)
{
	return gfx_frame();
}

void plat_present(void)
{
	static double cpu, gpu;
	static int frames;
	gfx_gpu_present();
	const double drawing = C3D_GetDrawingTime();
	gpuTotal += drawing;
	perf_gpu(drawing, osGet3DSliderState() > 0);
	cpuTotal += C3D_GetProcessingTime();
	gpuFrames++;
	if (linearSpaceFree() < linearLeast) linearLeast = linearSpaceFree();
	if (drawing > gpuMax) gpuMax = drawing;
	if (!perf_on()) return;
	cpu += C3D_GetProcessingTime();
	gpu += C3D_GetDrawingTime();
	if (++frames < 300) return;
	fprintf(stderr, "gpu: cpu side %.1f ms, drawing %.1f ms, %d vertices, linear free %lu KB\n", cpu / frames, gpu / frames,
		gfx_gpu_vertices(), (unsigned long) (linearSpaceFree() / 1024));
	cpu = gpu = frames = 0;
}

static bool tapped;
static touchPosition touch;
int plat_tapped(void) { return tapped; }
int plat_touch(int *x, int *y)
{
	*x = touch.px;
	*y = touch.py;
	return tapped;
}

/* The SD card is slow: a new sound, a song or the save would freeze the
 * picture. They go through this thread, on the New 3DS's third core. */
struct Job { void (*fn)(void *); void *arg; };
static const int JOBS = 64;
static Job jobs[JOBS];
static int jobFirst, jobCount;   /* under jobLock; a running job still counts */
static LightLock jobLock;
static LightSemaphore jobReady;
static Thread jobThread;
static bool jobStarted;

static void JobMain(void *)
{
	for (;;)
	{
		LightSemaphore_Acquire(&jobReady, 1);
		LightLock_Lock(&jobLock);
		const Job j = jobs[jobFirst];
		LightLock_Unlock(&jobLock);
		if (j.fn == NULL) return;
		j.fn(j.arg);
		LightLock_Lock(&jobLock);
		jobFirst = (jobFirst + 1) % JOBS;
		jobCount--;
		LightLock_Unlock(&jobLock);
	}
}

static bool PushJob(void (*fn)(void *), void *arg)
{
	LightLock_Lock(&jobLock);
	const bool room = jobCount < JOBS;
	if (room) jobs[(jobFirst + jobCount++) % JOBS] = { fn, arg };
	LightLock_Unlock(&jobLock);
	if (room) LightSemaphore_Release(&jobReady, 1);
	return room;
}

void plat_background(void (*fn)(void *), void *arg)
{
	if (!jobStarted)
	{
		jobStarted = true;
		LightLock_Init(&jobLock);
		LightSemaphore_Init(&jobReady, 0, JOBS);
		s32 priority = 0x30;
		svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
		jobThread = threadCreate(JobMain, NULL, 32 * 1024, priority + 1, isOld ? 1 : 2, false);
		if (jobThread == NULL) jobThread = threadCreate(JobMain, NULL, 32 * 1024, priority + 1, -2, false);
	}
	if (jobThread == NULL) { fn(arg); return; }
	while (!PushJob(fn, arg)) svcSleepThread(1000000);
}

void plat_background_wait(void)
{
	while (jobThread != NULL)
	{
		LightLock_Lock(&jobLock);
		const int left = jobCount;
		LightLock_Unlock(&jobLock);
		if (left == 0) return;
		svcSleepThread(1000000);
	}
}

static void JobsClose(void)
{
	if (jobThread == NULL) return;
	plat_background_wait();
	PushJob(NULL, NULL);
	threadJoin(jobThread, U64_MAX);
	threadFree(jobThread);
	jobThread = NULL;
}

int plat_poll(uint32_t *buttons)
{
	static const struct { u32 key; uint32_t button; } MAP[] = {
		{ KEY_UP, BTN_UP }, { KEY_DOWN, BTN_DOWN }, { KEY_LEFT, BTN_LEFT }, { KEY_RIGHT, BTN_RIGHT },
		{ KEY_A, BTN_A }, { KEY_B, BTN_B }, { KEY_X, BTN_X }, { KEY_Y, BTN_Y },
		{ KEY_L, BTN_L1 }, { KEY_R, BTN_R1 }, { KEY_ZL, BTN_L2 }, { KEY_ZR, BTN_R2 },
		{ KEY_START, BTN_START }, { KEY_SELECT, BTN_SELECT }
	};
	if (!aptMainLoop()) return 0;
	static const char *quitAfter = getenv("RL_QUIT_AFTER");   /* dev/test: seconds */
	if (quitAfter != NULL && plat_time() > atof(quitAfter)) return 0;
	hidScanInput();
	u32 held = hidKeysHeld();
	tapped = (hidKeysDown() & KEY_TOUCH) != 0;
	if (tapped) hidTouchRead(&touch);
	uint32_t b = 0;
	for (const auto &m : MAP)
		if (held & m.key) b |= m.button;

	double t = plat_time();
	if (pulseButtons != 0 && t >= pulseAt)
	{
		if (t >= pulseNext)
		{
			pulseNext = t + pulseEvery;
			pulseUntil = t + 0.1;
		}
		static const char *second = getenv("RL_BTN_PULSE2");   /* 2 s after the first */
		if (t < pulseUntil) b |= pulseButtons;
		if (second != NULL && t > pulseAt + 2 && t < pulseAt + 2.1) b |= (uint32_t) strtoul(second, NULL, 0);
	}
	*buttons = b;
	return 1;
}

double plat_time(void)
{
	return (double) (svcGetSystemTick() - startTick) / SYSCLOCK_ARM11;
}

void plat_sleep(double seconds)
{
	if (seconds > 0) svcSleepThread((s64) (seconds * 1e9));
}

/* Sound: two buffers on one NDSP channel, refilled by a thread */
#define AUDIO_FRAMES 1024
static plat_audio_fn audioFn;
static LightLock audioLock;
static LightEvent audioEvent;
static Thread audioThread;
static volatile bool audioRun;
static int16_t *audioMem;
static ndspWaveBuf waves[2];

static void AudioWake(void *)
{
	LightEvent_Signal(&audioEvent);
}

static void AudioMain(void *)
{
	while (audioRun)
	{
		for (ndspWaveBuf &w : waves)
		{
			if (w.status != NDSP_WBUF_DONE && w.status != NDSP_WBUF_FREE) continue;
			LightLock_Lock(&audioLock);
			audioFn(w.data_pcm16, AUDIO_FRAMES);
			LightLock_Unlock(&audioLock);
			DSP_FlushDataCache(w.data_pcm16, AUDIO_FRAMES * 2);
			ndspChnWaveBufAdd(0, &w);
		}
		LightEvent_Wait(&audioEvent);
	}
}

int plat_audio_open(int rate, plat_audio_fn fn)
{
	LightLock_Init(&audioLock);
	LightEvent_Init(&audioEvent, RESET_ONESHOT);
	if (getenv("RL_NO_AUDIO") != NULL) return 0;
	/* Dev/test: the mixer runs but nothing is heard (the emulator has no
	 * sound without the console's own DSP firmware) */
	if (getenv("RL_FAKE_AUDIO") != NULL)
	{
		audioFn = fn;
		threadCreate([](void *)
		{
			static int16_t out[AUDIO_FRAMES];
			long heard = 0;
			for (int n = 1;; n++)
			{
				LightLock_Lock(&audioLock);
				audioFn(out, AUDIO_FRAMES);
				LightLock_Unlock(&audioLock);
				for (int16_t v : out) heard += v != 0;
				if (n % 100 == 0) fprintf(stderr, "fake audio: %ld samples heard\n", heard);
				svcSleepThread((s64) AUDIO_FRAMES * 1000000000 / 22050);
			}
		}, NULL, 16 * 1024, 0x2F, -2, true);
		return 1;
	}
	Result r = ndspInit();
	if (R_FAILED(r))
	{
		fprintf(stderr, "audio: ndspInit %08lx (is sdmc:/3ds/dspfirm.cdc there?)\n", (unsigned long) r);
		return 0;
	}
	audioMem = (int16_t *) linearAlloc(AUDIO_FRAMES * 2 * 2);
	if (audioMem == NULL)
	{
		ndspExit();
		return 0;
	}
	float mix[12] = { 1.0f, 1.0f };
	ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
	ndspChnSetRate(0, (float) rate);
	ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
	ndspChnSetMix(0, mix);
	memset(waves, 0, sizeof(waves));
	for (int i = 0; i < 2; i++)
	{
		waves[i].data_pcm16 = audioMem + i * AUDIO_FRAMES;
		waves[i].nsamples = AUDIO_FRAMES;
	}
	audioFn = fn;
	audioRun = true;
	ndspSetCallback(AudioWake, NULL);
	s32 priority = 0x30;
	svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
	audioThread = threadCreate(AudioMain, NULL, 32 * 1024, priority - 1, -2, false);
	if (audioThread == NULL)
	{
		audioRun = false;
		ndspExit();
		linearFree(audioMem);
		return 0;
	}
	return 1;
}

static void AudioClose(void)
{
	if (audioThread == NULL) return;
	audioRun = false;
	LightEvent_Signal(&audioEvent);
	threadJoin(audioThread, U64_MAX);
	threadFree(audioThread);
	audioThread = NULL;
	ndspExit();
	linearFree(audioMem);
}

void plat_audio_lock(void)
{
	LightLock_Lock(&audioLock);
}

void plat_audio_unlock(void)
{
	LightLock_Unlock(&audioLock);
}
