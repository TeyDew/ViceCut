// breakage.h : ce qui casse sur place dans un objet de la carte (les lampes d'un lampadaire, un panneau de verre).
//
// L'objet ne bouge pas et rien de suivi ne s'en détache : ni props.h ni les os ne le voient. Le jeu le garde cassé jusqu'à ce qu'il recharge le coin, et la balle
// rejouée casse pour de vrai. La prise note donc quelles parties manquent, et la relecture remet l'objet dans cet état-là.
//
//   objet : +0xB0 bit 4, il peut casser, et +0x38 dit alors comment ; là : +0x1A8 son modèle, +0x170 son état (nul tant que rien ne l'a touché)
//   modèle : +0x34 et +0x36 combien de parties et de morceaux, +0x28 les morceaux (0x50 octets, +0x48 leur partie) ; état : +0x180 un mot par partie, 0xFFFF quand elle manque
// C'est ce que lisent FIX_OBJECT_FRAGMENT et _DAMAGE_OBJECT_FRAGMENT_BY_INDEX.
#pragma once
#include "bushes.h"
#include "props.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace bris {
constexpr int PARTIES = 128;
constexpr float LOIN = 150;
struct Masque {
    uint64_t m[2]{};
    bool operator==(const Masque& o) const { return m[0] == o.m[0] && m[1] == o.m[1]; }
    explicit operator bool() const { return m[0] || m[1]; }
    Masque operator|(const Masque& o) const { return {{m[0] | o.m[0], m[1] | o.m[1]}}; }
    Masque sans(const Masque& o) const { return {{m[0] & ~o.m[0], m[1] & ~o.m[1]}}; }
    bool a(int i) const { return m[i / 64] >> (i % 64) & 1; }
    void mettre(int i) { m[i / 64] |= 1ull << (i % 64); }
};
#pragma pack(push, 1)
/// Identifiant nul : rien, sinon que cette prise les note. DEJA : il était déjà cassé la première fois que la prise l'a vu. DEPUIS : cela fait tant de secondes.
struct Bloc { uint64_t identifiant; float p[3]; Masque parties; uint8_t deja; float depuis; };
#pragma pack(pop)
/// Ce qui manque à partir de T, selon une couche du clip ; 0 : le clip lui-même.
struct Etat { float t; Masque m; int couche = 0; };
using Etats = std::vector<Etat>;

/// Les parties qui manquent à l'objet ; faux s'il ne peut pas casser.
inline bool lire(const uint8_t* e, Masque& r) {
    __try {
        r = {};
        if (!(e[0xB0] & 0x10)) return false;
        const auto ptr = [](const uint8_t* o, size_t ou) { const uint8_t* x; memcpy(&x, o + ou, 8); return x; };
        const uint8_t* i = ptr(e, 0x38);
        if (!i) return false;
        const uint8_t* etat = ptr(i, 0x170);
        if (!etat) return true;
        const uint8_t *modele = ptr(i, 0x1A8), *l = ptr(etat, 0x180);
        int16_t n;
        memcpy(&n, modele + 0x34, 2);
        if (n < 1 || n > PARTIES || !l) return false;
        for (int k = 0; k < n; k++) {
            uint16_t x;
            memcpy(&x, l + k * 2, 2);
            if (x == 0xFFFF) r.mettre(k);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = {};
        return false;
    }
}
/// Le premier morceau de la partie G, celui que l'on donne à casser ; -1 s'il n'y en a pas.
inline int morceauDe(const uint8_t* e, int g) {
    __try {
        const auto ptr = [](const uint8_t* o, size_t ou) { const uint8_t* x; memcpy(&x, o + ou, 8); return x; };
        const uint8_t* modele = ptr(ptr(e, 0x38), 0x1A8);
        uint16_t n;
        memcpy(&n, modele + 0x36, 2);
        const uint8_t* l = ptr(modele, 0x28);
        for (int k = 0; k < n && k < 1024; k++) {
            uint16_t x;
            memcpy(&x, l + size_t(k) * 0x50 + 0x48, 2);
            if (x == g) return k;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return -1;
}
/// Quand une lampe casse, le jeu note sa lumière comme morte, et FIX_OBJECT_FRAGMENT la laisse morte. On efface cette note, comme le fait le jeu quand il répare lui-même.
///   fiche des lumières de l'objet : +0x2C et +0x30 ses lumières, +0x3C et +0x40 ses groupes
///   lumière : son état à +0xF0, ou à l'octet 1 de ce que +0xF0 désigne quand +0xF9 a le bit 0 ; groupe : +0xF4 combien, +0xF8 des morceaux de 0x50 octets, état à +0x44
///   état : bit 0 morte, bit 1 allumée
using FicheFn = uint8_t* (*)(uint32_t);
inline FicheFn g_fiche;
inline long g_rallumees = 0;
inline uint8_t* fiche(const uint8_t* e) {
    static bool cherche = false;
    if (!cherche && vh::patternFind) {
        cherche = true;
        int n = 0;
        const auto p = static_cast<const uint8_t*>(vh::patternFind("56 48 83 EC 20 48 85 C9 74 25 48 89 CE E8 ? ? ? ? 8B 8E 9C 00 00 00 E8 ? ? ? ? 48 85 C0 74 ? 48 89 C1 48 83 C4 20 5E E9", &n));
        if (p && n == 1) {
            int32_t d;
            memcpy(&d, p + 0x19, 4), g_fiche = reinterpret_cast<FicheFn>(const_cast<uint8_t*>(p) + 0x1D + d);
        }
    }
    uint32_t id;
    memcpy(&id, e + 0x9C, 4);
    return g_fiche ? g_fiche(id) : nullptr;
}
/// Combien de lumières l'objet porte, et combien sont mortes. RALLUMER : elles ne le sont plus.
struct Lumieres { int combien = -1, mortes = 0, allumees = 0; };
inline Lumieres lumieres(const uint8_t* e, bool rallumer = false) {
    Lumieres r;
    __try {
        const auto lire4 = [](const uint8_t* o, size_t ou) { uint32_t x; memcpy(&x, o + ou, 4); return x; };
        const auto ptr = [](const uint8_t* o, size_t ou) { uint8_t* x; memcpy(&x, o + ou, 8); return x; };
        const uint8_t* f = fiche(e);
        if (!f) return r;
        r.combien = int(lire4(f, 0x2C));
        for (uint32_t k = 0; k < lire4(f, 0x2C) && k < 256; k++) {
            uint8_t* l = ptr(ptr(f, 0x30), k * 8);
            uint8_t* etat = l[0xF9] & 1 ? ptr(l, 0xF0) + 1 : l + 0xF0;
            r.mortes += *etat & 1, r.allumees += (*etat & 3) == 2;
            if (rallumer && *etat & 1) *etat &= 0xFE, g_rallumees++;
        }
        for (uint32_t k = 0; rallumer && k < lire4(f, 0x3C) && k < 256; k++) {
            const uint8_t* g = ptr(ptr(f, 0x40), k * 8);
            for (uint32_t m = 0; m < lire4(g, 0xF4) && m < 256; m++)
                if (uint8_t& etat = ptr(g, 0xF8)[0x44 + m * 0x50]; etat & 1) etat = (etat & 0xFC) | 2;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return r;
}
inline long g_repares = 0, g_casses = 0;
inline void reparer(const Entite& x, const uint8_t* e) { vh::appel(buissons::REPARER, x), g_repares++, lumieres(e, true); }
inline void casser(const Entite& x, const uint8_t* e, const Masque& m) {
    for (int g = 0; g < PARTIES; g++) {
        if (!m.a(g)) continue;
        if (const int k = morceauDe(e, g); k >= 0) vh::appel(buissons::CASSER, x, k), g_casses++;
    }
}

/// L'état voulu à l'instant T : ce que chaque couche a cassé. DEPUIS : quand il a changé pour la dernière fois.
inline Masque aLinstant(const Etats& l, float t, float* depuis = nullptr) {
    Masque r;
    for (size_t i = 0; i < l.size() && l[i].t <= t; i++) {
        bool dernier = true;
        for (size_t j = i + 1; dernier && j < l.size() && l[j].t <= t; j++) dernier = l[j].couche != l[i].couche;
        if (dernier) r = r | l[i].m;
        if (depuis) *depuis = l[i].t;
    }
    return r;
}
/// L'état se lit un peu après le coup : une balle arrivée tout près juste avant en donne l'instant. P : le pied de l'objet, un lampadaire parfois : vu en jeu, ses lampes sont à 4,5 m de là.
constexpr float RETARD = 0.3f;
inline bool pres(const float* p, const float* impact) {
    const float x = impact[0] - p[0], y = impact[1] - p[1], z = impact[2] - p[2];
    const float d = x * x + y * y;
    return z > -2 && z < 18 && d < (z > 3 ? 7 * 7 : 4 * 4);
}

enum Geste { Rien, Reparer, Casser };
/// La balle rejouée casse d'elle-même : on lui laisse DELAI secondes du clip avant de le faire pour elle, et autant si elle est en avance sur la prise.
constexpr float DELAI = 0.15f;
constexpr int ESSAIS = 4, PAS = 4;
/// Ce que la relecture sait à ce passage. LIT : elle avance. BOND : on n'est pas venu là en lisant. TOURNE : le joueur est libre, il casse aussi. PREMIER : le clip s'ouvre.
struct Instant { float tv; long tics; bool avecBris, lit, bond, tourne, premier; };
struct Tenue {
    Masque avant, siens;       // comme on l'a trouvé ; ce que le joueur a cassé en filmant sa piste
    std::vector<float> coups;  // quand les balles du clip sont passées tout près
    Etats appris;              // une prise d'avant n'en dit rien : ce que ses balles ont cassé sous nos yeux
    Masque trouve, ici, voulu, remis;
    Masque attendu;  // ce que la réparation demandée doit rendre : tant que le jeu ne l'a pas fait, cela ne vient pas de tomber
    float tv = -1, avance = -1;
    int essais = 0;
    long quand = -1000;
    bool su = false;

    void apprendre(float t, const Masque& m) {
        const Masque tout = aLinstant(appris, t) | m;
        auto it = std::lower_bound(appris.begin(), appris.end(), t, [](const Etat& x, float y) { return x.t < y; });
        if (it == appris.end() || it->t != t) it = appris.insert(it, Etat{t, tout});
        for (; it != appris.end(); ++it) it->m = it->m | m;
    }
    /// La balle qui vient de passer, ou négatif.
    float coup(float t) const {
        const auto it = std::upper_bound(coups.begin(), coups.end(), t);
        return it != coups.begin() && *(it - 1) > t - RETARD ? *(it - 1) : -1;
    }
    /// VU : ce qui manque à l'objet. Ce qu'il faut faire pour qu'il soit comme L le veut ; réparer rend tout, alors REMIS dit ce qu'il faut recasser dans la foulée.
    Geste suivre(const Etats& l, const Masque& vu, const Instant& n) {
        const bool neuf = !su, recule = !neuf && n.tv < tv, suit = neuf ? n.lit && !n.premier : !n.bond && !recule, saute = neuf || (!suit && n.tv != tv);
        float depuis = -1, d = -1;
        if (neuf && n.premier) avant = vu;
        if (recule) siens = {};
        Masque veut = aLinstant(l, n.tv, &depuis);
        attendu = attendu.sans(attendu.sans(vu));
        if (const Masque tombe = vu.sans(ici).sans(veut).sans(attendu)) {
            const float c = coup(n.tv);
            if (!n.avecBris && suit && (c >= 0 || !n.tourne)) apprendre(c >= 0 ? c : n.tv, tombe);
            else if (n.tourne && !n.premier && !recule) siens = siens | tombe;
            else if (!n.avecBris && neuf && appris.empty()) apprendre(coups.empty() ? -1.f : coups.back(), trouve = tombe);
            if (!neuf) avance = n.tv;
        }
        // On a vu quelle balle la casse, ou que c'est bien la dernière : ce n'est plus seulement « trouvée cassée, sans savoir quand ».
        if (trouve && suit) {
            trouve = trouve.sans(vu.sans(ici).sans(attendu));
            if (n.lit && !coups.empty() && tv < coups.back() && n.tv >= coups.back()) trouve = trouve.sans(trouve.sans(ici));
        }
        veut = veut | aLinstant(appris, n.tv, &d), depuis = std::max(depuis, d);
        Masque libre = siens;
        if (trouve && !coups.empty() && n.tv >= coups.front() && n.tv < coups.back()) libre = libre | trouve;
        if (saute) avance = -1;
        if (saute || !(veut == voulu)) essais = 0;
        voulu = veut, ici = vu, tv = n.tv, su = true, remis = veut | siens;
        const bool trop(vu.sans(veut | libre)), manque(veut.sans(vu));
        if (!trop && !manque) return essais = 0, Rien;
        if (essais >= ESSAIS || n.tics - quand < PAS) return Rien;
        const bool attend = n.lit && !saute;
        if (trop) {
            if (attend && avance >= 0 && n.tv < avance + DELAI && !vu.sans(veut | libre | aLinstant(l, n.tv + DELAI))) return Rien;
            return essais++, quand = n.tics, ici = remis, attendu = vu.sans(remis), Reparer;
        }
        if (attend && !essais && n.tv < depuis + DELAI) return Rien;
        return essais++, quand = n.tics, ici = vu | veut, Casser;
    }
};
}  // namespace bris
