/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Knight.cs: the
 * corrupt knight patrols, closes in, then either charges with a spear
 * thrust or throws a spear wave. Probability tables and timings from the
 * original LogicBlocks.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_KNIGHT_H
#define ROGUE_CASTLE_ENEMY_OBJ_KNIGHT_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Knight : public EnemyObj
{
public:
	EnemyObj_Knight(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_Knight.cs line 19: the thrust timings per difficulty. */
	float AttackThrustDelay = 0.65f;
	float AttackThrustSpeed = 1850;
	float AttackThrustDuration = 0.4f;
	float AttackProjectileDelay = 0.35f;
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowThreeProjectiles(LogicSet &ls);
	void ThrowTwoProjectiles(LogicSet &ls);
	void ThrowRapidProjectiles(LogicSet &ls);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
	float AttackThrustDelayExpert = 0.65f;
	float AttackThrustSpeedExpert = 1750;
	float AttackThrustDurationExpert = 0.25f;
	float AttackProjectileExpertDelay = 0.425f;
	float AttackThrustDelayMiniBoss = 0.65f;
	float AttackThrustSpeedMiniBoss = 2300;
	float AttackThrustDurationMiniBoss = 0.25f;
	float AttackProjectileMinibossDelay = 0.5f;
	int m_dustLeft = 0;
	float m_dustTime = 0;
};

} // namespace RogueCastle

#endif
