// node --expose-internals tests/test_languages.mjs
// Toute phrase que l'interface affiche doit être dans ui/translations.js, dans les six langues. Ce programme lit le code de l'interface, en tire
// ce qui s'affiche, et dit ce qui manque. Une phrase qui n'est pas un texte pour le joueur se met dans PAS_UN_TEXTE.
import fs from 'node:fs';
import vm from 'node:vm';
import { createRequire } from 'node:module';
const acorn = createRequire(import.meta.url)('internal/deps/acorn/acorn/dist/acorn');
const UI = new URL('../ui/', import.meta.url), lire = (f) => fs.readFileSync(new URL(f, UI), 'utf8');
const SANS = new Set(['translations.js', 'languages.js', 'icons.js', 'thumbnails.js', 'audio_effects.js', 'host.js']);
let soucis = 0;
const rate = (...m) => { soucis++; console.log('MANQUE', ...m); };

// ---------------------------------------------------------------- le dictionnaire lui-même
const bac = vm.createContext({ console, WeakMap, Map, Set, localStorage: { getItem: () => null, setItem() {} }, hote: { envoyer(m) { bac.recu = m; } }, document: { documentElement: { style: { setProperty() {} } }, body: {}, createTreeWalker: () => ({ nextNode: () => null }) }, MutationObserver: class { observe() {} takeRecords() {} } });
vm.runInContext(lire('translations.js') + lire('languages.js') + ';globalThis.L=Langue;globalThis.TEXTES_=TEXTES;globalThis.LANGUES_=LANGUES;', bac);
bac.L.charger('en');
const vus = new Set(), trous = (s) => [...new Set(s.match(/\{\d\}|#\d/g) || [])].sort().join(' ');
let lignes = 0;
for (const l of bac.TEXTES_.split('\n')) {
  if (!l.trim()) continue;
  lignes++;
  const p = l.split('|');
  if (p.length !== 6 || p.some((x) => !x.trim() || x !== x.trim())) rate('ligne mal formée :', l);
  if (vus.has(p[0])) rate('deux fois la même phrase :', p[0]);
  vus.add(p[0]);
  for (const t of p.slice(1)) for (const x of trous(t).split(' ')) if (x && !trous(p[0]).split(' ').includes(x)) rate('trou inconnu', x, 'dans', t);
}

// ---------------------------------------------------------------- ce que le code affiche
const ATT = /^(title|aria-label|placeholder|data-info|alt)$/, lettres = /\p{L}{2,}/u;
/** Une phrase est-elle dite ? Les trous sont remplis de ce que le code y met souvent. */
const COMBLES = ['3', 'Lumière', '', 'e', 's', 'cette lumière', '3 h 05', 'Cacher'];
// Un modèle large (« {0} et {1} ») avale n'importe quelle phrase et en laisse les morceaux en français : ce n'est pas une traduction.
let avale = false; { const n = bac.L.nombres.bind(bac.L); bac.L.nombres = (x) => { if (/(^|[ ’])\p{Ll}{2}|^(Sa|Son|Ses|Le|La|Les|Un|Une|Des) /u.test(x)) avale = true; return n(x); }; }
const chercher = (t) => { avale = false; const x = bac.L.chercher(t); return avale ? null : x; };
function dite(s) {
  const n = new Set(s.match(/\u0001\d+\u0002/g) || []).size;
  if (!n) return chercher(s) != null;
  const essais = Math.min(8 ** n, 4096);
  for (let i = 0; i < essais; i++) { let k = i; const v = {}, comble = () => { const x = COMBLES[k % 8]; k >>= 3; return x; }; const t = s.replace(/\u0001(\d+)\u0002/g, (_, a) => (v[a] ??= comble())); if (chercher(t) != null) return true; }
  return false;
}
const entites = (s) => s.replace(/&nbsp;/g, '\u00a0').replace(/&#10;/g, '\n').replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&amp;/g, '&');
const PAS_UN_TEXTE = new Set(fs.readFileSync(new URL('languages_exceptions.txt', import.meta.url), 'utf8').split('\n').map((x) => x.trim()).filter(Boolean));
const JAMAIS = /^(op[=!<>]|cas|membre|cle$|appel:(\$|el\.|hote\.|.*(querySelector|EventListener|classList|closest|Storage|fetch|^icone|params|getElementById|createElement|setProperty|matches|startsWith|endsWith|includes|split|replace|join|getContext|localeCompare|normalize|padStart|toString|dire|toggle|setAttribute|getAttribute|hasAttribute|removeAttribute|postMessage|test|Error|envoyer|section|icone)$))/;
const manquent = new Map();
let combien = 0;
function phrase(brut, f, ou) {
  let s = entites(brut).replace(/\s+/g, ' ').trim();
  s = s.replace(/^(\u0001\d+\u0002\s*)+(?=[A-ZÀ-Ü«])/, '').trim();                 // une icône devant le texte
  const nu = s.replace(/\u0001\d+\u0002/g, '');
  if (!lettres.test(nu) || s.length > 1500 || s[0] === ')' || PAS_UN_TEXTE.has(s.replace(/\u0001(\d+)\u0002/g, '{$1}'))) return;
  combien++;
  const sans = s.replace(/^(\u0001\d+\u0002)+|(\u0001\d+\u0002)+$/g, '').trim();
  if (dite(s) || (sans !== s && dite(sans))) return;
  const k = s.replace(/\u0001(\d+)\u0002/g, '{$1}');
  if (!manquent.has(k)) manquent.set(k, `${f}:${ou}`);
}
/** Du html : le texte entre les balises, et les attributs qui se lisent. */
function html(s, f, ou) {
  let texte = '', i = 0;
  while (i < s.length) {
    if (s[i] === '<' && /[a-z/!]/i.test(s[i + 1] || '')) {
      phrase(texte, f, ou); texte = ''; i++;
      let q = null, att = '', val = '';
      for (; i < s.length; i++) {
        const c = s[i];
        if (q) { if (c === q) { if (ATT.test(att)) phrase(val, f, ou); q = null; } else val += c; } else if (c === '"' || c === "'") { q = c; val = ''; att = /([\w-]+)=$/.exec(s.slice(0, i))?.[1] || ''; } else if (c === '>') break;
      }
      i++;
    } else texte += s[i++];
  }
  phrase(texte, f, ou);
}
/** Là, les noms sont aussi des clés : { Capot: 'bonnet' }, et les mots des tables du haut s'affichent tels quels. */
const DE_CLES = new Set(['garage.js', 'object_details.js']);
const estHtml = (s) => /<\/?[a-z]/i.test(s);
function litteral(s, f, ou, ctx) {
  if (ctx === 'cle' && DE_CLES.has(f) && /^[A-ZÀ-Ü][a-zà-ü]/.test(s)) return phrase(s, f, ou);
  if (JAMAIS.test(ctx) || !lettres.test(s) || /^(M\d|[0-9a-f]{8} )/.test(s)) return;
  if (estHtml(s)) return html(s, f, ou);
  if (/^[\w-]+="/.test(s)) return html(`<x ${s}>`, f, ou);
  if (!/[ éèàêîôûçÉÀ’]/.test(s) && !/^[A-ZÀ-Ü][a-zà-ü]+(-[a-zà-ü]+)*$/.test(s)) return;                 // un mot de code
  if (/^[#.[]|^(data|aria)-|^(disabled|style=|class=|linear-|radial-|background|polygon|translate|scale|var\()|https?:|[{}=;]|^\w+ \w+-\w+$|^[a-z]+( [a-z]+)*$|\d+px|_/.test(s) && !/[éèàêç’]/.test(s)) return;
  phrase(s, f, ou);
}
for (const f of fs.readdirSync(UI).filter((x) => x.endsWith('.js') && !SANS.has(x))) {
  const src = lire(f), ast = acorn.parse(src, { ecmaVersion: 'latest', sourceType: 'script', locations: true });
  (function va(n, ctx) {
    if (!n || typeof n.type !== 'string') return;
    if (n.type === 'TemplateLiteral') {
      let s = ''; n.quasis.forEach((q, i) => { s += q.value.cooked + (n.expressions[i] ? `\u0001${i}\u0002` : ''); });
      if (!JAMAIS.test(ctx)) { if (estHtml(s)) html(s, f, n.loc.start.line); else if (/^[\w-]+="/.test(s)) html(`<x ${s}>`, f, n.loc.start.line); else if (/[A-ZÀ-Ü«éèàê]| [a-z]{2,} |^[a-z]{2,} | [a-z]{2,}$/.test(s) && !/^[a-z-]+[: ]|px|[;=(]\u0001|^[MLZ]\u0001|^\w+\.|:\/\//.test(s)) phrase(s, f, n.loc.start.line); }
      n.expressions.forEach((e) => va(e, 'trou')); return;
    }
    if (n.type === 'TaggedTemplateExpression') return;
    if (n.type === 'Literal') { if (typeof n.value === 'string') litteral(n.value, f, n.loc.start.line, ctx); return; }
    if (n.type === 'Property' && n.key.type === 'Identifier') litteral(n.key.name, f, n.loc.start.line, 'cle');
    for (const k in n) {
      if (k === 'loc') continue;
      const v = n[k]; let c = ctx;
      if (n.type === 'CallExpression') c = k === 'arguments' ? 'appel:' + src.slice(n.callee.start, n.callee.end) : '';
      else if (n.type === 'BinaryExpression') c = 'op' + n.operator; else if (n.type === 'Property') c = k === 'key' ? 'cle' : '';
      else if (n.type === 'MemberExpression' && k === 'property') c = 'membre'; else if (n.type === 'SwitchCase' && k === 'test') c = 'cas';
      else if (n.type === 'ArrowFunctionExpression' || n.type === 'FunctionExpression') c = '';
      if (Array.isArray(v)) v.forEach((x) => va(x, c)); else if (v && typeof v === 'object') va(v, c);
    }
  })(ast, '');
}
// Les rayons de l'atelier et les noms du jeu sont des clés d'objets.

for (const x of Object.keys(bac.recu.dits)) if (!vus.has(x)) rate('phrase du programme :', x);

// ---------------------------------------------------------------- les noms de la scène et du garage
for (const [, a] of lire('garage.js').matchAll(/^const RARE = \{([^}]*)\}/gm)) for (const [, m] of a.matchAll(/: '([^']+)'/g)) phrase(m, 'garage.js', 'RARE');
for (const m of JSON.parse(lire('garage.json')).rayons) phrase(m, 'garage.json', 'rayon');
for (const m of 'noir,blanc,gris clair,gris,gris foncé,beige,brun,brun foncé,rouge,orange,jaune,vert,turquoise,bleu,violet,rose,gris rosé,gris doré,Bleu foncé,Rose clair,Gris violet'.split(',')) phrase(m, 'object_details.js', 'nomCouleur');
const noms = vm.createContext({});
vm.runInContext(lire('names.js') + ';globalThis.N=[BETES,FAMILLES_BETES,ROLES.map((x)=>x[1]),TYPES_VEHICULES,RAYONS_VEHICULES.map((x)=>x[1]),OBJETS.map(([r,l])=>[r,...Object.values(l)]),RAYONS_OBJETS].flatMap((x)=>Object.values(x).flat())', noms);
for (const x of noms.N) if (x) phrase(x, 'names.js', 'nom');
for (const [, n] of lire('names.js').matchAll(/[0-9a-f]{8} ([^,`]+)/g)) if (/[éèàâôûêœÉ’]| (de|à) /.test(n)) phrase(n, 'names.js', 'arme');

// ---------------------------------------------------------------- les messages venus du jeu et du programme
const cpp = (d) => fs.readdirSync(new URL(d, import.meta.url)).filter((x) => /\.(h|cpp|cs)$/.test(x)).map((x) => [x, fs.readFileSync(new URL(d + x, import.meta.url), 'utf8')]);
for (const [f, s] of cpp('../core/')) {
  for (const [, m] of s.matchAll(/(?:rater|renoncer|raison = )\(?"([^"]+)"/g)) phrase(m, f, 'raison');
  for (const [, m] of s.matchAll(/"(?:lecture|garage|enregistrement|film) (?:x|rate) ([^"]{8,})"/g)) phrase(m, f, 'message');
}
for (const [f, s] of cpp('../host/')) for (const l of s.split('\n')) if (/Annoncer\(|Jeter\(|return "|throw new|\brate |"annonce/.test(l) && !/Dire\("log/.test(l)) for (const [, m] of l.replace(/\\"/g, '”').matchAll(/"([^"]*[A-Za-zà-ü’]{2,} [^"]*)"/g)) if (!/^(clip|musique|projet) $|[”{}<>^=]|^film /.test(m)) phrase(m.replace(/^rate /, '').replace(/ \($/, ''), f, 'message');

if (!process.argv.includes('--tout')) for (const [k, ou] of manquent) rate(ou, '|', k);
else for (const [k, ou] of manquent) console.log(ou + '\t' + k);
console.log(soucis ? `${soucis} souci(s)` : `langues : ${lignes} phrases dans 6 langues, ${combien} endroits du code vérifiés, tout est traduit`);
process.exitCode = soucis ? 1 : 0;
