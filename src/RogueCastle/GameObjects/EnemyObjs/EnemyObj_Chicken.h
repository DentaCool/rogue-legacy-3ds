/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Chicken.cs:
 * the golden chicken flutters left and right around the room (one hit
 * kills it - it drops the gold).
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_CHICKEN_H
#define ROGUE_CASTLE_ENEMY_OBJ_CHICKEN_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Chicken : public EnemyObj
{
public:
	EnemyObj_Chicken(PlayerObj *target, EnemyDifficulty difficulty);
	void HarmlessFor(float seconds) { m_harmless = seconds; IsCollidableFlag = false; }   /* MakeCollideable */
	void Update(GameTime *gameTime) override
	{
		if (m_harmless > 0 && (m_harmless -= (float) gameTime->ElapsedGameTime) <= 0) IsCollidableFlag = true;
		EnemyObj::Update(gameTime);
	}

protected:
	void InitializeEV() override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	float m_harmless = 0;
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
};

} // namespace RogueCastle

#endif
