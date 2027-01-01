// Les places de script (playback.h) quand il n'en reste presque plus, puis plus du tout : le jeu s'arrête net si on en prend une de trop, et une place rendue
// ne se libère qu'un peu après.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

constexpr int N = 1000;
struct Chose { bool la = false, visible = true, fige = false, solide = true, mission = false, leve = false; int sur = -1, part = 0; uint64_t script = 0; };
static Chose monde[N];
static uint8_t objets[N * 0x110];
static uint32_t places[N];
static listes::Entete tenues{};
static bool oubli = false;  // le jeu oublie qu'elle est de mission dès qu'il la retire
static Entite derniere_;
static int chutes, passe, auMoins = 400, nArgs;
static uint64_t id, args[16], ret[4];
static Entite numero(int i) { return {uint64_t(i) | 0x100000000ull, 0x200000001ull}; }
static int qui(uint64_t a) { const uint32_t i = uint32_t(a); return i < N && monde[i].la ? int(i) : -1; }
static uint8_t* fiche(int i) { return objets + i * 0x110; }
static int libres() { return int(tenues.places - tenues.occupees); }
static uint64_t* appeler() {
    memset(ret, 0, sizeof ret);
    if (id == jeu::GET_PLAYERS_LAST_VEHICLE) return memcpy(ret, &derniere_, sizeof derniere_), ret;
    if (id == jeu::DELETE_ENTITY) {
        if (const int k = qui(reinterpret_cast<Entite*>(args[0])->a); k >= 0 && monde[k].mission && !monde[k].part) monde[k].part = passe + 2, oubli && (tenues.occupees--, monde[k].mission = false);
        return ret;
    }
    if (id == jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED || id == jeu::SET_PED_AS_NO_LONGER_NEEDED || id == jeu::SET_OBJECT_AS_NO_LONGER_NEEDED) {
        if (const int k = qui(reinterpret_cast<Entite*>(args[0])->a); k >= 0 && monde[k].mission) monde[k].mission = monde[k].fige = false, tenues.occupees--;  // et il la dégèle
        return ret;
    }
    const int i = qui(args[0]);
    if (i < 0) return ret;
    Chose& c = monde[i];
    if (id == jeu::DOES_ENTITY_EXIST) ret[0] = 1;
    else if (id == jeu::SET_ENTITY_VISIBLE) c.visible = args[2] & 1;
    else if (id == jeu::SET_ENTITY_COLLISION) c.solide = args[2] & 1;
    else if (id == jeu::FREEZE_ENTITY_POSITION) c.fige = args[2] & 1;
    else if (id == jeu::IS_ENTITY_VISIBLE) ret[0] = c.visible;
    else if (id == jeu::IS_ENTITY_ATTACHED) ret[0] = c.sur >= 0;
    else if (id == jeu::GET_ENTITY_ATTACHED_TO && c.sur >= 0) { const Entite q = numero(c.sur); memcpy(ret, &q, 16); }
    else if (id == jeu::IS_ENTITY_FROZEN) ret[0] = c.fige;
    else if (id == jeu::GET_ENTITY_MODEL) ret[0] = 7;
    else if (id == A_QUEL_SCRIPT) ret[0] = c.script;
    else if (id == jeu::IS_ENTITY_A_MISSION_ENTITY) ret[0] = c.mission || (population::g_ou > 0 && population::lire(numero(i)) == population::Mission);
    else if (id == jeu::IS_ENTITY_A_VEHICLE) ret[0] = fiche(i)[0x30] == 2;
    else if (id == jeu::IS_ENTITY_A_PED) ret[0] = fiche(i)[0x30] == 3;
    else if (id == jeu::CLEAR_PED_TASKS_IMMEDIATELY) c.leve = true;
    else if (id == jeu::SET_ENTITY_AS_MISSION_ENTITY && !c.mission) {
        if (libres()) c.mission = true, tenues.occupees++, auMoins = std::min(auMoins, libres());
        else chutes++;
    }
    return ret;
}
static void poser(int i, uint8_t genre, int sur, bool fige = false) {
    uint8_t* e = fiche(i);
    memset(e, 0, 0x110), monde[i] = {}, monde[i].la = true, monde[i].sur = sur, monde[i].fige = fige;
    float m[16]{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 2, 0};
    const uint64_t type = 0x7FF600000000, corps = 5;
    memcpy(e, &type, 8), memcpy(e + 0x28, &corps, 8), memcpy(e + 0x38, &corps, 8), memcpy(e + 0x40, m, 64);
    e[0x30] = genre, e[0x31] = sur >= 0 ? 6 : 2, e[0x32] = 0x20, places[i] = genre == 4 ? 0x1FFFF : 0;
}
static void avancer() {
    passe++;
    for (int i = 0; i < N; i++) if (monde[i].part && passe >= monde[i].part) tenues.occupees -= monde[i].mission, monde[i] = {}, places[i] = 0;
}
template <class L> static void passage(L& l) {
    avancer();
    std::erase_if(l.enTrop, [](const Entite& e) { return supprimer(e); });
    l.suivreChargements(), l.viderDebris(), l.tenirDebris(), l.tics++;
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
    static listes::Entete *ph = &h, *pt = &tenues;
    listes::g_liste[2] = &ph, listes::g_etat[2] = -1, tenues.pas = 120, tenues.places = 400, listes::g_tenues = &pt;
    listes::g_poignee = [](uint64_t e, uint64_t* q, int) { const Entite x = numero(int((e - uint64_t(objets)) / 0x110)); q[0] = x.a, q[1] = x.b; };
    decor::g_type = 0x7FF600000000;

    static Lecteur l;
    l.P = std::make_unique<Prise>(), l.P->pistes.resize(2);
    for (Piste& p : l.P->pistes) p.genre = prise::Voiture, p.modele = 7;
    l.P->pistes[0].seul = true;
    auto acteur = [&](int e, int piste, bool rendu) {
        Acteur a{};
        a.e = numero(e), a.genre = prise::Voiture, a.piste = piste, a.modele = 7, a.cree = a.montre = true, a.rendu = rendu, a.p = {0, 1, 2, 0};
        l.parEntite[Lecteur::cle(a.e)] = int(l.acteurs.size()), l.acteurs.push_back(std::move(a));
    };
    auto chargements = [&](int de, int a) { int n = 0; for (int i = de; i < a; i++) n += monde[i].la; return n; };
    auto visibles = [&](int de, int a) { int n = 0; for (int i = de; i < a; i++) n += monde[i].la && monde[i].visible; return n; };

    // Presque pleine : un débris figé porte 90 objets, il reste 60 places.
    poser(0, 2, -1, true), acteur(0, 0, false);
    for (int i = 100; i < 190; i++) poser(i, 4, 0);
    tenues.occupees = 340;
    for (int k = 0; k < 40; k++) passage(l);
    printf("      presque pleine : au plus juste %d libres, %d objets encore là, %d visibles, %d remis à plus tard\n", auMoins, chargements(100, 190), visibles(100, 190), int(g_freinees.size()));
    verifier(!chutes && auMoins >= MENAGE - 1, "les places du jeu ne sont jamais entamées");
    verifier(!visibles(100, 190), "ce qui n'est pas encore retiré est caché");
    for (int k = 0; k < 150 && chargements(100, 190); k++) Sleep(100), passage(l);
    verifier(!chargements(100, 190) && !chutes, "tout finit par être retiré");
    for (int k = 0; k < 4; k++) passage(l);
    verifier(tenues.occupees == 340, "et toutes les places prises sont rendues");

    // Pleine : on ne prend rien, puis des places se libèrent.
    for (int i = 200; i < 230; i++) poser(i, 4, 0);
    tenues.occupees = 400;
    for (int k = 0; k < 40; k++) passage(l);
    verifier(!chutes && tenues.occupees == 400 && chargements(200, 230) == 30, "réserve pleine : aucune place prise");
    verifier(!visibles(200, 230), "et les objets restent cachés");

    // Un acteur rendu au jeu, toujours réserve pleine.
    poser(1, 2, -1), acteur(1, 1, true);
    auto a = [&]() -> Acteur& { return l.acteurs[1]; };
    verifier(!l.reprendre(a()) && a().rendu && a().cree && l.parEntite.count(Lecteur::cle(a().e)) && l.enTrop.empty(), "un acteur rendu n'est pas repris, et garde son rôle sans double");
    l.occupes.assign(2, 0), l.crees[1] = 2;
    poser(2, 2, -1), acteur(2, -1, true), l.occupes.assign(3, 0);
    l.oter(2);
    verifier(l.enTrop.size() == 1 && !monde[2].visible && !monde[2].solide && monde[2].fige, "un acteur ôté attend, ni vu ni touché, sans tomber");
    for (int k = 0; k < 20; k++) passage(l);
    verifier(l.enTrop.size() == 1 && !chutes, "et attend tant qu'il le faut");

    tenues.occupees = 300;
    verifier(l.reprendre(a()) && !a().rendu, "la place revenue, l'acteur rendu est repris");
    for (int k = 0; k < 150 && (chargements(200, 230) || monde[2].la); k++) Sleep(100), passage(l);
    for (int k = 0; k < 4; k++) passage(l);
    verifier(l.enTrop.empty() && !monde[2].la && !chargements(200, 230), "celui qui attendait et les objets sont retirés");
    verifier(tenues.occupees == 301, "il ne reste de pris que l'acteur repris");

    // Des places à volonté : ce qui part normalement n'est que caché, comme avant.
    poser(5, 2, -1), acteur(5, -1, false), l.occupes.assign(4, 0);
    l.oter(int(l.acteurs.size()) - 1);
    verifier(monde[5].part && !monde[5].visible && monde[5].solide && !monde[5].fige && l.enTrop.size() == 1, "ce que le jeu est en train de retirer n'est plus touché");
    for (int k = 0; k < 4; k++) passage(l);
    verifier(!monde[5].la && l.enTrop.empty(), "et il part");

    // Un passager ôté pendant que la réserve est pleine quitte son siège ; à la sortie du clip, il n'est pas remontré avec les passants.
    tenues.occupees = 400;
    poser(6, 3, -1), acteur(6, -1, true), l.acteurs.back().genre = prise::Ped, l.acteurs.back().auto_ = 0, l.occupes.assign(8, 0);
    l.oter(int(l.acteurs.size()) - 1);
    verifier(monde[6].leve && !monde[6].visible && monde[6].fige && g_ecartes.size() == 1, "un passager écarté quitte son siège");
    poser(7, 3, -1), monde[7].visible = false;
    population::g_ou = 0xF0, population::mettre(numero(6), population::Passant), population::mettre(numero(7), population::Passant);
    for (const Entite& e : l.enTrop) g_retour.ajouter(e);
    l.enTrop.clear(), g_fantomes.ouvrir();
    for (int k = 0; k < 16; k++) Sleep(100), avancer(), g_fantomes.tic(), g_retour.tic();
    verifier(monde[7].visible && !monde[6].visible && monde[6].la && g_retour.restes.size() == 1, "les passants reviennent, l'écarté reste caché");
    monde[6].visible = true;
    for (int k = 0; k < 3; k++) Sleep(210), avancer(), g_retour.tic();
    verifier(g_retour.restes.size() == 1 && !monde[6].visible && !chutes, "remontré par le jeu, il est caché de nouveau");
    g_retour.restes[0].fin = GetTickCount64() + 100;
    for (int k = 0; k < 3; k++) Sleep(210), avancer(), g_retour.tic();
    verifier(g_retour.restes.size() == 1, "tant que ses places manquent, le délai recule");
    tenues.occupees = 300;
    for (int k = 0; k < 14 && !g_retour.restes.empty(); k++) Sleep(210), avancer(), g_retour.tic();
    verifier(!monde[6].la && g_retour.restes.empty() && g_ecartes.empty() && tenues.occupees == 300, "la place revenue, il part et rien ne reste pris");
    population::g_ou = 0;

    // Abandonné pour de bon : sa place revient au jeu.
    poser(8, 2, -1, true), monde[8].mission = true, tenues.occupees = 301, rendrePlace(numero(8));
    verifier(tenues.occupees == 300 && !monde[8].mission && monde[8].fige, "abandonné, il rend sa place et ne tombe pas");
    tenues.occupees = 400, poser(11, 2, -1), g_retour.ajouter(numero(11)), g_retour.restes[0].limite = g_retour.restes[0].fin = GetTickCount64() + 500;
    for (int k = 0; k < 5; k++) Sleep(210), avancer(), g_retour.tic();
    verifier(g_retour.restes.empty() && !chutes, "mais pas pour toujours : à la limite, on renonce");

    // Même si le jeu oublie aussitôt qu'elle était à nous.
    oubli = true, tenues.occupees = 100, poser(12, 2, -1), acteur(12, -1, false), l.occupes.assign(12, 0);
    l.oter(int(l.acteurs.size()) - 1);
    verifier(monde[12].part && monde[12].solide && !monde[12].fige && g_ecartes.empty(), "et rien de ce qui part n'est touché, de mission ou plus");
    for (int k = 0; k < 4; k++) passage(l);
    verifier(!monde[12].la && l.enTrop.empty(), "il part aussi");
    oubli = false;

    // La caméra s'approche d'un véhicule rendu : repris à la place d'un plus lointain quand la réserve est juste, et sans va-et-vient.
    l.acteurs.clear(), l.parEntite.clear(), l.enTrop.clear();
    poser(20, 2, -1), acteur(20, 1, true), poser(21, 2, -1), acteur(21, 1, false), monde[21].mission = true;
    l.P->cams.resize(1), l.planLa = -3, l.regard = {}, l.permis_[1] = 90, l.crees[1] = 2, l.acteurs[0].p = {20, 0, 0, 0};
    auto echange = [&](int prises, float loin) {
        tenues.occupees = prises, l.acteurs[1].p = {loin, 0, 0, 0}, l.echangeA = l.soulageA = 0;
        l.echanger(), l.soulager();
        return !l.acteurs[0].rendu;
    };
    verifier(!echange(332, 30) && !l.acteurs[1].rendu, "68 places, l'autre est aussi près : rien ne bouge");
    verifier(!echange(356, 200), "44 places : plus de reprise");
    monde[21].mission = true, l.acteurs[1].rendu = false;
    verifier(echange(332, 200) && l.acteurs[1].rendu && tenues.occupees == 332, "68 places, l'autre est loin : un contre un");
    for (int k = 0; k < 5; k++) echange(tenues.occupees, 60);
    verifier(!l.acteurs[0].rendu && l.acteurs[1].rendu && tenues.occupees == 332, "et ils ne s'échangent plus ensuite, même à portée tous les deux");
    monde[20].mission = false, monde[21].mission = true, l.acteurs[0].rendu = true, l.acteurs[1].rendu = false, l.detailsMax = 150, l.details_ = 150;
    verifier(!echange(332, 200) && !l.acteurs[1].rendu, "plus de place pour les détails : aucun n'est rendu pour rien");
    l.detailsMax = 0, monde[20].la = false;
    verifier(!echange(332, 200) && !l.acteurs[1].rendu, "reprise impossible : non plus");

    // Ce qui presse va plus loin, mais pas jusqu'au bout.
    tenues.occupees = 370, poser(9, 2, -1), poser(10, 2, -1);
    verifier(!prendre(numero(9), L"essai") && prendre(numero(9), L"essai", true), "à 30 places, seul ce qui presse passe");
    tenues.occupees = 385;
    verifier(!prendre(numero(10), L"essai", true) && !chutes, "à 15, plus rien");

    // Le modèle voit bien une place de trop.
    tenues.occupees = 400, poser(3, 2, -1);
    { Entite x = numero(3); vh::appel(jeu::SET_ENTITY_AS_MISSION_ENTITY, x, true, true); }
    verifier(chutes == 1, "sans le frein, la réserve pleine ferait tomber le jeu");
    // Une demande refusée reste cinq minutes : ce qui arrive ensuite est à nous, ce qui était là avant ne l'est pas.
    for (int i = 0; i < N; i++) monde[i] = {}, places[i] = 0;
    tenues.occupees = 0, g_scripts = {77}, attentes.clear(), adoptes.clear();
    auto vehicule = [&](int i, uint64_t script) { poser(i, 2, -1), monde[i].mission = true, monde[i].script = script, monde[i].visible = false, tenues.occupees++; };
    auto refusee = [&] { Attente a{}; a.d.genre = prise::Voiture, a.d.modele = 7, a.d.p = {0, 1, 2, 0}, a.depuis = GetTickCount64(), a.finie = true, attentes.push_back(a); };
    auto ferme = [&] { retirerRetardataires(), avancer(), avancer(), avancer(); };
    auto copie = [&](int i, uint64_t script = 77) { vehicule(i, script), epingles::g_nes.push_back(numero(i)); };
    g_modelesDemandes.insert(7);
    vehicule(30, 77), noterDejaLa(), refusee(), ferme();
    verifier(monde[30].la, "clip fermé : le véhicule du joueur, là avant l'ouverture, reste");
    copie(31), ferme();
    verifier(monde[30].la && !monde[31].la && attentes.front().livree && epingles::g_nes.empty(), "la copie arrivée en retard part, elle seule, et n'est plus attendue");
    attentes.clear(), refusee(), vehicule(32, 77), ferme();
    verifier(monde[32].la && !attentes.front().livree, "né après, même modèle, même place, encore caché, mais d'un autre mod : il reste");
    attentes.clear(), refusee(), monde[32].visible = true, copie(33), monde[33].visible = true, ferme();
    verifier(monde[32].la && !monde[33].la, "la copie que le jeu a montrée entre-temps part aussi");
    copie(34, 5), ferme();
    verifier(monde[34].la && epingles::g_nes.empty(), "un script l'a reprise : elle est à lui");
    attentes.clear(), refusee(), copie(35), g_duMenu.insert(cleDe(numero(35))), ferme();
    verifier(monde[35].la, "sorti du menu : il reste");
    g_duMenu.clear(), ferme();
    verifier(!monde[35].la, "le même sans le menu : il part");
    g_modelesDemandes.clear(), copie(36), ferme();
    verifier(monde[36].la && epingles::g_nes.empty(), "un modèle qu'on n'a jamais demandé : pas à nous");
    g_modelesDemandes.insert(7), g_scripts.clear(), copie(37), ferme();
    verifier(monde[37].la, "aucune création réussie, rien ne dit qui la tient : elle reste");
    attentes.clear(), refusee(), epingles::g_nes = {numero(37)}, ferme();
    const bool garde = monde[37].la && epingles::g_nes.size() == 1;
    g_scripts = {77}, ferme();
    verifier(garde && !monde[37].la && epingles::g_nes.empty(), "mais on l'attend toujours : revue, et retirée dès qu'on sait qu'elle est à nous");
    attentes.clear(), refusee(), g_scripts = {77}, copie(38), noterDejaLa(), ferme();
    verifier(!monde[38].la, "arrivée juste avant qu'un autre clip s'ouvre : elle part quand même");
    attentes.clear(), g_dejaLa.clear(), refusee(), copie(40), g_partants.insert(cleDe(numero(40))), ferme();
    verifier(monde[40].la && !attentes.front().livree, "déjà en train de partir : on n'y touche plus");
    g_partants.clear(), epingles::g_nes.clear(), g_ecartes.clear();
    attentes.clear(), refusee(), g_retour.restes.clear(), tenues.occupees = 396, copie(41), monde[41].mission = false, ferme();
    verifier(monde[41].la && epingles::g_nes.empty() && g_retour.restes.size() == 1, "plus de place pour la reprendre : confiée au retour, qui réessaie");
    tenues.occupees = 0, g_retour.restes.clear(), g_ecartes.clear();
    attentes.clear(), copie(44), ferme();
    verifier(monde[44].la && epingles::g_nes.empty(), "même modèle, même script, et aucune demande à nous : à un autre mod, elle reste");
    refusee(), copie(45), g_nettoyage.conduites = {numero(45)}, ferme();
    verifier(monde[45].la && epingles::g_nes.empty(), "il est monté dedans : elle reste");
    g_nettoyage.conduites.clear(), copie(48, 5), derniere_ = numero(48), ferme(), derniere_ = {}, monde[48].script = 77, ferme();
    verifier(monde[48].la, "sa dernière voiture, qu'un script tenait : oubliée pour de bon, jamais supprimée plus tard");
    g_nettoyage.conduites.clear(), attentes.clear(), refusee(), copie(46), g_retour.temoin = numero(46), retirerRetardataires();
    verifier(monde[46].la && epingles::g_nes.size() == 1, "le témoin du retour : pas maintenant");
    g_retour.temoin = {}, ferme();
    verifier(!monde[46].la, "plus témoin : elle part");
    attentes.clear(), refusee(), vehicule(47, 77), attentes.front().vu = 1, attentes.front().e = numero(47), ferme();
    verifier(!monde[47].la, "reconnue pendant le clip, pas encore remise au lecteur quand il ferme : elle part");
    attentes.clear();
    epingles::Vue vue{};
    verifier(!epingles::revue(vue, 5, numero(42), 0) && epingles::g_nes.empty(), "une création finie, vue une fois : ViceHook la ramasse peut-être");
    verifier(epingles::revue(vue, 5, numero(42), 600) && epingles::g_nes.empty(), "revue aussitôt, le jeu a juste ramé : toujours pas");
    epingles::g_passages += 3;
    verifier(epingles::revue(vue, 5, numero(42), 0) && epingles::revue(vue, 5, numero(42), 0) && epingles::g_nes.size() == 1, "revue : abandonnée, notée une fois");
    verifier(!epingles::revue(vue, 5, numero(43), 0) && epingles::g_nes.size() == 1, "une autre à la même place de la table : tout recommence");
    verifier(!epingles::revue(vue = {}, 7, {}, 0) && (epingles::g_passages += 3, epingles::revue(vue, 7, {}, 0)) && epingles::g_nes.size() == 1, "ratée, rien n'est né : rien à noter");
    epingles::g_nes.clear();
    for (int i = 30; i < 49; i++) monde[i] = {};
    attentes.clear(), g_dejaLa.clear();

    // La voiture du joueur, que son script tient de nouveau : même modèle, même place et même script qu'une copie encore attendue. Prise pour elle, elle partait
    // juste après la fermeture ; la voiture d'un autre mod, prise pendant le clip, partait avec les copies.
    vehicule(60, 77), vehicule(61, 77), noterDejaLa(), refusee(), refusee();
    int pris = 0;
    retardataires([](uint64_t) { return false; }, [&](Attente&, Entite e) { pris++, supprimer(e); }), avancer(), avancer(), avancer();
    verifier(!pris && monde[60].la && monde[61].la, "clip ouvert : là avant lui, aucune des deux n'y joue un rôle");
    vehicule(62, 77), retardataires([](uint64_t) { return false; }, [&](Attente&, Entite e) { pris += e == numero(62) ? 1 : 100; });
    verifier(pris == 1, "née depuis, du modèle et à la place demandés : la copie, elle seule");
    attentes.clear(), adoptes.clear(), refusee(), refusee(), monde[62] = {}, ferme();
    verifier(monde[60].la && monde[61].la, "clip fermé, la copie pas encore venue : les deux restent");
    copie(63), ferme();
    verifier(monde[60].la && monde[61].la && !monde[63].la, "elle arrive : elle part, pas les deux autres");
    vehicule(64, 77), ferme();
    verifier(monde[64].la, "créée par le jeu après la fermeture : elle reste aussi");
    attentes.clear(), adoptes.clear(), vehicule(65, 77), noterDejaLa(), refusee(), session++, pris = 0;
    const auto autreClip = [&] { retardataires([](uint64_t) { return false; }, [&](Attente&, Entite e) { pris += e == numero(65) ? 1 : 100; }); };
    autreClip();
    const bool avantNotee = !pris;
    epingles::g_nes.push_back(numero(65)), autreClip();
    verifier(avantNotee && pris == 1, "née d'un clip fermé à l'instant, avant que la création la désigne : le clip suivant la reprend quand même");
    session--, epingles::g_nes.clear();
    for (int i = 60; i < 66; i++) monde[i] = {};
    attentes.clear(), adoptes.clear(), g_scripts.clear(), g_dejaLa.clear();

    listes::g_tenues = nullptr, poser(4, 2, -1), tenues.occupees = 0;
    verifier(!aLEtroit() && prendre(numero(4), L"essai"), "réserve illisible : comme avant");
    puts(rates ? "RATE" : "tout est bon");
    return rates;
}
