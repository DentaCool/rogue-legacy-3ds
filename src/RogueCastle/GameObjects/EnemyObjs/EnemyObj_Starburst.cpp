/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Starburst.cs. */
#include "EnemyObj_Starburst.h"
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
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Starburst::EnemyObj_Starburst(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyStarburstIdle_Character", target, difficulty)
{
	Type = EnemyType::Starburst;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Starburst.cs line 22), so they collapse into one. */
void EnemyObj_Starburst::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Starburst_Miniboss_Name;
		MaxHealth = EnemyEV::Starburst_Miniboss_MaxHealth;
		Damage = EnemyEV::Starburst_Miniboss_Damage;
		XPValue = EnemyEV::Starburst_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Starburst_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Starburst_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Starburst_Miniboss_DropChance;
		Speed = EnemyEV::Starburst_Miniboss_Speed;
		TurnSpeed = EnemyEV::Starburst_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Starburst_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Starburst_Miniboss_Jump;
		CooldownTime = EnemyEV::Starburst_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Starburst_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Starburst_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Starburst_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Starburst_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Starburst_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Starburst_Miniboss_Scale.X, EnemyEV::Starburst_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Starburst_Miniboss_ProjectileScale.X, EnemyEV::Starburst_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Starburst_Miniboss_Tint.R, EnemyEV::Starburst_Miniboss_Tint.G, EnemyEV::Starburst_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Starburst_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Starburst_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Starburst_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Starburst_Miniboss_KnockBack.X, EnemyEV::Starburst_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::Starburst_Expert_Name;
		MaxHealth = EnemyEV::Starburst_Expert_MaxHealth;
		Damage = EnemyEV::Starburst_Expert_Damage;
		XPValue = EnemyEV::Starburst_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Starburst_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Starburst_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Starburst_Expert_DropChance;
		Speed = EnemyEV::Starburst_Expert_Speed;
		TurnSpeed = EnemyEV::Starburst_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Starburst_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Starburst_Expert_Jump;
		CooldownTime = EnemyEV::Starburst_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Starburst_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Starburst_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Starburst_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Starburst_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Starburst_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Starburst_Expert_Scale.X, EnemyEV::Starburst_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Starburst_Expert_ProjectileScale.X, EnemyEV::Starburst_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Starburst_Expert_Tint.R, EnemyEV::Starburst_Expert_Tint.G, EnemyEV::Starburst_Expert_Tint.B));
		MeleeRadius = EnemyEV::Starburst_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Starburst_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Starburst_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Starburst_Expert_KnockBack.X, EnemyEV::Starburst_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Starburst_Advanced_Name;
		MaxHealth = EnemyEV::Starburst_Advanced_MaxHealth;
		Damage = EnemyEV::Starburst_Advanced_Damage;
		XPValue = EnemyEV::Starburst_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Starburst_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Starburst_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Starburst_Advanced_DropChance;
		Speed = EnemyEV::Starburst_Advanced_Speed;
		TurnSpeed = EnemyEV::Starburst_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Starburst_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Starburst_Advanced_Jump;
		CooldownTime = EnemyEV::Starburst_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Starburst_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Starburst_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Starburst_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Starburst_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Starburst_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Starburst_Advanced_Scale.X, EnemyEV::Starburst_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Starburst_Advanced_ProjectileScale.X, EnemyEV::Starburst_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Starburst_Advanced_Tint.R, EnemyEV::Starburst_Advanced_Tint.G, EnemyEV::Starburst_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Starburst_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Starburst_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Starburst_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Starburst_Advanced_KnockBack.X, EnemyEV::Starburst_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Starburst_Basic_Name;
		MaxHealth = EnemyEV::Starburst_Basic_MaxHealth;
		Damage = EnemyEV::Starburst_Basic_Damage;
		XPValue = EnemyEV::Starburst_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Starburst_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Starburst_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Starburst_Basic_DropChance;
		Speed = EnemyEV::Starburst_Basic_Speed;
		TurnSpeed = EnemyEV::Starburst_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Starburst_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Starburst_Basic_Jump;
		CooldownTime = EnemyEV::Starburst_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Starburst_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Starburst_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Starburst_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Starburst_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Starburst_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Starburst_Basic_Scale.X, EnemyEV::Starburst_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Starburst_Basic_ProjectileScale.X, EnemyEV::Starburst_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Starburst_Basic_Tint.R, EnemyEV::Starburst_Basic_Tint.G, EnemyEV::Starburst_Basic_Tint.B));
		MeleeRadius = EnemyEV::Starburst_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Starburst_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Starburst_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Starburst_Basic_KnockBack.X, EnemyEV::Starburst_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Starburst::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Starburst::InitializeLogic()
{
	ProjectileData projData(this);
	projData.SpriteName = "TurretProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	LogicSet fireProjectileBasicLS(this);
	projData.Angle = Vector2(0, 0);
	fireProjectileBasicLS.AddAction(RunFunctionLogicAction([this] { FireAnimation(); }));
	fireProjectileBasicLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileBasicLS.AddAction(Play3DSoundLogicAction({ "Eyeball_ProjectileAttack" }));
	fireProjectileBasicLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	fireProjectileBasicLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(90, 90);
	fireProjectileBasicLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(180, 180);
	fireProjectileBasicLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileBasicLS.AddAction(ChangeSpriteLogicAction("EnemyStarburstIdle_Character", true, true));
	fireProjectileBasicLS.AddAction(DelayLogicAction(1.0f, 1.0f));
	fireProjectileBasicLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileAdvancedLS(this);
	projData.Angle = Vector2(45, 45);
	fireProjectileAdvancedLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileAdvancedLS.AddAction(RunFunctionLogicAction([this] { FireAnimation(); }));
	fireProjectileAdvancedLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileAdvancedLS.AddAction(Play3DSoundLogicAction({ "Eyeball_ProjectileAttack" }));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-45, -45);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(135, 135);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-135, -135);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(90, 90);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(180, 180);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(0, 0);
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyStarburstIdle_Character", true, true));
	fireProjectileAdvancedLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(1.0f, 1.0f));
	fireProjectileAdvancedLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileExpertLS(this);
	projData.Angle = Vector2(45, 45);
	projData.CollidesWithTerrain = false;
	projData.SpriteName = "GhostProjectile_Sprite";
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { FireAnimation(); }));
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileExpertLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileExpertLS.AddAction(Play3DSoundLogicAction({ "Eyeball_ProjectileAttack" }));
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-45, -45);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(135, 135);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-135, -135);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(90, 90);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(180, 180);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(0, 0);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileExpertLS.AddAction(ChangeSpriteLogicAction("EnemyStarburstIdle_Character", true, true));
	fireProjectileExpertLS.AddAction(DelayLogicAction(1.0f, 1.0f));
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { FireAnimation(); }));
	fireProjectileExpertLS.AddAction(Play3DSoundLogicAction({ "Eyeball_ProjectileAttack" }));
	projData.Angle = Vector2(25, 25);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-25, -25);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(115, 115);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-115, -115);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-70, -70);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(70, 70);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(160, 160);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-160, -160);
	fireProjectileExpertLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileExpertLS.AddAction(ChangeSpriteLogicAction("EnemyStarburstIdle_Character", true, true));
	fireProjectileExpertLS.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(45); }));
	fireProjectileExpertLS.AddAction(DelayLogicAction(1.25f, 1.25f));
	fireProjectileExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet doNothing(this);
	doNothing.AddAction(DelayLogicAction(0.5f, 0.5f));
	m_generalBasicLB.AddLogicSet(fireProjectileBasicLS, doNothing);
	m_generalAdvancedLB.AddLogicSet(fireProjectileAdvancedLS, doNothing);
	m_generalExpertLB.AddLogicSet(fireProjectileExpertLS, doNothing);
	m_generalMiniBossLB.AddLogicSet(fireProjectileAdvancedLS, doNothing);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB });
	return true;
}

void EnemyObj_Starburst::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 100, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Starburst::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 100, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Starburst::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 100, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 0, 100);
		break;
	default:
		break;
	}
}

void EnemyObj_Starburst::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalMiniBossLB, 60, 40, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Starburst::FireAnimation()
{
	ChangeSprite("EnemyStarburstAttack_Character");
	GetChildAt(0)->PlayAnimation(true);
	GetChildAt(1)->PlayAnimation(false);
}

} // namespace RogueCastle
