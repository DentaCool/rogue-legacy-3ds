/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Portrait.cs:
 * the haunted painting shakes when the player lingers near it, and
 * flies after them when they walk away (the original's weight tables do
 * exactly that). The advanced, expert and miniboss chases open with a
 * ghost projectile spread. The visual shake offset and the miniboss's
 * random inner picture are not ported.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_PORTRAIT_H
#define ROGUE_CASTLE_ENEMY_OBJ_PORTRAIT_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Portrait : public EnemyObj
{
public:
	void CollisionResponse(DS2DEngine::CollisionBox *thisBox, DS2DEngine::CollisionBox *otherBox,
	                       int collisionResponseType) override;
	EnemyObj_Portrait(PlayerObj *target, EnemyDifficulty difficulty);
	~EnemyObj_Portrait() override;
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;
	void Draw(DS2DEngine::Camera2D *camera) override;

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	bool m_shake = false;     // Shake: the warning wobble
	bool m_chasing = false;   // Chasing: awake, spinning after the hero
	bool m_giant = false;
	float m_time = 0;
	std::string m_picture;   /* the painting in the frame */
	DS2DEngine::SpriteObj *m_face = nullptr;   /* the painting, then the true face */
	void ChasePlayer();
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowProjectiles(LogicSet &ls, bool useBossProjectile);
	void ThrowExpertProjectiles(LogicSet &ls, bool useBossProjectile);
	void ThrowAdvancedProjectiles(LogicSet &ls, bool useBossProjectile);
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
};

} // namespace RogueCastle

#endif
