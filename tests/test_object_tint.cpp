// La couleur des objets (recorder.h, playback.h), hors du jeu : deux caisses du même modèle, une bleue et une beige, étaient vertes à la relecture.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
using namespace lecture;
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }

static int couleurs[8], poses;  // par entité
static size_t disparu = 99;
static bool rendLaPremiere;     // peint avant d'être dessiné : le jeu remet la première
static uint64_t id, args[16], ret[4];
static int nArgs;
static uint64_t* appeler() {
    memset(ret, 0, sizeof ret);
    const size_t i = args[0] & 7;
    if (id == jeu::GET_OBJECT_TINT_INDEX) ret[0] = uint32_t(couleurs[i]);
    else if (id == jeu::SET_OBJECT_TINT_INDEX) couleurs[i] = std::exchange(rendLaPremiere, false) ? 0 : int(args[2]), poses++;
    else if (id == jeu::DOES_ENTITY_EXIST) ret[0] = i != disparu;
    return ret;
}
template <class T> static void met(std::vector<uint8_t>& o, const T& x) { o.insert(o.end(), reinterpret_cast<const uint8_t*>(&x), reinterpret_cast<const uint8_t*>(&x) + sizeof x); }
template <class T> static void bloc(std::vector<uint8_t>& o, uint8_t t, const T& x) { o.push_back(t), met(o, uint16_t(sizeof x)), met(o, x); }
#pragma pack(push, 1)
struct Ne { uint32_t id; uint8_t genre; Entite e; uint64_t modele; uint8_t joueur, mission; };
struct Ou { uint32_t id; float v[6]; };
#pragma pack(pop)

int main() {
    SetConsoleOutputCP(65001);
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++ & 15] = x; };
    vh::nativeCall = appeler;

    static prise::Enregistreur E;
    prise::Suivi a{1, prise::Objet, {1, 9}}, b{2, prise::Objet, {2, 9}}, c{3, prise::Objet, {3, 9}};
    couleurs[1] = 4, couleurs[3] = -1;
    E.garderTeinte(a), E.garderTeinte(b), E.garderTeinte(c);
    const size_t un = E.lot.size() / 2;
    verifier(un == 11, "les deux caisses sont notées, même à la première couleur ; pas l'objet sans couleur");
    E.garderTeinte(a), E.garderTeinte(b);
    verifier(E.lot.size() == 2 * un, "rien de neuf : rien de plus");
    couleurs[2] = 7, E.garderTeinte(b);
    verifier(E.lot.size() == 3 * un, "peinte après sa naissance : notée à ce moment-là");
    couleurs[2] = -1, E.garderTeinte(b), couleurs[2] = 7;
    verifier(E.lot.size() == 3 * un, "plus de couleur à lire : la dernière reste");

    std::vector<uint8_t> o;
    const char entete[17] = "REGIEPRISE\0\0\0\0\0";
    o.assign(entete, entete + 16), met(o, uint32_t(7)), bloc(o, prise::Image, 0.0);
    for (uint32_t i = 1; i <= 3; i++) bloc(o, prise::Apparition, Ne{i, prise::Objet, {i, 9}, 77, 0, 0}), bloc(o, prise::Position, Ou{i, {float(i) * 9, 0, 1, 0, 0, 0}});
    o.insert(o.end(), E.lot.begin(), E.lot.end());
    bloc(o, prise::Teinte, std::pair<uint32_t, int32_t>(3, 9999));
    bloc(o, prise::Image, 1.0), bloc(o, prise::Fin, 1.0);
    wchar_t t[MAX_PATH];
    GetTempPathW(MAX_PATH, t);
    const std::wstring f = std::wstring(t) + L"essai-teinte.prise";
    { std::ofstream s(f.c_str(), std::ios::binary); s.write(reinterpret_cast<const char*>(o.data()), std::streamsize(o.size())); }
    std::string raison;
    auto P = charger(t, "essai-teinte", raison);
    DeleteFileW(f.c_str());
    verifier(P && P->pistes.size() == 3, "la prise se lit");
    if (!P || P->pistes.size() != 3) return printf("%s\n1 ECHEC\n", raison.c_str()), 1;
    verifier(P->pistes[0].teinte == 4 && P->pistes[1].teinte == 7, "chaque caisse a la sienne");
    verifier(P->pistes[2].teinte == -1, "une couleur impossible est laissée de côté");

    static Lecteur l;
    l.P = std::move(P);
    Acteur x{};
    x.e = {5, 9}, x.genre = prise::Objet, x.cree = true, x.gele = true, x.piste = 0;
    rendLaPremiere = true;
    l.tenirObjet(x);
    verifier(couleurs[5] == 0, "le jeu lui rend la première");
    l.tenirObjet(x);
    verifier(couleurs[5] == 4, "on y revient");
    poses = 0, l.tenirObjet(x);
    verifier(!poses, "elle l'a gardée : on n'y touche plus");
    x.piste = 1, l.tenirObjet(x);
    verifier(couleurs[5] == 7, "la copie resservie prend la couleur de l'autre");
    x.piste = 2, l.tenirObjet(x);
    verifier(couleurs[5] == 0, "et revient à la première pour qui n'en a pas");
    Acteur vrai{};
    vrai.e = {6, 9}, vrai.genre = prise::Objet, vrai.decor = vrai.gele = true, vrai.piste = 0, couleurs[6] = 2, poses = 0;
    l.tenirObjet(vrai);
    verifier(!poses && couleurs[6] == 2, "un vrai objet garde la sienne");

    // Une ancienne prise ne dit rien : l'original, encore sur la carte, donne la couleur.
    Racine q;
    q.carte = {7, 9}, couleurs[7] = 3, l.P->racines.push_back(q);
    Piste& p = l.P->pistes[2];
    p.racine = 0, p.acteur = 0;
    l.acteurs.push_back(x);
    Acteur& y = l.acteurs[0];
    Racine& r = l.P->racines[0];
    const auto passer = [&] { poses = 0, l.tenirObjet(y), l.noterTeinte(r, p); };  // dans l'ordre du jeu
    couleurs[7] = 0, l.noterTeinte(r, p), couleurs[7] = 3, l.noterTeinte(r, p);
    verifier(p.teinte == -1 && r.teinteA, "pas encore peint par le jeu : rien n'est retenu, et pas relu à chaque passage");
    r.teinteA = 0, disparu = 7, l.noterTeinte(r, p), disparu = 99;
    verifier(p.teinte == -1, "original disparu : pas lu");
    r.teinteA = 0;
    p.acteur = -1, l.noterTeinte(r, p), p.acteur = 0;
    verifier(p.teinte == 3, "ancienne prise : l'original est lu avant même que sa copie arrive");
    passer();
    verifier(couleurs[5] == 3, "la copie a sa couleur dès son premier passage");
    passer();
    verifier(!poses && couleurs[5] == 3, "et plus rien ne la repeint");
    p.racine = -1, passer(), passer();
    verifier(!poses && couleurs[5] == 3, "chargement d'un véhicule, sans racine à lui : pareil");
    y.piste = 1, p.teinte = -1, passer(), passer();
    verifier(!poses && couleurs[5] == 7, "la copie resservie garde la couleur de celle qu'elle joue, pas de l'autre");
    y.piste = 2, p.racine = 0, p.teinte = 0, passer(), passer();
    verifier(!poses && couleurs[5] == 0, "puis celle que la prise dit première, sans son original");
    p.teinte = 6, couleurs[7] = 3, passer(), passer();
    verifier(!poses && couleurs[5] == 6, "la prise l'emporte sur l'original");
    p.arme = true, p.teinte = 2, passer(), p.arme = 0, p.lancee = 1, l.tenirObjet(y);
    verifier(!poses && couleurs[5] == 6, "une arme a ses propres couleurs : pas touchée");
    printf("%d ECHEC\n", rates);
    fflush(stdout), ExitProcess(UINT(rates));
}
