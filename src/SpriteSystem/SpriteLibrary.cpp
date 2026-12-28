/* Parser for the .spr files (see tools/convert_assets.py for the format).
 * Semantics ported from SpriteLibrary.cs: 'A' records append to an ordered
 * frame list (the XML 'frame' attribute is a label), 'R' hitboxes attach to
 * the last frame added, containers become CharacterData lists.
 */
#include "../platform.h"
#include <vector>
#include "SpriteLibrary.h"
#include <atomic>
#include <memory>
#include <unordered_set>
#include "../Text/Loc.h"

#include <cstdio>
#include <cstring>

namespace SpriteSystem
{

std::unordered_map<std::string, SpritesheetObj *> SpriteLibrary::m_spriteDict;
std::unordered_map<std::string, std::vector<CharacterData> *> SpriteLibrary::m_charDataDict;
std::unordered_map<std::string, Texture *> SpriteLibrary::m_textureDict;
std::unordered_map<std::string, std::string> SpriteLibrary::m_sheetOfSprite;
std::unordered_map<std::string, int> SpriteLibrary::m_indexDict;
std::vector<std::string> SpriteLibrary::m_names;
unsigned SpriteLibrary::m_generation = 1;
std::vector<CharacterData> SpriteLibrary::m_emptyCharData;

SpritesheetObj *SpriteLibrary::GetOrAdd(const std::string &name, const std::string &sheet)
{
	auto it = m_spriteDict.find(name);
	if (it != m_spriteDict.end())
		return it->second;
	SpritesheetObj *obj = new SpritesheetObj(name, sheet);
	m_spriteDict[name] = obj;
	m_sheetOfSprite[name] = sheet;
	m_generation++;
	m_indexDict[name] = (int) m_names.size();
	m_names.push_back(name);
	return obj;
}

namespace
{
	/* One line of a .spr: I image, A frame, R hitbox, C character part */
	struct SheetRecord
	{
		char type = 0;
		std::string name, other;   /* other: the child's name, or the frame's label */
		int a = 0, b = 0, c = 0, d = 0, e = 0, g = 0;
		float fx = 0, fy = 0;
	};

	bool ReadRecords(const char *path, std::vector<SheetRecord> &records)
	{
		FILE *f = fopen(path, "r");
		if (f == NULL) return false;
		plat_file_text(f);
		char line[1024], name[128], other[128];
		while (fgets(line, sizeof(line), f))
		{
			SheetRecord r;
			other[0] = '\0';
			/* The anchors can be fractional (castleTerrainSpritesheet uses
			 * floats), so they are parsed as floats. */
			if (line[0] == 'I' && sscanf(line, "I\t%127s\t%d\t%d\t%d\t%d\t%d\t%f\t%f",
			                            name, &r.a, &r.b, &r.c, &r.d, &r.e, &r.fx, &r.fy) == 8)
				r.type = 'I';
			else if (line[0] == 'A' && sscanf(line, "A\t%127s\t%d\t%d\t%d", name, &r.a, &r.b, &r.c) == 4)
			{
				r.type = 'A';
				/* The label (6th field, may be empty) is used by the C#
				 * PlayAnimation("Start", "End") logic. */
				int tabs = 0;
				const char *t = line;
				while (*t != '\0' && tabs < 5)
				{
					if (*t == '\t')
						tabs++;
					t++;
				}
				if (tabs == 5)
				{
					r.other = t;
					while (!r.other.empty() && (r.other.back() == '\n' || r.other.back() == '\r'))
						r.other.pop_back();
				}
			}
			else if (line[0] == 'R' && sscanf(line, "R\t%127s\t%d\t%d\t%d\t%d\t%d\t%f\t%d",
			                                 name, &r.a, &r.b, &r.c, &r.d, &r.e, &r.fx, &r.g) == 8)
				r.type = 'R';
			else if (line[0] == 'C' && sscanf(line, "C\t%127s\t%127s\t%f\t%f", name, other, &r.fx, &r.fy) == 4)
			{
				r.type = 'C';
				r.other = other;
			}
			else continue;
			r.name = name;
			records.push_back(std::move(r));
		}
		fclose(f);
		return true;
	}

	struct PendingSheet
	{
		std::string path;   /* without the extension */
		Texture tex;
		std::vector<SheetRecord> records;
		bool packed = false, texRead = false, sprRead = false;
		std::atomic<bool> done{false};

		explicit PendingSheet(const std::string &file) : path(file), tex() { packed = gfx_open_packed(&tex, (path + ".tex").c_str()); }

		void Read()
		{
			texRead = packed ? gfx_read_packed(&tex, (path + ".tex").c_str()) : gfx_load_texture_full(&tex, (path + ".tex").c_str()) != 0;
			sprRead = ReadRecords((path + ".spr").c_str(), records);
			done = true;
		}
	};
	std::unordered_map<std::string, PendingSheet *> pendingSheets;
	std::unordered_set<std::string> knownCharacters;
}

bool SpriteLibrary::Preload(const char *dir, const char *sheet)
{
	if (m_textureDict.count(sheet) != 0) return true;
	auto pending = pendingSheets.find(sheet);
	if (pending != pendingSheets.end())
	{
		if (!pending->second->done) return false;
		LoadSheet(dir, sheet);
		return true;
	}
	PendingSheet *p = pendingSheets[sheet] = new PendingSheet(std::string(dir) + "/" + sheet);
	plat_background([](void *arg) { ((PendingSheet *) arg)->Read(); }, p);
	return false;
}

bool SpriteLibrary::LoadSheet(const char *dir, const char *sheet)
{
	const std::string sheetName = sheet;
	/* The original has no Ukrainian titles: the port's own sheet has them all
	 * (tools/make_ukrainian.py), in the place of the language sheets */
	if (strcmp(Text::Loc::Language(), "uk") == 0)
	{
		if (sheetName.compare(0, 8, "language") == 0) return LoadSheet(dir, "ukrainianSpritesheet");
		if (sheetName == "titlesSpritesheet") LoadSheet(dir, "ukrainianSpritesheet");
	}
	if (m_textureDict.count(sheetName) != 0)
		return true; /* already loaded */

	PendingSheet *p;
	auto pending = pendingSheets.find(sheetName);
	if (pending != pendingSheets.end())
	{
		p = pending->second;
		pendingSheets.erase(pending);
		if (!p->done) fprintf(stderr, "waiting for %s\n", sheet);
		while (!p->done) plat_sleep(0.001);
	}
	else
	{
		const double start = plat_time();
		p = new PendingSheet(std::string(dir) + "/" + sheet);
		p->Read();
		fprintf(stderr, "read %s: %.0f ms\n", sheet, (plat_time() - start) * 1000);
	}
	const std::unique_ptr<PendingSheet> owner(p);
	if (!p->texRead)
	{
		fprintf(stderr, "cannot load %s.tex\n", p->path.c_str());
		return false;
	}
	Texture *tex = new Texture();
	*tex = p->tex;
	m_textureDict[sheetName] = tex;
	m_generation++;
	if (!p->sprRead)
	{
		fprintf(stderr, "cannot load %s.spr\n", p->path.c_str());
		return false;
	}

	std::string lastFrameName;
	SpritesheetObj *lastFrameSheet = nullptr;
	std::vector<int> frameRects;   /* x, y, w, h of each image, to halve the sheet */
	/* A sprite belongs to one sheet, with its frames. FreeSheet keeps them: a
	 * sheet that comes back only needs its pixels. Some sprites are also in a
	 * small sheet (make_subsheet.py): the one there first keeps them, unless
	 * its pixels are gone. */
	std::unordered_map<std::string, bool> parse;
	std::string parseName;
	bool parseIt = false;
	auto wanted = [&](const std::string &name)
	{
		if (name == parseName) return parseIt;
		parseName = name;
		auto seen = parse.find(name);
		if (seen != parse.end()) return parseIt = seen->second;
		auto owner = m_sheetOfSprite.find(name);
		parseIt = owner == m_sheetOfSprite.end() || (owner->second != sheetName && m_textureDict.count(owner->second) == 0);
		if (parseIt && owner != m_sheetOfSprite.end())
		{
			m_spriteDict[name]->Clear();
			owner->second = sheetName;
			m_generation++;
		}
		return parse[name] = parseIt;
	};
	std::unordered_set<std::string> newCharacters;
	for (const SheetRecord &r : p->records)
	{
		if (r.type == 'I') frameRects.insert(frameRects.end(), { r.b, r.c, r.d, r.e });
		if (r.type != 'C' && !wanted(r.name)) continue;
		if (r.type == 'I')
		{
			SpritesheetObj *sheetObj = GetOrAdd(r.name.c_str(), sheetName);
			sheetObj->AddImageData(r.a, Vector2((float) r.b, (float) r.c),
			                       Vector2(r.fx, r.fy), r.d, r.e);
			sheetObj->SortImageData();
		}
		else if (r.type == 'A')
		{
			SpritesheetObj *sheetObj = GetOrAdd(r.name.c_str(), sheetName);
			sheetObj->AddFrameData(r.a, r.b, r.c, r.other);
			lastFrameName = r.name;
			lastFrameSheet = sheetObj;
		}
		else if (r.type == 'R')
		{
			/* AddHitboxToLastFrameData: attach to the previous A record. */
			if (lastFrameSheet != nullptr && lastFrameName == r.name)
				lastFrameSheet->AddHitboxToLastFrameData(r.b, r.c, r.d, r.e, r.fx, r.g);
		}
		else
		{
			if (newCharacters.count(r.name) == 0)
			{
				if (!knownCharacters.insert(r.name).second) continue;
				newCharacters.insert(r.name);
			}
			std::vector<CharacterData> *&list = m_charDataDict[r.name];
			if (list == nullptr)
				list = new std::vector<CharacterData>();
			CharacterData cd;
			cd.Child = r.other;
			cd.ChildX = (int) r.fx;
			cd.ChildY = (int) r.fy;
			list->push_back(cd);
		}
	}
	gfx_halve_texture(tex, frameRects.data(), (int) (frameRects.size() / 4), sheet);
	gfx_upload_texture(tex);
	return true;
}

void SpriteLibrary::FreeSheet(const char *sheet)
{
	std::string sheetName = sheet;
	Texture *tex = m_textureDict.count(sheetName) ? m_textureDict[sheetName] : nullptr;
	if (tex == nullptr)
		return;
	gfx_free_texture(tex);
	delete tex;
	m_textureDict.erase(sheetName);
	m_generation++;
	/* Sprites of the sheet keep their parsed data; only the pixel memory
	 * matters (tens of MB per sheet). */
}

bool SpriteLibrary::ContainsSprite(const std::string &name)
{
	return m_spriteDict.count(name) != 0;
}

bool SpriteLibrary::ContainsCharacter(const std::string &name)
{
	return m_charDataDict.count(name) != 0;
}

const Texture *SpriteLibrary::GetSprite(const std::string &name)
{
	auto sheetIt = m_sheetOfSprite.find(name);
	if (sheetIt == m_sheetOfSprite.end())
		return nullptr;
	auto texIt = m_textureDict.find(sheetIt->second);
	return texIt == m_textureDict.end() ? nullptr : texIt->second;
}

const std::string &SpriteLibrary::GetSpritesheetName(const std::string &name)
{
	static std::string empty;
	auto it = m_sheetOfSprite.find(name);
	return it == m_sheetOfSprite.end() ? empty : it->second;
}

const std::vector<ImageData> *SpriteLibrary::GetImageDataList(const std::string &name)
{
	auto it = m_spriteDict.find(name);
	return it == m_spriteDict.end() ? nullptr : &it->second->GetImageDataList();
}

const std::vector<FrameData> *SpriteLibrary::GetFrameDataList(const std::string &name)
{
	auto it = m_spriteDict.find(name);
	return it == m_spriteDict.end() ? nullptr : &it->second->GetFrameDataList();
}

const std::vector<CharacterData> &SpriteLibrary::GetCharData(const std::string &name)
{
	auto it = m_charDataDict.find(name);
	return it == m_charDataDict.end() ? m_emptyCharData : *it->second;
}

int SpriteLibrary::GetSpriteIndex(const std::string &name)
{
	auto it = m_indexDict.find(name);
	return it == m_indexDict.end() ? -1 : it->second;
}

const std::string &SpriteLibrary::IndexToName(int index)
{
	static std::string empty;
	return (index >= 0 && index < (int) m_names.size()) ? m_names[index] : empty;
}

int SpriteLibrary::NumSprites()
{
	return (int) m_names.size();
}

} // namespace SpriteSystem
