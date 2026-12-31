// Au nom de qui. « Tout le monde ignore le joueur », « la police l'ignore », « rien ne le blesse », « on ne le voit pas », « il ne bouge plus » : le jeu ne garde
// pas un oui ou un non, mais la liste des scripts qui le demandent (raison = numéro du script + 0x48391B87 pour les deux premiers, game+0x3E96610 et 0x3E95C70).
// Seul celui qui a demandé peut retirer. Or ViceHook fait tourner ViceCut par-dessus un script du jeu, et en prend un autre quand celui-là s'arrête : ce qui a
// été demandé à l'ouverture de l'éditeur restait alors jusqu'au redémarrage du jeu, et les vendeurs ne réagissaient plus à une arme.
//
// On retient donc sous quels numéros l'éditeur a tourné, et à la fin chacun retire ce qu'il a pu demander.
#pragma once
#include "vicehook.h"

#include <algorithm>
#include <vector>

namespace nom {
constexpr uint64_t GET_ID_OF_THIS_THREAD = 0x9410969FAAADA3CB;
inline std::vector<uint32_t> g_noms;
inline int g_rendus = 0, g_partis = 0;

inline uint32_t present() { return uint32_t(vh::appel<int>(GET_ID_OF_THIS_THREAD)); }
/// L'éditeur est ouvert : à chaque passage.
inline void noter() {
    const uint32_t n = present();
    if (n && std::find(g_noms.begin(), g_noms.end(), n) == g_noms.end()) g_noms.push_back(n);
}
inline bool commeLui(uint32_t n, uint64_t quoi, const Entite& e, bool oui) {
    const uint64_t c[3]{e.a, e.b, oui};
    return vh::scriptNativeAs && vh::scriptNativeAs(n, quoi, c, 3, nullptr, 0);
}
/// L'éditeur est fermé, le joueur rendu : rien ne doit rester sous un autre nom. Rend combien de noms ont été repris.
inline int rendre(const Entite& moi) {
    const uint32_t ici = present();
    int faits = 0;
    for (uint32_t n : g_noms) {
        if (n == ici || !moi) continue;
        bool ok = commeLui(n, jeu::SET_EVERYONE_IGNORE_PLAYER, moi, false);
        if (ok) commeLui(n, jeu::SET_POLICE_IGNORE_PLAYER, moi, false), commeLui(n, jeu::SET_ENTITY_INVINCIBLE, moi, false), commeLui(n, jeu::FREEZE_ENTITY_POSITION, moi, false), commeLui(n, jeu::SET_ENTITY_VISIBLE, moi, true);
        ok ? (faits++, g_rendus++) : g_partis++;  // un script fini n'a plus de nom
    }
    g_noms.clear();
    return faits;
}
}  // namespace nom
