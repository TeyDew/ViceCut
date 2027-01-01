// L'aspect des véhicules (vehicle_look.h) : relu à l'enregistrement, complété à la relecture. Hors du jeu ; <dossier> <clip> : ouvre aussi une vraie prise.
#include <windows.h>
#include <cstdio>
#include <map>
#include "../core/recorder.h"
#include "../core/playback.h"
static int rates;
static void verifier(bool oui, const char* quoi) { printf("%s %s\n", oui ? "bien " : "ECHEC", quoi), rates += !oui; }
using aspect::Pieces;

/// Les pièces d'un véhicule du jeu : l'emplacement est la centaine. Demandées, elles se disent là tout de suite ; montées à l'image d'après, la première demandée gagne.
static std::vector<uint32_t> g_montees, g_attente, g_retraits;
static std::pair<uint32_t, uint32_t> g_support;  // la première porte la seconde
static void image() {
    for (uint32_t x : g_retraits) std::erase(g_montees, x);
    for (uint32_t x : g_attente) if (std::none_of(g_montees.begin(), g_montees.end(), [&](uint32_t y) { return y / 100 == x / 100; })) g_montees.push_back(x);
    g_attente.clear(), g_retraits.clear();
}
static Pieces dites() {
    Pieces r;
    for (uint32_t x : g_montees) if (!aspect::a(g_retraits, x)) r.push_back(x);
    for (uint32_t x : g_attente) if (!aspect::a(r, x)) r.push_back(x);
    return r;
}
static bool pareil(Pieces a, Pieces b) { return std::sort(a.begin(), a.end()), std::sort(b.begin(), b.end()), a == b; }
template <class T> static void met(std::vector<uint8_t>& o, const T& v) { o.insert(o.end(), reinterpret_cast<const uint8_t*>(&v), reinterpret_cast<const uint8_t*>(&v + 1)); }
struct Blocs {
    std::vector<uint8_t> o;
    Blocs() { const char t[17] = "REGIEPRISE\0\0\0\0\0"; o.assign(t, t + 16), met(o, uint32_t(7)); }
    void bloc(uint8_t type, const std::vector<uint8_t>& d) { o.push_back(type), met(o, uint16_t(d.size())), o.insert(o.end(), d.begin(), d.end()); }
    void vehicule(uint32_t id, uint64_t modele) { std::vector<uint8_t> d; met(d, id), met(d, uint8_t(1)), met(d, uint64_t(0)), met(d, uint64_t(0)), met(d, modele), met(d, uint16_t(0)); bloc(prise::Apparition, d); }
    void aspect(uint32_t id, const char* plaque, const Pieces& p, float de = -1) {
        std::vector<uint8_t> d;
        met(d, id);
        if (de >= 0) met(d, de);
        char q[16]{};
        strcpy_s(q, plaque), met(d, q);
        for (uint32_t x : p) met(d, x);
        bloc(de >= 0 ? prise::Aspect : prise::Pieces, d);
    }
};
Pieces g_vraie;
int main(int argc, char** argv) {
    {   // plaques de police et de taxi lues en jeu : le jeu tire leurs cinq derniers chiffres de la graine du véhicule
        const auto redit = [](const char* p) { graine::Tirage t{graine::de(p)}; int n = 0; while (n < 5 && t.chiffre() == p[3 + n] - '0') n++; return n; };
        int justes = 0, chiffres = 0;
        for (const char* p : {"23708032", "23714394", "23714629", "23717952", "23740448", "23740979", "23759730", "23759806", "27532513", "27542309", "27556668", "27596382", "53715647", "53734707", "53786872", "53796964", "74503696", "74543695", "74563961", "74589108"})
            justes += redit(p) == 5, chiffres += redit(p) >= 3;
        verifier(justes == 19 && chiffres == 20, "numéro de service : la graine le redonne, au moins ses trois chiffres du pare-chocs");
        int tous = 0;
        for (uint32_t g = 0; g < 0x10000; g += 37) {
            graine::Tirage t{uint16_t(g)};
            char p[9] = "237";
            for (int i = 3; i < 8; i++) p[i] = char('0' + t.chiffre());
            tous += redit(p) == 5;
        }
        verifier(tous == 0x10000 / 37 + 1, "aller et retour, pour toute graine");
        verifier(graine::de("JN0  52C") == graine::de("JN0  52C") && graine::de("JN0  52C") != graine::de("OS6  43J"), "une autre plaque : une graine à elle, toujours la même");
        int redites = 0, essais = 0;
        for (const char* forme : {"AA0  00A", "AAA 0000", "AA0A000A", " AA 000 "})
            for (uint32_t g = 0; g < 0x10000; g += 1009) {
                graine::Tirage t{uint16_t(g)};
                char p[9] = "";
                for (int i = 0; i < 8; i++) {
                    const uint32_t x = t.tirer();
                    p[i] = forme[i] == ' ' ? ' ' : forme[i] == '0' ? char('0' + x % 10) : char('A' + x % (!i && forme[3] == ' ' && forme[4] == ' ' ? 9 : 26));
                }
                if (p[0] == 'W') p[0] = 'X';
                const int r = graine::ordinaire(p);
                essais++, redites += r >= 0 && graine::donne(graine::Tirage{uint16_t(r)}, p);
            }
        verifier(redites == essais && graine::ordinaire("EK5  29H") == 7964, "plaque ordinaire : une graine qui la redonne, quelle que soit sa forme");
        verifier(graine::ordinaire("WA1  23B") < 0 && graine::ordinaire("23708032") < 0 && graine::ordinaire("") < 0 && graine::ordinaire("ab1  23c") < 0, "une plaque que le jeu ne tire pas : aucune graine");
        static uint8_t entite[0x200], code[]{0x80, 0x7F, 0x30, 2, 0x75, 7, 0x0F, 0xB7, 0x9F, 0xF8, 0, 0, 0};
        static int trouves;
        trouves = 0, vh::patternFind = [](const char*, int* n) -> void* { return *n = trouves, trouves ? code : nullptr; };
        const auto resoudre = place::g_resoudre;
        place::g_resoudre = [](const Entite*) -> uint8_t* { return entite; };
        entite[0x30] = 2;
        uint16_t lue = 0;
        verifier(!graine::poser({}, "23708032") && !memcmp(entite + 0xF8, &lue, 2), "code du jeu pas reconnu : rien d'écrit");
        trouves = 1, graine::g_ou = -1;
        const bool pose = graine::poser({}, "23708032");
        memcpy(&lue, entite + 0xF8, 2);
        verifier(pose && lue == graine::de("23708032") && !entite[0xF7] && !entite[0xFA], "la graine est à sa place, et rien d'autre ne bouge");
        verifier(graine::poser({}, "23708032", 0) && graine::lire({}) == 0 && graine::poser({}, "", 51234) && graine::lire({}) == 51234 && !graine::poser({}, "") && graine::lire({}) == 51234, "celle de la prise passe avant la plaque ; sans l'une ni l'autre, le jeu garde la sienne");
        entite[0x30] = 3;
        verifier(!graine::poser({}, "23714394") && graine::lire({}) < 0, "pas un véhicule : rien d'écrit, rien de lu");
        place::g_resoudre = nullptr;
        verifier(!graine::poser({}, "23714394"), "entité introuvable : rien d'écrit");
        place::g_resoudre = resoudre, vh::patternFind = nullptr, graine::g_ou = -1;
    }
    {   // une copie qui change de rôle change de plaque ; ViceHook, lui, n'écrit que sur un véhicule sans plaque
        alignas(16) static uint8_t entite[0x200], rendu[0x600];
        static bool dessine;
        static int demandes;
        static char file[16];
        const auto resoudre = std::exchange(place::g_resoudre, [](const Entite*) -> uint8_t* { return entite; });
        const auto fonction = std::exchange(listes::g_rendu, [](uint32_t) -> uint8_t* { return dessine ? rendu : nullptr; });
        const int etat = std::exchange(place::g_etat, 1), sue = std::exchange(listes::g_plaque, 0);
        listes::g_plaqueSure = false;
        const uint64_t lien = reinterpret_cast<uint64_t>(entite);
        memcpy(rendu + 8, &lien, 8), entite[0x30] = 2;
        vh::vehiclePlateGet = [](Entite, char* t, int) -> BOOL { if (dessine) for (int i = 0; i < 9; i++) t[i] = i == 8 ? 0 : rendu[0x508 + i] ? char(rendu[0x508 + i]) : ' ';
            return dessine; };
        vh::vehiclePlateSet = [](Entite, const char* t) -> BOOL {
            int64_t x;
            demandes++, memcpy(&x, rendu + 0x508, 8);
            if (!dessine) return strcpy_s(file, t), true;  // il garde la demande et dit oui
            if (x) return false;
            char m[8];
            memset(m, ' ', 8);
            for (size_t i = 0; i < 8 && t[i]; i++) m[i] = char(toupper(uint8_t(t[i])));
            return memcpy(rendu + 0x508, m, 8), true;
        };
        const auto ecrite = [](const char* t) { return !memcmp(rendu + 0x508, t, 8) && !rendu[0x507] && !rendu[0x510]; };
        listes::g_essais = 0;
        for (int i = 0; i < 6; i++) lecture::plaquer({}, "AB1  23C", -1);
        verifier(demandes == 6 && !rendu[0x508] && !strcmp(file, "AB1  23C"), "pas encore dessiné : ViceHook garde la demande");
        verifier(!listes::g_plaque, "six copies pas encore dessinées : la lecture des plaques n'est pas abandonnée");
        dessine = true;
        lecture::plaquer({}, "AB1  23C", -1);
        verifier(ecrite("AB1  23C"), "sans plaque : ViceHook l'écrit");
        lecture::plaquer({}, "DE4  56F", -1);
        verifier(ecrite("DE4  56F"), "déjà une plaque : elle est remplacée");
        const int avant = demandes;
        verifier(listes::replaquer({}, "vice 6") && ecrite("VICE 6  ") && demandes == avant, "texte court, en minuscules : mis comme le jeu l'écrit");
        verifier(!listes::replaquer({}, "") && !listes::replaquer({}, "TROP LONGUE") && !listes::replaquer({}, "A-B") && ecrite("VICE 6  "), "un texte refusé ne touche à rien");
        rendu[8] ^= 0x40;
        verifier(!listes::replaquer({}, "GH7  89I") && ecrite("VICE 6  "), "le dessin d'un autre véhicule : rien d'écrit");
        rendu[8] ^= 0x40, entite[0x30] = 3;
        verifier(!listes::replaquer({}, "GH7  89I") && ecrite("VICE 6  "), "pas un véhicule : rien d'écrit");
        entite[0x30] = 2, dessine = false;
        verifier(!listes::replaquer({}, "GH7  89I") && ecrite("VICE 6  "), "plus dessiné : rien d'écrit");
        dessine = true, listes::g_plaque = -1;
        verifier(!listes::replaquer({}, "GH7  89I") && ecrite("VICE 6  "), "lecture pas reconnue : rien d'écrit");
        listes::g_plaque = 1, listes::g_plaqueSure = false;
        vh::vehiclePlateGet = [](Entite, char* t, int) -> BOOL { return strcpy_s(t, 16, "XX0  00X"), true; };
        verifier(!listes::replaquer({}, "GH7  89I") && ecrite("VICE 6  "), "ViceHook lit autre chose que nous : rien d'écrit");
        place::g_resoudre = resoudre, listes::g_rendu = fonction, place::g_etat = etat, listes::g_plaque = sue, listes::g_essais = 0, vh::vehiclePlateGet = nullptr, vh::vehiclePlateSet = nullptr, listes::g_plaqueSure = false;
    }
    SetConsoleOutputCP(65001);
    const char vide[16] = "        ", texte[16] = "AB1  23C", autre[16] = "CD4  56E", nul[16] = "";
    for (uint32_t x = 100; x < 1000; x++) if (x / 100 != 9) aspect::g_places[x] = uint16_t(x / 100);  // la 900 : jamais vue montée
    {
        aspect::Suivi s;
        verifier(!s.relire({101}, texte, 1), "rien avant la première lecture");
        s.noter({101, 201}, vide);
        verifier(!s.relire({101, 201}, vide, 1) && !s.relire({101, 201}, vide, 2), "inchangé : rien à écrire");
        verifier(!s.relire({101, 201, 301}, vide, 3), "une pièce arrive : pas crue tout de suite");
        verifier(s.relire({101, 201, 301}, vide, 4) && s.gardees == Pieces{101, 201, 301} && s.vuesDe == 3, "relue pareille : écrite, depuis la première fois");
        verifier(!s.relire({101, 201, 301}, texte, 5) && s.relire({101, 201, 301}, texte, 6) && !memcmp(s.plaque, texte, 8), "la plaque arrive");
        verifier(!s.relire({101, 201, 301}, vide, 7) && !s.relire({101, 201, 301}, vide, 8) && !memcmp(s.plaque, texte, 8), "elle ne s'efface plus");
        verifier(!s.relire({101, 301}, texte, 9) && !s.relire({101, 301}, texte, 10) && s.gardees.size() == 3, "un pare-chocs perdu n'est pas un autre aspect");
        verifier(!s.relire({102, 301}, texte, 11) && s.relire({102, 301}, texte, 12) && pareil(s.gardees, {102, 301, 201}), "repeinte ensuite : le pare-chocs perdu reste dans la liste, l'ancienne peinture non");
        verifier(!s.relire({102, 301}, texte, 13) && !s.relire({102, 301}, texte, 14), "et plus rien à écrire");
        verifier(!s.relire({103, 301}, texte, 15) && !s.relire({104, 301}, texte, 16) && s.relire({104, 301}, texte, 17) && s.vuesDe == 16, "deux peintures essayées à la suite : seule celle qui reste");
        verifier(!s.relire({}, texte, 18), "illisible : ignorée");
        s.noter({101, 201}, texte), s.relire({101}, texte, 1), s.relire({101}, texte, 2);
        verifier(!s.relire({101, 202}, texte, 3) && s.relire({101, 202}, texte, 4) && pareil(s.gardees, {101, 202}), "un pare-chocs perdu, puis un autre à sa place : le nouveau seul");
        s.noter({101, 201}, texte), s.relire({201}, texte, 1);
        verifier(!s.relire({102, 201}, texte, 2) && s.relire({102, 201}, texte, 3) && pareil(s.gardees, {102, 201}), "peinture ôtée à une lecture, remise à la suivante : une seule");
        s.noter({101, 201}, vide);
        verifier(!s.relire({101}, texte, 1) && s.relire({101}, texte, 2) && pareil(s.gardees, {101, 201}) && !memcmp(s.plaque, texte, 8), "choc et plaque lus ensemble : la pièce reste");
        s.noter({101, 201}, texte);
        verifier(!s.relire({101, 301}, texte, 1) && s.relire({101, 301}, texte, 2) && pareil(s.gardees, {101, 201, 301}), "choc et pièce neuve lus ensemble : pareil");
        s.noter({901, 201}, texte), s.relire({201}, texte, 1);
        verifier(!s.relire({902, 201}, texte, 2) && s.relire({902, 201}, texte, 3) && pareil(s.gardees, {902, 201}), "places inconnues : une perte jamais confirmée ne reste pas");
        s.noter({}, nul);
        verifier(!s.relire({101}, vide, 1) && s.relire({101}, vide, 2), "arrivée sans aucune pièce : elles sont gardées dès qu'elles sont là");
    }
    {
        char a[16], b[16], c[16];
        aspect::inventer(a, 0xbf0a70c52349c98f, 1317), aspect::inventer(b, 0xbf0a70c52349c98f, 1317), aspect::inventer(c, 0xbf0a70c52349c98f, 1318);
        bool bon = strlen(a) == 8 && a[3] == ' ' && a[4] == ' ';
        for (int i : {0, 1, 7}) bon &= a[i] >= 'A' && a[i] <= 'Z';
        for (int i : {2, 5, 6}) bon &= a[i] >= '0' && a[i] <= '9';
        verifier(bon && !memcmp(a, b, 16) && memcmp(a, c, 8), "plaque inventée : forme du jeu, toujours la même, différente d'une voiture à l'autre");
        std::map<std::string, int> n;
        for (uint32_t i = 0; i < 5000; i++) aspect::inventer(a, 0xbf0a70c52349c98f, i), n[a]++;
        verifier(n.size() > 4995, "presque jamais deux pareilles");
        verifier(!aspect::lisible(vide) && !aspect::lisible(nul) && aspect::lisible(texte), "vide, nulle, écrite");
    }
    // La prise entière.
    wchar_t ou[MAX_PATH];
    GetTempPathW(MAX_PATH, ou);
    {
        Blocs b;
        std::vector<uint8_t> d;
        met(d, 0.0), b.bloc(prise::Image, d);
        for (uint32_t i = 1; i <= 8; i++) b.vehicule(i, i == 5 ? 99 : 7);
        b.aspect(1, vide, {101, 201});                    // finie de monter à 0,5 s, repeinte à 9 s, plaque connue à 12 s
        b.aspect(2, texte, {101, 202});                   // rien d'autre : comme une prise d'avant
        b.aspect(3, nul, {}), b.aspect(4, vide, {104, 204}), b.aspect(5, vide, {});
        b.aspect(6, vide, {}), b.aspect(6, vide, {106}, 20.f);
        b.aspect(7, "EK5  29H", {101, 202}), b.aspect(7, "WAOUH   ", {101, 202}, 20.f), b.aspect(8, "WAOUH   ", {101, 202}), b.aspect(8, "EK5  29H", {101, 202}, 20.f);
        b.aspect(1, vide, {102, 201, 301}, 0.5f), b.aspect(1, vide, {103, 201, 301}, 9.f), b.aspect(1, texte, {103, 201, 301}, 12.f), b.aspect(1, autre, {103, 201, 301}, 15.f);
        d.clear(), met(d, 1u), met(d, uint16_t(65535)), b.bloc(prise::Graine, d), d.clear(), met(d, 2u), met(d, uint8_t(7)), b.bloc(prise::Graine, d);
        b.o.insert(b.o.end(), {47, 5, 0, 1, 2, 3, 4, 5});  // coupé : ignoré
        for (int i = 1; i <= 30; i++) d.clear(), met(d, double(i)), b.bloc(prise::Image, d);
        d.clear(), met(d, 30.0), b.bloc(prise::Fin, d);
        FILE* f = nullptr;
        _wfopen_s(&f, (std::wstring(ou) + L"essai-aspect.prise").c_str(), L"wb");
        fwrite(b.o.data(), 1, b.o.size(), f), fclose(f);
        std::string raison;
        auto P = lecture::charger(ou, "essai-aspect", raison), Q = lecture::charger(ou, "essai-aspect", raison);
        verifier(P && Q && P->pistes.size() == 8, "prise ouverte");
        if (!P || !Q) return printf("%s\n", raison.c_str()), 1;
        const auto& p = P->pistes;
        verifier(p[0].pieces == Pieces{102, 201, 301} && p[0].aspects.size() == 2 && p[0].piecesA(8.9f)[0] == 102 && p[0].piecesA(9.1f)[0] == 103, "les pièces arrivées en retard valent depuis le début, la peinture change à 9 s");
        verifier(!memcmp(p[0].plaqueA(0), texte, 8) && !memcmp(p[0].plaqueA(10), texte, 8) && !memcmp(p[0].plaqueA(16), autre, 8), "la première plaque connue vaut depuis le début, la suivante à son heure");
        verifier(p[1].pieces == Pieces{101, 202} && p[1].aspects.empty() && !memcmp(p[1].plaque, texte, 8), "une prise d'avant : inchangée");
        verifier(!p[2].pieces.empty() && p[2].pieces == Q->pistes[2].pieces && !memcmp(p[2].plaque, Q->pistes[2].plaque, 8) && aspect::lisible(p[2].plaque), "sans pièces : celles d'une pareille, les mêmes à chaque ouverture");
        verifier(p[4].pieces.empty() && aspect::lisible(p[4].plaque), "seule de son modèle : rien d'inventé, sauf sa plaque");
        verifier(p[5].pieces == Pieces{106} && p[5].aspects.empty(), "pièces lues vingt secondes après : depuis le début");
        verifier(p[0].graine == 65535 && p[1].graine == graine::de(texte), "la graine de la prise, si elle y est entière ; sinon, celle de la plaque");
        verifier(p[6].graine == 7964 && p[7].graine == 7964 && !memcmp(p[7].plaqueA(0), "WAOUH   ", 8), "plaque changée pendant le clip, sur une voiture sans graine gardée : toujours la sienne");
        verifier(p[2].graine == Q->pistes[2].graine && p[2].graine == graine::de(p[2].plaque), "plaque inventée : toujours la même graine");
        using L = lecture::Lecteur;
        vh::getVehicleParts = [](Entite, uint32_t* t, int) { std::copy_n(g_vraie.begin(), g_vraie.size(), t); return int(g_vraie.size()); };
        verifier((g_vraie = {101, 202}, !L::repeinte(p[1])) && (g_vraie = {101, 305}, !L::repeinte(p[1])) && (g_vraie = {}, !L::repeinte(p[1])), "l'original toujours pareil, ou qui a perdu ou gagné une pièce, garde son rôle");
        verifier((g_vraie = {103, 202}, L::repeinte(p[1])) && L::repeinte(p[0]), "repeint depuis, ou pendant le clip : une copie le joue");
        verifier(p[2].piecesPretees && (g_vraie = {109, 209}, !L::repeinte(p[2])), "des pièces prêtées par une pareille ne disent rien de l'original");
        lecture::Piste tard = p[1];
        tard.aspects = {{5, {101, 202, 305}}, {12, {101, 305}}}, memcpy(tard.aspects[0].plaque, tard.plaque, 16), memcpy(tard.aspects[1].plaque, tard.plaque, 16), g_vraie = {101, 305};
        verifier(!L::repeinte(tard), "une pièce montée en retard ou perdue n'est pas une repeinte");
        const auto places = std::exchange(aspect::g_places, {});
        verifier(L::repeinte(p[0]) && (g_vraie = {103, 202}, !L::repeinte(p[1])), "places oubliées : dans le doute, une copie pour un changement du clip, pas pour le reste");
        aspect::g_places = places;
        auto C = lecture::charger(ou, "essai-aspect", raison);
        lecture::fusionner(*P, *C, 5, 1);
        verifier(P->pistes.size() == 16 && P->pistes[8].aspects[0].t == 14, "dans une piste ajoutée, les changements suivent son décalage");
        DeleteFileW((std::wstring(ou) + L"essai-aspect.prise").c_str());
    }
    // Ce que l'on redemande au jeu.
    vh::getVehicleParts = [](Entite, uint32_t* t, int cap) { const Pieces p = dites(); const int n = std::min(int(p.size()), cap); std::copy_n(p.begin(), n, t); return n; };
    vh::addVehiclePart = [](Entite, uint32_t x) -> BOOL { return g_attente.push_back(x), true; };
    vh::removeVehiclePart = [](Entite, uint32_t x) -> BOOL { std::erase(g_attente, x), g_retraits.push_back(x);
        if (x == g_support.first) g_retraits.push_back(g_support.second);
        return true; };
    const Entite e{1, 1};
    {
        g_montees = {101, 201}, g_attente = {305};  // la peinture tirée au sort par le jeu attend déjà
        g_attente.push_back(301);
        g_retraits.clear();
        verifier(aspect::difference({101, 201, 301}, dites()).empty(), "demandée : le jeu la dit déjà là");
        image();
        verifier(pareil(g_montees, {101, 201, 305}), "à l'image d'après, celle du sort a gagné");
        verifier(lecture::ajuster(e, {101, 201, 301}) == 2, "un peu après, on s'en aperçoit");
        image();
        verifier(pareil(g_montees, {101, 201, 301}) && !lecture::ajuster(e, {101, 201, 301}), "et elle a la bonne");
        g_montees = {101, 301};
        const Pieces avant{101, 201, 301}, apres{101, 201, 302};
        verifier(lecture::ajuster(e, apres, &avant) == 2, "repeinte après un choc");
        image();
        verifier(pareil(g_montees, {101, 302}), "seule la peinture change, le pare-chocs perdu ne revient pas");
        g_montees.clear();
        verifier(lecture::ajuster(e, apres) == -1 && g_attente.empty(), "le jeu ne dit rien : rien demandé, à revoir");
        g_montees = {101, 201, 501};
        verifier(!lecture::ajuster(e, {101, 201}), "une pièce en trop qui ne gêne pas reste");
        g_montees = {101, 501};
        verifier(lecture::ajuster(e, {101, 901}, nullptr, true) == 1 && g_retraits.empty(), "une pièce inconnue refusée plusieurs fois : le reste n'est plus ôté"), g_attente.clear();
        g_montees = {101, 205, 501}, g_support = {205, 501};
        verifier(lecture::ajuster(e, {101, 201, 501}) == 2, "pare-chocs à changer");
        image(), g_support = {};
        verifier(pareil(g_montees, {101, 201, 501}), "ce qu'il portait revient avec le bon");
        g_montees = {101};
        verifier(!lecture::ajuster(e, {}), "aspect inconnu : on n'y touche pas");
    }
    if (argc > 2) {
        std::string raison;
        const std::string d = argv[1];
        auto P = lecture::charger(std::wstring(d.begin(), d.end()), argv[2], raison), Q = lecture::charger(std::wstring(d.begin(), d.end()), argv[2], raison);
        if (!P || !Q) return printf("ECHEC %s\n", raison.c_str()), 1;
        int n = 0, sans = 0, plaques = 0, change = 0, autres = 0;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const auto &p = P->pistes[i], &q = Q->pistes[i];
            if (p.genre != prise::Voiture) continue;
            n++, sans += p.pieces.empty(), plaques += aspect::lisible(p.plaque), change += int(p.aspects.size()), autres += p.pieces != q.pieces || memcmp(p.plaque, q.plaque, 16);
        }
        printf("%s : %d véhicules, %d sans pièces, %d avec une plaque, %d changements en route\n", argv[2], n, sans, plaques, change);
        verifier(n && plaques == n && !autres, "chaque véhicule a une plaque, la même à la deuxième ouverture");
    }
    return printf(rates ? "%d ECHEC\n" : "tout est bon\n", rates), rates;
}
