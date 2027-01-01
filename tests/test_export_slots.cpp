// Les images de l'export sur la carte graphique (export_frames.h, `ramasser` et `porter`), sans le jeu : une carte simulée, des images unies dont on connaît la
// lumière, et un affichage qui se trompe comme le vrai (une image montrée deux fois, un rang qui recule, des images sautées). La vidéo doit avoir toutes
// ses images, chacune la moyenne des bons instants, et l'export ne doit jamais s'arrêter :, six images vues deux fois l'arrêtaient.
// Avec AVANT, le rang estimé est pris tel quel, sans être corrigé.
//   cl /nologo /std:c++20 /utf-8 /EHsc /O2 /DNOMINMAX tests\test_export_slots.cpp d3d12.lib dxgi.lib user32.lib gdi32.lib
#include "../core/export_frames.h"
#include "../core/overlay.h"

#include <cstdio>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <functional>
#include <set>
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "user32.lib")

static int g_rates;
static void voir(const char* nom, bool oui, double a = 0, double b = 0) { g_rates += !oui, printf("%s %s : %g, %g\n", oui ? "ok  " : "RATE", nom, a, b); }
constexpr int L = 64, H = 64;
static ID3D12Device* carte;
static ID3D12CommandQueue* file;
static ID3D12CommandAllocator* alloc;
static ID3D12GraphicsCommandList* liste;
static ID3D12Resource* image;
static ID3D12DescriptorHeap* tas;
static ID3D12Fence* barriere;
static uint64_t valeur;
static float lumiere(long rang) { return float(20 + rang * 37 % 200) / 255; }

/// N images du film, SOUS images du jeu chacune, GARDEES à la fin de chacune (sans flou) ou EXPO instants (avec). ORDRE : les rangs affichés.
static void essai(const char* nom, int n, int sous, int gardees, int expo, bool flou, int lent, const std::vector<long>& ordre, int perdues = 0, bool tard = false, bool traine = false) {
    printf("-- %s\n", nom);
    film::g_r = {}, film::g_r.l = L, film::g_r.h = H, film::g_r.sous = flou ? sous : 0, film::g_r.expo = flou ? expo : 1;
    film::g_rate = false, film::g_erreur.clear(), film::g_stop = false, film::g_ecrites = film::g_ramassees = film::g_trous = film::g_videes = film::g_doubles = 0, film::g_rangVu = -1, film::g_tourne = true, film::g_decidees = 0;
    std::vector<int> recues;
    film::g_ecrire = [&](const uint8_t* o, size_t) { return recues.push_back(o[L * 20 + 20]), Sleep(DWORD(lent)), true; };
    film::g_apresImage = {}, film::g_ouvert = true, film::g_fil = std::thread(film::porter);
    std::vector<std::set<long>> vues(static_cast<size_t>(n + 8));
    std::set<long> deja;
    long haut = -1;
    for (long rang : ordre) {
        // ce qu'aurait décidé le fil du jeu, avec un peu d'avance
        for (long r = rang; r < rang + 3; r++) {
            film::Tic t{};
            t.rang = r, t.image = r / sous < n ? r / sous : -1;
            const int k = int(r % sous);
            t.age = sous - 1 - k, t.garde = t.image >= 0 && k >= sous - (flou ? sous : gardees), t.dernier = t.image >= 0 && k == sous - 1;
            film::g_tics[size_t(r) % film::NT] = t;
        }
        // comme `avancer` : jamais plus de PLACES images d'avance sur la vidéo
        for (int i = 0; i < 4000 && rang / sous - film::g_ecrites >= film::PLACES - 1 && !film::g_rate; i++) Sleep(1);
        if (tard && rang == long(n - 1) * sous + 1) Sleep(3300);  // la dernière est longue à faire, et le passage finit avant qu'elle soit affichée
        if (tard && rang == long(n) * sous - 1) film::g_decidees = n, film::g_tourne = false, Sleep(40);
        alloc->Reset(), liste->Reset(alloc, nullptr);
        const auto rtv = tas->GetCPUDescriptorHandleForHeapStart();
        const float v = lumiere(rang), c[4]{v, v, v, 1};
        liste->ClearRenderTargetView(rtv, c, 0, nullptr);
        film::ramasser(liste, image, file, carte, L, H, DXGI_FORMAT_R8G8B8A8_UNORM, rang);
        liste->Close();
        if (traine && rang > haut && rang % sous == sous - 1) Sleep(rang / sous % 2 ? 60 : 450);  // la carte finit tard : l'attente est abandonnée puis reprise
        ID3D12CommandList* l[]{liste};
        file->ExecuteCommandLists(1, l), file->Signal(barriere, ++valeur);
        while (barriere->GetCompletedValue() < valeur) Sleep(0);
        if (film::g_rate) break;
        if (rang <= haut) continue;
        haut = rang;
        const long im = rang / sous;
        const int k = int(rang % sous), age = sous - 1 - k;
        if (im >= n) continue;
        if (!flou) { if (k >= sous - gardees) vues[size_t(im)].insert(rang); }
        else for (int q = 0; age + q * sous < expo; q++) vues[size_t(im + q)].insert(rang);
    }
    // une image affichée de plus : le dernier travail part vers la carte
    film::ramasser(liste, image, file, carte, L, H, DXGI_FORMAT_R8G8B8A8_UNORM, haut + 1);
    film::g_decidees = n, film::g_tourne = false;
    for (int i = 0; i < 8000 && film::g_ecrites < n && !film::g_rate; i++) Sleep(1);
    if (ordre.size() == size_t(n) * size_t(sous) + 2) voir("aucune remplacée", !film::g_videes, double(film::g_videes));
    if (perdues) voir("les dernières, jamais vues, sont remplacées", film::g_videes == perdues && recues.size() > size_t(perdues) && recues.back() == recues[recues.size() - 1 - size_t(perdues)], double(film::g_videes), perdues);
    film::g_ouvert = false, film::g_stop = true, film::g_fil.join(), film::lacher();
    voir("l'export ne s'arrête pas", !film::g_rate);
    if (film::g_rate) printf("     %s\n", film::g_erreur.c_str());
    voir("toutes les images, une fois chacune", int(recues.size()) == n, double(recues.size()), n);
    double pire = 0;
    int ou = -1, comptees = 0;
    for (int i = 0; i < n && i < int(recues.size()); i++) {
        double s = 0;
        const auto& w = vues[size_t(i)];
        if (w.empty()) continue;  // rien n'en a été affiché : c'est une voisine
        for (long r : w) s += flou ? double(lumiere(r)) * lumiere(r) : lumiere(r);
        s /= double(w.size());
        if (flou) s = std::sqrt(s);
        const double e = std::fabs(16 + 219 * s - recues[size_t(i)]);
        comptees++;
        if (e > pire) pire = e, ou = i;
    }
    voir("chacune est la moyenne de ses instants", pire < 1.6, pire, ou);
    printf("     %d comparées ; %ld sautées, %ld vues deux fois, %ld remplacées\n", comptees, long(film::g_trous), long(film::g_doubles), long(film::g_videes));
}
/// Ce que montre une image du jeu, et sa lumière : celle de son image du film, une autre tant que rien n'est posé.
struct Jeu { film::Tic t; float v; };
constexpr float BOUGE = 0.98f;
static std::vector<Jeu> sansFlou(int n, int decalages, int repos, int gardees) {
    std::vector<Jeu> r;
    for (long i = 0; i < n; i++)
        for (int s = 0, fixe = 5, fin = fixe + decalages * repos; s <= fin; s++) {
            Jeu j{{}, s < fixe ? BOUGE : lumiere(i)};
            j.t.image = i, j.t.garde = s >= fixe && s < fin && (s - fixe) % repos >= repos - gardees, j.t.dernier = s == fin - 1;
            r.push_back(j);
        }
    return r;
}
/// COUPE : l'image où la vue saute au milieu, et qui repart avec le nouveau plan seulement.
static std::vector<Jeu> avecFlou(int n, int sous, int coupe) {
    std::vector<Jeu> r;
    long plan = 0;
    for (long i = 0; i < n; i++)
        for (int tour = i != coupe; tour < 2; tour++, plan += i == coupe && tour == 1)
            for (int s = 0, fin = tour ? 4 + sous : 4 + sous / 2; s < fin; s++) {
                Jeu j{{}, s < 4 ? BOUGE : tour ? lumiere(i) : 1 - lumiere(i)};
                j.t.image = i, j.t.plan = plan, j.t.age = 3 + sous - s, j.t.garde = s >= 4, j.t.dernier = tour && s == fin - 1;
                r.push_back(j);
            }
    return r;
}
/// Le jeu est derrière une autre fenêtre : le rang n'est qu'estimé. AVANCE : de combien il se trompe ; FOIS : combien de fois cette image du jeu est affichée.
static void estime(const char* nom, int n, bool flou, std::vector<Jeu> jeu, const std::function<long(long)>& avance, const std::function<int(long)>& fois = [](long) { return 1; }, int permises = 0) {
    printf("-- rang estimé, %s\n", nom);
    film::g_r = {}, film::g_r.l = L, film::g_r.h = H, film::g_r.sous = flou ? 16 : 0, film::g_r.expo = flou ? 16 : 1;
    film::g_rate = false, film::g_erreur.clear(), film::g_stop = false, film::g_ecrites = film::g_ramassees = film::g_trous = film::g_videes = film::g_doubles = 0, film::g_rangVu = -1, film::g_tourne = true, film::g_decidees = 0;
    std::vector<int> recues;
    film::g_ecrire = [&](const uint8_t* o, size_t) { return recues.push_back(o[L * 20 + 20]), true; };
    film::g_apresImage = {}, film::g_ouvert = true, film::g_fil = std::thread(film::porter);
    jeu.resize(jeu.size() + 24, Jeu{{}, 0});
#ifndef AVANT
    trace::suivi(0, false), film::g_ecartees = 0;
#endif
    for (long r = 0; r < long(jeu.size()) && !film::g_rate; r++) {
        for (long q = r; q < std::min(r + 3, long(jeu.size())); q++) film::g_tics[size_t(q) % film::NT] = jeu[size_t(q)].t, film::g_tics[size_t(q) % film::NT].rang = q;
        for (int i = 0; i < 4000 && jeu[size_t(r)].t.image - film::g_ecrites >= film::PLACES - 1 && !film::g_rate; i++) Sleep(1);
        for (int k = fois(r); k > 0; k--) {
            alloc->Reset(), liste->Reset(alloc, nullptr);
            const float v = jeu[size_t(r)].v, c[4]{v, v, v, 1};
            liste->ClearRenderTargetView(tas->GetCPUDescriptorHandleForHeapStart(), c, 0, nullptr);
            const long brut = r + avance(r);
#ifdef AVANT
            film::ramasser(liste, image, file, carte, L, H, DXGI_FORMAT_R8G8B8A8_UNORM, brut);
#else
            film::ramasser(liste, image, file, carte, L, H, DXGI_FORMAT_R8G8B8A8_UNORM, trace::suivi(brut, true), brut);
#endif
            liste->Close();
            ID3D12CommandList* l[]{liste};
            file->ExecuteCommandLists(1, l), file->Signal(barriere, ++valeur);
            while (barriere->GetCompletedValue() < valeur) Sleep(0);
        }
    }
    film::g_decidees = n, film::g_tourne = false;
    for (int i = 0; i < 8000 && film::g_ecrites < n && !film::g_rate; i++) Sleep(1);
    film::g_ouvert = false, film::g_stop = true, film::g_fil.join(), film::lacher();
    voir("aucune image remplacée par sa voisine", film::g_videes <= permises, double(film::g_videes), permises);
    voir("toutes les images, une fois chacune", !film::g_rate && int(recues.size()) == n, double(recues.size()), n);
    int fausses = 0;
    for (size_t i = 0; i < recues.size(); i++) fausses += std::fabs(16 + 219 * lumiere(long(i)) - float(recues[i])) > 1.6f;
    voir("chacune ne montre que ses instants", fausses <= permises, fausses, permises);
    printf("     %ld sautées, %ld vues deux fois\n", long(film::g_trous), long(film::g_doubles));
}
int main() {
    IDXGIFactory4* f = nullptr;
    IDXGIAdapter* a = nullptr;
    CreateDXGIFactory1(IID_PPV_ARGS(&f)), f->EnumWarpAdapter(IID_PPV_ARGS(&a));
    if (FAILED(D3D12CreateDevice(a, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&carte)))) return printf("RATE pas de carte simulée\n"), 1;
    const D3D12_COMMAND_QUEUE_DESC q{};
    carte->CreateCommandQueue(&q, IID_PPV_ARGS(&file)), carte->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    carte->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&liste)), liste->Close();
    carte->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&barriere));
    const D3D12_HEAP_PROPERTIES p{D3D12_HEAP_TYPE_DEFAULT};
    D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, L, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET};
    carte->CreateCommittedResource(&p, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&image));
    const D3D12_DESCRIPTOR_HEAP_DESC t{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1};
    carte->CreateDescriptorHeap(&t, IID_PPV_ARGS(&tas)), carte->CreateRenderTargetView(image, nullptr, tas->GetCPUDescriptorHandleForHeapStart());

    const auto suite = [](int n, int sous, int recul, int saut) {  // tous les RECUL affichages, le rang revient d'un cran ; tous les SAUT, il en saute un
        std::vector<long> o;
        for (long r = 0; r < long(n) * sous + 2; r++) {
            if (saut && r && r % saut == 0) continue;
            o.push_back(r);
            if (recul && r > 2 && r % recul == 0) o.push_back(r - 1), o.push_back(r);
        }
        return o;
    };
    essai("sans incident", 40, 12, 4, 1, false, 0, suite(40, 12, 0, 0));
    essai("le rang recule sur la dernière image de chacune, vingt fois", 40, 12, 4, 1, false, 0, suite(40, 12, 24, 0));  // 24 : juste après une image finie
    essai("il recule et il saute", 40, 12, 4, 1, false, 0, suite(40, 12, 11, 23));
    essai("la vidéo s'écrit lentement", 30, 4, 2, 1, false, 15, suite(30, 4, 5, 0));
    essai("flou, un peu plus d'une image", 40, 16, 0, 20, true, 0, suite(40, 16, 0, 0));
    essai("flou, trois images, il recule et il saute", 40, 12, 0, 36, true, 0, suite(40, 12, 12, 23));
    essai("flou, six images à la fois", 30, 8, 0, 48, true, 5, suite(30, 8, 7, 0));
    essai("la dernière met plus de trois secondes", 12, 4, 2, 1, false, 0, suite(12, 4, 0, 0), 0, true);
    essai("pareil avec le flou", 12, 8, 0, 8, true, 0, suite(12, 8, 0, 0), 0, true);
    essai("la carte traîne une image sur deux", 20, 4, 2, 1, false, 0, suite(20, 4, 0, 0), 0, false, true);
    for (int manque : {1, 3}) {
        std::vector<long> o = suite(30, 4, 0, 0);
        o.erase(std::remove_if(o.begin(), o.end(), [&](long r) { return r / 4 >= 30 - manque; }), o.end());
        essai("rien n'est vu des dernières", 30, 4, 2, 1, false, 0, o, manque);
    }
    const auto hasard = [](int (*surCent)(long)) { return [surCent, x = 7u](long r) mutable { return long((x = x * 1664525u + 1013904223u) >> 16) % 100 < surCent(r) ? 1L : 0L; }; };
    const auto quarante = [](long) { return 40; };
    const auto manque = [](long a, long combien) { return [a, combien](long r) { return r % 97 >= a && r % 97 < a + combien ? 0 : 1; }; };
    for (const bool large : {true, false}) {
        const std::vector<Jeu> j = large ? sansFlou(60, 4, 2, 1) : sansFlou(60, 1, 4, 2);
        printf(large ? "== quatre décalages, une image du jeu gardée sur deux\n" : "== un décalage, deux gardées sur quatre\n");
        estime("juste", 60, false, j, [](long) { return 0L; });
        estime("un cran trop haut une fois sur deux", 60, false, j, [](long r) { return r % 2; });
        estime("pareil, l'autre fois", 60, false, j, [](long r) { return (r + 1) % 2; });
        estime("quatre fois sur dix", 60, false, j, hasard(quarante));
        estime("de plus en plus souvent", 60, false, j, hasard([](long r) { return int(r % 400 / 4); }));
        estime("une image du jeu jamais affichée de temps en temps", 60, false, j, hasard(quarante), manque(50, 1));
        estime("une image affichée deux fois", 60, false, j, [](long) { return 0L; }, [](long r) { return r % 97 == 50 ? 2 : 1; });
        estime("deux de suite jamais affichées", 60, false, j, [](long) { return 0L; }, manque(50, 2));
    }
    printf("== avec le flou\n");
    estime("un cran trop haut une fois sur deux", 30, true, avecFlou(30, 16, -1), [](long r) { return r % 2; });
    estime("la vue saute au milieu d'une image", 30, true, avecFlou(30, 16, 11), hasard(quarante));
    printf(g_rates ? "%d RATES\n" : "tout va bien\n", g_rates);
    return g_rates != 0;
}
