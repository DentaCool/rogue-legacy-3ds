/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Fireball.cs:
 * the flying flame chases the player and dashes at them. The dash
 * variant that fires four projectiles (advanced/expert
 * dashTowardsFourProjectilesLS) and the Ghost Boss miniboss's fire
 * trail are not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_FIREBALL_H
#define ROGUE_CASTLE_ENEMY_OBJ_FIREBALL_H

#include "EnemyObj.h"
#include "../../../DS2DEngine/Consts.h"

namespace RogueCastle
{

class EnemyObj_Fireball : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override
	{
		if (collisionResponseType != Consts::COLLISIONRESPONSE_TERRAIN)   /* it flies through the walls */
			EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
	}
	EnemyObj_Fireball(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_Fireball.cs lines 22-24, 46-48 (per difficulty). */
	float DashDelay = 0;
	float DashSpeed = 0;
	float DashDuration = 0;
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowProjectiles(LogicSet &ls, bool useBossProjectile);
	void ThrowStandingProjectile(bool useBossProjectile);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalNeoLB;
	float m_minibossFireTimeCounter = 0.6f;
	float m_minibossFireTime = 0.6f;
	float m_MinibossProjectileLifspan = 11;
	float m_MinibossProjectileLifspanNeo = 20;
	void ChangeFlameDirection();
	void TurnToPlayer();
};

} // namespace RogueCastle

#endif
