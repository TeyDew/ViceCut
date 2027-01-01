// Le HUD du jeu (carte, argent, armes, aides) : une seule fonction du jeu le dessine, quatre fois par image. Tant que
// l'éditeur est ouvert, elle ne fait rien, sauf pour les messages du système, qui doivent toujours se voir.
#pragma once
#include "hooks.h"
#include "vicehook.h"

#include <intrin.h>

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

namespace hud {
using DessinFn = uint64_t(__fastcall*)(void**, void*, void*, void*);
inline void (*journal)(const std::wstring&);
inline std::atomic<bool> g_cache{false};
inline std::atomic<int> g_dedans{0};
inline std::atomic<long> g_sautes{0};

// D'autres mods détournent la même fonction (Menyoo l'appelle ui_exec_draw_list). Le premier arrivé écrit « FF 25 00000000 <adresse> » sur son début :
// ViceCut prend alors sa place dans cette adresse, et l'appelle ensuite. Sinon, c'est un détour ordinaire de ViceHook.
constexpr uint8_t ORIGINE[16]{0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28};
constexpr uint8_t SAUT[6]{0xFF, 0x25, 0, 0, 0, 0};
constexpr int REPRIS = 1 << 30, ETAGES = 8;
inline std::mutex g_verrou;
inline uint8_t* g_cible;
inline bool g_absente;
// La fonction du jeu sans aucun détour. Pas celle que rend ViceHook : elle revient six octets après le début, là où un mod passé après nous écrit son saut.
inline DessinFn g_pont;
inline int g_crochet;
inline uint8_t g_notre[5];                    // le saut que ce détour a laissé au début
inline relais::Reprise g_reprise;
// Chaque fois que l'on passe devant un mod, c'est avec une autre adresse à nous : il garde la précédente comme suite, et la remet au début s'il s'en va.
inline std::atomic<DessinFn> g_suites[ETAGES];  // le mod qu'appelle chaque étage
inline int g_haut = -1;                         // l'étage posé au début de la fonction
inline bool g_dessous;                          // un mod que l'on ne voit plus au début a peut-être gardé une de nos adresses
struct Tenu { LONG64 qui; HMODULE m; };
inline std::vector<Tenu> g_tenus;               // leurs DLL, gardées en mémoire tant que l'on peut les appeler

template <class F> uint64_t passer(void** a, F&& suite) {
    g_dedans++;
    uint64_t r = 0;
    // a[1] est le tri des éléments à dessiner ; celui du système est « mov al, [rdx+11h] ; ret ».
    const bool systeme = a && a[1] && *static_cast<const uint32_t*>(a[1]) == 0xC311428A;
    if (g_cache.load(std::memory_order_relaxed) && !systeme) g_sautes++;
    else r = suite();
    g_dedans--;
    return r;
}
inline uint64_t __fastcall dessin(void** a, void* b, void* c, void* d) {
    return passer(a, [&] { return g_pont(a, b, c, d); });
}
/// Un mod qui se remet devant nous peut nous appeler depuis l'appel que l'on vient de lui faire : au second passage, le jeu.
template <int I> uint64_t __fastcall etage(void** a, void* b, void* c, void* d) {
    thread_local bool dedans = false;
    return passer(a, [&] {
        if (dedans) return g_pont(a, b, c, d);
        dedans = true;
        const uint64_t r = g_suites[I].load()(a, b, c, d);
        dedans = false;
        return r;
    });
}
constexpr DessinFn ETAGE[ETAGES]{etage<0>, etage<1>, etage<2>, etage<3>, etage<4>, etage<5>, etage<6>, etage<7>};
inline void dire(const std::wstring& quoi) {
    static std::wstring dit;
    if (quoi != dit && journal) journal(L"affichage du jeu : " + quoi);
    dit = quoi;
}
inline bool lire(const void* de, void* a, size_t n) {
    __try {
        memcpy(a, de, n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
inline LONG64 adresse(DessinFn f) { return reinterpret_cast<LONG64>(f); }
/// D'un coup, pour que le jeu ne lise jamais une adresse à moitié écrite.
inline bool echanger(LONG64 de, LONG64 a) {
    DWORD avant, x;
    if (!VirtualProtect(g_cible + 6, 8, PAGE_EXECUTE_READWRITE, &avant)) return false;
    bool ok = false;
    __try {
        ok = InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(g_cible + 6), a, de) == de;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}  // un autre mod vient de reprotéger la page
    VirtualProtect(g_cible + 6, 8, avant, &x);
    return ok;
}
inline std::wstring nomDe(LONG64 ou) {
    HMODULE m = nullptr;
    wchar_t n[MAX_PATH]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(ou), &m) || !GetModuleFileNameW(m, n, MAX_PATH)) return L"un autre mod";
    const wchar_t* s = wcsrchr(n, L'\\');
    return s ? s + 1 : n;
}
inline bool trouver() {
    int n = 0;
    // Sans les seize premiers octets : c'est là qu'un autre mod a pu écrire.
    auto p = static_cast<uint8_t*>(vh::patternFind("44 8B 35 ? ? ? ? 4C 8D 3D ? ? ? ? 43 8B 04 B7 85 C0 0F 8E ? ? ? ? 48 8D 15 ? ? ? ? 48 89 CE 45 31 E4 4C 8D 2D", &n));
    if (g_absente = !p || n != 1; g_absente) return dire(L"pas caché, fonction du jeu introuvable"), false;
    p -= 16;
    if ((reinterpret_cast<uintptr_t>(p + 6) & 63) > 56) return dire(L"pas caché, fonction du jeu mal placée"), false;
    return g_cible = p, true;
}
inline bool ponter() {
    if (g_pont) return true;
    auto p = static_cast<uint8_t*>(VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!p) return false;
    const uint8_t* suite = g_cible + 16;
    memcpy(p, ORIGINE, 16), memcpy(p + 16, SAUT, 6), memcpy(p + 22, &suite, 8);
    g_pont = reinterpret_cast<DessinFn>(p);
    return true;
}
inline int rang(LONG64 qui) {
    for (int i = 0; i < ETAGES; i++) if (adresse(ETAGE[i]) == qui) return i;
    return -1;
}
/// Le jeu repasse par l'étage K : ceux au-dessus ne servent plus. Un seul de moins, c'est le dernier mod qui s'en va ; plus, et un autre a encore notre adresse.
inline void baisser(int k) {
    g_dessous |= g_haut - k > 1;
    for (int i = k + 1; i < ETAGES; i++) g_suites[i] = g_pont;
    g_haut = k;
}
/// Lâche les DLL que plus aucun étage n'appelle, une fois que personne n'est en route vers elles.
inline void lacher() {
    if (g_dedans) return;
    std::erase_if(g_tenus, [](const Tenu& t) {
        for (const auto& f : g_suites) if (adresse(f) == t.qui) return false;
        return FreeLibrary(t.m), true;
    });
}
/// Ce mod est maintenant au début de la fonction : sa DLL reste, il ne peut plus savoir que le jeu l'appelle encore.
inline void garder(LONG64 qui) {
    std::erase_if(g_tenus, [qui](const Tenu& t) { return t.qui == qui; });
}
/// Ce mod est repassé devant : les étages d'avant ne doivent plus l'appeler une seconde fois, mais passer à celui du dessous.
inline void oublier(LONG64 qui) {
    for (int i = 0; i <= g_haut; i++) if (adresse(g_suites[i]) == qui) g_suites[i] = i ? ETAGE[i - 1] : g_pont;
}
inline void partager(LONG64 qui) {
    const bool plein = g_haut + 1 == ETAGES;
    if (plein && adresse(g_suites[g_haut]) != qui) return dire(L"pas caché, trop de mods se disputent la fonction");
    uint8_t x[30];
    const bool pont = lire(reinterpret_cast<void*>(qui), x, 30) && !memcmp(x, reinterpret_cast<void*>(g_pont), 30);  // laissé là par une ancienne copie
    const int k = plein ? g_haut : g_haut + 1;
    if (!plein) {
        HMODULE m = nullptr;
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(qui), &m)) g_tenus.push_back({qui, m});
        else if (!pont) return dire(L"pas caché, " + nomDe(qui) + L" tient la fonction");  // rien ne dit quand cette mémoire s'en ira
        g_suites[k] = reinterpret_cast<DessinFn>(qui);
    }
    if (!echanger(qui, adresse(ETAGE[k]))) {
        if (!plein) g_suites[k] = g_pont;
        return dire(L"pas caché, " + nomDe(qui) + L" tient la fonction");
    }
    if (plein) g_dessous = true;
    else oublier(qui), g_haut = k;
    dire(pont ? L"caché, détour repris à une ancienne copie" : L"caché, détour partagé avec " + nomDe(qui));
}
inline bool notre(const uint8_t* o) { return g_crochet > 0 && !memcmp(o, g_notre, 5); }
/// Vérifie que le jeu passe toujours par nous, et y revient sinon.
inline void tenir(HMODULE m, bool ouvre) {
    std::lock_guard<std::mutex> un(g_verrou);
    if (!vh::hookInstall || !vh::hookRemove || !vh::patternFind || (!g_cible && !(ouvre && !g_absente && trouver()))) return;
    uint8_t o[16];
    if (!lire(g_cible, o, 16)) return dire(L"pas caché, fonction du jeu illisible");
    if (!ponter()) return dire(L"pas caché, mémoire refusée");
    lacher();
    void* vraie = nullptr;
    LONG64 qui;
    memcpy(&qui, o + 6, 8);
    if (!memcmp(o, SAUT, 6)) {
        if (const int k = rang(qui); k >= 0) return baisser(k);
        return partager(qui);
    }
    if (notre(o)) return baisser(-1);
    if (!memcmp(o, ORIGINE, 16)) {
        baisser(-1);
        if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);  // notre saut a été effacé
        g_crochet = vh::hookInstall(m, g_cible, reinterpret_cast<void*>(&dessin), &vraie, nullptr, 0);
        if (g_crochet <= 0) return dire(L"pas caché, ViceHook refuse le détour");
        memcpy(g_notre, g_cible, 5);
        return dire(L"caché, détour direct");
    }
    if (g_crochet <= 0 && relais::reprendre(g_cible, reinterpret_cast<void*>(&dessin), &vraie, g_reprise)) {
        baisser(-1);
        g_crochet = REPRIS, memcpy(g_notre, g_cible, 5);
        return dire(L"caché, détour repris à une ancienne copie");
    }
    if (g_haut >= 0 || g_crochet > 0) return void(g_dessous = true);  // un autre genre de saut, posé sur le nôtre : il nous appelle encore
    if (o[0] != 0xE9) return dire(L"pas caché, début de fonction inconnu");
    int32_t d;
    memcpy(&d, o + 1, 4);
    const uint8_t* s = g_cible + 5 + d;
    qui = reinterpret_cast<LONG64>(s);
    if (uint8_t x[14]; lire(s, x, 14) && !memcmp(x, SAUT, 6)) memcpy(&qui, x + 6, 8);
    dire(L"pas caché, fonction déjà détournée par " + nomDe(qui));
}
/// Depuis le script, à chaque passage.
inline void cacher(HMODULE m, bool oui) {
    static bool avant = false;
    static ULONGLONG prochain = 0;
    g_cache = oui;
    const bool ouvre = oui && !avant;
    avant = oui;
    if (!oui || (!ouvre && GetTickCount64() < prochain)) return;
    tenir(m, ouvre);
    prochain = GetTickCount64() + 2000;
}
/// Vrai quand plus rien ne mène à notre code. Si un autre mod est passé par-dessus, rien n'est réécrit : sa suite, c'est nous.
inline bool rendre() {
    if (!g_cible || !g_pont) return true;
    uint8_t o[16];
    if (!lire(g_cible, o, 16)) return false;
    LONG64 qui;
    memcpy(&qui, o + 6, 8);
    if (!memcmp(o, SAUT, 6)) {
        if (const int k = rang(qui); k >= 0) {
            baisser(k);
            const LONG64 suite = adresse(g_suites[k]);
            if (!echanger(qui, suite)) return false;
            garder(suite), baisser(k - 1);
        } else if (g_haut >= 0) {
            oublier(qui), garder(qui);
            return false;
        }
        if (g_haut >= 0) return false;
    } else if (notre(o) || !memcmp(o, ORIGINE, 16)) baisser(-1);
    else if (g_haut >= 0) return false;
    if (g_crochet > 0 && !relais::rendre(g_reprise)) {
        if (!lire(g_cible, o, 16) || (!notre(o) && memcmp(o, ORIGINE, 16))) return false;
        vh::hookRemove(g_crochet);
        if (!lire(g_cible, o, 16) || notre(o)) return false;
    }
    g_crochet = 0;
    return !g_dessous;
}
// Le HUD a une autre moitié : des effets posés sur toute l'image (dégradé jaune dans un coin quand l'honneur change, voile rouge,
// lueurs de la police, etc.), les mêmes « piles » que les filtres du mode photo. Le jeu les demande toutes par une seule fonction.
// Éditeur ouvert, il n'en part plus aucune que ViceCut n'ait demandée ; celles qui jouaient déjà sont ramenées à rien, puis rendues.
using PileFn = void(__fastcall*)(uint32_t, uint32_t, uint32_t, float, uint8_t);
inline PileFn g_vraiePile;
inline int g_crochetPile;
inline std::atomic<DWORD> g_nous{0};  // le fil où ViceCut est en train d'en demander une
struct Vue { std::atomic<uint32_t> pile{0}; std::atomic<int> retenues{0}; std::atomic<void*> qui{nullptr}; };
inline Vue g_vues[128];  // celles que le jeu a demandées depuis le début
struct Nous { Nous() { g_nous = GetCurrentThreadId(); } ~Nous() { g_nous = 0; } };

inline void __fastcall pile(uint32_t h, uint32_t b, uint32_t c, float d, uint8_t e) {
    g_dedans++;
    if (g_nous.load(std::memory_order_relaxed) == GetCurrentThreadId()) g_vraiePile(h, b, c, d, e);
    else {
        const bool retenir = g_cache.load(std::memory_order_relaxed);
        for (Vue& v : g_vues) {
            uint32_t rien = 0;
            if (v.pile != h && !v.pile.compare_exchange_strong(rien, h) && rien != h) continue;
            if (retenir) v.retenues++, v.qui = _ReturnAddress();
            break;
        }
        if (!retenir) g_vraiePile(h, b, c, d, e);
    }
    g_dedans--;
}
/// Depuis le script, dès le début : il faut savoir ce qui joue déjà quand l'éditeur s'ouvre.
inline bool accrocherPiles(HMODULE m) {
    if (g_crochetPile || !vh::hookInstall || !vh::hookRemove || !vh::patternFind) return g_crochetPile > 0;
    g_crochetPile = -1;
    int n = 0;
    void* p = vh::patternFind("41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 C5 F8 29 74 24 60 C5 F8 28 F3 44 89 C5 89 D3 89 CF E8 ? ? ? ? "
                              "48 85 C0 0F 84 ? ? ? ? 48 8B 00 8A 88 28 01 00 00", &n);
    if (!p || n != 1) return false;
    const int id = vh::hookInstall(m, p, reinterpret_cast<void*>(&pile), reinterpret_cast<void**>(&g_vraiePile), nullptr, 0);
    if (id > 0) g_crochetPile = id;
    return id > 0;
}
/// À chaque passage du script.
inline std::vector<uint32_t> g_eteintes;
inline void eteindre(bool oui) {
    static bool avant = false;
    if (oui && !avant)
        for (Vue& v : g_vues) if (v.pile && vh::appel<bool>(jeu::ANIMPOSTFX_IS_PLAYING, uint32_t(v.pile))) g_eteintes.push_back(v.pile);
    if (oui) for (uint32_t h : g_eteintes) vh::appel(jeu::ANIMPOSTFX_SET_STRENGTH, h, 0.0f);
    if (!oui && avant) {
        for (uint32_t h : g_eteintes) if (vh::appel<bool>(jeu::ANIMPOSTFX_IS_PLAYING, h)) vh::appel(jeu::ANIMPOSTFX_SET_STRENGTH, h, 1.0f);
        g_eteintes.clear();
    }
    avant = oui;
}
/// Ce qui a été retenu depuis la dernière fois, pour le journal : « empreinte ×fois depuis game+adresse ».
inline std::wstring retenues() {
    std::wstring r;
    size_t t = 0;
    const char* base = vh::getGameImage ? static_cast<const char*>(vh::getGameImage(&t)) : nullptr;
    for (Vue& v : g_vues)
        if (const int n = v.retenues.exchange(0)) {
            wchar_t x[80];
            swprintf_s(x, L"%s%x ×%d depuis game+%llx", r.empty() ? L"" : L", ", uint32_t(v.pile), n, (unsigned long long)(static_cast<const char*>(v.qui.load()) - base));
            r += x;
        }
    return r;
}

/// Rend les fonctions au jeu. Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    g_cache = false;
    bool libre;
    {
        std::lock_guard<std::mutex> un(g_verrou);
        libre = rendre();
        if (!libre) dire(L"un autre mod est passé par-dessus le détour, il reste et laisse passer");
    }
    if (g_crochetPile > 0) vh::hookRemove(g_crochetPile);
    if (g_crochetPile > 0 || g_cible) {
        for (int i = 0; i < 200 && g_dedans; i++) Sleep(5);
        Sleep(30);
    }
    g_crochetPile = 0;
    std::lock_guard<std::mutex> un(g_verrou);
    lacher();
    return libre && !g_dedans;
}
}  // namespace hud
