# La musique (video\music.h) : des morceaux fabriqués dont on connaît l'instant de chaque basse, à la trame près. python test_music.py
import json, os, struct, subprocess, sys, tempfile, wave
import numpy as np
from scipy.signal import butter, sosfilt
sys.stdout.reconfigure(encoding='utf-8')
EXE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'build', 'bin', 'ViceCutVideo.exe')
rng = np.random.default_rng(7)
rates = 0
def voir(quoi, oui, dit=''):
    global rates
    rates += not oui
    print(('ok   ' if oui else 'RATE ') + quoi + (f' : {dit}' if dit else ''))
def kick(hz, f0=160, f1=50, dure=0.28, clic=0.25):
    t = np.arange(int(dure * hz)) / hz
    ph = 2 * np.pi * np.cumsum(f1 + (f0 - f1) * np.exp(-t / 0.025)) / hz
    return np.sin(ph) * np.exp(-t / (dure / 3.2)) + clic * np.exp(-t / 0.002) * rng.standard_normal(len(t))
def basse808(hz, f=48, dure=0.9):
    t = np.arange(int(dure * hz)) / hz
    return np.tanh(1.8 * np.sin(2 * np.pi * f * t)) * np.minimum(1, t / 0.004) * np.exp(-t / (dure / 2)) * np.minimum(1, (dure - t) / 0.02)
def bande(n, hz, a, b): return sosfilt(butter(3, [a, b], 'band', fs=hz, output='sos'), rng.standard_normal(n))
def poser(x, s, t, hz, g=1.0):
    i = int(round(t * hz)); s = s[:max(0, len(x) - i)]; x[i:i + len(s)] += g * s
def charley(x, temps, hz):
    for t in temps: poser(x, bande(int(.05 * hz), hz, 6000, 14000) * np.exp(-np.arange(int(.05 * hz)) / (.012 * hz)), t, hz, 0.6)
def ecrire(f, x, hz, voies=2, fort=0.9):
    x = x / np.abs(x).max() * fort; o = (x * 32767).astype('<i2')
    if voies == 2: o = np.repeat(o[:, None], 2, 1)
    with wave.open(f, 'wb') as w: w.setnchannels(voies); w.setsampwidth(2); w.setframerate(hz); w.writeframes(o.tobytes())
D = tempfile.mkdtemp(prefix='vicecut-musique-')
def passer(nom, x, hz, voies=2, fort=0.9):
    de, wav, fiche = (os.path.join(D, nom + s) for s in ('-source.wav', '.wav', '.json'))
    ecrire(de, x, hz, voies, fort)
    r = subprocess.run([EXE, 'musique', de, wav, fiche], capture_output=True, text=True, encoding='utf-8')
    if r.returncode: voir(nom, False, r.stdout.strip()); return None
    with wave.open(wav) as w: p = (w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes())
    j = json.load(open(fiche))
    voir(f'{nom} : 48 kHz stéréo, même durée', p[:3] == (48000, 2, 2) and abs(p[3] / 48000 - len(x) / hz) < 0.002 and abs(j['duree'] - len(x) / hz) < 0.002, f'{p[3] / 48000:.4f} s pour {len(x) / hz:.4f}')
    return j
def juger(nom, j, vraies, seuil=0.4, rappel=0.97, justes=0.97, ms=8):
    if not j: return
    l = np.array([t for t, f in j['basses'] if f >= seuil]); v = np.array(sorted(vraies))
    ec = np.array([l[np.argmin(abs(l - t))] - t for t in v]) if len(l) else np.full(len(v), 9.)
    ok = abs(ec) < 0.03
    trop = sum(1 for t in l if abs(v - t).min() > 0.03) if len(v) else len(l)
    voir(nom, ok.mean() >= rappel and trop <= max(1, (1 - justes) * len(l)) and np.abs(ec[ok]).max() * 1000 < ms,
         f'{ok.sum()} basses sur {len(v)}, {trop} en trop, écart moyen {ec[ok].mean() * 1000:+.1f} ms, au pire {np.abs(ec[ok]).max() * 1000:.1f} ms')

hz = 44100
# house, 128 à la minute : une basse par temps, des charleys, une nappe, une ligne de basse douce entre les temps
n = 40 * hz; x = np.zeros(n); T = np.arange(0.25, 39.5, 60 / 128)
for t in T: poser(x, kick(hz), t, hz)
charley(x, T + 30 / 128, hz); x += 0.12 * bande(n, hz, 300, 3000)
for t in T: poser(x, basse808(hz, 98, .2), t + 30 / 128, hz, 0.25)
juger('house, 128 à la minute', passer('house', x, hz), T)
# trap : des 808 longues qui se chevauchent, à des écarts irréguliers
n = 40 * hz; x = np.zeros(n); T = []; t = 0.5
while t < 38: T.append(t); t += rng.choice([0.25, 0.375, 0.5, 0.75, 1.0]) * 60 / 70 * 1.0
for i, t in enumerate(T): poser(x, basse808(hz, rng.choice([44, 49, 55, 65]), min(0.9, (T[i + 1] - t if i + 1 < len(T) else 1) * 0.95)), t, hz)
charley(x, np.arange(0, 39, 60 / 140 / 2), hz); x += 0.08 * bande(n, hz, 400, 4000)
juger('trap, 808 irrégulières', passer('trap', x, 44100), T)
# la même, écrasée comme un titre du commerce
juger('trap, très compressée', passer('trap-fort', np.tanh(3 * x), hz, 2, 0.99), T, rappel=0.95, justes=0.95)
# calme puis fort : les basses douces de l'intro comptent aussi
n = 30 * hz; x = np.zeros(n); A = np.arange(0.5, 14.5, 0.6); B = np.arange(15.5, 29.5, 0.45)
for t in A: poser(x, kick(hz), t, hz, 0.45)
for t in B: poser(x, kick(hz), t, hz, 1.0)
x += 0.05 * bande(n, hz, 200, 5000)
juger('intro calme puis refrain, mono en 32 kHz', passer('calme', np.interp(np.arange(30 * 32000) / 32000, np.arange(n) / hz, x), 32000, 1), np.r_[A, B], ms=10)
# sans basse : du souffle et une voix ; une basse tenue ne frappe qu'une fois
j = passer('voix', 0.3 * bande(20 * 48000, 48000, 250, 6000), 48000); voir('sans grave : rien d’inventé', j is not None and len([1 for b in j['basses'] if b[1] >= 0.4]) == 0, f"{len(j['basses'])} au plus faible")
t = np.arange(12 * 48000) / 48000; x = np.where(t > 2, np.minimum(1, (t - 2) / .005), 0) * np.sin(2 * np.pi * 55 * t) + 0.01 * bande(len(t), 48000, 300, 3000)
juger('une note tenue ne frappe qu’une fois', passer('tenue', x, 48000), [2.0])
j = passer('silence', np.r_[np.zeros(3 * 48000), 1e-4 * np.ones(10)], 48000, 2, 0.0001); voir('un silence passe', j is not None and not j['basses'])
f = os.path.join(D, 'faux.mp3'); open(f, 'wb').write(b'ceci n est pas un son' * 50)
r = subprocess.run([EXE, 'musique', f, f + '.wav', f + '.json'], capture_output=True, text=True, encoding='utf-8')
voir('un faux fichier est refusé avec une raison, sans rien laisser', r.returncode == 1 and 'erreur ' in r.stdout and not os.path.exists(f + '.wav'), r.stdout.strip())
for g in os.listdir(D): os.remove(os.path.join(D, g))
os.rmdir(D)
print('tout va bien' if not rates else f'{rates} RATE'); sys.exit(rates)
