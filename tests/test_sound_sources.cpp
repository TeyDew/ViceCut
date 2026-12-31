// Essai du mélange des bruits (sound_sources.h), sans le jeu.
//   test_sound_sources                                         : vérifications sur un fichier fabriqué
//   test_sound_sources <fichier.voix>                          : ce qu'il contient
//   test_sound_sources <fichier.voix> <sortie.f32> <x> <y> <z> <rx> <ry> <rz> [<de> <a> [<genre>]] : le mélange entendu de là (stéréo, 32 bits)
#include "../core/film_audio.h"
#include "../core/recorder.h"

#include <chrono>
#include <cstdio>

static int fautes;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "ok   " : "FAUX ", quoi); if (!oui) fautes++; }

static double rms(const std::vector<float>& s, int voie, double de, double a) {
    double x = 0;
    size_t n = 0;
    for (size_t i = size_t(de * voix::HZ); i < size_t(a * voix::HZ) && i * 2 + 1 < s.size(); i++, n++) x += double(s[i * 2 + size_t(voie)]) * s[i * 2 + size_t(voie)];
    return std::sqrt(x / double(std::max<size_t>(n, 1)));
}
struct Son { voix::Fiche f; std::function<float(double)> pcm; int de = 0; };  // DE : le premier bloc dont la fiche est connue
/// Trois secondes de ces bruits, comme le jeu les donnerait.
static void fabriquer(const std::wstring& chemin, const std::vector<Son>& sons) {
    using namespace voix;
    Capture c;
    c.chemin = chemin, c.t0 = ecoute::heure();
    c.stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_anneau) g_anneau = static_cast<Morceau*>(VirtualAlloc(nullptr, size_t(ANNEAU) * sizeof(Morceau), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    g_lu = g_ecrit = 0;
    std::thread f([&] { const auto r = c.ecrire(); verifier(r.empty(), "fichier ecrit"); });
    for (int b = 0; b < int(3.0 / DT); b++)
        for (size_t v = 0; v < sons.size(); v++) {
            Morceau& m = g_anneau[g_ecrit % ANNEAU];
            m = {uint32_t(5000 + b), uint16_t(v + 3), uint16_t(40 + v), uint32_t(700 + v), sons[v].f, 0, {}};
            if (!v) m.q = c.t0 + LONGLONG((b * DT + (b % 7) * 0.0004) * Capture::frequence());
            if (b < sons[v].de) m.f = {}, m.f.brut = m.f.base = m.f.droite = 0.2f;
            bool rien = true;
            for (int i = 0; i < BLOC; i++) m.pcm[i] = sons[v].pcm((b * BLOC + i) / double(HZ)), rien &= m.pcm[i] == 0;
            if (rien) continue;
            while (g_ecrit - g_lu >= ANNEAU) Sleep(1);
            g_ecrit++;
        }
    SetEvent(c.stop), f.join(), CloseHandle(c.stop), c.stop = nullptr;
}
/// La force de la note HZ_ dans une voie, de DE à A.
static double note(const std::vector<float>& s, int voie, double f, double de = 0.5, double a = 2.5) {
    double x = 0, y = 0;
    size_t n = 0;
    for (size_t i = size_t(de * voix::HZ); i < size_t(a * voix::HZ) && i * 2 + 1 < s.size(); i++, n++) x += s[i * 2 + size_t(voie)] * std::cos(6.283185307 * f * double(i) / voix::HZ), y += s[i * 2 + size_t(voie)] * std::sin(6.283185307 * f * double(i) / voix::HZ);
    return 2 * std::sqrt(x * x + y * y) / double(std::max<size_t>(n, 1));
}
/// Chaque sorte de bruit, entendue d'ailleurs.
static void sortes() {
    using namespace voix;
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t);
    const std::wstring chemin = std::wstring(t) + L"essai-voix-2.voix";
    auto ton = [](double f) { return [f](double x) { return float(0.25 * std::sin(6.283185307 * f * x)); }; };
    const float PI2 = place::PI / 2;
    // Une voiture en stéréo à 10 m devant (500 Hz à gauche, 700 à droite), l'ambiance à 5 m à gauche (900), un écho devant (1300), l'autoradio à 11 m (1700).
    fabriquer(chemin, {{{{0, 10, 0}, {}, 0.4f, 0, 0, 1, 0, 1, 0, 1, 0, 0, PLACE}, ton(500)}, {{{0, 10, 0}, {}, 0.4f, PI2, 0, 1, 0, 1, 0, 1, 0, 0, PLACE}, ton(700)},
                       {{{-5, 0, 0}, {}, 0.028f, 0.0628f, 0, 1, 0, 0, 0, 1, 0, 0, AMBIANCE}, ton(900)}, {{{0, 10, 0}, {}, 0.2f, PI2 / 2, 0, 1, 0, 0, 0, 1, 0, 0, ECHO}, ton(1300)},
                       {{{0, 11, 0}, {}, 0.8f, PI2 / 2, 0, 1, 0, 0, 0, 1, 0, 0, CUIT}, ton(1700)}, {{{0, 40, 0}, {}, 0.02f, PI2 / 2, 0, 1, 0, 0, 0, 1, 0, 0, CUIT}, ton(2300)}});
    Fichier F;
    verifier(F.ouvrir(chemin), "sortes : fichier relu");
    if (F.pages.empty()) return;
    F.retard = 0;
    auto de = [](float x, float y, float dx) { return Oreille{{x, y, 0}, {dx, 0, 0}}; };
    auto clip = [&](double) { return de(0, 0, 1); };
    std::vector<float> s, d, l, p;
    rendre(F, 0, 2.9, clip, clip, s);
    rendre(F, 0, 2.9, [&](double) { return de(0, 20, -1); }, clip, d);   // de l'autre côté de la voiture, tourné vers elle
    rendre(F, 0, 2.9, [&](double) { return de(0, -190, 1); }, clip, l);  // deux cents mètres derrière
    rendre(F, 0, 2.9, [&](double) { return de(0, 38, 1); }, clip, p);    // près du bruit lointain
    const double A = 0.25, v10 = 0.4 * A * std::pow(10, -20 * std::log10(2.0) / 20);
    auto dit = [&](const char* q, const std::vector<float>& x) { printf("  %s :", q); for (const double f : {500., 700., 900., 1300., 1700., 2300.}) printf(" %.0f Hz %.4f|%.4f", f, note(x, 0, f), note(x, 1, f)); printf("\n"); };
    dit("du clip", s), dit("en face", d), dit("de loin", l), dit("de pres", p);
    verifier(std::fabs(note(s, 0, 500) / v10 - 1) < 0.03 && note(s, 1, 500) < v10 * 0.02 && std::fabs(note(s, 1, 700) / v10 - 1) < 0.03 && note(s, 0, 700) < v10 * 0.02, "du clip : la stereo de la voiture, telle quelle");
    verifier(std::fabs(std::hypot(note(s, 0, 1700), note(s, 1, 1700)) / (0.8 * A) - 1) < 0.03 && std::fabs(std::hypot(note(s, 0, 1300), note(s, 1, 1300)) / (0.2 * A) - 1) < 0.03, "du clip : echo et autoradio tels quels");
    verifier(note(d, 1, 500) > 5 * note(d, 0, 500) && note(d, 0, 700) > 5 * note(d, 1, 700), "en face : gauche et droite echangees");
    const double e = std::hypot(note(l, 0, 500), note(l, 1, 500));
    verifier(e < v10 / 8 && note(l, 0, 500) < 1.3 * note(l, 1, 500), "de loin : faible, et au milieu");
    verifier(std::fabs(note(l, 0, 900) / note(s, 0, 900) - 1) < 0.05 && std::fabs(note(p, 0, 900) / note(s, 0, 900) - 1) < 0.05, "l'ambiance est la meme partout");
    const double r = std::hypot(note(l, 0, 1300), note(l, 1, 1300)) / (0.2 * A), v = std::hypot(note(l, 0, 1700), note(l, 1, 1700)) / (0.8 * A);
    verifier(r < 0.25 && r > 0.02, "de loin : l'echo s'affaiblit avec la scene");
    verifier(v < 0.3 && v > 0.01, "de loin : l'autoradio aussi");
    verifier(note(p, 0, 2300) > 3 * note(s, 0, 2300) && note(p, 0, 2300) < 0.25 * A, "de pres : un bruit deja affaibli reprend de la force, sans exces");
    F.pages.clear(), CloseHandle(F.fichier), F.fichier = INVALID_HANDLE_VALUE, DeleteFileW(chemin.c_str());
}
/// Un choc dont le début arrive avant sa fiche ; les sons des menus ; ceux dont on ne sait pas la place ; et ce qui part vers la manette.
static void chocs() {
    using namespace voix;
    {
        float x[16]{0.3f, 0.3f}, zero[16]{};
        Volumes v, w, u, a;
        v.ajouter(0x7E, x), verifier(!v.vues && v.brut() == 0, "la manette : pas entendue");
        w.ajouter(MAITRE, x), w.ajouter(SECHE, zero), verifier(w.sorte(0.3f) == INTERFACE, "droit a la sortie : un son des menus");
        u.ajouter(SECHE, x), u.ajouter(0x7E, x), verifier(u.sorte(0.3f) == ICI && std::fabs(u.brut() - 0.3f * 1.41421f) < 1e-4f, "fort et sans place : la ou est le joueur");
        a.ajouter(SECHE2, x), verifier(a.sorte(0.02f) == PLACE, "faible et sans place : une ambiance");
    }
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t);
    const std::wstring chemin = std::wstring(t) + L"essai-voix-3.voix";
    const float MILIEU = place::PI / 4;
    auto bref = [](double f) { return [f](double x) { return x < 1 || x > 1.2 ? 0.f : float(0.25 * std::sin(6.283185307 * f * x)); }; };
    auto ton = [](double f) { return [f](double x) { return float(0.25 * std::sin(6.283185307 * f * x)); }; };
    Fiche a{{0, 4, 0}, {}, 0.2f, MILIEU, 0.2f, 1, 0, 1, 0, 1, 0, 0, PLACE}, tir{{0, 3, 0}, {}, 0.5f, MILIEU, 0.5f, 1, 0, 0, 0, 1, 0, 0, AMBIANCE}, menus{{}, {}, 0.3f, 0.3f, 0.42f, 0, 0, 0, 0, 2, 0, 0, INTERFACE}, ici = menus, partout = menus, vieux = menus;
    ici.sorte = ICI, ici.p[1] = 0.5f, partout.sorte = PLACE, partout.base = partout.droite = 0.02f, vieux.sorte = PLACE;
    fabriquer(chemin, {{a, bref(1000), int(1.1 / DT)}, {menus, ton(2000)}, {ici, ton(2600)}, {partout, ton(3200)}, {vieux, ton(3900)}, {tir, ton(4700)}});
    auto de = [](float x, float y) { return Oreille{{x, y, 0}, {1, 0, 0}}; };
    std::vector<float> s, l, v4;
    auto entendre = [&](std::vector<float>& pres, std::vector<float>* loin) {
        Fichier F;
        verifier(F.ouvrir(chemin), "chocs : fichier relu");
        F.retard = 0;
        rendre(F, 0, 2, [&](double) { return de(0, 0); }, [&](double) { return de(0, 0); }, pres);
        if (loin) rendre(F, 0, 2, [&](double) { return de(0, -100); }, [&](double) { return de(0, 0); }, *loin);
    };
    entendre(s, &l);
    const double avant = std::hypot(note(s, 0, 1000, 1.03, 1.09), note(s, 1, 1000, 1.03, 1.09)), apres = std::hypot(note(s, 0, 1000, 1.12, 1.18), note(s, 1, 1000, 1.12, 1.18));
    printf("  debut sans fiche %.4f, suite %.4f, attendu %.4f\n", avant, apres, 0.05);
    verifier(std::fabs(avant / 0.05 - 1) < 0.05 && std::fabs(apres / 0.05 - 1) < 0.05, "le debut du choc est la, au bon volume");
    auto n = [&](const std::vector<float>& x, double f) { return note(x, 0, f, 0.2, 0.9); };
    printf("  menus %.5f ; sans place connue %.4f, a cent metres %.4f ; ambiance %.4f, a cent metres %.4f\n", n(s, 2000), n(s, 2600), n(l, 2600), n(s, 3200), n(l, 3200));
    verifier(n(s, 2000) < 0.0004 && n(l, 2000) < 0.0004, "les sons des menus ne sont pas dans le film");
    verifier(std::fabs(n(s, 2600) / 0.075 - 1) < 0.03 && n(l, 2600) < 0.075 / 10, "un son sans place connue s'eloigne avec la camera");
    verifier(std::fabs(n(s, 3200) / 0.005 - 1) < 0.1 && std::fabs(n(l, 3200) / n(s, 3200) - 1) < 0.05, "l'ambiance sans place est la meme partout");
    printf("  tir pris pour de l'ambiance : %.4f, a cent metres %.4f\n", n(s, 4700), n(l, 4700));
    verifier(n(s, 4700) > 0.08 && n(l, 4700) < n(s, 4700) / 6, "un tir du joueur s'eloigne aussi");
    {
        HANDLE h = CreateFileW(chemin.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        const uint32_t quatre = 4;
        DWORD k;
        SetFilePointer(h, 8, nullptr, FILE_BEGIN), WriteFile(h, &quatre, 4, &k, nullptr), CloseHandle(h);
    }
    entendre(v4, nullptr);
    verifier(n(s, 3900) < 0.0004 && n(v4, 3900) < 0.0004 && std::fabs(n(v4, 3200) / n(s, 3200) - 1) < 0.05, "les sons des menus reconnus a leur force, clip deja enregistre compris");
    {   // la radio de police, collée au joueur ; un autre bruit au même endroit ; « arme ramassée », pile au milieu
        Fiche radio = a, collee = a, arme = partout;
        radio.sorte = collee.sorte = CUIT, radio.base = radio.brut = 0.4897f, collee.base = collee.brut = 0.3f, arme.base = arme.droite = 0.07f, arme.brut = 0.099f;
        fabriquer(chemin, {{radio, ton(1500)}, {collee, ton(2600)}, {arme, ton(3700)}});
        entendre(s, nullptr);
        printf("  radio de police %.5f ; un autre bruit au meme endroit %.4f ; arme ramassee %.5f\n", n(s, 1500), n(s, 2600), n(s, 3700));
        verifier(n(s, 1500) < 0.0004 && n(s, 3700) < 0.0004 && n(s, 2600) > 0.01, "la radio de police et l'arme ramassee, joues pour le seul joueur, non plus");
    }
    // Des munitions ramassées, posées sur le joueur en deux moitiés comme un tir ; un tir au même bloc ; et un autre, du même numéro, juste après.
    for (const int de : {4, 40, 75}) for (const bool ancien : {false, true}) {
        Fiche g = a, d = a;
        g.sorte = d.sorte = ancien ? AMBIANCE : CUIT, g.base = g.brut = d.base = d.brut = 0.3f, g.droite = 0, d.droite = 2 * MILIEU;
        auto forme = [](int de, double f, std::function<double(double)> v) { return [de, f, v](double x) { const double u = x - de * DT; return u >= 0 && u < 100 * DT ? float(0.5 * v(u) * std::sin(6.283185307 * f * x)) + 1e-5f : 0.f; }; };
        auto ramasse = [](int c) { return [c](double u) { const int t = int(u / (DT * Fichier::TRANCHE)); return t < Fichier::TRANCHES ? double(Fichier::RAMASSE[c][t]) : 0; }; };
        auto tir = [](double u) { return std::exp(-u / 0.06); };
        auto deux = [&](double f, int c, double f2) { return [x1 = forme(de, f, ramasse(c)), x2 = forme(de + 130, f2, tir)](double x) { return x1(x) + x2(x); }; };
        fabriquer(chemin, {{partout, ton(500)}, {g, deux(1500, 0, 2300)}, {d, deux(1900, 1, 2500)}, {g, forme(de, 2700, tir)}, {d, forme(de, 3300, tir)}});
        Fichier G;
        verifier(G.ouvrir(chemin) && G.ramassages == 1, "un ramassage, et un seul");
        G.retard = 0;
        auto ici_ = [](double) { return Oreille{{0, 0, 0}, {1, 0, 0}}; };
        rendre(G, 0, 2, ici_, ici_, s);
        const double t = de * DT, r = std::max(note(s, 0, 1500, t, t + 0.5), note(s, 1, 1900, t, t + 0.5)), m = std::min(note(s, 0, 2700, t, t + 0.5), note(s, 1, 3300, t, t + 0.5));
        const double u = t + 130 * DT, q = std::min(note(s, 0, 2300, u, u + 0.5), note(s, 1, 2500, u, u + 0.5));
        printf("  au bloc %d%s : munitions ramassees %.5f ; un tir au meme instant %.4f, un autre du meme numero %.4f\n", de, ancien ? ", avant la 1.20.0" : "", r, m, q);
        verifier(r < 0.0004 && m > 0.005 && std::fabs(q / m - 1) < 0.1, "des munitions ramassees : tues, sans toucher aux tirs");
        G.pages.clear(), CloseHandle(G.fichier), G.fichier = INVALID_HANDLE_VALUE;
    }
    DeleteFileW(chemin.c_str());

    // Le .wav du clip, où Windows a mêlé les vibrations de la manette, plus fortes que la scène : le calage ne doit pas s'y tromper.
    const std::wstring base = std::wstring(t) + L"essai-voix-4";
    auto souffle = [](uint32_t graine) { auto g = std::make_shared<uint32_t>(graine); return [g] { *g = *g * 1664525u + 1013904223u; return float(int32_t(*g)) / 2147483648.f; }; };
    auto fond = souffle(1), un = souffle(2);
    fabriquer(base + L".voix", {{{{0, 4, 0}, {}, 0.3f, MILIEU, 0.3f, 1, 0, 1, 0, 1, 0, 0, PLACE}, [fond](double) mutable { return fond() * 0.3f; }}});
    std::vector<float> m;
    auto moi = [&](double) { return de(0, 0); };
    {
        Fichier H;
        verifier(H.ouvrir(base + L".voix"), "chocs : second fichier relu");
        H.retard = 0.045, rendre(H, 0, 3, moi, moi, m);
        HANDLE w = CreateFileW((base + L".wav").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        std::vector<int16_t> x(size_t(HZ) * 6);
        float vibre = 0;
        for (size_t i = 0; i < size_t(HZ) * 3; i++) {
            const double y = std::fmod(double(i) / HZ, 0.5);
            vibre += (un() * 4 * float(std::exp(-y * 12)) - vibre) * 0.06f;
            for (size_t v = 0; v < 2; v++) x[i * 2 + v] = int16_t(std::clamp(m[i * 2 + v] * 0.9f + vibre * 0.3f, -1.f, 1.f) * 32767);
        }
        son::Capture::entete(w, uint32_t(x.size() * 2));
        DWORD k;
        WriteFile(w, x.data(), DWORD(x.size() * 2), &k, nullptr), CloseHandle(w);
    }
    ecoute::dossier = std::wstring(t, wcslen(t) - 1);
    {
        ecoute::Bande B;
        B.nom = "essai-voix-4", B.cams = {{0, {0, 0, 0}, {0, 0, 0}}};
        B.ouvrir(), B.caler();
        if (B.f) printf("  avec la manette : retard %.2f ms, volume %.3f\n", B.f->retard * 1000, double(B.f->gain));
        verifier(B.f && std::fabs(B.f->retard - 0.045) < 0.0006 && B.f->gain > 0.8f && B.f->gain < 1.05f, "calage juste malgre la manette");
    }
    DeleteFileW((base + L".voix").c_str()), DeleteFileW((base + L".wav").c_str());
}
/// Trois secondes fabriquées : un la à 10 m à droite, un bruit bref à 2 m devant à 1 s, un bruit sans place à gauche ; et le .wav que le jeu en aurait fait.
static void essais() {
    using namespace voix;
    constexpr double RETARD = 0.045, PI2 = 6.283185307;
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t);
    ecoute::dossier = t;
    if (!ecoute::dossier.empty() && ecoute::dossier.back() == L'\\') ecoute::dossier.pop_back();
    const std::wstring base = ecoute::dossier + L"\\essai-voix-1";
    auto la = [](double x) { return float(0.3 * std::sin(PI2 * 440 * x) + 0.1 * std::sin(PI2 * 3100 * x)); };
    auto bref = [](double x) { return x < 1 || x > 1.05 ? 0.f : float(std::sin(PI2 * 900 * x) * std::exp(-(x - 1) * 90)); };
    const float MILIEU = place::PI / 4, DROITE = (0.92f + 1) * place::PI / 4;
    fabriquer(base + L".voix", {{{{10, 0, 0}, {}, 0.5f, DROITE, 0, 1, 0, 1, 0, 1, 0, 0, PLACE}, la},
                                {{{0, 2, 0}, {}, 0.8f, MILIEU, 0, 1, 0, 1, 0, 1, 0, 0, PLACE}, bref},
                                {{{}, {}, 0.05f, 0, 0, 1, 0, 0, 0, 2, 0, 0, PLACE}, [](double x) { return float(0.4 * std::sin(PI2 * 220 * x)); }}});
    Fichier F;
    verifier(F.ouvrir(base + L".voix"), "fichier relu");
    if (F.pages.empty()) return;
    verifier(F.e.complet == 1 && F.pages.size() == 6 && std::fabs(F.pages[3].film - 3 * PAGE * DT) < 0.0005, "six pages, a l'heure");
    F.retard = 0;
    auto de = [](float x, float y, float dx, float dy) { return Oreille{{x, y, 0}, {dx, dy, 0}}; };
    auto clip = [&](double) { return de(0, 0, 1, 0); };
    std::vector<float> s;
    rendre(F, 0, 2.9, [&](double) { return de(0, 0, 1, 0); }, clip, s);
    const double la10 = 0.5 * std::pow(10, -20 * std::log10(2.0) / 20) * std::sqrt((0.09 + 0.01) / 2);
    const double g = rms(s, 0, 0.2, 0.9), d = rms(s, 1, 0.2, 0.9);
    printf("  a gauche %.4f, a droite %.4f, attendu en tout %.4f\n", g, d, la10);
    verifier(d > 5 * g * 0.7 && std::fabs(d / la10 - 1) < 0.08, "a dix metres : volume juste, a droite");
    double err = 0, sig = 0;
    for (int i = HZ / 5; i < HZ / 2; i++) { const double x = la(i / double(HZ)); err += std::pow(s[size_t(i) * 2 + 1] / d * std::sqrt(0.05) - x, 2), sig += x * x; }
    printf("  bruit ajoute par la compression : %.1f dB\n", 10 * std::log10(err / sig));
    verifier(err < sig * 0.01, "son fidele");
    int ou = 0;
    for (int i = HZ * 9 / 10; i < HZ * 12 / 10; i++) if (std::fabs(s[size_t(i) * 2]) > 0.1) { ou = i; break; }
    printf("  bruit bref entendu a %.4f s\n", ou / double(HZ));
    verifier(std::abs(ou - HZ) < 30, "bruit bref a l'heure");
    rendre(F, 0, 2.9, [&](double) { return de(0, 0, -1, 0); }, clip, s);
    verifier(rms(s, 0, 0.2, 0.9) > 3 * rms(s, 1, 0.2, 0.9), "retourne : a gauche");
    const double pres = rms(s, 0, 0.2, 0.9);
    rendre(F, 0, 2.9, [&](double) { return de(-90, 0, 1, 0); }, clip, s);
    printf("  a cent metres : %.4f contre %.4f\n", rms(s, 1, 0.2, 0.9), pres);
    verifier(rms(s, 1, 0.2, 0.9) < pres / 5, "a cent metres : bien plus faible");
    std::vector<float> s2;
    rendre(F, 0.5, 1.5, [&](double) { return de(-90, 0, 1, 0); }, clip, s2);
    double pire = 0;
    for (size_t i = HZ / 10; i < s2.size(); i++) pire = std::max(pire, double(std::fabs(s2[i] - s[i + HZ])));
    verifier(pire < 0.003, "meme instant, meme son, d'ou que l'on parte");

    // Le .wav du jeu : la meme chose, 45 ms plus tard et 1,5 fois plus fort ; le calage doit le retrouver.
    rendre(F, 0, 2.9, [&](double) { return de(0, 0, 1, 0); }, clip, s);
    {
        HANDLE w = CreateFileW((base + L".wav").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        const size_t n = HZ * 3;
        std::vector<int16_t> x(n * 2);
        const size_t r = size_t(RETARD * HZ);
        for (size_t i = r; i < n && (i - r) * 2 + 1 < s.size(); i++) for (size_t v = 0; v < 2; v++) x[i * 2 + v] = int16_t(std::clamp(s[(i - r) * 2 + v] * 1.5f, -1.f, 1.f) * 32767);
        son::Capture::entete(w, uint32_t(x.size() * 2));
        DWORD k;
        WriteFile(w, x.data(), DWORD(x.size() * 2), &k, nullptr), CloseHandle(w);
    }
    auto B = std::make_shared<ecoute::Bande>();
    B->nom = "essai-voix-1", B->cams = {{0, {0, 0, 0}, {0, 0, 0}}};
    B->preparer(true);
    verifier(B->f && std::fabs(B->f->retard - RETARD) < 0.0006 && std::fabs(B->f->gain - 1.5f) < 0.08f, "calage retrouve");

    // Et la lecture en direct, comme pour la carte son.
    ecoute::g_bande = B;
    auto M = std::make_unique<ecoute::Moteur>();
    std::vector<float> sorti;
    float o[480 * 2];
    auto jouerDe = [&](double t0, double duree, float v, bool ailleurs, const Oreille& ou_, bool joue) {
        sorti.clear();
        const LONGLONG q0 = ecoute::heure();
        for (double fait = 0; fait < duree; fait += 0.01) {
            ecoute::Ordre x;
            x.t = t0 + (joue ? fait * v : 0), x.v = v, x.joue = joue, x.ailleurs = ailleurs, x.plan = ailleurs ? 0 : -1, x.o = ou_, x.clip = de(0, 0, 1, 0), x.q = ecoute::heure();
            ecoute::suivre(x);
            while (B->charger()) {}
            M->remplir(o, 480, 0), sorti.insert(sorti.end(), o, o + 960);
            while (double(ecoute::heure() - q0) / ecoute::frequence() < fait + 0.01) YieldProcessor();
        }
    };
    std::vector<float> W(size_t(HZ) * 6);
    { FILE* h; if (!_wfopen_s(&h, (base + L".wav").c_str(), L"rb") && h) { std::vector<int16_t> x(W.size()); fseek(h, 44, 0); fread(x.data(), 2, x.size(), h), fclose(h); for (size_t i = 0; i < x.size(); i++) W[i] = x[i] / 32768.f; } }
    jouerDe(0.3, 0.6, 1, false, de(0, 0, 1, 0), true);
    printf("  en direct, camera du clip : %.4f contre %.4f ; ecart %.1f ms, %ld reprises, %ld trous\n", rms(sorti, 1, 0.1, 0.5), rms(W, 1, 0.4, 0.8), double(M->ecart) * 1000, long(ecoute::g_mesures.sauts), long(ecoute::g_mesures.trous));
    verifier(std::fabs(rms(sorti, 1, 0.1, 0.5) / rms(W, 1, 0.4, 0.8) - 1) < 0.05, "en direct : le son du clip");
    const double la_ = rms(sorti, 1, 0.1, 0.5);
    jouerDe(0.9, 0.6, 1, true, de(0, 0, 1, 0), true);
    printf("  en direct, bruits un par un : %.4f ; ecart %.1f ms, %ld reprises, %ld trous\n", rms(sorti, 1, 0.2, 0.5), double(M->ecart) * 1000, long(ecoute::g_mesures.sauts), long(ecoute::g_mesures.trous));
    verifier(std::fabs(rms(sorti, 1, 0.3, 0.55) / la_ - 1) < 0.08, "en direct : les bruits, au meme volume");
    jouerDe(1.5, 0.3, 1, true, de(0, 0, -1, 0), true);
    verifier(rms(sorti, 0, 0.1, 0.3) > 3 * rms(sorti, 1, 0.1, 0.3), "en direct : retourne, a gauche");
    jouerDe(1.8, 0.2, 1, true, de(0, 0, 1, 0), false);
    verifier(rms(sorti, 0, 0.05, 0.2) == 0, "a l'arret : silence");
    float saut = 0;
    for (size_t i = 2; i < sorti.size(); i++) saut = std::max(saut, std::fabs(sorti[i] - sorti[i - 2]));
    verifier(saut < 0.2f, "sans claquement");
    jouerDe(0.2, 0.4, 3, true, de(0, 0, 1, 0), true);
    printf("  trois fois plus vite : %.4f, %ld reprises\n", rms(sorti, 1, 0.1, 0.4), long(ecoute::g_mesures.sauts));
    verifier(rms(sorti, 1, 0.1, 0.4) > 0.05, "trois fois plus vite : on entend");
    B->f.reset();  // un clip d'avant : rien que le .wav
    jouerDe(0.2, 0.3, 1, true, de(0, 0, 1, 0), true);
    const double a0 = rms(sorti, 1, 0.1, 0.3);
    jouerDe(0.5, 0.3, 1, true, de(-60, 0, 1, 0), true);
    printf("  ancien clip : %.4f sur place, %.4f a soixante metres\n", a0, rms(sorti, 1, 0.1, 0.3));
    verifier(rms(sorti, 1, 0.1, 0.3) < a0 * 0.5 && std::fabs(a0 / la_ - 1) < 0.05, "ancien clip : eloigne quand la camera s'ecarte");
    ecoute::g_bande.reset(), M.reset(), B.reset(), F.pages.clear();
    CloseHandle(F.fichier), F.fichier = INVALID_HANDLE_VALUE;
    DeleteFileW((base + L".wav").c_str()), DeleteFileW((base + L".voix").c_str());
}

int wmain(int n, wchar_t** v) {
    SetConsoleOutputCP(CP_UTF8), setvbuf(stdout, nullptr, _IONBF, 0);
    voix::journal = [](const std::wstring& t) { char o[1024]; WideCharToMultiByte(CP_UTF8, 0, t.c_str(), -1, o, sizeof o, nullptr, nullptr); printf("  %s\n", o); };
    if (n > 1) {
        voix::Fichier f;
        if (!f.ouvrir(v[1])) return printf("illisible\n"), 1;
        printf("%zu pages de %.3f a %.3f s, %u courbes, complet %u\n", f.pages.size(), f.pages.front().film, f.pages.back().film, f.e.courbes, f.e.complet);
        printf("%d phrases de radio, %d ramassages tus\n", f.radios, f.ramassages);
        if (n > 8) {
            Vec p{float(_wtof(v[3])), float(_wtof(v[4])), float(_wtof(v[5])), 0}, r{float(_wtof(v[6])), float(_wtof(v[7])), float(_wtof(v[8])), 0};
            std::vector<float> s;
            const auto t = std::chrono::steady_clock::now();
            const double de = n > 10 ? _wtof(v[9]) : 0, a = n > 10 ? _wtof(v[10]) : f.pages.back().film + voix::PAGE * voix::DT;
            voix::rendre(f, de, a, [&](double) { return voix::oreille(p, r); }, [&](double) { return voix::oreille(p, r); }, s, n > 11 ? _wtoi(v[11]) : 0);
            printf("%.1f ms pour %.2f s\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(), a - de);
            FILE* h;
            if (_wfopen_s(&h, v[2], L"wb") || !h) return 1;
            fwrite(s.data(), 4, s.size(), h), fclose(h);
        } else {
            for (size_t k = 0; k < f.pages.size(); k += std::max<size_t>(1, f.pages.size() / 12)) {
                const auto p = f.decoder(int(k));
                int g[3]{};
                for (const auto& x : p->suites) g[x.h.genre % 3]++;
                printf("page %zu a %.4f : %zu bruits (%d places, %d sans), %u Ko\n", k, p->film, p->suites.size(), g[1], g[2], f.pages[k].octets / 1024);
            }
        }
        return 0;
    }
    essais(), sortes(), chocs();
    printf(fautes ? "%d ECHEC\n" : "BON\n", fautes);
    return fautes;
}
