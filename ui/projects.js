// Les projets : chaque film a son fichier dans mods\vicecut\projets, écrit tout seul peu après chaque changement. La page garde aussi
// le film ouvert (film_data.js) : si le jeu s'arrête d'un coup, la copie la plus récente des deux est reprise au retour.
const SANS_TITRE = 'Film sans titre';
const Projets = {
  liste: [],        // les films lus sur le disque ; celui qui est ouvert y est dans son dernier état écrit
  lus: false,       // la liste est arrivée au moins une fois
  ecrit: '',        // le dernier état envoyé au disque
  rate: false,      // le disque a refusé la dernière écriture
  attente: null,

  neuf: (nom = SANS_TITRE) => ({ id: nouveau('p'), nom, morceaux: [], reperes: [], effets: [], cameras: [], lumieres: [], vfx: [], couches: [], feux: [], sons: [], voix: 100, format: '16:9', ips: '60', t: 0, modifie: Date.now(), dosage: 2, appui: 0 }),
  /** Un film où rien n'a été fait ne laisse pas de fichier derrière lui. */
  vierge: (f) => !f.morceaux.length && !f.reperes.length && !f.effets.length && !f.cameras?.length && !f.lumieres?.length && !f.vfx?.length && !f.sons?.length && /^Film sans titre( \d+)?$/.test(f.nom),
  tous() { return [FILM, ...this.liste.filter((f) => f.id !== FILM.id).sort((a, b) => b.modifie - a.modifie)]; },
  nomLibre(nom) {
    const pris = new Set(this.tous().map((f) => f.nom));
    for (let n = 1; ; n++) { const x = n > 1 ? `${nom} ${n}` : nom; if (!pris.has(x)) return x; }
  },
  /** Les autres projets qui se servent de ce clip. */
  avec: (prise) => Projets.tous().slice(1).filter((f) => f.morceaux.some((m) => m.prise === prise) || f.couches?.some((c) => c.prise === prise)),

  // ------------------------------------------------------------ le disque
  prevoir() { clearTimeout(this.attente); this.attente = setTimeout(() => this.ecrire(), 500); },
  ecrire() {
    clearTimeout(this.attente);
    if (!this.lus) return;  // la liste d'abord : elle peut contenir plus récent
    FILM.t = S.t;
    const texte = JSON.stringify(FILM), i = this.liste.findIndex((f) => f.id === FILM.id);
    localStorage.setItem('film', texte);
    if (texte === this.ecrit || (i < 0 && this.vierge(FILM))) return;
    this.ecrit = texte;
    this.liste.splice(i < 0 ? this.liste.length : i, 1, JSON.parse(texte));
    this.disque.garder(FILM.id, texte);
  },
  disque: {
    garder(id, texte) {
      if (hote.reel) return hote.envoyer({ t: 'projetGarder', id, texte });
      const d = this.essai(); d[id] = texte; localStorage.setItem('projets-essai', JSON.stringify(d));
    },
    supprimer(id) {
      if (hote.reel) return hote.envoyer({ t: 'projetSupprimer', id });
      const d = this.essai(); delete d[id]; localStorage.setItem('projets-essai', JSON.stringify(d));
      annoncer('Projet supprimé.', 'bien');
    },
    demander() {
      if (hote.reel) return hote.envoyer({ t: 'projets' });
      Projets.recevoir(Object.entries(this.essai()).map(([id, texte]) => ({ id, texte })));
    },
    essai: () => JSON.parse(localStorage.getItem('projets-essai') || '{}'),
  },
  /** Ce qui est sur le disque. Au premier passage, le film ouvert et son fichier sont mis d'accord. */
  recevoir(fichiers) {
    this.liste = fichiers.flatMap(({ id, texte }) => {
      try { const f = JSON.parse(texte); return Array.isArray(f.morceaux) ? [{ ...this.neuf(), ...filmAncien(f), id, modifie: +f.modifie || 0 }] : []; } catch { return []; }
    });
    if (!this.lus) {
      this.lus = true;
      const sien = this.liste.find((f) => f.id === FILM.id), dernier = this.tous()[1];
      if (sien && sien.modifie > (FILM.modifie || 0)) this.charger(sien, false);
      else if (!sien && this.vierge(FILM) && dernier) this.charger(dernier, false);
      else { FILM.modifie ||= Date.now(); this.ecrire(); }  // un film d'avant les projets n'avait pas de date
    }
    this.redessiner();
  },
  /** La réponse du disque après une écriture. */
  repondre(m) {
    if (!m.ok) { this.ecrit = ''; if (!this.rate) annoncer('Le projet n’a pas pu être écrit sur le disque. ViceCut le garde et réessaiera au prochain changement.'); }
    this.rate = !m.ok; this.etiquette();
  },

  // ------------------------------------------------------------ les gestes
  /** Met ce film sur la table de montage. `montrer` : l'éditeur est ouvert, le jeu montre son image. */
  charger(f, montrer = true) {
    if (Lecture.joue) Lecture.lire();
    if (Scene.montre) Scene.montrer(null);
    Cameras.lacher();
    for (const c of Object.keys(FILM)) delete FILM[c];
    Object.assign(FILM, this.neuf(), JSON.parse(JSON.stringify(f)));
    passe.length = futur.length = 0;
    this.ecrit = JSON.stringify(FILM);
    localStorage.setItem('film', this.ecrit);
    S.choix = S.effet = S.couche = S.son = S.suite = Temps.zoom = Vitesse.vise = null;
    S.t = Math.min(FILM.t || 0, duree());
    majFilm(montrer && S.editeur);
  },
  ouvrir(id) {
    if (id === FILM.id) return;
    this.ecrire();
    const f = this.liste.find((x) => x.id === id);
    if (!f) return;
    this.charger(f);
    annoncer(`« ${FILM.nom} » est ouvert.`, 'bien');
  },
  nouveau() {
    this.ecrire();
    if (!this.vierge(FILM)) this.charger(this.neuf(this.nomLibre(SANS_TITRE)));
    const c = $('#nom-film'); c?.focus(); c?.select();
  },
  dupliquer(id) {
    this.ecrire();
    const f = this.tous().find((x) => x.id === id);
    if (!f) return;
    const copie = { ...JSON.parse(JSON.stringify(f)), id: nouveau('p'), nom: this.nomLibre(`${f.nom.slice(0, 66)} (copie)`), modifie: Date.now() };
    this.liste.push(copie);
    this.disque.garder(copie.id, JSON.stringify(copie));
    this.redessiner(); annoncer(`Copie créée : « ${copie.nom} ».`, 'bien');
  },
  supprimer(id) {
    clearTimeout(this.attente);
    const ouvert = id === FILM.id, ecrit = this.liste.some((f) => f.id === id);
    if (ouvert) this.charger(this.tous()[1] || this.neuf());
    this.liste = this.liste.filter((f) => f.id !== id);
    if (ecrit) this.disque.supprimer(id);
    this.redessiner();
  },

  // ------------------------------------------------------------ l'affichage
  /** Sans toucher au nom que l'on est en train d'écrire. */
  redessiner() { if (S.editeur && S.outil === 'projet' && document.activeElement?.id !== 'nom-film') majGauche(); this.etiquette(); },
  etiquette() {
    const e = $('#etat-projet');
    if (e) { e.textContent = this.rate ? 'Pas écrit sur le disque' : 'Gardé automatiquement'; e.classList.toggle('rate', this.rate); }
  },
  quand(t) {
    const d = new Date(t), h = `${d.getHours()} h ${String(d.getMinutes()).padStart(2, '0')}`, jour = (x) => x.toDateString();
    const hier = new Date(); hier.setDate(hier.getDate() - 1);
    return jour(d) === jour(new Date()) ? `aujourd’hui à ${h}` : jour(d) === jour(hier) ? `hier à ${h}` : `${d.getDate()} ${MOIS[d.getMonth()]}${d.getFullYear() === new Date().getFullYear() ? '' : ` ${d.getFullYear()}`} à ${h}`;
  },
  image(f) {
    const p = f.morceaux.map((m) => prise(m.prise)).find(Boolean);
    return p ? imagePrise(p) : `<span class="sans-image">${icone('film', 20)}</span>`;
  },
  carte(f) {
    const ouvert = f.id === FILM.id, perdus = new Set(f.morceaux.filter((m) => !prise(m.prise)).map((m) => m.prise)).size;
    const outil = (ic, nom, act) => `<button class="bt nu" title="${nom}" aria-label="${nom}" data-act="${act}" data-valeur="${f.id}">${icone(ic, 16)}</button>`;
    return `<li class="fichier ${ouvert ? 'ouvert' : ''}"><button data-act="ouvrirProjet" data-valeur="${f.id}" ${ouvert ? 'aria-current="true"' : `title="Ouvrir « ${echapper(f.nom)} »"`}>
      <span class="vue">${this.image(f)}</span><span class="mots"><b data-brut ${ouvert ? 'id="nom-carte"' : ''}>${echapper(f.nom)}</b>
      <small>${ouvert ? '<em>Ouvert</em>, ' : ''}${Temps.court(f.morceaux.reduce((s, m) => s + Vitesse.duree(m), 0))}, ${f.morceaux.length} morceau${f.morceaux.length > 1 ? 'x' : ''}</small>
      <small class="${perdus ? 'perdu' : ''}">${perdus ? `${perdus} clip${perdus > 1 ? 's' : ''} introuvable${perdus > 1 ? 's' : ''}` : `Modifié ${this.quand(f.modifie)}`}</small></span></button>
      <span class="f-outils">${outil('copie', 'Dupliquer ce projet', 'dupliquerProjet')}${outil('poubelle', 'Supprimer ce projet', 'supprimerProjet')}</span></li>`;
  },
  panneau: () => ['Gardés à chaque changement', `
    <label class="champ"><span>Nom du projet ouvert</span><input type="text" id="nom-film" value="${echapper(FILM.nom)}" spellcheck="false" maxlength="80"></label>
    <h3>Format de l’image${info('21:9 et 32:9 : les formats ultrawide des moniteurs. 21:9 : 2560 × 1080, 3440 × 1440, 5120 × 2160 ; 32:9 : 3840 × 1080, 5120 × 1440, 7680 × 2160.')}</h3><div class="formats">${segments('Format', FORMATS, FILM.format, 'data-act="format"')}</div>
    <h3>Tes projets</h3>
    <button class="bt large" data-act="nouveauProjet">${icone('ajouter')}Nouveau projet</button>
    <ul class="fichiers">${Projets.tous().map((f) => Projets.carte(f)).join('')}</ul>`],
  /** La question posée avant de supprimer un projet. */
  question(f) {
    return `<header class="p-tete"><div><h2 id="f-titre">Supprimer « ${echapper(f.nom)} » ?</h2></div></header>
      <div class="f-corps"><div id="f-texte"><p>Le montage va dans la corbeille de Windows. Les clips enregistrés restent dans le panneau Clips.</p></div>
      <div class="f-choix"><button class="bt" id="f-garder" data-act="feuille" data-valeur="">Garder le projet</button><button class="bt danger" data-act="confirmerProjet">${icone('poubelle')}Supprimer le projet</button></div></div>`;
  },
};
