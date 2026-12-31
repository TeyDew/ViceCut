// Le tracé de overlay.h hors du jeu : une image Direct3D 12 à nous, le contrôleur d'erreurs allumé, et une photo à regarder.
//   test_overlay.exe <photo.bmp>      code 0 : aucune erreur, et l'image a bien changé
#include <windows.h>
#include "../core/overlay.h"
#include <d3d12sdklayers.h>
#include <dxgi1_4.h>
#include <cstdio>
#include <functional>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#define V(x) do { if (HRESULT h_ = (x); FAILED(h_)) { printf("RATE ligne %d : %08lx\n", __LINE__, h_); return 1; } } while (0)
int main(int, char** arg) {
    constexpr int L = 1600, H = 900;
    ID3D12Debug* dbg = nullptr;
    const bool controle = SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg)));
    if (controle) dbg->EnableDebugLayer();
    printf("controleur d'erreurs : %d\n", controle);
    ID3D12Device* c; V(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&c)));
    ID3D12InfoQueue* q = nullptr; if (controle) c->QueryInterface(IID_PPV_ARGS(&q));
    ID3D12CommandQueue* f; D3D12_COMMAND_QUEUE_DESC fd{}; V(c->CreateCommandQueue(&fd, IID_PPV_ARGS(&f)));
    ID3D12CommandAllocator* a; V(c->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a)));
    ID3D12GraphicsCommandList* l; V(c->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, a, nullptr, IID_PPV_ARGS(&l)));
    ID3D12DescriptorHeap* t; D3D12_DESCRIPTOR_HEAP_DESC td{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, {}, 0}; V(c->CreateDescriptorHeap(&td, IID_PPV_ARGS(&t)));
    D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT, {}, {}, 0, 0}, hr{D3D12_HEAP_TYPE_READBACK, {}, {}, 0, 0};
    D3D12_RESOURCE_DESC rd{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, L, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, {}, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET};
    D3D12_CLEAR_VALUE cv{DXGI_FORMAT_R8G8B8A8_UNORM, {0.2f, 0.22f, 0.25f, 1}};
    ID3D12Resource *im, *lu; V(c->CreateCommittedResource(&hp, {}, &rd, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv, IID_PPV_ARGS(&im)));
    const UINT pas = (L * 4 + 255) & ~255u;
    D3D12_RESOURCE_DESC bd{D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(pas) * H, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, {}};
    V(c->CreateCommittedResource(&hr, {}, &bd, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&lu)));
    const auto rtv = t->GetCPUDescriptorHandleForHeapStart(); c->CreateRenderTargetView(im, nullptr, rtv);
    ID3D12Fence* b; V(c->CreateFence(0, {}, IID_PPV_ARGS(&b)));
    trace::g_large = L, trace::g_haut = H, trace::g_abonne = 1;
    trace::Presente i{sizeof i, nullptr, f, c, l, im, rtv.ptr, L, H, DXGI_FORMAT_R8G8B8A8_UNORM};
    const D3D12_VIEWPORT vp{0, 0, L, H, 0, 1}; const D3D12_RECT sc{0, 0, L, H};
    size_t nb = 0; int mal = 0; etiquette::Reserve noms;
    // Une forme exacte, comme celle que mask.h recopie du jeu : un disque, qui touche les bords de sa boîte.
    ID3D12Resource *forme, *monter; const UINT fl = 300, fh = 200, fp = 1280;
    { D3D12_HEAP_PROPERTIES hu{D3D12_HEAP_TYPE_UPLOAD, {}, {}, 0, 0}; D3D12_RESOURCE_DESC fb = bd; fb.Width = UINT64(fp) * fh;
      V(c->CreateCommittedResource(&hp, {}, &fb, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&forme))); V(c->CreateCommittedResource(&hu, {}, &fb, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&monter)));
      uint8_t* z; V(monter->Map(0, nullptr, reinterpret_cast<void**>(&z))); for (UINT y = 0; y < fh; y++) for (UINT x = 0; x < fl; x++) z[y * fp + x * 4] = (x - 150.f) * (x - 150.f) / 2.25f + (y - 100.f) * (y - 100.f) < 10000 ? 255 : 0;
      l->CopyResource(forme, monter); }
    affichage::g_n = 0;  // le numéro de l'image du jeu qui donne le dernier dessin
    affichage::g_decalage = 1;
    for (int n = 0; n < 12; n++) {
        masque::g_copies[size_t(n) % masque::NB] = {forme, UINT64(fp) * fh, n, 900, 500, fl, fh, fp};
        affichage::g_n = n, affichage::g_t[n % affichage::NT] = {n, GetTickCount64(), 0, n}, affichage::g_ancre = {n, n, 1, 0}, affichage::g_j = n - 1;
        trace::Dessin d;
        d.debut({0.1f * float(n), -6, 1.8f, 0}, {-0.12f, 0, 0, 0}, 50), d.groupe(1, trace::V3{0, 0, 1});
        const Vec but{-0.9f, -2.2f, 0.6f, 0};
        trace::lampe(d, 'p', {0.9f, 0.2f, 1.7f, 0}, {-0.35f, 0, 2.55f, 0}, 0xFFFFFF, 20, 60, 0.1f, 6, true, true, &but);
        trace::lampe(d, 'b', {-3.2f, 1, 1.6f, 0}, {-0.1f, 0, -2.6f, 0}, 0xFFD9A0, 30, 60, 0.75f, 2, true, true, nullptr);
        trace::lampe(d, 'a', {2.6f, 0.5f, 1.4f, 0}, {}, 0xFFE2B0, 0, 0, 0, 3, false, true, nullptr);
        trace::lampe(d, 'r', {-0.6f, 0.4f, 2.7f, 0}, {0, 0, 1.2f, 0}, 0xFFFFFF, 20, 60, 1, 5, false, true, nullptr);
        trace::camera(d, {3.4f, 0.8f, 0.8f, 0}, {0, 0, 1.9f, 0}, 40, 16 / 9.f, 0xFF5FA8, true);
        trace::camera(d, {0.6f, 1.5f, 0.2f, 0}, {0.1f, 0, -2.2f, 0}, 40, 16 / 9.f, 0xFFFFFF, false);
        trace::lampe(d, 'p', {0, -7, 1.8f, 0}, {}, 0xFFFFFF, 20, 60, 1, 30, true, true, nullptr);  // derrière nous
        d.nom({0.9f, 0.2f, 1.7f}, 0, -60, noms.prendre("Lumière 1", "", {0xFF5FA8, 0x1C0A12, 1, false}, 1.4f), 1);
        d.nom({0.6f, 1.5f, 0.2f}, 0, -60, noms.prendre("Caméra 1", "28°", {0x0D0D0D, 0xFFFFFF, 0.88f, false}, 1.4f), 2);
        d.nom({0.62f, 1.5f, 0.2f}, 0, -60, noms.prendre("Caméra du clip", "", {0x0D0D0D, 0xFFFFFF, 0.88f, false}, 1.4f), 3);  // au même endroit : il doit se pousser
        for (size_t x = 0; x < d.cibles.size(); x++) for (size_t y = 0; y < x; y++) { const auto &u = d.cibles[x], &v = d.cibles[y]; mal += u.x < v.x + v.l && v.x < u.x + u.l && u.y < v.y + v.h && v.y < u.y + u.h; }
        d.marque = true, d.contour = 99, d.centre = {0.3f, 0, 0.4f};
        nb = d.f.size();
        trace::donner(d);
        l->OMSetRenderTargets(1, &rtv, FALSE, nullptr), l->RSSetViewports(1, &vp), l->RSSetScissorRects(1, &sc);
        l->ClearRenderTargetView(rtv, cv.Color, 0, nullptr);
        trace::rendre(&i, nullptr);
        if (n == 11) {
            D3D12_RESOURCE_BARRIER rb{D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, {}, {{im, 0, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE}}}; l->ResourceBarrier(1, &rb);
            D3D12_TEXTURE_COPY_LOCATION de{im, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, ve{lu, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
            ve.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, L, H, 1, pas}}; l->CopyTextureRegion(&ve, 0, 0, 0, &de, nullptr);
        }
        V(l->Close()); ID3D12CommandList* ls[]{l}; f->ExecuteCommandLists(1, ls); f->Signal(b, n + 1); while (b->GetCompletedValue() < UINT64(n + 1)) Sleep(1);
        if (HRESULT mort = c->GetDeviceRemovedReason(); FAILED(mort)) { printf("RATE : carte perdue %08lx au tour %d\n", mort, n); return 1; }
        V(a->Reset()); V(l->Reset(a, nullptr));
    }
    uint8_t* o; V(lu->Map(0, nullptr, reinterpret_cast<void**>(&o)));
    FILE* s = nullptr; fopen_s(&s, arg[1], "wb"); size_t change = 0;
    BITMAPFILEHEADER h1{0x4D42, 54 + L * H * 3, 0, 0, 54}; BITMAPINFOHEADER h2{40, L, -H, 1, 24, 0, 0, 0, 0, 0, 0};
    fwrite(&h1, 14, 1, s), fwrite(&h2, 40, 1, s);
    for (int y = 0; y < H; y++) for (int x = 0; x < L; x++) { const uint8_t* p = o + y * pas + x * 4; change += abs(p[0] - 51) > 6; const uint8_t z[3]{p[2], p[1], p[0]}; fwrite(z, 3, 1, s); }
    fclose(s);
    const UINT64 err = q ? q->GetNumStoredMessages() : 0;
    for (UINT64 k = 0; k < err && k < 8; k++) { SIZE_T z = 0; q->GetMessage(k, nullptr, &z); std::vector<char> m(z); auto* p = reinterpret_cast<D3D12_MESSAGE*>(m.data()); q->GetMessage(k, p, &z); printf("  %s\n", p->pDescription); }
    // Entre deux images du jeu : à la moitié du chemin de l'œil, le même point du monde est à mi-chemin à l'écran.
    {
        trace::Dessin x, y; trace::Projete o; float p[3]{};
        x.debut({0, -6, 1.8f, 0}, {}, 50), x.groupe(1, trace::V3{0, 0, 1}), x.point({0, 0, 1}, ~0u, 2);
        y.debut({0.2f, -6, 1.8f, 0}, {}, 50), y.groupe(1, trace::V3{0, 0, 1}), y.point({0, 0, 1}, ~0u, 2);
        trace::donner(x), trace::donner(y);
        for (int k = 0; k < 3; k++) if (trace::projeter(o, double(trace::g_rang) - 1 + k * 0.5, L, H)) p[k] = o.s[0].x;
        const bool bon = p[0] > p[1] && p[1] > p[2] && std::fabs((p[0] + p[2]) / 2 - p[1]) < 1e-3f;
        printf("mi-chemin : %.4f %.4f %.4f %s\n", double(p[0]), double(p[1]), double(p[2]), bon ? "bon" : "RATE"), mal += !bon;
    }
    trace::g_abonne = 0, trace::arreter();
    printf("%zu formes, %ld images tracees, %ld formes exactes, %zu points changes, %llu remarques %s\n", nb, long(trace::g_montres), long(trace::g_exactes), change, err, trace::g_pourquoi);
    return trace::g_montres == 11 && trace::g_exactes >= 10 && change > 2000 && !err && !mal ? 0 : 1;
}
