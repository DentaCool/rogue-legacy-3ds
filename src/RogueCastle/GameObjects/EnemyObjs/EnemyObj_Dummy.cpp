/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Dummy.cs. */
#include "EnemyObj_Dummy.h"
#include "../../Types/EnemyType.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../../ImpactEffectPool.h"

namespace RogueCastle
{

EnemyObj_Dummy::EnemyObj_Dummy(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("Dummy_Character", target, difficulty)
{
	Type = EnemyType::Dummy;
}

void EnemyObj_Dummy::InitializeEV()
{
	Scale(Vector2(2.2f, 2.2f));
	AnimationDelay(1 / 60.0f);
	Speed = 200;
	MaxHealth = 999;
	EngageRadius = 30;
	ProjectileRadius = 20;
	MeleeRadius = 10;
	CooldownTime = 2;
	KnockBack = Vector2(1, 2);
	Damage = 25;
	AlwaysFaceTarget = false;
	CanFallOffLedges = false;
	XPValue = 2;
	CanBeKnockedBack = false;
	Name = "Training Dummy";
	IsWeightedFlag = false;
	LockFlip = true;
}

void EnemyObj_Dummy::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	ChangeSprite("DummySad_Character");
	PlayAnimation(false);
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
	CurrentHealth = MaxHealth;
	if (m_levelScreen != nullptr)
		m_levelScreen->Effects().WoodChipEffect(Vector2(X(), Bounds().Y + Bounds().Height / 2.0f));
}

} // namespace RogueCastle
