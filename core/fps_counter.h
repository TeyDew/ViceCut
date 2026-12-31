// Le compteur d'images par seconde de tequila (F9), éteint le temps d'un export : il est dessiné sur l'image du jeu, donc dans la vidéo.
//
// tequila garde son mode dans un nombre : 0 éteint, puis de plus en plus complet, et F9 l'augmente d'un (il le lit modulo 3, ou 4 depuis la 0.8 selon ses réglages). -1 : pas encore lu, il regarde alors la
// variable LARP_PERF_OVERLAY. C'est par elle qu'on le trouve (tequila 0.6.0) :
//   mov eax,[mode] ; cmp eax,-1 ; jne ; ... ; lea rdx,"LARP_PERF_OVERLAY"   (depuis la 0.8, il lit d'abord deux réglages)
// Depuis la 1.0.0, une petite fonction lit cette variable, et tous ceux qui l'appellent rangent sa réponse dans le nombre s'il vaut encore -1 :
//   call lire ; mov ecx,eax ; mov eax,-1 ; lock cmpxchg [mode],ecx
// On cherche donc cette fonction, puis ce que ses appels remplissent : ils doivent tous dire la même adresse.
//
// La touche n'est plus toujours F9 : la version native a un réglage, « overlay_key », et elle la reçoit par sa fenêtre (WM_KEYDOWN) au lieu de lire l'état
// du clavier. On essaie les deux voies, et le nombre dit laquelle a marché.
// Absent ou différent : rien n'est changé, et la page le dit (visible).
#pragma once
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "focus.h"
#include "launcher.h"

namespace compteur {
inline volatile LONG* g_mode;
inline HMODULE g_module;  // celui qui a ce compteur
inline int g_etat;  // 0 pas cherché, 1 trouvé, -1 absent
inline LONG g_avant;  // le mode du joueur, entre 0 et TOUR
inline bool g_mis;
inline std::atomic<bool> g_reste{false};  // affiché malgré nous : la page le dit
inline std::mutex g_verrou;

/// Depuis la 1.0.0 : les fonctions qui nomment la variable, puis le nombre que remplissent leurs appels. Un seul, sinon rien.
inline const uint8_t* parLaFonction(const uint8_t* b, const uint8_t* de, const uint8_t* fin, const uint8_t* bout, const char* nom, size_t n) {
    std::vector<const uint8_t*> lire;
    const uint8_t* mode = nullptr;
    for (const uint8_t* p = de; p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0x8D, size_t(fin - p - 64)));
        if (!p) break;
        if (p == de || (p[-1] != 0x48 && p[-1] != 0x4C) || (p[1] & 0xC7) != 0x05) continue;
        const uint8_t *const a = p + 6 + lanceur::mot(p + 2), *d, *f;
        if (a < b || a > bout || memcmp(a, nom, n) || !lanceur::fonctionDe(b, p, d, f)) continue;
        lire.push_back(d);
    }
    for (const uint8_t* p = de; !lire.empty() && p + 64 < fin; p++) {
        p = static_cast<const uint8_t*>(memchr(p, 0xE8, size_t(fin - p - 64)));
        if (!p) break;
        if (std::find(lire.begin(), lire.end(), p + 5 + lanceur::mot(p + 1)) == lire.end()) continue;
        for (const uint8_t* q = p + 5; q < p + 40; q++) {
            if (q[0] != 0xF0 || q[1] != 0x0F || q[2] != 0xB1 || (q[3] & 0xC7) != 0x05) continue;
            const uint8_t* const a = q + 8 + lanceur::mot(q + 4);
            if (a < b || a > bout || (mode && mode != a)) return nullptr;
            mode = a;
            break;
        }
    }
    return mode;
}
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
    const uint8_t* const mode = trouve ? vers(trouve + 2) : parLaFonction(b, de, fin, bout, NOM, sizeof NOM - 1);
    if (!mode || (reinterpret_cast<uintptr_t>(mode) & 3)) return false;
    g_mode = reinterpret_cast<volatile LONG*>(const_cast<uint8_t*>(mode));
    return g_module = module, *g_mode >= -1 && *g_mode < 100000;
}
inline bool essayer(HMODULE m) {
    __try { return chercher(m); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool trouver() {
    if (!g_etat) g_etat = lanceur::chercher([](HMODULE m) { return essayer(m); }) ? 1 : -1;
    return g_etat > 0;
}
inline int laTouche();
/// Quand son nombre reste introuvable : le joueur l'a-t-il laissé affiché ? C'est écrit dans ses réglages.
inline bool visible() {
    const std::string s = lanceur::reglage("overlay_mode");
    return !s.empty() && s != "off" && s != "0";
}
/// La page d'export demande si la vidéo sera nette : faux si on sait déjà ne pas pouvoir l'éteindre.
inline bool possible() {
    if (!trouver()) return !visible();
    return *g_mode < 0 || *g_mode % TOUR == 0 || (!g_reste && laTouche());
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
/// La touche du compteur, choisie par le joueur. 0 : il n'en a pas mis.
inline int laTouche() {
    std::string s;
    for (const wchar_t c : lanceur::variable(L"LARP_OVERLAY_KEY")) s += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    if (s.empty()) s = lanceur::reglage("overlay_key");
    if (s == "off") return 0;
    if (s.size() > 1 && s[0] == 'f') if (const int n = atoi(s.c_str() + 1); n >= 1 && n <= 24) return VK_F1 + n - 1;
    static constexpr struct { const char* nom; int vk; } T[]{{"insert", VK_INSERT}, {"home", VK_HOME}, {"end", VK_END}, {"pageup", VK_PRIOR}, {"pagedown", VK_NEXT}, {"pause", VK_PAUSE}, {"scrolllock", VK_SCROLL}};
    for (const auto& t : T) if (s == t.nom) return t.vk;
    return VK_F9;
}
inline int g_vk = VK_F9;
inline ToucheFn g_vraieTouche;
inline HWND g_fenetre;
inline std::atomic<bool> g_bas{false};
inline std::atomic<int> g_dedans{0}, g_lues{0}, g_frappes{0};
inline SHORT WINAPI touche(int vk) {
    g_dedans++;
    if (vk == g_vk) g_lues++;
    const SHORT r = vk == g_vk && g_bas ? SHORT(-0x8000) : vk == g_vk ? SHORT(0) : g_vraieTouche(vk);
    g_dedans--;
    return r;
}
inline HWND WINAPI devant() { return g_fenetre; }
/// La touche envoyée à la fenêtre du jeu, comme le fait Windows. Faux si tequila n'a pas suivi.
inline bool envoyer() {
    const HWND h = fenetre();
    const LONG avant = *g_mode;
    const LPARAM l = 1 | LPARAM(MapVirtualKeyW(UINT(g_vk), MAPVK_VK_TO_VSC)) << 16;
    DWORD_PTR rien;
    if (!h || !SendMessageTimeoutW(h, WM_NULL, 0, 0, SMTO_ABORTIFHUNG, 1000, &rien)) return false;  // figée, elle compterait la touche bien après nous
    if (!PostMessageW(h, WM_KEYDOWN, WPARAM(g_vk), l)) return false;
    for (int i = 0; i < 80 && *g_mode == avant; i++) Sleep(10);
    PostMessageW(h, WM_KEYUP, WPARAM(g_vk), l | 0xC0000000);
    return *g_mode != avant && ++g_frappes;
}
/// La touche vue enfoncée quand tequila lit le clavier, N fois. Faux si tequila n'a pas suivi.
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
/// Ce mode-là, en une frappe : le nombre est mis juste avant, et la touche y mène, panneau compris.
inline bool versLe(LONG mode) {
    if (!(g_vk = laTouche())) return false;
    const LONG avant = *g_mode;
    const bool natif = g_module != GetModuleHandleW(nullptr);
    for (int i = 0; i < 3; i++) {  // une touche comptée deux fois mène un cran trop loin : on recommence
        InterlockedExchange(g_mode, TOUR + mode - 1);
        if (!(natif ? envoyer() || appuyer(1) : appuyer(1) || envoyer())) break;
        if (*g_mode % TOUR == mode) return true;
    }
    InterlockedExchange(g_mode, avant);
    return false;
}
inline void eteindre() {
    std::lock_guard<std::mutex> g(g_verrou);
    g_reste = false;
    if (g_mis && *g_mode % TOUR == 0) return;
    if (!trouver()) return void(g_reste = visible());
    if (*g_mode < 0 || *g_mode % TOUR == 0) return;
    g_avant = *g_mode % TOUR, g_mis = versLe(0), g_reste = !g_mis;
}
/// Le choix du joueur, sauf s'il en a fait un autre entre-temps.
inline void rendre() {
    std::lock_guard<std::mutex> g(g_verrou);
    if (g_mis && (*g_mode % TOUR != 0 || versLe(g_avant))) g_mis = false;  // raté : on réessaiera
}
}  // namespace compteur
