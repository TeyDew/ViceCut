// L'export, image par image, sans jeu ni carte graphique : export_frames.h décide, un faux jeu avance du temps que export_clock.h lui donne. Entre deux images de la
// vidéo, le jeu doit avoir avancé d'exactement un pas du film ; chacune doit être prise à son instant, sous tous ses décalages, une seule fois.
#include "../core/export_frames.h"

#include <cstdio>
#include <map>
#include <set>
#include <tuple>

static int g_rates;
static void voir(const char* nom, bool oui, const char* f = "", double a = 0, double b = 0) {
    char t[200] = "";
    snprintf(t, sizeof t, f, a, b), g_rates += !oui;
    printf("%s %s%s%s\n", oui ? "ok  " : "RATE", nom, *t ? " : " : "", t);
}
static float g_sept[7] = {1, 0.001f, 1, 1, 1, 1, 1}, g_plancher = 1.0f / 3000;
static void* g_fausseCase;
static int eclats;           // images du jeu à vitesse normale pendant que l'œil est au maximum, hors mise en route
static bool avantPhoto;

struct Vue { double heure = -1, instant = 0; int prises = 0, fins = 0, decalages = 0; };
/// Fait tourner le faux jeu jusqu'au bout. SCRIPT : le script passe une image du jeu sur tant ; RETARD : la vidéo écrit tant d'images du jeu plus tard.
/// Le pas du jeu ne change jamais d'un coup pendant le film : les cheveux et les robes éclataient.
static double brusque;
static void suivre(const film::Passage& p) {
    static float avant = -1;
    const float a = cadence::g_pas;
    if (int(film::g_i) <= p.chauffe || a <= 0 || film::g_marches) avant = -1;
    else { if (avant > 0) brusque = std::max(brusque, double(std::max(a / avant, avant / a))); avant = a; }
}
static std::map<long, Vue> tourner(const std::vector<film::Passage>& l, int script, int retard, int coupeA, double& heure, bool& fini) {
    std::map<long, Vue> r;
    std::map<long, std::set<int>> d;
    std::vector<std::pair<long, long>> ecrits;
    long rang = 0, tics = 0;
    fini = true;
    for (const film::Passage& p : l) {
        film::g_passage = std::make_unique<film::Passage>(p), film::g_i = 0, film::g_s = film::g_coupe = film::g_patience = 0, film::g_tourne = true;
        long tour = 0;
        for (; film::g_tourne && tour < 400000; tour++, rang++) {
            // le jeu : le plus fort (le plus petit) de ses sept ralentis, et jamais moins que son plancher
            const float v = *std::min_element(g_sept, g_sept + 7);
            heure += std::max(double(g_plancher), double(cadence::g_passe) * double(v));
            tics += rang % script == 0;
            const size_t i = film::g_i;
            static bool haut;
            if (const bool x = film::g_coupe > 0 && cadence::g_pas > 0.0166f; x != haut) if (haut = x, x) eclats++, avantPhoto = film::g_vif;
            const int s = film::g_s;
            if (coupeA >= 0 && int(i) == p.chauffe + coupeA && s == 0 && !film::g_coupe) film::couper();
            float t = -1;
            const bool a = film::avancer(t, true, tics);
            suivre(p);
            while (!ecrits.empty() && ecrits.front().first <= rang) film::g_ecrites = ecrits.front().second, ecrits.erase(ecrits.begin());
            if (!a || !film::g_tourne || !film::g_tic.garde) continue;
            Vue& x = r[film::g_tic.image];
            if (x.heure < 0) x.heure = heure, x.instant = double(t);
            else if (std::fabs(x.instant - double(t)) > 1e-9) x.instant = -1;
            x.prises++, x.fins += film::g_tic.dernier;
            d[film::g_tic.image].insert(int(std::lround(film::g_tic.m[0] * 1000)) * 10000 + int(std::lround(film::g_tic.m[1] * 1000)));
            if (film::g_tic.dernier) ecrits.push_back({rang + retard, film::g_tic.image + 1});
        }
        fini = fini && tour < 400000;
    }
    for (auto& [i, x] : r) x.decalages = int(d[i].size());
    return r;
}

int main() {
    cadence::g_case = &g_fausseCase, cadence::g_ralentis = g_sept, cadence::g_mini = &g_plancher;
    film::g_ouvert = true;
    struct Cas { const char* nom; double ips; double vitesse; int pose, cote, repos, gardees, script, retard, coupe; };
    const Cas cas[] = {{"4K composée, 60 images par seconde", 60, 1, 2, 2, 2, 1, 1, 6, -1},      {"4K composée, qualité haute, 144", 144, 1, 4, 2, 2, 1, 2, 6, -1},
                       {"9:16 en neuf images, 24 (pas en deux fois)", 24, 1, 2, 3, 2, 1, 1, 6, -1}, {"1440p, 120, script lent", 120, 1, 2, 1, 4, 2, 4, 6, -1},
                       {"144 au dixième de la vitesse", 144, 0.1, 4, 2, 2, 1, 1, 6, -1},            {"30, dix fois plus vite", 30, 10, 2, 1, 4, 2, 1, 6, -1},
                       {"60, la vidéo prend du retard", 60, 1, 2, 1, 4, 2, 1, 90, -1},             {"60, un changement de plan", 60, 1, 2, 2, 2, 1, 1, 6, 20}};
    for (const Cas& c : cas) {
        printf("-- %s\n", c.nom);
        film::g_r.ips = c.ips, film::g_r.pose = c.pose, film::g_r.cote = c.cote, film::g_r.repos = c.repos, film::g_r.gardees = c.gardees;
        film::g_ecrites = film::g_decidees = 0, eclats = 0, avantPhoto = true;
        // deux morceaux qui se suivent dans le même clip : le second ne rejoue que le dernier instant du premier
        const double pas = c.vitesse / c.ips;
        film::Passage a, b;
        a.chauffe = 60, b.chauffe = 1, b.premiere = 40;
        for (int i = -60; i < 40; i++) a.t.push_back(12 + i * (i < 0 ? 1.0 / 30 : pas));
        for (int i = 39; i < 80; i++) b.t.push_back(12 + i * pas);
        double heure = 0, pire = 0, raccord = 0, faux = 0;
        bool fini = false;
        const auto r = tourner({a, b}, c.script, c.retard, c.coupe, heure, fini);
        int prises = 0, fins = 0, decalages = 0;
        for (const auto& [i, x] : r) {
            prises += x.prises == c.cote * c.cote * c.gardees, fins += x.fins == 1, decalages += x.decalages == c.cote * c.cote;
            faux = std::max(faux, std::fabs(x.instant - (12 + double(i) * pas)));
            // Le retard ou l'avance de l'horloge du jeu sur le film, depuis la troisième image ; un changement de plan la remet à zéro.
            static double de;
            if (i == 3 || (c.coupe >= 0 && (i % 40 == c.coupe || i % 40 == c.coupe + 1))) de = x.heure - double(i) * pas;
            if (double& ou = i >= 40 ? raccord : pire; i > 3) ou = std::max(ou, std::fabs(x.heure - double(i) * pas - de));
        }
        voir("quatre-vingts images, chacune une fois", fini && r.size() == 80 && fins == 80 && prises == 80, "%.0f, dont %.0f complètes", double(r.size()), prises);
        voir("tous les décalages", decalages == 80);
        voir("chacune à son instant", faux < 2e-6, "au pire %.7f s à côté", faux);
        // après une coupe, une image de plus pour l'œil ; arrêté, le temps avance encore d'un soixante-millième de seconde par image du jeu : ce que l'on attend en plus (vidéo, script, coupe) s'y ajoute
        voir("le jeu avance d'un pas du film", pire < std::max(0.004, pas / 3), "pas %.6f s, au pire %.7f s d'écart", pas, pire);
        if (c.coupe >= 0) voir("l'œil s'habitue une fois par coupe, et avant la photo", eclats == 2 && avantPhoto, "%.0f fois pour deux coupes", eclats);
        voir("au raccord de deux morceaux aussi", raccord < std::max(0.008, pas / 3), "au pire %.6f s d'écart", raccord);
    }
    // Avec le flou : chaque image est faite des bons instants, à pas réguliers, tous du même plan, et le jeu avance toujours d'un pas du film.
    struct Flou { const char* nom; double ips; int cote, sous, expo; float ouvert; int retard, coupe; };
    const Flou flous[] = {{"flou, 60, un peu plus d'une image", 60, 2, 16, 20, 1, 40, -1}, {"flou, 24, la moitié du temps", 24, 2, 20, 20, 0.5f, 60, -1}, {"flou, 144, trois images", 144, 2, 8, 24, 1, 30, -1},
                          {"flou, 60, la vidéo en retard", 60, 1, 8, 10, 1, 200, -1},     {"flou, 60, un changement de plan", 60, 2, 16, 20, 1, 40, 20}, {"flou, 24, changement de plan", 24, 1, 10, 10, 0.5f, 40, 20},
                          {"flou, 144, 180° en 64 instants", 144, 2, 64, 64, 0.5f, 100, -1},  {"flou, 144, 45° en 48 instants", 144, 2, 48, 48, 0.125f, 100, -1}, {"flou, 60, 5° en 12 instants", 60, 2, 12, 12, 0.0139f, 60, -1},
                          {"flou, 60, 350° en 24 instants", 60, 2, 24, 24, 0.9722f, 60, -1}, {"flou, un clip dix fois plus vite, 24, 180°", 2.4, 2, 8, 8, 0.5f, 40, -1}, {"flou, un clip quatre fois plus vite, 24, 180°", 6, 2, 16, 16, 0.5f, 40, -1}};
    for (const bool tenus : {false, true}) for (const Flou& c : flous) {
        cadence::g_tenable = tenus;
        printf("-- %s%s\n", c.nom, tenus ? ", les cheveux à part" : "");
        film::g_r = {}, film::g_r.ips = c.ips, film::g_r.cote = c.cote, film::g_r.sous = c.sous, film::g_r.expo = c.expo, film::g_r.ouvert = c.ouvert;
        film::g_ecrites = film::g_decidees = 0;
        const double pas = 1 / c.ips;
        film::Passage a, b;
        a.chauffe = 60, b.chauffe = 1, b.premiere = 40;
        for (int i = -60; i < 40; i++) a.t.push_back(12 + (i < 0 ? -pas + (i + 1) / 30.0 : i * pas));
        for (int i = 39; i < 80; i++) b.t.push_back(12 + i * pas);
        struct Im { std::vector<double> t; std::set<long> plans; int fins = 0; double heure = 0; };
        std::map<long, Im> r;
        std::vector<std::pair<long, long>> ecrits;
        long rang = 0, tics = 0;
        double heure = 0, avantT = -1, avantH = 0, pire = 0;
        bool coupe = false;
        const double vecu0 = cadence::g_corpsVecu;
        long utiles = 0;
        for (const film::Passage* p : {&a, &b}) {
            film::g_passage = std::make_unique<film::Passage>(*p), film::g_i = 0, film::g_s = film::g_patience = 0, film::commencer(), film::g_tourne = true;
            for (long tour = 0; film::g_tourne && tour < 400000; tour++, rang++) {
                heure += std::max(double(g_plancher), double(cadence::g_passe) * double(*std::min_element(g_sept, g_sept + 7)));
                tics++;
                utiles += p == &b;
                float t = -1;
                film::avancer(t, true, tics);
                suivre(*p);
                if (!film::g_tourne) break;
                // au tiers de l'image 20, la vue saute
                if (c.coupe >= 0 && !coupe && film::g_tic.image == c.coupe && film::g_tic.garde && film::g_tic.age <= c.sous * 2 / 3) coupe = true, film::couper(), avantT = -1;
                while (!ecrits.empty() && ecrits.front().first <= rang) film::g_ecrites = ecrits.front().second, ecrits.erase(ecrits.begin());
                const film::Tic x = film::g_tic;
                if (!x.garde) continue;
                const double la = film::g_ici;
                if (x.image > 2 && avantT < 0) avantT = la, avantH = heure;
                if (avantT >= 0) pire = std::max(pire, std::fabs((heure - avantH) - (la - avantT)));
                for (int q = 0; q < film::g_r.ouvertes() && x.age + q * c.sous < c.expo; q++) {
                    Im& m = r[x.image + q];
                    if (!m.plans.empty() && !m.plans.count(x.plan)) m = {};
                    m.t.push_back(la), m.plans.insert(x.plan);
                }
                if (x.dernier) r[x.image].fins++, r[x.image].heure = heure, ecrits.push_back({rang + c.retard, x.image + 1});
            }
        }
        int bons = 0, fins = 0, reguliers = 0;
        for (long i = 0; i < 80; i++) {
            const Im& m = r[i];
            fins += m.fins == 1;
            const double T = 12 + double(i) * pas, duree = c.expo < c.sous + 1 ? pas * double(c.ouvert) : pas * c.expo / c.sous;
            const bool pres = i < 3 || (c.coupe >= 0 && i >= c.coupe && i < c.coupe + 4);  // au début d'un plan, l'obturateur n'a pas été ouvert aussi longtemps
            bons += !m.t.empty() && std::fabs(m.t.back() - T) < 2e-6 && m.t.front() > T - duree - 1e-6 && (pres ? int(m.t.size()) >= c.sous : int(m.t.size()) == c.expo);
            double e = 0;
            for (size_t j = 2; j < m.t.size(); j++) e = std::max(e, std::fabs((m.t[j] - m.t[j - 1]) - (m.t[j - 1] - m.t[j - 2])));
            reguliers += pres || e < 2e-6;
        }
        voir("quatre-vingts images, chacune finie une fois", fins == 80, "%.0f", fins);
        voir("chacune faite des instants où l'obturateur est ouvert", bons == 80, "%.0f", bons);
        voir("à pas réguliers", reguliers == 80, "%.0f", reguliers);
        voir("le jeu avance du même temps que le film", pire < (c.retard > 100 ? 0.25 : c.ouvert < 0.4f ? pas : 12 * pas / c.sous), "au pire %.6f s", pire);
        if (c.coupe >= 0) voir("la vue a sauté", coupe);
        const double vecu = cadence::g_corpsVecu - vecu0;
        if (tenus && c.coupe < 0) {
            voir("les cheveux vivent le temps du film", std::fabs(vecu - 79 * pas) < 3 * pas + 0.02, "%.4f s pour %.4f", vecu, 79 * pas);
            if (c.ouvert < 0.999f && c.retard <= 100) voir("l'obturateur fermé passe en quelques images", double(utiles) / 41 < c.sous + film::sautsVite((1 - double(c.ouvert)) * pas, double(c.ouvert) * pas / c.sous) + 0.9, "%.1f images du jeu par image", double(utiles) / 41);
        }
    }
    cadence::g_tenable = false;
    // La scène n'est pas prête une image sur trois : le temps du film attend là où il est. Il avançait puis revenait, et toutes les fumées repartaient de zéro.
    for (const int sous : {0, 16}) {
        printf("-- attendre au milieu%s\n", sous ? ", avec le flou" : "");
        film::g_r = {}, film::g_r.ips = 60, film::g_r.cote = 2;
        if (sous) film::g_r.sous = sous, film::g_r.expo = 20, film::g_r.ouvert = 1;
        film::g_ecrites = film::g_decidees = 0;
        film::Passage p;
        p.chauffe = 30;
        for (int i = -30; i < 20; i++) p.t.push_back(12 + (i < 0 ? -1 / 60.0 + (i + 1) / 30.0 : i / 60.0));
        film::g_passage = std::make_unique<film::Passage>(p), film::g_i = 0, film::g_s = film::g_patience = 0, film::commencer(), film::g_tourne = true;
        float avant = -1;
        double recul = 0;
        long attentes = 0;
        for (long tour = 0; film::g_tourne && tour < 100000; tour++) {
            const bool pret = tour % 3 != 1;
            float t = -1;
            film::avancer(t, pret, tour);
            suivre(p);
            if (!film::g_tourne) break;
            if (!pret) attentes++;
            if (film::g_tic.dernier) film::g_ecrites = film::g_tic.image + 1;
            recul = std::max(recul, double(avant - t)), avant = t;
        }
        voir("elle va au bout", !film::g_tourne && attentes > 20, "%.0f attentes", attentes);
        voir("le film ne recule jamais", recul < 1e-5, "au pire %.5f s", recul);
    }
    // Un deuxième passage, plus court, et la vue saute avant sa première image : il se jouait depuis la dernière du passage d'avant, donc pas du tout.
    {
        film::g_r = {}, film::g_r.ips = 120, film::g_r.cote = 2, film::g_r.sous = 12, film::g_r.expo = 40, film::g_r.ouvert = 1, film::g_r.pose = 2;
        film::g_ecrites = film::g_decidees = 0;
        std::set<long> vues;
        for (const int n : {40, 20}) {
            std::vector<double> t;
            for (int i = -30; i < n; i++) t.push_back(12 + n + (i < 0 ? -1 / 120.0 + (i + 1) / 30.0 : i / 120.0));
            film::passage(std::move(t), 30), film::couper();
            for (long tour = 0; film::g_tourne && tour < 100000; tour++) {
                float x = -1;
                film::avancer(x, true, tour);
                if (film::g_tourne && film::g_tic.dernier) vues.insert(film::g_tic.image), film::g_ecrites = film::g_tic.image + 1;
            }
        }
        voir("un deuxième passage joue toutes ses images, même si la vue saute avant", vues.size() == 60, "%.0f sur 60", double(vues.size()));
    }
    // Une autre caméra prend l'image, à tous les moments possibles. Le jeu ne le dit qu'à l'image suivante. La vidéo doit être la même que sans elle : mêmes instants,
    // mêmes décalages, même nombre, aucun pris par l'autre caméra, et le temps ne recule pas.
    for (const int sous : {0, 16}) {
        printf("-- une autre caméra prend l'image%s\n", sous ? ", avec le flou" : "");
        static ULONGLONG heure;
        film::g_montre = [] { return heure; };
        struct Fin { std::vector<std::tuple<long, int, double, float, float, long>> l; bool finie = false; double recul = 0; long tours = 0, autres = 0; int poses = 1 << 30; };
        const auto jouer = [&](auto&& prise, int coupeA, int ms, bool tot = false) {
            Fin r;
            film::g_r = {}, film::g_r.ips = 60, film::g_r.cote = 2;
            if (sous) film::g_r.sous = sous, film::g_r.expo = 20, film::g_r.ouvert = 1;
            film::g_ecrites = film::g_decidees = 0, film::g_rate = false, film::g_erreur.clear(), film::g_reprises = 0, film::g_rangDonne = film::g_rangPris = -1;
            long rang = 0;
            bool autre = false;
            double avant = -1, montres[2]{};
            const long plan0 = film::g_plan;
            for (const int morceau : {0, 1}) {
                std::vector<double> t;
                if (!morceau) for (int i = -40; i < 12; i++) t.push_back(12 + (i < 0 ? -1 / 60.0 + (i + 1) / 30.0 : i / 60.0));
                else for (int i = 11; i < 20; i++) t.push_back(12 + i / 60.0);
                film::passage(std::move(t), morceau ? 1 : 40);
                for (long tour = 0; film::g_tourne && !film::g_rate && tour < 60000; tour++, rang++, heure += ULONGLONG(ms)) {
                    // l'affichage prend l'image R quand le jeu a fini R + 1
                    float x = -1;
                    film::avancer(x, true, rang, !autre);
                    if (!film::g_tourne || film::g_rate) break;
                    if (coupeA >= 0 && film::g_tic.image == coupeA && film::g_s == (sous ? 3 : 1) && !film::g_coupe) film::couper();
                    film::retenir(rang), montres[rang % 2] = double(x);
                    // sans flou : depuis combien d'images la vue était déjà décalée comme celle que l'on garde
                    static float mx, my;
                    static int depuis;
                    depuis = !autre && film::g_tic.m[0] == mx && film::g_tic.m[1] == my ? depuis + 1 : 0, mx = film::g_tic.m[0], my = film::g_tic.m[1];
                    if (!sous && film::g_tic.garde) r.poses = std::min(r.poses, depuis);
                    r.recul = std::max(r.recul, avant - double(x)), avant = double(x), r.tours++;
                    if (tot) autre = prise(rang, x);  // l'affichage la prend avant que le jeu ait pu vérifier
                    const long prend = rang - !tot;
                    if (const film::Tic& q = film::g_tics[size_t(prend + film::NT) % film::NT]; prend >= 0 && q.rang == prend) {
                        film::g_rangPris = q.rang;
                        if (q.garde) r.l.push_back({q.image, q.age, montres[size_t(prend) % 2], q.m[0], q.m[1], sous ? q.plan - plan0 : 0}), r.autres += autre && !tot;
                        if (q.dernier) film::g_ecrites = q.image + 1;
                    }
                    if (!tot) autre = prise(rang, x);
                }
            }
            return r.finie = !film::g_tourne && !film::g_rate, r;
        };
        for (const int coupe : {-1, 5}) {
            const Fin juste = jouer([](long, float) { return false; }, coupe, 16);
            voir(coupe < 0 ? "sans elle, rien n'attend" : "pareil avec un changement de plan", juste.finie && !film::g_reprises, "%.0f images du jeu", double(juste.tours));
            int poses = 1 << 30;
            long faux = 0, pareils = 0, autres = 0, essais = 0, plus = 0;
            double recul = 0;
            for (long a = 0; a < juste.tours; a++)
                for (const int n : {1, 2, 9}) {
                    const Fin f = jouer([&](long r, float) { return r >= a && r < a + n; }, coupe, 16);
                    essais++, faux += !f.finie, pareils += f.l == juste.l, autres += f.autres, poses = std::min(poses, f.poses), recul = std::max(recul, f.recul), plus = std::max(plus, f.tours - juste.tours);
                }
            voir("à n'importe quelle image, la vidéo est la même", pareils == essais && !faux, "%.0f essais, %.0f pareils", double(essais), double(pareils));
            voir("aucune image de l'autre caméra", !autres, "%.0f", double(autres));
            voir("le temps ne recule jamais", recul < 1e-5, "au pire %.7f s", recul);
            if (!sous) voir("la vue se pose aussi longtemps avant chaque prise", poses >= juste.poses, "%.0f images, %.0f sans elle", double(poses), double(juste.poses));
            voir("et l'attente reste courte", plus < 300, "au pire %.0f images du jeu", double(plus));
        }
        long silences = 0, arrets = 0;
        const Fin entiere = jouer([](long, float) { return false; }, -1, 16, true);
        for (long a = 0; a < entiere.tours; a++) {
            const Fin f = jouer([&](long r, float) { return r == a; }, -1, 16, true);
            arrets += film::g_rate, silences += !film::g_rate && f.l != entiere.l;
        }
        voir("ramassée avant la vérification : l'export s'arrête, jamais en silence", entiere.finie && arrets && !silences, "%.0f arrêts, %.0f en silence", double(arrets), double(silences));
        const Fin jamais = jouer([](long r, float) { return r > 150; }, -1, 16);
        voir("elle ne revient pas : l'export s'arrête", film::g_rate && film::g_erreur == film::PRISE && !jamais.finie && !jamais.autres, "après %.0f images du jeu", double(jamais.tours - 151));
        const Fin lente = jouer([](long r, float) { return r > 150; }, -1, 150);
        voir("pas avant soixante images, même quand le jeu rame", film::g_rate && lente.tours - 151 >= 60 && !lente.autres, "%.0f", double(lente.tours - 151));
        const Fin clignote = jouer([](long r, float) { return r > 150 && r % 2; }, -1, 16);
        voir("elle clignote : il s'arrête aussi", film::g_rate && !clignote.autres, "après %.0f images du jeu", double(clignote.tours - 151));
        film::g_rate = false, film::g_erreur.clear(), film::g_montre = [] { return ULONGLONG(GetTickCount64()); };
    }
    voir("le pas du jeu ne change jamais d'un coup", brusque > 1 && brusque < 1.6, "au pire %.2f fois", brusque);
    cadence::mener(-1);
    voir("après, le jeu retrouve ses réglages", g_sept[0] == 1 && g_sept[1] == 0.001f && g_plancher == 1.0f / 3000);
    printf(g_rates ? "%d RATES\n" : "tout va bien\n", g_rates);
    return g_rates != 0;
}
