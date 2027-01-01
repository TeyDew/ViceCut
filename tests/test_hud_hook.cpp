// Le détour qui cache l'affichage du jeu (hud.h), partagé avec un autre mod, sur de la vraie mémoire exécutable.
//   /DHUD=\"<chemin>\" : le même essai sur une autre version de hud.h ; /LD /DCOPIE : une copie de ViceCut à part, pour le rechargement (construite par l'essai lui-même)
#ifndef HUD
#define HUD "../core/hud.h"
#endif
#include HUD
#include <cstdio>
#include <functional>
#include <thread>

struct Outils { decltype(vh::hookInstall) poser; decltype(vh::hookRemove) retirer; decltype(vh::patternFind) chercher; void (*journal)(const wchar_t*); };
#ifdef COPIE
static void (*g_dire)(const wchar_t*);
static HMODULE g_moi;
extern "C" __declspec(dllexport) void lier(const Outils* o) {
    vh::hookInstall = o->poser, vh::hookRemove = o->retirer, vh::patternFind = o->chercher, g_dire = o->journal;
    hud::journal = [](const std::wstring& x) { g_dire(x.c_str()); };
}
extern "C" __declspec(dllexport) void cacher(bool oui) { hud::cacher(g_moi, oui); }
extern "C" __declspec(dllexport) bool decrocher() { return hud::decrocher(); }
// La même DLL sert aussi d'autre mod, pour qu'il puisse vraiment partir de la mémoire.
static hud::DessinFn g_suite;
static std::atomic<long>* g_vus;
static uint64_t __fastcall voisin(void** a, void* b, void* c, void* d) { return ++*g_vus, g_suite(a, b, c, d); }
extern "C" __declspec(dllexport) void* detourner(void* suite, std::atomic<long>* vus) { return g_suite = reinterpret_cast<hud::DessinFn>(suite), g_vus = vus, reinterpret_cast<void*>(&voisin); }
BOOL WINAPI DllMain(HINSTANCE m, DWORD, LPVOID) { return g_moi = m, TRUE; }
#else
static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi), fautes += !oui; }

// --- le jeu : la vraie suite d'instructions, puis un compteur
using Fn = uint64_t(__fastcall*)(void**, void*, void*, void*);
static uint8_t *g_page, *g_fn;
static volatile LONG* g_dessins;
static const uint8_t DEBUT[16]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28};
static void fabriquer() {
    if (!g_page) g_page = static_cast<uint8_t*>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    DWORD x;
    VirtualProtect(g_page, 0x10000, PAGE_EXECUTE_READWRITE, &x), memset(g_page, 0xCC, 0x10000);
    g_fn = g_page + 0x1020;  // comme dans le jeu : calée sur 16, pas sur 64
    uint8_t *donnees = g_page + 0x2000, *p = g_fn;
    memset(donnees, 0, 64), donnees[0x10] = 1, g_dessins = reinterpret_cast<volatile LONG*>(donnees + 0x20);
    auto o = [&](std::initializer_list<int> l) { for (int x : l) *p++ = uint8_t(x); };
    auto vers = [&](uint8_t* a) { const int32_t d = int32_t(a - (p + 4)); memcpy(p, &d, 4), p += 4; };
    memcpy(p, DEBUT, 16), p += 16;
    o({0x44, 0x8B, 0x35}), vers(donnees);
    o({0x4C, 0x8D, 0x3D}), vers(donnees + 0x10);
    o({0x43, 0x8B, 0x04, 0xB7, 0x85, 0xC0, 0x0F, 0x8E}), vers(p + 4);
    o({0x48, 0x8D, 0x15}), vers(donnees);
    o({0x48, 0x89, 0xCE, 0x45, 0x31, 0xE4, 0x4C, 0x8D, 0x2D}), vers(donnees);
    o({0xF0, 0xFF, 0x05}), vers(donnees + 0x20);
    o({0xB8, 42, 0, 0, 0, 0x48, 0x83, 0xC4, 0x28, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F, 0xC3});
    VirtualProtect(g_page + 0x1000, 0x1000, PAGE_EXECUTE_READ, &x);
}
static void ecrire(void* ou, const void* quoi, size_t n) {
    DWORD a, x;
    VirtualProtect(ou, n, PAGE_EXECUTE_READWRITE, &a), memcpy(ou, quoi, n), VirtualProtect(ou, n, a, &x);
}

// --- ViceHook : un saut de cinq octets vers un relais, rangé comme dans MinHook ; un seul détour par fonction
static int g_id, g_poses, g_retraits, g_recherches;
static bool g_refuse;
static uint8_t* g_case;
static int poser(HMODULE, void* cible, void* d, void** vraie, const void*, int) {
    if (g_id || g_refuse) return 0;
    g_case = g_page + 0x4000 + 64 * (g_poses++ % 64);
    const uint8_t* suite = static_cast<uint8_t*>(cible) + 6;
    memcpy(g_case, cible, 6), memcpy(g_case + 6, "\xFF\x25\0\0\0\0", 6), memcpy(g_case + 12, &suite, 8);
    memcpy(g_case + 20, "\xFF\x25\0\0\0\0", 6), memcpy(g_case + 26, &d, 8);
    *vraie = g_case;
    uint8_t e[5]{0xE9};
    const int32_t v = int32_t(g_case + 20 - (static_cast<uint8_t*>(cible) + 5));
    memcpy(e + 1, &v, 4), ecrire(cible, e, 5);
    return g_id = g_poses;
}
static BOOL retirer(int id) {
    if (!id || id != g_id) return FALSE;
    return g_retraits++, g_id = 0, ecrire(g_fn, DEBUT, 5), TRUE;
}
static void* chercher(const char* motif, int* n) {
    g_recherches++;
    std::vector<int> m;
    for (const char* p = motif; *p;) {
        if (*p == ' ') p++;
        else if (*p == '?') m.push_back(-1), p++;
        else m.push_back(int(strtol(p, const_cast<char**>(&p), 16)));
    }
    void* r = nullptr;
    *n = 0;
    for (uint8_t* p = g_page + 0x1000; p < g_page + 0x2000 - m.size(); p++) {
        size_t i = 0;
        while (i < m.size() && (m[i] < 0 || p[i] == m[i])) i++;
        if (i == m.size()) r = p, ++*n;
    }
    return *n ? r : nullptr;
}

// --- l'autre mod : « FF 25 00000000 <adresse> 90 90 », et sa suite refaite d'après ce qu'il trouve au début
enum Forme { LONG_, REGISTRE, COURT };  // FF 25, « mov rax, adresse ; jmp rax », ou E9 complété de NOP
struct Autre {
    Forme forme = LONG_;
    Fn detour = nullptr;
    std::atomic<Fn> suite{nullptr};
    uint8_t sauve[16]{};
    std::atomic<long> vus{0};
    void passer() {
        memcpy(sauve, g_fn, 16);
        static int fois = 0;
        uint8_t* p = g_page + 0x6000 + 64 * (fois++ % 64);
        if (sauve[0] == 0xE9) {
            int32_t d;
            memcpy(&d, sauve + 1, 4);
            const uint8_t* la = g_fn + 5 + d;
            memcpy(p, "\xFF\x25\0\0\0\0", 6), memcpy(p + 6, &la, 8);
        } else {
            const uint8_t* la = g_fn + 16;
            memcpy(p, sauve, 16), memcpy(p + 16, "\xFF\x25\0\0\0\0", 6), memcpy(p + 22, &la, 8);
        }
        suite = reinterpret_cast<Fn>(p), sauter();
    }
    void sauter() {
        uint8_t o[16]{0xFF, 0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x90, 0x90};
        memcpy(o + 6, &detour, 8);
        if (forme == REGISTRE) memset(o, 0x90, 16), memcpy(o, "\x48\xB8", 2), memcpy(o + 2, &detour, 8), memcpy(o + 10, "\xFF\xE0", 2);
        if (forme == COURT) {
            uint8_t* la = g_page + 0x8000;
            memcpy(la, o, 14), memset(o, 0x90, 16), o[0] = 0xE9;
            const int32_t d = int32_t(la - (g_fn + 5));
            memcpy(o + 1, &d, 4);
        }
        ecrire(g_fn, o, 16);
    }
    void partir() { ecrire(g_fn, sauve, 16); }
};
static Autre g_un, g_deux, g_trois;
static uint64_t __fastcall un(void** a, void* b, void* c, void* d) { return g_un.vus++, g_un.suite.load()(a, b, c, d); }
static uint64_t __fastcall deux(void** a, void* b, void* c, void* d) { return g_deux.vus++, g_deux.suite.load()(a, b, c, d); }
static uint64_t __fastcall trois(void** a, void* b, void* c, void* d) { return g_trois.vus++, g_trois.suite.load()(a, b, c, d); }

// --- une copie de ViceCut : ce programme-ci, ou une DLL
static std::vector<std::wstring> g_lignes;
struct Copie { std::function<void(bool)> cacher; std::function<bool()> decrocher; HMODULE m = nullptr; };
static Copie ici() { return {[](bool x) { hud::cacher(nullptr, x); }, [] { return hud::decrocher(); }}; }
static Copie dll(const std::wstring& ou) {
    Copie c;
    if (c.m = LoadLibraryW(ou.c_str()); !c.m) return c;
    const Outils o{poser, retirer, chercher, [](const wchar_t* x) { g_lignes.push_back(x); }};
    reinterpret_cast<void (*)(const Outils*)>(GetProcAddress(c.m, "lier"))(&o);
    c.cacher = reinterpret_cast<void (*)(bool)>(GetProcAddress(c.m, "cacher")), c.decrocher = reinterpret_cast<bool (*)()>(GetProcAddress(c.m, "decrocher"));
    return c;
}
/// Ce que fait un dessin : le jeu dessine-t-il, et l'autre mod est-il appelé ?
struct Vu { long jeu, un, deux; uint64_t r; bool est(long j, long u, long d = 0) const { return jeu == j && un == u && deux == d && r == (j ? 42u : 0u); } };
static Vu dessiner(bool systeme = false) {
    static const uint8_t normal[4]{0x31, 0xC0, 0xC3, 0xCC}, sys[4]{0x8A, 0x42, 0x11, 0xC3};
    void* a[2]{nullptr, const_cast<uint8_t*>(systeme ? sys : normal)};
    const long j = *g_dessins, u = g_un.vus, d = g_deux.vus;
    const uint64_t r = reinterpret_cast<Fn>(g_fn)(a, nullptr, nullptr, nullptr);
    return {*g_dessins - j, g_un.vus - u, g_deux.vus - d, r};
}
static bool debutEst(const void* o, size_t n = 16) { return !memcmp(g_fn, o, n); }
static void neuf(const char* quoi) {
    printf("\n%s\n", quoi), fabriquer(), g_id = 0, g_refuse = false, g_poses = g_retraits = g_recherches = 0, g_lignes.clear();
#ifndef ANCIEN
    hud::g_dessous = hud::g_absente = false, hud::g_crochet = 0, hud::g_haut = -1, hud::g_reprise = {};  // l'essai d'avant a pu laisser cette copie dessous
#endif
}
static bool dit(const wchar_t* x) { return !g_lignes.empty() && g_lignes.back().find(x) != std::wstring::npos; }
constexpr DWORD VEILLE = 2100;

static void passeAvant(Copie c, bool ancien) {
    neuf("Autre mod passé avant");
    g_un.passer();
    verifier(dessiner().est(1, 1), "sans nous : le jeu dessine, l'autre est appelé");
    c.cacher(true);
    verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    if (ancien) return;
    verifier(dessiner(true).est(1, 1), "les messages du système se voient encore, par l'autre mod");
    verifier(!g_poses && debutEst("\xFF\x25\0\0\0\0", 6), "ViceHook n'a rien posé par-dessus");
    verifier(dit(L"partagé avec"), "le journal dit avec qui");
    c.cacher(false);
    verifier(dessiner().est(1, 1), "éditeur fermé : rendu, l'autre est toujours appelé");
    for (int i = 0; i < 20; i++) c.cacher(true), c.cacher(false);
    verifier(g_lignes.size() == 1 && g_recherches == 1, "vingt ouvertures : une ligne au journal, une recherche");
    // Le jeu dessine sans arrêt, sur plusieurs fils, pendant que l'on prend et que l'on rend la place.
    std::atomic<bool> fin{false};
    std::atomic<long> faux{0}, tours{0};
    std::vector<std::thread> fils;
    for (int i = 0; i < 4; i++) fils.emplace_back([&] {
        void* a[2]{};
        while (!fin) { const uint64_t r = reinterpret_cast<Fn>(g_fn)(a, nullptr, nullptr, nullptr); faux += r != 42 && r != 0, tours++; }
    });
    bool libres = true;
    for (int i = 0; i < 12; i++) libres &= c.decrocher(), c.cacher(true), c.cacher(false);
    libres &= c.decrocher();
    fin = true;
    for (auto& f : fils) f.join();
    verifier(libres && !faux && tours > 1000, "prise et rendue douze fois pendant que quatre fils dessinent");
    uint8_t o[16]{0xFF, 0x25};
    o[14] = o[15] = 0x90, memcpy(o + 6, &g_un.detour, 8);
    verifier(debutEst(o) && dessiner().est(1, 1), "à la fin, son saut est exactement comme avant");
}
static int essais(const std::wstring& dossier) {
    const Copie c = ici();
    passeAvant(c, false);

    neuf("Début original");
    c.cacher(true);
    verifier(g_poses == 1 && dessiner().est(0, 0) && dit(L"direct"), "éditeur ouvert : caché, par ViceHook");
    verifier(dessiner(true).est(1, 0), "les messages du système se voient encore");
    Sleep(VEILLE), c.cacher(true);
    verifier(g_poses == 1 && !g_retraits && g_lignes.size() == 1, "deux secondes après : rien n'est refait");
    c.cacher(false);
    verifier(dessiner().est(1, 0), "éditeur fermé : rendu");
    verifier(c.decrocher() && g_retraits == 1 && debutEst(DEBUT) && dessiner().est(1, 0), "à la fin, le jeu est comme avant");

    neuf("L'autre mod retire son saut avant nous");
    g_un.passer(), c.cacher(true), g_un.partir();
    verifier(dessiner().est(1, 0), "l'affichage revient");
    c.cacher(true);
    verifier(!g_poses, "pas avant deux secondes");
    Sleep(VEILLE), c.cacher(true);
    verifier(g_poses == 1 && dessiner().est(0, 0) && dit(L"direct"), "puis caché à nouveau");
    c.cacher(false);
    g_un.partir();
    c.cacher(true);
    verifier(g_poses == 2 && dessiner().est(0, 0), "effacé éditeur fermé : repris à l'ouverture");
    c.cacher(false);
    verifier(c.decrocher() && debutEst(DEBUT) && dessiner().est(1, 0), "à la fin, le jeu est comme avant");
    g_un.passer(), c.cacher(true), c.cacher(false), g_un.partir();
    verifier(c.decrocher() && debutEst(DEBUT) && dessiner().est(1, 0), "parti juste avant la fin : rien n'est réécrit");

    neuf("L'autre mod efface tout et remet le même saut");
    g_un.passer(), c.cacher(true), g_un.sauter();
    verifier(dessiner().est(1, 1), "l'affichage revient");
    Sleep(VEILLE), c.cacher(true);
    verifier(dessiner().est(0, 0), "puis caché à nouveau");
    c.cacher(false);
    verifier(dessiner().est(1, 1), "éditeur fermé : chacun est appelé une fois");
    verifier(!c.decrocher() && dessiner().est(1, 1), "on ne sait pas s'il garde notre adresse : la copie reste");

    neuf("L'autre mod se remet devant nous, avec nous comme suite");
    g_un.passer(), c.cacher(true), c.cacher(false), g_un.passer();
    verifier(dessiner().r == 42, "sa suite nous rappelle, et le jeu finit par dessiner");
    c.cacher(true);
    verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    c.cacher(false);
    verifier(dessiner().jeu == 1, "éditeur fermé : rendu, sans tourner en rond");
    verifier(!c.decrocher() && dessiner().est(1, 1), "il a gardé notre adresse : la copie reste, chacun est appelé une fois");

    neuf("Pareil, mais ViceCut s'en va sans l'avoir vu");
    g_un.passer(), c.cacher(true), c.cacher(false), g_un.passer();
    verifier(!c.decrocher() && dessiner().est(1, 1), "la copie reste, chacun est appelé une fois");

    for (const Forme f : {REGISTRE, COURT})
        for (const bool rouvre : {false, true}) {
            neuf(f == REGISTRE ? rouvre ? "Saut par registre posé sur le nôtre, éditeur rouvert" : "Saut par registre posé sur le nôtre" : rouvre ? "Saut court complété, éditeur rouvert" : "Saut court complété");
            g_deux.forme = f, g_un.passer(), c.cacher(true), c.cacher(false), g_deux.passer();
            uint8_t o[16];
            memcpy(o, g_fn, 16);
            if (rouvre) c.cacher(true), verifier(dessiner().est(0, 0, 1), "caché, il nous rappelle"), c.cacher(false);
            verifier(dessiner().est(1, 1, 1), "chacun est appelé une fois");
            verifier(!c.decrocher() && debutEst(o) && dessiner().est(1, 1, 1), "la copie reste, son saut est intact, personne n'est perdu");
            g_deux.forme = LONG_;
        }

    neuf("Deux autres mods");
    g_un.passer(), c.cacher(true), c.cacher(false), g_deux.passer();
    verifier(dessiner().est(1, 1, 1), "le second passé après nous : chacun est appelé une fois");
    c.cacher(true);
    verifier(dessiner().est(0, 0, 0) && dit(L"partagé avec"), "éditeur ouvert : caché");
    c.cacher(false);
    verifier(dessiner().est(1, 1, 1), "éditeur fermé : chacun est appelé une fois");
    verifier(!c.decrocher() && dessiner().est(1, 1, 1), "à la fin, la copie reste et personne n'est perdu");

    neuf("Le second s'en va après que l'on est repassé devant");
    const std::wstring mod = dossier + L"\\autre-mod.dll";
    HMODULE b = LoadLibraryW(mod.c_str());
    if (!b) return verifier(false, "autre mod pas chargé"), fautes;
    std::atomic<long> vusB{0};
    g_un.passer(), c.cacher(true), c.cacher(false);
    Autre parti;
    parti.detour = un, parti.passer();
    parti.detour = reinterpret_cast<Fn>(reinterpret_cast<void* (*)(void*, std::atomic<long>*)>(GetProcAddress(b, "detourner"))(reinterpret_cast<void*>(parti.suite.load()), &vusB)), parti.sauter();
    verifier(dessiner().est(1, 1) && vusB == 1, "trois mods : chacun est appelé une fois");
    c.cacher(true), c.cacher(false);
    verifier(dessiner().est(1, 1) && vusB == 2, "repassé devant : pareil");
    parti.partir(), FreeLibrary(b);
    verifier(dessiner().est(1, 1) && GetModuleHandleW(mod.c_str()), "parti : sa DLL reste tant que l'on n'a pas vu son départ");
    c.cacher(true), c.cacher(false);
    c.cacher(true), c.cacher(false);
    const long vus = vusB;
    verifier(dessiner().est(1, 1) && vusB == vus && !GetModuleHandleW(mod.c_str()), "vu à l'ouverture : il n'est plus appelé, sa DLL est lâchée");
    verifier(c.decrocher() && dessiner().est(1, 1), "à la fin, plus rien ne mène à nous");

    // L'autre mod, dans une DLL qui peut partir.
    auto charger = [&](Autre& q) {
        b = LoadLibraryW(mod.c_str()), vusB = 0;
        q.detour = un, q.passer();
        q.detour = reinterpret_cast<Fn>(reinterpret_cast<void* (*)(void*, std::atomic<long>*)>(GetProcAddress(b, "detourner"))(reinterpret_cast<void*>(q.suite.load()), &vusB)), q.sauter();
    };
    neuf("L'autre mod s'en va sans rien rendre : le début n'était plus le sien");
    Autre muet;
    charger(muet), c.cacher(true), c.cacher(false), FreeLibrary(b);
    verifier(dessiner().est(1, 0) && vusB == 1, "il est encore appelé, sa DLL est tenue");
    verifier(c.decrocher() && GetModuleHandleW(mod.c_str()) && dessiner().est(1, 0) && vusB == 2, "on lui rend sa place : sa DLL reste");
    FreeLibrary(GetModuleHandleW(mod.c_str()));

    neuf("L'autre mod repasse devant nous, puis s'en va");
    Autre retour;
    charger(retour), c.cacher(true), c.cacher(false);
    retour.passer(), reinterpret_cast<void* (*)(void*, std::atomic<long>*)>(GetProcAddress(b, "detourner"))(reinterpret_cast<void*>(retour.suite.load()), &vusB);
    c.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    c.cacher(false), vusB = 0;
    verifier(dessiner().est(1, 0) && vusB == 1, "éditeur fermé : il est appelé une fois");
    retour.partir(), FreeLibrary(b);
    c.cacher(true), c.cacher(false), c.cacher(true), c.cacher(false), vusB = 0;
    verifier(dessiner().est(1, 0) && !vusB && !GetModuleHandleW(mod.c_str()), "parti : plus appelé, sa DLL est lâchée");
    verifier(c.decrocher() && dessiner().est(1, 0), "à la fin, plus rien ne mène à nous");
    hud::g_pont = nullptr;  // comme une nouvelle copie
    c.cacher(true), verifier(dessiner().est(0, 0) && dit(L"ancienne copie"), "la copie suivante cache quand même");
    c.cacher(false), verifier(c.decrocher() && dessiner().est(1, 0), "et rend");

    neuf("Le premier remet le début d'origine, le second garde notre adresse");
    g_un.passer(), c.cacher(true), c.cacher(false), g_deux.passer(), c.cacher(true), c.cacher(false), g_un.partir();
    c.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    c.cacher(false), verifier(!c.decrocher() && dessiner().est(1, 0), "la copie reste");
    g_deux.sauter(), verifier(dessiner().est(1, 0, 1), "le second revient et nous rappelle : rien ne casse");

    neuf("Trois étages, celui du milieu s'en va");
    for (Autre* x : {&g_un, &g_deux, &g_trois}) x->passer(), c.cacher(true), c.cacher(false);
    g_trois.vus = 0;
    verifier(dessiner().est(1, 1, 1) && g_trois.vus == 1, "chacun est appelé une fois");
    g_deux.partir(), c.cacher(true), c.cacher(false);
    verifier(!c.decrocher() && dessiner().est(1, 1), "celui du dessus a gardé notre adresse : la copie reste");
    g_trois.sauter(), verifier(dessiner().jeu == 1 && g_trois.vus == 2, "il revient et nous rappelle : rien ne casse");

    neuf("Le premier repasse devant le second");
    g_un.passer(), c.cacher(true), c.cacher(false), g_deux.passer(), c.cacher(true), c.cacher(false), g_un.passer();
    c.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    c.cacher(false), verifier(dessiner().est(1, 1, 1), "éditeur fermé : chacun est appelé une fois");
    verifier(!c.decrocher() && dessiner().est(1, 1, 1), "à la fin : chacun une fois, la copie reste");

    neuf("Le second repasse devant, puis s'en va");
    for (Autre* x : {&g_un, &g_deux, &g_deux}) x->passer(), c.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché"), c.cacher(false);
    verifier(dessiner().est(1, 1, 1), "éditeur fermé : chacun est appelé une fois");
    g_deux.partir();
    verifier(dessiner().est(1, 1), "parti : le premier est toujours appelé");
    c.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    c.cacher(false), c.decrocher(), verifier(dessiner().est(1, 1), "à la fin : le premier aussi");

    neuf("L'autre mod remet son saut sans arrêt");
    g_un.passer();
    bool tenu = true;
    for (int i = 0; i < 30; i++) c.cacher(true), tenu &= dessiner().est(0, 0), c.cacher(false), tenu &= dessiner().est(1, 1), g_un.sauter();
    verifier(tenu && g_lignes.size() == 1, "trente fois : toujours caché, toujours rendu, une ligne au journal");
    verifier(!c.decrocher() && dessiner().est(1, 1), "la copie reste");

    neuf("Saut vers une mémoire sans DLL");
    g_un.passer();
    Autre perdu;
    perdu.detour = reinterpret_cast<Fn>(g_page + 0x9000), perdu.suite = un;
    memcpy(g_page + 0x9000, "\xFF\x25\0\0\0\0", 6), memcpy(g_page + 0x9006, &g_un.detour, 8), perdu.sauter();
    c.cacher(true), verifier(dit(L"tient la fonction") && dessiner().est(1, 1), "pas touché, et dit");
    c.cacher(false), verifier(c.decrocher() && dessiner().est(1, 1), "et toujours là à la fin");

    neuf("Fonction introuvable");
    ecrire(g_fn + 16, "\xCC\xCC\xCC", 3), hud::g_cible = nullptr;
    for (int i = 0; i < 5; i++) c.cacher(true), c.cacher(false);
    verifier(!hud::g_cible && g_recherches == 1 && dit(L"introuvable"), "cherchée une seule fois");

    neuf("Rien à faire");
    g_refuse = true, c.cacher(true), c.cacher(false), c.cacher(true), c.cacher(false);
    verifier(g_lignes.size() == 1 && dit(L"refuse") && debutEst(DEBUT), "ViceHook refuse : dit une fois, rien d'écrit");
    g_refuse = false, c.cacher(true);
    verifier(dessiner().est(0, 0), "puis réussi à l'ouverture suivante");
    c.cacher(false), verifier(c.decrocher() && debutEst(DEBUT), "et rendu");
    ecrire(g_fn, "\x90\x90\x90\x90\x90\x90", 6), c.cacher(true);
    verifier(!g_id && dit(L"inconnu") && debutEst("\x90\x90\x90\x90\x90\x90", 6), "début inconnu : pas touché");
    c.cacher(false), ecrire(g_fn, DEBUT, 16), verifier(c.decrocher(), "rien à rendre");
    void* x = nullptr;
    poser(nullptr, g_fn, reinterpret_cast<void*>(&un), &x, nullptr, 0), g_un.suite = reinterpret_cast<Fn>(x);
    c.cacher(true);
    verifier(dit(L"déjà détournée par") && dessiner().est(1, 1), "détour ordinaire d'un autre mod : laissé, et dit");
    c.cacher(false), verifier(c.decrocher() && dessiner().est(1, 1), "et toujours là à la fin");

    const std::wstring un_ = dossier + L"\\coeur-essai-1.dll", deux_ = dossier + L"\\coeur-essai-2.dll";
    neuf("Rechargement");
    g_un.passer();
    Copie p = dll(un_);
    if (!p.m) return verifier(false, "copie pas chargée"), fautes;
    p.cacher(true), verifier(dessiner().est(0, 0), "première copie : caché");
    p.cacher(false), verifier(p.decrocher() && FreeLibrary(p.m) && !GetModuleHandleW(un_.c_str()), "elle rend tout et se décharge");
    verifier(dessiner().est(1, 1), "le jeu dessine sans elle");
    Copie q = dll(deux_);
    q.cacher(true), verifier(dessiner().est(0, 0), "deuxième copie : caché");
    q.cacher(false), verifier(q.decrocher() && FreeLibrary(q.m) && dessiner().est(1, 1), "elle rend tout aussi");

    neuf("L'autre mod passe après nous, puis rechargement");
    p = dll(un_), p.cacher(true), p.cacher(false);
    g_un.passer();
    verifier(dessiner().est(1, 1), "éditeur fermé : le jeu et l'autre");
    p.cacher(true), verifier(dessiner().est(0, 0), "éditeur ouvert : caché");
    p.cacher(false), verifier(dessiner().est(1, 1), "éditeur fermé : chacun est appelé une fois");
    const int avant = g_retraits;
    uint8_t o[16]{0xFF, 0x25};
    o[14] = o[15] = 0x90, memcpy(o + 6, &g_un.detour, 8);
    verifier(!p.decrocher() && g_retraits == avant && debutEst(o), "à la fin, la copie reste et le saut de l'autre est intact");
    verifier(dit(L"il reste et laisse passer") && dessiner().est(1, 1), "elle laisse passer");
    q = dll(deux_), q.cacher(true);
    verifier(dessiner().est(0, 0) && dit(L"partagé avec"), "la nouvelle copie cache");
    q.cacher(false), verifier(dessiner().est(1, 1), "et rend");
    verifier(q.decrocher() && FreeLibrary(q.m) && dessiner().est(1, 1), "elle se décharge, la première reste");
    q = dll(deux_), q.cacher(true), q.cacher(false), g_un.partir();
    q.cacher(true);
    verifier(dessiner().est(0, 0) && dit(L"ancienne copie"), "l'autre parti, la nouvelle reprend le détour de la première");
    q.cacher(false), verifier(q.decrocher() && FreeLibrary(q.m) && dessiner().est(1, 0), "et le lui rend");

    fabriquer(), FreeLibrary(p.m);
    printf("\n%d faute(s)\n", fautes);
    return fautes;
}
/// Deux vraies copies, rangées comme celles de ViceCut : c'est à leur chemin qu'on les reconnaît.
static std::wstring copies() {
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t), GetLongPathNameW(t, t, MAX_PATH);
    std::wstring d = std::wstring(t) + L"vicecut-essai-hud-" + std::to_wstring(GetCurrentProcessId());
    for (const wchar_t* x : {L"", L"\\vicecut", L"\\cache"}) CreateDirectoryW((d += x).c_str(), nullptr);
    const std::wstring ps = d + L"\\construire.ps1";
    FILE* f = nullptr;
    if (_wfopen_s(&f, ps.c_str(), L"wb") || !f) return d;
    fputs("\xEF\xBB\xBF" R"(param($source, $vers)
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$msvc = (Get-ChildItem "$vs\VC\Tools\MSVC" -Directory | Sort-Object { [version]$_.Name } | Select-Object -Last 1).FullName
$kit = 'C:\Program Files (x86)\Windows Kits\10'
$v = (Get-ChildItem "$kit\Include" -Directory | Where-Object { Test-Path "$($_.FullName)\um\windows.h" } | Sort-Object { [version]$_.Name } | Select-Object -Last 1).Name
$env:INCLUDE = "$msvc\include;$kit\Include\$v\ucrt;$kit\Include\$v\um;$kit\Include\$v\shared"
$env:LIB = "$msvc\lib\x64;$kit\Lib\$v\ucrt\x64;$kit\Lib\$v\um\x64"
Set-Location -LiteralPath $vers
& "$msvc\bin\Hostx64\x64\cl.exe" /nologo /std:c++20 /utf-8 /O2 /EHsc /MT /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /LD /DCOPIE $source /Fe:coeur-essai-1.dll
Copy-Item coeur-essai-1.dll coeur-essai-2.dll
Copy-Item coeur-essai-1.dll autre-mod.dll
)", f), fclose(f);
    wchar_t source[MAX_PATH];
    const char* ici_ = __FILE__;
    GetFullPathNameW(std::wstring(ici_, ici_ + strlen(ici_)).c_str(), MAX_PATH, source, nullptr);
    _wsystem((L"powershell -NoProfile -ExecutionPolicy Bypass -File \"" + ps + L"\" \"" + source + L"\" \"" + d + L"\"").c_str());
    return d;
}
int wmain() {
    SetConsoleOutputCP(CP_UTF8), setvbuf(stdout, nullptr, _IONBF, 0);
    g_un.detour = un, g_deux.detour = deux, g_trois.detour = trois;
    vh::hookInstall = poser, vh::hookRemove = retirer, vh::patternFind = chercher;
#ifdef ANCIEN
    passeAvant(ici(), true);
    return printf("\n%d faute(s)\n", fautes), fautes != 0;
#else
    hud::journal = [](const std::wstring& x) { g_lignes.push_back(x); };
    const std::wstring d = copies();
    const bool rate = essais(d) != 0;
    for (const wchar_t* x : {L"coeur-essai-1.dll", L"coeur-essai-1.lib", L"coeur-essai-1.exp", L"coeur-essai-2.dll", L"autre-mod.dll", L"test_hud_hook.obj", L"construire.ps1"}) DeleteFileW((d + L"\\" + x).c_str());
    for (std::wstring x = d; x.find(L"vicecut-essai-hud-") != std::wstring::npos; x.resize(x.rfind(L'\\'))) RemoveDirectoryW(x.c_str());
    return rate;
#endif
}
#endif
