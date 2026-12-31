// Les caméras du film : un point ajouté pour zoomer laisse la caméra vissée à sa place, et un plan se déplace sur la piste en passant par-dessus les autres.
// Sans navigateur : les vrais fichiers de ui/ tournent dans un décor de quelques lignes.  node tests/test_cameras.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {};
const decor = { localStorage: { getItem: () => null, setItem: rien }, console, Date, Math, performance, setTimeout, clearTimeout, setInterval: rien, requestAnimationFrame: rien, addEventListener: rien, navigator: {}, structuredClone,
  document: { querySelector: () => null, getElementById: () => null, querySelectorAll: () => [] }, etat: { l: 2560, h: 1440 }, hote: { reel: true, envoyer: rien }, Projets: { prevoir: rien }, $: () => null, S: { t: 0 }, PRISES: [],
  Lumieres: { oublier: rien }, Vfx: { oublier: rien }, Lecture: { regler: rien, nommer: rien, dire: rien, vite: () => 1, joue: false, jeu: { prete: true }, envoi: 0 }, Temps: { dessiner: rien, montrer: rien }, majFiche: rien, majAnnuler: rien, majVue: rien, annoncer: rien };
vm.createContext(decor);
vm.runInContext(['film_data', 'speed', 'world', 'curve', 'cameras', 'gizmo'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n') + '\n;globalThis.x = { FILM, Cameras, duree, filmAncien, Gizmo };', decor);
const { FILM, Cameras, filmAncien } = decor.x, S = decor.S;
let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit && ` : ${dit}`}`); };
const pres = (a, b, e = 1e-4) => Math.abs(a - b) < e, copie = (x) => JSON.parse(JSON.stringify(x));

// ---- « Voir les caméras » : décoché, même en vue libre ; le choix du joueur est gardé
{
  const garde = {}, store = decor.localStorage, regler = Cameras.regler, maj = Cameras.maj;
  decor.localStorage = { getItem: (k) => garde[k] ?? null, setItem: (k, v) => { garde[k] = v; } }; decor.garder = rien; Cameras.regler = Cameras.maj = rien;
  delete S.voirCameras; Cameras.libre = true;
  voir('caméras cachées tant qu’on ne les demande pas, vue libre comprise', Cameras.voit() === false);
  Cameras.BASCULES.voirCameras(true); delete S.voirCameras;
  voir('cochées par le joueur : encore là à la partie suivante', Cameras.voit() === true);
  Cameras.BASCULES.voirCameras(false); delete S.voirCameras;
  voir('décochées par le joueur : cachées à la partie suivante', Cameras.voit() === false);
  // Cachées, la caméra choisie se déplace encore avec ses poignées ; pas en lecture, ni si elle n'est pas à l'image.
  const { Gizmo } = decor.x, morceaux = FILM.morceaux, cameras = FILM.cameras;
  FILM.morceaux = [{ id: 'a', prise: 'A', de: 10, a: 70 }]; FILM.cameras = [{ id: 'k1', type: 'l', t: 5, d: 10, points: [] }]; S.camera = 'k1'; S.t = 8; Cameras.envoyes = ['k1'];
  Cameras.film = { plan: 0, p: [1, 2, 3], r: [0, 0, 0], champ: 50, map: 5 };
  voir('caméras cachées : la choisie garde ses poignées en vue libre', !Cameras.voit() && Gizmo.sujet()?.c.id === 'k1');
  decor.Lecture.joue = true; const enLecture = Gizmo.sujet(); decor.Lecture.joue = false;
  S.t = 30; voir('pas de poignées en lecture, ni hors de son plan', enLecture === null && !Gizmo.sujet());
  FILM.morceaux = morceaux; FILM.cameras = cameras; Cameras.film = null; Cameras.envoyes = []; delete S.camera; S.t = 0;
  Cameras.libre = false; decor.localStorage = store; Cameras.regler = regler; Cameras.maj = maj;
}
// ---- les traces de pneus : celles du jeu, sauf si le joueur les a appuyées
{
  const a = (f) => filmAncien(f).appui;
  voir('film neuf, film d’avant le réglage, ancien défaut (60) : les traces du jeu', FILM.appui === 0 && a({}) === 0 && a({ traces: 60 }) === 0);
  voir('une force choisie avant : à peu près la même, plafonnée', a({ traces: 0 }) === 0 && a({ traces: 25 }) === 45 && a({ traces: 40 }) === 100 && a({ traces: 100 }) === 100, [0, 5, 25, 30, 40, 100].map((t) => a({ traces: t })).join());
  voir('relu une deuxième fois : rien ne bouge', JSON.stringify(filmAncien(filmAncien({ traces: 25 }))) === JSON.stringify(filmAncien({ traces: 25 })) && a({ appui: 60 }) === 60 && !('traces' in filmAncien({ traces: 100 })));
}

// ---- le zoom sur une caméra vissée à une voiture qui roule à 30 m/s
FILM.morceaux = [{ id: 'a', prise: 'A', de: 10, a: 70 }];
const camera = () => ({ id: 'k1', nom: 'Caméra', type: 'f', t: 5, d: 10, sujet: 3, points: [{ t: 0, tc: 0, ta: 15, p: [450, 0, 2], r: [0, 0, 0], champ: 50, map: 5, cadre: null }] });
const place = (p) => [p.p[0] - 30 * p.ta, p.p[1], p.p[2]].map((x) => +x.toFixed(3)).join();  // vue de la voiture, comme le jeu la calcule
const vue = (a, champ = 50) => ({ p: [30 * a, 0, 2], r: [0, 0, 0], champ, map: 5 });
FILM.cameras = [camera()]; S.camera = 'k1'; S.t = 11; Cameras.pilote = null;
Cameras.vue = { plan: 0, ...vue(20.7) }; Cameras.vueX = 20.7;  // le jeu a 0,3 s de retard sur la tête de lecture : 9 m de route
{
  const c = Cameras.de('k1'), q = Cameras.repos(c, S.t - c.t);
  voir('point ajouté pour zoomer : même place par rapport à la voiture', q && place(q) === place(c.points[0]), q && place(q));
  const n = Cameras.capture(c, Cameras.vue);
  voir('point pris de l’image, le jeu en retard : daté de ce qu’elle montre', n.ta === 20.7 && place(n) === place(c.points[0]), `${n.ta}, ${place(n)}`);
}
// à la molette, en pilotant : seul le champ change, sur un point comme à côté
Cameras.pilote = 'k1'; Cameras.deplacee = false; Cameras.geste = false;
FILM.cameras = [camera()]; FILM.cameras[0].points.push({ t: 8, tc: 0, ta: 15, p: [450, 0, 2], r: [0, 0, 0], champ: 40, map: 5, cadre: null });
S.t = 9; Cameras.ecrire(Cameras.de('k1'), vue(18.9, 25));
{ const l = Cameras.de('k1').points; voir('zoom à la molette entre deux points : un troisième, à la même place', l.length === 3 && l[1].champ === 25 && new Set(l.map(place)).size === 1, l.map((p) => `${p.champ}° ${place(p)}`).join(' | ')); }
S.t = 13; Cameras.ecrire(Cameras.de('k1'), vue(22.8, 20));
{ const l = Cameras.de('k1').points; voir('zoom à la molette sur un point : il ne bouge pas', l.length === 3 && l[2].champ === 20 && place(l[2]) === place(l[0])); }
Cameras.deplacee = true; Cameras.ecrire(Cameras.de('k1'), { ...vue(23, 20), p: [30 * 23 - 4, 1, 2] });
{ const l = Cameras.de('k1').points; voir('déplacée pour de bon : la nouvelle place est gardée', place(l[2]) !== place(l[0])); voir('  et elle n’est plus au repos en chemin', Cameras.repos(Cameras.de('k1'), 6) === null); }
Cameras.pilote = null;

// ---- déplacer un plan
const cam = (id, t, d) => ({ id, nom: id, type: 'l', t, d, points: [{ t: 0, tc: 0, ta: t, p: [0, 0, 0], r: [0, 0, 0], champ: 50, map: 5 }, { t: d, tc: d, ta: t + d, p: [1, 0, 0], r: [0, 0, 0], champ: 50, map: 5 }], secousses: [{ t: d / 2, d: 0.2, force: 0.5 }] });
const dit = (l) => l.map((c) => `${c.id.replace(/^k.*/, '+')} ${+c.t.toFixed(3)}-${+(c.t + c.d).toFixed(3)}`).join(', ');
const L = [cam('A', 0, 4), cam('B', 4, 3), cam('C', 7, 5), cam('D', 20, 5)];
const cas = [
  ['B', 5, 'A 0-5, B 5-8, C 8-12, D 20-25', 'à droite : la suivante est recouverte, la précédente comble'],
  ['B', 3, 'A 0-3, B 3-6, C 6-12, D 20-25', 'à gauche : l’inverse'],
  ['B', 14, 'A 0-7, C 7-12, B 14-17, D 20-25', 'par-dessus une autre, dans un trou'],
  ['D', 8, 'A 0-4, B 4-7, C 7-8, D 8-13', 'seule, déposée sur la fin d’une autre'],
  ['B', 21, 'A 0-7, C 7-12, D 20-21, B 21-24, + 24-25', 'au milieu d’une plus longue : elle la partage'],
  ['B', 4, 'A 0-4, B 4-7, C 7-12, D 20-25', 'revenue à sa place : rien n’a changé'],
];
for (const [id, t, veut, nom] of cas) { const l = Cameras.deplacer(copie(L), id, t); voir(nom, dit(l) === veut, dit(l)); }
voir('revenue à sa place, pas un chiffre ne change', JSON.stringify(Cameras.deplacer(copie(L), 'B', 4)) === JSON.stringify(L));
let x = 7, faux = 0;
const hasard = () => (x = (x * 48271) % 2147483647) / 2147483647;
for (let i = 0; i < 4000; i++) {
  const l0 = []; let t = hasard() * 2;
  for (let k = 0; k < 12; k++) { const d = 0.2 + hasard() * 4; l0.push(cam(`k${k}`, t, d)); t += d + (hasard() < 0.7 ? 0 : hasard() * 3); }
  const q = l0[Math.floor(hasard() * 12)], l = Cameras.deplacer(copie(l0), q.id, hasard() * t), m = l.find((c) => c.id === q.id);
  const quand = (c) => c.points.map((p) => (c.t + p.t).toFixed(3)).join();  // l'instant de ses points dans le film : une voisine recoupée garde son mouvement
  if (m.d !== q.d || JSON.stringify(m.points) !== JSON.stringify(q.points) || new Set(l.map((c) => c.id)).size !== l.length || l.some((c, j) => c.d < 0.0099 || c.t < -1e-9 || (j && l[j - 1].t + l[j - 1].d > c.t + 1e-6)
    || (c !== m && !l0.some((o) => (o.id === c.id || c.id.length > 3) && quand(o) === quand(c))))) faux++;
}
voir('4000 déplacements au hasard : ni chevauchement, ni plan vide, ni point déplacé', !faux, `${faux} faux`);
// ---- les fondus
FILM.cameras = [{ ...camera(), id: 'k1', t: 5, d: 10, arrivee: 2, depart: 4 }, { ...camera(), id: 'k2', t: 15, d: 45, depart: 1, voile: 'blanc' }];
voir('noir au premier instant, plus rien après l’arrivée', Cameras.voile(5) === 1 && Cameras.voile(7.01) === 0 && Cameras.voile(4.9) === 0, `${Cameras.voile(5)} ${Cameras.voile(6)}`);
voir('à mi-chemin, à moitié', pres(Cameras.voile(6), 0.5) && Cameras.voile(5.5) > 0.8);
voir('noir à la dernière image, franc à la suivante', pres(Cameras.voile(15 - 1 / 60), 1) && Cameras.voile(15) === 0);
voir('blanc à la fin du film', pres(Cameras.voile(60 - 1 / 60), -1) && pres(Cameras.voile(60), -1));
{ const [x, y] = Cameras.couper(FILM.cameras[0], 1); voir('coupée : l’arrivée d’un côté, le départ de l’autre', x.arrivee === 1 && !x.depart && !y.arrivee && y.depart === 4); }
// ---- la vue : ce qui la change, et ce qui la garde
{
  const L = decor.Lecture, dits = [], dodo = (ms) => new Promise((r) => setTimeout(r, ms));
  let ecrit = 0;
  const barre = { set innerHTML(x) { ecrit++; }, hidden: false }, im = { classList: { toggle: rien } };
  Object.assign(decor, { $: (q) => (q === '#vue-barre' ? barre : q === '#image' ? im : null), Scene: { montre: null, pointe: () => false, choisie: () => null, listes: {} }, Gizmo: { barre: () => '', vider: rien }, icone: () => '', echapper: (x) => x });
  Object.assign(decor.Lumieres, { choisie: () => null }); Object.assign(decor.Vfx, { choisie: () => null });
  Object.assign(L, { demandee: 'A', dire: (o) => dits.push(o), suivre: rien });
  Cameras.regler = Cameras.maj = Cameras.tracer = rien; Cameras.pilote = null; Cameras.libre = false;
  for (let i = 0; i < 20; i++) Cameras.barre();
  const calme = ecrit; Cameras.libre = true; Cameras.barre(); Cameras.libre = false;
  voir('la barre ne se refait que si elle change : un clic pendant la lecture tient', calme === 1 && ecrit === 2, `${calme} puis ${ecrit}`);
  S.t = 1; L.jeu = { prete: false }; const vieux = Cameras.demander(() => Cameras.entrer()); Cameras.sortir(); L.jeu = { prete: true }; await vieux;
  voir('vue libre demandée, puis Film avant que le clip s’ouvre : on reste sur le film', !Cameras.libre);
  await Cameras.demander(() => Cameras.entrer()); voir('  demandée seule : on y va', Cameras.libre);
  Cameras.vue = { plan: -3, p: [1, 2, 3], r: [0.1, 0, 0.5], champ: 40 }; Cameras.retenir(); Cameras.quitter(); dits.length = 0; Cameras.retrouver();
  voir('le même clip rouvert : la vue libre reprend où elle était', Cameras.libre && dits.join() === 'libre 1 1 2 3 0.1 0 0.5 40', dits.join());
  Cameras.quitter(); Cameras.retrouver(); voir('  une seule fois', !Cameras.libre);
  Cameras.libre = true; Cameras.vue = { plan: -3, p: [1, 2, 3], r: [0, 0, 0], champ: 40 }; Cameras.retenir(); Cameras.quitter(); Cameras.vue = null; Cameras.retenir(); Cameras.retrouver();
  voir('  même rouvert deux fois de suite', Cameras.libre); Cameras.sortir();
  Cameras.retenir(); Cameras.retrouver(); voir('  et Film l’oublie', !Cameras.libre);
  let pauses = 0; L.joue = true; L.lire = () => { pauses++; L.joue = false; }; Cameras.entrer(); voir('entrer en vue libre met en pause', pauses === 1 && Cameras.libre); Cameras.sortir();
}
console.log(rates ? `${rates} RATÉS` : 'TOUT BON'); process.exit(rates ? 1 : 0);
