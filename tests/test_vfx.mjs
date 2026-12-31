// Les VFX et la neige du montage : ce qui part au jeu, le gizmo de celui que l'on choisit, l'accroche. Les vrais fichiers de ui/, sans navigateur.  node tests/test_vfx.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {};
const decor = { localStorage: { getItem: () => null, setItem: rien }, console, Date, Math, performance, setTimeout, clearTimeout, setInterval: rien, requestAnimationFrame: rien, addEventListener: rien,
  document: { querySelector: () => null, getElementById: () => null, querySelectorAll: () => [], documentElement: { style: { setProperty: rien } }, createElement: () => ({ getContext: () => null, style: {} }) },
  etat: { l: 2560, h: 1440 }, hote: { reel: true, envoyer: rien }, Projets: { prevoir: rien }, $: () => null, S: { t: 1 }, PRISES: [] };
vm.createContext(decor);
const tout = ['film_data', 'speed', 'curve', 'world', 'effects', 'cameras', 'lights', 'vfx'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n');
vm.runInContext(tout + '\n;globalThis.x = { FILM, S, Vfx, Lumieres, Monde, MODELES_VFX, SONS_VFX, BRUITS_VFX, numeroVfx, empreinte, places };', decor);
const { FILM, S, Vfx, Lumieres, Monde, MODELES_VFX, SONS_VFX, BRUITS_VFX, numeroVfx, empreinte, places } = decor.x;

let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit && ` : ${dit}`}`); };
const point = (o) => ({ t: 0, tc: 0, ta: 1, p: [1, 2, 3], r: [0, 0, 0], teinte: 300, sat: 0, clarte: 100, opacite: 100, force: 100, taille: 100, ...o });
const vfx = (id, o = {}, p = {}) => ({ id, nom: id, genre: 'fumigene', t: 1, d: 4, prise: 'A', sujet: null, suivi: 0, entree: 0, sortie: 0, doux: true, points: [point(p)], ...o });
/** L'ordre, découpé comme le jeu le découpe. */
const lire = (o) => (o.split(' ')[3] || '').split(';').filter(Boolean).map((e) => { const [tete, ...points] = e.split('/'); return { tete: tete.split(',').map(Number), points: points.map((q) => q.split(',').map(Number)) }; });

FILM.morceaux = [{ id: 'a', prise: 'A', de: 0, a: 10 }];
FILM.cameras = [], FILM.lumieres = [];

// ---- le catalogue
voir('chaque modèle a son nom à lui dans le jeu', new Set(MODELES_VFX.map((x) => numeroVfx(x.brut))).size === MODELES_VFX.length, `${MODELES_VFX.length} modèles`);
voir('  et son identifiant', new Set(MODELES_VFX.map((x) => x.id)).size === MODELES_VFX.length);

// ---- leur son
{
  const fichiers = readFileSync(join(ui, '..', 'core', 'vfx_sound.h'), 'utf8').match(/g_sons\[\]\{([\s\S]*?)\};/)[1].match(/L"[a-z]*"/g).map((x) => x.slice(2, -1)), { SONS_VFX, BRUITS_VFX } = decor.x;
  voir('la page et le moteur rangent les bruits dans le même ordre', fichiers.join() === SONS_VFX.join(), `${fichiers.length - 1} bruits`);
  voir('chaque bruit cité existe, pour un modèle qui existe', Object.entries(BRUITS_VFX).every(([id, [s, h]]) => MODELES_VFX.some((x) => x.id === id) && SONS_VFX.indexOf(s) > 0 && h > 0.25 && h < 4));
  FILM.vfx = [vfx('v1', { genre: 'moyenne', son: 100 }), vfx('v2', { genre: 'moyenne' }), vfx('v3', { genre: 'panache', son: 100 }), vfx('v4', { genre: 'camp', son: 0 })];
  const q = lire(Vfx.ordre(places()[0])).map((e) => e.tete);
  voir('avec le son ; un projet d’avant, un modèle muet ou un son coupé : rien', q[0][18] === 1 && q[0][20] === 1 && !q[1][18] && !q[2][18] && !q[3][18], q.map((e) => e.slice(18).join('/')).join(' '));
}

// ---- ce qui part au jeu
FILM.vfx = [vfx('v1'), vfx('v2', { sujet: 16 }), vfx('v3', { sujet: -2 }), vfx('v4', { eteinte: true }), vfx('v5', { sujet: 9, prise: 'B' })];
let m = places()[0], l = lire(Vfx.ordre(m));
voir('un VFX éteint ne part pas', l.length === 4 && !Vfx.envoyees.includes('v4'));
voir('au décor, à un sujet, à la caméra', l[0].tete[7] === -1 && l[1].tete[7] === 16 && l[2].tete[7] === -2);
voir('le sujet d’un autre clip ne s’accroche à personne dans celui-ci', l[3].tete[7] === -1);
voir('le numéro du modèle se recolle', ((l[0].tete[1] << 16 | l[0].tete[2]) >>> 0) === numeroVfx('exp_grd_smoke_grenade'));
voir('rien d’illisible', l.every((e) => e.tete.every(Number.isFinite) && e.points.every((p) => p.every(Number.isFinite))));
const avant = l.map((e) => e.tete[0]);
FILM.vfx.shift(), l = lire(Vfx.ordre(m));
voir('en supprimer un ne renumérote pas les autres : leur fumée ne repart pas de zéro', l.map((e) => e.tete[0]).join() === avant.slice(1).join());

// ---- la couleur
const teinte = (o) => { FILM.vfx = [vfx('c', {}, o)]; return lire(Vfx.ordre(m))[0].points[0].slice(10, 13); };
voir('sans saturation, la couleur du jeu', teinte({ sat: 0 }).join() === '1,1,1', teinte({ sat: 0 }).join());
const rouge = teinte({ teinte: 0, sat: 100 }), bleu = teinte({ teinte: 240, sat: 100 });
voir('rouge et bleu', rouge[0] > rouge[2] && bleu[2] > bleu[0], `${rouge} ; ${bleu}`);
voir('la clarté assombrit', teinte({ clarte: 50 })[0] < 0.6);

// ---- le gizmo : il se dessinait sur la lumière choisie, jamais sur le VFX
FILM.vfx = [vfx('v1'), vfx('v2')], FILM.lumieres = [], Vfx.ordre(m), Lumieres.ordre(m);
S.vfx = 'v2', S.lumiere = null, S.outil = 'vfx', S.nue = S.rendu = false;
voir('le gizmo va au VFX choisi', Vfx.ordreVoir() === '1 1', Vfx.ordreVoir());
voir('  pas aux lumières', Lumieres.ordreVoir().endsWith(' -1'), Lumieres.ordreVoir());
S.rendu = true;
voir('  et jamais dans une vidéo', Vfx.ordreVoir().startsWith('0'));
S.rendu = false;

// ---- la neige
const monde = (w) => Monde.ordre({ monde: w });
voir('un monde intact n’envoie rien', monde({}) === '' && monde(undefined) === '');
voir('le sol seul suffit', monde({ sol: 50 }) === '0.000 -1 0 0 0 0.500 0.000', monde({ sol: 50 }));
voir('sans neige, l’ordre d’avant', monde({ h: 12, mn: 30, ref: 1.5, fige: true }) === '1.500 12 30 1 0');
voir('sol et flocons', monde({ meteo: 'AM_HighPressure', sol: 80, flocons: 60 }) === `0.000 -1 0 0 ${empreinte('AM_HighPressure').toString(16)} 0.800 0.600`);
voir('  un film d’avant, au ciel couvert, prend le soleil', monde({ meteo: 'AM_Overcast', sol: 80, flocons: 60 }) === monde({ meteo: 'AM_HighPressure', sol: 80, flocons: 60 }));
voir('  sans flocons, le ciel choisi reste', monde({ meteo: 'AM_Overcast', sol: 80 }).includes(empreinte('AM_Overcast').toString(16)));

console.log(rates ? `${rates} RATES` : 'tout va bien');
process.exitCode = rates ? 1 : 0;
