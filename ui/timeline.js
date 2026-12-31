// La table de montage : règle, pistes, tête de lecture, zoom.
const Temps = {
  zoom: null, // pixels par seconde ; null = tout le film tient dans la largeur
  marge: 14,

  code(t) {
    const n = Math.round(t * ips()), d = (v) => String(v).padStart(2, '0');
    const s = Math.floor(n / ips());
    return `${d(Math.floor(s / 60))}:${d(s % 60)}:${d(n % ips())}`;
  },
  court: (t) => (t < 60 ? `${t.toFixed(1).replace('.', ',')} s` : `${Math.floor(t / 60)} min ${Math.round(t % 60)} s`),

  html() {
    const vide = !FILM.morceaux.length;
    const b = (ic, nom, act, plus = '') => `<button class="bt nu" title="${nom}" aria-label="${nom}" data-act="${act}" ${plus} ${vide ? 'disabled' : ''}>${icone(ic)}</button>`;
    return `
    <div class="t-barre">
      <div class="t-code"><b id="t-code">${this.code(S.t)}</b><span id="t-duree">sur ${this.code(duree())}</span></div>
      <div class="t-outils">
        ${b('ciseaux', 'Couper ce qui est choisi, à la tête de lecture (C)', 'couper')}
        ${b('poubelle', 'Retirer ce qui est choisi (Suppr)', 'retirer')}
        <button class="bt nu ${S.aimant ? 'actif' : ''}" title="Aimanter les bords" aria-label="Aimanter les bords" aria-pressed="${S.aimant}" data-act="aimant">${icone('aimant')}</button>
        <i class="sep"></i>
        ${b('planPrec', 'Coupe précédente', 'saut', 'data-sens="-1"')}
        ${b('repere', 'Poser un repère (M)', 'poserRepere')}
        ${b('planSuiv', 'Coupe suivante', 'saut', 'data-sens="1"')}
        <i class="sep"></i>
        ${b('debut', 'Aller au début', 'aller', 'data-t="0"')}
        ${b('imagePrec', 'Reculer d’une image (←)', 'image', 'data-sens="-1"')}
        <button class="bt rose lecture" id="t-lire" title="Lire (Espace)" aria-label="Lire" data-act="lire" ${vide ? 'disabled' : ''}>${icone('lecture', 20)}</button>
        ${b('imageSuiv', 'Avancer d’une image (→)', 'image', 'data-sens="1"')}
        ${b('fin', 'Aller à la fin', 'aller', 'data-t="fin"')}
        <i class="sep"></i>
        <button class="bt nu ${S.boucle ? 'actif' : ''}" title="Lire en boucle" aria-label="Lire en boucle" aria-pressed="${S.boucle}" data-act="boucle">${icone('boucle')}</button>
        <button class="bt nu" id="t-son" title="${S.muet ? 'Remettre le son' : 'Couper le son'}" aria-label="${S.muet ? 'Remettre le son' : 'Couper le son'}" data-act="muet">${icone(S.muet ? 'muet' : 'son')}</button>
      </div>
      <div class="t-zoom">
        <button class="bt nu" title="Voir plus de film" aria-label="Voir plus de film" data-act="zoom" data-sens="-1">${icone('moins')}</button>
        <input type="range" id="t-zoom" min="0" max="100" value="0" aria-label="Zoom de la table de montage">
        <button class="bt nu" title="Voir de plus près" aria-label="Voir de plus près" data-act="zoom" data-sens="1">${icone('plus')}</button>
      </div>
    </div>
    <div class="t-corps">
      <div class="t-noms">
        <div class="t-coin">Pistes</div>
        <div class="t-liste">${PISTES.filter((p) => p.h).map((p) => p.id === 'couches' ? `<div class="t-couches" data-piste="couches" style="height:${p.h}px">${Pistes.noms()}</div>` : `<div class="t-nom" data-piste="${p.id}" style="height:${p.h}px">${icone(p.ic, 17)}<span>${p.nom}</span>${p.id === 'clips' ? `<em>${FILM.morceaux.length || ''}</em><button class="bt nu petit" title="Ajouter une piste : rejouer ce clip et jouer dedans" aria-label="Ajouter une piste" data-act="ajouterPiste" ${vide ? 'disabled' : ''}>${icone('ajouter', 15)}</button>` : p.id === 'sons' ? `${Musique.oeil()}<button class="bt nu petit" title="Importer une musique" aria-label="Importer une musique" data-act="importerMusique">${icone('ajouter', 15)}</button>` : p.id === 'plans' ? `<em>${FILM.cameras.length || ''}</em>` : ''}</div>`).join('')}</div>
      </div>
      <div class="t-defile" id="t-defile"><div class="t-large" id="t-large"></div></div>
    </div>
    <div class="t-bas"><button class="bt nu petit" id="t-tout" title="Voir tout le film" data-act="zoomTout">Tout voir</button><div class="t-carte" id="t-carte" title="Glisse pour te déplacer, tire un bord pour zoomer, double-clic pour tout voir"></div></div>`;
  },

  /** La hauteur d'une rangée ou d'une piste de H pixels : tirer le bord de la table vers le haut les fait toutes grandir. */
  haut: (h) => Math.round(h * Math.min(2.2, Math.max(1, (S.tailles.bas - 116) / 216))),
  /** La souris est sur « couper », ou un geste est en cours sur la table : un trait sous chaque basse, à travers les pistes, dit où se caler. */
  guider(oui) { if (oui !== !!this.guide) { this.guide = oui; Musique.peindre(); } },

  /** La longueur dessinée : dix secondes ou sa musique quand le film est vide. */
  long: () => duree() || Math.max(10, ...FILM.sons.map((s) => s.t + s.d)),
  plein() { return Math.max(4, (document.getElementById('t-defile').clientWidth - this.marge * 2) / this.long()); },
  pps() { const p = this.plein(); return this.zoom === null ? p : Math.max(p, this.zoom); },
  /** Jusqu'où l'on zoome : douze fois, ou jusqu'à bien voir chaque image. */
  fort() { return Math.max(12, (ips() * 12) / this.plein()); },
  /** La largeur d'un bloc de W pixels. Un petit blanc le sépare toujours du suivant : dézoomé, plusieurs plans courts n'en font pas un seul. */
  large: (w) => Math.max(1.5, w - (w > 14 ? 2 : 1)),
  /** Trop étroit pour un nom : il n'est plus que sa couleur et ses bords. */
  mince: (l) => (l < 14 ? 'mince infime' : l < 44 ? 'mince' : ''),
  x(t) { return this.marge + t * this.pps(); },

  dessiner() {
    const large = document.getElementById('t-large');
    if (!large) return;
    this.hauteurs();  // les noms, à gauche, suivent leurs pistes
    const D = this.long(), vide = !FILM.morceaux.length;
    const k = this.pps(), W = Math.floor(D * k + this.marge * 2);
    const antenne = morceauA(S.t)?.id, rangees = Effets.rangees().r, lumieres = Lumieres.rangees().r, vfx = Vfx.rangees().r;
    const fois = new Map(), rang = new Map();  // un clip coupé en plusieurs morceaux : chacun son numéro
    for (const m of FILM.morceaux) { fois.set(m.prise, (fois.get(m.prise) || 0) + 1); rang.set(m.id, fois.get(m.prise)); }
    const bloc = (m, h) => {
      const w = (m.fin - m.debut) * k, p = prise(m.prise);
      const lv = Math.round((h - 6) * 16 / 9), n = Math.min(40, Math.ceil(w / lv));
      const fond = !p ? '' : p.image ? `<i style="width:${lv}px">${imagePrise(p)}</i>`.repeat(n) : imagePrise(p);
      const cadence = m.vitesse && (typeof m.vitesse === 'number' ? Vitesse.texte(m.vitesse) : 'vitesse variable');
      return `<button class="bloc clip ${S.choix === m.id ? 'choisi' : ''} ${m.id === antenne ? 'antenne' : ''} ${p ? '' : 'perdu'}" data-choix="${m.id}" style="left:${this.x(m.debut)}px;width:${this.large(w)}px">
        <span class="film">${fond}</span><span class="titre"><b>${p ? nomPrise(p) : 'Clip introuvable'}</b>${p && fois.get(m.prise) > 1 && w > 90 ? `<em>${rang.get(m.id)}</em>` : ''}${w > 200 ? `<small>${[this.court(m.fin - m.debut), cadence, m.monde?.h != null && Monde.heure(m), Monde.meteo(m)].filter(Boolean).join(', ')}</small>` : cadence && w > 60 ? `<small>${cadence === 'vitesse variable' ? icone('chrono', 14) : cadence}</small>` : ''}</span>${typeof m.vitesse === 'object' ? this.allure(m) : ''}</button>`;
    };
    large.style.width = W + 'px';
    large.innerHTML = `
      <div class="t-regle" id="t-regle"><div id="t-grads"></div>
        ${FILM.reperes.map((r) => `<button class="t-rep" style="left:${this.x(r.t)}px" title="${echapper(r.nom)}" aria-label="${echapper(r.nom)}" data-act="aller" data-t="${r.t}">${icone('repere', 13)}</button>`).join('')}
      </div>
      ${PISTES.filter((p) => p.h).map((p) => `<div class="t-piste" style="height:${p.h}px">${p.id === 'clips' ? places().map((m) => bloc(m, p.h)).join('') : p.id === 'sons' ? Musique.blocs(k) : p.id === 'couches' ? Pistes.blocs(k) : p.id === 'plans' ? FILM.cameras.map((c) => Cameras.bloc(c, this.x(c.t), k)).join('') : p.id === 'lumieres' ? FILM.lumieres.map((c) => Lumieres.bloc(c, lumieres.get(c.id), this.x(c.t), k)).join('') : p.id === 'vfx' ? FILM.vfx.map((c) => Vfx.bloc(c, vfx.get(c.id), this.x(c.t), k)).join('') : p.id === 'effets' ? FILM.effets.map((e) => Effets.bloc(e, rangees.get(e.id), this.x(e.t), k)).join('') : ''}</div>`).join('')}
      ${vide ? `<p class="t-vide">${PRISES.length ? 'Clique sur un de tes clips, à gauche, pour le poser ici et le lire.' : 'Enregistre d’abord un clip en jeu : il apparaîtra à gauche, prêt à poser ici.'}</p>` : `<canvas id="t-basses"></canvas><div class="t-tete" id="t-tete" style="transform:translateX(${this.x(S.t)}px)"></div>`}`;
    const reglette = document.getElementById('t-zoom');
    if (document.activeElement !== reglette) reglette.value = Math.log(k / this.plein()) / Math.log(this.fort()) * 100;
    remplir(reglette);
    this.gradue = ''; this.carte();
  },


  /** Les graduations de la partie visible, et un peu autour : jusqu'à une par image. */
  graduer() {
    const d = document.getElementById('t-defile'), e = document.getElementById('t-grads');
    if (!d || !e) return;
    const D = this.long(), k = this.pps(), f = ips(), large = Math.max(400, d.clientWidth), page = Math.floor(d.scrollLeft / large), cle = `${page} ${large} ${k} ${D} ${f}`;
    if (cle === this.gradue) return;
    this.gradue = cle;
    // En images sous la demi-seconde : chaque trait tombe sur une vraie image.
    const n = [1, 2, 5, 10, 15, 20, 30].find((x) => x < f / 2 && (x / f) * k >= 68), pas = n ? n / f : [0.5, 1, 2, 5, 10, 30].find((p) => p * k >= 68) || 60;
    const traits = n && n < 5 ? n : 5, fin = Math.min(D, ((page + 2) * large) / k);
    let s = '';
    for (let i = Math.max(0, Math.floor(((page - 1) * large) / k / pas)); i * pas <= fin + 1e-6; i++) {
      const t = i * pas;
      s += `<span class="grad" style="left:${this.x(t)}px">${pas < 1 ? this.code(t).slice(3) : this.code(t).slice(0, 5)}</span>`;
      for (let j = 1; j < traits; j++) if (t + (j * pas) / traits < D) s += `<i style="left:${this.x(t + (j * pas) / traits)}px"></i>`;
    }
    e.innerHTML = s;
  },

  // ------------------------------------------------------------ le film en entier, sous les pistes : le cadre dit ce que l'on voit
  carte() {
    const c = document.getElementById('t-carte'), D = this.long();
    if (!c) return;
    const trait = (x, d, l) => `<i class="${l}" style="left:${(x / D) * 100}%;width:${Math.max(0.25, (d / D) * 100)}%"></i>`;
    c.innerHTML = `${places().map((m) => trait(m.debut, m.fin - m.debut, 'm')).join('')}${FILM.couches.flatMap((x) => Pistes.bouts(x)).map((x) => trait(x.t, x.d, 'p')).join('')}${FILM.cameras.map((x) => trait(x.t, x.d, 'c')).join('')}${FILM.lumieres.map((x) => trait(x.t, x.d, 'l')).join('')}${FILM.vfx.map((x) => trait(x.t, x.d, 'v')).join('')}${FILM.effets.map((x) => trait(x.t, x.d, 'e')).join('')}<b id="t-ici"></b><div class="t-cadre" id="t-cadre"><u data-bord="g"></u><u data-bord="d"></u></div>`;
    this.cadrer();
  },
  /** Le cadre suit la vue ; la vue, en secondes : [début, longueur]. */
  vue() { const d = document.getElementById('t-defile'), k = this.pps(); return [d.scrollLeft / k, Math.min(this.long(), (d.clientWidth - this.marge * 2) / k)]; },
  cadrer() {
    this.graduer(); Musique.peindre();
    const c = document.getElementById('t-cadre');
    if (!c) return;
    const D = this.long(), [t, l] = this.vue(), tout = l >= D - 1e-3;
    c.style.left = `${tout ? 0 : (Math.min(t, D - l) / D) * 100}%`; c.style.width = `${tout ? 100 : (l / D) * 100}%`;
    c.classList.toggle('tout', tout);
    document.getElementById('t-tout').disabled = tout;
    document.getElementById('t-ici').style.left = `${(S.t / D) * 100}%`;
  },
  /** Montre L secondes à partir de T. */
  voir(t, l) {
    const D = this.long(), d = document.getElementById('t-defile'), plein = this.plein();
    const k = Math.min(plein * this.fort(), Math.max(plein, (d.clientWidth - this.marge * 2) / Math.max(0.01, l)));
    this.zoom = k <= plein * 1.002 ? null : k;
    this.dessiner();
    d.scrollLeft = Math.min(Math.max(0, t), D) * this.pps();
    this.cadrer();
  },
  /** Un geste sur la carte : le cadre se déplace, un bord change ce que l'on voit, ailleurs le cadre vient sous la souris. */
  tirerCarte(e) {
    const c = document.getElementById('t-carte'), r = c.getBoundingClientRect(), D = this.long(), d = document.getElementById('t-defile');
    const a = (ev) => ((ev.clientX - r.left) / r.width) * D, bord = e.target.dataset?.bord, court = (d.clientWidth - this.marge * 2) / (this.plein() * this.fort());
    let [t0, l0] = this.vue();
    if (!bord && !e.target.closest('.t-cadre')) { d.scrollLeft = (a(e) - l0 / 2) * this.pps(); [t0, l0] = this.vue(); }
    const x0 = a(e), fin = t0 + l0;
    c.classList.add('tire');
    glisser(e, (ev) => {
      const dx = a(ev) - x0;
      if (!bord) d.scrollLeft = (t0 + dx) * this.pps();
      else if (bord === 'd') this.voir(t0, Math.min(D - t0, Math.max(court, l0 + dx)));
      else { const t = Math.min(fin - court, Math.max(0, t0 + dx)); this.voir(t, fin - t); }
    }, () => c.classList.remove('tire'));
  },
  /** Prendre la table elle-même et la pousser : le vide des pistes, ou la molette enfoncée n'importe où. */
  pousser(e) {
    const d = document.getElementById('t-defile'), x0 = e.clientX, s0 = d.scrollLeft;
    document.body.classList.add('pousse');
    glisser(e, (ev) => { d.scrollLeft = s0 - (ev.clientX - x0); }, () => document.body.classList.remove('pousse'));
  },
  /** La souris tenue contre un bord fait avancer la table toute seule. */
  longer(ev, refaire) {
    const d = document.getElementById('t-defile'), r = d.getBoundingClientRect();
    const v = ev.clientX > r.right - 28 ? ev.clientX - r.right + 28 : ev.clientX < r.left + 28 ? ev.clientX - r.left - 28 : 0;
    cancelAnimationFrame(this.bord);
    if (!v) return;
    this.bord = requestAnimationFrame(() => {
      const s = d.scrollLeft;
      d.scrollLeft += Math.max(-26, Math.min(26, v * 0.45));
      if (d.scrollLeft !== s) refaire(ev);
    });
  },

  /** La courbe de vitesse sur le morceau, au temps du film. */
  allure(m) {
    const n = Math.min(160, Math.ceil((m.fin - m.debut) * this.pps() / 6)) || 1;
    let d = '';
    for (let i = 0; i <= n; i++) d += `${i ? 'L' : 'M'}${((i / n) * 100).toFixed(2)} ${((1 - LOG(Vitesse.a(m, Vitesse.prise(m, ((m.fin - m.debut) * i) / n)))) * 50).toFixed(1)}`;
    return `<svg class="t-allure" viewBox="0 0 100 100" preserveAspectRatio="none" aria-hidden="true"><path class="une" d="M0 50H100"/><path d="${d}"/></svg>`;
  },
  /** La durée du film, écrite à côté du temps. */
  majDuree() { const e = $('#t-duree'); if (e) e.textContent = `sur ${this.code(duree())}`; Plein.ecrire(); },
  /** Une piste grandit avec ce qu'on y empile. */
  hauteurs() { for (const p of PISTES) { const e = $(`[data-piste=${p.id}]`); if (e) e.style.height = p.h + 'px'; } document.querySelectorAll('.t-couche').forEach((e) => { e.style.height = Pistes.HAUT + 'px'; }); },

  /** Place la tête de lecture à l'écran, sans rien demander au jeu. */
  montrer(t) {
    const avant = morceauA(S.t)?.id;
    S.t = Math.min(duree(), Math.max(0, t));
    const code = document.getElementById('t-code'), tete = document.getElementById('t-tete');
    if (code) code.textContent = this.code(S.t);
    if (tete) tete.style.transform = `translateX(${this.x(S.t)}px)`;
    const ici = document.getElementById('t-ici');
    if (ici) ici.style.left = `${(S.t / this.long()) * 100}%`;
    const apres = morceauA(S.t)?.id;
    // Ce que montre le panneau de gauche dépend de l'endroit du film.
    const montre = S.outil === 'monde' ? apres : S.outil === 'effets' ? FILM.effets.filter((e) => S.t >= e.t && S.t < e.t + e.d).map((e) => e.effet).join() : '';
    if (montre !== this.ici) { this.ici = montre; if (S.editeur && !Monde.tenu && ['monde', 'effets'].includes(S.outil)) majGauche(); }
    Vitesse.battre(); Cameras.battre(); Effets.quadriller(); Plein.ecrire();
    if (avant !== apres) document.querySelectorAll('.bloc.clip').forEach((e) => e.classList.toggle('antenne', e.dataset.choix === apres));
  },
  /** Va à un moment du film, dans l'interface et dans le jeu. */
  aller(t, aimanter = false) {
    if (!FILM.morceaux.length) return;
    if (aimanter && S.aimant) {
      const bords = [0, ...FILM.reperes.map((r) => r.t), ...places().map((m) => m.fin), ...FILM.cameras.flatMap((c) => [c.t, c.t + c.d]), ...Musique.aimants()];
      const pres = bords.reduce((a, b) => (Math.abs(b - t) < Math.abs(a - t) ? b : a));
      if (Math.abs(pres - t) * this.pps() < 7) t = pres;
    }
    this.montrer(Math.round(t * ips()) / ips());
    if (!aimanter) this.garderEnVue();
    S.suite = null;
    // Le morceau choisi suit la tête de lecture : ce que l'on règle à droite est ce que l'on voit.
    const la = morceauA(S.t).id;
    if (S.choix && S.choix !== la && !Monde.tenu) { S.choix = la; Vitesse.vise = null; majFiche(); this.dessiner(); }
    Lecture.suivre(); Cameras.suivre();
  },
  /** Pendant la lecture, garde la tête à l'écran. */
  garderEnVue() {
    const d = document.getElementById('t-defile'), x = this.x(S.t);
    if (d && (x < d.scrollLeft + 8 || x > d.scrollLeft + d.clientWidth - 30)) d.scrollLeft = x - (x < d.scrollLeft + 8 && !Lecture.joue ? d.clientWidth - 90 : 60);
  },
  /** SOUS : l'endroit de l'écran qui ne doit pas bouger (la souris) ; sans lui, on zoome sur la tête de lecture. */
  zoomer(sens, valeur, sous) {
    const plein = this.plein(), fort = Math.log(this.fort()), d = document.getElementById('t-defile');
    const px = sous == null ? 0 : sous - d.getBoundingClientRect().left, t = sous == null ? S.t : (d.scrollLeft + px - this.marge) / this.pps();
    const v = valeur ?? Math.min(100, Math.max(0, Math.log(this.pps() / plein) / fort * 100 + sens * (sous == null ? 14 : 7)));
    this.zoom = v < 0.5 ? null : plein * Math.exp(fort * v / 100);
    this.dessiner();
    d.scrollLeft = this.x(t) - (sous == null ? d.clientWidth / 2 : px);
    this.cadrer();
  },
  brancher(racine) {
    racine.addEventListener('pointerdown', (e) => {
      if (e.button !== 0 || !e.target.closest('#t-regle') || e.target.closest('.t-rep')) return;
      const large = document.getElementById('t-large');
      const suivre = (ev) => { this.aller((ev.clientX - large.getBoundingClientRect().left - this.marge) / this.pps(), true); this.longer(ev, suivre); };
      this.aller((e.clientX - large.getBoundingClientRect().left - this.marge) / this.pps(), true);
      glisser(e, suivre, () => cancelAnimationFrame(this.bord));
    });
    racine.addEventListener('pointerdown', (e) => {
      if (e.target.closest?.('#t-carte')) { if (e.button === 0) this.tirerCarte(e); return; }
      if (!e.target.closest?.('#t-defile') || (e.button !== 1 && (e.button !== 0 || e.target.closest('button, .bloc, #t-regle, .t-tete')))) return;
      e.stopImmediatePropagation();
      this.pousser(e);
    }, true);
    racine.addEventListener('pointerover', (e) => { if (!this.tient) this.guider(!!e.target.closest?.('.t-barre [data-act=couper]')); });
    racine.addEventListener('dblclick', (e) => { if (e.target.closest?.('#t-carte')) this.voir(0, this.long()); });
    racine.addEventListener('scroll', (e) => { if (e.target.id === 't-defile') this.cadrer(); }, true);
    racine.addEventListener('wheel', (e) => {
      const d = e.target.closest('#t-defile, #t-carte') && document.getElementById('t-defile');
      if (!d) return;
      e.preventDefault();
      if (e.ctrlKey) this.zoomer(e.deltaY < 0 ? 1 : -1, null, e.target.closest('#t-carte') ? undefined : e.clientX);
      else d.scrollLeft += (e.deltaY || e.deltaX) * (e.shiftKey ? 3 : 1);
    }, { passive: false });
    racine.addEventListener('input', (e) => { if (e.target.id === 't-zoom') this.zoomer(0, +e.target.value); });
  },
};
