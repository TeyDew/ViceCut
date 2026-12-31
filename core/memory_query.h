// VirtualQuery, que ViceHook appelle avant chaque lecture dans le jeu (création d'un personnage, compte des acteurs…).
// Windows y parcourt toute la zone jusqu'au bout : dans les réserves du jeu, de 300 à 400 Mo d'un bloc, un seul appel coûte
// de 1 à 5 ms. Quatre personnages en création prenaient ainsi 35 ms à chaque image. Tant qu'une prise est ouverte, ViceCut
// répond à sa place, avec la réponse de Windows gardée une seconde, après avoir vérifié que la page se lit toujours.
//
// Rien n'est changé dans les fichiers de ViceHook : seule sa case d'import, en mémoire, est détournée, puis rendue.
#pragma once
#include <windows.h>

#include <atomic>
#include <cstring>

namespace memoire {
using VoirFn = SIZE_T(WINAPI*)(LPCVOID, PMEMORY_BASIC_INFORMATION, SIZE_T);
inline VoirFn g_vraie;
inline void** g_case;
inline std::atomic<bool> g_actif{false};
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_gardees{0}, g_demandees{0};

constexpr ULONGLONG VALIDE = 1000;
struct Zone { const uint8_t *a, *b; MEMORY_BASIC_INFORMATION m; ULONGLONG t; };
inline SRWLOCK g_verrou = SRWLOCK_INIT;
inline Zone g_zones[64];
inline unsigned g_tour;

/// La page se lit-elle encore, à l'instant ?
inline bool touche(const void* p) {
    __try {
        (void)*static_cast<const volatile uint8_t*>(p);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline bool gardee(const uint8_t* page, MEMORY_BASIC_INFORMATION& m) {
    const ULONGLONG t = GetTickCount64();
    bool oui = false;
    AcquireSRWLockShared(&g_verrou);
    for (const Zone& z : g_zones)
        if (page >= z.a && page < z.b && t - z.t < VALIDE) {
            m = z.m, m.BaseAddress = const_cast<uint8_t*>(page), m.RegionSize = SIZE_T(z.b - page), oui = true;
            break;
        }
    ReleaseSRWLockShared(&g_verrou);
    return oui;
}
inline void garder(const uint8_t* page, const MEMORY_BASIC_INFORMATION& m) {
    constexpr DWORD LISIBLE = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    if (m.State != MEM_COMMIT || !(m.Protect & LISIBLE) || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return;
    AcquireSRWLockExclusive(&g_verrou);
    // Celle qui couvre déjà cette page est remplacée ; sinon, chacune son tour.
    Zone* z = nullptr;
    for (Zone& x : g_zones) if (page >= x.a && page < x.b) z = &x;
    if (!z) z = &g_zones[g_tour++ % 64];
    *z = {page, page + m.RegionSize, m, GetTickCount64()};
    ReleaseSRWLockExclusive(&g_verrou);
}
inline SIZE_T WINAPI voir(LPCVOID p, PMEMORY_BASIC_INFORMATION m, SIZE_T n) {
    g_dedans++;
    SIZE_T r = 0;
    const auto* page = reinterpret_cast<const uint8_t*>(reinterpret_cast<uintptr_t>(p) & ~uintptr_t(0xFFF));
    if (g_actif.load(std::memory_order_relaxed) && m && n >= sizeof *m) {
        MEMORY_BASIC_INFORMATION x;
        if (gardee(page, x) && touche(page)) *m = x, r = sizeof *m, g_gardees++;
        else if (r = g_vraie(p, m, n); r) garder(page, *m), g_demandees++;
    } else {
        r = g_vraie(p, m, n);
    }
    g_dedans--;
    return r;
}

/// La case où le module M range l'adresse d'une fonction de Windows.
inline void** caseDe(HMODULE m, const char* nom) {
    auto* b = reinterpret_cast<uint8_t*>(m);
    const auto* d = reinterpret_cast<const IMAGE_DOS_HEADER*>(b);
    if (!m || d->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    const auto* h = reinterpret_cast<const IMAGE_NT_HEADERS64*>(b + d->e_lfanew);
    const auto& r = h->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!r.VirtualAddress) return nullptr;
    for (auto* i = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(b + r.VirtualAddress); i->Name; i++) {
        if (!i->OriginalFirstThunk) continue;
        auto* noms = reinterpret_cast<const IMAGE_THUNK_DATA64*>(b + i->OriginalFirstThunk);
        auto* cases = reinterpret_cast<IMAGE_THUNK_DATA64*>(b + i->FirstThunk);
        for (; noms->u1.AddressOfData; noms++, cases++)
            if (!IMAGE_SNAP_BY_ORDINAL64(noms->u1.Ordinal) && !strcmp(reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(b + noms->u1.AddressOfData)->Name, nom))
                return reinterpret_cast<void**>(&cases->u1.Function);
    }
    return nullptr;
}
inline bool ecrire(void** ou, void* quoi, void* si) {
    DWORD avant, x;
    if (!VirtualProtect(ou, sizeof *ou, PAGE_READWRITE, &avant)) return false;
    const bool ok = InterlockedCompareExchangePointer(ou, quoi, si) == si;
    VirtualProtect(ou, sizeof *ou, avant, &x);
    return ok;
}
/// Une copie du mod remplacée, mais restée en mémoire (une création en cours l'y retenait), y a laissé sa fonction : elle ne fait
/// plus que passer l'appel à Windows, la nouvelle copie peut prendre sa place.
inline bool ancienneCopie(void* f) {
    HMODULE m = nullptr;
    wchar_t n[MAX_PATH]{};
    if (!f || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<LPCWSTR>(f), &m)) return false;
    return GetModuleFileNameW(m, n, MAX_PATH) && wcsstr(n, L"\\vicecut\\cache\\coeur-");
}
/// Au premier besoin. Seulement si la case porte bien l'adresse de Windows : un autre l'a peut-être déjà détournée.
inline bool accrocher(HMODULE m) {
    if (g_case) return true;
    void** c = caseDe(m, "VirtualQuery");
    const HMODULE k = GetModuleHandleW(L"kernel32.dll");
    void* v = k ? reinterpret_cast<void*>(GetProcAddress(k, "VirtualQuery")) : nullptr;
    if (!c || !v || (*c != v && !ancienneCopie(*c))) return false;
    g_vraie = reinterpret_cast<VoirFn>(v);
    if (!ecrire(c, reinterpret_cast<void*>(&voir), *c)) return false;
    g_case = c;
    return true;
}
/// Rend la case à Windows. Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    g_actif = false;
    if (!g_case) return true;
    if (!ecrire(g_case, reinterpret_cast<void*>(g_vraie), reinterpret_cast<void*>(&voir))) return false;
    g_case = nullptr;
    Sleep(50);
    for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
    return !g_dedans;
}
}  // namespace memoire
