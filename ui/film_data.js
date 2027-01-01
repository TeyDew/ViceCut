// Le film ouvert sur la table de montage. Chaque changement va aussitôt dans localStorage, puis dans son fichier (projects.js).
// Un film est une suite de morceaux de prises, bout à bout : { id, prise, de, a } (de et a : secondes dans la prise), avec `monde` si
// l'heure ou la météo ont été changées (world.js), `vitesse` s'il est ralenti ou accéléré (speed.js), et par-dessus, des effets (effects.js) et des
// caméras (cameras.js), des lumières (lights.js) et des VFX (vfx.js) ; `couches` : les pistes ajoutées à ses clips (tracks.js) ; `feux` : les phares et les néons réglés, dans le film ou dans un morceau (headlights.js) ; `sons` et `voix` : les musiques et le volume des clips (music.js) ; `appui` : de combien les traces de pneus sont appuyées, de 0 (celles du jeu) à 100.
/** Avant la 1.29, 1 % éclairait déjà beaucoup trop : les intensités d'avant deviennent celles qui donnent la même lumière. */
const dosageAncien = (f) => ({ ...f, dosage: 2, ...(f.dosage || !f.lumieres ? {} : { lumieres: f.lumieres.map((c) => ({ ...c, points: c.points.map((p) => (p.force > 0 && p.force < 30 ? { ...p, force: Math.round((3 + p.force * 0.07) / 0.17) } : p)) })) }) });
/** Jusqu'au 31/12/2026, les traces de pneus étaient renforcées sans qu'on le demande (`traces: 60`) : elles redeviennent celles du jeu. Une force choisie donne
 * la même noirceur ou un peu moins, jusqu'au nouveau maximum. */
const tracesAnciennes = ({ traces, ...f }) => ({ ...f, appui: f.appui ?? (traces == null || traces === 60 ? 0 : Math.min(100, 5 * Math.round(150 * (traces / 100) ** 2))) });
/** Avant la 1.24, un flash était un éclair posé sur une image : il reste allumé tout le long du plan de sa caméra, à la même force. */
const filmAncien = (f) => dosageAncien({ ...tracesAnciennes(f), ...(f.cameras ? { cameras: f.cameras.map(({ eclairs, ...c }) => { const l = (eclairs || []).filter((x) => x.t > -0.05 && x.t < c.d); return l.length && c.flash == null ? { ...c, flash: Math.max(...l.map((x) => x.force)) } : c; }) } : {}) });
const FILM = Object.assign({ nom: 'Film sans titre', morceaux: [], reperes: [], effets: [], cameras: [], lumieres: [], vfx: [], couches: [], feux: [], sons: [], voix: 100, format: '16:9', ips: '60', t: 0, modifie: 0, dosage: 2, appui: 0 }, (() => {
  try { return filmAncien(JSON.parse(localStorage.getItem('film')) || {}); } catch { return {}; }
})());
/** Les formats du film, proposés au projet et à l'export : les ultrawide des moniteurs (21:9, 32:9) gardent la hauteur à l'export, le cinéma (2,39:1) la largeur du 16:9. */
const FORMATS = ['16:9', '21:9', '32:9', '2,39:1', '4:3', '9:16'];
const passe = [], futur = [];  // pour annuler et rétablir
const photoFilm = () => JSON.stringify({ morceaux: FILM.morceaux, reperes: FILM.reperes, effets: FILM.effets, cameras: FILM.cameras, lumieres: FILM.lumieres, vfx: FILM.vfx, couches: FILM.couches, feux: FILM.feux, appui: FILM.appui, sons: FILM.sons, voix: FILM.voix });
const garderFilm = () => { FILM.modifie = Date.now(); localStorage.setItem('film', JSON.stringify(FILM)); Projets.prevoir(); };
/** Modifie le film ; la version d'avant reste à portée d'« Annuler ». */
function modifier(f) {
  passe.push(photoFilm()); futur.length = 0;
  if (passe.length > 60) passe.shift();
  f(); garderFilm();
}
function reprendreFilm(de, vers) {
  if (!de.length) return false;
  vers.push(photoFilm());
  Object.assign(FILM, JSON.parse(de.pop())); garderFilm();
  return true;
}

const ips = () => +FILM.ips;
/** Une image du film, en secondes : le plus court que l'on puisse poser ou couper. SOUSIMAGE : en dessous, deux instants sont le même. */
const image = () => 1 / ips(), sousImage = () => 0.6 / ips();
const duree = () => FILM.morceaux.reduce((s, m) => s + Vitesse.duree(m), 0);
/** Les morceaux avec leur place dans le film. */
function places() {
  let t = 0;
  return FILM.morceaux.map((m) => { const debut = t; t += Vitesse.duree(m); return { ...m, debut, fin: t }; });
}
/** De combien tout commence et finit en avance, comme dans le jeu (BORD, core/cameras.h). */
const BORD = 0.002;
/** La fin d'une caméra, d'une lumière ou d'un effet. Un vide de quelques millisecondes avant la suite n'est jamais voulu : à 144 images par seconde,
    une image y tombait et montrait la vue de l'enregistrement entre deux caméras. Il se ferme sur la caméra, le morceau ou le pareil suivant. */
function raccord(c, pareils = []) {
  const fin = c.t + c.d, suite = [...places().map((m) => m.fin), ...FILM.cameras.map((x) => x.t), ...pareils.map((x) => x.t)].filter((t) => t > fin && t - fin < 0.034);
  return suite.length ? Math.min(...suite) : fin;
}
const morceauA = (t) => { const l = places(); return l.find((m) => t < m.fin - 1e-6) || l.at(-1); };
const prise = (nom) => PRISES.find((p) => p.nom === nom);
let numero = 0;
const nouveau = (lettre) => lettre + Date.now().toString(36) + (numero++).toString(36);
if (!FILM.id) FILM.id = nouveau('p');
/** Le rang du morceau qui commence à l'instant T, en coupant celui qui est dessous. À moins d'une image d'un bord, ce bord suffit. */
function fendre(t) {
  const l = places();
  for (const [i, m] of l.entries()) {
    if (t <= m.debut + sousImage()) return i;
    if (t >= m.fin - sousImage()) continue;
    const x = FILM.morceaux[i], s = Vitesse.instant(m, t);
    FILM.morceaux.splice(i, 1, { ...x, a: s }, { ...x, id: nouveau('m'), de: s });
    return i + 1;
  }
  return l.length;
}

const PISTES = [
  { id: 'clips', nom: 'Clips', ic: 'clips', get h() { return Temps.haut(60); } },
  { id: 'sons', nom: 'Musique', ic: 'musique', get h() { return Musique.hauteur(); } },
  { id: 'couches', nom: 'Pistes ajoutées', ic: 'personne', get h() { return Pistes.hauteur(); } },
  { id: 'plans', nom: 'Caméras', ic: 'camera', get h() { return Temps.haut(42); } },
  { id: 'lumieres', nom: 'Lumières', ic: 'lumiere', get h() { return Lumieres.hauteur(); } },
  { id: 'vfx', nom: 'VFX', ic: 'etincelle', get h() { return Vfx.hauteur(); } },
  { id: 'effets', nom: 'Effets', ic: 'effets', get h() { return Effets.hauteur(); } },
];
