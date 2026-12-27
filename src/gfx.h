/* Software drawing into the 640x480 frame. Pixels are 0xAARRGGBB with
 * premultiplied alpha (the converted XNA textures already are).
 */
#ifndef GFX_H
#define GFX_H

#include <stddef.h>
#include <stdint.h>

typedef struct Texture
{
	int w, h;          /* the size the sprite sheets describe */
	uint32_t *px;      /* the stored texels: half size unless RL_FULLRES */
	int shift, stride; /* texel (x, y) is px[(y >> shift) * stride + (x >> shift)] */
	void *gpu;         /* 3DS: the C3D_Tex (one per page, see gfx_packed.h), once uploaded */
} Texture;

#ifdef __3DS__
/* gfx_3ds.cpp: the texels live in GPU memory */
uint32_t gfx_texel(const Texture *t, int x, int y);
void gfx_upload_texture(Texture *t);
/* A full size sheet (RLT3, gfx_packed.h) goes straight to GPU memory.
 * gfx_open_packed (main thread) makes room for it, false when the file is of
 * another kind; gfx_read_packed (any thread) reads it. */
bool gfx_open_packed(Texture *t, const char *path);
bool gfx_read_packed(Texture *t, const char *path);
#else
/* The texel at full-size coordinates (x, y) */
static inline uint32_t gfx_texel(const Texture *t, int x, int y)
{
	return t->px[(size_t) (y >> t->shift) * t->stride + (x >> t->shift)];
}
static inline void gfx_upload_texture(Texture *) {}
static inline bool gfx_open_packed(Texture *, const char *) { return false; }
static inline bool gfx_read_packed(Texture *, const char *) { return false; }
#endif
/* The same, kept inside the source rectangle [x0, x1) x [y0, y1): at half
 * size the stored texel of an edge may be the one just outside it */
static inline uint32_t gfx_texel_in(const Texture *t, int x, int y, int x0, int y0, int x1, int y1)
{
	int s = t->shift, ix = x >> s, iy = y >> s;
	int lx = x0 >> s, hx = (x1 - 1 - s) >> s, ly = y0 >> s, hy = (y1 - 1 - s) >> s;
	if (ix > hx) ix = hx;
	if (ix < lx) ix = lx;
	if (iy > hy) iy = hy;
	if (iy < ly) iy = ly;
	return t->px[(size_t) iy * t->stride + ix];
}
/* The number of stored texels */
static inline int gfx_texel_count(const Texture *t)
{
	return t->stride * (t->h >> t->shift);
}

/* Loads a .tex file written by tools/convert_assets.py; 0 on failure */
int gfx_load_texture(Texture *t, const char *path);
/* The same at full size, to halve later with the sheet's frames */
int gfx_load_texture_full(Texture *t, const char *path);
/* Keeps one texel in four; rects: count frames (x, y, w, h), each
 * sampled from its own corner. name: the sheet (some stay full size). */
void gfx_halve_texture(Texture *t, const int *rects, int count, const char *name);
void gfx_free_texture(Texture *t);

void gfx_begin(uint32_t *frame);
/* Pixels covered by the blits since the last reset (the overdraw meter) */
extern uint64_t gfx_pixels;
/* The frame passed to gfx_begin (for the text draws that run outside the
 * HUD, e.g. the level screen's floating pickup texts). */
uint32_t *gfx_frame();
void gfx_clear(uint32_t color);
/* The Vertigo trait: the world plays upside down, so the whole frame
 * flips vertically just before it is presented. */
void gfx_flip_vertical(uint32_t *frame);
void gfx_fill(int x, int y, int w, int h, uint32_t color);
/* Draws the source rectangle (sx, sy, sw, sh) of a texture with its
 * top-left corner at (dx, dy), scaled by scale (nearest texel, any
 * positive value), mirrored horizontally when flip is set. Alpha blended.
 * Rotation is not supported yet (see AGENTS.md).
 */
void gfx_blit(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, int flip);
/* Same, multiplied by a colour 0xAARRGGBB (XNA's draw colour: TextureColor
 * and Opacity). An opaque white colour takes the plain gfx_blit path. */
void gfx_blit_tinted(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, int flip, uint32_t colour);
/* General sprite draw (XNA SpriteBatch.Draw): the texel (originX, originY)
 * of the source rectangle lands on screen point (x, y); the sprite is
 * scaled by (scaleX, scaleY), rotated by 'rotation' radians around that
 * point, mirrored when flip is set, and tinted by colour. Falls back to the
 * fast axis-aligned blits when there is no rotation and the scale is even. */
void gfx_blit_ex(const Texture *t, int sx, int sy, int sw, int sh, float x, float y, float originX, float originY,
	float scaleX, float scaleY, float rotation, int flip, uint32_t colour);

/* One glyph of a font, tinted */
void gfx_glyph(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, uint32_t colour);
/* Keeps keep/256 of the picture's light on the rows [y0, y1) */
void gfx_dim(int y0, int y1, int keep);
/* The rows [y0, y1) go alpha/255 of the way to white */
void gfx_flash(int y0, int y1, int alpha);
/* The shout's shock wave (Shockwave.fx) around (x, y), width: how far it went, in screens */
void gfx_effect_ripple(float x, float y, float width);
/* The terrain sheets: the magenta texels (the sky's holes) become transparent */
void gfx_clear_magenta(Texture *t);

/* Two screens (3DS). Drawing coordinates stay those of the 640x480 frame;
 * gfx_view(screen, scale, x, y) puts the frame point (x, y) at the top left
 * of a screen. On one screen it does nothing: check GFX_DUAL_SCREEN before
 * laying something out for the bottom one. */
enum { GFX_TOP_SCREEN, GFX_BOTTOM_SCREEN };
#define GFX_WORLD_VIEW GFX_TOP_SCREEN, 0.625f, 0, 48      /* the 640 columns across the 400 pixels */
#define GFX_BOTTOM_VIEW GFX_BOTTOM_SCREEN, 1.0f, 0, 0     /* 320x240, pixel for pixel */
enum { GFX_3D_OFF, GFX_3D_BACKGROUND, GFX_3D_DEEP, GFX_3D_POP_OUT, GFX_3D_DIORAMA, GFX_3D_MODES };
#ifdef __3DS__
#define GFX_DUAL_SCREEN 1
void gfx_view(int screen, float scale, float x, float y);
/* The 3D effect: where the next draws are, from 1 (the farthest background)
 * through 0 (the screen) to -1 (the closest); the mode says how far that is */
void gfx_depth(float d);
/* The modes the options offer (GFX_3D_OFF...) */
void gfx_3d_mode(int mode);
/* 0 to 1: how much of the front layers comes out. The menus drawn over the
 * world bring it back into the screen, or it would poke through them */
void gfx_3d_front(float amount);
/* The size of a screen pixel in frame units, and a row moved onto the pixel grid */
float gfx_pixel(void);
float gfx_snap_y(float y);
/* The one pixel outline around a glyph, without the glyph */
void gfx_glyph_outline(const Texture *t, int sx, int sy, int sw, int sh, float dx, float dy, float scale, uint32_t colour);
/* A texture repeated from (anchorX, anchorY) inside a quadrilateral */
void gfx_tile_quad(const Texture *t, int sx, int sy, int sw, int sh, const float *x, const float *y, float anchorX, float anchorY, float scale);
/* The traits' effects, see TraitEffects */
void gfx_effect_grey(void);
void gfx_effect_sepia(void);
void gfx_effect_darkness(float x, float y, float radius);
void gfx_effect_blur(float x, float y, float radius, bool nearSighted);
/* Around the drawing of the farthest layer: done once for both eyes */
void gfx_sky_begin(void);
void gfx_sky_end(void);
/* gfx_dim over the whole picture so far, without filling the screen again */
void gfx_dim_drawn(int keep);
/* Draws between begin and end go to a picture kept for later frames */
void gfx_snapshot_begin(void);
void gfx_snapshot_end(void);
void gfx_draw_snapshot(float dx, float dy);   /* moved by so many frame units */
#else
#define GFX_DUAL_SCREEN 0
static inline void gfx_sky_begin(void) {}
static inline void gfx_sky_end(void) {}
static inline void gfx_dim_drawn(int keep) { gfx_dim(60, 420, keep); }   /* the play area */
static inline void gfx_view(int, float, float, float) {}
static inline void gfx_depth(float) {}
static inline void gfx_3d_mode(int) {}
static inline void gfx_3d_front(float) {}
static inline float gfx_pixel(void) { return 1; }
static inline float gfx_snap_y(float y) { return y; }
#endif

#endif
