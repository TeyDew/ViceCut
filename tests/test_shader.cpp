// La fin de l'export sur la carte graphique (core/shaders/export.hlsl, « resoudre »), sans le jeu : une image unie passe dans le vrai programme, en
// calcul logiciel, et l'on relit ce qu'aurait la vidéo. Le quadrillage photo doit être où la page le dessine (#quadrillage, ui/style.css).
//   cl /nologo /std:c++20 /EHsc /O2 tests\test_shader.cpp d3d11.lib
#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "../core/shaders/export_resolve.h"

struct Constantes { uint32_t sl, sh, pas, neuf, fl, fh; float cx, cy, parPixel, loin; uint32_t bleu; float net; float a[4], b[4], c[4]; };
int rates = 0;
void voir(const char* nom, bool oui, double x = 0) { rates += !oui, printf("%s %s : %g\n", oui ? "ok  " : "RATE", nom, x); }

std::vector<uint8_t> rendre(ID3D11Device* d, ID3D11DeviceContext* c, ID3D11ComputeShader* s, int l, int h, float viseur, float r, float v, float b, float voile = 0) {
    std::vector<float> somme(size_t(l) * h * 4);
    for (size_t i = 0; i < somme.size(); i += 4) somme[i] = r * 3, somme[i + 1] = v * 3, somme[i + 2] = b * 3, somme[i + 3] = 3;
    const UINT taille = UINT(l * h * 3 / 2);
    auto tampon = [&](const void* q, UINT n) {
        D3D11_BUFFER_DESC e{n, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS, 0};
        D3D11_SUBRESOURCE_DATA o{q};
        ID3D11Buffer* x = nullptr;
        d->CreateBuffer(&e, q ? &o : nullptr, &x);
        return x;
    };
    auto vue = [&](ID3D11Buffer* x, UINT n) {
        D3D11_UNORDERED_ACCESS_VIEW_DESC e{DXGI_FORMAT_R32_TYPELESS, D3D11_UAV_DIMENSION_BUFFER};
        e.Buffer = {0, n / 4, D3D11_BUFFER_UAV_FLAG_RAW};
        ID3D11UnorderedAccessView* u = nullptr;
        d->CreateUnorderedAccessView(x, &e, &u);
        return u;
    };
    ID3D11Buffer *a = tampon(somme.data(), UINT(somme.size() * 4)), *o = tampon(nullptr, taille);
    ID3D11UnorderedAccessView* u[2]{vue(a, UINT(somme.size() * 4)), vue(o, taille)};
    Constantes k{};
    k.fl = uint32_t(l), k.fh = uint32_t(h), k.sl = k.fl, k.sh = k.fh, k.parPixel = 1, k.net = 0.6f, k.a[3] = viseur, k.c[3] = voile;
    D3D11_BUFFER_DESC e{(sizeof k + 15) & ~15u, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    D3D11_SUBRESOURCE_DATA q{&k};
    ID3D11Buffer* cb = nullptr;
    d->CreateBuffer(&e, &q, &cb);
    c->CSSetShader(s, nullptr, 0), c->CSSetUnorderedAccessViews(0, 2, u, nullptr), c->CSSetConstantBuffers(0, 1, &cb);
    c->Dispatch((UINT(l) / 4 + 7) / 8, (UINT(h) / 2 + 7) / 8, 1);
    e = {taille, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
    ID3D11Buffer* lu = nullptr;
    d->CreateBuffer(&e, nullptr, &lu), c->CopyResource(lu, o);
    D3D11_MAPPED_SUBRESOURCE m{};
    c->Map(lu, 0, D3D11_MAP_READ, 0, &m);
    std::vector<uint8_t> i(static_cast<uint8_t*>(m.pData), static_cast<uint8_t*>(m.pData) + taille);
    c->Unmap(lu, 0);
    return i;
}

int main() {
    ID3D11Device* d = nullptr;
    ID3D11DeviceContext* c = nullptr;
    const D3D_FEATURE_LEVEL n = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &n, 1, D3D11_SDK_VERSION, &d, nullptr, &c))) return puts("RATE pas de calcul logiciel"), 1;
    ID3D11ComputeShader* s = nullptr;
    d->CreateComputeShader(g_resoudre, sizeof g_resoudre, nullptr, &s);
    const auto y = [](double x) { return 16 + 219 * x; };  // la luminance d'un gris, dans la vidéo
    for (auto [l, h] : {std::pair{1920, 1080}, {3840, 2160}, {2160, 3840}, {1440, 1080}, {3840, 1608}, {3440, 1440}, {5120, 1440}}) {
        printf("---- %d x %d\n", l, h);
        const double k = std::min(l, h) / 100.0, f = 0.75, fond = 0.2, gris = 200 / 255.0 * f + fond * (1 - f);
        const auto sans = rendre(d, c, s, l, h, 0, 0.2f, 0.2f, 0.2f), avec = rendre(d, c, s, l, h, float(f), 0.2f, 0.2f, 0.2f);
        double pire = 0, faux = 0, ailleurs = 0;
        for (size_t i = 0; i < size_t(l) * h; i++) pire = std::max(pire, std::fabs(sans[i] - y(fond)));
        voir("sans quadrillage, l'image reste ce qu'elle est", pire <= 1, pire);
        for (int j = 0; j < h; j++)
            for (int i = 0; i < l; i++) {
                // comme la page : un trait est un rectangle posé dans un coin d'une boîte
                const double x = i + 0.5, z = j + 0.5;
                auto boite = [&](double g, double t, double w, double q, double e, double b, double v) {
                    const double dx = std::min(x - g, g + w - x), dy = std::min(z - t, t + q - z);
                    return dx > 0.5 && dy > 0.5 && ((dy < e - 0.5 && dx < b - 0.5) || (dx < e - 0.5 && dy < v - 0.5)) ? 2 : dx > -0.5 && dy > -0.5 && ((dy < e + 0.5 && dx < b + 0.5) || (dx < e + 0.5 && dy < v + 0.5)) ? 1 : 0;
                };
                const int q = std::max(boite(0, 0, l, h, 0.21 * k, 5.35 * k, 5.35 * k), boite(l / 2.0 - 12 * k, h / 2.0 - 6.75 * k, 24 * k, 13.5 * k, 0.28 * k, 2.7 * k, 3 * k));
                const double lu = avec[size_t(j) * l + i];
                if (q == 2) faux = std::max(faux, std::fabs(lu - y(gris)));
                if (!q) ailleurs = std::max(ailleurs, std::fabs(lu - y(fond)));
            }
        voir("les huit équerres sont là, à leur force", faux <= 1, faux);
        voir("et rien ailleurs", ailleurs <= 1, ailleurs);
        int bas = 255, haut = 0;
        for (size_t i = size_t(l) * h; i < avec.size(); i++) bas = std::min(bas, int(avec[i])), haut = std::max(haut, int(avec[i]));
        voir("  sans teinte", bas >= 128 && haut <= 129, haut);
        const auto rouge = rendre(d, c, s, l, h, 0, 1, 0, 0);
        voir("  un rouge pur devient 63, 102, 240", std::abs(rouge[size_t(l) * h / 2] - 63) <= 1 && std::abs(rouge[size_t(l) * h] - 102) <= 1 && rouge[size_t(l) * h + 1] == 240, rouge[size_t(l) * h + 1]);
    }
    // Le fondu d'une caméra : comme un voile noir ou blanc posé par la page, quadrillage compris.
    for (const float v : {0.f, 0.3f, 1.f, -0.3f, -1.f}) {
        const auto i = rendre(d, c, s, 1920, 1080, 0.75f, 0.2f, 0.2f, 0.2f, v);
        const double voulu = y(v < 0 ? 0.2 * (1 + v) - v : 0.2 * (1 - v));
        voir("fondu : ce qu'il vaut au milieu d'un côté", std::fabs(i[1920 * 300 + 400] - voulu) <= 1, i[1920 * 300 + 400]);
        if (std::fabs(v) == 1) voir("  à fond, tout est uni", *std::min_element(i.begin(), i.begin() + 1920 * 1080) == *std::max_element(i.begin(), i.begin() + 1920 * 1080), v);
    }
    puts(rates ? "des ratés" : "tout va bien");
    return rates != 0;
}
