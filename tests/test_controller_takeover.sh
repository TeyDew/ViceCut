# MFG Unlocker reprend la manette une seconde après le lancement : le menu doit continuer de l'écouter
cd "$(dirname "$0")/.."; D=tests/mods2; rm -f $D/vicecut/journal.txt
A() { echo "attendre $1"; }; B() { echo "manette $1 $2 $3"; A 350; }
( A 6000; echo ecraser; A 2200; B 8 1 4; A 900; echo etat; B 4 0 0; B 48 0 0; A 500; echo etat; echo fin ) |
 FAUX_VICEHOOK=1 FAUX_MANETTE=1 VICECUT_FAUSSE_MANETTE=1 VICECUT_DISCRET=1 timeout 40 ./build/fake_game.exe "$(cygpath -w "$PWD/tests/mods2")" 1 1 960 540 | grep -o "ecraser.*\|menu_ou_editeur=[01]"
grep -a "manette\|DualSense" $D/vicecut/journal.txt | cut -c1-140
