/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Dummy.cs: the
 * courtyard's training dummy. It never dies, and makes a face when hit.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_DUMMY_H
#define ROGUE_CASTLE_ENEMY_OBJ_DUMMY_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Dummy : public EnemyObj
{
public:
	EnemyObj_Dummy(PlayerObj *target, EnemyDifficulty difficulty);
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;

protected:
	void InitializeEV() override;
	void RunBasicLogic() override {}
};

} // namespace RogueCastle

#endif
