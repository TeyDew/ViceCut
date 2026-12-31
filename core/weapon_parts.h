// Les pièces d'une arme : canon, viseur, crosse, chargeur, lampe…
//
// L'objet que l'on voit en main ne les dit pas. L'inventaire de celui qui la tient, si : l'arme y a un enfant, son châssis, et chaque pièce est un enfant du
// châssis, rangée dans l'emplacement qui lui revient. Le jeu les choisit en donnant l'arme, au hasard pour un policier : sans elles, l'arme rejouée n'a ni le
// même canon ni le même viseur que la vraie.
#pragma once
#include "vicehook.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace monture {
struct Cle {
    uint64_t a = 0, b = 0;
    bool operator==(const Cle& o) const { return a == o.a && b == o.b; }
    explicit operator bool() const { return a && b; }
};
struct Piece {
    uint32_t ou = 0, quoi = 0;  // l'emplacement, et ce qui y est
    auto operator<=>(const Piece&) const = default;
};
/// Un objet d'inventaire tel que le jeu l'écrit : lui, ce que c'est, dans quoi il est et à quel emplacement.
struct alignas(16) Objet {
    uint32_t cle[4]{}, quoi = 0, dans[4]{}, ou = 0, reste[22]{};
    Cle lui() const { return {cle[0] | uint64_t(cle[1]) << 32, cle[2] | uint64_t(cle[3]) << 32}; }
    Cle pere() const { return {dans[0] | uint64_t(dans[1]) << 32, dans[2] | uint64_t(dans[3]) << 32}; }
};
static_assert(sizeof(Objet) == 128);
constexpr int AU_PLUS = 40;

inline bool enfant(int sac, Cle de, int n, Objet& o) { return o = {}, vh::appel<bool>(jeu::INVENTORY_GET_INVENTORY_ITEM_CHILD, sac, &de, n, &o) && o.lui(); }
/// Une pièce décrochée reste dans la liste : seule celle que le jeu dit en place compte.
inline bool enPlace(int sac, Cle de, const Objet& o) {
    for (int k = 0; k < 4; k++) {
        Objet q;
        if (!vh::appel<bool>(jeu::INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT, sac, &de, o.ou, k, &q)) return false;
        if (q.lui() == o.lui()) return true;
    }
    return false;
}
inline void descendre(int sac, Cle de, int fond, std::vector<Piece>& l) {
    Objet o;
    for (int k = 0; k < AU_PLUS && l.size() < size_t(AU_PLUS) && enfant(sac, de, k, o); k++)
        if (enPlace(sac, de, o)) {
            l.push_back({o.ou, o.quoi});
            if (fond > 0) descendre(sac, o.lui(), fond - 1, l);
        }
}
/// Celles de l'arme ARME que QUI a sur lui, dans l'ordre des emplacements. Vide : il ne l'a pas, le jeu ne le dit pas, ou il en a deux de ce nom aux pièces
/// différentes, et rien ne dit laquelle il tient.
inline std::vector<Piece> lire(const Entite& qui, uint32_t arme) {
    std::vector<Piece> l;
    const int sac = arme ? vh::appel<int>(jeu::INVENTORY_GET_INVENTORY_ID_FROM_PED, qui) : 0;
    Objet o;
    if (!sac || !vh::appel<bool>(jeu::GET_BEST_PED_WEAPON_IN_INVENTORY, qui, true, &o, true) || !o.lui()) return l;
    const Cle une = o.lui();
    if (!vh::appel<bool>(jeu::INVENTORY_GET_INVENTORY_ITEM, sac, &une, &o, false) || !o.pere()) return l;
    const Cle toutes = o.pere();
    bool deja = false;
    for (int k = 0; k < AU_PLUS && enfant(sac, toutes, k, o); k++) {
        if (o.quoi != arme) continue;
        std::vector<Piece> q;
        descendre(sac, o.lui(), 2, q);
        std::sort(q.begin(), q.end());
        if (std::exchange(deja, true) && q != l) return {};
        l = std::move(q);
    }
    return l;
}
}  // namespace monture
