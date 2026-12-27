/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Fairy.cs. */
#include "EnemyObj_Fairy.h"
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

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Fairy::EnemyObj_Fairy(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyFairyGhostIdle_Character", target, difficulty)
{
	Type = EnemyType::Fairy;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Fairy.cs line 22), so they collapse into one. */
void EnemyObj_Fairy::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Fairy_Miniboss_Name;
		MaxHealth = EnemyEV::Fairy_Miniboss_MaxHealth;
		Damage = EnemyEV::Fairy_Miniboss_Damage;
		XPValue = EnemyEV::Fairy_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Fairy_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fairy_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fairy_Miniboss_DropChance;
		Speed = EnemyEV::Fairy_Miniboss_Speed;
		TurnSpeed = EnemyEV::Fairy_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fairy_Miniboss_ProjectileSpeed;
		JumpHeight = EnemyEV::Fairy_Miniboss_Jump;
		CooldownTime = EnemyEV::Fairy_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Fairy_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fairy_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fairy_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fairy_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fairy_Miniboss_IsWeighted;
		Scale(Vector2(2.5f, 2.5f));   /* line 115: not the EV ones, nor the tint */
		ProjectileScale = Vector2(2, 2);
		MeleeRadius = EnemyEV::Fairy_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Fairy_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Fairy_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fairy_Miniboss_KnockBack.X, EnemyEV::Fairy_Miniboss_KnockBack.Y);
		m_resetSpriteName = "EnemyFairyGhostBossIdle_Character";   /* line 170 */
		break;
	case EXPERT:
		Name = EnemyEV::Fairy_Expert_Name;
		MaxHealth = EnemyEV::Fairy_Expert_MaxHealth;
		Damage = EnemyEV::Fairy_Expert_Damage;
		XPValue = EnemyEV::Fairy_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Fairy_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fairy_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fairy_Expert_DropChance;
		Speed = EnemyEV::Fairy_Expert_Speed;
		TurnSpeed = EnemyEV::Fairy_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fairy_Expert_ProjectileSpeed;
		JumpHeight = EnemyEV::Fairy_Expert_Jump;
		CooldownTime = EnemyEV::Fairy_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Fairy_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fairy_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fairy_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fairy_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fairy_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Fairy_Expert_Scale.X, EnemyEV::Fairy_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fairy_Expert_ProjectileScale.X, EnemyEV::Fairy_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fairy_Expert_Tint.R, EnemyEV::Fairy_Expert_Tint.G, EnemyEV::Fairy_Expert_Tint.B));
		MeleeRadius = EnemyEV::Fairy_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Fairy_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Fairy_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fairy_Expert_KnockBack.X, EnemyEV::Fairy_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Fairy_Advanced_Name;
		MaxHealth = EnemyEV::Fairy_Advanced_MaxHealth;
		Damage = EnemyEV::Fairy_Advanced_Damage;
		XPValue = EnemyEV::Fairy_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Fairy_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fairy_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fairy_Advanced_DropChance;
		Speed = EnemyEV::Fairy_Advanced_Speed;
		TurnSpeed = EnemyEV::Fairy_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fairy_Advanced_ProjectileSpeed;
		JumpHeight = EnemyEV::Fairy_Advanced_Jump;
		CooldownTime = EnemyEV::Fairy_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Fairy_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fairy_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fairy_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fairy_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fairy_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Fairy_Advanced_Scale.X, EnemyEV::Fairy_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fairy_Advanced_ProjectileScale.X, EnemyEV::Fairy_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fairy_Advanced_Tint.R, EnemyEV::Fairy_Advanced_Tint.G, EnemyEV::Fairy_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Fairy_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Fairy_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Fairy_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fairy_Advanced_KnockBack.X, EnemyEV::Fairy_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Fairy_Basic_Name;
		MaxHealth = EnemyEV::Fairy_Basic_MaxHealth;
		Damage = EnemyEV::Fairy_Basic_Damage;
		XPValue = EnemyEV::Fairy_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Fairy_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Fairy_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Fairy_Basic_DropChance;
		Speed = EnemyEV::Fairy_Basic_Speed;
		TurnSpeed = EnemyEV::Fairy_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Fairy_Basic_ProjectileSpeed;
		JumpHeight = EnemyEV::Fairy_Basic_Jump;
		CooldownTime = EnemyEV::Fairy_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Fairy_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Fairy_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Fairy_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Fairy_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Fairy_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Fairy_Basic_Scale.X, EnemyEV::Fairy_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Fairy_Basic_ProjectileScale.X, EnemyEV::Fairy_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Fairy_Basic_Tint.R, EnemyEV::Fairy_Basic_Tint.G, EnemyEV::Fairy_Basic_Tint.B));
		MeleeRadius = EnemyEV::Fairy_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Fairy_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Fairy_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Fairy_Basic_KnockBack.X, EnemyEV::Fairy_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Fairy::InitializeEV()
{
	InitializeOne(DifficultyType);
}

void EnemyObj_Fairy::CreateFairy(EnemyDifficulty difficulty)
{
	/* CreateFairy (line 625): a fairy appears on the miniboss, no loot,
	 * facing the hero. */
	if (m_levelScreen == nullptr)
		return;
	const char *names[] = { "BASIC", "ADVANCED", "EXPERT", "MINIBOSS" };
	EnemyObj *fairy = m_levelScreen->AddEnemyToCurrentRoom(EnemyType::Fairy, Position(),
	                                                       names[(int) difficulty]);
	if (fairy == nullptr)
		return;
	fairy->DropsItem = false;
	fairy->GivesLichHealth = false;
	/* CreateFairy: it flies away from the hero (Orientation 0/180) */
	if (m_target != nullptr)
		fairy->Orientation = m_target->X() < fairy->X() ? 0 : (float) M_PI;
	fairy->PlayAnimation(true);
}

void EnemyObj_Fairy::UpdateEnemy(GameTime *gameTime)
{
	float elapsed = (float) gameTime->ElapsedGameTime;

	/* Alexander's summons (line 569): every cycle two fairies join the
	 * room while it holds fewer than m_numSummons of them; the Neo
	 * variant (New Game+) summons every 3 s instead of 6. */
	if (DifficultyType == MINIBOSS && !IsPaused)
	{
		if (m_summonCounter > 0)
		{
			m_summonCounter -= elapsed;
			if (m_summonCounter <= 0)
			{
				if (IsNeo) m_summonTimer = m_summonTimerNeo;
				m_summonCounter = m_summonTimer;
				m_numHits--;
				int active = m_numSummons + 2;   /* summon blocked while it reads over */
				if (m_levelScreen != nullptr && m_levelScreen->CurrentRoom() != nullptr)
					active = m_levelScreen->CurrentRoom()->ActiveEnemies();
				if (!IsKilled && m_numHits <= 0 && active <= m_numSummons + 1)
				{
					/* New Game+ (TimesCastleBeaten > 0): advanced fairies */
					EnemyDifficulty diff = m_levelScreen != nullptr
					    && m_levelScreen->TimesCastleBeaten() > 0 && !IsNeo ? ADVANCED : BASIC;
					CreateFairy(diff);
					CreateFairy(diff);
					m_numHits = 1;
				}
			}
		}

		/* Keep Alexander inside the room (line 594). */
		if (m_levelScreen != nullptr && m_levelScreen->CurrentRoom() != nullptr)
		{
			RoomObj *room = m_levelScreen->CurrentRoom();
			Rectangle b = Bounds();
			if (b.Right() > room->Bounds().Right()) X(X() - (b.Right() - room->Bounds().Right()));
			if (b.Left() < room->Bounds().Left()) X(X() + (room->Bounds().Left() - b.Left()));
			if (b.Bottom() > room->Bounds().Bottom()) Y(Y() - (b.Bottom() - room->Bounds().Bottom()));
		}
	}

}

bool EnemyObj_Fairy::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostMove_Character", true, true));
	walkTowardsLS.AddAction(Play3DSoundLogicAction({ "FairyMove1", "FairyMove2", "FairyMove3" }));
	walkTowardsLS.AddAction(ChaseLogicAction(m_target, true, 1.0f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	walkAwayLS.AddAction(ChaseLogicAction(m_target, false, 0.5f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.5f, 0.75f));
	LogicSet fireProjectilesLS(this);
	fireProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesLS.AddAction(MoveLogicAction(m_target, true, 0));
	fireProjectilesLS.AddAction(LockFaceDirectionLogicAction(true));
	fireProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostShoot_Character", false, false));
	fireProjectilesLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	fireProjectilesLS.AddAction(DelayLogicAction(AttackDelay));
	fireProjectilesLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(false); }));
	fireProjectilesLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	fireProjectilesLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesLS.AddAction(LockFaceDirectionLogicAction(false));
	fireProjectilesLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectilesAdvancedLS(this);
	fireProjectilesAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesAdvancedLS.AddAction(MoveLogicAction(m_target, true, 0));
	fireProjectilesAdvancedLS.AddAction(LockFaceDirectionLogicAction(true));
	fireProjectilesAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostShoot_Character", false, false));
	fireProjectilesAdvancedLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	fireProjectilesAdvancedLS.AddAction(DelayLogicAction(AttackDelay));
	fireProjectilesAdvancedLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(false); }));
	fireProjectilesAdvancedLS.AddAction(DelayLogicAction(0.15f));
	fireProjectilesAdvancedLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(false); }));
	fireProjectilesAdvancedLS.AddAction(DelayLogicAction(0.15f));
	fireProjectilesAdvancedLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(false); }));
	fireProjectilesAdvancedLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	fireProjectilesAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesAdvancedLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesAdvancedLS.AddAction(LockFaceDirectionLogicAction(false));
	fireProjectilesAdvancedLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectilesExpertLS(this);
	fireProjectilesExpertLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	fireProjectilesExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	fireProjectilesExpertLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostShoot_Character", false, false));
	fireProjectilesExpertLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	fireProjectilesExpertLS.AddAction(DelayLogicAction(AttackDelay));
	ThrowEightProjectiles(fireProjectilesExpertLS);
	fireProjectilesExpertLS.AddAction(DelayLogicAction(0.25f));
	ThrowEightProjectiles(fireProjectilesExpertLS);
	fireProjectilesExpertLS.AddAction(DelayLogicAction(0.25f));
	ThrowEightProjectiles(fireProjectilesExpertLS);
	fireProjectilesExpertLS.AddAction(DelayLogicAction(0.25f));
	ThrowEightProjectiles(fireProjectilesExpertLS);
	fireProjectilesExpertLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	fireProjectilesExpertLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostIdle_Character", true, true));
	fireProjectilesExpertLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	fireProjectilesExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet walkTowardsMinibossLS(this);
	walkTowardsMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossMove_Character", true, true));
	walkTowardsMinibossLS.AddAction(Play3DSoundLogicAction({ "FairyMove1", "FairyMove2", "FairyMove3" }));
	walkTowardsMinibossLS.AddAction(ChaseLogicAction(m_target, true, 1.0f));
	LogicSet walkAwayMinibossLS(this);
	walkAwayMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossIdle_Character", true, true));
	walkAwayMinibossLS.AddAction(ChaseLogicAction(m_target, false, 0.5f));
	LogicSet walkStopMinibossLS(this);
	walkStopMinibossLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopMinibossLS.AddAction(DelayLogicAction(0.5f, 0.75f));
	LogicSet fireProjectilesMinibossLS(this);
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossIdle_Character", true, true));
	fireProjectilesMinibossLS.AddAction(MoveLogicAction(m_target, true, 0));
	fireProjectilesMinibossLS.AddAction(LockFaceDirectionLogicAction(true));
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossShoot_Character", false, false));
	fireProjectilesMinibossLS.AddAction(PlayAnimationLogicAction("Start", "Windup", false));
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossIdle_Character", true, true));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(AttackDelay));
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossShoot_Character", false, false));
	fireProjectilesMinibossLS.AddAction(PlayAnimationLogicAction("Attack", "End", false));
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossMove_Character", true, true));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(RunFunctionLogicAction([this] { ThrowFourProjectiles(true); }));
	fireProjectilesMinibossLS.AddAction(ChangeSpriteLogicAction("EnemyFairyGhostBossIdle_Character", true, true));
	fireProjectilesMinibossLS.AddAction(DelayLogicAction(0.25f));
	fireProjectilesMinibossLS.AddAction(LockFaceDirectionLogicAction(false));
	fireProjectilesMinibossLS.Tag = LogicSetType_ATTACK;
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, fireProjectilesLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, fireProjectilesAdvancedLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, fireProjectilesExpertLS);
	m_generalMiniBossLB.AddLogicSet(walkTowardsMinibossLS, walkAwayMinibossLS, walkStopMinibossLS, fireProjectilesMinibossLS);
	m_generalNeoLB.AddLogicSet(walkTowardsMinibossLS, walkAwayMinibossLS, walkStopMinibossLS, fireProjectilesMinibossLS);
	if (DifficultyType == MINIBOSS)
		m_generalCooldownLB.AddLogicSet(walkTowardsMinibossLS, walkAwayMinibossLS, walkStopMinibossLS);
	else
		m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB, &m_generalNeoLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 70, 30, 0);
	return true;
}

void EnemyObj_Fairy::ThrowFourProjectiles(bool useBossProjectile)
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
		projData.SpriteName = "GhostProjectileBoss_Sprite";
	if (DifficultyType == MINIBOSS)
		Sound({ "Boss_Flameskull_Roar_01", "Boss_Flameskull_Roar_02", "Boss_Flameskull_Roar_03" });
	else
		Sound({ "FairyAttack1" });
	m_levelScreen->FireProjectile(projData);
	projData.Angle = Vector2(90, 90);
	m_levelScreen->FireProjectile(projData);
	projData.Angle = Vector2(180, 180);
	m_levelScreen->FireProjectile(projData);
	projData.Angle = Vector2(-90, -90);
	m_levelScreen->FireProjectile(projData);
}

void EnemyObj_Fairy::ThrowEightProjectiles(LogicSet &ls)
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
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(90, 90);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(180, 180);
	ls.AddAction(FireProjectileLogicAction(projData));
	projData.Angle = Vector2(-90, -90);
	ls.AddAction(FireProjectileLogicAction(projData));
	ls.AddAction(DelayLogicAction(0.125f));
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

void EnemyObj_Fairy::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 50, 10, 0, 40);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalBasicLB, 100, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalBasicLB, 0, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fairy::RunAdvancedLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 50, 10, 0, 40);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalAdvancedLB, 100, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalAdvancedLB, 0, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fairy::RunExpertLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 50, 10, 0, 40);
		break;
	case STATE_ENGAGE:
		RunLogicBlock(true, m_generalExpertLB, 100, 0, 0, 0);
		break;
	case STATE_WANDER:
		RunLogicBlock(true, m_generalExpertLB, 0, 0, 100, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Fairy::RunMinibossLogic()
{
	if (!IsNeo)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
			RunLogicBlock(true, m_generalMiniBossLB, 50, 10, 0, 40);
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalMiniBossLB, 100, 0, 0, 0);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalMiniBossLB, 80, 20, 0, 0);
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
		case STATE_PROJECTILE_ENGAGE:
			RunLogicBlock(true, m_generalNeoLB, 50, 10, 0, 40);
			break;
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalNeoLB, 100, 0, 0, 0);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalNeoLB, 80, 20, 0, 0);
			break;
		default:
			break;
		}
	}
}

} // namespace RogueCastle
