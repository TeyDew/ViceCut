# Fabrique ui/models.txt : le nom de chaque modèle du jeu, rangé par famille.
#   python tests/make_models.py <dossier de vicehook>/menu/spawnlist.h
# Les noms viennent de ViceHook (licence MIT, (c) 2026 Ethan Aldrich).
import re, sys
from pathlib import Path
h = Path(sys.argv[1]).read_text(encoding='utf-8')
modeles = {m[1]: re.findall(r'\{"([^"]+)", 0x([0-9A-F]+)ull', m[2]) for m in re.finditer(r'inline const SpawnModel (\w+)\[\] = \{(.*?)\n\};', h, re.S)}
groupes = {m[1]: re.findall(r'\{"([^"]*)", (\w+), \d+\}', m[2]) for m in re.finditer(r'inline const SpawnGroup (\w+)\[\] = (\{.*?\});\n', h, re.S)}
vus, lignes = set(), ['Noms des modeles : ViceHook (MIT, (c) 2026 Ethan Aldrich). Fait par tests/make_models.py.']
for titre, g in re.findall(r'\{"([^"]*)", (kG\d+), \d+\}', h):
    for nom, tableau in groupes[g]:
        lot = [(n, k) for n, k in modeles[tableau] if k not in vus]
        vus.update(k for _, k in lot)
        if lot: lignes += [f'#{titre}/{nom}'] + [f'{k.lower()} {n}' for n, k in lot]
sortie = Path(__file__).parent.parent / 'ui' / 'models.txt'
sortie.write_text('\n'.join(lignes) + '\n', encoding='utf-8', newline='\n')
print(len(vus), 'modèles,', sortie.stat().st_size // 1024, 'Ko')
