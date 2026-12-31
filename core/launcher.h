// Où est le code du lanceur. En version classique, c'est tequila.exe ; en version native, le programme est le jeu lui-même et le lanceur vit dans une DLL à
// côté. Chaque réglage que ViceCut lui emprunte (manette, DLSS, compteur) se cherche dans tous ceux-là : le premier où on le trouve est le bon.
#pragma once
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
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

inline int32_t mot(const uint8_t* q) { int32_t v; return memcpy(&v, q, 4), v; }
/// La fonction qui contient P, d'après la table du module B : [début, fin[.
inline bool fonctionDe(const uint8_t* b, const uint8_t* p, const uint8_t*& de, const uint8_t*& fin) {
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& t = e->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    const auto* f = reinterpret_cast<const RUNTIME_FUNCTION*>(b + t.VirtualAddress);
    const DWORD taille = e->OptionalHeader.SizeOfImage, ou = DWORD(p - b);
    const auto* const bout = f + t.Size / sizeof *f;
    const auto* x = std::upper_bound(f, bout, ou, [](DWORD v, const RUNTIME_FUNCTION& r) { return v < r.BeginAddress; });
    if (!t.VirtualAddress || x == f || ou >= (--x)->EndAddress) return false;
    DWORD d = x->BeginAddress, g = x->EndAddress;
    RUNTIME_FUNCTION r = *x;
    for (int i = 0; i < 32 && r.UnwindData + 4 < taille && b[r.UnwindData] >> 3 & UNW_FLAG_CHAININFO; i++) {  // un morceau : il renvoie au précédent
        const uint8_t* const u = b + r.UnwindData;
        memcpy(&r, u + 4 + 2 * ((u[2] + 1) & ~1), sizeof r);
        d = (std::min)(d, r.BeginAddress), g = (std::max)(g, r.EndAddress);
    }
    return g <= taille && d < g && (de = b + d, fin = b + g, true);
}

/// N octets tels que le fichier de ce module les donne, avant que le programme n'y touche.
inline bool dOrigine(const uint8_t* b, const uint8_t* a, void* vers, DWORD n) {
    const auto* e = reinterpret_cast<const IMAGE_NT_HEADERS*>(b + reinterpret_cast<const IMAGE_DOS_HEADER*>(b)->e_lfanew);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(e);
    const size_t ici = size_t(a - b);
    for (int i = 0; i < e->FileHeader.NumberOfSections; i++) {
        if (ici < s[i].VirtualAddress || ici + n > size_t(s[i].VirtualAddress) + s[i].SizeOfRawData) continue;
        wchar_t nom[MAX_PATH];
        const DWORD l = GetModuleFileNameW(reinterpret_cast<HMODULE>(const_cast<uint8_t*>(b)), nom, MAX_PATH);
        if (!l || l == MAX_PATH) return false;
        const HANDLE f = CreateFileW(nom, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        DWORD lus = 0;
        const bool oui = SetFilePointer(f, LONG(s[i].PointerToRawData + (ici - s[i].VirtualAddress)), nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER && ReadFile(f, vers, n, &lus, nullptr);
        return CloseHandle(f), oui && lus == n;
    }
    return false;
}
inline std::wstring variable(const wchar_t* nom) {
    wchar_t t[1024];
    const DWORD n = GetEnvironmentVariableW(nom, t, 1024);
    return n && n < 1024 ? std::wstring(t, n) : L"";
}
/// Ce que le joueur a réglé dans le lanceur, par le nom que ce réglage a dans settings.ini. Vide : pas écrit, le lanceur garde sa valeur de base.
inline std::string reglage(const std::string& nom) {
    const std::wstring racine = variable(L"LARP_DATA_DIR");
    if (racine.empty()) return "";
    std::wstring lui;
    FILETIME quand{};
    const auto voir = [&](const std::wstring& f) {
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (lui.empty() || CompareFileTime(&a.ftLastWriteTime, &quand) > 0)) lui = f, quand = a.ftLastWriteTime;
    };
    voir(racine + L"\\settings.ini");
    WIN32_FIND_DATAW d;
    if (const HANDLE h = FindFirstFileW((racine + L"\\*").c_str(), &d); h != INVALID_HANDLE_VALUE) {
        do if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && d.cFileName[0] != L'.') voir(racine + L"\\" + d.cFileName + L"\\settings.ini"); while (FindNextFileW(h, &d));
        FindClose(h);
    }
    std::ifstream f(lui.c_str());
    const auto net = [](std::string s) {
        while (!s.empty() && strchr(" \t\r\"", s.back())) s.pop_back();
        s.erase(0, (std::min)(s.size(), s.find_first_not_of(" \t\"")));
        for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32;
        return s;
    };
    for (std::string l; !lui.empty() && std::getline(f, l);)
        if (const size_t e = l.find('='); e != std::string::npos && net(l.substr(0, e)) == nom) return net(l.substr(e + 1));
    return "";
}
}  // namespace lanceur
