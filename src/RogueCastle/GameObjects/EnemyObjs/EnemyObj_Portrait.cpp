/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Portrait.cs. */
#include "EnemyObj_Portrait.h"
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
#include <cstdlib>
#include <string>
#include "../../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Portrait::EnemyObj_Portrait(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyPortrait_Character", target, difficulty)
{
	Type = EnemyType::Portrait;
	LockFlip = true;
	/* A random painting in the frame (EnemyObj_Portrait.cs constructor) */
	/* The painting covers the frame, which keeps the hit boxes (the C#
	 * swaps the sprite and adds the boxes by hand, InitializeLogic) */
	m_picture = "FramePicture" + std::to_string(1 + rand() % 16) + "_Sprite";
	m_face = new SpriteObj(m_picture);
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Portrait.cs line 22), so they collapse into one. */
void EnemyObj_Portrait::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Portrait_Miniboss_Name;
		MaxHealth = EnemyEV::Portrait_Miniboss_MaxHealth;
		Damage = EnemyEV::Portrait_Miniboss_Damage;
		XPValue = EnemyEV::Portrait_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Portrait_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Portrait_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Portrait_Miniboss_DropChance;
		Speed = EnemyEV::Portrait_Miniboss_Speed;
		TurnSpeed = EnemyEV::Portrait_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Portrait_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Portrait_Miniboss_Jump;
		CooldownTime = EnemyEV::Portrait_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Portrait_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Portrait_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Portrait_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Portrait_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Portrait_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Portrait_Miniboss_Scale.X, EnemyEV::Portrait_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Portrait_Miniboss_ProjectileScale.X, EnemyEV::Portrait_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Portrait_Miniboss_Tint.R, EnemyEV::Portrait_Miniboss_Tint.G, EnemyEV::Portrait_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Portrait_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Portrait_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Portrait_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Portrait_Miniboss_KnockBack.X, EnemyEV::Portrait_Miniboss_KnockBack.Y);
		/* InitializeLogic: the giant portrait and its painting */
		if (NumChildren() > 0 && !m_giant)
		{
			m_giant = true;
			GetChildAt(0)->ChangeSprite("GiantPortrait_Sprite");
			Scale(Vector2(2, 2));
			SpriteObj *pic = new SpriteObj("Portrait" + std::to_string((rand() % 8)) + "_Sprite");
			pic->Scale(Vector2(0.5f, 0.5f));   // OverrideParentScale
			AddChild(pic);
		}
		break;
	case EXPERT:
		Name = EnemyEV::Portrait_Expert_Name;
		MaxHealth = EnemyEV::Portrait_Expert_MaxHealth;
		Damage = EnemyEV::Portrait_Expert_Damage;
		XPValue = EnemyEV::Portrait_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Portrait_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Portrait_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Portrait_Expert_DropChance;
		Speed = EnemyEV::Portrait_Expert_Speed;
		TurnSpeed = EnemyEV::Portrait_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Portrait_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Portrait_Expert_Jump;
		CooldownTime = EnemyEV::Portrait_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Portrait_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Portrait_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Portrait_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Portrait_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Portrait_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Portrait_Expert_Scale.X, EnemyEV::Portrait_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Portrait_Expert_ProjectileScale.X, EnemyEV::Portrait_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Portrait_Expert_Tint.R, EnemyEV::Portrait_Expert_Tint.G, EnemyEV::Portrait_Expert_Tint.B));
		MeleeRadius = EnemyEV::Portrait_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Portrait_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Portrait_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Portrait_Expert_KnockBack.X, EnemyEV::Portrait_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Portrait_Advanced_Name;
		MaxHealth = EnemyEV::Portrait_Advanced_MaxHealth;
		Damage = EnemyEV::Portrait_Advanced_Damage;
		XPValue = EnemyEV::Portrait_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Portrait_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Portrait_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Portrait_Advanced_DropChance;
		Speed = EnemyEV::Portrait_Advanced_Speed;
		TurnSpeed = EnemyEV::Portrait_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Portrait_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Portrait_Advanced_Jump;
		CooldownTime = EnemyEV::Portrait_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Portrait_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Portrait_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Portrait_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Portrait_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Portrait_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Portrait_Advanced_Scale.X, EnemyEV::Portrait_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Portrait_Advanced_ProjectileScale.X, EnemyEV::Portrait_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Portrait_Advanced_Tint.R, EnemyEV::Portrait_Advanced_Tint.G, EnemyEV::Portrait_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Portrait_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Portrait_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Portrait_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Portrait_Advanced_KnockBack.X, EnemyEV::Portrait_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Portrait_Basic_Name;
		MaxHealth = EnemyEV::Portrait_Basic_MaxHealth;
		Damage = EnemyEV::Portrait_Basic_Damage;
		XPValue = EnemyEV::Portrait_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Portrait_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Portrait_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Portrait_Basic_DropChance;
		Speed = EnemyEV::Portrait_Basic_Speed;
		TurnSpeed = EnemyEV::Portrait_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Portrait_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Portrait_Basic_Jump;
		CooldownTime = EnemyEV::Portrait_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Portrait_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Portrait_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Portrait_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Portrait_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Portrait_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Portrait_Basic_Scale.X, EnemyEV::Portrait_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Portrait_Basic_ProjectileScale.X, EnemyEV::Portrait_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Portrait_Basic_Tint.R, EnemyEV::Portrait_Basic_Tint.G, EnemyEV::Portrait_Basic_Tint.B));
		MeleeRadius = EnemyEV::Portrait_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Portrait_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Portrait_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Portrait_Basic_KnockBack.X, EnemyEV::Portrait_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Portrait::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_Portrait::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	ChasePlayer();
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
}

void EnemyObj_Portrait::Draw(Camera2D *camera)
{
	EnemyObj::Draw(camera);
	if (m_face == nullptr || !Visible() || IsKilled || DifficultyType == MINIBOSS)
		return;
	m_face->Position(Position());
	m_face->Scale(Scale());
	m_face->Rotation(Rotation());
	m_face->Flip(Flip());
	m_face->Opacity(Opacity());
	m_face->Draw(camera);
}

bool EnemyObj_Portrait::InitializeLogic()
{
	LogicSet basicWarningLS(this);
	basicWarningLS.AddAction(RunFunctionLogicAction([this] { m_shake = true; }));
	basicWarningLS.AddAction(DelayLogicAction(1));
	basicWarningLS.AddAction(RunFunctionLogicAction([this] { m_shake = false; }));
	basicWarningLS.AddAction(DelayLogicAction(1));
	LogicSet moveTowardsLS(this);
	moveTowardsLS.AddAction(ChaseLogicAction(m_target, Vector2(), Vector2(), true, 1));
	LogicSet moveTowardsAdvancedLS(this);
	moveTowardsAdvancedLS.AddAction(ChaseLogicAction(m_target, Vector2(), Vector2(), true, 1.75f));
	ThrowAdvancedProjectiles(moveTowardsAdvancedLS, true);
	LogicSet moveTowardsExpertLS(this);
	moveTowardsExpertLS.AddAction(ChaseLogicAction(m_target, Vector2(), Vector2(), true, 1.75f));
	ThrowExpertProjectiles(moveTowardsExpertLS, true);
	LogicSet moveTowardsMiniBosstLS(this);
	moveTowardsMiniBosstLS.AddAction(ChaseLogicAction(m_target, Vector2(), Vector2(), true, 1.25f));
	ThrowProjectiles(moveTowardsMiniBosstLS, true);
	m_generalBasicLB.AddLogicSet(basicWarningLS, moveTowardsLS);
	m_generalAdvancedLB.AddLogicSet(basicWarningLS, moveTowardsAdvancedLS);
	m_generalExpertLB.AddLogicSet(basicWarningLS, moveTowardsExpertLS);
	m_generalMiniBossLB.AddLogicSet(basicWarningLS, moveTowardsMiniBosstLS);
	m_generalCooldownLB.AddLogicSet(basicWarningLS, moveTowardsLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB });
	return true;
}

void EnemyObj_Portrait::ThrowProjectiles(LogicSet &ls, bool)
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
	ls.AddAction(Play3DSoundLogicAction({ "FairyAttack1" }));
	projData.Angle = Vector2(135, 135);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(45, 45);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-45, -45);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-135, -135);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Portrait::ThrowExpertProjectiles(LogicSet &ls, bool)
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
	ls.AddAction(Play3DSoundLogicAction({ "FairyAttack1" }));
	projData.Angle = Vector2(0, 0);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(90, 90);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(180, 180);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Portrait::ThrowAdvancedProjectiles(LogicSet &ls, bool)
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
	ls.AddAction(Play3DSoundLogicAction({ "FairyAttack1" }));
	projData.Angle = Vector2(90, 90);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Portrait::RunBasicLogic()
{
	if (!m_chasing)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			ChasePlayer();
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalBasicLB, 100, 0);
			break;
		case STATE_WANDER:
			break;
		default:
			break;
		}
	}
	else
		RunLogicBlock(true, m_generalBasicLB, 0, 100);
}

void EnemyObj_Portrait::RunAdvancedLogic()
{
	if (!m_chasing)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			ChasePlayer();
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalAdvancedLB, 100, 0);
			break;
		case STATE_WANDER:
			break;
		default:
			break;
		}
	}
	else
		RunLogicBlock(true, m_generalAdvancedLB, 0, 100);
}

void EnemyObj_Portrait::RunExpertLogic()
{
	if (!m_chasing)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			ChasePlayer();
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalExpertLB, 100, 0);
			break;
		case STATE_WANDER:
			break;
		default:
			break;
		}
	}
	else
		RunLogicBlock(true, m_generalExpertLB, 0, 100);
}

void EnemyObj_Portrait::RunMinibossLogic()
{
	if (!m_chasing)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			m_chasing = true;
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalMiniBossLB, 100, 0);
			break;
		case STATE_WANDER:
			break;
		default:
			break;
		}
	}
	else
		RunLogicBlock(true, m_generalMiniBossLB, 0, 100);
}

EnemyObj_Portrait::~EnemyObj_Portrait()
{
	delete m_face;
}

void EnemyObj_Portrait::ChasePlayer()
{
	/* Hit, touched or approached: the portrait wakes up for good */
	if (m_chasing) return;
	StopLogic();
	m_chasing = true;
	Orientation = m_target->X() < X() ? 0 : (float) M_PI;
}

void EnemyObj_Portrait::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	if (otherBox->PhysicsParent() == (IPhysicsObj *) m_target) ChasePlayer();
	EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
}

void EnemyObj_Portrait::UpdateEnemy(GameTime *gameTime)
{
	const float dt = (float) gameTime->ElapsedGameTime;
	m_time += dt;
	if (!m_chasing)
	{
		if (DifficultyType != MINIBOSS)
			Rotation(m_shake ? sinf(m_time * 15) * 2 : 0);
		return;
	}
	// Spinning, with its true face (ChangePortrait)
	Rotation(Rotation() + (DifficultyType == MINIBOSS ? 420 : 600) * dt);
	const std::string face = "EnemyPortrait" + std::to_string((int) DifficultyType) + "_Sprite";
	if (m_face != nullptr && m_face->SpriteName() != face)
	{
		Audio::PlaySound("FinalBoss_St2_BlockLaugh");
		m_face->ChangeSprite(face);
		if (DifficultyType == MINIBOSS && NumChildren() > 1)
			GetChildAt(1)->Visible(false);
	}
}

} // namespace RogueCastle
