/* Port of ProjectileData (RogueCastle/src/Managers/ProjectileManager.cs
 * line 387): the blueprint of a shot, given to
 * ProceduralLevelScreen::FireProjectile. */
#ifndef ROGUE_CASTLE_PROJECTILE_DATA_H
#define ROGUE_CASTLE_PROJECTILE_DATA_H

#include "../../DS2DEngine/Types.h"
#include <string>

namespace DS2DEngine { class GameObj; }

namespace RogueCastle
{

class EnemyObj;
class PlayerObj;

struct ProjectileData
{
	explicit ProjectileData(EnemyObj *source) : SourceEnemy(source) {}
	explicit ProjectileData(PlayerObj *source) : SourcePlayer(source) {}

	bool IsWeighted = false;
	std::string SpriteName;
	EnemyObj *SourceEnemy = nullptr;      /* C# Source: one of the two */
	PlayerObj *SourcePlayer = nullptr;
	DS2DEngine::GameObj *Target = nullptr;
	Vector2 SourceAnchor;
	float AngleOffset = 0;
	Vector2 Angle;                        /* degrees, random between X and Y */
	float RotationSpeed = 0;
	int Damage = 0;
	Vector2 Speed;                        /* random between X and Y */
	Vector2 Scale = Vector2(1, 1);
	bool CollidesWithTerrain = true;
	bool DestroysWithTerrain = true;
	float Lifespan = 10;
	float TurnSpeed = 10;
	bool ChaseTarget = false;
	bool FollowArc = false;
	float StartingRotation = 0;
	bool ShowIcon = true;
	bool IsCollidable = true;
	bool DestroysWithEnemy = true;
	bool LockPosition = false;
	bool CollidesWith1Ways = false;
	bool DestroyOnRoomTransition = true;
	bool CanBeFusRohDahed = true;
	bool IgnoreInvincibleCounter = false;
	bool WrapProjectile = false;
};

} // namespace RogueCastle

#endif
