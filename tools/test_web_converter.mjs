// The browser converter against the files the native tools made, byte for byte:
//   node tools/test_web_converter.mjs "<game>/Content" build/sd/3ds/rogue-legacy/assets
import { readdirSync, readFileSync, statSync, existsSync } from 'node:fs';
import { join, relative } from 'node:path';
import { convert } from '../web/convert.js';

const [content, expected] = process.argv.slice(2);
const walk = d => readdirSync(d).flatMap(n => { const p = join(d, n); return statSync(p).isDirectory() ? walk(p) : [p]; });
const files = new Map(walk(content).map(p => [relative(content, p).replaceAll('\\', '/'), async () => new Uint8Array(readFileSync(p))]));
const made = new Set(), bad = [];
const start = Date.now();
await convert(files, async (path, bytes) => {
	made.add(path);
	const file = join(expected, path);
	if (!existsSync(file)) { bad.push(path + ': not among the native files'); return; }
	const want = readFileSync(file);
	if (Buffer.compare(want, Buffer.from(bytes.buffer, bytes.byteOffset, bytes.byteLength)) !== 0) {
		let at = 0;
		while (at < want.length && want[at] === bytes[at]) at++;
		bad.push(`${path}: differs at ${at} (${bytes.length} bytes, ${want.length} expected)`);
	}
});
for (const p of walk(expected).map(p => relative(expected, p))) if (!made.has(p) && !p.startsWith('lang') && !existsSync(join('port/assets', p))) bad.push(p + ': not made');
console.log(`${made.size} files in ${((Date.now() - start) / 1000).toFixed(1)} s, ${bad.length} wrong`);
bad.slice(0, 30).forEach(b => console.log('  ' + b));
process.exit(bad.length ? 1 : 0);
