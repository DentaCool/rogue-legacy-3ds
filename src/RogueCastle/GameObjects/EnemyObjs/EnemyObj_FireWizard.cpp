/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_FireWizard.cs. */
#include "EnemyObj_FireWizard.h"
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

EnemyObj_FireWizard::EnemyObj_FireWizard(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyWizardIdle_Character", target, difficulty)
{
	Type = EnemyType::FireWizard;
}

EnemyObj_FireWizard::~EnemyObj_FireWizard()
{
	ResetFireball();   /* the held fireball is owned by the level screen */
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_FireWizard.cs line 27), so they collapse into one. */
void EnemyObj_FireWizard::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::FireWizard_Miniboss_Name;
		MaxHealth = EnemyEV::FireWizard_Miniboss_MaxHealth;
		Damage = EnemyEV::FireWizard_Miniboss_Damage;
		XPValue = EnemyEV::FireWizard_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::FireWizard_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::FireWizard_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::FireWizard_Miniboss_DropChance;
		Speed = EnemyEV::FireWizard_Miniboss_Speed;
		TurnSpeed = EnemyEV::FireWizard_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::FireWizard_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::FireWizard_Miniboss_Jump;
		CooldownTime = EnemyEV::FireWizard_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::FireWizard_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::FireWizard_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::FireWizard_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::FireWizard_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::FireWizard_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::FireWizard_Miniboss_Scale.X, EnemyEV::FireWizard_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::FireWizard_Miniboss_ProjectileScale.X, EnemyEV::FireWizard_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::FireWizard_Miniboss_Tint.R, EnemyEV::FireWizard_Miniboss_Tint.G, EnemyEV::FireWizard_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::FireWizard_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::FireWizard_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::FireWizard_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::FireWizard_Miniboss_KnockBack.X, EnemyEV::FireWizard_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::FireWizard_Expert_Name;
		MaxHealth = EnemyEV::FireWizard_Expert_MaxHealth;
		Damage = EnemyEV::FireWizard_Expert_Damage;
		XPValue = EnemyEV::FireWizard_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::FireWizard_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::FireWizard_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::FireWizard_Expert_DropChance;
		Speed = EnemyEV::FireWizard_Expert_Speed;
		TurnSpeed = EnemyEV::FireWizard_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::FireWizard_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::FireWizard_Expert_Jump;
		CooldownTime = EnemyEV::FireWizard_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::FireWizard_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::FireWizard_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::FireWizard_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::FireWizard_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::FireWizard_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::FireWizard_Expert_Scale.X, EnemyEV::FireWizard_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::FireWizard_Expert_ProjectileScale.X, EnemyEV::FireWizard_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::FireWizard_Expert_Tint.R, EnemyEV::FireWizard_Expert_Tint.G, EnemyEV::FireWizard_Expert_Tint.B));
		MeleeRadius = EnemyEV::FireWizard_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::FireWizard_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::FireWizard_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::FireWizard_Expert_KnockBack.X, EnemyEV::FireWizard_Expert_KnockBack.Y);
		SpellInterval = 0.15f;   /* line 152 */
		break;
	case ADVANCED:
		Name = EnemyEV::FireWizard_Advanced_Name;
		MaxHealth = EnemyEV::FireWizard_Advanced_MaxHealth;
		Damage = EnemyEV::FireWizard_Advanced_Damage;
		XPValue = EnemyEV::FireWizard_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::FireWizard_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::FireWizard_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::FireWizard_Advanced_DropChance;
		Speed = EnemyEV::FireWizard_Advanced_Speed;
		TurnSpeed = EnemyEV::FireWizard_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::FireWizard_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::FireWizard_Advanced_Jump;
		CooldownTime = EnemyEV::FireWizard_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::FireWizard_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::FireWizard_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::FireWizard_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::FireWizard_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::FireWizard_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::FireWizard_Advanced_Scale.X, EnemyEV::FireWizard_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::FireWizard_Advanced_ProjectileScale.X, EnemyEV::FireWizard_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::FireWizard_Advanced_Tint.R, EnemyEV::FireWizard_Advanced_Tint.G, EnemyEV::FireWizard_Advanced_Tint.B));
		MeleeRadius = EnemyEV::FireWizard_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::FireWizard_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::FireWizard_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::FireWizard_Advanced_KnockBack.X, EnemyEV::FireWizard_Advanced_KnockBack.Y);
		SpellDelay = 1.0f;   /* line 111 */
		SpellInterval = 1.0f;
		break;
	default: /* BASIC */
		Name = EnemyEV::FireWizard_Basic_Name;
		MaxHealth = EnemyEV::FireWizard_Basic_MaxHealth;
		Damage = EnemyEV::FireWizard_Basic_Damage;
		XPValue = EnemyEV::FireWizard_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::FireWizard_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::FireWizard_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::FireWizard_Basic_DropChance;
		Speed = EnemyEV::FireWizard_Basic_Speed;
		TurnSpeed = EnemyEV::FireWizard_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::FireWizard_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::FireWizard_Basic_Jump;
		CooldownTime = EnemyEV::FireWizard_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::FireWizard_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::FireWizard_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::FireWizard_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::FireWizard_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::FireWizard_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::FireWizard_Basic_Scale.X, EnemyEV::FireWizard_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::FireWizard_Basic_ProjectileScale.X, EnemyEV::FireWizard_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::FireWizard_Basic_Tint.R, EnemyEV::FireWizard_Basic_Tint.G, EnemyEV::FireWizard_Basic_Tint.B));
		MeleeRadius = EnemyEV::FireWizard_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::FireWizard_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::FireWizard_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::FireWizard_Basic_KnockBack.X, EnemyEV::FireWizard_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_FireWizard::ResetState()
{
	/* A room transition interrupts any cast: release the held summon
	 * (it survives the transition, its owner may never update again). */
	ResetFireball();
	EnemyObj::ResetState();
}

void EnemyObj_FireWizard::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_FireWizard::InitializeLogic()
{
	LogicSet moveTowardsLS(this);
	moveTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	moveTowardsLS.AddAction(ChaseLogicAction(m_target, Vector2(-255, -175), Vector2(255, -75), true, MoveDuration));
	LogicSet moveAwayLS(this);
	moveAwayLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	moveAwayLS.AddAction(ChaseLogicAction(m_target, false, MoveDuration));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(ChangeSpriteLogicAction("EnemyWizardIdle_Character", true, true));
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.5f));
	LogicSet castSpellLS(this);
	castSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	castSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	castSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { SummonFireball(); }));
	castSpellLS.AddAction(DelayLogicAction(SpellDelay));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { ResetFireball(); }));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castSpellLS.AddAction(DelayLogicAction(0.5f));
	castSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet castAdvancedSpellLS(this);
	castAdvancedSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	castAdvancedSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	castAdvancedSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castAdvancedSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { SummonFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(SpellDelay));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { ResetFireball(); }));
	castAdvancedSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castAdvancedSpellLS.AddAction(DelayLogicAction(0.5f));
	castAdvancedSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castAdvancedSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet castExpertSpellLS(this);
	castExpertSpellLS.AddAction(MoveLogicAction(m_target, true, 0));
	castExpertSpellLS.AddAction(LockFaceDirectionLogicAction(true));
	castExpertSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castExpertSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castExpertSpellLS.AddAction(RunFunctionLogicAction([this] { SummonFireball(); }));
	castExpertSpellLS.AddAction(DelayLogicAction(SpellDelay));
	castExpertSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castExpertSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castExpertSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castExpertSpellLS.AddAction(DelayLogicAction(SpellInterval));
	castExpertSpellLS.AddAction(RunFunctionLogicAction([this] { ResetFireball(); }));
	castExpertSpellLS.AddAction(RunFunctionLogicAction([this] { CastFireball(); }));
	castExpertSpellLS.AddAction(DelayLogicAction(0.5f));
	castExpertSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castExpertSpellLS.Tag = LogicSetType_ATTACK;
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
	m_generalAdvancedLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castAdvancedSpellLS, teleportLS);
	m_generalExpertLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castExpertSpellLS, teleportLS);
	m_generalCooldownLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 100, 0, 0);
	return true;
}

void EnemyObj_FireWizard::RunBasicLogic()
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

void EnemyObj_FireWizard::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 40, 0, 0, 60, 0);
		break;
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

void EnemyObj_FireWizard::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 40, 0, 0, 60, 0);
		break;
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

void EnemyObj_FireWizard::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		break;
	}
}

void EnemyObj_FireWizard::CastFireball()
{
	ProjectileData projData(this);
	projData.SpriteName = "WizardFireballProjectile_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Target = m_target;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	if (DifficultyType == ADVANCED)
		projData.AngleOffset = CDGMath::RandomInt(-25, 25);
	if (DifficultyType == EXPERT)
	{
		projData.SpriteName = "GhostBossProjectile_Sprite";
		projData.CollidesWithTerrain = false;
	}
	Sound({ "FireWizard_Attack_01", "FireWizard_Attack_02", "FireWizard_Attack_03", "FireWizard_Attack_04" });
	ProjectileObj *fireball = m_levelScreen->FireProjectile(projData);
	fireball->Rotation(0);
	if (DifficultyType != EXPERT)
		fireball->TerrainAfter = 0.15f;
}

void EnemyObj_FireWizard::SummonFireball()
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
	projData.DestroysWithEnemy = false;
	projData.Scale = ProjectileScale;
	if (DifficultyType == EXPERT)
	{
		projData.SpriteName = "GhostBossProjectile_Sprite";
		projData.CollidesWithTerrain = false;
	}
	Sound({ "Fire_Wizard_Form" });
	m_fireballSummon = m_levelScreen->FireProjectile(projData);
	m_fireballSummon->Sprite()->AnimationDelay(1 / 10.0f);
	m_fireballSummon->Rotation(0);
	m_fireballSummon->Held = true;
	m_fireballSummon->Grow();
}

void EnemyObj_FireWizard::ResetFireball()
{
	if (m_fireballSummon != nullptr)
	{
		m_fireballSummon->Release();
		m_fireballSummon = nullptr;
	}
}

void EnemyObj_FireWizard::UpdateEnemy(GameTime *gameTime)
{
	/* The held spell floats over its hand */
	if (m_fireballSummon != nullptr)
		m_fireballSummon->Position(Vector2(X() + (Flip() == SpriteEffects::None ? m_spellOffset.X : -m_spellOffset.X), Y() + m_spellOffset.Y));
	if (ParticleTick(gameTime))
		m_levelScreen->Effects().DisplayFireParticleEffect(this);
}

void EnemyObj_FireWizard::Kill(bool giveXP)
{
	StopLogic();
	ResetFireball();
	EnemyObj::Kill(giveXP);
}

} // namespace RogueCastle
