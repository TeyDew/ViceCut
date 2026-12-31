// VirtualQuery détourné (memory_query.h) : mêmes réponses que Windows, plus vite, et jamais une page disparue donnée pour bonne.
#include "../core/memory_query.h"

#include <cstdio>
#include <thread>
#include <vector>
using namespace memoire;

int main() {
    auto* g = static_cast<uint8_t*>(VirtualAlloc(nullptr, 400u << 20, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    auto* petit = static_cast<uint8_t*>(VirtualAlloc(nullptr, 1 << 20, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    for (size_t i = 0; i < (400u << 20); i += 4096) g[i] = 1;
    MEMORY_BASIC_INFORMATION a{}, b{};
    VirtualQuery(g, &a, sizeof a);  // pour que ce programme importe la fonction
    const bool pose = accrocher(GetModuleHandleW(nullptr)) && *g_case == reinterpret_cast<void*>(&voir);
    auto pareil = [&](const void* p) {
        const SIZE_T x = VirtualQuery(p, &a, sizeof a), y = g_vraie(p, &b, sizeof b);
        return x == y && a.BaseAddress == b.BaseAddress && a.RegionSize == b.RegionSize && a.State == b.State && a.Protect == b.Protect && a.Type == b.Type &&
               a.AllocationBase == b.AllocationBase && a.AllocationProtect == b.AllocationProtect;
    };
    const void* t[] = {g, g + 5, g + (200u << 20) + 123, g + (100u << 20), g + (399u << 20), petit + 4097, &a, reinterpret_cast<void*>(&voir), nullptr, reinterpret_cast<void*>(0x7FFFFFFF0000)};
    bool memes = true, passe = true;
    for (const void* p : t) passe &= pareil(p);
    passe &= !g_gardees && !g_demandees;  // éteint : rien n'est gardé
    g_actif = true;
    for (int k = 0; k < 3; k++) for (const void* p : t) memes &= pareil(p);
    const bool sert = g_gardees > 0;
    LARGE_INTEGER f, x, y, z;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&x);
    for (int i = 0; i < 100; i++) g_vraie(g + i * 4096, &b, sizeof b);
    QueryPerformanceCounter(&y);
    for (int i = 0; i < 100; i++) VirtualQuery(g + i * 4096, &a, sizeof a);
    QueryPerformanceCounter(&z);
    const double avant = double(y.QuadPart - x.QuadPart) * 1e4 / double(f.QuadPart), apres = double(z.QuadPart - y.QuadPart) * 1e4 / double(f.QuadPart);
    // Une page rendue à Windows ou interdite, juste après avoir été gardée.
    VirtualQuery(g, &a, sizeof a);
    VirtualFree(g + (50u << 20), 4096, MEM_DECOMMIT);
    DWORD v;
    VirtualProtect(g + (60u << 20), 4096, PAGE_NOACCESS, &v);
    VirtualQuery(g + (50u << 20) + 8, &a, sizeof a);
    const bool rendue = a.State == MEM_RESERVE;
    VirtualQuery(g + (60u << 20) + 8, &a, sizeof a);
    const bool interdite = a.Protect == PAGE_NOACCESS;
    Sleep(VALIDE + 50);
    const bool perimee = pareil(g + 4096);
    // Plusieurs fils à la fois, puis on rend la case pendant qu'ils tournent.
    std::atomic<bool> fin{false};
    std::atomic<int> faux{0};
    std::vector<std::thread> fils;
    for (int i = 0; i < 8; i++)
        fils.emplace_back([&, i] {
            MEMORY_BASIC_INFORMATION m;
            for (size_t k = size_t(i) * 977; !fin; k += 4096 * 31) {
                auto* p = g + (100u << 20) + k % (200u << 20);
                if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || m.BaseAddress != reinterpret_cast<void*>(uintptr_t(p) & ~uintptr_t(0xFFF)) || static_cast<uint8_t*>(m.BaseAddress) + m.RegionSize != g + (400u << 20)) faux++;
            }
        });
    Sleep(1500);
    void** c = g_case;
    const bool rend = decrocher() && *c == reinterpret_cast<void*>(g_vraie) && !g_dedans;
    Sleep(20), fin = true;
    for (auto& x_ : fils) x_.join();
    const bool ok = pose && passe && memes && sert && rendue && interdite && perimee && !faux && rend && apres < avant / 20;
    printf("posé %d, éteint %d, mêmes réponses %d, sert %d, page rendue %d, interdite %d, périmée %d, fils %d, rendu %d ; %.1f µs avant, %.3f µs après\n%s\n", pose, passe, memes,
           sert, rendue, interdite, perimee, !faux, rend, avant, apres, ok ? "BON" : "RATÉ");
    return !ok;
}
