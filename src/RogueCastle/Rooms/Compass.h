// The Compass special item (ProceduralLevelScreen.cs line 1720 and
// CompassRoomObj.cs): a needle at the top of the screen points at an
// invisible door, put where one enemy of the castle stands. The door leads
// to a hidden room with two golden chests.
#pragma once

#include "../../DS2DEngine/Camera2D.h"
#include "../Save/SaveGame.h"

#include <memory>

namespace DS2DEngine { class SpriteObj; }

namespace RogueCastle
{
	class ProceduralLevelScreen;
	class RoomObj;

	class Compass
	{
	public:
		Compass();
		~Compass();
		void Reset();   // a new castle: its rooms are not the old ones
		void Update(ProceduralLevelScreen *level, Save::GameState &save, RoomObj *room, float dt);
		void Draw();
		// Up at the secret door, or at the hidden room's own one
		bool IsDoorOf(const RoomObj *room) const { return room != nullptr && (room == m_doorRoom || room == m_hidden); }

	private:
		void CreateDoor(ProceduralLevelScreen *level);
		void RemoveDoor();
		RoomObj *m_doorRoom = nullptr, *m_hidden = nullptr, *m_lastRoom = nullptr;
		Vector2 m_door = Vector2(0, 0);   // its centre
		bool m_displayed = false;
		float m_scaleTime = 0.5f, m_angle = 0;
		std::unique_ptr<DS2DEngine::SpriteObj> m_background, m_needle;
		DS2DEngine::Camera2D m_camera;    // the screen: 1320x720
	};
}
