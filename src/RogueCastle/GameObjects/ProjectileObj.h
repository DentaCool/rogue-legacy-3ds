/* Port of RogueCastle/src/Game Objects/ProjectileObj.cs: a weighted sprite
 * with a weapon box. Enemy projectiles damage the player; the player's
 * spells (CollisionTypeTag = 2) damage the enemies. The per-spell behaviour
 * (boomerang, bounce, homing crows, damage shield, laser...) is Update /
 * CollisionResponse / ActivateEffect below, from ProjectileObj.cs.
 */
#ifndef ROGUE_CASTLE_PROJECTILE_OBJ_H
#define ROGUE_CASTLE_PROJECTILE_OBJ_H

#include "../../DS2DEngine/GameObjs/PhysicsObjContainer.h"
#include "../Types/SpellType.h"

namespace RogueCastle
{

class ProjectileObj : public DS2DEngine::PhysicsObjContainer
{
public:
	ProjectileObj(const std::string &spriteName, Vector2 position,
	              Vector2 angle, float speed, int damage,
	              Vector2 scale, bool weighted);

	void Update(GameTime *gameTime) override;
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;

	/* The boxes of the frame shown, like PhysicsObj.cs: often smaller than
	 * the picture (a fireball's flames do not burn), none on some frames */
	void UpdateCollisionBoxes() override;

	int DealsDamage() const override { return Damage; }
	bool IsSpellProjectile() const override { return true; }
	bool Reflect(int playerBoxType, bool airAttacking, bool blocking) override;
	/* EnergonProjectileObj: the type (0 sword, 1 shield, 2 down sword) the
	 * hero must answer with to send it back; -1 for other shots */
	int EnergonType = -1;
	const std::string *KillerName(bool &boss) const override;
	void ReturnDamage(int damage) override;
	bool OfDeadBoss() const override;
	float CentreX() const override { return Bounds().X + Bounds().Width / 2.0f; }
	uint8_t ProjectileSpell() const override { return Spell; }
	/* ProjectileObj.cs line 697: DestroysWithEnemy. */
	void OnEnemyHit() override
	{
		if (DestroysWithEnemy && !IsDying)
			RunDestroyAnimation(CollisionTypeTag() == 3);   /* an enemy's: it hit the hero */
	}
	/* The bone has no terrain box; its weapon box bounds stand in for the
	 * active-bounds filter and the out-of-play check. */
	bool SaysWhenItMoves() const override { return false; }   /* its bounds follow it at once */
	Rectangle TerrainBounds() const override { return Bounds(); }
	int Damage = 5;
	float RotationSpeed = 0;   /* degrees per 1/60 s */
	bool DestroysWithTerrain = false;
	bool IsKilled = false;
	/* Set to false right before the level screen frees the projectile;
	 * the enemies that hold one (the flail ball, the wizards' summons)
	 * check it so they never touch freed memory. */
	bool IsAlive = true;
	/* A held projectile (the flail ball, a channel marker) is owned by
	 * an enemy: the level screen must not free it on a room transition.
	 * The owner releases it, then nulls its pointer. */
	bool Held = false;
	void Release() { Held = false; KillProjectile(); }
	/* The picture shown: its labels, its animation */
	DS2DEngine::SpriteObj *Sprite() const { return static_cast<DS2DEngine::SpriteObj *>(GetChildAt(0)); }
	/* The wizards' shots pass through the walls near their hand: the
	 * terrain counts after this many seconds */
	float TerrainAfter = 0;
	/* The wizards' fireball: from nothing, 0.5 s, Back.EaseOut */
	void Grow();
	/* ProjectileObj.cs: projectiles are given a lifespan; 0 = live until
	 * they hit something or leave play. */
	float LifeSpan = 0;

	/* The spell behaviours (ProjectileObj.cs fields). */
	uint8_t Spell = 0;
	float AltX = 0, AltY = 0;      /* per-spell scratch values */
	float Orientation = 0;          /* radians, for homing/bounce */
	float TurnSpeed = 0;
	bool ChaseTarget = false;
	/* ChaseTarget on something other than an enemy (the expert turret's
	 * shots home on the hero) */
	DS2DEngine::GameObj *ChaseObj = nullptr;
	/* FollowArc: the sprite points along its flight (arrows, daggers) */
	bool FollowArc = false;
	class EnemyObj *Target = nullptr;
	bool IgnoreBoundsCheck = false;
	bool CollidesWithTerrainFlag = false;
	bool CollidesWith1Ways = false;
	bool DestroysWithEnemy = false;
	bool CanBeFusRohDahed = true;   /* the barbarian's shout blows it away */
	bool LockPosition = false;
	bool IgnoreInvincibleCounterFlag = false;   /* hits enemies still blinking */
	bool IgnoreInvincibleCounter() const override { return IgnoreInvincibleCounterFlag; }
	bool WrapProjectile = false;       /* leaves the room by one side, comes back by the other */
	bool IsDying = false;
	float BlinkTime = 0;
	/* ProjectileObj.cs line 562 (ActivateEffect). */
	void ActivateEffect();
	/* ProjectileObj.cs line 455: freed at once, the level screen lets the
	 * ImpactEffectPool play its end. 0 none, 1 on a wall or an enemy, 2 on
	 * the hero */
	void RunDestroyAnimation(bool hitPlayer) { if (!IsKilled) DestroyAnimation = hitPlayer ? 2 : 1; KillProjectile(); }
	uint8_t DestroyAnimation = 0;
	void KillProjectile() { IsKilled = true; Visible(false); IsCollidableFlag = false; }

	/* The last boss's tweens (EnemyObj_LastBoss.cs lines 1055 to 1180).
	 * Fly: goes off after a while, straight or (rising) faster and faster
	 * after fading in. Spear: springs up, stays, goes back in. */
	void Fly(Vector2 by, float delay, float duration, bool rising);
	void Slam();   /* the giant sword: drops 20 and fades in, 0.1 s */
	void Spear(float delay, float duration, bool sounds);

	/* The source (for the damage return and the debug); not owned. */
	class EnemyObj *Source = nullptr;
	bool Demented = false;   /* fired by a hallucination */
	bool IsHallucination() const override { return Demented; }
	/* The player who cast the spell; not owned. */
	class PlayerObj *SourcePlayer = nullptr;

private:
	enum { NO_SCRIPT, FLY, RISE, SPEAR, SLAM, GROW } m_script = NO_SCRIPT;
	Vector2 m_scriptFrom, m_scriptBy;
	float m_scriptTime = 0, m_scriptDelay = 0, m_scriptDuration = 0;
	bool m_scriptSounds = false;
	void UpdateScript(float elapsed);
	float m_speed = 0;
	float m_elapsedLifeSpan = 0;
	float m_blinkTimer = 0;
	void TurnToFace(Vector2 facePosition, float turnSpeed, float elapsed);
	void MoveByHeading(float elapsed);
};

} // namespace RogueCastle

#endif
