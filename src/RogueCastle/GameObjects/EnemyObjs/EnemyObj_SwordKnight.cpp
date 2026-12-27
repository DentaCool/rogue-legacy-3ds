/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_SwordKnight.cs. */
#include "EnemyObj_SwordKnight.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cstdlib>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_SwordKnight::EnemyObj_SwordKnight(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemySwordKnightIdle_Character", target, difficulty)
{
	Type = EnemyType::SwordKnight;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_SwordKnight.cs line 22), so they collapse into one. */
void EnemyObj_SwordKnight::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::SwordKnight_Miniboss_Name;
		MaxHealth = EnemyEV::SwordKnight_Miniboss_MaxHealth;
		Damage = EnemyEV::SwordKnight_Miniboss_Damage;
		XPValue = EnemyEV::SwordKnight_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::SwordKnight_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SwordKnight_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::SwordKnight_Miniboss_DropChance;
		Speed = EnemyEV::SwordKnight_Miniboss_Speed;
		TurnSpeed = EnemyEV::SwordKnight_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::SwordKnight_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::SwordKnight_Miniboss_Jump;
		CooldownTime = EnemyEV::SwordKnight_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::SwordKnight_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SwordKnight_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SwordKnight_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SwordKnight_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SwordKnight_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::SwordKnight_Miniboss_Scale.X, EnemyEV::SwordKnight_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SwordKnight_Miniboss_ProjectileScale.X, EnemyEV::SwordKnight_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SwordKnight_Miniboss_Tint.R, EnemyEV::SwordKnight_Miniboss_Tint.G, EnemyEV::SwordKnight_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::SwordKnight_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::SwordKnight_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::SwordKnight_Miniboss_EngageRadius;
		SlashDelay = 1.05f;   /* EnemyObj_SwordKnight.cs line 66 */
		break;
	case EXPERT:
		Name = EnemyEV::SwordKnight_Expert_Name;
		MaxHealth = EnemyEV::SwordKnight_Expert_MaxHealth;
		Damage = EnemyEV::SwordKnight_Expert_Damage;
		XPValue = EnemyEV::SwordKnight_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::SwordKnight_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SwordKnight_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::SwordKnight_Expert_DropChance;
		Speed = EnemyEV::SwordKnight_Expert_Speed;
		TurnSpeed = EnemyEV::SwordKnight_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::SwordKnight_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::SwordKnight_Expert_Jump;
		CooldownTime = EnemyEV::SwordKnight_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::SwordKnight_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SwordKnight_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SwordKnight_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SwordKnight_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SwordKnight_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::SwordKnight_Expert_Scale.X, EnemyEV::SwordKnight_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SwordKnight_Expert_ProjectileScale.X, EnemyEV::SwordKnight_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SwordKnight_Expert_Tint.R, EnemyEV::SwordKnight_Expert_Tint.G, EnemyEV::SwordKnight_Expert_Tint.B));
		MeleeRadius = EnemyEV::SwordKnight_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::SwordKnight_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::SwordKnight_Expert_EngageRadius;
		SlashDelay = 0.25f;
		TripleAttackSpeed = 500;
		break;
	case ADVANCED:
		Name = EnemyEV::SwordKnight_Advanced_Name;
		MaxHealth = EnemyEV::SwordKnight_Advanced_MaxHealth;
		Damage = EnemyEV::SwordKnight_Advanced_Damage;
		XPValue = EnemyEV::SwordKnight_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::SwordKnight_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SwordKnight_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::SwordKnight_Advanced_DropChance;
		Speed = EnemyEV::SwordKnight_Advanced_Speed;
		TurnSpeed = EnemyEV::SwordKnight_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::SwordKnight_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::SwordKnight_Advanced_Jump;
		CooldownTime = EnemyEV::SwordKnight_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::SwordKnight_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SwordKnight_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SwordKnight_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SwordKnight_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SwordKnight_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::SwordKnight_Advanced_Scale.X, EnemyEV::SwordKnight_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SwordKnight_Advanced_ProjectileScale.X, EnemyEV::SwordKnight_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SwordKnight_Advanced_Tint.R, EnemyEV::SwordKnight_Advanced_Tint.G, EnemyEV::SwordKnight_Advanced_Tint.B));
		MeleeRadius = EnemyEV::SwordKnight_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::SwordKnight_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::SwordKnight_Advanced_EngageRadius;
		SlashDelay = 0.25f;
		break;
	default: /* BASIC */
		Name = EnemyEV::SwordKnight_Basic_Name;
		MaxHealth = EnemyEV::SwordKnight_Basic_MaxHealth;
		Damage = EnemyEV::SwordKnight_Basic_Damage;
		XPValue = EnemyEV::SwordKnight_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::SwordKnight_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SwordKnight_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::SwordKnight_Basic_DropChance;
		Speed = EnemyEV::SwordKnight_Basic_Speed;
		TurnSpeed = EnemyEV::SwordKnight_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::SwordKnight_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::SwordKnight_Basic_Jump;
		CooldownTime = EnemyEV::SwordKnight_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::SwordKnight_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SwordKnight_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SwordKnight_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SwordKnight_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SwordKnight_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::SwordKnight_Basic_Scale.X, EnemyEV::SwordKnight_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SwordKnight_Basic_ProjectileScale.X, EnemyEV::SwordKnight_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SwordKnight_Basic_Tint.R, EnemyEV::SwordKnight_Basic_Tint.G, EnemyEV::SwordKnight_Basic_Tint.B));
		MeleeRadius = EnemyEV::SwordKnight_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::SwordKnight_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::SwordKnight_Basic_EngageRadius;
		SlashDelay = 0.25f;
		break;
	}
	ProjectileDamage = Damage;
	KnockBack = Vector2(EnemyEV::SwordKnight_Basic_KnockBack.X, EnemyEV::SwordKnight_Basic_KnockBack.Y);
}

void EnemyObj_SwordKnight::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_SwordKnight::UpdateEnemy(GameTime *)
{
	if (SpriteName() == "EnemySwordKnightWalk_Character")
	{
		FrameSound(0, 1, "KnightWalk1", "KnightWalk2");
		FrameSound(1, 6, "KnightWalk1", "KnightWalk2");
	}
}

bool EnemyObj_SwordKnight::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightWalk_Character", true, true));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(DelayLogicAction(1));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightWalk_Character", true, true));
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(DelayLogicAction(1));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.5f));
	LogicSet attackLS(this);
	attackLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackLS.AddAction(LockFaceDirectionLogicAction(true));
	attackLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackLS.AddAction(DelayLogicAction(SlashDelay));
	attackLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", false, false));
	attackLS.AddAction(LockFaceDirectionLogicAction(false));
	attackLS.Tag = LogicSetType_ATTACK;
	LogicSet attackTripleLS(this);
	attackTripleLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackTripleLS.AddAction(LockFaceDirectionLogicAction(true));
	attackTripleLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackTripleLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackTripleLS.AddAction(DelayLogicAction(SlashTripleDelay));
	attackTripleLS.AddAction(MoveDirectionLogicAction(TripleAttackSpeed));
	attackTripleLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 60.0f); }));
	attackTripleLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackTripleLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackTripleLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackTripleLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackTripleLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / EnemyEV::SwordKnight_Advanced_AnimationDelay); }));
	attackTripleLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", false, false));
	attackTripleLS.AddAction(LockFaceDirectionLogicAction(false));
	attackTripleLS.Tag = LogicSetType_ATTACK;
	ProjectileData projData(this);
	projData.SpriteName = "EnemySpearKnightWave_Sprite";
	projData.SourceAnchor = Vector2(60, 0);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(0, 0);
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	LogicSet attackAdvancedLS(this);
	attackAdvancedLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackAdvancedLS.AddAction(LockFaceDirectionLogicAction(true));
	attackAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackAdvancedLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackAdvancedLS.AddAction(DelayLogicAction(SlashDelay));
	attackAdvancedLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	attackAdvancedLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", false, false));
	attackAdvancedLS.AddAction(LockFaceDirectionLogicAction(false));
	attackAdvancedLS.Tag = LogicSetType_ATTACK;
	LogicSet attackTripleExpertLS(this);
	attackTripleExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackTripleExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	attackTripleExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackTripleExpertLS.AddAction(DelayLogicAction(SlashTripleDelay));
	attackTripleExpertLS.AddAction(MoveDirectionLogicAction(TripleAttackSpeed));
	attackTripleExpertLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 120.0f); }));
	attackTripleExpertLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackTripleExpertLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackTripleExpertLS.AddAction(Play3DSoundLogicAction({ "SwordKnight_Attack_v02" }));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleExpertLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackTripleExpertLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / EnemyEV::SwordKnight_Advanced_AnimationDelay); }));
	attackTripleExpertLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackTripleExpertLS.AddAction(FireProjectileLogicAction(projData));
	attackTripleExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackTripleExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", false, false));
	attackTripleExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	attackTripleExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet attackExpertLS(this);
	attackExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	attackExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightAttack_Character", false, false));
	attackExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackExpertLS.AddAction(DelayLogicAction(SlashDelay));
	attackExpertLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackExpertLS.AddAction(FireProjectileLogicAction(projData));
	attackExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	attackExpertLS.AddAction(ChangeSpriteLogicAction("EnemySwordKnightIdle_Character", false, false));
	attackExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	attackExpertLS.Tag = LogicSetType_ATTACK;
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackLS, attackTripleLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackLS, attackTripleExpertLS);
	m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalCooldownLB });
	switch (DifficultyType)
	{
	case BASIC:
		SetCooldownLogicBlock(m_generalCooldownLB, 14, 11, 75);
		break;
	case ADVANCED:
	case EXPERT:
		SetCooldownLogicBlock(m_generalCooldownLB, 40, 30, 30);
		break;
	case MINIBOSS:
		SetCooldownLogicBlock(m_generalCooldownLB, 100, 0, 0);
		break;
	default:
		break;
	}
	return true;
}

void EnemyObj_SwordKnight::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 0, 100);
		break;
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 15, 15, 70, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SwordKnight::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 0, 0, 65, 35);
		break;
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 60, 20, 20, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SwordKnight::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 0, 0, 0, 62, 38);
		break;
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 60, 20, 20, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SwordKnight::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 100, 0, 0, 0);
		break;
	default:
		break;
	}
}

} // namespace RogueCastle
