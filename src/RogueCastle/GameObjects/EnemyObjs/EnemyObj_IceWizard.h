/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_IceWizard.cs:
 * the ice wizard channels a growing iceball and shatters it into shards
 * radiating all around (random angles for the Expert, in eight waves).
 * Like the fire wizard, its teleport set has weight 0 and is not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_ICE_WIZARD_H
#define ROGUE_CASTLE_ENEMY_OBJ_ICE_WIZARD_H

#include "EnemyObj.h"

namespace RogueCastle
{

class ProjectileObj;

class EnemyObj_IceWizard : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override { WizardCollision(thisBox, otherBox, collisionResponseType); }
	EnemyObj_IceWizard(PlayerObj *target, EnemyDifficulty difficulty);
	~EnemyObj_IceWizard() override;
	void ResetState() override;
	void Kill(bool giveXP = true) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void SummonIceball();
	void ShatterIceball(int numIceballs);
	void ResetIceball();
	void InitializeOne(EnemyDifficulty difficulty);

	ProjectileObj *m_iceballSummon = nullptr;   /* the held iceball */

	/* EnemyObj_IceWizard.cs lines 17, 20, 22 (per difficulty). */
	float SpellDelay = 0.8f;
	int SpellProjectileCount = 7;
	Vector2 m_spellOffset = Vector2(40, -80);
	float MoveDuration = 1.0f;
	/* the original's logic */
	bool InitializeLogic() override;
	void ShatterExpertIceball(int numIceballs);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalCooldownLB;
	float TeleportDelay = 0.5f;
	float TeleportDuration = 1.0f;
	Vector2 IceScale = Vector2(1, 1);
};

} // namespace RogueCastle

#endif
