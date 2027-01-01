// Les effets visuels du jeu : fumées, feux, étincelles, explosions, éclaboussures…
//
// Le jeu en fait vivre 512 à la fois, dans un tableau. Chacun suit une recette (il en connaît plus de 2000, retrouvées par leur nom) et avance en trois
// étapes à chaque image, sur ses fils de travail ; toutes trois reçoivent le temps écoulé en paramètre. ViceCut y met le sien pour les effets qu'il a
// posés : leur fumée vit au temps du film, ralentie, arrêtée ou image par image en exportant, pendant que ceux du monde gardent l'horloge du jeu.
//
// Un effet qui dure (fumée de pneu, feu) est tenu par un registre : le jeu l'y retrouve par sa clé et le touche à chaque image ; celui que plus personne
// ne touche s'éteint de lui-même. Ceux de ViceCut y sont aussi : si le mod s'arrête, ils finissent proprement.
//
//   effet : +0 sa recette, +190 le repère qui le porte (trois axes et une place), +1D0 sa place dedans, +210 où il est dans le monde, +2A8 sa durée,
//   +2C3 son état (0 neuf, 1 en route, 2 n'émet plus, 3 fini), +300 teinte, +30C opacité, +35C taille, +368 jusqu'où on le voit, +388 axes retournés,
//   +38A caché loin de la caméra ou hors champ, +3B0 ses réglages évolutifs (12 octets), +3D8 à +3E8 ses facteurs, +A68 et +A70 qui le porte, +C3C son âge,
//   +C54 la teinte du sol
//   recette : +20 son nom, +48 ses réglages évolutifs, +50 ses boucles (-1 : sans fin), +230 le numéro de son nom
#pragma once
#include "axes.h"
#include "call_watch.h"
#include "tires.h"
#include "hooks.h"
#include "skeleton.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <intrin.h>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace vfx {
constexpr int PLACES = 512;
constexpr size_t PAS = 0x10A0;
constexpr uint32_t PERSONNE = 0x1FFFF, MARQUE = 0x564943, PED = 3, VEHICULE = 2, OBJET = 4;  // « aucune entité » pour le jeu ; les clés de ViceCut (celles de tires.h aussi) portent sa marque
enum Fonctions { OBTENIR, TROUVER, LANCER, COUPER, ETAPE1, ETAPE2, ETAPE3, TOUTES };

using ObtenirFn = uint8_t*(__fastcall*)(const uint32_t* cle, uint32_t effet, bool* neuf, uint8_t uneFois, uint8_t finNette, uint32_t);
using InstFn = void(__fastcall*)(uint8_t*);
using Etape1Fn = uint64_t(__fastcall*)(uint8_t*, float, void*, void*);
using Etape2Fn = uint64_t(__fastcall*)(void*, uint8_t*, void*, void*, float);
using Etape3Fn = uint64_t(__fastcall*)(void*, uint8_t*, void*, void*, void*, float);
inline uint8_t* g_cibles[TOUTES];
inline ObtenirFn g_obtenir;
inline InstFn g_lancer, g_couper, g_arreter;         // ARRETER : il n'émet plus, ses particules finissent
inline Etape1Fn g_etape1;
inline Etape2Fn g_etape2;
inline Etape3Fn g_etape3;
inline const uint32_t* g_pPlaces;                    // le registre des effets sans fin : combien de cases, et où elles sont
inline uint8_t* const* g_pCases;
inline uint8_t* const *g_pCarnet, *const *g_pBase;  // où le jeu range l'adresse du carnet (qui est vivant) et celle du tableau
inline int g_crochets[TOUTES];
inline relais::Reprise g_reprises[TOUTES];
inline int g_etat = -1;  // -1 pas encore cherché, 0 introuvable, 1 prêt
inline const char* g_pourquoi = "pas encore cherché";
inline std::atomic<long> g_fautes{0}, g_refuses{0};

// ---------------------------------------------------------------- les trois étapes, sur les fils du jeu
inline std::atomic<float> g_pas[PLACES];         // le temps que cet effet doit vivre à cette image ; négatif : celui du jeu
inline std::atomic<const uint8_t*> g_tableau{nullptr};
inline float g_instant[PLACES];                  // jusqu'où chacun des nôtres a vécu, au temps du film
struct alignas(64) Compte { std::atomic<int> n{0}; };
inline Compte g_dedans[16];  // un seul compteur, partagé par tous les fils du jeu, les ferait s'attendre
struct Passage {
    std::atomic<int>& n;
    Passage() : n(g_dedans[(GetCurrentThreadId() >> 2) & 15].n) { n.fetch_add(1); }
    ~Passage() { n.fetch_sub(1); }
};
/// La lecture est arrêtée : ceux que le jeu fait lui-même (la flamme d'un tir, la fumée d'un impact) s'arrêtent aussi. Même mille fois plus lent, il les faisait
/// vivre encore : la flamme s'éteignait en deux secondes de pause.
inline std::atomic<bool> g_fige{false};
inline float pasDe(const uint8_t* inst, float dt) {
    const uint64_t i = (uint64_t(inst) - uint64_t(g_tableau.load(std::memory_order_relaxed))) / PAS;
    if (i >= PLACES) return dt;
    const float x = g_pas[i].load(std::memory_order_relaxed);
    return x >= 0 ? x : g_fige.load(std::memory_order_relaxed) ? 0 : dt;
}
// Beaucoup d'effets en font naître d'autres : les étincelles d'un arc, les gerbes d'un feu d'artifice. Le jeu ne relie pas tous ces petits à leur parent, et
// ceux-là restaient figés en l'air, à l'arrêt, une fois leur parent ôté : on retient de qui ils viennent. Une fonction
// reçoit le parent et fait partir le petit ; on ne sait pas combien d'arguments elle prend, d'où le relais qui les garde tous.
inline thread_local const uint8_t* t_parent = nullptr;
struct Lignee { uint32_t moi = 0, racine = 0; };  // MOI : son numéro (le rang, puis la génération) ; RACINE : celui de ViceCut dont il descend
inline Lignee g_lignees[PLACES];
inline std::atomic<uint64_t> g_naissances[PLACES];  // d'un effet qui vient de naître : 1, sa génération (16 bits), le rang de son parent (9), et jusqu'où ce parent avait vécu
inline uint64_t __fastcall etape1(uint8_t* i, float dt, void* c, void* d) { Passage p; return g_etape1(i, pasDe(i, dt), c, d); }
inline uint64_t __fastcall etape2(void* a, uint8_t* i, void* c, void* d, float dt) { Passage p; return g_etape2(a, i, c, d, pasDe(i, dt)); }
inline uint64_t __fastcall etape3(void* a, uint8_t* i, void* c, void* d, void* e, float dt) { Passage p; return g_etape3(a, i, c, d, e, pasDe(i, dt)); }

// Ceux qui jouent la prise ont déjà leurs effets, gardés avec elle : le jeu ne leur en fait pas d'autres.
inline std::atomic<uint32_t> g_joues[1024];  // leurs numéros internes, rangés par leur reste ; 0 : place libre
inline std::atomic<int> g_nJoues{0};
inline size_t caseDe(uint32_t numero) { return (numero * 2654435761u) >> 22; }
inline bool joue(uint32_t numero) {
    for (size_t i = caseDe(numero), n = 0; n < 1024; i = (i + 1) & 1023, n++) {
        const uint32_t x = g_joues[i].load(std::memory_order_relaxed);
        if (x == numero) return true;
        if (!x) return false;
    }
    return false;
}
inline void quiJoue(const uint32_t* numeros, int n) {
    g_nJoues = 0;
    for (auto& x : g_joues) x.store(0, std::memory_order_relaxed);
    n = std::min(n, 700);
    for (int k = 0; k < n; k++) {
        if (!numeros[k] || (numeros[k] & 0x1FFFF) == 0x1FFFF) continue;
        size_t i = caseDe(numeros[k]);
        while (g_joues[i] && g_joues[i] != numeros[k]) i = (i + 1) & 1023;
        g_joues[i] = numeros[k];
    }
    g_nJoues = n;
}
// ---------------------------------------------------------------- lesquels sont ceux de la prise
enum Sorte : uint8_t { Jamais = 1, Porte = 2, Partout = 3, Geste = 4 };  // Porte : seulement sur quelqu'un de la prise ; Geste : fait par une animation, sur quelqu'un ou à côté
inline bool commence(const char* s, const char* d) { return !strncmp(s, d, strlen(d)); }
inline Sorte trier(const char* n) {
    // Les coups de feu sont retirés pour de vrai par la relecture : leurs impacts et le sang en viennent. Ni la flamme, ni la fumée du canon, ni la traînée, ni la
    // douille : le jeu ne les fait que pour un tir venu de la manette ou d'un personnage qui vise, jamais pour celui qu'un script demande.
    for (const char* d : {"weap_bul", "weap_heist", "blood_entry", "blood_exit", "lens_", "focus_mode", "water_sim", "region_", "env_", "int_", "sp_"}) if (commence(n, d)) return Jamais;
    for (const char* d : {"ent_amb_", "ent_wtr_", "wtr_", "wind_"}) if (commence(n, d)) return Porte;
    for (const char* d : {"anm_", "ent_anm_"}) if (commence(n, d)) return Geste;
    return Partout;
}

// Pendant une relecture, tout ce que la prise garde vient d'elle. Le jeu continue pourtant d'en faire : l'épave du vrai monde brûle encore à côté de celle
// du clip, les voitures cachées fument, et les étincelles qu'il relançait après un saut restaient figées en l'air. Ils passent tous par deux
// portes : le registre, pour ceux qui durent, et une fonction que 88 endroits appellent, pour ceux qui ne se jouent qu'une fois ; tous acceptent qu'elle
// ne rende rien. ViceCut prend aussi la seconde pour ses effets brefs (voir toucher).
using JaillirFn = uint8_t*(__fastcall*)(uint32_t effet, bool);
using RangFn = uint32_t*(__fastcall*)(uint32_t* rang, uint32_t effet);
using RecetteFn = uint8_t*(__fastcall*)(uint32_t rang);
inline uint8_t* g_porte;
inline JaillirFn g_jaillir;
inline RangFn g_rang;
inline RecetteFn g_recette;
inline int g_crochetPorte;
inline relais::Reprise g_reprisePorte;
enum : int { Ouverte, SansBrefs, Fermee };  // SANSBREFS : une vieille prise à l'arrêt, dont les voitures font elles-mêmes leurs effets
inline std::atomic<int> g_fermee{Ouverte};
inline std::atomic<long> g_bloques{0}, g_nes{0};
inline std::atomic<uint64_t> g_verdicts[1024];  // le numéro d'un effet, puis 1 : laissé, 2 : la prise les garde, 3 : il vient d'un coup de feu, 4 : d'un geste
inline int juger(uint32_t effet) {
    __try {
        uint32_t rang = 0xFFFFFFFF;
        g_rang(&rang, effet);
        const uint8_t* r = g_recette(rang);
        const char* s = r ? *reinterpret_cast<const char* const*>(r + 0x20) : nullptr;
        const Sorte q = s ? trier(s) : Sorte{};
        return !s ? 0 : q == Partout ? 2 : q == Jamais ? 3 : q == Geste ? 4 : 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}
inline int verdict(uint32_t effet) {
    if (!g_recette) return 0;
    size_t i = (effet * 2654435761u) >> 22;
    for (int n = 0; n < 1024; n++, i = (i + 1) & 1023) {
        const uint64_t x = g_verdicts[i].load(std::memory_order_relaxed);
        if (uint32_t(x) == effet && x) return int(x >> 32);
        if (x) continue;
        const int v = juger(effet);
        if (v) g_verdicts[i].store(uint64_t(v) << 32 | effet, std::memory_order_relaxed);
        return v;
    }
    return 0;
}
inline std::atomic<bool> g_gestes{false};  // la prise relue garde aussi ceux des gestes posés dans le décor
inline bool deLaPrise(uint32_t effet) { const int v = verdict(effet); return v == 2 || (v == 4 && g_gestes.load(std::memory_order_relaxed)); }
/// Les derniers effets que le jeu a demandés pendant une relecture, pour les essais : par où, et si on l'a laissé faire.
inline std::atomic<bool> g_noter{false};
inline std::atomic<uint64_t> g_notes[512];  // l'effet, la porte, laissé ou non
inline std::atomic<int> g_combien[512];
inline void noter(uint32_t effet, uint8_t porte, bool laisse) {
    if (!g_noter.load(std::memory_order_relaxed)) return;
    const uint64_t x = uint64_t(effet) << 32 | uint64_t(porte) << 1 | uint64_t(laisse);
    for (size_t n = 0, i = (effet * 2654435761u) >> 23; n < 512; n++, i = (i + 1) & 511) {
        uint64_t la = 0;
        if (g_notes[i].compare_exchange_strong(la, x) || la == x) return void(g_combien[i]++);
    }
}
// ---------------------------------------------------------------- la couleur
// Le jeu laisse teinter ses fumées, mais ni ses flammes ni la lumière qu'elles jettent sur le sol : dans la recette d'un effet, chaque sorte de particules dit
// combien elle prend de sa teinte. ViceCut ouvre ce qu'il faut pour les effets qu'il teinte, et remet la recette comme elle était en partant : elle sert
// aussi aux effets du monde. D'un feu, seules les flammes, les braises et la lumière changent de couleur ; sa fumée reste une fumée.
struct Reglage { uint8_t* ou; uint32_t avant, apres; };
struct Recette { const uint8_t* r = nullptr; int n = 0; Reglage l[96]; };
inline std::unordered_map<uint32_t, Recette> g_teintees;
/// Le nom que le jeu donne à un comportement : sa sixième fonction ne fait que le rendre, « lea rax, [nom] ; ret ».
inline const char* classe(const uint8_t* q) {
    const uint8_t* f = (*reinterpret_cast<const uint8_t* const* const*>(q))[5];
    int32_t d;
    if (*f == 0xE9) memcpy(&d, f + 1, 4), f += 5 + d;
    if (memcmp(f, "\x48\x8D\x05", 3) || f[7] != 0xC3) return "";
    return memcpy(&d, f + 3, 4), reinterpret_cast<const char*>(f + 7 + d);
}
inline const uint8_t* recetteDe(uint32_t effet) {
    __try {
        uint32_t rang = 0xFFFFFFFF;
        return g_recette ? g_rang(&rang, effet), g_recette(rang) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
inline const uint8_t* recetteDuRang(uint32_t rang) { __try { return g_recette ? g_recette(rang) : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
/// Le nom d'un effet, s'il est chargé.
inline std::string nomDeRecette(const uint8_t* r) {
    char nom[64]{};
    const char* s = nullptr;
    return r && vh::memRead && vh::memRead(r + 0x20, &s, sizeof s) && s && vh::memRead(s, nom, sizeof nom - 1) ? nom : "";
}
inline bool flammeDeCanon(const uint8_t* r) { return nomDeRecette(r).starts_with("weap_muz"); }
inline std::string nomDe(uint32_t effet) { const std::string n = nomDeRecette(recetteDe(effet)); return n.empty() ? "?" : n; }
inline std::string nomDuRang(uint32_t rang) { return nomDeRecette(recetteDuRang(rang)); }
/// Ce qu'il faut changer dans une recette pour teinter les flammes (CHAUD), ou la fumée.
inline int aTeinter(const uint8_t* r, bool chaud, Reglage* l, int max) {
    int n = 0;
    const auto garder = [&](uint8_t* ou, uint32_t v) { uint32_t a; memcpy(&a, ou, 4); if (a != v && n < max) l[n++] = {ou, a, v}; };
    __try {
        const uint8_t* const* evts = *reinterpret_cast<const uint8_t* const* const*>(r + 0x38);
        for (int i = 0, N = *reinterpret_cast<const uint16_t*>(r + 0x40); i < N && i < 64; i++) {
            const uint8_t* regle = *reinterpret_cast<const uint8_t* const*>(evts[i] + 0x58);
            if (!regle) continue;
            uint8_t* const* c = *reinterpret_cast<uint8_t* const* const*>(regle + 0x188);
            const int K = std::min<int>(*reinterpret_cast<const uint16_t*>(regle + 0x190), 40);
            bool eclaire = false;  // une lumière teintée prend la couleur de sa particule, au lieu de la sienne
            for (int k = 0; k < K; k++) eclaire |= !strcmp(classe(c[k]), "ptxu_Light");
            for (int k = 0; k < K; k++) {
                const char* nom = classe(c[k]);
                if (!strcmp(nom, "ptxu_Colour")) {  // +1D7, +1D9 : elle brille d'elle-même, comme une flamme ou une braise
                    const bool brille = eclaire || c[k][0x1D7] || c[k][0x1D9];
                    if (chaud || !brille) garder(c[k] + 0x1BC, chaud && !brille ? 0 : 0x3F800000);
                    if (uint32_t f; chaud && brille) memcpy(&f, c[k] + 0x1D4, 4), garder(c[k] + 0x1D4, f | 0x01000000);  // sans quoi ce qui brille refuse la teinte
                } else if (!strcmp(nom, "ptxu_Light")) {
                    uint32_t f;
                    memcpy(&f, c[k] + 0x264, 4), garder(c[k] + 0x264, chaud ? f | 1 : f);
                } else if (!strcmp(nom, "ptxu_FogVolume")) {
                    uint32_t f;
                    memcpy(&f, c[k] + 0x1D8, 4), garder(c[k] + 0x1D8, chaud ? f & ~0xFF00u : (f & ~0xFF00u) | 0x100);
                }
            }
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}
inline bool ecrire(uint8_t* ou, uint32_t v) {
    __try { return memcpy(ou, &v, 4), true; } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
/// À chaque image, pour un effet teinté : le jeu peut avoir rechargé sa recette entre-temps.
inline void ouvrirTeinte(uint32_t effet, bool chaud, const uint8_t* r = nullptr) {
    if (!r && !(r = recetteDe(effet))) return;
    Recette& x = g_teintees[effet];
    if (x.r == r) return;
    x.r = r, x.n = aTeinter(r, chaud, x.l, int(std::size(x.l)));
    for (int i = 0; i < x.n; i++) ecrire(x.l[i].ou, x.l[i].apres);
}
inline void rendreTeintes() {
    for (auto& [effet, x] : g_teintees) {
        if (!x.r || recetteDe(effet) != x.r) continue;  // rechargée : elle est déjà comme avant
        for (int i = 0; i < x.n; i++) if (uint32_t a = 0; memcpy(&a, x.l[i].ou, 4), a == x.l[i].apres) ecrire(x.l[i].ou, x.l[i].avant);
    }
    g_teintees.clear();
}

/// La couleur que ViceCut donne à celui qui est à cette place : ses petits la prennent aussi.
struct Teint { float v[4]{1, 1, 1, 1}; bool chaud = false, la = false; };
inline Teint g_teints[PLACES];
inline void colorer(const uint8_t* e, const float* v, bool chaud) {
    const uint64_t i = (uint64_t(e) - uint64_t(g_tableau.load(std::memory_order_relaxed))) / PAS;
    if (!e || i >= PLACES) return;
    memcpy(g_teints[i].v, v, 16), g_teints[i].chaud = chaud, g_teints[i].la = v[0] != 1 || v[1] != 1 || v[2] != 1 || v[3] != 1;
}

/// Un vieux coup, rejoué après un saut dans le clip, ne projette rien : ses éclats sont par terre depuis longtemps. Le jeu les fait une image plus tard,
/// d'où un compte d'images et non un simple « pendant l'appel ».
inline std::atomic<int> g_sansEclats{0};
constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += uint8_t(*s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
inline bool taire(uint32_t effet) {
    if (g_sansEclats.load(std::memory_order_relaxed) <= 0) return false;
    static constexpr uint32_t verres[]{joaat("weap_bul_entry_glass"), joaat("weap_bul_entry_glass_mg"), joaat("weap_bul_entry_glass_sg"), joaat("weap_bul_entry_glass_tempered"),
        joaat("weap_bul_entry_glass_tempered_sg"), joaat("glass_side_window"), joaat("glass_windscreen"), joaat("glass_smash"), joaat("glass_shards"), joaat("glass_breakable_veh"),
        joaat("glass_breakable_tempered_veh"), joaat("glass_breakable_tempered"), joaat("anm_glass_shatter"), joaat("weap_mel_glass"), joaat("mtl_exp_glass")};
    return std::find(std::begin(verres), std::end(verres), effet) != std::end(verres);
}
inline uint8_t* __fastcall jaillir(uint32_t effet, bool b) {
    Passage p;
    if (taire(effet)) return nullptr;
    const bool non = g_fermee.load(std::memory_order_relaxed) != Ouverte && deLaPrise(effet);
    noter(effet, 1, !non);
    if (non) return g_bloques.fetch_add(1, std::memory_order_relaxed), nullptr;
    return g_jaillir(effet, b);
}
constexpr size_t ENGENDRER = 0x400;  // la longueur de cette fonction, à peu près : c'est d'elle que le petit doit partir
inline uint8_t* g_engendrer;
inline guet::Relais* g_relais;
inline InstFn g_partir;
inline int g_crochetPartir;
inline relais::Reprise g_reprisePartir;
inline void __fastcall engendrer(const guet::Contexte* c, int) { t_parent = reinterpret_cast<const uint8_t*>(c->r9); }
inline void __fastcall partir(uint8_t* e) {
    Passage p;
    if (const uint8_t* parent = std::exchange(t_parent, nullptr); parent && uint64_t(_ReturnAddress()) - uint64_t(g_engendrer) < ENGENDRER) {
        const uint64_t base = uint64_t(g_tableau.load(std::memory_order_relaxed)), i = (uint64_t(e) - base) / PAS, q = (uint64_t(parent) - base) / PAS;
        if (base && i < PLACES && q < PLACES && g_pas[q].load(std::memory_order_relaxed) >= 0) {
            uint32_t te;
            uint16_t generation, sienne;
            memcpy(&te, &g_instant[q], 4), memcpy(&generation, *g_pCarnet + i * 2, 2), memcpy(&sienne, *g_pCarnet + q * 2, 2);
            const uint32_t pere = uint32_t(q) | uint32_t(sienne) << 16;
            const uint32_t racine = g_lignees[q].moi == pere ? g_lignees[q].racine : pere;
            g_lignees[i] = {uint32_t(i) | uint32_t(generation) << 16, racine};
            // Au temps de ViceCut dès sa naissance : il peut en engendrer d'autres avant même que l'on fasse le compte.
            g_instant[i] = g_instant[q], g_pas[i].store(0, std::memory_order_relaxed);
            g_naissances[i].store(1ull << 63 | uint64_t(generation) << 41 | q << 32 | te, std::memory_order_relaxed), g_nes++;
        }
    }
    g_partir(e);
}
inline uint8_t* g_dernier;  // celui que le registre vient de rendre à ViceCut (dans l'image du jeu seulement)
inline uint8_t* __fastcall obtenir(const uint32_t* cle, uint32_t effet, bool* neuf, uint8_t uneFois, uint8_t finNette, uint32_t z) {
    Passage p;
    if (cle && cle[1] >> 8 == MARQUE) return g_dernier = g_obtenir(cle, effet, neuf, uneFois, finNette, z);
    if (taire(effet)) return neuf ? *neuf = false : false, nullptr;
    // Les coups de feu sont vraiment tirés : ce que la balle fait jaillir d'une voiture ou d'un passant du clip reste au jeu, la prise ne l'a pas.
    const bool non = (g_nJoues.load(std::memory_order_relaxed) && cle && joue(cle[0]) && verdict(effet) != 3) || (g_fermee.load(std::memory_order_relaxed) == Fermee && deLaPrise(effet));
    noter(effet, 2, !non);
    if (non) {
        g_refuses.fetch_add(1, std::memory_order_relaxed);
        if (neuf) *neuf = false;
        return nullptr;
    }
    return g_obtenir(cle, effet, neuf, uneFois, finNette, z);
}

// ---------------------------------------------------------------- trouver tout ça
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind || !vh::memRead) return g_pourquoi = "ViceHook ne sait pas chercher", false;
    // Neuf octets inconnus de suite : « mov rax, gs:[58h] », que le jeu ne remet en place qu'au premier passage.
    static const char* motifs[TOUTES]{
        "41 57 41 56 41 54 56 57 55 53 48 83 EC 60 48 89 CF 48 8B 0D ? ? ? ? 48 8B 05 ? ? ? ? 44 89 CB 4C 89 C6 89 D5 FF 90 18 02 00 00 84 C0 74 69 44 8B A4 24 C8 00 00 00 "
        "44 8A BC 24 C0 00 00 00 48 8D 0D ? ? ? ? 89 EA E8 ? ? ? ? 48 85 C0 74 08 8B 40 04 85 C0 0F 45 E8",
        "56 48 83 EC 30 66 C7 44 24 2E 00 00 66 C7 44 24 2C 00 00 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 04 C2 80 B8 08 00 00 00 00 0F 84 91 00 00 00 ? ? ? ? ? ? ? ? ? "
        "48 8D 54 24 2E 4C 8D 44 24 2C 48 8B 00 8B B0 D8 12 00 00 E8 ? ? ? ? 0F B7 4C 24 2C 66 85 C9 74 5E 48 8B 15 ? ? ? ? 0F B7 44 24 2E 66 39 0C 42 75 4C",
        "56 57 48 83 EC 48 B2 01 48 89 CE E8 ? ? ? ? 48 8B 05 ? ? ? ? 48 0B 05 ? ? ? ? 74 1A C5 FC 10 05 ? ? ? ? 48 8D 4C 24 20 48 89 F2 C5 FC 11 01 C5 F8 77 FF 51 18 31 FF 48 89 F1 89 BE A4 02 00 00",
        "56 57 53 48 83 EC 20 8A 81 C3 02 00 00 48 89 CE 84 C0 74 58 3C 01 74 4A 48 8B 06 66 83 78 40 00 74 2A 48 8D 7E 08 31 DB 48 8B 40 38 48 89 FA 48 8B 0C D8 48 8B 01 FF 50 18",
        "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC E8 01 00 00 C5 78 29 8C 24 D0 01 00 00 C5 78 29 84 24 C0 01 00 00 C5 F8 29 BC 24 B0 01 00 00 C5 F8 29 B4 24 A0 01 00 00 "
        "C5 F8 28 F1 C5 FA 10 89 C4 02 00 00",
        "56 57 48 83 EC 38 C5 F8 29 74 24 20 C5 FA 10 74 24 70 41 8B 08 4C 89 CE 48 89 D7 E8 ? ? ? ? 48 85 C0 74 28 48 83 B8 88 00 00 00 00 74 1E C5 F8 28 DE C5 F8 28 74 24 20 "
        "48 89 C1 48 89 FA 49 89 F0 48 83 C4 38 5F 5E E9",
        "56 57 48 83 EC 38 C5 F8 29 74 24 20 C5 FA 10 74 24 78 41 8B 08 48 8B 7C 24 70 48 89 D6 E8 ? ? ? ? 48 85 C0 74 28 48 83 B8 88 00 00 00 00 74 1E C5 F8 28 DE C5 F8 28 74 24 20 "
        "48 89 C1 48 89 F2 49 89 F8 48 83 C4 38 5F 5E E9"};
    static const char* noms[TOUTES]{"le registre", "le tableau", "le départ", "la fin", "l'étape 1", "l'étape 2", "l'étape 3"};
    for (int i = 0; i < TOUTES; i++) {
        int n = 0;
        g_cibles[i] = static_cast<uint8_t*>(relais::chercher(motifs[i], &n));
        if (!g_cibles[i] || n != 1) return g_pourquoi = noms[i], false;
    }
    // « mov rdx, [carnet] » et, à la fin, « imul rax, rax, 10A0h ; add rax, [tableau] ».
    uint8_t* t = g_cibles[TROUVER];
    uint8_t c[0xC8];
    int32_t d;
    if (!vh::memRead(t, c, sizeof c)) return g_pourquoi = "le tableau est illisible", false;
    for (size_t i = 0; i + 14 < sizeof c; i++) {
        if (!memcmp(c + i, "\x48\x8B\x15", 3) && !g_pCarnet) memcpy(&d, c + i + 3, 4), g_pCarnet = reinterpret_cast<uint8_t* const*>(t + i + 7 + d);
        if (!memcmp(c + i, "\x48\x69\xC0\xA0\x10\x00\x00\x48\x03\x05", 10)) memcpy(&d, c + i + 10, 4), g_pBase = reinterpret_cast<uint8_t* const*>(t + i + 14 + d);
    }
    if (!g_pCarnet || !g_pBase) return g_pourquoi = "le tableau est rangé autrement", false;
    {   // « mov ebp, [places] » puis « mov rdx, [cases] » : à qui est chaque effet sans fin
        int n = 0;
        uint8_t* m = static_cast<uint8_t*>(relais::chercher("48 8B 15 ? ? ? ? 48 89 C1 FF CD 4C 8D 44 24 30 31 C0 21 E9 48 C7 44 24 28 FF FF 01 00", &n));
        uint8_t o[0x60];
        if (!m || n != 1 || !vh::memRead(m - sizeof o, o, sizeof o)) return g_pourquoi = "le registre est illisible", false;
        for (size_t i = 0; i + 8 < sizeof o; i++)
            if (!memcmp(o + i, "\x8B\x2D", 2) && !memcmp(o + i + 6, "\x85\xED", 2)) memcpy(&d, o + i + 2, 4), g_pPlaces = reinterpret_cast<const uint32_t*>(m - sizeof o + i + 6 + d);
        if (!vh::memRead(m + 3, &d, 4) || !g_pPlaces) return g_pourquoi = "le registre est rangé autrement", false;
        g_pCases = reinterpret_cast<uint8_t* const*>(m + 7 + d);
    }
    g_obtenir = reinterpret_cast<ObtenirFn>(g_cibles[OBTENIR]);
    g_lancer = reinterpret_cast<InstFn>(g_cibles[LANCER]), g_couper = reinterpret_cast<InstFn>(g_cibles[COUPER]);
    if (uint8_t f[8]; vh::memRead(g_cibles[COUPER] + 0x62, f, sizeof f) && !memcmp(f, "\x48\x89\xF1\xE8", 4))
        memcpy(&d, f + 4, 4), g_arreter = reinterpret_cast<InstFn>(g_cibles[COUPER] + 0x6A + d);
    g_etape1 = reinterpret_cast<Etape1Fn>(g_cibles[ETAPE1]), g_etape2 = reinterpret_cast<Etape2Fn>(g_cibles[ETAPE2]), g_etape3 = reinterpret_cast<Etape3Fn>(g_cibles[ETAPE3]);
    for (auto& x : g_pas) x = -1;
    g_etat = 1, g_pourquoi = "prêt";
    return true;
}
inline bool g_horloge = false;  // les trois étapes passent par ici : les effets de ViceCut vivent au temps du film
// Les étapes 2 et 3 sont dans la table de fonctions des recettes : on y met les nôtres. (Leur code commence par des instructions que MinHook ne sait pas lire.)
constexpr size_t CASE2 = 0x28, CASE3 = 0x38;
inline uint8_t* g_table;
/// La table, d'après n'importe quel effet en vie ; nulle s'il n'y en a pas encore, ou si elle ne porte pas les fonctions attendues.
inline uint8_t* chercherTable() {
    __try {
        uint8_t *carnet = *g_pCarnet, *base = *g_pBase;
        if (!carnet || !base) return nullptr;
        for (int i = 0; i < PLACES; i++) {
            uint64_t a, b;
            memcpy(&a, carnet + 0x440 + (size_t(i) >> 6) * 8, 8), memcpy(&b, carnet + 0x480 + (size_t(i) >> 6) * 8, 8);
            if (!((a & ~b) >> (i & 63) & 1)) continue;
            const uint8_t* recette = *reinterpret_cast<uint8_t* const*>(base + size_t(i) * PAS);
            if (!recette || !*reinterpret_cast<const uint16_t*>(recette + 0x40)) continue;
            uint8_t* t = **reinterpret_cast<uint8_t** const*>(recette + 0x38) ? *reinterpret_cast<uint8_t**>(**reinterpret_cast<uint8_t** const*>(recette + 0x38)) : nullptr;
            void *f2 = t ? *reinterpret_cast<void**>(t + CASE2) : nullptr, *f3 = t ? *reinterpret_cast<void**>(t + CASE3) : nullptr;
            if ((f2 == g_cibles[ETAPE2] || memoire::ancienneCopie(f2)) && (f3 == g_cibles[ETAPE3] || memoire::ancienneCopie(f3))) return t;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
    return nullptr;
}
/// Fil du script, jusqu'à ce que tout soit en place.
inline bool accrocher(HMODULE m) {
    if (g_horloge) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    const struct { int quoi; void* detour; void** vraie; } l[]{{OBTENIR, reinterpret_cast<void*>(&obtenir), reinterpret_cast<void**>(&g_obtenir)},
                                                              {ETAPE1, reinterpret_cast<void*>(&etape1), reinterpret_cast<void**>(&g_etape1)}};
    bool tous = true;
    for (const auto& x : l) {
        int& k = g_crochets[x.quoi];
        if (k > 0) continue;
        void* avant = *x.vraie;
        k = vh::hookInstall(m, g_cibles[x.quoi], x.detour, x.vraie, nullptr, 0);
        if (k <= 0 && relais::reprendre(g_cibles[x.quoi], x.detour, x.vraie, g_reprises[x.quoi])) k = squelette::REPRIS;
        if (k <= 0) tous = false, *x.vraie = avant, g_pourquoi = "un détour refusé";
    }
    if (!tous) return false;
    if (!g_table) {
        uint8_t* t = chercherTable();
        if (!t) return g_pourquoi = "aucun effet en vie pour l'instant", false;
        void **c2 = reinterpret_cast<void**>(t + CASE2), **c3 = reinterpret_cast<void**>(t + CASE3);
        if (!memoire::ecrire(c2, reinterpret_cast<void*>(&etape2), *c2)) return g_pourquoi = "la table des étapes est protégée", false;
        if (!memoire::ecrire(c3, reinterpret_cast<void*>(&etape3), *c3)) return memoire::ecrire(c2, g_cibles[ETAPE2], *c2), g_pourquoi = "la table des étapes est protégée", false;
        g_table = t;
    }
    if (!g_porte) {
        int n = 0;
        uint8_t* q = static_cast<uint8_t*>(relais::chercher("56 57 53 48 83 EC 30 89 CF 48 8B 0D ? ? ? ? 48 8B 05 ? ? ? ? 89 D6 FF 90 10 02 00 00 84 C0 74 4D 48 8D 0D ? ? ? ? 89 FA E8 ? ? ? ? "
                                                            "48 85 C0 74 08 8B 40 04 85 C0 0F 45 F8 48 8D 5C 24 2C 89 FA 48 89 D9 E8 ? ? ? ? 8B 0B E8 ? ? ? ? 48 85 C0 74 17 83 78 50 FF", &n));
        uint8_t c[0x54];
        if (q && n == 1 && vh::memRead(q, c, sizeof c)) {
            int32_t a, b;
            memcpy(&a, c + 0x49, 4), memcpy(&b, c + 0x50, 4);
            g_porte = q, g_rang = reinterpret_cast<RangFn>(q + 0x4D + a), g_recette = reinterpret_cast<RecetteFn>(q + 0x54 + b);
            g_jaillir = reinterpret_cast<JaillirFn>(q);
            g_crochetPorte = vh::hookInstall(m, q, reinterpret_cast<void*>(&jaillir), reinterpret_cast<void**>(&g_jaillir), nullptr, 0);
            if (g_crochetPorte <= 0 && relais::reprendre(q, reinterpret_cast<void*>(&jaillir), reinterpret_cast<void**>(&g_jaillir), g_reprisePorte)) g_crochetPorte = squelette::REPRIS;
        }
    }
    if (!g_engendrer) {
        int n = 0;
        uint8_t* q = static_cast<uint8_t*>(relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC D8 00 00 00 C5 F8 29 BC 24 C0 00 00 00 C5 F8 29 B4 24 B0 00 00 00 48 89 CF 48 8B 49 50 48 85 C9 0F 84 ? ? 00 00 "
                                                            "44 8A AC 24 48 01 00 00 4C 8B A4 24 40 01 00 00", &n));
        if (q && n == 1) {
            g_engendrer = q, g_partir = g_lancer;
            g_crochetPartir = vh::hookInstall(m, g_cibles[LANCER], reinterpret_cast<void*>(&partir), reinterpret_cast<void**>(&g_partir), nullptr, 0);
            if (g_crochetPartir <= 0 && relais::reprendre(g_cibles[LANCER], reinterpret_cast<void*>(&partir), reinterpret_cast<void**>(&g_partir), g_reprisePartir)) g_crochetPartir = squelette::REPRIS;
            if (g_crochetPartir > 0) g_relais = static_cast<guet::Relais*>(VirtualAlloc(nullptr, sizeof(guet::Relais), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));  // jamais rendu : un fil peut y être
            if (g_relais && guet::ecrire(*g_relais, &engendrer, 0)) g_relais->crochet = vh::hookInstall(m, q, g_relais->code, &g_relais->vraie, nullptr, 0);
        }
    }
    g_pourquoi = "prêt";
    return g_horloge = true;
}
inline bool decrocher() {
    g_nJoues = 0, g_horloge = false, g_fermee = Ouverte, g_gestes = false;
    if (g_crochetPorte > 0 && !relais::rendre(g_reprisePorte)) vh::hookRemove(g_crochetPorte);
    g_crochetPorte = 0, g_porte = nullptr;
    if (g_relais && g_relais->crochet > 0) vh::hookRemove(g_relais->crochet);
    if (g_crochetPartir > 0 && !relais::rendre(g_reprisePartir)) vh::hookRemove(g_crochetPartir);
    g_crochetPartir = 0, g_relais = nullptr, g_engendrer = nullptr;
    for (auto& x : g_pas) x = -1;
    if (g_table) {
        memoire::ecrire(reinterpret_cast<void**>(g_table + CASE2), g_cibles[ETAPE2], reinterpret_cast<void*>(&etape2));
        memoire::ecrire(reinterpret_cast<void**>(g_table + CASE3), g_cibles[ETAPE3], reinterpret_cast<void*>(&etape3));
        g_table = nullptr;
    }
    for (int i = 0; i < TOUTES; i++) {
        if (g_crochets[i] > 0 && !relais::rendre(g_reprises[i])) vh::hookRemove(g_crochets[i]);
        g_crochets[i] = 0;
    }
    auto dedans = [] { int n = 0; for (auto& c : g_dedans) n += c.n; return n; };
    for (int i = 0; i < 100 && dedans(); i++) Sleep(2);
    Sleep(20);
    return !dedans();
}

// ---------------------------------------------------------------- lire le tableau (dans l'image du jeu : les fils des effets ont fini)
template <class T>
T& en(uint8_t* i, size_t o) { return *reinterpret_cast<T*>(i + o); }
template <class T>
const T& en(const uint8_t* i, size_t o) { return *reinterpret_cast<const T*>(i + o); }
struct Tableau {
    uint8_t *carnet = nullptr, *base = nullptr;
    bool lire() {
        if (g_etat != 1) return false;
        carnet = *g_pCarnet, base = *g_pBase;
        g_tableau = base;
        return carnet && base;
    }
    uint64_t vivants(int k) const { return en<uint64_t>(carnet, 0x440 + size_t(k) * 8) & ~en<uint64_t>(carnet, 0x480 + size_t(k) * 8); }
    bool vivant(int i) const { return vivants(i >> 6) >> (i & 63) & 1; }
    uint16_t generation(int i) const { return en<uint16_t>(carnet, size_t(i) * 2); }
    uint8_t* effet(int i) const { return base + size_t(i) * PAS; }
    int rang(const uint8_t* e) const { return e >= base && e < base + PLACES * PAS ? int(size_t(e - base) / PAS) : -1; }
    /// À qui est chaque effet sans fin, d'après la clé sous laquelle le jeu le tient : le numéro interne d'une entité, PERSONNE sinon. L'échappement d'une
    /// voiture ne lui est pas accroché : elle le replace elle-même à chaque image.
    bool aQui(uint32_t (&n)[PLACES]) const {
        for (uint32_t& x : n) x = PERSONNE;
        __try {
            const uint8_t* cases = *g_pCases;
            const uint32_t combien = *g_pPlaces;
            if (!cases || !combien || combien > 65536) return false;
            for (uint32_t i = 0; i < combien; i++) {
                const uint8_t* c = cases + size_t(i) * 0x20;
                const uint8_t* q = en<const uint8_t*>(c, 0x18);
                if (!q || en<uint64_t>(c, 0) == PERSONNE) continue;  // vide, ou à personne
                const uint32_t h = en<uint32_t>(q, 0x18), k = h & 0xFFFF;
                if (k < PLACES && generation(int(k)) == h >> 16) n[k] = en<uint32_t>(c, 0);
            }
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
};
inline int etat(const uint8_t* e) { return e[0x2C3]; }

/// Le numéro d'un nom, comme le jeu les range.
constexpr uint32_t numeroDe(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) h += uint8_t(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

// ---------------------------------------------------------------- les faire vivre
struct Repere {  // trois axes (droite, avant, haut) et une place, comme le jeu les range
    alignas(32) float m[16]{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
};
inline Repere repere(const Vec& p, const Vec& r) {
    const lecture::Axes a = lecture::axes(r);
    Repere x;
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) x.m[i * 4 + k] = a.m[k][i];
    x.m[12] = p.x, x.m[13] = p.y, x.m[14] = p.z;
    return x;
}
/// Tout ce que ViceCut règle sur un effet, à un instant.
struct Reglages {
    Repere ou, dedans;
    float teinte[4]{1, 1, 1, 1};  // rouge, vert, bleu, opacité
    float taille = 1, loin = 1;
    uint8_t evo[12]{};
    uint8_t axes = 0;
    float facteurs[4]{1, 1, 1, 1};  // durée, zoom… ; pris en compte selon `lesquels`
    uint8_t lesquels = 0;
    uint16_t sol = 0;
    bool solDit = false;
};
/// Un effet de ViceCut dans le jeu.
struct Pose {
    uint8_t* e = nullptr;
    int rang = -1;
    uint16_t generation = 0;
    bool la(const Tableau& t) const { return e && t.vivant(rang) && t.generation(rang) == generation && etat(e) != 3; }
};
inline void regler(uint8_t* e, const Reglages& r) {
    memcpy(e + 0x190, r.ou.m, 64), memcpy(e + 0x1D0, r.dedans.m, 64);
    memcpy(e + 0x300, r.teinte, 16);
    en<float>(e, 0x35C) = r.taille, en<float>(e, 0x368) = r.loin;
    memcpy(e + 0x3B0, r.evo, 12);
    e[0x388] = r.axes, e[0x38A] = 0;  // jamais caché : ni loin de la caméra, ni hors champ
    if (r.lesquels) memcpy(e + 0x3D8, r.facteurs, 16), e[0x3E8] = r.lesquels;
    if (r.solDit) en<uint16_t>(e, 0xC54) = r.sol;
}
/// Touche l'effet de clé (A, B), le fait naître s'il n'y est pas encore, et le règle ; nul si le jeu n'en veut pas (plus de place, effet inconnu).
/// Le registre des clés n'a que 256 cases, pour 512 effets : plein, il refusait des flammes de tir. Un effet bref n'en prend donc pas, comme ceux du jeu,
/// si l'on dit celui que l'on tient déjà (DEJA, vide avant sa naissance).
inline uint8_t* toucher(uint32_t genre, uint64_t a, uint64_t b, uint32_t effet, bool uneFois, const Reglages& r, bool& neuf, const Pose* deja = nullptr) {
    if (g_etat != 1) return nullptr;
    __try {
        alignas(16) uint32_t cle[6]{PERSONNE, MARQUE << 8 | (genre & 0xFF)};
        memcpy(cle + 2, &a, 8), memcpy(cle + 4, &b, 8);
        neuf = false;
        uint8_t* e = uneFois && deja && deja->e && !(deja->e[0x3BC] & 0x40) ? deja->e : nullptr;  // 40h : le registre le tient, il veut être touché
        if (uneFois && deja && !deja->e && g_porte && g_jaillir) neuf = (e = g_jaillir(effet, false)) != nullptr;
        if (!e) e = g_obtenir(cle, effet, &neuf, uneFois, 0, 0);
        if (!e) return nullptr;
        regler(e, r);
        if (neuf) en<uint32_t>(e, 0x3BC) |= 0x4008000, g_lancer(e);
        return e;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, g_etat = 0, nullptr;
    }
}
/// Le registre arrête celui que l'on ne touche plus ; un effet bref né sans lui, c'est à ViceCut de l'arrêter.
inline void arreter(uint8_t* e) {
    if (!e || !g_arreter) return;
    __try { if (etat(e) == 1 && !(e[0x3BC] & 0x40)) g_arreter(e); } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_etat = 0; }
}
inline void couper(uint8_t* e) {
    __try { g_couper(e); } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_etat = 0; }
}

/// Ferme la porte, et finit ceux du vrai monde que la prise n'a pas : le jeu refera les siens à la réouverture. Dans l'image du jeu.
inline void fermer(const Tableau& t, int comment) {
    if (g_fermee == comment) return;
    g_fermee = comment;
    if (comment != Fermee) return;
    __try {
        for (int i = 0; i < PLACES; i++) {
            if (!t.vivant(i) || g_pas[i] >= 0) continue;
            uint8_t* e = t.effet(i);
            const uint32_t parent = en<uint32_t>(e, 0x3C8) ? en<uint32_t>(e, 0x3C4) & 0xFFFF : PLACES;
            const uint8_t* recette = en<const uint8_t*>(e, 0);
            if ((parent < PLACES && g_pas[parent] >= 0) || !recette || etat(e) < 1 || etat(e) > 2) continue;
            if (deLaPrise(en<uint32_t>(recette, 0x230))) g_couper(e);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}

// ---------------------------------------------------------------- un repère en peu de place
#pragma pack(push, 1)
struct RepereCourt { float p[3]{}; int16_t a[9]{}; };  // la place, puis les trois axes sur 32767
#pragma pack(pop)
inline int16_t court(float x) { return int16_t(std::lround(std::clamp(x, -1.f, 1.f) * 32767)); }
/// Un repère vu depuis un autre (ou depuis le monde).
inline RepereCourt dans(const float* m, const Repere* porteur) {
    RepereCourt c;
    if (!porteur) {
        memcpy(c.p, m + 12, 12);
        for (int i = 0; i < 9; i++) c.a[i] = court(m[i / 3 * 4 + i % 3]);
        return c;
    }
    const float* e = porteur->m;
    const float d[3]{m[12] - e[12], m[13] - e[13], m[14] - e[14]};
    for (int k = 0; k < 3; k++) c.p[k] = d[0] * e[k * 4] + d[1] * e[k * 4 + 1] + d[2] * e[k * 4 + 2];
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) c.a[i * 3 + k] = court(m[i * 4] * e[k * 4] + m[i * 4 + 1] * e[k * 4 + 1] + m[i * 4 + 2] * e[k * 4 + 2]);
    return c;
}
/// Et l'inverse : où il est, le porteur étant là.
inline Repere hors(const RepereCourt& c, const Repere* porteur) {
    Repere r;
    float l[4][3];
    for (int i = 0; i < 9; i++) l[i / 3][i % 3] = float(c.a[i]) / 32767;
    memcpy(l[3], c.p, 12);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) r.m[i * 4 + k] = porteur ? l[i][0] * porteur->m[k] + l[i][1] * porteur->m[4 + k] + l[i][2] * porteur->m[8 + k] + (i == 3 ? porteur->m[12 + k] : 0) : l[i][k];
    return r;
}
inline RepereCourt meler(const RepereCourt& x, const RepereCourt& y, float k) {
    RepereCourt c;
    for (int i = 0; i < 3; i++) c.p[i] = x.p[i] + (y.p[i] - x.p[i]) * k;
    for (int i = 0; i < 3; i++) {
        float v[3], n = 0;
        for (int j = 0; j < 3; j++) v[j] = float(x.a[i * 3 + j]) + (float(y.a[i * 3 + j]) - float(x.a[i * 3 + j])) * k, n += v[j] * v[j];
        n = std::sqrt(n);
        for (int j = 0; j < 3; j++) c.a[i * 3 + j] = n > 16000 ? int16_t(std::lround(v[j] / n * 32767)) : (k < 0.5f ? x : y).a[i * 3 + j];
    }
    return c;
}
inline bool pareils(const RepereCourt& x, const RepereCourt& y) {
    for (int i = 0; i < 3; i++) if (std::fabs(x.p[i] - y.p[i]) > 0.002f) return false;
    for (int i = 0; i < 9; i++) if (std::abs(x.a[i] - y.a[i]) > 60) return false;
    return true;
}

// ---------------------------------------------------------------- à l'enregistrement
//
// À chaque image, le tableau est parcouru : ce qui vient de naître, ce qui a changé, ce qui a cessé. Un effet porté par quelqu'un de la prise est noté
// dans son repère à lui : la relecture le remet sur celui qui joue. Ceux du décor (vagues, cheminées, feuilles) vivent aussi pendant la relecture.
#pragma pack(push, 1)
struct BlocEffet {
    uint32_t n, effet, porteur;       // porteur : le numéro de prise de celui qui le porte, 0 : personne
    uint8_t quoi, axes;               // quoi : 1 sans fin, 2 déjà là quand la prise a commencé, 4 une flamme de canon
    float age, taille, loin, facteurs[4];
    uint8_t lesquels;
    uint16_t sol;
    uint8_t evo[12];
    float teinte[4];
    RepereCourt ou, dedans;
};
struct BlocFinEffet { uint32_t n; uint8_t net; };  // net : ses particules s'en vont avec lui
#pragma pack(pop)
/// Pour les essais aussi : ce qui vient d'entrer au tableau, par où que ce soit. Porte 3 ; laissé : 1 le jeu, 0 ViceCut.
inline void noterTableau() {
    static uint16_t vues[PLACES];
    if (!g_noter) return;
    Tableau t;
    if (!t.lire()) return;
    for (int i = 0; i < PLACES; i++) {
        if (!t.vivant(i)) { vues[i] = 0; continue; }
        const uint16_t g = uint16_t(t.generation(i) | 1u << 15);
        if (std::exchange(vues[i], g) == g) continue;
        if (const uint8_t* r = en<const uint8_t*>(t.effet(i), 0)) noter(en<uint32_t>(r, 0x230), 3, g_pas[i] < 0);
    }
}
/// Un changement : le numéro, ce qui a changé, puis dans cet ordre ce qui l'a été.
enum Change : uint8_t { Ou = 1, Dedans = 2, Evo_ = 4, Teinte = 8, Taille = 16, Sol = 32 };

inline std::atomic<bool> g_anciens{false};  // au labo : enregistrer comme avant la 1.33, les effets des roues seulement
struct Ecoute {
    struct Garde {
        uint16_t generation = 0;
        uint8_t suivi = 0;        // 0 : place vide, 1 : gardé, 2 : pas gardé, 3 : gardé et fini, 4 : à quelqu'un que la prise ne suit pas, ou pas encore
        uint32_t n = 0, depuis = 0;
        uint64_t porteur = 0;     // la clé de son porteur, 0 : personne
        RepereCourt ou, dedans;
        float teinte[4], taille = 1;
        uint8_t evo[12];
        uint16_t sol = 0;
    };
    Garde g[PLACES];
    uint32_t proprietaires[PLACES];
    std::unordered_map<uint32_t, Sorte> sortes;
    uint32_t suivant = 1, tic = 0;
    long gardes = 0, laisses = 0;

    static Reglages lire(const uint8_t* e) {
        Reglages r;
        memcpy(r.ou.m, e + 0x190, 64), memcpy(r.dedans.m, e + 0x1D0, 64), memcpy(r.teinte, e + 0x300, 16);
        r.taille = en<float>(e, 0x35C), r.loin = en<float>(e, 0x368);
        memcpy(r.evo, e + 0x3B0, 12);
        for (size_t o : {size_t(0x380), size_t(0x381), size_t(0x382), size_t(0x386)}) if (const int8_t i = int8_t(e[o]); i >= 0 && i < 12) r.evo[i] = 0;  // ceux que le jeu règle tout seul
        r.axes = e[0x388] & 7, r.lesquels = e[0x3E8];
        memcpy(r.facteurs, e + 0x3D8, 16);
        r.sol = en<uint16_t>(e, 0xC54);
        return r;
    }
    Sorte sorte(const uint8_t* recette) {
        const uint32_t h = en<uint32_t>(recette, 0x230);
        if (const auto it = sortes.find(h); it != sortes.end()) return it->second;
        char nom[64]{};
        const char* s = en<const char*>(recette, 0x20);
        if (!s || !vh::memRead(s, nom, sizeof nom - 1)) nom[0] = 0;
        return sortes[h] = trier(nom);
    }
    /// BLOC(type 0 naissance, 1 changement, 2 fin, octets, taille) ; QUI(numéro interne, clé) : le numéro de prise de cette entité, 0 si elle n'en est pas ;
    /// OU(clé, repère) : où elle est à cette image.
    template <class Bloc, class Qui, class Place>
    void image(Bloc&& bloc, Qui&& qui, Place&& ou) {
        Tableau t;
        if (!t.lire()) return;
        const bool debut = tic++ == 0;
        t.aQui(proprietaires);
        for (int i = 0; i < PLACES; i++) {
            Garde& x = g[i];
            const bool la = t.vivant(i);
            if (!la && !x.suivi) continue;
            uint8_t* e = t.effet(i);
            const int ea = la ? etat(e) : 3;
            if (x.suivi && (!la || t.generation(i) != x.generation || ea == 3)) {
                if (x.suivi == 1) finir(bloc, x, true);
                x.suivi = 0;
            }
            if (!la || ea == 3 || !ea) continue;
            if (x.suivi == 3 && ea == 1) x.suivi = 0;  // relancé par le jeu : c'en est un autre
            if (x.suivi == 4 && (tic + uint32_t(i)) % 16 == 0) x.suivi = 0;
            if (!x.suivi) naitre(bloc, qui, ou, x, i, e, t.generation(i), debut);
            else if (x.suivi == 1) ea == 2 ? finir(bloc, x, false) : changer(bloc, ou, x, e);
        }
    }
    template <class Bloc>
    void finir(Bloc&& bloc, Garde& x, bool net) {
        const BlocFinEffet f{x.n, uint8_t(net)};
        bloc(2, &f, sizeof f), x.suivi = 3;
    }
    template <class Bloc, class Qui, class Place>
    void naitre(Bloc&& bloc, Qui&& qui, Place&& ou, Garde& x, int i, const uint8_t* e, uint16_t generation, bool debut) {
        x = {}, x.generation = generation, x.suivi = 2;
        const uint8_t* recette = en<const uint8_t*>(e, 0);
        if (!recette || etat(e) != 1 || en<uint32_t>(e, 0x3C8) || g_pas[i] >= 0) return void(laisses++);  // né d'un autre : son parent le refera ; ou posé par ViceCut
        const Sorte s = sorte(recette);
        if (s == Jamais) return void(laisses++);
        BlocEffet b{};
        uint32_t numero = en<uint32_t>(e, 0xA70);
        if ((numero & PERSONNE) == PERSONNE) numero = proprietaires[i];
        Repere p;
        if ((numero & PERSONNE) != PERSONNE) {
            b.porteur = qui(numero, x.porteur);
            // Porté par un véhicule ou un passant qui n'est pas de la prise, il n'en est pas non plus. Par un objet du décor : gardé à sa place, s'il compte.
            const uint32_t genre = numero >> 17 & 0x1F;
            if (!b.porteur && (s == Porte || genre == PED || genre == VEHICULE)) return void(x.suivi = genre == PED || genre == VEHICULE || genre == OBJET ? 4 : 2);
        } else if (s == Porte) return void(laisses++);
        if (b.porteur && !ou(x.porteur, p)) return void(laisses++);
        const Reglages r = lire(e);
        b.n = x.n = suivant++, b.effet = en<uint32_t>(recette, 0x230);
        b.quoi = uint8_t((en<int32_t>(recette, 0x50) < 0 ? 1 : 0) | (debut ? 2 : 0) | (flammeDeCanon(recette) ? 4 : 0)), b.axes = r.axes;
        b.age = std::clamp(en<float>(e, 0xC3C), 0.f, 1.f) * std::max(0.f, en<float>(e, 0x2A8));
        b.taille = x.taille = r.taille, b.loin = r.loin, b.lesquels = r.lesquels, b.sol = x.sol = r.sol;
        memcpy(b.facteurs, r.facteurs, 16), memcpy(b.evo, r.evo, 12), memcpy(x.evo, r.evo, 12), memcpy(b.teinte, r.teinte, 16), memcpy(x.teinte, r.teinte, 16);
        b.ou = x.ou = dans(r.ou.m, b.porteur ? &p : nullptr), b.dedans = x.dedans = dans(r.dedans.m, nullptr);
        bloc(0, &b, sizeof b), x.suivi = 1, x.depuis = tic, gardes++;
    }
    template <class Bloc, class Place>
    void changer(Bloc&& bloc, Place&& ou, Garde& x, const uint8_t* e) {
        Repere p;
        if (x.porteur && !ou(x.porteur, p)) return;
        const Reglages r = lire(e);
        uint8_t o[5 + 30 + 30 + 12 + 16 + 4 + 2], quoi = 0;
        size_t n = 5;
        auto mettre = [&](const void* d, size_t m, Change c) { memcpy(o + n, d, m), n += m, quoi |= c; };
        const RepereCourt a = dans(r.ou.m, x.porteur ? &p : nullptr), d = dans(r.dedans.m, nullptr);
        if (!pareils(a, x.ou)) x.ou = a, mettre(&a, sizeof a, Ou);
        if (!pareils(d, x.dedans)) x.dedans = d, mettre(&d, sizeof d, Dedans);
        // Un petit changement attend un peu : la relecture passe doucement de l'un à l'autre.
        const bool tour = (tic + x.n) % 4 == 0;
        int ecart = 0;
        for (int i = 0; i < 12; i++) ecart = std::max(ecart, std::abs(int(r.evo[i]) - int(x.evo[i])));
        if (ecart > 6 || (ecart && tour)) memcpy(x.evo, r.evo, 12), mettre(r.evo, 12, Evo_);
        float de = 0;
        for (int i = 0; i < 4; i++) de = std::max(de, std::fabs(r.teinte[i] - x.teinte[i]));
        if (de > 0.03f || (de > 0.002f && tour)) memcpy(x.teinte, r.teinte, 16), mettre(r.teinte, 16, Teinte);
        if (const float dt = std::fabs(r.taille - x.taille); dt > 0.05f || (dt > 0.003f && tour)) x.taille = r.taille, mettre(&r.taille, 4, Taille);
        if (r.sol != x.sol && tour) x.sol = r.sol, mettre(&r.sol, 2, Sol);
        if (quoi) memcpy(o, &x.n, 4), o[4] = quoi, bloc(1, o, n);
    }
};

// ---------------------------------------------------------------- à la relecture : un effet et sa vie
template <class T>
struct Cle { float t; T v; };
/// La valeur à l'instant T ; MELER(a, b, k) entre deux clés.
template <class T, class M>
T valeur(const std::vector<Cle<T>>& l, float t, const T& sinon, M&& meler) {
    if (l.empty()) return sinon;
    const auto it = std::upper_bound(l.begin(), l.end(), t, [](float x, const auto& c) { return x < c.t; });
    if (it == l.begin()) return it->v;
    if (it == l.end()) return l.back().v;
    const auto &a = *(it - 1), &b = *it;
    return b.t - a.t > 1e-5f ? meler(a.v, b.v, (t - a.t) / (b.t - a.t)) : b.v;
}
struct Evo { uint8_t v[12]; };
struct Couleur { float v[4]; };
/// Où en est un effet posé par ViceCut : à quel instant du film il a vécu jusqu'ici.
struct Vie {
    Pose p;
    float te = 0, vu = 0;   // jusqu'où il a vécu, et où on le voulait à l'image d'avant
    enum : uint8_t { Absente, La, Finie } phase = Absente;
    uint32_t tour = 0;
    uint32_t moi = 0;       // son numéro, gardé après sa fin : ses petits peuvent lui survivre
    uint8_t refus = 0;
};
constexpr float RESTE = 8;   // ce que ses particules peuvent durer après lui
struct Rythme {
    float avant = 4;         // de combien le faire vivre avant l'instant voulu, pour que sa fumée soit déjà là
    float pasMax = 0.1f;     // le plus grand pas d'une image, en rattrapant : au-delà, la fumée retombe plus claire
    float pasMin = 1 / 30.f; // et le plus petit
    float gros = 0;          // le pas quand il lui reste plus d'une seconde à rattraper, 0 : comme les autres
    float reste = RESTE;     // combien de temps on le garde après qu'il a cessé d'émettre
    /// Le temps passé depuis l'image d'avant s'ajoute au rattrapage. Sans lui, à moins de 30 images par seconde, un effet vivait moins vite que le clip :
    /// il se stabilisait une demi-seconde en arrière, et la fumée du moteur flottait derrière la voiture.
    float coule(float avant_, float vers) const { return gros > 0 ? 0 : std::clamp(vers - avant_, 0.f, 0.12f); }
};
inline std::vector<uint32_t> g_coupes;  // ceux qu'un saut vient d'arrêter : leurs petits partent aussi
inline void cesser(const Tableau& t, Vie& v, bool saut = true) {
    if (v.p.e && v.p.la(t)) couper(v.p.e);
    if (saut && v.moi) g_coupes.push_back(std::exchange(v.moi, 0));
    if (v.p.rang >= 0) g_pas[v.p.rang] = -1, g_teints[v.p.rang].la = false;
    v.p = {};
}
/// Une image de sa vie : il va vers VERS, au plus vite si un saut l'en a éloigné. NAIT : quand il commence ; MEURT : quand il cesse d'émettre ; NET : ses
/// particules s'en vont avec lui. TENIR(instant, tour) : le touche avec ses réglages d'alors et le rend, nul si le jeu n'en veut pas ; DUREE(de, à) : le
/// temps qu'il vit entre ces deux instants. Vrai quand il y est.
inline float g_minPas = 0.0015f;  // en dessous, un effet ne bouge pas encore
template <class Tenir, class Duree>
bool vivre(const Tableau& t, Vie& v, float nait, float meurt, bool net, bool uneFois, const Rythme& y, float vers, Tenir&& tenir, Duree&& duree) {
    if (v.phase == Vie::La && !v.p.la(t)) {  // il a fini de lui-même
        if (v.p.rang >= 0) g_pas[v.p.rang] = -1, g_teints[v.p.rang].la = false;
        v.p = {}, v.phase = Vie::Finie;
    }
    const float avant = std::exchange(v.vu, vers);
    if (vers < nait || vers >= (net ? meurt : meurt + y.reste)) {
        cesser(t, v);
        v.phase = Vie::Absente;
        return true;
    }
    if (v.phase != Vie::Absente && (vers < v.te - 1e-4f || vers < avant - 1e-4f || (!uneFois && vers - avant > 1.5f))) {  // un saut : il recommence
        cesser(t, v);
        v.phase = Vie::Absente;
    }
    if (v.phase == Vie::Finie) return true;
    if (v.phase == Vie::Absente) {
        if (v.refus && --v.refus) return true;
        v.te = uneFois ? nait : std::max(nait, vers - y.avant);
        if (vers - v.te > 25 || (!uneFois && v.te >= meurt)) return true;  // il n'en reste plus rien
        v.tour++;
    }
    const float reste = vers - v.te;
    float pas = y.gros > 0 && reste > 1 ? std::min(reste - 0.99f, y.gros) : std::min(reste, y.coule(avant, vers) + std::clamp(reste * 0.08f, y.pasMin, reste > 6 ? 0.25f : y.pasMax));
    // Un pas minuscule (arrêt sur image, ralenti extrême) : une étincelle qui touche le sol à cet instant y prend une vitesse énorme, et devient un grand trait vertical.
    // Le temps trop court attend donc la suite, et la fin d'un rattrapage se fait avec le pas d'avant.
    if (reste - pas < 0.008f) pas = reste;
    const auto garder = [&](float u) {
        if (uneFois && v.p.e && etat(v.p.e) == 2) return true;
        uint8_t* e = tenir(u, v.tour);
        if (e && e == v.p.e) return true;
        if (v.p.rang >= 0) g_pas[v.p.rang] = -1, g_teints[v.p.rang].la = false;
        if (!e) return v.phase = Vie::Absente, v.p = {}, v.refus = 30, false;  // plus de place, ou inconnu : on réessaiera
        v.p = {e, t.rang(e), t.generation(t.rang(e))}, v.moi = uint32_t(v.p.rang) | uint32_t(v.p.generation) << 16;
        v.phase = Vie::La;
        return true;
    };
    // Même sans avancer, il faut le toucher : une seule image sans, et le jeu l'éteint, puis le relance de zéro au toucher suivant.
    if (v.phase == Vie::La && reste < g_minPas) {
        if (v.te < meurt && !garder(v.te)) return true;
        if (v.p.rang >= 0) g_pas[v.p.rang] = 0, g_instant[v.p.rang] = v.te;
        return true;
    }
    float u = v.te + pas;
    if (v.te < meurt && u > meurt) u = meurt;
    const float vecu = duree(v.te, u);
    v.te = u;
    if (u < meurt || v.phase == Vie::Absente) {
        if (!garder(u)) return true;
    } else if (net) return cesser(t, v, false), v.phase = Vie::Finie, true;
    else if (uneFois) arreter(v.p.e);
    if (v.p.rang >= 0) g_pas[v.p.rang] = std::max(0.f, vecu), g_instant[v.p.rang] = v.te;
    return vers - v.te < 1e-4f;
}

/// Un effet gardé dans une prise.
struct Effet {
    uint32_t effet = 0;
    int porteur = -1;           // sa piste, -1 : le décor
    int arme = -1;              // la piste de l'arme dont il sort (flamme, douille) : il la suit, dans la main qui la tient
    bool flamme = false;        // il sort du bout de son canon
    bool notee = false;         // la prise dit que c'est une flamme de canon
    int couche = 0;             // de quelle piste ajoutée il est, 0 : du clip
    float nait = 0, meurt = 1e9f;
    bool net = false, sansFin = true;
    Reglages base;
    std::vector<Cle<RepereCourt>> ou, dedans;
    std::vector<Cle<Evo>> evo;
    std::vector<Cle<Couleur>> teinte;
    std::vector<Cle<float>> taille;
    Vie vie;

    explicit Effet(const BlocEffet& b, float t) : effet(b.effet), nait(b.quoi & 1 ? (b.quoi & 2 ? -1e3f : t) : t - b.age), notee((b.quoi & 4) != 0), sansFin((b.quoi & 1) != 0) {
        base.axes = b.axes, base.loin = b.loin, base.lesquels = b.lesquels, base.sol = b.sol, base.solDit = b.sol != 0;
        memcpy(base.facteurs, b.facteurs, 16);
        ou.push_back({t, b.ou}), dedans.push_back({t, b.dedans}), taille.push_back({t, b.taille});
        Evo e;
        Couleur c;
        memcpy(e.v, b.evo, 12), memcpy(c.v, b.teinte, 16);
        evo.push_back({t, e}), teinte.push_back({t, c});
    }
    /// Un bloc EffetChange, sans son numéro. AVANT : l'image d'avant, jusqu'à laquelle rien n'avait changé.
    void changer(const uint8_t* d, size_t n, float t, float avant) {
        if (!n) return;
        size_t k = 1;
        const auto lire = [&](Change c, auto& l) {
            auto v = l.back().v;
            if (!(d[0] & c) || k + sizeof v > n) return;
            memcpy(&v, d + k, sizeof v), k += sizeof v;
            if (l.back().t < avant - 1e-4f) l.push_back({avant, l.back().v});
            l.push_back({t, v});
        };
        lire(Ou, ou), lire(Dedans, dedans), lire(Evo_, evo), lire(Teinte, teinte), lire(Taille, taille);
    }
    void decaler(float a) {
        nait += a, meurt += a;
        for (auto& x : ou) x.t += a;
        for (auto& x : dedans) x.t += a;
        for (auto& x : evo) x.t += a;
        for (auto& x : teinte) x.t += a;
        for (auto& x : taille) x.t += a;
    }
    /// Ses réglages à l'instant U, son porteur étant en E (nul : le monde).
    Reglages a(float u, const Repere* e) const {
        Reglages r = base;
        r.ou = hors(valeur(ou, u, RepereCourt{}, meler), e), r.dedans = hors(valeur(dedans, u, RepereCourt{}, meler), nullptr);
        const Evo v = valeur(evo, u, Evo{}, [](const Evo& x, const Evo& y, float k) { Evo z; for (int i = 0; i < 12; i++) z.v[i] = uint8_t(std::lround(float(x.v[i]) + float(int(y.v[i]) - int(x.v[i])) * k)); return z; });
        const Couleur c = valeur(teinte, u, Couleur{{1, 1, 1, 1}}, [](const Couleur& x, const Couleur& y, float k) { Couleur z; for (int i = 0; i < 4; i++) z.v[i] = x.v[i] + (y.v[i] - x.v[i]) * k; return z; });
        memcpy(r.evo, v.v, 12), memcpy(r.teinte, c.v, 16);
        r.taille = valeur(taille, u, 1.f, [](float x, float y, float k) { return x + (y - x) * k; });
        return r;
    }
};
/// Les effets nés d'un des nôtres (un feu lâche sa fumée, une explosion ses débris) vivent à son rythme, et ne se cachent pas plus que lui. Quand il finit
/// avant eux, ils continuent seuls jusqu'à l'instant du film ; quand un saut l'arrête, ils partent avec lui (leurs étincelles restaient en l'air).
struct Enfants {
    struct Petit {
        uint16_t generation, duParent;
        int parent;
        float te;
        bool lache = false;  // que le jeu ne relie pas à son parent
        float propre[4]{1, 1, 1, 1};
        Teint teint;
    };
    std::unordered_map<int, Petit> l;
    float vu = 0;   // l'instant voulu à l'image d'avant
    void naitre(int i, const uint8_t* e, Petit q) {
        memcpy(q.propre, e + 0x300, 16), q.teint = g_teints[i] = g_teints[q.parent], l[i] = q;
    }
    /// Avant les effets de cette image : ceux qui viennent de naître.
    void recenser(const Tableau& t) {
        for (int i = 0; i < PLACES; i++)
            if (const uint64_t ne = g_naissances[i].load(std::memory_order_relaxed); ne && (!t.vivant(i) || t.generation(i) != uint16_t(ne >> 41))) g_naissances[i] = 0, g_pas[i] = -1;  // déjà fini
        for (int k = 0; k < PLACES / 64; k++)
            for (uint64_t m = t.vivants(k); m; m &= m - 1) {
                unsigned long b;
                _BitScanForward64(&b, m);
                const int i = k * 64 + int(b);
                const uint8_t* e = t.effet(i);
                if (const uint64_t ne = g_naissances[i].exchange(0, std::memory_order_relaxed); ne) {
                    const int p = int(ne >> 32 & 0x1FF);
                    float te;
                    memcpy(&te, &ne, 4), naitre(i, e, {t.generation(i), t.generation(p), p, te, true});
                    continue;
                }
                if (!en<uint32_t>(e, 0x3C8)) continue;
                const uint32_t h = en<uint32_t>(e, 0x3C4), p = h & 0xFFFF;  // le numéro d'un effet : sa place, puis sa génération
                if (p >= PLACES || g_pas[p] < 0) continue;
                const auto it = l.find(i);
                if (it == l.end() || it->second.generation != t.generation(i)) naitre(i, e, {t.generation(i), uint16_t(h >> 16), int(p), g_instant[p]});
            }
    }
    /// Après : vrai quand ils sont tous à l'instant VERS.
    bool image(const Tableau& t, float vers, const Rythme& y) {
        bool la = true;
        const auto coupe = [](uint32_t x) { return std::find(g_coupes.begin(), g_coupes.end(), x) != g_coupes.end(); };
        for (size_t avant = size_t(-1); avant != g_coupes.size();) {  // les petits des petits aussi
            avant = g_coupes.size();
            for (const auto& [i, q] : l) {
                const uint32_t moi = uint32_t(i) | uint32_t(q.generation) << 16, lui = uint32_t(q.parent) | uint32_t(q.duParent) << 16;
                if ((coupe(lui) || (g_lignees[i].moi == moi && coupe(g_lignees[i].racine))) && !coupe(moi)) g_coupes.push_back(moi);
            }
        }
        const float coule = y.coule(std::exchange(vu, vers), vers);
        std::erase_if(l, [&](auto& x) {
            const int i = x.first;
            Petit& q = x.second;
            if (!t.vivant(i) || t.generation(i) != q.generation) return g_pas[i] = -1, g_teints[i].la = false, true;
            uint8_t* e = t.effet(i);
            float pas = 0;
            bool fini = std::find(g_coupes.begin(), g_coupes.end(), uint32_t(i) | uint32_t(q.generation) << 16) != g_coupes.end();
            if ((q.lache || en<uint32_t>(e, 0x3C8)) && t.vivant(q.parent) && t.generation(q.parent) == q.duParent && g_pas[q.parent] >= 0) {
                pas = g_pas[q.parent], q.te = g_instant[q.parent];
                if (q.teint.la || g_teints[q.parent].la) q.teint = g_teints[i] = g_teints[q.parent], q.teint.la = true;
            }
            else {
                const float reste = vers - q.te;
                fini |= reste < -1e-3f || reste > 25;
                pas = reste < g_minPas ? 0.f : std::max(0.f, std::min(reste, coule + std::clamp(reste * 0.08f, y.pasMin, reste > 6 ? 0.25f : y.pasMax)));
                if (reste - pas < 0.008f && pas > 0) pas = reste;
                q.te += pas;
            }
            if (fini) return couper(e), g_pas[i] = -1, g_teints[i].la = false, true;
            if (q.teint.la) teindre(e, q);
            g_pas[i] = pas, g_instant[i] = q.te, e[0x38A] = 0;
            la &= vers - q.te < std::max(1e-3f, g_minPas + 1e-4f);
            return false;
        });
        g_coupes.clear();
        return la;
    }
    static void teindre(uint8_t* e, const Petit& q) {
        float v[4];
        for (int k = 0; k < 4; k++) v[k] = q.propre[k] * q.teint.v[k];
        memcpy(e + 0x300, v, 16);
        __try {
            const uint8_t* r = *reinterpret_cast<const uint8_t* const*>(e);
            if (r) ouvrirTeinte(*reinterpret_cast<const uint32_t*>(r + 0x230), q.teint.chaud, r);
        } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
    }
    void finir(const Tableau& t) {
        for (const auto& [i, q] : l) if (t.vivant(i) && t.generation(i) == q.generation) couper(t.effet(i));
        l.clear(), g_coupes.clear();
    }
};
// ---------------------------------------------------------------- au labo : en poser à la main
struct Essai { uint64_t cle = 0; uint32_t effet = 0; bool uneFois = false; Reglages r; float pas = -1; Pose p; int etat = 0; double vecu = 0; };
inline std::vector<Essai> g_essais;
inline std::mutex g_essaisVerrou;
/// À chaque image du jeu.
inline void essayer() {
    std::lock_guard<std::mutex> l(g_essaisVerrou);
    if (g_essais.empty()) return;
    Tableau t;
    if (!t.lire()) return;
    for (Essai& x : g_essais) {
        if (x.etat == 2) continue;  // il a fini
        if (x.p.e && !x.p.la(t)) { g_pas[x.p.rang] = -1, x.p = {}, x.etat = 2; continue; }
        if (x.uneFois && x.p.e && etat(x.p.e) == 2) continue;
        bool neuf = false;
        uint8_t* e = toucher(0x7E, x.cle, 0, x.effet, x.uneFois, x.r, neuf);
        if (!e) { x.etat = 3; continue; }
        if (e != x.p.e) x.p = {e, t.rang(e), t.generation(t.rang(e))}, x.etat = 1;
        g_pas[x.p.rang] = x.pas, x.vecu += x.pas > 0 ? x.pas : 0;
    }
}
}  // namespace vfx
