// La dernière image du clip, gardée à l'écran pendant qu'on le ferme : le joueur repasse par sa vraie voiture, qui est cachée, et l'on voyait quelques
// images de lui assis dans le vide, à côté d'une voiture du clip déjà redevenue neuve.
//
// Le jeu continue de tourner dessous : l'image affichée est recopiée une fois, puis remise par-dessus chacune des suivantes.
#pragma once
#include <windows.h>
#include <d3d12.h>

#include <atomic>

namespace figee {
enum : int { Rien, Prendre, Tenue };
constexpr ULONGLONG AU_PLUS = 2500;  // quoi qu'il arrive, l'écran repart
constexpr int ENCORE = 3;            // les images du jeu déjà en route quand le clip est rendu montrent encore la reprise
inline std::atomic<int> g_etat{Rien}, g_reste{-1};
inline std::atomic<ULONGLONG> g_fin{0};
inline std::atomic<long> g_remises{0};
inline ID3D12Resource* g_image;
inline ULONGLONG g_servi;
inline D3D12_RESOURCE_BARRIER passer(ID3D12Resource* r, D3D12_RESOURCE_STATES de, D3D12_RESOURCE_STATES a) {
    return {D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, D3D12_RESOURCE_BARRIER_FLAG_NONE, {{r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, de, a}}};
}
inline void lacher() {
    g_etat = Rien;
    if (g_image) g_image->Release();
    g_image = nullptr;
}
inline bool preparer(ID3D12Device* c, D3D12_RESOURCE_DESC d) {
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1) return false;
    if (g_image) {
        const D3D12_RESOURCE_DESC x = g_image->GetDesc();
        if (x.Width == d.Width && x.Height == d.Height && x.Format == d.Format && x.MipLevels == d.MipLevels && x.DepthOrArraySize == d.DepthOrArraySize) return true;
        if (GetTickCount64() - g_servi < 1000) return false;  // la carte la lit peut-être encore
        g_image->Release(), g_image = nullptr;
    }
    d.Flags = D3D12_RESOURCE_FLAG_NONE, d.Alignment = 0, d.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    const D3D12_HEAP_PROPERTIES t{D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    return SUCCEEDED(c->CreateCommittedResource(&t, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_COPY_SOURCE, nullptr, IID_PPV_ARGS(&g_image)));
}
inline void copier(ID3D12GraphicsCommandList* l, ID3D12Resource* vers, D3D12_RESOURCE_STATES ev, ID3D12Resource* de, D3D12_RESOURCE_STATES ed) {
    D3D12_RESOURCE_BARRIER b[2]{passer(vers, ev, D3D12_RESOURCE_STATE_COPY_DEST), passer(de, ed, D3D12_RESOURCE_STATE_COPY_SOURCE)};
    const UINT n = ed == D3D12_RESOURCE_STATE_COPY_SOURCE ? 1 : 2;
    l->ResourceBarrier(n, b), l->CopyResource(vers, de);
    for (auto& x : b) std::swap(x.Transition.StateBefore, x.Transition.StateAfter);
    l->ResourceBarrier(n, b);
}
/// Sur le fil de l'affichage. Vrai : l'image gardée est en place, rien d'autre n'est à y tracer.
inline bool montrer(ID3D12GraphicsCommandList* l, ID3D12Resource* i, ID3D12Device* c) {
    int e = g_etat;
    if (e == Rien || !i) return false;
    if (GetTickCount64() > g_fin) return g_etat = Rien, false;
    if (e == Prendre) {
        if (!preparer(c, i->GetDesc())) return g_etat = Rien, false;
        copier(l, g_image, D3D12_RESOURCE_STATE_COPY_SOURCE, i, D3D12_RESOURCE_STATE_RENDER_TARGET);
        g_servi = GetTickCount64(), g_etat.compare_exchange_strong(e, Tenue);
        return false;
    }
    const D3D12_RESOURCE_DESC x = g_image->GetDesc(), d = i->GetDesc();
    if (x.Width != d.Width || x.Height != d.Height || x.Format != d.Format) return g_etat = Rien, false;
    copier(l, i, D3D12_RESOURCE_STATE_RENDER_TARGET, g_image, D3D12_RESOURCE_STATE_COPY_SOURCE);
    return g_servi = GetTickCount64(), g_remises++, true;
}
/// Sur le fil du jeu. ATTENDRE laisse passer une image : rien ne doit bouger tant que la dernière n'est pas prise.
template <class F> bool garder(F attendre) {
    const ULONGLONG t = GetTickCount64();
    g_remises = 0, g_reste = -1, g_fin = t + AU_PLUS, g_etat = Prendre;
    while (g_etat == Prendre && GetTickCount64() - t < 100) attendre();
    int e = Prendre;
    g_etat.compare_exchange_strong(e, Rien);
    return g_etat == Tenue;
}
/// Le clip est rendu : encore quelques images, et l'écran revient au jeu.
inline void rendre() { if (g_etat != Rien) g_reste = ENCORE; }
/// À chaque passage du script.
inline void tic() {
    if (g_reste >= 0 && g_reste-- == 0) g_etat = Rien;
}
}  // namespace figee
