// Les musiques du film, et leurs basses. Le programme les décode une fois (video/music.h) dans mods\vicecut\musiques : <f>.wav, que la page joue et que
// l'export mélange, et <f>.json, sa forme et l'instant de chaque basse.
// Un son du film : { id, f, nom, t, de, d, force, entree, sortie, sens, un, phase } ; t : où il commence dans le film ; de : l'instant de la musique qui y
// tombe ; d : ce que l'on en garde (il s'arrête avec le film) ; sens : la sensibilité ; un et phase : une basse sur un, à partir de laquelle ;
// marques : celles posées à la main, au temps de la musique ; otees : les basses retirées une à une ; auto : false quand elles sont toutes supprimées.
// FILM.voix : le volume du son des clips, de 0 à 100.
const Musique = {
  get HAUT() { return Temps.haut(46); },
  banque: [],            // ce qui est déjà importé : { f, nom, duree }
  prepare: null,         // le nom du fichier en cours de lecture
  analyses: new Map(),   // f -> { duree, parS, forme, graves, basses }, undefined pendant qu'elle arrive, null si le fichier n'est plus là
  de: (id) => FILM.sons.find((s) => s.id === id),
  choisie() { return S.son ? this.de(S.son) : undefined; },
  /** Ce qu'on en entend : un son qui dépasse le film s'arrête avec lui. */
  longueur: (s) => Math.max(0, Math.min(s.d, Temps.long() - s.t)),
  rangees: () => Effets.empiler(FILM.sons.map((s) => ({ ...s, d: Musique.longueur(s) }))),
  hauteur() { return FILM.sons.length ? this.rangees().n * this.HAUT : 34; },

  // ------------------------------------------------------------ les basses
  analyse(f) {
    if (!this.analyses.has(f)) {
      this.analyses.set(f, undefined);
      const la = (a) => { this.analyses.set(f, a); if (S.editeur) { Temps.dessiner(); if (S.son) majFiche(); } };
      const octets = (t) => Uint8Array.from(atob(t), (c) => c.charCodeAt(0));
      (hote.reel ? fetch(`https://musiques.example/${f}.json`).then((r) => { if (!r.ok) throw r.status; return r.json(); }) : FausseMusique.analyse(f))
        .then((a) => la({ ...a, forme: octets(a.forme), graves: octets(a.graves) }), (e) => { hote.envoyer({ t: 'log', m: `musique ${f} illisible : ${e}` }); la(null); });
    }
    return this.analyses.get(f);
  },
  seuil: (s) => 0.9 - 0.008 * (s.sens ?? 60),
  /** Les marques de toute la musique, à son temps à elle : [instant, force, posée à la main]. */
  gardees(s) {
    const a = this.analyse(s.f), m = this.seuil(s), un = s.un || 1, sans = s.otees || [];
    const l = s.auto === false ? [] : (a?.basses || []).filter((b) => b[1] >= m).filter((_, i) => i % un === (s.phase || 0) % un).filter((b) => !sans.includes(b[0]));
    return s.marques?.length ? [...l, ...s.marques.map((t) => [t, 1, true])].sort((x, y) => x[0] - y[0]) : l;
  },
  /** Celles que l'on entend, au temps du film. */
  basses(s) { const fin = s.de + this.longueur(s); return this.gardees(s).filter(([t]) => t >= s.de - 0.001 && t < fin).map(([t, force, main]) => ({ t: s.t + t - s.de, force, main, de: t })); },
  /** Sur l'image du film la plus proche : les bords et la tête de lecture s'y aimantent. */
  image: (t) => Math.round(t * ips()) / ips(),
  temps(l = FILM.sons) { return [...new Set(l.flatMap((s) => this.basses(s)).map((b) => this.image(b.t)))].sort((a, b) => a - b); },
  /** On ne s'aimante pas à ce que l'on ne voit pas. */
  montrees: () => S.bascules.rythme ?? globalThis.localStorage?.getItem('rythme') !== '0',
  aimants() { return this.montrees() ? this.temps() : []; },
  montrer(oui) {
    S.bascules.rythme = oui; globalThis.localStorage?.setItem('rythme', oui ? '1' : '0'); garder();
    const b = document.getElementById('t-rythme'); if (b) b.outerHTML = this.oeil();
    Temps.dessiner(); majFiche();
  },
  oeil() { const o = this.montrees(), dit = o ? 'Masquer les marques de rythme' : 'Montrer les marques de rythme'; return `<button class="bt nu petit ${o ? 'actif' : ''}" id="t-rythme" title="${dit}" aria-label="${dit}" aria-pressed="${o}" data-act="montrerRythme">${icone('oeil', 15)}</button>`; },
  /** La musique à l'instant T : celle qui est choisie d'abord. */
  sous(t) { const l = FILM.sons.filter((s) => t >= s.t - 1e-3 && t < s.t + this.longueur(s)); return l.find((s) => s.id === S.son) || l.at(-1); },
  marqueA(s, t, tol = 0.5 / ips() + 1e-6) { return s && this.basses(s).filter((b) => Math.abs(this.image(b.t) - t) <= tol).sort((x, y) => Math.abs(x.t - t) - Math.abs(y.t - t))[0]; },
  /** Pose une marque, ou retire celle qui y est. Pendant la lecture, elle tombe où l'on tape et ne retire rien : on bat la mesure. */
  marquer(t = S.t, s = this.sous(t), tol) {
    const bat = Lecture.joue && this.cale && tol == null;
    if (bat) t = this.position() - (this.ctx.outputLatency || 0) * this.cale.allure;
    if (!s) return annoncer(FILM.sons.length ? 'Place la tête de lecture sur la musique pour y poser une marque.' : 'Importe d’abord une musique.');
    const la = this.marqueA(s, t, bat ? 0.06 : tol);
    if (bat && la) return;
    modifier(() => {
      if (!la) s.marques = [...(s.marques || []), +Math.max(s.de, this.image(t) - s.t + s.de).toFixed(5)];
      else if (la.main) s.marques = s.marques.filter((x) => x !== la.de);
      else s.otees = [...(s.otees || []), la.de];
    });
    majAnnuler();
    if (!this.montrees()) this.montrer(true); else { Temps.dessiner(); if (S.son) majFiche(); }
  },
  effacer() {
    const s = this.choisie(); if (!s) return;
    modifier(() => { s.auto = false; s.marques = []; s.otees = []; });
    majAnnuler(); this.redessiner(); annoncer('Toutes les marques de cette musique sont supprimées. Ctrl+Z pour revenir.', 'bien');
  },
  retrouver() { const s = this.choisie(); if (!s) return; modifier(() => { s.auto = true; s.otees = []; }); majAnnuler(); this.redessiner(); },
  RIEN: 'Aucune marque de rythme : monte la sensibilité, ou pose-les à la main avec N.',
  aller(sens) {
    const l = this.temps();
    if (!l.length) return annoncer(FILM.sons.length ? this.RIEN : 'Importe d’abord une musique : ses basses se repèrent toutes seules.');
    const t = sens > 0 ? l.find((x) => x > S.t + 0.002) : l.filter((x) => x < S.t - 0.002).at(-1);
    if (t != null) { if (Lecture.joue) Lecture.lire(); Temps.aller(t); if (S.son) majFiche(); }
  },

  // ------------------------------------------------------------ caler le montage
  /** Chaque coupe va sur la basse la plus proche, à moins de trois quarts de seconde : le morceau d'avant s'allonge ou se raccourcit. Ce qui est posé dessus
   *  (caméras, lumières, effets, repères) garde l'instant de la prise où il était, puis les bords des caméras vont sur les basses à leur tour. */
  caler() {
    const B = this.temps(), pres = (t, l = B) => l.filter((b) => Math.abs(b - t) < 0.75).sort((a, b) => Math.abs(a - t) - Math.abs(b - t));
    if (!B.length) return annoncer(this.RIEN);
    const avant = places(), photo = photoFilm();
    let clips = 0, cameras = 0;
    modifier(() => {
      const l = FILM.morceaux;
      for (let i = 0, debut = 0; i < l.length - 1; i++) {
        const m = l[i], n = l[i + 1], T = debut + Vitesse.duree(m), suite = n.prise === m.prise && Math.abs(n.de - m.a) < 0.01, tout = { ...m, a: suite ? n.a - 0.1 : prise(m.prise)?.duree ?? m.a };
        for (const b of pres(T)) {
          if (b - debut < 0.1) continue;
          const a = Vitesse.prise(tout, b - debut);
          if (a > tout.a + 1e-6 || a < m.de + 0.05) continue;
          if (Math.abs(b - T) > 1e-3) { clips++; m.a = a; if (suite) n.de = a; }
          break;
        }
        debut += Vitesse.duree(m);
      }
      if (clips) this.replacer(avant);
      cameras = this.calerCameras(pres);
    });
    if (photoFilm() === photo) { passe.pop(); return annoncer('Tes coupes sont déjà sur le rythme.', 'bien'); }
    const dit = [[clips, 'coupe'], [cameras, 'caméra']].filter(([n]) => n).map(([n, nom]) => `${n} ${nom}${n > 1 ? 's' : ''}`).join(' et ');
    majFilm(); annoncer(`${dit || 'Le montage'} sur le rythme. Ctrl+Z pour revenir.`, 'bien');
  },
  /** Les coupes ont bougé depuis AVANT : ce qui est posé dessus suit les images qu'il accompagnait. */
  replacer(avant) {
    const apres = places(), vers = (t, fin) => {
      const i = avant.findIndex((m) => (fin ? t > m.debut + BORD && t <= m.fin + BORD : t >= m.debut - BORD && t < m.fin - BORD));
      if (i < 0) return t + (apres.at(-1).fin - avant.at(-1).fin) * (t > avant.at(-1).debut);
      const m = avant[i];
      if (Math.abs(t - m.debut) <= BORD) return apres[i].debut;
      if (Math.abs(t - m.fin) <= BORD) return apres[i].fin;
      const p = Vitesse.instant(m, t), n = [apres[i], apres[i - 1], apres[i + 1]].find((x) => x?.prise === m.prise && p >= x.de && p <= x.a);
      return n ? Vitesse.place(n, p) : Math.min(apres[i].fin, Math.max(apres[i].debut, Vitesse.place(apres[i], p)));
    };
    for (const x of [...FILM.cameras, ...FILM.lumieres, ...FILM.vfx, ...FILM.effets]) { const fin = vers(x.t + x.d, true); x.t = vers(x.t, false); x.d = Math.max(image(), fin - x.t); }
    for (const r of FILM.reperes) r.t = vers(r.t, false);
  },
  calerCameras(pres) {
    const E = 0.034, fixes = [0, ...places().map((m) => m.fin)], bords = [...new Set(FILM.cameras.flatMap((c) => [c.t, c.t + c.d]))].sort((a, b) => a - b), ou = new Map();
    let avant = -1, dernier = -1;
    for (const b of bords) {
      const fixe = fixes.find((f) => Math.abs(f - b) < E);
      let v = b - avant < E && avant >= 0 ? dernier : fixe;
      if (v == null) { const haut = Math.min(...fixes.filter((f) => f > b)); v = pres(b).find((x) => x > dernier + 0.1 && x < haut - 0.05) ?? Math.max(b, dernier + image()); }
      ou.set(b, v); avant = b; dernier = v;
    }
    let n = 0;
    for (const c of FILM.cameras) {
      const t = ou.get(c.t), fin = ou.get(c.t + c.d), k = t - c.t;
      if (Math.abs(k) < 1e-3 && Math.abs(fin - c.t - c.d) < 1e-3) continue;
      n++; Object.assign(c, Cameras.marques(c, k), { points: Cameras.reculer(c.points, k), t, d: Math.max(image(), fin - t) });
    }
    return n;
  },
  couperClips(s = this.choisie()) {
    const n = FILM.morceaux.length, photo = photoFilm();
    modifier(() => { for (const b of this.temps(s ? [s] : undefined)) fendre(b); });
    const k = FILM.morceaux.length - n;
    if (!k) { if (photo === photoFilm()) passe.pop(); return annoncer('Aucune marque à couper dans tes clips.'); }
    majFilm(false); Lecture.suivre();
    annoncer(`${k} coupe${k > 1 ? 's' : ''} sur le rythme. Ctrl+Z pour revenir.`, 'bien');
  },
  couperCameras(s = this.choisie()) {
    if (!FILM.cameras.length) return annoncer('Pose d’abord une caméra dans le film.');
    const B = this.temps(s ? [s] : undefined), n = FILM.cameras.length;
    modifier(() => {
      FILM.cameras = FILM.cameras.flatMap((c) => {
        const l = [], nom = c.nom.replace(/ \(suite\)$/, '');
        for (const b of B) {
          if (b - c.t < 0.1 || c.t + c.d - b < 0.1) continue;
          const [x, y] = Cameras.couper(c, b - c.t);
          l.push(x); c = { ...y, nom: `${nom}, ${l.length + 1}` };
        }
        return [...l, c];
      });
    });
    const k = FILM.cameras.length - n;
    if (!k) { passe.pop(); return annoncer('Aucune marque à couper dans tes caméras.'); }
    majFilm(false); Lecture.regler();
    annoncer(`${k} coupe${k > 1 ? 's' : ''} sur le rythme. Ctrl+Z pour revenir.`, 'bien');
  },

  // ------------------------------------------------------------ importer
  demander() { if (hote.reel) hote.envoyer({ t: 'musiques' }); else this.recevoirBanque(FausseMusique.banque); },
  importer() {
    if (this.prepare) return annoncer(`« ${this.prepare} » se prépare encore.`);
    if (hote.reel) hote.envoyer({ t: 'musiqueAjouter' }); else FausseMusique.importer();
  },
  recevoirBanque(l) { this.banque = l; if (S.outil === 'musique') majGauche(); },
  recevoir(m) {
    this.prepare = m.etat === 'lit' ? m.nom : null;
    if (m.etat === 'rate') annoncer(`Ce son n’a pas pu être importé : ${m.raison}.`);
    if (m.etat === 'prete') { this.analyses.delete(m.f); if (S.editeur) this.poser(m.f, m.nom, m.duree); }
    if (S.outil === 'musique') majGauche();
  },
  /** La première commence avec le film, les suivantes à la tête de lecture. */
  poser(f, nom, d) {
    const m = this.banque.find((x) => x.f === f), s = { id: nouveau('s'), f, nom: nom ?? m.nom, t: FILM.sons.length ? S.t : 0, de: 0, d: d ?? m.duree, force: 0.8, entree: 0, sortie: 0, sens: 60, un: 1, phase: 0 };
    modifier(() => FILM.sons.push(s));
    this.choisir(s.id); majAnnuler(); tailles(); cadrer();
    annoncer(`« ${s.nom} » est dans le film.`, 'bien');
  },
  supprimer(f) {
    const m = this.banque.find((x) => x.f === f), dans = Projets.tous().find((p) => p.sons?.some((s) => s.f === f));
    if (!m) return;
    if (dans) return annoncer(dans === FILM ? 'Cette musique est dans ton film : retire-la d’abord de la table de montage.' : `Cette musique sert dans le projet « ${dans.nom} ».`);
    this.analyses.delete(f); this.tampons.delete(f);
    if (hote.reel) hote.envoyer({ t: 'musiqueSupprimer', f }); else this.recevoirBanque(FausseMusique.banque = this.banque.filter((x) => x.f !== f));
  },

  // ------------------------------------------------------------ sur la table de montage
  choisir(id) {
    if (id && Scene.montre) Scene.montrer(null);
    Cameras.lacher(); S.effet = null; if (id) S.choix = null;
    S.son = id || null; this.redessiner();
  },
  redessiner() { Temps.hauteurs(); Temps.dessiner(); majFiche(); majGauche(); garder(); },
  retirer(id = S.son) {
    if (!this.de(id)) return;
    modifier(() => { FILM.sons = FILM.sons.filter((s) => s.id !== id); });
    S.son = null; majAnnuler(); tailles(); this.redessiner(); cadrer();
  },
  couperIci() {
    const s = this.choisie(), k = S.t - s.t;
    if (k < sousImage() || this.longueur(s) - k < sousImage()) return annoncer('Place la tête de lecture au milieu de la musique pour la couper.');
    const y = { ...s, id: nouveau('s'), t: S.t, de: s.de + k, d: s.d - k, entree: 0 };
    modifier(() => { FILM.sons = FILM.sons.flatMap((q) => (q.id === s.id ? [{ ...s, d: k, sortie: 0 }, y] : [q])); });
    majAnnuler(); this.choisir(y.id); annoncer('La musique est coupée en deux.', 'bien');
  },
  blocs(k) {
    const { r } = this.rangees();
    return FILM.sons.map((s) => {
      const l = this.longueur(s), p = (v) => Math.min(100, (v / l) * 100);
      return l <= 0 ? '' : `<button class="bloc musique ${S.son === s.id ? 'choisi' : ''} ${this.analyse(s.f) === null ? 'perdu' : ''}" data-son="${s.id}" title="${echapper(s.nom)}" style="left:${Temps.x(s.t)}px;width:${Math.max(8, l * k - 2)}px;top:${3 + r.get(s.id) * this.HAUT}px;height:${this.HAUT - 6}px">
        <canvas></canvas>${s.entree ? `<i class="fondu" style="width:${p(s.entree)}%"></i>` : ''}${s.sortie ? `<i class="fondu s" style="width:${p(s.sortie)}%"></i>` : ''}${this.analyse(s.f) === null ? '<span>Fichier introuvable</span>' : `<span data-brut>${echapper(s.nom)}</span>`}<u data-bord="g"></u><u data-bord="d"></u></button>`;
    }).join('') || `<button class="t-invite" data-act="importerMusique">${icone('ajouter', 14)}Importer une musique : ses basses se repèrent toutes seules</button>`;
  },
  /** La forme et les basses, sur ce que l'on voit seulement ; et, pendant un geste ou avant de couper (Temps.guider), un trait fin sous chaque basse, à travers toutes les pistes. */
  peindre() {
    const vue = document.getElementById('t-defile'), large = document.getElementById('t-large'), k = Temps.pps(), dpr = devicePixelRatio || 1;
    if (!vue || !large) return;
    const g0 = vue.scrollLeft, d0 = g0 + vue.clientWidth, cadre = (c, x, l, h) => {
      Object.assign(c.style, { left: `${x}px`, width: `${l}px`, height: `${h}px` });
      c.width = Math.max(1, Math.round(l * dpr)); c.height = Math.max(1, Math.round(h * dpr));
      const g = c.getContext('2d'); g.scale(dpr, dpr); return g;
    };
    const lignes = document.getElementById('t-basses');
    const gl = lignes && cadre(lignes, g0, vue.clientWidth, Math.max(0, large.clientHeight - 28));
    for (const e of large.querySelectorAll('[data-son]')) {
      const s = this.de(e.dataset.son), a = s && this.analyse(s.f), x0 = Temps.x(s?.t || 0), h = this.HAUT - 6, de = Math.max(0, g0 - x0), fin = Math.min(e.offsetWidth, d0 - x0);
      if (!a || fin <= de) continue;
      const g = cadre($('canvas', e), de, fin - de, h), bas = h - 2, haut = h - 5;
      // Du bas vers le haut : ce que l'on entend en gris rosé, les graves par-dessus en rose.
      for (const [quoi, teinte, ech] of [['forme', '#8b5b75', 1], ['graves', '#ff8db7', 0.92]]) {
        g.fillStyle = teinte; g.globalAlpha = quoi === 'forme' ? 0.55 : 0.6;
        for (let x = 0; x < fin - de; x++) {
          const i = Math.floor((s.de + (de + x) / k) * a.parS), j = Math.max(i + 1, Math.floor((s.de + (de + x + 1) / k) * a.parS));
          let v = 0; for (let n = i; n < j && n < a[quoi].length; n++) v = Math.max(v, a[quoi][n]);
          const y = (v / 255) * haut * ech; g.fillRect(x, bas - y, 1, y);
        }
      }
      const l = this.basses(s), ecart = l.length > 1 ? ((l.at(-1).t - l[0].t) / l.length) * k : 99, serre = ecart < 5;
      g.globalAlpha = 1;
      if (this.montrees()) for (const b of l) {
        const x = Temps.x(b.t) - x0 - de; if (x < -4 || x > fin - de + 4) continue;
        g.fillStyle = '#fff'; g.globalAlpha = (serre ? 0.3 : ecart < 16 ? 0.5 : 0.95) * (0.5 + 0.5 * b.force); g.fillRect(x - 0.5, 0, ecart < 16 ? 1 : 1.5, h);
        if (ecart >= 16) { g.beginPath(); if (b.main) g.arc(x, 4, 3.5, 0, 7); else { g.moveTo(x - 4, 0); g.lineTo(x + 4, 0); g.lineTo(x, 5.5); } g.fill(); }
        if (gl && Temps.guide && !serre) { gl.fillStyle = '#ff8db7'; gl.globalAlpha = 0.45; gl.fillRect(Temps.x(b.t) - g0 - 0.5, 0, 1, lignes.clientHeight); }
      }
    }
  },
  brancher() {
    addEventListener('pointerdown', (ev) => {
      const b = ev.target.closest?.('[data-son]');
      if (!b || ev.button !== 0) return;
      const id = b.dataset.son, bord = ev.target.dataset.bord, s0 = { ...this.de(id) }, x0 = ev.clientX, avant = photoFilm(), l0 = this.longueur(s0), total = this.analyse(s0.f)?.duree ?? s0.de + s0.d;
      // Double-clic : une marque ici, ou celle d'ici s'en va.
      const quand = performance.now(), d = this.clic; this.clic = { id, x: x0, quand };
      if (!bord && d?.id === id && quand - d.quand < 350 && Math.abs(d.x - x0) < 5) {
        this.clic = null;
        const t = (x0 - document.getElementById('t-large').getBoundingClientRect().left - Temps.marge) / Temps.pps();
        return this.marquer(t, this.de(id), 5 / Temps.pps());
      }
      let bouge = false;
      this.choisir(id);
      const bords = [0, S.t, ...places().map((m) => m.fin), ...FILM.reperes.map((r) => r.t), ...FILM.cameras.flatMap((c) => [c.t, c.t + c.d]), ...FILM.sons.filter((s) => s.id !== id).flatMap((s) => [s.t, s.t + this.longueur(s)])];
      const siennes = (this.montrees() ? this.gardees(s0) : []).map(([t]) => t - s0.de), tol = () => (S.aimant ? 7 / Temps.pps() : 0);
      const colle = (t, l) => { const p = l.reduce((a, c) => (Math.abs(c - t) < Math.abs(a - t) ? c : a)); return Math.abs(p - t) < tol() ? p : t; };
      const entre = (a, v, z) => Math.min(z, Math.max(a, v));
      glisser(ev, (m) => {
        const dt = (m.clientX - x0) / Temps.pps(), s = this.de(id);
        if (!s || (!bouge && Math.abs(m.clientX - x0) < 4)) return;
        bouge = true;
        const avecBasses = [...bords, ...siennes.map((t) => s0.t + t)];
        if (bord === 'g') { const t = entre(Math.max(0, s0.t - s0.de), colle(s0.t + dt, avecBasses), s0.t + l0 - 0.2), k = t - s0.t; s.t = t; s.de = s0.de + k; s.d = s0.d - k; }
        else if (bord === 'd') s.d = entre(0.2, colle(s0.t + l0 + dt, avecBasses) - s0.t, total - s0.de);
        else {
          // Une de ses basses, ou son début, vient se coller à une coupe.
          let mieux = tol(), k = 0;
          if (mieux) for (const x of [0, ...siennes]) { const y = s0.t + x + dt, e = colle(y, bords) - y; if (e && Math.abs(e) < mieux) mieux = Math.abs(e), k = e; }
          s.t = entre(0, s0.t + dt + k, Math.max(0, Temps.long() - 0.2));
        }
        s.entree = Math.min(s.entree, s.d); s.sortie = Math.min(s.sortie, s.d - s.entree);
        Temps.hauteurs(); Temps.dessiner();
      }, () => { if (bouge && photoFilm() !== avant) { passe.push(avant); futur.length = 0; garderFilm(); majAnnuler(); this.redessiner(); } });
    });
    let geste = null;
    addEventListener('input', (ev) => {
      const c = ev.target.dataset?.musique, s = this.choisie(), v = +ev.target.value;
      if (!c || (!s && c !== 'voix')) return;
      if (geste !== ev.target) { geste = ev.target; passe.push(photoFilm()); futur.length = 0; majAnnuler(); }
      if (c === 'force') s.force = v / 100;
      else if (c === 'voix') { FILM.voix = v; this.niveler(); }
      else if (c === 'sens') s.sens = v;
      else if (c === 'entree') s.entree = Math.min(v / 10, this.longueur(s) - s.sortie);
      else s.sortie = Math.min(v / 10, this.longueur(s) - s.entree);
      remplir(ev.target);
      ev.target.previousElementSibling.textContent = c === 'sens' ? this.compte(s) : c === 'force' || c === 'voix' ? `${v} %` : Temps.court(s[c]);
      garderFilm(); if (c !== 'force' && c !== 'voix') Temps.dessiner();
    });
    addEventListener('change', (ev) => { if (ev.target.dataset?.musique) { geste = null; majFiche(); } });
  },

  // ------------------------------------------------------------ les panneaux
  compte(s) { const n = this.basses(s).length; return n > 1 ? `${n} marques` : n ? 'une marque' : 'aucune'; },
  regler(cle, v) { const s = this.choisie(); if (!s) return; modifier(() => { s[cle] = v; if (cle === 'un') s.phase = 0; }); majAnnuler(); this.redessiner(); },
  decaler() { const s = this.choisie(); if (s) this.regler('phase', ((s.phase || 0) + 1) % (s.un || 1)); },
  panneau() {
    const la = new Set(FILM.sons.map((s) => s.f));
    return ['Ses basses se repèrent toutes seules', `
      <button class="bt large" data-act="importerMusique" ${this.prepare ? 'disabled' : ''}>${icone('ajouter')}Importer une musique</button>
      ${this.prepare ? `<p class="m-prepare"><i class="attente"></i>« ${echapper(this.prepare)} » : lecture et recherche des basses</p>` : ''}
      ${this.banque.length ? `<ul class="m-banque">${this.banque.map((m) => `<li><button data-act="poserMusique" data-valeur="${m.f}" title="La poser dans le film">${icone('musique', 18)}<span><b data-brut>${echapper(m.nom)}</b><small>${Temps.court(m.duree)}${la.has(m.f) ? '<em>Dans le film</em>' : ''}</small></span></button>
        <button class="bt nu petit" title="La mettre à la corbeille" aria-label="Mettre à la corbeille" data-act="supprimerMusique" data-valeur="${m.f}">${icone('poubelle', 14)}</button></li>`).join('')}</ul>` : this.prepare ? '' : '<p class="vide">MP3, WAV, M4A, FLAC, OGG, ou le son d’une vidéo.</p>'}
      ${this.curseur('voix', 'Son des clips', FILM.voix, `${FILM.voix} %`, 100)}`];
  },
  curseur: (cle, nom, v, texte, haut, aide = '') => `<label class="reglage"><span>${nom}${info(aide)}</span><output>${texte}</output><input type="range" min="0" max="${haut}" value="${v}" data-musique="${cle}" aria-label="${nom}"></label>`,
  fiche(s) {
    const a = this.analyse(s.f), l = this.longueur(s), max = Math.round(Math.min(10, l) * 10), B = a ? this.temps([s]) : [], i = B.filter((t) => t <= S.t + 0.002).length;
    const fl = (ic, nom, sens, non) => `<button class="bt nu" data-act="allerBasse" data-valeur="${sens}" title="${nom}" aria-label="${nom}" ${non ? 'disabled' : ''}>${icone(ic, 16)}</button>`;
    return `${teteFiche({ signe: icone('musique', 18), titre: echapper(s.nom), dessous: `${Temps.code(s.t)} à ${Temps.code(s.t + l)}`, fermer: 'data-act="choisirMusique" data-valeur=""', actes: [['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ['poubelle', 'Retirer du film (Suppr)', 'retirerMusique']] })}<div class="p-corps">
      ${a === null ? '<p class="aide tard">Le fichier de cette musique n’est plus dans le dossier de ViceCut. Importe-la de nouveau.</p>' : !a ? '<p class="aide"><i class="attente"></i> Lecture de la musique</p>' : section('m-basses', 'Rythme', `
        ${bascule('Montrer les marques', 'rythme', this.montrees(), 'Masquées, elles restent là pour « Caler mes coupes » et « Couper à chaque marque », mais plus rien ne s’y aimante.')}
        ${s.auto === false ? '' : `${this.curseur('sens', 'Sensibilité', s.sens ?? 60, this.compte(s), 100)}
        ${choixFiche('Garder', 'uneSur', String(s.un || 1), [['1', 'Toutes'], ['2', '1 sur 2'], ['4', '1 sur 4']])}
        ${(s.un || 1) > 1 ? '<button class="bt large" data-act="decalerBasses">Commencer à la basse suivante</button>' : ''}`}
        <div class="points">${fl('planPrec', 'Marque précédente (Maj B)', -1, !B.some((t) => t < S.t - 0.002))}<span>${i ? `Marque ${i} sur ${B.length}` : `${B.length || 'Aucune'} marque${B.length > 1 ? 's' : ''}`}</span>${fl('planSuiv', 'Marque suivante (B)', 1, !B.some((t) => t > S.t + 0.002))}</div>
        <button class="bt large" data-act="marquerRythme" title="Poser une marque à la tête de lecture, ou retirer celle qui y est (N)">${icone('ajouter')}Poser ou retirer ici</button>
        <button class="bt large" data-act="calerBasses" ${B.length && FILM.morceaux.length ? '' : 'disabled'}>${icone('aimant')}Caler mes coupes</button>
        ${s.auto === false ? '<button class="bt large" data-act="retrouverRythme">Retrouver les basses</button>' : ''}
        ${B.length ? `<button class="bt nu large" data-act="effacerRythme">${icone('poubelle', 16)}Supprimer toutes les marques</button>` : ''}`, 'Chaque basse de la musique reçoit une marque. La tête de lecture, les coupes, les caméras et les effets s’y aimantent. À la main : la touche N, même pendant la lecture pour battre la mesure, ou un double-clic sur la musique. Les tiennes ont une tête ronde. Refaire le même geste sur une marque la retire.')
      + section('m-couper', 'Couper à chaque marque', `<div class="deux">${[['clips', 'Les clips', 'basseClips'], ['camera', 'Les caméras', 'basseCameras']].map(([ic, nom, act]) => `<button class="bt" data-act="${act}" ${B.length ? '' : 'disabled'}>${icone(ic)}${nom}</button>`).join('')}</div>`, 'Une coupe par marque. L’image ne change pas : il reste à retirer, déplacer ou régler les morceaux que tu veux.')}
      ${section('m-son', 'Volume', `${this.curseur('force', 'Musique', Math.round(s.force * 100), `${Math.round(s.force * 100)} %`, 150)}${this.curseur('voix', 'Son des clips', FILM.voix, `${FILM.voix} %`, 100, 'Le volume de tout ce que l’on entend dans les clips, pour tout le film.')}
        ${this.curseur('entree', 'Arrive en', Math.round(s.entree * 10), Temps.court(s.entree), max)}${this.curseur('sortie', 'Repart en', Math.round(s.sortie * 10), Temps.court(s.sortie), max)}`)}
      ${section('m-effets', 'Effets', `<div class="puces">${EFFETS.filter((x) => x.groupe === 'Son').map((x) => `<button class="puce" data-act="poserTimbre" data-valeur="${x.id}" title="${x.dit}" ${FILM.morceaux.length ? '' : 'disabled'}>${x.nom}</button>`).join('')}</div>`, 'Se pose sur la piste des effets, de la tête de lecture à la fin de la musique. Tu peux ensuite le déplacer, le raccourcir et le doser.')}</div>`;
  },

  // ------------------------------------------------------------ l'écoute : une seule horloge pour toutes les musiques, celle de la carte son, qui suit le jeu
  ctx: null, volume: null, tampons: new Map(), voies: new Map(),
  cale: null,          // { t, quand, allure } : l'instant T du film au moment « quand »
  ecart: 0,
  saut: +(globalThis.localStorage?.getItem('saut') || 0.35),           // ce que met le jeu à sauter plus loin dans un clip, mesuré à chaque coupe : la musique continue, l'image la rejoint
  tenue: 0,            // jusqu'à quand elle continue sans nouvelles du jeu
  sonne() { return !!this.cale; },
  position() { const c = this.cale; return c ? c.t + (this.ctx.currentTime - c.quand) * c.allure : 0; },
  contexte() {
    if (this.ctx) return;
    this.ctx = new AudioContext({ latencyHint: 'interactive', sampleRate: 48000 });
    this.volume = this.ctx.createGain(); this.volume.connect(this.ctx.destination); this.volume.gain.value = S.muet ? 0 : 1;
    this.brancherTimbre(this.ctx, this.volume).then((n) => { this.timbre = n; this.zones = this.caleDite = undefined; this.timbrer(); this.dater(); });
  },
  // ---- les effets posés sur les musiques (audio_effects.js)
  timbre: null, zones: undefined, caleDite: undefined,
  /** Met les effets entre VOLUME et les haut-parleurs. */
  async brancherTimbre(ctx, volume) {
    try {
      await ctx.audioWorklet.addModule('audio_effects.js');
      const n = new AudioWorkletNode(ctx, 'timbre', { outputChannelCount: [2] });
      volume.disconnect(); volume.connect(n); n.connect(ctx.destination);
      return n;
    } catch (e) { hote.envoyer({ t: 'log', m: `effets de son indisponibles : ${e}` }); return null; }
  },
  timbrer() {
    if (!this.timbre) return;
    const l = Effets.timbres('musique'), dit = JSON.stringify(l);
    if (dit !== this.zones) { this.zones = dit; this.timbre.port.postMessage({ zones: l }); }
  },
  /** L'instant du film, pour les effets. */
  dater() { if (this.timbre && this.caleDite !== this.cale) { this.caleDite = this.cale; this.timbre.port.postMessage({ cale: this.cale && { ...this.cale } }); } },
  /** Un effet sur la musique choisie : de la tête de lecture, si elle est dessus, à sa fin. */
  poserTimbre(id) {
    const s = this.choisie(), x = Effets.de(id); if (!s || !x) return;
    const fin = s.t + this.longueur(s), t = S.t > s.t + 0.05 && S.t < fin - 0.2 ? S.t : s.t, e = { id: nouveau('e'), effet: id, t, d: fin - t, force: x.force, sur: 'musique', entree: 0, sortie: 0 };
    modifier(() => FILM.effets.push(e)); Effets.choisir(e.id);
    annoncer(`${x.nom} posé sur la musique.`, 'bien');
  },
  preparer() {
    for (const { f } of FILM.sons) {
      if (this.tampons.has(f)) continue;
      this.contexte(); this.tampons.set(f, undefined);
      (hote.reel ? fetch(`https://musiques.example/${f}.wav`).then((r) => { if (!r.ok) throw r.status; return r.arrayBuffer(); }).then((o) => this.ctx.decodeAudioData(o)) : FausseMusique.son(this.ctx, f))
        .then((b) => this.tampons.set(f, b), (e) => { this.tampons.set(f, null); hote.envoyer({ t: 'log', m: `musique ${f} illisible : ${e}` }); });
    }
    if (this.tampons.size > FILM.sons.length) for (const f of this.tampons.keys()) if (this.tampons.get(f) !== undefined && !FILM.sons.some((s) => s.f === f)) this.tampons.delete(f);
  },
  niveau(s, t) {
    const l = this.longueur(s), x = t - s.t;
    return s.force * Math.max(0, Math.min(1, s.entree ? x / s.entree : 1, s.sortie ? (l - x) / s.sortie : 1));
  },
  taire(v, quand = this.ctx.currentTime) {
    const g = v.gain.gain; g.cancelScheduledValues(quand); g.setValueAtTime(g.value, quand); g.linearRampToValueAtTime(0, quand + 0.02); v.source.stop(quand + 0.03);
  },
  arreter(reprise) {
    if (!this.cale) return;
    for (const v of this.voies.values()) this.taire(v);
    this.voies.clear(); this.cale = null; this.tenue = 0; this.dater();
    const m = this.mesure; if (reprise) { m.reprises++; return; }
    if (m.n > 120) hote.envoyer({ t: 'log', m: `musique : décalage avec l'image ${(1000 * m.somme / m.n).toFixed(1)} ms en moyenne, ${(1000 * m.pire).toFixed(0)} au pire, ${m.reprises} reprises ; carte son ${(1000 * (this.ctx.outputLatency || 0)).toFixed(0)} ms` });
    this.mesure = { n: 0, somme: 0, pire: 0, reprises: 0 };
  },
  mesure: { n: 0, somme: 0, pire: 0, reprises: 0 },
  /** L'éditeur se ferme : une musique décodée prend vingt mégaoctets par minute, le jeu en a plus besoin. */
  liberer() { this.arreter(); this.tampons.clear(); },
  /** Le jeu change d'endroit dans le même clip : la musique ne s'arrête pas pour autant. */
  tenir() { this.tenue = performance.now() + 600; },
  /** Rien de neuf du jeu à cette image. */
  attendre() { if (this.cale && performance.now() < this.tenue) this.faire(); else this.arreter(); },
  /** À chaque image de l'écran : le film en est à T. */
  suivre(t) {
    if (!FILM.sons.length) return this.arreter();
    this.preparer();
    if (this.ctx.state === 'suspended') this.ctx.resume();
    if (this.cale) {
      const e = t - this.position();
      if (this.tenue) { this.tenue = 0; this.saut = Math.min(0.4, Math.max(0, this.saut - e * 0.8)); this.ecart = e; globalThis.localStorage?.setItem('saut', this.saut.toFixed(3)); }
      const m = this.mesure; m.n++; m.somme += Math.abs(e); m.pire = Math.max(m.pire, Math.abs(e));
      this.ecart += (e - this.ecart) * 0.04;
      if (Math.abs(e) > 0.35 || Math.abs(this.ecart) > 0.07) this.arreter(true);
      else {
        const allure = 1 + Math.max(-0.012, Math.min(0.012, this.ecart * 0.3));
        if (Math.abs(allure - this.cale.allure) > 0.0004) { this.cale = { t: this.position(), quand: this.ctx.currentTime, allure }; for (const v of this.voies.values()) v.source.playbackRate.setValueAtTime(allure, this.cale.quand); }
      }
    }
    if (!this.cale) { this.cale = { t, quand: this.ctx.currentTime, allure: 1 }; this.ecart = 0; }
    this.faire();
  },
  faire() {
    this.dater();
    const t = this.position(), ici = this.ctx.currentTime;
    for (const [id, v] of this.voies) { const s = this.de(id); if (!s || v.cle !== `${s.f} ${s.t} ${s.de}` || t >= s.t + this.longueur(s)) { this.taire(v); this.voies.delete(id); } }
    for (const s of FILM.sons) {
      const v = this.voies.get(s.id), b = this.tampons.get(s.f), l = this.longueur(s);
      if (v) { if (ici > v.pret) v.gain.gain.setTargetAtTime(this.niveau(s, t), ici, 0.008); continue; }
      if (!b || t < s.t - 0.1 || t >= s.t + l) continue;
      const source = this.ctx.createBufferSource(), gain = this.ctx.createGain(), quand = ici + Math.max(0, s.t - t), k = Math.max(0, t - s.t);
      source.buffer = b; source.playbackRate.value = this.cale.allure; source.connect(gain); gain.connect(this.volume);
      gain.gain.setValueAtTime(0, ici); gain.gain.setValueAtTime(0, quand); gain.gain.linearRampToValueAtTime(this.niveau(s, s.t + k), quand + 0.003);
      source.start(quand, s.de + k);
      this.voies.set(s.id, { source, gain, pret: quand + 0.004, cle: `${s.f} ${s.t} ${s.de}` });
    }
  },
  muet() { if (this.volume) this.volume.gain.setTargetAtTime(S.muet ? 0 : 1, this.ctx.currentTime, 0.015); },
  /** Le volume du son des clips, joué par le mod ou par la page. TOUT : même s'il n'a pas changé (le mod vient de se recharger). */
  niveler(tout) { if (!tout && this.dit === FILM.voix) return; this.dit = FILM.voix; hote.envoyer({ t: 'niveau', v: FILM.voix / 100 }); Son.niveler(); },

  // ------------------------------------------------------------ l'export
  /** Les musiques du film qui commence à l'instant A : le jeu les mélange au son des clips, à l'échantillon près. */
  ordre(a) {
    const n = (v, c = 5) => +v.toFixed(c);
    return ['musique', n(a, 6), n(FILM.voix / 100, 3), ...FILM.sons.filter((s) => this.longueur(s) > 0).map((s) => [s.f, n(s.t), n(s.de), n(this.longueur(s)), n(s.force, 3), n(s.entree, 3), n(s.sortie, 3)].join(','))].join(' ');
  },
  perdue() { return FILM.sons.find((s) => this.analyse(s.f) === null); },
};

// Hors du jeu : une boucle à 128 à la minute, avec une grosse caisse par temps, un peu de silence au milieu, et des basses plus faibles entre les temps.
const FausseMusique = {
  banque: [{ f: 'demo', nom: 'Boucle à 128', duree: 60 }],
  temps() { const l = []; for (let i = 0; i < 126; i++) { const t = 0.25 + (i * 60) / 128; if (t < 24 || t > 28) l.push([t, i % 4 ? 0.7 : 0.95]); if (i % 8 === 5) l.push([t + 15 / 64, 0.3]); } return l; },
  importer() { Musique.recevoir({ etat: 'lit', nom: 'Boucle à 128' }); setTimeout(() => { Musique.recevoirBanque(this.banque); Musique.recevoir({ etat: 'prete', ...this.banque[0] }); }, 700); },
  async analyse(f) {
    if (f !== 'demo') throw 404;
    const n = 6000, forme = new Uint8Array(n), graves = new Uint8Array(n), b = this.temps(), t64 = (o) => btoa(String.fromCharCode(...o));
    for (let i = 0; i < n; i++) { const t = i / 100, v = Math.max(...b.map(([x, k]) => (t >= x ? k * Math.exp(-(t - x) * 9) : 0))); graves[i] = v * 235; forme[i] = 60 + 40 * Math.abs(Math.sin(i * 1.7)) + v * 150; }
    return { duree: 60, parS: 100, forme: t64(forme), graves: t64(graves), basses: b };
  },
  async son(ctx) {
    const b = ctx.createBuffer(1, 60 * 48000, 48000), x = b.getChannelData(0);
    for (const [t, k] of this.temps()) for (let i = 0; i < 12000; i++) { const s = i / 48000; x[Math.round(t * 48000) + i] += k * 0.8 * Math.sin(2 * Math.PI * (50 * s + 2.75 * (1 - Math.exp(-s / 0.025)))) * Math.exp(-s * 11); }
    return b;
  },
};
