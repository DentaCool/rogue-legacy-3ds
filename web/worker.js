import { convert } from './convert.js';
import { Zip } from './zip.js';

const ROOT = '3ds/rogue-legacy/';

onmessage = async ({ data: { files } }) => {
	try {
		const zip = new Zip();
		// The port itself and its texts, when the site carries them (tools/build_site.sh)
		const list = await fetch('game/files.json').then(r => r.ok ? r.json() : [], () => []);
		for (const path of list) {
			const r = await fetch('game/' + path);
			if (!r.ok) throw new Error(`game/${path}: ${r.status}`);
			zip.add(ROOT + path, new Uint8Array(await r.arrayBuffer()));
		}
		const sources = new Map(files.map(([path, file]) => [path, async () => new Uint8Array(await file.arrayBuffer())]));
		let last = 0;
		await convert(sources, async (path, bytes) => zip.add(ROOT + 'assets/' + path, bytes), (part, name) => {
			if (performance.now() - last < 50 && part < 1) return;
			last = performance.now();
			postMessage({ part, name });
		});
		postMessage({ zip: zip.finish(), withGame: list.length > 0 });
	}
	catch (e) { postMessage({ error: e.code || 'other', detail: e.detail || String(e.message || e) }); }
};
