// The game loop between screens (the original RCScreenManager flow):
//   start: load save.txt, title screen; no hero yet -> heir choice
//   heir chosen -> castle (a new one, or the saved one) with the HUD
//   death -> the hero joins the family tree, save -> death screen -> heir
//   choice -> castle courtyard (left exit: manor; NPCs: blacksmith,
//   enchantress) -> castle
// The castle player's death (CurrentHealth <= 0) calls OnPlayerDeath()
// after a short pause, once the death lands.
#pragma once

#include "../Text/Font.h"
#include "HUD/PlayerHUD.h"
#include "Lineage/Lineage.h"
#include "Save/SaveGame.h"
#include "Screens/LineageScreen.h"
#include "Screens/MapScreen.h"
#include "Screens/GetItemScreen.h"
#include "Screens/SkillUnlockScreen.h"
#include "Screens/CreditsScreen.h"
#include "Screens/DiaryEntryScreen.h"
#include "Screens/PauseScreen.h"
#include "Screens/ProfileCardScreen.h"
#include "Screens/CheatScreen.h"
#include "Screens/TitleScreen.h"
#include "Screens/GameOverScreen.h"
#include "Rooms/EndingRoom.h"
#include "Screens/EquipmentScreen.h"
#include "Rooms/StartingRoom.h"
#include "Rooms/BossRoom.h"
#include "Types/TraitType.h"
#include "Screens/DialogueScreen.h"
#include "Screens/OptionsScreen.h"
#include "Screens/TraitEffects.h"
#include "Screens/ManorScreen.h"
#include "Screens/ProceduralLevelScreen.h"

#include <string>
#include <vector>

namespace RogueCastle
{
	class GameFlow
	{
	public:
		enum class State { Title, Lineage, Castle, Shop, GameOver, Manor, Ending, Credits };

		// savePath: e.g. "save.txt" next to the game
		bool Init(const char *assetsDir, const char *savePath);
		// One 60 Hz step; buttons = BTN_* held
		void Update(uint32_t buttons, double dt);
		void DrawFps(uint32_t *frame);
		void Draw(uint32_t *frame, double drawElapsed);
		/* Dev/test: F12 dumps the game state to a file (the console bug
		 * reports) */
		void DebugDump(const char *path);

		void OnPlayerDeath();
		void OpenBossSlain(EnemyObj *boss);
		// The last boss is dead: credits, then New Game+ (EnemyObj_LastBoss.SetPlayerData)
		void OnCastleBeaten();
		void AddFamilyNode(bool beatenABoss);
		State Current() const { return m_state; }
		bool WantsQuit() const { return m_quit; }   /* "Quitter Rogue Legacy" */
		/* The Vertigo trait: the world draws upside down (the frame
		 * flips in main before the present). */
		bool VertigoActive() const
		{
			return m_level != nullptr && m_level->Player() != nullptr
			       && m_state == State::Castle
			       && m_save.hero.HasTrait(TraitType::Vertigo);
		}
		Save::GameState &Game() { return m_save; }

	private:
		std::string m_assets, m_savePath;
		Save::GameState m_save;
		Lineage::Generator m_generator;
		LineageScreen m_lineage;
		ManorScreen m_manor;
		PlayerHUD m_hud;
		MapScreen m_map;
		bool m_mapOpen = false;   /* Select in the castle */
		GetItemScreen m_getItem;
		BossRoom m_bossRoom;
		EndingRoom m_ending;   /* the gallery after the last boss */
		TraitEffects m_traitEffects;
		float m_clonusTimer = 0, m_shakeTimer = 0;   // Clonus
		bool m_creditsFromTitle = false;
		CreditsScreen m_credits;
		bool m_getItemOpen = false;   /* a chest reward on screen */
		SkillUnlockScreen m_unlock;   /* the Traitor, after the medallion's last piece */
		bool m_unlockTraitor = false;
		PauseScreen m_pause;
		ProfileCardScreen m_card;
		GameOverScreen::HeroLook m_creditsLook;   /* the hero who beat the castle */
		double m_hoursPlayed = 0;   /* HoursPlayedSinceLastSave */
		CheatScreen m_cheats;     /* X in the pause */
		bool m_cheatsOpen = false;
		float m_front3D = 1;   /* gfx_3d_front, gliding */
		TitleScreen m_title;
		GameOverScreen::HeroLook LookOf(class PlayerObj *p);
		void OpenDeathDefied();
		GameOverScreen m_gameOver;
		StartingRoom m_court;   /* the courtyard: rooms[0] of the castle */
		EquipmentScreen m_smith{ EquipmentScreen::Mode::Blacksmith };
		EquipmentScreen m_enchant{ EquipmentScreen::Mode::Enchantress };
		EquipmentScreen *m_shop = nullptr;
		DialogueScreen m_dialogue;   /* over the castle while open */
		bool m_architectAsking = false;
		EquipmentScreen *m_shopAfterTalk = nullptr;   // the talk before the first visit
		int m_specialItemRoom = -1;   /* the open dialogue ends on the take-item choice */
		int m_chestGameAsking = -1;   /* the elf's chest game offer */
		int m_carnivalAsking = -1;   /* the shooting gallery offer */
		int m_carnival2Asking = -1;  /* the second gallery offer */
		bool m_tollAsking = false;        /* the open dialogue ends on the toll choice */
		bool m_donationAsking = false;   // the donation box's offer is open (BuffPlayer on Yes)
		OptionsScreen m_options;          /* SELECT in the pause and on the title */
		bool m_optionsOpen = false, m_quit = false;
		DiaryEntryScreen m_journal;
		std::string m_titlesLanguage;        /* the title pictures are in this one */
		Text::Font m_font2;                  /* the second screen's texts */
		std::vector<uint32_t> m_lastFrame;   /* the castle frame while dying */
		std::string HeroName() const;
		bool m_paused = false;    /* Start in the castle */
		ProceduralLevelScreen *m_level = nullptr;
		State m_state = State::Lineage;
		uint32_t m_previous = 0;

		void StartCastle();
		void OpenTitle();
		void ApplyTraitBody(PlayerObj *player);
		bool BackupSave();
		void UpdateCheats(uint32_t buttons, uint32_t pressed, double dt);
		void DrawState(uint32_t *frame, double drawElapsed);
		void LeaveTitle();
		bool InCourtyard() const;
		void UpdateMusic();
		int MaxWeight() const;
		void Save(bool vitals = true);
		void OpenShop(EquipmentScreen *shop);
		void PayToll();
		void CompleteArchitect();
		// Dev/test: RL_SCRIPT (DevScript.cpp)
		void RunScript(uint32_t &buttons, double dt);
		void ScriptShot(const uint32_t *frame);
	};
}
