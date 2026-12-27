/* Port of the code part of RogueCastle/src/EVs/SpellEV.cs (GetProjData,
 * GetManaCost, GetDamageMultiplier, GetXValue, GetYValue) and of the
 * ProjectileData class of ProjectileManager.cs: the projectile blueprint
 * each spell fires. The constants live in the generated SpellEV.h. */
#ifndef ROGUE_CASTLE_SPELL_EV_FUNCS_H
#define ROGUE_CASTLE_SPELL_EV_FUNCS_H

#include "SpellEV.h"
#include "../Managers/ProjectileData.h"

/* The generated SpellEV.h (the constants) is in the global namespace;
 * the code part follows it, like the C# has both in one class. */
namespace SpellEV
{
	/* SpellEV.cs line 29. */
	RogueCastle::ProjectileData GetProjData(uint8_t spellType, RogueCastle::PlayerObj *player);
	/* SpellEV.cs line 234. */
	int GetManaCost(uint8_t spellType);
	/* SpellEV.cs line 316. */
	float GetDamageMultiplier(uint8_t spellType);
	/* SpellEV.cs line 357/396. */
	float GetXValue(uint8_t spellType);
	float GetYValue(uint8_t spellType);
}
#endif
