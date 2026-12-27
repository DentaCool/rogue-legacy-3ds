/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_EarthWizard.cs:
 * the earth wizard channels under the player's feet and erupts a rock
 * spike there for SpellDuration. The miniboss (Alexander's Sol Mage in
 * the original mixes fire and ice casts too; the port gives it the earth
 * spike and the fireballs, the ice variant is left out).
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_EARTH_WIZARD_H
#define ROGUE_CASTLE_ENEMY_OBJ_EARTH_WIZARD_H

#include "EnemyObj.h"

namespace RogueCastle
{

class ProjectileObj;

class EnemyObj_EarthWizard : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override { WizardCollision(thisBox, otherBox, collisionResponseType); }
	void Draw(DS2DEngine::Camera2D *camera) override;
	EnemyObj_EarthWizard(PlayerObj *target, EnemyDifficulty difficulty);
	~EnemyObj_EarthWizard() override;
	void ResetState() override;
	void Kill(bool giveXP = true) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void CastFireball();
	void InitializeOne(EnemyDifficulty difficulty);

	/* EnemyObj_EarthWizard.cs lines 19, 20, 23, 24 (per difficulty). */
	float SpellDelay = 0.3f;
	float SpellDuration = 0.75f;
	float SpellFireDelay = 1.5f;
	float SpellFireInterval = 0.2f;
	Vector2 m_spellOffset = Vector2(40, -80);
	float MoveDuration = 1.0f;
	/* the original's logic */
	bool InitializeLogic() override;
	void SummonFireball();
	void ResetFireball();
	void SummonIceball();
	void ShatterIceball(int numIceballs);
	void ResetIceball();
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
	int SpellIceProjectileCount = 24;
	float TeleportDelay = 0.5f;
	float TeleportDuration = 1.0f;
	ProjectileObj *m_fireballSummon = nullptr, *m_iceballSummon = nullptr;
	Vector2 MiniBossFireballSize = Vector2(2.0f, 2.0f), MiniBossIceSize = Vector2(1.5f, 1.5f);
	/* The two portals: over its hand, and on the ground under the hero */
	struct Portal
	{
		DS2DEngine::SpriteObj sprite{"WizardEarthSpellCast_Sprite"};
		float time = 1, scale = 1;
		Vector2 from;
		bool opening = false;
		void Open(float to) { time = 0; scale = to; opening = true; sprite.Scale(Vector2()); }
		void Close() { if (sprite.ScaleX() != 0) { time = 0; opening = false; from = sprite.Scale(); } }
		void Update(float elapsed);
	} m_earthSummonIn, m_earthSummonOut;
	/* The spike, from the ground */
	ProjectileObj *m_earthProjectile = nullptr;
	float m_earthTimer = 0;       /* until CancelEarthSpell */
	void CancelEarthSpell();
	void CancelEarthSpellIn() { m_earthSummonIn.Close(); }
	void CastEarthSpellIn();
	void CastEarthSpellOut();
	void CastEarthSpell();
	void DropSpike();
};

} // namespace RogueCastle

#endif
