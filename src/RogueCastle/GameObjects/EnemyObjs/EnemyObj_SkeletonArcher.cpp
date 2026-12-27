/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_SkeletonArcher.cs. */
#include "EnemyObj_SkeletonArcher.h"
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

EnemyObj_SkeletonArcher::EnemyObj_SkeletonArcher(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemySkeletonArcherIdle_Character", target, difficulty)
{
	Type = EnemyType::SkeletonArcher;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_SkeletonArcher.cs line 22), so they collapse into one. */
void EnemyObj_SkeletonArcher::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::SkeletonArcher_Miniboss_Name;
		MaxHealth = EnemyEV::SkeletonArcher_Miniboss_MaxHealth;
		Damage = EnemyEV::SkeletonArcher_Miniboss_Damage;
		XPValue = EnemyEV::SkeletonArcher_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::SkeletonArcher_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SkeletonArcher_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::SkeletonArcher_Miniboss_DropChance;
		Speed = EnemyEV::SkeletonArcher_Miniboss_Speed;
		TurnSpeed = EnemyEV::SkeletonArcher_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::SkeletonArcher_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::SkeletonArcher_Miniboss_Jump;
		CooldownTime = EnemyEV::SkeletonArcher_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::SkeletonArcher_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SkeletonArcher_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SkeletonArcher_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SkeletonArcher_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SkeletonArcher_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::SkeletonArcher_Miniboss_Scale.X, EnemyEV::SkeletonArcher_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SkeletonArcher_Miniboss_ProjectileScale.X, EnemyEV::SkeletonArcher_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SkeletonArcher_Miniboss_Tint.R, EnemyEV::SkeletonArcher_Miniboss_Tint.G, EnemyEV::SkeletonArcher_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::SkeletonArcher_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::SkeletonArcher_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::SkeletonArcher_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::SkeletonArcher_Miniboss_KnockBack.X, EnemyEV::SkeletonArcher_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::SkeletonArcher_Expert_Name;
		MaxHealth = EnemyEV::SkeletonArcher_Expert_MaxHealth;
		Damage = EnemyEV::SkeletonArcher_Expert_Damage;
		XPValue = EnemyEV::SkeletonArcher_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::SkeletonArcher_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SkeletonArcher_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::SkeletonArcher_Expert_DropChance;
		Speed = EnemyEV::SkeletonArcher_Expert_Speed;
		TurnSpeed = EnemyEV::SkeletonArcher_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::SkeletonArcher_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::SkeletonArcher_Expert_Jump;
		CooldownTime = EnemyEV::SkeletonArcher_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::SkeletonArcher_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SkeletonArcher_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SkeletonArcher_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SkeletonArcher_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SkeletonArcher_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::SkeletonArcher_Expert_Scale.X, EnemyEV::SkeletonArcher_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SkeletonArcher_Expert_ProjectileScale.X, EnemyEV::SkeletonArcher_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SkeletonArcher_Expert_Tint.R, EnemyEV::SkeletonArcher_Expert_Tint.G, EnemyEV::SkeletonArcher_Expert_Tint.B));
		MeleeRadius = EnemyEV::SkeletonArcher_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::SkeletonArcher_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::SkeletonArcher_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::SkeletonArcher_Expert_KnockBack.X, EnemyEV::SkeletonArcher_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::SkeletonArcher_Advanced_Name;
		MaxHealth = EnemyEV::SkeletonArcher_Advanced_MaxHealth;
		Damage = EnemyEV::SkeletonArcher_Advanced_Damage;
		XPValue = EnemyEV::SkeletonArcher_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::SkeletonArcher_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SkeletonArcher_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::SkeletonArcher_Advanced_DropChance;
		Speed = EnemyEV::SkeletonArcher_Advanced_Speed;
		TurnSpeed = EnemyEV::SkeletonArcher_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::SkeletonArcher_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::SkeletonArcher_Advanced_Jump;
		CooldownTime = EnemyEV::SkeletonArcher_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::SkeletonArcher_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SkeletonArcher_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SkeletonArcher_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SkeletonArcher_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SkeletonArcher_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::SkeletonArcher_Advanced_Scale.X, EnemyEV::SkeletonArcher_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SkeletonArcher_Advanced_ProjectileScale.X, EnemyEV::SkeletonArcher_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SkeletonArcher_Advanced_Tint.R, EnemyEV::SkeletonArcher_Advanced_Tint.G, EnemyEV::SkeletonArcher_Advanced_Tint.B));
		MeleeRadius = EnemyEV::SkeletonArcher_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::SkeletonArcher_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::SkeletonArcher_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::SkeletonArcher_Advanced_KnockBack.X, EnemyEV::SkeletonArcher_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::SkeletonArcher_Basic_Name;
		MaxHealth = EnemyEV::SkeletonArcher_Basic_MaxHealth;
		Damage = EnemyEV::SkeletonArcher_Basic_Damage;
		XPValue = EnemyEV::SkeletonArcher_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::SkeletonArcher_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::SkeletonArcher_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::SkeletonArcher_Basic_DropChance;
		Speed = EnemyEV::SkeletonArcher_Basic_Speed;
		TurnSpeed = EnemyEV::SkeletonArcher_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::SkeletonArcher_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::SkeletonArcher_Basic_Jump;
		CooldownTime = EnemyEV::SkeletonArcher_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::SkeletonArcher_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::SkeletonArcher_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::SkeletonArcher_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::SkeletonArcher_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::SkeletonArcher_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::SkeletonArcher_Basic_Scale.X, EnemyEV::SkeletonArcher_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::SkeletonArcher_Basic_ProjectileScale.X, EnemyEV::SkeletonArcher_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::SkeletonArcher_Basic_Tint.R, EnemyEV::SkeletonArcher_Basic_Tint.G, EnemyEV::SkeletonArcher_Basic_Tint.B));
		MeleeRadius = EnemyEV::SkeletonArcher_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::SkeletonArcher_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::SkeletonArcher_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::SkeletonArcher_Basic_KnockBack.X, EnemyEV::SkeletonArcher_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_SkeletonArcher::InitializeEV()
{
	InitializeOne(DifficultyType);
	if (NumChildren() > 1)   /* EnemyObj_SkeletonArcher.cs line 403 */
		GetChildAt(1)->TextureColor(GetChildAt(0)->TextureColor());
}

bool EnemyObj_SkeletonArcher::InitializeLogic()
{
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.2f, 0.75f));
	ProjectileData projData(this);
	projData.SpriteName = "ArrowProjectile_Sprite";
	projData.SourceAnchor = Vector2(10,-20);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = true;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	projData.FollowArc = true;
	LogicSet fireStraightProjectile(this);
	fireStraightProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-20, -20);
	fireStraightProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireStraightProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireStraightProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireStraightProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireStraightProjectile.AddAction(DelayLogicAction(m_fireDelay));
	fireStraightProjectile.AddAction(FireProjectileLogicAction(projData));
	fireStraightProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireStraightProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireStraightProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireStraightProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireStraightAdvancedProjectile(this);
	fireStraightAdvancedProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-20, -20);
	fireStraightAdvancedProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireStraightAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireStraightAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireStraightAdvancedProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireStraightAdvancedProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-20, -20);
	fireStraightAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-50, -50);
	fireStraightAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	fireStraightAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireStraightAdvancedProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireStraightAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightAdvancedProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireStraightAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireStraightExpertProjectile(this);
	fireStraightExpertProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-35, -35);
	fireStraightExpertProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireStraightExpertProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireStraightExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireStraightExpertProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireStraightExpertProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-35, -35);
	fireStraightExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-15, -15);
	fireStraightExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-55, -55);
	fireStraightExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	fireStraightExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireStraightExpertProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireStraightExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightExpertProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireStraightExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireStraightExpertProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireArchProjectile(this);
	fireArchProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-50, -50);
	fireArchProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireArchProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireArchProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireArchProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireArchProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-50, -50);
	fireArchProjectile.AddAction(FireProjectileLogicAction(projData));
	fireArchProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireArchProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireArchProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireArchProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireArchAdvancedProjectile(this);
	fireArchAdvancedProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-50, -50);
	fireArchAdvancedProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireArchAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireArchAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireArchAdvancedProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireArchAdvancedProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-50, -50);
	fireArchAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	fireArchAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	fireArchAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireArchAdvancedProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireArchAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchAdvancedProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireArchAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireArchExpertProjectile(this);
	fireArchExpertProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-60, -60);
	fireArchExpertProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireArchExpertProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireArchExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireArchExpertProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireArchExpertProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-60, -60);
	fireArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-75, -75);
	fireArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-45, -45);
	fireArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	fireArchExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireArchExpertProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireArchExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchExpertProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireArchExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireArchExpertProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireHighArchProjectile(this);
	fireHighArchProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-70, -70);
	fireHighArchProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireHighArchProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireHighArchProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireHighArchProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireHighArchProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-70, -70);
	fireHighArchProjectile.AddAction(FireProjectileLogicAction(projData));
	fireHighArchProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireHighArchProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireHighArchProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireHighArchProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireHighArchAdvancedProjectile(this);
	fireHighArchAdvancedProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-55, -55);
	fireHighArchAdvancedProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireHighArchAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireHighArchAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireHighArchAdvancedProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireHighArchAdvancedProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-55, -55);
	fireHighArchAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-85, -85);
	fireHighArchAdvancedProjectile.AddAction(FireProjectileLogicAction(projData));
	fireHighArchAdvancedProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireHighArchAdvancedProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireHighArchAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchAdvancedProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireHighArchAdvancedProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchAdvancedProjectile.AddAction(LockFaceDirectionLogicAction(false));
	LogicSet fireHighArchExpertProjectile(this);
	fireHighArchExpertProjectile.AddAction(ChangeSpriteLogicAction("EnemySkeletonArcherAttack_Character", false, false));
	projData.Angle = Vector2(-90, -90);
	fireHighArchExpertProjectile.AddAction(RunFunctionLogicAction([=] { AngleArcher(projData.Angle.X); }));
	fireHighArchExpertProjectile.AddAction(LockFaceDirectionLogicAction(true));
	fireHighArchExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Load" }));
	fireHighArchExpertProjectile.AddAction(PlayAnimationLogicAction("Start", "BeginAttack"));
	fireHighArchExpertProjectile.AddAction(DelayLogicAction(m_fireDelay));
	projData.Angle = Vector2(-90, -90);
	fireHighArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-85, -85);
	fireHighArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-95, -95);
	fireHighArchExpertProjectile.AddAction(FireProjectileLogicAction(projData));
	fireHighArchExpertProjectile.AddAction(Play3DSoundLogicAction({ "SkeletonArcher_Attack_01", "SkeletonArcher_Attack_02", "SkeletonArcher_Attack_03" }));
	fireHighArchExpertProjectile.AddAction(PlayAnimationLogicAction("Attack", "EndAttack"));
	fireHighArchExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchExpertProjectile.AddAction(RunFunctionLogicAction([this] { GetChildAt(1)->Rotation(0); }));
	fireHighArchExpertProjectile.AddAction(DelayLogicAction(0.5f));
	fireHighArchExpertProjectile.AddAction(LockFaceDirectionLogicAction(false));
	m_generalBasicLB.AddLogicSet(walkStopLS, fireStraightProjectile, fireHighArchProjectile, fireArchProjectile);
	m_generalAdvancedLB.AddLogicSet(walkStopLS, fireStraightAdvancedProjectile, fireHighArchAdvancedProjectile, fireArchAdvancedProjectile);
	m_generalExpertLB.AddLogicSet(walkStopLS, fireStraightExpertProjectile, fireHighArchExpertProjectile, fireArchExpertProjectile);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB });
	return true;
}

void EnemyObj_SkeletonArcher::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 50, 15,15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 15, 50, 15);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 15, 15, 50);
		break;
	case STATE_WANDER:
		RunLogicBlock(false, m_generalBasicLB, 100, 0, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SkeletonArcher::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(false, m_generalAdvancedLB, 20, 50, 15, 15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(false, m_generalAdvancedLB, 20, 15, 50, 15);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalAdvancedLB, 20, 15, 15, 50);
		break;
	case STATE_WANDER:
		RunLogicBlock(false, m_generalAdvancedLB, 100, 0, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SkeletonArcher::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(false, m_generalExpertLB, 20, 15, 50, 15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(false, m_generalExpertLB, 20, 50, 15, 15);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalExpertLB, 20, 15, 15, 50);
		break;
	case STATE_WANDER:
		RunLogicBlock(false, m_generalExpertLB, 100, 0, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SkeletonArcher::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 50, 15, 15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 15, 50, 15);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(false, m_generalBasicLB, 20, 15, 15, 50);
		break;
	case STATE_WANDER:
		RunLogicBlock(false, m_generalBasicLB, 100, 0, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_SkeletonArcher::AngleArcher(float angle)
{
	GetChildAt(1)->Rotation(Flip() == SpriteEffects::None ? angle : -angle);
}

void EnemyObj_SkeletonArcher::ResetState()
{
	GetChildAt(1)->Rotation(0);
	EnemyObj::ResetState();
}

} // namespace RogueCastle
