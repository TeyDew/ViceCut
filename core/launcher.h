// Où est le code du lanceur. En version classique, c'est tequila.exe ; en version native, le programme est le jeu lui-même et le lanceur vit dans une DLL à
// côté. Chaque réglage que ViceCut lui emprunte (manette, DLSS, compteur) se cherche dans tous ceux-là : le premier où on le trouve est le bon.
#pragma once
#include <windows.h>

#include <vector>

namespace lanceur {
/// Le programme, puis les DLL des versions natives connues (Tequila, larp-more-better). Une de plus se met ici.
inline std::vector<HMODULE> modules() {
    std::vector<HMODULE> r{GetModuleHandleW(nullptr)};
    for (const wchar_t* nom : {L"tequila_native.dll", L"larp_runtime.dll", L"larp_hal.dll"})
        if (const HMODULE m = GetModuleHandleW(nom)) r.push_back(m);
    return r;
}
/// ESSAI(module) jusqu'au premier qui répond oui.
template <class F>
bool chercher(F essai) {
    for (const HMODULE m : modules()) if (essai(m)) return true;
    return false;
}
inline bool natif() { return modules().size() > 1; }
}  // namespace lanceur
