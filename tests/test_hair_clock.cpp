// Les cheveux pendant la pause, les attentes et l'export (hair_clock.h, export_frames.h), sans le jeu.
#include "../core/recorder.h"
#include "../core/hair_clock.h"
#include "../core/export_frames.h"

#include <cstdio>

static int g_rates;
static void voir(const char* nom, bool oui, double x = 0) { g_rates += !oui, printf("%s %s : %.5f\n", oui ? "ok  " : "RATE", nom, x); }
// Le lissage du jeu, tel que lu dans son code.
static float lisser(float s, float brut) {
    if (s <= 0) return std::min(brut, 0.05f);
    const float x = 1 - std::min(brut, s) / std::max(brut, s);
    return std::min(0.05f, s + (brut - s) * std::exp(3.5f * std::clamp(x, 0.0f, 1.0f) - 3.5f));
}
static float g_heure = 1, g_sept[7] = {1, 1, 1, 1, 1, 1, 1}, g_plancher = 0.0003f;
static void* g_fausseCase;

// Le jeu, pour une personne : sa vitesse, et l'à-coup qui remet tout à zéro à l'image suivante. +0x1C0 : sa place d'avant ; +0x1B4 : sa vitesse d'avant.
static float g_ici, g_coup;
static uintptr_t __fastcall faux(uint8_t* p, void*, float brut, void*, void*) {
    float &s = *meches::lisse(p), &v = *reinterpret_cast<float*>(p + 0x1B4), &place = *reinterpret_cast<float*>(p + 0x1C0);
    if (p[0x205] & 2) s = 0, v = 0, p[0x205] = uint8_t(p[0x205] & ~2);
    s = lisser(s, brut);
    const float w = brut > 0 ? (g_ici - place) / brut : 0;
    if (brut > 0 && std::abs(w - v) / brut > 5000) p[0x205] |= 2;
    g_coup = std::abs(w - v), v = w, place = g_ici;
    return 0;
}

int main() {
    using namespace meches;
    {
        static uint8_t p[0x400];
        g_vraie = faux;
        const auto court = [&](float dt, bool bouge) { if (bouge) g_ici += 4 * NORMAL; passe(p, nullptr, dt, nullptr, nullptr); };
        for (int i = 0; i < 30; i++) court(NORMAL, true);
        double pire = 0;
        for (int fois = 0; fois < 4; fois++) {
            for (int i = 0; i < 180; i++) court(1.7e-5f, false);
            for (int i = 0; i < 30; i++) court(NORMAL, true), pire = std::max(pire, double(g_coup));
        }
        voir("quatre pauses en pleine course : aucune secousse à la reprise (m/s)", pire < 0.01, pire);
        g_coupe = true;
        for (int i = 0; i < 180; i++) court(1.7e-5f, false);
        court(NORMAL, true);
        voir("sans la correction, le même faux jeu en donne une", g_coup > 1, double(g_coup));
        g_coupe = false;
    }
    float s = NORMAL;
    const auto image = [&](float dt, float film = -1, bool retombe = false) { const Pas p = decider(dt, s, film, retombe); return s = lisser(p.oublier ? 0 : s, p.donne); };
    bool sien = true;
    for (int i = 0; i < 200; i++) { const float dt = i % 3 ? 0.01f : 0.033f; const Pas p = decider(dt, s, -1, false); sien &= !p.oublier && p.donne == dt, s = lisser(s, dt); }
    voir("en jeu, rien n'est touché", sien);
    sien = true;
    for (const float r : {0.1f, 0.25f, 0.5f}) sien &= !decider(NORMAL * r, NORMAL * r, -1, false).oublier;
    voir("ni au ralenti", sien);
    voir("pause : plus aucun calcul dès la première image", image(1.7e-5f) < NUL, double(s));
    bool gele = true;
    for (int i = 0; i < 180; i++) gele &= image(1.7e-5f) < NUL;
    voir("et pendant toute la pause", gele);
    voir("reprise : le vrai pas dès la première image", std::abs(image(NORMAL) - NORMAL) < 1e-6f, double(s));
    image(1.7e-5f);
    voir("un saut à l'arrêt : ils retombent au pas normal", std::abs(image(1.7e-5f, -1, true) - NORMAL) < 1e-6f, double(s));
    voir("puis se figent", image(1.7e-5f) < NUL, double(s));

    cadence::g_case = &g_fausseCase, cadence::g_ralentis = g_sept, cadence::g_mini = &g_plancher, cadence::g_tenable = true;
    film::g_ouvert = true;
    for (const double ips : {24.0, 30.0, 50.0, 60.0, 120.0})
        for (const int attente : {0, 7})
            for (const double vitesse : {1.0, 0.25}) {
                film::g_r = {}, film::g_r.ips = float(ips), film::g_r.cote = 2;
                film::g_ecrites = film::g_decidees = 0;
                std::vector<double> t;
                for (int i = -60; i < int(ips); i++) t.push_back(12 + (i < 0 ? (i + 1) / 60.0 - vitesse / ips : i * vitesse / ips));
                film::passage(std::move(t), 60);
                double vecu = 0, corps = 0, vu = -1, court = 1, longue = 0, ecart = 0;
                int calculs = 0, sans = 0, photos = 0, plus = 0;
                long tour = 0;
                float pas = cadence::ARRET;  // ce que le jeu vit à cette image : donné à l'image d'avant
                for (; film::g_tourne && tour < 200000; tour++) {
                    float x = -1;
                    const bool pret = !attente || tour % 97 >= attente;
                    film::avancer(x, pret, tour);
                    if (!film::g_tourne) break;
                    const bool film_ = int(film::g_i) >= 60 && cadence::g_corps >= 0;
                    const double d = vu < 0 ? 0 : double(x) - vu;
                    vu = double(x);
                    if (film_) {
                        const float c = image(pas, cadence::g_corps);
                        corps += d;
                        if (c >= NUL) vecu += double(c), calculs++, court = std::min(court, double(c)), longue = std::max(longue, double(c)), sans += d < 1e-7;
                        else plus += d > 1e-4;
                        if (d > 1e-4 && pret) ecart = std::max(ecart, std::abs(double(pas) - d));
                    }
                    pas = float(cadence::g_pas);
                    if (film::g_tic.dernier) photos++, film::g_ecrites = film::g_tic.image + 1;
                }
                char n[160];
                snprintf(n, sizeof n, "export à %.0f i/s, vitesse %.2f%s : %d images, pas de %.4f à %.4f, %d calculs, %d de trop, %d manqués, le jeu à %.5f près", ips, vitesse, attente ? ", avec des attentes" : "", photos, court, longue, calculs, sans, plus, ecart);
                voir(n, !film::g_tourne && photos == int(ips) && std::abs(vecu - corps) < 0.002 && !sans && !plus && longue < 0.0235 && ecart < 0.0006, vecu - corps);
            }
    // Au loin, le jeu n'anime les gens qu'une image sur tant.
    for (const int n : {1, 2, 3, 6}) {
        static int qui[256];
        double v = 0, total = 5;
        for (int i = 0; i < 720; i++) {
            const float ici = i % 12 == 1 ? NORMAL : cadence::ARRET;
            if (i % 12 == 1) total += double(NORMAL);
            if (i % n == 0) if (const float x = meches::vecu(qui + n * 16, ici, total); x > NUL) v += double(x);
        }
        voir("quelqu'un animé une image sur quelques-unes vit tout le film", std::abs(v - (total - 5)) < 0.018, v);
    }
    // Une autre caméra au milieu d'une course, sans saut dans le temps : ils gardent leur élan.
    film::g_r = {}, film::g_r.ips = 60, film::g_r.cote = 2, film::g_ecrites = film::g_decidees = 0;
    {
        std::vector<double> t;
        for (int i = -60; i < 30; i++) t.push_back(12 + i / 60.0);
        film::passage(std::move(t), 60);
        double trop = 0, vu = -1;
        int photos = 0;
        for (long tour = 0; film::g_tourne && tour < 100000; tour++) {
            static bool coupe;
            if (int(film::g_i) == 75 && !film::g_s && !coupe) coupe = true, film::couper();
            float x = -1;
            film::avancer(x, true, tour);
            if (cadence::g_corps > NUL && vu >= 0) trop += double(cadence::g_corps) - (double(x) - vu);
            vu = double(x);
            if (film::g_tic.dernier) photos++, film::g_ecrites = film::g_tic.image + 1;
        }
        voir("une autre caméra : rien vécu en trop", photos == 30 && std::abs(trop) < 0.001, trop);
    }
    film::passage({12, 12.0 + 1 / 60.0, 12.0 + 2 / 60.0}, 1);
    film::g_ouvert = false;
    float x = -1;
    film::avancer(x, true, 1);
    voir("export fermé au milieu : plus rien n'est tenu", cadence::g_corps < 0, double(cadence::g_corps));
    printf("%s\n", g_rates ? "DES RATÉS" : "tout est bon");
    return g_rates;
}
