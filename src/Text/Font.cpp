#include "Font.h"
#include "Loc.h"

#include "../platform.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace Text
{
	namespace
	{
		// Every screen loads its own Font objects, but there are only a few
		// sheets: the pixels and the glyphs are read once and shared
		struct SharedSheet
		{
			Texture tex = {};
			int users = 0;
			std::vector<Glyph> glyphs;
			std::vector<short> quick;
			int lineSpacing = 0;
			float spacing = 0;
			uint32_t defaultChar = 0;
		};
		std::map<std::string, SharedSheet> g_sheets;
		std::vector<Font *> g_fonts;

		// The Chinese texts need the font with their characters
		// (Game.NotoSansSCFont). Junicode has the Russian ones, but not the
		// Ukrainian: tools/make_ukrainian.py
		std::string FileFor(const std::string &name)
		{
			const std::string language = Loc::Language();
			if (name != "Junicode" && name != "JunicodeLarge") return name;
			return language == "zh" ? "NotoSansSC" : language == "uk" ? name + "Uk" : name;
		}

		bool ReadGlyphs(const char *path, SharedSheet &into)
		{
			FILE *f = fopen(path, "r");
			if (f == nullptr)
				return false;
			char line[256];
			plat_file_text(f);
			while (fgets(line, sizeof(line), f))
			{
				if (line[0] == 'F')
				{
					unsigned d = 0;
					sscanf(line, "F %d %f %u", &into.lineSpacing, &into.spacing, &d);
					into.defaultChar = d;
				}
				else if (line[0] == 'G')
				{
					Glyph g;
					int v[9];
					if (sscanf(line, "G %d %d %d %d %d %d %d %d %d %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8],
						&g.kernA, &g.kernB, &g.kernC) == 12)
					{
						g.code = (uint32_t) v[0];
						g.gx = (short) v[1]; g.gy = (short) v[2]; g.gw = (short) v[3]; g.gh = (short) v[4];
						g.cx = (short) v[5]; g.cy = (short) v[6]; g.cw = (short) v[7]; g.ch = (short) v[8];
						into.glyphs.push_back(g);
					}
				}
			}
			fclose(f);
			std::sort(into.glyphs.begin(), into.glyphs.end(), [](const Glyph &a, const Glyph &b) { return a.code < b.code; });
			return !into.glyphs.empty();
		}
	}

	Font::Font() { g_fonts.push_back(this); }

	Font::~Font()
	{
		Free();
		g_fonts.erase(std::find(g_fonts.begin(), g_fonts.end(), this));
	}

	void Font::LanguageChanged()
	{
		// All the old ones go first: the 3DS has no room for both
		std::vector<Font *> changed;
		for (Font *f : g_fonts)
			if (!f->dir.empty() && f->sheetPath != f->dir + "/fonts/" + FileFor(f->asked) + ".tex") changed.push_back(f);
		for (Font *f : changed) f->Free();
		for (Font *f : changed)
		{
			const std::string d = f->dir, n = f->asked;
			f->Load(d.c_str(), n.c_str());
		}
	}

	uint32_t NextCodepoint(const char *&s, const char *end)
	{
		const unsigned char *p = (const unsigned char *) s;
		uint32_t c = p[0];
		int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
		if (n == 0 || s + n > end)
		{
			s++;
			return '?';
		}
		if (n == 2) c &= 0x1F;
		else if (n == 3) c &= 0x0F;
		else if (n == 4) c &= 0x07;
		for (int i = 1; i < n; i++)
		{
			if ((p[i] & 0xC0) != 0x80)
			{
				s++;
				return '?';
			}
			c = (c << 6) | (p[i] & 0x3F);
		}
		s += n;
		return c;
	}

	bool Font::Load(const char *assetsDir, const char *name)
	{
		char path[512];
		Free();
		dir = assetsDir;
		asked = name;
		const std::string file = FileFor(asked);
		name = file.c_str();
		snprintf(path, sizeof(path), "%s/fonts/%s.tex", assetsDir, name);
		SharedSheet &shared = g_sheets[path];
		if (shared.users == 0 && !gfx_load_texture(&shared.tex, path))
		{
			g_sheets.erase(path);
			return false;
		}
		if (shared.users++ == 0) gfx_upload_texture(&shared.tex);
		sheet = &shared.tex;
		sheetPath = path;
		if (shared.glyphs.empty())
		{
			snprintf(path, sizeof(path), "%s/fonts/%s.fnt", assetsDir, name);
			if (!ReadGlyphs(path, shared))
			{
				Free();
				return false;
			}
		}
		if (shared.quick.empty())
		{
			shared.quick.assign(QUICK, -1);
			for (size_t i = shared.glyphs.size(); i-- > 0; )
				if (shared.glyphs[i].code < QUICK) shared.quick[shared.glyphs[i].code] = (short) i;
		}
		quick = shared.quick.data();
		glyphs = &shared.glyphs;
		lineSpacing = shared.lineSpacing;
		spacing = shared.spacing;
		defaultChar = shared.defaultChar;
		return true;
	}

	void Font::Free()
	{
		auto it = g_sheets.find(sheetPath);
		if (it != g_sheets.end() && --it->second.users == 0)
		{
			gfx_free_texture(&it->second.tex);
			g_sheets.erase(it);
		}
		sheetPath.clear();
		sheet = nullptr;
		glyphs = nullptr;
		quick = nullptr;
	}

	const Glyph *Font::Find(uint32_t code) const
	{
		if (glyphs == nullptr) return nullptr;
		if (code < QUICK && quick[code] >= 0) return &(*glyphs)[quick[code]];
		auto it = std::lower_bound(glyphs->begin(), glyphs->end(), code, [](const Glyph &g, uint32_t c) { return g.code < c; });
		if (it != glyphs->end() && it->code == code) return &*it;
		if (code != defaultChar && defaultChar != 0) return Find(defaultChar);
		if (code != '?') return Find('?');
		return nullptr;
	}

	// SpriteFont.MeasureString for one line
	float Font::LineWidth(const char *s, const char *end) const
	{
		float x = 0, width = 0;
		bool first = true;
		while (s < end)
		{
			uint32_t c = NextCodepoint(s, end);
			if (c == '\r') continue;
			const Glyph *g = Find(c);
			if (g == nullptr) continue;
			if (first)
			{
				x = std::max(g->kernA, 0.0f);
				first = false;
			}
			else
				x += spacing + g->kernA;
			x += g->kernB;
			width = std::max(width, x + std::max(g->kernC, 0.0f));
			x += g->kernC;
		}
		return width;
	}

	void Font::Measure(const char *utf8, float &width, float &height) const
	{
		width = 0;
		int lines = 1;
		const char *line = utf8, *end = utf8 + strlen(utf8);
		for (const char *p = utf8; p <= end; p++)
		{
			if (p == end || *p == '\n')
			{
				width = std::max(width, LineWidth(line, p));
				if (p != end) lines++;
				line = p + 1;
			}
		}
		height = (float) (lines * lineSpacing);
	}

	float Font::Width(const char *utf8) const
	{
		float w, h;
		Measure(utf8, w, h);
		return w;
	}

	std::string Font::Wrap(const std::string &text, float scale, float maxWidth) const
	{
		std::string out, line, word;
		auto flushWord = [&]()
		{
			if (word.empty()) return;
			std::string tryLine = line.empty() ? word : line + " " + word;
			if (!line.empty() && Width(tryLine.c_str()) * scale > maxWidth)
			{
				out += line + "\n";
				line = word;
			}
			else
				line = tryLine;
			word.clear();
		};
		for (char c : text)
		{
			if (c == ' ') flushWord();
			else if (c == '\n')
			{
				flushWord();
				out += line + "\n";
				line.clear();
			}
			else word += c;
		}
		flushWord();
		return out + line;
	}

	// SpriteFont.DrawString for one line
	void Font::DrawLine(uint32_t *, const char *s, const char *end, float x, float y, float scale, uint32_t colour, bool outline) const
	{
		float offset = 0;
		bool first = true;
		while (s < end)
		{
			uint32_t c = NextCodepoint(s, end);
			if (c == '\r') continue;
			const Glyph *g = Find(c);
			if (g == nullptr) continue;
			if (first)
			{
				offset = std::max(g->kernA, 0.0f);
				first = false;
			}
			else
				offset += spacing + g->kernA;
#ifdef __3DS__
			if (outline && g->gw > 0 && g->gh > 0)
				gfx_glyph_outline(sheet, g->gx, g->gy, g->gw, g->gh, x + (offset + g->cx) * scale, y + g->cy * scale, scale, colour);
			else
#else
			(void) outline;
#endif
			if (g->gw > 0 && g->gh > 0)
				gfx_glyph(sheet, g->gx, g->gy, g->gw, g->gh, x + (offset + g->cx) * scale, y + g->cy * scale, scale, colour);
			offset += g->kernB + g->kernC;
		}
	}

	void Font::Draw(uint32_t *frame, const char *utf8, float x, float y, float scale, uint32_t colour, Align align, bool outline) const
	{
		if (!Loaded() || utf8 == nullptr) return;
		const char *line = utf8, *end = utf8 + strlen(utf8);
		float lineY = y;
		for (const char *p = utf8; p <= end; p++)
		{
			if (p != end && *p != '\n') continue;
			float lx = x;
			if (align != Align::Left)
			{
				float w = LineWidth(line, p) * scale;
				lx = align == Align::Centre ? x - w / 2 : x - w;
			}
			DrawLine(frame, line, p, lx, gfx_snap_y(lineY), scale, colour, outline);
			lineY += lineSpacing * scale;
			line = p + 1;
		}
	}

	void Font::DrawOutlined(uint32_t *frame, const char *utf8, float x, float y, float scale, uint32_t colour,
		uint32_t outlineColour, int outlineWidth, Align align) const
	{
		if (GFX_DUAL_SCREEN && outlineWidth == 1)
		{
			// One picture per letter instead of 8 draws
			Draw(frame, utf8, x, y, scale, outlineColour, align, true);
			Draw(frame, utf8, x, y, scale, colour, align);
			return;
		}
		const float pixel = gfx_pixel();   // the outline is as thin as the screen allows
		for (int dy = -outlineWidth; dy <= outlineWidth; dy += outlineWidth)
			for (int dx = -outlineWidth; dx <= outlineWidth; dx += outlineWidth)
				if (dx != 0 || dy != 0) Draw(frame, utf8, x + dx * pixel, y + dy * pixel, scale, outlineColour, align);
		Draw(frame, utf8, x, y, scale, colour, align);
	}
}
