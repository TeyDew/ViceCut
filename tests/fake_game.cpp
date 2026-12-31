// Un faux jeu pour essayer ViceCut sans GTA : une fenêtre sans bord, une image 3D animée (chaîne d'échange « flip »,
// comme tequila), et vicecut.dll chargée au démarrage comme un mod.
//   fake_game.exe <dossier mods> <x> <y> <largeur> <hauteur>     puis des ordres sur l'entrée standard :
//     touche <vk> <0 autre | 1 jeu | 2 interface> [maj]   même décision que le vrai clavier, sans envoyer de touche
//     frappe <vk>          vraie touche Windows, refusée si le faux jeu ou son interface n'est pas devant
//     devant               le faux jeu passe au premier plan
//     clic <x> <y>         clic souris envoyé à l'interface (position dans la fenêtre)
//     photo <fichier.png>  ce que l'écran montre à la place de la fenêtre
//     etat                 qui est devant, fenêtres de l'interface visibles, touches vues par le jeu
//     suite <a> <b>…      des rapports de la fausse DualSense à la file
//     manette <a> <b> <c>  appuie 60 ms sur des boutons de la fausse DualSense (les 3 octets du rapport, en hexadécimal)
//     labo <ordre>         envoie une ligne au labo de ViceCut (\\.\pipe\vicecut-labo) et affiche la réponse
//     attendre <ms> / fin
// FAUX_VICEHOOK=1 charge d'abord le faux ViceHook.dll posé à côté du faux jeu.
// FAUX_MANETTE=1 lit une manette comme tequila : la vraie si elle est branchée, ou un tuyau avec VICECUT_FAUSSE_MANETTE.
#include <windows.h>
#include <psapi.h>
#include <hidsdi.h>
#include <setupapi.h>
#pragma comment(lib, "hid.lib")
#pragma comment(lib, "setupapi.lib")
#include <d3d11_1.h>
#include <dxgi1_4.h>
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#include <atomic>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace {
HWND g_h;
int g_l, g_hh;
std::atomic<int> g_vues[256];
std::atomic<long> g_images{0}, g_rapports{0};
std::atomic<unsigned> g_boutons{0};  // tout ce que « le jeu » a vu de la manette
HANDLE g_tuyau;

HANDLE ouvrirManette() {
    if (GetEnvironmentVariableW(L"VICECUT_FAUSSE_MANETTE", nullptr, 0)) {
        std::wstring nom = L"\\\\.\\pipe\\fausse-manette-" + std::to_wstring(GetCurrentProcessId());
        g_tuyau = CreateNamedPipeW(nom.c_str(), PIPE_ACCESS_OUTBOUND, PIPE_TYPE_MESSAGE, 1, 4096, 4096, 0, nullptr);
        return CreateFileW(nom.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    }
    GUID g; HidD_GetHidGuid(&g);
    HDEVINFO l = SetupDiGetClassDevsW(&g, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    SP_DEVICE_INTERFACE_DATA d{sizeof d};
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(l, nullptr, &g, i, &d); i++) {
        alignas(8) BYTE t[2048]; auto p = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(t); p->cbSize = sizeof *p;
        if (!SetupDiGetDeviceInterfaceDetailW(l, &d, p, sizeof t, nullptr, nullptr) || !wcsstr(p->DevicePath, L"vid_054c&pid_0ce6")) continue;
        return CreateFileW(p->DevicePath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    }
    return INVALID_HANDLE_VALUE;
}
void lireManette() {  // même suite d'appels que tequila
    HANDLE h = ouvrirManette(), ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (h == INVALID_HANDLE_VALUE) { puts("pas de manette"); return; }
    static BYTE t[64];
    for (;;) {
        OVERLAPPED o{}; o.hEvent = ev; DWORD n = 0;
        if (!ReadFile(h, t, sizeof t, nullptr, &o) && GetLastError() != ERROR_IO_PENDING) { printf("manette : erreur %lu\n", GetLastError()); return; }
        while (!GetOverlappedResultEx(h, &o, &n, 500, 0)) if (GetLastError() != WAIT_TIMEOUT) { printf("manette perdue : %lu\n", GetLastError()); return; }
        g_rapports++;
        if (t[0] == 1) g_boutons |= (t[8] == 8 ? 0 : t[8]) | t[9] << 8 | (t[10] & 3) << 16 | (abs(t[2] - 128) > 60 ? 0x1000000 : 0);
    }
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) PostQuitMessage(0);
    return DefWindowProcW(h, m, w, l);
}

void dessiner() {
    ID3D11Device* d; ID3D11DeviceContext* c;
    D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d, nullptr, &c);
    ID3D11DeviceContext1* c1; c->QueryInterface(&c1);
    IDXGIFactory2* f; CreateDXGIFactory1(IID_PPV_ARGS(&f));
    DXGI_SWAP_CHAIN_DESC1 s{};
    s.Width = g_l; s.Height = g_hh; s.Format = DXGI_FORMAT_R8G8B8A8_UNORM; s.SampleDesc.Count = 1;
    s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; s.BufferCount = 3; s.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* sc; f->CreateSwapChainForHwnd(d, g_h, &s, nullptr, nullptr, &sc);
    long occultees = 0;
    for (long n = 0;; n++) {
        ID3D11Texture2D* t; sc->GetBuffer(0, IID_PPV_ARGS(&t));
        ID3D11RenderTargetView* v; d->CreateRenderTargetView(t, nullptr, &v);
        for (int i = 0; i < 24; i++) {  // un ciel en bandes
            float k = i / 23.f, coul[4]{0.12f + 0.8f * k, 0.1f + 0.35f * k, 0.35f + 0.05f * k, 1};
            RECT r{0, g_hh * i / 24, g_l, g_hh * (i + 1) / 24};
            c1->ClearView(v, coul, &r, 1);
        }
        auto carre = [&](int x, int y, int l, int h, float a, float b, float cc) { float q[4]{a, b, cc, 1}; RECT r{x, y, x + l, y + h}; c1->ClearView(v, q, &r, 1); };
        // Un coin de couleur différente à chaque angle : on voit si l'image est entière et dans le bon sens.
        int m = g_hh / 12;
        carre(0, 0, m, m, 1, 0, 0); carre(g_l - m, 0, m, m, 0, 1, 0); carre(0, g_hh - m, m, m, 0, 0.4f, 1); carre(g_l - m, g_hh - m, m, m, 1, 1, 0);
        carre(int((n * 9) % g_l), g_hh / 2, 60, 60, 1, 1, 1);  // bouge à chaque image
        v->Release(); t->Release();
        if (sc->Present(1, 0) == DXGI_STATUS_OCCLUDED) { if (!occultees++) puts("image dite cachée par Windows"); Sleep(15); }
        g_images++;
        for (int k : {VK_F12, VK_F9, VK_F10}) {  // comme tequila : état lu seulement quand le jeu est devant
            static bool avant[256];
            DWORD pid; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            bool bas = pid == GetCurrentProcessId() && GetAsyncKeyState(k) < 0;
            if (bas && !avant[k]) g_vues[k]++;
            avant[k] = bas;
        }
    }
}

void photo(const std::wstring& fichier) {
    HDC e = GetDC(nullptr), m = CreateCompatibleDC(e);
    HBITMAP b = CreateCompatibleBitmap(e, g_l, g_hh);
    SelectObject(m, b);
    POINT p{};
    ClientToScreen(g_h, &p);
    BitBlt(m, 0, 0, g_l, g_hh, e, p.x, p.y, SRCCOPY | CAPTUREBLT);
    CLSID png; CLSIDFromString(L"{557cf406-1a04-11d3-9a73-0000f81ef32e}", &png);
    { Gdiplus::Bitmap i(b, nullptr); i.Save(fichier.c_str(), &png); }
    DeleteDC(m); DeleteObject(b); ReleaseDC(nullptr, e);
}

struct Ui { HWND vue = nullptr, fond = nullptr; };
Ui interfaceDe() {
    static Ui u;
    u = {};
    EnumWindows([](HWND h, LPARAM) -> BOOL {
        wchar_t t[64], c[64]; GetWindowTextW(h, t, 64); GetClassNameW(h, c, 64);
        if (wcsncmp(c, L"WindowsForms", 12)) return TRUE;  // le moteur web a sa propre fenêtre « ViceCut »
        RECT r, a; GetWindowRect(h, &r); GetWindowRect(g_h, &a);
        // Seulement celle posée sur notre fenêtre : le vrai jeu a peut-être la sienne.
        if (r.left != a.left || r.top != a.top) return TRUE;
        if (!wcscmp(t, L"ViceCut")) u.vue = h;
        if (!wcscmp(t, L"ViceCut (image)")) u.fond = h;
        return TRUE;
    }, 0);
    return u;
}
const char* quiDevant() {
    HWND h = GetForegroundWindow();
    DWORD pid; GetWindowThreadProcessId(h, &pid);
    if (pid == GetCurrentProcessId()) return "jeu";
    if (h && h == interfaceDe().vue) return "interface";
    static char autre[256];
    char titre[96], classe[96];
    GetWindowTextA(h, titre, 96); GetClassNameA(h, classe, 96);
    snprintf(autre, sizeof autre, "autre[pid %lu, %s, %s]", pid, classe, titre);
    return autre;
}
/// La copie du coeur en cours : la dernière chargée.
bool (*toucheCoeur())(DWORD, bool, bool, int) {
    for (int i = 99; i > 0; i--)
        if (HMODULE m = GetModuleHandleW((L"coeur-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(i) + L".dll").c_str()))
            return reinterpret_cast<bool (*)(DWORD, bool, bool, int)>(GetProcAddress(m, "vicecut_touche"));
    return nullptr;
}

decltype(&::ReadFile) g_lireAvant;
decltype(&::GetOverlappedResultEx) g_finAvant;
BOOL WINAPI lireDessus(HANDLE h, LPVOID t, DWORD n, LPDWORD lu, LPOVERLAPPED o) { return g_lireAvant(h, t, n, lu, o); }
BOOL WINAPI finDessus(HANDLE h, LPOVERLAPPED o, LPDWORD n, DWORD ms, BOOL a) { return g_finAvant(h, o, n, ms, a); }
bool parDessus() {
    auto base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    int faits = 0;
    for (auto d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[1].VirtualAddress); d->Name; d++)
        for (auto n = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk), a = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk); n->u1.AddressOfData; n++, a++) {
            if (IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal)) continue;
            auto nom = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + n->u1.AddressOfData)->Name;
            void *neuf = !strcmp(nom, "ReadFile") ? reinterpret_cast<void*>(lireDessus) : !strcmp(nom, "GetOverlappedResultEx") ? reinterpret_cast<void*>(finDessus) : nullptr;
            if (!neuf) continue;
            DWORD av;
            VirtualProtect(&a->u1.Function, 8, PAGE_READWRITE, &av);
            void* vieux = reinterpret_cast<void*>(a->u1.Function);
            if (neuf == reinterpret_cast<void*>(lireDessus)) g_lireAvant = reinterpret_cast<decltype(g_lireAvant)>(vieux);
            else g_finAvant = reinterpret_cast<decltype(g_finAvant)>(vieux);
            a->u1.Function = reinterpret_cast<ULONGLONG>(neuf), faits++;
        }
    return faits == 2;
}

/// Remet les vraies fonctions de Windows là où ViceCut avait mis les siennes.
bool remettre() {
    auto base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    HMODULE k = GetModuleHandleW(L"kernel32.dll");
    int faits = 0;
    for (auto d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + nt->OptionalHeader.DataDirectory[1].VirtualAddress); d->Name; d++)
        for (auto n = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk), a = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk); n->u1.AddressOfData; n++, a++) {
            if (IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal)) continue;
            auto nom = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + n->u1.AddressOfData)->Name;
            if (strcmp(nom, "ReadFile") && strcmp(nom, "GetOverlappedResultEx")) continue;
            DWORD av;
            VirtualProtect(&a->u1.Function, 8, PAGE_READWRITE, &av);
            a->u1.Function = reinterpret_cast<ULONGLONG>(GetProcAddress(k, nom)), faits++;
        }
    return faits == 2;
}

void ordres() {
    std::string ligne;
    while (std::getline(std::cin, ligne)) {
        std::istringstream s(ligne);
        std::string o; s >> o;
        if (o == "attendre") { int ms; s >> ms; Sleep(ms); }
        else if (o == "touche") {
            int vk, ou; std::string maj; s >> vk >> ou >> maj;
            auto f = toucheCoeur();
            bool r = f && f(vk, true, maj == "maj", ou);
            if (f) f(vk, false, false, ou);
            printf("touche %d : %s\n", vk, r ? "retenue" : "laissée");
        } else if (o == "frappe") {
            int vk; s >> vk;
            if (!strncmp(quiDevant(), "autre", 5)) { puts("frappe refusée : un autre programme est devant"); continue; }
            keybd_event(BYTE(vk), BYTE(MapVirtualKeyW(vk, 0)), 0, 0); Sleep(80); keybd_event(BYTE(vk), BYTE(MapVirtualKeyW(vk, 0)), KEYEVENTF_KEYUP, 0);
        } else if (o == "manette") {
            unsigned a, b, c; s >> std::hex >> a >> b >> c;
            BYTE r[64]{1, 128, 128, 128, 128}; DWORD n;
            r[8] = BYTE(a), r[9] = BYTE(b), r[10] = BYTE(c); WriteFile(g_tuyau, r, 64, &n, nullptr); Sleep(60);
            r[8] = 8, r[9] = r[10] = 0; WriteFile(g_tuyau, r, 64, &n, nullptr);
        } else if (o == "suite") {  // suite <a> <b> <a> <b>… : des rapports à la file, 60 ms chacun, puis tout relâché ; dit ce que le jeu en a vu
            unsigned a, b; DWORD n; BYTE r[64]{1, 128, 128, 128, 128}; g_boutons = 0;
            while (s >> std::hex >> a >> b) r[8] = BYTE(a), r[9] = BYTE(b), WriteFile(g_tuyau, r, 64, &n, nullptr), Sleep(60);
            r[8] = 8, r[9] = 0; WriteFile(g_tuyau, r, 64, &n, nullptr); Sleep(60);
            printf("suite : le jeu a vu croix=%x boutons=%x\n", g_boutons & 0xFF, g_boutons >> 8 & 0xFF);
        } else if (o == "pardessus") {  // un autre module se place par-dessus ViceCut, comme RTX40MFG dans le vrai lanceur
            printf("pardessus : %d\n", int(parDessus()));
        } else if (o == "ecraser") {  // un module d'avant ViceCut se réinstalle sans passer par lui, comme MFG Unlocker une seconde après le lancement
            printf("ecraser : %d\n", int(remettre()));
        } else if (o == "labo") {
            std::string reste; std::getline(s, reste); reste = reste.substr(reste.find_first_not_of(' ')) + "\n";
            const std::wstring nom = L"\\\\.\\pipe\\vicecut-labo-" + std::to_wstring(GetCurrentProcessId());
            HANDLE p = INVALID_HANDLE_VALUE;  // le labo remet son tuyau en place après chaque client : on réessaie un peu
            for (int i = 0; i < 75 && p == INVALID_HANDLE_VALUE; i++) {
                WaitNamedPipeW(nom.c_str(), 200);
                p = CreateFileW(nom.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
                if (p == INVALID_HANDLE_VALUE) Sleep(20);
            }
            if (p == INVALID_HANDLE_VALUE) { printf("labo fermé (%lu)\n", GetLastError()); continue; }
            DWORD n; char t[2048]{}; WriteFile(p, reste.data(), DWORD(reste.size()), &n, nullptr);
            ReadFile(p, t, sizeof t - 1, &n, nullptr); printf("labo> %s", t); CloseHandle(p);
        } else if (o == "devant") { SetForegroundWindow(g_h); }
        else if (o == "clic") {
            int x, y; s >> x >> y;
            HWND v = interfaceDe().vue; LPARAM p = MAKELPARAM(x, y);
            PostMessageW(v, WM_MOUSEMOVE, 0, p); Sleep(60); PostMessageW(v, WM_LBUTTONDOWN, MK_LBUTTON, p); Sleep(40); PostMessageW(v, WM_LBUTTONUP, 0, p);
        } else if (o == "photo") { std::string f; s >> f; photo(std::wstring(f.begin(), f.end())); printf("photo %s\n", f.c_str()); }
        else if (o == "etat") {
            Ui u = interfaceDe();
            if (HMODULE v = GetModuleHandleW(L"ViceHook.dll")) {
                auto f = [&](const char* n) { auto p = reinterpret_cast<long (*)()>(GetProcAddress(v, n)); return p ? p() : -9; };
                printf("vicehook: vitesse=%ld appels=%ld scripts=%ld  ", f("fauxEchelle"), f("fauxAppels"), f("fauxScripts"));
            }
            printf("devant=%s menu_ou_editeur=%d image=%d images=%ld F12=%d F9=%d F10=%d manette_vue=%06x rapports=%ld\n", quiDevant(), u.vue && IsWindowVisible(u.vue), u.fond && IsWindowVisible(u.fond), g_images.load(), g_vues[VK_F12].load(), g_vues[VK_F9].load(), g_vues[VK_F10].load(), g_boutons.exchange(0), g_rapports.load());
        } else if (o == "monde") {
            if (HMODULE v = GetModuleHandleW(L"ViceHook.dll")) printf("monde> %s\n", reinterpret_cast<const char* (*)()>(GetProcAddress(v, "fauxMonde"))());
            if (HMODULE v = GetModuleHandleW(L"ViceHook.dll")) printf("monde> %s\n", reinterpret_cast<const char* (*)()>(GetProcAddress(v, "fauxGens"))());
            if (HMODULE v = GetModuleHandleW(L"ViceHook.dll")) if (auto f = reinterpret_cast<const char* (*)()>(GetProcAddress(v, "fauxReserve"))) printf("monde> %s\n", f());
        } else if (o == "libres") {  // libres <n> : le jeu prend des places de script jusqu'à n'en laisser que n ; -1, il les rend
            int n = -1;
            s >> n;
            if (auto f = reinterpret_cast<void (*)(int)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "fauxServir"))) f(n);
            else printf("libres> ce faux ViceHook est compilé sans FAUX_RESERVE\n");
        } else if (o == "abimer") {  // abimer <véhicule>
            unsigned long long e = 0;
            s >> e;
            if (auto f = reinterpret_cast<void (*)(uint64_t)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "fauxAbimer"))) f(e);
        } else if (o == "mains") {  // mains <personnage> <arme> : 0, il l'a rangée ; -1, il ne l'a plus
            unsigned long long e = 0;
            long long arme = 0;
            s >> e >> arme;
            if (auto f = reinterpret_cast<void (*)(uint64_t, long long)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "fauxMains"))) f(e, arme);
        } else if (o == "montrer" || o == "cache") {  // montrer <entité> de force ; cache <entité> ? 1 ou 0
            unsigned long long e = 0;
            s >> e;
            HMODULE v = GetModuleHandleW(L"ViceHook.dll");
            if (o == "montrer") reinterpret_cast<void (*)(uint64_t)>(GetProcAddress(v, "fauxMontrer"))(e);
            else printf("%llu caché : %d\n", e, reinterpret_cast<int (*)(uint64_t)>(GetProcAddress(v, "fauxCache"))(e));
        } else if (o == "vehicules") {
            if (auto f = reinterpret_cast<const char* (*)()>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "fauxVehicules"))) printf("véhicules visibles : %s\n", f()), fflush(stdout);
        } else if (o == "partir") {
            unsigned long long a, b; s >> a >> b;
            if (HMODULE v = GetModuleHandleW(L"ViceHook.dll")) reinterpret_cast<void (*)(uint64_t, uint64_t)>(GetProcAddress(v, "fauxPartir"))(a, b);
        } else if (o == "arret") {  // le mod s'arrête, comme avant un rechargement
            HMODULE t[512]; DWORD n = 0;
            if (K32EnumProcessModules(GetCurrentProcess(), t, sizeof t, &n))
                for (DWORD k = 0; k < std::min<DWORD>(n / sizeof *t, 512); k++)
                    if (auto f = GetProcAddress(t[k], "vicecut_arreter")) { reinterpret_cast<void (*)()>(f)(), puts("mod arrêté"); break; }
        } else if (o == "fin") break;
        fflush(stdout);
    }
    PostMessageW(g_h, WM_CLOSE, 0, 0);
}
}  // namespace

int wmain(int n, wchar_t** a) {
    SetConsoleOutputCP(CP_UTF8);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (n < 6) return 2;
    ULONG_PTR jeton; Gdiplus::GdiplusStartupInput gi; Gdiplus::GdiplusStartup(&jeton, &gi, nullptr);
    if (GetEnvironmentVariableW(L"FAUX_VICEHOOK", nullptr, 0)) {
        wchar_t ici[MAX_PATH]; GetModuleFileNameW(nullptr, ici, MAX_PATH); *wcsrchr(ici, L'\\') = 0;
        if (!LoadLibraryW((std::wstring(ici) + L"\\ViceHook.dll").c_str())) return puts("faux ViceHook absent"), 4;
    }
    if (!LoadLibraryW((std::wstring(a[1]) + L"\\vicecut.dll").c_str())) return printf("vicecut.dll : erreur %lu\n", GetLastError()), 3;
    g_l = _wtoi(a[4]); g_hh = _wtoi(a[5]);
    WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"FauxJeu"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&c);
    if (GetEnvironmentVariableW(L"FAUX_ACCUEIL", nullptr, 0)) {  // un écran d'accueil d'abord, comme un vrai démarrage
        HWND a0 = CreateWindowExW(0, L"FauxJeu", L"Accueil", WS_POPUP, _wtoi(a[2]), _wtoi(a[3]), 700, 400, nullptr, nullptr, c.hInstance, nullptr);
        ShowWindow(a0, SW_SHOWNOACTIVATE);
        Sleep(2000);
    }
    g_h = CreateWindowExW(0, L"FauxJeu", L"Faux jeu", WS_POPUP, _wtoi(a[2]), _wtoi(a[3]), g_l, g_hh, nullptr, nullptr, c.hInstance, nullptr);
    ShowWindow(g_h, SW_SHOWNOACTIVATE);
    SetWindowPos(g_h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);  // comme tequila en plein écran
    std::thread(dessiner).detach();
    std::thread(ordres).detach();
    if (GetEnvironmentVariableW(L"FAUX_MANETTE", nullptr, 0)) std::thread(lireManette).detach();
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    puts("faux jeu fermé");
    fflush(stdout);
    ExitProcess(0);
}
