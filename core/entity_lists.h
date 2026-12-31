// Qui est dans le jeu, et ce qu'il y a sur les plaques, lus directement. ViceHook sait le faire, mais il demande d'abord à
// Windows si la mémoire est lisible, et cette question coûte ici plus d'une milliseconde : 4 à 5 ms par liste ou par plaque.
//
// Forme des listes (doc de ViceHook, version 1.0.2.1) : un pointeur vers un en-tête ; +0x00 les entités, +0x08 leur pas,
// +0x0C combien au plus, +0x10 combien d'occupées, +0x28 un u32 par place, +0x30 le masque d'une place occupée. Entité :
// +0x30 son genre (2 véhicule, 3 personnage, 4 objet), +0x9C le numéro de son objet de rendu ; la plaque y est en +0x508.
//
// Au premier usage, chaque lecture est comparée à celle de ViceHook ; si elle diffère, c'est la sienne qui sert.
#pragma once
#include "transforms.h"

#include <algorithm>
#include <vector>

namespace listes {
struct Entete {
    uint8_t* entites;
    uint32_t pas, places, occupees, reserve;
    uint64_t pages, libre;
    const uint32_t* drapeaux;
    uint32_t masque, reste;
};
using PoigneeFn = void(__fastcall*)(uint64_t, uint64_t*, int);
using RenduFn = uint8_t*(__fastcall*)(uint32_t);
inline Entete** g_liste[3];
inline PoigneeFn g_poignee;
inline RenduFn g_rendu;
inline int g_etat[3], g_plaque;  // 0 pas vérifiée, 1 bonne, -1 : par ViceHook
inline int g_essais;
// Les places que le jeu donne aux entités tenues par un script, les siens compris : 400 en tout. Sans place libre, il s'arrête net
// (un clip ouvert pendant que ses missions en prenaient 125 au lieu de 60).
inline Entete** g_tenues;
inline int g_simulees;  // labo : des places que l'on fait semblant de voir prises, pour essayer les garde-fous
/// Combien il en reste, ou -1 si on ne sait pas les compter.
inline int placesDeScript() {
    __try {
        if (!g_tenues || !*g_tenues) return -1;
        const Entete& h = **g_tenues;
        return h.pas == 120 && h.places && h.places <= 65536 && h.occupees <= h.places ? std::max(0, int(h.places - h.occupees) - g_simulees) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

inline int placesPrises() {
    __try {
        return placesDeScript() < 0 ? -1 : int((**g_tenues).occupees);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

// Le numéro par lequel un script désigne une entité, script ou pas : 1 850 en tout. En ville le jeu en prend 750, une relecture 200 de plus. Sans numéro
// libre, il s'arrête net (quatre sauts d'affilée dans un clip, chacun recréant sa rue avant que l'ancienne ait rendu les siens).
inline Entete** g_numeros;
/// Combien il en reste, ou -1 si on ne sait pas les compter.
inline int numerosLibres() {
    __try {
        if (!g_numeros || !*g_numeros) return -1;
        const Entete& h = **g_numeros;
        return h.pas == 32 && h.places && h.places <= 65536 && h.occupees <= h.places ? int(h.places - h.occupees) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

/// Hors du fil du jeu : la recherche du motif est longue. Le début de la fonction est sauté, ViceHook y pose un crochet.
inline void chercher() {
    if (!vh::gameFn || !vh::patternFind) return;
    int n = 0;
    auto p = static_cast<uint8_t*>(vh::patternFind(
        "56 57 55 53 48 81 EC A0 00 00 00 C5 F8 29 BC 24 90 00 00 00 C5 F8 29 B4 24 80 00 00 00 31 C0 48 85 D2 0F 84 ? ? ? ? 4C 89 C6 4D 85 C0 "
        "0F 84 ? ? ? ? 48 83 BE 48 08 00 00 00 0F 84 ? ? ? ? 49 89 F0 48 89 CB E8 ? ? ? ? 84 C0 0F 84 ? ? ? ? 31", &n));
    if (p && n == 1 && p[0x8D - 6] == 0xE8) {
        int32_t d;
        memcpy(&d, p + 0x8D - 6 + 1, 4);
        g_rendu = reinterpret_cast<RenduFn>(p + 0x8D - 6 + 5 + d);
    }
    auto t = static_cast<uint8_t*>(vh::patternFind("48 8B 0D ? ? ? ? 40 8A AC 24 98 00 00 00 49 B8 00 00 00 00 FF FF FF FF 48 8B 41 20 3D FE FF 01 00", &n));
    if (t && n == 1) {
        int32_t d;
        memcpy(&d, t + 3, 4);
        g_tenues = reinterpret_cast<Entete**>(t + 7 + d);
    }
    t = static_cast<uint8_t*>(vh::patternFind("4C 89 C7 89 D3 49 89 CF E8 ? ? ? ? 8B 15 ? ? ? ? 48 89 C1 E8 ? ? ? ? 48 89 C6 49 89 C6 48 85 C0 75 7F 48 8B 0D ? ? ? ? "
                                              "49 B8 00 00 00 00 FF FF FF FF 48 8B 41 20 3D FE FF FF 00", &n));
    if (t && n == 1) {
        int32_t d;
        memcpy(&d, t + 41, 4);
        g_numeros = reinterpret_cast<Entete**>(t + 45 + d);
    }
    g_liste[0] = static_cast<Entete**>(vh::gameFn("world.pool.peds"));
    g_liste[1] = static_cast<Entete**>(vh::gameFn("world.pool.vehicles"));
    g_liste[2] = static_cast<Entete**>(vh::gameFn("world.pool.objects"));
    g_poignee = reinterpret_cast<PoigneeFn>(vh::gameFn("entity.handle"));
}

inline bool pret() { return g_rendu && g_tenues && g_numeros && g_poignee && g_liste[0] && g_liste[1] && g_liste[2]; }
inline bool enteteGarde(int genre, Entete& h) {
    __try {
        if (!g_poignee || !g_liste[genre] || !*g_liste[genre]) return false;
        h = **g_liste[genre];
        return h.entites && h.drapeaux && h.pas >= 0x40 && h.pas <= 0x4000 && h.places && h.places <= 65536 && h.masque && h.occupees <= h.places;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Les entités à partir de la place I ; s'arrête après une faute, I sur la suivante : une place illisible est laissée de côté.
inline void suiteGarde(const Entete& h, int genre, uint32_t& i, Entite* out, int cap, int& n) {
    static const uint8_t type[]{3, 2, 4};
    __try {
        while (i < h.places) {
            const uint32_t k = i++;
            if ((h.drapeaux[k] & h.masque) != h.masque) continue;
            uint8_t* e = h.entites + size_t(k) * h.pas;
            if (genre != 1 && e[0x30] != type[genre]) continue;
            alignas(16) uint64_t c[2]{};
            g_poignee(reinterpret_cast<uint64_t>(e), c, 0);  // 0 : seulement celles qui ont déjà un numéro
            bool bon = true;
            for (uint64_t x : c) bon &= x && uint32_t(x) != 0xFFFFFFFFu && (x >> 32) != 0xFFFFFFFFu;
            if (!bon) continue;
            if (n < cap) out[n].a = c[0], out[n].b = c[1];
            n++;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
inline int directe(int genre, Entite* out, int cap) {
    Entete h{};
    if (!enteteGarde(genre, h)) return -1;
    int n = 0, fautes = 0;
    for (uint32_t i = 0; i < h.places && fautes < 64; fautes++) suiteGarde(h, genre, i, out, cap, n);
    return n;
}

/// Les entités d'un genre (0 personnages, 1 véhicules, 2 objets), CAP au plus. Rend le nombre écrit. Fil du script.
inline int toutes(int genre, Entite* out, int cap) {
    if (g_etat[genre] == 1)
        if (const int n = directe(genre, out, cap); n >= 0) return std::min(n, cap);
    const int n = vh::worldGetAll ? std::clamp(vh::worldGetAll(genre, out, cap), 0, cap) : 0;
    if (g_etat[genre] == 0 && n > 0 && n < cap && g_poignee) {  // rien n'a bougé entre les deux : même passage du script
        std::vector<Entite> t(size_t(n) + 1);
        g_etat[genre] = -1;
        if (directe(genre, t.data(), n + 1) == n) {
            bool pareil = true;
            for (int i = 0; i < n; i++) pareil &= t[size_t(i)].a == out[i].a && t[size_t(i)].b == out[i].b;
            if (pareil) g_etat[genre] = 1;
        }
    }
    return n;
}

inline void suiteSansNumero(const Entete& h, uint32_t& i, const Vec& c, float r2, Entite* out, int cap, int& n) {
    __try {
        while (i < h.places && n < cap && n < 40) {
            const uint32_t k = i++;
            if ((h.drapeaux[k] & h.masque) != h.masque) continue;
            uint8_t* e = h.entites + size_t(k) * h.pas;
            if (e[0x30] != 2) continue;
            float m[4];
            int16_t carre[2];
            memcpy(m, e + 0x70, 16), memcpy(carre, m + 3, 4);
            const float x = m[0] + 32.f * carre[0] - c.x, y = m[1] + 32.f * carre[1] - c.y, z = m[2] - c.z;
            if (!(x * x + y * y + z * z < r2)) continue;
            auto bon = [](const uint64_t* q) { return q[0] && q[1] && uint32_t(q[0]) != 0xFFFFFFFFu && uint32_t(q[1]) != 0xFFFFFFFFu && (q[0] >> 32) != 0xFFFFFFFFu && (q[1] >> 32) != 0xFFFFFFFFu; };
            alignas(16) uint64_t q[2]{};
            g_poignee(reinterpret_cast<uint64_t>(e), q, 0);
            if (bon(q)) continue;  // déjà dans la liste
            g_poignee(reinterpret_cast<uint64_t>(e), q, 2);
            if (bon(q)) out[n].a = q[0], out[n].b = q[1], n++;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
/// Les véhicules proches que les scripts ne connaissent pas encore : chacun reçoit un numéro. Seulement ceux du rayon, le
/// jeu n'en a qu'un nombre limité.
inline int sansNumero(const Vec& centre, float rayon, Entite* out, int cap) {
    Entete h{};
    if (g_etat[1] != 1 || !enteteGarde(1, h)) return 0;
    int n = 0, fautes = 0;
    for (uint32_t i = 0; i < h.places && fautes < 8 && n < 40 && n < cap; fautes++) suiteSansNumero(h, i, centre, rayon * rayon, out, cap, n);
    return n;
}

/// Où est écrite la plaque ; nul tant que le véhicule n'a pas son objet de rendu.
inline uint8_t* ouEstLaPlaque(const Entite& v) {
    const uint8_t* e = place::g_resoudre(&v);
    if (!e || e[0x30] != 2) return nullptr;
    uint8_t* r = g_rendu(*reinterpret_cast<const uint32_t*>(e + 0x9C));
    return !r || ((*reinterpret_cast<const uint64_t*>(r + 8) ^ reinterpret_cast<uint64_t>(e)) & ~0xFull) ? nullptr : r + 0x508;
}
inline bool plaqueGarde(const Entite& v, char* texte) {
    __try {
        const uint8_t* p = ouEstLaPlaque(v);
        if (!p) return false;
        memcpy(texte, p, 8), texte[8] = 0;
        for (int i = 0; i < 8; i++) if (!texte[i]) texte[i] = ' ';
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Le texte de la plaque (8 caractères) ; faux s'il n'est pas lisible. Ne passe jamais par ViceHook après la vérification.
inline bool plaque(const Entite& v, char (&texte)[16]) {
    texte[0] = 0;
    if (g_plaque < 0 || !g_rendu || place::g_etat != 1) return false;
    if (g_plaque == 0) {
        char autre[16]{};
        if (!vh::vehiclePlateGet || !vh::vehiclePlateGet(v, autre, sizeof autre)) {  // pas encore dessiné : au suivant, sauf si nous, nous le voyons
            if (plaqueGarde(v, texte) && ++g_essais >= 5) g_plaque = -1;
            texte[0] = 0;
            return false;
        }
        g_plaque = plaqueGarde(v, texte) && !memcmp(texte, autre, 8) ? 1 : -1;
        memcpy(texte, autre, sizeof autre);
        return true;
    }
    if (plaqueGarde(v, texte)) return true;
    texte[0] = 0;
    return false;
}
inline bool g_plaqueSure;  // une vraie plaque, et pas huit espaces, a été lue au même endroit que ViceHook : on peut y écrire
inline bool replaquerGarde(const Entite& v, int64_t texte) {
    __try {
        uint8_t* p = ouEstLaPlaque(v);
        if (!p || !*reinterpret_cast<const int64_t*>(p)) return false;
        InterlockedExchange64(reinterpret_cast<volatile LONG64*>(p), texte);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Remplace la plaque d'un véhicule qui en a déjà une : ViceHook n'écrit que s'il n'y en a pas, et une copie qui changeait de rôle gardait celle d'avant.
/// Vrai une fois relue. Faux : rien n'est écrit, c'est à ViceHook de la poser. Fil du script.
inline bool replaquer(const Entite& v, const char* texte) {
    char lue[16], autre[16]{}, t[8];
    const size_t n = strnlen(texte, 9);
    if (!n || n > 8) return false;
    memset(t, ' ', 8);
    for (size_t i = 0; i < n; i++) {
        t[i] = texte[i] >= 'a' && texte[i] <= 'z' ? char(texte[i] - 32) : texte[i];
        if (!(t[i] >= 'A' && t[i] <= 'Z') && !(t[i] >= '0' && t[i] <= '9') && t[i] != ' ') return false;
    }
    if (!plaque(v, lue) || g_plaque != 1) return false;
    if (!g_plaqueSure) {
        if (!memcmp(lue, "        ", 8) || !vh::vehiclePlateGet || !vh::vehiclePlateGet(v, autre, sizeof autre) || memcmp(lue, autre, 8)) return false;
        g_plaqueSure = true;
    }
    int64_t x;
    memcpy(&x, t, 8);
    return replaquerGarde(v, x) && plaque(v, lue) && !memcmp(lue, t, 8);
}
}  // namespace listes
