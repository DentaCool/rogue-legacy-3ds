// The manor (SkillScreen.cs): the castle that grows with each upgrade, the
// skill icons at their original places, the selection halo, and a panel on
// the right with the selected skill (name, level, current and next bonus,
// description, price) and the gold. Arrows move along the original links,
// B buys or upgrades, SELECT hides the icons, START leaves the manor. The
// piece of manor just bought grows out of the ground in a cloud of dust, then
// come the new icons, and the unlock screen for a shop or a class.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Text/Font.h"
#include "../ImpactEffectPool.h"
#include "../Save/SaveGame.h"
#include "SkillUnlockScreen.h"

#include <vector>

namespace RogueCastle
{
	class ManorScreen
	{
	public:
		ManorScreen();
		~ManorScreen();

		bool LoadContent(const char *assetsDir);
		void Open(Save::GameState &state);
		// Returns true when the player leaves the manor (START)
		bool Update(uint32_t buttons, uint32_t pressed, double elapsedSeconds);
		void Draw(uint32_t *frame);

		// The skill under the cursor
		Skills::SkillType Selected() const;

	private:
		Save::GameState *m_state = nullptr;
		DS2DEngine::Camera2D m_camera;
		DS2DEngine::Camera2D m_screen;   // the title does not follow the camera
		DS2DEngine::ObjContainer *m_manor = nullptr;
		std::vector<DS2DEngine::SpriteObj *> m_icons; // one per Skills::SKILLS entry
		DS2DEngine::SpriteObj *m_halo = nullptr, *m_coin = nullptr;
		DS2DEngine::SpriteObj *m_sky = nullptr, *m_title = nullptr, *m_clouds[5] = {};
		Text::Font m_font, m_titleFont;
		int m_x = 0, m_y = 0;          // selected grid cell (column, row)
		double m_flash = 0;            // "not enough gold" feedback
		float m_cameraY = 360;         // where the camera glides to
		std::string m_assets;
		SkillUnlockScreen m_unlock;
		ImpactEffectPool m_effects;
		bool m_iconsHidden = false;    // SELECT: only the manor

		// SkillScreen.SetManorPieceVisible: the piece on its way
		struct Reveal
		{
			enum Kind { None, Fade, Slide, Grow, Drop } kind = None;
			int piece = -1;
			double time = 0, duration = 0, dust = 0;   // dust: the next cloud
			Vector2 from, to, cloud;
			float cloudLength = 0;
			bool cloudHorizontal = true, flag = false, active = false, icons = false;
			Skills::SkillType skill = Skills::SkillType::Null;
			std::vector<int> newIcons;
			double iconTime = 0;
		} m_reveal;
		double m_shake = 0;

		void StartReveal(Skills::SkillType skill, const std::vector<uint8_t> &visibleBefore);
		void UpdateReveal(double dt);
		void Details();                // the flag and the shadows of some pieces

		void Refresh();                // icons and manor pieces from the skill levels
		void Select(int x, int y);
		void Clear();
		void DrawIcons(uint32_t *frame);
	};
}
