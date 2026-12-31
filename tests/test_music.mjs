// La musique du film : les basses gardées, le calage des coupes et des caméras, les coupes à chaque basse, et l'ordre donné à l'export. Sans navigateur.
// node tests/test_music.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';
const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {}, dits = [];
const decor = { localStorage: { getItem: () => null, setItem: rien }, console, Date, Math, performance, atob, btoa, Uint8Array, devicePixelRatio: 1, setTimeout, clearTimeout, setInterval: rien, requestAnimationFrame: rien, addEventListener: rien,
  document: { querySelector: () => null, getElementById: () => null, querySelectorAll: () => [] }, etat: { l: 2560, h: 1440 }, hote: { reel: false, envoyer: rien }, Projets: { prevoir: rien }, $: () => null, S: { t: 0, bascules: {}, onglets: {}, replis: [] },
  PRISES: [{ nom: 'A', duree: 60 }, { nom: 'B', duree: 60 }], majFilm: rien, majAnnuler: rien, majFiche: rien, majGauche: rien, tailles: rien, cadrer: rien, garder: rien, annoncer: (m) => dits.push(m), Scene: {}, icone: () => '', navigator: { userAgent: '' }, innerWidth: 1, innerHeight: 1 };
decor.window = decor.globalThis = decor;
vm.createContext(decor);
const tout = ['film_data', 'speed', 'timeline', 'panels', 'effects', 'cameras', 'lights', 'vfx', 'world', 'clip_sound', 'music', 'playback'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n');
vm.runInContext(tout + '\nLecture.suivre = Lecture.regler = () => {}; Temps.dessiner = Temps.hauteurs = () => {}; Cameras.redessiner = () => {};\n;x = { FILM, Musique, Lecture, Vitesse, Cameras, FausseMusique, places, duree, passe, reprendreFilm, futur };', decor);
const { FILM, Musique, Vitesse, places, duree, passe, reprendreFilm, futur } = decor.x, S = decor.S;
let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit && ` : ${dit}`}`); };
const pres = (a, b, e = 1e-6) => Math.abs(a - b) < e, copie = (x) => JSON.parse(JSON.stringify(x));

FILM.ips = '60';
FILM.morceaux = [{ id: 'z', prise: 'A', de: 0, a: 50 }];
Musique.banque = [{ f: 'demo', nom: 'x', duree: 60 }]; Musique.poser('demo'); Musique.temps();
await new Promise((r) => setTimeout(r, 50));
const s = FILM.sons[0], B0 = Musique.temps();
voir('ses basses arrivent, sur des images entières', B0.length > 90 && B0.every((t) => pres(t * 60, Math.round(t * 60), 1e-6)), `${B0.length}`);
s.sens = 100; voir('plus sensible : les faibles aussi', Musique.temps().length > B0.length); s.sens = 60;
s.un = 2; const demi = Musique.temps(); s.phase = 1; const autre = Musique.temps();
voir('une sur deux, puis l’autre moitié', demi.length + autre.length === B0.length && !demi.some((t) => autre.includes(t))); s.un = 1; s.phase = 0;
s.t = 3; s.de = 10; s.d = 5;
voir('déplacée et rognée : ses basses la suivent', Musique.basses(s).every((b) => b.t >= 2.999 && b.t < 8) && Musique.basses(s).length > 8);
Object.assign(s, { t: 0, de: 0, d: 60 });
{
  // Les marques : masquées, retirées une à une, posées à la main, toutes supprimées, retrouvées.
  const n = Musique.temps().length; S.son = s.id; S.bascules = {};
  Musique.montrer(false); voir('masquées : plus d’aimant, mais elles restent', !Musique.aimants().length && Musique.temps().length === n); Musique.montrer(true);
  voir('  remontrées : l’aimant revient', Musique.aimants().length === n);
  const b = Musique.temps()[4]; Musique.marquer(b); voir('retirer une basse', Musique.temps().length === n - 1 && !Musique.temps().includes(b));
  Musique.marquer(25.5); voir('en poser une dans le silence', Musique.temps().some((t) => pres(t, 25.5)) && Musique.temps().length === n);
  s.un = 2; voir('  « 1 sur 2 » garde celles posées à la main', Musique.temps().some((t) => pres(t, 25.5))); s.un = 1;
  s.t = 2; s.de = 1; voir('  elle suit la musique', Musique.basses(s).some((x) => x.main && pres(x.t, 26.5))); s.t = 0; s.de = 0;
  Musique.marquer(25.5); voir('  la reprendre au même endroit la retire', !s.marques.length);
  Musique.montrer(false); Musique.marquer(26); voir('en poser une les remontre', Musique.montrees());
  passe.length = 0; Musique.effacer(); voir('tout supprimer', !Musique.temps().length && passe.length === 1);
  dits.length = 0; Musique.aller(1); voir('  et on dit comment en remettre', /main/.test(dits.at(-1)));
  Musique.marquer(3); Musique.marquer(7); voir('  puis les siennes seules', Musique.temps().join() === '3,7');
  Musique.retrouver(); voir('retrouver les basses, sans perdre les siennes', Musique.temps().length >= n && s.marques.length === 2);
  const Lj = decor.x.Lecture; Object.assign(Musique, { ctx: { currentTime: 10, outputLatency: 0.05 }, cale: { t: 26.6, quand: 10, allure: 1 } }); Lj.joue = true;
  Musique.marquer(); voir('battre la mesure : à l’instant entendu', s.marques.some((t) => pres(t, 26.55, 0.01)));
  const k = s.marques.length; Musique.marquer(); voir('  deux fois au même instant : une seule', s.marques.length === k); Lj.joue = false; Musique.cale = null; Musique.ctx = null;
  delete s.marques; delete s.otees; delete s.auto; S.son = null; dits.length = 0;
}

const poser = () => {
  FILM.morceaux = [{ id: 'a', prise: 'A', de: 2, a: 5.13 }, { id: 'b', prise: 'A', de: 5.13, a: 9 }, { id: 'c', prise: 'A', de: 20, a: 23.3, vitesse: 0.5 }, { id: 'd', prise: 'B', de: 0, a: 7.77 }, { id: 'e', prise: 'A', de: 55, a: 60 }, { id: 'f', prise: 'B', de: 30, a: 34 }];
  const l = places(), cam = (id, t, fin) => ({ id, nom: id, type: 'fixe', t, d: fin - t, points: [{ t: 0, tc: 0 }, { t: 1, tc: 1 }] });
  FILM.cameras = [cam('k1', 0, 1.3), cam('k2', 1.3, l[0].fin), cam('k3', l[1].debut, l[1].fin), cam('k4', l[2].debut + 0.8, l[3].debut + 2.2)];
  FILM.effets = [{ id: 'e1', effet: 'f1', t: l[3].debut, d: l[3].fin - l[3].debut, force: 1 }]; FILM.reperes = [{ t: l[2].debut + 1, nom: 'r' }]; FILM.lumieres = []; FILM.vfx = [];
};
const surBasse = (t) => B0.some((b) => pres(b, t, 1e-4));
poser();
const l0 = places(), avantCaler = copie(FILM.morceaux), rep = Vitesse.instant(l0[2], FILM.reperes[0].t);
passe.length = 0; Musique.caler();
const l = places();
voir('chaque coupe est sur une basse, sauf celle d’un silence', l.slice(0, -1).every((m) => surBasse(m.fin) || (m.fin > 24 && m.fin < 28)), dits.at(-1));
voir('  pas plus loin que la plus proche', pres(l[0].fin, B0.reduce((a, b) => (Math.abs(b - l0[0].fin) < Math.abs(a - l0[0].fin) ? b : a)), 1e-6));
voir('  une simple coupe reste sans saut d’image', pres(l[0].a, l[1].de) && l[1].a !== undefined);
voir('  un clip déjà joué jusqu’au bout se raccourcit au lieu de déborder', l[4].a <= 60 && l.every((m) => m.a <= 60 + 1e-9 && m.a > m.de));
voir('  les débuts des autres morceaux n’ont pas bougé', l[2].de === 20 && l[3].de === 0 && l[5].de === 30);
const c = FILM.cameras, fixes = [0, ...l.map((m) => m.fin)], bon = (t) => surBasse(t) || fixes.some((f) => pres(f, t, 1e-4));
voir('chaque bord de caméra est sur une basse ou une coupe', c.every((k) => bon(k.t) && bon(k.t + k.d)), c.map((k) => `${k.t.toFixed(2)}-${(k.t + k.d).toFixed(2)}`).join(' '));
voir('  celles qui se touchaient se touchent encore, sans se recouvrir', pres(c[0].t + c[0].d, c[1].t) && pres(c[1].t + c[1].d, c[2].t) && c.every((k, i) => !i || k.t >= c[i - 1].t + c[i - 1].d - 1e-6));
voir('  l’effet couvre toujours son morceau', pres(FILM.effets[0].t, l[3].debut) && pres(FILM.effets[0].t + FILM.effets[0].d, l[3].fin));
voir('  le repère montre toujours la même image', pres(Vitesse.instant(l[2], FILM.reperes[0].t), rep, 1e-6));
Musique.caler(); voir('déjà calé : rien ne change, rien à annuler', passe.length === 1 && /déjà/.test(dits.at(-1)), dits.at(-1));
reprendreFilm(passe, futur); voir('« Annuler » rend tout', JSON.stringify(FILM.morceaux) === JSON.stringify(avantCaler) && FILM.sons.length === 1);

poser(); const D = duree(); S.son = s.id; Musique.couperClips();
voir('couper les clips : à chaque basse, sans changer la durée', pres(duree(), D, 1e-6) && B0.filter((b) => b < D - 0.06 && !l0.some((m) => Math.abs(m.fin - b) < 0.06)).every((b) => places().some((m) => pres(m.fin, b, 1e-4))), dits.at(-1));
poser(); FILM.cameras = [FILM.cameras[2]]; const k0 = copie(FILM.cameras[0]); Musique.couperCameras();
voir('couper les caméras : bout à bout, même mouvement', FILM.cameras.length > 3 && FILM.cameras.every((k, i, q) => !i || pres(k.t, q[i - 1].t + q[i - 1].d)) && FILM.cameras.every((k) => pres(k.t + k.points[1].t, k0.t + 1)) && pres(FILM.cameras.at(-1).t + FILM.cameras.at(-1).d, k0.t + k0.d), FILM.cameras.map((k) => k.nom).slice(0, 3).join(' / '));
S.son = s.id; S.t = 4; Musique.couperIci(); const [x, y] = FILM.sons;
voir('couper la musique : la suite reprend au même instant', pres(x.d, 4) && y.t === 4 && y.de === 4 && pres(y.d, 56));
Object.assign(x, { force: 0.5, entree: 1 }); FILM.voix = 40;
voir('l’ordre de l’export', Musique.ordre(1.5) === `musique 1.5 0.4 demo,0,0,4,0.5,1,0 demo,4,4,${+(duree() - 4).toFixed(5)},0.8,0,0`, Musique.ordre(1.5));
// ---- la lecture : un jeu qui donne sa place dix fois par seconde à 15 ms près, dérive d'un millième, et met du temps à sauter à chaque coupe
let clair = 1000; decor.performance.now = () => clair;
const joues = [], param = () => ({ value: 1, setValueAtTime() {}, linearRampToValueAtTime() {}, setTargetAtTime() {}, cancelScheduledValues() {} });
const ctx = { state: 'running', get currentTime() { return clair / 1000; }, createGain: () => ({ gain: param(), connect: rien }), createBufferSource: () => { const x = { playbackRate: param(), connect: rien, start: (q, de) => joues.push([q, de]), stop: rien }; return x; } };
let h = 7; const hasard = () => (h = (h * 16807) % 2147483647) / 2147483647;
for (const delai of [40, 130, 260]) {
  Object.assign(Musique, { ctx, volume: ctx.createGain(), cale: null, ecart: 0, saut: 0.1, tenue: 0 }); Musique.voies.clear(); Musique.tampons.set('demo', {});
  FILM.morceaux = [{ id: 'z', prise: 'A', de: 0, a: 59 }]; FILM.sons = [{ ...copie(s), id: 's9', t: 0, de: 0, d: 60 }]; joues.length = 0;
  let film = 0, base = 0, recu = clair, bloque = 0, coupe = 3, pire = 0, coupes = 0, pireApres = 0, depuis = 9;
  for (let i = 0; i < 144 * 40; i++) {
    clair += 1000 / 144; const dt = 1.001 / 144;
    if (clair < bloque) Musique.attendre();
    else {
      film += dt; depuis += dt;
      if (clair - recu > 100 + hasard() * 20) { recu = clair; base = film + (hasard() - 0.5) * 0.03; }
      const vu = base + (clair - recu) / 1000;
      Musique.suivre(vu);
      const e = Math.abs(Musique.position() - film); if (depuis > 1.5 && coupes > 2) pire = Math.max(pire, e); else if (coupes > 2) pireApres = Math.max(pireApres, e);
      if (film >= coupe) { film = coupe + Musique.saut; base = film; coupe += 3; coupes++; depuis = 0; Musique.tenir(); bloque = clair + delai * (0.9 + 0.2 * hasard()); recu = bloque; }
    }
  }
  voir(`un jeu qui met ${delai} ms à sauter : la musique traverse les coupes et reste sur l’image`, joues.length <= (delai > 200 ? 2 : 1) && pire < 0.035 && pireApres < 0.06, `${coupes} coupes, ${joues.length - 1} reprise, écart ${(pire * 1000).toFixed(0)} ms, juste après une coupe ${(pireApres * 1000).toFixed(0)} ms`);
}
clair += 1000; Musique.attendre(); voir('un chargement plus long : elle se tait et attend l’image', !Musique.sonne());
console.log(rates ? `${rates} RATE` : 'tout va bien'); process.exit(rates);
