// Une autre caméra prend l'image pendant un export : le film attend sur le même instant. Le feu, lui, doit continuer d'être tenu par le jeu, sans vieillir, et finir
// au même âge que sans elle.
#include "../core/export_frames.h"
#define main essais_du_feu
#include "test_vfx_touch.cpp"
#undef main

struct Resultat { float age = -1, vieilli = 0; bool meme = false, fini = false; int coupures = 0; long tours = 0, images = 0, fausses = 0; };
static float g_sept[7] = {1, 0.001f, 1, 1, 1, 1, 1}, g_plancher = 1.0f / 3000;
static Resultat filmer(int sous, long de, long n) {
    Resultat r;
    Feu f;
    f.rattraper(10.6f);
    const float a0 = age(f.v.p.e);
    const int rang0 = f.v.p.rang;
    film::g_r = {}, film::g_r.ips = 60, film::g_r.cote = 2;
    if (sous) film::g_r.sous = sous, film::g_r.expo = 20, film::g_r.ouvert = 1;
    film::g_ecrites = film::g_decidees = 0, film::g_rate = false, film::g_reprises = 0, film::g_rangDonne = film::g_rangPris = -1;
    std::vector<double> t;
    for (int i = -40; i < 20; i++) t.push_back(12 + (i < 0 ? -1 / 60.0 + (i + 1) / 30.0 : i / 60.0));
    film::passage(std::move(t), 40);
    bool prise = false;
    for (long tour = 0; film::g_tourne && !film::g_rate && tour < 60000; tour++) {
        float x = -1;
        film::avancer(x, true, tour, !prise);
        if (!film::g_tourne) break;
        film::retenir(tour);
        if (tour) if (const film::Tic& q = film::g_tics[size_t(tour + film::NT - 1) % film::NT]; q.rang == tour - 1) film::g_rangPris = q.rang, r.images += q.dernier, r.fausses += prise && q.garde, film::g_ecrites = q.dernier ? q.image + 1 : long(film::g_ecrites);
        const float a = f.v.p.e ? age(f.v.p.e) : -1, te = f.v.te;
        f.image(x);
        if (prise && f.v.p.e && f.v.te == te) r.vieilli = std::max(r.vieilli, age(f.v.p.e) - a);
        prise = tour >= de && tour < de + n;
        r.tours++;
    }
    if (const film::Tic& q = film::g_tics[size_t(film::g_rangDonne) % film::NT]; film::g_rangPris < film::g_rangDonne) r.images += q.dernier;
    r.fini = !film::g_tourne && !film::g_rate, r.coupures = extinctions + relances + lancers, r.meme = f.v.p.rang == rang0;
    return r.age = f.v.p.e ? age(f.v.p.e) - a0 : -1, r;
}
int main() {
    static void* fausse;
    cadence::g_case = &fausse, cadence::g_ralentis = g_sept, cadence::g_mini = &g_plancher, film::g_ouvert = true;
    const int feu = essais_du_feu();
    for (const int sous : {0, 16, 64}) {
        const Resultat juste = filmer(sous, 1 << 30, 0);
        int bons = 0, essais = 0;
        float ecart = 0, vieilli = 0;
        for (long de = 0; de < juste.tours; de += 3)
            for (const long n : {1L, 9L, 120L}) {
                const Resultat x = filmer(sous, de, n);
                essais++, bons += x.fini && !x.coupures && x.meme && x.images == juste.images && !x.fausses && film::g_reprises == 1;
                ecart = std::max(ecart, std::fabs(x.age - juste.age)), vieilli = std::max(vieilli, x.vieilli);
            }
        printf("      %d instants : %d essais, %d bons, au pire %.6f s d'âge d'écart, %.6f s vieilli en attendant\n", sous, essais, bons, double(ecart), double(vieilli));
        verifier(juste.fini && !juste.coupures && juste.images == 20, "sans elle, le feu brûle d'une traite");
        verifier(bons == essais, "avec elle, l'instant est refait, et le feu n'est ni éteint ni relancé");
        verifier(ecart < 0.002f && vieilli < 1e-6f, "et il finit au même âge");
    }
    cadence::mener(-1);
    printf(rates ? "%d ECHECS\n" : "tout va bien\n", rates);
    return rates + feu != 0;
}
