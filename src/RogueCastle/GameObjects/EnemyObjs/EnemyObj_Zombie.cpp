/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Zombie.cs. */
#include "EnemyObj_Zombie.h"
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

EnemyObj_Zombie::EnemyObj_Zombie(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyZombieLower_Character", target, difficulty)
{
	/* EnemyObj_Zombie.cs line 381 (constructor): asleep in the ground,
	 * on the last frame of the lower animation. */
	GoToFrame(TotalFrames());
	Lowered = true;
	Risen = false;
	ForceDraw(true);
	StopAnimation();
	Type = EnemyType::Zombie;
	PlayAnimationOnRestart = false;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Zombie.cs line 14), so they collapse into one. */
void EnemyObj_Zombie::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Zombie_Miniboss_Name;
		MaxHealth = EnemyEV::Zombie_Miniboss_MaxHealth;
		Damage = EnemyEV::Zombie_Miniboss_Damage;
		XPValue = EnemyEV::Zombie_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Zombie_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Zombie_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Zombie_Miniboss_DropChance;
		Speed = EnemyEV::Zombie_Miniboss_Speed;
		TurnSpeed = EnemyEV::Zombie_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Zombie_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Zombie_Miniboss_Jump;
		CooldownTime = EnemyEV::Zombie_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Zombie_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Zombie_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Zombie_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Zombie_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Zombie_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Zombie_Miniboss_Scale.X, EnemyEV::Zombie_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Zombie_Miniboss_ProjectileScale.X, EnemyEV::Zombie_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Zombie_Miniboss_Tint.R, EnemyEV::Zombie_Miniboss_Tint.G, EnemyEV::Zombie_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Zombie_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Zombie_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Zombie_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Zombie_Miniboss_KnockBack.X, EnemyEV::Zombie_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Zombie_Expert_Name;
		MaxHealth = EnemyEV::Zombie_Expert_MaxHealth;
		Damage = EnemyEV::Zombie_Expert_Damage;
		XPValue = EnemyEV::Zombie_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Zombie_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Zombie_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Zombie_Expert_DropChance;
		Speed = EnemyEV::Zombie_Expert_Speed;
		TurnSpeed = EnemyEV::Zombie_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Zombie_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Zombie_Expert_Jump;
		CooldownTime = EnemyEV::Zombie_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Zombie_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Zombie_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Zombie_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Zombie_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Zombie_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Zombie_Expert_Scale.X, EnemyEV::Zombie_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Zombie_Expert_ProjectileScale.X, EnemyEV::Zombie_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Zombie_Expert_Tint.R, EnemyEV::Zombie_Expert_Tint.G, EnemyEV::Zombie_Expert_Tint.B));
		MeleeRadius = EnemyEV::Zombie_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Zombie_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Zombie_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Zombie_Expert_KnockBack.X, EnemyEV::Zombie_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Zombie_Advanced_Name;
		MaxHealth = EnemyEV::Zombie_Advanced_MaxHealth;
		Damage = EnemyEV::Zombie_Advanced_Damage;
		XPValue = EnemyEV::Zombie_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Zombie_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Zombie_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Zombie_Advanced_DropChance;
		Speed = EnemyEV::Zombie_Advanced_Speed;
		TurnSpeed = EnemyEV::Zombie_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Zombie_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Zombie_Advanced_Jump;
		CooldownTime = EnemyEV::Zombie_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Zombie_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Zombie_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Zombie_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Zombie_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Zombie_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Zombie_Advanced_Scale.X, EnemyEV::Zombie_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Zombie_Advanced_ProjectileScale.X, EnemyEV::Zombie_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Zombie_Advanced_Tint.R, EnemyEV::Zombie_Advanced_Tint.G, EnemyEV::Zombie_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Zombie_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Zombie_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Zombie_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Zombie_Advanced_KnockBack.X, EnemyEV::Zombie_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Zombie_Basic_Name;
		MaxHealth = EnemyEV::Zombie_Basic_MaxHealth;
		Damage = EnemyEV::Zombie_Basic_Damage;
		XPValue = EnemyEV::Zombie_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Zombie_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Zombie_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Zombie_Basic_DropChance;
		Speed = EnemyEV::Zombie_Basic_Speed;
		TurnSpeed = EnemyEV::Zombie_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Zombie_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Zombie_Basic_Jump;
		CooldownTime = EnemyEV::Zombie_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Zombie_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Zombie_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Zombie_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Zombie_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Zombie_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Zombie_Basic_Scale.X, EnemyEV::Zombie_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Zombie_Basic_ProjectileScale.X, EnemyEV::Zombie_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Zombie_Basic_Tint.R, EnemyEV::Zombie_Basic_Tint.G, EnemyEV::Zombie_Basic_Tint.B));
		MeleeRadius = EnemyEV::Zombie_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Zombie_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Zombie_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Zombie_Basic_KnockBack.X, EnemyEV::Zombie_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Zombie::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Zombie::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(LockFaceDirectionLogicAction(false));
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyZombieWalk_Character", true, true));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(LockFaceDirectionLogicAction(true));
	walkTowardsLS.AddAction(Play3DSoundLogicAction({ "Zombie_Groan_01", "Zombie_Groan_02", "Zombie_Groan_03", "Blank", "Blank", "Blank", "Blank", "Blank" }));
	walkTowardsLS.AddAction(DelayLogicAction(0.5f));
	LogicSet riseLS(this);
	riseLS.AddAction(LockFaceDirectionLogicAction(false));
	riseLS.AddAction(MoveLogicAction(m_target, false, 0));
	riseLS.AddAction(ChangeSpriteLogicAction("EnemyZombieRise_Character", false, false));
	riseLS.AddAction(Play3DSoundLogicAction({ "Zombie_Rise" }));
	riseLS.AddAction(PlayAnimationLogicAction(false));
	riseLS.AddAction(RunFunctionLogicAction([this] { Risen = true; }));
	riseLS.AddAction(RunFunctionLogicAction([this] { Lowered = false; }));
	LogicSet lowerLS(this);
	lowerLS.AddAction(LockFaceDirectionLogicAction(false));
	lowerLS.AddAction(MoveLogicAction(m_target, false, 0));
	lowerLS.AddAction(ChangeSpriteLogicAction("EnemyZombieLower_Character", false, false));
	lowerLS.AddAction(Play3DSoundLogicAction({ "Zombie_Lower" }));
	lowerLS.AddAction(PlayAnimationLogicAction(false));
	lowerLS.AddAction(RunFunctionLogicAction([this] { Risen = false; }));
	lowerLS.AddAction(RunFunctionLogicAction([this] { Lowered = true; }));
	m_basicWalkLS.AddLogicSet(walkTowardsLS);
	m_basicRiseLowerLS.AddLogicSet(riseLS, lowerLS);
	AddLogicBlocks({ &m_basicWalkLS, &m_basicRiseLowerLS });
	return true;
}

void EnemyObj_Zombie::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if (!Risen)
			RunLogicBlock(false, m_basicRiseLowerLS, 100, 0);
		else
			RunLogicBlock(false, m_basicWalkLS, 100);
		break;
	case STATE_WANDER:
		if (!Lowered)
			RunLogicBlock(false, m_basicRiseLowerLS, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Zombie::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if (!Risen)
			RunLogicBlock(false, m_basicRiseLowerLS, 100, 0);
		else
			RunLogicBlock(false, m_basicWalkLS, 100);
		break;
	case STATE_WANDER:
		if (!Lowered)
			RunLogicBlock(false, m_basicRiseLowerLS, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Zombie::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if (!Risen)
			RunLogicBlock(false, m_basicRiseLowerLS, 100, 0);
		else
			RunLogicBlock(false, m_basicWalkLS, 100);
		break;
	case STATE_WANDER:
		if (!Lowered)
			RunLogicBlock(false, m_basicRiseLowerLS, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Zombie::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if (!Risen)
			RunLogicBlock(false, m_basicRiseLowerLS, 100, 0);
		else
			RunLogicBlock(false, m_basicWalkLS, 100);
		break;
	case STATE_WANDER:
		if (!Lowered)
			RunLogicBlock(false, m_basicRiseLowerLS, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Zombie::UpdateEnemy(GameTime *)
{
	if (!LogicActive() && !Risen && IsAnimating())
	{
		ChangeSprite("EnemyZombieRise_Character");
		StopAnimation();
	}
}

void EnemyObj_Zombie::ResetState()
{
	Lowered = true;
	Risen = false;
	EnemyObj::ResetState();
	if (IsKilled) return;
	ChangeSprite("EnemyZombieLower_Character");
	GoToFrame(TotalFrames());
	StopAnimation();
}

} // namespace RogueCastle
