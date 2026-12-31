// Les VFX du film : fumées, feux, étincelles, explosions… tous ceux du jeu, posés dans la scène, sur leur piste, accrochés à ce que l'on veut.
// Un VFX : { id, nom, genre, t, d, prise, sujet, sujetNom, suivi, eteinte, deja, repete, son, doux, entree, sortie, points }, comme une lumière (lights.js), dont
// il reprend tout ce qui n'est pas écrit ici ; genre : son modèle. Un point garde aussi teinte, sat, clarte, opacite, force (0 à 100) et taille (en %).
const FAMILLES_VFX = {
  fumee: { nom: 'Fumée', ic: 'fumee', teinte: '#5d6672' }, feu: { nom: 'Feu', ic: 'feu', teinte: '#8a4527' }, etincelle: { nom: 'Étincelles', ic: 'etincelle', teinte: '#7a5f22' },
  explosion: { nom: 'Explosions', ic: 'explosion', teinte: '#7c3434' }, eau: { nom: 'Eau', ic: 'eau', teinte: '#2c5c78' }, divers: { nom: 'Divers', ic: 'feuille', teinte: '#41663f' },
};
/** Ce que l'on entend, dans l'ordre du moteur (core/vfx_sound.h) ; puis pour chaque modèle le sien, et sa hauteur. Les autres sont muets. */
const SONS_VFX = ['', 'explosion', 'brasier', 'feu', 'vapeur', 'eau', 'jet', 'gerbe', 'arc', 'claquement', 'meule', 'souffle', 'artifice'];
const BRUITS_VFX = {
  fumigene: ['vapeur', 0.8], vapeur: ['vapeur', 1], jetVapeur: ['vapeur', 1.15], brasier: ['brasier', 0.9], couve: ['feu', 0.8], camp: ['feu', 1], bucher: ['brasier', 1.05], baril: ['feu', 0.95], brasero: ['feu', 1.05], torche: ['feu', 1.2],
  moteur: ['brasier', 1.1], epave: ['brasier', 1], incendie: ['brasier', 0.8], flaque: ['feu', 0.9], mur: ['brasier', 1.05], fenetre: ['brasier', 0.95], torchere: ['souffle', 0.85], detresse: ['vapeur', 1.2], tuyere: ['souffle', 1], nitro: ['souffle', 1.5],
  court: ['arc', 1], gerbe: ['arc', 0.9], pluie: ['claquement', 1], boitier: ['claquement', 0.8], soudure: ['arc', 1.3], meuleuse: ['meule', 1], disqueuse: ['meule', 1.3], freins: ['meule', 0.8], cierge: ['vapeur', 1.4],
  moyenne: ['explosion', 1], grande: ['explosion', 0.8], petite: ['explosion', 1.3], voiture: ['explosion', 0.95], roquette: ['explosion', 1.1], grenade: ['explosion', 1.2], dynamite: ['explosion', 0.9], pompe: ['explosion', 0.75],
  aveuglante: ['explosion', 1.7], enAir: ['explosion', 0.7], artifice: ['artifice', 1], jet: ['jet', 1], geyser: ['jet', 0.8], fontaine: ['eau', 1], arroseur: ['eau', 1.2], incendieEau: ['jet', 0.9], embruns: ['jet', 1.2], vague: ['gerbe', 1], liasse: ['explosion', 1.8],
};
// famille, modèle, nom, nom dans le jeu, et : f, sa force se règle ; c, il part d'un coup ; av, les secondes qu'il lui faut pour s'installer ; h, posé à cette hauteur ; t, taille de départ.
const MODELES_VFX = [
  ['fumee', 'fumigene', 'Fumigène', 'exp_grd_smoke_grenade', { av: 5 }],
  ['fumee', 'colonne', 'Colonne épaisse', 'ent_amb_smoke_factory_stack_thick_sm', { av: 16 }],
  ['fumee', 'panache', 'Grand panache', 'ent_amb_smoke_factory_stack_thick_lrg', { av: 20 }],
  ['fumee', 'filet', 'Filet léger', 'ent_amb_smoke_factory_stack_thin_sm', { av: 14 }],
  ['fumee', 'brasier', 'Fumée d’incendie', 'ent_amb_fire_smoke_plume', { f: 1, av: 10 }],
  ['fumee', 'couve', 'Feu qui couve', 'ent_amb_smoke_smoulder_hay', { av: 6 }],
  ['fumee', 'rasante', 'Fumée rasante', 'ent_amb_smoke_slash_pile', { f: 1, av: 10 }],
  ['fumee', 'nappe', 'Brume de fumée', 'region_smoke_thick', { av: 10 }],
  ['fumee', 'toxique', 'Nuage toxique', 'region_dis_td_poison_fog', { av: 10 }],
  ['fumee', 'vapeur', 'Vapeur', 'ent_amb_steam_vent_round_lrg', { av: 5 }],
  ['fumee', 'jetVapeur', 'Jet de vapeur', 'ent_amb_steam_jet', { av: 4 }],
  ['fumee', 'noire', 'Échappement noir', 'veh_exhaust_coal_roll', { f: 1, av: 4 }],
  ['fumee', 'pneu', 'Fumée de pneu', 'wheel_burnout_hard', { f: 1, av: 6 }],
  ['feu', 'camp', 'Feu de camp', 'ent_amb_fire_campfire', { av: 4 }],
  ['feu', 'bucher', 'Bûcher', 'ent_amb_fire_bonfire', { av: 5 }],
  ['feu', 'baril', 'Baril en feu', 'ent_amb_fire_barrel', { av: 4 }],
  ['feu', 'brasero', 'Brasero', 'ent_amb_fire_firepit', { av: 4 }],
  ['feu', 'torche', 'Torche', 'ent_amb_fire_torch', { av: 3 }],
  ['feu', 'moteur', 'Moteur en feu', 'veh_engine_fire_wrecked_plume', { f: 1, av: 6, h: 0.6 }],
  ['feu', 'epave', 'Épave en feu', 'veh_wreck_fire', { f: 1, av: 6 }],
  ['feu', 'incendie', 'Grand incendie', 'veh_wreck_fire_plane_plume', { f: 1, av: 8 }],
  ['feu', 'flaque', 'Flaque en feu', 'fire_petrol_pool_molotov', { av: 4 }],
  ['feu', 'mur', 'Mur de feu', 'ent_amb_kit_amo_fire_linear', { f: 1, av: 4 }],
  ['feu', 'fenetre', 'Fenêtre en feu', 'ent_amb_kit_amo_fire_window', { av: 4 }],
  ['feu', 'torchere', 'Torchère', 'ent_amb_fire_refinery_flare', { av: 4 }],
  ['feu', 'detresse', 'Feu de détresse', 'proj_trail_flare', { av: 4, perd: [1, 0.08, 0.06] }],
  ['feu', 'tuyere', 'Réacteur', 'veh_plane_afterburner', { av: 2, h: 1 }],
  ['feu', 'nitro', 'Nitro', 'veh_exhaust_nitrous', { av: 1, h: 0.4, base: [1, 1, 1] }],
  ['feu', 'braises', 'Pluie de braises', 'ent_amb_fire_falling_embers', { f: 1, av: 4, h: 3 }],
  ['feu', 'nuee', 'Braises volantes', 'region_embers', { av: 6 }],
  ['etincelle', 'court', 'Court-circuit', 'ent_amb_electric_crackle', { f: 1, av: 2, h: 1.5 }],
  ['etincelle', 'gerbe', 'Arc électrique', 'ent_amb_electric_sparks_lrg', { f: 1, av: 2, h: 1.5 }],
  ['etincelle', 'pluie', 'Gerbe d’étincelles', 'ent_sht_electric_sparks', { c: 1, h: 1.5 }],
  ['etincelle', 'boitier', 'Boîtier qui saute', 'ent_dst_electric_atm', { c: 1, h: 1.2 }],
  ['etincelle', 'soudure', 'Soudure', 'ent_anm_tool_welding_sparks', { av: 2, h: 1 }],
  ['etincelle', 'meuleuse', 'Meuleuse', 'ent_anm_tool_angle_grinder_sparks', { f: 1, av: 2, h: 1 }],
  ['etincelle', 'disqueuse', 'Disqueuse', 'ent_anm_tool_cutoff_sparks', { f: 1, av: 2, h: 1 }],
  ['etincelle', 'freins', 'Métal qui frotte', 'veh_wheel_disc_brake_sparks', { f: 1, av: 2, h: 0.3 }],
  ['etincelle', 'cierge', 'Cierge magique', 'ent_amb_fire_sparkler', { av: 2, h: 1, base: [1, 1, 1] }],
  ['explosion', 'moyenne', 'Explosion', 'exp_grd_generic_med', { c: 1 }],
  ['explosion', 'grande', 'Grande explosion', 'exp_grd_generic_lrg', { c: 1 }],
  ['explosion', 'petite', 'Petite explosion', 'exp_grd_generic_sm', { c: 1 }],
  ['explosion', 'voiture', 'Voiture', 'exp_grd_veh_car', { c: 1 }],
  ['explosion', 'roquette', 'Roquette', 'exp_grd_rpg', { c: 1 }],
  ['explosion', 'grenade', 'Grenade', 'exp_grd_grenade', { c: 1 }],
  ['explosion', 'dynamite', 'Dynamite', 'exp_grd_dynamite', { c: 1 }],
  ['explosion', 'pompe', 'Pompe à essence', 'exp_grd_petrol_pump', { c: 1 }],
  ['explosion', 'aveuglante', 'Grenade aveuglante', 'exp_grd_flashbang', { c: 1 }],
  ['explosion', 'enAir', 'En plein ciel', 'exp_air_generic_lrg', { c: 1, h: 12 }],
  ['explosion', 'artifice', 'Feu d’artifice', 'exp_grd_firework', { c: 1, h: 10 }],
  ['eau', 'jet', 'Jet d’eau', 'ent_amb_fountain_spout', { f: 1, av: 4 }],
  ['eau', 'geyser', 'Geyser', 'ent_amb_fountain_jet', { f: 1, av: 5 }],
  ['eau', 'fontaine', 'Couronne d’eau', 'ent_amb_fountain_ring', { av: 4 }],
  ['eau', 'arroseur', 'Arroseur', 'ent_amb_fountain_sprinkler_medium', { f: 1, av: 4 }],
  ['eau', 'incendieEau', 'Bouche d’incendie', 'exp_grd_fire_hydrant', { f: 1, av: 5 }],
  ['eau', 'embruns', 'Embruns', 'water_cannon_spray', { f: 1, av: 4 }],
  ['eau', 'vague', 'Éclaboussure', 'ent_wtr_splash_cliff', { c: 1, f: 1 }],
  ['divers', 'feuilles', 'Feuilles au vent', 'ent_amb_wind_leaves_dry', { f: 1, av: 6, h: 1.5 }],
  ['divers', 'billets', 'Pluie de billets', 'ent_anm_paper_cash_make_it_rain_v3', { f: 1, av: 4, h: 2.5 }],
  ['divers', 'liasse', 'Billets projetés', 'exp_grd_breach_cash', { c: 1, h: 0.5 }],
  ['divers', 'journaux', 'Papiers projetés', 'ent_dst_paper_news', { c: 1, h: 0.5 }],
].map(([famille, id, nom, brut, o], rang) => ({ famille, id, nom, brut, rang, son: BRUITS_VFX[id], chaud: ['feu', 'etincelle', 'explosion'].includes(famille), ...o }));
const VFX = new Map(MODELES_VFX.map((x) => [x.id, x]));
/** Le numéro que le jeu donne à ce nom (core/vfx.h, numeroDe). */
const numeroVfx = (nom) => { let h = 0; for (const c of nom) { h = (h + c.charCodeAt(0)) >>> 0; h = (h + (h << 10)) >>> 0; h = (h ^ (h >>> 6)) >>> 0; } h = (h + (h << 3)) >>> 0; h = (h ^ (h >>> 11)) >>> 0; return (h + (h << 15)) >>> 0; };
/** Sa couleur : la teinte et la saturation, puis la clarté, qui l'assombrit ou la fait briller. Elle multiplie celle du jeu. Une flamme n'a presque pas de bleu et
 *  éblouit vite : ces facteurs, mesurés dans le jeu, donnent la teinte demandée. PERD : la couleur du jeu, que ce modèle oublie dès qu'on le teinte. */
const FLAMME = [0.45, 0.6, 3];
const teinteVfx = (p, x) => teinter(p.teinte, p.sat).map((v, i) => (x.perd ? v * p.sat / 100 + x.perd[i] * (1 - p.sat / 100) : v * (x.chaud ? (x.base || FLAMME)[i] : 1) ** (p.sat / 100)) * p.clarte / 100);

const Vfx = {
  __proto__: Lumieres,
  liste: 'vfx', cle: 'vfx', outil: 'vfx', lettre: 'v', nombres: ['teinte', 'sat', 'clarte', 'opacite', 'force', 'taille'],
  mots: { cette: 'ce VFX', la: 'le VFX', elle: 'il', e: '', sans: 'VFX' },
  envoyees: [], places: new Map(), chemin: null,
  cles: new Map(),  // un numéro pour chacun, que le jeu garde d'un ordre à l'autre

  modele: (c) => VFX.get(c.genre) || MODELES_VFX[0],
  famille(c) { return FAMILLES_VFX[this.modele(c).famille]; },
  voit() { return S.voirVfx ?? (Cameras.libre || S.outil === 'vfx' || !!S.vfx); },
  montree(c) { return this.dedans(c) || S.vfx === c.id; },

  // ---------------------------------------------------------------- ce que le jeu doit savoir
  ordre(m) {
    this.envoyees = [];
    const s = Cameras.suite(m);
    if (!s) return '';
    const n = (v, c = 3) => +(+v).toFixed(c), D = duree(), a = s.a;
    const l = FILM.vfx.filter((c) => !c.eteinte && c.t < s.fin - 1e-6 && c.t + c.d > m.debut + 1e-6 && c.points.length).map((c) => {
      const x = this.modele(c), bout = c.t + c.d, brut = numeroVfx(x.brut), la = c.prise === m.prise;
      if (!this.cles.has(c.id)) this.cles.set(c.id, this.cles.size + 1);
      this.envoyees.push(c.id);
      return [this.cles.get(c.id), brut >>> 16, brut & 0xffff, n(c.t), n(bout + (bout >= D - 0.01 ? 1 : 0)), n(a(c.t)), n(a(bout)), c.sujet === -2 ? -2 : la ? c.sujet ?? -1 : -1, c.suivi || 0, +!!x.c, n(x.c ? c.repete || 0 : 0), +!!c.deja, x.av || 4, +!!x.f, n(c.entree || 0), n(c.sortie || 0), +!!c.doux, +x.chaud, c.son > 0 && x.son ? SONS_VFX.indexOf(x.son[0]) : 0, x.son?.[1] || 1, n(((c.son || 0) / 100) ** 1.5)].join(',')
        + [...c.points].sort((p, q) => p.t - q.t).map((p) => `/${[n(p.t, 4), n(p.tc, 4), n(p.ta, 4), n(a(c.t + p.t), 4), ...p.p.map((v) => n(v, 4)), ...p.r.map((v) => n(v, 5)), ...teinteVfx(p, x).map((v) => n(v)), n(p.opacite / 100), n(p.taille / 100), n(p.force / 100)].join()}${Courbe.ordre(p)}`).join('');
    });
    return `${n(m.debut, 4)} ${n(m.de, 4)} ${n(s.l.at(-1).a)} ${l.join(';')}`.trim();
  },

  // ---------------------------------------------------------------- toucher la scène du bout d'un rayon
  rayons: new Map(), rayon: 0,
  /** Le premier obstacle entre A et B, ou null. */
  toucher(a, b) {
    const n = ++this.rayon, f = (v) => v.map((x) => x.toFixed(4)).join(' ');
    return new Promise((r) => { this.rayons.set(n, r); setTimeout(() => this.recevoirTouche(`${n} 0 0 0 0`), 700); Lecture.dire(`sonder ${n} ${f(a)} ${f(b)}`); });
  },
  recevoirTouche(m) { const [n, oui, ...p] = m.split(' ').map(Number), r = this.rayons.get(n); if (r) { this.rayons.delete(n); r(oui ? p : null); } },
  /** L'endroit que l'on regarde, au milieu de l'image : ce qui s'y trouve, sinon un peu devant. */
  async regarde(v) { const a = reperes(v.r)[1], p = await this.toucher(plus(v.p, a, 0.3), plus(v.p, a, 120)); return p || plus(v.p, a, Math.min(12, Math.max(3, v.map || 6))); },

  // ---------------------------------------------------------------- le montage
  nomNeuf(c) {
    const base = this.modele(c).nom, pris = new Set(FILM.vfx.map((x) => x.nom));
    for (let n = 1; ; n++) { const x = n > 1 ? `${base} ${n}` : base; if (!pris.has(x)) return x; }
  },
  async creer(genre, sur) {
    const x = VFX.get(genre);
    if (!x) return;
    if (!FILM.morceaux.length) return annoncer('Pose d’abord un clip dans le film.');
    if (Lecture.joue) Lecture.lire();
    if (S.t > duree() - sousImage()) return annoncer('La tête de lecture est à la fin du film : recule-la, le VFX commence où elle est.');
    const lui = sur && Fiche.montree().vif?.slice(1, 4).map(Number), v = await Cameras.pret() && await Cameras.pose();
    if (!v) return;
    const m = morceauA(S.t), T = S.t, s = Cameras.suite(places().find((q) => q.id === m.id)), p = lui || plus(await this.regarde(v), [0, 0, 1], x.h || 0);
    const c = { id: nouveau('v'), nom: '', genre, t: T, d: Math.max(image(), Math.min(s.fin - T, x.c ? 2 : 1e9)), prise: m.prise, sujet: sur?.n ?? null, sujetNom: sur?.nom, suivi: 0, eteinte: false, deja: !x.c && T < 0.05, repete: 0, doux: true, entree: 0, sortie: 0, points: [] };
    c.nom = this.nomNeuf(c);
    if (x.son) c.son = 100;
    c.points = [{ t: 0, teinte: 330, sat: 0, clarte: 100, opacite: 100, force: 100, taille: x.t || 100, ...this.capture(c, p, [0, 0, 0]) }];
    modifier(() => { FILM.vfx.push(c); });
    majAnnuler(); this.choisir(c.id);
    annoncer(sur ? `${c.nom} accroché à ${sur.nom}.` : `${c.nom} posé au milieu de l’image, à partir de la tête de lecture.`, 'bien');
  },
  /** Le même, avec un autre effet du jeu. Il change de nom s'il portait celui de son modèle. */
  genre(v) {
    this.changer((c) => {
      const base = this.modele(c).nom, sien = c.nom === base || c.nom.startsWith(`${base} `), y = VFX.get(v);
      c.genre = v; if (sien) { c.nom = ''; c.nom = this.nomNeuf(c); }
      if (y.c) c.deja = false;
      if (y.son && c.son == null) c.son = 100;
    });
  },
  async mettreIci() {
    const c = this.choisie(), v = c && await Cameras.pret() && await Cameras.pose();
    if (!v) return;
    if (!this.dedans(c)) return annoncer('Place la tête de lecture sur ce VFX.');
    const p = await this.regarde(v);
    this.ecrire(c, plus(p, [0, 0, 1], this.modele(c).h || 0), this.places.get(c.id)?.r || c.points[this.rang(c)].r); Cameras.finirGeste(); this.maj();
  },
  /** Au sol, juste en dessous. */
  async auSol() {
    const c = this.choisie(), o = c && this.places.get(c.id);
    if (!o || !this.dedans(c)) return annoncer('Place la tête de lecture sur ce VFX.');
    const p = await this.toucher(plus(o.p, [0, 0, 1], 0.4), plus(o.p, [0, 0, 1], -80));
    if (!p) return annoncer('Aucun sol sous lui.');
    this.ecrire(c, p, o.r); Cameras.finirGeste(); this.maj();
  },

  // ---------------------------------------------------------------- sur la table de montage
  hauteur() { return Math.max(30, this.rangees().n * Temps.haut(26) + 4); },
  bloc(c, rang, x, k) {
    const l = Temps.large(c.d * k), g = this.modele(c), r = this.rang(c), p = (v) => Math.min(100, (v / c.d) * 100), q = c.points[r];
    if (S.vfx === c.id) this.rangIci = r;
    const coups = g.c && c.repete > 0 ? Array.from({ length: Math.min(200, Math.floor((c.d - 0.01) / c.repete)) }, (_, i) => `<i class="coup" style="left:${((i + 1) * c.repete * k).toFixed(1)}px"></i>`).join('') : '';
    return `<button class="bloc effet vfx ${S.vfx === c.id ? 'choisi' : ''} ${c.eteinte ? 'eteinte' : ''} ${g.c ? 'coups' : ''} ${Temps.mince(l)}" data-vfx="${c.id}" title="${echapper(c.nom)}, ${g.nom.toLowerCase()}" style="left:${x}px;width:${l}px;top:${2 + rang * Temps.haut(26)}px;height:${Temps.haut(26) - 2}px;--famille:${this.famille(c).teinte}">
      ${c.entree && !g.c ? `<i class="fondu" style="width:${p(c.entree)}%"></i>` : ''}${c.sortie && !g.c ? `<i class="fondu s" style="width:${p(c.sortie)}%"></i>` : ''}${coups}
      ${l > 34 ? icone(this.famille(c).ic, 14) : ''}<span>${echapper(c.nom)}</span>${q.sat > 4 && l > 60 ? `<b class="pastille" style="--lueur:${couleurDe(q)}"></b>` : ''}${l > 190 && c.sujet != null ? `<small>${echapper(c.sujet === -2 ? 'caméra' : c.sujetNom || '')}</small>` : ''}
      ${l > 13 ? this.pointsBloc(c, l, r, k) : ''}<u data-bord="g"></u><u data-bord="d"></u></button>`;
  },

  // ---------------------------------------------------------------- dans l'image
  tracer(outils) {
    const { g, vers, v, L, H, cibles } = outils;
    for (const c of FILM.vfx) {
      const o = this.places.get(c.id), choisi = S.vfx === c.id;
      if (!o || !this.montree(c)) continue;
      if (choisi) this.cheminer(outils, c);
      const e = vers(o.p);
      if (!e || ecart(o.p, v.p) < 0.3 || e[0] < -40 || e[0] > L + 40 || e[1] < -30 || e[1] > H + 30) continue;
      const croix = !choisi || Gizmo.mode() !== 'd';
      if (croix) { g.lineCap = 'round'; for (const [col, l] of [['#0009', 5], [choisi ? '#ff8db7' : '#fff', 2.5]]) { g.beginPath(); for (const [x, y] of [[0, 1], [1, 0], [0.62, 0.62], [-0.62, 0.62]]) { g.moveTo(e[0] - x * 15, e[1] - y * 15); g.lineTo(e[0] + x * 15, e[1] + y * 15); } g.strokeStyle = col; g.lineWidth = l; g.stroke(); } }
      if (!Cameras.natif) {
        g.font = '400 13.5px Outfit, "Segoe UI", sans-serif'; g.textBaseline = 'middle';
        const w = g.measureText(Langue.dire(c.nom)).width + 18, x = Math.min(L - w - 4, Math.max(4, e[0] - w / 2)), y = Math.min(H - 30, Math.max(4, e[1] + 22));
        g.beginPath(); g.roundRect(x, y, w, 25, 2); g.fillStyle = choisi ? '#ff8db7' : '#1b1b26eb'; g.fill(); g.fillStyle = choisi ? '#15151c' : '#fff'; g.fillText(Langue.dire(c.nom), x + 9, y + 13);
        cibles.push({ quoi: 'vfx', par: this, id: c.id, x, y, l: w, h: 25 });
      }
      cibles.push({ quoi: 'vfx', par: this, id: c.id, x: e[0] - 16, y: e[1] - 16, l: 32, h: 32 });
    }
  },

  // ---------------------------------------------------------------- les panneaux
  image: (x) => `<span class="echantillon vfx" style="background-position:${(x.rang % 8) / 7 * 100}% ${Math.floor(x.rang / 8) / 7 * 100}%"></span>`,
  panneau() {
    const vide = !FILM.morceaux.length, l = [...FILM.vfx].sort((a, b) => a.t - b.t), f = FAMILLES_VFX[S.familleVfx] ? S.familleVfx : 'fumee';
    return [vide ? 'Pose d’abord un clip dans le film' : 'Posé sur ce que tu regardes, à la tête de lecture', `
      <div class="puces trois familles">${Object.entries(FAMILLES_VFX).map(([id, x]) => `<button class="puce ${id === f ? 'actif' : ''}" aria-pressed="${id === f}" data-act="familleVfx" data-valeur="${id}">${icone(x.ic, 17)}${x.nom}</button>`).join('')}</div>
      <div class="cartes">${MODELES_VFX.filter((x) => x.famille === f).map((x) => `<button class="carte" data-act="creerVfx" data-valeur="${x.id}" ${vide ? 'disabled' : ''}>${this.image(x)}<b>${x.nom}</b></button>`).join('')}</div>
      <h3>Dans l’image</h3>${bascule('Voir où ils sont', 'voirVfx', this.voit(), 'Le VFX choisi se déplace (G), se tourne (R) et change de taille (T) avec les poignées posées dessus.')}
      <h3>VFX du film</h3>${l.length ? `<ul class="lignes">${l.map((c) => `<li><button class="${S.vfx === c.id ? 'actif' : ''}" data-act="choisirVfx" data-valeur="${c.id}">${icone(this.famille(c).ic, 16)}<span>${echapper(c.nom)}${c.eteinte ? '<em>caché</em>' : ''}</span><time>${Temps.code(c.t)}</time></button></li>`).join('')}</ul>`
        : '<p class="aide">Aucun pour l’instant.</p>'}`];
  },
  CURSEURS: {
    teinte: Lumieres.CURSEURS.teinte, cap: Lumieres.CURSEURS.cap, pente: Lumieres.CURSEURS.pente, pivot: Lumieres.CURSEURS.pivot,
    sat: { nom: 'Saturation', dit: (p) => `${Math.round(p.sat)} %`, min: 0, max: 100, dit_: 'À zéro, il garde la couleur que lui donne le jeu' },
    clarte: { nom: 'Clarté', dit: (p) => `${Math.round(p.clarte)} %`, min: 0, max: 300, dit_: 'À gauche, plus sombre jusqu’au noir ; à droite, plus clair' },
    opacite: { nom: 'Opacité', dit: (p) => `${Math.round(p.opacite)} %`, min: 0, max: 100 },
    taille: { nom: 'Taille', dit: (p) => `${Math.round(p.taille)} %`, min: 0, max: 100, de: (p) => Math.round(Math.log(p.taille / 5) / Math.log(200) * 100), met: (p, v) => { p.taille = Math.abs(v - 57) < 1 ? 100 : Math.round(5 * 200 ** (v / 100)); } },
    force: { nom: 'Quantité', dit: (p) => `${Math.round(p.force)} %`, min: 0, max: 100 },
    repete: { nom: 'Se répète', lum: true, de: (c) => Math.round((c.repete || 0) * 10), dit: (c) => (c.repete ? `toutes les ${Temps.court(c.repete)}` : 'non'), min: 0, max: 100, met: (c, v) => { c.repete = v / 10; } },
    son: { nom: 'Volume', lum: true, de: (c) => c.son, dit: (c) => `${Math.round(c.son)} %`, min: 1, max: 200, met: (c, v) => { c.son = v; } },
    entree: { ...Lumieres.CURSEURS.entree, nom: 'Apparaît en' }, sortie: { ...Lumieres.CURSEURS.sortie, nom: 'Disparaît en' },
  },
  fiche(c) {
    const g = this.modele(c), p = c.points[this.rang(c)], k = (...l) => l.map((x) => this.curseur(x, c, p)).join(''), m = morceauA(Math.max(c.t, Math.min(S.t, c.t + c.d - 0.01)));
    const etranger = m && m.prise !== c.prise && c.sujet >= 0 && c.sujet != null, neutre = p.sat === 0 && p.clarte === 100;
    const corps = {
      aspect: () => `<div class="ligne"><span>Couleur</span><button class="bt" data-act="couleurVfx" ${neutre ? 'disabled' : ''} title="Reprendre la couleur que lui donne le jeu">Celle du jeu</button></div>
        ${k('teinte', 'sat', 'clarte', 'opacite')}<div class="ecart"></div>${k('taille')}${g.f ? k('force') : ''}
        ${g.son ? `<div class="ecart"></div>${bascule('Son', 'vfxSon', c.son > 0, 'On l’entend de là où est la caméra : plus fort de près, à gauche ou à droite, ralenti avec le clip. Il est aussi dans la vidéo exportée.')}${c.son > 0 ? k('son') : ''}` : ''}
        <h3>Modèle</h3><div class="puces trois">${MODELES_VFX.filter((x) => x.famille === g.famille).map((x) => `<button class="puce ${x === g ? 'actif' : ''}" aria-pressed="${x === g}" title="${x.nom}" data-act="genreVfx" data-valeur="${x.id}">${x.nom}</button>`).join('')}</div>`,
      place: () => `${choixFiche('Accroché', 'accrocherVfx', c.sujet == null ? 'rien' : c.sujet === -2 ? 'camera' : 'sujet', [['rien', 'Au décor'], ['camera', 'Caméra'], ['sujet', 'Sujet']], 'Une voiture, un objet ou un personnage : choisis-le dans la liste du bas, ou clique-le dans « Dans le film ». Le VFX garde sa place par rapport à lui et le suit.')}
        ${c.sujet >= 0 && c.sujet != null ? `<dl class="faits"><dt>Son sujet</dt><dd>${echapper(c.sujetNom || 'personne')}</dd></dl>${choixFiche('Il suit', 'suiviVfx', String(c.suivi || 0), [['0', 'Tout'], ['1', 'Direction'], ['2', 'Place']])}` : ''}
        ${k('cap', 'pente', 'pivot')}<button class="bt large" data-act="vfxAuSol">${icone('sol')}Poser au sol</button>
        ${c.sujet === -2 ? '' : this.proches(c, 'vfxA')}
        ${etranger ? '<p class="aide tard">Son sujet n’est pas dans ce clip : ici, il reste sur place.</p>' : ''}`,
      mouvement: () => `${g.c ? k('repete') : k('entree', 'sortie')}
        ${g.c ? '' : bascule('Déjà là au début', 'vfxDeja', c.deja, 'Allumé, la fumée ou le feu est déjà installé quand il commence. Éteint, on le voit naître.')}${bascule('Visible', 'vfxVisible', !c.eteinte)}
        ${c.points.length > 1 && (!c.points[0].courbe || !c.points.at(-2).courbe) ? bascule('Bouts en douceur', 'vfxDoux', c.doux, 'En allure fluide, il démarre et s’arrête doucement au premier et au dernier point.') : ''}
        ${Courbe.section(c) || '<p class="aide">Ajoute un deuxième point pour le faire bouger, grandir ou changer de couleur.</p>'}`,
    };
    if (!corps[S.onglets.vfx]) S.onglets.vfx = 'aspect';
    return `${teteFiche({ signe: icone(this.famille(c).ic, 18), titre: echapper(c.nom), nom: 'nom-vfx', dessous: `${Temps.code(c.t)} à ${Temps.code(c.t + c.d)}`, fermer: 'data-act="choisirVfx" data-valeur=""', actes: [['copie', 'Dupliquer', 'dupliquerVfx'], ['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ['poubelle', 'Supprimer (Suppr)', 'retirerVfx']] })}
      <div class="p-haut"><button class="bt large" data-act="vfxIci" title="Le poser sur ce qui est au milieu de l’image">${icone('viseur')}Poser sur ce que je regarde</button>
      ${rangeePoints(c, 'Pour le faire bouger, grandir ou changer de couleur : avance la tête de lecture, ajoute un point avec +, puis déplace ou règle le VFX.')}
      ${onglets('vfx', [['aspect', 'Aspect'], ['place', 'Place'], ['mouvement', 'Mouvement']])}</div>
      <div class="p-corps">${corps[S.onglets.vfx]()}</div>`;
  },
  /** La couleur que lui donne le jeu, sur tous ses points. */
  neutre() { this.changer((c) => { for (const p of c.points) Object.assign(p, { sat: 0, clarte: 100 }); }); },
  /** Dans la fiche de quelqu'un ou de quelque chose : de quoi l'enflammer. */
  pour(x) {
    const c = this.choisie(), choix = ['fumigene', 'noire', 'moteur', 'epave', 'nitro', 'gerbe', 'moyenne', 'pluie'];
    return section('o-vfx', 'VFX', `<div class="puces deux">${choix.map((id) => `<button class="puce" data-act="vfxPour" data-valeur="${id} ${x.n}" title="L’accrocher à ${echapper(x.nom)}">${icone(FAMILLES_VFX[VFX.get(id).famille].ic, 16)}${VFX.get(id).nom}</button>`).join('')}</div>
      ${c ? `<div class="actions"><button class="bt large" data-act="vfxA" data-valeur="${x.n}">${icone('suivre')}Y accrocher ${echapper(c.nom)}</button></div>` : ''}`);
  },
  BASCULES: {
    voirVfx: (v) => { S.voirVfx = v; Lecture.regler(); Vfx.maj(); garder(); },
    vfxDeja: (v) => Vfx.changer((c) => { c.deja = v; }),
    vfxDoux: (v) => Vfx.changer((c) => { c.doux = v; }),
    vfxSon: (v) => Vfx.changer((c) => { c.son = v ? 100 : 0; }),
    vfxVisible: (v) => Vfx.changer((c) => { c.eteinte = !v; }),
  },
};
/** Ce qui est choisi parmi ce qui a des points : la caméra, la lumière ou le VFX. */
const porteur = () => [Cameras, Lumieres, Vfx].find((m) => m.choisie());
