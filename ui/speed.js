// La vitesse d'un morceau : constante, ou une courbe que l'on dessine.
// `morceau.vitesse` est absent à la vitesse normale, un nombre si elle est constante, ou { points: [[t, v], …], modele } : la vitesse V
// (fois la normale) à l'instant T de la prise. D'un point au suivant, une courbe de Bézier : [t, v, [x1, l1, x2, l2]] ; x1 et x2 : où sont ses deux
// poignées entre les deux points, de 0 à 1 ; l1 et l2 : de combien elles sont au-dessus du premier et du second, en puissances de dix. Sans rien,
// des poignées à plat (A_PLAT), et la vitesse glisse en douceur. Les instants sont ceux de la prise : un morceau coupé en deux garde la même courbe.
const VITE = { min: 0.1, max: 10 };
const LOG = Math.log10, A_PLAT = [1 / 3, 0, 2 / 3, 0];

/** Les courbes toutes faites : [place dans le morceau, vitesse]. */
const COURBES = [
  { id: 'droite', nom: 'Constante', points: [[0, 1], [1, 1]] },
  { id: 'milieu', nom: 'Ralenti au milieu', points: [[0, 1], [0.28, 1], [0.42, 0.25], [0.62, 0.25], [0.76, 1], [1, 1]] },
  { id: 'debut', nom: 'Départ lent', points: [[0, 0.25], [0.35, 0.3], [0.7, 1], [1, 1]] },
  { id: 'fin', nom: 'Fin lente', points: [[0, 1], [0.3, 1], [0.65, 0.3], [1, 0.25]] },
  { id: 'impact', nom: 'Impact', points: [[0, 1], [0.44, 1.6], [0.5, 0.12], [0.62, 0.15], [0.7, 1], [1, 1]] },
  { id: 'saut', nom: 'Accéléré au milieu', points: [[0, 1], [0.25, 1], [0.42, 4], [0.6, 4], [0.77, 1], [1, 1]] },
  { id: 'coups', nom: 'Par à-coups', points: [[0, 2.5], [0.17, 0.35], [0.34, 2.5], [0.5, 0.35], [0.67, 2.5], [0.84, 0.35], [1, 2.5]] },
];

const Vitesse = {
  borner: (v) => Math.min(VITE.max, Math.max(VITE.min, v)),
  texte: (v) => `${String(+v.toFixed(2)).replace('.', ',')}×`,

  // ---- le calcul
  /** De P à Q, les quatre points de la courbe : [instant, puissance de dix]. */
  bezier(p, q) {
    const [x1, l1, x2, l2] = p[2] || A_PLAT, d = q[0] - p[0], a = LOG(p[1]), b = LOG(q[1]);
    return [[p[0], a], [p[0] + x1 * d, a + l1], [p[0] + x2 * d, b + l2], [q[0], b]];
  },
  sur: (c, s) => [0, 1].map((k) => { const r = 1 - s; return r * r * r * c[0][k] + 3 * r * r * s * c[1][k] + 3 * r * s * s * c[2][k] + s * s * s * c[3][k]; }),
  /** Pose un point à l'instant T sans rien changer à la courbe. Rend son rang. */
  inserer(l, t) {
    const pres = l.findIndex((p) => Math.abs(p[0] - t) < 1e-3);
    if (pres >= 0) { l[pres][0] = t; return pres; }
    const i = l.findIndex((p) => p[0] > t);
    if (i === 0) { l.unshift([t, l[0][1]]); return 0; }
    if (i < 0) return l.push([t, l.at(-1)[1]]) - 1;
    const c = this.bezier(l[i - 1], l[i]), m = (a, b, s) => [a[0] + (b[0] - a[0]) * s, a[1] + (b[1] - a[1]) * s];
    let g = 0, d = 1;
    for (let n = 0; n < 40; n++) { const s = (g + d) / 2; if (this.sur(c, s)[0] < t) g = s; else d = s; }
    const s = (g + d) / 2, ab = m(c[0], c[1], s), bc = m(c[1], c[2], s), cd = m(c[2], c[3], s), e = m(ab, bc, s), f = m(bc, cd, s), o = m(e, f, s);
    const poignees = (a, u, v, b) => { const k = b[0] - a[0] || 1; return [(u[0] - a[0]) / k, u[1] - a[1], (v[0] - a[0]) / k, v[1] - b[1]]; };
    l[i - 1] = [l[i - 1][0], l[i - 1][1], poignees(c[0], ab, e, o)];
    l.splice(i, 0, [t, this.borner(10 ** o[1]), poignees(o, f, cd, c[3])]);
    return i;
  },
  /** La courbe d'un morceau, en douze pas d'un point au suivant, vingt-quatre si ses poignées ont bougé. Elle ne dépend pas des coupes :
   *  les deux moitiés d'un morceau durent ensemble autant que lui. */
  trames: new WeakMap(),
  trame(w) {
    let l = this.trames.get(w);
    if (l) return l;
    const p = w.points;
    l = [{ t: p[0][0], v: p[0][1] }];
    for (let i = 1; i < p.length; i++) {
      const c = this.bezier(p[i - 1], p[i]), n = p[i - 1][2] ? 24 : 12;
      for (let j = 1; j <= n; j++) {
        const [t, x] = this.sur(c, j / n);
        if (t > l.at(-1).t + 1e-5) l.push({ t, v: this.borner(10 ** x) }); else l.at(-1).v = this.borner(10 ** x);  // poignée tout au bout : la vitesse change d'un coup
      }
    }
    this.trames.set(w, l);
    return l;
  },
  /** La vitesse à l'instant T de la prise. */
  a(m, t) {
    const w = m.vitesse;
    if (typeof w !== 'object') return w || 1;
    const l = this.trame(w), i = l.findIndex((x) => t < x.t);
    if (i === 0) return l[0].v;
    if (i < 0) return l.at(-1).v;
    return l[i - 1].v + ((l[i].v - l[i - 1].v) * (t - l[i - 1].t)) / (l[i].t - l[i - 1].t);
  },
  tables: new Map(),
  /** Le trajet du morceau : à quelques instants de la prise, la vitesse et le temps de film écoulé. Le jeu suit exactement le même. */
  table(m) {
    const cle = `${m.de}|${m.a}|${JSON.stringify(m.vitesse)}`;
    let l = this.tables.get(cle);
    if (l) return l;
    const dedans = typeof m.vitesse === 'object' ? this.trame(m.vitesse).filter((x) => x.t > m.de + 1e-5 && x.t < m.a - 1e-5).map((x) => x.t) : [];
    l = [m.de, ...dedans, m.a].map((t) => ({ t, v: this.a(m, t), film: 0 }));
    for (let i = 1; i < l.length; i++) l[i].film = l[i - 1].film + this.duree1(l[i - 1], l[i]);
    if (this.tables.size > 300) this.tables.clear();
    this.tables.set(cle, l);
    return l;
  },
  /** Le temps de film entre deux points où la vitesse va en ligne droite. */
  duree1: (a, b) => (Math.abs(b.v - a.v) < 1e-6 ? (b.t - a.t) / a.v : ((b.t - a.t) * Math.log(b.v / a.v)) / (b.v - a.v)),
  duree(m) { return m.vitesse ? this.table(m).at(-1).film : m.a - m.de; },
  /** Temps de film écoulé depuis le début du morceau quand la prise en est à T. */
  film(m, t) {
    if (!m.vitesse) return t - m.de;
    const l = this.table(m);
    if (t <= l[0].t) return (t - l[0].t) / l[0].v;
    const i = l.findIndex((x) => t < x.t);
    if (i < 0) return l.at(-1).film + (t - l.at(-1).t) / l.at(-1).v;
    const a = l[i - 1], k = (t - a.t) / (l[i].t - a.t);
    return a.film + this.duree1(a, { t, v: a.v + (l[i].v - a.v) * k });
  },
  /** L'instant de la prise au bout de F secondes de film dans le morceau. */
  prise(m, f) {
    if (!m.vitesse) return m.de + f;
    const l = this.table(m);
    if (f <= 0) return m.de + f * l[0].v;
    const i = l.findIndex((x) => f < x.film);
    if (i < 0) return l.at(-1).t + (f - l.at(-1).film) * l.at(-1).v;
    const a = l[i - 1], b = l[i], pente = (b.v - a.v) / (b.t - a.t), d = f - a.film;
    return a.t + (Math.abs(pente) < 1e-6 ? a.v * d : (a.v * (Math.exp(pente * d) - 1)) / pente);
  },
  /** Les raccourcis du film entier : où en est la prise à l'instant du film, et l'inverse. */
  instant(m, t) { return Math.min(m.a, Math.max(m.de, this.prise(m, t - m.debut))); },
  place(m, t) { return m.debut + this.film(m, t); },
  /** Ce que le jeu doit suivre : la courbe de ce morceau et de ceux qui le continuent, et l'instant où ce passage s'arrête. */
  ordre(m) {
    if (!m) return '';
    const l = places(), n = (v, c) => +v.toFixed(c), suite = [];
    for (let i = l.findIndex((x) => x.id === m.id); i >= 0 && i < l.length; i++) {
      suite.push(l[i]);
      if (l[i + 1]?.prise !== m.prise || Math.abs(l[i + 1].de - l[i].a) > 0.01) break;
    }
    const cles = suite.some((x) => x.vitesse) ? suite.flatMap((x) => this.table(x).map((c) => `${n(c.t, 4)},${n(c.v, 4)}`)).join(';') : '';
    return `${n(suite.at(-1)?.a ?? 0, 3)} ${cles}`;
  },

  // ---- le montage
  /** Change la vitesse du morceau. Ce qui est posé dessus reste sur les mêmes images, ce qui suit avance ou recule d'autant. */
  changer(id, w) {
    const avant = places(), m = avant.find((x) => x.id === id);
    if (!m) return;
    const x = FILM.morceaux.find((q) => q.id === id);
    if (!w || w === 1) delete x.vitesse; else x.vitesse = w;
    const apres = places().find((q) => q.id === id), ecart = apres.fin - m.fin;
    const g = (t) => (t <= m.debut ? t : t >= m.fin - 1e-6 ? t + ecart : this.place(apres, this.instant(m, t)));
    FILM.effets = FILM.effets.map((e) => {
      const t = g(e.t), d = Math.max(image(), g(e.t + e.d) - t), entree = Math.min(e.entree || 0, d);
      return { ...e, t, d, entree, sortie: Math.min(e.sortie || 0, d - entree) };
    });
    FILM.reperes = FILM.reperes.map((r) => ({ ...r, t: g(r.t) }));
    Cameras.temps(g);
    S.t = Math.min(duree(), g(S.t));
  },
  /** Les points du morceau tels qu'on les dessine : ses deux bords, et ceux qui sont entre les deux. */
  points(m) {
    if (typeof m.vitesse !== 'object') return [[m.de, m.vitesse || 1], [m.a, m.vitesse || 1]];
    const l = m.vitesse.points.map(([t, v, b]) => (b ? [t, v, [...b]] : [t, v]));
    for (const t of [m.de, m.a]) this.inserer(l, t);
    return l.filter(([t]) => t >= m.de - 1e-9 && t <= m.a + 1e-9);
  },
  /** Le trajet d'une courbe toute faite, pour les vignettes : x et v de 0 à 1. */
  modele: (c, de = 0, a = 1) => ({ modele: c.id, points: c.points.map(([x, v]) => [de + x * (a - de), v]) }),
  moyenne(m) { return (m.a - m.de) / this.duree(m); },

  // ---- le dessin
  /** La grille prend la largeur du panneau : dessinée à cette taille, ses points restent ronds. */
  mesurer() {
    const g = $('#v-grille'), l = g?.clientWidth, m = l && l !== this.G.l && this.morceau();
    if (!m) return;
    this.G.l = l; g.setAttribute('viewBox', `0 0 ${l} ${this.G.h}`); g.innerHTML = this.grille(m);
  },
  G: { l: 296, h: 150, b: 15 },                        // la grille : largeur, hauteur, marge du haut et du bas
  y(v) { const { h, b } = this.G; return b + ((1 - LOG(v)) / 2) * (h - 2 * b); },
  v(y) { const { h, b } = this.G; return this.borner(10 ** (1 - ((y - b) / (h - 2 * b)) * 2)); },
  chemin(m, l, h, b, n = 150) {
    let d = '';
    for (let i = 0; i <= n; i++) d += `${i ? 'L' : 'M'}${((i / n) * l).toFixed(1)} ${(b + ((1 - LOG(this.a(m, m.de + ((m.a - m.de) * i) / n))) / 2) * (h - 2 * b)).toFixed(1)}`;
    return d;
  },
  /** Où est la tête de lecture dans la grille, ou rien si elle est ailleurs dans le film. */
  tete(m) { return morceauA(S.t)?.id === m.id ? ((this.instant(m, S.t) - m.de) / (m.a - m.de)) * this.G.l : null; },
  grille(m) {
    const { l, h } = this.G, d = this.chemin(m, l, h, this.G.b), x = this.tete(m), y1 = this.y(1), p = this.points(m), X = (t) => +(((t - m.de) / (m.a - m.de)) * l).toFixed(1), Y = (v) => +this.y(10 ** v).toFixed(1);
    // Les poignées de tous les points s'ils sont peu ; sinon, celles du point choisi.
    const anses = this.anses(p).filter(([i]) => p.length < 4 || i === this.vise);
    return `<rect class="fond" width="${l}" height="${h}"/>
      ${[10, 3, 0.3, 0.1].map((v) => `<path class="trame" d="M0 ${this.y(v)}H${l}"/>`).join('')}<path class="trame une" d="M0 ${y1}H${l}"/>
      <path class="aire" d="${d}V${y1}H0Z"/><path class="courbe" d="${d}"/>
      ${x == null ? '' : `<path class="tete" d="M${x.toFixed(1)} 0V${h}"/>`}
      ${anses.map(([i, , q]) => `<path class="tige" d="M${X(p[i][0])} ${this.y(p[i][1]).toFixed(1)}L${X(q[0])} ${Y(q[1])}"/>`).join('')}
      ${p.map(([t, v], i) => `<g class="point-v ${i === this.vise ? 'vise' : ''}" data-point="${i}" transform="translate(${(((t - m.de) / (m.a - m.de)) * l).toFixed(1)} ${this.y(v).toFixed(1)})"><circle r="11"/><circle r="4.500"/></g>`).join('')}
      ${anses.map(([i, cote, q]) => `<g class="anse" data-anse="${i}${cote}" transform="translate(${X(q[0])} ${Y(q[1])})"><circle r="11"/><circle r="4.500"/></g>`).join('')}`;
  },
  /** Les poignées : [rang du point, « g » avant lui ou « d » après, où elle est]. */
  anses(p) { return p.slice(1).flatMap((q, i) => { const c = this.bezier(p[i], q); return [[i, 'd', c[1]], [i + 1, 'g', c[2]]]; }); },
  /** Tire une poignée jusqu'à l'instant T et la puissance de dix V. Celle d'en face reste dans l'alignement, sauf SEULE. */
  tirer(p, i, cote, t, v, seule) {
    const seg = cote === 'd' ? i : i - 1, d = p[seg + 1][0] - p[seg][0], b = [...(p[seg][2] || A_PLAT)], k = cote === 'd' ? 0 : 2, L = LOG(p[i][1]);
    b[k] = Math.min(1, Math.max(0, (t - p[seg][0]) / d)); b[k + 1] = v - L;
    if (Math.abs(this.y(10 ** v) - this.y(p[i][1])) < 3.500) b[k + 1] = 0;  // à plat accroche
    p[seg][2] = b;
    const face = cote === 'd' ? i - 1 : i, large = Math.abs(p[seg][0] + b[k] * d - p[i][0]);
    if (seule || face < 0 || face > p.length - 2 || large < d * 0.02) return;
    const e = p[face + 1][0] - p[face][0], c = [...(p[face][2] || A_PLAT)], j = cote === 'd' ? 2 : 0, loin = (j ? 1 - c[2] : c[0]) * e;
    c[j + 1] = Math.min(1, Math.max(-1, L - (b[k + 1] / large) * loin)) - L;
    p[face][2] = c;
  },
  /** Le passage que disent les quatre nombres : après le point choisi, sinon celui de la tête de lecture. */
  passage(m, p = this.points(m)) {
    if (this.vise != null) return Math.min(this.vise, p.length - 2);
    const t = morceauA(S.t)?.id === m.id ? this.instant(m, S.t) : m.de;
    return Math.min(p.length - 2, Math.max(0, p.findIndex((q) => q[0] > t) - 1));
  },
  /** Ce passage écrit comme un cubic-bezier, ou rien s'il va d'une vitesse à la même. */
  nombres(m) {
    const p = this.points(m), i = this.passage(m, p), h = LOG(p[i + 1][1]) - LOG(p[i][1]), [x1, l1, x2, l2] = p[i][2] || A_PLAT;
    return Math.abs(h) < 0.02 ? '' : [x1, l1 / h, x2, 1 + l2 / h].map((v) => String(+v.toFixed(2) || 0)).join(', ');
  },
  ecrireNombres(m) { const e = $('#v-nombres'); if (!e || e === document.activeElement) return; e.value = this.nombres(m); e.disabled = !e.value; e.placeholder = 'même vitesse des deux côtés'; },
  vise: null,    // le point choisi dans la grille
  section(m) {
    const w = m.vitesse, moy = this.moyenne(m), courbe = typeof w === 'object', actif = courbe ? w.modele : 'droite', { l, h } = this.G;
    const vignette = (c, forme, plus) => `<button class="allure ${actif === c.id ? 'actif' : ''}" aria-pressed="${actif === c.id}" title="${c.nom}" ${plus}><svg viewBox="0 -4 60 38" aria-hidden="true"><path class="une" d="M0 15H60"/><path d="${this.chemin(forme, 60, 30, 0, 40)}"/></svg><span>${c.nom}</span></button>`;
    const mienne = courbe && !w.modele;
    return `<div class="vitesse" data-morceau="${m.id}">
      <label class="reglage"><span>${courbe ? 'Vitesse moyenne' : 'Vitesse'}</span><output id="v-moy">${this.texte(moy)}</output>
        <input type="range" class="deux-sens" id="v-tout" min="-100" max="100" value="${Math.round(LOG(moy) * 100)}" aria-label="Vitesse du morceau"></label>
      <div class="v-bouts"><small>Ralenti</small><span id="v-duree">${this.dire(m)}</span><small>Accéléré</small></div>
      <div class="grille-v"><svg id="v-grille" viewBox="0 0 ${l} ${h}" role="img" aria-label="Courbe de vitesse, du début à la fin du morceau">${this.grille(m)}</svg>
        ${[[10, '10×'], [1, '1×'], [0.1, '0,1×']].map(([v, n]) => `<span class="v-ech" style="top:${this.y(v)}px">${n}</span>`).join('')}
        <output id="v-point" hidden></output></div>
      <label class="c-nombres"><span>cubic-bezier</span><input type="text" id="v-nombres" value="${this.nombres(m)}" placeholder="même vitesse des deux côtés" ${this.nombres(m) ? '' : 'disabled'} spellcheck="false" aria-label="Les quatre nombres de la courbe" title="Du point choisi au suivant. Tu peux coller ici les quatre nombres d’un cubic-bezier"></label>
      <div class="allures">${COURBES.map((c) => vignette(c, { de: 0, a: 1, vitesse: this.modele(c) }, `data-act="courbeVitesse" data-valeur="${c.id}"`)).join('')}${mienne ? vignette({ id: undefined, nom: 'La tienne' }, m, 'data-act="rien"') : ''}</div></div>`;
  },
  dire(m) { const d = this.duree(m), o = m.a - m.de; return Math.abs(d - o) < 0.05 ? Temps.court(d) : `${Temps.court(d)} au lieu de ${Temps.court(o)}`; },
  morceau() { return places().find((m) => m.id === $('.vitesse')?.dataset.morceau); },
  /** Pendant un geste : la grille, les chiffres et la table de montage, sans redessiner le panneau que l'on tient. */
  suivreGeste() {
    const m = this.morceau();
    if (!m) return;
    $('#v-grille').innerHTML = this.grille(m); this.ecrireNombres(m);
    const moy = this.moyenne(m), r = $('#v-tout');
    $('#v-moy').textContent = this.texte(moy); $('#v-duree').textContent = this.dire(m);
    if (document.activeElement !== r) { r.value = Math.round(LOG(moy) * 100); Effets.remplir(r); }
    $('.vitesse .reglage span').textContent = typeof m.vitesse === 'object' ? 'Vitesse moyenne' : 'Vitesse';
    Temps.dessiner(); Temps.montrer(S.t); Temps.majDuree();
  },
  /** La tête de lecture avance : son trait dans la grille aussi. */
  battre() {
    const svg = $('#v-grille'), m = svg && this.morceau();
    if (!m) return;
    const x = this.tete(m);
    let t = svg.querySelector('.tete');
    if (x == null) return t?.remove();
    if (!t) { t = document.createElementNS('http://www.w3.org/2000/svg', 'path'); t.setAttribute('class', 'tete'); svg.querySelector('.courbe').after(t); }
    t.setAttribute('d', `M${x.toFixed(1)} 0V${this.G.h}`);
  },
  /** Un geste ne fait qu'une étape d'« Annuler ». Il repart toujours du film d'avant : ce qui est posé dessus ne dérive pas. */
  commencer() { this.film0 = photoFilm(); this.t0 = S.t; this.bouge = this.reprendre = false; },
  poser(id, w) {
    if (!this.bouge) {
      this.bouge = true;
      if (Lecture.joue) { this.reprendre = true; Lecture.lire(); this.t0 = S.t; }
       passe.push(this.film0); futur.length = 0; if (passe.length > 60) passe.shift();
      majAnnuler();
    }
    Object.assign(FILM, JSON.parse(this.film0)); S.t = this.t0;
    this.changer(id, w);
    garderFilm(); this.suivreGeste();
  },
  finir() {
    if (!this.bouge) return;
    this.film0 = null; this.bouge = false;
    Temps.hauteurs(); Temps.dessiner(); Temps.montrer(S.t); Temps.majDuree(); majFiche(); majGauche(); Scene.dessiner(); garder();
    Lecture.regler(); Lecture.suivre();
    if (this.reprendre) Lecture.lire();
  },
  appliquer(id, w) { this.commencer(); this.poser(id, w); this.finir(); },
  courbe(c) {
    const m = this.morceau(), x = COURBES.find((q) => q.id === c);
    if (!m || !x) return;
    this.vise = null;
    this.appliquer(m.id, c === 'droite' ? undefined : this.modele(x, m.de, m.a));
  },
  /** Enlève le point choisi. Rend faux s'il n'y en a pas : Suppr retire alors le morceau. */
  oterPoint() {
    const m = this.vise != null && this.morceau(), p = m && this.points(m);
    if (!m) return false;
    if (!this.vise || this.vise >= p.length - 1) { annoncer('Le premier et le dernier point ne s’enlèvent pas : glisse-les.'); return true; }
    const [q, r, s] = p.slice(this.vise - 1), g = q[2] || A_PLAT, d = r[2] || A_PLAT, l = s[0] - q[0];
    if (q[2] || r[2]) q[2] = [(g[0] * (r[0] - q[0])) / l, g[1], 1 - ((1 - d[2]) * (s[0] - r[0])) / l, d[3]];
    p.splice(this.vise, 1); this.vise = null;
    this.appliquer(m.id, { points: p });
    return true;
  },

  brancher() {
    const place = (ev, m) => {
      const r = $('#v-grille').getBoundingClientRect();
      return [m.de + Math.min(1, Math.max(0, (ev.clientX - r.left) / r.width)) * (m.a - m.de), this.v(((ev.clientY - r.top) / r.height) * this.G.h)];
    };
    const bulle = (m, i) => {
      const o = $('#v-point'), p = this.points(m)[i];
      if (!o || !p) return;
      const x = (p[0] - m.de) / (m.a - m.de), bas = this.y(p[1]) < 34;
      o.hidden = false; o.textContent = this.texte(p[1]);
      o.style.cssText = `left:${40 + Math.min(this.G.l - 18, Math.max(18, x * this.G.l))}px;top:${this.y(p[1])}px;translate:-50% ${bas ? '13px' : 'calc(-100% - 12px)'}`;
    };
    // Le double-clic se compte ici : la grille est redessinée au premier, et le navigateur ne l'y verrait plus.
    let clic = null;
    const double = (ev) => {
      const c = clic && ev.timeStamp - clic.quand < 400 && Math.hypot(ev.clientX - clic.x, ev.clientY - clic.y) < 6;
      clic = c ? null : { quand: ev.timeStamp, x: ev.clientX, y: ev.clientY };
      return c;
    };
    const ajouter = (ev, m) => {
      const [t] = place(ev, m), p = this.points(m), i = p.findIndex((c) => c[0] > t), marge = (m.a - m.de) * 0.02;
      if (i < 1 || p.length >= 24 || t - p[i - 1][0] < marge || p[i][0] - t < marge) return;
      this.vise = this.inserer(p, t);
      this.appliquer(m.id, { points: p });
    };
    addEventListener('pointerdown', (ev) => {
      const g = ev.target.closest?.('#v-grille');
      if (!g) { if (this.vise != null && !ev.target.closest?.('.vitesse')) this.vise = null; return; }
      const m = this.morceau(), q = ev.target.closest('[data-point]'), anse = ev.target.closest('[data-anse]')?.dataset.anse;
      if (!m || ev.button !== 0) return;
      if (anse) {
        const i = parseInt(anse, 10), cote = anse.at(-1), p0 = this.points(m), x0 = ev.clientX, y0 = ev.clientY;
        if (p0.length > 3) this.vise = i;
        this.commencer();
        return glisser(ev, (e) => {
          if (!this.bouge && Math.hypot(e.clientX - x0, e.clientY - y0) < 3) return;
          const p = p0.map(([t, v, b]) => (b ? [t, v, [...b]] : [t, v])), [t, v] = place(e, m);
          this.tirer(p, i, cote, t, LOG(v), e.shiftKey);
          this.poser(m.id, { points: p });
        }, () => this.finir());
      }
      if (!q) { this.vise = null; return double(ev) ? ajouter(ev, m) : this.suivreGeste(); }
      const encore = double(ev);
      if (encore) { this.vise = +q.dataset.point; return void this.oterPoint(); }
      const i = +q.dataset.point, p0 = this.points(m), marge = (m.a - m.de) * 0.02;
      this.vise = i; this.commencer(); this.suivreGeste(); bulle(m, i);
      const x0 = ev.clientX, y0 = ev.clientY;
      glisser(ev, (e) => {
        if (!this.bouge && Math.hypot(e.clientX - x0, e.clientY - y0) < 3) return;
        const p = p0.map((c) => [...c]);
        let [t, v] = place(e, m);
        if (Math.abs(this.y(v) - this.y(1)) < 3.500) v = 1;  // la vitesse normale accroche
        // Les deux bouts ne bougent que de haut en bas ; les autres ne se croisent pas.
        if (i > 0 && i < p.length - 1) p[i][0] = Math.min(p[i + 1][0] - marge, Math.max(p[i - 1][0] + marge, t));
        p[i][1] = v;
        this.poser(m.id, { points: p });
        const n = this.morceau();
        if (n) bulle(n, i);
      }, () => { $('#v-point')?.setAttribute('hidden', ''); this.finir(); });
    });
    // Le curseur : toute la courbe monte ou descend.
    let m0 = null;
    addEventListener('input', (ev) => {
      if (ev.target.id !== 'v-tout') return;
      if (!m0) { m0 = this.morceau(); if (!m0) return; this.commencer(); }
      let v = 10 ** (ev.target.value / 100);
      if (Math.abs(ev.target.value) < 4) v = 1;
      const w = m0.vitesse, k = v / this.moyenne(m0), rond = (x) => +this.borner(x).toFixed(3);
      this.poser(m0.id, typeof w === 'object' ? { ...w, modele: undefined, points: w.points.map(([t, x, b]) => (b ? [t, rond(x * k), b] : [t, rond(x * k)])) } : rond(v < 1 ? Math.round(v * 100) / 100 : Math.round(v * 20) / 20));
      Effets.remplir(ev.target);
    });
    addEventListener('change', (ev) => {
      if (ev.target.id === 'v-tout') { m0 = null; this.finir(); }
      if (ev.target.id !== 'v-nombres') return;
      const m = this.morceau(), b = Courbe.lire(ev.target.value);
      if (!m) return;
      if (!b) { annoncer('Il faut quatre nombres, par exemple 0.42, 0, 0.58, 1.'); return majFiche(); }
      const p = this.points(m), i = this.passage(m, p), u = LOG(p[i][1]), v = LOG(p[i + 1][1]), y = (k) => Math.min(1, Math.max(-1, u + k * (v - u)));
      p[i][2] = [b[0], y(b[1]) - u, b[2], y(b[3]) - v];
      this.appliquer(m.id, { points: p });
    });
  },
};
