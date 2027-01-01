// La dernière image du clip gardée à l'écran (frozen_image.h), sur une vraie carte : chaque image a sa couleur, et l'on relit ce qui part à l'écran.
#include <windows.h>
#include "../core/overlay.h"
#include <d3d12sdklayers.h>
#include <cstdio>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
static void V(HRESULT h, int ligne = __builtin_LINE()) { if (FAILED(h)) printf("ECHEC ligne %d : %08lx\n", ligne, h), exit(1); }
static ID3D12Device* c;
static ID3D12CommandQueue* f;
static ID3D12CommandAllocator* a;
static ID3D12GraphicsCommandList* l;
static ID3D12DescriptorHeap* t;
static ID3D12Fence* b;
static UINT64 tour;
struct Ecran { ID3D12Resource *im, *lu; int l, h; UINT pas; };
static Ecran ecran(int L, int H) {
    Ecran e{nullptr, nullptr, L, H, (UINT(L) * 4 + 255) & ~255u};
    const D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT, {}, {}, 0, 0}, hr{D3D12_HEAP_TYPE_READBACK, {}, {}, 0, 0};
    const D3D12_RESOURCE_DESC rd{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, UINT64(L), UINT(H), 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, {}, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET};
    const D3D12_RESOURCE_DESC bd{D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(e.pas) * UINT(H), 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, {}};
    const D3D12_CLEAR_VALUE cv{DXGI_FORMAT_R8G8B8A8_UNORM, {0, 0, 0, 1}};
    V(c->CreateCommittedResource(&hp, {}, &rd, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv, IID_PPV_ARGS(&e.im)));
    V(c->CreateCommittedResource(&hr, {}, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&e.lu)));
    return e;
}
/// Une image de cette teinte part à l'écran ; rend celle que l'on y voit, -1 si elle n'est pas la même partout.
static int montrer(const Ecran& e, int teinte) {
    const auto rtv = t->GetCPUDescriptorHandleForHeapStart();
    c->CreateRenderTargetView(e.im, nullptr, rtv);
    const float k[4]{float(teinte) / 255, 0, 0, 1};
    l->OMSetRenderTargets(1, &rtv, FALSE, nullptr), l->ClearRenderTargetView(rtv, k, 0, nullptr);
    trace::Presente i{sizeof i, nullptr, f, c, l, e.im, rtv.ptr, e.l, e.h, DXGI_FORMAT_R8G8B8A8_UNORM};
    trace::rendre(&i, nullptr);
    D3D12_RESOURCE_BARRIER rb{D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, {}, {{e.im, 0, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE}}};
    l->ResourceBarrier(1, &rb);
    D3D12_TEXTURE_COPY_LOCATION de{e.im, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, ve{e.lu, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    ve.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, UINT(e.l), UINT(e.h), 1, e.pas}};
    l->CopyTextureRegion(&ve, 0, 0, 0, &de, nullptr);
    std::swap(rb.Transition.StateBefore, rb.Transition.StateAfter), l->ResourceBarrier(1, &rb);
    V(l->Close());
    ID3D12CommandList* ls[]{l};
    f->ExecuteCommandLists(1, ls), f->Signal(b, ++tour);
    while (b->GetCompletedValue() < tour) Sleep(1);
    V(c->GetDeviceRemovedReason()), V(a->Reset()), V(l->Reset(a, nullptr));
    const uint8_t* o;
    V(e.lu->Map(0, nullptr, reinterpret_cast<void**>(const_cast<uint8_t**>(&o))));
    const int vu = o[0];
    bool meme = true;
    for (int y = 0; y < e.h; y += 7) for (int x = 0; x < e.l; x += 7) meme &= o[size_t(y) * e.pas + size_t(x) * 4] == vu;
    e.lu->Unmap(0, nullptr);
    return meme ? vu : -1;
}
static int mal;
static void voir(const char* quoi, int vu, int voulu) { printf("%s %s : %d, voulu %d\n", vu == voulu ? "bon  " : "ECHEC", quoi, vu, voulu), mal += vu != voulu; }
int main() {
    ID3D12Debug* dbg = nullptr;
    const bool controle = SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg)));
    if (controle) dbg->EnableDebugLayer();
    V(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&c)));
    ID3D12InfoQueue* q = nullptr;
    if (controle) c->QueryInterface(IID_PPV_ARGS(&q));
    const D3D12_COMMAND_QUEUE_DESC fd{};
    const D3D12_DESCRIPTOR_HEAP_DESC td{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, {}, 0};
    V(c->CreateCommandQueue(&fd, IID_PPV_ARGS(&f))), V(c->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a)));
    V(c->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, a, nullptr, IID_PPV_ARGS(&l))), V(c->CreateDescriptorHeap(&td, IID_PPV_ARGS(&t))), V(c->CreateFence(0, {}, IID_PPV_ARGS(&b)));
    trace::g_abonne = 1;
    const Ecran e = ecran(640, 360), g = ecran(800, 450);

    voir("sans rien demander", montrer(e, 10), 10);
    int passages = 0;
    voir("image prise", figee::garder([&] { passages++, voir("celle que l'on prend se voit", montrer(e, 20), 20); }), 1);
    voir("images attendues pour la prendre", passages, 1);
    for (int k = 0; k < 4; k++) voir("reprise cachée", montrer(e, 100 + k), 20);
    figee::rendre();
    for (int k = 0; k < figee::ENCORE; k++) figee::tic(), voir("images encore en route", montrer(e, 110 + k), 20);
    figee::tic(), voir("retour au jeu", montrer(e, 120), 120);
    for (int k = 0; k < 5; k++) figee::tic();
    voir("et il y reste", montrer(e, 121), 121);

    voir("une seconde fois", figee::garder([&] { montrer(e, 30); }), 1);
    voir("avec la nouvelle image", montrer(e, 130), 30);
    figee::rendre(), voir("redemandée avant la fin", figee::garder([&] { montrer(e, 40); }), 1);
    for (int k = 0; k < 6; k++) figee::tic();
    voir("l'ancien compte est oublié", montrer(e, 131), 40);
    voir("la fenêtre change de taille", montrer(g, 132), 132);
    voir("et l'écran ne se fige plus", montrer(e, 133), 133);
    voir("trop tôt pour changer de taille", figee::garder([&] { montrer(g, 50); }), 0);
    Sleep(1100);
    voir("plus tard, oui", figee::garder([&] { montrer(g, 51); }), 1), voir("à la bonne taille", montrer(g, 134), 51);

    figee::g_fin = GetTickCount64() - 1;
    voir("jamais plus longtemps que prévu", montrer(g, 135), 135);
    const ULONGLONG de = GetTickCount64();
    voir("personne n'affiche", figee::garder([] { Sleep(5); }), 0);
    voir("on n'attend pas", GetTickCount64() - de < 200, 1), voir("et rien n'est pris après coup", montrer(g, 136), 136);

    film::g_ouvert = true;
    voir("pendant un export", figee::garder([&] { montrer(g, 60); }), 1), voir("l'écran est gardé aussi", montrer(g, 137), 60);
    film::g_ouvert = false;
    trace::g_abonne = 0, trace::arreter();
    voir("tout est rendu", figee::g_image == nullptr && figee::g_etat == figee::Rien, 1);
    int err = 0;
    for (UINT64 k = 0; q && k < q->GetNumStoredMessages(); k++) {
        SIZE_T z = 0;
        q->GetMessage(k, nullptr, &z);
        std::vector<char> m(z);
        auto* p = reinterpret_cast<D3D12_MESSAGE*>(m.data());
        q->GetMessage(k, p, &z);
        if (p->ID == D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE) continue;  // une teinte par image, c'est voulu
        err++, printf("  %s\n", p->pDescription);
    }
    printf("controleur %d, %d remarques, %d ECHEC\n", controle, err, mal);
    return mal || err ? 1 : 0;
}
