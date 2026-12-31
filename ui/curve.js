// D'un point de caméra ou de lumière au suivant : à quelle allure on y va. Sans rien, le mouvement passe par ses points sans s'arrêter ;
// sinon point.courbe = [x1, y1, x2, y2], une courbe de Bézier comme celles des feuilles de style. Le jeu fait le même calcul (core/cameras.h).
const ALLURES = [
  { id: 'fluide', nom: 'Fluide', dit: 'Passe par les points sans jamais s’arrêter' },
  { id: 'lineaire', nom: 'Linéaire', b: [0, 0, 1, 1], dit: 'Toujours à la même vitesse' },
  { id: 'doux', nom: 'Doux', b: [0.42, 0, 0.58, 1], dit: 'Démarre et s’arrête en douceur' },
  { id: 'depart', nom: 'Départ doux', b: [0.42, 0, 1, 1], dit: 'Prend de la vitesse, arrive lancé' },
  { id: 'arrivee', nom: 'Arrivée douce', b: [0, 0, 0.58, 1], dit: 'Part lancé, se pose en douceur' },
  { id: 'appuye', nom: 'Appuyé', b: [0.8, 0, 0.2, 1], dit: 'Très lent aux deux bouts, très vite au milieu' },
  { id: 'vif', nom: 'Départ vif', b: [0.16, 1, 0.3, 1], dit: 'Part d’un coup, puis ralentit longtemps' },
  { id: 'elan', nom: 'Élan', b: [0.36, -0.4, 0.66, 1], dit: 'Recule un peu avant de partir' },
  { id: 'depasse', nom: 'Dépasse', b: [0.34, 1.4, 0.64, 1], dit: 'Va un peu trop loin, puis revient' },
];
const Courbe = {
  BAS: -0.4, HAUT: 1.4, G: { l: 296, h: 132, b: 8 },
  /** Ce que vaut la courbe B à l'instant X, de 0 à 1. */
  valeur(b, x) {
    if (!b || x <= 0 || x >= 1) return Math.min(1, Math.max(0, x));
    const en = (a, c, t) => ((1 - 3 * c + 3 * a) * t + 3 * c - 6 * a) * t * t + 3 * a * t;
    let g = 0, d = 1;
    for (let i = 0; i < 22; i++) { const t = (g + d) / 2; if (en(b[0], b[2], t) < x) g = t; else d = t; }
    return en(b[1], b[3], (g + d) / 2);
  },
  /** Ce qu'on en dit au jeu, à la suite du point. */
  ordre: (p) => (p.courbe ? ',' + p.courbe.map((v) => +v.toFixed(3)).join() : ''),
  /** Un point posé entre deux autres part comme celui d'avant. */
  heriter(c, t) { const p = c.points.filter((q) => q.t <= t + 1e-6).at(-1); return p?.courbe ? { courbe: [...p.courbe] } : {}; },
  modele: (b) => (b ? ALLURES.find((a) => a.b?.every((v, i) => Math.abs(v - b[i]) < 0.005))?.id : 'fluide'),

  // ---- le passage que l'on règle : celui où est la tête de lecture
  qui: () => porteur()?.choisie(),
  passage(c = this.qui(), t = S.t) {
    if (!c || c.points.length < 2) return -1;
    let i = 0;
    while (i + 2 < c.points.length && t >= c.t + c.points[i + 1].t - 1e-3) i++;
    return i;
  },
  changer(f) {
    const c = this.qui(), i = this.passage(c);
    if (i < 0) return;
    modifier(() => f(c, c.points[i], i));
    majAnnuler(); garderFilm(); Lecture.regler(); majFiche();
  },
  choisir(id) {
    const a = ALLURES.find((x) => x.id === id);
    if (a) this.changer((c, p) => { if (a.b) p.courbe = [...a.b]; else delete p.courbe; });
  },
  partout() {
    this.changer((c, p) => { for (const q of c.points) if (p.courbe) q.courbe = [...p.courbe]; else delete q.courbe; });
    annoncer('Même allure entre tous les points.', 'bien');
  },
  /** Quatre nombres écrits à la main ou collés : « .4, 0, .2, 1 » ou « cubic-bezier(.4, 0, .2, 1) ». */
  lire(texte) {
    const v = (texte.replace(/^[^(]*\(/, '').match(/-?\d*\.?\d+/g) || []).map(Number);
    return v.length === 4 && v.every(Number.isFinite) ? this.borner(v) : null;
  },
  borner: ([a, b, c, d]) => [a, b, c, d].map((v, i) => +Math.min(i % 2 ? Courbe.HAUT : 1, Math.max(i % 2 ? Courbe.BAS : 0, v)).toFixed(3)),
  ecrite: (b) => b.map((v) => String(+v.toFixed(2))).join(', '),

  // ---- le dessin
  x(v) { const { l, b } = this.G; return b + v * (l - 2 * b); },
  y(v) { const { h, b } = this.G; return b + ((this.HAUT - v) / (this.HAUT - this.BAS)) * (h - 2 * b); },
  trait: (b, x, y) => `M${x(0)} ${y(0)}C${x(b[0])} ${y(b[1])} ${x(b[2])} ${y(b[3])} ${x(1)} ${y(1)}`,
  grille(b) {
    const x = (v) => +this.x(v).toFixed(1), y = (v) => +this.y(v).toFixed(1), { l } = this.G, k = this.ici();
    const tige = (i, d) => `<path class="tige" d="M${x(d)} ${y(d)}L${x(b[i])} ${y(b[i + 1])}"/>`;
    return `<path class="trame" d="M${x(0)} ${y(0)}H${x(1)}M${x(0)} ${y(1)}H${x(1)}"/><path class="trame une" d="M${x(0)} ${y(0)}L${x(1)} ${y(1)}"/>
      ${tige(0, 0)}${tige(2, 1)}<path class="courbe" d="${this.trait(b, x, y)}"/>
      <circle class="ici" r="4" cx="${x(k ?? 0)}" cy="${y(this.valeur(b, k ?? 0))}" ${k == null ? 'hidden' : ''}/>
      ${[0, 2].map((i) => `<g class="tire" data-tire="${i}" tabindex="0" role="slider" aria-label="${i ? 'Arrivée' : 'Départ'}" aria-valuetext="${b[i]} ; ${b[i + 1]}" transform="translate(${x(b[i])} ${y(b[i + 1])})"><circle r="12"/><circle r="5"/></g>`).join('')}`;
  },
  /** Où en est la tête de lecture dans ce passage, de 0 à 1, ou rien. */
  ici() {
    const c = this.qui(), i = this.passage(c);
    if (i < 0) return null;
    const a = c.points[i].t, k = (S.t - c.t - a) / (c.points[i + 1].t - a);
    return k >= 0 && k <= 1 ? k : null;
  },
  mesurer() {
    const g = $('#c-grille'), l = g?.clientWidth;
    if (!l) return;
    this.G.l = l; g.setAttribute('viewBox', `0 0 ${l} ${this.G.h}`); this.redire();
  },
  redire() {
    const g = $('#c-grille'), c = this.qui(), b = c?.points[this.passage(c)]?.courbe;
    if (g && b) g.innerHTML = this.grille(b);
  },
  /** La tête de lecture avance : son point sur la courbe aussi ; au passage suivant, la fiche change. */
  battre() {
    const e = $('.allure-point');
    if (!e) return;
    const c = this.qui(), i = this.passage(c);
    if (i !== +e.dataset.passage && !Cameras.tenu && !this.tire && !Lecture.joue && !Scene.choisie()) return majFiche();
    const p = $('#c-grille .ici'), k = this.ici(), b = c?.points[+e.dataset.passage]?.courbe;
    if (!p || !b) return;
    p.toggleAttribute('hidden', k == null || i !== +e.dataset.passage);
    if (k != null) { p.setAttribute('cx', this.x(k).toFixed(1)); p.setAttribute('cy', this.y(this.valeur(b, k)).toFixed(1)); }
  },
  section(c) {
    const i = this.passage(c);
    if (i < 0) return '';
    const p = c.points[i], b = p.courbe, id = this.modele(b), { l, h } = this.G, vx = (v) => 4 + v * 52, vy = (v) => 26 - v * 20;
    const tuile = (a, d, actif, act) => `<button class="allure ${actif ? 'actif' : ''}" aria-pressed="${actif}" title="${a.dit}" ${act}><svg viewBox="0 0 60 32" aria-hidden="true"><path d="${d}"/></svg><span>${a.nom}</span></button>`;
    const partout = c.points.length > 2 && c.points.slice(0, -1).some((q) => String(q.courbe || '') !== String(b || ''));
    return `<div class="allure-point" data-passage="${i}"><div class="ligne"><span>${c.points.length > 2 ? `Du point ${i + 1} au point ${i + 2}` : 'D’un point à l’autre'}${info('Comment on va d’un point au suivant. Le passage réglé est celui où est la tête de lecture. Choisis une allure, ou tire les deux ronds : celui qui tient au bas règle le départ, celui qui tient au haut l’arrivée. Plus la courbe est raide, plus ça va vite.')}</span>${partout ? '<button class="bt" data-act="allurePartout" title="La même allure entre tous les points">Partout</button>' : ''}</div>
      <div class="allures cinq">${ALLURES.map((a) => tuile(a, a.b ? this.trait(a.b, vx, vy) : 'M4 26C14 26 16 10 27 13S44 24 56 6', id === a.id, `data-act="allurePoint" data-valeur="${a.id}"`)).join('')}${tuile({ nom: 'À toi', dit: 'Dessine la tienne' }, this.trait(id ? [0.6, 0.1, 0.2, 0.9] : b, vx, vy), !id, 'data-act="allureLibre"')}</div>
      ${b ? `<svg id="c-grille" viewBox="0 0 ${l} ${h}" role="group" aria-label="Du départ, en bas à gauche, à l’arrivée, en haut à droite">${this.grille(b)}</svg>
      <label class="c-nombres"><span>cubic-bezier</span><input type="text" id="c-nombres" value="${this.ecrite(b)}" spellcheck="false" aria-label="Les quatre nombres de la courbe" title="Tu peux coller ici les quatre nombres d’un cubic-bezier"></label>` : ''}</div>`;
  },
  /** « À toi » : on part de l'allure qui est là. */
  libre() { this.changer((c, p) => { const b = p.courbe || [0.42, 0, 0.58, 1]; p.courbe = this.modele(b) ? this.borner([b[0] + 0.08, b[1], b[2] - 0.08, b[3]]) : b; }); },

  brancher() {
    const poser = (p, i, x, y) => { const b = [...p.courbe]; b[i] = x; b[i + 1] = y; p.courbe = this.borner(b); };
    const suivre = () => {
      const c = this.qui(), b = c.points[this.passage(c)].courbe, e = $('#c-nombres');
      this.redire(); if (e) e.value = this.ecrite(b);
      garderFilm(); Lecture.regler();
    };
    addEventListener('pointerdown', (ev) => {
      const g = ev.target.closest?.('#c-grille'), c = g && this.qui(), p = c?.points[this.passage(c)];
      if (!p?.courbe || ev.button !== 0) return;
      ev.preventDefault();
      const r = g.getBoundingClientRect(), ou = (e) => [(((e.clientX - r.left) / r.width) * this.G.l - this.G.b) / (this.G.l - 2 * this.G.b), this.HAUT - ((((e.clientY - r.top) / r.height) * this.G.h - this.G.b) / (this.G.h - 2 * this.G.b)) * (this.HAUT - this.BAS)];
      // Le rond que l'on vise ; à côté, le plus proche vient sous la souris.
      const [x, y] = ou(ev), q = ev.target.closest('[data-tire]'), loin = (i) => Math.hypot(x - p.courbe[i], y - p.courbe[i + 1]), i = q ? +q.dataset.tire : loin(0) <= loin(2) ? 0 : 2;
      let bouge = false;
      const aller = (e) => {
        if (!bouge && q && Math.hypot(e.clientX - ev.clientX, e.clientY - ev.clientY) < 3) return;
        bouge = this.tire = true; Cameras.commencerGeste();
        let [a, b] = ou(e);
        if (Math.abs(b) < 0.04) b = 0; else if (Math.abs(b - 1) < 0.04) b = 1;
        poser(p, i, a, b); suivre();
      };
      if (!q) aller(ev);
      glisser(ev, aller, () => { this.tire = false; if (bouge) Cameras.finirGeste(); });
    });
    addEventListener('keydown', (ev) => {
      const q = ev.target.closest?.('[data-tire]'), d = { ArrowLeft: [-0.02, 0], ArrowRight: [0.02, 0], ArrowUp: [0, 0.02], ArrowDown: [0, -0.02] }[ev.key];
      if (!q || !d) return;
      ev.preventDefault(); ev.stopImmediatePropagation();
      const i = +q.dataset.tire;
      this.changer((c, p) => poser(p, i, p.courbe[i] + d[0], p.courbe[i + 1] + d[1]));
      $(`[data-tire="${i}"]`)?.focus();
    }, true);
    addEventListener('change', (ev) => {
      if (ev.target.id !== 'c-nombres') return;
      const b = this.lire(ev.target.value);
      if (!b) { annoncer('Il faut quatre nombres, par exemple 0.42, 0, 0.58, 1.'); return majFiche(); }
      this.changer((c, p) => { p.courbe = b; });
    });
    addEventListener('keydown', (ev) => { if (ev.key === 'Enter' && ['c-nombres', 'v-nombres', 'nom-couche', 'nom-camera', 'nom-lumiere', 'nom-vfx'].includes(ev.target.id)) ev.target.blur(); });
  },
};
