/* Port of RogueCastle/src/ImpactEffectPool.cs. */
#include "ImpactEffectPool.h"
#include "../Text/Loc.h"
#include <cmath>
#include <utility>

namespace RogueCastle
{

using namespace DS2DEngine;

static const float DEG = 3.14159265f / 180.0f;

ImpactEffectPool::ImpactEffectPool()
{
	m_effects.resize(MAX_EFFECTS);
}

ImpactEffectPool::~ImpactEffectPool()
{
	for (Effect &e : m_effects)
		delete e.sprite;
}

uint32_t ImpactEffectPool::Next()
{
	m_random ^= m_random << 13;
	m_random ^= m_random >> 17;
	m_random ^= m_random << 5;
	return m_random;
}

int ImpactEffectPool::RandomInt(int min, int max)
{
	return min + (int) (Next() % (uint32_t) (max - min + 1));
}

float ImpactEffectPool::RandomFloat(float min, float max)
{
	return min + (max - min) * (float) (Next() >> 8) / 16777215.0f;
}

Vector2 ImpactEffectPool::ImpactPoint(const Rectangle &a, const Rectangle &b)
{
	int left = a.Left() > b.Left() ? a.Left() : b.Left(), right = a.Right() < b.Right() ? a.Right() : b.Right();
	int top = a.Top() > b.Top() ? a.Top() : b.Top(), bottom = a.Bottom() < b.Bottom() ? a.Bottom() : b.Bottom();
	return Vector2((left + right) * 0.5f, (top + bottom) * 0.5f);
}

/* Tweener/Ease: t goes from 0 to 1 */
static float Eased(int ease, float t)
{
	float s;
	switch (ease)
	{
	case 1: return t * t;                                                 /* Quad.EaseIn */
	case 2: return t * (2 - t);                                           /* Quad.EaseOut */
	case 3: return t < 0.5f ? 2 * t * t : 1 - 2 * (1 - t) * (1 - t);      /* Quad.EaseInOut */
	case 4: s = 1.70158f; return t * t * ((s + 1) * t - s);               /* Back.EaseIn */
	case 5: s = 4; t -= 1; return t * t * ((s + 1) * t + s) + 1;          /* Back.EaseOutLarge */
	default: return t;
	}
}

void ImpactEffectPool::Effect::To(Property p, float from, float to, float duration, Ease ease, float delay)
{
	if (numTweens < (int) (sizeof(tweens) / sizeof(tweens[0])))
		tweens[numTweens++] = { p, ease, from, to, delay, duration };
}

void ImpactEffectPool::Effect::By(Property p, float amount, float duration, Ease ease, float delay)
{
	float from = p == PROP_X ? sprite->X() : p == PROP_Y ? sprite->Y() : p == PROP_ROTATION ? sprite->Rotation() : 0;
	To(p, from, from + amount, duration, ease, delay);
}

/* The pair of opacity tweens nearly every effect has */
void ImpactEffectPool::Effect::Fade(float in, float outDelay, float out, float peak)
{
	sprite->Opacity(0);
	To(PROP_OPACITY, 0, peak, in);
	To(PROP_OPACITY, peak, 0, out, EASE_NONE, outDelay);
}

ImpactEffectPool::Effect *ImpactEffectPool::CheckOut(const char *spriteName, Vector2 position, bool loop, float life)
{
	if (m_active >= MAX_EFFECTS || !SpriteSystem::SpriteLibrary::ContainsSprite(spriteName))
		return nullptr;
	Effect &e = m_effects[m_active++];
	if (e.sprite == nullptr)
		e.sprite = new SpriteObj(spriteName);
	else
		e.sprite->ChangeSprite(spriteName);
	/* DestroyEffect's defaults */
	e.sprite->Position(position);
	e.sprite->Scale(Vector2(1, 1));
	e.sprite->Rotation(0);
	e.sprite->Opacity(1);
	e.sprite->OutlineWidth(0);
	e.sprite->TextureColor(Color(255, 255, 255));
	e.sprite->Flip(SpriteEffects::None);
	e.sprite->AnimationDelay(1 / 30.0f);
	e.sprite->PlayAnimation(loop);
	e.numTweens = 0;
	e.time = 0;
	e.life = life;
	return &e;
}

void ImpactEffectPool::Update(GameTime *gameTime)
{
	const float elapsed = (float) gameTime->ElapsedGameTime;
	for (int i = 0; i < m_active; )
	{
		Effect &e = m_effects[i];
		e.time += elapsed;
		/* One frame sprites never stop by themselves: always given a life */
		if (e.life > 0 ? e.time >= e.life : e.time > 0 && !e.sprite->IsAnimating())
		{
			std::swap(m_effects[i], m_effects[--m_active]);
			continue;
		}
		for (int t = 0; t < e.numTweens; t++)
		{
			const Tween &tw = e.tweens[t];
			float at = e.time - tw.delay;
			if (at < 0) continue;
			float v = at >= tw.duration ? tw.to : tw.from + (tw.to - tw.from) * Eased(tw.ease, at / tw.duration);
			switch (tw.property)
			{
			case PROP_X: e.sprite->X(v); break;
			case PROP_Y: e.sprite->Y(v); break;
			case PROP_SCALEX: e.sprite->ScaleX(v); break;
			case PROP_SCALEY: e.sprite->ScaleY(v); break;
			case PROP_ROTATION: e.sprite->Rotation(v); break;
			case PROP_OPACITY: e.sprite->Opacity(v); break;
			}
		}
		i++;
	}
}

void ImpactEffectPool::Draw(Camera2D *camera)
{
	for (int i = 0; i < m_active; i++)
	{
		Effect &e = m_effects[i];
		if (e.time < 0 || e.sprite->ScaleX() == 0 || e.sprite->ScaleY() == 0) continue;
		e.sprite->Draw(camera);
	}
}

void ImpactEffectPool::DestroyAllEffects()
{
	m_active = 0;
}

void ImpactEffectPool::DisplayEnemyImpactEffect(Vector2 position)
{
	if (Effect *e = CheckOut("ImpactEnemy_Sprite", position, false, 0))
		e->sprite->Rotation((float) RandomInt(0, 360));
}

void ImpactEffectPool::DisplayPlayerImpactEffect(Vector2 position)
{
	if (Effect *e = CheckOut("ImpactEnemy_Sprite", position, false, 0))
	{
		e->sprite->TextureColor(Color(255, 165, 0));   /* Color.Orange */
		e->sprite->Rotation((float) RandomInt(0, 360));
	}
}

void ImpactEffectPool::DisplayBlockImpactEffect(Vector2 position, Vector2 scale)
{
	if (Effect *e = CheckOut("ImpactBlock_Sprite", position, false, 0))
	{
		e->sprite->Rotation((float) RandomInt(0, 360));
		e->sprite->Scale(scale);
	}
}

/* The body shared by DisplayDeathEffect, DisplaySpawnEffect and
 * DisplayTanookiEffect: one of their ten clouds */
void ImpactEffectPool::Puff(const char *spriteName, Vector2 position)
{
	const float duration = RandomFloat(0.5f, 1.0f), scale = RandomFloat(0.7f, 0.8f), shrink = RandomFloat(0, 0.1f);
	Effect *e = CheckOut(spriteName, position, true, duration);
	if (e == nullptr) return;
	e->sprite->Scale(Vector2(scale, scale));
	e->sprite->Rotation((float) RandomInt(0, 90));
	e->To(PROP_OPACITY, 1, 0, duration - 0.2f, EASE_NONE, 0.2f);
	e->To(PROP_SCALEX, scale, shrink, duration, BACK_IN);
	e->To(PROP_SCALEY, scale, shrink, duration, BACK_IN);
	e->By(PROP_X, (float) RandomInt(-50, 50), duration, QUAD_OUT);
	e->By(PROP_Y, (float) RandomInt(-50, 50), duration, QUAD_OUT);
	e->By(PROP_ROTATION, (float) RandomInt(145, 190), duration - 0.1f, QUAD_OUT);
}

void ImpactEffectPool::DisplayDeathEffect(Vector2 position)
{
	for (int i = 0; i < 10; i++) Puff("ExplosionBlue_Sprite", position);
}

void ImpactEffectPool::DisplaySpawnEffect(Vector2 position)
{
	for (int i = 0; i < 10; i++) Puff("ExplosionOrange_Sprite", position);
}

void ImpactEffectPool::DisplayTanookiEffect(const GameObj *obj)
{
	for (int i = 0; i < 10; i++)
		Puff("ExplosionBrown_Sprite", obj->Position() + Vector2((float) RandomInt(-30, 30), (float) RandomInt(-30, 30)));
}

void ImpactEffectPool::DisplayChestSparkleEffect(Vector2 position, float delay)
{
	/* StopAnimation comes with the end of the 0.2 s fade */
	Effect *e = CheckOut("LevelUpParticleFX_Sprite", position + Vector2((float) RandomInt(-40, 40), (float) RandomInt(-40, 40)), false, 0.2f);
	if (e == nullptr) return;
	const float scale = RandomFloat(0.2f, 0.5f);
	e->sprite->Scale(Vector2(scale, scale));
	e->sprite->Rotation((float) RandomInt(0, 90));
	e->sprite->Opacity(0);
	e->To(PROP_OPACITY, 0, 1, 0.2f);
	e->time = -delay;
}

void ImpactEffectPool::DoorSparkleEffect(const Rectangle &rect)
{
	Effect *e = CheckOut("LevelUpParticleFX_Sprite", Vector2((float) RandomInt(rect.X, rect.Right()), (float) RandomInt(rect.Y, rect.Bottom())), false, 0.7f);
	if (e == nullptr) return;
	const float scale = RandomFloat(0.3f, 0.5f);
	e->sprite->Scale(Vector2(scale, scale));
	e->sprite->Rotation((float) RandomInt(0, 90));
	e->sprite->Opacity(0);
	e->To(PROP_OPACITY, 0, 1, 0.4f);
	e->By(PROP_ROTATION, (float) RandomInt(-45, 45), 0.6f);
	e->By(PROP_Y, -50, 0.6f);
	e->To(PROP_SCALEX, scale, 0, 0.7f);
	e->To(PROP_SCALEY, scale, 0, 0.7f);
}

void ImpactEffectPool::DisplayDoubleJumpEffect(Vector2 position)
{
	CheckOut("DoubleJumpFX_Sprite", position, false, 0);
}

void ImpactEffectPool::DisplayDashEffect(Vector2 position, bool flip)
{
	Effect *e = CheckOut("DashFX_Sprite", position, false, 0);
	if (e != nullptr && flip)
		e->sprite->Flip(SpriteEffects::FlipHorizontally);
}

void ImpactEffectPool::Dust(Vector2 position, Vector2 scale, int range, float rotation, float fadeOut)
{
	Effect *e = CheckOut("ExplosionBrown_Sprite", position, true, 0.7f);
	if (e == nullptr) return;
	e->sprite->Rotation((float) RandomInt(0, 270));
	e->sprite->Scale(scale);
	e->Fade(0.2f, 0.2f, fadeOut);
	e->By(PROP_ROTATION, rotation, 0.7f);
	e->By(PROP_X, (float) RandomInt(-range, range), 0.7f, QUAD_OUT);
	e->By(PROP_Y, (float) RandomInt(-range, range), 0.7f, QUAD_OUT);
}

void ImpactEffectPool::DisplayDustEffect(Vector2 position)
{
	Dust(position, Vector2(0.8f, 0.8f), 30, 180, 0.5f);
}

void ImpactEffectPool::DisplayDustEffect(const GameObj *obj)
{
	DisplayDustEffect(Vector2(obj->X(), (float) obj->Bounds().Bottom()));
}

void ImpactEffectPool::TurretFireEffect(Vector2 position, Vector2 scale)
{
	Dust(position, scale, 20, (float) RandomInt(-50, 50), 0.4f);
}

void ImpactEffectPool::DisplayExplosionEffect(Vector2 position, float delay)
{
	if (Effect *e = CheckOut("EnemyDeathFX1_Sprite", position, false, 0))
	{
		e->sprite->Scale(Vector2(2, 2));
		e->time = -delay;
	}
}

void ImpactEffectPool::StartInverseEmit(Vector2 position)
{
	for (int i = 0; i < 30; i++)
	{
		const float delay = 0.4f / 30 * i;
		Effect *e = CheckOut("Blank_Sprite", position + Vector2((float) RandomInt(-100, 100), (float) RandomInt(-100, 100)), true, 0.4f);
		if (e == nullptr) return;
		e->sprite->TextureColor(Color(0, 0, 0));
		e->sprite->Scale(Vector2(0, 0));
		e->To(PROP_SCALEX, 0, 2, delay);
		e->To(PROP_SCALEY, 0, 2, delay);
		e->To(PROP_X, e->sprite->X(), position.X, 0.4f - delay, QUAD_IN_OUT, delay);
		e->To(PROP_Y, e->sprite->Y(), position.Y, 0.4f - delay, QUAD_IN_OUT, delay);
	}
}

void ImpactEffectPool::BlackSmokeEffect(const GameObj *obj)
{
	const bool flipped = obj->Flip() == SpriteEffects::FlipHorizontally;
	const Rectangle b = obj->Bounds();
	for (int i = 0; i < 2; i++)
	{
		Effect *e = CheckOut("BlackSmoke_Sprite", Vector2((float) (flipped ? b.Right() : b.Left()), obj->Y() + RandomInt(-40, 40)), true, 2);
		if (e == nullptr) return;
		e->sprite->Rotation((float) RandomInt(-30, 30));
		if (RandomInt(0, 1) == 0) e->sprite->Flip(SpriteEffects::FlipHorizontally);
		e->Fade(0.4f, 0.5f, 1);
		e->By(PROP_X, (float) (RandomInt(50, 100) * (flipped ? 1 : -1)), 1.5f, QUAD_IN_OUT);
		e->By(PROP_Y, (float) RandomInt(-100, 100), 1.5f, QUAD_IN_OUT);
		e->By(PROP_ROTATION, (float) RandomInt(-45, 45), 1.5f, QUAD_IN_OUT);
	}
}

/* line 413 */
void ImpactEffectPool::BlackSmokeEffect(Vector2 position, Vector2 scale)
{
	Effect *e = CheckOut("BlackSmoke_Sprite", position + Vector2((float) RandomInt(-40, 40), (float) RandomInt(-40, 40)), true, 2);
	if (e == nullptr) return;
	e->sprite->Scale(scale);
	e->sprite->Rotation((float) RandomInt(-30, 30));
	e->Fade(0.4f, 0.5f, 1);
	e->By(PROP_X, (float) RandomInt(50, 100), 1.5f, QUAD_IN_OUT);
	e->By(PROP_Y, (float) RandomInt(-100, 100), 1.5f, QUAD_IN_OUT);
	e->By(PROP_ROTATION, (float) RandomInt(-45, 45), 1.5f, QUAD_IN_OUT);
}

/* line 969: three rows of dust, from the foot of the fountain up */
void ImpactEffectPool::DisplayFountainShatterSmoke(const GameObj *sprite)
{
	const Rectangle b = sprite->Bounds();
	int count = 15;
	for (int row = 0; row < 3; row++, count /= 2)
		for (int i = 0; i < count; i++)
		{
			Effect *e = CheckOut("FountainShatterSmoke_Sprite", Vector2(b.Left() + row * 50 + (b.Width - row * 50.0f) / count * i, sprite->Y() - row * 100), true, 4.5f);
			if (e == nullptr) return;
			const float scale = RandomFloat(2, 4);
			e->sprite->Scale(Vector2(0, 0));
			e->Fade(0.5f, RandomFloat(1, 2), 2);
			e->By(PROP_ROTATION, (float) (row == 0 ? RandomInt(-40, 40) : RandomInt(-180, 180)), 4);
			e->By(PROP_X, (float) RandomInt(-20, 20), 3);
			e->By(PROP_Y, (float) RandomInt(-50, -30), 3);
			e->To(PROP_SCALEX, 0, scale, 3);
			e->To(PROP_SCALEY, 0, scale, 3);
		}
}

void ImpactEffectPool::CrowDestructionEffect(Vector2 position)
{
	for (int i = 0; i < 6; i++)
	{
		const bool feather = i >= 2;
		Effect *e = CheckOut(feather ? "CrowFeather_Sprite" : "BlackSmoke_Sprite", position, true, 1.5f);
		if (e == nullptr) return;
		if (feather)
		{
			e->sprite->Scale(Vector2(2, 2));
			e->sprite->Position(position + Vector2((float) RandomInt(-20, 20), (float) RandomInt(-20, 20)));
		}
		e->sprite->Rotation((float) RandomInt(-30, 30));
		e->Fade(feather ? 0.1f : 0.4f, 0.5f, 1);
		e->By(PROP_X, (float) RandomInt(-50, 50), 1.5f, QUAD_IN_OUT);
		e->By(PROP_Y, (float) RandomInt(-50, 50), 1.5f, QUAD_IN_OUT);
		const int turn = feather ? 180 : 45;
		e->By(PROP_ROTATION, (float) RandomInt(-turn, turn), 1.5f, QUAD_IN_OUT);
	}
}

void ImpactEffectPool::CrowSmokeEffect(Vector2 position)
{
	Effect *e = CheckOut("BlackSmoke_Sprite", position + Vector2((float) RandomInt(-40, 40), (float) RandomInt(-40, 40)), true, 1.05f);
	if (e == nullptr) return;
	e->sprite->Scale(Vector2(0.7f, 0.7f));
	e->sprite->Rotation((float) RandomInt(-30, 30));
	e->Fade(0.2f, 0.5f, 0.5f);
	e->By(PROP_X, (float) RandomInt(50, 100), 1, QUAD_IN_OUT);
	e->By(PROP_Y, (float) RandomInt(-100, 100), 1, QUAD_IN_OUT);
	e->By(PROP_ROTATION, (float) RandomInt(-45, 45), 1, QUAD_IN_OUT);
}

void ImpactEffectPool::SpellCastEffect(Vector2 position, float angle, bool megaSpell)
{
	Effect *e = CheckOut("SpellPortal_Sprite", position, false, 0);
	if (e == nullptr) return;
	if (megaSpell) e->sprite->TextureColor(Color(255, 0, 0));
	e->sprite->Scale(Vector2(2, 2));
	e->sprite->Rotation(angle);
	e->sprite->OutlineWidth(2);
}

/* ImpactEffectPool.cs line 642 (horizontal) */
void ImpactEffectPool::SkillTreeDustEffect(Vector2 position, float length, bool horizontal)
{
	const int count = (int) (length / 20);
	for (int i = 0; i < count; i++)
	{
		Effect *e = CheckOut("ExplosionBrown_Sprite", Vector2(position.X + (horizontal ? length / count * (i + 1) : 0), position.Y - (horizontal ? 0 : length / count * (i + 1))), true, 1.5f);
		if (e == nullptr) return;
		e->sprite->Scale(Vector2(0.5f, 0.5f));
		e->sprite->Rotation((float) RandomInt(0, 270));
		e->sprite->Opacity(0);
		e->To(PROP_OPACITY, 0, 1, 0.5f);
		e->To(PROP_OPACITY, 1, 0, 0.7f, EASE_NONE, 0.6f);
		e->By(PROP_ROTATION, RandomFloat(-30, 30), 1.5f);
		e->By(PROP_X, (float) RandomInt(-10, 10), 1.5f);
		e->By(PROP_Y, (float) RandomInt(-20, 0), 1.5f);
	}
}

/* ImpactEffectPool.cs line 505 */
void ImpactEffectPool::WoodChipEffect(Vector2 position)
{
	for (int i = 0; i < 5; i++)
	{
		Effect *e = CheckOut("WoodChip_Sprite", position, true, 0.3f);
		if (e == nullptr) return;
		e->sprite->Scale(Vector2(2, 2));
		e->sprite->Rotation((float) RandomInt(-360, 360));
		e->By(PROP_X, (float) RandomInt(-60, 60), 0.3f);
		e->By(PROP_Y, (float) RandomInt(-60, 60), 0.3f);
		e->By(PROP_ROTATION, (float) RandomInt(-360, 360), 0.3f);
		e->To(PROP_OPACITY, 1, 0, 0.2f, EASE_NONE, 0.1f);
	}
}

void ImpactEffectPool::DestroyFireballBoss(Vector2 position)
{
	for (int i = 0; i < 15; i++)
	{
		const float angle = i * 24.0f * DEG, delay = RandomFloat(0.5f, 1.1f), scale = RandomFloat(2, 5);
		const int distance = RandomInt(50, 200);
		Effect *e = CheckOut("SpellDamageShield_Sprite", position, true, delay + 0.5f);
		if (e == nullptr) return;
		e->sprite->Scale(Vector2(scale, scale));
		e->By(PROP_X, cosf(angle) * distance, 1.5f, QUAD_OUT);
		e->By(PROP_Y, sinf(angle) * distance, 1.5f, QUAD_OUT);
		e->To(PROP_OPACITY, 1, 0, 0.5f, EASE_NONE, delay);
	}
}

void ImpactEffectPool::CarnivalGoldEffect(Vector2 startPos, Vector2 endPos, int numCoins)
{
	for (int i = 0; i < numCoins; i++)
	{
		const float delay = 0.32f + 0.05f * i;
		Effect *e = CheckOut("Coin_Sprite", startPos, true, delay + 0.5f);
		if (e == nullptr) return;
		const float x = (float) RandomInt(-30, 30), y = (float) RandomInt(-30, 30);
		e->By(PROP_X, x, 0.3f, QUAD_IN_OUT);
		e->By(PROP_Y, y, 0.3f, QUAD_IN_OUT);
		e->To(PROP_X, startPos.X + x, endPos.X, 0.5f, QUAD_IN, delay);
		e->To(PROP_Y, startPos.Y + y, endPos.Y, 0.5f, QUAD_IN, delay);
	}
}

void ImpactEffectPool::AssassinCastEffect(Vector2 position)
{
	for (int i = 0; i < 10; i++)
	{
		const float angle = i * 36.0f * DEG, scale = RandomFloat(0.5f, 1.5f);
		const float dx = cosf(angle) + RandomInt(-5, 5), dy = sinf(angle) + RandomInt(-5, 5);
		Effect *e = CheckOut("ExplosionBrown_Sprite", position, true, 1);
		if (e == nullptr) return;
		e->sprite->TextureColor(Color(20, 20, 20));
		e->sprite->Scale(Vector2(scale, scale));
		e->sprite->Rotation((float) RandomInt(-30, 30));
		e->Fade(0.1f, 0.5f, 0.5f, 0.5f);
		e->By(PROP_X, dx * RandomInt(20, 25), 1, QUAD_OUT);
		e->By(PROP_Y, dy * RandomInt(20, 25), 1, QUAD_OUT);
		e->By(PROP_ROTATION, (float) RandomInt(-180, 180), 1, QUAD_OUT);
	}
}

void ImpactEffectPool::NinjaDisappearEffect(const GameObj *obj)
{
	if (Effect *e = CheckOut("Log_Sprite", obj->Position(), true, 0.5f))
	{
		e->sprite->AnimationDelay(1 / 20.0f);
		e->sprite->Scale(obj->Scale() * 0.5f);
		e->By(PROP_Y, 50, 0.3f, QUAD_IN, 0.2f);
		e->To(PROP_OPACITY, 1, 0, 0.2f, EASE_NONE, 0.3f);
	}
	NinjaAppearEffect(obj);   /* the same smoke */
}

void ImpactEffectPool::NinjaAppearEffect(const GameObj *obj)
{
	if (Effect *e = CheckOut("NinjaSmoke_Sprite", obj->Position(), false, 0))
	{
		e->sprite->AnimationDelay(1 / 20.0f);
		e->sprite->Scale(obj->Scale() * 2);
	}
}

void ImpactEffectPool::DisplayCriticalText(Vector2 position)
{
	DisplayText(Text::Loc::Sprite("CriticalText_Sprite").c_str(), position, 20);
}

void ImpactEffectPool::DisplayFusRoDahText(Vector2 position)
{
	DisplayText("FusRoDahText_Sprite", position, 40);
}

void ImpactEffectPool::DisplayText(const char *spriteName, Vector2 position, float radius)
{
	const float rotation = (float) RandomInt(-20, 20), angle = (rotation - 90) * DEG;
	Effect *e = CheckOut(spriteName, position + Vector2(cosf(angle) * radius, sinf(angle) * radius), true, 0.7f);
	if (e == nullptr) return;
	e->sprite->Rotation(rotation);
	e->sprite->Scale(Vector2(0, 0));
	e->To(PROP_SCALEX, 0, 1, 0.2f, BACK_OUT_LARGE);
	e->To(PROP_SCALEY, 0, 1, 0.2f, BACK_OUT_LARGE);
	e->To(PROP_OPACITY, 1, 0, 0.2f, EASE_NONE, 0.5f);
}

void ImpactEffectPool::DisplayMusicNote(Vector2 position)
{
	Effect *e = CheckOut("NoteWhite_Sprite", position, true, 1);
	if (e == nullptr) return;
	e->sprite->Scale(Vector2(2, 2));
	if (RandomInt(0, 1) == 0) e->sprite->Flip(SpriteEffects::FlipHorizontally);
	e->Fade(0.5f, 0.8f, 0.2f);
	e->By(PROP_Y, -50, 1, QUAD_OUT);
}

void ImpactEffectPool::DisplayQuestionMark(Vector2 position)
{
	Effect *e = CheckOut("QuestionMark_Sprite", position, true, 1);
	if (e == nullptr) return;
	const float scale = RandomFloat(0.8f, 2);
	e->sprite->Scale(Vector2(scale, scale));
	e->Fade(0.5f, 0.8f, 0.2f);
	e->By(PROP_Y, (float) RandomInt(-70, -50), 1, QUAD_OUT);
	e->By(PROP_X, (float) RandomInt(-20, 20), 1, QUAD_OUT);
}

/* The body shared by the three wizards' particles */
void ImpactEffectPool::Particle(const char *spriteName, const GameObj *obj, float fromScale, float toScale, float rotation, int minX, int maxX, int minY, int maxY)
{
	const Rectangle b = obj->Bounds();
	Effect *e = CheckOut(spriteName, Vector2(RandomFloat((float) b.Left(), (float) b.Right()), RandomFloat((float) b.Top(), (float) b.Bottom())), true, 1);
	if (e == nullptr) return;
	const float delay = RandomFloat(0.4f, 0.7f);
	e->sprite->Scale(Vector2(fromScale, fromScale));
	e->Fade(0.1f, delay, 0.2f);
	e->To(PROP_SCALEX, fromScale, toScale, 0.9f);
	e->To(PROP_SCALEY, fromScale, toScale, 0.9f);
	if (rotation != 0) e->By(PROP_ROTATION, RandomInt(0, 1) == 0 ? rotation : -rotation, 0.9f);
	if (maxX > minX) e->By(PROP_X, (float) RandomInt(minX, maxX), 0.2f + delay);
	e->By(PROP_Y, (float) RandomInt(minY, maxY), 0.2f + delay);
}

void ImpactEffectPool::DisplayIceParticleEffect(const GameObj *sprite)
{
	Particle("WizardIceParticle_Sprite", sprite, 0, 2.5f, (float) RandomInt(90, 270), -20, 20, -20, 20);
}

void ImpactEffectPool::DisplayFireParticleEffect(const GameObj *sprite)
{
	Particle("WizardFireParticle_Sprite", sprite, 0, 4, 0, 0, 0, -20, -5);
}

void ImpactEffectPool::DisplayEarthParticleEffect(const GameObj *sprite)
{
	static const char *const BLOSSOMS[] = { "Blossom1_Sprite", "Blossom2_Sprite", "Blossom3_Sprite", "Blossom4_Sprite" };
	Particle(BLOSSOMS[RandomInt(0, 3)], sprite, 0.2f, 0.7f, (float) RandomInt(10, 45), 0, 0, 5, 20);
}

void ImpactEffectPool::ProjectileDestroyed(const std::string &name, Vector2 position, Vector2 scale,
                                           float rotation, SpriteEffects flip, const Color &colour, bool hitPlayer)
{
	/* ProjectileObj.cs line 455 (RunDestroyAnimation) */
	auto copy = [&](float life) -> Effect *
	{
		Effect *e = CheckOut(name.c_str(), position, true, life);
		if (e == nullptr) return nullptr;
		e->sprite->Scale(scale);
		e->sprite->Rotation(rotation);
		e->sprite->Flip(flip);
		e->sprite->TextureColor(colour);
		return e;
	};
	auto is = [&](const char *other) { return name == other; };
	if (is("ArrowProjectile_Sprite") || is("SpellClose_Sprite") || is("SpellDagger_Sprite"))
	{
		Effect *e = copy(hitPlayer ? 0.3f : 0.6f);
		if (e == nullptr) return;
		if (hitPlayer)
		{
			e->By(PROP_ROTATION, 270, 0.3f);
			e->By(PROP_X, (float) RandomInt(-50, 50), 0.3f);
			e->By(PROP_Y, (float) RandomInt(-100, -50), 0.3f);
		}
		e->To(PROP_OPACITY, 1, 0, 0.3f, EASE_NONE, hitPlayer ? 0 : 0.3f);
	}
	else if (is("ShurikenProjectile1_Sprite") || is("BoneProjectile_Sprite") || is("SpellBounce_Sprite") || is("LastBossSwordVerticalProjectile_Sprite"))
	{
		if (Effect *e = copy(0.3f))
		{
			e->By(PROP_X, (float) RandomInt(-50, 50), 0.3f);
			e->By(PROP_Y, (float) RandomInt(-100, 100), 0.3f);
			e->To(PROP_OPACITY, 1, 0, 0.3f);
		}
	}
	else if (is("LastBossSwordProjectile_Sprite"))
	{
		if (Effect *e = copy(0.3f))
		{
			e->By(PROP_ROTATION, 270, 0.3f);
			e->By(PROP_Y, (float) RandomInt(-100, -50), 0.3f);
			e->To(PROP_OPACITY, 1, 0, 0.3f);
		}
	}
	else if (is("HomingProjectile_Sprite"))
		DisplayExplosionEffect(position);
	else if (is("SpellAxe_Sprite") || is("SpellDualBlades_Sprite") || is("SpellDamageShield_Sprite") || is("SpellDisplacer_Sprite"))
	{
		const float time = is("SpellAxe_Sprite") || is("SpellDualBlades_Sprite") ? 0.3f : 0.2f;
		if (Effect *e = copy(time))
			e->To(PROP_OPACITY, 1, 0, time);
	}
	else if (is("SpellNuke_Sprite"))
		CrowDestructionEffect(position);
	else if (is("EnemyFlailKnightBall_Sprite") || is("WizardIceSpell_Sprite") || is("WizardEarthSpell_Sprite")
	         || is("SpellTimeBomb_Sprite") || is("SpellLaser_Sprite") || is("SpellBoomerang_Sprite"))
		return;   /* no picture */
	else
	{
		/* "Fireball_Sprite" -> "FireballExplosion_Sprite" */
		std::string explosion = name;
		size_t at = explosion.find('_');
		if (at == std::string::npos) return;
		explosion.insert(at, "Explosion");
		Effect *e = CheckOut(explosion.c_str(), position, false, 0.5f);
		if (e == nullptr) return;
		e->sprite->Scale(scale);
		e->sprite->Flip(flip);
		e->sprite->TextureColor(colour);
		if (explosion == "EnemySpearKnightWaveExplosion_Sprite" || explosion == "WizardIceProjectileExplosion_Sprite")
			e->sprite->Rotation(rotation);
	}
}

} // namespace RogueCastle
