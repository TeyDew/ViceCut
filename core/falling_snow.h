// La neige dans l'air, dessinée par nous dans l'image du jeu.
//
// Le jeu n'a pas de météo neigeuse, et sa machine à flocons ne porte qu'à quelques mètres : jusqu'à la 1.33 il ne neigeait que par paquets, tout près (la
// caméra le montrait bien). Ici, trois boîtes de flocons suivent la caméra. Chaque flocon a sa place dans le monde et sa chute, qui ne
// dépendent que de l'instant du film : on avance, on recule ou on exporte, il neige pareil. Rien au-delà : le voile gris de
// la 1.34 assombrissait tout le ciel, il a été retiré.
//
// Il ne neige ni à travers un mur, ni sous un toit, ni dans une voiture : la profondeur de l'image, que le jeu confie à Streamline à chaque image
// (display.h), est recopiée ; la hauteur des toits autour est sondée par le script ; et les véhicules proches sont donnés avec leur boîte.
//
// Le moteur du jeu n'enneige pas les carrosseries, et n'a aucun réglage pour cela (saleté, boue, eau : c'est tout). La 1.34 dessinait cette neige-là par-dessus
// l'image ; elle scintillait et se posait sur les sièges et les cheveux : elle a été retirée.
#pragma once
#include "display.h"
#include "overlay.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>

namespace chute {
#include "shaders/falling_snow_white.h"
#include "shaders/falling_snow_flake.h"
constexpr int NB = 12, COTE = 64, AUTOS = 8, ABRIS = 16400 + AUTOS * 64;
constexpr float CASE = 2;
struct Boite { float c[3], dx, x[3], dy, y[3], dz, z[3], rien; };  // le centre, et ses trois axes avec leur demi-côté
static_assert(sizeof(Boite) == 64);
/// Ce qu'il faut pour une image du jeu.
struct Image { long rang = -1; trace::Oeil oeil; float t = 0, force = 0; };
inline std::mutex g_verrou;
inline Image g_images[NB];
inline float g_toits[COTE * COTE];
inline Boite g_autos[AUTOS];
inline uint32_t g_combien = 0;
inline std::atomic<bool> g_oui{false};
inline std::atomic<ULONGLONG> g_vueA{0};      // la dernière fois que la profondeur a été recopiée
inline std::atomic<long> g_dessins{0}, g_ratees{0};
inline std::atomic<float> g_proche{0.15f};    // la profondeur du jeu : PROCHE / distance (mesuré de 6 à 39 m)
inline std::atomic<float> g_milieu{0};        // labo : la valeur au milieu de l'image
inline float g_lumiere = -1;

/// Le fil du jeu : l'image qu'il prépare.
inline void donner(long rang, const trace::Oeil& o, float t, float force) {
    std::lock_guard<std::mutex> g(g_verrou);
    g_images[size_t(rang) % NB] = {rang, o, t, force};
}

// ---------------------------------------------------------------- la profondeur
constexpr uint32_t PROFONDEUR = 0;
struct Copie { ID3D12Resource* r = nullptr; UINT64 taille = 0; long n = -1; UINT l = 0, h = 0, pas = 0; };
inline Copie g_copies[NB];
inline ID3D12Resource* g_un;           // labo : le pixel du milieu, relu
inline const float* g_unLu;
inline std::atomic<bool> g_refus{false};
inline bool tampon(ID3D12Device* c, D3D12_HEAP_TYPE genre, UINT64 taille, D3D12_RESOURCE_STATES e, ID3D12Resource** r) {
    const D3D12_HEAP_PROPERTIES p{genre, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    const D3D12_RESOURCE_DESC b{D3D12_RESOURCE_DIMENSION_BUFFER, 0, taille, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE};
    return SUCCEEDED(c->CreateCommittedResource(&p, D3D12_HEAP_FLAG_NONE, &b, e, nullptr, IID_PPV_ARGS(r)));
}
/// Au moment où le jeu la confie à Streamline, il la laisse lisible par tous (GENERIC_READ) : elle se recopie sans changer son état.
inline void prendre(ID3D12GraphicsCommandList* l, const affichage::Image& i, long n) {
    if (!g_oui || g_refus || i.etat != D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE) return;
    const D3D12_RESOURCE_DESC d = i.d3d->GetDesc();
    if (d.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || d.SampleDesc.Count != 1 || (d.Format != DXGI_FORMAT_R32G8X24_TYPELESS && d.Format != DXGI_FORMAT_R32_TYPELESS && d.Format != DXGI_FORMAT_D32_FLOAT && d.Format != DXGI_FORMAT_D32_FLOAT_S8X24_UINT)) return;
    std::lock_guard<std::mutex> g(g_verrou);
    Copie& c = g_copies[size_t(n) % NB];
    const UINT pas = (UINT(d.Width) * 4 + 255) & ~255u;
    const UINT64 taille = UINT64(pas) * d.Height;
    ID3D12GraphicsCommandList7* s = nullptr;
    if (c.taille < taille || !g_un) {
        ID3D12Device* a = nullptr;
        if (FAILED(i.d3d->GetDevice(IID_PPV_ARGS(&a))) || !a) return void(g_refus = true);
        // L'image a grandi (l'export calcule tous les pixels) : l'ancienne copie a douze images, la carte a fini avec elle.
        if (c.taille < taille && c.r) c.r->Release(), c = {};
        const bool bon = (c.r || tampon(a, D3D12_HEAP_TYPE_DEFAULT, taille, D3D12_RESOURCE_STATE_COMMON, &c.r)) && (g_un || (tampon(a, D3D12_HEAP_TYPE_READBACK, 256, D3D12_RESOURCE_STATE_COPY_DEST, &g_un) && SUCCEEDED(g_un->Map(0, nullptr, reinterpret_cast<void**>(const_cast<float**>(&g_unLu))))));
        a->Release();
        if (!bon) return void(g_refus = true);
        c.taille = std::max(c.taille, taille);
    }
    if (FAILED(l->QueryInterface(IID_PPV_ARGS(&s))) || !s) return void(g_refus = true);
    D3D12_TEXTURE_BARRIER u{D3D12_BARRIER_SYNC_ALL_SHADING, D3D12_BARRIER_SYNC_COPY, D3D12_BARRIER_ACCESS_SHADER_RESOURCE, D3D12_BARRIER_ACCESS_COPY_SOURCE, D3D12_BARRIER_LAYOUT_GENERIC_READ, D3D12_BARRIER_LAYOUT_GENERIC_READ, i.d3d, {0xFFFFFFFF, 0, 0, 0, 0, 0}, D3D12_TEXTURE_BARRIER_FLAG_NONE};
    D3D12_BARRIER_GROUP b{D3D12_BARRIER_TYPE_TEXTURE, 1, {}};
    b.pTextureBarriers = &u, s->Barrier(1, &b);
    const D3D12_TEXTURE_COPY_LOCATION de{i.d3d, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION vers{c.r, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    vers.PlacedFootprint = {0, {DXGI_FORMAT_R32_TYPELESS, UINT(d.Width), d.Height, 1, pas}};
    l->CopyTextureRegion(&vers, 0, 0, 0, &de, nullptr);
    vers.pResource = g_un, vers.PlacedFootprint = {0, {DXGI_FORMAT_R32_TYPELESS, 1, 1, 1, 256}};
    const D3D12_BOX milieu{UINT(d.Width / 2), d.Height / 2, 0, UINT(d.Width / 2) + 1, d.Height / 2 + 1, 1};
    l->CopyTextureRegion(&vers, 0, 0, 0, &de, &milieu);
    D3D12_BUFFER_BARRIER v{D3D12_BARRIER_SYNC_COPY, D3D12_BARRIER_SYNC_ALL_SHADING, D3D12_BARRIER_ACCESS_COPY_DEST, D3D12_BARRIER_ACCESS_SHADER_RESOURCE, c.r, 0, UINT64_MAX};
    D3D12_BARRIER_GROUP w[2]{b, {D3D12_BARRIER_TYPE_BUFFER, 1, {}}};
    std::swap(u.SyncBefore, u.SyncAfter), std::swap(u.AccessBefore, u.AccessAfter), w[1].pBufferBarriers = &v, s->Barrier(2, w);
    s->Release();
    c.n = n, c.l = UINT(d.Width), c.h = d.Height, c.pas = pas, g_vueA = GetTickCount64();
}
inline bool pret() { return !g_refus && trace::pret() && GetTickCount64() - g_vueA < 1000; }
/// Combien il doit neiger. Vrai si elle ne peut pas se dessiner ici : la machine à flocons du jeu la remplace.
inline bool vouloir(float force) {
    static ULONGLONG depuis;
    const ULONGLONG ici = GetTickCount64();
    if (!g_oui.exchange(force > 0)) depuis = ici;
    return force > 0 && !pret() && (g_refus || ici - depuis > 4000);
}

// ---------------------------------------------------------------- le rendu
struct Reglages {
    float o[3], t, d[3], kx, a[3], ky, h[3], haut, o2[3], large, d2[3], force, a2[3], cote, h2[3], rayon, teinte[3], proche, vent[2];
    uint32_t graine, pas, taille[2];
    float dense, recul, o3[3], kx3, d3[3], ky3, a3[3], rang;
};
static_assert(sizeof(Reglages) == 224);  // 56 nombres et trois tampons : 62 des 64 places qu'une signature peut avoir
constexpr UINT TOURS = 24;
inline ID3D12Device* g_carte;
inline ID3D12RootSignature* g_racine;
inline ID3D12PipelineState *g_flocons;
inline ID3D12Resource *g_abris;
inline uint8_t *g_octets;
inline ID3D12Resource *g_vue, *g_vieilles[4];  // l'image du jeu, où se lit la lumière ; et les trop petites, dont la carte se sert peut-être encore
inline UINT64 g_vueTaille;
inline uint32_t g_format;
inline UINT g_tour;
inline bool g_rate;
inline bool preparer(ID3D12Device* c, uint32_t format) {
    if (c == g_carte && format == g_format) return !g_rate;
    g_rate = true;
    if (g_carte) return false;
    g_carte = c, g_format = format;
    const auto ecrire = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature"));
    if (!ecrire) return false;
    D3D12_ROOT_PARAMETER p[4]{};
    for (UINT k : {0u, 1u, 3u}) p[k].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV, p[k].Descriptor = {k == 3 ? 2 : k, 0};
    p[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS, p[2].Constants = {0, 0, sizeof(Reglages) / 4};
    const D3D12_ROOT_SIGNATURE_DESC r{4, p, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE};
    ID3DBlob* o = nullptr;
    if (FAILED(ecrire(&r, D3D_ROOT_SIGNATURE_VERSION_1, &o, nullptr)) || !o) return false;
    const HRESULT hr = c->CreateRootSignature(0, o->GetBufferPointer(), o->GetBufferSize(), IID_PPV_ARGS(&g_racine));
    o->Release();
    if (FAILED(hr)) return false;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC e{};
    e.pRootSignature = g_racine;
    auto& m = e.BlendState.RenderTarget[0];
    m.BlendEnable = TRUE, m.SrcBlend = D3D12_BLEND_SRC_ALPHA, m.DestBlend = D3D12_BLEND_INV_SRC_ALPHA, m.BlendOp = D3D12_BLEND_OP_ADD;
    m.SrcBlendAlpha = D3D12_BLEND_ZERO, m.DestBlendAlpha = D3D12_BLEND_ONE, m.BlendOpAlpha = D3D12_BLEND_OP_ADD, m.RenderTargetWriteMask = 7;
    e.SampleMask = ~0u, e.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID, e.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    e.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE, e.NumRenderTargets = 1, e.RTVFormats[0] = DXGI_FORMAT(format), e.SampleDesc.Count = 1;
    e.VS = {g_flocon, sizeof g_flocon}, e.PS = {g_blanc, sizeof g_blanc};
    if (FAILED(c->CreateGraphicsPipelineState(&e, IID_PPV_ARGS(&g_flocons)))) return false;
    const D3D12_RANGE rien{0, 0};
    void* q = nullptr;
    if (!tampon(c, D3D12_HEAP_TYPE_UPLOAD, UINT64(TOURS) * ABRIS, D3D12_RESOURCE_STATE_GENERIC_READ, &g_abris) || FAILED(g_abris->Map(0, &rien, &q)) || !q) return false;
    return g_octets = static_cast<uint8_t*>(q), g_rate = false, true;
}
/// L'image telle qu'elle est, recopiée là où les ombreurs peuvent la lire. PAS : une rangée, en octets.
inline bool regarder(ID3D12Device* c, ID3D12GraphicsCommandList* l, ID3D12Resource* i, UINT la, UINT ha, uint32_t format, UINT& pas) {
    pas = (la * 4 + 255) & ~255u;
    if (const UINT64 t = UINT64(pas) * ha; g_vueTaille < t) {
        ID3D12Resource** ou = std::find(std::begin(g_vieilles), std::end(g_vieilles), nullptr);
        if (ou == std::end(g_vieilles)) return false;
        *ou = std::exchange(g_vue, nullptr), g_vueTaille = 0;
        if (!tampon(c, D3D12_HEAP_TYPE_DEFAULT, t, D3D12_RESOURCE_STATE_COMMON, &g_vue)) return false;
        g_vueTaille = t;
    }
    const auto passer = [](ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) { D3D12_RESOURCE_BARRIER x{}; x.Transition = {r, 0, a, b}; return x; };
    D3D12_RESOURCE_BARRIER b[2]{passer(i, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE), passer(g_vue, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST)};
    l->ResourceBarrier(2, b);
    const D3D12_TEXTURE_COPY_LOCATION de{i, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION vers{g_vue, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    vers.PlacedFootprint = {0, {affichage::franc(format), la, ha, 1, pas}};
    l->CopyTextureRegion(&vers, 0, 0, 0, &de, nullptr);
    b[0] = passer(i, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);
    b[1] = passer(g_vue, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    l->ResourceBarrier(2, b);
    return true;
}
inline void lacherVue(ID3D12GraphicsCommandList* l) {
    D3D12_RESOURCE_BARRIER x{};
    x.Transition = {g_vue, 0, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON};
    l->ResourceBarrier(1, &x);
}
/// La boîte, ses flocons sous une forte neige, et leur rayon en mètres : de plus en plus gros, car on en montre un pour plusieurs.
struct Couche { float cote; uint32_t combien; float rayon; };
constexpr Couche COUCHES[]{{9, 14000, 0.0065f}, {30, 72000, 0.0135f}, {110, 110000, 0.034f}};
/// Sur le fil de l'affichage, avant ce que overlay.h dessine et avant que l'export prenne l'image. RANG : celui du dessin que montre cette image ; IMAGE :
/// de combien le numéro de l'image du jeu le dépasse.
inline void rendre(const trace::Presente* i, double rang, long image) {
    if (!g_oui) return;
    auto* l = static_cast<ID3D12GraphicsCommandList*>(i->liste);
    Reglages k{};
    trace::Oeil o, avant, la;
    const Copie* p = nullptr;
    float force = 0;
    const float lue = affichage::clarte();  // avant le verrou : display.h tient le sien quand il appelle `prendre`
    std::lock_guard<std::mutex> g(g_verrou);
    {
        const long b = long(std::ceil(rang - 1e-4));
        const auto un = [](long r) -> const Image* { return r > 0 && g_images[size_t(r) % NB].rang == r ? &g_images[size_t(r) % NB] : nullptr; };
        const Image *B = un(b), *A = un(b - 1);
        for (long r = b - 2; film::g_ouvert && B && !A && r > b - 12; r--) A = un(r);  // le script a manqué des images du jeu
        if (!B && !(B = A)) return;
        float u = A && A != B ? float(rang - double(b - 1)) : 1.f;
        const bool suite = A && A != B && trace::memePlan(A->oeil, B->oeil) && std::fabs(B->t - A->t) < 0.25f;
        if (!suite && u < 0.5f) B = A;
        o = suite ? trace::entre(A->oeil, B->oeil, u) : B->oeil, k.t = suite ? A->t + (B->t - A->t) * u : B->t;
        avant = o, force = B->force;
        // Ce qui file s'étire comme sous un obturateur à demi ouvert. L'export qui mélange plusieurs instants par image pour son flou de mouvement en
        // montrerait un pointillé : chacun s'étire jusqu'au précédent, sans compter le temps où l'obturateur est fermé.
        const float dt = suite ? B->t - A->t : 0;
        float part = 0.5f;
        if (film::g_ouvert && film::g_r.sous && std::fabs(dt) > 1e-7f) {
            float petit = std::fabs(dt);
            for (long r = b - 1; r > b - 12; r--) if (const Image *Y = un(r), *X = un(r - 1); X && Y) if (const float e = std::fabs(Y->t - X->t); e > 1e-7f) petit = std::min(petit, e);
            part = std::min(1.f, petit * 1.05f / std::fabs(dt));
        }
        if (suite) avant = trace::entre(A->oeil, B->oeil, u - part), k.recul = part * dt;
        const long n = std::lround(rang) + image;
        for (const Copie& c : g_copies) if (c.r && c.n >= 0 && std::labs(c.n - n) <= 3 && (!p || std::labs(c.n - n) < std::labs(p->n - n))) p = &c;
        // Où était la caméra dans l'image dont on a la profondeur : le jeu n'en donne pas pour les images inventées.
        const Image* D = p ? un(p->n - image) : nullptr;
        la = (D ? D : B)->oeil;
    }
    if (force <= 0 || !p || !preparer(static_cast<ID3D12Device*>(i->carte), i->format)) return void(g_ratees += force > 0);
    g_tour = (g_tour + 1) % TOURS;
    uint8_t* q = g_octets + size_t(g_tour) * ABRIS;
    memcpy(q, g_toits, sizeof g_toits), memcpy(q + 16384, &g_combien, 4), memcpy(q + 16400, g_autos, sizeof g_autos);
    if (g_unLu) g_milieu = *g_unLu;
    // Un flocon n'a pas de couleur à lui : il a celle de la lumière qu'il reçoit.
    if (const float c = lue; c >= 0) g_lumiere = g_lumiere < 0 || std::fabs(c - g_lumiere) > 0.3f ? c : g_lumiere + (c - g_lumiere) * 0.04f;
    const float clair = std::clamp(0.07f + 1.5f * std::max(g_lumiere, 0.f), 0.08f, 0.94f);
    const float ky = 1 / std::tan(o.champ / 2 / 57.29578f), kx = ky * float(i->h) / float(i->l);
    memcpy(k.o, &o.o, 12), memcpy(k.d, &o.d, 12), memcpy(k.a, &o.a, 12), memcpy(k.h, &o.h, 12), memcpy(k.o2, &avant.o, 12), memcpy(k.d2, &avant.d, 12), memcpy(k.a2, &avant.a, 12), memcpy(k.h2, &avant.h, 12);
    k.kx = kx, k.ky = ky, k.haut = float(i->h), k.large = float(i->l), k.force = force, k.proche = g_proche;
    k.vent[0] = 0.6f + 2.1f * force * force, k.vent[1] = 0.3f + 0.9f * force * force, k.pas = p->pas, k.taille[0] = p->l, k.taille[1] = p->h;
    memcpy(k.o3, &la.o, 12), memcpy(k.d3, &la.d, 12), memcpy(k.a3, &la.a, 12), k.ky3 = 1 / std::tan(la.champ / 2 / 57.29578f), k.kx3 = k.ky3 * float(i->h) / float(i->l);
    UINT pas = 0;
    const bool vue = regarder(g_carte, l, static_cast<ID3D12Resource*>(i->image), UINT(i->l), UINT(i->h), i->format, pas);
    const D3D12_GPU_VIRTUAL_ADDRESS ici = g_abris->GetGPUVirtualAddress() + UINT64(g_tour) * ABRIS;
    l->SetGraphicsRootSignature(g_racine), l->SetGraphicsRootShaderResourceView(0, p->r->GetGPUVirtualAddress()), l->SetGraphicsRootShaderResourceView(1, ici);
    l->SetGraphicsRootShaderResourceView(3, vue ? g_vue->GetGPUVirtualAddress() : ici);
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    // Les flocons, les plus lointains d'abord.
    k.rang = vue ? float(pas) : 0, k.graine = affichage::franc(i->format) == DXGI_FORMAT_R10G10B10A2_UNORM ? 2 : 0;
    k.teinte[0] = clair * 0.97f, k.teinte[1] = clair * 0.985f, k.teinte[2] = clair;
    k.dense = float(k.graine);
    l->SetPipelineState(g_flocons);
    for (int c = 2; c >= 0; c--) {
        k.cote = COUCHES[c].cote, k.rayon = COUCHES[c].rayon, k.graine = uint32_t(c) * 7919 + 17;
        l->SetGraphicsRoot32BitConstants(2, sizeof k / 4, &k, 0), l->DrawInstanced(3, UINT(float(COUCHES[c].combien) * (0.06f + 0.94f * force * std::sqrt(force))), 0, 0);
    }
    if (vue) lacherVue(l);
    g_dessins++;
}
/// Après l'arrêt de overlay.h : la carte a fini.
inline void lacher() {
    std::lock_guard<std::mutex> g(g_verrou);
    for (Copie& c : g_copies) { if (c.r) c.r->Release(); c = {}; }
    for (IUnknown* u : {static_cast<IUnknown*>(g_un), static_cast<IUnknown*>(g_vue), static_cast<IUnknown*>(g_vieilles[0]), static_cast<IUnknown*>(g_vieilles[1]), static_cast<IUnknown*>(g_vieilles[2]), static_cast<IUnknown*>(g_vieilles[3]), static_cast<IUnknown*>(g_abris), static_cast<IUnknown*>(g_flocons), static_cast<IUnknown*>(g_racine)}) if (u) u->Release();
    std::fill(std::begin(g_vieilles), std::end(g_vieilles), nullptr), g_vueTaille = 0;
    g_un = g_abris = g_vue = nullptr, g_flocons = nullptr, g_racine = nullptr, g_carte = nullptr, g_octets = nullptr, g_unLu = nullptr;
}
inline void accrocher() {
    affichage::g_profondeur = [](void* l, const affichage::Image& i, long n) { prendre(static_cast<ID3D12GraphicsCommandList*>(l), i, n); };
    trace::g_avant = rendre;
}
}  // namespace chute
