// Vignettes d'exemple dessinées à la volée : elles tiennent la place des vraies images du jeu.
const CIELS = {
  couchant: ['#2b1b4d', '#b1406b', '#ff9a56', '#17121f', '#ffd9a0'],
  nuit: ['#050814', '#101b3d', '#3a2a63', '#06070d', '#c8d6ff'],
  midi: ['#3f8fd2', '#9fd0ee', '#e9f1e4', '#2c3a2d', '#fff7d6'],
  neon: ['#0a0716', '#3b0f52', '#e0408f', '#08060f', '#58e0ff'],
  aube: ['#38507d', '#c98f98', '#f6d3a5', '#1d2430', '#fff0cf'],
};
const cacheVignettes = new Map();
function hasard(graine) {
  let s = graine * 2654435761 % 4294967296;
  return () => ((s = (s * 1664525 + 1013904223) % 4294967296) / 4294967296);
}
function palmier(c, x, y, h, penche) {
  c.beginPath();
  c.moveTo(x, y);
  c.quadraticCurveTo(x + penche * 0.3, y - h * 0.6, x + penche, y - h);
  c.lineWidth = Math.max(1, h * 0.035);
  c.stroke();
  for (let i = 0; i < 7; i++) {
    const a = Math.PI + (i / 6) * Math.PI, l = h * 0.34;
    c.beginPath();
    c.moveTo(x + penche, y - h);
    c.quadraticCurveTo(x + penche + Math.cos(a) * l * 0.6, y - h + Math.sin(a) * l * 0.75, x + penche + Math.cos(a) * l, y - h + Math.sin(a) * l * 0.25 + l * 0.22);
    c.lineWidth = Math.max(1, h * 0.05);
    c.stroke();
  }
}
/** Une image d'exemple : ciel, soleil ou lune, immeubles, palmiers, route, voiture. */
function vignette(ciel, graine, l = 320, h = 180, voiture = 0.5) {
  const cle = [ciel, graine, l, h, voiture].join();
  if (cacheVignettes.has(cle)) return cacheVignettes.get(cle);
  const t = document.createElement('canvas');
  t.width = l; t.height = h;
  const c = t.getContext('2d'), p = CIELS[ciel], r = hasard(graine + 7);
  const hor = h * (0.56 + r() * 0.08);
  const g = c.createLinearGradient(0, 0, 0, hor);
  g.addColorStop(0, p[0]); g.addColorStop(0.62, p[1]); g.addColorStop(1, p[2]);
  c.fillStyle = g; c.fillRect(0, 0, l, h);
  const sx = l * (0.2 + r() * 0.6), sy = hor - h * (0.06 + r() * 0.24), sr = h * 0.085;
  const halo = c.createRadialGradient(sx, sy, 0, sx, sy, sr * 5);
  halo.addColorStop(0, p[4] + 'cc'); halo.addColorStop(1, p[4] + '00');
  c.fillStyle = halo; c.fillRect(0, 0, l, hor);
  c.fillStyle = p[4]; c.beginPath(); c.arc(sx, sy, sr, 0, 7); c.fill();
  for (let x = -10; x < l;) {
    const w = l * (0.035 + r() * 0.07), im = h * (0.05 + r() * r() * 0.34);
    c.fillStyle = p[3]; c.globalAlpha = 0.82;
    c.fillRect(x, hor - im, w, im + 1);
    c.globalAlpha = 1;
    if (ciel === 'nuit' || ciel === 'neon' || ciel === 'couchant') {
      c.fillStyle = p[4] + '90';
      for (let i = 0; i < 7; i++) if (r() > 0.5) c.fillRect(x + r() * w * 0.8, hor - r() * im * 0.9, l / 220, h / 90);
    }
    x += w * (1 + r() * 0.5);
  }
  const sol = c.createLinearGradient(0, hor, 0, h);
  sol.addColorStop(0, p[2]); sol.addColorStop(0.12, p[3]); sol.addColorStop(1, '#060608');
  c.fillStyle = sol; c.fillRect(0, hor, l, h - hor);
  c.fillStyle = '#ffffff30';
  for (let i = 0; i < 5; i++) {
    const y = hor + (h - hor) * (0.16 + i * i * 0.05 + i * 0.07), w = l * (0.02 + i * 0.022);
    c.fillRect(l * 0.5 - w / 2 + (i * l) / 60, y, w, Math.max(1, h * 0.006 * (i + 1)));
  }
  c.strokeStyle = '#050507';
  for (let i = 0; i < 4; i++) palmier(c, l * (r() < 0.5 ? r() * 0.3 : 0.7 + r() * 0.3), hor + h * 0.05, h * (0.3 + r() * 0.34), (r() - 0.5) * h * 0.14);
  if (voiture !== null) {
    const vx = l * voiture, vy = hor + (h - hor) * 0.52, v = h * 0.2;
    c.fillStyle = '#0008'; c.beginPath(); c.ellipse(vx, vy + v * 0.36, v * 1.35, v * 0.12, 0, 0, 7); c.fill();
    c.fillStyle = '#121317'; c.beginPath();
    c.moveTo(vx - v * 1.25, vy + v * 0.28); c.lineTo(vx - v * 1.2, vy - v * 0.06); c.lineTo(vx - v * 0.62, vy - v * 0.14);
    c.lineTo(vx - v * 0.3, vy - v * 0.46); c.lineTo(vx + v * 0.42, vy - v * 0.46); c.lineTo(vx + v * 0.8, vy - v * 0.12);
    c.lineTo(vx + v * 1.22, vy - v * 0.02); c.lineTo(vx + v * 1.25, vy + v * 0.28); c.fill();
    c.fillStyle = p[1]; c.globalAlpha = 0.7; c.fillRect(vx - v * 0.28, vy - v * 0.38, v * 0.3, v * 0.24); c.fillRect(vx + v * 0.08, vy - v * 0.38, v * 0.34, v * 0.24); c.globalAlpha = 1;
    c.fillStyle = '#030304';
    for (const d of [-0.76, 0.76]) { c.beginPath(); c.arc(vx + v * d, vy + v * 0.26, v * 0.2, 0, 7); c.fill(); }
    c.fillStyle = '#ff3b30'; c.fillRect(vx - v * 1.24, vy, v * 0.1, v * 0.09);
    c.fillStyle = '#fff3c8'; c.fillRect(vx + v * 1.13, vy, v * 0.1, v * 0.1);
  }
  const url = t.toDataURL('image/jpeg', 0.86);
  cacheVignettes.set(cle, url);
  return url;
}
