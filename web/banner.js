// The .cia with the game's own logo in the HOME menu. The site carries it with
// an empty picture (tools/make_banner_3ds.py, tools/build_cia.sh); the logo
// comes from the player's copy, here in the browser, and is never uploaded.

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

// As large as it fits in W x H, in the middle; each texel is the mean of what it covers
function fitted({ w, h, v }, W, H) {
	const k = Math.min((W - 4) / w, (H - 4) / h), fw = Math.round(w * k), fh = Math.round(h * k), left = (W - fw) >> 1, top = (H - fh) >> 1;
	const out = new Float32Array(W * H * 4);
	for (let y = 0; y < fh; y++) for (let x = 0; x < fw; x++) {
		const x0 = x * w / fw, x1 = (x + 1) * w / fw, y0 = y * h / fh, y1 = (y + 1) * h / fh;
		let all = 0;
		const s = [0, 0, 0, 0];
		for (let j = Math.floor(y0); j < Math.min(h, Math.ceil(y1)); j++) for (let i = Math.floor(x0); i < Math.min(w, Math.ceil(x1)); i++) {
			const part = (Math.min(x1, i + 1) - Math.max(x0, i)) * (Math.min(y1, j + 1) - Math.max(y0, j));
			all += part;
			for (let c = 0; c < 4; c++) s[c] += part * v[(j * w + i) * 4 + c];
		}
		for (let c = 0; c < 4; c++) out[((y + top) * W + x + left) * 4 + c] = s[c] / all;
	}
	return out;
}

// RGBA4 in the console's order: 8x8 tiles, each in Z order
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
function texels(v, W, H) {
	const out = new Uint8Array(W * H * 2);
	for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
		const i = (y * W + x) * 4, a = v[i + 3];
		const noise = (BAYER[(y & 3) * 4 + (x & 3)] / 16 - 0.5) * 15;   // 4 bits a colour: hides the steps
		const four = c => a < 1 ? 0 : Math.max(0, Math.min(15, Math.floor((v[i + c] * 255 / a + noise) / 16)));
		let z = 0;
		for (let b = 0; b < 3; b++) z |= (x >> b & 1) << 2 * b | (y >> b & 1) << 2 * b + 1;
		const o = (((y >> 3) * W / 8 + (x >> 3)) * 64 + z) * 2;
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
	const { width, height } = places, data = texels(fitted(cropped(logo), width, height), width, height), model = banner + places.model;
	for (let i = 0, p = places.picture; i < data.length; i++, p++) out[model + p + (p >> 3) + 1] = data[i];

	// The sums, from the inside out
	out.set(await sha(banner, bannerSize), exefs + 0x200 - 32 * (n + 1));
	out.set(await sha(exefs, 512), ncch + 0x1C0);
	const info = tmd + 0x204, record = tmd + 0xB04;
	out.set(await sha(ncch, size), record + 16);
	out.set(await sha(record, 48), info + 4);
	out.set(await sha(info, 0x900), tmd + 0x1E4);
	return out;
}
