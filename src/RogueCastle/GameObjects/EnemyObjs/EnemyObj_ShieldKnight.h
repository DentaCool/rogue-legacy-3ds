/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_ShieldKnight.cs:
 * the turtle knight walks in a locked facing (he turns with an
 * animation), and blocks frontal sword hits: reduced damage and the
 * player gets knocked back (ShieldKnockback).
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_SHIELD_KNIGHT_H
#define ROGUE_CASTLE_ENEMY_OBJ_SHIELD_KNIGHT_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_ShieldKnight : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;
	EnemyObj_ShieldKnight(PlayerObj *target, EnemyDifficulty difficulty);
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_ShieldKnight.cs lines 16, 17 (per difficulty). */
	Vector2 ShieldKnockback = Vector2(900, 1050);
	float m_blockDmgReduction = 0.6f;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalExpertLB;
};

} // namespace RogueCastle

#endif
