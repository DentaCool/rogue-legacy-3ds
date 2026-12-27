/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_ShieldKnight.cs. */
#include "EnemyObj_ShieldKnight.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ProjectileObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include <cstdlib>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_ShieldKnight::EnemyObj_ShieldKnight(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyShieldKnightIdle_Character", target, difficulty)
{
	Type = EnemyType::ShieldKnight;
	LockFlip = true;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_ShieldKnight.cs line 20), so they collapse into one. */
void EnemyObj_ShieldKnight::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::ShieldKnight_Miniboss_Name;
		MaxHealth = EnemyEV::ShieldKnight_Miniboss_MaxHealth;
		Damage = EnemyEV::ShieldKnight_Miniboss_Damage;
		XPValue = EnemyEV::ShieldKnight_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::ShieldKnight_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::ShieldKnight_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::ShieldKnight_Miniboss_DropChance;
		Speed = EnemyEV::ShieldKnight_Miniboss_Speed;
		TurnSpeed = EnemyEV::ShieldKnight_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::ShieldKnight_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::ShieldKnight_Miniboss_Jump;
		CooldownTime = EnemyEV::ShieldKnight_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::ShieldKnight_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::ShieldKnight_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::ShieldKnight_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::ShieldKnight_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::ShieldKnight_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::ShieldKnight_Miniboss_Scale.X, EnemyEV::ShieldKnight_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::ShieldKnight_Miniboss_ProjectileScale.X, EnemyEV::ShieldKnight_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::ShieldKnight_Miniboss_Tint.R, EnemyEV::ShieldKnight_Miniboss_Tint.G, EnemyEV::ShieldKnight_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::ShieldKnight_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::ShieldKnight_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::ShieldKnight_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::ShieldKnight_Miniboss_KnockBack.X, EnemyEV::ShieldKnight_Miniboss_KnockBack.Y);
		ShieldKnockback = Vector2(1050, 1150);   /* line 143 */
		break;
	case EXPERT:
		Name = EnemyEV::ShieldKnight_Expert_Name;
		MaxHealth = EnemyEV::ShieldKnight_Expert_MaxHealth;
		Damage = EnemyEV::ShieldKnight_Expert_Damage;
		XPValue = EnemyEV::ShieldKnight_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::ShieldKnight_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::ShieldKnight_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::ShieldKnight_Expert_DropChance;
		Speed = EnemyEV::ShieldKnight_Expert_Speed;
		TurnSpeed = EnemyEV::ShieldKnight_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::ShieldKnight_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::ShieldKnight_Expert_Jump;
		CooldownTime = EnemyEV::ShieldKnight_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::ShieldKnight_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::ShieldKnight_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::ShieldKnight_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::ShieldKnight_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::ShieldKnight_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::ShieldKnight_Expert_Scale.X, EnemyEV::ShieldKnight_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::ShieldKnight_Expert_ProjectileScale.X, EnemyEV::ShieldKnight_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::ShieldKnight_Expert_Tint.R, EnemyEV::ShieldKnight_Expert_Tint.G, EnemyEV::ShieldKnight_Expert_Tint.B));
		MeleeRadius = EnemyEV::ShieldKnight_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::ShieldKnight_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::ShieldKnight_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::ShieldKnight_Expert_KnockBack.X, EnemyEV::ShieldKnight_Expert_KnockBack.Y);
		ShieldKnockback = Vector2(1550, 1650);   /* line 103 */
		break;
	case ADVANCED:
		Name = EnemyEV::ShieldKnight_Advanced_Name;
		MaxHealth = EnemyEV::ShieldKnight_Advanced_MaxHealth;
		Damage = EnemyEV::ShieldKnight_Advanced_Damage;
		XPValue = EnemyEV::ShieldKnight_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::ShieldKnight_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::ShieldKnight_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::ShieldKnight_Advanced_DropChance;
		Speed = EnemyEV::ShieldKnight_Advanced_Speed;
		TurnSpeed = EnemyEV::ShieldKnight_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::ShieldKnight_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::ShieldKnight_Advanced_Jump;
		CooldownTime = EnemyEV::ShieldKnight_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::ShieldKnight_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::ShieldKnight_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::ShieldKnight_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::ShieldKnight_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::ShieldKnight_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::ShieldKnight_Advanced_Scale.X, EnemyEV::ShieldKnight_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::ShieldKnight_Advanced_ProjectileScale.X, EnemyEV::ShieldKnight_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::ShieldKnight_Advanced_Tint.R, EnemyEV::ShieldKnight_Advanced_Tint.G, EnemyEV::ShieldKnight_Advanced_Tint.B));
		MeleeRadius = EnemyEV::ShieldKnight_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::ShieldKnight_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::ShieldKnight_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::ShieldKnight_Advanced_KnockBack.X, EnemyEV::ShieldKnight_Advanced_KnockBack.Y);
		ShieldKnockback = Vector2(1200, 1350);   /* line 63 */
		break;
	default: /* BASIC */
		Name = EnemyEV::ShieldKnight_Basic_Name;
		MaxHealth = EnemyEV::ShieldKnight_Basic_MaxHealth;
		Damage = EnemyEV::ShieldKnight_Basic_Damage;
		XPValue = EnemyEV::ShieldKnight_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::ShieldKnight_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::ShieldKnight_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::ShieldKnight_Basic_DropChance;
		Speed = EnemyEV::ShieldKnight_Basic_Speed;
		TurnSpeed = EnemyEV::ShieldKnight_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::ShieldKnight_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::ShieldKnight_Basic_Jump;
		CooldownTime = EnemyEV::ShieldKnight_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::ShieldKnight_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::ShieldKnight_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::ShieldKnight_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::ShieldKnight_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::ShieldKnight_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::ShieldKnight_Basic_Scale.X, EnemyEV::ShieldKnight_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::ShieldKnight_Basic_ProjectileScale.X, EnemyEV::ShieldKnight_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::ShieldKnight_Basic_Tint.R, EnemyEV::ShieldKnight_Basic_Tint.G, EnemyEV::ShieldKnight_Basic_Tint.B));
		MeleeRadius = EnemyEV::ShieldKnight_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::ShieldKnight_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::ShieldKnight_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::ShieldKnight_Basic_KnockBack.X, EnemyEV::ShieldKnight_Basic_KnockBack.Y);
		break;
	}
	/* m_blockDmgReduction stays 0.6 on every difficulty (line 17) */
}

void EnemyObj_ShieldKnight::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_ShieldKnight::UpdateEnemy(GameTime *)
{
	if (SpriteName() == "EnemyShieldKnightWalk_Character")
	{
		FrameSound(0, 1, "KnightWalk1", "KnightWalk2");
		FrameSound(1, 6, "KnightWalk1", "KnightWalk2");
	}
}

bool EnemyObj_ShieldKnight::InitializeLogic()
{
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(LockFaceDirectionLogicAction(true));
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightIdle_Character", true, true));
	walkStopLS.AddAction(MoveDirectionLogicAction(0));
	walkStopLS.AddAction(DelayLogicAction(0.5f, 2.0f));
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(LockFaceDirectionLogicAction(true));
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightWalk_Character", true, true));
	walkTowardsLS.AddAction(MoveDirectionLogicAction());
	walkTowardsLS.AddAction(DelayLogicAction(0.5f, 2.0f));
	LogicSet turnLS(this);
	turnLS.AddAction(LockFaceDirectionLogicAction(true));
	turnLS.AddAction(MoveDirectionLogicAction(0));
	turnLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightTurnIn_Character", false, false));
	turnLS.AddAction(PlayAnimationLogicAction(1, 2));
	turnLS.AddAction(Play3DSoundLogicAction({ "ShieldKnight_Turn" }));
	turnLS.AddAction(PlayAnimationLogicAction(3, TotalFrames()));
	turnLS.AddAction(LockFaceDirectionLogicAction(false));
	turnLS.AddAction(MoveLogicAction(m_target, true, 0));
	turnLS.AddAction(LockFaceDirectionLogicAction(true));
	turnLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightTurnOut_Character", true, false));
	turnLS.AddAction(MoveDirectionLogicAction());
	LogicSet turnExpertLS(this);
	turnExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	turnExpertLS.AddAction(MoveDirectionLogicAction(0));
	turnExpertLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightTurnIn_Character", false, false));
	turnExpertLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 20.0f); }));
	turnExpertLS.AddAction(PlayAnimationLogicAction(1, 2));
	turnExpertLS.AddAction(Play3DSoundLogicAction({ "ShieldKnight_Turn" }));
	turnExpertLS.AddAction(PlayAnimationLogicAction(3, TotalFrames()));
	turnExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	turnExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	turnExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	turnExpertLS.AddAction(ChangeSpriteLogicAction("EnemyShieldKnightTurnOut_Character", true, false));
	turnExpertLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / EnemyEV::ShieldKnight_Expert_AnimationDelay); }));
	turnExpertLS.AddAction(MoveDirectionLogicAction());
	m_generalBasicLB.AddLogicSet(walkStopLS, walkTowardsLS, turnLS);
	m_generalExpertLB.AddLogicSet(walkStopLS, walkTowardsLS, turnExpertLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalExpertLB });
	SetCooldownLogicBlock(m_generalBasicLB, 100);
	return true;
}

void EnemyObj_ShieldKnight::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100, 0);
		break;
	case STATE_WANDER:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_ShieldKnight::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100, 0);
		break;
	case STATE_WANDER:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_ShieldKnight::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalExpertLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalExpertLB, 0, 100, 0);
		break;
	case STATE_WANDER:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalExpertLB, 0, 0, 100);
		else
			RunLogicBlock(true, m_generalExpertLB, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_ShieldKnight::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		break;
	case STATE_WANDER:
		if ((m_target->X() > X() && HeadingX() < 0) || (m_target->X() < X() && HeadingX() >= 0))
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_ShieldKnight::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* EnemyObj_ShieldKnight.cs line 356: struck on its shield, it throws the
	 * hero back (unless he was falling on it when the blow landed) */
	IPhysicsObj *other = otherBox->PhysicsParent();
	const bool facing = Flip() == SpriteEffects::None ? m_target != nullptr && m_target->X() > X() : m_target != nullptr && m_target->X() < X();
	if (collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT && other == (IPhysicsObj *) m_target && !Demented
	    && m_invincibleCounter <= 0 && facing && m_target->SpriteName() != "PlayerAirAttack_Character")
	{
		if (CanBeKnockedBack)
		{
			CurrentSpeed(0);
			StopLogic();
			RunLogicBlock(true, m_generalBasicLB, 100, 0, 0);
		}
		if (m_target->IsAirAttacking)
		{
			m_target->IsAirAttacking = false;
			m_target->AccelerationY(-m_target->AirAttackKnockBack);
			m_target->NumAirBounces++;
		}
		else
		{
			if (m_target->Bounds().Left() + m_target->Bounds().Width / 2 < X())
				m_target->AccelerationX(-ShieldKnockback.X);
			else
				m_target->AccelerationX(ShieldKnockback.X);
			m_target->AccelerationY(-ShieldKnockback.Y);
		}
		const Vector2 impact = ImpactEffectPool::ImpactPoint(thisBox->AbsRect(), otherBox->AbsRect());
		EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
		m_levelScreen->Effects().DisplayBlockImpactEffect(impact, Vector2(2, 2));
		Sound({ "ShieldKnight_Block01", "ShieldKnight_Block02", "ShieldKnight_Block03" });
		m_invincibleCounter = InvincibilityTime;
		Blink(Color(173, 216, 230), 0.1f);
		return;
	}
	EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
}

void EnemyObj_ShieldKnight::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	if (m_target != nullptr && m_target->CurrentHealth > 0
	    && ((Flip() == SpriteEffects::None && m_target->X() > X()) || (Flip() == SpriteEffects::FlipHorizontally && m_target->X() < X()))
	    && m_target->SpriteName() != "PlayerAirAttack_Character")
		damage = (int) (damage * (1 - m_blockDmgReduction));
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
}

} // namespace RogueCastle
