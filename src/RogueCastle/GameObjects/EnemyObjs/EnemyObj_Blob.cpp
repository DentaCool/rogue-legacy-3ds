/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Blob.cs. */
#include "EnemyObj_Blob.h"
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

EnemyObj_Blob::EnemyObj_Blob(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyBlobIdle_Character", target, difficulty)
{
	Type = EnemyType::Blob;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Blob.cs line 47), so they collapse into one. */
void EnemyObj_Blob::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Blob_Miniboss_Name;
		MaxHealth = EnemyEV::Blob_Miniboss_MaxHealth;
		Damage = EnemyEV::Blob_Miniboss_Damage;
		XPValue = EnemyEV::Blob_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Blob_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Blob_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Blob_Miniboss_DropChance;
		Speed = EnemyEV::Blob_Miniboss_Speed;
		TurnSpeed = EnemyEV::Blob_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Blob_Miniboss_ProjectileSpeed;
		CooldownTime = EnemyEV::Blob_Miniboss_Cooldown;
		JumpHeight = EnemyEV::Blob_Miniboss_Jump;
		AnimationDelay(1 / EnemyEV::Blob_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Blob_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Blob_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Blob_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Blob_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Blob_Miniboss_Scale.X, EnemyEV::Blob_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Blob_Miniboss_ProjectileScale.X, EnemyEV::Blob_Miniboss_ProjectileScale.Y);
		MeleeRadius = EnemyEV::Blob_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Blob_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Blob_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Blob_Miniboss_KnockBack.X, EnemyEV::Blob_Miniboss_KnockBack.Y);
		m_resetSpriteName = "EnemyBlobBossIdle_Character";
		break;
	case EXPERT:
		Name = EnemyEV::Blob_Expert_Name;
		MaxHealth = EnemyEV::Blob_Expert_MaxHealth;
		Damage = EnemyEV::Blob_Expert_Damage;
		XPValue = EnemyEV::Blob_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Blob_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Blob_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Blob_Expert_DropChance;
		Speed = EnemyEV::Blob_Expert_Speed;
		TurnSpeed = EnemyEV::Blob_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Blob_Expert_ProjectileSpeed;
		CooldownTime = EnemyEV::Blob_Expert_Cooldown;
		JumpHeight = EnemyEV::Blob_Expert_Jump;
		AnimationDelay(1 / EnemyEV::Blob_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Blob_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Blob_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Blob_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Blob_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Blob_Expert_Scale.X, EnemyEV::Blob_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Blob_Expert_ProjectileScale.X, EnemyEV::Blob_Expert_ProjectileScale.Y);
		MeleeRadius = EnemyEV::Blob_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Blob_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Blob_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Blob_Expert_KnockBack.X, EnemyEV::Blob_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Blob_Advanced_Name;
		MaxHealth = EnemyEV::Blob_Advanced_MaxHealth;
		Damage = EnemyEV::Blob_Advanced_Damage;
		XPValue = EnemyEV::Blob_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Blob_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Blob_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Blob_Advanced_DropChance;
		Speed = EnemyEV::Blob_Advanced_Speed;
		TurnSpeed = EnemyEV::Blob_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Blob_Advanced_ProjectileSpeed;
		CooldownTime = EnemyEV::Blob_Advanced_Cooldown;
		JumpHeight = EnemyEV::Blob_Advanced_Jump;
		AnimationDelay(1 / EnemyEV::Blob_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Blob_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Blob_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Blob_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Blob_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Blob_Advanced_Scale.X, EnemyEV::Blob_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Blob_Advanced_ProjectileScale.X, EnemyEV::Blob_Advanced_ProjectileScale.Y);
		MeleeRadius = EnemyEV::Blob_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Blob_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Blob_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Blob_Advanced_KnockBack.X, EnemyEV::Blob_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Blob_Basic_Name;
		MaxHealth = EnemyEV::Blob_Basic_MaxHealth;
		Damage = EnemyEV::Blob_Basic_Damage;
		XPValue = EnemyEV::Blob_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Blob_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Blob_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Blob_Basic_DropChance;
		Speed = EnemyEV::Blob_Basic_Speed;
		TurnSpeed = EnemyEV::Blob_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Blob_Basic_ProjectileSpeed;
		CooldownTime = EnemyEV::Blob_Basic_Cooldown;
		JumpHeight = EnemyEV::Blob_Basic_Jump;
		AnimationDelay(1 / EnemyEV::Blob_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Blob_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Blob_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Blob_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Blob_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Blob_Basic_Scale.X, EnemyEV::Blob_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Blob_Basic_ProjectileScale.X, EnemyEV::Blob_Basic_ProjectileScale.Y);
		MeleeRadius = EnemyEV::Blob_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Blob_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Blob_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Blob_Basic_KnockBack.X, EnemyEV::Blob_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Blob::InitializeEV()
{
	InitializeOne(DifficultyType);
	/* the splitting numbers per difficulty (lines 50-185, 900-920) */
	switch (DifficultyType)
	{
	case ADVANCED: NumHits = 3; BlobSizeChange = 0.6f; BlobSpeedChange = 2.25f; break;
	case EXPERT: NumHits = 4; BlobSizeChange = 0.65f; BlobSpeedChange = 2.25f; break;
	case MINIBOSS: NumHits = 6; BlobSizeChange = 0.6f; BlobSpeedChange = 2.0f; break;
	default: NumHits = 2; BlobSizeChange = 0.725f; BlobSpeedChange = 2.0f; break;
	}
	/* EnemyObj_Blob.cs lines 228-262: body, eyes, shine. The king keeps the
	 * colours of its own sprite. */
	if (DifficultyType == MINIBOSS || NumChildren() < 3)
	{
		m_resetSpriteName = "EnemyBlobBossIdle_Character";
		return;
	}
	Color body(0, 128, 0), eyes(255, 0, 0), shine(144, 238, 144);
	if (DifficultyType == ADVANCED)
		body = Color(255, 255, 0), eyes = Color(255, 192, 203), shine = Color(255, 255, 224);
	else if (DifficultyType == EXPERT)
		body = Color(255, 0, 0), eyes = Color(255, 255, 0), shine = Color(255, 192, 203);
	GetChildAt(0)->TextureColor(body);
	GetChildAt(1)->TextureColor(eyes);
	GetChildAt(1)->OutlineColour(eyes);
	GetChildAt(2)->TextureColor(shine);
	GetChildAt(2)->Opacity(0.8f);
}

void EnemyObj_Blob::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	if (m_target == nullptr || m_target->CurrentHealth <= 0 || Dying())
		return;
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
	if (CurrentHealth > 0 || IsKilled)
		return;
	CurrentHealth = MaxHealth;
	NumHits--;
	if (NumHits > 0 && m_levelScreen != nullptr)
	{
		/* CreateBlob (line 548): the same kind, smaller and faster, flung
		 * away from the hero */
		static const char *const names[] = { "BASIC", "ADVANCED", "EXPERT", "MINIBOSS" };
		EnemyObj *spawned = m_levelScreen->AddEnemyToCurrentRoom(EnemyType::Blob, Position(), names[DifficultyType]);
		if (spawned != nullptr)
		{
			EnemyObj_Blob *blob = static_cast<EnemyObj_Blob *>(spawned);
			blob->ApplyLevelGains(Level);
			blob->Scale(Vector2(ScaleX() * BlobSizeChange, ScaleY() * BlobSizeChange));
			blob->NumHits = NumHits;
			blob->Speed *= BlobSpeedChange;
			blob->IsNeo = IsNeo;
			if (IsNeo)
			{
				blob->Name = Name;
				blob->IsWeightedFlag = false;
				blob->TurnSpeed = TurnSpeed;
				blob->Speed = Speed * BlobSpeedChange;
				blob->Level = Level;
				blob->MaxHealth = blob->CurrentHealth = MaxHealth;
				blob->Damage = Damage;
				blob->ChangeNeoStats(BlobSizeChange, BlobSpeedChange, NumHits);
			}
			if (DifficultyType == MINIBOSS)
				for (int i = 0; i < NumChildren() && i < blob->NumChildren(); i++)
				{
					blob->GetChildAt(i)->TextureColor(GetChildAt(i)->TextureColor());
					blob->GetChildAt(i)->Opacity(GetChildAt(i)->Opacity());
				}
			blob->ChangeSprite(DifficultyType == MINIBOSS ? "EnemyBlobBossAir_Character" : "EnemyBlobAir_Character");
			FlingAway(blob);
		}
		/* Herodotus also spits a wizard (CreateWizard, line 613) */
		if (DifficultyType == MINIBOSS && !IsNeo)
			if (EnemyObj *wizard = m_levelScreen->AddEnemyToCurrentRoom(EnemyType::EarthWizard, Position(), "ADVANCED"))
			{
				wizard->ApplyLevelGains(Level - 12);   /* m_bossEarthWizardLevelReduction */
				FlingAway(wizard);
			}
		Scale(Vector2(ScaleX() * BlobSizeChange, ScaleY() * BlobSizeChange));
		Speed *= BlobSpeedChange;
	}
	if (NumHits <= 0)
		Kill(true);
}

bool EnemyObj_Blob::InitializeLogic()
{
	LogicSet walkTowardsLS(this);
	walkTowardsLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsLS.AddAction(Play3DSoundLogicAction({ "Blob_Move01", "Blob_Move02", "Blob_Move03", "Blank", "Blank", "Blank", "Blank", "Blank" }));
	walkTowardsLS.AddAction(DelayLogicAction(1.10f, 1.9f));
	LogicSet walkAwayLS(this);
	walkAwayLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayLS.AddAction(Play3DSoundLogicAction({ "Blob_Move01", "Blob_Move02", "Blob_Move03", "Blank", "Blank", "Blank", "Blank", "Blank" }));
	walkAwayLS.AddAction(DelayLogicAction(1.0f, 1.5f));
	LogicSet walkStopLS(this);
	walkStopLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopLS.AddAction(DelayLogicAction(0.5f,0.9f));
	LogicSet jumpLS(this);
	jumpLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpLS.AddAction(GroundCheckLogicAction());
	jumpLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpLS.AddAction(PlayAnimationLogicAction("Start", "BeforeJump", false));
	jumpLS.AddAction(DelayLogicAction(JumpDelay));
	jumpLS.AddAction(MoveLogicAction(m_target, true, Speed * 6.75f));
	jumpLS.AddAction(Play3DSoundLogicAction({ "Blob_Jump" }));
	jumpLS.AddAction(JumpLogicAction());
	jumpLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyBlobAir_Character", true, true));
	jumpLS.AddAction(DelayLogicAction(0.2f));
	jumpLS.AddAction(GroundCheckLogicAction());
	jumpLS.AddAction(Play3DSoundLogicAction({ "Blob_Land" }));
	jumpLS.AddAction(MoveLogicAction(m_target, true, Speed));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpLS.AddAction(PlayAnimationLogicAction("Start", "Jump", false));
	jumpLS.AddAction(ChangeSpriteLogicAction("EnemyBlobIdle_Character", true, true));
	jumpLS.AddAction(DelayLogicAction(0.2f));
	jumpLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpLS.Tag = LogicSetType_ATTACK;
	ProjectileData projData(this);
	projData.SpriteName = "SpellDamageShield_Sprite";
	projData.SourceAnchor = Vector2(0, 10);
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = (int) Damage;
	projData.Angle = Vector2(0, 0);
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	projData.Lifespan = ExpertBlobProjectileDuration;
	projData.LockPosition = true;
	LogicSet jumpAdvancedLS(this);
	jumpAdvancedLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpAdvancedLS.AddAction(GroundCheckLogicAction());
	jumpAdvancedLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpAdvancedLS.AddAction(PlayAnimationLogicAction("Start", "BeforeJump", false));
	jumpAdvancedLS.AddAction(DelayLogicAction(JumpDelay));
	jumpAdvancedLS.AddAction(MoveLogicAction(m_target, true, Speed * 6.75f));
	jumpAdvancedLS.AddAction(Play3DSoundLogicAction({ "Blob_Jump" }));
	jumpAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	jumpAdvancedLS.AddAction(JumpLogicAction());
	jumpAdvancedLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyBlobAir_Character", true, true));
	jumpAdvancedLS.AddAction(DelayLogicAction(0.2f));
	jumpAdvancedLS.AddAction(GroundCheckLogicAction());
	jumpAdvancedLS.AddAction(Play3DSoundLogicAction({ "Blob_Land" }));
	jumpAdvancedLS.AddAction(MoveLogicAction(m_target, true, Speed));
	jumpAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpAdvancedLS.AddAction(PlayAnimationLogicAction("Start", "Jump", false));
	jumpAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyBlobIdle_Character", true, true));
	jumpAdvancedLS.AddAction(DelayLogicAction(0.2f));
	jumpAdvancedLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpAdvancedLS.Tag = LogicSetType_ATTACK;
	LogicSet jumpExpertLS(this);
	jumpExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpExpertLS.AddAction(GroundCheckLogicAction());
	jumpExpertLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpExpertLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpExpertLS.AddAction(PlayAnimationLogicAction("Start", "BeforeJump", false));
	jumpExpertLS.AddAction(DelayLogicAction(JumpDelay));
	jumpExpertLS.AddAction(MoveLogicAction(m_target, true, Speed * 6.75f));
	jumpExpertLS.AddAction(Play3DSoundLogicAction({ "Blob_Jump" }));
	jumpExpertLS.AddAction(FireProjectileLogicAction(projData));
	jumpExpertLS.AddAction(JumpLogicAction());
	jumpExpertLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpExpertLS.AddAction(ChangeSpriteLogicAction("EnemyBlobAir_Character", true, true));
	jumpExpertLS.AddAction(DelayLogicAction(0.2f));
	jumpExpertLS.AddAction(FireProjectileLogicAction(projData));
	jumpExpertLS.AddAction(DelayLogicAction(0.2f));
	jumpExpertLS.AddAction(FireProjectileLogicAction(projData));
	jumpExpertLS.AddAction(DelayLogicAction(0.2f));
	jumpExpertLS.AddAction(GroundCheckLogicAction());
	jumpExpertLS.AddAction(Play3DSoundLogicAction({ "Blob_Land" }));
	jumpExpertLS.AddAction(MoveLogicAction(m_target, true, Speed));
	jumpExpertLS.AddAction(ChangeSpriteLogicAction("EnemyBlobJump_Character", false, false));
	jumpExpertLS.AddAction(PlayAnimationLogicAction("Start", "Jump", false));
	jumpExpertLS.AddAction(ChangeSpriteLogicAction("EnemyBlobIdle_Character", true, true));
	jumpExpertLS.AddAction(DelayLogicAction(0.2f));
	jumpExpertLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet walkTowardsBossLS(this);
	walkTowardsBossLS.AddAction(MoveLogicAction(m_target, true));
	walkTowardsBossLS.AddAction(Play3DSoundLogicAction({ "Blob_Move01", "Blob_Move02", "Blob_Move03", "Blank", "Blank", "Blank", "Blank", "Blank" }));
	walkTowardsBossLS.AddAction(DelayLogicAction(1.10f, 1.9f));
	LogicSet walkAwayBossLS(this);
	walkAwayBossLS.AddAction(MoveLogicAction(m_target, false));
	walkAwayBossLS.AddAction(Play3DSoundLogicAction({ "Blob_Move01", "Blob_Move02", "Blob_Move03", "Blank", "Blank", "Blank", "Blank", "Blank" }));
	walkAwayBossLS.AddAction(DelayLogicAction(1.0f, 1.5f));
	LogicSet walkStopBossLS(this);
	walkStopBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	walkStopBossLS.AddAction(DelayLogicAction(0.5f, 0.9f));
	LogicSet jumpBossLS(this);
	jumpBossLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpBossLS.AddAction(GroundCheckLogicAction());
	jumpBossLS.AddAction(MoveLogicAction(m_target, true, 0));
	jumpBossLS.AddAction(ChangeSpriteLogicAction("EnemyBlobBossJump_Character", false, false));
	jumpBossLS.AddAction(PlayAnimationLogicAction("Start", "BeforeJump", false));
	jumpBossLS.AddAction(DelayLogicAction(JumpDelay));
	jumpBossLS.AddAction(MoveLogicAction(m_target, true, Speed * 6.75f));
	jumpBossLS.AddAction(Play3DSoundLogicAction({ "Blob_Jump" }));
	jumpBossLS.AddAction(JumpLogicAction());
	jumpBossLS.AddAction(LockFaceDirectionLogicAction(true));
	jumpBossLS.AddAction(ChangeSpriteLogicAction("EnemyBlobBossAir_Character", true, true));
	jumpBossLS.AddAction(DelayLogicAction(0.2f));
	jumpBossLS.AddAction(GroundCheckLogicAction());
	jumpBossLS.AddAction(Play3DSoundLogicAction({ "Blob_Land" }));
	jumpBossLS.AddAction(MoveLogicAction(m_target, true, Speed));
	jumpBossLS.AddAction(ChangeSpriteLogicAction("EnemyBlobBossJump_Character", false, false));
	jumpBossLS.AddAction(PlayAnimationLogicAction("Start", "Jump", false));
	jumpBossLS.AddAction(ChangeSpriteLogicAction("EnemyBlobBossIdle_Character", true, true));
	jumpBossLS.AddAction(DelayLogicAction(0.2f));
	jumpBossLS.AddAction(LockFaceDirectionLogicAction(false));
	jumpBossLS.Tag = LogicSetType_ATTACK;
	LogicSet neoChaseLB(this);
	neoChaseLB.AddAction(ChangeSpriteLogicAction("EnemyBlobBossAir_Character", true, true));
	neoChaseLB.AddAction(Play3DSoundLogicAction({ "FairyMove1", "FairyMove2", "FairyMove3" }));
	neoChaseLB.AddAction(ChaseLogicAction(m_target, true, 1.0f));
	m_generalBasicLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, jumpLS);
	m_generalAdvancedLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, jumpAdvancedLS);
	m_generalExpertLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS, jumpExpertLS);
	m_generalCooldownLB.AddLogicSet(walkTowardsLS, walkAwayLS, walkStopLS);
	m_generalMiniBossLB.AddLogicSet(walkTowardsBossLS, walkAwayBossLS, walkStopBossLS, jumpBossLS);
	m_generalNeoLB.AddLogicSet(neoChaseLB);
	m_generalBossCooldownLB.AddLogicSet(walkTowardsBossLS, walkAwayBossLS, walkStopBossLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalCooldownLB, &m_generalNeoLB, &m_generalMiniBossLB, &m_generalBossCooldownLB });
	if (DifficultyType == MINIBOSS)
	{
		SetCooldownLogicBlock(m_generalBossCooldownLB, 40, 40, 20);
		ChangeSprite("EnemyBlobBossIdle_Character");
	}
	else
		SetCooldownLogicBlock(m_generalCooldownLB, 40, 40, 20);
	return true;
}

void EnemyObj_Blob::RunBasicLogic()
{
	if (m_isTouchingGround)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalBasicLB, 45, 0, 0, 55);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalBasicLB, 10, 10, 75, 5);
			break;
		default:
			break;
		}
	}
}

void EnemyObj_Blob::RunAdvancedLogic()
{
	if (m_isTouchingGround)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalAdvancedLB, 45, 0, 0, 55);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalAdvancedLB, 10, 10, 75, 5);
			break;
		default:
			break;
		}
	}
}

void EnemyObj_Blob::RunExpertLogic()
{
	if (m_isTouchingGround)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
			RunLogicBlock(true, m_generalExpertLB, 45, 0, 0, 55);
			break;
		case STATE_WANDER:
			RunLogicBlock(true, m_generalExpertLB, 10, 10, 75, 5);
			break;
		default:
			break;
		}
	}
}

void EnemyObj_Blob::RunMinibossLogic()
{
	if (m_isTouchingGround)
	{
		switch (State)
		{
		case STATE_MELEE_ENGAGE:
		case STATE_PROJECTILE_ENGAGE:
		case STATE_ENGAGE:
		case STATE_WANDER:
			if (!IsNeo)
				RunLogicBlock(true, m_generalMiniBossLB, 45, 0, 0, 55);
			break;
		default:
			break;
		}
	}
	else
	{
		if (IsNeo)
		{
			AnimationDelay(1 / 10.0f);
			RunLogicBlock(true, m_generalNeoLB, 100);
		}
	}
}

void EnemyObj_Blob::UpdateEnemy(GameTime *)
{
	/* EnemyObj_Blob.cs line 677: keep the air speed when the physics
	 * landing zeroes it, and go back to idle when landing between
	 * actions. */
	const char *air = DifficultyType == MINIBOSS ? "EnemyBlobBossAir_Character" : "EnemyBlobAir_Character";
	const char *idle = DifficultyType == MINIBOSS ? "EnemyBlobBossIdle_Character" : "EnemyBlobIdle_Character";
	if (!m_isTouchingGround && IsWeightedFlag && CurrentSpeed() == 0 && SpriteName() == air)
		CurrentSpeed(Speed);
	if (!LogicActive() && m_isTouchingGround && SpriteName() != idle)
	{
		ChangeSprite(idle);
		PlayAnimation(true);
	}
	if (!IsNeo) return;
	/* The flying ones of the rematch keep apart */
	for (EnemyObj *enemy : m_levelScreen->CurrentRoom()->EnemyList())
		if (enemy != nullptr && enemy != this && enemy->Type == Type && CDGMath::DistanceBetweenPts(Position(), enemy->Position()) < 150)
		{
			const Vector2 seek = 2.0f * Position() - enemy->Position();
			const float turn = CDGMath::WrapAngle(atan2f(seek.Y - Y(), seek.X - X()) - Orientation);
			Orientation = CDGMath::WrapAngle(Orientation + fmaxf(-TurnSpeed, fminf(TurnSpeed, turn)));
			Heading(Vector2(cosf(Orientation), sinf(Orientation)));
		}
}

void EnemyObj_Blob::ChangeNeoStats(float blobSizeChange, float blobSpeedChange, int numHits)
{
	NumHits = numHits;
	BlobSizeChange = blobSizeChange;
	BlobSpeedChange = blobSpeedChange;
}

void EnemyObj_Blob::FlingAway(EnemyObj *enemy) const
{
	/* CreateBlob / CreateWizard: thrown away from the hero */
	const float kx = (float) CDGMath::RandomInt(-500, -300), ky = (float) CDGMath::RandomInt(300, 700);
	const Vector2 back = m_target->CurrentEnemyKnockBack();
	enemy->Orientation = m_target->X() < X() ? 0 : (float) M_PI;
	enemy->AccelerationX(enemy->AccelerationX() + (X() < m_target->X() ? -(back.X + kx) : back.X + kx));
	enemy->AccelerationY(enemy->AccelerationY() - (back.Y + ky));
	enemy->PlayAnimation(true);
	enemy->GivesLichHealth = false;
}

void EnemyObj_Blob::Kill(bool giveXP)
{
	/* Part2 (line 846): with the last blob of the boss, its wizards */
	if (DifficultyType == MINIBOSS && m_levelScreen != nullptr && m_levelScreen->CurrentRoom() != nullptr)
	{
		bool last = true;
		for (EnemyObj *enemy : m_levelScreen->CurrentRoom()->EnemyList())
			if (enemy != this && enemy->Type == Type && !enemy->IsKilled) last = false;
		if (last)
			for (EnemyObj *enemy : m_levelScreen->CurrentRoom()->EnemyList())
				if (enemy != this && !enemy->NonKillable && !enemy->IsKilled && enemy->Type != Type) enemy->Kill(true);
	}
	EnemyObj::Kill(giveXP);
}

} // namespace RogueCastle
