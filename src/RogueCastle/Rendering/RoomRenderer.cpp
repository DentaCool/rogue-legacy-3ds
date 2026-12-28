#include "RoomRenderer.h"
#include "../GameObjects/HoverObj.h"
#include "../../debugflags.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>

#include "../../DS2DEngine/GameObjs/ObjContainer.h"
#include "../../DS2DEngine/GameObjs/SpriteObj.h"
#include "../../SpriteSystem/SpriteLibrary.h"
#include "../../platform.h"

#include <cmath>

using namespace DS2DEngine;

namespace RogueCastle
{
	namespace
	{
		const float PI = 3.14159265f;

		// First image of a sprite: its texture and source rectangle
		bool ImageOf(const std::string &sprite, const Texture *&tex, Rectangle &src)
		{
			tex = SpriteSystem::SpriteLibrary::GetSprite(sprite);
			const std::vector<SpriteSystem::ImageData> *images = SpriteSystem::SpriteLibrary::GetImageDataList(sprite);
			if (tex == nullptr || images == nullptr || images->empty()) return false;
			const SpriteSystem::ImageData &im = (*images)[0];
			src = Rectangle((int) im.SSPos.X, (int) im.SSPos.Y, im.Width, im.Height);
			return im.Width > 0 && im.Height > 0;
		}
	}

	RoomRenderer::~RoomRenderer()
	{
		Clear();
		for (Texture &t : m_clouds) gfx_free_texture(&t);
		free(m_cache);
		free(m_cacheFront);
	}

	void RoomRenderer::Clear()
	{
		m_cacheRoom = nullptr;   // a new castle: the room cache is stale
		Morning = 0;
		for (auto &entry : m_decorations)
		{
			for (GameObj *o : entry.second.back) delete o;
			for (GameObj *o : entry.second.front) delete o;
		}
		m_decorations.clear();
		m_tinted.clear();   // those sprites were part of the decorations
	}

	/* The windows of the castle and the holes in the tower's walls: their
	 * magenta shows the sky, over the brick background behind them */
	static const char *const WINDOW = "StainGlassBorder_Sprite";   // the last boss's: behind the stained glass
	static const char *const HOLED[] = { "CastleAssetWindow1_Sprite", "CastleAssetWindow2_Sprite", "TowerHole1_Sprite", "TowerHole2_Sprite",
		"TowerHole3_Sprite", "TowerHole4_Sprite", "TowerHole5_Sprite", "TowerHole6_Sprite", "TowerHole7_Sprite", "TowerHole8_Sprite", "TowerHole9_Sprite", WINDOW };
	static std::map<std::string, std::vector<Rectangle>> holes;   // in texels, from the frame's corner

	void RoomRenderer::FindHoles()
	{
		// Before gfx_clear_magenta: rows of holes, equal ones joined (on the
		// 3DS, which draws them one by one, two rows at a time)
		const int step = GFX_DUAL_SCREEN ? 2 : 1;
		for (const char *name : HOLED)
		{
			const Texture *tex;
			Rectangle src;
			if (holes.count(name) != 0 || !ImageOf(name, tex, src)) continue;
			std::vector<Rectangle> found;
			auto magenta = [&](int x, int y)
			{
				for (int row = y; row < y + step && row < src.Height; row++)
				{
					const uint32_t p = gfx_texel(tex, src.X + x, src.Y + row);
					if (((p >> 16) & 255) >= 230 && ((p >> 8) & 255) <= 25 && (p & 255) >= 230) return true;
					if (name == WINDOW && ((p >> 16) & 255) < 9 && abs((int) ((p >> 8) & 255) - 0x1D) < 6 && abs((int) (p & 255) - 0x56) < 6) return true;   // (gfx_load_texture paints its sheet's magenta)
				}
				return false;
			};
			for (int y = 0; y < src.Height; y += step)
				for (int x = 0; x < src.Width; x++)
				{
					if (!magenta(x, y)) continue;
					int end = x + 1;
					while (end < src.Width && magenta(end, y)) end++;
					bool joined = false;
					for (Rectangle &r : found)
						if (r.X == x && r.Width == end - x && r.Bottom() == y) { r.Height += step; joined = true; break; }
					if (!joined) found.push_back(Rectangle(x, y, end - x, step));
					x = end;
				}
			if (!found.empty()) holes[name] = found;
		}
	}

	void RoomRenderer::DrawHoles(Camera2D *camera, GameObj *o)
	{
		auto it = holes.find(o->SpriteName());
		const Texture *tex;
		Rectangle src;
		if (it == holes.end() || !o->Bounds().Intersects(camera->FrameBounds()) || !ImageOf(it->first, tex, src)) return;
		const float zoom = camera->Zoom();
		const Vector2 scale = o->Scale(), anchor = o->Anchor();
		std::vector<Rectangle> rects;
		for (const Rectangle &r : it->second)
		{
			const float left = o->Flip() == SpriteEffects::FlipHorizontally ? (float) (src.Width - r.X - r.Width) : (float) r.X;
			const float ax = o->Flip() == SpriteEffects::FlipHorizontally ? src.Width - anchor.X : anchor.X;
			const float x = (o->X() + (left - ax) * scale.X - camera->X()) * zoom + SCREEN_W * 0.5f;
			const float y = (o->Y() + (r.Y - anchor.Y) * scale.Y - camera->Y()) * zoom + 240;
			const int x0 = (int) floorf(x + 0.5f), y0 = (int) floorf(y + 0.5f);
			rects.push_back(Rectangle(x0, y0, (int) floorf(x + r.Width * scale.X * zoom + 0.5f) - x0, (int) floorf(y + r.Height * scale.Y * zoom + 0.5f) - y0));
		}
		if (m_buildingCache)   // the cache's holes: the sky is drawn under it at each frame
			for (const Rectangle &r : rects) gfx_fill(r.X, r.Y, r.Width, r.Height, 0);
		else
			DrawSkyIn(camera, rects.data(), rects.size());
	}

	bool RoomRenderer::LoadContent(const char *assetsDir)
	{
		bool ok = true;
		static const struct { const char *sprite, *sheet; } sheets[] = { { "CastleFG1_Sprite", "castleTerrainSpritesheet" },
			{ "TowerFG2_Sprite", "towerTerrainSpritesheet" }, { "DungeonFG1_Sprite", "dungeonTerrainSpritesheet" },
			{ "GardenFG_Sprite", "gardenTerrainSpritesheet" } };
		static bool cleared[4] = {};
		for (int i = 0; i < 4; i++)
		{
			if (cleared[i]) continue;
			// (the sheet may be there already: ProceduralLevelScreen::Preload)
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, sheets[i].sheet) && ok;
			// Magenta marks where the sky shows through (the original's
			// ParallaxFX shader): those texels become transparent, once
			Texture *tex = const_cast<Texture *>(SpriteSystem::SpriteLibrary::GetSprite(sheets[i].sprite));
			if (tex == nullptr) continue;
			FindHoles();
			gfx_clear_magenta(tex);
			cleared[i] = true;
		}
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("NeoFG_Sprite"))
			SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "neoTerrainSpritesheet");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("StartRoomMountains_Sprite_Full"))
			SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "courtSpritesheet");
		if (!SpriteSystem::SpriteLibrary::ContainsSprite("ParallaxMoon_Sprite"))
			ok = SpriteSystem::SpriteLibrary::LoadSheet(assetsDir, "parallaxBGSpritesheet") && ok;
		return ok;
	}

	// ProceduralLevelScreen: m_backgroundSprite / m_foregroundSprite per
	// level type, and the border textures set in LoadContent
	RoomRenderer::Art RoomRenderer::ArtFor(const Levels::PlacedRoom &room) const
	{
		Art art;
		// The rematches (line 1218): neon walls over a dark grid
		if (room.name == "ChallengeBoss") return { "NeoBG_Sprite", "NeoFG_Sprite", "NeoBorder_Sprite", "NeoCorner_Sprite", "NeoCornerL_Sprite" };
		switch (room.levelType)
		{
		case Levels::LevelType::TOWER:
			art = { "TowerBG2_Sprite", "TowerFG2_Sprite", "TowerBorder2_Sprite", "TowerCorner_Sprite", "TowerCornerL_Sprite" };
			break;
		case Levels::LevelType::DUNGEON:
			art = { "DungeonBG1_Sprite", "DungeonFG1_Sprite", "DungeonBorder_Sprite", "DungeonCorner_Sprite", "DungeonCornerL_Sprite" };
			break;
		case Levels::LevelType::GARDEN:
			art = { "GardenBG_Sprite", "GardenFG_Sprite", "GardenBorder_Sprite", "GardenCorner_Sprite", "GardenCornerL_Sprite" };
			break;
		default:
			art = { "CastleBG1_Sprite", "CastleFG1_Sprite", "CastleBorder_Sprite", "CastleCorner_Sprite", "CastleCornerL_Sprite" };
			break;
		}
		if (m_theOne)
		{
			art.foreground = "NeoFG_Sprite";
			art.border = "NeoBorder_Sprite";
			art.corner = "NeoCorner_Sprite";
			art.cornerL = "NeoCornerL_Sprite";
		}
		return art;
	}

	// Nothing of the circle around (x, y) can show: with room to spare, the
	// 3D effect and the letterbox bands included
	static bool FarFrom(Camera2D *camera, float x, float y, float radius)
	{
		return fabsf(x - camera->X()) > 720 + radius || fabsf(y - camera->Y()) > 560 + radius;
	}

	void RoomRenderer::Tile(Camera2D *camera, const std::string &sprite, float x, float y, float w, float h, float scale)
	{
		const Texture *tex;
		Rectangle src;
		if (x > camera->X() + 720 || x + w < camera->X() - 720 || y > camera->Y() + 560 || y + h < camera->Y() - 560) return;
		if (w <= 0 || h <= 0 || !ImageOf(sprite, tex, src)) return;
		float tw = src.Width * scale, th = src.Height * scale;
		// Tiles line up on a world grid, so neighbouring walls join seamlessly
		float startX = floorf(x / tw) * tw, startY = floorf(y / th) * th;
		Rectangle view = camera->Bounds();
		for (float ty = startY; ty < y + h; ty += th)
		{
			if (ty + th < view.Y || ty > view.Y + view.Height) continue;
			for (float tx = startX; tx < x + w; tx += tw)
			{
				if (tx + tw < view.X - 20 || tx > view.X + view.Width + 20) continue;
				// The part of this tile inside the rectangle
				float x0 = fmaxf(tx, x), y0 = fmaxf(ty, y), x1 = fminf(tx + tw, x + w), y1 = fminf(ty + th, y + h);
				int sx = (int) ((x0 - tx) / scale), sy = (int) ((y0 - ty) / scale);
				int sw = (int) ceilf((x1 - x0) / scale), sh = (int) ceilf((y1 - y0) / scale);
				if (sw <= 0 || sh <= 0) continue;
				if (sx + sw > src.Width) sw = src.Width - sx;
				if (sy + sh > src.Height) sh = src.Height - sy;
				camera->Draw(tex, Vector2(x0, y0), Rectangle(src.X + sx, src.Y + sy, sw, sh), Color(255, 255, 255), 0,
					Vector2(0, 0), Vector2(scale, scale), SpriteEffects::None);
			}
		}
	}

	void RoomRenderer::TileRotated(Camera2D *camera, const std::string &sprite, float x, float y, float w, float h, float degrees, float scale)
	{
		const Texture *tex;
		Rectangle src;
		if (w <= 0 || h <= 0 || !ImageOf(sprite, tex, src)) return;
		float rad = degrees * PI / 180.0f, c = cosf(rad), s = sinf(rad);
		// the corners in the world: P0, P0 + w(c, s), + h(-s, c)
		float px[4] = { x, x + w * c, x + w * c - h * s, x - h * s };
		float py[4] = { y, y + w * s, y + w * s + h * c, y + h * c };
		const float zoom = camera->Zoom(), cx = SCREEN_W * 0.5f, cy = 240.0f;   // Camera2D VIEW_CX/CY
#ifdef __3DS__
		float qx[4], qy[4];
		for (int i = 0; i < 4; i++) { qx[i] = (px[i] - camera->X()) * zoom + cx; qy[i] = (py[i] - camera->Y()) * zoom + cy; }
		gfx_tile_quad(tex, src.X, src.Y, src.Width, src.Height, qx, qy, -camera->X() * zoom + cx, -camera->Y() * zoom + cy, scale * zoom);
#else
		float minY = py[0], maxY = py[0];
		for (int i = 1; i < 4; i++) { minY = fminf(minY, py[i]); maxY = fmaxf(maxY, py[i]); }
		int sy0 = (int) floorf((minY - camera->Y()) * zoom + cy), sy1 = (int) ceilf((maxY - camera->Y()) * zoom + cy);
		if (sy0 < 0) sy0 = 0;      // the whole frame: the room shows behind the HUD bands too
		if (sy1 > SCREEN_H) sy1 = SCREEN_H;
		uint32_t *frame = gfx_frame();
		const float tw = src.Width * scale, th = src.Height * scale;
		for (int sy = sy0; sy < sy1; sy++)
		{
			float wy = (sy + 0.5f - cy) / zoom + camera->Y();
			// where the four edges cross this row
			float xl = 1e9f, xr = -1e9f;
			for (int i = 0; i < 4; i++)
			{
				int j = (i + 1) & 3;
				if ((py[i] <= wy && py[j] > wy) || (py[j] <= wy && py[i] > wy))
				{
					float xi = px[i] + (wy - py[i]) * (px[j] - px[i]) / (py[j] - py[i]);
					xl = fminf(xl, xi);
					xr = fmaxf(xr, xi);
				}
			}
			if (xl > xr) continue;
			int sx0 = (int) ceilf((xl - camera->X()) * zoom + cx - 0.5f), sx1 = (int) floorf((xr - camera->X()) * zoom + cx - 0.5f);
			if (sx0 < 0) sx0 = 0;
			if (sx1 >= SCREEN_W) sx1 = SCREEN_W - 1;
			float fy = fmodf(wy, th);
			if (fy < 0) fy += th;
			const int ty = src.Y + (int) (fy / scale);
			for (int sx = sx0; sx <= sx1; sx++)
			{
				float wx = (sx + 0.5f - cx) / zoom + camera->X();
				float fx = fmodf(wx, tw);
				if (fx < 0) fx += tw;
				uint32_t p = gfx_texel_in(tex, src.X + (int) (fx / scale), ty, src.X, src.Y, src.X + src.Width, src.Y + src.Height);
				if (p >> 24) frame[sy * SCREEN_W + sx] = p;
			}
		}
#endif
	}

	void RoomRenderer::Strip(Camera2D *camera, const std::string &sprite, float x, float y, float length, float degrees, float scale, const Color &tint)
	{
		const Texture *tex;
		Rectangle src;
		if (length <= 0 || !ImageOf(sprite, tex, src)) return;
		float rad = degrees * PI / 180.0f, dx = cosf(rad), dy = sinf(rad);
		float segment = src.Width * scale;
		const float reach = segment + src.Height * scale;
		for (float done = 0; done < length; done += segment)
		{
			if (FarFrom(camera, x + dx * done, y + dy * done, reach)) continue;
			int sw = (int) ceilf(fminf(segment, length - done) / scale);
			if (sw <= 0) break;
			camera->Draw(tex, Vector2(x + dx * done, y + dy * done), Rectangle(src.X, src.Y, sw, src.Height), tint, rad,
				Vector2(0, 0), Vector2(scale, scale), SpriteEffects::None);
		}
	}

	// BorderObj.Draw: the border texture runs along each flagged side,
	// leaving a corner's width at both ends; DrawCorners caps the ends
	void RoomRenderer::DrawBorder(Camera2D *camera, const Levels::ObjData &border, const Art &art)
	{
		if (FarFrom(camera, border.x, border.y, border.width + border.height + 200)) return;
		// BorderObj.SetHeight: the thin ones (over the holes in the floor)
		// are darker and only have a top
		struct { float x, y, width, height, rotation; bool collidesTop, collidesBottom, collidesLeft, collidesRight; } b =
			{ border.x, border.y, border.width, border.height, border.rotation, border.collidesTop, border.collidesBottom, border.collidesLeft, border.collidesRight };
		if (b.height < 60) b.collidesBottom = b.collidesLeft = b.collidesRight = false;
		const Color tint = b.height < 60 ? Color(150, 150, 150) : Color(255, 255, 255);
		const Texture *tex;
		Rectangle corner;
		float cw = ImageOf(art.corner, tex, corner) ? corner.Width * 2.0f : 20.0f;
		float offY = art.border.find("Garden") == 0 ? -18.0f : 0.0f; // TextureOffset (garden)
		const float right = b.x + b.width, bottom = b.y + b.height;
		if (b.collidesBottom)
			Strip(camera, art.border, right - cw, bottom - offY, b.width - 2 * cw, 180, 2, tint);
		if (b.collidesLeft)
			Strip(camera, art.border, b.x + offY, bottom - cw, b.height - 2 * cw, -90, 2, tint);
		if (b.collidesRight)
			Strip(camera, art.border, right - offY, b.y + cw, b.height - 2 * cw, 90, 2, tint);
		if (b.collidesTop)
		{
			if (b.rotation == 0)
				Strip(camera, art.border, b.x + cw, b.y + offY, b.width - 2 * cw, 0, 2, tint);
			else
				Strip(camera, art.border, b.x, b.y, b.width, b.rotation, 2, tint); // slopes
		}

		// DrawCorners (simplified: square caps at the ends of each side)
		auto cap = [&](const std::string &sprite, float x, float y, float degrees, bool flip)
		{
			const Texture *t;
			Rectangle src;
			if (!ImageOf(sprite, t, src)) return;
			camera->Draw(t, Vector2(x, y), src, tint, degrees * PI / 180.0f, Vector2(0, 0), Vector2(2, 2),
				flip ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
		};
		if (b.rotation != 0) return;
		if (b.collidesTop)
		{
			cap(b.collidesRight ? art.cornerL : art.corner, right - (b.collidesRight ? 36 : cw), b.y, 0, false);
			cap(b.collidesLeft ? art.cornerL : art.corner, b.x, b.y, 0, true);
		}
		if (b.collidesBottom)
		{
			cap(b.collidesRight ? art.cornerL : art.corner, right, bottom, 180, true);
			cap(b.collidesLeft ? art.cornerL : art.corner, b.x + (b.collidesLeft ? 36 : cw), bottom, 180, false);
		}
	}

	// The courtyard keeps its landscape in the front layer: how far each
	// piece is for the 3D effect
	static float CourtyardDepth(GameObj *o)
	{
		const std::string name = o->SpriteName();
		if (name.find("Mountains") != std::string::npos) return 0.9f;
		if (name.find("StartRoomTree") != std::string::npos) return name.find("Dark") != std::string::npos ? 0.7f : 0.4f;
		return 0;
	}

	RoomRenderer::Decorations &RoomRenderer::DecorationsFor(const Levels::PlacedRoom &room)
	{
		auto it = m_decorations.find(&room);
		if (it != m_decorations.end()) return it->second;
		Decorations &d = m_decorations[&room];
		for (const Levels::ObjData &o : room.objs)
		{
			if (o.sprite.empty()) continue;
			// The random teleport rooms' faux pad: the level draws the real
			// violet one (RandomTeleportRoomObj.Initialize)
			if (o.name == "teleporter") continue;
			if (o.name == "donationbox") continue;   // BossRoom::DrawBehindHero, when it is there
			bool plain = o.type == "SpriteObj" || o.type == "PhysicsObj";
			// RoomObj builds the containers, except the rotated ones
			bool rotatedContainer = (o.type == "ObjContainer" || o.type == "PhysicsObjContainer") && o.rotation != 0 && !o.breakable;
			if (!plain && !rotatedContainer) continue;
			GameObj *obj;
			DS2DEngine::SpriteObj *fountainObj = nullptr;   // the "fountain" decoration, if any
			std::string sprite = o.sprite;
			// LevelParser.cs line 205: the empty frames get a random painting
			if (sprite == "CastleAssetFrame_Sprite")
				sprite = "FramePicture" + std::to_string(1 + rand() % 16) + "_Sprite";
			// PortraitRoomObj.Initialize: the giant frame of the portrait
			// rooms, with the ancestor's picture inside (random per castle)
			if (o.name == "portrait" && SpriteSystem::SpriteLibrary::ContainsSprite("GiantPortrait_Sprite"))
			{
				auto it = m_portraitIndex.find(&room);
				SpriteObj *frame = new SpriteObj("GiantPortrait_Sprite");
				frame->X(o.x);
				frame->Y(o.y);
				frame->Scale(Vector2(2, 2));
				frame->Flip(o.flip ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
				(o.bgLayer ? d.back : d.front).push_back(frame);
				char portrait[24];
				snprintf(portrait, sizeof(portrait), "Portrait%d_Sprite",
					it != m_portraitIndex.end() ? it->second : 0);
				if (SpriteSystem::SpriteLibrary::ContainsSprite(portrait))
				{
					SpriteObj *picture = new SpriteObj(portrait);
					picture->X(o.x);
					picture->Y(o.y);
					picture->Scale(Vector2(0.95f, 0.95f));
					(o.bgLayer ? d.back : d.front).push_back(picture);
				}
				continue;
			}
			// LevelParser.cs line 360: the garden's floating rocks bob forever
			// (Amplitude -50..50, HoverSpeed -2..2). The starting position is
			// stored after placement (ProceduralLevelScreen.cs line 942).
			if (sprite.find("GardenFloatingRock") != std::string::npos && SpriteSystem::SpriteLibrary::ContainsSprite(sprite))
			{
				HoverObj *hover = new HoverObj(sprite,
					-50.0f + 100.0f * rand() / (float) RAND_MAX,   // CDGMath.RandomFloat(-50, 50)
					-2.0f + 4.0f * rand() / (float) RAND_MAX);      // CDGMath.RandomFloat(-2, 2)
				hover->SetStartingPos(Vector2(o.x, o.y));
				if (rl_trace())
					std::printf("hover created %s at (%.0f,%.0f) bg=%d\n", sprite.c_str(), o.x, o.y, (int) o.bgLayer);
				hover->AnimationDelay(1 / 10.0f);
				obj = hover;
			}
			else if (SpriteSystem::SpriteLibrary::ContainsCharacter(sprite))
			{
				// ProceduralLevelScreen.cs line 1436: the room's animations run at 10 images a second
				ObjContainer *container = new ObjContainer(sprite);
				container->AnimationDelay(1 / 10.0f);
				obj = container;
			}
			else if (sprite == "StartRoomMountains_Sprite")   // its own small sheet (make_subsheet.py)
			{
				if (!SpriteSystem::SpriteLibrary::ContainsSprite("StartRoomMountains_Sprite_Full")) continue;
				obj = new SpriteObj("StartRoomMountains_Sprite_Full");
			}
			else if (SpriteSystem::SpriteLibrary::ContainsSprite(sprite))
			{
				obj = fountainObj = new SpriteObj(sprite);
				fountainObj->AnimationDelay(1 / 10.0f);
			}
			else continue; // a sheet that is not loaded
			// The tinted decorations (the fountain, the pedestal): greyed
			// on demand by the level (SetDecorationTint)
			if (!o.name.empty() && (o.name == "fountain" || o.name == "pedestal"))
			{
				auto key = std::make_pair(&room, o.name);
				auto tint = m_tints.find(key);
				if (tint != m_tints.end() && fountainObj != nullptr)
				{
					fountainObj->TextureColor(Color(tint->second >> 16 & 255,
						tint->second >> 8 & 255, tint->second & 255));
					m_tinted[key] = fountainObj;
				}
				else
					m_tinted[key] = fountainObj;
			}
			obj->X(o.x);
			obj->Y(o.y);
			obj->Scale(Vector2(o.scaleX, o.scaleY));
			obj->Rotation(o.rotation);
			obj->Flip(o.flip ? SpriteEffects::FlipHorizontally : SpriteEffects::None);
			obj->PlayAnimation(true);
			// ReflipPosters (both galleries): their words stay readable in a mirrored room
			if (sprite.compare(0, 14, "CarnivalPoster") == 0 || sprite == "CarnivalTent_Sprite") obj->Flip(SpriteEffects::None);
			// The furniture of the special rooms stands out (their LoadContent)
			static const char *const OUTLINED[] = { "fountain", "pedestal", "Jukebox", "diary", "map" };
			if (sprite == WINDOW) FindHoles();   // its sheet may have come after the others
			if (o.name == "door" && obj == fountainObj) d.named.emplace(o.name, obj);   // the last boss's
			if (o.name == "stainglass")
			{
				obj->Opacity(0.5f);   // LastBossRoom.cs line 49
				d.named.emplace(o.name, obj);
			}
			for (const char *name : OUTLINED) if (o.name == name) obj->OutlineWidth(2);
			// StartingRoomObj.Update: the plants sway; Draw: the mountains follow at half the pace
			static const char *const COURT[] = { "Mountains 1", "Mountains 2", "Tree1", "Tree2", "Tree3", "Fern1", "Fern2", "Fern3" };
			if (room.name == "Start")
				for (int i = 0; i < 8; i++) if (o.name == COURT[i]) d.court[i] = obj;
			(o.bgLayer ? d.back : d.front).push_back(obj);
		}
		for (GameObj *o : d.back)
		{
			const std::string name = o->SpriteName();
			const bool holed = std::find(std::begin(HOLED), std::end(HOLED), name) != std::end(HOLED);
			d.backHoled.push_back(name == WINDOW ? 2 : holed ? 1 : 0);
		}
		for (GameObj *o : d.front) d.frontDepth.push_back(room.name == "Start" ? CourtyardDepth(o) : 0);
		for (const Levels::ObjData &o : room.objs)
		{
			if (o.type == "BorderObj") d.borders.push_back(&o);
			else if (o.type == "HazardObj") d.spikes.push_back(&o);
			else if (o.type != "CollHullObj") continue;
			else if (o.rotation != 0)
			{
				if (o.height > 40) d.ramps.push_back(&o);
			}
			else
			{
				const bool oneWay = o.collidesTop && !o.collidesBottom && !o.collidesLeft && !o.collidesRight;
				if ((oneWay ? o.height / 2 : o.height) > 40 && o.name != "bridge" && o.name != "Boundary" &&   // (the galleries' target area is hidden)
				    o.name.find("Block") == std::string::npos)   // ShowTerrain / the stands' roofs
					d.walls.push_back(&o);
			}
		}
		return d;
	}

	bool RoomRenderer::SkyShowsThrough(const Levels::PlacedRoom &room)
	{
		const std::string background = ArtFor(room).background;
		auto it = m_skyThrough.find(background);
		if (it != m_skyThrough.end()) return it->second;
		bool through = true;
		const Texture *tex;
		Rectangle src;
		if (ImageOf(background, tex, src))
		{
			through = false;
			for (int y = src.Y; y < src.Y + src.Height && !through; y += 1 << tex->shift)
				for (int x = src.X; x < src.X + src.Width; x += 1 << tex->shift)
					if ((gfx_texel(tex, x, y) >> 24) != 255) { through = true; break; }
		}
		m_skyThrough[background] = through;
		return through;
	}

	void RoomRenderer::DrawTowerClouds(Camera2D *camera, float roomX, float roomY)
	{
		// ProceduralLevelScreen.cs line 1955: scale 3, opacity 0.7, 0.3 * 60 units a second
		const Texture *tex;
		Rectangle src;
		if (!ImageOf("ParallaxDifferenceClouds_Sprite", tex, src)) return;
		const float scale = 3, w = src.Width * scale, h = src.Height * scale;
		m_towerClouds = fmodf(m_towerClouds + 0.3f * 60 * (float) camera->ElapsedTotalSeconds(), w);
		const Rectangle view = camera->Bounds();
		const float x0 = roomX + m_towerClouds, left = x0 + floorf((view.Left() - x0) / w) * w, top = roomY + floorf((view.Top() - roomY) / h) * h;
		const unsigned char a = (unsigned char) (255 * 0.7f);
		gfx_depth(-1);
		for (float y = top; y < view.Bottom(); y += h)
			for (float x = left; x < view.Right(); x += w)
				camera->Draw(tex, Vector2(x, y), src, Color(255, 255, 255, a), 0, Vector2(0, 0), Vector2(scale, scale), SpriteEffects::None);
		gfx_depth(0);
	}

	// Two layers sliding at 0.2 and 0.4 of the camera, tinted blue: the
	// tinted copies are made once (half size, like the sheets)
	struct SkyLayer { float speed; uint32_t tint; int flip; float shift; };
	static const SkyLayer SKY_LAYERS[] = { { 0.2f, 0xFF0A0A50u, 0, 0 }, { 0.4f, 0xFF5050A0u, 1, -250 }, { 0.4f, 0xFFFFFFFFu, 1, -250 } };

	// SkyObj.Draw: Color(4, 29, 86) under SkyBlue * MorningOpacity
	static uint32_t SkyColour(float morning)
	{
		auto mix = [&](int a, int b) { return (uint32_t) (a + (b - a) * morning); };
		return 0xFF000000u | mix(4, 135) << 16 | mix(29, 206) << 8 | mix(86, 235);
	}
	static uint32_t Faded(float opacity)
	{
		const uint32_t a = (uint32_t) (255 * opacity);
		return a << 24 | 0xFFFFFFu;   // gfx_blit_tinted: the alpha scales the rest
	}

	void RoomRenderer::MakeClouds(const Texture *tex, Rectangle src)
	{
	int h = src.Height < 360 ? src.Height : 360;
	{
		m_cloudsW = src.Width;
		m_cloudsH = h;
		for (int i = 0; i < (Morning > 0 ? 3 : 2); i++)
		{
			if (m_clouds[i].px != nullptr) continue;
			Texture &t = m_clouds[i];
			t.w = src.Width;
			t.h = h;
			t.shift = 1;
			t.stride = (src.Width + 1) / 2;
			t.px = (uint32_t *) malloc((size_t) t.stride * ((h + 1) / 2) * 4);
			uint32_t c = SKY_LAYERS[i].tint;
			uint32_t cr = (c >> 16) & 255, cg = (c >> 8) & 255, cb = c & 255;
			for (int y = 0; y < (h + 1) / 2; y++)
				for (int x = 0; x < t.stride; x++)
				{
					int fx = src.X + 2 * x + 1, fy = src.Y + 2 * y + 1;
					if (fx >= src.X + src.Width) fx = src.X + src.Width - 1;
					if (fy >= src.Y + h) fy = src.Y + h - 1;
					uint32_t p = gfx_texel(tex, fx, fy);
					uint32_t r = ((p >> 16) & 255) * cr / 255, g = ((p >> 8) & 255) * cg / 255, b = (p & 255) * cb / 255;
					t.px[(size_t) y * t.stride + x] = (p & 0xFF000000u) | (r << 16) | (g << 8) | b;
				}
		}
	}
	}

	void RoomRenderer::DrawSkyIn(Camera2D *camera, const Rectangle *rects, size_t count)
	{
		// The same picture as DrawSky, only inside these screen rectangles
		const Vector2 topLeft(camera->X() - 660, camera->Y() - 360);
		uint32_t tint = Faded(1 - Morning);
		for (size_t i = 0; i < count; i++) gfx_fill(rects[i].X, rects[i].Y, rects[i].Width, rects[i].Height, SkyColour(Morning));
		auto cut = [&](const Texture *t, const Rectangle &src, int x, int y, int flip)
		{
			for (size_t i = 0; i < count; i++)
			{
				const Rectangle &r = rects[i];
				const int x0 = std::max(r.X, x), y0 = std::max(r.Y, y), x1 = std::min(r.Right(), x + src.Width), y1 = std::min(r.Bottom(), y + src.Height);
				if (x0 >= x1 || y0 >= y1) continue;
				gfx_blit_tinted(t, src.X + (flip ? src.Width - (x1 - x) : x0 - x), src.Y + y0 - y, x1 - x0, y1 - y0, (float) x0, (float) y0, 1.0f, flip, tint);
			}
		};
		const Texture *tex;
		Rectangle src;
		if (ImageOf("ParallaxMoon_Sprite", tex, src))
			cut(tex, src, (int) floorf(900 * 0.5f - 10 - 111.3f - topLeft.X * 0.01f * 0.5f + 0.5f), (int) floorf(200 * 0.5f + 60 - 111.3f - topLeft.Y * 0.01f * 0.5f + 0.5f), 0);
		if (!ImageOf("ParallaxDifferenceClouds_Sprite", tex, src)) return;
		MakeClouds(tex, src);
		for (int i = 0; i < (Morning > 0 ? 3 : 2); i++)
		{
			if (i == 2) tint = Faded(Morning);
			const SkyLayer &l = SKY_LAYERS[i];
			float offset = fmodf(-topLeft.X * l.speed * 0.5f + l.shift, (float) m_cloudsW);
			if (offset > 0) offset -= m_cloudsW;
			for (float x = offset; x < SCREEN_W; x += m_cloudsW)
				cut(&m_clouds[i], Rectangle(0, 0, m_cloudsW, m_cloudsH), (int) floorf(x + 0.5f), 60, l.flip);
		}
	}

	void RoomRenderer::DrawSky(Camera2D *camera)
	{
		// In screen space, like the original's sky render target
		gfx_depth(1);
		gfx_fill(GFX_DUAL_SCREEN ? -20 : 0, 60, SCREEN_W + (GFX_DUAL_SCREEN ? 40 : 0), 360, SkyColour(Morning)); // Color(4, 29, 86)
		Vector2 topLeft(camera->X() - 660, camera->Y() - 360); // Camera.TopLeftCorner
		uint32_t tint = Faded(1 - Morning);
		const Texture *tex;
		Rectangle src;
		if (ImageOf("ParallaxMoon_Sprite", tex, src))
			gfx_blit_tinted(tex, src.X, src.Y, src.Width, src.Height, 900 * 0.5f - 10 - 111.3f - topLeft.X * 0.01f * 0.5f,
				200 * 0.5f + 60 - 111.3f - topLeft.Y * 0.01f * 0.5f, 1.0f, 0, tint);   // its anchor is its centre
		if (ImageOf("ParallaxDifferenceClouds_Sprite", tex, src))
		{
			MakeClouds(tex, src);
			for (int i = 0; i < (Morning > 0 ? 3 : 2); i++)
			{
				if (i == 2) tint = Faded(Morning);
				const SkyLayer &l = SKY_LAYERS[i];
				float offset = fmodf(-topLeft.X * l.speed * 0.5f + l.shift, (float) m_cloudsW);
				const float side = GFX_DUAL_SCREEN ? 16 : 0;   // what the 3D effect can uncover
				gfx_depth(1 - 0.1f * (i + 1));
				if (offset > -side) offset -= m_cloudsW;
				for (float x = offset; x < SCREEN_W + side; x += m_cloudsW)
					gfx_blit_tinted(&m_clouds[i], 0, 0, m_cloudsW, m_cloudsH, x, 60, 1.0f, l.flip, tint);
			}
		}
		gfx_depth(0);
	}

	void RoomRenderer::Draw(Camera2D *camera, const Levels::PlacedRoom &room, const std::vector<GameObj *> *bgObjs)
	{
		Decorations &d = DecorationsFor(room);
		if (d.art.background.empty() || d.artTheOne != m_theOne)
		{
			d.art = ArtFor(room);
			d.artTheOne = m_theOne;
		}
		const Art &art = d.art;
		// 0. the sky is drawn once by the level, before the rooms
		const bool back = m_cachePass != 2, front = m_cachePass != 1;
		// 1. background over the whole room (not in the courtyard: DisplayBG=False)
		if (back && room.name != "Start")
		{
			gfx_depth(0.6f);
			// A little wider on the 3DS: the 3D effect slides it sideways, and
			// the sky showed at the edge of the doorways
			const float side = GFX_DUAL_SCREEN ? 20 : 0;
			Tile(camera, art.background, room.x - side, room.y, room.width + 2 * side, (float) room.height, 2);
		}
		// 2. background-layer decorations
		if (back)
		{
			gfx_depth(room.name == "Start" ? 1 : 0.4f);   // the courtyard only has its sky there
			for (size_t i = 0; i < d.back.size(); i++)
				if (!m_buildingCache || !Animated(d.back[i]))
				{
					if (d.backHoled[i] == 1) DrawHoles(camera, d.back[i]);
					d.back[i]->Draw(camera);
					if (d.backHoled[i] == 2) DrawHoles(camera, d.back[i]);   // its sheet keeps the hole painted: the sky covers it
				}
			if (bgObjs != nullptr)
				for (GameObj *o : *bgObjs) if (!m_buildingCache || !Animated(o)) o->Draw(camera);
		}
		gfx_depth(0);
		if (!front) return;
		// 3. walls: the foreground tile inside every solid block taller than 40
		for (const Levels::ObjData *o : d.ramps)   // no steps showing under them
			TileRotated(camera, art.foreground, o->x, o->y, o->width, o->height, o->rotation, 2);
		for (const Levels::ObjData *o : d.walls)
		{
			// TerrainObj.PopulateFromXMLReader halves the platforms one can
			// jump through: 30 is under the limit, so they have no wall, only
			// their border, and the room shows through them
			const bool oneWay = o->collidesTop && !o->collidesBottom && !o->collidesLeft && !o->collidesRight;
			Tile(camera, art.foreground, o->x, o->y, o->width, oneWay ? o->height / 2 : o->height, 2);
		}
		// 4. borders
		for (const Levels::ObjData *o : d.borders) DrawBorder(camera, *o, art);
		// the spikes (HazardObj.Draw: the sprite repeated along the width)
		for (const Levels::ObjData *o : d.spikes) Strip(camera, "Spikes_Sprite", o->x, o->y, o->width, o->rotation, 1);
		if (d.court[0] != nullptr && !m_buildingCache)
		{
			// StartingRoomObj.cs lines 375 and 767
			m_courtTime += (float) camera->ElapsedTotalSeconds();
			const float t = m_courtTime;
			d.court[0]->X(room.x + (camera->X() - 660 - room.x) * 0.5f);
			const float sway[8] = { 0, 0, -sinf(t) * 2, sinf(t * 2), sinf(t * 2) * 2, sinf(t * 3) / 2, -sinf(t * 4), sinf(t * 4) / 2 };
			if (d.court[1] != nullptr) d.court[1]->X(d.court[0]->X() + 2640);
			for (int i = 2; i < 8; i++) if (d.court[i] != nullptr) d.court[i]->Rotation(sway[i]);
		}
		// 5. the other decorations
		for (size_t i = 0; i < d.front.size(); i++)
		{
			if (m_buildingCache && Animated(d.front[i])) continue;
			if (GFX_DUAL_SCREEN) gfx_depth(d.frontDepth[i]);
			d.front[i]->Draw(camera);
		}
		gfx_depth(0);
	}

	void RoomRenderer::BuildCache(Camera2D *camera, const Levels::PlacedRoom &room, const std::vector<GameObj *> *bgObjs)
	{
		// The room at the screen's scale (zoom 0.5), drawn screen by screen
		const float zoom = camera->Zoom();
		int w = (int) (room.width * zoom), h = (int) (room.height * zoom);
		if ((size_t) w * h > m_cacheCapacity)
		{
			free(m_cache);
			m_cacheCapacity = (size_t) w * h;
			m_cache = (uint32_t *) malloc(m_cacheCapacity * 4);
			if (m_cache == nullptr) { m_cacheCapacity = 0; m_cacheRoom = nullptr; return; }
		}
		m_cacheW = w;
		m_cacheH = h;
		/* The pieces below redirect the draw target to the cache's
		 * screen buffer: remember the real frame, it is restored at the
		 * end - without it the frame the cache is built in never gets
		 * its world drawn (the architect's rebuilt castle showed the
		 * frozen half-drawn frame behind the dialogue). */
		uint32_t *keepTarget = gfx_frame();
		free(m_cacheFront);
		m_cacheFront = (uint32_t *) malloc((size_t) w * h * 4);
		if (m_cacheFront == nullptr) { m_cacheRoom = nullptr; return; }
		static std::vector<uint32_t> screen;
		screen.assign((size_t) SCREEN_W * SCREEN_H, 0);
		const Vector2 keep = camera->Position();
		camera->ViewHeight(SCREEN_H);
		m_buildingCache = true;
		for (int pass = 1; pass <= 2; pass++)
		{
			m_cachePass = pass;
			uint32_t *layer = pass == 1 ? m_cache : m_cacheFront;
			for (int cy = 0; cy < h; cy += SCREEN_H)
				for (int cx = 0; cx < w; cx += SCREEN_W)
				{
					// The camera that puts this piece of the room at the screen's top-left
					camera->Position(Vector2(room.x + (cx + SCREEN_W * 0.5f) / zoom, room.y + (cy + 240) / zoom));
					std::fill(screen.begin(), screen.end(), 0u);
					gfx_begin(screen.data());
					Draw(camera, room, bgObjs);
					for (int y = 0; y < SCREEN_H && cy + y < h; y++)
					{
						int n = w - cx < SCREEN_W ? w - cx : SCREEN_W;
						memcpy(layer + (size_t) (cy + y) * w + cx, screen.data() + (size_t) y * SCREEN_W, (size_t) n * 4);
					}
				}
		}
		m_cachePass = 0;
		// The front layer's visible span on each row
		m_frontSpan.assign((size_t) h * 2, 0);
		for (int y = 0; y < h; y++)
		{
			const uint32_t *row = m_cacheFront + (size_t) y * w;
			int a = 0, b = w;
			while (a < w && (row[a] >> 24) == 0) a++;
			while (b > a && (row[b - 1] >> 24) == 0) b--;
			m_frontSpan[2 * y] = a;
			m_frontSpan[2 * y + 1] = b;
		}
		m_buildingCache = false;
		camera->ViewHeight(360);
		camera->Position(keep);
		gfx_begin(keepTarget);   /* back to the real frame */
		m_cacheRoom = &room;
		m_cacheOpaque = true;
		size_t holes = 0, partial = 0;
		for (size_t i = 0; i < (size_t) w * h; i++)
		{
			uint32_t a = m_cache[i] >> 24;
			if (a == 0) holes++;
			else if (a != 255) partial++;
		}
		m_cacheOpaque = holes == 0;   // the screen ignores alpha: no hole, no sky behind
		if (rl_trace())
			fprintf(stderr, "room cache %s: %dx%d, %zu holes, %zu partial\n", room.name.c_str(), w, h, holes, partial);
		if (const char *dump = getenv("RL_DUMP_CACHE"))
			if (FILE *out = fopen(dump, "wb"))
			{
				fprintf(out, "P6\n%d %d\n255\n", w, h);
				for (size_t i = 0; i < (size_t) w * h; i++)
				{
					unsigned char rgb[3] = { (unsigned char) (m_cache[i] >> 16), (unsigned char) (m_cache[i] >> 8), (unsigned char) m_cache[i] };
					fwrite(rgb, 1, 3, out);
				}
				fclose(out);
			}
	}

	void RoomRenderer::DrawCached(Camera2D *camera, const Levels::PlacedRoom &room, const std::vector<GameObj *> *bgObjs)
	{
		// Screen (sx, sy) shows the cache's (sx + ox, sy + oy)
		const float zoom = camera->Zoom();
		int ox = (int) lroundf((camera->X() - room.x) * zoom - SCREEN_W * 0.5f);
		int oy = (int) lroundf((camera->Y() - room.y) * zoom - 240);
		uint32_t *frame = gfx_frame();
		int x0 = ox < 0 ? -ox : 0, x1 = m_cacheW - ox < SCREEN_W ? m_cacheW - ox : SCREEN_W;
		for (int sy = 0; sy < SCREEN_H && x0 < x1; sy++)   // the room fills the HUD bands too
		{
			int cy = sy + oy;
			if (cy < 0 || cy >= m_cacheH) continue;
			const uint32_t *src = m_cache + (size_t) cy * m_cacheW + ox;
			uint32_t *dst = frame + (size_t) sy * SCREEN_W;
			if (m_cacheOpaque)
				memcpy(dst + x0, src + x0, (size_t) (x1 - x0) * 4);
			else
				for (int x = x0; x < x1; x++)
				{
					uint32_t p = src[x], a = p >> 24;
					if (a == 255) dst[x] = p;
					else if (a != 0)
					{
						uint32_t d = dst[x], ia = 255 - a;
						uint32_t rb = ((d & 0x00FF00FFu) * ia + 0x00800080u) >> 8 & 0x00FF00FFu;
						uint32_t g = ((d & 0x0000FF00u) * ia + 0x00008000u) >> 8 & 0x0000FF00u;
						dst[x] = p + rb + g;
					}
				}
		}
		gfx_pixels += (uint64_t) (x1 > x0 ? x1 - x0 : 0) * SCREEN_H;
		// The animated background decorations, then the front layer over them
		Decorations &d = DecorationsFor(room);
		for (GameObj *o : d.back) if (Animated(o)) o->Draw(camera);
		if (bgObjs != nullptr)
			for (GameObj *o : *bgObjs) if (Animated(o)) o->Draw(camera);
		for (int sy = 0; sy < SCREEN_H && x0 < x1; sy++)
		{
			int cy = sy + oy;
			if (cy < 0 || cy >= m_cacheH) continue;
			int a = m_frontSpan[2 * cy] - ox, b = m_frontSpan[2 * cy + 1] - ox;
			if (a < x0) a = x0;
			if (b > x1) b = x1;
			const uint32_t *src = m_cacheFront + (size_t) cy * m_cacheW + ox;
			uint32_t *dst = frame + (size_t) sy * SCREEN_W;
			for (int x = a; x < b; x++)
			{
				uint32_t p = src[x], al = p >> 24;
				if (al == 0) continue;
				if (al == 255) { dst[x] = p; continue; }
				uint32_t dd = dst[x], ia = 255 - al;
				uint32_t rb = ((dd & 0x00FF00FFu) * ia + 0x00800080u) >> 8 & 0x00FF00FFu;
				uint32_t g = (((dd >> 8) & 0x00FF00FFu) * ia + 0x00800080u) & 0xFF00FF00u;
				dst[x] = p + rb + g;
			}
		}
		// The animated front decorations
		for (GameObj *o : d.front) if (Animated(o)) o->Draw(camera);
	}
}
