/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Horse.cs. */
#include "EnemyObj_Horse.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../TerrainObj.h"
#include "../ProjectileObj.h"
#include "../../Types/SpellType.h"
#include "../../../Audio/Audio.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../../../DS2DEngine/CollisionMath.h"

namespace RogueCastle
{

using namespace DS2DEngine;

EnemyObj_Horse::EnemyObj_Horse(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyHorseRun_Character", target, difficulty)
{
	Type = EnemyType::Horse;
	LockFlip = true;
	Heading(Vector2(1, 0));
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Horse.cs line 26), so they collapse into one. */
void EnemyObj_Horse::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Horse_Miniboss_Name;
		MaxHealth = EnemyEV::Horse_Miniboss_MaxHealth;
		Damage = EnemyEV::Horse_Miniboss_Damage;
		XPValue = EnemyEV::Horse_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Horse_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Horse_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Horse_Miniboss_DropChance;
		Speed = EnemyEV::Horse_Miniboss_Speed;
		TurnSpeed = EnemyEV::Horse_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Horse_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Horse_Miniboss_Jump;
		CooldownTime = EnemyEV::Horse_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Horse_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Horse_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Horse_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Horse_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Horse_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Horse_Miniboss_Scale.X, EnemyEV::Horse_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Horse_Miniboss_ProjectileScale.X, EnemyEV::Horse_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Horse_Miniboss_Tint.R, EnemyEV::Horse_Miniboss_Tint.G, EnemyEV::Horse_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Horse_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Horse_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Horse_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Horse_Miniboss_KnockBack.X, EnemyEV::Horse_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Horse_Expert_Name;
		MaxHealth = EnemyEV::Horse_Expert_MaxHealth;
		Damage = EnemyEV::Horse_Expert_Damage;
		XPValue = EnemyEV::Horse_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Horse_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Horse_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Horse_Expert_DropChance;
		Speed = EnemyEV::Horse_Expert_Speed;
		TurnSpeed = EnemyEV::Horse_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Horse_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Horse_Expert_Jump;
		CooldownTime = EnemyEV::Horse_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Horse_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Horse_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Horse_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Horse_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Horse_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Horse_Expert_Scale.X, EnemyEV::Horse_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Horse_Expert_ProjectileScale.X, EnemyEV::Horse_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Horse_Expert_Tint.R, EnemyEV::Horse_Expert_Tint.G, EnemyEV::Horse_Expert_Tint.B));
		MeleeRadius = EnemyEV::Horse_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Horse_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Horse_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Horse_Expert_KnockBack.X, EnemyEV::Horse_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Horse_Advanced_Name;
		MaxHealth = EnemyEV::Horse_Advanced_MaxHealth;
		Damage = EnemyEV::Horse_Advanced_Damage;
		XPValue = EnemyEV::Horse_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Horse_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Horse_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Horse_Advanced_DropChance;
		Speed = EnemyEV::Horse_Advanced_Speed;
		TurnSpeed = EnemyEV::Horse_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Horse_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Horse_Advanced_Jump;
		CooldownTime = EnemyEV::Horse_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Horse_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Horse_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Horse_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Horse_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Horse_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Horse_Advanced_Scale.X, EnemyEV::Horse_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Horse_Advanced_ProjectileScale.X, EnemyEV::Horse_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Horse_Advanced_Tint.R, EnemyEV::Horse_Advanced_Tint.G, EnemyEV::Horse_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Horse_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Horse_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Horse_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Horse_Advanced_KnockBack.X, EnemyEV::Horse_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Horse_Basic_Name;
		MaxHealth = EnemyEV::Horse_Basic_MaxHealth;
		Damage = EnemyEV::Horse_Basic_Damage;
		XPValue = EnemyEV::Horse_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Horse_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Horse_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Horse_Basic_DropChance;
		Speed = EnemyEV::Horse_Basic_Speed;
		TurnSpeed = EnemyEV::Horse_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Horse_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Horse_Basic_Jump;
		CooldownTime = EnemyEV::Horse_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Horse_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Horse_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Horse_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Horse_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Horse_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Horse_Basic_Scale.X, EnemyEV::Horse_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Horse_Basic_ProjectileScale.X, EnemyEV::Horse_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Horse_Basic_Tint.R, EnemyEV::Horse_Basic_Tint.G, EnemyEV::Horse_Basic_Tint.B));
		MeleeRadius = EnemyEV::Horse_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Horse_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Horse_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Horse_Basic_KnockBack.X, EnemyEV::Horse_Basic_KnockBack.Y);
		break;
	}
	CurrentSpeed(Speed);
}

void EnemyObj_Horse::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_Horse::DropFireProjectile()
{
	/* DropFireProjectile (line 450): a fire puddle at the feet, alive
	 * for m_fireDropLifespan. */
	UpdateCollisionBoxes();
	float anchorY = (float) (Bounds().Bottom() - (int) Y()) - 10;
	m_levelScreen->FireProjectile("SpellDamageShield_Sprite",
	                              Position() + Vector2(0, anchorY), Vector2(1, 0),
	                              0, (int) ProjectileDamage, ProjectileScale,
	                              false, this, m_fireDropLifespan);
}

void EnemyObj_Horse::CastFireShield(int numFires)
{
	/* CastFireShield (line 474): numFires flames orbit the horse at
	 * m_fireDistance, m_fireRotationSpeed degrees per second, for its
	 * whole life (Lifespan 999999, DestroysWithEnemy false) - the same
	 * DamageShield spell as the player's leaves, with the horse as
	 * Target (ProjectileObj.cs line 189: Source is EnemyObj). */
	if (m_levelScreen == nullptr)
		return;
	Audio::PlaySound("Cast_FireShield");
	for (int i = 0; i < numFires; i++)
	{
		float angle = (360.0f / numFires) * i;
		ProjectileObj *proj = m_levelScreen->FireProjectile("SpellDamageShield_Sprite",
			Position(), Vector2(1, 0), m_fireRotationSpeed,
			(int) ProjectileDamage, Vector2(m_fireShieldScale, m_fireShieldScale),
			false, this, 999999);
		if (proj == nullptr) continue;
		proj->Spell = SpellType::DamageShield;
		proj->AltX = angle;   /* the orbit's angle and distance */
		proj->AltY = m_fireDistance;
		proj->Target = this;
		proj->DestroysWithEnemy = false;
		proj->IgnoreBoundsCheck = true;
		proj->CanBeFusRohDahed = false;
		proj->Held = true;   /* until it dies */
		m_fireShieldList.push_back(proj);
	}
}

bool EnemyObj_Horse::InitializeLogic()
{
	LogicSet runLeftLS(this);
	runLeftLS.AddAction(ChangeSpriteLogicAction("EnemyHorseRun_Character", true, true));
	runLeftLS.AddAction(MoveDirectionLogicAction(Vector2(-1,0)));
	runLeftLS.AddAction(DelayLogicAction(0.5f));
	LogicSet runRightLS(this);
	runRightLS.AddAction(ChangeSpriteLogicAction("EnemyHorseRun_Character", true, true));
	runRightLS.AddAction(MoveDirectionLogicAction(Vector2(1, 0)));
	runRightLS.AddAction(DelayLogicAction(0.5f));
	LogicSet turnRightLS(this);
	turnRightLS.AddAction(ChangeSpriteLogicAction("EnemyHorseTurn_Character", true, true));
	turnRightLS.AddAction(MoveDirectionLogicAction(Vector2(-1, 0)));
	turnRightLS.AddAction(DelayLogicAction(0.25f));
	turnRightLS.AddAction(RunFunctionLogicAction([this] { Flip(SpriteEffects::None); }));
	turnRightLS.AddAction(RunFunctionLogicAction([this] { ResetTurn(); }));
	LogicSet turnLeftLS(this);
	turnLeftLS.AddAction(ChangeSpriteLogicAction("EnemyHorseTurn_Character", true, true));
	turnLeftLS.AddAction(MoveDirectionLogicAction(Vector2(1, 0)));
	turnLeftLS.AddAction(DelayLogicAction(0.25f));
	turnLeftLS.AddAction(RunFunctionLogicAction([this] { Flip(SpriteEffects::FlipHorizontally); }));
	turnLeftLS.AddAction(RunFunctionLogicAction([this] { ResetTurn(); }));
	m_generalBasicLB.AddLogicSet(runLeftLS, runRightLS);
	m_turnLB.AddLogicSet(turnLeftLS, turnRightLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalExpertLB, &m_turnLB });
	return true;
}

void EnemyObj_Horse::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		if (Flip() == SpriteEffects::FlipHorizontally)
			RunLogicBlock(true, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Horse::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		if (Flip() == SpriteEffects::FlipHorizontally)
			RunLogicBlock(true, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Horse::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		if (Flip() == SpriteEffects::FlipHorizontally)
			RunLogicBlock(true, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Horse::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		if (Flip() == SpriteEffects::FlipHorizontally)
			RunLogicBlock(true, m_generalBasicLB, 100, 0);
		else
			RunLogicBlock(true, m_generalBasicLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Horse::TurnHorse()
{
	if (m_turning || m_currentActiveLB == nullptr) return;
	m_turning = true;
	StopLogic();
	if (HeadingX() < 0)
		RunLogicBlock(false, m_turnLB, 0, 100);
	else
		RunLogicBlock(false, m_turnLB, 100, 0);
	m_collisionCheckTimer = 0.5f;
}

void EnemyObj_Horse::UpdateEnemy(GameTime *gameTime)
{
	if (m_levelScreen->CurrentRoom()->Name() != "Ending")
		FrameSound(0, 2, "Enemy_Horse_Gallop_01", "Enemy_Horse_Gallop_02", "Enemy_Horse_Gallop_03");
	const float elapsed = (float) gameTime->ElapsedGameTime;

	/* Advanced and up drop fire while galloping (line 392). */
	if (DifficultyType >= ADVANCED && m_fireDropTimer > 0 && (m_fireDropTimer -= elapsed) <= 0)
	{
		DropFireProjectile();
		m_fireDropTimer = m_fireDropInterval;
	}
	/* The expert keeps two flames orbiting (line 405). */
	if (DifficultyType == EXPERT && m_fireShieldList.empty())
		CastFireShield(m_numFireShieldObjs);

	const Rectangle room = m_levelScreen->CurrentRoom()->Bounds(), b = Bounds();
	if ((b.Left() < room.Left() || b.Right() > room.Right()) && m_collisionCheckTimer <= 0)
		TurnHorse();
	/* No ground ahead of it, nor behind: it turns */
	const bool left = Flip() == SpriteEffects::FlipHorizontally;
	const Rectangle ahead(left ? b.Left() - 10 : b.Right() + 10, b.Bottom() + 20, 5, 5);
	const Rectangle behind(left ? b.Right() + 50 : b.Left() - 50, b.Bottom() - 20, 5, 5);
	bool turn = true;
	for (TerrainObj *terrain : m_levelScreen->CurrentRoom()->TerrainObjList())
		if (CollisionMath::Intersects(terrain->TerrainBounds(), ahead) || CollisionMath::Intersects(terrain->TerrainBounds(), behind))
		{
			turn = false;
			break;
		}
	if (turn)
		TurnHorse();
	if (m_collisionCheckTimer > 0)
		m_collisionCheckTimer -= elapsed;
}

void EnemyObj_Horse::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* line 520: a wall in its way */
	IPhysicsObj *other = otherBox->PhysicsParent();
	if (collisionResponseType == Consts::COLLISIONRESPONSE_TERRAIN && other != nullptr && other->IsStatic() && m_collisionCheckTimer <= 0
	    && other->TerrainBounds().Top() < TerrainBounds().Bottom() - 20
	    && other->CollidesLeft() && other->CollidesRight() && other->CollidesBottom()
	    && CollisionMath::CalculateMTD(thisBox->AbsRect(), otherBox->AbsRect()).X != 0)
		TurnHorse();
	EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
}

void EnemyObj_Horse::DropShield(bool burst)
{
	for (ProjectileObj *flame : m_fireShieldList)
	{
		if (burst) flame->RunDestroyAnimation(false);
		flame->Release();
	}
	m_fireShieldList.clear();
}

void EnemyObj_Horse::Kill(bool giveXP)
{
	DropShield(true);
	Sound({ "Enemy_Horse_Dead" });
	EnemyObj::Kill(giveXP);
}

void EnemyObj_Horse::ResetState()
{
	DropShield(false);
	m_turning = false;
	EnemyObj::ResetState();
}

} // namespace RogueCastle
