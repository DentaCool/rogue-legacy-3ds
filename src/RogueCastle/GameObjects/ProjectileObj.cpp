/* Port of RogueCastle/src/Game Objects/ProjectileObj.cs. */
#include "ProjectileObj.h"
#include "../../DS2DEngine/Consts.h"
#include "../../DS2DEngine/CollisionMath.h"
#include "../EVs/GameEV.h"
#include "../../debugflags.h"
#include "../Screens/ProceduralLevelScreen.h"
#include "EnemyObjs/EnemyObj.h"
#include "../../Audio/Audio.h"
#include <cmath>

namespace RogueCastle
{

namespace ST = SpellType;

using namespace DS2DEngine;

ProjectileObj::ProjectileObj(const std::string &spriteName, Vector2 position,
                              Vector2 angle, float speed, int damage,
                              Vector2 scale, bool weighted)
	: PhysicsObjContainer("")   /* single sprite, not a character */
{
	/* The C# ProjectileObj is a PhysicsObj with the sprite set manually;
	 * the port adds one SpriteObj child to the container so the physics
	 * and drawing work through the usual paths. */
	SpriteObj *sprite = new SpriteObj(spriteName);
	AddChild(sprite);
	sprite->AnimationDelay(1 / 20.0f);   // ProjectileManager.cs line 39
	sprite->PlayAnimation(true);
	OutlineWidth(2);   // ProjectileManager.cs line 40

	Position(position);
	Scale(scale);
	Damage = damage;
	m_speed = speed;
	Heading(Vector2(angle.X, angle.Y));
	CurrentSpeed(speed);
	IsWeightedFlag = weighted;
	CollisionTypeTag(3);   /* CollisionType_ENEMY */
	ForceDraw(true);

	UpdateCollisionBoxes();
}

void ProjectileObj::UpdateCollisionBoxes()
{
	/* its only child is the SpriteObj the constructor made */
	const SpriteObj *sprite = NumChildren() > 0 ? static_cast<const SpriteObj *>(GetChildAt(0)) : nullptr;
	const std::vector<SpriteSystem::Hitbox> *boxes = sprite != nullptr ? sprite->FrameHitboxes() : nullptr;
	size_t used = 0;
	auto put = [&](const SpriteSystem::Hitbox &h, int type)
	{
		if (used == m_collisionBoxes.size())
			AddCollisionBox(0, 0, 1, 1, type);
		DS2DEngine::CollisionBox *box = m_collisionBoxes[used++];
		box->X((int) (h.X * ScaleX()));
		box->Y((int) (h.Y * ScaleY()));
		box->Width((int) (h.Width * ScaleX()));
		box->Height((int) (h.Height * ScaleY()));
		box->Type(type);
	};
	if (boxes != nullptr)
		for (const SpriteSystem::Hitbox &h : *boxes)
		{
			if (h.Type != Consts::TERRAIN_HITBOX) put(h, h.Type);
			/* In the C# the walls have a body box too, which the weapon
			 * boxes meet; here such shots carry a terrain box as well */
			if ((CollidesWithTerrainFlag || CollidesWith1Ways) && h.Type != Consts::BODY_HITBOX)
				put(h, Consts::TERRAIN_HITBOX);
		}
	for (size_t i = used; i < m_collisionBoxes.size(); i++)
		m_collisionBoxes[i]->Type(Consts::NULL_HITBOX);
}

bool ProjectileObj::Reflect(int playerBoxType, bool airAttacking, bool blocking)
{
	/* EnergonProjectileObj.cs line 50: the sword, the down strike or the
	 * block (by type) sends it back at the Energon, twice as fast */
	if (EnergonType < 0 || CollisionTypeTag() != 3 || Source == nullptr)
		return false;
	bool weapon = playerBoxType == Consts::WEAPON_HITBOX, body = playerBoxType == Consts::BODY_HITBOX;
	if ((EnergonType == 0 && weapon && !airAttacking) || (EnergonType == 1 && body && blocking)
	    || (EnergonType == 2 && weapon && airAttacking))
	{
		ChaseObj = (DS2DEngine::GameObj *) Source;
		CollisionTypeTag(2);
		m_speed *= 2;
		Audio::PlaySound("Player_Block");
		return true;
	}
	return false;
}

void ProjectileObj::ReturnDamage(int damage)
{
	if (Source != nullptr && !Source->IsKilled && !Source->Demented) Source->ReturnDamage(damage);
}

bool ProjectileObj::OfDeadBoss() const
{
	return Source != nullptr && Source->OfDeadBoss();
}

const std::string *ProjectileObj::KillerName(bool &boss) const
{
	static const std::string none;
	boss = false;
	return Source != nullptr ? Source->KillerName(boss) : &none;
}

void ProjectileObj::TurnToFace(Vector2 facePosition, float turnSpeed, float elapsed)
{
	/* ProjectileObj.cs line 262 (TurnToFace). */
	float x = facePosition.X - X(), y = facePosition.Y - Y();
	float desired = atan2f(y, x);
	float difference = desired - Orientation;
	while (difference > M_PI) difference -= 2 * (float) M_PI;
	while (difference < -M_PI) difference += 2 * (float) M_PI;
	float maxTurn = turnSpeed * 60 * elapsed;
	if (difference > maxTurn) difference = maxTurn;
	if (difference < -maxTurn) difference = -maxTurn;
	Orientation += difference;
}

void ProjectileObj::MoveByHeading(float elapsed)
{
	Position(Position() + Heading() * (m_speed * elapsed));
}

void ProjectileObj::ActivateEffect()
{
	/* ProjectileObj.cs line 562 (ActivateEffect). */
	switch (Spell)
	{
	case ST::TimeBomb:
		/* The explosion becomes a damage wall for half a second. */
		IsWeightedFlag = false;
		IsDying = true;
		CollisionTypeTag(10);   /* CollisionType_GLOBAL_DAMAGE_WALL */
		LifeSpan = 0.5f;
		m_elapsedLifeSpan = 0;
		if (NumChildren() > 0)
		{
			GameObj *sprite = GetChildAt(0);
			sprite->ChangeSprite("SpellTimeBombExplosion_Sprite");
			sprite->TextureColor(Color(255, 255, 255));
			AnimationDelay(1 / 30.0f);
			sprite->PlayAnimation(false);
			Rotation(0);
			Scale(Vector2(4, 4));
		}
		if (SourcePlayer != nullptr && SourcePlayer->LevelScreen() != nullptr)
			SourcePlayer->LevelScreen()->Effects().DisplayExplosionEffect(Position());
		Audio::PlaySound("Boss_Explo_01", "Boss_Explo_02", "Boss_Explo_03");
		break;
	case ST::Nuke:
		if (SourcePlayer != nullptr && SourcePlayer->LevelScreen() != nullptr)
		{
			SourcePlayer->LevelScreen()->DamageAllEnemies(Damage);
			SourcePlayer->LevelScreen()->Effects().DisplayDeathEffect(Position());
		}
		RunDestroyAnimation(false);
		break;
	case ST::Displacer:
		if (SourcePlayer != nullptr)
			SourcePlayer->Translocate(Position());
		RunDestroyAnimation(false);
		break;
	case ST::Boomerang:
	case ST::Bounce:
		/* From now on the hero can catch them */
		CollisionTypeTag(10);
		break;
	case ST::Laser:
		CollisionTypeTag(10);
		LifeSpan = AltY;
		m_elapsedLifeSpan = 0;
		IsCollidableFlag = true;
		Opacity(1);
		break;
	}
}

void ProjectileObj::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox,
                                      int collisionResponseType)
{
	IPhysicsObj *other = otherBox->PhysicsParent();

	/* ProjectileObj.cs line 289: the shout destroys the enemies' shots */
	if (Spell == ST::Shout && other != nullptr && other->IsSpellProjectile() && other->CollisionTypeTag() == 3)
	{
		ProjectileObj *shot = static_cast<ProjectileObj *>(other);
		if (shot->CanBeFusRohDahed) shot->RunDestroyAnimation(false);
		return;
	}

	/* Enemy projectiles die only when they really hurt the hero: the
	 * player calls OnPlayerHit (PlayerObj.cs line 2050); his sword and
	 * spells do not destroy them */
	if ((collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT
	     || collisionResponseType == Consts::COLLISIONRESPONSE_SECONDBOXHIT)
	    && other != nullptr && other->CollisionTypeTag() == 2)
		return;
	/* line 380: each crow only hits its target */
	if (Spell == ST::Nuke && Target != nullptr && other == (IPhysicsObj *) Target
	    && otherBox->Type() != Consts::TERRAIN_HITBOX)
		CollisionTypeTag(2);

	/* Terrain hits (ProjectileObj.cs line 294): only the spells with
	 * CollidesWithTerrain get a terrain box, so only they arrive here.
	 * The C# requires the other parent to be a TerrainObj: the hero and
	 * the enemies have terrain boxes of their own (the ground probe),
	 * and a shot must not die on the hero's one frame before its weapon
	 * box reaches his body (tag 1 = CollisionType_WALL, the port's
	 * TerrainObj; the furniture is 5, the hero 2, the enemies 3). */
	if (collisionResponseType == Consts::COLLISIONRESPONSE_TERRAIN)
	{
		if (other == nullptr || other->CollisionTypeTag() != 1)
			return;
		/* line 294: the one-way platforms only stop what says so */
		if (!CollidesWith1Ways && !(other->CollidesTop() && other->CollidesBottom() && other->CollidesLeft() && other->CollidesRight()))
			return;
		Rectangle a = thisBox->AbsRect(), b = otherBox->AbsRect();
		Vector2 mtd = CollisionMath::CalculateMTD(a, b);
		switch (Spell)
		{
		case ST::Bounce:
		{
			/* Reflect the heading off the side it hit (the normal is
			 * the MTD axis), ProjectileObj.cs line 306. */
			Audio::PlaySound("Spike_Bounce_01", "Spike_Bounce_02", "Spike_Bounce_03");
			Vector2 normal(mtd.X != 0 ? (mtd.X > 0 ? 1.0f : -1.0f) : 0.0f,
			               mtd.Y != 0 ? (mtd.Y > 0 ? 1.0f : -1.0f) : 0.0f);
			Vector2 v(cosf(Orientation), sinf(Orientation));
			float dot = v.X * normal.X + v.Y * normal.Y;
			Vector2 reflected(v.X - 2 * dot * normal.X, v.Y - 2 * dot * normal.Y);
			Orientation = atan2f(reflected.Y, reflected.X);
			X(X() + mtd.X);
			Y(Y() + mtd.Y);
			break;
		}
		case ST::TimeBomb:
			/* The weighted bomb lands and stops (ProjectileObj.cs
			 * line 324). */
			PhysicsObjContainer::CollisionResponse(thisBox, otherBox, collisionResponseType);
			if (mtd.Y <= 0 && mtd.X == 0)
			{
				AccelerationY(0);
				AccelerationX(0);
				IsWeightedFlag = false;
			}
			break;
		default:
			/* Everything else sticks to (or dies at) the wall. */
			if (DestroysWithTerrain)
				RunDestroyAnimation(false);
			else
			{
				PhysicsObjContainer::CollisionResponse(thisBox, otherBox, collisionResponseType);
				AccelerationY(0);
				AccelerationX(0);
				IsWeightedFlag = false;
			}
			break;
		}
	}
	(void) thisBox;
}

void ProjectileObj::Fly(Vector2 by, float delay, float duration, bool rising)
{
	m_script = rising ? RISE : FLY;
	m_scriptFrom = Position();
	m_scriptBy = by;
	m_scriptDelay = delay;
	m_scriptDuration = duration;
	LifeSpan = 15;
	if (rising)
	{
		Opacity(0);
		Rotation(0);   /* LockPosition */
	}
}

void ProjectileObj::Slam()
{
	/* PlayerObj.cs line 2714 */
	m_script = SLAM;
	m_scriptFrom = Vector2(X(), Y() - 20);
	Position(m_scriptFrom);
	Opacity(0);
}

void ProjectileObj::Grow()
{
	m_script = GROW;
	m_scriptBy = Scale();
	Scale(Vector2());
	Opacity(0);
	Rotation(0);
}

void ProjectileObj::Spear(float delay, float duration, bool sounds)
{
	m_script = SPEAR;
	m_scriptDelay = delay;
	m_scriptDuration = duration;
	m_scriptSounds = sounds;
	LifeSpan = 15;
	Rotation(0);
	StopAnimation();
	if (NumChildren() > 0) GetChildAt(0)->StopAnimation();
}

void ProjectileObj::UpdateScript(float elapsed)
{
	const float before = m_scriptTime;
	m_scriptTime += elapsed;
	auto at = [&](float when) { return before < when && m_scriptTime >= when; };
	const float away = Source != nullptr ? Source->DistanceToPlayer : 0;
	if (m_script == SPEAR)
	{
		GameObj *sprite = GetChildAt(0);
		if (at(m_scriptDelay))
		{
			sprite->PlayAnimation("Before", "End", false);
			if (m_scriptSounds)
				Audio::PlaySound3D(away, { "FinalBoss_St2_Lance_01", "FinalBoss_St2_Lance_02", "FinalBoss_St2_Lance_03", "FinalBoss_St2_Lance_04",
				                           "FinalBoss_St2_Lance_05", "FinalBoss_St2_Lance_06", "FinalBoss_St2_Lance_07", "FinalBoss_St2_Lance_08" });
		}
		if (at(m_scriptDelay + m_scriptDuration))
		{
			sprite->PlayAnimation("Retract", "RetractComplete", false);
			if (m_scriptSounds)
				Audio::PlaySound3D(away, { "FinalBoss_St2_Lance_Retract_01", "FinalBoss_St2_Lance_Retract_02", "FinalBoss_St2_Lance_Retract_03",
				                           "FinalBoss_St2_Lance_Retract_04", "FinalBoss_St2_Lance_Retract_05", "FinalBoss_St2_Lance_Retract_06" });
		}
		if (m_scriptTime >= m_scriptDelay + m_scriptDuration + 1) KillProjectile();
		return;
	}
	if (m_script == GROW)
	{
		const float t = fminf(m_scriptTime / 0.5f, 1), u = t - 1, grown = u * u * (2.70158f * u + 1.70158f) + 1;
		Scale(m_scriptBy * grown);
		Opacity(fminf(grown, 1));
		if (t >= 1) m_script = NO_SCRIPT;
		return;
	}
	if (m_script == SLAM)
	{
		const float t = fminf(m_scriptTime / 0.1f, 1);
		Y(m_scriptFrom.Y + 20 * t);
		Opacity(t);
		if (t >= 1) m_script = NO_SCRIPT;
		return;
	}
	if (m_script == RISE) Opacity(fminf(m_scriptTime / 0.25f, 1));
	else if (at(m_scriptDelay))
		Audio::PlaySound3D(away, { "FinalBoss_St2_SwordSummon_c_01", "FinalBoss_St2_SwordSummon_c_02", "FinalBoss_St2_SwordSummon_c_03", "FinalBoss_St2_SwordSummon_c_04",
		                           "FinalBoss_St2_SwordSummon_c_05", "FinalBoss_St2_SwordSummon_c_06", "FinalBoss_St2_SwordSummon_c_07", "FinalBoss_St2_SwordSummon_c_08" });
	const float t = (m_scriptTime - m_scriptDelay) / m_scriptDuration;
	if (t <= 0) return;
	Position(m_scriptFrom + m_scriptBy * (m_script == RISE ? t * t : t));
	if (t >= 1) KillProjectile();
}

void ProjectileObj::Update(GameTime *gameTime)
{
	/* ProjectileObj.cs line 108 (Update): the spell behaviours. */
	float elapsed = (float) gameTime->ElapsedGameTime;
	if (m_script != NO_SCRIPT) UpdateScript(elapsed);
	if (TerrainAfter > 0 && (TerrainAfter -= elapsed) <= 0) CollidesWithTerrainFlag = true;

	switch (Spell)
	{
	case ST::TimeBomb:
		/* Blinks faster and faster, then explodes. */
		if (BlinkTime >= AltX && AltX != 0)
		{
			BlinkTime = AltX / 1.5f;
			m_blinkTimer = 0.1f;
		}
		m_blinkTimer -= elapsed;
		if (NumChildren() > 0 && !IsDying)
			GetChildAt(0)->TextureColor(m_blinkTimer > 0 ? Color(255, 0, 0) : Color(255, 255, 255));
		if (AltX > 0)
		{
			AltX -= elapsed;
			if (AltX <= 0)
				ActivateEffect();
		}
		break;
	case ST::Nuke:
		if (AltY > 0)
		{
			AltY -= elapsed;
			if (AltY <= 0)
			{
				AltY = 0.05f;
				if (SourcePlayer != nullptr && SourcePlayer->LevelScreen() != nullptr)
					SourcePlayer->LevelScreen()->Effects().CrowSmokeEffect(Position());
			}
		}
		/* Each crow flies straight briefly, then homes on its target. */
		if (AltX <= 0)
		{
			if (Target != nullptr)
				TurnToFace(Target->Position(), TurnSpeed, elapsed);
		}
		else
			AltX -= elapsed;
		AccelerationX(0);
		AccelerationY(0);
		Heading(Vector2(cosf(Orientation), sinf(Orientation)));
		MoveByHeading(elapsed);
		/* The crow dies with its enemy. */
		if (Target == nullptr || Target->IsKilled)
			RunDestroyAnimation(false);
		/* line 165: the crow looks where it flies */
		{
			const float degrees = Orientation * 180.0f / (float) M_PI;
			Flip(HeadingX() > 0 ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
			float turn = HeadingX() > 0 ? degrees : degrees < 0 ? 180 + degrees : degrees - 180;
			Rotation(fmaxf(-90, fminf(90, turn)));
		}
		break;
	case ST::DamageShield:
		/* The leaves orbit their caster while the spell is active
		 * (ProjectileObj.cs line 189: the player while he casts, an
		 * enemy's fire shield - the horse, the last boss - around its
		 * Target for its whole life). */
		if ((SourcePlayer != nullptr && SourcePlayer->CastingDamageShield())
		    || (Source != nullptr && Target != nullptr))
		{
			AltX += m_speed * 60 * elapsed;
			float angle = AltX * (float) M_PI / 180.0f;
			float cx = SourcePlayer != nullptr ? SourcePlayer->X() : Target->X();
			float cy = SourcePlayer != nullptr ? SourcePlayer->Y() : Target->Y();
			Position(Vector2(cx + cosf(angle) * AltY, cy + sinf(angle) * AltY));
		}
		else
			RunDestroyAnimation(false);
		break;
	case ST::Bounce:
		AccelerationX(0);
		AccelerationY(0);
		Heading(Vector2(cosf(Orientation), sinf(Orientation)));
		MoveByHeading(elapsed);
		if (AltY > 0)
		{
			AltY -= elapsed;
			if (AltY <= 0)
				ActivateEffect();
		}
		break;
	case ST::Boomerang:
		/* Slows down, then comes back (AltX = 18 deceleration). */
		AccelerationX(AccelerationX() - AltX * 60 * elapsed);
		if (AltY > 0)
		{
			AltY -= elapsed;
			if (AltY <= 0)
				ActivateEffect();
		}
		break;
	case ST::Laser:
		/* The beam flashes in, then becomes a damage wall. */
		if (AltX > 0)
		{
			AltX -= elapsed;
			Opacity(0.9f - AltX);
			ScaleY(1 - AltX);
			if (AltX <= 0)
				ActivateEffect();
		}
		break;
	case ST::Shout:
		/* PlayerObj.cs line 3253: it swells to the whole room in 0.2 s */
		AltX += elapsed;
		Scale(Vector2(1 + 99 * fminf(AltX / 0.2f, 1), 1 + 49 * fminf(AltX / 0.2f, 1)));
		if (AltX >= 0.2f) KillProjectile();
		break;
	default:
		break;
	}

	/* ProjectileObj.cs line 232: homing on the hero */
	if (ChaseTarget && ChaseObj != nullptr)
	{
		TurnToFace(ChaseObj->Position(), TurnSpeed, elapsed);
		Heading(Vector2(cosf(Orientation), sinf(Orientation)));
		AccelerationX(0);
		AccelerationY(0);
		MoveByHeading(elapsed);
		Rotation(Orientation * 180.0f / (float) M_PI);
	}
	/* Line 246: following the arc, or spinning */
	if (FollowArc && !ChaseTarget && !IsDying)
		Rotation(atan2f(AccelerationY(), AccelerationX()) * 180.0f / (float) M_PI);
	else if (!ChaseTarget && RotationSpeed != 0)
		Rotation(Rotation() + RotationSpeed * 60 * elapsed);
	/* The rest flies by its acceleration, in the physics manager */

	if (LifeSpan > 0)
	{
		m_elapsedLifeSpan += elapsed;
		if (m_elapsedLifeSpan >= LifeSpan)
		{
			/* RunDestroyAnimation in the C#; the port hides it, the
			 * level screen frees it. */
			IsKilled = true;
			Visible(false);
			IsCollidableFlag = false;
		}
	}
	ObjContainer::Update(gameTime);
}

} // namespace RogueCastle
