#include "DialogueScreen.h"
#include "../../debugflags.h"
#include <cstdio>

#include <string>

#include <cstdlib>

#include <vector>

#include <cctype>
#include <cmath>

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"

#include <cstring>

using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u;
		const uint32_t SPEAKER = 0xFFECC584u;   // Color(236, 197, 132)
		const float BOX_X = 1320 / 2, BOX_Y = 100;   // world, zoom 0.5

		// world (1320x720 screen) -> 640x480 frame
		float SX(float x) { return (x - 660) * 0.5f + SCREEN_W / 2; }
		float SY(float y) { return (y - 360) * 0.5f + SCREEN_H / 2; }

		SpriteObj *Make(const char *name)
		{
			SpriteObj *s = new SpriteObj(name);
			s->ForceDraw(true);
			return s;
		}

		const Dialogue::Entry *Find(const char *name)
		{
			if (name == nullptr) return nullptr;
			for (int i = 0; i < Dialogue::ENTRY_COUNT; i++)
				if (strcmp(Dialogue::ENTRIES[i].name, name) == 0) return &Dialogue::ENTRIES[i];
			return nullptr;
		}
	}

	DialogueScreen::~DialogueScreen()
	{
		delete m_box; delete m_continue; delete m_end; delete m_plate; delete m_highlight;
	}

	bool DialogueScreen::LoadContent(const char *assetsDir)
	{
		bool ok = m_font.Load(assetsDir, "Junicode");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("DialogBox_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "uiExtraSpritesheet") && ok;
		m_box = Make("DialogBox_Sprite");
		m_box->Position(Vector2(BOX_X, BOX_Y));
		m_continue = Make("ContinueTextIcon_Sprite");
		m_continue->Scale(Vector2(2, 2));
		m_end = Make(SpriteSystem::SpriteLibrary::ContainsSprite("EndTextIcon_Sprite") ? "EndTextIcon_Sprite" : "ContinueTextIcon_Sprite");
		m_plate = Make("GameOverStatPlate_Sprite");
		m_plate->Position(Vector2(1320 / 2, 720 / 2));
		m_highlight = Make("DialogueChoiceHighlight_Sprite");
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		return ok;
	}

	// LocaleBuilder.getString: the "_F" text for a heroine when there is one
	const char *DialogueScreen::Text(const char *id) const
	{
		if (m_female)
		{
			std::string f = std::string(id) + "_F";
			const char *t = Text::Loc::Get(f.c_str());
			if (strcmp(t, f.c_str()) != 0) return t;
		}
		const char *t = Text::Loc::Get(id);
		// an empty text in the original (no speaker name) is not converted
		return strcmp(t, id) == 0 ? "" : t;
	}

	// TextObj.RandomizeSentence(false): in each word of more than three
	// letters (numbers left alone), the letters between the first and the
	// last are shuffled. Letters are UTF-8 code points.
	static std::string RandomizeSentence(const std::string &text)
	{
		std::string out;
		size_t i = 0;
		while (i < text.size())
		{
			auto isLetter = [&](size_t at) { unsigned char c = text[at]; return c >= 0x80 || isalnum(c) || c == '\''; };
			if (!isLetter(i)) { out += text[i++]; continue; }
			std::vector<std::string> letters;
			bool number = true;
			while (i < text.size() && isLetter(i))
			{
				size_t len = 1;
				unsigned char c = text[i];
				if (c >= 0xF0) len = 4; else if (c >= 0xE0) len = 3; else if (c >= 0xC0) len = 2;
				if (!isdigit(c)) number = false;
				letters.push_back(text.substr(i, len));
				i += len;
			}
			if (letters.size() > 3 && !number)
				for (size_t k = letters.size() - 2; k > 1; k--)
					std::swap(letters[k], letters[1 + rand() % k]);
			for (const std::string &l : letters) out += l;
		}
		return out;
	}

	bool DialogueScreen::Open(const char *name, bool isFemale, const char *choice,
		const char *arg0, const char *arg1)
	{
		if (rl_trace()) fprintf(stderr, "dialogue: open %s\n", name);
		m_entry = Find(name);
		m_choice = Find(choice);
		m_female = isFemale;
		m_arg0 = arg0 != nullptr ? arg0 : "";
		m_arg1 = arg1 != nullptr ? arg1 : "";
		m_page = 0;
		m_selected = 0;
		m_choosing = false;
		m_time = 0;
		m_closing = -1;
		if (m_entry != nullptr)
		{
			Audio::PlaySound("DialogOpen");
			StartPage();
		}
		return m_entry != nullptr;
	}

	size_t DialogueScreen::Cut(const std::string &text, int letters)
	{
		size_t i = 0;
		for (; i < text.size(); i++)
			if ((text[i] & 0xC0) != 0x80 && letters-- == 0) break;
		return i;
	}

	void DialogueScreen::StartPage()
	{
		m_words = Text(m_entry->pages[m_page].text);
		const std::string *args[] = { &m_arg0, &m_arg1 };
		for (int a = 0; a < 2; a++)
		{
			const char mark[] = { '{', (char) ('0' + a), '}', 0 };
			if (args[a]->empty()) continue;
			for (size_t at = m_words.find(mark); at != std::string::npos; at = m_words.find(mark))
				m_words.replace(at, 3, *args[a]);
		}
		if (Dyslexia) m_words = RandomizeSentence(m_words);
		m_letters = 0;
		for (char c : m_words) m_letters += (c & 0xC0) != 0x80;
		m_typed = 0;
		m_typeCounter = 0;
	}

	DialogueScreen::Result DialogueScreen::Update(uint32_t pressed, double dt)
	{
		if (m_entry == nullptr) return Result::Closed;
		if (rl_trace() && (pressed & (BTN_A | BTN_B))) fprintf(stderr, "dialogue: A/B at page %d, time %.2f\n", m_page, m_time);
		m_time += dt;
		if (m_closing >= 0)
		{
			m_closing += (float) dt;
			if (m_closing < 0.3f) return Result::Open;
			m_entry = nullptr;
			return m_choosing ? m_selected == 0 ? Result::Confirmed : Result::Cancelled : Result::Closed;
		}
		if (Typing())
		{
			// TextObj.Draw: at most one letter a frame. The original times the
			// page by the length of its text's name, not of the text.
			m_typeCounter -= (float) dt;
			if (m_typeCounter <= 0)
			{
				m_typeCounter = strlen(m_entry->pages[m_page].text) * 0.03f / m_letters;
				m_typed++;
				Audio::PlaySound("dialogue_tap");
			}
		}
		// The question comes with the last page (Update, line 353)
		if (m_choice != nullptr && !m_choosing && m_page == m_entry->count - 1)
		{
			m_typed = -1;
			m_choosing = true;
			Audio::PlaySound("DialogOpenBump");
		}
		if (m_time < 0.5) return Result::Open;   // m_inputDelayTimer
		if (m_choosing)
		{
			if (pressed & (BTN_UP | BTN_DOWN))
			{
				m_selected = 1 - m_selected;
				Audio::PlaySound("frame_swap");
			}
			if (pressed & (BTN_A | BTN_B))
			{
				if (rl_trace()) fprintf(stderr, "dialogue: choice %d\n", m_selected);
				m_closing = 0;
				Audio::PlaySound(m_selected == 0 ? "DialogueMenuConfirm" : "DialogueMenuCancel");
				Audio::PlaySound("DialogMenuClose");
			}
			return Result::Open;
		}
		if (pressed & (BTN_A | BTN_B))
		{
			if (rl_trace()) fprintf(stderr, "dialogue: page %d of %d\n", m_page + 1, m_entry->count);
			if (Typing()) m_typed = -1;   // StopTypeWriting(true)
			else if (m_page + 1 < m_entry->count)
			{
				m_page++;
				StartPage();
			}
			else
			{
				m_closing = 0;
				Audio::PlaySound("DialogMenuClose");
			}
		}
		return Result::Open;
	}

	// The small arrow, a square on the last page; it bobs
	void DialogueScreen::DrawContinue(float x, float y, float scale)
	{
		if (m_choosing || Typing()) return;
		DS2DEngine::SpriteObj *icon = m_page + 1 < m_entry->count ? m_continue : m_end;
		icon->Position(Vector2(x, y + sinf((float) m_time * 20) * scale));
		icon->Scale(Vector2(scale, scale));
		icon->Draw(&m_camera);
	}

	// The 3DS: in the top screen's own 400x240 pixels, the letters twice as
	// large; the box grows with the text
	void DialogueScreen::DrawPixels(uint32_t *frame, const char *speaker, float shown)
	{
		gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
		const Vector2 centre = m_camera.Position();
		const float zoom = m_camera.Zoom(), boxW = 392, room = boxW - 40;
		m_camera.Position(Vector2(SCREEN_W / 2, SCREEN_H / 2));
		m_camera.Zoom(1);
		float scale = 0.4f, textH = 0;
		std::string text;
		for (;; scale -= 0.02f)
		{
			text = m_font.Wrap(m_words.c_str(), scale, room);
			int lines = 1;
			for (char c : text) lines += c == '\n';
			textH = m_font.LineSpacing() * scale * lines;
			if (textH <= 96 || scale < 0.28f) break;
		}
		const float boxH = fmaxf(textH + 46, 84);
		const Vector2 boxScale = m_box->Scale(), boxAt = m_box->Position();
		m_box->Scale(Vector2(1, 1));
		m_box->Scale(Vector2(boxW / m_box->Width(), boxH / m_box->Height()));
		const float rise = (1 - shown) * 40;
		if (m_typed >= 0) text.resize(Cut(text, m_typed));
		const uint32_t alpha = (uint32_t) (shown * 255) << 24;
		m_box->Opacity(shown);
		m_box->Position(Vector2(200, 4 + boxH / 2 - rise));
		m_box->Draw(&m_camera);
		m_box->Scale(boxScale);
		m_box->Position(boxAt);
		m_font.DrawOutlined(frame, speaker, 22, 9 - rise, 0.42f, alpha | (SPEAKER & 0xFFFFFF), alpha, 1);
		m_font.DrawOutlined(frame, text.c_str(), 22, 31 - rise, scale, alpha | 0xFFFFFF, alpha, 1);
		if (m_closing < 0) DrawContinue(358, boxH - 16, 1);
		if (m_choosing && m_choice != nullptr && m_closing < 0)
		{
			const Vector2 plateAt = m_plate->Position();
			const float y = 190;
			m_plate->Scale(Vector2(0.9f, 0.65f));
			m_plate->Position(Vector2(200, y));
			m_plate->Draw(&m_camera);
			m_plate->Scale(Vector2(1, 1));
			m_plate->Position(plateAt);
			m_highlight->Position(Vector2(200, m_selected == 0 ? y - 17 : y + 14));
			m_highlight->Draw(&m_camera);
			m_font.DrawOutlined(frame, Text(m_choice->pages[0].speaker), 200, y - 30, 0.4f, WHITE, BLACK, 1, Text::Align::Centre);
			m_font.DrawOutlined(frame, Text(m_choice->pages[0].text), 200, y + 1, 0.4f, WHITE, BLACK, 1, Text::Align::Centre);
		}
		m_camera.Position(centre);
		m_camera.Zoom(zoom);
		gfx_view(GFX_WORLD_VIEW);
	}

	void DialogueScreen::Draw(uint32_t *frame)
	{
		if (m_entry == nullptr) return;
		gfx_begin(frame);
		const Dialogue::Page &page = m_entry->pages[m_page];
		// OnEnter / HandleInput: the box fades and slides in and out in 0.3 s,
		// the game behind goes half dark
		const float in = fminf((float) m_time / 0.3f, 1), out = m_closing < 0 ? 0 : fminf(m_closing / 0.3f, 1);
		const float shown = (in < 0.5f ? 2 * in * in : 1 - 2 * (1 - in) * (1 - in)) * (1 - out * out);
		gfx_dim(0, SCREEN_H, 256 - (int) (128 * in * (1 - out)));
		if (GFX_DUAL_SCREEN)
		{
			DrawPixels(frame, Text(page.speaker), shown);
			return;
		}
		const float y = BOX_Y - (1 - shown) * (out > 0 ? 150 : 50);
		const uint32_t alpha = (uint32_t) (shown * 255) << 24;
		m_box->Opacity(shown);
		m_box->Position(Vector2(BOX_X, y));
		m_box->Draw(&m_camera);
		const float w = m_box->Width(), h = m_box->Height();
		// speaker at (-W/2.2, -H/1.6), text at (-W/2.15, -H/3.5) from the box centre
		m_font.DrawOutlined(frame, Text(page.speaker), SX(BOX_X - w / 2.2f), SY(y - h / 1.6f), 0.34f, alpha | (SPEAKER & 0xFFFFFF), alpha, 1);
		std::string text = m_font.Wrap(m_words.c_str(), 0.28f, w * 0.5f * 0.9f);
		if (m_typed >= 0) text.resize(Cut(text, m_typed));
		m_font.DrawOutlined(frame, text.c_str(), SX(BOX_X - w / 2.15f), SY(y - h / 3.5f), 0.28f, alpha | 0xFFFFFF, alpha, 1);
		if (m_closing < 0) DrawContinue(BOX_X + w / 2 - 60, BOX_Y + h / 2 - 40, 2);

		if (m_choosing && m_choice != nullptr && m_closing < 0)
		{
			// The choice plate in the middle: "Confirmer" over "Annuler"
			m_plate->Draw(&m_camera);
			const float y0 = 720 / 2 - 30, y1 = 720 / 2 + 20;
			m_highlight->Position(Vector2(1320 / 2, (m_selected == 0 ? y0 : y1) + 20));
			m_highlight->Draw(&m_camera);
			m_font.DrawOutlined(frame, Text(m_choice->pages[0].speaker), SX(1320 / 2), SY(y0), 0.3f, WHITE, BLACK, 1, Text::Align::Centre);
			m_font.DrawOutlined(frame, Text(m_choice->pages[0].text), SX(1320 / 2), SY(y1), 0.3f, WHITE, BLACK, 1, Text::Align::Centre);
		}
	}
}
