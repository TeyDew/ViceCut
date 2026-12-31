// Sert le dossier ui/ pour regarder l'interface dans un navigateur, sans le jeu.
import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { join, normalize, extname } from 'node:path';

const racine = join(import.meta.dirname, '..', 'ui');
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.svg': 'image/svg+xml' };
createServer(async (q, r) => {
  const p = new URL(q.url, 'http://x').pathname, f = normalize(join(racine, p === '/' ? 'index.html' : p));
  if (!f.startsWith(racine)) return r.writeHead(403).end();
  try {
    const d = await readFile(f);
    r.writeHead(200, { 'content-type': (types[extname(f)] || 'application/octet-stream') + '; charset=utf-8', 'cache-control': 'no-store' }).end(d);
  } catch { r.writeHead(404).end(); }
}).listen(4717, '127.0.0.1');
