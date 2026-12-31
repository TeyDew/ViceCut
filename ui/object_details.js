// La fiche de ce qui est choisi dans « Dans le film » : elle prend la place des infos du morceau, et change selon que c'est un personnage, un
// véhicule, une arme ou un objet. Ce qui bouge est écrit dix fois par seconde sans redessiner le panneau.
const Pieces = {
  table: null,   // pièce -> [emplacement, couleur ou nom]
  charger() {
    return (this.attente ??= fetch('parts.txt').then((r) => r.text()).then((t) => {
      const table = new Map(); let ou = '';
      for (const l of t.split('\n').slice(1)) if (l[0] === '#') ou = l.slice(1); else if (l) table.set(l.slice(0, 8), [ou, l.slice(9)]);
      this.table = table;
    }).catch(() => { this.attente = null; }));
  },
};
/** Les emplacements que l'on montre, dans cet ordre. Plusieurs pour un même nom : une seule ligne. */
const EMPLACEMENTS = Object.entries({
  Jantes: 'rims rims_front rims_rear', Pneus: 'tyres tyres_rear', 'Pneus renforcés': 'tyre_armour', Étriers: 'calipers calipers_front calipers_rear', Moteur: 'engine engine_boat', Transmission: 'transmission',
  Freins: 'brakes', Suspension: 'suspension suspension_front suspension_rear', Échappement: 'exhaust', 'Son du moteur': 'exhaust_audio', 'Pare-chocs avant': 'bumper_f', 'Pare-chocs arrière': 'bumper_r', 'Pare-buffle': 'bullbar_extras',
  Calandre: 'grill', Capot: 'bonnet', Coffre: 'boot', Toit: 'roof', 'Sur le toit': 'roof_attachments roof_extras', Becquet: 'spoiler roof_spoiler spoiler_tips', 'Lame avant': 'splitter skirt_splitter', Diffuseur: 'diffuser',
  'Bas de caisse': 'skirts', Ailes: 'wing_l wing_r', Rétroviseurs: 'wing_mirrors', Portières: 'doors doors_front doors_rear', Bavettes: 'mudflaps_f mudflaps_r', Schnorkel: 'snorkel snorkel_body', Phares: 'headlights lights_front', 'Feux du toit': 'lights_roof',
  Néons: 'neons lights_rims', 'Gyrophares': 'sirens_roof sirens_interior', Blindage: 'body_armour', Habitacle: 'interior interior_boot interior_extras', 'Arceau de sécurité': 'interior_rollcage', Sièges: 'seats seat_lf seat_rf', Volant: 'steering',
  Autoradio: 'radio', 'Haut-parleurs': 'speakers', Klaxon: 'horn', Réservoir: 'fuel_tank', Sigles: 'badges badges_sticker', Autocollants: 'sticker livery_roof', 'Plaque avant': 'plate_front', Guidon: 'bike_handlebars', Fourche: 'bike_forks',
  'Dossier passager': 'bike_sissybar', 'Pare-brise de moto': 'bike_windshield',
}).map(([nom, l]) => [nom, l.split(' ')]);
const DE_SERIE = new Set(['Pneus', 'Étriers']);  // toutes les voitures en ont : seulement avec les détails

/** Le nom courant d'une couleur, d'après son code. */
function nomCouleur(code) {
  const [r, v, b] = [0, 2, 4].map((i) => parseInt(code.slice(i, i + 2), 16) / 255), haut = Math.max(r, v, b), bas = Math.min(r, v, b), l = (haut + bas) / 2, d = haut - bas;
  const s = d ? d / (1 - Math.abs(2 * l - 1)) : 0;
  if (haut < 0.09) return 'noir';
  if (s < 0.11 || d < 0.05) return l > 0.86 ? 'blanc' : l > 0.68 ? 'gris clair' : l > 0.36 ? 'gris' : l > 0.12 ? 'gris foncé' : 'noir';
  const t = ((haut === r ? (v - b) / d + 6 : haut === v ? (b - r) / d + 2 : (r - v) / d + 4) % 6) * 60;
  if (t >= 15 && t < 50 && l > 0.6 && s < 0.6) return 'beige';
  if (t >= 12 && t < 48 && l < 0.4) return l < 0.17 ? 'brun foncé' : 'brun';
  const nom = t < 12 || t >= 346 ? 'rouge' : t < 40 ? 'orange' : t < 68 ? 'jaune' : t < 162 ? 'vert' : t < 196 ? 'turquoise' : t < 252 ? 'bleu' : t < 292 ? 'violet' : 'rose';
  return s < 0.22 ? `gris ${{ rouge: 'rosé', orange: 'doré', jaune: 'vert', vert: 'vert', turquoise: 'bleu', bleu: 'bleu', violet: 'violet', rose: 'rosé' }[nom]}` : nom + (l < 0.24 ? ' foncé' : l > 0.68 ? ' clair' : '');
}

const Fiche = {
  n: null, fixe: null, vif: null,
  recevoir(m) {
    const [n, quoi, reste] = m.split(' ');
    if (+n !== Scene.montre?.n) return;
    if (this.n !== +n) this.n = +n, this.fixe = this.vif = null;
    const c = reste.split(',');
    if (quoi === 's') {
      this.fixe = { modele: c[0], version: c[1], plaque: c[2].replace(/_/g, ' ').trim(), pieces: c[3] ? c[3].split('.') : [] };
      Pieces.charger().then(majFiche);
    } else { this.vif = c; this.ecrire(); }
  },
  montree() { const x = Scene.choisie(); return x && this.n === x.n ? this : { fixe: null, vif: null }; },

  // ---- ce qui bouge : chaque ligne a sa clé
  valeurs(x, c) {
    if (!c) return {};
    const n = c.map(Number), etat = n[0], v = {}, u = (a, k = 2) => a.toFixed(k).replace('.', ',').replace(/^-(0,0+)$/, '$1'), pc = (a) => `${Math.round(Math.min(1, Math.max(0, a)) * 100)} %`;
    v.etat = etat ? (etat === 2 ? 'Le jeu ne l’a pas remis dans la scène' : x.genre === 2 && !x.arme ? (n[8] ? 'Celui de la ville' : 'Une copie') : '') : 'Pas là à cet instant';
    if (!etat) return v;
    for (const [i, k] of ['x', 'y', 'z', 'rx', 'ry', 'rz'].entries()) v[k] = u(n[1 + i], i < 3 ? 2 : 1) + (i < 3 ? '' : '°');
    v.vitesse = `${Math.round(n[7])} km/h`;
    if (x.genre === 0 && c.length > 11) v.vie = n[10] ? 'Mort' : `${n[9]}${n[11] ? ', à terre' : ''}`;
    if (x.genre === 1 && c.length > 18) {
      const combien = (b) => { let k = 0; for (; b; b &= b - 1) k++; return k; };
      Object.assign(v, { carrosserie: pc(n[9]), moteur: pc(n[10]), reservoir: pc(n[11]), pneus: combien(n[12]) || 'aucun', vitres: this.vitres(n[21] ?? combien(n[13]), n[22] ?? -1), portes: combien(n[14]) || 'aucune', sirene: n[15] ? 'allumée' : 'éteinte', sale: pc(n[16]), boue: pc(n[17]), eau: pc(n[18]) });
    }
    return v;
  },
  /** Une prise d'avant la 1.33 (ouvertes : -1) ne distingue pas une vitre baissée d'une vitre brisée. */
  vitres(brisees, ouvertes) {
    const s = (n, t) => (n ? `${n} ${t}${n > 1 ? 's' : ''}` : '');
    if (ouvertes < 0) return brisees ? `${brisees} ouverte${brisees > 1 ? 's' : ''} ou brisée${brisees > 1 ? 's' : ''}` : 'entières';
    return [s(brisees, 'brisée'), s(ouvertes, 'ouverte')].filter(Boolean).join(', ') || 'entières';
  },
  ecrire() {
    const x = Scene.choisie(), el = $('#fiche');
    if (!x || !el) return;
    const v = this.valeurs(x, this.montree().vif);
    for (const d of el.querySelectorAll('[data-vif]')) { const t = String(v[d.dataset.vif] ?? ''); if (d.textContent !== t) d.textContent = t; }
    Feux.montrer(el, +(this.montree().vif?.[19] ?? -1), +(this.montree().vif?.[20] ?? -1));
    el.classList.toggle('absente', this.vif?.[0] === '0');
  },

  // ---- le panneau
  html(x) {
    const f = this.montree().fixe, liste = (l) => `<dl class="faits objet">${l.filter(Boolean).map(([n, v, plus = '']) => `<dt>${n}</dt><dd ${plus}>${v}</dd>`).join('')}</dl>`;
    const vif = (n, k) => [n, '', `data-vif="${k}"`], t = Scene.t(), dans = Scene.entree(x.dans), e = echapper, sec = (a) => `${a.toFixed(1).replace('.', ',')} s`;
    const lien = (o) => `<button class="lien" data-act="montrer" data-valeur="${o.n}">${e(o.nom)}</button>`;
    const triple = (nom, k, u) => `<div class="triple" role="group" aria-label="${nom}"><span>${nom}</span>${k.map((c, i) => `<label><i>${u[i]}</i><b data-vif="${c}"></b></label>`).join('')}</div>`;
    const genre = x.arme ? 'Arme' : x.joueur ? 'Ton personnage' : x.bete ? 'Animal' : ['Personnage', 'Véhicule', 'Objet'][x.genre];
    const occupants = x.genre === 1 ? (Scene.listes[Scene.clip()] || []).filter((o) => o.genre === 0 && o.dans === x.n && Scene.assis(o, t)) : [];
    const armes = x.genre === 0 ? (Scene.listes[Scene.clip()] || []).filter((o) => o.arme && o.dans === x.n && Scene.la(o, t)) : [];
    const conduit = occupants.find((o) => o.place === -1), autres = occupants.filter((o) => o !== conduit), place = x.dans >= 0 && dans && Scene.assis(x, t);
    const tete = liste(x.arme ? [dans && ['Tenue par', lien(dans)], ['Numéro de l’arme', x.arme.toUpperCase()]]
      : x.genre === 0 ? [place && x.place >= -1 && [x.place === -1 ? 'Conduit' : 'Passager de', lien(dans)], armes.length && ['Arme en main', armes.map(lien).join('<br>')], !x.bete && vif('Vie', 'vie'), vif('Vitesse', 'vitesse')]
        : x.genre === 1 ? [f?.plaque && ['Plaque', e(f.plaque)], vif('Vitesse', 'vitesse'), conduit && ['Au volant', lien(conduit)], autres.length && ['À bord', autres.map(lien).join('<br>')]]
          : [x.dans >= 0 && dans && ['Porté par', lien(dans)]]);
    return `${teteFiche({ signe: icone(x.arme || x.genre === 2 ? 'cube' : x.genre === 1 ? 'voiture' : x.bete ? 'patte' : 'personne', 18), titre: e(x.nom), dessous: `${genre}${x.type ? `, ${e(x.type)}` : x.genre === 2 && !x.arme && x.rayon ? `, ${e(x.rayon.toLowerCase())}` : ''}`, fermer: `data-act="montrer" data-valeur="${x.n}"` })}<div class="p-corps">
      <p class="aide etat" data-vif="etat"></p>${tete}
      ${Feux.pourNeuve(x)}${Feux.pour(x)}${Cameras.pour(x)}${Lumieres.pour(x)}${Vfx.pour(x)}${Pistes.pour(x)}
      ${x.genre === 1 ? this.voiture(x, f, liste, vif) : ''}
      ${section('o-place', 'Place dans le monde', triple('Position', ['x', 'y', 'z'], ['X', 'Y', 'Z']) + triple('Rotation', ['rx', 'ry', 'rz'], ['X', 'Y', 'Z']))}
      ${section('o-tech', 'Dans les fichiers du jeu', liste([x.brut && !/^[0-9a-f]{16}$/.test(x.brut) && ['Nom', e(x.brut)], ['Hash du modèle', (f?.modele || '').toUpperCase()], f && +`0x${f.version}` && ['Version', f.version.toUpperCase()], f?.pieces.length && ['Pièces', nombre(f.pieces.length)], ['Rayon', e(x.rayon || '')], ['Numéro dans le clip', x.n], ['Dans le clip', `${sec(x.de)} à ${sec(x.a)}`]]))}</div>`;
  },
  voiture(x, f, liste, vif) {
    const etat = section('o-etat', 'État', liste([vif('Carrosserie', 'carrosserie'), vif('Moteur', 'moteur'), vif('Réservoir', 'reservoir'), vif('Pneus crevés', 'pneus'), vif('Vitres', 'vitres'), vif('Portières arrachées', 'portes'), vif('Saleté', 'sale'), vif('Boue', 'boue'), vif('Eau', 'eau'), vif('Sirène', 'sirene')]));
    if (!f || !Pieces.table) return etat;
    const la = new Map();
    for (const p of f.pieces) { const q = Pieces.table.get(p); if (q) la.get(q[0])?.push([p, q[1]]) ?? la.set(q[0], [[p, q[1]]]); }
    const couleurs = [1, 2, 3, 4, 5].map((i) => [i, la.get(`paint${i}`)?.[0]?.[1]]).filter((c, k, l) => c[1] && !l.slice(0, k).some((o) => o[1] === c[1]));
    const teintes = couleurs.length ? `<ul class="teintes">${couleurs.map(([i, c]) => `<li><i style="background:#${c}"></i><span>${i === 1 ? 'Carrosserie' : `Peinture ${i}`}</span><b>${majuscule(nomCouleur(c))}</b><code>#${c.toUpperCase()}</code></li>`).join('')}</ul>` : '<p class="aide">Ce véhicule n’a pas de peinture : ses couleurs font partie du modèle.</p>';
    const lignes = EMPLACEMENTS.flatMap(([nom, ou]) => {
      const l = ou.flatMap((o) => la.get(o) || []);
      if (!l.length || DE_SERIE.has(nom)) return [];
      const noms = [...new Set(l.map(([p, n]) => (n ? n.replace(/ Rims?$/, '') : p.toUpperCase())))];
      return [[nom, noms.map((n) => echapper(n)).join('<br>')]];
    });
    return `${section('o-couleurs', 'Couleurs', teintes)}${etat}${section('o-pieces', 'Modifications', lignes.length ? liste(lignes) : '<p class="aide">Aucune : il est tel qu’il sort de l’usine.</p>', lignes.length ? 'Le jeu ne donne un nom qu’aux jantes. Pour le reste, c’est le numéro de la pièce.' : '')}`;
  },
};
