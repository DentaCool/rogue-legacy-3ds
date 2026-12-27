// The cheats that stay on while playing (CheatScreen switches them). Not in
// the original; they last until the game is closed.
#pragma once

namespace Cheats
{
	inline bool GodMode = false;        // PlayerObj::HitPlayer does nothing
	inline bool InfiniteMana = false;
	inline bool InfiniteJumps = false;
	inline int FpsCounter = 0;          // 0 off, 1 the number, 2 with the times (GameFlow::DrawFps)
	inline int DamageMultiplier = 1;    // EnemyObj::HitEnemy
}
