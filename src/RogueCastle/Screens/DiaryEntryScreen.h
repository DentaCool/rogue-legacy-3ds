// The list of the journal entries read so far (DiaryEntryScreen.cs): Up at
// a diary with nothing new to tell opens it, A reads an entry again.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Text/Font.h"

#include <cstdint>

namespace RogueCastle
{
	class DiaryEntryScreen
	{
	public:
		enum class Result { Open, Closed, Read };

		~DiaryEntryScreen();
		bool LoadContent(const char *assetsDir);
		void Open(int unlockedEntries);
		bool IsOpen() const { return m_open; }
		// Read: Entry() is to be shown in the dialogue box
		Result Update(uint32_t pressed, double dt);
		int Entry() const { return m_index; }
		void Draw(uint32_t *frame);

	private:
		static const int COLUMNS = 5;
		Text::Font m_font;
		DS2DEngine::Camera2D m_camera;   // the 1320x720 screen at zoom 0.5
		DS2DEngine::SpriteObj *m_title = nullptr, *m_box = nullptr;
		bool m_open = false;
		int m_index = 0, m_unlocked = 0;
		double m_time = 0;
		double m_leaving = -1;   // the time since B, -1 while open
	};
}
