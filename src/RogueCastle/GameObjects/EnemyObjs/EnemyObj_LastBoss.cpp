/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_LastBoss.cs. */
#include "EnemyObj_LastBoss.h"
#include "../../../Audio/Audio.h"
#include "../../EVs/EnemyEV.h"
#include "../../Types/EnemyType.h"
#include "../../Types/PlayerPart.h"
#include "../ItemDropObj.h"
#include "../../../DS2DEngine/Consts.h"
#include "../../../DS2DEngine/CollisionMath.h"
#include "../../EVs/GameEV.h"
#include "../../EVs/LevelEV.h"
#include "../ProjectileObj.h"
#include "../Player/PlayerObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cmath>
#include <cstdlib>

namespace RogueCastle
{

using namespace DS2DEngine;

static float RandRange(float a, float b)
{
	return a + (b - a) * ((float) rand() / (float) RAND_MAX);
}

EnemyObj_LastBoss::EnemyObj_LastBoss(PlayerObj *target, EnemyDifficulty difficulty)
	: EnemyObj("PlayerIdle_Character", target, difficulty)
{
	/* EnemyObj_LastBoss.cs line 1779: Johannes is the player, grey. */
	Type = EnemyType::LastBoss;
	for (int i = 0; i < NumChildren(); i++)
		GetChildAt(i)->TextureColor(Color(100, 100, 100));
	DressAsJohannes();
}

void EnemyObj_LastBoss::DressAsJohannes()
{
	/* EnemyObj_LastBoss.cs line 1788: the intro helm, and none of the parts
	 * the hero may lack */
	for (int part : {PlayerPart::Boobs, PlayerPart::Extra, PlayerPart::Light,
	                 PlayerPart::Glasses, PlayerPart::Bowtie, PlayerPart::Wings})
		if (part < NumChildren())
			GetChildAt(part)->Visible(false);
	if (PlayerPart::Head >= NumChildren())
		return;
	std::string head = GetChildAt(PlayerPart::Head)->SpriteName();
	size_t end = head.find('_');
	if (end == std::string::npos || end == 0)
		return;
	head.replace(end - 1, 1, std::to_string(PlayerPart::IntroHelm));
	GetChildAt(PlayerPart::Head)->ChangeSprite(head);
}

void EnemyObj_LastBoss::ChangeSprite(const std::string &spriteName)
{
	EnemyObj::ChangeSprite(spriteName);
	if (!m_inSecondForm)
		DressAsJohannes();
}

void EnemyObj_LastBoss::InitializeEV()
{
	/* The first form uses the basic stats; the second form the advanced
	 * ones (EnemyObj_LastBoss.cs line 60). */
	MaxHealth = EnemyEV::LastBoss_Basic_MaxHealth;
	Damage = EnemyEV::LastBoss_Basic_Damage;
	XPValue = EnemyEV::LastBoss_Basic_XPValue;
	Speed = EnemyEV::LastBoss_Basic_Speed;
	JumpHeight = EnemyEV::LastBoss_Basic_Jump;
	CooldownTime = EnemyEV::LastBoss_Basic_Cooldown;
	TurnSpeed = EnemyEV::LastBoss_Basic_TurnSpeed;
	ProjectileSpeed = EnemyEV::LastBoss_Basic_ProjectileSpeed;
	AnimationDelay(1 / EnemyEV::LastBoss_Basic_AnimationDelay);
	AlwaysFaceTarget = EnemyEV::LastBoss_Basic_AlwaysFaceTarget;
	CanFallOffLedges = EnemyEV::LastBoss_Basic_CanFallOffLedges;
	CanBeKnockedBack = EnemyEV::LastBoss_Basic_CanBeKnockedBack;
	IsWeightedFlag = EnemyEV::LastBoss_Basic_IsWeighted;
	Scale(Vector2(EnemyEV::LastBoss_Basic_Scale.X, EnemyEV::LastBoss_Basic_Scale.Y));
	ProjectileScale = Vector2(EnemyEV::LastBoss_Basic_ProjectileScale.X, EnemyEV::LastBoss_Basic_ProjectileScale.Y);
	MeleeRadius = EnemyEV::LastBoss_Basic_MeleeRadius;
	ProjectileRadius = EnemyEV::LastBoss_Basic_ProjectileRadius;
	EngageRadius = EnemyEV::LastBoss_Basic_EngageRadius;
	ProjectileDamage = Damage;
	KnockBack = Vector2(EnemyEV::LastBoss_Basic_KnockBack.X, EnemyEV::LastBoss_Basic_KnockBack.Y);
	Name = EnemyEV::LastBoss_Basic_Name;
	MinMoneyDropAmount = EnemyEV::LastBoss_Basic_MinDropAmount;
	MaxMoneyDropAmount = EnemyEV::LastBoss_Basic_MaxDropAmount;
	MoneyDropChance = EnemyEV::LastBoss_Basic_DropChance;
}

void EnemyObj_LastBoss::RaiseLevel(int levels, float baseHealth, float baseDamage)
{
	/* The gains per level stay those of the first form's stats
	 * (EnemyObj.cs line 200: StatLevelHPMod 0.16, StatLevelDMGMod 0.091) */
	Level += levels;
	MaxHealth = baseHealth + (int) (EnemyEV::LastBoss_Basic_MaxHealth * 0.160f) * (Level - 1);
	Damage = baseDamage + (int) (EnemyEV::LastBoss_Basic_Damage * 0.0910f) * (Level - 1);
	ProjectileDamage = Damage;
	CurrentHealth = MaxHealth;
}

/* ---- the steps ---- */

void EnemyObj_LastBoss::Sprite(const char *name, bool play)
{
	Do([this, name, play]
	{
		if (SpriteName() == name && IsAnimating()) return;
		ChangeSprite(name);
		if (play) PlayAnimation(true);
	});
}

void EnemyObj_LastBoss::Play(const char *from, const char *to)
{
	m_steps.push_back({ [this, from, to] { PlayAnimation(from, to, false); }, 0, 0, ANIMATION });
}

void EnemyObj_LastBoss::Play(int from, int to)
{
	m_steps.push_back({ [this, from, to] { PlayAnimation(from, to, false); }, 0, 0, ANIMATION });
}

void EnemyObj_LastBoss::Move(bool towards, float speed)
{
	Do([this, towards, speed]
	{
		CurrentSpeed(speed < 0 ? Speed : speed);
		HeadingX((m_target->X() >= X()) == towards ? 1 : -1);
		if (!LockFlip) FaceTarget();
	});
}

void EnemyObj_LastBoss::Lock(bool lock, int direction)
{
	Do([this, lock, direction]
	{
		LockFlip = lock;
		if (direction != 0) Flip(direction > 0 ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
	});
}

void EnemyObj_LastBoss::Teleport(int side)
{
	/* RunTeleportLS (line 552) and TeleportTo (line 1011) */
	Do([this]
	{
		IsCollidableFlag = false;
		IsWeightedFlag = false;
		Opacity(0.5f);
		CurrentSpeed(0);
	});
	Sprite("EnemyLastBossTeleport_Character", false);
	Do([this] { Sound({ "FinalBoss_St2_BlockAction" }); });
	Delay(0.25f);
	Do([this, side]
	{
		const Rectangle room = m_levelScreen->CurrentRoom()->Bounds();
		m_teleportFrom = X();
		m_teleportTo = side < 0 ? room.Left() + 200.0f : side > 0 ? room.Right() - 200.0f : room.X + room.Width / 2.0f;
		m_teleportDuration = fabsf(m_teleportTo - m_teleportFrom) * 0.001f;
		m_teleportTime = 0;
		m_stepDelay = m_teleportDuration;
		Sound({ "FinalBoss_St2_BlockMove" });
	});
	Do([this]
	{
		X(m_teleportTo);
		m_teleportDuration = 0;
		IsCollidableFlag = true;
		IsWeightedFlag = true;
		Opacity(1);
	});
}

void EnemyObj_LastBoss::RunSteps(float elapsed)
{
	while (m_step < m_steps.size())
	{
		Step &s = m_steps[m_step];
		if (!m_stepStarted)
		{
			m_stepStarted = true;
			m_stepDelay = s.maxDelay > 0 ? RandRange(s.minDelay, s.maxDelay) : 0;
			if (s.run) s.run();
		}
		if (m_stepDelay > 0)
		{
			m_stepDelay -= elapsed;
			elapsed = 0;
			if (m_stepDelay > 0) return;
		}
		if (s.wait == ANIMATION && IsAnimating()) return;
		if (s.wait == GROUND && !m_isTouchingGround) return;
		m_step++;
		m_stepStarted = false;
	}
}

/* ---- the first form (InitializeLogic, line 215) ---- */

void EnemyObj_LastBoss::StartFirst(int action)
{
	Begin();
	auto knockable = [this](bool value) { Do([this, value] { CanBeKnockedBack = value; }); };
	auto delay = [this](float value) { Do([this, value] { AnimationDelay(value); }); };
	switch (action)
	{
	case WALK_TOWARDS:
	case WALK_AWAY:
		knockable(true);
		GroundCheck();
		Sprite("PlayerWalking_Character", true);
		Move(action == WALK_TOWARDS);
		if (action == WALK_TOWARDS) { Lock(true); Delay(0.3f, 0.75f); }
		else Delay(0.2f, 0.75f);
		Lock(false);
		break;
	case WALK_STOP:
		knockable(true);
		GroundCheck();
		Sprite("PlayerIdle_Character", true);
		Move(true, 0);
		Delay(0.25f, 0.5f);
		break;
	case JUMP:
		knockable(true);
		GroundCheck();
		Move(true);
		Lock(true);
		Do([this] { Sound({ "Player_Jump" }); AccelerationY(-JumpHeight); });
		Delay(0.2f);
		Do([this]
		{
			if (IsNeo)   /* ThrowAxeProjectilesNeo: three at once */
				for (int i = 0; i < 3; i++) m_throws.push_back({ 0.3f, true, true });
			else
				for (int i = 0; i < 5; i++) m_throws.push_back({ 0.15f * i, true, i > 0 });
		});
		Delay(0.75f);
		Lock(false);
		GroundCheck();
		break;
	case MOVE_ATTACK:
		knockable(true);
		Move(true);
		delay(1 / 20.0f);
		Lock(true);
		Sprite("PlayerAttacking3_Character", false);
		Play(2, 4);
		Do([this] { Sound({ "Player_Attack01", "Player_Attack02" }); });
		Play("AttackStart", "End");
		delay(1 / 10.0f);
		Sprite("PlayerIdle_Character", true);
		Lock(false);
		Attack();
		break;
	case THROW_DAGGER:
		Move(true, 0);
		Lock(true);
		delay(1 / 30.0f);
		knockable(false);
		Sprite("PlayerLevelUp_Character", false);
		m_steps.push_back({ [this] { PlayAnimation(false); }, 0, 0, ANIMATION });
		Do([this]
		{
			for (int i = 0; i < (IsNeo ? 3 : 5); i++) m_throws.push_back({ 0.05f * i, false, i > 0 });
		});
		Delay(0.25f);
		knockable(true);
		Lock(false);
		delay(1 / 10.0f);
		Attack();
		break;
	case DASH:
		Do([this] { CastCloseShield(); Dash(0); });
		Delay(0.25f);
		Do([this] { DashComplete(); });
		break;
	default:
		break;
	}
}

void EnemyObj_LastBoss::StartDash(int heading)
{
	/* dashLeftLS / dashRightLS */
	Begin();
	Do([this, heading] { Dash(heading); });
	Delay(0.25f);
	Do([this] { DashComplete(); });
}

void EnemyObj_LastBoss::Dash(int heading)
{
	/* line 1236 */
	HeadingY(0);
	const bool playerLeft = m_target->X() < X(), right = Flip() == SpriteEffects::None;
	if (heading == 0) HeadingX(playerLeft ? 1 : -1);
	else HeadingX((float) heading);
	ChangeSprite(playerLeft == right ? "PlayerFrontDash_Character" : "PlayerDash_Character");
	m_levelScreen->Effects().DisplayDashEffect(Vector2(X(), (float) TerrainBounds().Bottom()), !playerLeft);
	Sound({ "Player_Dash" });
	LockFlip = true;
	AccelerationX(0);
	AccelerationY(0);
	PlayAnimation(false);
	CurrentSpeed(900);
	AccelerationYFlag = false;
	m_isDashing = true;
}

void EnemyObj_LastBoss::DashComplete()
{
	LockFlip = false;
	CurrentSpeed(500);
	AccelerationYFlag = true;
	m_isDashing = false;
	AnimationDelay(1 / 10.0f);
}

void EnemyObj_LastBoss::PortalEffect(float angle)
{
	/* LastBossSpellCastEffect */
	m_levelScreen->Effects().SpellCastEffect(Position(), Flip() == SpriteEffects::None ? -angle : angle, true);
}

void EnemyObj_LastBoss::CastAxe(bool randomize)
{
	if (randomize) m_axeOffset = (float) (rand() % 141 - 70);
	const bool flipped = Flip() != SpriteEffects::None;
	float angle = -90 + m_axeOffset;
	if (flipped) angle = 180 - angle;
	angle *= (float) M_PI / 180;
	m_levelScreen->FireProjectile("SpellAxe_Sprite", Position() + Vector2(flipped ? -20.0f : 20.0f, -20), Vector2(cosf(angle), sinf(angle)),
	                              1100, (int) Damage, Vector2(3, 3), true, this);   /* RotationSpeed 10 */
	Sound({ "Cast_Axe" });
	PortalEffect(45);
}

void EnemyObj_LastBoss::CastDagger(bool randomize)
{
	if (randomize) m_daggerOffset = (float) (rand() % 17 - 8);
	float angle = atan2f(m_target->Y() - Y(), m_target->X() - X()) + (Flip() != SpriteEffects::None ? -1 : 1) * m_daggerOffset * (float) M_PI / 180;
	m_levelScreen->FireProjectile("SpellDagger_Sprite", Position(), Vector2(cosf(angle), sinf(angle)), IsNeo ? 740 : 900, (int) Damage,
	                              Vector2(3.5f, 3.5f), false, this);
	Sound({ "Cast_Dagger" });
	PortalEffect(0);
}

void EnemyObj_LastBoss::CastCloseShield()
{
	ProjectileObj *wall = m_levelScreen->FireProjectile("SpellClose_Sprite", Position(), Vector2(1, 0), 0, (int) Damage,
	                                                    Vector2(3.5f, 3.5f), false, this, 6);
	wall->DestroysWithEnemy = false;
	Sound({ "Cast_GiantSword" });
	PortalEffect(90);
}

/* ---- the second form (line 330) ---- */

void EnemyObj_LastBoss::StartSecond(int action)
{
	Begin();
	auto slam = [this](bool laugh)
	{
		Sprite("EnemyLastBossSpell_Character", false);
		Do([this] { Sound({ "FinalBoss_St2_SwordSlam_Prime" }); });
		Play("Start", "BeforeCast");
		if (laugh) Do([this] { Sound({ "FinalBoss_St2_BlockLaugh" }); });
		Delay(0.25f);   /* m_castDelay */
	};
	auto slammed = [this]
	{
		Do([this] { Sound({ "FinalBoss_St2_SwordSlam" }); });
		Play("BeforeCast", "End");
	};
	switch (action)
	{
	case WALK_TOWARDS_SF:
	case WALK_AWAY_SF:
		GroundCheck();
		Sprite("EnemyLastBossRun_Character", true);
		Move(action == WALK_TOWARDS_SF);
		if (action == WALK_TOWARDS_SF) { Lock(true); Delay(0.35f, 1.15f); }
		else Delay(0.2f, 1.0f);
		Lock(false);
		break;
	case WALK_STOP_SF:
		GroundCheck();
		Sprite("EnemyLastBossIdle_Character", true);
		Move(true, 0);
		Delay(0.2f, 0.5f);
		break;
	case ATTACK_SF:
		Move(true, 0);
		Lock(true);
		Sprite("EnemyLastBossAttack_Character", false);
		Play("Start", "BeforeAttack");
		Delay(0.35f);   /* m_lastBossAttackDelay */
		Do([this]
		{
			Sound({ "FinalBoss_St2_SwordSwing" });
			Sound({ "FinalBoss_St2_Effort_01", "FinalBoss_St2_Effort_02", "FinalBoss_St2_Effort_03", "FinalBoss_St2_Effort_04", "FinalBoss_St2_Effort_05" });
		});
		Play("Attack", "End");
		Sprite("EnemyLastBossIdle_Character", true);
		Lock(false);
		break;
	case CAST_SPEARS_SF:
		Teleport(0);
		slam(false);
		Do([this] { CastSpears(26, 1.75f); });
		slammed();
		Delay(1.75f + 1);
		break;
	case CAST_RANDOM_SWORDS_SF:
		Do([this] { CurrentSpeed(0); });
		Sprite("EnemyLastBossSpell2_Character", false);
		Do([this] { Sound({ "FinalBoss_St2_SwordSummon_a" }); });
		Play("Start", "Cast");
		Delay(0.25f);
		Do([this] { CastSwordsRandom(); });
		Play("Cast", "End");
		Delay(1);
		break;
	case CAST_SWORDS_LEFT_SF:
	case CAST_SWORDS_RIGHT_SF:
	{
		const bool left = action == CAST_SWORDS_LEFT_SF;
		Lock(true, left ? 1 : -1);
		Teleport(left ? -1 : 1);
		slam(!left);
		Do([this, left] { CastSwords(left); });
		slammed();
		Delay(1);
		Lock(false);
		break;
	}
	default:
		break;
	}
}

void EnemyObj_LastBoss::CastSwords(bool left)
{
	/* line 1039: 29 swords appear in a column on him, then fly off one by one */
	Sound({ "FinalBoss_St2_SwordSummon_b" });
	const bool flipped = Flip() != SpriteEffects::None;
	for (int i = 0; i < 29; i++)
	{
		const Vector2 at(X(), Y() + rand() % 1421 - 1320);
		ProjectileObj *sword = m_levelScreen->FireProjectile("LastBossSwordProjectile_Sprite", at, Vector2(flipped ? -1.0f : 1.0f, 0), 0,
		                                                     (int) Damage, Vector2(1, 1), false, this);
		sword->DestroysWithEnemy = false;
		sword->Fly(Vector2(left ? 2350.0f : -2350.0f, 0), 1 + 0.075f * i, 2.5f, false);
		m_levelScreen->Effects().SpellCastEffect(at, 0, false);
	}
}

void EnemyObj_LastBoss::CastSpears(int numSpears, float duration)
{
	/* line 1073: from the middle of the room to its sides */
	UpdateCollisionBoxes();
	const Rectangle room = m_levelScreen->CurrentRoom()->Bounds();
	const float centre = room.X + room.Width / 2.0f, floor = (float) Bounds().Bottom();
	float offset = 0;
	for (int i = 0; i < numSpears; i++)
	{
		float width = 0;
		for (int side = 1; side >= -1; side -= 2)
		{
			ProjectileObj *spear = m_levelScreen->FireProjectile("LastBossSpearProjectile_Sprite", Vector2(centre + side * (50 + offset), floor),
			                                                     Vector2(1, 0), 0, (int) Damage, Vector2(2, 2), false, this);
			spear->DestroysWithEnemy = false;
			spear->CanBeFusRohDahed = false;
			spear->Spear(0.5f + 0.05f * i, duration, side > 0);
			width = (float) spear->Bounds().Width;
		}
		offset += width;
	}
}

void EnemyObj_LastBoss::CastSwordsRandom()
{
	/* line 1141: eight pairs under the floor, rising one after the other */
	UpdateCollisionBoxes();
	const Rectangle room = m_levelScreen->CurrentRoom()->Bounds();
	const float centre = room.X + room.Width / 2.0f, y = (float) Bounds().Bottom() + 120;
	float right = 0, left = 0;
	for (int i = 0; i < 8; i++)
		for (int side = 1; side >= -1; side -= 2)
		{
			float &offset = side > 0 ? right : left;
			const float scale = side > 0 ? 1.5f : 2;
			ProjectileObj *sword = m_levelScreen->FireProjectile("LastBossSwordVerticalProjectile_Sprite", Vector2(centre + side * (50 + offset), y),
			                                                     Vector2(1, 0), 0, (int) Damage, Vector2(scale, scale), false, this);
			sword->DestroysWithEnemy = false;
			sword->Fly(Vector2(0, -2450), 1 + 0.25f * i, 2.5f, true);
			offset = (float) (50 + rand() % 951);
		}
}

/* ---- the enemy ---- */

int EnemyObj_LastBoss::Pick(const int (&weights)[8])
{
	int roll = rand() % 100, i = 0;
	while (i < 7 && roll >= weights[i]) roll -= weights[i++];
	return i;
}

void EnemyObj_LastBoss::RunBasicLogic()
{
	/* lines 854 and 895; the weights of each state, wander to melee */
	if (CurrentHealth <= 0) return;
	static const int first[4][8] = { { 50, 0, 0, 0, 0, 0, 50, 0 }, { 40, 0, 0, 20, 0, 0, 40, 0 }, { 35, 0, 0, 25, 0, 0, 20, 20 }, { 0, 0, 0, 35, 35, 0, 0, 30 } };
	static const int neo[4][8] = { { 50, 0, 10, 10, 0, 0, 30, 0 }, { 40, 0, 20, 20, 0, 0, 20, 0 }, { 25, 0, 20, 15, 0, 0, 15, 25 }, { 0, 0, 0, 50, 20, 0, 0, 30 } };
	static const int second[4][8] = { { 63, 0, 0, 0, 15, 12, 5, 5 }, { 68, 0, 0, 0, 10, 12, 5, 5 }, { 52, 12, 0, 0, 11, 15, 5, 5 }, { 31, 15, 0, 26, 3, 13, 6, 6 } };
	if (m_inSecondForm) StartSecond(Pick(second[State]));
	else StartFirst(Pick(IsNeo ? neo[State] : first[State]));
}

void EnemyObj_LastBoss::StartCooldownMove()
{
	/* lines 547 and 1548: the walks are the first three of both */
	static const int first[8] = { 70, 0, 30 }, second[8] = { 40, 20, 40 };
	if (!m_inSecondForm) StartFirst(Pick(first));
	else StartSecond(Pick(second));
}

void EnemyObj_LastBoss::Update(GameTime *gameTime)
{
	if (m_scene) return;
	if (IsNeo && CurrentHealth <= 0)
	{
		/* line 1410: he only falls, then dies on the ground */
		if (!m_neoDying) { Kill(true); return; }
		const float before = m_neoTime;
		if (m_neoTime < 0)
		{
			Audio::DuckMusic(1);
			CheckGroundCollision();
			if (m_isTouchingGround && m_target != nullptr && m_target->CurrentHealth > 0) KillPlayerNeo();
			return;
		}
		m_neoTime += (float) gameTime->ElapsedGameTime;
		auto at = [&](float when) { return before < when && m_neoTime >= when; };
		if (at(0.1f)) Audio::PlaySound("Player_Death_SwordTwirl");
		if (at(0.7f)) Audio::PlaySound("Player_Death_SwordLand");
		if (at(1.2f)) Audio::PlaySound("Player_Death_BodyFall");
		return;
	}
	EnemyObj::Update(gameTime);
}

void EnemyObj_LastBoss::KillPlayerNeo()
{
	/* line 1650: his body stays there */
	m_neoTime = 0;
	m_firstFormDying = IsKilled = true;
	IsWeightedFlag = IsCollidableFlag = false;
	AccelerationYFlag = true;
	AnimationDelay(1 / 10.0f);
	CurrentSpeed(0);
	Acceleration(Vector2(0, 0));
	ChangeSprite("PlayerDeath_Character");
	PlayAnimation(false);
	Audio::PlaySound("FinalBoss_St1_DeathGrunt");
}

void EnemyObj_LastBoss::UpdateEnemy(GameTime *gameTime)
{
	const float elapsed = (float) gameTime->ElapsedGameTime;
	if (m_actionActive) RunSteps(elapsed);
	for (size_t i = 0; i < m_throws.size(); )
	{
		const Throw t = m_throws[i];
		if (t.time <= 0)
		{
			m_throws.erase(m_throws.begin() + i);
			if (t.axe) CastAxe(t.randomize);
			else CastDagger(t.randomize);
		}
		else m_throws[i++].time -= elapsed;
	}
	if (m_teleportDuration > 0)
	{
		m_teleportTime += elapsed;
		const float t = fminf(m_teleportTime / m_teleportDuration, 1), k = t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);
		X(m_teleportFrom + (m_teleportTo - m_teleportFrom) * k);
	}

	if (m_inSecondForm)
	{
		if (SpriteName() == "EnemyLastBossRun_Character")
		{
			FrameSound(0, 3, "FinalBoss_St2_Foot_01", "FinalBoss_St2_Foot_02", "FinalBoss_St2_Foot_03");
			FrameSound(1, 6, "FinalBoss_St2_Foot_04", "FinalBoss_St2_Foot_05");
		}
		return;
	}
	/* line 1310: the black smoke that follows him */
	m_smokeCounter -= elapsed;
	if (m_smokeCounter <= 0)
	{
		m_smokeCounter = CurrentSpeed() > 0 ? 0.05f : 0.25f;
		m_levelScreen->Effects().BlackSmokeEffect(this);
	}
	/* line 1325: the jump, and the legs that walk under a moving slash */
	const std::string sprite = SpriteName();
	if (!m_isTouchingGround && sprite != "PlayerAttacking3_Character" && !m_isDashing && sprite != "PlayerLevelUp_Character")
	{
		const char *air = AccelerationY() < 0 ? "PlayerJumping_Character" : AccelerationY() > 0 ? "PlayerFalling_Character" : nullptr;
		if (air != nullptr && sprite != air)
		{
			ChangeSprite(air);
			PlayAnimation(true);
		}
	}
	else if (m_isTouchingGround && sprite == "PlayerAttacking3_Character" && CurrentSpeed() != 0 && PlayerPart::Legs < NumChildren())
	{
		SpriteObj *legs = static_cast<SpriteObj *>(GetChildAt(PlayerPart::Legs));   /* a character's parts are PhysicsObj */
		if (legs->SpriteName() != "PlayerWalkingLegs_Sprite")
		{
			legs->ChangeSprite("PlayerWalkingLegs_Sprite");
			legs->PlayAnimation(CurrentFrame(), TotalFrames());
			legs->Y(legs->Y() + 4);
			legs->OverrideParentAnimationDelay(true);
			legs->AnimationDelay(1 / 10.0f);
		}
	}
}

void EnemyObj_LastBoss::HitEnemy(int damage, Vector2 collisionPt, bool isPlayer)
{
	if (!m_inSecondForm && (m_isDashing || m_firstFormDying)) return;
	EnemyObj::HitEnemy(damage, collisionPt, isPlayer);
}

void EnemyObj_LastBoss::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	EnemyObj::CollisionResponse(thisBox, otherBox, collisionResponseType);
	/* line 1733: a wall in the air sends him back out of the corner */
	IPhysicsObj *other = otherBox->PhysicsParent();
	if (collisionResponseType != Consts::COLLISIONRESPONSE_TERRAIN || m_inSecondForm || m_firstFormDying || m_isTouchingGround
	    || other == nullptr || other->CollisionTypeTag() != 1 || m_levelScreen == nullptr || m_target == nullptr)
		return;
	const Vector2 mtd = CollisionMath::CalculateMTD(thisBox->AbsRect(), otherBox->AbsRect());
	if (mtd.X != 0) StartDash(mtd.X > 0 ? 1 : -1);
}

void EnemyObj_LastBoss::Kill(bool giveXP)
{
	if (m_inSecondForm)
	{
		if (!Dying()) m_steps.clear(), m_throws.clear();
		EnemyObj::Kill(giveXP);
		return;
	}
	if (IsNeo)
	{
		/* line 1629: a flash and a second's stop; Update does the rest */
		if (m_neoDying || m_levelScreen == nullptr || m_target == nullptr || m_target->CurrentHealth <= 0) return;
		m_neoDying = true;
		m_steps.clear();
		m_throws.clear();
		m_actionActive = m_isDashing = LockFlip = false;
		AccelerationYFlag = true;
		m_blinkCounter = 0;
		TextureColor(Color(255, 255, 255));
		m_levelScreen->FreezeForBossDeath();
		Audio::PlaySound("Boss_Flash");
		Audio::PlaySound("Boss_Eyeball_Freeze");
		Audio::DuckMusic(0);   // PauseMusic, until the second's stop is over
		return;
	}
	/* Update, line 1369: the first form falls once he is on the ground */
	if (m_firstFormDying || !m_isTouchingGround || m_levelScreen == nullptr || m_target == nullptr || m_target->CurrentHealth <= 0) return;
	m_firstFormDying = m_scene = true;
	m_steps.clear();
	m_throws.clear();
	m_actionActive = m_isDashing = LockFlip = false;
	for (int i = 0; i < 4; i++) m_levelScreen->DropItemWide(Position(), ItemDropType::Health, GameEV::ITEM_HEALTHDROP_AMOUNT);
	for (int i = 0; i < 3; i++) m_levelScreen->DropItemWide(Position(), ItemDropType::Mana, GameEV::ITEM_MANADROP_AMOUNT);
	IsWeightedFlag = IsCollidableFlag = false;
	AccelerationYFlag = true;
	AnimationDelay(1 / 10.0f);
	CurrentSpeed(0);
	Acceleration(Vector2(0, 0));
	m_blinkCounter = 0;
	TextureColor(Color(255, 255, 255));
	ChangeSprite("PlayerDeath_Character");
	StopAnimation();
	Audio::PlaySound("Boss_Flash");
	m_target->StopAllSpells();
	m_target->ForceInvincible = true;
	Flip(m_target->X() < X() ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
}

void EnemyObj_LastBoss::SecondFormComplete()
{
	/* line 1496 */
	m_inSecondForm = true;
	Flip(SpriteEffects::FlipHorizontally);
	Visible(true);
	RaiseLevel(LevelEV::LAST_BOSS_MODE2_LEVEL_MOD, EnemyEV::LastBoss_Advanced_MaxHealth, EnemyEV::LastBoss_Advanced_Damage);
	Name = EnemyEV::LastBoss_Advanced_Name;
	MinMoneyDropAmount = EnemyEV::LastBoss_Advanced_MinDropAmount;
	MaxMoneyDropAmount = EnemyEV::LastBoss_Advanced_MaxDropAmount;
	MoneyDropChance = EnemyEV::LastBoss_Advanced_DropChance;
	Speed = EnemyEV::LastBoss_Advanced_Speed;
	TurnSpeed = EnemyEV::LastBoss_Advanced_TurnSpeed;
	ProjectileSpeed = EnemyEV::LastBoss_Advanced_ProjectileSpeed;
	JumpHeight = EnemyEV::LastBoss_Advanced_Jump;
	CooldownTime = EnemyEV::LastBoss_Advanced_Cooldown;
	AnimationDelay(1 / EnemyEV::LastBoss_Advanced_AnimationDelay);
	AlwaysFaceTarget = EnemyEV::LastBoss_Advanced_AlwaysFaceTarget;
	CanFallOffLedges = EnemyEV::LastBoss_Advanced_CanFallOffLedges;
	CanBeKnockedBack = EnemyEV::LastBoss_Advanced_CanBeKnockedBack;
	ProjectileScale = Vector2(EnemyEV::LastBoss_Advanced_ProjectileScale.X, EnemyEV::LastBoss_Advanced_ProjectileScale.Y);
	MeleeRadius = EnemyEV::LastBoss_Advanced_MeleeRadius;
	EngageRadius = EnemyEV::LastBoss_Advanced_EngageRadius;
	ProjectileRadius = EnemyEV::LastBoss_Advanced_ProjectileRadius;
	KnockBack = Vector2(EnemyEV::LastBoss_Advanced_KnockBack.X, EnemyEV::LastBoss_Advanced_KnockBack.Y);
	ChangeSprite("EnemyLastBossIdle_Character");
	for (int i = 0; i < NumChildren(); i++)
		GetChildAt(i)->TextureColor(Color(255, 255, 255));   /* no longer the grey mirror */
	PlayAnimation(true);
	m_runCooldown = m_inCooldown = false;
	m_cooldownTimer = 0;
	IsWeightedFlag = IsCollidableFlag = true;
	Acceleration(Vector2(0, 0));
	UpdateCollisionBoxes();
}

} // namespace RogueCastle
