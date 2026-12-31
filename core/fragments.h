// fragments.h : un objet de la carte qui casse os par os (un grillage, un tas de palmes), et sa copie.
//
// Le jeu ne donne ses os à un tel objet qu'au premier choc. La copie que l'on crée n'en prend jamais : elle n'a rien à plier, et tout le grillage
// disparaissait au moment du choc. _DAMAGE_OBJECT_FRAGMENT_BY_INDEX en casse un composant : les os viennent, et le dessin les suit.
// Vu dans le jeu : réparée aussitôt (FIX_OBJECT_FRAGMENT), elle garde ses os, mais son dessin reste celui de l'objet intact. Elle reste donc cassée.
#pragma once

namespace fragments {
constexpr int ATTENTE = 30, PAS = 10, ASSEZ = 150;  // en passages du script : le temps que ses os viennent seuls ; entre deux essais ; après quoi on renonce
/// Le composant à casser après N passages sans os, ou -1. Le 3 d'abord : c'est lui qui a marché ; un petit objet n'en a pas autant.
constexpr int composant(int n) {
    if (n < ATTENTE || n >= ASSEZ || (n - ATTENTE) % PAS) return -1;
    const int k = (n - ATTENTE) / PAS;
    return k < 4 ? 3 - k : k;
}
}  // namespace fragments
