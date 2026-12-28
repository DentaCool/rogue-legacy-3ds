#include "../../Audio/Audio.h"
#include "ManorScreen.h"
#include "../Types/ClassType.h"
#include "../Types/SkillUnlockType.h"
#include <utility>

#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"
#include "../Skills/SkillTree.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace DS2DEngine;

namespace RogueCastle
{
	namespace
	{
		const uint32_t GOLD = 0xFFF0C850u, WHITE = 0xFFFFFFFFu, GREY = 0xFFB4AAB4u, BLACK = 0xFF000000u, RED = 0xFFE04040u;
		const int PANEL_X = 486; // the right part of the screen holds the details

		int SkillIndex(Skills::SkillType t)
		{
			for (int i = 0; i < Skills::SKILL_COUNT; i++)
				if (Skills::SKILLS[i].type == t) return i;
			return -1;
		}

		// SkillSystem.UpdateTraitSprite: "...Locked_Sprite" -> "..._Sprite" / "...Max_Sprite"
		std::string IconFor(const Skills::SkillInfo &s, int level)
		{
			std::string name = s.iconName;
			size_t p = name.find("Locked");
			if (p == std::string::npos) return name;
			if (level > 0 && level < s.maxLevel) name.erase(p, 6);
			else if (level > 0) name.replace(p, 6, "Max");
			return name;
		}

		// UnitOfMeasurement -> the French unit (SkillBuilder UnitLocIDs)
		std::string Unit(const char *unit)
		{
			static const char *const map[][2] = { { " hp", "LOC_ID_SKILL_SCREEN_14" }, { " mp", "LOC_ID_SKILL_SCREEN_15" },
				{ " str", "LOC_ID_SKILL_SCREEN_16" }, { " int", "LOC_ID_SKILL_SCREEN_17" }, { "% hp/mp", "LOC_ID_SKILL_SCREEN_18" },
				{ " armor", "LOC_ID_SKILL_SCREEN_20" }, { " sec", "LOC_ID_SKILL_SCREEN_21" }, { " weight", "LOC_ID_SKILL_SCREEN_13" } };
			for (const auto &m : map)
				if (strcmp(unit, m[0]) == 0)
					return std::string(unit[0] == '%' ? "% " : " ") + Text::Loc::Get(m[1]);
			return unit;
		}

		// SkillScreen.UpdateDescriptionPlate number format: fractions are
		// shown as percentages (except the invulnerability time)
		std::string Amount(const Skills::SkillInfo &s, float value)
		{
			char buf[32];
			if (s.perLevelModifier < 1 && s.type != Skills::SkillType::Invuln_Time_Up)
				snprintf(buf, sizeof(buf), "%d", (int) lroundf(value * 100));
			else if (value == floorf(value))
				snprintf(buf, sizeof(buf), "%d", (int) value);
			else
				snprintf(buf, sizeof(buf), "%.2g", value);
			return buf;
		}

		std::string WithButtons(std::string s)
		{
			static const char *const tags[][2] = { { "[Input:0]", GFX_DUAL_SCREEN ? "A" : "B" }, { "[Input:2]", "START" }, { "[Input:9]", "SELECT" },
				{ "[Input:13]", GFX_DUAL_SCREEN ? "L" : "L1" }, { "[Input:10]", "B" } };
			for (const auto &t : tags)
			{
				size_t p = s.find(t[0]);
				if (p != std::string::npos) s.replace(p, strlen(t[0]), t[1]);
			}
			return s;
		}

		// SkillScreen.CheckForSkillUnlock
		uint8_t UnlockOf(Skills::SkillType t)
		{
			using S = Skills::SkillType;
			switch (t)
			{
			case S::Smithy: return SkillUnlockType::Blacksmith;
			case S::Enchanter: return SkillUnlockType::Enchantress;
			case S::Architect: return SkillUnlockType::Architect;
			case S::Ninja_Unlock: return SkillUnlockType::Ninja;
			case S::Banker_Unlock: return SkillUnlockType::Banker;
			case S::Lich_Unlock: return SkillUnlockType::Lich;
			case S::Spellsword_Unlock: return SkillUnlockType::SpellSword;
			case S::Knight_Up: return SkillUnlockType::KnightUp;
			case S::Barbarian_Up: return SkillUnlockType::BarbarianUp;
			case S::Mage_Up: return SkillUnlockType::WizardUp;
			case S::Ninja_Up: return SkillUnlockType::NinjaUp;
			case S::Assassin_Up: return SkillUnlockType::AssassinUp;
			case S::Banker_Up: return SkillUnlockType::BankerUp;
			case S::SpellSword_Up: return SkillUnlockType::SpellSwordUp;
			case S::Lich_Up: return SkillUnlockType::LichUp;
			case S::SuperSecret: return SkillUnlockType::Dragon;
			default: return SkillUnlockType::None;
			}
		}

		float BounceOut(float t)   // Tweener/Ease/Bounce
		{
			if (t < 1 / 2.75f) return 7.5625f * t * t;
			if (t < 2 / 2.75f) { t -= 1.5f / 2.75f; return 7.5625f * t * t + 0.75f; }
			if (t < 2.5f / 2.75f) { t -= 2.25f / 2.75f; return 7.5625f * t * t + 0.9375f; }
			t -= 2.625f / 2.75f;
			return 7.5625f * t * t + 0.984375f;
		}
	}

	ManorScreen::ManorScreen()
	{
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		m_screen.Position(Vector2(660, 360));
		m_screen.Zoom(0.5f);
	}

	ManorScreen::~ManorScreen()
	{
		Clear();
	}

	void ManorScreen::Clear()
	{
		delete m_manor;
		m_manor = nullptr;
		for (SpriteObj *s : m_icons) delete s;
		m_icons.clear();
		delete m_halo;
		delete m_coin;
		m_halo = m_coin = nullptr;
		delete m_sky;
		delete m_title;
		m_sky = m_title = nullptr;
		for (SpriteObj *&cloud : m_clouds)
		{
			delete cloud;
			cloud = nullptr;
		}
	}

	bool ManorScreen::LoadContent(const char *assetsDir)
	{
		bool ok = m_unlock.LoadContent(assetsDir);
		m_assets = assetsDir;
		if (!SpriteSystem::SpriteLibrary::ContainsCharacter("TraitsCastle_Character"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "traitsCastleSpritesheet") && ok;
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("TraitsBG_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "manorExtraSpritesheet") && ok;
		ok = m_font.Load(assetsDir, "Junicode") && ok;
		ok = m_titleFont.Load(assetsDir, "JunicodeLarge") && ok;
		return ok;
	}

	Skills::SkillType ManorScreen::Selected() const
	{
		return Skills::SKILL_GRID[m_y][m_x];
	}

	void ManorScreen::Open(Save::GameState &state)
	{
		m_state = &state;
		Clear();
		m_reveal = Reveal();
		m_shake = 0;
		m_iconsHidden = false;
		m_effects.DestroyAllEffects();
		// SkillObj's coin and the dust of a growing piece
		SpriteSystem::SpriteLibrary::LoadSheet(m_assets.c_str(), "miscSpritesheet");
		// SkillScreen.LoadContent: the manor at (0, 0), scale 2, all pieces hidden
		m_manor = new ObjContainer("TraitsCastle_Character");
		m_manor->Scale(Vector2(2, 2));
		for (int i = 0; i < Skills::SKILL_COUNT; i++)
		{
			SpriteObj *icon = new SpriteObj(Skills::SKILLS[i].iconName);
			m_icons.push_back(icon);
		}
		m_halo = new SpriteObj("IconHalo_Sprite");
		m_halo->Scale(Vector2(1.1f, 1.1f));
		m_halo->PlayAnimation(true);
		m_coin = new SpriteObj("UpgradeIcon_Sprite");
		m_coin->ForceDraw(true);
		// The sky, the clouds and the title (SkillScreen.LoadContent)
		if (SpriteSystem::SpriteLibrary::ContainsSprite("TraitsBG_Sprite"))
		{
			m_sky = new SpriteObj("TraitsBG_Sprite");
			// a little wider on the 3DS, for the 3D effect
			const float skyWidth = GFX_DUAL_SCREEN ? 1360 : 1320, skyScale = skyWidth / m_sky->Width();
			m_sky->Scale(Vector2(skyScale, skyScale));
			m_sky->X(m_sky->X() - (skyWidth - 1320) / 2);
			for (int i = 0; i < 5; i++)
			{
				m_clouds[i] = new SpriteObj("TraitsCloud" + std::to_string(i + 1) + "_Sprite");
				m_clouds[i]->Position(Vector2((float) (rand() % 1521), 0));
			}
			m_title = new SpriteObj(SpriteSystem::SpriteLibrary::ContainsSprite("ManorTitleText_Sprite_UK") && strcmp(Text::Loc::Language(), "uk") == 0
				? "ManorTitleText_Sprite_UK" : "ManorTitleText_Sprite");   // the original has only the English one;
			m_title->Position(Vector2(m_title->Width() / 2.0f + 20, 720 * 0.09f));
		}
		Refresh();
		// Start on the cheapest visible skill: the smithy on a new game
		for (int r = 0; r < Skills::GRID_ROWS; r++)
			for (int c = 0; c < Skills::GRID_COLS; c++)
				if (Skills::SKILL_GRID[r][c] == Skills::STARTING_SKILL) Select(c, r);
		m_camera.Y(m_cameraY);
	}

	void ManorScreen::Refresh()
	{
		if (m_manor == nullptr) return;
		for (int i = 0; i < m_manor->NumChildren(); i++)
			if (m_manor->GetChildAt(i)) m_manor->GetChildAt(i)->Visible(false);
		if (m_manor->GetChildAt(23)) m_manor->GetChildAt(23)->Visible(true); // the road (SkillScreen.OnEnter)
		for (int r = 0; r < Skills::GRID_ROWS; r++)
			for (int c = 0; c < Skills::GRID_COLS; c++)
			{
				Skills::SkillType t = Skills::SKILL_GRID[r][c];
				int i = SkillIndex(t);
				if (i < 0) continue;
				int level = m_state->skills.Level(t);
				SpriteObj *icon = m_icons[i];
				icon->ChangeSprite(IconFor(Skills::SKILLS[i], level));
				icon->Position(Vector2(Skills::SKILL_POSITION[r][c].x, Skills::SKILL_POSITION[r][c].y));
				icon->Visible(m_state->skills.Visible(t));
				int piece = Skills::MANOR_PIECE[r][c];
				if (level > 0 && piece >= 0 && piece < m_manor->NumChildren() && m_manor->GetChildAt(piece))
					m_manor->GetChildAt(piece)->Visible(true);
			}
		Details();
	}

	void ManorScreen::Details()
	{
		auto shown = [&](int i) { return m_manor->GetChildAt(i) != nullptr && m_manor->GetChildAt(i)->Visible(); };
		SpriteObj *flag = static_cast<SpriteObj *>(m_manor->GetChildAt(32));
		if (flag != nullptr && shown(2) && !flag->Visible())
		{
			flag->PlayAnimation(true);
			flag->OverrideParentAnimationDelay(true);
			flag->AnimationDelay(1 / 30.0f);
			flag->Visible(true);
		}
		// "Hack to add shadows to specific pieces of the manor"
		for (int i : { 7, 6 })
			if (shown(i) && shown(16)) m_manor->GetChildAt(i)->GoToFrame(2);
	}

	void ManorScreen::StartReveal(Skills::SkillType skill, const std::vector<uint8_t> &visibleBefore)
	{
		m_reveal = Reveal();
		Reveal &r = m_reveal;
		r.active = true;
		r.skill = skill;
		for (int i = 0; i < Skills::SKILL_COUNT; i++)
			if (m_state->skills.visible[i] && !visibleBefore[i]) r.newIcons.push_back(i);

		r.piece = Skills::SkillTree::ManorPiece(skill);
		GameObj *piece = m_manor->GetChildAt(r.piece);
		if (piece == nullptr || piece->Visible() || r.piece == 23) return;
		const float w = piece->Width() * 2, h = piece->Height() * 2;   // on the screen; the piece moves in the manor's own units
		const Vector2 at = piece->AbsPosition();
		const float left = at.X - piece->AnchorX() * 2, bottom = at.Y - piece->AnchorY() * 2 + h;
		r.to = r.from = piece->Position();
		r.cloud = Vector2(at.X, bottom);
		const char *sounds[2] = { "skill_tree_reveal_01", "skill_tree_reveal_02" };
		auto up = [&](double duration, float dust)
		{
			r.kind = Reveal::Slide;
			r.duration = duration;
			r.from.Y += h;
			r.cloudLength = w * dust;
			if (duration < 3) { sounds[0] = "skill_tree_reveal_short_01"; sounds[1] = "skill_tree_reveal_short_02"; }
			Audio::PlaySound(sounds[0], sounds[1]);
		};
		switch (r.piece)
		{
		case 0: case 11: case 17: case 22: case 24: case 27: case 28:
			r.kind = Reveal::Fade;
			r.duration = 0.5;
			break;
		case 4: r.cloud.Y -= 50; up(3, 0.25f); break;
		case 7: case 8: r.cloud.X = left + w * 0.75f; up(3, 0.25f); break;
		case 18: case 19: up(3, 0.2f); break;
		case 16: up(3, 0.5f); break;
		case 10: case 21: up(3, 1); break;
		case 2: r.flag = true; up(1.5, 1); break;
		case 3: case 6: case 9: case 13: case 15: case 20: case 25: up(1, 1); break;
		case 1: case 5: case 12: case 14:   // from the left, from the right
			r.kind = Reveal::Slide;
			r.duration = 1;
			r.from.X += r.piece < 6 ? -w : w;
			if (r.piece > 6) r.cloud.X = at.X - 60;
			r.cloudHorizontal = false;
			r.cloudLength = h;
			Audio::PlaySound("skill_tree_reveal_short_01", "skill_tree_reveal_short_02");
			break;
		case 29: case 30: case 31:
			r.kind = Reveal::Grow;
			r.duration = 1;
			break;
		default:   // the very first piece
			r.kind = Reveal::Drop;
			r.duration = 0.7;
			r.from.Y -= 720;
			r.cloudLength = w;
			break;
		}
	}

	void ManorScreen::UpdateReveal(double dt)
	{
		Reveal &r = m_reveal;
		if (!r.active) return;
		const double before = r.time;
		r.time += dt;
		GameObj *piece = r.kind != Reveal::None ? m_manor->GetChildAt(r.piece) : nullptr;
		const float t = r.duration > 0 && r.time < r.duration ? (float) (r.time / r.duration) : 1;
		if (piece != nullptr && !r.icons)
		{
			const float k = r.kind == Reveal::Drop ? t * t : t * (2 - t);   // Quad.EaseIn, EaseOut
			piece->Visible(true);
			piece->Opacity(r.kind == Reveal::Fade ? t : 1);
			piece->Position(Vector2(r.from.X + (r.to.X - r.from.X) * k, r.from.Y + (r.to.Y - r.from.Y) * k));
			if (r.kind == Reveal::Grow)
			{
				if (before < 0.25 && r.time >= 0.25) Audio::PlaySound("skill_tree_reveal_bounce");
				piece->Scale(Vector2(BounceOut(t), BounceOut(t)));
			}
			// SkillTreeDustDuration: a cloud every quarter of a second
			if (r.kind == Reveal::Slide && r.time >= r.dust && r.dust + 0.25 <= r.duration)
			{
				m_effects.SkillTreeDustEffect(r.cloud, r.cloudLength, r.cloudHorizontal);
				r.dust += 0.25;
			}
			if (r.kind == Reveal::Drop && t >= 1)
			{
				m_effects.SkillTreeDustEffect(r.cloud, r.cloudLength);
				m_shake = 0.2;
			}
		}
		if (t < 1) return;
		if (!r.icons)   // SetSkillIconVisible
		{
			r.icons = true;
			r.iconTime = r.time;
			for (int i : r.newIcons)
			{
				m_icons[i]->Visible(true);
				m_icons[i]->Opacity(0);
			}
			Details();
		}
		const double shown = r.time - r.iconTime;
		for (int i : r.newIcons) m_icons[i]->Opacity(shown < 0.2 ? (float) (shown / 0.2) : 1);
		if (shown < 0.2 * r.newIcons.size()) return;
		for (int i : r.newIcons) m_icons[i]->Opacity(1);
		r.active = false;
		if (m_state->skills.Level(r.skill) == 1) m_unlock.Open(UnlockOf(r.skill));
	}

	void ManorScreen::Select(int x, int y)
	{
		m_x = x;
		m_y = y;
		const Skills::IconPos &p = Skills::SKILL_POSITION[y][x];
		m_halo->Position(Vector2(p.x, p.y));
		// The camera rises for the icon above the manor (SkillScreen: (7, 1))
		m_cameraY = p.y < 90 ? 360 - (100 - p.y) : 360;
	}

	bool ManorScreen::Update(uint32_t buttons, uint32_t pressed, double elapsedSeconds)
	{
		(void) buttons;
		m_camera.ElapsedTotalSeconds(elapsedSeconds);
		if (m_flash > 0) m_flash -= elapsedSeconds;
		// SkillScreen.Update: the clouds drift left and come back on the right
		static const float SPEEDS[5] = { 20, 16, 15, 5, 10 };
		for (int i = 0; i < 5; i++)
			if (m_clouds[i] != nullptr)
			{
				m_clouds[i]->X(m_clouds[i]->X() - SPEEDS[i] * (float) elapsedSeconds);
				if (m_clouds[i]->X() + m_clouds[i]->Width() < 0) m_clouds[i]->X(1320 + 200);
			}
		if (m_state == nullptr) return false;
		m_camera.Y(fabsf(m_cameraY - m_camera.Y()) < 0.5f ? m_cameraY : m_camera.Y() + (m_cameraY - m_camera.Y()) * fminf(1, 8 * (float) elapsedSeconds));
		for (SpriteObj *cloud : m_clouds)   // they follow the camera a little (Camera.TopLeftCorner.Y * 0.2f)
			if (cloud != nullptr) cloud->Y((m_camera.Y() - 360) * 0.2f);
		GameTime gameTime(elapsedSeconds);
		m_effects.Update(&gameTime);
		if (m_shake > 0) m_shake -= elapsedSeconds;
		if (m_unlock.IsOpen())
		{
			m_unlock.Update(pressed, elapsedSeconds);
			return false;
		}
		UpdateReveal(elapsedSeconds);
		if (m_reveal.active) return false;   // m_lockControls
		if (pressed & BTN_SELECT)
		{
			m_iconsHidden = !m_iconsHidden;
			return false;
		}
		if (m_iconsHidden) return (pressed & BTN_START) != 0;

		// Moves follow SkillBuilder.GetSkillLinker; only to skills already shown
		for (int i = 0; i < Skills::SKILL_LINK_COUNT; i++)
		{
			const Skills::SkillLink &l = Skills::SKILL_LINKS[i];
			if (l.x != m_x || l.y != m_y) continue;
			int nx = -1, ny = -1;
			if (pressed & BTN_UP) { nx = l.upX; ny = l.upY; }
			else if (pressed & BTN_DOWN) { nx = l.downX; ny = l.downY; }
			else if (pressed & BTN_LEFT) { nx = l.leftX; ny = l.leftY; }
			else if (pressed & BTN_RIGHT) { nx = l.rightX; ny = l.rightY; }
			if (nx >= 0 && ny >= 0 && m_state->skills.Visible(Skills::SKILL_GRID[ny][nx]))
			{
				Select(nx, ny);
				Audio::PlaySound("ShopMenuMove");
			}
			break;
		}

		if (pressed & (BTN_B | BTN_A))
		{
			const std::vector<uint8_t> visibleBefore = m_state->skills.visible;
			if (m_state->skills.Buy(Selected(), m_state->Gold))
			{
				if (m_state->skills.Level(Selected()) == 1 && UnlockOf(Selected()) != SkillUnlockType::None)
					SpriteSystem::SpriteLibrary::Preload(m_assets.c_str(), "getItemScreenSpritesheet");   // read while the piece grows
				StartReveal(Selected(), visibleBefore);
				/* SkillScreen.CheckForSkillUnlock (line 586): a class upgrade
				 * also upgrades the hero of that class right away */
				static const std::pair<Skills::SkillType, uint8_t> ups[] = {
					{ Skills::SkillType::Knight_Up, ClassType::Knight }, { Skills::SkillType::Mage_Up, ClassType::Wizard },
					{ Skills::SkillType::Barbarian_Up, ClassType::Barbarian }, { Skills::SkillType::Assassin_Up, ClassType::Assassin },
					{ Skills::SkillType::Ninja_Up, ClassType::Ninja }, { Skills::SkillType::Banker_Up, ClassType::Banker },
					{ Skills::SkillType::SpellSword_Up, ClassType::SpellSword }, { Skills::SkillType::Lich_Up, ClassType::Lich } };
				for (const auto &u : ups)
					if (Selected() == u.first && m_state->hero.classType == u.second)
						m_state->hero.classType = (uint8_t) (u.second + 8);   // the "2" class
				Refresh();
				for (int i : m_reveal.newIcons) m_icons[i]->Visible(false);   // after the piece
				if (m_reveal.kind != Reveal::None) m_manor->GetChildAt(m_reveal.piece)->Visible(false);
				Audio::PlaySound("TraitUpgrade");
				if (m_state->skills.IsMaxed(Selected())) Audio::PlaySound("TraitMaxxed");
			}
			else if (m_state->skills.IsMaxed(Selected())) m_flash = 0.6;
			else Audio::PlaySound("TraitPurchaseFail"), m_flash = 0.6; // too expensive or maxed
		}
		return (pressed & BTN_START) != 0;
	}

	void ManorScreen::Draw(uint32_t *frame)
	{
		gfx_begin(frame);
		gfx_clear(0xFF1A2440u);
		gfx_fill(0, 340, SCREEN_W, 140, 0xFF2A3A2Cu);
		if (m_state == nullptr || m_manor == nullptr) return;

		if (m_sky != nullptr)
		{
			gfx_depth(1);
			m_sky->Draw(&m_camera);
			gfx_depth(0.6f);
			for (SpriteObj *cloud : m_clouds) cloud->Draw(&m_camera);
			gfx_depth(0);
		}
		if (m_shake > 0) m_camera.X(660 + (((int) (m_shake * 60)) & 1 ? 5.0f : -5.0f));   // ShakeScreen(5)
		m_manor->Draw(&m_camera);
		m_effects.Draw(&m_camera);
		if (!m_iconsHidden) DrawIcons(frame);
		m_camera.X(660);

		if (m_title != nullptr && !m_iconsHidden) m_title->Draw(&m_screen);

		// Details panel: on the right, or on the second screen
		const int PANEL_X = GFX_DUAL_SCREEN ? 10 : ::RogueCastle::PANEL_X;
		const int PANEL_RIGHT = GFX_DUAL_SCREEN ? 320 : SCREEN_W, PANEL_BOTTOM = GFX_DUAL_SCREEN ? 240 : SCREEN_H;
		gfx_view(GFX_BOTTOM_VIEW);
		if (GFX_DUAL_SCREEN || !m_iconsHidden)
			gfx_fill(PANEL_X - 4, 0, PANEL_RIGHT - PANEL_X + 4, PANEL_BOTTOM, 0xE0101018u);
		gfx_fill(PANEL_X - 4, 0, 2, PANEL_BOTTOM, GOLD);
		if (m_iconsHidden)
		{
			const std::string show = WithButtons(Text::Loc::Get("LOC_ID_SKILL_SCREEN_6_NEW"));
			m_font.DrawOutlined(frame, m_font.Wrap(show, 0.3f, (float) (PANEL_RIGHT - PANEL_X - 6)).c_str(), PANEL_X, 12, 0.3f, GREY, BLACK, 1);
			gfx_view(GFX_WORLD_VIEW);
			return;
		}
		char buf[128];
		const float s = 0.3f, w = (float) (PANEL_RIGHT - PANEL_X - 6);
		float y = 8;
		snprintf(buf, sizeof(buf), "%d", m_state->Gold);
		m_titleFont.DrawOutlined(frame, buf, PANEL_RIGHT - 8, y, 0.3f, GOLD, BLACK, 1, Text::Align::Right);
		if (!GFX_DUAL_SCREEN) y += 40;

		// Hints
		std::string buy = WithButtons(Text::Loc::Get("LOC_ID_SKILL_SCREEN_1_NEW"));
		std::string leave = WithButtons(Text::Loc::Get("LOC_ID_SKILL_SCREEN_3_NEW"));
		std::string hide = WithButtons(Text::Loc::Get("LOC_ID_SKILL_SCREEN_2_NEW"));
		// Stacked from the bottom of the panel
		float hy = PANEL_BOTTOM - 4;
		for (const std::string &hint : { leave, hide, buy })
		{
			std::string wrapped = m_font.Wrap(hint, 0.28f, w);
			int lines = 1;
			for (char c : wrapped) lines += c == '\n';
			hy -= m_font.LineSpacing() * 0.28f * lines;
			m_font.DrawOutlined(frame, wrapped.c_str(), PANEL_X, hy, 0.28f, GREY, BLACK, 1);
			hy -= 4;
		}
		int i = SkillIndex(Selected());
		if (i >= 0)
		{
			const Skills::SkillInfo &info = Skills::SKILLS[i];
			Skills::SkillType t = info.type;
			int level = m_state->skills.Level(t);
			const float first = y;
			auto describe = [&](float fit, bool draw)   // returns where the text ends
			{
				y = first;
				auto line = [&](const std::string &text, uint32_t colour, float scale)
				{
					scale *= fit;
					std::string wrapped = m_font.Wrap(text, scale, w);
					if (draw) m_font.DrawOutlined(frame, wrapped.c_str(), PANEL_X, y, scale, colour, BLACK, 1);
					int lines = 1;
					for (char c : wrapped) lines += c == '\n';
					y += m_font.LineSpacing() * scale * lines + 3;
				};
				line(Text::Loc::Get(info.nameLocID), GOLD, 0.38f);
				snprintf(buf, sizeof(buf), "%s%s%d/%d", Text::Loc::Get("LOC_ID_SKILL_SCREEN_9"), Text::Loc::Own(" : "), level, info.maxLevel);
				line(buf, WHITE, s);
				if (info.displayStat)
				{
					std::string unit = Unit(info.unit);
					line(std::string(Text::Loc::Get("LOC_ID_SKILL_SCREEN_7")) + Text::Loc::Own(" : ") + Amount(info, m_state->skills.ModifierAmount(t)) + unit, WHITE, s);
					if (level < info.maxLevel)
						line(std::string(Text::Loc::Get("LOC_ID_SKILL_SCREEN_8")) + Text::Loc::Own(" : ") + "+" + Amount(info, info.perLevelModifier) + unit, WHITE, s);
				}
				y += 4;
				line(Text::Loc::Get(info.descLocID), GREY, s);
				if (*info.inputLocID) line(WithButtons(Text::Loc::Get(info.inputLocID)), GREY, s);
				y += 6;
				if (level >= info.maxLevel)
					line(Text::Loc::Get("LOC_ID_SKILL_SCREEN_19"), GOLD, 0.34f);
				else
				{
					std::string cost = Text::Loc::Format("LOC_ID_SKILL_SCREEN_10_NEW", std::to_string(m_state->skills.TotalCost(t)),
						Text::Loc::Get(level > 0 ? "LOC_ID_SKILL_SCREEN_12" : "LOC_ID_SKILL_SCREEN_11"));
					bool affordable = m_state->Gold >= m_state->skills.TotalCost(t);
					line(cost, (m_flash > 0 && (int) (m_flash * 10) % 2) ? RED : (affordable ? GOLD : RED), 0.34f);
				}
				return y;
			};
			// Written smaller when a long description would reach the keys below
			float fit = 1;
			while (fit > 0.75f && describe(fit, false) > hy) fit -= 0.05f;
			describe(fit, true);
		}
		gfx_view(GFX_WORLD_VIEW);
		m_unlock.Draw(frame);
	}

	// SkillObj.Draw: a shadow, the icon, its level, and a coin when the gold is there
	void ManorScreen::DrawIcons(uint32_t *frame)
	{
		m_halo->Draw(&m_camera);
		const float size = GFX_DUAL_SCREEN ? 0.25f : 0.24f;
		for (int i = 0; i < Skills::SKILL_COUNT; i++)
		{
			SpriteObj *icon = m_icons[i];
			if (!icon->Visible() || icon->Opacity() <= 0) continue;
			const Skills::SkillType t = Skills::SKILLS[i].type;
			const Vector2 at = icon->Position();
			const float opacity = icon->Opacity();
			icon->TextureColor(Color(0, 0, 0));
			icon->Opacity(opacity * 0.5f);
			icon->Position(Vector2(at.X + 8, at.Y + 8));
			icon->Draw(&m_camera);
			icon->TextureColor(Color(255, 255, 255));
			icon->Opacity(opacity);
			icon->Position(at);
			icon->Draw(&m_camera);

			const bool maxed = m_state->skills.IsMaxed(t);
			const std::string level = maxed ? Text::Loc::Get("LOC_ID_SKILL_SCREEN_19")
				: std::to_string(m_state->skills.Level(t)) + "/" + std::to_string(Skills::SKILLS[i].maxLevel);
			const float x = (at.X - m_camera.X()) * 0.5f + SCREEN_W / 2, y = ((float) icon->Bounds().Bottom() - m_camera.Y()) * 0.5f + SCREEN_H / 2;
			const uint32_t alpha = (uint32_t) (255 * opacity) << 24;
			// In the screen's own pixels on the 3DS (the manor is drawn at 0.625)
			const float k = GFX_DUAL_SCREEN ? 0.625f : 1, top = GFX_DUAL_SCREEN ? 48 : 0;
			if (GFX_DUAL_SCREEN) gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
			m_font.DrawOutlined(frame, level.c_str(), x * k, (y - top) * k - m_font.LineSpacing() * size / 2, size, (maxed ? 0xFFFF00u : 0xFFFFFFu) | alpha, alpha, 1, Text::Align::Centre);
			if (GFX_DUAL_SCREEN) gfx_view(GFX_WORLD_VIEW);
			if (!maxed && m_state->Gold >= m_state->skills.TotalCost(t))
			{
				m_coin->Opacity(opacity);
				m_coin->Position(Vector2(at.X + 18, at.Y - 40));
				m_coin->Draw(&m_camera);
			}
		}
	}
}
