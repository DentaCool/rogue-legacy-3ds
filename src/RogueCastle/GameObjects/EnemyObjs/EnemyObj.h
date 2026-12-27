/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj.cs (subset): the
 * common enemy flow - engage radii, facing, cooldown, movement, room
 * clamping, ground probe, taking damage, knockback, death.
 *
 * Each enemy is driven by LogicBlocks like in the C# (LogicSet.h): its
 * InitializeLogic builds the sets, RunBasicLogic... picks among them by the
 * state. The sets are built on the enemy's first thought and freed when the
 * hero leaves its room. The last boss has its own list of steps.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_H
#define ROGUE_CASTLE_ENEMY_OBJ_H

#include "../../../DS2DEngine/FrameSoundObj.h"
#include "../../../DS2DEngine/GameObjs/PhysicsObjContainer.h"
#include "LogicSet.h"
#include <string>
#include <vector>

namespace RogueCastle
{

class PlayerObj;
class ProceduralLevelScreen;

class EnemyObj : public DS2DEngine::PhysicsObjContainer
{
public:
	/* EnemyObj.cs line 1211 */
	Rectangle Bounds() const override { return IsWeighted() ? TerrainBounds() : PhysicsObjContainer::Bounds(); }
	/* EnemyObj.cs line 5: the engage states. */
	static const int STATE_WANDER = 0;
	static const int STATE_ENGAGE = 1;
	static const int STATE_PROJECTILE_ENGAGE = 2;
	static const int STATE_MELEE_ENGAGE = 3;

	/* GameTypes.EnemyDifficulty */
	enum EnemyDifficulty { BASIC = 0, ADVANCED = 1, EXPERT = 2, MINIBOSS = 3 };

	EnemyObj(const std::string &spriteName, PlayerObj *target, EnemyDifficulty difficulty);

	void Initialize();
	void Update(GameTime *gameTime) override;
	virtual void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer);
	virtual void Kill(bool giveXP = true);
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;

	int DealsDamage() const override { return (int) Damage; }
	using DS2DEngine::PhysicsObjContainer::Visible;   /* setter + getter */
	void SetPlayerTarget(PlayerObj *target) { m_target = target; }
	void SetLevelScreen(ProceduralLevelScreen *levelScreen) { m_levelScreen = levelScreen; }
	void SetTerrain(const std::vector<DS2DEngine::IPhysicsObj *> *terrain) { m_attachedTerrain = terrain; }
	virtual void ResetState();       /* EnemyObj.cs line 1113 */

	/* EVs, set by InitializeBaseEV + the per-enemy InitializeEV. */
	float Speed = 1;
	float MaxHealth = 10;
	float CurrentHealth = 10;
	float Damage = 5;
	float ProjectileDamage = 5;
	float XPValue = 0;
	float EngageRadius = 400;
	float ProjectileRadius = 200;
	float MeleeRadius = 50;
	float CooldownTime = 0;
	float InvincibilityTime = 0.4f;
	float ProjectileSpeed = 0;
	float TurnSpeed = 0;
	float Orientation = 0;   /* GameObj.cs, radians: where the moves turn to */
	bool IsTouchingGround() const { return m_isTouchingGround; }
	ProceduralLevelScreen *LevelScreen() const { return m_levelScreen; }
	float JumpHeight = 0;
	int MinMoneyDropAmount = 1;
	int MaxMoneyDropAmount = 1;
	/* EnemyObj.cs line 136: the money raise per enemy level. ADDITIVE */
	float MinMoneyGainPerLevel = 0.23f;
	float MaxMoneyGainPerLevel = 0.29f;
	float MoneyDropChance = 0.50f;
	Vector2 KnockBack = Vector2(0, 0);
	Vector2 ProjectileScale = Vector2(1, 1);
	bool AlwaysFaceTarget = false;
	bool CanBeKnockedBack = true;
	bool CanFallOffLedges = false;
	bool DropsItem = true;
	bool GivesLichHealth = true;
	bool NonKillable = false;
	bool LockFlip = false;   /* keeps the placed Flip (EnemyObj.cs line 301) */
	bool IsNeo = false;      /* the bosses of the rematches */
	bool Demented = false;   /* IsDemented: a Dementia hallucination */
	bool IsHallucination() const override { return Demented; }
	std::string Name;
	const std::string *KillerName(bool &boss) const override;
	void ReturnDamage(int damage) override { HitEnemy(damage, Position(), true); }
	bool OfDeadBoss() const override;
	float CentreX() const override { return Bounds().X + Bounds().Width / 2.0f; }
	std::string Tag;        /* the room object's Tag (delay:2.0, speed:600...) */
	int Type = 0;           /* EnemyType.h value */
	int Level = 0;          /* from the room level (ApplyLevel) */
	bool Procedural = false;   /* placed by an orb: promoted with the level */
	/* ProceduralLevelScreen.InitializeEnemies + the per-level gains
	 * (EnemyObj.cs lines 200 and 1222): once, after Initialize */
	void ApplyLevel(int level, bool bossRoom);
	/* the per-level gains alone, from the freshly initialized stats */
	void ApplyLevelGains(int level);
	int State = STATE_WANDER;
	float DistanceToPlayer = 0;
	bool IsKilled = false;
	bool IsPaused = false;
	/* A boss on its way out: IsKilled comes at the end of its scene */
	bool Dying() const { return m_dyingStep > 0 && !IsKilled; }
	/* EnemyObj.cs line 1015: the time stop freezes it (no logic, no
	 * weight, no animation) */
	void PauseEnemy() { if (IsPaused || IsKilled) return; IsPaused = true; DisableAllWeightFlag = true; PauseAnimation(); }
	void UnpauseEnemy() { if (!IsPaused) return; IsPaused = false; DisableAllWeightFlag = false; if (!IsKilled) ResumeAnimation(); }
	bool IsInvincible() const { return m_invincibleCounter > 0 || m_invincibleCounterProjectile > 0; }

	PlayerObj *Target() const { return m_target; }
	/* C# InitialLogicDelay: the enemy waits this long before acting. */
	void InitialLogicDelay(float value) { m_initialDelay = m_initialDelayCounter = value; }
	/* EnemyObj.cs line 1140: reads a "key:value" pair out of Tag. */
	float ParseTagToFloat(const std::string &key);
	EnemyDifficulty DifficultyType = BASIC;

protected:
	/* The per-enemy behaviour (RunBasicLogic etc. in the C#). */
	virtual void InitializeEV() = 0;
	virtual void RunBasicLogic() = 0;
	virtual void RunAdvancedLogic() { RunBasicLogic(); }
	virtual void RunExpertLogic() { RunAdvancedLogic(); }
	virtual void RunMinibossLogic() { RunExpertLogic(); }
	/* The sets of the enemy's blocks. False: it has none (the last boss). */
	virtual bool InitializeLogic() { return false; }
	/* The blocks given here are stopped and freed with the room */
	void AddLogicBlocks(std::initializer_list<LogicBlock *> blocks) { m_logicBlocks.insert(m_logicBlocks.end(), blocks); }
	template <typename... Ints> void SetCooldownLogicBlock(LogicBlock &block, Ints... percentages)
	{
		m_cooldownLB = &block;
		m_cooldownParams = { percentages... };
	}
	template <typename... Ints> void RunLogicBlock(bool runCooldownAfterwards, LogicBlock &block, Ints... percentages)
	{
		m_runCooldown = runCooldownAfterwards;
		m_currentActiveLB = &block;
		block.RunLogicBlock(percentages...);
	}
	void StopLogic();
	bool LogicActive() const { return m_currentActiveLB != nullptr && m_currentActiveLB->IsActive(); }
	LogicBlock *m_currentActiveLB = nullptr, *m_cooldownLB = nullptr;
	std::vector<int> m_cooldownParams;
	std::vector<LogicBlock *> m_logicBlocks;
	bool m_logicReady = false, m_hasLogic = false;
	int m_numTouchingGrounds = 0;
	/* What Initialize left, given back by ResetState (CharacterObj.cs) */
	bool PlayAnimationOnRestart = true;
	bool m_internalLockFlip = false;
	SpriteEffects m_internalFlip = SpriteEffects::None;
	float m_internalAnimationDelay = 0.1f;
	/* The flying wizards' CollisionResponse: the hero stops them, only the
	 * solid blocks push them out */
	void WizardCollision(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox, int collisionResponseType);
	virtual void UpdateEnemy(GameTime *gameTime) { (void) gameTime; }
	/* The wizards' m_*ParticleEffectCounter: true every 0.15 s */
	bool ParticleTick(GameTime *gameTime)
	{
		m_particleEffectCounter -= (float) gameTime->ElapsedGameTime;
		if (m_particleEffectCounter > 0 || m_levelScreen == nullptr) return false;
		m_particleEffectCounter = 0.15f;
		return true;
	}
	float m_particleEffectCounter = 0.5f;
	int m_effectCycle = 0;
	/* The last boss's action (EnemyObj_LastBoss's list of steps) */
	bool m_actionActive = false;
	bool m_inCooldown = false;
	virtual void StartCooldownMove() {}
	float m_actionTimer = 0;      /* remaining time of the current action */
	int m_actionPhase = 0;        /* step inside multi-phase actions */
	virtual bool ActionComplete() { return m_actionTimer <= 0; }
	/* LockFaceDirectionLogicAction: the current action (an attack, mostly)
	 * keeps the side the enemy faced when it began. */
	virtual bool ActionLocksFace() const { return false; }
	/* SoundManager.Play3DSound(this, player, ...) */
	void Sound(std::initializer_list<const char *> cues) { Audio::PlaySound3D(DistanceToPlayer, cues); }
	void HitSound();
	/* FrameSoundObj.Update of the enemy's walk sounds (two at most) */
	void FrameSound(int slot, int frame, const char *cue, const char *cue2 = nullptr, const char *cue3 = nullptr)
	{
		m_frameSounds[slot].Update(CurrentFrame(), frame, DistanceToPlayer, cue, cue2, cue3);
	}
	DS2DEngine::FrameSoundObj m_frameSounds[2];
	/* The flip MoveLogicAction gives an enemy whose facing is unlocked */
	void FaceTarget();

	/* Checks the terrain under the feet (EnemyObj.cs line 458). */
	void CheckGroundCollision();

	/* Blink (the red damage flash): flips the tint for blinkTime. */
	void Blink(Color colour, float blinkTime);

	PlayerObj *m_target = nullptr;
	ProceduralLevelScreen *m_levelScreen = nullptr;
	const std::vector<DS2DEngine::IPhysicsObj *> *m_attachedTerrain = nullptr;
	bool m_isTouchingGround = false;
	float m_invincibleCounter = 0;
	float m_invincibleCounterProjectile = 0;
	float m_cooldownTimer = 0;
	bool m_runCooldown = false;
	float m_initialDelay = 0, m_initialDelayCounter = 0;
	bool m_wasFacingLeft = false;
	Vector2 m_resetPos = Vector2(0, 0);
	std::string m_resetSpriteName;
	/* Blink support: colour + flash timer (the C# blinks red). */
	Color m_blinkColour = Color(255, 255, 255);
	float m_blinkCounter = 0;

private:
	/* The bosses' Kill / Part2 / Part3 (EnemyObj_Eyeball.cs line 764...) */
	int m_dyingStep = 0;          /* 1 frozen, 2 shaking, 3 the eye spins away, 4 over */
	float m_dyingTime = 0, m_shakeTimer = 0;
	int m_explosions = 0;
	bool m_shookLeft = false;
	Vector2 m_dyingScale = Vector2(1, 1);
	bool HasDeathScene() const;
	void StartDeathScene();
	void UpdateDeathScene(float elapsedSeconds);
public:
	void DropBossGold(int coins, int bags, int diamonds, float duration);
protected:
	void InitializeBaseEV();   /* EnemyObj.cs line 116 */
};

} // namespace RogueCastle

#endif
