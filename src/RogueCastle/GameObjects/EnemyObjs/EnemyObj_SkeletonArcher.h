/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_SkeletonArcher.cs:
 * the archer skeleton fires arcing arrows (weighted, so they drop):
 * straight, medium arch and high arch shots, more arrows per difficulty.
 * The original also rotates its bow part to the launch angle
 * (AngleArcher); the port skips that visual (no part rotation yet).
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_SKELETON_ARCHER_H
#define ROGUE_CASTLE_ENEMY_OBJ_SKELETON_ARCHER_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_SkeletonArcher : public EnemyObj
{
public:
	void ResetState() override;
	EnemyObj_SkeletonArcher(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_SkeletonArcher.cs line 14. */
	float m_fireDelay = 0.5f;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	void AngleArcher(float angle);
};

} // namespace RogueCastle

#endif
