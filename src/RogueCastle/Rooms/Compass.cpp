#include "Compass.h"

#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../GameObjects/ChestObj.h"
#include "../GameObjects/EnemyObjs/EnemyObj.h"
#include "../GameObjects/Player/PlayerObj.h"
#include "../GameObjects/RoomObjs/RoomObj.h"
#include "../Screens/ProceduralLevelScreen.h"
#include "../Types/ChestType.h"

#include <cmath>
#include <cstdlib>

namespace RogueCastle
{
	static const uint8_t COMPASS = 6;   // SpecialItemType.Compass
	static const int DOOR_W = 120, DOOR_H = 180;

	Compass::Compass() { m_camera.Position(Vector2(660, 360)); m_camera.Zoom(0.5f); }
	Compass::~Compass() {}

	void Compass::Reset()
	{
		m_doorRoom = m_hidden = m_lastRoom = nullptr;
		m_displayed = false;
		m_scaleTime = 0.5f;
	}

	void Compass::Update(ProceduralLevelScreen *level, Save::GameState &save, RoomObj *room, float dt)
	{
		PlayerObj *player = level->Player();
		m_scaleTime += dt;
		const std::string &name = room->Name();
		if (room != m_lastRoom)
		{
			if (name == "Compass")
			{
				// CompassRoomObj.OnEnter: the item is used up
				save.SpecialItem = 0;
				for (ChestObj *chest : room->ChestList())
				{
					chest->ResetChest();
					chest->SetChestType(ChestType::Gold);
				}
			}
			else if (m_lastRoom != nullptr && m_lastRoom->Name() == "Compass")
			{
				// OnExit: that door leads nowhere any more
				RemoveDoor();
				player->m_invincibleCounter = player->InvincibilityTime();
			}
			m_lastRoom = room;
		}

		if (save.SpecialItem == COMPASS && name != "Start" && name != "Tutorial" && name != "Boss" && name != "Throne" && name != "ChallengeBoss")
		{
			if (!m_displayed)
			{
				m_displayed = true;
				m_scaleTime = 0;
			}
			else if (m_doorRoom == nullptr && name != "Ending")
				CreateDoor(level);
		}
		else if (m_displayed && name != "Compass")
		{
			m_displayed = false;
			m_scaleTime = 0;
			RemoveDoor();
		}
		if (m_doorRoom != nullptr && save.SpecialItem == COMPASS)
			m_angle = atan2f(m_door.Y - player->Y(), m_door.X - player->X()) * 57.29578f;
	}

	void Compass::CreateDoor(ProceduralLevelScreen *level)
	{
		// UpdateCompass: a room with an enemy that walks, but the special ones
		std::vector<RoomObj *> rooms;
		int hidden = -1;
		for (size_t i = 0; i < level->RoomList().size(); i++)
		{
			RoomObj *r = level->RoomList()[i];
			const std::string &n = r->Name();
			if (n == "Compass") hidden = (int) i;
			if (n == "Ending" || n == "Tutorial" || n == "Boss" || n == "Secret" || n == "Bonus" || n == "ChallengeBoss" || r->LinkedRoom() >= 0) continue;
			for (const EnemyObj *e : r->EnemyList())
				if (e->IsWeighted()) { rooms.push_back(r); break; }
		}
		if (rooms.empty() || hidden < 0) return;
		RoomObj *to = rooms[rand() % rooms.size()];
		const EnemyObj *enemy = nullptr;
		for (const EnemyObj *e : to->EnemyList())
			if (e->IsWeighted()) { enemy = e; break; }

		// On the closest floor under that enemy
		RoomObj::DoorInfo door;
		door.x = enemy->X();
		door.y = enemy->Y();
		door.width = DOOR_W;
		door.height = DOOR_H;
		door.bossDoor = true;
		float closest = 1e9f;
		auto floorAt = [&](float top) { if (top >= enemy->Y() && top - enemy->Y() < closest) closest = top - enemy->Y(); };
		for (const TerrainObj *t : to->TerrainObjList())
		{
			const Rectangle b = t->Bounds();
			if (b.X < door.x + DOOR_W && b.Right() > door.x) floorAt((float) b.Y);
		}
		for (const Slope &s : to->SlopeList())
		{
			const float k = 0.70710678f, middle = door.x + DOOR_W / 2;
			if (middle > s.x - s.height * k && middle < s.x + s.width * k) floorAt(s.y + fabsf(middle - s.x));
		}
		if (closest < 1e9f) door.y = enemy->Y() + closest - DOOR_H;

		m_doorRoom = to;
		m_hidden = level->RoomList()[hidden];
		m_door = Vector2(door.x + DOOR_W / 2, door.y + DOOR_H / 2);
		int back = 0;
		while (level->RoomList()[back] != to) back++;
		to->SetCompassDoor(door, hidden);
		m_hidden->LinkTo(back);
		level->SetRoomArea(hidden, to->LevelType());   // the hidden room looks like that area
	}

	void Compass::RemoveDoor()
	{
		if (m_doorRoom != nullptr) m_doorRoom->RemoveCompassDoor();
		m_doorRoom = m_hidden = nullptr;
	}

	void Compass::Draw()
	{
		// DisplayCompass / HideCompass: Back.EaseOutLarge / EaseInLarge in 0.5 s
		const float t = m_scaleTime < 0.5f ? m_scaleTime * 2 : 1;
		if (!m_displayed && t >= 1) return;
		if (m_background == nullptr)
		{
			if (!SpriteSystem::SpriteLibrary::ContainsSprite("CompassBG_Sprite")) return;
			m_background.reset(new DS2DEngine::SpriteObj("CompassBG_Sprite"));
			m_needle.reset(new DS2DEngine::SpriteObj("Compass_Sprite"));
			for (DS2DEngine::SpriteObj *s : { m_background.get(), m_needle.get() })
			{
				s->ForceDraw(true);
				s->Position(Vector2(660, 90));
			}
		}
		const float u = t - 1, scale = m_displayed ? u * u * (5 * u + 4) + 1 : 1 - t * t * (5 * t - 4);
		if (scale <= 0.01f) return;
		m_needle->Rotation(m_angle);
		for (DS2DEngine::SpriteObj *s : { m_background.get(), m_needle.get() })
		{
			s->Scale(Vector2(scale, scale));
			s->Draw(&m_camera);
		}
	}
}
