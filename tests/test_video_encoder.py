"""Le programme qui code les vidéos : des images de synthèse, un son avec des repères, et l'on relit le fichier avec un autre décodeur (OpenCV).
   python tests/test_video_encoder.py"""
import os, struct, subprocess, sys, tempfile, time
import cv2, numpy as np

ICI = os.path.dirname(os.path.abspath(__file__)); B = os.path.join(ICI, '..', 'build', 'bin', 'ViceCutVideo.exe'); rates = 0


def voir(nom, oui, dit=''):
    global rates
    rates += not oui
    print(f"{'ok  ' if oui else 'RATE'} {nom}{' : ' + dit if dit else ''}", flush=True)


def image(l, h, i):
    """NV12 : un dégradé, un carré blanc qui avance de 8 pixels par image, un carré rouge fixe."""
    y = np.linspace(30, 200, l)[None].repeat(h, 0).astype(np.uint8)
    x = 16 + i * 8; y[h // 2:h // 2 + 64, x:x + 64] = 235
    c = np.full((h // 2, l), 128, np.uint8)
    y[64:192, 64:192] = 63; c[32:96, 64:192:2] = 102; c[32:96, 65:192:2] = 240  # rouge pur, BT.709
    return y.tobytes() + c.tobytes()


def coder(d, l, h, ips, codec, debit, n, plus=()):
    f = os.path.join(d, f'{codec}_{l}x{h}{"".join(plus)}.mp4')
    p = subprocess.Popen([B, 'ecrire', f, str(l), str(h), str(ips), codec, str(debit), *plus], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    for i in range(n): p.stdin.write(image(l, h, i))
    p.stdin.close(); s = p.stdout.read().decode('utf-8', 'replace'); return f, p.wait(), s.strip()


def son(f, secondes):
    n = round(48000 * secondes); s = np.zeros((n, 2), '<i2'); reperes = [k for k in (4800, 24000, n - 2400) if 0 < k < n - 48]
    for k in reperes: s[k:k + 48] = (20000 * np.hanning(48))[:, None]
    o = s.tobytes(); open(f, 'wb').write(b'RIFF' + struct.pack('<I', 36 + len(o)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 2, 48000, 192000, 4, 16) + b'data' + struct.pack('<I', len(o)) + o)
    return reperes


with tempfile.TemporaryDirectory(dir=os.path.join(ICI, 'tmp'), ignore_cleanup_errors=True) as d:
    for l, h, ips, codec, debit, n in ((1920, 1080, 60, 'h264', 40e6, 60), (1440, 1080, 24, 'h264', 30e6, 24), (1920, 804, 30, 'hevc', 20e6, 30), (2160, 3840, 60, 'hevc', 120e6, 40), (3840, 2160, 144, 'hevc', 230e6, 72), (5120, 1440, 60, 'hevc', 120e6, 40), (7680, 2160, 60, 'hevc', 200e6, 20)):
        nom = f'{codec} {l} × {h} à {ips}'
        f, code, dit = coder(d, l, h, ips, codec, int(debit), n)
        if code: voir(nom, False, dit); continue
        w = os.path.join(d, 's.wav'); reperes = son(w, n / ips); v = f.replace('.mp4', '_film.mp4')
        r = subprocess.run([B, 'joindre', f, w, v, str(l), str(h)], capture_output=True)
        c = cv2.VideoCapture(v); g = (int(c.get(3)), int(c.get(4)), round(c.get(5), 2)); lues = 0; places = True; rouge = None
        while True:
            ok, a = c.read()
            if not ok: break
            ligne = a[h // 2 + 32, :, :].mean(1); x = 16 + lues * 8; places &= ligne[x + 8:x + 56].min() > 225 and ligne[max(0, x - 24):x - 8].max(initial=0) < 215 if x + 72 < l else True
            if rouge is None: rouge = a[128, 128][::-1].astype(int)
            lues += 1
        voir(nom, not r.returncode and g == (l, h, ips) and lues == n and places, f'{lues} images sur {n}, à leur place : {bool(places)}, {g}')
        c.release()
        # OpenCV 4.x relit tout avec les coefficients BT.601 : ce rouge pur BT.709 y devient 233, 0, 2. OpenCV 5.x suit l'étiquette du fichier, comme
        # les vrais lecteurs : 254, 0, 0. Chaque version n'a qu'une bonne réponse : sous la 4, 254 voudrait dire une vidéo codée en BT.601.
        voir('  les couleurs reviennent (rouge pur)', rouge is not None and abs(rouge[0] - (254 if int(cv2.__version__.split('.')[0]) >= 5 else 233)) < 5 and max(rouge[1], rouge[2]) < 8, str(rouge))
        o = open(v, 'rb').read(); k = o.find(b'colrnclx'); voir('  le fichier dit BT.709', k > 0 and struct.unpack('>HHH', o[k + 8:k + 14]) == (1, 1, 1), str(struct.unpack('>HHH', o[k + 8:k + 14])) if k > 0 else 'rien')
        b = os.path.join(d, 's.raw'); subprocess.run([B, 'ecouter', v, b], capture_output=True); s = np.fromfile(b, '<i2').reshape(-1, 2)[:, 0].astype(int)
        ecarts = [int(np.argmax(np.abs(s[max(0, k - 2000):k + 2000]))) + max(0, k - 2000) - k - 24 for k in reperes]
        voir('  le son est à sa place', all(abs(e) < 24 for e in ecarts), f'écarts {ecarts}, en 48 000es de seconde')
        r = subprocess.run([B, 'joindre', f, w, v, str(l), str(h)], capture_output=True)
        voir('  un fichier qui existe n’est pas remplacé', r.returncode != 0 and os.path.getsize(v) > 1000 and not os.path.exists(v + '.partiel'), r.stdout.decode('utf-8', 'replace').strip())
    # Sur le côté : un quart de tour vers la droite, la même image une fois remise droite, et assez vite pour ne pas ralentir le rendu.
    for l, h, ips, codec, debit, n in ((1920, 1080, 60, 'h264', 40e6, 30), (1920, 804, 30, 'hevc', 20e6, 15), (3840, 2160, 60, 'hevc', 120e6, 30)):
        t = time.time(); f, code, dit = coder(d, l, h, ips, codec, int(debit), n, ('couchee',)); t = time.time() - t; nom = f'sur le côté, {codec} {l} × {h}'
        if code: voir(nom, False, dit); continue
        v = f.replace('.mp4', '_cote.mp4'); r = subprocess.run([B, 'joindre', f, '-', v, str(h), str(l)], capture_output=True)
        c = cv2.VideoCapture(v); g = (int(c.get(3)), int(c.get(4))); lues = 0; pire = 0
        while True:
            ok, a = c.read()
            if not ok: break
            droite = cv2.rotate(a, cv2.ROTATE_90_COUNTERCLOCKWISE); y, x = image(l, h, lues), 16 + lues * 8
            veut = cv2.cvtColor(np.frombuffer(y, np.uint8).reshape(h * 3 // 2, l), cv2.COLOR_YUV2BGR_NV12); pire = max(pire, float(np.abs(droite.astype(int) - veut).mean())); lues += 1
        c.release(); voir(nom, not r.returncode and g == (h, l) and lues == n and pire < 3, f'{g}, {lues} images sur {n}, écart moyen {pire:.2f}, {t / n * 1000:.0f} ms par image en tout')
print(f'{rates} RATES' if rates else 'tout va bien'); sys.exit(bool(rates))
