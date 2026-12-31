// fragments.h : un objet de la carte qui casse os par os (un grillage, un tas de palmes), et sa copie.
//
// Le jeu ne donne ses os à un tel objet qu'au premier choc. La copie que l'on crée n'en prend jamais : elle n'a rien à plier, et tout le grillage
// disparaissait au moment du choc. _DAMAGE_OBJECT_FRAGMENT_BY_INDEX en casse un composant : les os viennent, et le dessin les suit.
// Vu dans le jeu : réparée aussitôt (FIX_OBJECT_FRAGMENT), elle garde ses os, mais son dessin reste celui de l'objet intact. Elle reste donc cassée.
#pragma once

namespace fragments {
// Les os sont vus 0,25 à 0,4 s après la casse : on n'en casse pas un deuxième avant, il ferait tomber un vrai morceau.
constexpr int SEULS = 150, ATTENTE = 30, RELAIS = 10, DELAI = 1000, ESSAIS = 4;
struct Casse {
    int passages = 0, essais = 0, a = 0;  // A : le dernier essai, à l'horloge du jeu, qui s'arrête avec lui
    bool fini(int horloge) const { return essais >= ESSAIS && horloge - a >= DELAI; }
    /// Le composant à casser maintenant, ou -1. Le 3 d'abord : c'est lui qui a marché ; un petit objet n'en a pas autant. RELAIS : une fois figée, l'objet
    /// de la carte a le temps de prendre le rôle s'il a ses os, lui (jouerOriginal).
    int suivant(int horloge) {
        if (passages < ATTENTE + RELAIS || essais >= ESSAIS || (essais && horloge - a < DELAI)) return -1;
        return a = horloge, 3 - essais++;
    }
};
}  // namespace fragments
