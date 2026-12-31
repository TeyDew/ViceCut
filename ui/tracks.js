// Les pistes ajoutées : le clip se rejoue dans le jeu pendant que l'on joue dedans, et ce que l'on fait est gardé à part (core/added_track.h).
// Une piste : { id, nom, sur, prise, a, de, fin, cachee } ; sur : la prise du clip ; prise : la sienne ; a : l'instant du clip où tombe son début ;
// de et fin : ce que l'on en garde, à son temps à elle (absents : tout). Elle tient au clip, pas au film : coupée, ralentie ou déplacée avec lui. Le jeu la mêle au clip en l'ouvrant, et la numérote à sa suite dans « Dans le film ».
const Pistes = {
  get HAUT() { return Temps.haut(28); }, MAX: 7,
  de: (id) => FILM.couches.find((c) => c.id === id),
  du: (clip) => FILM.couches.filter((c) => c.sur === clip),
  choisie() { return S.couche && !S.camera && !S.lumiere && !S.vfx && !S.effet ? this.de(S.couche) : undefined; },
  /** Tout ce qui a été enregistré, puis ce que l'on en garde : de, à, combien ; et l'instant du clip où elle arrive. */
  entiere: (c) => prise(c.prise)?.duree || 0,
  de0: (c) => c.de || 0,
  fin0(c) { return Math.min(c.fin ?? 1e9, this.entiere(c)); },
  duree(c) { return Math.max(0, this.fin0(c) - this.de0(c)); },
  debut(c) { return c.a + this.de0(c); },
  rogner(c, de, fin) {
    const D = this.entiere(c), r = (x) => Math.round(x * 1e4) / 1e4;
    if (de != null) { c.de = r(Math.min(this.fin0(c) - 0.2, Math.max(0, -c.a, de))); if (c.de < 0.01) delete c.de; }
    if (fin != null) { c.fin = r(Math.max(this.de0(c) + 0.2, Math.min(D, fin))); if (c.fin > D - 0.01) delete c.fin; }
  },
  /** Celles d'un clip qui ne servent pas dans ce film. */
  gardees: (clip) => PRISES.filter((p) => p.sur === clip && !FILM.couches.some((c) => c.prise === p.nom)),
  nomLibre() { for (let n = 1; ; n++) if (!FILM.couches.some((c) => c.nom === `Piste ${n}`)) return `Piste ${n}`; },

  // ------------------------------------------------------------ ce que l'on dit au jeu
  liste(l) { return l.map((c) => `${c.prise}@${c.a.toFixed(4)}${c.de || c.fin ? `@${this.de0(c).toFixed(4)}@${this.fin0(c).toFixed(4)}` : ''}`).join(' '); },
  ordre(clip) { return this.liste(this.du(clip)); },
  cachees(clip) { return String(this.du(clip).reduce((b, c, i) => b | (c.cachee ? 2 << i : 0), 0)); },

  // ------------------------------------------------------------ la numérotation de « Dans le film »
  combien: (nom) => { const p = prise(nom); return p ? p.personnes + p.vehicules + p.objets : 0; },
  /** Le premier numéro de la N-ième piste de ce clip. */
  premier(clip, n) { return this.du(clip).slice(0, n).reduce((s, c) => s + this.combien(c.prise), this.combien(clip)); },
  /** Les entrées [DE, DE + AVANT[ deviennent APRES entrées : les caméras et les lumières gardent leur sujet, ou le perdent avec lui ; les phares réglés aussi. */
  renumeroter(clip, de, avant, apres) {
    for (const c of [...FILM.cameras, ...FILM.lumieres, ...FILM.vfx]) if (c.prise === clip) for (const k of ['sujet', 'vise']) {
      if (c[k] == null || c[k] < de) continue;
      c[k] = c[k] >= de + avant ? c[k] + apres - avant : null;
      if (c[k] == null) delete c[`${k}Nom`];
    }
    const n = (x) => (x < de ? x : x >= de + avant ? x + apres - avant : null);
    for (const c of FILM.cameras) if (c.prise === clip) for (const p of c.points) {
      if (p.cadre != null) p.cadre = n(p.cadre);
      if (p.regard?.n != null) { const v = n(p.regard.n); if (v == null) delete p.regard; else p.regard = { ...p.regard, n: v }; }
    }
    const suit = (l) => l.flatMap((x) => { const v = n(x.n); return v == null ? [] : [{ ...x, n: v }]; });
    FILM.feux = FILM.feux.flatMap((x) => (x.clip === clip ? suit([x]) : [x]));
    for (const m of FILM.morceaux) if (m.prise === clip && m.feux) Feux.poser(m, suit(m.feux));
  },

  // ------------------------------------------------------------ l'enregistrement
  /** REFAIRE : la piste à recommencer. VOITURE : le numéro d'un véhicule du clip, pour conduire le même. */
  tourner({ refaire, voiture = -1 } = {}) {
    const vieille = refaire && this.de(refaire), m = vieille ? places().find((x) => x.prise === vieille.sur) : places().find((x) => x.id === S.choix) || morceauA(S.t);
    const clip = m && prise(m.prise);
    if (!clip) return annoncer('Pose d’abord un clip dans le film.');
    if (clip.version < 7) return annoncer('Ce clip est trop ancien pour recevoir une piste.');
    if (rec) return annoncer('Arrête d’abord l’enregistrement en cours.');
    const autres = this.du(clip.nom).filter((c) => c !== vieille);
    if (autres.length >= this.MAX) return annoncer(`Pas plus de ${this.MAX} pistes par clip.`);
    // De la tête de lecture à la fin de ce passage du clip. Tout près de son début, ou à sa fin : depuis le début.
    let a = vieille ? this.debut(vieille) : S.t >= m.debut && S.t < m.fin ? Vitesse.instant(m, S.t) : m.de, fin = m.a;
    if (!vieille && (a - m.de < 0.5 || m.a - a < 1)) a = m.de;
    for (const n of places().slice(places().findIndex((x) => x.id === m.id) + 1)) { if (n.prise !== m.prise || Math.abs(n.de - fin) > 0.01) break; fin = n.a; }
    if (vieille || fin - a < 1) fin = clip.duree;
    S.tournage = { clip: clip.nom, a, refaire: vieille?.id };
    const vue = autres.filter((c) => !c.cachee);
    toutFermer(false);
    Lecture.dire(`couche ${clip.nom} ${a.toFixed(4)} ${fin.toFixed(4)} ${voiture} ${this.liste(vue)}`.trim());
    dire(); garder();
    if (!hote.reel) this.essai(clip);
  },
  /** Ce que dit le jeu : la piste est enregistrée, ou l'on a renoncé. */
  recevoir({ m }) {
    const [quoi, ...reste] = m.split(' '), t = S.tournage;
    if (t && quoi !== 'fini' && quoi !== 'x') { t.phase = quoi; if (S.menu) quoi === 'compte' ? ACTIONS.fermerMenu() : dessinerMenu(); }
    if (!t || (quoi !== 'fini' && quoi !== 'x')) return;
    S.tournage = null;
    S.editeur = true; S.menu = false; dessinerMenu(); dire();  // avant de redemander le clip : le jeu ne l'ouvre que pour l'éditeur
    if (quoi === 'fini' && +reste[1] > 0.3) this.poser({ sur: t.clip, prise: reste[0], a: t.a }, t.refaire);
    else majFilm();
    dire();
    if (quoi === 'x' && reste.length) annoncer(reste.join(' '));
    else if (quoi === 'fini') annoncer(+reste[1] > 0.3 ? 'Piste ajoutée. Appuie sur Espace pour la voir avec le clip.' : 'Trop court : rien n’a été ajouté.', +reste[1] > 0.3 ? 'bien' : '');
  },
  poser(c, refaire) {
    let id = refaire;
    modifier(() => {
      const v = this.de(refaire);
      if (v) { this.renumeroter(v.sur, this.premier(v.sur, this.du(v.sur).indexOf(v)), this.combien(v.prise), this.combien(c.prise)); v.prise = c.prise; v.a = c.a; v.cachee = false; delete v.de; delete v.fin; }
      else { id = nouveau('c'); FILM.couches.push({ id, nom: this.nomLibre(), cachee: false, ...c }); }
    });
    S.choix = S.effet = null; Cameras.lacher(); S.couche = id;
    const a = this.debut(c), m = places().find((x) => x.prise === c.sur && a >= x.de - 0.01 && a < x.a);
    if (m) S.t = Vitesse.place(m, Math.max(m.de, a));
    majFilm();
  },

  // ------------------------------------------------------------ les gestes
  choisir(id) {
    if (id && Scene.montre) Scene.montrer(null);
    Cameras.lacher(); S.effet = null; if (id) S.choix = null;
    S.couche = id || null; Temps.dessiner(); majFiche(); majGauche(); garder();
  },
  changer(id, f) { modifier(() => f(this.de(id))); majFilm(); },
  montrer(id) { const c = this.de(id); if (c) { modifier(() => { c.cachee = !c.cachee; }); dessinerEditeur(); Lecture.regler(); garder(); } },
  retirer(id = S.couche) {
    const c = this.de(id);
    if (!c) return;
    modifier(() => { this.renumeroter(c.sur, this.premier(c.sur, this.du(c.sur).indexOf(c)), this.combien(c.prise), 0); FILM.couches = FILM.couches.filter((x) => x !== c); });
    S.couche = null; S.choix = morceauA(S.t)?.id || null; majFilm();
    annoncer(`${c.nom} retirée du film.${FILM.couches.some((x) => x.prise === c.prise) ? '' : ' Elle reste dans les pistes du clip.'}`);
  },
  remettre(nom) { const p = prise(nom); if (p) { this.poser({ sur: p.sur, prise: nom, a: p.a }); annoncer('Piste remise dans le film.', 'bien'); } },
  /** L'instant A, tenu dans le clip. */
  borner(c, a) { const p = prise(c.sur), d = this.de0(c); return Math.round(Math.min(p ? p.duree - 0.2 - d : a, Math.max(-d, a)) * 1e4) / 1e4; },
  /** L'instant de la piste sous la tête de lecture ; rien quand elle n'est pas sur ce clip. */
  sousLaTete(c) { const m = morceauA(S.t); return m?.prise === c.sur ? Vitesse.instant(m, S.t) - c.a : null; },
  /** Ce qui vient avant (« de ») ou après (« fin ») la tête de lecture s'en va. Rien n'est effacé : on le retrouve en tirant le bord. */
  bornerIci(quoi) {
    const c = this.choisie(), k = c && this.sousLaTete(c);
    if (!c) return;
    if (k == null || (quoi === 'de' ? k < 0 || k > this.fin0(c) - 0.2 : k < this.de0(c) + 0.2 || k > this.entiere(c))) return annoncer(`Place la tête de lecture sur ${c.nom}.`);
    this.changer(c.id, (x) => (quoi === 'de' ? this.rogner(x, k) : this.rogner(x, null, k)));
  },
  /** La piste choisie se partage à la tête de lecture ; la seconde moitié devient celle que l'on règle. */
  couperIci() {
    const c = this.choisie(), k = this.sousLaTete(c);
    if (k == null || k < this.de0(c) + 0.2 || k > this.fin0(c) - 0.2) return annoncer(`Place la tête de lecture au milieu de ${c.nom} pour la couper.`);
    if (this.du(c.sur).length >= this.MAX) return annoncer(`Pas plus de ${this.MAX} pistes par clip.`);
    const y = { ...c, id: nouveau('c'), nom: / \(suite\)$/.test(c.nom) ? c.nom : `${c.nom} (suite)` };
    modifier(() => {
      const k0 = this.premier(c.sur, this.du(c.sur).indexOf(c)), nb = this.combien(c.prise);
      this.renumeroter(c.sur, k0 + nb, 0, nb);
      const double = (l) => l.filter((x) => x.n >= k0 && x.n < k0 + nb).map((x) => ({ ...x, id: nouveau('f'), n: x.n + nb }));
      FILM.feux.push(...double(FILM.feux.filter((x) => x.clip === c.sur)));
      for (const m of FILM.morceaux) if (m.prise === c.sur && m.feux) m.feux = [...m.feux, ...double(m.feux)];  // ses phares réglés valent pour les deux
      this.rogner(y, k); this.rogner(c, null, k);
      FILM.couches.splice(FILM.couches.indexOf(c) + 1, 0, y);
    });
    S.couche = y.id; majFilm();
    annoncer(`${c.nom} est coupée en deux.`, 'bien');
  },
  decaler(sens) { const c = this.choisie(); if (c) this.changer(c.id, (x) => { x.a = this.borner(x, x.a + sens / ips()); }); },

  // ------------------------------------------------------------ sur la table de montage
  hauteur() { return FILM.couches.length ? FILM.couches.length * this.HAUT + 4 : 0; },
  noms() {
    return FILM.couches.map((c) => `<div class="t-couche ${c.cachee ? 'cachee' : ''}" style="height:${this.HAUT}px"><button class="nom" data-act="choisirPiste" data-valeur="${c.id}">${icone('personne', 15)}<span>${echapper(c.nom)}</span></button>
      <button class="bt nu petit" data-act="voirPiste" data-valeur="${c.id}" aria-pressed="${!c.cachee}" title="${c.cachee ? 'Montrer' : 'Cacher'} cette piste" aria-label="${c.cachee ? 'Montrer' : 'Cacher'} ${echapper(c.nom)}">${icone('oeil', 15)}</button></div>`).join('');
  },
  /** Où on la voit dans le film : un bout par morceau de son clip. */
  bouts(c) {
    const a = this.debut(c), f = a + (this.duree(c) || 1);
    return places().filter((m) => m.prise === c.sur && a < m.a - 1e-3 && f > m.de + 1e-3).map((m) => { const t = Vitesse.place(m, Math.max(m.de, a)); return { m, t, d: Vitesse.place(m, Math.min(m.a, f)) - t }; });
  },
  blocs(k) {
    return FILM.couches.map((c, i) => this.bouts(c).map((b) => `<button class="bloc couche ${S.couche === c.id && this.choisie() ? 'choisi' : ''} ${c.cachee ? 'cachee' : ''} ${prise(c.prise) ? '' : 'perdu'}" data-couche="${c.id}" data-morceau="${b.m.id}"
      style="top:${2 + i * this.HAUT}px;height:${this.HAUT - 2}px;left:${Temps.x(b.t)}px;width:${Math.max(3, b.d * k - 2)}px" title="${echapper(c.nom)} : glisse pour la décaler, tire un bord pour la raccourcir">${b.d * k > 34 ? icone('personne', 14) : ''}<span>${prise(c.prise) ? echapper(c.nom) : 'Fichier introuvable'}</span><u data-bord="g"></u><u data-bord="d"></u></button>`).join('')).join('');
  },
  brancher() {
    addEventListener('pointerdown', (ev) => {
      const b = ev.target.closest?.('[data-couche]');
      if (!b || ev.button !== 0) return;
      const id = b.dataset.couche, m = places().find((x) => x.id === b.dataset.morceau), bord = ev.target.dataset.bord, c0 = { ...this.de(id) }, a0 = c0.a, x0 = ev.clientX, avant = photoFilm();
      const bout = this.bouts(c0).find((x) => x.m.id === m.id), t0 = bout.t - m.debut + (bord === 'd' ? bout.d : 0);
      const tete = S.t - m.debut, colle = (t) => (S.aimant && Math.abs(tete - t) * Temps.pps() < 7 ? tete : t);
      let bouge = false;
      if (Lecture.joue) Lecture.lire();
      this.choisir(id);
      glisser(ev, (e) => {
        const c = this.de(id);
        if (!c || (!bouge && Math.abs(e.clientX - x0) < 4)) return;
        bouge = true;
        const dt = (e.clientX - x0) / Temps.pps(), v = Vitesse.duree(m), ou = t0 + dt;
        // Au temps du clip, ralenti compris ; au-delà du morceau, une seconde vaut une seconde.
        const de = (t) => (t < 0 ? m.de + t : t > v ? m.a + t - v : Vitesse.prise(m, t));
        if (bord) {
          Object.assign(c, { de: c0.de, fin: c0.fin });
          if (bord === 'g') this.rogner(c, de(colle(ou)) - c.a); else this.rogner(c, null, de(colle(ou)) - c.a);
        } else {
          c.a = this.borner(c, a0 + de(ou) - de(t0));
          if (Math.abs(c.a - a0) * Temps.pps() < 5) c.a = a0;  // elle retient sa place d'origine
        }
        Temps.dessiner(); majFiche();
      }, () => {
        const c = this.de(id);
        if (!bouge || !c || (c.a === a0 && this.de0(c) === this.de0(c0) && this.fin0(c) === this.fin0(c0))) return;
        passe.push(avant); futur.length = 0; if (passe.length > 60) passe.shift();
        garderFilm(); majFilm();
      });
    });
    addEventListener('change', (e) => { if (e.target.id === 'nom-couche') { const c = this.choisie(), nom = e.target.value.trim(); if (c && nom && nom !== c.nom) { modifier(() => { c.nom = nom; }); dessinerEditeur(); } } });
  },

  // ------------------------------------------------------------ les panneaux
  AIDE: 'Le clip se rejoue autour de toi depuis la tête de lecture, et tu joues dedans. Toi et ton véhicule êtes gardés sur une nouvelle piste ; le clip ne change pas. Tu te prépares, tu lances, puis un décompte de 3 secondes part. On passe au travers de ce qui est rejoué.',
  /** Dans la fiche du clip. */
  section(p) {
    const l = this.du(p.nom), g = this.gardees(p.nom), vieux = p.version < 7;
    return section('c-pistes', 'Pistes ajoutées', `${l.length ? `<ul class="lignes pistes">${l.map((c) => `<li><button data-act="choisirPiste" data-valeur="${c.id}">${icone('personne', 15)}<span>${echapper(c.nom)}</span><time>${Temps.court(this.duree(c))}</time></button></li>`).join('')}</ul>` : ''}
      <button class="bt large" data-act="ajouterPiste" ${vieux || l.length >= this.MAX ? 'disabled' : ''}>${icone('ajouter')}Ajouter une piste</button>${vieux ? '<p class="aide">Ce clip est trop ancien pour recevoir une piste.</p>' : ''}
      ${g.length ? `<p class="aide">Gardées, hors du film :</p><ul class="lignes pistes">${g.map((q) => `<li><button data-act="remettrePiste" data-valeur="${q.nom}" title="Remettre dans le film">${icone('ajouter', 15)}<span>${datePrise(q)}</span><time>${Temps.court(q.duree)}</time></button><button class="bt nu petit" title="Supprimer cette piste" aria-label="Supprimer cette piste" data-act="supprimerClip" data-valeur="${q.nom}">${icone('poubelle', 14)}</button></li>`).join('')}</ul>` : ''}`, this.AIDE);
  },
  fiche(c) {
    const p = prise(c.prise), clip = prise(c.sur), f = (x) => x.toFixed(2).replace('.', ',');
    return `${teteFiche({ signe: icone('personne', 18), titre: echapper(c.nom), nom: 'nom-couche', dessous: clip ? `Piste de ${nomPrise(clip)}` : 'Piste ajoutée', fermer: 'data-act="choisirPiste" data-valeur=""', actes: [['poubelle', 'Retirer du film (Suppr)', 'retirer']] })}<div class="p-corps">
      ${p ? '' : '<p class="aide tard">Le fichier de cette piste n’est plus dans le dossier des prises.</p>'}
      ${bascule('Visible', 'coucheVue', !c.cachee)}
      <div class="ligne"><span>Départ dans le clip${info('Glisse la piste sur la table de montage pour la décaler, ou une image à la fois ici.')}</span><span class="pas"><button class="bt nu petit" data-act="decalerPiste" data-valeur="-1" title="Une image plus tôt" aria-label="Une image plus tôt">${icone('imagePrec', 14)}</button><b>${f(this.debut(c))} s</b><button class="bt nu petit" data-act="decalerPiste" data-valeur="1" title="Une image plus tard" aria-label="Une image plus tard">${icone('imageSuiv', 14)}</button></span></div>
      ${p ? `<div class="deux"><button class="bt large" data-act="pisteDe" title="Enlever ce qui vient avant la tête de lecture">Commencer ici</button><button class="bt large" data-act="pisteFin" title="Enlever ce qui vient après la tête de lecture">Finir ici</button></div>
      <dl class="faits"><dt>Durée${info('Ce que tu enlèves n’est pas effacé : tire un bord de la piste sur la table de montage pour le retrouver. C la coupe en deux à la tête de lecture.')}</dt><dd>${Temps.court(this.duree(c))}${c.de || c.fin ? ` sur ${Temps.court(p.duree)}` : ''}</dd></dl>` : ''}
      <div class="deux bas"><button class="bt large" data-act="refairePiste" title="Rejouer cette piste depuis le même instant">${icone('recharger')}Refaire</button><button class="bt large" data-act="retirer">${icone('poubelle')}Retirer</button></div></div>`;
  },
  /** Dans la fiche d'un véhicule : conduire le même. */
  pour(x) {
    return x.genre !== 1 ? '' : section('o-piste', 'Conduire le même', `<button class="bt large" data-act="pisteAvec" data-valeur="${x.n}">${icone('ajouter')}Ajouter une piste avec</button>`, 'Un véhicule identique t’attend au départ. Le tien reste où il est.');
  },

  /** Hors du jeu : quelques secondes de préparation et de décompte pour de faux. */
  essai(clip) {
    setTimeout(() => {
      const nom = `2026-01-01_13-${String(10 + PRISES.length).padStart(2, '0')}-00`;
      PRISES.unshift({ nom, sur: clip.nom, a: S.tournage.a, duree: Math.min(9, clip.duree - S.tournage.a), personnes: 1, vehicules: 1, objets: 0, heure: clip.heure, version: 7, poses: 900, son: true });
      this.recevoir({ m: `fini ${nom} 9.0 1 1 0` });
    }, 600);
  },
};
