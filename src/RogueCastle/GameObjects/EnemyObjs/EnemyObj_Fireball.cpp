/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Fireball.cs. */
#include "EnemyObj_Fireball.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../ProjectileObj.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include <cmath>
#include <cstdlib>

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_Fireball::EnemyObj_Fireball(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyGhostIdle_Character", target, difficulty)
{
	Type = EnemyType::Fireball;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Fireball.cs line 37), so they collapse into one. */
void EnemyObj_Fireball::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Fireball_Miniboss_Name;
		MaxHealth = EnemyEV::Fireball_Miniboss_MaxHealth;
		Damage = EnemyEV::Fireball_Miniboss_Damage;
		XPValue = EnemyEV::Fireball_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Fireball_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fireball_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fireball_Miniboss_DropChance;
		Speed = EnemyEV::Fireball_Miniboss_Speed;
		TurnSpeed = EnemyEV::Fireball_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fireball_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Fireball_Miniboss_Jump;
		CooldownTime = EnemyEV::Fireball_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Fireball_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fireball_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fireball_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fireball_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fireball_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Fireball_Miniboss_Scale.X, EnemyEV::Fireball_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fireball_Miniboss_ProjectileScale.X, EnemyEV::Fireball_Miniboss_ProjectileScale.Y);
		MeleeRadius = EnemyEV::Fireball_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Fireball_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Fireball_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fireball_Miniboss_KnockBack.X, EnemyEV::Fireball_Miniboss_KnockBack.Y);
		m_resetSpriteName = "EnemyGhostBossIdle_Character";   /* line 158 */
		break;
	case EXPERT:
		Name = EnemyEV::Fireball_Expert_Name;
		MaxHealth = EnemyEV::Fireball_Expert_MaxHealth;
		Damage = EnemyEV::Fireball_Expert_Damage;
		XPValue = EnemyEV::Fireball_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Fireball_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fireball_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fireball_Expert_DropChance;
		Speed = EnemyEV::Fireball_Expert_Speed;
		TurnSpeed = EnemyEV::Fireball_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fireball_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Fireball_Expert_Jump;
		CooldownTime = EnemyEV::Fireball_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Fireball_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fireball_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fireball_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fireball_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fireball_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Fireball_Expert_Scale.X, EnemyEV::Fireball_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fireball_Expert_ProjectileScale.X, EnemyEV::Fireball_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fireball_Expert_Tint.R, EnemyEV::Fireball_Expert_Tint.G, EnemyEV::Fireball_Expert_Tint.B));
		MeleeRadius = EnemyEV::Fireball_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Fireball_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Fireball_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fireball_Expert_KnockBack.X, EnemyEV::Fireball_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Fireball_Advanced_Name;
		MaxHealth = EnemyEV::Fireball_Advanced_MaxHealth;
		Damage = EnemyEV::Fireball_Advanced_Damage;
		XPValue = EnemyEV::Fireball_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Fireball_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fireball_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fireball_Advanced_DropChance;
		Speed = EnemyEV::Fireball_Advanced_Speed;
		TurnSpeed = EnemyEV::Fireball_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fireball_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Fireball_Advanced_Jump;
		CooldownTime = EnemyEV::Fireball_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Fireball_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fireball_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fireball_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fireball_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fireball_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Fireball_Advanced_Scale.X, EnemyEV::Fireball_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fireball_Advanced_ProjectileScale.X, EnemyEV::Fireball_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fireball_Advanced_Tint.R, EnemyEV::Fireball_Advanced_Tint.G, EnemyEV::Fireball_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Fireball_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Fireball_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Fireball_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fireball_Advanced_KnockBack.X, EnemyEV::Fireball_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Fireball_Basic_Name;
		MaxHealth = EnemyEV::Fireball_Basic_MaxHealth;
		Damage = EnemyEV::Fireball_Basic_Damage;
		XPValue = EnemyEV::Fireball_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Fireball_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fireball_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fireball_Basic_DropChance;
		Speed = EnemyEV::Fireball_Basic_Speed;
		TurnSpeed = EnemyEV::Fireball_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fireball_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Fireball_Basic_Jump;
		CooldownTime = EnemyEV::Fireball_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Fireball_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fireball_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fireball_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fireball_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fireball_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Fireball_Basic_Scale.X, EnemyEV::Fireball_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fireball_Basic_ProjectileScale.X, EnemyEV::Fireball_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fireball_Basic_Tint.R, EnemyEV::Fireball_Basic_Tint.G, EnemyEV::Fireball_Basic_Tint.B));
		MeleeRadius = EnemyEV::Fireball_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Fireball_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Fireball_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fireball_Basic_KnockBack.X, EnemyEV::Fireball_Basic_KnockBack.Y);
		break;
	}
	DashDelay = 0.75f;   /* line 46 */
	DashDuration = 0.5f;
	DashSpeed = 900;
}

void EnemyObj_Fireball::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Fireball::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyGhostChase_Character", true, true));
	walkTowardsLS.AddAction(ChaseLogicAction(m_target, true, 2.0f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemyGhostChase_Character", true, true));
	walkAwayLS.AddAction(ChaseLogicAction(m_target, false, 1.0f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyGhostIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(1.0f, 2.0f));
	LogicSet autoCoolDownLS(this);
	autoCoolDownLS.AddAction(MoveLogicAction(m_target, true));
	autoCoolDownLS.Tag = LogicSetType_ATTACK;
	LogicSet dashTowardsLS(this);
	dashTowardsLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyGhostDashPrep_Character", true, true));
	dashTowardsLS.AddAction(DelayLogicAction(DashDelay));
	dashTowardsLS.AddAction(RunFunctionLogicAction([this] { TurnToPlayer(); }));
	dashTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyGhostDash_Character", true, true));
	dashTowardsLS.AddAction(LockFaceDirectionLogicAction(true));
	dashTowardsLS.AddAction(MoveLogicAction(m_target, true, DashSpeed));
	dashTowardsLS.AddAction(DelayLogicAction(DashDuration));
	dashTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyGhostIdle_Character", true, true));
	dashTowardsLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsLS.AddAction(LockFaceDirectionLogicAction(false));
	dashTowardsLS.AddAction(DelayLogicAction(0.75f));
	dashTowardsLS.Tag = LogicSetType_ATTACK;
	LogicSet dashTowardsFourProjectilesLS(this);
	dashTowardsFourProjectilesLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsFourProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyGhostDashPrep_Character", true, true));
	dashTowardsFourProjectilesLS.AddAction(DelayLogicAction(DashDelay));
	dashTowardsFourProjectilesLS.AddAction(RunFunctionLogicAction([this] { TurnToPlayer(); }));
	dashTowardsFourProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyGhostDash_Character", true, true));
	ThrowProjectiles(dashTowardsFourProjectilesLS, true);
	dashTowardsFourProjectilesLS.AddAction(LockFaceDirectionLogicAction(true));
	dashTowardsFourProjectilesLS.AddAction(MoveLogicAction(m_target, true, DashSpeed));
	dashTowardsFourProjectilesLS.AddAction(DelayLogicAction(DashDuration));
	dashTowardsFourProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyGhostIdle_Character", true, true));
	dashTowardsFourProjectilesLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsFourProjectilesLS.AddAction(LockFaceDirectionLogicAction(false));
	dashTowardsFourProjectilesLS.AddAction(DelayLogicAction(0.75f));
	dashTowardsFourProjectilesLS.Tag = LogicSetType_ATTACK;
	LogicSet walkTowardsBossLS(this);
	walkTowardsBossLS.AddAction(ChangeSpriteLogicAction("EnemyGhostBossIdle_Character", true, true));
	walkTowardsBossLS.AddAction(ChaseLogicAction(m_target, true, 2.0f));
	LogicSet walkStopBossLS(this);
	walkStopBossLS.AddAction(ChangeSpriteLogicAction("EnemyGhostBossIdle_Character", true, true));
	walkStopBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopBossLS.AddAction(DelayLogicAction(1.0f, 2.0f));
	LogicSet dashTowardsBossLS(this);
	dashTowardsBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsBossLS.AddAction(LockFaceDirectionLogicAction(true));
	dashTowardsBossLS.AddAction(ChangeSpriteLogicAction("EnemyGhostBossDashPrep_Character", true, true));
	dashTowardsBossLS.AddAction(DelayLogicAction(DashDelay));
	dashTowardsBossLS.AddAction(RunFunctionLogicAction([this] { TurnToPlayer(); }));
	dashTowardsBossLS.AddAction(ChangeSpriteLogicAction("EnemyGhostBossIdle_Character", true, true));
	dashTowardsBossLS.AddAction(RunFunctionLogicAction([this] { ChangeFlameDirection(); }));
	dashTowardsBossLS.AddAction(MoveLogicAction(m_target, true, DashSpeed));
	dashTowardsBossLS.AddAction(DelayLogicAction(DashDuration));
	dashTowardsBossLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(0)->Rotation(0); }));
	dashTowardsBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	dashTowardsBossLS.AddAction(LockFaceDirectionLogicAction(false));
	dashTowardsBossLS.AddAction(DelayLogicAction(0.75f));
	dashTowardsLS.Tag = LogicSetType_ATTACK;
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, autoCoolDownLS, dashTowardsLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, autoCoolDownLS, dashTowardsLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, autoCoolDownLS, dashTowardsFourProjectilesLS);
	m_generalMiniBossLB.AddLogicSet(walkTowardsBossLS, walkAwayLS, walkStopBossLS, autoCoolDownLS, dashTowardsBossLS);
	m_generalNeoLB.AddLogicSet(walkTowardsBossLS, walkAwayLS, walkStopBossLS, autoCoolDownLS, dashTowardsBossLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalNeoLB });
	SetCooldownLogicBlock(m_generalBasicLB, 100, 0, 0, 0, 0);
	return true;
}

void EnemyObj_Fireball::ThrowProjectiles(LogicSet &ls, bool useBossProjectile)
{
	ProjectileData projData(this);
	projData.SpriteName = "GhostProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(0, 0);
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	if (useBossProjectile)
		projData.SpriteName = "GhostProjectile_Sprite";
	ls.AddAction(Play3DSoundLogicAction({ "FairyAttack1" }));
	projData.Angle = Vector2(60, 60);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(30, 30);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(120, 120);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(150, 150);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-60, -60);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-30, -30);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-120, -120);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-150, -150);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Fireball::ThrowStandingProjectile(bool useBossProjectile)
{
	ProjectileData projData(this);
	projData.SpriteName = "GhostProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(0, 0);
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	projData.Lifespan = m_MinibossProjectileLifspan;
	if (IsNeo)
		projData.Lifespan = m_MinibossProjectileLifspanNeo;
	if (useBossProjectile)
		projData.SpriteName = "GhostBossProjectile_Sprite";
	ProjectileObj *ball = m_levelScreen->FireProjectile(projData);
	ball->Rotation(0);
	if (IsNeo)
		ball->TextureColor(Color(0, 250, 154));
}

void EnemyObj_Fireball::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 100, 0, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fireball::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 40, 0, 0, 0, 60);
		break;
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 100, 0, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fireball::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 40, 0, 0, 0, 60);
		break;
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 100, 0, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fireball::RunMinibossLogic()
{
	if (!IsNeo)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
			RunLogicBlock(true, m_generalMiniBossLB, 52, 0, 0, 0, 48);
			break;
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalMiniBossLB, 100, 0, 0, 0, 0);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalMiniBossLB, 100, 0, 0, 0, 0);
			break;
		default:
			break;
		}
	}
	else
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
			RunLogicBlock(true, m_generalNeoLB, 45, 0, 0, 0, 55);
			break;
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalNeoLB, 100, 0, 0, 0, 0);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalNeoLB, 100, 0, 0, 0, 0);
			break;
		default:
			break;
		}
	}
}

void EnemyObj_Fireball::ChangeFlameDirection()
{
	GetChildAt(0)->Rotation(m_target->X() < X() ? 90.0f : -90.0f);
}

void EnemyObj_Fireball::TurnToPlayer()
{
	const float wanted = atan2f(m_target->Y() - Y(), m_target->X() - X());
	const float turn = CDGMath::WrapAngle(wanted - Orientation);
	Orientation = CDGMath::WrapAngle(Orientation + fmaxf(-2, fminf(2, turn)));
	Heading(Vector2(cosf(Orientation), sinf(Orientation)));
}

void EnemyObj_Fireball::UpdateEnemy(GameTime *gameTime)
{
	/* The miniboss leaves a flame behind every 0.6 s */
	if (DifficultyType == MINIBOSS && m_minibossFireTimeCounter > 0)
	{
		m_minibossFireTimeCounter -= (float) gameTime->ElapsedGameTime;
		if (m_minibossFireTimeCounter <= 0)
		{
			ThrowStandingProjectile(true);
			m_minibossFireTimeCounter = m_minibossFireTime;
		}
	}
}

} // namespace RogueCastle
