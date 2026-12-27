/* Port of RogueCastle/src/Game Objects/FairyChestObj.cs. */
#include "FairyChestObj.h"
#include "../../debugflags.h"
#include "../Screens/GetItemScreen.h"
#include "Player/PlayerObj.h"
#include "ItemDropObj.h"
#include "../ChestConditionChecker.h"
#include "../Dialogue/DialogueData.h"
#include "../EVs/GameEV.h"
#include "../Types/ChestType.h"
#include "../Types/ChestConditionType.h"
#include "../Screens/ProceduralLevelScreen.h"
#include "../../Audio/Audio.h"
#include "../../Text/Loc.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <random>

namespace RogueCastle
{

using namespace DS2DEngine;
namespace CT = ChestType;

FairyChestObj::FairyChestObj()
	: ChestObj()
{
	/* The lock above the chest and the cross when the player fails. */
	m_lockSprite = new SpriteObj("Chest4Unlock_Sprite");
	m_errorSprite = new SpriteObj("CancelIcon_Sprite");
	m_errorSprite->Visible(false);
	m_lockSprite->StopAnimation();   /* closed until the condition is met */
	SetChestType(CT::Fairy);
}

void FairyChestObj::SetConditionType(int conditionType)
{
	/* FairyChestObj.cs line 38: the Tag carries the condition number. */
	if (conditionType != 0)
		m_conditionType = conditionType;
	else
		m_conditionType = atoi(Tag.c_str());

	if (m_conditionType == ChestConditionType::ReachIn5Seconds)
		Timer = 5;
}

void FairyChestObj::SetChestUnlocked()
{
	/* FairyChestObj.cs line 56: the condition was met (the invisible
	 * chest and the no-condition chest keep the plate quiet). */
	if (m_levelScreen != nullptr && m_conditionType != ChestConditionType::None
	    && m_conditionType != ChestConditionType::InvisibleChest)
		m_levelScreen->ObjectiveComplete();
	State = STATE_FREE;
	m_lockSprite->AnimationDelay(1 / 30.0f);
	m_lockSprite->PlayAnimation(false);   /* the lock springs open, then fades */
	m_unlockTime = 0;
}

void FairyChestObj::SetChestFailed()
{
	/* FairyChestObj.cs line 66: the objective plate says it failed. */
	if (m_levelScreen != nullptr && m_conditionType != ChestConditionType::None
	    && m_conditionType != ChestConditionType::InvisibleChest)
		m_levelScreen->ObjectiveFailed();
	State = STATE_FAILED;
	Audio::PlaySound("FairyChest_Fail");
	m_errorSprite->Visible(true);
	m_errorSprite->Opacity(0);
	m_failTime = 0;   /* shrinks from 1 to 0.5 as it shows */
	m_errorSprite->X(X());
	m_errorSprite->Y(Y() - Bounds().Height * 0.5f);
}

void FairyChestObj::ForceOpen()
{
	/* FairyChestObj.cs line 200: an already-open fairy chest from a save
	 * is free, with no lock or error sprite. */
	State = STATE_FREE;
	m_errorSprite->Visible(false);
	m_lockSprite->Visible(false);
	ChestObj::ForceOpen();
}

void FairyChestObj::Update(GameTime *gameTime)
{
	ChestObj::Update(gameTime);
	const float elapsed = (float) gameTime->ElapsedGameTime;
	if (m_unlockTime >= 0 && m_lockSprite->Visible())
	{
		m_unlockTime += elapsed;
		m_lockSprite->Opacity(m_unlockTime < 0.1f ? 1 : 1 - (m_unlockTime - 0.1f) / 0.2f);
		if (m_unlockTime >= 0.3f) m_lockSprite->Visible(false);
	}
	if (m_failTime >= 0 && m_failTime < 0.5f)
	{
		m_failTime += elapsed;
		float t = m_failTime < 0.5f ? m_failTime / 0.5f : 1;
		t *= t;   /* Quad.EaseIn */
		m_errorSprite->Opacity(t);
		m_errorSprite->Scale(Vector2(1 - 0.5f * t, 1 - 0.5f * t));
	}
	/* FairyChestObj.cs line 144: a closed one sparkles, seen or not */
	if (!IsOpen() && m_levelScreen != nullptr)
	{
		m_sparkleCounter -= elapsed;
		if (m_sparkleCounter <= 0)
		{
			m_sparkleCounter = 1;
			for (int i = 0; i < 2; i++)
				m_levelScreen->Effects().DisplayChestSparkleEffect(Vector2(X(), Y() - Bounds().Height * 0.5f), i * 0.5f);
		}
	}
	/* The C# checks the conditions from Draw; the port checks them from
	 * the level update (same frame rule, see FairyChestObj.cs line 140). */
	if (State == STATE_LOCKED && m_levelScreen != nullptr)
		ChestConditionChecker::SetConditionState(this, m_levelScreen->Player(),
		                                         m_levelScreen);
	if (State == STATE_LOCKED && !IsOpen()
	    && m_conditionType == ChestConditionType::ReachIn5Seconds)
	{
		Timer -= (float) gameTime->ElapsedGameTime;
		/* FairyChestObj.cs line 168: the countdown on the plate (the
		 * floating timer above the chest is not ported). */
		if (m_levelScreen != nullptr)
		{
			char key[24];
			snprintf(key, sizeof(key), "Chest_Locked %d", m_conditionType);
			const char *desc = "";
			for (const Dialogue::Entry &e : Dialogue::ENTRIES)
				if (strcmp(e.name, key) == 0 && e.count > 0)
				{
					desc = Text::Loc::Get(e.pages[0].text);
					break;
				}
			m_levelScreen->UpdateObjectiveProgress(
				std::string(desc) + std::to_string((int) Timer + 1));
		}
	}
}

void FairyChestObj::OpenChest(ProceduralLevelScreen *level, PlayerObj *player)
{
	/* FairyChestObj.cs line 76: only when the condition is met, and the
	 * reward is a rune (EquipmentSystem.GiveRandomRune) or a stat drop /
	 * gold once they are all found. */
	if (State != STATE_FREE || IsOpen() || IsLocked)
		return;
	GoToFrame(2);
	Audio::PlaySound("Chest_Open_Large");

	if (player == nullptr || player->Stats() == nullptr)
		return;
	Save::GameState *stats = player->Stats();
	if (stats->equipment.TotalRunesFound() >= Equipment::CATEGORIES * Equipment::ABILITIES)
	{
		GiveStatDrop(level, player, 1, 0);
		return;
	}
	std::mt19937 rng((unsigned) rand());
	int category = 0, ability = 0;
	if (stats->equipment.GiveRandomRune(rng, category, ability))
	{
		/* The enchantress screen shows it as a new (unseen) rune. */
		GetItem::Reward reward;
		reward.type = GetItem::Rune;
		reward.x = category;
		reward.y = ability;
		reward.worldX = X();
		reward.worldY = Y() - Bounds().Height;
		GetItem::Push(reward);
		if (rl_trace())
			fprintf(stderr, "fairy chest: rune %d of category %d unlocked\n",
			        ability, category);
	}
	else
		GiveGold(level);
}

void FairyChestObj::Draw(Camera2D *camera)
{
	/* FairyChestObj.cs line 138 (Draw) */
	if (!IsOpen() && State == STATE_LOCKED && m_conditionType == ChestConditionType::ReachIn5Seconds && m_levelScreen != nullptr
	    && Bounds().Intersects(camera->Bounds()))
	{
		char seconds[16];
		snprintf(seconds, sizeof(seconds), "%d", (int) Timer + 1);
		m_levelScreen->DrawWorldText(camera, seconds, X(), Y() - 110);
	}
	if (m_conditionType != ChestConditionType::InvisibleChest || IsOpen())
	{
		ChestObj::Draw(camera);
		m_lockSprite->Flip(Flip());
		if (Flip() == SpriteEffects::None)
			m_lockSprite->Position(Vector2(X() - 10, Y() - Bounds().Height * 0.5f));
		else
			m_lockSprite->Position(Vector2(X() + 10, Y() - Bounds().Height * 0.5f));
		m_lockSprite->Draw(camera);

		m_errorSprite->Position(Vector2(X(), Y() - Bounds().Height * 0.5f));
		m_errorSprite->Draw(camera);
	}
}

} // namespace RogueCastle
