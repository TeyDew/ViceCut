// test_fps_counter <fichier de tequila>… : le compteur d'images se trouve-t-il dans cette version ? Puis, avec une fausse fenêtre et un faux réglage, la touche
// choisie par le joueur l'éteint-elle et le rend-elle, par la voie de la fenêtre comme par celle du clavier ?
#include "../core/fps_counter.h"
#include <cstdio>
#include <thread>
static volatile LONG g_faux;
static int g_attendue;
static std::atomic<bool> g_parFenetre{true}, g_finir{false};
static std::atomic<int> g_double{0};
static LRESULT CALLBACK recevoir(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN && !(l & 0x40000000) && g_parFenetre && int(w) == g_attendue) InterlockedExchangeAdd(&g_faux, g_double-- > 0 ? 2 : 1);
    return DefWindowProcW(h, m, w, l);
}
static void ecrire(const std::wstring& f, const char* t) {
    const HANDLE h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD n;
    WriteFile(h, t, DWORD(strlen(t)), &n, nullptr), CloseHandle(h);
}
int wmain(int n, wchar_t** v) {
    using namespace compteur;
    int rates = 0;
    const auto voir = [&](const char* nom, bool oui) { printf("%s %s\n", oui ? "ok  " : "RATE", nom), rates += !oui; };
    for (int i = 1; i < n; i++) {
        const HMODULE m = LoadLibraryExW(v[i], nullptr, DONT_RESOLVE_DLL_REFERENCES);
        const bool ok = m && chercher(m);
        printf("%ls : %s, mode %llx\n", v[i], ok ? "trouve" : "ABSENT", ok ? uintptr_t(g_mode) - uintptr_t(m) : 0), rates += !ok;
    }
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t);
    const std::wstring racine = std::wstring(t) + L"test_fps_counter_" + std::to_wstring(GetCurrentProcessId()), jeu = racine + L"\\0000", ini = jeu + L"\\settings.ini";
    CreateDirectoryW(racine.c_str(), nullptr), CreateDirectoryW(jeu.c_str(), nullptr);
    SetEnvironmentVariableW(L"LARP_DATA_DIR", racine.c_str()), SetEnvironmentVariableW(L"LARP_OVERLAY_KEY", nullptr);
    voir("sans fichier : F9, et rien de visible", laTouche() == VK_F9 && !visible());
    ecrire(ini, "[picture]\r\noverlay_mode = Full\r\noverlay_key = PageUp\r\n");
    voir("le réglage du joueur", laTouche() == VK_PRIOR && visible() && lanceur::reglage("overlay_mode") == "full");
    ecrire(ini, "overlay_key=f7\noverlay_mode = off\n");
    voir("une autre touche", laTouche() == VK_F7 && !visible());
    ecrire(ini, "overlay_key = off\n");
    g_etat = 1, g_mode = &g_faux, g_module = GetModuleHandleW(nullptr), g_faux = 2;
    voir("sans touche, la page est prévenue", !laTouche() && !possible());
    eteindre(), voir("  et rien n’est touché", g_faux == 2 && g_reste && !g_mis);
    g_faux = 3 * 4, voir("éteint, rien à dire", possible());
    ecrire(ini, "overlay_key = f7\n");
    std::thread fil([] {
        WNDCLASSW c{};
        c.lpfnWndProc = recevoir, c.hInstance = GetModuleHandleW(nullptr), c.lpszClassName = L"FauxJeu";
        RegisterClassW(&c);
        focus::g_jeu = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, c.lpszClassName, L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr, c.hInstance, nullptr);
        bool bas = false;
        while (!g_finir) {
            for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
            const bool la = GetAsyncKeyState(g_attendue) < 0 && GetForegroundWindow() == focus::g_jeu;
            if (la && !bas && !g_parFenetre) InterlockedIncrement(&g_faux);
            bas = la, Sleep(5);
        }
        DestroyWindow(focus::g_jeu);
    });
    while (!focus::g_jeu) Sleep(5);
    g_attendue = VK_F7;
    for (const bool fenetre : {true, false}) for (LONG mode = 1; mode < 4; mode++) {
        g_parFenetre = fenetre, g_faux = mode;
        eteindre();
        const bool eteint = g_faux % 12 == 0 && !g_reste;
        rendre();
        char d[120];
        sprintf_s(d, "%s, mode %ld : éteint puis rendu", fenetre ? "par la fenêtre" : "par le clavier", mode);
        voir(d, eteint && g_faux % 12 == mode);
    }
    g_parFenetre = true, g_faux = 2, g_double = 1, eteindre();
    const bool eteint = g_faux % 12 == 0 && !g_reste;
    rendre(), voir("une touche comptée deux fois : éteint quand même, puis rendu", eteint && g_faux % 12 == 2);
    eteindre(), g_attendue = VK_F8, rendre();
    const bool garde = g_mis && g_faux % 12 == 0;
    g_attendue = VK_F7, rendre(), voir("pas rendu du premier coup : on réessaie", garde && !g_mis && g_faux % 12 == 2);
    eteindre(), g_faux = 1, eteindre(), voir("rallumé par le joueur entre-temps : éteint encore", g_faux % 12 == 0);
    rendre(), voir("  et rendu à son dernier choix", g_faux % 12 == 1);
    g_attendue = VK_F8, g_faux = 2, eteindre();
    voir("la touche ne fait rien : le mode du joueur est remis, la page est prévenue", g_faux == 2 && g_reste && !possible());
    rendre(), voir("  et rendre n’y touche pas", g_faux == 2);
    g_finir = true, fil.join();
    DeleteFileW(ini.c_str()), RemoveDirectoryW(jeu.c_str()), RemoveDirectoryW(racine.c_str());
    printf("%d rate(s)\n", rates);
    return rates;
}
