// La lecture du film dans le jeu. Le jeu ne joue qu'une prise à la fois et dit dix fois par seconde où il en est ;
// ici on passe d'un morceau du film au suivant, et la tête de lecture avance entre deux nouvelles.
const Lecture = {
  joue: false,        // l'utilisateur a demandé la lecture
  jeu: null,          // la dernière nouvelle du jeu : { nom, a, joue, prete, presents, manquants }, null si rien n'est ouvert
  recue: 0,           // quand elle est arrivée
  avec: '',           // les pistes ajoutées demandées avec elle
  demandee: null,     // la prise demandée au jeu
  numero: Math.floor(Math.random() * 1e6) * 1000,  // celui de cette ouverture : le même clip se rouvre quand ses pistes changent, et le jeu parle encore de l'ancien
  morceau: null,      // le morceau en cours de lecture
  attendu: null,      // temps demandé par un déplacement : les nouvelles d'avant ne comptent pas
  envoi: 0, reste: null,

  dire(ordre) { hote.envoyer({ t: 'lecture', ordre }); if (!hote.reel) { DecorCameras.ordre(ordre); if (ordre.startsWith('viser ')) DecorScene.viser(ordre); } },
  dits: {},           // la dernière ambiance donnée au jeu
  /** L'heure, la météo, les caméras et les effets du morceau en cours, s'ils ont changé. */
  regler() {
    Musique.timbrer();
    const m = this.demandee && places().find((x) => x.id === this.morceau);
    if (!m) return;
    for (const [cle, ordre] of [['timbres', Effets.timbres().map((z) => z.join(',')).join(';')], ['cachees', Pistes.cachees(m.prise)], ['vitesse', Vitesse.ordre(m)], ['cameras', Cameras.ordre(m)], ['voirCameras', `${+Cameras.voit()} ${Cameras.envoyes.indexOf(S.camera)}`], ['lumieres', Lumieres.ordre(m)], ['voirLumieres', Lumieres.ordreVoir()], ['artifices', Vfx.ordre(m)], ['voirArtifices', Vfx.ordreVoir()], ['gizmo', Gizmo.ordre()], ['feux', Feux.ordre(m)], ['nue', `${+!!(S.nue || S.rendu)}`], ['etiquettes', Cameras.noms()], ['guide', `${+(Cameras.guide && !this.joue && !!Cameras.choisie())}`], ['monde', Monde.ordre(m)], ['traces', (FILM.traces / 100).toFixed(2)], ['effets', Effets.ordre(m)]])
      if (this.dits[cle] !== ordre) { this.dits[cle] = ordre; this.dire(`${cle} ${ordre}`.trim()); }
  },
  /** Un nom, un point choisi ou la taille de l'image a changé. */
  nommer() { const o = Cameras.noms(); if (this.demandee && this.dits.etiquettes !== o) { this.dits.etiquettes = o; this.dire(`etiquettes ${o}`); } },
  bouton() {
    const nom = this.joue ? 'Mettre en pause (Espace)' : 'Lire (Espace)';
    for (const b of document.querySelectorAll('#t-lire, #n-lire')) {
      if (b.dataset.nom === nom) continue;  // en plein écran, appuyer réveille la barre : l'icône refaite sous la souris annulait le clic
      b.innerHTML = icone(this.joue ? 'pause' : 'lecture', 20);
      b.dataset.nom = b.title = nom; b.setAttribute('aria-label', nom);
    }
  },

  /** Montre dans le jeu l'instant de la tête de lecture (et continue de lire si la lecture est en cours). L'export donne lui-même le morceau et l'instant. */
  suivre(m = morceauA(S.t), t = m && prise(m.prise) ? Vitesse.instant(m, S.t) : 0) {
    Son.arreter();  // il repart au bon endroit dès que le jeu y est
    if (!m) return this.arreter();
    if (!prise(m.prise)) { this.joue = false; this.bouton(); return annoncer('Le fichier de ce clip n’existe plus.'); }
    const avec = Pistes.ordre(m.prise), change = this.demandee !== m.prise || this.avec !== avec;
    this.morceau = m.id;
    this.attendu = { t, quand: performance.now() };
    if (change) {
      if (this.demandee === m.prise) Cameras.retenir(); else Cameras.garde = null;
      if (this.avec !== avec || Pistes.du(m.prise).length) Scene.oublier(m.prise);  // la liste a changé avec les pistes
      this.demandee = m.prise; this.avec = avec; this.jeu = null; Scene.clipChange(); Cameras.oublier();
      this.dire(`ouvrir ${m.prise} ${t.toFixed(4)} ${this.joue ? 1 : 0} #${++this.numero} ${avec}`.trim());
      this.dits = { monde: '', effets: '', vitesse: '' }; this.regler();
      if (!hote.reel) Decor.ouvrir(m.prise, t, this.joue);
      Voile.entrer();
      return majVue();
    }
    this.regler();
    // En glissant la tête, une vingtaine d'ordres par seconde suffit ; le dernier part toujours.
    clearTimeout(this.reste);
    const partir = () => { this.envoi = performance.now(); this.dire(`aller ${t.toFixed(4)}`); if (!hote.reel) Decor.a = t; };
    const attente = 50 - (performance.now() - this.envoi);
    if (attente <= 0) partir(); else this.reste = setTimeout(partir, attente);
  },
  lire() {
    if (!FILM.morceaux.length) return;
    this.joue = !this.joue;
    if (this.joue) {
      Cameras.demande = null;
      if (Cameras.pilote) Cameras.sortir();
      if (S.t >= duree() - 0.02) Temps.montrer(0);
      this.suivre();
    }
    if (!this.joue) Son.arreter(), this.arrete = true;  // la tête ira là où le jeu s'est vraiment arrêté (nouvelle)
    this.dire(this.joue ? 'jouer' : 'pause');
    if (!hote.reel) Decor.joue = this.joue;
    this.regler(); this.bouton(); majVue(); Cameras.arret();
  },
  /** Plus rien à montrer : le jeu revient comme il était. */
  arreter() {
    this.joue = false; this.demandee = this.jeu = this.morceau = this.attendu = null;
    clearTimeout(this.reste); Scene.clipChange(); Cameras.oublier();
    Musique.liberer();
    this.dire('fermer');
    if (!hote.reel) Decor.nom = null;
    this.bouton(); majVue();
  },
  /** Ce que dit le jeu. */
  nouvelle(m) {
    if (m.retour) return Voile.revenu();
    if (m.numero != null && m.numero !== this.numero) return;
    if (m.raison) {
      this.joue = false; this.demandee = this.jeu = this.attendu = null;
      annoncer(m.raison[0].toUpperCase() + m.raison.slice(1) + '.'); this.bouton(); Voile.lever();
      return majVue();
    }
    if (!m.ouverte) { if (this.jeu) { this.jeu = null; this.demandee = null; this.joue = false; this.bouton(); Cameras.oublier(); majVue(); } return; }
    if (m.nom !== this.demandee) return;
    const avant = this.jeu;
    this.jeu = m; this.recue = performance.now(); Voile.suivre(m);
    if (this.attendu && (Math.abs(m.a - this.attendu.t) < 0.35 * Math.max(1, this.vite()) || this.recue - this.attendu.quand > 1500)) this.attendu = null;
    if (this.arrete && !m.joue) {
      const q = !this.joue && !this.attendu && m.prete && places().find((x) => x.id === this.morceau);
      this.arrete = false;
      if (q && m.a >= q.de && m.a <= q.a) Temps.montrer(Vitesse.place(q, m.a));
    }
    if (!avant || avant.prete !== m.prete || (!m.prete && avant.charge !== m.charge) || avant.manquants !== m.manquants || avant.proches !== m.proches || avant.presents !== m.presents) majVue();
    if (m.prete && Cameras.garde) Cameras.retrouver();
  },
  /** La vitesse à cet instant de la lecture. */
  vite() { const m = this.jeu && places().find((x) => x.id === this.morceau); return m ? Vitesse.a(m, this.jeu.a) : 1; },
  /** L'instant de la prise à cette image : la dernière nouvelle du jeu, et le temps passé depuis. */
  ici(m) {
    const j = this.jeu, d = j.joue ? Math.min(0.3, (performance.now() - this.recue) / 1000) : 0;
    return !d ? j.a : m ? Vitesse.prise(m, Vitesse.film(m, j.a) + d) : j.a + d;
  },
  /** À chaque image de l'écran. */
  avancer() {
    const j = this.jeu, m = j && places().find((x) => x.id === this.morceau);
    if (this.joue && j?.joue && j.prete && !this.attendu) Son.suivre(j.nom, this.ici(m), m);
    else { Son.arreter(); Son.preparer(this.demandee); if (this.demandee) Musique.preparer(); if (this.joue) Musique.attendre(); else Musique.arreter(); }
    if (this.joue && this.jeu?.prete && !this.attendu) {
      if (!m) return this.suivre();
      const a = this.ici(m);
      if (a >= m.a - 0.004) return this.suivant(m);
      const t = Vitesse.place(m, a);
      Musique.suivre(t);
      if (t > S.t || S.t - t > 0.3) { Temps.montrer(t); Temps.garderEnVue(); }
    }
  },
  suivant(m) {
    const l = places(), n = l[l.findIndex((x) => x.id === m.id) + 1];
    if (n && n.prise === m.prise && Math.abs(n.de - m.a) < 0.01) { this.morceau = n.id; this.regler(); return Temps.montrer(n.debut); }  // simple coupe : rien à demander
    if (n) {
      // Dans le même clip, la musique continue : l'image reprend là où elle en sera.
      const suit = n.prise === m.prise && Musique.sonne();
      Temps.montrer(n.debut + (suit ? Math.min(Musique.saut, (n.fin - n.debut) / 2) : 0)); if (suit) Musique.tenir();
      this.suivre(); return this.dire('jouer');
    }
    if (S.boucle) { Temps.montrer(0); this.suivre(); this.dire('jouer'); if (!hote.reel) Decor.joue = true; return; }
    Temps.montrer(duree());
    this.joue = false; this.dire('pause'); this.regler(); this.bouton(); majVue(); Cameras.arret();
    if (!hote.reel) Decor.joue = false;
  },
};
requestAnimationFrame(function image() { requestAnimationFrame(image); Lecture.avancer(); });  // pas tout de suite : app.js n'est pas encore lu

// Hors du jeu (dans un navigateur) : une fausse prise qui avance, pour essayer l'interface.
const Decor = { nom: null, a: 0, joue: false, ouvertA: 0, ouvrir(nom, a, joue) { Object.assign(this, { nom, a, joue, ouvertA: performance.now() }); } };
if (!hote.reel) setInterval(() => {
  if (!Decor.nom) return;
  const p = prise(Decor.nom), m = places().find((x) => x.id === Lecture.morceau);
  if (Decor.joue) Decor.a = Math.min(p.duree, m ? Vitesse.prise(m, Vitesse.film(m, Decor.a) + 0.1) : Decor.a + 0.1);
  Lecture.nouvelle({ ouverte: true, nom: Decor.nom, a: Decor.a, joue: Decor.joue && Decor.a < p.duree, prete: Decor.a >= 0 && performance.now() - Decor.ouvertA > 900, charge: Math.min(100, Math.round((performance.now() - Decor.ouvertA) / 9)), presents: 62, manquants: 3, proches: 1, numero: Lecture.numero });
}, 100);
