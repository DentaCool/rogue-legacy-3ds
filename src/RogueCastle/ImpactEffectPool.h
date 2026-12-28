/* Port of RogueCastle/src/ImpactEffectPool.cs: the short-lived sprites of the
 * game (hits, deaths, dust, dash and jump trails, spell portals, sparkles).
 *
 * The C# drives them with Tweener; here each effect carries its few tweens
 * itself. A C# trick to know when reading both: "Opacity = 1; Tween.To(...,
 * delay, "Opacity", "0"); Opacity = 0" only sets the start value of the
 * second tween, so the tweens below name both of their ends.
 */
#ifndef ROGUE_CASTLE_IMPACT_EFFECT_POOL_H
#define ROGUE_CASTLE_IMPACT_EFFECT_POOL_H

#include "../DS2DEngine/GameObjs/SpriteObj.h"
#include <vector>

namespace RogueCastle
{

class ImpactEffectPool
{
public:
	ImpactEffectPool();
	~ImpactEffectPool();
	ImpactEffectPool(const ImpactEffectPool &) = delete;
	ImpactEffectPool &operator=(const ImpactEffectPool &) = delete;

	void Update(GameTime *gameTime);
	void Draw(DS2DEngine::Camera2D *camera);
	void DestroyAllEffects();
	int ActiveCount() const { return m_active; }

	void DisplayEnemyImpactEffect(Vector2 position);
	void DisplayPlayerImpactEffect(Vector2 position);
	void DisplayBlockImpactEffect(Vector2 position, Vector2 scale);
	void DisplayDeathEffect(Vector2 position);
	void DisplaySpawnEffect(Vector2 position);
	void DisplayChestSparkleEffect(Vector2 position, float delay = 0);
	void DoorSparkleEffect(const Rectangle &rect);
	void DisplayDoubleJumpEffect(Vector2 position);
	void DisplayDashEffect(Vector2 position, bool flip);
	void DisplayDustEffect(Vector2 position);
	void DisplayDustEffect(const DS2DEngine::GameObj *obj);
	void TurretFireEffect(Vector2 position, Vector2 scale);
	void DisplayExplosionEffect(Vector2 position, float delay = 0);
	void StartInverseEmit(Vector2 position);
	void BlackSmokeEffect(const DS2DEngine::GameObj *obj);
	void BlackSmokeEffect(Vector2 position, Vector2 scale);
	void DisplayFountainShatterSmoke(const DS2DEngine::GameObj *sprite);
	void CrowDestructionEffect(Vector2 position);
	void CrowSmokeEffect(Vector2 position);
	void SpellCastEffect(Vector2 position, float angle, bool megaSpell);
	void WoodChipEffect(Vector2 position);
	void SkillTreeDustEffect(Vector2 position, float length, bool horizontal = true);
	void DestroyFireballBoss(Vector2 position);
	void CarnivalGoldEffect(Vector2 startPos, Vector2 endPos, int numCoins);
	void AssassinCastEffect(Vector2 position);
	void NinjaDisappearEffect(const DS2DEngine::GameObj *obj);
	void NinjaAppearEffect(const DS2DEngine::GameObj *obj);
	void DisplayFusRoDahText(Vector2 position);
	void DisplayCriticalText(Vector2 position);
	void DisplayText(const char *spriteName, Vector2 position, float radius);
	void DisplayTanookiEffect(const DS2DEngine::GameObj *obj);
	void DisplayMusicNote(Vector2 position);
	void DisplayQuestionMark(Vector2 position);
	void DisplayIceParticleEffect(const DS2DEngine::GameObj *sprite);
	void DisplayFireParticleEffect(const DS2DEngine::GameObj *sprite);
	void DisplayEarthParticleEffect(const DS2DEngine::GameObj *sprite);

	/* ProjectileObj.RunDestroyAnimation, the picture only: the projectile
	 * itself is freed at once, a copy of its sprite plays its end. */
	void ProjectileDestroyed(const std::string &spriteName, Vector2 position, Vector2 scale,
	                         float rotation, SpriteEffects flip, const Color &colour, bool hitPlayer);

	/* Rectangle.Intersect(a, b).Center */
	static Vector2 ImpactPoint(const Rectangle &a, const Rectangle &b);

private:
	enum Property { PROP_X, PROP_Y, PROP_SCALEX, PROP_SCALEY, PROP_ROTATION, PROP_OPACITY };
	enum Ease { EASE_NONE, QUAD_IN, QUAD_OUT, QUAD_IN_OUT, BACK_IN, BACK_OUT_LARGE };
	struct Tween { Property property; Ease ease; float from, to, delay, duration; };
	struct Effect
	{
		DS2DEngine::SpriteObj *sprite = nullptr;
		Tween tweens[8];
		int numTweens = 0;
		float time = 0;      /* below 0: not started */
		float life = 0;      /* 0: until its animation ends */
		void To(Property p, float from, float to, float duration, Ease ease = EASE_NONE, float delay = 0);
		void By(Property p, float amount, float duration, Ease ease = EASE_NONE, float delay = 0);
		void Fade(float in, float outDelay, float out, float peak = 1);
	};
	/* The C# pool is larger; past this the picture is a blur anyway and
	 * the 3DS draws each one as a quad of its own */
	static const int MAX_EFFECTS = 160;
	std::vector<Effect> m_effects;   /* the first m_active are playing */
	int m_active = 0;
	uint32_t m_random = 0x2545F491u;

	/* nullptr when the pool is full or the sprite's sheet is not loaded.
	 * The pointer is good until the next CheckOut. */
	Effect *CheckOut(const char *spriteName, Vector2 position, bool loop, float life);
	void Puff(const char *spriteName, Vector2 position);
	void Dust(Vector2 position, Vector2 scale, int range, float rotation, float fadeOut);
	void Particle(const char *spriteName, const DS2DEngine::GameObj *obj, float fromScale, float toScale, float rotation, int minX, int maxX, int minY, int maxY);
	/* Its own generator: the pictures must not disturb the game's rand() */
	uint32_t Next();
	int RandomInt(int min, int max);
	float RandomFloat(float min, float max);
};

} // namespace RogueCastle

#endif
