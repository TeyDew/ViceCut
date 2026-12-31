// Le DLSS en « Native » le temps d'un export : le jeu calcule tous les pixels de l'écran, rien n'est agrandi.
//
// tequila garde le mode choisi dans son menu (F10) dans un nombre : la part de l'écran calculée, 1 pour « native », 0,667 pour « quality ». À chaque image il
// le compare à celui dont il se sert (à côté, avec le genre d'agrandisseur au-dessus) ; s'ils diffèrent, le jeu refait ses images à la bonne taille. Écrire ce
// nombre suffit donc, exactement comme le menu ; son fichier de réglages n'est pas touché, et le choix du joueur revient après.
//
// On le trouve par ce que fait la fonction qui compare (tequila 0.6.0) :
//   mov rbx,[servi] ; test rdi,rdi ; je ; cmp rbx,-1 ; je ; call voulu() ; nop ; cmp rbx,rax ; je ; mov byte [rdi],1
// et par « voulu », qui lit le nombre. Version native (tequila 0.8.1) : la même comparaison, écrite autrement (voir chercherNatif). Absent ou différent : rien n'est changé, la page prévient comme avant.
#pragma once
#include <windows.h>

#include "launcher.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>

namespace natif {
inline volatile LONG* g_voulu;                 // un flottant ; -1 : celui du jeu
inline const volatile uint64_t* g_servi;       // le même en bas, le genre d'agrandisseur en haut
inline int g_etat;                             // 0 pas cherché, 1 trouvé, -1 absent
inline LONG g_avant;
inline bool g_mis;
inline std::mutex g_verrou;

inline bool plausible(LONG v) {
    float f;
    memcpy(&f, &v, 4);
    return v == -1 || (f >= 0.3f && f <= 1.0f);
}
/// Version native : la fonction qui compare appelle « voulu », prend un verrou, puis échange les deux nombres.
///   call voulu ; nop ; mov [rbp+18],eax ; mov [rbp+1C],dl ; mov cl,1 ; xor eax,eax ; lock cmpxchg [verrou],cl
///   … mov ecx,[rbp+18] ; movzx edx,[rbp+1C] ; mov esi,[servi] ; movzx ebx,[servi+4] (edi depuis la 0.8.3) ; mov [servi],ecx ; mov [servi+4],dl
/// et « voulu » finit par : lea rsi,[le nombre] ; mov eax,[rsi] ; add rsp,60 ; pop rsi ; ret
inline bool chercherNatif(const uint8_t* de, const uint8_t* fin) {
    const auto vers = [](const uint8_t* q, int n) { int32_t v; return memcpy(&v, q + n, 4), q + n + 4 + v; };
    const uint8_t* trouve = nullptr;
    for (const uint8_t* p = de; p + 0x90 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0xE8, size_t(fin - p - 0x90)));
        if (!p) break;
        if (memcmp(p + 5, "\x90\x89\x45\x18\x88\x55\x1C\xB1\x01\x31\xC0\xF0\x0F\xB0\x0D", 15)) continue;
        if (trouve) return false;
        trouve = p;
    }
    if (!trouve) return false;
    const uint8_t* servi = nullptr;
    for (const uint8_t* p = trouve + 24; p < trouve + 0x70; p++) {
        if (memcmp(p, "\x8B\x4D\x18\x0F\xB6\x55\x1C\x8B\x35", 9) || p[13] != 0x0F || p[14] != 0xB6 || (p[15] & 0xC7) != 0x05 || p[20] != 0x89 || p[21] != 0x0D || p[26] != 0x88 || p[27] != 0x15) continue;
        servi = vers(p, 9);
        if (vers(p, 16) != servi + 4 || vers(p, 22) != servi || vers(p, 28) != servi + 4) return false;
        break;
    }
    const uint8_t* f = vers(trouve, 1);
    if (!servi || f < de || f + 0x200 > fin) return false;
    for (const uint8_t* p = f; p < f + 0x180; p++) {
        if (memcmp(p, "\x48\x8D\x35", 3) || memcmp(p + 7, "\x8B\x06\x48\x83\xC4\x60\x5E\xC3", 8)) continue;
        g_servi = reinterpret_cast<const volatile uint64_t*>(servi), g_voulu = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(vers(p, 3)));
        return plausible(*g_voulu);
    }
    return false;
}
inline bool chercher(HMODULE module) {
    const auto* b = reinterpret_cast<const uint8_t*>(module);
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(e);
    const uint8_t *de = nullptr, *fin = nullptr;
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".text", 6)) de = b + s[i].VirtualAddress, fin = de + s[i].Misc.VirtualSize;
    if (!de) return false;
    const uint8_t* trouve = nullptr;
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x48, size_t(fin - p - 64)));
        if (!p) break;
        if (memcmp(p, "\x48\x8B\x1D", 3) || memcmp(p + 7, "\x48\x85\xFF\x74", 4) || memcmp(p + 12, "\x48\x83\xFB\xFF\x74", 5) || p[18] != 0xE8 ||
            memcmp(p + 23, "\x90\x48\x39\xC3\x74", 5) || memcmp(p + 29, "\xC6\x07\x01", 3)) continue;
        // La fonction existe en deux exemplaires : ils doivent parler du même nombre.
        const auto vers = [](const uint8_t* q, int n) { int32_t v; return memcpy(&v, q + n, 4), q + n + 4 + v; };
        if (trouve && (vers(trouve, 3) != vers(p, 3) || vers(trouve, 19) != vers(p, 19))) return false;
        trouve = p;
    }
    if (!trouve) return chercherNatif(de, fin);
    int32_t d, a;
    memcpy(&d, trouve + 3, 4), memcpy(&a, trouve + 19, 4);
    const uint8_t* f = trouve + 23 + a;
    if (f < de || f + 0x100 > fin) return false;
    for (const uint8_t* p = f; p < f + 0xC0; p++) {
        if (p[0] != 0x8B || p[1] != 0x15 || p[6] != 0x8B || p[7] != 0x0D || memcmp(p + 12, "\x83\xFA\xFF", 3)) continue;
        int32_t v;
        memcpy(&v, p + 2, 4);
        g_servi = reinterpret_cast<const volatile uint64_t*>(trouve + 7 + d), g_voulu = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(p) + 6 + v);
        return plausible(*g_voulu) && plausible(LONG(uint32_t(*g_servi)));
    }
    return false;
}
inline bool trouver() {
    if (!g_etat) {
        __try { g_etat = lanceur::chercher([](HMODULE m) { return chercher(m); }) ? 1 : -1; } __except (EXCEPTION_EXECUTE_HANDLER) { g_etat = -1; }
    }
    return g_etat > 0;
}
/// La part de l'écran que le jeu calcule en ce moment ; 0 : on ne sait pas.
inline float part() {
    if (!trouver()) return 0;
    const LONG v = LONG(uint32_t(*g_servi));
    float f;
    memcpy(&f, &v, 4);
    return v == -1 ? 0 : f;
}
/// Le nombre voulu est en service.
inline bool pose() { return !g_mis || std::fabs(part() - 1) < 0.001f; }
inline bool mettre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (!trouver()) return false;
    if (g_mis) return true;
    constexpr float UN = 1;
    LONG un;
    memcpy(&un, &UN, 4);
    g_avant = InterlockedExchange(g_voulu, un);
    return g_mis = true;
}
/// Le choix du joueur, sauf s'il en a fait un autre entre-temps.
inline void rendre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_mis) return;
    constexpr float UN = 1;
    LONG un;
    memcpy(&un, &UN, 4);
    InterlockedCompareExchange(g_voulu, g_avant, un), g_mis = false;
}
}  // namespace natif
