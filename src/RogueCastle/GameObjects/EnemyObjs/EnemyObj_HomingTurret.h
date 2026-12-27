/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_HomingTurret.cs:
 * like the wall turret (fires along its rotation every Tag 'delay'
 * seconds) but with the HomingProjectile sprite (three in a
 * row for the advanced one, only the expert's home on the hero).
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_HOMING_TURRET_H
#define ROGUE_CASTLE_ENEMY_OBJ_HOMING_TURRET_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_HomingTurret : public EnemyObj
{
public:
	EnemyObj_HomingTurret(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;

private:
	float m_fireDelay = 5.0f;   /* C# FireDelay, per difficulty */
	int m_shotsLeft = 0;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	void FireProjectileEffect();
};

} // namespace RogueCastle

#endif
