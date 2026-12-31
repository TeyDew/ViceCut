// Quand le jeu met à jour les morceaux d'un véhicule, il dresse une liste où chacun dit combien il a de pièces, puis prend sur sa pile de quoi les noter
// toutes. Un morceau pas encore prêt garde un nombre jamais écrit, ce qui traînait en mémoire : 38 768 pièces, 4,3 Mo pris d'un coup sur
// une pile de 1 Mo, et le jeu tombe (« has overflowed its stack »). Une relecture recrée des centaines de voitures : c'est là que ça arrive.
// Ici, un nombre impossible devient zéro : le morceau attend le passage suivant. Actif tout le temps, c'est un défaut du jeu.
//
// Un morceau peut aussi venir d'un autre modèle que celui du véhicule (une pièce montée dessus), et sa fiche ne mener à aucune forme : sans doute un modèle
// déchargé. Le jeu la suit sans regarder et tombe (game+0xC54D8E, après un grand saut dans un clip). Ici, la mise à jour est laissée pour cette
// fois : l'objet garde les morceaux qu'il avait, et un objet tout neuf attend la suivante. Parfois le jeu n'aurait pas lu la fiche (liste
// inchangée) : seule se perd alors la mise à jour montré/caché de ce passage. Une fiche vidée par un autre fil juste après ce regard le ferait encore tomber.
#pragma once
#include "hooks.h"
#include "skeleton.h"

#include <atomic>
#include <cstdint>

namespace comptes {
#pragma pack(push, 1)
struct Morceau { uint8_t a[0x60]; uint16_t n; uint8_t b[6]; };  // 0x68 octets
struct Liste { uint32_t places, n; Morceau* m; };
#pragma pack(pop)
static_assert(sizeof(Morceau) == 0x68 && offsetof(Morceau, n) == 0x60 && offsetof(Liste, m) == 8);
constexpr uint16_t MAX = 4096;  // de quoi en prendre deux pareils sur la pile sans la remplir
constexpr size_t FICHE = 0x30, MODELE = 0x58, SIENS = 0x2C, LES_SIENS = 0x30;  // dans un morceau ; dans l'objet dessiné : combien il en a déjà, et où

using Fn = void(__fastcall*)(void*, void*, void*, void*, uint8_t, Liste*, uint8_t);
inline Fn g_vraie;
inline uint8_t* g_cible;
inline int g_crochet, g_etat = -1;
inline relais::Reprise g_reprise;
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_passes{0}, g_faux{0}, g_total{0};  // passages ; nombres impossibles depuis le dernier clip, puis depuis le chargement du mod
inline std::atomic<int> g_plus{0};                            // le plus grand nombre plausible vu
inline std::atomic<long> g_sansForme{0}, g_sansFormeTotal{0};
inline std::atomic<uint64_t> g_modele{0};                     // d'où venait le dernier (MODELE) ; 0 : inconnu

using SuiteFn = void(__fastcall*)(void*, const uint8_t*, uint64_t, uint32_t);  // pour une seconde liste, le jeu suit la même fiche
inline SuiteFn g_vraieSuite;
inline uint8_t* g_cibleSuite;
inline int g_crochetSuite;
inline relais::Reprise g_repriseSuite;

/// Une fiche mène à son contenu (+0x10), qui mène à la forme (+0x20). Pas de fiche du tout : ici, le jeu prend alors un autre chemin.
inline bool sansForme(const uint8_t* fiche) {
    if (!fiche) return false;
    const auto contenu = *reinterpret_cast<const uint8_t* const*>(fiche + 0x10);
    return !contenu || !*reinterpret_cast<const uint8_t* const*>(contenu + 0x20);
}
/// Un des morceaux que le jeu va suivre n'a-t-il plus de forme ? Sans liste nouvelle, il reprend ceux que l'objet a déjà.
inline bool perdu(const uint8_t* objet, const Liste* l) {
    __try {
        const uint32_t n = l ? l->n : objet ? *reinterpret_cast<const uint32_t*>(objet + SIENS) : 0;
        const auto siens = l || !n ? nullptr : *reinterpret_cast<const uint8_t* const* const*>(objet + LES_SIENS);
        if (n > 4096 || (n && !(l ? static_cast<const void*>(l->m) : siens))) return false;
        uint16_t pieces = 0;  // à zéro, le jeu s'arrête avant de suivre les fiches
        const uint8_t* vide = nullptr;
        for (uint32_t i = 0; i < n; i++) {
            const auto m = l ? l->m + i : reinterpret_cast<const Morceau*>(siens[i]);
            if (!m) continue;
            pieces = uint16_t(pieces + m->n);
            if (!vide && sansForme(*reinterpret_cast<const uint8_t* const*>(m->a + FICHE))) vide = m->a;
        }
        if (!vide || !pieces) return false;
        g_modele = *reinterpret_cast<const uint64_t*>(vide + MODELE);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return g_modele = 0, true; }
}

inline void nettoyer(Liste* l) {
    __try {
        if (!l || !l->m || l->n > 4096) return;
        for (uint32_t i = 0; i < l->n; i++) {
            uint16_t& n = l->m[i].n;
            if (n > MAX) n = 0, g_faux++, g_total++;
            else if (n > g_plus.load(std::memory_order_relaxed)) g_plus = n;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
inline void __fastcall passe(void* a, void* b, void* c, void* d, uint8_t e, Liste* l, uint8_t f) {
    g_dedans++, g_passes++;
    nettoyer(l);
    if (perdu(static_cast<const uint8_t*>(a), l)) g_sansForme++, g_sansFormeTotal++;
    else g_vraie(a, b, c, d, e, l, f);
    g_dedans--;
}
inline bool perdue(const uint8_t* fiche) {
    __try { return !fiche || !*reinterpret_cast<const uint8_t* const*>(fiche + 0x10); } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}
inline void __fastcall suite(void* ou, const uint8_t* fiche, uint64_t modele, uint32_t f) {
    g_dedans++;
    if (perdue(fiche)) g_modele = modele, g_sansForme++, g_sansFormeTotal++;
    else g_vraieSuite(ou, fiche, modele, f);
    g_dedans--;
}
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    if (!vh::patternFind) return false;
    int n = 0;
    g_cible = static_cast<uint8_t*>(relais::chercher("55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 03 00 00 48 8D AC 24 80 00 00 00 C5 79 7F 8D A0 02 00 00 C5 79 7F 85 90 02 00 00 "
                                                     "C5 F8 29 BD 80 02 00 00 C5 F8 29 B5 70 02 00 00 80 B9 87 00 00 00 00 4C 89 8D C0 01 00 00", &n));
    if (n != 1 || !g_cible) return false;
    g_vraie = reinterpret_cast<Fn>(g_cible);
    g_cibleSuite = static_cast<uint8_t*>(relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 68 4C 89 C7 49 89 D6 48 89 CB 4C 8D 44 24 38 BA 01 00 00 00 44 89 CE 48 89 F9 "
                                                          "49 C7 00 00 00 00 00 E8", &n));
    if (n != 1) g_cibleSuite = nullptr;
    g_vraieSuite = reinterpret_cast<SuiteFn>(g_cibleSuite);
    return g_etat = 1, true;
}
/// Fil du script.
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    auto detour = reinterpret_cast<void*>(&passe);
    auto vraie = reinterpret_cast<void**>(&g_vraie);
    g_crochet = vh::hookInstall(m, g_cible, detour, vraie, nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, detour, vraie, g_reprise)) g_crochet = squelette::REPRIS;
    if (g_cibleSuite && g_crochetSuite <= 0) {
        detour = reinterpret_cast<void*>(&suite), vraie = reinterpret_cast<void**>(&g_vraieSuite);
        g_crochetSuite = vh::hookInstall(m, g_cibleSuite, detour, vraie, nullptr, 0);
        if (g_crochetSuite <= 0 && relais::reprendre(g_cibleSuite, detour, vraie, g_repriseSuite)) g_crochetSuite = squelette::REPRIS;
    }
    return g_crochet > 0;
}
inline bool decrocher() {
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    if (g_crochetSuite > 0 && !relais::rendre(g_repriseSuite)) vh::hookRemove(g_crochetSuite);
    g_crochet = g_crochetSuite = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
}  // namespace comptes
