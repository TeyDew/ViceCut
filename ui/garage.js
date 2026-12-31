// Le menu en jeu : le clavier et la manette le mènent, la souris reste au jeu. La liste à gauche, la carte de ce qui est visé à côté.
// Les véhicules viennent de garage.json et leurs photos de ui/garage/ : le jeu lui-même les a prises (core/studio.h).
/** Ce qui se change, rangé comme chez le garagiste : { rayon : { nom : emplacements du jeu } }. */
const ATELIER = {
  Peinture: { 'Covering': '45080836', 'Couleur du covering': '6111a819', 'Deuxième couleur du covering': '0ee0d415', 'Troisième couleur du covering': 'af7c31ec' },  // et ZONES, avant
  Performances: { Moteur: 'engine engine_boat', Transmission: 'transmission', 'Turbo et compresseur': 'induction', 'Admission d’air': 'ba5dedee', Échappement: 'exhaust', Freins: 'brakes', Suspension: 'suspension', 'Gomme des pneus': 'tyres_performance', 'Son du moteur': '411ed897', 'Son de remplacement': 'exhaust_audio', 'Suspension avant': 'suspension_front', 'Suspension arrière': 'suspension_rear', Blindage: 'body_armour', Préparation: 'kits', 'Hauteur de caisse': '90c4ff07', 'Hauteur de l’arrière': '8a4a3454' },
  Carrosserie: { 'Kit carrosserie': 'body_kit bodywork_full', 'Pare-chocs avant': 'bumper_f', 'Ailettes avant': 'bumper_f_canards', 'Lame avant': 'splitter', 'Pare-chocs arrière': 'bumper_r', Diffuseur: 'diffuser', 'Lames de bas de caisse': 'skirt_splitter', 'Bas de caisse': 'skirts',
    Capot: 'bonnet', Calandre: 'grill', 'Pare-buffle': 'bullbar_extras', 'Aile gauche': 'wing_l', 'Aile droite': 'wing_r', 'Portières avant': 'doors_front doors', 'Portières arrière': 'doors_rear', Rétroviseurs: 'wing_mirrors', Coffre: 'boot', Aileron: 'spoiler', 'Petit aileron': 'boot_lip_spoiler roof_spoiler spoiler_tips',
    Toit: 'roof', 'Prises d’air du toit': 'roof_scoops', 'Sur le toit': 'roof_attachments roof_extras', 'Bavettes avant': 'mudflaps_f', 'Bavettes arrière': 'mudflaps_r', Schnorkel: 'snorkel snorkel_body', 'Coffre à outils gauche': 'toolbox_l', 'Coffre à outils droit': 'toolbox_r', Chargement: 'cargo', Sigles: 'badges', Châssis: 'chassis', Aérodynamique: 'aero', 'Sangle de remorquage': '2d2f5cab', 'Attaches de capot': '0796d948' },
  'Matières et carbone': { Carrosserie: '07fd5385', Capot: 'ad04b881', Portières: 'e68e11f7', Toit: '138dff3f', Coffre: '8de64860', 'Ailes avant': '6de8311a', 'Pare-chocs avant': '0c11ae5a', 'Pare-chocs arrière': '18ec47fb', 'Lame avant': '3125cf57', 'Lame arrière': '8ce406ca', Diffuseur: '40f88895', 'Bas de caisse': '52db7bf0', 'Lame de bas de caisse': '576a6977',
    Calandre: '24ca341c', Rétroviseurs: '0d18aab9', 'Poignées de porte': '35c7e31d', 'Entourage des vitres': '2d2757fb', Élargisseurs: 'ee7d5d51', 'Essuie-glaces': '77eb1976', Sigles: '341c88ca 228a800e', Échappement: 'a4148d12', Étriers: '1713bfaf', 'Boulons de roue': 'ffc32560',
    'Détails du pare-chocs avant': '3c1ec8ff', 'Détails du pare-chocs arrière': '95143768', 'Détails de la calandre': 'd24d2e65', 'Détails des rétroviseurs': '624e5db0' },
  'Jantes et pneus': { Jantes: 'rims wheels', 'Jantes avant': 'rims_front', 'Jantes arrière': 'rims_rear', 'Taille des jantes': 'wheel_rim_size wheel_size', 'Taille à l’avant': 'wheel_rim_size_front wheel_size_front', 'Taille à l’arrière': 'wheel_rim_size_rear wheel_size_rear', Largeur: 'wheel_width', 'Largeur à l’avant': 'wheel_width_front', 'Largeur à l’arrière': 'wheel_width_rear', Déport: 'wheel_rim_offset', Carrossage: 'wheel_camber', 'Carrossage avant': 'wheel_camber_front', 'Carrossage arrière': 'wheel_camber_rear',
    Pneus: 'tyres', 'Pneus arrière': 'tyres_rear', Sculptures: 'tyres_tread', 'Sculptures arrière': 'tyres_tread_rear', Flancs: 'tyres_wall', 'Flancs arrière': 'tyres_wall_rear', 'Pneus renforcés': 'tyre_armour', Étriers: 'calipers', 'Étriers avant': 'calipers_front', 'Étriers arrière': 'calipers_rear', 'Finition du rebord': 'f1010ae0', 'Finition des branches': '88084838' },
  Éclairage: { 'Couleur des phares': 'dba01671', 'Teinte des phares': 'light_tint_front', 'Teinte des feux arrière': 'light_tint_rear', Phares: 'headlights lights_front', 'Feux du toit': 'lights_roof', 'Néons du modèle': 'neons', 'Lumières des jantes': 'lights_rims', Gyrophares: 'sirens_roof', 'Gyrophares intérieurs': 'sirens_interior', 'Teinte des clignotants avant': 'd0fabda3', 'Teinte des clignotants arrière': 'd3e631b2' },
  Vitres: { 'Pare-brise': 'window_tint_f_windscreen', 'Vitres avant': 'window_tint_f_windows', 'Vitres arrière': 'window_tint_r_windows', Lunette: 'window_tint_r_windscreen', 'Toutes les vitres': 'window_tint', 'Forme des vitres': 'windows glass', 'Motif du pare-brise': '9128a436', 'Motif des vitres': '12e67559 90f3c780 9d8534a4' },
  'Livrées et autocollants': { Livrée: 'livery', 'Deuxième livrée': 'livery_layer_2', 'Livrée du toit': 'livery_roof', 'Livrée du pare-chocs avant': 'livery_bumper_f', 'Livrée du pare-chocs arrière': 'livery_bumper_r', Autocollants: 'sticker', 'Autocollant de marque': 'badges_sticker', 'Marquage des pneus': 'tyres_sidewall_sticker', 'Marquage des étriers': 'calipers_sticker', 'Marquage des jantes': 'livery_wheel_rims', 'Autocollant des phares': 'a8729566', 'Dessin de lunette': '24976c6b', 'Bandeau de pare-brise': '6ae72f96', 'Autocollant de lunette': '574ac2cd', 'Autocollant de pare-brise': 'ae6293fd', 'Autocollant des vitres de côté': 'b341236f', 'Autocollant de caisse': 'f665aa7a', 'Logos de portières': '080c1e2a', 'Autocollant de pare-chocs avant': '511b683b', 'Autocollant de pare-chocs arrière': '8d608ff1 e9e16d84', 'Autocollant de hayon': '166ca9ca', 'Autocollant d’aileron': '97b2584c', 'Autocollant des jantes': '12b3c14c' },
  Moto: { Guidon: 'bike_handlebars', Fourche: 'bike_forks', 'Pare-brise': 'bike_windshield', 'Garde-boue avant': 'bike_mudguard_f', 'Garde-boue arrière': 'bike_mudguard_r', 'Dossier passager': 'bike_sissybar', 'Carénage avant': 'bike_fairing_front', 'Carénage arrière': 'bike_fairing_rear', 'Équipement arrière': 'bike_rear_extras', Réservoir: 'fuel_tank', Couronne: 'sprocket' },
  Habitacle: { Habitacle: 'interior', Garnitures: 'main_trim', Sièges: 'seats', 'Siège conducteur': 'seat_lf', 'Siège passager': 'seat_rf', Volant: 'steering', Arceau: 'interior_rollcage', Équipement: 'interior_extras', 'Intérieur du coffre': 'interior_boot', Autoradio: 'radio', 'Haut-parleurs': 'speakers', Klaxon: 'horn', 'Couleur des sièges': 'a00e9bb6', 'Couleur du volant': '32a87bf6', 'Levier de vitesses': '752c1a7b', Pommeau: '3997fad5' },
  Plaque: { 'Fond de la plaque': 'plate_base', 'Plaque avant': 'plate_front', Plaques: 'plate_front_rear' },
  'Pièces à retirer': {},  // RETRAITS
  'État et usure': { Carrosserie: 'wear_bodywork wear', Moteur: 'wear_engine engine_wear', Échappement: 'wear_exhaust', Habitacle: 'wear_interior', Jantes: 'wear_wheels', Pneus: 'wear_tires', Saleté: 'dirt' },
};
/** Un mot pour dire ce qu'une variante a de rare. */
const RARE = { body_kit: 'kit carrosserie', bodywork_full: 'carrosserie complète', engine: 'moteur préparé', engine_boat: 'moteur préparé', induction: 'admission', transmission: 'transmission', exhaust: 'échappement', spoiler: 'aileron', bonnet: 'capot', splitter: 'lame avant', diffuser: 'diffuseur', bumper_f: 'pare-chocs avant', bumper_r: 'pare-chocs arrière', bumper_f_canards: 'ailettes',
  interior_rollcage: 'arceau', roof_attachments: 'équipement de toit', roof_scoops: 'prises d’air', roof: 'toit', cargo: 'chargement', lights_roof: 'feux de toit', skirt_splitter: 'bas de caisse', skirts: 'bas de caisse', wing_l: 'ailes', wing_r: 'ailes', rims: 'jantes', rims_front: 'jantes', rims_rear: 'jantes', wheels: 'jantes', tyres: 'pneus', snorkel: 'schnorkel', seats: 'sièges', interior: 'habitacle',
  livery: 'livrée', livery_layer_2: 'livrée', bike_handlebars: 'guidon', bike_forks: 'fourche', bike_windshield: 'pare-brise', bike_mudguard_f: 'garde-boue', bike_mudguard_r: 'garde-boue', bike_sissybar: 'dossier', fuel_tank: 'réservoir', suspension: 'suspension', brakes: 'freins', boot: 'coffre', grill: 'calandre', light_tint_front: 'phares teintés', light_tint_rear: 'feux teintés', wing_mirrors: 'rétroviseurs', doors_front: 'portières', bullbar_extras: 'pare-buffle' };
/** Les teintes des feux, nommées d'après leur photo dans le jeu ; elles se suivent dans cet ordre. */
const TEINTES = new Map([
  ['23ec9125', 'Clair'], ['60c13f50', 'Clair brillant'], ['808b0177', 'Fumé léger'], ['4c177b88', 'Fumé'], ['b576d0dd', 'Fumé foncé'], ['094b7189', 'Noir'], ['701cdf46', 'Rouge'], ['bc710f8a', 'Ambre'], ['87781935', 'Jaune'], ['cdd1ee8d', 'Vert'], ['1696f267', 'Turquoise'], ['7cbe8f76', 'Bleu'], ['f1a7326b', 'Violet'], ['8019a39f', 'Rose'],
  ['46439b70', 'Transparent'], ['24de9186', 'Fumé léger'], ['174ff8a9', 'Fumé'], ['758f0146', 'Fumé foncé'], ['ee04746f', 'Noir'], ['ef849027', 'Rouge'], ['6d956233', 'Rouge pâle'], ['3da95474', 'Ambre'], ['c92ebbd3', 'Jaune'], ['9ee476b4', 'Vert'], ['aced1616', 'Turquoise'], ['33003d0a', 'Bleu'], ['50bee929', 'Violet'], ['85d43c26', 'Rose'],
]);
/** Le son du moteur. Quelques variantes de la Sanchez, de la Manchez et de la Cliffhanger portent un 2 temps, chacune le sien ; les trois « Moteur » ne sont sur aucun véhicule. */
const SONS = new Map([['56776c55', '2 temps'], ['5175b4d1', '2 temps (Manchez)'], ['75533a05', '2 temps (Cliffhanger)'], ['bbbe389d', 'Blazer'], ['059d9d43', 'Willard'], ['a0246d96', 'Ganado 1'], ['03922dbc', 'Ganado 2'], ['07dce204', 'Moteur 1'], ['fe29ce9e', 'Moteur 2'], ['2b5aa90b', 'Moteur 3']]);
const DEUX_TEMPS = [...SONS.keys()].slice(0, 3);
const RANG_SON = new Map([...SONS.keys()].map((p, i) => [p, i]));
/** Les néons : trois pièces par couleur, une par emplacement. Teintes relevées dans le jeu, sur le sol sous la voiture. */
const NEONS = [
  ['Blanc', 'e8ecff', '6ca7e944', '2a18a730', '469fdd01'], ['Bleu', '2340ff', '175266e7', '43ab09b5', '7de955b9'], ['Cyan', '22d3dd', 'd680a1a0', 'c2ae7761', '0e175337'], ['Turquoise', '14c79a', '592e305f', 'febad218', 'c95f128b'],
  ['Vert', '22e022', 'e33799d5', 'd5457b3f', 'e811a2df'], ['Jaune citron', 'd9d92a', 'adf26b77', 'eab7c4e7', '677c080c'], ['Jaune', 'f2d024', 'a1b65bc9', 'ab153b59', '7da1fd65'], ['Orange', 'ffb01c', '81764a1e', 'c93e3450', '0e648f6f'],
  ['Rouge', 'ff2a20', '3ff528df', '4b582ef5', '7f011fa7'], ['Rose', 'd81fd0', '36ab438a', '785f13e4', '7ea2cfd7'], ['Violet', 'c63cff', '2ec0e71f', '3526364f', '924557af'],
];
const NEONS_OU = ['15ceb2aa', '52b492a1', 'd0a6f538'], NEONS_TOUT_FAITS = 'e709e2d2';  // arrière, avant, côtés ; et les quatre pièces qui posent les trois d'un coup
/** Ce qui donne son grand angle à une voiture de drift : la crémaillère. Elle ne change que le braquage (0,95 et 1,31 rad), ni roues, ni suspensions, ni pneus. */
const CREMAILLERE = '4c41a65e', ANGLES = new Map([['831d42b5', 'Grand angle, 54°'], ['ae9699a7', 'Très grand angle, 75°']]);
/** Ce qui s'enlève : le jeu a ses pièces vides, celles de ses épaves ; posées à la place de la vraie, elles ne laissent rien. Essayées une à une dans le jeu. */
const RETRAITS = [
  ['Capot', 'bonnet', { '69b40d18': 'Retiré' }], ['Coffre', 'boot', { f71dec9c: 'Retiré' }], ['Pare-chocs avant', 'bumper_f', { '946de78b': 'Retiré' }], ['Pare-chocs arrière', 'bumper_r', { a695e79f: 'Retiré' }],
  ['Portières avant', 'doors_front', { be3932fb: 'Retirées', '32ecdfd5': 'Sans la gauche', '935e1f04': 'Sans la droite' }], ['Portières arrière', 'doors_rear', { d36285c3: 'Retirées', '85579284': 'Sans la gauche', '99f311ed': 'Sans la droite' }],
  ['Aile avant gauche', 'wing_l', { '41a00147': 'Retirée' }], ['Aile avant droite', 'wing_r', { '7adfc6d3': 'Retirée' }], ['Rétroviseurs', 'wing_mirrors', { eab1ea41: 'Retirés', bcbd9f97: 'Sans le gauche', '92514aa7': 'Sans le droit' }],
  ['Vitres', 'windows', { f3877fd2: 'Toutes retirées', '965d723e': 'Sans pare-brise', '91532b00': 'Sans lunette', a6bd2710: 'Sans vitres de côté' }], ['Calandre', 'grill', { '8ce0d631': 'Retirée' }],
  ['Moteur', 'engine', { '28ba76e3': 'Retiré' }], ['Échappement', 'exhaust', { ce75d63b: 'Retiré' }], ['Siège passager', 'seat_rf', { f71e0035: 'Retiré' }], ['Banquette', 'seats', { '4b8fb0bf': 'Retirée' }], ['Roues', 'wheels', { '7aa9e314': 'Retirées' }],
];
const VIDES = new Map(RETRAITS.flatMap(([, ou, noms]) => Object.keys(noms).map((p) => [p, ou])));  // certaines manquent à la liste des pièces
const SANS_ROUTE = new Set([14, 15, 16, 23, 24, 25, 26]);  // rayons sans néons ni crémaillère : deux-roues, quads, bateaux, avions, remorques, trains
/** Les rayons où ne rien poser veut dire « rien », et non la pièce de série. */
const AJOUTS = new Set(['Peinture', 'Livrées et autocollants', 'État et usure']);
const SANS_ROUES = new Set([23, 24, 26]);  // bateaux, avions, trains : pas de jantes à peindre
const RANG_TEINTE = new Map([...TEINTES.keys()].map((p, i) => [p, i]));
const COULEURS = new Set([1, 2, 3, 4, 5].map((n) => `paint${n}_colour`));
/** Ce qui se peint : sa couleur, sa finition et la teinte de ses reflets, réunies sur une même page. */
const ZONES = [
  ['Couleur principale', 'paint1_colour', 'paint1_type', 'ace68306'], ['Couleur secondaire', 'paint2_colour', 'paint2_type', '7f520968'], ['Troisième couleur', 'paint3_colour', 'paint3_type', '05271c29'],
  ['Quatrième couleur', 'paint4_colour', 'paint4_type', '68dbe4f2'], ['Cinquième couleur', 'paint5_colour', 'paint5_type', '69d2023b'],
  ['Jantes', '8ac08784', 'b4e0aa5f'], ['Deuxième couleur des jantes', '5dea4cac', '815f9aad'], ['Rebord des jantes', '838441f1', 'db0d6047'],
].map(([nom, couleur, finition, reflets]) => ({ nom, couleur, finition, reflets }));
/** Les finitions, dans l'ordre de garage.json. Les noms du jeu quand il en a un ; les autres d'après leur photo, toutes sur la même voiture. */
const suite = (nom, n) => Array.from({ length: n }, (_, i) => (n > 1 ? `${nom} ${i + 1}` : nom));
const FINITIONS = ['Classique', 'Brillante', 'Satin', 'Mate', 'Métallisée', 'Métallisée premium', 'Métallisée fine', 'Métallisée légère', 'Métallisée satinée', 'Métallisée mate', 'Nacrée', 'Pailletée', 'Pailletée gros grains', 'Pailletée dense', 'Candy', 'Candy foncée', 'Arc-en-ciel',
  'Chrome', 'Or', 'Aluminium poli', 'Acier satiné', 'Acier brut', 'Aluminium brut', 'Chrome teinté', 'Chrome teinté foncé', ...suite('Métal teinté', 6), ...suite('Carbone', 4), ...suite('Carbone forgé', 2), 'Plastique noir',
  ...suite('Classique texturée', 5), ...suite('Satin texturé', 3), ...suite('Mate texturée', 3), ...suite('Caméléon lisse', 10), ...suite('Caméléon métallisé', 9), ...suite('Caméléon pailleté', 22)];
const REFLETS = new Set([4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16]);  // celles que la teinte des reflets change
/** D'où vient la couleur d'une pièce, ou de quoi elle est faite : le code de garage.json. */
const MATIERES = { a1: 'Couleur principale', a2: 'Couleur secondaire', a3: 'Troisième couleur', a4: 'Quatrième couleur', a5: 'Cinquième couleur', i1: 'Première couleur intérieure', i2: 'Deuxième couleur intérieure', i3: 'Troisième couleur intérieure', i4: 'Quatrième couleur intérieure', j1: 'Couleur des jantes',
  k: 'Carbone', g: 'Carbone forgé', n: 'Plastique noir', o1: 'Or', o2: 'Chrome teinté', o3: 'Acier brut', o4: 'Aluminium poli', o5: 'Aluminium brut', o6: 'Acier satiné' };
const RANG_MATIERE = 'aijkgno';
/** La couleur des ampoules des phares, du blanc aux couleurs. */
const AMPOULES = new Map([['f2ffd8', 'Blanc'], ['8cbbff', 'Bleu glacé'], ['ffcc99', 'Blanc chaud'], ['ffcf8c', 'Blanc chaud'], ['ffb959', 'Halogène'], ['ff9232', 'Halogène doré'], ['ff8b26', 'Halogène doré'], ['ffe600', 'Jaune'], ['ffaa00', 'Ambre'], ['ff6a00', 'Orange'], ['ff5900', 'Orange'], ['ff0101', 'Rouge'], ['ff05df', 'Rose'], ['8000ff', 'Violet'], ['0000ff', 'Bleu'], ['00ffff', 'Cyan'], ['00ff9c', 'Turquoise'], ['00ff00', 'Vert']]);
const RANG_AMPOULE = [...AMPOULES.keys()];
const NITRO = '587b20f4', NITRO_OU = 'cf237743';
/** Ce que « Tout au maximum » change : là où l'on sait ce qui est le mieux. */
const AU_MAXIMUM = ['engine', 'transmission', 'ba5dedee', 'induction', 'brakes'];
/** Les lettres d'une plaque ou d'un nom, dans l'ordre où la croix de la manette les fait défiler. */
const LETTRES = [' ', ...'ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'];
const ICONES_RAYON = { Peinture: 'peinture', Performances: 'compteur', Carrosserie: 'voiture', 'Matières et carbone': 'carbone', 'Jantes et pneus': 'jante', Éclairage: 'phare', Vitres: 'vitre', 'Livrées et autocollants': 'autocollant', Moto: 'guidon', Habitacle: 'siege', Plaque: 'plaque', 'Pièces à retirer': 'enlever', 'État et usure': 'eau' };
document.addEventListener('error', (e) => e.target.closest?.('.g-photo')?.classList.add('vide'), true);
const octets = (b) => Uint8Array.from(atob(b), (c) => c.charCodeAt(0)).buffer;
const maj = (t) => t.charAt(0).toUpperCase() + t.slice(1);

/** Les onglets du menu, comme ceux du mode photo : L1 et R1, ← et → ou Tab passent de l'un à l'autre, chacun garde sa page. */
const ONGLETS = [{ ic: 'film', page: () => Garage.racine() }, { ic: 'voiture', page: () => Garage.rayons() }, { ic: 'cle', page: () => Garage.atelier() }];
/** La touche qui valide, telle qu'elle est écrite sur ce que l'utilisateur a en main. */
const OK = () => (S.manette ? '✕' : 'Entrée');

const Garage = {
  CLAVIER: { ArrowUp: 'haut', ArrowDown: 'bas', ArrowLeft: 'gauche', ArrowRight: 'droite', Enter: 'ok', Backspace: 'retour', Escape: 'retour', PageUp: 'haut10', PageDown: 'bas10', Tab: 'apres' },
  d: null, onglet: 0, piles: [], pile: [], c: null, crees: 0, essai: null, message: '', change: 0, gardes: null,

  // ---------------------------------------------------------------- les données
  charger() {
    return (this.attente ??= Promise.all([fetch('garage.json').then((r) => r.json()), Pieces.charger()]).then(([d]) => {
      d.pieces = new Uint32Array(octets(d.pieces));
      let n = 0;
      d.slots = d.emplacements.map(([nom, , combien]) => { const s = { nom, de: n, a: n + combien }; n += combien; return s; });
      d.parNom = new Map(d.slots.map((s, i) => [s.nom, i]));
      d.place = new Map([...d.pieces].map((p, i) => [p, i]));
      d.zones = new Map(ZONES.flatMap((z) => ['couleur', 'finition', 'reflets'].filter((k) => z[k]).map((k) => [d.parNom.get(z[k]), z])));
      this.d = d;
      const modeles = new Map();
      for (const v of d.vehicules) {
        let m = modeles.get(v.k);
        if (!m) modeles.set(v.k, m = { k: v.k, marque: v.b, nom: v.n, an: v.a, rayon: v.r, s: v.s, vs: [], l: [] });
        m.vs.push(v);
        if (v.p.length) for (const [id, liste, rares] of v.p) m.l.push({ m, v, id, liste, rares });
        else m.l.push({ m, v, id: 'v' + v.v, liste: '', rares: [] });
      }
      d.modeles = [...modeles.values()];
      // Un kit, un moteur ou une boîte que moins de la moitié des variantes d'un modèle portent : préparée, même s'il y en a plusieurs pareilles.
      const cherches = ['body_kit', 'bodywork_full', 'engine', 'transmission'].map((n) => d.parNom.get(n)).filter((s) => s !== undefined);
      for (const m of d.modeles) for (const s of cherches) {
        const { de, a } = d.slots[s], ont = m.l.map((x) => (x.lu ??= x.liste ? new Uint16Array(octets(x.liste)) : []).find((i) => i >= de && i < a)), combien = {};
        for (const i of ont) combien[i] = (combien[i] || 0) + 1;
        ont.forEach((i, k) => { const x = m.l[k]; if (i !== undefined && combien[i] < m.l.length / 2 && !x.rares.includes(s)) x.rares.push(s); });
      }
      for (const m of d.modeles) for (const x of m.l) delete x.lu;
      for (const m of d.modeles) m.l.sort((a, b) => a.rares.length - b.rares.length), m.sp = m.l.filter((x) => this.speciale(x));
      d.pret = true;
    }).catch((e) => { this.attente = this.d = null; annoncer('La liste des véhicules ne se charge pas : ' + e.message); }));
  },
  deuxTemps(x) { return (x.temps ??= DEUX_TEMPS.some((p) => this.pieces(x).includes(p))); },
  speciale(x) { return this.deuxTemps(x) || x.rares.filter((r) => !/^livery/.test(this.nomSlot(r, true))).length >= 3 || x.rares.some((r) => /^(body_kit|engine|bodywork_full)$/.test(this.nomSlot(r, true))); },
  nomSlot(i) { return this.d.slots[i]?.nom ?? ''; },
  /** Les pièces d'une variante, telles que le jeu les attend. */
  pieces(x) { return x.liste ? [...new Uint16Array(octets(x.liste))].map((i) => this.d.pieces[i].toString(16).padStart(8, '0')) : []; },
  slotDe(hex) {
    const i = this.d.place.get(parseInt(hex, 16));
    if (i === undefined) return this.d.parNom.get(VIDES.get(hex)) ?? -1;
    let a = 0, b = this.d.slots.length - 1;
    while (a < b) { const m = (a + b + 1) >> 1; if (this.d.slots[m].de <= i) a = m; else b = m - 1; }
    return a;
  },
  /** La couleur d'une pièce, quand elle n'est qu'une couleur. */
  hex(p) { const t = Pieces.table?.get(p); return (/^paint\d$/.test(t?.[0]) && t[1]) || this.d.couleurs?.[p] || ''; },
  couleur(x) { for (const p of this.pieces(x)) { const t = Pieces.table?.get(p); if (t && t[0] === 'paint1') return t[1]; } return ''; },
  /** « Orange, kit carrosserie, aileron » : ce qui distingue une variante des autres. */
  decrire(x) {
    if (x.dit) return x.dit;
    const c = this.couleur(x), mots = [...new Set([this.deuxTemps(x) && 'moteur 2 temps', ...x.rares.map((r) => RARE[this.nomSlot(r)])].filter(Boolean))];
    x.mots = mots;
    x.teinte = c;
    const large = this.pieces(x).includes('6840fec1');  // la Comet de 1988 des courses de rue
    x.dit = maj([c && nomCouleur(c), large && 'wide body RWD', ...mots.filter((m) => m !== 'livrée' && !(large && m === 'kit carrosserie')).slice(0, 2), mots.includes('livrée') && 'livrée'].filter(Boolean).join(', ') || 'de série');
    return x.dit;
  },
  /** Ce que chaque emplacement de cette version accepte : emplacement -> pièces. */
  options(v) {
    if (v.opt) return v.opt;
    const o = new Map(), mettre = (i) => { const s = this.slotDe(this.d.pieces[i].toString(16)); (o.get(s) || o.set(s, new Set()).get(s)).add(i); };
    for (const g of v.g) for (const i of (this.d.lus ??= {})[g] ??= new Uint16Array(octets(this.d.groupes[g]))) mettre(i);
    for (const i of new Uint16Array(octets(v.o))) mettre(i);
    if (this.d.sons?.rayons.includes(v.r)) for (const p of this.d.sons.pieces) mettre(this.d.place.get(parseInt(p, 16)));
    for (const n of this.d.partout || []) { const k = this.d.parNom.get(n); if (k !== undefined && !o.has(k)) { const s = this.d.slots[k]; o.set(k, new Set(Array.from({ length: s.a - s.de }, (_, j) => s.de + j))); } }
    // Ce que les variantes de cette version portent est forcément permis, et un emplacement que l'une d'elles laisse vide peut l'être.
    const vus = new Map();
    for (const [, liste] of v.p) for (const i of new Uint16Array(octets(liste))) { mettre(i); const s = this.slotDe(this.d.pieces[i].toString(16)); vus.set(s, (vus.get(s) || 0) + 1); }
    v.obligatoire = new Set([...vus].filter(([, n]) => n >= v.p.length && v.p.length > 1).map(([s]) => s));
    return (v.opt = new Map([...o].map(([s, l]) => [s, [...l].sort((a, b) => a - b).map((i) => this.d.pieces[i].toString(16).padStart(8, '0'))])));
  },

  // ---------------------------------------------------------------- les pages
  /** DIRECT : tout de suite dans les véhicules, là où on les avait laissés. */
  ouvrir(direct) {
    this.venu = false;
    this.poser(direct ? 1 : 0, !direct);
    this.charger().then(() => S.menu && this.dessiner());
    if (!this.gardes) this.demanderGardes();
  },
  poser(n, neuve) {
    this.onglet = n; this.message = '';
    if (neuve || !this.piles[n]) this.piles[n] = [{ i: 0, ...ONGLETS[n].page() }];
    this.pile = this.piles[n];
  },
  /** L'onglet voisin. Une pièce à l'essai est d'abord rendue. */
  changer(d) {
    while (this.page().quitter) { this.page().quitter(); this.pile.pop(); }
    const n = (this.onglet + d + ONGLETS.length) % ONGLETS.length;
    this.poser(n, n === 2); this.sens = d; this.suivant = this.venu = false;
    if (n === 2) { this.cherche = true; this.dire('cible'); }
    this.dessiner(); this.viser(this.page().i);
  },
  page() { return this.pile[this.pile.length - 1]; },
  aller(p) { this.pile.push({ i: 0, ...p }); this.sens = 1; this.dessiner(); this.viser(p.i || 0); },
  retour() {
    const p = this.page();
    p.quitter?.();
    if (this.pile.length < 2 && this.venu) { this.venu = false; this.poser(1); this.sens = -1; this.dessiner(); return this.viser(this.page().i); }
    if (this.pile.length < 2) return ACTIONS.fermerMenu();
    this.pile.pop(); this.sens = -1; this.dessiner(); this.viser(this.page().i);
  },
  racine() {
    return { i: S.tournage ? 0 : 1, titre: 'ViceCut', lignes: () => LIGNES().map((l) => ({ ...l, note: l.act === 'recharger' ? (l.neuf ? 'Nouvelle version' : etat.version) : null, faire: () => ACTIONS[l.act]() })).concat(S.tournage ? [] : { nom: 'Langue', dit: 'La langue de ViceCut.', note: LANGUES.find(([c]) => c === Langue.code)[1], suite: true, faire: () => this.aller(this.langues()) }) };
  },
  langues() {
    return { titre: 'Langue', dit: 'La langue de ViceCut.', i: LANGUES.findIndex(([c]) => c === Langue.code), lignes: () => LANGUES.map(([c, nom]) => ({ nom, pose: c === Langue.code, faire: () => { ACTIONS.langue(c); this.dessiner(); } })) };
  },
  rayons() {
    return { titre: 'Véhicules', dit: 'Choisis un modèle : il apparaît devant toi.', lignes: () => {
      if (!this.d?.pret) return [{ nom: 'Chargement…' }];
      const l = this.d.rayons.map((nom, r) => ({ nom, l: this.d.modeles.filter((m) => m.rayon === r) })).filter((x) => x.l.length);
      const sp = this.d.modeles.filter((m) => m.sp.length), ligne = (nom, l, sp) => ({ nom, note: String(l.length), suite: true, carte: () => this.carteRayon(nom, l, sp), faire: () => this.aller(this.modeles(nom, l, sp)) });
      return [{ nom: 'Mes véhicules', ic: 'sauver', note: this.gardes?.length ? String(this.gardes.length) : null, suite: true, dit: 'Ceux que tu as enregistrés, avec toutes leurs pièces et leur plaque.', faire: () => this.aller(this.garage()) },
        { ...ligne('Spéciales', sp, true), dit: 'Préparées pour les courses, les missions ou leurs propriétaires : on ne peut ni les acheter ni les commander.' }, ...l.map((x) => ligne(x.nom, x.l)),
        ...(this.crees ? [{ nom: 'Retirer ceux que j’ai créés', dit: 'Enlève de la rue tous ceux que tu as fait apparaître.', faire: () => { this.dire('vider'); this.crees = 0; this.dessiner(); annoncer('Véhicules retirés.'); } }] : [])];
    } };
  },
  modeles(titre, l, sp) {
    return { titre, lignes: () => l.map((m) => { const v = sp ? m.sp : m.l; return { nom: m.nom, avant: m.marque, note: m.an || '', suite: v.length > 1, dit: v.length > 1 ? `Choisis parmi ses ${v.length} variantes.` : `${OK()} pour le faire apparaître devant toi.`, carte: () => this.carte(v[0], v.length), faire: () => (v.length > 1 ? this.aller(this.variantes(m, v)) : this.creer(v[0])) }; }) };
  },
  variantes(m, l) {
    return { titre: m.nom, lignes: () => l.map((x) => ({ nom: this.decrire(x), dit: `${this.decrire(x)}. ${OK()} pour le faire apparaître.`, pastille: x.teinte, etoile: this.speciale(x), carte: () => this.carte(x), faire: () => this.creer(x) })) };
  },
  creer(x) {
    const t = performance.now();
    if (t - (this.dernier || 0) < 700) return;  // la touche tenue n'en pose pas dix
    this.dernier = t; this.suivant = true;
    this.dire(`creer ${x.v.m} ${x.v.v} ${x.liste ? 'x' : 'f'} ${this.pieces(x).join(' ')}`);
    this.attendre(`${x.m.nom} arrive…`);
  },

  // ---------------------------------------------------------------- mes véhicules
  /** Ils sont dans vehicules.json, dans le dossier du mod ; hors du jeu, dans la page. */
  demanderGardes() { if (hote.reel) hote.envoyer({ t: 'vehicules' }); else this.lireGardes(localStorage.getItem('vehicules-essai') || '{}'); },
  lireGardes(texte) {
    let l; try { l = JSON.parse(texte).vehicules; } catch {}
    this.gardes = Array.isArray(l) ? l.filter((g) => g && g.m && g.v && Array.isArray(g.p)).map((g) => ({ ...g, n: String(g.n || 'Véhicule').replace(/[<>&"]/g, '') })) : [];
    if (S.menu && !S.editeur) this.dessiner();
  },
  ecrireGardes() {
    const texte = JSON.stringify({ vehicules: this.gardes });
    if (hote.reel) hote.envoyer({ t: 'vehiculesGarder', texte }); else localStorage.setItem('vehicules-essai', texte);
  },
  gardesEcrits(m) { if (!m.ok) annoncer('Ton véhicule n’a pas pu être écrit sur le disque.'); },
  /** Les pièces du véhicule telles que le menu les a laissées : ce que le jeu a dit, et les derniers changements. */
  siennesMaintenant() { const { pieces, sur } = this.c; return [...new Set([...pieces.filter((p) => { const s = this.slotDe(p); return s < 0 || sur.get(s) === p; }), ...sur.values()])]; },
  enregistrer(place) {
    if (!this.gardes) return annoncer('Tes véhicules enregistrés ne sont pas encore lus : réessaie dans un instant.');
    const { modele, version, m, plaque } = this.c, pris = new Set(this.gardes.map((g) => g.n)), de = m?.nom || 'Véhicule';
    let nom = de; for (let n = 2; pris.has(nom); n++) nom = `${de} (${n})`;
    const neuf = { n: place?.n ?? nom, m: modele, v: version, p: this.siennesMaintenant(), q: plaque || '', d: Date.now() };
    if (place) this.gardes.splice(this.gardes.indexOf(place), 1, neuf); else this.gardes.unshift(neuf);
    this.ecrireGardes(); annoncer(`${neuf.n} est enregistré dans Mes véhicules.`, 'bien');
    return neuf;
  },
  /** Un véhicule enregistré, vu comme une variante : sa carte montre la photo de celle qui lui ressemble le plus. */
  variante(g) {
    const m = this.d.modeles.find((m) => m.vs.some((v) => v.m === g.m)), teinte = g.p.map((p) => (Pieces.table.get(p)?.[0] === 'paint1' ? this.hex(p) : '')).find(Boolean) || '';
    if (!m) return null;
    const l = m.l.filter((x) => x.v.v === g.v), x = l.find((x) => this.couleur(x) === teinte) || l[0] || m.l[0];
    return { ...x, teinte, mots: [], rares: [], dit: '' };
  },
  garage() {
    return { titre: 'Mes véhicules', lignes: () => {
      if (!this.d?.pret || !this.gardes) return [{ nom: 'Chargement…' }];
      if (!this.gardes.length) return [{ nom: 'Aucun pour l’instant', dit: 'Dans Personnaliser, choisis « Enregistrer ce véhicule » : il apparaîtra ici.' }];
      return this.gardes.map((g) => { const x = this.variante(g); return { nom: g.n, libre: true, pastille: x?.teinte, note: x && x.m.nom !== g.n ? x.m.nom : null, suite: true, dit: `${OK()} pour le faire apparaître, le renommer ou le supprimer.`, carte: x ? () => this.carte(x) : null, faire: () => this.aller(this.garde(g)) }; });
    } };
  },
  garde(g) {
    const carte = () => { const x = this.variante(g); return x ? this.carte(x) : ''; }, la = () => this.gardes.indexOf(g);
    return { titre: g.n, libre: true, lignes: () => [
      { nom: 'Faire apparaître', ic: 'voiture', dit: 'Il arrive devant toi, tel que tu l’as enregistré.', carte, faire: () => {
        const t = performance.now(); if (t - (this.dernier || 0) < 700) return;
        this.dernier = t; this.suivant = true;
        this.dire(`creer ${g.m} ${g.v} x ${g.p.join(' ')}${g.q ? ` p=${g.q.replace(/ /g, '_')}` : ''}`); this.attendre(`${g.n} arrive…`);
      } },
      ...(this.c?.modele === g.m ? [{ nom: 'Remplacer par l’actuel', ic: 'recharger', dit: 'Enregistre à sa place la tenue du véhicule que tu personnalises.', carte, faire: () => { const n = this.enregistrer(g); if (n) { this.pile.pop(); this.aller(this.garde(n)); } } }] : []),
      { nom: 'Renommer', ic: 'crayon', carte, faire: () => this.aller(this.ecrire({ titre: 'Renommer', texte: g.n.toUpperCase(), max: 16, faire: (t) => { if (t) { g.n = t[0] + t.slice(1).toLowerCase(); this.ecrireGardes(); } this.pile.at(-1).titre = g.n; } })) },
      { nom: 'Supprimer', ic: 'poubelle', dit: 'Il quitte cette liste ; celui qui est dans la rue y reste.', carte, faire: () => this.aller({ titre: 'Supprimer ?', i: 0, lignes: () => [{ nom: 'Non, le garder', faire: () => this.retour() }, { nom: 'Oui, le supprimer', faire: () => { if (la() >= 0) this.gardes.splice(la(), 1); this.ecrireGardes(); this.pile.pop(); this.retour(); annoncer('Véhicule supprimé de la liste.', 'bien'); } }] }) },
    ] };
  },

  // ---------------------------------------------------------------- écrire un texte
  /** Une plaque, un nom : au clavier, ou lettre par lettre à la croix de la manette. */
  ecrire({ titre, texte = '', max, faire }) {
    const t = [...texte].filter((c) => LETTRES.includes(c)).slice(0, max);
    this.dire('saisie 1');
    return { titre, atelier: titre !== 'Renommer', saisie: { t, i: Math.min(t.length, max - 1), max, faire }, quitter: () => this.dire('saisie 0'), lignes: () => [],
      dit: () => (S.manette ? '▲ ▼ changent la lettre, ◄ ► déplacent, L1 efface, ✕ pour garder.' : 'Écris au clavier. Entrée pour garder, Échap pour annuler.') };
  },
  champ(x) { return `<div class="g-saisie" style="--n: ${x.max}">${Array.from({ length: x.max }, (_, i) => `<span class="${i === x.i ? 'la' : ''}">${x.t[i] ?? ''}</span>`).join('')}</div>`; },
  frappe(k) {
    const x = this.page().saisie, { t, max } = x;
    if (k.startsWith('car.')) { const c = k[4] === '_' ? ' ' : k[4]; if (!LETTRES.includes(c)) return; if (t.length < max) t.splice(x.i, 0, c); else t[x.i] = c; x.i = Math.min(x.i + 1, max - 1); }
    else if (k === 'efface' || k === 'avant') { if (x.i === max - 1 && t.length === max) t.pop(); else if (x.i > 0) t.splice(--x.i, 1); }
    else if (k === 'gauche') x.i = Math.max(0, x.i - 1);
    else if (k === 'droite') { if (x.i === t.length && x.i < max - 1) t.push(' '); x.i = Math.min(x.i + 1, max - 1); }
    else if (k === 'haut' || k === 'bas') { const n = LETTRES.length; t[x.i] = LETTRES[(LETTRES.indexOf(t[x.i] ?? ' ') + (k === 'haut' ? n - 1 : 1)) % n]; }
    else if (k === 'ok') { if (this.repete) return; const texte = t.join('').trim(); this.retour(); x.faire(texte); return this.dessiner(); }
    else if (k === 'retour') return this.repete ? undefined : this.retour();
    else return;
    this.dessiner();
  },
  attendre(t) { this.message = t || ''; this.expliquer(); },

  // ---------------------------------------------------------------- l'atelier
  demander() { this.suivant = true; this.dire('cible'); },
  recevoir(m) {
    const [quoi, ...r] = m.split(' ');
    this.attendre('');
    if (quoi === 'x') return annoncer(r.join(' '));
    if (quoi === 'refus') return this.refuser(r);
    if (quoi === 'cree') { if (r[0] === '1') this.crees++; else { this.suivant = false; annoncer(r[0] === 'place' ? 'Pas assez de place ici : avance un peu.' : r[0] === 'plein' ? 'Le jeu a déjà trop de monde à gérer : réessaie dans un moment.' : 'Le jeu n’a pas voulu de ce véhicule ici.'); } return; }
    if (quoi !== 'cible') return;
    this.cherche = false;
    if (r[0] !== '1') { this.c = null; if (this.suivant) annoncer('Aucun véhicule à moins de dix mètres.'); if (this.pile.some((p) => p.atelier)) { this.fermerAtelier(); this.dessiner(); } this.suivant = false; return; }
    this.charger().then(() => {
      const [, modele, version, mien, dedans, ...tout] = r, pieces = tout.filter((p) => p[1] !== '='), dit = (k) => tout.find((p) => p.startsWith(k))?.slice(2);
      if (dit('n=') !== undefined && +dit('n=') !== this.change && !this.suivant) return;  // partie avant le dernier changement : la suivante dira vrai
      const plaque = dit('p=')?.replace(/_/g, ' ');
      const vs = this.d.vehicules.filter((v) => v.m === modele), v = vs.find((x) => x.v === version) || vs[0];
      const meme = this.c && this.c.modele === modele && this.c.version === version && !this.suivant;
      this.c = { modele, version, mien: mien === '1', dedans: dedans === '1', pieces, v, m: v && this.d.modeles.find((m) => m.k === v.k), plaque, choisis: meme ? this.c.choisis : new Set(), depart: meme ? this.c.depart : pieces, plaqueDepart: meme ? this.c.plaqueDepart : plaque };
      this.ranger();
      if (this.suivant) { this.suivant = false; this.venu ||= this.onglet === 1; this.poser(2, true); this.sens = 1; this.dessiner(); this.viser(0); }  // il n'y a qu'un « Personnaliser » : son onglet. Retour ramène aux véhicules
      else if (S.menu) this.dessiner();
    });
  },
  /** Quitte les pages de l'atelier ; dans son onglet, la première reste. */
  fermerAtelier() { while (this.page().atelier && this.pile.length > 1) { if (this.page().saisie) this.dire('saisie 0'); this.pile.pop(); } },
  ranger() { this.c.sur = new Map(); for (const p of this.c.pieces) { const s = this.slotDe(p); if (s >= 0) this.c.sur.set(s, p); } },
  /** Les emplacements d'un rayon de l'atelier qui laissent un choix sur ce véhicule. */
  choix(rayon) {
    const o = this.options(this.c.v), l = SANS_ROUTE.has(this.c.v.r) && rayon !== 'Plaque' ? [] : this.propres(rayon, o);
    for (const [nom, ou] of Object.entries(ATELIER[rayon])) for (const n of ou.split(' ')) this.poste(o, l, nom, this.d.parNom.get(n));
    if (rayon === 'Habitacle') { const g = []; for (const n of this.d.interieur || []) this.poste(o, g, '', this.d.parNom.get(n)); g.forEach((x, i) => l.push({ ...x, nom: `Garniture ${i + 1}` })); }
    if (!AJOUTS.has(rayon)) for (const x of l) x.serie = !x.neon && !x.noms;
    const vus = {};
    for (const x of l) if ((vus[x.nom] = (vus[x.nom] || 0) + 1) > 1) x.nom += ` (${vus[x.nom]})`;
    return l;
  },
  /** Ce que le jeu ne propose pas tel quel : les néons par couleur, ensemble ou un par un, et la crémaillère de drift. */
  propres(rayon, o) {
    if (rayon === 'Éclairage') return [['Néons', [0, 1, 2]], ['Néons avant', [1]], ['Néons des côtés', [2]], ['Néons arrière', [0]]].map(([nom, neon]) => ({ nom, neon, l: ['', ...NEONS.keys()].map(String), dit: 'Ils s’allument avec les phares.' }));
    if (rayon === 'Performances') return [
      { nom: 'Tout au maximum', ligne: () => ({ ic: 'etincelle', pose: !this.manque(o).length, dit: 'Le moteur, la boîte, l’admission, le turbo et les freins les plus forts que ce véhicule accepte.', faire: () => this.maximum() }) },
      { nom: 'Nitro', s: this.d.parNom.get(NITRO_OU), noms: new Map([[NITRO, 'Installée']]), sans: 'Aucune', l: ['', NITRO], dit: 'En conduisant, elle se déclenche avec la touche de capacité du véhicule.' },
      { nom: 'Configuration drift', s: this.d.parNom.get(CREMAILLERE), noms: ANGLES, sans: 'Aucune', l: ['', ...ANGLES.keys()], dit: 'Les roues avant braquent bien plus. Jantes, suspensions et pneus ne changent pas.' }];
    if (rayon === 'Plaque' && this.c.plaque !== undefined) return [{ nom: 'Texte de la plaque', ligne: () => ({ ic: 'crayon', note: this.c.plaque.trim() || 'Vide', brut: !!this.c.plaque.trim(), dit: 'Écris ce que tu veux, huit caractères au plus.', suite: true, faire: () => this.aller(this.ecrire({ titre: 'Plaque', texte: this.c.plaque.trim(), max: 8, faire: (t) => this.ecrirePlaque(t) })) }) }];
    if (rayon === 'Pièces à retirer') return RETRAITS.map(([nom, n, noms]) => ({ nom, s: this.d.parNom.get(n), noms: new Map(Object.entries(noms)), sans: 'En place', l: ['', ...Object.keys(noms)], dit: 'Selon le modèle, certaines ne se détachent pas.' }));
    return [];
  },
  ecrirePlaque(t) { this.dire('plaque ' + (t.replace(/ /g, '_') || '_')); this.c.plaque = t; this.garderPieces(); },
  /** Ce qu'une pièce vaut, là où cela se sait : puissance du moteur, rapport de la boîte, souffle du turbo. */
  force(p) { const d = this.d; return d.niveaux?.[p] || d.souffle?.[p] || d.bonus?.[p] || 0; },
  /** Les emplacements qui ne sont pas encore au mieux, et la pièce qu'il y faut. */
  manque(o) {
    return AU_MAXIMUM.flatMap((nom) => {
      const s = this.d.parNom.get(nom), l = (o.get(s) || []).filter((p) => this.permise(p)), haut = Math.max(0, ...l.map((p) => this.force(p))), la = this.c.sur.get(s);
      if (!haut || this.force(la) >= haut) return [];
      const bons = l.filter((p) => this.force(p) === haut), portees = new Set(this.c.v.p.flatMap(([, liste]) => this.pieces({ liste })));
      return [[s, bons.find((p) => portees.has(p)) || bons[0]]];
    });
  },
  maximum(silence) {
    const l = this.manque(this.options(this.c.v));
    if (l.length) { this.dire('pieces ' + l.map(([, p]) => '+' + p).join(' ')); for (const [s, p] of l) this.c.sur.set(s, p); this.change++; this.enHaut = l.map(([, p]) => p); this.garderPieces(); }
    if (!silence) annoncer('Tout est au maximum.', 'bien');
    this.dessiner();
  },
  permise(p) { return !this.refus?.has(this.c.version + p); },
  /** Le jeu n'a pas voulu de ces pièces sur ce véhicule : elles quittent les listes, et l'essai passe tout seul à la suivante. */
  refuser(ids) {
    if (!this.c) return;
    for (const p of ids) { (this.refus ??= new Set()).add(this.c.version + p); this.c.v.opt?.forEach((l, s) => { const i = l.indexOf(p); if (i >= 0) l.splice(i, 1); }); }
    this.nuances = {};
    const e = this.essayee;
    if (e && ids.includes(e.p) && this.c.sur.get(e.x.s) === e.p) {
      if (e.la) this.c.sur.set(e.x.s, e.la); else this.c.sur.delete(e.x.s);
      const i = e.x.l.indexOf(e.p), n = e.x.l.length; let suivante;
      for (let k = 1; k < n && suivante === undefined; k++) { const q = e.x.l[(i + e.sens * k + n * k) % n]; if (this.permise(q)) suivante = q; }
      e.x.l = e.x.l.filter((q) => !q || this.permise(q));
      const page = this.page(); if (page.x === e.x) page.i = Math.max(0, e.x.l.indexOf(suivante));
      if (suivante !== undefined && suivante !== e.la) this.mettre(e.x, suivante);
      this.garderPieces();
    } else for (const p of ids) { const s = this.slotDe(p); if (this.c.sur.get(s) === p) this.c.sur.delete(s); }
    if (this.enHaut?.some((p) => ids.includes(p)) && this.manque(this.options(this.c.v)).length) return this.maximum(true);
    if (S.menu) this.dessiner();
  },
  /** Ce qui est posé là, tel que la ligne le nomme. Des néons de plusieurs couleurs n'ont pas de nom à eux. */
  pose(x) {
    if (x.reflets) { const p = this.c.sur.get(x.s) || ''; return !p || p === this.assortis(this.d.zones.get(x.s)) ? '' : p; }
    if (!x.neon) return this.c.sur.get(x.s) || '';
    const v = x.neon.map((k) => { const p = this.c.sur.get(this.d.parNom.get(NEONS_OU[k])); return p ? NEONS.findIndex((n) => n[2 + k] === p) : ''; });
    return v.every((i) => i === v[0]) ? String(v[0]) : 'mixte';
  },
  poste(o, l, nom, s) {
    let p = o.get(s);
    if (!p) return;
    if (this.refus) p = p.filter((q) => this.permise(q));
    const libre = !this.c.v.obligatoire.has(s), d = this.d, n = this.nomSlot(s);
    const connues = COULEURS.has(n) ? p : p.length > 20 ? p.filter((q) => this.hex(q)) : [];
    if (connues.length > 20 && connues.length > p.length / 2) {  // un nuancier ; une peinture a toujours une couleur
      const t = (this.nuances ??= {})[s] ??= this.nuancier(connues), la = this.c.sur.get(s);
      return void l.push({ nom, s, couleurs: true, l: [...(libre && !COULEURS.has(n) ? [''] : []), ...t, ...(la && !t.includes(la) ? [la] : [])] });
    }
    const rangs = n.startsWith('light_tint') || SONS.has(p[0]) || d.ampoules?.[p[0]], cle = n.startsWith('light_tint') ? (q) => RANG_TEINTE.get(q) ?? 99 : SONS.has(p[0]) ? (q) => RANG_SON.get(q) : d.ampoules?.[p[0]] ? (q) => RANG_AMPOULE.indexOf(d.ampoules[q])
      : (q) => d.finitions?.[q] ?? (this.force(q) || (d.matieres?.[q] ? RANG_MATIERE.indexOf(d.matieres[q][0]) * 10 + (+d.matieres[q][1] || 0) : 0));
    const inconnu = (q) => (rangs || cle(q) || d.finitions?.[q] === 0 || d.matieres?.[q] ? 0 : 1);  // ce qui a un nom d'abord
    p = [...p].sort((a, b) => inconnu(a) - inconnu(b) || cle(a) - cle(b));
    if (p.length + (libre ? 1 : 0) > 1) l.push({ nom, s, l: libre ? ['', ...p] : p });
  },
  /** La couleur posée à cet emplacement. */
  teinte(ou) { return this.hex(this.c.sur.get(this.d.parNom.get(ou)) || ''); },
  /** La peinture : une ligne par zone peinte, qui s'ouvre sur sa couleur, sa finition et ses reflets. */
  peinture() {
    const o = this.options(this.c.v);
    return ZONES.filter((z) => o.has(this.d.parNom.get(z.couleur)) && (z.reflets || !SANS_ROUES.has(this.c.v.r))).map((z) => {
      const p = this.c.sur.get(this.d.parNom.get(z.finition)), hex = this.teinte(z.couleur);
      return { nom: z.nom, zone: z, ligne: () => ({ pastille: hex || '1b1b1f', note: p ? this.nomBrut(p) || 'D’origine' : hex ? 'D’origine' : 'Aucune', suite: true, dit: z.reflets ? 'Sa couleur, sa finition et ses reflets.' : 'Sa couleur et sa finition.', faire: () => this.aller(this.rayon(z.nom, () => this.zone(z))) }) };
    });
  },
  zone(z) {
    const o = this.options(this.c.v), l = [], n = this.d.parNom, f = this.d.finitions?.[this.c.sur.get(n.get(z.finition))];
    this.poste(o, l, 'Couleur', n.get(z.couleur)); this.poste(o, l, 'Finition', n.get(z.finition));
    if (l[1]) l[1].serie = true;
    const r = []; if (z.reflets) this.poste(o, r, 'Reflets', n.get(z.reflets));
    for (const x of r) l.push({ ...x, l: ['', ...x.l.filter(Boolean)], reflets: z.couleur });
    for (const x of l) x.dit = { Couleur: 'La teinte de la peinture.', Finition: 'Mate, satinée, métallisée, chromée, carbone…', Reflets: REFLETS.has(f) ? 'La couleur qui brille à la lumière.' : 'Sans effet sur cette finition : choisis-en une métallisée, nacrée ou pailletée.' }[x.nom];
    return l;
  },
  /** La teinte de reflets assortie à la couleur d'une zone ; deux couleurs n'ont pas exactement la leur, la plus proche en tient lieu. */
  assortis(z) {
    const s = this.d.parNom.get(z.reflets), hex = this.teinte(z.couleur);
    if (!hex || !z.reflets) return '';
    const t = (this.parTeinte ??= {})[s] ??= new Map((this.d.couleurs ? Array.from({ length: this.d.slots[s].a - this.d.slots[s].de }, (_, i) => this.d.pieces[this.d.slots[s].de + i].toString(16).padStart(8, '0')) : []).map((p) => [this.hex(p), p]));
    if (!t.has(hex)) {
      const v = (c) => [0, 2, 4].map((i) => parseInt(c.slice(i, i + 2), 16)), a = v(hex); let pres = 1e9, bon = '';
      for (const [c, p] of t) if (c && p.length === 8) { const e = v(c).reduce((n, x, i) => n + (x - a[i]) ** 2, 0); if (e < pres) pres = e, bon = p; }
      t.set(hex, bon);
    }
    return t.get(hex);
  },
  autres() {
    const connus = this.connus ??= new Set([...Object.values(ATELIER).flatMap((r) => Object.values(r)).join(' ').split(' '), ...NEONS_OU, NEONS_TOUT_FAITS, CREMAILLERE, NITRO_OU, ...ZONES.flatMap((z) => [z.couleur, z.finition, z.reflets]), ...(this.d.interieur || [])]), o = this.options(this.c.v), l = [];
    for (const [s, p] of o) if (!connus.has(this.d.slots[s].nom) && p.length > 1) this.poste(o, l, '', s);
    return l.sort((a, b) => b.l.length - a.l.length).map((x, i) => ({ ...x, nom: `Pièce ${i + 1}` }));
  },
  atelier() {
    return { titre: 'Personnaliser', atelier: true, sousTitre: () => (this.c?.m ? `${this.c.m.marque} ${this.c.m.nom}`.trim() : ''), lignes: () => {
      const c = this.c;
      if (!c) return [this.cherche ? { nom: 'Recherche…' } : { nom: 'Aucun véhicule ici', dit: `Approche-toi d’un véhicule, ou monte dedans, puis ${OK()}.`, faire: () => this.demander() }];
      const l = [];
      if (!c.dedans) l.push({ nom: 'Monter dedans', ic: 'volant', dit: 'Prends le volant tout de suite.', faire: () => { this.dire('monter'); c.dedans = true; this.dessiner(); } });
      if (c.v) {
        for (const r of Object.keys(ATELIER)) {
          const lire = r === 'Peinture' ? () => [...this.peinture(), ...this.choix(r)] : () => this.choix(r), q = lire(), n = q.length;
          if (n) l.push({ nom: r, ic: ICONES_RAYON[r], dit: q.slice(0, 4).map((x, i) => (i ? x.nom.toLowerCase() : x.nom)).join(', ') + (n > 4 ? '…' : '.'), suite: true, faire: () => this.aller(this.rayon(r, lire)) });
        }
        if (this.autres().length) l.push({ nom: 'Autres pièces', ic: 'cube', dit: 'Celles que le jeu ne nomme pas.', suite: true, faire: () => this.aller(this.rayon('Autres pièces', () => this.autres())) });
        if (c.v.p.length > 1) l.push({ nom: 'Tenues complètes', ic: 'copie', dit: 'Toutes ses variantes, prêtes à conduire.', suite: true, faire: () => this.aller(this.tenues()) });
      }
      if (c.v) l.push({ nom: 'Enregistrer ce véhicule', ic: 'sauver', dit: 'Avec toutes ses pièces et sa plaque. Tu le retrouveras dans Mes véhicules.', faire: () => this.enregistrer() });
      l.push({ nom: 'Réparer et laver', ic: 'cle', dit: 'Plus un choc, plus une trace.', faire: () => { this.dire('reparer'); annoncer('Réparé et lavé.', 'bien'); } }, { nom: 'Remettre sur ses roues', ic: 'tourner', dit: 'S’il est sur le toit ou sur le côté.', faire: () => this.dire('droit') },
        { nom: 'Annuler mes changements', ic: 'annuler', dit: 'Il redevient comme en arrivant ici.', faire: () => { this.dire('tenue ' + c.depart.join(' ')); if (c.plaqueDepart !== undefined && c.plaqueDepart !== c.plaque) this.dire('plaque ' + (c.plaqueDepart.replace(/ /g, '_') || '_')); this.relire(); } }, { nom: 'Supprimer ce véhicule', ic: 'poubelle', dit: 'Il disparaît de la rue.', faire: () => this.aller(this.supprimer()) });
      return l;
    } };
  },
  supprimer() {
    return { titre: 'Supprimer ?', atelier: true, i: 0, lignes: () => [{ nom: 'Non, le garder', faire: () => this.retour() }, { nom: 'Oui, le supprimer', faire: () => { if (this.c?.mien) this.crees = Math.max(0, this.crees - 1); this.dire('supprimer'); } }] };
  },
  rang(x) { return Math.max(0, x.l.indexOf(this.pose(x))); },
  /** Le nom d'une pièce : celui du jeu quand il en donne un, sinon son rang. */
  nomPiece(x, p) {
    if (x.neon) return p === 'mixte' ? 'Plusieurs couleurs' : p ? NEONS[p]?.[0] ?? 'D’origine' : 'Aucun';
    if (x.noms) return x.noms.get(p) || x.sans;
    if (!p) return x.reflets ? 'Assortis à la couleur' : x.couleurs || this.nomSlot(x.s).startsWith('light_tint') || SONS.has(x.l[1]) || this.d.ampoules?.[x.l[1]] || x.serie ? 'D’origine' : 'Aucun';
    const nom = this.nomBrut(p);
    if (!nom && x.reflets) return 'D’origine';
    if (!nom) return `${x.nom} ${x.l.indexOf(p) + (x.l[0] ? 1 : 0)}`;
    const pareilles = x.couleurs ? [] : x.l.filter((q) => q && this.nomBrut(q) === nom);
    return pareilles.length > 1 && pareilles[0] !== p ? `${nom} (${pareilles.indexOf(p) + 1})` : nom;
  },
  /** Ce que l'on sait d'une pièce : son nom, sa finition, sa matière, son niveau ou sa couleur. */
  nomBrut(p) {
    const d = this.d, m = d.matieres?.[p], c = this.hex(p);
    if (SONS.has(p)) return SONS.get(p);
    if (TEINTES.has(p)) return TEINTES.get(p);
    if (d.finitions?.[p] !== undefined) return FINITIONS[d.finitions[p]];
    if (d.niveaux?.[p] || d.souffle?.[p]) return `Niveau ${d.niveaux[p] || d.souffle[p]}`;
    if (d.ampoules?.[p]) return AMPOULES.get(d.ampoules[p]) || '';
    if (m && !c) return 'kg'.includes(m[0]) ? `${MATIERES[m[0]]} ${m[1]}` : MATIERES[m] || MATIERES[m[0]] || '';
    return c ? maj(nomCouleur(c)) : Pieces.table?.get(p)?.[1]?.replace(/ Rims?$/, '') || '';
  },
  rayon(titre, lire) {
    return { titre, atelier: true, dit: () => `${S.manette ? '◄ ►' : '← →'} pour essayer, ${OK()} pour tout voir.`, lignes: () => lire().map((x) => {
      if (x.ligne) return { nom: x.nom, ...x.ligne() };
      const p = this.pose(x), tourner = (d) => { const n = x.l.length; this.sens1 = d; this.mettre(x, x.l[(this.rang(x) + d + n) % n]); this.garderPieces(); this.dessiner(); };
      return { nom: x.nom, dit: x.dit, note: this.court(x, p), pastille: this.puce(x, p), vide: !p && !!x.couleurs, tourne: true, gauche: () => tourner(-1), droite: () => tourner(1), faire: () => this.aller(this.pieceDe(x)) };
    }) };
  },
  /** Le carré de couleur d'une ligne, quand ce qui est posé en a une. */
  puce(x, p) { return x.neon ? NEONS[p]?.[1] || null : p ? (x.couleurs && this.hex(p)) || this.d.ampoules?.[p] || null : x.reflets ? this.teinte(x.reflets) || null : null; },
  court(x, p) { return x.neon || x.noms || x.reflets || !p || this.nomBrut(p) ? this.nomPiece(x, p) : `${this.rang(x) + (x.l[0] ? 1 : 0)} / ${x.l.length - (x.l[0] ? 0 : 1)}`; },
  /** Les couleurs se suivent comme sur un nuancier : les gris d'abord, les vives par teinte, du clair au foncé, puis les ternes et les très sombres, de même. */
  nuancier(l) {
    const cle = (p) => {
      const c = this.hex(p); if (!p) return [-1, 0]; if (!c) return [99, 0];
      const [r, v, b] = [0, 2, 4].map((i) => parseInt(c.slice(i, i + 2), 16) / 255), h = Math.max(r, v, b), d = h - Math.min(r, v, b);
      return [d < 0.07 || d / h < 0.12 ? 0 : (d / h < 0.55 || h < 0.3 ? 20 : 1) + Math.floor((((h === r ? (v - b) / d + 6 : h === v ? (b - r) / d + 2 : (r - v) / d + 4) % 6) * 60 + 15) % 360 / 30), -h];
    };
    return l.map((p) => [p, cle(p)]).sort((a, b) => a[1][0] - b[1][0] || a[1][1] - b[1][1]).map(([p]) => p);
  },
  /** Une pièce s'essaie sur le vrai véhicule dès qu'on la vise ; revenir en arrière la rend. */
  pieceDe(x) {
    const avant = this.pose(x), nuancier = x.couleurs, reste = [...this.c.sur], choisis = [...this.c.choisis];
    return { titre: x.nom, atelier: true, x, i: this.rang(x), grille: nuancier ? 10 : 0, dit: (y) => (nuancier ? `${y.nom}. ${OK()} pour la garder.` : `Déjà sur ton véhicule, à l’essai. ${OK()} pour garder.`),
      quitter: () => { if (this.c && this.pose(x) !== avant) { this.dire('tenue ' + this.c.pieces.join(' ')); this.change++; this.c.sur = new Map(reste); this.c.choisis = new Set(choisis); } },
      lignes: () => x.l.map((p) => ({ nom: this.nomPiece(x, p), couleur: nuancier ? this.hex(p) : null, pastille: nuancier || !p ? null : this.puce(x, p), vide: !p, pose: p === avant || (x.noms && !p && !x.noms.has(avant)), survol: () => this.mettre(x, p),
        faire: () => { this.garderPieces(); this.page().quitter = null; this.retour(); } })) };
  },
  tenues() {
    const c = this.c;
    return { titre: 'Tenues complètes', atelier: true, lignes: () => c.v.p.map(([id, liste, rares]) => { const x = { m: c.m, v: c.v, id, liste, rares }; return { nom: this.decrire(x), dit: `${this.decrire(x)}. ${OK()} pour la lui mettre.`, pastille: x.teinte, etoile: this.speciale(x), carte: () => this.carte(x), faire: () => { this.dire('tenue ' + this.pieces(x).join(' ')); this.relire(); } }; }) };
  },
  mettre(x, p) {
    if (x.neon) return this.mettreNeons(x, p);
    const la = this.c.sur.get(x.s) || '', zone = this.d.zones.get(x.s);
    if (x.reflets) { this.c.choisis[p ? 'add' : 'delete'](x.s); p ||= this.assortis(zone); }
    if (x.noms) {
      if (p ? la === p : !x.noms.has(la)) return;
      const siennes = this.siennes(), avant = siennes.get(x.s);
      if (p && !x.noms.has(la)) siennes.set(x.s, { p: la, tout: this.c.pieces });
      if (!p && this.nomSlot(x.s) === 'wheels') return this.remonter(x.s, la, avant?.tout);
      if (!p) p = avant ? avant.p : this.serie(x.s, x.noms);  // beaucoup de voitures n'ont pas de pièce à cet endroit : la vide partie, la leur se revoit
    }
    if (la === p) return;
    const l = [p ? '+' + p : '-' + la];
    if (p) this.c.sur.set(x.s, p); else this.c.sur.delete(x.s);
    if (zone?.reflets && !x.reflets) {  // sans reflets à elle, une peinture métallisée brille en rose : ils suivent la couleur, sauf si on les a choisis
      const s = this.d.parNom.get(zone.reflets), eux = this.c.sur.get(s), bons = this.assortis(zone);
      if (bons && eux !== bons && !this.c.choisis.has(s)) l.push('+' + bons), this.c.sur.set(s, bons);
    }
    this.essayee = { x, p, la, sens: this.sens1 || 1 };
    this.change++;
    this.dire('pieces ' + l.join(' '));
  },
  /** Les trois emplacements repartent ensemble : ôter une pièce toute faite éteint aussi les néons que l'on veut garder. */
  mettreNeons(x, p) {
    const s = NEONS_OU.map((n) => this.d.parNom.get(n)), sur = this.c.sur, tout = this.d.parNom.get(NEONS_TOUT_FAITS), l = [];
    if (this.pose(x) === p) return;
    if (sur.has(tout)) l.push('-' + sur.get(tout)), sur.delete(tout);
    s.forEach((k, i) => {
      const la = sur.get(k), veut = x.neon.includes(i) ? (p ? NEONS[p][2 + i] : '') : la || '';
      if (veut) l.push('+' + veut), sur.set(k, veut); else if (la) l.push('-' + la), sur.delete(k);
    });
    this.change++;
    this.dire('pieces ' + l.join(' '));
  },
  /** Ce qu'un véhicule avait à cet endroit, sinon ce que sa version y porte de série. */
  serie(s, sauf) {
    const la = (l) => l.find((p) => this.slotDe(p) === s && !sauf.has(p));
    return la(this.c.depart) || this.c.v.p.map(([, liste]) => la(this.pieces({ liste }))).find(Boolean) || '';
  },
  /** Ce qui a été retiré de ce véhicule, pour le lui rendre. */
  siennes() { const cle = this.c.modele + this.c.version; return (this.retires ??= new Map()).get(cle) || this.retires.set(cle, new Map()).get(cle); },
  /** Les roues, en partant, emportent leurs jantes et leurs pneus : tout revient ensemble. */
  remonter(s, vide, tout) {
    const ici = [...this.c.sur.values()].filter((p) => p !== vide), pris = new Set(ici.map((p) => this.slotDe(p)));
    tout ||= (this.c.v.p[0] ? this.pieces({ liste: this.c.v.p[0][1] }) : []).filter((p) => /^(rims|wheel|tyre)/.test(this.nomSlot(this.slotDe(p))));
    this.change++;
    this.dire('tenue ' + [...ici, ...tout.filter((p) => p !== vide && !pris.has(this.slotDe(p)))].join(' '));
    this.c.sur.delete(s);
  },
  /** Relit le véhicule une fois les touches calmées : une réponse partie trop tôt ramenait le choix d'avant. */
  garderPieces() { clearTimeout(this.lecture); if (hote.reel) this.lecture = setTimeout(() => this.relire(), 300); else this.relire(); },
  relire() { clearTimeout(this.lecture); this.dire('lire ' + this.change); },
  dire(l) { hote.envoyer({ t: 'garage', ordre: l }); if (!hote.reel) this.imiter?.(l); },

  /** Hors du jeu : un véhicule de papier répond à sa place. */
  imiter(l) {
    const [o, ...r] = l.split(' ');
    if (o === 'creer') this.faux = { m: r[0], v: r[1], p: r.slice(3).filter((p) => p[1] !== '='), q: r.find((p) => p.startsWith('p='))?.slice(2) || '18ABC234' };
    else if (o === 'tenue') this.faux.p = r;
    else if (o === 'pieces') for (const x of r) { const s = this.slotDe(x.slice(1)); this.faux.p = this.faux.p.filter((p) => this.slotDe(p) !== s); if (x[0] === '+') this.faux.p.push(x.slice(1)); }
    else if (o === 'supprimer') this.faux = null;
    else if (o === 'plaque') this.faux.q = r[0];
    if (o === 'creer') this.recevoir('cree 1');
    if (['creer', 'cible', 'lire', 'supprimer'].includes(o)) this.recevoir(this.faux ? `cible 1 ${this.faux.m} ${this.faux.v} 1 0 ${this.faux.p.join(' ')} p=${this.faux.q}${o === 'lire' ? ' n=' + r[0] : ''}` : 'cible 0');
  },

  // ---------------------------------------------------------------- la carte
  photo(x) { return `<img src="garage/${x.id}.webp" alt="">`; },
  carte(x, combien) {
    const m = x.m, s = m.s || {}, barre = (nom, v) => (v == null ? '' : `<div class="g-barre"><span>${nom}</span><i><b style="width:${Math.round(Math.max(4, Math.min(100, v)))}%"></b></i></div>`);
    const couleur = combien > 1 ? '' : x.teinte ? `<span><u style="background:#${x.teinte}"></u>${maj(nomCouleur(x.teinte))}</span>` : '<span>Couleur au hasard</span>';
    return `<div class="g-photo">${this.photo(x)}<div class="g-nom"><span>${m.marque}</span><h2>${m.nom}</h2></div></div>
      <p class="g-faits"><span>${this.d.rayons[m.rayon]}</span>${m.an ? `<span>${m.an}</span>` : ''}${s.places ? `<span>${s.places} place${s.places > 1 ? 's' : ''}</span>` : ''}${combien > 1 ? `<span>${combien} variantes</span>` : ''}${couleur}</p>
      ${combien > 1 || !x.mots?.length ? '' : `<p class="g-mots">${x.mots.map((t) => `<span>${maj(t)}</span>`).join('')}</p>`}
      ${s.vmax ? `<div class="g-barres">${barre('Vitesse', s.vmax)}${barre('Accélération', s.accel)}${barre('Freinage', s.frein)}${barre('Adhérence', s.prise)}</div>` : ''}`;
  },
  carteRayon(nom, l, sp) {
    const n = Math.max(1, Math.floor(l.length / 4)), quatre = [0, 1, 2, 3].map((k) => l[k * n]).filter(Boolean).map((m) => this.photo((sp ? m.sp : m.l)[0]));
    return `<div class="g-photo mosaique">${quatre.join('')}</div><p class="g-faits"><span>${l.length} modèle${l.length > 1 ? 's' : ''}</span><span>${l.reduce((a, m) => a + (sp ? m.sp : m.l).length, 0)} variantes</span></p>`;
  },

  // ---------------------------------------------------------------- à l'écran
  dessiner() {
    const m = $('#menu');
    m.hidden = !S.menu;
    if (!S.menu) return;
    const p = this.page(), l = (this.lignes = p.lignes());
    p.i = Math.max(0, Math.min(p.i, l.length - 1));
    const premiere = !this.onglet && this.pile.length === 1, haut = p.sousTitre?.() || this.pile.slice(0, -1).map((x) => `<span>${x.titre}</span>`).slice(-2).join(' / ');
    const annees = l.some((x) => x.avant && x.note), pastilles = l.some((x) => x.pastille);  // les marques restent alignées même quand l'année manque
    const rang = (x, i) => p.grille
      ? `<button class="g-teinte ${i === p.i ? 'vise' : ''} ${x.pose ? 'pose' : ''}" data-i="${i}" style="${x.couleur ? `background:#${x.couleur}` : ''}" aria-label="${x.nom}"></button>`
      : `<button class="${i === p.i ? 'vise' : ''} ${x.act || ''}" data-i="${i}" ${x.act ? `data-act="${x.act}"` : ''}>
        ${x.ic && x.ic !== 'rond' ? icone(x.ic, 20) : ''}${x.pastille ? `<u style="background:#${x.pastille}"></u>` : pastilles ? `<u class="${x.vide ? 'sans' : 'rien'}"></u>` : ''}
        <span><b ${x.libre ? 'data-brut' : ''}>${x.nom}</b></span>${x.ic === 'rond' ? '<span class="rond"></span>' : ''}
        ${x.avant ? `<em>${x.avant}</em>` : ''}${x.etoile ? icone('etincelle', 14) : ''}${x.pose ? icone('valider', 16) : ''}${x.note != null && (x.note !== '' || annees) ? `<i class="${x.neuf ? 'neuf' : ''}" ${x.brut ? 'data-brut' : ''}>${x.tourne ? '‹ ' : ''}${x.note}${x.tourne ? ' ›' : ''}</i>` : ''}</button>`;
    // Le même menu redessiné (une pièce posée, un véhicule arrivé) ne rejoue pas son entrée ; une page de plus ou de moins vient de son côté.
    const neuf = !m.firstElementChild?.matches('.g-menu'), entree = neuf ? 'ouvre' : this.sens > 0 ? 'avance' : this.sens < 0 ? 'recule' : '';
    const tab = !S.manette && (p.grille || l.some((x) => x.gauche));  // là, les flèches règlent ce qui est visé
    this.sens = 0;
    m.innerHTML = `<div class="g-menu ${entree}">
      <section class="g-liste">
        <nav class="g-onglets"><kbd ${tab ? 'style="visibility: hidden"' : ''}>${S.manette ? 'L1' : '←'}</kbd>${ONGLETS.map((o, i) => `<span class="${i === this.onglet ? 'la' : ''}">${icone(o.ic, 22)}</span>`).join('')}<kbd>${S.manette ? 'R1' : tab ? 'TAB' : '→'}</kbd></nav>
        <header>${premiere ? `<h1>${logo(172)}</h1>` : `<div>${haut ? `<small>${haut}</small>` : ''}<h1 ${p.libre ? 'data-brut' : ''}>${p.titre}</h1></div><span class="g-rang"></span>`}</header>
        ${p.saisie ? this.champ(p.saisie) : ''}<div class="g-vue"><div class="g-lignes ${p.grille ? 'grille' : ''}"><div class="g-fil">${p.grille ? '' : '<div class="g-trait"></div>'}${l.map(rang).join('')}</div></div><i class="g-barreau" hidden></i></div>
        <div class="g-aide"><i aria-hidden="true">i</i><p class="g-dit" role="status"></p></div>
      </section>
      <aside class="g-carte" hidden></aside></div>`;
    this.montrer();
  },
  /** En bas du menu : à quoi sert la ligne visée, ou ce qui est en train d'arriver. */
  expliquer() {
    const e = $('.g-dit'), p = this.page(), x = this.lignes?.[p?.i], d = x?.dit ?? x?.sous ?? p?.dit;
    if (!e) return;
    e.textContent = this.message || (typeof d === 'function' ? d(x) : d) || '';
    e.classList.toggle('neuf', !!this.message);
  },
  /** La ligne visée reste au milieu tant que la liste dépasse, et le trait rose la rejoint. */
  placer(e) {
    const vue = $('.g-lignes'), fil = $('.g-fil'), trait = $('.g-trait');
    if (!e || !fil) return;
    const reste = Math.max(0, fil.offsetHeight - vue.clientHeight), y = Math.round(Math.max(0, Math.min(reste, e.offsetTop + e.offsetHeight / 2 - vue.clientHeight / 2)));
    fil.classList.toggle('vite', !!this.repete || !fil.dataset.pose);  // touche tenue, ou page neuve : sans glisser
    fil.dataset.pose = 1;
    fil.style.transform = `translateY(${-y}px)`;
    vue.classList.toggle('dessus', y > 0); vue.classList.toggle('dessous', y < reste);
    const tout = fil.offsetHeight, bar = $('.g-barreau');
    if (bar) { bar.hidden = !reste; bar.style.height = `${(vue.clientHeight / tout) * 100}%`; bar.style.top = `${(y / tout) * 100}%`; }
    if (trait) { trait.style.transform = `translateY(${e.offsetTop}px)`; trait.style.height = e.offsetHeight + 'px'; }
  },
  /** Ce qui suit la ligne visée, sans tout redessiner. */
  montrer() {
    const p = this.page(), x = this.lignes[p.i], b = document.querySelectorAll('.g-lignes button');
    b.forEach((e, i) => e.classList.toggle('vise', i === p.i));
    this.placer(b[p.i]);
    const r = $('.g-rang'); if (r) r.textContent = this.pile.length > 1 && this.lignes.length ? `${p.i + 1} / ${this.lignes.length}` : '';
    this.expliquer();
    const c = $('.g-carte');
    if (c) { c.hidden = !x?.carte; if (x?.carte) c.innerHTML = x.carte(); }
    S.ligneMenu = p.i;
  },
  viser(i) { const p = this.page(), n = this.lignes.length; if (!n) return; this.sens1 = i < p.i ? -1 : 1; p.i = Math.max(0, Math.min(i, n - 1)); this.montrer(); this.lignes[p.i].survol?.(); },

  // ---------------------------------------------------------------- les touches
  /** avant, apres : l'onglet voisin. Gauche et droite aussi au clavier, quand la ligne visée ne s'en sert pas ; à la manette, qui a L1 et R1, dix lignes. */
  touche(k) {
    const p = this.page(), n = this.lignes.length, x = this.lignes[p.i], g = p.grille;
    if (p.saisie) return this.frappe(k);
    if (k.startsWith('car.')) return;
    if (k === 'efface') k = 'retour';
    const boucle = (d) => { const i = p.i + d; this.viser(this.repete ? i : i < 0 ? n - 1 : i >= n ? 0 : i); };
    if (k === 'haut') return g ? this.viser(p.i - g) : boucle(-1);
    if (k === 'bas') return g ? this.viser(p.i + g) : boucle(1);
    if (k === 'avant' || k === 'apres') return this.repete ? undefined : this.changer(k === 'avant' ? -1 : 1);
    if (k === 'haut10' || k === 'bas10') return this.viser(p.i + (k === 'haut10' ? -10 : 10) * (g ? 3 : 1));  // g : trois rangées de couleurs
    if (k === 'gauche' || k === 'droite') {
      const d = k === 'gauche' ? -1 : 1;
      return g ? this.viser(p.i + d) : x?.[k] ? x[k]() : S.manette ? this.viser(p.i + 10 * d) : this.repete ? undefined : this.changer(d);
    }
    if (this.repete) return;
    if (k === 'retour') return this.retour();
    if (k === 'ok') x?.faire?.();
  },
  nav(k, bas, qui) {
    clearTimeout(this.minuteur); this.repete = false;
    if (!S.menu || S.editeur) return;
    if (S.manette !== (qui === 'manette')) { S.manette = qui === 'manette'; this.dessiner(); }
    if (!bas) return;
    this.touche(k);
    if (k === 'ok' || k === 'retour' || k.startsWith('car.')) return garder();
    let combien = 0;
    const encore = () => { this.repete = true; if (!S.menu || ++combien > 400) return; this.touche(k); this.minuteur = setTimeout(encore, combien > 14 ? 38 : 80); };
    this.minuteur = setTimeout(encore, 340);
  },
};
