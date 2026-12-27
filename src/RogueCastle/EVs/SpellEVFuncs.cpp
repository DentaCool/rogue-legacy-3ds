/* Port of the code part of RogueCastle/src/EVs/SpellEV.cs. */
#include "SpellEVFuncs.h"
#include "../Types/SpellType.h"

namespace ST = SpellType;

/* The generated SpellEV.h is in the global namespace; the code part
 * follows it (the C# has both in one class). */
RogueCastle::ProjectileData SpellEV::GetProjData(uint8_t spellType, RogueCastle::PlayerObj *player)
{
	/* SpellEV.cs line 29: the projectile blueprint per spell. */
	RogueCastle::ProjectileData d(player);
	d.SpriteName = "BoneProjectile_Sprite";
	d.CollidesWithTerrain = false;
	d.ShowIcon = false;

	switch (spellType)
	{
	case ST::Axe:
		d.SpriteName = "SpellAxe_Sprite";
		d.Angle = Vector2(-74, -74);
		d.Speed = Vector2(1050, 1050);
		d.SourceAnchor = Vector2(50, -50);
		d.IsWeighted = true;
		d.RotationSpeed = 10;
		d.CollidesWithTerrain = false;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.Scale = Vector2(3, 3);
		break;
	case ST::Dagger:
		d.SpriteName = "SpellDagger_Sprite";
		d.Angle = Vector2(0, 0);
		d.SourceAnchor = Vector2(50, 0);
		d.Speed = Vector2(1750, 1750);
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = true;
		d.DestroysWithTerrain = true;
		d.Scale = Vector2(2.5f, 2.5f);
		break;
	case ST::DragonFire:
		d.SpriteName = "TurretProjectile_Sprite";
		d.Angle = Vector2(0, 0);
		d.SourceAnchor = Vector2(50, 0);
		d.Speed = Vector2(1100, 1100);
		d.Lifespan = DRAGONFIRE_XVal;
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = true;
		d.DestroysWithTerrain = true;
		d.Scale = Vector2(2.5f, 2.5f);
		break;
	case ST::DragonFireNeo:
		d.SpriteName = "TurretProjectile_Sprite";
		d.Angle = Vector2(0, 0);
		d.SourceAnchor = Vector2(50, 0);
		d.Speed = Vector2(1750, 1750);
		d.Lifespan = DRAGONFIRENEO_XVal;
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = true;
		d.DestroysWithTerrain = true;
		d.Scale = Vector2(2.75f, 2.75f);
		break;
	case ST::TimeBomb:
		d.SpriteName = "SpellTimeBomb_Sprite";
		d.Angle = Vector2(-35, -35);
		d.Speed = Vector2(500, 500);
		d.SourceAnchor = Vector2 (50, -50);
		d.IsWeighted = true;
		d.RotationSpeed = 0;
		d.StartingRotation = 0;
		d.CollidesWithTerrain = true;
		d.DestroysWithTerrain = false;
		d.CollidesWith1Ways = true;
		d.Scale = Vector2(3, 3);
		break;
	case ST::TimeStop:
		break;
	case ST::Nuke:
		d.SpriteName = "SpellNuke_Sprite";
		d.Angle = Vector2(-65, -65);
		d.Speed = Vector2(500, 500);
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = false;
		d.DestroysWithTerrain = false;
		d.ChaseTarget = false;
		d.DestroysWithEnemy = true;
		d.Scale = Vector2(2, 2);
		break;
	case ST::Translocator:
		break;
	case ST::Displacer:
		d.SourceAnchor = Vector2(0, 0);
		d.SpriteName = "SpellDisplacer_Sprite";
		d.Angle = Vector2(0, 0);
		d.Speed = Vector2(0, 0);
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = true;
		d.DestroysWithTerrain = false;
		d.CollidesWith1Ways = true;
		d.Scale = Vector2(2, 2);
		break;
	case ST::Boomerang:
		d.SpriteName = "SpellBoomerang_Sprite";
		d.Angle = Vector2(0, 0);
		d.SourceAnchor = Vector2(50, -10);
		d.Speed = Vector2(790, 790);
		d.IsWeighted = false;
		d.RotationSpeed = 25;
		d.CollidesWithTerrain = false;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.Scale = Vector2(3, 3);
		break;
	case ST::DualBlades:
		d.SpriteName = "SpellDualBlades_Sprite";
		d.Angle = Vector2(-55, -55);
		d.SourceAnchor = Vector2(50, 30);
		d.Speed = Vector2(1000, 1000);
		d.IsWeighted = false;
		d.RotationSpeed = 30;
		d.CollidesWithTerrain = false;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.Scale = Vector2(2, 2);
		break;
	case ST::Close:
		d.SpriteName = "SpellClose_Sprite";
		d.SourceAnchor = Vector2(120, -60);
		d.Speed = Vector2(0, 0);
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.DestroysWithEnemy = false;
		d.DestroysWithTerrain = false;
		d.CollidesWithTerrain = false;
		d.Scale = Vector2(2.5f, 2.5f);
		d.LockPosition = true;
		break;
	case ST::DamageShield:
		d.SpriteName = "SpellDamageShield_Sprite";
		d.Angle = Vector2(-65, -65);
		d.Speed = Vector2(3.25f, 3.25f);
		d.Target = (DS2DEngine::GameObj *) player;
		d.IsWeighted = false;
		d.RotationSpeed = 0;
		d.CollidesWithTerrain = false;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.Scale = Vector2(3.0, 3.0);
		d.DestroyOnRoomTransition = false;
		break;
	case ST::Bounce:
		d.SpriteName = "SpellBounce_Sprite";
		d.Angle = Vector2(-135, -135);
		d.Speed = Vector2(785, 785);
		d.IsWeighted = false;
		d.StartingRotation = -135;
		d.FollowArc = false;
		d.RotationSpeed = 20;
		d.SourceAnchor = Vector2(-10, -10);
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.CollidesWithTerrain = true;
		d.Scale = Vector2(3.25f, 3.25f);
		break;
	case ST::Laser:
		d.SpriteName = "LaserSpell_Sprite";
		d.Angle = Vector2(0, 0);
		d.Speed = Vector2(0, 0);
		d.IsWeighted = false;
		d.IsCollidable = false;
		d.StartingRotation = 0;
		d.FollowArc = false;
		d.RotationSpeed = 0;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.CollidesWithTerrain = false;
		d.LockPosition = true;
		break;
	case ST::RapidDagger:
		d.SpriteName = "LaserSpell_Sprite";
		d.Angle = Vector2(0, 0);
		d.Speed = Vector2(0, 0);
		d.IsWeighted = false;
		d.IsCollidable = false;
		d.StartingRotation = 0;
		d.FollowArc = false;
		d.RotationSpeed = 0;
		d.DestroysWithTerrain = false;
		d.DestroysWithEnemy = false;
		d.CollidesWithTerrain = false;
		d.LockPosition = true;
		break;
	default:
		break;
	}
	return d;
}

int SpellEV::GetManaCost(uint8_t spellType)
{
	/* SpellEV.cs line 234. */
	switch (spellType)
	{
	case ST::Dagger: return DAGGER_Cost;
	case ST::Axe: return AXE_Cost;
	case ST::TimeBomb: return TIMEBOMB_Cost;
	case ST::TimeStop: return TIMESTOP_Cost;
	case ST::Nuke: return NUKE_Cost;
	case ST::Translocator: return TRANSLOCATER_Cost;
	case ST::Displacer: return DISPLACER_Cost;
	case ST::Boomerang: return BOOMERANG_Cost;
	case ST::DualBlades: return DUAL_BLADES_Cost;
	case ST::Close: return CLOSE_Cost;
	case ST::DamageShield: return DAMAGE_SHIELD_Cost;
	case ST::Bounce: return BOUNCE_Cost;
	case ST::Laser: return LASER_Cost;
	case ST::DragonFire: return DRAGONFIRE_Cost;
	case ST::DragonFireNeo: return DRAGONFIRENEO_Cost;
	case ST::RapidDagger: return RAPIDDAGGER_Cost;
	}
	return 0;
}

float SpellEV::GetDamageMultiplier(uint8_t spellType)
{
	/* SpellEV.cs line 316. */
	switch (spellType)
	{
	case ST::Dagger: return DAGGER_Damage;
	case ST::Axe: return AXE_Damage;
	case ST::TimeBomb: return TIMEBOMB_Damage;
	case ST::TimeStop: return TIMESTOP_Damage;
	case ST::Nuke: return NUKE_Damage;
	case ST::Translocator: return TRANSLOCATER_Damage;
	case ST::Displacer: return DISPLACER_Damage;
	case ST::Boomerang: return BOOMERANG_Damage;
	case ST::DualBlades: return DUAL_BLADES_Damage;
	case ST::Close: return CLOSE_Damage;
	case ST::DamageShield: return DAMAGE_SHIELD_Damage;
	case ST::Bounce: return BOUNCE_Damage;
	case ST::Laser: return LASER_Damage;
	case ST::DragonFire: return DRAGONFIRE_Damage;
	case ST::DragonFireNeo: return DRAGONFIRENEO_Damage;
	case ST::RapidDagger: return RAPIDDAGGER_Damage;
	}
	return 0;
}

float SpellEV::GetXValue(uint8_t spellType)
{
	switch (spellType)
	{
	case ST::Dagger: return DAGGER_XVal;
	case ST::Axe: return AXE_XVal;
	case ST::TimeBomb: return TIMEBOMB_XVal;
	case ST::TimeStop: return TIMESTOP_XVal;
	case ST::Nuke: return NUKE_XVal;
	case ST::Translocator: return TRANSLOCATER_XVal;
	case ST::Displacer: return DISPLACER_XVal;
	case ST::Boomerang: return BOOMERANG_XVal;
	case ST::DualBlades: return DUAL_BLADES_XVal;
	case ST::Close: return CLOSE_XVal;
	case ST::DamageShield: return DAMAGE_SHIELD_XVal;
	case ST::Bounce: return BOUNCE_XVal;
	case ST::Laser: return LASER_XVal;
	case ST::DragonFire: return DRAGONFIRE_XVal;
	case ST::DragonFireNeo: return DRAGONFIRENEO_XVal;
	}
	return 0;
}

float SpellEV::GetYValue(uint8_t spellType)
{
	switch (spellType)
	{
	case ST::Dagger: return DAGGER_YVal;
	case ST::Axe: return AXE_YVal;
	case ST::TimeBomb: return TIMEBOMB_YVal;
	case ST::TimeStop: return TIMESTOP_YVal;
	case ST::Nuke: return NUKE_YVal;
	case ST::Translocator: return TRANSLOCATER_YVal;
	case ST::Displacer: return DISPLACER_YVal;
	case ST::Boomerang: return BOOMERANG_YVal;
	case ST::DualBlades: return DUAL_BLADES_YVal;
	case ST::Close: return CLOSE_YVal;
	case ST::DamageShield: return DAMAGE_SHIELD_YVal;
	case ST::Bounce: return BOUNCE_YVal;
	case ST::Laser: return LASER_YVal;
	case ST::DragonFire: return DRAGONFIRE_YVal;
	case ST::DragonFireNeo: return DRAGONFIRENEO_YVal;
	}
	return 0;
}

