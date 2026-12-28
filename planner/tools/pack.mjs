// Puts the whole planner into one page, for the laptop app and for people who like a single file: node tools/pack.mjs out.html
import { readFileSync, writeFileSync } from 'node:fs';
const root = new URL('..', import.meta.url), text = f => readFileSync(new URL(f, root), 'utf8'), TYPES = { jpg: 'image/jpeg', webp: 'image/webp', png: 'image/png', woff2: 'font/woff2' };
const data = f => `data:${TYPES[f.split('.').pop()]};base64,${readFileSync(new URL(f, root)).toString('base64')}`;
let page = text('index.html');
page = page.replace(/<link rel="(manifest|preload|apple-touch-icon)"[^>]*>\n/g, '').replace(/href="(icons\/favicon\.png)"/, (_, f) => `href="${data(f)}"`);
page = page.replace('<link rel="stylesheet" href="styles.css">', () => `<style>\n${text('styles.css').replace(/url\(((?:img|fonts)\/[^)]+)\)/g, (_, f) => `url(${data(f)})`)}</style>`);
page = page.replace(/<script src="(js\/[a-z]+\.js)"><\/script>/g, (_, f) => `<script>\n${text(f).replace(/'(img\/[^']+)'/g, (_, g) => `'${data(g)}'`)}</script>`);
if (/(src|href)="(js|img|icons|fonts|styles)/.test(page.replace(/data:[^"')]+/g, ''))) throw new Error('something was left outside');
writeFileSync(process.argv[2] || 'planner.html', page); console.log(process.argv[2] || 'planner.html', page.length);
