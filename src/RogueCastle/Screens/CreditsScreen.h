// The end credits (CreditsScreen.cs): the names scroll up in 75 seconds
// with the team's portraits. After the last boss (IsEnding) the hero walks
// behind them through the areas of the castle, in a small window, up to
// the manor, where the family waits; from the title there are only the names,
// again and again. On the 3DS the walk fills the top screen and the names
// the bottom one.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Text/Font.h"
#include "../Rendering/RoomRenderer.h"
#include "../Save/SaveGame.h"
#include "GameOverScreen.h"

#include <cstdint>
#include <string>
#include <vector>

namespace RogueCastle
{
	class CreditsScreen
	{
	public:
		~CreditsScreen() { Close(); }
		bool LoadContent(const char *assetsDir);
		// ending: after the last boss; look: the hero as he was in the castle
		void Open(const Save::GameState &save, const GameOverScreen::HeroLook &look, bool ending);
		// true once the player leaves
		bool Update(uint32_t pressed, double dt);
		void Draw(uint32_t *frame);
		void Skip(double seconds) { while (seconds > 0) { Update(0, 1 / 60.0); seconds -= 1 / 60.0; } }   // tests

	private:
		struct Line { std::string text; bool title; const char *portrait; float width, scale; };
		// The one who walks in at the end (m_wifeSprite, m_childSprite1, 2)
		struct Relative { DS2DEngine::ObjContainer *body = nullptr; float x = 0, y = 0, from = 0, duration = 3; bool female = false, arrived = false; Lineage::Heir heir; };

		void Close();
		void Need(const char *sheet, const char *sprite);
		void PerformSwap(int scene);
		void SetPlayerStyle(const char *animation);
		void DressRelative(Relative &r, const char *animation);
		void DrawScene(uint32_t *frame);
		void DrawNames(uint32_t *frame, float centre, float top, float height);
		void DrawEnd(uint32_t *frame, float centre, float y, float scale);

		std::string m_assets;
		Text::Font m_font, m_large;
		DS2DEngine::Camera2D m_camera;
		RoomRenderer m_sky;
		std::vector<std::string> m_loaded;   // sheets this screen loaded itself
		std::vector<Line> m_lines;
		float m_pitch = 15;
		std::string m_children, m_playTime;

		DS2DEngine::SpriteObj *m_bg = nullptr, *m_ground = nullptr, *m_border = nullptr, *m_outside = nullptr, *m_portrait = nullptr;
		DS2DEngine::ObjContainer *m_prop[3] = {}, *m_hero = nullptr, *m_manor = nullptr;
		DS2DEngine::SpriteObj *m_prop1 = nullptr;
		float m_propX[3] = {};
		Relative m_family[3];
		Lineage::Heir m_heir;
		GameOverScreen::HeroLook m_look;
		int m_scene = 0;
		double m_time = 0, m_hint = 0;
		bool m_open = false, m_ending = false, m_idle = false, m_cheer = false, m_exit = false;
	};
}
