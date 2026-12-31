// Le compteur d'images par seconde de tequila (F9), éteint le temps d'un export : il est dessiné sur l'image du jeu, donc dans la vidéo.
//
// tequila garde son mode dans un nombre : 0 éteint, puis de plus en plus complet, et F9 l'augmente d'un (il le lit modulo 3, ou 4 depuis la 0.8 selon ses réglages). -1 : pas encore lu, il regarde alors la
// variable LARP_PERF_OVERLAY. C'est par elle qu'on le trouve (tequila 0.6.0) :
//   mov eax,[mode] ; cmp eax,-1 ; jne ; ... ; lea rdx,"LARP_PERF_OVERLAY"   (depuis la 0.8, il lit d'abord deux réglages)
// Absent ou différent : rien n'est changé.
#pragma once
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>

#include "focus.h"
#include "launcher.h"

namespace compteur {
inline volatile LONG* g_mode;
inline HMODULE g_module;  // celui qui a ce compteur
inline int g_etat;  // 0 pas cherché, 1 trouvé, -1 absent
inline LONG g_avant;  // le mode du joueur, entre 0 et TOUR
inline bool g_mis;
inline std::mutex g_verrou;

constexpr LONG TOUR = 12;  // éteint aussi bien modulo 3 que modulo 4
inline bool chercher(HMODULE module) {
    static constexpr char NOM[] = "LARP_PERF_OVERLAY";
    const auto* b = reinterpret_cast<const uint8_t*>(module);
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(e);
    const uint8_t *de = nullptr, *fin = nullptr, *trouve = nullptr;
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".text", 6)) de = b + s[i].VirtualAddress, fin = de + s[i].Misc.VirtualSize;
    if (!de) return false;
    const auto vers = [](const uint8_t* q) { int32_t v; return memcpy(&v, q, 4), q + 4 + v; };
    const uint8_t* const bout = b + e->OptionalHeader.SizeOfImage - sizeof NOM;
    for (const uint8_t* p = de; p + 160 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x8B, size_t(fin - p - 160)));
        if (!p) break;
        if (p[1] != 0x05 || memcmp(p + 6, "\x83\xF8\xFF\x0F\x85", 5)) continue;
        bool lui = false;
        for (const uint8_t* q = p + 15; q < p + 128 && !lui; q++) {
            if (memcmp(q, "\x48\x8D\x15", 3)) continue;
            const uint8_t* const nom = vers(q + 3);
            lui = nom >= b && nom <= bout && !memcmp(nom, NOM, sizeof NOM - 1);
        }
        if (!lui) continue;
        if (trouve && vers(trouve + 2) != vers(p + 2)) return false;
        trouve = p;
    }
    if (!trouve) return false;
    g_mode = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(vers(trouve + 2)));
    return g_module = module, *g_mode >= -1 && *g_mode < 100000;
}
inline bool trouver() {
    if (!g_etat) {
        __try { g_etat = lanceur::chercher([](HMODULE m) { return chercher(m); }) ? 1 : -1; } __except (EXCEPTION_EXECUTE_HANDLER) { g_etat = -1; }
    }
    return g_etat > 0;
}
inline HWND fenetre() {
    if (const HWND h = focus::g_jeu) return h;  // connue dès que l'éditeur s'est ouvert
    struct Trouve { HWND h; LONG aire; } t{nullptr, 0};
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        auto& t = *reinterpret_cast<Trouve*>(p);
        DWORD pid = 0;
        RECT r;
        GetWindowThreadProcessId(h, &pid);
        if (pid == GetCurrentProcessId() && IsWindowVisible(h) && !GetWindow(h, GW_OWNER) && GetClientRect(h, &r) && r.right * r.bottom > t.aire &&
            !(GetWindowLongPtrW(h, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT))) t = {h, r.right * r.bottom};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&t));
    return t.h;
}
// Le panneau n'est retiré que par F9 : écrire le nombre le figeait sans l'effacer. tequila lit l'état des touches à intervalles, quand le jeu est devant.
// Le temps d'une frappe, et pour lui seul, F9 est donc enfoncée et le jeu est devant ; ni le clavier ni les fenêtres ne bougent.
using ToucheFn = SHORT(WINAPI*)(int);
inline ToucheFn g_vraieTouche;
inline HWND g_fenetre;
inline std::atomic<bool> g_bas{false};
inline std::atomic<int> g_dedans{0}, g_lues{0}, g_frappes{0};
inline SHORT WINAPI touche(int vk) {
    g_dedans++;
    if (vk == VK_F9) g_lues++;
    const SHORT r = vk == VK_F9 && g_bas ? SHORT(-0x8000) : vk == VK_F9 ? SHORT(0) : g_vraieTouche(vk);
    g_dedans--;
    return r;
}
inline HWND WINAPI devant() { return g_fenetre; }
/// F9, N fois. Faux si tequila n'a pas suivi.
inline bool appuyer(int n) {
    void **ct = memoire::caseDe(g_module, "GetAsyncKeyState"), **cd = memoire::caseDe(g_module, "GetForegroundWindow");
    g_fenetre = fenetre();
    if (!ct || !cd || !g_fenetre) return false;
    void *vt = *ct, *vd = *cd;
    g_vraieTouche = reinterpret_cast<ToucheFn>(vt), g_bas = false;
    if (!memoire::ecrire(ct, reinterpret_cast<void*>(&touche), vt)) return false;
    const bool oui = memoire::ecrire(cd, reinterpret_cast<void*>(&devant), vd);
    bool suivi = oui;
    for (; suivi && n > 0; n--) {
        const LONG avant = *g_mode;
        Sleep(60), g_bas = true;
        for (int i = 0; i < 80 && *g_mode == avant; i++) Sleep(10);
        g_bas = false, suivi = *g_mode != avant, g_frappes += suivi;
        Sleep(60);
    }
    if (oui) memoire::ecrire(cd, vd, reinterpret_cast<void*>(&devant));
    memoire::ecrire(ct, vt, reinterpret_cast<void*>(&touche));
    Sleep(30);
    while (g_dedans) Sleep(1);
    return suivi;
}
/// Ce mode-là, en une frappe : le nombre est mis juste avant, et F9 y mène, panneau compris.
inline void versLe(LONG mode) {
    const LONG avant = InterlockedExchange(g_mode, TOUR + mode - 1);
    if (!appuyer(1)) InterlockedCompareExchange(g_mode, avant, TOUR + mode - 1);
}
inline void eteindre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (g_mis || !trouver() || *g_mode < 0 || *g_mode % TOUR == 0) return;
    g_avant = *g_mode % TOUR, g_mis = true;
    versLe(0);
}
/// Le choix du joueur, sauf s'il en a fait un autre entre-temps.
inline void rendre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (g_mis && *g_mode % TOUR == 0) versLe(g_avant);
    g_mis = false;
}
}  // namespace compteur
