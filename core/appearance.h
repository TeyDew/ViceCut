// L'apparence d'un personnage, au-delà de sa pose : ce qu'il porte, sa saleté, sa sueur, l'eau sur lui, son sang et ses blessures.
//
// Ce qu'il porte est une liste de pièces : vêtements, mais aussi cheveux, barbe, ongles, maquillage, tatouages (38 pour Jason). Deux
// nombres disent tout d'une pièce : l'article et son lot. La tenue que le jeu garde pour ViceHook (outfitSave) disparaît quand il
// s'arrête ; cette liste, elle, est dans le fichier de la prise.
// La saleté, la sueur et l'eau sont des nombres d'un de ses composants. Le sang, les coups et les plaies sont des taches : chaque
// personnage qui en a tient un jeu de taches (128 en tout), chacune 0x2F0 octets sans adresse. Le jeu a sa propre fonction pour
// reposer une liste gardée ; c'est elle qui sert ici.
// Toutes les fonctions du jeu sont retrouvées par leur signature ; une seule qui manque, et seule sa partie ne marche pas.
#pragma once
#include "transforms.h"
#include "hooks.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace allure {
struct Piece {
    uint32_t objet, lot;
    bool operator==(const Piece& o) const { return objet == o.objet; }
};
constexpr int MAX_PIECES = 160, MAX_TACHES = 80;
constexpr size_t TACHE = 0x2F0;
/// Les nombres du composant, par morceaux : l'eau, la saleté, la sueur. Entre eux, des adresses et la place : on n'y touche pas.
constexpr struct { uint16_t ou, combien; } MORCEAUX[]{{0x90, 0x24}, {0x144, 0x1C}, {0x16C, 0x10}, {0x1FC, 0x1C}, {0x2F0, 8}, {0x368, 0x10}, {0x3A0, 0x14}};
constexpr size_t TAILLE = 0x24 + 0x1C + 0x10 + 0x1C + 8 + 0x10 + 0x14;
struct Crasse {
    float v[TAILLE / 4];
    bool loin(const Crasse& o) const {
        for (size_t i = 0; i < TAILLE / 4; i++) if (std::fabs(v[i] - o.v[i]) > 0.02f) return true;
        return false;
    }
};
using Taches = std::vector<uint8_t>;  // TACHE octets chacune

using CleFn = void(__fastcall*)(uint8_t*, uint32_t, uint32_t, uint32_t);
using LaFn = bool(__fastcall*)(const uint8_t*);
using VouloirFn = void*(__fastcall*)(uint8_t*, const uint8_t*, uint32_t, const float*, const void*, const void*);
using OterFn = void(__fastcall*)(uint32_t, uint32_t, uint32_t);
using DuPed = uint8_t*(__fastcall*)(uint8_t*);
using ViderFn = void(__fastcall*)(uint8_t*);
using ReposerFn = void(__fastcall*)(uint8_t*, const void*, void*, uint8_t);
inline CleFn g_cle;
inline LaFn g_la;
inline VouloirFn g_vouloir;
using PlusFn = void (*)(const void* k);
inline PlusFn g_plusVouloir;
inline OterFn g_oter;
inline DuPed g_ouvrirJeu, g_jeuDe;
inline ViderFn g_vider;
inline ReposerFn g_reposer;
using DessinerFn = void(__fastcall*)(uint32_t, const uint8_t*);
inline DessinerFn g_dessiner;                  // demander au moteur d'images de dessiner une tache sur les vêtements
using SorteFn = uint8_t*(__fastcall*)(uint32_t);
inline SorteFn g_sorte;                        // la fiche d'une sorte de tache
inline const uint32_t* g_pas;                 // composants par entité
inline uint8_t* const *g_rangs, *const *g_reserves;
inline uint8_t* const* g_jeux;                // les 128 jeux de taches
inline uint8_t* const* g_taches;              // la réserve de taches
inline const uint32_t* g_pasTache;
inline int g_etat = -1;                       // 1 : pièces et saleté lisibles
inline bool g_sang = false;
inline std::atomic<int> g_fautes{0};
inline uint8_t* const* g_garderobe;           // la réserve de vêtements du jeu : voir placesDeVetements

template <class T>
inline T lireA(const void* p) { T v; memcpy(&v, p, sizeof v); return v; }
inline uint8_t* visee(uint8_t* p, int longueur, int ou) { return p + longueur + lireA<int32_t>(p + ou); }

inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    if (!vh::patternFind || !vh::memRead || !place::g_resoudre) return false;  // trop tôt : on redemandera
    g_etat = 0;
    auto un = [](const char* m, int max = 1) { int n = 0; auto p = static_cast<uint8_t*>(vh::patternFind(m, &n)); return p && n >= 1 && n <= max ? p : nullptr; };
    // Un composant, à partir du numéro interne : le pas, la table des rangs, la réserve.
    uint8_t* c = un("89 C8 25 00 00 3E 00 3D 00 00 06 00 75 ? 81 E1 FF FF 01 00 0F AF 0D ? ? ? ? 48 8B 05 ? ? ? ? 83 C1 22 0F B7 04 48 48 3D FF FF 00 00 74 ? "
                    "48 8B 0D ? ? ? ? 48 0F AF 81 28 02 00 00 48 03 81 20 02 00 00 C3", 4);
    if (!c) return false;
    g_pas = reinterpret_cast<const uint32_t*>(visee(c + 20, 7, 3));
    g_rangs = reinterpret_cast<uint8_t* const*>(visee(c + 27, 7, 3));
    g_reserves = reinterpret_cast<uint8_t* const*>(visee(c + 49, 7, 3));
    g_cle = reinterpret_cast<CleFn>(un("56 57 55 53 48 83 EC 28 44 89 C0 44 89 C5 89 11 44 89 49 04 66 C7 41 09 00 03 48 89 CE C6 41 0B FF"));
    g_la = reinterpret_cast<LaFn>(un("56 57 48 83 EC 28 48 89 CE 48 8D 7C 24 20 48 89 F9 48 89 F2 E8 ? ? ? ? 8A 56 0A"));
    g_vouloir = reinterpret_cast<VouloirFn>(un("56 57 48 83 EC 78 4C 89 C8 4C 8B 8C 24 B8 00 00 00 48 89 CF 48 8B 8C 24 B0 00 00 00 48 89 D6 48 8D 54 24 50 C4 C1 7C 10 01"));
    g_oter = reinterpret_cast<OterFn>(un("56 57 55 53 48 83 EC 28 44 89 C3 89 D6 89 CD E8 ? ? ? ? 48 85 C0 74 23 89 E9 48 89 C7"));
    g_plusVouloir = reinterpret_cast<PlusFn>(un("56 57 53 48 83 EC 30 83 39 00 0F 84 ? ? ? ? 48 89 CE 48 8D 4C 24 28 48 89 F2 E8 ? ? ? ? 48 8D 0D ? ? ? ? E8 ? ? ? ? 8B 15"));
    // La réserve : g_vouloir appelle celle qui demande, qui appelle celle qui prend une place, qui lit l'adresse de la réserve.
    if (g_vouloir) {
        uint8_t* f = reinterpret_cast<uint8_t*>(g_vouloir);
        uint8_t s[7];
        for (int ou : {0x4C, 0x47}) f = f && vh::memRead(f + ou, s, 5) && s[0] == 0xE8 ? visee(f + ou, 5, 1) : nullptr;
        if (f && vh::memRead(f + 0x253, s, 7) && s[0] == 0x48 && s[1] == 0x8B && s[2] == 0x0D) g_garderobe = reinterpret_cast<uint8_t* const*>(visee(f + 0x253, 7, 3));
    }
    // Les taches : tout effacer, puis l'endroit où le jeu repose lui-même une liste gardée.
    uint8_t* v = un("56 48 83 EC 20 83 B9 14 14 00 00 00 48 89 CE 74 20 0F B7 8E 18 14 00 00 E8");
    uint8_t* r = un("E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 4C 89 F9 49 89 C6 E8 ? ? ? ? 48 85 C0 0F 84 ? ? ? ? 4D 8D BC F4 78 22 00 00 48 89 C1 4C 8D 44 24 20 "
                    "48 C7 44 24 20 80 00 00 00 45 8A 4F 14 4C 89 FA E8 ? ? ? ?");
    if (v && r) {
        g_vider = reinterpret_cast<ViderFn>(v);
        uint8_t* tache = visee(v + 0x18, 5, 1);                              // movzx eax, cx ; imul rax, [pas] ; add rax, [début]
        g_ouvrirJeu = reinterpret_cast<DuPed>(visee(r, 5, 1));
        uint8_t* jeu = visee(r + 20, 5, 1);                                  // ... lea rcx, [jeux - 0x188] en +0x25
        g_jeuDe = reinterpret_cast<DuPed>(jeu);
        g_reposer = reinterpret_cast<ReposerFn>(visee(r + 66, 5, 1));
        static const uint8_t t0[]{0x0F, 0xB7, 0xC1, 0x48, 0x0F, 0xAF, 0x05}, j0[]{0x48, 0x8D, 0x0D};
        uint8_t o[0x40];
        if (vh::memRead(tache, o, 0x12) && !memcmp(o, t0, sizeof t0) && vh::memRead(jeu, o, 0x40) && !memcmp(o + 0x25, j0, 3)) {
            g_pasTache = reinterpret_cast<const uint32_t*>(visee(tache + 3, 8, 4));
            g_taches = reinterpret_cast<uint8_t* const*>(visee(tache + 11, 7, 3));
            g_jeux = reinterpret_cast<uint8_t* const*>(visee(jeu + 0x25, 7, 3) + 0x188);
            uint8_t s[5];
            auto appel = reinterpret_cast<uint8_t*>(g_reposer) + 0xC3;
            if (vh::memRead(appel, s, 5) && s[0] == 0xE8) g_sorte = reinterpret_cast<SorteFn>(visee(appel, 5, 1));
            g_sang = *g_pasTache == TACHE;
            g_dessiner = reinterpret_cast<DessinerFn>(un("56 57 48 83 EC 58 C5 F8 29 74 24 40 C5 F8 28 32 89 C8 48 89 D6 25 FF FF 01 00 3D FF FF 01 00 75 ? E8"));
        }
    }
    g_etat = 1;
    return true;
}

// ---------------------------------------------------------------- lire (rien n'est changé)
/// Chaque vêtement porté par quelqu'un, ou demandé, prend une place dans une réserve de 1300 commune à toute la ville. Pleine, le jeu
/// s'arrête net (jusqu'à la 1.16.0, quelques sauts dans un clip de ville y suffisaient). Ce qu'il en reste ; -1 : on ne sait pas.
inline int placesDeVetements() {
    __try {
        const uint8_t* r = g_garderobe ? *g_garderobe : nullptr;
        if (!r) return -1;
        const uint32_t places = lireA<uint32_t>(r + 12), prises = lireA<uint32_t>(r + 16);
        return places >= 64 && places <= 65536 && prises <= places ? int(places - prises) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
constexpr int VETEMENTS_LIBRES = 150;         // ce qu'on laisse toujours au jeu
constexpr int VETEMENTS_AISE = 700;           // au-dessus, chacun garde ses pièces une par une
constexpr int VETEMENTS_URGENCE = 90;         // en dessous, quelqu'un doit partir, même s'il est dans l'image : à zéro, le jeu s'arrête
/// Une place demandée n'est prise que quelques images plus tard. Vingt passants habillés en même temps comptaient chacun les mêmes places libres, et la réserve
/// s'est vidée : chacun annonce donc les siennes, jusqu'à ce qu'il soit habillé.
inline int g_promises = 0;                    // fil du script seulement
struct Promesse {
    int n = 0;
    Promesse() = default;
    Promesse(const Promesse&) = delete;
    Promesse& operator=(const Promesse&) = delete;
    ~Promesse() { tenir(0); }
    void tenir(int v) { g_promises += v - n, n = v; }
};
inline bool aLEtroit(int pour) { const int n = placesDeVetements(); return n >= 0 && n - g_promises - pour < VETEMENTS_LIBRES; }
inline uint8_t* composant(uint32_t qui, int rang, int reserve) {
    if ((qui & 0x3E0000) != 0x60000) return nullptr;
    const uint16_t i = lireA<uint16_t>(*g_rangs + 2 * size_t((qui & 0x1FFFF) * *g_pas + uint32_t(rang)));
    if (i == 0xFFFF) return nullptr;
    return lireA<uint8_t*>(*g_reserves + reserve) + size_t(i) * lireA<uint64_t>(*g_reserves + reserve + 8);
}
inline uint8_t* corps(const Entite& e) { uint8_t* o = place::g_resoudre(&e); return o && o[0x30] == 3 ? o : nullptr; }
/// Le jeu retire à un personnage lointain ce qui le fait tomber et marcher : lui régler sa gravité est alors une faute, et après trois
/// ViceHook ne l'appelle plus de la partie.
inline bool entier(const Entite& e) {
    if (!pret()) return true;
    __try { const uint8_t* o = corps(e); return o && composant(lireA<uint32_t>(o + 0x9C), 0x32, 0x320); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Et de quoi tirer (fiche 0x25) : le jeu la lit chez l'auteur d'un coup de feu sans vérifier qu'elle est là, et tombe (game+0x4EDB736).
inline bool complet(const Entite& e) {
    if (!pret()) return !vh::pedEntier || vh::pedEntier(&e.a);
    __try { const uint8_t* o = corps(e); return o && composant(lireA<uint32_t>(o + 0x9C), 0x32, 0x320) && composant(lireA<uint32_t>(o + 0x9C), 0x25, 0x250); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline uint8_t* crasseDe(const uint8_t* o) { return composant(lireA<uint32_t>(o + 0x9C), 0x22, 0x220); }

inline int lirePieces(const Entite& e, Piece* t, int cap) {
    __try {
        const uint8_t* o = corps(e);
        const uint8_t* l = o ? composant(lireA<uint32_t>(o + 0x9C), 7, 0x70) : nullptr;
        if (!l) return 0;
        const uint32_t n = lireA<uint32_t>(l + 0x160);
        if (n > uint32_t(cap)) return 0;
        for (uint32_t i = 0; i < n; i++) {
            const uint8_t* x = lireA<const uint8_t*>(l + 0x168 + size_t(i / 3) * 8) + size_t(i % 3) * 0x28;
            const uint8_t *def = lireA<const uint8_t*>(x), *fiche = lireA<const uint8_t*>(x + 8);
            t[i] = {lireA<uint32_t>(def + 0x50), uintptr_t(fiche) > 0x10000 ? lireA<uint32_t>(fiche + 4) : 0};
        }
        return int(n);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}
inline std::vector<Piece> pieces(const Entite& e) {
    std::vector<Piece> v(MAX_PIECES);
    v.resize(size_t(pret() ? lirePieces(e, v.data(), MAX_PIECES) : 0));
    return v;
}
inline bool copierCrasse(const Entite& e, Crasse& c, bool ecrire) {
    __try {
        uint8_t* o = corps(e);
        uint8_t* k = o ? crasseDe(o) : nullptr;
        if (!k || (lireA<uintptr_t>(k + 8) & ~uintptr_t(15)) != uintptr_t(o)) return false;  // le composant dit de qui il est
        auto v = reinterpret_cast<uint8_t*>(c.v);
        for (auto m : MORCEAUX) ecrire ? memcpy(k + m.ou, v, m.combien) : memcpy(v, k + m.ou, m.combien), v += m.combien;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline bool lireCrasse(const Entite& e, Crasse& c) { return pret() && copierCrasse(e, c, false); }
inline bool salir(const Entite& e, Crasse c) { return pret() && copierCrasse(e, c, true); }

/// Combien de taches il porte ; dans T, au plus MAX. SIGNE change quand elles changent vraiment (leur âge avance tout seul).
inline int lireTaches(const Entite& e, uint8_t* t, int max, uint64_t& signe) {
    __try {
        signe = 0;
        const uint8_t* o = corps(e);
        const uint8_t* k = o ? composant(lireA<uint32_t>(o + 0x9C), 0x36, 0x360) : nullptr;
        if (!k || k[0x10] >= 128) return 0;
        const uint8_t* j = g_jeux[k[0x10]];
        if (!j) return 0;
        const int n = std::min(int(lireA<uint32_t>(j + 0x1414)), max);
        for (int i = 0; i < n; i++) {
            const uint8_t* x = *g_taches + size_t(lireA<uint16_t>(j + 0x1418 + 2 * i)) * TACHE;
            signe = (signe ^ lireA<uint32_t>(x + 0x60)) * 0x100000001B3ull;  // le numéro que le jeu donne à chaque tache
            signe = (signe ^ uint32_t(lireA<float>(x + 0x26C) * 8)) * 0x100000001B3ull;
            if (t) memcpy(t + size_t(i) * TACHE, x, TACHE);
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}
inline Taches taches(const Entite& e, uint64_t* signe = nullptr) {
    static uint8_t t[MAX_TACHES * TACHE];
    uint64_t s = 0;
    const int n = pret() && g_sang ? lireTaches(e, t, MAX_TACHES, s) : 0;
    if (signe) *signe = s;
    return Taches(t, t + size_t(n) * TACHE);
}
inline uint64_t signeTaches(const Entite& e) { uint64_t s = 0; if (pret() && g_sang) lireTaches(e, nullptr, 128, s); return s; }

/// Leurs seuls numéros : ils ne changent que si le jeu en ajoute, en retire ou en repose.
inline uint64_t numerosTaches(const Entite& e) {
    if (!pret() || !g_sang) return 0;
    __try {
        const uint8_t* o = corps(e);
        const uint8_t* k = o ? composant(lireA<uint32_t>(o + 0x9C), 0x36, 0x360) : nullptr;
        const uint8_t* j = k && k[0x10] < 128 ? g_jeux[k[0x10]] : nullptr;
        if (!j) return 0;
        const int n = std::min(int(lireA<uint32_t>(j + 0x1414)), 128);
        uint64_t s = uint64_t(n);
        for (int i = 0; i < n; i++) s = (s ^ lireA<uint32_t>(*g_taches + size_t(lireA<uint16_t>(j + 0x1418 + 2 * i)) * TACHE + 0x60)) * 0x100000001B3ull;
        return s;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, 0; }
}
// Une tache a trois couches (+0x90, une tous les 0x90) : depuis quand elle est là, en secondes, et l'heure du jeu (+8) à laquelle il l'a comptée. Reposée des
// heures après, le jeu y ajoutait ces heures : elle séchait et s'effaçait d'un coup.
constexpr int COUCHES[]{0x90, 0x120, 0x1B0};
inline float age(const uint8_t* t) {
    float a = 0;
    for (int c : COUCHES) if (lireA<float>(t + c + 8) > 0) a = std::max(a, lireA<float>(t + c));
    return a;
}
/// L'heure du jeu à laquelle ces taches ont été notées : la plus tardive de leurs couches.
inline float heure(const Taches& t) {
    float h = 0;
    for (size_t k = 0; k + TACHE <= t.size(); k += TACHE) for (int c : COUCHES) h = std::max(h, lireA<float>(&t[k] + c + 8));
    return h;
}
/// Donne à celles qu'il porte l'âge qu'elles avaient dans la prise à cette heure du jeu. Faite à chaque passage : ainsi le ralenti, la pause et le retour en arrière le
/// respectent aussi.
inline void vieillir(const Entite& e, const Taches& v, float heureT) {
    if (!pret() || !g_sang) return;
    __try {
        const uint8_t* o = corps(e);
        const uint8_t* k = o ? composant(lireA<uint32_t>(o + 0x9C), 0x36, 0x360) : nullptr;
        const uint8_t* j = k && k[0x10] < 128 ? g_jeux[k[0x10]] : nullptr;
        if (!j) return;
        const float maintenant = float(vh::appel<int>(jeu::GET_GAME_TIMER)) * 0.001f;
        const int n = std::min(int(lireA<uint32_t>(j + 0x1414)), 128);
        for (int i = 0; i < n; i++) {
            uint8_t* x = *g_taches + size_t(lireA<uint16_t>(j + 0x1418 + 2 * i)) * TACHE;
            for (size_t q = 0; q + TACHE <= v.size(); q += TACHE) {
                if (memcmp(x, &v[q], 12) || memcmp(x + 0x270, &v[q] + 0x270, 4)) continue;
                for (int c : COUCHES) {
                    if (!(lireA<float>(&v[q] + c + 8) > 0) || !(lireA<float>(x + c + 8) > 0)) continue;
                    const float a = std::max(0.f, lireA<float>(&v[q] + c) + heureT - lireA<float>(&v[q] + c + 8));
                    memcpy(x + c, &a, 4), memcpy(x + c + 8, &maintenant, 4);
                }
                break;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}

// ---------------------------------------------------------------- remettre
/// Une tache a une place dans l'image que le jeu pose sur les vêtements (+0x82), et son dessin n'y est fait qu'une fois : quand le jeu en ajoute une, il envoie sa
/// position au moteur d'images. Une tache reposée ne l'est pas, le jeu recopie l'ancien dessin par un message à part : reposées par ViceCut, elles étaient donc
/// bien là, comptées, et invisibles, ou montraient le dessin d'un autre (de grandes plaques noires). On demande donc le dessin, comme pour une neuve.
/// DE : à partir de laquelle. Le jeu en prend 1 024 par image, et perd les suivantes sans le dire : BUDGET, remis à chaque passage.
inline int g_budget = 700;
inline long g_dessinees = 0;
inline void dessinerTaches(uint8_t* j, int de) {
    if (!g_dessiner) return;
    const int n = std::min(int(lireA<uint32_t>(j + 0x1414)), 128);
    for (int i = de; i < n; i++) g_dessiner(lireA<uint32_t>(j + 0x140C), *g_taches + size_t(lireA<uint16_t>(j + 0x1418 + 2 * i)) * TACHE), g_budget--, g_dessinees++;
}
inline void redessiner(const Entite& e) {
    if (!pret() || !g_sang) return;
    __try {
        uint8_t* o = corps(e);
        uint8_t* j = o ? g_jeuDe(o) : nullptr;
        if (j) dessinerTaches(j, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++, g_dessiner = nullptr; }
}
inline bool poserTaches(const Entite& e, const uint8_t* t, int n, bool ajout = false) {
    __try {
        uint8_t* o = corps(e);
        if (!o) return false;
        if (n && !g_ouvrirJeu(o)) return false;     // les 128 jeux sont pris
        uint8_t* j = g_jeuDe(o);
        if (!j) return n == 0;
        const int avant = ajout ? int(lireA<uint32_t>(j + 0x1414)) : 0;
        if (!ajout) g_vider(j);
        if (!n) return true;
        struct { const uint8_t* t; uint16_t n, cap; uint32_t libre; } liste{t, uint16_t(n), uint16_t(n), 0};
        alignas(16) uint8_t recu[0x200]{};
        recu[0] = 0x80;
        // En reposant, le jeu fond celles qui se touchent (fiche +0x4C : à quelle distance). Ici, toutes doivent revenir : le temps de
        // l'appel, cette distance est nulle.
        uint8_t* f[MAX_TACHES];
        float d[MAX_TACHES];
        for (int i = 0; i < n; i++) {
            f[i] = g_sorte ? g_sorte(lireA<uint32_t>(t + size_t(i) * TACHE + 0x270)) : nullptr;
            if (f[i]) d[i] = lireA<float>(f[i] + 0x4C), memset(f[i] + 0x4C, 0, 4);
        }
        g_reposer(j, &liste, recu, ajout);
        for (int i = n; i-- > 0;) if (f[i]) memcpy(f[i] + 0x4C, &d[i], 4);  // à l'envers : la première a lu la vraie
        dessinerTaches(j, avant);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, g_sang = false; }
}
/// Une tache telle que le jeu la garde contient les adresses des fiches de ses trois couches, qui ne valent que le temps d'une partie :
/// rejouées après un redémarrage, elles font planter le jeu. On remet celles d'aujourd'hui, prises où lui-même les prend. Faux : elle
/// n'a plus de fiche.
inline bool rafraichir(uint8_t* t) {
    __try {
        const uint8_t* f = g_sorte ? g_sorte(lireA<uint32_t>(t + 0x270)) : nullptr;
        if (!f) return false;
        for (int i = 0; i < 3; i++) {
            uint8_t* ou = t + 0x118 + 0x90 * i;
            if (!lireA<uint64_t>(ou)) continue;
            const uint64_t c = lireA<uint64_t>(f + 0xB0 + 8 * i);
            if (!c) return false;
            memcpy(ou, &c, 8);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline std::atomic<int> g_tachesPerdues{0};
/// TOUT : tout reposer. Sinon, si ce qu'il porte est déjà de celles-là, seules les nouvelles s'ajoutent : les autres gardent leur dessin, et rien ne clignote.
inline bool tacher(const Entite& e, const Taches& t, bool tout = true) {
    if (!pret() || !g_sang) return false;
    const Taches la = tout ? Taches{} : taches(e);
    const auto dans = [](const uint8_t* x, const Taches& v) {
        for (size_t q = 0; q + TACHE <= v.size(); q += TACHE) if (!memcmp(x, &v[q], 12) && !memcmp(x + 0x270, &v[q] + 0x270, 4)) return true;
        return false;
    };
    bool ajout = !la.empty() && t.size() >= la.size();
    for (size_t q = 0; ajout && q + TACHE <= la.size(); q += TACHE) ajout = dans(&la[q], t);
    static uint8_t* tampon = static_cast<uint8_t*>(_aligned_malloc(MAX_TACHES * TACHE, 32));  // le jeu les lit alignées
    int n = 0;
    for (size_t i = 0; (i + 1) * TACHE <= t.size() && n < MAX_TACHES; i++) {
        if (ajout && dans(t.data() + i * TACHE, la)) continue;
        memcpy(tampon + size_t(n) * TACHE, t.data() + i * TACHE, TACHE);
        rafraichir(tampon + size_t(n) * TACHE) ? void(n++) : void(g_tachesPerdues++);
    }
    return ajout && !n ? true : poserTaches(e, tampon, n, ajout);
}

// ---------------------------------------------------------------- sa liste de tenues
// Le jeu garde pour chacun la liste de ce qu'on lui a mis : sa tenue entière d'abord, puis chaque pièce ajoutée, même deux fois la même.
// Au-delà de 23 il refuse tout, et rien ne la raccourcit que de lui remettre une tenue entière, qui prend la place du reste.
struct Cle { uint8_t k[12]; };
constexpr int LISTE = 23;
inline int g_grouper = 2;                     // 0 : pièce par pièce, comme avant la 1.41 ; 1 : d'un bloc, la copie rendue ; 2 : d'un bloc, la copie gardée
inline int g_perdues = 0, g_remises = 0;      // pièces perdues en regroupant, et remises
inline int g_groupes = 0;                     // les passants habillés d'un bloc, une fois leurs pièces mises
/// La tenue du catalogue avec laquelle naît un modèle : son numéro change d'une personne à l'autre, son lot jamais.
inline std::unordered_map<uint64_t, Cle> g_nes;
inline std::vector<uint32_t> g_copies;        // les tenues demandées au jeu en route, à lui rendre à la fin

// Rendre une tenue au jeu, c'est la vider, même si quelqu'un la porte encore : au prochain changement de cette personne il lit dans le vide et tombe.
// Or en mettre une autre ne prend effet que plus tard, et un passant rendu à la rue vit encore après le clip. Toutes
// les tenues passent donc par ici : mises, on note par qui ; rendues, elles attendent que plus personne ne les porte.
struct Porteur { Entite e; uint32_t tenue; ULONGLONG parti; };
struct ARendre { uint32_t tenue; ULONGLONG de; };
inline std::vector<Porteur> g_porteurs;
inline std::vector<ARendre> g_aRendre;
constexpr ULONGLONG RENDRE_MS = 3000;
/// Celle que quelqu'un porte en ce moment, si c'est l'une des nôtres (0 : non), et celle qu'il ne faut rendre à aucun prix : le joueur la remettra.
inline uint32_t g_reservee = 0;
inline uint32_t portee(const Entite& e) {
    for (const Porteur& p : g_porteurs) if (p.e == e) return p.tenue;
    return 0;
}
inline void quitter(const Entite& e) { std::erase_if(g_porteurs, [&](const Porteur& p) { return p.e == e; }); }
inline std::wstring g_dites;  // les dernières tenues mises d'un bloc, et par qui : pour savoir qui a rhabillé le joueur
inline bool mettreTenue(const Entite& e, uint32_t tenue) {
    if (g_dites.size() > 160) g_dites.erase(0, 80);
    g_dites += std::to_wstring(GetTickCount64() % 1000000) + L"/" + std::to_wstring(e.a % 100000) + L"/" + std::to_wstring(tenue) + L" ";
    if (!tenue || !vh::outfitApply || !vh::outfitApply(e, tenue)) return false;
    quitter(e), g_porteurs.push_back({e, tenue, 0});
    return true;
}
inline void lacher(uint32_t tenue) {
    if (tenue && std::none_of(g_aRendre.begin(), g_aRendre.end(), [&](const ARendre& r) { return r.tenue == tenue; })) g_aRendre.push_back({tenue, GetTickCount64()});
}
/// À chaque passage du script, clip ouvert ou non.
inline void ticTenues() {
    static ULONGLONG a = 0;
    const ULONGLONG m = GetTickCount64();
    if (m < a || !place::g_resoudre) return;
    a = m + 250;
    for (Porteur& p : g_porteurs) if (!p.parti && !corps(p.e)) p.parti = m;
    std::erase_if(g_porteurs, [&](const Porteur& p) { return p.parti && m - p.parti > 1000; });
    std::erase_if(g_aRendre, [&](const ARendre& r) {
        if (r.tenue == g_reservee || m - r.de < RENDRE_MS || std::any_of(g_porteurs.begin(), g_porteurs.end(), [&](const Porteur& p) { return p.tenue == r.tenue; })) return false;
        if (vh::outfitRelease) vh::outfitRelease(r.tenue);
        return true;
    });
}
/// Au rechargement du mod, celles qui attendent encore passent à la copie suivante.
constexpr const wchar_t* TENUES_VAR = L"VICECUT_TENUES";
inline void leguerTenues() {
    std::wstring s;
    for (const ARendre& r : g_aRendre) s += L"r " + std::to_wstring(r.tenue) + L" ";
    for (const Porteur& p : g_porteurs) {
        uint64_t x[2]{};
        static_assert(sizeof(Entite) <= sizeof x);
        memcpy(x, &p.e, sizeof(Entite)), s += L"p " + std::to_wstring(x[0]) + L" " + std::to_wstring(x[1]) + L" " + std::to_wstring(p.tenue) + L" ";
    }
    SetEnvironmentVariableW(TENUES_VAR, s.empty() ? nullptr : s.c_str());
}
inline void reprendreTenues() {
    std::wstring s(32768, 0);
    s.resize(std::min<size_t>(GetEnvironmentVariableW(TENUES_VAR, s.data(), DWORD(s.size())), s.size()));
    SetEnvironmentVariableW(TENUES_VAR, nullptr);
    std::wistringstream f(s);
    for (wchar_t q; f >> q;) {
        uint64_t x[2]{};
        uint32_t t = 0;
        if (q == L'r' && f >> t) lacher(t);
        else if (q == L'p' && f >> x[0] >> x[1] >> t) { Porteur p{{}, t, 0}; memcpy(&p.e, x, sizeof(Entite)), g_porteurs.push_back(p); }
        else break;
    }
}
inline int liste(const Entite& e, Cle* t = nullptr, int cap = 0) {
    __try {
        const uint8_t* o = corps(e);
        const uint8_t* l = o ? composant(lireA<uint32_t>(o + 0x9C), 7, 0x70) : nullptr;
        if (!l) return -1;
        const int n = int(lireA<uint32_t>(l + 0x154));
        for (int i = 0; t && i < n && i < cap; i++) memcpy(t[i].k, lireA<const uint8_t*>(lireA<const uint8_t*>(l + 0x158) + 8 * size_t(i)) + 0x3E0, 12);
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, -1; }
}
/// Mettre une pièce (AJOUT), ou une tenue entière à la place de tout.
inline bool mettre(const Entite& e, const uint8_t* cle, bool ajout) {
    uint64_t c[2]{};
    memcpy(c, cle, 12);
    return vh::appel<bool>(jeu::APPLY_ITEM_TO_PED, e, c[0], c[1], ajout);
}

/// La clé d'une pièce pour ce corps-là (16 octets), comme le jeu la fait. Faux : elle n'existe pas pour lui.
inline bool cle(const Entite& e, const Piece& p, uint8_t* k) {
    __try {
        const uint8_t* o = corps(e);
        const uint8_t* modele = o ? lireA<const uint8_t*>(o + 0x20) : nullptr;
        if (!modele) return false;
        const uint32_t g = lireA<uint32_t>(modele + 0x264);
        memset(k, 0, 16);
        g_cle(k, p.objet, g && g != 0xF6A70676u, p.lot);
        k[10] = 0x0F;
        return lireA<uint32_t>(k) == p.objet && k[11] == 0xFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
inline int la(const uint8_t* k) { __try { return g_la(k); } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, -1; } }
inline bool vouloir(const uint8_t* k) {
    alignas(16) uint8_t o[16]{};
    alignas(16) float p[4]{};
    alignas(16) uint8_t rien[2][32]{};
    __try { return g_vouloir(o, k, 0, p, rien[0], rien[1]), !memcmp(o, k, 12); } __except (EXCEPTION_EXECUTE_HANDLER) { return g_fautes++, false; }
}
/// Rendre au jeu une demande. Jusqu'à la 1.16.0 ViceCut ne le faisait pas : chaque lecture lui prenait des places pour de bon, et la
/// ville finissait par ne plus en avoir (1077 des 1300 prises, clip fermé).
inline void plusVouloir(const uint8_t* k) {
    __try { if (g_plusVouloir) g_plusVouloir(k); } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
inline void oter(const Entite& e, uint32_t objet) {
    __try { if (const uint8_t* o = corps(e)) g_oter(lireA<uint32_t>(o + 0x9C), objet, 0); } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}

/// Les lots de tout ce que portent les gens autour, du plus courant au plus rare.
inline std::vector<uint32_t> lotsConnus(const std::vector<Entite>& gens) {
    std::vector<std::pair<int, uint32_t>> n;
    for (const Entite& e : gens)
        for (const Piece& p : pieces(e)) {
            auto x = std::find_if(n.begin(), n.end(), [&](const auto& q) { return q.second == p.lot; });
            x == n.end() ? n.push_back({1, p.lot}) : void(x->first++);
        }
    std::sort(n.rbegin(), n.rend());
    std::vector<uint32_t> r;
    for (const auto& q : n) r.push_back(q.second);
    return r;
}

/// Ceux du clip qui portent une tenue d'un bloc. Le jeu n'a qu'environ 130 places pour ces tenues, celles des prises comprises, et chacune reste prise tant que
/// quelqu'un la porte : à 115 porteurs, il refusait les suivantes, et les tenues de plus de 23 pièces restaient à moitié mises. On
/// regroupe donc jusqu'à PORTEURS pour soulager la réserve de vêtements ; le reste est pour ceux qui ne peuvent pas s'en passer. La copie n'est rendue
/// qu'une fois son porteur parti : avant, le jeu la vide, et le passant perd ses vêtements dès que sa liste change (la 1.41.0 ; et voir outfit_slots.h).
struct Portee { Entite e; uint32_t tenue; };
inline std::vector<Portee> g_portees;
constexpr size_t PORTEURS = 80;
inline void rendrePortees(bool toutes) {
    std::erase_if(g_portees, [&](const Portee& p) {
        const bool parti = toutes || !corps(p.e);
        if (parti) lacher(p.tenue);
        return parti;
    });
}
inline void porter(const Entite& e, uint32_t tenue) {
    for (Portee& p : g_portees)
        if (p.e == e) {
            if (p.tenue != tenue) lacher(p.tenue);
            return void(p.tenue = tenue);
        }
    g_portees.push_back({e, tenue});
}
/// Changer quelqu'un de tenue, sans bloquer : `tic` à chaque passage du script, jusqu'à ce qu'il rende faux.
/// Une pièce n'est posée qu'une fois : ce que le jeu refuse, il le refuse, et insister remplirait sa liste (voir plus haut).
struct Habilleur {
    enum { Rien, Demander, Attendre, Oter, Mettre, Entiere };
    Entite e;
    std::vector<Piece> veut;
    struct Neuve { alignas(16) uint8_t k[16]; bool la, posee; Piece p; size_t lot; ULONGLONG depuis; };
    std::vector<uint32_t> lots;     // une vieille prise ne dit pas le lot : ceux à essayer, l'un après l'autre
    std::vector<Cle> base;          // sa liste d'avant : une tenue entière, puis des pièces
    std::vector<Neuve> neuves;
    int phase = Rien, manque = 0, trop = 0, passe = 0, inconnues = 0;
    ULONGLONG depuis = 0, commence = 0;
    bool repris = false;
    bool vide = false;              // il ne portait rien du tout au départ : ce n'est pas qu'il est parti
    bool garde = false;             // ce qu'il a en plus, il le garde (rattraper, dans playback.h)
    bool presse = false;            // un passant du clip : une pièce que le jeu refuse, il ne la prendra pas plus tard ; d'autres attendent
    struct Demandee { alignas(16) uint8_t k[16]; };
    std::vector<Demandee> demandees;  // au jeu, à lui rendre une fois la pièce mise
    Promesse promesse;
    bool fini() {
        for (const Demandee& d : demandees) plusVouloir(d.k);
        return promesse.tenir(0), demandees.clear(), phase = Rien, false;
    }
    void lancer(const Entite& qui, const std::vector<Piece>& p) {
        fini();
        e = qui, veut = p, base.clear(), phase = Rien, manque = trop = inconnues = 0, repris = false;
        if (e && !veut.empty() && pret() && g_cle && g_la && g_vouloir) phase = Demander, commence = GetTickCount64(), vide = corps(e) && pieces(e).empty();
    }
    /// Lui rendre une tenue qu'il avait : la liste d'avant d'abord, qui efface tout ce qu'on lui a mis, puis ce qui manquerait encore.
    void rendre(const Entite& qui, const std::vector<Piece>& p, const std::vector<Cle>& avant, uint32_t copie, uint32_t sienne = 0) {
        lancer(qui, p);
        if (!phase || avant.empty()) return;
        if (!mettre(e, avant[0].k, false)) {
            mettreTenue(e, copie);  // sa tenue d'avant n'est plus en mémoire : la copie du jeu
            return;
        }
        quitter(e);
        // Sa tenue d'avant peut être l'une de nos copies, mise à la fermeture d'un clip plus ancien. Il la porte donc de nouveau : la rendre au jeu la viderait
        // sur lui, tête comprise (jusqu'à la 1.48.0 ; vu après quelques heures dans l'éditeur : il ne restait que les yeux et la bouche).
        if (sienne) g_porteurs.push_back({e, sienne, 0});
        for (size_t i = 1; i < avant.size() && i < size_t(LISTE); i++) mettre(e, avant[i].k, true);
        phase = Entiere, depuis = commence;
    }
    /// Sa liste n'aurait pas la place : tout ce qu'il porte devient une seule tenue.
    bool tasser() {
        const uint32_t t = vh::outfitSave && vh::outfitApply ? vh::outfitSave(e) : 0;
        const bool ok = mettreTenue(e, t);
        if (t && presse && g_grouper == 1) lacher(t);  // il la porte, elle reste ; le jeu n'en garde qu'environ 130
        else if (t && presse && ok) porter(e, t);
        else if (t && !ok) lacher(t);  // refusée : personne ne la porte
        else if (t) g_copies.push_back(t);
        return ok;
    }
    /// Habillé pièce par pièce, un passant prend une place par vêtement dans la réserve du jeu (1300 pour la ville) ; d'un bloc, comme les siens, une seule.
    /// Cinquante regroupés ont fait passer une rue de 75 passants à 168.
    /// Seulement quand la réserve se resserre : une pièce peut se perdre en route (plus d'un passant sur deux dans une rue dense), et celui qui
    /// appelle vérifie. Vrai : c'est fait.
    bool grouper() {
        if (!g_grouper || !presse || !e || liste(e) <= 6) return false;
        if (g_grouper == 2) if (const int n = placesDeVetements(); n < 0 || n - g_promises > VETEMENTS_AISE) return false;
        if (rendrePortees(false); g_portees.size() + g_aRendre.size() >= PORTEURS) return false;
        const bool ok = tasser();
        return g_groupes += ok, ok;
    }
    /// Le jeu ne cache le corps sous les vêtements (et ne dessine le sang dessus) que d'après une tenue posée d'un seul bloc : des pièces ajoutées ensuite le laissent
    /// dépasser. IMPORTANT : une copie du joueur, qui prend sur la marge gardée au jeu. Vrai : c'est fait, et celui qui appelle vérifie que rien ne s'est perdu.
    bool couvrir(bool important) {
        if (!g_grouper || !e || liste(e) <= 1) return false;
        rendrePortees(false);
        const bool deja = std::any_of(g_portees.begin(), g_portees.end(), [&](const Portee& p) { return p.e == e; });
        if (g_portees.size() + g_aRendre.size() >= PORTEURS + (important ? 25 : 0) + (deja ? 1 : 0)) return false;
        const bool ok = tasser();
        return g_groupes += ok, ok;
    }
    /// Une tenue entière que le jeu a encore, puis ce qui manquerait.
    void entiere(const Entite& qui, const std::vector<Piece>& p, uint32_t tenue) {
        lancer(qui, p);
        if (phase && mettreTenue(e, tenue)) phase = Entiere, depuis = GetTickCount64();
    }
    static int absentes(const std::vector<Piece>& de, const std::vector<Piece>& dans) {
        return int(std::count_if(de.begin(), de.end(), [&](const Piece& p) { return std::find(dans.begin(), dans.end(), p) == dans.end(); }));
    }
    static std::vector<Piece> manquent(const std::vector<Piece>& de, const std::vector<Piece>& dans) {
        std::vector<Piece> r;
        for (const Piece& p : de) if (std::find(dans.begin(), dans.end(), p) == dans.end()) r.push_back(p);
        return r;
    }
    bool demander(Neuve& n, ULONGLONG m) {
        n.depuis = m;
        while (!cle(e, n.p, n.k)) {
            if (n.lot >= lots.size()) return false;
            n.p.lot = lots[n.lot++];
        }
        n.la = la(n.k) == 1;
        if (!n.la && vouloir(n.k)) {
            Demandee d;
            memcpy(d.k, n.k, 16), demandees.push_back(d);
        }
        return true;
    }
    bool tic() {
        if (!phase) return false;
        const ULONGLONG m = GetTickCount64();
        std::vector<Piece> a = pieces(e);
        if ((a.empty() && !(vide && corps(e))) || m - commence > 16000) return fini();
        manque = absentes(veut, a), trop = garde ? 0 : absentes(a, veut);
        if (phase == Entiere) {
            if ((manque || trop) && m - depuis < 1000) return true;
            phase = Demander;
        }
        if (phase == Demander) {
            if (!manque && !trop) return fini();
            const int n = liste(e);
            if (n < 0) return fini();
            if (aLEtroit(manque - VETEMENTS_LIBRES / 2)) return true;  // d'autres vont partir et rendre leur place
            promesse.tenir(manque);
            if (n > 1 && n + manque >= LISTE && tasser() && presse) return phase = Entiere, depuis = m, true;  // ce qu'il a perdu en route se voit au tour suivant
            neuves.clear(), inconnues = 0;
            for (const Piece& p : veut) {
                if (std::find(a.begin(), a.end(), p) != a.end()) continue;
                Neuve x{};
                x.p = p;
                if (demander(x, m)) neuves.push_back(x);
                else inconnues++;
            }
            phase = Attendre, depuis = m;
        }
        if (phase == Attendre) {  // tout arrive ensemble : pas de personnage à moitié habillé
            bool tout = true;
            for (Neuve& n : neuves) {
                if (n.la) continue;
                n.la = la(n.k) == 1;
                if (!n.la && m - n.depuis > 400 && n.lot < lots.size()) n.p.lot = lots[n.lot++], demander(n, m);
                tout &= n.la;
            }
            if (!tout && m - depuis < (lots.empty() ? 5000u : 9000u)) return true;
            phase = Oter, depuis = m, passe = 0;
        }
        if (phase == Oter) {      // d'abord ce qui doit partir : une pièce n'est pas acceptée là où une autre tient encore
            if (trop && g_oter && passe < 3) {
                if (m - depuis >= ULONGLONG(passe) * 200) {
                    passe++;
                    for (const Piece& p : a) if (std::find(veut.begin(), veut.end(), p) == veut.end()) oter(e, p.objet);
                }
                return true;
            }
            if (trop && m - depuis < 700) return true;
            int place = LISTE - 1 - liste(e);
            for (Neuve& n : neuves) if (n.la && !n.posee && place-- > 0) n.posee = true, mettre(e, n.k, true);
            phase = Mettre, depuis = m;
            return true;
        }
        const bool reste = std::any_of(neuves.begin(), neuves.end(), [](const Neuve& n) { return n.la && !n.posee; });
        if (manque > inconnues && m - depuis < (reste || presse ? 400u : 1500u)) return true;
        if (reste && tasser()) return phase = Oter, passe = 0, depuis = m, true;  // la suite, sa liste vidée
        if (presse && !repris) {  // il en a perdu qu'il portait déjà : une fois de plus, pour celles-là
            const int neuvesAbsentes = int(std::count_if(neuves.begin(), neuves.end(), [&](const Neuve& n) { return std::find(a.begin(), a.end(), n.p) == a.end(); }));
            if (manque - inconnues - neuvesAbsentes > 0) return repris = true, phase = Demander, true;
        }
        return fini();
    }
    bool occupe() const { return phase != Rien; }
    /// Pourquoi il lui en manque : le jeu n'en connaît pas le lot, ne l'a pas chargée à temps, ou la refuse.
    void motifs(int (&k)[3]) const {
        k[0] += inconnues;
        const std::vector<Piece> a = pieces(e);
        for (const Neuve& n : neuves) if (std::find(a.begin(), a.end(), n.p) == a.end()) k[n.la ? 2 : 1]++;
    }
    /// Celles qu'il n'a pas : l'article, et ce qu'il en est.
    std::wstring dire() const {
        const std::vector<Piece> a = pieces(e);
        std::wstring s;
        wchar_t t[48];
        for (const Piece& p : veut)
            if (std::find(a.begin(), a.end(), p) == a.end()) {
                const auto n = std::find_if(neuves.begin(), neuves.end(), [&](const Neuve& q) { return q.p == p; });
                swprintf(t, 48, L"%ls%08x %ls", s.empty() ? L"" : L", ", p.objet, n == neuves.end() ? L"inconnue" : n->la ? L"refusée" : L"pas chargée"), s += t;
            }
        return s;
    }
};

// ---------------------------------------------------------------- le catalogue du jeu
// Un passant du jeu porte une tenue du catalogue de son modèle (outfit_00, outfit_01...) : une seule ligne dans sa liste, une seule place, quel que soit le nombre
// de pièces. Jusqu'à la 1.41.0, la relecture remettait les pièces une à une : 20 à 50 places par personne, la réserve du jeu débordait, et des gens restaient à
// moitié nus. Une prise ne dit que les pièces : on cherche donc quelle tenue les donne, en les essayant sur le premier de chaque modèle, avant
// qu'il se voie, et on le retient d'une partie à l'autre. Le reste, s'il y en a, est mis pièce par pièce comme avant.
struct Catalogue {
    struct Tenue { uint32_t nom; std::vector<Piece> pieces; };  // sans pièce : ce modèle n'a pas cette tenue
    std::vector<Tenue> tenues;
    bool occupe = false;
};
inline std::unordered_map<uint64_t, Catalogue> g_catalogues;
inline std::wstring g_catalogueFichier;
inline int g_cataloguees = 0, g_exactes = 0, g_essayees = 0;
constexpr int TENUES_MAX = 100, POLICE_MAX = 16;
/// Les policiers ont les leurs : cop1, cop2, cop3 pour les hommes, cop4 pour les femmes.
inline uint32_t nomTenue(int n, const char* forme = "outfit_%02d") {
    char c[16];
    uint32_t h = 0;
    snprintf(c, sizeof c, forme, n);
    for (const char* q = c; *q; q++) h += uint8_t(*q), h += h << 10, h ^= h >> 6;
    return h += h << 3, h ^= h >> 11, h += h << 15, h;
}
/// Le fichier : pour chaque tenue essayée, le modèle, son nom, le nombre de pièces, puis les pièces.
inline void lireCatalogue(const std::wstring& fichier) {
    g_catalogueFichier = fichier, g_catalogues.clear();
    std::ifstream f(std::filesystem::path(fichier), std::ios::binary);
    char tete[8]{};
    if (!f.read(tete, 8) || memcmp(tete, "VCTENUE2", 8)) {  // absent, ou d'une version d'avant : on repart de rien
        f.close(), DeleteFileW(fichier.c_str());
        return;
    }
    for (uint64_t modele; f.read(reinterpret_cast<char*>(&modele), 8);) {
        uint32_t nom = 0, n = 0;
        if (!f.read(reinterpret_cast<char*>(&nom), 4) || !f.read(reinterpret_cast<char*>(&n), 4) || !n || n > 200) break;
        Catalogue::Tenue t{nom, std::vector<Piece>(n)};
        if (!f.read(reinterpret_cast<char*>(t.pieces.data()), std::streamsize(n * sizeof(Piece)))) break;
        g_catalogues[modele].tenues.push_back(std::move(t));
    }
}
inline void noterCatalogue(uint64_t modele, const Catalogue::Tenue& t) {
    if (g_catalogueFichier.empty()) return;
    const std::filesystem::path q(g_catalogueFichier);
    std::error_code e;
    const bool neuf = !std::filesystem::exists(q, e);
    std::ofstream f(q, std::ios::binary | std::ios::app);
    const uint32_t n = uint32_t(t.pieces.size());
    if (neuf) f.write("VCTENUE2", 8);
    f.write(reinterpret_cast<const char*>(&modele), 8), f.write(reinterpret_cast<const char*>(&t.nom), 4), f.write(reinterpret_cast<const char*>(&n), 4);
    f.write(reinterpret_cast<const char*>(t.pieces.data()), std::streamsize(n * sizeof(Piece)));
}
/// Le catalogue donne exactement ce qu'il portait : ça se met d'un coup, et ça ne tient qu'une place.
inline bool connue(uint64_t modele, const std::vector<Piece>& veut) {
    const auto c = g_catalogues.find(modele);
    return c != g_catalogues.end() && std::any_of(c->second.tenues.begin(), c->second.tenues.end(), [&](const Catalogue::Tenue& t) {
        return !t.pieces.empty() && !Habilleur::absentes(veut, t.pieces) && !Habilleur::absentes(t.pieces, veut);
    });
}
/// Dans son propre fil du script, juste après sa naissance : lui mettre la tenue du catalogue la plus proche de VEUT. ENCORE : faux, on abandonne. Rend ce qu'il
/// reste à changer, ou -1 si le catalogue n'a rien donné. NOM : celui que dit la prise (0 : elle est d'avant la 0.5.4) ; VU : il est à l'image, on n'essaie que lui.
template <class F>
int cataloguer(const Entite& e, uint64_t modele, const std::vector<Piece>& veut, uint32_t nom, bool vu, F encore) {
    Cle ne;
    if (veut.empty() || !pret() || !g_la || !g_vouloir) return -1;
    if (const auto n = g_nes.find(modele); n != g_nes.end()) ne = n->second;  // le lot du modèle : lui a pu déjà être habillé pièce par pièce
    else if (liste(e, &ne, 1) != 1 || ne.k[8] == 3) return -1;
    auto ecart = [&](const std::vector<Piece>& a) { return Habilleur::absentes(veut, a) + Habilleur::absentes(a, veut); };
    auto cleDe = [&](uint32_t nom, uint8_t* k) { memset(k, 0, 16), memcpy(k, ne.k, 12), memcpy(k, &nom, 4); };
    auto meilleure = [&](int& reste) -> const Catalogue::Tenue* {
        const Catalogue::Tenue* m = nullptr;
        reste = 1 << 30;
        for (const auto& t : g_catalogues[modele].tenues)
            if (!t.pieces.empty()) if (const int x = ecart(t.pieces); x < reste) reste = x, m = &t;
        return m;
    };
    auto enScene = [&] { return corps(e) != nullptr && encore(); };
    int reste = 0;
    meilleure(reste);
    // Un seul à la fois cherche pour son modèle : les autres profitent de ce qu'il trouve.
    for (const ULONGLONG de = GetTickCount64(); reste && g_catalogues[modele].occupe && GetTickCount64() - de < 12000; meilleure(reste)) {
        vh::scriptWait(0);
        if (!enScene()) return -1;
    }
    if (reste && !g_catalogues[modele].occupe) {
        g_catalogues[modele].occupe = true;
        struct Essai { alignas(16) uint8_t k[16]; uint32_t nom; bool demandee; };
        std::vector<uint32_t> noms;
        if (nom) noms.push_back(nom);
        if (!vu) {
            bool commun = false;  // né avec une tenue « outfit » : son modèle n'en a pas d'autres
            for (int n = 0; n < TENUES_MAX && !commun; n++) commun = !memcmp(ne.k, std::array{nomTenue(n)}.data(), 4);
            for (int n = 1; n <= POLICE_MAX && !commun; n++) noms.push_back(nomTenue(n, "cop%d"));
            for (int n = 0; n < TENUES_MAX; n++) noms.push_back(nomTenue(n));
        }
        const int combien = int(noms.size());
        for (int n = 0; n < combien && reste && enScene();) {
            Essai lot[8];
            int m = 0;
            for (; n < combien && m < 8; n++) {
                Essai& x = lot[m];
                x.nom = noms[size_t(n)];
                const auto& deja = g_catalogues[modele].tenues;
                if (std::any_of(deja.begin(), deja.end(), [&](const auto& t) { return t.nom == x.nom; })) continue;
                cleDe(x.nom, x.k);
                x.demandee = la(x.k) != 1 && vouloir(x.k);
                if (x.demandee || la(x.k) == 1) m++;
                else g_catalogues[modele].tenues.push_back({x.nom, {}});  // retenu pour cette partie seulement : le jeu a pu refuser faute de place
            }
            for (const ULONGLONG de = GetTickCount64(); GetTickCount64() - de < 2000 && enScene() && std::any_of(lot, lot + m, [](const Essai& x) { return la(x.k) != 1; });) vh::scriptWait(0);
            for (int j = 0; j < m; j++) {
                if (reste && enScene() && la(lot[j].k) == 1) {
                    const std::vector<Piece> avant = pieces(e);
                    std::vector<Piece> a = avant, b;
                    if (mettre(e, lot[j].k, false)) {
                        for (const ULONGLONG de = GetTickCount64(); GetTickCount64() - de < 400 && enScene();) {  // en place : elle a changé, et ne change plus
                            vh::scriptWait(0);
                            b = std::exchange(a, pieces(e));
                            if (!a.empty() && !(a == avant) && a == b) break;
                        }
                        if (enScene() && !a.empty() && !(a == avant)) {
                            g_essayees++, g_catalogues[modele].tenues.push_back({lot[j].nom, a}), noterCatalogue(modele, g_catalogues[modele].tenues.back());
                            meilleure(reste);
                        }
                    }
                }
                if (lot[j].demandee) plusVouloir(lot[j].k);
            }
        }
        g_catalogues[modele].occupe = false;
    }
    const Catalogue::Tenue* t = enScene() ? meilleure(reste) : nullptr;
    if (!t) return -1;
    const std::vector<Piece> cible = t->pieces;
    alignas(16) uint8_t k[16];
    cleDe(t->nom, k);
    if (ecart(pieces(e)) > reste) {
        const bool demandee = la(k) != 1 && vouloir(k);
        for (const ULONGLONG de = GetTickCount64(); la(k) != 1 && GetTickCount64() - de < 2000 && enScene();) vh::scriptWait(0);
        if (enScene() && mettre(e, k, false)) {
            quitter(e);
            for (const ULONGLONG de = GetTickCount64(); GetTickCount64() - de < 600 && enScene() && (Habilleur::absentes(cible, pieces(e)) || Habilleur::absentes(pieces(e), cible));) vh::scriptWait(0);
        }
        if (demandee) plusVouloir(k);
        if (!enScene()) return -1;
    }
    const int x = ecart(pieces(e));
    return g_cataloguees++, g_exactes += !x, x;
}
}  // namespace allure
