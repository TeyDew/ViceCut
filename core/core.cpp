// coeur.dll : ce que le mod fait dans le jeu. Pour l'instant : ouvrir l'interface (F12, ou R1 + flèche gauche sur la
// DualSense) et passer la main à tequila pour F9 et F10. L'enregistrement et les caméras viendront ici.
#include "loader.h"
#include "focus.h"
#include "controller.h"
#include "script.h"

#include <atomic>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
Contexte* g;
HMODULE g_module;
HANDLE g_stop, g_reveil;           // reveil : une touche ou un bouton à traiter
std::thread g_vie, g_touches, g_labo;
bool g_vice;                       // le script est confié à ViceHook
/// Les messages du script pour l'interface : c'est le fil du coeur qui les lui envoie.
struct Annonces {
    std::mutex v;
    std::vector<std::string> l;
    /// Un contour ou une place de caméra pas encore partis sont remplacés par les suivants : la page n'a que faire des anciens.
    void mettre(const std::string& m) {
        std::lock_guard<std::mutex> tenu(v);
        if (const std::string genre = m.substr(0, m.find(' ') + 1); genre == "forme " || genre == "oeil " || genre == "lueurs " || genre == "artifs " || (genre == "vise " && m[5] == 's'))
            for (std::string& x : l) if (x.rfind(genre, 0) == 0 && (genre != "vise " || x[5] == 's')) return void(x = m);
        l.push_back(m);
    }
    std::vector<std::string> prendre() { std::lock_guard<std::mutex> tenu(v); return std::exchange(l, {}); }
} g_annonces;
std::atomic<DWORD> g_filTouches{0};
std::atomic<HWND> g_jeu{nullptr};
std::atomic<DWORD> g_pidInterface{0};
std::atomic<int> g_menu{0};        // appuis sur la touche du menu pas encore transmis
std::atomic<int> g_garage{0};      // F11, ou L1 + R1 + flèche gauche : 1 au clavier, 2 à la manette
std::atomic<unsigned> g_boutons{0};  // boutons de la manette pas encore transmis
bool g_discret;                    // essais hors du jeu
std::atomic<int> g_rendre{0};      // touche F9 ou F10 à rejouer dans le jeu
std::atomic<HANDLE> g_versInterface{nullptr};

void journal(const std::wstring& t) { g->journal(t.c_str()); }

// ---------------------------------------------------------------- la fenêtre du jeu
HWND chercherJeu() {
    struct Trouve { HWND h; LONG aire; } t{nullptr, 0};
    EnumWindows([](HWND h, LPARAM p) -> BOOL {
        auto& t = *reinterpret_cast<Trouve*>(p);
        DWORD pid;
        GetWindowThreadProcessId(h, &pid);
        RECT r;
        if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindow(h, GW_OWNER) || !GetClientRect(h, &r)) return TRUE;
        // Même tri que tequila : les fenêtres d'outils et de surcouche ne sont pas le jeu.
        if (GetWindowLongPtrW(h, GWL_EXSTYLE) & (WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT)) return TRUE;
        if (r.right >= 640 && r.bottom >= 360 && r.right * r.bottom > t.aire) t = {h, r.right * r.bottom};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&t));
    return t.h;
}

// ---------------------------------------------------------------- le clavier
constexpr ULONG_PTR kMarque = 0x52474945;  // signe les touches que nous rejouons, pour ne pas les retenir
constexpr DWORD kTouche = VK_F12;           // libre dans le jeu, tequila, Menyoo et ViceHook
constexpr DWORD kPiste = VK_F8;             // mène la piste que l'on ajoute ; le reste du temps, elle va au jeu
enum class Devant { Autre, Jeu, Interface };
Devant devant() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid && pid == g_pidInterface) return Devant::Interface;
    return pid == GetCurrentProcessId() ? Devant::Jeu : Devant::Autre;
}

/// Le menu en jeu : ses touches ne vont pas au jeu, toutes les autres si. Vrai si celle-ci est à lui.
bool toucheMenu(DWORD vk, bool bas, Devant ou) {
    static bool tenue[256];
    const char* n = nullptr;
    // Pendant la saisie d'un texte, les lettres, les chiffres et l'espace sont pour elle ; le chiffre du pavé reste un chiffre.
    char lettre[]{"car.A"};
    lettre[4] = (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') ? char(vk) : vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9 ? char('0' + vk - VK_NUMPAD0) : vk == VK_SPACE ? '_' : 0;
    if (garage::saisie && (lettre[4] || vk == VK_BACK || vk == VK_DELETE)) n = lettre[4] ? lettre : "efface";
    else switch (vk) {
        case VK_UP: case VK_NUMPAD8: n = "haut"; break;
        case VK_DOWN: case VK_NUMPAD2: n = "bas"; break;
        case VK_LEFT: case VK_NUMPAD4: n = "gauche"; break;
        case VK_RIGHT: case VK_NUMPAD6: n = "droite"; break;
        case VK_RETURN: case VK_NUMPAD5: n = "ok"; break;
        case VK_BACK: case VK_ESCAPE: case VK_NUMPAD0: n = "retour"; break;
        case VK_PRIOR: case VK_NUMPAD9: n = "haut10"; break;
        case VK_NEXT: case VK_NUMPAD3: n = "bas10"; break;
        case VK_TAB:
            if (bas && (GetAsyncKeyState(VK_MENU) < 0 || GetAsyncKeyState(VK_LWIN) < 0)) return false;  // Alt+Tab et Windows+Tab restent à Windows
            n = GetAsyncKeyState(VK_SHIFT) < 0 ? "avant" : "apres";
            break;
        default: return !bas && std::exchange(tenue[vk & 255], false);  // une lettre encore enfoncée quand la saisie s'est finie
    }
    if (bas ? !garage::ouvert || ou != Devant::Jeu : !tenue[vk & 255]) return false;
    if (n == lettre && bas && (GetAsyncKeyState(VK_CONTROL) < 0 || GetAsyncKeyState(VK_LWIN) < 0) && !tenue[vk & 255]) return false;
    if (std::exchange(tenue[vk & 255], bas) != bas) g_annonces.mettre(std::string("nav ") + n + (bas ? " 1 clavier" : " 0 clavier")), SetEvent(g_reveil);
    return true;
}
/// Vrai si la touche doit s'arrêter ici, avant que le jeu la voie. Avec Maj, Ctrl ou Alt elle passe normalement.
bool toucheRetenue(DWORD vk, bool bas, bool majCtrlAlt, Devant ou) {
    static bool retenue[256];
    if (vk != kTouche && vk != kPiste && vk != VK_F9 && vk != VK_F10 && vk != VK_F11) return false;
    if (!bas) {
        if (vk == kPiste) couche::bouton(false);
        return std::exchange(retenue[vk], false);
    }
    if (retenue[vk]) return true;  // répétition
    if (majCtrlAlt || ou == Devant::Autre) return false;
    if (vk == kPiste) return couche::phase ? couche::bouton(true), retenue[vk] = true : false;
    if (vk == VK_F11 && ou != Devant::Jeu) return false;
    if (vk == kTouche) g_menu++;
    else if (vk == VK_F11) g_garage = 1;
    else if (ou == Devant::Interface) g_rendre = int(vk);
    else return false;  // F9 et F10 en jeu : c'est à tequila
    SetEvent(g_reveil);
    return retenue[vk] = true;
}

LRESULT CALLBACK crochetClavier(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION) {
        auto& k = *reinterpret_cast<KBDLLHOOKSTRUCT*>(lp);
        bool bas = wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN;
        if (k.dwExtraInfo != kMarque && toucheMenu(k.vkCode, bas, devant())) return 1;
        if (k.vkCode >= kPiste && k.vkCode <= VK_F12 && k.dwExtraInfo != kMarque) {
            auto tenue = [](int vk) { return GetAsyncKeyState(vk) < 0; };
            if (toucheRetenue(k.vkCode, bas, tenue(VK_SHIFT) || tenue(VK_CONTROL) || tenue(VK_MENU), devant())) return 1;
        }
    }
    return CallNextHookEx(nullptr, code, wp, lp);
}

void ecouterTouches() {
    // Tout le clavier de Windows passe par ce fil : il ne doit jamais attendre derrière un chargement du jeu.
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
    g_filTouches = GetCurrentThreadId();
    // Depuis tequila 1.0.0, Windows répond « module introuvable » (126) quand on lui donne celui de ViceCut. Cette écoute-là se fait dans ce fil : il lui
    // suffit d'un module qu'il connaît.
    HHOOK h = nullptr;
    DWORD e = 0;
    int essai = 0;
    for (HMODULE m : {HMODULE(g_module), GetModuleHandleW(L"user32.dll"), GetModuleHandleW(nullptr), HMODULE(nullptr)}) {
        if ((h = SetWindowsHookExW(WH_KEYBOARD_LL, crochetClavier, m, 0))) break;
        if (!essai++) e = GetLastError();
    }
    if (!h) journal(L"F12 indisponible (erreur " + std::to_wstring(e) + L")");
    else if (essai) journal(L"clavier écouté par un autre module (erreur " + std::to_wstring(e) + L", essai " + std::to_wstring(essai + 1) + L")");
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    if (h) UnhookWindowsHookEx(h);
}

/// Rejoue la touche une fois le jeu revenu devant, pour que tequila ouvre son propre panneau.
void rendreTouche(int vk) {
    for (int i = 0; i < 50 && devant() != Devant::Jeu; i++) Sleep(10);
    if (devant() != Devant::Jeu) return journal(L"le jeu n'est pas revenu devant, touche perdue");
    INPUT e{INPUT_KEYBOARD};
    e.ki.wVk = WORD(vk);
    e.ki.dwExtraInfo = kMarque;
    e.ki.wScan = WORD(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
    SendInput(1, &e, sizeof e);
    Sleep(70);  // tequila lit l'état des touches à intervalles : assez long pour être vu
    e.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &e, sizeof e);
}

/// Le menu en jeu, à la manette : la croix, ✕, ○, L1 et R1. Le reste va au jeu.
void naviguer(unsigned b, bool bas) {
    if (b & manette::Menu) b &= ~manette::CroixGauche;  // la flèche du geste n'est pas pour la liste
    if (b & manette::Piste) b &= ~manette::CroixDroite;
    static constexpr struct { unsigned b; const char* n; } T[]{{manette::CroixHaut, "haut"}, {manette::CroixBas, "bas"}, {manette::CroixGauche, "gauche"}, {manette::CroixDroite, "droite"},
                                                               {manette::Croix, "ok"}, {manette::Rond, "retour"}, {manette::L1, "avant"}, {manette::R1, "apres"}};
    for (const auto& t : T) if (b & t.b) g_annonces.mettre(std::string("nav ") + t.n + (bas ? " 1 manette" : " 0 manette"));
    SetEvent(g_reveil);
}
bool g_l1;
void boutonsLaches(unsigned b) {
    if (b & manette::L1) g_l1 = false;
    if (b & manette::Piste) couche::bouton(false);
    if (garage::ouvert) naviguer(b, false);
}
/// Appelée par le fil de tequila qui lit la manette : ne rien faire de long ici.
void boutonsManette(unsigned b) {
    if (b & manette::L1) g_l1 = true;
    if (!manette::cachee) {  // interface fermée : seul le geste du menu nous regarde
        if (!g_discret && devant() == Devant::Autre) return;
        if (garage::ouvert) naviguer(b, true);
        if (b & manette::Piste) couche::bouton(true);
        if (!(b &= manette::Menu)) return;
        if (g_l1) return g_garage = 2, void(SetEvent(g_reveil));
    }
    g_boutons |= b;
    SetEvent(g_reveil);
}

// ---------------------------------------------------------------- le programme qui affiche l'interface
struct Interface {
    PROCESS_INFORMATION p{};
    HANDLE tache = nullptr, ecrit = nullptr, lit = nullptr;
    std::thread lecteur;
};
Interface g_ui;

void dire(const char* ligne) {
    std::string t = std::string(ligne) + "\n";
    DWORD n;
    if (HANDLE h = g_versInterface) WriteFile(h, t.data(), DWORD(t.size()), &n, nullptr);
}

void recu(const std::string& l) {
    if (l.rfind("devant ", 0) == 0) {
        // Seul le programme actif peut donner le premier plan : c'est donc le jeu qui le fait.
        HWND h = reinterpret_cast<HWND>(std::stoll(l.substr(7)));
        if (devant() == Devant::Jeu && !SetForegroundWindow(h)) journal(L"l'interface n'a pas pu passer devant");
    } else if (l.rfind("visible ", 0) == 0) {
        manette::cachee = l[8] == '1';
    } else if (l.rfind("vue ", 0) == 0 && l.size() >= 7) {
        if (l[6] == '1' && couche::phase) couche::phase = couche::Rien;  // l'éditeur revient de lui-même : la piste est abandonnée
        script::pause = l[6] == '1';  // « vue <menu> <éditeur> » : l'éditeur met le monde en pause
        son::taire(g_vice && script::pause);
        if (focus::accrocher()) journal(L"génération d'images : l'éditeur compte comme la fenêtre du jeu");
    } else if (l.rfind("passif ", 0) == 0) {  // le menu est à l'écran et le jeu garde la main
        garage::ouvert = manette::partielle = l[7] == '1', garage::saisie = false;
    } else if (l.rfind("garage ", 0) == 0) {
        if (!g_vice || !script::demarre) dire("garage x ViceHook n’est pas là : les véhicules ont besoin de lui");
        else garage::ordre(l.substr(7));
    } else if (l == "enregistrer") {
        if (!g_vice || !script::demarre) dire("enregistrement x ViceHook n’est pas là : l’enregistrement a besoin de lui");
        else if (!couche::phase) prise::demande = !prise::demande;  // une piste s'ajoute : elle seule mène l'enregistreur
    } else if (l.rfind("muet ", 0) == 0 && l.size() >= 6) {
        ecoute::g_muet = l[5] == '1';
    } else if (l.rfind("niveau ", 0) == 0) {
        ecoute::g_niveau = std::clamp(float(atof(l.c_str() + 7)), 0.f, 1.f);
    } else if (l.rfind("lecture ", 0) == 0) {
        if (!g_vice || !script::demarre) dire("lecture x ViceHook n’est pas là : la relecture a besoin de lui");
        else if (lecture::enPanne) dire("lecture x la relecture est coupée : recharge le mod (menu F12) pour la remettre en marche");
        else lecture::ordre(l.substr(8));
    } else if (l.rfind("recharger ", 0) == 0) {
        std::wstring quoi(l.begin() + 10, l.end());
        if (quoi == L"rien" && (prise::actif || prise::demande)) return journal(L"mise à jour remise à plus tard : un enregistrement est en cours");
        wcsncpy_s(g->ouvre, quoi.c_str(), _TRUNCATE);
        SetEvent(g->recharger);
    } else if (l.rfind("log ", 0) == 0 || l == "pret") {
        if (l == "pret" && prise::actif && !prise::essai)  // une page rechargée pendant un enregistrement : le témoin reprend où il en est
            dire(("enregistrement 1 " + prise::nomActuel + " " + std::to_string(GetTickCount64() - prise::debutMs)).c_str());
        std::wstring w(l.size(), 0);
        w.resize(MultiByteToWideChar(CP_UTF8, 0, l.data(), int(l.size()), w.data(), int(w.size())));
        journal(L"interface : " + (l == "pret" ? std::wstring(L"prête") : w.substr(4)));
    }
}

bool copierProgramme(const std::wstring& vers) {
    std::wstring de = std::wstring(g->dossier) + L"\\bin\\";
    CreateDirectoryW(vers.c_str(), nullptr);
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW((de + L"*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) ok &= CopyFileW((de + f.cFileName).c_str(), (vers + L"\\" + f.cFileName).c_str(), FALSE) != 0;
    while (FindNextFileW(h, &f));
    FindClose(h);
    return ok;
}

/// Vide les copies du programme laissées par les parties précédentes (dossiers cache\ui-*, faits par copierProgramme).
void nettoyerCopies() {
    std::wstring c = std::wstring(g->dossier) + L"\\cache\\";
    WIN32_FIND_DATAW f, d;
    HANDLE h = FindFirstFileW((c + L"ui-*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring dossier = c + f.cFileName + L"\\";
        HANDLE k = FindFirstFileW((dossier + L"*").c_str(), &d);
        if (k != INVALID_HANDLE_VALUE) {
            do if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((dossier + d.cFileName).c_str());
            while (FindNextFileW(k, &d));
            FindClose(k);
        }
        RemoveDirectoryW(dossier.c_str());
    } while (FindNextFileW(h, &f));
    FindClose(h);
}

bool lancerInterface(HWND jeu) {
    static int numero;
    std::wstring copie = std::wstring(g->dossier) + L"\\cache\\ui-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(g->tour) + L"-" + std::to_wstring(++numero);
    if (!copierProgramme(copie)) return journal(L"copie du programme d'interface impossible"), false;

    video::programme = copie + L"\\ViceCutVideo.exe";
    HANDLE litEnfant, ecritEnfant;
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE};
    CreatePipe(&litEnfant, &g_ui.ecrit, &sa, 0);
    CreatePipe(&g_ui.lit, &ecritEnfant, &sa, 0);
    SetHandleInformation(g_ui.ecrit, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(g_ui.lit, HANDLE_FLAG_INHERIT, 0);

    // Ne transmettre que ces deux tuyaux, aucun autre objet du jeu.
    HANDLE liste[]{litEnfant, ecritEnfant};
    SIZE_T n = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &n);
    std::vector<char> place(n);
    STARTUPINFOEXW si{};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdInput = litEnfant;
    si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = ecritEnfant;
    si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(place.data());
    InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &n);
    UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, liste, sizeof liste, nullptr, nullptr);

    std::wstring cmd = L"\"" + copie + L"\\ViceCut.exe\" --jeu " + std::to_wstring(reinterpret_cast<long long>(jeu)) + L" --mod \"" + g->dossier + L"\"";
    if (g->ouvre[0]) cmd += std::wstring(L" --ouvre ") + g->ouvre;
    if (g->annonce[0]) cmd += std::wstring(L" --annonce \"") + g->annonce + L"\"";
    if (g_discret) cmd += L" --discret 1";
    g->ouvre[0] = g->annonce[0] = 0;
    BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, copie.c_str(), &si.StartupInfo, &g_ui.p);
    DWORD erreur = GetLastError();
    DeleteProcThreadAttributeList(si.lpAttributeList);
    CloseHandle(litEnfant);
    CloseHandle(ecritEnfant);
    if (!ok) {
        CloseHandle(g_ui.ecrit);
        CloseHandle(g_ui.lit);
        g_ui.p = {};
        return journal(L"l'interface ne se lance pas (erreur " + std::to_wstring(erreur) + L")"), false;
    }
    // Si le jeu s'arrête brutalement, Windows ferme l'interface avec lui.
    g_ui.tache = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION li{};
    li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(g_ui.tache, JobObjectExtendedLimitInformation, &li, sizeof li);
    AssignProcessToJobObject(g_ui.tache, g_ui.p.hProcess);
    ResumeThread(g_ui.p.hThread);
    g_pidInterface = g_ui.p.dwProcessId;
    focus::g_jeu = jeu, focus::g_interface = g_ui.p.dwProcessId;
    g_versInterface = g_ui.ecrit;
    g_ui.lecteur = std::thread([h = g_ui.lit] {
        std::string reste;
        char t[1024];
        DWORD lu;
        while (ReadFile(h, t, sizeof t, &lu, nullptr) && lu) {
            reste.append(t, lu);
            for (size_t f; (f = reste.find('\n')) != std::string::npos; reste.erase(0, f + 1)) {
                std::string l = reste.substr(0, f);
                if (!l.empty() && l.back() == '\r') l.pop_back();
                recu(l);
            }
        }
    });
    return true;
}

/// Ferme l'interface : poliment d'abord, puis de force si elle ne répond pas.
void fermerInterface() {
    if (!g_ui.p.hProcess) return;
    dire("fin");
    if (WaitForSingleObject(g_ui.p.hProcess, 2500) != WAIT_OBJECT_0) journal(L"l'interface ne répond plus, fermeture forcée");
    g_versInterface = nullptr;
    g_pidInterface = 0, focus::g_interface = 0;
    CloseHandle(g_ui.tache);  // termine ce qui reste
    CloseHandle(g_ui.ecrit);
    g_ui.lecteur.join();
    manette::cachee = manette::partielle = garage::ouvert = false;
    CloseHandle(g_ui.lit);
    CloseHandle(g_ui.p.hThread);
    CloseHandle(g_ui.p.hProcess);
    g_ui.p = {};
    script::pause = false;
    son::taire(false);
}

// ---------------------------------------------------------------- la boucle du mod
void vivre() {
    nettoyerCopies();
    ULONGLONG prochain = 0, repare = 0, veille = 0;
    for (;;) {
        // Au lancement, le jeu n'a pas encore ouvert sa piste dans le mélangeur : on réessaie jusqu'à ce que son son soit rendu.
        if (GetTickCount64() >= repare) son::reparer(), repare = GetTickCount64() + 2000;
        if (GetTickCount64() >= veille) son::veiller(), veille = GetTickCount64() + 1000;
        if (static int fois = 0; manette::surveiller() && ++fois <= 5) journal(L"un autre module avait repris la manette, ViceCut est repassé devant");
        if (!g_vice && vh::lier()) {
            g_vice = true;
            vh::scriptRegister(g_module, script::principal);
            lecture::fibres = lecture::FIBRES + 2;
            vh::scriptRegister(g_module, garage::vivre), vh::scriptRegister(g_module, studio::vivre);
            for (int i = 0; i < lecture::FIBRES; i++) vh::scriptRegister(g_module, lecture::apparitions);
            journal(L"ViceHook trouvé, le script de ViceCut lui est confié");
            listes::chercher(), epingles::chercher();
            allege::chercher(), neige::chercher();
            direct::chercher();
            feux::chercher();
            if (ambiance::g_degrade.chercher(); ambiance::g_degrade.etat != 1) journal(L"filtre dégradé du jeu introuvable : le haut de l'image reste sombre");
        }
        // Trop tôt au lancement, le code du jeu n'est pas encore lisible : on recommence une fois le script en route.
        static ULONGLONG encore = 0;
        static int tours = 0;
        // Chacune se refait pour elle-même : jusqu'à la 1.48.0, les autres n'étaient reprises que si celles de `direct` manquaient aussi, et les phares restaient
        // introuvables toute la partie (juste après un redémarrage du PC).
        const auto manque = [] {
            std::wstring m;
            if (direct::g_etat == 0) m += L" places";
            if (!listes::pret()) m += L" listes";
            if (!allege::pret()) m += L" réserves";
            if (!feux::complet()) m += L" phares";
            if (!epingles::g_rendre) m += L" épingles";
            if (neige::g_etat < 0) m += L" neige";
            return m;
        };
        if (g_vice && script::demarre && tours < 20 && GetTickCount64() >= encore) {
            encore = GetTickCount64() + 3000;
            if (const std::wstring avant = manque(); avant.empty()) tours = 20;
            else {
                if (!listes::pret()) listes::chercher();
                if (!allege::pret()) allege::chercher();
                if (!epingles::g_rendre) epingles::chercher();
                feux::rechercher();
                if (neige::g_etat < 0) neige::g_etat = 0, neige::chercher();
                if (direct::g_etat == 0) direct::rechercher();
                const std::wstring apres = manque();
                tours++;
                if (apres != avant) journal(L"fonctions du jeu cherchées de nouveau (essai " + std::to_wstring(tours + 1) + L") : il manquait" + avant + (apres.empty() ? L", tout est là" : L", il manque encore" + apres));
                else if (tours >= 20) journal(L"fonctions du jeu introuvables :" + apres);
                if (tours >= 20 && direct::g_etat == 0) direct::g_abandon = true;
            }
        }
        HWND jeu = g_jeu, vue = chercherJeu();
        // Le jeu peut montrer une première fenêtre au démarrage puis en changer. Réduit, il n'en a plus de visible :
        // on garde alors celle que l'on connaît.
        if (vue != jeu && (vue || !IsWindow(jeu))) {
            fermerInterface();
            g_jeu = jeu = vue;
            prochain = 0;
            if (jeu) journal(L"fenêtre du jeu trouvée, F12 ouvre le menu, F11 les véhicules");
        }
        if (jeu && !g_ui.p.hProcess && (GetTickCount64() >= prochain || g_menu || g_boutons)) {
            lancerInterface(jeu);
            prochain = GetTickCount64() + 10000;  // en cas de plantages répétés : un essai toutes les 10 s, ou sur F12
        }
        if (g_ui.p.hProcess) {
            for (; g_menu > 0; g_menu--) dire("menu clavier");
            if (int k = g_garage.exchange(0)) dire(k == 1 ? "menu clavier-garage" : "menu manette-garage");
            unsigned b = g_boutons.exchange(0);
            if (b & manette::Menu) dire("menu manette");
            else if (b & manette::Rond) dire("manette rond");
            else if (b & manette::Croix) dire("manette croix");
            else if (b & (manette::Haut | manette::Bas)) dire(b & manette::Haut ? "manette haut" : "manette bas");
            if (int vk = g_rendre.exchange(0)) dire("cacher"), rendreTouche(vk);
            for (std::string m : g_annonces.prendre()) dire(m.c_str());
        }
        HANDLE h[]{g_stop, g_reveil, g_ui.p.hProcess};
        DWORD r = WaitForMultipleObjects(g_ui.p.hProcess ? 3 : 2, h, FALSE, jeu ? 1000 : 300);
        if (r == WAIT_OBJECT_0) break;
        if (r == WAIT_OBJECT_0 + 2) {
            DWORD code = 0;
            GetExitCodeProcess(g_ui.p.hProcess, &code);
            journal(L"l'interface s'est arrêtée (code " + std::to_wstring(code) + L")");
            fermerInterface();
        }
    }
    fermerInterface();
    script::pause = false;
}
}  // namespace

extern "C" __declspec(dllexport) bool vicecut_demarrer(Contexte* c) {
    if (!c || c->taille < sizeof(Contexte)) return false;
    g = c;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_reveil = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    journal(L"ViceCut " + std::wstring(std::begin(VERSION_TEXTE), std::end(VERSION_TEXTE) - 1) + L" beta, copie n° " + std::to_wstring(c->tour));
    wchar_t v[4];
    g_discret = GetEnvironmentVariableW(L"VICECUT_DISCRET", v, 4) != 0;
    manette::essai = GetEnvironmentVariableW(L"VICECUT_FAUSSE_MANETTE", v, 4) != 0;
    manette::enPiste = [] { return couche::phase != couche::Rien; };
    manette::appui = boutonsManette, manette::lache = boutonsLaches;
    manette::reconnue = [] { journal(L"DualSense reconnue, R1 + flèche gauche ouvre le menu"); };
    if (!manette::poser()) journal(L"manette : fonctions de lecture introuvables, R1 + flèche gauche ne marchera pas");
    script::journal = journal;
    prise::journal = journal;
    prise::dossier = std::wstring(c->dossier) + L"\\prises";
    assise::g_fichier = std::wstring(c->dossier) + L"\\assises.bin";
    lecture::lireFragiles(std::wstring(c->dossier) + L"\\fragiles.txt");
    version::charger(std::wstring(c->dossier) + L"\\versions.txt");
    prise::annoncer = [](const std::string& m) { g_annonces.mettre(m), SetEvent(g_reveil); };
    lecture::journal = foyer::journal = hud::journal = journal;
    son::journal = journal;
    voix::journal = ecoute::journal = journal;
    bruitage::dossier = std::wstring(c->dossier) + L"\\sons", etiquette::charger(std::wstring(c->dossier) + L"\\ui\\Outfit-Regular.ttf");
    ecoute::dossier = prise::dossier, ecoute::annoncer = prise::annoncer;
    video::tailleJeu = [](bool haut) { return haut ? int(trace::g_haut) : int(trace::g_large); };
    video::journal = journal, video::annoncer = prise::annoncer, video::dossier = std::wstring(c->dossier) + L"\\export";
    son::temoin = std::wstring(c->dossier) + L"\\son-coupe";
    lecture::annoncer = prise::annoncer;
    lecture::module_ = visage::g_module = g_module;
    prise::seVoit = lecture::seVoit;
    garage::annoncer = prise::annoncer;
    allure::lireCatalogue(std::wstring(c->dossier) + L"\\cache\\tenues.bin");
    garage::dossier = std::wstring(c->dossier) + L"\\cache", studio::dossier = std::wstring(c->dossier) + L"\\cache\\studio", trace::g_studio = studio::prendre;
    lecture::g_arret = &script::arret;
    script::fini = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (GetFileAttributesW((std::wstring(c->dossier) + L"\\labo").c_str()) != INVALID_FILE_ATTRIBUTES) {
        g_labo = std::thread(script::ecouterLabo, g_stop);
        journal(L"labo ouvert : \\\\.\\pipe\\vicecut-labo-" + std::to_wstring(GetCurrentProcessId()));
    }
    g_vie = std::thread(vivre);
    g_touches = std::thread(ecouterTouches);
    return true;
}
/// Rend la main à ViceHook : le script se termine de lui-même, après avoir remis le monde en route.
bool arreterScript() {
    if (!g_vice) return true;
    script::arret = true;
    bool fini = !script::demarre || WaitForSingleObject(script::fini, 4000) == WAIT_OBJECT_0;
    vh::scriptUnregister(g_module);
    Sleep(50);  // le temps que la fibre sorte de `principal`
    if (!fini) journal(L"le script ne s'est pas terminé (jeu en pause ou en chargement ?)");
    guet::oter();
    ambiance::g_degrade.suivre(false);  // le code du jeu tel qu'il était
    const bool libre = rythme::decrocher() & hud::decrocher();
    return fini && libre;
}
extern "C" __declspec(dllexport) void vicecut_arreter() {
    SetEvent(g_stop);
    while (!g_filTouches) Sleep(1);
    // Le fil des touches n'a peut-être pas encore sa file de messages : on insiste jusqu'à ce qu'il parte.
    while (WaitForSingleObject(g_touches.native_handle(), 20) == WAIT_TIMEOUT) PostThreadMessageW(g_filTouches, WM_QUIT, 0, 0);
    g_touches.join();
    g_vie.join();
    bool scriptFini = arreterScript();
    { std::lock_guard<std::mutex> un(video::g_menees); video::annuler(); }
    ecoute::arreter();
    film::fermer(), video::couperDlss(false);
    affichage::g_profondeur = nullptr, trace::g_avant = nullptr, trace::g_studio = nullptr;
    trace::arreter();
    lecture::tour++;
    if (lecture::chargeur.joinable()) lecture::chargeur.join();
    if (g_labo.joinable()) g_labo.join();
    etiquette::rendre();
    const bool reste = !(neuronal::rendre() & manette::retirer() & focus::decrocher() & affichage::decrocher() & cadence::rendre()) || !scriptFini;
    chute::lacher();
    if (reste) {
        journal(L"du code de cette copie peut encore servir, elle reste en mémoire");
        HMODULE m;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&manette::lire), &m);
    }
    g_filTouches = 0;
    g_jeu = nullptr;
    // Si cette copie reste en mémoire, ses événements aussi : fermés, leur numéro servirait à la copie suivante, et un signal
    // en retard l'arrêterait net (menu impossible à rouvrir après un rechargement, jusqu'à la 1.6.0).
    if (!reste) CloseHandle(g_stop), CloseHandle(g_reveil);
}
/// Pour les essais : fait passer une touche par la même décision que le vrai clavier, sans en envoyer une à Windows.
extern "C" __declspec(dllexport) bool vicecut_touche(DWORD vk, bool bas, bool majCtrlAlt, int ou) { return toucheMenu(vk, bas, Devant(ou)) || toucheRetenue(vk, bas, majCtrlAlt, Devant(ou)); }

BOOL WINAPI DllMain(HINSTANCE module, DWORD raison, LPVOID fermeture) {
    if (raison == DLL_PROCESS_ATTACH) g_module = neuronal::g_module = module, DisableThreadLibraryCalls(module);
    // Le programme se ferme : Windows a déjà arrêté tous les fils, il ne reste qu'à lâcher leurs poignées. Sinon C++ y voit une faute.
    if (raison == DLL_PROCESS_DETACH && fermeture)
        for (std::thread* f : {&g_vie, &g_touches, &g_labo, &g_ui.lecteur, &lecture::chargeur, &ecoute::g_filLecture, &ecoute::g_filAjouts, &ecoute::g_filSon, &film::g_fil, &video::g_finition}) if (f->joinable()) f->detach();
    return TRUE;
}
