// État de l'interface, assemblage et réactions.
const params = new URLSearchParams(location.search);
const S = Object.assign({
  menu: false, editeur: false, feuille: null, ligneMenu: 1,
  outil: 'clips', choix: null, nue: false, t: 0,
  aimant: true, boucle: false, muet: false, replis: [], plis: {}, toutClip: false,
  bascules: { tiers: false, zone: false },
  tailles: {}, suite: null, vueClips: 'grille',
}, lire());
S.onglets = { camera: 'objectif', lumiere: 'lumiere', vfx: 'aspect', ...S.onglets };
for (const c of ['format', 'ips']) if (S[c]) { FILM[c] = S[c]; delete S[c]; }  // ils étaient à l'éditeur avant d'être à chaque film (1.15)
S.t = S.t || FILM.t || 0;
S.tailles = { gauche: 320, droite: 330, bas: 326, fiche: 34, son: 62, objet: 56, morceau: 73, camera: 73, ...S.tailles };
let etat = { version: '0.6.2', l: 16, h: 9, neuf: false };
let rec = null;      // l'enregistrement en cours : { nom, debut }
let PRISES = [];     // les résumés des prises enregistrées, les plus récentes d'abord

function lire() { try { return JSON.parse(sessionStorage.getItem('vicecut')) || {}; } catch { return {}; } }
const garder = () => sessionStorage.setItem('vicecut', JSON.stringify(S));
const $ = (s, r = document) => r.querySelector(s);
const remplir = (r) => r.style.setProperty('--p', `${((r.value - r.min) / (r.max - r.min || 1)) * 100}%`);
function glisser(e, suivre, fin) {
  e.preventDefault();
  if (e.target.closest?.('.t-piste .bloc, #t-regle')) { Temps.tient = true; Temps.guider(true); }
  const stop = () => {
    if (Temps.tient) { Temps.tient = false; Temps.guider(false); }
    removeEventListener('pointermove', suivre); removeEventListener('pointerup', stop); removeEventListener('blur', stop);
    fin?.(); garder();
  };
  addEventListener('pointermove', suivre); addEventListener('pointerup', stop); addEventListener('blur', stop);
}

// ---------------------------------------------------------------- menu du jeu
const TOUCHE = 'F12';
/** Pendant qu'une piste s'ajoute, le menu ne propose que ce qui la concerne ; les véhicules et Personnaliser restent à côté. */
const LIGNES_PISTE = () => {
  const p = S.tournage.phase, tourne = p === 'tourne', attend = p === 'compte';
  return [
    { act: 'menerPiste', ic: 'rond', nom: tourne ? 'Arrêter et garder la piste' : attend ? 'Attendre encore' : 'Lancer la piste', sous: tourne ? 'Revenir à l’éditeur avec elle' : attend ? 'Arrêter le décompte' : p === 'prepare' ? 'Trois secondes de décompte, puis ça tourne' : 'Le clip se met encore en place', touche: 'F8', neuf: tourne },
    { act: 'annulerPiste', ic: tourne ? 'recharger' : 'sortir', nom: tourne ? 'Refaire depuis le départ' : 'Annuler la piste', sous: tourne ? 'Ce qui vient d’être joué est jeté' : 'Revenir à l’éditeur sans rien ajouter', touche: 'A' },
  ];
};
const LIGNES = () => S.tournage ? LIGNES_PISTE() : [
  rec
    ? { act: 'enregistrer', ic: 'rond', nom: 'Arrêter l’enregistrement', sous: `En cours depuis ${Temps.court((performance.now() - rec.debut) / 1000)}`, touche: 'E', neuf: true }
    : { act: 'enregistrer', ic: 'rond', nom: 'Enregistrer', sous: 'Tout ce qui vit autour de toi', touche: 'E' },
  S.editeur
    ? { act: 'fermerEditeur', ic: 'sortir', nom: 'Fermer l’éditeur', sous: 'Retourner dans le jeu', touche: 'O' }
    : { act: 'ouvrirEditeur', ic: 'film', nom: 'Ouvrir l’éditeur', sous: 'Monter et filmer tes clips', touche: 'O' },
  { act: 'recharger', ic: 'recharger', nom: 'Recharger le mod', sous: etat.neuf ? 'Une nouvelle version est prête' : 'Prendre en compte les modifications', touche: 'R', neuf: etat.neuf },
];
/** Le logo de ViceCut, d'une seule couleur : celle du texte. Le même que logo.svg. */
const LOGO = 'M0 1.5L66.7 1.5C80.2 1.5 90.8 9.5 97.1 20.9L148.1 112.8L203.8 17.8C209 9 225.3 0 235.7 0L304.1 0L132.2 214.6L0 1.5ZM350.7 1.5L433.7 1.5C438.9 1.5 439.1 7.6 437.8 9.7L403.9 60.5C402.1 63.3 395.8 68.2 394.3 68.2L308.7 68.2C290.8 68.2 268.6 93.6 268.6 118.7C268.6 141.2 286.4 164.1 312.7 164.1L413 164.1L374.1 216.2C370.8 220.7 364 222.8 358.6 222.8L262.6 222.8C231.6 222.8 212.3 204.4 197.3 178.8L125.7 247L302.7 24.2C315 8.8 330.6 1.5 350.7 1.5ZM425.7 45.8L469.3 45.8L507.9 142.9L550.9 45.8L594 45.8L527.2 199L487.7 199L425.7 45.8ZM595.7 89.1L631 89.1L631 199L595.7 199L595.7 89.1ZM613.4 43.5C624.2 43.5 632.4 51.2 632.4 62.1C632.4 72 624.9 80.5 614.5 80.5C603.6 80.5 594.9 73.3 594.9 62C594.9 51.4 602.8 43.5 613.4 43.5ZM765.4 122.4C760.5 92.6 731.4 78.1 703.8 78.1C667.7 78.1 636.8 103.1 636.8 139.7C636.8 175.7 664.7 200.5 702.1 200.5C732.4 200.5 757.8 186 765.4 155.5L729.8 155.5C722.2 165.1 716.7 170.7 703.7 170.7C685.5 170.7 673.6 156.7 673.6 139.9C673.6 122.2 685.4 107.8 703.8 107.8C716.6 107.8 721.9 112 729.4 122.4L765.4 122.4ZM908.4 150.7C909 146.4 909.3 142.4 909.3 139.6C909.3 98.1 878.1 77.8 839 77.8C802.1 77.8 768.9 101.3 768.9 140.3C768.9 178.4 798.8 200.8 838.4 200.8C865.9 200.8 893.6 191.6 904.2 164.2L866.7 164.2C856.4 168.5 855.1 172.8 840.4 172.8C823.8 172.8 813.9 166.4 809.1 150.7L908.4 150.7ZM809.1 127.6L869.3 127.6C867.2 112.5 852.5 106.5 838.4 106.5C824 106.5 813.9 111.8 809.1 127.6ZM1080.7 90.3C1067.7 54.4 1039 45.7 1003.7 45.7C952.5 45.7 913.1 76.7 913.1 125.2C913.1 176.9 955 199.7 1001.4 199.7C1037.5 199.7 1075.7 186 1081.2 146.8L1041.9 146.8C1030.5 163.5 1022.6 168.6 1002.1 168.6C974.4 168.6 953.4 152.2 953.4 122.6C953.4 95.4 975.8 76.7 1003.1 76.7C1022 76.7 1029.5 81 1040.5 94.8L1080.7 90.3ZM1088.7 78.4L1126.2 78.4L1126.2 141.7C1126.2 158.7 1131.7 169.5 1150.7 169.5C1169.1 169.5 1175.4 158.4 1175.4 141.6L1175.4 78.4L1213.4 78.4L1213.4 146.7C1213.4 184.5 1184 199.8 1149.9 199.8C1114.7 199.8 1088.7 185.2 1088.7 146.6L1088.7 78.4ZM1224 50.4L1262.2 45.8L1262.2 78.5L1291.4 78.5L1291.4 110.4L1262.1 110.4L1262.1 149.7C1262.1 160.6 1263.3 169.5 1276.7 169.5L1291.3 169.5L1291.3 199.4L1261.6 199.4C1234.9 199.4 1224 183.7 1224 158.6L1224 50.4Z';
/** Sa version réduite, dessinée par lui aussi, là où le mot ne tient pas. */
const SIGNE = 'M0 0L49.4 0C58.5 0 65.9 4 70.2 12.2L101.4 71.4L136.9 10.7C141.3 3.3 150.2 0 158.4 0L197.5 0L88.5 142.7L0 0ZM226.4 0L292.4 0L264.2 39.9C262.9 41.7 261.7 43.2 259.2 43.2L212.2 43.2C196.8 43.2 180.5 60.8 180.5 77.6C180.5 94.2 193.8 108 213.4 108L272.9 108L245 142.7C242.1 146.3 237.8 148 233.2 148L179.2 148C158.2 148 142.5 137.2 131.2 120L83.6 167L203.1 9.6C208.6 2.3 217.7 0 226.4 0Z';
const logo = (l) => `<svg class="logo" width="${l}" viewBox="0 0 1292 247" role="img" aria-label="ViceCut"><path fill-rule="evenodd" d="${LOGO}"/></svg>`;
/** Le même, en morceaux, pour l'écran d'attente : les deux moitiés du signe glissent le long de la coupe, puis un éclat rose passe sur le nom. */
const logoVivant = (l) => {
  const b = LOGO.match(/M[^M]+/g), lettres = [[2], [3, 4], [5], [6, 7], [8], [9], [10]];
  const trace = (n, c, i) => `<path class="${c}" style="--i:${i}" fill-rule="evenodd" d="${n.map((k) => b[k]).join('')}"/>`;
  return `<svg class="logo v-logo" width="${l}" viewBox="0 0 1292 247" role="img" aria-label="ViceCut">
    <defs><clipPath id="v-forme"><path clip-rule="evenodd" d="${LOGO}"/></clipPath>
    <linearGradient id="v-rose"><stop class="v-bord"/><stop offset=".5" class="v-coeur"/><stop offset="1" class="v-bord"/></linearGradient></defs>
    ${trace([0], 'v-haut', 0)}${trace([1], 'v-bas', 0)}${lettres.map((n, i) => trace(n, 'v-lettre', i)).join('')}
    <g clip-path="url(#v-forme)"><rect class="v-eclat" x="-520" width="520" height="247" fill="url(#v-rose)"/></g></svg>`;
};
const signe = (l) => `<svg class="logo" width="${l}" viewBox="0 0 293 167" role="img" aria-label="ViceCut"><path fill-rule="evenodd" d="${SIGNE}"/></svg>`;
function dessinerMenu(anime) {
  const m = $('#menu');
  m.hidden = !S.menu;
  if (!S.menu) return;
  if (!S.editeur) return Garage.pile.length ? Garage.dessiner() : Garage.ouvrir();  // en jeu : clavier et manette seulement, la souris reste au jeu
  m.innerHTML = `<div class="m-voile" data-act="fermerMenu"></div>
    <nav class="m-boite ${anime ? 'arrive' : ''}" aria-label="Menu de ViceCut">
      <header><h1>${logo(196)}</h1><span>${etat.version}</span></header>
      <div class="m-lignes">${LIGNES().map((l, i) => `<button class="${i === S.ligneMenu ? 'vise' : ''} ${l.act}" data-act="${l.act}" data-i="${i}">
        <b>${l.nom}</b>${l.ic === 'rond' ? '<span class="rond"></span>' : l.neuf ? '<i class="neuf">Nouvelle version</i>' : ''}<kbd>${l.touche}</kbd></button>`).join('')}</div>
      <div class="g-aide"><i aria-hidden="true">i</i><p class="g-dit" role="status">${LIGNES()[S.ligneMenu]?.sous ?? ''}</p></div>
    </nav>`;
}

// ---------------------------------------------------------------- éditeur
const nu = (ic, nom, plus) => `<button class="bt nu" title="${nom}" aria-label="${nom}" ${plus}>${icone(ic)}</button>`;
function dessinerEditeur() {
  const ed = $('#editeur');
  ed.hidden = !S.editeur;
  if (!S.editeur) return (ed.innerHTML = '');
  ed.className = S.rendu ? 'rendu' : S.nue ? 'nue' : '';
  tailles();
  ed.innerHTML = `
  <header class="haut">
    <div class="marque">${logo(136)}${signe(44)}</div>
    <button class="projet" data-act="outil" data-valeur="projet" data-garder title="Tes projets"><b id="nom-projet" data-brut>${echapper(FILM.nom)}</b><span id="etat-projet"></span></button>
    <div class="milieu"></div>
    <div class="droite">
      ${nu('annuler', 'Annuler (Ctrl Z)', `data-act="annuler" ${passe.length ? '' : 'disabled'}`)}${nu('retablir', 'Rétablir (Ctrl Y)', `data-act="retablir" ${futur.length ? '' : 'disabled'}`)}
      <button class="bt rose" data-act="ouvrirRendu">${icone('rendu')}Rendre la vidéo</button><i class="sep"></i>
      ${nu('sortir', 'Quitter l’éditeur', 'data-act="fermerEditeur"')}
    </div>
  </header>
  <nav class="rail" aria-label="Outils">
    ${Object.entries(OUTILS).map(([id, [ic, nom]]) => `<button class="${S.outil === id ? 'actif' : ''}" aria-pressed="${S.outil === id}" data-act="outil" data-valeur="${id}">${icone(ic, 20)}${nom}</button>`).join('')}
    <span class="pousse"></span>
    <button title="Raccourcis clavier" aria-label="Raccourcis clavier" data-act="feuille" data-valeur="raccourcis">${icone('clavier', 20)}</button>
    <button title="À propos" aria-label="À propos" data-act="feuille" data-valeur="apropos">${icone('info', 20)}</button>
  </nav>
  <aside class="gauche" id="gauche" ${S.outil ? '' : 'hidden'}></aside>
  <main class="scene" id="scene">
    <div class="image" id="image"><svg id="contour" preserveAspectRatio="none" aria-hidden="true"></svg><svg id="survol" preserveAspectRatio="none" aria-hidden="true"><path/></svg><div class="cache" id="cache"><i id="quadrillage" style="opacity:0"></i><i id="voile" style="opacity:0"></i></div><canvas id="cams" aria-hidden="true"></canvas><div id="repere" hidden></div><div id="survol-nom" hidden></div>
      <div class="vue-barre" id="vue-barre" hidden></div><div class="s-haut" id="s-haut"></div>
      <button class="bt plein" data-act="nue" title="Voir l’image en plein écran (F)">${icone('pleinEcran')}Plein écran</button></div>
    <div class="s-bas" id="s-bas"></div>
  </main>
  <aside class="cote">
    <section class="fiche" id="fiche"></section>
    <div class="poignee h" data-poignee="fiche"></div>
    <section class="objets"><header class="p-tete"><button data-act="plierScene" aria-expanded="true"><h2>Dans le film</h2><em id="compte"></em>${icone('chevron', 16)}</button></header>
      <div id="outils-scene" hidden><label class="recherche">${icone('chercher', 16)}<input type="text" id="cherche" value="${echapper(Scene.cherche)}" placeholder="Chercher : mouette, moto, carton…" aria-label="Chercher dans le film" spellcheck="false"><button id="effacer" title="Effacer la recherche (Échap)" aria-label="Effacer la recherche" data-act="effacerRecherche" hidden>${icone('fermer', 14)}</button></label>
      <div class="segments" role="group" aria-label="Quand">${[['', 'À cet instant'], ['1', 'Tout le clip']].map(([v, n]) => `<button class="${!!v === S.toutClip ? 'actif' : ''}" aria-pressed="${!!v === S.toutClip}" data-act="toutClip" data-valeur="${v}">${n}</button>`).join('')}</div></div>
      <ul class="arbre" id="arbre"></ul></section>
  </aside>
  <section class="temps" id="temps">${Temps.html()}</section>
  <div class="poignee v bord-g" data-poignee="gauche" ${S.outil ? '' : 'hidden'}></div>
  <div class="poignee v bord-d" data-poignee="droite"></div>
  <div class="poignee h bord-b" data-poignee="bas" title="Tire vers le haut pour agrandir les pistes"></div>
  ${Plein.html()}${Export.html()}`;
  Export.dessiner(); majGauche(); majFiche(); majArbre(); majVue(); Temps.dessiner(); Effets.quadriller(); cadrer(); Projets.etiquette();
}
function tailles() {
  const r = document.documentElement.style, l = innerWidth, h = innerHeight, t = S.tailles;
  r.setProperty('--gauche', (S.outil ? Math.min(t.gauche, l * 0.26) : 0) + 'px');
  r.setProperty('--droite', Math.min(t.droite, l * 0.26) + 'px');
  r.setProperty('--bas', Math.min(t.bas + Pistes.hauteur() + Musique.hauteur(), h * (t.bas > 326 ? 0.62 : 0.45)) + 'px');
  r.setProperty('--fiche', (t[hautFiche()] ?? 38) + '%');
  plierScene();
  Vitesse.mesurer(); Courbe.mesurer();
}
/** « Dans le film » se replie quand on règle autre chose, pour laisser toute la hauteur aux réglages. Un clic sur son titre le rouvre, tant que l'on
    règle la même sorte de chose. Il s'ouvre tout seul quand il faut y choisir quelqu'un. */
const scenePliee = () => !Scene.choisie() && !Cameras.cueille && !!(S.camera || S.lumiere || S.vfx || S.effet || S.son || S.couche || S.choix) && S.sceneOuverte !== hautFiche();
function plierScene() {
  const c = $('.cote'), b = $('[data-act=plierScene]');
  if (!c) return;
  const p = scenePliee(), libre = !Scene.choisie() && !Cameras.cueille && (p || S.sceneOuverte === hautFiche());
  c.classList.toggle('pliee', p);
  b.setAttribute('aria-expanded', !p); b.disabled = !libre;
}
/** Le panneau du haut a trois tailles, selon ce qu'il montre. */
const hautFiche = () => (Scene.choisie() ? 'objet' : Pistes.choisie() ? 'piste' : porteur() ? 'camera' : S.son ? 'son' : !S.effet && !S.couche && S.choix ? 'morceau' : 'fiche');
/** Redessine un panneau en gardant son défilement tant qu'il montre la même chose. */
function rafraichir(el, cle, html) {
  if (!el) return;
  const y = $('.p-corps', el)?.scrollTop || 0, meme = el.dataset.cle === String(cle);
  el.innerHTML = html; Bulle.verifier();
  el.dataset.cle = cle;
  const corps = $('.p-corps', el);
  if (meme && corps) corps.scrollTop = y;
  el.querySelectorAll('input[type=range]').forEach((r) => Effets.remplir(r));
  const titre = $('#titre-clip', el);
  if (titre) { titre.focus({ preventScroll: true }); titre.setSelectionRange(titre.value.length, titre.value.length); }
}
/** Les boutons Annuler et Rétablir. */
const majAnnuler = () => { for (const [a, l] of [['annuler', passe], ['retablir', futur]]) $(`.haut [data-act=${a}]`)?.toggleAttribute('disabled', !l.length); };
const majGauche = () => S.outil && rafraichir($('#gauche'), S.outil, panneau());
/** Le panneau du haut : ce qui est choisi dans la scène, sinon le morceau. */
const majFiche = () => { const x = Scene.choisie(); tailles(); rafraichir($('#fiche'), x ? `objet ${x.n}` : S.camera || S.lumiere || S.vfx || S.effet || S.son || S.couche || S.choix, x ? Fiche.html(x) : fiche()); $('#fiche')?.classList.remove('absente'); if (x) Fiche.ecrire(); else { Vitesse.mesurer(); Courbe.mesurer(); } };
const majArbre = () => Scene.dessiner();
/** Ceux que le jeu n'a pas pu remettre : seuls ceux à moins de 60 m de la caméra se remarquent vraiment. */
function absents(j) {
  const p = j.proches ?? j.manquants;
  return p ? `<span class="etiquette">${p} absent${p > 1 ? 's' : ''} tout près</span>` : '';
}
function majVue() {
  const h = $('#s-haut');
  if (!h) return;
  const j = Lecture.jeu, m = morceauA(S.t), e = (t) => `<span class="etiquette">${t}</span>`;
  h.innerHTML = !Lecture.demandee ? e('Ton jeu, en pause')
    : !j?.prete ? e(`<i class="attente"></i>${j ? `Remise en place de la scène${j.charge != null ? ` (${j.charge} %)` : ''}` : 'Chargement du clip'}`)
      : `<span class="etiquette">${Lecture.joue ? '<i></i>' : ''}${m && prise(m.prise) ? nomPrise(prise(m.prise)) : ''}</span>${absents(j)}${Scene.message()}${Cameras.message()}`;
  Cameras.barre();
  $('#s-bas').innerHTML = Cameras.libre ? Cameras.aide().map(([k, n]) => `<span><kbd>${k}</kbd>${n}</span>`).join('') + (S.bascules.coordonnees ? `<b id="s-ou" data-brut>${Cameras.ou()}</b>` : '') : '';
  $('#s-bas').hidden = !Cameras.libre;  // ailleurs, les boutons et la page des raccourcis suffisent
}
/** Après un changement du film : tout se redessine, et le jeu suit. */
function majFilm(suivre = true) {
  if (S.choix && !FILM.morceaux.some((m) => m.id === S.choix)) S.choix = null;
  if (S.couche && !Pistes.de(S.couche)) S.couche = null;
  if (S.son && !Musique.choisie()) S.son = null;
  Musique.niveler();
  if (S.effet && !FILM.effets.some((e) => e.id === S.effet)) S.effet = null;
  if ((S.camera && !Cameras.choisie()) || (S.lumiere && !Lumieres.choisie()) || (S.vfx && !Vfx.choisie())) Cameras.lacher();
  S.t = Math.min(S.t, duree());
  dessinerEditeur(); garder();
  if (!FILM.morceaux.length) Lecture.arreter(); else if (suivre) Lecture.suivre();
  Cameras.suivre();
}
/** Place l'image du jeu dans la scène et dit au programme où la dessiner. */
function cadrer() {
  const s = $('#scene'), im = $('#image');
  if (!s || !im || !S.editeur) return;
  const r = s.getBoundingClientRect(), m = S.nue ? 0 : S.rendu ? 20 : 8;
  const k = Math.min((r.width - m * 2) / etat.l, (r.height - m * 2) / etat.h);
  const l = Math.max(1, Math.round(etat.l * k)), h = Math.max(1, Math.round(etat.h * k));
  const x = Math.round((r.width - l) / 2), y = Math.round((r.height - h) / 2);
  Object.assign(im.style, { left: x + 'px', top: y + 'px', width: l + 'px', height: h + 'px' });
  Object.assign($('#s-bas').style, { left: x + 10 + 'px', bottom: y + 10 + 'px', maxWidth: Math.max(200, l - 140) + 'px' });
  const [a, b] = FILM.format.replace(',', '.').split(':').map(Number), voulu = a / b, reel = l / h, c = $('#cache');
  const bx = voulu < reel - 0.01 ? (1 - voulu / reel) * 50 : 0, by = voulu > reel + 0.01 ? (1 - reel / voulu) * 50 : 0;
  c.style.inset = `${by}% ${bx}%`; Scene.tracer(); Cameras.tracer();
  c.className = 'cache' + (S.bascules.tiers && !S.rendu ? ' tiers' : '') + (S.bascules.zone && !S.rendu ? ' zone' : '');
  if (!hote.reel) im.style.backgroundImage = `url(${vignette('couchant', 9, 1280, 720, 0.52)})`;
  hote.envoyer({ t: 'cadre', x: r.left + x, y: r.top + y, l, h });
}
addEventListener('resize', () => { if (S.editeur) { tailles(); Temps.dessiner(); cadrer(); } });

// ---------------------------------------------------------------- les petits « i »
/** L'explication d'un « i », à côté de lui, tant qu'on le survole ou qu'il est choisi au clavier. */
const Bulle = {
  de: null,
  montrer(i) {
    const b = $('#bulle'), r = i.getBoundingClientRect();
    this.de = i; b.textContent = Langue.dire(i.dataset.info); b.hidden = false;
    const l = b.offsetWidth, h = b.offsetHeight, bas = r.bottom + 8 + h < innerHeight;
    b.style.left = `${Math.min(innerWidth - l - 8, Math.max(8, r.left + r.width / 2 - l / 2))}px`;
    b.style.top = `${bas ? r.bottom + 8 : r.top - 8 - h}px`;
  },
  cacher() { this.de = null; $('#bulle').hidden = true; },
  /** Le panneau vient d'être redessiné : son « i » n'est peut-être plus là. */
  verifier() { if (this.de && !this.de.isConnected) this.cacher(); },
  brancher() {
    const i = (e) => e.target.closest?.('.info');
    addEventListener('pointerover', (e) => { const x = i(e); if (x) this.montrer(x); else if (this.de && this.de !== document.activeElement) this.cacher(); });
    addEventListener('focusin', (e) => { const x = i(e); if (x) this.montrer(x); });
    addEventListener('focusout', (e) => { if (i(e)) this.cacher(); });
    addEventListener('click', (e) => { if (i(e)) e.preventDefault(); }, true);
    addEventListener('pointerdown', (e) => { if (i(e)) e.preventDefault(); });  // un clic ne le garde pas ouvert
    addEventListener('scroll', () => this.de && this.cacher(), true);
    document.addEventListener('pointerleave', () => this.de && this.cacher());
  },
};

// ---------------------------------------------------------------- plein écran
/** L'image du film sur tout l'écran, avec de quoi la lire. Les commandes s'effacent quand la souris ne bouge plus. */
const Plein = {
  html: () => `<div class="nue-barre"><button class="bt rose lecture" id="n-lire" data-act="lire" aria-label="Lire" title="Lire (Espace)">${icone('lecture', 20)}</button>
    <b id="n-code"></b><input type="range" id="n-t" min="0" max="1000" step="any" value="0" aria-label="Où en est le film"><span id="n-duree"></span>
    <button class="bt nu" data-act="nue" title="Quitter le plein écran (Échap)" aria-label="Quitter le plein écran">${icone('reduire')}</button></div>`,
  ecrire() {
    const r = S.nue && $('#n-t');
    if (!r) return;
    if (!this.tenu) r.value = duree() ? (S.t / duree()) * 1000 : 0;
    remplir(r);
    $('#n-code').textContent = Temps.code(S.t); $('#n-duree').textContent = Temps.code(duree());
  },
  reveiller() {
    const ed = $('#editeur');
    clearTimeout(this.repos); ed.classList.remove('calme');
    if (!S.nue) return;
    this.ecrire(); Lecture.bouton();
    this.repos = setTimeout(() => { if (S.nue && !$('.nue-barre:hover') && !this.tenu) ed.classList.add('calme'); }, 2200);
  },
  brancher() {
    addEventListener('pointermove', (e) => { if (S.nue && (e.movementX || e.movementY)) this.reveiller(); });
    addEventListener('pointerdown', (e) => { if (e.target.id === 'n-t') this.tenu = true; if (S.nue) this.reveiller(); });
    addEventListener('pointerup', () => { if (this.tenu) { this.tenu = false; this.reveiller(); } });
    addEventListener('input', (e) => { if (e.target.id === 'n-t') Temps.aller((e.target.value / 1000) * duree()); });
    addEventListener('dblclick', (e) => { if (e.target.closest?.('#image') && !e.target.closest('button')) ACTIONS.nue(); });
  },
};

// ---------------------------------------------------------------- feuilles et messages
function dessinerFeuille() {
  const projet = S.feuille === 'projet' && Projets.tous().find((x) => x.id === S.aSupprimer);
  if ((S.feuille === 'supprimer' && !prise(S.aSupprimer)) || (S.feuille === 'projet' && !projet)) S.feuille = null;
  const f = $('#feuille'), apropos = S.feuille === 'apropos';
  f.hidden = !S.feuille;
  if (!S.feuille) return;
  if (projet) {
    f.innerHTML = `<div class="f-voile" data-act="feuille" data-valeur=""></div><div class="f-boite etroite" role="alertdialog" aria-modal="true" aria-labelledby="f-titre" aria-describedby="f-texte">${Projets.question(projet)}</div>`;
    return $('#f-garder').focus();
  }
  if (S.feuille === 'supprimer') {
    const p = prise(S.aSupprimer), np = PRISES.filter((x) => x.sur === p.nom).length, n = FILM.morceaux.filter((m) => m.prise === p.nom).length, autres = Projets.avec(p.nom).map((x) => `« ${echapper(x.nom)} »`);
    f.innerHTML = `<div class="f-voile" data-act="feuille" data-valeur=""></div><div class="f-boite etroite" role="alertdialog" aria-modal="true" aria-labelledby="f-titre" aria-describedby="f-texte">
      <header class="p-tete"><div><h2 id="f-titre">Supprimer « ${nomPrise(p)} » ?</h2></div></header>
      <div class="f-corps"><div class="carte">${imagePrise(p)}<span class="duree">${Temps.court(p.duree)}</span></div>
        <div id="f-texte">${np ? `<p>${np > 1 ? `Ses ${np} pistes ajoutées partent` : 'Sa piste ajoutée part'} avec lui.</p>` : ''}${n ? `<p>Ce clip est dans le film : ${n > 1 ? `ses ${n} morceaux seront retirés` : 'son morceau sera retiré'}.</p>` : ''}${autres.length ? `<p>${autres.length > 1 ? 'D’autres projets s’en servent' : 'Un autre projet s’en sert'} : ${autres.join(', ')}. Ce clip y sera introuvable.</p>` : ''}<p>Ses fichiers vont dans la corbeille de Windows. Tu peux les en ressortir tant qu’elle n’est pas vidée.</p></div>
        <div class="f-choix"><button class="bt" id="f-garder" data-act="feuille" data-valeur="">${p.sur ? 'Garder la piste' : 'Garder le clip'}</button><button class="bt danger" data-act="confirmerSuppression">${icone('poubelle')}Supprimer ${p.sur ? 'la piste' : 'le clip'}</button></div></div></div>`;
    return $('#f-garder').focus();
  }
  const titre = apropos ? 'À propos de ViceCut' : 'Raccourcis clavier';
  f.innerHTML = `<div class="f-voile" data-act="feuille" data-valeur=""></div><div class="f-boite ${apropos ? 'etroite' : ''}" role="dialog" aria-modal="true" aria-label="${titre}">
    <header class="p-tete"><div><h2>${titre}</h2></div><button class="bt nu" aria-label="Fermer" data-act="feuille" data-valeur="">${icone('fermer')}</button></header>
    ${apropos
      ? `<div class="f-corps">${logo(320)}<p>Version ${etat.version}. L’enregistrement, la lecture des clips dans le jeu, les coupes, la vitesse, les caméras, les lumières, l’heure, la météo, les effets et le rendu en vidéo marchent.</p></div>`
      : `<div class="f-corps colonnes">${RACCOURCIS().map(([t, l]) => `<section><h3>${t}</h3><dl>${l.map(([k, n]) => `<dt><kbd>${k}</kbd></dt><dd>${n}</dd>`).join('')}</dl></section>`).join('')}</div>`}</div>`;
}
let finAnnonce;
function annoncer(texte, genre = '') {
  const a = $('#annonces');
  a.innerHTML = `<div class="annonce ${genre}">${echapper(texte)}</div>`;
  clearTimeout(finAnnonce);
  finAnnonce = setTimeout(() => (a.innerHTML = ''), 2600);
}

// ---------------------------------------------------------------- actions
let attenteMaj;
const dire = () => {
  hote.envoyer({ t: 'vue', menu: S.menu, editeur: S.editeur }); garder();
  // Une mise à jour arrivée pendant que l'éditeur était ouvert : une fois tout remis en place dans le jeu.
  clearTimeout(attenteMaj);
  if (!S.menu && !S.editeur && !S.tournage) attenteMaj = setTimeout(() => miseAJour(), 4000);
};
const allume = (act, v) => { const b = $(`[data-act=${act}]`); b.classList.toggle('actif', v); b.setAttribute('aria-pressed', v); };
const ACTIONS = {
  enregistrer: () => { toutFermer(); hote.envoyer({ t: 'enregistrer' }); },
  menerPiste: () => { ACTIONS.fermerMenu(); Lecture.dire('couche appui'); },
  annulerPiste: () => { ACTIONS.fermerMenu(); Lecture.dire('couche'); },
  ouvrirEditeur() { S.editeur = true; S.menu = false; dessinerMenu(); dessinerEditeur(); Voile.neuf = true; dire(); if (FILM.morceaux.length) Lecture.suivre(); },
  fermerEditeur: () => Voile.sortir(),
  fermerMenu() { S.menu = false; dessinerMenu(); dire(); },
  recharger() { Projets.ecrire(); annoncer('Rechargement du mod…'); hote.envoyer({ t: 'recharger' }); if (!hote.reel) location.reload(); },
  outil(v, el) {
    S.outil = S.outil === v && !('garder' in el.dataset) ? null : v;
    document.querySelectorAll('.rail [data-act=outil]').forEach((b) => { const a = b.dataset.valeur === S.outil; b.classList.toggle('actif', a); b.setAttribute('aria-pressed', a); });
    $('#gauche').hidden = $('.bord-g').hidden = !S.outil;
    tailles(); majGauche(); cadrer();
  },
  nue() { S.nue = !S.nue; if (S.nue && Cameras.libre) Cameras.sortir(); $('#editeur').classList.toggle('nue', S.nue); if (!S.nue) Temps.dessiner(); Plein.reveiller(); cadrer(); Lecture.regler(); },
  rien() {},
  plierScene() { S.sceneOuverte = scenePliee() ? hautFiche() : null; tailles(); majArbre(); garder(); },
  courbeVitesse: (v) => Vitesse.courbe(v),
  feuille(v) { S.feuille = v || null; dessinerFeuille(); },
  format(v) { FILM.format = v; garderFilm(); majGauche(); cadrer(); },
  ips(v) { FILM.ips = v; garderFilm(); Export.cote(); },
  ouvrirRendu: () => Export.ouvrir(),
  fermerRendu: () => Export.fermer(),
  lancerRendu: () => Export.lancer(),
  demanderArret: () => Export.demanderArret(),
  continuerRendu: () => Export.continuer(),
  arreterRendu: () => Export.arreter(),
  autreRendu: () => Export.autre(),
  rRes: (v) => Export.regler('res', v),
  rQualite: (v) => Export.regler('qualite', v),
  rCodec: (v) => Export.regler('codec', v),
  rPassage: (v) => Export.choisirPassage(!!v),
  apercu: () => Export.basculerApercu(),
  choisirVideos: () => hote.envoyer({ t: 'choisirVideos' }),
  montrerVideo: () => hote.envoyer({ t: 'montrerVideo' }),
  ouvrirProjet: (v) => Projets.ouvrir(v),
  nouveauProjet: () => Projets.nouveau(),
  dupliquerProjet: (v) => Projets.dupliquer(v),
  supprimerProjet(v) { $('#annonces').innerHTML = ''; S.aSupprimer = v; S.feuille = 'projet'; dessinerFeuille(); },
  confirmerProjet() { S.feuille = null; dessinerFeuille(); Projets.supprimer(S.aSupprimer); },
  montrer: (v) => (Cameras.cueille ? Cameras.cueilli(+v) : Scene.montrer(+v)),
  allerEntree: () => Scene.aller(),
  ouvrirClip: () => Lecture.suivre(),
  effacerRecherche() { Scene.chercher(''); majArbre(); },
  plier(v, el) { S.plis[v] = el.getAttribute('aria-expanded') !== 'true'; majArbre(); },
  toutClip(v) { S.toutClip = !!v; document.querySelectorAll('[data-act=toutClip]').forEach((b) => { const a = !!b.dataset.valeur === S.toutClip; b.classList.toggle('actif', a); b.setAttribute('aria-pressed', a); }); majArbre(); },
  clipScene(v) { const m = places().find((x) => x.prise === v); if (m && v !== Scene.clip()) { if (Lecture.joue) Lecture.lire(); Temps.aller(m.debut); majArbre(); } },
  aimant() { S.aimant = !S.aimant; allume('aimant', S.aimant); },
  muet() {
    S.muet = !S.muet; Son.regler();
    const b = $('#t-son'), nom = S.muet ? 'Remettre le son' : 'Couper le son';
    b.innerHTML = icone(S.muet ? 'muet' : 'son'); b.title = nom; b.setAttribute('aria-label', nom);
  },
  boucle() { S.boucle = !S.boucle; allume('boucle', S.boucle); },
  saut(_, el) {
    const bords = [0, ...places().map((m) => m.fin), ...FILM.cameras.flatMap((c) => [c.t, c.t + c.d])].sort((a, b) => a - b);
    Temps.aller(+el.dataset.sens > 0 ? bords.find((t) => t > S.t + 0.01) ?? duree() : bords.filter((t) => t < S.t - 0.01).at(-1) ?? 0);
  },
  aller: (_, el) => Temps.aller(el.dataset.t === 'fin' ? duree() : +el.dataset.t),
  image(_, el) { if (Lecture.joue) Lecture.lire(); Temps.aller(S.t + el.dataset.sens / ips()); },
  lire: () => Lecture.lire(),
  ajouterClip(v) {
    const p = prise(v), id = nouveau('m'), D = duree();
    if (Lecture.joue) Lecture.lire();
    // À la tête de lecture ; si elle n'a pas bougé depuis l'ajout précédent, à la suite de ce clip et non devant.
    const avant = places().find((m) => m.id === S.suite && Math.abs(m.debut - S.t) < 1e-6);
    let i = 0;
    modifier(() => {
      i = fendre(avant ? avant.fin : S.t);
      const T = places()[i]?.debut ?? D;
      FILM.morceaux.splice(i, 0, { id, prise: v, de: 0, a: p.duree });
      Effets.ouvrir(T, p.duree);
    });
    S.choix = S.suite = id; S.effet = null; Cameras.lacher(); S.t = places()[i].debut; Temps.zoom = null;
    majFilm();
    annoncer(!D ? 'Clip posé. Appuie sur Espace pour le lire.' : S.t > D - 0.06 ? 'Clip ajouté à la fin du film.' : 'Clip ajouté à la tête de lecture.', 'bien');
  },
  /** L'onglet d'une fiche : « camera objectif ». */
  onglet(v) { const [quoi, id] = v.split(' '); S.onglets[quoi] = id; majFiche(); },
  /** La langue, depuis les réglages ou le menu du jeu. */
  langue(v) { Langue.choisir(v); if (S.editeur) majGauche(); Lecture.nommer(); Cameras.tracer(); },
  vueClips(v) { finirRenommer(true); S.vueClips = v; majGauche(); },
  allurePoint: (v) => Courbe.choisir(v),
  allureLibre: () => Courbe.libre(),
  allurePartout: () => Courbe.partout(),
  renommerClip(v) { S.renomme = v; majGauche(); },
  supprimerClip(v) { $('#annonces').innerHTML = ''; S.aSupprimer = v; S.feuille = 'supprimer'; dessinerFeuille(); },
  confirmerSuppression() {
    const nom = S.aSupprimer, sans = (l) => l.filter((m) => m.prise !== nom && m.sur !== nom), siennes = PRISES.filter((p) => p.sur === nom).map((p) => p.nom);
    S.feuille = null; dessinerFeuille();
    if (!prise(nom)) return;
    PRISES = PRISES.filter((p) => p.nom !== nom && p.sur !== nom);  // ses pistes ne servent à rien sans lui
    // Il sort du film, et d'« Annuler » aussi : on ne peut pas y remettre un clip qui n'existe plus.
    const etaitLa = FILM.morceaux.length !== sans(FILM.morceaux).length;
    for (const m of places().reverse()) if (m.prise === nom) Effets.refermer(m.debut, m.fin);
    const etaient = FILM.couches.length; FILM.morceaux = sans(FILM.morceaux); FILM.couches = sans(FILM.couches); FILM.feux = Feux.sans(FILM.feux, nom); garderFilm();
    for (const pile of [passe, futur]) pile.forEach((x, i) => { const f = JSON.parse(x); f.morceaux = sans(f.morceaux); f.couches = sans(f.couches || []); f.feux = Feux.sans(f.feux, nom); pile[i] = JSON.stringify(f); });
    Son.oublier(nom); Scene.oublier(nom);
    if (etaitLa || etaient !== FILM.couches.length) { if (Lecture.joue) Lecture.lire(); majFilm(); } else dessinerEditeur();
    for (const x of [...siennes, nom]) hote.envoyer({ t: 'supprimer', nom: x });
    if (!hote.reel) annoncer('Clip supprimé.', 'bien');
  },
  /** Coupe ce qui est choisi : la caméra, l'effet, sinon le clip qui est sous la tête de lecture. */
  couper() {
    if (Cameras.choisie()) return Cameras.couperIci();
    if (Lumieres.choisie()) return Lumieres.couperIci();
    if (Vfx.choisie()) return Vfx.couperIci();
    if (Effets.choisi()) return Effets.couperIci();
    if (Musique.choisie()) return Musique.couperIci();
    if (Pistes.choisie()) return Pistes.couperIci();
    const m = morceauA(S.t);
    if (!m) return;
    if (S.t - m.debut < sousImage() || m.fin - S.t < sousImage()) return annoncer('Place la tête de lecture au milieu d’un morceau pour le couper.');
    let id;
    modifier(() => { id = FILM.morceaux[fendre(S.t)].id; });
    if (Lecture.morceau === m.id) Lecture.morceau = id;
    S.choix = id; S.effet = null; Cameras.lacher(); majFilm(false); Lecture.regler();
  },
  retirer() {
    if (Cameras.choisie()) return Cameras.retirer();
    if (Lumieres.choisie()) return Lumieres.retirer();
    if (Vfx.choisie()) return Vfx.retirer();
    if (Effets.choisi()) return Effets.retirer();
    if (Musique.choisie()) return Musique.retirer();
    if (Pistes.choisie()) return Pistes.retirer();
    if (Vitesse.oterPoint()) return;
    const id = S.choix || morceauA(S.t)?.id, m = places().find((x) => x.id === id);
    if (!m) return;
    modifier(() => { FILM.morceaux = FILM.morceaux.filter((x) => x.id !== id); Effets.refermer(m.debut, m.fin); });
    S.t = Math.min(m.debut, duree()); majFilm();
  },
  deplacer(_, el) {
    const i = FILM.morceaux.findIndex((x) => x.id === S.choix), j = i + +el.dataset.sens;
    if (i < 0 || j < 0 || j >= FILM.morceaux.length) return;
    modifier(() => { const avant = places(), [m] = FILM.morceaux.splice(i, 1); FILM.morceaux.splice(j, 0, m); Cameras.suivreMorceaux(avant); });
    S.t = places()[j].debut; majFilm();
  },
  poserRepere() {
    if (!FILM.morceaux.length || FILM.reperes.some((r) => Math.abs(r.t - S.t) < 0.01)) return;
    modifier(() => { FILM.reperes.push({ t: S.t, nom: `Repère ${FILM.reperes.length + 1}` }); FILM.reperes.sort((a, b) => a.t - b.t); });
    majFilm(false);
  },
  oterRepere(v) { modifier(() => FILM.reperes.splice(+v, 1)); majFilm(false); },
  importerMusique: () => Musique.importer(),
  poserMusique: (v) => Musique.poser(v),
  supprimerMusique: (v) => Musique.supprimer(v),
  choisirMusique: (v) => Musique.choisir(v),
  retirerMusique: () => Musique.retirer(),
  uneSur: (v) => Musique.regler('un', +v),
  decalerBasses: () => Musique.decaler(),
  allerBasse: (v) => Musique.aller(+v),
  calerBasses: () => Musique.caler(),
  marquerRythme: () => Musique.marquer(),
  effacerRythme: () => Musique.effacer(),
  retrouverRythme: () => Musique.retrouver(),
  montrerRythme: () => Musique.montrer(!Musique.montrees()),
  basseClips: () => Musique.couperClips(),
  basseCameras: () => Musique.couperCameras(),
  annuler() { Vitesse.vise = null; if (reprendreFilm(passe, futur)) majFilm(); },
  retablir() { Vitesse.vise = null; if (reprendreFilm(futur, passe)) majFilm(); },
  poserEffet: (v) => { Effets.poser(v); majAnnuler(); },
  choisirEffet: (v) => Effets.choisir(v),
  timbreSur: (v) => Effets.regler('sur', v),
  poserTimbre: (v) => { Musique.poserTimbre(v); majAnnuler(); },
  couleurVoile: (v) => Cameras.changer((c) => { c.voile = v; }),
  retirerEffet: () => Effets.retirer(),
  effetPartout: () => Effets.toutLeFilm(),
  creerCamera: (v) => Cameras.creer(v),
  nouvelleCamera: () => Cameras.creer('l'),
  choisirCamera(v) { Cameras.choisir(v); const c = Cameras.choisie(); if (c && !Cameras.dedans(c)) Temps.aller(Cameras.pres(c)); },
  retirerCamera: () => Cameras.retirer(),
  typeCamera: (v) => Cameras.type(v),
  suiviCamera: (v) => Cameras.changer((c) => { c.suivi = +v; }),
  cueillir: (v) => Cameras.cueillir(v),
  accrocherCamera: (v) => Cameras.accrocher(+v),
  regarderCamera: (v) => Cameras.regarder(+v),
  detacher: () => Cameras.detacher(),
  detourner: () => Cameras.detourner(),
  regardDevant: () => Cameras.regarderDes(null),
  oterRegard: (v) => Cameras.oterRegard(v),
  piloter: () => Cameras.demander(() => Cameras.piloter()),
  mettreIci: () => Cameras.mettreIci(),
  pointCamera: () => (porteur() || Cameras).ajouterPoint(),
  memePlace: () => Cameras.memePlace(),
  retirerPoint: () => (porteur() || Cameras).retirerPoint(),
  poserMarque: () => Cameras.poserMarque(),
  oterMarque: (v) => Cameras.oterMarque(+v),
  allerMarque: (v) => Cameras.allerMarque(+v),
  creerLumiere: (v) => Lumieres.creer(v),
  lumierePour(v) { const [g, n] = v.split(' '), x = Scene.entree(+n); if (x) Lumieres.creer(g, x); },
  choisirLumiere(v) { Lumieres.choisir(v); const c = Lumieres.choisie(); if (c && !Cameras.dedans(c)) Temps.aller(Cameras.pres(c)); },
  retirerLumiere: () => Lumieres.retirer(),
  dupliquerLumiere: () => Lumieres.dupliquer(),
  genreLumiere: (v) => Lumieres.genre(v),
  accrocherLumiere: (v) => Lumieres.accrocher(v),
  accrocherA: (v) => Lumieres.accrocher('sujet', +v),
  viserLumiere: (v) => Lumieres.viser(!!v),
  viserVersLui: (v) => Lumieres.viser(true, +v),
  suiviLumiere: (v) => Lumieres.changer((c) => { c.suivi = +v; }),
  lumiereIci: () => Lumieres.mettreIci(),
  familleVfx(v) { S.familleVfx = v; majGauche(); },
  creerVfx: (v) => Vfx.creer(v),
  vfxPour(v) { const [g, n] = v.split(' '), x = Scene.entree(+n); if (x) Vfx.creer(g, x); },
  choisirVfx(v) { Vfx.choisir(v); const c = Vfx.choisie(); if (c && !Cameras.dedans(c)) Temps.aller(Cameras.pres(c)); },
  retirerVfx: () => Vfx.retirer(),
  dupliquerVfx: () => Vfx.dupliquer(),
  genreVfx: (v) => Vfx.genre(v),
  couleurVfx: () => Vfx.neutre(),
  accrocherVfx: (v) => Vfx.accrocher(v),
  vfxA: (v) => Vfx.accrocher('sujet', +v),
  suiviVfx: (v) => Vfx.changer((c) => { c.suivi = +v; }),
  vfxIci: () => Vfx.mettreIci(),
  vfxAuSol: () => Vfx.auSol(),
  gizmoMode: (v) => Gizmo.changer({ mode: v }),
  gizmoAxes: () => Gizmo.changer({ propre: !Gizmo.propre() }),
  allerPoint(v) { if (Lecture.joue) Lecture.lire(); Cameras.allerPoint(porteur().choisie(), +v); },
  vueLibre(v) {
    if (!v) { Cameras.demande = Cameras.garde = null; if (!Cameras.libre) return; }
    else if (Cameras.libre) return;
    if (Lecture.joue) Lecture.lire();
    if (v) return Cameras.demander(() => Cameras.entrer());
    Cameras.sortir();
  },
  selection: () => Scene.selection(),
  voirCameras: () => Cameras.BASCULES.voirCameras(!Cameras.voit()),
  meteo(v) { Monde.mettreMeteo(v); },
  mondePartout: () => Monde.partout(),
  mondeOrigine() { Monde.changer((w) => { for (const c of Object.keys(w)) delete w[c]; }); majGauche(); majFiche(); Temps.dessiner(); },
  zoom: (_, el) => Temps.zoomer(+el.dataset.sens),
  ajouterPiste: () => Pistes.tourner(),
  pisteAvec: (v) => Pistes.tourner({ voiture: +v }),
  refairePiste: () => Pistes.tourner({ refaire: S.couche }),
  choisirPiste: (v) => Pistes.choisir(v),
  voirPiste: (v) => Pistes.montrer(v),
  remettrePiste: (v) => Pistes.remettre(v),
  feux: (v) => Feux.regler(v[0], +v[1]),
  feuxOu: (v) => Feux.choisirOu(v),
  allerFeux: (v) => Feux.aller(v),
  retirerFeux: (v) => Feux.retirer(v),
  pisteDe: () => Pistes.bornerIci('de'),
  pisteFin: () => Pistes.bornerIci('fin'),
  decalerPiste: (v) => Pistes.decaler(+v),
  zoomTout: () => Temps.voir(0, Temps.long()),
};
/** Garde le nom écrit. Tout se met à jour sur place : redessiner ferait perdre le clic qui vient de quitter le champ. */
function finirRenommer(oui) {
  const champ = $('#titre-clip'), p = champ && prise(champ.dataset.prise);
  S.renomme = null;
  if (!p) return;
  const titre = champ.value.replace(/\s+/g, ' ').trim();
  if (oui && titre !== (p.titre || '')) {
    p.titre = titre;
    hote.envoyer({ t: 'renommer', nom: p.nom, titre });
    document.querySelectorAll('nom-clip').forEach((x) => { if (x.dataset.prise === p.nom) x.textContent = titrePrise(p); });
  }
  champ.closest('.clip').outerHTML = cartePrise(p);
  garder();
}
/** DIT : le programme l'apprend aussitôt ; sinon c'est à l'appelant de le dire. */
function toutFermer(dit = true) {
  finirRenommer(true); Projets.ecrire(); Export.quitter();
  Scene.chercher('');
  if (Lecture.demandee) Lecture.arreter();
  S.menu = S.editeur = S.nue = false; S.feuille = null; Voile.lever();
  dessinerFeuille(); dessinerMenu(); dessinerEditeur(); if (dit !== false) dire(); garder();
}
/** DIRECT : F11, ou L1 + R1 + flèche gauche, tout de suite dans les véhicules. */
function basculerMenu(manette, direct) {
  if (Voile.la()) return;
  if (direct && S.editeur) return;
  if (S.rendu === 'cours') return annoncer('Un rendu est en cours : annule-le d’abord pour ouvrir le menu.');
  S.manette = manette;
  S.menu = !S.menu; S.feuille = null;
  if (S.menu) S.ligneMenu = 1;
  if (S.menu && !S.editeur) Garage.ouvrir(direct);
  dessinerFeuille(); dessinerMenu(true); dire(); garder();
}

addEventListener('click', (e) => {
  const el = e.target.closest('[data-act],[data-choix],[data-bientot]');
  if (!el || el.disabled) return;
  el.blur();  // Espace et les flèches restent à la lecture
  if ('bientot' in el.dataset) annoncer(`${el.dataset.bientot} : pas encore branché.`);
  else if ('choix' in el.dataset) { if (el.dataset.choix && Scene.montre) Scene.montrer(null); S.choix = el.dataset.choix || null; S.effet = null; Cameras.lacher(); majFiche(); majArbre(); majGauche(); Temps.dessiner(); }
  else ACTIONS[el.dataset.act]?.(el.dataset.valeur, el);
  garder();
});
addEventListener('input', (e) => {
  const r = e.target;
  if (r.id === 'nom-film') { FILM.nom = r.value.trim() || 'Film sans titre'; garderFilm(); $('#nom-projet').textContent = FILM.nom; const c = $('#nom-carte'); if (c) c.textContent = FILM.nom; }
  if (r.id === 'cherche') { Scene.cherche = r.value; majArbre(); }
  if (r.dataset.bascule === 'rSon') return Export.regler('son', r.checked);
  if (r.dataset.bascule === 'rCouchee') return Export.regler('couchee', r.checked);
  if (r.dataset.bascule === 'rFlou') return Export.regler('flou', r.checked);
  if (r.dataset.bascule === 'rNeuronal') { Export.dlss5 = null; Export.regler('neuronal', r.checked); return Export.reglerDlss5(); }
  if (r.dataset.bascule === 'coucheVue') return Pistes.montrer(S.couche);
  if (r.dataset.bascule === 'figer') return Monde.figer(r.checked);
  if (r.dataset.bascule === 'enneiger') return Monde.enneiger(r.checked);
  if (Object.hasOwn(Cameras.BASCULES, r.dataset.bascule)) return Cameras.BASCULES[r.dataset.bascule](r.checked);
  if (r.dataset.bascule === 'neuve') return Feux.garderNeuve(r.checked);
  if (Object.hasOwn(Lumieres.BASCULES, r.dataset.bascule)) return Lumieres.BASCULES[r.dataset.bascule](r.checked);
  if (Object.hasOwn(Vfx.BASCULES, r.dataset.bascule)) return Vfx.BASCULES[r.dataset.bascule](r.checked);
  if (r.dataset.bascule === 'rythme') return Musique.montrer(r.checked);
  if (r.dataset.bascule) { S.bascules[r.dataset.bascule] = r.checked; cadrer(); majVue(); garder(); }
});
addEventListener('pointerdown', (e) => { if (S.renomme && !e.target.closest?.('.titre-clip')) finirRenommer(true); }, true);
addEventListener('focusout', (e) => {
  // Un clic ailleurs garde le nom ; le panneau redessiné ou la fenêtre quittée ne ferment pas le champ.
  if (e.target.id === 'titre-clip') setTimeout(() => { const c = $('#titre-clip'); if (c && c === e.target && document.activeElement !== c) finirRenommer(true); });
});
addEventListener('toggle', (e) => {
  const c = e.target.dataset?.repli;
  if (!c) return;
  S.replis = S.replis.filter((x) => x !== c);
  if (!e.target.open) S.replis.push(c); else { Vitesse.mesurer(); Courbe.mesurer(); }
  garder();
}, true);
addEventListener('pointerdown', (e) => {
  const p = e.target.closest?.('[data-poignee]');
  if (!p || e.button !== 0) return;
  const q = p.dataset.poignee === 'fiche' ? hautFiche() : p.dataset.poignee, t0 = S.tailles[q] ?? 38, x0 = e.clientX, y0 = e.clientY, h = $('.cote').clientHeight;
  const entre = (a, v, b) => Math.min(b, Math.max(a, v));
  const sens = p.classList.contains('v') ? 'tire-v' : 'tire-h';
  document.body.classList.add(sens);
  glisser(e, (ev) => {
    const dx = ev.clientX - x0, dy = ev.clientY - y0;
    S.tailles[q] = q === 'gauche' ? entre(270, t0 + dx, 480) : q === 'droite' ? entre(280, t0 - dx, 480) : q === 'bas' ? entre(224, t0 - dy, 640) : entre(20, t0 + (dy / h) * 100, 80);
    tailles(); Temps.dessiner(); cadrer();
  }, () => document.body.classList.remove(sens));
});
const viser = (i) => { S.ligneMenu = i; const d = $('.m-boite .g-dit'); if (d) d.textContent = LIGNES()[i].sous; document.querySelectorAll('.m-lignes button').forEach((b) => b.classList.toggle('vise', +b.dataset.i === i)); };
const avancer = (sens) => { const n = LIGNES().length; viser((S.ligneMenu + sens + n) % n); };
/** Ferme ce qui est au-dessus : Échap au clavier, rond à la manette. */
function echap() {
  if (S.feuille) ACTIONS.feuille('');
  else if (S.menu) ACTIONS.fermerMenu();
  else if (S.rendu) Export.fermer();
  else if (S.nue) ACTIONS.nue();
  else if (Cameras.cueille) Cameras.cueillir(null);
  else if (Cameras.libre) ACTIONS.vueLibre('');
  else if (Scene.montre) Scene.montrer(null);
  else if (S.camera) Cameras.choisir(null);
  else if (S.lumiere) Lumieres.choisir(null);
  else if (S.vfx) Vfx.choisir(null);
  else if (S.effet) Effets.choisir(null);
  else if (S.son) Musique.choisir(null);
  else if (S.couche) Pistes.choisir(null);
  garder();
}
function manette(b) {
  if (Voile.la()) return;
  if (S.menu && !S.editeur) return;  // ses touches viennent par « nav »
  if (b === 'rond') return echap();
  if (!S.menu) return;
  if (b === 'croix') ACTIONS[LIGNES()[S.ligneMenu].act](); else avancer(b === 'bas' ? 1 : -1);
  garder();
}
function toucheEditeur(e) {
  if (e.target.matches('input[type=text], input[type=number]')) return;
  const k = e.key.toLowerCase(), faire = {
    ' ': () => e.repeat || Lecture.lire(),
    arrowleft: () => { if (Lecture.joue) Lecture.lire(); Temps.aller(S.t - (e.shiftKey ? 1 : 1 / ips())); },
    arrowright: () => { if (Lecture.joue) Lecture.lire(); Temps.aller(S.t + (e.shiftKey ? 1 : 1 / ips())); },
    arrowup: () => Scene.voisine(-1), arrowdown: () => Scene.voisine(1),
    home: () => Temps.aller(0), end: () => Temps.aller(duree()),
    delete: ACTIONS.retirer, c: ACTIONS.couper, m: ACTIONS.poserRepere, b: () => Musique.aller(e.shiftKey ? -1 : 1), n: () => e.repeat || Musique.marquer(), f: () => e.repeat || ACTIONS.nue(),
    v: () => e.repeat || S.nue || ACTIONS.vueLibre(!Cameras.libre), p: () => e.repeat || ACTIONS.pointCamera(),
    s: () => e.repeat || S.nue || Scene.selection(),
    ...(Gizmo.sujet() ? { g: () => ACTIONS.gizmoMode('d'), r: () => ACTIONS.gizmoMode('t'), t: () => ACTIONS.gizmoMode('g'), x: () => e.repeat || ACTIONS.gizmoAxes() } : {}),
  }[k];
  if (S.rendu && (S.rendu !== 'reglages' || e.ctrlKey || ![' ', 'arrowleft', 'arrowright', 'home', 'end'].includes(k))) return;
  const f = e.ctrlKey ? { z: ACTIONS.annuler, y: ACTIONS.retablir }[k] : faire;
  if (!f) return;
  e.preventDefault(); f(); garder();
}
addEventListener('mousemove', (e) => {
  const b = e.target.closest?.('.m-lignes button');
  if (b && +b.dataset.i !== S.ligneMenu) viser(+b.dataset.i);
});
addEventListener('keydown', (e) => {
  if (e.key === TOUCHE || (e.key === 'F11' && !hote.reel)) { e.preventDefault(); if (!hote.reel) basculerMenu(false, e.key === 'F11'); return; }
  if (S.menu && !S.editeur) { const k = Garage.page()?.saisie && (e.key === 'Backspace' ? 'efface' : /^[a-z0-9 ]$/i.test(e.key) && 'car.' + e.key.toUpperCase().replace(' ', '_')) || Garage.CLAVIER[e.key]; if (k) { e.preventDefault(); if (!e.repeat && !hote.reel) Garage.nav(k, true, 'clavier'); } return; }
  if (/^F\d+$/.test(e.key) || (e.ctrlKey && 'rpfgsRPFGS+-0'.includes(e.key))) e.preventDefault();
  if (e.target.id === 'titre-clip' && (e.key === 'Enter' || e.key === 'Escape')) { e.preventDefault(); return finirRenommer(e.key === 'Enter'); }
  if (['nom-film', 'r-nom'].includes(e.target.id) && (e.key === 'Enter' || e.key === 'Escape')) return e.target.blur();
  if (e.target.id === 'cherche' && (e.key === 'Enter' || (e.key === 'Escape' && !e.target.value))) return e.target.blur();
  if (e.target.id === 'cherche' && e.key === 'Escape') return ACTIONS.effacerRecherche();
  if (e.key === 'Escape') return echap();
  if (!S.menu) return void (S.editeur && !S.feuille && toucheEditeur(e));
  const l = LIGNES(), k = e.key.toLowerCase();
  if (k === 'arrowdown' || k === 'arrowup') { e.preventDefault(); avancer(k === 'arrowdown' ? 1 : -1); }
  else if (k === 'enter') { e.preventDefault(); if (!e.repeat) ACTIONS[l[S.ligneMenu].act](); }
  else if (!e.ctrlKey && !e.repeat) {
    const i = l.findIndex((x) => x.touche.toLowerCase() === k);
    if (i >= 0) { viser(i); ACTIONS[l[i].act](); }
  }
  garder();
});
addEventListener('keyup', (e) => { if (!hote.reel && S.menu && !S.editeur && Garage.CLAVIER[e.key]) Garage.nav(Garage.CLAVIER[e.key], false, 'clavier'); });
addEventListener('contextmenu', (e) => e.preventDefault());
addEventListener('dragstart', (e) => e.preventDefault());
Temps.brancher(document); Effets.brancher(); Cameras.brancher(); Lumieres.brancher(); Vfx.brancher(); Monde.brancher(); Vitesse.brancher(); Courbe.brancher(); Pistes.brancher(); Musique.brancher(); Bulle.brancher(); Plein.brancher(); Export.brancher();

hote.ecouter((m) => {
  // « f7 » : la version 1.0.0, encore en mémoire quand le jeu tournait pendant la mise à jour.
  if (m.t === 'menu' || m.t === 'f7') basculerMenu(m.b === 'manette' || m.b === 'manette-garage', /garage$/.test(m.b));
  if (m.t === 'garage') Garage.recevoir(m.m);
  if (m.t === 'vehicules') Garage.lireGardes(m.texte);
  if (m.t === 'vehiculesGardes') Garage.gardesEcrits(m);
  if (m.t === 'nav') Garage.nav(m.k, m.bas, m.qui);
  if (m.t === 'manette') manette(m.b);
  if (m.t === 'cacher') toutFermer();
  if (m.t === 'dessine') requestAnimationFrame(() => requestAnimationFrame(() => hote.envoyer({ t: 'dessine', n: m.n })));  // le programme ne montre la page qu'une fois dessinée
  if (m.t === 'etat') { etat = { ...etat, ...m }; cadrer(); dessinerMenu(); }
  if (m.t === 'annonce') annoncer(m.texte, m.genre);
  if (m.t === 'enregistrement') {
    if (m.actif) rec = { nom: m.nom, debut: performance.now() - (m.ecoule || 0) };
    else {
      rec = null;
      if (m.duree != null) annoncer(`Enregistrement gardé : ${Temps.court(m.duree)}, ${m.personnes} personnages, ${m.vehicules} véhicules, ${m.objets} objets.`, 'bien');
    }
    dessinerMenu();
  }
  if (m.t === 'prises') { PRISES = m.liste || []; Noms.charger().then(() => nommerClips()); if (S.editeur) dessinerEditeur(); }
  if (m.t === 'projets') Projets.recevoir(m.liste || []);
  if (m.t === 'projetGarde') Projets.repondre(m);
  if (m.t === 'lecture') Lecture.nouvelle(m);
  if (m.t === 'couche') Pistes.recevoir(m);
  if (m.t === 'film') Export.recevoir(m.m);
  if (m.t === 'videos') Export.recevoirDisque(m);
  if (m.t === 'son') Son.parMod(m.mod);
  if (m.t === 'musique') Musique.recevoir(m);
  if (m.t === 'musiques') Musique.recevoirBanque(m.liste || []);
  if (m.t === 'scene') Scene.recevoir(m.m);
  if (m.t === 'oeil') Cameras.recevoir(m.m);
  if (m.t === 'lueurs') Lumieres.recevoir(m.m);
  if (m.t === 'artifs') Vfx.recevoir(m.m);
  if (m.t === 'vise') Scene.recevoirVise(m.m);
  if (m.t === 'touche') Vfx.recevoirTouche(m.m);
  if (m.t === 'trajets') Cameras.recevoirTrajets(m.m);
  if (m.t === 'ancres') Cameras.recevoirAncres(m.m || '');
  if (m.t === 'cibles') Cameras.recevoirCibles(m.m);
  if (m.t === 'trace') { Cameras.natif = m.m === '1'; Cameras.tracer(); Scene.tracer(); }
  if (m.t === 'forme') Scene.recevoirForme(m.m);
  if (m.t === 'fiche') Fiche.recevoir(m.m);
  if (m.t === 'css') {
    const vieux = $('link'), neuf = vieux.cloneNode();
    neuf.href = 'style.css?' + Date.now();
    neuf.onload = () => { vieux.remove(); if (S.editeur) { Temps.dessiner(); cadrer(); } };
    vieux.after(neuf);
  }
});

// ---------------------------------------------------------------- départ
// Une mise à jour faite pendant que l'on joue ne montre rien : ni la page rechargée alors qu'elle était cachée, ni le
// mod rechargé par « recharge-auto.txt ».
const discrete = hote.reel && localStorage.getItem('fermer-apres') === '1';
if (discrete) localStorage.removeItem('fermer-apres');
if (hote.reel && !params.has('menu') && document.visibilityState === 'hidden') S.menu = S.editeur = false;
if (params.has('menu')) S.menu = params.get('menu') === '1' && !discrete;
if (params.has('editeur')) S.editeur = params.get('editeur') === '1' && !discrete;
if (!hote.reel) {
  if (!params.has('menu') && !params.has('editeur') && !S.editeur) S.menu = true;
  document.body.classList.add('apercu');
  Noms.charger().then(() => nommerClips());
  PRISES = [{ nom: '2026-01-01_12-00-00', duree: 37.337, personnes: 587, vehicules: 170, objets: 72, heure: '07:43:04', version: 1, taille: 1283e6 },
    { nom: '2026-01-01_10-00-00', duree: 12.4, personnes: 41, vehicules: 18, objets: 9, heure: '20:12:00', version: 2, poses: 9000, taille: 74e6 }];
  document.body.style.backgroundImage = `url(${vignette('couchant', 9, 1280, 720, 0.52)})`;
}
if (S.rendu) { Lecture.dire('film annuler'); Lecture.dire('film natif 0'); }  // rechargée en plein rendu : plus rien ne le mène
S.rendu = null;
S.tournage = null;  // rechargée en route : la piste, si elle va au bout, attendra dans la fiche du clip
dessinerMenu(true); dessinerEditeur(); dessinerFeuille();
if (params.get('annonce') && !discrete) annoncer(params.get('annonce'), 'bien');
history.replaceState(null, '', location.pathname);
hote.envoyer({ t: 'pret' });
hote.envoyer({ t: 'prises' });
Projets.disque.demander();
Musique.demander();
addEventListener('pagehide', () => Projets.ecrire());
// Mise à jour sans toucher au jeu : un jeton nouveau dans « recharge-auto.txt » recharge le mod une fois, menu fermé.
const miseAJour = () => hote.reel && !rec && !S.tournage && fetch('recharge-auto.txt', { cache: 'no-store' }).then((r) => (r.ok ? r.text() : '')).then((j) => {
  j = j.trim();
  const force = j.startsWith('force');  // même éditeur ouvert : il se rouvre tout seul
  if (j.startsWith('ferme') && localStorage.getItem('jeton') !== j) toutFermer();  // rend la main au jeu
  if (!j || localStorage.getItem('jeton') === j || (!force && (S.menu || S.editeur))) return;
  localStorage.setItem('jeton', j);
  if (S.editeur) return hote.envoyer({ t: 'recharger', ouvre: 'editeur' });
  localStorage.setItem('fermer-apres', '1');
  hote.envoyer({ t: 'recharger', ouvre: 'rien' });
}).catch(() => {});
miseAJour();
dire(); garder();
