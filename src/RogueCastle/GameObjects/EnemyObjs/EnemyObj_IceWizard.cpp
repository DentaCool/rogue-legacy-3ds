/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_IceWizard.cs. */
#include "EnemyObj_IceWizard.h"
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

EnemyObj_IceWizard::EnemyObj_IceWizard(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyWizardIdle_Character", target, difficulty)
{
	Type = EnemyType::IceWizard;
}

EnemyObj_IceWizard::~EnemyObj_IceWizard()
{
	ResetIceball();   /* the level screen owns the projectiles */
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_IceWizard.cs line 25), so they collapse into one. */
void EnemyObj_IceWizard::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::IceWizard_Miniboss_Name;
		MaxHealth = EnemyEV::IceWizard_Miniboss_MaxHealth;
		Damage = EnemyEV::IceWizard_Miniboss_Damage;
		XPValue = EnemyEV::IceWizard_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::IceWizard_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::IceWizard_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::IceWizard_Miniboss_DropChance;
		Speed = EnemyEV::IceWizard_Miniboss_Speed;
		TurnSpeed = EnemyEV::IceWizard_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::IceWizard_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::IceWizard_Miniboss_Jump;
		CooldownTime = EnemyEV::IceWizard_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::IceWizard_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::IceWizard_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::IceWizard_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::IceWizard_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::IceWizard_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::IceWizard_Miniboss_Scale.X, EnemyEV::IceWizard_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::IceWizard_Miniboss_ProjectileScale.X, EnemyEV::IceWizard_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::IceWizard_Miniboss_Tint.R, EnemyEV::IceWizard_Miniboss_Tint.G, EnemyEV::IceWizard_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::IceWizard_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::IceWizard_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::IceWizard_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::IceWizard_Miniboss_KnockBack.X, EnemyEV::IceWizard_Miniboss_KnockBack.Y);
		break;
	case EXPERT:
		Name = EnemyEV::IceWizard_Expert_Name;
		MaxHealth = EnemyEV::IceWizard_Expert_MaxHealth;
		Damage = EnemyEV::IceWizard_Expert_Damage;
		XPValue = EnemyEV::IceWizard_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::IceWizard_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::IceWizard_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::IceWizard_Expert_DropChance;
		Speed = EnemyEV::IceWizard_Expert_Speed;
		TurnSpeed = EnemyEV::IceWizard_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::IceWizard_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::IceWizard_Expert_Jump;
		CooldownTime = EnemyEV::IceWizard_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::IceWizard_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::IceWizard_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::IceWizard_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::IceWizard_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::IceWizard_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::IceWizard_Expert_Scale.X, EnemyEV::IceWizard_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::IceWizard_Expert_ProjectileScale.X, EnemyEV::IceWizard_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::IceWizard_Expert_Tint.R, EnemyEV::IceWizard_Expert_Tint.G, EnemyEV::IceWizard_Expert_Tint.B));
		MeleeRadius = EnemyEV::IceWizard_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::IceWizard_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::IceWizard_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::IceWizard_Expert_KnockBack.X, EnemyEV::IceWizard_Expert_KnockBack.Y);
		SpellProjectileCount = 14;   /* line 156 */
		break;
	case ADVANCED:
		Name = EnemyEV::IceWizard_Advanced_Name;
		MaxHealth = EnemyEV::IceWizard_Advanced_MaxHealth;
		Damage = EnemyEV::IceWizard_Advanced_Damage;
		XPValue = EnemyEV::IceWizard_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::IceWizard_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::IceWizard_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::IceWizard_Advanced_DropChance;
		Speed = EnemyEV::IceWizard_Advanced_Speed;
		TurnSpeed = EnemyEV::IceWizard_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::IceWizard_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::IceWizard_Advanced_Jump;
		CooldownTime = EnemyEV::IceWizard_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::IceWizard_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::IceWizard_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::IceWizard_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::IceWizard_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::IceWizard_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::IceWizard_Advanced_Scale.X, EnemyEV::IceWizard_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::IceWizard_Advanced_ProjectileScale.X, EnemyEV::IceWizard_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::IceWizard_Advanced_Tint.R, EnemyEV::IceWizard_Advanced_Tint.G, EnemyEV::IceWizard_Advanced_Tint.B));
		MeleeRadius = EnemyEV::IceWizard_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::IceWizard_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::IceWizard_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::IceWizard_Advanced_KnockBack.X, EnemyEV::IceWizard_Advanced_KnockBack.Y);
		SpellProjectileCount = 8;   /* line 113 */
		SpellDelay = 1.0f;
		m_spellOffset = Vector2(40, -130);
		break;
	default: /* BASIC */
		Name = EnemyEV::IceWizard_Basic_Name;
		MaxHealth = EnemyEV::IceWizard_Basic_MaxHealth;
		Damage = EnemyEV::IceWizard_Basic_Damage;
		XPValue = EnemyEV::IceWizard_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::IceWizard_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::IceWizard_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::IceWizard_Basic_DropChance;
		Speed = EnemyEV::IceWizard_Basic_Speed;
		TurnSpeed = EnemyEV::IceWizard_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::IceWizard_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::IceWizard_Basic_Jump;
		CooldownTime = EnemyEV::IceWizard_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::IceWizard_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::IceWizard_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::IceWizard_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::IceWizard_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::IceWizard_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::IceWizard_Basic_Scale.X, EnemyEV::IceWizard_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::IceWizard_Basic_ProjectileScale.X, EnemyEV::IceWizard_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::IceWizard_Basic_Tint.R, EnemyEV::IceWizard_Basic_Tint.G, EnemyEV::IceWizard_Basic_Tint.B));
		MeleeRadius = EnemyEV::IceWizard_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::IceWizard_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::IceWizard_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::IceWizard_Basic_KnockBack.X, EnemyEV::IceWizard_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_IceWizard::ResetState()
{
	/* A room transition interrupts any cast: release the held summon
	 * (it survives the transition, its owner may never update again). */
	ResetIceball();
	EnemyObj::ResetState();
}

void EnemyObj_IceWizard::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_IceWizard::InitializeLogic()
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
	castSpellLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castSpellLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { SummonIceball(); }));
	castSpellLS.AddAction(DelayLogicAction(SpellDelay));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { ShatterIceball(SpellProjectileCount); }));
	castSpellLS.AddAction(PlayAnimationLogicAction("CastSpell", "End"), Parallel);
	castSpellLS.AddAction(DelayLogicAction(0.5f));
	castSpellLS.AddAction(RunFunctionLogicAction([this] { ResetIceball(); }));
	castSpellLS.AddAction(DelayLogicAction(0.5f));
	castSpellLS.AddAction(LockFaceDirectionLogicAction(false));
	castSpellLS.Tag = LogicSetType_ATTACK;
	LogicSet castSpellExpertLS(this);
	castSpellExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	castSpellExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	castSpellExpertLS.AddAction(ChangeSpriteLogicAction("EnemyWizardSpell_Character"));
	castSpellExpertLS.AddAction(PlayAnimationLogicAction("Start", "BeforeSpell"));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { SummonIceball(); }));
	castSpellExpertLS.AddAction(DelayLogicAction(SpellDelay));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.135f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ShatterExpertIceball(SpellProjectileCount); }));
	castSpellExpertLS.AddAction(PlayAnimationLogicAction("CastSpell", "End"), Parallel);
	castSpellExpertLS.AddAction(DelayLogicAction(0.5f));
	castSpellExpertLS.AddAction(RunFunctionLogicAction([this] { ResetIceball(); }));
	castSpellExpertLS.AddAction(DelayLogicAction(0.5f));
	castSpellExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	castSpellExpertLS.Tag = LogicSetType_ATTACK;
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
	m_generalExpertLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS, castSpellExpertLS, teleportLS);
	m_generalCooldownLB.AddLogicSet(moveTowardsLS, moveAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 100, 0, 0);
	return true;
}

void EnemyObj_IceWizard::RunBasicLogic()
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

void EnemyObj_IceWizard::RunAdvancedLogic()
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

void EnemyObj_IceWizard::RunExpertLogic()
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

void EnemyObj_IceWizard::RunMinibossLogic()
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

void EnemyObj_IceWizard::SummonIceball()
{
	ResetIceball();
	ProjectileData projData(this);
	projData.SpriteName = "WizardIceSpell_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Speed = Vector2(0, 0);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.DestroysWithEnemy = false;
	projData.Scale = IceScale;
	projData.LockPosition = true;
	Sound({ "Ice_Wizard_Form" });
	m_iceballSummon = m_levelScreen->FireProjectile(projData);
	m_iceballSummon->Held = true;
	m_iceballSummon->Sprite()->PlayAnimation("Start", "Grown");
}

void EnemyObj_IceWizard::ShatterIceball(int numIceballs)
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
	projData.Scale = ProjectileScale;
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

void EnemyObj_IceWizard::ShatterExpertIceball(int numIceballs)
{
	Sound({ "Ice_Wizard_Attack" });
	if (m_iceballSummon != nullptr)
		m_iceballSummon->Sprite()->PlayAnimation("Grown", "End");
	ProjectileData projData(this);
	projData.SpriteName = "WizardIceProjectile_Sprite";
	projData.SourceAnchor = m_spellOffset;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	float angle = 0;
	float angleDiff = 60;
	for (int i = 0; i < numIceballs; i++)
	{
		angle = CDGMath::RandomInt(0, 360);
		projData.Angle = Vector2(angle, angle);
		ProjectileObj *iceball = m_levelScreen->FireProjectile(projData);
		iceball->TerrainAfter = 0.15f;
		angle += angleDiff;
	}
}

void EnemyObj_IceWizard::ResetIceball()
{
	if (m_iceballSummon != nullptr)
	{
		m_iceballSummon->Release();
		m_iceballSummon = nullptr;
	}
}

void EnemyObj_IceWizard::UpdateEnemy(GameTime *gameTime)
{
	/* The held spell floats over its hand */
	if (m_iceballSummon != nullptr)
		m_iceballSummon->Position(Vector2(X() + (Flip() == SpriteEffects::None ? m_spellOffset.X : -m_spellOffset.X), Y() + m_spellOffset.Y));
	if (ParticleTick(gameTime))
		m_levelScreen->Effects().DisplayIceParticleEffect(this);
}

void EnemyObj_IceWizard::Kill(bool giveXP)
{
	StopLogic();
	ResetIceball();
	EnemyObj::Kill(giveXP);
}

} // namespace RogueCastle
