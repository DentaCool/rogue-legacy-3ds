/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Fairy.cs: the
 * fairy ghost flies around the player and fires four-way ghost
 * projectiles. The miniboss (Fairy Godmother) periodically summoning
 * more fairies is not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_FAIRY_H
#define ROGUE_CASTLE_ENEMY_OBJ_FAIRY_H

#include "EnemyObj.h"
#include "../../../DS2DEngine/Consts.h"

namespace RogueCastle
{

class EnemyObj_Fairy : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override
	{
		if (collisionResponseType != Consts::COLLISIONRESPONSE_TERRAIN)   /* it flies through the walls */
			EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
	}
	EnemyObj_Fairy(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_Fairy.cs lines 21, 45-48 (the miniboss's summons). */
	float AttackDelay = 0.5f;
	int m_numSummons = 22;
	float m_summonTimer = 6;
	float m_summonCounter = 6;
	float m_summonTimerNeo = 3;
	int m_numHits = 1;
	void CreateFairy(EnemyDifficulty difficulty);
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowFourProjectiles(bool useBossProjectile);
	void ThrowEightProjectiles(LogicSet &ls);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
	LogicBlock m_generalNeoLB;
};

} // namespace RogueCastle

#endif
