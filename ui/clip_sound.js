// Le son des clips quand le mod ne peut pas le jouer lui-même : celui de l'enregistrement (prises\<nom>.wav), qui suit la lecture.
const Son = {
  ctx: null, volume: null,
  gardes: new Map(),   // nom -> son décodé, ou null s'il ne se lit pas ; les trois derniers clips
  enCours: null,       // { nom, source, gain, m, film, quand, prevu } : le morceau M en est à FILM secondes au moment « quand » (horloge du son)
  ecart: 0,            // écart moyen avec le jeu, en secondes
  mod: false,          // le mod joue le son du film lui-même, entendu depuis la caméra (core/film_audio.h) : ici, plus rien à faire

  preparer(nom) {
    if (this.mod || !nom || this.gardes.has(nom) || !prise(nom)?.son) return;
    this.ctx ??= new AudioContext({ latencyHint: 'interactive', sampleRate: 48000 });
    if (!this.volume) { this.volume = this.ctx.createGain(); this.volume.connect(this.ctx.destination); this.regler(); Musique.brancherTimbre(this.ctx, this.volume).then((n) => { this.timbre = n; }); }
    this.gardes.set(nom, undefined);
    fetch(`https://prises.example/${nom}.wav`).then((r) => { if (!r.ok) throw r.status; return r.arrayBuffer(); })
      .then((o) => this.ctx.decodeAudioData(o)).then((s) => {
        if (this.mod) return;
        this.gardes.set(nom, s);
        hote.envoyer({ t: 'log', m: `son de ${nom} prêt : ${s.duration.toFixed(2)} s` });
        for (const n of this.gardes.keys()) { if (this.gardes.size <= 3) break; if (n !== nom && n !== this.enCours?.nom) this.gardes.delete(n); }
      }, (e) => { this.gardes.set(nom, null); hote.envoyer({ t: 'log', m: `son de ${nom} illisible : ${e}` }); });
  },
  oublier(nom) { if (this.enCours?.nom === nom) this.arreter(); this.gardes.delete(nom); },
  parMod(oui) { this.mod = oui; if (oui) { this.arreter(); this.gardes.clear(); this.regler(); } },
  regler() { hote.envoyer({ t: 'muet', oui: S.muet }); Musique.muet(); Musique.niveler(true); },
  niveler() { if (this.volume) this.volume.gain.setTargetAtTime(S.muet ? 0 : FILM.voix / 100, this.ctx.currentTime, 0.015); },
  position() { const c = this.enCours; return c ? Vitesse.prise(c.m, c.film + this.ctx.currentTime - c.quand) : 0; },
  /** Le son est à l'instant A du morceau M, et suivra sa vitesse. */
  ancrer(m, a) {
    const c = this.enCours, r = c.source.playbackRate, t = this.ctx.currentTime;
    Object.assign(c, { m, film: Vitesse.film(m, a), quand: t, prevu: 0 });
    r.cancelScheduledValues(t); r.setValueAtTime(Vitesse.a(m, a), t);
    this.timbre?.port.postMessage({ zones: Effets.timbres('clips'), cale: { t: S.t, quand: t, allure: 1 } });
  },
  /** La courbe est donnée d'avance à la carte son : attendre chaque image de l'écran la mettrait en retard dans les montées. */
  prevoir() {
    const c = this.enCours;
    if (typeof c.m.vitesse !== 'object') return;
    for (const loin = this.ctx.currentTime - c.quand + 1; c.prevu < loin;) {
      c.prevu += 0.04;
      c.source.playbackRate.linearRampToValueAtTime(Vitesse.a(c.m, Vitesse.prise(c.m, c.film + c.prevu)), c.quand + c.prevu);
    }
  },
  partir(nom, a, m) {
    this.arreter();
    const s = this.gardes.get(nom);
    if (!s || a >= s.duration) return;
    if (this.ctx.state === 'suspended') this.ctx.resume();
    const source = this.ctx.createBufferSource(), gain = this.ctx.createGain(), quand = this.ctx.currentTime;
    source.buffer = s;
    source.connect(gain); gain.connect(this.volume);
    gain.gain.setValueAtTime(0, quand); gain.gain.linearRampToValueAtTime(1, quand + 0.012);  // sans claquement
    source.start(quand, Math.max(0, a));
    this.enCours = { nom, source, gain }; this.ecart = 0;
    this.ancrer(m, Math.max(0, a)); this.prevoir();
  },
  arreter() {
    const e = this.enCours;
    if (!e) return;
    this.enCours = null;
    const t = this.ctx.currentTime;
    e.gain.gain.cancelScheduledValues(t); e.gain.gain.setValueAtTime(e.gain.gain.value, t); e.gain.gain.linearRampToValueAtTime(0, t + 0.015);
    e.source.stop(t + 0.02);
  },
  /** À chaque image de l'écran : le jeu montre l'instant A de la prise NOM (null : rien ne se joue), dans le morceau M. Ralenti, le
   *  son descend vers le grave, accéléré, vers l'aigu, comme une bande. */
  suivre(nom, a, m = { de: 0, a: 1e9 }) {
    if (!nom || this.mod) return this.arreter();
    this.preparer(nom);
    if (this.enCours?.nom !== nom) return this.gardes.get(nom) ? this.partir(nom, a, m) : this.arreter();
    const c = this.enCours, large = Math.max(1, Vitesse.a(m, a));
    if (c.m.de !== m.de || c.m.a !== m.a || JSON.stringify(c.m.vitesse) !== JSON.stringify(m.vitesse)) this.ancrer(m, this.position());
    this.prevoir();
    // Le jeu donne sa position dix fois par seconde, à quelques centièmes près : on suit la moyenne, pas chaque nouvelle.
    const e = a - this.position();
    this.ecart += (e - this.ecart) * 0.04;
    if (Math.abs(e) > 0.3 * large || Math.abs(this.ecart) > 0.06 * large) this.partir(nom, a, m);
  },
};
