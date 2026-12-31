// test_native_dlss <fichier de tequila>… : le réglage du DLSS se trouve-t-il dans cette version ? Et le mettre sur « Native » puis le rendre remet-il tout ?
#include "../core/native_dlss.h"
#include <cstdio>
#include <initializer_list>
int wmain(int n, wchar_t** v) {
    int rates = 0;
    for (int i = 1; i < n; i++) {
        using namespace natif;
        const HMODULE m = LoadLibraryExW(v[i], nullptr, DONT_RESOLVE_DLL_REFERENCES);
        g_etat = 0, g_voulu = nullptr, g_servi = nullptr;
        const bool ok = m && chercher(m);
        printf("%ls : %s, voulu %llx, servi %llx\n", v[i], ok ? "trouve" : "ABSENT", ok ? (long long)((char*)g_voulu - (char*)m) : -1, ok ? (long long)((char*)g_servi - (char*)m) : -1);
        if (!ok) { rates++; continue; }
        for (const float choix : {2.0f / 3, 0.5f, 1.0f}) {
            g_etat = 1;
            *(volatile float*)g_voulu = choix, *(volatile float*)g_servi = choix;
            const bool mis = mettre(), attend = pose() == (choix == 1.0f);
            const float f = *(volatile float*)g_voulu;
            *(volatile float*)g_servi = f;  // ce que fait tequila à l'image suivante
            const bool la = pose();
            rendre();
            const bool bon = mis && attend && la && f == 1.0f && *(volatile float*)g_voulu == choix;
            mettre(), *(volatile float*)g_voulu = 0.58f, rendre();  // le joueur change d'avis pendant l'export
            const bool sien = *(volatile float*)g_voulu == 0.58f;
            printf("   %.3f : %s\n", choix, bon && sien ? "BON" : "RATE"), rates += !(bon && sien);
        }
    }
    printf("%d rate(s)\n", rates);
    return rates;
}
