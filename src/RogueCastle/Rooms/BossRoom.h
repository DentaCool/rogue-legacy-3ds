// The boss rooms (BossRoomObj.cs and the four area rooms): Up at the boss
// door of an EntranceBoss room takes the hero to the linked boss room
// (PlayerObj.cs line 1910, closed once that boss is beaten). Entering the
// boss room runs the intro: the hero waits, the boss title slides in
// ("Le Guetteur / Khidr"...), then the boss song plays. Once every enemy
// of the room is dead, the area's *BossBeaten flag is saved, the boss chest
// gives its three stat bonuses (GetItem screen) and the hero is teleported
// back to the entrance room. The castle entrance's door opens once the
// four are beaten and leads, through the corridor, to the last boss, whose
// death ends the game (GameFlow then shows the credits).
#pragma once

#include "../../DS2DEngine/Types.h"
#include "../../Text/Font.h"
#include "../Save/SaveGame.h"
#include "Compass.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace DS2DEngine { class Camera2D; class GameObj; class ObjContainer; class SpriteObj; }

namespace RogueCastle
{
	class EnemyObj;
	class ProceduralLevelScreen;
	class RoomObj;
	class PlayerObj;

	class BossRoom
	{
	public:
		// A rematch: the preset hero is playing
		bool ChallengeActive() const { return m_challengeActive; }
		// ...and the real one, the only one to save meanwhile
		const Save::GameState &RealState() const { return m_stored; }
		int ChallengeTimes() const { return m_challengeTimes; }
		BossRoom();
		~BossRoom();
		bool LoadContent(const char *assetsDir);
		void Reset();
		// Before the level update; true while the hero's input is blocked
		bool Update(ProceduralLevelScreen *level, Save::GameState &save, uint32_t pressed, double dt, bool getItemOpen);
		void Draw(uint32_t *frame);
		// The intro's extra objects (orbs, blobs, the fairy's shadow), in the world
		void DrawWorld(DS2DEngine::Camera2D *camera);
		// The donation box and the up arrow over an open boss door (NpcObj, DoorObj.Draw)
		void DrawBehindHero(DS2DEngine::Camera2D *camera);
		// ChallengeBossRoomObj.m_rainFG: streaks of speed across the rematch rooms
		struct Streak { float x0, x, y, speed, scale; };
		std::vector<Streak> m_streaks;
		RoomObj *m_streakRoom = nullptr;
		void DrawStreaks(DS2DEngine::Camera2D *camera);
		// FinalBossTalk01: the dialogue to open now (once), or nullptr
		const char *TakeDialogue() { const char *d = m_dialogue; m_dialogue = nullptr; return d; }
		// The donation box (RoomObj.BuffPlayer): true once when the hero
		// asks it in front of a challenge door; cost = the next upgrade's
		// price, -1 when maxed
		bool TakeDonationOffer(int &cost) { if (!m_donationOffer) return false; m_donationOffer = false; cost = m_donationCost; return true; }
		// The hero paid: one more upgrade for that rematch
		void Donate(Save::GameState &save);
		// CastleEntranceRoomObj.ForceGateClosed: a run resumed at the entrance
		void ForceGateClosed() { m_gateClosed = true; m_gateTime = 2; }
		// m_cutsceneRunning: the room (boss included) waits
		bool Cutscene() const { return m_phase == Phase::Intro || m_phase == Phase::Leaving; }
		// The last boss is dead: time for the ending (once)
		bool LastBossBeaten() { if (m_phase != Phase::Finished) return false; m_phase = Phase::Done; return true; }
		// The song of the boss room the hero is in ("" = silence)
		const char *Music();
		// EnemyObj_LastBoss.Part4: the slain boss's screen, then his gold and the way out
		EnemyObj *TakeSlainBoss() { EnemyObj *b = m_slain; m_slain = nullptr; return b; }
		void LastBossCleanup(ProceduralLevelScreen *level, Save::GameState &save);
		// The buttons that walk the hero through a scene (the last boss's)
		uint32_t Walk() const { return m_walk; }
		bool m_introStarted = false;
		bool m_introSong = true;   // the castle and tower songs start with an intro, once

	private:
		Compass m_compass;
		float m_doorSparkleDelay = 0;
		/* The challenge rematch flags of an area (the donation box's
		 * upgrades): unlocked, beaten, times paid. */
		static bool *ChallengeUnlockedFlag(Save::GameState &save, int levelType);
		static bool *ChallengeBeatenFlag(Save::GameState &save, int levelType);
		static int *ChallengeTimesFlag(Save::GameState &save, int levelType);
		static bool ChallengeAccessible(RoomObj *room, Save::GameState &save);
		// ChallengeBossRoomObj: the real hero is set aside while a preset
		// one fights the rematch, and comes back on leaving or losing
		// (StorePlayerData / LoadPlayerData: the whole PlayerStats)
		Save::GameState m_stored;
		bool m_challengeActive = false;
		int m_challengeTimes = 0;      // ForcePlayerHUDLevel
		int m_challengeFrom = -1;      // the entrance he came in by
		// The boss of a room: its LevelType, NONE for the last one, whose
		// rematch waits behind every entrance once it is unlocked
		static int AreaOf(const RoomObj *room);
		static int RematchArea(const RoomObj *room, const Save::GameState &save);
		static int RematchRoom(ProceduralLevelScreen *level, const RoomObj *room, const Save::GameState &save);
		float m_challengeEntryX = 0;   // ChallengeBossRoomObj.OnEnter: the chest falls where the hero came in
		bool m_donationOffer = false;
		int m_donationCost = 0;
		int m_donationArea = 0;   // the level type of the box's boss
		void StartChallenge(ProceduralLevelScreen *level, Save::GameState &save, RoomObj *room);
		void EndChallenge(ProceduralLevelScreen *level, Save::GameState &save);
		enum class Phase { None, Intro, Fight, Fountain, Won, Chest, Leaving, Done, Ending, Finished };
		Phase m_phase = Phase::None;
		RoomObj *m_room = nullptr;
		double m_time = 0, m_fade = 0;
		std::string m_title1, m_title2;
		Text::Font m_font;
		// "Now Entering" and the area's name (ProceduralLevelScreen.cs line 1302)
		std::string m_areaTitle;
		float m_areaTime = 10;
		bool m_areaLeft = false;
		int m_area = -1;   // the LevelType the hero was last in
		RoomObj *m_areaRoom = nullptr;
		void UpdateAreaTitle(RoomObj *room, PlayerObj *player, float dt);
		void DrawAreaTitle(uint32_t *frame);
		DS2DEngine::SpriteObj *m_doorArrow = nullptr;
		DS2DEngine::ObjContainer *m_donationBox = nullptr;
		bool m_doorArrowVisible = false, m_boxVisible = false, m_boxArrow = false;
		::Vector2 m_doorArrowAt, m_boxAt;
		double m_doorTime = 0;
		void UpdateDoorSigns(ProceduralLevelScreen *level, Save::GameState &save, RoomObj *room, float dt);

		// The intro (each boss room's OnEnter and its tweens)
		struct CamKey { double t0, t1; float x, y; };
		std::vector<CamKey> m_camKeys;
		float m_camX0 = 0, m_camY0 = 0;
		double m_titleAt = 1, m_introEnd = 4.6, m_borders = 0;
		class EnemyObj *m_boss = nullptr;
		double m_bandTime = 1000;   // since the cinematic bands came
		// The last boss's two forms (LastBossRoom.cs, EnemyObj_LastBoss.cs)
		void UpdateFountain(ProceduralLevelScreen *level, double dt);
		uint32_t m_walk = 0;
		EnemyObj *m_slain = nullptr;
		int m_scene = 0;            // 0 falls, 1 the hero walks, 2 Johannes dies, 3 the fountain breaks
		float m_walkTo = 0;
		int m_smokes = 0;
		float m_bossScale = 1, m_bossX = 0, m_bossY = 0;
		std::vector<std::unique_ptr<DS2DEngine::SpriteObj>> m_orbs;
		std::vector<std::unique_ptr<DS2DEngine::ObjContainer>> m_blobs;
		std::unique_ptr<DS2DEngine::ObjContainer> m_shadow;
		const char *m_dialogue = nullptr;
		int m_heroClass = 0;
		// The castle entrance gate (CastleEntranceRoomObj): it drops behind
		// the hero the first time he comes in, then keeps him from going back
		DS2DEngine::SpriteObj *m_gate = nullptr;
		// The boss chest (BossRoomObj.cs line 137): it fades in and drops to
		// the floor in 4 s, then waits for the hero to open it
		std::unique_ptr<class ChestObj> m_bossChest;
		float m_chestFloor = 0;
		bool m_gateClosed = false;
		double m_gateTime = 0;
		float m_gateX = 0, m_gateY = 0;
		void UpdateGate(ProceduralLevelScreen *level, RoomObj *room, double dt);
		// The last door: a symbol per beaten boss, then it opens, once
		RoomObj *m_lastDoorRoom = nullptr;
		double m_lastDoorTime = -1;   // -1: not opening
		void UpdateLastDoor(ProceduralLevelScreen *level, RoomObj *room, Save::GameState &save, double dt);

		void StartIntro(ProceduralLevelScreen *level, Save::GameState &save);
		void UpdateIntro(ProceduralLevelScreen *level, double before);
		void EndIntro();

		static bool *BeatenFlag(Save::GameState &save, int levelType);
		bool DoorOpen(RoomObj *room, Save::GameState &save);
		void Teleport(ProceduralLevelScreen *level, RoomObj *to, bool atBossDoor);
	};
}
