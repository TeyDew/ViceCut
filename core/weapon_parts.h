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
/// Un objet d'inventaire tel que le jeu l'écrit : lui, ce que c'est, dans quoi il est, à quel emplacement, et s'il y est accroché. Une pièce décrochée reste dans
/// la liste, et une neuve y arrive décrochée.
struct alignas(16) Objet {
    uint32_t cle[4]{}, quoi = 0, dans[4]{}, ou = 0, accroche = 0, reste[21]{};
    Cle lui() const { return {cle[0] | uint64_t(cle[1]) << 32, cle[2] | uint64_t(cle[3]) << 32}; }
    Cle pere() const { return {dans[0] | uint64_t(dans[1]) << 32, dans[2] | uint64_t(dans[3]) << 32}; }
};
static_assert(sizeof(Objet) == 128);
constexpr int AU_PLUS = 40;

inline bool enfant(int sac, Cle de, int n, Objet& o) { return o = {}, vh::appel<bool>(jeu::INVENTORY_GET_INVENTORY_ITEM_CHILD, sac, &de, n, &o) && o.lui(); }
inline void descendre(int sac, Cle de, int fond, std::vector<Piece>& l) {
    Objet o;
    for (int k = 0; k < AU_PLUS && l.size() < size_t(AU_PLUS) && enfant(sac, de, k, o); k++)
        if (o.accroche) {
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
    for (int k = 0; k < AU_PLUS && enfant(sac, chassis.lui(), k, o); k++) l.push_back({o.lui(), {o.ou, o.quoi}, o.accroche != 0});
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
/// Donne à l'arme que QUI a en main les pièces VOULUES. ATTENDRE laisse passer une image, faux : on arrête là. Celles que le jeu n'a pas voulues au bout de
/// quelques secondes laissent leur place à celles d'avant, et EUES dit alors lesquelles elle a. Faux : rien n'a pu être fait. L'arme affichée ne change qu'une
/// fois rangée puis ressortie.
template <class Attendre, class Heure>
bool monter(const Entite& qui, uint32_t arme, std::vector<Piece> voulues, std::vector<Piece>& eues, Attendre&& attendre, Heure&& heure) {
    const int sac = sacDe(qui);
    const Cle une = enMain(qui, arme, sac);
    const std::vector<Piece> avant = eues = piecesDe(sac, une);
    if (avant.empty()) return false;
    std::sort(voulues.begin(), voulues.end());
    const std::vector<Piece> toutes = voulues;
    std::set<Piece> demandees;
    for (int tour = 0; tour < 2; tour++) {
        const auto de = heure();
        for (int i = 0; (eues = piecesDe(sac, une)) != voulues && heure() - de < 3000; i++) {
            if (i % 5 == 0 && ajuster(sac, une, voulues, demandees) < 0) return false;
            if (!attendre()) return false;
        }
        if (eues == voulues || tour) break;
        for (size_t k = 0; k < voulues.size();) {
            if (std::count(eues.begin(), eues.end(), voulues[k])) { k++; continue; }
            const auto q = std::find_if(avant.begin(), avant.end(), [&](const Piece& a) { return a.ou == voulues[k].ou; });
            if (q != avant.end()) voulues[k++] = *q;
            else voulues.erase(voulues.begin() + ptrdiff_t(k));
        }
        std::sort(voulues.begin(), voulues.end());
    }
    return eues == voulues && (eues != avant || eues == toutes);  // restée à moitié démontée, elle ne dit rien de ce que le jeu accepte
}
/// Combien de fois on a demandé en vain une arme en main, un essai toutes les 200 ms. Mesuré : elle vient en cinq essais et une quarantaine d'images au plus, ou
/// jamais, même quand le jeu dit que la copie l'a. Les images comptent aussi : dans un export lent, un essai n'en dure qu'une.
struct Essais {
    static constexpr int FIN = 60, VITE = 10, IMAGES = 60;
    int n = 0;
    long long depuis = 0;
    bool avait = false, liee = false;
    void zero() { *this = {}; }
    void lien(bool oui) {  // l'objet qu'elle avait vient de partir : on repart de rien
        if (liee && !oui) zero();
        liee = oui;
    }
    bool assez() const { return n >= FIN; }
    /// Un essai de plus. Vrai : on ne l'attend plus, elle est à refaire à part. S'il reste peu de places (SERRE), on attend encore : la refaire en demande.
    bool rate(bool la, bool copie, bool serre, long long image) {
        if (la && !avait) avait = true, n = 0;  // il vient de la recevoir : elle n'a pas encore eu le temps de venir
        if (!n++) depuis = image;
        if (!la) return n >= (copie ? 12 : 3);
        return assez() || (copie && !serre && n >= VITE && image - depuis >= IMAGES);
    }
};
}  // namespace monture
