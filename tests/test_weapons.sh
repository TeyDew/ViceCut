# les armes : enregistrées en main, puis rangées, perdues, ou leur porteur parti
cd "$(dirname "$0")/.."
Z() { echo "labo pause 0.001"; echo "attendre 200"; echo "labo lire ouvrir $N 1.0 0"; echo "attendre 2500"; echo "titre $1"; echo monde; echo "cache 1205"; echo "cache 1206"; echo "labo pause off"; echo "attendre 500"; echo monde; echo "cache 1205"; }
(echo "attendre 3000"; echo "labo enregistrer on"; echo "attendre 4000"; echo "labo enregistrer off"; echo "attendre 700"
 sleep 8.5; N=$(ls tests/mods/vicecut/prises/*.prise | tail -1 | xargs basename | sed 's/.prise//')
 echo "mains 1000 0"; echo "mains 1004 0"; Z rangees
 echo "mains 1000 -1"; echo "partir 1004 1004"; Z perdue_et_parti
 # les tirs : lus une fois en entier, puis retour au début (rien ne repart), puis relus ; l'arme rangée entre-temps revient en main
 echo "labo pause 0.001"; echo "attendre 200"; echo "labo lire ouvrir $N 0 0"; echo "attendre 2500"; echo "titre tirs"; echo monde; echo "labo lire jouer"; echo "attendre 4500"; echo monde
 echo "mains 1000 0"; echo "labo lire aller 0.5"; echo "attendre 900"; echo "titre retour"; echo monde; echo "labo lire jouer"; echo "attendre 4500"; echo monde; echo "labo pause off"; echo "attendre 600"; echo "titre ferme"; echo monde; echo fin) |
 FAUX_VICEHOOK=1 VICECUT_DISCRET=1 timeout 75 ./build/fake_game.exe "$(cygpath -w "$PWD/tests/mods")" 200 200 1280 720
grep -a "arme\|échou\|coups" tests/mods/vicecut/journal.txt
