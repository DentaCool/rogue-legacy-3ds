/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_SwordKnight.cs:
 * the sword knight closes in and slashes; the advanced and expert
 * versions send a sword wave (EnemySpearKnightWave_Sprite) and the
 * expert's triple attack dashes with three slashes first.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_SWORD_KNIGHT_H
#define ROGUE_CASTLE_ENEMY_OBJ_SWORD_KNIGHT_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_SwordKnight : public EnemyObj
{
public:
	EnemyObj_SwordKnight(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_SwordKnight.cs lines 17-19, set per difficulty. */
	float SlashDelay = 0.25f;
	float SlashTripleDelay = 1.25f;
	float TripleAttackSpeed = 500;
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
