// Les caméras du film : posées sur leur piste, réglées comme dans le mode photo, vues et déplacées dans l'image depuis la vue libre.
// Une caméra : { id, nom, type, t, d, prise, sujet, sujetNom, suivi, lisse, tremble, tourne, flou, diaph, nette, doux, points } (t et d : secondes
// du film ; sujet : le rang de l'entrée de « Dans le film » de cette prise, ou null : ce à quoi elle est accrochée, ou, pour le genre r, ce qu'elle regarde ;
// vise, viseNom : ce qu'elle regarde d'autre ; centre : l'endroit autour duquel elle tourne, sans sujet). Un point garde la vue telle qu'elle était dans le monde
// quand on l'a posée : { t, tc, ta, p, r, champ, map, courbe } (courbe : voir curve.js). t : où il est dans le plan ; tc et ta : l'instant du plan et celui de la prise où on l'a
// posé ; regard : dès ce point, { n, nom, d } : elle se tourne vers quelqu'un d'autre en D secondes (n : null, droit devant) ; cadre : qui elle regardait déjà ainsi quand on l'a
// posé, dont le jeu déduit sa place par rapport au sujet (core/cameras.h).
const TYPES_CAMERA = {
  l: { nom: 'Libre', ic: 'camera', dit: 'Reste où tu la poses', aide: 'Elle reste où tu la poses. Ajoute-lui des points pour la faire voyager.' },
  f: { nom: 'Fixée', ic: 'voiture', dit: 'Accrochée à un véhicule ou à quelqu’un', aide: 'Elle bouge avec son sujet, comme vissée dessus.', lisse: 0, sujet: 'vehicule' },
  p: { nom: 'Poursuite', ic: 'suivre', dit: 'Suit son sujet en souplesse', aide: 'Elle garde sa distance et tourne avec son sujet, sans secousses.', lisse: 0.6, sujet: 'vehicule' },
  r: { nom: 'Regard', ic: 'oeil', dit: 'Ne bouge pas, mais le suit des yeux', aide: 'Elle reste sur place et se tourne vers son sujet.', lisse: 0.15, sujet: 'personne' },
  o: { nom: 'Orbite', ic: 'tourner', dit: 'Tourne autour de son sujet', aide: 'Elle tourne autour de son sujet, ou d’un endroit fixe si tu l’en détaches.', lisse: 0.1, tourne: 0.35, sujet: 'personne' },
};
const DIAPHRAGMES = [0.5, 0.7, 1, 1.4, 2, 2.8, 4, 5.6, 8, 11, 16, 22];
const DEG = 180 / Math.PI;
/** Droite, avant et haut d'une vue, comme le jeu les compte. */
function reperes([x, y, z]) {
  const cx = Math.cos(x), sx = Math.sin(x), cy = Math.cos(y), sy = Math.sin(y), cz = Math.cos(z), sz = Math.sin(z);
  return [[cz * cy - sz * sx * sy, sz * cy + cz * sx * sy, -cx * sy], [-sz * cx, cz * cx, sx], [cz * sy + sz * sx * cy, sz * sy - cz * sx * cy, cx * cy]];
}
const plus = (p, v, k) => [p[0] + v[0] * k, p[1] + v[1] * k, p[2] + v[2] * k];
const ecart = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
/** Vers où regarder depuis P pour voir T au milieu. */
const viserVers = (p, t) => [Math.atan2(t[2] - p[2], Math.hypot(t[0] - p[0], t[1] - p[1])), Math.atan2(p[0] - t[0], t[1] - p[1])];

const Cameras = {
  libre: false,      // on se promène, sans toucher aux caméras
  pilote: null,      // la caméra que l'on déplace en se promenant
  reprise: null,     // elle est à reprendre dès que le jeu montre son image (après un déplacement de la tête de lecture)
  guide: false,      // le guide de mise au point du jeu
  vue: null, film: null, vueA: 0, ordreA: 0,   // d'où l'on voit, ce que montrerait le film, et quand le jeu l'a dit
  envoyes: [], trajets: new Map(),
  cibles: [],        // ce qui se clique dans l'image

  choisie: () => FILM.cameras.find((c) => c.id === S.camera),
  de: (id) => FILM.cameras.find((c) => c.id === id),
  dedans: (c, t = S.t) => t >= c.t - 1e-6 && (t < c.t + c.d - 1e-6 || c.t + c.d >= duree() - 0.01),
  /** Celle que montre le film à la tête de lecture. */
  antenne() { return FILM.cameras.find((c) => this.dedans(c)); },
  /** Cachées tant qu'on ne les demande pas ; le choix est gardé d'une partie à l'autre. */
  voit() { return S.voirCameras ?? globalThis.localStorage?.getItem('voir-cameras') === '1'; },
  instant(t) { const m = morceauA(t); return m ? Vitesse.prise(m, t - m.debut) : 0; },

  // ---------------------------------------------------------------- ce que le jeu doit savoir
  /** Les morceaux qui s'enchaînent sans saut à partir de celui-ci : { l, fin, a }, a donnant l'instant de la prise d'un instant du film. */
  suite(m) {
    const l = places(), suite = [];
    for (let i = m ? l.findIndex((x) => x.id === m.id) : -1; i >= 0 && i < l.length; i++) {
      suite.push(l[i]);
      if (l[i + 1]?.prise !== m.prise || Math.abs(l[i + 1].de - l[i].a) > 0.01) break;
    }
    return suite.length ? { l: suite, fin: suite.at(-1).fin, a: (t) => { const q = suite.find((x) => t < x.fin) || suite.at(-1); return Vitesse.prise(q, t - q.debut); } } : null;
  },
  ordre(m) {
    this.envoyes = [];
    const s = this.suite(m);
    if (!s) return '';
    const { l: suite, fin, a } = s, n = (v, c = 3) => +v.toFixed(c), D = duree();
    const plans = FILM.cameras.filter((c) => c.t < fin - 1e-6 && c.t + c.d > m.debut + 1e-6 && c.points.length).map((c) => {
      const bout = raccord(c), la = c.prise === m.prise, sujet = la ? c.sujet ?? -1 : -1, vise = la && 'fpo'.includes(c.type) ? c.vise ?? -1 : -1, des = la && c.points.some((p) => p.regard?.n != null);
      this.envoyes.push(c.id);
      // La dernière image du film reste à l'écran : la caméra qui va jusqu'au bout aussi.
      return [c.type, n(c.t), n(bout + (bout >= D - 0.01 ? 1 : 0)), n(a(c.t)), n(a(bout)), sujet, c.suivi || 0, n(c.lisse || 0), n(c.tremble || 0), n(c.tourne || 0, 4), +!!c.flou, +!!(c.nette && (sujet >= 0 || vise >= 0 || des || c.centre)), +!!c.doux, c.diaph].join(',')
        + [...c.points].sort((p, q) => p.t - q.t).map((p) => `/${[n(p.t, 4), n(p.tc, 4), n(p.ta, 4), n(a(c.t + p.t), 4), ...p.p.map((v) => n(v, 4)), ...p.r.map((v) => n(v, 5)), n(p.champ), n(p.map)].join()}${Courbe.ordre(p)}${la && p.cadre != null && this.dirige(c, p.t)?.n === p.cadre ? '/k' : ''}${p.regard && (la || p.regard.n == null) ? `/r${p.regard.n ?? -1},${n(p.regard.d)}` : ''}`).join('')
        + (c.secousses || []).map((x) => `/s${n(x.t, 4)},${n(x.d)},${n(x.force)}`).join('') + (c.flash > 0 ? `/f${n(c.flash)}` : '') + (vise >= 0 ? `/v${vise}` : '') + (c.type === 'o' && c.centre ? `/c${c.centre.map((v) => n(v, 4))}` : '');
    });
    return `${n(m.debut, 4)} ${n(m.de, 4)} ${n(suite.at(-1).a)} ${plans.join(';')}`.trim();
  },
  regler() { Lecture.regler(); },

  // ---------------------------------------------------------------- ce que dit le jeu
  recevoir(dit) {
    const [m, x] = dit.split(' t');
    this.vueX = x == null ? null : +x;
    const v = m.split(' ').map(Number), lire = (i) => ({ plan: v[i], p: v.slice(i + 1, i + 4), r: v.slice(i + 4, i + 7), champ: v[i + 7], map: v[i + 8] });
    const i = v.length >= 18 ? 9 : 0, s = v.length === i + 15;  // l'œil, puis le film s'il montre autre chose, puis ce qu'il regarde et ce à quoi il est accroché
    this.vue = lire(0); this.film = { ...lire(i), sujet: s ? v.slice(i + 9, i + 12) : null, autour: s ? v.slice(i + 12) : null };
    this.vueA = performance.now();
    const ou = $('#s-ou'); if (ou) ou.textContent = this.ou();
    if (this.reprise) this.reprendre();
    else if (this.libre && this.vue.plan !== -3 && this.vueA - this.ordreA > 700) this.quitter();
    if (this.natif) Lecture.nommer();
    this.noter(); this.tracer();
  },
  /** Les noms que le jeu écrit dans son image : « <clé>,<x>,<y>,<large>,<haut>;… », en dix-millièmes. */
  etiquettes: [],
  /** Pour chaque caméra qui tourne : où était son centre à l'instant où l'on a posé chacun de ses points. */
  ancres: new Map(),
  recevoirAncres(m) { this.ancres.clear(); for (const x of m.split(';').filter(Boolean)) { const [k, l] = x.split('!'); this.ancres.set(this.envoyes[+k], l.split('/').map((q) => q.split(',').map(Number))); } },
  recevoirCibles(m) { this.etiquettes = m.split(';').filter(Boolean).map((x) => x.split(',').map(Number)); this.tracer(); },
  /** La taille d'une forme dans le monde, comme dans le jeu (overlay.h, echelle) : la sienne, très loin juste assez pour la voir, tout près pas assez pour boucher l'image. */
  echelle(loin) { const x = loin * Math.tan((this.vue?.champ || 50) / 2 / DEG) * 0.10621; return Math.min(3.4 * x, Math.max(1, x)); },
  /** Ce que le jeu doit écrire à côté des caméras, des lumières et de ce qui est choisi dans la scène. */
  noms() {
    const H = $('#image')?.clientHeight || 900, c = this.choisie(), l = Lumieres.choisie(), f = Vfx.choisie(), s = Scene.choisie(), un = (id, liste) => liste.find((q) => q.id === id)?.nom || '';
    const t = [['c-1', 'Caméra du clip'], ...this.envoyes.map((id, i) => [`c${i}`, un(id, FILM.cameras)]), ...Lumieres.envoyees.map((id, i) => [`l${i}`, un(id, FILM.lumieres)]), ...Vfx.envoyees.map((id, i) => [`a${i}`, un(id, FILM.vfx)]), ...(s ? [['s', s.nom]] : [])];
    return `${H} ${c ? this.rang(c) : -1} ${l ? Lumieres.rang(l) : -1} ${f ? Vfx.rang(f) : -1} ${t.filter((x) => x[1]).map(([k, n]) => `${k}=${encodeURIComponent(Langue.dire(n))}`).join(' ')}`;
  },
  recevoirTrajets(m) {
    this.trajets.clear();
    for (const x of m.split(';')) {
      const [k, ligne, points] = x.split('!'), lire = (s) => (s ? s.split('/').map((q) => q.split(',').map(Number)) : []);
      this.trajets.set(+k < 0 ? 'clip' : this.envoyes[+k], { ligne: lire(ligne), points: lire(points) });
    }
    this.tracer();
  },
  /** L'instant de la prise que montre l'image. La tête de lecture peut en être à quelques images près (juste après une pause, ou quand le jeu rame) : un point
   *  accroché à une voiture et daté d'ailleurs glissait vers une place qu'elle n'a qu'à un autre moment. */
  montre() { const t = this.instant(S.t), x = this.vueX; return x != null && !Lecture.joue && Math.abs(x - t) < 0.6 * Math.max(1, Lecture.vite()) ? x : t; },
  /** Le clip s'est fermé ou un autre s'ouvre : la vue libre s'arrête. */
  oublier() { this.vueX = null; this.vue = this.film = null; this.trajets.clear(); Lumieres.oublier(); Vfx.oublier(); this.quitter(); this.tracer(); },
  /** D'où l'on voit, une fois que le jeu est bien à la tête de lecture. */
  async pose() {
    for (let i = 0; i < 40; i++) {
      if (Lecture.jeu?.prete && this.vue && !Lecture.attendu && (this.vueX == null || Math.abs(this.vueX - this.instant(S.t)) < 0.01 * Math.max(1, Lecture.vite())) && (this.vue.plan === -3 || this.vueA > Lecture.envoi + 150)) return this.vue;
      await new Promise((r) => setTimeout(r, 50));
    }
    return Lecture.jeu?.prete ? this.vue : null;
  },

  /** Le clip sous la tête de lecture, ouvert s'il ne l'était pas. Dit si la scène est là. */
  async pret() {
    if (Lecture.jeu?.prete) return true;
    if (!morceauA(S.t)) { annoncer(FILM.morceaux.length ? 'Place d’abord la tête de lecture sur un clip.' : 'Pose d’abord un clip dans le film.'); return false; }
    if (!Lecture.demandee) Lecture.suivre();
    const q = Lecture.demandee;
    if (q) annoncer('Le clip s’ouvre, un instant.');
    for (let i = 0; q && i < 300 && Lecture.demandee === q; i++) {
      if (Lecture.jeu?.prete) return true;
      await new Promise((r) => setTimeout(r, 100));
    }
    return false;
  },

  demande: null,     // la vue demandée pendant que le clip s'ouvre ; tout autre choix l'annule
  demander(f) { const q = this.demande = {}; return this.pret().then((la) => { if (this.demande === q) { this.demande = null; if (la) f(); } }); },

  // ---------------------------------------------------------------- la vue libre
  dire(o) { this.ordreA = performance.now(); Lecture.dire(o); },
  entrer() {
    if (this.libre) return true;
    this.garde = null;
    if (!Lecture.jeu?.prete) { annoncer(FILM.morceaux.length ? 'Le clip s’ouvre encore : attends qu’il soit prêt.' : 'Pose d’abord un clip dans le film.'); return false; }
    if (Lecture.joue) Lecture.lire();
    this.libre = true; this.dire('libre 1 neuve'); this.regler(); this.maj();  // droite, sans zoom ni flou, d'où que l'on parte
    return true;
  },
  garde: null,       // d'où l'on regardait quand le même clip se rouvre (une piste ajoutée, cachée ou retirée)
  retenir() { if (!this.libre) return; const v = this.vue; this.garde = this.libre && !this.pilote && v?.plan === -3 ? { ...v } : null; },
  retrouver() {
    const v = this.garde; this.garde = null;
    if (!v || this.libre || S.nue || S.rendu || !Lecture.jeu?.prete) return;
    this.libre = true; this.dire(`libre 1 ${[...v.p, ...v.r, v.champ].map((x) => +x.toFixed(5)).join(' ')}`); this.regler(); this.maj();
  },
  /** L'image du film revient. */
  sortir() {
    this.demande = this.garde = null;
    if (this.pilote) this.noter(true);
    this.dire('piloter'); this.dire('libre 0');
    this.quitter(); this.regler();
  },
  quitter() {
    if (!this.libre && !this.pilote) return;
    this.libre = false; this.pilote = this.reprise = null; this.touche = false; this.finirGeste(); this.touches.clear();
    this.maj();
  },
  /** Se mettre à la place d'une caméra : elle suit ce que l'on fait. */
  piloter(id = S.camera) {
    const c = this.de(id);
    if (!c) return;
    if (Lecture.joue) Lecture.lire();
    if (this.libre) this.dire('libre 0');
    this.choisir(id);
    this.libre = true; this.pilote = this.reprise = id; this.touche = false;
    if (!this.dedans(c)) Temps.aller(this.pres(c));
    this.dire('piloter'); this.maj();
  },
  reprendre() {
    const i = this.envoyes.indexOf(this.reprise);
    if (this.vueA - this.ordreA < 60 || Lecture.attendu || i < 0 || this.vue.plan !== i) return;
    this.reprise = null; this.touche = this.deplacee = false;
    const c = this.de(this.pilote);
    this.depart = c?.points.length === 1 ? { id: c.id, p: { ...c.points[0] } } : null;  // sa place avant ce déplacement (ajouterPoint)
    this.dire('libre 1'); this.dire(`piloter ${i}`);
  },
  /** La tête de lecture a bougé, ou le film a changé : la caméra pilotée est reprise là où elle est maintenant. */
  suivre() {
    const c = this.de(this.pilote);
    if (!this.pilote) return;
    if (!c || !this.dedans(c)) return this.sortir();
    this.finirGeste();
    if (!this.reprise) { this.dire('piloter'); this.dire('libre 0'); }
    this.reprise = c.id; this.ordreA = performance.now();
  },
  /** L'instant du plan le plus proche de la tête de lecture. */
  pres: (c) => Math.min(c.t + c.d - 1 / ips(), Math.max(c.t, S.t)),

  touches: new Set(), rapide: false,
  vite() { return S.volVite || 5; },
  /** Vingt-cinq fois par seconde : les touches tenues et la manette. */
  voler() {
    if (!this.libre || this.reprise || !S.editeur || S.menu) return;
    const v = [0, 0, 0];
    for (const c of this.touches) VOL[c].forEach((x, i) => (v[i] += x));
    let rapide = this.rapide, tx = 0, ty = 0;
    const mort = (x) => (Math.abs(x) < 0.14 ? 0 : (x - Math.sign(x) * 0.14) / 0.86);
    for (const p of navigator.getGamepads?.() || []) if (p?.mapping === 'standard') {
      const [a, b, c, d] = p.axes.map(mort);
      v[0] -= b; v[1] += a; v[2] += (p.buttons[7]?.value || 0) - (p.buttons[6]?.value || 0);
      tx += c * Math.abs(c); ty += d * Math.abs(d); rapide ||= p.buttons[10]?.pressed;
    }
    if (tx || ty) { this.bouge(); this.dire(`tourner ${(tx * 0.06).toFixed(4)} ${(ty * 0.06).toFixed(4)}`); }
    const va = v.some((x) => Math.abs(x) > 0.01);
    if (va) this.bouge();
    if (va || this.volait) this.dire(`voler ${v.map((x) => Math.max(-1, Math.min(1, x)).toFixed(2)).join(' ')} ${(this.vite() * (rapide ? 4 : 1)).toFixed(2)}`);
    this.volait = va;
  },
  /** L'utilisateur vient de bouger la vue. */
  bouge(zoom) { this.touche = !!this.pilote; if (!zoom) this.deplacee = true; this.bougeA = performance.now(); },
  changerVite(k) { S.volVite = Math.min(120, Math.max(0.3, this.vite() * k)); majVue(); garder(); },
  /** La vue libre s'écrit dans la caméra pilotée, dix fois par seconde tant qu'elle bouge, puis une dernière fois. */
  noter(tout) {
    const c = this.de(this.pilote), v = this.vue;
    if (!this.touche || !c || !v || v.plan !== -3 || this.reprise || Lecture.joue) return;
    const cle = [...v.p, ...v.r, v.champ].join(), ici = performance.now(), calme = ici - this.bougeA > 350 && cle === this.vueCle;
    this.vueCle = cle;
    if (cle !== this.noteCle && (tout || calme || ici - (this.noteA || 0) > 90)) { this.noteCle = cle; this.noteA = ici; this.ecrire(c, v); }
    if (calme) { this.touche = false; this.finirGeste(); }
  },

  // ---------------------------------------------------------------- les points
  /** Les rangs des points qui sont dans le plan. Une coupe peut en laisser dehors : ils ne servent plus qu'au mouvement. */
  vus(c) { const l = c.points.flatMap((p, i) => (p.t >= -1e-3 && p.t <= c.d + 1e-3 ? [i] : [])); return l.length ? l : c.points.map((_, i) => i); },
  /** Le point de la tête de lecture : le plus proche. */
  rang(c, t = S.t) { const loin = (i) => Math.abs(c.t + c.points[i].t - t); return this.vus(c).reduce((a, i) => (loin(i) < loin(a) ? i : a)); },
  sur: (c, p) => c.points.length < 2 || Math.abs(c.t + p.t - S.t) < 0.15,
  /** Un geste ne fait qu'une étape d'« Annuler ». */
  commencerGeste() { if (this.geste) return; this.geste = true; passe.push(photoFilm()); if (passe.length > 60) passe.shift(); futur.length = 0; majAnnuler(); },
  finirGeste() { if (!this.geste) return; this.geste = false; garderFilm(); Temps.dessiner(); majFiche(); },
  capture(c, v) {
    const n = (x, k) => +x.toFixed(k), x = this.montre(), m = morceauA(S.t), t = m && x >= m.de && x <= m.a ? Vitesse.place(m, x) : S.t;
    return { cadre: this.dirige(c, S.t - c.t)?.n ?? null, tc: n(t - c.t, 4), ta: n(x, 4), p: v.p.map((x) => n(x, 4)), r: v.r.map((x) => n(x, 5)), champ: n(v.champ, 2) };
  },
  /** Là où elle ne bouge pas par rapport à son sujet, U secondes après son début (avant le premier point, après le dernier, entre deux points à la même place) : la
   *  place de ce point-là. Un point ajouté ici pour zoomer la reprend telle quelle, et elle reste vissée. Null si elle est en chemin. */
  repos(c, u) {
    const l = c.points, meme = (a, b) => ['tc', 'ta', 'cadre'].every((k) => a[k] === b[k]) && a.p.join() === b.p.join() && a.r.join() === b.r.join();
    if (!l.length || l.some((p) => p.regard)) return null;
    const i = l.findLastIndex((p) => p.t <= u + 1e-4), bout = i < 0 || i === l.length - 1, p = l[Math.max(0, i)];
    if (!bout && !meme(p, l[i + 1])) return null;
    return { cadre: p.cadre ?? null, tc: p.tc, ta: p.ta, p: [...p.p], r: [...p.r], ...(bout ? { champ: p.champ, map: p.map } : {}) };
  },
  /** Le point choisi revient à la place du précédent : il ne reste entre eux que le zoom et la mise au point. */
  memePlace() {
    const c = this.choisie(), i = c ? this.rang(c) : 0;
    if (i < 1) return;
    if (this.pilote) this.sortir();
    this.changer((q) => { const { cadre, tc, ta, p, r } = q.points[i - 1]; Object.assign(q.points[i], { cadre, tc, ta, p: [...p], r: [...r] }); });
    annoncer('Ces deux points sont à la même place : seul le zoom change entre eux.', 'bien');
  },
  /** Met la caméra à cette vue, à l'instant de la tête de lecture. Une caméra à plusieurs points y gagne un point s'il n'y en a pas déjà un. */
  ecrire(c, v) {
    this.commencerGeste();
    const p = c.points[this.rang(c)], zoom = this.pilote === c.id && !this.deplacee;  // la molette seule : elle n'a pas changé de place
    if (this.sur(c, p)) Object.assign(p, zoom ? { champ: +v.champ.toFixed(2) } : this.capture(c, v));
    else { c.points.push({ t: +(S.t - c.t).toFixed(4), map: v.map ?? p.map, ...this.capture(c, v), ...(zoom && this.repos(c, S.t - c.t)), ...(zoom ? { champ: +v.champ.toFixed(2) } : {}), ...Courbe.heriter(c, S.t - c.t) }); c.points.sort((a, b) => a.t - b.t); }
    garderFilm(); this.regler();
  },
  async mettreIci() {
    const c = this.choisie(), v = c && await this.pose();
    if (!v) return;
    if (!this.dedans(c) && c.points.length > 1) return annoncer('Place la tête de lecture dans le plan de cette caméra.');
    this.ecrire(c, v); this.finirGeste(); this.maj();
    annoncer(c.points.length > 1 ? `${c.nom} passe ici.` : `${c.nom} est ici.`, 'bien');
  },
  async ajouterPoint() {
    const c = this.choisie();
    if (!c) return annoncer('Choisis d’abord une caméra.');
    if (Lecture.joue) Lecture.lire();
    if (!this.dedans(c)) return annoncer('Place la tête de lecture dans le plan de cette caméra : le point se pose là.');
    const v = await this.pose();
    if (!v) return;
    const pres = c.points.find((p) => Math.abs(c.t + p.t - S.t) < sousImage()), q = { t: +(S.t - c.t).toFixed(4), map: v.map, ...this.capture(c, v), ...(!this.libre || (this.pilote === c.id && !this.deplacee) ? this.repos(c, S.t - c.t) : {}) };
    this.commencerGeste();
    // On a déplacé une caméra immobile, puis demandé un point : elle part d'où elle était et arrive ici.
    if (!pres && this.pilote === c.id && this.depart?.id === c.id && c.points.length === 1) c.points[0] = { ...this.depart.p };
    this.depart = null;
    if (pres) Object.assign(pres, q, { map: pres.map }); else c.points.push(Object.assign(q, Courbe.heriter(c, q.t)));
    c.points.sort((a, b) => a.t - b.t); this.finirGeste(); this.regler(); this.maj();
    annoncer(pres ? 'Le point qui était là a été déplacé.' : c.points.length === 2 ? 'Deuxième point posé : la caméra va de l’un à l’autre.' : `Point ${this.vus(c).indexOf(c.points.indexOf(q)) + 1} posé.`, 'bien');
  },
  retirerPoint(i) {
    const c = this.choisie();
    if (!c || c.points.length < 2) return false;
    modifier(() => c.points.splice(i ?? this.rang(c), 1));
    majAnnuler(); this.regler(); this.maj(); Temps.dessiner(); this.suivre();
    return true;
  },
  /** Aller sur un point : ce que l'on règle est ce que l'on voit. */
  allerPoint(c, i) { const p = c.points[i]; if (p) Temps.aller(Math.min(c.t + c.d - 1 / ips(), Math.max(c.t, c.t + p.t))); majFiche(); },

  // ---------------------------------------------------------------- le montage
  /** Qui filmer d'office : ce qui est choisi dans « Dans le film », sinon le joueur, ou le véhicule où il est. */
  sujetPar(type) {
    const e = Scene.choisie(), l = Scene.listes[Scene.clip()] || [];
    if (e) return e.arme ? Scene.entree(e.dans) : e;
    const j = l.find((x) => x.joueur && !x.couche);
    return (TYPES_CAMERA[type].sujet === 'vehicule' && j?.dans >= 0 && Scene.assis(j, Scene.t()) && Scene.entree(j.dans)) || j || null;
  },
  async creer(type, sujet) {
    if (!FILM.morceaux.length) return annoncer('Pose d’abord un clip dans le film.');
    if (Lecture.joue) Lecture.lire();
    if (S.t > duree() - sousImage()) return annoncer('La tête de lecture est à la fin du film : recule-la, la caméra commence où elle est.');
    const v = await this.pret() && await this.pose();
    if (!v) return;
    const T = S.t, l = places(), x = TYPES_CAMERA[type], s = sujet || (type === 'l' ? null : this.sujetPar(type));
    if (type !== 'l' && type !== 'o' && !s) return annoncer('Choisis d’abord qui filmer, dans « Dans le film ».');
    // Elle commence à la tête de lecture et va jusqu'au bout du passage ; elle coupe celle qui est dessous et prend sa suite.
    let i = l.findIndex((m) => T < m.fin - 1e-6);
    const m = l[i];
    while (l[i + 1]?.prise === m.prise && Math.abs(l[i + 1].de - l[i].a) < 0.01) i++;
    const ancienne = FILM.cameras.find((c) => T >= c.t - 1e-6 && T < c.t + c.d - 1e-6);
    let fin = ancienne ? ancienne.t + ancienne.d : l[i].fin;
    fin = Math.max(T + image(), Math.min(fin, ...FILM.cameras.filter((c) => c.t > T + 1e-6).map((c) => c.t)));
    const place = ancienne && T - ancienne.t < sousImage();  // au même endroit : elle la remplace
    const numero_ = 1 + Math.max(0, ...FILM.cameras.filter((c) => !place || c !== ancienne).map((c) => +/^Caméra (\d+)$/.exec(c.nom)?.[1] || 0));
    const c = { id: nouveau('k'), nom: `Caméra ${numero_}`, type, t: T, d: fin - T, prise: m.prise, sujet: s?.n ?? null, sujetNom: s?.nom, suivi: 0, lisse: x.lisse || 0, tremble: 0, tourne: x.tourne || 0, flou: false, diaph: 2.8, nette: type !== 'l', doux: true, points: [], ...(type === 'o' && !s ? { centre: this.devant(v) } : {}) };
    c.points = [{ t: 0, map: Math.min(300, Math.max(0.2, v.map || 8)), ...this.capture(c, v) }];
    modifier(() => {
      FILM.cameras = FILM.cameras.filter((y) => !place || y !== ancienne);
      if (ancienne) ancienne.d = T - ancienne.t;
      FILM.cameras.push(c); FILM.cameras.sort((a, b) => a.t - b.t);
    });
    majAnnuler(); this.choisir(c.id);
    annoncer(place ? `${c.nom} remplace ${ancienne.nom === c.nom ? 'l’ancienne' : ancienne.nom}.` : ancienne ? `${c.nom} prend la suite de ${ancienne.nom} à partir d’ici.` : `${c.nom} posée là d’où tu regardes, à partir de la tête de lecture.`, 'bien');
  },
  /** Autre chose est choisi. */
  lacher() { this.demande = null; if (this.cueille) this.cueillir(null); if (this.pilote) this.sortir(); S.camera = S.lumiere = S.vfx = S.couche = S.son = null; },
  choisir(id) {
    this.demande = null;
    if (id && Scene.montre) Scene.montrer(null);
    if (this.pilote && this.pilote !== id) this.sortir();
    if (this.cueille) this.cueillir(null);
    S.camera = id || null; if (id) S.choix = S.effet = S.lumiere = S.vfx = S.couche = S.son = null;
    this.redessiner();
  },
  redessiner() { const e = $('[data-piste=plans] em'); if (e) e.textContent = FILM.cameras.length || ''; Temps.dessiner(); majGauche(); this.regler(); this.maj(); garder(); },
  /** La lecture part ou s'arrête. */
  arret() { if (this.choisie() && !Scene.choisie()) this.maj(); else this.tracer(); },
  /** La fiche, la barre de l'image, ce qui est dessiné dessus. */
  maj() { majFiche(); majVue(); if (S.outil === 'cameras') majGauche(); this.tracer(); },
  retirer(id = S.camera) {
    if (!this.de(id)) return;
    if (this.pilote === id) this.sortir();
    modifier(() => { FILM.cameras = FILM.cameras.filter((c) => c.id !== id); });
    if (S.camera === id) S.camera = null;
    majAnnuler(); this.redessiner();
  },
  changer(f) { const c = this.choisie(); if (!c) return; modifier(() => f(c)); majAnnuler(); Temps.dessiner(); Effets.quadriller(); this.regler(); this.maj(); majGauche(); },
  type(v) {
    const q = this.choisie(), s = q && v !== 'l' && q.sujet == null ? this.sujetPar(v) : null;
    if (!q || q.type === v) return;
    if (v !== 'l' && v !== 'o' && q.sujet == null && !s) return annoncer('Choisis d’abord qui filmer, dans « Dans le film ».');
    this.changer((c) => {
      const x = TYPES_CAMERA[v];
      this.replacer(c);
      if (s) Object.assign(c, { sujet: s.n, sujetNom: s.nom, prise: Scene.clip() });
      if (v === 'r' && c.vise != null) Object.assign(c, { sujet: c.vise, sujetNom: c.viseNom });  // elle garde des yeux ce qu'elle regardait
      if (v === 'r' || v === 'l') this.oter(c, 'vise');
      delete c.centre;
      if (v === 'o' && c.sujet == null) c.centre = this.devant(c.points[this.rang(c)]);
      Object.assign(c, { type: v, lisse: x.lisse || 0, tourne: x.tourne || 0 });
      if (v === 'l') c.nette = false;
    });
  },

  // ---- ce à quoi elle est accrochée, et ce qu'elle regarde
  oter(c, k) { c[k] = null; delete c[`${k}Nom`]; },
  /** L'endroit que l'on a devant soi depuis cette vue, à la distance de la mise au point. */
  devant: (v) => plus(v.p, reperes(v.r)[1], Math.min(30, Math.max(1.5, v.map || 5))).map((x) => +x.toFixed(4)),
  /** Ce à quoi elle est accrochée, ce qu'elle regarde : { nom } ou null. */
  attache: (c) => ('fpo'.includes(c.type) && c.sujet != null ? { n: c.sujet, nom: c.sujetNom || 'son sujet' } : c.type === 'o' ? { nom: 'Un endroit fixe', fixe: true } : null),
  regard: (c) => (c.type === 'r' && c.sujet != null ? { n: c.sujet, nom: c.sujetNom || 'son sujet' } : 'fpo'.includes(c.type) && c.vise != null ? { n: c.vise, nom: c.viseNom || 'son sujet' } : c.type === 'o' ? { nom: 'Le centre', fixe: true } : null),
  /** Avant de changer d'attache : une caméra à un seul point reste là où le film la montre. */
  replacer(c) { if (c.points.length === 1 && this.dedans(c) && this.film?.plan === this.envoyes.indexOf(c.id) && Lecture.jeu?.prete && !Lecture.attendu) Object.assign(c.points[0], this.capture(c, this.film)); },
  /** Un sujet d'un autre clip remplace tout : une caméra n'a les siens que dans un seul. */
  poserSujet(c, k, x) {
    this.changerClip(c);
    Object.assign(c, { [k]: x.n, [`${k}Nom`]: x.nom });
  },
  changerClip(c) {
    if (c.prise === Scene.clip()) return;
    this.oter(c, 'sujet'); this.oter(c, 'vise'); c.prise = Scene.clip();
    for (const p of c.points) if (p.regard?.n != null) delete p.regard;
  },

  // ---- ce qu'elle regarde à partir d'un point
  /** Le dernier changement de regard avant l'instant T du plan : { n, nom, d }, ou undefined. */
  dirige: (c, t) => c.points.filter((p) => p.regard && p.t < t - 1e-3).at(-1)?.regard,
  /** Le point qui est sous la tête de lecture, s'il y en a un ; le premier du plan n'en est pas : son regard est celui de la caméra. */
  tete(c) { const i = c.points.findIndex((p) => Math.abs(c.t + p.t - S.t) < sousImage()); return i > this.vus(c)[0] ? i : -1; },
  plusLoin(c) { return this.dedans(c) && S.t > c.t + Math.max(0, c.points[this.vus(c)[0]].t) + sousImage(); },
  /** N : son rang dans « Dans le film » ; null : droit devant. Un point se pose à la tête de lecture s'il n'y en a pas, sans rien changer au mouvement. */
  async regarderDes(n) {
    const c = this.choisie(), x = n == null ? null : this.qui(n);
    if (this.cueille) this.cueillir(null);
    if (!c || (n != null && !x)) return;
    if (!this.dedans(c)) return annoncer('Place la tête de lecture dans le plan de cette caméra.');
    if (!this.plusLoin(c)) return x ? this.regarder(n) : this.detourner();
    if (this.pilote) this.sortir();
    if (Lecture.joue) Lecture.lire();
    Scene.montrer(null);
    if (this.tete(c) < 0) {
      if (!await this.pose()) return;
      if (this.film?.plan !== this.envoyes.indexOf(c.id)) return annoncer('Attends que l’image de cette caméra soit là.');
    }
    const film = this.film;
    this.changer((q) => {
      if (x) this.changerClip(q);
      let i = this.tete(q);
      if (i < 0) {
        const p = { t: +(S.t - q.t).toFixed(4), map: film.map, ...this.capture(q, film), ...this.repos(q, S.t - q.t), ...Courbe.heriter(q, S.t - q.t) };
        q.points.push(p); q.points.sort((a, b) => a.t - b.t); i = q.points.indexOf(p);
      }
      q.points[i].regard = { n: x?.n ?? null, nom: x?.nom ?? 'Droit devant', d: q.points[i].regard?.d ?? 1 };
    });
    annoncer(x ? `À partir d’ici, ${c.nom} regarde ${x.nom}.` : `À partir d’ici, ${c.nom} regarde droit devant.`, 'bien');
  },
  oterRegard(i) { this.changer((c) => { delete c.points[i === '' || i == null ? this.tete(c) : +i]?.regard; }); },
  /** Dans la fiche : ce qu'elle regarde à partir de la tête de lecture, et ses autres changements. */
  ficheRegards(c) {
    const i = this.tete(c), p = c.points[i], loin = this.plusLoin(c), avant = this.dirige(c, S.t - c.t), la = p?.regard, autres = c.points.flatMap((q, k) => (q.regard && k !== i ? [k] : []));
    const suit = avant ? avant.n != null : !!this.regard(c);  // elle regarde déjà quelqu'un : on peut lui dire d'arrêter
    const ligne = this.lien('Puis, dès ici', 'regard', la, loin ? 'Comme avant' : 'Avance la tête', 'oterRegard', 'Avance la tête de lecture, puis choisis : à partir de là, la caméra se tourne vers quelqu’un d’autre. Un point se pose à cet endroit.');
    return `${loin ? ligne : ligne.replace('data-act="cueillir"', 'disabled data-act="cueillir"')}
      ${loin && suit && this.cueille === 'regard' ? `<div class="lien-ligne"><span></span><div><button class="bt" data-act="regardDevant" title="Elle arrête de suivre, à partir de la tête de lecture">Droit devant</button></div></div>` : ''}
      ${la ? this.curseur('tournee', c, p) : ''}
      ${autres.length ? `<ul class="lignes pistes">${autres.map((k) => `<li><button data-act="allerPoint" data-valeur="${k}" title="Aller à ce point">${icone('oeil', 15)}<span>${echapper(c.points[k].regard.nom)}</span><time>${Temps.code(c.t + c.points[k].t)}</time></button><button class="bt nu petit" title="Enlever ce changement" aria-label="Enlever ce changement" data-act="oterRegard" data-valeur="${k}">${icone('poubelle', 14)}</button></li>`).join('')}</ul>` : ''}`;
  },
  qui: (n) => Scene.entree(n),
  accrocher(n) {
    const x = this.qui(n);
    if (!x) return;
    Scene.montrer(null);
    this.changer((c) => {
      this.replacer(c);
      const vu = c.type === 'r' && c.sujet !== x.n && c.prise === Scene.clip() ? { vise: c.sujet, viseNom: c.sujetNom } : null;
      this.poserSujet(c, 'sujet', x); delete c.centre;
      if (vu?.vise != null) Object.assign(c, vu);
      if (c.type === 'l' || c.type === 'r') Object.assign(c, { type: 'f', lisse: 0, suivi: c.suivi || 0 });
    });
    annoncer(`${this.choisie().nom} est accrochée à ${x.nom}.`, 'bien');
  },
  detacher() {
    const q = this.choisie(), a = q && this.attache(q);
    if (!a || a.fixe) return;
    this.changer((c) => {
      if (c.type === 'o') {  // elle continue de tourner, autour de l'endroit où il est à cet instant : ses points gardent leur place par rapport au centre
        const l = this.ancres.get(c.id), f = this.film?.plan === this.envoyes.indexOf(c.id) && this.film.autour, o = f || l?.[this.rang(c)] || this.devant(c.points[this.rang(c)]);
        if (l?.length === c.points.length) c.points.forEach((p, i) => { p.p = p.p.map((v, j) => +(v + o[j] - l[i][j]).toFixed(4)); });
        c.centre = o.map((v) => +v.toFixed(4)); this.oter(c, 'sujet');
        return;
      }
      this.replacer(c); this.oter(c, 'sujet');
      if (c.vise != null) { Object.assign(c, { type: 'r', sujet: c.vise, sujetNom: c.viseNom }); this.oter(c, 'vise'); } else Object.assign(c, { type: 'l', nette: false });
    });
    annoncer(q.type === 'o' ? `${q.nom} tourne maintenant autour d’un endroit fixe.` : `${q.nom} est détachée : elle reste ici.`, 'bien');
  },
  regarder(n) {
    const x = this.qui(n);
    if (!x) return;
    Scene.montrer(null);
    this.changer((c) => {
      this.replacer(c);
      if (c.type === 'l' || c.type === 'r') { this.poserSujet(c, 'sujet', x); Object.assign(c, { type: 'r', lisse: c.lisse || TYPES_CAMERA.r.lisse }); }
      else if (c.type === 'o' && c.sujet === x.n && c.prise === Scene.clip()) this.oter(c, 'vise');
      else {
        const seul = c.prise !== Scene.clip();  // son attache est dans un autre clip
        this.poserSujet(c, 'vise', x);
        if (seul && c.type === 'o' && !c.centre) c.centre = this.devant(c.points[this.rang(c)]);
        if (seul && c.type !== 'o') { Object.assign(c, { type: 'r', sujet: c.vise, sujetNom: c.viseNom }); this.oter(c, 'vise'); }
      }
    });
    annoncer(`${this.choisie().nom} regarde ${x.nom}.`, 'bien');
  },
  detourner() {
    const q = this.choisie(), r = q && this.regard(q);
    if (!r || r.fixe) return;
    this.changer((c) => {
      this.replacer(c);
      if (c.type === 'r') { this.oter(c, 'sujet'); Object.assign(c, { type: 'l', nette: false }); } else this.oter(c, 'vise');
    });
  },
  /** On choisit dans « Dans le film » : le prochain clic y désigne ce à quoi l'accrocher, ou ce qu'elle regarde. */
  cueille: null,
  cueillir(quoi) { this.cueille = quoi && this.cueille !== quoi ? quoi : null; if (this.cueille && Scene.montre) Scene.montrer(null); majFiche(); document.body.classList.toggle('cueille', !!this.cueille); },
  cueilli(n) { const q = this.cueille; this.cueillir(null); if (q === 'sujet') this.accrocher(n); else if (q === 'regard') this.regarderDes(n); else this.regarder(n); },
  /** Une ligne de la fiche : à qui, le changer, l'enlever. */
  lien(nom, quoi, x, vide, act, aide) {
    const la = this.cueille === quoi;
    return `<div class="lien-ligne"><span>${nom}${info(aide)}</span><div><button class="bt ${la ? 'choix' : x ? '' : 'absent'}" data-act="cueillir" data-valeur="${quoi}" aria-pressed="${la}" title="${la ? 'Annuler' : 'Choisir dans « Dans le film »'}">${la ? 'Clique dans la liste' : echapper(x?.nom || vide)}</button>${x && !x.fixe && !la ? `<button class="bt nu petit" data-act="${act}" title="Enlever" aria-label="Enlever">${icone('fermer', 14)}</button>` : ''}</div></div>`;
  },
  /** Le temps du film change (vitesse d'un morceau) : tout reste sur les mêmes images, même les points que la coupe a laissés dehors. */
  temps(g) {
    for (const quoi of ['cameras', 'lumieres', 'vfx']) FILM[quoi] = FILM[quoi].map((c) => {
      const t = g(c.t), d = Math.max(image(), g(c.t + c.d) - t), k = d / c.d, x = (u) => (u < 0 ? u * k : u > c.d ? d + (u - c.d) * k : g(c.t + u) - t);
      const marques = (l) => l?.map((q) => ({ ...q, t: x(q.t) }));
      return { ...c, t, d, points: c.points.map((p) => ({ ...p, t: x(p.t), tc: x(p.tc) })), ...(c.secousses ? { secousses: marques(c.secousses) } : {}) };
    });
  },
  /** Deux caméras au lieu d'une, coupée au bout de K secondes : chacune garde tous ses points, donc son mouvement. */
  couper: (c, k) => [{ ...c, d: k, ...(c.arrivee || c.depart ? { arrivee: Math.min(c.arrivee || 0, k), depart: 0 } : {}), ...Cameras.marques(c, 0, (x) => x.t < k) }, { ...c, ...(c.arrivee || c.depart ? { arrivee: 0, depart: Math.min(c.depart || 0, c.d - k) } : {}), ...Cameras.marques(c, k, (x) => x.t + x.d > k), id: nouveau('k'), nom: / \(suite\)$/.test(c.nom) ? c.nom : `${c.nom} (suite)`, t: c.t + k, d: c.d - k, points: Cameras.reculer(c.points, k) }],
  /** La caméra choisie se partage à la tête de lecture. L'image ne change pas ; la seconde moitié devient celle que l'on règle. */
  couperIci() {
    const c = this.choisie(), k = S.t - c.t;
    if (k < sousImage() || c.d - k < sousImage()) return annoncer(`Place la tête de lecture au milieu de ${c.nom} pour la couper.`);
    if (this.pilote) this.sortir();
    const [x, y] = this.couper(c, k);
    modifier(() => { FILM.cameras = FILM.cameras.flatMap((q) => (q.id === c.id ? [x, y] : [q])); });
    majAnnuler(); this.choisir(y.id);
    annoncer(`${c.nom} est coupée en deux.`, 'bien');
  },
  /** Les secousses que garde une caméra qui commence K secondes plus tard. */
  marques: (c, k, garde = () => true) => (c.secousses ? { secousses: c.secousses.filter(garde).map((x) => ({ ...x, t: x.t - k })) } : {}),
  /** Les points d'une caméra qui commence K secondes plus tard. */
  reculer: (l, k) => l.map((p) => ({ ...p, t: p.t - k, tc: p.tc - k })),
  /** Toutes les caméras quand ID commence à l'instant T, les autres étant comme dans L. Elle passe par-dessus ce qu'elle recouvre, comme dans un logiciel de montage ;
   *  ses voisines collées à elle la suivent, pour ne pas laisser de trou. */
  deplacer(L, id, t) {
    const c0 = L.find((c) => c.id === id), de0 = c0.t, a0 = c0.t + c0.d, a = t + c0.d, E = 0.02, fin = (c) => c.t + c.d;
    const debut = (c, T) => ({ ...c, ...this.marques(c, T - c.t), t: T, d: fin(c) - T, points: this.reculer(c.points, T - c.t) });
    const autres = L.filter((c) => c !== c0), gauche = autres.find((c) => Math.abs(fin(c) - de0) < E)?.id, droite = autres.find((c) => Math.abs(c.t - a0) < E)?.id;
    const l = autres.flatMap((c) => {
      if (fin(c) <= t + 1e-6 || c.t >= a - 1e-6) return [{ ...c }];
      const avant = t - c.t > sousImage(), apres = fin(c) - a > sousImage();
      return [...(avant ? [{ ...c, d: t - c.t }] : []), ...(apres ? [{ ...debut(c, a), ...(avant ? { id: nouveau('k'), nom: / \(suite\)$/.test(c.nom) ? c.nom : `${c.nom} (suite)` } : {}) }] : [])];
    });
    const moi = { ...c0, t }, tous = [...l, moi], g = l.find((c) => c.id === gauche), d = l.find((c) => c.id === droite);
    if (g && fin(g) < a0 - 1e-6) { const f = fin(g), x = Math.min(a0, ...tous.filter((c) => c !== g && c.t >= f - 1e-6).map((c) => c.t)); if (x > f) g.d = x - g.t; }
    if (d && d.t > de0 + 1e-6) { const x = Math.max(de0, ...tous.filter((c) => c !== d && fin(c) <= d.t + 1e-6).map(fin)); if (x < d.t) Object.assign(d, debut(d, x)); }
    return tous.sort((x, y) => x.t - y.t);
  },
  /** Un passage du film s'en va : ce qui reste d'une caméra fait le même mouvement qu'avant. */
  refermer(de, a) {
    const l = a - de;
    for (const [quoi, qui] of [['cameras', this], ['lumieres', Lumieres], ['vfx', Vfx]]) FILM[quoi] = FILM[quoi].flatMap((c) => ((c.points.length > 1 || c.secousses?.length) && de > c.t + sousImage() && a < c.t + c.d - sousImage() ? qui.couper(c, a - c.t) : [c])).flatMap((c) => {
      const fin = c.t + c.d;
      if (c.t >= a - sousImage()) return [{ ...c, t: Math.max(de, c.t - l) }];
      if (fin <= de + sousImage()) return [c];
      if (c.t < de - sousImage()) return [{ ...c, d: fin > a ? c.d - l : de - c.t }];
      return fin > a + sousImage() ? [{ ...c, t: de, d: fin - a, points: this.reculer(c.points, a - c.t), ...this.marques(c, a - c.t) }] : [];
    });
  },
  /** Un clip de L secondes s'intercale à l'instant T : la caméra qui était à cheval se partage. */
  ouvrir(T, l) {
    for (const [quoi, qui] of [['cameras', this], ['lumieres', Lumieres], ['vfx', Vfx]]) FILM[quoi] = FILM[quoi].flatMap((c) => {
      if (T - c.t <= sousImage()) return [{ ...c, t: c.t + l }];
      if (c.t + c.d <= T + sousImage()) return [c];
      const [x, y] = qui.couper(c, T - c.t);
      return [x, { ...y, t: T + l }];
    });
  },
  /** Des morceaux ont changé de place : chaque caméra suit le sien, elle est posée dans son décor. */
  suivreMorceaux(avant) {
    const apres = new Map(places().map((m) => [m.id, m.debut]));
    for (const c of [...FILM.cameras, ...FILM.lumieres, ...FILM.vfx]) { const m = avant.find((x) => c.t < x.fin - 1e-6 && c.t >= x.debut - 1e-6); if (m) c.t += apres.get(m.id) - m.debut; }
    FILM.cameras.sort((a, b) => a.t - b.t);
    FILM.cameras.forEach((c, i, l) => { if (l[i + 1]) c.d = Math.max(image(), Math.min(c.d, l[i + 1].t - c.t)); });
  },

  /** Le fondu à l'instant T du film : de 0 (on voit l'image) à 1, noir, ou à -1, blanc. La dernière image de la caméra est pleine, comme la première. */
  voile(t) {
    const c = FILM.cameras.find((x) => (x.arrivee || x.depart) && t >= x.t - BORD && t < raccord(x) - BORD || (x.depart && t >= x.t && x.t + x.d >= duree() - 0.01));
    if (!c) return 0;
    const fin = Math.min(raccord(c), duree()) - 1 / ips(), k = Math.max(0, Math.min(1, c.arrivee ? (t - c.t) / c.arrivee : 1, c.depart ? (fin - t) / c.depart : 1));
    return (1 - k * k * (3 - 2 * k)) * (c.voile === 'blanc' ? -1 : 1);
  },

  // ---------------------------------------------------------------- sur la table de montage
  bloc(c, x, k) {
    const l = Temps.large(c.d * k), ty = TYPES_CAMERA[c.type], r = this.rang(c);
    if (S.camera === c.id) this.rangIci = r;
    return `<button class="bloc camera ${S.camera === c.id ? 'choisi' : ''} ${this.dedans(c) ? 'antenne' : ''} ${Temps.mince(l)}" data-camera="${c.id}" title="${echapper(c.nom)}, ${ty.nom.toLowerCase()}" style="left:${x}px;width:${l}px">
      ${c.arrivee ? `<i class="fondu" style="width:${Math.min(100, (c.arrivee / c.d) * 100)}%"></i>` : ''}${c.depart ? `<i class="fondu s" style="width:${Math.min(100, (c.depart / c.d) * 100)}%"></i>` : ''}
      ${l > 40 ? icone(ty.ic, 15) : ''}<span>${echapper(c.nom)}</span>${c.flash > 0 && l > 24 ? `<i class="eclair" title="Flash allumé">${icone('flash', 13)}</i>` : ''}${l > 170 ? `<small>${ty.nom}${(() => { const x = this.attache(c) || this.regard(c); return x ? `, ${echapper(x.fixe ? 'endroit fixe' : x.nom)}` : ''; })()}</small>` : ''}
      ${(c.secousses || []).map((x, i) => (x.t > -x.d && x.t < c.d ? `<i class="secousse" data-secousse="${i}" title="Secousse" style="left:${Math.max(0, x.t * k).toFixed(1)}px;width:${Math.max(6, (Math.min(c.d, x.t + x.d) - Math.max(0, x.t)) * k).toFixed(1)}px"></i>` : '')).join('')}
      ${c.points.length > 1 && l > 13 ? c.points.map((p, i) => (p.t >= -1e-3 && p.t <= c.d + 1e-3 ? `<i class="pt ${S.camera === c.id && i === r ? 'vise' : ''} ${p.regard ? 'regard' : ''}" ${p.regard ? `title="Regarde ${echapper(p.regard.nom)}"` : ''} data-point-camera="${i}" style="left:${Math.min(l - 5, Math.max(5, p.t * k)).toFixed(1)}px"></i>` : '')).join('') : ''}<u data-bord="g"></u><u data-bord="d"></u></button>`;
  },
  /** La tête de lecture a avancé. */
  battre() {
    Lumieres.battre(); Vfx.battre(); Courbe.battre();
    const c = this.antenne()?.id || '', s = this.choisie(), r = s ? this.rang(s) : -1;
    if (c !== this.ici) { this.ici = c; document.querySelectorAll('.bloc.camera').forEach((e) => e.classList.toggle('antenne', e.dataset.camera === c)); if (S.outil === 'cameras') majGauche(); this.barre(); }
    const ici = s ? `${r} ${this.tete(s)} ${this.plusLoin(s)}` : '';
    if (s && ici !== this.rangIci && !this.tenu) { this.rangIci = ici; document.querySelectorAll('.bloc.camera.choisi .pt').forEach((e) => e.classList.toggle('vise', +e.dataset.pointCamera === r)); if (!Lecture.joue && !Scene.choisie()) majFiche(); }
  },

  // ---------------------------------------------------------------- dessiné dans l'image
  tracer() {
    const cv = $('#cams'), im = $('#image'), v = this.vue;
    if (!cv) return;
    const L = im.clientWidth, H = im.clientHeight, k = devicePixelRatio || 1;
    if (cv.width !== Math.round(L * k) || cv.height !== Math.round(H * k)) { cv.width = Math.round(L * k); cv.height = Math.round(H * k); }
    const toile = cv.getContext('2d'), g = this.natif ? MUETTE : toile;  // le jeu dessine tout dans son image : ici, il ne reste qu'à savoir où l'on clique
    toile.setTransform(k, 0, 0, k, 0, 0); toile.clearRect(0, 0, L, H);
    this.cibles = [];
    const voit = this.voit(), lum = Lumieres.voit() && FILM.lumieres.length, art = Vfx.voit() && FILM.vfx.length;
    if (!v || !(voit || lum || art || Gizmo.sujet()) || S.nue || S.rendu || !Lecture.jeu?.prete || (Lecture.joue && !this.libre)) return Gizmo.vider();
    const [dx, dy, dz] = reperes(v.r), zoom = H / 2 / Math.tan(v.champ / 2 / DEG), sc = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    const loc = (p) => { const d = [p[0] - v.p[0], p[1] - v.p[1], p[2] - v.p[2]]; return [sc(d, dx), sc(d, dy), sc(d, dz)]; };
    const ecran = (q) => [L / 2 + (q[0] / q[1]) * zoom, H / 2 - (q[2] / q[1]) * zoom], PRES = 0.06;
    const vers = (p) => { const q = loc(p); return q[1] > PRES ? ecran(q) : null; };
    /** Une ligne dans le monde, coupée à ce qui est devant. */
    const ligne = (pts, couleur, large = 2, tirets = []) => {
      const t = new Path2D(); let a = null, vu = false;
      for (const p of pts) {
        const b = loc(p);
        if (a && (a[1] > PRES || b[1] > PRES)) {
          const coupe = (s, u) => { if (s[1] > PRES) return s; const f = (PRES - s[1]) / (u[1] - s[1]); return s.map((x, i) => x + (u[i] - x) * f); };
          const [x0, y0] = ecran(coupe(a, b)), [x1, y1] = ecran(coupe(b, a));
          if (Math.max(Math.abs(x0), Math.abs(y0), Math.abs(x1), Math.abs(y1)) < 3e4) { t.moveTo(x0, y0); t.lineTo(x1, y1); vu = true; }
        }
        a = b;
      }
      if (!vu) return;
      g.lineCap = 'round'; g.setLineDash(tirets); g.strokeStyle = '#000a'; g.lineWidth = large + 2.5; g.stroke(t); g.strokeStyle = couleur; g.lineWidth = large; g.stroke(t); g.setLineDash([]);
    };
    const reel = L / H, voulu = Export.aspect(), ratio = Math.min(reel, voulu), rogne = Math.min(1, reel / voulu);
    const corps = ligne;
    if (this.natif) for (const [n, x, y, l, h] of this.etiquettes) { const par = n >= 2000 ? Vfx : n >= 1000 ? Lumieres : null, id = (par || { envoyees: this.envoyes }).envoyees[n - (n >= 2000 ? 2000 : n >= 1000 ? 1000 : 100)]; if (id) this.cibles.push({ quoi: par?.cle || 'camera', par, id, x: x * L / 1e4, y: y * H / 1e4, l: l * L / 1e4, h: h * H / 1e4 }); }
    /** Une caméra : la pyramide de ce qu'elle voit, son haut, et son nom. */
    const une = (p, r, champ, nom, couleur, id, sous = '', dessous = false) => {
      const loin = ecart(p, v.p);
      if (loin < 0.25) return;
      const s = Math.min(4, Math.max(0.18, loin * 0.085)), [a, b, c] = reperes(r), h0 = s * Math.tan(champ / 2 / DEG), l = h0 * ratio, h = h0 * rogne, coin = (x, y) => plus(plus(plus(p, b, s), a, x * l), c, y * h);
      const q = [coin(-1, 1), coin(1, 1), coin(1, -1), coin(-1, -1)];
      corps([...q, q[0]], couleur); for (const x of q) corps([p, x], couleur, 1.5);
      corps([coin(-0.35, 1.12), coin(0, 1.6), coin(0.35, 1.12)], couleur);
      const e = vers(p); nom = Langue.dire(nom); sous = Langue.dire(sous);
      if (!e || e[0] < -60 || e[0] > L + 60 || e[1] < -30 || e[1] > H + 30) return;
      if (!this.natif) { g.beginPath(); g.arc(e[0], e[1], 5, 0, 7); g.fillStyle = couleur; g.fill(); g.lineWidth = 1.5; g.strokeStyle = '#000a'; g.stroke(); }
      const bas = this.natif ? 0.17 * this.echelle(loin) * zoom / loin : 0;  // la moitié du boîtier
      g.font = '400 13.5px Outfit, "Segoe UI", sans-serif';
      const l1 = g.measureText(nom).width; g.font = '400 12.5px Outfit, "Segoe UI", sans-serif'; const l2 = sous ? g.measureText(sous).width + 8 : 0;
      const w = l1 + l2 + 18, x = Math.min(L - w - 4, Math.max(4, e[0] - w / 2)), y = Math.min(H - 30, Math.max(4, e[1] + (dessous ? 14 + bas : -38 - bas))), plein = couleur !== '#fff';
      g.beginPath(); g.roundRect(x, y, w, 25, 2); g.fillStyle = plein ? couleur : '#1b1b26eb'; g.fill();
      const encre = !plein ? '#fff' : '#15151c';
      g.fillStyle = encre; g.textBaseline = 'middle'; g.font = '400 13.5px Outfit, "Segoe UI", sans-serif'; g.fillText(nom, x + 9, y + 13);
      if (sous) { g.globalAlpha = 0.8; g.font = '400 12.5px Outfit, "Segoe UI", sans-serif'; g.fillText(sous, x + 17 + l1, y + 13.5); g.globalAlpha = 1; }
      if (id && !this.natif) this.cibles.push({ quoi: 'camera', id, x, y, l: w, h: 25 });
      if (id) this.cibles.push({ quoi: 'camera', id, x: e[0] - 11 - bas, y: e[1] - 11 - bas, l: 22 + 2 * bas, h: 22 + 2 * bas });
    };
    const outils = { g, ligne, corps, vers, loc, zoom, v, L, H, cibles: this.cibles };
    if (lum) Lumieres.tracer(outils);
    if (art) Vfx.tracer(outils);
    if (voit) this.tracerCameras(outils, une);
    Gizmo.tracer(outils);
  },
  tracerCameras({ g, corps, vers, v }, une) {
    const ROSE = '#ff8db7', PALE = '#ffc4dd', antenne = this.antenne(), clip = this.trajets.get('clip');
    if (this.libre && clip?.ligne.length) {
      corps(clip.ligne, '#ffffff80', 1.5, [3, 6]);
      const x = this.instant(S.t), i = Math.max(0, clip.ligne.findIndex((q) => q[7] >= x)), q = !antenne && this.film ? [...this.film.p, ...this.film.r, this.film.champ] : clip.ligne[i];
      if (!this.pilote && !(this.vue.plan === -1)) une(q.slice(0, 3), q.slice(3, 6), q[6], 'Caméra du clip', antenne ? '#fff' : PALE, null);
    }
    for (const c of FILM.cameras) {
      const t = this.trajets.get(c.id), choisie = S.camera === c.id, la = c === antenne;
      if (!t?.ligne.length) continue;
      const dedans = this.pilote === c.id || (!this.libre && la), couleur = choisie ? ROSE : la ? PALE : '#fff';
      if (!dedans || c.points.length > 1) corps(t.ligne, couleur + (choisie || la ? '' : 'a0'), choisie ? 2.5 : 2);
      if (c.points.length > 1) t.points.forEach((p, i) => {
        const e = vers(p);
        if (!e || ecart(p, v.p) < 0.3 || !this.vus(c).includes(i)) return;
        const r = choisie && i === this.rang(c) ? 8 : 6;
        g.beginPath(); g.moveTo(e[0], e[1] - r); g.lineTo(e[0] + r, e[1]); g.lineTo(e[0], e[1] + r); g.lineTo(e[0] - r, e[1]); g.closePath();
        g.fillStyle = choisie && i === this.rang(c) ? '#fff' : couleur; g.fill(); g.lineWidth = 2; g.strokeStyle = '#000b'; g.stroke();
        if (choisie) { g.font = '700 12px Outfit, "Segoe UI", sans-serif'; g.textBaseline = 'middle'; g.lineWidth = 3; g.strokeStyle = '#000b'; const n = this.vus(c).indexOf(i) + 1; g.strokeText(n, e[0] + 12, e[1]); g.fillStyle = '#fff'; g.fillText(n, e[0] + 12, e[1]); }
        this.cibles.push({ quoi: 'point', id: c.id, i, x: e[0] - 10, y: e[1] - 10, l: 20, h: 20 });
      });
      if (dedans) continue;
      const f = la && this.film?.plan === this.envoyes.indexOf(c.id) ? this.film : null, q = t.ligne[S.t >= c.t + c.d ? t.ligne.length - 1 : 0];
      const p = f ? f.p : q.slice(0, 3), r = f ? f.r : q.slice(3, 6), champ = f ? f.champ : q[6];
      if (f?.sujet && c.type !== 'l') corps([p, f.sujet], couleur + '90', 1.5, [2, 6]);
      une(p, r, champ, c.nom, couleur, c.id, `${Math.round(champ)}°`, choisie && this.libre);
    }
  },
  cible(ev) {
    const im = $('#image');
    if (!im || ev.target.closest?.('button, input')) return null;
    const r = im.getBoundingClientRect(), x = ev.clientX - r.left, y = ev.clientY - r.top;
    const l = this.cibles.filter((c) => x >= c.x && x <= c.x + c.l && y >= c.y && y <= c.y + c.h), but = l.findLast((c) => c.quoi === 'axe'), poignee = !but && Gizmo.sous(x, y);
    return but || (poignee ? { quoi: 'gizmo', poignee } : null) || l.findLast((c) => c.quoi === 'point') || l.at(-1) || null;
  },

  // ---------------------------------------------------------------- la barre posée sur l'image
  barre() {
    const b = $('#vue-barre');
    if (!b) return;
    const c = this.choisie(), voit = this.voit(), bt = (ic, nom, act, titre = nom, plus_ = '') => `<button class="bt ${plus_}" data-act="${act}" title="${titre}">${icone(ic, 16)}<span>${nom}</span></button>`;
    b.hidden = !FILM.morceaux.length || !Lecture.demandee;
    const html = `<div class="segments" role="group" aria-label="Ce que montre l’image">${[['', 'Film'], ['1', 'Vue libre']].map(([v, n]) => `<button class="${!!v === this.libre ? 'actif' : ''}" aria-pressed="${!!v === this.libre}" data-act="vueLibre" data-valeur="${v}" title="${v ? 'Te promener dans la scène sans toucher aux caméras (V)' : 'Ce que montre le film'}">${n}</button>`).join('')}</div>
      <button class="bt nu ${voit ? 'actif' : ''}" aria-pressed="${voit}" data-act="voirCameras" title="${voit ? 'Cacher les caméras dans l’image' : 'Voir les caméras, leurs noms, leurs angles et leurs trajectoires'}" aria-label="Voir les caméras dans l’image">${icone('oeil')}</button>
      ${bt('pointer', 'Sélection', 'selection', 'Cliquer dans l’image sur une voiture, un personnage ou un objet pour le choisir (S). Recliquer au même endroit : ce qui est derrière', S.selection ? 'choix' : '').replace('<button', `<button aria-pressed="${!!S.selection}"`)}
      ${Gizmo.barre()}
      ${this.pilote ? bt('losange', 'Point ici', 'pointCamera', 'Ajouter un point à la tête de lecture (P)') + bt('valider', 'Terminer', 'vueLibre', 'Revenir au film (Échap)', 'choix')
        : this.libre ? (c ? bt('deplacer', `${echapper(c.nom)} ici`, 'mettreIci', 'Mettre la caméra choisie là d’où tu regardes') : '') + bt('ajouter', 'Nouvelle caméra', 'nouvelleCamera', 'Poser une caméra là d’où tu regardes')
          : c && this.dedans(c) ? bt('deplacer', 'Piloter', 'piloter', 'Te mettre à la place de cette caméra pour la déplacer') : ''}
      ${this.libre && Lumieres.choisie() ? bt('lumiere', `${echapper(Lumieres.choisie().nom)} ici`, 'lumiereIci', 'Mettre la lumière choisie là d’où tu regardes') : ''}
      ${Vfx.choisie() ? bt('viseur', `${echapper(Vfx.choisie().nom)} ici`, 'vfxIci', 'Poser le VFX choisi sur ce que tu regardes, au milieu de l’image') : ''}`;
    if (b.html !== html) b.innerHTML = b.html = html;  // refaite pendant un clic, elle l'annulait : la lecture la redemande sans cesse
    $('#image').classList.toggle('vol', this.libre); $('#image').classList.toggle('pointe', Scene.pointe());
  },
  /** Les touches de la vue libre, comme elles sont écrites sur le clavier. */
  touchesVol: ['Z', 'Q', 'S', 'D', 'A', 'E'],
  aide() {
    const [av, g, ar, d, bas, haut] = this.touchesVol, v = this.vite();
    return [[`${av} ${g} ${ar} ${d}`, 'se déplacer'], [`${bas} ${haut}`, 'descendre, monter'], ['Glisser', 'regarder'], ['Molette', `${v < 10 ? v.toFixed(1).replace('.', ',') : Math.round(v)} m/s`], ['Maj', 'plus vite']];
  },
  /** Où est la vue libre : x, y, z en mètres, de haut en bas et cap en degrés, puis l'instant du clip. De quoi retrouver un endroit depuis une capture. */
  ou() {
    const v = this.vue, n = (x, k) => (+x.toFixed(k) + 0).toFixed(k), t = this.montre?.();
    return v ? `${v.p.map((x) => n(x, 1)).join(' ')}  ${n(v.r[0] * DEG, 0)}° ${n(((v.r[2] * DEG) % 360 + 360) % 360, 0)}°${Number.isFinite(t) ? `  ${n(t, 2)} s` : ''}` : '';
  },
  message() {
    const c = this.de(this.pilote);
    return c ? `<span class="etiquette choix">Tu déplaces ${echapper(c.nom)}</span>` : this.libre ? '<span class="etiquette">Vue libre</span>' : '';
  },

  // ---------------------------------------------------------------- les panneaux
  panneau() {
    const vide = !FILM.morceaux.length, s = Scene.choisie(), l = [...FILM.cameras].sort((a, b) => a.t - b.t), a = this.antenne();
    return [vide ? 'Pose d’abord un clip dans le film' : 'Une caméra se pose là d’où tu regardes', `
      <div class="cartes">${Object.entries(TYPES_CAMERA).map(([id, x]) => `<button class="carte simple" data-act="creerCamera" data-valeur="${id}" ${vide ? 'disabled' : ''}>${icone(x.ic, 20)}<b>${x.nom}</b><small>${x.dit}</small></button>`).join('')}</div>
      <p class="aide">${s ? `Le sujet sera ${echapper(s.nom)}, choisi dans « Dans le film ».` : 'Pour filmer quelqu’un d’autre que toi, choisis-le d’abord dans « Dans le film ».'}</p>
      <h3>Dans l’image</h3>${bascule('Voir les caméras', 'voirCameras', this.voit())}
      <h3>Caméras du film</h3>${l.length ? `<ul class="lignes">${l.map((c) => `<li><button class="${S.camera === c.id ? 'actif' : ''}" data-act="choisirCamera" data-valeur="${c.id}">${icone(TYPES_CAMERA[c.type].ic, 16)}<span>${echapper(c.nom)}${c === a ? '<em>à l’image</em>' : ''}</span><time>${Temps.code(c.t)}</time></button></li>`).join('')}</ul>`
        : '<p class="aide">Aucune : le film garde la caméra de l’enregistrement. Elle revient aussi entre deux caméras.</p>'}`];
  },
  focale: (champ) => Math.round(12 / Math.tan(champ / 2 / DEG)),
  metres: (m) => (m < 10 ? `${m.toFixed(m < 1 ? 2 : 1).replace('.', ',')} m` : `${Math.round(m)} m`),
  /** Un curseur : ce qu'il vaut, ce qu'il écrit à côté, ses bouts, et ce qu'il change. */
  CURSEURS: {
    champ: { nom: 'Champ de vision', de: (c, p) => p.champ, dit: (c, p) => `${Math.round(p.champ)}°, ${Cameras.focale(p.champ)} mm`, min: 5, max: 120, met: (c, p, v) => { p.champ = v; if (Cameras.pilote === c.id) Cameras.dire(`champ ${v}`); } },
    rotation: { nom: 'Rotation', de: (c, p) => Math.round(p.r[1] * DEG), dit: (c, p) => `${Math.round(p.r[1] * DEG)}°`.replace('-', '−'), min: -90, max: 90, met: (c, p, v) => { p.r = [p.r[0], +(v / DEG).toFixed(5), p.r[2]]; if (Cameras.pilote === c.id) Cameras.dire(`pencher ${p.r[1]}`); } },
    diaph: { nom: 'Diaphragme', de: (c) => DIAPHRAGMES.reduce((a, x, i) => (Math.abs(x - c.diaph) < Math.abs(DIAPHRAGMES[a] - c.diaph) ? i : a), 0), dit: (c) => `f/${String(c.diaph).replace('.', ',')}`, min: 0, max: DIAPHRAGMES.length - 1, met: (c, p, v) => { c.diaph = DIAPHRAGMES[v]; }, dit_: 'Très flou à gauche, tout net à droite' },
    map: { nom: 'Mise au point', dit_: 'La distance où l’image est nette', de: (c, p) => Math.round((Math.log(p.map / 0.2) / Math.log(1500)) * 1000), dit: (c, p) => Cameras.metres(p.map), min: 0, max: 1000, met: (c, p, v) => { p.map = +(0.2 * 1500 ** (v / 1000)).toFixed(3); } },
    lisse: { nom: 'Souplesse', dit_: 'Gomme les petits à-coups de son sujet', de: (c) => Math.round((c.lisse || 0) * 20), dit: (c) => (c.lisse ? Temps.court(c.lisse) : 'aucune'), min: 0, max: 40, met: (c, p, v) => { c.lisse = v / 20; } },
    tremble: { nom: 'Tremblement', de: (c) => Math.round((c.tremble || 0) * 50), dit: (c) => (c.tremble ? `${Math.round(c.tremble * 50)} %` : 'aucun'), min: 0, max: 100, met: (c, p, v) => { c.tremble = v / 50; } },
    tournee: { nom: 'Transition', dit_: 'Le temps qu’elle met à se tourner', de: (c, p) => Math.round((p.regard?.d || 0) * 20), dit: (c, p) => (p.regard?.d ? `${p.regard.d.toFixed(2).replace('.', ',')} s` : 'd’un coup'), min: 0, max: 100, met: (c, p, v) => { if (p.regard) p.regard = { ...p.regard, d: v / 20 }; } },
    secD: { liste: 'secousses', nom: 'Durée', de: (c, p) => Math.round(p.d * 20), dit: (c, p) => `${p.d.toFixed(2).replace('.', ',')} s`, min: 2, max: 100, met: (c, p, v) => { p.d = v / 20; } },
    secF: { liste: 'secousses', nom: 'Intensité', de: (c, p) => Math.round(p.force * 100), dit: (c, p) => `${Math.round(p.force * 100)} %`, min: 5, max: 100, met: (c, p, v) => { p.force = v / 100; } },
    flash: { nom: 'Intensité', de: (c) => Math.round(c.flash * 100), dit: (c) => `${Math.round(c.flash * 100)} %`, min: 1, max: 100, met: (c, p, v) => { c.flash = v / 100; } },
    arrivee: { table: true, nom: 'Arrive en', dit_: 'Le temps que met l’image à apparaître', de: (c) => Math.round((c.arrivee || 0) * 10), dit: (c) => Temps.court(c.arrivee || 0), min: 0, max: 50, met: (c, p, v) => { c.arrivee = +Math.max(0, Math.min(v / 10, c.d - (c.depart || 0))).toFixed(3); } },
    depart: { table: true, nom: 'Repart en', dit_: 'Le temps que met l’image à disparaître', de: (c) => Math.round((c.depart || 0) * 10), dit: (c) => Temps.court(c.depart || 0), min: 0, max: 50, met: (c, p, v) => { c.depart = +Math.max(0, Math.min(v / 10, c.d - (c.arrivee || 0))).toFixed(3); } },
    tourne: { nom: 'Vitesse', dit_: 'À quelle vitesse elle tourne', de: (c) => Math.round((c.tourne || 0) * DEG), dit: (c) => `${Math.round((c.tourne || 0) * DEG)}°/s`.replace('-', '−'), min: -90, max: 90, met: (c, p, v) => { c.tourne = +(v / DEG).toFixed(4); } },
  },
  curseur(cle, c, p, i) {
    const x = this.CURSEURS[cle];
    return `<label class="reglage" title="${x.dit_ || ''}"><span>${x.nom}</span><output>${x.dit(c, p)}</output><input type="range" class="${x.min < 0 ? 'deux-sens' : ''}" min="${x.min}" max="${x.max}" value="${x.de(c, p)}" data-camera-reglage="${cle}" ${i == null ? '' : `data-rang="${i}"`} aria-label="${x.nom}"></label>`;
  },
  fiche(c) {
    const ty = TYPES_CAMERA[c.type], p = c.points[this.rang(c)], suit = c.type !== 'l', net = this.regard(c) || this.attache(c) || (c.sujet != null ? { nom: c.sujetNom || 'le sujet' } : c.points.some((q) => q.regard?.n != null) ? { nom: 'ce qu’elle regarde' } : null), m = morceauA(Math.max(c.t, Math.min(S.t, c.t + c.d - 0.01)));
    const etranger = (c.sujet != null || c.vise != null) && m && m.prise !== c.prise, k = (...l) => l.map((x) => this.curseur(x, c, p)).join('');
    const corps = {
      objectif: () => `${k('champ', 'rotation')}
        ${bascule('Profondeur de champ', 'camFlou', c.flou, 'Ce qui n’est pas à la distance de mise au point devient flou. Ça se voit dans le film, ou en pilotant la caméra.')}
        ${c.flou ? `<div class="suite">${k('diaph')}${c.nette && net ? '' : k('map')}
          ${net ? bascule(`Suivre ${echapper(net.fixe ? 'le centre' : net.nom)}`, 'camNette', c.nette, 'La mise au point reste sur le sujet, où qu’il aille.') : ''}${bascule('Guide', 'camGuide', this.guide, 'Colore ce qui est net et voile ce qui est flou. Le guide n’est jamais dans le film.')}</div>` : ''}`,
      mouvement: () => `<div class="puces cinq">${Object.entries(TYPES_CAMERA).map(([id, x]) => `<button class="puce ${c.type === id ? 'actif' : ''}" aria-pressed="${c.type === id}" title="${x.aide}" data-act="typeCamera" data-valeur="${id}">${icone(x.ic, 17)}${x.nom}</button>`).join('')}</div>
        <div class="liens">${this.lien('Accrochée à', 'sujet', this.attache(c), 'Rien', 'detacher', 'Elle bouge avec lui. Clique le nom pour en choisir un autre, la croix pour l’en détacher.')}
        ${this.lien('Regarde', 'vise', this.regard(c), 'Droit devant', 'detourner', 'Elle peut être accrochée à une voiture et garder quelqu’un d’autre dans l’image.')}
        ${this.ficheRegards(c)}</div>
        ${etranger ? '<p class="aide tard">Son sujet n’est pas dans ce clip : ici, elle reste sur place.</p>' : ''}
        ${c.type === 'f' ? choixFiche('Elle suit', 'suiviCamera', String(c.suivi || 0), [['0', 'Tout'], ['1', 'Direction'], ['2', 'Place']]) : ''}
        ${c.type === 'o' ? k('tourne') : ''}${suit ? k('lisse') : ''}${k('tremble')}
        ${this.rang(c) > 0 && !c.points.some((q) => q.regard) ? `<div class="ligne"><span>Point ${this.vus(c).indexOf(this.rang(c)) + 1}${info('Le remet à la place du point précédent. Entre les deux, la caméra ne bouge plus par rapport à son sujet : il ne reste que le zoom.')}</span><button class="bt" data-act="memePlace">Même place qu’avant</button></div>` : ''}`,
      courbe: () => `${Courbe.section(c) || '<p class="aide">Il faut au moins deux points : avance la tête de lecture, ajoute un point avec +, puis pilote la caméra jusqu’à sa nouvelle place.</p>'}
        ${c.points.length > 1 && (!c.points[0].courbe || !c.points.at(-2).courbe) ? bascule('Bouts en douceur', 'camDoux', c.doux, 'En allure fluide, la caméra démarre et s’arrête doucement au premier et au dernier point.') : ''}`,
      effets: () => `<h3>Fondu${info('L’image apparaît au début du plan de cette caméra et disparaît à la fin. À zéro, la coupe reste franche.')}</h3>${k('arrivee', 'depart')}
        ${choixFiche('Couleur', 'couleurVoile', c.voile || 'noir', [['noir', 'Noir'], ['blanc', 'Blanc']])}
        ${bascule('Flash de téléphone', 'camFlash', c.flash > 0, 'Fixé à la caméra, il éclaire ce qu’elle filme pendant tout son plan. Pour l’allumer sur un passage seulement, coupe la caméra.')}
        ${c.flash > 0 ? `<div class="suite">${k('flash')}</div>` : ''}${this.ficheMarques(c)}`,
    };
    if (!corps[S.onglets.camera]) S.onglets.camera = 'objectif';
    return `${teteFiche({ signe: icone(ty.ic, 18), titre: echapper(c.nom), nom: 'nom-camera', dessous: `${Temps.code(c.t)} à ${Temps.code(c.t + c.d)}`, fermer: 'data-act="choisirCamera" data-valeur=""', actes: [['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ['poubelle', 'Retirer (Suppr)', 'retirerCamera']] })}
      <div class="p-haut">${this.pilote === c.id ? `<button class="bt large choix" data-act="vueLibre" data-valeur="">${icone('valider')}Terminer le déplacement</button>` : `<button class="bt large" data-act="piloter" title="Te mettre à sa place pour la déplacer">${icone('deplacer')}Piloter</button>`}
      ${rangeePoints(c, 'Pour un travelling : avance la tête de lecture, ajoute un point avec +, puis pilote la caméra jusqu’à sa nouvelle place.')}
      ${onglets('camera', [['objectif', 'Objectif'], ['mouvement', 'Mouvement'], ['courbe', 'Courbe'], ['effets', 'Effets']])}</div>
      <div class="p-corps">${corps[S.onglets.camera]()}</div>`;
  },
  /** Les tremblements soudains : chacun à son moment. */
  ficheMarques(c) {
    return `<div class="ligne"><span>Secousses${info('Une secousse fait trembler la caméra d’un coup, quand un véhicule la frôle par exemple. Tu peux aussi la glisser sur la piste de la caméra.')}</span><button class="bt" data-act="poserMarque" title="À la tête de lecture">${icone('ajouter', 15)}Ici</button></div>
      ${(c.secousses || []).map((x, i) => `<div class="suite marque-un"><div class="marque-tete"><button class="bt nu" data-act="allerMarque" data-valeur="${i}" title="Aller à cet instant">${Temps.code(c.t + x.t)}</button><button class="bt nu petit" data-act="oterMarque" data-valeur="${i}" title="Retirer" aria-label="Retirer">${icone('fermer', 14)}</button></div>${this.curseur('secD', c, x, i)}${this.curseur('secF', c, x, i)}</div>`).join('')}`;
  },
  poserMarque() {
    const c = this.choisie();
    if (!c || !this.dedans(c)) return annoncer('Place la tête de lecture dans le plan de cette caméra : ça se pose là.');
    if (c.secousses?.some((x) => Math.abs(c.t + x.t - S.t) < sousImage())) return annoncer('Il y en a déjà une ici : avance la tête de lecture.');
    this.changer((q) => { q.secousses = [...(q.secousses || []), { t: +(S.t - q.t).toFixed(4), d: 0.8, force: 0.6 }].sort((a, b) => a.t - b.t); });
    annoncer('Secousse posée : lis le passage pour la voir.', 'bien');
  },
  oterMarque(i) { this.changer((c) => { c.secousses = c.secousses.filter((_, k) => k !== i); }); },
  allerMarque(i) { const c = this.choisie(), x = c?.secousses?.[i]; if (x) Temps.aller(Math.max(c.t, c.t + x.t)); },
  /** Dans la fiche de quelqu'un : de quoi le filmer. */
  pour(x) {
    const c = this.choisie();
    return section('o-camera', 'Filmer', `<div class="puces deux">${['f', 'p', 'r', 'o'].map((t) => `<button class="puce" data-act="creerCamera" data-valeur="${t}" title="Nouvelle caméra : ${TYPES_CAMERA[t].dit.toLowerCase()}">${icone(TYPES_CAMERA[t].ic, 16)}${TYPES_CAMERA[t].nom}</button>`).join('')}</div>
      ${c ? `<div class="actions"><button class="bt large" data-act="accrocherCamera" data-valeur="${x.n}">${icone('suivre')}Y accrocher ${echapper(c.nom)}</button><button class="bt large" data-act="regarderCamera" data-valeur="${x.n}">${icone('oeil')}${echapper(c.nom)} le regarde</button></div>` : ''}`);
  },

  // ---------------------------------------------------------------- les gestes
  brancher() {
    navigator.keyboard?.getLayoutMap?.().then((l) => { this.touchesVol = ['KeyW', 'KeyA', 'KeyS', 'KeyD', 'KeyQ', 'KeyE'].map((c, i) => (l.get(c) || this.touchesVol[i]).toUpperCase()); if (S.editeur) majVue(); }).catch(() => {});
    setInterval(() => this.voler(), 40);
    const ecrit = (e) => e.target.matches?.('input[type=text], input[type=number]');
    addEventListener('keydown', (e) => {
      if (!S.editeur || S.menu || S.feuille || ecrit(e)) return;
      if (e.key === 'Shift') this.rapide = true;
      if (e.ctrlKey || e.altKey) return;
      if (this.libre && VOL[e.code]) { e.preventDefault(); e.stopImmediatePropagation(); this.touches.add(e.code); }
    }, true);
    addEventListener('keyup', (e) => { if (e.key === 'Shift') this.rapide = false; this.touches.delete(e.code); }, true);
    addEventListener('blur', () => { this.touches.clear(); this.rapide = false; });

    // Dans l'image : choisir une caméra, la tirer, ou regarder autour.
    addEventListener('pointerdown', (ev) => {
      const im = $('#image');
      if (!im || !im.contains(ev.target) || ev.target.closest('button, input, .vue-barre') || ![0, 2].includes(ev.button) || S.menu || S.feuille || S.nue || S.rendu) return;
      const x = ev.button === 0 ? this.cible(ev) : null, c = x && this.de(x.id);
      if (x?.quoi === 'gizmo') return Gizmo.tirer(ev, x.poignee);
      if (x?.par) return x.par.clic(ev, x);
      if (c) {
        ev.preventDefault();
        if (S.camera !== c.id) this.choisir(c.id);
        if (x.quoi === 'point') this.allerPoint(c, x.i); else if (!this.dedans(c)) Temps.aller(this.pres(c));
        return;
      }
      const pointe = ev.button === 0 && Scene.pointe();
      if (pointe && !this.libre) { ev.preventDefault(); return ev.detail < 2 && Scene.cliquer(ev); }
      if (ev.button === 0 && !this.libre) return;
      let x0 = ev.clientX, y0 = ev.clientY, tire = false, refuse = false;
      const [xd, yd] = [x0, y0];
      im.classList.add('tourne');
      glisser(ev, (m) => {
        const dx = (m.clientX - x0) / im.clientHeight, dy = (m.clientY - y0) / im.clientHeight;
        if (refuse || (!dx && !dy)) return;
        if ((pointe || !this.libre) && !tire && Math.hypot(m.clientX - xd, m.clientY - yd) < 4) return;  // un clic qui tremble ne tourne pas la vue, et ne quitte pas celle du film
        if (!tire && !this.libre && !this.entrer()) return void (refuse = true);
        tire = true;
        x0 = m.clientX; y0 = m.clientY;
        if (this.reprise) return;
        this.bouge(); this.dire(`tourner ${dx.toFixed(5)} ${dy.toFixed(5)}`);
      }, () => { im.classList.remove('tourne'); if (pointe && !tire && ev.detail < 2) Scene.cliquer(ev); });
    });
    addEventListener('pointermove', (ev) => { const im = $('#image'); if (!im || ev.buttons) return; const x = im.contains(ev.target) ? this.cible(ev) : null; im.classList.toggle('vise', !!x); Gizmo.viser(x?.poignee || 0); if (!x && im.contains(ev.target) && !ev.target.closest('button, input, .vue-barre')) Scene.passer(ev); else { Scene.souris = null; if (Scene.survole >= 0) Scene.survoler(-1); } });
    addEventListener('dblclick', (ev) => { if ($('#image')?.contains(ev.target) && (this.libre || Scene.pointe() || this.cible(ev))) ev.stopImmediatePropagation(); }, true);
    addEventListener('wheel', (ev) => {
      if (!this.libre || !$('#image')?.contains(ev.target)) return;
      ev.preventDefault();
      if (!ev.ctrlKey) return this.changerVite(ev.deltaY < 0 ? 1.2 : 1 / 1.2);
      if (!this.vue || this.reprise) return;
      this.bouge(true); this.vue.champ = Math.min(120, Math.max(5, this.vue.champ * (ev.deltaY < 0 ? 0.94 : 1.06))); this.dire(`champ ${this.vue.champ.toFixed(2)}`);
    }, { passive: false });

    // Sur la table de montage.
    addEventListener('pointerdown', (ev) => {
      const b = ev.target.closest?.('[data-camera]');
      if (!b || ev.button !== 0) return;
      const id = b.dataset.camera, bord = ev.target.dataset.bord, i = ev.target.dataset.pointCamera, se = ev.target.closest('[data-secousse]')?.dataset.secousse, L0 = JSON.parse(JSON.stringify(FILM.cameras)), c0 = L0.find((c) => c.id === id), x0 = ev.clientX, avant = photoFilm();
      const autres = FILM.cameras.filter((c) => c.id !== id), min = Math.max(0, ...autres.filter((c) => c.t < c0.t).map((c) => c.t + c.d)), max = Math.min(duree(), ...autres.filter((c) => c.t > c0.t).map((c) => c.t));
      let bouge = false;
      if (Lecture.joue) Lecture.lire();
      this.choisir(id);
      const bords = [0, S.t, ...places().map((m) => m.fin), ...FILM.reperes.map((r) => r.t), ...Musique.aimants(), ...autres.flatMap((c) => [c.t, c.t + c.d])];
      const colle = (t) => { const p = S.aimant ? bords.reduce((a, c) => (Math.abs(c - t) < Math.abs(a - t) ? c : a)) : t; return Math.abs(p - t) * Temps.pps() < 7 ? p : t; }, entre = (a, v, z) => Math.min(z, Math.max(a, v));
      glisser(ev, (m) => {
        const dt = (m.clientX - x0) / Temps.pps(), c = this.de(id);
        if (!c || (!bouge && Math.abs(m.clientX - x0) < 4)) return;
        bouge = true; this.tenu = true;
        if (se != null) c.secousses[+se].t = entre(0, colle(c0.t + c0.secousses[+se].t + dt) - c0.t, c0.d - image());
        else if (i != null) {  // un point : il garde sa place, il passe à un autre moment
          const l = c0.points, g = +i > 0 ? l[+i - 1].t + image() : 0, d = +i < l.length - 1 ? l[+i + 1].t - image() : c0.d;
          c.points[+i].t = entre(g, colle(c0.t + l[+i].t + dt) - c0.t, d);
        } else if (bord === 'g') { const t = entre(min, colle(c0.t + dt), c0.t + c0.d - image()), k = t - c0.t; c.t = t; c.d = c0.d - k; c.points = this.reculer(c0.points, k); Object.assign(c, this.marques(c0, k)); }
        else if (bord === 'd') c.d = entre(c0.t + image(), colle(c0.t + c0.d + dt), max) - c0.t;
        else {
          const g = colle(c0.t + dt), d = colle(c0.t + dt + c0.d) - c0.d;
          const t = entre(0, Math.abs(d - c0.t - dt) > 1e-6 && Math.abs(g - c0.t - dt) < 1e-6 ? d : g, Math.max(0, duree() - c0.d));
          FILM.cameras = this.deplacer(JSON.parse(JSON.stringify(L0)), id, t);
        }
        Temps.dessiner(); this.regler();
      }, () => {
        this.tenu = false;
        const parties = L0.filter((q) => !this.de(q.id));
        if (bouge && parties.length) annoncer(`${this.de(id).nom} recouvre ${parties.map((q) => q.nom).join(', ')}. Ctrl+Z pour revenir.`);
        if (bouge) { if (photoFilm() !== avant) { passe.push(avant); futur.length = 0; garderFilm(); majAnnuler(); } this.redessiner(); this.suivre(); } else if (i != null) this.allerPoint(this.de(id), +i); else if (se != null) this.allerMarque(+se);
      });
    });

    // Les réglages : un geste ne fait qu'une étape d'« Annuler », et la tête de lecture va sur le point que l'on règle.
    addEventListener('pointerdown', (ev) => {
      const cle = ev.target.dataset?.cameraReglage, c = this.choisie();
      if (!cle || !c || !['champ', 'rotation', 'map'].includes(cle) || Lecture.joue) return;
      const p = c.points[this.rang(c)];
      if (c.points.length > 1 && Math.abs(c.t + p.t - S.t) > 0.02) { this.tenu = true; Temps.aller(Math.min(c.t + c.d - 1 / ips(), Math.max(c.t, c.t + p.t))); }
    });
    addEventListener('input', (ev) => {
      const cle = ev.target.dataset?.cameraReglage, c = this.choisie();
      if (ev.target.id === 'nom-camera' && c) { this.commencerGeste(); c.nom = ev.target.value.trim() || 'Caméra'; garderFilm(); Temps.dessiner(); this.barre(); return this.tracer(); }
      if (!cle || !c) return;
      this.commencerGeste(); this.tenu = true;
      const x = this.CURSEURS[cle], p = x.liste ? c[x.liste]?.[ev.target.dataset.rang] : c.points[this.rang(c)];
      if (!p) return;
      let v = +ev.target.value;
      if (x.min < 0 && Math.abs(v) < 2) v = 0;
      x.met(c, p, v); ev.target.previousElementSibling.textContent = x.dit(c, p);
      Effets.remplir(ev.target); garderFilm(); this.regler(); if (x.liste || x.table) { Temps.dessiner(); Effets.quadriller(); }
    });
    addEventListener('change', (ev) => { if (ev.target.dataset?.cameraReglage || ev.target.id === 'nom-camera') { this.tenu = false; this.finirGeste(); this.maj(); majGauche(); } });
  },
  BASCULES: {
    voirCameras: (v) => { S.voirCameras = v; globalThis.localStorage?.setItem('voir-cameras', v ? '1' : '0'); Cameras.regler(); Cameras.maj(); garder(); },
    camFlash: (v) => Cameras.changer((c) => { c.flash = v ? 0.6 : 0; }),
    camFlou: (v) => Cameras.changer((c) => { c.flou = v; }),
    camNette: (v) => Cameras.changer((c) => {
      c.nette = v;
      if (!v && Cameras.vue) c.points[Cameras.rang(c)].map = Math.min(300, Math.max(0.2, Cameras.vue.map));  // la distance où il en était
    }),
    camDoux: (v) => Cameras.changer((c) => { c.doux = v; }),
    camGuide: (v) => { Cameras.guide = v; Cameras.regler(); majFiche(); },
  },
};
/** Une toile sur laquelle rien ne s'écrit. */
const MUETTE = new Proxy({}, { get: (_, n) => (n === 'measureText' ? () => ({ width: 0 }) : () => {}), set: () => true });
/** Les touches de la vue libre, par leur place sur le clavier : avant, côté, haut. */
const VOL = { KeyW: [1, 0, 0], KeyS: [-1, 0, 0], KeyA: [0, -1, 0], KeyD: [0, 1, 0], KeyE: [0, 0, 1], KeyQ: [0, 0, -1] };

// Hors du jeu : une fausse caméra d'enregistrement et des plans sans sujet, pour essayer l'interface.
const DecorCameras = {
  vol: null, film: null, voit: false, pilote: -1, v: null, avant: 0,
  enregistree: (x) => ({ p: [Math.sin(x / 6) * 5, x * 1.2, 1.7], r: [-0.05, 0, Math.sin(x / 9) * 0.4], champ: 50, map: 8 }),
  ordre(o) {
    const [nom, ...a] = o.split(' '), n = a.map(Number);
    if (nom === 'cameras') this.film = a.length < 3 ? null : { film: n[0], prise: n[1], fin: n[2], plans: a.slice(3).join(' ').split(';').filter(Boolean).map((x) => { const [t, ...p] = x.split('/'), c = t.split(','); return { de: +c[1], a: +c[2], xde: +c[3], xa: +c[4], points: p.map((q) => { const w = q.split(',').map(Number); return { t: w[0], p: w.slice(4, 7), r: w.slice(7, 10), champ: w[10], map: w[11], courbe: w.length > 15 ? w.slice(12, 16) : null }; }).filter((q) => q.map != null) }; }) };
    if (nom === 'voirCameras') this.voit = a[0] === '1';
    if (nom === 'lumieres') this.lum = a.slice(3).join(' ').split(';').filter(Boolean).map((x) => { const [t, ...p] = x.split('/'), c = t.split(','); return { de: +c[1], a: +c[2], points: p.map((q) => { const w = q.split(',').map(Number); return { t: w[0], p: w.slice(4, 7), r: w.slice(7, 10), champ: 50, map: 1, courbe: w.length > 22 ? w.slice(19, 23) : null }; }) }; });
    if (nom === 'voirLumieres') { this.voitLum = a[0] === '1'; this.lumChoisie = n[1]; }
    if (nom === 'artifices') this.art = a.slice(3).join(' ').split(';').filter(Boolean).map((x) => { const [t, ...p] = x.split('/'), c = t.split(','); return { de: +c[3], a: +c[4], points: p.map((q) => { const w = q.split(',').map(Number); return { t: w[0], p: w.slice(4, 7), r: w.slice(7, 10), champ: 50, map: 1, courbe: w.length > 19 ? w.slice(16, 20) : null }; }) }; });
    if (nom === 'voirArtifices') { this.voitArt = a[0] === '1'; this.artChoisi = n[1]; }
    if (nom === 'sonder') { const d = n[6] - n[3], k = d < 0 ? n[3] / -d : 2; setTimeout(() => Vfx.recevoirTouche(k <= 1 ? `${n[0]} 1 ${n[1] + (n[4] - n[1]) * k} ${n[2] + (n[5] - n[2]) * k} 0` : `${n[0]} 0 0 0 0`), 20); }
    if (nom === 'libre') { this.vol = a[0] === '1' ? this.vol || JSON.parse(JSON.stringify(this.v)) : null; if (a[1] === 'neuve') Object.assign(this.vol, { champ: 50, r: [this.vol.r[0], 0, this.vol.r[2]] }); }
    if (nom === 'voler') { this.elan = n; this.elanA = performance.now(); }
    if (nom === 'tourner' && this.vol) { const f = this.vol.champ / DEG; this.vol.r[2] -= n[0] * f; this.vol.r[0] = Math.min(1.5, Math.max(-1.5, this.vol.r[0] - n[1] * f)); }
    if (nom === 'pencher' && this.vol) this.vol.r[1] = n[0];
    if (nom === 'champ' && this.vol) this.vol.champ = n[0];
    if (nom === 'feux') DecorScene.feux = (a[0] || '').split(';').filter(Boolean).map((x) => x.split(','));
    if (nom === 'fermer') { this.vol = this.film = null; }
    if (['cameras', 'voirCameras'].includes(nom)) this.dits = false;
  },
  plan(c, f) {
    const l = c.points, t = f - c.de, i = l.findIndex((q) => q.t > t);
    if (i === 0 || l.length < 2) return l[0];
    if (i < 0) return l.at(-1);
    const a = l[i - 1], b = l[i], k = Courbe.valeur(a.courbe, (t - a.t) / (b.t - a.t)), m = (x, y) => x + (y - x) * k;
    return { p: a.p.map((x, j) => m(x, b.p[j])), r: a.r.map((x, j) => m(x, b.r[j])), champ: m(a.champ, b.champ), map: m(a.map, b.map) };
  },
  battre() {
    if (typeof Lecture === 'undefined' || !Lecture.jeu?.prete) return;  // la page se charge encore
    const ici = performance.now(), dt = Math.min(0.1, (ici - this.avant) / 1000), F = S.t, x = Decor.a, l = this.film?.plans || [];
    this.avant = ici;
    const k = l.findIndex((c) => F >= c.de - 0.002 && F < c.a - 0.002), film = k < 0 ? this.enregistree(x) : this.plan(l[k], F), dire = (n, v) => [n, ...v.p, ...v.r, v.champ, v.map].map((q) => +q.toFixed(5)).join(' ');
    this.v = film;
    if (this.vol) {
      if (this.elan && ici - this.elanA < 600) { const [d, a] = reperes(this.vol.r), e = this.elan; this.vol.p = plus(plus(plus(this.vol.p, a, e[0] * e[3] * dt), d, e[1] * e[3] * dt), [0, 0, 1], e[2] * e[3] * dt); }
      this.v = this.vol;
    }
    Cameras.recevoir(this.vol ? `${dire(-3, this.vol)} ${dire(k, film)}` : dire(k, film));
    for (const [lu, ch, voit, vers] of [[this.lum || [], this.lum?.[this.lumChoisie], this.voitLum, Lumieres], [this.art || [], this.art?.[this.artChoisi], this.voitArt, Vfx]]) if (voit && lu.length) vers.recevoir(`${lu.map((c, i) => { const co = (z) => z.map((w) => +w.toFixed(3)).join(), q = this.plan(c, F); return `${i},${co(q.p)},${co(q.r)},${+(F >= c.de && F < c.a)}`; }).join(';')}!${ch?.points.length > 1 ? Array(2).fill(ch.points.map((q) => q.p.map((w) => +w.toFixed(3)).join()).join('/')).join('!') : '!'}`);
    if (this.voit && !this.dits && this.film) {
      this.dits = true;
      const un = (n, de, a, f) => { const s = []; for (let i = 0; i <= 40; i++) { const q = de + ((a - de) * i) / 40, v = f(q); s.push([...v.p, ...v.r, v.champ, q].map((w) => +w.toFixed(3)).join()); } return `${n}!${s.join('/')}!`; };
      Cameras.recevoirTrajets([un(-1, this.film.prise, this.film.fin, (q) => this.enregistree(q)), ...l.map((c, i) => un(i, c.de, c.a, (q) => this.plan(c, q)) + c.points.map((q) => q.p.map((w) => +w.toFixed(3)).join()).join('/'))].join(';'));
    }
  },
};
if (!hote.reel) setInterval(() => DecorCameras.battre(), 16);
