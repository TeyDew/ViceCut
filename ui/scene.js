// « Dans le film » : tout ce que contient le clip ouvert, rangé, et le repérage dans l'image de ce qu'on y choisit.
const Scene = {
  listes: {},      // par prise : ses entrées, null tant que le jeu n'a pas répondu
  demande: -1e9,   // dernière demande de liste
  montre: null,    // l'entrée repérée : { clip, n }
  forme: null,     // où elle est dans l'image, dite par le jeu à chaque image
  cherche: '', tenu: false, signature: '',

  clip: () => Lecture.demandee || morceauA(S.t)?.prise,
  /** Le temps du clip sous la tête de lecture. */
  t() { const m = morceauA(S.t); return m && m.prise === this.clip() ? Vitesse.instant(m, S.t) : 0; },
  entree(n, clip = this.clip()) { return this.listes[clip]?.find((x) => x.n === n); },
  choisie() { return this.montre && this.montre.clip === this.clip() ? this.entree(this.montre.n) : null; },
  la: (x, t) => t >= x.de - 0.001 && t < x.a + 0.001,

  // ---- ce que dit le jeu
  async recevoir(m) {
    const i = m.indexOf(' '), clip = m.slice(0, i);
    await Noms.charger();
    const l = m.slice(i + 1).split(';').filter(Boolean).map((x) => {
      const c = x.split(','), couche = c[2] >> 2, genre = +c[1], nom = Noms.de(c[3], genre);
      const arme = c[9]?.[0] === '@';  // un objet tenu en main : le jeu dit laquelle, son modèle ne le dit pas
      if (arme) return { n: +c[0], genre, couche, arme, nom: ARMES.get(c[9].slice(1)) || 'Arme', rayon: 'Armes et munitions', brut: nom.brut || c[3], de: +c[4], a: +c[5], dans: +c[6], place: -3, pres: +c[8] };
      return { n: +c[0], genre, couche, joueur: !!(c[2] & 1), nom: nom.nom, type: nom.type, rayon: nom.rayon, bete: nom.bete, brut: nom.brut || c[3], de: +c[4], a: +c[5], dans: +c[6], place: +c[7], pres: +c[8], cle: c[3], plaque: c[9], assis: +(c[10] ?? -1), leve: +(c[11] ?? 1e9) };
    });
    const par = new Map(l.map((x) => [x.n, x]));
    for (const x of l) {
      const v = par.get(x.dans);
      if (v && x.arme) x.detail = `tenu par ${v.nom}`;
      else if (v) x.detail = x.place === -1 ? `conduit ${v.nom}` : `${x.place >= 0 ? 'dans' : 'sur'} ${v.nom}`;
      else x.detail = [x.type, x.genre === 1 && x.plaque].filter(Boolean).join(', ');
      x.texte = simple([...new Set([x.nom, x.type, x.detail, x.rayon].flatMap((m) => [m, m && Langue.dire(m)])), x.plaque, x.brut].join(' '));
    }
    const moi = l.find((x) => x.joueur && !x.couche);
    if (moi) apprendre(clip, par.get(moi.dans)?.genre === 1 ? par.get(moi.dans).cle : '');
    this.listes[clip] = l.sort((a, b) => a.pres - b.pres);
    this.dessiner();
  },
  recevoirForme(m) {
    const c = m.split(' '), etat = +c[1], avant = this.forme;
    if (!this.montre || +c[0] !== this.montre.n) return;
    this.forme = etat ? { etat, metres: +c[2], x: +c[3], y: +c[4], devant: c[5] === '1', bords: c[6] || '' } : { etat: 0 };
    this.tracer();
    if (avant?.etat !== etat) majVue();
  },
  /** Demande la liste du clip ouvert, si on ne l'a pas. */
  demander() {
    const c = Lecture.jeu?.nom;
    if (!c || this.listes[c] || performance.now() - this.demande < 3000) return;
    this.demande = performance.now();
    if (hote.reel) Lecture.dire('scene'); else DecorScene.liste(c);
  },
  /** Le clip ouvert dans le jeu a changé : le repérage ne vaut plus. */
  clipChange() { this.montre = this.forme = null; this.chercher(''); this.tracer(); this.dessiner(); majFiche(); },
  /** Une recherche ne survit ni au clip ni à l'éditeur : elle cacherait tout le reste au suivant. */
  chercher(v) { this.cherche = v; const c = $('#cherche'); if (c && c.value !== v) c.value = v; $('#effacer')?.toggleAttribute('hidden', !v); },
  oublier(clip) { delete this.listes[clip]; },

  // ---- choisir
  montrer(n) {
    const clip = this.clip();
    this.montre = n == null || (this.montre?.n === n && this.montre.clip === clip) ? null : { clip, n };
    this.forme = null;
    Lecture.dire(`montrer ${this.montre ? n : -1}`);
    if (!hote.reel) DecorScene.montrer(this.montre?.n);
    this.tracer(); majVue(); majFiche();
    document.querySelectorAll('#arbre [data-act=montrer]').forEach((b) => this.marquer(b));
  },
  // ---- dans l'image : on clique sur ce que l'on veut
  survole: -1, dernier: null, versA: 0,
  /** Le mode Sélection, ou une caméra qui attend qu'on lui montre son sujet. */
  pointe: () => !!((S.selection || Cameras.cueille) && Lecture.jeu?.prete && !S.nue && !S.rendu),
  /** Le bouton « Sélection ». */
  selection(v = !S.selection) { S.selection = v; this.survoler(-1); Cameras.barre(); },
  versJeu(ev) { const r = $('#image').getBoundingClientRect(), k = 2 / r.height; return [((ev.clientX - r.left - r.width / 2) * k).toFixed(4), ((ev.clientY - r.top - r.height / 2) * k).toFixed(4)].join(' '); },
  /** La souris passe sur l'image : le jeu dit ce qu'il y a dessous, quinze fois par seconde au plus. */
  passer(ev) {
    if (!this.pointe()) return this.survole >= 0 && this.survoler(-1);
    this.souris = [ev.clientX, ev.clientY]; this.poserNom();
    if (this.attend) return;
    this.attend = setTimeout(() => { this.attend = 0; if (this.pointe() && this.souris) Lecture.dire(`viser ${this.versJeu({ clientX: this.souris[0], clientY: this.souris[1] })} 0`); }, 60);
  },
  cliquer(ev) {
    const d = this.dernier, meme = d && Math.hypot(ev.clientX - d.x, ev.clientY - d.y) < 7 && this.montre;
    this.dernier = { x: ev.clientX, y: ev.clientY };
    Lecture.dire(`viser ${this.versJeu(ev)} 1 ${meme ? this.montre.n : -1}`);
  },
  recevoirVise(m) {
    const [quoi, n, bords] = m.split(' ');
    if (quoi === 's') return this.survoler(this.pointe() && this.souris ? +n : -1, bords);
    if (!this.pointe()) return;
    if (Cameras.cueille) return +n >= 0 && Cameras.cueilli(+n);
    if (+n < 0) return this.montre && this.montrer(null);
    if (this.montre?.n !== +n) this.montrer(+n);
    this.survoler(-1); this.dessiner();
    $('#arbre .entree.choisi')?.scrollIntoView({ block: 'center' });
  },
  survoler(n, bords = '') {
    const svg = $('#survol'), nom = $('#survol-nom'), im = $('#image');
    if (!svg) return;
    const x = n >= 0 && n !== this.montre?.n ? this.entree(n) : null;
    this.survole = n;
    im.classList.toggle('dessus', n >= 0); im.classList.toggle('pointe', this.pointe());
    nom.hidden = !x;
    if (x) { nom.innerHTML = `${icone(['personne', 'voiture', 'cube'][x.genre], 14)}<b>${echapper(x.nom)}</b>${x.detail ? `<span>${echapper(x.detail)}</span>` : ''}`; this.poserNom(); }
    const L = im.clientWidth, H = im.clientHeight, large = (L / H) * 10000;
    let trait = '';
    if (x && !Lecture.joue) for (const b of bords.split(';')) if (b) { const v = b.split(','); for (let i = 0; i < v.length; i += 2) trait += `${i ? 'L' : 'M'}${v[i]} ${v[i + 1]}`; trait += 'Z'; }
    svg.setAttribute('viewBox', `${-large} -10000 ${2 * large} 20000`);
    svg.firstChild.setAttribute('d', trait);
  },
  poserNom() {
    const nom = $('#survol-nom'), r = $('#image')?.getBoundingClientRect();
    if (!r || nom.hidden || !this.souris) return;
    const x = this.souris[0] - r.left, y = this.souris[1] - r.top;
    nom.style.transform = `translate(${Math.min(x + 16, r.width - nom.offsetWidth - 8)}px, ${y + 22 + nom.offsetHeight > r.height ? y - nom.offsetHeight - 10 : y + 20}px)`;
  },
  marquer(b) { const c = this.montre && +b.dataset.valeur === this.montre.n; b.classList.toggle('choisi', !!c); b.setAttribute('aria-pressed', !!c); },
  /** Haut et bas : l'entrée voisine dans la liste. */
  voisine(sens) {
    const l = [...document.querySelectorAll('#arbre [data-act=montrer]')], i = l.findIndex((b) => b.classList.contains('choisi'));
    const b = l[i < 0 ? 0 : i + sens];
    if (!b) return;
    this.montrer(+b.dataset.valeur); b.scrollIntoView({ block: 'nearest' });
  },
  /** L'instant du film le plus proche où l'entrée est là, ou rien si ce passage a été coupé. */
  instant(x) {
    let mieux = null;
    for (const m of places()) if (m.prise === this.montre?.clip) {
      const de = Math.max(m.de, x.de + 0.05), a = Math.min(m.a, x.a - 0.05);
      if (a < de) continue;
      const t = Vitesse.place(m, Math.min(a, Math.max(de, Vitesse.prise(m, S.t - m.debut))));
      if (mieux == null || Math.abs(t - S.t) < Math.abs(mieux - S.t)) mieux = t;
    }
    return mieux;
  },
  aller() { const x = this.choisie(), t = x && this.instant(x); if (t != null) Temps.aller(t); },
  /** Ce que la scène doit dire de l'entrée choisie, au-dessus de l'image. */
  message() {
    const x = this.choisie(), e = this.forme?.etat;
    if (!x || !Lecture.jeu?.prete || e == null || e === 1 || e === 3) return '';
    if (e === 2) return `<span class="etiquette">${echapper(x.nom)} : le jeu ne l’a pas remis dans la scène</span>`;
    return `<span class="etiquette">${echapper(x.nom)} : pas là à cet instant<button data-act="allerEntree">Y aller</button></span>`;
  },

  // ---- le contour dans l'image
  tracer() {
    const svg = $('#contour'), et = $('#repere'), im = $('#image'), f = this.forme, x = this.choisie();
    if (!svg) return;
    if (!x || !f?.etat) { svg.innerHTML = ''; svg.dataset.d = ''; et.hidden = true; return; }
    const L = im.clientWidth, H = im.clientHeight, k = H / 20000, large = (L / H) * 10000;
    let g = 1e9, d = -1e9, h = 1e9, trait = '';
    if (f.devant) for (const b of f.bords.split(';')) {
      if (!b) continue;
      const v = b.split(',').map(Number);
      for (let i = 0; i < v.length; i += 2) { trait += `${i ? 'L' : 'M'}${v[i]} ${v[i + 1]}`; g = Math.min(g, v[i]); d = Math.max(d, v[i]); h = Math.min(h, v[i + 1]); }
      trait += 'Z';
    }
    svg.setAttribute('viewBox', `${-large} -10000 ${2 * large} 20000`);
    if (!svg.firstChild) svg.innerHTML = '<path class="dessous"/><path class="dessus"/>';
    if (svg.dataset.d !== trait) { svg.dataset.d = trait; for (const p of svg.children) p.setAttribute('d', trait); }
    svg.classList.toggle('manque', f.etat === 2);
    svg.style.visibility = f.etat === 3 || Cameras.natif ? 'hidden' : '';  // le jeu le fait briller, l'entoure et le nomme lui-même
    const dehors = !trait || d < -large || g > large || h > 10000;
    et.hidden = Cameras.natif && !dehors;
    et.className = dehors ? 'dehors' : '';
    const texte = `${x.nom}|${f.metres < 10 ? f.metres.toFixed(1).replace('.', ',') : Math.round(f.metres)} m`;
    if (et.dataset.texte !== texte) { et.dataset.texte = texte; const [n, m] = texte.split('|'); et.innerHTML = `<svg viewBox="0 0 12 12" aria-hidden="true"><path d="M1 1 11 6 1 11 3.500 6z"/></svg><b>${echapper(n)}</b><span>${m}</span>`; }
    const l2 = et.offsetWidth / 2 + 10, h2 = et.offsetHeight / 2 + 10, entre = (a, v, b) => Math.min(b, Math.max(a, v));
    let px, py;
    if (dehors) {  // au bord de l'image, dans sa direction
      const s = Math.min((L / 2 - l2) / Math.max(1e-3, Math.abs(f.x * k)), (H / 2 - h2) / Math.max(1e-3, Math.abs(f.y * k)), f.devant ? 1 : 1e9);
      px = L / 2 + f.x * k * s; py = H / 2 + f.y * k * s;
      et.style.setProperty('--angle', Math.atan2(f.y, f.x) + 'rad');
    } else { px = L / 2 + ((Math.max(g, -large) + Math.min(d, large)) / 2) * k; py = H / 2 + h * k - h2 - 2; }
    et.style.transform = `translate(${entre(l2, px, L - l2).toFixed(1)}px, ${entre(h2 + 46, py, H - h2).toFixed(1)}px) translate(-50%, -50%)`;
  },

  // ---- la liste
  /** À pied à cet instant : on ne dit pas qu'il conduit. */
  assis: (x, t) => x.place < -1 || (t >= x.assis && t < x.leve),
  detail(x, t) { return S.toutClip || this.assis(x, t) ? x.detail : x.type; },
  /** Les entrées du clip qui sont dans une partie gardée du film. */
  gardees() {
    const c = this.clip(), l = places().filter((m) => m.prise === c);
    const k = Pistes.du(c);
    return (this.listes[c] || []).filter((x) => !(x.couche && k[x.couche - 1]?.cachee) && l.some((m) => x.de < m.a && x.a > m.de));
  },
  html() {
    const l = places(), c = this.clip();
    if (!l.length) return '<li class="rien">Pose un clip dans le film : tout ce qu’il contient s’affiche ici, rangé.</li>';
    const clips = [...new Set(l.map((m) => m.prise))];
    const dedans = () => (this.listes[c] ? this.rayons() : `<li class="rien">${!prise(c) ? 'Le fichier de ce clip n’existe plus.' : Lecture.demandee ? 'Le clip s’ouvre…' : 'Ouvre le clip pour voir tout ce qu’il contient.<button class="bt large" data-act="ouvrirClip">Ouvrir le clip</button>'}</li>`);
    if (clips.length === 1) return dedans();
    return clips.map((x) => `<li><button class="dossier clip" aria-expanded="${x === c}" data-act="clipScene" data-valeur="${x}">${icone('chevron', 14)}${icone('clips', 16)}<span>${prise(x) ? nomPrise(prise(x)) : 'Clip introuvable'}</span></button>${x === c ? `<ul>${dedans()}</ul>` : ''}</li>`).join('');
  },
  rayons() {
    const t = this.t(), mots = simple(this.cherche).split(' ').filter(Boolean), choisie = this.choisie();
    const vues = this.gardees().filter((x) => (S.toutClip || this.la(x, t) || x === choisie) && mots.every((m) => x.texte.includes(m)));
    const compte = $('#compte');
    const tous = this.gardees().filter((x) => S.toutClip || this.la(x, t)).length, filtre = mots.length > 0;
    if (compte) compte.textContent = filtre ? `${nombre(vues.length)} sur ${nombre(tous)}` : nombre(vues.length);
    if (!vues.length) return `<li class="rien">${mots.length ? `Rien ne correspond à « ${echapper(this.cherche.trim())} »${S.toutClip ? '' : ' à cet instant'}.<button class="bt large" data-act="effacerRecherche">Tout afficher</button>` : 'Rien à cet instant.'}</li>`;
    const ligne = (x, nom = x.nom, niveau = 1) => {
      const la = this.la(x, t), c = x === choisie, detail = [x.couche && (Pistes.du(this.clip())[x.couche - 1]?.nom || 'Piste ajoutée'), this.detail(x, t)].filter(Boolean).join(', ') || (x.joueur ? 'ton personnage' : '');
      return `<li><button class="entree ${c ? 'choisi' : ''} ${la ? '' : 'ailleurs'}" style="--n:${niveau}" aria-pressed="${c}" data-act="montrer" data-valeur="${x.n}" title="${echapper(x.brut)}&#10;${la ? `Au plus près de la caméra : ${x.pres} m` : `Présent de ${Temps.court(x.de)} à ${Temps.court(x.a)} dans le clip`}">
        <span>${echapper(nom)}${detail ? `<small>${echapper(detail)}</small>` : ''}</span><em>${la ? `${x.pres} m` : Temps.court(x.de)}</em></button></li>`;
    };
    const pli = (cle, ic, nom, n, niveau, ouvert, corps) => {
      const o = mots.length ? true : S.plis[cle] ?? ouvert;
      return `<li><button class="dossier" style="--n:${niveau}" aria-expanded="${o}" data-act="plier" data-valeur="${echapper(cle)}">${icone('chevron', 14)}${ic ? icone(ic, 16) : ''}<span>${echapper(nom)}</span><em>${nombre(n)}</em></button>${o ? `<ul>${corps()}</ul>` : ''}</li>`;
    };
    /** Ceux qui portent le même nom se rangent ensemble à partir de trois. */
    const lot = (l, cle, niveau) => {
      const g = new Map();
      for (const x of l) { const c = `${x.nom}|${x.type || ''}`; g.get(c)?.push(x) ?? g.set(c, [x]); }
      return [...g].map(([c, m]) => (m.length < 3 || g.size === 1 ? m.map((x) => ligne(x, x.nom, niveau)).join('')
        : pli(`${cle}/${c}`, '', m[0].nom + (m[0].type ? `, ${m[0].type}` : ''), m.length, niveau, m.includes(choisie), () => m.map((x, i) => ligne(x, `${x.nom} ${i + 1}`, niveau + 1)).join('')))).join('');
    };
    const famille = (cle, ic, nom, l) => {
      if (!l.length) return '';
      const r = new Map();
      for (const x of l) r.get(x.rayon)?.push(x) ?? r.set(x.rayon, [x]);
      return pli(cle, ic, nom, l.length, 0, true, () => (r.size === 1 || l.length < 9 ? lot(l, cle, 1)
        : [...r].sort((a, b) => /^Autres/.test(a[0]) - /^Autres/.test(b[0]) || b[1].length - a[1].length).map(([n, m]) => pli(`${cle}/${n}`, '', n, m.length, 1, m.includes(choisie), () => lot(m, `${cle}/${n}`, 2))).join('')));
    };
    const joueur = vues.filter((x) => x.joueur), autres = vues.filter((x) => !x.joueur);
    return joueur.map((x) => ligne(x, x.nom, 0).replace('aria-pressed', 'data-joueur aria-pressed').replace(/class="entree /, `class="entree joueur ${x === choisie ? 'choisi ' : ''}`)).join('')
      + famille('personnages', 'personne', 'Personnages', autres.filter((x) => x.genre === 0 && !x.bete))
      + famille('animaux', 'patte', 'Animaux', autres.filter((x) => x.bete))
      + famille('vehicules', 'voiture', 'Véhicules', autres.filter((x) => x.genre === 1))
      + famille('objets', 'cube', 'Objets', autres.filter((x) => x.genre === 2))
      + (filtre && vues.length < tous ? `<li class="rien">${nombre(tous - vues.length)} autres cachés par la recherche.<button class="bt large" data-act="effacerRecherche">Tout afficher</button></li>` : '');
  },
  dessiner() {
    const a = $('#arbre');
    if (!a) return;
    const y = a.scrollTop, compte = $('#compte'); $('#effacer')?.toggleAttribute('hidden', !this.cherche);
    if (compte) compte.textContent = '';
    a.innerHTML = this.html(); a.scrollTop = y;
    $('#outils-scene').hidden = !this.listes[this.clip()];
    this.signature = this.signer();
  },
  /** Ce qui change la liste sans qu'on y touche : qui est là à cet instant. */
  signer() {
    const t = this.t();
    return [this.clip(), S.choix, ...(this.listes[this.clip()] || []).filter((x) => this.la(x, t)).map((x) => (this.assis(x, t) ? x.n : -x.n))].join();
  },
  /** Quatre fois par seconde. Pendant la lecture, la liste ne bouge pas sous la souris. */
  battre() {
    if (!S.editeur) return;
    this.demander();
    if (this.tenu || (Lecture.joue && $('#arbre:hover')) || this.signer() === this.signature) return;
    this.dessiner();
  },
};
const simple = (t) => t.normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[_’']/g, ' ').toLowerCase();
setInterval(() => Scene.battre(), 250);
addEventListener('pointerdown', (e) => { Scene.tenu = !!e.target.closest?.('#arbre'); }, true);
addEventListener('pointerup', () => setTimeout(() => { Scene.tenu = false; }), true);

// Hors du jeu : une fausse scène, et un faux contour qui se promène.
const DecorScene = {
  feux: [],
  /** Phares allumés à l'enregistrement, puis les réglages. */
  lumieres(n) { let b = 1; for (const [k, t, q, w] of [...this.feux].sort((a, b) => a[1] - b[1])) if (+k === n && 'png'.includes(q) && +t <= Decor.a + 5e-4) { const v = +w < 0 ? +(q === 'p') : +w; b = q === 'n' ? (b & 3) | v << 2 : q === 'p' ? (b & 4) | [0, 1, 3][v] : b; } return b; },
  /** Sous la souris : une case sur deux de l'image porte quelqu'un, deux s'il le faut. */
  viser(o) {
    const [, x, y, clic, apres] = o.split(' ').map(Number), i = Math.floor((x + 2) * 3), j = Math.floor((y + 1) * 3), l = (Scene.listes[Scene.clip()] || []).filter((e) => Scene.la(e, Scene.t()));
    const n = (i + j) % 2 && l.length ? [l[(i * 7 + j) % l.length].n, l[(i * 7 + j + 1) % l.length].n] : [-1], g = (i / 3 - 2 + 0.03) * 1e4, d = g + 2700, h = (j / 3 - 1 + 0.03) * 1e4, b = h + 2700;
    Scene.recevoirVise(clic ? `c ${n[+(apres === n[0] && n.length > 1)]}` : `s ${n[0]} ${n[0] < 0 ? '' : [g, h, d, h, d + 300, b, g + 300, b].map(Math.round)}`);
  },
  async liste(clip) {
    await Noms.charger();
    const cles = [[], [], []], d = prise(clip).duree;
    for (const [k, [n, r]] of Noms.table) { if (/^Peds\/(Ambient|Service|Animals)/.test(r)) cles[0].push(k); else if (r.startsWith('Vehicles/')) cles[1].push(k); else if (/^prop_am_(rub|beer|box|tool|roadcone|sign|bag|soda|coolbox)/.test(n)) cles[2].push(k); }
    let g = 7; const h = () => (g = (g * 16807) % 2147483647) / 2147483647, tire = (l) => l[Math.floor(h() * l.length)];
    const s = [`0,0,1,fbf1dae41545b75d,0,${d},1,-1,2,`, `1,1,0,65a46d35b8a9cfad,0,${d},-1,-3,3,J26 4B7`];
    for (let i = 2; i < 420; i++) { const x = h() < 0.35 ? 0 : h() < 0.3 ? 1 : 2, de = h() < 0.5 ? 0 : h() * d * 0.8; s.push([i, x, 0, tire(cles[x]), de.toFixed(2), Math.min(d, de + 4 + h() * d).toFixed(2), -1, -3, Math.round(h() * h() * 180), x === 1 ? 'VC 1204' : ''].join()); }
    let n = s.length;
    for (const [i, c] of Pistes.du(clip).entries()) { const a = Pistes.debut(c), f = a + Pistes.duree(c); s.push(`${n},0,${(i + 1) << 2 | 1},fbf1dae41545b75d,${a},${f},${n + 1},-1,4,`, `${n + 1},1,${(i + 1) << 2},65a46d35b8a9cfad,${a},${f},-1,-3,5,J26 4B7`); n += 2; }
    Scene.recevoir(`${clip} ${s.join(';')}`);
  },
  montrer(n) {
    clearInterval(this.h);
    const de = Scene.entree(n), h = (k) => (((n + 1) * 7919 * (k + 3)) % 9973) / 9973;
    if (de) Pieces.charger().then(() => {
      const t = [...Pieces.table], p = []; let ou = '';
      if (de.genre === 1) for (const o of ['paint1', 'paint2', 'paint4', 'rims', 'tyres', 'engine', 'suspension', 'bumper_f', 'spoiler', 'bonnet', 'neons']) { const l = t.filter((q) => q[1][0] === o); p.push(l[Math.floor(h(o.length + o.charCodeAt(0)) * l.length)][0]); }
      Fiche.recevoir(`${n} s 65a46d35b8a9cfad,${de.genre === 1 ? 'da5c6966' : '0'},${(de.plaque || '').replace(/ /g, '_')},${p.join('.')}`);
    });
    if (n != null) this.h = setInterval(() => {
      const x = Scene.entree(n), a = performance.now() / 1500 + n;
      if (x) Fiche.recevoir(`${n} v ${Scene.la(x, Decor.a) ? 1 : 0},${(-2103.4 + Math.sin(a) * 9).toFixed(3)},${(-5216.3 + a).toFixed(3)},5.96,0,${(Math.sin(a) * 4).toFixed(2)},${((a * 20) % 360 - 180).toFixed(2)},${(40 + 30 * Math.sin(a)).toFixed(1)},${n % 2}` + ['', ',150,0,0', `,0.82,0.95,1,2,1,0,0,0.31,0.05,0,${this.lumieres(n)},${n % 3 ? 7 : 3}`, ''][x.genre === 0 ? 1 : x.genre === 1 ? 2 : 0]);
      if (!x || !Scene.la(x, Decor.a)) return Scene.recevoirForme(`${n} 0`);
      const cx = Math.sin(a) * 24000, cy = Math.cos(a * 0.7) * 2500, r = 90000 / (x.pres + 8);
      Scene.recevoirForme(`${n} ${n % 7 === 6 ? 2 : 1} ${x.pres + 0.4} ${cx.toFixed(0)} ${cy.toFixed(0)} 1 ${Array.from({ length: 14 }, (_, i) => [cx + Math.cos(i / 14 * 6.283) * r * (i % 2 ? 0.8 : 1), cy + Math.sin(i / 14 * 6.283) * r * 1.3].map(Math.round)).join()}`);
    }, 33);
  },
};
