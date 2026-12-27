#include "CheatScreen.h"

#include "MapScreen.h"
#include "ProceduralLevelScreen.h"
#include "../Cheats/Cheats.h"
#include "../GameObjects/Player/PlayerObj.h"
#include "../Lineage/Lineage.h"
#include "../Types/ClassType.h"
#include "../Types/PlayerPart.h"
#include "../Types/SpellType.h"
#include "../Types/TraitType.h"
#include "../../Audio/Audio.h"
#include "../../Text/Loc.h"
#include "../../Text/LocIDs.h"
#include "../../platform.h"

#include <algorithm>

namespace RogueCastle
{
	namespace
	{
		const uint32_t WHITE = 0xFFFFFFFFu, BLACK = 0xFF000000u, GOLD = 0xFFF0C850u, GREY = 0xFFB4AAB4u;
		const int ROWS = 8, ROW = 21;   // the rows shown, their height
		const int GOLD_STEP = 10000, GOLD_MAX = 9999999;
		const int DAMAGES[] = { 1, 2, 5, 10, 100 };

		const struct { const char *name, *hint; } ENTRIES[] = {
			{ "God mode", "Nothing hurts you. Off when the game closes." },
			{ "Infinite mana", "Off when the game closes." },
			{ "Infinite jumps", "Jump again in the air. Off when the game closes." },
			{ "Damage", "Your hits are multiplied. Off when the game closes." },
			{ "FPS counter", "Detailed: longest frame, CPU and GPU times." },
			{ "Heal", "Full health and mana." },
			{ "Kill the room", "Every enemy in this room, bosses too." },
			{ "Gold", "A: +10000. Saved." },
			{ "Spell", "Saved." },
			{ "Class", "Saved." },
			{ "Trait 1", "Some change the castle only from the next one. Saved." },
			{ "Trait 2", "Some change the castle only from the next one. Saved." },
			{ "Reveal the map", "All rooms, teleporters too. Saved." },
			{ "All gear and runes", "Bought already: equip them at the shops. Saved." },
			{ "Max out the manor", "Every skill, class and shop. Saved." },
		};

		int Wrap(int value, int step, int count) { return (value + step + count) % count; }

		// The spells a hero can carry (the dragon's are his alone)
		int NextSpell(int spell, int step)
		{
			do spell = Wrap(spell, step, SpellType::Total);
			while (spell == SpellType::None || spell == SpellType::DragonFire || spell == SpellType::DragonFireNeo);
			return spell;
		}
	}

	void CheatScreen::Open()
	{
		m_message.clear();
		m_changed = false;
		m_repeat = 0;
		Audio::PlaySound("Option_Menu_Select");
	}

	bool CheatScreen::Update(uint32_t buttons, uint32_t pressed, double dt, Context &c)
	{
		if (pressed & (BTN_B | BTN_START | BTN_X))
		{
			Audio::PlaySound("Options_Menu_Deselect");
			return false;
		}
		// Up and Down go on while they are held
		const uint32_t held = buttons & (uint32_t) (BTN_UP | BTN_DOWN);
		uint32_t move = pressed & (BTN_UP | BTN_DOWN);
		if (move) m_repeat = 0.35;
		else if (held && (m_repeat -= dt) <= 0) { move = held; m_repeat = 0.1; }
		if (move)
		{
			m_selected = Wrap(m_selected, (move & BTN_UP) ? -1 : 1, COUNT);
			m_first = std::min(std::max(m_first, m_selected - ROWS + 1), m_selected);
			m_message.clear();
			Audio::PlaySound("Option_Menu_Nav");
		}
		if (pressed & (BTN_LEFT | BTN_RIGHT))
		{
			// Left and Right only change values: they never run an action
			std::string value;
			if (m_selected != MONEY && Value(m_selected, c.save, value)) Run(c, (pressed & BTN_LEFT) ? -1 : 1);
		}
		else if (pressed & BTN_A) Run(c, 1);
		return true;
	}

	void CheatScreen::Run(Context &c, int step)
	{
		PlayerObj *player = c.level != nullptr ? c.level->Player() : nullptr;
		if (player == nullptr) return;
		if (c.rematch && m_selected >= MONEY)   // the save holds the preset hero for now
		{
			m_message = Text::Loc::Own("Not during a rematch.");
			Audio::PlaySound("Error_Spell");
			return;
		}
		if (m_selected >= MONEY && !c.backup())
		{
			m_message = Text::Loc::Own("The save could not be copied: nothing changed.");
			Audio::PlaySound("Error_Spell");
			return;
		}
		m_message = Text::Loc::Own("Done.");
		Lineage::Heir &hero = c.save.hero;
		switch (m_selected)
		{
		case GOD: Cheats::GodMode = !Cheats::GodMode; m_message.clear(); break;
		case MANA: Cheats::InfiniteMana = !Cheats::InfiniteMana; m_message.clear(); break;
		case JUMPS: Cheats::InfiniteJumps = !Cheats::InfiniteJumps; m_message.clear(); break;
		case DAMAGE:
		{
			const int n = sizeof(DAMAGES) / sizeof(DAMAGES[0]);
			int i = 0;
			while (i < n - 1 && DAMAGES[i] != Cheats::DamageMultiplier) i++;
			Cheats::DamageMultiplier = DAMAGES[Wrap(i, step, n)];
			m_message.clear();
			break;
		}
		case FPS: Cheats::FpsCounter = Wrap(Cheats::FpsCounter, step, 3); m_message.clear(); break;
		case HEAL:
			player->CurrentHealth = player->MaxHealth();
			player->CurrentMana = player->MaxMana();
			break;
		case KILL: c.level->DamageAllEnemies(1000000); break;
		case MONEY: c.save.Gold = std::min(c.save.Gold + GOLD_STEP, GOLD_MAX); break;
		case SPELL: hero.spell = (uint8_t) NextSpell(hero.spell, step); m_message.clear(); break;
		case CLASS:
		{
			// What the old class leaves behind
			if (hero.classType == ClassType::Assassin2 && player->ForceInvincible) player->DisableAssassinAbility();
			c.save.LichHealth = c.save.LichMana = 0;
			c.save.LichHealthMod = 1;
			hero.classType = (uint8_t) Wrap(hero.classType, step, ClassType::Traitor + 1);
			// RandomizePortrait: these two have their own helm
			if (hero.classType == ClassType::Traitor) hero.headPiece = PlayerPart::IntroHelm;
			else if (hero.classType == ClassType::Dragon) hero.headPiece = PlayerPart::DragonHelm;
			else if (hero.headPiece > PlayerPart::NumHeadPieces) hero.headPiece = 1;
			// A spell the class can have
			const std::vector<uint8_t> spells = Lineage::Generator::GetSpellList(hero.classType);
			if (!spells.empty() && std::find(spells.begin(), spells.end(), hero.spell) == spells.end())
				hero.spell = spells[0];
			m_message.clear();
			break;
		}
		case TRAIT1:
		case TRAIT2:
		{
			uint8_t &trait = m_selected == TRAIT1 ? hero.trait1 : hero.trait2;
			const uint8_t other = m_selected == TRAIT1 ? hero.trait2 : hero.trait1;
			// Never the same twice, nor two that contradict each other
			do trait = (uint8_t) Wrap(trait >= TraitType::Total ? 0 : trait, step, TraitType::Total);
			while (trait != TraitType::None && (trait == other || Lineage::Generator::TraitConflict(trait, other)));
			m_message.clear();
			break;
		}
		case MAP: c.map.SetVisited(std::vector<uint8_t>(c.map.VisitedSize(), 1)); break;
		case GEAR:
			for (int category = 0; category < Equipment::CATEGORIES; category++)
			{
				for (int i = 0; i < Equipment::BASE_TYPES; i++)
					if (Equipment::EquipmentSystem::Item(category, i) != nullptr)
						c.save.equipment.blueprint[category][i] = EquipmentState::Purchased;
				for (int i = 0; i < Equipment::ABILITIES; i++)
					c.save.equipment.rune[category][i] = EquipmentState::Purchased;
			}
			break;
		case MANOR:
			c.save.skills.playerLevel = 0;
			for (int i = 0; i < Skills::SKILL_COUNT; i++)
			{
				c.save.skills.levels[i] = (uint8_t) Skills::SKILLS[i].maxLevel;
				c.save.skills.visible[i] = 1;
				c.save.skills.playerLevel += Skills::SKILLS[i].maxLevel;
			}
			break;
		}
		if (m_selected >= MONEY) m_changed = true;
		if (m_selected >= SPELL) c.refresh();
		if (m_selected == MANOR)
		{
			player->CurrentHealth = player->MaxHealth();
			player->CurrentMana = player->MaxMana();
		}
		Audio::PlaySound("frame_swap");
	}

	// The value on the right of a row; false for the plain actions
	bool CheatScreen::Value(int entry, const Save::GameState &save, std::string &text) const
	{
		const Lineage::Heir &hero = save.hero;
		auto name = [](const char *id) { return std::string(id != nullptr && id[0] != 0 ? Text::Loc::Get(id) : "-"); };
		switch (entry)
		{
		case GOD: text = Cheats::GodMode ? Text::Loc::Own("ON") : Text::Loc::Own("off"); return true;
		case MANA: text = Cheats::InfiniteMana ? Text::Loc::Own("ON") : Text::Loc::Own("off"); return true;
		case JUMPS: text = Cheats::InfiniteJumps ? Text::Loc::Own("ON") : Text::Loc::Own("off"); return true;
		case DAMAGE: text = "x" + std::to_string(Cheats::DamageMultiplier); return true;
		case FPS: text = Cheats::FpsCounter == 0 ? Text::Loc::Own("off") : Cheats::FpsCounter == 1 ? "FPS" : Text::Loc::Own("detailed"); return true;
		case MONEY: text = std::to_string(save.Gold); return true;
		case SPELL: text = name(LocIDs::SpellType_ToStringID(hero.spell)); return true;
		case CLASS: text = name(LocIDs::ClassType_ToStringID(hero.classType, hero.isFemale)); return true;
		case TRAIT1: text = hero.trait1 == 0 ? "-" : name(LocIDs::TraitType_ToStringID(hero.trait1)); return true;
		case TRAIT2: text = hero.trait2 == 0 ? "-" : name(LocIDs::TraitType_ToStringID(hero.trait2)); return true;
		default: return false;
		}
	}

	void CheatScreen::Draw(uint32_t *frame, const Save::GameState &save)
	{
		gfx_begin(frame);
		gfx_dim(0, SCREEN_H, 90);
		// The 3DS: the top screen's own 400x240 pixels; elsewhere the middle
		// of the play area
		gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
		const int ox = GFX_DUAL_SCREEN ? 0 : (SCREEN_W - 400) / 2, oy = GFX_DUAL_SCREEN ? 0 : (SCREEN_H - 240) / 2;
		gfx_fill(ox + 16, oy + 4, 368, 232, GOLD);
		gfx_fill(ox + 17, oy + 5, 366, 230, 0xFF1C1420u);
		m_font.DrawOutlined(frame, Text::Loc::Own("Cheats"), ox + 200, oy + 5, 0.45f, GOLD, BLACK, 1, Text::Align::Centre);
		for (int row = 0; row < ROWS && m_first + row < COUNT; row++)
		{
			const int i = m_first + row, y = oy + 30 + ROW * row;
			const bool selected = i == m_selected;
			const uint32_t colour = selected ? GOLD : WHITE;
			if (selected) gfx_fill(ox + 24, y, 344, ROW - 1, 0xFF5A4630u);
			m_font.DrawOutlined(frame, Text::Loc::Own(ENTRIES[i].name), ox + 32, (float) y, 0.36f, colour, BLACK, 1);
			std::string value;
			if (Value(i, save, value))
				m_font.DrawOutlined(frame, value.c_str(), ox + 360, (float) y, 0.36f, colour, BLACK, 1, Text::Align::Right);
		}
		// Where the list is
		const int height = ROWS * ROW - 1;
		gfx_fill(ox + 373, oy + 30, 4, height, 0xFF3A3040u);
		gfx_fill(ox + 373, oy + 30 + height * m_first / COUNT, 4, height * ROWS / COUNT, GREY);
		m_font.DrawOutlined(frame, m_message.empty() ? Text::Loc::Own(ENTRIES[m_selected].hint) : m_message.c_str(), ox + 200, oy + 199, 0.28f,
			m_message.empty() ? WHITE : GOLD, BLACK, 1, Text::Align::Centre);
		m_font.DrawOutlined(frame, Text::Loc::Own("A: use    Left/Right: change    B: back"), ox + 200, oy + 215, 0.28f, GREY, BLACK, 1, Text::Align::Centre);
		gfx_view(GFX_WORLD_VIEW);
	}
}
