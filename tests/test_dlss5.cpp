// test_dlss5 <fichier de tequila>… : l'interrupteur du DLSS 5 se trouve-t-il dans cette version ? Et l'allumer puis le rendre remet-il tout ?
#include "../core/dlss5.h"
#include <cstdio>
int wmain(int n, wchar_t** v) {
    int rates = 0;
    for (int i = 1; i < n; i++) {
        using namespace neuronal;
        const HMODULE m = LoadLibraryExW(v[i], nullptr, DONT_RESOLVE_DLL_REFERENCES);
        g_etat = 0, g_inter = nullptr, g_marche = nullptr;
        const bool ok = m && chercher(m);
        const auto a = [&](const volatile void* p) { return p ? (long long)((const volatile char*)p - (char*)m) : -1; };
        printf("%ls : %s, natif %d, inter %llx, etat %llx, intensite %llx, detour %llx\n", v[i], ok ? "trouve" : "ABSENT", g_inter != nullptr, a(g_inter), a(g_marche), a(g_reglage), a(g_lieu));
        if (!ok) { rates++; continue; }
        {   // la recherche large doit donner les mêmes adresses que l'exacte
            const auto* b = reinterpret_cast<const uint8_t*>(m);
            const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
            const auto* s = IMAGE_FIRST_SECTION(e);
            const uint8_t *de = b + s->VirtualAddress, *fin = de + s->Misc.VirtualSize, *etat = nullptr, *part = nullptr;
            bool bon;
            if (g_inter) {
                int t = 0, l = 0, r = 0;
                bon = interrupteurLarge(de, fin, t, l, r) == g_inter && t == g_tour && l == g_lance && r == g_refuse && !etatLarge(de, fin, etat, part);
            } else bon = etatLarge(de, fin, etat, part) && etat == (const volatile uint8_t*)g_marche && part == (const volatile uint8_t*)g_part;
            int noms = 0;
            const uint8_t* nom = nullptr;
            for (const uint8_t* p = fin; !nom && p + 17 < b + e->OptionalHeader.SizeOfImage; p++) if (!memcmp(p, "DLSSNR.Intensity", 17)) nom = p;
            for (const uint8_t* p = de; g_reglage && p + 7 < fin; p++) if (p[0] == 0x48 && p[1] == 0x8D && p[2] == 0x15 && p + 7 + mot(p + 3) == nom) noms++, bon &= quatreReglages(b, p) == (const volatile uint8_t*)g_reglage;
            printf("   recherche large (%d lieux) : %s\n", noms, bon ? "BON" : "RATE"), rates += !bon;
        }
        if (!g_reglage) continue;
        for (int deja = 0; deja < 2; deja++) {  // éteint, puis déjà allumé par le joueur
            g_etat = 1;
            if (g_inter) g_inter[0] = char(deja), g_inter[g_lance] = char(deja); else *g_marche = deja ? 3 : 0;
            const LONG r0 = *g_reglage;
            const LONG64 t0 = g_inter ? *(volatile LONG64*)(g_inter + g_tour) : 0;
            const bool mis = mettre(0.4f);
            const bool avant = pret();
            const float f = *(volatile float*)g_reglage;
            if (g_inter) g_inter[g_lance] = 1; else *g_marche = 3;
            int k = 0;
            while (!pret() && k < 100) k++;
            rendre();
            const bool allume = g_inter ? g_inter[0] != 0 : *g_marche != 0;
            const LONG64 t1 = g_inter ? *(volatile LONG64*)(g_inter + g_tour) - t0 : 0;
            const bool bon = mis && !avant && f == 0.4f && k > 20 && k < 40 && *g_reglage == r0 && allume == (deja != 0) && (!g_inter || t1 == (deja ? 0 : 2));
            printf("   deja %d : %s (attente %d, tours %lld)\n", deja, bon ? "BON" : "RATE", k, t1);
            rates += !bon;
        }
    }
    printf("%d rate(s)\n", rates);
    return rates;
}
