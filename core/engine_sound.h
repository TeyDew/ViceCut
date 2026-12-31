// Changer le son du moteur d'un véhicule déjà né (pièces de l'emplacement 411ed897). Le jeu range les voix d'un moteur dans deux places, avec leur
// nombre juste derrière. À chaque changement il en ajoute une sans rendre l'ancienne : la première prend sa place à la naissance, la deuxième au premier
// changement, et la troisième écrase le nombre. Il parcourt alors n'importe quoi et tombe (game+0x1626D26). Ici, avant d'en
// ajouter une, les anciennes sont rendues comme le jeu le fait lui-même quand le véhicule disparaît.
#pragma once
#include "hooks.h"
#include "skeleton.h"

namespace voixmoteur {
using Fn = void(__fastcall*)(uint8_t* moteur);
constexpr size_t PLACES = 0x68, NOMBRE = 0x78, MAX = 2;
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_rendues{0};

inline void rendre(uint8_t* m) {
    int32_t& n = *reinterpret_cast<int32_t*>(m + NOMBRE);
    void** v = reinterpret_cast<void**>(m + PLACES);
    for (int i = 0; n > 0 && i < std::min<int>(n, MAX); i++) {
        if (v[i]) (*static_cast<void(__fastcall***)(void*, int)>(v[i]))[0](v[i], 1), g_rendues++;
        v[i] = nullptr;
    }
    n = 0;
}
inline void __fastcall preparer(uint8_t* m) {
    g_dedans++, g_passes++;
    rendre(m);
    g_vraie(m);
    g_dedans--;
}
/// Les pièces qui changent le son du moteur : sans la garde, le menu ne les pose pas.
inline bool est(uint32_t p) {
    for (uint32_t x : {0x56776c55u, 0x5175b4d1u, 0x75533a05u, 0x059d9d43u, 0xbbbe389du, 0xa0246d96u, 0x03922dbcu}) if (x == p) return true;
    return false;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("41 56 56 57 53 48 83 EC 38 C5 FA 10 0D ? ? ? ? C5 FA 10 15 ? ? ? ? 48 8D B9 80 00 00 00 48 89 CE 41 B1 01 48 89 F9 E8 ? ? ? ? C5 F0 57 C9 48 89 F9 E8 ? ? ? ? 48 8B 0D", &n));
    // « place = nombre, nombre + 1, places[place] = voix » : là où nous le croyons, sinon on ne touche à rien.
    uint8_t c[15];
    if (n != 1 || !g_cible || !vh::memRead(g_cible + 0xC0, c, sizeof c) || memcmp(c, "\x48\x63\x46\x78\x8D\x48\x01\x89\x4E\x78\x48\x89\x7C\xC6\x68", 15)) return false;
    g_vraie = reinterpret_cast<Fn>(g_cible);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&preparer);
    auto vraie = reinterpret_cast<void**>(&g_vraie);
    g_crochet = vh::hookInstall(m, g_cible, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    return g_crochet > 0;
}
inline bool decrocher() {
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
}  // namespace voixmoteur
