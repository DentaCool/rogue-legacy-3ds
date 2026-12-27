/* Port of DS2DEngine/src/CDGMath.cs (the parts the enemies use). */
#ifndef DS2D_CDG_MATH_H
#define DS2D_CDG_MATH_H

#include "Types.h"
#include <cmath>
#include <cstdlib>

namespace CDGMath
{

inline float ToRadians(float degrees) { return degrees * (float) M_PI / 180.0f; }
inline float ToDegrees(float radians) { return radians * 180.0f / (float) M_PI; }
/* both ends included */
inline int RandomInt(int min, int max) { return max <= min ? min : min + rand() % (max - min + 1); }
inline float RandomFloat(float min, float max) { return min + (max - min) * ((float) rand() / (float) RAND_MAX); }
/* the original's bias: -1 one time in three */
inline int RandomPlusMinus() { return RandomInt(0, 2) < 1 ? -1 : 1; }
/* MathHelper.WrapAngle */
inline float WrapAngle(float radians)
{
	radians = fmodf(radians, 2 * (float) M_PI);
	if (radians > (float) M_PI) radians -= 2 * (float) M_PI;
	else if (radians <= -(float) M_PI) radians += 2 * (float) M_PI;
	return radians;
}
inline float AngleBetweenPts(Vector2 a, Vector2 b) { return ToDegrees(atan2f(b.Y - a.Y, b.X - a.X)); }
inline float DistanceBetweenPts(Vector2 a, Vector2 b) { return hypotf(b.X - a.X, b.Y - a.Y); }
inline Vector2 GetCirclePosition(float angle, float distance, Vector2 centre)
{
	return Vector2(centre.X + cosf(ToRadians(angle)) * distance, centre.Y + sinf(ToRadians(angle)) * distance);
}
inline Vector2 AngleToVector(float angle) { return Vector2(cosf(ToRadians(angle)), sinf(ToRadians(angle))); }

} // namespace CDGMath

#endif
