// La DualSense. tequila la lit avec ReadFile puis GetOverlappedResultEx : on se place entre ces deux fonctions et lui, en
// changeant leur adresse dans la table d'importation de tequila.exe. On voit ainsi chaque rapport avant le jeu, ce qui
// permet d'écouter R1 + flèche gauche sans que le jeu voie la flèche (elle met le clignotant) et de cacher la manette au jeu quand l'interface est ouverte.
#pragma once
#include <windows.h>
#include <hidsdi.h>

#include "launcher.h"

#include <atomic>
#include <cstring>
#pragma comment(lib, "hid.lib")

namespace manette {
enum Bouton : unsigned { Haut = 1, Bas = 2, Croix = 4, Rond = 8, Menu = 16, CroixHaut = 32, CroixBas = 64, CroixGauche = 128, CroixDroite = 256, L1 = 512, R1 = 1024, Piste = 2048 };

inline std::atomic<bool> cachee{false};       // le jeu ne voit plus la manette
inline std::atomic<bool> partielle{false};    // il la voit, sauf la croix, ✕, ○, L1 et R1 : le menu en jeu s'en sert
inline void (*appui)(unsigned boutons);       // boutons qui viennent d'être enfoncés
inline void (*lache)(unsigned boutons);       // et ceux qu'on vient de relâcher
inline bool (*enPiste)();                     // une piste s'ajoute à un clip : R1 + flèche droite la mène
inline void (*reconnue)();                    // une DualSense est lue par le jeu
inline bool essai = false;                    // essais hors du jeu : un tuyau remplace la manette

inline decltype(&::ReadFile) vraieLecture;
inline decltype(&::GetOverlappedResultEx) vraieFin;
inline std::atomic<int> dedans{0};
// Un autre module (RTX40MFG, le dxgi.dll du lanceur) se place parfois par-dessus nous dans la même table : on ne peut alors
// plus se retirer, et cette copie continue d'être appelée après un rechargement. Éteinte, elle ne fait plus que laisser passer.
inline std::atomic<bool> eteinte{false};

// Un fil de tequila par manette : l'état suivi est donc propre au fil.
struct Suivi {
    HANDLE h; OVERLAPPED* o; BYTE* t;         // la lecture en cours
    HANDLE connue; bool sony;
    unsigned avant;
    bool duMenu;
    unsigned geste;                           // R1 + flèche gauche (Menu) ou droite (Piste), jusqu'à ce que la flèche remonte
    bool relacher;                            // cachée tant que les boutons tenus à la fermeture ne sont pas relâchés
};
inline thread_local Suivi suivi;

inline bool estDualSense(HANDLE h) {
    if (suivi.connue != h) {
        HIDD_ATTRIBUTES a{sizeof a};
        suivi.connue = h;
        suivi.sony = essai || (HidD_GetAttributes(h, &a) && a.VendorID == 0x054C && (a.ProductID == 0x0CE6 || a.ProductID == 0x0DF2));
        if (suivi.sony) reconnue();
    }
    return suivi.sony;
}

/// Lit un rapport de la manette, et l'efface si le jeu ne doit pas le voir.
inline void traiter(BYTE* r, DWORD n) {
    // Par câble : rapport 0x01 de 64 octets. En Bluetooth : 0x31 de 78 octets, décalé d'un octet.
    BYTE* p = n == 64 && r[0] == 0x01 ? r + 1 : n == 78 && r[0] == 0x31 ? r + 2 : nullptr;
    if (!p) return;
    BYTE *baton = p, *gachette = p + 4, *b = p + 7;
    unsigned croix = b[0] & 15;  // 0 haut, puis dans le sens des aiguilles d'une montre ; 8 au repos
    unsigned tenus = 0;
    // Deux seuils, sinon un bâton posé près de la limite ferait défiler tout seul.
    if (croix == 7 || croix <= 1 || baton[1] < (suivi.avant & Haut ? 90 : 45)) tenus |= Haut;
    if ((croix >= 3 && croix <= 5) || baton[1] > (suivi.avant & Bas ? 166 : 211)) tenus |= Bas;
    if (b[0] & 0x20) tenus |= Croix;
    if (b[0] & 0x40) tenus |= Rond;
    if (b[1] & 0x01) tenus |= L1;
    if (b[1] & 0x02) tenus |= R1;
    if (croix == 7 || croix <= 1) tenus |= CroixHaut;
    if (croix >= 3 && croix <= 5) tenus |= CroixBas;
    if (croix >= 5 && croix <= 7) tenus |= CroixGauche;
    if (croix >= 1 && croix <= 3) tenus |= CroixDroite;
    // R1 tenu, puis la flèche gauche : le geste de ViceCut. Le jeu n'en voit jamais la flèche, même si R1 remonte le premier. Dans
    // l'autre sens, la flèche était déjà partie au jeu : ce n'est pas le geste.
    // R1 puis la flèche droite : pareil, seulement pendant qu'une piste s'ajoute (elle met l'autre clignotant).
    if (!(tenus & (suivi.geste == Piste ? CroixDroite : CroixGauche))) suivi.geste = 0;
    if (!suivi.geste && tenus & R1) {
        if (tenus & CroixGauche && !(suivi.avant & CroixGauche)) suivi.geste = Menu;
        else if (tenus & CroixDroite && !(suivi.avant & CroixDroite) && enPiste && enPiste()) suivi.geste = Piste;
    }
    if (suivi.geste) {
        tenus = (tenus & ~(CroixHaut | CroixBas | (suivi.geste == Piste ? CroixGauche : CroixDroite) | Haut | Bas)) | suivi.geste;
        b[0] = BYTE((b[0] & 0xF0) | 8);
    }
    if (unsigned neufs = tenus & ~suivi.avant) appui(neufs);
    if (unsigned laches = suivi.avant & ~tenus; laches && lache) lache(laches);
    suivi.avant = tenus;

    // Ceux du menu en jeu, et ceux encore tenus quand il vient de se fermer.
    static constexpr unsigned MENU = CroixHaut | CroixBas | CroixGauche | CroixDroite | Croix | Rond | L1 | R1;
    if (partielle) suivi.duMenu = true;
    else if (!(tenus & MENU)) suivi.duMenu = false;
    if (suivi.duMenu) b[0] = BYTE((b[0] & 0x90) | 8), b[1] &= BYTE(~3);
    bool c = cachee;
    if (c) suivi.relacher = true;
    else if (croix == 8 && !(b[0] >> 4) && !b[1] && !(b[2] & 3)) suivi.relacher = false;
    if (!c && !suivi.relacher) return;
    gachette[0] = gachette[1] = 0;
    b[0] = 8, b[1] = b[2] = 0;
    if (c) {
        memset(baton, 0x80, 4);
        p[32] |= 0x80, p[36] |= 0x80;  // les deux doigts du pavé tactile : levés
    }
}

/// Rien après l'appel : la fonction ne laisse aucune trace sur la pile, le coeur peut donc être retiré pendant une lecture.
inline BOOL WINAPI lire(HANDLE h, LPVOID t, DWORD n, LPDWORD lu, LPOVERLAPPED o) {
    if (!eteinte && o && !lu && (n == 64 || n == 78)) suivi.h = h, suivi.o = o, suivi.t = static_cast<BYTE*>(t);
    return vraieLecture(h, t, n, lu, o);
}
/// Une lecture de la manette qui se termine : compte qui est dedans, pour savoir quand le coeur peut être retiré.
__declspec(noinline) inline BOOL WINAPI finirManette(HANDLE h, LPOVERLAPPED o, LPDWORD n, DWORD ms, BOOL alerte) {
    dedans++;
    BOOL ok = vraieFin(h, o, n, ms, alerte);
    if (ok && !eteinte && o == suivi.o && h == suivi.h) {
        suivi.o = nullptr;
        if (estDualSense(h)) traiter(suivi.t, *n);
    }
    dedans--;
    return ok;
}
/// Rien après l'appel, comme `lire` : les autres attentes de tequila (des tuyaux, des fichiers, parfois sans fin)
/// repartent vers Windows sans laisser de trace sur la pile, sinon elles empêcheraient de retirer le coeur.
inline BOOL WINAPI finir(HANDLE h, LPOVERLAPPED o, LPDWORD n, DWORD ms, BOOL alerte) {
    if (eteinte || !o || o != suivi.o) return vraieFin(h, o, n, ms, alerte);
    return finirManette(h, o, n, ms, alerte);
}

/// L'emplacement où tequila.exe garde l'adresse d'une fonction de Windows.
inline void** emplacement(HMODULE module, const char* nom) {
    auto base = reinterpret_cast<BYTE*>(module);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!rva) return nullptr;
    for (auto d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + rva); d->Name; d++) {
        if (_stricmp(reinterpret_cast<char*>(base + d->Name), "kernel32.dll") || !d->OriginalFirstThunk) continue;
        auto noms = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk);
        auto adresses = reinterpret_cast<void**>(base + d->FirstThunk);
        for (; noms->u1.AddressOfData; noms++, adresses++)
            if (!IMAGE_SNAP_BY_ORDINAL(noms->u1.Ordinal) && !strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + noms->u1.AddressOfData)->Name, nom)) return adresses;
    }
    return nullptr;
}
/// Dans le module du lanceur qui se sert des deux : c'est lui qui lit la manette.
inline void** emplacement(const char* nom) {
    void** r = nullptr;
    lanceur::chercher([&](HMODULE m) { return emplacement(m, "GetOverlappedResultEx") && emplacement(m, "ReadFile") && (r = emplacement(m, nom)); });
    return r;
}
inline bool changer(void** ou, void* attendu, void* neuf) {
    DWORD avant;
    if (!VirtualProtect(ou, sizeof *ou, PAGE_READWRITE, &avant)) return false;
    bool ok = InterlockedCompareExchangePointer(ou, neuf, attendu) == attendu;
    VirtualProtect(ou, sizeof *ou, avant, &avant);
    return ok;
}

inline bool poser() {
    eteinte = false;
    void **a = emplacement("ReadFile"), **b = emplacement("GetOverlappedResultEx");
    if (!a || !b) return false;
    vraieLecture = reinterpret_cast<decltype(vraieLecture)>(*a);
    vraieFin = reinterpret_cast<decltype(vraieFin)>(*b);
    return changer(b, reinterpret_cast<void*>(vraieFin), reinterpret_cast<void*>(finir)) && changer(a, reinterpret_cast<void*>(vraieLecture), reinterpret_cast<void*>(lire));
}

/// Au lancement, MFG Unlocker (dxgi.dll) se met en place, ViceCut passe devant, puis lui se réinstalle une seconde plus tard en s'adressant droit à
/// Windows : ViceCut ne voyait plus rien de la manette. Si c'est bien celui d'avant qui est revenu, on repasse devant ; un autre, venu
/// par-dessus, nous appelle encore, et le devancer ferait une boucle. Vrai s'il a fallu le faire.
inline bool surveiller() {
    static void **const a = emplacement("ReadFile"), **const b = emplacement("GetOverlappedResultEx");
    if (!a || !b || eteinte || !vraieLecture || !vraieFin) return false;
    bool fait = false;
    if (*b == reinterpret_cast<void*>(vraieFin)) fait |= changer(b, reinterpret_cast<void*>(vraieFin), reinterpret_cast<void*>(finir));
    if (*a == reinterpret_cast<void*>(vraieLecture)) fait |= changer(a, reinterpret_cast<void*>(vraieLecture), reinterpret_cast<void*>(lire));
    return fait;
}

/// Remet tout en place. Faux si ce code peut encore servir : il doit alors rester en mémoire.
inline bool retirer() {
    eteinte = true;
    void **a = emplacement("ReadFile"), **b = emplacement("GetOverlappedResultEx");
    if (!a || !b) return true;
    bool ok = true;
    if (*a == reinterpret_cast<void*>(lire)) ok &= changer(a, reinterpret_cast<void*>(lire), reinterpret_cast<void*>(vraieLecture));
    else ok &= *a == reinterpret_cast<void*>(vraieLecture);
    if (*b == reinterpret_cast<void*>(finir)) ok &= changer(b, reinterpret_cast<void*>(finir), reinterpret_cast<void*>(vraieFin));
    else ok &= *b == reinterpret_cast<void*>(vraieFin);
    for (int i = 0; i < 150 && dedans; i++) Sleep(20);  // tequila attend un rapport 0,5 s au plus
    Sleep(50);                                          // le temps de sortir de la fonction
    return ok && !dedans;
}
}  // namespace manette
