#include "CreditsScreen.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"
#include "../GameObjects/Player/PlayerObj.h"
#include "../Types/PlayerPart.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

using DS2DEngine::ObjContainer;
using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u;
		const double SCROLL = 75, SWAP = 15;          // m_scrollDuration, over its five backgrounds
		const double MANOR = SCROLL + 0.5, COMPLETE = MANOR + 3.5;   // PerformSwap("Manor"), CreditsComplete
		enum { CASTLE, GARDEN, TOWER, DUNGEON, OUTSIDE, MANOR_SCENE };

		// InitializeCredits: "@ID" lines are the small titles; "a|b" the portrait of a line
		const char *const CREDITS[] = {
			"@LOC_ID_CREDITS_SCREEN_6", "Cellar Door Games", "", "",
			"@LOC_ID_CREDITS_SCREEN_7", "Teddy Lee|Teddy_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_8", "Kenny Lee|Kenny_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_9", "Marie-Christine Bourdua|MC_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_10", "Glauber Kotaki|Glauber_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_11", "Gordon McGladdery (A Shell in the Pit)|Gordon_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_12", "Judson Cowan (Tettix)|Judson_Sprite", "", "",
			"@LOC_ID_CREDITS_SCREEN_13", "Benny Lee", "", "",
			"@LOC_ID_CREDITS_SCREEN_25", "David Man", "", "",
			"@LOC_ID_CREDITS_SCREEN_14", "Alessio Mellina", "", "",
			"@LOC_ID_CREDITS_SCREEN_15", "John Won", "", "",
			"@LOC_ID_CREDITS_SCREEN_16", "Ryan & Michelle Lee", "", "",
			"@LOC_ID_CREDITS_SCREEN_17", "Jenny Lee", "", "",
			"@LOC_ID_CREDITS_SCREEN_18", "Amber Campbell (Phedran), Amir Rao, Blair Hurm Cowan, Caitlin Groves",
			"Doug Culp, Eric Lee Lewis, Nathan Vella, Priscila Garcia, Rima Singh",
			"Scott Barcik, Stephen Goldstein, Tyler Mayes, Will Turnbull", "John 'Duke' Wain", "", "",
			"@LOC_ID_CREDITS_SCREEN_19", "Jake Hirshey, Joshua Hornsby, Mark Wallace", "Peter Lee, Sean Fleming", "", "", "", "", "", "",
			"@LOC_ID_CREDITS_SCREEN_20", "Ethan 'flibitijibibo' Lee", "", "",
			"@LOC_ID_CREDITS_SCREEN_21", "David Gow, Forrest Loomis,", "Jorgen Tjerno, Marcus Moller, Matthias Niess, ",
			"Stanislaw Gackowski, Stefano Angeleri", "", "", "", "", "", "",
			"@LOC_ID_CREDITS_SCREEN_23", "Babel Media", "", "",
			"@LOC_ID_CREDITS_SCREEN_24", "Universally Speaking", "Tobias Gut (@LOC_ID_OPTIONS_LANGUAGE_GERMAN)",
			"Virtualname (@LOC_ID_OPTIONS_LANGUAGE_CHINESE)", "", "", "",
			"@LOC_ID_CREDITS_SCREEN_22",
		};

		struct Scene { const char *bg, *ground, *border, *prop1, *prop2, *prop3; };
		const Scene SCENES[] = {
			{ "CastleBG1_Sprite", "CastleFG1_Sprite", "CastleBorder_Sprite", "CastleAssetWindow1_Sprite", "CastleAssetBackTorch_Character", "CastleAssetCandle1_Character" },
			{ "GardenBG_Sprite", "GardenFG_Sprite", "GardenBorder_Sprite", "GardenFloatingRock3_Sprite", "GardenFairy_Character", "GardenLampPost1_Character" },
			{ "TowerBG2_Sprite", "TowerFG2_Sprite", "TowerBorder2_Sprite", "TowerHole4_Sprite", nullptr, "TowerPedestal2_Character" },
			{ "DungeonBG1_Sprite", "DungeonFG1_Sprite", "DungeonBorder_Sprite", "DungeonPrison1_Sprite", "DungeonChain2_Character", "DungeonTorch2_Character" },
			{ "GardenBG_Sprite", "GardenFG_Sprite", "StartingRoomFloor_Sprite", nullptr, "CreditsGrass_Character", "CreditsTree_Character" },
		};

		float Clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : (float) v; }
		uint32_t Faded(uint32_t colour, float a) { return (colour & 0xFFFFFFu) | (uint32_t) (a * 255) << 24; }

		// The world's 1320x720 in the frame: half as large, 60 from the top
		float FX(float x) { return x * 0.5f; }
		float FY(float y) { return y * 0.5f + 60; }

		void Fill(float x0, float y0, float x1, float y1)
		{
			const int l = (int) lroundf(x0), t = (int) lroundf(y0), r = (int) lroundf(x1), b = (int) lroundf(y1);
			if (r > l && b > t) gfx_fill(l, t, r - l, b - t, BLACK);
		}
	}

	void CreditsScreen::Close()
	{
		for (SpriteObj **s : { &m_bg, &m_ground, &m_border, &m_outside, &m_portrait, &m_prop1 }) { delete *s; *s = nullptr; }
		for (ObjContainer **c : { &m_prop[1], &m_prop[2], &m_hero, &m_manor }) { delete *c; *c = nullptr; }
		for (Relative &r : m_family) { delete r.body; r = Relative(); }
		m_sky.Clear();
		for (const std::string &sheet : m_loaded) SpriteSystem::SpriteLibrary::FreeSheet(sheet.c_str());
		m_loaded.clear();
		m_open = false;
	}

	bool CreditsScreen::LoadContent(const char *assetsDir)
	{
		m_assets = assetsDir;
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		return m_font.Load(assetsDir, "Junicode") && m_large.Load(assetsDir, "JunicodeLarge");
	}

	// A sheet another screen may have freed
	void CreditsScreen::Need(const char *sheet, const char *sprite)
	{
		if (SpriteSystem::SpriteLibrary::ContainsSprite(sprite)) return;
		if (SpriteSystem::SpriteLibrary::LoadSheet(m_assets.c_str(), sheet)) m_loaded.push_back(sheet);
	}

	void CreditsScreen::Open(const Save::GameState &save, const GameOverScreen::HeroLook &look, bool ending)
	{
		Close();
		m_open = true;
		m_ending = ending;
		m_heir = save.hero;
		m_look = look;
		m_time = m_hint = 0;
		m_idle = m_cheer = m_exit = false;
		const int minutes = (int) (save.TotalHoursPlayed * 60) % 60;
		m_children = std::string(Text::Loc::Get("LOC_ID_CREDITS_SCREEN_2")) + ": " + std::to_string(save.TimesDead);
		m_playTime = std::string(Text::Loc::Get("LOC_ID_CREDITS_SCREEN_3")) + " - " + std::to_string((int) save.TotalHoursPlayed) + (minutes < 10 ? ":0" : ":") + std::to_string(minutes);

		// The names, on the bottom screen of the 3DS in its own pixels
		if (GFX_DUAL_SCREEN) m_pitch = 18;
		const float room = !GFX_DUAL_SCREEN ? 640 : ending ? 308 : 388;
		m_lines.clear();
		for (const char *c : CREDITS)
		{
			Line line = { c, c[0] == '@', nullptr, 0, 0 };
			if (const char *bar = strchr(c, '|'))
			{
				line.text.resize((size_t) (bar - c));
				line.portrait = bar + 1;
			}
			const size_t id = line.text.find('@');
			if (id != std::string::npos)
			{
				const size_t end = line.text.find(')', id);
				const std::string tail = end == std::string::npos ? "" : line.text.substr(end);
				line.text = line.text.substr(0, id) + Text::Loc::Get(line.text.substr(id, end == std::string::npos ? end : end - id).c_str() + 1) + tail;
			}
			// The longest are written smaller, and leave room for the portrait
			line.scale = GFX_DUAL_SCREEN ? (line.title ? 0.28f : 0.34f) : line.title ? 0.25f : 0.3f;
			line.width = m_font.Width(line.text.c_str()) * line.scale;
			const float most = GFX_DUAL_SCREEN && line.portrait != nullptr ? room - 96 : room;
			if (line.width > most)
			{
				line.scale *= most / line.width;
				line.width = most;
			}
			m_lines.push_back(line);
		}

		Need("portraitSpritesheet", "Teddy_Sprite");
		m_portrait = new SpriteObj("Teddy_Sprite");
		m_portrait->ForceDraw(true);
		m_portrait->OutlineWidth(2);
		m_portrait->Scale(GFX_DUAL_SCREEN ? Vector2(2, 2) : Vector2(1.5f, 1.5f));
		if (!ending)
		{
			Audio::PlayMusic("CreditsSong");   // the ending's drums go on
			return;
		}

		Need("playerSpritesheetBig", "PlayerWalkingLegs_Sprite");
		Need("castleTerrainSpritesheet", "CastleBG1_Sprite");
		Need("gardenTerrainSpritesheet", "GardenBG_Sprite");
		Need("towerTerrainSpritesheet", "TowerBG2_Sprite");
		Need("dungeonTerrainSpritesheet", "DungeonBG1_Sprite");
		Need("startingRoomSpritesheet", "CreditsTree_Sprite");
		Need("traitsCastleSpritesheet", "TraitsBGMask_Sprite");
		Need("manorExtraSpritesheet", "TraitsBG_Sprite");
		Need("parallaxBGSpritesheet", "ParallaxMoon_Sprite");

		auto still = [](const char *name, float y)
		{
			SpriteObj *s = new SpriteObj(name);
			s->Scale(Vector2(2, 2));
			s->Y(y);
			s->ForceDraw(true);
			return s;
		};
		m_bg = still("CastleBG1_Sprite", 200);
		m_ground = still("CastleFG1_Sprite", 440);
		m_border = still("CastleBorder_Sprite", 440);
		m_prop1 = still("CastleAssetWindow1_Sprite", 220);
		m_outside = still("TraitsBG_Sprite", 0);
		m_outside->Scale(Vector2(1, 1));
		m_outside->Scale(Vector2(1320.0f / m_outside->Width(), 1320.0f / m_outside->Width()));
		const float x[3] = { 0, 500, 1000 }, y[3] = { 220, 330, 440 };
		for (int i = 0; i < 3; i++)
		{
			m_propX[i] = x[i];
			if (i == 0) continue;
			m_prop[i] = new ObjContainer(i == 1 ? "CastleAssetBackTorch_Character" : "CastleAssetCandle1_Character");
			m_prop[i]->Scale(Vector2(2, 2));
			m_prop[i]->Y(y[i]);
			m_prop[i]->ForceDraw(true);
		}
		m_manor = new ObjContainer("TraitsCastle_Character");
		m_manor->Scale(Vector2(2, 2));
		m_manor->ForceDraw(true);
		for (int i = 0; i < m_manor->NumChildren(); i++) m_manor->GetChildAt(i)->Visible(false);
		for (int r = 0; r < Skills::GRID_ROWS; r++)
			for (int c = 0; c < Skills::GRID_COLS; c++)
			{
				const int piece = Skills::MANOR_PIECE[r][c];
				if (piece >= 0 && piece < m_manor->NumChildren() && save.skills.Level(Skills::SKILL_GRID[r][c]) > 0) m_manor->GetChildAt(piece)->Visible(true);
			}

		m_hero = new ObjContainer("PlayerWalking_Character");
		m_hero->X(640);
		m_hero->Flip(SpriteEffects::FlipHorizontally);
		m_hero->OutlineWidth(2);
		m_hero->AnimationDelay(1 / 10.0f);
		m_hero->ForceDraw(true);
		SetPlayerStyle("Walking");
		m_hero->PlayAnimation(true);

		// The spouse and two children, their armour at random
		const float from[3] = { -200, -270, -330 }, height[3] = { 400, 415, 420 }, scale[3] = { 2, 1.2f, 1 }, duration[3] = { 3, 3, 2 };
		for (int i = 0; i < 3; i++)
		{
			Relative &r = m_family[i];
			r.from = r.x = from[i];
			r.y = height[i];
			r.duration = duration[i];
			r.female = i == 0 ? m_heir.isFemale == m_heir.HasTrait(TraitType::Gay) : rand() % 2 == 0;
			r.heir.isFemale = r.female;
			r.heir.headPiece = (uint8_t) (1 + rand() % PlayerPart::NumHeadPieces);
			r.heir.chestPiece = (uint8_t) (1 + rand() % PlayerPart::NumChestPieces);
			r.heir.shoulderPiece = (uint8_t) (1 + rand() % PlayerPart::NumShoulderPieces);
			r.body = new ObjContainer("PlayerWalking_Character");
			r.body->Scale(Vector2(scale[i], scale[i]));
			r.body->OutlineWidth(2);
			r.body->AnimationDelay(1 / 10.0f);
			r.body->ForceDraw(true);
			DressRelative(r, "Walking");
			r.body->PlayAnimation(true);
		}
		m_scene = 0;
		PerformSwap(CASTLE);
	}

	void CreditsScreen::SetPlayerStyle(const char *animation)
	{
		const std::string sprite = std::string("Player") + animation + "_Character";
		GameOverScreen::DressAs(m_hero, sprite.c_str(), m_look, m_heir);
		if (m_look.visible.empty())   // no castle before (tests)
			for (int part : { PlayerPart::Wings, PlayerPart::Extra, PlayerPart::Glasses }) m_hero->GetChildAt(part)->Visible(false);
		m_hero->GetChildAt(PlayerPart::Light)->Visible(false);
		m_hero->GetChildAt(PlayerPart::Boobs)->Visible(m_heir.isFemale);
		m_hero->GetChildAt(PlayerPart::Bowtie)->Visible(m_heir.isFemale);
		m_hero->Scale(Vector2(m_look.scale, m_look.scale));
		m_hero->CalculateBounds();
		m_hero->Y(435 - (m_hero->Bounds().Bottom() - m_hero->Y()));
	}

	void CreditsScreen::DressRelative(Relative &r, const char *animation)
	{
		r.body->ChangeSprite(std::string("Player") + animation + "_Character");
		PlayerObj::WearPieces(r.body, r.heir);
		const Color pink(251, 156, 172), red(255, 0, 0);
		r.body->GetChildAt(PlayerPart::Bowtie)->TextureColor(pink);
		for (int part : { PlayerPart::Hair, PlayerPart::Cape, PlayerPart::Neck }) r.body->GetChildAt(part)->TextureColor(red);
		r.body->GetChildAt(PlayerPart::Sword2)->TextureColor(Color(11, 172, 239));
		for (int part : { PlayerPart::Glasses, PlayerPart::Extra, PlayerPart::Light, PlayerPart::Wings }) r.body->GetChildAt(part)->Visible(false);
		r.body->GetChildAt(PlayerPart::Bowtie)->Visible(r.female);
		r.body->GetChildAt(PlayerPart::Boobs)->Visible(r.female);
	}

	void CreditsScreen::PerformSwap(int scene)
	{
		m_scene = scene;
		if (scene == MANOR_SCENE) return;
		const Scene &s = SCENES[scene];
		m_bg->ChangeSprite(s.bg);
		m_ground->ChangeSprite(s.ground);
		m_border->ChangeSprite(s.border);
		if (s.prop1) m_prop1->ChangeSprite(s.prop1);
		m_prop1->Visible(s.prop1 != nullptr);
		if (s.prop2) m_prop[1]->ChangeSprite(s.prop2);
		m_prop[1]->Visible(s.prop2 != nullptr);
		m_prop[2]->ChangeSprite(s.prop3);
		for (int i = 1; i < 3; i++)
		{
			m_prop[i]->AnimationDelay(1 / 10.0f);
			m_prop[i]->PlayAnimation(true);
		}
		if (scene == OUTSIDE) m_prop[1]->Y(440);   // "Hack to link it to the ground."
	}

	bool CreditsScreen::Update(uint32_t pressed, double dt)
	{
		m_time += dt;
		m_hint -= dt;
		m_camera.ElapsedTotalSeconds(dt);
		if (m_ending)
		{
			const int scene = m_time < SWAP + 0.5 ? 0 : (int) fmin((m_time - 0.5) / SWAP, 5);
			if (scene != m_scene) PerformSwap(scene);
			for (float &x : m_propX)
			{
				x += 200 * (float) dt;
				if (x > 930) x -= (float) (1000 + rand() % 2001);
			}
			if (m_time > COMPLETE && !m_idle) { m_idle = true; SetPlayerStyle("Idle"); m_hero->PlayAnimation(true); }
			if (m_time > COMPLETE + 0.5 && !m_cheer) { m_cheer = true; SetPlayerStyle("LevelUp"); m_hero->PlayAnimation(false); }
			static const double START[3] = { COMPLETE + 1, COMPLETE + 1.1, COMPLETE + 3 };
			for (int i = 0; i < 3; i++)
			{
				Relative &r = m_family[i];
				r.x = r.from + 600 * Clamp01((m_time - START[i]) / r.duration);
				if (r.arrived || m_time < START[i] + r.duration) continue;
				r.arrived = true;
				DressRelative(r, "LevelUp");
				r.body->PlayAnimation(false);
				if (i == 2) m_exit = true;   // m_allowExit
			}
		}
		if (!(m_ending ? m_exit : true) || !(pressed & (BTN_A | BTN_B | BTN_START))) return false;
		if (!m_exit && m_hint <= 0) { m_hint = 4; return false; }   // the first press only says how to leave
		Close();
		return true;
	}

	void CreditsScreen::DrawScene(uint32_t *frame)
	{
		(void) frame;
		const float t = (float) m_time, manor = Clamp01((m_time - MANOR) / 3);
		const bool atManor = m_scene == MANOR_SCENE;
		if (atManor || m_scene == OUTSIDE)
		{
			// the manor comes in with the last steps
			m_outside->Position(Vector2(atManor ? -300 * (1 - manor) : 0, atManor ? -260 : 0));
			gfx_depth(1);
			m_outside->Draw(&m_camera);
			gfx_depth(0);
		}
		else
		{
			if (m_scene == GARDEN || m_scene == CASTLE || m_scene == TOWER) m_sky.DrawSky(&m_camera);   // Game.ParallaxEffect
			gfx_depth(0.6f);
		}
		auto strip = [&](SpriteObj *s)
		{
			// three pictures side by side, the first come back behind the last
			const float w = floorf(s->Width());
			float x = 930 - fmodf(930 - fmodf(660 + 200 * t, w), w);
			for (int i = 0; i < 4; i++, x -= w)
			{
				s->X(x);
				s->Draw(&m_camera);
			}
		};
		if (!atManor)
		{
			if (m_scene != OUTSIDE) strip(m_bg);
			gfx_depth(0);
			strip(m_ground);
			strip(m_border);
		}
		else
		{
			m_manor->Position(Vector2(-300 * (1 - manor), -260));
			gfx_depth(0.4f);
			m_manor->Draw(&m_camera);
			gfx_depth(0);
		}
		if (!atManor)
		{
			m_prop1->X(m_propX[0]);
			m_prop1->Draw(&m_camera);
			for (int i = 1; i < 3; i++)
			{
				m_prop[i]->X(m_propX[i]);
				m_prop[i]->Draw(&m_camera);
			}
		}
		m_hero->X(640 - 150 * Clamp01((m_time - MANOR) / 3.5));
		m_hero->Draw(&m_camera);
		PlayerObj::DrawFace(&m_camera, m_hero, m_heir);
		for (Relative &r : m_family)
		{
			if (r.x <= r.from) continue;
			r.body->Position(Vector2(r.x, r.y));
			r.body->Draw(&m_camera);
		}

		// The black borders: the sides close half a second before each new
		// background, open again, and go away for the manor
		float closed = 0;
		if (m_time < SCROLL + 0.5 && m_time > SWAP)
		{
			const double phase = fmod(m_time, SWAP);
			closed = phase < 0.5 ? (float) (phase / 0.5) : phase < 1 ? (float) (2 - phase / 0.5) : 0;
		}
		const float side = atManor ? 200 - 800 * manor : 200 * closed, top = atManor ? -500 * Clamp01((m_time - MANOR) / 2.5) : 0;
		Fill(-40, 0, FX(450 + side), 480);
		Fill(FX(850 - side), 0, 680, 480);
		Fill(-40, 0, 680, fmaxf(FY(240 + top), 60));
		Fill(-40, FY(460), 680, 480);
	}

	void CreditsScreen::DrawNames(uint32_t *frame, float centre, float top, float height)
	{
		// From under the screen to 50 over it, then again (ResetScroll)
		const double at = m_ending ? m_time : fmod(m_time, SCROLL + 1);
		const float distance = height + (m_lines.size() - 1) * m_pitch + 50;
		float y = top + height - (float) (at / SCROLL) * distance;
		for (const Line &line : m_lines)
		{
			const float halfW = GFX_DUAL_SCREEN ? 30.0f : 22.0f;
			if (line.portrait != nullptr && y > top - 40 && y < top + height + 40)
			{
				m_portrait->ChangeSprite(line.portrait);
				const float left = centre - line.width / 2, x = fmaxf(left - 50, halfW - (GFX_DUAL_SCREEN ? 4 : 0));
				m_portrait->Position(Vector2((x - 320) * 2 + 660, (y - 240) * 2 + 360));
				m_portrait->Draw(&m_camera);
			}
			if (!line.text.empty() && y > top - m_pitch && y < top + height)
				m_font.DrawOutlined(frame, line.text.c_str(), centre, y, line.scale, WHITE, BLACK, 1, Text::Align::Centre);
			y += m_pitch;
		}
	}

	// CreditsComplete: the thanks, the children, the time
	void CreditsScreen::DrawEnd(uint32_t *frame, float centre, float y, float scale)
	{
		const struct { const std::string text; float y, size; double delay; } LINES[] = {
			{ Text::Loc::Get("LOC_ID_CREDITS_SCREEN_1"), 0, 0.42f, 0 }, { m_children, 45, 0.26f, 0.2 }, { m_playTime, 70, 0.26f, 0.4 } };
		for (const auto &l : LINES)
		{
			const float a = Clamp01((m_time - COMPLETE - l.delay) / 2);
			if (a > 0.01f) m_large.DrawOutlined(frame, l.text.c_str(), centre, y + l.y * scale, l.size * scale, Faded(WHITE, a), Faded(BLACK, a), 1, Text::Align::Centre);
		}
	}

	void CreditsScreen::Draw(uint32_t *frame)
	{
		if (!m_open) return;
		gfx_begin(frame);
		gfx_clear(BLACK);
		std::string leave = Text::Loc::Get("LOC_ID_CREDITS_SCREEN_4_NEW");
		const size_t at = leave.find("[Input:0]");
		if (at != std::string::npos) leave.replace(at, 9, "A");
		const float hint = m_exit ? Clamp01((m_time - COMPLETE - 5) / 0.5) : Clamp01(m_hint / 0.5);
		if (GFX_DUAL_SCREEN)
		{
			if (m_ending)
			{
				// The window twice as large, across the screen; the manor in the castle's own pixels
				const float k = Clamp01((m_time - MANOR) / 3), zoom = 2 - k;
				gfx_view(GFX_TOP_SCREEN, zoom, 315 + (250 - 315) * k - 200 / zoom, 235 + (174 - 235) * k - 120 / zoom);
				DrawScene(frame);
				gfx_view(GFX_BOTTOM_VIEW);
				DrawNames(frame, 160, 0, 240);
				DrawEnd(frame, 160, 50, 0.9f);
			}
			else
			{
				gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
				DrawNames(frame, 200, 0, 240);
				gfx_view(GFX_BOTTOM_VIEW);
			}
			if (hint > 0.01f) m_font.DrawOutlined(frame, leave.c_str(), 160, 214, 0.32f, Faded(WHITE, hint), Faded(BLACK, hint), 1, Text::Align::Centre);
			gfx_view(GFX_WORLD_VIEW);
			return;
		}
		if (m_ending) DrawScene(frame);
		DrawNames(frame, 320, 60, 360);
		DrawEnd(frame, 330, FY(480), 1);
		gfx_fill(0, 0, SCREEN_W, 60, BLACK);
		gfx_fill(0, 420, SCREEN_W, 60, BLACK);
		if (hint > 0.01f) m_font.DrawOutlined(frame, leave.c_str(), 635, 386, 0.3f, Faded(WHITE, hint), Faded(BLACK, hint), 1, Text::Align::Right);
	}
}
