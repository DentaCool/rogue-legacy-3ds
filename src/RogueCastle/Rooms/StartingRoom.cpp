#include "StartingRoom.h"

#include "../GameObjects/Player/PlayerObj.h"
#include "../GameObjects/RoomObjs/RoomObj.h"
#include "../ImpactEffectPool.h"
#include "../Screens/ProceduralLevelScreen.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../Audio/Audio.h"
#include "../../platform.h"

#include <cmath>
#include <cstdlib>
#include <ctime>

using DS2DEngine::GameObj;
using DS2DEngine::ObjContainer;
using DS2DEngine::SpriteObj;

namespace RogueCastle
{
	namespace
	{
		const float FLOOR = 720 - 60;   // the courtyard floor (one tile up)

		// Puts the object's bottom on the floor: 720 - 60 - (Bounds.Bottom - Y) - lift
		void OnFloor(GameObj *o, float x, float lift, float floor = FLOOR)
		{
			o->Position(Vector2(x, 0));
			float below = o->Bounds().Bottom() - o->Y();
			o->Y(floor - below - lift);
		}

		ObjContainer *Npc(const char *name, float scale, float x, float lift, float floor = FLOOR)
		{
			ObjContainer *c = new ObjContainer(name);
			c->ForceDraw(true);
			c->Flip(SpriteEffects::FlipHorizontally);
			c->Scale(Vector2(scale, scale));
			c->CalculateBounds();   // the C# Scale setter does it: else the NPC sinks into the floor
			c->AnimationDelay(1 / 10.0f);
			c->PlayAnimation(true);
			c->OutlineWidth(2);
			OnFloor(c, x, lift, floor);
			return c;
		}

		SpriteObj *Prop(const char *name, float scale)
		{
			SpriteObj *s = new SpriteObj(name);
			s->ForceDraw(true);
			s->Scale(Vector2(scale, scale));
			s->TextureColor(Color(200, 200, 200));
			s->OutlineWidth(2);
			return s;
		}

		bool Has(const Skills::SkillTree &skills, Skills::SkillType t) { return skills.ModifierAmount(t) > 0; }

		float RandomFloat(float a, float b) { return a + (b - a) * (float) rand() / (float) RAND_MAX; }

		const int COLUMN = 4;   // world units a column of m_ground spans
		const float ROOM_WIDTH = 2640;

		template <int N>
		bool AnyNew(const uint8_t (&states)[Equipment::CATEGORIES][N])
		{
			for (const auto &category : states)
				for (uint8_t state : category)
					if (state == EquipmentState::FoundButNotSeen) return true;
			return false;
		}
	}

	StartingRoom::~StartingRoom()
	{
		delete m_blacksmith; delete m_enchantress; delete m_architect; delete m_toll;
		delete m_board; delete m_tent; delete m_gear; delete m_arrow; delete m_new;
	}

	bool StartingRoom::LoadContent(const char *assetsDir)
	{
		using SpriteSystem::SpriteLibrary;
		bool ok = true;
		if (!SpriteLibrary::ContainsCharacter("Blacksmith_Character"))
			ok = SpriteLibrary::LoadSheet(assetsDir, "blacksmithUISpritesheet") && ok;
		if (!SpriteLibrary::ContainsSprite("StartRoomGypsyTent_Sprite"))
			ok = SpriteLibrary::LoadSheet(assetsDir, "startingRoomSpritesheet") && ok;
		if (!SpriteLibrary::ContainsSprite("UpArrowBubble_Sprite"))
			ok = SpriteLibrary::LoadSheet(assetsDir, "uiExtraSpritesheet") && ok;

		m_blacksmith = Npc("Blacksmith_Character", 2.5f, 700, 1);
		// Only the arm moves, one blow at a time (BlacksmithObj.cs)
		m_blacksmith->StopAnimation();
		m_board = Prop("StartRoomBlacksmithBoard_Sprite", 2);
		m_board->Position(Vector2(m_blacksmith->X() - m_board->Width() / 2 - 35,
			m_blacksmith->Bounds().Bottom() - m_board->Height() - 1));

		m_enchantress = Npc("Enchantress_Character", 2, 1150, 2);
		// StartingRoomObj.cs lines 102 and 125: their heads are still
		if (GameObj *head = m_enchantress->GetChildAt(4)) head->StopAnimation();
		m_tent = Prop("StartRoomGypsyTent_Sprite", 1.5f);
		m_tent->Position(Vector2(m_enchantress->X() - m_tent->Width() / 2 + 5,
			m_enchantress->Bounds().Bottom() - m_tent->Height()));

		m_architect = Npc("ArchitectIdle_Character", 2, 1550, 2);
		if (GameObj *head = m_architect->GetChildAt(1)) head->StopAnimation();
		m_gear = Prop("ArchitectGear_Sprite", 2);
		m_gear->Position(Vector2(m_architect->X() + 30, m_architect->Bounds().Bottom() - 1));

		// The toll collector on the bridge, 5 tiles up: 720 - 60 * 5
		m_toll = Npc("NPCTollCollectorIdle_Character", 2.5f, 2565, 0, 720 - 60 * 5);

		m_arrow = new SpriteObj("UpArrowBubble_Sprite");
		m_arrow->ForceDraw(true);
		m_arrow->Scale(Vector2(2, 2));
		m_arrow->Flip(SpriteEffects::FlipHorizontally);
		m_arrow->OutlineWidth(2);
		m_new = new SpriteObj("ExclamationSquare_Sprite");
		m_new->ForceDraw(true);
		m_new->OutlineWidth(2);
		ResetToll(false);
		return ok;
	}

	bool StartingRoom::Snowing()
	{
		if (const char *force = getenv("RL_DEBUG_SNOW")) return atoi(force) != 0;   // dev/test
		const time_t now = time(nullptr);
		const struct tm *t = localtime(&now);
		return t != nullptr && (t->tm_mon == 11 || t->tm_mon == 0);   // only in December and January
	}

	void StartingRoom::ResetToll(bool available)
	{
		m_tollVisible = available;
		m_laughTime = -1;
		m_toll->ChangeSprite("NPCTollCollectorIdle_Character");
		m_toll->AnimationDelay(1 / 10.0f);
		m_toll->PlayAnimation(true);
	}

	void StartingRoom::TollPaid(ProceduralLevelScreen *level, bool laugh)
	{
		Audio::PlaySound("Charon_Laugh");
		if (!laugh)
		{
			HideToll(level);
			return;
		}
		m_toll->ChangeSprite("NPCTollCollectorLaugh_Character");
		m_toll->AnimationDelay(1 / 20.0f);
		m_toll->PlayAnimation(true);
		m_laughTime = 1;
	}

	void StartingRoom::HideToll(ProceduralLevelScreen *level)
	{
		level->Effects().DisplayDeathEffect(m_toll->Position());
		Audio::PlaySound("Charon_Poof");
		m_tollVisible = false;
		m_laughTime = -1;
	}

	void StartingRoom::ActivateArchitect()
	{
		m_architectTime = 0;
		m_architect->ChangeSprite("ArchitectPull_Character");
		m_architect->StopAnimation();
		if (GameObj *body = m_architect->GetChildAt(1)) body->PlayAnimation(false);
	}

	void StartingRoom::Enter(ProceduralLevelScreen *level)
	{
		// StartingRoomObj.OnEnter: Position = (0, 720 - 60 - (Bounds.Bottom - Y)),
		// half a second of walking, controls locked for a whole one
		PlayerObj *player = level->Player();
		player->StopMoving();   // he may have left for the manor in the middle of a dash
		player->X(0);
		player->Y(FLOOR - (player->Bounds().Bottom() - player->Y()));
		player->Flip(SpriteEffects::None);
		player->UpdateCollisionBoxes();
		m_walkIn = 1;
		m_walkTo = nullptr;
		m_near = nullptr;
		m_lightningTimer = 5;
		m_drops.clear();
		m_ground.clear();
	}

	void StartingRoom::Restart(Drop &d)
	{
		// RaindropObj.KillDrop
		d.x = d.startX;
		d.y = RandomFloat(-100, 0);
		d.speedX = m_snowing ? RandomFloat(-200, 0) : -200;
		d.speedY = m_snowing ? RandomFloat(200, 400) : RandomFloat(800, 1200);
		d.splash = -1;
	}

	void StartingRoom::UpdateWeather(ProceduralLevelScreen *level, float dt)
	{
		if (m_drops.empty()) m_snowing = Snowing();
		if (m_drops.empty())
			for (int i = 0; i < 400; i++)
			{
				Drop d;
				d.startX = RandomFloat(-100, 1270 * 2);
				Restart(d);
				d.y = RandomFloat(-400, 720);
				m_drops.push_back(d);
			}
		// What each column of the room catches the drops on, instead of
		// trying every drop against every terrain (the stands' roofs come and go)
		RoomObj *room = level->RoomList()[0];
		m_ground.assign((size_t) (ROOM_WIDTH / COLUMN) + 1, 720);
		auto cover = [this](float x0, float x1, float y0, float y1)
		{
			for (int c = (int) (x0 / COLUMN); c <= (int) (x1 / COLUMN); c++)
				if (c >= 0 && c < (int) m_ground.size())
				{
					const float y = x1 > x0 ? y0 + (y1 - y0) * ((float) (c * COLUMN) - x0) / (x1 - x0) : y0;
					if (y < m_ground[c]) m_ground[c] = y;
				}
		};
		for (TerrainObj *t : room->TerrainObjList())
		{
			const Rectangle b = t->TerrainBounds();
			if (t->DS2DEngine::GameObj::Visible() && t->CollidesTop() && b.Y > 120)
				cover((float) b.Left(), (float) b.Right(), (float) b.Top(), (float) b.Top());
		}
		for (const Slope &s : room->SlopeList())
			cover(s.x - s.height * 0.7071f, s.x, s.y + s.height * 0.7071f, s.y);   // the ramp up to the bridge, 45 degrees
		for (Drop &d : m_drops)
		{
			if (d.splash >= 0)
			{
				d.splash += dt;
				if (d.splash >= (m_snowing ? 0.25f : 7 / 30.0f)) Restart(d);
				continue;
			}
			d.y += d.speedY * dt;
			d.x += d.speedX * dt;
			const int c = (int) (d.x / COLUMN);
			const float ground = c >= 0 && c < (int) m_ground.size() ? m_ground[c] : 720;
			if (d.y < ground) continue;
			if (!m_snowing) d.y = ground - 10;
			d.splash = 0;
		}
	}

	StartingRoom::Action StartingRoom::Update(ProceduralLevelScreen *level, const Save::GameState &save, uint32_t pressed, double dt)
	{
		PlayerObj *player = level->Player();
		const Skills::SkillTree &skills = save.skills;
		const bool smithy = Has(skills, Skills::SkillType::Smithy), enchanter = Has(skills, Skills::SkillType::Enchanter),
			architect = Has(skills, Skills::SkillType::Architect);
		m_time += dt;
		m_near = nullptr;
		m_lockedButtons = 0;
		UpdateWeather(level, (float) dt);
		Audio::PlayLoop(m_snowing ? "snowloop_filtered" : "Rain1");
		m_smithNew = smithy && AnyNew(save.equipment.blueprint);
		m_enchantNew = enchanter && AnyNew(save.equipment.rune);

		// BlacksmithObj.Update: a blow, then 0.5 to 3 seconds; the anvil
		// rings on the arm's 7th frame (FrameSoundObj), heard from near
		if (GameObj *arm = m_blacksmith->GetChildAt(5))
		{
			if (m_hammerAnimCounter <= 0 && !arm->IsAnimating())
			{
				arm->PlayAnimation(false);
				m_hammerAnimCounter = RandomFloat(0.5f, 3);
			}
			else m_hammerAnimCounter -= (float) dt;
			const bool blow = arm->IsAnimating() && arm->CurrentFrame() == 7;
			if (blow && !m_anvilRang && smithy && std::fabs(player->X() - m_blacksmith->X()) < 700)
				Audio::PlaySound("Anvil1", "Anvil2", "Anvil3");
			m_anvilRang = blow;
		}
		// Every 5 seconds, 3 times out of 10
		if (!m_snowing && (m_lightningTimer -= (float) dt) <= 0)
		{
			if (rand() % 101 > 70) level->Lightning(rand() % 2 > 0);
			m_lightningTimer = 5;
		}
		if (m_laughTime > 0 && (m_laughTime -= (float) dt) <= 0) HideToll(level);

		// The architect's roof, as high as his gear (ArchitectBlock)
		float lift = save.LockCastle ? 140 : 0;
		if (m_architectTime >= 0)
		{
			// ActivateArchitect's tweens
			const float before = m_architectTime;
			m_architectTime += (float) dt;
			auto at = [&](float t) { return before < t && m_architectTime >= t; };
			if (at(0.5f))
			{
				if (GameObj *lever = m_architect->GetChildAt(0)) lever->PlayAnimation(true);
				Audio::PlaySound("Architect_Lever");
			}
			if (at(1))
			{
				Audio::PlaySound("Architect_Screw");
				m_gear->AnimationDelay(1 / 30.0f);
				m_gear->PlayAnimation(false);
			}
			if (m_architectTime > 1 && m_architectTime < 1.5f)   // ShakeScreen(2, true, false)
				level->Camera()->X(level->Camera()->X() + (rand() % 2 ? 2 : -2));
			if (at(1.5f)) level->Effects().SkillTreeDustEffect(Vector2(m_gear->X() - m_gear->Width() / 2.0f, m_gear->Y() - 40), (float) m_gear->Width());
			lift = m_architectTime < 1.1f ? 0 : m_architectTime < 1.9f ? 135 * (m_architectTime - 1.1f) / 0.8f : 135;
			if (m_architectTime >= 3)
			{
				m_architectTime = -1;
				m_architect->ChangeSprite("ArchitectIdle_Character");
				m_architect->PlayAnimation(true);
				if (GameObj *head = m_architect->GetChildAt(1)) head->StopAnimation();
				return Action::ArchitectDone;
			}
		}
		else m_gear->GoToFrame(save.LockCastle ? m_gear->TotalFrames() : 1);
		if (TerrainObj *block = level->RoomList()[0]->TerrainNamed("ArchitectBlock")) block->Y(439 + lift);
		if (m_architectTime >= 0) return Action::None;

		if (m_walkIn > 0)
		{
			m_walkIn -= (float) dt;
			if (m_walkIn > 0.5f) m_lockedButtons = BTN_RIGHT;
			return Action::None;
		}
		// Charon is a wall (CollisionType_WALL): the hero cannot pass him
		if (m_tollVisible)
		{
			const float overlap = player->TerrainBounds().Right() - (float) m_toll->Bounds().Left();   /* the body, not the sword */
			if (overlap > 0)
			{
				player->X(player->X() - overlap);
				player->UpdateCollisionBoxes();
			}
		}
		// MovePlayerTo: he walks to 150 before the NPC, then faces it
		if (m_walkTo != nullptr)
		{
			const float to = m_walkTo->X() - 150 - player->X(), step = player->Speed * (float) dt;
			if (std::fabs(to) > step && (m_walkTimeout -= (float) dt) > 0)
			{
				m_lockedButtons = to > 0 ? BTN_RIGHT : BTN_LEFT;
				return Action::None;
			}
			player->X(m_walkTo->X() - 150);
			player->CurrentSpeed(0);
			player->Flip(SpriteEffects::None);
			player->UpdateCollisionBoxes();
			const Action action = m_walkTo == m_blacksmith ? Action::Blacksmith : Action::Enchantress;
			m_walkTo = nullptr;
			return action;
		}
		// Leaving on the left: the manor (StartingRoomObj.Update)
		if (player->X() < 0) return Action::Manor;

		// The talk zones (lines 398 to 416)
		const Rectangle body = player->TerrainBounds();
		const bool facing = player->Flip() == SpriteEffects::None, standing = player->IsTouchingGround();
		auto beside = [&](GameObj *npc, int extra) { return body.Intersects(Rectangle((int) npc->X() - 100, (int) npc->Y(), npc->Width() + extra, npc->Height())); };
		if (m_tollVisible && m_laughTime < 0 && beside(m_toll, 200) && player->X() < m_toll->X() && facing) m_near = m_toll;
		else if (smithy && standing && body.Intersects(m_blacksmith->Bounds())) m_near = m_blacksmith;
		else if (enchanter && standing && beside(m_enchantress, 100)) m_near = m_enchantress;
		else if (architect && beside(m_architect, 200) && player->X() < m_architect->X() && facing) m_near = m_architect;
		if (m_near == nullptr || !(pressed & BTN_UP)) return Action::None;
		if (m_near == m_toll) return Action::Toll;
		if (m_near == m_architect) return Action::Architect;
		m_walkTo = m_near;
		m_walkTimeout = 2;
		return Action::None;
	}

	void StartingRoom::Draw(DS2DEngine::Camera2D *camera, const Save::GameState &save)
	{
		// The rainy night darkens the scenery, not the NPCs nor the hero:
		// Camera.Draw(GenericTexture, room, Color.Black * 0.3f) over the play area
		gfx_dim_drawn(179);
		if (Has(save.skills, Skills::SkillType::Smithy))
		{
			m_board->Draw(camera);
			m_blacksmith->Draw(camera);
		}
		if (Has(save.skills, Skills::SkillType::Enchanter))
		{
			m_tent->Draw(camera);
			m_enchantress->Draw(camera);
		}
		if (Has(save.skills, Skills::SkillType::Architect))
		{
			m_gear->Draw(camera);
			m_architect->Draw(camera);
		}
		if (m_tollVisible) m_toll->Draw(camera);
		DrawWeather(camera);
	}

	void StartingRoom::DrawArrow(DS2DEngine::Camera2D *camera)
	{
		// Where each bubble bobs (lines 86 to 158 and 398 to 440)
		const float bob = (float) std::sin(m_time * 20) * 2;
		const Vector2 smith(m_blacksmith->X() - 60, m_blacksmith->Y() - 80 + bob), enchant(m_enchantress->X() - 40, m_enchantress->Y() - 100 + bob);
		if (m_near != nullptr && !Locked())
		{
			if (m_near == m_blacksmith) m_arrow->Position(smith);
			else if (m_near == m_enchantress) m_arrow->Position(enchant);
			else if (m_near == m_architect) m_arrow->Position(Vector2(m_architect->X() - 60, m_architect->Y() - 100 + bob));
			else m_arrow->Position(Vector2(m_toll->X() - m_toll->Width() / 2 - 10, m_toll->Y() - m_arrow->Height() - m_toll->Height() / 2 + bob));
			m_arrow->Draw(camera);
		}
		if (m_smithNew && m_near != m_blacksmith)
		{
			m_new->Position(Vector2(smith.X + 50, smith.Y - 30));
			m_new->Draw(camera);
		}
		if (m_enchantNew && m_near != m_enchantress)
		{
			m_new->Position(Vector2(enchant.X + 40, enchant.Y));
			m_new->Draw(camera);
		}
	}

	void StartingRoom::DrawWeather(DS2DEngine::Camera2D *camera)
	{
		const char *name = m_snowing ? "Snowflake_Sprite" : "Raindrop_Sprite";
		const Texture *tex = SpriteSystem::SpriteLibrary::GetSprite(name);
		const std::vector<SpriteSystem::ImageData> *images = SpriteSystem::SpriteLibrary::GetImageDataList(name);
		if (tex == nullptr || images == nullptr || images->empty()) return;
		const Rectangle view = camera->Bounds();
		for (const Drop &d : m_drops)
		{
			if (d.x < view.Left() - 20 || d.x > view.Right() + 20 || d.y < view.Top() - 50 || d.y > view.Bottom() + 10) continue;
			size_t image = 0;
			unsigned char a = 255;
			if (d.splash >= 0)
			{
				if (m_snowing) a = (unsigned char) (255 * (1 - d.splash / 0.25f));
				else image = 1 + (size_t) (d.splash * 30);
			}
			if (image >= images->size()) image = images->size() - 1;
			const SpriteSystem::ImageData &im = (*images)[image];
			// 5 degrees of slant while it falls
			camera->Draw(tex, Vector2(d.x, d.y), Rectangle((int) im.SSPos.X, (int) im.SSPos.Y, im.Width, im.Height), Color(255, 255, 255, a),
				!m_snowing && d.splash < 0 ? 5 * 3.14159265f / 180 : 0, im.Anchor, Vector2(2, 2), SpriteEffects::None);
		}
	}
}
