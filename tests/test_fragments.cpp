// Essai de l'ordre dans lequel on casse la copie d'un objet de la carte (fragments.h), sans le jeu.
#include "../core/fragments.h"
#include <cstdio>
#include <vector>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
int main() {
    using namespace fragments;
    Casse c;
    std::vector<int> essais, quand;
    int jeu = 5000;
    for (int n = 0; n < 2000; n++, jeu += 7, c.passages++) if (const int k = c.suivant(jeu); k >= 0) essais.push_back(k), quand.push_back(n);
    verifier(essais == std::vector<int>({3, 2, 1, 0}), "le 3 d'abord, puis chacun une seule fois");
    verifier(quand.size() == 4 && quand[0] == ATTENTE + RELAIS, "rien avant que l'objet de la carte ait pu prendre le rôle");
    bool espace = true;
    for (size_t k = 1; k < quand.size(); k++) espace &= (quand[k] - quand[k - 1]) * 7 >= DELAI;
    verifier(espace, "une seconde du jeu entre deux essais, à 144 images/s aussi");
    verifier(c.fini(jeu), "puis on renonce");
    Casse f;
    int n = 0;
    for (int k = 0; k < 2000; k++, f.passages++) n += f.suivant(5000) >= 0;
    verifier(n == 1 && !f.fini(5000), "le jeu arrêté : un seul morceau cassé, jamais les suivants");
    return fautes;
}
