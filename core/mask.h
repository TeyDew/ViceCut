// La forme exacte de ce qui est choisi, telle que le jeu l'a dessinée.
//
// Pour son surlignage, le jeu redessine à part ce qu'on lui a marqué (ENABLE_ENTITYMASK), puis agrandit cette image à la taille de
// l'écran : noire partout, rouge là où l'objet se voit (vu : aileron, vitres et roues au pixel près). Tequila traduit le
// Direct3D de la console : la case où le jeu range cette image ne mène pas à la vraie. On la reconnaît donc au passage, quand le rendu a
// fini de la remplir : c'est la seule en RVBA 8 bits, à la taille de l'écran, qui passe de « on y dessine » à « on la lit » avec, tout à
// côté, sa compagne à deux octets par pixel. La part utile est recopiée, et overlay.h en tire le contour et la teinte.
#pragma once
#include "hooks.h"

#include <d3d12.h>

#include <algorithm>
#include <atomic>
#include <mutex>

namespace masque {
constexpr int NB = 6;
constexpr UINT PAS = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;
/// La part recopiée pour l'image N du jeu : sa place dans l'écran, et le pas d'une ligne en octets.
struct Copie { ID3D12Resource* r = nullptr; UINT64 taille = 0; long n = -1; UINT x = 0, y = 0, l = 0, h = 0, pas = 0; };
inline Copie g_copies[NB];
inline std::mutex g_verrou;
inline std::atomic<bool> g_veut{false};          // quelque chose est marqué
inline std::atomic<ULONGLONG> g_veutA{0};        // depuis quand c'est celui-là
inline std::atomic<bool> g_permis{true};         // labo : « masque 0|1 »
inline std::atomic<ULONGLONG> g_vuA{0};          // la dernière recopie
inline std::atomic<long> g_faites{0};
inline std::atomic<int> g_large{0}, g_haut{0};   // l'image affichée
/// Où il est dans l'image, en parts d'image, marge comprise.
inline std::mutex g_verrouZone;
inline float g_zone[4]{0, 0, 1, 1};
inline void cadrer(float x0, float y0, float x1, float y1) {
    const float mx = 0.02f + (x1 - x0) * 0.15f, my = 0.03f + (y1 - y0) * 0.15f;
    std::lock_guard<std::mutex> g(g_verrouZone);
    g_zone[0] = std::clamp(x0 - mx, 0.f, 1.f), g_zone[1] = std::clamp(y0 - my, 0.f, 1.f), g_zone[2] = std::clamp(x1 + mx, 0.f, 1.f), g_zone[3] = std::clamp(y1 + my, 0.f, 1.f);
}
inline long (*g_image)();  // le numéro de l'image du jeu en cours de rendu (display.h)

using BarriereFn = void (*)(ID3D12GraphicsCommandList7*, UINT32, const D3D12_BARRIER_GROUP*);
inline BarriereFn g_vraie;
inline int g_crochet;
inline std::atomic<int> g_dedans{0};
inline std::atomic<bool> g_refus{false};
inline ID3D12Resource* g_elle;                                     // reconnue ; ne sert qu'à comparer
inline ID3D12Resource* g_peutEtre;
inline long g_passage, g_vueA, g_compagneA = -100;

inline void copier(ID3D12GraphicsCommandList7* l, const D3D12_TEXTURE_BARRIER& t, const D3D12_RESOURCE_DESC& d) {
    float z[4];
    { std::lock_guard<std::mutex> g(g_verrouZone); std::copy_n(g_zone, 4, z); }
    const UINT x0 = UINT(z[0] * float(d.Width)), y0 = UINT(z[1] * float(d.Height)), x1 = std::min(UINT(d.Width), UINT(z[2] * float(d.Width)) + 1), y1 = std::min(d.Height, UINT(z[3] * float(d.Height)) + 1);
    if (x1 < x0 + 8 || y1 < y0 + 8) return;
    const long n = g_image ? g_image() : 0;
    const UINT64 taille = UINT64((UINT(d.Width) * 4 + PAS - 1) & ~(PAS - 1)) * d.Height;
    std::lock_guard<std::mutex> g(g_verrou);
    Copie& c = g_copies[size_t(n) % NB];
    if (c.taille < taille) {
        if (c.r) return void(g_refus = true);  // l'image a grandi : la carte peut encore lire l'ancienne copie
        ID3D12Device* a = nullptr;
        if (FAILED(t.pResource->GetDevice(IID_PPV_ARGS(&a))) || !a) return void(g_refus = true);
        const D3D12_HEAP_PROPERTIES p{D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
        const D3D12_RESOURCE_DESC b{D3D12_RESOURCE_DIMENSION_BUFFER, 0, taille, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE};
        const bool bon = SUCCEEDED(a->CreateCommittedResource(&p, D3D12_HEAP_FLAG_NONE, &b, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&c.r)));
        a->Release();
        if (!bon) return void(g_refus = true);
        c.taille = taille;
    }
    c.x = x0, c.y = y0, c.l = x1 - x0, c.h = y1 - y0, c.pas = (c.l * 4 + PAS - 1) & ~(PAS - 1);
    // Lue par les effets, puis par nous, puis rendue comme elle était.
    D3D12_TEXTURE_BARRIER u = t;
    u.LayoutBefore = u.LayoutAfter, u.SyncBefore = t.SyncAfter, u.AccessBefore = t.AccessAfter, u.SyncAfter = D3D12_BARRIER_SYNC_COPY, u.AccessAfter = D3D12_BARRIER_ACCESS_COPY_SOURCE, u.Flags = D3D12_TEXTURE_BARRIER_FLAG_NONE;
    D3D12_BARRIER_GROUP b{D3D12_BARRIER_TYPE_TEXTURE, 1, {}};
    b.pTextureBarriers = &u, g_vraie(l, 1, &b);
    const D3D12_TEXTURE_COPY_LOCATION de{t.pResource, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION vers{c.r, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    vers.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, c.l, c.h, 1, c.pas}};
    const D3D12_BOX boite{x0, y0, 0, x1, y1, 1};
    l->CopyTextureRegion(&vers, 0, 0, 0, &de, &boite);
    std::swap(u.SyncBefore, u.SyncAfter), std::swap(u.AccessBefore, u.AccessAfter), g_vraie(l, 1, &b);
    c.n = n, g_vuA = GetTickCount64(), g_faites++;
}
inline void regarder(ID3D12GraphicsCommandList7* l, UINT32 n, const D3D12_BARRIER_GROUP* b) {
    __try {
        static std::atomic<long> passage{0};
        const long ici = ++passage;
        for (UINT i = 0; i < n; i++) {
            if (b[i].Type != D3D12_BARRIER_TYPE_TEXTURE) continue;
            for (UINT j = 0; j < b[i].NumBarriers; j++) {
                const auto& t = b[i].pTextureBarriers[j];
                if (t.LayoutBefore != D3D12_BARRIER_LAYOUT_RENDER_TARGET || t.LayoutAfter != D3D12_BARRIER_LAYOUT_GENERIC_READ || !t.pResource || t.AccessAfter == D3D12_BARRIER_ACCESS_NO_ACCESS) continue;
                const D3D12_RESOURCE_DESC d = t.pResource->GetDesc();
                if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || int(d.Width) != g_large || int(d.Height) != g_haut || d.SampleDesc.Count != 1) continue;
                if (d.Format == DXGI_FORMAT_R8G8_UNORM) { g_compagneA = ici; if (ici - g_vueA < 8) g_elle = g_peutEtre; continue; }
                if (d.Format != DXGI_FORMAT_R8G8B8A8_UNORM || l->GetType() != D3D12_COMMAND_LIST_TYPE_DIRECT) continue;
                g_peutEtre = t.pResource, g_vueA = ici;
                if (ici - g_compagneA < 8) g_elle = t.pResource;
                if (t.pResource == g_elle) copier(l, t, d);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_refus = true;
    }
}
inline void barriere(ID3D12GraphicsCommandList7* l, UINT32 n, const D3D12_BARRIER_GROUP* b) {
    g_dedans++;
    g_vraie(l, n, b);
    if (g_veut && !g_refus && b) regarder(l, n, b);
    g_dedans--;
}
/// La recopie de l'image N, ou nul. Verrou tenu.
inline const Copie* de(long n) {
    const Copie& c = g_copies[size_t(n) % NB];
    return n >= 0 && c.r && c.n == n ? &c : nullptr;
}
inline bool sert() { return !g_refus && GetTickCount64() - g_vuA < 300; }
/// Le jeu donne la forme, ou va la donner : le contour calculé (silhouette.h) se tait. Les deux tour à tour clignotaient, dès qu'une image du
/// jeu manquait à l'appel.
inline bool seul() { return g_veut && g_crochet > 0 && !g_refus && (sert() || GetTickCount64() - g_veutA < 1200); }
/// L : une liste du jeu, d'où l'on tire l'adresse de la fonction.
inline bool accrocher(HMODULE m, ID3D12GraphicsCommandList* l) {
    if (g_crochet) return g_crochet > 0;
    g_crochet = -1;
    ID3D12GraphicsCommandList7* s = nullptr;
    if (!vh::hookInstall || FAILED(l->QueryInterface(IID_PPV_ARGS(&s))) || !s) return false;
    constexpr int BARRIERE = 80;  // sa place dans ID3D12GraphicsCommandList7
    g_crochet = vh::hookInstall(m, (*reinterpret_cast<void***>(s))[BARRIERE], reinterpret_cast<void*>(&barriere), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    s->Release();
    if (g_crochet <= 0) g_crochet = -1;
    return g_crochet > 0;
}
/// Vrai quand plus personne n'est dans notre code.
inline bool decrocher() {
    g_veut = false;
    if (g_crochet > 0) {
        vh::hookRemove(g_crochet), g_crochet = 0;
        for (int i = 0; i < 100 && g_dedans; i++) Sleep(2);
    }
    return !g_dedans;
}
inline void liberer() {
    std::lock_guard<std::mutex> g(g_verrou);
    for (auto& c : g_copies) { if (c.r) c.r->Release(); c = {}; }
}
}  // namespace masque
