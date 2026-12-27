/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Starburst.cs:
 * the star turret fires a cross of turret projectiles when the player
 * is in range (the advanced's is rotated 45 degrees, the expert fires
 * eight). The star's spin animation between volleys is not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_STARBURST_H
#define ROGUE_CASTLE_ENEMY_OBJ_STARBURST_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Starburst : public EnemyObj
{
public:
	EnemyObj_Starburst(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_Starburst.cs line 16. */
	float FireballDelay = 0.5f;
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
	void FireAnimation();
};

} // namespace RogueCastle

#endif
