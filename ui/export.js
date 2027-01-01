// L'export : la page « Rendre la vidéo ». L'image du jeu à gauche, les réglages à droite, la bande du film en bas, où l'on choisit un passage et qui se
// remplit pendant le rendu. C'est ici que tout se mène : ouvrir chaque clip à sa place, donner au jeu les instants de chaque image, attendre qu'il les ait
// rendues (core/export.h). Une image du film n'attend pas l'horloge : le jeu prend le temps qu'il lui faut pour chacune.
/** Avant l'angle, le flou se réglait en pour cent d'un vingt-quatrième de seconde, à toutes les cadences : FORCE garde ce temps de pose tant que l'on ne
    touche pas à l'angle. Le flou éteint et jamais réglé prend simplement l'angle du cinéma. */
const exportAncien = (r) => {
  if (!r) return r;
  const { force, angle, mises, ...reste } = r, l = mises ? { ...reste, mises } : reste;
  if (Number.isFinite(angle)) return { ...l, angle };
  return !Number.isFinite(force) || (angle === undefined && !r.flou && force === 50) ? l : { ...l, force, angle: null };
};
const Export = {
  RES: { '1080p': 1080, '1440p': 1440, '4K': 2160 },
  QUALITES: ['Normale', 'Haute', 'Maximale'],
  CADENCES: ['24', '30', '60', '120', '144'],
  CHAUFFE: 2,         // secondes jouées avant chaque clip sans être gardées : la fumée, les vêtements et les cheveux sont déjà en mouvement
  reglages: Object.assign({ res: '4K', qualite: 'Haute', codec: '', son: true, flou: false, angle: 180, instants: null, neuronal: false, dose: 50, vite: 42, mises: {}, couchee: false }, (() => { try { return exportAncien(JSON.parse(localStorage.getItem('export'))); } catch { return null; } })()),
  passage: null,      // [début, fin] dans le film ; null : tout le film
  nom: null,          // null : celui du projet
  disque: { dossier: '', noms: [], libre: null, ici: null },
  ecran: null,        // l'image du jeu, en pixels
  cours: null,        // le rendu en cours, ou le dernier
  tour: 0, guet: null,
  dlss5: null,        // le DLSS 5 se laisse-t-il allumer ; null : on ne l’a pas encore essayé
  compteur: null,     // le compteur d'images de Tequila se laisse-t-il éteindre
  rythme: null,       // ViceCut passe-t-il à chaque image du jeu ; sinon, l’export répartit le temps
  natif: null,        // le jeu a-t-il pu couper le DLSS ; null : il ne l'a pas encore dit
  vue: null,          // l'aperçu : { cle, change, etat, url, loupe } tant qu'il est allumé

  // ---- la page
  ouvrir() {
    if (!FILM.morceaux.length) return annoncer('Le film est vide : ajoute d’abord un clip à la table de montage.');
    const perdu = FILM.morceaux.find((m) => !prise(m.prise));
    if (perdu) return annoncer('Un clip du film est introuvable : retire-le avant de rendre la vidéo.');
    if (Lecture.joue) Lecture.lire();
    if (Cameras.libre) Cameras.sortir();
    Cameras.lacher(); if (Scene.montre) Scene.montrer(null);
    S.nue = false; S.effet = null; S.rendu = 'reglages'; this.passage = null;
    if (this.projet !== FILM.id) this.nom = null;
    this.projet = FILM.id;
    dessinerEditeur(); this.demander(); this.reglerDlss(); this.battre();
    if (!Lecture.demandee) Lecture.suivre(); else Lecture.regler();
  },
  fermer() {
    if (S.rendu === 'cours') return this.demanderArret();
    this.eteindre(); this.dire('natif 0');
    S.rendu = null; dessinerEditeur(); Lecture.regler(); garder();
  },
  /** Le DLSS coupé tant que la page est là, et le DLSS 5 allumé s’il est demandé. Le jeu remet le choix du joueur quand elle se ferme (« natif 0 »). */
  reglerDlss() { this.dire('natif 1'); this.reglerDlss5(); },
  reglerDlss5() { const r = this.reglages; this.dire(`dlss5 ${r.neuronal ? r.dose : 0}`); },
  demander() { hote.envoyer({ t: 'videos' }); Lecture.dire('film taille'); if (!hote.reel) FauxExport.disque(); },
  garder() { localStorage.setItem('export', JSON.stringify(this.reglages)); },
  html: () => (S.rendu ? '<section class="r-bas" id="r-bas"></section><aside class="r-cote" id="r-cote"></aside>' : ''),
  dessiner() { if (!S.rendu) return; this.bande(); this.cote(); },

  // ---- ce que donnent les réglages
  taille(res = this.reglages.res) {
    const [a, b] = FILM.format.replace(',', '.').split(':').map(Number), H = this.RES[res], pair = (v, n) => Math.ceil(v / n - 0.01) * n;
    if (a < b) return [H, pair(H * (b / a), 2)];
    // Le 21:9 suit les tailles usuelles des moniteurs ultrawide et de YouTube, pas le rapport 2,333 exact qui ne correspond à aucun écran :
    // 2560 × 1080, 3440 × 1440, 5120 × 2160 (hauteur du préréglage, tous les nombres pairs et multiples de 8).
    if (FILM.format === '21:9') return { '1080p': [2560, 1080], '1440p': [3440, 1440], '4K': [5120, 2160] }[res];
    if (a / b <= 16 / 9 + 0.01) return [pair(H * (a / b), 4), H];
    // Plus large que le 16:9 : le cinéma (2,39:1) garde la largeur du 16:9 et rogne la hauteur ; le 32:9 garde la hauteur et allonge la largeur.
    return FILM.format === '2,39:1' ? [H * 16 / 9, pair((H * 16 / 9) * (b / a), 4)] : [pair(H * (a / b), 4), H];
  },
  /** Le rapport largeur/hauteur réel de la vidéo voulue : masques et pyramides des caméras suivent lui, pas l'étiquette du format. */
  aspect() { const [l, h] = this.taille(); return l / h; },
  /** Tournée d'un quart de tour, pour TikTok : seul un film en largeur peut l'être. */
  couchee() { const [l, h] = this.taille(); return !!this.reglages.couchee && l > h; },
  /** La taille du fichier. */
  fichier(t = this.taille()) { return this.couchee() ? [t[1], t[0]] : t; },
  /** H.265 en 4K : deux fois moins lourd à qualité égale. Le H.264 s'arrête à 4096 pixels de côté et au niveau 5.2, 2 073 600 blocs de 16 × 16 par
      seconde : la 4K jusqu'à 60 images par seconde, le 16:9 en 1440p jusqu'à 144, le 21:9 en 1440p jusqu'à 60. */
  codecs() { const [l, h] = this.taille(); return Math.max(l, h) > 4096 || Math.ceil(l / 16) * Math.ceil(h / 16) * +FILM.ips > 2073600 ? ['H.265'] : ['H.265', 'H.264']; },
  codec() { const l = this.codecs(), v = this.reglages.codec || (this.reglages.res === '4K' ? 'H.265' : 'H.264'); return l.includes(v) ? v : l[0]; },
  debit() {
    const [l, h] = this.taille(), x = (this.reglages.qualite === 'Normale' ? 30 : 60) * ((l * h) / 2073600) ** 0.85 * (+FILM.ips / 60) ** 0.6;
    return Math.round(x * (this.codec() === 'H.265' ? 0.7 : 1)) * 1e6;
  },
  source() { return this.ecran || [etat.l, etat.h]; },
  /** Ce qui reste de la hauteur du jeu dans un film plus large que l'écran, en %. */
  hauteurGardee() { const [sl, sh] = this.source(); return Math.min(100, Math.round(100 * (sl / sh) / this.aspect())); },
  /** Combien de prises de vue par côté pour que chaque pixel de la vidéo soit vraiment calculé par le jeu. */
  prises(res) { const [l, h] = this.taille(res), [sl, sh] = this.source(), k = Math.min(sl / l, sh / h); return Math.min(4, Math.max(1, Math.ceil(1 / k - 0.01))); },
  /** Avec le flou, le temps ne s'arrête plus sur chaque image : SOUS instants d'une image à la suivante, dont l'obturateur garde les EXPO derniers (ils
      peuvent déborder sur l'image d'avant), ou qui se serrent dans la part OUVERT de l'image s'il se ferme avant. */
  poses(q = this.reglages.qualite) {
    const c = this.prises(), rang = this.QUALITES.indexOf(q), f = this.flou(c * c, rang, q === this.reglages.qualite ? this.reglages.instants : null), pose = [2, 4, 6][rang], max = rang === 2;
    return { ...(c > 1 ? { pose, cote: c, repos: max ? 3 : 2, gardees: max ? 2 : 1, net: 0.6 } : { pose, cote: 1, repos: max ? 8 : 4, gardees: max ? 4 : 2, net: 0 }), ...f };
  },
  INSTANTS: 64,       // au-delà, la traînée ne change plus à l'œil ; le cœur en tient 256 (core/export.h)
  DENSE: 4320,        // par seconde de pose : à 144 images par seconde l'obturateur s'ouvre 3 ms, rien n'a le temps d'aller loin et seize suffisent
  /** Le temps de pose, en images de la vidéo : 180° font une demi-image. Un réglage d'avant l'angle peut en faire plusieurs. */
  pose() { const r = this.reglages; return r.angle == null ? (r.force / 2400) * +FILM.ips : r.angle / 360; },
  angle() { return Math.round(this.pose() * 360); },
  /** Le plus d'échantillons utiles, sous C décalages. Le jeu n'avance pas de moins d'un soixante-millième de seconde (ARRET, core/export_clock.h). */
  plafond(c) {
    const p = this.pose(), e = p / +FILM.ips, u = Math.max(4, c), utile = Math.min(this.INSTANTS, Math.ceil(Math.max(16, this.DENSE * e) / u - 1e-6) * u);
    return p >= 1 ? Math.max(utile, Math.round(p) * c) : Math.min(utile, Math.max(8, c, Math.floor((e * 60000) / c) * c));
  },
  /** VOULUS : combien d'instants fondre dans une image ; null, autant qu'en demande la qualité. */
  flou(c, rang, voulus) {
    const pose = this.pose(), e = pose / +FILM.ips, large = Math.max(1, pose), par = (v) => Math.max(1, Math.ceil(v / c - 1e-6)) * c, dense = [720, 1440, 4320][rang], mini = [8, 16, 32][rang];
    if (!this.reglages.flou || !(pose > 0)) return { sous: 0, expo: 1, ouvert: 1 };
    const ouvert = pose > 0.999 ? 1 : +pose.toFixed(4), max = this.plafond(c);
    if (!voulus) {
      const sous = par(Math.max(dense * e, mini) / large), expo = Math.max(sous, Math.round((large * sous) / c) * c);
      if (expo <= max) return { sous, expo, ouvert };
    }
    const n = Math.min(voulus || max, max) / c;
    let mieux = null;
    for (let m = 1; m * c <= max; m++) {  // des comptes entiers : le plus près du nombre voulu, sans trahir le temps de pose
      const g = Math.max(m, Math.round(large * m));
      if (g * c > max) break;
      const perte = Math.abs(g / n - 1) + 2 * Math.abs(g / m / large - 1);
      if (!mieux || perte < mieux.perte - 1e-9) mieux = { perte, sous: m * c, expo: g * c };
    }
    return { sous: mieux.sous, expo: mieux.expo, ouvert };
  },
  /** Images du jeu pour une image de la vidéo. */
  parImage(p = this.poses()) { const k = +FILM.ips; return p.sous ? p.sous + (p.ouvert < 1 ? this.sauts((1 - p.ouvert) / k, p.ouvert / k / p.sous) : 0) : p.pose + p.cote ** 2 * p.repos + 4; },
  /** L'obturateur reste fermé FERME secondes, un instant en dure OUVERT : en combien d'images du jeu on le passe (sautsVite, core/export_frames.h). */
  sauts: (ferme, ouvert) => Math.max(ferme > 2 * ouvert ? 2 : 1, Math.ceil(ferme / Math.max(0.01, ouvert) - 0.01)),
  /** Les réglages, comme core/export.h les lit. */
  ordrePoses: (p) => [`${p.pose} ${p.cote} ${p.repos} ${p.gardees} ${p.net}`, `${p.sous} ${p.expo} ${p.ouvert}`],
  bornes() { return this.passage || [0, duree()]; },
  nombre() { const [a, b] = this.bornes(); return Math.max(1, Math.round((b - a) * +FILM.ips)); },
  poids() { const [a, b] = this.bornes(); return ((b - a) * (this.debit() + (this.reglages.son ? 192000 : 0))) / 8; },
  /** Le temps de rendu attendu, en secondes, d'après la vitesse et les mises en place des derniers. */
  attente(q) { return (this.nombre() * this.parImage(this.poses(q))) / this.vitesse() + this.mises(this.plan()) + 2; },
  /** Ouvrir les clips du PLAN et mettre leur scène en route, en secondes : ce que le clip a pris la dernière fois, sinon la moyenne d'un clip léger. */
  mises(plan) { const r = this.reglages; return plan.reduce((s, x) => s + (x.suite ? 1 : r.mises[x.m.prise] ?? 6 + (x.chauffe.length * 2 + 42) / this.vitesse()), 0); },
  retenirMise(e, s) {
    if (e.suite) return;
    const { [e.m.prise]: _, ...l } = this.reglages.mises;
    this.reglages.mises = Object.fromEntries([...Object.entries(l).slice(-39), [e.m.prise, +Math.min(300, Math.max(2, s)).toFixed(1)]]);
  },
  /** Un morceau vient de finir : le temps avant sa première image est sa mise en place, le reste donne la vitesse. */
  mesurer(e, c, ticks) {
    const { depart, n, premiere: p } = c.morceau, fin = performance.now();
    if (!p) return;
    if (c.n > p.n) { c.vues += (c.n - p.n) * ticks; c.temps += (fin - p.t) / 1000; }
    this.retenirMise(e, (p.t - depart) / 1000 - (p.n - n) * (c.vues ? c.temps / c.vues : 1 / this.vitesse()) * ticks);
  },
  /** La vitesse du rendu, en images du jeu par seconde. Sans flou, chacune prend bien plus longtemps (18 contre 32 dans le même clip) : deux vitesses. */
  vitesse() { const r = this.reglages; return (!this.poses().sous && r.viteNet) || r.vite; },
  /** Un rendu court la dit mal : il compte moins. */
  retenirVitesse(v, images) { const k = Math.min(1, images / 300); this.reglages[this.poses().sous ? 'vite' : 'viteNet'] = Math.min(200, Math.max(8, this.vitesse() * (1 - k) + v * k)); },
  propre: (s) => s.replace(/[<>:"/\\|?*\u0000-\u001f]/g, ' ').replace(/\s+/g, ' ').replace(/[. ]+$/, '').trim().slice(0, 100) || Langue.dire('Film sans titre'),
  /** Le nom écrit, ou le suivant de libre : une vidéo n'en remplace jamais une autre. */
  nomLibre() {
    const n = this.propre(this.nom ?? Langue.nom(FILM.nom)), pris = new Set(this.disque.noms.map((x) => x.toLowerCase()));
    if (!pris.has(n.toLowerCase())) return n;
    let i = 2; while (pris.has(`${n} ${i}`.toLowerCase())) i++;
    return `${n} ${i}`;
  },
  octets: (o) => (o >= 995e6 ? `${(o / 1e9).toFixed(1).replace('.', ',')} Go` : `${Math.max(1, Math.round(o / 1e6))} Mo`),
  /** Le temps qu'il a fallu, à la seconde près ; « temps » arrondit ce qui n'est qu'estimé. */
  mis(s) { const t = Math.round(s), d = (v) => String(v).padStart(2, '0'); return t < 60 ? `${t} s` : t < 3600 ? `${Math.floor(t / 60)} min ${d(t % 60)} s` : `${Math.floor(t / 3600)} h ${d(Math.floor((t % 3600) / 60))}`; },
  temps: (s) => (s < 55 ? `${Math.max(1, Math.round(s / 5) * 5)} s` : s < 3570 ? `${Math.max(1, Math.round(s / 60))} min` : `${Math.floor(s / 3600 + 0.01)} h ${String(Math.round((s % 3600) / 60) % 60).padStart(2, '0')}`),
  fois: ([l, h]) => `${l} × ${h}`,
  manque() { const d = this.disque, p = this.poids() * 1.3; return (d.libre != null && d.libre < p) || (d.ici != null && d.ici < p * (d.meme ? 2 : 1)); },

  // ---- le panneau de droite
  cote() {
    const c = $('#r-cote'); if (!c) return;
    const actif = document.activeElement?.id === 'r-nom';
    if (actif && S.rendu === 'reglages') return this.chiffres();
    const y = $('.p-corps', c)?.scrollTop || 0;
    c.innerHTML = { reglages: () => this.page(), cours: () => this.pendant(), fini: () => this.fini(), rate: () => this.rate() }[S.rendu]();
    const corps = $('.p-corps', c); if (corps) corps.scrollTop = y;
    c.querySelectorAll('input[type=range]').forEach(remplir);
    Bulle.verifier(); if (S.rendu === 'reglages') this.chiffres();
  },
  reglagesDe: (nom, act, actif, l, aide) => `<h3>${nom}${info(aide || '')}</h3><div class="segments" role="group" aria-label="${nom}">${l.map((v) => `<button class="${v === actif ? 'actif' : ''}" aria-pressed="${v === actif}" data-act="${act}" data-valeur="${v}">${v}</button>`).join('')}</div>`,
  page() {
    const r = this.reglages, d = this.disque.dossier;
    return `<header class="p-tete"><div><h2>Rendre la vidéo</h2></div><button class="bt nu" title="Revenir au montage (Échap)" aria-label="Revenir au montage" data-act="fermerRendu">${icone('fermer', 16)}</button></header>
      <div class="p-corps">
        <label class="champ"><span>Nom de la vidéo</span><input type="text" id="r-nom" value="${echapper(this.nom ?? Langue.nom(FILM.nom))}" maxlength="100" spellcheck="false"></label>
        <button class="r-dossier" data-act="choisirVideos" title="Changer de dossier&#10;${echapper(d)}">${icone('dossier', 16)}<span><bdi>${echapper(d || 'Vidéos')}</bdi></span><b>Changer</b></button>
        <div class="formats">${this.reglagesDe('Format', 'format', FILM.format, FORMATS, '21:9 et 32:9 : les formats ultrawide des moniteurs. 21:9 : 2560 × 1080, 3440 × 1440, 5120 × 2160 ; 32:9 : 3840 × 1080, 5120 × 1440, 7680 × 2160.')}</div>
        ${this.reglagesDe('Résolution', 'rRes', r.res, Object.keys(this.RES))}<p class="r-note" id="r-taille"></p><p class="r-note" id="r-rogne" hidden></p>
        ${this.taille()[0] > this.taille()[1] ? `<div class="r-son">${bascule('Vidéo sur le côté', 'rCouchee', r.couchee, 'Pour TikTok, les Shorts et les Reels : l’image est tournée d’un quart de tour et remplit tout l’écran du téléphone. On la regarde en le couchant sur sa gauche. Un film en 16:9 y tient sans aucune bande noire.')}</div>` : ''}
        ${this.reglagesDe('Images par seconde', 'ips', FILM.ips, this.CADENCES)}
        ${this.reglagesDe('Qualité', 'rQualite', r.qualite, this.QUALITES, 'Haute laisse à chaque image le temps de se poser et garde plus de détails dans la nuit, la fumée et les mouvements rapides. Le rendu est un peu plus long, le fichier deux fois plus lourd. Maximale sert surtout avec le flou de mouvement : encore plus d’instants, pour une roue vue de près ou ce qui frôle la caméra. Dans tous les cas le DLSS et les images générées sont coupés : chaque image vient entièrement du jeu.')}<p class="r-alerte r-long" id="r-long" hidden></p>
        <div class="r-son">${bascule('Flou de mouvement', 'rFlou', r.flou, 'Ce qui bouge laisse une traînée, comme devant une vraie caméra. Rien n’est étalé après coup : le jeu calcule beaucoup d’instants pour chaque image, et la vidéo en montre la moyenne.')}
          ${r.flou ? `<label class="reglage"><span>Échantillons${info('Combien d’images du jeu sont fondues dans chaque image de la vidéo. Plus il y en a, plus la traînée est lisse, et plus le rendu est long. Le maximum dépend de l’angle et des images par seconde : au-delà, l’image ne changerait plus. Changer de qualité remet le nombre conseillé.')}</span><output id="r-instants-dit">${this.poses().expo}</output><input type="range" id="r-instants" min="8" max="${this.INSTANTS}" value="${this.poses().expo}" aria-label="Échantillons par image du flou de mouvement"></label>
            <p class="r-note" id="r-instants-seul" hidden></p>
            <label class="reglage"><span>Angle d’obturateur${info('Plus il est grand, plus la traînée est longue. 180° : le flou du cinéma. 0° : pas de flou. 360° : l’obturateur ne se ferme jamais.')}</span><output id="r-angle-dit">${this.angle()}°</output><input type="range" id="r-angle" min="0" max="360" step="5" value="${Math.min(360, this.angle())}" aria-label="Angle d’obturateur du flou de mouvement"></label>
            <p class="r-note" id="r-ancien" hidden>Ton ancien réglage est gardé : la traînée est plus longue qu’à 360°. Bouger le curseur le remplace.</p>` : ''}</div>
        <div class="r-son">${bascule('DLSS 5', 'rNeuronal', r.neuronal, 'L’intelligence artificielle de NVIDIA redessine la lumière, la peau, les cheveux et les matières. ViceCut l’allume pour le rendu, puis remet ton choix du menu F10. Il faut une carte RTX et les fichiers du DLSS 5 installés dans Tequila.')}
          ${r.neuronal ? `<label class="reglage"><span>Intensité${info('La force de ce que le DLSS 5 change. 100 % : tout ce qu’il propose. Plus bas, l’image reste plus proche du jeu.')}</span><output id="r-dose-dit">${r.dose} %</output><input type="range" id="r-dose" min="5" max="100" step="5" value="${r.dose}" aria-label="Intensité du DLSS 5"></label>` : ''}</div>
        ${this.reglagesDe('Compression', 'rCodec', this.codec(), this.codecs(), this.codecs().length > 1 ? 'H.265 : plus léger à image égale. H.264 : se lit partout, même sur un vieil appareil.' : 'À cette taille et à cette cadence, seul le H.265 convient.')}
        <div class="r-son">${bascule('Son du film', 'rSon', r.son)}</div>
      </div>
      <footer class="r-pied"><dl class="faits" id="r-faits"></dl><p class="r-alerte" id="r-alerte" hidden></p><p class="r-alerte" id="r-secours" hidden>ViceCut ne suit pas chaque image du jeu : la vidéo se fera en mode de secours. Cheveux, vêtements et fumée seront peut-être un peu moins précis. La raison est dans journal.txt, dans le dossier de ViceCut.</p>
        <button class="bt rose large" id="r-lancer" data-act="lancerRendu">${icone('rendu')}Rendre la vidéo</button></footer>`;
  },
  /** Les chiffres qui suivent les réglages, sans toucher au nom que l'on écrit. */
  chiffres() {
    if (S.rendu !== 'reglages' || !$('#r-faits')) return;
    const c = this.prises(), t = this.taille(), s = this.source(), libre = this.nomLibre(), voulu = this.propre(this.nom ?? Langue.nom(FILM.nom)), d = this.disque;
    const garde = this.hauteurGardee(), rogne = $('#r-rogne'); rogne.hidden = garde > 99;
    rogne.textContent = `Ton écran est moins large que ce format : la vidéo est coupée en haut et en bas, elle garde ${garde} % de la hauteur du jeu.`;
    $('#r-taille').innerHTML = `${this.fois(this.fichier(t))}${this.couchee() ? ', tournée sur le côté' : ''}${c > 1
      ? `, composée de ${c * c} images du jeu${info(`Ton jeu tourne en ${this.fois(s)}. Chaque image de la vidéo est faite de ${c * c} images du jeu décalées d’une fraction de pixel : les détails sont vrais, rien n’est agrandi. ${c === 2 ? 'Pour une image d’un seul tenant, et un rendu plus rapide, lance le jeu à cette taille depuis le lanceur Tequila.' : ''}`)}`
      : s[0] * s[1] > t[0] * t[1] * 1.02 && Math.min(s[0] / t[0], s[1] / t[1]) > 1.01 ? `, réduite depuis ${this.fois(s)}` : ', un pixel du jeu pour un pixel de la vidéo'}`;
    const l = [['Durée', Temps.court(this.bornes()[1] - this.bornes()[0])], ['Images', nombre(this.nombre())], ['Poids', `environ ${this.octets(this.poids())}`], ['Temps de rendu', `environ ${this.temps(this.attente())}`]];
    const dits = $('#r-instants-dit'); if (dits) {
      const n = this.poses().expo, i = $('#r-instants'), d = c * c, conseil = this.flou(d, this.QUALITES.indexOf(this.reglages.qualite), null).expo; dits.textContent = this.pose() ? n : 0;
      const max = this.plafond(d), min = Math.min(conseil, Math.max(8, (d > 9 ? 2 : 4) * d)), pas = Math.max(4, d);
      if (this.pose()) { i.max = max; i.min = min; i.step = pas; if (document.activeElement !== i) i.value = n; }
      const seul = this.pose() > 0 && max - min < pas, note = $('#r-instants-seul');
      i.disabled = !this.pose() || seul; i.hidden = seul; note.hidden = !seul;
      if (seul) note.textContent = `Réglé tout seul : ${n} suffisent ici. Avec un angle plus grand ou moins d’images par seconde, tu pourras en mettre plus.`;
      remplir(i); $('#r-angle-dit').textContent = `${this.angle()}°`; $('#r-ancien').hidden = this.angle() <= 360; }
    const long = $('#r-long'); long.hidden = this.reglages.qualite !== 'Maximale' || this.attente() < this.attente('Haute') * 1.2;
    if (!long.hidden) long.innerHTML = `<b>Rendu bien plus long.</b> Environ ${this.temps(this.attente())} pour ce film, contre ${this.temps(this.attente('Haute'))} en Haute.`;
    $('#r-faits').innerHTML = l.map(([k, v]) => `<dt>${k}</dt><dd>${v}</dd>`).join('');
    const dit = this.manque() ? `Il n’y a pas assez de place : ${this.octets(Math.min(d.libre ?? 1e15, d.ici ?? 1e15))} libres sur le disque.`
      : libre !== voulu ? `« ${echapper(voulu)} » existe déjà : celle-ci s’appellera « ${echapper(libre)} ».`
        : this.natif === false && d.reduction && !['native', 'natif', 'off'].includes(d.reduction) ? 'ViceCut n’a pas pu couper le DLSS dans cette version de Tequila : mets-le sur « Native » dans le menu F10 pour l’image la plus fine.'
          : this.dlss5 === false && this.reglages.neuronal ? 'ViceCut ne peut pas allumer le DLSS 5 dans cette version de Tequila : la vidéo se fera sans.'
            : this.compteur === false ? 'Le compteur d’images de Tequila est affiché, et ViceCut ne peut pas l’éteindre : cache-le avant le rendu, sinon il sera dans la vidéo.' : '';
    const a = $('#r-alerte'); a.hidden = !dit; a.textContent = ''; a.innerHTML = dit; a.classList.toggle('grave', this.manque()); $('#r-secours').hidden = this.rythme !== false;
    $('#r-lancer').disabled = this.manque();
    this.bande();
  },
  resteCompteur() { return this.compteur === false ? '<p class="r-alerte">Le compteur d’images de Tequila est resté affiché : il se voit sans doute dans la vidéo.</p>' : ''; },
  pendant() {
    const c = this.cours;
    return `<header class="p-tete"><div><h2>${echapper(c.nom)}.mp4</h2><p>${this.fois(c.taille)}, ${c.ips} images par seconde</p></div></header>
      <div class="p-corps r-suivi"><div class="r-reste"><b id="r-reste"></b><span id="r-etape"></span></div>
        <progress id="r-barre" max="${c.total}" value="0" aria-label="Avancement"></progress>
        <dl class="faits"><dt>Image</dt><dd id="r-n"></dd><dt>Vitesse</dt><dd id="r-v"></dd><dt>Depuis le début</dt><dd id="r-d"></dd></dl>
        <p class="r-note">Le jeu calcule chaque image sans se presser : ce que tu vois est la vidéo, au ralenti et sans le son. Laisse le jeu affiché jusqu’au bout.</p>${this.resteCompteur()}</div>
      <footer class="r-pied">${this.arret ? `<p class="r-alerte grave">Arrêter maintenant ? Ce qui est déjà rendu sera perdu.</p><div class="deux"><button class="bt" data-act="continuerRendu">Continuer</button><button class="bt danger" data-act="arreterRendu">Arrêter</button></div>`
        : '<button class="bt large" data-act="demanderArret">Annuler le rendu</button>'}</footer>`;
  },
  fini() {
    const c = this.cours;
    return `<header class="p-tete"><div><h2>La vidéo est prête</h2></div><button class="bt nu" title="Revenir au montage (Échap)" aria-label="Revenir au montage" data-act="fermerRendu">${icone('fermer', 16)}</button></header>
      <div class="p-corps r-suivi"><p class="r-fichier">${echapper(c.fichier.split('\\').at(-1))}</p>
        <dl class="faits"><dt>Taille</dt><dd>${this.fois(c.taille)}</dd><dt>Durée</dt><dd>${Temps.court(c.total / c.ips)}</dd><dt>Images</dt><dd>${nombre(c.total)}, ${c.ips} par seconde</dd><dt>Poids</dt><dd>${this.octets(c.octets)}</dd><dt>Rendue en</dt><dd>${this.mis(c.mis)}</dd></dl>
        <p class="r-note">${echapper(c.fichier.slice(0, c.fichier.lastIndexOf('\\')))}</p>${this.resteCompteur()}</div>
      <footer class="r-pied"><button class="bt rose large" data-act="montrerVideo">${icone('dossier')}Ouvrir le dossier</button><div class="deux"><button class="bt" data-act="autreRendu">Autre rendu</button><button class="bt" data-act="fermerRendu">Revenir au montage</button></div></footer>`;
  },
  rate() {
    return `<header class="p-tete"><div><h2>Le rendu s’est arrêté</h2></div><button class="bt nu" title="Revenir au montage (Échap)" aria-label="Revenir au montage" data-act="fermerRendu">${icone('fermer', 16)}</button></header>
      <div class="p-corps r-suivi"><p class="r-alerte grave">${echapper(this.cours.raison)}</p><p class="r-note">Aucun fichier incomplet n’est resté dans ton dossier.</p></div>
      <footer class="r-pied"><button class="bt rose large" data-act="autreRendu">Revenir aux réglages</button></footer>`;
  },
  /** Pendant le rendu, à chaque nouvelle : seuls les nombres changent. */
  avancement() {
    const c = this.cours, b = $('#r-barre');
    if (S.rendu !== 'cours' || !b) return;
    const s = (performance.now() - c.debut) / 1000, reste = c.vite ? (c.total - c.n) / c.vite + c.suites : null;
    b.value = c.n; b.classList.toggle('attend', c.etape !== 'images');
    $('#r-reste').textContent = c.etape === 'fin' ? 'Presque fini' : reste == null ? 'Mise en route' : `Encore ${this.temps(reste)}`;
    $('#r-etape').textContent = c.etape === 'images' ? `${Math.floor((c.n / c.total) * 100)} %${c.charge ? ', le jeu charge la scène' : ''}` : c.etape === 'fin' ? 'Le son rejoint l’image' : c.clips > 1 ? `Clip ${c.clip} sur ${c.clips} : ${c.etape}` : c.etape[0].toUpperCase() + c.etape.slice(1);
    $('#r-n').textContent = `${nombre(c.n)} sur ${nombre(c.total)}`;
    $('#r-v').textContent = c.vite ? `${c.vite.toFixed(1).replace('.', ',')} images par seconde` : '…';
    $('#r-d').textContent = s < 60 ? `${Math.floor(s)} s` : `${Math.floor(s / 60)} min ${String(Math.floor(s % 60)).padStart(2, '0')}`;
  },

  // ---- la bande du film
  bande() {
    const e = $('#r-bas'); if (!e) return;
    const D = duree() || 1, [a, b] = this.bornes(), pc = (t) => `${(t / D) * 100}%`, libre = S.rendu === 'reglages';
    if (!$('.r-film', e)) {
      e.innerHTML = `<div class="r-tetiere"><button class="bt nu" id="r-lire" data-act="lire" title="Lire (Espace)" aria-label="Lire">${icone('lecture', 20)}</button><b id="r-code"></b><span id="r-quoi"></span>
          <button class="bt" id="r-voir" data-act="apercu" title="Calcule l’image à la tête de lecture comme dans la vidéo">${icone('image', 16)}<b>Aperçu</b></button>
          <div class="segments" role="group" aria-label="Ce qui est rendu" id="r-choix"></div></div>
        <div class="r-film" id="r-film"><div class="r-clips">${places().map((m) => `<span style="left:${pc(m.debut)};width:${pc(m.fin - m.debut)}"><i>${prise(m.prise) ? imagePrise(prise(m.prise)).repeat(Math.min(24, Math.max(1, Math.ceil(((m.fin - m.debut) / D) * 14)))) : ''}</i></span>`).join('')}</div>
          <i class="r-hors" id="r-hors1"></i><i class="r-hors" id="r-hors2"></i><i class="r-fait" id="r-fait"></i><div class="r-cadre" id="r-cadre"><u data-bord="0" title="Début du passage"></u><u data-bord="1" title="Fin du passage"></u></div><i class="r-tete" id="r-tete"></i></div>`;
    }
    $('#r-hors1').style.width = pc(a); $('#r-hors2').style.left = pc(b);
    Object.assign($('#r-cadre').style, { left: pc(a), width: pc(b - a) });
    e.classList.toggle('fige', !libre);
    $('#r-choix').innerHTML = [['', 'Tout le film'], ['1', 'Un passage']].map(([v, n]) => `<button class="${!!v === !!this.passage ? 'actif' : ''}" aria-pressed="${!!v === !!this.passage}" data-act="rPassage" data-valeur="${v}">${n}</button>`).join('');
    $('#r-choix').hidden = $('#r-voir').hidden = !libre;
    $('#r-quoi').textContent = !libre ? '' : this.passage ? `Passage de ${Temps.court(b - a)} : tire ses bords pour l’ajuster` : `Film de ${Temps.court(D)}`;
  },
  /** L'instant du film que montre le rendu en cours. */
  instant() { const c = this.cours; return c.a + c.n / c.ips; },
  /** À chaque image de l'écran, tant que la page est là. */
  battre() {
    if (!S.rendu) return;
    const D = duree() || 1, c = this.cours, t = S.rendu === 'cours' ? this.instant() : S.t, tete = $('#r-tete');
    this.suivreApercu();
    Effets.quadriller(this.vue?.url && !this.vue.change ? -1 : t);  // l'aperçu porte déjà le sien
    if (tete) {
      tete.style.left = `${(t / D) * 100}%`;
      const code = Temps.code(t); if ($('#r-code').textContent !== code) $('#r-code').textContent = code;
      const f = $('#r-fait'); f.hidden = S.rendu !== 'cours' && S.rendu !== 'fini';
      if (!f.hidden) { f.style.left = `${(c.a / D) * 100}%`; f.style.width = `${(c.n / c.ips / D) * 100}%`; }
      const b = $('#r-lire'), ic = Lecture.joue ? 'pause' : 'lecture';
      if (b.dataset.ic !== ic) { b.dataset.ic = ic; b.innerHTML = icone(ic, 20); }
      b.hidden = S.rendu !== 'reglages';
    }
    if (S.rendu === 'cours' && performance.now() - (this.dit || 0) > 250) { this.dit = performance.now(); this.avancement(); }
    requestAnimationFrame(() => this.battre());
  },
  /** Deux secondes autour de la tête de lecture. */
  choisirPassage(oui) {
    const D = duree(), l = Math.min(2, D), a = Math.min(D - l, Math.max(0, S.t - l / 2));
    this.passage = oui ? [a, a + l] : null; this.chiffres();
  },
  brancher() {
    addEventListener('pointerdown', (e) => {
      const f = e.target.closest?.('#r-film');
      if (!f || S.rendu !== 'reglages' || e.button) return;
      const r = f.getBoundingClientRect(), ou = (ev) => Math.min(1, Math.max(0, (ev.clientX - r.left) / r.width)) * duree(), bord = e.target.dataset.bord;
      if (Lecture.joue) Lecture.lire();
      if (bord == null) { Temps.aller(ou(e)); return glisser(e, (ev) => Temps.aller(ou(ev))); }
      const mini = Math.min(duree(), 0.1);
      glisser(e, (ev) => {
        const p = [...this.bornes()], t = Math.round(ou(ev) * ips()) / ips();
        if (bord === '0') p[0] = Math.max(0, Math.min(t, p[1] - mini)); else p[1] = Math.min(duree(), Math.max(t, p[0] + mini));
        this.passage = p[0] < 0.005 && p[1] > duree() - 0.005 ? null : p;
        Temps.aller(bord === '0' ? p[0] : p[1] - 1 / ips()); this.chiffres();
      });
    });
    addEventListener('input', (e) => {
      if (e.target.id === 'r-nom') { this.nom = e.target.value; this.chiffres(); }
      if (e.target.id === 'r-dose') { this.reglages.dose = +e.target.value; remplir(e.target); $('#r-dose-dit').textContent = `${e.target.value} %`; this.garder(); this.reglerDlss5(); }
      if (e.target.id === 'r-instants') { this.reglages.instants = +e.target.value; remplir(e.target); this.garder(); this.chiffres(); }
      if (e.target.id === 'r-angle') { delete this.reglages.force; this.reglages.angle = +e.target.value; remplir(e.target); this.garder(); this.chiffres(); }
    });
    addEventListener('pointerdown', (e) => { if (e.target.id === 'apercu' && !e.button) this.grossir(e); });
    addEventListener('pointermove', (e) => { if (this.vue?.loupe) this.viser(e); });
  },
  regler(cle, v) { this.reglages[cle] = v; if (cle === 'qualite') this.reglages.instants = null; if (cle === 'res' && !this.reglages.codec) this.reglages.codec = ''; this.garder(); this.cote(); cadrer(); },

  // ---- le plan : quels instants de quels clips
  /** Une étape par morceau du film. SUITE : il continue le précédent dans le même clip, rien à rouvrir. CHAUFFE : les instants joués avant, sans être gardés. */
  plan(a = this.bornes()[0], n = this.nombre()) {
    const k = +FILM.ips, l = places(), plan = [];
    let i = 0, avant = null;
    for (let x = 0; x < n; x++) {
      const t = a + x / k;
      while (i < l.length - 1 && t >= l[i].fin - BORD) i++;
      if (avant?.m !== l[i]) plan.push(avant = { m: l[i], f: [], t: [], chauffe: [], suite: false });
      avant.f.push(t); avant.t.push(Vitesse.instant(l[i], t));
    }
    for (const [j, p] of plan.entries()) {
      const d = plan[j - 1];
      if (d && d.m.prise === p.m.prise && Monde.ordre(p.m) === Monde.ordre(d.m) && Math.abs(p.m.de - d.m.a) < 0.01 && l.indexOf(p.m) === l.indexOf(d.m) + 1) { p.suite = true; p.chauffe = [d.t.at(-1)]; continue; }
      p.chauffe = this.elan(p);
    }
    return plan;
  },
  elan(p) {
    const l = [], t0 = p.t[0];
    for (let t = t0 - Vitesse.a(p.m, t0) / +FILM.ips; t > Math.max(0, t0 - this.CHAUFFE); t -= 1 / 30) l.unshift(t);
    while (l.length < 60) l.unshift(l[0] ?? t0);  // le clip commence là : le jeu vit une seconde sur sa première image
    return l;
  },

  // ---- le rendu
  attendre(mot, delai) {
    return new Promise((oui, non) => {
      const g = this.guet = { mot, oui, non };
      if (delai) setTimeout(() => { if (this.guet === g) non(new Error('le jeu ne répond pas')); }, delai);
    });
  },
  dodo: (ms) => new Promise((f) => setTimeout(f, ms)),
  /** Ce que dit le jeu : « ouvert », « avance <n> », « passe <n> », « fini <octets>|<fichier> », « rate <pourquoi> », « taille <l> <h> ». */
  recevoir(m) {
    const [mot, ...reste] = m.split(' '), suite = reste.join(' '), c = this.cours, g = this.guet;
    if (mot === 'taille') { this.ecran = +reste[0] ? reste.map(Number) : null; if (S.rendu === 'reglages') this.chiffres(); return; }
    if (mot === 'rythme') { this.rythme = reste[0] === '1'; if (S.rendu === 'reglages') this.chiffres(); return; }
    if (mot === 'natif') { this.natif = reste[0] === '1'; if (S.rendu === 'reglages') this.chiffres(); return; }
    if (mot === 'compteur') { const v = reste[0] === '1', neuf = v !== this.compteur; this.compteur = v; if (S.rendu === 'reglages') this.chiffres(); else if (S.rendu === 'cours' && neuf) this.cote(), this.avancement(); return; }
    if (mot === 'dlss5') { this.dlss5 = reste[0] === '1'; if (S.rendu === 'reglages') this.chiffres(); return; }
    if (S.rendu !== 'cours') {  // un aperçu
      if (g && (mot === 'rate' || g.mot === mot)) { this.guet = null; if (mot === 'rate') g.non(new Error(suite)); else g.oui(suite); }
      return;
    }
    if (mot === 'rate') { this.guet = null; return g ? g.non(new Error(suite)) : this.rater(suite); }
    if (mot === 'avance' || mot === 'passe') {
      const n = +reste[0], t = performance.now();
      if (n > c.n && c.vu) { const v = (n - c.vuN) / ((t - c.vu) / 1000); if (t - c.vu > 900) { c.vite = c.vite ? c.vite * 0.8 + v * 0.2 : v; c.vu = t; c.vuN = n; } } else if (!c.vu) { c.vu = t; c.vuN = n; }
      if (c.morceau && !c.morceau.premiere && n > c.morceau.n) c.morceau.premiere = { t, n };
      c.n = Math.max(c.n, n); c.charge = reste[1] === 'charge';
    }
    if (g && g.mot === mot) { this.guet = null; g.oui(suite); }
  },
  async lancer() {
    if (S.rendu !== 'reglages' || this.manque()) return;
    const perdue = this.reglages.son && Musique.perdue();
    if (perdue) return annoncer(`Le fichier de « ${perdue.nom} » n’existe plus : retire cette musique du film ou importe-la de nouveau.`);
    if (Lecture.joue) Lecture.lire();
    this.eteindre();
    $('#r-nom')?.blur();
    this.avant = S.t;
    const tour = ++this.tour, la = () => tour === this.tour && S.rendu === 'cours', plan = this.plan(), [a] = this.bornes(), r = this.reglages;
    const [l, h] = this.taille(), p = this.poses(), ticks = this.parImage(p), [poses, flou] = this.ordrePoses(p);
    const c = this.cours = { nom: this.nomLibre(), taille: this.fichier(), ips: +FILM.ips, a, n: 0, total: this.nombre(), debut: performance.now(), etape: 'préparation', clip: 1, clips: plan.length, suites: 0, vite: 0, vu: 0, vues: 0, temps: 0 };
    const demande = { t: 'exporter', nom: c.nom, ordre: `${l} ${h} ${c.ips} ${this.codec() === 'H.265' ? 'hevc' : 'h264'} ${this.debit()} ${poses} ${+r.son} ${flou} ${+this.couchee()}` };
    S.rendu = 'cours'; this.arret = false; this.dessiner(); garder();
    try {
      for (const [i, e] of plan.entries()) {
        c.clip = i + 1; c.suites = this.mises(plan.slice(i + 1)); c.morceau = { depart: performance.now(), n: c.n };
        await this.placer(e, c, la); if (!la()) return;
        if (!i) { this.dire(Musique.ordre(a)); const o = this.attendre('ouvert', 20000); hote.envoyer(demande); if (!hote.reel) FauxExport.ordre('ouvrir'); await o; if (!la()) return; }
        c.etape = 'images'; c.vu = 0;
        const fait = this.attendre('passe');
        this.passer(e);
        await fait; if (!la()) return;
        this.mesurer(e, c, ticks);
      }
      c.etape = 'fin';
      const fin = this.attendre('fini', 600000); this.dire('finir');
      const m = await fin; if (!la()) return;
      const barre = m.indexOf('|');
      Object.assign(c, { octets: +m.slice(0, barre), fichier: m.slice(barre + 1), mis: (performance.now() - c.debut) / 1000, n: c.total });
      if (c.temps) this.retenirVitesse(c.vues / c.temps, c.vues);
      this.garder();
      this.terminer('fini');
    } catch (e) { if (la()) this.rater(e.message); }
  },
  passer(e) {
    const viseur = e.f.map((x) => +Effets.quadrillage(x).toFixed(3)), voile = e.f.map((x) => +Effets.voile(x).toFixed(3));
    this.dire(`passage ${e.chauffe.length} ${[...e.chauffe, ...e.t].map((x) => +x.toFixed(6)).join(' ')}${voile.some(Boolean) ? `|${viseur.join(' ')}|${voile.join(' ')}` : viseur.some(Boolean) ? `|${viseur.join(' ')}` : ''}`);
  },

  // ---- l'aperçu : l'image à la tête de lecture, calculée comme elle le sera dans la vidéo
  basculerApercu() { if (this.vue) return this.eteindre(); if (Lecture.joue) Lecture.lire(); this.vue = { cle: null, change: 0, etat: 'attend', url: null, loupe: false }; this.suivreApercu(); },
  eteindre() {
    if (!this.vue) return;
    if (this.vue.etat === 'calcul') { this.tour++; this.guet = null; this.dire('annuler'); Lecture.suivre(); }
    this.vue = null; this.montrerApercu();
  },
  /** À chaque image de l'écran : ce qu'il montre est-il toujours vrai ? Sinon il s'efface, et se refait dès que l'on a fini de bouger. */
  suivreApercu() {
    const v = this.vue;
    if (!v || S.rendu !== 'reglages') return;
    if (Lecture.joue) return this.eteindre();
    const r = this.reglages, cle = [S.t.toFixed(4), FILM.ips, FILM.format, r.res, r.qualite, r.flou && [this.pose(), r.instants], r.neuronal && r.dose].join(), t = performance.now();
    if (cle !== v.cle) {
      if (v.etat === 'calcul') { this.tour++; this.guet = null; this.dire('annuler'); Lecture.suivre(); }
      Object.assign(v, { cle, change: t, etat: 'attend', loupe: false }); this.montrerApercu();
    } else if (v.etat === 'attend' && t - v.change > 450) this.calculerApercu();
  },
  async calculerApercu() {
    const v = this.vue, tour = ++this.tour, la = () => tour === this.tour && this.vue === v, k = +FILM.ips, p = this.poses(), m = morceauA(S.t);
    v.etat = 'calcul'; this.montrerApercu();
    try {
      // Avec un long flou, l'image se fait aussi de ce qui la précède dans son plan : ces images-là se calculent sans être montrées.
      const t = Math.min(S.t, duree() - 1 / k), avant = m ? Math.min(p.sous ? Math.ceil(p.expo / p.sous) : 0, Math.floor((t - m.debut) * k + 1e-6)) : 0;
      const e = this.plan(Math.max(0, t - avant / k), avant + 1).at(-1), [l, h] = this.taille();
      if (e.suite) { e.suite = false; e.chauffe = this.elan(e); }
      await this.placer(e, v, la, false); if (!la()) return;
      const o = this.attendre('ouvert', 20000); this.dire(`apercu ${l} ${h} ${k} ${this.ordrePoses(p).join(' ')}`); await o; if (!la()) return;
      const vu = this.attendre('vu', 60000); this.passer(e);
      const nom = await vu; if (!la()) return;
      v.url = hote.reel ? `https://export.example/${nom}?${Date.now()}` : FauxExport.image(l, h, p);
      v.etat = 'pret'; v.change = 0; v.taille = [l, h]; this.montrerApercu();
    } catch (x) { if (la()) { this.dire('annuler'); v.etat = 'rate'; v.raison = x.message; this.montrerApercu(); } }
  },
  montrerApercu() {
    const v = this.vue, b = $('#r-voir'), c = $('#cache'); if (!b || !c) return;
    let i = $('#apercu'), n = $('#apercu-dit');
    b.classList.toggle('choix', !!v); b.setAttribute('aria-pressed', !!v);
    if (!v || v.etat !== 'pret') i?.remove();
    else {
      if (!i) { i = document.createElement('img'); i.id = 'apercu'; i.alt = 'L’image de la vidéo à cet instant'; c.append(i); }
      i.src = v.url; i.title = 'Clique pour la voir à sa vraie taille'; i.classList.remove('loupe'); i.style.cssText = '';
    }
    if (!v) return n?.remove();
    if (!n) { n = document.createElement('span'); n.id = 'apercu-dit'; n.className = 'etiquette'; c.append(n); }
    n.innerHTML = v.etat === 'pret' ? `Aperçu de la vidéo, ${this.fois(v.taille)}` : v.etat === 'rate' ? `Pas d’aperçu : ${echapper(v.raison)}` : '<i class="attente"></i>Calcul de l’aperçu';
  },
  /** Un pixel de la vidéo pour un pixel de l'écran, là où l'on a cliqué ; l'image suit la souris. */
  grossir(e) {
    const v = this.vue, i = $('#apercu'); if (!v || !i) return;
    v.loupe = !v.loupe && i.naturalWidth > i.clientWidth * devicePixelRatio * 1.05;
    i.classList.toggle('loupe', v.loupe); i.title = v.loupe ? 'Clique pour la revoir en entier' : 'Clique pour la voir à sa vraie taille';
    if (v.loupe) this.viser(e); else i.style.cssText = '';
  },
  viser(e) {
    const i = $('#apercu'), r = $('#cache')?.getBoundingClientRect(); if (!i || !r) return;
    const x = Math.min(1, Math.max(0, (e.clientX - r.left) / r.width)), y = Math.min(1, Math.max(0, (e.clientY - r.top) / r.height)), l = i.naturalWidth / devicePixelRatio, h = i.naturalHeight / devicePixelRatio;
    Object.assign(i.style, { width: `${l}px`, height: `${h}px`, left: `${(r.width - l) * x}px`, top: `${(r.height - h) * y}px` });
  },
  dire(o) { Lecture.dire(`film ${o}`); if (!hote.reel) FauxExport.ordre(o); },
  /** Met le jeu au début de l'étape, scène en place. */
  async placer(e, c, la, montrer = true) {
    c.etape = 'mise en place de la scène';
    if (e.suite) {
      Lecture.morceau = e.m.id; Lecture.regler();
      return this.dodo(400);
    }
    const neuf = Lecture.demandee !== e.m.prise, monde = Lecture.dits.monde;
    if (montrer) Temps.montrer(e.m.debut);
    Lecture.suivre(e.m, e.chauffe[0]);
    const debut = performance.now();
    await this.dodo(300);
    while (la() && !(Lecture.jeu?.prete && !Lecture.attendu)) {
      if (!Lecture.demandee) throw new Error('un clip du film n’a pas pu s’ouvrir');
      if (performance.now() - debut > 180000) throw new Error('un clip du film met trop longtemps à s’ouvrir');
      const j = Lecture.jeu; c.etape = `mise en place de la scène${j?.charge != null && !j.prete ? ` (${j.charge} %)` : ''}`;
      await this.dodo(100);
    }
    if (la()) await this.dodo(neuf || Lecture.dits.monde !== monde ? 2500 : 1200);  // les textures, le ciel et les lumières du lieu finissent d'arriver
  },
  terminer(etat) {
    this.tour++; this.guet = null; this.arret = false;
    S.rendu = etat; Temps.montrer(this.avant); hote.envoyer({ t: 'exportFini' });
    dessinerEditeur(); this.demander(); garder();
    if (Lecture.demandee || FILM.morceaux.length) Lecture.suivre();
  },
  rater(raison) {
    this.dire('annuler');
    this.cours.raison = raison[0].toUpperCase() + raison.slice(1) + (/[.)]$/.test(raison) ? '' : '.');
    this.terminer('rate');
  },
  demanderArret() { this.arret = true; this.cote(); this.avancement(); },
  continuer() { this.arret = false; this.cote(); this.avancement(); },
  arreter() { if (S.rendu !== 'cours') return; this.dire('annuler'); this.reglerDlss(); this.terminer('reglages'); annoncer('Rendu annulé.'); },
  /** L'éditeur se ferme : rien ne continue sans lui. */
  quitter() { if (S.rendu) { this.eteindre(); this.dire('natif 0'); } if (S.rendu === 'cours') { this.tour++; this.guet = null; this.dire('annuler'); hote.envoyer({ t: 'exportFini' }); } S.rendu = null; },
  autre() { S.rendu = 'reglages'; this.dessiner(); this.demander(); this.reglerDlss(); },
  recevoirDisque(m) { this.disque = m; if (S.rendu === 'reglages') this.cote(); },
};

// Hors du jeu (dans un navigateur) : un faux rendu, pour essayer la page.
const FauxExport = {
  /** Une mire à la bonne taille, avec une traînée quand le flou est là. */
  image(l, h, p) {
    const c = Object.assign(document.createElement('canvas'), { width: l, height: h }), g = c.getContext('2d');
    g.fillStyle = '#23303a'; g.fillRect(0, 0, l, h); g.fillStyle = '#3d5563'; for (let x = 0; x < l; x += 80) for (let y = (x / 80) % 2 ? 80 : 0; y < h; y += 160) g.fillRect(x, y, 80, 80);
    const n = p.expo; g.fillStyle = `rgba(255,95,168,${p.sous ? 3 / n : 1})`; for (let i = 0; i < n; i++) g.fillRect(l * 0.4 + i * 14, h * 0.4, 500, 260);
    return c.toDataURL('image/jpeg', 0.9);
  },
  noms: ['Demo'],
  disque() { setTimeout(() => { Export.recevoirDisque({ dossier: 'C:\\Users\\Moi\\Videos\\ViceCut', noms: this.noms, libre: 9.7e11, ici: 9.7e11, meme: true, reduction: 'quality' }); Export.recevoir('taille 2560 1440'); }, 30); },
  n: 0,
  ordre(o) {
    const [mot, ch, ...t] = o.split(' '), dire = (m, ms = 60) => setTimeout(() => Export.recevoir(m), ms);
    if (mot === 'natif' || mot === 'dlss5') { if (ch !== '0') dire(`${mot} 1`); return; }
    clearInterval(this.fil); clearTimeout(this.vu);
    if (mot === 'apercu') { this.un = true; return dire('ouvert'); }
    if (mot === 'passage' && this.un) return (this.vu = setTimeout(() => Export.recevoir('vu apercu0.bmp'), 900));
    this.un = false;
    if (mot === 'ouvrir') { this.n = 0; dire('ouvert'); }
    if (mot === 'passage') { const fin = this.n + t.length - ch; this.fil = setInterval(() => { this.n = Math.min(fin, this.n + 3); Export.recevoir(`avance ${this.n}`); if (this.n === fin) { clearInterval(this.fil); dire(`passe ${fin}`); } }, 100); }
    if (mot === 'finir') dire(`fini 263000000|C:\\Users\\Moi\\Videos\\ViceCut\\${Export.cours.nom}.mp4`, 700);
  },
};
