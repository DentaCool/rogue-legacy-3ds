/* Port of DS2DEngine/src/AI Logic and RogueCastle/src/LogicActions. */
#include "LogicSet.h"
#include "EnemyObj.h"
#include "../../../Audio/Audio.h"
#include "../../../DS2DEngine/CDGMath.h"
#include "../../Screens/ProceduralLevelScreen.h"
#include <cstring>

namespace RogueCastle
{

using DS2DEngine::GameObj;

/* The actions that need the enemy find it here while they run */
static EnemyObj *s_enemy = nullptr;

/* ---- LogicSet ---- */

void LogicSet::AddAction(LogicAction action, bool parallel)
{
	action.parallel = parallel;
	m_actions.push_back(std::move(action));
}

void LogicSet::Execute()
{
	m_isActive = true;
	m_run++;
	ExecuteFrom(0);
}

void LogicSet::ExecuteFrom(size_t index)
{
	const int run = m_run;
	for (; index < m_actions.size(); index++)
	{
		m_current = index;
		LogicAction &action = m_actions[index];
		EnemyObj *before = s_enemy;
		s_enemy = m_parent;
		const bool passes = Start(action);
		s_enemy = before;
		if (!m_isActive || m_run != run) return;   /* the action stopped its own set */
		if (!passes) return;
	}
	/* ExecuteComplete */
	m_isActive = false;
	if (m_block != nullptr && m_block->m_active == this) m_block->m_isActive = false;
}

void LogicSet::Stop()
{
	m_isActive = false;
	m_run++;
	/* every action's Stop: the moves stop the enemy, the animations stop */
	for (const LogicAction &action : m_actions)
		switch (action.kind)
		{
		case LogicAction::CHASE: case LogicAction::MOVE: case LogicAction::MOVE_DIRECTION: m_parent->CurrentSpeed(0); break;
		case LogicAction::CHANGE_SPRITE: case LogicAction::PLAY_ANIMATION: m_parent->StopAnimation(); break;
		default: break;
		}
}

void LogicSet::Update(float elapsed)
{
	if (!m_isActive || m_current >= m_actions.size()) return;
	LogicAction &action = m_actions[m_current];
	if (action.kind == LogicAction::DELAY || action.kind == LogicAction::CHASE) m_counter -= elapsed;
	if (action.kind == LogicAction::CHASE && m_counter > 0) Seek(action, elapsed, false);
	if (Done(action)) ExecuteFrom(m_current + 1);
}

bool LogicSet::Done(const LogicAction &action) const
{
	switch (action.kind)
	{
	case LogicAction::DELAY: case LogicAction::CHASE: return m_counter <= 0;
	case LogicAction::CHANGE_SPRITE: return !action.play || action.loop || (!m_parent->IsLooping() && !m_parent->IsAnimating());
	case LogicAction::PLAY_ANIMATION: return action.loop || (!m_parent->IsLooping() && !m_parent->IsAnimating());
	case LogicAction::GROUND_CHECK: return m_parent->IsTouchingGround();
	default: return true;
	}
}

void LogicSet::TurnToFace(Vector2 position, float maxTurn)
{
	const float wanted = atan2f(position.Y - m_parent->Y(), position.X - m_parent->X());
	const float turn = CDGMath::WrapAngle(wanted - m_parent->Orientation);
	m_parent->Orientation = CDGMath::WrapAngle(m_parent->Orientation + fmaxf(-maxTurn, fminf(maxTurn, turn)));
	m_parent->Heading(Vector2(cosf(m_parent->Orientation), sinf(m_parent->Orientation)));
}

void LogicSet::Seek(LogicAction &action, float elapsed, bool first)
{
	const Vector2 me = m_parent->Position(), target = action.target->Position();
	Vector2 seek = action.towards ? target + m_relative : (first ? 1000.0f : 2.0f) * me - target;
	TurnToFace(seek, m_parent->TurnSpeed * 60 * elapsed);
	if (!m_parent->LockFlip)
		m_parent->Flip(m_parent->X() > action.target->X() ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
}

bool LogicSet::Start(LogicAction &action)
{
	EnemyObj &e = *m_parent;
	switch (action.kind)
	{
	case LogicAction::RUN:
		action.run();
		return true;
	case LogicAction::DELAY:
		if (action.b > action.a) action.a = CDGMath::RandomFloat(action.a, action.b);
		m_counter = action.a;
		return m_counter <= 0;
	case LogicAction::CHANGE_SPRITE:
		if (e.SpriteName() != action.text || !e.IsAnimating())
		{
			e.ChangeSprite(action.text);
			if (action.play) e.PlayAnimation(action.loop);
		}
		break;
	case LogicAction::PLAY_ANIMATION:
		if (!action.text.empty()) e.PlayAnimation(action.text, action.text2, action.loop);
		else if (action.to > 0) e.PlayAnimation(action.from, action.to, action.loop);
		else e.PlayAnimation(1, e.TotalFrames(), action.loop);
		break;
	case LogicAction::MOVE:
		if (action.a == -1) action.a = e.Speed;
		e.CurrentSpeed(action.a);
		if (action.target != nullptr)
		{
			const Vector2 me = e.Position(), target = action.target->Position();
			TurnToFace(action.towards ? target : 2.0f * me - target, e.TurnSpeed);
			if (!e.LockFlip) e.Flip(e.X() > action.target->X() ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
		}
		return true;
	case LogicAction::MOVE_DIRECTION:
		if (action.a == -1) action.a = e.Speed;
		e.CurrentSpeed(action.a);
		e.Heading(!action.basedOnFlip ? action.min : Vector2(e.Flip() == SpriteEffects::None ? 1.0f : -1.0f, 0));
		return true;
	case LogicAction::CHASE:
		if (action.b == -1) action.b = e.Speed;
		e.CurrentSpeed(action.b);
		if (action.target != nullptr)
		{
			m_counter = action.a;
			m_relative = Vector2((float) CDGMath::RandomInt((int) action.min.X, (int) action.max.X), (float) CDGMath::RandomInt((int) action.min.Y, (int) action.max.Y));
			Seek(action, 1 / 60.0f, true);
		}
		else
			m_counter = 0;
		break;
	case LogicAction::GROUND_CHECK:
		return e.IsTouchingGround();
	}
	return action.parallel || Done(action);
}

/* ---- LogicBlock ---- */

void LogicBlock::Add(const LogicSet &set)
{
	m_sets.push_back(std::unique_ptr<LogicSet>(new LogicSet(set)));
	m_sets.back()->m_block = this;
}

void LogicBlock::RunLogicBlock(const std::vector<int> &percentages)
{
	if (m_sets.empty()) return;
	m_isActive = true;
	const int chance = CDGMath::RandomInt(1, 100);
	int total = 0;
	size_t pick = m_sets.size() - 1;
	for (size_t i = 0; i + 1 < m_sets.size() && i < percentages.size(); i++)
	{
		total += percentages[i];
		if (chance <= total)
		{
			pick = i;
			break;
		}
	}
	m_active = m_sets[pick].get();
	m_active->Execute();
}

void LogicBlock::StopLogicBlock()
{
	for (std::unique_ptr<LogicSet> &set : m_sets) set->Stop();
	m_isActive = false;
}

void LogicBlock::Update(float elapsed)
{
	if (!m_isActive) return;
	for (size_t i = 0; i < m_sets.size(); i++)
		if (m_sets[i]->IsActive()) m_sets[i]->Update(elapsed);
}

void LogicBlock::ClearAllLogicSets()
{
	m_sets.clear();
	m_active = nullptr;
	m_isActive = false;
}

/* ---- the actions ---- */

LogicAction RunFunctionLogicAction(std::function<void()> run)
{
	LogicAction a;
	a.run = std::move(run);
	return a;
}

LogicAction DelayLogicAction(float min, float max)
{
	LogicAction a;
	a.kind = LogicAction::DELAY;
	a.a = min;
	a.b = max;
	return a;
}

LogicAction ChangeSpriteLogicAction(const char *sprite, bool play, bool loop)
{
	LogicAction a;
	a.kind = LogicAction::CHANGE_SPRITE;
	a.text = sprite;
	a.play = play;
	a.loop = loop;
	return a;
}

LogicAction PlayAnimationLogicAction(const char *from, const char *to, bool loop)
{
	LogicAction a;
	a.kind = LogicAction::PLAY_ANIMATION;
	a.text = from;
	a.text2 = to;
	a.loop = loop;
	return a;
}

LogicAction PlayAnimationLogicAction(int from, int to, bool loop)
{
	LogicAction a;
	a.kind = LogicAction::PLAY_ANIMATION;
	a.from = from;
	a.to = to;
	a.loop = loop;
	return a;
}

LogicAction PlayAnimationLogicAction(bool loop)
{
	LogicAction a;
	a.kind = LogicAction::PLAY_ANIMATION;
	a.loop = loop;
	return a;
}

LogicAction StopAnimationLogicAction()
{
	return RunFunctionLogicAction([] { s_enemy->StopAnimation(); });
}

LogicAction MoveLogicAction(GameObj *target, bool towards, float speed)
{
	LogicAction a;
	a.kind = LogicAction::MOVE;
	a.target = target;
	a.towards = towards;
	a.a = speed;
	return a;
}

LogicAction MoveDirectionLogicAction(float speed)
{
	LogicAction a;
	a.kind = LogicAction::MOVE_DIRECTION;
	a.basedOnFlip = true;
	a.a = speed;
	return a;
}

LogicAction MoveDirectionLogicAction(Vector2 direction, float speed)
{
	LogicAction a = MoveDirectionLogicAction(speed);
	a.basedOnFlip = false;
	a.min = direction;
	return a;
}

LogicAction ChaseLogicAction(GameObj *target, Vector2 min, Vector2 max, bool towards, float duration, float speed)
{
	LogicAction a;
	a.kind = LogicAction::CHASE;
	a.target = target;
	a.towards = towards;
	a.a = duration;
	a.b = speed;
	a.min = min;
	a.max = max;
	return a;
}

LogicAction ChaseLogicAction(GameObj *target, bool towards, float duration, float speed)
{
	return ChaseLogicAction(target, Vector2(), Vector2(), towards, duration, speed);
}

LogicAction TeleportLogicAction(GameObj *target, Vector2 min, Vector2 max)
{
	return RunFunctionLogicAction([target, min, max]
	{
		s_enemy->Position(target->Position() + Vector2((float) CDGMath::RandomInt((int) min.X, (int) max.X), (float) CDGMath::RandomInt((int) min.Y, (int) max.Y)));
	});
}

LogicAction GroundCheckLogicAction()
{
	LogicAction a;
	a.kind = LogicAction::GROUND_CHECK;
	return a;
}

LogicAction JumpLogicAction(float height)
{
	return RunFunctionLogicAction([height] { s_enemy->AccelerationY(height > 0 ? -height : -s_enemy->JumpHeight); });
}

LogicAction LockFaceDirectionLogicAction(bool lock, int direction)
{
	return RunFunctionLogicAction([lock, direction]
	{
		s_enemy->LockFlip = lock;
		if (direction != 0) s_enemy->Flip(direction > 0 ? SpriteEffects::None : SpriteEffects::FlipHorizontally);
	});
}

LogicAction Play3DSoundLogicAction(std::initializer_list<const char *> cues)
{
	std::vector<const char *> list(cues);
	return RunFunctionLogicAction([list]
	{
		/* "Blank" among the cues: sometimes nothing is heard */
		const char *cue = list[rand() % list.size()];
		if (strcmp(cue, "Blank") != 0) Audio::PlaySound3D(s_enemy->DistanceToPlayer, { cue });
	});
}

LogicAction FireProjectileLogicAction(const ProjectileData &data)
{
	return RunFunctionLogicAction([data] { s_enemy->LevelScreen()->FireProjectile(data); });
}

} // namespace RogueCastle
