// Les effets sur les sons : assourdi, au téléphone, en écho… Ce fichier tourne dans la carte son de la page (AudioWorklet), sur les musiques du film. Le même
// calcul, au chiffre près, est dans core/audio_effects.h pour le son des clips et pour l'export : l'un ne change pas sans l'autre (tests/test_audio_effects.mjs).
const HZ = 48000, PAS = 64, TAU = Math.PI * 2;
const PEIGNES = [1214, 1293, 1389, 1476, 1547, 1622, 1694, 1760], PASSES = [605, 480, 371, 245], LARGE = 25, ECHO = 16320, ONDE = 1024;
/** Ce que fait chaque effet à la force F, de 0 à 1 : son rang est celui de TIMBRES (effects.js). */
function recette(quoi, f) {
  const r = { hp: 0, lp: 0, graves: 0, gain: 1, sature: 0, mono: 0, onde: 0, echo: 0, retour: 0, salle: 0 }, vers = (a, b) => a * (b / a) ** f;
  if (quoi === 1) { r.lp = vers(16000, 260); r.gain = 1 + 0.25 * f; }                                                            // assourdi
  else if (quoi === 2) { r.lp = vers(12000, 420); r.onde = 110 * f; r.salle = 0.3 * f; r.gain = 1 + 0.2 * f; }                    // sous l'eau
  else if (quoi === 3) { r.hp = vers(20, 180); r.lp = vers(16000, 1500); r.salle = 0.4 * f; r.gain = 1 - 0.5 * f; }               // au loin
  else if (quoi === 4) { r.hp = vers(20, 420); r.lp = vers(16000, 3000); r.sature = 0.55 * f; r.mono = f; }                       // téléphone
  else if (quoi === 5) { r.hp = vers(20, 240); r.lp = vers(16000, 4600); r.sature = f; r.mono = f; r.gain = 1 - 0.15 * f; }       // vieille radio
  else if (quoi === 6) { r.echo = 0.65 * f; r.retour = 0.2 + 0.4 * f; }                                                           // écho
  else if (quoi === 7) r.salle = 0.75 * f;                                                                                        // grande salle
  else if (quoi === 8) { r.graves = 14 * f; r.gain = 1 - 0.3 * f; }                                                               // basses
  return r;
}
/** Un filtre du second ordre, et ce qu'il garde pour chaque oreille. */
class Filtre {
  constructor() { this.k = [1, 0, 0, 0, 0]; this.z = [0, 0, 0, 0]; }
  regler(genre, f, q) {
    const w = (TAU * Math.min(f, 20000)) / HZ, c = Math.cos(w), a = Math.sin(w) / (2 * q), n = 1 + a, k = genre ? 1 + c : 1 - c;
    this.k = [k / 2 / n, (genre ? -k : k) / n, k / 2 / n, (-2 * c) / n, (1 - a) / n];
  }
  etagere(f, db) {
    const A = 10 ** (db / 40), w = (TAU * f) / HZ, c = Math.cos(w), b = Math.SQRT2 * Math.sqrt(A) * Math.sin(w), n = A + 1 + (A - 1) * c + b;
    this.k = [(A * (A + 1 - (A - 1) * c + b)) / n, (2 * A * (A - 1 - (A + 1) * c)) / n, (A * (A + 1 - (A - 1) * c - b)) / n, (-2 * (A - 1 + (A + 1) * c)) / n, (A + 1 + (A - 1) * c - b) / n];
  }
  passer(x, o) {
    const k = this.k, z = this.z, i = o * 2, y = k[0] * x + z[i];
    z[i] = k[1] * x - k[3] * y + z[i + 1]; z[i + 1] = k[2] * x - k[4] * y;
    return y;
  }
}
class Chaine {
  constructor() { this.quoi = 0; this.m = 0; this.f = -1; }
  vider() {
    this.hp = [new Filtre(), new Filtre()]; this.lp = [new Filtre(), new Filtre()]; this.graves = new Filtre();
    this.onde = [new Float64Array(ONDE), new Float64Array(ONDE)]; this.io = 0; this.phase = 0;
    this.echo = [new Float64Array(ECHO), new Float64Array(ECHO)]; this.ie = 0; this.doux = [0, 0];
    this.peignes = [0, 1].map((o) => PEIGNES.map((n) => ({ t: new Float64Array(n + o * LARGE), i: 0, z: 0 })));
    this.passes = [0, 1].map((o) => PASSES.map((n) => ({ t: new Float64Array(n + o * LARGE), i: 0 })));
    this.f = -1;
  }
  regler(f) {
    if (Math.abs(f - this.f) < 1e-5) return;
    this.f = f;
    const r = this.r = recette(this.quoi, f);
    if (r.hp) { this.hp[0].regler(1, r.hp, 0.5412); this.hp[1].regler(1, r.hp, 1.3066); }
    if (r.lp) { this.lp[0].regler(0, r.lp, 0.5412); this.lp[1].regler(0, r.lp, 1.3066); }
    if (this.quoi === 8) this.graves.etagere(110, r.graves);
  }
  /** N trames au plus PAS, sur place. QUOI à la force F ; 0, ou un autre effet : celui d'avant finit en un centième de seconde. */
  passer(G, D, de, n, quoi, f) {
    if (quoi !== this.quoi && this.m <= 0) { this.quoi = quoi; if (quoi) this.vider(); }
    if (!this.quoi) return;
    const reste = quoi === this.quoi, vers = reste ? 1 / 480 : -1 / 480;
    if (reste || this.f < 0) this.regler(f);
    const r = this.r;
    for (let i = de; i < de + n; i++) {
      this.m = Math.min(1, Math.max(0, this.m + vers));
      const x = [G[i], D[i]], y = [x[0], x[1]], c = (x[0] + x[1]) / 2;
      let salle = 0;
      if (r.onde) this.phase += TAU * 0.6 / HZ;
      for (let o = 0; o < 2; o++) {
        let v = y[o] + (c - y[o]) * r.mono;
        if (this.quoi === 2) {
          const t = this.onde[o]; t[this.io] = v;
          const p = this.io - 240 - r.onde * (0.7 * Math.sin(this.phase + o * 0.9) + 0.3 * Math.sin(this.phase * 2.7)) + ONDE, e = Math.floor(p), w = p - e;
          v = t[e % ONDE] * (1 - w) + t[(e + 1) % ONDE] * w;
        }
        if (r.hp) v = this.hp[1].passer(this.hp[0].passer(v, o), o);
        if (r.lp) v = this.lp[1].passer(this.lp[0].passer(v, o), o);
        if (this.quoi === 8) v = this.graves.passer(v, o);
        if (r.sature) { const k = 1 + 7 * r.sature; v = Math.tanh(k * v) / k ** 0.65; }
        y[o] = v; salle += v;
      }
      if (this.quoi === 6) {
        const g = this.echo[0][this.ie], d = this.echo[1][this.ie];
        this.doux[0] += (g - this.doux[0]) * 0.45; this.doux[1] += (d - this.doux[1]) * 0.45;
        // Il passe d'une oreille à l'autre.
        this.echo[0][this.ie] = y[0] + this.doux[1] * r.retour; this.echo[1][this.ie] = y[1] + this.doux[0] * r.retour;
        this.ie = (this.ie + 1) % ECHO; y[0] += g * r.echo; y[1] += d * r.echo;
      }
      if (r.salle) for (let o = 0; o < 2; o++) {
        let s = 0;
        for (const p of this.peignes[o]) { const v = p.t[p.i]; p.z = v * 0.65 + p.z * 0.35; p.t[p.i] = salle * 0.02 + p.z * 0.89; p.i = (p.i + 1) % p.t.length; s += v; }
        for (const p of this.passes[o]) { const v = p.t[p.i]; p.t[p.i] = s + v * 0.5; p.i = (p.i + 1) % p.t.length; s = v - s; }
        y[o] = y[o] * (1 - 0.45 * r.salle) + s * 2.2 * r.salle;
      }
      if (this.quoi === 2) this.io = (this.io + 1) % ONDE;
      G[i] = x[0] + (y[0] * r.gain - x[0]) * this.m; D[i] = x[1] + (y[1] * r.gain - x[1]) * this.m;
    }
  }
}
/** Tous les effets qui portent sur un même son, l'un après l'autre. Une zone : [quoi, t, d, force, entrée, sortie], en secondes du film. */
class Zones {
  constructor() { this.l = []; this.chaines = []; }
  static force(z, F) {
    const x = F - z[1], reste = z[2] - x;
    if (x < 0 || reste <= 0) return -1;
    const k = Math.max(0, Math.min(1, z[4] ? x / z[4] : 1, z[5] ? reste / z[5] : 1));
    return z[3] * k * k * (3 - 2 * k);
  }
  /** F : l'instant du film de la première trame ; négatif : on ne joue pas. */
  passer(G, D, n, F) {
    for (let de = 0; de < n; de += PAS) {
      const m = Math.min(PAS, n - de);
      for (let i = 0; i < Math.max(this.l.length, this.chaines.length); i++) {
        const f = i < this.l.length && F >= 0 ? Zones.force(this.l[i], F + de / HZ) : -1;
        if (f < 0 && !this.chaines[i]) continue;
        const c = this.chaines[i] ??= new Chaine();
        c.passer(G, D, de, m, f < 0 ? 0 : this.l[i][0], Math.max(0, f));
        if (f < 0 && c.m <= 0) this.chaines[i] = null;
      }
    }
  }
}
if (globalThis.registerProcessor) registerProcessor('timbre', class extends AudioWorkletProcessor {
  constructor() {
    super(); this.z = new Zones(); this.cale = null;
    this.port.onmessage = ({ data }) => { if (data.zones) this.z.l = data.zones; if ('cale' in data) this.cale = data.cale; };
  }
  process([e], [s]) {
    if (!s[1]) return true;
    if (e.length) { s[0].set(e[0]); s[1].set(e[1] || e[0]); }
    const c = this.cale;
    this.z.passer(s[0], s[1], s[0].length, c ? Math.max(0, c.t + (currentTime - c.quand) * c.allure) : -1);
    return true;
  }
});
