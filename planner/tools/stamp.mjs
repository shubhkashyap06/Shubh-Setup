// Writes the list of files and their common version into sw.js, so that installed planners notice a new version: npm run stamp
import { createHash } from 'node:crypto';
import { readFileSync, readdirSync, writeFileSync } from 'node:fs';
const root = new URL('..', import.meta.url), text = f => readFileSync(new URL(f, root));
export function files() {
  const l = ['index.html', 'styles.css', 'manifest.webmanifest', 'config.json'];
  for (const d of ['js', 'fonts', 'img', 'icons']) for (const f of readdirSync(new URL(d, root)).sort()) if (!/\.(json|txt)$|^shot-|^\./.test(f)) l.push(`${d}/${f}`);
  return l;
}
export function stamped() {
  const l = files(), h = createHash('sha256'); for (const f of l) h.update(f).update(text(f));
  const s = String(text('sw.js')).replace(/^const VERSION = .*$/m, `const VERSION = '${h.digest('hex').slice(0, 12)}';`);
  return s.replace(/^const FILES = .*$/m, `const FILES = ${JSON.stringify(l.map(f => f === 'index.html' ? './' : f)).replace(/"/g, "'")};`);
}
if (process.argv[1] && import.meta.url.endsWith(process.argv[1].split(/[/\\]/).pop())) { writeFileSync(new URL('sw.js', root), stamped()); console.log('sw.js stamped,', files().length, 'files'); }
