// Une lumière posée dans le jeu pour une image : ampoule, projecteur, tube ou panneau.
//
// Le jeu n'offre à ses scripts qu'une ampoule (DRAW_LIGHT_WITH_RANGE). Dedans, elle remplit une lampe comme en ont ses décors (0x3D0
// octets) et la donne à la scène. On suit ses appels pour avoir les mêmes fonctions, et on remplit la lampe nous-mêmes : le genre, la
// direction, l'ouverture. Si le jeu a changé, il reste l'ampoule du script.
//
//   lampe : +0 place, +10 couleur, +20 direction, +30 travers, +40 portée, +44 intensité, +50/54 cosinus du cône (dedans, dehors), +58/5C ses
//   degrés, +60/64 rayon et longueur du cône, +68 adoucissement (0 à 1), +6C/70 largeur et hauteur, +7C drapeaux, +84 genre,
//   +340 numéro d'ombre, +354 sa place parmi les ombres en cours,
//   +3A4 et +3AC les volets d'un panneau (pente et départ, en largeur puis en hauteur), +3B4/3B8 leurs angles
//
// Une ombre se garde d'une image à l'autre sous le numéro de sa lampe : le jeu saute celles qui n'en ont pas, même si leurs drapeaux
// demandent une ombre. L'ampoule du script prend celui du script en cours, donc aucun ici, hors des scripts. On donne le nôtre.
#pragma once
#include "frame_tick.h"

#include <algorithm>
#include <cmath>

namespace lampe {
enum Genre : uint32_t { Ampoule = 1, Projecteur = 2, Tube = 4, Panneau = 0x20 };
constexpr uint32_t AVEC_OMBRE = 0x1C0;  // du décor et de ce qui bouge, comme les lumières du jeu
constexpr uint64_t NUMEROS = 0x5643ull << 48;  // loin de ceux du jeu : des adresses, ou un rang et une entité
struct Lampe {
    uint32_t genre = Ampoule, drapeaux = 0x10;
    uint32_t numero = 0;  // avec AVEC_OMBRE : le même d'une image à l'autre, et à elle seule
    Vec p{}, vers{0, 0, -1, 0}, travers{1, 0, 0, 0};
    float r = 1, v = 1, b = 1, force = 10, portee = 10;
    float dedans = 20, dehors = 40, doux = 1;  // le cône, en degrés depuis son milieu
    float large = 0.5f, haut = 0.5f;
};

inline void*(__fastcall* g_creer)(void*, uint32_t, const Vec*, const Vec*, float);
inline void(__fastcall* g_tourner)(void*, const Vec*, const Vec*);
inline void(__fastcall* g_portee)(void*, float);
inline void(__fastcall* g_numeroter)(void*, uint64_t);
inline int(__fastcall* g_poser)(void*, const void*, uint32_t, const void*);
inline void(__fastcall* g_finir)(void*);
inline int g_etat = -1;  // 1 : toutes les fonctions sont là ; 0 : l'ampoule du script seulement
inline long g_fautes, g_posees;
inline const char* g_pourquoi = "pas encore cherché";
constexpr uint64_t DRAW_LIGHT_WITH_RANGE = 0xF206D80B2D261FB3;

/// Vrai si le code en P est celui du motif (« ? » : n'importe quoi).
inline bool pareil(const uint8_t* p, const char* m) {
    uint8_t c[0x120];
    size_t n = 0;
    for (const char* s = m; *s; s++) if (*s == ' ') n++;
    if (++n > sizeof c || !vh::memRead || !vh::memRead(p, c, n)) return false;
    for (size_t i = 0; i < n; i++) {
        while (*m == ' ') m++;
        if (*m == '?') { m++; continue; }
        char* e;
        if (uint8_t(strtoul(m, &e, 16)) != c[i]) return false;
        m = e;
    }
    return true;
}
inline uint8_t* appelle(uint8_t* p) { int32_t d; memcpy(&d, p + 1, 4); return p + 5 + d; }
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    uint8_t* f = moteur::fonction(DRAW_LIGHT_WITH_RANGE);
    if (!f) return g_pourquoi = "fonction du script introuvable", false;
    if (!pareil(f, "56 57 48 83 EC 48 83 79 10 00 48 89 CE 78 ? 48 8D 3D ? ? ? ? 48 89 F9 E8 ? ? ? ? 48 8B 06 48 8D 4C 24 30 C5 FA 10 40 30 C5 FA 10 48 28 C5 F8 10 10 44 8B 48 20 44 8B 40 18 8B 50 10 C5 F8 29 11 C5 FA 11 44 24 28 C5 FA 11 4C 24 20 E8"))
        return g_pourquoi = "la fonction du script est différente", false;
    f = appelle(f + 0x4F);
    if (!pareil(f, "48 83 EC 48 C5 F8 28 11 C5 FA 10 44 24 70 C5 FA 10 4C 24 78 48 8D 4C 24 30 C5 F8 29 11 C5 FA 11 4C 24 28 C5 FA 11 44 24 20 E8")) return g_pourquoi = "le passage est différent", false;
    f = appelle(f + 0x29);
    if (!pareil(f, "56 57 48 81 EC 58 04 00 00 C5 F8 29 B4 24 40 04 00 00 C5 F9 6E CA C4 E2 79 18 15 ? ? ? ? C5 FA 10 84 24 98 04 00 00 C5 FA 10 B4 24 90 04 00 00 48 8D 74 24 70 BA 10 00 00 00 "
                   "C4 C3 71 22 C8 01 4C 8D 44 24 50 C4 C3 71 22 C9 02 4C 8D 4C 24 60 C5 F8 5B C9 C5 F0 C6 C9 24 C5 F0 59 CA C4 C1 78 29 09 C5 F8 28 09 48 89 F1 C5 FA 11 44 24 20 C4 C1 78 29 08 E8 ? ? ? ? "
                   "C5 FB 10 05 ? ? ? ? C5 F8 28 0D ? ? ? ? 4C 8D 44 24 40 48 8D 54 24 30 48 89 F1 C4 C1 78 29 00 C5 F8 29 0A E8 ? ? ? ? 48 89 F1 C5 F8 28 CE E8 ? ? ? ? 48 8D 7C 24 2C 48 89 F9 E8 ? ? ? ? "
                   "8B 0F E8 ? ? ? ? 48 89 F1 48 89 C2 E8 ? ? ? ? 48 89 F1 31 D2 45 31 C0 45 31 C9 E8 ? ? ? ? 48 8D 8C 24 30 03 00 00 E8 ? ? ? ? C5 F8 28 B4 24 40 04 00 00 48 81 C4 58 04 00 00 5F 5E C3"))
        return g_pourquoi = "la fabrique de lampes est différente", false;
    auto a = [&](size_t o) { return appelle(f + o); };
    g_creer = reinterpret_cast<decltype(g_creer)>(a(0x75)), g_tourner = reinterpret_cast<decltype(g_tourner)>(a(0xA0)), g_portee = reinterpret_cast<decltype(g_portee)>(a(0xAC));
    g_numeroter = reinterpret_cast<decltype(g_numeroter)>(a(0xCB));
    g_poser = reinterpret_cast<decltype(g_poser)>(a(0xDB)), g_finir = reinterpret_cast<decltype(g_finir)>(a(0xE8));
    g_etat = 1, g_pourquoi = "prêt";
    return true;
}
/// Fil du jeu, à chaque image tant qu'elle doit éclairer (frame_tick.h).
inline bool poserGarde(const Lampe& l) {
    alignas(16) uint8_t o[0x3D0];
    alignas(16) Vec p = l.p, c{l.r, l.v, l.b, 0}, d = l.vers, t = l.travers;
    __try {
        g_creer(o, l.drapeaux, &p, &c, l.force);
        g_tourner(o, &d, &t);
        g_portee(o, l.portee);
        auto met = [&](size_t i, float x) { memcpy(o + i, &x, 4); };
        if (l.genre != Ampoule) memcpy(o + 0x84, &l.genre, 4);
        if (l.genre == Projecteur) {
            const float e = std::clamp(l.dehors, 1.f, 89.f), i = std::clamp(l.dedans, 0.01f, std::max(0.02f, e - 1)), R = 0.0174532924f;
            met(0x50, std::cos(i * R)), met(0x54, std::cos(e * R)), met(0x58, i), met(0x5C, e);
            met(0x64, std::cos(e * R) * l.portee), met(0x60, std::sin(e * R) * l.portee), met(0x68, std::clamp(l.doux, 0.f, 1.f));
        }
        if (l.genre == Tube) met(0x70, l.haut);
        if (l.genre == Panneau) {  // ses volets, comptés depuis son plan (90° : tout droit) : l'angle où ils coupent, et celui où ils commencent
            const float e = (90 + std::clamp(l.dehors, 2.f, 89.f)) * 0.0174532924f, i = std::clamp((90 + l.dedans) * 0.0174532924f, 0.f, e - 0.01f);
            const float a = 0.5f + 0.5f * std::cos(e), d_ = std::max(1e-5f, 0.5f + 0.5f * std::cos(i) - a);
            for (const size_t k : {size_t(0), size_t(8)}) met(0x3A4 + k, 0.5f / d_), met(0x3A8 + k, (0.5f - a) / d_);
            met(0x3B4, e), met(0x3B8, e), met(0x6C, l.large), met(0x70, l.haut);
        }
        g_numeroter(o, (l.drapeaux & AVEC_OMBRE) && l.numero ? NUMEROS | l.numero : 0);
        g_poser(o, nullptr, 0, nullptr);
        g_finir(o + 0x2C0);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline void poser(const Lampe& l) {
    if (l.force <= 0.001f || l.portee < 0.05f) return;
    if (pret() && g_fautes < 3) {
        if (poserGarde(l)) return void(g_posees++);
        g_fautes++;
    }
    if (direct::g_ici) return;  // hors du script, ViceHook refuse l'ampoule du jeu
    vh::appel(DRAW_LIGHT_WITH_RANGE, l.p, int(std::clamp(l.r, 0.f, 1.f) * 255), int(std::clamp(l.v, 0.f, 1.f) * 255), int(std::clamp(l.b, 0.f, 1.f) * 255), l.portee, l.force);
}
}  // namespace lampe
