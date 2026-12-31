// Au-delà de 135 voitures, le jeu refusait toutes les suivantes. Avant de créer un véhicule, il vérifie une trentaine de réserves,
// une par genre de pièce ; l'une n'a que 150 places, et chaque voiture créée en prend une, qu'on la voie de près ou à 300 mètres
// (un trajet en ville : 15 prises avant la relecture, 150 au bout de cinq secondes, et plus une création ensuite). Les
// voitures garées du jeu s'en passent. Le jeu a de quoi retirer cette pièce et de quoi la remettre : les voitures lointaines la
// rendent, et la retrouvent avant que la caméra n'arrive.
#pragma once
#include "transforms.h"
#include "hooks.h"

namespace allege {
inline constexpr int NUMERO = 0x9C;  // où une entité garde son numéro ; il dit aussi son genre
inline constexpr int PIECE = 11;
using Prise = bool (*)(uint32_t, uint32_t*);
using Ajouter = void* (*)(void* piece, void* entite, uint32_t numero, void* memoire);
using Oter = void (*)(void* piece, uint32_t numero, void* memoire);
inline Prise g_prise;                       // « quelle place a-t-elle ? » : la seule que l'on cherche, elle mène aux tables
inline const uint8_t* const* g_reserve;     // la réserve de 150 places
inline const uint8_t* const* g_memoires;    // où sont rangées les pièces de chaque genre
inline const uint32_t* g_nombre;            // combien de genres de pièces a un véhicule
inline const uint16_t* const* g_rangs;      // pour chaque véhicule et chaque genre, le rang de sa pièce, ou 0xFFFF
inline void* const* const* g_pieces;        // de quoi ajouter et retirer chaque genre de pièce

inline const uint8_t* const* g_details;     // les modèles détaillés : 550 places pour tout ce qui se voit, voitures et personnages

inline long g_fautes = 0;
inline uint64_t g_ouFaute = 0;  // la dernière, par rapport au jeu
inline int noter(EXCEPTION_POINTERS* x) {
    g_fautes++, g_ouFaute = uint64_t(x->ExceptionRecord->ExceptionAddress) - uint64_t(GetModuleHandleW(nullptr));
    return EXCEPTION_EXECUTE_HANDLER;
}
inline bool pret() { return g_prise && g_reserve; }
/// Les modèles détaillés en service et leur nombre de places ; faux si on ne sait pas. Une fois pleine, cette réserve n'attend pas et ne
/// refuse pas : elle arrête le jeu.
inline bool details(int& pris, int& taille) {
    __try {
        const uint8_t* r = g_details ? *g_details : nullptr;
        if (!r) return false;
        taille = int(*reinterpret_cast<const volatile uint32_t*>(r + 12)), pris = int(*reinterpret_cast<const volatile uint32_t*>(r + 16));
        return taille > 0 && taille < 100000;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Hors du fil du jeu : la recherche est longue. Le moindre doute, et rien n'est allégé.
inline void chercher() {
    if (!vh::patternFind || !vh::memRead) return;
    int n = 0;
    auto q = static_cast<uint8_t*>(vh::patternFind("41 56 56 57 53 48 83 EC 28 89 CF 48 8B 0D ? ? ? ? 48 89 D6 49 B8 00 00 00 00 FF FF FF FF 48 8B 41 20 3D FE FF FF 00 0F 84", &n));
    int32_t s;
    if (!q || n != 1 || !vh::memRead(q + 14, &s, 4)) return;  // sans elle, on ne saurait pas s'arrêter à temps
    g_details = reinterpret_cast<const uint8_t* const*>(q + 18 + s);
    auto p = static_cast<uint8_t*>(vh::patternFind("89 C8 25 00 00 3E 00 3D 00 00 04 00 75 25 81 E1 FF FF 01 00 0F AF 0D ? ? ? ? 48 8B 05 ? ? ? ? 83 C1 0B 44 0F B7 04 48", &n));
    uint8_t c[0x5B];
    if (!p || n != 1 || !vh::memRead(p, c, sizeof c) || memcmp(c + 0x39, "\x48\x8B\x15", 3) || memcmp(c + 0x54, "\x48\x8B\x15", 3)) return;
    auto vers = [&](int k) {
        int32_t d;
        memcpy(&d, c + k, 4);
        return p + k + 4 + d;
    };
    g_nombre = reinterpret_cast<const uint32_t*>(vers(0x17)), g_rangs = reinterpret_cast<const uint16_t* const*>(vers(0x1E));
    g_memoires = reinterpret_cast<const uint8_t* const*>(vers(0x3C));
    g_pieces = reinterpret_cast<void* const* const*>(vers(0x1E) - 0x18);
    // Les deux fonctions de la pièce doivent commencer comme celles que l'on connaît.
    static const uint8_t debut[]{0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20};
    const void *t = nullptr, *piece = nullptr, *table = nullptr, *f[2]{};
    uint8_t x[sizeof debut];
    if (!vh::memRead(g_pieces, &t, 8) || !t || !vh::memRead(static_cast<const uint8_t*>(t) + 8 * PIECE, &piece, 8) || !piece || !vh::memRead(piece, &table, 8) || !table ||
        !vh::memRead(static_cast<const uint8_t*>(table) + 8, f, 16) || !vh::memRead(f[0], x, sizeof x) || memcmp(x, debut, sizeof x) || !vh::memRead(f[1], x, sizeof x) || memcmp(x, debut, sizeof x)) return;
    g_reserve = reinterpret_cast<const uint8_t* const*>(vers(0x57)), g_prise = reinterpret_cast<Prise>(p);
}
/// Places encore libres, ou -1.
inline int libres() {
    __try {
        const uint8_t* r = pret() ? *g_reserve : nullptr;
        return r ? int(*reinterpret_cast<const volatile uint32_t*>(r + 12) - *reinterpret_cast<const volatile uint32_t*>(r + 16)) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
/// 1 elle a la pièce, 0 elle ne l'a pas, -1 illisible ou pas un véhicule. Dans le fil du jeu, comme les deux suivantes.
inline int a(const Entite& e) {
    __try {
        const uint8_t* s = pret() && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        if (!s) return -1;
        const uint32_t numero = *reinterpret_cast<const uint32_t*>(s + NUMERO);
        uint32_t ou;
        return (numero & 0x3E0000) == 0x40000 ? g_prise(numero, &ou) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}
inline bool retirer(const Entite& e) {
    if (a(e) != 1) return false;
    __try {
        const uint32_t numero = *reinterpret_cast<const uint32_t*>(place::g_resoudre(&e) + NUMERO);
        const uint8_t* m = *g_memoires;
        const uint64_t rang = (*g_rangs)[(numero & 0x1FFFF) * *g_nombre + PIECE];
        void* piece = const_cast<void*>((*g_pieces)[PIECE]);
        uint8_t* memoire = *reinterpret_cast<uint8_t* const*>(m + 16 * PIECE) + rang * *reinterpret_cast<const uint64_t*>(m + 16 * PIECE + 8);
        reinterpret_cast<Oter>((*static_cast<void***>(piece))[2])(piece, numero, memoire);
    } __except (noter(GetExceptionInformation())) {
        return false;
    }
    return a(e) == 0;
}
inline bool remettre(const Entite& e) {
    if (a(e) != 0 || libres() < 2) return false;
    __try {
        uint8_t* s = place::g_resoudre(&e);
        void* piece = const_cast<void*>((*g_pieces)[PIECE]);
        reinterpret_cast<Ajouter>((*static_cast<void***>(piece))[1])(piece, s, *reinterpret_cast<const uint32_t*>(s + NUMERO), nullptr);
    } __except (noter(GetExceptionInformation())) {
        return false;
    }
    return a(e) == 1;
}
}  // namespace allege
