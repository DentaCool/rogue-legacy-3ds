/* Minimal port of RogueCastle/src/Game.cs: the global game state the object
 * code reaches through the Game class (GlobalInput). */
#ifndef ROGUE_CASTLE_GAME_H
#define ROGUE_CASTLE_GAME_H

#include "../InputSystem/InputManager.h"

namespace RogueCastle
{

class Game
{
public:
	static InputSystem::InputManager GlobalInput;

	/* Game.GameConfig: what config.txt keeps beside the volumes (OptionsScreen) */
	struct SettingStruct
	{
		bool QuickDrop = false;
		int UnlockTraitor = 0;   /* 0: not in the options, 1: no, 2: yes */
	};
	static SettingStruct GameConfig;
};

} // namespace RogueCastle

#endif
