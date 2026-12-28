// The unlock screen (SkillUnlockScreen.cs): after buying a shop, a class or
// its upgrade in the manor, and with the last piece of the medallion (the
// Traitor): the picture, its title and what the unlock brings. On the 3DS the
// picture has the top screen and the text the bottom one.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Text/Font.h"

#include <cstdint>
#include <string>

namespace RogueCastle
{
	class SkillUnlockScreen
	{
	public:
		~SkillUnlockScreen();
		bool LoadContent(const char *assetsDir);
		void Open(uint8_t skillUnlockType);
		bool IsOpen() const { return m_open; }
		void Update(uint32_t pressed, double dt);
		void Draw(uint32_t *frame);

	private:
		void Close();

		std::string m_assets, m_text;
		Text::Font m_font;
		DS2DEngine::Camera2D m_camera;   // the 1320x720 screen at zoom 0.5
		DS2DEngine::SpriteObj *m_plate = nullptr, *m_picturePlate = nullptr, *m_picture = nullptr, *m_titlePlate = nullptr, *m_title = nullptr;
		double m_time = 0, m_exitTime = -1;
		bool m_open = false, m_ownsLanguage2 = false;
	};
}
