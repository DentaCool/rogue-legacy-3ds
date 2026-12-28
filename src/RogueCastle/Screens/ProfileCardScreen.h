// The hero's card (ProfileCardScreen.cs), opened with Y in the pause: the
// front has the name, the gold, the class, the traits and a picture; the
// back the numbers, the equipment and the enchantments. The original shows
// both sides side by side: here one is on each screen of the 3DS, in its own
// pixels (one above the other in the computer's 640x480).
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Text/Font.h"
#include "../Save/SaveGame.h"
#include "GameOverScreen.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace RogueCastle
{
	class PlayerObj;

	class ProfileCardScreen
	{
	public:
		~ProfileCardScreen() { Close(); }
		bool LoadContent(const char *assetsDir);
		void Open(PlayerObj *player, const Save::GameState &save, const GameOverScreen::HeroLook &look, const std::string &heroName);
		bool IsOpen() const { return m_open; }
		void Update(uint32_t pressed, double dt);
		void Draw(uint32_t *frame);

	private:
		void Close();
		void DrawFront(uint32_t *frame, int x, int y);
		void DrawBack(uint32_t *frame, int x, int y);

		std::string m_assets;
		Text::Font m_font;
		DS2DEngine::Camera2D m_camera;
		DS2DEngine::SpriteObj *m_background = nullptr, *m_coin = nullptr;
		DS2DEngine::ObjContainer *m_hero = nullptr;
		Lineage::Heir m_heir;
		std::string m_name, m_class, m_description, m_gold, m_health, m_mana;
		std::vector<std::pair<std::string, std::string>> m_stats;   // left and right by turns
		std::vector<std::string> m_equipment, m_runes;
		uint32_t m_front = 0, m_back = 0;
		double m_time = 0, m_exitTime = -1;
		bool m_open = false, m_inAir = false;
	};
}
