#include "DiaryEntryScreen.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../gfx.h"
#include "../../platform.h"
#include "../EVs/LevelEV.h"

#include <cmath>
#include <string>

using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const uint32_t BLACK = 0xFF000000u;
		float Clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : (float) v; }
	}

	DiaryEntryScreen::~DiaryEntryScreen()
	{
		delete m_title; delete m_box;
	}

	bool DiaryEntryScreen::LoadContent(const char *assetsDir)
	{
		bool ok = m_font.Load(assetsDir, "Junicode");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("DialogBox_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "uiExtraSpritesheet") && ok;
		m_box = new SpriteObj("DialogBox_Sprite");
		m_box->ForceDraw(true);
		const std::string title = Text::Loc::Sprite("DiaryEntryTitleText_Sprite");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite(title.c_str()))
			SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "titlesSpritesheet");
		if (SpriteSystem::SpriteLibrary::ContainsSprite(title.c_str()))
		{
			m_title = new SpriteObj(title);
			m_title->ForceDraw(true);
		}
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		return ok;
	}

	void DiaryEntryScreen::Open(int unlockedEntries)
	{
		// OnEnter
		m_unlocked = unlockedEntries < LevelEV::TOTAL_JOURNAL_ENTRIES ? unlockedEntries : LevelEV::TOTAL_JOURNAL_ENTRIES;
		if (m_unlocked < 1) return;
		m_open = true;
		m_index = 0;
		m_time = 0;
		m_leaving = -1;
		Audio::PlaySound("DialogOpen");
	}

	DiaryEntryScreen::Result DiaryEntryScreen::Update(uint32_t pressed, double dt)
	{
		m_time += dt;
		if (m_leaving >= 0)
		{
			m_leaving += dt;
			if (m_leaving < 0.5) return Result::Open;
			m_open = false;
			return Result::Closed;
		}
		if (m_time < 0.5) return Result::Open;   // m_inputDelay
		if (pressed & BTN_A) return Result::Read;
		if (pressed & (BTN_B | BTN_START))
		{
			Audio::PlaySound("DialogMenuClose");
			m_leaving = 0;
			return Result::Open;
		}
		int to = m_index;
		if (pressed & BTN_LEFT) to--;
		else if (pressed & BTN_RIGHT) to++;
		else if (pressed & BTN_UP) to -= COLUMNS;
		else if (pressed & BTN_DOWN) to += COLUMNS;
		// Left and right stay on their row, as the original clamps them
		const bool sideways = (pressed & (BTN_LEFT | BTN_RIGHT)) != 0;
		if (to != m_index && to >= 0 && to < m_unlocked && (!sideways || to / COLUMNS == m_index / COLUMNS))
		{
			m_index = to;
			Audio::PlaySound("frame_swap");
		}
		return Result::Open;
	}

	void DiaryEntryScreen::Draw(uint32_t *frame)
	{
		if (!m_open) return;
		gfx_begin(frame);
		const float out = m_leaving < 0 ? 0 : Clamp01(m_leaving / 0.5);
		gfx_dim(0, SCREEN_H, 256 - (int) (179 * Clamp01(m_time / 0.2) * (1 - out)));   // BackBufferOpacity 0.7

		// The 3DS draws in the top screen's own pixels: larger, sharp letters
		const bool pixels = GFX_DUAL_SCREEN;
		const Vector2 at = m_camera.Position();
		const float zoom = m_camera.Zoom();
		if (pixels)
		{
			gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
			m_camera.Position(Vector2(SCREEN_W / 2, SCREEN_H / 2));
			m_camera.Zoom(1);
		}
		const float fade = Clamp01(m_time / 0.25) * (m_leaving < 0 ? 1 : 1 - Clamp01(m_leaving / 0.25));
		if (m_title != nullptr)
		{
			m_title->Opacity(fade);
			m_title->Scale(pixels ? Vector2(0.5f, 0.5f) : Vector2(1, 1));
			m_title->Position(pixels ? Vector2(200, 24) : Vector2(660, 72));
			m_title->Draw(&m_camera);
		}
		// LoadContent: five a row, 200 apart, sliding down 50 as they appear
		const float w = pixels ? 74 : 180, h = pixels ? 26 : 50;
		m_box->Scale(Vector2(1, 1));
		const Vector2 boxScale(w / m_box->Width(), h / m_box->Height());
		const std::string word = Text::Loc::Get("LOC_ID_DIARY_ENTRY_SCREEN_1");
		const char *lang = Text::Loc::Language();
		const std::string gap = std::string(lang) == "ru" || std::string(lang) == "pl" || std::string(lang) == "uk" ? " " : "";
		for (int i = 0; i < m_unlocked; i++)
		{
			const double delay = i / COLUMNS * 0.05;
			const float in = m_leaving < 0 ? Clamp01((m_time - delay) / 0.25) : 1 - Clamp01((m_leaving - delay) / 0.25);
			if (in <= 0.01f) continue;
			const float slide = in * (2 - in);   // Quad.EaseOut
			const float x = pixels ? 40.0f + i % COLUMNS * 80 : 260.0f + i % COLUMNS * 200;
			const float y = pixels ? 44.0f + i / COLUMNS * 34 + 20 * slide : 150.0f + i / COLUMNS * 100 + 50 * slide;
			const bool selected = i == m_index;
			m_box->Scale(boxScale);
			m_box->Position(Vector2(x, y));
			m_box->Opacity(in);
			m_box->TextureColor(selected ? Color(255, 255, 0) : Color(255, 255, 255));
			m_box->Draw(&m_camera);
			const uint32_t alpha = (uint32_t) (in * 255) << 24;
			const float scale = pixels ? 0.34f : 0.26f;
			const float tx = pixels ? x : (x - 660) * 0.5f + SCREEN_W / 2, ty = pixels ? y : (y - 360) * 0.5f + SCREEN_H / 2;
			m_font.DrawOutlined(frame, (word + gap + std::to_string(i + 1)).c_str(), tx, ty - m_font.LineSpacing() * scale / 2, scale,
				alpha | (selected ? 0x00FFFF00u : 0x00FFFFFFu), alpha, 1, Text::Align::Centre);
		}
		if (pixels)
		{
			m_camera.Position(at);
			m_camera.Zoom(zoom);
			gfx_view(GFX_WORLD_VIEW);
		}
	}
}
