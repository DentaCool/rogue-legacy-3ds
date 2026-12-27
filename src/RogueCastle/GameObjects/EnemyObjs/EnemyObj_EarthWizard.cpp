/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_EarthWizard.cs. */
#include "EnemyObj_EarthWizard.h"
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

EnemyObj_EarthWizard::EnemyObj_EarthWizard(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyWizardIdle_Character", target, difficulty)
{
	Type = EnemyType::EarthWizard;
}

EnemyObj_EarthWizard::~EnemyObj_EarthWizard()
{
	DropSpike();
	ResetFireball();
	ResetIceball();
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_EarthWizard.cs line 27), so they collapse into one. */
void EnemyObj_EarthWizard::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::EarthWizard_Miniboss_Name;
		MaxHealth = EnemyEV::EarthWizard_Miniboss_MaxHealth;
		Damage = EnemyEV::EarthWizard_Miniboss_Damage;
		XPValue = EnemyEV::EarthWizard_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::EarthWizard_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::EarthWizard_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::EarthWizard_Miniboss_DropChance;
		Speed = EnemyEV::EarthWizard_Miniboss_Speed;
		TurnSpeed = EnemyEV::EarthWizard_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::EarthWizard_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::EarthWizard_Miniboss_Jump;
		CooldownTime = EnemyEV::EarthWizard_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::EarthWizard_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::EarthWizard_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::EarthWizard_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::EarthWizard_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::EarthWizard_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::EarthWizard_Miniboss_Scale.X, EnemyEV::EarthWizard_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::EarthWizard_Miniboss_ProjectileScale.X, EnemyEV::EarthWizard_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::EarthWizard_Miniboss_Tint.R, EnemyEV::EarthWizard_Miniboss_Tint.G, EnemyEV::EarthWizard_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::EarthWizard_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::EarthWizard_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::EarthWizard_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::EarthWizard_Miniboss_KnockBack.X, EnemyEV::EarthWizard_Miniboss_KnockBack.Y);
		SpellDelay = 0.85f;   /* line 89 */
		SpellDuration = 2.0f;
		break;
	case EXPERT:
		Name = EnemyEV::EarthWizard_Expert_Name;
		MaxHealth = EnemyEV::EarthWizard_Expert_MaxHealth;
		Damage = EnemyEV::EarthWizard_Expert_Damage;
		XPValue = EnemyEV::EarthWizard_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::EarthWizard_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::EarthWizard_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::EarthWizard_Expert_DropChance;
		Speed = EnemyEV::EarthWizard_Expert_Speed;
		TurnSpeed = EnemyEV::EarthWizard_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::EarthWizard_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::EarthWizard_Expert_Jump;
		CooldownTime = EnemyEV::EarthWizard_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::EarthWizard_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::EarthWizard_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::EarthWizard_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::EarthWizard_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::EarthWizard_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::EarthWizard_Expert_Scale.X, EnemyEV::EarthWizard_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::EarthWizard_Expert_ProjectileScale.X, EnemyEV::EarthWizard_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::EarthWizard_Expert_Tint.R, EnemyEV::EarthWizard_Expert_Tint.G, EnemyEV::EarthWizard_Expert_Tint.B));
		MeleeRadius = EnemyEV::EarthWizard_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::EarthWizard_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::EarthWizard_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::EarthWizard_Expert_KnockBack.X, EnemyEV::EarthWizard_Expert_KnockBack.Y);
		SpellDelay = 0.5f;   /* line 172 */
		SpellDuration = 1.0f;
		break;
	case ADVANCED:
		Name = EnemyEV::EarthWizard_Advanced_Name;
		MaxHealth = EnemyEV::EarthWizard_Advanced_MaxHealth;
		Damage = EnemyEV::EarthWizard_Advanced_Damage;
		XPValue = EnemyEV::EarthWizard_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::EarthWizard_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::EarthWizard_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::EarthWizard_Advanced_DropChance;
		Speed = EnemyEV::EarthWizard_Advanced_Speed;
		TurnSpeed = EnemyEV::EarthWizard_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::EarthWizard_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::EarthWizard_Advanced_Jump;
		CooldownTime = EnemyEV::EarthWizard_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::EarthWizard_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::EarthWizard_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::EarthWizard_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::EarthWizard_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::EarthWizard_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::EarthWizard_Advanced_Scale.X, EnemyEV::EarthWizard_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::EarthWizard_Advanced_ProjectileScale.X, EnemyEV::EarthWizard_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::EarthWizard_Advanced_Tint.R, EnemyEV::EarthWizard_Advanced_Tint.G, EnemyEV::EarthWizard_Advanced_Tint.B));
		MeleeRadius = EnemyEV::EarthWizard_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::EarthWizard_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::EarthWizard_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::EarthWizard_Advanced_KnockBack.X, EnemyEV::EarthWizard_Advanced_KnockBack.Y);
		SpellDelay = 0.7f;   /* line 131 */
		SpellDuration = 3.5f;
		break;
	default: /* BASIC */
		Name = EnemyEV::EarthWizard_Basic_Name;
		MaxHealth = EnemyEV::EarthWizard_Basic_MaxHealth;
		Damage = EnemyEV::EarthWizard_Basic_Damage;
		XPValue = EnemyEV::EarthWizard_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::EarthWizard_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::EarthWizard_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::EarthWizard_Basic_DropChance;
		Speed = EnemyEV::EarthWizard_Basic_Speed;
		TurnSpeed = EnemyEV::EarthWizard_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::EarthWizard_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::EarthWizard_Basic_Jump;
		CooldownTime = EnemyEV::EarthWizard_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::EarthWizard_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::EarthWizard_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::EarthWizard_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::EarthWizard_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::EarthWizard_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::EarthWizard_Basic_Scale.X, EnemyEV::EarthWizard_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::EarthWizard_Basic_ProjectileScale.X, EnemyEV::EarthWizard_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::EarthWizard_Basic_Tint.R, EnemyEV::EarthWizard_Basic_Tint.G, EnemyEV::EarthWizard_Basic_Tint.B));
		MeleeRadius = EnemyEV::EarthWizard_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::EarthWizard_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::EarthWizard_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::EarthWizard_Basic_KnockBack.X, EnemyEV::EarthWizard_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_EarthWizard::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_EarthWizard::InitializeLogic()
{
	LogicSet moveTowardsLS(this);
	moveTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	moveTowardsLS.AddAction(ChaseLogicAction(m_target, Vector2(-255, -175), Vector2(255, -75), true, MoveDuration));
	LogicSet moveAwayLS(this);
	moveAwayLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	moveAwayLS.AddAction(ChaseLogicAction(m_target, false, 1));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.5f));
	LogicSet castSpellLS(this);
	castSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	castSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CancelEarthSpell(); }));
	castSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastEarthSpellIn(); }));
	castSpellLS.AddAction(DelayLogicAction(0.5f));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastEarthSpellOut(); }));
	castSpellLS.AddAction(DelayLogicAction(SpellDelay));
	castSpellLS.AddAction(PlayAnimationLogicAction("CastSpell", "End"), Parallel);
	castSpellLS.AddAction(DelayLogicAction(0.2f));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastEarthSpell(); }));
	castSpellLS.AddAction(DelayLogicAction(0.2f));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CancelEarthSpellIn(); }));
	castSpellLS.AddAction(DelayLogicAction(0.5f));
	castSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet castMiniBossFireSpellLS(this);
	castMiniBossFireSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	castMiniBossFireSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	castMiniBossFireSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castMiniBossFireSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { SummonFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireDelay));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(SpellFireInterval));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { ResetFireball(); }));
	castMiniBossFireSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castMiniBossFireSpellLS.AddAction(DelayLogicAction(0.5f));
	castMiniBossFireSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castMiniBossFireSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet CastMiniBossIceSpellLS(this);
	CastMiniBossIceSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	CastMiniBossIceSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	CastMiniBossIceSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	CastMiniBossIceSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	CastMiniBossIceSpellLS.AddAction(RunFunctionLogicAction([this] { SummonIceball(); }));
	CastMiniBossIceSpellLS.AddAction(DelayLogicAction(SpellDelay));
	CastMiniBossIceSpellLS.AddAction(RunFunctionLogicAction([this] { ShatterIceball(SpellIceProjectileCount); }));
	CastMiniBossIceSpellLS.AddAction(PlayAnimationLogicAction("CastSpell", "End"), Parallel);
	CastMiniBossIceSpellLS.AddAction(DelayLogicAction(0.5f));
	CastMiniBossIceSpellLS.AddAction(RunFunctionLogicAction([this] { ResetIceball(); }));
	CastMiniBossIceSpellLS.AddAction(DelayLogicAction(0.5f));
	CastMiniBossIceSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	CastMiniBossIceSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet teleportLS(this);
	teleportLS.AddAction(MoveLogicAction(m_target, true, 0));
	teleportLS.AddAction(LockFaceDirectionLogicAction(true));
	teleportLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 30.0f); }));
	teleportLS.AddAction(ChangeSpriteLogicAction("EnemyWizardTeleportOut_Character", false, false));
	teleportLS.AddAction(PlayAnimationLogicAction("Start", "BeforeTeleport"));
	teleportLS.AddAction(DelayLogicAction(TeleportDelay));
	teleportLS.AddAction(PlayAnimationLogicAction("TeleportStart", "End"));
	teleportLS.AddAction(RunFunctionLogicAction([this] { IsCollidableFlag = false; }));
	teleportLS.AddAction(DelayLogicAction(TeleportDuration));
	teleportLS.AddAction(TeleportLogicAction(m_target, Vector2(-400, -400), Vector2(400, 400)));
	teleportLS.AddAction(RunFunctionLogicAction([this] { IsCollidableFlag = true; }));
	teleportLS.AddAction(ChangeSpriteLogicAction("EnemyWizardTeleportIn_Character", true, false));
	teleportLS.AddAction(RunFunctionLogicAction([this] { AnimationDelay(1 / 10.0f); }));
	teleportLS.AddAction(LockFaceDirectionLogicAction(false));
	teleportLS.AddAction(DelayLogicAction(0.5f));
	m_generalBasicLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castSpellLS, teleportLS);
	m_generalAdvancedLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castSpellLS, teleportLS);
	m_generalExpertLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castSpellLS, teleportLS);
	m_generalMiniBossLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castSpellLS, castMiniBossFireSpellLS, CastMiniBossIceSpellLS, teleportLS);
	m_generalCooldownLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 100, 0, 0);
	return true;
}

void EnemyObj_EarthWizard::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 40, 0, 0, 60, 0);
		break;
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

void EnemyObj_EarthWizard::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 40, 0, 0, 60, 0);
		break;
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

void EnemyObj_EarthWizard::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 40, 0, 0, 60, 0);
		break;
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

void EnemyObj_EarthWizard::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalMiniBossLB, 34, 0, 0, 22, 22, 22, 0);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalMiniBossLB, 100, 0, 0, 0, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalMiniBossLB, 60, 10, 30, 0, 0, 0, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_EarthWizard::CastFireball()
{
	ProjectileData projData(this);
	projData.SpriteName = "WizardFireballProjectile_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Target = m_target;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = MiniBossFireballSize;
	if (DifficultyType == ADVANCED)
		projData.AngleOffset = CDGMath::RandomInt(-25, 25);
	if (DifficultyType == EXPERT)
		projData.SpriteName = "GhostBossProjectile_Sprite";
	Sound({ "FireWizard_Attack_01", "FireWizard_Attack_02", "FireWizard_Attack_03", "FireWizard_Attack_04" });
	ProjectileObj *fireball = m_levelScreen->FireProjectile(projData);
	fireball->Rotation(0);
	fireball->TerrainAfter = 0.15f;
}

void EnemyObj_EarthWizard::SummonFireball()
{
	ResetFireball();
	ProjectileData projData(this);
	projData.SpriteName = "WizardFireballProjectile_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Target = m_target;
	projData.Speed = Vector2(0, 0);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = MiniBossFireballSize;
	if (DifficultyType == EXPERT)
		projData.SpriteName = "GhostBossProjectile_Sprite";
	Sound({ "Fire_Wizard_Form" });
	m_fireballSummon = m_levelScreen->FireProjectile(projData);
	m_fireballSummon->Sprite()->AnimationDelay(1 / 10.0f);
	m_fireballSummon->Rotation(0);
	m_fireballSummon->Held = true;
	m_fireballSummon->Grow();
}

void EnemyObj_EarthWizard::ResetFireball()
{
	if (m_fireballSummon != nullptr)
	{
		m_fireballSummon->Release();
		m_fireballSummon = nullptr;
	}
}

void EnemyObj_EarthWizard::SummonIceball()
{
	ResetIceball();
	ProjectileData projData(this);
	projData.SpriteName = "WizardIceSpell_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Speed = Vector2(0, 0);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = MiniBossIceSize;
	Sound({ "Ice_Wizard_Form" });
	m_iceballSummon = m_levelScreen->FireProjectile(projData);
	m_iceballSummon->Held = true;
	m_iceballSummon->Sprite()->PlayAnimation("Start", "Grown");
}

void EnemyObj_EarthWizard::ShatterIceball(int numIceballs)
{
	Sound({ "Ice_Wizard_Attack_Glass" });
	if (m_iceballSummon != nullptr)
		m_iceballSummon->Sprite()->PlayAnimation("Grown", "End");
	ProjectileData projData(this);
	projData.SpriteName = "WizardIceProjectile_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = MiniBossIceSize;
	float angle = 0;
	float angleDiff = 360 / numIceballs;
	for (int i = 0; i < numIceballs; i++)
	{
		projData.Angle = Vector2(angle, angle);
		ProjectileObj *iceball = m_levelScreen->FireProjectile(projData);
		iceball->TerrainAfter = 0.15f;
		angle += angleDiff;
	}
}

void EnemyObj_EarthWizard::ResetIceball()
{
	if (m_iceballSummon != nullptr)
	{
		m_iceballSummon->Release();
		m_iceballSummon = nullptr;
	}
}

void EnemyObj_EarthWizard::Portal::Update(float elapsed)
{
	/* 0.5 s: Back.EaseOut to open, straight to close */
	if (time < 0.5f)
	{
		time = fminf(time + elapsed, 0.5f);
		const float t = time / 0.5f;
		if (opening)
		{
			const float u = t - 1, grown = u * u * (2.70158f * u + 1.70158f) + 1;
			sprite.Scale(Vector2(grown * scale, grown));
		}
		else
			sprite.Scale(from * (1 - t));
	}
	GameTime step;
	step.ElapsedGameTime = elapsed;
	sprite.Update(&step);
}

void EnemyObj_EarthWizard::DropSpike()
{
	if (m_earthProjectile == nullptr) return;
	m_earthProjectile->Release();
	m_earthProjectile = nullptr;
}

void EnemyObj_EarthWizard::CancelEarthSpell()
{
	/* line 456: the spike goes back into the ground */
	m_earthTimer = 0;
	m_earthSummonOut.Close();
	if (m_earthProjectile == nullptr || !m_earthProjectile->IsCollidableFlag) return;
	Sound({ "Earth_Wizard_Fall" });
	m_earthProjectile->Sprite()->PlayAnimation("Grown", "End", false);
	m_earthProjectile->IsCollidableFlag = false;
}

void EnemyObj_EarthWizard::CastEarthSpellIn()
{
	Sound({ "Earth_Wizard_Form" });
	m_earthSummonIn.Open(1);
}

void EnemyObj_EarthWizard::CastEarthSpellOut()
{
	/* line 483: on the first ground under the hero */
	Vector2 at(m_target->X(), m_earthSummonOut.sprite.Y());
	const Rectangle below((int) m_target->X(), (int) m_target->Y(), 2, 720);
	int closest = INT_MAX;
	for (TerrainObj *obj : m_levelScreen->CurrentRoom()->TerrainObjList())
	{
		const Rectangle ground = obj->TerrainBounds();
		const int distance = ground.Top() - m_target->TerrainBounds().Bottom();
		if (CollisionMath::Intersects(below, ground) && distance < closest)
		{
			closest = distance;
			at.Y = (float) ground.Top();
		}
	}
	for (const Slope &slope : m_levelScreen->CurrentRoom()->SlopeList())
	{
		const float k = 0.70710678f;
		if (at.X < slope.x - slope.height * k || at.X > slope.x + slope.width * k) continue;
		const float y = slope.y + fabsf(at.X - slope.x);
		const int distance = (int) y - m_target->TerrainBounds().Bottom();
		if (distance < -40 || distance >= closest) continue;
		closest = distance;
		at.Y = y;
	}
	m_earthSummonOut.sprite.Position(at);
	m_earthSummonOut.Open(ProjectileScale.X);
}

void EnemyObj_EarthWizard::CastEarthSpell()
{
	/* line 549: the hero does not break it, nor does the shout */
	DropSpike();
	m_earthProjectile = new ProjectileObj("WizardEarthSpell_Sprite", m_earthSummonOut.sprite.Position(), Vector2(1, 0), 0,
	                                      (int) Damage, ProjectileScale, false);
	m_earthProjectile->Source = this;
	m_earthProjectile->Demented = Demented;
	m_earthProjectile->Held = m_earthProjectile->IgnoreBoundsCheck = true;
	m_earthProjectile->CanBeFusRohDahed = false;
	m_earthProjectile->Sprite()->AnimationDelay(1 / 20.0f);
	m_earthProjectile->Sprite()->PlayAnimation("Start", "Grown", false);
	m_levelScreen->AddProjectile(m_earthProjectile);
	Sound({ "Earth_Wizard_Attack" });
	m_earthTimer = SpellDuration;
}

void EnemyObj_EarthWizard::UpdateEnemy(GameTime *gameTime)
{
	const float elapsed = (float) gameTime->ElapsedGameTime;
	const Vector2 hand(X() + (Flip() == SpriteEffects::None ? m_spellOffset.X : -m_spellOffset.X), Y() + m_spellOffset.Y);
	m_earthSummonIn.sprite.Position(hand);
	m_earthSummonIn.Update(elapsed);
	m_earthSummonOut.Update(elapsed);
	if (m_fireballSummon != nullptr) m_fireballSummon->Position(hand);
	if (m_iceballSummon != nullptr) m_iceballSummon->Position(hand);
	if (m_earthTimer > 0 && (m_earthTimer -= elapsed) <= 0) CancelEarthSpell();
	if (m_earthProjectile != nullptr && !m_earthProjectile->IsCollidableFlag && !m_earthProjectile->Sprite()->IsAnimating()) DropSpike();
	if (!ParticleTick(gameTime)) return;
	if (DifficultyType == MINIBOSS && m_effectCycle == 1) m_levelScreen->Effects().DisplayFireParticleEffect(this);
	else if (DifficultyType == MINIBOSS && m_effectCycle == 2) m_levelScreen->Effects().DisplayIceParticleEffect(this);
	else m_levelScreen->Effects().DisplayEarthParticleEffect(this);
	m_effectCycle = (m_effectCycle + 1) % 3;
}

void EnemyObj_EarthWizard::Draw(Camera2D *camera)
{
	if (!IsKilled)
	{
		if (m_earthSummonIn.sprite.ScaleX() != 0) m_earthSummonIn.sprite.Draw(camera);
		if (m_earthSummonOut.sprite.ScaleX() != 0) m_earthSummonOut.sprite.Draw(camera);
	}
	EnemyObj::Draw(camera);
}

void EnemyObj_EarthWizard::Kill(bool giveXP)
{
	StopLogic();
	DropSpike();
	ResetFireball();
	ResetIceball();
	EnemyObj::Kill(giveXP);
}

void EnemyObj_EarthWizard::ResetState()
{
	DropSpike();
	m_earthTimer = 0;
	m_earthSummonIn.time = m_earthSummonOut.time = 1;
	m_earthSummonIn.sprite.Scale(Vector2());
	m_earthSummonOut.sprite.Scale(Vector2());
	ResetFireball();
	ResetIceball();
	EnemyObj::ResetState();
}

} // namespace RogueCastle
