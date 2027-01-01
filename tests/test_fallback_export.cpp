// L'export quand ViceCut ne passe pas à chaque image du jeu (frame_tick.h, mode de secours). Un faux jeu lit ses ralentis puis demande l'heure à la vraie
// fonction de export_clock.h ; le script ne passe qu'à certaines de ses images. Une seconde de vidéo doit rester une seconde de jeu, sans à-coup.
// « trace » : écrit tout ce que vit le jeu en temps normal, pour comparer deux versions octet par octet.
#define _CRT_SECURE_NO_WARNINGS
#include "../core/export_frames.h"
#ifndef AVANT
#include "../core/overlay.h"
#endif

#include <cstdio>
#include <functional>
#include <map>

static int g_rates;
static void voir(const char* nom, bool oui, const char* f = "", double a = 0, double b = 0) {
    char t[200] = "";
    snprintf(t, sizeof t, f, a, b), g_rates += !oui;
    printf("%s %s%s%s\n", oui ? "ok  " : "RATE", nom, *t ? " : " : "", t);
}
static float g_sept[7] = {1, 0.001f, 1, 1, 1, 1, 1}, g_plancher = 1.0f / 3000;
static void* g_fausseCase;
static int64_t g_avant = 1000000000;
static void* g_appels[2];
static bool g_apprendre = true;
static BOOL WINAPI fausseHeure(LARGE_INTEGER* t) {
    if (g_apprendre) RtlCaptureStackBackTrace(1, 2, g_appels, nullptr);
    return t->QuadPart = g_avant + 20000, TRUE;
}
/// Une image du jeu, comme dans sa fonction de l'heure (1.0.2.1) : ce qu'elle vit, en secondes.
__declspec(noinline) static double imageDuJeu() {
    const float v = *std::min_element(g_sept, g_sept + 7);
    LARGE_INTEGER t;
    static const volatile cadence::HeureFn heure = &cadence::heure;  // un vrai appel : elle regarde d'où il vient
    heure(&t);
    const double passe = std::max(1.0 / 60, double(t.QuadPart - g_avant) / 1e7);
    g_avant = t.QuadPart;
    return std::max(double(g_plancher), passe * v);
}
struct Bilan { double vitesse = 0, pireImage = 0, brusque = 1, tours = 0; bool fini = false; };
using Passe = std::function<bool(long)>;
static Bilan filmer(double ips, int sous, float ouvert, const Passe& passe, FILE* trace = nullptr, int coupeA = -1) {
    constexpr int N = 150, DE = 5;
    film::g_r = {}, film::g_r.ips = ips, film::g_r.pose = 4, film::g_r.cote = 1, film::g_r.repos = 4, film::g_r.gardees = 2;
    if (sous) film::g_r.sous = film::g_r.expo = sous, film::g_r.ouvert = ouvert;
    film::g_ecrites = film::g_decidees = 0;
    auto p = std::make_unique<film::Passage>();
    p->chauffe = 60;
    for (int i = -60; i < N; i++) p->t.push_back(12 + (i < 0 ? -1 / ips + (i + 1) / 30.0 : i / ips));
    film::g_passage = std::move(p), film::g_i = 0, film::g_s = film::g_coupe = film::g_patience = 0, film::g_dette = 0, film::g_depuis = -1, film::g_pasDit = 1.0f / 60;
    if (sous) film::commencer();
    film::g_tourne = true;
    std::map<long, double> quand;
    double heure = 0, avant = -1;
    long tics = 0, tour = 0;
    Bilan b;
    for (; film::g_tourne && tour < 900000; tour++) {
        const double vecu = imageDuJeu();
        heure += vecu;
        if (trace) fprintf(trace, "%ld %.12g %.9g %.9g %.9g\n", tour, vecu, double(cadence::g_passe), double(g_sept[3]), double(cadence::g_pas));
        const bool filme = int(film::g_i) > 60 + DE && !film::g_coupe;
        if (filme && avant > 0) b.brusque = std::max({b.brusque, vecu / avant, avant / vecu});
        avant = filme ? vecu : -1;
        if (!passe(tour)) continue;
        tics++;
        float t = -1;
        if (coupeA >= 0 && int(film::g_i) == 60 + coupeA && !film::g_s && !film::g_coupe) film::couper();
        film::avancer(t, true, tics);
        if (trace) fprintf(trace, "  %.9g %zu %d %d\n", double(t), film::g_i, film::g_s, int(film::g_tic.garde));
        if (film::g_tic.dernier) quand[film::g_tic.image] = heure, film::g_ecrites = film::g_tic.image + 1;
    }
    b.fini = !film::g_tourne && quand.size() == N, b.tours = double(tour);
    if (!b.fini) return b;
    b.vitesse = (quand[N - 1] - quand[DE]) * ips / (N - 1 - DE);
    for (int i = DE + 1; i < N; i++) b.pireImage = std::max(b.pireImage, std::fabs((quand[i] - quand[i - 1]) * ips - 1));
    return b;
}
#ifndef AVANT
/// Quelle image du jeu est photographiée : le rang donné au passage du script, et celui que l'affichage en déduit deux images plus tard.
static double justesse(const Passe& passe, bool saute) {
    affichage::repartir(), affichage::g_patient = true, affichage::g_rang = saute ? [] { return trace::rangVivant(); } : [] { return trace::g_rang.load(); };
    affichage::Image image{};
    image.d3d = reinterpret_cast<ID3D12Resource*>(&image);
    affichage::Tag tag{};
    tag.image = &image, tag.genre = affichage::DECOR;
    cadence::g_secours = true, cadence::manquees();
    std::map<long, long> rangDe, photo;  // image du jeu -> rang donné ; rang -> image du jeu
    long bons = 0, tous = 0, norme = 0, vu = -1;
    for (long i = 0; i < 6000; i++) {
        imageDuJeu();
        if (i < 400 || passe(i)) {
            if (const long m = cadence::manquees(); saute) trace::sauter(m);
            rangDe[i] = trace::g_rang + 1, trace::g_rang++;
        }
        affichage::noter(&tag, 1, &image);
        if (i == 398) norme = affichage::g_n + affichage::g_decalage - rangDe[i];
        if (i < 400) continue;
        if (const long r = affichage::g_n - 2 + affichage::g_decalage - norme; r > vu) vu = r, photo[r] = i - 2;  // la première affichée sous ce rang est la bonne (ramasser)
    }
    for (const auto& [i, r] : rangDe) if (i > 1000 && i < 5990) tous++, bons += photo.count(r) && photo[r] == i;
    cadence::g_secours = false;
    return double(bons) / double(tous);
}
#endif
int main(int n, char** v) {
    cadence::g_case = &g_fausseCase, cadence::g_ralentis = g_sept, cadence::g_mini = &g_plancher, cadence::g_vraie = &fausseHeure, cadence::g_heure = &g_avant, cadence::g_frequence = 1e7;
    film::g_ouvert = true;
    imageDuJeu(), g_apprendre = false;
    cadence::mener(0.01f);
    for (void* la : g_appels) if (!cadence::g_images) cadence::g_retour = la, imageDuJeu();
    cadence::mener(-1);
    voir("la vraie fonction de l'heure répond", cadence::g_images > 0);
    const double cadences[] = {24, 30, 60, 144};
    struct Flou { const char* nom; int sous; float ouvert; };
    const Flou flous[] = {{"sans flou", 0, 1}, {"flou 180°", 16, 0.5f}, {"flou 360°", 32, 1}, {"flou 45°", 48, 0.125f}};
    if (n > 2) {
        FILE* f = fopen(v[2], "w");
        for (const Flou& x : flous) for (const double ips : cadences) for (const int coupe : {-1, 40}) filmer(ips, x.sous, x.ouvert, [](long) { return true; }, f, coupe);
        cadence::mener(-1);
        return fclose(f), 0;
    }
#ifndef AVANT
    static unsigned g_hasard;
    const auto hasard = [](int de) { return int((g_hasard = g_hasard * 1103515245 + 12345) >> 16 & 0x7FFF) % de; };
    static long g_prochain;
    struct Script { const char* nom; Passe passe; double image = 0.1; };
    const Script scripts[] = {{"toutes", [](long) { return true; }}, {"une sur 2", [](long i) { return i % 2 == 0; }}, {"une sur 3", [](long i) { return i % 3 == 0; }}, {"une sur 5", [](long i) { return i % 5 == 0; }},
                              {"six sur sept", [](long i) { return i % 7 != 0; }},
                              {"au hasard, de 1 à 6", [&](long i) { if (i < g_prochain) return false; g_prochain = i + 1 + hasard(6); return true; }, 0.5},
                              {"au hasard, avec des trous de 40", [&](long i) { if (i < g_prochain) return false; g_prochain = i + 1 + (hasard(60) ? hasard(3) : 40); return true; }, 1}};  // tout un trou tient dans une image de la vidéo : les suivantes le rendent
    for (const Script& s : scripts) {
        double loin = 0, image = 0, brusque = 0, sans = 0;
        bool fini = true;
        for (const Flou& x : flous)
            for (const double ips : cadences) {
                g_prochain = 0, g_hasard = 7;
                cadence::g_secours = true, cadence::g_rythme = 1;
                const Bilan b = filmer(ips, x.sous, x.ouvert, s.passe);
                cadence::mener(-1), cadence::g_secours = false;
                g_prochain = 0, g_hasard = 7;
                const Bilan avant = filmer(ips, x.sous, x.ouvert, s.passe);
                cadence::mener(-1);
                fini = fini && b.fini, loin = std::max(loin, std::fabs(b.vitesse - 1)), image = std::max(image, b.pireImage), brusque = std::max(brusque, b.brusque), sans = std::max(sans, avant.vitesse);
                if (n > 1) printf("      %-10s %3.0f : %.4f s par seconde, une image au pire à %4.1f %%, pas au pire x%.2f ; sans le partage %.3f\n", x.nom, ips, b.vitesse, b.pireImage * 100, b.brusque, avant.vitesse);
            }
        printf("-- le script passe : %s (sans le partage, jusqu'à %.2f fois trop vite)\n", s.nom, sans);
        if (&s != scripts) voir("sans le partage, le jeu allait trop vite", sans > 1.1);
        voir("la vidéo se finit", fini);
        voir("une seconde de jeu par seconde de vidéo", loin < 0.01, "au pire %.4f d'écart", loin);
        voir("le pas ne change jamais d'un coup", brusque < 1.3, "au pire %.2f fois", brusque);
        voir("chaque image vit à peu près le sien", image < s.image, "au pire %.0f %% d'écart", image * 100);
    }
    double loin = 0, brusque = 0;
    bool fini = true;
    for (const int tous : {400, 1500})
        for (const Flou& x : flous) {
            cadence::g_rythme = 1;
            const Bilan b = filmer(60, x.sous, x.ouvert, [&](long i) { const bool s = i / tous % 2; cadence::g_secours = s; return !s || i % 3 == 0; });
            cadence::mener(-1), cadence::g_secours = false;
            fini = fini && b.fini, loin = std::max(loin, std::fabs(b.vitesse - 1)), brusque = std::max(brusque, b.brusque);
        }
    printf("-- le mode de secours va et vient pendant l'export\n");
    voir("la vidéo se finit", fini), voir("une seconde de jeu par seconde de vidéo", loin < 0.02, "au pire %.4f d'écart", loin), voir("le pas ne change jamais d'un coup", brusque < 1.3, "au pire %.2f fois", brusque);
    printf("-- l'image photographiée est celle du passage\n");
    for (const Script& s : scripts) {
        g_prochain = 0, g_hasard = 7;
        const double sans = justesse(s.passe, false);
        g_prochain = 0, g_hasard = 7;
        const double avec = justesse(s.passe, true);
        voir(s.nom, avec > 0.999 && (&s == scripts || &s == scripts + 2 || sans < 0.9), "%.1f %% justes, %.1f %% sans compter les images manquées", avec * 100, sans * 100);
    }
    voir("après, le jeu retrouve ses réglages", g_sept[0] == 1 && g_sept[1] == 0.001f && g_plancher == 1.0f / 3000);
    printf(g_rates ? "%d RATES\n" : "tout va bien\n", g_rates);
#endif
    return g_rates != 0;
}
