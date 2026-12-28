/* Port of RogueCastle/src/Game Objects/Player/PlayerObj.cs. */
#include "PlayerObj.h"
#include "../../Types/SpecialItemType.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../ItemDropObj.h"
#include "../../Cheats/Cheats.h"
#include "../../../debugflags.h"
#include "../../Equipment/EquipmentData.h"
#include "../../../Text/Loc.h"
#include "../../EVs/LevelEV.h"
#include "../../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../Equipment/Equipment.h"
#include "../../Types/PlayerPart.h"
#include "../../Game.h"
#include "../../../DS2DEngine/Consts.h"
#include "../../EVs/GameEV.h"
#include "../../EVs/PlayerEV.h"
#include "../../EVs/SpellEVFuncs.h"
#include "../../Types/ClassType.h"
#include "../../Types/TraitType.h"
#include "../../Types/SpellType.h"
#include "../ProjectileObj.h"
#include "../EnemyObjs/EnemyObj.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include "../../Lineage/Lineage.h"
#include "../../../SpriteSystem/SpriteLibrary.h"
#include "../../Skills/SkillTree.h"
#include "../../../Audio/Audio.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace RogueCastle
{
static float ClassTotalHPMultiplier(uint8_t klass);


using namespace DS2DEngine;

PlayerObj::PlayerObj()
	: PhysicsObjContainer("PlayerIdle_Character")
{
	InitializeEV();

	/* PlayerObj.cs line 397 / 340. */
	Scale(Vector2(2, 2));
	ForceDraw(true);
	OutlineWidth(2);
	CollisionTypeTag(2);   /* GameTypes.CollisionType_PLAYER */
	IsWeightedFlag = true;
	IsCollidableFlag = true;

	m_playerHead = static_cast<SpriteObj *>(GetChildAt(PlayerPart::Head));
	m_playerLegs = static_cast<SpriteObj *>(GetChildAt(PlayerPart::Legs));
	if (NumChildren() == 0)
	{
		/* The character data was not found (sheet missing or name typo):
		 * fail loudly instead of crashing later. */
		fprintf(stderr, "PlayerObj: character data missing, is the sprite sheet loaded?\n");
		return;
	}
	UpdateEquipmentObjs();
	PlayAnimation(true);
}

void PlayerObj::InitializeEV()
{
	/* PlayerObj.cs line 210 (InitializeEV). */
	Speed = 500;
	RunSpeedMultiplier = 3.0f;
	JumpHeight = 1180;
	DoubleJumpHeight = 845;
	StepUp = 10;
	DashSpeed = 900.0f;
	DashTime = 0.325f;
	DashCoolDown = 0.25f;
	KnockBack = Vector2(300.0f, 450.0f);
	EnemyKnockBack = Vector2(90.0f, 90.0f);
	AnimationDelay(1 / 10.0f);   /* PlayerObj.cs line 236: 45 fps. */
}

float PlayerObj::TotalMovementSpeed()
{
	/* PlayerObj.cs line 4055: moveSpeed = Speed * (TotalMovementSpeedPercent
	 * + flightSpeedMod). The percent is 1 + equipment/runes/trait bonuses
	 * (all 0 for the default knight, see TotalMovementSpeedPercent). */
	if (m_stats == nullptr) return Speed;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	float classMod = m_stats->hero.classType == ClassType::Ninja || m_stats->hero.classType == ClassType::Ninja2 ? PlayerEV::NINJA_MOVESPEED_MOD : 0;
	/* Hyperactive is already in Speed (GameFlow) */
	const float flight = State == STATE_FLYING || State == STATE_DRAGON ? GameEV::FLIGHT_SPEED_MOD : 0;
	return Speed * (1 + flight + equip.secondary[EquipmentSecondaryDataType::MoveSpeed]
		+ equip.runes[EquipmentAbilityType::MovementSpeed] * GameEV::RUNE_MOVEMENTSPEED_MOD + classMod);
}

void PlayerObj::ChangeSprite(const std::string &spriteName)
{
	PhysicsObjContainer::ChangeSprite(spriteName);
	UpdateEquipmentObjs();
}

void PlayerObj::WearPieces(DS2DEngine::ObjContainer *body, const Lineage::Heir &hero)
{
	const int head = hero.classType == ClassType::Dragon ? PlayerPart::DragonHelm : hero.classType == ClassType::Traitor ? PlayerPart::IntroHelm : hero.headPiece;
	const int pieces[][2] = { { PlayerPart::Head, head }, { PlayerPart::Chest, hero.chestPiece },
		{ PlayerPart::ShoulderA, hero.shoulderPiece }, { PlayerPart::ShoulderB, hero.shoulderPiece } };
	for (const auto &p : pieces)
	{
		if (p[0] >= body->NumChildren()) continue;
		std::string name = body->GetChildAt(p[0])->SpriteName();
		const size_t end = name.find('_');
		if (end == std::string::npos || end == 0) continue;
		name.replace(end - 1, 1, std::to_string(p[1]));
		if (name != body->GetChildAt(p[0])->SpriteName() && SpriteSystem::SpriteLibrary::ContainsSprite(name))
			body->GetChildAt(p[0])->ChangeSprite(name);
	}
	const bool light = hero.classType == ClassType::SpellSword || hero.classType == ClassType::SpellSword2;
	for (int part : { PlayerPart::Sword1, PlayerPart::Sword2 })
		if (part < body->NumChildren()) body->GetChildAt(part)->Opacity(light ? 0 : 1);
	for (int i = 0; i < body->NumChildren(); i++)
		body->GetChildAt(i)->OutlineColour(light ? Color(255, 255, 255) : Color(0, 0, 0));
}

struct SkinRun { short x, y, w, h; bool dark; };   /* texels, from the picture's corner */
static const std::vector<SkinRun> &SkinOf(const Texture *sheet, const Rectangle &src)
{
	static std::map<std::pair<int, int>, std::vector<SkinRun>> known;   /* by place in the player's sheet */
	auto it = known.find({ src.X, src.Y });
	if (it != known.end()) return it->second;
	std::vector<SkinRun> &runs = known[{ src.X, src.Y }];
	auto skin = [&](int x, int y)
	{
		const uint32_t p = gfx_texel(sheet, src.X + x, src.Y + y) & 0xFFFFFFu;
		return p == 0xE7AF83u ? 1 : p == 0xC76D70u ? 2 : 0;   /* m_skinColour1, 2 */
	};
	for (int y = 0; y < src.Height; y++)
		for (int x = 0; x < src.Width; x++)
		{
			const int kind = skin(x, y);
			if (kind == 0) continue;
			int end = x + 1;
			while (end < src.Width && skin(end, y) == kind) end++;
			bool joined = false;
			for (SkinRun &r : runs)
				if (r.x == x && r.w == end - x && r.y + r.h == y && r.dark == (kind == 2)) { r.h++; joined = true; break; }
			if (!joined) runs.push_back({ (short) x, (short) y, (short) (end - x), 1, kind == 2 });
			x = end - 1;
		}
	return runs;
}

void PlayerObj::DrawFace(Camera2D *camera, DS2DEngine::ObjContainer *body, const Lineage::Heir &hero)
{
	/* line 3448: the head once more, over the arms, then what goes over it */
	if (!body->Visible() || body->NumChildren() <= PlayerPart::Extra) return;
	SpriteObj *head = static_cast<SpriteObj *>(body->GetChildAt(PlayerPart::Head));
	const Texture *sheet = SpriteSystem::SpriteLibrary::GetSprite(head->SpriteName());
	if (sheet == nullptr || !head->Visible()) return;
	head->Draw(camera);
	const bool lich = hero.classType == ClassType::Lich || hero.classType == ClassType::Lich2;
	const bool assassin = hero.classType == ClassType::Assassin || hero.classType == ClassType::Assassin2;
	const Color tint = head->TextureColor();
	if (lich || assassin || tint.R != 255 || tint.G != 255 || tint.B != 255)
	{
		static Texture white = {};
		if (white.px == nullptr)
		{
			white.w = white.h = 64;
			white.shift = 1;
			white.stride = 32;
			white.px = (uint32_t *) malloc(32 * 32 * 4);
			memset(white.px, 255, 32 * 32 * 4);
			gfx_upload_texture(&white);
		}
		const Rectangle src = head->SpriteRect();
		const Vector2 anchor = head->Anchor();
		const float opacity = head->Opacity() < 0 ? 0 : head->Opacity() > 1 ? 1 : head->Opacity();
		for (const SkinRun &r : SkinOf(sheet, src))
		{
			Color c = assassin ? Color(0, 0, 0) : lich ? (r.dark ? Color(198, 198, 198) : Color(255, 255, 255)) : r.dark ? Color(199, 109, 112) : Color(231, 175, 131);
			c.A = (unsigned char) (255 * opacity + 0.5f);
			const float left = head->Flip() == SpriteEffects::FlipHorizontally ? (float) (src.Width - r.x - r.w) : (float) r.x;
			camera->Draw(&white, head->AbsPosition(), Rectangle(0, 0, r.w, r.h), c, (body->Rotation() + head->Rotation()) * 3.14159265f / 180,
				Vector2(anchor.X - left, anchor.Y - r.y), body->Scale() * head->Scale(), SpriteEffects::None);
		}
	}
	for (int part : { PlayerPart::Bowtie, PlayerPart::Glasses, PlayerPart::Extra })
		body->GetChildAt(part)->Draw(camera);
}

void PlayerObj::Draw(Camera2D *camera)
{
	PhysicsObjContainer::Draw(camera);
	if (m_stats != nullptr && State != STATE_TANOOKI) DrawFace(camera, this, m_stats->hero);
}

void PlayerObj::UpdateEquipmentObjs()
{
	/* PlayerObj.cs line 455 (UpdateEquipmentObjs): the class piece (shield,
	 * lamp, headband, beard, horns), the glasses, the hair (Baldness), the
	 * female parts and the dragon's wings. */
	if (NumChildren() <= PlayerPart::Light)
		return;   /* container smaller than expected: nothing to toggle */
	if (State == STATE_TANOOKI)
		return;   /* the statue is a single picture */
	int cls = m_stats != nullptr ? m_stats->hero.classType : ClassType::Knight;
	const std::string name = SpriteName();
	if (m_stats != nullptr)
	{
		WearPieces(this, m_stats->hero);
		if ((cls == ClassType::SpellSword || cls == ClassType::SpellSword2) && m_activeLS == LS_NONE)
		{
			if (State == STATE_WALKING) GetChildAt(PlayerPart::Arms)->ChangeSprite("PlayerWalkingArmsSpellSword_Sprite");
			else if (State == STATE_JUMPING && !IsAirAttacking && !IsKilled)
				GetChildAt(PlayerPart::Arms)->ChangeSprite(AccelerationY() < 0 ? "PlayerFallingArmsSpellSword_Sprite" : "PlayerJumpingArmsSpellSword_Sprite");
		}
	}
	auto extra = [&](const char *part) {
		std::string partName = name;
		size_t at = partName.find("_Character");
		if (at != std::string::npos) partName.replace(at, 10, part);
		GetChildAt(PlayerPart::Extra)->Visible(true);
		GetChildAt(PlayerPart::Extra)->ChangeSprite(partName);
	};
	if (cls == ClassType::Knight || cls == ClassType::Knight2) extra("Shield_Sprite");
	else if (cls == ClassType::Banker || cls == ClassType::Banker2) extra("Lamp_Sprite");
	else if (cls == ClassType::Ninja || cls == ClassType::Ninja2) extra("Headband_Sprite");
	else if (cls == ClassType::Wizard || cls == ClassType::Wizard2) extra("Beard_Sprite");
	else if (cls == ClassType::Barbarian || cls == ClassType::Barbarian2) extra("Horns_Sprite");
	else GetChildAt(PlayerPart::Extra)->Visible(false);

	GetChildAt(PlayerPart::Light)->Opacity(0.3f);   /* the upgraded spelunker's lamp (line 482) */
	GetChildAt(PlayerPart::Light)->Visible(m_lightOn && cls == ClassType::Banker2);
	GetChildAt(PlayerPart::Glasses)->Visible(m_stats != nullptr && m_stats->SpecialItem == 8 /* SpecialItemType.Glasses */);
	GetChildAt(PlayerPart::Hair)->Visible(m_stats == nullptr || !m_stats->hero.HasTrait(TraitType::Baldness));
	bool female = m_stats != nullptr && m_stats->hero.isFemale;
	GetChildAt(PlayerPart::Boobs)->Visible(female);
	GetChildAt(PlayerPart::Bowtie)->Visible(female);
	GetChildAt(PlayerPart::Wings)->Visible(cls == ClassType::Dragon);
}

void PlayerObj::UpdateEquipmentColours()
{
	/* Each equipped part takes its item's two tints; bare parts are white,
	 * except the red cape and hair, the light blue blade and the pink bow. */
	for (Color &c : m_partColour) c = Color(255, 255, 255);
	if (State == STATE_TANOOKI)
		return;
	static const int PARTS[EquipmentCategoryType::Total][3] = {
		{ PlayerPart::Sword1, PlayerPart::Sword2, PlayerPart::None },       // Sword
		{ PlayerPart::Head, PlayerPart::Hair, PlayerPart::None },           // Helm
		{ PlayerPart::Chest, PlayerPart::ShoulderB, PlayerPart::ShoulderA }, // Chest
		{ PlayerPart::Arms, PlayerPart::Legs, PlayerPart::None },           // Limbs
		{ PlayerPart::Cape, PlayerPart::Neck, PlayerPart::None },           // Cape
	};
	auto argb = [](uint32_t c) { return Color((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); };
	const Color red(255, 0, 0);
	for (int i = 0; i < EquipmentCategoryType::Total; i++)
	{
		const int *part = PARTS[i];
		int equipped = m_stats != nullptr ? m_stats->equipment.equipped[i] : -1;
		const Equipment::ItemData *item = equipped >= 0 ? Equipment::EquipmentSystem::Item(i, equipped) : nullptr;
		if (item != nullptr)
		{
			m_partColour[part[0]] = argb(item->firstColour);
			m_partColour[part[1]] = argb(item->secondColour);
			if (part[2] != PlayerPart::None) m_partColour[part[2]] = argb(item->secondColour);
			if (i == EquipmentCategoryType::Chest) m_partColour[PlayerPart::Boobs] = argb(item->firstColour);
		}
		else
		{
			if (i == EquipmentCategoryType::Helm) m_partColour[PlayerPart::Hair] = red;
			else if (i == EquipmentCategoryType::Cape) m_partColour[part[0]] = m_partColour[part[1]] = red;
			else if (i == EquipmentCategoryType::Sword) m_partColour[part[1]] = Color(11, 172, 239);   // light blue
			m_partColour[PlayerPart::Bowtie] = Color(251, 156, 172);   // dark pink
		}
	}
}

void PlayerObj::ExecuteLogicSet(ActiveLS ls)
{
	/* The actions of m_standingAttack3LogicSet / m_airAttackLS
	 * (PlayerObj.cs InitializeLogic line 276), one step at a time:
	 * each PlayAnimation step completes before the next one runs. */
	m_activeLS = ls;
	const uint8_t cls = m_stats != nullptr ? m_stats->hero.classType : 0;
	if (cls == ClassType::SpellSword || cls == ClassType::SpellSword2)
	{
		/* FadeSword (line 3495): a white blade, there for 0.3 s */
		m_swordFade = 0;
		m_partColour[PlayerPart::Sword1] = m_partColour[PlayerPart::Sword2] = Color(255, 255, 255);
	}
	m_lsStep = 0;
	UpdateLogicSet();
}

void PlayerObj::UpdateLogicSet()
{
	if (m_activeLS == LS_NONE)
		return;
	/* The current PlayAnimation step is still running. */
	if (IsAnimating() && m_lsStep > 0)
		return;

	if (m_activeLS == LS_STANDING_ATTACK3)
	{
		switch (m_lsStep)
		{
		case 0:   /* ChangeSprite + AnimationDelay + PlayAnimation(2, 4) */
			PlayAttackSound();
			ChangeSprite("PlayerAttacking3_Character");
			UpdateEquipmentObjs();
			AnimationDelay(1.0f / (20 + (m_stats != nullptr ? m_stats->skills.ModifierAmount(Skills::SkillType::Attack_Speed_Up) : 0)));   /* line 246 */
			PlayAnimation(2, 4, false);
			break;
		case 1:   /* Delay(AttackDelay) then PlayAnimation("AttackStart","End") */
			PlayAnimation("AttackStart", "End", false);
			break;
		case 2:   /* ChangeProperty AnimationDelay back */
			AnimationDelay(1 / 10.0f);
			m_activeLS = LS_NONE;
			m_lsStep = 0;
			return;
		}
		m_lsStep++;
	}
	else if (m_activeLS == LS_AIR_ATTACK)
	{
		switch (m_lsStep)
		{
		case 0:   /* IsAirAttacking + ChangeSprite + AnimationDelay */
			IsAirAttacking = true;
			PlayAttackSound();
			ChangeSprite("PlayerAirAttack_Character");
			UpdateEquipmentObjs();
			AnimationDelay(1.0f / (20 + (m_stats != nullptr ? m_stats->skills.ModifierAmount(Skills::SkillType::Attack_Speed_Up) : 0)));   /* line 246 */
			PlayAnimation("Start", "Start", false);
			break;
		case 1:
			PlayAnimation("Frame 3 Test", "Frame 3 Test", false);
			break;
		case 2:
			PlayAnimation("Attack", "Attack", false);
			break;
		case 3:   /* Delay(AttackDelay) */
			PlayAnimation("Attack", "End", false);
			break;
		case 4:
			AnimationDelay(1 / 10.0f);
			IsAirAttacking = false;
			m_activeLS = LS_NONE;
			m_lsStep = 0;
			return;
		}
		m_lsStep++;
	}
}

void PlayerObj::Update(GameTime *gameTime)
{
	float elapsedSeconds = (float) gameTime->ElapsedGameTime;
	m_prevBottom = (float) TerrainBounds().Bottom();

	/* The spell counters (PlayerObj.cs lines 995-1020, 1405-1480): the
	 * abilities drain mana per MANA_OVER_TIME_TIC_RATE tick. */
	if (m_spellCastDelay > 0)
		m_spellCastDelay -= elapsedSeconds;
	if (m_ninjaTeleportDelay > 0)
		m_ninjaTeleportDelay -= elapsedSeconds;
	if (m_blockInvincibleCounter > 0)
		m_blockInvincibleCounter -= elapsedSeconds;
	if (m_damageShieldCast)
	{
		m_damageShieldDrainCounter += elapsedSeconds;
		if (m_damageShieldDrainCounter >= GameEV::MANA_OVER_TIME_TIC_RATE)
		{
			m_damageShieldDrainCounter = 0;
			CurrentMana -= m_megaDamageShieldCast
			                 ? GameEV::DAMAGESHIELD_ACTIVE_MANA_DRAIN * GameEV::SPELLSWORD_MANACOST_MOD
			                 : GameEV::DAMAGESHIELD_ACTIVE_MANA_DRAIN;
			if (CurrentMana <= 0)
			{
				CurrentMana = 0;
				m_damageShieldCast = false;
				m_megaDamageShieldCast = false;
			}
		}
	}
	if (m_assassinSpecialActive)
	{
		m_assassinDrainCounter += elapsedSeconds;
		if (m_assassinDrainCounter >= GameEV::MANA_OVER_TIME_TIC_RATE)
		{
			m_assassinDrainCounter = 0;
			CurrentMana -= GameEV::ASSASSIN_ACTIVE_MANA_DRAIN;
			if (CurrentMana <= 0)
				DisableAssassinAbility();
		}
	}
	if (m_timeStopCast)
	{
		m_timeStopDrainCounter += elapsedSeconds;
		if (m_timeStopDrainCounter >= GameEV::MANA_OVER_TIME_TIC_RATE)
		{
			m_timeStopDrainCounter = 0;
			CurrentMana -= GameEV::TIMESTOP_ACTIVE_MANA_DRAIN;
			if (CurrentMana <= 0)
			{
				CurrentMana = 0;
				if (m_levelScreen != nullptr)
					m_levelScreen->StopTimeStop();
				m_timeStopCast = false;
			}
		}
	}
	/* The rapid daggers (and the Traitor's axes): one throw every 0.05s
	 * (ThrowDaggerProjectiles, the Tween.RunFunction calls of
	 * PlayerObj.cs line 3321). */
	if (m_rapidDaggerQueue > 0)
	{
		m_rapidDaggerTimer -= elapsedSeconds;
		if (m_rapidDaggerTimer <= 0)
		{
			m_rapidDaggerQueue--;
			m_rapidDaggerTimer += m_throwingAxes ? 0.15f : 0.05f;
			CastDaggers(m_rapidDaggerQueue < 4);
			if (m_rapidDaggerQueue == 0)
				m_throwingAxes = false;
		}
	}

	/* PlayerObj.cs line 1254 (Update). */
	if (m_dropThroughGroundTimer > 0)
		m_dropThroughGroundTimer -= elapsedSeconds;
	if (m_invincibleCounter > 0)
	{
		m_invincibleCounter -= elapsedSeconds;
		Opacity(0.6f);   /* PlayerObj.cs line 1383: see-through while invincible */
	}
	else if (Opacity() == 0.6f)
		Opacity(1);
	if (m_blinkCounter > 0)
		m_blinkCounter -= elapsedSeconds;
	if (m_swearBubbleCounter > 0)
		m_swearBubbleCounter -= elapsedSeconds;
	/* PlayerObj.cs line 1262: the marks some traits and classes leave */
	if (m_stats != nullptr && m_levelScreen != nullptr && !IsKilled)
	{
		ImpactEffectPool &effects = m_levelScreen->Effects();
		const uint8_t c = m_stats->hero.classType;
		if (m_stats->hero.HasTrait(TraitType::Ambilevous) && CurrentSpeed() == 0 && (m_ambilevousTimer -= elapsedSeconds) <= 0)
		{
			m_ambilevousTimer = 0.4f;
			effects.DisplayQuestionMark(Vector2(X(), (float) Bounds().Top()));
		}
		if ((c == ClassType::SpellSword || c == ClassType::SpellSword2) && (m_wizardSparkleCounter -= elapsedSeconds) <= 0)
		{
			m_wizardSparkleCounter = 0.2f;
			effects.DisplayChestSparkleEffect(Position());
			effects.DisplayChestSparkleEffect(Position());
		}
		if ((c == ClassType::Assassin || c == ClassType::Assassin2) && (m_assassinSmokeTimer -= elapsedSeconds) <= 0)
		{
			m_assassinSmokeTimer = CurrentSpeed() > 0 ? 0.05f : 0.15f;
			effects.BlackSmokeEffect(this);
		}
	}
	ShowColours();
	if (ShoutMagnitude < 3) ShoutMagnitude += 3 * (float) gameTime->ElapsedGameTime;
	if (m_swordFade < 1)
	{
		m_swordFade += (float) gameTime->ElapsedGameTime;
		const float t = m_swordFade, shown = t < 0.1f ? t * 10 : t < 0.2f ? 1 : t < 0.3f ? (0.3f - t) * 10 : 0;
		const uint8_t cls = m_stats != nullptr ? m_stats->hero.classType : 0;
		if ((cls == ClassType::SpellSword || cls == ClassType::SpellSword2) && NumChildren() > PlayerPart::Sword2)
			for (int part : { PlayerPart::Sword1, PlayerPart::Sword2 }) GetChildAt(part)->Opacity(shown);
	}

	/* PlayerObj.cs line 575: no input while hurt (until landing) */
	if (!ControlsLocked && State != STATE_HURT)
	{
		/* Code for moving left and right (PlayerObj.cs line 798). */
		if (State != STATE_BLOCKING && State != STATE_TANOOKI)
		{
			bool left = Game::GlobalInput.Pressed(PLAYER_LEFT1) || Game::GlobalInput.Pressed(PLAYER_LEFT2);
			bool right = Game::GlobalInput.Pressed(PLAYER_RIGHT1) || Game::GlobalInput.Pressed(PLAYER_RIGHT2);
			if (left || right)
			{
				if (m_isTouchingGround)
					State = STATE_WALKING;

				if (right && (m_collidingRight == false || m_isTouchingGround))
				{
					HeadingX(1);
					CurrentSpeed(TotalMovementSpeed());
				}
				else if (left && !right && (m_collidingLeft == false || m_isTouchingGround))
				{
					HeadingX(-1);
					CurrentSpeed(TotalMovementSpeed());
				}
				else
					CurrentSpeed(0);

				/* PlayerObj.cs line 823: facing follows the input. */
				if (right)
					Flip(SpriteEffects::None);
				else if (left)
					Flip(SpriteEffects::FlipHorizontally);
			}
			else
			{
				if (m_isTouchingGround)
					State = STATE_IDLE;
				CurrentSpeed(0);
			}
		}

		/* Code for jumping and double jumping (PlayerObj.cs line 854);
		 * dragons cannot jump. */
		bool justJumped = false;
		if (State != STATE_BLOCKING && State != STATE_FLYING && State != STATE_TANOOKI && !IsDragon())
		{
			bool downHeld = Game::GlobalInput.Pressed(PLAYER_DOWN1) || Game::GlobalInput.Pressed(PLAYER_DOWN2);
			if ((Game::GlobalInput.JustPressed(PLAYER_JUMP1) || Game::GlobalInput.JustPressed(PLAYER_JUMP2))
			    && m_isTouchingGround && m_dropThroughGroundTimer <= 0 && !(downHeld && m_onOneWay))
			{
				State = STATE_JUMPING;
				justJumped = true;
				AccelerationY(-JumpHeight);
				m_isJumping = true;
				Audio::PlaySound(m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Gigantism) ? "Player_Jump_04_Low"
				                 : m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Dwarfism) ? "Player_Jump_04_High" : "Player_Jump_04");   /* PlayerObj.cs line 867 */
				/* The IBS trait (PlayerObj.cs line 871): a fart chance. */
				if (m_stats != nullptr && m_stats->hero.HasTrait(TraitType::IBS)
				    && rand() % 100 >= GameEV::FART_CHANCE)
				{
					Audio::PlaySound("Fart1", "Fart2", "Fart3");
					if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayDustEffect(this);
				}
			}
			else if ((Game::GlobalInput.JustPressed(PLAYER_JUMP1) || Game::GlobalInput.JustPressed(PLAYER_JUMP2))
			         && !m_isTouchingGround && (Cheats::InfiniteJumps || m_doubleJumpCount < TotalDoubleJumps))
			{
				State = STATE_JUMPING;
				justJumped = true;
				AccelerationY(-DoubleJumpHeight);
				m_isJumping = true;
				m_doubleJumpCount++;
				Audio::PlaySound("Player_DoubleJump");   /* PlayerObj.cs line 849 */
				if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayDoubleJumpEffect(Vector2(X(), (float) Bounds().Bottom() + 10));
			}
		}

		/* Code for attacking (PlayerObj.cs line 926): only when no attack
		 * animation is running. */
		if (!IsLogicSetActive() && State != STATE_BLOCKING && State != STATE_TANOOKI && !IsDragon()
		    && Game::GlobalInput.JustPressed(PLAYER_ATTACK))
		{
			if (State == STATE_JUMPING || !m_isTouchingGround)
			{
				/* PlayerObj.cs line 944: holding down attacks downward,
				 * otherwise the standing swing plays in the air */
				if (Game::GlobalInput.Pressed(PLAYER_DOWN1) || Game::GlobalInput.Pressed(PLAYER_DOWN2))
					ExecuteLogicSet(LS_AIR_ATTACK);
				else
					ExecuteLogicSet(LS_STANDING_ATTACK3);
			}
			else
			{
				if (!m_isTouchingGround)
					CurrentSpeed(0);

				if (m_attackCounter > 0)
					m_attackNumber++;
				m_attackCounter = ComboDelay;
				/* The original simplified every combo hit to the same
				 * logic set (PlayerObj.cs line 963). */
				ExecuteLogicSet(LS_STANDING_ATTACK3);
				m_attackNumber = 0;
				m_attackCounter = 0;
			}
		}

		/* Code for casting spells (PlayerObj.cs line 1004). */
		if (m_stats != nullptr && m_stats->hero.spell == SpellType::DragonFireNeo && m_rapidSpellCastDelay <= 0
		    && (Game::GlobalInput.Pressed(PLAYER_ATTACK) || Game::GlobalInput.Pressed(PLAYER_SPELL)))
		{
			/* a breath every 0.2 s while held */
			m_rapidSpellCastDelay = 0.2f;
			CastSpell(false);
		}
		else if (IsDragon() ? Game::GlobalInput.JustPressed(PLAYER_SPELL) || Game::GlobalInput.JustPressed(PLAYER_ATTACK)
		                    : Game::GlobalInput.JustPressed(PLAYER_SPELL) && m_spellCastDelay <= 0)
			CastSpell(false);

		/* Code for blocking (PlayerObj.cs line 756): the upgraded
		 * knight, while the block button is held. */
		if (Game::GlobalInput.Pressed(PLAYER_BLOCK) && CanBlock() && !IsLogicSetActive() && State != STATE_TANOOKI)
		{
			if (CurrentMana >= BlockManaDrain())
			{
				if (m_isTouchingGround)
					CurrentSpeed(0);
				if (State == STATE_FLYING)
				{
					CurrentSpeed(0);
					AccelerationX(0);
					AccelerationY(0);
				}
				State = STATE_BLOCKING;
				if (Game::GlobalInput.JustPressed(PLAYER_BLOCK))
					Audio::PlaySound("Player_Block_Action");
			}
			else if (Game::GlobalInput.JustPressed(PLAYER_BLOCK))
				Audio::PlaySound("Error_Spell");
		}
		else if (State == STATE_BLOCKING)
		{
			/* The block ends with the button (PlayerObj.cs line 780). */
			State = m_isTouchingGround ? STATE_IDLE : m_isFlying ? STATE_FLYING : STATE_JUMPING;
		}

		/* The class powers on the block button (PlayerObj.cs line 1011),
		 * outside the bonus rooms (not ported yet, they are fine). */
		if (Game::GlobalInput.JustPressed(PLAYER_BLOCK))
			CastClassPower();
		if (IsDragon() && (Game::GlobalInput.JustPressed(PLAYER_JUMP1) || Game::GlobalInput.JustPressed(PLAYER_JUMP2)))
			ToggleDragonFlight();   /* line 1089 */

		/* Code for dashing (PlayerObj.cs line 1109). */
		if (m_dashCooldownCounter <= 0
		    && (m_isTouchingGround || (!m_isTouchingGround && m_airDashCount < TotalAirDashes))
		    && State != STATE_BLOCKING && State != STATE_TANOOKI && CanAirDash())
		{
			int dashDir = 0;
			if (Game::GlobalInput.JustPressed(PLAYER_DASHLEFT))
				dashDir = -1;
			else if (Game::GlobalInput.JustPressed(PLAYER_DASHRIGHT))
				dashDir = 1;
			if (dashDir != 0)
			{
				m_airDashCount++;
				State = STATE_DASHING;
				AccelerationYFlag = false;
				m_dashCooldownCounter = DashCoolDown;
				m_dashCounter = DashTime;
				LockControls();
				CurrentSpeed(DashSpeed);
				HeadingX((float) dashDir);
				AccelerationY(0);
				m_activeLS = LS_NONE;   /* Stop the running attack. */
				AnimationDelay(1 / 10.0f);
				if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayDashEffect(Vector2(X(), (float) TerrainBounds().Bottom()), dashDir < 0);
				Audio::PlaySound("Player_Dash");
			}
		}

		/* Code for flying (PlayerObj.cs line 1176) */
		const bool jump = Game::GlobalInput.JustPressed(PLAYER_JUMP1) || Game::GlobalInput.JustPressed(PLAYER_JUMP2);
		if (State == STATE_FLYING || State == STATE_DRAGON)
		{
			if (Game::GlobalInput.Pressed(PLAYER_UP1) || Game::GlobalInput.Pressed(PLAYER_UP2))
				AccelerationY(-TotalMovementSpeed());
			else if (Game::GlobalInput.Pressed(PLAYER_DOWN1) || Game::GlobalInput.Pressed(PLAYER_DOWN2))
				AccelerationY(TotalMovementSpeed());
			else
				AccelerationY(0);
			if (jump && State != STATE_DRAGON)
				StopFlying(STATE_JUMPING);
		}
		else if (jump && !m_isTouchingGround && !justJumped && m_doubleJumpCount >= TotalDoubleJumps && m_dropThroughGroundTimer <= 0
		         && TotalFlightTime > 0 && m_flightCounter > 0 && !IsDragon() && State != STATE_BLOCKING && State != STATE_TANOOKI)
		{
			AccelerationY(0);
			StartFlying(STATE_FLYING);
		}
	}

	if (m_rapidSpellCastDelay > 0)
		m_rapidSpellCastDelay -= elapsedSeconds;
	if (m_isFlying && State != STATE_DRAGON)   /* the dragon flies without limit */
	{
		m_flightCounter -= elapsedSeconds;
		if (m_flightCounter <= 0)
			StopFlying(STATE_JUMPING);
	}
	if (IsDragon() && !IsKilled && CurrentMana < MaxMana())   /* line 1412 */
	{
		m_dragonManaRechargeCounter += elapsedSeconds;
		if (m_dragonManaRechargeCounter >= GameEV::MANA_OVER_TIME_TIC_RATE)
		{
			m_dragonManaRechargeCounter = 0;
			CurrentMana += GameEV::DRAGON_MANAGAIN;
		}
	}
	if (State == STATE_TANOOKI && !Cheats::InfiniteMana)
	{
		m_tanookiDrainCounter += elapsedSeconds;
		if (m_tanookiDrainCounter >= GameEV::MANA_OVER_TIME_TIC_RATE)
		{
			m_tanookiDrainCounter = 0;
			CurrentMana -= GameEV::TANOOKI_ACTIVE_MANA_DRAIN;
			if (CurrentMana <= 0)
				DeactivateTanooki();
		}
	}

	/* PlayerObj.cs line 1359: the counters of the logic-set framework. */
	if (m_attackCounter > 0)
		m_attackCounter -= elapsedSeconds;
	else
		m_attackNumber = 0;

	UpdateLogicSet();

	if (m_dashCooldownCounter > 0)
		m_dashCooldownCounter -= elapsedSeconds;

	if (m_dashCounter > 0)
	{
		m_dashCounter -= elapsedSeconds;
		if (m_dashCounter <= 0 && State != STATE_HURT)
		{
			UnlockControls();
			AccelerationYFlag = true;   /* m_airDashCount: only reset by landing */
		}
	}

	/* PlayerObj.cs line 1400: releasing jump cuts the rise (JumpDeceleration) */
	if (State != STATE_HURT && !m_isTouchingGround && AccelerationY() < 0
	    && ((!Game::GlobalInput.Pressed(PLAYER_JUMP1) && !Game::GlobalInput.Pressed(PLAYER_JUMP2))
	        || (m_activeLS == LS_AIR_ATTACK && !IsAirAttacking)))
		AccelerationY(AccelerationY() + 5000.0f * elapsedSeconds);

	/* PlayerObj.cs line 1335: friction on knockback, then the position. */
	if (AccelerationX() < 0)
		AccelerationX(AccelerationX() + 200.0f * elapsedSeconds);
	else if (AccelerationX() > 0)
		AccelerationX(AccelerationX() - 200.0f * elapsedSeconds);
	X(X() + Heading().X * (CurrentSpeed() * elapsedSeconds));

	/* The footsteps (PlayerObj.cs line 1341) */
	if (State == STATE_WALKING && m_playerLegs != nullptr)
	{
		const bool low = Stats() != nullptr && Stats()->hero.HasTrait(TraitType::Gigantism);
		const bool high = Stats() != nullptr && Stats()->hero.HasTrait(TraitType::Dwarfism);
		const int frame = m_playerLegs->CurrentFrame();
		m_walkDownSound.Update(frame, 4, 0, low ? "Player_WalkDown01_Low" : high ? "Player_WalkDown01_High" : "Player_WalkDown01",
		                       low ? "Player_WalkDown02_Low" : high ? "Player_WalkDown02_High" : "Player_WalkDown02");
		m_walkUpSound.Update(frame, 1, 0, low ? "Player_WalkUp01_Low" : high ? "Player_WalkUp01_High" : "Player_WalkUp01",
		                     low ? "Player_WalkUp02_Low" : high ? "Player_WalkUp02_High" : "Player_WalkUp02");
	}

	UpdatePlayerCollision();
	if (rl_trace())
	{
		static float hurt = 0;
		const float before = hurt;
		hurt = State == STATE_HURT && !IsKilled ? hurt + elapsedSeconds : 0;
		if (before < 2 && hurt >= 2)
			fprintf(stderr, "hero STUCK hurt: ground %d slope %d accY %.0f at %.0f,%.0f\n", (int) m_isTouchingGround, (int) m_wasOnSlope, AccelerationY(), X(), Y());
	}
	/* CharacterObj.CurrentHealth / CurrentMana are clamped to [0, max] */
	if (m_stats != nullptr)
	{
		if (CurrentHealth > MaxHealth()) CurrentHealth = MaxHealth();
		if (Cheats::InfiniteMana || CurrentMana > MaxMana()) CurrentMana = MaxMana();
		if (CurrentMana < 0) CurrentMana = 0;
	}
	/* The spikes (HazardObj, GLOBAL_DAMAGE_WALL): 20% of the base max hp;
	 * ForceInvincible does not protect from them (PlayerObj.cs line 2288) */
	if (m_hazards != nullptr && !IsKilled && State != STATE_HURT && State != STATE_TANOOKI && m_invincibleCounter <= 0)
	{
		Rectangle me = TerrainBounds();
		for (const Hazard &h : *m_hazards)
		{
			Rectangle r((int) h.x, (int) h.y, (int) h.width, (int) h.height);
			if (!me.Intersects(r)) continue;
			/* the spike item: safe on the floor spikes (line 2257) */
			if (m_stats != nullptr && m_stats->SpecialItem == 4 /* SpecialItemType.SpikeImmunity */ && h.y > Y()) continue;
			float base = MaxHealth() - (m_stats != nullptr ? m_stats->LichHealth : 0);
			if (m_stats != nullptr) base /= ClassTotalHPMultiplier(m_stats->hero.classType);
			int damage = (int) (lroundf(base) * GameEV::HAZARD_DAMAGE_PERCENT);
			KillerKind = 4;
			HitPlayer(damage < 1 ? 1 : damage, h.x + h.width * 0.5f);
			break;
		}
	}
	/* UpdateAnimationState only runs when no logic set is active
	 * (PlayerObj.cs line 1392). */
	if (!IsLogicSetActive())
		UpdateAnimationState();
}

void PlayerObj::UpdatePlayerCollision()
{
	/* Simplified port of UpdatePlayerCollision (PlayerObj.cs line 1600):
	 * the original casts a probe rect under the player to find the closest
	 * floor; here we test the terrain under the feet directly. */
	if (m_attachedTerrain == nullptr)
		return;

	Rectangle tb = TerrainBounds();
	Rectangle probe(tb.X + 1, tb.Bottom() - 1, tb.Width > 2 ? tb.Width - 2 : 1, 11);
	bool touching = false;
	bool onOneWay = false;
	const bool noFurniture = Stats() != nullptr && Stats()->hero.HasTrait(TraitType::NoFurniture);
	for (const DS2DEngine::IPhysicsObj *terrain : *m_attachedTerrain)
	{
		if (!terrain->CollidesTop() || !terrain->IsCollidable() || !terrain->Visible())
			continue;
		if (noFurniture && terrain->CollisionTypeTag() == 5) continue;   /* line 1614 */
		Rectangle t = terrain->TerrainBounds();
		if (!probe.Intersects(t))
			continue;
		/* New logic for determining whether you should fall through a
		 * one-way (PlayerObj.cs line 1739). */
		if (m_dropThroughGroundTimer > 0 && !terrain->CollidesBottom())
			continue;
		if (!terrain->CollidesBottom() && (State == STATE_FLYING || State == STATE_DRAGON))
			continue;   /* flight does not land on one-ways (line 1627) */
		touching = true;
		onOneWay = !terrain->CollidesBottom();
		break;
	}

	/* The 45 degree ramps (rotated CollHullObj; PlayerObj.cs moves the
	 * player out of rotated boxes along the slope): the top surface is
	 * y = corner.y + |x - corner.x| between the two upper edges. The feet
	 * are put back on it from inside, or kept on it when walking down. */
	bool onSlope = false;
	if (m_slopes != nullptr && AccelerationY() >= 0)   /* ramps stay solid when dropping through a platform */
	{
		const float k = 0.70710678f;
		float left = (float) tb.X, right = (float) tb.Right(), fy = (float) tb.Bottom();
		for (const Slope &sl : *m_slopes)
		{
			float x0 = sl.x - sl.height * k, x1 = sl.x + sl.width * k;
			if (right < x0 || left > x1)
				continue;
			/* The box rests on its uphill corner (the rotated MTD), the
			 * highest point of the ramp under it */
			float cx = sl.x < left ? left : sl.x > right ? right : sl.x;
			if (cx < x0) cx = x0;
			if (cx > x1) cx = x1;
			float surface = sl.y + fabsf(cx - sl.x);
			if (fy < surface - 14 || fy > surface + 40)
			{
				if (rl_trace() && m_wasOnSlope && fy > surface + 40 && fy < surface + 200)
					fprintf(stderr, "ramp: lost, feet %.0f under the surface %.0f (x %.0f, ramp %.0f,%.0f) accY %.0f\n", fy, surface, cx, sl.x, sl.y, AccelerationY());
				continue;
			}
			Y(Y() + surface - fy);
			AccelerationY(0);
			touching = true;
			onSlope = true;
			onOneWay = false;
			break;
		}
	}

	m_wasOnSlope = onSlope;
	if (touching && State != STATE_DRAGON)
	{
		/* Player just landed (PlayerObj.cs line 1753). A hurt hero counts too
		 * when the hit did not lift him off the ground (a low ceiling, a
		 * weak knockback): only landing ends that state, he would stay
		 * frozen for good */
		if (!m_isTouchingGround || (State == STATE_HURT && AccelerationY() >= 0))
		{
			/* PlayerObj.cs line 1774: a hurt hero turns invincible as he
			 * lands, an air attack is cancelled, the knockback stops */
			if (State == STATE_HURT)
				m_invincibleCounter = InvincibilityTime();
			NumAirBounces = 0;
			if (IsAirAttacking)
			{
				IsAirAttacking = false;
				m_activeLS = LS_NONE;
				m_lsStep = 0;
				AnimationDelay(1 / 10.0f);
			}
			AccelerationX(0);
			m_flightCounter = TotalFlightTime;   /* line 1786 */
			m_isFlying = false;
			DisableGravityFlag = false;
			if (State == STATE_TANOOKI)
				CurrentSpeed(0);
			/* Reset any jumping states, i.e. air jump, air dash, etc. */
			m_isJumping = false;
			m_doubleJumpCount = 0;
			m_airDashCount = 0;
			if (State != STATE_BLOCKING && State != STATE_TANOOKI && State != STATE_DASHING)
				State = STATE_IDLE;

		}
		/* Code for dropping through ground (PlayerObj.cs line 1812):
		 * Down + Jump on a platform open underneath, or Down alone with the quick drop */
		m_onOneWay = onOneWay;
		bool down = Game::GlobalInput.Pressed(PLAYER_DOWN1) || Game::GlobalInput.Pressed(PLAYER_DOWN2);
		bool jumpJustPressed = Game::GlobalInput.JustPressed(PLAYER_JUMP1) || Game::GlobalInput.JustPressed(PLAYER_JUMP2);
		bool quickDrop = Game::GameConfig.QuickDrop && (Game::GlobalInput.JustPressed(PLAYER_DOWN1) || Game::GlobalInput.JustPressed(PLAYER_DOWN2));
		if (((down && jumpJustPressed) || quickDrop) && onOneWay && !ControlsLocked && State != STATE_TANOOKI
		    && State != STATE_BLOCKING && State != STATE_DASHING && m_dropThroughGroundTimer <= 0)
		{
			AccelerationY(0);
			Y(Y() + 15.0f);   /* must be 1 larger than the ground probe */
			m_isTouchingGround = false;
			m_isJumping = true;
			m_dropThroughGroundTimer = m_dropThroughGroundDuration;
			return;
		}
		if (m_isTouchingGround == false && m_dropThroughGroundTimer <= 0)
			m_isTouchingGround = true;
		/* Line 1755: just landed */
		if (m_isTouchingGround && (State == STATE_JUMPING || State == STATE_FLYING || State == STATE_HURT))
		{
			if (m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Gigantism))
			{
				Audio::PlaySound("Player_Land_Low");
				if (AccelerationY() > 1400)
				{
					Audio::PlaySound("TowerLand");
					if (m_levelScreen != nullptr)
						for (int x : { TerrainBounds().Left(), TerrainBounds().X + TerrainBounds().Width / 2, TerrainBounds().Right() })
							m_levelScreen->Effects().DisplayDustEffect(Vector2((float) x, (float) Bounds().Bottom()));
				}
			}
			else
				Audio::PlaySound(m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Dwarfism) ? "Player_Land_High" : "Player_Land");
		}
	}
	else
		m_isTouchingGround = false;
}

void PlayerObj::PlayAttackSound()
{
	/* PlayerObj.cs line 2139: an effort now and then, and the blade, lower
	 * or higher with the gonad traits */
	const bool low = m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Hypergonadism);
	const bool high = m_stats != nullptr && m_stats->hero.HasTrait(TraitType::Hypogonadism);
	const uint8_t cls = m_stats != nullptr ? m_stats->hero.classType : 0;
	if (m_stats != nullptr && m_stats->hero.isFemale)
		Audio::PlaySound({ "Player_Female_Effort_03", "Player_Female_Effort_04", "Player_Female_Effort_05", "Player_Female_Effort_06",
		                   "Player_Female_Effort_07", "Blank", "Blank", "Blank" });
	else
		Audio::PlaySound({ "Player_Male_Effort_01", "Player_Male_Effort_02", "Player_Male_Effort_04", "Player_Male_Effort_05",
		                   "Player_Male_Effort_07", "Blank", "Blank", "Blank" });
	if (cls == ClassType::SpellSword || cls == ClassType::SpellSword2)
		Audio::PlaySound("Player_Attack_Sword_Spell_01", "Player_Attack_Sword_Spell_02", "Player_Attack_Sword_Spell_03");
	else if (!IsAirAttacking)
		Audio::PlaySound(low ? "Player_Attack01_Low" : high ? "Player_Attack01_High" : "Player_Attack01",
		                 low ? "Player_Attack02_Low" : high ? "Player_Attack02_High" : "Player_Attack02");
	else
		Audio::PlaySound(low ? "Player_AttackDown01_Low" : high ? "Player_AttackDown01_High" : "Player_AttackDown01",
		                 low ? "Player_AttackDown02_Low" : high ? "Player_AttackDown02_High" : "Player_AttackDown02");
}

void PlayerObj::RoomTransitionReset()
{
	/* PlayerObj.cs line 2504 */
	m_timeStopCast = false;
	ShoutMagnitude = 3;
	m_translocatorActive = false;
}

void PlayerObj::ShowColours()
{
	for (int i = 0; i < NumChildren(); i++)
		GetChildAt(i)->TextureColor(m_blinkCounter > 0 ? m_blinkColour : i <= PlayerPart::Light && State != STATE_TANOOKI ? m_partColour[i] : Color(255, 255, 255));
}

void PlayerObj::Blink(Color colour, float blinkTime)
{
	m_blinkColour = colour;
	m_blinkCounter = blinkTime;
}

/* ---------------------------------------------------------------------------
 * The real stats (PlayerObj.cs): the class multipliers (lines 4116+),
 * the base values of InitializeEV (lines 219-263: BaseHealth 100,
 * BaseMana 100, MinDamage/MaxDamage 25, BaseMagicDamage 25, gains per
 * level 0) and the sums over the skills, the equipment and the bonus
 * drops. Game.PlayerStats is m_stats here.
 * ------------------------------------------------------------------------ */

static float ClassDamageGivenMultiplier(uint8_t klass)
{
	using namespace ClassType;
	switch (klass)
	{
	case Barbarian: case Barbarian2: return PlayerEV::BARBARIAN_DAMAGE_MOD;
	case Wizard: case Wizard2: return PlayerEV::MAGE_DAMAGE_MOD;
	case SpellSword: case SpellSword2: return PlayerEV::SPELLSWORD_DAMAGE_MOD;
	case Banker: case Banker2: return PlayerEV::BANKER_DAMAGE_MOD;
	case Ninja: case Ninja2: return PlayerEV::NINJA_DAMAGE_MOD;
	case Assassin: case Assassin2: return PlayerEV::ASSASSIN_DAMAGE_MOD;
	case Lich: case Lich2: return PlayerEV::LICH_DAMAGE_MOD;
	default: return PlayerEV::KNIGHT_DAMAGE_MOD;
	}
}

static float ClassMagicDamageGivenMultiplier(uint8_t klass)
{
	using namespace ClassType;
	switch (klass)
	{
	case Wizard: case Wizard2: return PlayerEV::MAGE_MAGICDAMAGE_MOD;
	case Lich: case Lich2: return PlayerEV::LICH_MAGICDAMAGE_MOD;
	default: return 1.0f;
	}
}

static float ClassTotalHPMultiplier(uint8_t klass)
{
	using namespace ClassType;
	switch (klass)
	{
	case Wizard: case Wizard2: return PlayerEV::MAGE_HEALTH_MOD;
	case Banker: case Banker2: return PlayerEV::BANKER_HEALTH_MOD;
	case Barbarian: case Barbarian2: return PlayerEV::BARBARIAN_HEALTH_MOD;
	case Ninja: case Ninja2: return PlayerEV::NINJA_HEALTH_MOD;
	case Assassin: case Assassin2: return PlayerEV::ASSASSIN_HEALTH_MOD;
	case SpellSword: case SpellSword2: return PlayerEV::SPELLSWORD_HEALTH_MOD;
	case Lich: case Lich2: return PlayerEV::LICH_HEALTH_MOD;
	case Dragon: return PlayerEV::DRAGON_HEALTH_MOD;
	case Traitor: return PlayerEV::TRAITOR_HEALTH_MOD;
	default: return 1.0f;
	}
}

static float ClassTotalMPMultiplier(uint8_t klass)
{
	using namespace ClassType;
	switch (klass)
	{
	case Wizard: case Wizard2: return PlayerEV::MAGE_MANA_MOD;
	case Banker: case Banker2: return PlayerEV::BANKER_MANA_MOD;
	case Barbarian: case Barbarian2: return PlayerEV::BARBARIAN_MANA_MOD;
	case Ninja: case Ninja2: return PlayerEV::NINJA_MANA_MOD;
	case Assassin: case Assassin2: return PlayerEV::ASSASSIN_MANA_MOD;
	case SpellSword: case SpellSword2: return PlayerEV::SPELLSWORD_MANA_MOD;
	case Lich: case Lich2: return PlayerEV::LICH_MANA_MOD;
	case Dragon: return PlayerEV::DRAGON_MANA_MOD;
	case Traitor: return PlayerEV::TRAITOR_MANA_MOD;
	default: return 1.0f;
	}
}

int PlayerObj::TotalDamage() const
{
	/* PlayerObj.cs line 3561: (RandomDamage + the attack skills) times
	 * the class multiplier; RandomDamage (line 3621) is the base 25
	 * (MinDamage == MaxDamage) plus the equipment, the strength drops
	 * and the per-level gain (0). */
	if (m_stats == nullptr)
		return 25;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int damageDealt = (int) ((25 + equip.damage
	                         + m_stats->BonusStrength * GameEV::ITEM_STAT_STRENGTH_AMOUNT
	                         + m_stats->skills.ModifierAmount(Skills::SkillType::Attack_Up)
	                         + m_stats->skills.ModifierAmount(Skills::SkillType::Damage_Up_Final))
	                         * ClassDamageGivenMultiplier(m_stats->hero.classType));
	/* TotalAirAttackDamageMod (line 3576): half, plus Down_Strike_Up per
	 * chained bounce, at most full */
	if (IsAirAttacking)
	{
		float mod = 0.5f + m_stats->skills.ModifierAmount(Skills::SkillType::Down_Strike_Up) * NumAirBounces;
		damageDealt = (int) (damageDealt * (mod > 1 ? 1 : mod));
	}
	if (damageDealt < 1)
		damageDealt = 1;
	return damageDealt;
}

float PlayerObj::InvincibilityTime() const
{
	return BaseInvincibilityTime + (m_stats != nullptr ? m_stats->skills.ModifierAmount(Skills::SkillType::Invuln_Time_Up) : 0);
}

int PlayerObj::TotalMagicDamage() const
{
	/* PlayerObj.cs line 3589. */
	if (m_stats == nullptr)
		return 25;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int intelligence = (int) ((25
	                           + m_stats->skills.ModifierAmount(Skills::SkillType::Magic_Damage_Up)
	                           + equip.magic
	                           + m_stats->BonusMagic * GameEV::ITEM_STAT_MAGIC_AMOUNT)
	                           * ClassMagicDamageGivenMultiplier(m_stats->hero.classType));
	if (intelligence < 1)
		intelligence = 1;
	return intelligence;
}

float PlayerObj::TotalArmor() const
{
	/* PlayerObj.cs line 4045. */
	if (m_stats == nullptr)
		return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	return m_stats->skills.ModifierAmount(Skills::SkillType::Armor_Up)
	     + m_stats->BonusDefense * GameEV::ITEM_STAT_ARMOR_AMOUNT
	     + equip.armor;
}

float PlayerObj::MaxHealth() const
{
	/* PlayerObj.cs line 3670: (100 + equipment health + the health
	 * skills) times the class multiplier, plus the Lich health. The
	 * Dextrocardia trait swaps it with MaxMana (line 3673): the two
	 * formulas below never call each other, so no recursion. */
	if (m_stats == nullptr)
		return 100;
	if (m_stats->hero.HasTrait(TraitType::Dextrocardia))
	{
		/* The mana formula. */
		Equipment::Totals equip = m_stats->equipment.ComputeTotals();
		int maxMana = (int) ((100 + equip.mana
		                     + m_stats->BonusMana * GameEV::ITEM_STAT_MAXMP_AMOUNT
		                     + m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up)
		                     + m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up_Final))
		                     * ClassTotalMPMultiplier(m_stats->hero.classType))
		                  + m_stats->LichMana;
		if (maxMana < 1)
			maxMana = 1;
		return maxMana;
	}
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int maxHealth = (int) ((100 + equip.health
	                       + m_stats->BonusHealth * GameEV::ITEM_STAT_MAXHP_AMOUNT
	                       + m_stats->skills.ModifierAmount(Skills::SkillType::Health_Up)
	                       + m_stats->skills.ModifierAmount(Skills::SkillType::Health_Up_Final))
	                       * ClassTotalHPMultiplier(m_stats->hero.classType) * m_stats->LichHealthMod + 0.5f)   /* x LichHealthMod, rounded */
	                  + m_stats->LichHealth;
	if (maxHealth < 1)
		maxHealth = 1;
	return maxHealth;
}

float PlayerObj::MaxMana() const
{
	/* PlayerObj.cs line 3631 (Dextrocardia swaps it with MaxHealth: the
	 * health formula, never a call back into MaxHealth). */
	if (m_stats == nullptr)
		return 100;
	if (m_stats->hero.HasTrait(TraitType::Dextrocardia))
	{
		Equipment::Totals equip = m_stats->equipment.ComputeTotals();
		int maxHealth = (int) ((100 + equip.health
		                       + m_stats->BonusHealth * GameEV::ITEM_STAT_MAXHP_AMOUNT
		                       + m_stats->skills.ModifierAmount(Skills::SkillType::Health_Up)
		                       + m_stats->skills.ModifierAmount(Skills::SkillType::Health_Up_Final))
		                       * ClassTotalHPMultiplier(m_stats->hero.classType) * m_stats->LichHealthMod + 0.5f)   /* x LichHealthMod, rounded */
		                  + m_stats->LichHealth;
		if (maxHealth < 1)
			maxHealth = 1;
		return maxHealth;
	}
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int maxMana = (int) ((100 + equip.mana
	                     + m_stats->BonusMana * GameEV::ITEM_STAT_MAXMP_AMOUNT
	                     + m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up)
	                     + m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up_Final))
	                     * ClassTotalMPMultiplier(m_stats->hero.classType))
	                    + m_stats->LichMana;
	if (maxMana < 1)
		maxMana = 1;
	return maxMana;
}

int PlayerObj::MaxWeight() const
{
	/* PlayerObj.cs line 3838: the base weight plus the Equip_Up skills
	 * plus the weight drops (EquipmentSystem::MaxWeight). */
	if (m_stats == nullptr)
		return Equipment::EquipmentSystem::MaxWeight(
			60, 0, 0, 0, GameEV::ITEM_STAT_WEIGHT_AMOUNT);
	return Equipment::EquipmentSystem::MaxWeight(
		60,
		m_stats->skills.ModifierAmount(Skills::SkillType::Equip_Up),
		m_stats->skills.ModifierAmount(Skills::SkillType::Equip_Up_Final),
		m_stats->BonusWeight, GameEV::ITEM_STAT_WEIGHT_AMOUNT);
}

void PlayerObj::HitPlayer(int damage, float attackerX, IPhysicsObj *attacker)
{
	if (Cheats::GodMode) return;
	if (rl_trace()) fprintf(stderr, "hero hit: %d (kind %d %s) at %.0f,%.0f from %.0f\n", damage, KillerKind, KillerName.c_str(), X(), Y(), attackerX);
	/* PlayerObj.cs line 2252; the callers check what cannot hurt him */
	const bool hasStats = m_stats != nullptr, hasLevel = m_levelScreen != nullptr;
	auto popup = [&](const char *text, uint32_t colour) { if (hasLevel) m_levelScreen->AddPopup(text, X(), (float) Bounds().Top(), colour); };
	char buf[64];
	Blink(Color(255, 0, 0), 0.1f);
	if (hasLevel) m_levelScreen->Effects().DisplayPlayerImpactEffect(Position());
	AccelerationYFlag = true;   /* in case the acceleration was disabled (dash) */
	UnlockControls();

	/* line 2296: the armour (TotalDamageReduc = armour /
	 * (ARMOR_DIVIDER + armour)); ClassDamageTakenMultiplier is always 1 */
	const float armor = TotalArmor();
	if (armor > 0)
		damage = (int) (damage - damage * armor / (GameEV::ARMOR_DIVIDER + armor));
	if (damage < 0 || (hasStats && !m_stats->TutorialComplete)) damage = 0;
	CurrentHealth -= damage;
	if (attacker != nullptr && CurrentHealth > 0)
	{
		const int back = (int) (damage * TotalDamageReturn());
		if (back > 0) attacker->ReturnDamage(back);
	}
	m_isJumping = false;
	m_isFlying = false;   /* line 2330 */
	DisableGravityFlag = false;

	/* Tourettes (line 2335): a swearing bubble for 1 s */
	if (hasStats && m_stats->hero.HasTrait(TraitType::Tourettes))
	{
		if (m_swearBubble == nullptr)
		{
			m_swearBubble = new SpriteObj("SwearBubble1_Sprite");
			m_swearBubble->Flip(SpriteEffects::FlipHorizontally);
		}
		m_swearBubble->ChangeSprite("SwearBubble" + std::to_string(1 + rand() % 4) + "_Sprite");
		m_swearBubbleCounter = 1;
	}
	/* line 2343: the attack in progress stops, the invincibility starts
	 * on landing (line 1774) */
	State = STATE_HURT;
	m_activeLS = LS_NONE;
	m_lsStep = 0;
	IsAirAttacking = false;
	AnimationDelay(1 / 10.0f);
	CurrentSpeed(0);
	UpdateAnimationState();
	float knockbackMod = 1;
	if (hasStats && m_stats->hero.HasTrait(TraitType::Ectomorph))
		knockbackMod = GameEV::TRAIT_ECTOMORPH;
	if (hasStats && m_stats->hero.HasTrait(TraitType::Endomorph))
		knockbackMod = GameEV::TRAIT_ENDOMORPH;
	AccelerationX((attackerX > X() ? -KnockBack.X : KnockBack.X) * knockbackMod);
	AccelerationY(-KnockBack.Y * knockbackMod);

	if (CurrentHealth <= 0)
	{
		m_blinkCounter = 0;   /* CharacterObj.Kill; the screens show him as he is */
		ShowColours();
		/* line 2371: the Revive item (25% hp, used up), then the Death
		 * Defy skill's roll (10% hp) before dying */
		const bool revive = hasStats && m_stats->SpecialItem == SpecialItemType::Revive;
		if (revive || (hasStats && rand() % 100 + 1 <= (int) (m_stats->skills.ModifierAmount(Skills::SkillType::Death_Dodge) * 100)))
		{
			CurrentHealth = (float) (int) (MaxHealth() * (revive ? 0.25f : 0.1f));
			if (revive) m_stats->SpecialItem = SpecialItemType::None;
			m_invincibleCounter = InvincibilityTime();
			DeathDefied = true;
		}
		else if (ChallengeMode)
		{
			CurrentHealth = 1;
			ChallengeLost = true;
			m_invincibleCounter = 5;   /* until the room kicks him out */
		}
		else
		{
			CurrentHealth = 0;
			IsKilled = true;
			LockControls();
		}
	}

	/* The Hypochondriac sees a hugely inflated number (line 2407) */
	snprintf(buf, sizeof(buf), "%d", hasStats && m_stats->hero.HasTrait(TraitType::Hypochondriac) ? damage * 100 + rand() % 98 + 1 : damage);
	popup(buf, 0xFFFF0000u);
	/* Hedgehog's Curse (line 2413): a quarter of the gold scatters
	 * around, 50 coins at most */
	if (hasStats && hasLevel && m_stats->SpecialItem == SpecialItemType::LoseCoins)
	{
		int coins = (int) (m_stats->Gold * 0.25f / ItemDropType::CoinAmount);
		if (coins > 50) coins = 50;
		const int gold = (int) (coins * ItemDropType::CoinAmount * (1 + TotalGoldBonus()) * (m_stats->HasArchitectFee ? GameEV::ARCHITECT_FEE : 1));
		m_stats->Gold -= gold;
		for (int i = 0; i < coins; i++)
			m_levelScreen->DropItemWide(Position(), ItemDropType::Coin, (float) ItemDropType::CoinAmount);
		if (gold > 0)
		{
			snprintf(buf, sizeof(buf), "-%d %s", gold, Text::Loc::Get("LOC_ID_PLAYER_OBJ_1"));
			popup(buf, 0xFFFFFF00u);
		}
	}
	/* the injury cues (male or female), whatever comes of it */
	if (hasStats && m_stats->hero.isFemale)
		Audio::PlaySound({ "Player_Female_Damage_03", "Player_Female_Damage_04", "Player_Female_Damage_05", "Player_Female_Damage_06", "Player_Female_Damage_07" });
	else
		Audio::PlaySound({ "Player_Male_Injury_01", "Player_Male_Injury_02", "Player_Male_Injury_03", "Player_Male_Injury_04", "Player_Male_Injury_05",
		                   "Player_Male_Injury_06", "Player_Male_Injury_07", "Player_Male_Injury_08", "Player_Male_Injury_09", "Player_Male_Injury_10" });
	Audio::PlaySound({ "EnemyHit1", "EnemyHit2", "EnemyHit3", "EnemyHit4", "EnemyHit5", "EnemyHit6" });
}

void PlayerObj::CollisionResponse(CollisionBox *thisBox, CollisionBox *otherBox, int collisionResponseType)
{
	/* The Energon's shots: answered with the right move, they go back */
	if (collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT
	    || collisionResponseType == Consts::COLLISIONRESPONSE_SECONDBOXHIT)
	{
		IPhysicsObj *otherParent = otherBox->PhysicsParent();
		if (otherParent != nullptr && otherParent->CollisionTypeTag() == 3)
		{
			if (otherParent->Reflect(thisBox->Type(), IsAirAttacking, State == STATE_BLOCKING))
				return;
			/* EnergonProjectileObj.cs line 60: an Energon shot never
			 * damages the hero - a body touch without the matching
			 * move (sword, block, down strike) just spends it */
			if (otherParent->IsSpellProjectile() && thisBox->Type() == Consts::BODY_HITBOX)
			{
				ProjectileObj *shot = static_cast<ProjectileObj *>(otherParent);
				if (shot->EnergonType >= 0)
				{
					shot->RunDestroyAnimation(true);
					return;
				}
			}
		}
	}
	/* The statue has no body to hit: only the bosses hurt it, by its own
	 * weapon box (EnemyObj_Blob.cs line 785 and the other three) */
	if (State == STATE_TANOOKI && thisBox->Type() == Consts::WEAPON_HITBOX && m_invincibleCounter <= 0 && !ForceInvincible
	    && (collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT
	        || collisionResponseType == Consts::COLLISIONRESPONSE_SECONDBOXHIT))
	{
		IPhysicsObj *otherParent = otherBox->PhysicsParent();
		bool boss = false;
		if (otherParent != nullptr && otherParent->CollisionTypeTag() == 3 && !otherParent->IsSpellProjectile())
		{
			const std::string *killer = otherParent->KillerName(boss);
			if (boss)
			{
				KillerKind = 2;
				KillerName = killer != nullptr ? *killer : "";
				if (!otherParent->OfDeadBoss()) HitPlayer(otherParent->DealsDamage(), otherParent->CentreX(), otherParent);
				return;
			}
		}
	}
	/* PlayerObj.cs line 2053: an enemy weapon touching the player's body
	 * hits (blocking comes with the Knight2 class). */
	if (thisBox->Type() == Consts::BODY_HITBOX && otherBox->Type() == Consts::WEAPON_HITBOX
	    && (collisionResponseType == Consts::COLLISIONRESPONSE_FIRSTBOXHIT
	        || collisionResponseType == Consts::COLLISIONRESPONSE_SECONDBOXHIT))
	{
		IPhysicsObj *otherParent = otherBox->PhysicsParent();
		const int otherTag = otherParent != nullptr ? otherParent->CollisionTypeTag() : 0;
		if ((otherTag == 3 || otherTag == 4 || otherTag == 10) /* ENEMY, ENEMYWALL, GLOBAL_DAMAGE_WALL */
		    && State != STATE_HURT && m_invincibleCounter <= 0)
		{
			/* PlayerObj.cs line 2268: he catches his own boomerang and
			 * bouncing balls */
			if (otherParent->IsSpellProjectile()
			    && (otherParent->ProjectileSpell() == SpellType::Bounce || otherParent->ProjectileSpell() == SpellType::Boomerang))
			{
				ProjectileObj *shot = static_cast<ProjectileObj *>(otherParent);
				shot->KillProjectile();
				if (m_levelScreen != nullptr)
					m_levelScreen->Effects().SpellCastEffect(shot->Position(), CDGMath::AngleBetweenPts(Position(), shot->Position()), false);
				return;
			}
			if (otherParent->IsHallucination())   /* IsDemented */
				return;
			/* PlayerObj.cs line 2065: the upgraded knight blocks
			 * projectiles while he has mana. */
			if (State == STATE_BLOCKING && (CurrentMana > 0 || m_blockInvincibleCounter > 0))
			{
				if (m_blockInvincibleCounter <= 0)
				{
					CurrentMana -= BlockManaDrain();
					m_blockInvincibleCounter = BlockInvincibleTime;
					char buf[32];
					snprintf(buf, sizeof(buf), "-%d %s", (int) GameEV::KNIGHT_BLOCK_DRAIN, Text::Loc::Get("LOC_ID_SKILL_SCREEN_15"));
					if (m_levelScreen != nullptr)
						m_levelScreen->AddPopup(buf, X(), (float) Bounds().Top(),
						                        0xFF87CEEBu);
				}
				Audio::PlaySound("Player_Block");
				if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayBlockImpactEffect(ImpactEffectPool::ImpactPoint(thisBox->AbsRect(), otherBox->AbsRect()), Vector2(1, 1));
				/* line 2067: pushed back all the same */
				CurrentSpeed(0);
				AccelerationX(otherParent->CentreX() > X() ? -KnockBack.X : KnockBack.X);
				AccelerationY(-KnockBack.Y);
				Blink(Color(173, 216, 230), 0.1f);
				otherParent->OnEnemyHit();   /* a blocked shot is spent */
				return;
			}
			if (m_invincibleCounter <= 0 && !ForceInvincible)
			{
				bool boss = false;
				const std::string *killer = otherParent->KillerName(boss);
				KillerKind = killer == nullptr ? 0 : killer->empty() ? 3 : boss ? 2 : 1;
				KillerName = killer != nullptr ? *killer : "";
				/* not by a boss killed at the same moment (line 2273) */
				if (!otherParent->OfDeadBoss()) HitPlayer(otherParent->DealsDamage(), otherParent->CentreX(), otherParent);
				otherParent->OnEnemyHit();   /* the shot that hit dies (DestroysWithEnemy) */
			}
			return;
		}
	}

	if (collisionResponseType == Consts::COLLISIONRESPONSE_TERRAIN)
	{
		/* PlayerObj.cs line 1973: only walls stop the hero (WALL,
		 * WALL_FOR_PLAYER, ENEMYWALL/the port's damage walls), never the
		 * terrain boxes of the enemies or of the loot */
		IPhysicsObj *wall = otherBox->PhysicsParent();
		int tag = wall != nullptr ? wall->CollisionTypeTag() : 1;
		if (tag != 1 && tag != 4 && tag != 5 && tag != 10)
			return;
		/* PlayerObj.cs line 1967: no standing on the bookcases without furniture */
		if (tag == 5 && wall->IsStatic() && Stats() != nullptr && Stats()->hero.HasTrait(TraitType::NoFurniture))
			return;
		/* PlayerObj.cs line 1985: the platforms open underneath (one-ways)
		 * let the hero drop through them, jump up through them, and do
		 * not catch him from below */
		IPhysicsObj *other = otherBox->PhysicsParent();
		if (other != nullptr && other->CollidesTop() && !other->CollidesBottom())
		{
			if (m_dropThroughGroundTimer > 0 || State == STATE_FLYING || State == STATE_DRAGON)
				return;
			/* not from above: the feet were already under its top last frame
			 * (jumping up through it, or it is at waist height) */
			Rectangle theirs = other->TerrainBounds();
			float moved = TerrainBounds().Bottom() - m_prevBottom;   // > 100 in a frame: a teleport
			if (m_prevBottom > theirs.Top() + 10 && moved < 100 && moved > -100)
				return;
		}
		PhysicsObjContainer::CollisionResponse(thisBox, otherBox, collisionResponseType);
	}
}

void PlayerObj::UpdateAnimationState()
{
	/* PlayerObj.cs line 1502 (UpdateAnimationState). */
	switch (State)
	{
	case STATE_TANOOKI:
		if (SpriteName() != "Tanooki_Character")
			ChangeSprite("Tanooki_Character");
		break;
	case STATE_IDLE:
		if (SpriteName() != "PlayerIdle_Character")
			ChangeSprite("PlayerIdle_Character");
		if (!IsAnimating())
			PlayAnimation(true);
		break;
	case STATE_WALKING:
		if (SpriteName() != "PlayerWalking_Character")
			ChangeSprite("PlayerWalking_Character");
		if (!IsAnimating())
			PlayAnimation(true);
		break;
	case STATE_FLYING:
	case STATE_DRAGON:
	case STATE_JUMPING:
		if (AccelerationY() <= 0)
		{
			if (SpriteName() != "PlayerJumping_Character")
				ChangeSprite("PlayerJumping_Character");
		}
		else if (AccelerationY() > 0)
		{
			if (SpriteName() != "PlayerFalling_Character")
				ChangeSprite("PlayerFalling_Character");
		}
		if (!IsAnimating())
			PlayAnimation(true);
		break;
	case STATE_HURT:
		if (SpriteName() != "PlayerHurt_Character")
			ChangeSprite("PlayerHurt_Character");
		if (IsAnimating())
			StopAnimation();
		break;
	case STATE_DASHING:
		/* PlayerObj.cs line 1548: the dash sprite depends on the facing
		 * versus the dash direction (front dash = toward the camera). */
		if (HeadingX() < 0 && Flip() == SpriteEffects::None)
		{
			if (SpriteName() != "PlayerDash_Character")
				ChangeSprite("PlayerDash_Character");
		}
		else if (HeadingX() < 0 && Flip() == SpriteEffects::FlipHorizontally)
		{
			if (SpriteName() != "PlayerFrontDash_Character")
				ChangeSprite("PlayerFrontDash_Character");
		}
		else if (HeadingX() > 0 && Flip() == SpriteEffects::None)
		{
			if (SpriteName() != "PlayerFrontDash_Character")
				ChangeSprite("PlayerFrontDash_Character");
		}
		else if (HeadingX() > 0 && Flip() == SpriteEffects::FlipHorizontally)
		{
			if (SpriteName() != "PlayerDash_Character")
				ChangeSprite("PlayerDash_Character");
		}
		if (!IsAnimating())
			PlayAnimation(false);
		break;
	case STATE_BLOCKING:
		/* The default knight cannot block (CanBlock is Knight2 only). */
		if (SpriteName() != "PlayerBlock_Character")
		{
			ChangeSprite("PlayerBlock_Character");
			PlayAnimation(false);
		}
		break;
	default:
		break;
	}
}

void PlayerObj::CastSpell(bool activateSecondary, bool megaSpell)
{
	/* PlayerObj.cs line 2621 (CastSpell). The spell book UI, the spell
	 * icons and the impact effects are not ported yet. */
	if (m_stats == nullptr || m_levelScreen == nullptr)
		return;
	uint8_t spellType = m_stats->hero.spell;

	ProjectileData projData = SpellEV::GetProjData(spellType, this);
	projData.Damage = (int) (TotalMagicDamage() * SpellEV::GetDamageMultiplier(spellType));

	int manaCost = (int) (SpellEV::GetManaCost(spellType)
	                       * (1 - m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Cost_Down)));
	if (CurrentMana >= manaCost)
	{
		m_spellCastDelay = 0.5f;
		/* The Savant trait rerolls the spell every cast
		 * (PlayerObj.cs line 2644). */
		if (m_stats->hero.HasTrait(TraitType::Savant) && m_stats->hero.classType != ClassType::Dragon
		    && m_stats->hero.classType != ClassType::Traitor && !m_levelScreen->InCarnivalRoom())
		{
			/* The next one: this cast keeps the spell he had */
			std::vector<uint8_t> spellList = Lineage::Generator::GetSpellList(m_stats->hero.classType);
			std::vector<uint8_t> allowed;
			for (uint8_t next : spellList)
				if (next != SpellType::Translocator && next != SpellType::TimeStop && next != SpellType::DamageShield)
					allowed.push_back(next);
			if (!allowed.empty()) m_stats->hero.spell = allowed[rand() % allowed.size()];
		}
	}

	float altX = SpellEV::GetXValue(spellType);
	float altY = SpellEV::GetYValue(spellType);

	if (megaSpell)
	{
		/* The SpellSword's mega spells (PlayerObj.cs line 2655). */
		manaCost = (int) (manaCost * GameEV::SPELLSWORD_MANACOST_MOD);
		projData.Scale = Vector2(projData.Scale.X * GameEV::SPELLSWORD_SPELL_SCALE,
		                         projData.Scale.Y * GameEV::SPELLSWORD_SPELL_SCALE);
		projData.Damage = (int) (projData.Damage * GameEV::SPELLSWORD_SPELLDAMAGE_MOD);
	}

	if (CurrentMana < manaCost)
		Audio::PlaySound("Error_Spell");
	else if (spellType != SpellType::Translocator && spellType != SpellType::Nuke
	         && !m_damageShieldCast && manaCost > 0)
	{
		char buf[32];
		snprintf(buf, sizeof(buf), "-%d %s", manaCost, Text::Loc::Get("LOC_ID_SKILL_SCREEN_15"));
		m_levelScreen->AddPopup(buf, X(), (float) Bounds().Top(), 0xFF87CEEBu);
	}

	/* The Ambilevous trait mirrors the spell (PlayerObj.cs line 2669). */
	bool ambilevous = m_stats->hero.HasTrait(TraitType::Ambilevous);
	if (spellType != SpellType::Bounce && spellType != SpellType::DamageShield
	    && ambilevous)
		projData.SourceAnchor = Vector2(-projData.SourceAnchor.X, projData.SourceAnchor.Y);

	auto portal = [&](const ProjectileObj *proj)
	{
		float angle = spellType == SpellType::Close ? 90 : ambilevous ? -proj->Rotation() : proj->Rotation();
		m_levelScreen->Effects().SpellCastEffect(proj->Position(), angle, megaSpell);
	};
	switch (spellType)
	{
	case SpellType::Dagger:
	case SpellType::Axe:
	case SpellType::TimeBomb:
	case SpellType::Close:
	case SpellType::DualBlades:
	case SpellType::DragonFire:
	case SpellType::DragonFireNeo:
		if (CurrentMana >= manaCost && !activateSecondary)
		{
			if (spellType == SpellType::DragonFireNeo)
			{
				projData.Lifespan = SpellEV::DRAGONFIRENEO_XVal;
				projData.WrapProjectile = true;
			}
			if (spellType == SpellType::Dagger)
				Audio::PlaySound("Cast_Dagger");
			else if (spellType == SpellType::Axe)
				Audio::PlaySound("Cast_Axe");
			else if (spellType == SpellType::DualBlades)
				Audio::PlaySound("Cast_Chakram");
			else if (spellType == SpellType::Close)
				Audio::PlaySound("Cast_GiantSword");
			else if (spellType == SpellType::DragonFire || spellType == SpellType::DragonFireNeo)
				Audio::PlaySound({ "Enemy_WallTurret_Fire_01", "Enemy_WallTurret_Fire_02", "Enemy_WallTurret_Fire_03", "Enemy_WallTurret_Fire_04" });

			ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
			proj->AltX = altX;
			proj->AltY = altY;
			if (spellType == SpellType::Close)
			{
				/* The katana hangs in front of the player for
				 * CLOSE_XVal seconds. */
				proj->LifeSpan = altX;
				proj->Slam();   /* it drops 20 while it appears, in 0.1 s */
			}
			if (spellType == SpellType::DualBlades)
			{
				/* A second blade on the mirrored diagonal. */
				portal(proj);
				projData.Angle = Vector2(-10, -10);
				projData.SourceAnchor = ambilevous ? Vector2(-50, -30) : Vector2(50, -30);
				projData.RotationSpeed = -20;
				proj = m_levelScreen->FireSpellProjectile(projData, spellType);
			}
			if (spellType == SpellType::TimeBomb)
			{
				proj->Rotation(0);
				proj->BlinkTime = altX / 1.5f;
				proj->LifeSpan = 20;
			}
			portal(proj);
			CurrentMana -= manaCost;
		}
		break;
	case SpellType::Boomerang:
		if (CurrentMana >= manaCost && !activateSecondary)
		{
			Audio::PlaySound("Cast_Boomerang");
			ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
			proj->IgnoreBoundsCheck = true;
			proj->AltX = altX;
			/* The cross turns around (PlayerObj.cs line 2749: the flip
			 * and Ambilevous decide the direction). */
			if ((Flip() == SpriteEffects::FlipHorizontally && !ambilevous)
			    || (Flip() == SpriteEffects::None && ambilevous))
				proj->AltX = -altX;
			proj->AltY = 0.5f;
			portal(proj);
			CurrentMana -= manaCost;
		}
		break;
	case SpellType::Bounce:
		if (CurrentMana >= manaCost && !activateSecondary)
		{
			Audio::PlaySound("Cast_Dagger");
			/* Four balls, each 90 degrees apart. */
			for (int i = 0; i < 4; i++)
			{
				ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
				proj->Orientation = projData.Angle.X * (float) M_PI / 180.0f;
				proj->AltX = altX;
				proj->AltY = 0.5f;
				portal(proj);
				switch (i)
				{
				case 0: projData.SourceAnchor = Vector2(10, -10); break;
				case 1: projData.SourceAnchor = Vector2(10, 10); break;
				case 2: projData.SourceAnchor = Vector2(-10, 10); break;
				}
				projData.Angle = Vector2(projData.Angle.X + 90, projData.Angle.Y + 90);
			}
			CurrentMana -= manaCost;
		}
		break;
	case SpellType::Nuke:
	{
		/* One crow per enemy of the room, up to 9
		 * (PlayerObj.cs line 2783). */
		if (m_levelScreen->CurrentRoom() == nullptr)
			break;
		int numEnemies = m_levelScreen->CurrentRoom()->ActiveEnemies();
		if (numEnemies > 9)
			numEnemies = 9;
		if (CurrentMana >= manaCost && !activateSecondary && numEnemies > 0)
		{
			Audio::PlaySound("Cast_Crowstorm");
			float angleStep = 360.0f / numEnemies;
			float startingAngle = 0;
			for (EnemyObj *enemy : m_levelScreen->CurrentRoom()->EnemyList())
			{
				if (enemy->NonKillable || enemy->IsKilled)
					continue;
				ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
				proj->Target = enemy;
				proj->CollisionTypeTag(1);   /* CollisionType_WALL until it reaches its target */
				proj->LifeSpan = 10;
				proj->AltX = 0.25f;   /* the wind-up before the chase */
				proj->AltY = 0.05f;
				proj->Orientation = startingAngle * (float) M_PI / 180.0f;
				proj->TurnSpeed = 0.075f;
				proj->IgnoreBoundsCheck = true;
				float rad = startingAngle * (float) M_PI / 180.0f;
				proj->Position(Vector2(X() + cosf(rad) * 200, Y() + sinf(rad) * 200));
				portal(proj);
				startingAngle += angleStep;
				if (startingAngle >= 360)
					break;
			}
			CurrentMana -= manaCost;
		}
		break;
	}
	case SpellType::DamageShield:
		if (m_damageShieldCast)
		{
			m_damageShieldCast = false;
			m_megaDamageShieldCast = false;
		}
		else if (CurrentMana >= manaCost && !activateSecondary)
		{
			m_damageShieldCast = true;
			if (megaSpell)
				m_megaDamageShieldCast = true;
			Audio::PlaySound("Cast_FireShield");
			/* The leaves spin around the player (altY of them, at
			 * distance 200) until the mana runs out. */
			float angleStep = 360.0f / altY;
			for (int i = 0; i < (int) altY; i++)
			{
				float angle = angleStep * i;
				projData.SourceAnchor = Vector2(0, 0);
				ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
				proj->LifeSpan = altX;
				proj->AltX = angle;
				proj->AltY = 200;
				proj->AccelerationXFlag = proj->AccelerationYFlag = false;
				proj->IgnoreBoundsCheck = true;
				portal(proj);
			}
			CurrentMana -= manaCost;
		}
		break;
	case SpellType::Laser:
		if (CurrentMana >= manaCost && !activateSecondary
		    && m_levelScreen->CurrentRoom() != nullptr)
		{
			ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, spellType);
			proj->AltX = 1;             /* the flash-in */
			proj->AltY = 0.5f;           /* the damage window */
			proj->Y(Y());
			proj->Opacity(0);
			const float w = proj->Width() > 0 ? proj->Width() : 1;
			proj->X(m_levelScreen->CurrentRoom()->X());
			proj->Scale(Vector2((float) (int) (m_levelScreen->CurrentRoom()->Width() / w), 0));
			proj->IgnoreBoundsCheck = true;
			CurrentMana -= manaCost;
		}
		break;
	case SpellType::TimeStop:
		if (m_timeStopCast)
		{
			m_levelScreen->StopTimeStop();
			m_timeStopCast = false;
		}
		else if (CurrentMana >= manaCost && !activateSecondary)
		{
			CurrentMana -= manaCost;
			m_levelScreen->CastTimeStop();
			m_timeStopCast = true;
		}
		break;
	case SpellType::Translocator:
		if (!m_translocatorActive && CurrentMana >= manaCost)
		{
			/* Drop the marker at the current position
			 * (PlayerObj.cs line 2917): his silhouette grows there. */
			CurrentMana -= manaCost;
			m_translocatorActive = true;
			m_translocatorPos = Position();
			m_translocatorTime = 0;
			m_translocatorSprite.reset(new DS2DEngine::ObjContainer(SpriteName()));
			m_translocatorSprite->OutlineWidth(2);
			m_translocatorSprite->ForceDraw(true);
			m_translocatorSprite->GoToFrame(CurrentFrame());
			m_translocatorSprite->Flip(Flip());
			for (int i = 0; i < NumChildren() && i < m_translocatorSprite->NumChildren(); i++)
			{
				/* the hero's parts are all SpriteObj */
				SpriteObj *part = static_cast<SpriteObj *>(m_translocatorSprite->GetChildAt(i));
				part->ChangeSprite(static_cast<SpriteObj *>(GetChildAt(i))->SpriteName());
				part->Visible(GetChildAt(i)->Visible() && i != PlayerPart::Light);
			}
			m_levelScreen->Effects().StartInverseEmit(m_translocatorPos);
			Audio::PlaySound("mfqt_teleport_out");
		}
		else if (m_translocatorActive && m_translocatorTime >= 0.4f)   /* full size */
		{
			Audio::PlaySound("mfqt_teleport_in");
			Vector2 target = m_translocatorPos;
			m_translocatorActive = false;
			Translocate(target);
		}
		break;
	case SpellType::Displacer:
		if (CurrentMana >= manaCost)
		{
			/* The displacer teleports the player to the first wall in
			 * the facing direction (RunDisplacerEffect,
			 * ProjectileObj.cs line 365; the port uses a straight
			 * ray, the rotated-terrain cases are not ported). */
			CurrentMana -= manaCost;
			float dir = Flip() == SpriteEffects::FlipHorizontally ? -1.0f : 1.0f;
			Translocate(Vector2(X() + dir * (ClosestWallDistance() - 20), Y()));
		}
		break;
	case SpellType::RapidDagger:
		if (CurrentMana >= manaCost)
		{
			CurrentMana -= manaCost;
			/* Five daggers in 0.2 seconds (ThrowDaggerProjectiles). */
			m_rapidDaggerQueue = 5;
			m_rapidDaggerTimer = 0;
		}
		break;
	default:
		break;
	}
}

void PlayerObj::CastDaggers(bool randomize)
{
	/* PlayerObj.cs lines 355 to 385 and 3304 to 3333: one of the rapid
	 * daggers, or one of the Traitor's axes */
	ProjectileData data(this);
	data.CollidesWithTerrain = false;
	data.IgnoreInvincibleCounter = true;
	if (m_throwingAxes)
	{
		data.SpriteName = "SpellAxe_Sprite";
		data.SourceAnchor = Vector2(20, -20);
		data.Speed = Vector2(1100, 1100);
		data.IsWeighted = true;
		data.RotationSpeed = 10;
		data.Angle = Vector2(-90, -90);
		data.AngleOffset = (float) CDGMath::RandomInt(-70, 70);
		data.Scale = Vector2(3, 3);
		data.Damage = (int) (TotalMagicDamage() * PlayerEV::TRAITOR_AXE_DAMAGEMOD);
	}
	else
	{
		data.SpriteName = "SpellDagger_Sprite";
		data.Speed = Vector2(900, 900);
		data.FollowArc = true;
		data.AngleOffset = randomize ? (float) CDGMath::RandomInt(-8, 8) : 0;
		data.Scale = Vector2(3.5f, 3.5f);
		data.Damage = (int) (TotalMagicDamage() * SpellEV::GetDamageMultiplier(SpellType::RapidDagger));
	}
	ProjectileObj *proj = m_levelScreen->FireProjectile(data);
	proj->GetChildAt(0)->TextureColor(Color(95, 158, 160));   /* CadetBlue */
	Audio::PlaySound(m_throwingAxes ? "Cast_Axe" : "Cast_Dagger");
	const float angle = m_throwingAxes ? 45 : 0;   /* LastBossSpellCastEffect */
	m_levelScreen->Effects().SpellCastEffect(Position(), Flip() == SpriteEffects::None ? -angle : angle, true);
}

void PlayerObj::Translocate(Vector2 position)
{
	/* PlayerObj.cs line 2978 (Translocate); the scale tween of the C#
	 * becomes an instant move (the camera snaps with UpdateCamera). */
	Position(position);
	Acceleration(Vector2(0, 0));
}

float PlayerObj::ClosestWallDistance() const
{
	/* ProjectileObj.cs line 365 (RunDisplacerEffect): the first wall in
	 * the facing direction (a straight ray; the rotated-terrain cases
	 * of the C# are not ported). */
	if (m_levelScreen == nullptr || m_levelScreen->CurrentRoom() == nullptr)
		return 6600;
	float dir = Flip() == SpriteEffects::FlipHorizontally ? -1.0f : 1.0f;
	float closest = 6600;
	Rectangle pb = Bounds();
	for (const TerrainObj *terrain : m_levelScreen->CurrentRoom()->TerrainObjList())
	{
		Rectangle tb = terrain->TerrainBounds();
		if (tb.Top() < pb.Bottom() && tb.Bottom() > pb.Top())
		{
			float distance = dir > 0 ? tb.Left() - pb.Right()
			                 : pb.Left() - tb.Right();
			if (distance >= 0 && distance < closest)
				closest = distance;
		}
	}
	return closest;
}

void PlayerObj::CastClassPower()
{
	/* PlayerObj.cs lines 1011-1050: the special of the upgraded classes
	 * and the Traitor on the block button. */
	if (m_stats == nullptr || m_levelScreen == nullptr)
		return;
	uint8_t classType = m_stats->hero.classType;
	if (classType == ClassType::SpellSword2)
	{
		if (m_spellCastDelay <= 0)
			CastSpell(false, true);
	}
	else if (classType == ClassType::Lich2)
		ConvertHPtoMP();
	else if (classType == ClassType::Assassin2 && CurrentMana > 0)
	{
		if (!m_assassinSpecialActive)
			ActivateAssassinAbility();
		else
			DisableAssassinAbility();
	}
	else if (classType == ClassType::Wizard2)
		SwapSpells();
	else if (classType == ClassType::Ninja2)
		NinjaTeleport();
	else if (classType == ClassType::Barbarian2)
		CastFuhRohDah();
	else if (classType == ClassType::Knight2)
	{
		if (State == STATE_TANOOKI)
			DeactivateTanooki();
		else if (Game::GlobalInput.Pressed(PLAYER_DOWN1) || Game::GlobalInput.Pressed(PLAYER_DOWN2))
			ActivateTanooki();
	}
	else if (classType == ClassType::Dragon)
		ToggleDragonFlight();
	else if (classType == ClassType::Banker2)
	{
		m_lightOn = !m_lightOn;
		Audio::PlaySound(m_lightOn ? "HeadLampOn" : "HeadLampOff");
		UpdateEquipmentObjs();
	}
	else if (classType == ClassType::Traitor)
	{
		if (CurrentMana >= PlayerEV::TRAITOR_AXE_MANACOST && m_spellCastDelay <= 0)
		{
			CurrentMana -= PlayerEV::TRAITOR_AXE_MANACOST;
			m_spellCastDelay = 0.5f;
			ThrowAxeProjectiles();
		}
	}
}

void PlayerObj::ConvertHPtoMP()
{
	/* PlayerObj.cs line 3000: half the health becomes max mana. */
	if (m_stats == nullptr || MaxHealth() <= 1)
		return;
	int baseHealthLost = (int) ((MaxHealth() - m_stats->LichHealth)
	                             * GameEV::LICH_HEALTH_CONVERSION_PERCENT);
	int lichHealthLost = (int) (m_stats->LichHealth
	                             * GameEV::LICH_HEALTH_CONVERSION_PERCENT);
	/* the cap: twice the base max mana (LICH_MAX_MP_OFF_BASE) */
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int maxMana = (int) ((100 + equip.mana + m_stats->BonusMana * GameEV::ITEM_STAT_MAXMP_AMOUNT
		+ m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up)
		+ m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Up_Final)) * GameEV::LICH_MAX_MP_OFF_BASE);
	if (MaxMana() + baseHealthLost + lichHealthLost < maxMana)
	{
		Audio::PlaySound("Lich_Swap");
		m_stats->LichHealthMod *= GameEV::LICH_HEALTH_CONVERSION_PERCENT;
		m_stats->LichHealth -= lichHealthLost;
		m_stats->LichMana += baseHealthLost + lichHealthLost;
		CurrentMana += baseHealthLost + lichHealthLost;
		if (CurrentHealth > MaxHealth())
			CurrentHealth = MaxHealth();
		char buf[32];
		snprintf(buf, sizeof(buf), "-%d %s", baseHealthLost + lichHealthLost, Text::Loc::Get("LOC_ID_PLAYER_OBJ_3"));
		m_levelScreen->AddPopup(buf, X(), (float) Bounds().Top() - 60, 0xFFFF0000u);
		snprintf(buf, sizeof(buf), "%d %s", baseHealthLost + lichHealthLost, Text::Loc::Get("LOC_ID_PLAYER_OBJ_2"));
		m_levelScreen->AddPopup(buf, X(), (float) Bounds().Top() - 30, 0xFF4169E1u);
	}
	else
	{
		Audio::PlaySound("Error_Spell");
		m_levelScreen->AddPopup("LOC_ID_PLAYER_OBJ_4", X(), (float) Bounds().Top() - 30, 0xFF4169E1u);
	}
}

void PlayerObj::StartFlying(int state)
{
	State = state;
	DisableGravityFlag = true;
	m_isFlying = true;
}

void PlayerObj::StopFlying(int state)
{
	State = state;
	DisableGravityFlag = false;
	m_isFlying = false;
}

void PlayerObj::StopMoving()
{
	m_dashCounter = 0;
	UnlockControls();
	AccelerationYFlag = true;
	StopFlying(State == STATE_TANOOKI ? STATE_TANOOKI : STATE_IDLE);
	IsAirAttacking = false;
	m_activeLS = LS_NONE;
	m_lsStep = 0;
	AnimationDelay(1 / 10.0f);
	AccelerationX(0);
	AccelerationY(0);
	CurrentSpeed(0);
}

void PlayerObj::ToggleDragonFlight()
{
	/* PlayerObj.cs line 1056 */
	if (State == STATE_DRAGON)
		StopFlying(STATE_JUMPING);
	else
	{
		StartFlying(STATE_DRAGON);
		AccelerationY(0);
	}
}

void PlayerObj::ActivateTanooki()
{
	/* PlayerObj.cs line 3211 */
	if (CurrentMana < GameEV::TANOOKI_ACTIVE_INITIAL_COST) return;
	CurrentMana -= GameEV::TANOOKI_ACTIVE_INITIAL_COST;
	if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayTanookiEffect(this);
	m_isFlying = false;
	DisableGravityFlag = false;
	CurrentSpeed(0);
	State = STATE_TANOOKI;
}

void PlayerObj::DeactivateTanooki()
{
	if (m_levelScreen != nullptr) m_levelScreen->Effects().DisplayTanookiEffect(this);
	State = STATE_IDLE;
}

void PlayerObj::StopAllSpells()
{
	/* PlayerObj.cs line 3335 */
	if (State == STATE_TANOOKI) DeactivateTanooki();
	m_damageShieldCast = m_megaDamageShieldCast = false;
	if (m_timeStopCast)
	{
		if (m_levelScreen != nullptr) m_levelScreen->StopTimeStop();
		m_timeStopCast = false;
	}
	if (m_assassinSpecialActive) DisableAssassinAbility();
	m_lightOn = false;
	m_translocatorActive = false;
	if (State == STATE_DRAGON) StopFlying(STATE_JUMPING);
}

void PlayerObj::ActivateAssassinAbility()
{
	/* PlayerObj.cs line 3035: the stealth costs 5 mp and drains while
	 * up; the hero cannot be hit (ForceInvincible). */
	if (CurrentMana >= GameEV::ASSASSIN_ACTIVE_INITIAL_COST)
	{
		Audio::PlaySound("Assassin_Stealth_Enter");
		CurrentMana -= GameEV::ASSASSIN_ACTIVE_INITIAL_COST;
		Opacity(0.05f);   /* the C# tweens it */
		if (m_levelScreen != nullptr) m_levelScreen->Effects().AssassinCastEffect(Position());
		m_assassinSpecialActive = true;
		ForceInvincible = true;
	}
}

void PlayerObj::DisableAssassinAbility()
{
	/* PlayerObj.cs line 3048. */
	Audio::PlaySound("Assassin_Stealth_Exit");
	Opacity(1);
	m_assassinSpecialActive = false;
	ForceInvincible = false;
}

void PlayerObj::SwapSpells()
{
	/* PlayerObj.cs line 3056: the upgraded Wizard cycles his spell list. */
	if (m_stats == nullptr)
		return;
	Audio::PlaySound("Spell_Switch");
	std::vector<uint8_t> spells = Lineage::Generator::GetSpellList(ClassType::Wizard2);
	for (size_t i = 0; i < spells.size(); i++)
	{
		if (spells[i] == m_stats->hero.spell)
		{
			m_stats->hero.spell = spells[(i + 1) % spells.size()];
			return;
		}
	}
	if (!spells.empty())
		m_stats->hero.spell = spells[0];
}

void PlayerObj::NinjaTeleport()
{
	/* PlayerObj.cs line 3086: a short teleport toward the facing wall. */
	if (CurrentMana < GameEV::NINJA_TELEPORT_COST || m_ninjaTeleportDelay > 0)
		return;
	CurrentMana -= GameEV::NINJA_TELEPORT_COST;
	m_ninjaTeleportDelay = 0.5f;
	Audio::PlaySound("Ninja_Teleport");
	float distance = ClosestWallDistance();
	float move = GameEV::NINJA_TELEPORT_DISTANCE;
	if (distance < move)
		move = distance - TerrainBounds().Width * 0.5f;
	float dir = Flip() == SpriteEffects::FlipHorizontally ? -1.0f : 1.0f;
	if (m_levelScreen != nullptr) m_levelScreen->Effects().NinjaDisappearEffect(this);
	X(X() + dir * move);
	if (m_levelScreen != nullptr) m_levelScreen->Effects().NinjaAppearEffect(this);
}

void PlayerObj::CastFuhRohDah()
{
	/* PlayerObj.cs line 3229 (CastFuhRohDah): the Barbarian shout, a
	 * wide projectile that knocks the enemies back without damage. */
	if (CurrentMana < GameEV::BARBARIAN_SHOUT_INITIAL_COST)
		return;
	CurrentMana -= GameEV::BARBARIAN_SHOUT_INITIAL_COST;
	Audio::PlaySound("Cast_FasRoDus");
	ShoutMagnitude = 0;
	m_levelScreen->Effects().DisplayFusRoDahText(Vector2(X(), (float) Bounds().Top()));
	ProjectileData projData(this);
	projData.SpriteName = "SpellShout_Sprite";
	projData.Lifespan = 2;
	projData.CollidesWithTerrain = false;
	projData.DestroysWithTerrain = false;
	projData.DestroysWithEnemy = false;
	ProjectileObj *proj = m_levelScreen->FireSpellProjectile(projData, SpellType::Shout);
	proj->Opacity(0);
	proj->IgnoreBoundsCheck = true;
}

void PlayerObj::ThrowAxeProjectiles()
{
	/* PlayerObj.cs line 3292: five axes, one every 0.15 s */
	m_throwingAxes = true;
	m_rapidDaggerQueue = 5;
	m_rapidDaggerTimer = 0;
}

void PlayerObj::DrawTranslocator(Camera2D *camera)
{
	/* PlayerObj.cs line 3438: black with a blue outline (here blue copies
	 * around it), from nothing to full size in 0.4 s */
	if (!m_translocatorActive || m_translocatorSprite == nullptr || IsKilled) return;
	m_translocatorTime += (float) camera->ElapsedTotalSeconds();
	const float k = m_translocatorTime < 0.4f ? m_translocatorTime / 0.4f : 1;
	m_translocatorSprite->Scale(Vector2(ScaleX() * k, ScaleY() * k));
	static const float around[][2] = { { -4, 0 }, { 4, 0 }, { 0, -4 }, { 0, 4 }, { 0, 0 } };
	for (const auto &d : around)
	{
		const bool body = d[0] == 0 && d[1] == 0;
		for (int i = 0; i < m_translocatorSprite->NumChildren(); i++)
			m_translocatorSprite->GetChildAt(i)->TextureColor(body ? Color(0, 0, 0) : Color(60, 90, 255));
		m_translocatorSprite->Position(m_translocatorPos + Vector2(d[0], d[1]));
		m_translocatorSprite->Draw(camera);
	}
}

void PlayerObj::DrawSwearBubble(Camera2D *camera)
{
	/* PlayerObj.cs line 3434: above the hero's head */
	if (m_swearBubble == nullptr || m_swearBubbleCounter <= 0 || IsKilled)
		return;
	m_swearBubble->Scale(Vector2(ScaleX() * 1.2f, ScaleY() * 1.2f));
	m_swearBubble->Position(Vector2(X() - 30 * ScaleX(), Y() - 35 * ScaleX()));
	m_swearBubble->Draw(camera);
}

float PlayerObj::TotalCritChance() const
{
	if (m_stats == nullptr) return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	float chance = 0 /* BaseCriticalChance */ + m_stats->skills.ModifierAmount(Skills::SkillType::Crit_Chance_Up)
		+ equip.secondary[EquipmentSecondaryDataType::CritChance];
	switch (m_stats->hero.classType)
	{
	case ClassType::Assassin: case ClassType::Assassin2: return chance + PlayerEV::ASSASSIN_CRITCHANCE_MOD;
	case ClassType::Ninja: case ClassType::Ninja2: return 0;   /* ninjas never crit */
	default: return chance;
	}
}

float PlayerObj::TotalCriticalDamage() const
{
	if (m_stats == nullptr) return 1.5f;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	float bonus = 1.5f /* BaseCriticalDamageMod */ + m_stats->skills.ModifierAmount(Skills::SkillType::Crit_Damage_Up)
		+ equip.secondary[EquipmentSecondaryDataType::CritDamage];
	if (m_stats->hero.classType == ClassType::Assassin || m_stats->hero.classType == ClassType::Assassin2)
		bonus += PlayerEV::ASSASSIN_CRITDAMAGE_MOD;
	return bonus;
}

float PlayerObj::TotalDamageReturn() const
{
	if (m_stats == nullptr) return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	return equip.secondary[EquipmentSecondaryDataType::DamageReturn] + equip.runes[EquipmentAbilityType::DamageReturn] * GameEV::RUNE_DAMAGERETURN_MOD;
}

int PlayerObj::TotalVampBonus() const
{
	if (m_stats == nullptr) return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	return (int) ((equip.runes[EquipmentAbilityType::Vampirism] * GameEV::RUNE_VAMPIRISM_HEALTH_GAIN
		+ (int) equip.secondary[EquipmentSecondaryDataType::Vampirism] * GameEV::RUNE_VAMPIRISM_HEALTH_GAIN
		+ equip.runes[EquipmentAbilityType::ManaHPGain] * GameEV::RUNE_MANAHPGAIN) * (1 + m_stats->TimesCastleBeaten * 0.5f));
}

int PlayerObj::ManaGain() const
{
	if (m_stats == nullptr) return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	int classGain = m_stats->hero.classType == ClassType::Wizard || m_stats->hero.classType == ClassType::Wizard2 ? GameEV::MAGE_MANA_GAIN : 0;
	return (int) ((classGain + m_stats->skills.ModifierAmount(Skills::SkillType::Mana_Regen_Up)
		+ (equip.runes[EquipmentAbilityType::ManaGain] + (int) equip.secondary[EquipmentSecondaryDataType::ManaDrain]) * GameEV::RUNE_MANA_GAIN
		+ equip.runes[EquipmentAbilityType::ManaHPGain] * GameEV::RUNE_MANAHPGAIN) * (1 + m_stats->TimesCastleBeaten * 0.5f));
}

void PlayerObj::RefreshAbilities()
{
	if (m_stats == nullptr) return;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	TotalDoubleJumps = equip.runes[EquipmentAbilityType::DoubleJump] + (int) equip.secondary[EquipmentSecondaryDataType::DoubleJump];
	TotalAirDashes = equip.runes[EquipmentAbilityType::Dash] + (int) equip.secondary[EquipmentSecondaryDataType::AirDash];
	TotalFlightTime = GameEV::RUNE_FLIGHT * (equip.runes[EquipmentAbilityType::Flight] + (int) equip.secondary[EquipmentSecondaryDataType::Flight]);
	if (m_isTouchingGround) m_flightCounter = TotalFlightTime;
}

void PlayerObj::OnEnemyKilled(int enemyLevel, bool givesLichHealth)
{
	if (m_stats == nullptr || IsKilled) return;
	float top = (float) Bounds().Top();
	char buf[48];
	int vamp = TotalVampBonus();
	if (vamp > 0)
	{
		CurrentHealth = fminf(CurrentHealth + vamp, MaxHealth());
		snprintf(buf, sizeof(buf), "%d %s", vamp, Text::Loc::Get("LOC_ID_SKILL_SCREEN_14"));
		if (m_levelScreen) m_levelScreen->AddPopup(buf, X(), top - 60, 0xFF90EE90u);
	}
	int mana = ManaGain();
	if (mana > 0)
	{
		CurrentMana = fminf(CurrentMana + mana, MaxMana());
		snprintf(buf, sizeof(buf), "%d %s", mana, Text::Loc::Get("LOC_ID_SKILL_SCREEN_15"));
		if (m_levelScreen) m_levelScreen->AddPopup(buf, X(), top - 90, 0xFF4169E1u);
	}
	uint8_t cls = m_stats->hero.classType;
	if ((cls == ClassType::Lich || cls == ClassType::Lich2) && givesLichHealth)
	{
		int playerLevel = m_stats->skills.PlayerLevel();
		int gain = playerLevel < (int) (enemyLevel * LevelEV::ENEMY_LEVEL_FAKE_MULTIPLIER)
			? GameEV::LICH_HEALTH_GAIN_PER_KILL : GameEV::LICH_HEALTH_GAIN_PER_KILL_LESSER;
		/* the cap: the max hp before the class multiplier and the Lich's own */
		float base = (MaxHealth() - m_stats->LichHealth) / ClassTotalHPMultiplier(cls);
		int cap = (int) lroundf(base * GameEV::LICH_MAX_HP_OFF_BASE);
		if (MaxHealth() + gain < cap)
		{
			m_stats->LichHealth += gain;
			CurrentHealth += gain;
			snprintf(buf, sizeof(buf), "%d %s", gain, Text::Loc::Get("LOC_ID_PLAYER_OBJ_3"));
			if (m_levelScreen) m_levelScreen->AddPopup(buf, X(), top - 30, 0xFF90EE90u);
		}
	}
}

float PlayerObj::BlockManaDrain() const
{
	/* line 3940: less with the ManaDrain equipment and the Block skill */
	if (m_stats == nullptr) return GameEV::KNIGHT_BLOCK_DRAIN;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	return GameEV::KNIGHT_BLOCK_DRAIN - (int) equip.secondary[EquipmentSecondaryDataType::ManaDrain]
		- (int) m_stats->skills.ModifierAmount(Skills::SkillType::Block);
}

float PlayerObj::TotalGoldBonus() const
{
	/* PlayerObj.cs line 3996 */
	if (m_stats == nullptr) return 0;
	Equipment::Totals equip = m_stats->equipment.ComputeTotals();
	float bonus = m_stats->skills.ModifierAmount(Skills::SkillType::Gold_Gain_Up) + equip.secondary[EquipmentSecondaryDataType::GoldBonus]
		+ equip.runes[EquipmentAbilityType::GoldGain] * GameEV::RUNE_GOLDGAIN_MOD + GameEV::NEWGAMEPLUS_GOLDBOUNTY * m_stats->TimesCastleBeaten;
	if (m_stats->hero.classType == ClassType::Banker || m_stats->hero.classType == ClassType::Banker2)
		bonus += PlayerEV::BANKER_GOLDGAIN_MOD;
	return bonus;
}

} // namespace RogueCastle
