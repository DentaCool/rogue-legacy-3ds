/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj.cs (subset). */
#include "EnemyObj.h"
#include "../../Cheats/Cheats.h"
#include "../../../Text/Loc.h"
#include "../../EVs/LevelEV.h"
#include "../../EVs/GameEV.h"
#include "../../Types/TraitType.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../../DS2DEngine/Consts.h"
#include "../Player/PlayerObj.h"
#include "../BreakableObj.h"
#include "../ItemDropObj.h"
#include "../../EVs/GameEV.h"
#include "../../Types/EnemyType.h"
#include "../../Types/SpecialItemType.h"
#include "../../Types/SpellType.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cmath>
#include <cstdio>
#include "../../../Audio/Audio.h"
#include <cstdlib>
#include "../../../debugflags.h"

namespace RogueCastle
{

using namespace DS2DEngine;

static float DistanceBetweenPts(Vector2 a, Vector2 b)
{
	float dx = a.X - b.X, dy = a.Y - b.Y;
	return sqrtf(dx * dx + dy * dy);
}

EnemyObj::EnemyObj(const std::string &spriteName, PlayerObj *target, EnemyDifficulty difficulty)
	: PhysicsObjContainer(spriteName)
{
	/* EnemyObj.cs line 163 (constructor). */
	CollisionTypeTag(3);   /* GameTypes.CollisionType_ENEMY */
	m_target = target;
	DifficultyType = difficulty;
	m_resetSpriteName = spriteName;
	PlayAnimation(true);
	IsWeightedFlag = true;
	IsCollidableFlag = true;
	OutlineWidth(2);
	Scale(Vector2(2, 2));   /* most enemies draw at scale ~2-2.5 (per-EV) */
}

void EnemyObj::InitializeBaseEV()
{
	/* EnemyObj.cs line 116. */
	Speed = 1;
	MaxHealth = 10;
	EngageRadius = 400;
	ProjectileRadius = 200;
	MeleeRadius = 50;
	KnockBack = Vector2(0, 0);
	Damage = 5;
	ProjectileScale = Vector2(1, 1);
	XPValue = 0;
	ProjectileDamage = 5;
	MinMoneyDropAmount = 1;
	MaxMoneyDropAmount = 1;
	MoneyDropChance = 0.50f;
	ForceDraw(true);
}

void EnemyObj::Initialize()
{
	/* EnemyObj.cs line 191. The stat-per-level gains apply when the castle
	 * carries room levels (TODO with the castle level scaling). */
	InitializeBaseEV();
	InitializeEV();
	m_internalLockFlip = LockFlip;
	m_internalFlip = Flip();
	m_internalAnimationDelay = AnimationDelay();
	StopLogic();
	for (LogicBlock *block : m_logicBlocks) block->ClearAllLogicSets();
	m_logicBlocks.clear();
	m_logicReady = false;
	m_initialDelayCounter = m_initialDelay;
	CurrentHealth = MaxHealth;
	m_resetPos = Position();
}

void EnemyObj::Update(GameTime *gameTime)
{
	/* EnemyObj.cs line 254 (Update). */
	float elapsedSeconds = (float) gameTime->ElapsedGameTime;

	if (Dying())
	{
		UpdateDeathScene(elapsedSeconds);
		return;
	}
	/* The damage blink (CharacterObj.cs line 77): the container's colour,
	 * which every part takes instead of its own while it is not white. */
	if (m_blinkCounter > 0)
	{
		m_blinkCounter -= elapsedSeconds;
		TextureColor(m_blinkColour);
	}
	else if (TextureColor() == m_blinkColour)
		TextureColor(Color(255, 255, 255));

	if (m_initialDelayCounter > 0)
	{
		m_initialDelayCounter -= elapsedSeconds;
		if (IsWeightedFlag) CheckGroundCollision();
		return;
	}

	if (m_invincibleCounter > 0)
		m_invincibleCounter -= elapsedSeconds;
	if (m_invincibleCounterProjectile > 0)
		m_invincibleCounterProjectile -= elapsedSeconds;

	/* Flying enemies: ease the acceleration back to zero. */
	if (!IsWeightedFlag && !IsInvincible())
	{
		if (AccelerationY() < 0)
			AccelerationY(AccelerationY() + 15.0f);
		else if (AccelerationY() > 0)
			AccelerationY(AccelerationY() - 15.0f);
		if (AccelerationX() < 0)
			AccelerationX(AccelerationX() + 15.0f);
		else if (AccelerationX() > 0)
			AccelerationX(AccelerationX() - 15.0f);
		if (AccelerationY() < 3.6f && AccelerationY() > -3.6f)
			AccelerationY(0);
		if (AccelerationX() < 3.6f && AccelerationX() > -3.6f)
			AccelerationX(0);
	}

	/* InitializeLogic, on the first thought: the level's gains are in */
	if (!m_logicReady && !IsKilled && m_target != nullptr && m_levelScreen != nullptr)
	{
		m_logicReady = true;
		m_hasLogic = InitializeLogic();
	}

	if (!IsKilled && !IsPaused && m_target != nullptr && m_target->CurrentHealth > 0)
	{
		DistanceToPlayer = DistanceBetweenPts(Position(), m_target->Position());
		if (DistanceToPlayer > EngageRadius)
			State = STATE_WANDER;
		else if (DistanceToPlayer < EngageRadius && DistanceToPlayer >= ProjectileRadius)
			State = STATE_ENGAGE;
		else if (DistanceToPlayer < ProjectileRadius && DistanceToPlayer >= MeleeRadius)
			State = STATE_PROJECTILE_ENGAGE;
		else
			State = STATE_MELEE_ENGAGE;

		/* Count down the cooldown timer. */
		if (m_cooldownTimer > 0 && (m_hasLogic ? m_currentActiveLB == m_cooldownLB : m_inCooldown))
			m_cooldownTimer -= elapsedSeconds;
		if (m_cooldownTimer <= 0 && m_runCooldown)
			m_runCooldown = m_inCooldown = false;

		/* Facing (EnemyObj.cs line 312). */
		if (LockFlip || (m_actionActive && ActionLocksFace())) {}
		else if (AlwaysFaceTarget)
		{
			if (X() > m_target->X())
				Flip(SpriteEffects::FlipHorizontally);
			else
				Flip(SpriteEffects::None);
		}
		else
		{
			if (Heading().X < 0)
				Flip(SpriteEffects::FlipHorizontally);
			else
				Flip(SpriteEffects::None);
		}

		/* Pick a new action when none is running and the cooldown is over. */
		if (!(m_hasLogic ? LogicActive() : m_actionActive) && !m_runCooldown)
		{
			switch (DifficultyType)
			{
			case BASIC: RunBasicLogic(); break;
			case ADVANCED: RunAdvancedLogic(); break;
			case EXPERT: RunExpertLogic(); break;
			case MINIBOSS: RunMinibossLogic(); break;
			}
			if (m_runCooldown && m_currentActiveLB != nullptr && m_currentActiveLB->ActiveLS() != nullptr
			    && m_currentActiveLB->ActiveLS()->Tag == LogicSetType_ATTACK)
				m_cooldownTimer = CooldownTime;
		}
		/* The cooldown block (EnemyObj.cs line 343) */
		if (m_hasLogic && !LogicActive() && m_runCooldown && m_cooldownTimer > 0
		    && m_cooldownLB != nullptr && !m_cooldownLB->IsActive())
		{
			m_currentActiveLB = m_cooldownLB;
			m_cooldownLB->RunLogicBlock(m_cooldownParams);
		}
		if (!m_hasLogic)
		{
			if (!m_actionActive && m_runCooldown && m_cooldownTimer > 0)
			{
				m_inCooldown = true;
				StartCooldownMove();
			}
			if (m_actionTimer > 0)
				m_actionTimer -= elapsedSeconds;
			if (m_actionActive && ActionComplete())
			{
				m_actionActive = false;
				m_actionPhase = 0;
				CurrentSpeed(0);
			}
		}

		/* Movement (EnemyObj.cs line 355). */
		if (IsWeightedFlag && !IsInvincible())
		{
			if (HeadingX() > 0)
				HeadingX(1);
			else if (HeadingX() < 0)
				HeadingX(-1);
			X(X() + HeadingX() * (CurrentSpeed() * elapsedSeconds));
		}
		else if (m_isTouchingGround || !IsWeightedFlag)
			Position(Position() + Heading() * (CurrentSpeed() * elapsedSeconds));

		/* Code to make sure enemies cannot exit the room. */
		if (m_levelScreen != nullptr && m_levelScreen->CurrentRoom() != nullptr)
		{
			Rectangle b = m_levelScreen->CurrentRoom()->Bounds();
			if (X() < b.Left())
				X((float) b.Left());
			else if (X() > b.Right())
				X((float) b.Right());
			if (Y() < b.Top())
				Y((float) b.Top());
			else if (Y() > b.Bottom())
				Y((float) b.Bottom());
		}

		if (m_currentActiveLB != nullptr)
			m_currentActiveLB->Update(elapsedSeconds);
		if (m_cooldownLB != nullptr && m_cooldownLB != m_currentActiveLB)
			m_cooldownLB->Update(elapsedSeconds);

		UpdateEnemy(gameTime);
	}

	if (IsWeightedFlag)
		CheckGroundCollision();

	if (CurrentHealth <= 0 && !IsKilled)
		Kill(true);
}

float EnemyObj::ParseTagToFloat(const std::string &key)
{
	/* EnemyObj.cs line 1140. No exceptions: a missing or malformed value
	 * returns 0 (the C# catches the float.Parse failure). */
	if (Tag.empty())
		return 0;
	size_t keyPos = Tag.find(key + ":");
	if (keyPos == std::string::npos)
		return 0;
	size_t firstIndex = keyPos + key.length() + 1;
	size_t comma = Tag.find(',', firstIndex);
	if (comma == std::string::npos)
		comma = Tag.length();
	return (float) atof(Tag.substr(firstIndex, comma - firstIndex).c_str());
}

void EnemyObj::StopLogic()
{
	if (m_currentActiveLB != nullptr && m_currentActiveLB->IsActive()) m_currentActiveLB->StopLogicBlock();
	if (m_cooldownLB != nullptr && m_cooldownLB->IsActive()) m_cooldownLB->StopLogicBlock();
}

void EnemyObj::CheckGroundCollision()
{
	/* EnemyObj.cs line 458. The count of the grounds nearby tells
	 * CollisionResponse when the enemy stands at the edge of one. */
	m_isTouchingGround = false;
	m_numTouchingGrounds = 0;
	if (m_attachedTerrain == nullptr || AccelerationY() < 0)
		return;
	Rectangle feet = TerrainBounds();
	feet.Height += 10;
	Rectangle near = feet;
	near.X -= 30;
	near.Width += 60;
	for (const IPhysicsObj *terrain : *m_attachedTerrain)
	{
		const Rectangle ground = terrain->TerrainBounds();   /* first: nearly all of them are elsewhere */
		if (!near.Intersects(ground)) continue;
		const int tag = terrain->CollisionTypeTag();
		if (!terrain->Visible() || !terrain->IsCollidable() || !terrain->CollidesTop() || (tag != 1 && tag != 10 && tag != 6 && tag != 4))
			continue;
		m_numTouchingGrounds++;
		if (feet.Intersects(ground) && CollisionMath::CalculateMTD(feet, ground).Y < 0)
			m_isTouchingGround = true;
	}
	/* The 45 degree ramps, like PlayerObj::CheckGroundCollision */
	if (m_levelScreen == nullptr || m_levelScreen->CurrentRoom() == nullptr) return;
	const Rectangle tb = TerrainBounds();
	for (const Slope &slope : m_levelScreen->CurrentRoom()->SlopeList())
	{
		const float k = 0.70710678f, x0 = slope.x - slope.height * k, x1 = slope.x + slope.width * k;
		if (tb.Right() < x0 || tb.X > x1) continue;
		const float x = fmaxf(x0, fminf(x1, fmaxf((float) tb.X, fminf((float) tb.Right(), slope.x))));
		const float surface = slope.y + fabsf(x - slope.x), y = (float) tb.Bottom();
		if (y < surface - 14 || y > surface + 40) continue;
		Y(Y() + surface - y);
		AccelerationY(0);
		m_numTouchingGrounds++;
		m_isTouchingGround = true;
	}
}

void EnemyObj::HitSound()
{
	/* The HitEnemy overrides' own cries, over the common one */
	switch (Type)
	{
	case EnemyType::BallAndChain:
	case EnemyType::Knight:
	case EnemyType::ShieldKnight:
	case EnemyType::SwordKnight: Sound({ "Knight_Hit01", "Knight_Hit02", "Knight_Hit03" }); break;
	case EnemyType::Chicken: Sound({ "Chicken_Cluck_01", "Chicken_Cluck_02", "Chicken_Cluck_03" }); break;
	case EnemyType::Eyeball: Sound({ "EyeballSquish1", "EyeballSquish2", "EyeballSquish3" }); break;
	case EnemyType::Horse: Sound({ "Enemy_Horse_Hit_01", "Enemy_Horse_Hit_02", "Enemy_Horse_Hit_03" }); break;
	case EnemyType::Wolf: Sound({ "Wolf_Hit_01", "Wolf_Hit_02", "Wolf_Hit_03" }); break;
	case EnemyType::Zombie: Sound({ "Zombie_Hit" }); break;
	case EnemyType::Fairy:
	case EnemyType::Skeleton:
	case EnemyType::SkeletonArcher: Sound({ "SkeletonAttack1" }); break;
	case EnemyType::LastBoss:
		if (SpriteName().compare(0, 6, "Player") == 0)   /* the first form */
			Sound({ "FinalBoss_St1_Dmg_01", "FinalBoss_St1_Dmg_02", "FinalBoss_St1_Dmg_03", "FinalBoss_St1_Dmg_04" });
		else
		{
			Sound({ "FinalBoss_St2_Hit_01", "FinalBoss_St2_Hit_03", "FinalBoss_St2_Hit_04" });
			Sound({ "FinalBoss_St2_DmgVox_01", "FinalBoss_St2_DmgVox_02", "FinalBoss_St2_DmgVox_03", "FinalBoss_St2_DmgVox_04",
			        "FinalBoss_St2_DmgVox_05", "FinalBoss_St2_DmgVox_06", "FinalBoss_St2_DmgVox_07", "FinalBoss_St2_DmgVox_08", "FinalBoss_St2_DmgVox_09" });
		}
		break;
	default: break;
	}
	Sound({ "EnemyHit1", "EnemyHit2", "EnemyHit3", "EnemyHit4", "EnemyHit5", "EnemyHit6" });
}

void EnemyObj::FaceTarget()
{
	Flip(X() > m_target->X() ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
}

void EnemyObj::Blink(Color colour, float blinkTime)
{
	m_blinkColour = colour;
	m_blinkCounter = blinkTime;
}

void EnemyObj::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	/* EnemyObj.cs line 808. */
	if (m_target == nullptr || m_target->CurrentHealth <= 0 || Dying())
		return;

	damage *= Cheats::DamageMultiplier;
	Blink(Color(255, 0, 0), 0.1f);
	if (m_levelScreen != nullptr)
		m_levelScreen->Effects().DisplayEnemyImpactEffect(collisionPt);
	CurrentHealth -= damage;
	/* TextManager.DisplayNumberText (EnemyObj.cs line 823): the damage in red */
	if (m_levelScreen != nullptr && damage > 0)
	{
		char text[16];
		snprintf(text, sizeof(text), "%d", damage);
		m_levelScreen->AddPopup(text, X(), (float) Bounds().Top(), 0xFFFF0000u);
	}

	/* EnemyObj.cs line 819: the spellsword's blade gives mana */
	const uint8_t heroClass = m_target->Stats() != nullptr ? m_target->Stats()->hero.classType : 0;
	if (isPlayer && (heroClass == ClassType::SpellSword || heroClass == ClassType::SpellSword2))
	{
		const int mana = (int) (damage * GameEV::SPELLSWORD_ATTACK_MANA_CONVERSION);
		m_target->CurrentMana = fminf(m_target->CurrentMana + mana, m_target->MaxMana());
		if (m_levelScreen != nullptr)
			m_levelScreen->AddPopup(std::to_string(mana) + " " + Text::Loc::Get("LOC_ID_SKILL_SCREEN_15"), m_target->X(), (float) m_target->Bounds().Top() - 30, 0xFF4169E1u);
	}

	if (isPlayer)
	{
		m_target->NumSequentialAttacks++;
		/* Upwards air bounce: only one object bounces the player. */
		if (m_target->IsAirAttacking)
		{
			m_target->IsAirAttacking = false;
			m_target->NumAirBounces++;
			m_target->AccelerationY(-m_target->AirAttackKnockBack);
		}
	}

	const Lineage::Heir *hero = m_target->Stats() != nullptr ? &m_target->Stats()->hero : nullptr;
	if (CanBeKnockedBack && !IsPaused && (hero == nullptr || !hero->HasTrait(TraitType::Hypogonadism)))
	{
		CurrentSpeed(0);
		float knockbackMod = hero != nullptr && hero->HasTrait(TraitType::Hypergonadism) ? GameEV::TRAIT_HYPERGONADISM : 1;
		if (KnockBack == Vector2(0, 0))
		{
			if (X() < m_target->X())
				AccelerationX(-m_target->CurrentEnemyKnockBack().X * knockbackMod);
			else
				AccelerationX(m_target->CurrentEnemyKnockBack().X * knockbackMod);
			AccelerationY(-m_target->CurrentEnemyKnockBack().Y * knockbackMod);
		}
		else
		{
			if (X() < m_target->X())
				AccelerationX(-KnockBack.X * knockbackMod);
			else
				AccelerationX(KnockBack.X * knockbackMod);
			AccelerationY(-KnockBack.Y * knockbackMod);
		}
	}
}

bool EnemyObj::HasDeathScene() const
{
	if (Demented || m_levelScreen == nullptr || m_levelScreen->CurrentRoom() == nullptr || m_target == nullptr || m_target->CurrentHealth <= 0) return false;
	if (Type == EnemyType::LastBoss) return true;
	if (DifficultyType != MINIBOSS) return false;
	if (Type == EnemyType::Eyeball || Type == EnemyType::Fairy || Type == EnemyType::Fireball) return true;
	if (Type != EnemyType::Blob) return false;
	/* BlobBossRoom.NumActiveBlobs == 1: only the last one */
	for (const EnemyObj *e : m_levelScreen->CurrentRoom()->EnemyList())
		if (e != this && e->Type == EnemyType::Blob && !e->IsKilled) return false;
	return true;
}

void EnemyObj::StartDeathScene()
{
	StopLogic();
	m_dyingStep = 1;
	m_dyingTime = m_shakeTimer = 0;
	m_explosions = 0;
	m_blinkCounter = 0;
	TextureColor(Color(255, 255, 255));
	CurrentSpeed(0);
	Acceleration(Vector2(0, 0));
	DisableAllWeightFlag = Type != EnemyType::LastBoss;
	m_levelScreen->StopTimeStop();
	m_levelScreen->DestroyAllProjectiles();
	m_levelScreen->FreezeForBossDeath();
	if (Type == EnemyType::Fairy || Type == EnemyType::Fireball) Audio::PlaySound("PressStart");
	Audio::PlaySound("Boss_Flash");
	Audio::PlaySound(Type == EnemyType::Fairy ? "Boss_Flameskull_Freeze" : Type == EnemyType::Fireball ? "Boss_Fireball_Freeze" : "Boss_Eyeball_Freeze");
	if (Type == EnemyType::LastBoss)
	{
		ChangeSprite("EnemyLastBossDeath_Character");
		PlayAnimation(false);
		Flip(m_target->X() < X() ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
	}
}

void EnemyObj::DropBossGold(int coins, int bags, int diamonds, float duration)
{
	if (m_levelScreen->CurrentRoom()->Name() == "ChallengeBoss") return;   /* IsNeo */
	std::vector<int> gold(coins, ItemDropType::Coin);
	gold.insert(gold.end(), bags, ItemDropType::MoneyBag);
	gold.insert(gold.end(), diamonds, ItemDropType::Diamond);
	for (size_t i = gold.size() - 1; i > 0; i--) std::swap(gold[i], gold[rand() % (i + 1)]);
	for (size_t i = 0; i < gold.size(); i++)
	{
		const float amount = gold[i] == ItemDropType::Coin ? ItemDropType::CoinAmount
			: gold[i] == ItemDropType::MoneyBag ? ItemDropType::MoneyBagAmount : ItemDropType::DiamondAmount;
		if (duration > 0) m_levelScreen->DropItemDelayed(Position(), gold[i], amount, i * duration / gold.size());
		else m_levelScreen->DropItemWide(Position(), gold[i], amount);
	}
}

void EnemyObj::UpdateDeathScene(float elapsedSeconds)
{
	/* The level stood still for the first second: this is Part2 on */
	m_target->ForceInvincible = true;
	auto finish = [this]
	{
		m_dyingStep = 4;
		/* the hero stays invincible until he leaves the room (BossRoom) */
		m_levelScreen->ReleaseCamera();
		EnemyObj::Kill(true);
	};
	if (m_dyingStep == 1)
	{
		m_dyingStep = 2;
		m_target->CurrentSpeed(0);
		/* the summons and the other blobs go with it */
		if (Type == EnemyType::Fairy || Type == EnemyType::Blob)
		{
			const std::vector<EnemyObj *> &list = m_levelScreen->CurrentRoom()->EnemyList();
			for (size_t i = 0; i < list.size(); i++)
				if (list[i] != this && !list[i]->IsKilled && !list[i]->NonKillable) list[i]->Kill(true);
		}
		switch (Type)
		{
		case EnemyType::Eyeball:
		{
			ChangeSprite("EnemyEyeballBossFire_Character");
			PlayAnimation(true);
			Audio::PlaySound("Boss_Eyeball_Death_Loop");
			const Rectangle room = m_levelScreen->CurrentRoom()->Bounds();
			m_levelScreen->FocusCamera(Vector2(room.X + room.Width / 2.0f, room.Y + room.Height / 2.0f));
			DropBossGold(30, 7, 1, 2.5f);
			break;
		}
		case EnemyType::Fairy:
			ChangeSprite("EnemyFairyGhostBossShoot_Character");
			PlayAnimation(true);
			Audio::PlaySound("Boss_Flameskull_Death_Loop");
			m_levelScreen->FocusCamera(Position());
			DropBossGold(30, 12, 2, 2.5f);
			break;
		case EnemyType::Fireball:
			ChangeSprite("EnemyGhostBossIdle_Character");
			PlayAnimation(true);
			m_levelScreen->FocusCamera(Position());
			DropBossGold(30, 17, 4, 2.5f);
			break;
		case EnemyType::Blob:
			Audio::PlaySound("Boss_Blob_Death");
			DropBossGold(40, 11, 5, 0);
			finish();
			return;
		default:
			Audio::PlaySound("FinalBoss_St2_WeatherChange_a");
			break;
		}
	}
	m_dyingTime += elapsedSeconds;
	if (Type == EnemyType::LastBoss)
	{
		/* he stays on his knees; the last talk follows (BossRoom) */
		if (m_dyingTime >= 1 && m_dyingTime - elapsedSeconds < 1) m_levelScreen->RevealMorning();   /* Part2 */
		if (m_dyingTime < 5) return;
		finish();
		Visible(true);
		return;
	}
	if (m_dyingStep == 2)
	{
		m_shakeTimer += elapsedSeconds;
		if (m_shakeTimer >= 0.03f)
		{
			m_shakeTimer = 0;
			X(X() + (m_shookLeft ? 5 : -5));
			m_shookLeft = !m_shookLeft;
		}
		/* Around the middle: the port's Bounds ignore the rotation of the
		 * parts, so the skull's are far beside it */
		const Rectangle b = Bounds();
		if (m_explosions < 40 && m_dyingTime >= m_explosions * 0.1f && b.Width > 0 && b.Height > 0)
		{
			m_explosions++;
			Audio::PlaySound("Boss_Explo_01", "Boss_Explo_02", "Boss_Explo_03");
			m_levelScreen->Effects().DisplayExplosionEffect(Vector2(X() + rand() % b.Width - b.Width / 2, Y() + rand() % b.Height - b.Height / 2));
		}
		if (m_dyingTime < 4) return;
		if (Type == EnemyType::Eyeball)
		{
			Audio::PlaySound("Boss_Eyeball_Death");
			GoToFrame(1);
			StopAnimation();
			m_dyingStep = 3;
			m_dyingScale = Vector2(ScaleX(), ScaleY());
			return;
		}
		if (Type == EnemyType::Fairy)
		{
			Audio::PlaySound("Boss_Flameskull_Death");
			m_levelScreen->RunWhiteSlash2();
			m_levelScreen->LeaveCorpse(this);
		}
		else
		{
			Audio::PlaySound("Boss_Fireball_Death");
			m_levelScreen->Effects().DestroyFireballBoss(Position());
		}
		finish();
		return;
	}
	/* The eye: three turns while it shrinks to a tenth, 2 s */
	const float t = fminf((m_dyingTime - 4) / 2, 1), k = t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);
	Rotation(-1080 * t);
	Scale(Vector2(m_dyingScale.X + (0.1f - m_dyingScale.X) * k, m_dyingScale.Y + (0.1f - m_dyingScale.Y) * k));
	if (t < 1) return;
	Audio::PlaySound("Boss_Explo_01", "Boss_Explo_02", "Boss_Explo_03");
	finish();
}

void EnemyObj::Kill(bool giveXP)
{
	/* EnemyObj.cs line 881. TODO C++: XP, gold and item drops
	 * (ItemDropManager), the death animation, KillEnemy on the level. */
	(void) giveXP;
	if (IsKilled || (Dying() && m_dyingStep < 4))
		return;
	if (m_dyingStep == 0 && HasDeathScene())
	{
		StartDeathScene();
		return;
	}
	/* EnemyObj.cs line 884: the hero's kill rewards */
	if (giveXP && m_target != nullptr)
		m_target->OnEnemyKilled(Level, GivesLichHealth);
	/* EnemyObj.cs line 896: the GoldPerKill special item drops two
	 * coins per kill. */
	if (giveXP && m_target != nullptr && m_target->Stats() != nullptr
	    && m_target->Stats()->SpecialItem == SpecialItemType::GoldPerKill
	    && m_levelScreen != nullptr)
	{
		m_levelScreen->DropItem(Position(), ItemDropType::Coin,
		                        ItemDropType::CoinAmount);
		m_levelScreen->DropItem(Position(), ItemDropType::Coin,
		                        ItemDropType::CoinAmount);
		if (rl_trace())
			fprintf(stderr, "goldperkill: 2 coins at %.0f,%.0f\n",
			        X(), Y());
	}
	if (m_levelScreen != nullptr)
	{
		ImpactEffectPool &effects = m_levelScreen->Effects();
		if (Type != EnemyType::LastBoss) effects.DisplayDeathEffect(Position());   /* line 954 */
	}
	StopLogic();
	IsKilled = true;
	AccelerationX(0);
	AccelerationY(0);
	CurrentSpeed(0);
	IsWeightedFlag = false;
	Visible(false);
	IsCollidableFlag = false;
	StopAnimation();
	/* EnemiesKilledInRun: the death screen's parade lists them
	 * (GameOverScreen.cs PassInData/300). */
	if (m_levelScreen != nullptr)
		m_levelScreen->RecordKill((uint8_t) Type, (int) DifficultyType);
	/* EnemyObj.cs line 906. */
	Audio::PlaySound("Enemy_Death");
	if (Type == EnemyType::Horse) Audio::PlaySound("Enemy_Horse_Dead");

	/* EnemyObj.cs lines 908-960: the item and money drops. */
	if (DropsItem && m_levelScreen != nullptr)
	{
		if (Type == (int) EnemyType::Chicken)
			m_levelScreen->DropItem(Position(), ItemDropType::Health,
			                        GameEV::ITEM_HEALTHDROP_AMOUNT);
		else if (rand() % 100 + 1 <= GameEV::ENEMY_ITEMDROP_CHANCE)
		{
			if (rand() % 2 == 0)
				m_levelScreen->DropItem(Position(), ItemDropType::Health,
				                        GameEV::ITEM_HEALTHDROP_AMOUNT);
			else
				m_levelScreen->DropItem(Position(), ItemDropType::Mana,
				                        GameEV::ITEM_MANADROP_AMOUNT);
		}

		/* EnemyObj.cs line 922: goldAmount, then broken down into the
		 * biggest drops first (big diamonds, diamonds, bags, coins). */
		float roll = (float) rand() / (float) RAND_MAX;
		if (roll <= MoneyDropChance)
		{
			int goldAmount = (rand() % (MaxMoneyDropAmount - MinMoneyDropAmount + 1)
			                  + MinMoneyDropAmount) * 10
			                 + (int) ((((float) rand() / (float) RAND_MAX
			                            * (MaxMoneyGainPerLevel - MinMoneyGainPerLevel)
			                            + MinMoneyGainPerLevel) * Level) * 10);

			int numBigDiamonds = goldAmount / ItemDropType::BigDiamondAmount;
			goldAmount -= numBigDiamonds * ItemDropType::BigDiamondAmount;

			int numDiamonds = goldAmount / ItemDropType::DiamondAmount;
			goldAmount -= numDiamonds * ItemDropType::DiamondAmount;

			int numMoneyBags = goldAmount / ItemDropType::MoneyBagAmount;
			goldAmount -= numMoneyBags * ItemDropType::MoneyBagAmount;

			int numCoins = goldAmount / ItemDropType::CoinAmount;

			for (int i = 0; i < numBigDiamonds; i++)
				m_levelScreen->DropItem(Position(), ItemDropType::BigDiamond,
				                        ItemDropType::BigDiamondAmount);
			for (int i = 0; i < numDiamonds; i++)
				m_levelScreen->DropItem(Position(), ItemDropType::Diamond,
				                        ItemDropType::DiamondAmount);
			for (int i = 0; i < numMoneyBags; i++)
				m_levelScreen->DropItem(Position(), ItemDropType::MoneyBag,
				                        ItemDropType::MoneyBagAmount);
			for (int i = 0; i < numCoins; i++)
				m_levelScreen->DropItem(Position(), ItemDropType::Coin,
				                        ItemDropType::CoinAmount);
		}
	}
}

void EnemyObj::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* EnemyObj.cs line 651. */
	if (collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT)
	{
		IPhysicsObj *otherParent = otherBox->PhysicsParent();
		/* The player (sword) and the player's spell projectiles both
		 * carry tag 2; the spell explosions tag 10 (GLOBAL_DAMAGE_WALL).
		 * EnemyObj.cs line 655. */
		if (otherParent != nullptr
		    && (otherParent->CollisionTypeTag() == 2 || otherParent->CollisionTypeTag() == 10))
		{
			/* EnemyObj.cs line 660: a hallucination only shows a "?" */
			if (Demented)
			{
				if (m_invincibleCounter <= 0 && m_invincibleCounterProjectile <= 0 && m_levelScreen != nullptr)
					m_levelScreen->Effects().DisplayQuestionMark(Vector2(X(), (float) Bounds().Top()));
				m_invincibleCounter = m_invincibleCounterProjectile = InvincibilityTime;
				return;
			}
			bool isProjectile = otherParent->IsSpellProjectile();
			float invincible = isProjectile ? m_invincibleCounterProjectile
			                                : m_invincibleCounter;
			if (invincible <= 0 || (isProjectile && otherParent->IgnoreInvincibleCounter()))
			{
				Vector2 impact = ImpactEffectPool::ImpactPoint(thisBox->AbsRect(), otherBox->AbsRect());
				if (isProjectile && otherParent->ProjectileSpell() == SpellType::Shout)
				{
					/* The Barbarian shout: knockback only (EnemyObj.cs
					 * line 707), with the shout's knockback mod. */
					if (CanBeKnockedBack && !IsPaused && m_target != nullptr)
					{
						CurrentSpeed(0);
						float mod = GameEV::BARBARIAN_SHOUT_KNOCKBACK_MOD;
						Vector2 kb = KnockBack != Vector2(0, 0)
						                 ? KnockBack : m_target->CurrentEnemyKnockBack();
						if (X() < m_target->X())
							AccelerationX(-kb.X * mod);
						else
							AccelerationX(kb.X * mod);
						AccelerationY(-kb.Y * mod);
					}
				}
				else
				{
					/* EnemyObj.cs line 815. */
					HitSound();
					int damage = otherParent->DealsDamage();
					/* EnemyObj.cs line 675: the hero's sword may crit */
					bool byHero = !isProjectile && m_target != nullptr && otherParent == (IPhysicsObj *) m_target;
					if (byHero && !NonKillable && (float) rand() / RAND_MAX <= m_target->TotalCritChance())
					{
						damage = (int) (damage * m_target->TotalCriticalDamage());
						if (m_levelScreen != nullptr)
							m_levelScreen->Effects().DisplayCriticalText(Vector2(X(), (float) Bounds().Top()));
					}
					if (isProjectile)
						m_invincibleCounterProjectile = InvincibilityTime;
					else
						m_invincibleCounter = InvincibilityTime;
					HitEnemy(damage, impact, byHero);   /* spells are not sword hits */
					if (!NonKillable) otherParent->OnEnemyHit();
				}
			}
		}
		/* Enemy weapons do nothing to other enemies. */
		return;
	}

	if (collisionResponseType == Consts::COLLISIONRESPONSE_TERRAIN)
	{
		/* EnemyObj.cs line 744: walking into a wall stops the enemy */
		/* line 740: only real walls, not the furniture nor the hero */
		IPhysicsObj *other = otherBox->PhysicsParent();
		const int tag = other != nullptr ? other->CollisionTypeTag() : 0;
		if ((tag != 1 && tag != 6 && tag != 10) || CollisionTypeTag() == 4)
			return;
		const Vector2 mtd = CollisionMath::CalculateMTD(thisBox->AbsRect(), otherBox->AbsRect());
		if (CurrentSpeed() != 0)
		{
			if (fabsf(mtd.X) > 10 && ((mtd.X > 0 && other->CollidesRight()) || (mtd.X < 0 && other->CollidesLeft())))
				CurrentSpeed(0);
		}
		/* line 750: at the edge of its ground, when it must not fall */
		const Rectangle b = Bounds(), ground = other->TerrainBounds();
		if (m_numTouchingGrounds <= 1 && CurrentSpeed() != 0 && mtd.Y < 0 && !CanFallOffLedges)
		{
			if (b.Left() < ground.Left() && HeadingX() < 0)
			{
				X((float) ground.Left() + (AbsX() - b.Left()));
				CurrentSpeed(0);
			}
			else if (b.Right() > ground.Right() && HeadingX() > 0)
			{
				X((float) ground.Right() - (b.Right() - AbsX()));
				CurrentSpeed(0);
			}
			m_isTouchingGround = true;
		}
		/* a knockback ends on the ground */
		if (AccelerationX() != 0 && m_isTouchingGround)
			AccelerationX(0);
		/* line 780: not at a corner; not up onto a one-way when already
		 * standing; not onto the top of a tunnel */
		if (fabsf(mtd.X) < 10 && mtd.X != 0 && fabsf(mtd.Y) < 10 && mtd.Y != 0)
			return;
		if (m_isTouchingGround && other->CollidesTop() && !other->CollidesBottom()
		    && other->TerrainBounds().Top() < TerrainBounds().Bottom() - 30)
			return;
		if (other->CollidesTop() && other->CollidesBottom() && !other->CollidesLeft() && !other->CollidesRight())
			return;
		PhysicsObjContainer::CollisionResponse(thisBox, otherBox, collisionResponseType);
	}
}

void EnemyObj::WizardCollision(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* EnemyObj_FireWizard.cs line 512 */
	IPhysicsObj *other = otherBox->PhysicsParent();
	const bool hero = other != nullptr && other == (IPhysicsObj *) m_target;
	if (hero) CurrentSpeed(0);
	if (collisionResponseType != Consts::COLLISIONRESPONSE_TERRAIN)
		EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
	else if (!hero && other != nullptr && other->CollidesTop() && other->CollidesBottom() && other->CollidesLeft() && other->CollidesRight())
		Position(Position() + CollisionMath::CalculateMTD(thisBox->AbsRect(), otherBox->AbsRect()));
}

bool EnemyObj::OfDeadBoss() const
{
	return (DifficultyType == MINIBOSS || Type == EnemyType::LastBoss) && CurrentHealth <= 0;
}

const std::string *EnemyObj::KillerName(bool &boss) const
{
	boss = DifficultyType == MINIBOSS || Type == EnemyType::LastBoss;
	return &Name;
}

void EnemyObj::ResetState()
{
	/* EnemyObj.cs line 1113: the state to reset the enemy to when
	 * transitioning rooms. */
	StopLogic();
	Position(m_resetPos);
	Acceleration(Vector2(0, 0));
	CurrentSpeed(0);
	Heading(Vector2(0, 0));
	/* The dead stay dead (EnemyObj.cs: ResetState never clears IsKilled) */
	if (IsKilled)
		return;
	CurrentHealth = MaxHealth;
	m_initialDelayCounter = m_initialDelay;
	m_blinkCounter = 0;
	TextureColor(Color(255, 255, 255));
	m_invincibleCounter = 0;
	m_invincibleCounterProjectile = 0;
	State = STATE_WANDER;
	m_actionActive = false;
	m_actionTimer = 0;
	if (Type != EnemyType::Portrait) ChangeSprite(m_resetSpriteName);   /* the portraits keep their picture */
	if (PlayAnimationOnRestart) PlayAnimation(true);
	LockFlip = m_internalLockFlip;
	Flip(m_internalFlip);
	ObjContainer::AnimationDelay(m_internalAnimationDelay);
	UnpauseEnemy();
	/* The sets are built again when it thinks again */
	for (LogicBlock *block : m_logicBlocks) block->ClearAllLogicSets();
	m_logicBlocks.clear();
	m_currentActiveLB = m_cooldownLB = nullptr;
	m_logicReady = false;
}

void EnemyObj::ApplyLevel(int level, bool bossRoom)
{
	Level = level < 1 && !bossRoom ? 1 : level;
	int difficulty = Level / LevelEV::ENEMY_LEVEL_DIFFICULTY_MOD;
	if (difficulty > EXPERT) difficulty = EXPERT;
	if (Procedural)
	{
		if (DifficultyType == EXPERT)
			Level += LevelEV::ENEMY_EXPERT_LEVEL_MOD;
		if ((int) DifficultyType < difficulty)
		{
			DifficultyType = (EnemyDifficulty) difficulty;   /* SetDifficulty */
			Initialize();
		}
	}
	else if (DifficultyType == MINIBOSS)
		Level += LevelEV::ENEMY_MINIBOSS_LEVEL_MOD;

	ApplyLevelGains(Level);
}

void EnemyObj::ApplyLevelGains(int level)
{
	Level = level;
	/* StatLevelHPMod 0.16, StatLevelDMGMod 0.091, StatLevelXPMod 0.025 */
	int hpGain = (int) (MaxHealth * 0.160f), dmgGain = (int) (Damage * 0.0910f), xpGain = (int) (XPValue * 0.025f);
	bool projectileIsDamage = ProjectileDamage == Damage;
	MaxHealth += hpGain * (Level - 1);
	Damage += dmgGain * (Level - 1);
	XPValue += xpGain * (Level - 1);
	if (projectileIsDamage) ProjectileDamage = Damage;   /* ProjectileDamage = Damage in the EVs */
	CurrentHealth = MaxHealth;
}

} // namespace RogueCastle
