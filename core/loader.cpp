// vicecut.dll : le seul fichier que tequila charge (dossier mods). Il lance une copie de vicecut\coeur.dll
// et la remplace sur demande, ce qui laisse l'original libre d'être recompilé pendant la partie.
#include "loader.h"

#include <cstdio>
#include <string>

namespace {
HMODULE g_module;
Contexte g_ctx;

void journal(const wchar_t* texte) {
    static CRITICAL_SECTION* verrou = [] { auto* c = new CRITICAL_SECTION; InitializeCriticalSection(c); return c; }();
    SYSTEMTIME t;
    GetLocalTime(&t);
    char ligne[2048];
    int n = snprintf(ligne, sizeof ligne, "%02d:%02d:%02d.%03d  ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    int m = WideCharToMultiByte(CP_UTF8, 0, texte, -1, ligne + n, int(sizeof ligne) - n - 2, nullptr, nullptr);
    if (m <= 0) return;
    n += m - 1;
    ligne[n++] = '\r';
    ligne[n++] = '\n';
    EnterCriticalSection(verrou);
    HANDLE f = CreateFileW((std::wstring(g_ctx.dossier) + L"\\journal.txt").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD ecrit;
        WriteFile(f, ligne, DWORD(n), &ecrit, nullptr);
        CloseHandle(f);
    }
    LeaveCriticalSection(verrou);
}

/// Copie coeur.dll sous un nom neuf et la charge. Null si ça échoue.
HMODULE charger() {
    std::wstring d = g_ctx.dossier, copie = d + L"\\cache\\coeur-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(++g_ctx.tour) + L".dll";
    // Une compilation est peut-être en train d'écrire le fichier : on lui laisse une seconde.
    bool ok = false;
    for (int i = 0; i < 10 && !(ok = CopyFileW((d + L"\\coeur.dll").c_str(), copie.c_str(), FALSE)); i++) Sleep(100);
    HMODULE m = ok ? LoadLibraryW(copie.c_str()) : nullptr;
    if (!m) journal((L"coeur.dll ne se charge pas (erreur " + std::to_wstring(GetLastError()) + L")").c_str());
    return m;
}
bool lancer(HMODULE m) {
    auto demarrer = m ? reinterpret_cast<Demarrer>(GetProcAddress(m, "vicecut_demarrer")) : nullptr;
    return demarrer && demarrer(&g_ctx);
}

bool la(const std::wstring& f) { return GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES; }

/// Jusqu'à la 1.6.0, le mod s'appelait Régie. Ses clips, le film et ses témoins viennent ici au premier lancement : déplacés sur
/// le même disque, jamais écrasés ni effacés. Ce qui ne peut pas venir reste dans l'ancien dossier.
void reprendreRegie(const std::wstring& d) {
    const std::wstring a = d.substr(0, d.find_last_of(L'\\')) + L"\\regie";
    if (!la(a)) return;
    if (GetModuleHandleW(L"regie.dll")) return journal(L"l'ancien mod Régie est encore chargé : retire regie.dll du dossier mods. Rien n'est repris de lui.");
    int clips = 0, restes = 0;
    if (la(a + L"\\prises")) {
        CreateDirectoryW((d + L"\\prises").c_str(), nullptr);
        WIN32_FIND_DATAW f;
        HANDLE h = FindFirstFileW((a + L"\\prises\\*").c_str(), &f);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                const std::wstring n = f.cFileName;
                if (!MoveFileW((a + L"\\prises\\" + n).c_str(), (d + L"\\prises\\" + n).c_str())) restes++;
                else if (n.size() > 6 && n.substr(n.size() - 6) == L".prise") clips++;
            } while (FindNextFileW(h, &f));
            FindClose(h);
        }
    }
    bool film = false;
    if (la(a + L"\\donnees") && !la(d + L"\\donnees"))  // l'interface de la partie d'avant se ferme peut-être encore
        for (int i = 0; i < 40 && !(film = MoveFileW((a + L"\\donnees").c_str(), (d + L"\\donnees").c_str())); i++) Sleep(250);
    for (const wchar_t* n : {L"\\labo", L"\\son-coupe"}) MoveFileW((a + n).c_str(), (d + n).c_str());
    if (clips || restes || film)
        journal((L"repris de Régie : " + std::to_wstring(clips) + L" clips" + (film ? L", le film" : L"") + (restes ? L" ; " + std::to_wstring(restes) + L" fichiers restés dans mods\\regie\\prises" : L"")).c_str());
    if (!film && la(a + L"\\donnees")) journal(L"le film de Régie n'a pas pu être repris, il est resté dans mods\\regie\\donnees");
}

DWORD WINAPI vie(void*) {
    std::wstring d = g_ctx.dossier;
    CreateDirectoryW((d + L"\\cache").c_str(), nullptr);
    // Les journaux des trois dernières parties restent : celui d'une partie qui a planté sert à comprendre pourquoi.
    for (int i = 3; i > 0; i--)
        MoveFileExW((d + (i > 1 ? L"\\journal-" + std::to_wstring(i - 1) + L".txt" : L"\\journal.txt")).c_str(), (d + L"\\journal-" + std::to_wstring(i) + L".txt").c_str(), MOVEFILE_REPLACE_EXISTING);
    reprendreRegie(d);
    // Copies des parties précédentes ; celles encore utilisées refusent simplement d'être effacées.
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((d + L"\\cache\\coeur-*.dll").c_str(), &f);
    if (h != INVALID_HANDLE_VALUE) {
        do DeleteFileW((d + L"\\cache\\" + f.cFileName).c_str());
        while (FindNextFileW(h, &f));
        FindClose(h);
    }
    g_ctx.recharger = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_ctx.journal = journal;
    HMODULE coeur = charger();
    if (!lancer(coeur)) return journal(L"ViceCut ne démarre pas."), 0;
    for (;;) {
        WaitForSingleObject(g_ctx.recharger, INFINITE);
        reinterpret_cast<Arreter>(GetProcAddress(coeur, "vicecut_arreter"))();
        HMODULE neuf = charger();
        wcscpy_s(g_ctx.annonce, L"Mod rechargé.");
        if (neuf && lancer(neuf)) {
            FreeLibrary(coeur);
            coeur = neuf;
        } else {
            // La nouvelle version est cassée : on garde l'ancienne plutôt que de laisser le jeu sans menu.
            if (neuf) FreeLibrary(neuf);
            journal(L"Nouvelle version inutilisable, retour à la précédente.");
            wcscpy_s(g_ctx.annonce, L"La nouvelle version ne se lance pas, l’ancienne est gardée.");
            lancer(coeur);
        }
    }
}
}  // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD raison, LPVOID) {
    if (raison != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(module);
    g_module = module;
    GetModuleFileNameW(module, g_ctx.dossier, MAX_PATH);
    if (wchar_t* p = wcsrchr(g_ctx.dossier, L'\\')) wcscpy_s(p, MAX_PATH - (p - g_ctx.dossier), L"\\vicecut");
    if (HANDLE fil = CreateThread(nullptr, 0, vie, nullptr, 0, nullptr)) CloseHandle(fil);
    return TRUE;
}
