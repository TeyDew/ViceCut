// Le code du jeu, lu sans passer par les scripts : retrouver une fonction du jeu (native) à son numéro, comme ViceHook
// le fait, pour savoir ce qu'elle touche. Lecture seule, depuis n'importe quel fil.
#pragma once
#include "vicehook.h"

#include <string>

namespace moteur {
inline uint8_t* g_base;
inline size_t g_taille;

inline bool image() {
    if (g_base) return true;
    if (!vh::getGameImage) return false;
    g_base = static_cast<uint8_t*>(vh::getGameImage(&g_taille));
    return g_base != nullptr;
}

/// Le numéro d'une fonction du jeu, lu dans son code : elle compare le nombre d'arguments (cmp dword [rcx+10h], 0) et
/// saute, s'il est négatif, vers un bloc qui charge son numéro (mov r64, imm64). Même lecture que ViceHook.
inline uint64_t numero(const uint8_t* f, uint32_t taille, const uint8_t* t0, const uint8_t* t1) {
    const uint32_t n = taille < 0x50 ? taille : 0x50;
    for (uint32_t o = 0; o + 4 <= n; o++) {
        if (f[o] != 0x83 || f[o + 1] != 0x79 || f[o + 2] != 0x10 || f[o + 3] != 0x00) continue;
        const uint8_t* c = nullptr;
        for (uint32_t k = o + 4; k < o + 16 && k + 6 <= taille; k++) {
            if (f[k] == 0x78) { c = f + k + 2 + static_cast<int8_t>(f[k + 1]); break; }
            if (f[k] == 0x0F && f[k + 1] == 0x88) { c = f + k + 6 + *reinterpret_cast<const int32_t*>(f + k + 2); break; }
        }
        if (!c || c < t0 || c + 24 > t1) return 0;
        for (int k = 0; k < 14; k++)
            if ((c[k] == 0x48 || c[k] == 0x49) && c[k + 1] >= 0xB8 && c[k + 1] <= 0xBF) return *reinterpret_cast<const uint64_t*>(c + k + 2);
        return 0;
    }
    return 0;
}

/// L'adresse de la fonction du jeu ID, ou null.
inline uint8_t* fonction(uint64_t id) {
    if (!image()) return nullptr;
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(g_base + reinterpret_cast<IMAGE_DOS_HEADER*>(g_base)->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    const uint8_t *t0 = nullptr, *t1 = nullptr;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (!memcmp(sec[i].Name, ".text", 6)) t0 = g_base + sec[i].VirtualAddress, t1 = t0 + sec[i].Misc.VirtualSize;
    if (!t0) return nullptr;
    auto& d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    auto f = reinterpret_cast<RUNTIME_FUNCTION*>(g_base + d.VirtualAddress);
    uint8_t* trouve = nullptr;
    for (size_t i = 0, n = d.Size / sizeof(RUNTIME_FUNCTION); i < n; i++) {
        uint8_t *a = g_base + f[i].BeginAddress, *b = g_base + f[i].EndAddress;
        if (a < t0 || b > t1 || b - a < 0x10) continue;
        if (numero(a, uint32_t(b - a), t0, t1) == id) {
            if (trouve) return nullptr;  // deux : on ne choisit pas
            trouve = a;
        }
    }
    return trouve;
}

/// « game+0x1234 » pour une adresse dans l'image du jeu.
inline std::string nom(const void* p) {
    char b[40];
    auto a = static_cast<const uint8_t*>(p);
    if (image() && a >= g_base && a < g_base + g_taille) snprintf(b, sizeof b, "game+0x%llX", (unsigned long long)(a - g_base));
    else snprintf(b, sizeof b, "%p", p);
    return b;
}

/// N octets à l'adresse P, en hexadécimal (vide si la mémoire ne se lit pas).
inline std::string octets(const void* p, size_t n) {
    std::string r;
    uint8_t t[512];
    if (n > sizeof t || !vh::memRead || !vh::memRead(p, t, n)) return r;
    char h[4];
    for (size_t i = 0; i < n; i++) snprintf(h, sizeof h, "%02X", t[i]), r += h;
    return r;
}
}  // namespace moteur

// ---------------------------------------------------------------- la pause du jeu, et sa sortie de secours
// SET_GAME_PAUSED(vrai) pose deux octets du jeu et met en pause chaque script qui le permet, sauf celui qui la demande
// (ViceCut tourne dans celui-là, donc continue). SET_GAME_PAUSED(faux) fait l'inverse. Ici on retrouve ce que la reprise
// écrit, pour pouvoir la faire sans passer par un script si celui de ViceCut s'arrêtait pendant la pause. Tout est lu
// dans le code du jeu et vérifié octet par octet : un autre jeu (une mise à jour) donne simplement « introuvable ».
namespace moteur {
struct Pause {
    uint8_t *enPause = nullptr, *repris = nullptr;  // 1/0 en pause, 0/1 après une reprise
    uint8_t** fils = nullptr;                       // les scripts du jeu
    uint16_t* nombre = nullptr;
    uint32_t etat = 0, arrete = 0;                  // dans un script : son état (0 : libre) et son octet « en pause »
    bool pret = false;
    std::string pourquoi;
};
inline Pause g_pause;

/// Vrai quand les octets en P sont ceux du modèle (« ?? » : n'importe lequel).
inline bool pareil(const uint8_t* p, const char* modele) {
    for (; *modele; p++) {
        while (*modele == ' ') modele++;
        if (!*modele) break;
        if (modele[0] != '?') {
            unsigned v;
            if (sscanf_s(modele, "%2x", &v) != 1 || *p != v) return false;
        }
        modele += 2;
    }
    return true;
}
inline uint8_t* cible(uint8_t* instruction, int longueur, int ou) {  // adresse relative au pointeur d'instruction
    return instruction + longueur + *reinterpret_cast<int32_t*>(instruction + ou);
}

inline Pause& pause() {
    Pause& p = g_pause;
    if (p.pret || !p.pourquoi.empty()) return p;
    p.pourquoi = "introuvable";
    uint8_t* f = fonction(0xD74E21B50513F772);  // SET_GAME_PAUSED
    uint8_t t[64];
    auto lire = [&](const uint8_t* a, size_t n) { return vh::memRead && vh::memRead(a, t, n); };
    if (!f || !lire(f, 48) || !pareil(t, "56 57 48 83 EC 28 83 79 10 00 48 89 CE 78 ?? 48 8D 3D ?? ?? ?? ?? 48 89 F9 E8 ?? ?? ?? ?? 48 8B 06 83 38 00 0F 95 C1 E8"))
        return p.pourquoi = "SET_GAME_PAUSED n'est pas celle que ViceCut connaît", p;
    uint8_t* dedans = cible(f + 39, 5, 1);
    if (!lire(dedans, 64) || !pareil(t, "56 48 83 EC 30 84 C9 74 ?? E8") || !pareil(t + 0x2F, "E8 ?? ?? ?? ?? 90 48 83 C4 30 5E E9"))
        return p.pourquoi = "la pause du jeu n'est pas celle que ViceCut connaît", p;
    uint8_t *reprise = cible(dedans + 0x2F, 5, 1), *fils = cible(dedans + 0x3A, 5, 1);
    if (!lire(reprise, 15) || !pareil(t, "C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 01 C3"))
        return p.pourquoi = "la reprise du jeu n'est pas celle que ViceCut connaît", p;
    p.enPause = cible(reprise, 7, 2), p.repris = cible(reprise + 7, 7, 2);
    if (!lire(fils, 44) || !pareil(t, "0F B7 05 ?? ?? ?? ?? 48 85 C0 74 ?? 48 8B 0D ?? ?? ?? ?? 31 D2 4C 8B 04 D1 41 83 B8 ?? ?? ?? ?? 00 74 ?? 41 C6 80 ?? ?? ?? ?? 00"))
        return p.pourquoi = "la reprise des scripts n'est pas celle que ViceCut connaît", p;
    p.nombre = reinterpret_cast<uint16_t*>(cible(fils, 7, 3));
    p.fils = reinterpret_cast<uint8_t**>(cible(fils + 12, 7, 3));
    p.etat = *reinterpret_cast<uint32_t*>(t + 28), p.arrete = *reinterpret_cast<uint32_t*>(t + 38);
    p.pret = true, p.pourquoi.clear();
    return p;
}

/// Vrai quand le jeu est en pause (−1 : on ne sait pas).
inline int enPause() {
    Pause& p = pause();
    uint8_t v;
    return p.pret && vh::memRead(p.enPause, &v, 1) ? v : -1;
}

/// La reprise du jeu sans script, comme SET_GAME_PAUSED(faux) : pour le secours seulement. Le nombre de scripts repris.
inline int reprendre() {
    Pause& p = pause();
    if (!p.pret || !vh::memWrite) return -1;
    uint8_t zero = 0, un = 1;
    vh::memWrite(p.enPause, &zero, 1), vh::memWrite(p.repris, &un, 1);
    uint16_t n = 0;
    uint8_t* liste = nullptr;
    int repris = 0;
    if (!vh::memRead(p.nombre, &n, 2) || !vh::memRead(p.fils, &liste, 8) || !liste) return 0;
    for (int i = 0; i < n; i++) {
        uint8_t* f = nullptr;
        uint32_t etat = 0;
        if (vh::memRead(liste + 8 * i, &f, 8) && f && vh::memRead(f + p.etat, &etat, 4) && etat)
            repris += vh::memWrite(f + p.arrete, &zero, 1) ? 1 : 0;
    }
    return repris;
}

inline std::string decrirePause() {
    Pause& p = pause();
    if (!p.pret) return p.pourquoi;
    uint16_t n = 0;
    vh::memRead(p.nombre, &n, 2);
    char b[200];
    snprintf(b, sizeof b, "en pause %d (%s), repris %s, scripts %u (%s), état +0x%X, arrêté +0x%X", enPause(), nom(p.enPause).c_str(),
             nom(p.repris).c_str(), n, nom(p.fils).c_str(), p.etat, p.arrete);
    return b;
}
}  // namespace moteur
