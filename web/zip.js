// A zip without compression (the game's files hardly shrink), kept as a Blob
const TABLE = new Uint32Array(256).map((_, i) => { for (let k = 0; k < 8; k++) i = i & 1 ? 0xEDB88320 ^ i >>> 1 : i >>> 1; return i; });
function crc32(b) {
	let c = 0xFFFFFFFF;
	for (let i = 0; i < b.length; i++) c = TABLE[(c ^ b[i]) & 255] ^ c >>> 8;
	return ~c >>> 0;
}

export class Zip {
	constructor() { this.parts = []; this.central = []; this.size = 0; this.count = 0; }
	add(path, bytes) {
		const name = new TextEncoder().encode(path), crc = crc32(bytes), d = new Date();
		const time = d.getHours() << 11 | d.getMinutes() << 5 | d.getSeconds() >> 1;
		const date = d.getFullYear() - 1980 << 9 | d.getMonth() + 1 << 5 | d.getDate();
		const fields = (v, at) => {   // the part both headers share
			[20, 0x800, 0, time, date].forEach((n, i) => v.setUint16(at + 2 * i, n, true));
			[crc, bytes.length, bytes.length].forEach((n, i) => v.setUint32(at + 10 + 4 * i, n, true));
			v.setUint16(at + 22, name.length, true);
		};
		const local = new DataView(new ArrayBuffer(30)), entry = new DataView(new ArrayBuffer(46));
		local.setUint32(0, 0x04034B50, true);
		fields(local, 4);
		entry.setUint32(0, 0x02014B50, true);
		entry.setUint16(4, 20, true);
		fields(entry, 6);
		entry.setUint32(42, this.size, true);
		// A Blob of its own: the browser may keep it on the disk
		this.parts.push(new Blob([local, name, bytes]));
		this.central.push(entry, name);
		this.size += 30 + name.length + bytes.length;
		this.count++;
	}
	finish() {
		const length = this.central.reduce((n, p) => n + p.byteLength, 0), end = new DataView(new ArrayBuffer(22));
		end.setUint32(0, 0x06054B50, true);
		end.setUint16(8, this.count, true);
		end.setUint16(10, this.count, true);
		end.setUint32(12, length, true);
		end.setUint32(16, this.size, true);
		return new Blob([...this.parts, ...this.central, end], { type: 'application/zip' });
	}
}
