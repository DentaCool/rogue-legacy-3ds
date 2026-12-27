/* Writes most sheets the way the game keeps them in memory (one texel in
 * four, see gfx_halve_texture), so the 3DS reads a quarter of the data from
 * its SD card; those of the FULL list, which make up the game world, keep all
 * their texels (gfx_packed.h). Same code as the game's own halving, hence the same pixels.
 *
 *   halve_assets <assets folder> <output folder>    (fonts/ included)
 */
#include "../src/gfx.h"
#include "../src/gfx_packed.h"
#include <cstdio>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

double plat_time(void) { return 0; }   /* gfx.cpp's trace needs it */

static std::vector<int> FrameRects(const std::filesystem::path &spr)
{
	std::vector<int> rects;
	std::ifstream in(spr);
	std::string line;
	while (std::getline(in, line))
	{
		char name[128];
		int index, x, y, w, h;
		if (sscanf(line.c_str(), "I\t%127s\t%d\t%d\t%d\t%d\t%d", name, &index, &x, &y, &w, &h) == 6)
			rects.insert(rects.end(), { x, y, w, h });
	}
	return rects;
}

/* Three texels in four are missing from a halved sheet: it shows on the 3DS,
 * which draws 1.25 pixels per remaining texel */
static const char *FULL[] = { "castleTerrainSpritesheet", "gardenTerrainSpritesheet", "towerTerrainSpritesheet", "dungeonTerrainSpritesheet",
	"neoTerrainSpritesheet", "playerSpritesheetBig", "enemyFinalSpritesheetBig", "enemyFinal2Spritesheet", "miscSpritesheet", "corpseSpritesheet" };

static bool IsFull(const std::string &sheet)
{
	for (const char *name : FULL) if (sheet == name) return true;
	return false;
}

/* See UnpackTexels: the longest repeat among the last places with the same two texels */
static std::vector<uint32_t> PackTexels(const std::vector<uint32_t> &in)
{
	std::vector<uint32_t> out;
	std::vector<int> head(1 << 16, -1), previous(in.size(), -1);
	auto hash = [&](size_t i) { return (in[i] * 2654435761u ^ in[i + 1] * 2246822519u) >> 16; };
	size_t literals = 0;
	auto flush = [&](size_t end)
	{
		while (literals > 0)
		{
			const size_t n = std::min<size_t>(literals, 0xFFFF);
			out.push_back((uint32_t) n << 16);
			out.insert(out.end(), in.begin() + (end - literals), in.begin() + (end - literals + n));
			literals -= n;
		}
	};
	for (size_t i = 0; i < in.size();)
	{
		size_t best = 0, distance = 0;
		if (i + 1 < in.size())
		{
			int tries = 64;
			for (int j = head[hash(i)]; j >= 0 && i - j <= 0xFFFF && tries-- > 0; j = previous[j])
			{
				size_t n = 0;
				while (i + n < in.size() && n < 0xFFFF && in[j + n] == in[i + n]) n++;
				if (n > best) { best = n; distance = i - j; }
			}
		}
		const size_t step = best >= 2 ? best : 1;
		if (best >= 2)
		{
			flush(i);
			out.push_back((uint32_t) best << 16 | (uint32_t) distance);
		}
		else literals++;
		for (size_t k = i; k < i + step && k + 1 < in.size(); k++) { previous[k] = head[hash(k)]; head[hash(k)] = (int) k; }
		i += step;
	}
	flush(in.size());
	return out;
}

static bool WritePacked(const Texture &t, const std::string &path)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (f == nullptr) return false;
	const uint32_t wh[2] = { (uint32_t) t.w, (uint32_t) t.h };
	bool ok = fwrite("RLT3", 1, 4, f) == 4 && fwrite(wh, 4, 2, f) == 2;
	const int width = PageSize(t.w), height = PageSize(t.h);
	for (int py = 0; py < t.h; py += GFX_PAGE)
		for (int px = 0; px < t.w; px += GFX_PAGE)
		{
			std::vector<uint32_t> page((size_t) width * height, 0);
			for (int y = 0; y < height && py + y < t.h; y++)
				for (int x = 0; x < width && px + x < t.w; x++)
				{
					const uint32_t p = t.px[(size_t) (py + y) * t.stride + px + x];
					page[TiledIndex(x, y, width)] = p << 8 | p >> 24;
				}
			const std::vector<uint32_t> packed = PackTexels(page);
			std::vector<uint32_t> check(page.size());
			ok = ok && UnpackTexels(packed.data(), packed.size(), check.data(), check.size()) && check == page;
			const uint32_t bytes = (uint32_t) packed.size() * 4;
			ok = ok && fwrite(&bytes, 4, 1, f) == 1 && fwrite(packed.data(), 1, bytes, f) == bytes;
		}
	return fclose(f) == 0 && ok;
}

int main(int argc, char **argv)
{
	namespace fs = std::filesystem;
	if (argc != 3) return fprintf(stderr, "usage: halve_assets <assets> <output>\n"), 1;
	for (const char *dir : { "", "fonts" })
	{
		fs::path from = fs::path(argv[1]) / dir, to = fs::path(argv[2]) / dir;
		fs::create_directories(to);
		for (const fs::directory_entry &e : fs::directory_iterator(from))
		{
			if (e.path().extension() != ".tex") continue;
			Texture t;
			if (!gfx_load_texture_full(&t, e.path().c_str())) return fprintf(stderr, "cannot read %s\n", e.path().c_str()), 1;
			if (IsFull(e.path().stem()))
			{
				if (!WritePacked(t, to / e.path().filename())) return fprintf(stderr, "cannot write %s\n", e.path().filename().c_str()), 1;
				gfx_free_texture(&t);
				continue;
			}
			std::vector<int> rects = FrameRects(fs::path(e.path()).replace_extension(".spr"));
			gfx_halve_texture(&t, rects.data(), (int) (rects.size() / 4), e.path().stem().c_str());
			uint32_t wh[2] = { (uint32_t) t.w, (uint32_t) t.h };
			size_t n = (size_t) t.stride * (t.h >> t.shift);
			FILE *f = fopen((to / e.path().filename()).c_str(), "wb");
			bool ok = f != nullptr && fwrite(t.shift ? "RLT2" : "RLT1", 1, 4, f) == 4 && fwrite(wh, 4, 2, f) == 2 && fwrite(t.px, 4, n, f) == n;
			if (f != nullptr) ok = fclose(f) == 0 && ok;
			if (!ok) return fprintf(stderr, "cannot write %s\n", e.path().filename().c_str()), 1;
			gfx_free_texture(&t);
		}
	}
	return 0;
}
