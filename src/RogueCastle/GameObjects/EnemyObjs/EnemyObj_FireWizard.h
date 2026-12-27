/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_FireWizard.cs:
 * the fire wizard hovers around the player and channels three fireballs
 * (the held summon grows over the head, then flies at the player). The
 * teleport LogicSet has weight 0 in the original and is not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_FIRE_WIZARD_H
#define ROGUE_CASTLE_ENEMY_OBJ_FIRE_WIZARD_H

#include "EnemyObj.h"

namespace RogueCastle
{

class ProjectileObj;

class EnemyObj_FireWizard : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override { WizardCollision(thisBox, otherBox, collisionResponseType); }
	EnemyObj_FireWizard(PlayerObj *target, EnemyDifficulty difficulty);
	~EnemyObj_FireWizard() override;
	void ResetState() override;
	void Kill(bool giveXP = true) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void SummonFireball();
	void CastFireball();
	void ResetFireball();
	void InitializeOne(EnemyDifficulty difficulty);

	ProjectileObj *m_fireballSummon = nullptr;   /* the held fireball */

	/* EnemyObj_FireWizard.cs lines 18, 19, 22, 25 (per difficulty). */
	float SpellDelay = 0.7f;
	float SpellInterval = 0.5f;
	Vector2 m_spellOffset = Vector2(40, -80);
	float MoveDuration = 1.0f;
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
	float TeleportDelay = 0.5f;
	float TeleportDuration = 1.0f;
};

} // namespace RogueCastle

#endif
