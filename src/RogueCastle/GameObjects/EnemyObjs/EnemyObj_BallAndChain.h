/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_BallAndChain.cs:
 * the flail knight walks around with a spiked ball swinging around him
 * (a ProjectileObj orbiting (X, Bounds.Top); advanced and expert get a
 * second, faster ball). The chain links are visual only.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_BALL_AND_CHAIN_H
#define ROGUE_CASTLE_ENEMY_OBJ_BALL_AND_CHAIN_H

#include "EnemyObj.h"

namespace RogueCastle
{

class ProjectileObj;

class EnemyObj_BallAndChain : public EnemyObj
{
public:
	EnemyObj_BallAndChain(PlayerObj *target, EnemyDifficulty difficulty);
	~EnemyObj_BallAndChain() override;
	void ResetState() override;
	void Kill(bool giveXP = true) override;
	/* EndingRoomObj.cs line 262: the gallery hides the flail balls. */
	void HideBalls();

	void Draw(DS2DEngine::Camera2D *camera) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void TintArmour(Color colour);
	DS2DEngine::SpriteObj m_chain{"EnemyFlailKnightLink_Sprite"};
	void DrawChain(DS2DEngine::Camera2D *camera, float angle, float length, int links);

	void InitializeOne(EnemyDifficulty difficulty);

	ProjectileObj *m_ball = nullptr;       /* the swinging flail ball */
	ProjectileObj *m_ball2 = nullptr;      /* advanced/expert second ball */
	float m_ballAngle = 0;
	float m_actualChainRadius = 0;

	/* EnemyObj_BallAndChain.cs lines 20, 25, 32-34 (per difficulty). */
	float ChainSpeed = 2.5f;
	float ChainRadius = 260;
	float ChainSpeed2Modifier = 1.5f;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalCooldownLB;
};

} // namespace RogueCastle

#endif
