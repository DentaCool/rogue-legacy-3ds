/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Plant.cs. */
#include "EnemyObj_Plant.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cmath>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Plant::EnemyObj_Plant(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyPlantIdle_Character", target, difficulty)
{
	Type = EnemyType::Plant;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Plant.cs line 34), so they collapse into one. */
void EnemyObj_Plant::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Plant_Miniboss_Name;
		MaxHealth = EnemyEV::Plant_Miniboss_MaxHealth;
		Damage = EnemyEV::Plant_Miniboss_Damage;
		XPValue = EnemyEV::Plant_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Plant_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Plant_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Plant_Miniboss_DropChance;
		Speed = EnemyEV::Plant_Miniboss_Speed;
		TurnSpeed = EnemyEV::Plant_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Plant_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Plant_Miniboss_Jump;
		CooldownTime = EnemyEV::Plant_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Plant_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Plant_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Plant_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Plant_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Plant_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Plant_Miniboss_Scale.X, EnemyEV::Plant_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Plant_Miniboss_ProjectileScale.X, EnemyEV::Plant_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Plant_Miniboss_Tint.R, EnemyEV::Plant_Miniboss_Tint.G, EnemyEV::Plant_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Plant_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Plant_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Plant_Miniboss_EngageRadius;
		KnockBack = Vector2(EnemyEV::Plant_Miniboss_KnockBack.X, EnemyEV::Plant_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Plant_Expert_Name;
		MaxHealth = EnemyEV::Plant_Expert_MaxHealth;
		Damage = EnemyEV::Plant_Expert_Damage;
		XPValue = EnemyEV::Plant_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Plant_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Plant_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Plant_Expert_DropChance;
		Speed = EnemyEV::Plant_Expert_Speed;
		TurnSpeed = EnemyEV::Plant_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Plant_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Plant_Expert_Jump;
		CooldownTime = EnemyEV::Plant_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Plant_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Plant_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Plant_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Plant_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Plant_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Plant_Expert_Scale.X, EnemyEV::Plant_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Plant_Expert_ProjectileScale.X, EnemyEV::Plant_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Plant_Expert_Tint.R, EnemyEV::Plant_Expert_Tint.G, EnemyEV::Plant_Expert_Tint.B));
		MeleeRadius = EnemyEV::Plant_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Plant_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Plant_Expert_EngageRadius;
		KnockBack = Vector2(EnemyEV::Plant_Expert_KnockBack.X, EnemyEV::Plant_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Plant_Advanced_Name;
		MaxHealth = EnemyEV::Plant_Advanced_MaxHealth;
		Damage = EnemyEV::Plant_Advanced_Damage;
		XPValue = EnemyEV::Plant_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Plant_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Plant_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Plant_Advanced_DropChance;
		Speed = EnemyEV::Plant_Advanced_Speed;
		TurnSpeed = EnemyEV::Plant_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Plant_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Plant_Advanced_Jump;
		CooldownTime = EnemyEV::Plant_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Plant_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Plant_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Plant_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Plant_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Plant_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Plant_Advanced_Scale.X, EnemyEV::Plant_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Plant_Advanced_ProjectileScale.X, EnemyEV::Plant_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Plant_Advanced_Tint.R, EnemyEV::Plant_Advanced_Tint.G, EnemyEV::Plant_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Plant_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Plant_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Plant_Advanced_EngageRadius;
		KnockBack = Vector2(EnemyEV::Plant_Advanced_KnockBack.X, EnemyEV::Plant_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Plant_Basic_Name;
		MaxHealth = EnemyEV::Plant_Basic_MaxHealth;
		Damage = EnemyEV::Plant_Basic_Damage;
		XPValue = EnemyEV::Plant_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Plant_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Plant_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Plant_Basic_DropChance;
		Speed = EnemyEV::Plant_Basic_Speed;
		TurnSpeed = EnemyEV::Plant_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Plant_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Plant_Basic_Jump;
		CooldownTime = EnemyEV::Plant_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Plant_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Plant_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Plant_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Plant_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Plant_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Plant_Basic_Scale.X, EnemyEV::Plant_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Plant_Basic_ProjectileScale.X, EnemyEV::Plant_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Plant_Basic_Tint.R, EnemyEV::Plant_Basic_Tint.G, EnemyEV::Plant_Basic_Tint.B));
		MeleeRadius = EnemyEV::Plant_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Plant_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Plant_Basic_EngageRadius;
		KnockBack = Vector2(EnemyEV::Plant_Basic_KnockBack.X, EnemyEV::Plant_Basic_KnockBack.Y);
		break;
	}
	ProjectileDamage = Damage;
}

void EnemyObj_Plant::InitializeEV()
{
	InitializeOne(DifficultyType);
	if (NumChildren() > 1)   /* EnemyObj_Plant.cs line 178 */
		GetChildAt(1)->TextureColor(Color(201, 59, 136));
}

bool EnemyObj_Plant::InitializeLogic()
{
	ProjectileData projData(this);
	projData.SpriteName = "PlantProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = true;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	LogicSet spitProjectileLS(this);
	spitProjectileLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Squirm_01", "Enemy_Venus_Squirm_02", "Enemy_Venus_Squirm_03" }));
	spitProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantAttack_Character", false, false));
	spitProjectileLS.AddAction(PlayAnimationLogicAction(1, TotalFrames() - 1));
	spitProjectileLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Attack_01" }));
	projData.Angle = Vector2(-90, -90);
	spitProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	spitProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-105, -105);
	spitProjectileLS.AddAction(FireProjectileLogicAction(projData));
	spitProjectileLS.AddAction(PlayAnimationLogicAction(TotalFrames() - 1, TotalFrames()));
	spitProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	spitProjectileLS.Tag = LogicSetType_ATTACK;
	LogicSet spitAdvancedProjectileLS(this);
	spitAdvancedProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantAttack_Character", false, false));
	spitAdvancedProjectileLS.AddAction(PlayAnimationLogicAction(1, TotalFrames() - 1));
	spitAdvancedProjectileLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Attack_01" }));
	projData.Angle = Vector2(-60, -60);
	spitAdvancedProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	spitAdvancedProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	spitAdvancedProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-105, -105);
	spitAdvancedProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-120, -120);
	spitAdvancedProjectileLS.AddAction(FireProjectileLogicAction(projData));
	spitAdvancedProjectileLS.AddAction(PlayAnimationLogicAction(TotalFrames() - 1, TotalFrames()));
	spitAdvancedProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	spitAdvancedProjectileLS.Tag = LogicSetType_ATTACK;
	LogicSet spitExpertProjectileLS(this);
	spitExpertProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantAttack_Character", false, false));
	spitExpertProjectileLS.AddAction(PlayAnimationLogicAction(1, TotalFrames() - 1));
	spitExpertProjectileLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Attack_01" }));
	projData.Angle = Vector2(-45, -45);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-60, -60);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-85, -85);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-95, -95);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-105, -105);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-120, -120);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-135, -135);
	spitExpertProjectileLS.AddAction(FireProjectileLogicAction(projData));
	spitExpertProjectileLS.AddAction(PlayAnimationLogicAction(TotalFrames() - 1, TotalFrames()));
	spitExpertProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	spitExpertProjectileLS.Tag = LogicSetType_ATTACK;
	LogicSet spitMinibossProjectileLS(this);
	spitMinibossProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantAttack_Character", false, false));
	spitMinibossProjectileLS.AddAction(PlayAnimationLogicAction(1, TotalFrames() - 1));
	spitMinibossProjectileLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Attack_01" }));
	projData.Angle = Vector2(-60, -60);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-87, -87);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-93, -93);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-105, -105);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-120, -120);
	spitMinibossProjectileLS.AddAction(FireProjectileLogicAction(projData));
	spitMinibossProjectileLS.AddAction(PlayAnimationLogicAction(TotalFrames() - 1, TotalFrames()));
	spitMinibossProjectileLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	spitMinibossProjectileLS.Tag = LogicSetType_ATTACK;
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.25f));
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Squirm_01", "Enemy_Venus_Squirm_02", "Enemy_Venus_Squirm_03", "Blank", "Blank", "Blank" }));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(DelayLogicAction(0.25f, 0.45f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Squirm_01", "Enemy_Venus_Squirm_02", "Enemy_Venus_Squirm_03", "Blank", "Blank", "Blank" }));
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(DelayLogicAction(0.25f, 0.45f));
	LogicSet walkStopMiniBossLS(this);
	walkStopMiniBossLS.AddAction(Play3DSoundLogicAction({ "Enemy_Venus_Squirm_01", "Enemy_Venus_Squirm_02", "Enemy_Venus_Squirm_03", "Blank", "Blank", "Blank" }));
	walkStopMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemyPlantIdle_Character", true, true));
	walkStopMiniBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopMiniBossLS.AddAction(DelayLogicAction(0.25f, 0.45f));
	m_generalBasicLB.AddLogicSet(spitProjectileLS);
	m_generalAdvancedLB.AddLogicSet(spitAdvancedProjectileLS);
	m_generalExpertLB.AddLogicSet(spitExpertProjectileLS);
	m_generalMiniBossLB.AddLogicSet(spitMinibossProjectileLS);
	m_generalCooldownLB.AddLogicSet(walkStopLS);
	m_generalCooldownExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopMiniBossLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB, &m_generalCooldownExpertLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 100);
	if (DifficultyType == MINIBOSS)
		SetCooldownLogicBlock(m_generalCooldownExpertLB, 50, 50, 0);
	return true;
}

void EnemyObj_Plant::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 100);
		break;
	case STATE_WANDER:
	default:
		break;
	}
}

void EnemyObj_Plant::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 100);
		break;
	case STATE_WANDER:
	default:
		break;
	}
}

void EnemyObj_Plant::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 100);
		break;
	case STATE_WANDER:
	default:
		break;
	}
}

void EnemyObj_Plant::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalMiniBossLB, 100);
		break;
	default:
		break;
	}
}

} // namespace RogueCastle
