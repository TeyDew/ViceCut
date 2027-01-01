// Le plan d'un export : quelle image montre quel instant de quel clip, sans trou ni doublon, et les tailles de chaque format. Sans navigateur : les vrais
// fichiers de ui/ tournent dans un décor de quelques lignes.  node tests/test_export.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {};
const decor = { localStorage: { getItem: () => null, setItem: rien }, console, Date, Math, performance, setTimeout, clearTimeout, setInterval: rien, requestAnimationFrame: rien, addEventListener: rien,
  document: { querySelector: () => null, getElementById: () => null }, etat: { l: 2560, h: 1440 }, hote: { reel: true, envoyer: rien }, Projets: { prevoir: rien }, $: () => null, cadrer: rien, S: {}, PRISES: [], Langue: { dire: (x) => x, nom: (x) => x } };
vm.createContext(decor);
const tout = ['film_data', 'speed', 'world', 'export'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n');
vm.runInContext(tout + '\n;globalThis.x = { FILM, Export, exportAncien, Vitesse, places, duree, raccord, FORMATS };', decor);
const { FILM, Export, exportAncien, Vitesse, places, duree, raccord, FORMATS } = decor.x;

let rates = 0;
const voir = (nom, oui, dit = '') => { if (!oui) rates++; console.log(`${oui ? 'ok  ' : 'RATE'} ${nom}${dit && ` : ${dit}`}`); };
const pres = (a, b, e = 1e-6) => Math.abs(a - b) < e;

// ---- les bords : le vide de quelques millisecondes entre deux caméras se ferme, le vrai trou reste
FILM.morceaux = [{ id: 'a', prise: 'A', de: 0, a: 20 }];
FILM.cameras = [{ t: 0, d: 3.5 }, { t: 3.5, d: 2.9959 }, { t: 6.5, d: 2 }, { t: 9, d: 10.98 }];
voir('deux caméras à 4 ms l’une de l’autre se touchent', raccord(FILM.cameras[1]) === 6.5 && raccord(FILM.cameras[0]) === 3.5);
voir('  une demi-seconde sans caméra reste sans caméra', raccord(FILM.cameras[2]) === 8.5);
voir('  à 20 ms de la fin du morceau, la caméra va jusqu’au bout', raccord(FILM.cameras[3]) === 20);
voir('  un effet qui finit juste avant la coupe finit avec elle, ou au suivant', raccord({ t: 1, d: 5.49 }) === 6.5 && raccord({ t: 1, d: 5.49 }, [{ t: 6.495 }]) === 6.495);
FILM.cameras = [];

// ---- un film : deux morceaux qui se suivent dans le même clip, un trou, un ralenti, puis un autre clip
const film = (ips) => {
  FILM.ips = String(ips); Export.passage = null;
  FILM.morceaux = [{ id: 'a', prise: 'A', de: 2, a: 5 }, { id: 'b', prise: 'A', de: 5, a: 7.5 }, { id: 'c', prise: 'A', de: 9, a: 10, vitesse: 0.25 }, { id: 'd', prise: 'B', de: 0, a: 1.31 }];
};
for (const ips of [24, 30, 60, 120, 144]) {
  film(ips);
  const p = Export.plan(), n = p.reduce((s, x) => s + x.t.length, 0), l = places();
  voir(`${ips} images par seconde : le compte y est`, n === Export.nombre() && pres(n / ips, duree(), 1 / ips), `${n} images pour ${duree().toFixed(2)} s`);
  voir('  quatre étapes, la deuxième continue la première', p.map((x) => +x.suite).join('') === '0100' && p[1].chauffe.length === 1 && pres(p[1].chauffe[0], p[0].t.at(-1)));
  let i = 0, juste = true, avance = true;
  for (const x of p) for (const [k, t] of x.t.entries()) {
    const f = i++ / ips, m = l.find((y) => f < y.fin - 0.002) || l.at(-1);
    juste &&= m.id === x.m.id && pres(t, Vitesse.instant(m, f), 1e-5);
    avance &&= !k || t > x.t[k - 1];
  }
  voir('  chaque image montre l’instant que montre l’éditeur, et avance toujours', juste && avance);
  voir('  au ralenti, un quart de pas par image', p[2].t.slice(1).every((t, k) => pres(t - p[2].t[k], 0.25 / ips, 1e-5)));
  voir('  avant chaque clip, la scène vit et finit un pas avant', [0, 2, 3].every((j) => { const c = p[j].chauffe, v = Vitesse.a(p[j].m, p[j].t[0]); return c.length >= 60 && c.every((t, k) => t >= 0 && (!k || t >= c[k - 1])) && (p[j].t[0] === 0 ? c.at(-1) === 0 : pres(p[j].t[0] - c.at(-1), v / ips, 1e-5)); }));
  const lu = p[2].t.map((t) => +(+t.toFixed(6))); voir('  écrits en six chiffres, les pas restent égaux', lu.slice(1).every((t, k) => pres(t - lu[k], 0.25 / ips, 2.1e-6)));
}
film(60); Export.passage = [2.9, 3.2];
{ const p = Export.plan(); voir('un passage à cheval sur une coupe', p.length === 2 && p[0].t.length === 6 && p[1].t.length === 12 && pres(p[0].t[0], 4.9) && pres(p[1].t[0], 5), `${p[0].t.length} + ${p[1].t.length} images`); }
Export.passage = null;
FILM.morceaux[1].monde = { h: 12, mn: 0, ref: 0 };
{ const p = Export.plan(); voir('une coupe qui change l’heure se rejoue avec son élan', !p[1].suite && p[1].chauffe.length >= 60 && pres(p[1].t[0] - p[1].chauffe.at(-1), 1 / 60, 1e-5)); }

// ---- les tailles
voir('les formats ultrawide sont proposés au projet et à l’export', FORMATS.includes('21:9') && FORMATS.includes('32:9') && FORMATS.includes('2,39:1'));
const tailles = { '16:9': ['1920 × 1080', '2560 × 1440', '3840 × 2160'], '21:9': ['2560 × 1080', '3440 × 1440', '5120 × 2160'], '32:9': ['3840 × 1080', '5120 × 1440', '7680 × 2160'], '2,39:1': ['1920 × 804', '2560 × 1072', '3840 × 1608'], '4:3': ['1440 × 1080', '1920 × 1440', '2880 × 2160'], '9:16': ['1080 × 1920', '1440 × 2560', '2160 × 3840'] };
for (const [f, veut] of Object.entries(tailles)) {
  FILM.format = f;
  const a = ['1080p', '1440p', '4K'].map((r) => Export.taille(r)), [x, y] = f.replace(',', '.').split(':').map(Number);
  // Le 21:9 suit les tailles usuelles des moniteurs (2,37 / 2,39 selon la hauteur), pas le rapport 2,333 de l'étiquette.
  const rapport = f === '21:9' ? a.every(([l, h], i) => Math.abs(l / h - [2560 / 1080, 3440 / 1440, 5120 / 2160][i]) < 1e-9 && l % 8 === 0 && h % 8 === 0) : a.every(([l, h]) => Math.abs(l / h / (x / y) - 1) < 0.002);
  voir(`${f}`, a.map((t) => Export.fois(t)).join() === veut.join() && a.every(([l, h]) => l % 4 === 0 && h % 2 === 0) && rapport, a.map((t) => Export.fois(t)).join(', '));
}
for (const [f, veut] of [['16:9', '1080 × 1920'], ['21:9', '1080 × 2560'], ['32:9', '1080 × 3840'], ['2,39:1', '804 × 1920'], ['4:3', '1080 × 1440'], ['9:16', '1080 × 1920']]) {
  FILM.format = f; Object.assign(Export.reglages, { res: '1080p', couchee: true });
  voir(`${f} sur le côté`, Export.fois(Export.fichier()) === veut && Export.couchee() === (f !== '9:16') && Export.fichier().every((x) => x % 2 === 0), Export.fois(Export.fichier()));
}
Object.assign(Export.reglages, { res: '4K', couchee: false }); FILM.format = '16:9'; voir('à l’endroit, rien ne change', Export.fois(Export.fichier()) === '3840 × 2160');
const prises = (f, l, h) => { FILM.format = f; Export.ecran = [l, h]; return ['1080p', '1440p', '4K'].map((r) => Export.prises(r)).join(''); };
voir('un jeu en 1440p compose la 4K en 2 × 2, et 9:16 en 3 × 3', prises('16:9', 2560, 1440) === '112' && prises('4:3', 2560, 1440) === '112' && prises('2,39:1', 2560, 1440) === '112' && prises('9:16', 2560, 1440) === '223');
voir('un jeu en 4K la donne d’un seul tenant', prises('16:9', 3840, 2160) === '111' && prises('4:3', 3840, 2160) === '111');
voir('l’ultrawide : un jeu en 1440p le compose en 2 × 2, le 32:9 en 4K en 3 × 3', prises('21:9', 2560, 1440) === '122' && prises('32:9', 2560, 1440) === '223');
voir('  un jeu en 4K donne le 21:9 d’un tenant jusqu’en 1440p', prises('21:9', 3840, 2160) === '112' && prises('32:9', 3840, 2160) === '122');
voir('  un moniteur 2560 × 1080 donne le 21:9 1080p d’un seul tenant', prises('21:9', 2560, 1080) === '122' && Export.prises('1080p') === 1);
{
  const avant = { ...Export.reglages }; FILM.ips = '60';
  FILM.format = '32:9'; Object.assign(Export.reglages, { res: '1440p', codec: '' });
  voir('le 32:9 en 1440p ne se code qu’en H.265', Export.codecs().join() === 'H.265' && Export.codec() === 'H.265');
  FILM.format = '21:9'; Object.assign(Export.reglages, { res: '4K', codec: '' });
  voir('le 21:9 en 4K non plus', Export.codecs().join() === 'H.265' && Export.codec() === 'H.265');
  Object.assign(Export.reglages, { res: '1440p', codec: '' });
  voir('le 21:9 en 1440p accepte encore le H.264', Export.codecs().join() === 'H.265,H.264' && Export.codec() === 'H.264');
  const h264 = (f, res, ips) => { FILM.format = f; FILM.ips = ips; Export.reglages.res = res; return Export.codecs().includes('H.264'); };
  voir('le H.264 s’arrête au niveau 5.2', ['120', '144'].every((i) => !h264('21:9', '1440p', i)) && h264('32:9', '1080p', '120') && !h264('32:9', '1080p', '144'));
  voir('  rien ne change pour les anciens formats', ['16:9', '2,39:1', '4:3', '9:16'].every((f) => ['24', '30', '60', '120', '144'].every((i) => ['1080p', '1440p'].every((r) => h264(f, r, i)) && h264(f, '4K', i) === +i <= 60)));
  FILM.ips = '60'; FILM.format = '16:9'; Object.assign(Export.reglages, avant);
}

{
  const garde = (f, l, h) => { FILM.format = f; Export.ecran = [l, h]; Export.reglages.res = '1440p'; return Export.hauteurGardee(); };
  voir('la part de la hauteur du jeu gardée', garde('16:9', 2560, 1440) === 100 && garde('9:16', 2560, 1440) === 100 && garde('21:9', 2560, 1440) === 74 && garde('32:9', 2560, 1440) === 50 && garde('21:9', 3440, 1440) === 100 && garde('32:9', 5120, 1440) === 100);
  Object.assign(Export.reglages, { res: '4K' }); FILM.format = '16:9'; Export.ecran = [2560, 1440];
}

// ---- le flou de mouvement : l'obturateur ouvert juste le temps demandé, sous tous les décalages, et jamais plus que ce que le cœur sait tenir
{
  FILM.format = '16:9'; Export.ecran = [2560, 1440]; const avant = { ...Export.reglages }, MAX = Export.INSTANTS;
  const regle = (o) => { for (const c of ['angle', 'force']) delete Export.reglages[c]; Object.assign(Export.reglages, { flou: true, instants: null, angle: o.force == null ? 180 : null }, o); };
  const ouvert = (p, k) => (p.ouvert < 1 ? p.ouvert / k : p.expo / p.sous / k), instants = (l) => { const r = []; for (let n = 8; n <= 256; n += 8) if (n >= 4 * l) r.push(n); return r; };
  regle({ flou: false }); voir('sans flou, comme avant', Export.poses().sous === 0 && Export.parImage() === 16, Export.ordrePoses(Export.poses()).join(' | '));
  regle({ angle: 0 }); voir('0° : pas de flou, le même rendu que sans', Export.poses().sous === 0 && Export.parImage() === 16);
  for (const [k, a, veut] of [[24, 180, 48], [24, 360, 24], [60, 180, 120], [144, 90, 576]]) { FILM.ips = String(k); regle({ angle: a }); voir(`${a}° à ${k} images/s : 1/${veut} s`, Math.abs(ouvert(Export.poses(), k) * veut - 1) < 0.001 && Export.angle() === a); }
  const TOUS = [['1080p', [2560, 1440]], ['4K', [2560, 1440]], ['4K', [1920, 1080]], ['4K', [1280, 720]], ['4K', [1000, 562]]];
  for (const [res, ecran] of TOUS) for (const qualite of Export.QUALITES) {
    let juste = true, plein = true, tient = true, dit = ''; Export.ecran = ecran;
    for (const k of [24, 30, 60, 120, 144]) for (let angle = 5; angle <= 360; angle += 5) for (const n of [null, ...instants(Export.prises(res) ** 2)]) {
      regle({ angle, res, qualite, instants: n }); FILM.ips = String(k);
      const p = Export.poses(), c = p.cote ** 2;
      juste &&= Math.abs(ouvert(p, k) / (angle / 360 / k) - 1) < 0.005;
      plein &&= p.expo === p.sous && p.expo % c === 0 && p.expo >= Math.min(Export.plafond(c) - c + 1, n ? n - c : { Normale: 8, Haute: 16, Maximale: 32 }[qualite]);
      tient &&= p.expo <= MAX && p.ouvert > 0.001 && p.ouvert <= 1 && (p.expo <= Math.max(8, c) || angle / 360 / k / p.expo >= 1 / 60000 - 1e-12);
      if (angle === 180 && k === 24 && !n) dit = `${p.expo} échantillons à 180° et 24 images/s, ${c} vues`;
    }
    voir(`angle, ${res} depuis ${ecran[1]}, ${qualite}`, juste && plein && tient, dit + (juste && plein && tient ? '' : ` ${+juste}${+plein}${+tient}`));
  }
  // Un réglage d'avant l'angle : la même pose qu'à l'époque, même au-delà de 360°, avec au plus MAX échantillons.
  const jadis = (force, k, c, rang) => { const e = force / 2400, par = (v) => Math.max(1, Math.ceil(v / c - 1e-6)) * c, dense = [720, 1440, 4320][rang], mini = [8, 16, 32][rang];
    if (e * k > 0.999) { const sous = par(Math.max(dense / k, mini / (e * k))); return { sous, expo: Math.max(sous, Math.round((e * k * sous) / c) * c), ouvert: 1 }; }
    const sous = par(Math.max(dense * e, mini)); return { sous, expo: sous, ouvert: +(e * k).toFixed(4) }; };
  for (const [res, ecran] of TOUS) {
    let pareil = true, proche = true, tient = true, pire = 0; Export.ecran = ecran;
    for (const [rang, qualite] of Export.QUALITES.entries()) for (const k of [24, 30, 60, 120, 144]) for (let force = 5; force <= 100; force += 5) for (const n of [null, ...instants(Export.prises(res) ** 2)]) {
      regle({ force, res, qualite, instants: n }); FILM.ips = String(k);
      const p = Export.poses(), c = p.cote ** 2, large = Math.max(1, (force / 2400) * k), v = jadis(force, k, c, rang), max = Export.plafond(c), ecart = Math.abs(ouvert(p, k) / (force / 2400) - 1);
      if (!n && v.expo <= max) pareil &&= p.sous === v.sous && p.expo === v.expo && p.ouvert === v.ouvert;
      else { pire = Math.max(pire, ecart); proche &&= p.expo > Math.min(n || max, max) - c * Math.max(1, large) - 1e-9; }
      tient &&= p.sous <= max && p.expo <= max && max <= 256 && p.sous % c === 0 && p.expo % c === 0 && Math.ceil(p.expo / p.sous) <= 8;
    }
    voir(`réglage d’avant, ${res} depuis ${ecran[1]}`, pareil && proche && tient && pire <= (ecran[1] < 600 ? 0.201 : 0.15), `${+pareil}${+proche}${+tient}, pose fausse de ${(pire * 100).toFixed(1)} % au pire`);
  }
  Export.ecran = [2560, 1440]; FILM.ips = '144'; regle({ force: 70, res: '4K', qualite: 'Haute' });
  voir('70 % à 144 images/s se dit 1512°', Export.angle() === 1512, `${JSON.stringify(Export.poses())}`);
  // Le temps annoncé suit les échantillons vraiment rendus.
  for (const res of ['1080p', '4K']) for (const k of [24, 60, 144]) {
    FILM.ips = String(k); const t = (n) => { regle({ res, qualite: 'Haute', instants: n }); return Export.attente() - Export.mises(Export.plan()); };
    let monte = true, d = 0; for (const n of instants(Export.prises(res) ** 2)) { const x = t(n); monte &&= x >= d - 1e-9; d = x; }
    voir(`temps annoncé, ${res} ${k}`, monte && (k > 100 ? t(MAX) === t(16) : t(MAX) > t(16) * 1.5) && t(256) === t(MAX), `16 : ${Export.temps(t(16))}, ${MAX} : ${Export.temps(t(MAX))}`);
  }
  // Ce qui était enregistré avant l'angle.
  const lu = (o) => ({ ...{ angle: 180 }, ...exportAncien(o) });
  voir('un ancien flou allumé garde sa pose', lu({ flou: true, force: 70 }).angle === null && lu({ flou: true, force: 70 }).force === 70);
  voir('un flou éteint jamais réglé prend 180°', lu({ flou: false, force: 50 }).angle === 180 && lu({ flou: false, force: 50 }).force === undefined);
  voir('un réglage abîmé retombe sur 180°', [{ angle: null }, { force: 'x', flou: true }, { angle: 'x' }].every((o) => lu(o).angle === 180) && lu({ mises: null }).mises === undefined);
  voir('un ancien flou gardé puis éteint ne se perd pas', lu({ flou: false, force: 50, angle: null }).force === 50 && lu({ flou: true, angle: 90 }).angle === 90 && exportAncien(null) === null);
  regle({ instants: 60 }); Export.regler('qualite', 'Maximale'); voir('changer de qualité remet le nombre conseillé', Export.reglages.instants === null);
  FILM.ips = '24'; regle({ qualite: 'Haute', instants: 48, res: '1080p' }); const fixe = Export.poses().expo, conseil = Export.poses('Maximale').expo; regle({ qualite: 'Maximale' });
  voir('l’autre qualité se compare avec son nombre à elle', fixe === 48 && Export.poses().expo === conseil, `${fixe}, ${conseil}`);
  Export.reglages = { ...avant };
}

// ---- le temps de rendu : la mise en place d'un clip lourd s'apprend, la vitesse aussi (mesures en jeu : 24 images en 1080p, 450°, à 16, 64 et 160 instants)
{
  const avant = { ...Export.reglages }, plan = Export.plan().filter((e) => !e.suite), p = plan[0], reel = [[16, 312, 44.1], [64, 1224, 59.6], [160, 3072, 105.4]];
  Object.assign(Export.reglages, { flou: true, vite: 31.94, mises: {} });
  const regleSimple = () => { delete Export.reglages.force; Object.assign(Export.reglages, { flou: true, angle: 180, instants: null, res: '1080p', qualite: 'Haute', vite: 32, mises: {} }); };
  const dits = [], prevoit = (images) => images / Export.reglages.vite + Export.mises([p]) + 2, avantAppris = reel.map(([, n]) => prevoit(n));
  for (const [, images, s] of reel) { dits.push(prevoit(images)); const v = (3072 - 312) / (105.4 - 44.1); Export.retenirMise(p, s - 2 - images / v); Export.retenirVitesse(v, images); }
  const ecart = (l) => l.map((x, i) => Math.abs(x / reel[i][2] - 1));
  voir('dès le deuxième rendu du même clip, le temps annoncé est juste à 10 % près', ecart(dits).slice(1).every((x) => x < 0.1), `annoncé ${dits.map((x) => x.toFixed(0)).join(', ')} s, réel ${reel.map((x) => x[2].toFixed(0)).join(', ')} s, sans apprendre ${avantAppris.map((x) => x.toFixed(0)).join(', ')} s`);
  regleSimple(); Object.assign(Export.reglages, { flou: false, viteNet: undefined }); const seule = Export.vitesse(); Export.retenirVitesse(18, 600); const net = Export.vitesse(); Export.reglages.flou = true;
  voir('un rendu sans flou ne fausse pas l’estimation avec', seule === 32 && net === 18 && Export.vitesse() === 32 && Export.reglages.vite === 32);
  Export.retenirVitesse(40, 600); voir('  ni l’inverse', Export.reglages.viteNet === 18 && Export.vitesse() === 40);
  // Un vrai rendu, avec une horloge et un jeu simulés, dont la vitesse change en route : la mise en place reste juste.
  let t = 0; const { performance: vraie } = decor, garde = { ...Export }, { morceaux } = FILM, joue = decor.S.rendu; decor.performance = { now: () => t };
  FILM.morceaux = [{ id: 'a', prise: 'LONG', de: 0, a: 60 }]; FILM.ips = '24'; Export.passage = null; decor.Lecture = { joue: false }; decor.garder = rien; decor.Effets = { quadrillage: () => 0, voile: () => 0 }; decor.Musique = { perdue: rien, ordre: () => 'musique' };
  Object.assign(Export, { dessiner: rien, demander: rien, eteindre: rien, avancement: rien, manque: () => false, terminer(e) { this.tour++; decor.S.rendu = e; }, async placer() { t += 10000; } });
  decor.hote.envoyer = (x) => { if (x.t === 'exporter') Promise.resolve().then(() => Export.recevoir('ouvert')); };
  let vit; Export.dire = (o) => {
    if (o === 'finir') Promise.resolve().then(() => Export.recevoir('fini 1000|C:\\v\\x.mp4'));
    if (o.startsWith('passage')) Promise.resolve().then(() => {
      const total = Export.cours.total, ticks = Export.parImage(); let faits = -100;
      while (faits < total * ticks) { t += 100; faits += vit(faits / total / ticks) / 10; const n = Math.min(total, Math.max(0, Math.floor(faits / ticks))); Export.recevoir(`avance ${n}`); }
      Export.recevoir(`passe ${total}`);
    });
  };
  for (const [nom, f] of [['constante', () => 45], ['plus rapide à la fin', (u) => (u > 0.8 ? 56 : 45)], ['plus lente à la fin', (u) => (u > 0.8 ? 36 : 45)], ['qui varie', (u) => 45 * (1 + 0.15 * Math.sin(u * 40))]]) {
    vit = f; regleSimple(); decor.S.rendu = 'reglages'; await Export.lancer();
    const t0 = t; decor.S.rendu = 'reglages'; const dit = Export.attente(); await Export.lancer(); const reel = (t - t0) / 1000, mise = Export.reglages.mises.LONG;
    voir(`vitesse ${nom} : la mise en place et le temps sont justes`, decor.S.rendu === 'fini' && Math.abs(mise - 12.2) < 1 && Math.abs(dit / reel - 1) < 0.03, `mise ${mise} s pour 12,2, annoncé ${dit.toFixed(0)} s, réel ${reel.toFixed(0)} s`);
  }
  Object.assign(Export, garde); decor.performance = vraie; FILM.morceaux = morceaux; decor.S.rendu = joue; decor.hote.envoyer = rien;
  for (let i = 0; i < 60; i++) Export.retenirMise({ suite: false, m: { prise: `p${i}` } }, 18);
  voir('les quarante derniers clips au plus', Object.keys(Export.reglages.mises).length === 40 && Export.reglages.mises.p59 === 18);
  const l = JSON.stringify(Export.reglages.mises); Export.retenirMise({ suite: true, m: { prise: 'x' } }, 18); voir('un morceau qui suit le précédent ne s’apprend pas', JSON.stringify(Export.reglages.mises) === l);
  Export.reglages = { ...avant };
}

// ---- les noms
Export.disque.noms = ['Demo', 'demo 2']; Export.nom = 'Demo';
voir('une vidéo n’en remplace jamais une autre', Export.nomLibre() === 'Demo 3', Export.nomLibre());
Export.nom = ' Nuit : <A/B>?. '; voir('un nom que Windows accepte', Export.nomLibre() === 'Nuit A B', Export.nomLibre());
Export.nom = '***'; voir('un nom vide', Export.nomLibre() === 'Film sans titre');
console.log(rates ? `${rates} RATES` : 'tout va bien');
process.exit(rates ? 1 : 0);
