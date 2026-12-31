// Les bruits du jeu, un par un.
//
// Le son gardé par game_audio.h est celui que l'on entendait pendant l'enregistrement : tout y est déjà mélangé, vu d'où était la caméra du jeu.
// Ici on garde en plus chaque bruit à part, avant ce mélange, et où il était. Une caméra posée au montage peut alors les entendre d'où elle est.
//
// Le jeu mélange par blocs de 256 échantillons (48 kHz). On écoute deux de ses fonctions :
// - celle qui règle un bruit à chaque image : sa place, sa portée, sa courbe de distance, et les volumes qu'elle vient d'en tirer ;
// - celle qui verse le bloc d'un bruit dans le mélange : ses 256 échantillons, sans volume ni place.
// Le volume d'un bruit à la relecture est celui de l'enregistrement, moins ce que la distance lui avait pris, plus ce que lui prend la nouvelle
// distance, d'après les courbes du jeu lui-même (gardées dans le fichier). Tout se calcule d'après l'instant du film : le même instant donne
// toujours le même son, ce que demande l'export.
//
// Tous les bruits ne se laissent pas déplacer ainsi, d'où leur sorte :
// - une voiture, un pas, un tir : sa place, et la distance selon le jeu ;
// - l'ambiance, que le jeu dispose en croix autour de l'oreille : elle suit l'oreille, partout la même ;
// - l'écho (les sorties des réverbérations du jeu, elles aussi autour de l'oreille) : il la suit, mais s'affaiblit autant que ce qui le cause ;
// - un bruit placé dont le jeu avait déjà compté la distance ailleurs (l'autoradio, un ricochet) : on compare l'ancienne distance à la nouvelle.
//
// prises\<nom>.voix : un en-tête, les courbes, puis des pages d'une demi-seconde. Chaque bruit y est réduit à 4 bits par échantillon (ADPCM IMA)
// après avoir été remis à pleine échelle, un bruit faible reste donc aussi net qu'un fort.
#pragma once
#include "axes.h"
#include "tires.h"
#include "hooks.h"
#include "game_audio.h"

#include <intrin.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace voix {
inline void (*journal)(const std::wstring&);
constexpr int HZ = 48000, BLOC = 256, PAGE = 96, SOUS = 6, CLES = PAGE / SOUS + 1, PTS = 1024, COURBES = 32;
constexpr float LOIN = 1500;       // jusqu'où vont les courbes gardées, en mètres
constexpr double DT = double(BLOC) / HZ;
constexpr float SEUIL = 1e-4f, GARDE = 4e-4f;  // plus faible, même au plus près : pas écouté ; pas gardé

/// Ce que l'on sait d'un bruit à un instant. Genre : 0 à laisser (ou pas encore connu), 1 quelque part dans le monde, 2 sans place (musique, ambiance dans les oreilles).
struct Fiche {
    float p[3];
    float q[3];                    // d'où il semble venir, quand ce n'est pas de là
    float base;                    // son volume sans la distance (genre 1) ; à gauche (genre 2)
    float droite;                  // genre 2 : à droite
    float brut;                    // son volume vers ces voies à cet instant : dit si cette fiche est encore la sienne
    float portee, plateau, force, melange;
    uint8_t genre, ca, cb, sorte;
};
// Les sortes. Placés dans le monde : PLACE, AMBIANCE (posé autour de l'oreille), ECHO, CUIT (le jeu a déjà compté la distance). Sans place :
// PLACE (une ambiance, la même partout), INTERFACE (joué par-dessus le monde : honneur, menus, tout ce qui est fort et sans aucun lieu ; gardé, jamais remis dans le film), ICI (on
// ne sait pas d'où il vient, mais le jeu l'a joué pour qui était là : il s'éloigne avec la caméra).
enum : uint8_t { PLACE, AMBIANCE, ECHO, CUIT, INTERFACE, ICI };
struct Case { std::atomic<uint32_t> tour{0}; Fiche f{}; float la[3]{}; bool autour = false; const uint8_t *m = nullptr, *s = nullptr; };
constexpr size_t NB = 4096, PAS = 0x5C0, PAS_MOTEUR = 0x600;
constexpr uint16_t SECHE = 2, SECHE2 = 3, GRAVES = 1, MAITRE = 0;  // vers quel mélange part un bruit : les deux des bruits du monde, le caisson (muet en stéréo), la sortie même
inline Case g_cases[NB];
constexpr float DOUX = 0.03f, FORT = 0.1f;  // les ambiances sont toutes plus douces que DOUX ; au-delà de FORT, un bruit sans place est un choc ou un geste du joueur

struct Morceau { uint32_t bloc; uint16_t rang, source; uint32_t logique; Fiche f; LONGLONG q; float pcm[BLOC]; };
constexpr uint32_t ANNEAU = 1u << 14;
inline Morceau* g_anneau;
inline std::atomic<uint32_t> g_ecrit{0}, g_lu{0};
inline std::atomic<bool> g_ecoute{false};
inline std::atomic<long> g_dedans{0}, g_fautes{0}, g_perdus{0};
inline uint32_t g_bloc;
struct Tenue { uint16_t source = 0xFFFF; size_t qui = 0; Fiche f{}; };
inline Tenue g_tenues[256];  // le dernier bruit réglé de chaque voie du mélangeur

// ---------------------------------------------------------------- les fonctions du jeu
using Verser = void(__fastcall*)(uint8_t*, float*, uint8_t);
using Regler = void(__fastcall*)(uint8_t*, uint8_t*, uint8_t*, void*);
struct Air { float effet; int un; uint8_t oui; };
using CourbeCommune = float (*)(float, const Air*);
using Courbe = float (*)(const uint8_t*, float);
inline Verser g_vraieVerser;
inline Regler g_vraieRegler;
inline void* g_cibles[2];
inline int g_crochets[2], g_etat = -1;
inline relais::Reprise g_reprises[2];
inline CourbeCommune g_commune;
inline Courbe g_courbe;
inline uint8_t **g_logiques, **g_moteur, **g_table;  // les bruits réglés ; le mélangeur ; quel bruit réglé tient chaque voie du mélangeur
inline std::atomic<uint8_t*> g_env{nullptr};
inline uint8_t** g_sources;       // d'où vient le son de chaque voie : un fichier, ou la sortie d'un mélange
inline int32_t* g_pasSource;
inline uint8_t* g_sorties;        // vers quel mélange va chaque sortie d'une voie
inline float g_ici[3];            // d'où écoute le jeu, à chaque image
/// Les mélanges communs du jeu dont les sorties sont disposées autour de l'oreille : ses réverbérations et ses échos.
inline bool commun(int m) { return (m >= 5 && m <= 9) || m == 0xB || m == 0xC; }

template <class T>
inline T a(const uint8_t* p, size_t o) { T v; memcpy(&v, p + o, sizeof v); return v; }

/// Les volumes d'un bruit vers les voies qui vont droit à la sortie, vus tour à tour par AJOUTER. VUES : 1 le monde, 2 la sortie même.
/// La voie 0x7E n'en est pas : le jeu y prépare les vibrations et le petit haut-parleur de la manette (la DualSense est une carte son). Remises
/// dans le film, comme jusqu'à la 1.20.0, elles y faisaient des coups sourds et un moteur collé à l'oreille.
struct Volumes {
    int vues = 0;
    float somme = 0, g = 0, d = 0;
    void ajouter(uint32_t vers, const float* x) {
        if (vers > SECHE2 || vers == GRAVES) return;
        float t = 0;
        for (int i = 0; i < 16; i++) t += x[i] * x[i];
        if (!vues) g = std::fabs(x[0]), d = std::fabs(x[1]);
        somme += t;
        if (t > 0) vues |= vers == MAITRE ? 2 : 1;
    }
    float brut() const { return std::sqrt(somme); }
    uint8_t sorte(float fort) const { return vues == 2 ? INTERFACE : fort >= FORT ? ICI : PLACE; }  // d'un bruit sans place
};
/// Ceux que le jeu vient de demander pour le bruit V.
inline Volumes volumes(const uint8_t* v) {
    Volumes r;
    for (int k = 0; k < 15; k++) r.ajouter(a<uint16_t>(v, 0x3C0 + 4 * size_t(k)) & 0x7FFF, reinterpret_cast<const float*>(v + 64 * size_t(k)));
    return r;
}
/// Ceux que le mélangeur applique à la voie V en ce moment.
inline Volumes volumesVoie(const uint8_t* v) {
    Volumes r;
    const uint32_t n = a<uint32_t>(v, 0x234);
    const uint8_t* s = a<const uint8_t*>(v, 0x240);
    if (s && n <= 64)
        for (uint32_t k = 0; k < n; k++, s += 0x90)
            if (const uint32_t i = a<uint16_t>(s, 0x80) & 0x7FFF; i <= 0xFFF) r.ajouter(a<uint32_t>(g_sorties + size_t(i) * 32, 0x18) >> 16 & 0xFF, reinterpret_cast<const float*>(s));
    return r;
}
/// Un bruit vient d'être réglé : M ce qu'on en demande, S ce que le jeu en a tiré.
inline void noter(uint8_t* env, const uint8_t* m, const uint8_t* s) {
    __try {
        const uint8_t *v = a<const uint8_t*>(m, 0x548), *debut = *g_logiques;
        if (!v || !debut || v < debut) return;
        const size_t o = size_t(v - debut);
        if (o % PAS || o / PAS >= NB) return;
        g_env = env;
        Fiche f{};
        const Volumes x = volumes(v);
        const bool monde = x.vues & 1;
        f.base = x.g, f.droite = x.d, f.brut = x.brut();
        if (std::isfinite(f.brut) && f.brut > 1e-6f) {
            memcpy(f.p, m + 0x10, 12), memcpy(f.q, m + 0x20, 12);
            const bool place = !(m[0x400] & 1) && std::isfinite(f.p[0] + f.p[1] + f.p[2]) && std::fabs(f.p[0]) + std::fabs(f.p[1]) + std::fabs(f.p[2]) > 0.01f;
            f.genre = place ? 1 : 2;
            if (!place) f.sorte = x.sorte(std::max(x.g, x.d));
            if (place) {
                f.droite = std::atan2(x.d, x.g), f.base = std::sqrt(x.somme);  // et de quel côté : 0 à gauche, pi / 2 à droite
                f.portee = a<float>(m, 0x3D4) * a<float>(m, 0x558);
                const float voulu = a<float>(m, 0x5B0), petit = float(m[0x562]);
                f.plateau = !(m[0x5CC] & 8) && voulu > petit ? voulu : petit;
                if (m[0x5CB] & 2) {  // la distance compte
                    const float pris = a<float>(s, 0xBC);
                    f.force = a<float>(m, 0x3B8), f.melange = a<float>(m, 0x55C);
                    f.ca = m[0x560], f.cb = m[0x561];
                    f.base /= pris > 1e-5f ? pris : 1e-5f;
                }
                if (!(f.portee > 0) || !std::isfinite(f.portee)) f.portee = 1;
                if (!monde || !(f.force > 0)) {
                    Case& c = g_cases[o / PAS];
                    if (std::fabs(c.la[0] - f.p[0]) + std::fabs(c.la[1] - f.p[1]) + std::fabs(c.la[2] - f.p[2]) > 0.01f) {  // il vient d'être posé là
                        memcpy(c.la, f.p, 12);
                        const float x = std::fabs(f.p[0] - g_ici[0]), y = std::fabs(f.p[1] - g_ici[1]), z = std::fabs(f.p[2] - g_ici[2]);
                        c.autour = std::max(x, y) < 12 && std::max(x, y) > 3.5f && std::min(x, y) < 1.6f && z < 1.2f;  // à cinq ou dix mètres ; plus près, c'est un tir du joueur
                    }
                    f.sorte = monde && c.autour && f.base < DOUX ? AMBIANCE : CUIT, f.force = 0;
                }
                if (!std::isfinite(f.base + f.plateau + f.force + f.melange)) f.genre = 0;
            }
        }
        Case& c = g_cases[o / PAS];
        c.tour.fetch_add(1, std::memory_order_acq_rel);
        c.f = f, c.m = m, c.s = s;
        c.tour.fetch_add(1, std::memory_order_release);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
inline float crete(const float* p, int n) {
    __m128 m = _mm_setzero_ps();
    const __m128 abs = _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF));
    for (int i = 0; i + 4 <= n; i += 4) m = _mm_max_ps(m, _mm_and_ps(abs, _mm_loadu_ps(p + i)));
    alignas(16) float v[4];
    _mm_store_ps(v, m);
    return std::max(std::max(v[0], v[1]), std::max(v[2], v[3]));
}
/// Un bloc de la voie V du mélangeur. Fil du son du jeu : une copie, rien d'autre.
inline void capter(const uint8_t* v, const float* pcm) {
    __try {
        const uint8_t* mel = *g_moteur;
        const size_t rang = size_t(v - a<const uint8_t*>(mel, 0x28)) / PAS_MOTEUR;
        if (rang >= 256) return;
        const float c0 = crete(pcm, BLOC);
        const Volumes u = volumesVoie(v);
        const float brut = u.brut();
        if (!u.vues || !(brut * c0 > 1e-6f)) return;
        const uint8_t *l = g_table[rang], *debut = *g_logiques;
        const uint16_t source = a<uint16_t>(v, 0x5F8);
        const bool tenu = l && l >= debut && size_t(l - debut) / PAS < NB;
        Tenue& avant = g_tenues[rang];
        const size_t qui = tenu ? size_t(l - debut) / PAS : avant.source == source ? avant.qui : 0xF000 + rang;
        Fiche f{};
        if (tenu) {
            const Case& c = g_cases[qui];
            uint32_t t;
            int essais = 0;
            do {
                t = c.tour.load(std::memory_order_acquire);
                f = c.f;
                std::atomic_thread_fence(std::memory_order_acquire);
            } while ((t & 1 || c.tour.load(std::memory_order_relaxed) != t) && ++essais < 50);
            if (essais >= 50) f = {};
        } else if (avant.source == source) f = avant.f;  // le jeu a lâché ce bruit, qui sonne encore : son dernier réglage vaut toujours
        // Le jeu lance un bruit avant de le régler pour la première fois : tant que la fiche n'est pas la sienne, ses blocs sont gardés
        // avec leur seul volume, et la fiche la plus proche dira sa place. Sans ça, il manquait le début de chaque choc.
        if (!f.genre || std::fabs(brut - f.brut) > 0.02f * brut) f = {}, f.brut = brut, f.base = u.g, f.droite = u.d, f.sorte = u.vues == 2 ? INTERFACE : ICI;
        else {
            if (tenu) avant = {source, qui, f};
            if (!(c0 * std::max(std::fabs(f.base), f.genre == 2 ? std::fabs(f.droite) : 0.f) > SEUIL)) return;
        }
        const uint32_t e = g_ecrit.load(std::memory_order_relaxed);
        if (e - g_lu.load(std::memory_order_acquire) >= ANNEAU) return void(g_perdus++);
        Morceau& x = g_anneau[e % ANNEAU];
        x.bloc = a<uint32_t>(mel, 0x1548), x.rang = uint16_t(rang), x.source = source, x.logique = uint32_t(qui), x.f = f, x.q = 0;
        if (f.genre == 1 && source != 0xFFFF)
            if (const uint8_t* s = *g_sources + size_t(*g_pasSource) * source; s[0x36] == 3 && commun(a<uint16_t>(s, 0x4A))) x.f.sorte = ECHO, x.f.force = 0;
        if (x.bloc != g_bloc) {
            LARGE_INTEGER q;
            QueryPerformanceCounter(&q);
            x.q = q.QuadPart, g_bloc = x.bloc;
        }
        memcpy(x.pcm, pcm, sizeof x.pcm);
        g_ecrit.store(e + 1, std::memory_order_release);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
inline void __fastcall passeVerser(uint8_t* v, float* pcm, uint8_t c) {
    g_dedans++;
    if (g_ecoute) capter(v, pcm);
    g_vraieVerser(v, pcm, c);
    g_dedans--;
}
inline void __fastcall passeRegler(uint8_t* env, uint8_t* m, uint8_t* s, void* d) {
    g_dedans++;
    g_vraieRegler(env, m, s, d);
    noter(env, m, s);
    g_dedans--;
}

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n[2]{}, k = 0;
    g_cibles[0] = relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC C8 00 00 00 8B 81 34 02 00 00 44 88 44 24 37 48 89 54 24 38 48 85 C0", &n[0]);
    g_cibles[1] = relais::chercher("41 56 56 57 55 53 48 81 EC 80 00 00 00 C5 78 29 44 24 70 C5 F8 29 7C 24 60 C5 F8 29 74 24 50 C5 FA 10 BA 34 05 00 00 80 3D ? ? ? ? 01 48 89 D6 0F BE 92 2E 05 00 00", &n[1]);
    if (!g_cibles[0] || !g_cibles[1] || n[0] != 1 || n[1] != 1) return false;
    auto un = [&](const char* m) { auto p = static_cast<uint8_t*>(vh::patternFind(m, &k)); return k == 1 ? p : nullptr; };
    auto vise = [](uint8_t* p) { return p + 4 + a<int32_t>(p, 0); };
    // Où sont rangés les bruits réglés ; puis, dans la fonction qui les confie au mélangeur, sa table et le mélangeur lui-même.
    uint8_t* l = un("56 48 83 EC 20 0F B7 C1 48 8B 35 ? ? ? ? 48 69 C0 C0 05 00 00 F6 84 06 B9 05 00 00 08");
    uint8_t* t = un("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC D8 00 00 00 4C 8D 74 24 38 45 31 FF 4C 8D 25 ? ? ? ? 45 31 ED 49 8B 3C 24 48 85 FF");
    uint8_t* c = un("56 57 53 48 83 EC 50 C5 78 29 44 24 40 C5 F8 29 7C 24 30 C5 F8 29 74 24 20 0F B6 82 60 05 00 00 4C 89 CF C5 F8 28 F2 48 89 D3 48 89 CE 85 C0 75 38 C5 F8 28 C6 48 89 FA E8 ? ? ? ? C5 FA 10 BB 5C 05 00 00");
    uint8_t* s = un("89 C8 0F AF 05 ? ? ? ? 48 03 05 ? ? ? ? C3");
    uint8_t* b = un("81 F9 FF 0F 00 00 77 16 89 C8 48 8D 0D ? ? ? ? 48 C1 E0 05 48 8D 84 08 00 00 01 00 C3");
    if (!l || !t || !c || !s || !b || t[0x32] != 0x48 || t[0x33] != 0x8B || t[0x34] != 0x05 || c[0x38] != 0xE8 || c[0x80] != 0xE8) return false;
    g_logiques = reinterpret_cast<uint8_t**>(vise(l + 11));
    g_table = reinterpret_cast<uint8_t**>(vise(t + 0x1E));
    g_moteur = reinterpret_cast<uint8_t**>(vise(t + 0x35));
    g_sorties = vise(b + 13) + 0x10000;
    g_pasSource = reinterpret_cast<int32_t*>(vise(s + 5)), g_sources = reinterpret_cast<uint8_t**>(vise(s + 12));
    g_commune = reinterpret_cast<CourbeCommune>(vise(c + 0x39));
    g_courbe = reinterpret_cast<Courbe>(vise(c + 0x81));
    g_vraieVerser = reinterpret_cast<Verser>(g_cibles[0]), g_vraieRegler = reinterpret_cast<Regler>(g_cibles[1]);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochets[0] > 0 && g_crochets[1] > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    void* detours[]{reinterpret_cast<void*>(&passeVerser), reinterpret_cast<void*>(&passeRegler)};
    void** vraies[]{reinterpret_cast<void**>(&g_vraieVerser), reinterpret_cast<void**>(&g_vraieRegler)};
    for (int i = 0; i < 2; i++) {
        if (g_crochets[i] > 0) continue;
        g_crochets[i] = vh::hookInstall(m, g_cibles[i], detours[i], vraies[i], nullptr, 0);
        if (g_crochets[i] <= 0 && relais::reprendre(g_cibles[i], detours[i], vraies[i], g_reprises[i])) g_crochets[i] = squelette::REPRIS;
        if (g_crochets[i] <= 0) *vraies[i] = g_cibles[i];
    }
    return g_crochets[0] > 0 && g_crochets[1] > 0;
}
inline bool decrocher() {
    g_ecoute = false;
    for (int i = 0; i < 2; i++) {
        if (g_crochets[i] > 0 && !relais::rendre(g_reprises[i])) vh::hookRemove(g_crochets[i]);
        g_crochets[i] = 0;
    }
    for (int i = 0; i < 100 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}

/// Les courbes de distance du jeu, en décibels : le point I est à (I / (PTS - 1))² × LOIN mètres. Rend leur nombre.
inline int releverCourbes(float* v) {
    uint8_t* env = g_env;
    if (!env || !g_commune) return 0;
    __try {
        const uint8_t* d = env + 0xC98;
        const int n = std::min<int>(COURBES, a<int>(d, 0x8C) + 1);
        if (n < 1) return 0;
        const Air air{0, 1, 0};
        for (int k = 0; k < n; k++)
            for (int i = 0; i < PTS; i++) {
                const float u = float(i) / (PTS - 1), x = u * u * LOIN, y = k ? g_courbe(d + 0x58 + size_t(k) * 0x38, x) : g_commune(x, &air);
                v[k * PTS + i] = std::isfinite(y) ? std::clamp(y, -100.f, 24.f) : -100.f;
            }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}

// ---------------------------------------------------------------- le fichier
#pragma pack(push, 1)
// version 5 : comme la 4, sans ce qui part vers la manette (CHOC), et avec la sorte des bruits sans place
struct EnTete { char quoi[8]; uint32_t version, hz, bloc, page, courbes, points; float loin; uint32_t complet, pages; double duree; uint8_t vide[12]; };
struct EnTetePage { uint32_t quoi, octets; double film; uint32_t suites; float choc; };  // CHOC (version 4) : la plus forte vibration de la page
struct EnTeteSuite { uint32_t cle; uint16_t de, n; uint8_t genre, ca, cb, cles; float echelle, portee, plateau, force, melange; int16_t depart; uint8_t pas, sorte; };
struct Cle { float p[3], base, droite, choc; };
#pragma pack(pop)
constexpr uint32_t QUOI_PAGE = 0x45474150;  // « PAGE »

inline constexpr int16_t PAS_IMA[89]{7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
inline constexpr int8_t SUITE_IMA[8]{-1, -1, -1, -1, 2, 4, 6, 8};
struct Ima {
    int v = 0, pas = 0;
    int16_t suivre(int c) {
        const int s = PAS_IMA[pas];
        int d = s >> 3;
        if (c & 4) d += s;
        if (c & 2) d += s >> 1;
        if (c & 1) d += s >> 2;
        v = std::clamp(c & 8 ? v - d : v + d, -32768, 32767), pas = std::clamp(pas + SUITE_IMA[c & 7], 0, 88);
        return int16_t(v);
    }
    int coder(int x) {
        const int s = PAS_IMA[pas];
        int d = x - v, c = 0;
        if (d < 0) c = 8, d = -d;
        if (d >= s) c |= 4, d -= s;
        if (d >= s >> 1) c |= 2, d -= s >> 1;
        if (d >= s >> 2) c |= 1;
        return suivre(c), c;
    }
};

// ---------------------------------------------------------------- l'enregistrement
struct Capture {
    std::thread fil;
    HANDLE stop = nullptr;
    std::wstring chemin;
    LONGLONG t0 = 0;
    struct Suite {
        uint32_t cle = 0;
        int de = 0, a = 0;       // blocs de la page, A compris
        Fiche cles[CLES];
        bool vue[CLES]{};
        Fiche derniere, fin;     // la dernière connue ; celle du dernier bloc, connue ou non
        std::vector<float> pcm;
    };
    std::vector<std::unique_ptr<Suite>> suites, reserve;
    Suite* tient[256]{};
    std::unordered_map<uint32_t, uint8_t> pasDe;  // où en était chaque bruit à la page d'avant
    HANDLE w = INVALID_HANDLE_VALUE;
    uint32_t bloc0 = 0;
    int64_t page = -1;
    uint32_t pages = 0, bruits = 0, inconnus = 0;
    uint64_t octets = 0;
    std::vector<std::pair<uint32_t, double>> heures;  // quand chaque bloc a été mélangé
    double recul = 1e30;
    std::vector<uint8_t> o;
    std::vector<float> courbes;
    int nbCourbes = 0;

    void ecrireEntete(bool fini) {
        EnTete e{{'V', 'I', 'C', 'E', 'V', 'O', 'I', 'X'}, 5, HZ, BLOC, PAGE, uint32_t(nbCourbes), PTS, LOIN, fini, pages, double(pages) * PAGE * DT, {}};
        DWORD n;
        SetFilePointer(w, 0, nullptr, FILE_BEGIN);
        WriteFile(w, &e, sizeof e, &n, nullptr);
        WriteFile(w, courbes.data(), DWORD(size_t(nbCourbes) * PTS * 4), &n, nullptr);
        SetFilePointer(w, 0, nullptr, FILE_END);
    }
    template <class T>
    void mettre(const T& x) { const auto p = reinterpret_cast<const uint8_t*>(&x); o.insert(o.end(), p, p + sizeof x); }

    /// L'instant de la prise où commence la page. Un bloc est mélangé dès qu'il y a de la place dans la file de la carte son : le plus en avance dit l'heure juste.
    double instant() {
        const uint32_t debut = bloc0 + uint32_t(page) * PAGE;
        double m = 1e30;
        for (const auto& [b, h] : heures) m = std::min(m, h - double(int32_t(b - bloc0)) * DT);
        if (heures.size() > 400) heures.erase(heures.begin(), heures.end() - 400);
        if (m < 1e29) recul = recul > 1e29 || std::fabs(m - recul) > 0.02 ? m : recul + (m - recul) * 0.1;
        return double(int32_t(debut - bloc0)) * DT + (recul > 1e29 ? 0 : recul);
    }
    void ecrirePage() {
        if (page < 0) return;
        o.clear();
        EnTetePage e{QUOI_PAGE, 0, instant(), 0, 0};
        mettre(e);
        std::unordered_map<uint32_t, uint8_t> pas;
        for (auto& s : suites) {
            // Les blocs sans fiche prennent la place de la plus proche, à leur propre volume ; un bruit jamais réglé reste sans place.
            const Fiche tel = s->derniere;
            auto completer = [](Fiche& x, const Fiche& d) {
                if (x.genre) return;
                if (!d.genre) return void(x.genre = 2);  // INTERFACE ou ICI, selon où il sonne
                const float brut = x.brut, k = d.brut > 1e-7f ? std::min(brut / d.brut, 50.f) : 0;
                x = d, x.brut = brut, x.base *= k;
                if (x.genre == 2) x.droite *= k;
            };
            for (int k = 0; k < CLES; k++) {
                if (!s->vue[k] || s->cles[k].genre) continue;
                const Fiche* pres = &tel;
                for (int j = 1; j < CLES && pres == &tel; j++) {
                    if (k + j < CLES && s->vue[k + j] && s->cles[k + j].genre) pres = &s->cles[k + j];
                    else if (k - j >= 0 && s->vue[k - j] && s->cles[k - j].genre) pres = &s->cles[k - j];
                }
                completer(s->cles[k], *pres);
            }
            completer(s->fin, tel);
            inconnus += !tel.genre;
            const int n = (s->a - s->de + 1) * BLOC;
            const float* p = s->pcm.data() + s->de * BLOC;
            const float c = crete(p, n);
            float fort = 0;
            for (int k = 0, avant = -1; k < CLES; k++) {  // les clés qui manquent prennent la valeur d'à côté
                if (s->vue[k]) { if (avant < 0) for (int j = 0; j < k; j++) s->cles[j] = s->cles[k]; avant = k; }
                else if (avant >= 0) s->cles[k] = s->cles[avant];
            }
            s->cles[CLES - 1] = s->fin;
            bool bouge = false;
            const Fiche& f = s->cles[0];
            for (const Fiche& x : s->cles) {
                fort = std::max(fort, std::max(std::fabs(x.base), x.genre == 2 ? std::fabs(x.droite) : 0.f) * c);
                bouge |= std::fabs(x.p[0] - f.p[0]) + std::fabs(x.p[1] - f.p[1]) + std::fabs(x.p[2] - f.p[2]) > 0.01f || std::fabs(x.base - f.base) > 0.01f * std::fabs(f.base) || std::fabs(x.droite - f.droite) > 0.01f * std::fabs(f.droite);
            }
            if (!(fort > GARDE)) continue;
            EnTeteSuite h{s->cle, uint16_t(s->de), uint16_t(s->a - s->de + 1), f.genre, f.ca, f.cb, uint8_t(bouge ? CLES : 1), c / 32000, f.portee, f.plateau, f.force, f.melange, 0, 0, f.sorte};
            const float mul = 32000 / c;
            Ima i;
            i.v = int(p[0] * mul);
            if (const auto k = pasDe.find(s->cle); k != pasDe.end()) i.pas = k->second;
            else { int d = 0; for (int j = 1; j < 16; j++) d = std::max(d, abs(int(p[j] * mul) - int(p[j - 1] * mul))); while (i.pas < 88 && PAS_IMA[i.pas] < d) i.pas++; }
            h.depart = int16_t(i.v), h.pas = uint8_t(i.pas);
            mettre(h);
            for (int k = 0; k < (bouge ? CLES : 1); k++) mettre(Cle{{s->cles[k].p[0], s->cles[k].p[1], s->cles[k].p[2]}, s->cles[k].base, s->cles[k].droite, 0});
            for (int j = 0; j < n; j += 2) { const int bas = i.coder(int(p[j] * mul)); o.push_back(uint8_t(bas | i.coder(int(p[j + 1] * mul)) << 4)); }
            pas[s->cle] = uint8_t(i.pas), e.suites++, bruits++;
        }
        pasDe.swap(pas);
        e.octets = uint32_t(o.size() - sizeof e);
        memcpy(o.data(), &e, sizeof e);
        DWORD n;
        if (WriteFile(w, o.data(), DWORD(o.size()), &n, nullptr)) octets += n;
        for (auto& s : suites) reserve.push_back(std::move(s));
        suites.clear();
        std::fill(std::begin(tient), std::end(tient), nullptr);
        pages++;
        if (pages % 8 == 1) ecrireEntete(false);
    }
    void prendre(const Morceau& m) {
        if (page < 0) bloc0 = m.bloc, page = 0;
        const int64_t p = int64_t(int32_t(m.bloc - bloc0)) / PAGE;
        if (p < page || int32_t(m.bloc - bloc0) < 0) return;
        if (p > page + 40) { ecrirePage(), bloc0 = m.bloc - uint32_t(page + 1) * PAGE, page++; heures.clear(), recul = 1e30; return prendre(m); }  // le mélangeur a été relancé
        while (page < p) ecrirePage(), page++;
        if (m.q) heures.push_back({m.bloc, double(m.q - t0) / frequence()});
        const int b = int(int32_t(m.bloc - bloc0) - page * PAGE);
        const uint32_t cle = m.logique << 16 | m.source;
        Suite* s = tient[m.rang];
        const bool sue = m.f.genre != 0;
        if (!s || s->cle != cle || (sue && s->derniere.genre && (s->derniere.genre != m.f.genre || s->derniere.sorte != m.f.sorte)) || b > s->a + 24) {
            if (reserve.empty()) reserve.push_back(std::make_unique<Suite>());
            suites.push_back(std::move(reserve.back())), reserve.pop_back();
            tient[m.rang] = s = suites.back().get();
            s->pcm.assign(PAGE * BLOC, 0.f), s->cle = cle, s->de = b, s->derniere = {};
            std::fill(std::begin(s->vue), std::end(s->vue), false);
        }
        memcpy(s->pcm.data() + b * BLOC, m.pcm, sizeof m.pcm);
        s->a = b, s->fin = m.f;
        if (sue) s->derniere = m.f;
        if (const int k = b / SOUS; !s->vue[k]) s->vue[k] = true, s->cles[k] = m.f;
    }
    static double frequence() {
        static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return double(q.QuadPart); }();
        return f;
    }
    void vider() {
        for (uint32_t l = g_lu; l != g_ecrit.load(std::memory_order_acquire);) prendre(g_anneau[l % ANNEAU]), g_lu.store(++l, std::memory_order_release);
    }
    std::wstring ecrire() {
        w = CreateFileW(chemin.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (w == INVALID_HANDLE_VALUE) return L"fichier impossible à créer";
        courbes.assign(size_t(COURBES) * PTS, 0.f);
        nbCourbes = releverCourbes(courbes.data());
        if (!nbCourbes) {  // le jeu ne les donne pas : la plus courante, moitié moins fort à chaque doublement de la distance
            nbCourbes = 1;
            for (int i = 0; i < PTS; i++) { const float u = float(i) / (PTS - 1), x = u * u * LOIN; courbes[size_t(i)] = x <= 5 ? 0 : std::max(-100.f, -20 * std::log10(x / 5)); }
        }
        ecrireEntete(false);
        while (WaitForSingleObject(stop, 15) == WAIT_TIMEOUT) vider();
        for (int i = 0; i < 50 && g_dedans; i++) Sleep(1);
        vider();
        ecrirePage();
        ecrireEntete(true);
        CloseHandle(w);
        if (journal) journal(L"bruits de la prise : " + std::to_wstring(pages) + L" pages, " + std::to_wstring(pages ? bruits / pages : 0) + L" bruits à la fois, " + std::to_wstring(octets / 1024) + L" Ko, " + std::to_wstring(nbCourbes) + L" courbes, " + std::to_wstring(inconnus) + L" jamais réglés, " + std::to_wstring(long(g_perdus)) + L" blocs perdus, " + std::to_wstring(long(g_fautes)) + L" fautes");
        return L"";
    }
    void commencer(const std::wstring& ou, LONGLONG debut) {
        if (g_crochets[0] <= 0 || g_crochets[1] <= 0 || stop) return;
        if (!g_anneau) g_anneau = static_cast<Morceau*>(VirtualAlloc(nullptr, size_t(ANNEAU) * sizeof(Morceau), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
        if (!g_anneau) return;
        chemin = ou, t0 = debut;
        g_lu = g_ecrit.load(), g_perdus = 0, g_bloc = 0;
        stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        g_ecoute = true;
        fil = std::thread([this] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            const std::wstring r = ecrire();
            if (!r.empty() && journal) journal(L"bruits de la prise : " + r);
        });
    }
    void finir() {
        if (!stop) return;
        g_ecoute = false;
        SetEvent(stop);
        if (fil.joinable()) fil.join();
        CloseHandle(stop), stop = nullptr;
        for (int i = 0; i < 100 && g_dedans; i++) Sleep(1);
        if (!g_dedans) VirtualFree(std::exchange(g_anneau, nullptr), 0, MEM_RELEASE);
    }
};

// ---------------------------------------------------------------- la relecture : le mélange, vu d'ailleurs
/// D'où l'on écoute : la place, et vers où est la droite.
struct Oreille { float p[3]{}, d[3]{1, 0, 0}; };
inline Oreille oreille(const Vec& p, const Vec& r) {
    const lecture::Axes x = lecture::axes(r);
    return {{p.x, p.y, p.z}, {x.m[0][0], x.m[1][0], x.m[2][0]}};
}

struct Page {
    double film = 0;
    struct Suite { EnTeteSuite h; std::vector<Cle> cles; std::vector<int16_t> pcm; float force[PAGE / SOUS]{}; };  // FORCE : l'énergie de son son, clé par clé
    std::vector<Suite> suites;
};
struct Fichier {
    HANDLE fichier = INVALID_HANDLE_VALUE;
    EnTete e{};
    std::vector<float> courbes;
    struct Ou { double film; uint64_t ou; uint32_t octets, suites; float choc = 0; };
    std::vector<Ou> pages;
    double retard = 0.045;  // du mélange du jeu à ce que l'on entend, donc au .wav ; et l'écart de volume avec lui (film_audio.h les mesure)
    float gain = 1;
    Fichier() = default;
    Fichier(const Fichier&) = delete;
    ~Fichier() { if (fichier != INVALID_HANDLE_VALUE) CloseHandle(fichier); }

    bool lire(uint64_t ou, void* v, uint32_t n) const {
        OVERLAPPED o{};
        o.Offset = DWORD(ou), o.OffsetHigh = DWORD(ou >> 32);
        DWORD lu = 0;
        return ReadFile(fichier, v, n, &lu, &o) && lu == n;
    }
    bool ouvrir(const std::wstring& chemin) {
        fichier = CreateFileW(chemin.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (fichier == INVALID_HANDLE_VALUE || !lire(0, &e, sizeof e)) return false;
        if (memcmp(e.quoi, "VICEVOIX", 8) || (e.version != 4 && e.version != 5) || e.hz != HZ || e.bloc != BLOC || e.page != PAGE || e.points != PTS || !e.courbes || e.courbes > COURBES || !(e.loin > 1)) return false;
        courbes.resize(size_t(e.courbes) * PTS);
        if (!lire(sizeof e, courbes.data(), uint32_t(courbes.size() * 4))) return false;
        LARGE_INTEGER t;
        GetFileSizeEx(fichier, &t);
        EnTetePage p;
        for (uint64_t ou = sizeof e + courbes.size() * 4; ou + sizeof p <= uint64_t(t.QuadPart) && lire(ou, &p, sizeof p); ou += sizeof p + p.octets) {
            if (p.quoi != QUOI_PAGE || ou + sizeof p + p.octets > uint64_t(t.QuadPart) || !std::isfinite(p.film)) break;
            pages.push_back({p.film, ou + sizeof p, p.octets, p.suites, p.choc});
        }
        ranger(), annonces();
        return !pages.empty();
    }
    /// Les annonces du jeu (« la police te recherche ») : un coup de musique sans aucun lieu, trop doux pour passer pour un menu (0,098 pour un seuil de 0,1). On les
    /// reconnaît à leur forme : au moins une moitié toute à gauche et une toute à droite, parties au même bloc de cinq millisecondes, et qui durent. Sur vingt
    /// prises, rien d'autre n'est ainsi que les annonces et les menus. Seuls les en-têtes sont lus : quelques centièmes de seconde.
    std::unordered_multimap<uint32_t, std::pair<long, long>> tues;  // le bruit, et de quel bloc à quel bloc : des pages entières, sauf pour un ramassage
    int radios = 0;                                                // combien de phrases de la radio
    static constexpr int DURE = 300;  // en blocs : 1,6 s
    /// La radio de la police : le jeu la joue tout bas sur chaque policier et chaque voiture de police, où elle a sa place, et une fois de plus, dix fois plus fort, sur
    /// le joueur, pour celui qui tient la manette. Cette copie-là sort toujours du même mélange, collée au joueur, d'un volume qui ne bouge pas (0,486 à 0,490) : sur
    /// vingt-deux prises, rien d'autre n'est ainsi.
    static bool radio(const EnTeteSuite& h, float g0, float g1) { return h.genre == 1 && h.sorte == CUIT && h.portee <= 1 && g0 > 0.47f && g1 < 0.51f && g1 - g0 < 0.01f; }
    static constexpr int PHRASE = 150;  // 0,8 s : les coups de feu du joueur en approchent, un dixième de seconde
    /// Le bruit d'une arme ou de munitions ramassées : le jeu le pose sur le joueur comme un tir, en deux moitiés, une toute à gauche et une toute à droite, parties
    /// au même bloc et d'un volume qui ne bouge pas. Rien d'autre que sa forme ne le distingue d'un coup de feu : son volume, tranche par tranche (0,99 ou plus à
    /// chacun de ses six passages sur vingt-trois prises, 0,77 au plus pour une centaine de tirs).
    int ramassages = 0;
    static constexpr int TRANCHES = 16, TRANCHE = 6;  // en blocs : une demi-seconde en tout
    static constexpr float RAMASSE[2][TRANCHES]{{0.134f, 0.205f, 0.402f, 0.564f, 0.487f, 0.348f, 0.26f, 0.154f, 0.055f, 0.059f, 0.051f, 0.034f, 0.025f, 0.01f, 0.006f, 0.002f}, {0.115f, 0.221f, 0.385f, 0.574f, 0.479f, 0.349f, 0.26f, 0.161f, 0.056f, 0.072f, 0.063f, 0.045f, 0.021f, 0.017f, 0.009f, 0.002f}};
    static float semblable(const std::vector<float>& e, const float* g) {
        float mieux = 0;
        for (size_t d = 0; d < 4; d++) {
            float xg = 0, xx = 0;
            for (size_t t = 0; t < TRANCHES; t++) {
                float x = 0;
                for (size_t j = d + t * TRANCHE; j < d + (t + 1) * TRANCHE && j < e.size(); j++) x += e[j];
                xx += x, xg += std::sqrt(x) * g[t];
            }
            if (xx > 0) mieux = std::max(mieux, xg / std::sqrt(xx));
        }
        return mieux;
    }
    /// Le son d'une suite, rangé à partir de O.
    static void deplier(const EnTeteSuite& h, const uint8_t* o, std::vector<int16_t>& pcm) {
        pcm.resize(size_t(h.n) * BLOC);
        Ima m;
        m.v = h.depart, m.pas = h.pas;
        for (size_t j = 0; j < pcm.size(); j += 2, o++) pcm[j] = m.suivre(*o & 15), pcm[j + 1] = m.suivre(*o >> 4);
    }
    /// L'énergie du bruit CLE, bloc par bloc, de DE à FIN.
    std::vector<float> energie(uint32_t cle, long de, long fin) const {
        std::vector<float> e(size_t(fin - de), 0.f);
        std::vector<uint8_t> o;
        std::vector<int16_t> pcm;
        for (long k = de / PAGE; k <= (fin - 1) / PAGE; k++) {
            const Ou& w = pages[size_t(k)];
            o.resize(w.octets);
            if (!lire(w.ou, o.data(), w.octets)) break;
            size_t i = 0;
            for (uint32_t s = 0; s < w.suites; s++) {
                EnTeteSuite h;
                if (i + sizeof h > o.size()) break;
                memcpy(&h, &o[i], sizeof h), i += sizeof h + size_t(h.cles) * sizeof(Cle);
                const size_t n = size_t(h.n) * BLOC / 2;
                if (!h.n || h.pas > 88 || i + n > o.size()) break;
                if (const long b = k * PAGE + h.de; h.cle == cle && b >= de && b + h.n <= fin) {
                    deplier(h, &o[i], pcm);
                    for (size_t j = 0; j < pcm.size(); j++) { const float x = pcm[j] * h.echelle; e[size_t(b - de) + j / BLOC] += x * x; }
                }
                i += n;
            }
        }
        return e;
    }
    void annonces() {
        struct Vu { uint32_t cle; long de, fin; int cote; float fort; };
        std::unordered_map<uint32_t, Vu> enCours, moities;
        std::vector<Vu> poses;
        std::vector<Vu> finis;
        std::vector<uint8_t> o;
        for (size_t k = 0; k < pages.size(); k++) {
            const Ou& w = pages[k];
            o.resize(w.octets);
            if (!lire(w.ou, o.data(), w.octets)) break;
            size_t i = 0;
            for (uint32_t s = 0; s < w.suites; s++) {
                EnTeteSuite h;
                if (i + sizeof h > o.size()) break;
                memcpy(&h, &o[i], sizeof h), i += sizeof h;
                const size_t c = size_t(h.cles) * sizeof(Cle);
                if (!h.n || h.de + h.n > PAGE || i + c + size_t(h.n) * BLOC / 2 > o.size()) break;
                if (h.genre == 1 && (h.sorte == CUIT || h.sorte == AMBIANCE)) {
                    float g0 = 1e9f, g1 = 0, d0 = 1e9f, d1 = 0;
                    for (int j = 0; j < int(h.cles); j++) {
                        Cle y;
                        memcpy(&y, &o[i + size_t(j) * sizeof y], sizeof y);
                        g0 = std::min(g0, std::fabs(y.base)), g1 = std::max(g1, std::fabs(y.base)), d0 = std::min(d0, y.droite), d1 = std::max(d1, y.droite);
                    }
                    if (const int cote = d1 < 0.02f ? 1 : d0 > 1.55f ? 2 : 0; cote && h.portee < 1.01f && g1 - g0 <= 0.01f * g1 && (h.sorte == CUIT || g1 >= DOUX)) {
                        const long de = long(k) * PAGE + h.de;
                        auto [it, neuf] = moities.try_emplace(h.cle, Vu{h.cle, de, de, cote, g1});
                        if (!neuf && (de - it->second.fin > 2 || it->second.cote != cote)) poses.push_back(it->second), it->second = {h.cle, de, de, cote, g1};
                        it->second.fin = de + h.n;
                    }
                    if (radio(h, g0, g1)) {
                        const long de = long(k) * PAGE + h.de;
                        auto [it, neuf] = enCours.try_emplace(h.cle, Vu{h.cle, de, de, 4, 0});
                        if (!neuf && (de - it->second.fin > 20 || it->second.cote != 4)) finis.push_back(it->second), it->second = {h.cle, de, de, 4, 0};
                        it->second.fin = de + h.n, it->second.fort = g1;
                    }
                }
                if (h.genre == 2) {
                    float g = 0, d = 0, lieu = 0;
                    for (int j = 0; j < int(h.cles); j++) {
                        Cle y;
                        memcpy(&y, &o[i + size_t(j) * sizeof y], sizeof y);
                        g = std::max(g, std::fabs(y.base)), d = std::max(d, std::fabs(y.droite)), lieu += std::fabs(y.p[0]) + std::fabs(y.p[1]);
                    }
                    const long de = long(k) * PAGE + h.de;
                    const int cote = lieu > 0.01f ? 0 : g > 0 && d < g * 0.02f ? 1 : d > 0 && g < d * 0.02f ? 2 : 0;
                    auto [it, neuf] = enCours.try_emplace(h.cle, Vu{h.cle, de, de, cote, 0});
                    if (!neuf && de - it->second.fin > 2 * PAGE) finis.push_back(it->second), it->second = {h.cle, de, de, cote, 0};
                    it->second.fin = de + h.n, it->second.fort = std::max({it->second.fort, g, d});
                    if (it->second.cote != cote) it->second.cote = 0;
                }
                i += c + size_t(h.n) * BLOC / 2;
            }
        }
        for (const auto& x : enCours) finis.push_back(x.second);
        for (const Vu& v : finis) if (v.cote == 4 && v.fin - v.de >= PHRASE) tues.insert({v.cle, {v.de / PAGE * PAGE, (v.fin / PAGE + 1) * PAGE}}), radios++;
        std::erase_if(finis, [](const Vu& v) { return !v.cote || v.cote == 4 || v.fin - v.de < DURE || v.fort < 0.02f; });
        std::sort(finis.begin(), finis.end(), [](const Vu& x, const Vu& y) { return x.de < y.de; });
        for (size_t i = 0, j; i < finis.size(); i = j) {
            int cotes = 0;
            for (j = i; j < finis.size() && finis[j].de == finis[i].de; j++) cotes |= finis[j].cote;
            if (cotes == 3) for (size_t m = i; m < j; m++) tues.insert({finis[m].cle, {finis[m].de / PAGE * PAGE, (finis[m].fin / PAGE + 1) * PAGE}});
        }
        for (const auto& x : moities) poses.push_back(x.second);
        std::erase_if(poses, [](const Vu& v) { return v.fin - v.de < 80 || v.fin - v.de > 140; });
        std::sort(poses.begin(), poses.end(), [](const Vu& x, const Vu& y) { return x.de != y.de ? x.de < y.de : x.cote < y.cote; });
        for (size_t i = 0; i < poses.size(); i++)
            for (size_t j = i + 1; j < poses.size() && poses[j].de == poses[i].de; j++) {
                const Vu &g = poses[i], &d = poses[j];
                if (g.cote != 1 || d.cote != 2 || std::fabs(g.fort - d.fort) > 0.02f * g.fort) continue;
                if (semblable(energie(g.cle, g.de, g.fin), RAMASSE[0]) < 0.9f || semblable(energie(d.cle, d.de, d.fin), RAMASSE[1]) < 0.9f) continue;
                for (const Vu* v : {&g, &d}) tues.insert({v->cle, {v->de, v->fin}});
                ramassages++;
            }
    }
    /// L'heure de chaque page est juste à une milliseconde près ; leur suite, elle, est d'un seul tenant : la droite qui passe au mieux.
    void ranger() {
        const double n = double(pages.size());
        if (n < 3) return;
        double sk = 0, sf = 0, kk = 0, kf = 0;
        for (size_t k = 0; k < pages.size(); k++) sk += double(k), sf += pages[k].film, kk += double(k) * double(k), kf += double(k) * pages[k].film;
        double b = (n * kf - sk * sf) / (n * kk - sk * sk);
        if (std::fabs(b / (PAGE * DT) - 1) > 0.0005) b = PAGE * DT;
        const double a0 = (sf - b * sk) / n;
        for (size_t k = 0; k < pages.size(); k++) if (std::fabs(pages[k].film - a0 - b * double(k)) > 0.02) return;  // le mélangeur du jeu a été relancé en route
        for (size_t k = 0; k < pages.size(); k++) pages[k].film = a0 + b * double(k);
    }
    /// La page où tombe l'instant X, ou -1.
    int page(double x) const {
        const auto i = std::upper_bound(pages.begin(), pages.end(), x, [](double v, const Ou& p) { return v < p.film; });
        const int k = int(i - pages.begin()) - 1;
        return k < 0 || x > pages[size_t(k)].film + PAGE * DT + 0.05 ? -1 : k;
    }
    std::shared_ptr<Page> decoder(int k) const {
        const Ou& w = pages[size_t(k)];
        std::vector<uint8_t> o(w.octets);
        auto p = std::make_shared<Page>();
        p->film = w.film;
        if (!lire(w.ou, o.data(), w.octets)) return p;
        size_t i = 0;
        p->suites.reserve(w.suites);
        for (uint32_t s = 0; s < w.suites; s++) {
            Page::Suite x;
            if (i + sizeof x.h > o.size()) break;
            memcpy(&x.h, &o[i], sizeof x.h), i += sizeof x.h;
            const size_t n = size_t(x.h.n) * BLOC, c = size_t(x.h.cles) * sizeof(Cle);
            if (!x.h.n || x.h.de + x.h.n > PAGE || (x.h.cles != 1 && x.h.cles != CLES) || x.h.pas > 88 || i + c + n / 2 > o.size()) break;
            x.cles.resize(x.h.cles);
            memcpy(x.cles.data(), &o[i], c), i += c;
            if (x.h.genre == 2 && (x.h.sorte == PLACE || x.h.sorte == ICI)) {  // un bruit sans place : fort et sans aucun lieu, c'est l'honneur ou un menu
                float fort = 0, lieu = 0, ecart = 0;
                for (const Cle& y : x.cles) fort = std::max(fort, std::max(std::fabs(y.base), std::fabs(y.droite))), lieu += std::fabs(y.p[0]) + std::fabs(y.p[1]), ecart = std::max(ecart, std::fabs(std::fabs(y.base) - std::fabs(y.droite)));
                // Le jeu lui-même l'a réglé sans place (PLACE, et non ICI, un bruit dont on n'a pas pu lire le réglage), et il sonne pile au milieu : le début de
                // « arme ramassée », trop doux pour FORT (0,07), dont les deux morceaux suivants étaient déjà écartés.
                const bool milieu = x.h.sorte == PLACE && ecart < 0.005f * fort;
                if (fort >= DOUX) x.h.sorte = (fort >= FORT || milieu) && lieu < 0.01f ? INTERFACE : ICI;
            }
            if (x.h.genre == 1 && x.h.sorte == AMBIANCE)  // jusqu'à la 1.20.0, les tirs du joueur passaient pour de l'ambiance : aussi forts de loin que de près
                for (const Cle& y : x.cles) if (y.base >= DOUX) x.h.sorte = CUIT;
            if (x.h.genre == 2 || x.h.sorte == CUIT)
                for (auto [it, fin] = tues.equal_range(x.h.cle); it != fin; ++it)
                    if (const long b = long(k) * PAGE + x.h.de; b < it->second.second && b + x.h.n > it->second.first) x.h.genre = 2, x.h.sorte = INTERFACE;
            deplier(x.h, &o[i], x.pcm), i += n / 2;
            for (int j = 0; j < PAGE / SOUS; j++) {
                const int de = std::max(j * SOUS, int(x.h.de)), a_ = std::min((j + 1) * SOUS, x.h.de + x.h.n);
                float e2 = 0;
                for (int q = (de - x.h.de) * BLOC; q < (a_ - x.h.de) * BLOC; q += 4) e2 += float(x.pcm[size_t(q)]) * float(x.pcm[size_t(q)]);
                x.force[j] = e2 * 4 * x.h.echelle * x.h.echelle / (SOUS * BLOC);
            }
            // Un bruit qui commence ou s'arrête en route : sans claquement.
            if (x.h.de) for (size_t j = 0; j < 16; j++) x.pcm[j] = int16_t(x.pcm[j] * int(j) / 16);
            if (x.h.de + x.h.n < PAGE) for (size_t j = 0; j < 128; j++) x.pcm[n - 1 - j] = int16_t(x.pcm[n - 1 - j] * int(j) / 128);
            p->suites.push_back(std::move(x));
        }
        return p;
    }
    float decibels(int c, float x) const {
        if (c < 0 || uint32_t(c) >= e.courbes) c = 0;
        const float u = std::sqrt(std::clamp(x / e.loin, 0.f, 1.f)) * (PTS - 1);
        const int i = std::min(int(u), PTS - 2);
        const float* v = &courbes[size_t(c) * PTS + size_t(i)];
        return v[0] + (v[1] - v[0]) * (u - float(i));
    }
    /// Ce que la distance D laisse d'un bruit de portée P, selon la courbe la plus courante du jeu.
    float commune(float d, float p) const { return std::pow(10.f, decibels(0, d > 5 ? (d - 5) / p + 5 : d) / 20); }
    /// Ce que la distance D laisse d'un bruit. La portée étire la courbe, sauf les cinq premiers mètres.
    float reste(const EnTeteSuite& h, float d) const {
        if (!(h.force > 0)) return 1;
        float x;
        if (h.portee >= 1) { const float u = d - (h.plateau + 5); x = u >= 0 ? u / h.portee + 5 : d - h.plateau; }
        else x = d / h.portee - h.plateau;
        float v = decibels(h.ca, x);
        if (h.melange > 0) v += (decibels(h.cb, x) - v) * h.melange;
        return std::pow(10.f, std::max(-100.f, v * h.force) / 20);
    }
};

/// Le mélange d'un morceau de film. La même oreille au même instant donne le même son.
struct Table {
    const Fichier* f = nullptr;
    struct Volume { float g, d; uint64_t vu; };  // à gauche, à droite
    std::unordered_map<uint32_t, Volume> volumes;
    uint64_t tour = 0;
    int que = 0;  // 1 ou 2 : seulement les bruits de ce genre
    static constexpr float VERS = 0.25f, PRES = 2;  // PRES : la portée des pas, des coups, des gestes
    // Ce que la scène envoie à l'oreille, et ce qu'elle envoyait à celle du clip : l'écho suit ce rapport.
    float neuf = 0, vieux = 0, echo = 1;
    Oreille derniere;
    bool repart = true;
    std::vector<Volume> lot;
    void oublier() { volumes.clear(), repart = true; }

    /// De quel côté on entend ce qui est à V de l'oreille, à la distance D : 0 à gauche, pi / 2 à droite. Contre l'oreille, un bruit est des deux côtés.
    static float cote(const float* v, float d, const Oreille& o) {
        return ((v[0] * o.d[0] + v[1] * o.d[1] + v[2] * o.d[2]) / std::max(d, 1.2f) * 0.92f + 1) * place::PI / 4;
    }
    /// Le bruit S entendu de O, sachant que CLIP l'a entendu comme il est gardé. ORIGINE : son volume de là-bas.
    Volume volume(const Page::Suite& s, float bloc, const Oreille& o, const Oreille& clip, float* origine = nullptr) const {
        const float k = s.h.cles == 1 ? 0 : std::clamp(bloc / SOUS, 0.f, float(CLES - 1) - 0.001f);
        const int i = int(k);
        const Cle &x = s.cles[size_t(i)], &y = s.cles[s.h.cles == 1 ? 0 : size_t(i) + 1];
        const float t = k - float(i);
        auto m = [t](float u, float v) { return u + (v - u) * t; };
        float ici[3], avant[3], d = 0, d0 = 0, meme = 0;
        if (s.h.genre != 1) {
            if (s.h.sorte == INTERFACE) return {0, 0, 0};
            float r = 1;
            if (s.h.sorte == ICI) {
                for (int j = 0; j < 3; j++) d += (o.p[j] - clip.p[j]) * (o.p[j] - clip.p[j]);
                r = f->commune(std::sqrt(d), PRES);
            }
            return {m(x.base, y.base) * r, m(x.droite, y.droite) * r, 0};
        }
        const float saut = std::fabs(x.p[0] - y.p[0]) + std::fabs(x.p[1] - y.p[1]) + std::fabs(x.p[2] - y.p[2]);
        const bool suit = s.h.sorte == AMBIANCE || s.h.sorte == ECHO;
        for (int j = 0; j < 3; j++) {
            const float p = saut > 20 ? x.p[j] : m(x.p[j], y.p[j]);
            avant[j] = p - clip.p[j], ici[j] = suit ? avant[j] : p - o.p[j];
            d += ici[j] * ici[j], d0 += avant[j] * avant[j], meme += o.d[j] * clip.d[j];
        }
        d = std::sqrt(d), d0 = std::sqrt(d0);
        const float base = m(x.base, y.base), la = f->reste(s.h, d0);
        float r = suit || d == d0 ? la : f->reste(s.h, d);
        if (s.h.sorte == CUIT) {  // jamais plus fort en s'approchant que ce que serait un bruit tout proche
            const float p = std::max(3.f, s.h.portee);
            r = std::min(f->commune(d, p) / f->commune(d0, p), std::max(1.f, 0.25f / std::max(base, 1e-6f)));
        }
        if (origine) *origine = base * la;
        // Le jeu l'a peut-être fait venir d'un peu à côté, ou en deux moitiés, une par oreille : cet écart est gardé, et se resserre avec la distance.
        const float ecart = (m(x.droite, y.droite) - cote(avant, d0, clip)) * meme * std::min(1.f, std::max(d0, 1.f) / std::max(d, 1.f));
        const float c = std::clamp(cote(ici, d, o) + ecart, 0.f, place::PI / 2), g = base * r;
        return {g * std::cos(c), g * std::sin(c), 0};
    }
    /// Ajoute à G et D les N échantillons à partir du DE-ième de la page, entendus de O à la fin de ce morceau.
    void meler(const Page& p, int de, int n, const Oreille& o, const Oreille& clip, float* G, float* D) {
        tour++;
        float sn = 0, sv = 0, loin = 0;
        lot.resize(p.suites.size());
        const int cle = std::min((de + n - 1) / (BLOC * SOUS), PAGE / SOUS - 1);
        for (size_t i = 0; i < lot.size(); i++) {
            const Page::Suite& s = p.suites[i];
            if (de + n <= s.h.de * BLOC || de >= (s.h.de + s.h.n) * BLOC) continue;
            float avant = 0;
            lot[i] = volume(s, float(std::min(de + n, (s.h.de + s.h.n) * BLOC)) / BLOC, o, clip, &avant);
            if (s.h.genre == 1 && (s.h.sorte == PLACE || s.h.sorte == CUIT)) sn += s.force[cle] * (lot[i].g * lot[i].g + lot[i].d * lot[i].d), sv += s.force[cle] * avant * avant;
        }
        for (int j = 0; j < 3; j++) loin += (o.p[j] - derniere.p[j]) * (o.p[j] - derniere.p[j]);
        const float garde = repart || loin > 25 ? 0 : std::exp(-float(n) / (0.4f * HZ));
        neuf = neuf * garde + sn * (1 - garde), vieux = vieux * garde + sv * (1 - garde), derniere = o, repart = false;
        echo = std::clamp(std::sqrt((neuf + 1e-9f) / (vieux + 1e-9f)), 0.f, 1.5f);
        for (size_t suite = 0; suite < lot.size(); suite++) {
            const Page::Suite& s = p.suites[suite];
            const int d0 = s.h.de * BLOC, d1 = d0 + s.h.n * BLOC, i0 = std::max(de, d0), i1 = std::min(de + n, d1);
            if (i0 >= i1 || (que && s.h.genre != que)) continue;
            Volume v = lot[suite];
            if (s.h.sorte == ECHO) v.g *= echo, v.d *= echo;
            auto [it, neuf] = volumes.try_emplace(s.h.cle, v);
            const Volume a = it->second;
            v.g = a.g + (v.g - a.g) * VERS, v.d = a.d + (v.d - a.d) * VERS;  // en cinq millisecondes : une coupe ne claque pas
            it->second = {v.g, v.d, tour};
            const float e = s.h.echelle;
            if (std::max(std::max(std::fabs(v.g), std::fabs(v.d)), std::max(std::fabs(a.g), std::fabs(a.d))) * e * 32768 < 1e-6f) continue;
            const float pg = (v.g - a.g) / float(i1 - i0), pd = (v.d - a.d) / float(i1 - i0);
            const int16_t* q = s.pcm.data() + (i0 - d0);
            float *g = G + (i0 - de), *d = D + (i0 - de);
            const int m = i1 - i0;
            int i = 0;
            const __m128 E = _mm_set1_ps(e), quatre = _mm_setr_ps(0, 1, 2, 3);
            __m128 vg = _mm_add_ps(_mm_set1_ps(a.g), _mm_mul_ps(_mm_set1_ps(pg), quatre)), vd = _mm_add_ps(_mm_set1_ps(a.d), _mm_mul_ps(_mm_set1_ps(pd), quatre));
            const __m128 ag = _mm_set1_ps(pg * 4), ad = _mm_set1_ps(pd * 4);
            for (; i + 4 <= m; i += 4) {
                const __m128i n16 = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(q + i));
                const __m128 x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpacklo_epi16(n16, n16), 16)), E);
                _mm_storeu_ps(g + i, _mm_add_ps(_mm_loadu_ps(g + i), _mm_mul_ps(x, vg))), _mm_storeu_ps(d + i, _mm_add_ps(_mm_loadu_ps(d + i), _mm_mul_ps(x, vd)));
                vg = _mm_add_ps(vg, ag), vd = _mm_add_ps(vd, ad);
            }
            for (; i < m; i++) {
                const float x = float(q[i]) * e;
                g[i] += x * (a.g + pg * float(i)), d[i] += x * (a.d + pd * float(i));
            }
        }
        if (tour % 256 == 0) std::erase_if(volumes, [&](const auto& x) { return tour - x.second.vu > 64; });
    }
    /// Les N échantillons de la prise à partir de l'instant X, à cheval sur deux pages s'il le faut. PAGES donne une page, ou rien si elle n'est pas là.
    template <class P>
    bool ajouter(double x, int n, const Oreille& o, const Oreille& clip, float* G, float* D, P&& pages) {
        bool tout = true;
        for (int fait = 0; fait < n;) {
            const double ici = x - f->retard + (double(fait) + 0.5) / HZ;
            const int k = f->page(ici);
            if (k < 0) break;
            const int de = int((ici - f->pages[size_t(k)].film) * HZ), la = std::min(n - fait, PAGE * BLOC - de);
            if (la <= 0) { fait++; continue; }  // entre deux pages
            if (const Page* p = pages(k); !p) tout = false;
            else meler(*p, de, la, o, clip, G + fait, D + fait);
            fait += la;
        }
        return tout;
    }
};
/// Trop de bruits forts d'un coup : on baisse juste ce qu'il faut, et le volume revient en un quart de seconde.
struct Limiteur {
    float k = 1;
    void passer(float* g, float* d, int n) {
        constexpr float MAX = 0.95f;
        float c = 0;
        for (int i = 0; i < n; i++) c = std::max(c, std::max(std::fabs(g[i]), std::fabs(d[i])));
        const float vise = c > MAX ? MAX / c : 1, avant = k;
        k = vise < k ? vise : std::min(vise, k + (1 - k) * (1 - std::exp(-float(n) / (0.25f * HZ))));
        for (int i = 0; i < n; i++) {
            const float v = avant + (k - avant) * std::min(1.f, float(i) / 16);
            g[i] = std::clamp(g[i] * v, -1.f, 1.f), d[i] = std::clamp(d[i] * v, -1.f, 1.f);
        }
    }
};
constexpr int PAS_FILM = 64;  // on écoute d'une nouvelle place tous les 64 échantillons

/// Tout un passage de la prise d'un coup, sans passer par la carte son (essais, et plus tard l'export).
inline bool rendre(const Fichier& f, double de, double a, const std::function<Oreille(double)>& ou, const std::function<Oreille(double)>& clip, std::vector<float>& s, int que = 0) {
    const int64_t n = int64_t((a - de) * HZ);
    if (n <= 0) return false;
    s.assign(size_t(n) * 2, 0.f);
    Table t;
    t.f = &f, t.que = que;
    Limiteur l;
    std::map<int, std::shared_ptr<Page>> la;
    auto page = [&](int k) {
        while (!la.empty() && la.begin()->first < k - 1) la.erase(la.begin());
        auto& p = la[k];
        if (!p) p = f.decoder(k);
        return p.get();
    };
    float g[PAS_FILM], d[PAS_FILM];
    for (int64_t i = 0; i < n; i += PAS_FILM) {
        const double x = de + double(i) / HZ;
        std::fill(std::begin(g), std::end(g), 0.f), std::fill(std::begin(d), std::end(d), 0.f);
        t.ajouter(x, PAS_FILM, ou(x), clip(x - f.retard), g, d, page);
        for (int j = 0; j < PAS_FILM; j++) g[j] *= f.gain, d[j] *= f.gain;
        l.passer(g, d, PAS_FILM);
        for (int j = 0; j < PAS_FILM && i + j < n; j++) s[size_t(i + j) * 2] = g[j], s[size_t(i + j) * 2 + 1] = d[j];
    }
    return true;
}
}  // namespace voix
