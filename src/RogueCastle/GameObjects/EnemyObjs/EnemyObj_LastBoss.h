/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_LastBoss.cs: the
 * final boss. The first form is Johannes, a grey mirror of the player: he
 * walks, slashes, jumps with axes, throws daggers and dashes behind a sword
 * wall. When he falls, BossRoom plays the fountain's scene (LastBossRoom.cs)
 * and the second form steps out of it: the Fountain, with its sword, the
 * teleports, the flying swords and the spears.
 *
 * Each action is the C#'s LogicSet as a list of steps (Step): what it does,
 * then what it waits for. The Neo variant (his rematch: two of
 * them) only has the first form. Not ported: the orbs around him, commented out in the original too.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_LAST_BOSS_H
#define ROGUE_CASTLE_ENEMY_OBJ_LAST_BOSS_H

#include "EnemyObj.h"
#include <functional>

namespace RogueCastle
{

class EnemyObj_LastBoss : public EnemyObj
{
public:
	EnemyObj_LastBoss(PlayerObj *target, EnemyDifficulty difficulty);
	bool IsSecondForm() const { return m_inSecondForm; }
	void Kill(bool giveXP = true) override;
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;
	void Update(GameTime *gameTime) override;
	void ChangeSprite(const std::string &spriteName) override;
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;

	/* The scene between the forms, played by BossRoom */
	bool FirstFormDying() const { return m_firstFormDying && !m_inSecondForm && !IsNeo; }
	void SecondFormComplete();   /* the Fountain appears... */
	void SecondFormActive() { m_scene = false; }   /* ...and fights */
	/* LastBossRoom.OnEnter / SecondFormComplete: Level += LAST_BOSS_MODEn_LEVEL_MOD */
	void RaiseLevel(int levels, float baseHealth, float baseDamage);

protected:
	void InitializeEV() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override { RunBasicLogic(); }
	void RunExpertLogic() override { RunBasicLogic(); }
	void RunMinibossLogic() override { RunBasicLogic(); }
	void UpdateEnemy(GameTime *gameTime) override;
	void StartCooldownMove() override;
	bool ActionComplete() override { return m_step >= m_steps.size(); }

private:
	/* LogicSets, in the order of their LogicBlocks */
	enum FirstForm { WALK_TOWARDS, WALK_AWAY, WALK_STOP, JUMP, MOVE_ATTACK, THROW_SHIELD, THROW_DAGGER, DASH };
	enum SecondForm { WALK_TOWARDS_SF, WALK_AWAY_SF, WALK_STOP_SF, ATTACK_SF, CAST_SPEARS_SF, CAST_RANDOM_SWORDS_SF, CAST_SWORDS_LEFT_SF, CAST_SWORDS_RIGHT_SF };
	enum Wait { NOTHING, ANIMATION, GROUND };
	struct Step
	{
		std::function<void()> run;
		float minDelay = 0, maxDelay = 0;
		Wait wait = NOTHING;
	};
	std::vector<Step> m_steps;
	size_t m_step = 0;
	bool m_stepStarted = false;
	float m_stepDelay = 0;

	void Do(std::function<void()> run) { m_steps.push_back({ std::move(run), 0, 0, NOTHING }); }
	void Delay(float min, float max) { m_steps.push_back({ nullptr, min, max, NOTHING }); }
	void Delay(float time) { Delay(time, time); }
	void GroundCheck() { m_steps.push_back({ nullptr, 0, 0, GROUND }); }
	void Sprite(const char *name, bool play);
	void Play(const char *from, const char *to);
	void Play(int from, int to);
	void Move(bool towards, float speed = -1);
	void Lock(bool lock, int direction = 0);
	void Teleport(int side);   /* RunTeleportLS: -1 left, 0 centre, 1 right */
	void StartFirst(int action);
	void StartSecond(int action);
	void StartDash(int heading);
	void Begin() { m_steps.clear(); m_step = 0; m_stepStarted = false; m_actionActive = true; m_actionTimer = 0; }
	void RunSteps(float elapsed);
	void Attack() { m_runCooldown = true; m_cooldownTimer = CooldownTime; }   /* LogicSetType_ATTACK */
	static int Pick(const int (&weights)[8]);

	void DressAsJohannes();
	void CastAxe(bool randomize);
	void CastDagger(bool randomize);
	void CastCloseShield();
	void CastSwords(bool left);
	void CastSpears(int numSpears, float duration);
	void CastSwordsRandom();
	void Dash(int heading);
	void DashComplete();
	void PortalEffect(float angle);

	/* Tween.RunFunction: the axes and daggers still to throw */
	struct Throw { float time; bool axe, randomize; };
	std::vector<Throw> m_throws;
	float m_axeOffset = 0, m_daggerOffset = 0;   /* ProjectileData.AngleOffset: kept from throw to throw */
	float m_teleportFrom = 0, m_teleportTo = 0, m_teleportTime = 0, m_teleportDuration = 0;
	float m_smokeCounter = 0.05f;
	bool m_isDashing = false;
	bool m_inSecondForm = false;
	bool m_firstFormDying = false;
	bool m_neoDying = false;   /* the rematch: no health left, not yet on the ground */
	float m_neoTime = -1;      /* KillPlayerNeo: his fall's sounds */
	void KillPlayerNeo();
	bool m_scene = false;   /* between the forms: he only plays his animation */
};

} // namespace RogueCastle

#endif
