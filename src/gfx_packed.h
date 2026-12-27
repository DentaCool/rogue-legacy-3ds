/* RLT3: a sheet at full size, for the 3DS. Its texels are already in the
 * GPU's order, in pages of 1024x1024 at most (the GPU's limit), and packed: the
 * pixel art is mostly repeats, so the SD card reads less than at half size.
 *   "RLT3", width, height, then for each page: packed bytes, packed texels
 * Written by tools/halve_assets.cpp, read by gfx_3ds.cpp. */
#ifndef GFX_PACKED_H
#define GFX_PACKED_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define GFX_PAGE 1024

static inline int PowerOfTwo(int n)
{
	int p = 8;
	while (p < n) p <<= 1;
	return p;
}

static inline int PageCount(int n) { return (n + GFX_PAGE - 1) / GFX_PAGE; }
static inline int PageSize(int n) { return n >= GFX_PAGE ? GFX_PAGE : PowerOfTwo(n); }

/* Where the texel (x, y) is in the GPU's 8x8 tiles (Morton order inside) */
static inline size_t TiledIndex(int x, int y, int width)
{
	static const uint8_t SPREAD[8] = { 0, 1, 4, 5, 16, 17, 20, 21 };
	return (size_t) (y >> 3) * width * 8 + (size_t) (x >> 3) * 64 + (SPREAD[x & 7] | SPREAD[y & 7] << 1);
}

/* A run is one word, count << 16 | distance: copy count texels from distance
 * texels back or, when distance is 0, take the count texels that follow. */
static inline bool UnpackTexels(const uint32_t *in, size_t inCount, uint32_t *out, size_t outCount)
{
	const uint32_t *end = in + inCount;
	size_t at = 0;
	while (in < end)
	{
		const size_t n = *in >> 16, distance = *in & 0xFFFF;
		in++;
		if (n == 0 || n > outCount - at || distance > at) return false;
		if (distance == 0)
		{
			if (n > (size_t) (end - in)) return false;
			memcpy(out + at, in, n * 4);
			in += n;
		}
		else
			for (size_t i = 0; i < n; i++) out[at + i] = out[at + i - distance];
		at += n;
	}
	return at == outCount;
}
#endif
