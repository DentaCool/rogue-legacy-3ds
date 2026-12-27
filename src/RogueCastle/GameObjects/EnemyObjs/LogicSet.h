/* Port of DS2DEngine/src/AI Logic (LogicSet, LogicBlock and the actions)
 * and of RogueCastle/src/LogicActions, for the enemies.
 *
 * A LogicSet is a list of actions run one after the other. Most act at once
 * and pass on to the next; the delays, the animations, the chases and the
 * ground checks hold the list until they are over - unless they are added
 * as Parallel, then the next one starts with them. A LogicBlock picks one
 * of its sets at random, by the percentages given.
 *
 * The factories below carry the names of the C# classes, so that an enemy's
 * InitializeLogic reads like the original's.
 */
#ifndef ROGUE_CASTLE_LOGIC_SET_H
#define ROGUE_CASTLE_LOGIC_SET_H

#include "../../../DS2DEngine/Types.h"
#include "../../Managers/ProjectileData.h"
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace DS2DEngine { class GameObj; }

namespace RogueCastle
{

class EnemyObj;

struct LogicAction
{
	enum Kind : uint8_t { RUN, DELAY, CHANGE_SPRITE, PLAY_ANIMATION, MOVE, MOVE_DIRECTION, CHASE, GROUND_CHECK };
	Kind kind = RUN;
	bool parallel = false;
	std::function<void()> run;
	/* DELAY: min, max. The original keeps the value it drew as the new
	 * minimum: an enemy's delays get longer and longer. CHASE: the duration
	 * and the speed. MOVE, MOVE_DIRECTION: the speed, -1 = the enemy's */
	float a = 0, b = 0;
	bool play = false, loop = false, towards = false, basedOnFlip = false;
	int from = 0, to = 0;
	std::string text, text2;
	DS2DEngine::GameObj *target = nullptr;
	Vector2 min, max;
};

class LogicBlock;

class LogicSet
{
public:
	explicit LogicSet(EnemyObj *parent) : m_parent(parent) {}
	int Tag = 0;   /* GameTypes.LogicSetType_*: 2 = attack */
	void AddAction(LogicAction action, bool parallel = false);
	void Execute();
	void Stop();
	void Update(float elapsed);
	bool IsActive() const { return m_isActive; }

private:
	friend class LogicBlock;
	void ExecuteFrom(size_t index);
	bool Start(LogicAction &action);    /* false: it holds the list */
	bool Done(const LogicAction &action) const;
	void Seek(LogicAction &action, float elapsed, bool first);
	void TurnToFace(Vector2 position, float maxTurn);
	EnemyObj *m_parent;
	LogicBlock *m_block = nullptr;
	std::vector<LogicAction> m_actions;
	size_t m_current = 0;
	float m_counter = 0;
	Vector2 m_relative;    /* the chase's random spot around the target */
	bool m_isActive = false;
	int m_run = 0;         /* a set stopped (or run again) by its own action */
};

class LogicBlock
{
public:
	template <typename... Sets> void AddLogicSet(const Sets &...sets) { (Add(sets), ...); }
	void RunLogicBlock(const std::vector<int> &percentages);
	template <typename... Ints> void RunLogicBlock(Ints... percentages) { RunLogicBlock(std::vector<int> { percentages... }); }
	void StopLogicBlock();
	void Update(float elapsed);
	void ClearAllLogicSets();
	bool IsActive() const { return m_isActive; }
	LogicSet *ActiveLS() const { return m_active; }

private:
	friend class LogicSet;
	void Add(const LogicSet &set);
	std::vector<std::unique_ptr<LogicSet>> m_sets;
	LogicSet *m_active = nullptr;
	bool m_isActive = false;
};

constexpr bool Parallel = true;            /* Types.Sequence.Parallel */
constexpr int LogicSetType_ATTACK = 2;     /* GameTypes.cs */

LogicAction DelayLogicAction(float min, float max = -1);
LogicAction ChangeSpriteLogicAction(const char *sprite, bool play = true, bool loop = true);
LogicAction PlayAnimationLogicAction(const char *from, const char *to, bool loop = false);
LogicAction PlayAnimationLogicAction(int from, int to, bool loop = false);
LogicAction PlayAnimationLogicAction(bool loop = true);
LogicAction StopAnimationLogicAction();
LogicAction MoveLogicAction(DS2DEngine::GameObj *target, bool towards, float speed = -1);
LogicAction MoveDirectionLogicAction(float speed = -1);
LogicAction MoveDirectionLogicAction(Vector2 direction, float speed = -1);
LogicAction ChaseLogicAction(DS2DEngine::GameObj *target, bool towards, float duration, float speed = -1);
LogicAction ChaseLogicAction(DS2DEngine::GameObj *target, Vector2 min, Vector2 max, bool towards, float duration, float speed = -1);
LogicAction GroundCheckLogicAction();
LogicAction JumpLogicAction(float height = 0);
LogicAction LockFaceDirectionLogicAction(bool lock, int direction = 0);
LogicAction Play3DSoundLogicAction(std::initializer_list<const char *> cues);
LogicAction FireProjectileLogicAction(const ProjectileData &data);
/* to a random spot around the target */
LogicAction TeleportLogicAction(DS2DEngine::GameObj *target, Vector2 min, Vector2 max);
LogicAction RunFunctionLogicAction(std::function<void()> run);

} // namespace RogueCastle

#endif
