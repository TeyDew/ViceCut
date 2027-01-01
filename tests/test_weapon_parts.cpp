// Lire et changer les pièces d'une arme dans un faux inventaire : deux pistolets et une M4, avec un canon décroché resté dans la liste.
#include "../core/weapon_parts.h"

#include <cstdio>
#include <map>

constexpr uint32_t REFUSEE = 0xBAD;
static int fautes;
struct Chose { uint64_t dans; uint32_t quoi, ou; bool enPlace; };
static std::map<uint64_t, Chose> sac;
static uint64_t id, args[16], r[2];
static int nArgs, appels, echecs;
static uint64_t enMain;
static int demandes, jetees, neufs = 1000;
static std::vector<monture::Ligne> lignes;
static int sourd;   // il n'accroche plus rien
static int retard;  // après combien d'images le jeu fait ce qu'on lui demande
static std::vector<std::pair<int, Chose>> enRoute;
static void livrer() {
    for (auto& [t, x] : enRoute) if (t-- <= 0) sac[uint64_t(neufs++)] = x;
    std::erase_if(enRoute, [](const auto& q) { return q.first < 0; });
}
static void verifier(bool bon, const char* quoi) { printf("%s %s\n", bon ? "bien " : "ECHEC", quoi), echecs += !bon; }
static uint64_t cleEn(int k) { return *reinterpret_cast<const uint64_t*>(args[k]); }
static void rendre(int k, uint64_t c) {
    monture::Objet o;
    const Chose& x = sac[c];
    o.cle[0] = uint32_t(c), o.cle[2] = 7, o.quoi = x.quoi, o.dans[0] = uint32_t(x.dans), o.dans[2] = 7, o.ou = x.ou, o.accroche = x.enPlace;
    memcpy(reinterpret_cast<void*>(args[k]), &o, sizeof o), r[0] = 1;
}
static uint64_t* appeler() {
    r[0] = r[1] = 0, appels++;
    if (id == jeu::INVENTORY_GET_INVENTORY_ID_FROM_PED) r[0] = args[0] == 1 ? 0xffffffffa10001d5 : 0;
    if (id == jeu::GET_PED_WEAPON_GUID_AT_ATTACH_POINT && enMain && !args[3]) reinterpret_cast<uint64_t*>(args[2])[0] = enMain, reinterpret_cast<uint64_t*>(args[2])[1] = 7, r[0] = 1;
    if (id == jeu::INVENTORY_EQUIP_ITEM_WITH_GUID && sac.count(cleEn(1))) {
        Chose& x = sac[cleEn(1)];
        if (args[2]) for (auto& [c, y] : sac) if (y.dans == x.dans && y.ou == x.ou && y.enPlace && &y != &x) fautes++;
        x.enPlace = args[2] & 1 && !sourd, r[0] = uint64_t(++demandes);
    }
    if (id == jeu::INVENTORY_TRANSACTION_BEGIN) lignes.clear(), r[0] = 3;
    if (id == jeu::INVENTORY_TRANSACTION_ADD) {
        const auto& l = *reinterpret_cast<const monture::Ligne*>(args[1]);
        fautes += args[0] != 3 || static_cast<const uint64_t*>(l.genre)[2] != 0xD21B3990DF027728 || l.suite, lignes.push_back(l);
    }
    if (id == jeu::INVENTORY_TRANSACTION_COMMIT) {
        for (const auto& l : lignes) if (l.quoi != REFUSEE) enRoute.push_back({retard, {l.dans[0], l.quoi, l.ou, false}}); else jetees++;
        if (!retard) livrer();
        r[0] = uint64_t(++demandes);
    }
    if (id == jeu::INVENTORY_GET_INVENTORY_ITEM && sac.count(cleEn(1))) rendre(2, cleEn(1));
    if (id == jeu::INVENTORY_GET_INVENTORY_ITEM_CHILD) {
        uint64_t n = args[2];
        for (const auto& [c, x] : std::map(sac)) if (x.dans == cleEn(1) && !n--) return rendre(3, c), r;
    }
    return r;
}
int main() {
    vh::nativeInit = [](uint64_t x) { id = x, nArgs = 0; };
    vh::nativePush64 = [](uint64_t x) { args[nArgs++] = x; };
    vh::nativeCall = appeler;
    const uint32_t M4 = 0x298D4E30, K17 = 0x5875B5DC;
    sac = {{1, {0, 9, 0, true}}, {2, {1, K17, 5, true}}, {3, {1, M4, 5, true}}, {10, {3, 0xCA5732BE, 0x57D30765, true}}, {11, {10, 0x2B2BF784, 0xDFC84584, false}},
           {12, {10, 0x4FE8C0F5, 0xDFC84584, true}}, {13, {10, 0x456F700D, 0xA6768E58, true}}, {20, {2, 0x8926A49B, 0xBE0CA251, true}}, {21, {20, 0x5FF0D82F, 0x0A8F7D14, true}}};
    enMain = 3;
    const Entite lui{1, 2};
    using L = std::vector<monture::Piece>;
    const L m4{{0x57D30765, 0xCA5732BE}, {0xA6768E58, 0x456F700D}, {0xDFC84584, 0x4FE8C0F5}}, k17{{0x0A8F7D14, 0x5FF0D82F}, {0xBE0CA251, 0x8926A49B}};
    verifier(monture::lire(lui, M4) == m4, "la M4 en main : ses pieces, sans le canon decroche");
    verifier(monture::lire(lui, K17).empty(), "le pistolet range : rien, le jeu nomme parfois l'arme d'apres");
    sac[4] = {1, K17, 6, true}, sac[40] = {4, 0x8926A49B, 0xBE0CA251, true}, sac[41] = {40, 1, 0x0A8F7D14, true}, enMain = 2;
    verifier(monture::lire(lui, K17) == k17, "deux pistolets : celui qu'il a en main");
    enMain = 4;
    verifier(monture::lire(lui, K17) == L{{0x0A8F7D14, 1}, {0xBE0CA251, 0x8926A49B}}, "puis l'autre");
    verifier(monture::lire(Entite{5, 0}, K17).empty() && monture::lire(lui, 0).empty(), "sans inventaire, ou sans arme : rien");
    appels = 0, enMain = 0;
    verifier(monture::lire(lui, M4).empty() && appels == 2, "les mains vides : rien");

    const monture::Cle une{3, 7};
    const int ici = monture::sacDe(lui);
    std::set<monture::Piece> dites;
    const auto ajuster = [&](const L& l) { return monture::ajuster(ici, une, l, dites); };
    enMain = 3, demandes = 0;
    verifier(ajuster(m4) == 0 && !demandes, "elle a deja les bonnes pieces : rien n'est demande");
    const L autre{{0x57D30765, 0xCA5732BE}, {0x908FD4AE, 0x8D265C55}, {0xDFC84584, 0x2B2BF784}};
    verifier(ajuster(autre) == 4 && ajuster(autre) == 1 && ajuster(autre) == 0 && monture::lire(lui, M4) == autre && sac[11].enPlace,
             "le canon qu'elle avait deja revient, le viseur s'en va, la lampe est neuve et s'accroche ensuite");
    verifier(lignes.size() == 1 && lignes[0].quoi == 0x8D265C55 && lignes[0].ou == 0x908FD4AE && lignes[0].dans[0] == 10 && lignes[0].dans[2] == 7 && lignes[0].combien == 1,
             "la lampe est demandee dans son emplacement du chassis");
    verifier(ajuster(m4) == 4 && monture::lire(lui, M4) == m4, "et retour");
    L refus = m4;
    refus.push_back({0x0B2C9AD2, REFUSEE});
    verifier(ajuster(refus) == 1 && jetees == 1 && monture::lire(lui, M4) == m4, "une piece que le jeu refuse : le reste ne bouge pas");
    demandes = 0;
    verifier(ajuster(k17) == -1 && !demandes, "un autre chassis : on n'y touche pas");
    verifier(!fautes, "jamais deux pieces au meme endroit, et des demandes bien formees");

    int temps = 0;
    const auto passer = [&] { livrer(), temps += 16; return true; };
    const auto heure = [&] { return temps; };
    const L neuve{{0x15CEBAD3, 0x77}, {0x57D30765, 0xCA5732BE}, {0xA6768E58, 0x99}, {0xDFC84584, 0x88}};
    const size_t avant = sac.size();
    retard = 50;
    L eues;
    verifier(monture::monter(lui, M4, neuve, eues, passer, heure) && eues == neuve && monture::lire(lui, M4) == neuve && sac.size() == avant + 3 && enRoute.empty(),
             "le jeu met 50 images : chaque piece neuve n'est fabriquee qu'une fois, puis accrochee");
    L moitie = m4;
    moitie[2].quoi = REFUSEE, moitie.push_back({0x0B2C9AD2, REFUSEE});
    verifier(monture::monter(lui, M4, moitie, eues, passer, heure) && eues == L{m4[0], m4[1], {0xDFC84584, 0x88}} && monture::lire(lui, M4) == eues, "un canon refuse : elle garde le sien, et prend le reste");
    L rien = eues;
    rien[2].quoi = REFUSEE;
    verifier(!monture::monter(lui, M4, rien, eues, passer, heure) && monture::lire(lui, M4) == eues && eues[2].quoi == 0x88, "rien n'a abouti : elle est comme avant, et on n'en conclut rien");
    verifier(!monture::monter(lui, M4, k17, eues, passer, heure) && !monture::monter(lui, K17, k17, eues, passer, heure) && !fautes, "un autre chassis, ou une arme pas en main : rien");
    L change = eues = monture::lire(lui, M4);
    change[2].quoi = 0x55, retard = 100000, sourd = 1;
    verifier(!monture::monter(lui, M4, change, eues, passer, heure), "le jeu traine, canon decroche et pas revenu : ce n'est pas ce qu'il accepte");
    sourd = 0, enRoute.clear(), retard = 50;
    for (auto& [c, x] : sac) if (x.quoi == 0x88) x.enPlace = true;
    int images = 0;
    verifier(!monture::monter(lui, M4, {m4[0], {0xDFC84584, 0x66}}, eues, [&] { return ++images < 3; }, heure) && images == 3, "on arrete quand il faut");

    sac[30] = {10, 1, 1, true}, sac[1].dans = 30;
    for (uint64_t k = 100; k < 200; k++) sac[k] = {10, uint32_t(k), 0x1000, true};
    verifier(monture::lire(lui, M4).size() <= size_t(monture::AU_PLUS), "une liste sans fin s'arrete");
    using E = monture::Essais;
    const auto quand = [](E e, bool la, bool copie, bool serre, int parEssai) { for (int k = 1; k < 200; k++) if (e.rate(la, copie, serre, 1000 + (k - 1) * parEssai)) return k; return 0; };
    verifier(quand({}, true, true, false, 8) == 10, "une copie qui l'a sans la prendre : deux secondes, pas douze");
    verifier(quand({}, true, true, false, 1) == 60 && quand({}, true, true, false, 4) == 16, "un export lent : elle a le temps de venir");
    verifier(quand({}, true, true, true, 8) == 60 && quand({}, true, false, false, 8) == 60, "peu de places, ou le vrai joueur : on attend encore");
    verifier(quand({}, false, true, false, 8) == 12 && quand({}, false, true, true, 1) == 12 && quand({}, false, false, false, 8) == 3, "celui qui ne l'a pas : comme avant");
    E e;
    for (int k = 0; k < 11; k++) e.rate(false, true, false, k * 8);
    verifier(!e.rate(true, true, false, 88) && quand(e, true, true, false, 8) == 9, "donnee au dernier moment : elle a ses dix essais");
    e.zero(), e.rate(true, true, false, 0), e.rate(false, true, false, 8);
    verifier(!e.rate(true, true, false, 16) && e.n == 3, "perdue puis reprise : le compte ne repart pas sans fin");
    e.zero();
    for (int k = 0; k < 30; k++) e.rate(true, true, true, k * 8);
    verifier(e.rate(true, true, false, 240), "des places se liberent : refaite tout de suite");
    for (int combien : {15, 60}) {
        e.zero(), e.lien(true);
        for (int k = 0; k < combien; k++) e.rate(true, true, false, k * 8);
        e.lien(true);
        const int reste = e.n;
        e.lien(false);
        verifier(reste == combien && !e.n && !e.assez() && !e.rate(true, true, false, 900), "l'objet qu'elle avait est parti : on la redemande");
    }

    printf("%d ECHEC\n", echecs);
    return echecs != 0;
}
