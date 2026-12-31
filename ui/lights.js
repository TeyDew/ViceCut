// Les lumières du film : celles du mode photo, posées sur leur piste, vues et déplacées dans l'image, accrochées à ce que l'on veut.
// Une lumière : { id, nom, genre, t, d, prise, sujet, sujetNom, suivi, vise, viseNom, ombre, eteinte, doux, entree, sortie, points } (t et d : secondes du
// film ; sujet : le rang de l'entrée de « Dans le film » de cette prise, -2 pour la caméra du film, ou null ; vise : le rang de ce qu'elle regarde, ou null).
// Un point, comme celui d'une caméra (cameras.js), garde aussi tous ses réglages : teinte (0 à 360), sat, force, att (0 à 100), portee, dedans, dehors, taille.
const GENRES_LUMIERE = {
  p: { nom: 'Éclairage de scène', court: 'Scène', ic: 'spot', dit: 'Lumière principale puissante', force: 40, jour: 86, portee: 30, dedans: 10, dehors: 30, taille: 0.1, cone: 85, faisceau: true },
  r: { nom: 'Réflecteur', ic: 'reflecteur', dit: 'Fait rebondir la lumière ambiante', force: 30, jour: 76, portee: 12, dedans: 45, dehors: 85, taille: 1.2, cone: 89, plate: true, teinte: 38, sat: 22 },
  f: { nom: 'Flash', ic: 'flash', dit: 'Lumière centrée sur le sujet', force: 40, jour: 84, portee: 20, dedans: 5, dehors: 40, taille: 0.1, cone: 85, faisceau: true },
  n: { nom: 'Anneau lumineux', court: 'Anneau', ic: 'anneau', dit: 'Lumière vive et douce pour portrait', force: 38, jour: 77, portee: 12, dedans: 30, dehors: 80, taille: 0.6, cone: 89, plate: true },
  b: { nom: 'Boîte à lumière', court: 'Boîte', ic: 'boite', dit: 'Pour une lumière diffuse', force: 38, jour: 77, portee: 20, dedans: 30, dehors: 80, taille: 0.75, cone: 89, plate: true, elle: true },
  a: { nom: 'Ampoule', ic: 'lumiere', dit: 'Lumière omnidirectionnelle', force: 34, jour: 78, portee: 14, dedans: 30, dehors: 60, taille: 0.1, elle: true },
};
const LUM_NOMBRES = ['teinte', 'sat', 'force', 'att', 'portee', 'dedans', 'dehors', 'taille'];
/** La couleur d'une lumière, de 0 à 1 : la tonalité et la saturation, à pleine clarté. */
function teinter(h, s) { const f = (n) => { const k = (n + h / 60) % 6; return 1 - (s / 100) * Math.max(0, Math.min(k, 4 - k, 1)); }; return [f(5), f(3), f(1)]; }
/** L'intensité, de 0 à 100 %, en puissance de dix pour le jeu : tout en bas, une lueur que l'on voit à peine, même la nuit et de tout près. */
const puissance = (f) => (f < 30 ? -2 + f * 0.17 : 1 + f * 0.07);
const couleurDe = (p) => `rgb(${teinter(p.teinte, p.sat).map((x) => Math.round(x * 255)).join()})`;

// Ce qui se pose dans la scène et ne se cale pas l'un sur l'autre. Les VFX (vfx.js) en reprennent tout ce qu'ils ne font pas autrement.
const Lumieres = {
  liste: 'lumieres', cle: 'lumiere', outil: 'lumieres', lettre: 'l', nombres: LUM_NOMBRES,
  mots: { cette: 'cette lumière', la: 'la lumière', elle: 'elle', e: 'e', sans: 'Lumière' },
  envoyees: [],
  places: new Map(),   // où est chacune à cet instant, dit par le jeu : { p, r, allumee }
  chemin: null,        // celui de la lumière choisie : { ligne, points }

  get l() { return FILM[this.liste]; },
  choisie() { return this.l.find((c) => c.id === S[this.cle]); },
  de(id) { return this.l.find((c) => c.id === id); },
  voit() { return S.voirLumieres ?? (Cameras.libre || S.outil === 'lumieres' || !!S.lumiere); },
  dedans: (c, t) => Cameras.dedans(c, t),
  /** Si elle se dessine dans l'image, comme dans le jeu (playback.h, seDessine) : dans le film, une lumière accrochée à la caméra disparaît avec celle où on l'a posée. */
  montree(c) {
    if (Cameras.libre) return this.dedans(c) || S[this.cle] === c.id;
    if (!this.dedans(c) || c.sujet !== -2) return this.dedans(c);
    const u = S.t - c.t, p = c.points.findLast((q) => q.t <= u) || c.points[0], t = c.t + Math.min(c.d - 0.01, Math.max(0, p.tc));
    return FILM.cameras.find((x) => Cameras.dedans(x, t)) === Cameras.antenne();
  },
  rang: (c, t) => Cameras.rang(c, t),

  // ---------------------------------------------------------------- ce que le jeu doit savoir
  ordre(m) {
    this.envoyees = [];
    const s = Cameras.suite(m);
    if (!s) return '';
    const n = (v, c = 3) => +(+v).toFixed(c), D = duree(), a = s.a;
    const l = FILM.lumieres.filter((c) => !c.eteinte && c.t < s.fin - 1e-6 && c.t + c.d > m.debut + 1e-6 && c.points.length).map((c) => {
      const bout = raccord(c, FILM.lumieres), la = c.prise === m.prise;
      this.envoyees.push(c.id);
      return [c.genre, n(c.t), n(bout + (bout >= D - 0.01 ? 1 : 0)), n(a(c.t)), n(a(bout)), c.sujet === -2 ? -2 : la ? c.sujet ?? -1 : -1, c.suivi || 0, la ? c.vise ?? -1 : -1, +(c.ombre !== false), n(c.entree || 0), n(c.sortie || 0), +!!c.doux].join(',')
        + [...c.points].sort((p, q) => p.t - q.t).map((p) => `/${[n(p.t, 4), n(p.tc, 4), n(p.ta, 4), n(a(c.t + p.t), 4), ...p.p.map((v) => n(v, 4)), ...p.r.map((v) => n(v, 5)),
          ...teinter(p.teinte, p.sat).map((v) => n(v)), n(puissance(p.force)), n(p.portee, 2), n(p.dedans, 1), n(p.dehors, 1), n(p.taille), n((p.att ?? 100) / 100, 2)].join()}${Courbe.ordre(p)}`).join('');
    });
    return `${n(m.debut, 4)} ${n(m.de, 4)} ${n(s.l.at(-1).a)} ${l.join(';')}`.trim();
  },
  ordreVoir() { return `${+(this.voit() && !S.nue && !S.rendu)} ${this.envoyees.indexOf(S[this.cle])}`; },
  // « <rang>,<place>,<rotation>,<allumée>;…!<chemin de la choisie>!<ses points> »
  recevoir(m) {
    const [l, ligne, points] = m.split('!'), lire = (s) => (s ? s.split('/').map((q) => q.split(',').map(Number)) : []);
    this.places.clear();
    for (const x of (l || '').split(';')) { const v = x.split(',').map(Number), id = v.length > 7 && this.envoyees[v[0]]; if (id) this.places.set(id, { p: v.slice(1, 4), r: v.slice(4, 7), allumee: !!v[7] }); }
    this.chemin = ligne ? { ligne: lire(ligne), points: lire(points) } : null;
    Cameras.tracer();
  },
  oublier() { this.places.clear(); this.chemin = null; },

  // ---------------------------------------------------------------- les points
  /** Tous les réglages à l'instant T du film : entre deux points, on est entre les deux. */
  reglagesA(c, t = S.t) {
    const l = c.points, u = t - c.t, i = l.findIndex((p) => p.t > u), r = {};
    const a = l[i < 0 ? l.length - 1 : Math.max(0, i - 1)], b = i < 0 ? a : l[i], k = a === b ? 0 : Courbe.valeur(a.courbe, (u - a.t) / (b.t - a.t));
    for (const n of this.nombres) r[n] = +(a[n] + (b[n] - a[n]) * k).toFixed(3);
    return r;
  },
  capture(c, p, r) { const n = (x, k) => +x.toFixed(k); const { tc, ta } = Cameras.capture(c, { p, r, champ: 0 }); return { tc, ta, p: p.map((x) => n(x, 4)), r: r.map((x) => n(x, 5)) }; },
  /** Met la lumière à cette place, à l'instant de la tête de lecture : le point qui est là change, sinon il en naît un (comme une caméra). */
  ecrire(c, p, r, autres = {}) {
    Cameras.commencerGeste();
    const q = c.points[this.rang(c)];
    if (Cameras.sur(c, q)) Object.assign(q, this.capture(c, p, r), autres);
    else { c.points.push({ t: +(S.t - c.t).toFixed(4), ...this.reglagesA(c), ...this.capture(c, p, r), ...Courbe.heriter(c, S.t - c.t), ...autres }); c.points.sort((a, b) => a.t - b.t); }
    garderFilm(); Lecture.regler();
  },
  async mettreIci() {
    const c = this.choisie(), v = c && await Cameras.pret() && await Cameras.pose();
    if (!v) return;
    if (!this.dedans(c)) return annoncer('Place la tête de lecture sur cette lumière.');
    this.ecrire(c, v.p, v.r); Cameras.finirGeste(); this.maj();
    annoncer(`${c.nom} éclaire d’ici.`, 'bien');
  },
  ajouterPoint() {
    const c = this.choisie(), v = c && this.places.get(c.id);
    if (!c) return;
    if (Lecture.joue) Lecture.lire();
    if (!this.dedans(c)) return annoncer(`Place la tête de lecture sur ${this.mots.cette} : le point se pose là.`);
    if (!v) return annoncer(c.eteinte ? `Allume d’abord ${this.mots.cette}.` : 'Attends que le clip soit prêt.');
    if (c.points.some((p) => Math.abs(c.t + p.t - S.t) < sousImage())) return annoncer('Il y a déjà un point ici : avance la tête de lecture.');
    modifier(() => { c.points.push({ t: +(S.t - c.t).toFixed(4), ...this.reglagesA(c), ...this.capture(c, v.p, v.r), ...Courbe.heriter(c, S.t - c.t) }); c.points.sort((a, b) => a.t - b.t); });
    majAnnuler(); this.redessiner();
    annoncer(c.points.length === 2 ? `Deuxième point posé : déplace ou règle ${this.mots.la}, ${this.mots.elle} ira de l’un à l’autre.` : 'Point posé.', 'bien');
  },
  retirerPoint() { const c = this.choisie(); if (!c || c.points.length < 2) return; modifier(() => c.points.splice(this.rang(c), 1)); majAnnuler(); this.redessiner(); },

  // ---------------------------------------------------------------- le montage
  async creer(genre, sur) {
    let sur_ = sur;
    if (!FILM.morceaux.length) return annoncer('Pose d’abord un clip dans le film.');
    if (Lecture.joue) Lecture.lire();
    if (S.t > duree() - sousImage()) return annoncer('La tête de lecture est à la fin du film : recule-la, la lumière commence où elle est.');
    const v = await Cameras.pret() && await Cameras.pose();
    if (!v) return;
    const g = GENRES_LUMIERE[genre], m = morceauA(S.t), T = S.t, s = Cameras.suite(places().find((x) => x.id === m.id)), jour = Monde.jour(m);
    // Un peu en avant, au-dessus et à gauche de l'image, tournée vers ce que l'on regarde : la place d'un éclairage de portrait.
    const [d, a] = reperes(v.r), loin = Math.min(9, Math.max(2.5, v.map || 6)), but = plus(v.p, a, loin), p = plus(plus(plus(v.p, a, loin * (genre === 'a' ? 0.65 : 0.35)), d, -loin * 0.35), [0, 0, 1], loin * 0.22), [rx, rz] = viserVers(p, but);
    if (genre === 'f' && !sur) sur_ = Cameras.sujetPar('r');  // il est fait pour ça
    const c = { id: nouveau('l'), nom: this.nomNeuf(), genre, t: T, d: Math.max(image(), s.fin - T), prise: m.prise, sujet: sur?.n ?? null, sujetNom: sur?.nom, suivi: 0, vise: sur_?.n ?? null, viseNom: sur_?.nom, ombre: genre !== 'n', eteinte: false, doux: true, entree: 0, sortie: 0, points: [] };
    c.points = [{ t: 0, teinte: g.teinte ?? 40, sat: g.sat ?? 0, force: jour ? g.jour : g.force, att: 100, portee: g.portee, dedans: g.dedans, dehors: g.dehors, taille: g.taille, ...this.capture(c, p, [rx, 0, rz]) }];
    modifier(() => { FILM.lumieres.push(c); });
    majAnnuler(); this.choisir(c.id);
    annoncer(`${g.nom} posé${g.elle ? 'e' : ''} à partir de la tête de lecture.${jour ? ' En plein jour, monte l’intensité.' : ''}`, 'bien');
  },
  choisir(id) {
    if (id && Scene.montre) Scene.montrer(null);
    Cameras.lacher(); S[this.cle] = id || null; if (id) S.choix = S.effet = null;
    this.redessiner();
  },
  redessiner() { Temps.hauteurs(); Temps.dessiner(); majGauche(); Lecture.regler(); this.maj(); garder(); },
  maj() { majFiche(); majVue(); if (S.outil === this.outil) majGauche(); Cameras.tracer(); },
  changer(f) { const c = this.choisie(); if (!c) return; modifier(() => f(c)); majAnnuler(); this.redessiner(); },
  retirer(id = S[this.cle]) {
    modifier(() => { FILM[this.liste] = this.l.filter((c) => c.id !== id); });
    if (S[this.cle] === id) S[this.cle] = null;
    majAnnuler(); this.redessiner();
  },
  nomNeuf: () => `Lumière ${1 + Math.max(0, ...FILM.lumieres.map((x) => +/^Lumière (\d+)$/.exec(x.nom)?.[1] || 0))}`,
  dupliquer() {
    const c = this.choisie(), y = { ...JSON.parse(JSON.stringify(c)), id: nouveau(this.lettre), nom: this.nomNeuf(c) };
    for (const p of y.points) p.p = plus(p.p, reperes(p.r)[0], 1);
    modifier(() => this.l.push(y)); majAnnuler(); this.choisir(y.id);
    annoncer(`${y.nom} : la copie est posée à un mètre.`, 'bien');
  },
  genre(v) { this.changer((c) => { const g = GENRES_LUMIERE[v]; c.genre = v; for (const p of c.points) Object.assign(p, { dedans: g.dedans, dehors: g.dehors, taille: g.taille }); }); },
  /** À quoi elle est accrochée : le décor, la caméra du film, ou ce qui est choisi (sinon le joueur ou son véhicule). */
  accrocher(v, n) {
    const s = v === 'sujet' ? (n != null ? Scene.entree(n) : Cameras.sujetPar('f')) : null, c = this.choisie();
    if (v === 'sujet' && !s) return annoncer('Choisis d’abord quelqu’un ou un objet dans « Dans le film ».');
    this.replacer(c); if (n != null) Scene.montrer(null);
    this.changer((q) => Object.assign(q, { sujet: v === 'camera' ? -2 : s?.n ?? null, sujetNom: s?.nom, ...(s ? { prise: Scene.clip() } : {}), ...(s && q.vise != null && q.prise !== Scene.clip() ? { vise: null } : {}) }));
    if (s) annoncer(`${c.nom} est accroché${this.mots.e} à ${s.nom}.`, 'bien');
  },
  /** Ce qui est là, le joueur et son véhicule d'abord, puis au plus près : de quoi changer de sujet sans quitter la fiche. */
  proches(c, act) {
    const t = Scene.t(), la = (Scene.listes[Scene.clip()] || []).filter((x) => Scene.la(x, t) && !x.arme && !(x.n === c.sujet && c.prise === Scene.clip()));
    const j = la.find((x) => x.joueur && !x.couche), d = (x) => (x === j ? 0 : j && x.n === j.dans ? 1 : 2);
    la.sort((a, b) => d(a) - d(b));
    const l = [...la.filter((x) => x.genre !== 2).slice(0, 6), ...la.filter((x) => x.genre === 2).slice(0, 5)];
    return l.length ? `<h3>L’accrocher à…</h3><ul class="lignes">${l.map((x) => `<li><button data-act="${act}" data-valeur="${x.n}">${icone(x.genre === 1 ? 'voiture' : x.genre === 2 ? 'cube' : x.bete ? 'patte' : 'personne', 16)}<span>${echapper(x.nom)}${x.detail ? `<small>${echapper(x.detail)}</small>` : ''}</span></button></li>`).join('')}</ul>` : '';
  },
  viser(v, n) {
    const s = v ? (n != null ? Scene.entree(n) : Cameras.sujetPar('r')) : null, c = this.choisie();
    if (v && !s) return annoncer('Choisis d’abord quoi éclairer dans « Dans le film ».');
    this.replacer(c); if (n != null) Scene.montrer(null);
    this.changer((q) => Object.assign(q, { vise: s?.n ?? null, viseNom: s?.nom, ...(s ? { prise: Scene.clip(), ...(q.prise !== Scene.clip() && q.sujet >= 0 ? { sujet: null } : {}) } : {}) }));
  },
  /** Avant de changer d'attache : une lumière à un seul point reste où on la voit. */
  replacer(c) { const v = this.places.get(c?.id); if (v && c.points.length === 1 && this.dedans(c)) Object.assign(c.points[0], this.capture(c, v.p, v.r)); },
  couperIci() {
    const c = this.choisie(), k = S.t - c.t;
    if (k < sousImage() || c.d - k < sousImage()) return annoncer(`Place la tête de lecture au milieu de ${c.nom} pour la couper.`);
    const [x, y] = this.couper(c, k);
    modifier(() => { FILM[this.liste] = this.l.flatMap((q) => (q.id === c.id ? [x, y] : [q])); });
    majAnnuler(); this.choisir(y.id);
    annoncer(`${c.nom} est coupé${this.mots.e} en deux.`, 'bien');
  },
  couper(c, k) { const [x, y] = Cameras.couper(c, k); return [{ ...x, entree: Math.min(c.entree || 0, k), sortie: 0 }, { ...y, id: nouveau(this.lettre), entree: 0, sortie: Math.min(c.sortie || 0, c.d - k) }]; },

  // ---------------------------------------------------------------- sur la table de montage
  rangees() { return Effets.empiler(this.l); },
  /** Ses points, sur son bloc. */
  pointsBloc(c, l, r, k) { return c.points.length > 1 ? c.points.map((q, i) => (q.t >= -1e-3 && q.t <= c.d + 1e-3 ? `<i class="pt ${S[this.cle] === c.id && i === r ? 'vise' : ''}" data-rang-point="${i}" style="left:${Math.min(l - 5, Math.max(5, q.t * k)).toFixed(1)}px"></i>` : '')).join('') : ''; },
  hauteur() { return Math.max(38, this.rangees().n * Temps.haut(26) + 6); },
  bloc(c, rang, x, k) {
    const l = Temps.large(c.d * k), g = GENRES_LUMIERE[c.genre], r = this.rang(c), p = (v) => Math.min(100, (v / c.d) * 100);
    if (S.lumiere === c.id) this.rangIci = r;
    return `<button class="bloc effet lumiere ${S.lumiere === c.id ? 'choisi' : ''} ${c.eteinte ? 'eteinte' : ''} ${Temps.mince(l)}" data-lumiere="${c.id}" title="${echapper(c.nom)}, ${g.nom.toLowerCase()}" style="left:${x}px;width:${l}px;top:${3 + rang * Temps.haut(26)}px;height:${Temps.haut(26) - 2}px;--lueur:${couleurDe(c.points[r])}">
      ${c.entree ? `<i class="fondu" style="width:${p(c.entree)}%"></i>` : ''}${c.sortie ? `<i class="fondu s" style="width:${p(c.sortie)}%"></i>` : ''}
      ${l > 40 ? '<b class="pastille"></b>' : ''}<span>${echapper(c.nom)}</span>${l > 170 ? `<small>${g.nom}${c.sujet >= 0 && c.sujetNom ? `, ${echapper(c.sujetNom)}` : c.sujet === -2 ? ', caméra' : ''}</small>` : ''}
      ${l > 13 ? this.pointsBloc(c, l, r, k) : ''}<u data-bord="g"></u><u data-bord="d"></u></button>`;
  },
  battre() {
    const s = this.choisie(), r = s ? this.rang(s) : -1;
    if (s && r !== this.rangIci && !Cameras.tenu) { this.rangIci = r; document.querySelectorAll(`.bloc.${this.cle}.choisi .pt`).forEach((e) => e.classList.toggle('vise', +e.dataset.rangPoint === r)); if (!Lecture.joue && !Scene.choisie()) majFiche(); }
  },

  // ---------------------------------------------------------------- dessinées dans l'image
  /** Le chemin et les points de la choisie. */
  cheminer({ g, corps, vers, cibles }, c) {
    const ROSE = '#ff8db7', ici = c.points[this.rang(c)];
    if (!this.chemin || c.points.length < 2) return;
    corps(this.chemin.ligne, ROSE, 2.5);
    this.chemin.points.forEach((p, i) => {
      const s = vers(p), la = c.points[i] === ici, x = la ? 8 : 6;
      if (!s || !Cameras.vus(c).includes(i)) return;
      g.beginPath(); g.moveTo(s[0], s[1] - x); g.lineTo(s[0] + x, s[1]); g.lineTo(s[0], s[1] + x); g.lineTo(s[0] - x, s[1]); g.closePath(); g.fillStyle = la ? '#fff' : ROSE; g.fill(); g.lineWidth = 2; g.strokeStyle = '#000b'; g.stroke();
      cibles.push({ quoi: 'point', par: this, id: c.id, i, x: s[0] - 10, y: s[1] - 10, l: 20, h: 20 });
    });
  },
  /** O : de quoi dessiner dans le monde, prêté par Cameras.tracer. */
  tracer(outils) {
    const { g, ligne, corps, vers, loc, zoom, v, L, H, cibles } = outils, ROSE = '#ff8db7';
    for (const c of FILM.lumieres) {
      const o = this.places.get(c.id), choisie = S.lumiere === c.id;
      if (!o || !this.montree(c)) continue;
      const R = this.reglagesA(c), couleur = couleurDe(R), genre = GENRES_LUMIERE[c.genre], [a, b, h] = reperes(o.r), loin = ecart(o.p, v.p), e = vers(o.p);
      if (choisie) this.cheminer(outils, c);
      if (loin < 0.3) continue;
      const rond = (centre, rayon) => Array.from({ length: 25 }, (_, i) => plus(plus(centre, a, Math.cos(i * Math.PI / 12) * rayon), h, Math.sin(i * Math.PI / 12) * rayon)), trait = c.eteinte || !o.allumee ? '#ffffff90' : couleur;
      const T = Math.max(0.12, R.taille / 2);
      if (Cameras.natif) ; else if (genre.faisceau) {
        const s = Math.min(R.portee, Math.max(0.5, loin * 0.22)), x = Math.tan(Math.min(70, R.dehors) / DEG) * s, bout = rond(plus(o.p, b, s), x);
        ligne(bout, trait, choisie ? 2.5 : 1.5); for (const i of [0, 6, 12, 18]) ligne([o.p, bout[i]], trait, 1.5);
      } else if (genre.plate) {
        if (c.genre === 'n') { ligne(rond(o.p, T), trait, choisie ? 3 : 2); ligne(rond(o.p, T * 0.7), trait, 1.5); }
        else { const coin = (x, y) => plus(plus(o.p, a, x * T), h, y * T); ligne([coin(-1, -1), coin(1, -1), coin(1, 1), coin(-1, 1), coin(-1, -1)], trait, choisie ? 3 : 2); }
        ligne([o.p, plus(o.p, b, Math.max(0.4, loin * 0.12))], trait, 1.5);
      } else if (choisie) ligne(rond(o.p, Math.min(R.portee, 0.35)), trait, 1.5);
      if (!e || e[0] < -40 || e[0] > L + 40 || e[1] < -30 || e[1] > H + 30) continue;
      const bas = Cameras.natif ? 0.25 * Cameras.echelle(loin) * zoom / loin : 0;  // la moitié de la lampe
      if (!Cameras.natif) { g.beginPath(); g.arc(e[0], e[1], choisie ? 9 : 7, 0, 7); g.fillStyle = c.eteinte ? '#444' : couleur; g.fill(); g.lineWidth = choisie ? 3 : 2; g.strokeStyle = choisie ? ROSE : '#000c'; g.stroke(); }
      g.font = '400 13.5px Outfit, "Segoe UI", sans-serif'; g.textBaseline = 'middle';
      const w = g.measureText(Langue.dire(c.nom)).width + 18, x = Math.min(L - w - 4, Math.max(4, e[0] - w / 2)), y = Math.min(H - 30, Math.max(4, e[1] + 16 + bas));
      g.beginPath(); g.roundRect(x, y, w, 25, 2); g.fillStyle = choisie ? ROSE : '#1b1b26eb'; g.fill(); g.fillStyle = choisie ? '#15151c' : '#fff'; g.fillText(Langue.dire(c.nom), x + 9, y + 13);
      if (!Cameras.natif) cibles.push({ quoi: 'lumiere', par: this, id: c.id, x, y, l: w, h: 25 });
      cibles.push({ quoi: 'lumiere', par: this, id: c.id, x: e[0] - 11 - bas, y: e[1] - 11 - bas, l: 22 + 2 * bas, h: 22 + 2 * bas });
      if (!choisie || !this.dedans(c) || Lecture.joue) continue;
      // Le bout du faisceau : le tirer tourne la lumière.
      if (c.genre !== 'a' && c.vise == null && Gizmo.mode() !== 't' && !Gizmo.tient) {
        const E = Cameras.echelle(loin), but = plus(o.p, b, Cameras.natif ? Math.min(2.7 * E, Math.max(1.2 * E, R.portee)) : Math.max(0.8, Math.min(R.portee, loin * 0.45))), f = vers(but);  // overlay.h, poignee
        if (!f) continue;
        if (!Cameras.natif) corps([o.p, plus(o.p, b, R.portee)], '#ffffffb0', 1.5, [3, 6]);
        g.beginPath(); g.arc(f[0], f[1], 9, 0, 7); g.lineWidth = 5; g.strokeStyle = '#000b'; g.stroke(); g.lineWidth = 2.5; g.strokeStyle = '#fff'; g.stroke(); g.beginPath(); g.arc(f[0], f[1], 2.5, 0, 7); g.fillStyle = '#fff'; g.fill();
        cibles.push({ quoi: 'axe', but: true, par: this, id: c.id, profond: loc(but)[1], zoom, L, H, x: f[0] - 13, y: f[1] - 13, l: 26, h: 26 });
      }
    }
  },
  /** Un clic dans l'image sur une lumière, un de ses points ou le bout de son faisceau. */
  clic(ev, x) {
    ev.preventDefault();
    const c = this.de(x.id), o = this.places.get(x.id);
    if (!c) return;
    if (x.quoi !== 'axe') {
      if (S[this.cle] !== c.id) this.choisir(c.id);
      if (x.quoi === 'point') Cameras.allerPoint(c, x.i); else if (!this.dedans(c)) Temps.aller(Cameras.pres(c));
      return;
    }
    const p0 = [...o.p], r0 = [...o.r], v = Cameras.vue, [d, a, h] = reperes(v.r), im = $('#image').getBoundingClientRect(), k = x.profond / x.zoom;
    glisser(ev, (m) => {
      const t = plus(plus(plus(v.p, a, x.profond), d, (m.clientX - im.left - x.L / 2) * k), h, -(m.clientY - im.top - x.H / 2) * k), [rx, rz] = viserVers(p0, t);
      this.ecrire(c, p0, [rx, r0[1], rz]);
    }, () => Cameras.finirGeste());
  },

  // ---------------------------------------------------------------- les panneaux
  panneau() {
    const vide = !FILM.morceaux.length, l = [...FILM.lumieres].sort((a, b) => a.t - b.t);
    return [vide ? 'Pose d’abord un clip dans le film' : 'Une lumière commence à la tête de lecture', `
      <div class="cartes">${Object.entries(GENRES_LUMIERE).map(([id, x]) => `<button class="carte simple" data-act="creerLumiere" data-valeur="${id}" ${vide ? 'disabled' : ''}>${icone(x.ic, 20)}<b>${x.nom}</b><small>${x.dit}</small></button>`).join('')}</div>
      <h3>Dans l’image</h3>${bascule('Voir les lumières', 'voirLumieres', this.voit())}
      <p class="aide">La lumière choisie se déplace (G) et se tourne (R) avec les poignées posées dessus. Le rond au bout du faisceau la dirige.</p>
      <h3>Lumières du film</h3>${l.length ? `<ul class="lignes">${l.map((c) => `<li><button class="${S.lumiere === c.id ? 'actif' : ''}" data-act="choisirLumiere" data-valeur="${c.id}"><b class="pastille" style="--lueur:${couleurDe(c.points[this.rang(c)])}"></b><span>${echapper(c.nom)}${c.eteinte ? '<em>éteinte</em>' : ''}</span><time>${Temps.code(c.t)}</time></button></li>`).join('')}</ul>`
        : '<p class="aide">Aucune : le film garde la lumière du jeu.</p>'}`];
  },
  CURSEURS: {
    teinte: { nom: 'Tonalité', dit: (p) => `${Math.round(p.teinte)}°`, min: 0, max: 360, sur: 'teinte' },
    sat: { nom: 'Saturation', dit: (p) => `${Math.round(p.sat)} %`, min: 0, max: 100 },
    force: { nom: 'Intensité', dit: (p) => `${Math.round(p.force)} %`, min: 0, max: 100 },
    portee: { nom: 'Portée', dit_: 'Jusqu’où elle éclaire : le trait qui en sort dans l’image a cette longueur', dit: (p) => Cameras.metres(p.portee), min: 0, max: 100, de: (p) => Math.round(Math.log(p.portee) / Math.log(150) * 100), met: (p, v) => { p.portee = +(150 ** (v / 100)).toFixed(2); } },
    att: { nom: 'Atténuation', dit: (p) => `${Math.round(p.att)} %`, min: 0, max: 100, dit_: 'Bord net à gauche, bord doux à droite' },
    taille: { nom: 'Taille', dit: (p) => Cameras.metres(p.taille), min: 10, max: 400, de: (p) => p.taille * 100, met: (p, v) => { p.taille = v / 100; } },
    dedans: { nom: 'Angle intérieur', dit_: 'Le cœur du faisceau, en pleine lumière', dit: (p) => `${Math.round(p.dedans * 2)}°`, min: 1, max: 88, met: (p, v) => { p.dedans = v; p.dehors = Math.max(p.dehors, v + 1); } },
    dehors: { nom: 'Angle extérieur', dit_: 'Le bord du faisceau, où la lumière s’arrête', dit: (p) => `${Math.round(p.dehors * 2)}°`, min: 2, max: 89, met: (p, v) => { p.dehors = v; p.dedans = Math.min(p.dedans, v - 1); } },
    cap: { nom: 'Direction', de: (p) => Math.round(p.r[2] * DEG), dit: (p) => `${Math.round(p.r[2] * DEG)}°`.replace('-', '−'), min: -180, max: 180, met: (p, v) => { p.r = [p.r[0], p.r[1], v / DEG]; } },
    pente: { nom: 'Inclinaison', de: (p) => Math.round(p.r[0] * DEG), dit: (p) => `${Math.round(p.r[0] * DEG)}°`.replace('-', '−'), min: -89, max: 89, met: (p, v) => { p.r = [v / DEG, p.r[1], p.r[2]]; } },
    pivot: { nom: 'Faire pivoter', de: (p) => Math.round(p.r[1] * DEG), dit: (p) => `${Math.round(p.r[1] * DEG)}°`.replace('-', '−'), min: -90, max: 90, met: (p, v) => { p.r = [p.r[0], v / DEG, p.r[2]]; } },
    entree: { nom: 'S’allume en', lum: true, de: (c) => Math.round((c.entree || 0) * 10), dit: (c) => Temps.court(c.entree || 0), min: 0, max: 50, met: (c, v) => { c.entree = Math.min(v / 10, c.d - (c.sortie || 0)); } },
    sortie: { nom: 'S’éteint en', lum: true, de: (c) => Math.round((c.sortie || 0) * 10), dit: (c) => Temps.court(c.sortie || 0), min: 0, max: 50, met: (c, v) => { c.sortie = Math.min(v / 10, c.d - (c.entree || 0)); } },
  },
  curseur(cle, c, p) {
    const x = this.CURSEURS[cle], q = x.lum ? c : p;
    return `<label class="reglage" title="${x.dit_ || ''}"><span>${x.nom}</span><output>${x.dit(q)}</output><input type="range" class="${x.min < 0 ? 'deux-sens' : ''} ${x.sur || ''}" min="${x.min}" max="${x.max}" value="${x.de ? x.de(q) : Math.round(q[cle])}" data-${this.cle}-reglage="${cle}" aria-label="${x.nom}"></label>`;
  },
  fiche(c) {
    const g = GENRES_LUMIERE[c.genre], p = c.points[this.rang(c)], k = (...l) => l.map((x) => this.curseur(x, c, p)).join(''), m = morceauA(Math.max(c.t, Math.min(S.t, c.t + c.d - 0.01)));
    const etranger = m && m.prise !== c.prise && (c.sujet >= 0 && c.sujet != null || c.vise != null), autre = 'Pour un autre objet, véhicule ou personnage, clique-le dans « Dans le film ».';
    const corps = {
      lumiere: () => `<div class="puces trois">${Object.entries(GENRES_LUMIERE).map(([id, x]) => `<button class="puce ${c.genre === id ? 'actif' : ''}" aria-pressed="${c.genre === id}" title="${x.nom}" data-act="genreLumiere" data-valeur="${id}">${icone(x.ic, 15)}${x.court || x.nom}</button>`).join('')}</div>
        ${k('teinte', 'sat', 'force', 'portee')}${g.faisceau ? k('att') : ''}${g.plate ? k('taille') : ''}${g.cone ? k('dedans', 'dehors') : ''}
        <div class="paire">${bascule('Allumée', 'lumAllumee', !c.eteinte)}${bascule('Ombres', 'lumOmbre', c.ombre !== false)}</div>`,
      place: () => `${choixFiche('Accrochée', 'accrocherLumiere', c.sujet == null ? 'rien' : c.sujet === -2 ? 'camera' : 'sujet', [['rien', 'Au décor'], ['camera', 'Caméra'], ['sujet', 'Sujet']], autre)}
        ${c.sujet >= 0 && c.sujet != null ? `<dl class="faits"><dt>Son sujet</dt><dd>${echapper(c.sujetNom || 'personne')}</dd></dl>${choixFiche('Elle suit', 'suiviLumiere', String(c.suivi || 0), [['0', 'Tout'], ['1', 'Direction'], ['2', 'Place']])}` : ''}
        ${c.genre === 'a' ? '' : `${choixFiche('Tournée', 'viserLumiere', c.vise == null ? '' : '1', [['', 'Librement'], ['1', 'Vers un sujet']], autre)}${c.vise == null ? k('cap', 'pente') : `<dl class="faits"><dt>Éclaire</dt><dd>${echapper(c.viseNom || 'personne')}</dd></dl>`}${g.plate ? k('pivot') : ''}`}
        ${etranger ? '<p class="aide tard">Son sujet n’est pas dans ce clip : ici, elle reste sur place.</p>' : ''}`,
      mouvement: () => `${k('entree', 'sortie')}
        ${c.points.length > 1 && (!c.points[0].courbe || !c.points.at(-2).courbe) ? bascule('Bouts en douceur', 'lumDoux', c.doux, 'En allure fluide, elle démarre et s’arrête doucement au premier et au dernier point.') : ''}
        ${Courbe.section(c) || '<p class="aide">Ajoute un deuxième point pour la faire bouger ou changer de couleur.</p>'}`,
    };
    if (!corps[S.onglets.lumiere]) S.onglets.lumiere = 'lumiere';
    return `${teteFiche({ signe: `<b class="pastille grande" style="--lueur:${couleurDe(p)}"></b>`, titre: echapper(c.nom), nom: 'nom-lumiere', dessous: `${Temps.code(c.t)} à ${Temps.code(c.t + c.d)}`, fermer: 'data-act="choisirLumiere" data-valeur=""', actes: [['copie', 'Dupliquer', 'dupliquerLumiere'], ['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ['poubelle', 'Supprimer (Suppr)', 'retirerLumiere']] })}
      <div class="p-haut"><button class="bt large" data-act="lumiereIci" title="La lumière prend la place de ton regard">${icone('deplacer')}Mettre là d’où je regarde</button>
      ${rangeePoints(c, 'Pour la faire bouger ou changer de couleur : avance la tête de lecture, ajoute un point avec +, puis déplace ou règle la lumière.')}
      ${onglets('lumiere', [['lumiere', 'Lumière'], ['place', 'Place'], ['mouvement', 'Mouvement']])}</div>
      <div class="p-corps">${corps[S.onglets.lumiere]()}</div>`;
  },
  /** Dans la fiche de quelqu'un ou de quelque chose : de quoi l'éclairer. */
  pour(x) {
    const c = this.choisie(), b = (nom, act) => `<button class="bt large" data-act="${act}" data-valeur="${x.n}">${icone('lumiere')}${nom}</button>`;
    return section('o-lumiere', 'Éclairer', `<div class="puces deux">${Object.entries(GENRES_LUMIERE).map(([id, g]) => `<button class="puce" data-act="lumierePour" data-valeur="${id} ${x.n}" title="Nouvelle lumière accrochée à ${echapper(x.nom)} et tournée vers lui">${icone(g.ic, 16)}${g.nom}</button>`).join('')}</div>
      ${c ? `<div class="actions">${b(`Y accrocher ${echapper(c.nom)}`, 'accrocherA')}${c.genre === 'a' ? '' : b(`Tourner ${echapper(c.nom)} vers lui`, 'viserVersLui')}</div>` : ''}`);
  },
  brancher() {
    const reglage = `${this.cle}Reglage`;
    // Sur la table de montage.
    addEventListener('pointerdown', (ev) => {
      const b = ev.target.closest?.(`[data-${this.cle}]`);
      if (!b || ev.button !== 0) return;
      const id = b.dataset[this.cle], bord = ev.target.dataset.bord, i = ev.target.dataset.rangPoint, c0 = JSON.parse(JSON.stringify(this.de(id))), x0 = ev.clientX, avant = photoFilm();
      let bouge = false;
      if (Lecture.joue) Lecture.lire();
      this.choisir(id);
      const bords = [0, S.t, ...places().map((m) => m.fin), ...FILM.reperes.map((r) => r.t), ...Musique.aimants(), ...[...FILM.cameras, ...FILM.lumieres, ...FILM.vfx].filter((c) => c.id !== id).flatMap((c) => [c.t, c.t + c.d])], entre = (a, v, z) => Math.min(z, Math.max(a, v));
      const colle = (t) => { const p = S.aimant ? bords.reduce((a, c) => (Math.abs(c - t) < Math.abs(a - t) ? c : a)) : t; return Math.abs(p - t) * Temps.pps() < 7 ? p : t; };
      glisser(ev, (m) => {
        const dt = (m.clientX - x0) / Temps.pps(), c = this.de(id), D = duree();
        if (!c || (!bouge && Math.abs(m.clientX - x0) < 4)) return;
        bouge = Cameras.tenu = true;
        if (i != null) { const l = c0.points; c.points[+i].t = entre(+i > 0 ? l[+i - 1].t + image() : 0, colle(c0.t + l[+i].t + dt) - c0.t, +i < l.length - 1 ? l[+i + 1].t - image() : c0.d); }
        else if (bord === 'g') { const t = entre(0, colle(c0.t + dt), c0.t + c0.d - image()), k = t - c0.t; Object.assign(c, { t, d: c0.d - k, points: Cameras.reculer(c0.points, k) }); }
        else if (bord === 'd') c.d = entre(c0.t + image(), colle(c0.t + c0.d + dt), D) - c0.t;
        else { const g = colle(c0.t + dt), d = colle(c0.t + dt + c0.d) - c0.d; c.t = Math.max(0, Math.min(D - c0.d, Math.abs(d - c0.t - dt) > 1e-6 && Math.abs(g - c0.t - dt) < 1e-6 ? d : g)); }
        c.entree = Math.min(c.entree || 0, c.d); c.sortie = Math.min(c.sortie || 0, c.d - c.entree);
        Temps.hauteurs(); Temps.dessiner(); Lecture.regler();
      }, () => {
        Cameras.tenu = false;
        if (bouge) { passe.push(avant); futur.length = 0; garderFilm(); majAnnuler(); this.redessiner(); } else if (i != null) Cameras.allerPoint(this.de(id), +i);
      });
    });
    // Les réglages : un geste ne fait qu'une étape d'« Annuler », et la tête de lecture va sur le point que l'on règle.
    addEventListener('pointerdown', (ev) => {
      const cle = ev.target.dataset?.[reglage], c = this.choisie();
      if (!cle || !c || this.CURSEURS[cle].lum || Lecture.joue || c.points.length < 2) return;
      const t = c.t + c.points[this.rang(c)].t;
      if (Math.abs(t - S.t) > 0.02) { Cameras.tenu = true; Temps.aller(Math.min(c.t + c.d - 1 / ips(), Math.max(c.t, t))); }
    });
    addEventListener('input', (ev) => {
      const cle = ev.target.dataset?.[reglage], c = this.choisie();
      if (ev.target.id === `nom-${this.cle}` && c) { Cameras.commencerGeste(); c.nom = ev.target.value.trim() || this.mots.sans; garderFilm(); Temps.dessiner(); return Cameras.tracer(); }
      if (!cle || !c) return;
      Cameras.commencerGeste(); Cameras.tenu = true;
      const x = this.CURSEURS[cle], p = x.lum ? c : c.points[this.rang(c)];
      let v = +ev.target.value;
      if (x.min < 0 && Math.abs(v) < 2) v = 0;
      if (x.met) x.met(p, v); else p[cle] = v;
      // Une couleur choisie sur une lumière blanche ne se verrait pas.
      if (cle === 'teinte' && p.sat < 5) { p.sat = 60; const s = $(`[data-${this.cle}-reglage=sat]`); if (s) { s.value = 60; s.previousElementSibling.textContent = '60 %'; Effets.remplir(s); } }
      for (const n of ['dedans', 'dehors']) { const s = n !== cle && ['dedans', 'dehors'].includes(cle) && $(`[data-lumiere-reglage=${n}]`); if (s) { s.value = p[n]; s.previousElementSibling.textContent = this.CURSEURS[n].dit(p); Effets.remplir(s); } }
      ev.target.previousElementSibling.textContent = x.dit(p); $('#fiche .pastille')?.style.setProperty('--lueur', couleurDe(c.points[this.rang(c)]));
      Effets.remplir(ev.target); garderFilm(); Lecture.regler();
    });
    addEventListener('change', (ev) => { if (ev.target.dataset?.[reglage] || ev.target.id === `nom-${this.cle}`) { Cameras.tenu = false; Cameras.finirGeste(); this.maj(); majGauche(); } });
  },
  BASCULES: {
    voirLumieres: (v) => { S.voirLumieres = v; Lecture.regler(); Lumieres.maj(); garder(); },
    lumAllumee: (v) => Lumieres.changer((c) => { c.eteinte = !v; }),
    lumOmbre: (v) => Lumieres.changer((c) => { c.ombre = v; }),
    lumDoux: (v) => Lumieres.changer((c) => { c.doux = v; }),
  },
};
