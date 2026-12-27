/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Ninja.cs. */
#include "EnemyObj_Ninja.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../TerrainObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include <cmath>
#include <cstdlib>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Ninja::EnemyObj_Ninja(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyNinjaIdle_Character", target, difficulty)
{
	Type = EnemyType::Ninja;
	/* The C# also builds the log decoy and smoke sprites (visuals only,
	 * not ported: they are not in the loaded sheets). */
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Ninja.cs line 24), so they collapse into one. */
void EnemyObj_Ninja::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Ninja_Miniboss_Name;
		MaxHealth = EnemyEV::Ninja_Miniboss_MaxHealth;
		Damage = EnemyEV::Ninja_Miniboss_Damage;
		XPValue = EnemyEV::Ninja_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Ninja_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Ninja_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Ninja_Miniboss_DropChance;
		Speed = EnemyEV::Ninja_Miniboss_Speed;
		TurnSpeed = EnemyEV::Ninja_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Ninja_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Ninja_Miniboss_Jump;
		CooldownTime = EnemyEV::Ninja_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Ninja_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Ninja_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Ninja_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Ninja_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Ninja_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Ninja_Miniboss_Scale.X, EnemyEV::Ninja_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Ninja_Miniboss_ProjectileScale.X, EnemyEV::Ninja_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Ninja_Miniboss_Tint.R, EnemyEV::Ninja_Miniboss_Tint.G, EnemyEV::Ninja_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Ninja_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Ninja_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Ninja_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Ninja_Miniboss_KnockBack.X, EnemyEV::Ninja_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Ninja_Expert_Name;
		MaxHealth = EnemyEV::Ninja_Expert_MaxHealth;
		Damage = EnemyEV::Ninja_Expert_Damage;
		XPValue = EnemyEV::Ninja_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Ninja_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Ninja_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Ninja_Expert_DropChance;
		Speed = EnemyEV::Ninja_Expert_Speed;
		TurnSpeed = EnemyEV::Ninja_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Ninja_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Ninja_Expert_Jump;
		CooldownTime = EnemyEV::Ninja_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Ninja_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Ninja_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Ninja_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Ninja_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Ninja_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Ninja_Expert_Scale.X, EnemyEV::Ninja_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Ninja_Expert_ProjectileScale.X, EnemyEV::Ninja_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Ninja_Expert_Tint.R, EnemyEV::Ninja_Expert_Tint.G, EnemyEV::Ninja_Expert_Tint.B));
		MeleeRadius = EnemyEV::Ninja_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Ninja_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Ninja_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Ninja_Expert_KnockBack.X, EnemyEV::Ninja_Expert_KnockBack.Y);
		ChanceToTeleport = 0.65f;   /* line 112 */
		break;
	case ADVANCED:
		Name = EnemyEV::Ninja_Advanced_Name;
		MaxHealth = EnemyEV::Ninja_Advanced_MaxHealth;
		Damage = EnemyEV::Ninja_Advanced_Damage;
		XPValue = EnemyEV::Ninja_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Ninja_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Ninja_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Ninja_Advanced_DropChance;
		Speed = EnemyEV::Ninja_Advanced_Speed;
		TurnSpeed = EnemyEV::Ninja_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Ninja_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Ninja_Advanced_Jump;
		CooldownTime = EnemyEV::Ninja_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Ninja_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Ninja_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Ninja_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Ninja_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Ninja_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Ninja_Advanced_Scale.X, EnemyEV::Ninja_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Ninja_Advanced_ProjectileScale.X, EnemyEV::Ninja_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Ninja_Advanced_Tint.R, EnemyEV::Ninja_Advanced_Tint.G, EnemyEV::Ninja_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Ninja_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Ninja_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Ninja_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Ninja_Advanced_KnockBack.X, EnemyEV::Ninja_Advanced_KnockBack.Y);
		ChanceToTeleport = 0.50f;   /* line 151 */
		break;
	default: /* BASIC */
		Name = EnemyEV::Ninja_Basic_Name;
		MaxHealth = EnemyEV::Ninja_Basic_MaxHealth;
		Damage = EnemyEV::Ninja_Basic_Damage;
		XPValue = EnemyEV::Ninja_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Ninja_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Ninja_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Ninja_Basic_DropChance;
		Speed = EnemyEV::Ninja_Basic_Speed;
		TurnSpeed = EnemyEV::Ninja_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Ninja_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Ninja_Basic_Jump;
		CooldownTime = EnemyEV::Ninja_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Ninja_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Ninja_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Ninja_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Ninja_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Ninja_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Ninja_Basic_Scale.X, EnemyEV::Ninja_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Ninja_Basic_ProjectileScale.X, EnemyEV::Ninja_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Ninja_Basic_Tint.R, EnemyEV::Ninja_Basic_Tint.G, EnemyEV::Ninja_Basic_Tint.B));
		MeleeRadius = EnemyEV::Ninja_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Ninja_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Ninja_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Ninja_Basic_KnockBack.X, EnemyEV::Ninja_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Ninja::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Ninja::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaRun_Character", true, true));
	walkTowardsLS.AddAction(PlayAnimationLogicAction(true));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(DelayLogicAction(0.25f, 0.85f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaRun_Character", true, true));
	walkAwayLS.AddAction(PlayAnimationLogicAction(true));
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(DelayLogicAction(0.25f, 0.85f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaIdle_Character", true, true));
	walkStopLS.AddAction(StopAnimationLogicAction());
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.25f, 0.85f));
	ProjectileData projData(this);
	projData.SpriteName = "ShurikenProjectile1_Sprite";
	projData.SourceAnchor = Vector2(15,0);
	projData.Target = m_target;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.RotationSpeed = 20;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	LogicSet basicThrowShurikenLS(this);
	basicThrowShurikenLS.AddAction(MoveLogicAction(m_target, true, 0));
	basicThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaIdle_Character", true, true));
	basicThrowShurikenLS.AddAction(DelayLogicAction(PauseBeforeProjectile));
	basicThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaThrow_Character", false, false));
	basicThrowShurikenLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	basicThrowShurikenLS.AddAction(Play3DSoundLogicAction({ "Ninja_ThrowStar_01", "Ninja_ThrowStar_02", "Ninja_ThrowStar_03" }));
	basicThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	basicThrowShurikenLS.AddAction(PlayAnimationLogicAction(4, 5, false));
	basicThrowShurikenLS.AddAction(DelayLogicAction(PauseAfterProjectile));
	basicThrowShurikenLS.Tag = LogicSetType_ATTACK;
	LogicSet advancedThrowShurikenLS(this);
	advancedThrowShurikenLS.AddAction(MoveLogicAction(m_target, true, 0));
	advancedThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaIdle_Character", true, true));
	advancedThrowShurikenLS.AddAction(DelayLogicAction(PauseBeforeProjectile));
	advancedThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaThrow_Character", false, false));
	advancedThrowShurikenLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	advancedThrowShurikenLS.AddAction(Play3DSoundLogicAction({ "Ninja_ThrowStar_01", "Ninja_ThrowStar_02", "Ninja_ThrowStar_03" }));
	advancedThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = -10;
	advancedThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = 10;
	advancedThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	advancedThrowShurikenLS.AddAction(PlayAnimationLogicAction(4, 5, false));
	advancedThrowShurikenLS.AddAction(DelayLogicAction(PauseAfterProjectile));
	advancedThrowShurikenLS.Tag = LogicSetType_ATTACK;
	LogicSet expertThrowShurikenLS(this);
	expertThrowShurikenLS.AddAction(MoveLogicAction(m_target, true, 0));
	expertThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaIdle_Character", true, true));
	expertThrowShurikenLS.AddAction(DelayLogicAction(PauseBeforeProjectile));
	expertThrowShurikenLS.AddAction(ChangeSpriteLogicAction("EnemyNinjaThrow_Character", false, false));
	expertThrowShurikenLS.AddAction(PlayAnimationLogicAction(1, 3, false));
	expertThrowShurikenLS.AddAction(Play3DSoundLogicAction({ "Ninja_ThrowStar_01", "Ninja_ThrowStar_02", "Ninja_ThrowStar_03" }));
	projData.AngleOffset = 0;
	expertThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = -5;
	expertThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = 5;
	expertThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = -25;
	expertThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	projData.AngleOffset = 25;
	expertThrowShurikenLS.AddAction(FireProjectileLogicAction(projData));
	expertThrowShurikenLS.AddAction(PlayAnimationLogicAction(4, 5, false));
	expertThrowShurikenLS.AddAction(DelayLogicAction(PauseAfterProjectile));
	expertThrowShurikenLS.Tag = LogicSetType_ATTACK;
	/* The teleport on a hit never happens in the shipped game: it needs
	 * m_closestCeiling, only set inside that very branch (line 439) */
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, basicThrowShurikenLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, advancedThrowShurikenLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, expertThrowShurikenLS);
	m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 50, 50, 0);
	return true;
}

void EnemyObj_Ninja::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 40, 30, 0, 30);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 65, 35, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 50, 50, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Ninja::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 40, 30, 0, 30);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 65, 35, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 50, 50, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Ninja::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 40, 30, 0, 30);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 65, 35, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 50, 50, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Ninja::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 40, 30, 0, 30);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 65, 35, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 50, 50, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Ninja::UpdateEnemy(GameTime *)
{
	/* Line 352: the ninja never leaves through the room's top. */
	if (Y() < m_levelScreen->CurrentRoom()->Y())
		Y(m_levelScreen->CurrentRoom()->Y());
}

} // namespace RogueCastle
