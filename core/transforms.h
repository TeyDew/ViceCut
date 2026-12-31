// La place des entités lue directement en mémoire, sans passer par les fonctions du jeu : celles-ci attendent chacune un
// verrou partagé par tous ses scripts, et des centaines d'appels par image ralentissaient tout.
//
//   entité : +0x40, +0x50, +0x60 les axes droite, avant et haut ; +0x70 la place : x et y dans un carré de 32 m,
//   z, puis les numéros du carré (deux i16). Les angles du jeu sont en radians.
// La lecture est comparée à celle du jeu au départ ; si elle diffère, on repasse par ses fonctions.
#pragma once
#include "vicehook.h"

#include <cmath>

namespace place {
using ResoudreFn = uint8_t*(__fastcall*)(const Entite*);
inline ResoudreFn g_resoudre;
inline int g_etat = 0;  // 1 : lisible, et vérifiée

inline bool chercher() {
    if (!vh::gameFn || !vh::memRead) return false;
    auto ref = static_cast<uint8_t*>(vh::gameFn("entity.ref"));
    static const uint8_t debut[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8};
    uint8_t c[10];
    int32_t d;
    if (!ref || !vh::memRead(ref, c, sizeof c) || memcmp(c, debut, sizeof debut)) return false;
    memcpy(&d, c + 6, 4);
    g_resoudre = reinterpret_cast<ResoudreFn>(ref + 10 + d);
    return true;
}

inline bool lireSansGarde(const Entite& e, Vec& p, Vec& r) {
    const uint8_t* s = g_resoudre(&e);
    if (!s) return false;
    float m[16];
    memcpy(m, s + 0x40, 64);
    int16_t carre[2];
    memcpy(carre, m + 15, 4);
    p = {m[12] + 32.f * carre[0], m[13] + 32.f * carre[1], m[14], 0};
    if (!(std::fabs(p.x) < 60000 && std::fabs(p.y) < 60000 && std::fabs(p.z) < 20000)) return false;
    const float s1 = m[6] < -1 ? -1 : m[6] > 1 ? 1 : m[6];
    r = {std::asin(s1), std::atan2(-m[2], m[10]), std::atan2(-m[4], m[5]), 0};
    return true;
}
inline bool lireGarde(const Entite& e, Vec& p, Vec& r) {
    __try {
        return lireSansGarde(e, p, r);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// De combien le jeu dessine un personnage plus bas que sa place, pour que ses semelles touchent le sol (positif : plus bas) ; faux s'il n'est plus là.
/// Rangé dans la quatrième colonne de sa matrice, deux fois. Le jeu ne le met plus à jour chez un personnage figé : les policiers recréés gardaient
/// 2,7 cm vers le bas quand il en fallait 5,5 vers le haut, et leurs pieds entraient dans le sol.
inline bool lireAssise(const Entite& e, float& a) {
    __try {
        const uint8_t* s = g_resoudre ? g_resoudre(&e) : nullptr;
        if (!s || s[0x30] != 3) return false;
        memcpy(&a, s + 0x6C, 4);
        return std::fabs(a) < 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// La matrice de l'entité n'en est qu'une copie : le jeu la refait à chaque image depuis celle que désigne entité + 0x38 (à + 0x50). Écrite dans l'entité seule, la
/// valeur ne tenait qu'une fraction d'image chez ceux qu'il fait vivre : un passant sur deux gardait ses 2,7 cm dans le sol, et un chien en pause sautait.
inline void mettreAssise(const Entite& e, float a) {
    __try {
        uint8_t* s = g_resoudre(&e);
        if (!s || s[0x30] != 3) return;
        uint8_t* m = *reinterpret_cast<uint8_t**>(s + 0x38);
        float u = 9, v = 9, x = 0;
        if (m) memcpy(&u, m + 0x6C, 4), memcpy(&v, m + 0x7C, 4), memcpy(&x, m + 0x50, 4);
        if (u == v && std::fabs(u) < 1 && std::fabs(x) <= 1.001f) memcpy(m + 0x6C, &a, 4), memcpy(m + 0x7C, &a, 4);  // c'est bien elle
        memcpy(s + 0x5C, &a, 4), memcpy(s + 0x6C, &a, 4);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
/// La carte pose certains objets plus petits ou plus grands que leur modèle : la même quatrième colonne garde cette taille, moins un. Une copie naît à un.
inline bool lireTaille(const uint8_t* s, float& a) {
    __try {
        float b;
        if (!s || s[0x30] != 4) return false;
        memcpy(&a, s + 0x5C, 4), memcpy(&b, s + 0x6C, 4);
        return a == b && a > -0.99f && a < 20;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline bool lireTaille(const Entite& e, float& a) {
    __try {
        return g_resoudre && lireTaille(g_resoudre(&e), a);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline bool mettreTaille(const Entite& e, float a) {
    __try {
        uint8_t* s = g_resoudre ? g_resoudre(&e) : nullptr;
        float u;
        if (!lireTaille(s, u)) return false;
        if (uint8_t* m = *reinterpret_cast<uint8_t**>(s + 0x38)) {
            float v, x[3], y[3];
            memcpy(&u, m + 0x6C, 4), memcpy(&v, m + 0x7C, 4), memcpy(x, m + 0x50, 12), memcpy(y, s + 0x40, 12);
            const float n = x[0] * x[0] + x[1] * x[1] + x[2] * x[2], d = x[0] * y[0] + x[1] * y[1] + x[2] * y[2];
            if (!(u == v && u > -0.99f && u < 20 && std::fabs(n - 1) < 0.01f && d > 0.5f)) return false;  // c'est bien elle, à une image près
            memcpy(m + 0x6C, &a, 4), memcpy(m + 0x7C, &a, 4);
        }
        memcpy(s + 0x5C, &a, 4), memcpy(s + 0x6C, &a, 4);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Son orientation (ordre 2), écrite dans sa matrice : la prochaine place donnée par le jeu l'emporte partout. SET_ENTITY_ROTATION, à chaque image, remettait
/// ses cheveux à zéro : ils restaient raides pendant toute la lecture, puis se recalaient d'un coup.
inline bool tourner(const Entite& e, const Vec& r) {
    const float cx = std::cos(r.x), sx = std::sin(r.x), cy = std::cos(r.y), sy = std::sin(r.y), cz = std::cos(r.z), sz = std::sin(r.z);
    const float m[3][3]{{cz * cy - sz * sx * sy, sz * cy + cz * sx * sy, -cx * sy}, {-sz * cx, cz * cx, sx}, {cz * sy + sz * sx * cy, sz * sy - cz * sx * cy, cx * cy}};
    __try {
        uint8_t* s = g_etat == 1 ? g_resoudre(&e) : nullptr;
        if (!s) return false;
        for (int i = 0; i < 3; i++) memcpy(s + 0x40 + 16 * i, m[i], 12);  // la quatrième colonne est à autre chose (lireAssise)
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
constexpr float PI = 3.14159265f;
inline float ecartAngle(float a, float b) {
    float d = std::fmod(std::fabs(a - b), 2 * PI);
    return d > PI ? 2 * PI - d : d;
}
/// Vraie quand la lecture directe donne la même chose que le jeu. Fil du script seulement, tant qu'elle ne l'est pas.
inline bool pret(const Entite& temoin) {
    if (g_etat == 1) return true;
    Vec p, r;
    if (!chercher() || !lireGarde(temoin, p, r)) return false;
    const Vec q = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, temoin, false), u = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, temoin, 2);
    if (std::fabs(p.x - q.x) + std::fabs(p.y - q.y) + std::fabs(p.z - q.z) > 0.05f) return false;
    if (ecartAngle(r.x, u.x) + ecartAngle(r.y, u.y) + ecartAngle(r.z, u.z) > 0.01f) return false;
    g_etat = 1;
    return true;
}
/// La place et la rotation (ordre 2) d'une entité ; faux si elle n'est plus là.
inline bool lire(const Entite& e, Vec& p, Vec& r) {
    if (g_etat == 1) return lireGarde(e, p, r);
    p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), r = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, e, 2);
    return p.x || p.y || p.z;
}
}  // namespace place
