// Les effets sans fin quand le temps du clip ne coule plus : chaque image d'un export en garde une dizaine du jeu sur le même instant. Le registre du jeu, refait ici d'après
// son code (game+0x2983F50 et game+0x60A3F0), éteint celui qu'une seule image n'a pas touché, et le relance de zéro au toucher suivant.
#include <windows.h>
#include <cstdio>
#include <map>
#include "../core/recorder.h"
#include "../core/vfx.h"
using namespace vfx;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

alignas(64) static uint8_t carnet[0x600], tableau[PLACES * PAS], *pCarnet = carnet, *pBase = tableau;
struct Case { int rang; uint32_t recette; bool touche, uneFois; };
static std::map<std::vector<uint8_t>, Case> registre;
static int lancers, relances, extinctions, touchers;
static bool plein, autre, sansPorte;
static int jaillis, arrets;
static uint8_t* effet(int i) { return tableau + size_t(i) * PAS; }
static float& age(uint8_t* e) { return *reinterpret_cast<float*>(e + 0xC3C); }
static uint64_t& mot(size_t o, int i) { return *reinterpret_cast<uint64_t*>(carnet + o + size_t(i >> 6) * 8); }
static void __fastcall lancer(uint8_t* e) { e[0x2C3] = 1, age(e) = 0, lancers++; }
static void liberer(int i) { mot(0x440, i) &= ~(1ull << (i & 63)), effet(i)[0x2C3] = 3; }
static void __fastcall eteindreNet(uint8_t* e) { liberer(int((e - tableau) / PAS)); }
static uint8_t* __fastcall donner(const uint32_t* cle, uint32_t recette, bool* neuf, uint8_t uneFois, uint8_t, uint32_t) {
    touchers++;
    const auto* k = reinterpret_cast<const uint8_t*>(cle);
    std::vector<uint8_t> q(k, k + 24);
    const auto it = registre.find(q);
    if (plein) return nullptr;
    if (it != registre.end() && !autre) return it->second.touche = true, effet(it->second.rang);
    autre = false;
    int i = 0;
    while (mot(0x440, i) >> (i & 63) & 1) i++;
    if (it != registre.end()) effet(it->second.rang)[0x2C3] = 2;
    mot(0x440, i) |= 1ull << (i & 63), ++*reinterpret_cast<uint16_t*>(carnet + size_t(i) * 2);
    memset(effet(i), 0, PAS), *neuf = true, effet(i)[0x3BC] = 0x40;
    registre[q] = {i, recette, true, uneFois != 0};
    return effet(i);
}
/// L'autre porte du jeu : un effet bref, que rien n'éteint avant sa fin.
static uint8_t* __fastcall jaillirFaux(uint32_t, bool) {
    if (sansPorte) return nullptr;
    int i = 0;
    while (mot(0x440, i) >> (i & 63) & 1) i++;
    mot(0x440, i) |= 1ull << (i & 63), ++*reinterpret_cast<uint16_t*>(carnet + size_t(i) * 2);
    return memset(effet(i), 0, PAS), jaillis++, effet(i);
}
static void __fastcall arreterFaux(uint8_t* e) { e[0x2C3] = 2, arrets++; }
/// Une image du jeu, après que ViceCut a parlé : la passe du registre, puis chaque effet vit le temps qu'on lui donne.
static void passe() {
    for (auto it = registre.begin(); it != registre.end();) {
        Case& c = it->second;
        uint8_t* e = effet(c.rang);
        if (e[0x2C3] == 3) { it = registre.erase(it); continue; }
        if (c.touche) { if (e[0x2C3] == 2 && !c.uneFois) lancer(e), relances++; }
        else if (e[0x2C3] == 1) e[0x2C3] = 2, extinctions++;
        c.touche = false, ++it;
    }
    for (int i = 0; i < PLACES; i++) if (mot(0x440, i) >> (i & 63) & 1) age(effet(i)) += pasDe(effet(i), 1 / 60.f);
}

struct Feu {
    float nait = 0, meurt = 1e9f;
    bool net = false, uneFois = false, bref = false;
    Vie v;
    float dernier = -1;
    Rythme y;
    Tableau t;
    Feu() {
        registre.clear(), memset(carnet, 0, sizeof carnet), memset(tableau, 0, sizeof tableau), plein = autre = sansPorte = false, jaillis = arrets = 0;
        for (auto& x : g_pas) x = -1;
        lancers = relances = extinctions = touchers = 0, t.lire();
        y.pasMax = y.pasMin = 1 / 60.f, y.gros = 0.1f;  // ceux d'un export
    }
    bool image(float tv) {
        const bool la = vivre(t, v, nait, meurt, net, uneFois, y, tv, [&](float u, uint32_t tour) {
            Reglages r;
            bool neuf = false;
            dernier = u;
            return toucher(1, 7, tour, 1234, uneFois, r, neuf, bref ? &v.p : nullptr);
        }, [](float a, float b) { return b - a; });
        passe();
        return la;
    }
    void vers(float tv, int n) { while (n--) image(tv); }
    void rattraper(float tv) { for (int i = 0; i < 2000 && !image(tv); i++) {} lancers = relances = extinctions = touchers = 0; }
    int etatDe() const { return v.p.e ? etat(v.p.e) : -1; }
};
/// Sans flou : quatre petits pas, puis l'image est tenue. Avec : autant de petits pas que d'instants, sans arrêt.
static bool export_(int cadence, int pas, int tenues, const char* quoi) {
    Feu f;
    f.rattraper(5);
    const float a0 = age(f.v.p.e);
    const int rang = f.v.p.rang;
    for (int i = 0; i < cadence * 2; i++) {
        for (int k = 1; k <= pas; k++) f.image(float(5 + (i + double(k) / pas) / cadence));
        f.vers(float(5 + (i + 1.0) / cadence), tenues);
    }
    const float vecu = f.v.p.e ? age(f.v.p.e) - a0 : -1;
    printf("      %s : %d extinctions, %d relances, vécu %.3f s sur 2\n", quoi, extinctions, relances, double(vecu));
    return !extinctions && !relances && !lancers && f.v.p.rang == rang && std::fabs(vecu - 2) < 0.02f;
}
int main() {
    SetConsoleOutputCP(CP_UTF8);
    g_etat = 1, g_pCarnet = &pCarnet, g_pBase = &pBase, g_obtenir = donner, g_lancer = lancer, g_couper = eteindreNet;

    verifier(export_(60, 4, 8, "60 i/s sans flou"), "export à 60 images par seconde : le feu brûle d'une traite");
    verifier(export_(30, 4, 8, "30 i/s sans flou"), "export à 30");
    verifier(export_(144, 4, 20, "144 i/s sans flou"), "export à 144, en pose longue");
    verifier(export_(60, 16, 0, "60 i/s, flou de 16 instants"), "avec le flou, des pas de moins d'une milliseconde et demie");
    verifier(export_(60, 64, 0, "60 i/s, flou de 64 instants"), "et de bien moins");
    verifier(export_(60, 1, 0, "lecture à 60 i/s"), "la lecture simple ne change pas");
    {
        Feu f;
        f.rattraper(5);
        const float a = age(f.v.p.e);
        f.vers(5, 600);
        verifier(f.etatDe() == 1 && !extinctions && !relances && age(f.v.p.e) == a, "en pause, il reste allumé et ne vieillit pas");
        verifier(f.dernier == f.v.te && g_pas[f.v.p.rang] == 0, "touché là où il en est, d'un pas nul");
        for (int i = 1; i <= 60; i++) f.image(5 + i / 60.f);
        verifier(!relances && std::fabs(age(f.v.p.e) - a - 1) < 0.02f, "et il repart sans être relancé");
    }
    {
        Feu f;
        f.rattraper(5);
        const float te = f.v.te;
        f.image(5.001f);
        verifier(f.v.te == te && f.dernier == te && g_pas[f.v.p.rang] == 0, "un millième de seconde attend, touché là où il en est");
        f.image(5.002f);
        verifier(std::fabs(g_pas[f.v.p.rang] - 0.002f) < 1e-5f, "et passe avec le suivant");
        autre = true, f.image(5.003f);
        verifier(g_instant[f.v.p.rang] == f.v.te, "le remplaçant sait où il en est");
    }
    {
        Feu f;
        f.meurt = 6;
        f.rattraper(5);
        for (int i = 1; i <= 90; i++) f.image(5 + i / 60.f), f.image(5 + i / 60.f), f.image(5 + i / 60.f);
        touchers = 0, f.vers(6.5f, 30);
        verifier(f.etatDe() == 2 && extinctions == 1 && !relances && !touchers, "après sa fin, on ne le touche plus : il s'éteint une fois et retombe");
    }
    {
        Feu f;
        f.meurt = 6, f.net = true;
        f.rattraper(5);
        f.vers(5.9999f, 5), f.vers(6, 3);
        verifier(!f.v.p.e && !(mot(0x440, 0) & 1), "celui qui finit net est coupé");
    }
    {
        Feu f;
        f.uneFois = true, f.nait = 5;
        f.image(5), f.image(5.02f);
        lancers = 0, extinctions = 0, f.vers(5.02f, 50);
        verifier(f.etatDe() == 1 && !extinctions, "un coup unique en pleine émission n'est pas coupé par une pause");
        effet(f.v.p.rang)[0x2C3] = 2, touchers = 0;
        f.vers(5.02f, 50), f.vers(5.1f, 50);
        verifier(f.etatDe() == 2 && !touchers && !lancers && !relances, "fini d'émettre, il n'est ni touché ni relancé");
    }
    {
        Feu f;
        f.rattraper(5);
        const int rang = f.v.p.rang;
        const uint32_t tour = f.v.tour;
        plein = true, f.image(5);
        verifier(f.v.phase == Vie::Absente && !f.v.p.e && f.v.refus == 30 && g_pas[rang] < 0, "refusé à l'arrêt : sa place est rendue au jeu, et l'on attend");
        plein = false, touchers = 0, f.vers(5, 29);
        verifier(!touchers, "sans insister à chaque image");
        f.rattraper(5);
        verifier(f.v.phase == Vie::La && f.v.tour == tour + 1 && f.etatDe() == 1, "puis il renaît");
    }
    {
        Feu f;
        f.rattraper(5);
        const int rang = f.v.p.rang;
        g_teints[rang].la = true, autre = true, f.image(5);
        verifier(f.v.p.rang != rang && f.v.p.la(f.t) && g_pas[rang] < 0 && !g_teints[rang].la && g_pas[f.v.p.rang] == 0, "un autre effet rendu à l'arrêt : l'ancien va au jeu, le nouveau attend");
        verifier(f.v.moi == (uint32_t(f.v.p.rang) | uint32_t(f.v.p.generation) << 16), "et ses petits le reconnaîtront");
        const int second = f.v.p.rang;
        autre = true, f.image(5.02f);
        verifier(f.v.p.rang != second && g_pas[second] < 0 && g_pas[f.v.p.rang] > 0, "pareil quand le temps coule");
    }
    uint8_t porte = 0;
    g_porte = &porte, g_jaillir = jaillirFaux, g_arreter = arreterFaux;
    {
        Feu f;
        f.uneFois = f.bref = true, f.nait = 5, f.meurt = 5.1f, plein = true;
        f.image(5), f.image(5.02f);
        verifier(f.etatDe() == 1 && jaillis == 1 && lancers == 1 && !touchers, "le registre plein, une flamme de tir naît quand même");
        const uint8_t* e = f.v.p.e;
        f.vers(5.02f, 50), f.image(5.05f);
        verifier(f.v.p.e == e && jaillis == 1 && lancers == 1 && f.etatDe() == 1, "une seule fois, et une pause n'y change rien");
        f.image(5.12f), f.image(5.14f), f.vers(5.2f, 5);
        verifier(f.etatDe() == 2 && arrets == 1, "elle s'arrête à sa fin, une fois");
        f.image(5.01f);
        verifier(f.v.p.e && f.v.p.la(f.t) && jaillis == 2 && f.etatDe() == 1, "et renaît si l'on revient en arrière");
        f.image(4);
        verifier(!f.v.p.e && !(mot(0x440, 0) & 1) && !(mot(0x440, 1) & 1), "avant elle, il n'en reste rien");
    }
    {
        Feu f;
        f.uneFois = f.bref = true, f.nait = 5, f.meurt = 6, sansPorte = true;
        f.image(5), f.image(5.02f), f.vers(5.02f, 20);
        verifier(f.etatDe() == 1 && lancers == 1 && touchers > 20 && !extinctions, "refusée par cette porte, elle passe par le registre, et l'on continue de la toucher");
        for (int i = 1; i <= 80; i++) f.image(5.02f + i / 60.f);
        verifier(f.etatDe() == 2 && extinctions == 1 && !arrets, "c'est alors lui qui l'arrête");
    }
    printf(rates ? "%d ECHEC(S)\n" : "tout est bon\n", rates);
    return rates;
}
