// Les pièces d'une arme : canon, viseur, crosse, chargeur, lampe…
//
// L'objet que l'on voit en main ne les dit pas. L'inventaire de celui qui la tient, si : l'arme y a un enfant, son châssis, et chaque pièce est un enfant du
// châssis, rangée dans l'emplacement qui lui revient. Le jeu les choisit en donnant l'arme, au hasard pour un policier : sans elles, l'arme rejouée n'a ni le
// même canon ni le même viseur que la vraie.
#pragma once
#include "vicehook.h"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <set>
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
/// L'arme que QUI a en main, celle-là même s'il en a deux du même nom. Vide : il ne tient pas l'arme ARME.
inline Cle enMain(const Entite& qui, uint32_t arme, int sac) {
    Objet o;
    if (!arme || !sac || !vh::appel<bool>(jeu::GET_PED_WEAPON_GUID_AT_ATTACH_POINT, qui, &o, 0, false)) return {};
    const Cle une = o.lui();
    return une && vh::appel<bool>(jeu::INVENTORY_GET_INVENTORY_ITEM, sac, &une, &(o = {}), false) && o.quoi == arme ? une : Cle{};
}
inline int sacDe(const Entite& qui) { return vh::appel<int>(jeu::INVENTORY_GET_INVENTORY_ID_FROM_PED, qui); }
inline std::vector<Piece> piecesDe(int sac, Cle arme) {
    std::vector<Piece> l;
    if (arme) descendre(sac, arme, 1, l);  // plus bas, ajuster ne saurait pas où les remettre
    std::sort(l.begin(), l.end());
    return l;
}
/// Celles de l'arme ARME que QUI a en main, dans l'ordre des emplacements. Vide : il ne l'a pas en main, ou le jeu ne le dit pas encore.
inline std::vector<Piece> lire(const Entite& qui, uint32_t arme) {
    const int sac = arme ? sacDe(qui) : 0;
    return piecesDe(sac, enMain(qui, arme, sac));
}
constexpr uint32_t RAISON = 0xE4DF46D5;  // « default », celle des scripts du jeu
/// Une ligne « ajouter » d'une demande d'inventaire, comme les scripts du jeu la donnent : le jeu la lit pendant l'appel et n'en garde rien.
struct Ligne {
    const void* genre;
    uint32_t raison = RAISON, a[6]{}, quoi = 0, combien = 1, dans[4]{}, ou = 0, b[2]{};
    const void* suite = nullptr;
};
static_assert(offsetof(Ligne, quoi) == 0x24 && offsetof(Ligne, dans) == 0x2C && offsetof(Ligne, ou) == 0x3C && offsetof(Ligne, suite) == 0x48);
/// Demande une pièce neuve dans l'emplacement OU de DANS.
inline void ajouter(int sac, Cle dans, Piece p) {
    static const uint64_t GENRE[32]{0, 0, 0xD21B3990DF027728};
    Ligne l{GENRE};
    l.quoi = p.quoi, l.ou = p.ou, memcpy(l.dans, &dans, 16);
    const int t = vh::appel<int>(jeu::INVENTORY_TRANSACTION_BEGIN, sac, RAISON, -1);
    if (t < 0) return;
    vh::appel<int>(jeu::INVENTORY_TRANSACTION_ADD, t, &l);
    vh::appel<int>(jeu::INVENTORY_TRANSACTION_COMMIT, t);  // vide, le jeu la jette
}
inline int accrocher(int sac, Cle c, bool oui) { return vh::appel<int>(jeu::INVENTORY_EQUIP_ITEM_WITH_GUID, sac, &c, oui, RAISON); }
/// Demande au jeu ce qui manque pour que l'arme UNE ait les pièces VOULUES. Combien de demandes, 0 : elle les a, -1 : son châssis n'est pas le même.
/// Le jeu les fait plus tard : à redire quelques images après, jusqu'à 0. DEMANDEES : les pièces neuves déjà demandées, pour ne pas les fabriquer deux fois.
inline int ajuster(int sac, Cle une, const std::vector<Piece>& voulues, std::set<Piece>& demandees) {
    Objet chassis, o;
    if (!enfant(sac, une, 0, chassis) || !std::count(voulues.begin(), voulues.end(), Piece{chassis.ou, chassis.quoi})) return -1;
    struct Place { Cle c; Piece p; bool la; };
    std::vector<Place> l;
    for (int k = 0; k < AU_PLUS && enfant(sac, chassis.lui(), k, o); k++) l.push_back({o.lui(), {o.ou, o.quoi}, enPlace(sac, chassis.lui(), o)});
    int n = 0;
    for (const Place& q : l) if (q.la && !std::count(voulues.begin(), voulues.end(), q.p)) accrocher(sac, q.c, false), n++;
    for (const Piece& v : voulues) {
        if (v == Piece{chassis.ou, chassis.quoi} || std::any_of(l.begin(), l.end(), [&](const Place& q) { return q.la && q.p == v; })) continue;
        const auto rangee = std::find_if(l.begin(), l.end(), [&](const Place& q) { return q.p == v; });
        n++;
        if (rangee != l.end()) accrocher(sac, rangee->c, true);
        else if (demandees.insert(v).second) ajouter(sac, chassis.lui(), v);
    }
    return n;
}
/// Donne à l'arme que QUI a en main les pièces VOULUES. ATTENDRE laisse passer une image, faux : on arrête là. Combien le jeu en a refusé, à la place desquelles
/// l'arme garde les siennes, -1 : rien n'a pu être fait. L'arme affichée ne change qu'une fois rangée puis ressortie.
template <class Attendre>
int monter(const Entite& qui, uint32_t arme, std::vector<Piece> voulues, Attendre&& attendre) {
    const int sac = sacDe(qui);
    Cle une;
    for (int i = 0; i < 60 && !(une = enMain(qui, arme, sac)); i++) if (!attendre()) return -1;
    const std::vector<Piece> avant = piecesDe(sac, une);
    if (avant.empty()) return -1;
    std::sort(voulues.begin(), voulues.end());
    std::set<Piece> demandees;
    int refusees = 0;
    for (int tour = 0; tour < 2; tour++) {
        std::vector<Piece> ici = avant;
        for (int i = 0; i < 120 && (ici = piecesDe(sac, une)) != voulues; i++) {
            if (i % 20 == 0 && ajuster(sac, une, voulues, demandees) < 0) return -1;
            if (!attendre()) return -1;
        }
        if (ici == voulues || tour) break;
        const auto a = [](const std::vector<Piece>& l, uint32_t ou) { return std::find_if(l.begin(), l.end(), [&](const Piece& q) { return q.ou == ou; }); };
        for (size_t k = 0; k < voulues.size();) {
            if (std::count(ici.begin(), ici.end(), voulues[k])) { k++; continue; }
            refusees++;
            if (const auto q = a(avant, voulues[k].ou); q != avant.end()) voulues[k++] = *q;
            else voulues.erase(voulues.begin() + ptrdiff_t(k));
        }
        std::sort(voulues.begin(), voulues.end());
    }
    return refusees;
}
}  // namespace monture
