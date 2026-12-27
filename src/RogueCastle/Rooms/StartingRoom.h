// The courtyard in front of the castle (StartingRoomObj.cs): the castle's
// "Start" room (rooms[0], at 0,0) with the blacksmith and his board, the
// enchantress and her tent, the architect and his gear, each shown once
// its manor skill is bought (Smithy, Enchanter, Architect). Near one of
// them the up-arrow bubble bobs over its head; Up walks up to it and talks
// (the shops, the architect's dialogue), an exclamation mark shows when a
// shop has something new. Walking out on the left opens the manor (the
// skill screen), as in the original. After the first death the toll
// collector (Charon) stands on the bridge and blocks the way until paid.
// It rains, or snows in December and January, and the scene is 30% darker.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../Save/SaveGame.h"

#include <cstdint>
#include <vector>

namespace RogueCastle
{
	class PlayerObj;
	class ProceduralLevelScreen;

	class StartingRoom
	{
	public:
		enum class Action { None, Blacksmith, Enchantress, Architect, ArchitectDone, Toll, Manor };

		~StartingRoom();
		bool LoadContent(const char *assetsDir);
		// The hero of this level, inside the start room
		Action Update(ProceduralLevelScreen *level, const Save::GameState &save, uint32_t pressed, double dt);
		// While something is going on (walking up to an NPC, the architect at
		// work) the hero follows these buttons instead of the player's
		bool Locked() const { return m_walkIn > 0 || m_walkTo != nullptr || m_architectTime >= 0; }
		uint32_t LockedButtons() const { return m_lockedButtons; }
		// Between the room and the hero (StartingRoomObj.Draw)
		void Draw(DS2DEngine::Camera2D *camera, const Save::GameState &save);
		// The talk bubbles, over the hero: he would hide them (the original draws them behind him)
		void DrawArrow(DS2DEngine::Camera2D *camera);
		// The hero walks in from the left edge (OnEnter)
		void Enter(ProceduralLevelScreen *level);
		// A new castle run: Charon is back when the family has died before
		void ResetToll(bool available);
		// The toll is paid: he laughs (the first time), then vanishes
		void TollPaid(ProceduralLevelScreen *level, bool laugh);
		bool TollVisible() const { return m_tollVisible; }
		// ActivateArchitect: three seconds of work, then Update returns ArchitectDone
		void ActivateArchitect();
		static bool Snowing();

	private:
		DS2DEngine::ObjContainer *m_blacksmith = nullptr, *m_enchantress = nullptr, *m_architect = nullptr, *m_toll = nullptr;
		bool m_tollVisible = false;
		// RaindropObj.cs; the frames past the first are its splash
		struct Drop { float x, y, startX, speedX, speedY, splash; };
		std::vector<Drop> m_drops;   // world coordinates
		std::vector<float> m_ground; // the first surface under each column
		bool m_snowing = false;
		DS2DEngine::SpriteObj *m_board = nullptr, *m_tent = nullptr, *m_gear = nullptr, *m_arrow = nullptr, *m_new = nullptr;
		float m_hammerAnimCounter = 0;   // BlacksmithObj.cs
		bool m_anvilRang = false;
		DS2DEngine::GameObj *m_near = nullptr;   // the NPC the arrow is over
		bool m_smithNew = false, m_enchantNew = false;
		DS2DEngine::GameObj *m_walkTo = nullptr;
		float m_walkIn = 0, m_walkTimeout = 0;
		uint32_t m_lockedButtons = 0;
		float m_architectTime = -1, m_laughTime = -1, m_lightningTimer = 5;
		double m_time = 0;

		void Restart(Drop &d);
		void UpdateWeather(ProceduralLevelScreen *level, float dt);
		void DrawWeather(DS2DEngine::Camera2D *camera);
		void HideToll(ProceduralLevelScreen *level);
	};
}
