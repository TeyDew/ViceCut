# Lit une prise de ViceCut (prises\<date>.prise) et dit ce qu'elle contient. Usage : python -I read_clip.py <fichier> [id]
import struct, sys
sys.stdout.reconfigure(encoding='utf-8')
from collections import Counter

NOMS = {1: 'image', 2: 'apparition', 3: 'position', 4: 'depart', 5: 'vehicule', 6: 'personne', 7: 'tenue', 8: 'monde', 9: 'camera', 10: 'fin', 11: 'pose', 12: 'pièces', 13: 'tôle', 14: 'parties'}
GENRES = ['personnage', 'véhicule', 'objet']
b = open(sys.argv[1], 'rb').read()
assert b[:10] == b'REGIEPRISE', 'pas une prise de ViceCut'
version = struct.unpack_from('<I', b, 16)[0]
i, n = 20, Counter()
apparus, positions, etats, temps, mondes, tenues, fin = {}, Counter(), [], [], [], [], None
suivi = int(sys.argv[2]) if len(sys.argv) > 2 else None
trace = []
poses, os_, octets, toles = Counter(), {}, 0, {}
while i < len(b):
    t, taille = b[i], struct.unpack_from('<H', b, i + 1)[0]
    d = b[i + 3:i + 3 + taille]
    if len(d) < taille: print('bloc coupé à la fin du fichier'); break
    i += 3 + taille
    n[NOMS.get(t, t)] += 1
    if t == 1: temps.append(struct.unpack_from('<d', d)[0])
    elif t == 2:
        id_, g, ea, eb, modele, joueur, mission = struct.unpack_from('<IBQQQBB' if version >= 2 else '<IBQQIBB', d)
        apparus[id_] = (GENRES[g], hex(modele), 'joueur' if joueur else '', 'mission' if mission else '')
    elif t == 3:
        id_, *p = struct.unpack_from('<I6f', d)
        positions[id_] += 1
        if id_ == suivi: trace.append((temps[-1] if temps else 0, p))
    elif t in (5, 6): etats.append((NOMS[t], d.hex()))
    elif t == 7: tenues.append(struct.unpack_from('<II', d) + ((len(d) - 8) // 8,))
    elif t == 8: mondes.append(struct.unpack_from('<IIf6i', d))
    elif t == 11:
        id_, nb, premiers, cle = struct.unpack_from('<IHHB', d); poses[id_] += 1; os_[id_] = (nb, premiers); octets += taille + 3
    elif t == 13:
        id_, nb, no, cle = struct.unpack_from('<IHHB', d); toles.setdefault(id_, [nb, no, 0, 0]); toles[id_][2] += 1; toles[id_][3] += taille + 3
    elif t == 10: fin = struct.unpack_from('<d', d)[0]
print(f'version {version}, {len(b)} octets, durée {fin if fin is not None else "?"} s, {len(temps)} images')
if len(temps) > 1: print(f'images par seconde : {len(temps) / (temps[-1] - temps[0]):.1f}')
print('blocs :', dict(n))
print('apparus :', Counter(a[0] for a in apparus.values()), '; joueur :', [k for k, a in apparus.items() if a[2]])
print('positions par entité (min, max) :', min(positions.values(), default=0), max(positions.values(), default=0))
print('poses :', sum(poses.values()), 'pour', len(poses), 'entités,', octets // 1024, 'Ko ; os (total, corps) :', Counter(os_.values()).most_common(6))
print('poses de véhicules :', sum(c for k, c in poses.items() if apparus.get(k, ('',))[0] == 'véhicule'), '; tôles (points, os, états, octets) :', toles)
print('monde (première, dernière) :', mondes[:1], mondes[-1:])
print('tenues (id, tenue, pièces) :', tenues[:3], '...' if len(tenues) > 3 else '')
print('états :', etats[:4])
for t, p in trace[:5]: print(f'  {suivi} à {t:.2f} s :', [round(x, 2) for x in p])
