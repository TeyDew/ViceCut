// L'écran d'attente. À l'ouverture de l'éditeur, le jeu met la partie en cours de côté et remet la scène du clip en place derrière lui ; à la fermeture, il
// ramène le joueur là où il était. Rien de tout cela ne se voit. En passant d'un clip à un autre, seule l'image est couverte : le montage reste sous la main.
const Voile = {
  quoi: null,      // null, 'entree', 'clip' ou 'sortie'
  neuf: true,      // l'éditeur vient de s'ouvrir : le prochain clip se charge derrière un écran entier
  part: 0, garde: 0,
  la() { return this.quoi === 'entree' || this.quoi === 'sortie'; },

  /** Un clip s'ouvre dans le jeu. */
  entrer() {
    if (this.quoi === 'sortie' || S.rendu === 'cours') return;
    const plein = this.neuf || this.quoi === 'entree';
    this.neuf = false;
    this.montrer(plein ? 'entree' : 'clip', 'Chargement du clip', 45000, () => this.lever());
  },
  /** Le bouton pour quitter : le jeu d'abord, la fenêtre ensuite. */
  sortir() {
    if (this.la()) return;
    if (!Lecture.demandee || S.rendu === 'cours') return toutFermer();
    finirRenommer(true); Projets.ecrire(); Export.quitter(); S.feuille = null; S.menu = false; dessinerFeuille(); dessinerMenu();
    this.montrer('sortie', 'Retour dans ta partie', 15000, () => toutFermer());
    // Une fois l'écran dessiné : la scène se défait derrière lui.
    requestAnimationFrame(() => requestAnimationFrame(() => {
      Lecture.arreter(); Lecture.dire('sortir');
      if (!hote.reel) setTimeout(() => this.revenu(), 900);
    }));
  },
  revenu() { if (this.quoi === 'sortie') toutFermer(); },

  montrer(quoi, texte, auPlus, apres) {
    const v = $('#patience'), deja = this.quoi === quoi && !v.hidden;
    this.quoi = quoi; this.part = 0;
    v.className = quoi;
    // Déjà à l'écran : le logo continue son mouvement au lieu de repartir du début.
    if (deja) { $('#patience p').textContent = Langue.dire(texte); $('#patience b').style.width = '0'; }
    else v.innerHTML = `<div class="v-corps">${quoi === 'clip' ? '' : logoVivant(380)}<p>${texte}</p><i class="v-barre"><b></b></i></div>`;
    v.hidden = false; this.placer();
    v.toggleAttribute('data-sans', quoi !== 'entree' && quoi !== 'clip');
    clearTimeout(this.garde); this.garde = setTimeout(apres, auPlus);
  },
  /** Sur l'image seulement, quand le montage reste visible. */
  placer() {
    const v = $('#patience'), r = this.quoi === 'clip' && $('#image')?.getBoundingClientRect();
    Object.assign(v.style, r ? { left: r.left + 'px', top: r.top + 'px', width: r.width + 'px', height: r.height + 'px' } : { left: '', top: '', width: '', height: '' });
  },
  /** Ce que dit le jeu, dix fois par seconde. */
  suivre(m) {
    if (this.quoi !== 'entree' && this.quoi !== 'clip') return;
    if (m.prete) return this.lever();
    this.part = Math.max(this.part, m.charge || 0);
    $('#patience p').textContent = Langue.dire('Remise en place de la scène');
    $('#patience b').style.width = this.part + '%';
  },
  lever() {
    clearTimeout(this.garde);
    if (!this.quoi) return;
    this.quoi = null; $('#patience').hidden = true;
  },
};
// Rien n'arrive à la page tant que l'écran la couvre.
for (const t of ['keydown', 'keyup']) addEventListener(t, (e) => { if (Voile.la()) { e.preventDefault(); e.stopImmediatePropagation(); } }, true);
