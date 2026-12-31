// Le menu des véhicules (ui/garage.js) avec ses vraies données, sans navigateur ni jeu : la liste, l'atelier, les touches, les ordres envoyés.  node tests/test_garage.mjs
import { existsSync, readFileSync, readdirSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {}, dits = [], relus = [], gardes = [], annonces = [];
const fichier = (n) => ({ text: async () => readFileSync(join(ui, n), 'utf8'), json: async () => JSON.parse(readFileSync(join(ui, n), 'utf8')) });
const element = { hidden: false, textContent: '', innerHTML: '', classList: { toggle: rien, add: rien } };
const decor = { console, performance, setTimeout, clearTimeout, atob, fetch: async (n) => fichier(n), requestAnimationFrame: rien, addEventListener: rien, localStorage: { getItem: () => null, setItem: rien },
  document: { addEventListener: rien, querySelector: () => null, querySelectorAll: () => [] }, $: () => element, S: { menu: true, editeur: false }, etat: { version: 'essai' }, hote: { reel: true, envoyer: (m) => (m.t === 'vehiculesGarder' ? gardes.push(m.texte) : m.t !== 'garage' ? 0 : /^lire/.test(m.ordre) ? relus.push(m.ordre) : dits.push(m.ordre)) },
  annoncer: (t) => annonces.push(t), icone: () => '', logo: () => '', signe: () => '', garder: rien, LIGNES: () => [{ act: 'enregistrer', nom: 'Enregistrer' }, { act: 'recharger', nom: 'Recharger' }], ACTIONS: { fermerMenu: () => (decor.S.menu = false) } };
vm.createContext(decor);
vm.runInContext("const LANGUES = [['en', 'English'], ['fr', 'Français']], Langue = { code: 'fr' };" + ['object_details', 'garage'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n') + '\n;globalThis.x = { Garage, Pieces, ATELIER, TEINTES, ZONES, FINITIONS };', decor);
const { Garage: G, ATELIER, TEINTES, ZONES, FINITIONS } = decor.x;
let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit !== '' ? ` : ${dit}` : ''}`); };
const attendre = (ms = 20) => new Promise((r) => setTimeout(r, ms));

await G.charger();
const { modeles, vehicules, rayons } = G.d, tous = modeles.flatMap((m) => m.l);
voir('les véhicules se chargent', modeles.length > 300 && tous.length > 3500, `${modeles.length} modèles, ${vehicules.length} versions, ${tous.length} variantes`);
voir('  chacun a un nom et une catégorie', modeles.every((m) => m.nom && rayons[m.rayon]));
voir('  les pièces de chaque variante sont connues', tous.every((x) => G.pieces(x).every((p) => G.slotDe(p) >= 0)));
const comet = modeles.find((m) => m.k === 'cometretro'), large = comet?.sp.filter((x) => /wide body RWD/i.test(G.decrire(x))) || [];
voir('la Comet de 1988 wide body est dans les spéciales', large.length === 3, large.map((x) => G.decrire(x)).join(' ; '));
console.log('     ', modeles.filter((m) => m.sp.length).length, 'modèles ont des spéciales,', modeles.reduce((a, m) => a + m.sp.length, 0), 'variantes');
voir('la Sanchez à moteur préparé aussi', modeles.find((m) => m.k === 'sanchez').sp.length > 0);

// ---- l'atelier
const connus = new Set([...Object.values(ATELIER).flatMap((r) => Object.values(r)).join(' ').split(' '), ...ZONES.flatMap((z) => [z.couleur, z.finition, z.reflets].filter(Boolean))]), perdus = [...connus].filter((n) => !G.d.parNom.has(n));
voir('les emplacements de l’atelier existent', perdus.length < 40, `${connus.size - perdus.length} sur ${connus.size} ; absents : ${perdus.join(' ')}`);
let sans = 0, peu = 0, doubles = [], fautes = 0, autres = 0;
for (const v of vehicules) {
  G.c = { v, m: modeles.find((m) => m.k === v.k), sur: new Map(), choisis: new Set(), pieces: [], depart: [] };
  for (const r of Object.keys(ATELIER)) { const l = [...(r === 'Peinture' ? G.peinture() : []), ...G.choix(r)]; if (new Set(l.map((x) => x.nom)).size !== l.length) doubles.push(r); if (r === 'Peinture') { const z = G.zone(l[0].zone); if (l[0].nom !== 'Couleur principale' || z[0].l.length !== 250 || z[2].l.length !== 250) sans++; if (z[1].l.filter(Boolean).length !== 90) peu++; for (const x of z) for (const q of x.l) if (/undefined|NaN/.test(G.nomPiece(x, q))) fautes++; } }
  autres += G.autres().length;
}
voir('chaque véhicule a ses 250 couleurs et 249 teintes de reflets, et presque tous 90 finitions', sans === 0 && peu === 6, `${sans} sans, ${peu} avec moins de finitions`);
voir('aucun rayon n’a deux lignes du même nom', doubles.length === 0, [...new Set(doubles)].join());
voir('chaque finition a son nom', fautes === 0 && FINITIONS.length === 90 && new Set(FINITIONS).size === 90, FINITIONS.slice(0, 17).join(', '));
console.log('      pièces sans nom :', Math.round(autres / vehicules.length), 'emplacements par véhicule en moyenne');
for (const f of ['light_tint_front', 'light_tint_rear']) {
  const s = G.d.parNom.get(f), l = []; G.c.v.obligatoire = new Set(); G.poste(new Map([[s, G.options(vehicules.find((v) => G.options(v).has(s))).get(s)]]), l, 'Feux', s);
  voir(`teintes ${f} : toutes nommées, clair d'abord`, l[0].l.slice(1).every((p) => TEINTES.has(p)), l[0].l.map((p) => G.nomPiece(l[0], p)).join(', '));
}

const sonsDe = (n) => { const m = modeles.find((x) => x.k === n), v = m.vs[0]; G.c = { v, m, sur: new Map(), pieces: [], depart: [] }; return G.choix('Performances').filter((x) => /^Son /.test(x.nom)); };
const sz = sonsDe('sanchez');
voir('la Sanchez a le choix du son, 2 temps d’abord', sz.length === 2 && sz[0].l[1] === '56776c55' && sz[0].l.length === 4 && sz[1].l.length === 4, sz.map((x) => x.l.map((p) => G.nomPiece(x, p)).join(', ')).join(' ; '));
voir('  dit en toutes lettres dans la liste', G.court(sz[0], '') === 'D’origine' && G.court(sz[0], '56776c55') === '2 temps');
voir('  une voiture ne l’a pas', sonsDe('comet7').length === 0);
const dt = modeles.filter((m) => m.l.some((x) => G.deuxTemps(x)));
voir('les variantes à 2 temps du jeu sont dites et dans les spéciales', dt.map((m) => m.k).sort().join() === 'cliffhanger,manchez,sanchez' && dt.every((m) => m.l.filter((x) => G.deuxTemps(x)).every((x) => /moteur 2 temps/i.test(G.decrire(x)) && m.sp.includes(x))), dt.find((m) => m.k === 'sanchez').sp.map((x) => G.decrire(x)).join(' ; '));

// ---- les touches, de l'ouverture au véhicule personnalisé
const k = (...l) => l.forEach((t) => G.touche(t));
G.c = null; G.poser(1, true); G.dessiner();
const rang = G.lignes.findIndex((x) => x.nom === 'Sportives'); for (let i = 0; i < rang; i++) k('bas');
k('ok'); voir('une catégorie s’ouvre', G.page().titre === 'Sportives');
while (!/^Comet.S2$/.test(G.lignes[G.page().i].nom)) k('bas');
voir('  la carte montre la voiture', /garage\/[0-9a-f]{8}\.webp/.test(G.lignes[G.page().i].carte()));
k('ok', 'ok');
const cree = dits.at(-1); voir('Entrée la demande au jeu', /^creer [0-9a-f]{16} [0-9a-f]{8} x( [0-9a-f]{8})+$/.test(cree), cree.slice(0, 60) + '…');
k('ok'); voir('  une seule fois, même en insistant', dits.filter((d) => d.startsWith('creer')).length === 1);
const [, mod, ver, , ...pieces] = cree.split(' ');
G.recevoir('cree 1'); G.recevoir(`cible 1 ${mod} ${ver} 1 0 ${pieces.join(' ')}`); await attendre();
voir('puis l’atelier s’ouvre', G.onglet === 2 && G.page().titre === 'Personnaliser' && G.crees === 1);
voir('  chaque rayon une seule fois, avec son icône', new Set(G.lignes.map((x) => x.nom)).size === G.lignes.length && G.lignes.every((x) => x.ic), G.lignes.map((x) => x.nom).join(', '));
while (G.lignes[G.page().i].nom !== 'Peinture') k('bas');
k('ok'); voir('la peinture : une ligne par zone', G.lignes[0].nom === 'Couleur principale' && G.lignes.some((x) => x.nom === 'Jantes'), G.lignes.map((x) => `${x.nom} = ${x.note}`).join(', '));
k('ok'); voir('  couleur, finition et reflets ensemble', G.lignes.map((x) => x.nom).join() === 'Couleur,Finition,Reflets', G.lignes.map((x) => x.note).join(', '));
k('ok'); const n0 = dits.length;
k('droite'); voir('une couleur s’essaie tout de suite', /^pieces \+[0-9a-f]{8}( \+[0-9a-f]{8})?$/.test(dits.at(-1)), dits.at(-1));
k('retour'); voir('  Retour rend celle d’avant', dits.at(-1).startsWith('tenue ') && dits.at(-1).split(' ').length === pieces.length + 1);
k('ok', 'droite', 'ok'); await attendre(340); voir('  Entrée la garde', relus.at(-1) === `lire ${G.change}` && !dits.slice(n0 + 2).some((d) => d.startsWith('tenue')), relus.at(-1));
{ // une métallisée sans reflets brillerait en rose : ils suivent la couleur, sauf si on les a choisis
  const z = ZONES[0], de = (n) => G.c.sur.get(G.d.parNom.get(n)), i = (n) => G.lignes.findIndex((x) => x.nom === n), vers = (n) => { while (G.lignes[G.page().i].nom !== n) k('bas'); };
  voir('  les reflets suivent la couleur', de(z.reflets) === G.assortis(z) && G.lignes[i('Reflets')].note === 'Assortis à la couleur', `${G.hex(de(z.couleur))} ${G.hex(de(z.reflets))}`);
  vers('Finition'); k('ok'); vers('Mate'); k('ok'); voir('  la texture se choisit par son nom', G.lignes[i('Finition')].note === 'Mate' && G.d.finitions[de(z.finition)] === 3);
  vers('Reflets'); k('droite'); const choisi = de(z.reflets); vers('Couleur'); k('droite'); voir('  des reflets choisis ne bougent plus', de(z.reflets) === choisi && G.lignes[i('Reflets')].note !== 'Assortis à la couleur', G.lignes[i('Reflets')].note);
}
// Les néons et la crémaillère : par couleur, sans toucher au reste.
{
  const vers = (nom) => { for (let i = 0; i < 60 && G.lignes[G.page().i].nom !== nom; i++) k('bas'); return G.lignes[G.page().i]; }, note = (nom) => G.lignes.find((x) => x.nom === nom)?.note;
  const lire = async (p) => { G.recevoir(`cible 1 ${mod} ${ver} 1 0 ${p.join(' ')}`); await attendre(); }, vert = ['df912dc6', 'e33799d5', 'd5457b3f', 'e811a2df'];
  while (G.pile.length > 1) k('retour');
  // Une réponse partie avant le dernier changement ne ramène pas l'ancien choix.
  await lire(pieces); G.change = 7; G.recevoir(`cible 1 ${mod} ${ver} 1 0 n=6`); await attendre(); voir('une réponse en retard est écartée', G.c.pieces.length === pieces.length);
  await lire([...pieces, ...vert]); vers('Éclairage'); k('ok');
  voir('les néons verts du jeu sont reconnus', note('Néons') === 'Vert' && note('Néons avant') === 'Vert', String(note('Néons')));
  vers('Néons'); k('ok'); voir('  onze couleurs, et aucune', G.lignes.length === 12 && G.lignes[0].nom === 'Aucun' && new Set(G.lignes.map((x) => x.nom)).size === 12 && G.lignes.slice(1).every((x) => /^[0-9a-f]{6}$/.test(x.pastille)));
  { const n = dits.length; vers('Rouge'); voir('  la pièce toute faite s’en va d’abord', G.page().i > 0 && dits[n]?.startsWith('pieces -df912dc6 +') && dits.slice(n + 1).every((x) => !x.includes('df912dc6')), dits[n]); }
  voir('  le rouge remplace les trois', dits.at(-1) === 'pieces +3ff528df +4b582ef5 +7f011fa7', dits.at(-1));
  k('ok'); await lire([...pieces, '3ff528df', '4b582ef5', '7f011fa7']); vers('Néons avant'); k('ok'); vers('Bleu');
  voir('  l’avant seul change', dits.at(-1) === 'pieces +3ff528df +43ab09b5 +7f011fa7', dits.at(-1)); k('ok');
  voir('  l’ensemble dit qu’il y en a plusieurs', note('Néons') === 'Plusieurs couleurs' && note('Néons arrière') === 'Rouge');
  vers('Néons'); k('ok'); G.viser(1); G.viser(0); voir('  « Aucun » les ôte tous', dits.at(-1) === 'pieces -6ca7e944 -2a18a730 -469fdd01', dits.at(-1)); k('ok', 'retour');
  vers('Performances'); k('ok');
  { const s = (n) => G.c.sur.get(G.d.parNom.get(n)), n = dits.length; vers('Tout au maximum'); k('ok');
    voir('tout au maximum : moteur 4, boîte 3, freins 4', G.d.niveaux[s('engine')] === 4 && G.d.niveaux[s('transmission')] === 3 && note('Moteur').startsWith('Niveau 4') && G.lignes[G.page().i].pose, `${dits.slice(n)} ; ${['Moteur', 'Transmission', 'Turbo et compresseur', 'Admission d’air', 'Freins'].map(note).join(', ')}`);
    k('ok'); voir('  une seconde fois ne change rien', dits.length === n + 1);
    const x = G.choix('Performances').find((x) => x.nom === 'Moteur'), f = x.l.map((p) => G.force(p)).filter(Boolean); voir('  les niveaux se suivent dans la liste', f.every((v, i) => !i || v >= f[i - 1]) && f.length > 4, f.join(' '));
    voir('nitro : aucune au départ', note('Nitro') === 'Aucune'); vers('Nitro'); k('droite'); voir('  elle s’installe', dits.at(-1) === 'pieces +587b20f4' && note('Nitro') === 'Installée'); k('droite'); voir('  et s’enlève', dits.at(-1) === 'pieces -587b20f4'); }
  voir('drift : aucune au départ', note('Configuration drift') === 'Aucune'); vers('Configuration drift'); k('ok');
  k('bas'); voir('  le grand angle ne pose que la crémaillère', dits.at(-1) === 'pieces +831d42b5', dits.at(-1)); k('bas'); voir('  le très grand aussi', dits.at(-1) === 'pieces +ae9699a7'); G.viser(0); voir('  et elle s’enlève', dits.at(-1) === 'pieces -ae9699a7', dits.at(-1)); k('ok');
  k('retour'); vers('Pièces à retirer'); k('ok'); voir('retirer : tout est en place au départ', G.lignes.length === 16 && G.lignes.every((x) => x.note === 'En place'), G.lignes.filter((x) => x.note !== 'En place').map((x) => x.nom).join());
  const capot = pieces.find((p) => G.nomSlot(G.slotDe(p)) === 'bonnet') || '', rends = capot ? 'pieces +' + capot : 'pieces -69b40d18';
  vers('Capot'); k('droite'); voir('  le capot part', dits.includes('pieces +69b40d18') && note('Capot') === 'Retiré'); k('droite'); voir('  et revient, le même', dits.at(-1) === rends && note('Capot') === 'En place', dits.at(-1));
  vers('Vitres'); k('ok'); k('bas'); voir('  les vitres aussi, avec des pièces hors liste', dits.at(-1) === 'pieces +f3877fd2'); k('ok'); voir('  la ligne le dit', note('Vitres') === 'Toutes retirées', note('Vitres')); await lire(pieces);
  { const jantes = pieces.filter((p) => /^(rims|tyres)/.test(G.nomSlot(G.slotDe(p)))); vers('Roues'); k('droite'); await lire([...pieces.filter((p) => !jantes.includes(p)), '7aa9e314']); k('gauche');
    const t = dits.at(-1).split(' '); voir('  les roues reviennent avec leurs jantes et leurs pneus', t[0] === 'tenue' && jantes.length > 1 && t.length === pieces.length + 1 && pieces.every((p) => t.includes(p)), `${jantes.length} pièces, ${t.length - 1} sur ${pieces.length}`); await lire(pieces); }
  const connus = new Set([...G.d.pieces].map((x) => x.toString(16).padStart(8, '0'))), src = readFileSync(join(ui, 'garage.js'), 'utf8'), bloc = src.slice(src.indexOf('const NEONS = ['), src.indexOf('const RETRAITS'));
  voir('  toutes ces pièces sont celles du jeu', [...bloc.matchAll(/'([0-9a-f]{8})'/g)].map((x) => x[1]).filter((x) => !connus.has(x)).join(' ') === '15ceb2aa 52b492a1 d0a6f538 e709e2d2 4c41a65e');
  const moto = G.d.vehicules.find((v) => v.r === 14), c = G.c; G.c = { ...c, v: moto }; voir('  ni sur une moto', !G.choix('Éclairage').some((x) => x.neon) && !G.choix('Performances').some((x) => x.noms) && !G.choix('Pièces à retirer').length); G.c = c;
  k('retour');
  // Le carbone, les phares, les autocollants dont le jeu ne veut pas, la plaque, les véhicules enregistrés.
  vers('Matières et carbone'); k('ok'); vers('Portières'); k('ok'); voir('les portières ont leur carbone', G.lignes.filter((x) => /^Carbone/.test(x.nom)).length >= 2, G.lignes.map((x) => x.nom).join(', ')); k('retour', 'retour');
  { const x = G.choix('Éclairage').find((x) => x.nom === 'Couleur des phares'); voir('la couleur des phares, une pastille par teinte', x?.l.length === 16 && x.l.slice(1).every((p) => G.puce(x, p)), x?.l.map((p) => G.nomPiece(x, p)).join(', ')); }
  vers('Livrées et autocollants'); k('ok'); vers('Autocollant de lunette'); const x0 = G.choix('Livrées et autocollants').find((x) => x.nom === 'Autocollant de lunette');
  if (x0?.l.length > 4) {
    k('droite'); const n = dits.length, [a, b] = [x0.l[1], x0.l[2]]; voir('un autocollant refusé : le suivant arrive seul', dits.at(-1) === 'pieces +' + a, dits.at(-1));
    G.recevoir('refus ' + a); voir('  et il quitte la liste', dits.length === n + 1 && dits.at(-1) === 'pieces +' + b && !G.choix('Livrées et autocollants').find((x) => x.nom === 'Autocollant de lunette').l.includes(a), dits.at(-1));
    k('ok'); G.viser(3); const vise = dits.at(-1).slice(8); G.recevoir('refus ' + vise); voir('  dans la liste ouverte aussi', !G.lignes.some((x, i) => G.page().x.l[i] === vise) && dits.at(-1) !== 'pieces +' + vise && G.page().x.l[G.page().i] === dits.at(-1).slice(8), dits.at(-1)); k('ok');
  } else voir('cette voiture a des autocollants de lunette', false);
  k('retour');
  G.recevoir(`cible 1 ${mod} ${ver} 1 0 ${pieces.join(' ')} p=AB1__23C`); await attendre();
  vers('Plaque'); k('ok'); voir('la plaque se lit', note('Texte de la plaque') === 'AB1  23C', note('Texte de la plaque')); vers('Texte de la plaque'); k('ok'); voir('  sa page prend le clavier', dits.at(-1) === 'saisie 1' && G.page().saisie.t.length === 8);
  for (let i = 0; i < 8; i++) k('efface'); for (const c of 'VICE_6') k('car.' + c); voir('  on écrit au clavier', G.page().saisie.t.join('') === 'VICE 6'); k('bas'); voir('  ou à la croix', G.page().saisie.t.join('') === 'VICE 6A', G.page().saisie.t.join('')); k('ok');
  voir('  et elle est posée', dits.slice(-2).join() === 'saisie 0,plaque VICE_6A' && note('Texte de la plaque') === 'VICE 6A', dits.slice(-2).join()); k('retour');
  G.lireGardes('{}'); vers('Enregistrer ce véhicule'); k('ok'); k('ok'); const g = JSON.parse(gardes.at(-1)).vehicules; voir('un véhicule s’enregistre, chacun son nom', g.length === 2 && g[0].n !== g[1].n && g[0].q === 'VICE 6A' && g[0].p.length === pieces.length && g[0].m === mod, g.map((x) => x.n).join(', '));
  k('apres', 'apres'); while (G.pile.length > 1) k('retour'); G.viser(0); voir('  Mes véhicules est en tête', G.lignes[0].nom === 'Mes véhicules' && G.lignes[0].note === '2'); k('ok', 'ok'); G.dernier = 0; k('ok');
  voir('  il revient avec ses pièces et sa plaque', dits.at(-1) === `creer ${mod} ${ver} x ${g[0].p.join(' ')} p=VICE_6A`, dits.at(-1).slice(-40));
  G.suivant = false; vers('Renommer'); k('ok'); for (let i = 0; i < 16; i++) k('efface'); for (const c of 'MA_COMET') k('car.' + c); k('ok'); voir('  il se renomme', JSON.parse(gardes.at(-1)).vehicules[0].n === 'Ma comet' && G.page().titre === 'Ma comet', G.page().titre);
  vers('Supprimer'); k('ok', 'bas', 'ok'); voir('  et se supprime', JSON.parse(gardes.at(-1)).vehicules.length === 1 && G.page().titre === 'Mes véhicules', G.page().titre);
  while (G.pile.length > 1) k('retour'); k('apres');
}
{ const v = pieces; G.poser(1, true); G.dessiner(); G.viser(3); k('ok'); G.suivant = true; G.recevoir(`cible 1 ${mod} ${ver} 1 0 ${v.join(' ')}`); await attendre(); G.venu = true; }
G.recevoir('cree place'); voir('faute de place, le menu le dit', annonces.at(-1).includes('place'));
voir('un seul « Personnaliser », dans son onglet', G.onglet === 2 && G.piles.flat().filter((p) => p.titre === 'Personnaliser').length === 1);
while (G.pile.length > 1) k('retour');
k('retour'); voir('  Retour ramène à la voiture choisie dans les véhicules', G.onglet === 1 && decor.S.menu && G.pile.length > 1);
const tour = () => { const l = [G.onglet]; for (let i = 0; i < 3; i++) { k('droite'); l.push(G.onglet); } return l.join(); };
decor.S.manette = false; voir('au clavier, droite change d’onglet', tour() === '1,2,0,1');
k('gauche'); voir('  et gauche revient', G.onglet === 0); k('apres'); voir('  Tab aussi', G.onglet === 1);
{ const p = G.pile; G.piles[1] = G.pile = [{ i: 0, ...G.rayons() }]; G.dessiner(); G.viser(0); k('bas10'); voir('  Page avance de dix lignes', G.onglet === 1 && G.page().i === 10); decor.S.manette = true; k('gauche'); voir('  à la manette, gauche recule de dix', G.onglet === 1 && G.page().i === 0); decor.S.manette = false; }
k('retour', 'retour', 'retour', 'retour', 'retour', 'retour', 'retour', 'retour'); voir('Retour finit par fermer le menu', decor.S.menu === false);

// ---- les photos
if (existsSync(join(ui, 'garage'))) {
  const la = new Set(readdirSync(join(ui, 'garage')).map((f) => f.replace('.webp', ''))), manque = tous.filter((x) => !la.has(x.id));
  voir('presque toutes les variantes ont leur photo', manque.length < tous.length * 0.02, `${tous.length - manque.length} sur ${tous.length}`);
  voir('  et chaque modèle au moins une', modeles.every((m) => m.l.some((x) => la.has(x.id))), modeles.filter((m) => !m.l.some((x) => la.has(x.id))).map((m) => m.k).slice(0, 12).join(' '));
}
console.log(rates ? `${rates} RATE` : 'tout va bien');
process.exit(rates ? 1 : 0);
