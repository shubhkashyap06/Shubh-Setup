// Puts the planner's files into one package, which the laptop app carries inside: node tools/pack.mjs out.bin
// PLANNER_CONFIG=other.json takes another config.json, to try things.
// For each file: two bytes for the length of its name, the name, four bytes for its size, the file
import { readFileSync, writeFileSync } from 'node:fs';
import { files } from './stamp.mjs';
const root = new URL('..', import.meta.url), out = [], skip = /^(manifest|icons\/(?!favicon))/;
for (const f of [...files().filter(f => !skip.test(f)), 'fonts/AlbertSans-OFL.txt', 'img/body-MIT.txt']) { let d = f === 'config.json' && process.env.PLANNER_CONFIG ? readFileSync(process.env.PLANNER_CONFIG) : readFileSync(new URL(f, root)); if (f === 'index.html') d = Buffer.from(String(d).replace(/<link rel="(manifest|apple-touch-icon)"[^>]*>\n/g, '')); const n = Buffer.from(f), h = Buffer.alloc(6 + n.length); h.writeUInt16LE(n.length); n.copy(h, 2); h.writeUInt32LE(d.length, 2 + n.length); out.push(h, d); }
const all = Buffer.concat(out); writeFileSync(process.argv[2] || 'planner.bin', all); console.log(process.argv[2] || 'planner.bin', all.length, 'bytes');
