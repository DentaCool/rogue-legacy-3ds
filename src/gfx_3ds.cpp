/* gfx.h on the New 3DS's GPU (citro3d). Same coordinates as the software
 * version (a 640x480 frame): gfx_view() says which part of that frame shows
 * on which screen. The top screen is drawn into a texture first, so the full
 * screen effects (blur, grey, sepia, upside down) are GPU passes too.
 *
 * Nothing is sent to the GPU before the end of the frame: the draws are
 * recorded, then played once, or twice when the 3D slider is up (once per
 * eye, the layers behind the screen moved sideways: see gfx_depth).
 *
 * Colours are premultiplied by their alpha everywhere, like XNA's textures.
 */
#include "gfx_3ds.h"
#include "gfx.h"
#include "platform.h"
#include "perf.h"
#include "sprite_shbin.h"
#include <3ds.h>
#include <citro3d.h>
#include <initializer_list>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gfx_packed.h"
#include <unordered_map>
#include <vector>

uint64_t gfx_pixels = 0;

/* The library's are calls, and slow ones */
static inline float Min(float a, float b) { return a < b ? a : b; }
static inline float Max(float a, float b) { return a > b ? a : b; }
static inline float Floor(float x)
{
	const float whole = (float) (int) x;
	return whole > x ? whole - 1 : whole;
}

struct Vertex { float x, y, u, v; uint8_t r, g, b, a; };

static const int MAX_VERTICES = 60000, SCENE_W = 512, SCENE_H = 256, TOP_W = 400, BOTTOM_W = 320, HEIGHT = 240;
enum Mode { SOLID, TEXTURED, GREY, SEPIA };

static uint32_t dummy[SCREEN_W];   /* what gfx_frame() returns: nobody may draw into it */

static DVLB_s *shaderBinary;
static shaderProgram_s shader;
static int projectionUniform;
static C3D_AttrInfo attributes;
static C3D_BufInfo buffers;
static Vertex *vertices;
static int count, batchStart;
static C3D_RenderTarget *topTarget, *rightTarget, *bottomTarget;

/* The top screen's picture: scenes[current]; the other one receives the next
 * full screen pass. BLUR and SNAPSHOT are extra pictures of the same size. */
enum { BLUR = 2, SNAPSHOT = 3, SKY = 4, PICTURES = 5 };
static C3D_Tex pictures[PICTURES];
static C3D_RenderTarget *pictureTargets[PICTURES];
static int current;
static bool snapshotting, inSky;
static size_t skyCommand;      /* where the sky starts in the commands and in the vertices */
static int skyVertex;
static std::vector<Vertex> skyDrawn;               /* what the kept sky picture was drawn from */
static std::vector<const C3D_Tex *> skyTextures;

static bool inFrame;
static const C3D_Tex *batchTexture;
static Mode batchMode;
static bool batchSharp, sharp;   /* nearest texel: for art drawn at whole pixels per texel */
static int screen = GFX_TOP_SCREEN;
static float viewScale = 1, viewX = 0, viewY = 0;

static void Flush(void);
static int ClipPolygon(float (*p)[2], int n, int axis, float limit, float sign);
static void ResetGlyphs(void);
static void FlushGlyphs(void);
static bool glyphsFull;
static const int GLYPHS_SIZE = 512;
static C3D_Tex glyphs;

/* A recorded step: what the following draws go to, or a run of vertices */
enum { TO_BOTTOM = -1, CLEAR_SNAPSHOT = -2, CLEAR_SKY = -3 };
struct Command
{
	int count;                /* 0: "target" is the new target */
	int start, target;
	const C3D_Tex *texture;
	Mode mode;
	bool sharp, blend;
	float depth;
};
static std::vector<Command> commands;
static bool blending;
static float depth, batchDepth;
/* How far the farthest and the closest layers move for each eye, in pixels */
static const struct { float back, front; } MODES_3D[GFX_3D_MODES] = { { 0, 0 }, { 5, 0 }, { 9, 0 }, { 2, 5 }, { 8, 5 } };
static const float MAX_SHIFT = 9;
static int mode3D = GFX_3D_BACKGROUND;
static float front3D = 1;

static void SetTarget(int target) { commands.push_back({ 0, 0, target, NULL, SOLID, false, false, 0 }); }

static void SetProjection(bool picture, int width, float shift)
{
	C3D_Mtx m;
	if (picture) Mtx_Ortho(&m, -shift, SCENE_W - shift, SCENE_H, 0, 1, -1, true);
	else Mtx_OrthoTilt(&m, 0, width, HEIGHT, 0, 1, -1, true);
	C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, projectionUniform, &m);
}

static void DrawOnScreen(void)
{
	SetTarget(screen == GFX_BOTTOM_SCREEN ? (int) TO_BOTTOM : snapshotting ? (int) SNAPSHOT : inSky ? (int) SKY : current);
}

static void Blending(bool on) { blending = on; }

static void SetBlending(bool on)
{
	if (on) C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA);
	else C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
}

/* "depth" is kept in pixels */
void gfx_depth(float d) { depth = d > 0 ? d * MODES_3D[mode3D].back : d * MODES_3D[mode3D].front * front3D; }
void gfx_3d_front(float amount) { front3D = amount; }
void gfx_3d_mode(int mode)
{
	static const char *test = getenv("RL_3D_MODE");   /* dev/test */
	if (test != NULL) mode = atoi(test);
	if (mode >= 0 && mode < GFX_3D_MODES) mode3D = mode;
}

bool gfx_gpu_init(void)
{
	if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 4)) return false;
	shaderBinary = DVLB_ParseFile((u32 *) sprite_shbin, sprite_shbin_size);
	shaderProgramInit(&shader);
	shaderProgramSetVsh(&shader, &shaderBinary->DVLE[0]);
	C3D_BindProgram(&shader);
	projectionUniform = shaderInstanceGetUniformLocation(shader.vertexShader, "projection");

	AttrInfo_Init(&attributes);
	AttrInfo_AddLoader(&attributes, 0, GPU_FLOAT, 2);
	AttrInfo_AddLoader(&attributes, 1, GPU_FLOAT, 2);
	AttrInfo_AddLoader(&attributes, 2, GPU_UNSIGNED_BYTE, 4);
	C3D_SetAttrInfo(&attributes);
	vertices = (Vertex *) linearAlloc(MAX_VERTICES * sizeof(Vertex));
	if (vertices == NULL) return false;
	BufInfo_Init(&buffers);
	BufInfo_Add(&buffers, vertices, sizeof(Vertex), 3, 0x210);
	C3D_SetBufInfo(&buffers);

	C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
	C3D_CullFace(GPU_CULL_NONE);
	/* The clear texels around the art are dropped before the blending */
	C3D_AlphaTest(true, GPU_GREATER, 0);

	const u32 transfer = GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) |
		GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |
		GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);
	topTarget = C3D_RenderTargetCreate(HEIGHT, TOP_W, GPU_RB_RGBA8, C3D_DEPTHTYPE(-1));
	bottomTarget = C3D_RenderTargetCreate(HEIGHT, BOTTOM_W, GPU_RB_RGBA8, C3D_DEPTHTYPE(-1));
	rightTarget = C3D_RenderTargetCreate(HEIGHT, TOP_W, GPU_RB_RGBA8, C3D_DEPTHTYPE(-1));
	if (topTarget == NULL || rightTarget == NULL || bottomTarget == NULL) return false;
	gfxSet3D(true);
	C3D_RenderTargetSetOutput(rightTarget, GFX_TOP, GFX_RIGHT, transfer);
	C3D_RenderTargetSetOutput(topTarget, GFX_TOP, GFX_LEFT, transfer);
	C3D_RenderTargetSetOutput(bottomTarget, GFX_BOTTOM, GFX_LEFT, transfer);
	for (int i = 0; i < PICTURES; i++)
	{
		if (!C3D_TexInitVRAM(&pictures[i], SCENE_W, SCENE_H, GPU_RGBA8)) return false;
		C3D_TexSetFilter(&pictures[i], GPU_LINEAR, GPU_LINEAR);
		C3D_TexSetWrap(&pictures[i], GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
		pictureTargets[i] = C3D_RenderTargetCreateFromTex(&pictures[i], GPU_TEXFACE_2D, 0, C3D_DEPTHTYPE(-1));
		if (pictureTargets[i] == NULL) return false;
	}
	return true;
}

static bool started;

void gfx_gpu_exit(void)
{
	if (inFrame) C3D_FrameEnd(0);
	C3D_Fini();
	/* The game's textures are freed after this (GameFlow's destructor): they
	 * must not wait for a GPU that will not answer any more */
	inFrame = started = false;
}

void gfx_gpu_begin(void)
{
	if (inFrame) return;
	if (!started)
	{
		/* The loading text used the bottom screen as a console */
		started = true;
		gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES);
		gfxSetDoubleBuffering(GFX_BOTTOM, true);
	}
	const double before = plat_time();
	C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
	perf_waited((plat_time() - before) * 1000);
	inFrame = true;
	if (glyphsFull) ResetGlyphs();
	count = batchStart = 0;
	batchTexture = NULL;
	current = 0;
	commands.clear();
	depth = batchDepth = 0;
	C3D_RenderTargetClear(bottomTarget, C3D_CLEAR_COLOR, 0x000000FF, 0);
	Blending(true);
	gfx_view(GFX_WORLD_VIEW);
	DrawOnScreen();
}

static void SetCombiners(Mode batchMode)
{
	for (int i = 0; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
	C3D_TexEnv *e = C3D_GetTexEnv(0);
	switch (batchMode)
	{
	case SOLID:
		C3D_TexEnvSrc(e, C3D_Both, GPU_PRIMARY_COLOR);
		C3D_TexEnvFunc(e, C3D_Both, GPU_REPLACE);
		return;
	case TEXTURED:
		C3D_TexEnvSrc(e, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
		C3D_TexEnvFunc(e, C3D_Both, GPU_MODULATE);
		return;
	default:
		break;
	}
	/* The luminance: DOT3 works on 2x - 1, so both sides are halved and
	 * moved up first: 4 * (texel / 2) . (weights / 2) */
	C3D_TexEnvSrc(e, C3D_RGB, GPU_TEXTURE0, GPU_CONSTANT, GPU_CONSTANT);
	C3D_TexEnvFunc(e, C3D_RGB, GPU_MULTIPLY_ADD);
	C3D_TexEnvColor(e, 0xFF808080);
	C3D_TexEnvSrc(e, C3D_Alpha, GPU_PRIMARY_COLOR);
	e = C3D_GetTexEnv(1);
	C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT);
	C3D_TexEnvFunc(e, C3D_RGB, GPU_DOT3_RGB);
	C3D_TexEnvColor(e, 0xFF8ECBA6);   /* 0.5 + (0.30, 0.59, 0.11) / 2 */
	if (batchMode == GREY) return;
	/* HSVEffect: saturation 0.2, brightness 0.1, then the sepia tint */
	e = C3D_GetTexEnv(2);
	C3D_TexEnvSrc(e, C3D_RGB, GPU_TEXTURE0, GPU_PREVIOUS, GPU_CONSTANT);
	C3D_TexEnvFunc(e, C3D_RGB, GPU_INTERPOLATE);
	C3D_TexEnvColor(e, 0xFF333333);
	e = C3D_GetTexEnv(3);
	C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT);
	C3D_TexEnvFunc(e, C3D_RGB, GPU_ADD);
	C3D_TexEnvColor(e, 0xFF191919);
	e = C3D_GetTexEnv(4);
	C3D_TexEnvSrc(e, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT);
	C3D_TexEnvFunc(e, C3D_RGB, GPU_MODULATE);
	C3D_TexEnvColor(e, 0xFF5096B4);
}

static void Flush(void)
{
	if (count > batchStart)
		commands.push_back({ count - batchStart, batchStart, 0, batchTexture, batchMode, batchSharp, blending, batchDepth });
	batchStart = count;
}

/* RL_GPU_LIST=<frame>: what that frame draws, and how many pixels of it are in and out of the screen (dev) */
static void List(void)
{
	static const char *at = getenv("RL_GPU_LIST");
	static int frame;
	if (at == NULL || ++frame != atoi(at)) return;
	int target = 0;
	double allIn = 0, allOut = 0;
	for (const Command &c : commands)
	{
		if (c.count == 0) { target = c.target; continue; }
		if (c.count < 0) continue;
		const float w = target == TO_BOTTOM ? BOTTOM_W : TOP_W;
		double in = 0, all = 0;
		for (int i = c.start; i + 2 < c.start + c.count; i += 3)
		{
			const Vertex *v = vertices + i;
			all += fabs((double) (v[1].x - v[0].x) * (v[2].y - v[0].y) - (double) (v[2].x - v[0].x) * (v[1].y - v[0].y)) / 2;
			float p[12][2];
			for (int k = 0; k < 3; k++) { p[k][0] = v[k].x; p[k][1] = v[k].y; }
			int n = ClipPolygon(p, 3, 0, 0, 1);
			if (n > 2) n = ClipPolygon(p, n, 0, w, -1);
			if (n > 2) n = ClipPolygon(p, n, 1, 0, 1);
			if (n > 2) n = ClipPolygon(p, n, 1, HEIGHT, -1);
			for (int k = 1; k + 1 < n; k++)
				in += fabs((double) (p[k][0] - p[0][0]) * (p[k + 1][1] - p[0][1]) - (double) (p[k + 1][0] - p[0][0]) * (p[k][1] - p[0][1])) / 2;
		}
		allIn += in;
		allOut += all - in;
		const Vertex &v = vertices[c.start];
		fprintf(stderr, "list to %d depth %.1f %s %dx%d vertices %d in %.2f out %.2f screens, first %.0f,%.0f uv %.3f,%.3f colour %d %d %d %d\n", target, c.depth,
			c.texture == &glyphs ? "text" : c.texture == NULL ? "plain" : c.sharp ? "sharp" : "smooth", c.texture ? c.texture->width : 0, c.texture ? c.texture->height : 0,
			c.count, in / (TOP_W * HEIGHT), (all - in) / (TOP_W * HEIGHT), v.x, v.y, v.u, v.v, v.r, v.g, v.b, v.a);
	}
	fprintf(stderr, "list total: in %.1f, out %.1f screens, %d runs, %d vertices\n", allIn / (TOP_W * HEIGHT), allOut / (TOP_W * HEIGHT), (int) commands.size(), count);
}

/* Plays the recorded frame. eye: -1 left, 1 right (times the slider), 0 flat.
 * The bottom screen and the snapshot are only drawn the first time. */
static void Play(float eye, bool firstTime)
{
	int target = 0;
	float shift = 0;
	if (firstTime) C3D_FrameDrawOn(bottomTarget);   /* shown (black) even when nothing is drawn there */
	const Command *last = NULL;
	C3D_RenderTargetClear(pictureTargets[0], C3D_CLEAR_COLOR, 0x000000FF, 0);
	for (const Command &c : commands)
	{
		if (c.count == 0)
		{
			if (c.target == CLEAR_SNAPSHOT || c.target == CLEAR_SKY)
			{
				if (firstTime) C3D_RenderTargetClear(pictureTargets[c.target == CLEAR_SKY ? SKY : SNAPSHOT], C3D_CLEAR_COLOR, 0x000000FF, 0);
				continue;
			}
			target = c.target;
			if (target == TO_BOTTOM && !firstTime) continue;
			C3D_FrameDrawOn(target == TO_BOTTOM ? bottomTarget : pictureTargets[target]);
			shift = 0;
			SetProjection(target != TO_BOTTOM, BOTTOM_W, 0);
			continue;
		}
		if (c.count < 0 || (!firstTime && (target == TO_BOTTOM || target == SNAPSHOT || target == SKY))) continue;
		/* Whole pixels: the sharp art stays sharp. The snapshot and
		 * the sky are shared by both eyes, so they are flat. */
		const float wanted = target < 0 || target == SNAPSHOT || target == SKY ? 0 : roundf(c.depth * eye);
		if (wanted != shift) SetProjection(target != TO_BOTTOM, BOTTOM_W, shift = wanted);
		if (c.texture != NULL)
		{
			C3D_Tex *tex = const_cast<C3D_Tex *>(c.texture);
			const GPU_TEXTURE_FILTER_PARAM filter = c.sharp ? GPU_NEAREST : GPU_LINEAR;
			C3D_TexSetFilter(tex, filter, filter);
			C3D_TexBind(0, tex);
		}
		if (last == NULL || last->mode != c.mode) SetCombiners(c.mode);
		if (last == NULL || last->blend != c.blend) SetBlending(c.blend);
		C3D_DrawArrays(GPU_TRIANGLES, c.start, c.count);
		last = &c;
	}
}

/* Room for n vertices drawn with this texture (NULL: plain colour) */
static Vertex *Reserve(int n, const C3D_Tex *tex, Mode mode)
{
	gfx_gpu_begin();
	if (count + n > MAX_VERTICES)
	{
		static bool told = false;
		if (!told) fprintf(stderr, "gfx: too many vertices in one frame\n");
		told = true;
		return NULL;
	}
	if (tex != batchTexture || mode != batchMode || sharp != batchSharp || depth != batchDepth)
	{
		Flush();
		batchTexture = tex;
		batchMode = mode;
		batchSharp = sharp;
		batchDepth = depth;
	}
	Vertex *v = vertices + count;
	count += n;
	return v;
}

/* 0xAARRGGBB -> premultiplied vertex colour */
static inline void SetColour(Vertex &v, uint32_t c)
{
	uint32_t a = c >> 24;
	if (c == 0xFFFFFFFFu) { v.r = v.g = v.b = v.a = 255; return; }
	v.r = ((c >> 16) & 255) * a / 255;
	v.g = ((c >> 8) & 255) * a / 255;
	v.b = (c & 255) * a / 255;
	v.a = a;
}

/* Keeps the part of a polygon (x, y and what goes with them) where
 * sign * (axis coordinate - limit) >= 0 */
template <int N> static int ClipShade(float (*p)[N], int n, int axis, float limit, float sign)
{
	float out[8][N];
	int m = 0;
	for (int i = 0; i < n; i++)
	{
		const float *a = p[i], *b = p[(i + 1) % n];
		const float da = sign * (a[axis] - limit), db = sign * (b[axis] - limit);
		if (da >= 0) memcpy(out[m++], a, sizeof(out[0]));
		if ((da > 0 && db < 0) || (da < 0 && db > 0))
		{
			for (int k = 0; k < N; k++) out[m][k] = a[k] + (b[k] - a[k]) * da / (da - db);
			m++;
		}
	}
	memcpy(p, out, sizeof(out[0]) * m);
	return m;
}

/* corners: top left, top right, bottom right, bottom left */
static void Quad(const C3D_Tex *tex, Mode mode, const float *x, const float *y, float u0, float v0, float u1, float v1, uint32_t colour)
{
	/* What sticks out of the screen is cut off here: the GPU would take time
	 * to walk it. The 3D effect moves up to MAX_SHIFT pixels into sight. */
	const float left = screen == GFX_BOTTOM_SCREEN ? 0 : -MAX_SHIFT;
	const float right = screen == GFX_BOTTOM_SCREEN ? BOTTOM_W : TOP_W + (inSky ? 2 : 1) * MAX_SHIFT;
	Vertex tinted = {};
	SetColour(tinted, colour);
	bool outside = false;
	for (int i = 0; i < 4; i++) outside |= x[i] < left || x[i] > right || y[i] < 0 || y[i] > HEIGHT;
	if (outside)
	{
		float p[8][4] = { { x[0], y[0], u0, v0 }, { x[1], y[1], u1, v0 }, { x[2], y[2], u1, v1 }, { x[3], y[3], u0, v1 } };
		int n = ClipShade(p, 4, 0, left, 1);
		if (n > 2) n = ClipShade(p, n, 0, right, -1);
		if (n > 2) n = ClipShade(p, n, 1, 0, 1);
		if (n > 2) n = ClipShade(p, n, 1, HEIGHT, -1);
		Vertex *c = n > 2 ? Reserve((n - 2) * 3, tex, mode) : NULL;
		if (c == NULL) return;
		for (int k = 1; k < n - 1; k++)
			for (int j : { 0, k, k + 1 })
			{
				*c = tinted;
				c->x = p[j][0];
				c->y = p[j][1];
				c->u = p[j][2];
				(c++)->v = p[j][3];
			}
		return;
	}
	Vertex *v = Reserve(6, tex, mode);
	if (v == NULL) return;
	const float us[4] = { u0, u1, u1, u0 }, vs[4] = { v0, v0, v1, v1 };
	static const int ORDER[6] = { 0, 1, 2, 0, 2, 3 };
	for (int i = 0; i < 6; i++)
	{
		int k = ORDER[i];
		v[i] = tinted;
		v[i].x = x[k];
		v[i].y = y[k];
		v[i].u = us[k];
		v[i].v = vs[k];
	}
}

static inline bool OffScreen(float x0, float y0, float x1, float y1)
{
	const float side = inSky ? 2 * MAX_SHIFT : depth != 0 ? MAX_SHIFT : 0;   /* moved into sight for one eye */
	return x1 <= -side || y1 <= 0 || y0 >= HEIGHT || x0 >= (screen == GFX_BOTTOM_SCREEN ? BOTTOM_W : TOP_W) + side;
}

static bool OffScreen(const float *x, const float *y, int n)
{
	float x0 = x[0], x1 = x[0], y0 = y[0], y1 = y[0];
	for (int i = 1; i < n; i++)
	{
		x0 = Min(x0, x[i]); x1 = Max(x1, x[i]);
		y0 = Min(y0, y[i]); y1 = Max(y1, y[i]);
	}
	return OffScreen(x0, y0, x1, y1);
}

/* ---- Views ---- */

void gfx_view(int which, float scale, float x, float y)
{
	if (which != screen)
	{
		Flush();
		screen = which;
		if (inFrame) DrawOnScreen();
	}
	viewScale = scale;
	viewX = x;
	viewY = y;
}

static inline float VX(float x) { return (x - viewX) * viewScale; }
static inline float VY(float y) { return (y - viewY) * viewScale; }
float gfx_pixel(void) { return 1 / viewScale; }
float gfx_snap_y(float y) { return Floor(VY(y) + 0.5f) / viewScale + viewY; }

/* ---- Textures ---- */

/* The old 3DS has no room for 32 bits a texel. The pixel art gets 5 bits a
 * colour and one of alpha; what fades (glows, clouds) 4 bits of each. in: as
 * the GPU has them, 0xRRGGBBAA; out may be the same memory. */
static GPU_TEXCOLOR Shrink(const uint32_t *in, uint16_t *out, size_t n)
{
	/* The rounding of every byte is known: this runs on millions of texels
	 * while the castle loads */
	static uint8_t five[256], four[256];
	if (five[255] == 0)
		for (int v = 0; v < 256; v++)
		{
			five[v] = (uint8_t) ((v * 31 + 127) / 255);
			four[v] = (uint8_t) ((v + 8) / 17);
		}
	size_t partial = 0, shown = 0;
	for (size_t i = 0; i < n; i++)
	{
		const uint32_t a = in[i] & 255;
		shown += a != 0;
		partial += a - 9 < 238;   /* 9 to 246 */
	}
	/* Large parts of a sheet are empty, or one colour */
	uint32_t last = 0;
	uint16_t made = 0;
	if (partial * 50 < shown)
	{
		for (size_t i = 0; i < n; i++)
		{
			const uint32_t p = in[i];
			if (p != last)
			{
				last = p;
				made = (p & 255) < 128 ? 0 : (uint16_t) (five[p >> 24] << 11 | five[p >> 16 & 255] << 6 | five[p >> 8 & 255] << 1 | 1);
			}
			out[i] = made;
		}
		return GPU_RGBA5551;
	}
	for (size_t i = 0; i < n; i++)
	{
		const uint32_t p = in[i];
		if (p != last)
		{
			last = p;
			made = (uint16_t) (four[p >> 24] << 12 | four[p >> 16 & 255] << 8 | four[p >> 8 & 255] << 4 | four[p & 255]);
		}
		out[i] = made;
	}
	return GPU_RGBA4;
}

/* The texel "at" as 0xRRGGBBAA */
static inline uint32_t StoredTexel(const C3D_Tex *tex, size_t at)
{
	if (tex->fmt == GPU_RGBA8) return ((const uint32_t *) tex->data)[at];
	const uint32_t v = ((const uint16_t *) tex->data)[at];
	if (tex->fmt == GPU_LA8) return (v & 255) * 0x01010101u;
	if (tex->fmt == GPU_RGBA4) return ((v >> 12) << 24 | (v >> 8 & 15) << 16 | (v >> 4 & 15) << 8 | (v & 15)) * 17;
	const uint32_t r = v >> 11, g = v >> 6 & 31, b = v >> 1 & 31;
	return (r << 3 | r >> 2) << 24 | (g << 3 | g >> 2) << 16 | (b << 3 | b >> 2) << 8 | (v & 1) * 255;
}

/* The hero's sheet keeps its colours: they are compared (PlayerObj's SkinOf) */
static bool Small(const char *path) { return plat_old_3ds() && strstr(path, "playerSpritesheet") == NULL; }

/* Moves the texels to GPU memory; t->px then only says "loaded" */
void gfx_upload_texture(Texture *t)
{
	if (t->px == NULL || t->gpu != NULL) return;
	int w = t->stride, h = (t->h + t->shift) >> t->shift;
	int tw = PowerOfTwo(w), th = PowerOfTwo(h);
	/* No room: asked again at every draw, so only try (and say so) now and then */
	static const uint32_t *failed;
	static double failedAt;
	if (t->px == failed && plat_time() - failedAt < 2) return;
	int rows = t->h >> t->shift;
	/* The fonts are white: two bytes a texel are enough */
	bool white = true;
	for (size_t i = 0; white && i < (size_t) rows * w; i++) white = t->px[i] == (t->px[i] >> 24) * 0x01010101u;
	C3D_Tex *tex = (C3D_Tex *) malloc(sizeof(C3D_Tex));
#if RL_DEV_SCRIPT
	if (white && getenv("RL_NO_FONT_ROOM") != NULL) tw = 4096;   /* a test: as if the memory was full */
#endif
	if (tex == NULL || tw > 1024 || th > 1024 || !C3D_TexInit(tex, tw, th, white ? GPU_LA8 : plat_old_3ds() ? GPU_RGBA4 : GPU_RGBA8))
	{
		const bool known = t->px == failed;
		failed = t->px;
		failedAt = plat_time();
		if (!known) fprintf(stderr, "gfx: no GPU texture for %dx%d (linear memory free: %lu KB)\n", w, h, (unsigned long) (linearSpaceFree() / 1024));
		free(tex);
		return;
	}
	uint32_t *out = (uint32_t *) tex->data;
	memset(out, 0, tex->size);
	const bool small = tex->fmt == GPU_RGBA4;
	if (small)
	{
		/* In place in t->px, then each in its tile */
		uint16_t *half = (uint16_t *) t->px;
		for (size_t i = 0; i < (size_t) rows * w; i++) t->px[i] = t->px[i] << 8 | t->px[i] >> 24;
		tex->fmt = Shrink(t->px, half, (size_t) rows * w);
		for (int y = 0; y < rows; y++)
			for (int x = 0; x < w; x++) ((uint16_t *) out)[TiledIndex(x, y, tw)] = half[(size_t) y * w + x];
	}
	for (int y = 0; y < rows && !small; y++)
		for (int x = 0; x < w; x++)
		{
			uint32_t p = t->px[(size_t) y * w + x];
			if (white) ((uint16_t *) out)[TiledIndex(x, y, tw)] = (uint16_t) p;
			else out[TiledIndex(x, y, tw)] = p << 8 | p >> 24;
		}
	C3D_TexFlush(tex);
	C3D_TexSetFilter(tex, GPU_LINEAR, GPU_LINEAR);
	C3D_TexSetWrap(tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	free(t->px);
	t->gpu = tex;
	t->px = out;
}

static int Pages(const Texture *t) { return t->shift ? 1 : PageCount(t->w) * PageCount(t->h); }

bool gfx_open_packed(Texture *t, const char *path)
{
	char magic[4];
	uint32_t wh[2];
	FILE *f = fopen(path, "rb");
	if (f == NULL) return false;
	const bool packed = fread(magic, 1, 4, f) == 4 && memcmp(magic, "RLT3", 4) == 0 && fread(wh, 4, 2, f) == 2;
	fclose(f);
	if (!packed) return false;
	memset(t, 0, sizeof(*t));
	t->w = (int) wh[0];
	t->h = (int) wh[1];
	t->stride = t->w;
	const int count = Pages(t);
	C3D_Tex *tex = (C3D_Tex *) calloc(count, sizeof(C3D_Tex));
	for (int i = 0; tex != NULL && i < count; i++)
	{
		if (!C3D_TexInit(&tex[i], PageSize(t->w), PageSize(t->h), Small(path) ? GPU_RGBA4 : GPU_RGBA8))
		{
			fprintf(stderr, "gfx: no GPU memory for %s (linear memory free: %lu KB)\n", path, (unsigned long) (linearSpaceFree() / 1024));
			while (i-- > 0) C3D_TexDelete(&tex[i]);
			free(tex);
			return true;   /* gfx_read_packed then fails */
		}
		C3D_TexSetFilter(&tex[i], GPU_LINEAR, GPU_LINEAR);
		C3D_TexSetWrap(&tex[i], GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	}
	t->gpu = tex;
	if (tex != NULL) t->px = (uint32_t *) tex->data;
	return true;
}

bool gfx_read_packed(Texture *t, const char *path)
{
	C3D_Tex *tex = (C3D_Tex *) t->gpu;
	FILE *f = tex == NULL ? NULL : fopen(path, "rb");
	if (f == NULL) return false;
	plat_file_raw(f);
	uint32_t header[3], bytes;
	bool ok = fread(header, 4, 3, f) == 3;
	for (int i = 0; ok && i < Pages(t); i++)
	{
		ok = fread(&bytes, 4, 1, f) == 1 && bytes <= tex[i].size * (tex[i].fmt == GPU_RGBA8 ? 2 : 4);
		uint32_t *in = ok ? (uint32_t *) malloc(bytes) : NULL;
		ok = in != NULL && fread(in, 1, bytes, f) == bytes;
		if (ok && tex[i].fmt == GPU_RGBA4)
		{
			const size_t n = tex[i].size / 2;
			uint32_t *full = (uint32_t *) malloc(n * 4);
			ok = full != NULL && UnpackTexels(in, bytes / 4, full, n);
			if (ok) tex[i].fmt = Shrink(full, (uint16_t *) tex[i].data, n);
			free(full);
		}
		else if (ok) ok = UnpackTexels(in, bytes / 4, (uint32_t *) tex[i].data, tex[i].size / 4);
		free(in);
		if (ok) C3D_TexFlush(&tex[i]);
	}
	fclose(f);
	return ok;
}

uint32_t gfx_texel(const Texture *t, int x, int y)
{
	x >>= t->shift;
	y >>= t->shift;
	if (t->gpu == NULL) return t->px[(size_t) y * t->stride + x];
	const C3D_Tex *tex = (const C3D_Tex *) t->gpu;
	if (!t->shift) tex += y / GFX_PAGE * PageCount(t->w) + x / GFX_PAGE;
	const uint32_t at = TiledIndex(x % GFX_PAGE, y % GFX_PAGE, tex->width);
	const uint32_t p = StoredTexel(tex, at);
	return p >> 8 | p << 24;
}

void gfx_free_texture(Texture *t)
{
	if (t->gpu != NULL)
	{
		skyDrawn.clear();   /* another texture may get the same address */
		skyTextures.clear();
		/* A new frame waits for the previous one, which may use it */
		if (started) gfx_gpu_begin();
		/* This one is not played yet: it goes without it (and without
		 * the texts, whose cache is emptied) */
		Flush();
		for (Command &c : commands)
			if (c.count > 0 && ((c.texture >= (C3D_Tex *) t->gpu && c.texture < (C3D_Tex *) t->gpu + Pages(t)) || c.texture == &glyphs)) c.count = -1;
		batchTexture = NULL;
		for (int i = 0; i < Pages(t); i++) C3D_TexDelete((C3D_Tex *) t->gpu + i);
		free(t->gpu);
		ResetGlyphs();   /* another font may get the same address */
	}
	else
	{
		free(t->px);
		glyphsFull = true;   /* its letters may be there (GlyphKey): emptied before the next frame */
	}
	t->gpu = NULL;
	t->px = NULL;
}

void gfx_clear_magenta(Texture *t)
{
	if (t == NULL || t->gpu == NULL) return;
	for (int page = 0; page < Pages(t); page++)
	{
		C3D_Tex *tex = (C3D_Tex *) t->gpu + page;
		uint32_t *p = (uint32_t *) tex->data;
		for (size_t i = 0; i < (size_t) tex->width * tex->height; i++)
		{
			const uint32_t c = StoredTexel(tex, i);
			if (c >> 24 < 230 || ((c >> 16) & 255) > 25 || ((c >> 8) & 255) < 230) continue;
			if (tex->fmt == GPU_RGBA8) p[i] = 0;
			else ((uint16_t *) p)[i] = 0;
		}
		C3D_TexFlush(tex);
	}
}

/* ---- Drawing ---- */

void gfx_begin(uint32_t *) { gfx_gpu_begin(); }
uint32_t *gfx_frame() { gfx_gpu_begin(); return dummy; }

void gfx_clear(uint32_t color)
{
	/* The top picture starts black already */
	if ((color & 0xFFFFFF) == 0 && screen == GFX_TOP_SCREEN && !snapshotting && (!inFrame || (commands.size() == 1 && count == 0)))
	{
		gfx_gpu_begin();
		return;
	}
	const float w = screen == GFX_BOTTOM_SCREEN ? BOTTOM_W : TOP_W;
	const float x[4] = { 0, w, w, 0 }, y[4] = { 0, 0, HEIGHT, HEIGHT };
	Quad(NULL, SOLID, x, y, 0, 0, 0, 0, color | 0xFF000000u);
}

static void Rect(float x, float y, float w, float h, uint32_t colour)
{
	const float xs[4] = { VX(x), VX(x + w), VX(x + w), VX(x) }, ys[4] = { VY(y), VY(y), VY(y + h), VY(y + h) };
	if (w <= 0 || h <= 0 || OffScreen(xs, ys, 4)) return;
	Quad(NULL, SOLID, xs, ys, 0, 0, 0, 0, colour);
}

/* The software version ignores the fill's alpha too */
void gfx_fill(int x, int y, int w, int h, uint32_t color) { Rect(x, y, w, h, color | 0xFF000000u); }

void gfx_flash(int y0, int y1, int alpha)
{
	if (alpha > 0) Rect(-SCREEN_W, y0, 3 * SCREEN_W, y1 - y0, (uint32_t) alpha * 0x01010101u);
}

void gfx_dim_drawn(int keep)
{
	/* Black at (1 - keep) over premultiplied layers is the same as each
	 * layer's colour times keep; the sky's picture gets it when copied */
	gfx_gpu_begin();
	Flush();
	int target = current;
	for (const Command &c : commands)
	{
		if (c.count == 0) target = c.target;
		else if (c.count > 0 && target == current)
			for (Vertex *v = vertices + c.start, *end = v + c.count; v < end; v++)
			{
				v->r = (v->r * keep + 128) >> 8;
				v->g = (v->g * keep + 128) >> 8;
				v->b = (v->b * keep + 128) >> 8;
			}
	}
}

void gfx_dim(int y0, int y1, int keep)
{
	int a = 255 - keep * 255 / 256;
	if (a > 0) Rect(-SCREEN_W, y0 <= 0 ? -SCREEN_H : y0, 3 * SCREEN_W, (y1 >= SCREEN_H ? 2 * SCREEN_H : y1) - (y0 <= 0 ? -SCREEN_H : y0),
		(uint32_t) (a > 255 ? 255 : a) << 24);
}

/* Where the art is drawn at a whole number of pixels per texel, its corner is
 * put on the pixel grid and the nearest texel is taken: no blur at all */
static bool Snap(float *x, float *y)
{
	if (viewScale != 1) return false;
	const float dx = Floor(x[0] + 0.5f) - x[0], dy = Floor(y[0] + 0.5f) - y[0];
	for (int i = 0; i < 4; i++) { x[i] += dx; y[i] += dy; }
	return true;
}

/* 1 / a texture's side, a power of two from 8 to 1024: exact, and no division */
static inline float OneOver(int side)
{
	union { uint32_t bits; float f; } v;
	v.bits = (uint32_t) (127 - (31 - __builtin_clz((unsigned) side))) << 23;
	return v.f;
}

/* On the screen for sure (OffScreen). inset: how far the sampling stays inside the source rectangle, in stored
 * texels (linear filtering would mix in the neighbouring sprites) */
static void Sprite(const Texture *t, int sx, int sy, int sw, int sh, const float *x, const float *y, int flip, uint32_t colour, float inset)
{
	if (t == NULL || t->px == NULL || (colour >> 24) == 0) return;
	if (t->gpu == NULL) gfx_upload_texture(const_cast<Texture *>(t));
	const C3D_Tex *tex = (const C3D_Tex *) t->gpu;
	if (tex == NULL) return;
	const float k = t->shift ? 0.5f : 1.0f;
	bool isWhole = false;
	if (viewScale == 1 && y[0] == y[1] && x[0] == Floor(x[0]))
	{
		const float n = (x[1] - x[0]) / (sw * k), whole = Floor(n + 0.5f);
		const float ny = (y[2] - y[1]) / (sh * k), wholeY = Floor(ny + 0.5f);
		/* Also when only its width is stretched, like the health bar */
		if ((whole >= 1 && fabsf(n - whole) < 0.001f) || (n > 1 && wholeY >= 1 && fabsf(ny - wholeY) < 0.001f && y[0] == Floor(y[0])))
		{
			inset = 0;
			isWhole = true;
			if (t->shift) { sx &= ~1; sy &= ~1; }
		}
	}
	float u0 = sx * k, u1 = (sx + sw) * k, v0 = sy * k, v1 = (sy + sh) * k;
	float ix = u1 - u0 > 2 * inset ? inset : 0, iy = v1 - v0 > 2 * inset ? inset : 0;
	sharp = isWhole;
	/* Usually one page; a picture lying across several is drawn in parts */
	const int columns = t->shift ? 1 : PageCount(t->w);
	const int px1 = columns > 1 ? (sx + sw - 1) / GFX_PAGE : 0, py1 = Pages(t) > columns ? (sy + sh - 1) / GFX_PAGE : 0;
	for (int py = Pages(t) > columns ? sy / GFX_PAGE : 0; py <= py1; py++)
		for (int px = columns > 1 ? sx / GFX_PAGE : 0; px <= px1; px++)
		{
			const C3D_Tex *page = tex + py * columns + px;
			const float left = px * GFX_PAGE, top = py * GFX_PAGE;
			const bool l = left > u0, r = px < px1, o = top > v0, b = py < py1;   /* cut on that side */
			const float cu0 = l ? left : u0, cu1 = r ? left + GFX_PAGE : u1, cv0 = o ? top : v0, cv1 = b ? top + GFX_PAGE : v1;
			const float perU = OneOver(page->width), perV = OneOver(page->height);
			float tu0 = (cu0 - left + (l ? 0 : ix)) * perU, tu1 = (cu1 - left - (r ? 0 : ix)) * perU;
			const float tv0 = 1 - (cv0 - top + (o ? 0 : iy)) * perV, tv1 = 1 - (cv1 - top - (b ? 0 : iy)) * perV;
			if (flip) { const float s = tu0; tu0 = tu1; tu1 = s; }
			if (!l && !r && !o && !b) { Quad(page, TEXTURED, x, y, tu0, tv0, tu1, tv1, colour); continue; }
			float a0 = (cu0 - u0) / (u1 - u0), a1 = (cu1 - u0) / (u1 - u0);
			const float b0 = (cv0 - v0) / (v1 - v0), b1 = (cv1 - v0) / (v1 - v0);
			if (flip) { const float s = 1 - a1; a1 = 1 - a0; a0 = s; }
			const float as[4] = { a0, a1, a1, a0 }, bs[4] = { b0, b0, b1, b1 };
			float qx[4], qy[4];
			for (int i = 0; i < 4; i++)
			{
				qx[i] = x[0] + (x[1] - x[0]) * as[i] + (x[3] - x[0]) * bs[i];
				qy[i] = y[0] + (y[1] - y[0]) * as[i] + (y[3] - y[0]) * bs[i];
			}
			Quad(page, TEXTURED, qx, qy, tu0, tv0, tu1, tv1, colour);
		}
	sharp = false;
}

void gfx_blit_tinted(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, int flip, uint32_t colour)
{
	if (scale <= 0 || sw <= 0 || sh <= 0) return;
	const float x0 = VX(dx), y0 = VY(dy), x1 = VX(dx + sw * scale), y1 = VY(dy + sh * scale);
	if (OffScreen(x0 - 1, y0 - 1, x1 + 1, y1 + 1)) return;   /* most of a room is; Snap moves by half a pixel */
	float x[4] = { x0, x1, x1, x0 }, y[4] = { y0, y0, y1, y1 };
	Snap(x, y);
	if (!OffScreen(x[0], y[0], x[2], y[2])) Sprite(t, sx, sy, sw, sh, x, y, flip, colour, 0.5f);
}

void gfx_blit(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, int flip)
{
	gfx_blit_tinted(t, sx, sy, sw, sh, dx, dy, scale, flip, 0xFFFFFFFFu);
}

/* ---- Text ----
 * The fonts are about four times too large for these screens, and the GPU's
 * filter only looks at 4 texels: each glyph is reduced once here, by averaging
 * all its texels, and then drawn pixel for pixel. */

struct CachedGlyph { short x, y, w, h; };
static std::unordered_map<uint64_t, CachedGlyph> glyphMap;
static int shelfX, shelfY, shelfH;
static bool glyphsDirty;
/* In front of glyphMap: the letters of the last pictures, without its division */
static struct { uint64_t key; const CachedGlyph *glyph; } recentGlyphs[256];
static inline int RecentAt(uint64_t key) { const uint32_t k = (uint32_t) (key ^ key >> 32) * 2654435761u; return k >> 24; }

static void ResetGlyphs(void)
{
	glyphMap.clear();
	memset(recentGlyphs, 0, sizeof(recentGlyphs));
	shelfX = shelfY = shelfH = 0;
	glyphsFull = false;
}

static void FlushGlyphs(void)
{
	if (glyphsDirty) C3D_TexFlush(&glyphs);
	glyphsDirty = false;
}

/* A font without room in the GPU's memory is read from t->px */
static uint64_t GlyphKey(const Texture *t, int sx, int sy, int scale1024, int phase)
{
	const uintptr_t font = t->gpu != NULL ? (uintptr_t) t->gpu : (uintptr_t) t->px;
	return (uint64_t) (font >> 2) << 36 ^ (uint64_t) sx << 25 ^ (uint64_t) sy << 14 ^ scale1024 << 2 ^ phase;
}

/* phase: how far below the pixel's top edge the glyph starts, in quarters */
static const CachedGlyph *FindGlyph(const Texture *t, int sx, int sy, int sw, int sh, int scale1024, int phase)
{
	const uint64_t key = GlyphKey(t, sx, sy, scale1024, phase);
	auto &recent = recentGlyphs[RecentAt(key)];
	if (recent.glyph != NULL && recent.key == key) return recent.glyph;
	auto it = glyphMap.find(key);
	if (it != glyphMap.end())
	{
		recent.key = key;
		return recent.glyph = &it->second;   /* they do not move in the map */
	}
	if (glyphsFull) return NULL;
	if (glyphs.data == NULL)
	{
		if (!C3D_TexInit(&glyphs, GLYPHS_SIZE, GLYPHS_SIZE, GPU_RGBA8)) return NULL;
		C3D_TexSetFilter(&glyphs, GPU_NEAREST, GPU_NEAREST);
	}
	const float s = scale1024 / 1024.0f, top = phase / 4.0f;
	const int w = (int) ceilf(sw * s), h = (int) ceilf(sh * s + top);
	if (shelfX + w > GLYPHS_SIZE) { shelfX = 0; shelfY += shelfH; shelfH = 0; }
	if (shelfY + h > GLYPHS_SIZE) { glyphsFull = true; return NULL; }   /* emptied before the next frame */
	uint32_t *out = (uint32_t *) glyphs.data;
	/* What each column covers of the letter's texels, and how much of them */
	struct Span { short from, to; float part[40]; };
	static Span columns[128];
	const C3D_Tex *font = (const C3D_Tex *) t->gpu;
	/* The fonts are white: one value a texel, two bytes in one picture */
	const bool white = font != NULL && font->fmt == GPU_LA8 && t->shift == 0 && Pages(t) == 1 && w <= 128 && s > 1 / 32.0f;
	for (int px = 0; white && px < w; px++)
	{
		const float x0 = px / s, x1 = (px + 1) / s;
		Span &c = columns[px];
		c.from = c.to = (short) (int) x0;
		for (; c.to < sw && c.to < x1; c.to++) c.part[c.to - c.from] = Min(c.to + 1, x1) - Max(c.to, x0);
	}
	/* The thin strokes fade when reduced: a little more weight */
	const float gain = s * s * (s < 0.5f ? 1.35f : 1.0f);
	for (int py = 0; py < h; py++)
	{
		const float y0 = Max((py - top) / s, 0), y1 = (py + 1 - top) / s;
		if (white)
		{
			float sums[128] = {};
			for (int y = (int) y0; y < sh && y < y1; y++)
			{
				const float part = Min(y + 1, y1) - Max(y, y0);
				uint8_t row[GFX_PAGE];
				for (int x = 0; x < sw; x++) row[x] = (uint8_t) ((const uint16_t *) font->data)[TiledIndex(sx + x, sy + y, font->width)];
				for (int px = 0; px < w; px++)
				{
					const Span &c = columns[px];
					for (int x = c.from; x < c.to; x++) if (row[x] != 0) sums[px] += c.part[x - c.from] * part * row[x];
				}
			}
			for (int px = 0; px < w; px++)
				out[TiledIndex(shelfX + px, shelfY + py, GLYPHS_SIZE)] = (uint32_t) Min(sums[px] * gain + 0.5f, 255) * 0x01010101u;
			continue;
		}
		for (int px = 0; px < w; px++)
		{
			const float x0 = px / s, x1 = (px + 1) / s;
			float sum[4] = { 0, 0, 0, 0 };
			for (int y = (int) y0; y < sh && y < y1; y++)
				for (int x = (int) x0; x < sw && x < x1; x++)
				{
					const float k = (Min(x + 1, x1) - Max(x, x0)) * (Min(y + 1, y1) - Max(y, y0));
					const uint32_t c = gfx_texel(t, sx + x, sy + y);
					for (int i = 0; i < 4; i++) sum[i] += k * ((c >> (i * 8)) & 255);
				}
			uint32_t p = 0;
			for (int i = 0; i < 4; i++) p |= (uint32_t) Min(sum[i] * gain + 0.5f, 255) << (i * 8);
			out[TiledIndex(shelfX + px, shelfY + py, GLYPHS_SIZE)] = p << 8 | p >> 24;
		}
	}
	glyphsDirty = true;
	const CachedGlyph g = { (short) shelfX, (short) shelfY, (short) w, (short) h };
	shelfX += w;
	if (h > shelfH) shelfH = h;
	return &(glyphMap[key] = g);
}

/* The union of the glyph's 8 neighbouring positions, as one picture */
static const CachedGlyph *FindOutline(const Texture *t, int sx, int sy, int sw, int sh, int scale1024, int phase)
{
	const uint64_t key = GlyphKey(t, sx, sy, scale1024, phase) ^ 1 << 13;
	auto &recent = recentGlyphs[RecentAt(key)];
	if (recent.glyph != NULL && recent.key == key) return recent.glyph;
	auto it = glyphMap.find(key);
	if (it != glyphMap.end())
	{
		recent.key = key;
		return recent.glyph = &it->second;   /* they do not move in the map */
	}
	const CachedGlyph *found = FindGlyph(t, sx, sy, sw, sh, scale1024, phase);
	if (found == NULL) return NULL;
	const CachedGlyph g = *found;
	const int w = g.w + 2, h = g.h + 2;
	if (shelfX + w > GLYPHS_SIZE) { shelfX = 0; shelfY += shelfH; shelfH = 0; }
	if (shelfY + h > GLYPHS_SIZE) { glyphsFull = true; return NULL; }
	uint32_t *out = (uint32_t *) glyphs.data;
	for (int y = 0; y < h; y++)
		for (int x = 0; x < w; x++)
		{
			float clear = 1;
			for (int dy = -1; dy <= 1; dy++)
				for (int dx = -1; dx <= 1; dx++)
				{
					const int gx = x - 1 + dx, gy = y - 1 + dy;
					if ((dx == 0 && dy == 0) || gx < 0 || gy < 0 || gx >= g.w || gy >= g.h) continue;
					const uint32_t ink = out[TiledIndex(g.x + gx, g.y + gy, GLYPHS_SIZE)] & 255;
					if (ink != 0) clear *= 1 - ink / 255.0f;
				}
			out[TiledIndex(shelfX + x, shelfY + y, GLYPHS_SIZE)] = (uint32_t) ((1 - clear) * 255 + 0.5f) * 0x01010101u;
		}
	glyphsDirty = true;
	const CachedGlyph o = { (short) shelfX, (short) shelfY, (short) w, (short) h };
	shelfX += w;
	if (h > shelfH) shelfH = h;
	return &(glyphMap[key] = o);
}

/* False when the glyph is not reduced, or has no room in the cache */
static bool DrawCached(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, uint32_t colour, bool outline)
{
	if (t->gpu == NULL) gfx_upload_texture(const_cast<Texture *>(t));
	const int scale1024 = (int) (scale * viewScale * 1024 + 0.5f);
	if (t->px == NULL || scale1024 <= 32 || scale1024 >= 1024) return false;
	float left = Floor(VX(dx) + 0.5f), top = Floor(VY(dy) * 4 + 0.5f) / 4;
	const int phase = (int) ((top - Floor(top)) * 4);
	top = Floor(top);
	if (left > TOP_W || top > HEIGHT || left + sw < 0 || top + sh < 0) return true;
	const CachedGlyph *g = outline ? FindOutline(t, sx, sy, sw, sh, scale1024, phase) : FindGlyph(t, sx, sy, sw, sh, scale1024, phase);
	if (g == NULL) return false;
	if (outline) { left--; top--; }
	const float xs[4] = { left, left + g->w, left + g->w, left }, ys[4] = { top, top, top + g->h, top + g->h };
	const float k = 1.0f / GLYPHS_SIZE;
	sharp = true;
	if (!OffScreen(xs, ys, 4))
		Quad(&glyphs, TEXTURED, xs, ys, g->x * k, 1 - g->y * k, (g->x + g->w) * k, 1 - (g->y + g->h) * k, colour);
	sharp = false;
	return true;
}

void gfx_glyph(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, uint32_t colour)
{
	if (t == NULL || t->px == NULL || (colour >> 24) == 0) return;
	if (DrawCached(t, sx, sy, sw, sh, dx, dy, scale, colour, false)) return;
	const float x0 = VX(dx), y0 = VY(dy), x1 = VX(dx + sw * scale), y1 = VY(dy + sh * scale);
	float x[4] = { x0, x1, x1, x0 }, y[4] = { y0, y0, y1, y1 };
	Snap(x, y);
	if (!OffScreen(x, y, 4)) Sprite(t, sx, sy, sw, sh, x, y, 0, colour, 0);
}

void gfx_glyph_outline(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, uint32_t colour)
{
	if (t == NULL || t->px == NULL || (colour >> 24) == 0) return;
	if (DrawCached(t, sx, sy, sw, sh, dx, dy, scale, colour, true)) return;
	for (int y = -1; y <= 1; y++)
		for (int x = -1; x <= 1; x++)
			if (x != 0 || y != 0) gfx_glyph(t, sx, sy, sw, sh, dx + x / viewScale, dy + y / viewScale, scale, colour);
}

void gfx_blit_ex(const Texture *t, int sx, int sy, int sw, int sh, float x, float y, float originX, float originY,
	float scaleX, float scaleY, float rotation, int flip, uint32_t colour)
{
	if (sw <= 0 || sh <= 0 || scaleX <= 0 || scaleY <= 0) return;
	const float c = rotation == 0 ? 1 : cosf(rotation), s = rotation == 0 ? 0 : sinf(rotation);
	const float cx[4] = { -originX, sw - originX, sw - originX, -originX }, cy[4] = { -originY, -originY, sh - originY, sh - originY };
	float xs[4], ys[4];
	for (int i = 0; i < 4; i++)
	{
		float px = cx[i] * scaleX, py = cy[i] * scaleY;
		xs[i] = VX(x + px * c - py * s);
		ys[i] = VY(y + px * s + py * c);
	}
	if (rotation == 0) Snap(xs, ys);
	if (!OffScreen(xs, ys, 4)) Sprite(t, sx, sy, sw, sh, xs, ys, flip, colour, 0.5f);
}

/* Keeps the part of a polygon where sign * (axis coordinate - limit) >= 0 */
static int ClipPolygon(float (*p)[2], int n, int axis, float limit, float sign)
{
	float out[12][2];
	int m = 0;
	for (int i = 0; i < n; i++)
	{
		const float *a = p[i], *b = p[(i + 1) % n];
		float da = sign * (a[axis] - limit), db = sign * (b[axis] - limit);
		if (da >= 0)
		{
			out[m][0] = a[0];
			out[m++][1] = a[1];
		}
		if ((da > 0 && db < 0) || (da < 0 && db > 0))
		{
			float f = da / (da - db);
			out[m][0] = a[0] + (b[0] - a[0]) * f;
			out[m++][1] = a[1] + (b[1] - a[1]) * f;
		}
	}
	memcpy(p, out, sizeof(float) * 2 * m);
	return m;
}

void gfx_tile_quad(const Texture *t, int sx, int sy, int sw, int sh, const float *x, const float *y, float anchorX, float anchorY, float scale)
{
	if (t == NULL || t->px == NULL || t->gpu == NULL || sw <= 0 || sh <= 0 || scale <= 0) return;
	const C3D_Tex *tex = (const C3D_Tex *) t->gpu;
	const float tw = sw * scale, th = sh * scale, k = t->shift ? 0.5f : 1.0f;
	const float perTexel = scale * viewScale / k;
	const bool whole = perTexel >= 1 && fabsf(perTexel - Floor(perTexel + 0.5f)) < 0.001f;
	const float inset = whole ? 0.01f : 0.5f;
	/* Only the tiles that can show */
	float x0 = x[0], x1 = x[0], y0 = y[0], y1 = y[0];
	for (int i = 1; i < 4; i++)
	{
		x0 = Min(x0, x[i]); x1 = Max(x1, x[i]);
		y0 = Min(y0, y[i]); y1 = Max(y1, y[i]);
	}
	const float side = MAX_SHIFT / viewScale;
	x0 = Max(x0, viewX - side); x1 = Min(x1, viewX + TOP_W / viewScale + side);
	y0 = Max(y0, viewY); y1 = Min(y1, viewY + HEIGHT / viewScale);
	for (int row = (int) Floor((y0 - anchorY) / th); anchorY + row * th < y1; row++)
		for (int col = (int) Floor((x0 - anchorX) / tw); anchorX + col * tw < x1; col++)
		{
			float left = anchorX + col * tw, top = anchorY + row * th, p[12][2];
			for (int i = 0; i < 4; i++) { p[i][0] = x[i]; p[i][1] = y[i]; }
			int n = ClipPolygon(p, 4, 0, left, 1);
			if (n > 2) n = ClipPolygon(p, n, 0, left + tw, -1);
			if (n > 2) n = ClipPolygon(p, n, 1, top, 1);
			if (n > 2) n = ClipPolygon(p, n, 1, top + th, -1);
			if (n < 3) continue;
			sharp = whole;
			Vertex *v = Reserve((n - 2) * 3, tex, TEXTURED);
			sharp = false;
			if (v == NULL) return;
			for (int i = 1; i < n - 1; i++)
				for (int j : { 0, i, i + 1 })
				{
					float u = (sx + (p[j][0] - left) / scale) * k, w = (sy + (p[j][1] - top) / scale) * k;
					u = Min(Max(u, sx * k + inset), (sx + sw) * k - inset);
					w = Min(Max(w, sy * k + inset), (sy + sh) * k - inset);
					v->x = VX(p[j][0]);
					v->y = VY(p[j][1]);
					v->u = u / tex->width;
					v->v = 1 - w / tex->height;
					SetColour(*v, 0xFFFFFFFFu);
					v++;
				}
		}
}

/* ---- Full screen effects ---- */

/* A ring around (cx, cy) in top screen pixels, its alpha going from a0 (at
 * r0) to a1 (at r1): black, or the given picture. Cut at the screen's edges:
 * the outer rings are some 35 screens large, too much for the GPU to walk. */
static void Ring(float cx, float cy, float r0, float r1, float a0, float a1, int picture)
{
	const int STEPS = 48;
	static float cosines[STEPS + 1], sines[STEPS + 1];
	for (int i = 0; i <= STEPS && cosines[0] == 0; i++)
	{
		cosines[STEPS - i] = cosf((STEPS - i) * 6.2831853f / STEPS);   /* the first one last: it says that they are there */
		sines[STEPS - i] = sinf((STEPS - i) * 6.2831853f / STEPS);
	}
	for (int i = 0; i < STEPS; i++)
	{
		const float c0 = cosines[i], s0 = sines[i], c1 = cosines[i + 1], s1 = sines[i + 1];
		const float corners[4][3] = { { cx + c0 * r0, cy + s0 * r0, a0 }, { cx + c0 * r1, cy + s0 * r1, a1 },
			{ cx + c1 * r1, cy + s1 * r1, a1 }, { cx + c1 * r0, cy + s1 * r0, a0 } };
		auto beyond = [&](int axis, float limit, float sign)
		{
			for (const float *c : corners) if (sign * (c[axis] - limit) >= 0) return false;
			return true;
		};
		if (beyond(0, -MAX_SHIFT, 1) || beyond(0, TOP_W + MAX_SHIFT, -1) || beyond(1, 0, 1) || beyond(1, HEIGHT, -1)) continue;
		for (int half = 0; half < 2; half++)
		{
			float p[8][3];
			memcpy(p[0], corners[0], sizeof(p[0]));
			memcpy(p[1], corners[half ? 2 : 1], sizeof(p[0]));
			memcpy(p[2], corners[half ? 3 : 2], sizeof(p[0]));
			int n = ClipShade(p, 3, 0, -MAX_SHIFT, 1);
			if (n > 2) n = ClipShade(p, n, 0, TOP_W + MAX_SHIFT, -1);
			if (n > 2) n = ClipShade(p, n, 1, 0, 1);
			if (n > 2) n = ClipShade(p, n, 1, HEIGHT, -1);
			if (n < 3) continue;
			Vertex *v = Reserve((n - 2) * 3, picture >= 0 ? &pictures[picture] : NULL, picture >= 0 ? TEXTURED : SOLID);
			if (v == NULL) return;
			for (int k = 1; k < n - 1; k++)
				for (int j : { 0, k, k + 1 })
				{
					v->x = p[j][0];
					v->y = p[j][1];
					v->u = v->x / SCENE_W;
					v->v = 1 - v->y / SCENE_H;
					SetColour(*v++, (uint32_t) (p[j][2] * 255) << 24 | (picture >= 0 ? 0xFFFFFFu : 0));
				}
		}
	}
}

/* The whole of a picture onto the current target */
static void Picture(int picture, Mode mode, float dx, float dy, uint32_t colour, bool flip)
{
	const float x[4] = { dx, dx + TOP_W, dx + TOP_W, dx }, y[4] = { dy, dy, dy + HEIGHT, dy + HEIGHT };
	const float bottom = 1 - (float) HEIGHT / SCENE_H;
	Quad(&pictures[picture], mode, x, y, 0, flip ? bottom : 1, (float) TOP_W / SCENE_W, flip ? 1 : bottom, colour);
}

static void DrawInto(int picture)
{
	Flush();
	SetTarget(picture);
}

static void FullScreenPass(Mode mode, bool flip)
{
	gfx_gpu_begin();
	int from = snapshotting ? (int) SNAPSHOT : current, to = snapshotting ? (int) BLUR : 1 - current;
	DrawInto(to);
	Blending(false);
	Picture(from, mode, 0, 0, 0xFFFFFFFFu, flip);
	Flush();
	if (snapshotting)
	{
		DrawInto(SNAPSHOT);
		Picture(BLUR, TEXTURED, 0, 0, 0xFFFFFFFFu, false);
		Flush();
	}
	else current = to;
	Blending(true);
	DrawOnScreen();
}

void gfx_effect_grey(void) { FullScreenPass(GREY, false); }
void gfx_effect_sepia(void) { FullScreenPass(SEPIA, false); }
void gfx_flip_vertical(uint32_t *) { FullScreenPass(TEXTURED, true); }

void gfx_effect_ripple(float px, float py, float width)
{
	/* The picture once more, with a ring of it drawn from texels nearer to the hero */
	gfx_gpu_begin();
	const int from = snapshotting ? (int) SNAPSHOT : current, to = snapshotting ? (int) BLUR : 1 - current;
	if (snapshotting) return;
	DrawInto(to);
	Blending(false);
	Picture(from, TEXTURED, 0, 0, 0xFFFFFFFFu, false);
	const int STEPS = 40, RINGS = 6;
	Vertex *v = Reserve(STEPS * RINGS * 6, &pictures[from], TEXTURED);
	if (v != NULL)
		for (int ring = 0; ring < RINGS; ring++)
			for (int i = 0; i < STEPS; i++)
			{
				const int corner[6][2] = { { 0, 0 }, { 0, 1 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 1, 0 } };
				for (int j = 0; j < 6; j++, v++)
				{
					const float angle = (i + corner[j][0]) * 6.2831853f / STEPS, d = -0.2f + 0.05f * (ring + corner[j][1]);
					const float r = Max(width + d, 0), t = (d < 0 ? (0.2f + d) / 2 : 0.1f - d) * 2;   /* mag */
					const float x = cosf(angle) * r * 660, y = sinf(angle) * r * 360;
					v->x = VX(px + x);
					v->y = VY(py + y);
					v->u = Min(Max(VX(px + x * (1 - t)), 0.5f), TOP_W - 0.5f) / SCENE_W;
					v->v = 1 - Min(Max(VY(py + y * (1 - t)), 0.5f), HEIGHT - 0.5f) / SCENE_H;
					SetColour(*v, 0xFFFFFFFFu);
				}
			}
	Flush();
	current = to;
	Blending(true);
	DrawOnScreen();
}

void gfx_effect_darkness(float x, float y, float radius)
{
	/* black at 0.7 minus the light (1 at the hero, 0 at the radius) */
	const float r = radius * viewScale;
	Ring(VX(x), VY(y), r * 0.3f, r, 0, 0.7f, -1);
	Ring(VX(x), VY(y), r, r + 900, 0.7f, 0.7f, -1);
}

void gfx_effect_blur(float x, float y, float radius, bool nearSighted)
{
	gfx_gpu_begin();
	const int from = snapshotting ? (int) SNAPSHOT : current;
	static const float OFFSETS[4][2] = { { -1.2f, -0.5f }, { 0.5f, -1.2f }, { 1.2f, 0.5f }, { -0.5f, 1.2f } };
	DrawInto(BLUR);
	for (int i = 0; i < 4; i++)   /* the average of four shifted copies */
		Picture(from, TEXTURED, OFFSETS[i][0], OFFSETS[i][1], (uint32_t) (255 / (i + 1)) << 24 | 0xFFFFFFu, false);
	Flush();
	DrawOnScreen();
	const float r = radius * viewScale, cx = VX(x), cy = VY(y);
	Ring(cx, cy, 0, r, nearSighted ? 0 : 1, nearSighted ? 1 : 0, BLUR);
	if (nearSighted) Ring(cx, cy, r, r + 900, 1, 1, BLUR);
}

static bool ThreeD(void)
{
	static const bool forced = getenv("RL_3D") != NULL;
	return mode3D != GFX_3D_OFF && (forced || osGet3DSliderState() > 0);
}

/* What is drawn between the two is the farthest layer, the same picture for
 * both eyes: with the 3D effect on it is drawn once, then copied twice. It
 * has MAX_SHIFT more pixels on each side. */
void gfx_sky_begin(void)
{
	gfx_gpu_begin();
	if (!ThreeD() || snapshotting || screen != GFX_TOP_SCREEN) return;
	Flush();
	skyCommand = commands.size();
	skyVertex = count;
	SetTarget(CLEAR_SKY);
	inSky = true;
	viewX -= MAX_SHIFT / viewScale;
	DrawOnScreen();
}

void gfx_sky_end(void)
{
	if (!inSky) return;
	Flush();
	inSky = false;
	/* The camera stands still: the picture of the last frame is the same */
	std::vector<const C3D_Tex *> textures;
	for (size_t i = skyCommand; i < commands.size(); i++) if (commands[i].count > 0) textures.push_back(commands[i].texture);
	const size_t n = count - skyVertex;
	if (n == skyDrawn.size() && textures == skyTextures && memcmp(skyDrawn.data(), vertices + skyVertex, n * sizeof(Vertex)) == 0)
	{
		commands.resize(skyCommand);
		batchStart = count = skyVertex;
	}
	else
	{
		skyDrawn.assign(vertices + skyVertex, vertices + count);
		skyTextures.swap(textures);
	}
	viewX += MAX_SHIFT / viewScale;
	DrawOnScreen();
	const float w = TOP_W + 2 * MAX_SHIFT, x[4] = { -MAX_SHIFT, TOP_W + MAX_SHIFT, TOP_W + MAX_SHIFT, -MAX_SHIFT }, y[4] = { 0, 0, HEIGHT, HEIGHT };
	gfx_depth(1);
	Blending(false);
	sharp = true;
	Quad(&pictures[SKY], TEXTURED, x, y, 0, 1, w / SCENE_W, 1 - (float) HEIGHT / SCENE_H, 0xFFFFFFFFu);
	sharp = false;
	Flush();
	Blending(true);
	gfx_depth(0);
}

void gfx_snapshot_begin(void)
{
	gfx_gpu_begin();
	Flush();
	SetTarget(CLEAR_SNAPSHOT);
	snapshotting = true;
	gfx_view(GFX_WORLD_VIEW);
	DrawOnScreen();
}

void gfx_snapshot_end(void)
{
	Flush();
	snapshotting = false;
	DrawOnScreen();
}

void gfx_draw_snapshot(float dx, float dy)
{
	gfx_gpu_begin();
	Picture(SNAPSHOT, TEXTURED, dx * viewScale, dy * viewScale, 0xFFFFFFFFu, false);
}

/* The finished picture onto the screen, for one eye */
static void Show(C3D_RenderTarget *target, int start)
{
	C3D_FrameDrawOn(target);
	SetProjection(false, TOP_W, 0);
	SetBlending(false);
	SetCombiners(TEXTURED);
	C3D_TexSetFilter(&pictures[current], GPU_NEAREST, GPU_NEAREST);
	C3D_TexBind(0, &pictures[current]);
	C3D_DrawArrays(GPU_TRIANGLES, start, 6);
}

void gfx_gpu_present(void)
{
	static const bool forced = getenv("RL_3D") != NULL;
	gfx_gpu_begin();
	Flush();
	depth = 0;
	const int start = count;
	Picture(current, TEXTURED, 0, 0, 0xFFFFFFFFu, false);
	const bool room = count > start;   /* the vertex buffer may be full */
	batchStart = count;
	FlushGlyphs();
	List();
	const float slider = forced ? 1 : osGet3DSliderState();
	Play(mode3D == GFX_3D_OFF ? 0 : -slider, true);
	if (room) Show(topTarget, start);
	if (slider > 0)
	{
		/* Off: the same picture for both eyes, drawn once */
		if (mode3D != GFX_3D_OFF) Play(slider, false);
		if (room) Show(rightTarget, start);
	}
	C3D_FrameEnd(0);
	inFrame = false;
	screen = GFX_TOP_SCREEN;
}

int gfx_gpu_vertices(void) { return count; }
