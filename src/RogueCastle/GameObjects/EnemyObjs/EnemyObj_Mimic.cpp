/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Mimic.cs. */
#include "EnemyObj_Mimic.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_Mimic::EnemyObj_Mimic(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyMimicIdle_Character", target, difficulty)
{
	/* EnemyObj_Mimic.cs line 310 (constructor). */
	Type = EnemyType::Mimic;
	OutlineWidth(0);   // line 314
	LockFlip = true;   /* line 183: it faces where it was placed until provoked */
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Mimic.cs line 28), so they collapse into one. */
void EnemyObj_Mimic::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Mimic_Miniboss_Name;
		MaxHealth = EnemyEV::Mimic_Miniboss_MaxHealth;
		Damage = EnemyEV::Mimic_Miniboss_Damage;
		XPValue = EnemyEV::Mimic_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Mimic_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Mimic_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Mimic_Miniboss_DropChance;
		Speed = EnemyEV::Mimic_Miniboss_Speed;
		TurnSpeed = EnemyEV::Mimic_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Mimic_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Mimic_Miniboss_Jump;
		CooldownTime = EnemyEV::Mimic_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Mimic_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Mimic_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Mimic_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Mimic_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Mimic_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Mimic_Miniboss_Scale.X, EnemyEV::Mimic_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Mimic_Miniboss_ProjectileScale.X, EnemyEV::Mimic_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Mimic_Miniboss_Tint.R, EnemyEV::Mimic_Miniboss_Tint.G, EnemyEV::Mimic_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Mimic_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Mimic_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Mimic_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Mimic_Miniboss_KnockBack.X, EnemyEV::Mimic_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Mimic_Expert_Name;
		MaxHealth = EnemyEV::Mimic_Expert_MaxHealth;
		Damage = EnemyEV::Mimic_Expert_Damage;
		XPValue = EnemyEV::Mimic_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Mimic_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Mimic_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Mimic_Expert_DropChance;
		Speed = EnemyEV::Mimic_Expert_Speed;
		TurnSpeed = EnemyEV::Mimic_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Mimic_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Mimic_Expert_Jump;
		CooldownTime = EnemyEV::Mimic_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Mimic_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Mimic_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Mimic_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Mimic_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Mimic_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Mimic_Expert_Scale.X, EnemyEV::Mimic_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Mimic_Expert_ProjectileScale.X, EnemyEV::Mimic_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Mimic_Expert_Tint.R, EnemyEV::Mimic_Expert_Tint.G, EnemyEV::Mimic_Expert_Tint.B));
		MeleeRadius = EnemyEV::Mimic_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Mimic_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Mimic_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Mimic_Expert_KnockBack.X, EnemyEV::Mimic_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Mimic_Advanced_Name;
		MaxHealth = EnemyEV::Mimic_Advanced_MaxHealth;
		Damage = EnemyEV::Mimic_Advanced_Damage;
		XPValue = EnemyEV::Mimic_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Mimic_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Mimic_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Mimic_Advanced_DropChance;
		Speed = EnemyEV::Mimic_Advanced_Speed;
		TurnSpeed = EnemyEV::Mimic_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Mimic_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Mimic_Advanced_Jump;
		CooldownTime = EnemyEV::Mimic_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Mimic_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Mimic_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Mimic_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Mimic_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Mimic_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Mimic_Advanced_Scale.X, EnemyEV::Mimic_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Mimic_Advanced_ProjectileScale.X, EnemyEV::Mimic_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Mimic_Advanced_Tint.R, EnemyEV::Mimic_Advanced_Tint.G, EnemyEV::Mimic_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Mimic_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Mimic_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Mimic_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Mimic_Advanced_KnockBack.X, EnemyEV::Mimic_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Mimic_Basic_Name;
		MaxHealth = EnemyEV::Mimic_Basic_MaxHealth;
		Damage = EnemyEV::Mimic_Basic_Damage;
		XPValue = EnemyEV::Mimic_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Mimic_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Mimic_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Mimic_Basic_DropChance;
		Speed = EnemyEV::Mimic_Basic_Speed;
		TurnSpeed = EnemyEV::Mimic_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Mimic_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Mimic_Basic_Jump;
		CooldownTime = EnemyEV::Mimic_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Mimic_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Mimic_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Mimic_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Mimic_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Mimic_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Mimic_Basic_Scale.X, EnemyEV::Mimic_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Mimic_Basic_ProjectileScale.X, EnemyEV::Mimic_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Mimic_Basic_Tint.R, EnemyEV::Mimic_Basic_Tint.G, EnemyEV::Mimic_Basic_Tint.B));
		MeleeRadius = EnemyEV::Mimic_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Mimic_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Mimic_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Mimic_Basic_KnockBack.X, EnemyEV::Mimic_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Mimic::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Mimic::InitializeLogic()
{
	LogicSet basicWarningLS(this);
	basicWarningLS.AddAction(ChangeSpriteLogicAction("EnemyMimicShake_Character",false, false));
	basicWarningLS.AddAction(PlayAnimationLogicAction(false));
	basicWarningLS.AddAction(ChangeSpriteLogicAction("EnemyMimicIdle_Character", true, false));
	basicWarningLS.AddAction(DelayLogicAction(3));
	LogicSet jumpTowardsLS(this);
	jumpTowardsLS.AddAction(GroundCheckLogicAction());
	jumpTowardsLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpTowardsLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpTowardsLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyMimicAttack_Character", true, true));
	jumpTowardsLS.AddAction(MoveDirectionLogicAction());
	jumpTowardsLS.AddAction(Play3DSoundLogicAction({ "Chest_Open_Large" }));
	jumpTowardsLS.AddAction(JumpLogicAction());
	jumpTowardsLS.AddAction(DelayLogicAction(0.3f));
	jumpTowardsLS.AddAction(GroundCheckLogicAction());
	m_generalBasicLB.AddLogicSet(basicWarningLS, jumpTowardsLS);
	AddLogicBlocks({ &m_generalBasicLB });
	return true;
}

void EnemyObj_Mimic::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		if (!m_isAttacking)
			RunLogicBlock(false, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(false, m_generalBasicLB, 0, 100);
		break;
	}
}

void EnemyObj_Mimic::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		if (!m_isAttacking)
			RunLogicBlock(false, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(false, m_generalBasicLB, 0, 100);
		break;
	}
}

void EnemyObj_Mimic::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		if (!m_isAttacking)
			RunLogicBlock(false, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(false, m_generalBasicLB, 0, 100);
		break;
	}
}

void EnemyObj_Mimic::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		if (!m_isAttacking)
			RunLogicBlock(false, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(false, m_generalBasicLB, 0, 100);
		break;
	}
}

void EnemyObj_Mimic::Provoke()
{
	if (m_isAttacking) return;
	StopLogic();
	m_isAttacking = true;
	LockFlip = false;
}

void EnemyObj_Mimic::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	Provoke();   /* line 283 */
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
}

void EnemyObj_Mimic::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* line 296: touching the hero wakes it */
	if (otherBox->PhysicsParent() == (IPhysicsObj *) m_target) Provoke();
	EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
}

void EnemyObj_Mimic::UpdateEnemy(GameTime *)
{
	if (SpriteName() == "EnemyMimicAttack_Character")
		FrameSound(0, 1, "Chest_Snap");
}

} // namespace RogueCastle
