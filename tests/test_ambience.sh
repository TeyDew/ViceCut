# l'heure, la météo et les effets choisis au montage : posés, dosés, relâchés à la sortie du passage et à la fermeture
cd "$(dirname "$0")/.."
D=${1:-mods}
(echo "attendre 3000"; echo "labo enregistrer on"; echo "attendre 4000"; echo "labo enregistrer off"; echo "attendre 700"
 sleep 8.5; N=$(ls tests/$D/vicecut/prises/*.prise | tail -1 | xargs basename | sed 's/.prise//')
 echo "labo pause 0.001"; echo "attendre 200"; echo "labo lire ouvrir $N 1.0 0"; echo "attendre 2500"; echo "titre origine"; echo monde
 echo "labo lire monde 0 8 0 0 2f55e2be"; echo "attendre 300"; echo "titre 8h_pluie"; echo monde
 echo "labo lire monde 0 23 59 1 0"; echo "attendre 300"; echo "titre 23h59_fige"; echo monde
 echo "labo lire effets 12c52ebe,s,0,0,2,0.5,0,0;cc6151cd,d,0,0,9,-0.3,0,0;9dddb2f5,c,2,0,9,1,2,0"; echo "attendre 300"; echo "titre trois_effets_a_1s"; echo monde
 echo "labo lire aller 2.5"; echo "attendre 700"; echo "titre deux_effets_a_2.5s"; echo monde
 echo "labo lire effets"; echo "labo lire monde"; echo "attendre 300"; echo "titre rien"; echo monde
 echo "labo lire effets 12c52ebe,s,0,0,9,1,0,0;n'importe,quoi"; echo "attendre 300"; echo "titre un"; echo monde
 echo "labo lire fermer"; echo "labo pause off"; echo "attendre 700"; echo "titre ferme"; echo monde; echo fin) |
 FAUX_VICEHOOK=1 VICECUT_DISCRET=1 timeout 60 ./build/fake_game.exe "$(cygpath -w "$PWD/tests/$D")" 200 200 1280 720 | grep -a "titre\|monde>\|^[a-z0-9_.]*$" | sed 's/créées.*heure/heure/; s/joueur dans.*météo/météo/'
grep -a "échou\|retenus" tests/$D/vicecut/journal.txt | tail -3
