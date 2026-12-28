// The planner on your own computer: node serve.mjs, then open http://localhost:8080
// As long as config.json is empty, a stand-in for Supabase runs along, so that you can try the sync in two browsers. It forgets everything at the end.
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { extname, join, normalize } from 'node:path';
import { fileURLToPath } from 'node:url';
import { cloud } from './tests/cloud.mjs';

const here = fileURLToPath(new URL('.', import.meta.url)), port = Number(process.env.PORT) || 8080, home = `http://localhost:${port}`, trial = cloud(), E = process.env;
const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8', '.json': 'application/json', '.webmanifest': 'application/manifest+json', '.png': 'image/png', '.jpg': 'image/jpeg', '.webp': 'image/webp', '.woff2': 'font/woff2', '.svg': 'image/svg+xml', '.txt': 'text/plain; charset=utf-8' };
async function config() { const c = E.CLOUD ? { url: E.CLOUD, key: E.CLOUD_KEY, provider: E.CLOUD_PROVIDER } : JSON.parse(await readFile(join(here, 'config.json'), 'utf8')); return c.url ? c : E.CLOUD === '' ? c : { url: home, key: trial.key }; }

createServer(async (req, res) => {
  const path = decodeURIComponent(new URL(req.url, home).pathname);
  if (/^\/(auth|rest|functions)\/v1\//.test(path)) {
    const parts = []; for await (const d of req) parts.push(d); const r = await trial.fetch(home + req.url, { method: req.method, headers: req.headers, body: parts.length ? String(Buffer.concat(parts)) : undefined });
    res.writeHead(r.status, Object.fromEntries(r.headers)); res.end(Buffer.from(await r.arrayBuffer())); return;
  }
  const name = normalize(path.endsWith('/') ? path + 'index.html' : path).replace(/^([/\\]|\.\.)+/, '');
  if (/^(supabase|tests|tools)[/\\]|(^|[/\\])\./.test(name)) { res.writeHead(404); res.end(); return; }
  try { const body = name === 'config.json' ? JSON.stringify(await config()) : await readFile(join(here, name)); res.writeHead(200, { 'content-type': TYPES[extname(name)] || 'application/octet-stream', 'cache-control': 'no-cache', 'access-control-allow-origin': '*' }); res.end(body); }
  catch { res.writeHead(404); res.end('Not found'); }
}).listen(port, () => console.log(`Planner: ${home}`));
