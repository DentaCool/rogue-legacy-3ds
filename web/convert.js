// Makes the port's assets/ from a player's own copy of Rogue Legacy, in the
// browser (worker.js) or in Node (tools/test_web_converter.mjs). The same
// files, byte for byte, as tools/make_assets.sh + tools/copy_assets_3ds.sh:
// convert_assets.py, make_subsheet.py, convert_audio.cpp and halve_assets.cpp
// explain the formats. Nothing here talks to the network.

export class ConvertError extends Error {
	constructor(code, detail = '') { super(code + (detail ? ': ' + detail : '')); this.code = code; this.detail = detail; }
}

const utf8 = new TextDecoder('utf-8'), encode = s => new TextEncoder().encode(s);

// The sheets the 3DS port loads as they are
const SHEETS = ['blacksmithUISpritesheet', 'castleTerrainSpritesheet', 'dungeonTerrainSpritesheet', 'enemyFinal2Spritesheet',
	'enemyFinalSpritesheetBig', 'gardenTerrainSpritesheet', 'getItemScreenSpritesheet', 'language2Spritesheet', 'language3Spritesheet',
	'languageSpritesheet', 'mapSpritesheetBig', 'miscSpritesheet', 'neoTerrainSpritesheet', 'parallaxBGSpritesheet', 'playerSpritesheetBig',
	'portraitSpritesheet', 'startingRoomSpritesheet', 'titleScreen3Spritesheet', 'towerTerrainSpritesheet', 'traitsCastleSpritesheet'];
const FONTS = ['Junicode', 'JunicodeLarge', 'GoldFont', 'HerzogVonGraf24', 'NotoSansSC'];
// halve_assets.cpp FULL: packed at full size; gfx_halve_texture's own list: plain at full size
const PACKED = new Set(['castleTerrainSpritesheet', 'gardenTerrainSpritesheet', 'towerTerrainSpritesheet', 'dungeonTerrainSpritesheet',
	'neoTerrainSpritesheet', 'playerSpritesheetBig', 'enemyFinalSpritesheetBig', 'enemyFinal2Spritesheet', 'miscSpritesheet', 'corpseSpritesheet']);
const FULL_SIZE = new Set(['startingRoomSpritesheet', 'hudSpritesheet', 'blacksmithUISpritesheet']);

// make_subsheet.py
const LANGS = ['FR', 'DE', 'SP', 'BR', 'PO', 'RU', 'ZH'];
const SUBSHEETS = [
	{ name: 'uiExtraSpritesheet', width: 2048, from: {
		miscSpritesheet: ['DialogBox_Sprite', 'DialogueChoiceHighlight_Sprite', 'GameOverStatPlate_Sprite', 'ContinueTextIcon_Sprite',
			'EndTextIcon_Sprite', 'UpArrowBubble_Sprite', 'ExclamationSquare_Sprite', 'GameOverSpotlight_Sprite', 'PlayerGhost_Sprite',
			'MinimapBG_Sprite', 'BlueprintFoundBG_Sprite', 'LevelUpParticleFX_Sprite', 'Heart_Sprite', 'ManaCrystal_Sprite', 'Sword_Sprite',
			'MagicBook_Sprite', 'Shield_Sprite', 'Backpack_Sprite'],
		getItemScreenSpritesheet: ['OptionsScreenVolumeBar_Sprite', 'OptionsScreenVolumeBG_Sprite', 'OptionsBar_Sprite', 'SkillUnlockPlate_Sprite',
			'BlueprintIcon_Sprite', 'RuneIcon_Sprite', 'CompassBG_Sprite', 'Compass_Sprite'],
		blacksmithUISpritesheet: ['King_Sprite'],
		languageSpritesheet: ['OptionsScreenTitle_Sprite_FR', 'BlueprintFoundText_Sprite_FR'],
		language2Spritesheet: ['RuneFoundText_Sprite_FR', 'StatFoundText_Sprite_FR'] } },
	{ name: 'manorExtraSpritesheet', width: 2048, from: {
		'@TraitsBG_Sprite': ['TraitsBG_Sprite', 'TraitsCloud1_Sprite', 'TraitsCloud2_Sprite', 'TraitsCloud3_Sprite', 'TraitsCloud4_Sprite', 'TraitsCloud5_Sprite'],
		'@ManorTitleText_Sprite': ['ManorTitleText_Sprite'] } },
	{ name: 'titlesSpritesheet', width: 1024, from: {
		getItemScreenSpritesheet: ['OptionsScreenTitle_Sprite', 'BlueprintFoundText_Sprite', 'RuneFoundText_Sprite', 'SpellFoundText_Sprite',
			'ItemFoundText_Sprite', 'StatFoundText_Sprite', 'DeathDefyText_Sprite', 'SkillUnlockTitlePlate_Sprite'],
		parallaxBGSpritesheet: ['DiaryEntryTitleText_Sprite'],
		language3Spritesheet: ['DiaryEntryTitleText_Sprite_', 'CriticalText_Sprite_'].flatMap(n => LANGS.map(l => n + l)),
		blacksmithUISpritesheet: ['CriticalText_Sprite'] } },
	{ name: 'hudSpritesheet', width: 512, renamed: true, from: {
		mapSpritesheetBig: ['HPBarLeft_Sprite', 'HPBarMid_Sprite', 'HPBarRight_Sprite', 'HPBar_Sprite', 'MPBarLeft_Sprite', 'MPBarMid_Sprite',
			'MPBarRight_Sprite', 'MPBar_Sprite', 'PlayerHUDLvlText_Sprite', 'PlayerUICoin_Sprite'] } },
	{ name: 'cardSpritesheet', width: 1024, from: {
		'@CardCastleBG_Sprite': ['CardCastleBG_Sprite', 'CardGardenBG_Sprite', 'CardDungeonBG_Sprite', 'CardTowerBG_Sprite'] } },
	{ name: 'courtSpritesheet', width: 1024, renamed: true, from: { titleScreen3Spritesheet: ['StartRoomMountains_Sprite'] } },
];
const CHARACTERS = new Set(['DialogBox_Character', 'GameOverStatPlate_Character', 'SkillUnlockPlate_Character']);

// ---- XNB ----

class Reader {
	constructor(bytes) { this.b = bytes; this.v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength); this.p = 0; }
	byte() { return this.v.getUint8(this.p++); }
	u32() { this.p += 4; return this.v.getUint32(this.p - 4, true); }
	i32() { this.p += 4; return this.v.getInt32(this.p - 4, true); }
	f32() { this.p += 4; return this.v.getFloat32(this.p - 4, true); }
	take(n) { if (this.p + n > this.b.length) throw new RangeError('end of file'); this.p += n; return this.b.subarray(this.p - n, this.p); }
	int7() { let r = 0, s = 0, b; do { b = this.byte(); r |= (b & 127) << s; s += 7; } while (b & 128); return r; }
}

function openXnb(bytes, name) {
	const r = new Reader(bytes);
	if (bytes.length < 10 || utf8.decode(bytes.subarray(0, 3)) !== 'XNB') throw new ConvertError('damaged', name);
	if (bytes[5] & 0xC0) throw new ConvertError('compressed', name);
	r.p = 10;
	for (let n = r.int7(); n > 0; n--) { r.take(r.int7()); r.p += 4; }
	r.int7();   // shared resources
	r.int7();   // the type of the asset
	return r;
}

// DXT3 and DXT5 blocks -> 0xAARRGGBB texels
function decodeDxt(d, w, h, dxt5) {
	const out = new Uint32Array(w * h), alpha = new Int32Array(8), col = new Int32Array(4);
	let p = 0;
	for (let by = 0; by < h; by += 4)
		for (let bx = 0; bx < w; bx += 4, p += 16) {
			if (dxt5) {
				const a0 = alpha[0] = d[p], a1 = alpha[1] = d[p + 1];
				if (a0 > a1) for (let i = 0; i < 6; i++) alpha[2 + i] = ((6 - i) * a0 + (1 + i) * a1) / 7;
				else { for (let i = 0; i < 4; i++) alpha[2 + i] = ((4 - i) * a0 + (1 + i) * a1) / 5; alpha[6] = 0; alpha[7] = 255; }
			}
			const c0 = d[p + 8] | d[p + 9] << 8, c1 = d[p + 10] | d[p + 11] << 8;
			const r0 = (c0 >> 11) << 3 | c0 >> 13, g0 = (c0 >> 5 & 63) << 2 | (c0 >> 9 & 3), b0 = (c0 & 31) << 3 | (c0 & 31) >> 2;
			const r1 = (c1 >> 11) << 3 | c1 >> 13, g1 = (c1 >> 5 & 63) << 2 | (c1 >> 9 & 3), b1 = (c1 & 31) << 3 | (c1 & 31) >> 2;
			const rgb = (r, g, b) => (r | 0) << 16 | (g | 0) << 8 | (b | 0);
			col[0] = rgb(r0, g0, b0); col[1] = rgb(r1, g1, b1);
			col[2] = rgb((2 * r0 + r1) / 3, (2 * g0 + g1) / 3, (2 * b0 + b1) / 3);
			col[3] = rgb((r0 + 2 * r1) / 3, (g0 + 2 * g1) / 3, (b0 + 2 * b1) / 3);
			for (let j = 0; j < 4 && by + j < h; j++)
				for (let i = 0; i < 4 && bx + i < w; i++) {
					const n = j * 4 + i, bit = 3 * n;
					let a;
					if (dxt5) a = alpha[(d[p + 2 + (bit >> 3)] | ((bit >> 3) < 5 ? d[p + 3 + (bit >> 3)] << 8 : 0)) >> (bit & 7) & 7];
					else a = (d[p + (n >> 1)] >> (n & 1) * 4 & 15) * 17;
					out[(by + j) * w + bx + i] = a << 24 | col[d[p + 12 + j] >> 2 * i & 3];
				}
		}
	return out;
}

// Texture2D (after its type) -> { w, h, px: 0xAARRGGBB }
function readTexture(r, name) {
	const format = r.i32(), w = r.u32(), h = r.u32(), levels = r.u32();
	if (![0, 5, 6].includes(format)) throw new ConvertError('format', name + ' ' + format);
	let first = null;
	for (let i = 0; i < levels; i++) { const d = r.take(r.u32()); first = first || d; }
	if (format !== 0) return { w, h, px: decodeDxt(first, w, h, format === 6) };
	const px = new Uint32Array(w * h);
	for (let i = 0, p = 0; i < px.length; i++, p += 4) px[i] = first[p + 3] << 24 | first[p] << 16 | first[p + 1] << 8 | first[p + 2];
	return { w, h, px };
}

// C's %g
function g6(v) {
	if (v === 0) return Object.is(v, -0) ? '-0' : '0';
	const [m, e] = v.toExponential(5).split('e'), exp = +e, strip = s => s.includes('.') ? s.replace(/\.?0+$/, '') : s;
	if (exp < -4 || exp >= 6) return strip(m) + 'e' + (exp < 0 ? '-' : '+') + String(Math.abs(exp)).padStart(2, '0');
	return strip(v.toFixed(5 - exp));
}

function readFont(bytes, name) {
	const r = openXnb(bytes, name);
	r.int7();
	const tex = readTexture(r, name);
	const list = read => { r.int7(); return Array.from({ length: r.i32() }, read); };
	const rect = () => [r.i32(), r.i32(), r.i32(), r.i32()];
	const char = () => { const b = r.b[r.p]; return utf8.decode(r.take(b < 0x80 ? 1 : b < 0xE0 ? 2 : b < 0xF0 ? 3 : 4)).codePointAt(0); };
	const glyphs = list(rect), crops = list(rect), chars = list(char);
	const lineSpacing = r.i32(), spacing = r.f32(), kerning = list(() => [r.f32(), r.f32(), r.f32()]);
	const fallback = r.byte() ? char() : 0;
	let text = `F ${lineSpacing} ${g6(spacing)} ${fallback}\n`;
	chars.forEach((c, i) => { text += `G ${c} ${glyphs[i].join(' ')} ${crops[i].join(' ')} ${kerning[i].map(g6).join(' ')}\n`; });
	return { tex, text };
}

// ---- XML ---- (Web Workers have no DOMParser; the game's files only have tags and attributes)

const ENTITIES = { lt: '<', gt: '>', amp: '&', quot: '"', apos: "'" };
const unescape = s => s.replace(/&(#x[0-9a-fA-F]+|#\d+|\w+);/g, (all, e) =>
	e[0] === '#' ? String.fromCodePoint(e[1] === 'x' ? parseInt(e.slice(2), 16) : +e.slice(1)) : ENTITIES[e] ?? all);

// Calls open(tag, attributes in order) and close(tag)
function walkXml(text, open, close) {
	const tags = /<!--[\s\S]*?-->|<\?[\s\S]*?\?>|<(\/?)([\w:.-]+)((?:\s+[\w:.-]+\s*=\s*(?:"[^"]*"|'[^']*'))*)\s*(\/?)>/g;
	for (let m; (m = tags.exec(text));) {
		if (m[2] === undefined) continue;
		if (m[1]) { close(m[2]); continue; }
		const attributes = {};
		for (const a of m[3].matchAll(/([\w:.-]+)\s*=\s*(?:"([^"]*)"|'([^']*)')/g))
			attributes[a[1]] = unescape((a[2] ?? a[3]).replace(/\r\n|[\r\n\t]/g, ' '));
		open(m[2], attributes);
		if (m[4]) close(m[2]);
	}
}

function sheetRecords(xml) {
	const lines = [];
	let animation = null, depth = 0;
	walkXml(xml, (tag, a) => {
		depth++;
		if (depth === 2) animation = null;
		if (depth === 2 && tag === 'instance') lines.push(['I', a.name, a.index, a.posX, a.posY, a.width, a.height, a.anchorX, a.anchorY]);
		else if (depth === 2 && tag === 'animation') { animation = a; lines.push(['A', a.name, a.frame, a.index, a.duration, a.label ?? '']); }
		else if (depth === 2 && tag === 'container') lines.push(['C', a.name, a.child, a.childX, a.childY, a.childRotation ?? '0']);
		else if (depth === 3 && tag === 'rectangle' && animation)
			lines.push(['R', animation.name, animation.frame, a.x, a.y, a.width, a.height, a.rotation ?? '0', a.type ?? '0']);
	}, () => depth--);
	return lines;
}
const sprText = records => records.map(r => r.join('\t')).join('\n') + '\n';

// What LevelParser.cpp never reads, and the values it starts from: left out, as in tools/copy_assets.sh
const NOT_NEEDED = /^(Type=.*|SelectionMode=.*|DisplayBG=.*|Scale[XY]=1|(Name|Tag|SpriteName)=|(Rotation|LevelType|EnemyType|OrbType|InitialDelay)=0|Collides(Top|Bottom|Left|Right)=True|(Flip|BGLayer|Weighted|Collidable|Breakable|Procedural|ForceFlying|IsWaypoint|BossDoor|Fairy)=False)$/;

function roomsText(levels) {
	const attributes = a => Object.entries(a).map(([k, v]) => `\t${k}=${v}`).filter(t => !NOT_NEEDED.test(t.slice(1))).join('');
	const out = [];
	for (const [name, xml] of levels) {
		out.push(`M\t${name}\n`);
		let room = 0;
		walkXml(xml, (tag, a) => {
			if (tag === 'RoomObject') { room++; out.push(`ROOM${attributes(a)}\n`); }
			else if (tag === 'GameObject' && room > 0) out.push(`G\t${a.Type ?? '?'}${attributes(a)}\n`);
		}, tag => { if (tag === 'RoomObject') room--; });
	}
	return out.join('');
}

// ---- Pictures for the 3DS ---- (halve_assets.cpp, gfx.cpp, gfx_packed.h)

const PAGE = 1024;
const pageSize = n => { if (n >= PAGE) return PAGE; let p = 8; while (p < n) p <<= 1; return p; };
const SPREAD = [0, 1, 4, 5, 16, 17, 20, 21];

function packTexels(input) {
	const n = input.length, head = new Int32Array(65536).fill(-1), previous = new Int32Array(n).fill(-1);
	let out = new Uint32Array(n + 1024), used = 0, literals = 0;
	const room = k => { if (used + k > out.length) { const b = new Uint32Array(Math.max(out.length * 2, used + k)); b.set(out); out = b; } };
	const hash = i => (Math.imul(input[i], 2654435761) ^ Math.imul(input[i + 1], 2246822519)) >>> 16;
	const flush = end => {
		while (literals > 0) {
			const k = Math.min(literals, 0xFFFF);
			room(k + 1);
			out[used++] = k << 16;
			out.set(input.subarray(end - literals, end - literals + k), used);
			used += k;
			literals -= k;
		}
	};
	for (let i = 0; i < n;) {
		let best = 0, distance = 0;
		if (i + 1 < n) {
			let tries = 64;
			for (let j = head[hash(i)]; j >= 0 && i - j <= 0xFFFF && tries-- > 0; j = previous[j]) {
				let k = 0;
				while (i + k < n && k < 0xFFFF && input[j + k] === input[i + k]) k++;
				if (k > best) { best = k; distance = i - j; }
			}
		}
		const step = best >= 2 ? best : 1;
		if (best >= 2) { flush(i); room(1); out[used++] = best << 16 | distance; }
		else literals++;
		for (let k = i; k < i + step && k + 1 < n; k++) { const h = hash(k); previous[k] = head[h]; head[h] = k; }
		i += step;
	}
	flush(n);
	return out.subarray(0, used);
}

const bytesOf = a => new Uint8Array(a.buffer, a.byteOffset, a.byteLength);
function joined(parts) {
	const out = new Uint8Array(parts.reduce((n, p) => n + p.byteLength, 0));
	let at = 0;
	for (const p of parts) { out.set(bytesOf(p), at); at += p.byteLength; }
	return out;
}
const header = (magic, ...numbers) => joined([encode(magic), new Uint32Array(numbers)]);

function packedTex({ w, h, px }) {
	const parts = [header('RLT3', w, h)], width = pageSize(w), height = pageSize(h);
	for (let py = 0; py < h; py += PAGE)
		for (let qx = 0; qx < w; qx += PAGE) {
			const page = new Uint32Array(width * height);
			for (let y = 0; y < height && py + y < h; y++)
				for (let x = 0; x < width && qx + x < w; x++) {
					const p = px[(py + y) * w + qx + x];
					page[(y >> 3) * width * 8 + (x >> 3) * 64 + (SPREAD[x & 7] | SPREAD[y & 7] << 1)] = p << 8 | p >>> 24;
				}
			const packed = packTexels(page);
			parts.push(new Uint32Array([packed.byteLength]), packed);
		}
	return joined(parts);
}

function halvedTex({ w, h, px }, rects) {
	const hw = w >> 1, hh = h >> 1, half = new Uint32Array(hw * hh);
	for (let y = 0; y < hh; y++)
		for (let x = 0; x < hw; x++) half[y * hw + x] = px[(2 * y + 1) * w + 2 * x + 1];
	for (const [fx, fy, fw, fh] of rects) {
		if (((fx | fy) & 1) === 0 || fw <= 0 || fh <= 0) continue;
		const ox = fx & 1 ? 0 : 1, oy = fy & 1 ? 0 : 1;
		for (let iy = fy >> 1; iy <= (fy + fh - 1) >> 1 && iy < hh; iy++)
			for (let ix = fx >> 1; ix <= (fx + fw - 1) >> 1 && ix < hw; ix++) {
				const sx = Math.min(Math.max(2 * ix + ox, fx), fx + fw - 1), sy = Math.min(Math.max(2 * iy + oy, fy), fy + fh - 1);
				half[iy * hw + ix] = px[sy * w + sx];
			}
	}
	return joined([header('RLT2', w, h), half]);
}

function texFile(name, tex, records = []) {
	if (name === 'portraitSpritesheet') {   // the magenta behind the portraits: a plain night blue
		tex = { ...tex, px: tex.px.slice() };
		for (let i = 0; i < tex.px.length; i++) if (tex.px[i] === 0xFFFF00FF) tex.px[i] = 0xFF041D56;
	}
	if (PACKED.has(name)) return packedTex(tex);
	if (FULL_SIZE.has(name)) return joined([header('RLT1', tex.w, tex.h), tex.px]);
	return halvedTex(tex, records.filter(r => r[0] === 'I').map(r => r.slice(3, 7).map(Number)));
}

// ---- Small sheets ---- (make_subsheet.py)

async function subsheet(spec, records, texture, sheetWith) {
	const frames = [], keep = [];
	for (const [key, list] of Object.entries(spec.from)) {
		const source = key[0] === '@' ? sheetWith(key.slice(1)) : key, wanted = new Set(list), tex = await texture(source);
		let last = null;
		for (const r of records.get(source)) {
			if (r[0] === 'I' && wanted.has(r[1])) {
				const [fx, fy, w, h] = r.slice(3, 7).map(Number), px = new Uint32Array(w * h);
				for (let y = 0; y < h; y++) px.set(tex.px.subarray((fy + y) * tex.w + fx, (fy + y) * tex.w + fx + w), y * w);
				frames.push({ r, w, h, px });
			}
			else if (r[0] === 'A') { last = r[1]; if (wanted.has(last)) keep.push(r); }
			else if (r[0] === 'R' && wanted.has(last)) keep.push(r);
			else if (r[0] === 'C' && CHARACTERS.has(r[1])) keep.push(r);
		}
	}
	let x = 0, y = 0, shelf = 0;   // shelves, tallest first, 1 px apart
	for (const f of [...frames].sort((a, b) => b.h - a.h)) {
		if (x + f.w > spec.width) { x = 0; y += shelf + 1; shelf = 0; }
		f.x = x; f.y = y;
		x += f.w + 1;
		shelf = Math.max(shelf, f.h);
	}
	const tex = { w: spec.width, h: y + shelf, px: new Uint32Array(spec.width * (y + shelf)) };
	for (const f of frames) for (let row = 0; row < f.h; row++) tex.px.set(f.px.subarray(row * f.w, (row + 1) * f.w), (f.y + row) * tex.w + f.x);
	let out = [...frames.map(f => [f.r[0], f.r[1], f.r[2], f.x, f.y, ...f.r.slice(5)]), ...keep];
	if (spec.renamed) out = out.map(r => r.map((s, i) => i < r.length - 1 && String(s).endsWith('_Sprite') ? s + '_Full' : s));
	return { tex, records: out };
}

// One frame of the garden's boss without colours: it stays in its room
async function corpse(records, texture, sheetWith) {
	const sheet = sheetWith('EnemyFairyGhostBossShoot_Sprite'), src = await texture(sheet), all = records.get(sheet);
	const f = all.find(r => r[0] === 'I' && r[1] === 'EnemyFairyGhostBossShoot_Sprite' && r[2] === '4');
	const c = all.find(r => r[0] === 'C' && r[1] === 'EnemyFairyGhostBossShoot_Character');
	const [fx, fy, w, h] = f.slice(3, 7).map(Number), tex = { w: 512, h, px: new Uint32Array(512 * h) };
	for (let y = 0; y < h; y++)
		for (let x = 0; x < w; x++) {
			const p = src.px[(fy + y) * src.w + fx + x], l = ((p >> 16 & 255) * 77 + (p >> 8 & 255) * 150 + (p & 255) * 29) >> 8;
			tex.px[y * 512 + x] = (p & 0xFF000000) | l << 16 | l << 8 | l;
		}
	const name = 'EnemyFairyGhostBossCorpse_Sprite';
	return { tex, records: [['I', name, '0', '0', '0', ...f.slice(5)], ['A', name, '1', '0', '1', ''],
		['C', 'EnemyFairyGhostBossCorpse_Character', name, ...c.slice(3)]] };
}

// ---- Sound ---- (convert_audio.cpp)

const RATE = 22050;
const ADAPT = [230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230];
const COEF1 = [256, 512, 0, 192, 240, 460, 392], COEF2 = [0, -256, 0, 64, 0, -208, -232];

function soundCues(b) {
	const v = new DataView(b.buffer, b.byteOffset, b.byteLength), cues = [];
	if (b.length < 0x60 || utf8.decode(b.subarray(0, 4)) !== 'SDBK') throw new ConvertError('damaged', 'SoundBank');
	const count = v.getUint16(19, true), simple = v.getUint32(34, true), names = v.getUint32(66, true);
	for (let i = 0; i < count; i++) {
		const at = v.getUint32(names + i * 6, true), so = v.getUint32(simple + i * 5 + 1, true), flags = b[so];
		let p = so + 9, wave, loop = false;
		if (flags & 1) {
			p++;
			if (flags & 0x0E) p += v.getUint16(p, true);
			if (flags & 0x10) p += v.getUint16(p, true);
			const events = v.getUint32(p + 1, true);
			wave = v.getUint16(events + 9, true);
			loop = b[events + 12] === 0xFF;
		}
		else wave = v.getUint16(p, true);
		cues.push({ name: utf8.decode(b.subarray(at, b.indexOf(0, at))), wave, loop });
	}
	return cues;
}

// MS-ADPCM -> mono
function adpcm(b, at, length, channels, align) {
	const samples = Math.floor(length / align) * (2 + Math.floor((align - 7 * channels) * 2 / channels)), out = new Float32Array(samples);
	const pred = [0, 0], delta = [0, 0], s1 = [0, 0], s2 = [0, 0], i16 = p => (b[p] | b[p + 1] << 8) << 16 >> 16;
	let n = 0;
	for (let block = at; block + align <= at + length; block += align) {
		let p = block, mix = 0, c = 0;
		for (c = 0; c < channels; c++) pred[c] = Math.min(b[p++], 6);
		for (c = 0; c < channels; c++, p += 2) delta[c] = i16(p);
		for (c = 0; c < channels; c++, p += 2) s1[c] = i16(p);
		for (c = 0; c < channels; c++, p += 2) s2[c] = i16(p);
		for (c = 0; c < channels; c++) mix += s2[c];
		out[n++] = mix / channels;
		for (c = mix = 0; c < channels; c++) mix += s1[c];
		out[n++] = mix / channels;
		for (c = mix = 0; p < block + align; p++)
			for (let half = 4; half >= 0; half -= 4) {
				const nib = b[p] >> half & 15;
				let v = ((s1[c] * COEF1[pred[c]] + s2[c] * COEF2[pred[c]]) / 256 | 0) + (nib >= 8 ? nib - 16 : nib) * delta[c];
				v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
				s2[c] = s1[c];
				s1[c] = v;
				delta[c] = Math.max(delta[c] * ADAPT[nib] / 256 | 0, 16);
				mix += v;
				if (++c === channels) { out[n++] = mix / channels; mix = c = 0; }
			}
	}
	return out.subarray(0, n);
}

function pcm(b, at, length, channels, wide) {
	const bytes = wide ? 2 : 1, out = new Float32Array(Math.floor(length / (bytes * channels)));
	for (let i = 0, p = at; i < out.length; i++) {
		let sum = 0;
		for (let c = 0; c < channels; c++, p += bytes) sum += wide ? (b[p] | b[p + 1] << 8) << 16 >> 16 : (b[p] - 128) * 256;
		out[i] = sum / channels;
	}
	return out;
}

function sndFile(mono, rate, loop) {
	const step = rate / RATE, out = new Int16Array(Math.floor(mono.length / step));
	for (let i = 0; i < out.length; i++) {
		const pos = i * step, a = Math.floor(pos), t = pos - a;
		let v = a + 1 < mono.length ? Math.fround(mono[a] * (1 - t) + mono[a + 1] * t) : mono[a];
		v = Math.min(Math.max(v, -32768), 32767);
		let whole = Math.floor(v);   // lrintf: halves go to the even one
		const rest = v - whole;
		if (rest > 0.5 || (rest === 0.5 && whole & 1)) whole++;
		out[i] = whole;
	}
	return joined([header('RLS1', RATE, out.length, loop ? 1 : 0), out]);
}

async function convertBank(read, bank, folder, write, progress) {
	const cues = soundCues(await read(`Audio/${bank}SoundBank.xsb`)), b = await read(`Audio/${bank}WaveBank.xwb`);
	const v = new DataView(b.buffer, b.byteOffset, b.byteLength);
	if (b.length < 52 || utf8.decode(b.subarray(0, 4)) !== 'WBND') throw new ConvertError('damaged', bank + 'WaveBank.xwb');
	const info = v.getUint32(12, true), meta = v.getUint32(20, true), data = v.getUint32(44, true);
	const count = v.getUint32(info + 4, true), stride = v.getUint32(info + 72, true);
	for (const cue of cues) {
		progress(cue.name);
		if (cue.wave >= count) continue;
		const e = meta + cue.wave * stride, format = v.getUint32(e + 4, true), at = data + v.getUint32(e + 8, true), length = v.getUint32(e + 12, true);
		const tag = format & 3, channels = format >> 2 & 7, rate = format >> 5 & 0x3FFFF, align = format >>> 23 & 255;
		if (at + length > b.length || channels < 1) continue;
		if (tag !== 0 && tag !== 2) throw new ConvertError('format', cue.name);
		const mono = tag === 0 ? pcm(b, at, length, channels, format >>> 31) : adpcm(b, at, length, channels, (align + 22) * channels);
		await write(`audio/${folder}/${cue.name}.snd`, sndFile(mono, rate, cue.loop));
	}
}

// ---- All of it ----

// files: Map of paths inside Content/ ("Fonts/Junicode.xnb") to a function
// giving a promise of its bytes. write(path inside assets/, bytes).
// progress(0 to 1, what is being made). Gives { logo: the title's picture }.
export async function convert(files, write, progress = () => {}) {
	const read = async path => { const f = files.get(path); if (!f) throw new ConvertError('missing', path); return f(); };
	const need = ['HeroNames.txt', 'HeroineNames.txt', ...SHEETS.flatMap(s => [`GameSpritesheets/${s}.xnb`, `GameSpritesheets/${s}.xml`]),
		...FONTS.map(f => `Fonts/${f}.xnb`), ...['SFX', 'Music'].flatMap(b => [`Audio/${b}SoundBank.xsb`, `Audio/${b}WaveBank.xwb`])];
	const missing = need.filter(p => !files.has(p)), levels = [...files.keys()].filter(p => /^Levels\/[^/]+\.xml$/.test(p)).sort();
	if (levels.length === 0) missing.push('Levels/*.xml');
	// Steam's usual Windows build has no language sheets; its fna-win32 branch has them. All the names: people report them
	if (missing.length) throw new ConvertError(missing.some(p => /\/language\d?Spritesheet/.test(p)) ? 'branch' : 'missing', missing.slice(0, 15).join(', ') + (missing.length > 15 ? ` (+${missing.length - 15})` : ''));

	// The compressed kind is known before any work is done
	openXnb(await read(`GameSpritesheets/${SHEETS[0]}.xnb`), SHEETS[0]);

	const records = new Map();
	for (const path of [...files.keys()].filter(p => /^GameSpritesheets\/[^/]+\.xml$/.test(p)).sort())
		records.set(path.slice(17, -4), sheetRecords(utf8.decode(await read(path))));
	const sheetWith = sprite => {
		for (const [name, list] of records) if (list.some(r => r[0] === 'I' && r[1] === sprite)) return name;
		throw new ConvertError('missing', sprite);
	};
	let recent = [];   // the last two pictures: the big ones take 16 MB each
	const texture = async name => {
		let hit = recent.find(t => t.name === name);
		if (!hit) {
			hit = { name, tex: readTexture(openXnb(await read(`GameSpritesheets/${name}.xnb`), name), name) };
			recent = [hit, ...recent].slice(0, 2);
		}
		return hit.tex;
	};

	// The logo of the title screen, for the .cia (banner.js)
	const LOGO = 'TitleLogo_Sprite', logoSheet = await texture(sheetWith(LOGO));
	const [lx, ly, lw, lh] = records.get(sheetWith(LOGO)).find(r => r[0] === 'I' && r[1] === LOGO).slice(3, 7).map(Number);
	const logo = { w: lw, h: lh, px: new Uint32Array(lw * lh) };
	for (let y = 0; y < lh; y++) logo.px.set(logoSheet.px.subarray((ly + y) * logoSheet.w + lx, (ly + y) * logoSheet.w + lx + lw), y * lw);

	const steps = SHEETS.length + SUBSHEETS.length + 1 + FONTS.length;
	let done = 0;
	const step = name => progress(0.6 * done++ / steps, name);
	const sheet = async (name, tex, list) => {
		await write(name + '.tex', texFile(name, tex, list));
		await write(name + '.spr', encode(sprText(list)));
	};
	for (const name of SHEETS) { step(name); await sheet(name, await texture(name), records.get(name)); }
	for (const spec of SUBSHEETS) { step(spec.name); const s = await subsheet(spec, records, texture, sheetWith); await sheet(spec.name, s.tex, s.records); }
	step('corpseSpritesheet');
	const dead = await corpse(records, texture, sheetWith);
	await sheet('corpseSpritesheet', dead.tex, dead.records);
	for (const name of FONTS) {
		step(name);
		const font = readFont(await read(`Fonts/${name}.xnb`), name);
		await write(`fonts/${name}.tex`, texFile(name, font.tex));
		await write(`fonts/${name}.fnt`, encode(font.text));
	}
	const texts = [];
	for (const path of levels) texts.push([path.slice(7), utf8.decode(await read(path))]);
	await write('rooms.txt', encode(roomsText(texts)));
	for (const name of ['HeroNames.txt', 'HeroineNames.txt']) await write(name, await read(name));
	recent = [];

	let cue = 0;
	const sound = name => progress(0.6 + 0.4 * Math.min(cue++ / 511, 1), name);
	await convertBank(read, 'SFX', 'sfx', write, sound);
	await convertBank(read, 'Music', 'music', write, sound);
	progress(1, '');
	return { logo };
}
