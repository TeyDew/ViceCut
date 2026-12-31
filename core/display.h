// Quelle image du jeu montre chaque image affichée.
//
// La carte graphique peut en inventer entre deux images du jeu (DLSS-G : jusqu'à trois affichées sur quatre), et ViceHook donne la main
// à chacune, après elle. Jusqu'à la 1.24.0, overlay.h redessinait quatre fois de suite à la même place pendant que le décor avançait :
// les tracés traînaient dès que la vue bougeait (mesuré : une image toutes les 5,2 ms, un dessin toutes les 21).
//
// Le rendu du jeu passe ici une fois par image, quand il confie son décor à Streamline (slSetTagForFrame) : c'est le numéro N. Les images
// affichées, elles, sont comptées par J. Reste à savoir laquelle est laquelle, car la carte garde une avance qui change. On ne devine pas :
// quelques lignes de pixels du décor de N et de chaque image affichée sont recopiées, et comparées un peu plus tard. Celle qui montre N
// pour de vrai lui est identique ; celles qui sont inventées, non. Il suffit que la vue bouge, et c'est là seulement que cela compte.
#pragma once
#include "mask.h"
#include "hooks.h"

#include <d3d12.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>

namespace affichage {
/// Ce que le jeu confie à Streamline (ResourceTag et Resource, version 1).
struct Image { void* suite; uint8_t sorte[16]; uint64_t version; uint64_t type; ID3D12Resource* d3d; void *memoire, *vue; uint32_t etat; };
struct Tag { void* suite; uint8_t sorte[16]; uint64_t version; const Image* image; uint32_t genre, vie, zone[4]; };
static_assert(sizeof(Tag) == 64 && offsetof(Image, d3d) == 40 && offsetof(Image, etat) == 64);
constexpr uint32_t PROFONDE = 0, DECOR = 2;

// ---- les pixels recopiés : quatre bandes de 128 x 8
constexpr int BANDES = 4, LARGE = 128, HAUT = 8, PAS = 512, TAILLE = BANDES * HAUT * PAS, NT = 16, NP = 64;
inline ID3D12Resource* g_lecture;
inline const uint8_t* g_octets;
struct Prise { long n = -1; ULONGLONG quand = 0; uint32_t format = 0; long j = 0; };
inline Prise g_t[NT], g_p[NP];
inline std::mutex g_verrou;
inline std::atomic<long> g_n{-1}, g_j{-1};  // la dernière image du jeu confiée ; la dernière affichée
inline std::atomic<long> g_ancres{0}, g_egales{0};
inline std::atomic<bool> g_refus{false};
/// L'image affichée J0 montre l'image du jeu N0, et chacune des suivantes avance de PAS_.
struct Ancre { long j = -1, n = -1; double pas = 1; ULONGLONG quand = 0; };
inline Ancre g_ancre;
inline long g_lu = -1;

inline bool lisible(uint32_t f) { return f == DXGI_FORMAT_R8G8B8A8_UNORM || f == DXGI_FORMAT_R8G8B8A8_TYPELESS || f == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || f == DXGI_FORMAT_B8G8R8A8_UNORM || f == DXGI_FORMAT_B8G8R8A8_TYPELESS || f == DXGI_FORMAT_R10G10B10A2_UNORM || f == DXGI_FORMAT_R10G10B10A2_TYPELESS; }
inline DXGI_FORMAT franc(uint32_t f) { return f >= 23 && f <= 24 ? DXGI_FORMAT_R10G10B10A2_UNORM : f == 87 || f == 90 ? DXGI_FORMAT_B8G8R8A8_UNORM : DXGI_FORMAT_R8G8B8A8_UNORM; }
inline bool preparer(ID3D12Resource* i) {
    if (g_lecture || g_refus) return !g_refus;
    g_refus = true;
    ID3D12Device* c = nullptr;
    if (FAILED(i->GetDevice(IID_PPV_ARGS(&c))) || !c) return false;
    D3D12_HEAP_PROPERTIES t{D3D12_HEAP_TYPE_READBACK, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    D3D12_RESOURCE_DESC b{D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(NT + NP) * TAILLE, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE};
    void* q = nullptr;
    if (SUCCEEDED(c->CreateCommittedResource(&t, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&g_lecture))) && SUCCEEDED(g_lecture->Map(0, nullptr, &q)) && q)
        g_octets = static_cast<const uint8_t*>(q), g_refus = false;
    c->Release();
    return !g_refus;
}
/// Ne touche à rien de l'état de la liste : ce ne sont que des copies.
inline bool copier(ID3D12GraphicsCommandList* l, ID3D12Resource* i, int ou, uint32_t* format) {
    const D3D12_RESOURCE_DESC d = i->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1 || !lisible(uint32_t(d.Format)) || d.Width < LARGE * 6 || d.Height < 200 || !preparer(i)) return false;
    *format = uint32_t(d.Format);
    const D3D12_TEXTURE_COPY_LOCATION de{i, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    static constexpr float X[BANDES]{0.2f, 0.7f, 0.35f, 0.6f}, Y[BANDES]{0.3f, 0.42f, 0.62f, 0.8f};
    for (int k = 0; k < BANDES; k++) {
        D3D12_TEXTURE_COPY_LOCATION vers{g_lecture, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
        vers.PlacedFootprint = {UINT64(ou) * TAILLE + UINT64(k) * HAUT * PAS, {franc(*format), LARGE, HAUT, 1, PAS}};
        const UINT x = UINT(X[k] * float(d.Width)), y = UINT(Y[k] * float(d.Height));
        const D3D12_BOX b{x, y, 0, x + LARGE, y + HAUT, 1};
        l->CopyTextureRegion(&vers, 0, 0, 0, &de, &b);
    }
    return true;
}
inline float vert(uint32_t v, uint32_t format) { return format >= 23 && format <= 24 ? float((v >> 10) & 1023) / 1023 : float((v >> 8) & 255) / 255; }
/// L'écart moyen entre deux recopies, sur 255.
inline float ecart(int a, uint32_t fa, int b, uint32_t fb) {
    const uint8_t *p = g_octets + size_t(a) * TAILLE, *q = g_octets + size_t(b) * TAILLE;
    float s = 0;
    for (int y = 0; y < BANDES * HAUT; y++)
        for (int x = 0; x < LARGE; x += 2) {
            uint32_t u, v;
            memcpy(&u, p + y * PAS + x * 4, 4), memcpy(&v, q + y * PAS + x * 4, 4);
            s += std::fabs(vert(u, fa) - vert(v, fb));
        }
    return s * 255 / float(BANDES * HAUT * LARGE / 2);
}
/// La lumière moyenne du décor, de 0 à 1, dans la dernière image que la carte a finie ; -1 si on ne sait pas.
inline float clarte() {
    std::lock_guard<std::mutex> g(g_verrou);
    const ULONGLONG ici = GetTickCount64();
    const Prise* p = nullptr;
    for (const Prise& t : g_t) if (t.n >= 0 && t.format && ici - t.quand > 70 && ici - t.quand < 900 && (!p || t.n > p->n)) p = &t;
    if (!p || !g_octets) return -1;
    const uint8_t* q = g_octets + size_t(p - g_t) * TAILLE;
    float s = 0;
    for (int y = 0; y < BANDES * HAUT; y++) for (int x = 0; x < LARGE; x += 4) { uint32_t u; memcpy(&u, q + y * PAS + x * 4, 4), s += vert(u, p->format); }
    return s / float(BANDES * HAUT * LARGE / 4);
}
inline float g_dernier[2];
inline double g_visees[NP];       // ce que l'on croyait montrer, image affichée par image affichée
inline std::atomic<long> g_justes{0}, g_fausses{0};  // labo : vérifié après coup
/// Les images affichées il y a assez longtemps pour que la carte ait fini : celle qui montre une image du jeu pour de vrai sert de repère.
inline void comparer(ULONGLONG ici) {
    for (int tour = 0; tour < 2 && g_lu < g_j; tour++) {
        const long j = std::max(g_lu + 1, long(g_j) - NP + 8);
        const Prise& p = g_p[j % NP];
        if (p.n == j && ici - p.quand < 70) return;
        g_lu = j;
        if (p.n != j || !p.format) continue;
        float un = 1e9f, deux = 1e9f;
        long qui = -1;
        for (const Prise& t : g_t) {
            if (t.n < 0 || !t.format || t.quand > p.quand || p.quand - t.quand > 160 || t.n > g_n - 2) continue;
            const float e = ecart(int(&t - g_t), t.format, NT + int(j % NP), p.format);
            if (e < un) deux = un, un = e, qui = t.n; else deux = std::min(deux, e);
        }
        g_dernier[0] = un, g_dernier[1] = deux;
        if (qui < 0 || un > 0.3f || deux > 1e8f || deux < un * 4 + 0.4f) { g_egales++; continue; }  // rien ne bouge, ou c'est une image inventée
        (std::fabs(g_visees[j % NP] - double(qui)) < 0.01 ? g_justes : g_fausses)++;
        // Un désaccord doit se redire à l'image suivante : à l'arrêt, deux images du jeu peuvent se ressembler à s'y tromper.
        static double doute;
        const double saut = double(qui) - (double(g_ancre.n) + double(j - g_ancre.j) * g_ancre.pas);
        if (g_ancre.j >= 0 && std::fabs(saut) > 0.01 && std::fabs(saut - std::exchange(doute, saut)) > 0.01) continue;
        g_ancres++, g_ancre.j = j, g_ancre.n = qui, g_ancre.quand = ici;
    }
}

// ---- le rendu du jeu
using DonnerFn = int (*)(const void*, const void*, const Tag*, uint32_t, void*);
inline HMODULE g_module;
inline DonnerFn g_vraie;
inline void* g_cible;
inline int g_crochet;
inline relais::Reprise g_reprise;
constexpr int REPRIS = 0x7FFFFFFF;
inline std::atomic<bool> g_oui{false};  // un clip est ouvert
inline std::atomic<int> g_dedans{0};
inline long (*g_rang)();                // le dessin que prépare le fil du jeu
inline std::atomic<bool> g_patient{false};  // un export est ouvert
inline int8_t g_ecarts[2048]{}, g_choisis[2048]{};  // labo : l'écart de chaque image, et celui que l'on a retenu
inline std::atomic<int> g_decalage{0};  // N + g_decalage : le rang du dessin fait pour l'image N
inline void (*g_profondeur)(void* liste, const Image&, long n);  // la profondeur de l'image N (falling_snow.h)
inline void noter(const Tag* t, uint32_t n, void* liste) {
    __try {
        for (uint32_t i = 0; i < n && g_profondeur && liste; i++) if (t[i].genre == PROFONDE && t[i].image && t[i].image->d3d) g_profondeur(liste, *t[i].image, g_n + 1);
        for (uint32_t i = 0; i < n; i++) {
            if (t[i].genre != DECOR || !t[i].image || !t[i].image->d3d || !liste) continue;
            if (g_module) masque::accrocher(g_module, static_cast<ID3D12GraphicsCommandList*>(liste));
            const long m = g_n + 1, d = g_rang ? g_rang() - m : 0;
            // Le fil du jeu et celui du rendu avancent ensemble, à un cheveu près : l'écart le plus fréquent des dernières images.
            // Un export en regarde bien plus : sur trente et une, il basculait d'un cran pendant des dizaines d'images.
            static long vus[181];
            const long fenetre = g_patient ? 181 : 31;
            vus[m % 181] = d, g_ecarts[m % 2048] = int8_t(std::clamp(d, -99L, 99L)), g_choisis[m % 2048] = int8_t(std::clamp(int(g_decalage), -99, 99));
            int mieux = 0;
            const auto vu = [&](long k) { return vus[(m + 181 - k) % 181]; };
            for (long x = -3; x <= 3; x++) { int c = 0; for (long k = 0; k < fenetre; k++) c += vu(k) == d + x; if (c > mieux) mieux = c, g_decalage = int(d + x); }
            Prise& p = g_t[m % NT];
            p = {-1, GetTickCount64(), 0, g_j};
            if ((t[i].image->etat & D3D12_RESOURCE_STATE_COPY_SOURCE) && !g_refus) copier(static_cast<ID3D12GraphicsCommandList*>(liste), t[i].image->d3d, int(m % NT), &p.format);
            p.n = m, g_n = m;
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_refus = true;
    }
}
inline int donner(const void* image, const void* vue, const Tag* t, uint32_t n, void* liste) {
    g_dedans++;
    if (g_oui && t && n && n <= 32) {
        std::lock_guard<std::mutex> g(g_verrou);
        noter(t, n, liste);
    }
    const int r = g_vraie(image, vue, t, n, liste);
    g_dedans--;
    return r;
}
/// À chaque image affichée, avant d'y dessiner : quel dessin elle doit montrer (un rang, et une part du chemin vers lui). Faux si on ne le sait pas.
inline bool suivante(ID3D12GraphicsCommandList* l, ID3D12Resource* i, double& rang) {
    std::lock_guard<std::mutex> g(g_verrou);
    const ULONGLONG ici = GetTickCount64();
    const long j = g_j + 1;
    if (g_oui && i && g_n >= 0 && !g_refus) {
        Prise& p = g_p[j % NP];
        p = {-1, ici, 0};
        D3D12_RESOURCE_BARRIER b{D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, D3D12_RESOURCE_BARRIER_FLAG_NONE, {{i, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE}}};
        l->ResourceBarrier(1, &b);
        copier(l, i, NT + int(j % NP), &p.format);
        std::swap(b.Transition.StateBefore, b.Transition.StateAfter), l->ResourceBarrier(1, &b);
        p.n = j;
    }
    g_j = j;
    if (g_n < 0 || ici - g_t[g_n % NT].quand > 400) return false;  // pas de Streamline, ou il ne sert plus
    if (g_octets) comparer(ici);
    Ancre& a = g_ancre;
    // Combien d'images affichées pour une du jeu, compté sur les douze dernières.
    if (const Prise &x = g_t[g_n % NT], &y = g_t[(g_n + NT - 12) % NT]; x.n == g_n && y.n == g_n - 12)
        if (const double m = std::round(double(x.j - y.j) / 12); m >= 1 && m <= 6 && std::fabs(double(x.j - y.j) / 12 - m) < 0.2 && std::fabs(a.pas * m - 1) > 0.01) a = {-1, -1, 1 / m, ici};
    double n = a.j < 0 ? -1e9 : double(a.n) + double(j - a.j) * a.pas;
    if (n > double(g_n) + 0.01 || n < double(g_n) - 4) n = double(g_n) - (a.pas < 1 ? 0.5 : 0), a.n = long(std::floor(n)), a.j = j - long(std::lround((n - std::floor(n)) / a.pas));  // perdu : le prochain mouvement le redira
    return g_visees[j % NP] = n, rang = n + g_decalage, true;
}
inline void repartir() {
    std::lock_guard<std::mutex> g(g_verrou);
    for (auto& p : g_t) p = {};
    for (auto& p : g_p) p = {};
    g_n = -1, g_j = -1, g_lu = -1, g_ancre = {};
}
/// À l'ouverture d'un clip. Sans Streamline, il n'y a pas d'image inventée à suivre.
inline bool accrocher(HMODULE m) {
    g_module = m, masque::g_image = [] { return g_n + 1; };
    if (g_crochet) return g_crochet > 0;
    const HMODULE s = GetModuleHandleW(L"sl.interposer.dll");
    g_cible = s ? reinterpret_cast<void*>(GetProcAddress(s, "slSetTagForFrame")) : nullptr;
    if (!g_cible || !vh::hookInstall || !vh::hookRemove) return false;
    g_crochet = vh::hookInstall(m, g_cible, reinterpret_cast<void*>(&donner), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_cible, reinterpret_cast<void*>(&donner), reinterpret_cast<void**>(&g_vraie), g_reprise)) g_crochet = REPRIS;
    if (g_crochet <= 0) g_crochet = -1;
    return g_crochet > 0;
}
/// Vrai quand plus personne n'est dans notre code. Après trace::arreter : la carte a fini ses copies.
inline bool decrocher() {
    g_oui = false;
    bool bon = true;
    if (g_crochet > 0) {
        if (!relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
        g_crochet = 0;
        for (int i = 0; i < 100 && g_dedans; i++) Sleep(2);
        bon = !g_dedans;
    }
    bon &= masque::decrocher();
    Sleep(120);
    if (bon) masque::liberer();
    if (bon && g_lecture) g_lecture->Release(), g_lecture = nullptr, g_octets = nullptr;
    return bon;
}
}  // namespace affichage
