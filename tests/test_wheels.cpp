// Une roue tourne régulièrement même si le jeu sautait des images pendant l'enregistrement (playback.h : compterTours), hors du jeu.
// Seul : une voiture inventée. Avec « <dossier des prises> <prise> » : les voitures d'une vraie prise, avant et après.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
struct Allure { float vitesse = 0, median = 0, pire = 0, ecart = 0; };  // rad/s ; à-coups d'une pose à la suivante, en part de la vitesse
static Allure mesurer(const Prise& P, Piste& p, const Roue& r, bool recaler) {
    std::vector<Os> v, w;
    std::vector<float> vit, sauts;
    Allure m;
    for (size_t i = 0; i < p.poses.size(); i++) {
        w = v, deballer(P, p, int(i), v);
        if (!i || w.size() != v.size() || r.os >= int(v.size()) || !v[size_t(r.os)].la || !w[size_t(r.os)].la) continue;
        float reste[4];
        const float dt = p.poses[i].t - p.poses[i - 1].t, a = roule(w[size_t(r.os)].q, v[size_t(r.os)].q, reste) + r.tours[i - 1] * TOUR + (recaler ? r.recale[i] - r.recale[i - 1] : 0);
        if (dt < 0.12f && std::fabs(a) > 0.3f) vit.push_back(std::fabs(a / dt)), m.vitesse += vit.back();
        m.ecart = std::max(m.ecart, std::fabs(r.recale[i]));
    }
    if (vit.size() < 40) return {};
    m.vitesse /= float(vit.size());
    for (size_t i = 1; i < vit.size(); i++) sauts.push_back(std::fabs(vit[i] - vit[i - 1]) / m.vitesse);
    std::sort(sauts.begin(), sauts.end());
    m.median = sauts[sauts.size() / 2], m.pire = sauts[sauts.size() * 95 / 100];
    return m;
}
static void poser(Prise& P, Piste& p, float t, float angle) {
    Os o{};
    o.la = true, o.q[0] = std::sin(angle / 2), o.q[3] = std::cos(angle / 2);
    const squelette::OsCourt c = squelette::serrer(o);
    const uint16_t taille = 10 + sizeof c, un = 1;
    const size_t d = P.o.size() + 2;
    P.o.resize(d + taille, 0);
    memcpy(&P.o[d - 2], &taille, 2), memcpy(&P.o[d + 4], &un, 2), P.o[d + 9] = 1, memcpy(&P.o[d + 10], &c, sizeof c);
    p.poses.push_back({t, uint32_t(d), true, 0});
}
/// Puis elle patine : deux fois l'allure de la route, soit plus d'un demi-tour par image.
static float g_depuis;
static void patiner(Prise& P, Piste& p, float& t) {
    float angle = -28 * t / 0.33f;
    g_depuis = t;
    for (int i = 0; i < 200; i++) {
        const float vite = -28 / 0.33f * (1 + std::min(1.f, i / 40.f));
        const float pas = 0.0195f + (i % 7 == 3 ? 0.004f : 0);
        t += pas, P.images.push_back(t);
        Cle c{t, {}, {}};
        c.p[1] = 28 * t, p.cles.push_back(c), poser(P, p, t, angle), angle += vite * pas;
    }
    P.duree = p.fin = t;
}
int main(int n, char** a) {
    SetConsoleOutputCP(65001);
    if (n > 2) {
        std::string raison;
        const std::string d = a[1];
        auto P = charger(std::wstring(d.begin(), d.end()), a[2], raison);
        if (!P) return printf("illisible : %s\n", raison.c_str()), 1;
        for (Piste& p : P->pistes)
            for (const Roue& r : p.roues)
                if (const Allure x = mesurer(*P, p, r, false), y = mesurer(*P, p, r, true); x.vitesse && y.vitesse)
                    printf("piste %u os %d, %zu poses, %.0f rad/s : à-coups %.3f -> %.3f, 95 %% %.3f -> %.3f ; recalée de %.2f au plus\n", p.id, r.os, p.poses.size(), y.vitesse, x.median, y.median, x.pire, y.pire, y.ecart);
        if (n > 4)  // <piste> <os> : pose par pose
            for (Piste& p : P->pistes)
                for (const Roue& r : p.roues)
                    if (p.id == uint32_t(atoi(a[3])) && r.os == atoi(a[4])) {
                        std::vector<Os> v, w;
                        for (size_t i = 0; i < p.poses.size(); i++) {
                            w = v, deballer(*P, p, int(i), v);
                            if (!i || w.size() != v.size()) continue;
                            float reste[4];
                            const float dt = p.poses[i].t - p.poses[i - 1].t, vu = roule(w[size_t(r.os)].q, v[size_t(r.os)].q, reste), t = vu + r.tours[i - 1] * TOUR;
                            printf("%.4f dt %.4f vu %+.3f tours %+d brut %+.1f recalé %+.1f\n", p.poses[i - 1].t, dt, vu, r.tours[i - 1], t / dt, (t + r.recale[i] - r.recale[i - 1]) / dt);
                        }
                    }
        return 0;
    }
    for (int saute : {1, 2}) {  // une pose par image, puis une sur deux
        Prise P;
        Piste p;
        p.genre = prise::Voiture;
        float t = 0, avant = 0, angle0 = 0;
        for (int i = 0; i < 400; i++) {
            const float pas = i % 9 == 4 ? 0.034f : i % 5 == 2 ? 0.017f : 0.0205f;  // une image sautée de temps en temps
            avant = t, t += pas, P.images.push_back(t);
            Cle c{t, {}, {}};
            c.p[1] = 28 * t, p.cles.push_back(c);
            angle0 = -28 * avant / 0.33f;  // le jeu pose l'angle de l'image d'avant
            if (i % saute == 0) poser(P, p, t, angle0);
        }
        P.duree = t, p.debut = 0, p.fin = t;
        if (saute == 1) patiner(P, p, t);
        compterTours(P, p);
        verifier(p.roues.size() == 1, "la roue est reconnue");
        if (p.roues.empty()) continue;
        const Allure x = mesurer(P, p, p.roues[0], false), y = mesurer(P, p, p.roues[0], true);
        printf("      %.1f rad/s, à-coups : %.3f -> %.3f\n", y.vitesse, x.pire, y.pire);
        verifier(x.pire > 0.3f && y.pire < 0.02f, "sans à-coup");
        if (saute == 2) { verifier(std::fabs(y.vitesse - 28 / 0.33f) < 1, "à sa vraie vitesse"); continue; }
        std::vector<Os> v, w;
        float bas = 1e9f, haut = 0;
        for (size_t i = 0; i < p.poses.size(); i++) {
            w = v, deballer(P, p, int(i), v);
            if (w.empty() || p.poses[i].t < g_depuis + 1.2f || i + 2 > p.poses.size()) continue;
            float reste[4];
            const Roue& r = p.roues[0];
            const float vite = -(roule(w[0].q, v[0].q, reste) + r.tours[i - 1] * TOUR + r.recale[i] - r.recale[i - 1]) / (p.poses[i].t - p.poses[i - 1].t);
            bas = std::min(bas, vite), haut = std::max(haut, vite);
        }
        printf("      en patinant : de %.1f à %.1f rad/s\n", bas, haut);
        verifier(bas > 2 * 28 / 0.33f - 4 && haut < 2 * 28 / 0.33f + 4, "elle patine toujours dans le bon sens");
    }
    {
        // Une roue arrachée, là où elle est tombée : ce qui rend ses roues à une copie ne la remet pas sur la voiture.
        static Lecteur l;
        assise::Modele m;
        m.os.resize(4);
        for (int j : {1, 2}) m.os[size_t(j)] = {{0.1f * float(j), 0, 0}, {0, 0, 0, 1}, 1};
        assise::g_modeles[77] = m;
        Piste p;
        Acteur a;
        p.modele = 77, a.cree = true, a.pieces.resize(1), a.pieces[0].os = 4;
        Os O[4]{};
        O[1] = {{0, 0, 0, 1}, {5, 6, 7}, false, false, true};
        const bool faite = l.completerRoues(a, p, O, 4);
        verifier(faite && O[1].libre && O[1].p[0] == 5 && O[1].p[2] == 7, "une roue tombée reste où elle est");
        verifier(O[2].la && !O[2].libre && std::fabs(O[2].p[0] - 0.2f) < 1e-6f && !O[3].la, "celle dont la prise ne dit rien est rendue à la voiture");
    }
    {
        // Les jantes de droite d'une voiture que la caméra n'avait pas encore vue : le jeu ne les avait pas retournées.
        assise::Modele m;
        m.os.resize(6);
        const float c = std::cos(0.7f), d = std::sin(0.7f);
        m.os[0] = {{0, 0, 0}, {0.3f, 0, 0, 0.954f}, 1};        // jante de gauche
        m.os[1] = {{0, 0, 0}, {0, c, d, 0}, 0};                // jante de droite
        m.os[2] = {{0.46f, 0, 0}, {0, 1, 0, 0}, 1};            // la seconde d'un essieu jumelé
        m.os[3] = {{0.8f, 0, 0.01f}, {0, 0, 0, 1}, 1};         // ce qui porte la roue
        m.os[4] = {{0, 0.45f, 0.38f}, {0, 1, 0, 0}, 1};        // un volant braqué à fond
        m.os[5] = {{0, 0, 0}, {0, 0, 1, 0}, 1};                // l'étrier, retourné de naissance
        const std::vector<int16_t> j = assise::retournees(m);
        verifier(j == std::vector<int16_t>{1, 2, 5}, "les jantes de droite sont reconnues, pas le volant ni ce qui porte la roue");
        const auto prise = [](std::initializer_list<Os> l) {
            std::vector<Os> v;
            for (const Os& o : l) v.push_back(squelette::ouvrirOs(squelette::serrer(o))), v.back().la = o.la;
            return v;
        };
        std::vector<Os> v = prise({{{0, 0, 0, 1}, {0, 0, 0}, true}, {{0, -0.00017f, 0, 1}, {0, 0, 0.0005f}, true}, {{0, 0, 0, 1}, {0.46f, 0, 0}, true}, {{0, 0, 0, 1}, {0.8f, 0, 0}, true}, {{0, 0, 0, 1}, {0, 0.45f, 0.38f}, true}, {{0, 0, 1, 0}, {0, 0, 0}, true}});
        assise::redresser(j, true, v.data(), int(v.size()));
        const auto tournee = [](const Os& o) { return o.q[1] == 1 && o.q[0] == 0 && o.q[2] == 0 && o.q[3] == 0; };
        verifier(tournee(v[1]) && tournee(v[2]) && std::fabs(v[2].p[0] - 0.46f) < 0.001f, "elles sont remises à l'endroit, à leur place");
        verifier(!tournee(v[0]) && !tournee(v[3]) && !tournee(v[4]) && std::fabs(v[5].q[2]) > 0.999f, "le reste ne bouge pas");
        v = prise({{{0, 0, 0, 1}, {0, 0, 0}, true}, {{0, c, d, 0}, {0, 0, 0}, true}, {{0, 0, 0, 1}, {0.46f, 0, 0}, false}});
        assise::redresser(j, true, v.data(), int(v.size()));
        verifier(std::fabs(v[1].q[1] - c) < 0.001f && std::fabs(v[1].q[2] - d) < 0.001f && !tournee(v[2]), "celle qui roule déjà à l'endroit et celle que la prise n'a pas restent comme elles sont");
        v = prise({{{0, 0, 0, 1}, {0.8f, 0, 0}, true}, {{0, 0, 0, 1}, {0, 0, 0}, true}});
        assise::redresser({0, 1}, false, v.data(), int(v.size()));
        verifier(!tournee(v[0]) && tournee(v[1]), "d'après son nom : la jante, jamais ce qui la porte");
        m.os[1].p[1] = 0.006f;
        verifier(assise::retournees(m) == j, "une jante décalée de quelques millimètres reste une jante");
        m.os[1].q[1] = m.os[2].q[1] = 0, m.os[1].q[2] = 0, m.os[1].q[3] = m.os[2].q[3] = 1;
        const std::vector<int16_t> peu = assise::retournees(m);
        v = prise({{{0, 0, 0, 1}, {0, 0, 0}, true}, {{0, 0, 0, 1}, {0, 0.006f, 0}, true}, {{0, 0, 0, 1}, {0, 0, 0}, true}, {{0, 0, 0, 1}, {0.8f, 0, 0}, true}, {{0, 0, 0, 1}, {0, 0.45f, 0.38f}, true}, {{0, 0, 1, 0}, {0, 0, 0}, true}});
        v[2].libre = true;
        assise::redresser(peu, true, v.data(), int(v.size())), assise::redresser({1, 2}, false, v.data(), int(v.size()));
        verifier(peu == std::vector<int16_t>{5} && tournee(v[1]) && !tournee(v[2]) && !tournee(v[0]), "apprises à l'envers, leur nom suffit ; une roue tombée reste comme elle est");
    }
    printf("%d raté(s)\n", rates);
    return rates;
}
