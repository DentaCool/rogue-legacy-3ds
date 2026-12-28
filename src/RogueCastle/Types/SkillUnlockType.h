// SkillUnlockType.cs: what the unlock screen shows (SkillUnlockScreen)
#pragma once

#include <cstdint>

namespace RogueCastle
{
	namespace SkillUnlockType
	{
		enum : uint8_t { None, Blacksmith, Enchantress, Architect, Ninja, Banker, SpellSword, Lich,
			KnightUp, WizardUp, BarbarianUp, NinjaUp, AssassinUp, BankerUp, SpellSwordUp, LichUp, Dragon, Traitor };
	}
}
