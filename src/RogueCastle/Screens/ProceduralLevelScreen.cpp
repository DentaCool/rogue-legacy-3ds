/* Port of RogueCastle/src/Screens/ProceduralLevelScreen.cs (subset). */
#include "ProceduralLevelScreen.h"
#include "../../platform.h"
#include "../../debugflags.h"
#include "../Types/EnemyType.h"
#include "../Types/TraitType.h"
#include "../Types/SpecialItemType.h"
#include "../EVs/GlobalEV.h"
#include "../Game.h"
#include "../GameObjects/EnemyObjs/EnemyObj_Platform.h"
#include "../GameObjects/EnemyObjs/EnemyObj.h"
#include "../GameObjects/ProjectileObj.h"
#include "../GameObjects/TeleporterObj.h"
#include "../GameObjects/ItemDropObj.h"
#include "../../DS2DEngine/CDGMath.h"
#include "../../DS2DEngine/CollisionMath.h"
#include "../../gfx.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../../Audio/Audio.h"
#include "../../Text/Loc.h"
#include "../Dialogue/DialogueData.h"
#include "../EVs/GameEV.h"
#include "../EVs/LevelEV.h"
#include "../EVs/SpellEVFuncs.h"
#include "../Types/ChestType.h"
#include "../Types/ChestConditionType.h"
#include "../GameObjects/ChestObj.h"
#include "../GameObjects/FairyChestObj.h"
#include "../Types/InputMapType.h"
#include "../../DS2DEngine/Consts.h"

namespace RogueCastle
{

using namespace DS2DEngine;

/* SpellType.Icon (line 110), for the spell swap rooms' pedestal. */
static const char *SpellIconName(int spell)
{
	switch (spell)
	{
	case SpellType::Dagger: return "DaggerIcon_Sprite";
	case SpellType::Axe: return "AxeIcon_Sprite";
	case SpellType::TimeBomb: return "TimeBombIcon_Sprite";
	case SpellType::TimeStop: return "TimeStopIcon_Sprite";
	case SpellType::Nuke: return "NukeIcon_Sprite";
	case SpellType::Translocator: return "TranslocatorIcon_Sprite";
	case SpellType::Displacer: return "DisplacerIcon_Sprite";
	case SpellType::Boomerang: return "BoomerangIcon_Sprite";
	case SpellType::DualBlades: return "DualBladesIcon_Sprite";
	case SpellType::Close: return "CloseIcon_Sprite";
	case SpellType::DamageShield: return "DamageShieldIcon_Sprite";
	case SpellType::Bounce: return "BounceIcon_Sprite";
	case SpellType::DragonFire: return "DragonFireIcon_Sprite";
	case SpellType::RapidDagger: return "RapidDaggerIcon_Sprite";
	default: return "DaggerIcon_Sprite";
	}
}

/* The object's world bounds with its sprite's real anchor (X/Y is the
 * anchor position, and the anchor is not always centred: the healing
 * fountain's sits at its bottom). */
static Rectangle SpriteBounds(const Levels::ObjData &o)
{
	Rectangle b;
	DS2DEngine::SpriteObj *spr = new DS2DEngine::SpriteObj(o.sprite);
	if (spr->SpriteRect().Width > 0)
	{
		spr->X(o.x);
		spr->Y(o.y);
		spr->Scale(Vector2(o.scaleX, o.scaleY));
		b = spr->Bounds();
	}
	else
		b = Rectangle((int) (o.x - o.width * 0.5f), (int) (o.y - o.height * 0.5f),
			(int) o.width, (int) o.height);
	delete spr;
	return b;
}

namespace
{
	std::vector<Levels::RoomTemplate> templates;
	std::atomic<int> templatesState{0};   // 0 not read, 1 being read, 2 ready, 3 failed

	bool ReadTemplates(const char *assets, bool background)
	{
		static std::string path;
		if (templatesState == 0)
		{
			path = std::string(assets) + "/rooms.txt";
			templatesState = 1;
			auto read = [](void *) { templatesState = Levels::LoadRooms(path.c_str(), templates) ? 2 : 3; };
			if (background) plat_background(read, nullptr);
			else read(nullptr);
		}
		if (background) return true;
		while (templatesState == 1) plat_sleep(0.001);
		if (templatesState == 2) return true;
		fprintf(stderr, "cannot load %s\n", path.c_str());
		templates.clear();
		templatesState = 0;
		return false;
	}
}

void ProceduralLevelScreen::Lightning(bool twice)
{
	m_lightning = twice ? 1.2f : 1;
	if (!twice) Audio::PlaySound("LightningClap1", "LightningClap2");
}

const Levels::RoomTemplate &ProceduralLevelScreen::Template(int index) { return templates[(size_t) index]; }

void ProceduralLevelScreen::Preload(const char *assets)
{
	static const char *const sheets[] = { "playerSpritesheetBig", "castleTerrainSpritesheet", "towerTerrainSpritesheet",
		"dungeonTerrainSpritesheet", "gardenTerrainSpritesheet", "parallaxBGSpritesheet", "enemyFinalSpritesheetBig",
		"portraitSpritesheet", "enemyFinal2Spritesheet", "miscSpritesheet", "startingRoomSpritesheet" };
	static size_t next = 0;
	if (next < sizeof(sheets) / sizeof(sheets[0]))
	{
		if (SpriteSystem::SpriteLibrary::Preload(assets, sheets[next])) next++;
	}
	else ReadTemplates(assets, true);
}

ProceduralLevelScreen::ProceduralLevelScreen(const char *assets, uint32_t seed,
                                             std::vector<uint8_t> *chestFlags, int timesCastleBeaten,
                                             int *diaryEntry)
	: m_assetsDir(assets), m_diaryEntry(diaryEntry), m_chestFlags(chestFlags), m_timesCastleBeaten(timesCastleBeaten)
{
	/* LoadContent: the sheets this level needs (AGENTS.md: only the
	 * sheets the current area needs). */
	const double started = plat_time();
	if (!SpriteSystem::SpriteLibrary::LoadSheet(assets, "playerSpritesheetBig"))
		return;
	/* The area decorations and breakables (asset-swap objects). */
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "castleTerrainSpritesheet");
	/* Area art (castle, tower, dungeon, garden) and the sky (RoomRenderer) */
	m_roomRenderer.LoadContent(assets);
	/* The enemies and their projectiles (the ported ones live in these). */
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "enemyFinalSpritesheetBig");
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "portraitSpritesheet");   /* the paintings in the portraits' frames */
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "enemyFinal2Spritesheet");
	/* The chests and their icons. */
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "miscSpritesheet");
	/* The spell projectiles (SpellDagger_Sprite & co). */
	SpriteSystem::SpriteLibrary::LoadSheet(assets, "startingRoomSpritesheet");
	const double fontsStart = plat_time();
	/* Game files converted before 0.9.4 lack it: the numbers were not seen at all */
	if (!m_numberFont.Load(assets, "HerzogVonGraf24")) m_numberFont.Load(assets, "Junicode");
	/* The objective plate's font (Junicode, like the C#) and its box;
	 * the DialogBox sprite lives in the misc sheet the chests load. */
	m_objFont.Load(assets, "Junicode");
	m_objPlate = new DS2DEngine::SpriteObj("DialogBox_Sprite");
	m_objPlate->ForceDraw(true);
	m_objCamera.Position(Vector2(660, 360));
	m_objCamera.Zoom(0.5f);
	/* Kept from one castle to the next: reading this 5 MB of text took the
	 * 3DS more than two seconds at every new heir */
	const double sheetsRead = plat_time();
	if (!ReadTemplates(assets, false)) return;
	const double roomsRead = plat_time();

	/* Game.cs / ProceduralLevelScreen.cs line 196: gravity and terminal
	 * velocity. */
	m_physicsManager.SetGravity(0, -GlobalEV::GRAVITY);
	m_physicsManager.TerminalVelocity = 2000;

	/* Build the castle (LevelBuilder2). */
	Levels::LevelBuilder2 builder(templates);
	/* RL_SEED fixes the castle for testing (default: time based). */
	const char *seedEnv = getenv("RL_SEED");
	if (seedEnv != nullptr)
		seed = (uint32_t) strtoul(seedEnv, nullptr, 0);
	else if (seed == 0)
		seed = (uint32_t) std::chrono::steady_clock::now().time_since_epoch().count();
	for (int attempt = 0; attempt < 8; attempt++)
	{
		if (builder.CreateLevel(m_castle, Levels::DefaultAreas(), 4, seed + attempt))
			break;
		m_castle.rooms.clear();
	}
	if (m_castle.rooms.empty())
	{
		fprintf(stderr, "castle generation failed\n");
		return;
	}

	/* The player exists before the rooms: he is the enemies' target. */
	m_player = new PlayerObj();
	m_player->SetTerrain(&m_allTerrain);
	m_player->SetSlopes(&m_allSlopes);
	m_player->SetHazards(&m_allHazards);
	m_player->SetLevelScreen(this);
	m_physicsManager.AddObject(m_player);

	for (const Levels::PlacedRoom &placed : m_castle.rooms)
	{
		RoomObj *room = new RoomObj();
		room->LoadRoom(placed, m_player);
		m_roomList.push_back(room);
	}

	/* Every room's terrain lives in one world, so the player can walk
	 * between rooms through the door openings. */
	int roomLevel = 0;   /* ProceduralLevelScreen.cs line 861 */
	for (RoomObj *room : m_roomList)
	{
		for (TerrainObj *terrain : room->TerrainObjList())
		{
			m_physicsManager.AddObject(terrain);
			m_castleTerrain.push_back(terrain);
		}
		for (const Slope &slope : room->SlopeList())
			m_allSlopes.push_back(slope);
		for (const Hazard &hazard : room->HazardList())
			m_allHazards.push_back(hazard);
		for (DS2DEngine::PhysicsObjContainer *obj : room->GameObjList())
			m_physicsManager.AddObject(obj);
		/* BreakableObj.cpp needs the level to drop its loot (no RTTI, so
		 * RoomObj keeps the breakables in their own list). */
		for (BreakableObj *breakable : room->BreakableObjList())
		{
			breakable->SetLevelScreen(this);
			if (breakable->HasTerrainHitBox()) m_castleTerrain.push_back(breakable);   /* the tables are floors too */
		}
		for (EnemyObj *enemy : room->EnemyList())
		{
			enemy->SetPlayerTarget(m_player);
			enemy->SetLevelScreen(this);
			enemy->SetTerrain(&m_allTerrain);
			m_physicsManager.AddObject(enemy);
			if (enemy->Type == EnemyType::Platform)
			{
				/* the folding platforms' floors, there once unfolded */
				PlatformFloor *floor = static_cast<EnemyObj_Platform *>(enemy)->Floor();
				floor->Populate((int) enemy->X(), (int) enemy->Y(), 1, 1, true, false, false, false);
				m_physicsManager.AddObject(floor);
				m_castleTerrain.push_back(floor);
			}
		}
		for (ChestObj *chest : room->ChestList())
		{
			m_chestList.push_back(chest);
			chest->SetLevelScreen(this);
		}

		/* RoomObj.Level: the per-room counter with the area boost
		 * (ProceduralLevelScreen.cs lines 869-889). */
		int roomLevelMod = 0;
		switch (room->LevelType())
		{
		case Levels::LevelType::GARDEN:
			roomLevelMod = LevelEV::GARDEN_ROOM_LEVEL_BOOST - 2;
			break;
		case Levels::LevelType::TOWER:
			roomLevelMod = LevelEV::TOWER_ROOM_LEVEL_BOOST - 4;
			break;
		case Levels::LevelType::DUNGEON:
			roomLevelMod = LevelEV::DUNGEON_ROOM_LEVEL_BOOST - 6;
			break;
		default:
			roomLevelMod = LevelEV::CASTLE_ROOM_LEVEL_BOOST;
			break;
		}
		room->Level = roomLevel + roomLevelMod;
		if (timesCastleBeaten > 0)   /* New Game+ (ProceduralLevelScreen.cs line 885) */
			room->Level += LevelEV::NEWGAMEPLUS_LEVEL_BASE + (timesCastleBeaten - 1) * LevelEV::NEWGAMEPLUS_LEVEL_APPRECIATION;
		roomLevel++;
		/* ChestObj.Level (ProceduralLevelScreen.cs line 759); the
		 * RoomLevelDown rune grace is TODO with the runes. */
		for (ChestObj *chest : room->ChestList())
			chest->Level = room->Level / LevelEV::ROOM_LEVEL_MOD;
	}
	fprintf(stderr, "castle: sheets %.0f ms, fonts %.0f ms, rooms %.0f ms, building %.0f ms\n", (fontsStart - started) * 1000, (sheetsRead - fontsStart) * 1000,
		(roomsRead - sheetsRead) * 1000, (plat_time() - roomsRead) * 1000);
	InitializeChests();

	/* The teleporters: one per Linker (the area junction), EntranceBoss
	 * and the CastleEntrance (LevelBuilder2.cs lines 186-203 and
	 * CastleEntranceRoomObj.cs line 43), on the floor tile of the room's
	 * centre. Bounds/Anchor are read before the position is set, like
	 * the C# formula. */
	for (size_t i = 0; i < m_roomList.size() && i < m_castle.rooms.size(); i++)
	{
		const char *n = m_castle.rooms[i].name.c_str();
		if (strcmp(n, "Linker") != 0 && strcmp(n, "EntranceBoss") != 0 && strcmp(n, "CastleEntrance") != 0)
			continue;
		RoomObj *room = m_roomList[i];
		TeleporterObj *teleporter = new TeleporterObj();
		if (strcmp(n, "CastleEntrance") == 0)
			/* CastleEntranceRoomObj.cs line 109: its own spot, left of the
			 * closed gate (the room's centre is behind it). */
			teleporter->Position(Vector2(room->X() + room->Width() * 0.5f - 600,
				room->Y() + room->Height() - 120));
		else
			teleporter->Position(Vector2(
				room->X() + room->Width() * 0.5f - (teleporter->Bounds().Right() - teleporter->Anchor().X),
				room->Y() + room->Height() - 60));
		m_teleporterList.push_back(teleporter);
		m_teleporterRoom.push_back((int) i);
		if (rl_trace())
			fprintf(stderr, "teleporter in %s room %d at (%.0f,%.0f)\n", n, (int) i,
				teleporter->X(), teleporter->Y());
	}

	/* The diary rooms (DiaryRoomObj, Bonus Tag 6): the template's
	 * "diary" object. X/Y is the sprite's anchor, W/H its scaled size,
	 * so the bounds are centred on it. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if ((r.name != "Bonus" || r.tag != "6") && r.name != "CastleEntrance") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "diary")
			{
				DiaryRoom d;
				d.room = (int) i;
				d.entrance = r.name == "CastleEntrance";
				d.bounds = SpriteBounds(o);
				d.x = o.x;
				d.y = o.y;
				m_diaries.push_back(d);
				if (rl_trace())
					fprintf(stderr, "diary in room %d at (%.0f,%.0f)\n", (int) i, o.x, o.y);
				break;
			}
	}
	if (SpriteSystem::SpriteLibrary::ContainsSprite("UpArrowSquare_Sprite"))
	{
		m_diaryArrow = new DS2DEngine::SpriteObj("UpArrowSquare_Sprite");
		m_diaryArrow->OutlineWidth(2);
		m_diaryArrow->Flip(SpriteEffects::FlipHorizontally);   // DiaryRoomObj.Initialize
		m_diaryArrow->ForceDraw(true);
	}
	/* The portrait rooms (PortraitRoomObj): the ancestor is random per
	 * castle; the interaction zone is the room's centre-bottom
	 * (PortraitRoomObj.Update). The frame and picture are drawn by the
	 * room renderer (DecorationsFor). */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "7") continue;
		bool hasPortrait = false;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "portrait") { hasPortrait = true; break; }
		if (!hasPortrait) continue;
		PortraitRoom p;
		p.room = (int) i;
		p.index = rand() % 9;   // CDGMath.RandomInt(0, 8)
		p.zone = Rectangle((int) (r.x + r.width * 0.5f - 100), (int) (r.y + r.height - 300), 200, 200);
		m_portraits.push_back(p);
		m_roomRenderer.SetPortraitIndex(r, p.index);
		if (rl_trace())
			fprintf(stderr, "portrait in room %d: ancestor %d\n", (int) i, p.index);
	}

	/* The vita chambers (VitaChamberRoomObj, Bonus Tag 5): the
	 * "fountain" object heals once per castle. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "5") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "fountain")
			{
				VitaRoom v;
				v.room = (int) i;
				v.bounds = SpriteBounds(o);
				v.bounds.X -= 50;   /* the C# widens the X bounds by 50/100 */
				v.bounds.Width += 100;
				v.x = o.x;
				v.y = o.y;
				v.used = false;
				m_vitas.push_back(v);
				if (rl_trace())
					fprintf(stderr, "vita chamber in room %d at (%.0f,%.0f)\n", (int) i, o.x, o.y);
				break;
			}
	}

	/* The jukebox rooms (JukeboxBonusRoom, Bonus Tag 11): the
	 * "Jukebox" object; Up plays the next song of the list. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "11") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "Jukebox")
			{
				JukeboxRoom j;
				j.room = (int) i;
				j.bounds = SpriteBounds(o);
				j.x = o.x;
				j.y = o.y;
				m_jukeboxes.push_back(j);
				if (rl_trace())
					fprintf(stderr, "jukebox in room %d at (%.0f,%.0f)\n", (int) i, o.x, o.y);
				break;
			}
	}

	/* The special item rooms (SpecialItemRoomObj, Bonus Tag 2): the
	 * "pedestal" with a random item floating above it (never the one the
	 * hero already carries; 30% glasses with a vision trait,
	 * SpecialItemRoomObj.RandomizeItem). */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "2") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "pedestal")
			{
				SpecialItemRoom item;
				item.room = (int) i;
				item.bounds = SpriteBounds(o);
				/* The hero stands ON the pedestal: reach a little above it,
				 * like the C# bounds (whose edges touch) */
				item.bounds.Y -= 20;
				item.bounds.Height += 20;
				item.itemType = 0;   /* rolled at the first update, once the hero's stats are known */
				item.x = o.x;
				/* SpecialItemRoomObj.Initialize: the icon floats half its
				 * height plus 10 above the pedestal's top */
				item.y = item.bounds.Y - 10;
				m_specialItems.push_back(item);
				if (rl_trace())
					fprintf(stderr, "special item in room %d: type %d at (%.0f,%.0f)\n",
						(int) i, (int) item.itemType, o.x, o.y);
				break;
			}
	}

	/* The random teleport rooms (RandomTeleportRoomObj, Bonus Tag 3):
	 * the template's faux "teleporter" sprite becomes a violet pad. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "3") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "teleporter" && SpriteSystem::SpriteLibrary::ContainsSprite("TeleporterBase_Sprite"))
			{
				RandomTeleportRoom t;
				t.room = (int) i;
				t.pad = new DS2DEngine::SpriteObj("TeleporterBase_Sprite");
				t.pad->OutlineWidth(2);
				t.pad->X(o.x);
				t.pad->Y(o.y);
				/* Color.PaleVioletRed (RandomTeleportRoomObj.Initialize) */
				t.pad->TextureColor(Color(199, 21, 133));
				t.pad->ForceDraw(true);
				m_randomTeleports.push_back(t);
				if (rl_trace())
					fprintf(stderr, "random teleport in room %d at (%.0f,%.0f)\n", (int) i, o.x, o.y);
				break;
			}
	}

	/* The spell swap rooms (SpellSwapRoomObj, Bonus Tag 4): the
	 * "pedestal" with a random spell of the hero's class. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "4") continue;
		for (const Levels::ObjData &o : r.objs)
			if (o.name == "pedestal")
			{
				SpellSwapRoom sw;
				sw.room = (int) i;
				sw.bounds = SpriteBounds(o);
				sw.bounds.Y -= 20;
				sw.bounds.Height += 20;   /* the hero stands on the pedestal */
				sw.x = o.x;
				sw.y = sw.bounds.Y;   /* the icon floats above it */
				m_spellSwaps.push_back(sw);
				if (rl_trace())
					fprintf(stderr, "spell swap in room %d at (%.0f,%.0f)\n", (int) i, o.x, o.y);
				break;
			}
	}

	/* The elf's chest game rooms (ChestBonusRoomObj, Bonus Tag 1): the
	 * elf stands at the waypoint, the gate at "GatePosition" hides the
	 * three silver chests until the game is paid for. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "1") continue;
		float elfX = 0, floorY = 0, gateX = 0, gateBottom = 0;
		bool haveElf = false, haveFloor = false, haveGate = false;
		for (const Levels::ObjData &o : r.objs)
		{
			if (o.type == "EnemyOrbObj" && o.isWaypoint) { elfX = o.x; haveElf = true; }
			if (o.type == "CollHullObj" && o.name == "Floor") { floorY = o.y; haveFloor = true; }
			if (o.type == "CollHullObj" && o.name == "GatePosition") { gateX = o.x; gateBottom = o.y + o.height; haveGate = true; }
		}
		if (!haveElf || !haveFloor || !haveGate) continue;
		/* The elf's sheet is the blacksmith UI one (the shop elves). */
		if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Elf_Character"))
			SpriteSystem::SpriteLibrary::LoadSheet(assets, "blacksmithUISpritesheet");
		if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Elf_Character")) continue;
		ChestGameRoom g;
		g.room = (int) i;
		g.elf = new DS2DEngine::ObjContainer("Elf_Character");
		g.elf->OutlineWidth(2);
		g.elf->AnimationDelay(1 / 10.0f);
		g.elf->Scale(Vector2(2, 2));
		g.elf->Flip(r.reversed ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
		g.elf->X(elfX);
		g.elf->CalculateBounds();   // the C# Scale setter does it
		g.elf->Y(floorY - (g.elf->Bounds().Bottom() - g.elf->Y()) - 2);   // ChestBonusRoomObj.cs line 62
		if (SpriteSystem::SpriteLibrary::ContainsSprite("ExclamationBubble_Sprite"))
		{
			g.elfIcon = new DS2DEngine::SpriteObj("ExclamationBubble_Sprite");
			g.elfIcon->OutlineWidth(2);
			g.elfIcon->Scale(Vector2(2, 2));
			g.elfIcon->ForceDraw(true);
		}
		MakeGate(g.gate, gateX, gateBottom, false);
		/* OnEnter: silver, empty and locked until the game is paid. */
		for (ChestObj *chest : m_roomList[i]->ChestList())
		{
			chest->SetChestType(ChestType::Silver);
			chest->IsEmpty = true;
			chest->IsLocked = true;
			g.chests.push_back(chest);
		}
		m_chestGames.push_back(g);
		if (rl_trace())
			fprintf(stderr, "chest game in room %d: elf (%.0f,%.0f), %d chests\n",
				(int) i, elfX, floorY, (int) g.chests.size());
	}

	/* The arena rooms (ArenaBonusRoom, Bonus Tag 10): the named enemies,
	 * and the gold chest hidden until they are all dead. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "10") continue;
		ArenaRoom a;
		a.room = (int) i;
		for (ChestObj *chest : m_roomList[i]->ChestList())
		{
			a.chest = chest;
			break;
		}
		if (a.chest == nullptr) continue;
		a.chest->SetChestType(ChestType::Gold);
		a.chest->IsLocked = true;
		a.chest->Opacity(0);
		m_arenas.push_back(a);
		/* UpdateEnemyNames: the arena's champions */
		bool firstNamed = false;
		for (EnemyObj *enemy : m_roomList[i]->EnemyList())
		{
			const char *name = nullptr;
			if (enemy->Type == EnemyType::EarthWizard)
				name = firstNamed ? "Amon" : "Barbatos";
			else if (enemy->Type == EnemyType::Skeleton)
				name = firstNamed ? "Halphas" : "Berith";
			else if (enemy->Type == EnemyType::Plant)
				name = firstNamed ? "Focalor" : "Stolas";
			if (name != nullptr)
			{
				enemy->Name = name;
				firstNamed = true;
			}
		}
		if (rl_trace())
			fprintf(stderr, "arena in room %d: %d enemies\n", (int) i, m_roomList[i]->ActiveEnemies());
	}

	/* The shooting gallery (CarnivalShoot1BonusRoom, Bonus Tag 8): the
	 * clown at the waypoint, the chain line, and eight hidden bullseye
	 * targets that only spells break. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "8") continue;
		float clownX = 0, floorY = 0, lineX = 0;
		bool haveClown = false, haveFloor = false, haveLine = false;
		for (const Levels::ObjData &o : r.objs)
		{
			if (o.type == "EnemyOrbObj" && o.isWaypoint) { clownX = o.x; haveClown = true; }
			if (o.type == "CollHullObj" && o.name == "Floor") { floorY = o.y; haveFloor = true; }
			if (o.type == "ObjContainer" && o.name == "Line") { lineX = o.x; haveLine = true; }
		}
		if (!haveClown || !haveFloor || !haveLine)
		{
			/* Console diagnosis (log.txt): why a shooting gallery was skipped */
			fprintf(stderr, "carnival skip room %d: clown=%d floor=%d line=%d\n",
				(int) i, (int) haveClown, (int) haveFloor, (int) haveLine);
			continue;
		}
		if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Clown_Character"))
		{
			bool loaded = SpriteSystem::SpriteLibrary::LoadSheet(assets, "blacksmithUISpritesheet");
			if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Clown_Character"))
			{
				fprintf(stderr, "carnival: blacksmithUISpritesheet %s, no Clown_Character\n",
					loaded ? "loaded" : "FAILED to load");
				continue;
			}
		}
		CarnivalRoom c;
		c.room = (int) i;
		c.lineX = lineX;
		c.clown = new DS2DEngine::ObjContainer("Clown_Character");
		c.clown->OutlineWidth(2);
		c.clown->AnimationDelay(1 / 10.0f);
		c.clown->Scale(Vector2(2, 2));
		c.clown->Flip(r.reversed ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
		c.clown->X(clownX);
		c.clown->CalculateBounds();   // the C# Scale setter does it
		c.clown->Y(floorY - (c.clown->Bounds().Bottom() - c.clown->Y()) - 2);   // CarnivalShoot2BonusRoom.cs line 123
		if (SpriteSystem::SpriteLibrary::ContainsSprite("ExclamationBubble_Sprite"))
		{
			c.clownIcon = new DS2DEngine::SpriteObj("ExclamationBubble_Sprite");
			c.clownIcon->OutlineWidth(2);
			c.clownIcon->Scale(Vector2(2, 2));
			c.clownIcon->ForceDraw(true);
		}
		/* Eight bullseyes at the line, hidden until their turn */
		if (SpriteSystem::SpriteLibrary::ContainsCharacter("Target1_Character"))
			for (int t = 0; t < 8; t++)
			{
				BreakableObj *target = new BreakableObj("Target1_Character");
				target->Scale(Vector2(2, 2));
				target->Visible(false);
				target->DropItem = false;
				target->HitBySpellsOnly = true;
				target->IsWeightedFlag = false;   /* BreakableObj.Reset (InitializeTargetSystem) */
				target->SetLevelScreen(this);
				target->X(r.reversed ? r.x : r.Right());
				target->Y(r.y + r.height * 0.5f);
				target->Flip(r.reversed ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
				m_physicsManager.AddObject(target);
				c.targets.push_back(target);
			}
		/* The reward chest beside the clown (gold, hidden until won) */
		c.rewardChest = new ChestObj();
		c.rewardChest->SetChestType(ChestType::Gold);
		c.rewardChest->SetLevelScreen(this);
		c.rewardChest->ChestIndex = -1;   /* not in the save's chest flags */
		c.rewardChest->Level = m_roomList[i]->Level / LevelEV::ROOM_LEVEL_MOD;
		c.rewardChest->X(r.reversed ? clownX - 150 : clownX + 100);
		c.rewardChest->Y(floorY - c.rewardChest->Bounds().Height - 8);
		c.rewardChest->Visible(false);
		/* Opened and drawn through the level's chest list; its index -1
		 * keeps it out of the save's chest flags. */
		m_chestList.push_back(c.rewardChest);
		/* The UI icons: 12 daggers, 8 targets */
		if (SpriteSystem::SpriteLibrary::ContainsSprite("SpellDagger_Sprite"))
			for (int d = 0; d < 12; d++)
			{
				c.daggers[d] = new DS2DEngine::SpriteObj("SpellDagger_Sprite");
				c.daggers[d]->OutlineWidth(2);
				c.daggers[d]->Scale(Vector2(2, 2));
				c.daggers[d]->ForceDraw(true);
			}
		if (SpriteSystem::SpriteLibrary::ContainsSprite("Target2Piece1_Sprite"))
			for (int t = 0; t < 8; t++)
			{
				c.targetIcons[t] = new DS2DEngine::SpriteObj("Target2Piece1_Sprite");
				c.targetIcons[t]->OutlineWidth(2);
				c.targetIcons[t]->Scale(Vector2(2, 2));
				c.targetIcons[t]->ForceDraw(true);
			}
		m_carnivals.push_back(c);
		fprintf(stderr, "carnival in room %d: clown at %.0f, line %.0f, %d targets\n",
			(int) i, clownX, lineX, (int) c.targets.size());
	}

	/* The second shooting gallery (CarnivalShoot2BonusRoom, Bonus Tag 9):
	 * a 10x10 grid of small bullseyes inside the "Boundary", behind a
	 * gate, five axes to break as many as possible. */
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name != "Bonus" || r.tag != "9") continue;
		float clownX = 0, floorY = 0, gateX = 0, gateBottom = 0;
		Rectangle grid;
		bool haveClown = false, haveFloor = false, haveGate = false, haveGrid = false;
		for (const Levels::ObjData &o : r.objs)
		{
			if (o.type == "EnemyOrbObj" && o.isWaypoint) { clownX = o.x; haveClown = true; }
			if (o.type == "CollHullObj" && o.name == "Floor") { floorY = o.y; haveFloor = true; }
			if (o.type == "CollHullObj" && o.name == "GatePosition") { gateX = o.x; gateBottom = o.y + o.height; haveGate = true; }
			if (o.type == "CollHullObj" && o.name == "Boundary")
			{
				grid = Rectangle((int) o.x, (int) o.y, (int) o.width, (int) o.height);
				haveGrid = true;
			}
		}
		if (!haveClown || !haveFloor || !haveGate || !haveGrid) continue;
		if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Clown_Character"))
		{
			SpriteSystem::SpriteLibrary::LoadSheet(assets, "blacksmithUISpritesheet");
			if (!SpriteSystem::SpriteLibrary::ContainsCharacter("Clown_Character")) continue;
		}
		Carnival2Room c;
		c.room = (int) i;
		c.grid = grid;
		c.clown = new DS2DEngine::ObjContainer("Clown_Character");
		c.clown->OutlineWidth(2);
		c.clown->AnimationDelay(1 / 10.0f);
		c.clown->Scale(Vector2(2, 2));
		c.clown->Flip(r.reversed ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
		c.clown->X(clownX);
		c.clown->CalculateBounds();   // the C# Scale setter does it
		c.clown->Y(floorY - (c.clown->Bounds().Bottom() - c.clown->Y()) - 2);   // CarnivalShoot2BonusRoom.cs line 123
		if (SpriteSystem::SpriteLibrary::ContainsSprite("ExclamationBubble_Sprite"))
		{
			c.clownIcon = new DS2DEngine::SpriteObj("ExclamationBubble_Sprite");
			c.clownIcon->OutlineWidth(2);
			c.clownIcon->Scale(Vector2(2, 2));
			c.clownIcon->ForceDraw(true);
		}
		MakeGate(c.gate, gateX, gateBottom, true);
		/* The 10x10 grid of bullseyes, hidden until the game begins */
		if (SpriteSystem::SpriteLibrary::ContainsCharacter("Target2_Character"))
		{
			const float arraySize = 10;
			float xDiff = grid.Width / arraySize, yDiff = grid.Height / arraySize;
			for (int t = 0; t < 100; t++)
			{
				BreakableObj *target = new BreakableObj("Target2_Character");
				target->Scale(Vector2(1.6f, 1.6f));
				target->Visible(false);
				target->Opacity(0);
				target->DropItem = false;
				target->HitBySpellsOnly = true;
				target->IsWeightedFlag = false;   /* they hang there (Initialize) */
				target->SameTypesCollideFlag = false;
				target->SetLevelScreen(this);
				target->X(grid.X + 40 + (t % 10) * xDiff);
				target->Y(grid.Y + (t / 10) * yDiff);
				m_physicsManager.AddObject(target);
				c.targets.push_back(target);
			}
		}
		/* The reward chest beside the clown */
		ChestObj *chest = new ChestObj();
		chest->SetChestType(ChestType::Gold);
		chest->SetLevelScreen(this);
		chest->ChestIndex = -1;
		chest->Level = m_roomList[i]->Level / LevelEV::ROOM_LEVEL_MOD;
		chest->X(r.reversed ? clownX - 150 : clownX + 100);
		chest->Y(floorY - 66);
		chest->Visible(false);
		m_chestList.push_back(chest);
		c.rewardChest = chest;
		/* The five axe icons */
		if (SpriteSystem::SpriteLibrary::ContainsSprite("SpellAxe_Sprite"))
			for (int a = 0; a < 5; a++)
			{
				c.axeIcons[a] = new DS2DEngine::SpriteObj("SpellAxe_Sprite");
				c.axeIcons[a]->OutlineWidth(2);
				c.axeIcons[a]->Scale(Vector2(2, 2));
				c.axeIcons[a]->ForceDraw(true);
			}
		m_carnivals2.push_back(c);
		if (rl_trace())
			fprintf(stderr, "carnival2 in room %d: grid (%d,%d,%d,%d), %d targets\n",
				(int) i, grid.X, grid.Y, grid.Width, grid.Height, (int) c.targets.size());
	}

	/* InitializeEnemies (ProceduralLevelScreen.cs line 544): each enemy's
	 * level from its room (a boss room: the entrance it is linked to) */
	for (RoomObj *room : m_roomList)
	{
		bool boss = room->Name() == "Boss";
		int roomLevel = room->Level;
		if (boss && room->LinkedRoom() >= 0 && room->LinkedRoom() < (int) m_roomList.size())
			roomLevel = m_roomList[room->LinkedRoom()]->Level;
		for (EnemyObj *enemy : room->EnemyList())
			enemy->ApplyLevel(roomLevel / LevelEV::ROOM_LEVEL_MOD, boss);
	}

	m_currentRoom = m_roomList[0];
	RefreshLocalTerrain();
	RoomObj *start = m_roomList[0];
	m_player->X(start->X() + start->Width() * 0.5f);
	m_player->Y(start->Y() + start->Height() * 0.5f);
	/* Dev/test spawn override: RL_POS=x,y (world units). */
	const char *posEnv = getenv("RL_POS");
	if (posEnv != nullptr)
	{
		float px = 0, py = 0;
		if (sscanf(posEnv, "%f,%f", &px, &py) == 2)
		{
			m_player->X(px);
			m_player->Y(py);
		}
	}
	/* Dev/test: RL_DEBUG_PLATFORM=1 spawns the hero on the first folding
	 * platform of the castle, to test it without hunting one. */
	if (getenv("RL_DEBUG_PLATFORM") != nullptr)
	{
		bool found = false;
		for (RoomObj *room : m_roomList)
		{
			for (EnemyObj *enemy : room->EnemyList())
			{
				if (enemy->Type != EnemyType::Platform)
					continue;
				m_player->X(enemy->X());
				m_player->Y(enemy->Y() - 120);
				m_player->ForceInvincible = true;   /* dev: keep the room's enemies out of the test */
				if (rl_trace())
					fprintf(stderr, "debug platform at (%.0f,%.0f) room %s\n",
						enemy->X(), enemy->Y(), room->Name().c_str());
				found = true;
				break;
			}
			if (found) break;
		}
	}
	m_player->UpdateCollisionBoxes();

	/* Dev/test: RL_DEBUG_ENEMY=<EnemyType value> spawns the hero on the
	 * first enemy of that type, to test it without hunting one. */
	if (const char *debugEnemy = getenv("RL_DEBUG_ENEMY"))
	{
		uint8_t type = (uint8_t) atoi(debugEnemy);
		/* optional :difficulty (0 basic .. 3 miniboss) for the fallback spawn */
		int debugDiff = 0;
		if (const char *colon = strchr(debugEnemy, ':'))
			debugDiff = atoi(colon + 1);
		bool found = false;
		/* with an explicit difficulty, always use the fallback spawn */
		for (RoomObj *room : m_roomList)
		{
			for (EnemyObj *enemy : room->EnemyList())
			{
				if (enemy->Type != type || debugDiff != 0)
					continue;
				m_player->X(enemy->X());
				m_player->Y(enemy->Y() - 200);
				m_player->ForceInvincible = true;   /* dev: keep the room's enemies out of the test */
				if (rl_trace())
					fprintf(stderr, "debug enemy %d at (%.0f,%.0f) room %s\n",
						(int) type, enemy->X(), enemy->Y(), room->Name().c_str());
				found = true;
				break;
			}
			if (found) break;
		}
		if (!found)
		{
			/* Dev: some types (the Energon) are not in any area pool -
			 * build one beside the hero instead. */
			EnemyObj *spawn = RoomObj::CreateEnemyOfType(type, debugDiff, m_player);
			if (spawn != nullptr)
			{
				m_player->ForceInvincible = true;   /* dev: keep the room's enemies out of the test */
				spawn->Position(Vector2(m_player->X() + 300, m_player->Y() - 120));
				spawn->Initialize();
				spawn->InitialLogicDelay(0);
				spawn->SetPlayerTarget(m_player);
				spawn->SetLevelScreen(this);
				spawn->SetTerrain(&m_allTerrain);
				m_physicsManager.AddObject(spawn);
				if (!m_roomList.empty())
				{
					m_roomList[0]->DevAddEnemy(spawn);
					m_roomList[0]->DevAddDrawable(spawn);
				}
				if (rl_trace())
					fprintf(stderr, "debug enemy %d spawned at (%.0f,%.0f)\n",
						(int) type, spawn->X(), spawn->Y());
			}
		}
	}

	/* Dev/test: RL_DEBUG_LOOT drops one of every loot type on the hero,
	 * to test ItemDropObj without hunting an enemy first. */
	if (getenv("RL_DEBUG_LOOT") != nullptr)
	{
		Vector2 pos(m_player->X(), m_player->Y() - 60);
		DropItem(pos, ItemDropType::Coin, ItemDropType::CoinAmount);
		DropItem(pos, ItemDropType::MoneyBag, ItemDropType::MoneyBagAmount);
		DropItem(pos, ItemDropType::Diamond, ItemDropType::DiamondAmount);
		DropItem(pos, ItemDropType::BigDiamond, ItemDropType::BigDiamondAmount);
		DropItem(pos, ItemDropType::Health, GameEV::ITEM_HEALTHDROP_AMOUNT);
		DropItem(pos, ItemDropType::Mana, GameEV::ITEM_MANADROP_AMOUNT);
		DropItem(pos, ItemDropType::Stat_Strength, 1);
		DropItem(pos, ItemDropType::Stat_Magic, 1);
		DropItem(pos, ItemDropType::Stat_Defense, 1);
	}

	if (rl_trace())
	{
		for (const Levels::PlacedRoom &r : m_castle.rooms)
		{
			fprintf(stderr, "room %s [%d] x=%.0f y=%.0f %dx%d doors:", r.name.c_str(),
			        (int) r.levelType, r.x, r.y, r.width, r.height);
			for (const Levels::Door &d : r.doors)
				fprintf(stderr, " %s(%.0f,%.0f)%s", Levels::DoorPosName(d.pos), d.x, d.y,
				        d.attached ? "" : " CLOSED");
			fprintf(stderr, "\n");
			for (const Levels::ObjData &o : r.objs)
			{
				if ((o.type == "ObjContainer" || o.type == "PhysicsObjContainer") && !o.sprite.empty())
					fprintf(stderr, "  obj %s%s (%.0f,%.0f)\n", o.sprite.c_str(),
					        o.breakable ? " [breakable]" : "", o.x, o.y);
				if (o.type == "EnemyObj")
					fprintf(stderr, "  enemy type=%d %s (%.0f,%.0f)\n", o.enemyType,
					        o.difficulty.c_str(), o.x, o.y);
			}
		}
	}

	if (rl_trace())
		fprintf(stderr, "physics list: %d objects, player tag=%d\n",
		        m_physicsManager.NumObjects(), m_player->CollisionTypeTag());
	m_valid = true;
}

void ProceduralLevelScreen::LeaveCorpse(const DS2DEngine::GameObj *boss)
{
	if (!SpriteSystem::SpriteLibrary::ContainsSprite("EnemyFairyGhostBossCorpse_Sprite")
	    && !SpriteSystem::SpriteLibrary::LoadSheet(m_assetsDir.c_str(), "corpseSpritesheet"))
		return;
	m_corpse.reset(new DS2DEngine::ObjContainer("EnemyFairyGhostBossCorpse_Character"));
	m_corpse->Scale(boss->Scale());
	m_corpse->Flip(boss->Flip());
	m_corpse->Position(boss->Position());
}

ProceduralLevelScreen::~ProceduralLevelScreen()
{
	/* The fonts own their sheet copy (2 MB of Junicode): without this
	 * every rebuilt castle leaks them. */
	m_numberFont.Free();
	m_objFont.Free();
	delete m_objPlate;
	for (TeleporterObj *teleporter : m_teleporterList)
		delete teleporter;
	for (RandomTeleportRoom &t : m_randomTeleports)
		delete t.pad;
	for (ChestGameRoom &g : m_chestGames)
	{
		delete g.elf;
		delete g.elfIcon;
		delete g.gate.sprite;
		delete g.gate.block;
	}
	for (CarnivalRoom &c : m_carnivals)
	{
		delete c.clown;
		delete c.clownIcon;
		for (BreakableObj *target : c.targets)
		{
			m_physicsManager.RemoveObject(target);
			delete target;
		}
		delete c.rewardChest;
		for (int d = 0; d < 12; d++) delete c.daggers[d];
		for (int t = 0; t < 8; t++) delete c.targetIcons[t];
	}
	for (Carnival2Room &c : m_carnivals2)
	{
		delete c.clown;
		delete c.clownIcon;
		delete c.gate.sprite;
		delete c.gate.block;
		for (BreakableObj *target : c.targets)
		{
			m_physicsManager.RemoveObject(target);
			delete target;
		}
		delete c.rewardChest;
		for (int a = 0; a < 5; a++) delete c.axeIcons[a];
	}
	delete m_diaryArrow;
	delete m_itemIcon;
	/* The rooms with their enemies (almost 3 MB a castle: the 3DS ran out
	 * after a dozen heirs), then what the enemies may still point to */
	for (RoomObj *room : m_roomList)
		delete room;
	for (ProjectileObj *projectile : m_projectiles)
		delete projectile;
	for (ItemDropObj *item : m_itemDrops)
		delete item;
	delete m_player;
}

bool ProceduralLevelScreen::TakeTeleporterRequest()
{
	bool requested = m_teleporterRequested;
	m_teleporterRequested = false;
	return requested;
}

bool ProceduralLevelScreen::DebugBonusSpawn(int tag, float &x, float &y)
{
	for (size_t i = 0; i < m_castle.rooms.size(); i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (r.name == "Bonus" && atoi(r.tag.c_str()) == tag)
		{
			x = r.x + r.width * 0.5f;
			y = r.y + r.height - 300;   /* falls onto the room's floor */
			return true;
		}
	}
	return false;
}

/* JukeboxBonusRoom's song list (the constructor) and titles. */
static const char *const JUKEBOX_SONGS[] = { "CastleBossSong", "GardenSong", "GardenBossSong", "TowerSong",
	"TowerBossSong", "DungeonSong", "DungeonBoss", "CastleSong", "PooyanSong", "LegacySong",
	"SkillTreeSong", "TitleScreenSong", "CreditsSong", "LastBossSong", "EndSong", "EndSongDrums" };
static const char *const JUKEBOX_TITLES[] = { "Pistol Shrimp", "The Grim Outdoors", "Skin Off My Teeth", "Narwhal",
	"Lamprey", "Broadside of the Broadsword", "Mincemeat", "Trilobyte", "Poot-yan",
	"SeaSawHorse (Legacy)", "SeaSawHorse (Manor)", "Rogue Legacy", "The Fish and the Whale",
	"Rotten Legacy", "Whale. Shark.", "Whale. Shark. (Drums)" };

void ProceduralLevelScreen::RandomTeleport()
{
	/* RandomTeleportRoomObj.TeleportPlayer: any ordinary room with two
	 * doors or more; the hero lands at its first left/right/bottom
	 * door. */
	if (m_player == nullptr)
		return;
	static const char *const skipped[] = { "Boss", "Start", "Ending", "Compass", "ChallengeBoss",
		"Throne", "Tutorial", "EntranceBoss", "Bonus", "Linker", "Secret", "CastleEntrance" };
	RoomObj *dest = nullptr;
	for (int tries = 0; tries < 500 && dest == nullptr; tries++)
	{
		RoomObj *room = m_roomList[rand() % m_roomList.size()];
		bool skip = room->DoorList().size() < 2;
		for (const char *name : skipped)
			if (room->Name() == name) skip = true;
		if (skip) continue;
		dest = room;
	}
	if (dest == nullptr)
		return;
	for (const RoomObj::DoorInfo &d : dest->DoorList())
	{
		if (d.pos != Levels::DoorPos::Left && d.pos != Levels::DoorPos::Right
		    && d.pos != Levels::DoorPos::Bottom)
			continue;
		float x = d.x + d.width * 0.5f;
		float bottom = d.pos == Levels::DoorPos::Bottom ? d.y : d.y + d.height;
		Audio::PlaySound("Teleport_Disappear");
		Rectangle feet = m_player->TerrainBounds();
		m_player->X(x);
		m_player->Y(bottom - (feet.Bottom() - m_player->Y()) - 1);
		
		Audio::PlaySound("Teleport_Reappear");
		if (rl_trace())
			fprintf(stderr, "random teleport -> %s at (%.0f,%.0f)\n", dest->Name().c_str(), m_player->X(), m_player->Y());
		break;
	}
}

void ProceduralLevelScreen::CarnivalActivateTarget(CarnivalRoom &c, const Levels::PlacedRoom &r)
{
	/* ActivateTarget: cross out an icon and pay for the broken one, then
	 * slide the next in from the room's edge (faster every time). */
	const int targets = (int) c.targets.size();
	if (c.currentTarget > 0 && c.activeTarget != nullptr)
	{
		if (c.targetIcons[targets - c.currentTarget] != nullptr)
			c.targetIcons[targets - c.currentTarget]->Visible(false);
		/* GiveGold: 10 gold per target down */
		int down = 0;
		for (BreakableObj *t : c.targets)
			if (t->Broken) down++;
		if (down < targets)
			m_impactEffectPool.CarnivalGoldEffect(c.activeTarget->Position(), Vector2(m_camera.X() - 660 + 50, m_camera.Y() - 360 + 135), down);
		if (m_player->Stats() != nullptr)
			m_player->Stats()->Gold += down * 10;
		char buf[32];
		snprintf(buf, sizeof(buf), "%d %s", down * 10, Text::Loc::Get("LOC_ID_CARNIVAL_BONUS_ROOM_4"));
		AddPopup(buf, c.activeTarget->X(), c.activeTarget->Y(), 0xFFFFFF00u /* Yellow */);
	}
	if (c.currentTarget >= targets) c.activeTarget = nullptr;
	if (c.currentTarget < (int) c.targets.size())
	{
		if (c.currentTarget > 0)
			c.targetSpeed += c.targetSpeedMod;
		BreakableObj *target = c.targets[c.currentTarget];
		target->Visible(true);
		target->X(r.reversed ? r.x : r.Right());
		target->Y(r.y + r.height * 0.5f);
		c.slideFrom = target->X();
		c.slideTo = target->X() + (r.reversed ? 400.0f : -400.0f) + (rand() % 401 - 200);
		c.slideTime = 0;
		c.activeTarget = target;
		c.currentTarget++;
	}
}

void ProceduralLevelScreen::CarnivalEndGame(CarnivalRoom &c, bool won)
{
	/* EndGame: no more daggers (the hero's own spell comes back when he
	 * leaves), the camera returns, then CheckPlayerReward */
	const Levels::PlacedRoom &r = m_castle.rooms[c.room];
	c.playing = false;
	c.completed = true;
	c.won = won;
	c.endTime = 1;
	GlideCamera(r.reversed ? r.Right() - 660 : r.x + 660, 1);
	if (m_player->Stats() != nullptr) m_player->Stats()->hero.spell = 0;
}

void ProceduralLevelScreen::CarnivalReward(CarnivalRoom &c)
{
	const bool won = c.won;
	if (won)
	{
		if (m_specialDialogue.empty())
			m_specialDialogue = "CarnivalRoom1-Reward";
		if (c.rewardChest != nullptr)
		{
			c.rewardChest->Visible(true);
			m_impactEffectPool.DisplayDeathEffect(c.rewardChest->Position());
		}
	}
	else if (m_specialDialogue.empty())
		m_specialDialogue = "CarnivalRoom1-Fail";
}

bool ProceduralLevelScreen::NpcTouching(const DS2DEngine::ObjContainer *npc) const
{
	/* NpcObj.Update: near, face to face, on the ground */
	if (npc == nullptr || m_player == nullptr || !m_player->IsTouchingGround() || m_player->Flip() == npc->Flip()) return false;
	const Rectangle b = npc->Bounds();
	return (npc->Flip() == SpriteEffects::None ? m_player->X() > npc->X() : m_player->X() < npc->X())
		&& m_player->TerrainBounds().Intersects(Rectangle(b.X - 50, b.Y, b.Width + 100, b.Height));
}

void ProceduralLevelScreen::DrawTalkIcon(Camera2D *camera, const DS2DEngine::ObjContainer *npc, DS2DEngine::SpriteObj *icon)
{
	/* The bubble on the side the character looks at */
	const Rectangle b = npc->Bounds();
	const bool right = npc->Flip() == SpriteEffects::None;
	icon->Flip(right ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
	icon->Position(Vector2(right ? b.X - icon->Anchor().X : b.Right() + icon->Anchor().X, b.Y - icon->Anchor().Y + sinf(m_elapsed * 20) * 2));
	icon->Draw(camera);
}

void ProceduralLevelScreen::SwayBalloons(bool enter)
{
	/* Both galleries: a random colour each (Initialize), swaying (Update) */
	static const uint32_t COLOURS[] = { 0xFF0000, 0x0000FF, 0x008000, 0xFFFF00, 0xFFA500, 0x800080, 0xFFC0CB, 0x48D1CC, 0x6495ED };
	float offset = 2;
	for (DS2DEngine::PhysicsObjContainer *balloon : m_currentRoom->GameObjList())
	{
		if (balloon->SpriteName().compare(0, 15, "CarnivalBalloon") != 0) continue;
		const uint32_t rgb = COLOURS[rand() % 9];
		if (enter && balloon->NumChildren() > 1) balloon->GetChildAt(1)->TextureColor(Color(rgb >> 16, rgb >> 8 & 255, rgb & 255));
		balloon->Rotation(sinf(m_elapsed * offset) * offset);
		offset += 0.2f;
	}
}

void ProceduralLevelScreen::GlideCamera(float x, float duration)
{
	m_cameraOverride = true;
	m_cameraFromX = m_camera.X();
	m_cameraTargetX = x;
	m_cameraTime = 0;
	m_cameraDuration = duration;
}

void ProceduralLevelScreen::LeaveCarnival()
{
	/* OnExit of both galleries: the hero's own spell and mana come back */
	auto leave = [this](auto &c)
	{
		if (!c.entered) return;
		c.entered = c.playing = false;
		m_cameraOverride = false;
		if (m_player == nullptr || m_player->Stats() == nullptr) return;
		m_player->Stats()->hero.spell = c.storedSpell;
		m_player->CurrentMana = c.storedMana;
	};
	for (CarnivalRoom &c : m_carnivals) if (m_roomList[c.room] != m_currentRoom) leave(c);
	for (Carnival2Room &c : m_carnivals2) if (m_roomList[c.room] != m_currentRoom) leave(c);
}

void ProceduralLevelScreen::MakeGate(Gate &gate, float x, float top, bool outline)
{
	if (!SpriteSystem::SpriteLibrary::ContainsSprite("CastleEntranceGate_Sprite")) return;
	gate.top = top;
	gate.sprite = new DS2DEngine::SpriteObj("CastleEntranceGate_Sprite");
	gate.sprite->Position(Vector2(x, top));
	if (outline) gate.sprite->OutlineWidth(2);
	gate.block = new TerrainObj(GATE_WIDTH, GATE_HEIGHT);
	gate.block->Populate((int) x, (int) top, GATE_WIDTH, GATE_HEIGHT, true, true, true, true);
	m_physicsManager.AddObject(gate.block);
	m_castleTerrain.push_back(gate.block);
}

void ProceduralLevelScreen::SlideGate(Gate &gate, bool open, float duration)
{
	gate.from = gate.raised;
	gate.to = open ? (float) GATE_HEIGHT : 0;
	gate.time = 0;
	gate.duration = duration;
}

void ProceduralLevelScreen::UpdateGate(Gate &gate, float elapsed)
{
	if (gate.time < 0 || gate.sprite == nullptr) return;
	gate.time += elapsed;
	const float t = gate.time < gate.duration ? gate.time / gate.duration : 1;
	const float k = t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);   /* Quad.EaseInOut */
	gate.raised = gate.from + (gate.to - gate.from) * k;
	gate.sprite->Y(gate.top - gate.raised);
	gate.block->Populate((int) gate.sprite->X(), (int) gate.sprite->Y(), GATE_WIDTH, GATE_HEIGHT, true, true, true, true);
	if (t >= 1) gate.time = -1;
}

void ProceduralLevelScreen::DrawGate(Camera2D *camera, const Gate &gate)
{
	/* Layer -1 in the C#: behind the wall it hangs from and the floor, so
	 * only what shows in the opening (180 tall) is drawn */
	const int hidden = (int) (gate.raised + 0.5f), shown = GATE_HEIGHT - 1 - hidden;
	if (gate.sprite == nullptr || shown <= 0) return;
	const Texture *tex = SpriteSystem::SpriteLibrary::GetSprite("CastleEntranceGate_Sprite");
	Rectangle src = gate.sprite->SpriteRect();
	src.Y += hidden;
	src.Height = shown;
	const Vector2 at(gate.sprite->X(), gate.top);
	if (gate.sprite->OutlineWidth() > 0)
		for (int side = -2; side <= 2; side += 4)
			camera->Draw(tex, Vector2(at.X + side, at.Y), src, Color(0, 0, 0), 0, Vector2(0, 0), Vector2(1, 1), SpriteEffects::None);
	camera->Draw(tex, at, src, Color(255, 255, 255), 0, Vector2(0, 0), Vector2(1, 1), SpriteEffects::None);
}

void ProceduralLevelScreen::Carnival2EndGame(Carnival2Room &c)
{
	/* EndGame: the targets fade out, the hero waits for the results */
	c.playing = false;
	c.hideTime = 0;
	m_player->LockControls();
	m_player->CurrentSpeed(0);
}

void ProceduralLevelScreen::Carnival2GiveReward(Carnival2Room &c)
{
	/* GiveReward: the gold is (destroyed / 2) * 10, the gate opens, the
	 * camera comes back to the hero */
	const Levels::PlacedRoom &r = m_castle.rooms[c.room];
	const int gold = (int) (c.destroyed / 2.0f) * 10;
	c.completed = true;
	if (m_player->Stats() != nullptr) m_player->Stats()->Gold += gold;
	char buf[32];
	snprintf(buf, sizeof(buf), "%d %s", gold, Text::Loc::Get("LOC_ID_CARNIVAL_BONUS_ROOM_4"));
	AddPopup(buf, m_player->X(), m_player->Y(), 0xFFFFFF00u /* Yellow */);
	SlideGate(c.gate, true, 0.5f);
	c.gateClosed = false;
	const bool away = r.reversed ? m_player->X() > r.x + 660 : m_player->X() < r.Right() - 660;
	if (away) GlideCamera(m_player->X(), 0.5f);
	c.lockTime = away ? 0.5f : 0.001f;
	c.talkTime = 0.5f;
}

void ProceduralLevelScreen::Carnival2CheckReward(Carnival2Room &c)
{
	/* CheckPlayerReward: the chest if 10 targets or fewer remain */
	int remaining = (int) c.targets.size() - c.destroyed;
	if (remaining <= 10)
	{
		if (m_specialDialogue.empty())
			m_specialDialogue = "CarnivalRoom2-Reward";
		if (c.rewardChest != nullptr)
		{
			c.rewardChest->Visible(true);
			m_impactEffectPool.DisplayDeathEffect(c.rewardChest->Position());
		}
	}
	else if (m_specialDialogue.empty())
		m_specialDialogue = "CarnivalRoom2-Fail";
}

int ProceduralLevelScreen::TakeCarnival2Talk()
{
	int room = m_carnival2Talk;
	m_carnival2Talk = -1;
	return room;
}

bool ProceduralLevelScreen::Carnival2Completed(int room)
{
	for (Carnival2Room &c : m_carnivals2)
		if (c.room == room)
			return c.completed;
	return true;
}

void ProceduralLevelScreen::BeginCarnival2(int room)
{
	/* BeginGame: the gate opens (the axes fly over the grid), the hero
	 * casts axes with a full mana bar, and the grid fades in. */
	for (Carnival2Room &c : m_carnivals2)
	{
		if (c.room != room || m_player == nullptr) continue;
		c.playing = true;
		c.axesThrown = 0;
		c.revealTime = 0;
		c.hideTime = -1;
		c.resultTime = -1;
		for (int a = 0; a < 5; a++)
			if (c.axeIcons[a] != nullptr) c.axeIcons[a]->Visible(true);
		for (BreakableObj *target : c.targets)
		{
			target->Broken = false;
			target->Visible(true);
			target->Opacity(0);
		}
		if (m_player->Stats() != nullptr) m_player->Stats()->hero.spell = SpellType::Axe;
		m_player->CurrentMana = m_player->MaxMana();
		SlideGate(c.gate, true, 0.5f);
		c.gateClosed = false;
		break;
	}
}

bool ProceduralLevelScreen::CarnivalCompleted(int room)
{
	for (CarnivalRoom &c : m_carnivals)
		if (c.room == room)
			return c.completed;
	return true;
}

int ProceduralLevelScreen::TakeCarnivalTalk()
{
	int room = m_carnivalTalk;
	m_carnivalTalk = -1;
	return room;
}

void ProceduralLevelScreen::BeginCarnival(int room)
{
	/* BeginGame: the camera pans to the shooting range, the hero casts
	 * daggers with a full mana bar, and the first bullseye slides in. */
	for (CarnivalRoom &c : m_carnivals)
	{
		if (c.room != room || m_player == nullptr) continue;
		const Levels::PlacedRoom &r = m_castle.rooms[c.room];
		c.playing = true;
		c.spokeToNpc = true;
		c.daggersThrown = 0;
		c.currentTarget = 0;
		c.activeTarget = nullptr;
		c.targetSpeed = 200;
		c.targetMovingUp = false;
		for (int d = 0; d < 12; d++)
			if (c.daggers[d] != nullptr) c.daggers[d]->Visible(true);
		for (int t = 0; t < 8; t++)
			if (c.targetIcons[t] != nullptr) c.targetIcons[t]->Visible(true);
		for (BreakableObj *target : c.targets)
		{
			target->Broken = false;
			target->Visible(false);
		}
		if (m_player->Stats() != nullptr) m_player->Stats()->hero.spell = SpellType::Dagger;
		m_player->CurrentMana = m_player->MaxMana();
		/* the camera glides to the range */
		GlideCamera(c.lineX + (r.reversed ? -500.0f : 500.0f), 1);
		CarnivalActivateTarget(c, r);
		break;
	}
}

bool ProceduralLevelScreen::TakeChestGameTalk(int &room, int &phase)
{
	if (m_chestGameTalk < 0) return false;
	room = m_chestGameTalk;
	m_chestGameTalk = -1;
	for (ChestGameRoom &g : m_chestGames)
		if (g.room == room)
		{
			phase = g.completed ? 3 : g.paid ? 2 : 1;
			return true;
		}
	return false;
}

bool ProceduralLevelScreen::PayChestGame(int room)
{
	/* PlayChestGame: the hero pays 25% of his gold (ID = 1), the chests
	 * are shuffled - one holds three times the price - and the gate
	 * opens. */
	for (ChestGameRoom &g : m_chestGames)
	{
		if (g.room != room || m_player == nullptr || m_player->Stats() == nullptr) continue;
		int gold = m_player->Stats()->Gold;
		if (gold < 4) return false;
		int goldPaid = (int) (gold * 0.25f);
		m_player->Stats()->Gold -= goldPaid;
		g.paid = true;
		/* ShuffleChests: one random chest holds 3x the gold paid, the
		 * others stay empty; the glasses show the winner in gold. */
		int winner = rand() % g.chests.size();
		for (size_t c = 0; c < g.chests.size(); c++)
		{
			ChestObj *chest = g.chests[c];
			chest->ForcedItemType = ItemDropType::Coin;
			chest->IsEmpty = c != (size_t) winner;
			if (c == (size_t) winner)
				chest->ForcedAmount = goldPaid * 3.0f;
			chest->IsLocked = false;
			chest->TextureColor(Color(255, 255, 255));
			if (c == (size_t) winner && m_player->Stats()->SpecialItem == 8 /* Glasses */)
				chest->TextureColor(Color(255, 215, 0));
		}
		char buf[32];
		snprintf(buf, sizeof(buf), "-%d %s", goldPaid, Text::Loc::Get("LOC_ID_CARNIVAL_BONUS_ROOM_4"));
		AddPopup(buf, m_player->X(), (float) m_player->Bounds().Top(), 0xFFFFFF00u /* Yellow */);
		SlideGate(g.gate, true, 1);
		return true;
	}
	return false;
}

int ProceduralLevelScreen::TakeSpellSwap()
{
	int room = m_spellSwapRoom;
	m_spellSwapRoom = -1;
	return room;
}

void ProceduralLevelScreen::OpenLastDoor()
{
	for (size_t i = 0; i < m_roomList.size(); i++)
		if (m_roomList[i] == m_currentRoom) m_roomRenderer.SetDecorationSprite(m_castle.rooms[i], "door", "CastleDoorOpen_Sprite");
}

int ProceduralLevelScreen::CompleteSpellSwap(int roomIndex)
{
	for (SpellSwapRoom &sw : m_spellSwaps)
		if (sw.room == roomIndex && !sw.taken && sw.spell != 0)
		{
			sw.taken = true;
			sw.arrowVisible = false;
			/* The pedestal dries out like the fountain (TakeItem). */
			m_roomRenderer.SetDecorationTint(m_castle.rooms[roomIndex], "pedestal", 0xFF646464u);
			return sw.spell;
		}
	return 0;
}

int ProceduralLevelScreen::TakeSpecialItemPrayer()
{
	int room = m_specialItemPrayer;
	m_specialItemPrayer = -1;
	return room;
}

int ProceduralLevelScreen::TakeSpecialItem(int roomIndex)
{
	for (SpecialItemRoom &item : m_specialItems)
	{
		if (item.room != roomIndex || item.taken)
			continue;
		item.taken = true;
		item.arrowVisible = false;
		/* The pedestal dries out like the fountain (TakeItem). */
		m_roomRenderer.SetDecorationTint(m_castle.rooms[roomIndex], "pedestal", 0xFF646464u);
		return item.itemType;
	}
	return 0;
}

const char *ProceduralLevelScreen::JukeboxSong()
{
	if (m_player == nullptr || m_currentRoom == nullptr) return nullptr;
	/* JukeboxEnabled: the chosen song goes on through the castle, until the
	 * hero enters another area (ProceduralLevelScreen.cs line 1349) */
	if (m_jukeboxSong >= 0 && (int) m_currentRoom->LevelType() != m_jukeboxArea) m_jukeboxSong = -1;
	if (m_jukeboxSong < 0 || m_currentRoom->Name() == "Boss" || m_currentRoom->Name() == "ChallengeBoss") return nullptr;
	return JUKEBOX_SONGS[m_jukeboxSong];
}

bool ProceduralLevelScreen::TakeSpecialDialogue(std::string &name)
{
	if (m_specialDialogue.empty())
		return false;
	name = m_specialDialogue;
	m_specialDialogue.clear();
	return true;
}

void ProceduralLevelScreen::TeleportToRoom(int roomIndex)
{
	/* MapObj.TeleportPlayer: the hero lands on the destination pad,
	 * standing on the room's floor like BossRoom::Teleport. */
	for (size_t i = 0; i < m_teleporterList.size(); i++)
	{
		if (m_teleporterRoom[i] != roomIndex || m_player == nullptr)
			continue;
		TeleporterObj *teleporter = m_teleporterList[i];
		Rectangle feet = m_player->TerrainBounds();
		m_player->X(teleporter->X());
		m_player->Y(teleporter->Y() - (feet.Bottom() - m_player->Y()) - 1);
		if (rl_trace())
			fprintf(stderr, "teleported to room %d at (%.0f,%.0f)\n", roomIndex, m_player->X(), m_player->Y());
		break;
	}
}

void ProceduralLevelScreen::Update(GameTime *gameTime)
{
	if (!m_valid)
		return;
	if (m_flashTime > 0) m_flashTime -= (float) gameTime->ElapsedGameTime;
	if (m_lightning > 0)
	{
		const bool first = m_lightning > 1;
		m_lightning -= (float) gameTime->ElapsedGameTime;
		if (first && m_lightning <= 1) Audio::PlaySound("LightningClap1", "LightningClap2");
	}
	if (m_freezeTime > 0)
	{
		m_freezeTime -= (float) gameTime->ElapsedGameTime;
		return;
	}
	if (m_cameraShake) m_cameraShakeTime += (float) gameTime->ElapsedGameTime;
	if (m_morning >= 0 && m_morning < 2)
	{
		/* both in 2 s */
		m_morning = fminf(m_morning + (float) gameTime->ElapsedGameTime, 2);
		m_roomRenderer.Morning = m_morning / 2;
		for (size_t i = 0; i < m_roomList.size(); i++)
			if (m_roomList[i] == m_currentRoom) m_roomRenderer.SetDecorationOpacity(m_castle.rooms[i], "stainglass", 0.5f - 0.15f * m_morning);
	}
	m_focusAmount += (m_focused ? m_focusRate : -m_focusRate) * (float) gameTime->ElapsedGameTime;
	m_focusAmount = m_focusAmount < 0 ? 0 : m_focusAmount > 1 ? 1 : m_focusAmount;

	/* ProceduralLevelScreen.cs line 1536: room, player, then physics.
	 * The time stop spell freezes the enemies (their logic, not the
	 * physics of the projectiles). */
	if (m_currentRoom != nullptr && !m_timeStopped)
		m_currentRoom->Update(gameTime);
	else if (m_currentRoom != nullptr)
		for (size_t i = 0; i < m_currentRoom->EnemyList().size(); i++)   // frozen, but they still die
		{
			EnemyObj *enemy = m_currentRoom->EnemyList()[i];
			if (!enemy->IsKilled && !enemy->NonKillable && enemy->CurrentHealth <= 0)
				enemy->Kill(true);
		}
	if (m_player != nullptr)
		m_player->Update(gameTime);

	/* The chests: fairy chest conditions, then the "press Up" arrow and
	 * the opening (PlayerObj.cs line 2131, ported as a bounds check). */
	bool upPressed = Game::GlobalInput.JustPressed(PLAYER_UP1)
	                  || Game::GlobalInput.JustPressed(PLAYER_UP2);
	Rectangle playerBounds = m_player != nullptr ? m_player->Bounds() : Rectangle();
	Rectangle roomBounds = m_currentRoom != nullptr ? m_currentRoom->Bounds() : Rectangle();
	for (ChestObj *chest : m_chestList)
	{
		/* The carnival's reward chest is invisible until the game is
		 * won: it must not open under the Up press meant for the
		 * clown next to it (ChestObj only opens what is Visible) */
		if (!chest->Visible())
			continue;
		/* FairyChestObj checks its condition from Draw, so only in the
		 * room the hero is in (ProceduralLevelScreen.cs: CurrentRoom.Draw) */
		bool here = roomBounds.Intersects(chest->Bounds());
		if (!chest->IsFairyChest() || here)
			chest->Update(gameTime);
		if (!here)
			continue;
		if (chest->IsOpen() || chest->IsLocked || m_player == nullptr)
			continue;
		if (chest->Bounds().Intersects(playerBounds) && m_player->IsTouchingGround()
		    && !m_player->ControlsLocked)
		{
			/* FairyChestObj.CollisionResponse: only once its condition is met */
			chest->ArrowVisible = chest->CanBeOpened();
			if (upPressed)
			{
				chest->OpenChest(this, m_player);
				if (chest->IsOpen() && m_chestFlags != nullptr
				    && chest->ChestIndex < (int) m_chestFlags->size())
					(*m_chestFlags)[chest->ChestIndex] = 1;
			}
		}
	}

	/* The teleporter pads of the current room: the arrow while the hero
	 * stands on one (TeleporterObj.CollisionResponse), and Up opening
	 * the teleporter map (PlayerObj.cs line 1904). */
	for (TeleporterObj *teleporter : m_teleporterList)
	{
		if (!roomBounds.Intersects(teleporter->Bounds()))
			continue;
		if (m_player != nullptr && teleporter->Bounds().Intersects(playerBounds)
		    && m_player->IsTouchingGround() && !m_player->ControlsLocked)
		{
			teleporter->ArrowVisible = true;
			if (upPressed)
				m_teleporterRequested = true;
		}
	}

	/* The diary of the current room (DiaryRoomObj.Update): the bubble
	 * floats above it while the hero has not read it (or stands next to
	 * it), and Up reads the next journal entry. */
	m_lastElapsed = (float) gameTime->ElapsedGameTime;
	m_elapsed += m_lastElapsed;
	for (DiaryRoom &d : m_diaries)
	{
		if (m_roomList[d.room] != m_currentRoom || m_player == nullptr)
		{
			d.arrowVisible = false;
			continue;
		}
		/* DiaryRoomObj.cs line 63: the bounds widen by 50/100. */
		Rectangle b = d.bounds;
		b.X -= 50;
		b.Width += 100;
		bool touching = playerBounds.Intersects(b);
		bool maxed = m_diaryEntry != nullptr && *m_diaryEntry >= LevelEV::TOTAL_JOURNAL_ENTRIES - 1;
		if (d.entrance)   /* CastleEntranceRoomObj.cs line 296 */
		{
			maxed = false;
			d.used = m_diaryEntry != nullptr && *m_diaryEntry >= 1;
		}
		d.arrowVisible = !maxed && (!d.used || touching);
		if (!touching) d.near = false;
		else if (m_player->IsTouchingGround()) d.near = true;
		if (!touching || !m_player->IsTouchingGround() || !upPressed || !m_specialDialogue.empty())
			continue;
		/* DiaryRoomObj.cs line 71: the next entry is shown, the counter
		 * moves on and the room is completed for this castle; then Up
		 * opens the list of the entries read (DiaryEntryScreen). */
		if (!d.used && !maxed && m_diaryEntry != nullptr)
		{
			char name[24];
			snprintf(name, sizeof(name), "DiaryEntry%d", *m_diaryEntry);
			m_specialDialogue = name;
			(*m_diaryEntry)++;
			d.used = true;
		}
		else
			m_specialDialogue = "Journal";
	}

	/* The portraits: Up under the giant frame tells the ancestor's
	 * story (PortraitRoomObj.Update). */
	if (upPressed && m_player != nullptr && m_player->IsTouchingGround())
		for (PortraitRoom &p : m_portraits)
		{
			if (m_roomList[p.room] != m_currentRoom) continue;
			if (playerBounds.Intersects(p.zone) && m_specialDialogue.empty())
			{
				char name[28];
				snprintf(name, sizeof(name), "PortraitRoomText%d", p.index);
				m_specialDialogue = name;
			}
		}

	/* The vita chambers: Up at the fountain restores 30% of the hero's
	 * health and mana (VitaChamberRoomObj.Update), then it dries out. */
	for (VitaRoom &v : m_vitas)
	{
		if (m_roomList[v.room] != m_currentRoom || m_player == nullptr || v.used)
		{
			v.arrowVisible = false;
			continue;
		}
		bool touching = playerBounds.Intersects(v.bounds);
		v.arrowVisible = touching && m_player->IsTouchingGround();
		if (rl_trace() && v.arrowVisible)
			fprintf(stderr, "vita arrow: player=(%.0f,%.0f)\\n", m_player->X(), m_player->Y());
		if (!v.arrowVisible || !upPressed)
			continue;
		/* GameEV.ROOM_VITA_CHAMBER_REGEN_AMOUNT */
		int healthGain = (int) (m_player->MaxHealth() * GameEV::ROOM_VITA_CHAMBER_REGEN_AMOUNT);
		int manaGain = (int) (m_player->MaxMana() * GameEV::ROOM_VITA_CHAMBER_REGEN_AMOUNT);
		m_player->CurrentHealth += healthGain;
		m_player->CurrentMana += manaGain;
		Audio::PlaySound("Collect_Mana");
		if (rl_trace())
			fprintf(stderr, "vita heal: +%d hp +%d mp\n", healthGain, manaGain);
		char buf[48];
		snprintf(buf, sizeof(buf), "%d %s", healthGain, Text::Loc::Get("LOC_ID_ITEM_DROP_OBJ_2"));
		AddPopup(buf, m_player->X(), (float) playerBounds.Top() - 30, 0xFF7CFC00u /* LawnGreen */);
		snprintf(buf, sizeof(buf), "%d %s", manaGain, Text::Loc::Get("LOC_ID_ITEM_DROP_OBJ_3"));
		AddPopup(buf, m_player->X(), (float) playerBounds.Top(), 0xFF6495EDu /* CornflowerBlue */);
		v.used = true;
		v.arrowVisible = false;
		m_roomRenderer.SetDecorationTint(m_castle.rooms[v.room], "fountain", 0xFF646464u /* (100,100,100) */);
	}

	/* The special item rooms (SpecialItemRoomObj): the item is rolled once
	 * the hero's traits and carried item are known (RandomizeItem), then
	 * Up at the pedestal prays for it. */
	for (SpecialItemRoom &item : m_specialItems)
	{
		if (m_roomList[item.room] != m_currentRoom || m_player == nullptr)
		{
			item.arrowVisible = false;
			continue;
		}
		if (item.itemType == 0 && m_player->Stats() != nullptr && !item.taken)
		{
			const Save::GameState *stats = m_player->Stats();
			const Lineage::Heir &hero = stats->hero;
			bool vision = hero.HasTrait(TraitType::NearSighted) || hero.HasTrait(TraitType::FarSighted)
				|| hero.HasTrait(TraitType::Vertigo) || hero.HasTrait(TraitType::ColorBlind)
				|| hero.HasTrait(TraitType::Nostalgic);
			/* GetRandomItem: the tokens of the beaten bosses join in once
			 * the castle has been beaten (they unlock the rematches) */
			std::vector<uint8_t> possible;
			for (int i = 1; i < SpecialItemType::Total; i++) possible.push_back((uint8_t) i);
			if (stats->TimesCastleBeaten > 0)
			{
				auto token = [&](bool available, int type, int count) { if (available) possible.insert(possible.end(), count, (uint8_t) type); };
				token(stats->EyeballBossBeaten && !stats->ChallengeEyeballUnlocked && !stats->ChallengeEyeballBeaten, SpecialItemType::EyeballToken, 2);
				token(stats->FairyBossBeaten && !stats->ChallengeSkullUnlocked && !stats->ChallengeSkullBeaten, SpecialItemType::SkullToken, 2);
				token(stats->FireballBossBeaten && !stats->ChallengeFireballUnlocked && !stats->ChallengeFireballBeaten, SpecialItemType::FireballToken, 2);
				token(stats->BlobBossBeaten && !stats->ChallengeBlobUnlocked && !stats->ChallengeBlobBeaten, SpecialItemType::BlobToken, 3);
				token(stats->ChallengeEyeballBeaten && stats->ChallengeSkullBeaten && stats->ChallengeFireballBeaten && stats->ChallengeBlobBeaten
				      && !stats->ChallengeLastBossUnlocked && !stats->ChallengeLastBossBeaten, SpecialItemType::LastBossToken, 5);
			}
			do   /* never what he carries */
				item.itemType = vision && rand() % 100 < 30 ? (uint8_t) SpecialItemType::Glasses : possible[rand() % possible.size()];
			while (item.itemType == stats->SpecialItem);
		}
		item.arrowVisible = !item.taken && item.itemType != 0
			&& playerBounds.Intersects(item.bounds) && m_player->IsTouchingGround();
		if (item.arrowVisible && upPressed && m_specialItemPrayer < 0)
			m_specialItemPrayer = item.room;
	}

	/* The spell swap rooms: the spell is rolled from the hero's class
	 * once known (RandomizeItem), Up takes it right away - no dialogue
	 * (SpellSwapRoomObj.Update). */
	for (SpellSwapRoom &sw : m_spellSwaps)
	{
		if (m_roomList[sw.room] != m_currentRoom || m_player == nullptr)
		{
			sw.arrowVisible = false;
			continue;
		}
		if (sw.spell == 0 && !sw.taken && m_player->Stats() != nullptr)
		{
			const Save::GameState *stats = m_player->Stats();
			uint8_t cls = stats->hero.classType;
			if (cls == ClassType::Dragon)
				sw.spell = SpellType::DragonFire;
			else if (cls == ClassType::Traitor)
				sw.spell = SpellType::RapidDagger;
			else
			{
				std::vector<uint8_t> list = Lineage::Generator::GetSpellList(cls);
				do
				{
					sw.spell = list.empty() ? (int) SpellType::Dagger : list[rand() % list.size()];
				}
				while (stats->hero.HasTrait(TraitType::Savant)
					&& (sw.spell == SpellType::Translocator || sw.spell == SpellType::TimeStop
					 || sw.spell == SpellType::DamageShield));
				/* never the spell the hero already casts */
				if (sw.spell == stats->hero.spell)
					sw.spell = list.empty() ? (int) SpellType::Dagger
						: list[(rand() + 1) % list.size()];
				if (sw.spell == stats->hero.spell)
					sw.spell = SpellType::Dagger;
			}
		}
		sw.arrowVisible = !sw.taken && sw.spell != 0
			&& playerBounds.Intersects(sw.bounds) && m_player->IsTouchingGround();
		if (sw.arrowVisible && upPressed && m_spellSwapRoom < 0)
			m_spellSwapRoom = sw.room;
	}

	/* The elf's chest game: while the game is on the hero stays in the
	 * room, and the first opened chest ends it (ChestBonusRoomObj.Update).
	 * Up at the elf talks to him (HandleInput). */
	for (ChestGameRoom &g : m_chestGames)
	{
		if (m_roomList[g.room] != m_currentRoom || m_player == nullptr)
		{
			g.elfTouching = false;
			continue;
		}
		const Levels::PlacedRoom &r = m_castle.rooms[g.room];
		if (g.paid && !g.completed)
		{
			/* The hero cannot leave while the game is on */
			if (!r.reversed && m_player->X() < r.x + 50) m_player->X(r.x + 50);
			else if (r.reversed && m_player->X() > r.Right() - 50) m_player->X(r.Right() - 50);
			int open = 0;
			bool lost = false;
			for (ChestObj *chest : g.chests)
			{
				if (chest->IsOpen()) open++;
				if (chest->IsEmpty && chest->IsOpen()) lost = true;
			}
			if (open >= 1)
			{
				for (ChestObj *chest : g.chests) chest->IsLocked = true;
				g.completed = true;
				if (m_specialDialogue.empty())
					m_specialDialogue = lost ? "ChestBonusRoom1-Lost" : "ChestBonusRoom1-Won";
			}
		}
		UpdateGate(g.gate, (float) gameTime->ElapsedGameTime);
		/* The elf's talk icon, and Up talking to him */
		g.elfTouching = NpcTouching(g.elf);
		if (g.elfTouching && upPressed && m_chestGameTalk < 0)
			m_chestGameTalk = g.room;
	}

	/* The arena rooms: all enemies dead -> the gold chest fades in and
	 * unlocks (ArenaBonusRoom.Update / DisplayChest). */
	for (ArenaRoom &a : m_arenas)
	{
		if (a.revealed || a.chest == nullptr || a.chest->IsOpen()) continue;
		if (m_roomList[a.room] == m_currentRoom && m_roomList[a.room]->ActiveEnemies() == 0)
		{
			a.revealed = true;
			a.revealTime = 0;
		}
	}
	if (m_currentRoom != nullptr)
		for (ArenaRoom &a : m_arenas)
			if (a.revealed && a.chest != nullptr && !a.chest->IsOpen() && a.chest->Opacity() < 1)
			{
				a.revealTime += (float) gameTime->ElapsedGameTime;
				float t = a.revealTime / 2;   /* the C# fades and rises over 2 s */
				if (t > 1) t = 1;
				a.chest->Opacity(t);
				if (t >= 1) a.chest->IsLocked = false;
			}

	/* The shooting gallery (CarnivalShoot1BonusRoom.Update): the hero is
	 * confined behind the chain line, the current bullseye bobs faster
	 * and faster, each broken one pays 10 gold per target down and
	 * starts the next, and the game ends at twelve daggers or eight
	 * bullseyes. */
	for (CarnivalRoom &c : m_carnivals)
	{
		if (m_roomList[c.room] != m_currentRoom || m_player == nullptr)
		{
			c.clownTouching = false;
			continue;
		}
		const Levels::PlacedRoom &r = m_castle.rooms[c.room];
		if (!c.entered)
		{
			/* OnEnter: the camera stays on the clown's side */
			c.entered = true;
			c.storedSpell = m_player->Stats() != nullptr ? m_player->Stats()->hero.spell : 0;
			c.storedMana = m_player->CurrentMana;
			GlideCamera(r.reversed ? r.Right() - 660 : r.x + 660, 0);
			SwayBalloons(true);
		}
		SwayBalloons(false);
		if (c.endTime > 0 && (c.endTime -= (float) gameTime->ElapsedGameTime) <= 0) CarnivalReward(c);
		/* The confinement bounds */
		if (!r.reversed)
		{
			if (m_player->X() >= c.lineX - 150) m_player->X(c.lineX - 150);
			if (m_player->X() > r.Right() - 1320) m_player->X(r.Right() - 1320);
		}
		else
		{
			if (m_player->X() < c.lineX + 150) m_player->X(c.lineX + 150);
			if (m_player->X() < r.x + 1320) m_player->X(r.x + 1320);
		}
		if (c.playing)
		{
			if (r.reversed ? m_player->X() > m_camera.X() + 660 : m_player->X() < m_camera.X() - 660)
				m_player->X(m_camera.X() + (r.reversed ? 660 : -660));
			/* The daggers: each throw (the hero casts before this update:
			 * his spell delay has just restarted) counts, mana refilled */
			bool thrown = m_player->SpellCastDelay() > c.lastCastDelay + 0.001f;
			c.lastCastDelay = m_player->SpellCastDelay();
			if (thrown)
			{
				c.daggersThrown++;
				m_player->CurrentMana = m_player->MaxMana();
				if (c.daggersThrown <= 12 && c.daggers[c.daggersThrown - 1] != nullptr)
					c.daggers[12 - c.daggersThrown]->Visible(false);
				if (c.daggersThrown > 12 && m_player->Stats() != nullptr)
					m_player->Stats()->hero.spell = 0;   /* out of daggers */
			}
			/* The current bullseye slides in, then bobs up and down */
			BreakableObj *target = c.activeTarget;
			if (target != nullptr && c.slideTime < 2)
			{
				c.slideTime += (float) gameTime->ElapsedGameTime;
				float t = c.slideTime / 2;
				if (t > 1) t = 1;
				t = 1 - (1 - t) * (1 - t);   /* Quad.EaseOut */
				target->X(c.slideFrom + (c.slideTo - c.slideFrom) * t);
			}
			if (rl_trace() && target != nullptr)
			{
				static int n = 0;
				if (n++ % 60 == 0)
					fprintf(stderr, "carnival target %d at %.0f,%.0f visible %d broken %d, camera %.0f,%.0f, room %.0f..%.0f\n", c.currentTarget,
					        target->X(), target->Y(), (int) target->Visible(), (int) target->Broken, m_camera.X(), m_camera.Y(), r.x, r.Right());
			}
			if (target != nullptr && !target->Broken)
			{
				float elapsed = (float) gameTime->ElapsedGameTime;
				Rectangle b = target->Bounds();
				if (c.targetMovingUp && b.Y > r.y + 80)
					target->Y(target->Y() - elapsed * c.targetSpeed);
				else if (c.targetMovingUp)
				{
					target->Y(target->Y() + elapsed * c.targetSpeed);
					c.targetMovingUp = false;
				}
				if (!c.targetMovingUp && b.Y + b.Height < r.y + r.height - 140)
					target->Y(target->Y() + elapsed * c.targetSpeed);
				else if (!c.targetMovingUp)
				{
					target->Y(target->Y() - elapsed * c.targetSpeed);
					c.targetMovingUp = true;
				}
			}
			int activeTargets = 0;
			for (BreakableObj *t : c.targets)
				if (!t->Broken) activeTargets++;
			bool projectilesFlying = false;
			for (ProjectileObj *proj : m_projectiles)
				if (!proj->IsKilled && proj->SourcePlayer != nullptr) projectilesFlying = true;
			if ((c.daggersThrown >= 12 && !projectilesFlying && activeTargets > 0) || activeTargets == 0)
				CarnivalEndGame(c, activeTargets == 0);
			/* The next bullseye slides in when the current one breaks */
			if (target != nullptr && target->Broken)
				CarnivalActivateTarget(c, r);
		}
		/* The clown: the offer, or the end talk */
		c.clownTouching = !c.playing && NpcTouching(c.clown);
		if (c.clownTouching && upPressed && m_carnivalTalk < 0 && (c.completed || !c.spokeToNpc))
			m_carnivalTalk = c.room;
	}

	/* The second gallery: five axes into the 10x10 grid (HandleInput and
	 * Update of CarnivalShoot2BonusRoom). */
	for (Carnival2Room &c : m_carnivals2)
	{
		if (m_roomList[c.room] != m_currentRoom || m_player == nullptr)
		{
			c.clownTouching = false;
			continue;
		}
		if (!c.entered)
		{
			c.entered = true;
			c.storedSpell = m_player->Stats() != nullptr ? m_player->Stats()->hero.spell : 0;
			c.storedMana = m_player->CurrentMana;
			SwayBalloons(true);
		}
		SwayBalloons(false);
		/* the axes: each spell press throws one, mana refilled */
		const bool thrown = m_player->SpellCastDelay() > c.lastCastDelay + 0.001f;   /* the hero casts before this update */
		c.lastCastDelay = m_player->SpellCastDelay();
		if (c.playing && c.gateClosed && thrown)
		{
			c.axesThrown++;
			m_player->CurrentMana = m_player->MaxMana();
			if (c.axesThrown <= 5 && c.axeIcons[5 - c.axesThrown] != nullptr)
				c.axeIcons[5 - c.axesThrown]->Visible(false);
			if (c.axesThrown > 5 && m_player->Stats() != nullptr)
				m_player->Stats()->hero.spell = 0;
		}
		/* the targets' fade-in (staggered, BeginGame) and fade-out (EndGame) */
		if (c.revealTime >= 0)
		{
			c.revealTime += (float) gameTime->ElapsedGameTime;
			for (size_t t = 0; t < c.targets.size(); t++)
			{
				float alpha = (c.revealTime - (float) t * 0.01f) / 0.5f;
				if (c.hideTime >= 0)
					alpha = 1 - c.hideTime / 0.5f;
				if (alpha < 0) alpha = 0;
				if (alpha > 1) alpha = 1;
				c.targets[t]->Opacity(alpha);
			}
		}
		if (c.hideTime >= 0)
			c.hideTime += (float) gameTime->ElapsedGameTime;
		if (c.resultTime >= 0)
			c.resultTime += (float) gameTime->ElapsedGameTime;
		UpdateGate(c.gate, (float) gameTime->ElapsedGameTime);
		const Levels::PlacedRoom &r = m_castle.rooms[c.room];
		/* CarnivalShoot2BonusRoom.cs line 396: past the gate, it comes down
		 * behind the hero and the camera goes to the grid */
		if (c.playing && !c.gateClosed && c.gate.sprite != nullptr
		    && (r.reversed ? m_player->X() < c.gate.sprite->X() : m_player->X() > c.gate.sprite->X() + GATE_WIDTH))
		{
			SlideGate(c.gate, false, 0.5f);
			c.gateClosed = true;
			m_player->LockControls();
			m_player->CurrentSpeed(0);
			m_player->AccelerationX(0);
			c.lockTime = 0.5f;
			GlideCamera(r.reversed ? r.x + 660 : r.Right() - 660, 1);
		}
		if (c.lockTime > 0 && (c.lockTime -= (float) gameTime->ElapsedGameTime) <= 0)
		{
			m_player->UnlockControls();
			if (c.completed) m_cameraOverride = false;
		}
		if (c.talkTime > 0 && (c.talkTime -= (float) gameTime->ElapsedGameTime) <= 0) Carnival2CheckReward(c);
		if (c.playing && !r.reversed && m_player->X() < r.x + 10) m_player->X(r.x + 10);
		else if (c.playing && r.reversed && m_player->X() > r.Right() - 10) m_player->X(r.Right() - 10);
		/* count the destroyed targets; end the game */
		c.destroyed = 0;
		for (BreakableObj *target : c.targets)
			if (target->Broken) c.destroyed++;
		if (rl_trace())
		{
			static int n = 0;
			const BreakableObj *t = c.targets.empty() ? nullptr : c.targets[55];
			if (n++ % 60 == 0 && t != nullptr)
				fprintf(stderr, "carnival2 shots %d playing %d thrown %d down %d reveal %.2f hide %.2f result %.2f target %.0f,%.0f vis %d op %.2f bounds %d,%d %dx%d\n", (int) m_projectiles.size(), (int) c.playing, c.axesThrown, c.destroyed,
				        c.revealTime, c.hideTime, c.resultTime, t->X(), t->Y(), (int) t->Visible(), t->Opacity(), t->Bounds().X, t->Bounds().Y, t->Bounds().Width, t->Bounds().Height);
		}
		bool projectilesFlying = false;
		for (ProjectileObj *proj : m_projectiles)
			if (!proj->IsKilled && proj->SourcePlayer != nullptr) projectilesFlying = true;
		if (c.playing && c.revealTime > 1
		    && ((c.axesThrown >= 5 && !projectilesFlying) || c.destroyed >= 100))
			Carnival2EndGame(c);
		if (c.hideTime >= 0.5f && c.resultTime < 0)
			c.resultTime = 0;   /* the results show once the targets faded */
		if (c.resultTime >= 1.5f && !c.completed) Carnival2GiveReward(c);
		/* the clown: the offer, or the end talk */
		c.clownTouching = !c.playing && NpcTouching(c.clown);
		if (c.clownTouching && upPressed && m_carnival2Talk < 0)
			m_carnival2Talk = c.room;
	}

	/* The random teleport pads: the arrow while the hero stands on one,
	 * Up throws him into a random ordinary room. */
	m_randomArrow = false;
	for (RandomTeleportRoom &t : m_randomTeleports)
	{
		if (m_roomList[t.room] != m_currentRoom || m_player == nullptr)
			continue;
		if (t.pad->Bounds().Intersects(playerBounds) && m_player->IsTouchingGround())
		{
			m_randomArrow = true;   /* drawn like the teleporters' arrow */
			if (upPressed)
				RandomTeleport();
		}
	}

	/* The jukebox: Up plays the next song (JukeboxBonusRoom.Update),
	 * with the "Now Playing" text for a few seconds. */
	for (JukeboxRoom &j : m_jukeboxes)
	{
		if (m_roomList[j.room] != m_currentRoom || m_player == nullptr)
		{
			j.arrowVisible = false;
			continue;
		}
		j.arrowVisible = playerBounds.Intersects(j.bounds);
		j.titleTime -= (float) gameTime->ElapsedGameTime;
		/* AnimateJukebox: a note at each swing of the box */
		j.noteTime -= (float) gameTime->ElapsedGameTime;
		if (j.playing >= 0 && j.noteTime <= 0)
		{
			j.noteTime = 0.4f;
			m_impactEffectPool.DisplayMusicNote(Vector2(j.bounds.X + j.bounds.Width * 0.5f + rand() % 41 - 20, (float) j.bounds.Top() + rand() % 21));
		}
		if (j.arrowVisible && m_player->IsTouchingGround() && upPressed)
		{
			j.playing = m_jukeboxSong = j.songIndex;
			m_jukeboxArea = (int) m_currentRoom->LevelType();
			j.songIndex = (j.songIndex + 1) % 16;
			j.titleTime = 2.7f;   /* the C# tweens: in 0.5s, out from 2.2s */
		}
	}

	/* m_projectileManager.Update(gameTime): move the projectiles and
	 * destroy the dead or out-of-play ones. */
	for (size_t i = 0; i < m_projectiles.size(); )
	{
		ProjectileObj *proj = m_projectiles[i];
		if (m_timeStopped && proj->Source != nullptr && !proj->IsKilled)
		{
			i++;   /* the enemies' shots hang in the air during the time stop */
			continue;
		}
		if (proj->WrapProjectile && m_currentRoom != nullptr)
		{
			const Rectangle room = m_currentRoom->Bounds();
			if (proj->X() < room.X) proj->X((float) room.Right());
			else if (proj->X() > room.Right()) proj->X((float) room.X);
		}
		proj->Update(gameTime);
		if (rl_hits())
			fprintf(stderr, "projupd: %s spell=%d x=%.0f y=%.0f killed=%d alive=%d\n",
			        proj->SpriteName().c_str(), (int) proj->Spell, proj->X(), proj->Y(),
			        (int) proj->IsKilled, (int) proj->IsAlive);
		Rectangle level = m_currentRoom != nullptr
		    ? m_currentRoom->Bounds()
		    : Rectangle(-100000, -100000, 200000, 200000);
		/* ProjectileManager.cs line 285: 200 outside the room (not above it) */
		const Rectangle shot = proj->Bounds();
		bool outOfPlay = shot.Left() < level.X - 200 || shot.Right() > level.Right() + 200 || shot.Bottom() > level.Bottom() + 200;
		if (!proj->Held && (proj->IsKilled || (!proj->IgnoreBoundsCheck && outOfPlay)))
		{
			if (proj->IsKilled && proj->DestroyAnimation != 0 && proj->NumChildren() > 0)
			{
				GameObj *sprite = proj->GetChildAt(0);
				/* ProjectileObj.cs lines 505 and 547 */
				const float away = m_player != nullptr ? hypotf(proj->X() - m_player->X(), proj->Y() - m_player->Y()) : 0;
				if (sprite->SpriteName() == "HomingProjectile_Sprite") Audio::PlaySound3D(away, "MissileExplosion_01", "MissileExplosion_02");
				else if (sprite->SpriteName() == "WizardIceProjectile_Sprite")
					Audio::PlaySound3D(away, "Ice_Wizard_Break_01", "Ice_Wizard_Break_02", "Ice_Wizard_Break_03");
				m_impactEffectPool.ProjectileDestroyed(sprite->SpriteName(), proj->Position(), proj->Scale(), proj->Rotation(),
				                                       proj->Flip(), sprite->TextureColor(), proj->DestroyAnimation == 2);
			}
			m_physicsManager.RemoveObject(proj);
			proj->IsAlive = false;
			delete proj;
			m_projectiles.erase(m_projectiles.begin() + i);
		}
		else
			i++;
	}

	/* Only simulate the objects near the current room (performance: the
	 * pair pass is O(n*n) and a castle has thousands of walls). */
	if (m_currentRoom != nullptr)
	{
		Rectangle b = m_currentRoom->Bounds();
		/* The current room and a margin for the doorways: the rooms
		 * around wait until the hero walks in */
		m_physicsManager.SetActiveBounds(Rectangle(b.X - 300, b.Y - 300,
		                                          b.Width + 2 * 300, b.Height + 2 * 300));
	}

	/* The loot (PlayerObj.cs line 2110: the pickup on contact). */
	for (size_t i = 0; i < m_itemDrops.size(); )
	{
		ItemDropObj *item = m_itemDrops[i];
		/* Update() runs the physics (the gravity pulls the drop down);
		 * the pickup check is a simple bounds overlap. */
		item->Update(gameTime);
		item->ObjContainer::Update(gameTime);
		if (item->CollectionCounter > 0)
			item->CollectionCounter -= (float) gameTime->ElapsedGameTime;
		bool collected = false;
		if (m_player != nullptr && item->IsCollectable())
		{
			Rectangle dropBounds = item->Bounds();
			Rectangle playerBounds = m_player->Bounds();
			if (dropBounds.Intersects(playerBounds))
			{
				item->GiveReward(m_player);
				if (!item->PopupText.empty())
				{
					uint32_t argb = ((uint32_t) item->PopupColour.A << 24)
					              | ((uint32_t) item->PopupColour.R << 16)
					              | ((uint32_t) item->PopupColour.G << 8)
					              | item->PopupColour.B;
					m_popups.push_back({item->PopupText, item->X(), (float) item->Bounds().Top(), 0, argb});
				}
				Audio::PlaySound({ "CoinDrop1", "CoinDrop2", "CoinDrop3", "CoinDrop4", "CoinDrop5" });
				collected = true;
			}
		}
		bool outOfPlay = false;
		if (m_currentRoom != nullptr)
		{
			Rectangle b2 = m_currentRoom->Bounds();
			outOfPlay = item->Y() > b2.Bottom() + 300;
		}
		if (collected || outOfPlay)
		{
			m_physicsManager.RemoveObject(item);
			delete item;
			m_itemDrops.erase(m_itemDrops.begin() + i);
		}
		else
			i++;
	}
	for (size_t i = 0; i < m_delayedDrops.size(); )
	{
		DelayedDrop &d = m_delayedDrops[i];
		d.delay -= (float) gameTime->ElapsedGameTime;
		if (d.delay <= 0)
		{
			DelayedDrop due = d;
			m_delayedDrops.erase(m_delayedDrops.begin() + i);
			DropItem(due.position, due.type, due.amount);
		}
		else
			i++;
	}
	/* Dev/test (RL_DEBUG_EFFECTS): every effect in turn beside the hero */
	static const bool parade = getenv("RL_DEBUG_EFFECTS") != nullptr;
	if (parade && m_player != nullptr)
	{
		static int frame = 0;
		if (frame++ % 60 == 0)
		{
			ImpactEffectPool &fx = m_impactEffectPool;
			const Vector2 at = m_player->Position() + Vector2(160, -60);
			switch (frame / 60 % 20)
			{
			case 0: fx.DisplayEnemyImpactEffect(at); break;
			case 1: fx.DisplayBlockImpactEffect(at, Vector2(2, 2)); break;
			case 2: fx.DisplayDeathEffect(at); break;
			case 3: fx.DisplaySpawnEffect(at); break;
			case 4: for (int i = 0; i < 4; i++) fx.DisplayChestSparkleEffect(at, i * 0.1f); break;
			case 5: fx.DisplayDoubleJumpEffect(at); break;
			case 6: fx.DisplayDashEffect(at, false); break;
			case 7: fx.DisplayDustEffect(at); break;
			case 8: fx.DisplayExplosionEffect(at); break;
			case 9: fx.StartInverseEmit(at); break;
			case 10: fx.BlackSmokeEffect(m_player); break;
			case 11: fx.CrowDestructionEffect(at); break;
			case 12: fx.SpellCastEffect(at, 0, false); break;
			case 13: fx.DestroyFireballBoss(at); break;
			case 14: fx.AssassinCastEffect(at); break;
			case 15: fx.NinjaDisappearEffect(m_player); break;
			case 16: fx.DisplayFusRoDahText(at); break;
			case 17: fx.DisplayMusicNote(at); fx.DisplayQuestionMark(at + Vector2(80, 0)); break;
			case 18: for (int i = 0; i < 4; i++) { fx.DisplayIceParticleEffect(m_player); fx.DisplayFireParticleEffect(m_player); } break;
			default: for (int i = 0; i < 6; i++) fx.DisplayEarthParticleEffect(m_player); break;
			}
		}
	}
	m_impactEffectPool.Update(gameTime);
	/* The objective plate's slide: Back.EaseOut in, Back.EaseIn out, 0.5 s */
	if (m_objSliding)
	{
		m_objTime += gameTime->ElapsedGameTime;
		float t = (float) ((m_objTime - m_objSlideStart) / 0.5);
		if (t >= 1) { t = 1; m_objSliding = false; }
		const float s = 1.70158f, u = t - 1;
		const float k = m_objShown ? u * u * ((s + 1) * u + s) + 1 : t * t * ((s + 1) * t - s);
		m_objX = m_objSliding ? m_objSlideFrom + (m_objSlideTo - m_objSlideFrom) * k : m_objSlideTo;
	}
	/* The floating pickup texts (TextManager.DisplayNumberStringText). */
	for (size_t i = 0; i < m_popups.size(); )
	{
		m_popups[i].timer += (float) gameTime->ElapsedGameTime;
		if (m_popups[i].timer >= 0.7f)
			m_popups.erase(m_popups.begin() + i);
		else
			i++;
	}

	m_physicsManager.Update(gameTime);
	if (m_currentRoom != nullptr)
		for (ItemDropObj *item : m_itemDrops)
			item->LandOnSlopes(m_currentRoom->SlopeList());

	if (rl_trace())
		fprintf(stderr, "t: room=%s sprite=%s x=%.0f y=%.0f ground=%d\n",
		        m_currentRoom->Name().c_str(), m_player->SpriteName().c_str(), m_player->X(), m_player->Y(),
		        (int) m_player->m_isTouchingGround);

	/* Only check for room transitions if the player steps out of the
	 * camera zone (ProceduralLevelScreen.cs line 1547). */
	if (!CollisionMath::Intersects(Rectangle((int) m_player->X(), (int) m_player->Y(), 1, 1),
	                               m_camera.Bounds()))
		CheckForRoomTransition();

	UpdateCamera();
}

void ProceduralLevelScreen::InitializeChests()
{
	/* ProceduralLevelScreen.cs line 742: the chest colour roll and level,
	 * then the recentring (their anchors moved in the spritesheet). */
	if (m_chestFlags != nullptr && m_chestFlags->size() < m_chestList.size())
		m_chestFlags->resize(m_chestList.size(), 0);
	for (size_t i = 0; i < m_chestList.size(); i++)
	{
		ChestObj *chest = m_chestList[i];
		chest->ChestIndex = (int) i;

		if (chest->IsFairyChest())
		{
			((FairyChestObj *) chest)->SetConditionType();
		}
		else
		{
			/* Turning the chest into a brown, silver or gold chest
			 * (GameEV.CHEST_TYPE_CHANCE). */
			int chestRoll = rand() % 100 + 1, chestType = 0;
			for (int j = 0; j < 3; j++)
			{
				chestType += GameEV::CHEST_TYPE_CHANCE[j];
				if (chestRoll <= chestType)
				{
					if (j == 0)
						chest->SetChestType(ChestType::Brown);
					else if (j == 1)
						chest->SetChestType(ChestType::Silver);
					else
						chest->SetChestType(ChestType::Gold);
					break;
				}
			}
		}

		/* The room object coordinates are the chest's top-left corner
		 * (ProceduralLevelScreen.cs lines 804-806). */
		chest->X(chest->X() + chest->Width() * 0.5f);
		chest->Y(chest->Y() + 60);   /* the height of a tile */
		chest->UpdateCollisionBoxes();

		/* Chests opened in a previous run stay open (save.chestsOpened). */
		if (m_chestFlags != nullptr && i < m_chestFlags->size()
		    && (*m_chestFlags)[i] != 0)
			chest->ForceOpen();
	}

	if (rl_trace())
	{
		fprintf(stderr, "chests: %d\n", (int) m_chestList.size());
		for (ChestObj *chest : m_chestList)
			fprintf(stderr, "  chest %d type=%d level=%d fairy=%d (%.0f,%.0f)%s\n",
			        chest->ChestIndex, (int) chest->ChestType(), chest->Level,
			        (int) chest->IsFairyChest(), chest->X(), chest->Y(),
			        chest->IsOpen() ? " OPEN" : "");
	}
}

void ProceduralLevelScreen::DebugOpenChest(const char *arg)
{
	/* Dev/test: opens a chest to test the loot without walking to it:
	 * the chest index (default 0), optionally followed by "p" (force a
	 * blueprint) or "s" (force a stat drop). Called by GameFlow once the
	 * player stats are set (GivePrint/GiveStatDrop need them). */
	if (m_chestList.empty())
		return;
	int index = atoi(arg);
	if (index < 0 || index >= (int) m_chestList.size())
		index = 0;
	ChestObj *chest = m_chestList[index];
	size_t len = strlen(arg);
	if (len > 0 && arg[len - 1] == 'p')
		chest->ForcedItemType = ItemDropType::Blueprint;
	else if (len > 0 && arg[len - 1] == 's')
		chest->ForcedItemType = ItemDropType::Stat_Strength;
	chest->OpenChest(this, m_player);
	/* Count it as opened, like the real opening path does. */
	if (chest->IsOpen() && m_chestFlags != nullptr
	    && chest->ChestIndex < (int) m_chestFlags->size())
		(*m_chestFlags)[chest->ChestIndex] = 1;
}

void ProceduralLevelScreen::UpdateCamera()
{
	/* ProceduralLevelScreen.cs line 1621 (UpdateCamera). */
	if (m_cameraOverride)
	{
		/* The galleries: CameraLockedToPlayer = false, the camera glides
		 * to its post (Quad.EaseInOut). */
		m_cameraTime += (float) m_lastElapsed;
		const float t = m_cameraTime < m_cameraDuration ? m_cameraTime / m_cameraDuration : 1;
		const float k = t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);
		m_camera.X(m_cameraFromX + (m_cameraTargetX - m_cameraFromX) * k);
		if (m_player != nullptr)
			m_camera.Y(m_player->Position().Y + GlobalEV::Camera_YOffset);
	}
	if (!m_cameraOverride && m_player != nullptr)
	{
		m_camera.X(m_player->Position().X + GlobalEV::Camera_XOffset);
		m_camera.Y(m_player->Position().Y + GlobalEV::Camera_YOffset);
	}
	if (m_focusAmount > 0)
	{
		// Quad.EaseInOut
		const float t = m_focusAmount, k = t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);
		m_camera.Position(m_camera.Position() + (m_focus - m_camera.Position()) * k);
	}
	/* LastBossRoom.Update: 5 to the left and back every 0.03 s */
	if (m_cameraShake && (int) (m_cameraShakeTime / 0.03f) % 2 == 0) m_camera.X(m_camera.X() - 5);

	if (m_currentRoom != nullptr)
	{
		Rectangle cb = m_camera.Bounds();
		Rectangle rb = m_currentRoom->Bounds();

		/* Constrain the X axis of the camera to the current room. */
		if (cb.Width < m_currentRoom->Width())
		{
			if (cb.Left() < rb.Left())
				m_camera.X((float) (rb.Left() + cb.Width * 0.5f));
			else if (cb.Right() > rb.Right())
				m_camera.X((float) (rb.Right() - cb.Width * 0.5f));
		}
		else
			m_camera.X(m_currentRoom->X() + m_currentRoom->Width() * 0.5f);

		/* Constrain the Y axis of the camera to the current room. */
		if (cb.Height < m_currentRoom->Height())
		{
			if (cb.Top() < rb.Top())
				m_camera.Y((float) (rb.Top() + cb.Height * 0.5f));
			else if (cb.Bottom() > rb.Bottom())
				m_camera.Y((float) (rb.Bottom() - cb.Height * 0.5f));
		}
		else
			m_camera.Y(m_currentRoom->Y() + m_currentRoom->Height() * 0.5f);
	}
}

void ProceduralLevelScreen::CheckForRoomTransition()
{
	/* ProceduralLevelScreen.cs line 1189 (CheckForRoomTransition). */
	if (m_player == nullptr)
		return;
	for (RoomObj *roomObj : m_roomList)
	{
		if (roomObj != m_currentRoom && roomObj->Contains((int) m_player->X(), (int) m_player->Y()))
		{
			/* ProjectileManager: enemy projectiles do not survive room
			 * transitions (ProjectileObj DestroyOnRoomTransition). */
			/* Held projectiles (the flail ball, channel markers) are
			 * released by their owners; free only the loose ones. */
			for (size_t i = 0; i < m_projectiles.size(); )
			{
				ProjectileObj *proj = m_projectiles[i];
				if (proj->Held)
				{
					i++;
					continue;
				}
				m_physicsManager.RemoveObject(proj);
				proj->IsAlive = false;
				delete proj;
				m_projectiles.erase(m_projectiles.begin() + i);
			}
			if (m_currentRoom != nullptr)
			{
				m_currentRoom->ClearTempEnemies(m_physicsManager);
				for (EnemyObj *enemy : m_currentRoom->EnemyList())
					enemy->ResetState();
			}
			m_currentRoom = roomObj;
			LeaveCarnival();
			RefreshLocalTerrain();
			for (EnemyObj *enemy : roomObj->EnemyList())
				enemy->ResetState();
			SpawnDementiaEnemy();
			m_player->RoomTransitionReset();
			/* RoomObj.OnEnter line 135 + DisplayFairyChestInfo (line
			 * 755): the objective plate follows the room's fairy
			 * chest, or leaves. */
			ResetObjectivePlate(false);
			for (ChestObj *chest : roomObj->ChestList())
			{
				if (!chest->IsFairyChest() || chest->IsOpen())
					continue;
				FairyChestObj *fairy = static_cast<FairyChestObj *>(chest);
				if (fairy->ConditionType() != ChestConditionType::None
				    && fairy->ConditionType() != ChestConditionType::InvisibleChest
				    && fairy->State == FairyChestObj::STATE_LOCKED)
				{
					char key[24];
					snprintf(key, sizeof(key), "Chest_Locked %d",
					         fairy->ConditionType());
					const char *desc = "", *progress = "";
					for (const Dialogue::Entry &e : Dialogue::ENTRIES)
						if (strcmp(e.name, key) == 0 && e.count > 0)
						{
							/* Speakers[0] carries the condition text */
							desc = Text::Loc::Get(e.pages[0].speaker);
							progress = Text::Loc::Get(e.pages[0].text);
							break;
						}
					DisplayObjective("LOC_ID_LEVEL_SCREEN_2", desc, progress, true);
					break;
				}
			}
			if (getenv("RL_DEBUG_TRANSITIONS") != nullptr)
				fprintf(stderr, "room transition -> %s (%.0f, %.0f)\n",
				        roomObj->Name().c_str(), m_player->X(), m_player->Y());
			return;
		}
	}
}

/* The objective plate, in the 1320x720 virtual screen (the port's
 * play area): ProceduralLevelScreen.cs line 274-275, X 1170 shown and
 * 1470 hidden, Y 250, the box scaled to 250x130. */
static const float OBJ_PLATE_SHOWN = 1170;
static const float OBJ_PLATE_HIDDEN = 1470;
static float ObjSX(float v) { return (v - 660) * 0.5f + SCREEN_W / 2; }
static float ObjSY(float v) { return (v - 360) * 0.5f + 240; }

void ProceduralLevelScreen::Draw(Camera2D *camera)
{
	if (!m_valid)
		return;

	/* The original look (sky, background, textured walls, borders,
	 * decorations) of the rooms in view, then their objects on top.
	 * m_roomList is built in the order of m_castle.rooms. */
	Rectangle view = camera->Bounds();
	/* The sky once, before the rooms, when one of them lets it show */
	bool sky = false;
	for (size_t i = 0; i < m_castle.rooms.size() && i < m_roomList.size() && !sky; i++)
	{
		const Levels::PlacedRoom &r = m_castle.rooms[i];
		if (!Rectangle((int) r.x, (int) r.y, r.width, r.height).Intersects(view))
			continue;
		if (m_roomList[i] == m_currentRoom && m_roomRenderer.CacheIsFor(r) && !m_noRoomCache)
			sky = !m_roomRenderer.CacheOpaque();   /* the cache covers everything, or shows the holes */
		else
			sky = r.name == "Start" || (r.levelType == Levels::LevelType::NONE && r.name == "Boss") /* the last boss's windows */ || m_roomRenderer.SkyShowsThrough(r);
	}
	uint64_t px0 = gfx_pixels;
	/* The courtyard's far layer belongs to its sky: together they fill the
	 * screen five times over, too much for the 3DS's GPU to do for each eye */
	const Levels::PlacedRoom *court = nullptr;
	if (GFX_DUAL_SCREEN && m_noRoomCache)
		for (size_t i = 0; i < m_castle.rooms.size() && i < m_roomList.size(); i++)
		{
			const Levels::PlacedRoom &r = m_castle.rooms[i];
			if (r.name != "Start" || !Rectangle((int) r.x, (int) r.y, r.width, r.height).Intersects(view)) continue;
			court = &r;
			gfx_sky_begin();
			m_roomRenderer.DrawSky(camera);
			m_roomRenderer.OnlyPass(1);
			m_roomRenderer.Draw(camera, r, &m_roomList[i]->BGObjList());
			m_roomRenderer.OnlyPass(0);
			gfx_sky_end();
			break;
		}
	if (court != nullptr) {}
	else if (sky)
		m_roomRenderer.DrawSky(camera);
	else
		gfx_fill(0, 60, SCREEN_W, 360, m_currentRoom != nullptr && m_currentRoom->Name() == "ChallengeBoss" ? 0xFF000000u : 0xFF041D56u);   // the night blue the sky would start with
	uint64_t pxSky = gfx_pixels - px0;
	/* The current room from its cache (built the first frame in it: the
	 * short wait on entering a room), then the others live on top (their
	 * art may reach into it: a ramp of the next room) */
	size_t current = m_roomList.size();
	for (size_t i = 0; i < m_castle.rooms.size() && i < m_roomList.size(); i++)
		if (m_roomList[i] == m_currentRoom && !m_noRoomCache)
		{
			const Levels::PlacedRoom &r = m_castle.rooms[i];
			if (!m_roomRenderer.CacheIsFor(r))
				m_roomRenderer.BuildCache(camera, r, &m_roomList[i]->BGObjList());
			if (m_roomRenderer.CacheIsFor(r))
			{
				m_roomRenderer.DrawCached(camera, r, &m_roomList[i]->BGObjList());
				current = i;
			}
		}
	/* On the 3DS every background first: the 3D effect moves them sideways,
	 * the walls of the next room must cover what sticks out */
	for (int pass = GFX_DUAL_SCREEN ? 1 : 0; pass <= (GFX_DUAL_SCREEN ? 2 : 0); pass++)
	{
		m_roomRenderer.OnlyPass(pass);
		for (size_t i = 0; i < m_castle.rooms.size() && i < m_roomList.size(); i++)
		{
			const Levels::PlacedRoom &r = m_castle.rooms[i];
			if (pass == 1 && &r == court) continue;   // done with the sky
			if (i != current && Rectangle((int) r.x, (int) r.y, r.width, r.height).Intersects(view))
				m_roomRenderer.Draw(camera, r, &m_roomList[i]->BGObjList());
		}
	}
	m_roomRenderer.OnlyPass(0);
	uint64_t pxRooms = gfx_pixels - px0 - pxSky;
	if (m_corpse != nullptr) m_corpse->Draw(camera);
	for (RoomObj *room : m_roomList)
		room->Draw(camera);
	for (TeleporterObj *teleporter : m_teleporterList)
		teleporter->Draw(camera);
	/* The shooting gallery: the clown, the bullseyes, the reward chest
	 * and the dagger / target counters. */
	for (CarnivalRoom &c : m_carnivals)
	{
		if (c.clown != nullptr) c.clown->Draw(camera);
		if (c.clownIcon != nullptr && c.clownTouching)
		{
			DrawTalkIcon(camera, c.clown, c.clownIcon);
		}
		for (BreakableObj *target : c.targets)
			if (target->Visible()) target->Draw(camera);
		if (c.rewardChest != nullptr && c.rewardChest->Visible()) c.rewardChest->Draw(camera);
		/* The counters, at the room's bottom right (world 1320x720
		 * coordinates like the C#'s containers) */
		const Levels::PlacedRoom &r = m_castle.rooms[c.room];
		float baseY = r.y + r.height - 40;
		/* (the original turns the two around in a mirrored room) */
		float tx = r.reversed ? r.x + 150 + 8 * 84 : r.Right() - 100;
		for (int t = 0; t < 8; t++)
			if (c.targetIcons[t] != nullptr && c.targetIcons[t]->Visible())
			{
				c.targetIcons[t]->X(tx - (8 - t) * 84);
				c.targetIcons[t]->Y(baseY);
				c.targetIcons[t]->Draw(camera);
			}
		float dx0 = r.reversed ? tx + 400 : tx - 400 - 8 * 84;
		for (int d = 0; d < 12; d++)
			if (c.daggers[d] != nullptr && c.daggers[d]->Visible())
			{
				c.daggers[d]->X(dx0 + (d % 6) * 44);
				c.daggers[d]->Y(baseY - 30 + (d / 6) * 20);
				c.daggers[d]->Draw(camera);
			}
	}
	/* The second gallery: the clown, the grid, the gate, the axe
	 * counters and the results. */
	for (Carnival2Room &c : m_carnivals2)
	{
		if (c.clown != nullptr) c.clown->Draw(camera);
		if (c.clownIcon != nullptr && c.clownTouching)
		{
			DrawTalkIcon(camera, c.clown, c.clownIcon);
		}
		DrawGate(camera, c.gate);
		for (BreakableObj *target : c.targets)
			if (target->Visible()) target->Draw(camera);
		if (c.rewardChest != nullptr && c.rewardChest->Visible()) c.rewardChest->Draw(camera);
		const Levels::PlacedRoom &r = m_castle.rooms[c.room];
		/* the five axe icons at the room's bottom right */
		float ax = r.reversed ? r.x + 900 : r.Right() - 200;
		for (int a = 0; a < 5; a++)
			if (c.axeIcons[a] != nullptr && c.axeIcons[a]->Visible())
			{
				c.axeIcons[a]->X(ax - (5 - a) * 50);
				c.axeIcons[a]->Y(r.y + r.height - 60);
				c.axeIcons[a]->Draw(camera);
			}
		/* the results (EndGame2): destroyed / remaining / reward */
		if (c.resultTime >= 0)
		{
			const int gold = (int) (c.destroyed / 2.0f) * 10;
			const std::string values[3] = { std::to_string(c.destroyed), std::to_string((int) c.targets.size() - c.destroyed),
				std::to_string(gold) + " " + Text::Loc::Get("LOC_ID_CARNIVAL_BONUS_ROOM_4") };
			static const char *const NAMES[3] = { "LOC_ID_CARNIVAL_BONUS_ROOM_1", "LOC_ID_CARNIVAL_BONUS_ROOM_2", "LOC_ID_CARNIVAL_BONUS_ROOM_3" };
			const float size = 25 / m_objFont.Width("0") * 0.5f;
			const float x = ((r.reversed ? r.x + 300 : r.Right() - 1000) - camera->X()) * 0.5f + SCREEN_W / 2;
			for (int i = 0; i < 3; i++)
			{
				const float alpha = std::min((c.resultTime - i * 0.5f) / 0.5f, 1.0f);
				if (alpha <= 0) break;
				const uint32_t a = (uint32_t) (255 * alpha) << 24;
				const float y = (r.y + 200 + i * 100 - camera->Y()) * 0.5f + 240;
				const std::string name = std::string(Text::Loc::Get(NAMES[i])) + ":";
				for (int shadow = 1; shadow >= 0; shadow--)
				{
					m_objFont.Draw(gfx_frame(), name.c_str(), x + shadow, y + shadow, size, shadow ? a : a | 0xFFFFFFu);
					m_objFont.Draw(gfx_frame(), values[i].c_str(), x + 250 + shadow, y + shadow, size, shadow ? a : a | 0xFFFFFFu);
				}
			}
		}
	}
	/* The elf's chest game: the elf and his talk bubble, the gate. */
	for (ChestGameRoom &g : m_chestGames)
	{
		if (g.elf != nullptr) g.elf->Draw(camera);
		if (g.elfIcon != nullptr && g.elfTouching)
		{
			DrawTalkIcon(camera, g.elf, g.elfIcon);
		}
		DrawGate(camera, g.gate);
	}
	/* The random teleport pads (violet), with the same floating arrow
	 * while the hero stands on one. */
	for (RandomTeleportRoom &t : m_randomTeleports)
	{
		t.pad->Draw(camera);
		if (m_randomArrow && m_roomList[t.room] == m_currentRoom && m_diaryArrow != nullptr)
		{
			Rectangle b = t.pad->Bounds();
			m_diaryArrow->Position(Vector2(b.X + b.Width * 0.5f, b.Y - 50 + sinf(m_elapsed * 20) * 2));
			m_diaryArrow->Draw(camera);
		}
	}
	/* The diaries' and fountains' bubble (DiaryRoomObj.cs line 65,
	 * VitaChamberRoomObj.Update), swaying above. */
	if (m_diaryArrow != nullptr)
	{
		float sway = sinf(m_elapsed * 20) * 2;
		for (DiaryRoom &d : m_diaries)
			if (d.arrowVisible)
			{
				// An exclamation mark from afar, the arrow in front of it
				if (!d.near) m_diaryArrow->ChangeSprite("ExclamationSquare_Sprite");
				m_diaryArrow->Position(Vector2(d.x, d.y - m_diaryArrow->SpriteRect().Height - 50 + sway));
				m_diaryArrow->Draw(camera);
				if (!d.near) m_diaryArrow->ChangeSprite("UpArrowSquare_Sprite");
			}
		for (VitaRoom &v : m_vitas)
			if (v.arrowVisible)
			{
				m_diaryArrow->Position(Vector2(v.x, v.y - 150 + sway));
				m_diaryArrow->Draw(camera);
			}
		for (JukeboxRoom &j : m_jukeboxes)
			if (j.arrowVisible)
			{
				m_diaryArrow->Position(Vector2(j.x,
					j.y - m_diaryArrow->SpriteRect().Height - 110 + sway));
				m_diaryArrow->Draw(camera);
			}
		/* The spell swap rooms' icon, floating the same way. */
		for (SpellSwapRoom &sw : m_spellSwaps)
		{
			if (sw.taken || sw.spell == 0) continue;
			const char *icon = SpellIconName(sw.spell);
			if (!SpriteSystem::SpriteLibrary::ContainsSprite(icon)) continue;
			if (m_itemIcon == nullptr || m_itemIconSprite != (uint8_t) sw.spell)
			{
				delete m_itemIcon;
				m_itemIcon = new DS2DEngine::SpriteObj(icon);
				m_itemIcon->OutlineWidth(2);
				m_itemIcon->Scale(Vector2(2, 2));
				m_itemIconSprite = (uint8_t) sw.spell;
			}
			m_itemIcon->Position(Vector2(sw.x, sw.y - 15 + sinf(m_elapsed * 2) * 5));
			m_itemIcon->Draw(camera);
			if (sw.arrowVisible)
			{
				m_diaryArrow->Position(Vector2(sw.x, sw.y - 95 + sway));
				m_diaryArrow->Draw(camera);
			}
		}
		/* The pedestals' item, floating above them; the prayer arrow is
		 * the pedestal's bounds check, drawn when arrowVisible. */
		for (SpecialItemRoom &item : m_specialItems)
		{
			if (item.taken || item.itemType == 0) continue;
			if (!SpriteSystem::SpriteLibrary::ContainsSprite(SpecialItemType::SpriteName(item.itemType)))
				continue;
			/* the item itself stays a surprise: m_icon is never shown
			 * (SpecialItemRoomObj.Update, the line is commented out) */
			if (item.arrowVisible)
			{
				/* the icon (10 x 2 tall) 10 over the pedestal, the arrow 30 over it;
				 * the bounds were raised by 20 */
				m_diaryArrow->Position(Vector2(item.x, item.bounds.Y + 20 - 45 + sway));
				m_diaryArrow->Draw(camera);
			}
		}
	}
	if (rl_trace())
	{
		static int frames = 0;
		if (++frames % 120 == 0)
			fprintf(stderr, "overdraw: sky %lluk, room art %lluk, room objects %lluk\n", (unsigned long long) pxSky / 1000,
			        (unsigned long long) pxRooms / 1000, (unsigned long long) (gfx_pixels - px0 - pxSky - pxRooms) / 1000);
	}

	if (DrawBehindHero) DrawBehindHero(camera);

	gfx_depth(-0.6f);
	for (ProjectileObj *proj : m_projectiles)
		proj->Draw(camera);
	/* line 2166: the hero, then the loot, the effects and the texts over him */
	if (m_player != nullptr)
	{
		m_player->DrawTranslocator(camera);
		m_player->Draw(camera);
		m_player->DrawSwearBubble(camera);
	}
	for (ItemDropObj *item : m_itemDrops)
		item->Draw(camera);
	gfx_depth(-0.8f);
	m_impactEffectPool.Draw(camera);
	/* The pickup texts, in screen space like every Text::Font draw. */
	gfx_depth(-0.8f);
	for (const Popup &popup : m_popups)
	{
		/* TextManager.cs: up by 60 in 0.3 s, gone between 0.5 and 0.7 s; the
		 * numbers in Herzog 18, the words in Junicode 14, outlined */
		const float t = popup.timer < 0.3f ? popup.timer / 0.3f : 1;
		const float opacity = popup.timer <= 0.5f ? 1 : (0.7f - popup.timer) / 0.2f;
		const uint32_t alpha = (uint32_t) (opacity <= 0 ? 0 : opacity * 255) << 24;
		const uint32_t colour = (popup.colour & 0xFFFFFF) | alpha;
		const char *text = popup.text.compare(0, 7, "LOC_ID_") == 0 ? Text::Loc::Get(popup.text.c_str()) : popup.text.c_str();
		const float number = 18 / m_numberFont.Width("0") * 0.5f, word = 14 / m_objFont.Width("0") * 0.5f;
		float x = (popup.x - camera->X()) * 0.5f + 320, y = (popup.y - 60 * t * (2 - t) - camera->Y()) * 0.5f + 240;
		auto isNumber = [](char c) { return (c >= '0' && c <= '9') || c == '-'; };
		auto run = [&](const std::string &s, bool digits, float at, float top)
		{
			const Text::Font &font = digits ? m_numberFont : m_objFont;
			font.DrawOutlined(gfx_frame(), s.c_str(), at, top, digits ? number : word, colour, alpha, 1, Text::Align::Left);
			return at + font.Width(s.c_str()) * (digits ? number : word);
		};
		const std::string all = text;
		const size_t space = isNumber(all[0]) ? all.find(' ') : all.rfind(' ');
		const float half = m_numberFont.LineSpacing() * number * 0.5f, wordHalf = m_objFont.LineSpacing() * word * 0.5f;
		if (isNumber(all[0]))
		{
			/* "12 gold", or the damage alone, centred */
			if (space == std::string::npos)
				run(all, true, x - m_numberFont.Width(all.c_str()) * number * 0.5f, y - half);
			else
			{
				x = run(all.substr(0, space), true, x - m_objFont.Width(all.c_str()) * word * 0.5f, y - half);
				run(all.substr(space), false, x, y - half - 2.5f);
			}
		}
		else if (space != std::string::npos && isNumber(all[space + 1]))
		{
			/* "Attack Up 1" */
			x = run(all.substr(0, space + 1), false, x - m_objFont.Width(all.c_str()) * word * 0.5f, y - wordHalf);
			run(all.substr(space + 1), true, x, y - wordHalf + 2.5f);
		}
		else
			run(all, false, x - m_objFont.Width(all.c_str()) * word * 0.5f, y);
	}
	/* PlayerObj.cs line 3441: the flight time left */
	if (m_player != nullptr && m_player->IsFlying() && m_player->State != PlayerObj::STATE_DRAGON)
	{
		char left[16];
		snprintf(left, sizeof(left), "%.1f", m_player->m_flightCounter);
		m_objFont.DrawOutlined(gfx_frame(), left, (m_player->X() - camera->X()) * 0.5f + 320,
			(m_player->TerrainBounds().Top() - 70 - camera->Y()) * 0.5f + 240, 12 / m_objFont.Width("0") * 0.5f, 0xFFFFFFFFu, 0xFF000000u, 1, Text::Align::Centre);
	}
	/* CastleEntranceRoomObj.cs line 58: the map button, above the map */
	if (m_currentRoom != nullptr && m_currentRoom->Name() == "CastleEntrance")
		for (size_t i = 0; i < m_roomList.size(); i++)
			if (m_roomList[i] == m_currentRoom)
				for (const Levels::ObjData &o : m_castle.rooms[i].objs)
					if (o.name == "map")
					{
						const float x = (o.x - camera->X()) * 0.5f + 320;
						const float y = (SpriteBounds(o).Y - 50 - camera->Y()) * 0.5f + 240;
						gfx_fill((int) x - 24, (int) y - 17, 48, 14, 0xFF606468u);
						gfx_fill((int) x - 23, (int) y - 16, 46, 12, 0xFFD0D4D8u);
						m_objFont.Draw(gfx_frame(), "SELECT", x, y - 18, 0.24f, 0xFF404448u, Text::Align::Centre);
						m_objFont.DrawOutlined(gfx_frame(), Text::Loc::Get("LOC_ID_CASTLE_ENTRANCE_ROOM_OBJ_1"), x, y, 0.26f, 0xFFFFFFFFu, 0xFF000000u, 1, Text::Align::Centre);
					}
	gfx_depth(0);
	/* The jukebox's "Now Playing" (JukeboxBonusRoom.LoadContent):
	 * bottom right of the original screen, fading in and out. */
	for (JukeboxRoom &j : m_jukeboxes)
	{
		if (j.titleTime <= 0) continue;
		float alpha = j.titleTime > 2.2f ? (2.7f - j.titleTime) / 0.5f
			: j.titleTime < 0.5f ? j.titleTime / 0.5f : 1;
		uint32_t a = (uint32_t) (alpha * 255) << 24;
		m_objFont.DrawOutlined(gfx_frame(), JUKEBOX_TITLES[j.playing], 635, 345, 0.4f,
			a | 0x00FFFFFFu, a | 0xFF000000u, 2, Text::Align::Right);
		m_objFont.DrawOutlined(gfx_frame(), Text::Loc::Get("LOC_ID_JUKEBOX_BONUS_ROOM_1"), 635, 318, 0.24f,
			a | 0x00FFFFFFu, a | 0xFF000000u, 1, Text::Align::Right);
	}
	if (m_currentRoom != nullptr && m_currentRoom->LevelType() == Levels::LevelType::TOWER)
		m_roomRenderer.DrawTowerClouds(camera, m_currentRoom->X(), m_currentRoom->Y());   // line 2183
	if (m_flashTime > 0)   // m_whiteBG: 1 to 0 in 0.2 s, twice when a boss dies
		gfx_flash(60, 420, (int) (255 * (m_flashTime > 0.2f ? m_flashTime - 0.2f : m_flashTime) / 0.2f));
	else if (m_lightning > 0)
		gfx_flash(60, 420, (int) (255 * (m_lightning > 1 ? (m_lightning - 1) / 0.2f : m_lightning)));

}

void ProceduralLevelScreen::DrawObjective()
{
	/* The fairy chest objective plate (ForceDraw in the C# = the
	 * 1320x720 virtual screen, the port's play area): the box at
	 * (1170, 250) scaled to 250x130, the texts as its children at
	 * (-400, -60), (+40) and (+35) more (line 251-273). */
	if (m_objX < OBJ_PLATE_HIDDEN - 0.5f && m_objPlate != nullptr)
	{
		uint32_t *frame = gfx_frame();
		/* half seen while the hero or an enemy is behind it (line 1568) */
		Rectangle plate((int) (m_objX - 125 + m_camera.X() - 660), (int) (250 - 65 + m_camera.Y() - 360), 250, 130);
		bool behind = m_player != nullptr && m_player->Bounds().Intersects(plate);
		if (m_currentRoom != nullptr)
			for (const EnemyObj *enemy : m_currentRoom->EnemyList())
				if (!behind && !enemy->IsKilled && enemy->Bounds().Intersects(plate)) behind = true;
		const float opacity = m_objX == OBJ_PLATE_SHOWN && behind ? 0.5f : 1;
		m_objPlate->Scale(Vector2(250.0f / 955, 130.0f / 180));
		m_objPlate->Position(Vector2(m_objX, 250));
		m_objPlate->Opacity(opacity);
		m_objPlate->Draw(&m_objCamera);
		/* the children: at (-400, -60), 40 and 35 lower, in the plate's scale;
		 * their letters (10 and 9 wide) are not */
		const float x = m_objX - 400 * 250.0f / 955, digit = 0.5f / m_objFont.Width("0");
		auto line = [&](const std::string &text, float y, float size, uint32_t rgb, float alpha)
		{
			const uint32_t a = (uint32_t) (255 * alpha * opacity) << 24;
			if (!text.empty())
				m_objFont.DrawOutlined(frame, m_objFont.Wrap(text, size * digit, 125).c_str(), ObjSX(x), ObjSY(250 + y * 130.0f / 180),
				                       size * digit, rgb | a, a, 1);
		};
		line(m_objTitle, -60, 10, 0xFF0000u, 1);
		line(m_objDescription, -20, 9, 0xFFFFFFu, m_objAlphaTitle);
		line(m_objProgress, 15, 9, 0xFFFFFFu, m_objAlphaTitle);
	}
}

void ProceduralLevelScreen::DropItem(Vector2 position, int dropType, float amount)
{
	/* ItemDropManager.cs line 37 (DropItem): pop from the pool, convert,
	 * fling it up. */
	ItemDropObj *item = new ItemDropObj();
	item->ConvertDrop(dropType, amount);
	m_itemDrops.push_back(item);
	m_physicsManager.AddObject(item);
	item->Position(position);
	/* ItemDropObj.ConvertDrop (line 87): a terrain box so it lands */
	item->UpdateCollisionBoxes();
	{
		Rectangle b = item->RelativeBounds();
		item->AddCollisionBox(b.X, b.Y, b.Width, b.Height, ::Consts::TERRAIN_HITBOX);
		item->DisableHitboxUpdatingFlag = true;
		item->UpdateTerrainBox();
	}
	item->AccelerationY(-(480 + (float) (rand() % 241)));          /* -720..-480 */
	item->AccelerationX((float) (rand() % 241) - 120);             /* -120..120 */
	item->AnimationDelay(1 / 20.0f);
	item->CollectionCounter = 0.2f;
	if (m_player != nullptr)
		Audio::PlaySound3D(hypotf(position.X - m_player->X(), position.Y - m_player->Y()), "CoinCollect1", "CoinCollect2", "CoinCollect3");
}

void ProceduralLevelScreen::PrintItemDrops() const
{
	for (ItemDropObj *i : m_itemDrops)
	{
		const Rectangle t = i->TerrainBounds();
		printf("DROP %d %g %g acc %g %g terrain %d %d %d %d\n", i->DropType, i->X() - m_currentRoom->X(), i->Y() - m_currentRoom->Y(), i->AccelerationX(), i->AccelerationY(),
		       t.X - (int) m_currentRoom->X(), t.Y - (int) m_currentRoom->Y(), t.Width, t.Height);
	}
}

void ProceduralLevelScreen::AddPopup(const std::string &text, float x, float y,
                                      uint32_t colour)
{
	m_popups.push_back({text, x, y, 0, colour});
}

void ProceduralLevelScreen::DrawWorldText(Camera2D *camera, const char *text, float x, float y)
{
	m_objFont.DrawOutlined(gfx_frame(), text, (x - camera->X()) * 0.5f + SCREEN_W / 2, (y - camera->Y()) * 0.5f + 240,
	                       0.4f, 0xFFFFFFFFu, 0xFF000000u, 1, Text::Align::Centre);
}

void ProceduralLevelScreen::DisplayObjective(const char *titleID,
                                              const char *description,
                                              const char *progress, bool tween)
{
	/* ProceduralLevelScreen.cs line 2870 (DisplayObjective). */
	m_objTitle = Text::Loc::Get(titleID);
	m_objDescription = description != nullptr ? description : "";
	m_objProgress = progress != nullptr ? progress : "";
	m_objAlphaTitle = 1;
	m_objShown = true;
	m_objSliding = tween;
	m_objSlideFrom = m_objX = OBJ_PLATE_HIDDEN;
	m_objSlideTo = OBJ_PLATE_SHOWN;
	m_objSlideStart = m_objTime;
	if (!tween)
		m_objX = OBJ_PLATE_SHOWN;
}

void ProceduralLevelScreen::ResetObjectivePlate(bool tween)
{
	/* ProceduralLevelScreen.cs line 2895: back out of the screen. */
	if (!m_objShown)
		return;
	m_objShown = false;
	m_objSliding = tween;
	m_objSlideFrom = m_objX = OBJ_PLATE_SHOWN;
	m_objSlideTo = OBJ_PLATE_HIDDEN;
	m_objSlideStart = m_objTime;
	if (!tween)
		m_objX = OBJ_PLATE_HIDDEN;
}

void ProceduralLevelScreen::UpdateObjectiveProgress(const std::string &progress)
{
	/* ProceduralLevelScreen.cs line 2912. */
	m_objProgress = progress;
}

void ProceduralLevelScreen::ObjectiveFailed()
{
	/* ProceduralLevelScreen.cs line 2917. */
	m_objTitle = Text::Loc::Get("LOC_ID_LEVEL_SCREEN_6");
	m_objAlphaTitle = 0.3f;
}

void ProceduralLevelScreen::ObjectiveComplete()
{
	/* ProceduralLevelScreen.cs line 2924. */
	m_objTitle = Text::Loc::Get("LOC_ID_LEVEL_SCREEN_5");
	m_objSliding = false;
	m_objX = OBJ_PLATE_SHOWN;
	m_objShown = true;
	m_objAlphaTitle = 0.3f;
}

void ProceduralLevelScreen::DropItemWide(Vector2 position, int dropType, float amount)
{
	/* ItemDropManager.cs line 62 (DropItemWide): the player's own drops
	 * (Charon's toll) spread wider. */
	ItemDropObj *item = new ItemDropObj();
	item->ConvertDrop(dropType, amount);
	m_itemDrops.push_back(item);
	m_physicsManager.AddObject(item);
	item->Position(position);
	/* ItemDropObj.ConvertDrop (line 87): a terrain box so it lands */
	item->UpdateCollisionBoxes();
	{
		Rectangle b = item->RelativeBounds();
		item->AddCollisionBox(b.X, b.Y, b.Width, b.Height, ::Consts::TERRAIN_HITBOX);
		item->DisableHitboxUpdatingFlag = true;
		item->UpdateTerrainBox();
	}
	item->AccelerationY(-300 - (float) (rand() % 901));            /* -1200..-300 */
	item->AccelerationX((float) (rand() % 1201) - 600);             /* -600..600 */
	item->AnimationDelay(1 / 20.0f);
	item->CollectionCounter = 0.2f;
}

void ProceduralLevelScreen::AddProjectile(ProjectileObj *proj)
{
	m_projectiles.push_back(proj);
	m_physicsManager.AddObject(proj);
	if (rl_trace())
		fprintf(stderr, "proj: %s (%.0f,%.0f) [add]\n",
		        proj->SpriteName().c_str(), proj->X(), proj->Y());
}

void ProceduralLevelScreen::RefreshLocalTerrain()
{
	m_allTerrain.clear();
	if (m_currentRoom == nullptr)
	{
		m_allTerrain = m_castleTerrain;
		return;
	}
	/* The room and the doorway margin of the physics' active bounds */
	Rectangle b = m_currentRoom->Bounds();
	Rectangle around(b.X - 300, b.Y - 300, b.Width + 600, b.Height + 600);
	for (DS2DEngine::IPhysicsObj *obj : m_castleTerrain)
	{
		Rectangle t = obj->TerrainBounds();
		if (t.X < around.X + around.Width && t.X + t.Width > around.X
		    && t.Y < around.Y + around.Height && t.Y + t.Height > around.Y)
			m_allTerrain.push_back(obj);
	}
}

void ProceduralLevelScreen::DestroyAllProjectiles()
{
	for (ProjectileObj *proj : m_projectiles) proj->KillProjectile();
}

void ProceduralLevelScreen::KillProjectilesFrom(EnemyObj *source)
{
	for (ProjectileObj *proj : m_projectiles)
		if (proj->Source == source)
			proj->KillProjectile();
}

ProjectileObj *ProceduralLevelScreen::FireProjectile(const ProjectileData &data)
{
	/* ProjectileManager.cs line 46. */
	GameObj *source = data.SourceEnemy != nullptr ? (GameObj *) data.SourceEnemy : (GameObj *) data.SourcePlayer;
	if (source == nullptr) return nullptr;
	const bool flipped = source->Flip() != SpriteEffects::None;

	/* The angle: at the target, or fixed and mirrored with the source. The
	 * original applies the anchor's X after the arc tangent when it faces
	 * right, and before it (to the wrong side) when it faces left */
	float angle;
	if (data.Target != nullptr)
	{
		float x = data.Target->X() - source->X();
		const float y = data.Target->Y() - source->Y() - data.SourceAnchor.Y;
		if (flipped)
		{
			x += data.SourceAnchor.X;
			angle = CDGMath::ToDegrees(atan2f(y, x)) - data.AngleOffset;
		}
		else
			angle = CDGMath::ToDegrees(atan2f(y, x)) + data.AngleOffset;
	}
	else
	{
		angle = (data.Angle.X != data.Angle.Y ? CDGMath::RandomFloat(data.Angle.X, data.Angle.Y) : data.Angle.X) + data.AngleOffset;
		if (flipped)
			angle = source->Rotation() != 0 ? angle - 180 : 180 - angle;
	}

	const Vector2 position(source->AbsX() + (flipped ? -data.SourceAnchor.X : data.SourceAnchor.X), source->AbsY() + data.SourceAnchor.Y);
	const Vector2 heading(cosf(CDGMath::ToRadians(angle)), sinf(CDGMath::ToRadians(angle)));
	const float speed = data.Speed.X != data.Speed.Y ? CDGMath::RandomFloat(data.Speed.X, data.Speed.Y) : data.Speed.X;

	ProjectileObj *proj = new ProjectileObj(data.SpriteName, position, heading, speed, data.Damage, data.Scale, data.IsWeighted);
	proj->Source = data.SourceEnemy;
	proj->SourcePlayer = data.SourcePlayer;
	proj->Demented = data.SourceEnemy != nullptr && data.SourceEnemy->Demented;
	proj->CollisionTypeTag(data.SourcePlayer != nullptr ? 2 : 3);
	proj->LifeSpan = data.Lifespan != 0 ? data.Lifespan : data.SourcePlayer != nullptr ? 10 : 15;
	proj->ChaseTarget = data.ChaseTarget;
	proj->ChaseObj = data.Target;
	proj->TurnSpeed = data.TurnSpeed;
	proj->CollidesWithTerrainFlag = data.CollidesWithTerrain;
	proj->CollidesWith1Ways = data.CollidesWith1Ways;
	proj->DestroysWithTerrain = data.DestroysWithTerrain;
	proj->DestroysWithEnemy = data.DestroysWithEnemy;
	proj->FollowArc = data.FollowArc;
	proj->Orientation = CDGMath::ToRadians(data.StartingRotation);
	proj->IsCollidableFlag = data.IsCollidable;
	proj->CanBeFusRohDahed = data.CanBeFusRohDahed;
	proj->IgnoreInvincibleCounterFlag = data.IgnoreInvincibleCounter;
	proj->WrapProjectile = data.WrapProjectile;
	proj->LockPosition = data.LockPosition;
	proj->RotationSpeed = data.RotationSpeed;
	if (!data.LockPosition) proj->Rotation(angle);
	proj->Acceleration(heading * speed);
	if (data.Target != nullptr && flipped && data.ChaseTarget)
		proj->Orientation = (float) M_PI;
	/* Ambilevous: the hero's shots go backwards */
	if (data.SourcePlayer != nullptr && data.SourcePlayer->Stats() != nullptr
	    && data.SourcePlayer->Stats()->hero.HasTrait(TraitType::Ambilevous))
	{
		proj->AccelerationX(-proj->AccelerationX());
		if (!data.LockPosition)
			proj->Flip(flipped ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
	}
	AddProjectile(proj);
	return proj;
}

ProjectileObj *ProceduralLevelScreen::FireProjectile(const char *spriteName, Vector2 position,
                                           Vector2 heading, float speed, int damage,
                                           Vector2 scale, bool weighted, EnemyObj *source,
                                           float lifeSpan, bool collidesWithTerrain)
{
	/* The last boss's and the galleries' shots, aimed by their callers */
	ProjectileObj *proj = new ProjectileObj(spriteName, position, heading, speed,
	                                        damage, scale, weighted);
	proj->Source = source;
	proj->Demented = source != nullptr && source->Demented;
	proj->LifeSpan = lifeSpan > 0 ? lifeSpan : 10;   /* ProjectileData.Lifespan = 10 */
	proj->DestroysWithEnemy = true;                 /* the C# default: dies on the hero */
	proj->CollidesWithTerrainFlag = proj->DestroysWithTerrain = collidesWithTerrain;
	proj->Rotation(CDGMath::ToDegrees(atan2f(heading.Y, heading.X)));
	proj->Acceleration(heading * speed);
	if (weighted) proj->RotationSpeed = 10;
	AddProjectile(proj);
	return proj;
}

ProjectileObj *ProceduralLevelScreen::FireSpellProjectile(const ProjectileData &data, uint8_t spell)
{
	ProjectileObj *proj = FireProjectile(data);
	if (proj != nullptr) proj->Spell = spell;
	return proj;
}

void ProceduralLevelScreen::DamageAllEnemies(int damage)
{
	/* ProjectileObj.cs line 581: the nuke hits every enemy of the room. */
	if (m_currentRoom == nullptr)
		return;
	/* by index, over the enemies there now: a splitting blob adds to the list */
	const std::vector<EnemyObj *> &list = m_currentRoom->EnemyList();
	size_t count = list.size();
	for (size_t i = 0; i < count && i < list.size(); i++)
	{
		EnemyObj *enemy = list[i];
		if (!enemy->IsKilled && !enemy->NonKillable)
			enemy->HitEnemy(damage, Vector2(enemy->X(), enemy->Y()), true);
	}
}

void ProceduralLevelScreen::CastTimeStop()
{
	/* The stop watch: the enemies freeze while the spell is up (the
	 * hero's mana pays TIMESTOP_ACTIVE_MANA_DRAIN per tick). */
	m_timeStopped = true;
	Audio::PlaySound("Cast_TimeStop");
	/* PauseAllEnemies + PauseAllProjectiles (line 2563) */
	if (m_currentRoom != nullptr)
		for (EnemyObj *enemy : m_currentRoom->EnemyList())
			enemy->PauseEnemy();
	for (ProjectileObj *proj : m_projectiles)
		if (proj->Source != nullptr)
		{
			proj->DisableAllWeightFlag = true;
			proj->PauseAnimation();
		}
}

void ProceduralLevelScreen::StopTimeStop()
{
	if (m_timeStopped) Audio::PlaySound("Cast_TimeStart");
	m_timeStopped = false;
	if (m_currentRoom != nullptr)
		for (EnemyObj *enemy : m_currentRoom->EnemyList())
			enemy->UnpauseEnemy();
	for (ProjectileObj *proj : m_projectiles)
		if (proj->Source != nullptr)
		{
			proj->DisableAllWeightFlag = false;
			proj->ResumeAnimation();
		}
}

} // namespace RogueCastle

namespace RogueCastle
{
EnemyObj *ProceduralLevelScreen::AddEnemyToCurrentRoom(uint8_t type, Vector2 position, const char *difficulty)
{
	if (m_currentRoom == nullptr) return nullptr;
	EnemyObj *enemy = m_currentRoom->SpawnTempEnemy(type, position, m_player, difficulty);
	if (enemy == nullptr) return nullptr;
	enemy->SetPlayerTarget(m_player);
	enemy->SetLevelScreen(this);
	enemy->SetTerrain(&m_allTerrain);
	m_physicsManager.AddObject(enemy);
	return enemy;
}

void ProceduralLevelScreen::SpawnDementiaEnemy()
{
	/* ProceduralLevelScreen.cs line 1382: entering an ordinary room, a 20%
	 * chance of an imaginary enemy where a real one stands (the flying or
	 * walking kind like it), harmless and unkillable */
	const RoomObj *room = m_currentRoom;
	if (room == nullptr || m_player == nullptr || m_player->Stats() == nullptr
	    || !m_player->Stats()->hero.HasTrait(TraitType::Dementia))
		return;
	static const char *const skip[] = { "Start", "Tutorial", "Ending", "CastleEntrance", "Bonus", "Throne", "Secret", "Boss", "ChallengeBoss" };
	for (const char *name : skip)
		if (room->Name() == name) return;
	/* Dev/test: RL_DEBUG_DEMENTIA=1 spawns one in every room */
	bool always = getenv("RL_DEBUG_DEMENTIA") != nullptr;
	if (room->LevelType() == Levels::LevelType::NONE || (!always && rand() % 1000 >= (int) (GameEV::TRAIT_DEMENTIA_SPAWN_CHANCE * 1000)))
		return;
	std::vector<EnemyObj *> candidates;
	for (EnemyObj *e : room->EnemyList())
		if (e != nullptr && !e->IsKilled && e->Type != EnemyType::Turret && e->Type != EnemyType::SpikeTrap
		    && e->Type != EnemyType::Portrait && e->Type != EnemyType::Eyeball && e->Type != EnemyType::Starburst)
			candidates.push_back(e);
	if (candidates.empty())
		return;
	EnemyObj *model = candidates[rand() % candidates.size()];
	uint8_t type = model->IsWeightedFlag
		? LevelEV::DEMENTIA_GROUND_LIST[rand() % (sizeof(LevelEV::DEMENTIA_GROUND_LIST))]
		: LevelEV::DEMENTIA_FLIGHT_LIST[rand() % (sizeof(LevelEV::DEMENTIA_FLIGHT_LIST))];
	EnemyObj *enemy = AddEnemyToCurrentRoom(type, model->Position());
	if (enemy == nullptr)
		return;
	enemy->Demented = true;
	enemy->NonKillable = true;
	if (rl_trace())
		fprintf(stderr, "dementia: enemy %d in %s\n", (int) type, room->Name().c_str());
}
}
