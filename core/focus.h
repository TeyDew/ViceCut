// La génération d'images de NVIDIA (celle que tequila met en route) s'arrête dès que la fenêtre du jeu n'est plus devant :
// « DLSS-G disabled: window not focused ». Or l'éditeur est une autre fenêtre, posée devant le jeu : l'aperçu retombait à une
// image affichée par image calculée, au lieu de quatre. Pour ce module seulement, l'interface de ViceCut compte comme le jeu.
// Avec une vraie autre fenêtre devant (Alt+Tab), rien ne change : la génération s'arrête, comme d'habitude.
//
// Rien n'est changé dans les fichiers de NVIDIA : seule la case d'import du module, en mémoire, est détournée, puis rendue.
#pragma once
#include "memory_query.h"

namespace focus {
using DevantFn = HWND(WINAPI*)();
inline DevantFn g_vraie;
inline void** g_case;
inline std::atomic<HWND> g_jeu{nullptr};
inline std::atomic<DWORD> g_interface{0};
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_force{false};  // labo : comme si le jeu était toujours devant
inline std::atomic<bool> g_sansInvention{false};  // l'export : aucune image inventée, le jeu compte comme derrière

inline HWND WINAPI devant() {
    g_dedans++;
    HWND h = g_vraie();
    if (g_sansInvention) h = GetDesktopWindow();
    else if (g_force && g_jeu) h = g_jeu;
    else if (const DWORD i = g_interface; h && i) {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid == i) h = g_jeu;
    }
    g_dedans--;
    return h;
}
/// À chaque ouverture de l'éditeur : le module n'est là que si la génération d'images a servi. Vrai s'il vient d'être détourné.
inline bool accrocher() {
    if (g_case) return false;
    void** c = memoire::caseDe(GetModuleHandleW(L"sl.common.dll"), "GetForegroundWindow");
    const HMODULE u = GetModuleHandleW(L"user32.dll");
    void* v = u ? reinterpret_cast<void*>(GetProcAddress(u, "GetForegroundWindow")) : nullptr;
    if (!c || !v || (*c != v && !memoire::ancienneCopie(*c))) return false;  // un autre l'a peut-être déjà détournée
    g_vraie = reinterpret_cast<DevantFn>(v);
    if (!memoire::ecrire(c, reinterpret_cast<void*>(&devant), *c)) return false;
    g_case = c;
    return true;
}
/// Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    if (!g_case) return true;
    if (!memoire::ecrire(g_case, reinterpret_cast<void*>(g_vraie), reinterpret_cast<void*>(&devant))) return false;
    g_case = nullptr;
    Sleep(50);
    for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
    return !g_dedans;
}
}  // namespace focus
