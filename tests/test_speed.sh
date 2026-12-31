# la vitesse choisie au montage : la prise et l'horloge du jeu avancent à la cadence demandée, et s'arrêtent à la fin du passage
cd "$(dirname "$0")/.."
D=${1:-mods}
etat() { echo "titre $1"; echo "labo acteurs"; echo monde; }
(echo "attendre 3000"; echo "labo enregistrer on"; echo "attendre 9000"; echo "labo enregistrer off"; echo "attendre 700"
 sleep 13.5; N=$(ls tests/$D/vicecut/prises/*.prise | tail -1 | xargs basename | sed 's/.prise//')
 echo "labo pause 0"; echo "attendre 200"; echo "labo lire ouvrir $N 0 0"; echo "attendre 3000"
 essai() { echo "labo lire aller 0"; echo "labo lire $2"; echo "attendre 1500"; echo "labo lire jouer"; echo "attendre $3"; etat "$1"; echo "labo lire pause"; echo "attendre 600"; }
 essai normale "vitesse" 2000; essai moitie "vitesse 0 0,0.5" 2000; essai dixieme "vitesse 0 0,0.1" 2000; essai double "vitesse 0 0,2" 2000
 essai "borne_a_1.5" "vitesse 1.5 0,2" 2000; essai "rampe_0.25_a_2_en_4s" "vitesse 0 0,0.25;4,2" 2000; essai fois_dix "vitesse 0 0,10" 500
 echo "labo lire fermer"; echo "labo pause off"; echo "attendre 700"; echo "titre ferme"; echo monde; echo fin) |
 FAUX_VICEHOOK=1 VICECUT_DISCRET=1 timeout 75 ./build/fake_game.exe "$(cygpath -w "$PWD/tests/$D")" 200 200 1280 720 > tests/$D/vitesse.txt
grep -a "titre\|labo> t \|monde>" tests/$D/vitesse.txt | sed 's/ ; caméra.*vitesse/ vitesse/; s/créées.*vitesse/horloge/; s/|.*//; s/ ; modèles.*//'
grep -a "échou\|panne" tests/$D/vicecut/journal.txt | tail -3
