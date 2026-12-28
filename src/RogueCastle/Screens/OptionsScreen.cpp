#include "OptionsScreen.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"
#include "../Game.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using DS2DEngine::ObjContainer;
using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u, YELLOW = 0xFFFFFF00u;
		const char *const NAMES[] = { "LOC_ID_MUSICVOL_OPTIONS_1", "LOC_ID_SFXVOL_OPTIONS_1",
			"LOC_ID_OPTIONS_LANGUAGE_TITLE", "LOC_ID_QUICKDROP_OPTIONS_1", "3D effect", "LOC_ID_UNLOCK_TRAITOR_OPTIONS", "LOC_ID_BACK_TO_MENU_OPTIONS_1", "LOC_ID_EXIT_ROGUE_LEGACY_OPTIONS_1" };
		// The game has no texts for these
		const struct { const char *name, *hint; } STEREO_MODES[GFX_3D_MODES] = {
			{ "Off", "Flat picture" }, { "Background", "The scenery lies behind the screen" },
			{ "Deep", "The scenery lies far behind" }, { "Pop-out", "Hero, enemies and effects stand out" },
			{ "Diorama", "Far scenery, and the heroes stand out" } };
		const float ITEM_X = 420, TEXT_OFFSET = 300;   // OptionsObj.X, m_optionsTextOffset

		float SX(float x) { return (x - 660) * 0.5f + SCREEN_W / 2; }
		float SY(float y) { return (y - 360) * 0.5f + SCREEN_H / 2; }

		SpriteObj *Make(const char *name)
		{
			SpriteObj *s = new SpriteObj(name);
			s->ForceDraw(true);
			return s;
		}

		float Clamp(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
	}

	OptionsScreen::~OptionsScreen()
	{
		delete m_plate; delete m_title; delete m_bar; delete m_volumeBG; delete m_volume;
	}

	bool OptionsScreen::LoadTitle(const char *assetsDir)
	{
		bool ok = true;
		// The translated titles are on the language sheet
		SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "titlesSpritesheet");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite(Text::Loc::Sprite("OptionsScreenTitle_Sprite").c_str()))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "languageSpritesheet");
		delete m_title;
		m_title = Make(Text::Loc::Sprite("OptionsScreenTitle_Sprite").c_str());   // Game.ChangeBitmapLanguage
		if (strcmp(Text::Loc::Language(), "uk") == 0) m_title->Scale(Vector2(0.5f, 0.5f));   // the port's own picture is larger
		m_title->Position(Vector2(1320 / 2.0f, 720 / 2.0f - m_plate->Width() / 2 + 60));
		return ok;
	}

	bool OptionsScreen::LoadContent(const char *assetsDir, const char *configPath)
	{
		m_configPath = configPath;
		m_assetsDir = assetsDir;
		for (int i = 0; i < Text::Loc::LANGUAGE_COUNT; i++)
			if (strcmp(Text::Loc::Language(), Text::Loc::LANGUAGES[i]) == 0) m_language = i;
		bool ok = m_font.Load(assetsDir, "Junicode");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("OptionsBar_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "uiExtraSpritesheet") && ok;
		m_plate = new ObjContainer("SkillUnlockPlate_Character");
		m_plate->ForceDraw(true);
		m_plate->Position(Vector2(1320 / 2.0f, 720 / 2.0f));
		ok = LoadTitle(assetsDir) && ok;
		m_bar = Make("OptionsBar_Sprite");
		m_volumeBG = Make("OptionsScreenVolumeBG_Sprite");
		m_volume = Make("OptionsScreenVolumeBar_Sprite");
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);

		FILE *f = fopen(configPath, "r");
		if (f != nullptr)
		{
			char key[32], value[32];
			while (fscanf(f, "%31s %31s", key, value) == 2)
			{
				if (strcmp(key, "music") == 0) m_music = Clamp((float) atof(value));
				else if (strcmp(key, "sfx") == 0) m_sfx = Clamp((float) atof(value));
				else if (strcmp(key, "quickdrop") == 0) Game::GameConfig.QuickDrop = atoi(value) != 0;
				else if (strcmp(key, "traitor") == 0) Game::GameConfig.UnlockTraitor = atoi(value);
				else if (strcmp(key, "stereo") == 0 && atoi(value) >= 0 && atoi(value) < GFX_3D_MODES) m_stereo = atoi(value);
			}
			fclose(f);
		}
		Apply();
		return ok;
	}

	void OptionsScreen::Apply()
	{
		// SoundManager.GlobalMusicVolume: the music sits under the effects
		Audio::SetVolumes(m_sfx, m_music * 0.625f);
		gfx_3d_mode(m_stereo);
	}

	void OptionsScreen::ApplyLanguage()
	{
		m_languageWait = 0;
		if (strcmp(Text::Loc::Language(), Text::Loc::LANGUAGES[m_language]) == 0) return;
		Text::Loc::Load(m_assetsDir.c_str(), Text::Loc::LANGUAGES[m_language]);
		Text::Font::LanguageChanged();
		SaveConfig();
	}

	std::string OptionsScreen::ConfigLanguage(const char *configPath)
	{
		std::string language = "en";   // the default: English
		if (FILE *f = fopen(configPath, "r"))
		{
			char key[32], value[32];
			while (fscanf(f, "%31s %31s", key, value) == 2)
				if (strcmp(key, "language") == 0)
					for (int i = 0; i < Text::Loc::LANGUAGE_COUNT; i++)
						if (strcmp(value, Text::Loc::LANGUAGES[i]) == 0) language = value;
			fclose(f);
		}
		return language;
	}

	void OptionsScreen::SaveConfig() const
	{
		FILE *f = fopen(m_configPath.c_str(), "w");
		if (f == nullptr) return;
		fprintf(f, "music %.2f\nsfx %.2f\nlanguage %s\nstereo %d\nquickdrop %d\ntraitor %d\n", m_music, m_sfx, Text::Loc::LANGUAGES[m_language], m_stereo,
			(int) Game::GameConfig.QuickDrop, Game::GameConfig.UnlockTraitor);
		fclose(f);
	}

	void OptionsScreen::Open(bool inCastle)
	{
		m_inCastle = inCastle;
		static const char *row = getenv("RL_DEBUG_OPTION");   // dev/test: the first entry chosen
		m_selected = row != nullptr ? atoi(row) % COUNT : 0;
		Audio::PlaySound("DialogueMenuOpen");
	}

	bool OptionsScreen::Shown(int entry) const
	{
		return entry == STEREO ? GFX_DUAL_SCREEN != 0 : entry == TRAITOR ? Game::GameConfig.UnlockTraitor > 0 : entry != BACK_TO_TITLE || m_inCastle;
	}

	const char *OptionsScreen::YesNo(int entry) const
	{
		return Text::Loc::Get((entry == TRAITOR ? Game::GameConfig.UnlockTraitor == 2 : Game::GameConfig.QuickDrop) ? "LOC_ID_QUICKDROP_OPTIONS_3" : "LOC_ID_QUICKDROP_OPTIONS_2");
	}

	OptionsScreen::Result OptionsScreen::Update(uint32_t pressed, double dt)
	{
		// The language comes once the choice stands still, or on the way out:
		// going past the Chinese does not load its large font
		if (m_languageWait > 0 && ((m_languageWait -= dt) <= 0 || (pressed & (BTN_A | BTN_B | BTN_START)))) ApplyLanguage();
		if (pressed & (BTN_UP | BTN_DOWN))
		{
			int step = (pressed & BTN_UP) ? COUNT - 1 : 1;
			do m_selected = (m_selected + step) % COUNT; while (!Shown(m_selected));
			Audio::PlaySound("Option_Menu_Nav");
		}
		if ((pressed & (BTN_LEFT | BTN_RIGHT)) && (m_selected == MUSIC || m_selected == SFX))
		{
			float delta = (pressed & BTN_RIGHT) ? 0.05f : -0.05f;
			float &v = m_selected == MUSIC ? m_music : m_sfx;
			v = Clamp(v + delta);
			Apply();
			if (m_selected == SFX) Audio::PlaySound("frame_swap");
		}
		if ((pressed & (BTN_LEFT | BTN_RIGHT)) && m_selected == LANGUAGE)
		{
			// The texts and their font change now, the title pictures when
			// the screen closes (GameFlow: their sheets are large)
			int n = Text::Loc::LANGUAGE_COUNT;
			m_language = (m_language + ((pressed & BTN_RIGHT) ? 1 : n - 1)) % n;
			m_languageWait = 0.6;
			Audio::PlaySound("frame_swap");
		}
		if ((pressed & (BTN_LEFT | BTN_RIGHT | BTN_A)) && m_selected == STEREO)
		{
			m_stereo = (m_stereo + ((pressed & BTN_LEFT) ? GFX_3D_MODES - 1 : 1)) % GFX_3D_MODES;
			Apply();
			SaveConfig();
			Audio::PlaySound("frame_swap");
		}
		if ((pressed & (BTN_LEFT | BTN_RIGHT | BTN_A)) && (m_selected == QUICKDROP || m_selected == TRAITOR))
		{
			if (m_selected == QUICKDROP) Game::GameConfig.QuickDrop = !Game::GameConfig.QuickDrop;
			else Game::GameConfig.UnlockTraitor = Game::GameConfig.UnlockTraitor == 2 ? 1 : 2;
			SaveConfig();
			Audio::PlaySound("frame_swap");
		}
		if (pressed & BTN_A)
		{
			if (m_selected == BACK_TO_TITLE || m_selected == QUIT) Audio::PlaySound("Option_Menu_Select");
			if (m_selected == BACK_TO_TITLE) { SaveConfig(); return Result::BackToTitle; }
			if (m_selected == QUIT) { SaveConfig(); return Result::Quit; }
		}
		if (pressed & (BTN_B | BTN_START))
		{
			SaveConfig();
			Audio::PlaySound("Options_Menu_Deselect");
			return Result::Closed;
		}
		return Result::Open;
	}

	// A small landscape with the layers of the chosen 3D mode
	void OptionsScreen::DrawStereoSample()
	{
		const int x = 296, y = 187, w = 70, h = 42;
		gfx_3d_front(1);
		gfx_depth(1);
		gfx_fill(x, y, w, h, 0xFF041D56u);
		gfx_fill(x + 44, y + 6, 9, 9, 0xFFF4E9B0u);              // the moon
		gfx_depth(0.6f);
		for (int i = 0; i < 4; i++) gfx_fill(x + 12 + 13 * i, y + 20 - 5 * (i & 1), 7, 18, 0xFF2C4A48u);
		gfx_depth(0);
		gfx_fill(x - 10, y - 2, 12, h + 4, 0xFF867270u);         // walls and floor: the screen
		gfx_fill(x + w - 2, y - 2, 12, h + 4, 0xFF867270u);
		gfx_fill(x - 10, y + 34, w + 20, 10, 0xFFA59880u);
		gfx_depth(-0.6f);
		gfx_fill(x + 22, y + 20, 10, 14, 0xFFC03030u);           // the hero
		gfx_fill(x + 23, y + 14, 8, 7, 0xFFE8E8F0u);
		gfx_fill(x + 32, y + 25, 13, 3, 0xFF50C0F0u);
		gfx_depth(-1);
		gfx_fill(x + 49, y + 22, 5, 5, 0xFFFFB020u);             // sparks
		gfx_fill(x + 56, y + 16, 3, 3, 0xFFFFE060u);
		gfx_depth(0);
	}

	// The 3DS: the list over the whole top screen, in its own 400x240 pixels
	void OptionsScreen::DrawPixels(uint32_t *frame)
	{
		gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
		const Vector2 centre = m_camera.Position(), titleAt = m_title->Position();
		const float zoom = m_camera.Zoom();
		m_camera.Position(Vector2(SCREEN_W / 2, SCREEN_H / 2));
		m_camera.Zoom(1);
		const uint32_t GOLD = 0xFFF0C850u, GREY = 0xFFB4AAB4u;
		gfx_fill(16, 6, 368, 228, GOLD);
		gfx_fill(17, 7, 366, 226, 0xFF1C1420u);
		m_title->Position(Vector2(200, 26));
		m_title->Draw(&m_camera);
		m_title->Position(titleAt);
		m_camera.Position(centre);
		m_camera.Zoom(zoom);

		int row = 0, rows = 0;
		for (int i = 0; i < COUNT; i++) rows += Shown(i);
		const int pitch = rows > 6 ? 141 / rows : 23;   // the hints start under 187
		const float text = pitch < 23 ? 0.017f * pitch : 0.4f, textY = pitch < 23 ? -1.5f : -1;
		for (int i = 0; i < COUNT; i++)
		{
			if (!Shown(i)) continue;
			const int y = 46 + pitch * row++;
			const bool selected = i == m_selected;
			if (selected) gfx_fill(24, y, 352, pitch - 1, 0xFF5A4630u);
			m_font.DrawOutlined(frame, i == STEREO ? Text::Loc::Own(NAMES[i]) : Text::Loc::Get(NAMES[i]), 32, y + textY, text, selected ? GOLD : WHITE, BLACK, 1);
			if (i == MUSIC || i == SFX)
			{
				const float v = i == MUSIC ? m_music : m_sfx;
				const int bar = y + (pitch - 13) / 2;
				gfx_fill(232, bar, 134, 13, BLACK);
				gfx_fill(234, bar + 2, 130, 9, 0xFF3A3040u);
				if (v > 0) gfx_fill(234, bar + 2, (int) (130 * v + 0.5f), 9, selected ? GOLD : GREY);
			}
			if (i == STEREO)
				m_font.DrawOutlined(frame, Text::Loc::Own(STEREO_MODES[m_stereo].name), 366, y + textY, text, selected ? GOLD : WHITE, BLACK, 1, Text::Align::Right);
			if (i == LANGUAGE)
				m_font.DrawOutlined(frame, Text::Loc::Get(Text::Loc::LANGUAGE_NAMES[m_language]), 366, y + textY, text, selected ? GOLD : WHITE, BLACK, 1, Text::Align::Right);
			if (i == QUICKDROP || i == TRAITOR)
				m_font.DrawOutlined(frame, YesNo(i), 366, y + textY, text, selected ? GOLD : WHITE, BLACK, 1, Text::Align::Right);
		}
		std::string pick = Text::Loc::Get("LOC_ID_OPTIONS_SCREEN_4_NEW"), leave = Text::Loc::Get("LOC_ID_OPTIONS_SCREEN_5_NEW");
		size_t at = pick.find("[Input:0]");
		if (at != std::string::npos) pick.replace(at, 9, "A");
		at = leave.find("[Input:2]");
		if (at != std::string::npos) leave.replace(at, 9, "B");
		if (m_selected == STEREO)
		{
			m_font.DrawOutlined(frame, Text::Loc::Own(STEREO_MODES[m_stereo].hint), 32, 190, 0.28f, WHITE, BLACK, 1);
			m_font.DrawOutlined(frame, Text::Loc::Own("The 3D slider sets how strong it is"), 32, 208, 0.28f, GREY, BLACK, 1);
			DrawStereoSample();
		}
		else
		{
			m_font.DrawOutlined(frame, pick.c_str(), 32, 190, 0.32f, GREY, BLACK, 1);
			m_font.DrawOutlined(frame, leave.c_str(), 32, 207, 0.32f, GREY, BLACK, 1);
		}
		gfx_view(GFX_WORLD_VIEW);
	}

	void OptionsScreen::Draw(uint32_t *frame)
	{
		gfx_begin(frame);
		// BackBufferOpacity: the screen behind darkened
		gfx_dim(0, SCREEN_H, 90);
		if (GFX_DUAL_SCREEN)
		{
			DrawPixels(frame);
			return;
		}
		m_plate->Draw(&m_camera);
		m_title->Draw(&m_camera);

		int row = 0;
		for (int i = 0; i < COUNT; i++)
		{
			if (!Shown(i)) continue;
			float y = 160 + row * 30 + 50;   // OnEnter: 160 + counter * 30 (+ the plate's top margin)
			row++;
			if (i == m_selected)
			{
				m_bar->Position(Vector2(ITEM_X - 15, y));
				m_bar->Draw(&m_camera);
			}
			m_font.DrawOutlined(frame, Text::Loc::Get(NAMES[i]), SX(ITEM_X), SY(y + 4), 0.3f,
				i == m_selected ? YELLOW : WHITE, BLACK, 1);
			if (i == MUSIC || i == SFX)
			{
				m_volumeBG->Position(Vector2(ITEM_X + TEXT_OFFSET, y + 4));
				m_volumeBG->Draw(&m_camera);
				m_volume->Position(Vector2(ITEM_X + TEXT_OFFSET + 6, y + 4));
				m_volume->ScaleX(i == MUSIC ? m_music : m_sfx);
				if ((i == MUSIC ? m_music : m_sfx) > 0) m_volume->Draw(&m_camera);
			}
			if (i == LANGUAGE)
				m_font.DrawOutlined(frame, Text::Loc::Get(Text::Loc::LANGUAGE_NAMES[m_language]), SX(ITEM_X + TEXT_OFFSET), SY(y + 4), 0.3f,
					i == m_selected ? YELLOW : WHITE, BLACK, 1);
			if (i == QUICKDROP || i == TRAITOR)
				m_font.DrawOutlined(frame, YesNo(i), SX(ITEM_X + TEXT_OFFSET), SY(y + 4), 0.3f, i == m_selected ? YELLOW : WHITE, BLACK, 1);
		}

		// The key hints, bottom right of the plate
		std::string pick = Text::Loc::Get("LOC_ID_OPTIONS_SCREEN_4_NEW"), leave = Text::Loc::Get("LOC_ID_OPTIONS_SCREEN_5_NEW");
		size_t at = pick.find("[Input:0]");
		if (at != std::string::npos) pick.replace(at, 9, "A");
		at = leave.find("[Input:2]");
		if (at != std::string::npos) leave.replace(at, 9, "B");
		m_font.DrawOutlined(frame, Text::Loc::Get("LOC_ID_OPTIONS_SCREEN_3"), SX(1290), SY(570), 0.24f, WHITE, BLACK, 1, Text::Align::Right);
		m_font.DrawOutlined(frame, pick.c_str(), SX(1290), SY(610), 0.24f, WHITE, BLACK, 1, Text::Align::Right);
		m_font.DrawOutlined(frame, leave.c_str(), SX(1290), SY(650), 0.24f, WHITE, BLACK, 1, Text::Align::Right);
	}
}
