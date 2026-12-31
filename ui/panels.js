// Panneaux de gauche, fiche du morceau choisi et liste de ce que contient le film.
const nombre = (n) => String(n).replace(/\B(?=(\d{3})+$)/g, ' ');
const segments = (nom, choix, actif, plus) => `<div class="segments" role="group" aria-label="${nom}">${choix.map((c) =>
  `<button class="${c === actif ? 'actif' : ''}" aria-pressed="${c === actif}" ${plus} data-valeur="${c}">${c}</button>`).join('')}</div>`;
/** Un petit « i » : l'explication vient au survol, ou au clavier. */
// Jamais un <button> : dans l'étiquette d'un interrupteur, il serait ce qu'elle commande, et l'interrupteur ne recevrait plus aucun clic.
const info = (texte) => (texte ? `<span class="info" role="img" tabindex="0" data-info="${texte}" aria-label="Aide : ${texte}">i</span>` : '');
const bascule = (nom, cle, v, aide = '') => `<label class="bascule"><span>${nom}${info(aide)}</span><input type="checkbox" ${v ? 'checked' : ''} data-bascule="${cle}"><i></i></label>`;
const section = (cle, titre, corps, aide = '') => `<details class="section" ${S.replis.includes(cle) ? '' : 'open'} data-repli="${cle}"><summary><span>${titre}</span>${info(aide)}${icone('chevron', 16)}</summary><div>${corps}</div></details>`;

/** L'en-tête d'une fiche : ce que c'est, quand, et ce qu'on peut en faire. ACTES : [icône, nom, action]. NOM : le champ où il s'écrit, s'il se change. */
const teteFiche = ({ signe, titre, nom, dessous, actes = [], fermer }) => `<header class="p-tete">${signe}<div>${nom ? `<input type="text" id="${nom}" class="nom" value="${titre}" title="Clique pour le renommer" aria-label="Nom" spellcheck="false" maxlength="40">` : `<h2>${titre}</h2>`}<p>${dessous}</p></div>
  <span class="actes">${actes.map(([ic, n, act]) => `<button class="bt nu" title="${n}" aria-label="${n}" data-act="${act}">${icone(ic, 16)}</button>`).join('')}<button class="bt nu" title="Fermer" aria-label="Ne plus choisir" ${fermer}>${icone('fermer', 16)}</button></span></header>`;
/** Les onglets d'une fiche. S garde celui de chaque sorte de fiche. */
const onglets = (quoi, l) => `<div class="segments onglets" role="group" aria-label="Réglages">${l.map(([id, n]) => `<button class="${S.onglets[quoi] === id ? 'actif' : ''}" aria-pressed="${S.onglets[quoi] === id}" data-act="onglet" data-valeur="${quoi} ${id}">${n}</button>`).join('')}</div>`;
/** Un choix parmi deux ou trois, sur une ligne. */
const choixFiche = (nom, act, actif, l, aide = '') => `<div class="choix-ligne"><span>${nom}${info(aide)}</span><div class="segments" role="group" aria-label="${nom}">${l.map(([v, t]) => `<button class="${actif === v ? 'actif' : ''}" aria-pressed="${actif === v}" data-act="${act}" data-valeur="${v}">${t}</button>`).join('')}</div></div>`;
/** Les points d'une caméra, d'une lumière ou d'un VFX : passer de l'un à l'autre, en ajouter, en retirer. */
const rangeePoints = (c, aide) => {
  const de = porteur() || Cameras, vus = Cameras.vus(c), n = vus.length, i = de.rang(c), r = vus.indexOf(i), b = (ic, nom, act, v, non) => `<button class="bt nu" data-act="${act}" ${v == null ? '' : `data-valeur="${v}"`} title="${nom}" aria-label="${nom}" ${non ? 'disabled' : ''}>${icone(ic, 16)}</button>`;
  return `<div class="points">${b('planPrec', 'Point précédent', 'allerPoint', vus[r - 1] ?? '', !r)}<span>${n > 1 ? `Point ${r + 1} sur ${n}<small>${Temps.code(c.t + c.points[i].t)}</small>` : `Un seul point${info(aide)}`}</span>${b('planSuiv', 'Point suivant', 'allerPoint', vus[r + 1] ?? '', r >= n - 1)}<i class="sep"></i>${b('enlever', `Retirer le point ${r + 1}`, 'retirerPoint', null, c.points.length < 2)}${b('ajouter', 'Ajouter un point à la tête de lecture (P)', 'pointCamera')}</div>`;
};
const OUTILS = {
  projet: ['film', 'Projet'], clips: ['clips', 'Clips'], musique: ['musique', 'Musique'], cameras: ['camera', 'Caméras'], lumieres: ['lumiere', 'Lumières'], vfx: ['etincelle', 'VFX'],
  monde: ['monde', 'Monde'], effets: ['effets', 'Effets'], reperes: ['repere', 'Repères'], reglages: ['reglages', 'Réglages'],
};

const PANNEAUX = {
  projet: () => Projets.panneau(),
  musique: () => Musique.panneau(),
  clips: () => ['Clique sur un clip pour l’ajouter au film', `
    <div class="clips-haut"><button class="bt ${PRISES.length ? '' : 'rose'} large" data-act="enregistrer">${icone('ajouter')}Enregistrer un clip</button>
      <div class="segments" role="group" aria-label="Affichage des clips">${[['grille', 'Vignettes'], ['liste', 'Liste']].map(([v, n]) => `<button class="${S.vueClips === v ? 'actif' : ''}" aria-pressed="${S.vueClips === v}" title="${n}" aria-label="${n}" data-act="vueClips" data-valeur="${v}">${icone(v === 'liste' ? 'liste' : 'clips', 16)}</button>`).join('')}</div></div>
    ${PRISES.some((p) => !p.sur) ? `<div class="${S.vueClips === 'liste' ? 'clips-liste' : 'cartes une'}">${PRISES.filter((p) => !p.sur).map(cartePrise).join('')}</div>`
      : '<p class="vide">Aucun enregistrement pour l’instant. Ferme l’éditeur, ouvre le menu (F12, ou R1 + flèche gauche) et choisis Enregistrer : tout ce qui vit autour de toi est gardé, jusqu’à ce que tu l’arrêtes.</p>'}`],
  cameras: () => Cameras.panneau(),
  lumieres: () => Lumieres.panneau(),
  vfx: () => Vfx.panneau(),
  monde: () => Monde.panneau(),
  effets: () => Effets.panneau(),
  reperes: () => ['Des notes posées sur la table de montage', `
    ${FILM.reperes.length ? `<ul class="lignes">${FILM.reperes.map((r, i) => `<li><button data-act="aller" data-t="${r.t}">${icone('repere', 16)}<span data-brut>${echapper(r.nom)}</span><time>${Temps.code(r.t)}</time></button>
      <button class="bt nu petit" title="Retirer ce repère" aria-label="Retirer ce repère" data-act="oterRepere" data-valeur="${i}">${icone('fermer', 14)}</button></li>`).join('')}</ul>` : '<p class="vide">Aucun repère. Pose-en un pour retrouver un moment du film.</p>'}
    <button class="bt large" data-act="poserRepere" ${FILM.morceaux.length ? '' : 'disabled'}>${icone('ajouter')}Poser un repère ici</button>`],
  reglages: () => ['Valables pour tous tes films', `
    <h3>Langue</h3><div class="puces langues" data-brut>${LANGUES.map(([c, n]) => `<button class="puce ${c === Langue.code ? 'actif' : ''}" aria-pressed="${c === Langue.code}" lang="${c}" data-act="langue" data-valeur="${c}">${n}</button>`).join('')}</div>
    <h3>Repères sur l’image</h3>${bascule('Règle des tiers', 'tiers', S.bascules.tiers)}${bascule('Zone sûre pour les titres', 'zone', S.bascules.zone)}
    <h3>Vue libre</h3>${bascule('Coordonnées de la caméra', 'coordonnees', S.bascules.coordonnees, 'Affichées en bas de l’image, à côté de la vitesse : la position, l’orientation et l’instant du clip')}`],
};
/** Le ciel miniature du panneau Monde, selon l'heure. */
function ciel(h) {
  const cles = [[0, '#05070f', '#141c3a'], [5, '#0d1430', '#3a3560'], [6.5, '#3b4f86', '#f0a07a'], [9, '#4a92d0', '#bfe0f0'], [16, '#3f86c8', '#d6e6ea'], [19, '#4b3a78', '#ff8f5c'], [20.5, '#1a1840', '#7a3f6e'], [22, '#070914', '#1a2145'], [24, '#05070f', '#141c3a']];
  const i = cles.findIndex((c, n) => h >= c[0] && h <= cles[n + 1][0]), a = cles[i], b = cles[i + 1], p = Math.round((h - a[0]) / (b[0] - a[0]) * 100);
  const mel = (n) => `color-mix(in oklab, ${b[n]} ${p}%, ${a[n]})`;
  const jour = h > 6 && h < 20.5, x = jour ? (h - 6) / 14.5 : ((h + 24 - 20.5) % 24) / 9.5, y = 88 - Math.sin(Math.PI * x) * 66;
  return `background:radial-gradient(circle at ${8 + x * 84}% ${y}%, ${jour ? '#fff4cf 0 7px, #fff4cf55 8px, transparent 46px' : '#dfe7ff 0 5px, #dfe7ff33 6px, transparent 30px'}),linear-gradient(${mel(1)},${mel(2)})`;
}

const panneau = () => {
  const [aide, corps] = PANNEAUX[S.outil]();
  return `<header class="p-tete"><div><h2>${OUTILS[S.outil][1]}</h2><p>${aide}</p></div>
    <button class="bt nu" title="Fermer le panneau" aria-label="Fermer le panneau" data-act="outil" data-valeur="${S.outil}">${icone('fermer')}</button></header><div class="p-corps">${corps}</div>`;
};

// Une prise enregistrée en jeu : son nom est la date de l'enregistrement.
const MOIS = ['janv.', 'févr.', 'mars', 'avr.', 'mai', 'juin', 'juil.', 'août', 'sept.', 'oct.', 'nov.', 'déc.'];
const heureDe = (p) => { const [h, m] = p.heure.split(':').map(Number); return h + m / 60; };
function datePrise(p) {
  const [j, h] = p.nom.split('_'), [, m, d] = j.split('-').map(Number), [hh, mm] = h.split('-');
  return `${d} ${MOIS[m - 1]} à ${+hh} h ${mm}`;
}
/** Le nom que ViceCut donne au clip : ce que l'on y conduit et l'heure du jeu. Le résumé d'une prise le dit depuis la 1.50 (« conduit ») ; pour une
    plus ancienne, on l'apprend en ouvrant le clip (Scene.recevoir), et on le retient. '' : à pied. */
const APPRIS = (() => { try { return JSON.parse(localStorage.getItem('conduits')) || {}; } catch { return {}; } })();
const nomAuto = (p) => {
  const cle = p.conduit ?? APPRIS[p.nom], n = cle && Noms.table ? Noms.de(cle, 1) : null;
  return cle === '' ? `À pied, ${p.heure.slice(0, 5)}` : n?.brut ? `${n.nom}, ${p.heure.slice(0, 5)}` : '';
};
function apprendre(nom, cle) {
  const p = prise(nom);
  if (!p || p.sur || p.conduit != null || APPRIS[nom] === cle) return;
  APPRIS[nom] = cle; localStorage.setItem('conduits', JSON.stringify(APPRIS)); nommerClips();
}
/** Les noms déjà à l'écran changent sur place. */
const nommerClips = () => { document.querySelectorAll('nom-clip').forEach((x) => { const p = prise(x.dataset.prise), t = p && titrePrise(p); if (t && x.dataset.dit !== t) { x.dataset.dit = t; x.textContent = t; } }); if (S.editeur && S.outil === 'clips' && !S.renomme) majGauche(); };
const titrePrise = (p) => p.titre || nomAuto(p) || datePrise(p);
/** Le nom donné au clip, sinon le nôtre, sinon sa date. L'élément se met à jour sur place quand on renomme. */
const nomPrise = (p) => `<nom-clip data-prise="${p.nom}">${echapper(titrePrise(p))}</nom-clip>`;
/** L'image prise au début de l'enregistrement ; pour un clip plus ancien, le ciel à l'heure du jeu. */
const imagePrise = (p) => (p.image ? `<img alt="" draggable="false" src="https://prises.example/${p.nom}.jpg">` : `<span class="sans-image" style="${ciel(heureDe(p))}"></span>`);
function cartePrise(p) {
  const n = FILM.morceaux.filter((m) => m.prise === p.nom).length;
  const taille = p.taille ? `<span class="taille" title="Sa taille sur le disque">${Export.octets(p.taille)}</span>` : '';
  const image = `${imagePrise(p)}<span class="duree">${Temps.court(p.duree)}${taille}</span>${n ? '<span class="dedans">Dans le film</span>' : ''}`;
  if (S.renomme === p.nom)
    return `<div class="clip"><div class="carte paysage">${image}<label class="titre-clip"><span>Nom du clip</span>
      <input type="text" id="titre-clip" data-prise="${p.nom}" value="${echapper(p.titre || '')}" placeholder="${echapper(nomAuto(p) || datePrise(p))}" spellcheck="false" maxlength="60"></label>
      <small>Entrée pour garder, Échap pour annuler</small></div></div>`;
  const dit = `${p.titre || nomAuto(p) ? datePrise(p) : `${p.heure.slice(0, 5)} dans le jeu`}, ${nombre(p.personnes)} personnages, ${nombre(p.vehicules)} véhicules`;
  const outil = (ic, nom, act) => `<button class="bt nu" title="${nom}" aria-label="${nom}" data-act="${act}" data-valeur="${p.nom}">${icone(ic, 16)}</button>`;
  if (S.vueClips === 'liste') return `<div class="clip"><button class="ligne-clip" data-act="ajouterClip" data-valeur="${p.nom}" title="Ajouter ce clip au film : ${dit}">
    <span class="vue">${imagePrise(p)}</span><span class="mots"><b>${nomPrise(p)}</b><small>${n ? '<em>Dans le film</em>, ' : ''}${p.titre || nomAuto(p) ? datePrise(p) : `${p.heure.slice(0, 5)} dans le jeu`}</small></span><time>${Temps.court(p.duree)}${taille}</time></button>
    <span class="c-outils">${outil('crayon', 'Renommer ce clip', 'renommerClip')}${outil('poubelle', 'Supprimer ce clip', 'supprimerClip')}</span></div>`;
  return `<div class="clip"><button class="carte paysage" data-act="ajouterClip" data-valeur="${p.nom}" title="Ajouter ce clip au film">
    ${image}<b>${nomPrise(p)}</b><small>${dit}</small></button>
    <span class="c-outils">${outil('crayon', 'Renommer ce clip', 'renommerClip')}${outil('poubelle', 'Supprimer ce clip', 'supprimerClip')}</span></div>`;
}

const fiche = () => {
  const k = Cameras.choisie();
  if (k) return Cameras.fiche(k);
  const u = Lumieres.choisie();
  if (u) return Lumieres.fiche(u);
  const v = Vfx.choisie();
  if (v) return Vfx.fiche(v);
  const e = Effets.choisi();
  if (e) return Effets.fiche(e);
  const s = Musique.choisie();
  if (s) return Musique.fiche(s);
  const q = Pistes.choisie();
  if (q) return Pistes.fiche(q);
  const m = places().find((x) => x.id === S.choix), p = m && prise(m.prise);
  if (!m) return `<div class="vide">${icone('suivre', 26)}<b>Rien de choisi</b><p>Clique sur un morceau de la table de montage, ou coche « Sélection » et clique dans l’image.</p></div>`;
  const i = FILM.morceaux.findIndex((x) => x.id === m.id), seul = FILM.morceaux.length < 2;
  const bt = (ic, nom, act, plus = '') => `<button class="bt large" data-act="${act}" ${plus}>${icone(ic)}${nom}</button>`;
  const f = (x) => x.toFixed(1).replace('.', ',');
  return `${teteFiche({ signe: icone('clips', 18), titre: p ? nomPrise(p) : 'Clip introuvable', dessous: `${Temps.code(m.debut)} à ${Temps.code(m.fin)}`, fermer: 'data-choix=""', actes: [['ciseaux', 'Couper à la tête de lecture (C)', 'couper'], ...(seul ? [] : [['poubelle', 'Retirer du film (Suppr)', 'retirer']])] })}<div class="p-corps">
    ${p ? `<dl class="faits"><dt>Passage du clip</dt><dd>${f(m.de)} à ${f(m.a)} s</dd><dt>Heure dans le jeu</dt><dd>${Monde.heure(m)}${m.monde?.h == null ? '' : m.monde.fige ? ', figée' : ', changée'}</dd>${m.monde?.meteo ? `<dt>Météo</dt><dd>${Monde.meteo(m)}</dd>` : ''}</dl>
      ${p.poses ? '' : '<p class="aide tard">Ce clip date d’avant l’enregistrement des gestes : les personnages glissent sans bouger. Refais-en un pour les avoir.</p>'}
      ${p.son ? '' : '<p class="aide tard">Ce clip n’a pas de son : il date d’avant la version 1.4.</p>'}` : '<p class="aide">Le fichier de ce clip n’est plus dans le dossier des prises.</p>'}
    ${p ? section('c-vitesse', 'Vitesse', Vitesse.section(m), 'Glisse un point pour ralentir ou accélérer, et tire ses poignées blanches pour arrondir la courbe (Maj : une seule des deux). Double-clic pour ajouter un point, Suppr pour enlever celui qui est choisi.') : ''}
    ${p ? Pistes.section(p) : ''}
    ${seul ? `<div class="deux bas">${bt('poubelle', 'Retirer du film', 'retirer')}</div>` : `<div class="deux bas">${bt('planPrec', 'Avancer', 'deplacer', `data-sens="-1" title="Le passer avant le morceau d’avant" ${i === 0 ? 'disabled' : ''}`)}${bt('planSuiv', 'Reculer', 'deplacer', `data-sens="1" title="Le passer après le morceau suivant" ${i === FILM.morceaux.length - 1 ? 'disabled' : ''}`)}</div>`}</div>`;
};

const echapper = (t) => t.replace(/[&<>"]/g, (c) => `&#${c.charCodeAt(0)};`);

const RACCOURCIS = () => [
  ['En jeu', [['F12', 'Ouvrir ou fermer le menu'], ['F11', 'Aller droit aux véhicules'], ['← →', 'Changer d’onglet dans le menu (Tab dans les réglages)'], ['Page ↑ ↓', 'Dix lignes d’un coup'], ['R1 + ←', 'Ouvrir ou fermer le menu, à la manette'], ['L1 R1', 'Changer d’onglet, à la manette'], ['F8', 'Lancer ou arrêter la piste que tu ajoutes (R1 + → à la manette) ; maintenir : l’annuler ou la refaire'], ['F9', 'Performances de Tequila'], ['F10', 'Réglages de Tequila']]],
  ['Lecture', [['Espace', 'Lire ou mettre en pause'], ['← →', 'Reculer ou avancer d’une image'], ['Maj ← →', 'Une seconde'], ['F', 'Plein écran'], ['Début', 'Aller au début'], ['Fin', 'Aller à la fin']]],
  ['Montage', [['C', 'Couper ce qui est choisi, à la tête de lecture'], ['Suppr', 'Retirer ce qui est choisi'], ['M', 'Poser un repère'], ['B', 'Marque de rythme suivante (Maj B : précédente)'], ['N', 'Poser ou retirer une marque de rythme'], ['Ctrl Z', 'Annuler'], ['Ctrl Y', 'Rétablir'], ['Ctrl molette', 'Zoomer la table de montage'], ['Molette', 'Faire défiler'], ['Échap', 'Fermer ce qui est ouvert']]],
  ['Vue libre', [['V', 'Entrer, puis revenir au film'], [Cameras.touchesVol.slice(0, 4).join(' '), 'Se déplacer'], [Cameras.touchesVol.slice(4).join(' '), 'Descendre, monter'], ['Glisser', 'Regarder autour (clic droit depuis le film)'], ['Maj', 'Plus vite'], ['Molette', 'Régler la vitesse'], ['Ctrl molette', 'Changer le champ de vision'], ['P', 'Ajouter un point à ce qui est choisi']]],
  ['Placer dans l’image', [['G', 'Déplacer ce qui est choisi'], ['R', 'Le tourner'], ['T', 'Changer sa taille (VFX)'], ['X', 'Ses axes ou ceux du monde'], ['Ctrl', 'En tirant : par pas réguliers']]],
  ['Dans le film', [['S', 'Sélection : choisir en cliquant dans l’image'], ['Clic', 'Entourer dans l’image'], ['↑ ↓', 'Passer au voisin de la liste'], ['Échap', 'Ne plus entourer']]],
];
