import { convert } from './convert.js';
import { ciaWithLogo } from './banner.js';
import { Zip } from './zip.js';

const ROOT = '3ds/rogue-legacy/';

onmessage = async ({ data: { files } }) => {
	try {
		const zip = new Zip();
		// The port itself and its texts, when the site carries them (tools/build_site.sh)
		const list = await fetch('game/files.json').then(r => r.ok ? r.json() : [], () => []);
		const get = async path => {
			const r = await fetch(path);
			if (!r.ok) throw new Error(`${path}: ${r.status}`);
			return new Uint8Array(await r.arrayBuffer());
		};
		for (const path of list) if (path !== 'rogue-legacy.cia') zip.add(ROOT + path, await get('game/' + path));
		const sources = new Map(files.map(([path, file]) => [path, async () => new Uint8Array(await file.arrayBuffer())]));
		let last = 0;
		const { logo } = await convert(sources, async (path, bytes) => zip.add(ROOT + 'assets/' + path, bytes), (part, name) => {
			if (performance.now() - last < 50 && part < 1) return;
			last = performance.now();
			postMessage({ part, name });
		});
		if (list.length) zip.add(ROOT + 'rogue-legacy.cia', await ciaWithLogo(await get('icon/for-converter.cia'), await fetch('icon/banner-logo.json').then(r => r.json()), logo));
		postMessage({ zip: zip.finish(), withGame: list.length > 0 });
	}
	catch (e) { postMessage({ error: e.code || 'other', detail: e.detail || String(e.message || e) }); }
};
