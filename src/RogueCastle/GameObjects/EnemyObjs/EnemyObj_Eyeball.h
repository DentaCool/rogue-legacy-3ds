/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Eyeball.cs: the
 * flying eyeball hovers in place and fires projectiles at the player
 * (homing only in the sense of the original: the heading is locked on the
 * player's position at fire time). The expert fans three shots, the
 * miniboss (Khidr) alternates a cardinal spin, a spray and random shots.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_EYEBALL_H
#define ROGUE_CASTLE_ENEMY_OBJ_EYEBALL_H

#include "EnemyObj.h"
#include "../../../DS2DEngine/GameObjs/SpriteObj.h"

namespace RogueCastle
{

class EnemyObj_Eyeball : public EnemyObj
{
public:
	void ResetState() override;
	EnemyObj_Eyeball(PlayerObj *target, EnemyDifficulty difficulty);

	/* C# property PupilOffset (tweened by LockEyeball/UnlockEyeball). */
	int PupilOffset() const { return (int) m_pupilOffset; }
	void PupilOffset(int value) { m_pupilOffset = value; }
	void ChangeToBossPupil();

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	DS2DEngine::SpriteObj *m_pupil = nullptr;
	float FireballDelay = 0.5f;   /* EnemyObj_Eyeball.cs line 31 */
	/* the original's logic */
	bool InitializeLogic() override;
	void ThrowRandomProjectiles();
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalCooldownLB;
	LogicBlock m_generalNeoLB;
	void ThrowThreeProjectiles(LogicSet &ls);
	void ThrowCardinalProjectiles(int startProjIndex, bool randomizeFlipper, int flipper);
	void ThrowSprayProjectiles(bool firstShot);
	/* the calls to come (Tween.RunFunction) */
	float m_cardinalTimer = 0, m_sprayTimer = 0;
	int m_cardinalIndex = 0, m_cardinalFlipper = 1;
	/* LockEyeball / UnlockEyeball: PupilOffset's way */
	void MovePupil(float to);
	float m_pupilOffset = 4, m_pupilFrom = 4, m_pupilTo = 4, m_pupilTime = 1;
};

} // namespace RogueCastle

#endif
