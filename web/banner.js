// The .cia with the game's own logo in the HOME menu. The site carries it with
// two empty pictures (tools/make_banner_3ds.py, tools/build_cia.sh); the logo
// comes from the player's copy, here in the browser, and is never uploaded.

const SIZE = 256;

// The part of the picture that is not empty, as premultiplied floats, r g b a
function cropped({ w, h, px }) {
	let x0 = w, y0 = h, x1 = 0, y1 = 0;
	for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (px[y * w + x] >>> 24) { x0 = Math.min(x0, x); x1 = Math.max(x1, x + 1); y0 = Math.min(y0, y); y1 = Math.max(y1, y + 1); }
	const cw = x1 - x0, ch = y1 - y0, v = new Float32Array(cw * ch * 4);
	for (let y = 0, o = 0; y < ch; y++) for (let x = 0; x < cw; x++, o += 4) {
		const p = px[(y + y0) * w + x + x0];
		v[o] = p >>> 16 & 255; v[o + 1] = p >>> 8 & 255; v[o + 2] = p & 255; v[o + 3] = p >>> 24;
	}
	return { w: cw, h: ch, v };
}

// The strongest (or weakest) value within r texels, or their median or mean
function filtered(m, w, h, r, pick) {
	const out = new Float32Array(w * h), near = [];
	for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
		near.length = 0;
		for (let j = Math.max(0, y - r); j <= Math.min(h - 1, y + r); j++) for (let i = Math.max(0, x - r); i <= Math.min(w - 1, x + r); i++) near.push(m[j * w + i]);
		out[y * w + x] = pick(near);
	}
	return out;
}

// The gold letters alone: they stand in front of the sword and the plate
function letters({ w, h, v }) {
	let m = new Float32Array(w * h);
	for (let i = 0; i < m.length; i++) {
		const a = v[i * 4 + 3], k = a ? 255 / a : 0, r = v[i * 4] * k, g = v[i * 4 + 1] * k, b = v[i * 4 + 2] * k;
		m[i] = a > 60 && r > g && g > b * 1.25 && r - b > 45 ? 1 : 0;
	}
	const sum = n => n.reduce((a, b) => a + b, 0);
	m = filtered(m, w, h, 2, n => sum(n) * 2 > n.length ? 1 : 0);
	m = filtered(m, w, h, 3, n => Math.max(...n));
	m = filtered(m, w, h, 2, n => Math.min(...n));
	m = filtered(m, w, h, 1, n => sum(n) / n.length);
	const out = new Float32Array(v.length);
	for (let i = 0; i < m.length; i++) for (let c = 0; c < 4; c++) out[i * 4 + c] = v[i * 4 + c] * m[i];
	return { w, h, v: out };
}

// 256x256, each texel the mean of what it covers
function shrunk({ w, h, v }) {
	const out = new Float32Array(SIZE * SIZE * 4);
	for (let y = 0; y < SIZE; y++) for (let x = 0; x < SIZE; x++) {
		const x0 = x * w / SIZE, x1 = (x + 1) * w / SIZE, y0 = y * h / SIZE, y1 = (y + 1) * h / SIZE;
		let all = 0;
		const s = [0, 0, 0, 0];
		for (let j = Math.floor(y0); j < Math.min(h, Math.ceil(y1)); j++) for (let i = Math.floor(x0); i < Math.min(w, Math.ceil(x1)); i++) {
			const k = (Math.min(x1, i + 1) - Math.max(x0, i)) * (Math.min(y1, j + 1) - Math.max(y0, j));
			all += k;
			for (let c = 0; c < 4; c++) s[c] += k * v[(j * w + i) * 4 + c];
		}
		for (let c = 0; c < 4; c++) out[(y * SIZE + x) * 4 + c] = s[c] / all;
	}
	return out;
}

// RGBA4 in the console's order: 8x8 tiles, upside down, each in Z order
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
function texels(v) {
	const out = new Uint8Array(SIZE * SIZE * 2);
	for (let y = 0; y < SIZE; y++) for (let x = 0; x < SIZE; x++) {
		const i = (y * SIZE + x) * 4, a = v[i + 3], u = SIZE - 1 - y;
		const noise = (BAYER[(y & 3) * 4 + (x & 3)] / 16 - 0.5) * 15;   // 4 bits a colour: hides the steps
		const four = c => a < 1 ? 0 : Math.max(0, Math.min(15, Math.floor((v[i + c] * 255 / a + noise) / 16)));
		let z = 0;
		for (let b = 0; b < 3; b++) z |= (x >> b & 1) << 2 * b | (u >> b & 1) << 2 * b + 1;
		const o = (((u >> 3) * SIZE / 8 + (x >> 3)) * 64 + z) * 2;
		out[o] = Math.round(a / 17) | four(2) << 4;
		out[o + 1] = four(1) | four(0) << 4;
	}
	return out;
}

// cia: the site's one, places: banner-logo.json, logo: { w, h, px } premultiplied
export async function ciaWithLogo(cia, places, logo) {
	const out = cia.slice(), v = new DataView(out.buffer), up = n => n + 63 & ~63;
	const sha = async (from, size) => new Uint8Array(await crypto.subtle.digest('SHA-256', out.subarray(from, from + size)));
	const text = (at, n) => String.fromCharCode(...out.subarray(at, at + n)).replace(/\0+$/, '');

	// Where things are: the CIA's parts, its one content (NCCH), the files of that (ExeFS)
	const tmd = up(v.getUint32(0, true)) + up(v.getUint32(8, true)) + up(v.getUint32(12, true)), ncch = tmd + up(v.getUint32(16, true));
	const size = Number(v.getBigUint64(24, true)), exefs = ncch + v.getUint32(ncch + 0x1A0, true) * 512;
	let n = 0;
	while (n < 10 && text(exefs + n * 16, 8) !== 'banner') n++;
	const banner = exefs + 512 + v.getUint32(exefs + n * 16 + 8, true), bannerSize = v.getUint32(exefs + n * 16 + 12, true);
	if (n === 10 || text(ncch + 0x100, 4) !== 'NCCH' || text(banner, 4) !== 'CBMD') throw new Error('for-converter.cia');

	// Every eight bytes of the model have one more in front (LZ11 without its squeezing)
	const whole = cropped(logo);
	[whole, letters(whole)].forEach((picture, k) => {
		const data = texels(shrunk(picture)), model = banner + places.model;
		for (let i = 0, p = places.pictures[k]; i < data.length; i++, p++) out[model + p + (p >> 3) + 1] = data[i];
	});

	// The sums, from the inside out
	out.set(await sha(banner, bannerSize), exefs + 0x200 - 32 * (n + 1));
	out.set(await sha(exefs, 512), ncch + 0x1C0);
	const info = tmd + 0x204, record = tmd + 0xB04;
	out.set(await sha(ncch, size), record + 16);
	out.set(await sha(record, 48), info + 4);
	out.set(await sha(info, 0x900), tmd + 0x1E4);
	return out;
}
