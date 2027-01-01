// L'horloge du jeu, menée à la main pendant l'export : le jeu avance d'exactement une image du film, puis son temps s'arrête le temps que l'image
// se calcule bien. Fumée, cheveux, vêtements et passants suivent donc le film, pas la vitesse à laquelle la carte graphique le calcule.
//
// Une fois par image, le jeu demande l'heure à Windows (QueryPerformanceCounter), en déduit le temps passé depuis l'image d'avant (jamais moins d'un
// soixantième de seconde), le multiplie par le plus fort de ses sept ralentis, et met à l'heure toutes ses montres. ViceHook ne laisse pas passer devant
// cette fonction ; mais elle appelle Windows par une case en mémoire. Pendant l'export, cette case mène chez nous : à elle seule, et à cet endroit
// seulement, on répond qu'un soixantième de seconde est passé, et le ralenti fait le reste. Tout ce qui ne suit pas le ralenti (scripts, chargements)
// continue donc de vivre ; en lui donnant directement le pas, les scripts ne passaient plus qu'une fois sur vingt (version 1.0.2.1).
// Hors de l'export, rien n'est détourné.
#pragma once
#include "memory_query.h"
#include "vicehook.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <intrin.h>
#include <mutex>
#include <utility>
#include <vector>

namespace cadence {
using HeureFn = BOOL(WINAPI*)(LARGE_INTEGER*);
inline HeureFn g_vraie;
inline void** g_case;                          // la case, tant qu'elle mène chez nous
inline void** g_laCase;
inline const void* g_retour;                   // d'où l'appel qui compte est fait
inline const volatile int64_t* g_heure;        // l'heure de l'image d'avant
inline volatile float* g_ralentis;             // les sept ; le deuxième est celui que règlent les scripts
inline float g_ralentis0[7];
inline volatile float* g_mini;                 // le pas le plus court permis : un trois-millième de seconde, trop pour cinq images arrêtées sur six
inline float g_mini0;
inline uint8_t* g_rendu;                       // la montre du dessin, qui ignore les ralentis : +0xC le pas, +0x10 en millièmes, +0x14 son inverse
inline bool g_tenus;                           // ils portent notre valeur
inline std::mutex g_verrou;
inline int g_etat;                             // 0 pas cherché, 1 trouvé, -1 absent
inline const char* g_pourquoi = "";
inline double g_frequence = 1e7;
inline std::atomic<float> g_pas{-1}, g_passe{1.0f / 60};  // le pas voulu, en secondes ; négatif : le jeu mène. Et le temps que l'on dit passé
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_images{0};
/// Le temps presque arrêté, comme quand l'éditeur met en pause : jamais nul, le jeu divise par lui.
constexpr float ARRET = 1.0f / 60000;

/// Ce que le jeu lira à sa prochaine image. Ses ralentis, il les a déjà lus quand il nous demande l'heure.
inline void regler(float pas) {
    const float passe = std::max(1.0f / 60, pas), v = pas / passe;
    g_passe = passe;
    for (int i = 0; i < 7; i++) g_ralentis[i] = v;
    g_pas = pas;
}
// Mode de secours : ViceCut n'est là qu'à certaines images du jeu (frame_tick.h). Le pas d'un passage, vécu par chacune d'elles, faisait vivre le jeu 1,1 à 1,2 fois
// trop vite. Il se partage entre les images que l'on attend d'ici au passage suivant ; ce qui manque ou dépasse est rendu peu à peu. Le donner à une seule et
// arrêter les autres serait plus simple, mais un temps qui s'arrête et repart fait éclater les cheveux et les robes (export_frames.h).
inline std::atomic<bool> g_secours{false};     // voulu
inline bool g_partage;                         // en cours
inline float g_voulu, g_vecu;                  // le pas demandé au dernier passage ; celui de la dernière image du jeu
inline double g_reste, g_borne;                // demandé et pas encore vécu ; au plus
inline double g_rythme = 1;                    // images du jeu d'un passage à l'autre, en moyenne
inline int g_vues;                             // depuis le dernier passage
inline std::atomic<long> g_passees{0}, g_auPassage{0};  // images du jeu, menées ou non ; et combien au dernier passage
inline std::atomic<int64_t> g_depart{0}, g_delai{0};    // quand celle-ci a commencé ; le script passe d'habitude tant après
constexpr float DOUCEUR = 1.25f;               // d'une image du jeu à la suivante
constexpr double LARGE = 10;                   // en pas
/// À chaque image du jeu : elle vit le pas réglé, on prépare la suivante.
inline void partager() {
    g_vecu = g_pas, g_reste -= g_vecu, g_vues++;
    const double pas = g_voulu / g_rythme * std::clamp(1 + g_reste / (LARGE * g_voulu), 0.0, 1.5);
    regler(std::max(1e-6f, std::clamp(float(pas), g_pas / DOUCEUR, g_pas * DOUCEUR)));
}
inline void demander(float pas) {
    if (!std::exchange(g_partage, true)) g_reste = g_borne = g_voulu = 0, g_vues = 0, regler(g_pas > 0 ? float(g_pas) : float(pas / g_rythme));
    if (g_vues) g_rythme += (std::min(double(g_vues), 3 * g_rythme + 2) - g_rythme) * 0.05, g_reste += pas, g_vues = 0;
    else g_reste += pas - g_voulu;
    g_voulu = pas, g_borne = std::max(LARGE * pas, g_borne * 0.98), g_reste = std::clamp(g_reste, -g_borne, g_borne);
}

/// En mode de secours, pendant un export : combien d'images du jeu depuis le dernier passage du script.
inline long depuisPassage() {
    const long d = g_passees - g_auPassage;
    return g_secours && g_case && d > 0 ? d : 0;
}
inline int64_t depuisDepart() {
    LARGE_INTEGER t;
    return g_vraie(&t) ? t.QuadPart - g_depart : 0;
}
/// Combien de rangs le script aurait donnés depuis son dernier passage s'il n'en manquait aucun : celui de l'image en cours vient à l'heure où il passe d'habitude.
inline long enAttente() {
    const long d = depuisPassage();
    return d ? d - 1 + (depuisDepart() >= g_delai) : 0;
}
inline bool g_enSecours;                       // au passage d'avant
inline int g_notes, g_doubles;                 // délais notés ; passages de suite dans la même image
/// À un passage : combien d'images il a manquées ; -1 s'il repasse dans la même.
inline long manquees() {
    static int64_t delais[9];
    int& n = g_notes;
    const long ici = g_passees, d = ici - g_auPassage;
    const bool compte = std::exchange(g_enSecours, bool(g_secours)) || g_secours;  // celles d'avant la sortie du mode comptent encore
    g_doubles = d ? 0 : g_doubles + 1;
    if (!g_case || !compte || g_doubles > 3) return g_auPassage = ici, n = 0;  // plus personne ne compte les images : le rang doit avancer quand même
    if (d > 0) {  // la médiane : une image qui traîne une seconde ne doit pas le fausser
        delais[n++ % 9] = depuisDepart();
        int64_t m[9];
        const int k = std::min(n, 9);
        std::copy(delais, delais + k, m), std::nth_element(m, m + k / 2, m + k), g_delai = m[k / 2];
        if (n >= 18) n -= 9;
    }
    g_auPassage = ici;
    return d - 1;
}

inline BOOL WINAPI heure(LARGE_INTEGER* t) {
    if (_ReturnAddress() != g_retour) return g_vraie(t);
    g_dedans++;
    const BOOL r = g_vraie(t);
    if (r) g_depart = t->QuadPart, g_passees++;
    if (r && g_pas > 0) {
        t->QuadPart = *g_heure + int64_t(std::ceil(double(g_passe) * g_frequence)), g_images++;
        if (g_secours && g_verrou.try_lock()) {  // sans attendre : `rendre` le garde tant que quelqu'un est ici
            if (g_partage && g_pas > 0) partager();
            g_verrou.unlock();
        }
    }
    g_dedans--;
    return r;
}
/// Ce que vise l'instruction en P, si elle commence bien par ces octets.
inline uint8_t* vise(const uint8_t* p, const char* debut, size_t n) {
    uint8_t o[12];
    int32_t d;
    if (!vh::memRead || !vh::memRead(p, o, n + 4) || memcmp(o, debut, n)) return nullptr;
    return memcpy(&d, o + n, 4), const_cast<uint8_t*>(p) + n + 4 + d;
}
/// Une fois. Vrai si tout est là, à la place et avec l'allure attendues.
inline bool trouver() {
    if (g_etat) return g_etat > 0;
    g_etat = -1;
    int n = 0;
    const auto* f = vh::patternFind ? static_cast<const uint8_t*>(vh::patternFind("56 57 53 48 83 EC 70 C5 78 29 4C 24 60 C5 78 29 44 24 50 C5 F8 29 7C 24 40 C5 F8 29 74 24 30 48 8D 0D ? ? ? ? E8 ? ? ? ? 48 8B 35", &n)) : nullptr;
    if (!f || n != 1) return g_pourquoi = "fonction introuvable", false;
    uint8_t appel[2];
    if (!vh::memRead(f + 0x1E8, appel, 2) || appel[0] != 0xFF || appel[1] != 0xD7) return g_pourquoi = "appel introuvable", false;
    g_retour = f + 0x1EA;
    g_laCase = reinterpret_cast<void**>(vise(f + 0x1D1, "\x48\x8B\x3D", 3)), g_heure = reinterpret_cast<const volatile int64_t*>(vise(f + 0x1ED, "\x48\x8B\x0D", 3));
    g_ralentis = reinterpret_cast<volatile float*>(vise(f + 0x16B, "\xC5\xFA\x10\x3D", 4));
    if (const uint8_t* montre = vise(f + 0x23B, "\xE8", 1)) g_mini = reinterpret_cast<volatile float*>(vise(montre + 0x3D, "\xC5\xFA\x10\x0D", 4));
    if (!g_ralentis || !g_mini || !g_laCase || !g_heure) return g_pourquoi = "instructions différentes", false;
    if (uint8_t* pas = vise(f + 0x3DA, "\xC5\xFA\x11\x05", 4)) g_rendu = pas - 0xC;  // absente : l'export marche, les cheveux bougent un peu trop
    const HMODULE k = GetModuleHandleW(L"kernel32.dll");
    void* v = k ? reinterpret_cast<void*>(GetProcAddress(k, "QueryPerformanceCounter")) : nullptr;
    LARGE_INTEGER t, q, x;
    if (!v || (*g_laCase != v && !memoire::ancienneCopie(*g_laCase))) {
        // tequila peut y avoir mis la sienne : elle convient si elle donne la même heure que Windows.
        void* la = *g_laCase;
        if (!la) return g_pourquoi = "case vide", false;
        QueryPerformanceCounter(&t), reinterpret_cast<HeureFn>(la)(&x), QueryPerformanceCounter(&q);
        if (x.QuadPart < t.QuadPart || x.QuadPart > q.QuadPart) return g_pourquoi = "une autre horloge", false;
        v = la;
    }
    g_vraie = reinterpret_cast<HeureFn>(v);
    QueryPerformanceFrequency(&q), QueryPerformanceCounter(&t);
    g_frequence = double(q.QuadPart);
    if (const int64_t age = t.QuadPart - *g_heure; age < 0 || age > 5 * q.QuadPart) return g_pourquoi = "l'heure d'avant n'y est pas", false;
    for (int i = 0; i < 7; i++) if (const float a = g_ralentis[i]; !(a >= 0 && a <= 10)) return g_pourquoi = "ralentis inattendus", false;
    if (const float a = *g_mini; !(a > 0 && a < 0.01f)) return g_pourquoi = "pas le plus court inattendu", false;
    return g_etat = 1, g_pourquoi = "", true;
}
// Le temps que le corps vit à cette image d'un export, pour ses cheveux et ses vêtements ; négatif, celui du jeu. Et s'il peut leur être donné (hair_clock.h).
inline std::atomic<float> g_corps{-1};
inline std::atomic<double> g_corpsVecu{0};  // en tout, depuis le chargement du mod : le jeu saute des images pour ceux qui sont loin
inline std::atomic<bool> g_tenable{false};
inline std::atomic<bool> g_voyage{false};  // avec le flou : sa place change aussi pendant que ses gestes sont tenus
/// L'éditeur est à l'arrêt. Le jeu a beau être ralenti mille fois, il avance d'un trois-millième de seconde au moins par image, et sa montre du dessin d'une
/// image entière : les cheveux retombaient encore pendant cinq secondes, puis sursautaient à la reprise. Les deux s'arrêtent presque aussi.
inline std::atomic<bool> g_calme{false};
inline void calmer(bool oui) {
    if (oui == g_calme) return;
    std::lock_guard<std::mutex> g(g_verrou);
    if (oui && (g_tenus || g_case || !trouver())) return;
    if (oui) g_mini0 = *g_mini, *g_mini = 1e-6f;
    else if (!g_tenus) *g_mini = g_mini0;
    g_calme = oui;
}
/// À chaque image du jeu : le pas de la suivante, en secondes ; négatif, le jeu reprend son rythme.
inline void mener(float pas) {
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_case) pas = -1;
    if (pas > 0) {
        if (!std::exchange(g_tenus, true)) {
            for (int i = 0; i < 7; i++) g_ralentis0[i] = g_ralentis[i];
            g_mini0 = *g_mini, *g_mini = 1e-6f;
        }
        if (g_secours) return demander(pas);
        // Au sortir du mode de secours, le pas revient peu à peu lui aussi.
        const float va = g_partage && g_vecu > 0 ? std::clamp(pas, g_vecu / DOUCEUR, g_vecu * DOUCEUR) : pas;
        g_partage = va != pas, g_vecu = va, regler(va);
        return;
    }
    if (std::exchange(g_tenus, false)) {
        for (int i = 0; i < 7; i++) g_ralentis[i] = i == 1 ? 0.001f : g_ralentis0[i];  // le script remet le sien aussitôt
        *g_mini = g_mini0;
    }
    g_partage = false, g_pas = pas;
}
/// Une fois l'heure mise, avant que l'image se dessine : les cheveux suivent la montre du dessin, qui avance d'un soixantième de seconde par image du jeu,
/// donc bien plus vite que le film ; ils volaient. Pendant l'export, elle avance du même pas que les autres.
inline void accorder() {
    const float pas = g_calme ? 1e-5f : float(g_pas);
    if ((!g_case && !g_calme) || !g_rendu || pas <= 0) return;
    *reinterpret_cast<volatile float*>(g_rendu + 0xC) = pas;
    *reinterpret_cast<volatile int*>(g_rendu + 0x10) = int(pas * 1000);
    *reinterpret_cast<volatile float*>(g_rendu + 0x14) = 1 / pas;
}
/// Labo : des cases du jeu tenues à une valeur à chaque image, pour trouver laquelle mène les cheveux. Vide, elle ne fait rien.
struct CaseTenue { volatile float* ou; float v; };
inline std::vector<CaseTenue> g_cases;
inline std::mutex g_verrouCases;
inline void tenirCases() {
    std::lock_guard<std::mutex> g(g_verrouCases);
    for (const CaseTenue& c : g_cases) *c.ou = c.v;
}
/// Au début de l'export.
inline bool prendre() {
    calmer(false);
    std::lock_guard<std::mutex> g(g_verrou);
    if (g_case) return true;
    if (!trouver() || !memoire::ecrire(g_laCase, reinterpret_cast<void*>(&heure), *g_laCase)) return false;
    g_auPassage = long(g_passees), g_delai = 0, g_enSecours = false, g_notes = g_doubles = 0;
    return g_case = g_laCase, true;
}
/// À la fin. Vrai quand plus personne n'est dans notre code.
inline bool rendre() {
    calmer(false), mener(-1);
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_case) return true;
    if (!memoire::ecrire(g_case, reinterpret_cast<void*>(g_vraie), reinterpret_cast<void*>(&heure))) return false;
    g_case = nullptr;
    Sleep(50);
    for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
    return !g_dedans;
}
}  // namespace cadence
