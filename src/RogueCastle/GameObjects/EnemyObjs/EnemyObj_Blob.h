/* Port of RogueCastle/src/Game Objects/EnemyObjs/EnemyObj_Blob.cs: the
 * slime walks towards the player and hops onto them; the advanced and
 * expert versions leave a damage shield behind when they jump. The
 * miniboss (Alexander, the giant blob that splits) uses the same hop with
 * the boss sprites; the splitting itself is not ported yet.
 */
#ifndef ROGUE_CASTLE_ENEMY_OBJ_BLOB_H
#define ROGUE_CASTLE_ENEMY_OBJ_BLOB_H

#include "EnemyObj.h"

namespace RogueCastle
{

class EnemyObj_Blob : public EnemyObj
{
public:
	void Kill(bool giveXP = true) override;
	void ChangeNeoStats(float blobSizeChange, float blobSpeedChange, int numHits);
	EnemyObj_Blob(PlayerObj *target, EnemyDifficulty difficulty);

protected:
	void InitializeEV() override;
	void UpdateEnemy(GameTime *gameTime) override;
	/* EnemyObj_Blob.cs line 735: at 0 hp it refills, shrinks, speeds up
	 * and splits off a smaller blob, until its NumHits run out */
	void HitEnemy(int damage, Vector2 collisionPt, bool isPlayer) override;
	int NumHits = 2;
	float BlobSizeChange = 0.725f, BlobSpeedChange = 2.0f;

private:
	void InitializeOne(EnemyDifficulty difficulty);

	float JumpDelay = 0.4f;   /* EnemyObj_Blob.cs line 34 */
	/* the original's logic */
	bool InitializeLogic() override;
	void RunBasicLogic() override;
	void RunAdvancedLogic() override;
	void RunExpertLogic() override;
	void RunMinibossLogic() override;
	LogicBlock m_generalBasicLB;
	LogicBlock m_generalAdvancedLB;
	LogicBlock m_generalExpertLB;
	LogicBlock m_generalCooldownLB;
	LogicBlock m_generalMiniBossLB;
	LogicBlock m_generalBossCooldownLB;
	LogicBlock m_generalNeoLB;
	float ExpertBlobProjectileDuration = 5.0f;
	void FlingAway(EnemyObj *enemy) const;
};

} // namespace RogueCastle

#endif
