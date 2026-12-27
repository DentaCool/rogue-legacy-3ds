/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Skeleton.cs. */
#include "EnemyObj_Skeleton.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../ProjectileObj.h"
#include "../Player/PlayerObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cstdlib>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_Skeleton::EnemyObj_Skeleton(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemySkeletonIdle_Character", target, difficulty)
{
	/* EnemyObj_Skeleton.cs line 494. */
	Type = EnemyType::Skeleton;
}

void EnemyObj_Skeleton::InitializeEV()
{
	/* EnemyObj_Skeleton.cs line 24 (InitializeEV), per difficulty. */
	switch (DifficultyType)
	{
	case MINIBOSS:
		Name = EnemyEV::Skeleton_Miniboss_Name;
		MaxHealth = EnemyEV::Skeleton_Miniboss_MaxHealth;
		Damage = EnemyEV::Skeleton_Miniboss_Damage;
		XPValue = EnemyEV::Skeleton_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Skeleton_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Skeleton_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Skeleton_Miniboss_DropChance;
		Speed = EnemyEV::Skeleton_Miniboss_Speed;
		TurnSpeed = EnemyEV::Skeleton_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Skeleton_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Skeleton_Miniboss_Jump;
		CooldownTime = EnemyEV::Skeleton_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Skeleton_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Skeleton_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Skeleton_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Skeleton_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Skeleton_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Skeleton_Miniboss_Scale.X, EnemyEV::Skeleton_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Skeleton_Miniboss_ProjectileScale.X, EnemyEV::Skeleton_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Skeleton_Miniboss_Tint.R, EnemyEV::Skeleton_Miniboss_Tint.G, EnemyEV::Skeleton_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Skeleton_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Skeleton_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Skeleton_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Skeleton_Miniboss_KnockBack.X, EnemyEV::Skeleton_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Skeleton_Expert_Name;
		MaxHealth = EnemyEV::Skeleton_Expert_MaxHealth;
		Damage = EnemyEV::Skeleton_Expert_Damage;
		XPValue = EnemyEV::Skeleton_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Skeleton_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Skeleton_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Skeleton_Expert_DropChance;
		Speed = EnemyEV::Skeleton_Expert_Speed;
		TurnSpeed = EnemyEV::Skeleton_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Skeleton_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Skeleton_Expert_Jump;
		CooldownTime = EnemyEV::Skeleton_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Skeleton_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Skeleton_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Skeleton_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Skeleton_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Skeleton_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Skeleton_Expert_Scale.X, EnemyEV::Skeleton_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Skeleton_Expert_ProjectileScale.X, EnemyEV::Skeleton_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Skeleton_Expert_Tint.R, EnemyEV::Skeleton_Expert_Tint.G, EnemyEV::Skeleton_Expert_Tint.B));
		MeleeRadius = EnemyEV::Skeleton_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Skeleton_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Skeleton_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Skeleton_Expert_KnockBack.X, EnemyEV::Skeleton_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Skeleton_Advanced_Name;
		MaxHealth = EnemyEV::Skeleton_Advanced_MaxHealth;
		Damage = EnemyEV::Skeleton_Advanced_Damage;
		XPValue = EnemyEV::Skeleton_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Skeleton_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Skeleton_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Skeleton_Advanced_DropChance;
		Speed = EnemyEV::Skeleton_Advanced_Speed;
		TurnSpeed = EnemyEV::Skeleton_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Skeleton_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Skeleton_Advanced_Jump;
		CooldownTime = EnemyEV::Skeleton_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Skeleton_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Skeleton_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Skeleton_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Skeleton_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Skeleton_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Skeleton_Advanced_Scale.X, EnemyEV::Skeleton_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Skeleton_Advanced_ProjectileScale.X, EnemyEV::Skeleton_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Skeleton_Advanced_Tint.R, EnemyEV::Skeleton_Advanced_Tint.G, EnemyEV::Skeleton_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Skeleton_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Skeleton_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Skeleton_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Skeleton_Advanced_KnockBack.X, EnemyEV::Skeleton_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Skeleton_Basic_Name;
		MaxHealth = EnemyEV::Skeleton_Basic_MaxHealth;
		Damage = EnemyEV::Skeleton_Basic_Damage;
		XPValue = EnemyEV::Skeleton_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Skeleton_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Skeleton_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Skeleton_Basic_DropChance;
		Speed = EnemyEV::Skeleton_Basic_Speed;
		TurnSpeed = EnemyEV::Skeleton_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Skeleton_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Skeleton_Basic_Jump;
		CooldownTime = EnemyEV::Skeleton_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Skeleton_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Skeleton_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Skeleton_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Skeleton_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Skeleton_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Skeleton_Basic_Scale.X, EnemyEV::Skeleton_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Skeleton_Basic_ProjectileScale.X, EnemyEV::Skeleton_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Skeleton_Basic_Tint.R, EnemyEV::Skeleton_Basic_Tint.G, EnemyEV::Skeleton_Basic_Tint.B));
		MeleeRadius = EnemyEV::Skeleton_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Skeleton_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Skeleton_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Skeleton_Basic_KnockBack.X, EnemyEV::Skeleton_Basic_KnockBack.Y);
		break;
	}
}

bool EnemyObj_Skeleton::InitializeLogic()
{
	ProjectileData projData(this);
	projData.SpriteName = "BoneProjectile_Sprite";
	projData.SourceAnchor = Vector2(20, -20);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = true;
	projData.RotationSpeed = 10;
	projData.Damage = Damage;
	projData.Angle = Vector2(-72, -72);
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonWalk_Character", true, true));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(DelayLogicAction(0.2f, 0.75f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonWalk_Character", true, true));
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(DelayLogicAction(0.2f, 0.75f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.2f, 0.75f));
	LogicSet walkStopMiniBossLS(this);
	walkStopMiniBossLS.AddAction(StopAnimationLogicAction());
	walkStopMiniBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopMiniBossLS.AddAction(DelayLogicAction(0.5f, 1.0f));
	LogicSet throwBoneFarLS(this);
	throwBoneFarLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwBoneFarLS.AddAction(LockFaceDirectionLogicAction(true));
	throwBoneFarLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	throwBoneFarLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	throwBoneFarLS.AddAction(DelayLogicAction(AttackDelay));
	throwBoneFarLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	throwBoneFarLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneFarLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	throwBoneFarLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	throwBoneFarLS.AddAction(LockFaceDirectionLogicAction(false));
	throwBoneFarLS.Tag = LogicSetType_ATTACK;
	LogicSet throwBoneHighLS(this);
	throwBoneHighLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwBoneHighLS.AddAction(LockFaceDirectionLogicAction(true));
	throwBoneHighLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	throwBoneHighLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	throwBoneHighLS.AddAction(DelayLogicAction(AttackDelay));
	throwBoneHighLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	projData.Angle = Vector2(-85, -85);
	throwBoneHighLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneHighLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	throwBoneHighLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	throwBoneHighLS.AddAction(LockFaceDirectionLogicAction(false));
	throwBoneHighLS.Tag = LogicSetType_ATTACK;
	LogicSet jumpBoneFarLS(this);
	jumpBoneFarLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpBoneFarLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonJump_Character", false, false));
	jumpBoneFarLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	jumpBoneFarLS.AddAction(DelayLogicAction(JumpDelay));
	jumpBoneFarLS.AddAction(JumpLogicAction());
	jumpBoneFarLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpBoneFarLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	jumpBoneFarLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	jumpBoneFarLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	projData.Angle = Vector2(-72, -72);
	jumpBoneFarLS.AddAction(FireProjectileLogicAction(projData));
	jumpBoneFarLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	jumpBoneFarLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	jumpBoneFarLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpBoneFarLS.Tag = LogicSetType_ATTACK;
	LogicSet jumpBoneHighLS(this);
	jumpBoneHighLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpBoneHighLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonJump_Character", false, false));
	jumpBoneHighLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	jumpBoneHighLS.AddAction(DelayLogicAction(JumpDelay));
	jumpBoneHighLS.AddAction(JumpLogicAction());
	jumpBoneHighLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpBoneHighLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	jumpBoneHighLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	jumpBoneHighLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	projData.Angle = Vector2(-85, -85);
	jumpBoneHighLS.AddAction(FireProjectileLogicAction(projData));
	jumpBoneHighLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	jumpBoneHighLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	jumpBoneHighLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpBoneHighLS.Tag = LogicSetType_ATTACK;
	LogicSet throwBoneExpertLS(this);
	throwBoneExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwBoneExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	throwBoneExpertLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	throwBoneExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	throwBoneExpertLS.AddAction(DelayLogicAction(AttackDelay));
	throwBoneExpertLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	ThrowThreeProjectiles(throwBoneExpertLS);
	throwBoneExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End"), Parallel);
	throwBoneExpertLS.AddAction(DelayLogicAction(0.15f));
	ThrowThreeProjectiles(throwBoneExpertLS);
	throwBoneExpertLS.AddAction(DelayLogicAction(0.15f));
	ThrowThreeProjectiles(throwBoneExpertLS);
	throwBoneExpertLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	throwBoneExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	throwBoneExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet jumpBoneExpertLS(this);
	jumpBoneExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpBoneExpertLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonJump_Character", false, false));
	jumpBoneExpertLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	jumpBoneExpertLS.AddAction(DelayLogicAction(JumpDelay));
	jumpBoneExpertLS.AddAction(JumpLogicAction());
	jumpBoneExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpBoneExpertLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	jumpBoneExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	jumpBoneExpertLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	ThrowThreeProjectiles(jumpBoneExpertLS);
	jumpBoneExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End"), Parallel);
	jumpBoneExpertLS.AddAction(DelayLogicAction(0.15f));
	ThrowThreeProjectiles(jumpBoneExpertLS);
	jumpBoneExpertLS.AddAction(DelayLogicAction(0.15f));
	ThrowThreeProjectiles(jumpBoneExpertLS);
	jumpBoneExpertLS.AddAction(DelayLogicAction(0.2f, 0.4f));
	jumpBoneExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpBoneExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet throwBoneMiniBossLS(this);
	throwBoneMiniBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwBoneMiniBossLS.AddAction(LockFaceDirectionLogicAction(true));
	throwBoneMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	throwBoneMiniBossLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	throwBoneMiniBossLS.AddAction(DelayLogicAction(AttackDelay));
	projData.Angle = Vector2(-89, -35);
	projData.RotationSpeed = 8;
	projData.SourceAnchor = Vector2(5, -20);
	throwBoneMiniBossLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	throwBoneMiniBossLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	throwBoneMiniBossLS.AddAction(LockFaceDirectionLogicAction(false));
	throwBoneMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonIdle_Character", true, true));
	throwBoneMiniBossLS.AddAction(DelayLogicAction(0.40f, 0.90f));
	LogicSet throwBoneMiniBossRageLS(this);
	throwBoneMiniBossRageLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwBoneMiniBossRageLS.AddAction(LockFaceDirectionLogicAction(true));
	throwBoneMiniBossRageLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonAttack_Character", false, false));
	throwBoneMiniBossRageLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	throwBoneMiniBossRageLS.AddAction(DelayLogicAction(AttackDelay));
	throwBoneMiniBossRageLS.AddAction(Play3DSoundLogicAction({ "SkeletonHit1" }));
	throwBoneMiniBossRageLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossRageLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossRageLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossRageLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossRageLS.AddAction(FireProjectileLogicAction(projData));
	throwBoneMiniBossRageLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	throwBoneMiniBossRageLS.AddAction(LockFaceDirectionLogicAction(false));
	throwBoneMiniBossRageLS.AddAction(DelayLogicAction(0.15f, 0.35f));
	throwBoneMiniBossRageLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonIdle_Character", true, true));
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, throwBoneFarLS, throwBoneHighLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, throwBoneFarLS, throwBoneHighLS, jumpBoneFarLS, jumpBoneHighLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, throwBoneExpertLS, jumpBoneExpertLS);
	m_generalMiniBossLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopMiniBossLS, throwBoneMiniBossLS, throwBoneMiniBossRageLS);
	m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 30, 30, 40);
	return true;
}

void EnemyObj_Skeleton::ThrowThreeProjectiles(LogicSet &ls)
{
	ProjectileData projData(this);
	projData.SpriteName = "BoneProjectile_Sprite";
	projData.SourceAnchor = Vector2(20, -20);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = true;
	projData.RotationSpeed = 10;
	projData.Damage = Damage;
	projData.Angle = Vector2(-72, -72);
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Speed = Vector2(ProjectileSpeed - 350, ProjectileSpeed - 350);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Speed = Vector2(ProjectileSpeed + 350, ProjectileSpeed + 350);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Skeleton::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 10, 10, 0, 30, 50);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 10, 10, 0, 40, 40);
		break;
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 40, 40, 20, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Skeleton::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 10, 10, 0, 15, 15, 25, 25);
		break;
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 40, 40, 20, 0, 0, 0, 0);
		break;
	default:
		RunBasicLogic();
		break;
	}
}

void EnemyObj_Skeleton::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 15, 15, 0, 35, 35);
		break;
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 35, 35, 0, 0, 15);
		break;
	default:
		RunBasicLogic();
		break;
	}
}

void EnemyObj_Skeleton::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		if (m_levelScreen->CurrentRoom()->ActiveEnemies() > 1)
			RunLogicBlock(true, m_generalMiniBossLB, 0, 0, 10, 90, 0);
		else
		{
			RunLogicBlock(true, m_generalMiniBossLB, 0, 0, 10, 0, 90);
		}
		break;
	}
}

void EnemyObj_Skeleton::UpdateEnemy(GameTime *)
{
	/* the last one of a pack of champions turns red */
	if (DifficultyType == MINIBOSS && m_levelScreen->CurrentRoom()->ActiveEnemies() == 1)
		GetChildAt(0)->TextureColor(Color(185, 0, 15));
}

} // namespace RogueCastle
