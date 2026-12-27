/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Mimic.cs: the
 * chest mimic shakes when the player comes near, then hops at them.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_MIMIC_H
#define ROGUE_CASTLE_ENEMY_OBJ_MIMIC_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Mimic : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;
	EnemyObj_Mimic(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	bool m_isAttacking = false;   /* provoked: hit or touched */
	void Provoke();

	void InitializeOne(EnemyDifficulty difficulty);
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
};

} // namespace RogueCastle

#endif
