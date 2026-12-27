/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Eyeball.cs. */
#include "EnemyObj_Eyeball.h"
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

EnemyObj_Eyeball::EnemyObj_Eyeball(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyEyeballIdle_Character", target, difficulty)
{
	/* EnemyObj_Eyeball.cs line 690: the pupil tracks the player. */
	m_pupil = new SpriteObj("EnemyEyeballPupil_Sprite");
	AddChild(m_pupil);
	Type = EnemyType::Eyeball;
}

/* The difficulty blocks of InitializeEV only differ by their EV names
 * (EnemyObj_Eyeball.cs line 37), so they collapse into one. */
void EnemyObj_Eyeball::InitializeOne(EnemyDifficulty difficulty)
{
	switch (difficulty)
	{
	case MINIBOSS:
		Name = EnemyEV::Eyeball_Miniboss_Name;
		MaxHealth = EnemyEV::Eyeball_Miniboss_MaxHealth;
		Damage = EnemyEV::Eyeball_Miniboss_Damage;
		XPValue = EnemyEV::Eyeball_Miniboss_XPValue;
		MinMoneyDropAmount = EnemyEV::Eyeball_Miniboss_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Eyeball_Miniboss_MaxDropAmount;
		MoneyDropChance = EnemyEV::Eyeball_Miniboss_DropChance;
		Speed = EnemyEV::Eyeball_Miniboss_Speed;
		TurnSpeed = EnemyEV::Eyeball_Miniboss_TurnSpeed;
		ProjectileSpeed = EnemyEV::Eyeball_Miniboss_ProjectileSpeed;
		CooldownTime = EnemyEV::Eyeball_Miniboss_Cooldown;
		AnimationDelay(1 / EnemyEV::Eyeball_Miniboss_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Eyeball_Miniboss_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Eyeball_Miniboss_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Eyeball_Miniboss_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Eyeball_Miniboss_IsWeighted;
		Scale(Vector2(EnemyEV::Eyeball_Miniboss_Scale.X, EnemyEV::Eyeball_Miniboss_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Eyeball_Miniboss_ProjectileScale.X, EnemyEV::Eyeball_Miniboss_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Eyeball_Miniboss_Tint.R, EnemyEV::Eyeball_Miniboss_Tint.G, EnemyEV::Eyeball_Miniboss_Tint.B));
		MeleeRadius = EnemyEV::Eyeball_Miniboss_MeleeRadius;
		ProjectileRadius = EnemyEV::Eyeball_Miniboss_ProjectileRadius;
		EngageRadius = EnemyEV::Eyeball_Miniboss_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Eyeball_Miniboss_KnockBack.X, EnemyEV::Eyeball_Miniboss_KnockBack.Y);
		PupilOffset(0);   /* EnemyObj_Eyeball.cs line 202 */
		m_pupilTo = 0;
		m_resetSpriteName = "EnemyEyeballBossEye_Character";   /* line 204 */
		break;
	case EXPERT:
		Name = EnemyEV::Eyeball_Expert_Name;
		MaxHealth = EnemyEV::Eyeball_Expert_MaxHealth;
		Damage = EnemyEV::Eyeball_Expert_Damage;
		XPValue = EnemyEV::Eyeball_Expert_XPValue;
		MinMoneyDropAmount = EnemyEV::Eyeball_Expert_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Eyeball_Expert_MaxDropAmount;
		MoneyDropChance = EnemyEV::Eyeball_Expert_DropChance;
		Speed = EnemyEV::Eyeball_Expert_Speed;
		TurnSpeed = EnemyEV::Eyeball_Expert_TurnSpeed;
		ProjectileSpeed = EnemyEV::Eyeball_Expert_ProjectileSpeed;
		CooldownTime = EnemyEV::Eyeball_Expert_Cooldown;
		AnimationDelay(1 / EnemyEV::Eyeball_Expert_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Eyeball_Expert_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Eyeball_Expert_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Eyeball_Expert_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Eyeball_Expert_IsWeighted;
		Scale(Vector2(EnemyEV::Eyeball_Expert_Scale.X, EnemyEV::Eyeball_Expert_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Eyeball_Expert_ProjectileScale.X, EnemyEV::Eyeball_Expert_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Eyeball_Expert_Tint.R, EnemyEV::Eyeball_Expert_Tint.G, EnemyEV::Eyeball_Expert_Tint.B));
		MeleeRadius = EnemyEV::Eyeball_Expert_MeleeRadius;
		ProjectileRadius = EnemyEV::Eyeball_Expert_ProjectileRadius;
		EngageRadius = EnemyEV::Eyeball_Expert_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Eyeball_Expert_KnockBack.X, EnemyEV::Eyeball_Expert_KnockBack.Y);
		break;
	case ADVANCED:
		Name = EnemyEV::Eyeball_Advanced_Name;
		MaxHealth = EnemyEV::Eyeball_Advanced_MaxHealth;
		Damage = EnemyEV::Eyeball_Advanced_Damage;
		XPValue = EnemyEV::Eyeball_Advanced_XPValue;
		MinMoneyDropAmount = EnemyEV::Eyeball_Advanced_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Eyeball_Advanced_MaxDropAmount;
		MoneyDropChance = EnemyEV::Eyeball_Advanced_DropChance;
		Speed = EnemyEV::Eyeball_Advanced_Speed;
		TurnSpeed = EnemyEV::Eyeball_Advanced_TurnSpeed;
		ProjectileSpeed = EnemyEV::Eyeball_Advanced_ProjectileSpeed;
		CooldownTime = EnemyEV::Eyeball_Advanced_Cooldown;
		AnimationDelay(1 / EnemyEV::Eyeball_Advanced_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Eyeball_Advanced_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Eyeball_Advanced_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Eyeball_Advanced_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Eyeball_Advanced_IsWeighted;
		Scale(Vector2(EnemyEV::Eyeball_Advanced_Scale.X, EnemyEV::Eyeball_Advanced_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Eyeball_Advanced_ProjectileScale.X, EnemyEV::Eyeball_Advanced_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Eyeball_Advanced_Tint.R, EnemyEV::Eyeball_Advanced_Tint.G, EnemyEV::Eyeball_Advanced_Tint.B));
		MeleeRadius = EnemyEV::Eyeball_Advanced_MeleeRadius;
		ProjectileRadius = EnemyEV::Eyeball_Advanced_ProjectileRadius;
		EngageRadius = EnemyEV::Eyeball_Advanced_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Eyeball_Advanced_KnockBack.X, EnemyEV::Eyeball_Advanced_KnockBack.Y);
		break;
	default: /* BASIC */
		Name = EnemyEV::Eyeball_Basic_Name;
		MaxHealth = EnemyEV::Eyeball_Basic_MaxHealth;
		Damage = EnemyEV::Eyeball_Basic_Damage;
		XPValue = EnemyEV::Eyeball_Basic_XPValue;
		MinMoneyDropAmount = EnemyEV::Eyeball_Basic_MinDropAmount;
		MaxMoneyDropAmount = EnemyEV::Eyeball_Basic_MaxDropAmount;
		MoneyDropChance = EnemyEV::Eyeball_Basic_DropChance;
		Speed = EnemyEV::Eyeball_Basic_Speed;
		TurnSpeed = EnemyEV::Eyeball_Basic_TurnSpeed;
		ProjectileSpeed = EnemyEV::Eyeball_Basic_ProjectileSpeed;
		CooldownTime = EnemyEV::Eyeball_Basic_Cooldown;
		AnimationDelay(1 / EnemyEV::Eyeball_Basic_AnimationDelay);
		AlwaysFaceTarget = EnemyEV::Eyeball_Basic_AlwaysFaceTarget;
		CanFallOffLedges = EnemyEV::Eyeball_Basic_CanFallOffLedges;
		CanBeKnockedBack = EnemyEV::Eyeball_Basic_CanBeKnockedBack;
		IsWeightedFlag = EnemyEV::Eyeball_Basic_IsWeighted;
		Scale(Vector2(EnemyEV::Eyeball_Basic_Scale.X, EnemyEV::Eyeball_Basic_Scale.Y));
		ProjectileScale = Vector2(EnemyEV::Eyeball_Basic_ProjectileScale.X, EnemyEV::Eyeball_Basic_ProjectileScale.Y);
		if (NumChildren() > 0)
			GetChildAt(0)->TextureColor(Color(EnemyEV::Eyeball_Basic_Tint.R, EnemyEV::Eyeball_Basic_Tint.G, EnemyEV::Eyeball_Basic_Tint.B));
		MeleeRadius = EnemyEV::Eyeball_Basic_MeleeRadius;
		ProjectileRadius = EnemyEV::Eyeball_Basic_ProjectileRadius;
		EngageRadius = EnemyEV::Eyeball_Basic_EngageRadius;
		ProjectileDamage = Damage;
		KnockBack = Vector2(EnemyEV::Eyeball_Basic_KnockBack.X, EnemyEV::Eyeball_Basic_KnockBack.Y);
		break;
	}
}

void EnemyObj_Eyeball::InitializeEV()
{
	InitializeOne(DifficultyType);
}

bool EnemyObj_Eyeball::InitializeLogic()
{
	ProjectileData projData(this);
	projData.SpriteName = "EyeballProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Target = m_target;
	projData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.CollidesWithTerrain = false;
	projData.Scale = ProjectileScale;
	LogicSet fireProjectileBasicLS(this);
	fireProjectileBasicLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballFire_Character", true, true));
	fireProjectileBasicLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileBasicLS.AddAction(Play3DSoundLogicAction({ "Eyeball_ProjectileAttack" }));
	fireProjectileBasicLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileBasicLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballIdle_Character", false, false));
	fireProjectileBasicLS.AddAction(DelayLogicAction(1.0f, 3.0f));
	fireProjectileBasicLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileAdvancedLS(this);
	fireProjectileAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballFire_Character", true, true));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileAdvancedLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.15f));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.15f));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.15f));
	fireProjectileAdvancedLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileAdvancedLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballIdle_Character", false, false));
	fireProjectileAdvancedLS.AddAction(DelayLogicAction(0.75f, 2.0f));
	fireProjectileAdvancedLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileExpertLS(this);
	fireProjectileExpertLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballFire_Character", true, true));
	fireProjectileExpertLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileExpertLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileExpertLS.AddAction(DelayLogicAction(0.1f));
	ThrowThreeProjectiles(fireProjectileExpertLS);
	fireProjectileExpertLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballIdle_Character", false, false));
	fireProjectileExpertLS.AddAction(DelayLogicAction(1.0f, 3.0f));
	fireProjectileExpertLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileCardinalSpinLS(this);
	fireProjectileCardinalSpinLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossFire_Character", true, true));
	fireProjectileCardinalSpinLS.AddAction(RunFunctionLogicAction([this] { MovePupil(0); }));
	fireProjectileCardinalSpinLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupilFire_Sprite"); }));
	fireProjectileCardinalSpinLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileCardinalSpinLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileCardinalSpinLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileCardinalSpinLS.AddAction(RunFunctionLogicAction([this] { ThrowCardinalProjectiles(0, true, 0); }));
	fireProjectileCardinalSpinLS.AddAction(DelayLogicAction(3.15f));
	fireProjectileCardinalSpinLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossEye_Character", false, false));
	fireProjectileCardinalSpinLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupil_Sprite"); }));
	fireProjectileCardinalSpinLS.AddAction(RunFunctionLogicAction([this] { MovePupil(30); }));
	fireProjectileCardinalSpinLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileCardinalSpinNeoLS(this);
	fireProjectileCardinalSpinNeoLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossFire_Character", true, true));
	fireProjectileCardinalSpinNeoLS.AddAction(RunFunctionLogicAction([this] { MovePupil(0); }));
	fireProjectileCardinalSpinNeoLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupilFire_Sprite"); }));
	fireProjectileCardinalSpinNeoLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileCardinalSpinNeoLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileCardinalSpinNeoLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileCardinalSpinNeoLS.AddAction(RunFunctionLogicAction([this] { ThrowCardinalProjectiles(0, true, 0); }));
	fireProjectileCardinalSpinNeoLS.AddAction(DelayLogicAction(3.0f));
	fireProjectileCardinalSpinNeoLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossEye_Character", false, false));
	fireProjectileCardinalSpinNeoLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupil_Sprite"); }));
	fireProjectileCardinalSpinNeoLS.AddAction(RunFunctionLogicAction([this] { MovePupil(30); }));
	fireProjectileCardinalSpinNeoLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileSprayLS(this);
	fireProjectileSprayLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossFire_Character", true, true));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { MovePupil(0); }));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupilFire_Sprite"); }));
	fireProjectileSprayLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileSprayLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileSprayLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { ThrowSprayProjectiles(true); }));
	fireProjectileSprayLS.AddAction(DelayLogicAction(1.6f));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { ThrowSprayProjectiles(true); }));
	fireProjectileSprayLS.AddAction(DelayLogicAction(1.6f));
	fireProjectileSprayLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossEye_Character", false, false));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupil_Sprite"); }));
	fireProjectileSprayLS.AddAction(RunFunctionLogicAction([this] { MovePupil(30); }));
	fireProjectileSprayLS.Tag = LogicSetType_ATTACK;
	LogicSet fireProjectileRandomLS(this);
	fireProjectileRandomLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossFire_Character", true, true));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { MovePupil(0); }));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupilFire_Sprite"); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(FireballDelay));
	fireProjectileRandomLS.AddAction(Play3DSoundLogicAction({ "EyeballFire1" }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.1f));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { ThrowRandomProjectiles(); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.575f));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { ThrowRandomProjectiles(); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.575f));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { ThrowRandomProjectiles(); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.575f));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { ThrowRandomProjectiles(); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.575f));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { ThrowRandomProjectiles(); }));
	fireProjectileRandomLS.AddAction(DelayLogicAction(0.575f));
	fireProjectileRandomLS.AddAction(ChangeSpriteLogicAction("EnemyEyeballBossEye_Character", false, false));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { m_pupil->ChangeSprite("EnemyEyeballBossPupil_Sprite"); }));
	fireProjectileRandomLS.AddAction(RunFunctionLogicAction([this] { MovePupil(30); }));
	fireProjectileRandomLS.Tag = LogicSetType_ATTACK;
	LogicSet doNothing(this);
	doNothing.AddAction(DelayLogicAction(0.2f, 0.5f));
	m_generalBasicLB.AddLogicSet(fireProjectileBasicLS, doNothing);
	m_generalAdvancedLB.AddLogicSet(fireProjectileAdvancedLS, doNothing);
	m_generalExpertLB.AddLogicSet(fireProjectileExpertLS, doNothing);
	m_generalMiniBossLB.AddLogicSet(fireProjectileCardinalSpinLS, fireProjectileSprayLS, fireProjectileRandomLS, doNothing);
	m_generalCooldownLB.AddLogicSet(doNothing);
	m_generalNeoLB.AddLogicSet(fireProjectileCardinalSpinNeoLS, fireProjectileSprayLS, fireProjectileRandomLS, doNothing);
	AddLogicBlocks({ &m_generalNeoLB, &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB, &m_generalCooldownLB });
	SetCooldownLogicBlock(m_generalCooldownLB, 100);
	return true;
}

void EnemyObj_Eyeball::ThrowRandomProjectiles()
{
	ProjectileData RandomBullet(this);
	RandomBullet.SpriteName = "EyeballProjectile_Sprite";
	RandomBullet.SourceAnchor = Vector2();
	RandomBullet.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	RandomBullet.IsWeighted = false;
	RandomBullet.Damage = Damage;
	RandomBullet.Angle = Vector2(0, 0);
	RandomBullet.CollidesWithTerrain = false;
	RandomBullet.Scale = ProjectileScale;
	{
		RandomBullet.Angle = Vector2(0, 44);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(45, 89);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(90, 134);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(135, 179);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(180, 224);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(225, 269);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(270, 314);
		m_levelScreen->FireProjectile(RandomBullet);
		RandomBullet.Angle = Vector2(315, 359);
		m_levelScreen->FireProjectile(RandomBullet);
	}
}

void EnemyObj_Eyeball::RunBasicLogic()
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

void EnemyObj_Eyeball::RunAdvancedLogic()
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

void EnemyObj_Eyeball::RunExpertLogic()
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

void EnemyObj_Eyeball::RunMinibossLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
		if (!IsNeo)
			RunLogicBlock(true, m_generalMiniBossLB, 40, 20, 40, 0);
		else
			RunLogicBlock(false, m_generalNeoLB, 53, 12, 35, 0);
		break;
	default:
		break;
	}
}

void EnemyObj_Eyeball::ThrowThreeProjectiles(LogicSet &ls)
{
	ProjectileData expertData(this);
	expertData.SpriteName = "EyeballProjectile_Sprite";
	expertData.Target = m_target;
	expertData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	expertData.Damage = (int) Damage;
	expertData.CollidesWithTerrain = false;
	expertData.Scale = ProjectileScale;
	for (int i = 0; i <= 3; i++)
	{
		for (float offset : { 0.0f, 45.0f, -45.0f })
		{
			expertData.AngleOffset = offset;
			ls.AddAction(FireProjectileLogicAction(expertData));
		}
		ls.AddAction(DelayLogicAction(0.1f));
	}
}

void EnemyObj_Eyeball::ThrowCardinalProjectiles(int startProjIndex, bool randomizeFlipper, int flipper)
{
	/* ThrowCardinalProjectiles / ThrowCardinalProjectilesNeo: four shots at
	 * right angles, turning, one round every 0.12 s */
	if (startProjIndex >= (IsNeo ? 13 : 17)) return;
	ProjectileData cardinalData(this);
	cardinalData.SpriteName = "EyeballProjectile_Sprite";
	cardinalData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	cardinalData.Damage = (int) Damage;
	cardinalData.Scale = ProjectileScale;
	cardinalData.CollidesWithTerrain = false;
	if (randomizeFlipper)
		flipper = CDGMath::RandomPlusMinus();
	for (int angle = -10; angle <= 260; angle += 90)
	{
		cardinalData.AngleOffset = (float) (angle + startProjIndex * (IsNeo ? 17 : 10) * flipper);
		m_levelScreen->FireProjectile(cardinalData);
	}
	m_cardinalIndex = startProjIndex + 1;
	m_cardinalFlipper = flipper;
	m_cardinalTimer = 0.12f;
}

void EnemyObj_Eyeball::ThrowSprayProjectiles(bool firstShot)
{
	ProjectileData starData(this);
	starData.SpriteName = "EyeballProjectile_Sprite";
	starData.Speed = Vector2(ProjectileSpeed, ProjectileSpeed);
	starData.Damage = (int) Damage;
	starData.CollidesWithTerrain = false;
	starData.Scale = ProjectileScale;
	for (int i = 0; i <= 360; i += 30)
	{
		starData.AngleOffset = (float) ((firstShot ? 10 : 20) + i);
		m_levelScreen->FireProjectile(starData);
	}
	if (firstShot) m_sprayTimer = 0.8f;
}

void EnemyObj_Eyeball::MovePupil(float to)
{
	/* LockEyeball / UnlockEyeball: 0.5 s, Quad.EaseInOut */
	m_pupilFrom = m_pupilOffset;
	m_pupilTo = to;
	m_pupilTime = 0;
}

void EnemyObj_Eyeball::ChangeToBossPupil()
{
	/* EnemyObj_Eyeball.cs line 518 */
	m_pupil->ChangeSprite("EnemyEyeballBossPupil_Sprite");
	m_pupil->Scale(Vector2(0.9f, 0.9f));
}

void EnemyObj_Eyeball::UpdateEnemy(GameTime *gameTime)
{
	const float elapsed = (float) gameTime->ElapsedGameTime;
	FrameSound(0, 2, "Eyeball_Prefire");   /* m_squishSound */
	if (m_pupilTime < 0.5f)
	{
		m_pupilTime = fminf(m_pupilTime + elapsed, 0.5f);
		const float t = m_pupilTime / 0.5f;
		m_pupilOffset = m_pupilFrom + (m_pupilTo - m_pupilFrom) * (t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t));
	}
	/* EnemyObj_Eyeball.cs line 700: the pupil looks at the player. */
	const float angle = atan2f(m_target->Y() - Y(), m_target->X() - X());
	m_pupil->X(cosf(angle) * (int) m_pupilOffset);
	m_pupil->Y(sinf(angle) * (int) m_pupilOffset);
	/* The original's delayed calls */
	if (m_cardinalTimer > 0 && (m_cardinalTimer -= elapsed) <= 0)
		ThrowCardinalProjectiles(m_cardinalIndex, false, m_cardinalFlipper);
	if (m_sprayTimer > 0 && (m_sprayTimer -= elapsed) <= 0)
		ThrowSprayProjectiles(false);
}

void EnemyObj_Eyeball::ResetState()
{
	m_cardinalTimer = m_sprayTimer = 0;
	EnemyObj::ResetState();
}

} // namespace RogueCastle
