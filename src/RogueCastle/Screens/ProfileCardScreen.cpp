#include "ProfileCardScreen.h"

#include "../../Audio/Audio.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../Text/LocIDs.h"
#include "../../platform.h"
#include "../EVs/GameEV.h"
#include "../EVs/PlayerEV.h"
#include "../GameObjects/Player/PlayerObj.h"
#include "../Types/PlayerPart.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using DS2DEngine::ObjContainer;
using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const uint32_t INK = 0xFF000000u, PAPER = 0xFFEBDCB9u, WHITE = 0xFFFFFFFFu;
		const int TOP_W = 400, BOTTOM_W = 320, H = 240;

		float Clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
		float BackOut(float t) { t = Clamp01(t) - 1; return t * t * (2.70158f * t + 1.70158f) + 1; }
		float BackIn(float t) { t = Clamp01(t); return t * t * (2.70158f * t - 1.70158f); }

		// "12.5", without useless zeros (float.ToString)
		std::string Number(float v)
		{
			char buf[32];
			snprintf(buf, sizeof(buf), "%.6g", v);
			return buf;
		}

		// LoadCardColour: the front and the back
		void ColoursOf(uint8_t cls, uint32_t &front, uint32_t &back)
		{
			const uint32_t red = 0xFFFF0000u, green = 0xFF008000u, blue = 0xFF0000FFu, gold = 0xFFFFD700u, grey = 0xFF808080u;
			switch (cls)
			{
			case ClassType::Assassin: case ClassType::Assassin2: front = back = green; break;
			case ClassType::Knight: case ClassType::Knight2: front = back = WHITE; break;
			case ClassType::Wizard: case ClassType::Wizard2: front = back = blue; break;
			case ClassType::Banker: case ClassType::Banker2: front = back = gold; break;
			case ClassType::Lich: case ClassType::Lich2: front = back = 0xFF101010u; break;
			case ClassType::SpellSword: case ClassType::SpellSword2: front = blue; back = red; break;
			case ClassType::Ninja: case ClassType::Ninja2: front = back = grey; break;
			case ClassType::Dragon: front = WHITE; back = green; break;
			default: front = back = red; break;
			}
		}

		uint32_t Shade(uint32_t c, int percent)
		{
			return 0xFF000000u | ((c >> 16 & 255) * percent / 100) << 16 | ((c >> 8 & 255) * percent / 100) << 8 | (c & 255) * percent / 100;
		}

		// ClassType.ProfileCardDescription
		std::string ClassText(uint8_t cls)
		{
			const std::string crit = Number(PlayerEV::ASSASSIN_CRITCHANCE_MOD * 100), critDamage = Number(PlayerEV::ASSASSIN_CRITDAMAGE_MOD * 100);
			switch (cls)
			{
			case ClassType::Knight: return Text::Loc::Get("LOC_ID_PROFILE_DESC_1");
			case ClassType::Knight2: return Text::Loc::Get("LOC_ID_PROFILE_DESC_2");
			case ClassType::Assassin: return Text::Loc::Format("LOC_ID_PROFILE_DESC_3_NEW", crit, critDamage);
			case ClassType::Assassin2: return Text::Loc::Format("LOC_ID_PROFILE_DESC_4_NEW", crit, critDamage);
			case ClassType::Banker: return Text::Loc::Format("LOC_ID_PROFILE_DESC_5_NEW", Number(PlayerEV::BANKER_GOLDGAIN_MOD * 100));
			case ClassType::Banker2: return Text::Loc::Format("LOC_ID_PROFILE_DESC_6_NEW", Number(PlayerEV::BANKER_GOLDGAIN_MOD * 100));
			case ClassType::Wizard: return Text::Loc::Format("LOC_ID_PROFILE_DESC_7_NEW", std::to_string(GameEV::MAGE_MANA_GAIN));
			case ClassType::Wizard2: return Text::Loc::Format("LOC_ID_PROFILE_DESC_8_NEW", std::to_string(GameEV::MAGE_MANA_GAIN));
			case ClassType::Barbarian: return Text::Loc::Get("LOC_ID_PROFILE_DESC_9");
			case ClassType::Barbarian2: return Text::Loc::Get("LOC_ID_PROFILE_DESC_10");
			case ClassType::Ninja: return Text::Loc::Format("LOC_ID_PROFILE_DESC_11_NEW", Number(PlayerEV::NINJA_MOVESPEED_MOD * 100));
			case ClassType::Ninja2: return Text::Loc::Format("LOC_ID_PROFILE_DESC_12_NEW", Number(PlayerEV::NINJA_MOVESPEED_MOD * 100));
			case ClassType::SpellSword: return Text::Loc::Format("LOC_ID_PROFILE_DESC_13_NEW", Number(GameEV::SPELLSWORD_ATTACK_MANA_CONVERSION * 100));
			case ClassType::SpellSword2: return Text::Loc::Format("LOC_ID_PROFILE_DESC_14_NEW", Number(GameEV::SPELLSWORD_ATTACK_MANA_CONVERSION * 100));
			case ClassType::Lich: return Text::Loc::Get("LOC_ID_PROFILE_DESC_15");
			case ClassType::Lich2: return Text::Loc::Get("LOC_ID_PROFILE_DESC_16");
			case ClassType::Dragon: return Text::Loc::Get("LOC_ID_PROFILE_DESC_17");
			case ClassType::Traitor: return Text::Loc::Get("LOC_ID_PROFILE_DESC_18");
			default: return "";
			}
		}

		// EquipmentAbilityType.ShortDescription
		std::string RuneText(int type, float amount)
		{
			const std::string n = Number(amount);
			const char *many = amount > 1 ? "A" : "B";
			auto plural = [&](const char *id) { return Text::Loc::Format((std::string(id) + many).c_str(), n); };
			switch (type)
			{
			case EquipmentAbilityType::DoubleJump: return plural("LOC_ID_EQUIPMENT_SHORT_1_NEW_");
			case EquipmentAbilityType::Dash: return plural("LOC_ID_EQUIPMENT_SHORT_2_NEW_");
			case EquipmentAbilityType::Vampirism: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_3_NEW", n);
			case EquipmentAbilityType::Flight: return plural("LOC_ID_EQUIPMENT_SHORT_4_NEW_");
			case EquipmentAbilityType::ManaGain: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_5_NEW", n);
			case EquipmentAbilityType::DamageReturn: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_7_NEW", n);
			case EquipmentAbilityType::GoldGain: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_8_NEW", n);
			case EquipmentAbilityType::MovementSpeed: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_9_NEW", n);
			case EquipmentAbilityType::ArchitectFee: return Text::Loc::Get("LOC_ID_EQUIPMENT_SHORT_10");
			case EquipmentAbilityType::NewGamePlusGoldBonus: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_11_NEW", n);
			case EquipmentAbilityType::RoomLevelUp: return Text::Loc::Format("LOC_ID_EQUIPMENT_SHORT_12_NEW", n);
			case EquipmentAbilityType::RoomLevelDown: return plural("LOC_ID_EQUIPMENT_SHORT_13_NEW_");
			default: return "";
			}
		}
	}

	void ProfileCardScreen::Close()
	{
		delete m_background; delete m_coin; delete m_hero;
		m_background = m_coin = nullptr;
		m_hero = nullptr;
		if (m_open) SpriteSystem::SpriteLibrary::FreeSheet("cardSpritesheet");
		m_open = false;
	}

	bool ProfileCardScreen::LoadContent(const char *assetsDir)
	{
		m_assets = assetsDir;
		m_camera.Position(Vector2(0, 0));   // frame = position / 2 + the middle
		m_camera.Zoom(0.5f);
		return m_font.Load(assetsDir, "Junicode");
	}

	void ProfileCardScreen::Open(PlayerObj *player, const Save::GameState &save, const GameOverScreen::HeroLook &look, const std::string &heroName)
	{
		Close();
		m_open = true;
		m_time = 0;
		m_exitTime = -1;
		m_heir = save.hero;
		const uint8_t cls = m_heir.classType;
		ColoursOf(cls, m_front, m_back);
		Audio::PlaySound("StatCard_In");

		// The front (LoadFrontCardStats)
		m_name = heroName;
		m_gold = std::to_string(save.Gold);
		m_class = std::string(Text::Loc::Get("LOC_ID_PROFILE_CARD_SCREEN_12")) + " " + std::to_string(save.skills.PlayerLevel()) + " - "
			+ Text::Loc::Get(LocIDs::ClassType_ToStringID(cls, m_heir.isFemale));
		m_health = std::to_string((int) player->CurrentHealth) + "/" + std::to_string((int) player->MaxHealth());
		m_mana = std::to_string((int) player->CurrentMana) + "/" + std::to_string((int) player->MaxMana());
		m_description = ClassText(cls);
		for (uint8_t trait : { m_heir.trait1, m_heir.trait2 })
			if (trait != TraitType::None)
			{
				const char *id = trait == TraitType::Gay && !m_heir.isFemale ? "LOC_ID_TRAIT_PROF_2b" : LocIDs::TraitType_ProfileCardDescriptionID(trait);
				m_description += std::string("\n\n") + Text::Loc::Get(LocIDs::TraitType_ToStringID(trait)) + ": " + Text::Loc::Get(id);
			}

		// ChangeParts: a pose at random, on the ground or in the air
		static const char *const GROUND[] = { "Idle", "Attacking3", "Walking", "LevelUp", "Dash", "FrontDash" }, *const AIR[] = { "Jumping", "AirAttack", "Falling" };
		const bool dragon = cls == ClassType::Dragon;   // no sword
		std::string pose;
		m_inAir = rand() % 2 == 0;
		do pose = m_inAir ? AIR[rand() % 3] : GROUND[rand() % 6];
		while (dragon && (pose == "Attacking3" || pose == "AirAttack"));
		pose = "Player" + pose + "_Character";
		m_hero = new ObjContainer(pose);
		GameOverScreen::DressAs(m_hero, pose.c_str(), look, m_heir);
		m_hero->GetChildAt(PlayerPart::Light)->Visible(false);
		m_hero->Scale(Vector2(fabsf(player->ScaleX()), player->ScaleY()));
		m_hero->OutlineWidth(2);
		m_hero->ForceDraw(true);
		m_hero->CalculateBounds();
		if (SpriteSystem::SpriteLibrary::LoadSheet(m_assets.c_str(), "cardSpritesheet"))   // missing from the files of an older version
		{
			static const char *const PICTURES[] = { "CardCastleBG_Sprite", "CardGardenBG_Sprite", "CardDungeonBG_Sprite", "CardTowerBG_Sprite" };
			m_background = new SpriteObj(PICTURES[rand() % 4]);
			m_background->ForceDraw(true);
		}
		m_coin = new SpriteObj("Coin_Sprite");
		m_coin->ForceDraw(true);
		m_coin->Scale(Vector2(1.5f, 1.5f));

		// The back (LoadBackCardStats)
		const Equipment::Totals totals = save.equipment.ComputeTotals();
		const float armour = player->TotalArmor();
		const std::string values[8] = {
			std::to_string((int) player->MaxHealth()), std::to_string(player->TotalDamage()),
			std::to_string((int) player->MaxMana()), std::to_string(player->TotalMagicDamage()),
			Number(armour) + "(" + std::to_string((int) (armour / (GameEV::ARMOR_DIVIDER + armour) * 100)) + "%)", std::to_string((int) lroundf(player->TotalCritChance() * 100)) + "%",
			std::to_string(totals.weight) + "/" + std::to_string(player->MaxWeight()), std::to_string((int) (player->TotalCriticalDamage() * 100)) + "%" };
		static const int LABELS[8] = { 1, 5, 2, 6, 3, 7, 4, 8 };
		m_stats.clear();
		for (int i = 0; i < 8; i++)
			m_stats.push_back({ Text::Loc::Get(("LOC_ID_PROFILE_CARD_SCREEN_" + std::to_string(LABELS[i])).c_str()), values[i] });

		m_equipment.clear();
		for (int c = 0; c < Equipment::CATEGORIES; c++)
			if (save.equipment.equipped[c] >= 0)
				m_equipment.push_back(Text::Loc::Format("LOC_ID_EQUIPMENT_BASE_FORMAT", Text::Loc::Get(LocIDs::EquipmentBaseType_ToStringID(save.equipment.equipped[c])),
					Text::Loc::Get(LocIDs::EquipmentCategoryType_ToStringID(c))));

		m_runes.clear();
		auto rune = [&](int type, float amount, bool always = false)
		{
			if (amount > 0 || always)
				m_runes.push_back(std::string(Text::Loc::Get(LocIDs::EquipmentAbilityType_ToStringID2(type))) + "  (" + RuneText(type, amount) + ")");
		};
		const bool ninja = cls == ClassType::Ninja || cls == ClassType::Ninja2;
		rune(EquipmentAbilityType::DoubleJump, (float) player->TotalDoubleJumps);
		rune(EquipmentAbilityType::Dash, (float) player->TotalAirDashes);
		rune(EquipmentAbilityType::Vampirism, (float) player->TotalVampBonus());
		rune(EquipmentAbilityType::Flight, player->TotalFlightTime);
		rune(EquipmentAbilityType::ManaGain, (float) player->ManaGain());
		rune(EquipmentAbilityType::DamageReturn, player->TotalDamageReturn() * 100);
		rune(EquipmentAbilityType::GoldGain, player->TotalGoldBonus() * 100);
		rune(EquipmentAbilityType::MovementSpeed, roundf((totals.secondary[EquipmentSecondaryDataType::MoveSpeed]   // TotalMovementSpeedPercent
			+ totals.runes[EquipmentAbilityType::MovementSpeed] * GameEV::RUNE_MOVEMENTSPEED_MOD + (ninja ? PlayerEV::NINJA_MOVESPEED_MOD : 0)
			+ (m_heir.HasTrait(TraitType::Hyperactive) ? GameEV::TRAIT_MOVESPEED_AMOUNT : 0)) * 100));
		rune(EquipmentAbilityType::RoomLevelUp, (float) (totals.runes[EquipmentAbilityType::RoomLevelUp] * GameEV::RUNE_CURSE_ROOM_LEVEL_GAIN));
		rune(EquipmentAbilityType::RoomLevelDown, totals.runes[EquipmentAbilityType::RoomLevelDown] * GameEV::RUNE_GRACE_ROOM_LEVEL_LOSS);
		if (save.HasArchitectFee) rune(EquipmentAbilityType::ArchitectFee, 0, true);
		if (save.TimesCastleBeaten > 0) rune(EquipmentAbilityType::NewGamePlusGoldBonus, GameEV::NEWGAMEPLUS_GOLDBOUNTY * 100 * save.TimesCastleBeaten);
	}

	void ProfileCardScreen::Update(uint32_t pressed, double dt)
	{
		if (!m_open) return;
		m_time += dt;
		if (m_exitTime < 0)
		{
			if (m_time > 0.4 && (pressed & (BTN_B | BTN_Y | BTN_START)))
			{
				m_exitTime = m_time;
				Audio::PlaySound("StatCard_Out");
			}
		}
		else if (m_time - m_exitTime > 0.6) Close();
	}

	void ProfileCardScreen::DrawFront(uint32_t *frame, int x, int y)
	{
		auto paper = [&](int px, int py, int w, int h)
		{
			gfx_fill(x + px - 2, y + py - 2, w + 4, h + 4, Shade(m_front, 85));
			gfx_fill(x + px - 1, y + py - 1, w + 2, h + 2, INK);
			gfx_fill(x + px, y + py, w, h, PAPER);
		};
		gfx_fill(x, y, TOP_W, H, Shade(m_front, 45));

		paper(10, 9, 380, 24);
		m_font.Draw(frame, m_name.c_str(), x + 18, y + 10, 0.4f, INK);
		m_font.Draw(frame, m_gold.c_str(), x + 380, y + 10, 0.4f, INK, Text::Align::Right);
		const float goldLeft = 380 - m_font.Width(m_gold.c_str()) * 0.4f;
		m_coin->Position(Vector2((x + goldLeft - 12 - 320) * 2, (y + 21 - 240) * 2));
		m_coin->Draw(&m_camera);

		// The picture: 378x280 at half its size, as large as in the castle
		paper(10, 42, 189, 140);
		if (m_background != nullptr)
		{
			m_background->Position(Vector2((float) (x + 10 - 320) * 2, (float) (y + 42 - 240) * 2));
			m_background->Draw(&m_camera);
		}
		else gfx_fill(x + 10, y + 42, 189, 140, 0xFF141E46u);
		// Draw: the feet 60 above the bottom of the picture, or in the air
		const float feet = m_inAir ? y + 42 + 82 : y + 42 + 104;
		m_hero->Position(Vector2((x + 10 + 72 - 320) * 2.0f, (feet - 240) * 2 - (m_hero->RelativeBounds().Y + m_hero->RelativeBounds().Height)));
		m_hero->Draw(&m_camera);
		PlayerObj::DrawFace(&m_camera, m_hero, m_heir);
		const struct { const std::string &text; uint32_t colour; int w; } BARS[] = { { m_health, 0xFF4CA82Cu, 62 }, { m_mana, 0xFF3C64D8u, 62 } };
		for (int i = 0; i < 2; i++)
		{
			gfx_fill(x + 14, y + 46 + 15 * i, BARS[i].w, 13, INK);
			gfx_fill(x + 15, y + 47 + 15 * i, BARS[i].w - 2, 11, BARS[i].colour);
			m_font.DrawOutlined(frame, BARS[i].text.c_str(), x + 14 + BARS[i].w / 2.0f, y + 44 + 15 * i, 0.28f, WHITE, INK, 1, Text::Align::Centre);
		}

		paper(10, 191, 189, 22);
		m_font.Draw(frame, m_class.c_str(), x + 16, y + 192, 0.34f, INK);

		paper(208, 42, 182, 171);
		float scale = 0.32f;   // smaller when two traits have much to say
		std::string text;
		for (; scale > 0.22f; scale -= 0.02f)
		{
			float w = 0, h = 0;
			text = m_font.Wrap(m_description, scale, 170);
			m_font.Measure(text.c_str(), w, h);
			if (h * scale <= 165) break;
		}
		m_font.Draw(frame, text.c_str(), x + 214, y + 45, scale, INK);

		std::string leave = Text::Loc::Get("LOC_ID_PROFILE_CARD_SCREEN_11_NEW");
		const size_t at = leave.find("[Input:2]");
		if (at != std::string::npos) leave.replace(at, 9, "B");
		m_font.DrawOutlined(frame, leave.c_str(), x + 390, y + 218, 0.3f, WHITE, INK, 1, Text::Align::Right);
	}

	void ProfileCardScreen::DrawBack(uint32_t *frame, int x, int y)
	{
		gfx_fill(x, y, BOTTOM_W, H, Shade(m_back, 45));
		gfx_fill(x + 6, y + 6, BOTTOM_W - 12, H - 12, Shade(m_back, 85));
		gfx_fill(x + 7, y + 7, BOTTOM_W - 14, H - 14, INK);
		gfx_fill(x + 8, y + 8, BOTTOM_W - 16, H - 16, PAPER);
		for (int i = 0; i < (int) m_stats.size(); i++)
		{
			const float tx = x + (i % 2 == 0 ? 92.0f : 246.0f), ty = y + 10 + 16.0f * (i / 2);
			float scale = 0.32f;
			const float w = m_font.Width(m_stats[i].first.c_str()) * scale, room = i % 2 == 0 ? 78 : 86;
			if (w > room) scale *= room / w;
			m_font.Draw(frame, m_stats[i].first.c_str(), tx, ty, scale, INK, Text::Align::Right);
			m_font.Draw(frame, m_stats[i].second.c_str(), tx + 8, ty, 0.32f, INK);
		}
		float ty = y + 78.0f;
		m_font.Draw(frame, (std::string(Text::Loc::Get("LOC_ID_PROFILE_CARD_SCREEN_9")) + ":").c_str(), x + 14, ty, 0.38f, INK);
		ty += 21;
		for (size_t i = 0; i < m_equipment.size(); i++)
		{
			float scale = 0.3f;
			const float w = m_font.Width(m_equipment[i].c_str()) * scale;
			if (w > 140) scale *= 140 / w;
			m_font.Draw(frame, m_equipment[i].c_str(), x + (i % 2 == 0 ? 22.0f : 166.0f), ty + 14.0f * (i / 2), scale, INK);
		}
		ty += 14.0f * ((m_equipment.size() + 1) / 2) + 4;
		m_font.Draw(frame, (std::string(Text::Loc::Get("LOC_ID_PROFILE_CARD_SCREEN_10")) + ":").c_str(), x + 14, ty, 0.38f, INK);
		ty += 21;
		float pitch = 16;
		if (!m_runes.empty()) pitch = fminf(16, (y + H - 11 - ty) / m_runes.size());
		for (const std::string &r : m_runes)
		{
			float scale = 0.3f * fminf(1, pitch / 14);
			const float w = m_font.Width(r.c_str()) * scale;
			if (w > 280) scale *= 280 / w;
			m_font.Draw(frame, r.c_str(), x + 22.0f, ty, scale, INK);
			ty += pitch;
		}
	}

	void ProfileCardScreen::Draw(uint32_t *frame)
	{
		if (!m_open) return;
		gfx_begin(frame);
		// Both sides rise from below, the back a little later, and leave the same way
		const float t = (float) m_time, leaving = m_exitTime < 0 ? 0 : (float) (m_time - m_exitTime);
		auto slide = [&](float delay) { return (int) lroundf(H * (m_exitTime < 0 ? 1 - BackOut((t - delay) / 0.4f) : BackIn((leaving - delay) / 0.4f))); };
		const int front = slide(0), back = slide(0.2f);
		gfx_dim(0, SCREEN_H, (int) (256 * (1 - 0.7f * (m_exitTime < 0 ? Clamp01(t / 0.2f) : 1 - Clamp01((leaving - 0.3f) / 0.2f)))));
		if (GFX_DUAL_SCREEN)
		{
			gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
			if (front < H) DrawFront(frame, 0, front);
			gfx_view(GFX_BOTTOM_VIEW);
			if (back < H) DrawBack(frame, 0, back);
			gfx_view(GFX_WORLD_VIEW);
		}
		else
		{
			if (front < H) DrawFront(frame, 120, front);
			if (back < H) DrawBack(frame, 160, 240 + back);
		}
	}
}
