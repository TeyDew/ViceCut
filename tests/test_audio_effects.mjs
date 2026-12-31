// node test_audio_effects.mjs <fichier écrit par test_audio_effects.cpp> : la page et le mod donnent le même son, pour chaque effet ; et chacun fait ce qu'il dit.
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path'; import url from 'node:url';
const ici = path.dirname(url.fileURLToPath(import.meta.url)), c = vm.createContext({ Math, Float64Array, console });
vm.runInContext(`${fs.readFileSync(path.join(ici, '../ui/audio_effects.js'), 'utf8')};globalThis.Z = Zones; globalThis.C = Chaine;`, c);
let rates = 0; const dire = (oui, m) => { console.log(`${oui ? 'ok   ' : 'RATE '} ${m}`); if (!oui) rates++; };
const noms = ['', 'assourdi', 'sous l’eau', 'au loin', 'téléphone', 'vieille radio', 'écho', 'grande salle', 'basses'];
const o = fs.readFileSync(process.argv[2]), mod = new Float32Array(o.buffer, o.byteOffset, o.length / 4);
dire(mod.length === 8 * 96000, 'huit effets écrits');
for (let quoi = 1; quoi <= 8; quoi++) {
  const z = new c.Z(), G = new Float32Array(48000), D = new Float32Array(48000); let g = 7, pire = 0;
  z.l = [[quoi, 0.1, 0.8, 0.8, 0.2, 0.15], [quoi % 8 + 1, 0.5, 0.3, 1, 0, 0]];
  for (let i = 0; i < 96000; i++) { g = (Math.imul(g, 1664525) + 1013904223) >>> 0; (i % 2 ? D : G)[i >> 1] = (g / 4294967296 - 0.5) * ((i >> 1) % 24000 < 3000 ? 0.8 : 0.1); }
  for (let i = 0; i < 48000; i += 128) z.passer(G.subarray(i, i + 128), D.subarray(i, i + 128), 128, i / 48000);
  const b = mod.subarray((quoi - 1) * 96000, quoi * 96000);
  let haut = 0, fou = false;
  for (let i = 0; i < 48000; i++) { pire = Math.max(pire, Math.abs(G[i] - b[i * 2]), Math.abs(D[i] - b[i * 2 + 1])); haut = Math.max(haut, Math.abs(G[i])); fou ||= !Number.isFinite(G[i]); }
  dire(pire < 1e-4 && !fou, `${noms[quoi]} : page et mod à ${pire.toExponential(1)} près, au plus ${haut.toFixed(2)}`);
}
/** Ce que l'effet laisse d'une note de F hertz. */
const reste = (quoi, f, force = 1) => { const C = new c.C(), G = new Float32Array(24000), D = new Float32Array(24000); for (let i = 0; i < 24000; i++) G[i] = D[i] = 0.2 * Math.sin((2 * Math.PI * f * i) / 48000);
  for (let i = 0; i + 64 <= 24000; i += 64) C.passer(G, D, i, 64, quoi, force); let s = 0; for (let i = 12000; i < 24000 - 64; i++) s += G[i] ** 2; return Math.sqrt(s / 11936) / (0.2 / Math.SQRT2); };
dire(reste(1, 80) > 0.9 && reste(1, 2000) < 0.01, `assourdi : graves ${reste(1, 80).toFixed(2)}, voix ${reste(1, 2000).toFixed(4)}`);
dire(reste(1, 2000, 0.01) > 0.9, 'assourdi à 1 % : presque rien');
dire(reste(4, 1000) > 0.5 && reste(4, 80) < 0.05 && reste(4, 9000) < 0.1, `téléphone : ${reste(4, 80).toFixed(3)} ${reste(4, 1000).toFixed(2)} ${reste(4, 9000).toFixed(3)}`);
dire(reste(8, 50) > 2 && reste(8, 3000) < 1, `basses : ${reste(8, 50).toFixed(2)} et ${reste(8, 3000).toFixed(2)}`);
console.log(rates ? `ECHEC : ${rates}` : 'BON'); process.exit(rates ? 1 : 0);
