// Le DLSS 5 (« Neural Rendering ») le temps d'un export, à l'intensité voulue.
//
// tequila l'allume dans son menu (F10) en passant un nombre de 0 à 1 ; ses propres images le portent à 2, puis à 3 quand le modèle tourne. L'éteindre remet 0, et à zéro
// la part de l'image que le modèle voit. On fait la même chose, sans toucher à son fichier de réglages : le choix du joueur revient après. On trouve ces deux
// nombres par les deux branches de ce menu (tequila 0.7.2) :
//   allumer  : mov ecx,1 ; xor eax,eax ; lock cmpxchg [etat],rcx ; jmp
//   éteindre : mov qword [etat],0 ; mov dword [part],0 ; jmp
//
// tequila ne laisse pas choisir l'intensité : avant chaque image, il écrit 1 dans les réglages du modèle,
//   lea rdx,"DLSSNR.Intensity" ; mov rcx,r13 ; vmovaps xmm2,xmm6 ; call poser
// Ces quatre instructions passent par un bout de code à nous, qui met notre nombre à la place du sien. (Le détour se pose sur la première : MinHook ne sait
// pas lire la troisième.) Se mettre devant la fonction de NVIDIA ne
// marche pas : elle vérifie qui l'appelle, et refuse toutes les images.
//
// Depuis la 0.8, tequila a ses propres réglages du modèle, quatre flottants qui se suivent, l'intensité en premier. Il les relit à chaque image, puis passe
// l'intensité au modèle : on écrit alors la sienne, et rien n'est détourné. Deux façons de les lire, selon la version :
//   classique : mov eax,[a] ; mov ecx,[a+4] ; mov r8d,[a+8] ; mov r9d,[a+12]
//   native    : vmovss xmm2,[a] ; vmovss xmm6,[a+4] ; vmovss xmm7,[a+8] ; vmovss xmm8,[a+12]
//
// La version native (0.8.1) a un autre interrupteur, un octet. Ses réglages l'actionnent ainsi, et nous aussi :
//   mov eax,ecx ; xchg [inter],al ; test al,al ; setne al ; cmp cl,al ; je pareil ; lock inc [tour] ; mov [lance],0 ; mov [refus],0
// « tour » dit au rendu de refaire le modèle ; « lance » passe à 1 quand il est fait. Tous trois suivent l'interrupteur : +6, +15 et +14.
// Depuis la 0.8.3, la suite est plus loin (cmp cl,al ; jne différent), et un octet s'est glissé entre eux : +6, +16 et +15.
//
// Ces suites d'instructions changent de registres et d'ordre d'une version à l'autre (la classique 1.0.0 en a cassé une). Quand l'une manque, on cherche donc ce
// que le code fait, et plus comment il est écrit :
//   intensité  : les quatre flottants voisins que lit la fonction qui nomme « DLSSNR.Intensity » (quatreReglages)
//   classique  : un nombre passé de 0 à 1 par lock cmpxchg, et remis à 0 ailleurs, juste à côté d'un voisin remis à 0 aussi (etatLarge)
//   native     : un octet échangé, puis un compteur voisin augmenté et deux octets voisins remis à 0 (interrupteurLarge)
// Deux réponses possibles : aucune n'est prise.
#pragma once
#include "launcher.h"
#include "vicehook.h"
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <mutex>
#include <vector>

namespace neuronal {
inline volatile LONG64* g_marche;              // 0 éteint, 1 demandé, au-delà le modèle est là
inline volatile LONG* g_part;
inline int g_etat;                             // 0 pas cherché, 1 trouvé, -1 absent
inline std::atomic<bool> g_mis{false};
inline bool g_allume;                          // c'est nous qui l'avons allumé
inline std::mutex g_verrou;
inline HMODULE g_module;
inline int g_crochet, g_refus;
inline uint8_t* g_lieu;                        // les quatre instructions de tequila
inline const uint8_t* g_nom;                   // « DLSSNR.Intensity »
/// Les deux nombres dont se sert notre bout de code.
struct Nombres { volatile float force; volatile LONG vues; };
inline float g_force = 1;
inline volatile LONG* g_reglage;              // l'intensité de tequila, depuis la 0.8
inline volatile char* g_inter;                 // l'interrupteur de la version native ; nul dans la classique
inline int g_tour = 6, g_lance = 15, g_refuse = 14;  // où sont « tour », « lance » et « refus » après lui
inline LONG g_reglage0;                       // celle du joueur

/// Le code, rangé avec celui du mod : ViceHook n'envoie que vers le module qui le demande. Les adresses s'écrivent au premier usage.
#pragma section(".text")
__declspec(allocate(".text")) inline const uint8_t g_code[64] = {
    0xF0, 0xFF, 0x05, 0, 0, 0, 0,              // lock inc [vues]
    0xC5, 0xFA, 0x10, 0x15, 0, 0, 0, 0,        // vmovss xmm2,[force]
    0x48, 0xBA, 0, 0, 0, 0, 0, 0, 0, 0,        // mov rdx,le nom
    0x4C, 0x89, 0xE9,                          // mov rcx,r13
    0x42, 0xFF, 0x14, 0xF0,                    // call [rax+r14*8]
    0xFF, 0x25, 0, 0, 0, 0,                    // jmp la suite
    0, 0, 0, 0, 0, 0, 0, 0};
inline Nombres g_n;
inline bool g_pretCode;
inline bool batir() {
    if (g_pretCode) return true;
    auto* p = const_cast<uint8_t*>(g_code);
    DWORD a;
    if (!VirtualProtect(p, sizeof g_code, PAGE_EXECUTE_READWRITE, &a)) return false;
    const auto vers = [&](int ou, const volatile void* c) { const int32_t d = int32_t(reinterpret_cast<const volatile uint8_t*>(c) - (p + ou + 4)); memcpy(p + ou, &d, 4); };
    vers(3, &g_n.vues), vers(11, &g_n.force);
    const uint8_t* suite = g_lieu + 18;
    memcpy(p + 17, &g_nom, 8), memcpy(p + 38, &suite, 8);
    VirtualProtect(p, sizeof g_code, a, &a);
    FlushInstructionCache(GetCurrentProcess(), p, sizeof g_code);
    return g_pretCode = true;
}
/// Les quatre réglages lus d'affilée un peu avant P, où l'intensité part vers le modèle. Un seul lieu, et des nombres plausibles.
inline const uint8_t* reglages(const uint8_t* de, const uint8_t* p) {
    const auto vers = [](const uint8_t* q) { int32_t v; return memcpy(&v, q, 4), q + 4 + v; };
    for (const uint8_t* q = p; q > de && q > p - 0x2000; q--) {
        const uint8_t* a[4];
        if (!memcmp(q, "\x8B\x05", 2) && !memcmp(q + 6, "\x8B\x0D", 2) && !memcmp(q + 12, "\x44\x8B\x05", 3) && !memcmp(q + 19, "\x44\x8B\x0D", 3))
            a[0] = vers(q + 2), a[1] = vers(q + 8), a[2] = vers(q + 15), a[3] = vers(q + 22);
        else {
            bool lui = true;
            for (int i = 0; i < 4 && lui; i++) {
                const uint8_t* const r = q + 8 * i;
                lui = r[0] == 0xC5 && (r[1] | 0x80) == 0xFA && r[2] == 0x10 && (r[3] & 0xC7) == 0x05, a[i] = vers(r + 4);
            }
            if (!lui) continue;
        }
        if (a[1] == a[0] + 4 && a[2] == a[0] + 8 && a[3] == a[0] + 12 && !(reinterpret_cast<uintptr_t>(a[0]) & 3)) return a[0];
    }
    return nullptr;
}
using lanceur::mot;
/// Les quatre réglages, sans tenir compte des registres ni de l'ordre des lectures. P : là où la fonction nomme l'intensité. Lus avec
/// des voisins, on les reconnaît à leurs valeurs d'origine : l'intensité à 1, la peau à -1.
inline const uint8_t* quatreReglages(const uint8_t* b, const uint8_t* p) {
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(e);
    const uint8_t *de, *fin, *donnees = nullptr, *finDonnees = nullptr;
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".data", 6)) donnees = b + s[i].VirtualAddress, finDonnees = donnees + s[i].Misc.VirtualSize;
    if (!donnees || !lanceur::fonctionDe(b, p, de, fin)) return nullptr;
    std::vector<const uint8_t*> lus;
    for (const uint8_t* q = de + 2; q + 4 <= fin; q++) {
        if ((q[-1] & 0xC7) != 0x05 || (q[-2] != 0x8B && q[-2] != 0x10)) continue;
        const uint8_t* const a = q + 4 + mot(q);
        if (a >= donnees && a + 4 <= finDonnees && !(reinterpret_cast<uintptr_t>(a) & 3)) lus.push_back(a);
    }
    std::sort(lus.begin(), lus.end()), lus.erase(std::unique(lus.begin(), lus.end()), lus.end());
    const uint8_t* r = nullptr;
    for (size_t i = 0; i < lus.size();) {
        size_t n = 1;
        while (i + n < lus.size() && lus[i + n] == lus[i] + 4 * n) n++;
        if (n >= 4) {
            if (r) return nullptr;
            for (size_t j = 0; j + 4 <= n; j++) {
                float o[4];
                if (n > 4 && (!lanceur::dOrigine(b, lus[i + j], o, sizeof o) || o[0] != 1 || o[3] != -1)) continue;
                if (r) return nullptr;
                r = lus[i + j];
            }
            if (!r) return nullptr;
        }
        i += n;
    }
    if (!r) return nullptr;
    for (int i = 0; i < 4; i++) {
        float f;
        memcpy(&f, r + 4 * i, 4);
        if (!(f >= (i ? -1.0f : 0.0f) && f <= 4)) return nullptr;
    }
    return r;
}
/// La classique : son nombre et la part de l'image.
inline bool etatLarge(const uint8_t* de, const uint8_t* fin, const uint8_t*& etat, const uint8_t*& part) {
    struct Zero { const uint8_t *a, *ou; };
    std::vector<Zero> zeros;
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x48, size_t(fin - p - 64)));
        if (!p) break;
        if (p[1] == 0xC7 && p[2] == 0x05 && !mot(p + 7)) zeros.push_back({p + 11 + mot(p + 3), p});
    }
    std::sort(zeros.begin(), zeros.end(), [](const Zero& x, const Zero& y) { return x.a < y.a; });
    etat = part = nullptr;
    for (const uint8_t* p = de + 24; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0xF0, size_t(fin - p - 64)));
        if (!p) break;
        if ((p[1] != 0x48 && p[1] != 0x4C) || p[2] != 0x0F || p[3] != 0xB1 || (p[4] & 0xC7) != 0x05) continue;
        const uint8_t* const a = p + 9 + mot(p + 5);
        if (reinterpret_cast<uintptr_t>(a) & 7) continue;
        bool un = false, nul = false;
        for (const uint8_t* q = p - 24; q < p - 1; q++) un |= q + 5 <= p && (q[0] & 0xF8) == 0xB8 && mot(q + 1) == 1, nul |= (q[0] == 0x31 || q[0] == 0x33) && q[1] == 0xC0;
        if (!un || !nul) continue;
        for (auto z = std::lower_bound(zeros.begin(), zeros.end(), a, [](const Zero& x, const uint8_t* v) { return x.a < v; }); z != zeros.end() && z->a == a; ++z)
            for (const uint8_t* q = (std::max)(de, z->ou - 24); q < z->ou + 40 && q + 10 < fin; q++) {
                if (q[0] != 0xC7 || q[1] != 0x05 || mot(q + 6)) continue;
                const uint8_t* const v = q + 10 + mot(q + 2);
                if (v == a || v < a - 64 || v > a + 64 || (reinterpret_cast<uintptr_t>(v) & 3)) continue;
                if (etat && (etat != a || part != v)) return false;
                etat = a, part = v;
            }
    }
    return etat != nullptr;
}
inline volatile char* interrupteurLarge(const uint8_t* de, const uint8_t* fin, int& tour, int& lance, int& refus) {
    const uint8_t* r = nullptr;
    for (const uint8_t* p = de; p + 160 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x86, size_t(fin - p - 160)));
        if (!p) break;
        if ((p[1] & 0xC7) != 0x05) continue;
        const uint8_t* const a = p + 6 + mot(p + 2);
        for (const uint8_t* q = p + 6; q < p + 96; q++) {
            if (memcmp(q, "\xF0\x48\xFF\x05", 4)) continue;
            const auto t = q + 8 + mot(q + 4) - a;
            if (t <= 0 || t > 32 || (reinterpret_cast<uintptr_t>(a + t) & 7)) continue;
            int mis[2] = {}, n = 0;
            for (const uint8_t* z = q + 8; z < q + 40; z++) {
                if (z[0] != 0xC6 || z[1] != 0x05 || z[6]) continue;
                const auto o = z + 7 + mot(z + 2) - a;
                if (o >= t + 8 && o <= t + 32 && (!n || (n == 1 && o != mis[0]))) mis[n++] = int(o);
            }
            if (n != 2) continue;
            const int haut = (std::max)(mis[0], mis[1]), bas = (std::min)(mis[0], mis[1]);
            if (r && (r != a || tour != int(t) || lance != haut || refus != bas)) return nullptr;
            r = a, tour = int(t), lance = haut, refus = bas;
        }
    }
    return r && uint8_t(*r) < 2 ? reinterpret_cast<volatile char*>(const_cast<uint8_t*>(r)) : nullptr;
}
inline volatile char* interrupteur(const uint8_t* de, const uint8_t* fin) {
    const auto vers = [](const uint8_t* q, int n) { int32_t v; return memcpy(&v, q, 4), q + n + v; };
    const uint8_t* r = nullptr;
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x89, size_t(fin - p - 64)));
        if (!p) break;
        if (memcmp(p, "\x89\xC8\x86\x05", 4) || memcmp(p + 8, "\x84\xC0\x0F\x95\xC0\x38\xC1\x0F", 8) || (p[16] != 0x84 && p[16] != 0x85)) continue;
        const uint8_t* const q = p[16] == 0x84 ? p + 21 : vers(p + 17, 4);  // je pareil : la suite est ici ; jne différent : elle est là-bas
        if (q < de || q + 32 > fin || memcmp(q, "\xF0\x48\xFF\x05", 4) || memcmp(q + 8, "\xC6\x05", 2) || q[14] || memcmp(q + 15, "\xC6\x05", 2) || q[21]) continue;
        const uint8_t* const a = vers(p + 4, 4);
        const auto lance = vers(q + 10, 5) - a;
        if (vers(q + 4, 4) != a + 6 || (lance != 15 && lance != 16) || vers(q + 17, 5) != a + lance - 1 || (reinterpret_cast<uintptr_t>(a + 6) & 7)) continue;
        if (r && r != a) return nullptr;
        r = a, g_tour = 6, g_lance = int(lance), g_refuse = g_lance - 1;
    }
    if (!r) return interrupteurLarge(de, fin, g_tour, g_lance, g_refuse);
    return r && uint8_t(*r) < 2 ? reinterpret_cast<volatile char*>(const_cast<uint8_t*>(r)) : nullptr;
}
/// Comme les réglages de la version native. Vrai : il a changé.
inline bool actionner(bool oui) {
    if (_InterlockedExchange8(g_inter, char(oui)) == char(oui)) return false;
    InterlockedIncrement64(reinterpret_cast<volatile LONG64*>(g_inter + g_tour)), g_inter[g_lance] = 0, g_inter[g_refuse] = 0;
    return true;
}
/// Le modèle est fait.
inline bool tourne() { return g_inter ? g_inter[g_lance] == 1 : g_marche && *g_marche >= 2; }
inline bool chercher(HMODULE module) {
    g_lieu = nullptr, g_reglage = nullptr, g_inter = nullptr;
    const auto* b = reinterpret_cast<const uint8_t*>(module);
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(e);
    const uint8_t *de = nullptr, *fin = nullptr;
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".text", 6)) de = b + s[i].VirtualAddress, fin = de + s[i].Misc.VirtualSize;
    if (!de) return false;
    const uint8_t *lire = nullptr, *finLire = nullptr, *nom = nullptr;
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".rdata", 7)) lire = b + s[i].VirtualAddress, finLire = lire + s[i].Misc.VirtualSize;
    for (const uint8_t* p = lire; p && p + 20 < finLire; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 'D', size_t(finLire - p - 20)));
        if (!p || !memcmp(p, "DLSSNR.Intensity", 17)) { nom = p; break; }
    }
    if (!nom) return false;
    const auto vers = [](const uint8_t* q, int n) { int32_t v; return memcpy(&v, q, 4), q + n + v; };
    const uint8_t *etat = nullptr, *part = nullptr;
    int n = 0;
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x48, size_t(fin - p - 64)));
        if (!p) break;
        if (p[1] != 0x8D || p[2] != 0x15 || memcmp(p + 7, "\x4C\x89\xE9\xC5\xF8\x28\xD6\x42\xFF\x14\xF0", 11) || vers(p + 3, 4) != nom) continue;
        if (g_lieu) return false;
        g_lieu = const_cast<uint8_t*>(p), g_nom = nom;
    }
    if (!g_lieu) {
        const uint8_t* r = nullptr;
        for (int large = 0; large < 2 && !r; large++) for (const uint8_t* p = de; p + 64 < fin; p++) {
            p = static_cast<const uint8_t*>(memchr(p, 0x48, size_t(fin - p - 64)));
            if (!p) break;
            if (p[1] != 0x8D || p[2] != 0x15 || vers(p + 3, 4) != nom) continue;
            const uint8_t* const x = large ? quatreReglages(b, p) : reglages(de, p);
            if (x && r && x != r) return false;
            if (x) r = x;
        }
        if (!r) return false;
        float f;
        memcpy(&f, r, 4);
        if (!(f >= 0 && f <= 4)) return false;
        g_reglage = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(r));
        if ((g_inter = interrupteur(de, fin))) return true;
    }
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0xB9, size_t(fin - p - 64)));
        if (!p) break;
        if (memcmp(p, "\xB9\x01\x00\x00\x00\x31\xC0\xF0\x48\x0F\xB1\x0D", 12) || p[16] != 0xE9) continue;
        const uint8_t* a = vers(p + 12, 4);
        // Son pendant, plus loin dans la même fonction : la branche qui éteint.
        for (const uint8_t* q = p; q + 32 < fin && q < p + 0x4000; q++) {
            if (q[0] != 0x48 || q[1] != 0xC7 || q[2] != 0x05 || memcmp(q + 7, "\0\0\0\0\xC7\x05", 6) || memcmp(q + 17, "\0\0\0\0\xE9", 5) || vers(q + 3, 8) != a) continue;
            etat = a, part = vers(q + 13, 8), n++;
            break;
        }
    }
    if ((n != 1 || (part + 24 != etat && part + 28 != etat) || (reinterpret_cast<uintptr_t>(etat) & 7)) && !etatLarge(de, fin, etat, part)) return false;
    g_marche = reinterpret_cast<volatile LONG64*>(const_cast<uint8_t*>(etat)), g_part = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(part));
    return *g_marche >= 0 && *g_marche < 16;
}
inline bool essayer(HMODULE m) {
    __try { return chercher(m); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool trouver() {
    if (!g_etat) g_etat = lanceur::chercher([](HMODULE m) { return essayer(m); }) ? 1 : -1;
    return g_etat > 0;
}
/// Allumé, à cette intensité (0 à 1). Faux : cette version de tequila ne le permet pas.
inline bool mettre(float force) {
    std::lock_guard<std::mutex> g(g_verrou);
    if (!trouver() || (!g_reglage && (!vh::hookInstall || !vh::hookRemove || !batir()))) return false;
    g_n.force = g_force = std::clamp(force, 0.0f, 1.0f);
    if (g_reglage) {
        LONG v;
        memcpy(&v, &g_force, 4);
        if (const LONG avant = InterlockedExchange(g_reglage, v); !g_mis) g_reglage0 = avant;
    }
    if (g_mis) return true;
    g_n.vues = 0;
    if (!g_reglage) {
        void* avant = nullptr;
        g_crochet = vh::hookInstall(g_module, g_lieu, const_cast<uint8_t*>(g_code), &avant, nullptr, 0);
        if (g_crochet <= 0) return g_refus = g_crochet, g_crochet = 0, false;
    }
    g_allume = g_inter ? actionner(true) : InterlockedCompareExchange64(g_marche, 1, 0) == 0;
    return g_mis = true;
}
inline long vues() { return long(g_n.vues); }
/// Vrai quand le modèle tourne, à notre intensité, depuis assez d'images pour s'être posé.
inline bool pret() {
    if (!g_mis) return true;
    if (!tourne()) return g_reglage ? (InterlockedExchange(&g_n.vues, 0), false) : false;
    if (g_reglage && g_n.vues < 1000) InterlockedIncrement(&g_n.vues);  // sans détour, on compte les images du film : une question par image
    return vues() > 30;
}
/// Comme avant.
inline bool rendre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_mis.exchange(false)) return true;
    if (g_allume && g_inter) actionner(false);
    else if (g_allume) InterlockedExchange64(g_marche, 0), InterlockedExchange(g_part, 0);
    g_allume = false;
    if (g_reglage) {
        LONG v;
        memcpy(&v, &g_force, 4), InterlockedCompareExchange(g_reglage, g_reglage0, v);  // sauf si le joueur l'a changée entre-temps
    }
    else vh::hookRemove(g_crochet), g_crochet = 0;
    return true;
}
}  // namespace neuronal
