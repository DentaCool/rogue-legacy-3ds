/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_HomingTurret.cs. */
#include "EnemyObj_HomingTurret.h"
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

EnemyObj_HomingTurret::EnemyObj_HomingTurret(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyHomingTurret_Character", target, difficulty)
{
	/* EnemyObj_HomingTurret.cs line 349 (constructor). */
	StopAnimation();
	ForceDraw(true);
	Type = EnemyType::HomingTurret;
}

void EnemyObj_HomingTurret::InitializeEV()
{
	/* EnemyObj_HomingTurret.cs line 22. */
	switch (DifficultyType)
	{
	case MINIBOSS:
		Name = EnemyEV::HomingTurret_Miniboss_Name;
		MaxHealth = EnemyEV::HomingTurret_Miniboss_MaxHealth;
		Damage = EnemyEV::HomingTurret_Miniboss_Damage;
		XPValue = EnemyEV::HomingTurret_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::HomingTurret_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::HomingTurret_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::HomingTurret_Miniboss_DropChance;
		Speed = EnemyEV::HomingTurret_Miniboss_Speed;
		TurnSpeed = EnemyEV::HomingTurret_Miniboss_TurnSpeed;
		JumpHeight = EnemyEV::HomingTurret_Miniboss_Jump;
		CooldownTime = EnemyEV::HomingTurret_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::HomingTurret_Miniboss_AnimationDelay);
		CanFallOffLedges = EnemyEV::HomingTurret_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::HomingTurret_Miniboss_CanBeKnockedBack;
		MeleeRadius = EnemyEV::HomingTurret_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::HomingTurret_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::HomingTurret_Miniboss_EngageRadius;
		KnockBack = Vector2(EnemyEV::HomingTurret_Miniboss_KnockBack.X, EnemyEV::HomingTurret_Miniboss_KnockBack.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(EnemyEV::HomingTurret_Miniboss_Tint);
		AlwaysFaceTarget = EnemyEV::HomingTurret_Miniboss_AlwaysFaceTarget;
		IsWeightedFlag = EnemyEV::HomingTurret_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::HomingTurret_Miniboss_Scale.X, EnemyEV::HomingTurret_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::HomingTurret_Miniboss_ProjectileScale.X, EnemyEV::HomingTurret_Miniboss_ProjectileScale.Y);
		ProjectileSpeed = EnemyEV::HomingTurret_Miniboss_ProjectileSpeed;
		ProjectileDamage = Damage;
		m_fireDelay = 2.25f;
		break;
	case EXPERT:
		Name = EnemyEV::HomingTurret_Expert_Name;
		MaxHealth = EnemyEV::HomingTurret_Expert_MaxHealth;
		Damage = EnemyEV::HomingTurret_Expert_Damage;
		XPValue = EnemyEV::HomingTurret_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::HomingTurret_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::HomingTurret_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::HomingTurret_Expert_DropChance;
		Speed = EnemyEV::HomingTurret_Expert_Speed;
		TurnSpeed = EnemyEV::HomingTurret_Expert_TurnSpeed;
		JumpHeight = EnemyEV::HomingTurret_Expert_Jump;
		CooldownTime = EnemyEV::HomingTurret_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::HomingTurret_Expert_AnimationDelay);
		CanFallOffLedges = EnemyEV::HomingTurret_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::HomingTurret_Expert_CanBeKnockedBack;
		MeleeRadius = EnemyEV::HomingTurret_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::HomingTurret_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::HomingTurret_Expert_EngageRadius;
		KnockBack = Vector2(EnemyEV::HomingTurret_Expert_KnockBack.X, EnemyEV::HomingTurret_Expert_KnockBack.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(EnemyEV::HomingTurret_Expert_Tint);
		AlwaysFaceTarget = EnemyEV::HomingTurret_Expert_AlwaysFaceTarget;
		IsWeightedFlag = EnemyEV::HomingTurret_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::HomingTurret_Expert_Scale.X, EnemyEV::HomingTurret_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::HomingTurret_Expert_ProjectileScale.X, EnemyEV::HomingTurret_Expert_ProjectileScale.Y);
		ProjectileSpeed = EnemyEV::HomingTurret_Expert_ProjectileSpeed;
		ProjectileDamage = Damage;
		m_fireDelay = 1.5f;
		break;
	case ADVANCED:
		Name = EnemyEV::HomingTurret_Advanced_Name;
		MaxHealth = EnemyEV::HomingTurret_Advanced_MaxHealth;
		Damage = EnemyEV::HomingTurret_Advanced_Damage;
		XPValue = EnemyEV::HomingTurret_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::HomingTurret_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::HomingTurret_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::HomingTurret_Advanced_DropChance;
		Speed = EnemyEV::HomingTurret_Advanced_Speed;
		TurnSpeed = EnemyEV::HomingTurret_Advanced_TurnSpeed;
		JumpHeight = EnemyEV::HomingTurret_Advanced_Jump;
		CooldownTime = EnemyEV::HomingTurret_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::HomingTurret_Advanced_AnimationDelay);
		CanFallOffLedges = EnemyEV::HomingTurret_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::HomingTurret_Advanced_CanBeKnockedBack;
		MeleeRadius = EnemyEV::HomingTurret_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::HomingTurret_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::HomingTurret_Advanced_EngageRadius;
		KnockBack = Vector2(EnemyEV::HomingTurret_Advanced_KnockBack.X, EnemyEV::HomingTurret_Advanced_KnockBack.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(EnemyEV::HomingTurret_Advanced_Tint);
		AlwaysFaceTarget = EnemyEV::HomingTurret_Advanced_AlwaysFaceTarget;
		IsWeightedFlag = EnemyEV::HomingTurret_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::HomingTurret_Advanced_Scale.X, EnemyEV::HomingTurret_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::HomingTurret_Advanced_ProjectileScale.X, EnemyEV::HomingTurret_Advanced_ProjectileScale.Y);
		ProjectileSpeed = EnemyEV::HomingTurret_Advanced_ProjectileSpeed;
		ProjectileDamage = Damage;
		break;
	default: /* BASIC */
		Name = EnemyEV::HomingTurret_Basic_Name;
		MaxHealth = EnemyEV::HomingTurret_Basic_MaxHealth;
		Damage = EnemyEV::HomingTurret_Basic_Damage;
		XPValue = EnemyEV::HomingTurret_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::HomingTurret_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::HomingTurret_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::HomingTurret_Basic_DropChance;
		Speed = EnemyEV::HomingTurret_Basic_Speed;
		TurnSpeed = EnemyEV::HomingTurret_Basic_TurnSpeed;
		JumpHeight = EnemyEV::HomingTurret_Basic_Jump;
		CooldownTime = EnemyEV::HomingTurret_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::HomingTurret_Basic_AnimationDelay);
		CanFallOffLedges = EnemyEV::HomingTurret_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::HomingTurret_Basic_CanBeKnockedBack;
		MeleeRadius = EnemyEV::HomingTurret_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::HomingTurret_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::HomingTurret_Basic_EngageRadius;
		KnockBack = Vector2(EnemyEV::HomingTurret_Basic_KnockBack.X, EnemyEV::HomingTurret_Basic_KnockBack.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(EnemyEV::HomingTurret_Basic_Tint);
		AlwaysFaceTarget = EnemyEV::HomingTurret_Basic_AlwaysFaceTarget;
		IsWeightedFlag = EnemyEV::HomingTurret_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::HomingTurret_Basic_Scale.X, EnemyEV::HomingTurret_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::HomingTurret_Basic_ProjectileScale.X, EnemyEV::HomingTurret_Basic_ProjectileScale.Y);
		ProjectileSpeed = EnemyEV::HomingTurret_Basic_ProjectileSpeed;
		ProjectileDamage = Damage;
		m_fireDelay = 2.0f;
		break;
	}

	/* InitializeLogic (line 139): the rate and the speed come from the
	 * room Tag, the rotation is the firing angle. */
	InitialLogicDelay(1);
	float delay = ParseTagToFloat("delay"), speed = ParseTagToFloat("speed");
	if (delay > 0)
		m_fireDelay = delay;
	if (speed > 0)
		ProjectileSpeed = speed;
}

bool EnemyObj_HomingTurret::InitializeLogic()
{
	float delay = ParseTagToFloat("delay");
	float speed = ParseTagToFloat("speed");
	if (delay == 0)
	{
		delay = m_fireDelay;
	}
	if (speed == 0)
		speed = ProjectileSpeed;
	ProjectileData projData(this);
	projData.SpriteName = "HomingProjectile_Sprite";
	projData.SourceAnchor = Vector2(35,0);
	projData.Speed = Vector2(speed, speed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	projData.FollowArc = false;
	projData.ChaseTarget = false;
	projData.TurnSpeed = 0;
	projData.StartingRotation = 0;
	projData.Lifespan = 10;
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(DelayLogicAction(0.5f));
	LogicSet fireProjectileLS(this);
	fireProjectileLS.AddAction(PlayAnimationLogicAction(false), Parallel);
	fireProjectileLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileLS.AddAction(RunFunctionLogicAction([this] { FireProjectileEffect(); }));
	fireProjectileLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileLS.AddAction(DelayLogicAction(delay));
	LogicSet fireProjectileAdvancedLS(this);
	fireProjectileAdvancedLS.AddAction(PlayAnimationLogicAction(false), Parallel);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileAdvancedLS.AddAction(RunFunctionLogicAction([this] { FireProjectileEffect(); }));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(delay));
	LogicSet fireProjectileExpertLS(this);
	fireProjectileExpertLS.AddAction(PlayAnimationLogicAction(false), Parallel);
	projData.ChaseTarget = true;
	projData.Target = m_target;
	projData.TurnSpeed = 0.02f;
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileExpertLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { FireProjectileEffect(); }));
	fireProjectileExpertLS.AddAction(DelayLogicAction(delay));
	m_generalBasicLB.AddLogicSet(fireProjectileLS, walkStopLS);
	m_generalAdvancedLB.AddLogicSet(fireProjectileAdvancedLS, walkStopLS);
	m_generalExpertLB.AddLogicSet(fireProjectileExpertLS, walkStopLS);
	m_generalMiniBossLB.AddLogicSet(fireProjectileLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB });
	return true;
}

void EnemyObj_HomingTurret::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 100, 0);
		break;
	case STATE_WANDER:
	default:
		RunLogicBlock(false, m_generalBasicLB, 100, 0);
		break;
	}
}

void EnemyObj_HomingTurret::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalAdvancedLB, 100, 0);
		break;
	case STATE_WANDER:
	default:
		RunLogicBlock(false, m_generalAdvancedLB, 100, 0);
		break;
	}
}

void EnemyObj_HomingTurret::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalExpertLB, 100, 0);
		break;
	case STATE_WANDER:
	default:
		RunLogicBlock(false, m_generalExpertLB, 0, 100);
		break;
	}
}

void EnemyObj_HomingTurret::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 100, 0);
		break;
	case STATE_WANDER:
	default:
		RunLogicBlock(false, m_generalBasicLB, 100, 0);
		break;
	}
}

void EnemyObj_HomingTurret::FireProjectileEffect()
{
	const Vector2 pos(X() + (Flip() == SpriteEffects::None ? 30 : -30), Y());
	for (int i = 0; i < 3; i++)
		m_levelScreen->Effects().TurretFireEffect(pos, Vector2(0.5f, 0.5f));
}

} // namespace RogueCastle
