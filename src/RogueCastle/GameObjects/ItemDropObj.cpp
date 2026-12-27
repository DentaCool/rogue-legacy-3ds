/* Port of RogueCastle/src/Game Objects/ItemDropObj.cs. */
#include "ItemDropObj.h"
#include "../../Text/Loc.h"
#include "../../DS2DEngine/Consts.h"
#include "Player/PlayerObj.h"
#include "../Save/SaveGame.h"
#include "../EVs/GameEV.h"
#include "../Skills/SkillData.h"
#include "../../Audio/Audio.h"
#include <cstdio>
#include <cmath>

namespace RogueCastle
{

using namespace DS2DEngine;

ItemDropObj::ItemDropObj()
	: PhysicsObjContainer("")
{
	/* ItemDropObj.cs line 16 (constructor): weighted, enemy-tagged, no
	 * animation yet. */
	IsCollidableFlag = true;
	IsWeightedFlag = true;
	CollisionTypeTag(3);   /* GameTypes.CollisionType_ENEMY */
	StopAnimation();
	OutlineWidth(2);
}

void ItemDropObj::ConvertDrop(int dropType, float amount)
{
	/* ItemDropObj.cs line 21: the sprite per drop type. */
	DropType = dropType;
	m_amount = amount;
	Scale(Vector2(1, 1));
	TextureColor(Color(255, 255, 255));
	const char *sprite = "Coin_Sprite";
	switch (dropType)
	{
	case ItemDropType::Health: sprite = "ChickenLeg_Sprite"; break;
	case ItemDropType::Mana: sprite = "ManaPotion_Sprite"; break;
	case ItemDropType::BigDiamond:
		Scale(Vector2(1.5f, 1.5f));
		TextureColor(Color(152, 251, 152));   /* LightGreen */
		sprite = "Diamond_Sprite";
		break;
	case ItemDropType::Diamond: sprite = "Diamond_Sprite"; break;
	case ItemDropType::MoneyBag: sprite = "MoneyBag_Sprite"; break;
	case ItemDropType::Stat_Strength: sprite = "Sword_Sprite"; break;
	case ItemDropType::Stat_Defense: sprite = "Shield_Sprite"; break;
	case ItemDropType::Stat_Weight: sprite = "Backpack_Sprite"; break;
	case ItemDropType::Stat_MaxMana:
		sprite = "Heart_Sprite";
		TextureColor(Color(0, 0, 255));   /* Blue */
		break;
	case ItemDropType::Stat_MaxHealth: sprite = "Heart_Sprite"; break;
	case ItemDropType::Coin:
	default: sprite = "Coin_Sprite"; break;
	}
	/* One SpriteObj child carries the sprite (the container is the
	 * physics object, like ProjectileObj in this port). */
	if (NumChildren() > 0)
		static_cast<SpriteObj *>(GetChildAt(0))->ChangeSprite(sprite);
	else
		AddChild(new SpriteObj(sprite));
	PlayAnimation(true);
	AnimationDelay(1 / 20.0f);
	/* The terrain box is added by the level screen once the size is
	 * known (after the first UpdateCollisionBoxes). */
}

/* TextManager.DisplayStringNumberText: "Attack Up 1" */
static std::string StatText(const char *id, int amount)
{
	return std::string(Text::Loc::Get(id)) + " " + std::to_string(amount);
}

void ItemDropObj::GiveReward(PlayerObj *player)
{
	/* ItemDropObj.cs line 92 (GiveReward). */
	Save::GameState *stats = player->Stats();
	if (stats == nullptr)
		return;
	switch (DropType)
	{
	case ItemDropType::Coin:
	case ItemDropType::Diamond:
	case ItemDropType::BigDiamond:
	case ItemDropType::MoneyBag:
	{
		/* The gold, times the gold bonus, times the architect's fee
		 * while the locked castle runs (GameEV.ARCHITECT_FEE). */
		float castleLockGoldModifier = 1;
		if (stats->HasArchitectFee)
			castleLockGoldModifier = GameEV::ARCHITECT_FEE;
		/* ItemDropObj.cs line 104: x (1 + TotalGoldBonus) x the architect fee */
		int goldAmount = (int) (m_amount * (1 + player->TotalGoldBonus()) * castleLockGoldModifier + 0.5f);
		stats->Gold += goldAmount;
		PopupColour = Color(255, 255, 0);   /* the yellow gold text */
		char buf[64];
		snprintf(buf, sizeof(buf), "%d %s", goldAmount, Text::Loc::Get("LOC_ID_ITEM_DROP_OBJ_1"));
		PopupText = buf;
		break;
	}
	case ItemDropType::Health:
	{
		int healthAmount = (int) (player->MaxHealth()
		                         * (m_amount + stats->skills.ModifierAmount(Skills::SkillType::Potion_Up)));
		player->CurrentHealth += healthAmount;
		PopupColour = Color(124, 252, 0);
		char buf[64];
		snprintf(buf, sizeof(buf), "%d %s", healthAmount, Text::Loc::Get("LOC_ID_ITEM_DROP_OBJ_2"));
		PopupText = buf;
		Audio::PlaySound("Collect_Health");
		break;
	}
	case ItemDropType::Mana:
	{
		int manaAmount = (int) (player->MaxMana()
		                        * (m_amount + stats->skills.ModifierAmount(Skills::SkillType::Potion_Up)));
		player->CurrentMana += manaAmount;
		PopupColour = Color(124, 252, 0);
		char buf[64];
		snprintf(buf, sizeof(buf), "%d %s", manaAmount, Text::Loc::Get("LOC_ID_ITEM_DROP_OBJ_3"));
		PopupText = buf;
		Audio::PlaySound("Collect_Mana");
		break;
	}
	case ItemDropType::Stat_Defense:
		stats->BonusDefense += 1 + stats->TimesCastleBeaten;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_4", GameEV::ITEM_STAT_ARMOR_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Armor Up */
		break;
	case ItemDropType::Stat_MaxHealth:
		stats->BonusHealth += 1 + stats->TimesCastleBeaten;
		player->CurrentHealth += GameEV::ITEM_STAT_MAXHP_AMOUNT;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_5", GameEV::ITEM_STAT_MAXHP_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Max Health Up */
		break;
	case ItemDropType::Stat_MaxMana:
		stats->BonusMana += 1 + stats->TimesCastleBeaten;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_6", GameEV::ITEM_STAT_MAXMP_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Max Mana Up */
		break;
	case ItemDropType::Stat_Strength:
		stats->BonusStrength += 1 + stats->TimesCastleBeaten;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_7", GameEV::ITEM_STAT_STRENGTH_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Attack Up */
		break;
	case ItemDropType::Stat_Magic:
		stats->BonusMagic += 1 + stats->TimesCastleBeaten;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_8", GameEV::ITEM_STAT_MAGIC_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Magic Up */
		break;
	case ItemDropType::Stat_Weight:
		stats->BonusWeight += 1 + stats->TimesCastleBeaten;
		PopupColour = Color(176, 196, 222);
		PopupText = StatText("LOC_ID_ITEM_DROP_OBJ_9", GameEV::ITEM_STAT_WEIGHT_AMOUNT * (1 + stats->TimesCastleBeaten));   /* Max Weight Up */
		break;
	default:
		break;
	}
}

void ItemDropObj::CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox, int collisionResponseType)
{
	DS2DEngine::IPhysicsObj *other = otherBox->PhysicsParent();
	if (collisionResponseType != ::Consts::COLLISIONRESPONSE_TERRAIN || other == nullptr || other->CollisionTypeTag() != 1)
		return;
	PhysicsObjContainer::CollisionResponse(thisBox, otherBox, collisionResponseType);
	if (AccelerationY() == 0)
		AccelerationX(0);   /* it stops where it lands */
}

void ItemDropObj::LandOnSlopes(const std::vector<Slope> &slopes)
{
	/* The C# item is a PhysicsObj, whose CollisionResponse knows the rotated
	 * walls (PhysicsObj.cs line 214). Here like EnemyObj's ground check. */
	const Rectangle tb = TerrainBounds();
	for (const Slope &slope : slopes)
	{
		const float k = 0.70710678f, x0 = slope.x - slope.height * k, x1 = slope.x + slope.width * k;
		if (tb.Right() < x0 || tb.X > x1) continue;
		const float x = fmaxf(x0, fminf(x1, fmaxf((float) tb.X, fminf((float) tb.Right(), slope.x))));
		const float surface = slope.y + fabsf(x - slope.x), depth = (float) tb.Bottom() - surface;
		if (depth < 0 || depth > 60) continue;
		Y(Y() - depth);
		AccelerationX(0);
		if (AccelerationY() > 0) AccelerationY(0);
		UpdateCollisionBoxes();
		return;
	}
}

} // namespace RogueCastle
