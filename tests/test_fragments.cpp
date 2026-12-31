// Essai de l'ordre dans lequel on casse la copie d'un objet de la carte (fragments.h), sans le jeu.
#include "../core/fragments.h"
#include <cstdio>
#include <vector>
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }
int main() {
    using namespace fragments;
    std::vector<int> essais, quand;
    for (int n = 0; n < 1000; n++) if (const int c = composant(n); c >= 0) essais.push_back(c), quand.push_back(n);
    verifier(essais == std::vector<int>({3, 2, 1, 0, 4, 5, 6, 7, 8, 9, 10, 11}), "le 3 d'abord, puis chacun une seule fois");
    verifier(quand.front() == ATTENTE && quand.back() < ASSEZ, "rien avant l'attente, rien après avoir renoncé");
    bool espace = true;
    for (size_t k = 1; k < quand.size(); k++) espace &= quand[k] - quand[k - 1] == PAS;
    verifier(espace, "le jeu a le temps de donner les os entre deux essais");
    return fautes;
}
