#include <exception>
// Dev/test only (not in the console builds): RL_SCRIPT=<file> plays a scene
// from "<seconds> <command> <arguments>" lines. The comparison build of the
// original (ref/orig-build, OrigHook.cs) takes the same commands, so that the
// same scene can be photographed in both games.
#include "../Audio/Audio.h"
#include "GameFlow.h"
#include "Cheats/Cheats.h"
#include "../debugflags.h"

#if RL_DEV_SCRIPT

#include "GameObjects/FairyChestObj.h"
#include "GameObjects/EnemyObjs/EnemyObj.h"
#include "GameObjects/ProjectileObj.h"
#include "GameObjects/Player/PlayerObj.h"
#include "GameObjects/RoomObjs/RoomObj.h"
#include "Types/EnemyType.h"
#include "../DS2DEngine/Camera2D.h"
#include "../platform.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#ifdef __3DS__   // log.txt only takes stderr
#define printf(...) fprintf(stderr, __VA_ARGS__)
#endif

namespace RogueCastle
{
	namespace
	{
		struct Step { double at; std::vector<std::string> w; };
		std::vector<Step> steps;
		bool loaded = false;
		double now = 0;
		uint32_t held = 0;
		std::string shot;

		void Load()
		{
			loaded = true;
			const char *path = getenv("RL_SCRIPT");
			if (path == nullptr) return;
			std::ifstream in(path);
			std::string line;
			while (std::getline(in, line))
			{
				std::istringstream s(line);
				Step step;
				std::string word;
				while (s >> word) step.w.push_back(word);
				if (step.w.size() < 2 || step.w[0][0] == '#') continue;
				step.at = atof(step.w[0].c_str());
				steps.push_back(step);
			}
		}

		// One line a kind of enemy, the same as the original's test build prints (tools for comparing)
		void DumpStats(int type, int diff, int level, PlayerObj *player)
		{
			EnemyObj *e = RoomObj::CreateEnemyOfType((uint8_t) type, diff, player);
			if (e == nullptr) { printf("STAT %d %d none\n", type, diff); return; }
			e->Initialize();
			e->ApplyLevelGains(level);
			printf("STAT %d %d %s", type, diff, e->SpriteName().c_str());
			auto n = [](const char *name, double v) { char b[48]; snprintf(b, sizeof(b), "%.3f", v); std::string t = b; while (t.back() == '0') t.pop_back(); if (t.back() == '.') t.pop_back(); if (t == "-0") t = "0"; printf(" %s=%s", name, t.c_str()); };
			auto v2 = [](const char *name, Vector2 v) { printf(" %s=%g,%g", name, v.X, v.Y); };
			n("MaxHealth", e->MaxHealth); n("Damage", (int) e->Damage); n("XPValue", e->XPValue); n("Speed", e->Speed); n("TurnSpeed", e->TurnSpeed); n("JumpHeight", e->JumpHeight);
			n("EngageRadius", e->EngageRadius); n("ProjectileRadius", e->ProjectileRadius); n("MeleeRadius", e->MeleeRadius); n("CooldownTime", e->CooldownTime);
			n("ProjectileDamage", e->ProjectileDamage); n("ProjectileSpeed", e->ProjectileSpeed); v2("ProjectileScale", e->ProjectileScale); v2("KnockBack", e->KnockBack);
			n("MinMoneyDropAmount", e->MinMoneyDropAmount); n("MaxMoneyDropAmount", e->MaxMoneyDropAmount); n("MoneyDropChance", e->MoneyDropChance);
			v2("Scale", e->Scale()); n("AnimationDelay", e->AnimationDelay()); n("IsWeighted", e->IsWeightedFlag); n("IsCollidable", e->IsCollidableFlag);
			n("AlwaysFaceTarget", e->AlwaysFaceTarget); n("CanBeKnockedBack", e->CanBeKnockedBack); n("CanFallOffLedges", e->CanFallOffLedges); n("LockFlip", e->LockFlip); n("NonKillable", e->NonKillable);
			n("Opacity", e->Opacity()); n("Width", e->Width()); n("Height", e->Height());
			printf("\n");
			for (int i = 0; i < e->NumChildren(); i++)
			{
				DS2DEngine::GameObj *c = e->GetChildAt(i);
				const Color k = c->TextureColor(), o = c->OutlineColour();
				printf("PART %d %d %d %s vis=%d col=%d,%d,%d op=%g out=%d,%d,%d\n", type, diff, i, c->SpriteName().c_str(), (int) c->Visible(), k.R, k.G, k.B, c->Opacity(), o.R, o.G, o.B);
			}
			delete e;
		}

		uint32_t Button(const std::string &k)
		{
			static const struct { const char *name; uint32_t bit; } KEYS[] = {
				{ "Up", BTN_UP }, { "Down", BTN_DOWN }, { "Left", BTN_LEFT }, { "Right", BTN_RIGHT }, { "A", BTN_A }, { "B", BTN_B },
				{ "X", BTN_X }, { "Y", BTN_Y }, { "L1", BTN_L1 }, { "R1", BTN_R1 }, { "L2", BTN_L2 }, { "R2", BTN_R2 },
				{ "Start", BTN_START }, { "Select", BTN_SELECT } };
			for (const auto &e : KEYS) if (k == e.name) return e.bit;
			return 0;
		}

		bool Set(Save::GameState &s, const std::string &name, const std::string &v)
		{
#define DEV_SET(type, field, def) if (name == #field) { s.field = v == "true" ? (type) 1 : v == "false" ? (type) 0 : (type) atof(v.c_str()); return true; }
			SAVE_PLAYER_FIELDS(DEV_SET)
#undef DEV_SET
			const int n = atoi(v.c_str());
			Lineage::Heir &h = s.hero;
			if (name == "PlayerName") h.name = v;
			else if (name == "Class") h.classType = (uint8_t) n;
			else if (name == "Spell") h.spell = (uint8_t) n;
			else if (name == "Age") h.age = (uint8_t) n;
			else if (name == "ChildAge") h.childAge = (uint8_t) n;
			else if (name == "IsFemale") h.isFemale = v == "true";
			else if (name == "HeadPiece") h.headPiece = (uint8_t) n;
			else if (name == "ChestPiece") h.chestPiece = (uint8_t) n;
			else if (name == "ShoulderPiece") h.shoulderPiece = (uint8_t) n;
			else if (name == "Traits")
			{
				h.trait1 = (uint8_t) n;
				const size_t comma = v.find(',');
				h.trait2 = comma == std::string::npos ? 0 : (uint8_t) atoi(v.c_str() + comma + 1);
			}
			else return false;
			return true;
		}

		void Dump(const char *kind, DS2DEngine::GameObj *g, const std::string &sprite, RoomObj *r)
		{
			Rectangle b = g->Bounds();
			printf("%s %s %.1f %.1f scale %.3g %.3g rot %.4g flip %d op %.2f bounds %d %d %d %d vis %d\n", kind, sprite.c_str(), g->X() - r->X(), g->Y() - r->Y(),
				g->ScaleX(), g->ScaleY(), g->Rotation(), (int) g->Flip(), g->Opacity(), b.X - (int) r->X(), b.Y - (int) r->Y(), b.Width, b.Height, (int) g->Visible());
		}
	}

	void GameFlow::RunScript(uint32_t &buttons, double dt)
	{
		if (!loaded) Load();
		now += dt;
		buttons |= held;
		while (!steps.empty() && steps.front().at <= now)
		{
			const std::vector<std::string> w = steps.front().w;
			steps.erase(steps.begin());
			const std::string &c = w[1];
			auto num = [&](size_t i, float def) { return i < w.size() ? (float) atof(w[i].c_str()) : def; };
			auto text = [&](size_t i) { return i < w.size() ? w[i] : std::string(); };
			auto join = [&](size_t i) { std::string s; for (; i < w.size(); i++) s += (s.empty() ? "" : " ") + w[i]; return s; };
			PlayerObj *player = m_level != nullptr ? m_level->Player() : nullptr;
			auto warp = [&](size_t i, size_t at)
			{
				const RoomObj *r = m_level->RoomList()[i];
				player->X(r->X() + num(at, r->Width() / 2.0f));
				player->Y(r->Y() + num(at + 1, r->Height() / 2.0f));
			};
			if (c == "set") { if (!Set(m_save, w[2], join(3))) printf("SCRIPT no field %s\n", w[2].c_str()); }
			else if (c == "seed") srand((unsigned) atoi(w[2].c_str()));
			else if (c == "castle") { m_save.castleExists = true; m_save.castleSeed = (uint32_t) atoi(w[2].c_str()); m_title.Close(); StartCastle(); m_state = State::Castle; }
			else if (c == "skill")
			{
				int i = 0;
				for (const Skills::SkillInfo &s : Skills::SKILLS)
				{
					if ((w[2] == "all" || atoi(w[2].c_str()) == (int) s.type) && i < (int) m_save.skills.levels.size())
					{
						const int v = w.size() > 3 ? atoi(w[3].c_str()) : s.maxLevel;
						m_save.skills.levels[i] = (uint8_t) (v < s.maxLevel ? v : s.maxLevel);
						m_save.skills.visible[i] = 1;
					}
					i++;
				}
			}
			else if (c == "blueprints" || c == "runes")
			{
				for (int a = 0; a < Equipment::CATEGORIES; a++)
					for (int b = 0; b < (int) sizeof(m_save.equipment.blueprint[0]); b++)
						if (c == "blueprints") m_save.equipment.blueprint[a][b] = (uint8_t) atoi(w[2].c_str());
						else if (b < (int) sizeof(m_save.equipment.rune[0])) m_save.equipment.rune[a][b] = (uint8_t) atoi(w[2].c_str());
			}
			else if (c == "equip") { m_save.equipment.equipped[atoi(w[2].c_str())] = (int8_t) atoi(w[3].c_str()); player->SetPlayerStats(&m_save); }
			else if (c == "rune") m_save.equipment.equippedRune[atoi(w[2].c_str())] = (int8_t) atoi(w[3].c_str());
			else if (c == "credits")   // credits <seconds already gone>, "credits title" the title screen's
			{
				const bool title = text(2) == "title";
				m_creditsFromTitle = title;
				m_credits.Open(m_save, player != nullptr ? LookOf(player) : GameOverScreen::HeroLook(), !title);
				if (!title && w.size() > 2) m_credits.Skip(atof(w[2].c_str()));
				m_state = State::Credits;
			}
			else if (c == "screen")
			{
				const std::string s = text(2);
				if (s == "title") OpenTitle();
				else if (s == "manor") { m_state = State::Manor; m_manor.Open(m_save); }
				else if (s == "lineage") { m_state = State::Lineage; m_lineage.Open(m_save, m_generator); }
				else if (s == "smith" || s == "enchant") { m_shop = s == "smith" ? &m_smith : &m_enchant; m_shop->Open(m_save, MaxWeight()); m_state = State::Shop; }
				else if (s == "ending") { m_ending.Open(m_assets.c_str(), m_save); m_state = State::Ending; }
				else if (s == "castle") m_state = State::Castle;
				else printf("SCRIPT unknown screen %s\n", s.c_str());
			}
			else if (c == "getitem")
			{
				GetItem::Reward r;
				r.type = (int) num(2, 0); r.x = (int) num(3, 0); r.y = (int) num(4, 0); r.stat2 = (int) num(5, 0); r.stat3 = (int) num(6, 0);
				if (player != nullptr) { r.worldX = player->X(); r.worldY = player->Y(); }
				GetItem::Push(r);
			}
			else if (c == "dialogue" || c == "choice") m_dialogue.Open(join(2).c_str(), m_save.hero.isFemale, c == "choice" ? "ConfirmTest1" : nullptr);
			else if (c == "quit") m_quit = true;
			else if (c == "shot") shot = w[2];
			else if (c == "down") held |= Button(w[2]);
			else if (c == "up") held &= ~Button(w[2]);
			else if (c == "tap")
			{
				held |= Button(w[2]);
				Step s{ now + num(3, 0.1f), { "0", "up", w[2] } };
				size_t i = 0;
				while (i < steps.size() && steps[i].at <= s.at) i++;
				steps.insert(steps.begin() + i, s);
			}
			else if (player == nullptr) printf("SCRIPT %s: no castle\n", c.c_str());
			else if (c == "secret")   // to the compass's door
			{
				for (RoomObj *r : m_level->RoomList())
					if (r->LinkedRoom() >= 0 && r->LinkedRoom() < (int) m_level->RoomList().size() && m_level->RoomList()[r->LinkedRoom()]->Name() == "Compass")
					{
						const RoomObj::DoorInfo &d = r->DoorList().back();
						player->X(d.x + 60);
						player->Y(d.y + d.height - (player->TerrainBounds().Bottom() - player->Y()) - 2);
						printf("SECRET %s\n", r->Name().c_str());
						break;
					}
			}
			else if (c == "pos")
			{
				const RoomObj *r = m_level->CurrentRoom();
				player->X(r->X() + num(2, 0));
				if (w.size() > 3) player->Y(r->Y() + num(3, 0));
			}
			else if (c == "health") player->CurrentHealth = num(2, 1);
			else if (c == "mana") player->CurrentMana = num(2, 1);
			else if (c == "flip") player->Flip(w[2] == "1" ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
			else if (c == "enemy") 
			{
				static const char *const DIFFICULTY[] = { "BASIC", "ADVANCED", "EXPERT", "MINIBOSS" };
				const RoomObj *r = m_level->CurrentRoom();
				if (EnemyObj *e = m_level->AddEnemyToCurrentRoom((uint8_t) atoi(w[2].c_str()), Vector2(r->X() + num(4, 0), r->Y() + num(5, 0)), DIFFICULTY[atoi(w[3].c_str()) & 3])) e->ApplyLevelGains(5);
			}
			else if (c == "stats")
			{
				for (int t = 1; t < EnemyType::Total; t++)
					for (int d = 0; d < 4; d++) DumpStats(t, d, atoi(w[2].c_str()), player);
			}
			else if (c == "god") Cheats::GodMode = w[2] == "1";
			else if (c == "killroom") m_level->DamageAllEnemies(999999);
			else if (c == "kill") { Cheats::GodMode = player->ForceInvincible = false; player->HitPlayer(99999, player->X()); }
			else if (c == "rooms" || c == "key")
			{
				size_t i = 0;
				bool found = false;
				for (const Levels::PlacedRoom &p : m_level->Castle().rooms)
				{
					const Levels::RoomTemplate &t = m_level->Template(p.templ);
					const std::string file = t.mapFile.substr(0, t.mapFile.find('.'));
					const std::string key = file + ":" + std::to_string((int) t.x) + "," + std::to_string((int) t.y);
					if (c == "rooms") printf("ROOM %s tag=%s key=%s type=%d rev=%s %g,%g %dx%d\n", p.name.c_str(), p.tag.c_str(), key.c_str(), (int) p.levelType, p.reversed ? "True" : "False", p.x, p.y, p.width, p.height);
					else if (!found && key == w[2] && (int) p.levelType == atoi(w[3].c_str()) && p.reversed == (w[4] == "1")) { warp(i, 5); found = true; }
					i++;
				}
				if (c == "key" && !found) printf("SCRIPT no room %s\n", w[2].c_str());
			}
			else if (c == "drop")   // <type> <x> <y>: an item, in the room's units
				m_level->DropItem(Vector2(m_level->CurrentRoom()->X() + (float) atof(w[3].c_str()), m_level->CurrentRoom()->Y() + (float) atof(w[4].c_str())), atoi(w[2].c_str()), 10);
			else if (c == "abort") std::terminate();   // what log.txt then says
			else if (c == "song") Audio::PlayMusic(w[2].c_str());
			else if (c == "sound") Audio::PlaySound(w[2].c_str());
			else if (c == "drops")
				m_level->PrintItemDrops();
			else if (c == "boss")   // <level type> [Boss|ChallengeBoss]: at the boss room's own door
			{
				for (const RoomObj *r : m_level->RoomList())
					if (r->Name() == (w.size() > 3 ? w[3] : "Boss") && ((int) r->LevelType() == atoi(w[2].c_str()) || (w.size() > 4 && w[4] == r->Tag())) && (w.size() < 5 || w[4] == r->Tag()))
						for (const RoomObj::DoorInfo &d : r->DoorList())
							if (d.bossDoor)
							{
								player->UpdateCollisionBoxes();
								player->X(d.x + d.width / 2.0f);
								player->Y(d.y + d.height - (player->TerrainBounds().Bottom() - player->Y()) - 1);
							}
			}
			else if (c == "room" && w[2] == "name")
			{
				size_t i = 0;
				for (const RoomObj *r : m_level->RoomList())
				{
					if (r->Name() == w[3] && (w.size() < 5 || w[4] == "-" || r->Tag() == w[4])) { warp(i, 5); break; }
					i++;
				}
			}
			else if (c == "hp")
			{
				printf("HP %s %d %d :", w[0].c_str(), (int) player->CurrentHealth, (int) player->CurrentMana);
				for (EnemyObj *e : m_level->CurrentRoom()->EnemyList())
					if (e != nullptr && !e->IsKilled && !e->Dying()) printf(" %d=%d", (int) e->Type, (int) e->CurrentHealth);
				printf("\n");
			}
			else if (c == "clear")
			{
				for (EnemyObj *e : m_level->CurrentRoom()->EnemyList())
					if (e != nullptr && !e->IsKilled) e->Kill(false);
				m_level->DestroyAllProjectiles();
			}
			else if (c == "beaten") { OnCastleBeaten(); return; }   // the last boss is dead
			else if (c == "oneway")   // onto the first platform open from below
			{
				for (RoomObj *r : m_level->RoomList())
				{
					const TerrainObj *found = nullptr;
					for (const TerrainObj *t : r->TerrainObjList())
						if (t->CollidesTop() && !t->CollidesBottom()) { found = t; break; }
					if (found == nullptr || r->Name() == "Start") continue;
					printf("ONEWAY %s at %d %d size %d %d\n", r->Name().c_str(), found->TerrainBounds().X - (int) r->X(), found->TerrainBounds().Y - (int) r->Y(), found->TerrainBounds().Width, found->TerrainBounds().Height);
					player->X(found->TerrainBounds().X + found->TerrainBounds().Width / 2.0f);
					player->Y((float) found->TerrainBounds().Top() - 60);
					break;
				}
			}
			else if (c == "dump")
			{
				RoomObj *r = m_level->CurrentRoom();
				printf("CONTROLS locked %d state %d held %x\n", (int) player->ControlsLocked, player->State, held);
				printf("DUMP %s camera %.1f %.1f\n", r->Name().c_str(), m_level->Camera()->X() - r->X(), m_level->Camera()->Y() - r->Y());
				Dump("player", player, player->SpriteName(), r);
				for (EnemyObj *e : r->EnemyList()) Dump("enemy", e, e->SpriteName(), r);
				for (ProjectileObj *p : m_level->Projectiles()) Dump("proj", p, p->Sprite()->SpriteName(), r);
				for (ChestObj *chest : r->ChestList())
					printf("DUMP chest condition %d state %d open %d at %.0f %.0f\n", chest->ConditionType(), chest->IsFairyChest() ? static_cast<FairyChestObj *>(chest)->State : -1, (int) chest->IsOpen(), chest->X() - r->X(), chest->Y() - r->Y());
			}
			else printf("SCRIPT unknown %s\n", c.c_str());
			fflush(stdout);
		}
	}

	void GameFlow::ScriptShot(const uint32_t *frame)
	{
		if (shot.empty() || GFX_DUAL_SCREEN) return;   // (the 3DS has no frame buffer to save)
		if (FILE *f = fopen(shot.c_str(), "wb"))
		{
			fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
			for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
			{
				const uint8_t px[3] = { (uint8_t) (frame[i] >> 16), (uint8_t) (frame[i] >> 8), (uint8_t) frame[i] };
				fwrite(px, 1, 3, f);
			}
			fclose(f);
		}
		shot.clear();
	}
}

#endif
