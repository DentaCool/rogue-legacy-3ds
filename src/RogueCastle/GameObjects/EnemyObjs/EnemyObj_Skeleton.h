/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Skeleton.cs:
 * patrols, walks to the player, throws bones (far / high), jumps and
 * throws for the harder difficulties. The C# LogicBlocks become a compact
 * action machine with the original probability tables.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_SKELETON_H
#define ROGUE_CASTLE_ENEMY_OBJ_SKELETON_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Skeleton : public EnemyObj
{
public:
	EnemyObj_Skeleton(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	float AttackDelay = 0.1f;
	float JumpDelay = 0.25f;
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowThreeProjectiles(LogicSet &ls);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
};

} // namespace RogueCastle

#endif
