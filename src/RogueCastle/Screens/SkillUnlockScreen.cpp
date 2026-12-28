#include "SkillUnlockScreen.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"
#include "../Types/SkillUnlockType.h"

using DS2DEngine::SpriteObj;
using SpriteSystem::SpriteLibrary;

namespace RogueCastle
{
	namespace
	{
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u, GOLD = 0xFFF0C850u;

		// SetData, by SkillUnlockType
		const struct { const char *picture, *title; } LOOKS[] = {
			{ "BlacksmithUnlockPicture_Sprite", "SmithyUnlockedText_Sprite" },
			{ "BlacksmithUnlockPicture_Sprite", "SmithyUnlockedText_Sprite" },
			{ "EnchantressUnlockPicture_Sprite", "EnchantressUnlockedText_Sprite" },
			{ "ArchitectUnlockPicture_Sprite", "ArchitectUnlockedText_Sprite" },
			{ "NinjaUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
			{ "BankerUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
			{ "SpellSwordUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
			{ "LichUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
			{ "KnightUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "MageUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "BarbarianUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "NinjaUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "AssassinUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "BankerUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "SpellSwordUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "LichUpgradePicture_Sprite", "ClassUpgradedText_Sprite" },
			{ "DragonUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
			{ "TraitorUnlockPicture_Sprite", "ClassUnlockedText_Sprite" },
		};

		float Clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
		float BackOut(float t) { t = Clamp01(t) - 1; return t * t * (2.70158f * t + 1.70158f) + 1; }
		float BackIn(float t) { t = Clamp01(t); return t * t * (2.70158f * t - 1.70158f); }

		SpriteObj *Make(const char *name)
		{
			SpriteObj *s = new SpriteObj(name);
			s->ForceDraw(true);
			return s;
		}

		void Place(SpriteObj *s, float x, float y, float scale)
		{
			s->Position(Vector2(x, y));
			s->Scale(Vector2(scale, scale));
		}
	}

	SkillUnlockScreen::~SkillUnlockScreen()
	{
		Close();
	}

	void SkillUnlockScreen::Close()
	{
		for (SpriteObj **s : { &m_plate, &m_picturePlate, &m_picture, &m_titlePlate, &m_title })
		{
			delete *s;
			*s = nullptr;
		}
		if (m_open) SpriteLibrary::FreeSheet("getItemScreenSpritesheet");   // the heir choice, over by now, loads it again
		if (m_ownsLanguage2) SpriteLibrary::FreeSheet("language2Spritesheet");
		m_ownsLanguage2 = false;
		m_open = false;
	}

	bool SkillUnlockScreen::LoadContent(const char *assetsDir)
	{
		m_assets = assetsDir;
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		return m_font.Load(assetsDir, "Junicode");
	}

	void SkillUnlockScreen::Open(uint8_t type)
	{
		Close();
		if (type == SkillUnlockType::None || type >= sizeof(LOOKS) / sizeof(LOOKS[0])) return;
		if (!SpriteLibrary::LoadSheet(m_assets.c_str(), "getItemScreenSpritesheet")) return;
		// Game.ChangeBitmapLanguage: the shops' titles are on the second language sheet
		std::string title = Text::Loc::Sprite(LOOKS[type].title);
		if (!SpriteLibrary::ContainsSprite(title)) SpriteLibrary::LoadSheet(m_assets.c_str(), "languageSpritesheet");
		if (!SpriteLibrary::ContainsSprite(title) || SpriteLibrary::GetSpritesheetName(title) == "language2Spritesheet")
			m_ownsLanguage2 = SpriteLibrary::LoadSheet(m_assets.c_str(), "language2Spritesheet");
		if (!SpriteLibrary::ContainsSprite(title)) title = LOOKS[type].title;
		m_plate = Make("SkillUnlockPlate_Sprite");
		m_picturePlate = Make("SkillUnlockPicturePlate_Sprite");
		m_picturePlate->Anchor(Vector2(177.5f, 172));   // SkillUnlockPicturePlate_Character
		m_picture = Make(LOOKS[type].picture);
		m_picture->OutlineWidth(1);
		m_titlePlate = Make("SkillUnlockTitlePlate_Sprite");
		m_title = Make(title.c_str());
		m_text = Text::Loc::Get(("LOC_ID_SKILL_UNLOCK_" + std::to_string(type)).c_str());
		m_time = 0;
		m_exitTime = -1;
		m_open = true;
		Audio::PlaySound("Upgrade_Splash_In");
	}

	void SkillUnlockScreen::Update(uint32_t pressed, double dt)
	{
		if (!m_open) return;
		m_time += dt;
		// HandleInput: once the plate is there (0.3 s + 0.5 s)
		if (m_exitTime < 0 && m_time >= 0.8 && (pressed & (BTN_A | BTN_B | BTN_X | BTN_START)))
		{
			m_exitTime = m_time;
			Audio::PlaySound("Upgrade_Splash_Out");
		}
		if (m_exitTime >= 0 && m_time - m_exitTime > 0.6) Close();
	}

	void SkillUnlockScreen::Draw(uint32_t *frame)
	{
		if (!m_open) return;
		gfx_begin(frame);
		const float t = (float) m_time, leaving = m_exitTime < 0 ? 0 : (float) (m_time - m_exitTime);
		const float out = m_exitTime < 0 ? 1 : 1 - BackIn(leaving / 0.5f);   // ExitTransition
		const float opacity = 0.7f * Clamp01(t / 0.2f) * (1 - Clamp01((leaving - 0.4f) / 0.2f));
		gfx_dim(0, SCREEN_H, (int) (256 * (1 - opacity)));

		// On the 3DS the text is below: the picture takes its place, larger
		const float pictureX = GFX_DUAL_SCREEN ? 660 : 660 - 300, pictureY = GFX_DUAL_SCREEN ? 465 : 360 + 50;
		const float size = GFX_DUAL_SCREEN ? 1.35f : 1, titleY = GFX_DUAL_SCREEN ? 150 : 360 - 200;
		const float plate = BackOut((t - 0.3f) / 0.5f) * out;
		if (!GFX_DUAL_SCREEN && plate > 0.01f)
		{
			// SkillUnlockPlate_Character: centred on its middle
			Place(m_plate, 660 - 305 * plate, 360 - 248 * plate, plate);
			m_plate->Draw(&m_camera);
			const float s = 0.27f * plate;
			m_font.DrawOutlined(frame, m_font.Wrap(m_text, 0.27f, 176).c_str(), 320 - 55 * plate, 240 - 50 * plate, s, WHITE, BLACK, 1);
		}
		const float titlePlate = BackOut(t / 0.5f) * out, title = BackOut((t - 0.1f) / 0.5f) * out;
		if (titlePlate > 0.01f)
		{
			Place(m_titlePlate, 660, titleY, titlePlate * size);
			m_titlePlate->Draw(&m_camera);
		}
		if (title > 0.01f)
		{
			Place(m_title, 660, titleY - 40, title * size);
			m_title->Draw(&m_camera);
		}
		// The picture is thrown on the plate: twice its size, straight, then small and tilted
		const float fall = Clamp01((t - 0.4f) / 0.3f), alpha = Clamp01((t - 0.4f) / 0.1f);
		if (alpha > 0 && out > 0.01f)
			for (SpriteObj *s : { m_picturePlate, m_picture })
			{
				Place(s, pictureX, pictureY, (2 - fall) * size * out);
				s->Rotation(-15 * fall);
				s->Opacity(alpha);
				s->Draw(&m_camera);
			}

		if (GFX_DUAL_SCREEN)
		{
			gfx_view(GFX_BOTTOM_VIEW);
			gfx_fill(0, 0, 320, 240, 0xFF141018u);
			gfx_fill(0, 0, 320, 2, GOLD);
			float scale = 0.42f, w = 0, h = 0;   // as large as fits over the key
			std::string text = m_font.Wrap(m_text, scale, 296);
			for (; scale > 0.3f; scale -= 0.02f)
			{
				text = m_font.Wrap(m_text, scale, 296);
				m_font.Measure(text.c_str(), w, h);
				if (h * scale <= 196) break;
			}
			m_font.DrawOutlined(frame, text.c_str(), 12, 12, scale, WHITE, BLACK, 1);
			if (m_time >= 0.8)
			{
				std::string go = Text::Loc::Get("LOC_ID_GET_ITEM_SCREEN_1_NEW");
				const size_t at = go.find("[Input:0]");
				if (at != std::string::npos) go.replace(at, 9, "A");
				m_font.DrawOutlined(frame, go.c_str(), 308, 214, 0.34f, GOLD, BLACK, 1, Text::Align::Right);
			}
			gfx_view(GFX_WORLD_VIEW);
		}
	}
}
