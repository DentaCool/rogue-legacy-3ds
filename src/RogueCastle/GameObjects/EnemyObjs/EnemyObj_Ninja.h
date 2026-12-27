/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Ninja.cs: the
 * ninja runs around, throws shuriken at the player (a fan at higher
 * difficulties) and teleports to the ceiling when hit. The teleport's
 * log decoy and smoke sprites are visual only; the port keeps the
 * disappear/reappear above the player.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_NINJA_H
#define ROGUE_CASTLE_ENEMY_OBJ_NINJA_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Ninja : public EnemyObj
{
public:
	EnemyObj_Ninja(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_Ninja.cs lines 24-28, 25 (ChanceToTeleport per
	 * difficulty). */
	float TeleportDelay = 0.35f;
	float PauseBeforeProjectile = 0.45f;
	float PauseAfterProjectile = 0.45f;
	float ChanceToTeleport = 0.35f;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalCooldownLB;
};

} // namespace RogueCastle

#endif
