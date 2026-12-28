/* Port of RogueCastle/src/Screens/GameOverScreen.cs. */
#include "GameOverScreen.h"
#include "../GameObjects/Player/PlayerObj.h"
#include "EnemyNames.h"
#include "../Types/PlayerPart.h"
#include "../GameObjects/EnemyObjs/EnemyObj.h"
#include "../GameObjects/RoomObjs/RoomObj.h"
#include "../../Text/LocIDs.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"

#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const char *SHEET = "uiExtraSpritesheet";   // tools/make_subsheet.py
		const int NUM_HINTS = 44;   // GameEV.GAME_HINTS: LOC_ID_HINT_1..44
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u;
		const uint32_t OUTLINE = 0xFFB58E27u;   // the lineage plaque outline
		const uint32_t HINT_COLOUR = 0xFFFFFE80u;   // Color(255, 254, 128)
		/* The C# caps nothing, but every killed enemy becomes a drawn
		 * container here: 60 covers a long run without bliting the
		 * whole bestiary. */
		const size_t PARADE_MAX = 60;

		SpriteObj *Make(const char *name, float x, float y)
		{
			SpriteObj *s = new SpriteObj(name);
			s->ForceDraw(true);
			s->Position(Vector2(x, y));
			return s;
		}

		float Clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : (float) v; }
		float QuadInOut(double t)
		{
			t = Clamp01(t);
			return (float) (t < 0.5 ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t));
		}

		// frame = last * (1 - k), k in 0..1
		void Darken(uint32_t *frame, const std::vector<uint32_t> &last, float k, float dx, float dy)
		{
#ifdef __3DS__
			(void) frame;
			(void) last;
			gfx_draw_snapshot(dx, dy);
			gfx_dim(0, SCREEN_H, (int) ((1 - k) * 256));
#else
			uint32_t m = (uint32_t) ((1 - k) * 256);
			const int ox = (int) lroundf(dx), oy = (int) lroundf(dy);
			for (int y = 0; y < SCREEN_H; y++)
				for (int x = 0; x < SCREEN_W; x++)
				{
					const int sx = x - ox, sy = y - oy;
					const uint32_t c = sx < 0 || sy < 0 || sx >= SCREEN_W || sy >= SCREEN_H ? 0 : last[(size_t) sy * SCREEN_W + sx];
					frame[(size_t) y * SCREEN_W + x] = 0xFF000000u | (((c & 0xFF00FFu) * m >> 8) & 0xFF00FFu) | (((c & 0xFF00u) * m >> 8) & 0xFF00u);
				}
#endif
		}
	}

	// A hero container dressed as the dead one (UpdateEquipmentObjs/Colours)
	DS2DEngine::ObjContainer *GameOverScreen::MakeHero(const char *sprite, float scale)
	{
		DS2DEngine::ObjContainer *hero = new DS2DEngine::ObjContainer(sprite);
		hero->Scale(Vector2(scale, scale));
		hero->Flip(m_look.flip ? SpriteEffects::FlipHorizontally
		                       : SpriteEffects::None);
		hero->ForceDraw(true);
		Dress(hero, sprite);
		return hero;
	}

	void GameOverScreen::Dress(DS2DEngine::ObjContainer *hero, const char *sprite)
	{
		DressAs(hero, sprite, m_look, m_heir);
	}

	void GameOverScreen::DressAs(DS2DEngine::ObjContainer *hero, const char *sprite, const HeroLook &look, const Lineage::Heir &heir)
	{
		hero->ChangeSprite(sprite);
		PlayerObj::WearPieces(hero, heir);
		for (int i = 0; i < hero->NumChildren(); i++)
		{
			if (i < (int) look.visible.size()) hero->GetChildAt(i)->Visible(look.visible[i]);
			if (i < (int) look.colours.size()) hero->GetChildAt(i)->TextureColor(look.colours[i]);
		}
		const int EXTRA = 15;   // PlayerPart.Extra
		if (!look.extraSuffix.empty() && hero->NumChildren() > EXTRA)
		{
			std::string base = sprite;
			base.replace(base.find("_Character"), 10, look.extraSuffix);
			if (SpriteSystem::SpriteLibrary::ContainsSprite(base)) hero->GetChildAt(EXTRA)->ChangeSprite(base);
		}
	}

	bool GameOverScreen::Open(const char *assetsDir, const std::vector<uint32_t> &lastFrame,
	                          const Lineage::Heir &hero, const HeroLook &look,
	                          const std::vector<std::pair<uint8_t, int>> &kills,
	                          int killerKind, const std::string &killerName)
	{
		Close();
		m_look = look;
		m_heir = hero;
		m_female = hero.isFemale;
		bool ok = m_font.Loaded() || m_font.Load(assetsDir, "Junicode");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("GameOverSpotlight_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, SHEET) && ok;
		m_lastFrame = lastFrame;
		if (!GFX_DUAL_SCREEN) m_lastFrame.resize((size_t) SCREEN_W * SCREEN_H, BLACK);

		/* The camera stays at the castle's zoom (the C#'s Zoom 1 on its
		 * 1320x720 screen IS the port's 0.5) and recentres on the body
		 * over 1 s (GameOverScreen.cs line 270: the feet 10 under the
		 * centre). The hero does not move. */
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
		m_uiCamera.Position(Vector2(660, 360));
		m_uiCamera.Zoom(0.5f);
		m_uiCamera.ElapsedTotalSeconds(0);
		// The light cone points down onto the body (LoadContent line 126)
		m_spotlight = Make("GameOverSpotlight_Sprite", 1320 / 2, 40 + 150);
		m_spotlight->Rotation(90);
		m_plate = Make("DialogBox_Sprite", 1320 / 2, 610);
		if (GFX_DUAL_SCREEN)
		{
			// Alone on the second screen, 312x150 around (160, 90)
			m_plate->Scale(Vector2(m_plate->Scale().X * 624 / m_plate->Width(), m_plate->Scale().Y * 300 / m_plate->Height()));
			m_plate->Position(Vector2(660 + (160 - 320) * 2, 360 + (90 - 240) * 2));
		}
		/* The heir's framed portrait (m_playerFrame, line 137): the same
		 * frame as the lineage screen, without its plaque (line 129:
		 * DisablePlaque), at the body position -120. The 3DS has the
		 * room to lift it clear of the hero. */
		m_cardY = look.y - 120 - (GFX_DUAL_SCREEN ? 50 : 0);
		m_frame = Make("LineageScreenFrame_Sprite", look.x + 5, m_cardY - 12);
		m_frame->Scale(Vector2(2.8f, 2.8f));
		m_portrait = MakeHero("PlayerIdle_Character", look.scale);
		m_portrait->Position(Vector2(look.x + 10, m_cardY));
		for (int i : { PlayerPart::Sword1, PlayerPart::Sword2 })   // LineageObj.cs line 98
			if (i < m_portrait->NumChildren()) m_portrait->GetChildAt(i)->Visible(false);
		m_hero = MakeHero("PlayerHurt_Character", look.scale);
		m_hero->AnimationDelay(1 / 10.0f);
		m_hero->Position(Vector2(look.x, look.y));

		/* DropStats (line 300): the killed enemies of the run, laid out in
		 * a line from the camera's top-left + (200, 450), 25 apart,
		 * wrapping every 950, half scale, facing left. */
		m_parade.clear();
		m_paradeAt.clear();
		double delay = 0;
		/* Camera.TopLeftCorner + (200, 450): the camera lands on the
		 * body, so the view spans it +- (660, 360). */
		float px = look.x - 660 + 200, py = look.y + look.feet - 10 - 360 + 450;
		float rowStart = px, rowEnd = px + 950;
		if (GFX_DUAL_SCREEN)
		{
			// The top screen is 800 units wide here
			px = rowStart = look.x - 370;
			rowEnd = look.x + 370;
			py = look.y + look.feet + 45;
		}
		for (const std::pair<uint8_t, int> &kill : kills)
		{
			if (m_parade.size() >= PARADE_MAX) break;
			EnemyObj *enemy = RoomObj::CreateEnemyOfType(kill.first, kill.second, nullptr);
			if (enemy == nullptr) continue;
			enemy->IsPaused = true;
			enemy->DisableAllWeightFlag = true;
			
			enemy->IsCollidableFlag = false;
			enemy->Scale(Vector2(enemy->Scale().X * 0.5f, enemy->Scale().Y * 0.5f));
			enemy->Flip(SpriteEffects::FlipHorizontally);
			enemy->Opacity(0);
			enemy->PlayAnimation(true);
			enemy->Position(Vector2(px, py));
			px += 25;
			if (px + 60 > rowEnd)
			{
				px = rowStart;
				py += 30;
			}
			m_parade.push_back(enemy);
			m_paradeAt.push_back(4 + delay);
			delay += 0.05;
		}

		std::string name = Text::Loc::Format(m_female ? "LOC_ID_LINEAGE_OBJ_14_NEW" : "LOC_ID_LINEAGE_OBJ_12_NEW",
		                                     Text::Loc::Own(hero.name), hero.romanNumeral);
		while (!name.empty() && name.back() == ' ') name.pop_back();
		// GameOverScreen.cs line 395: "slain by" a boss, "killed by" an
		// enemy, a shot without a shooter, a trap, or just "killed"
		const char *slainID = killerKind == 2 ? "LOC_ID_GAME_OVER_SCREEN_3_NEW" : killerKind == 1 ? "LOC_ID_GAME_OVER_SCREEN_4_NEW"
		                    : killerKind == 3 ? "LOC_ID_GAME_OVER_SCREEN_5_NEW" : killerKind == 4 ? "LOC_ID_GAME_OVER_SCREEN_6_NEW"
		                    : "LOC_ID_GAME_OVER_SCREEN_7_NEW";
		std::string enemy = killerName;
		for (const EnemyNameLoc &e : ENEMY_NAMES)
			if (killerName == e.name) { enemy = Text::Loc::Get(e.locID); break; }
		m_slain = Text::Loc::Format((std::string(slainID) + (m_female ? "_F" : "")).c_str(), name, enemy);
		char id[32];
		snprintf(id, sizeof(id), "LOC_ID_HINT_%d", 1 + rand() % NUM_HINTS);
		// The hints that name a button end in _NEW (GameEV.GAME_HINTS)
		std::string withButton = std::string(id) + "_NEW";
		m_hint = Text::Loc::Get(withButton.c_str());
		if (m_hint == withButton) m_hint = Text::Loc::Get(id);
		static const char *const BUTTONS[][2] = {
			{ "[Input:9]", "SELECT" }, { "[Input:10]", "B" }, { "[Input:13]", GFX_DUAL_SCREEN ? "L" : "L1" },
			{ "[Input:18]", "Down" }, { "[Input:PLAYER_DASHLEFT]", GFX_DUAL_SCREEN ? "ZL" : "L2" },
			{ "[Input:PLAYER_DASHRIGHT]", GFX_DUAL_SCREEN ? "ZR" : "R2" } };
		for (const auto &b : BUTTONS)
		{
			size_t tag = m_hint.find(b[0]);
			if (tag != std::string::npos) m_hint.replace(tag, strlen(b[0]), b[1]);
		}
		m_partingTitle = Text::Loc::Format(m_female ? "LOC_ID_GAME_OVER_SCREEN_8_NEW_F" : "LOC_ID_GAME_OVER_SCREEN_8_NEW", name);
		m_continue = Text::Loc::Get("LOC_ID_GAME_OVER_SCREEN_1_NEW");
		size_t at = m_continue.find("[Input:0]");
		if (at != std::string::npos) m_continue.replace(at, 9, "A");
		m_time = 0;
		m_ghostDrift = 0;
		m_open = true;
		return ok;
	}

	/* GameOverBossScreen.cs OnEnter: what differs from the hero's death */
	bool GameOverScreen::OpenBoss(const char *assetsDir, const std::vector<uint32_t> &lastFrame,
	                              const Lineage::Heir &hero, const HeroLook &look)
	{
		Lineage::Heir knight;
		knight.name = hero.name;
		const bool ok = Open(assetsDir, lastFrame, knight, look, {});
		m_boss = true;
		delete m_hero;
		m_hero = new DS2DEngine::ObjContainer("EnemyLastBossDeath_Character");
		m_hero->Scale(Vector2(look.scale, look.scale));
		m_hero->Flip(look.flip ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
		m_hero->ForceDraw(true);
		m_hero->AnimationDelay(1 / 10.0f);
		m_hero->Position(Vector2(look.x, look.y));
		// m_playerFrame: Johannes as he was, a knight in an open helm
		static const struct { int part; const char *sprite; } PIECES[] = {
			{ PlayerPart::Head, "PlayerIdleHead8_Sprite" }, { PlayerPart::Chest, "PlayerIdleChest1_Sprite" }, { PlayerPart::ShoulderA, "PlayerIdleShoulderA1_Sprite" }, { PlayerPart::ShoulderB, "PlayerIdleShoulderB1_Sprite" } };
		for (const auto &p : PIECES)
			if (p.part < m_portrait->NumChildren() && SpriteSystem::SpriteLibrary::ContainsSprite(p.sprite))
				m_portrait->GetChildAt(p.part)->ChangeSprite(p.sprite);
		for (int i : { PlayerPart::Boobs, PlayerPart::Bowtie, PlayerPart::Glasses, PlayerPart::Light, PlayerPart::Wings })
			if (i < m_portrait->NumChildren()) m_portrait->GetChildAt(i)->Visible(false);
		if (PlayerPart::Extra < m_portrait->NumChildren()) m_portrait->GetChildAt(PlayerPart::Extra)->ChangeSprite("PlayerIdleShield_Sprite");
		m_portrait->Scale(Vector2(2, 2));
		m_portrait->Flip(SpriteEffects::None);
		if (SpriteSystem::SpriteLibrary::ContainsSprite("King_Sprite"))
		{
			// DropStats: the king he killed, at the camera's corner + (200, 450)
			m_king = Make("King_Sprite", look.x - (GFX_DUAL_SCREEN ? 340 : 460), look.y + look.feet - 10 + 90);
			m_king->OutlineWidth(2);
		}
		const std::string boss = Text::Loc::Get("LOC_ID_ENEMY_NAME_75");
		std::string name = Text::Loc::Format(hero.isFemale ? "LOC_ID_LINEAGE_OBJ_14_NEW" : "LOC_ID_LINEAGE_OBJ_12_NEW", Text::Loc::Own(hero.name), hero.romanNumeral);
		while (!name.empty() && name.back() == ' ') name.pop_back();
		m_slain = Text::Loc::Format("LOC_ID_GAME_OVER_BOSS_SCREEN_5_NEW", boss, name);
		m_hint = Text::Loc::Get("LOC_ID_GAME_OVER_BOSS_SCREEN_3");
		m_partingTitle = Text::Loc::Format("LOC_ID_GAME_OVER_SCREEN_8_NEW", boss);
		m_continue = Text::Loc::Get("LOC_ID_GAME_OVER_BOSS_SCREEN_1_NEW");
		const size_t at = m_continue.find("[Input:0]");
		if (at != std::string::npos) m_continue.replace(at, 9, "A");
		return ok;
	}

	bool GameOverScreen::OpenDefied(const char *assetsDir, const std::vector<uint32_t> &lastFrame,
	                                const Lineage::Heir &hero, const HeroLook &look)
	{
		bool ok = Open(assetsDir, lastFrame, hero, look, {});
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("SkillUnlockTitlePlate_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "titlesSpritesheet") && ok;
		m_defied = true;
		m_titlePlate = Make("SkillUnlockTitlePlate_Sprite", 1320 / 2, 360 - 200);
		m_title = Make(Text::Loc::Sprite("DeathDefyText_Sprite").c_str(), 1320 / 2, 360 - 240);   // Game.ChangeBitmapLanguage
		m_titlePlate->Scale(Vector2(0, 0));
		m_title->Scale(Vector2(0, 0));
		return ok;
	}

	// The camera's way from the castle's place to the body: the feet 10
	// under the centre
	void GameOverScreen::MoveCamera(float e)
	{
		m_camera.X(660 + (m_look.x - 660) * e);
		m_camera.Y(360 + (m_look.y + m_look.feet - 10 - 360) * e);
	}

	bool GameOverScreen::UpdateDefied(double before)
	{
		const double t = m_time;
		auto at = [&](double when) { return before < when && t >= when; };
		MoveCamera(t < 4 ? QuadInOut(t) : 1 - QuadInOut(t - 4));
		Audio::DuckMusic(t < 1 ? 1 - 0.9f * (float) t : t < 4 ? 0.1f : 0.1f + 0.9f * Clamp01(t - 4));
		if (at(1.1)) Audio::PlaySound("Player_Death_Spotlight");
		if (at(2))   // PlayerLevelUpAnimation
		{
			Dress(m_hero, "PlayerLevelUp_Character");
			m_hero->PlayAnimation(false);
		}
		if (at(2.1)) Audio::PlaySound("GetItemStinger3");
		auto back = [](double u) { u = Clamp01(u) - 1; return (float) (u * u * (2.70158 * u + 1.70158) + 1); };
		if (t >= 2)
		{
			const float plate = back((t - 2) / 0.5), title = 0.8f * back((t - 2.1) / 0.5);
			m_titlePlate->Scale(Vector2(plate, plate));
			m_title->Scale(Vector2(title, title));
		}
		const float left = 1 - Clamp01((t - 4) / 0.5);   // ExitTransition
		m_titlePlate->Opacity(left);
		m_title->Opacity(left);
		m_spotlight->Opacity(left * Clamp01((t - 1) / 0.1));
		return t >= 5.2;
	}

	void GameOverScreen::Close()
	{
		if (!m_open) return;
		if (m_defied) Audio::DuckMusic(1);
		delete m_titlePlate; delete m_title;
		m_titlePlate = m_title = nullptr;
		m_defied = false;
		delete m_spotlight; delete m_ghost; delete m_plate; delete m_hero;
		delete m_frame; delete m_portrait; delete m_king;
		m_king = nullptr;
		m_boss = false;
		m_closing = -1;
		for (bool &played : m_deathSound) played = false;
		for (EnemyObj *e : m_parade) delete e;
		m_parade.clear();
		m_paradeAt.clear();
		m_hero = m_portrait = nullptr;
		m_spotlight = m_ghost = m_plate = m_frame = nullptr;
		m_lastFrame.clear();
		m_lastFrame.shrink_to_fit();
		m_open = false;
	}

	bool GameOverScreen::Update(uint32_t pressed, double dt)
	{
		if (!m_open) return true;
		// GameOverScreen.OnEnter: the music stops, the stinger plays at 1.2 s
		if (m_time == 0) { if (!m_defied) Audio::StopMusic(); Audio::PlaySound("Player_Death_FadeToBlack"); }
		if (m_closing >= 0)
		{
			// ExitTransition: all fades, the camera goes back
			m_closing += dt;
			const float e = QuadInOut(m_closing / 0.5);
			m_camera.X(m_look.x + (660 - m_look.x) * e);
			m_camera.Y(m_look.y + m_look.feet - 10 + (360 - (m_look.y + m_look.feet - 10)) * e);
			return m_closing >= 0.5;
		}
		double before = m_time;
		m_time += dt;
		m_camera.ElapsedTotalSeconds(dt);

		if (m_defied) return UpdateDefied(before);

		/* The camera recentres on the body over 1 s (Quad.EaseInOut),
		 * the zoom never changes (the C#'s Zoom 1 = the port's 0.5). */
		if (m_time <= 1) MoveCamera(QuadInOut(m_time));
		else
		{
			// on the pixel grid (2 units)
			m_camera.X(roundf(m_look.x / 2) * 2);
			m_camera.Y(roundf((m_look.y + m_look.feet - 10) / 2) * 2);
		}

		if (before < 1.1 && m_time >= 1.1) Audio::PlaySound("Player_Death_Spotlight");
		if (before < 1.2 && m_time >= 1.2) Audio::PlayMusic(m_boss ? "GameOverBossStinger" : "GameOverStinger", false);
		if (m_boss && before < 2 && m_time >= 2)
		{
			Audio::PlaySound("FinalBoss_St1_DeathGrunt");
			m_hero->PlayAnimation(false);
		}
		if (!m_boss && before < 2 && m_time >= 2)
		{
			// RunDeathAnimation1
			if (m_female) Audio::PlaySound("Player_Female_Death_01", "Player_Female_Death_02");
			else Audio::PlaySound({ "Player_Male_Death_01", "Player_Male_Death_02", "Player_Male_Death_03", "Player_Male_Death_04", "Player_Male_Death_05",
			                   "Player_Male_Death_06", "Player_Male_Death_07", "Player_Male_Death_08", "Player_Male_Death_09" });
			Dress(m_hero, "PlayerDeath_Character");
			m_hero->PlayAnimation(false);
		}
		/* The death animation's own sounds (PassInData line 55): the
		 * sword twirl at frame 2, the sword landing at 9, the body
		 * falling at 14. */
		if (m_boss && m_time > 2)
		{
			const int frame = m_hero->CurrentFrame();
			if (frame >= 3 && !m_deathSound[3]) { m_deathSound[3] = true; Audio::PlaySound("FinalBoss_St2_Deathsceen_Knees"); }
			if (frame >= 13 && !m_deathSound[13]) { m_deathSound[13] = true; Audio::PlaySound("FinalBoss_St2_Deathsceen_Fall"); }
		}
		if (!m_boss && m_time > 2)
		{
			int frame = m_hero->CurrentFrame();
			if (frame >= 2 && !m_deathSound[2]) { m_deathSound[2] = true; Audio::PlaySound("Player_Death_SwordTwirl"); }
			if (frame >= 9 && !m_deathSound[9]) { m_deathSound[9] = true; Audio::PlaySound("Player_Death_SwordLand"); }
			if (frame >= 14 && !m_deathSound[14]) { m_deathSound[14] = true; Audio::PlaySound("Player_Death_BodyFall"); }
		}
		/* The ghost (line 168): 0.4 opacity at 3 s, rises 150 over 2 s
		 * swaying (Draw line 528: X += sin(t*5) * 60 * dt), gone at 4.5. */
		if (before < 3 && m_time >= 3)
		{
			Audio::PlaySound("Player_Ghost");
			if (m_ghost == nullptr)
			{
				m_ghost = Make("PlayerGhost_Sprite", m_look.x - 36, m_look.top - 20);
				m_ghost->AnimationDelay(1 / 10.0f);
				m_ghost->PlayAnimation(true);
			}
		}
		if (m_time >= 3 && m_ghost != nullptr)
		{
			double g = m_time - 3;
			m_ghost->Opacity(g < 0.5 ? 0.8f * (float) g
			                : g < 1 ? 0.4f
			                : g < 1.5 ? 0.4f * (float) (1.5 - g) / 0.5f : 0.0f);
			m_ghost->Y(m_look.top - 20 - 150 * Clamp01(g / 2));
			m_ghostDrift += sinf((float) m_time * 5) * 60 * (float) dt;
			m_ghost->X(m_look.x - 36 + m_ghostDrift);
		}
		/* DropStats at 4 s: the parade appears enemy by enemy. */
		for (size_t i = 0; i < m_parade.size(); i++)
			if (before < m_paradeAt[i] && m_time >= m_paradeAt[i])
			{
				m_parade[i]->Opacity(1);
				Audio::PlaySound("Enemy_Kill_Plant");
			}
		const bool on = m_time > (m_boss ? 4.4 : 4) && (pressed & (BTN_A | BTN_START)) != 0;
		if (on && m_boss)
		{
			Audio::StopMusic();
			m_closing = 0;
			return false;
		}
		return on;
	}

	void GameOverScreen::Draw(uint32_t *frame)
	{
		gfx_begin(frame);
		if (!m_open) { gfx_clear(BLACK); return; }
		const float left = m_closing < 0 ? 1 : 1 - (float) ((m_closing / 0.5) * (m_closing / 0.5));   // Quad.EaseIn
		const uint32_t alpha = (uint32_t) (Clamp01(left) * 255) << 24;
		// The castle under the black moves with the camera
		const double dark = m_defied && m_time > 5 ? 1 - (m_time - 5) / 0.2 : m_closing < 0 ? m_time / 0.5 : left;
		Darken(frame, m_lastFrame, Clamp01(dark), (660 - m_camera.X()) / 2, (360 - m_camera.Y()) / 2);
		m_hero->Opacity(Clamp01(left));
		if (!m_defied) m_spotlight->Opacity(Clamp01(left) * Clamp01((m_time - 1) / 0.1));
		if (GFX_DUAL_SCREEN)
		{
			// With the camera's move the view closes in on the body, up to
			// whole pixels: the hero is sharp there
			const float e = m_closing >= 0 ? 1 - QuadInOut(m_closing / 0.5) : m_defied && m_time > 4 ? 1 - QuadInOut((m_time - 4) / 0.8) : QuadInOut((m_time - 0.5) / 0.5), scale = 0.625f + 0.375f * e;
			gfx_view(GFX_TOP_SCREEN, scale, SCREEN_W / 2 - 200 / scale, 48 + 12 * e);
		}

		// The parade of the killed enemies (DropStats)
		for (size_t i = 0; i < m_parade.size(); i++)
			if (m_time >= m_paradeAt[i])
				m_parade[i]->Draw(&m_camera);
		// The heir's framed portrait (m_playerFrame), fading in over 1 s at 4 s
		float card = m_time < 4 || m_defied ? 0 : Clamp01((m_time - 4) / 1);
		if (card > 0)
		{
			card *= Clamp01(left);
			m_frame->Opacity(card);
			m_portrait->Opacity(card);
			m_frame->Draw(&m_camera);
			m_portrait->Draw(&m_camera);
			PlayerObj::DrawFace(&m_camera, m_portrait, m_heir);
		}
		if (m_king != nullptr && m_time > 4.05)
		{
			m_king->Opacity(Clamp01(left));
			m_king->Draw(&m_camera);
		}
		m_hero->Draw(&m_camera);
		PlayerObj::DrawFace(&m_camera, m_hero, m_heir);
		if (m_time >= 3 && m_ghost != nullptr && m_ghost->Opacity() > 0.01f)
			m_ghost->Draw(&m_camera);

		// The spotlight and the plate are screen-space UI (the C#'s
		// second, camera-less pass): they never follow the moving camera
		if (m_time >= 1) m_spotlight->Draw(&m_uiCamera);
		if (m_defied)
		{
			if (m_titlePlate->ScaleX() > 0) m_titlePlate->Draw(&m_uiCamera);
			if (m_title->ScaleX() > 0) m_title->Draw(&m_uiCamera);
			if (GFX_DUAL_SCREEN) gfx_view(GFX_WORLD_VIEW);
			return;
		}
		if (GFX_DUAL_SCREEN)
		{
			gfx_view(GFX_BOTTOM_VIEW);
			if (m_time >= 2)
			{
				m_plate->Opacity(Clamp01((m_time - 2) / 0.5) * Clamp01(left));
				m_plate->Draw(&m_uiCamera);
				float y = 26;
				auto text = [&](const std::string &t, float scale, uint32_t colour)
				{
					std::string w = m_font.Wrap(t, scale, 280);
					m_font.DrawOutlined(frame, w.c_str(), 160, y, scale, colour, BLACK, 1, Text::Align::Centre);
					y += m_font.LineSpacing() * scale;
					for (char c : w) if (c == '\n') y += m_font.LineSpacing() * scale;
				};
				text(m_slain, 0.42f, WHITE);
				// smaller when it would not fit above the signature
				float w, h;
				m_font.Measure(m_font.Wrap(m_hint, 0.34f, 280).c_str(), w, h);
				text(m_hint, y + h * 0.34f > 138 ? 0.28f : 0.34f, HINT_COLOUR);
				m_font.DrawOutlined(frame, m_partingTitle.c_str(), 300, y > 138 ? y - 2 : 136, 0.28f, WHITE, BLACK, 1, Text::Align::Right);
			}
			if (m_time > 4 && m_closing < 0)
				m_font.DrawOutlined(frame, m_continue.c_str(), 160, 196, 0.38f, WHITE, BLACK, 1, Text::Align::Centre);
			gfx_view(GFX_WORLD_VIEW);
			return;
		}
		if (m_time >= 2)
		{
			m_plate->Opacity(Clamp01((m_time - 2) / 0.5) * Clamp01(left));
			m_plate->Draw(&m_uiCamera);
			const float cx = SCREEN_W / 2, top = 365 - 45;
			if (m_closing >= 0) return;
			m_font.DrawOutlined(frame, m_slain.c_str(), cx, top + 8, 0.42f, WHITE, BLACK, 1, Text::Align::Centre);
			m_font.DrawOutlined(frame, m_hint.c_str(), cx, top + 36, 0.3f, HINT_COLOUR, BLACK, 1, Text::Align::Centre);
			m_font.DrawOutlined(frame, m_partingTitle.c_str(), cx + 220, top + 66, 0.22f, WHITE, BLACK, 1, Text::Align::Right);
		}
		if (m_time > 4 && m_closing < 0)
			m_font.DrawOutlined(frame, m_continue.c_str(), SCREEN_W - 20, 70, 0.3f, WHITE, BLACK, 1, Text::Align::Right);
	}
}
