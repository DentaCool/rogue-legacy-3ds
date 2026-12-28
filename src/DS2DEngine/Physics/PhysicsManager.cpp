/* Port of DS2DEngine/src/Physics/PhysicsManager.cs. */
#include "PhysicsManager.h"
#include "../../debugflags.h"
#include <algorithm>
#include <cstdio>
#include "../CollisionMath.h"
#include "../Consts.h"

namespace DS2DEngine
{

bool IPhysicsObj::Woken = false;

PhysicsManager::PhysicsManager()
	: m_gravity(0, 0)
{
	TerminalVelocity = 1000;
}

void PhysicsManager::AddObject(IPhysicsObj *obj)
{
	std::vector<IPhysicsObj *> &list = obj->IsStatic() ? m_poList : m_dynamicList;
	for (IPhysicsObj *o : list)
		if (o == obj)
			return;
	if (obj->IsStatic())
		m_staticDirty = true;
	else
	{
		m_dynamicList.push_back(obj);
		IPhysicsObj::Woken = true;
		/* Its boxes are still where it was built: outside of the active
		 * bounds it would never move, nor be hit */
		obj->UpdateCollisionBoxes();
	}
	m_poList.push_back(obj);
}

void PhysicsManager::RemoveObject(IPhysicsObj *obj)
{
	if (obj->IsStatic())
		m_staticDirty = true;
	for (size_t i = 0; i < m_dynamicList.size(); i++)
		if (m_dynamicList[i] == obj)
		{
			m_dynamicList.erase(m_dynamicList.begin() + i);
			IPhysicsObj::Woken = true;
			break;
		}
	for (size_t i = 0; i < m_poList.size(); i++)
	{
		if (m_poList[i] == obj)
		{
			m_poList.erase(m_poList.begin() + i);
			return;
		}
	}
}

void PhysicsManager::SetGravity(float xGrav, float yGrav)
{
	m_gravity = Vector2(xGrav, yGrav);
}

void PhysicsManager::Update(GameTime *gameTime)
{
	float elapsedTime = (float) gameTime->ElapsedGameTime;

	/* Only the objects near the active bounds are simulated (see the
	 * header: the whole castle is too much for the pair pass). Rebuilt
	 * here, at the START of the step: objects deleted between frames
	 * (killed projectiles) must not survive in the list. */
	m_active.clear();
	bool hasBounds = m_activeBounds.Width > 0;
	if (m_staticDirty || m_staticBounds.X != m_activeBounds.X || m_staticBounds.Y != m_activeBounds.Y
	    || m_staticBounds.Width != m_activeBounds.Width || m_staticBounds.Height != m_activeBounds.Height)
	{
		m_staticActive.clear();
		for (IPhysicsObj *obj : m_poList)
			if (obj->IsStatic() && (!hasBounds || CollisionMath::Intersects(obj->TerrainBounds(), m_activeBounds)))
				m_staticActive.push_back(obj);
		m_staticBounds = m_activeBounds;
		m_staticDirty = false;
	}
	/* The moving objects of the other rooms sleep: only asked again when the
	 * bounds change, or when one of them says that it moved */
	if (IPhysicsObj::Woken || m_nearBounds.X != m_activeBounds.X || m_nearBounds.Y != m_activeBounds.Y
	    || m_nearBounds.Width != m_activeBounds.Width || m_nearBounds.Height != m_activeBounds.Height)
	{
		m_nearList.clear();
		for (IPhysicsObj *obj : m_dynamicList)
		{
			obj->Asleep = hasBounds && obj->SaysWhenItMoves() && !CollisionMath::Intersects(obj->TerrainBounds(), m_activeBounds);
			if (!obj->Asleep) m_nearList.push_back(obj);
		}
		m_nearBounds = m_activeBounds;
		IPhysicsObj::Woken = false;
	}
	m_active = m_staticActive;
	const size_t statics = m_active.size();
	for (IPhysicsObj *obj : m_nearList)
	{
		if (hasBounds && !CollisionMath::Intersects(obj->TerrainBounds(), m_activeBounds))
			continue;
		m_active.push_back(obj);
	}

	if (rl_trace())
	{
		static int frames = 0;
		if (++frames % 120 == 0) fprintf(stderr, "physics: %zu objects, %zu active\n", m_poList.size(), m_active.size());
	}
	/* Gravity + physics step (PhysicsManager.cs line 76). */
	for (size_t i = statics; i < m_active.size(); i++)   /* the walls have no weight */
	{
		IPhysicsObj *weightedObj = m_active[i];
		if (!weightedObj->Visible())
			continue;
		if (weightedObj->DisableAllWeight())
			continue;
		if (weightedObj->IsWeighted())
		{
			Vector2 gravity(m_gravity.X * elapsedTime, m_gravity.Y * elapsedTime);
			if (weightedObj->AccelerationXEnabled() && !weightedObj->DisableGravity())
				weightedObj->AccelerationX(weightedObj->AccelerationX() + gravity.X);
			if (weightedObj->AccelerationYEnabled() && !weightedObj->DisableGravity())
				weightedObj->AccelerationY(weightedObj->AccelerationY() + gravity.Y);
			if (weightedObj->AccelerationY() > (float) TerminalVelocity)
				weightedObj->AccelerationY((float) TerminalVelocity);
		}
		/* Unweighted objects (flying enemies) still apply their
		 * acceleration: the knockback (PhysicsManager.cs line 104) */
		weightedObj->UpdatePhysics(gameTime);
		if (!weightedObj->DisableHitboxUpdating())
			weightedObj->UpdateCollisionBoxes();
	}

	/* The rectangle around each object's boxes, a little larger: the
	 * pair pass moves objects (the MTD pushes) after it is built */
	m_activeRects.resize(m_active.size());
	for (size_t i = 0; i < statics; i++)   /* a wall's boxes are its bounds */
	{
		const Rectangle r = m_active[i]->TerrainBounds();
		m_activeRects[i] = Rectangle(r.X - 16, r.Y - 16, r.Width + 32, r.Height + 32);
	}
	int allX0 = INT32_MAX, allY0 = INT32_MAX, allX1 = INT32_MIN, allY1 = INT32_MIN;   /* around everything that moves */
	for (size_t i = statics; i < m_active.size(); i++)
	{
		int x0 = INT32_MAX, y0 = INT32_MAX, x1 = INT32_MIN, y1 = INT32_MIN;
		for (CollisionBox *box : m_active[i]->CollisionBoxes())
		{
			if (box->Type() == Consts::NULL_HITBOX) continue;
			Rectangle r = box->AbsRect();
			if (r.X < x0) x0 = r.X;
			if (r.Y < y0) y0 = r.Y;
			if (r.X + r.Width > x1) x1 = r.X + r.Width;
			if (r.Y + r.Height > y1) y1 = r.Y + r.Height;
		}
		m_activeRects[i] = x0 > x1 ? Rectangle(0, 0, 0, 0) : Rectangle(x0 - 16, y0 - 16, x1 - x0 + 32, y1 - y0 + 32);
		if (x0 > x1) continue;
		allX0 = std::min(allX0, x0 - 16);
		allY0 = std::min(allY0, y0 - 16);
		allX1 = std::max(allX1, x1 + 16);
		allY1 = std::max(allY1, y1 + 16);
	}

	/* Which of the moving objects can meet a rectangle, without asking each:
	 * the space around them all is cut into 32 columns and 32 rows. Bit k of
	 * m_before[c] says that the k-th one starts in column c or before, of
	 * m_after[c] that it ends in column c or after; the same for the rows. */
	const size_t moving = m_active.size() - statics, words = (moving + 31) / 32;
	enum { SLICES = 32 };
	const int sliceW = allX0 < allX1 ? (allX1 - allX0) / SLICES + 1 : 1, sliceH = allY0 < allY1 ? (allY1 - allY0) / SLICES + 1 : 1;
	auto slice = [](int at, int from, int size) { const int c = at <= from ? 0 : (at - from) / size; return c < SLICES ? c : SLICES - 1; };
	m_slices.assign(4 * SLICES * words, 0);
	uint32_t *const before = m_slices.data(), *const after = before + SLICES * words, *const above = after + SLICES * words, *const below = above + SLICES * words;
	for (size_t k = 0; k < moving; k++)
	{
		const Rectangle &r = m_activeRects[statics + k];
		if (r.Width == 0) continue;
		const size_t w = k / 32;
		const uint32_t bit = 1u << (k % 32);
		before[slice(r.X, allX0, sliceW) * words + w] |= bit;
		after[slice(r.X + r.Width, allX0, sliceW) * words + w] |= bit;
		above[slice(r.Y, allY0, sliceH) * words + w] |= bit;
		below[slice(r.Y + r.Height, allY0, sliceH) * words + w] |= bit;
	}
	for (size_t at = words; at < SLICES * words; at++)
	{
		before[at] |= before[at - words];
		above[at] |= above[at - words];
		const size_t back = SLICES * words - 1 - at;
		after[back] |= after[back + words];
		below[back] |= below[back + words];
	}

	/* Pair collision pass (PhysicsManager.cs line 128), in the original's
	 * order. The rectangles come first: nearly every pair stops there,
	 * without asking the objects. Two walls have nothing to say to each
	 * other. */
	for (size_t i = 0; i < m_active.size(); i++)
	{
		const Rectangle first = m_activeRects[i];
		const int firstRight = first.X + first.Width, firstBottom = first.Y + first.Height;
		if (first.Width == 0 || first.X >= allX1 || firstRight <= allX0 || first.Y >= allY1 || firstBottom <= allY0)
			continue;
		IPhysicsObj *firstObj = m_active[i];
		bool asked = false;
		const uint32_t *const startBefore = before + slice(firstRight, allX0, sliceW) * words, *const endAfter = after + slice(first.X, allX0, sliceW) * words;
		const uint32_t *const startAbove = above + slice(firstBottom, allY0, sliceH) * words, *const endBelow = below + slice(first.Y, allY0, sliceH) * words;
		const size_t from = i < statics ? 0 : i + 1 - statics;
		size_t word = from / 32;
		uint32_t near = 0;
		if (word < words) near = startBefore[word] & endAfter[word] & startAbove[word] & endBelow[word] & (0xFFFFFFFFu << (from % 32));
		for (;;)
		{
			while (near == 0 && ++word < words) near = startBefore[word] & endAfter[word] & startAbove[word] & endBelow[word];
			if (near == 0) break;
			const size_t j = statics + word * 32 + (size_t) __builtin_ctz(near);
			near &= near - 1;
			const Rectangle &second = m_activeRects[j];
			if (firstRight <= second.X || first.X >= second.X + second.Width || firstBottom <= second.Y || first.Y >= second.Y + second.Height)
				continue;
			if (!asked && (!firstObj->IsCollidable() || !firstObj->Visible()))
				break;
			asked = true;
			IPhysicsObj *secondObj = m_active[j];

			/* Same-type objects (walls with walls, enemies with enemies)
			 * do not collide unless they opt in. */
			if (firstObj->CollisionTypeTag() == secondObj->CollisionTypeTag() &&
			    !firstObj->SameTypesCollide() && !secondObj->SameTypesCollide())
				continue;
			if (!secondObj->IsCollidable() || !secondObj->Visible())
				continue;

			for (CollisionBox *firstBox : firstObj->CollisionBoxes())
			{
				if (firstBox->Type() == Consts::NULL_HITBOX)
					continue;
				for (CollisionBox *secondBox : secondObj->CollisionBoxes())
				{
					if (secondBox->Type() == Consts::NULL_HITBOX)
						continue;
					if (firstBox->Type() == Consts::TERRAIN_HITBOX && secondBox->Type() == Consts::TERRAIN_HITBOX)
					{
						if (CollisionBox::Intersects(*firstBox, *secondBox))
						{
							firstObj->CollisionResponse(firstBox, secondBox, Consts::COLLISIONRESPONSE_TERRAIN);
							secondObj->CollisionResponse(secondBox, firstBox, Consts::COLLISIONRESPONSE_TERRAIN);
						}
					}
					/* Weapon vs body (PhysicsManager.cs line 167): the
					 * weapon owner gets FIRSTBOXHIT, the body owner
					 * SECONDBOXHIT, and vice versa. */
					else if ((firstBox->Type() == Consts::WEAPON_HITBOX && secondBox->Type() == Consts::BODY_HITBOX)
					         || (firstBox->Type() == Consts::BODY_HITBOX && secondBox->Type() == Consts::WEAPON_HITBOX))
					{
						if (rl_hits())
							fprintf(stderr, "wxb: t1=%d t2=%d f=[%d,%d %dx%d] s=[%d,%d %dx%d] int=%d\n",
							        firstObj->CollisionTypeTag(), secondObj->CollisionTypeTag(),
							        firstBox->AbsRect().X, firstBox->AbsRect().Y, firstBox->AbsRect().Width, firstBox->AbsRect().Height,
							        secondBox->AbsRect().X, secondBox->AbsRect().Y, secondBox->AbsRect().Width, secondBox->AbsRect().Height,
							        (int) CollisionMath::Intersects(firstBox->AbsRect(), secondBox->AbsRect()));
						if (CollisionBox::Intersects(*firstBox, *secondBox))
						{
							/* PhysicsManager.cs line 170: the object whose
							 * box is the BODY receives FIRSTBOXHIT, the one
							 * whose box is the WEAPON receives SECONDBOXHIT
							 * (EnemyObj handles FIRSTBOXHIT = "player has
							 * hit enemy", PlayerObj checks the box types). */
							if (firstBox->Type() == Consts::WEAPON_HITBOX)
							{
								firstObj->CollisionResponse(firstBox, secondBox, Consts::COLLISIONRESPONSE_SECONDBOXHIT);
								secondObj->CollisionResponse(secondBox, firstBox, Consts::COLLISIONRESPONSE_FIRSTBOXHIT);
							}
							else
							{
								firstObj->CollisionResponse(firstBox, secondBox, Consts::COLLISIONRESPONSE_FIRSTBOXHIT);
								secondObj->CollisionResponse(secondBox, firstBox, Consts::COLLISIONRESPONSE_SECONDBOXHIT);
							}
						}
					}
				}
			}
		}
	}
}

} // namespace DS2DEngine
