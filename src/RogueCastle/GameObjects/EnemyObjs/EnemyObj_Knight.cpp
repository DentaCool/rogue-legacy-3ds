/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Knight.cs. */
#include "EnemyObj_Knight.h"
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

EnemyObj_Knight::EnemyObj_Knight(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemySpearKnightIdle_Character", target, difficulty)
{
	Type = EnemyType::Knight;
}

/* The difficulty blocks of InitializeEV only differ by their EV names, so
 * the four cases collapse into one (EnemyObj_Knight.cs line 33). */
void EnemyObj_Knight::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Knight_Miniboss_Name;
		MaxHealth = EnemyEV::Knight_Miniboss_MaxHealth;
		Damage = EnemyEV::Knight_Miniboss_Damage;
		XPValue = EnemyEV::Knight_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Knight_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Knight_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Knight_Miniboss_DropChance;
		Speed = EnemyEV::Knight_Miniboss_Speed;
		TurnSpeed = EnemyEV::Knight_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Knight_Miniboss_ProjectileSpeed;
		CooldownTime = EnemyEV::Knight_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Knight_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Knight_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Knight_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Knight_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Knight_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Knight_Miniboss_Scale.X, EnemyEV::Knight_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Knight_Miniboss_ProjectileScale.X, EnemyEV::Knight_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 1)
			GetChildAt(1)->TextureColor(Color(EnemyEV::Knight_Miniboss_Tint.R, EnemyEV::Knight_Miniboss_Tint.G, EnemyEV::Knight_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Knight_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Knight_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Knight_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Knight_Miniboss_KnockBack.X, EnemyEV::Knight_Miniboss_KnockBack.Y);
		/* EnemyObj_Knight.cs line 31. */
		AttackThrustDelay = 0.65f;
		AttackThrustSpeed = 2300;
		AttackThrustDuration = 0.25f;
		break;
	case EXPERT:
		Name = EnemyEV::Knight_Expert_Name;
		MaxHealth = EnemyEV::Knight_Expert_MaxHealth;
		Damage = EnemyEV::Knight_Expert_Damage;
		XPValue = EnemyEV::Knight_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Knight_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Knight_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Knight_Expert_DropChance;
		Speed = EnemyEV::Knight_Expert_Speed;
		TurnSpeed = EnemyEV::Knight_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Knight_Expert_ProjectileSpeed;
		CooldownTime = EnemyEV::Knight_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Knight_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Knight_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Knight_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Knight_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Knight_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Knight_Expert_Scale.X, EnemyEV::Knight_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Knight_Expert_ProjectileScale.X, EnemyEV::Knight_Expert_ProjectileScale.Y);
		if (NumChildren() > 1)
			GetChildAt(1)->TextureColor(Color(EnemyEV::Knight_Expert_Tint.R, EnemyEV::Knight_Expert_Tint.G, EnemyEV::Knight_Expert_Tint.B));
		MeleeRadius = EnemyEV::Knight_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Knight_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Knight_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Knight_Expert_KnockBack.X, EnemyEV::Knight_Expert_KnockBack.Y);
		/* EnemyObj_Knight.cs line 25. */
		AttackThrustDelay = 0.65f;
		AttackThrustSpeed = 1750;
		AttackThrustDuration = 0.25f;
		break;
	case ADVANCED:
		Name = EnemyEV::Knight_Advanced_Name;
		MaxHealth = EnemyEV::Knight_Advanced_MaxHealth;
		Damage = EnemyEV::Knight_Advanced_Damage;
		XPValue = EnemyEV::Knight_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Knight_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Knight_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Knight_Advanced_DropChance;
		Speed = EnemyEV::Knight_Advanced_Speed;
		TurnSpeed = EnemyEV::Knight_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Knight_Advanced_ProjectileSpeed;
		CooldownTime = EnemyEV::Knight_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Knight_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Knight_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Knight_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Knight_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Knight_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Knight_Advanced_Scale.X, EnemyEV::Knight_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Knight_Advanced_ProjectileScale.X, EnemyEV::Knight_Advanced_ProjectileScale.Y);
		if (NumChildren() > 1)
			GetChildAt(1)->TextureColor(Color(EnemyEV::Knight_Advanced_Tint.R, EnemyEV::Knight_Advanced_Tint.G, EnemyEV::Knight_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Knight_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Knight_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Knight_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Knight_Advanced_KnockBack.X, EnemyEV::Knight_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Knight_Basic_Name;
		MaxHealth = EnemyEV::Knight_Basic_MaxHealth;
		Damage = EnemyEV::Knight_Basic_Damage;
		XPValue = EnemyEV::Knight_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Knight_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Knight_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Knight_Basic_DropChance;
		Speed = EnemyEV::Knight_Basic_Speed;
		TurnSpeed = EnemyEV::Knight_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Knight_Basic_ProjectileSpeed;
		CooldownTime = EnemyEV::Knight_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Knight_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Knight_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Knight_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Knight_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Knight_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Knight_Basic_Scale.X, EnemyEV::Knight_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Knight_Basic_ProjectileScale.X, EnemyEV::Knight_Basic_ProjectileScale.Y);
		if (NumChildren() > 1)
			GetChildAt(1)->TextureColor(Color(EnemyEV::Knight_Basic_Tint.R, EnemyEV::Knight_Basic_Tint.G, EnemyEV::Knight_Basic_Tint.B));
		MeleeRadius = EnemyEV::Knight_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Knight_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Knight_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Knight_Basic_KnockBack.X, EnemyEV::Knight_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Knight::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_Knight::UpdateEnemy(GameTime *gameTime)
{
	/* DisplayThrustDustEffect: 20 pairs of clouds in 0.3 s */
	if (m_dustLeft > 0)
		for (m_dustTime += (float) gameTime->ElapsedGameTime; m_dustLeft > 0 && m_dustTime > 0; m_dustTime -= 0.015f, m_dustLeft--)
			for (int i = 0; i < 2; i++) m_levelScreen->Effects().DisplayDustEffect(this);
	if (SpriteName() == "EnemySpearKnightWalk_Character")
	{
		FrameSound(0, 1, "KnightWalk1", "KnightWalk2");
		FrameSound(1, 6, "KnightWalk1", "KnightWalk2");
	}
}

bool EnemyObj_Knight::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightWalk_Character", true, true));
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(DelayLogicAction(0.2f, 1.0f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightWalk_Character", true, true));
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(DelayLogicAction(0.2f, 1.0f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.2f, 1.0f));
	LogicSet attackThrustLS(this);
	attackThrustLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackThrustLS.AddAction(LockFaceDirectionLogicAction(true));
	attackThrustLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack_Character"));
	attackThrustLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackThrustLS.AddAction(DelayLogicAction(AttackThrustDelay));
	attackThrustLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackThrustLS.AddAction(MoveDirectionLogicAction(AttackThrustSpeed));
	attackThrustLS.AddAction(RunFunctionLogicAction([this] { m_dustLeft = 20; m_dustTime = 0; }));
	attackThrustLS.AddAction(PlayAnimationLogicAction("AttackStart","End", false), Parallel);
	attackThrustLS.AddAction(DelayLogicAction(AttackThrustDuration));
	attackThrustLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackThrustLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	attackThrustLS.AddAction(DelayLogicAction(0.3f));
	attackThrustLS.AddAction(LockFaceDirectionLogicAction(false));
	attackThrustLS.Tag = LogicSetType_ATTACK;
	LogicSet attackThrustExpertLS(this);
	attackThrustExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackThrustExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	attackThrustExpertLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack_Character"));
	attackThrustExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackThrustExpertLS.AddAction(DelayLogicAction(AttackThrustDelayExpert));
	attackThrustExpertLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackThrustExpertLS.AddAction(MoveDirectionLogicAction(AttackThrustSpeedExpert));
	attackThrustExpertLS.AddAction(RunFunctionLogicAction([this] { m_dustLeft = 20; m_dustTime = 0; }));
	attackThrustExpertLS.AddAction(PlayAnimationLogicAction("AttackStart","End", false), Parallel);
	attackThrustExpertLS.AddAction(DelayLogicAction(AttackThrustDurationExpert));
	attackThrustExpertLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackThrustExpertLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	attackThrustExpertLS.AddAction(DelayLogicAction(0.3f));
	attackThrustExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	attackThrustExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet attackThrustMinibossLS(this);
	attackThrustMinibossLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(true));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack_Character"));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackThrustMinibossLS.AddAction(DelayLogicAction(AttackThrustDelayMiniBoss));
	attackThrustMinibossLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackThrustMinibossLS.AddAction(MoveDirectionLogicAction(AttackThrustSpeedMiniBoss));
	attackThrustMinibossLS.AddAction(RunFunctionLogicAction([this] { m_dustLeft = 20; m_dustTime = 0; }));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("AttackStart", "End", false), Parallel);
	attackThrustMinibossLS.AddAction(DelayLogicAction(AttackThrustDurationMiniBoss));
	attackThrustMinibossLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(false));
	attackThrustMinibossLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(true));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack_Character"));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackThrustMinibossLS.AddAction(DelayLogicAction(0.25f));
	attackThrustMinibossLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackThrustMinibossLS.AddAction(MoveDirectionLogicAction(AttackThrustSpeedMiniBoss));
	attackThrustMinibossLS.AddAction(RunFunctionLogicAction([this] { m_dustLeft = 20; m_dustTime = 0; }));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("AttackStart", "End", false), Parallel);
	attackThrustMinibossLS.AddAction(DelayLogicAction(AttackThrustDurationMiniBoss));
	attackThrustMinibossLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(false));
	attackThrustMinibossLS.AddAction(MoveLogicAction(m_target, true, 0));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(true));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack_Character"));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	attackThrustMinibossLS.AddAction(DelayLogicAction(0.25f));
	attackThrustMinibossLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	attackThrustMinibossLS.AddAction(MoveDirectionLogicAction(AttackThrustSpeedMiniBoss));
	attackThrustMinibossLS.AddAction(RunFunctionLogicAction([this] { m_dustLeft = 20; m_dustTime = 0; }));
	attackThrustMinibossLS.AddAction(PlayAnimationLogicAction("AttackStart", "End", false), Parallel);
	attackThrustMinibossLS.AddAction(DelayLogicAction(AttackThrustDurationMiniBoss));
	attackThrustMinibossLS.AddAction(MoveLogicAction(nullptr, true, 0));
	attackThrustMinibossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	attackThrustMinibossLS.AddAction(DelayLogicAction(0.3f));
	attackThrustMinibossLS.AddAction(LockFaceDirectionLogicAction(false));
	attackThrustMinibossLS.Tag = LogicSetType_ATTACK;
	ProjectileData projData(this);
	projData.SpriteName = "EnemySpearKnightWave_Sprite";
	projData.SourceAnchor = Vector2(30, 0);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(0,0);
	projData.Scale = ProjectileScale;
	LogicSet throwSpearLS(this);
	throwSpearLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwSpearLS.AddAction(LockFaceDirectionLogicAction(true));
	throwSpearLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearLS.AddAction(DelayLogicAction(AttackProjectileDelay));
	throwSpearLS.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	throwSpearLS.AddAction(Play3DSoundLogicAction({ "SpearKnight_Projectile" }));
	throwSpearLS.AddAction(FireProjectileLogicAction(projData));
	throwSpearLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	throwSpearLS.AddAction(DelayLogicAction(0.3f));
	throwSpearLS.AddAction(LockFaceDirectionLogicAction(false));
	throwSpearLS.Tag = LogicSetType_ATTACK;
	LogicSet throwSpearExpertLS(this);
	throwSpearExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwSpearExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	throwSpearExpertLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearExpertLS.AddAction(DelayLogicAction(AttackProjectileExpertDelay));
	ThrowThreeProjectiles(throwSpearExpertLS);
	throwSpearExpertLS.AddAction(DelayLogicAction(0.3f));
	throwSpearExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	throwSpearExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet throwSpearMiniBossLS(this);
	throwSpearMiniBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwSpearMiniBossLS.AddAction(LockFaceDirectionLogicAction(true));
	throwSpearMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossLS.AddAction(DelayLogicAction(AttackProjectileMinibossDelay));
	throwSpearMiniBossLS.AddAction(Play3DSoundLogicAction({ "SpearKnight_Projectile" }));
	throwSpearMiniBossLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 30.0f); }));
	ThrowTwoProjectiles(throwSpearMiniBossLS);
	throwSpearMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossLS.AddAction(DelayLogicAction(0.05f));
	ThrowThreeProjectiles(throwSpearMiniBossLS);
	throwSpearMiniBossLS.AddAction(DelayLogicAction(0.05f));
	throwSpearMiniBossLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossLS.AddAction(DelayLogicAction(0.05f));
	ThrowTwoProjectiles(throwSpearMiniBossLS);
	throwSpearMiniBossLS.AddAction(DelayLogicAction(0.5f));
	throwSpearMiniBossLS.AddAction(LockFaceDirectionLogicAction(false));
	throwSpearMiniBossLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / EnemyEV::Knight_Miniboss_AnimationDelay); }));
	throwSpearMiniBossLS.Tag = LogicSetType_ATTACK;
	LogicSet throwSpearMiniBossAltLS(this);
	throwSpearMiniBossAltLS.AddAction(MoveLogicAction(m_target, true, 0));
	throwSpearMiniBossAltLS.AddAction(LockFaceDirectionLogicAction(true));
	throwSpearMiniBossAltLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossAltLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossAltLS.AddAction(DelayLogicAction(AttackProjectileMinibossDelay));
	throwSpearMiniBossAltLS.AddAction(Play3DSoundLogicAction({ "SpearKnight_Projectile" }));
	throwSpearMiniBossAltLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 30.0f); }));
	ThrowThreeProjectiles(throwSpearMiniBossAltLS);
	throwSpearMiniBossAltLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossAltLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossAltLS.AddAction(DelayLogicAction(0.05f));
	ThrowTwoProjectiles(throwSpearMiniBossAltLS);
	throwSpearMiniBossAltLS.AddAction(DelayLogicAction(0.05f));
	throwSpearMiniBossAltLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightAttack2_Character"));
	throwSpearMiniBossAltLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	throwSpearMiniBossAltLS.AddAction(DelayLogicAction(0.05f));
	ThrowThreeProjectiles(throwSpearMiniBossAltLS);
	throwSpearMiniBossAltLS.AddAction(DelayLogicAction(0.5f));
	throwSpearMiniBossAltLS.AddAction(LockFaceDirectionLogicAction(false));
	throwSpearMiniBossAltLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / EnemyEV::Knight_Miniboss_AnimationDelay); }));
	throwSpearMiniBossAltLS.Tag = LogicSetType_ATTACK;
	LogicSet jumpSpearMany(this);
	attackThrustLS.AddAction(ChangeSpriteLogicAction("EnemySpearKnightIdle_Character", true, true));
	jumpSpearMany.AddAction(MoveLogicAction(m_target, false, 300));
	jumpSpearMany.AddAction(JumpLogicAction());
	jumpSpearMany.AddAction(DelayLogicAction(0.3f));
	jumpSpearMany.AddAction(GroundCheckLogicAction());
	jumpSpearMany.AddAction(JumpLogicAction());
	ThrowRapidProjectiles(jumpSpearMany);
	ThrowRapidProjectiles(jumpSpearMany);
	ThrowRapidProjectiles(jumpSpearMany);
	jumpSpearMany.AddAction(GroundCheckLogicAction());
	jumpSpearMany.AddAction(MoveLogicAction(m_target, true, 0));
	jumpSpearMany.AddAction(DelayLogicAction(0.1f));
	jumpSpearMany.AddAction(JumpLogicAction());
	ThrowRapidProjectiles(jumpSpearMany);
	ThrowRapidProjectiles(jumpSpearMany);
	ThrowRapidProjectiles(jumpSpearMany);
	jumpSpearMany.AddAction(GroundCheckLogicAction());
	jumpSpearMany.AddAction(MoveLogicAction(m_target, true, 0));
	jumpSpearMany.Tag = LogicSetType_ATTACK;
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackThrustLS, throwSpearLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackThrustLS, throwSpearLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackThrustExpertLS, throwSpearExpertLS);
	m_generalMiniBossLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, attackThrustMinibossLS, throwSpearMiniBossLS, throwSpearMiniBossAltLS);
	m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 55, 25, 20);
	return true;
}

void EnemyObj_Knight::ThrowThreeProjectiles(LogicSet &ls)
{
	ProjectileData projData(this);
	projData.SpriteName = "EnemySpearKnightWave_Sprite";
	projData.SourceAnchor = Vector2(30, 0);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(0, 0);
	projData.Scale = ProjectileScale;
	ls.AddAction(Play3DSoundLogicAction({ "SpearKnight_Projectile" }));
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(45, 45);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-45, -45);
	ls.AddAction(FireProjectileLogicAction(projData));
	ls.AddAction(PlayAnimationLogicAction("Attack", "End", false));
}

void EnemyObj_Knight::ThrowTwoProjectiles(LogicSet &ls)
{
	ProjectileData projData(this);
	projData.SpriteName = "EnemySpearKnightWave_Sprite";
	projData.SourceAnchor = Vector2(30, 0);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(22, 22);
	ls.AddAction(Play3DSoundLogicAction({ "SpearKnightAttack1" }));
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-22, -22);
	ls.AddAction(FireProjectileLogicAction(projData));
	ls.AddAction(PlayAnimationLogicAction("Attack", "End", false));
}

void EnemyObj_Knight::ThrowRapidProjectiles(LogicSet &ls)
{
	ProjectileData projData(this);
	projData.SpriteName = "EnemySpearKnightWave_Sprite";
	projData.SourceAnchor = Vector2(130, -28);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2();
	ls.AddAction(DelayLogicAction(0.2f, 0.35f));
	ls.AddAction(FireProjectileLogicAction(projData));
	ls.AddAction(DelayLogicAction(0.2f, 0.35f));
	projData.SourceAnchor = Vector2(130, 28);
	ls.AddAction(FireProjectileLogicAction(projData));
}

void EnemyObj_Knight::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 20, 15, 0, 0, 65);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 20, 20, 10, 0, 50);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 55, 30, 0, 0, 15);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Knight::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 15, 10, 0, 60, 15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 15, 15, 10, 15, 45);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 55, 30, 0, 0, 15);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Knight::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 15, 10, 0, 60, 15);
		break;
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 15, 15, 10, 15, 45);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 55, 30, 0, 0, 15);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 0, 0, 100, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Knight::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		RunLogicBlock(true, m_generalMiniBossLB, 14, 13, 11, 26, 18, 18);
		break;
	default:
		break;
	}
}

} // namespace RogueCastle
