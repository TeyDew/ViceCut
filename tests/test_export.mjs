// Le plan d'un export : quelle image montre quel instant de quel clip, sans trou ni doublon, et les tailles de chaque format. Sans navigateur : les vrais
// fichiers de ui/ tournent dans un décor de quelques lignes.  node tests/test_export.mjs
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import vm from 'node:vm';

const ui = join(import.meta.dirname, '..', 'ui'), rien = () => {};
const decor = { localStorage: { getItem: () => null, setItem: rien }, console, Date, Math, performance, setTimeout, clearTimeout, setInterval: rien, requestAnimationFrame: rien, addEventListener: rien,
  document: { querySelector: () => null, getElementById: () => null }, etat: { l: 2560, h: 1440 }, hote: { reel: true, envoyer: rien }, Projets: { prevoir: rien }, $: () => null, S: {}, PRISES: [], Langue: { dire: (x) => x, nom: (x) => x } };
vm.createContext(decor);
const tout = ['film_data', 'speed', 'world', 'export'].map((f) => readFileSync(join(ui, `${f}.js`), 'utf8')).join('\n');
vm.runInContext(tout + '\n;globalThis.x = { FILM, Export, Vitesse, places, duree, raccord };', decor);
const { FILM, Export, Vitesse, places, duree, raccord } = decor.x;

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
const tailles = { '16:9': ['1920 × 1080', '2560 × 1440', '3840 × 2160'], '2,39:1': ['1920 × 804', '2560 × 1072', '3840 × 1608'], '4:3': ['1440 × 1080', '1920 × 1440', '2880 × 2160'], '9:16': ['1080 × 1920', '1440 × 2560', '2160 × 3840'] };
for (const [f, veut] of Object.entries(tailles)) {
  FILM.format = f;
  const a = ['1080p', '1440p', '4K'].map((r) => Export.taille(r)), [x, y] = f.replace(',', '.').split(':').map(Number);
  voir(`${f}`, a.map((t) => Export.fois(t)).join() === veut.join() && a.every(([l, h]) => l % 4 === 0 && h % 2 === 0 && Math.abs(l / h / (x / y) - 1) < 0.002), a.map((t) => Export.fois(t)).join(', '));
}
for (const [f, veut] of [['16:9', '1080 × 1920'], ['2,39:1', '804 × 1920'], ['4:3', '1080 × 1440'], ['9:16', '1080 × 1920']]) {
  FILM.format = f; Object.assign(Export.reglages, { res: '1080p', couchee: true });
  voir(`${f} sur le côté`, Export.fois(Export.fichier()) === veut && Export.couchee() === (f !== '9:16') && Export.fichier().every((x) => x % 2 === 0), Export.fois(Export.fichier()));
}
Object.assign(Export.reglages, { res: '4K', couchee: false }); FILM.format = '16:9'; voir('à l’endroit, rien ne change', Export.fois(Export.fichier()) === '3840 × 2160');
const prises = (f, l, h) => { FILM.format = f; Export.ecran = [l, h]; return ['1080p', '1440p', '4K'].map((r) => Export.prises(r)).join(''); };
voir('un jeu en 1440p compose la 4K en 2 × 2, et 9:16 en 3 × 3', prises('16:9', 2560, 1440) === '112' && prises('4:3', 2560, 1440) === '112' && prises('2,39:1', 2560, 1440) === '112' && prises('9:16', 2560, 1440) === '223');
voir('un jeu en 4K la donne d’un seul tenant', prises('16:9', 3840, 2160) === '111' && prises('4:3', 3840, 2160) === '111');

// ---- le flou de mouvement : la même pose à toutes les cadences, sous tous les décalages, et jamais plus que ce que le cœur sait tenir
{
  FILM.format = '16:9'; Export.ecran = [2560, 1440]; const avant = { ...Export.reglages };
  Object.assign(Export.reglages, { flou: false, force: 50 }); voir('sans flou, comme avant', Export.poses().sous === 0 && Export.parImage() === 16, Export.ordrePoses(Export.poses()).join(' | '));
  for (const res of ['1080p', '4K']) for (const qualite of Export.QUALITES) for (const k of [24, 30, 60, 120, 144]) {
    let juste = true, plein = true, tient = true, dit = '';
    for (let force = 5; force <= 100; force += 5) {
      Object.assign(Export.reglages, { flou: true, force, res, qualite }); FILM.ips = String(k);
      const p = Export.poses(), c = p.cote ** 2, veut = force / 2400, a = p.ouvert < 1 ? p.ouvert / k : p.expo / p.sous / k;
      juste &&= Math.abs(a - veut) <= Math.max(veut * 0.02, c / p.sous / k / 2 + 1e-9) || (p.expo === p.sous && p.ouvert === 1 && Math.abs(a - veut) < 0.5 / k);
      plein &&= p.expo % c === 0 && p.sous % c === 0 && p.expo >= { Normale: 8, Haute: 16, Maximale: 32 }[qualite] && p.expo >= p.sous;
      tient &&= Math.ceil(p.expo / p.sous) <= 8 && p.sous <= 256 && p.ouvert > 0.001 && p.ouvert <= 1;
      if (force === 50) dit = `${p.sous} instants par image, ${p.expo} gardés, ouvert ${p.ouvert}`;
    }
    voir(`flou, ${res} ${qualite} ${k}`, juste && plein && tient, dit + (juste && plein && tient ? '' : ` ${+juste}${+plein}${+tient}`));
  }
  // Le nombre d'échantillons choisi : c'est lui que rend le jeu, et le temps estimé le suit.
  for (const res of ['1080p', '4K']) for (const k of [24, 60, 144]) {
    let juste = true, monte = true, tient = true;
    for (const force of [5, 25, 50, 100]) {
      let d = 0;
      const c1 = Export.prises(res) ** 2;
      for (let n = Math.max(8, 4 * c1); n <= 256; n += Math.max(8, c1)) {
        Object.assign(Export.reglages, { flou: true, force, res, qualite: 'Haute', instants: n }); FILM.ips = String(k);
        const p = Export.poses(), c = p.cote ** 2, large = Math.max(1, (force / 2400) * k), t = Export.attente();
        juste &&= Math.abs(p.expo - n) <= c * large && Math.abs((p.ouvert < 1 ? p.ouvert / k : p.expo / p.sous / k) / (force / 2400) - 1) <= 0.15;
        monte &&= t >= d - 1e-9; d = t;
        tient &&= p.sous <= 256 && p.sous % c === 0 && p.expo % c === 0 && Math.ceil(p.expo / p.sous) <= 8;
      }
    }
    const t = (n) => { Object.assign(Export.reglages, { force: 50, instants: n }); return Export.attente() - Export.plan().length; };
    voir(`échantillons, ${res} ${k}`, juste && monte && tient && t(256) > t(32) * 1.5, `${+juste}${+monte}${+tient}, 32 : ${Export.temps(t(32))}, 256 : ${Export.temps(t(256))}`);
  }
  Object.assign(Export.reglages, { force: 40, instants: null, res: '4K' }); FILM.ips = '60';
  const vieux = JSON.stringify(Export.poses()); delete Export.reglages.instants;
  voir('un réglage d’avant, sans échantillons, rend comme avant', JSON.stringify(Export.poses()) === vieux, vieux);
  Export.reglages.instants = 200; Export.regler('qualite', 'Maximale'); voir('changer de qualité remet le nombre conseillé', Export.reglages.instants === null);
  Object.assign(Export.reglages, { qualite: 'Haute', instants: 200 }); const fixe = Export.poses().expo, conseil = Export.poses('Maximale').expo; Object.assign(Export.reglages, { qualite: 'Maximale', instants: null });
  voir('l’autre qualité se compare avec son nombre à elle', fixe === 200 && Export.poses().expo === conseil, `${fixe}, ${conseil}`);
  Object.assign(Export.reglages, avant);
}

// ---- les noms
Export.disque.noms = ['Demo', 'demo 2']; Export.nom = 'Demo';
voir('une vidéo n’en remplace jamais une autre', Export.nomLibre() === 'Demo 3', Export.nomLibre());
Export.nom = ' Nuit : <A/B>?. '; voir('un nom que Windows accepte', Export.nomLibre() === 'Nuit A B', Export.nomLibre());
Export.nom = '***'; voir('un nom vide', Export.nomLibre() === 'Film sans titre');
console.log(rates ? `${rates} RATES` : 'tout va bien');
process.exit(rates ? 1 : 0);
