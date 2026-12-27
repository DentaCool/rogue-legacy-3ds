/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Turret.cs: the
 * wall turret fires a projectile along its rotation every "delay" seconds
 * (both read from the room object: Rotation and Tag "delay:...,speed:...").
 * It cannot be killed and ignores the player's position.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_TURRET_H
#define ROGUE_CASTLE_ENEMY_OBJ_TURRET_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Turret : public EnemyObj
{
public:
	EnemyObj_Turret(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;

private:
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
};

} // namespace RogueCastle

#endif
