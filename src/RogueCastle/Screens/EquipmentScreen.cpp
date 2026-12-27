#include "EquipmentScreen.h"

#include "../../Audio/Audio.h"
#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Text/Loc.h"
#include "../../platform.h"

#include <cstdio>
#include <algorithm>
#include <cstring>
#include <string>

using namespace DS2DEngine;

namespace RogueCastle
{
	namespace
	{
		const uint32_t GOLD = 0xFFF0C850u, WHITE = 0xFFFFFFFFu, GREY = 0xFFB4AAB4u, BLACK = 0xFF000000u;
		const uint32_t RED = 0xFFE04040u, GREEN = 0xFF60D060u;
		const int COLUMNS = 5;
		const float GRID_X = 230, GRID_Y = 210, SPACING = 130; // 1320x720 game coordinates
		const int PANEL_X = 392;
		// The 3DS's bottom screen: the categories over the items, twice the
		// size they have on the top one
		const int TAB_X = 30, TAB_W = 52, TAB_H = 42, CELL = 62, CELL_X = 36, CELL_Y = 77;

		// EquipmentCategoryType.ToStringEN (sprite names)
		const char *const CATEGORY_EN[] = { "Sword", "Helm", "Chest", "Limbs", "Cape" };

		Color ToColor(uint32_t argb)
		{
			return Color((argb >> 16) & 255, (argb >> 8) & 255, argb & 255, argb >> 24);
		}

		GameObj *MakeIcon(const std::string &name)
		{
			if (SpriteSystem::SpriteLibrary::ContainsCharacter(name)) return new ObjContainer(name);
			return new SpriteObj(name);
		}

		std::string WithButtons(std::string s)
		{
			static const char *const tags[][2] = { { "[Input:0]", GFX_DUAL_SCREEN ? "A" : "B" }, { "[Input:2]", GFX_DUAL_SCREEN ? "B" : "START" } };
			for (const auto &t : tags)
			{
				size_t p = s.find(t[0]);
				if (p != std::string::npos) s.replace(p, strlen(t[0]), t[1]);
			}
			return s;
		}

		Vector2 GridPos(int index)
		{
			return Vector2(GRID_X + SPACING * (float) (index % COLUMNS), GRID_Y + SPACING * (float) (index / COLUMNS));
		}

		float SX(float x) { return x * 0.5f - 10.0f; }
		float SY(float y) { return y * 0.5f + 60.0f; }
	}

	EquipmentScreen::EquipmentScreen(Mode mode) : m_mode(mode)
	{
		m_camera.Position(Vector2(660, 360));
		m_camera.Zoom(0.5f);
	}

	EquipmentScreen::~EquipmentScreen()
	{
		ClearIcons();
		delete m_selection;
		delete m_equipped;
		delete m_new;
		delete m_plate;
		delete m_coin;
		delete m_big;
		for (GameObj *t : m_tabs) delete t;
	}

	bool EquipmentScreen::LoadContent(const char *assetsDir)
	{
		bool ok = true;
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("BlacksmithUI_SelectionIcon_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "blacksmithUISpritesheet") && ok;
		ok = m_font.Load(assetsDir, "Junicode") && ok;
		ok = m_titleFont.Load(assetsDir, "JunicodeLarge") && ok;
		if (m_selection == nullptr)
		{
			m_selection = new SpriteObj("BlacksmithUI_SelectionIcon_Sprite");
			m_selection->PlayAnimation(true);
			m_equipped = new SpriteObj("BlacksmithUI_EquippedIcon_Sprite");
			m_new = new SpriteObj("BlacksmithUI_NewIcon_Sprite");
			m_plate = new SpriteObj("BlacksmithUI_BG_Sprite");
			m_plate->Scale(Vector2(0.5f, 0.5f));
			m_coin = new SpriteObj("BlacksmithUI_Coin_Sprite");
			m_coin->Scale(Vector2(0.5f, 0.5f));
			for (int c = 0; c < Equipment::CATEGORIES; c++)
			{
				m_tabs[c] = new SpriteObj(std::string("BlacksmithUI_") + CATEGORY_EN[c] + "CategoryIcon_Sprite");
				m_tabs[c]->Scale(Vector2(0.5f, 0.5f));
			}
			m_pixels.Position(Vector2(SCREEN_W / 2, SCREEN_H / 2));   // world = pixels
			m_pixels.Zoom(1);
		}
		return ok;
	}

	int EquipmentScreen::ItemCount() const
	{
		return m_mode == Mode::Blacksmith ? Equipment::BASE_TYPES : Equipment::ABILITIES;
	}

	uint8_t EquipmentScreen::State(int c, int i) const
	{
		return m_mode == Mode::Blacksmith ? m_state->equipment.blueprint[c][i] : m_state->equipment.rune[c][i];
	}

	int EquipmentScreen::Equipped(int c) const
	{
		return m_mode == Mode::Blacksmith ? m_state->equipment.equipped[c] : m_state->equipment.equippedRune[c];
	}

	void EquipmentScreen::ClearIcons()
	{
		for (GameObj *o : m_icons) delete o;
		m_icons.clear();
	}

	// The picture of an item, as it is now
	// Game.ChangeBitmapLanguage, when the sheet of that language is there
	static std::string NewSprite()
	{
		const std::string name = Text::Loc::Sprite("BlacksmithUI_NewIcon_Sprite");
		return SpriteSystem::SpriteLibrary::ContainsSprite(name.c_str()) ? name : "BlacksmithUI_NewIcon_Sprite";
	}

	GameObj *EquipmentScreen::NewIcon(int i) const
	{
		uint8_t state = State(m_category, i);
		GameObj *icon;
		if (state == EquipmentState::NotFound)
			icon = MakeIcon(m_mode == Mode::Blacksmith ? "BlacksmithUI_QuestionMarkIcon_Character" : "BlacksmithUI_QuestionMarkIcon_Sprite");
		else if (m_mode == Mode::Enchantress)
			icon = MakeIcon(LocIDs::EquipmentAbilityType_Icon(i));
		else
		{
			ObjContainer *c = new ObjContainer(std::string("BlacksmithUI_") + CATEGORY_EN[m_category] + std::to_string(i % 5 + 1) + "Icon_Character");
			icon = c;
			const Equipment::ItemData *item = Equipment::EquipmentSystem::Item(m_category, i);
			if (c != nullptr && item != nullptr)
			{
				// Not bought: faded; bought: the piece's colours
				for (int j = 1; j < c->NumChildren(); j++)
					if (c->GetChildAt(j)) c->GetChildAt(j)->Opacity(state > EquipmentState::FoundAndSeen ? 1.0f : GFX_DUAL_SCREEN ? 0.45f : 0.2f);
				if (state > EquipmentState::FoundAndSeen)
				{
					int colourIndex = m_category == EquipmentCategoryType::Sword ? 2 : 1;
					if (c->GetChildAt(colourIndex)) c->GetChildAt(colourIndex)->TextureColor(ToColor(item->firstColour));
					if (m_category != EquipmentCategoryType::Cape && c->GetChildAt(colourIndex + 1))
						c->GetChildAt(colourIndex + 1)->TextureColor(ToColor(item->secondColour));
				}
			}
		}
		return icon;
	}

	// BlacksmithScreen / EnchantressScreen.UpdateIconStates
	void EquipmentScreen::BuildIcons()
	{
		ClearIcons();
		for (int i = 0; i < ItemCount(); i++)
		{
			GameObj *icon = NewIcon(i);
			icon->Position(GridPos(i));
			m_icons.push_back(icon);
		}
	}

	void EquipmentScreen::Open(Save::GameState &state, int maxWeight)
	{
		m_state = &state;
		m_maxWeight = maxWeight;
		m_category = 0;
		BuildIcons();
		Select(0);
	}

	void EquipmentScreen::Select(int index)
	{
		m_index = index;
		m_heavy = false;
		m_selection->Position(GridPos(index));
		delete m_big;
		m_big = NewIcon(index);
		// Seeing a new item clears its "new" mark
		uint8_t &state = m_mode == Mode::Blacksmith ? m_state->equipment.blueprint[m_category][index] : m_state->equipment.rune[m_category][index];
		if (state == EquipmentState::FoundButNotSeen) state = EquipmentState::FoundAndSeen;
	}

	void EquipmentScreen::Confirm()
	{
		Equipment::EquipmentSystem &eq = m_state->equipment;
		bool ok = false;
		uint8_t state = State(m_category, m_index);
		if (m_mode == Mode::Blacksmith)
		{
			if (state == EquipmentState::FoundAndSeen || state == EquipmentState::FoundButNotSeen)
			{
				/* BlacksmithScreen.cs line 638: buying falls through to equipping */
				ok = eq.BuyBlueprint(m_category, m_index, m_state->Gold);
				if (ok && !eq.Equip(m_category, m_index, m_maxWeight)) m_heavy = true;
			}
			else if (state == EquipmentState::Purchased)
			{
				ok = eq.Equip(m_category, m_index, m_maxWeight);
				m_heavy = !ok;
			}
		}
		else
		{
			if (state == EquipmentState::FoundAndSeen || state == EquipmentState::FoundButNotSeen)
			{
				ok = eq.BuyRune(m_category, m_index, m_state->Gold);
				if (ok) eq.EquipRune(m_category, m_index);   // EnchantressScreen.cs line 563
			}
			else if (state == EquipmentState::Purchased)
				ok = eq.EquipRune(m_category, m_index);
		}
		if (ok)
		{
			BuildIcons();
			delete m_big;
			m_big = NewIcon(m_index);
			if (state != EquipmentState::Purchased) Audio::PlaySound("ShopMenuUnlock");
			else if (Equipped(m_category) == m_index) Audio::PlaySound("ShopBSEquip");
			else Audio::PlaySound("ShopMenuConfirm");
		}
		else
		{
			m_flash = 0.6;
			Audio::PlaySound("ShopMenuUnlockFail");
		}
	}

	bool EquipmentScreen::Update(uint32_t buttons, uint32_t pressed, double elapsedSeconds)
	{
		(void) buttons;
		m_camera.ElapsedTotalSeconds(elapsedSeconds);
		m_pixels.ElapsedTotalSeconds(elapsedSeconds);
		if (m_flash > 0) m_flash -= elapsedSeconds;
		if (m_state == nullptr) return false;
		int n = ItemCount();
		int category = m_category;
		const int before = m_index;
		if (pressed & BTN_L1) category = (m_category + Equipment::CATEGORIES - 1) % Equipment::CATEGORIES;
		if (pressed & BTN_R1) category = (m_category + 1) % Equipment::CATEGORIES;
		if ((pressed & BTN_UP) && m_index < COLUMNS) category = (m_category + Equipment::CATEGORIES - 1) % Equipment::CATEGORIES;
		else if (pressed & BTN_UP) Select(m_index - COLUMNS);
		if ((pressed & BTN_DOWN) && m_index + COLUMNS < n) Select(m_index + COLUMNS);
		if ((pressed & BTN_LEFT) && m_index % COLUMNS > 0) Select(m_index - 1);
		if ((pressed & BTN_RIGHT) && m_index % COLUMNS < COLUMNS - 1 && m_index + 1 < n) Select(m_index + 1);
#ifdef __3DS__
		// A touch picks a category or an item; on the selected item it confirms
		int tx, ty;
		if (plat_touch(&tx, &ty))
		{
			if (ty < TAB_H)
			{
				const int c = (tx - TAB_X) / TAB_W;
				if (tx >= TAB_X && c < Equipment::CATEGORIES) category = c;
			}
			else
			{
				const int c = (tx - (CELL_X - CELL / 2)) / CELL, r = (ty - (CELL_Y - CELL / 2)) / CELL, i = r * COLUMNS + c;
				if (tx >= CELL_X - CELL / 2 && ty >= CELL_Y - CELL / 2 && c < COLUMNS && i < n)
				{
					if (i == m_index) Confirm();
					else Select(i);
				}
			}
		}
#endif
		if (m_index != before) Audio::PlaySound("ShopBSMenuMove");
		if (category != m_category) Audio::PlaySound("ShopMenuMove");
		if (category != m_category)
		{
			m_category = category;
			BuildIcons();
			Select(m_index < n ? m_index : 0);
		}
		if (pressed & (GFX_DUAL_SCREEN ? (uint32_t) BTN_A : (uint32_t) (BTN_B | BTN_A))) Confirm();
		const bool leave = (pressed & (GFX_DUAL_SCREEN ? (uint32_t) (BTN_START | BTN_B) : (uint32_t) BTN_START)) != 0;
		if (leave) Audio::PlaySound("ShopMenuCancel");
		return leave;
	}

	void EquipmentScreen::Draw(uint32_t *frame)
	{
		gfx_begin(frame);
		if (GFX_DUAL_SCREEN)
		{
			if (m_state != nullptr)
			{
				DrawTop(frame);
				DrawBottom(frame);
				gfx_view(GFX_WORLD_VIEW);
			}
			return;
		}
		gfx_clear(m_mode == Mode::Blacksmith ? 0xFF2A1E18u : 0xFF20183Au);
		if (m_state == nullptr) return;
		char buf[160];
		const float s = 0.3f;

		// Category list
		for (int c = 0; c < Equipment::CATEGORIES; c++)
		{
			const char *name = Text::Loc::Get(LocIDs::EquipmentCategoryType_ToStringID(c));
			bool selected = c == m_category;
			if (selected) gfx_fill(4, 86 + c * 30, 92, 26, 0xFF5A4630u);
			m_font.DrawOutlined(frame, name, 10, 90 + c * 30, 0.32f, selected ? GOLD : GREY, BLACK, 1);
		}

		// Item grid
		for (int i = 0; i < (int) m_icons.size(); i++)
		{
			m_icons[i]->Draw(&m_camera);
			uint8_t state = State(m_category, i);
			if (Equipped(m_category) == i)
			{
				m_equipped->Position(GridPos(i) + Vector2(30, 30));
				m_equipped->Draw(&m_camera);
			}
			else if (state == EquipmentState::FoundButNotSeen)
			{
				m_new->ChangeSprite(NewSprite().c_str());
				m_new->Position(GridPos(i) + Vector2(30, -30));
				m_new->Draw(&m_camera);
			}
		}
		m_selection->Draw(&m_camera);

		// Title and gold
		const char *title = Text::Loc::Get(m_mode == Mode::Blacksmith ? "LOC_ID_TEXT_1" : "LOC_ID_TEXT_7");
		m_titleFont.DrawOutlined(frame, title, 10, 8, 0.32f, GOLD, BLACK, 1);
		snprintf(buf, sizeof(buf), "%d", m_state->Gold);
		m_titleFont.DrawOutlined(frame, buf, SCREEN_W - 8, 8, 0.3f, GOLD, BLACK, 1, Text::Align::Right);

		// Details panel
		const int PANEL_X = ::RogueCastle::PANEL_X, PANEL_Y = 50;
		const int PANEL_RIGHT = SCREEN_W, PANEL_BOTTOM = SCREEN_H;
		gfx_fill(PANEL_X - 4, PANEL_Y, PANEL_RIGHT - PANEL_X, PANEL_BOTTOM - PANEL_Y, 0xE0100C10u);
		gfx_fill(PANEL_X - 4, PANEL_Y, 2, PANEL_BOTTOM - PANEL_Y, GOLD);
		const float w = (float) (PANEL_RIGHT - PANEL_X - 8);
		float y = PANEL_Y + 8;
		auto line = [&](const std::string &text, uint32_t colour, float scale)
		{
			std::string wrapped = m_font.Wrap(text, scale, w);
			m_font.DrawOutlined(frame, wrapped.c_str(), PANEL_X, y, scale, colour, BLACK, 1);
			int lines = 1;
			for (char c : wrapped) lines += c == '\n';
			y += m_font.LineSpacing() * scale * lines + 2;
		};
		uint8_t state = State(m_category, m_index);
		const bool blacksmith = m_mode == Mode::Blacksmith;
		if (state == EquipmentState::NotFound)
		{
			line(Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_13" : "LOC_ID_ENCHANTRESS_SCREEN_10"), GREY, 0.34f);
		}
		else if (blacksmith)
		{
			const Equipment::ItemData *item = Equipment::EquipmentSystem::Item(m_category, m_index);
			std::string name = Text::Loc::Format("LOC_ID_EQUIPMENT_BASE_FORMAT", Text::Loc::Get(LocIDs::EquipmentBaseType_ToStringID(m_index)),
				Text::Loc::Get(LocIDs::EquipmentCategoryType_ToStringID(m_category)));
			line(name, GOLD, 0.36f);
			// Stats against what is worn now (BlacksmithScreen.UpdateTextInfo)
			int worn = m_state->equipment.equipped[m_category];
			const Equipment::ItemData *cur = worn >= 0 ? Equipment::EquipmentSystem::Item(m_category, worn) : nullptr;
			const struct { const char *id; int value, current; } stats[] = {
				{ "LOC_ID_BLACKSMITH_SCREEN_1", item->bonusHealth, cur ? cur->bonusHealth : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_2", item->bonusMana, cur ? cur->bonusMana : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_3", item->bonusDamage, cur ? cur->bonusDamage : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_4", item->bonusMagic, cur ? cur->bonusMagic : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_5", item->bonusArmor, cur ? cur->bonusArmor : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_6", item->weight, cur ? cur->weight : 0 } };
			for (const auto &st : stats)
			{
				if (st.value == 0 && st.current == 0) continue;
				int diff = worn == m_index ? 0 : st.value - st.current;
				snprintf(buf, sizeof(buf), "%s%s%d", Text::Loc::Get(st.id), Text::Loc::Own(" : "), st.value);
				std::string text = buf;
				if (diff != 0)
				{
					snprintf(buf, sizeof(buf), "  (%+d)", diff);
					text += buf;
				}
				bool weightLine = strcmp(st.id, "LOC_ID_BLACKSMITH_SCREEN_6") == 0;
				line(text, diff == 0 ? WHITE : ((diff > 0) != weightLine ? GREEN : RED), s);
			}
			if (item->numSecondary > 0)
			{
				line(Text::Loc::Get("LOC_ID_BLACKSMITH_SCREEN_7"), GOLD, s);
				for (int k = 0; k < item->numSecondary; k++)
				{
					const Equipment::SecondaryAttribute &a = item->secondary[k];
					if (a.amount < 1) snprintf(buf, sizeof(buf), "+%d%% ", (int) (a.amount * 100 + 0.5f));
					else snprintf(buf, sizeof(buf), "+%g ", a.amount);
					line(std::string(buf) + Text::Loc::Get(LocIDs::EquipmentSecondaryDataType_ToStringID(a.type)), WHITE, s);
				}
			}
			snprintf(buf, sizeof(buf), "%s%s%d/%d", Text::Loc::Get("LOC_ID_BLACKSMITH_SCREEN_6"), Text::Loc::Own(" : "),
				m_state->equipment.CurrentWeight(), m_maxWeight);
			y += 4;
			line(buf, m_heavy ? RED : GREY, s);
			if (state < EquipmentState::Purchased)
			{
				std::string cost = Text::Loc::Format("LOC_ID_BLACKSMITH_SCREEN_16_NEW", std::to_string(item->cost));
				line(cost, (m_state->Gold >= item->cost && !(m_flash > 0)) ? GOLD : RED, 0.34f);
			}
		}
		else
		{
			std::string name = Text::Loc::Format("LOC_ID_RUNE_BASE_FORMAT", Text::Loc::Get(LocIDs::EquipmentAbilityType_ToStringID(m_index)),
				Text::Loc::Get("LOC_ID_ENCHANTRESS_SCREEN_13"));
			line(name, GOLD, 0.36f);
			line(Text::Loc::Get(LocIDs::EquipmentAbilityType_DescriptionID(m_index)), WHITE, s);
			if (state < EquipmentState::Purchased)
			{
				int cost = m_state->equipment.RuneCost(m_category, m_index);
				line(Text::Loc::Format("LOC_ID_ENCHANTRESS_SCREEN_12_NEW", std::to_string(cost)),
					(m_state->Gold >= cost && !(m_flash > 0)) ? GOLD : RED, 0.34f);
			}
		}

		// Hints
		std::string confirm = WithButtons(Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_8_NEW" : "LOC_ID_ENCHANTRESS_SCREEN_6_NEW"));
		std::string leave = WithButtons(Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_9_NEW" : "LOC_ID_ENCHANTRESS_SCREEN_7_NEW"));
		m_font.DrawOutlined(frame, (confirm + "   " + Text::Loc::Get(Text::Loc::Port::CategoryHelp)).c_str(), 10, PANEL_BOTTOM - 44, 0.28f, GREY, BLACK, 1);
		m_font.DrawOutlined(frame, leave.c_str(), 10, PANEL_BOTTOM - 24, 0.28f, GREY, BLACK, 1);
		(void) SX;
		(void) SY;
	}

	float EquipmentScreen::Width(const std::string &text) const
	{
		float w = 0, h = 0;
		m_font.Measure(text.c_str(), w, h);
		return w;
	}

	// One line, made smaller when a language needs more room
	void EquipmentScreen::Line(uint32_t *frame, const std::string &text, float x, float y, float scale, float room, uint32_t colour, Text::Align align) const
	{
		const float w = Width(text) * scale, fitted = w > room ? scale * room / w : scale;
		m_font.DrawOutlined(frame, text.c_str(), x, y + m_font.LineSpacing() * (scale - fitted) / 2, fitted, colour, BLACK, 1, align);
	}

	// The 3DS's top screen: BlacksmithScreen's plate, 400x240. On the stone
	// what the item is and costs, on the parchment what it changes.
	void EquipmentScreen::DrawTop(uint32_t *frame)
	{
		const bool blacksmith = m_mode == Mode::Blacksmith;
		const uint8_t state = State(m_category, m_index);
		const bool found = state != EquipmentState::NotFound, bought = state >= EquipmentState::Purchased;
		const bool blink = m_flash > 0 && (int) (m_flash * 10) % 2 == 0;
		const float left = 30, right = 243, room = right - left;
		char buf[96];
		gfx_view(GFX_TOP_SCREEN, 1, 0, 0);
		gfx_clear(blacksmith ? 0xFF1A1210u : 0xFF16102Au);
		m_plate->Position(Vector2(200, 121));
		m_plate->Draw(&m_pixels);

		// Who sells, and the money
		snprintf(buf, sizeof(buf), "%d", m_state->Gold);
		const float money = Width(buf) * 0.42f;
		Line(frame, Text::Loc::Get(blacksmith ? "LOC_ID_TEXT_1" : "LOC_ID_TEXT_7"), left, 24, 0.46f, room - money - 28, GOLD);
		Line(frame, buf, right, 25, 0.42f, 90, WHITE, Text::Align::Right);
		m_coin->Position(Vector2(right - money - 11, 36));
		m_coin->Draw(&m_pixels);

		// The item, its name, its price
		m_big->Position(Vector2(61, 90));
		m_big->Draw(&m_pixels);
		std::string name;
		if (!found) name = Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_13" : "LOC_ID_ENCHANTRESS_SCREEN_10");
		else if (blacksmith)
			name = Text::Loc::Format("LOC_ID_EQUIPMENT_BASE_FORMAT", Text::Loc::Get(LocIDs::EquipmentBaseType_ToStringID(m_index)),
				Text::Loc::Get(LocIDs::EquipmentCategoryType_ToStringID(m_category)));
		else
			name = Text::Loc::Format("LOC_ID_RUNE_BASE_FORMAT", Text::Loc::Get(LocIDs::EquipmentAbilityType_ToStringID(m_index)),
				Text::Loc::Get("LOC_ID_ENCHANTRESS_SCREEN_13"));
		// Long names: smaller, then on two lines, always above the price
		const float nameScale = std::max(0.32f, std::min(0.42f, (right - 98) / std::max(1.0f, m_font.Width(name.c_str()))));
		name = m_font.Wrap(name, nameScale, right - 98 + 1);
		m_font.DrawOutlined(frame, name.c_str(), 98, 58, nameScale, found ? GOLD : GREY, BLACK, 1);
		const Equipment::ItemData *item = blacksmith && found ? Equipment::EquipmentSystem::Item(m_category, m_index) : nullptr;
		if (found && !bought)
		{
			const int cost = blacksmith ? (item != nullptr ? item->cost : 0) : m_state->equipment.RuneCost(m_category, m_index);
			snprintf(buf, sizeof(buf), "%d", cost);
			m_coin->Position(Vector2(105, 113));
			m_coin->Draw(&m_pixels);
			Line(frame, buf, 117, 101, 0.44f, right - 117, m_state->Gold >= cost && !blink ? WHITE : RED);
		}
		else if (Equipped(m_category) == m_index)
		{
			m_equipped->Position(Vector2(98, 105));
			m_equipped->Draw(&m_pixels);
		}

		if (blacksmith)
		{
			// The weight now, and with this piece on
			const int worn = Equipped(m_category), now = m_state->equipment.CurrentWeight();
			const Equipment::ItemData *cur = worn >= 0 ? Equipment::EquipmentSystem::Item(m_category, worn) : nullptr;
			const int then = item == nullptr || worn == m_index ? now : now - (cur ? cur->weight : 0) + item->weight;
			const bool tooHeavy = then > m_maxWeight || m_heavy;
			Line(frame, Text::Loc::Get("LOC_ID_BLACKSMITH_SCREEN_6"), left, 134, 0.32f, 110, WHITE);
			if (then != now) snprintf(buf, sizeof(buf), "%d > %d / %d", now, then, m_maxWeight);
			else snprintf(buf, sizeof(buf), "%d / %d", now, m_maxWeight);
			Line(frame, buf, right, 134, 0.32f, 100, tooHeavy ? RED : WHITE, Text::Align::Right);
			auto length = [&](int weight) { int w = m_maxWeight > 0 ? (int) ((room - 2) * weight / m_maxWeight) : 0; return w < 0 ? 0 : w > room - 2 ? (int) room - 2 : w; };
			gfx_fill((int) left, 154, (int) room, 9, BLACK);
			gfx_fill((int) left + 1, 155, length(then > now ? then : now), 7, tooHeavy ? RED : then > now ? GOLD : GREEN);
			gfx_fill((int) left + 1, 155, length(then < now ? then : now), 7, 0xFF8A93A8u);
		}
		else if (found)
		{
			float scale = 0.34f;
			std::string text;
			for (;; scale -= 0.02f)
			{
				text = m_font.Wrap(Text::Loc::Get(LocIDs::EquipmentAbilityType_DescriptionID(m_index)), scale, room);
				int lines = 1;
				for (char c : text) lines += c == '\n';
				if (m_font.LineSpacing() * scale * lines <= 58 || scale < 0.24f) break;
			}
			m_font.DrawOutlined(frame, text.c_str(), left, 122, scale, WHITE, BLACK, 1);
		}
		Line(frame, WithButtons(Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_8_NEW" : "LOC_ID_ENCHANTRESS_SCREEN_6_NEW")), left, 181, 0.32f, room, found ? GOLD : GREY);
		Line(frame, WithButtons(Text::Loc::Get(blacksmith ? "LOC_ID_BLACKSMITH_SCREEN_9_NEW" : "LOC_ID_ENCHANTRESS_SCREEN_7_NEW")), left, 197, 0.32f, room, GREY);

		// The parchment
		const float px = 266, pr = 366;
		float y = 30;
		if (blacksmith && item != nullptr)
		{
			const int worn = Equipped(m_category);
			const Equipment::ItemData *cur = worn >= 0 ? Equipment::EquipmentSystem::Item(m_category, worn) : nullptr;
			const struct { const char *id; int value, current; } stats[] = {
				{ "LOC_ID_BLACKSMITH_SCREEN_1", item->bonusHealth, cur ? cur->bonusHealth : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_2", item->bonusMana, cur ? cur->bonusMana : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_3", item->bonusDamage, cur ? cur->bonusDamage : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_4", item->bonusMagic, cur ? cur->bonusMagic : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_5", item->bonusArmor, cur ? cur->bonusArmor : 0 },
				{ "LOC_ID_BLACKSMITH_SCREEN_6", item->weight, cur ? cur->weight : 0 } };
			for (const auto &st : stats)
			{
				const int diff = worn == m_index ? 0 : st.value - st.current;
				const bool weight = &st == &stats[5];
				const uint32_t dull = st.value == 0 && diff == 0 ? GREY : WHITE;
				Line(frame, Text::Loc::Get(st.id), px, y, 0.3f, 50, dull);
				snprintf(buf, sizeof(buf), "%d", st.value);
				Line(frame, buf, px + 72, y, 0.3f, 22, dull, Text::Align::Right);
				snprintf(buf, sizeof(buf), "%+d", diff);
				if (diff != 0) Line(frame, buf, pr, y, 0.3f, 26, (diff > 0) != weight ? GREEN : RED, Text::Align::Right);
				y += 17;
			}
			y += 3;
			for (int k = 0; k < item->numSecondary; k++)
			{
				const Equipment::SecondaryAttribute &a = item->secondary[k];
				if (a.amount < 1) snprintf(buf, sizeof(buf), "+%d%% ", (int) (a.amount * 100 + 0.5f));
				else snprintf(buf, sizeof(buf), "+%g ", a.amount);
				const std::string text = m_font.Wrap(std::string(buf) + Text::Loc::Get(LocIDs::EquipmentSecondaryDataType_ToStringID(a.type)), 0.28f, pr - px);
				m_font.DrawOutlined(frame, text.c_str(), px, y, 0.28f, GOLD, BLACK, 1);
				int lines = 1;
				for (char c : text) lines += c == '\n';
				y += m_font.LineSpacing() * 0.28f * lines + 2;
			}
		}
		else if (!blacksmith)
		{
			// The runes worn on the five pieces
			for (int c = 0; c < Equipment::CATEGORIES; c++)
			{
				const int rune = Equipped(c);
				Line(frame, Text::Loc::Get(LocIDs::EquipmentCategoryType_ToStringID(c)), px, y, 0.3f, pr - px, c == m_category ? GOLD : GREY);
				Line(frame, Text::Loc::Get(rune >= 0 ? LocIDs::EquipmentAbilityType_ToStringID(rune) : "LOC_ID_BLACKSMITH_SCREEN_15"),
					px + 8, y + 15, 0.32f, pr - px - 8, rune >= 0 ? WHITE : GREY);
				y += 36;
			}
		}
	}

	// The bottom screen: everything there is to choose
	void EquipmentScreen::DrawBottom(uint32_t *frame)
	{
		gfx_view(GFX_BOTTOM_VIEW);
		gfx_clear(m_mode == Mode::Blacksmith ? 0xFF2A2430u : 0xFF241C3Cu);
		gfx_fill(0, 0, 320, TAB_H, 0xFF14101Au);
		m_font.DrawOutlined(frame, "L", 15, 9, 0.42f, GREY, BLACK, 1, Text::Align::Centre);
		m_font.DrawOutlined(frame, "R", 305, 9, 0.42f, GREY, BLACK, 1, Text::Align::Centre);
		for (int c = 0; c < Equipment::CATEGORIES; c++)
		{
			const int x = TAB_X + c * TAB_W;
			bool fresh = false;
			for (int i = 0; i < ItemCount(); i++) fresh = fresh || State(c, i) == EquipmentState::FoundButNotSeen;
			if (c == m_category)
			{
				gfx_fill(x + 2, 1, TAB_W - 4, TAB_H - 1, 0xFF5A4630u);
				gfx_fill(x + 2, TAB_H - 3, TAB_W - 4, 3, GOLD);
			}
			m_tabs[c]->Position(Vector2(x + TAB_W / 2, 20));
			m_tabs[c]->Opacity(c == m_category ? 1.0f : 0.6f);
			m_tabs[c]->Draw(&m_pixels);
			if (fresh) gfx_fill(x + TAB_W - 11, 4, 6, 6, 0xFFFF5040u);   // something not looked at yet
		}
		auto cell = [](int i) { return Vector2(CELL_X + CELL * (i % COLUMNS), CELL_Y + CELL * (i / COLUMNS)); };
		for (int i = 0; i < (int) m_icons.size(); i++)
		{
			m_icons[i]->Position(cell(i));
			m_icons[i]->Draw(&m_pixels);
			if (Equipped(m_category) == i)
			{
				m_equipped->Position(cell(i) + Vector2(11, 10));
				m_equipped->Draw(&m_pixels);
			}
			else if (State(m_category, i) == EquipmentState::FoundButNotSeen)
			{
				m_new->ChangeSprite(NewSprite().c_str());
				m_new->Position(cell(i) + Vector2(11, -23));
				m_new->Draw(&m_pixels);
			}
		}
		m_selection->Position(cell(m_index));
		m_selection->Draw(&m_pixels);
	}
}
