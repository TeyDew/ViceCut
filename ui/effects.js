// Les effets : ceux du mode photo du jeu, sous le nom français qu'il leur donne (ses textes photomode_filter_color_01 et suivants), posés sur la table de montage comme des calques au-dessus des clips.
// Un effet du film : { id, effet, t, d, force, entree, sortie } (secondes du film ; force de 0 à 1, ou de -1 à 1 s'il a deux sens).
const EFFETS = [
  ['f1', 'Key Lento', 'd95b3be7'], ['f2', 'Ocean Beach', 'c725177b'], ['f3', 'Capri', '33ec710c'], ['f4', 'Euphorique', '12c52ebe'],
  ['f5', 'Gélatino-argentique classique', 'c6ef7ee3'], ['f6', 'Sélénium', '46e1feca'], ['f7', 'Je l’ai en vinyle', 'b5fd51e7'], ['f8', 'Pixel art', '9fb1a550'],
  ['f9', 'Délavé', '917888de'], ['f10', 'À l’ancienne', '8b35fc59'], ['f11', 'Horreur amateur', '7bb1dd51'], ['f12', 'Nostalgie', '6603b1f5'],
  ['f13', 'Nouvelle génération', '5a2e9a4b'], ['f14', 'Univers cartoon', '3524cfd8'], ['f15', 'Coral Avenue', '435a6c43'], ['f16', 'Harmony Drive', '6906b68f'],
].map(([id, nom, pile], i) => ({ id, nom, pile, image: i, genre: 's', groupe: 'Filtres', force: 1 })).concat([
  ['exposition', 'Exposition', '21503bc7', 'Sombre', 'Clair'], ['contraste', 'Contraste', '71e83fea', 'Doux', 'Fort'], ['gamma', 'Gamma', '6fbf7afc', 'Dense', 'Léger'],
  ['hautes', 'Hautes lumières', '344e6782', 'Retenues', 'Poussées'], ['ombres', 'Ombres', 'd5765b94', 'Bouchées', 'Ouvertes'], ['couleurs', 'Saturation', '2ba93730', 'Ternes', 'Vives'],
  ['temperature', 'Température', 'cc6151cd', 'Froid', 'Chaud'], ['teinte', 'Teinte', 'f7945daf', 'Vert', 'Magenta'], ['halo', 'Flou lumineux', '266e317b', 'Sans', 'Fort'],
].map(([id, nom, pile, moins, plus]) => ({ id, nom, pile, genre: 'd', moins, plus, groupe: 'Image', force: 0.4 })), [
  ['grain', 'Grain', 'd1f4b132', 0.6], ['vignettage', 'Vignette', 'b6131194', 0.7], ['nettete', 'Netteté', '0970d4e7', 0.5],
  ['aberration', 'Aberration chromatique', '82ae3e2f', 0.6], ['fuite', 'Lueur rouge', '30ecedbd', 0.6],
].map(([id, nom, pile, force]) => ({ id, nom, pile, genre: 's', groupe: 'Objectif', force })), [
  ['rouge', 'Isolation : rouge', 0], ['vert', 'Isolation : vert', 1], ['bleu', 'Isolation : bleu', 2],
].map(([id, nom, couche]) => ({ id, nom, pile: '9dddb2f5', genre: 'c', couche, groupe: 'Objectif', force: 1 })),
...[
  // Sur les sons : audio_effects.js pour les musiques, core/audio_effects.h pour les clips et la vidéo. SUR : 'clips', 'musique' ou 'tout'.
  ['assourdi', 'Assourdi', 'Comme derrière un mur ou une portière fermée'], ['eau', 'Sous l’eau', 'Étouffé, et qui ondule'], ['loin', 'Au loin', 'Faible, sans graves, avec l’air autour'],
  ['telephone', 'Téléphone', 'Comme dans un combiné'], ['radio', 'Vieille radio', 'Un petit poste qui sature'], ['echo', 'Écho', 'Se répète d’une oreille à l’autre'],
  ['salle', 'Grande salle', 'Résonne comme dans un hangar'], ['graves', 'Basses', 'Pousse les graves'],
].map(([id, nom, dit], i) => ({ id, nom, dit, genre: 'o', timbre: i + 1, groupe: 'Son', force: 0.7 })),
// Par-dessus l'image, dans l'éditeur comme dans la vidéo : le même voile que le fondu d'une caméra. VOILE : -1 blanc, 1 noir ; D, ENTREE et SORTIE : comme il est posé.
{ id: 'flashBlanc', nom: 'Flash blanc', dit: 'L’image devient blanche d’un coup, puis revient', genre: 'f', voile: -1, groupe: 'Flashs', force: 1, d: 0.4, entree: 0, sortie: 0.4 },
{ id: 'flashNoir', nom: 'Flash noir', dit: 'L’image passe au noir un court instant, puis revient', genre: 'f', voile: 1, groupe: 'Flashs', force: 1, d: 0.3, entree: 0.08, sortie: 0.14 },
{ id: 'quadrillage', nom: 'Quadrillage photo', genre: 'q', groupe: 'Objectif', force: 0.75 },
{ id: 'miroir', nom: 'Miroir', pile: 'c70ed517', genre: 's', groupe: 'Objectif', force: 1, entier: true });

const Effets = {
  de: (id) => EFFETS.find((x) => x.id === id),
  choisi: () => (S.effet ? FILM.effets.find((e) => e.id === S.effet) : null),
  /** Chacun sur la première rangée libre : deux effets qui se chevauchent sont l'un sous l'autre. */
  rangees() { return this.empiler(FILM.effets); },
  empiler(l) {
    const fins = [], r = new Map();
    for (const e of [...l].sort((a, b) => a.t - b.t || a.id.localeCompare(b.id))) {
      let i = fins.findIndex((f) => f <= e.t + 1e-6);
      if (i < 0) i = fins.length;
      fins[i] = e.t + e.d; r.set(e.id, i);
    }
    return { r, n: fins.length };
  },
  hauteur() { return Math.max(30, this.rangees().n * Temps.haut(26) + 4); },
  pourcent: (e) => { const x = Effets.de(e.effet), v = Math.round(e.force * 100); return x?.genre === 'd' && v > 0 ? `+${v} %` : `${v} %`.replace('-', '−'); },

  // ---- ce que le jeu doit poser
  /** L'ordre pour un morceau : les effets qui le croisent, en temps du clip. */
  ordre(m) {
    if (!m) return '';
    const n = (v, c = 3) => +v.toFixed(c), a = (t) => Vitesse.prise(m, t - m.debut);
    return FILM.effets.filter((e) => this.de(e.effet)?.pile && e.t < m.fin && e.t + e.d > m.debut).map((e) => {
      const x = this.de(e.effet);
      const fin = raccord(e, FILM.effets), de = a(e.t), au = a(fin);
      // La dernière image du film reste à l'écran : l'effet qui va jusqu'au bout aussi.
      return [x.pile, x.genre, x.couche || 0, n(de, 5), n(au + (fin >= duree() - 0.01 ? 1 : 0), 5), n(e.force), n(a(e.t + (e.entree || 0)) - de), n(au - a(fin - (e.sortie || 0)))].join(',');
    }).join(';');
  },

  /** Le quadrillage est dessiné par la page, par-dessus l'image du jeu : il y arrive et repart comme les autres effets. Dans la vidéo, c'est export.hlsl qui le pose. */
  quadrillage(t) {
    let v = 0;
    for (const e of FILM.effets) if (e.effet === 'quadrillage' && t >= e.t - BORD && (t < raccord(e, FILM.effets) - BORD || e.t + e.d >= duree() - 0.01)) {
      const k = Math.min(1, e.entree ? (t - e.t) / e.entree : 1, e.sortie ? (raccord(e, FILM.effets) - t) / e.sortie : 1);
      v = Math.max(v, e.force * Math.max(0, k * k * (3 - 2 * k)));
    }
    return v;
  },
  /** Ce qui couvre l'image à l'instant T du film : de 0 (rien) à 1, noir, ou à -1, blanc. Le fondu de la caméra et les flashs ; le plus fort l'emporte. */
  voile(t) {
    let v = Cameras.voile(t);
    for (const e of FILM.effets) {
      const x = this.de(e.effet), fin = e.t + e.d;
      if (x?.genre !== 'f' || t < e.t - BORD || t >= fin - BORD) continue;
      const k = Math.max(0, Math.min(1, e.entree ? (t - e.t) / e.entree : 1, e.sortie ? (fin - t) / e.sortie : 1)), f = e.force * (x.voile < 0 ? k * k : k * k * (3 - 2 * k));
      if (f > Math.abs(v)) v = f * x.voile;
    }
    return v;
  },
  /** Les effets posés sur les sons, pour le jeu et la vidéo ; SUR : 'musique', ceux que joue la page. */
  timbres(sur) {
    const l = FILM.effets.filter((e) => this.de(e.effet)?.genre === 'o' && (!sur || (e.sur || 'tout') !== (sur === 'musique' ? 'clips' : 'musique'))), D = duree(), n = (v, c = 4) => +v.toFixed(c);
    return l.map((e) => { const fin = raccord(e, l); return [this.de(e.effet).timbre, n(e.t), n(fin - e.t + (fin >= D - 0.01 ? 1 : 0)), n(e.force, 3), n(e.entree || 0), n(e.sortie || 0), { clips: 1, musique: 2 }[e.sur] || 3]; });
  },
  quadriller(t = S.rendu === 'cours' ? Export.instant() : S.t) {
    const v = this.quadrillage(t);
    const q = $('#quadrillage');
    if (q && +q.style.opacity !== v) q.style.opacity = v.toFixed(3);
    // Le fondu d'une caméra et les flashs, que la page pose aussi par-dessus le jeu ; pendant que l'on déplace la caméra, il gênerait.
    const f = $('#voile'), k = t < 0 || Cameras.libre || Cameras.pilote ? 0 : this.voile(t), dit = `${k.toFixed(3)}`;
    if (f && f.dataset.k !== dit) { f.dataset.k = dit; f.style.opacity = Math.abs(k).toFixed(3); f.style.background = k < 0 ? '#fff' : '#000'; }
  },

  // ---- le montage
  poser(id) {
    const x = this.de(id), m = morceauA(S.t);
    if (!x) return;
    if (!m) return annoncer('Pose d’abord un clip dans le film.');
    const deja = FILM.effets.find((e) => e.effet === id && S.t >= e.t - 1e-6 && S.t < e.t + e.d);
    if (deja) { this.choisir(deja.id); return annoncer(`${x.nom} est déjà posé ici : règle-le à droite.`); }
    // Il commence à la tête de lecture et va jusqu'à la fin du morceau, ou du suivant s'il ne reste presque rien.
    const T = S.t, l = places();
    if (T > duree() - sousImage()) return annoncer('La tête de lecture est à la fin du film : recule-la, l’effet commence où elle est.');
    let fin = m.fin - T < 0.5 ? l[l.findIndex((q) => q.id === m.id) + 1]?.fin ?? m.fin : m.fin;
    // Un seul filtre à la fois : le nouveau coupe celui qui est dessous et prend sa suite ; il s'arrête où commence le prochain.
    const pareils = FILM.effets.filter((e) => (x.groupe === 'Filtres' ? this.de(e.effet)?.groupe === 'Filtres' : e.effet === id));
    const ancien = pareils.find((e) => T >= e.t - 1e-6 && T < e.t + e.d);
    if (ancien) fin = ancien.t + ancien.d;
    if (x.genre === 'f') fin = Math.min(duree(), T + x.d);
    fin = Math.max(T + image(), Math.min(fin, ...pareils.filter((e) => e.t > T + 1e-6).map((e) => e.t)));
    const place = ancien && T - ancien.t < sousImage(), e = place ? { ...ancien, effet: id, force: x.force } : { id: nouveau('e'), effet: id, t: T, d: fin - T, force: x.force, ...(x.genre === 'o' && FILM.sons.length ? { sur: 'tout' } : {}), entree: 0, sortie: ancien?.sortie ? Math.min(ancien.sortie, fin - T) : 0 };
    modifier(() => {
      FILM.effets = [...FILM.effets.filter((y) => y !== ancien), e];
      if (x.genre === 'f') { e.sortie = Math.min(x.sortie, e.d); e.entree = Math.min(x.entree, e.d - e.sortie); }
      if (ancien && !place) FILM.effets.push({ ...ancien, d: T - ancien.t, entree: Math.min(ancien.entree || 0, T - ancien.t), sortie: 0 });
    });
    this.choisir(e.id);
    const nom = this.de(ancien?.effet)?.nom;
    annoncer(place ? `${x.nom} remplace ${nom}.` : ancien ? `${x.nom} prend la suite de ${nom} à partir d’ici.` : `${x.nom} posé à partir de la tête de lecture.`, 'bien');
  },
  choisir(id) {
    if (id && Scene.montre) Scene.montrer(null);
    S.effet = id || null; if (id) { S.choix = null; Cameras.lacher(); }
    this.redessiner();
  },
  redessiner() { this.quadriller(); Temps.hauteurs(); Temps.dessiner(); majFiche(); majGauche(); Lecture.regler(); garder(); },
  retirer(id = S.effet) {
    if (!FILM.effets.some((e) => e.id === id)) return;
    modifier(() => { FILM.effets = FILM.effets.filter((e) => e.id !== id); });
    if (S.effet === id) S.effet = null;
    majAnnuler(); this.redessiner();
  },
  /** Deux effets au lieu d'un, coupé à l'instant T du film : le premier garde son arrivée, le second son départ. */
  couper: (e, t) => [{ ...e, d: t - e.t, entree: Math.min(e.entree || 0, t - e.t), sortie: 0 }, { ...e, id: nouveau('e'), t, d: e.t + e.d - t, entree: 0, sortie: Math.min(e.sortie || 0, e.t + e.d - t) }],
  /** L'effet choisi se partage à la tête de lecture ; la seconde moitié devient celle que l'on règle. */
  couperIci() {
    const e = this.choisi(), nom = this.de(e.effet)?.nom || 'Effet';
    if (S.t - e.t < sousImage() || e.t + e.d - S.t < sousImage()) return annoncer(`Place la tête de lecture au milieu de l’effet ${nom} pour le couper.`);
    const [x, y] = this.couper(e, S.t);
    modifier(() => { FILM.effets = FILM.effets.flatMap((q) => (q.id === e.id ? [x, y] : [q])); });
    majAnnuler(); this.choisir(y.id);
    annoncer(`${nom} est coupé en deux.`, 'bien');
  },
  /** Quand un passage du film s'en va, ce qui le suit avance d'autant. */
  refermer(de, a) {
    const l = a - de, x = (t) => (t <= de ? t : t >= a ? t - l : de);
    FILM.effets = FILM.effets.map((e) => { const t = x(e.t); return { ...e, t, d: x(e.t + e.d) - t }; }).filter((e) => e.d > sousImage());
    FILM.reperes = FILM.reperes.filter((r) => r.t <= de || r.t >= a).map((r) => ({ ...r, t: x(r.t) }));
    Cameras.refermer(de, a);
  },
  /** Un clip de L secondes s'intercale à l'instant T : la suite recule d'autant, et un effet à cheval se partage. */
  ouvrir(T, l) {
    FILM.effets = FILM.effets.flatMap((e) => {
      const fin = e.t + e.d;
      if (e.t >= T - sousImage()) return [{ ...e, t: e.t + l }];
      if (fin <= T + sousImage()) return [e];
      const [x, y] = this.couper(e, T);
      return [x, { ...y, t: T + l }];
    });
    FILM.reperes = FILM.reperes.map((r) => (r.t >= T - 1e-6 ? { ...r, t: r.t + l } : r));
    Cameras.ouvrir(T, l);
  },
  regler(cle, v) { const e = this.choisi(); if (!e) return; modifier(() => { e[cle] = v; }); majAnnuler(); this.redessiner(); },
  toutLeFilm() { const e = this.choisi(); if (!e) return; modifier(() => { e.t = 0; e.d = duree(); }); majAnnuler(); this.redessiner(); },

  // ---- sur la table de montage
  bloc(e, rang, x, k) {
    const c = this.de(e.effet), l = Temps.large(e.d * k), p = (v) => Math.min(100, (v / e.d) * 100);
    return `<button class="bloc effet ${S.effet === e.id ? 'choisi' : ''} ${c?.groupe === 'Filtres' ? '' : c?.genre === 'o' ? 'reglage-fin sonore' : c?.genre === 'f' ? (c.voile < 0 ? 'eclat' : 'eclat noir') : 'reglage-fin'} ${Temps.mince(l)}" data-effet="${e.id}" title="${c?.nom || 'Effet inconnu'}" style="left:${x}px;width:${l}px;top:${3 + rang * Temps.haut(26)}px;height:${Temps.haut(26) - 2}px">
      ${e.entree ? `<i class="fondu" style="width:${p(e.entree)}%"></i>` : ''}${e.sortie ? `<i class="fondu s" style="width:${p(e.sortie)}%"></i>` : ''}
      ${c?.genre === 'o' && l > 34 ? icone('son', 14) : ''}<span>${c?.nom || 'Effet inconnu'}</span>${l > 130 && !c?.entier ? `<small>${this.pourcent(e)}</small>` : ''}<u data-bord="g"></u><u data-bord="d"></u></button>`;
  },
  brancher() {
    addEventListener('pointerdown', (ev) => {
      const b = ev.target.closest?.('[data-effet]');
      if (!b || ev.button !== 0) return;
      const id = b.dataset.effet, bord = ev.target.dataset.bord, e0 = { ...FILM.effets.find((e) => e.id === id) }, x0 = ev.clientX, avant = photoFilm();
      let bouge = false;
      this.choisir(id);
      const bords = [0, S.t, ...places().map((m) => m.fin), ...FILM.reperes.map((r) => r.t), ...Musique.aimants(), ...FILM.effets.filter((e) => e.id !== id).flatMap((e) => [e.t, e.t + e.d])];
      const colle = (t) => { const p = S.aimant ? bords.reduce((a, c) => (Math.abs(c - t) < Math.abs(a - t) ? c : a)) : t; return Math.abs(p - t) * Temps.pps() < 7 ? p : t; };
      glisser(ev, (m) => {
        const dt = (m.clientX - x0) / Temps.pps(), e = FILM.effets.find((q) => q.id === id), D = duree();
        if (!e || (!bouge && Math.abs(m.clientX - x0) < 4)) return;
        bouge = true;
        if (bord === 'g') { const t = Math.min(e0.t + e0.d - image(), Math.max(0, colle(e0.t + dt))); e.d = e0.t + e0.d - t; e.t = t; }
        else if (bord === 'd') e.d = Math.max(image(), Math.min(D, colle(e0.t + e0.d + dt)) - e0.t);
        else {
          const g = colle(e0.t + dt), d = colle(e0.t + dt + e0.d) - e0.d;
          e.t = Math.max(0, Math.min(D - e0.d, Math.abs(d - e0.t - dt) > 1e-6 && Math.abs(g - e0.t - dt) < 1e-6 ? d : g));
        }
        e.entree = Math.min(e.entree || 0, e.d); e.sortie = Math.min(e.sortie || 0, e.d - e.entree);
        Temps.hauteurs(); Temps.dessiner(); Lecture.regler();
      }, () => {
        if (!bouge) return;
        passe.push(avant); futur.length = 0; garderFilm(); majAnnuler(); this.redessiner();
      });
    });
    // Un curseur : tout le geste ne fait qu'une étape d'« Annuler ».
    let geste = null;
    addEventListener('input', (ev) => {
      const c = ev.target.dataset?.reglage, e = this.choisi();
      if (!c || !e) return;
      if (geste !== ev.target) { geste = ev.target; passe.push(photoFilm()); futur.length = 0; majAnnuler(); }
      const v = +ev.target.value, vif = this.de(e.effet)?.genre === 'f', pas = vif ? 100 : 10;
      if (c === 'force') e.force = v / 100;
      else if (c === 'duree') { e.d = Math.max(image(), Math.min(v / 100, duree() - e.t)); e.sortie = Math.min(e.sortie || 0, e.d); e.entree = Math.min(e.entree || 0, e.d - e.sortie); }
      else if (c === 'entree') e.entree = Math.min(v / pas, e.d - (e.sortie || 0));
      else e.sortie = Math.min(v / pas, e.d - (e.entree || 0));
      this.remplir(ev.target);
      ev.target.previousElementSibling.textContent = c === 'force' ? this.pourcent(e) : vif ? this.centiemes(c === 'duree' ? e.d : e[c]) : Temps.court(e[c]);
      garderFilm(); Temps.dessiner(); Lecture.regler(); this.quadriller();
    });
    addEventListener('change', (ev) => { if (ev.target.dataset?.reglage) { geste = null; majFiche(); } });
  },
  /** Un flash se règle au centième. */
  centiemes: (v) => `${v.toFixed(2).replace('.', ',')} s`,
  /** Un curseur à deux sens se remplit à partir du milieu. */
  remplir(r) {
    remplir(r);
    if (+r.min < 0) { const p = ((r.value - r.min) / (r.max - r.min)) * 100; r.style.setProperty('--p0', `${Math.min(50, p)}%`); r.style.setProperty('--p', `${Math.max(50, p)}%`); }
  },

  // ---- les panneaux
  panneau() {
    const la = new Set(FILM.effets.filter((e) => S.t >= e.t - 1e-6 && S.t < e.t + e.d).map((e) => e.effet));
    const carte = (x) => `<button class="carte ${la.has(x.id) ? 'choisi' : ''}" data-act="poserEffet" data-valeur="${x.id}" ${FILM.morceaux.length ? '' : 'disabled'}>
      <span class="echantillon" style="background-position:${(x.image % 4) / 3 * 100}% ${Math.floor(x.image / 4) / 3 * 100}%"></span><b>${x.nom}</b></button>`;
    const puce = (x) => `<button class="puce ${la.has(x.id) ? 'actif' : ''}" data-act="poserEffet" data-valeur="${x.id}" title="${x.dit || ''}" ${FILM.morceaux.length ? '' : 'disabled'}>${x.nom}</button>`;
    const de = (g) => EFFETS.filter((x) => x.groupe === g);
    return [FILM.morceaux.length ? 'Un effet commence à la tête de lecture' : 'Pose d’abord un clip dans le film', `
      <h3>Flashs${info('L’image devient blanche ou noire un court instant : beau sur une coupe ou sur une basse. Le panneau de droite règle sa durée et la façon dont il arrive et repart.')}</h3><div class="puces">${de('Flashs').map(puce).join('')}</div>
      <h3>Filtres du mode photo</h3><div class="cartes">${de('Filtres').map(carte).join('')}</div>
      <h3>Image</h3><div class="puces">${de('Image').map(puce).join('')}</div>
      <h3>Objectif</h3><div class="puces">${de('Objectif').map(puce).join('')}</div>
      <h3>Son${info('Il s’entend sur le son des clips et sur la musique, dans l’éditeur comme dans la vidéo. Le panneau de droite permet de choisir l’un ou l’autre, de doser l’effet et de le faire arriver doucement.')}</h3><div class="puces">${de('Son').map(puce).join('')}</div>`];
  },
  fiche(e) {
    const x = this.de(e.effet), deux = x?.genre === 'd', vif = x?.genre === 'f', max = Math.min(5, e.d);
    const curseur = (cle, nom, v, texte, min, haut, sous = '') => `<label class="reglage" title="${sous}"><span>${nom}</span><output>${texte}</output>
      <input type="range" class="${min < 0 ? 'deux-sens' : ''}" min="${min}" max="${haut}" value="${v}" data-reglage="${cle}" aria-label="${nom}"></label>`;
    return `${teteFiche({ signe: icone('effets', 18), titre: x?.nom || 'Effet inconnu', dessous: `${Temps.code(e.t)} à ${Temps.code(e.t + e.d)}`, fermer: 'data-act="choisirEffet" data-valeur=""', actes: [['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ['poubelle', 'Retirer (Suppr)', 'retirerEffet']] })}<div class="p-corps">
      ${x?.entier ? '' : curseur('force', 'Intensité', Math.round(e.force * 100), this.pourcent(e), deux ? -100 : 0, 100, deux ? `${x.moins} à gauche, ${x.plus} à droite` : '')
        + (vif ? curseur('duree', 'Durée', Math.round(e.d * 100), this.centiemes(e.d), 1, Math.max(200, Math.round(e.d * 100))) : '')
        + ['entree', 'sortie'].map((q) => curseur(q, q === 'entree' ? 'Arrive en' : 'Repart en', Math.round((e[q] || 0) * (vif ? 100 : 10)), vif ? this.centiemes(e[q] || 0) : Temps.court(e[q] || 0), 0, Math.round(max * (vif ? 100 : 10)))).join('')}
      ${x?.genre === 'o' ? choixFiche('Sur', 'timbreSur', e.sur || 'tout', [['tout', 'Tout'], ['clips', 'Les clips'], ['musique', 'La musique']]) : ''}
      ${vif ? '' : '<div class="bas"><button class="bt large" data-act="effetPartout">Sur tout le film</button></div>'}</div>`;
  },
};
