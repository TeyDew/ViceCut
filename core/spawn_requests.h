// Les demandes de création oubliées. Le jeu fait naître un véhicule, un personnage ou un objet par une « tâche », un objet de ses scripts. ViceHook la retient
// par une épingle, une place dans une table de 4 096, et la rend quand la tâche est finie. Mais il n'attend que 300 images : si le jeu répond après, ou répond
// qu'il ne peut pas, l'épingle reste pour toujours. Table pleine, le jeu s'arrête net (game+0x139B6A9). Compté dans
// le jeu : 130 abandons dans le journal de ViceHook, 130 tâches finies encore épinglées.
//
// Ici, une tâche de création finie depuis plus longtemps que ViceHook n'attend n'est plus à personne : son épingle est rendue, par la fonction du jeu. Celle qui
// court encore n'est pas touchée : rendue trop tôt, elle abîme la mémoire des scripts. Et s'il reste peu de places, plus rien n'est créé en attendant.
//
// Table (jeu 1.0.2.1) : bloc du fil + 0x1470 -> contexte ; + 0x17D0 son numéro ; + 0x1608 la table : + 0x00 la tête (les 16 bits du haut : places libres),
// + 0x08 les places (objet | 1 << 56), + 0x10 combien, + 0x14 leur taille, + 0x18 un bit par place prise. Tâche : + 0x00 sa sorte (+ 0x10 son nom), + 0x12 où
// elle en est (3 en cours, 5 finie, 7 en échec), + 0x28 ce qui est né.
#pragma once
#include "vicehook.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace epingles {
constexpr uint64_t TACHES[]{0x5A67CA801EB43EC7, 0xB160382E3F59FF92, 0x50C400F33D4A0D55, 0x8DD851918FCDCCA4};  // objet, véhicule, personnage, don d'un objet
constexpr int TABLE = 0x1608, PASSAGES = 400, RESERVE = 600;  // PASSAGES : plus que les 300 de ViceHook ; RESERVE : places toujours laissées au jeu
constexpr ULONGLONG ATTENTE = 12000;
using RendreFn = void(__fastcall*)(void*);
inline RendreFn g_rendre;
inline int g_case = -1, g_libres = -1, g_simulees = 0;  // g_libres : au dernier passage, -1 si on ne sait pas ; g_simulees : labo
inline long g_rendues = 0, g_fautes = 0, g_enVue = 0;
inline bool g_arret = false;
inline std::vector<Entite> g_nes;  // ce que les créations abandonnées ont fait naître, et que personne n'est venu chercher

struct Vue { uint64_t quoi = 0; Entite ne{}; ULONGLONG depuis = 0; long passage = 0; bool dite = false; };
inline std::vector<Vue> g_vues;
inline uint8_t* g_contexte;
inline long g_passages = 0;
inline ULONGLONG g_prochain = 0;

/// Hors du fil du jeu : la recherche est longue.
inline void chercher() {
    int n = 0;
    void* p = vh::patternFind ? vh::patternFind("41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE", &n) : nullptr;
    if (p && n == 1) g_rendre = reinterpret_cast<RendreFn>(p);
}
/// Sans passer par ViceHook, qui demande d'abord à Windows : plus d'une milliseconde à chaque fois.
template <class T>
T lu(const void* o, size_t d) {
    __try {
        return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(o) + d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return T{};
    }
}
/// Une table comme on la connaît ? Sinon, une autre version du jeu : on ne touche à rien.
inline bool saine(const uint8_t* c) {
    const uint8_t* t = c + TABLE;
    const auto n = lu<uint32_t>(t, 0x10);
    return n >= 256 && n <= 65535 && !(n & (n - 1)) && lu<uint32_t>(t, 0x14) == 8 && lu<uint64_t>(t, 0) >> 48 <= n && lu<uint64_t>(t, 8) && lu<uint64_t>(t, 0x18) &&
           lu<uint32_t>(c, 0x17D0) < 8;
}
/// Le contexte des scripts du jeu, sur ce fil. Le chargeur choisit la case du bloc : on la cherche une fois.
inline uint8_t* contexte() {
    auto de = [](int k) -> uint8_t* {
        auto b = lu<uint8_t*>(reinterpret_cast<void*>(__readgsqword(0x58)), size_t(k) * 8);
        auto c = b ? lu<uint8_t*>(b, 0x1470) : nullptr;
        return c && saine(c) ? c : nullptr;
    };
    if (g_case >= 0) return de(g_case);
    for (int k = 0; k < 64; k++)
        if (uint8_t* c = de(k)) return g_case = k, c;
    return nullptr;
}
/// Rend l'épingle de la place I. Fil du script.
inline bool rendre(uint32_t numero, int i) {
    alignas(16) uint32_t tenue[8]{0x80000000u | numero << 28 | uint32_t(i) << 4 | 2};
    __try {
        g_rendre(tenue);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// Ce que la place I retient, si c'est une tâche de création arrivée au bout ; sinon rien.
inline bool finie(const uint8_t* places, const uint32_t* prises, int i, uint64_t& quoi, Entite& ne) {
    __try {
        if (!(prises[i >> 5] >> (i & 31) & 1)) return false;
        const uint64_t v = reinterpret_cast<const uint64_t*>(places)[i];
        auto o = reinterpret_cast<const uint8_t*>(v & 0x00FFFFFFFFFFFFFF);
        if (v >> 56 != 1 || !o || uintptr_t(o) & 7) return false;
        const uint8_t etat = o[0x12];
        if (etat != 5 && etat != 7) return false;
        auto sorte = *reinterpret_cast<const uint8_t* const*>(o);
        if (uintptr_t(sorte) < 0x10000 || uintptr_t(sorte) >> 47 || uintptr_t(sorte) & 7) return false;
        const uint64_t nom = *reinterpret_cast<const uint64_t*>(sorte + 0x10);
        for (uint64_t t : TACHES)
            if (nom == t) return quoi = nom ^ etat, ne = *reinterpret_cast<const Entite*>(o + 0x28), true;
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
/// La même qu'au passage d'avant ? Une création que ViceHook attend encore est ramassée à l'image suivante : revue, celle-ci est à l'abandon.
inline bool revue(Vue& v, uint64_t quoi, const Entite& ne, ULONGLONG m) {
    if (v.quoi != quoi || !(v.ne == ne)) return v = {quoi, ne, m, g_passages, false}, false;
    if (v.dite || g_passages - v.passage < 3) return true;
    if (ne) {
        if (g_nes.size() >= 512) g_nes.erase(g_nes.begin());
        g_nes.push_back(ne);
    }
    return v.dite = true;
}
/// À chaque passage du script. Rend combien d'épingles viennent d'être rendues.
inline int tic() {
    g_passages++;
    const ULONGLONG m = GetTickCount64();
    if (!g_rendre || g_arret || m < g_prochain) return 0;
    uint8_t* c = contexte();
    g_prochain = m + (c ? 500 : 5000);
    if (!c) return g_libres = -1, 0;
    const uint8_t* t = c + TABLE;
    const int n = int(lu<uint32_t>(t, 0x10));
    if (c != g_contexte || int(g_vues.size()) != n) g_contexte = c, g_vues.assign(size_t(n), Vue{});
    const auto places = lu<const uint8_t*>(t, 8);
    const auto prises = lu<const uint32_t*>(t, 0x18);
    int rendues = 0;
    g_enVue = 0;
    for (int i = 0; i < n; i++) {
        Vue& v = g_vues[size_t(i)];
        uint64_t quoi = 0;
        Entite ne{};
        if (!finie(places, prises, i, quoi, ne)) { v.quoi = 0; continue; }
        if (!revue(v, quoi, ne, m)) continue;
        g_enVue++;
        if (m - v.depuis < ATTENTE || g_passages - v.passage < PASSAGES || rendues >= 64) continue;
        v.quoi = 0;
        if (!rendre(lu<uint32_t>(c, 0x17D0), i)) { if (++g_fautes >= 3) g_arret = true; break; }
        rendues++;
    }
    g_rendues += rendues;
    g_libres = std::max(0, int(lu<uint64_t>(t, 0) >> 48) - g_simulees);
    return rendues;
}
/// Trop peu de places pour demander encore quelqu'un au jeu, EN_COURS demandes étant déjà parties ?
inline bool serre(int enCours) { return g_libres >= 0 && g_libres - enCours < RESERVE; }
}  // namespace epingles
