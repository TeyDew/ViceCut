// À qui est la casquette tombée, qui joue un objet cassé os par os, et quels effets un geste laisse dans la prise (playback.h : chapeaux, unSeul ; vfx.h : trier), hors du jeu.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
static Cle cle(float t, float x, float y = 0) { return {t, {x, y, 1}, {}}; }
constexpr uint32_t COIFFE = 13, LUNETTES = 9;
constexpr uint64_t CASQUETTE = 0xCA5, VERRES = 0x1E7, BERET = 0xBE7, BERLINE = 0xCA7;
/// Quelqu'un debout en X, qui perd ces pièces à ces instants-là.
static int quelquun(Prise& P, float x, std::vector<std::pair<uint32_t, float>> perd) {
    Piste p;
    p.genre = prise::Ped, p.fin = 20, p.cles = {cle(0, x), cle(20, x)};
    std::vector<squelette::Partie> tout;
    for (uint32_t k = 0; k < 4; k++) { squelette::Partie q{}; q.marque = 100 + k, q.os = 40; tout.push_back(q); }
    for (const auto& [m, t] : perd) { squelette::Partie q{}; q.marque = m, q.os = int16_t(m); tout.push_back(q); }
    p.formes.push_back(tout);
    std::sort(perd.begin(), perd.end(), [](auto& a, auto& b) { return a.second < b.second; });
    float t = 0;
    for (const auto& [m, quand] : perd) {
        for (; t <= quand; t += 0.05f) { RefPose r{}; r.t = t, r.forme = int(p.formes.size()) - 1; p.poses.push_back(r); }
        std::erase_if(tout, [&](const auto& q) { return q.marque == m; }), p.formes.push_back(tout);
    }
    for (; t < 20; t += 0.05f) { RefPose r{}; r.t = t, r.forme = int(p.formes.size()) - 1; p.poses.push_back(r); }
    return P.pistes.push_back(std::move(p)), int(P.pistes.size()) - 1;
}
static int chose(Prise& P, uint64_t modele, float t, float x, float y = 0, uint8_t genre = prise::Objet) {
    Piste p;
    p.genre = genre, p.modele = modele, p.debut = p.vue = t, p.fin = 20, p.cles = {cle(t, x, y), cle(20, x, y)};
    return P.pistes.push_back(std::move(p)), int(P.pistes.size()) - 1;
}
int main() {
    SetConsoleOutputCP(65001);
    {
        Prise P;
        P.duree = 20, P.version = 7;
        chose(P, BERLINE, 0, 50, 0, prise::Voiture);
        const int a = quelquun(P, 0, {{COIFFE, 3}, {LUNETTES, 5}}), b = quelquun(P, 10, {{COIFFE, 8}, {LUNETTES, 8}}), c = quelquun(P, 30, {{LUNETTES, 12}});
        const int ca = chose(P, CASQUETTE, 3.05f, 0.5f), la = chose(P, VERRES, 5.05f, 0.4f);
        const int bout = chose(P, BERLINE, 7.8f, 10.1f), lb = chose(P, VERRES, 8.05f, 10.2f), cb = chose(P, CASQUETTE, 8.05f, 11.5f);
        const int lc = chose(P, VERRES, 13.2f, 30.3f), seule = chose(P, CASQUETTE, 15, 80), autre = chose(P, BERET, 15, 90);
        chapeaux(P);
        const auto de = [&](int k) { return P.pistes[size_t(k)].chapeauDe; };
        verifier(de(ca) == a && de(la) == a, "la casquette et les lunettes du premier sont a lui");
        verifier(de(bout) < 0, "un bout de voiture n'est la casquette de personne");
        verifier(de(lb) == b && de(cb) == b, "deux pieces perdues au meme instant : chacune son objet, meme plus loin");
        bool bien = false;
        for (const auto& x : P.pistes[size_t(b)].tombes) if (x.objet == cb) bien = x.marque == COIFFE;
        verifier(bien, "et c'est bien la casquette qui quitte la tete");
        verifier(de(lc) == c, "vues une seconde apres : reconnues, la prise sait deja ce que cette piece donne");
        verifier(de(seule) < 0 && P.pistes[size_t(seule)].chapeauComme == b, "tombee de personne : refaite comme celle d'un autre");
        verifier(P.pistes[size_t(autre)].chapeauDe < 0 && P.pistes[size_t(autre)].chapeauComme < 0, "un objet quelconque n'est pas un chapeau");
        Prise Q;
        Q.duree = 20;
        const int d = quelquun(Q, 0, {{COIFFE, 3}}), e = quelquun(Q, 10, {{COIFFE, 4}}), f = quelquun(Q, 20, {{COIFFE, 5}});
        const int cd = chose(Q, CASQUETTE, 3.05f, 0.2f), ce = chose(Q, CASQUETTE, 4.05f, 10.2f), bf = chose(Q, BERET, 5.05f, 20.2f);
        chapeaux(Q);
        verifier(Q.pistes[size_t(cd)].chapeauDe == d && Q.pistes[size_t(ce)].chapeauDe == e && Q.pistes[size_t(bf)].chapeauDe == f, "un autre chapeau sur la meme forme de tete : au plus proche");
    }
    {
        const auto monter = [](Prise& P, bool casse, bool pose) {
            P.duree = 20, P.version = 7;
            Piste tas, bout;
            tas.genre = bout.genre = prise::Objet, tas.modele = bout.modele = 7;
            tas.debut = tas.vue = 10, tas.cles = {cle(10, 0)};
            bout.debut = bout.vue = 12.6f, bout.cles = {cle(12.6f, 8), cle(15, 9)};
            if (casse) tas.poses.resize(3), tas.arraches.push_back({});
            if (pose) bout.poses.resize(2);
            for (int k = 0; k < 2; k++) {
                Racine q;
                q.identifiant = 42, q.piste = k, q.t = k ? 10.2f : 10.f, q.exacte = k;
                P.racines.push_back(q);
            }
            tas.racine = 0, bout.racine = 1;
            P.pistes.push_back(tas), P.pistes.push_back(bout);
        };
        Prise P, Q, R;
        monter(P, true, false), monter(Q, false, false), monter(R, true, true);
        verifier(!unSeul(P, 1) && !P.pistes[0].ecartee && P.pistes[0].racine == 0 && P.racines[0].identifiant == 42, "le tas qui se casse os par os garde son role");
        verifier(P.pistes[1].ecartee && P.pistes[1].racine < 0 && !P.racines[1].identifiant && P.racines[1].piste < 0, "le morceau decouvert apres ne le remplace pas");
        verifier(unSeul(Q, 1) && Q.pistes[0].ecartee && Q.pistes[0].racine < 0 && !Q.pistes[1].ecartee && Q.racines[1].identifiant == 42, "un poteau immobile laisse toujours sa place a celui qui tombe");
        verifier(!unSeul(R, 1) && !R.pistes[1].ecartee, "un morceau qui a ses os reste montre");
    }
    {
        using namespace vfx;
        verifier(trier("anm_water_tap") == Geste && trier("ent_anm_tool_welding_sparks") == Geste, "les effets d'un geste sont a part");
        verifier(trier("ent_amb_smoke") == Porte && trier("wtr_splash") == Porte && trier("weap_muz_pistol") == Jamais && trier("fire_ped_body") == Partout, "les autres n'ont pas change");
    }
    return printf(rates ? "%d rates\n" : "tout est bon\n", rates), rates;
}
