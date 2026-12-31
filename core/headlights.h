// Les phares et les néons des véhicules.
//
// Chaque véhicule du jeu a une liste de lumières, rangées par groupes : phares, pleins phares, néons, clignotants, habitacle… Le jeu garde un bit
// par groupe allumé, un autre par groupe qu'un script tient (plus personne d'autre ne peut y toucher), et une de ses fonctions en allume ou en
// éteint un. Les fonctions des scripts n'en donnent que quelques-uns à régler, et aucun
// à lire. On part donc de l'une d'elles, SET_VEHICLE_FULLBEAM : son code dit où est la liste d'un véhicule, et ce qui règle un groupe. Il est lu
// et vérifié octet par octet ; un jeu mis à jour donne « introuvable », et les phares restent comme le jeu les met.
#pragma once
#include "engine.h"
#include "transforms.h"

#include <algorithm>
#include <atomic>
#include <vector>

namespace feux {
enum : int { Phares = 1, Pleins = 2, Neons = 4, Arriere = 8, Tous = 0x3FFF, Gyrophares = 0x4000 };  // les gyrophares ne sont pas de ces groupes : le jeu les fait tourner lui-même (playback.h)
constexpr uint32_t PLEINS = 0xE3A0BAC9;
/// Ceux que l'on garde, un bit chacun, dans cet ordre : phares, pleins phares, néons, feux arrière, les deux clignotants, le feu du milieu ; puis
/// ceux que l'on a vus allumés dans la rue sans savoir les nommer : rejoués comme ils étaient. Le bit du jeu dépend de l'ordre où il les charge.
constexpr int NB = 14;
constexpr uint32_t NOMS[NB]{0xC6A2C4F2, PLEINS, 0x7A890C87, 0x82C20DEF, 0xF9C8D7FC, 0xE91D4563, 0x9A7EC23C, 0xE6B80C40, 0x3A6B40DB, 0x3EDD8F5C, 0x6D5BC0DC, 0x964DEABD, 0x5CFA68C9, 0x67E6FF13};
constexpr size_t ALLUMES = 0x20, TENUS = 0x28;

using ListeFn = uint8_t* (*)(uint32_t);
struct alignas(16) Suite { uint8_t vide[0x70]{}; };  // ce qu'il faudrait faire ensuite : rien
using ReglerFn = void (*)(uint8_t*, const uint32_t*, uint8_t, int, uint32_t, uint32_t, Suite*);
using RangFn = uint32_t (*)(uint32_t);
inline ListeFn g_liste;
using RefaireFn = void (*)(uint8_t*);
inline RefaireFn g_refaire;    // refait les lumières d'un véhicule d'après ses pièces ; nul : introuvable
inline std::atomic<int> g_refaits{0};
inline uint32_t g_rang[NB]{};  // le bit de chacun
inline RangFn g_rangDe;
inline ReglerFn g_regler;
inline std::atomic<int> g_etat{0};  // 0 pas encore cherché, 1 prêt, -1 introuvable
inline std::atomic<int> g_fautes{0};

/// Le jeu compte les dégâts de chaque élément d'un véhicule que l'on peut casser : vitres, portières, optiques… 0x20 octets chacun : sa définition, un
/// réglage à lui s'il en a un, ses dégâts ; à la limite, il est cassé. Des fonctions de script les lisent et les règlent.
constexpr uint64_t LIRE_DEGATS = 0x3AF90116C7183177, REGLER_DEGATS = 0x7D6D6C67FD875D32;
constexpr uint32_t OPTIQUE = 0x6897F5C3;  // le genre d'élément des verres de phares et de feux
using ElementsFn = const uint8_t* (*)(uint32_t);
inline ElementsFn g_elements;  // ceux d'un véhicule, d'après son numéro ; nul : introuvable
inline ElementsFn trouverElements() {
    uint8_t t[0x60];
    uint8_t* f = moteur::fonction(LIRE_DEGATS);
    if (!f || !vh::memRead || !vh::memRead(f, t, 0x32) || !moteur::pareil(t, "56 57 48 83 EC 38 83 79 10 00 48 89 CE 78 ?? 48 8D 3D ?? ?? ?? ?? 48 89 F9 E8 ?? ?? ?? ?? 48 8B 06 48 8D 4C 24 20 C5 F8 10 00 8B 50 10 C5 F8 29 01 E8")) return nullptr;
    f = moteur::cible(f + 0x31, 5, 1);
    if (!vh::memRead(f, t, 0x5C) || !moteur::pareil(t, "56 48 83 EC 40 C5 F8 29 74 24 30 48 8B 01 48 8B 49 08 48 89 44 24 20 48 89 4C 24 28 48 85 C0 74 ?? 48 8D 4C 24 20 89 D6 E8 ?? ?? ?? ?? C5 C8 57 F6 48 85 C0 74 ?? 8B 88 9C 00 00 00 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 8B 88 4C 01 00 00 48 8B 90 50 01 00 00")) return nullptr;
    return reinterpret_cast<ElementsFn>(moteur::cible(f + 0x3C, 5, 1));
}

/// La fonction du jeu qui refait les lumières d'après les pièces : rien n'y mène depuis celles des scripts, on la cherche donc dans tout son
/// code, une fois (une cinquantaine de millisecondes, hors des images). Elle doit y être seule.
inline RefaireFn trouverRefaire() {
    static const uint8_t tete[]{0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x41, 0x08, 0x48, 0x89, 0xCE};
    uint8_t* la = nullptr;
    if (!moteur::image()) return nullptr;
    __try {
        uint8_t* b = moteur::g_base;
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
        const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
        for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
            if (!(s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) || s[i].Misc.VirtualSize < 0x100) continue;
            uint8_t *p = b + s[i].VirtualAddress, *fin = p + s[i].Misc.VirtualSize - 0x80;
            for (; p < fin; p += 16)  // le jeu range ses fonctions toutes les seize adresses
                if (!memcmp(p, tete, sizeof tete) && moteur::pareil(p + 16, "48 83 E0 F0 8B 88 9C 00 00 00 E8 ?? ?? ?? ?? 8B B8 ?? ?? 00 00 48 85 FF 74 26 48 8B 98 ?? ?? 00 00 48 C1 E7 03 45 31 F6 4A 8B 14 33 48 89 F1 45 31 C0 E8 ?? ?? ?? ?? 49 83 C6 08 4C 39 F7 75 E8 48 89 F1 E8 ?? ?? ?? ?? 48 89 F1 B2 01 E8")) {
                    if (la) return nullptr;
                    la = p;
                }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
    return reinterpret_cast<RefaireFn>(la);
}
inline bool chercher() {
    if (g_etat) return g_etat > 0;
    g_etat = -1;
    uint8_t t[0xC0];
    auto lire = [&](const uint8_t* a, size_t n) { return vh::memRead && vh::memRead(a, t, n); };
    uint8_t* f = moteur::fonction(0x9408EC238C9C66B2);  // SET_VEHICLE_FULLBEAM
    if (!f || !lire(f, 0x30) || !moteur::pareil(t, "56 57 48 83 EC 38 83 79 10 00 48 89 CE 78 39 48 8D 3D ?? ?? ?? ?? 48 89 F9 E8 ?? ?? ?? ?? 48 8B 06 48 8D 4C 24 20 C5 F8 10 00 83 78 10 00 0F 95")) return false;
    if (!lire(f + 0x30, 8) || !moteur::pareil(t, "C2 C5 F8 29 01 E8")) return false;
    f = moteur::cible(f + 0x35, 5, 1);
    if (!lire(f, 0x3B) || !moteur::pareil(t, "53 48 83 EC 30 48 8B 01 48 8B 49 08 48 89 44 24 20 48 89 4C 24 28 48 85 C0 74 20 48 8D 4C 24 20 89 D3 E8 ?? ?? ?? ?? 48 85 C0 74 0F 48 89 C1 89 DA 48 83 C4 30 5B E9")) return false;
    f = moteur::cible(f + 0x36, 5, 1);
    if (!lire(f, 0x54) || !moteur::pareil(t, "53 48 81 EC A0 00 00 00 8B 89 9C 00 00 00 89 D3 E8 ?? ?? ?? ?? 48 85 C0 74 3A 48 8D 4C 24 38 C5 F8 57 C0 48 8D 15 ?? ?? ?? ?? 41 B0 04 41 89 D9 C5 F8 11 41 50 48 C7 41 60 00 00 00 00 48 89 4C 24 30 31 C9 89 4C 24 28 89 4C 24 20 48 89 C1 E8")) return false;
    uint8_t *liste = moteur::cible(f + 0x10, 5, 1), *nom = moteur::cible(f + 0x23, 7, 3), *regler = moteur::cible(f + 0x4F, 5, 1);
    uint32_t n = 0;
    if (!vh::memRead(nom, &n, 4) || n != PLEINS || !lire(liste, 0x20) || !moteur::pareil(t, "89 C8 25 00 00 3E 00 3D 00 00 04 00 75 ?? 81 E1 FF FF 01 00")) return false;
    // Le rang d'un groupe d'après son nom : la fonction qui règle le demande à une autre, tout au début.
    if (!lire(regler + 0x98, 5) || t[0] != 0xE8) return false;
    uint8_t* suite = moteur::cible(regler + 0x98, 5, 1);
    if (!lire(suite, 0x3F) || !moteur::pareil(t, "41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC ?? ?? 00 00 44 8B 32") || !moteur::pareil(t + 0x31, "E8 ?? ?? ?? ?? 83 F8 3F 0F 87")) return false;
    const auto rang = reinterpret_cast<RangFn>(moteur::cible(suite + 0x31, 5, 1));
    g_rangDe = rang;
    for (int i = 0; i < NB; i++) if ((g_rang[i] = rang(NOMS[i])) > 62) return false;
    g_liste = reinterpret_cast<ListeFn>(liste), g_regler = reinterpret_cast<ReglerFn>(regler);
    g_refaire = trouverRefaire(), g_elements = trouverElements();
    g_etat = 1;
    return true;
}
/// Tout ce que l'on cherche est là ; sinon, une nouvelle recherche : au lancement, le code du jeu n'est pas encore tout en place.
inline bool complet() { return g_etat > 0 && g_refaire && g_elements; }
inline void rechercher() {
    if (g_etat <= 0) g_etat = 0, chercher();
    else {
        if (!g_refaire) g_refaire = trouverRefaire();
        if (!g_elements) g_elements = trouverElements();
    }
}
inline uint8_t* liste(const Entite& e) {
    if (g_etat <= 0 || !place::g_resoudre) return nullptr;
    const uint8_t* v = place::g_resoudre(&e);
    return v && v[0x30] == 2 ? g_liste(*reinterpret_cast<const uint32_t*>(v + 0x9C)) : nullptr;
}
/// Les groupes allumés, un bit chacun ; -1 : on ne sait pas.
inline int64_t groupes(const Entite& e) {
    __try {
        const uint8_t* l = liste(e);
        return l ? int64_t(*reinterpret_cast<const uint64_t*>(l + ALLUMES) & ~(1ull << 63)) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, -1;
    }
}
/// Les groupes de NOMS, un bit chacun ; -1 : on ne sait pas.
inline int lire(const Entite& e) {
    const int64_t g = groupes(e);
    if (g < 0) return -1;
    int r = 0;
    for (int i = 0; i < NB; i++) r |= int(g >> g_rang[i] & 1) << i;
    return r;
}
/// Ceux de NOMS qu'il a vraiment, d'après la liste de ses lumières (0x28 octets chacune, son groupe au bout d'un pointeur).
inline int possede(const Entite& e) {
    __try {
        const uint8_t* l = liste(e);
        if (!l) return -1;
        const uint32_t n = *reinterpret_cast<const uint32_t*>(l + 0x6C);
        const uint8_t* q = *reinterpret_cast<uint8_t* const*>(l + 0x70);
        int r = 0;
        for (uint32_t i = 0; q && i < n && i < 128; i++) {
            const uint8_t* g = *reinterpret_cast<uint8_t* const*>(q + i * 0x28 + 8);
            for (int k = 0; g && k < NB; k++) if (*reinterpret_cast<const uint32_t*>(g + 0x10) == NOMS[k]) r |= 1 << k;
        }
        return r;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, -1;
    }
}
/// Les groupes de sa rampe : le jeu en allume plusieurs dès que ses gyrophares tournent. Une voiture créée fait sa liste de lumières avant que ses pièces soient
/// montées : sans la rampe, la sirène était « allumée » et rien ne brillait (vu : une berline de police dont la prise s'ouvrait gyrophares en marche).
inline bool rampeEteinte(const Entite& e) {
    static uint64_t bits = 0;
    const int64_t g = groupes(e);
    if (g < 0) return false;
    if (!bits) for (const uint32_t h : {0x27C96086u, 0x4033CB99u, 0x1CA77D2Du}) if (const uint32_t r = g_rangDe(h); r < 63) bits |= 1ull << r;
    return bits && !(uint64_t(g) & bits);
}
/// Labo : la liste telle quelle, et le nom de chaque groupe qu'elle contient.
inline int brutSansGarde(const Entite& e, char* o, size_t t) {
    __try {
        const uint8_t* l = liste(e);
        if (!l) return 0;
        int n = snprintf(o, t, " ; allumes %llx tenus %llx etat %08x", *reinterpret_cast<const unsigned long long*>(l + ALLUMES), *reinterpret_cast<const unsigned long long*>(l + TENUS), *reinterpret_cast<const uint32_t*>(l + 0x60));
        const uint32_t c = *reinterpret_cast<const uint32_t*>(l + 0x6C);
        const uint8_t* q = *reinterpret_cast<uint8_t* const*>(l + 0x70);
        uint64_t vus = 0;
        for (uint32_t i = 0; q && i < c && i < 128; i++) {
            const uint8_t* g = *reinterpret_cast<uint8_t* const*>(q + i * 0x28 + 8);
            const uint32_t h = g ? *reinterpret_cast<const uint32_t*>(g + 0x10) : 0, r = h ? g_rangDe(h) : 64;
            if (r < 63 && !(vus >> r & 1)) vus |= 1ull << r, n += snprintf(o + n, t - n, " %u:%08x", r, h);
        }
        return n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
inline std::string brut(const Entite& e) { char o[1600]{}; brutSansGarde(e, o, sizeof o); return o; }
/// VEUT : les bits voulus. Ils restent tenus : ni la nuit ni un conducteur ne les changent. Fil du script.
inline bool regler(const Entite& e, int veut) {
    __try {
        uint8_t* l = liste(e);
        if (!l) return false;
        uint64_t &la = *reinterpret_cast<uint64_t*>(l + ALLUMES), &tenus = *reinterpret_cast<uint64_t*>(l + TENUS);
        for (int i = 0; i < NB; i++) {
            const uint64_t bit = 1ull << g_rang[i];
            const bool oui = veut >> i & 1;
            tenus &= ~bit;
            if (((la & bit) != 0) != oui) {
                Suite s;
                g_regler(l, &NOMS[i], 4, oui, 0, 0, &s);
            }
            tenus |= bit;
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, false;
    }
}
struct Optique { uint32_t cle; float limite; bool cassee; };
constexpr int MAX_OPTIQUES = 64;
/// Sous garde. Les verres de ses lumières : le nom de chacun, le même pour deux voitures d'un modèle, et s'il est cassé.
inline int optiquesSansGarde(const uint8_t* c, Optique* o) {
    const uint32_t n = *reinterpret_cast<const uint32_t*>(c + 0x14C);
    const uint8_t* q = *reinterpret_cast<const uint8_t* const*>(c + 0x150);
    int r = 0;
    for (uint32_t i = 0; q && i < n && i < 512 && r < MAX_OPTIQUES; i++, q += 0x20) {
        const uint8_t *d = *reinterpret_cast<const uint8_t* const*>(q), *l = *reinterpret_cast<const uint8_t* const*>(q + 8);
        if (!d) continue;
        if (!l) l = *reinterpret_cast<const uint8_t* const*>(d + 0x10) + 8;
        const uint8_t* genres = *reinterpret_cast<const uint8_t* const*>(*reinterpret_cast<const uint8_t* const*>(d + 8) + 0x30);
        if (*reinterpret_cast<const uint32_t*>(genres + size_t(*reinterpret_cast<const uint32_t*>(l + 4)) * 0x18) != OPTIQUE) continue;
        const float limite = *reinterpret_cast<const float*>(l);
        o[r++] = {*reinterpret_cast<const uint32_t*>(d), limite, *reinterpret_cast<const float*>(q + 0x10) >= limite};
    }
    return r;
}
inline int optiques(const Entite& e, Optique* o) {
    __try {
        const uint8_t* v = g_elements && place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        const uint8_t* c = v && v[0x30] == 2 ? g_elements(*reinterpret_cast<const uint32_t*>(v + 0x9C)) : nullptr;
        return c ? optiquesSansGarde(c, o) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, -1;
    }
}
/// Le jeu note sur sa liste de lumières qu'une optique est cassée (0x80000), ou toutes (0x40000) : la plupart des voitures n'ont rien, et ça se lit vite.
inline int entamee(const Entite& e) {
    __try {
        const uint8_t* l = g_elements ? liste(e) : nullptr;
        return l ? (*reinterpret_cast<const uint32_t*>(l + 0x60) & 0xC0000) != 0 : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, -1;
    }
}
/// Celles qui sont cassées, dans l'ordre de leurs noms. Faux : on ne sait pas.
inline bool cassees(const Entite& e, std::vector<uint32_t>& v) {
    Optique o[MAX_OPTIQUES];
    const int la = entamee(e), n = la > 0 ? optiques(e, o) : la;
    if (n < 0) return false;
    v.clear();
    for (int i = 0; i < n; i++) if (o[i].cassee) v.push_back(o[i].cle);
    std::sort(v.begin(), v.end());
    return true;
}
/// Casse celles-là, si elles sont encore entières. Les réparer : SET_VEHICLE_FIXED, il n'y a rien d'autre. Fil du script.
inline int briser(const Entite& e, const std::vector<uint32_t>& v) {
    Optique o[MAX_OPTIQUES];
    int r = 0;
    for (int i = 0, n = v.empty() ? 0 : optiques(e, o); i < n; i++)
        if (!o[i].cassee && std::binary_search(v.begin(), v.end(), o[i].cle)) vh::appel(REGLER_DEGATS, e, int(o[i].cle), o[i].limite, false, false, Entite{}, 0), r++;
    return r;
}
/// Une voiture que l'on vient de créer n'a parfois aucune de ses lumières, ou pas toutes : ses pièces n'étaient pas encore chargées, et le jeu n'y
/// revient pas (vu, une fois sur trois quand le clip se rouvre aussitôt). Il les refait ici ; celles qui y sont déjà restent.
inline bool refaire(const Entite& e) {
    __try {
        uint8_t* l = g_refaire ? liste(e) : nullptr;
        if (!l) return false;
        g_refaire(l);
        return g_refaits++, true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, false;
    }
}
/// Labo : un groupe d'après son nom.
inline bool reglerGroupe(const Entite& e, uint32_t nom, bool oui) {
    __try {
        uint8_t* l = liste(e);
        const uint32_t r = l ? g_rangDe(nom) : 64;
        if (r > 62) return false;
        Suite s;
        *reinterpret_cast<uint64_t*>(l + TENUS) &= ~(1ull << r);
        g_regler(l, &nom, 4, oui, 0, 0, &s);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return g_fautes++, false;
    }
}
/// Le jeu les règle à nouveau lui-même.
inline void lacher(const Entite& e) {
    __try {
        if (uint8_t* l = liste(e))
            for (const uint32_t r : g_rang) *reinterpret_cast<uint64_t*>(l + TENUS) &= ~(1ull << r);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
}  // namespace feux
