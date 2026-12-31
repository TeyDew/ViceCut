// La fumée des pneus et leurs traces au sol. Le jeu les tire de la physique des roues, que la relecture ne fait pas tourner : une voiture
// qui dérapait dans un clip ne fumait pas, et ses traces, posées pendant l'enregistrement, étaient déjà sur la route.
//
// À l'enregistrement, on écoute donc les fonctions du jeu qui les font : quatre effets de roue (frottement, terre et poussière, patinage,
// pneu qui chauffe), appelés à chaque image pour chaque roue tant qu'ils durent, et celle qui ajoute un point à une trace. La prise garde
// ce qu'elles ont reçu ; la relecture les rappelle au même instant, avec le véhicule qui joue la prise. Les traces déjà là sont
// d'abord effacées, autour des points de la prise seulement.
//
// Un effet reçoit : 24 octets de clé (le même effet tant qu'elle revient ; elle commence par le numéro interne du véhicule), +0x18 l'effet, +0x20 l'entité, +0x28 l'os, +0x30 sa place par rapport
// à elle, +0x70 et la suite ses réglages. Une trace : +0x00 la clé, +0x08 son dessin, +0x0C son genre, +0x20 le point, +0x30 la normale,
// +0x40 la largeur, +0x48 la couleur, puis la matière du sol. Le reste est ce qui traînait en mémoire : jamais gardé.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <vector>

namespace pneus {
constexpr int EFFETS = 4, TRACE = 4, TOUT = 5;
constexpr size_t REGLAGES = 0x90, DESSIN = 0x118;
constexpr size_t FINS[EFFETS]{0xAF, 0xBF, 0xA6, 0x80};  // où s'arrête ce que chacun lit
constexpr uint32_t PERSONNE = 0x1FFFF;                 // « aucune entité » dans les numéros internes du jeu

#pragma pack(push, 1)
struct BlocFumee { uint8_t quoi; uint32_t voiture; uint16_t cle, teinte; uint32_t effet; int32_t os; uint8_t reglages[REGLAGES]; };
struct BlocTrace { uint16_t cle, dessin; float p[3], n[3], largeur; uint32_t couleur; };
#pragma pack(pop)

struct Appel { int quoi; const uint8_t* entite; uint16_t teinte; uint8_t o[DESSIN]; };
using Fn = uint64_t(__fastcall*)(void*, void*, void*, void*);
inline Fn g_vraies[TOUT];
inline uint8_t* g_cibles[TOUT];
inline int g_crochets[TOUT];
inline relais::Reprise g_reprises[TOUT];
inline int g_etat = -1;                       // -1 pas encore cherchées, 0 introuvables, 1 prêtes
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_ecoute{false};     // une prise est en cours
inline std::atomic<long> g_perdus{0}, g_fautes{0};
inline std::atomic<int> g_avance{1};          // de combien d'images la relecture donne ses traces d'avance
inline std::mutex g_verrou;
inline std::vector<Appel> g_appels;
inline uint8_t* const* g_tables;              // les tables d'objets du jeu, une par genre
inline uint8_t* g_genres;                     // les réglages de chaque genre de trace ; à +0x10 et +0x14, jusqu'où on la voit
inline uint8_t* g_liste;                      // les traces en cours du jeu : leur place, leur nombre, puis une adresse chacune

/// Ne garder d'une trace que ce que le jeu y a mis ; le point, la normale, la largeur et la couleur sont à part.
inline void nettoyer(uint8_t* o) {
    auto vide = [&](size_t a, size_t b) { memset(o + a, 0, b - a); };
    auto u32 = [&](size_t a, uint32_t v) { memcpy(o + a, &v, 4); };
    vide(0, 8), vide(0xD, 0x10), vide(0x14, 0x44), vide(0x48, 0x4C), vide(0x54, 0x80), vide(0x84, 0x88), vide(0x94, 0xA0);
    u32(0xC0, 0xFFFF0000), u32(0xC8, PERSONNE), u32(0xCC, 0), u32(0x100, PERSONNE), u32(0x104, PERSONNE), vide(0x10E, DESSIN);
}

template <int QUOI>
uint64_t __fastcall passe(void* a, void* b, void* c, void* d) {
    g_dedans++;
    const uint64_t r = g_vraies[QUOI](a, b, c, d);
    if (g_ecoute && a) {
        Appel x{QUOI, nullptr, 0, {}};
        const auto s = static_cast<const uint8_t*>(a);
        if (QUOI == TRACE) memcpy(x.o, s, DESSIN);
        else {
            memcpy(x.o, s, FINS[QUOI]), memcpy(&x.entite, s + 0x20, 8);
            // La teinte du sol, que le jeu a calculée en route (seulement pour les effets qui la prennent).
            if (QUOI < 2 && b && static_cast<const uint8_t*>(b)[0x71] == 1) memcpy(&x.teinte, static_cast<const uint8_t*>(b) + 0x72, 2);
        }
        if (QUOI != TRACE || s[0xC] < 6) {  // 6 : une tache sur une entité (sang, saleté), pas une trace
            std::lock_guard<std::mutex> l(g_verrou);
            if (g_appels.size() < 4096) g_appels.push_back(x);
            else g_perdus++;
        }
    }
    g_dedans--;
    return r;
}

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead) return false;
    static const char* motifs[TOUT]{
        "56 57 53 48 83 EC 70 48 8B 41 10 48 89 D3 48 89 CE 8B 51 18 48 8D 4C 24 50 4C 8D 44 24 3F 45 31 C9 48 89 41 10 C5 F8 10 06 C5 F8 29 01 "
        "C7 44 24 28 00 00 00 00 C6 44 24 20 00 E8 ? ? ? ? 48 85 C0 0F 84 11 01 00 00",
        "56 57 53 48 83 EC 70 48 8B 41 10 48 89 D3 48 89 CE 8B 51 18 48 8D 4C 24 50 4C 8D 44 24 3F 45 31 C9 48 89 41 10 C5 F8 10 06 C5 F8 29 01 "
        "C7 44 24 28 00 00 00 00 C6 44 24 20 00 E8 ? ? ? ? 48 85 C0 0F 84 1F 01 00 00",
        "56 57 48 83 EC 68 48 8B 41 10 48 89 CE 8B 51 18 48 8D 4C 24 50 4C 8D 44 24 3F 45 31 C9 48 89 41 10 C5 F8 10 06 C5 F8 29 01 "
        "C7 44 24 28 00 00 00 00 C6 44 24 20 00 E8 ? ? ? ? 48 85 C0 0F 84 15 01 00 00",
        "56 57 48 83 EC 58 48 8B 41 10 48 89 CE 8B 51 18 48 8D 4C 24 40 4C 8D 44 24 3F 45 31 C9 48 89 41 10 C5 F8 10 06 C5 F8 29 01 "
        "C7 44 24 28 00 00 00 00 C6 44 24 20 00 E8 ? ? ? ? 48 85 C0 0F 84 81 00 00 00",
        "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC 48 01 00 00 C5 F8 29 BC 24 30 01 00 00 C5 F8 29 B4 24 20 01 00 00 0F B6 41 0C 48 89 CE "
        "48 83 F8 06 0F 85 ? ? ? ? 80 A6 FD 00 00 00 7F"};
    for (int i = 0; i < TOUT; i++) {
        int n = 0;
        auto p = static_cast<uint8_t*>(relais::chercher(motifs[i], &n));
        if (!p || n != 1) return false;
        g_cibles[i] = p, g_vraies[i] = reinterpret_cast<Fn>(p);
    }
    // La fonction des traces retrouve le sol par son numéro : « mov eax, 511h ; lea r15, [tables] ».
    static const uint8_t suite[]{0xB8, 0x11, 0x05, 0, 0, 0x4C, 0x8D, 0x3D};
    uint8_t c[12];
    int32_t d;
    if (!vh::memRead(g_cibles[TRACE] + 0x70, c, sizeof c) || memcmp(c, suite, sizeof suite)) return false;
    memcpy(&d, c + 8, 4);
    g_tables = reinterpret_cast<uint8_t* const*>(g_cibles[TRACE] + 0x7C + d);
    // « lea rsi, [liste] », plus loin dans la même.
    if (!vh::memRead(g_cibles[TRACE] + 0x1BB, c, 7) || memcmp(c, "\x48\x8D\x35", 3)) return false;
    memcpy(&d, c + 3, 4);
    g_liste = g_cibles[TRACE] + 0x1C2 + d;
    // « lea r8, [genres] » : 32 octets par genre de trace.
    if (!vh::memRead(g_cibles[TRACE] + 0x4F, c, 7) || memcmp(c, "\x4C\x8D\x05", 3)) return false;
    memcpy(&d, c + 3, 4);
    g_genres = g_cibles[TRACE] + 0x56 + d;
    g_etat = 1;
    return true;
}
/// Fil du script. Vrai quand tout est écouté.
inline bool accrocher(HMODULE m) {
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    void* detours[TOUT]{reinterpret_cast<void*>(&passe<0>), reinterpret_cast<void*>(&passe<1>), reinterpret_cast<void*>(&passe<2>),
                        reinterpret_cast<void*>(&passe<3>), reinterpret_cast<void*>(&passe<4>)};
    bool tous = true;
    for (int i = 0; i < TOUT; i++) {
        if (g_crochets[i] > 0) continue;
        auto vraie = reinterpret_cast<void**>(&g_vraies[i]);
        g_crochets[i] = vh::hookInstall(m, g_cibles[i], detours[i], vraie, nullptr, 0);
        if (g_crochets[i] <= 0 && relais::reprendre(g_cibles[i], detours[i], vraie, g_reprises[i])) g_crochets[i] = squelette::REPRIS;
        if (g_crochets[i] <= 0) tous = false, g_vraies[i] = reinterpret_cast<Fn>(g_cibles[i]);
    }
    return tous;
}
inline bool decrocher() {
    g_ecoute = false;
    for (int i = 0; i < TOUT; i++) {
        if (g_crochets[i] > 0 && !relais::rendre(g_reprises[i])) vh::hookRemove(g_crochets[i]);
        g_crochets[i] = 0;
    }
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
inline void ecouter(bool oui) {
    g_ecoute = oui;
    std::lock_guard<std::mutex> l(g_verrou);
    g_appels.clear();
}
inline void recolter(std::vector<Appel>& v) {
    v.clear();
    std::lock_guard<std::mutex> l(g_verrou);
    v.swap(g_appels);
}

// ---------------------------------------------------------------- à l'enregistrement : des numéros à la place des adresses
struct Numeros {
    struct Suite { uint16_t n; double t; };
    std::map<std::pair<uint64_t, uint64_t>, uint16_t> effets;
    std::map<uint64_t, Suite> traces;
    std::map<std::vector<uint8_t>, uint16_t> dessins;
    uint16_t suivante = 1;

    uint16_t effet(const Appel& a) {
        uint64_t k[3];
        memcpy(k, a.o, 24);
        const std::pair<uint64_t, uint64_t> c{k[0] * 0x9E3779B97F4A7C15ull ^ k[1] ^ uint64_t(a.quoi) << 60, k[2] ^ uint64_t(uintptr_t(a.entite))};
        return effets.try_emplace(c, uint16_t(effets.size() + 1)).first->second;
    }
    /// Une roue qui ne marque plus depuis un moment commence une autre trace : reposées d'un coup, les deux seraient reliées.
    uint16_t trace(const Appel& a, double t) {
        uint64_t k;
        memcpy(&k, a.o, 8);
        auto [it, neuve] = traces.try_emplace(k, Suite{suivante, t});
        if (neuve) suivante++;
        else if (t - it->second.t > 0.3) it->second.n = suivante++;
        it->second.t = t;
        return it->second.n;
    }
    /// Le numéro du dessin, et s'il est nouveau. `o` a été nettoyé.
    std::pair<uint16_t, bool> dessin(const uint8_t* o) {
        auto [it, neuf] = dessins.try_emplace(std::vector<uint8_t>(o, o + DESSIN), uint16_t(dessins.size()));
        return {it->second, neuf};
    }
};

// ---------------------------------------------------------------- à la relecture (dans l'image du jeu)
constexpr uint64_t MARQUE = 0x5649434543555400ull;  // les clés de ViceCut, qu'aucune du jeu ne peut valoir
/// Le numéro interne d'une entité. Un effet dont la clé ne commence pas par celui de son véhicule est jeté par le jeu, sans rien dire.
inline uint32_t numero(const uint8_t* e) {
    const uint32_t genre = e[0x30];
    const uint8_t* t = genre < 32 ? g_tables[genre] : nullptr;
    if (!t) return 0;
    uint64_t debut, etats;
    uint32_t pas;
    memcpy(&debut, t, 8), memcpy(&pas, t + 8, 4), memcpy(&etats, t + 0x28, 8);
    if (!pas || !etats || uint64_t(e) < debut || (uint64_t(e) - debut) % pas) return 0;
    const uint32_t i = uint32_t((uint64_t(e) - debut) / pas);
    return (reinterpret_cast<const uint32_t*>(etats)[i] << 5 & 0xFFC00000) | genre << 17 | (i & 0x1FFFF);
}
inline bool relancer(const BlocFumee& b, uint8_t* entite, uint64_t piste, uint32_t tour = 0) {
    if (g_etat != 1 || !entite || b.quoi >= EFFETS) return false;
    alignas(32) uint8_t o[0x30 + REGLAGES + 0x20]{}, sol[0x80]{};
    memcpy(o + 0x18, &b.effet, 4), memcpy(o + 0x20, &entite, 8), memcpy(o + 0x28, &b.os, 4), memcpy(o + 0x30, b.reglages, REGLAGES);
    sol[0x71] = 1, memcpy(sol + 0x72, &b.teinte, 2);  // teinte déjà connue : le jeu ne la recalcule pas
    __try {
        const uint64_t cle[3]{uint64_t(0x56494300u | b.quoi) << 32 | numero(entite), uint64_t(b.cle) << 32 | piste, tour};
        if (!uint32_t(cle[0])) return false;
        memcpy(o, cle, 24);
        g_vraies[b.quoi](o, sol, nullptr, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, g_etat = 0, false;
    }
}
/// De 0 (les traces du jeu, telles quelles) à 1 (appuyées). Trois fois au plus : une roue qui roule marque bien moins que celle qui dérape, et ça doit se voir.
inline std::atomic<float> g_force{0.f};
/// Seulement la gomme, blanche pour le jeu : il teinte la trace d'une roue qui sort de l'herbe, de la boue ou du sang, à peine ; renforcée avec le reste, celle de
/// l'herbe barrait la route d'un vert vif.
inline bool gomme(uint32_t couleur, uint8_t genre) { return (couleur & 0xFFFFFF) == 0xFFFFFF && (genre == 1 || genre == 2); }  // genre 0 : ce ne sont pas des roues
inline uint32_t renforcer(uint32_t couleur, float force) {
    const float a = float(couleur >> 24) / 255, k = 1 + 2 * force;
    return (couleur & 0xFFFFFF) | uint32_t(std::lround(255 * (1 - std::pow(1 - a, k)))) << 24;
}
/// La clé d'une trace de ViceCut. TOUR change à chaque repose : une trace effacée mais pas encore partie ne peut pas être prise pour la neuve.
inline uint64_t cleTrace(uint16_t suite, uint32_t tour) { return MARQUE >> 32 << 32 | uint64_t(tour & 0xFFFF) << 16 | suite; }
/// Comment reposer les points d'une prise. Le jeu coupe une trace dès qu'une image passe sans nouveau point : une suite de la prise en contient donc
/// plusieurs, et relier ces bouts ferait marquer la roue là où elle ne touchait plus.
struct Suites {
    std::vector<uint16_t> suite, rang;  // de chaque point : sa trace, et son rang dedans
    std::vector<uint32_t> fin;          // de chaque trace : son dernier point
    std::vector<uint32_t> apres;        // de chaque point : le suivant de sa trace, 0 s'il n'y en a pas
};
inline Suites couper(const std::vector<BlocTrace>& t, const std::vector<float>& quand) {
    Suites r;
    std::map<uint16_t, uint32_t> dernier;
    for (size_t i = 0; i < t.size(); i++) {
        const auto it = dernier.find(t[i].cle);
        bool meme = it != dernier.end();
        if (meme) {
            const BlocTrace& a = t[it->second];
            const float x = a.p[0] - t[i].p[0], y = a.p[1] - t[i].p[1], z = a.p[2] - t[i].p[2];
            meme = quand[i] - quand[it->second] < 0.075f && x * x + y * y + z * z < 9 * 9;
        }
        if (!meme && r.fin.size() < 0xFFFF) r.fin.push_back(0), r.suite.push_back(uint16_t(r.fin.size() - 1)), r.rang.push_back(0);
        else if (meme) r.suite.push_back(r.suite[it->second]), r.rang.push_back(uint16_t(r.rang[it->second] + 1));
        else r.suite.push_back(0xFFFE), r.rang.push_back(0);
        r.apres.push_back(0);
        if (meme) r.apres[it->second] = uint32_t(i);
        r.fin[r.suite.back()] = uint32_t(i), dernier[t[i].cle] = uint32_t(i);
    }
    return r;
}
/// Où est la roue à l'instant T, entre le point A de sa trace et le suivant B : l'enregistrement n'en a qu'un par image, soit un vide de 60 cm à 70 km/h.
inline BlocTrace bout(const BlocTrace& a, float ta, const BlocTrace& b, float tb, float t) {
    BlocTrace r = a;
    const float f = tb > ta ? std::clamp((t - ta) / (tb - ta), 0.f, 1.f) : 1.f;
    for (int k = 0; k < 3; k++) r.p[k] += (b.p[k] - a.p[k]) * f, r.n[k] += (b.n[k] - a.n[k]) * f;
    return r.largeur += (b.largeur - a.largeur) * f, r;
}
/// Combien de points le jeu garde sans en jeter (8192 places pour toutes les traces, les siennes comprises ; il fait le ménage aux quatre cinquièmes).
constexpr size_t PLACES = 5200;
/// Quels points reposer d'un coup, des VEUT premiers : tous s'ils tiennent, sinon les récents (après l'instant RECENT) et les autres de loin en loin.
/// Trop nombreux, les derniers, ceux que l'on regarde, ne trouvaient plus de place.
inline std::vector<bool> choisir(const Suites& s, const std::vector<float>& quand, size_t veut, float recent) {
    std::vector<bool> r(veut, true);
    if (veut <= PLACES) return r;
    const size_t vieux = size_t(std::lower_bound(quand.begin(), quand.begin() + ptrdiff_t(veut), recent) - quand.begin());
    size_t n = 0;
    for (size_t pas = 2; pas <= 6; pas++) {
        n = veut - vieux;
        for (size_t i = 0; i < vieux; i++) n += r[i] = s.rang[i] % pas == 0 || s.fin[s.suite[i]] == i;
        if (n <= PLACES) return r;
    }
    for (size_t i = 0; i < veut && n > PLACES; i++) if (r[i]) r[i] = false, n--;
    return r;
}
struct Boule { float p[3], rayon; };
/// Retire du sol les traces de ViceCut, et celles du jeu qui finissent dans une de ces boules (les mêmes, posées pendant l'enregistrement). La fonction du
/// jeu qui efface autour d'un point ne retire une trace que si elle y tient tout entière : les longues restaient, et chaque repose s'empilait dessus.
inline int retirer(const std::vector<Boule>& boules) {
    if (g_etat != 1 || !g_liste) return 0;
    int r = 0;
    __try {
        const uint32_t n = std::min(*reinterpret_cast<const uint32_t*>(g_liste + 4), 0x400u);
        for (uint32_t i = 0; i < n; i++) {
            uint8_t* t = reinterpret_cast<uint8_t* const*>(g_liste + 8)[i];
            if (!t) continue;
            bool oui = *reinterpret_cast<const uint64_t*>(t) >> 32 == MARQUE >> 32;
            const float* p = reinterpret_cast<const float*>(t + 0x20);
            for (size_t k = 0; !oui && k < boules.size(); k++) {
                const float x = p[0] - boules[k].p[0], y = p[1] - boules[k].p[1], z = p[2] - boules[k].p[2];
                oui = x * x + y * y + z * z < boules[k].rayon * boules[k].rayon;
            }
            if (oui) *reinterpret_cast<uint32_t*>(t + 0x8C) |= 1, r++;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_liste = nullptr; }
    return r;
}
/// Garde ouvertes les traces de ce tour qui ont encore des points à venir (après POSES) : entre deux points, il passe plusieurs images, bien plus en exportant.
inline void tenir(const Suites& s, size_t poses, uint32_t tour) {
    if (g_etat != 1 || !g_liste) return;
    __try {
        const uint32_t n = std::min(*reinterpret_cast<const uint32_t*>(g_liste + 4), 0x400u);
        uint16_t vues[64];
        int nv = 0;
        for (uint32_t i = n; i--;) {  // de la plus récente à la plus ancienne : un demi-tour en ouvre une autre, sous la même clé
            uint8_t* t = reinterpret_cast<uint8_t* const*>(g_liste + 8)[i];
            if (!t) continue;
            const uint64_t c = *reinterpret_cast<const uint64_t*>(t);
            const uint16_t q = uint16_t(c);
            if (c != cleTrace(q, tour) || q >= s.fin.size() || s.fin[q] < poses || *reinterpret_cast<const uint32_t*>(t + 0x8C) & 5) continue;
            if (std::find(vues, vues + nv, q) != vues + nv) continue;
            if (nv < 64) vues[nv++] = q;
            if (auto& reste = *reinterpret_cast<int32_t*>(t + 0x84); reste > 0 && reste < 3) reste = 3;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_liste = nullptr; }
}
/// Le jeu efface une trace entre 48 et 60 m de la caméra : filmée d'un peu haut, une route n'en avait plus. LOIN tant qu'un clip est ouvert, puis comme avant.
inline void voirLoin(bool loin) {
    if (g_etat != 1 || !g_genres) return;
    __try {
        for (int i = 0; i < 6; i++) {
            const auto p = reinterpret_cast<volatile float*>(g_genres + i * 32 + 0x10);
            if (loin ? p[0] == 50 && p[1] == 60 : p[0] == 390 && p[1] == 400) p[0] = loin ? 390.f : 50.f, p[1] = loin ? 400.f : 60.f;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_genres = nullptr; }
}
inline bool retracer(const BlocTrace& b, const uint8_t* dessin, uint64_t cle, float force = 0) {
    if (g_etat != 1) return false;
    alignas(32) uint8_t o[0x200]{};
    memcpy(o, dessin, DESSIN);
    memcpy(o, &cle, 8);
    if (!gomme(b.couleur, o[0xC])) force = 0;
    const uint32_t couleur = renforcer(b.couleur, force);
    memcpy(o + 0x20, b.p, 12), memcpy(o + 0x30, b.n, 12), memcpy(o + 0x40, &b.largeur, 4), memcpy(o + 0x48, &couleur, 4);
    if (float x; force > 0) memcpy(&x, o + 0xB8, 4), x += (std::max(x, 0.75f) - x) * force, memcpy(o + 0xB8, &x, 4);  // l'opacité de la matière
    memcpy(o + 0x60, b.p, 12), memcpy(o + 0x70, b.n, 12);
    // Elle apparaît en 0,05 s de l'horloge du jeu, qui ne tourne presque pas quand le film est arrêté : tout de suite, plutôt. Et elle ne s'efface pas toute seule.
    constexpr float VITE = 1e-5f, LONGTEMPS = 60000;
    memcpy(o + 0xF4, &VITE, 4);
    if (float duree; memcpy(&duree, o + 0xD8, 4), duree >= 60) memcpy(o + 0xD8, &LONGTEMPS, 4);
    __try {
        g_vraies[TRACE](o, nullptr, nullptr, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, g_etat = 0, false;
    }
}
/// Où effacer : des boules qui couvrent tous les points, sans déborder.
inline std::vector<Boule> couvrir(const std::vector<BlocTrace>& t, float cote = 3) {
    std::map<std::tuple<int, int, int>, char> cases;
    std::vector<Boule> r;
    for (const BlocTrace& b : t) {
        const int x = int(std::floor(b.p[0] / cote)), y = int(std::floor(b.p[1] / cote)), z = int(std::floor(b.p[2] / cote));
        if (cases.try_emplace({x, y, z}, 0).second) r.push_back({{(float(x) + .5f) * cote, (float(y) + .5f) * cote, (float(z) + .5f) * cote}, cote * 0.9f});
    }
    return r.size() > 1500 && cote < 20 ? couvrir(t, cote * 2) : r;
}
}  // namespace pneus
