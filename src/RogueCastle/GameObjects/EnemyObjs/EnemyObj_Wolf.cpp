/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Wolf.cs. */
#include "EnemyObj_Wolf.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_Wolf::EnemyObj_Wolf(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyWargIdle_Character", target, difficulty)
{
	Type = EnemyType::Wolf;
	InitialLogicDelay(1);   /* line 64 */
	m_startDelayCounter = m_startDelay;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Wolf.cs line 23), so they collapse into one. */
void EnemyObj_Wolf::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Wolf_Miniboss_Name;
		MaxHealth = EnemyEV::Wolf_Miniboss_MaxHealth;
		Damage = EnemyEV::Wolf_Miniboss_Damage;
		XPValue = EnemyEV::Wolf_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Wolf_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Wolf_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Wolf_Miniboss_DropChance;
		Speed = EnemyEV::Wolf_Miniboss_Speed;
		TurnSpeed = EnemyEV::Wolf_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Wolf_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Wolf_Miniboss_Jump;
		CooldownTime = EnemyEV::Wolf_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Wolf_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Wolf_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Wolf_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Wolf_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Wolf_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Wolf_Miniboss_Scale.X, EnemyEV::Wolf_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Wolf_Miniboss_ProjectileScale.X, EnemyEV::Wolf_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Wolf_Miniboss_Tint.R, EnemyEV::Wolf_Miniboss_Tint.G, EnemyEV::Wolf_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Wolf_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Wolf_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Wolf_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Wolf_Miniboss_KnockBack.X, EnemyEV::Wolf_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Wolf_Expert_Name;
		MaxHealth = EnemyEV::Wolf_Expert_MaxHealth;
		Damage = EnemyEV::Wolf_Expert_Damage;
		XPValue = EnemyEV::Wolf_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Wolf_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Wolf_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Wolf_Expert_DropChance;
		Speed = EnemyEV::Wolf_Expert_Speed;
		TurnSpeed = EnemyEV::Wolf_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Wolf_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Wolf_Expert_Jump;
		CooldownTime = EnemyEV::Wolf_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Wolf_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Wolf_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Wolf_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Wolf_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Wolf_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Wolf_Expert_Scale.X, EnemyEV::Wolf_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Wolf_Expert_ProjectileScale.X, EnemyEV::Wolf_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Wolf_Expert_Tint.R, EnemyEV::Wolf_Expert_Tint.G, EnemyEV::Wolf_Expert_Tint.B));
		MeleeRadius = EnemyEV::Wolf_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Wolf_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Wolf_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Wolf_Expert_KnockBack.X, EnemyEV::Wolf_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Wolf_Advanced_Name;
		MaxHealth = EnemyEV::Wolf_Advanced_MaxHealth;
		Damage = EnemyEV::Wolf_Advanced_Damage;
		XPValue = EnemyEV::Wolf_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Wolf_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Wolf_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Wolf_Advanced_DropChance;
		Speed = EnemyEV::Wolf_Advanced_Speed;
		TurnSpeed = EnemyEV::Wolf_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Wolf_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Wolf_Advanced_Jump;
		CooldownTime = EnemyEV::Wolf_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Wolf_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Wolf_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Wolf_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Wolf_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Wolf_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Wolf_Advanced_Scale.X, EnemyEV::Wolf_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Wolf_Advanced_ProjectileScale.X, EnemyEV::Wolf_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Wolf_Advanced_Tint.R, EnemyEV::Wolf_Advanced_Tint.G, EnemyEV::Wolf_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Wolf_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Wolf_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Wolf_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Wolf_Advanced_KnockBack.X, EnemyEV::Wolf_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Wolf_Basic_Name;
		MaxHealth = EnemyEV::Wolf_Basic_MaxHealth;
		Damage = EnemyEV::Wolf_Basic_Damage;
		XPValue = EnemyEV::Wolf_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Wolf_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Wolf_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Wolf_Basic_DropChance;
		Speed = EnemyEV::Wolf_Basic_Speed;
		TurnSpeed = EnemyEV::Wolf_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Wolf_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Wolf_Basic_Jump;
		CooldownTime = EnemyEV::Wolf_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Wolf_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Wolf_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Wolf_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Wolf_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Wolf_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Wolf_Basic_Scale.X, EnemyEV::Wolf_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Wolf_Basic_ProjectileScale.X, EnemyEV::Wolf_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Wolf_Basic_Tint.R, EnemyEV::Wolf_Basic_Tint.G, EnemyEV::Wolf_Basic_Tint.B));
		MeleeRadius = EnemyEV::Wolf_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Wolf_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Wolf_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Wolf_Basic_KnockBack.X, EnemyEV::Wolf_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Wolf::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Wolf::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(LockFaceDirectionLogicAction(false));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(LockFaceDirectionLogicAction(true));
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyWargRun_Character", true, true));
	walkTowardsLS.AddAction(RunFunctionLogicAction([this] { Chasing = true; }));
	walkTowardsLS.AddAction(DelayLogicAction(1.0f));
	LogicSet stopWalkLS(this);
	stopWalkLS.AddAction(LockFaceDirectionLogicAction(false));
	stopWalkLS.AddAction(MoveLogicAction(m_target, true, 0));
	stopWalkLS.AddAction(ChangeSpriteLogicAction("EnemyWargIdle_Character", true, true));
	stopWalkLS.AddAction(RunFunctionLogicAction([this] { Chasing = false; }));
	stopWalkLS.AddAction(DelayLogicAction(1.0f));
	LogicSet jumpLS(this);
	jumpLS.AddAction(GroundCheckLogicAction());
	jumpLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpLS.AddAction(Play3DSoundLogicAction({ "Wolf_Attack" }));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyWargPounce_Character", true, true));
	jumpLS.AddAction(DelayLogicAction(PounceDelay));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyWargJump_Character", false, false));
	jumpLS.AddAction(PlayAnimationLogicAction("Start", "Windup"));
	jumpLS.AddAction(MoveDirectionLogicAction());
	jumpLS.AddAction(JumpLogicAction());
	jumpLS.AddAction(PlayAnimationLogicAction("Attack", "End"));
	jumpLS.AddAction(GroundCheckLogicAction());
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyWargIdle_Character", true, true));
	jumpLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpLS.AddAction(DelayLogicAction(PounceLandDelay));
	LogicSet wolfHit(this);
	wolfHit.AddAction(ChangeSpriteLogicAction("EnemyWargHit_Character", false, false));
	wolfHit.AddAction(DelayLogicAction(0.2f));
	wolfHit.AddAction(GroundCheckLogicAction());
	m_generalBasicLB.AddLogicSet(walkTowardsLS, stopWalkLS, jumpLS);
	m_wolfHitLB.AddLogicSet(wolfHit);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalCooldownLB, &m_wolfHitLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 40, 40, 20);
	return true;
}

void EnemyObj_Wolf::RunBasicLogic()
{
	if (m_startDelayCounter <= 0)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			if (m_target->Y() < Y() - m_target->Height())
				RunLogicBlock(false, m_generalBasicLB, 0, 0, 100);
			else
				RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
			break;
		case STATE_ENGAGE:
			if (!Chasing)
				RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
			break;
		case STATE_WANDER:
			if (Chasing)
				RunLogicBlock(false, m_generalBasicLB, 0, 100, 0);
			break;
		default:
			break;
		}
	}
}

void EnemyObj_Wolf::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		if (m_target->Y() < Y() - m_target->Height())
			RunLogicBlock(false, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_ENGAGE:
		if (!Chasing)
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_WANDER:
		if (Chasing)
			RunLogicBlock(false, m_generalBasicLB, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Wolf::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		if (m_target->Y() < Y() - m_target->Height())
			RunLogicBlock(false, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_ENGAGE:
		if (!Chasing)
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_WANDER:
		if (Chasing)
			RunLogicBlock(false, m_generalBasicLB, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Wolf::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		if (m_target->Y() < Y() - m_target->Height())
			RunLogicBlock(false, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_ENGAGE:
		if (!Chasing)
			RunLogicBlock(false, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_WANDER:
		if (Chasing)
			RunLogicBlock(false, m_generalBasicLB, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Wolf::UpdateEnemy(GameTime *gameTime)
{
	if (m_startDelayCounter > 0)
		m_startDelayCounter -= (float) gameTime->ElapsedGameTime;
	/* Keeps its speed in the air */
	if (!m_isTouchingGround && IsWeightedFlag && CurrentSpeed() == 0 && SpriteName() == "EnemyWargJump_Character")
		CurrentSpeed(Speed);
	if (m_isTouchingGround && CurrentSpeed() == 0 && !IsAnimating())
	{
		ChangeSprite("EnemyWargIdle_Character");
		PlayAnimation(true);
	}
	if (SpriteName() == "EnemyWargRun_Character")
		FrameSound(0, 1, "Wolf_Move01", "Wolf_Move02", "Wolf_Move03");
}

void EnemyObj_Wolf::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	StopLogic();
	if (m_logicReady)
	{
		m_currentActiveLB = &m_wolfHitLB;
		m_wolfHitLB.RunLogicBlock(100);
	}
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
}

void EnemyObj_Wolf::ResetState()
{
	m_startDelayCounter = m_startDelay;
	EnemyObj::ResetState();
}

} // namespace RogueCastle
