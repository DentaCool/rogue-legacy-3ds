/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Turret.cs. */
#include "EnemyObj_Turret.h"
#include <climits>
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ProjectileObj.h"
#include "../../Types/EnemyType.h"
#include "../Player/PlayerObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cmath>
#include "../../../Audio/Audio.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static const float PI = 3.14159265358979323846f;

EnemyObj_Turret::EnemyObj_Turret(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("EnemyTurretFire_Character", target, difficulty)
{
	/* EnemyObj_Turret.cs line 152 (constructor). */
	IsCollidableFlag = false;
	ForceDraw(true);
	Type = EnemyType::Turret;
	StopAnimation();
	PlayAnimationOnRestart = false;
	NonKillable = true;
	LockFlip = true;   /* EnemyObj_Turret.cs line 36: it keeps its placed side */
}

void EnemyObj_Turret::InitializeEV()
{
	/* EnemyObj_Turret.cs line 17: the same stats for every difficulty. */
	Scale(Vector2(2.0f, 2.0f));
	AnimationDelay(1 / 10.0f);
	Speed = 0;
	MaxHealth = 10;
	EngageRadius = 30;
	ProjectileRadius = 20;
	MeleeRadius = 10;
	CooldownTime = 2.0f;
	KnockBack = Vector2(1, 2);
	Damage = 25;
	JumpHeight = 20.5f;
	AlwaysFaceTarget = false;
	CanFallOffLedges = false;
	XPValue = 2;
	CanBeKnockedBack = false;
	IsWeightedFlag = false;
	Name = "Wall Turret";
}

bool EnemyObj_Turret::InitializeLogic()
{
	float angle = Rotation();
	float delay = ParseTagToFloat("delay");
	float speed = ParseTagToFloat("speed");
	if (delay == 0)
	{
		delay = 10000;
	}
	ProjectileData projData(this);
	projData.SpriteName = "TurretProjectile_Sprite";
	projData.SourceAnchor = Vector2();
	projData.Speed = Vector2(speed, speed);
	projData.IsWeighted = false;
	projData.Damage = Damage;
	projData.Angle = Vector2(angle, angle);
	projData.CollidesWithTerrain = true;
	projData.Scale = ProjectileScale;
	LogicSet fireProjectileLS(this);
	fireProjectileLS.AddAction(PlayAnimationLogicAction(false), Parallel);
	fireProjectileLS.AddAction(FireProjectileLogicAction(projData));
	fireProjectileLS.AddAction(Play3DSoundLogicAction({ "Turret_Attack01", "Turret_Attack02", "Turret_Attack03" }));
	fireProjectileLS.AddAction(DelayLogicAction(delay));
	m_generalBasicLB.AddLogicSet(fireProjectileLS);
	m_generalAdvancedLB.AddLogicSet(fireProjectileLS);
	m_generalExpertLB.AddLogicSet(fireProjectileLS);
	m_generalMiniBossLB.AddLogicSet(fireProjectileLS);
	AddLogicBlocks({ &m_generalBasicLB, &m_generalAdvancedLB, &m_generalExpertLB, &m_generalMiniBossLB });
	return true;
}

void EnemyObj_Turret::RunBasicLogic()
{
	switch (State)
	{
	case STATE_MELEE_ENGAGE:
	case STATE_PROJECTILE_ENGAGE:
	case STATE_ENGAGE:
	case STATE_WANDER:
	default:
		RunLogicBlock(false, m_generalBasicLB, 100);
		break;
	}
}

void EnemyObj_Turret::RunAdvancedLogic()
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

void EnemyObj_Turret::RunExpertLogic()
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

void EnemyObj_Turret::RunMinibossLogic()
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

} // namespace RogueCastle
