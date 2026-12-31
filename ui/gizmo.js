// L'outil posé sur ce qui est choisi dans l'image, caméra, lumière ou VFX : trois modes, déplacer, tourner, changer la taille.
// Le jeu le dessine (core/gizmo.h) ; ici, les mêmes poignées servent à savoir sur laquelle on clique et ce que veut le geste.
const MODES_GIZMO = { d: { nom: 'Déplacer', ic: 'deplacer', touche: 'G' }, t: { nom: 'Tourner', ic: 'tourner', touche: 'R' }, g: { nom: 'Taille', ic: 'taille', touche: 'T' } };
const sca = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const vec = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const droit = (v) => { const n = Math.hypot(...v) || 1; return v.map((x) => x / n); };
/** V tourné de A radians autour de N. */
const autour = (v, n, a) => { const c = Math.cos(a), s = Math.sin(a), x = vec(n, v), k = sca(n, v) * (1 - c); return v.map((q, i) => q * c + x[i] * s + n[i] * k); };
/** Les angles du jeu pour une vue donnée par sa droite, son avant et son haut. */
const anglesDe = ([d, a, h]) => [Math.asin(Math.max(-1, Math.min(1, a[2]))), Math.atan2(-d[2], h[2]), Math.atan2(-a[0], a[1])];
const loinDe = (x, y, [ax, ay], [bx, by]) => { const dx = bx - ax, dy = by - ay, t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy || 1))); return Math.hypot(x - ax - dx * t, y - ay - dy * t); };

const Gizmo = {
  // Les numéros des poignées, comme dans core/gizmo.h.
  X: 1, XY: 4, CENTRE: 7, RX: 8, RVUE: 11, TAILLE: 12,
  poignees: [],   // { i, genre, pts } en pixels
  vise: 0, tient: 0, la: false,

  mode: () => S.gizmo?.mode || 'd',
  propre: () => !!S.gizmo?.propre,
  /** Ce que l'on tient par l'outil : où c'est, ce que l'on peut en faire, et comment l'écrire. */
  sujet() {
    if (Lecture.joue || !Lecture.jeu?.prete || S.nue || S.rendu) return null;
    const c = Cameras.choisie();
    if (c) {
      const f = Cameras.film;
      if (!Cameras.libre || Cameras.pilote || !Cameras.voit() || !f || Cameras.antenne() !== c || f.plan !== Cameras.envoyes.indexOf(c.id)) return null;
      const v0 = { ...f, p: [...f.p], r: [...f.r] }, suit = v0.sujet && (c.type === 'r' || c.type === 'o' || c.vise != null || Cameras.dirige(c, S.t - c.t)?.n != null);
      return { c, p: v0.p, r: v0.r, tourne: true, ecrire(p, r) {
        const q = [...r];
        // Celle qui regarde quelqu'un le garde où il est dans l'image.
        if (suit && p !== v0.p) { const a = viserVers(v0.p, v0.sujet), b = viserVers(p, v0.sujet); q[0] += b[0] - a[0]; q[2] += b[1] - a[1]; }
        Cameras.ecrire(c, { ...v0, p, r: q });
      }, fin: () => Cameras.maj() };
    }
    for (const m of [Lumieres, Vfx]) {
      const l = m.choisie(), o = l && m.places.get(l.id);
      if (!o || !m.voit() || !m.dedans(l)) continue;
      const vfx = m === Vfx;
      return { c: l, p: [...o.p], r: [...o.r], tourne: vfx || (l.genre !== 'a' && l.vise == null), taille: vfx ? m.reglagesA(l).taille : null, ecrire: (p, r, taille) => m.ecrire(l, p, r, taille == null ? {} : { taille }), fin: () => m.maj() };
    }
    return null;
  },
  modeDe(s) { const m = this.mode(); return (m === 't' && !s.tourne) || (m === 'g' && s.taille == null) ? 'd' : m; },
  axes(s) { return this.propre() ? reperes(s.r) : [[1, 0, 0], [0, 1, 0], [0, 0, 1]]; },
  changer(m) {
    S.gizmo = { ...S.gizmo, ...m }; garder();
    Lecture.regler(); Cameras.barre(); Cameras.tracer();
  },
  ordre() { return `${{ d: 0, t: 1, g: 2 }[this.mode()]} ${+this.propre()} ${this.tient || this.vise} ${this.tient}`; },
  dire() { const o = this.ordre(); if (Lecture.demandee && Lecture.dits.gizmo !== o) { Lecture.dits.gizmo = o; Lecture.dire(`gizmo ${o}`); } if (!Cameras.natif) Cameras.tracer(); },
  viser(i) { if (i !== this.vise) { this.vise = i; this.dire(); } },
  /** Rien à tenir : plus de poignées, et la barre le sait. */
  vider() { this.poignees = []; if (this.la) { this.la = false; Cameras.barre(); } },

  // ---------------------------------------------------------------- les poignées, comme le jeu les dessine (core/gizmo.h)
  tracer({ g, vers, v }) {
    const s0 = this.sujet();
    if (!s0) return this.vider();
    this.poignees = [];
    if (!this.la) { this.la = true; Cameras.barre(); }
    const p = s0.p, loin = ecart(p, v.p), s = Math.max(0.02, loin * Math.tan(v.champ / 2 / DEG) * 0.343), u = this.axes(s0), vue = droit(p.map((x, i) => x - v.p[i])), mode = this.modeDe(s0), oeil = reperes(v.r);
    const mets = (i, genre, l, plus_) => { const pts = l.map(vers); if (pts.every(Boolean)) this.poignees.push({ i, genre, pts, ...plus_ }); };
    if (loin < 0.05) return;
    if (mode === 'd') {
      for (let i = 0; i < 3; i++) {
        const a = u[i], b = u[(i + 1) % 3], n = u[(i + 2) % 3], x = 0.26 * s, y = 0.46 * s, c = (k, l) => plus(plus(p, a, k), b, l);
        if (Math.abs(sca(n, vue)) >= 0.15) mets(this.XY + i, 'plan', [c(x, x), c(y, x), c(y, y), c(x, y)], { n: i });
      }
      for (let i = 0; i < 3; i++) if (Math.abs(sca(u[i], vue)) <= 0.985) mets(this.X + i, 'axe', [plus(p, u[i], 0.12 * s), plus(p, u[i], 1.02 * s)], { n: i });
      mets(this.CENTRE, 'centre', [p]);
    } else if (mode === 't') {
      const rond = (e, f, r) => Array.from({ length: 49 }, (_, i) => plus(plus(p, e, Math.cos(i * Math.PI / 24) * r), f, Math.sin(i * Math.PI / 24) * r));
      for (let i = 0; i < 3; i++) {
        const l = rond(u[(i + 1) % 3], u[(i + 2) % 3], 0.8 * s), entier = Math.abs(sca(u[i], vue)) > 0.97;
        mets(this.RX + i, 'anneau', l, { n: i, devant: l.map((q) => entier || sca(q.map((x, k) => x - p[k]), vue) < 0.02 * s) });
      }
      mets(this.RVUE, 'anneau', rond(oeil[0], oeil[2], 1.02 * s), { devant: Array(49).fill(true) });
    } else {
      const [e, , f] = oeil, x = 0.6 * s;
      mets(this.TAILLE, 'cadre', [[1, 1], [-1, 1], [-1, -1], [1, -1]].map(([a, b]) => plus(plus(p, e, a * x), f, b * x)));
    }
    if (!Cameras.natif) this.peindre(g);
  },
  /** Hors du jeu seulement : la page le dessine elle-même. */
  peindre(g) {
    const C = ['#ff6a5c', '#66d17c', '#62a8ff'];
    for (const { i, genre, pts, n, devant } of this.poignees) {
      if (this.tient && this.tient !== i) continue;
      const la = this.vise === i || this.tient === i, c = la ? '#fff' : genre === 'plan' ? C[(n + 2) % 3] : n != null ? C[n] : '#fff';
      g.beginPath(); g.lineCap = 'round';
      if (genre === 'centre') { g.arc(...pts[0], la ? 9 : 7, 0, 7); g.fillStyle = la ? '#ff8db7' : '#fff'; g.fill(); g.lineWidth = 2; g.strokeStyle = '#000b'; g.stroke(); continue; }
      pts.forEach((q, k) => (k && (!devant || devant[k]) ? g.lineTo(...q) : g.moveTo(...q)));
      if (genre === 'plan' || genre === 'cadre') g.closePath();
      if (genre === 'plan') { g.globalAlpha = la ? 0.7 : 0.32; g.fillStyle = c; g.fill(); g.globalAlpha = 1; }
      else { g.strokeStyle = '#0009'; g.lineWidth = 6; g.stroke(); }
      g.strokeStyle = c; g.lineWidth = genre === 'plan' ? 1.5 : la ? 4 : 3; g.stroke();
      if (genre === 'axe') { g.beginPath(); g.arc(...pts[1], 6, 0, 7); g.fillStyle = c; g.fill(); }
    }
  },
  /** La poignée sous ce point de l'image. */
  sous(x, y) {
    const dans = (l) => l.reduce((r, [ax, ay], i) => { const [bx, by] = l[(i + 1) % l.length]; return (ay > y) !== (by > y) && x < ax + ((y - ay) / (by - ay)) * (bx - ax) ? !r : r; }, false);
    const loin = ({ genre, pts, devant }) => {
      if (genre === 'centre') return Math.hypot(x - pts[0][0], y - pts[0][1]) - 6;
      if (genre === 'plan') return dans(pts) ? 6 : 99;
      if (genre === 'cadre') return dans(pts) ? 0 : Math.min(...pts.map((q, i) => loinDe(x, y, q, pts[(i + 1) % 4])));
      if (genre === 'axe') return loinDe(x, y, ...pts);
      return Math.min(99, ...pts.slice(1).map((q, i) => (devant[i] || devant[i + 1] ? loinDe(x, y, pts[i], q) : 99)));
    };
    const m = this.poignees.map((q) => [loin(q), q.i]).filter(([d]) => d < 9).sort((a, b) => a[0] - b[0])[0];
    return m ? m[1] : 0;
  },

  // ---------------------------------------------------------------- le geste
  tirer(ev, i) {
    ev.preventDefault();
    const s = this.sujet(), im = $('#image').getBoundingClientRect(), v = Cameras.vue && { ...Cameras.vue, p: [...Cameras.vue.p], r: [...Cameras.vue.r] };
    if (!s || !v) return;
    const L = im.width, H = im.height, zoom = H / 2 / Math.tan(v.champ / 2 / DEG), [dx, dy, dz] = reperes(v.r), p0 = s.p, r0 = s.r, u = this.axes(s), vue = droit(p0.map((x, k) => x - v.p[k]));
    const souris = (m) => [m.clientX - im.left, m.clientY - im.top], loc = (p) => { const d = p.map((x, k) => x - v.p[k]); return [sca(d, dx), sca(d, dy), sca(d, dz)]; };
    const c0 = loc(p0), centre = [L / 2 + (c0[0] / c0[1]) * zoom, H / 2 - (c0[2] / c0[1]) * zoom];
    const rayon = (m) => { const [x, y] = souris(m); return plus(plus(dy, dx, (x - L / 2) / zoom), dz, -(y - H / 2) / zoom); };
    const surPlan = (m, n) => { const d = rayon(m), w = sca(p0.map((x, k) => x - v.p[k]), n) / sca(d, n); return w > 0 && w < 3000 ? plus(v.p, d, w) : null; };
    const surAxe = (m, a) => { const d = rayon(m), w0 = p0.map((x, k) => x - v.p[k]), b = sca(a, d), c = sca(d, d), D = sca(a, w0), E = sca(d, w0), n = c - b * b, t = (b * E - c * D) / n; return n > 1e-6 && (E + b * t) > 0 && Math.abs(t) < 3000 ? t : null; };
    const pas = (x, k, oui) => (oui ? Math.round(x / k) * k : x), nb = (x, d = 2) => x.toFixed(d).replace('.', ',').replace(/^-(?=0,0*$)/, '').replace('-', '−'), nom = ['X', 'Y', 'Z'];
    let faire;
    if (i < this.XY) {
      const a = u[i - this.X], t0 = surAxe(ev, a);
      if (t0 == null) return;
      faire = (m) => { const t = surAxe(m, a); if (t == null) return; const k = pas(t - t0, 0.25, m.ctrlKey); return [plus(p0, a, k), r0, null, `${nom[i - 1]} ${k > 0 ? '+' : ''}${nb(k)} m`]; };
    } else if (i <= this.CENTRE) {
      const n = i === this.CENTRE ? dy : u[(i - this.XY + 2) % 3], q0 = surPlan(ev, n), a = u[(i - this.XY) % 3], b = u[(i - this.XY + 1) % 3];
      if (!q0) return;
      faire = (m) => {
        const q = surPlan(m, n);
        if (!q) return;
        const e = q.map((x, k) => x - q0[k]);
        if (i === this.CENTRE) { const p = p0.map((x, k) => x + pas(e[k], 0.25, m.ctrlKey)); return [p, r0, null, `${nb(ecart(p, p0))} m`]; }
        const x = pas(sca(e, a), 0.25, m.ctrlKey), y = pas(sca(e, b), 0.25, m.ctrlKey);
        return [plus(plus(p0, a, x), b, y), r0, null, `${nom[(i - this.XY) % 3]} ${nb(x)}  ${nom[(i - this.XY + 1) % 3]} ${nb(y)} m`];
      };
    } else if (i <= this.RVUE) {
      const n = i === this.RVUE ? vue.map((x) => -x) : u[i - this.RX], e = u[(i - this.RX + 1) % 3], f = u[(i - this.RX + 2) % 3], plat = i === this.RVUE || Math.abs(sca(n, vue)) < 0.2, m0 = souris(ev);
      const A = [sca(n, dx), -sca(n, dz)], la = Math.hypot(...A) || 1, T = [-A[1] / la, A[0] / la], rayon2 = Math.max(20, 0.8 * 0.343 * H / 2);
      const angle = (m) => {
        const [x, y] = souris(m);
        if (i === this.RVUE) return -Math.atan2(y - centre[1], x - centre[0]);
        if (plat) return ((x - m0[0]) * T[0] + (y - m0[1]) * T[1]) / rayon2;  // vu par la tranche : on le fait rouler
        const q = surPlan(m, n);
        return q ? Math.atan2(sca(q.map((z, k) => z - p0[k]), f), sca(q.map((z, k) => z - p0[k]), e)) : null;
      };
      let avant = angle(ev), somme = 0;
      if (avant == null) return;
      const R = reperes(r0);
      faire = (m) => {
        const a = angle(m);
        if (a == null) return;
        somme += plat && i !== this.RVUE ? a - avant : ((a - avant + 3 * Math.PI) % (2 * Math.PI)) - Math.PI; avant = a;
        const x = pas(somme, Math.PI / 12, m.ctrlKey);
        return [p0, anglesDe(R.map((q) => autour(q, n, x))), null, `${nb(x * DEG, 0)}°`];
      };
    } else {
      const d = (m) => { const [x, y] = souris(m); return Math.max(8, Math.hypot(x - centre[0], y - centre[1])); }, d0 = d(ev);
      faire = (m) => { const t = Math.min(1000, Math.max(5, pas(s.taille * d(m) / d0, 10, m.ctrlKey))); return [p0, r0, Math.round(t), `${Math.round(t)} %`]; };
    }
    this.tient = i; this.dire();
    let bouge = false;
    const dit = document.createElement('output'); dit.className = 'gizmo-dit';
    glisser(ev, (m) => {
      if (!bouge && Math.hypot(m.clientX - ev.clientX, m.clientY - ev.clientY) < 3) return;
      const x = faire(m);
      if (!x) return;
      if (!bouge) { bouge = true; $('#image').append(dit); }
      s.ecrire(x[0], x[1], x[2] ?? undefined);
      dit.textContent = x[3]; Object.assign(dit.style, { left: `${m.clientX - im.left + 18}px`, top: `${m.clientY - im.top + 14}px` });
    }, () => { dit.remove(); this.tient = 0; this.dire(); if (bouge) { Cameras.finirGeste(); s.fin(); } });
  },

  /** Dans la barre de l'image, quand quelque chose est tenu. */
  barre() {
    const s = this.sujet();
    if (!s) return '';
    const m = this.modeDe(s), non = { t: !s.tourne, g: s.taille == null };
    return `<div class="segments icones" role="group" aria-label="Outil de placement">${Object.entries(MODES_GIZMO).filter(([k]) => k !== 'g' || !non.g).map(([k, x]) => `<button class="${k === m ? 'actif' : ''}" aria-pressed="${k === m}" ${non[k] ? 'disabled' : ''} data-act="gizmoMode" data-valeur="${k}" title="${x.nom} (${x.touche})" aria-label="${x.nom}">${icone(x.ic, 17)}</button>`).join('')}</div>
      ${m === 'g' ? '' : `<button class="bt" data-act="gizmoAxes" title="${this.propre() ? 'Suit les axes de l’élément. Passer à ceux du monde (X)' : 'Suit les axes du monde. Passer à ceux de l’élément (X)'}">${icone(this.propre() ? 'cube' : 'monde2', 16)}<span>${this.propre() ? 'Ses axes' : 'Monde'}</span></button>`}`;
  },
};
