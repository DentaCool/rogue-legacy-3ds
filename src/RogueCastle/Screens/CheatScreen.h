// The cheat menu, opened with X in the pause screen. Not in the original.
// Up/Down choose, Left/Right change a value, A switches or runs, B leaves.
#pragma once

#include "../../Text/Font.h"
#include "../Save/SaveGame.h"

#include <cstdint>
#include <functional>
#include <string>

namespace RogueCastle
{
	class MapScreen;
	class ProceduralLevelScreen;

	class CheatScreen
	{
	public:
		struct Context
		{
			Save::GameState &save;
			ProceduralLevelScreen *level;
			MapScreen &map;
			bool rematch;                    // a preset hero is playing: he cannot be changed
			std::function<bool()> backup;    // keeps a copy of the save; false when it could not
			std::function<void()> refresh;   // the hero takes his new class, traits and stats
		};

		bool LoadContent(const char *assetsDir) { return m_font.Load(assetsDir, "Junicode"); }
		void Open();
		// false once closed
		bool Update(uint32_t buttons, uint32_t pressed, double dt, Context &c);
		// The save was changed since Open
		bool Changed() const { return m_changed; }
		void Draw(uint32_t *frame, const Save::GameState &save);

	private:
		enum Entry { GOD, MANA, JUMPS, DAMAGE, FPS, HEAL, KILL, MONEY, SPELL, CLASS, TRAIT1, TRAIT2, MAP, GEAR, MANOR, COUNT };
		Text::Font m_font;
		std::string m_message;
		int m_selected = 0, m_first = 0;   // the first row shown
		double m_repeat = 0;
		bool m_changed = false;

		void Run(Context &c, int step);
		bool Value(int entry, const Save::GameState &save, std::string &text) const;
	};
}
