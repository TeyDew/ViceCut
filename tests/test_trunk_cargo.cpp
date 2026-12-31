// Ce que le jeu met dans le coffre des débris (playback.h), sur un petit monde qui suit ses règles : montrer un véhicule dit visible ce qu'il porte,
// un objet caché perd sa forme et ne la retrouve pas avec son véhicule, un objet retiré existe encore un instant. Les coffres des vrais véhicules, eux, restent pleins.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

constexpr int N = 1000;  // assez d'objets pour que le mod n'en revoie qu'une partie à chaque passage
struct Chose { bool la = true, visible = true, forme = true, fige = false, mission = false, identifiant = false; int sur = -1, part = 0; };
static Chose monde[N];
static uint8_t objets[N * 0x110];
static uint32_t places[N];
static int horsGel, appels, redites, fautes;  // FAUTES : des objets à moitié défaits donnés à une fonction du jeu
static uint64_t id, args[16], ret[4];
static int nArgs, passe;
static Entite numero(int i) { return {uint64_t(i) | 0x100000000ull, 0x200000001ull}; }
static int qui(uint64_t a) { const uint32_t i = uint32_t(a); return i < N && monde[i].la ? int(i) : -1; }
static uint8_t* fiche(int i) { return objets + i * 0x110; }
static void ecrire(int i) {
    uint8_t* e = fiche(i);
    const Chose& c = monde[i];
    e[0x31] = c.sur >= 0 ? 6 : 2, e[0xB0] = c.forme ? 0x10 : 0;
    const uint64_t g = c.identifiant ? 9000 + i : 0;
    const uint64_t type = c.part ? 1 : 0x7FF600000000, corps = c.part ? 0 : 5;
    memcpy(e, &type, 8), memcpy(e + 0x28, &corps, 8), memcpy(e + 0x38, &corps, 8);
    memcpy(e + 0xA8, &g, 8), places[i] = c.la && e[0x30] == 4 ? 0x1FFFF : 0;
}
static void montrer(int i, bool oui, bool seul = true) {
    monde[i].visible = oui, monde[i].forme = oui && (seul || monde[i].forme), ecrire(i);
    for (int k = 0; k < N; k++) if (monde[k].la && monde[k].sur == i) montrer(k, oui, false);
}
static uint64_t* appeler() {
    memset(ret, 0, sizeof ret), appels++;
    const int i = qui(args[0]);
    if (id == jeu::DELETE_ENTITY) {
        const int k = qui(reinterpret_cast<Entite*>(args[0])->a);
        redites += k >= 0 && monde[k].part;
        if (k >= 0 && !monde[k].part) monde[k].part = passe + 2, ecrire(k), horsGel += monde[k].sur >= 0 && !monde[monde[k].sur].fige;
        return ret;
    }
    if (id == jeu::IS_MODEL_A_VEHICLE) ret[0] = args[0] == 7;
    if (i < 0) return ret;
    Chose& c = monde[i];
    fautes += c.part && id != jeu::DOES_ENTITY_EXIST;
    if (id == jeu::DOES_ENTITY_EXIST) ret[0] = 1;
    else if (id == jeu::SET_ENTITY_VISIBLE) { if (fiche(i)[0x30] == 2 || !(args[2] & 1) || !c.visible) montrer(i, args[2] & 1); }
    else if (id == jeu::IS_ENTITY_VISIBLE || id == jeu::IS_ENTITY_VISIBLE_TO_SCRIPT) ret[0] = c.visible;
    else if (id == jeu::IS_ENTITY_ATTACHED) ret[0] = c.sur >= 0;
    else if (id == jeu::GET_ENTITY_ATTACHED_TO && c.sur >= 0) { const Entite q = numero(c.sur); memcpy(ret, &q, 16); }
    else if (id == jeu::GET_ENTITY_MODEL) ret[0] = fiche(i)[0x30] == 2 ? 7 : 9;
    else if (id == jeu::IS_ENTITY_FROZEN) ret[0] = c.fige;
    else if (id == jeu::IS_ENTITY_A_MISSION_ENTITY) ret[0] = c.mission;
    else if (id == jeu::SET_ENTITY_AS_MISSION_ENTITY) c.mission = true;
    return ret;
}
static void poser(int i, uint8_t genre, float x, int sur, bool identifiant, bool visible = true, bool forme = true) {
    uint8_t* e = fiche(i);
    float m[16]{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, 1, 2, 0};
    e[0x30] = genre, e[0x32] = 0x20, memcpy(e + 0x40, m, 64);
    monde[i].sur = sur, monde[i].identifiant = identifiant, monde[i].visible = visible, monde[i].forme = forme, monde[i].la = true, ecrire(i);
}
template <class L> static void passage(L& l) {
    passe++;
    for (int i = 0; i < N; i++) if (monde[i].part && passe >= monde[i].part) monde[i].la = false, monde[i].part = 0, ecrire(i);
    l.redire(), l.suivreChargements(), l.viderDebris();
    if constexpr (requires { l.tenirDebris(); }) l.tenirDebris();
    l.tics++;
}
int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++ & 15] = x; };
    vh::nativeCall = appeler;
    vh::worldGetAll = [](int genre, Entite* o, int cap) {
        int n = 0;
        for (int i = 0; i < N; i++) if (monde[i].la && fiche(i)[0x30] == (genre == 2 ? 4 : genre == 1 ? 2 : 3) && n < cap) o[n++] = numero(i);
        return n;
    };
    place::g_resoudre = [](const Entite* e) -> uint8_t* { const int i = qui(e->a); return i < 0 ? nullptr : fiche(i); }, place::g_etat = 1;
    squelette::g_etat = -1, population::g_ou = 0;
    static listes::Entete h{objets, 0x110, N, N, 0, 0, 0, places, 0x1FFFF, 0};
    static listes::Entete* ph = &h;
    listes::g_liste[2] = &ph, listes::g_etat[2] = -1;
    listes::g_poignee = [](uint64_t e, uint64_t* q, int) { const Entite x = numero(int((e - uint64_t(objets)) / 0x110)); q[0] = x.a, q[1] = x.b; };
    decor::g_type = 0x7FF600000000;
    for (int i = 0; i < N; i++) monde[i].la = false;

    static Lecteur l;
    l.P = std::make_unique<Prise>(), l.P->pistes.resize(4);
    for (Piste& p : l.P->pistes) p.genre = prise::Voiture, p.modele = 7;
    l.P->pistes[1].seul = l.P->pistes[2].seul = true, l.P->pistes[0].modele = 8, l.P->pistes[3].genre = prise::Objet;
    auto acteur = [&](int e, uint8_t genre, int piste, uint64_t modele, bool montre) {
        Acteur a{};
        a.e = numero(e), a.genre = genre, a.piste = piste, a.modele = modele, a.cree = true, a.montre = montre, a.p = {float(e % 4), 1, 2, 0};
        l.parEntite[Lecteur::cle(a.e)] = int(l.acteurs.size()), l.acteurs.push_back(std::move(a));
    };
    // 0 : un débris figé. 1 : un débris que le jeu fait encore bouger. 2 : une copie qui attend, cachée. 3 : un vrai véhicule du clip.
    for (int i = 0; i < 4; i++) poser(i, 2, float(i), -1, false, i != 2);
    monde[0].fige = monde[2].fige = monde[3].fige = true;
    acteur(0, prise::Voiture, 1, 7, true), acteur(1, prise::Voiture, 2, 7, true), acteur(2, prise::Voiture, -1, 7, false), acteur(3, prise::Voiture, 0, 8, true);
    poser(4, 4, 0, 0, true), poser(5, 4, 0, 0, false, true, false), poser(6, 4, 1, 1, true), poser(7, 4, 1, 1, false, true, false), poser(8, 4, 2, 2, false, false, false);
    poser(9, 4, 3, 3, true), poser(10, 4, 3, 3, false);        // dans le coffre du vrai véhicule
    poser(11, 4, 0, -1, true), poser(12, 4, 1, -1, false);     // au monde, tout près des débris
    poser(13, 4, 0, 0, true), acteur(13, prise::Objet, 3, 9, true);  // un objet du clip, accroché au débris

    poser(14, 4, 5000, 0, false, true, false);                 // porté par le débris, mais le jeu le dit à cinq kilomètres
    poser(15, 4, 0, 0, true), acteur(15, prise::Objet, -1, 9, true), l.acteurs.back().horsPrise = l.acteurs.back().decor = true;  // pris pour un objet de la carte à remettre
    for (int i = 16; i < N; i++) poser(i, 4, 100, -1, false);

    int vus = 0, pires = 0;
    auto suivre = [&](int fois) {
        for (int k = 0; k < fois; k++) {
            passage(l);
            int ici = 0;
            for (int i : {4, 5, 6, 7, 8, 14, 15, 500, 501}) ici += monde[i].la && monde[i].visible && monde[i].sur >= 0;
            vus += ici > 0, pires = std::max(pires, ici);
        }
    };
    suivre(10);  // le temps de tous les voir une fois
    verifier(vus <= 1, "à l'arrivée d'un débris, son chargement se voit au plus un passage"), vus = pires = 0;
    suivre(300);
    printf("      %d passages sur 300 où un chargement de débris se voit (%d à la fois au pire), %d appels au jeu par passage\n", vus, pires, appels / 300);
    verifier(vus == 0, "aucun chargement de débris ne se voit à la fin d'un passage");
    verifier(!monde[4].la && !monde[5].la, "celui d'un débris figé est retiré, même sans forme ni identifiant");
    verifier(!monde[14].la, "même quand le jeu le dit loin de là");
    verifier(monde[15].la && !monde[15].visible, "celui que l'on avait pris pour un objet de la carte est caché, pas retiré");
    verifier(monde[6].la && monde[7].la && !horsGel, "rien n'est retiré d'un débris qui n'est pas figé : il reste caché");
    verifier(monde[8].la && !monde[8].visible, "la copie qui attend garde le sien, caché");
    verifier(monde[9].la && monde[9].visible && monde[10].la && monde[10].visible, "le coffre d'un vrai véhicule reste plein et visible");
    verifier(monde[11].la && monde[11].visible && monde[12].la && monde[12].visible && monde[13].la && monde[13].visible, "ni les objets du monde ni ceux du clip ne sont touchés");

    monde[1].fige = true, vus = 0;
    suivre(150);
    verifier(!monde[6].la && !monde[7].la && !vus, "figé à son tour, il est vidé");
    poser(500, 4, 0, 0, false), vus = 0;
    suivre(60);
    printf("      remis par le jeu bien après : visible %d passages\n", vus);
    verifier(vus <= 16 && !monde[500].la, "remis par le jeu bien après, il part en seize passages au plus");
    poser(501, 4, 0, 0, false), vus = 0;
    l.acteurs[0].montre = false, l.montrer(l.acteurs[0], true), suivre(60);
    verifier(vus <= 1 && !monde[501].la, "remis quand le débris se remontre, il part tout de suite");

    // La copie d'un vrai véhicule sert ensuite à un débris : son coffre, déjà suivi, est retiré ; et l'inverse, pour celle qui attendait.
    l.acteurs[3].piste = 1, l.acteurs[3].modele = 7;
    suivre(100);
    verifier(!monde[9].la && !monde[10].la, "un véhicule entier devenu débris est vidé");
    monde[2].fige = true, l.acteurs[2].piste = 0, l.acteurs[2].modele = 8, l.montrer(l.acteurs[2], true);
    suivre(30);
    verifier(monde[8].la && monde[8].visible && monde[8].forme, "une copie qui attendait et joue un véhicule entier montre son coffre");

    // Clip rouvert juste après la prise. 600 : le vrai pick-up percuté, remplacé par une copie, donc caché. 601 : le cône de sa benne, deux fois dans le clip.
    // 602 : dans un vrai véhicule qui joue son rôle. 603 : tombé par terre. 605 : dans la main de 604, un passant.
    // 606 : dans la benne aussi, sans identifiant. 607 : pareil, mais déjà caché avant le clip.
    l.P->pistes.resize(11);
    poser(600, 2, 50, -1, false), poser(601, 4, 50, 600, true), poser(602, 4, 3, 3, true), poser(603, 4, 50, -1, true), poser(604, 3, 50, -1, false), poser(605, 4, 50, 604, true);
    poser(606, 4, 50, 600, false), poser(607, 4, 50, 600, false);
    monde[600].fige = true, montrer(600, false), montrer(601, true);
    const int objet[]{601, 602, 603, 605, 606, 607, 601};
    for (int k = 0; k < 7; k++) {
        Piste& p = l.P->pistes[size_t(4 + k)];
        p.genre = prise::Objet, p.modele = 9, p.e = numero(objet[k]);
        if (k < 6) acteur(objet[k], prise::Objet, -1, 9, true), l.acteurs.back().cree = false, l.acteurs.back().visible0 = objet[k] != 607;
        p.acteur = l.parEntite[Lecteur::cle(p.e)];
    }
    const int auxCopies = l.laisserChargements();
    verifier(auxCopies == 4 && l.P->pistes[4].acteur < 0 && l.P->pistes[8].acteur < 0 && l.P->pistes[9].acteur < 0 && l.P->pistes[10].acteur < 0 && !l.parEntite.count(Lecteur::cle(numero(601))), "le chargement d'un vrai véhicule remplacé laisse son rôle à une copie");
    verifier(l.P->pistes[5].acteur >= 0 && l.P->pistes[6].acteur >= 0 && l.P->pistes[7].acteur >= 0, "les autres vrais objets gardent le leur");
    suivre(30);
    verifier(monde[601].la && !monde[601].visible && monde[606].la && !monde[606].visible, "le vrai chargement reste caché avec son véhicule, sans être retiré");
    verifier(l.chargementLaisse(numero(601)) && l.chargementLaisse(numero(606)) && !l.chargementLaisse(numero(602)) && !l.chargementLaisse(numero(603)), "il n'est jamais pris pour un objet de la carte, même sans identifiant");
    monde[606].sur = -1, ecrire(606);
    verifier(!l.chargementLaisse(numero(606)), "détaché de son véhicule, il redevient un objet comme un autre");
    monde[606].sur = 600, ecrire(606), montrer(607, false);
    std::unordered_set<uint64_t> remontres;
    montrer(600, true), l.rendreChargements(remontres);
    verifier(monde[601].visible && monde[601].forme && monde[606].visible && monde[606].forme, "clip fermé, il se redessine avec son véhicule");
    verifier(remontres.size() == 2 && !monde[607].forme && l.chargementsLaisses.empty(), "celui que le jeu cachait déjà n'est pas remontré");
    verifier(!fautes, "aucun objet à moitié défait n'est donné au jeu");
    verifier(!redites && !horsGel, "aucun retrait répété, aucun sur un véhicule qui bouge");
    puts(rates ? "RATE" : "tout est bon");
    return rates;
}
