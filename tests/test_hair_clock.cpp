// Les cheveux pendant la pause, les attentes et l'export (hair_clock.h, export_frames.h), sans le jeu.
#include "../core/recorder.h"
#include "../core/hair_clock.h"
#include "../core/export_frames.h"

#include <cstdio>
#include <set>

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

// Le jeu, pour une personne : sa vitesse, et l'à-coup qui la remet à zéro. +0x1C0 : sa place d'avant ; +0x1B4 : sa vitesse d'avant.
static float g_ici, g_coup;
static int g_calculs;
static uintptr_t __fastcall faux(uint8_t* p, void*, float brut, void*, void*) {
    float &s = *meches::lisse(p), &v = *reinterpret_cast<float*>(p + 0x1B4), &place = *reinterpret_cast<float*>(p + 0x1C0);
    s = lisser(s, brut);
    const float w = brut > 0 ? (g_ici - place) / brut : 0;
    const bool porte = p[0x205] & 2, coup = porte || (brut > 0 && std::abs(w - v) / brut > 5000);
    g_coup = porte ? 0 : std::abs(w - v), v = coup ? 0 : w, place = g_ici, p[0x205] = uint8_t(p[0x205] & ~2), g_calculs += s >= meches::NUL;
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
    {
        // Une autre heure choisie en pause : l'horloge du jeu remarche un peu pour son œil, pas pour eux.
        static uint8_t p[0x400], q[0x400];
        g_vraie = faux, g_editeur = true, g_arret = true, squelette::g_image = 100;
        const auto vivre = [&](uint8_t* x, int n, float dt) { g_calculs = 0; for (int i = 0; i < n; i++) squelette::g_image++, passe(x, nullptr, dt, nullptr, nullptr); return g_calculs; };
        vivre(p, 200, 1.7e-5f);
        g_oeilJusque = GetTickCount64() + 60000;
        int n = vivre(p, 300, 1 / 3000.0f);
        voir("une autre heure en pause : les cheveux restent figés", n == 0 && eblouis(GetTickCount64()), n);
        n = vivre(q, 300, 1 / 3000.0f);
        voir("quelqu'un qui apparaît à ce moment-là se pose quand même", n == POSER, n);
        g_arret = false, n = vivre(p, 30, NORMAL);
        voir("la lecture repart avant la fin : ils revivent aussitôt", n == 30 && !eblouis(GetTickCount64()), n);
        g_arret = true, g_oeilJusque = 0, n = vivre(p, 300, 1 / 3000.0f);
        voir("sans ça, ils bougeraient", n == 300, n);
        g_arret = false, g_editeur = false;
    }
    {
        // Ceux qui apparaissent alors que le temps est arrêté, et un saut dans le clip.
        static uint8_t p[6][0x400];
        g_vraie = faux, g_editeur = true, g_arret = true, squelette::g_image = 100;
        const auto calculs = [&](uint8_t* q, int n) { g_calculs = 0; for (int i = 0; i < n; i++) squelette::g_image++, passe(q, nullptr, 1.7e-5f, nullptr, nullptr); return g_calculs; };
        int n = calculs(p[0], 200);
        voir("quelqu'un apparaît pendant une pause : ses cheveux se posent, puis se figent", n == POSER, n);
        n = calculs(p[0], 200);
        voir("il reste là : plus rien", n == 0, n);
        squelette::g_image += ABSENT + 5, n = calculs(p[0], 200);
        voir("il revient après une absence : ils se posent encore", n == POSER, n);
        g_arret = false, cadence::g_tenus = true, cadence::g_corps = cadence::ARRET, n = calculs(p[0], 42);
        voir("une autre caméra à l'export : ceux déjà là restent figés", n == 0, n);
        n = calculs(p[1], 42);
        voir("et ceux qui n'y étaient pas se posent", n == POSER, n);
        g_sautA = GetTickCount64() - 5000, n = calculs(p[1], 42);
        voir("un autre passage du clip : ils se posent sur leur nouvelle place", n == POSER, n);
        cadence::g_corps = NORMAL, calculs(p[1], 6), cadence::g_corpsVecu = cadence::g_corpsVecu + 0.03, squelette::g_image += 2 * ABSENT, cadence::g_corps = cadence::ARRET, n = calculs(p[1], 42);
        voir("caché deux images du film par un poteau : rien de forcé", n <= 1, n);
        cadence::g_corpsVecu = cadence::g_corpsVecu + 1, squelette::g_image += 2 * ABSENT, n = calculs(p[1], 42);
        voir("parti une seconde du film : ils se posent", n == POSER, n);
        cadence::g_tenus = false;
        static uint8_t foule[6000][16];
        for (auto& q : foule) trouver(q, 0);
        squelette::g_image += OUBLIE + 1;
        int places = 0;
        for (int i = 0; i < 3000; i++) places += trouver(foule[i], 0) != nullptr;
        voir("les places de ceux qui sont partis resservent", places == 3000, places);
        g_editeur = false, n = calculs(p[3], 50);
        voir("en jeu, personne n'est posé de force", n == 0, n);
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
            squelette::g_image++;
            if (i % n == 0) if (const float x = meches::vecu(*meches::trouver(qui + n * 16, total), ici, total); x > NUL) v += double(x);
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
    // Avec le flou : les cheveux vivent tout le film, jamais par petits pas, et l'obturateur voit autant de gestes que de marches.
    for (const double vitesse : {1.0, 0.1})
    for (const double ips : {24.0, 30.0, 60.0, 144.0})
        for (const float ouvert : {0.5f, 1.0f}) {
            film::g_r = {}, film::g_r.ips = float(ips), film::g_r.cote = 2, film::g_r.sous = film::g_r.expo = 16, film::g_r.ouvert = ouvert;
            film::g_ecrites = film::g_decidees = 0;
            std::vector<double> t;
            for (int i = -60; i < 40; i++) t.push_back(12 + i / ips * vitesse);
            film::passage(std::move(t), 60);
            for (int i = 0; i < 5; i++) { float x = -1; film::avancer(x, false, 0); }
            voir("avec le flou : en attendant la scène, la pose est celle du passage", std::abs(film::g_geste - 12 + 60 / ips * vitesse) < 1e-6, film::g_geste);
            double vit = 0, court = 1, loin = 0, decale = 0, avant = -1, fini = 0;
            int photos = 0, n = 0;
            std::set<double> gestes;
            bool tous = true;
            double dernier = -1;
            size_t vus = 0;
            bool voyage = true;
            for (long tour = 0; film::g_tourne && tour < 200000; tour++) {
                float x = -1;
                film::avancer(x, tour % 50 > 2, tour);
                if (!film::g_tourne) break;
                if (const double a = cadence::g_corps; photos && a > NUL) vit += a, court = std::min(court, a), loin = std::max(loin, a);
                fini = double(x);
                if (!film::g_tic.garde) continue;
                voyage &= cadence::g_voyage;
                if (photos > 2) gestes.insert(film::g_geste), decale += film::g_geste - double(x), n++;
                if (film::g_tic.dernier) {
                    if (photos == 2) avant = double(x), vit = 0;
                    if (photos > 2) vus += gestes.size(), tous &= !gestes.count(dernier);
                    dernier = film::g_geste;
                    gestes.clear(), photos++, film::g_ecrites = film::g_tic.image + 1;
                    if (photos == 40) break;
                }
            }
            const double fait = fini - avant;
            printf("   vitesse %.1f, %.0f images/s, %.0f degrés : %.1f gestes par image, marches de %.1f à %.1f ms, décalage moyen %.2f ms\n", vitesse, ips, double(ouvert) * 360, double(vus) / 37, court * 1000, loin * 1000, n ? decale / n * 1000 : 0);
            voir("avec le flou : quarante images, et la personne voyage", photos == 40 && voyage, photos);
            voir("avec le flou : les cheveux vivent tout le film", std::abs(vit - fait) < 1.0 / 240 && fait > 36 / ips * vitesse, vit - fait);
            voir("avec le flou : chaque image a ses gestes", tous, double(vus));
            voir("avec le flou : jamais de petit pas", court >= std::min(film::ASSEZ, 0.9 / ips * vitesse) && loin < 0.0125, court);
        }
    film::passage({12, 12.0 + 1 / 60.0, 12.0 + 2 / 60.0}, 1);
    film::g_ouvert = false;
    float x = -1;
    film::avancer(x, true, 1);
    voir("export fermé au milieu : plus rien n'est tenu", cadence::g_corps < 0, double(cadence::g_corps));
    printf("%s\n", g_rates ? "DES RATÉS" : "tout est bon");
    return g_rates;
}
