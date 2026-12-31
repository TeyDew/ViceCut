// La neige au sol. Le moteur du jeu sait la poser (sur la terre, les routes, les toits, les plantes, les voitures) mais ne s'en sert pas : la carte qui
// dit où il y en a n'est pas livrée avec lui, et une image noire la remplace. On lui donne son image toute blanche (Menyoo fait de même) : il y en a
// partout, et le niveau du jeu règle son épaisseur.
//
// Deux choses l'empêchaient encore de tenir. Elle fond au-dessus de 2,5 °C : un interrupteur du gestionnaire l'ignore. Et elle ne commençait qu'à 130 ou
// 180 m d'altitude : ces réglages-là sont recopiés une fois pour toutes sur la carte graphique, on en refait donc une copie, sans altitude.
//
// Rien ne reste après nous : à la fermeture du clip, le niveau, le mode et la carte redeviennent ceux d'avant.
#pragma once
#include "transforms.h"
#include "hooks.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace neige {
constexpr int MODE = 0x220;       // dans le gestionnaire : de quelle neige il s'agit (0 à 3)
constexpr int CHAUD = 0x810;      // un octet : la température ne compte plus
constexpr int REGLAGES = 0x2A0;   // trois tampons de la carte graphique, un par genre de neige
constexpr float AUCUN = -0.01f;   // le niveau forcé que le jeu ignore : c'est alors celui de sa météo
using Changer = void (*)(void* gestionnaire);
using Creer = void* (*)(uint32_t nombre, uint32_t taille, uint32_t genre, const void* contenu, uint32_t usages, uint8_t, uint8_t, uint8_t, void*);
inline float* g_niveau;
inline uint8_t** g_gestion;
inline void **g_carte, **g_blanc;
inline Changer g_changer;
inline Creer g_creer;
inline const float* g_reglages[3];
constexpr int CRANS = 40;         // la quantité, de 2,5 en 2,5 %
inline void *g_nos[CRANS + 1][3], *g_leurs[3];
inline int g_cran = 0;
inline float g_force[13];             // labo : des réglages imposés, NaN sinon
inline bool g_forcer = false;
inline uint8_t g_chaud = 0;
inline int g_etat = 0;            // 1 : tout est trouvé
inline int g_mode = 2;         // 2 : la terre, les routes, les toits et les plantes ; 3 : l'herbe haute reste verte
inline bool g_mise = false;
inline int g_avant = 0;           // le mode du jeu
inline long g_fautes = 0;
inline float g_essai = -1;        // labo : un niveau, sans clip

/// Le moindre doute, et il n'y a pas de neige. Hors du fil du jeu : la recherche est longue.
inline void chercher() {
    if (g_etat || !vh::patternFind || !vh::memRead) return;
    g_etat = -1;
    auto un = [](const char* m) { int n = 0; auto p = static_cast<uint8_t*>(relais::chercher(m, &n)); return n == 1 ? p : nullptr; };
    auto vers = [](uint8_t* p, int k, int fin) -> uint8_t* { int32_t d; return p && vh::memRead(p + k, &d, 4) ? p + fin + d : nullptr; };
    uint8_t* niveau = un("48 83 EC 28 C5 FA 10 05 ? ? ? ? C5 F0 57 C9 C5 F8 2E C1 73 5E 8B 0D");
    uint8_t* gestion = un("B9 28 02 00 00 48 03 0D ? ? ? ? E9");
    uint8_t* blanc = un("48 8B 0D ? ? ? ? 48 89 8E 40 02 00 00 48 85 C0 75 0E");
    uint8_t* changer = un("56 57 53 48 83 EC 40 C5 F8 57 C0 48 89 CE C5 F8 29 81 F0 03 00 00 8B 81 20 02 00 00 48 83 F8 03");
    uint8_t c[0x200];
    if (!niveau || !gestion || !blanc || !changer || !vh::memRead(changer, c, sizeof c)) return;
    static const uint8_t oubli[]{0, 0, 0, 0, 0x48, 0x83, 0xC4, 0x40, 0x5B, 0x5F, 0x5E, 0xC3};  // la carte oubliée, juste avant de sortir
    uint8_t* carte = nullptr;
    for (int i = 0; i + 7 + int(sizeof oubli) < int(sizeof c); i++)
        if (c[i] == 0x48 && c[i + 1] == 0xC7 && c[i + 2] == 0x05 && !memcmp(c + i + 7, oubli, sizeof oubli)) carte = vers(changer, i + 3, i + 11);
    if (!carte) return;
    // La création du gestionnaire : les trois jeux de réglages y sont envoyés l'un après l'autre.
    uint8_t* faire = un("48 8D 05 ? ? ? ? 41 BE 68 00 00 00 B9 02 00 00 00 BA 34 00 00 00 45 31 C0 49 89 F9"), t[0x100];
    if (!faire || !vh::memRead(faire, t, sizeof t) || t[0x44] != 0xE8 || memcmp(t + 0x49, "\x4C\x8D\x0D", 3) || memcmp(t + 0x8A, "\x4C\x8D\x0D", 3) || t[0xC6] != 0xE8 ||
        memcmp(t + 0x50, "\x48\x89\x86\xA0\x02\x00\x00", 7)) return;
    g_reglages[0] = reinterpret_cast<float*>(vers(faire, 3, 7)), g_reglages[1] = reinterpret_cast<float*>(vers(faire, 0x4C, 0x50));
    g_reglages[2] = reinterpret_cast<float*>(vers(faire, 0x8D, 0x91)), g_creer = reinterpret_cast<Creer>(vers(faire, 0x45, 0x49));
    g_niveau = reinterpret_cast<float*>(vers(niveau, 8, 12)), g_gestion = reinterpret_cast<uint8_t**>(vers(gestion, 8, 12));
    g_blanc = reinterpret_cast<void**>(vers(blanc, 3, 7)), g_carte = reinterpret_cast<void**>(carte), g_changer = reinterpret_cast<Changer>(changer);
    float v = 0;
    if (g_niveau && g_gestion && g_blanc && vh::memRead(g_niveau, &v, 4) && std::fabs(v - AUCUN) < 1e-4f) g_etat = 1;  // déjà forcé par un autre : on ne s'en mêle pas
    else if (g_niveau && g_gestion && g_blanc && v >= 0 && v <= 1) g_etat = 1;
}
/// Les mêmes réglages, avec la même quantité de neige à toute altitude. Une seule fois par cran : la carte graphique garde ces tampons.
inline bool preparer(int cran) {
    for (int i = 0; i < 3; i++) {
        if (g_nos[cran][i]) continue;
        float r[26];
        memcpy(r, g_reglages[i], sizeof r);
        if (!(r[0] > 0 && r[0] < 10) || !(r[3] > 0 && r[3] < 10000)) return false;  // ce ne sont pas ceux que l'on connaît
        // La quantité est « pente x altitude + départ ». Vu dans le jeu : rien sous 0,78, des plaques jusqu'à 0,86, tout est couvert à 0,9 ; ensuite,
        // c'est l'autre réglage qui blanchit ce qui dépasse encore. Au-delà de 80 %, le grand froid : les feuillages et les murs givrent aussi.
        const float n = float(cran) / CRANS;
        for (int k : {0, 13}) r[k + 1] = 0, r[k + 2] = 0.785f + 0.14f * n + std::max(0.f, n - 0.8f) * 0.175f, r[k + 6] += std::max(0.f, n - 0.6f) * 1.4f + std::max(0.f, n - 0.8f) * 7;
        if (g_forcer) for (int k = 0; k < 13; k++) if (!std::isnan(g_force[k])) r[k] = r[k + 13] = g_force[k];
        struct { const void* p; uint64_t taille, z[4]; } contenu{r, sizeof r, {}};
        g_nos[cran][i] = g_creer(2, 0x34, 0, &contenu, 0x108, 0, 0x2D, 0, nullptr);
        if (!g_nos[cran][i]) return false;
    }
    return true;
}
inline void echanger(uint8_t* g, void* const* par) {
    for (int i = 0; i < 3; i++) *reinterpret_cast<void* volatile*>(g + REGLAGES + 8 * i) = par[i];
}
/// NIVEAU de 0 à 1, ou négatif : celle du jeu, donc aucune. Sur le fil du jeu, à chaque image.
inline void poser(float niveau) {
    if (g_etat != 1 || g_fautes > 2 || (niveau < 0 && !g_mise)) return;
    __try {
        uint8_t* g = *g_gestion;
        void* b = *g_blanc;
        if (!g || !b) return;
        int& mode = *reinterpret_cast<int*>(g + MODE);
        if (niveau < 0) {
            *g_niveau = AUCUN, mode = g_avant, g_mise = false, g[CHAUD] = g_chaud;
            echanger(g, g_leurs);
            g_changer(g);  // il oublie aussi la carte
            if (*g_carte == b) *g_carte = nullptr;
            return;
        }
        const int cran = std::clamp(int(std::lround(std::min(niveau, 1.f) * CRANS)), 1, CRANS);
        if (!g_mise || mode != g_mode || cran != g_cran) {
            if (!preparer(cran)) { g_fautes = 100; return; }
            if (!g_mise) {
                g_avant = mode, g_chaud = g[CHAUD];
                memcpy(g_leurs, g + REGLAGES, sizeof g_leurs);
            }
            echanger(g, g_nos[cran]), g_cran = cran;
            const bool memes = g_mise && mode == g_mode;
            mode = g_mode, g_mise = true;
            if (!memes) g_changer(g);
        }
        if (!*g_carte) *g_carte = b;
        g[CHAUD] = 1, *g_niveau = std::min(niveau, 1.f);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
}  // namespace neige
