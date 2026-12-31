// Les objets de la carte (props.h) et les pièces sans os (attachment.h), sur une fausse réserve du jeu.
#include <windows.h>
#include <cstdio>
#include "../core/recorder.h"
#include "../core/playback.h"
static int ko; 
#define V(x) do { if (!(x)) printf("ECHEC ligne %d : %s\n", __LINE__, #x), ko++; } while (0)
static uint8_t pool[64 * 0x110]; static uint32_t dr[64];
static void objet(int i, uint64_t mod, uint64_t guid, float x, float y, bool peut, bool fixe, bool forme, float lacet = 0) {
    uint8_t* e = pool + i * 0x110; memset(e, 0, 0x110); e[0x30] = 4; e[0x31] = 2; e[0x32] = peut ? 0x22 : 0; e[0x34] = fixe ? 7 : 6; e[0xB0] = forme ? 0x10 : 0;
    memcpy(e + 0x20, &mod, 8); memcpy(e + 0xA8, &guid, 8);
    float m[16]{}; m[0] = cosf(lacet), m[1] = sinf(lacet), m[4] = -sinf(lacet), m[5] = cosf(lacet), m[10] = 1;
    int16_t c[2]{int16_t(floorf(x / 32)), int16_t(floorf(y / 32))}; m[12] = x - 32 * c[0], m[13] = y - 32 * c[1], m[14] = 2; memcpy(m + 15, c, 4); memcpy(e + 0x40, m, 64);
    dr[i] = 0x1FFFF;
}

static uint32_t __fastcall fauxOs(const attache::Contexte* c) { return c->garde ? 3 : *(const uint32_t*)c->piece; }
static int ajoutes, masques;
static void __fastcall vraiAjouter(void*, const uint8_t*, const uint8_t*) { ajoutes++; }
static void __fastcall vraiMasque(attache::Contexte*, uint32_t* c, uint16_t* p, uint8_t) { masques++; c[0] = 1, *p = 0; }
int main() {
    listes::Entete h{pool, 0x110, 64, 6, 0, 0, 0, dr, 0x1FFFF, 0}; listes::Entete* ph = &h; listes::g_liste[2] = &ph;
    listes::g_poignee = [](uint64_t e, uint64_t* q, int mode) { if (mode == 2 || ((uint8_t*)e)[8]) ((uint8_t*)e)[8] = 1, q[0] = e & 0xFFFFFF | 0x100000000ull, q[1] = 0x200000001ull; };
    objet(0, 111, 9001, -2329.98f, -5551.59f, false, false, false, 0.5f);  // panneau d'origine, endormi
    objet(1, 111, 9002, -2331.f, -5552.f, true, true, true);                // un autre, debout et réveillé, plus près
    objet(2, 111, 0, -2330.5f, -5552.f, true, false, true);                 // le tombé
    objet(3, 222, 0, -2330.f, -5552.f, true, true, true);                   // sans identifiant mais fixé : pas bousculé
    objet(4, 333, 0, -2330.f, -5552.f, false, false, true);                 // inerte
    objet(63, 111, 9003, 5000.f, 5000.f, true, true, true);                 // au bout de la réserve
    int tous = 0, cartes = 0, libres = 0, dort = 0; for (uint32_t k = 0; k < 4; k++) decor::parcourir([&](const decor::Vu& v) { tous++, cartes += v.identifiant != 0, libres += v.peut && !v.identifiant, dort += v.endormi; }, k, 4);
    V(tous == 6); V(cartes == 3); V(libres == 2); V(dort == 1);
    decor::Recherche q{111, {-2330.5f, -5552.f, 2}, 8}; decor::origines(&q, 1);
    V(q.o.identifiant == 9001); V(fabsf(q.o.r[2] - 0.5f) < 1e-3f); V(fabsf(q.o.p[0] + 2329.98f) < 0.01f);
    decor::Recherche q2{222, {-2330.f, -5552.f, 2}, 8}; decor::origines(&q2, 1); V(!q2.o.e);
    objet(0, 111, 9001, -2329.98f, -5551.59f, true, true, true); decor::Recherche q3{111, {-2330.9f, -5552.f, 2}, 8}; decor::origines(&q3, 1); V(q3.o.identifiant == 9002);
    V(bool(decor::numero(pool)));
    // a-t-il bougé ? 1 cm non, 5 cm oui, 6 degrés oui ; et accroché à autre chose, il n'est plus dans la liste
    decor::Vu av{}, ap{}; V(decor::voir(pool + 0x110, av));
    objet(1, 111, 9002, -2331.01f, -5552.f, true, true, true); decor::voir(pool + 0x110, ap); V(!decor::bouge(av.p, av.axes, ap));
    objet(1, 111, 9002, -2331.05f, -5552.f, true, true, true); decor::voir(pool + 0x110, ap); V(decor::bouge(av.p, av.axes, ap));
    objet(1, 111, 9002, -2331.f, -5552.f, true, true, true, 0.1f); decor::voir(pool + 0x110, ap); V(decor::bouge(av.p, av.axes, ap));
    objet(1, 111, 9002, -2331.f, -5552.f, true, true, true); pool[0x110 + 0x31] |= 4; V(!decor::voir(pool + 0x110, ap)); pool[0x110 + 0x31] = 2;
    // une page illisible n'arrête pas tout
    listes::Entete g = h; g.places = 128; ph = &g; g.occupees = 100; int n2 = 0; static uint32_t d2[128]; memcpy(d2, dr, sizeof dr); d2[100] = 0x1FFFF; g.drapeaux = d2; 
    decor::parcourir([&](const decor::Vu&) { n2++; }); V(n2 >= 4);
    // attache
    attache::g_os = fauxOs, attache::g_vraiAjouter = vraiAjouter, attache::g_vraiMasque = vraiMasque;
    uint32_t bonne[2]{12, 0}, mauvaise[2]{0xFFFFFFFF, 0}; attache::ajouter(nullptr, nullptr, (uint8_t*)bonne); V(ajoutes == 1); attache::ajouter(nullptr, nullptr, (uint8_t*)mauvaise); V(ajoutes == 1);
    uint32_t c[32]; memset(c, 0xAA, sizeof c); uint16_t p = 5; attache::Contexte x{nullptr, (uint8_t*)mauvaise, nullptr, nullptr};
    attache::masque(&x, c, &p, 0); V(masques == 0 && p == 0xFFFF && c[0] == 0 && c[31] == 0);
    x.garde = c; attache::masque(&x, c, &p, 0); V(masques == 1); attache::masque(&x, c, &p, 1); V(masques == 1);
    x = {nullptr, (uint8_t*)bonne, nullptr, nullptr}; attache::masque(&x, c, &p, 0); V(masques == 2);
    V(attache::g_ecartees == 3); printf("%ls\n", attache::bilan().c_str());
    // un véhicule sans corps, et ce qu'on en retient
    {
        static uint8_t sq[0x200]; const auto e0 = squelette::g_etat; const auto r0 = squelette::g_ref; const auto s0 = squelette::g_squel;
        auto met = [](size_t d, int v) { memcpy(sq + d, &v, 4); };
        squelette::g_etat = 1; squelette::g_ref = [](auto...) -> decltype(squelette::g_ref(nullptr)) { return (decltype(squelette::g_ref(nullptr)))sq; };
        squelette::g_squel = [](auto...) -> decltype(squelette::g_squel(nullptr)) { return (decltype(squelette::g_squel(nullptr)))sq; };
        const Entite e{1, 2};
        met(0x14, 9), met(0x1D8, 0); V(squelette::sansCorps(e)); met(0x1D8, 97); V(!squelette::sansCorps(e));
        met(0x14, 1), met(0x1D8, 0); V(!squelette::sansCorps(e)); met(0x14, 700); V(!squelette::sansCorps(e));
        squelette::g_squel = [](auto...) -> decltype(squelette::g_squel(nullptr)) { return (decltype(squelette::g_squel(nullptr)))0x10; }; V(!squelette::sansCorps(e));
        squelette::g_etat = e0, squelette::g_ref = r0, squelette::g_squel = s0;
        DeleteFileW(L"fragiles-essai.txt"); lecture::lireFragiles(L"fragiles-essai.txt"); const size_t n = lecture::fragiles.size(); V(n >= 1);
        lecture::retenirFragile(0xABCDEF0123456789ull), lecture::retenirFragile(0xABCDEF0123456789ull), lecture::retenirFragile(0); V(lecture::fragiles.size() == n + 1);
        lecture::fragiles.clear(); lecture::lireFragiles(L"fragiles-essai.txt"); V(lecture::fragiles.size() == 1 && lecture::fragiles.count(0xABCDEF0123456789ull));
        DeleteFileW(L"fragiles-essai.txt");
    }
    // les places de script : lues, sinon « on ne sait pas », et la marge compte les créations en cours
    {
        listes::Entete t{}; t.pas = 120, t.places = 400, t.occupees = 360; listes::Entete* pt = &t;
        V(listes::placesDeScript() == -1); V(!lecture::serre(16)); listes::g_tenues = &pt; V(listes::placesDeScript() == 40); V(!lecture::serre(32));
        lecture::enAttente = 20; V(lecture::serre(32)); V(!lecture::serre(16)); t.occupees = 380; V(lecture::serre(16)); lecture::enAttente = 0;
        t.pas = 64; V(listes::placesDeScript() == -1); t.pas = 120; pt = (listes::Entete*)0x10; V(listes::placesDeScript() == -1); listes::g_tenues = nullptr;
    }
    // les versions d'un véhicule : le lot connu, puis un inconnu, jamais un refusé ; et qui peut jouer qui
    {
        using namespace version;
        const int c0 = g_crochet; g_crochet = 1; const uint64_t m = 77; g_lots[m] = {5, 6, 7};
        V(lotPour(m, 0) == 0); V(lotPour(m, 0xA) == 0);           // la version de base n'est pas encore connue
        apprendre(m, 0, 0xB); V(lotPour(m, 0xB) == 0); V(lotPour(m, 0xA) == 5);
        apprendre(m, 5, 0xC); V(lotPour(m, 0xA) == 6); refuser(m, 6); V(lotPour(m, 0xA) == 7);
        apprendre(m, 7, 0xA); V(lotPour(m, 0xA) == 7); V(lotPour(m, 0xC) == 5); V(lotPour(m, 0xD) == 0);
        V(lotPour(BERLINE, TAXI) == 0xAA93916C); g_crochet = 0; V(lotPour(BERLINE, TAXI) == 0); g_crochet = 1;
        V(deviner({1, 0x7E037C28, 3}) == TAXI); V(deviner({1, 0x86008E67}) == 0); V(rare(TAXI)); V(!rare(0));
        DeleteFileW(L"versions-essai.txt"); charger(L"versions-essai.txt"); apprendre(88, 9, 0xE); g_appris.erase(88); charger(L"versions-essai.txt"); V(g_appris[88][9] == 0xE);
        g_fichier.clear(); DeleteFileW(L"versions-essai.txt");
        uint8_t bloc[96]{}; const float ou[3]{10, 20, 30}; memcpy(bloc, &m, 8); memcpy(bloc + 0x20, ou, 12);
        { Annonce an(m, Vec{10, 20, 30, 0}, 7); V(g_voulues.size() == 1); } V(g_voulues.empty()); { Annonce an(m, Vec{10, 20, 30, 0}, 0); V(g_voulues.empty()); }
        g_crochet = c0;
        lecture::Acteur ac; lecture::Piste pi; ac.genre = pi.genre = prise::Voiture;
        ac.version = TAXI, pi.version = TAXI; V(lecture::Lecteur::convient(ac, pi)); pi.version = 0; V(!lecture::Lecteur::convient(ac, pi));
        ac.version = 0x4F76927A, pi.version = TAXI; V(!lecture::Lecteur::convient(ac, pi)); pi.version = 0; V(lecture::Lecteur::convient(ac, pi));
    }
    // la bâche d'un coffre, lue une image trop tard à l'enregistrement : elle retrouve sa voiture ; un passant lancé à côté, non
    {
        lecture::Prise Q; lecture::Piste v, b, x; v.genre = prise::Voiture, b.genre = x.genre = prise::Objet; v.id = 1, b.id = 2, x.id = 3;
        auto route = [](float t) { return Vec{50 * t, 10 * sinf(t), 1, 0}; }; auto cap = [](float t) { return Vec{0.02f, 0, 0.6f * sinf(t), 0}; };
        const Vec dans{0.1f, -2.2f, 0.3f, 0};
        for (int i = 0; i < 200; i++) {
            const float t0 = i * 0.025f; Q.images.push_back(t0); const Vec o = route(t0), r = cap(t0); v.cles.push_back({t0, {o.x, o.y, o.z}, {r.x, r.y, r.z}});
            if (!i) continue;
            Vec p, u; const float av = (i - 1) * 0.025f; lecture::dehors(route(av), cap(av), dans, {}, p, u); b.cles.push_back({t0, {p.x, p.y, p.z}, {u.x, u.y, u.z}});
            x.cles.push_back({t0, {30 * t0, 6 + 3 * sinf(5 * t0), 1}, {}});
        }
        b.racine = 0; b.debut = x.debut = 0.025f; v.fin = b.fin = x.fin = 5; Q.pistes = {v, b, x}; lecture::porter(Q);
        V(Q.pistes[1].porteur == 0); V(Q.pistes[2].porteur < 0); V(Q.pistes[0].porteur < 0); V(fabsf(lecture::Lecteur::moteurAEcrire(0.5f) - 0.9f) < 1e-6f); V(lecture::Lecteur::moteurAEcrire(1) == 1.f);
    }
    // les pneus : une roue qui s'arrête de marquer commence une autre trace ; les zones à effacer couvrent chaque point
    {
        pneus::Numeros n; pneus::Appel a{}; a.quoi = pneus::TRACE; a.o[0] = 1; const uint16_t un = n.trace(a, 1.0); V(n.trace(a, 1.1) == un); V(n.trace(a, 2.0) != un);
        a.o[0] = 2; const uint16_t deux = n.trace(a, 2.0); a.o[0] = 1; V(n.trace(a, 2.1) != deux); V(n.trace(a, 2.1) != un);
        uint8_t d[pneus::DESSIN]{}; V(n.dessin(d).second); V(!n.dessin(d).second); d[9] = 1; V(n.dessin(d).second && n.dessin(d).first == 1);
        std::vector<pneus::BlocTrace> pts; for (int i = 0; i < 9000; i++) { pneus::BlocTrace q{}; q.p[0] = i * 1.7f - 4000, q.p[1] = 90 * sinf(i * 0.01f), q.p[2] = 5; pts.push_back(q); }
        const auto boules = pneus::couvrir(pts); V(!boules.empty() && boules.size() < 2500); int nus = 0;
        for (const auto& q : pts) nus += std::none_of(boules.begin(), boules.end(), [&](const auto& s) { const float x = s.p[0] - q.p[0], y = s.p[1] - q.p[1], z = s.p[2] - q.p[2]; return x * x + y * y + z * z <= s.rayon * s.rayon; });
        V(nus == 0); V(pneus::couvrir({}).empty());
        pneus::BlocFumee f{}; const int e0 = pneus::g_etat; pneus::g_etat = 0; V(!pneus::relancer(f, d, 1)); V(!pneus::retracer(pts[0], d, 1)); pneus::g_etat = e0;
        // reposer : une suite se coupe quand une image a sauté ou que la roue est loin ; trop de points, et ce sont les anciens qui s'éclaircissent
        std::vector<pneus::BlocTrace> t; std::vector<float> q;
        for (int i = 0; i < 12000; i++) { pneus::BlocTrace b{}; b.cle = uint16_t(1 + i % 2), b.p[0] = float(i / 2) * 0.5f + (i >= 8000 ? 40 : 0), b.couleur = 0x20151515; t.push_back(b), q.push_back(float(i / 2) * 0.02f + (i >= 4000 ? 0.2f : 0)); }
        const auto s = pneus::couper(t, q); V(s.fin.size() == 6); V(s.suite[0] == 0 && s.suite[1] == 1 && s.suite[4000] == 2 && s.suite[8001] == 5); V(s.fin[0] == 3998 && s.fin[5] == 11999); V(s.rang[3998] == 1999 && s.rang[4000] == 0);
        V(s.apres.size() == t.size() && s.apres[0] == 2 && s.apres[1] == 3 && s.apres[3998] == 0 && s.apres[11999] == 0);
        { const auto b = pneus::bout(t[0], 1.f, t[2], 1.1f, 1.05f); V(std::fabs(b.p[0] - (t[0].p[0] + t[2].p[0]) / 2) < 1e-3f); V(pneus::bout(t[0], 1.f, t[2], 1.1f, 9.f).p[0] == t[2].p[0]); V(pneus::bout(t[0], 1.f, t[2], 1.1f, 0.f).p[0] == t[0].p[0]); }
        const auto c = pneus::choisir(s, q, 12000, q.back() - 4); const auto nb = std::count(c.begin(), c.end(), true); V(nb <= long(pneus::PLACES) && nb > 3500);
        V(std::all_of(c.end() - 390, c.end(), [](bool x) { return x; })); V(c[0] && !c[2] && c[3998]); V(std::count(c.begin(), c.end(), true) == nb);
        const auto peu = pneus::choisir(s, q, 5000, 0); V(peu.size() == 5000 && std::all_of(peu.begin(), peu.end(), [](bool x) { return x; }));
        V(pneus::cleTrace(3, 1) != pneus::cleTrace(3, 2) && pneus::cleTrace(3, 1) != pneus::cleTrace(0x5403, 1));
        V(pneus::renforcer(0x20FFFFFF, 0) == 0x20FFFFFF); V((pneus::renforcer(0x20FFFFFF, 1) >> 24) == 0x54 && (pneus::renforcer(0x20FFFFFF, 1) & 0xFFFFFF) == 0xFFFFFF); V(pneus::g_force == 0);
        for (uint32_t a = 0; a < 256; a++) V(pneus::renforcer(a << 24 | 0xFFFFFF, 0) == (a << 24 | 0xFFFFFF) && pneus::renforcer(a << 24 | 0xFFFFFF, 1) >> 24 <= 3 * a && pneus::renforcer(a << 24 | 0xFFFFFF, 0.5f) >> 24 >= a);
        {  // ce que le jeu reçoit : force 0, ou pas la gomme d'une roue : tel quel
            static uint8_t recu[0x200]; const auto vraie = pneus::g_vraies[pneus::TRACE]; const int e = pneus::g_etat; pneus::g_etat = 1;
            pneus::g_vraies[pneus::TRACE] = [](void* a, void*, void*, void*) -> uint64_t { memcpy(recu, a, sizeof recu); return 0; };
            const auto donne = [&](uint32_t c, uint8_t genre, float matiere, float force) { uint8_t o[pneus::DESSIN]{}; o[0xC] = genre, memcpy(o + 0xB8, &matiere, 4); pneus::BlocTrace b{}; b.couleur = c, b.largeur = 0.3f; V(pneus::retracer(b, o, 1, force)); uint32_t r; float m, l; memcpy(&r, recu + 0x48, 4), memcpy(&m, recu + 0xB8, 4), memcpy(&l, recu + 0x40, 4); V(l == 0.3f); return std::pair{r, m}; };
            V((donne(0x20FFFFFF, 1, 0.47f, 0) == std::pair{0x20FFFFFFu, 0.47f})); V((donne(0x20FFFFFF, 0, 0.f, 1) == std::pair{0x20FFFFFFu, 0.f})); V((donne(0x20101D2E, 2, 0.6f, 1) == std::pair{0x20101D2Eu, 0.6f}));
            const auto [c1, m1] = donne(0x20FFFFFF, 2, 0.47f, 1); V(c1 >> 24 == 0x54 && std::fabs(m1 - 0.75f) < 1e-5f); V(donne(0x20FFFFFF, 1, 1.f, 1).second == 1.f);
            pneus::g_vraies[pneus::TRACE] = vraie, pneus::g_etat = e;
        }
        V(pneus::gomme(0x20FFFFFF, 1) && pneus::gomme(0x20FFFFFF, 2) && !pneus::gomme(0xFFFFFFFF, 0) && !pneus::gomme(0x2009582D, 1)); V(pneus::renforcer(0x00FFFFFF, 1) >> 24 == 0);  // l'herbe, la boue, le sang sous la roue : comme dans le jeu, seule la gomme est appuyée
    }
    // les rayures : une demande du jeu devient des numéros, et redevient une demande pour une autre voiture, placée et tournée autrement
    {
        static uint8_t autos[4 * 0x100], fam[0x10], dess[0x10], hasard[0x10]; static struct { uint8_t* base; uint32_t pas; } tab{autos, 0x100};
        const uint32_t hf = 0x11, hd = 0x75491AE1, hx = 0x21; memcpy(fam, &hf, 4), memcpy(dess, &hd, 4), memcpy(hasard, &hx, 4);
        struct Case { uint32_t h, x; uint8_t* p; }; static Case cf[16], cd[16]; static struct { uint64_t n; Case* t; } tf{16, cf}, td{16, cd};
        cf[1] = {hx, 0, hasard}, cf[2] = {hf, 0, fam}, cd[1] = {hd, 0, dess};  // deux numéros qui tombent sur la même case
        static uint8_t genres[256 * 32], file[1024 * rayures::TAILLE], gen[2 * 2500]; static int32_t queue = 1023, nombre = 0;
        const auto sauve = pneus::g_tables; pneus::g_tables = reinterpret_cast<decltype(pneus::g_tables)>(+[] { static uint8_t* t[32]{}; t[2] = reinterpret_cast<uint8_t*>(&tab); return t; }());
        for (int i = 0; i < 4; i++) { uint8_t* e = autos + i * 0x100; e[0x30] = 2; float m[16]{}; const float l = i * 0.7f; m[0] = cosf(l), m[1] = sinf(l), m[4] = -sinf(l), m[5] = cosf(l), m[10] = 1, m[12] = 3, m[13] = 4, m[14] = 5; int16_t c[2]{int16_t(i), -2}; memcpy(m + 15, c, 4); memcpy(e + 0x40, m, 64); }
        rayures::g_familles = reinterpret_cast<uint8_t*>(&tf), rayures::g_dessins = reinterpret_cast<uint8_t*>(&td), rayures::g_genres = genres, rayures::g_file = file, rayures::g_queue = &queue, rayures::g_nombre = &nombre, rayures::g_generations = gen;
        for (size_t i = 0; i < sizeof file; i += rayures::TAILLE) memset(file + i + 0x134, 0xFF, 2);
        static int donnes, retenus; rayures::g_donner = []() -> uint32_t { return donnes >= 700 ? 0 : (uint32_t(donnes++) << 16) + 0x10000; }; rayures::g_retenir = [](uint32_t id) { retenus += id != 0; };
        const uint32_t q0 = pneus::numero(autos), q3 = pneus::numero(autos + 0x300); V(rayures::estVehicule(q0)); V(rayures::entiteDe(q3) == autos + 0x300);
        alignas(32) uint8_t o[rayures::TAILLE]{}; const uint8_t *pf = fam, *pd = dess, *pg = genres + 17 * 32; memcpy(o, &pf, 8), memcpy(o + 8, &pd, 8), memcpy(o + 0x10, &pg, 8); const uint32_t vieil = 0x70003; memcpy(o + 0x18, &vieil, 4), memcpy(o + 0x1C, &q0, 4);
        const float local[4]{0.9f, 1.5f, 0.2f, 0}, axe[4]{1, 0, 0, 0}; memcpy(o + 0x90, local, 16), memcpy(o + 0xA0, axe, 16); const uint16_t image = 77; memcpy(o + 0x134, &image, 2); o[0x1AD] = 2;
        rayures::Marque m; V(rayures::traduire(o, m)); V(rayures::lireA<uint64_t>(m.o) == hf && rayures::lireA<uint64_t>(m.o + 8) == hd && m.o[0x10] == 17); V(!rayures::lireA<uint64_t>(m.o + 0x18)); V(rayures::lireA<uint16_t>(m.o + 0x134) == 0xFFFF);
        uint8_t faux[rayures::TAILLE]; memcpy(faux, o, sizeof faux); memset(faux + 0x10, 0, 8); rayures::Marque poub; V(!rayures::traduire(faux, poub));
        rayures::g_etat = 1; V(rayures::deposer({q3, m})); V(queue == 0 && nombre == 1 && retenus == 1); const uint8_t* s0 = file;
        V(rayures::lireA<const uint8_t*>(s0) == fam && rayures::lireA<const uint8_t*>(s0 + 8) == dess && rayures::lireA<const uint8_t*>(s0 + 0x10) == pg && rayures::lireA<uint32_t>(s0 + 0x1C) == q3 && rayures::lireA<uint32_t>(s0 + 0x18) == 0x10000);
        const float *w = reinterpret_cast<const float*>(s0 + 0x50), l3 = 2.1f; V(fabsf(w[0] - (96 + 3 + 0.9f * cosf(l3) - 1.5f * sinf(l3))) < 1e-4f); V(fabsf(w[1] - (-64 + 4 + 0.9f * sinf(l3) + 1.5f * cosf(l3))) < 1e-4f); V(fabsf(w[2] - 5.2f) < 1e-5f); V(fabsf(w[4] - cosf(l3)) < 1e-6f && fabsf(w[5] - sinf(l3)) < 1e-6f);
        // la file presque pleine : on attend ; dessin inconnu, voiture partie, plus d'identifiant : on oublie sans rien écrire
        nombre = 640; V(!rayures::deposer({q3, m})); nombre = 1; rayures::Marque inconnu = m; inconnu.o[8] ^= 1; V(rayures::deposer({q3, inconnu}) && nombre == 1); V(rayures::deposer({q3 + (1u << 22), m}) && nombre == 1); donnes = 700; V(rayures::deposer({q3, m}) && nombre == 1 && queue == 0); V(rayures::g_fautes == 0);
        // avalée tant qu'aucune ne vit
        V(!rayures::avalees(q3)); gen[0] = 1; V(rayures::avalees(q3)); V(!rayures::avalees(q3)); gen[0] = 0;
        // ce qu'on retient : jamais plus que prévu, et la voiture la plus ancienne part la première
        for (uint32_t c = 0; c < 20; c++) for (int k = 0; k < 450; k++) { rayures::Evenement v{0, (2u << 17) | c, false, m}; rayures::retenirMarque(v); }
        V(rayures::g_total <= rayures::EN_TOUT); V(!rayures::g_connues.count(2u << 17)); V(rayures::g_connues[(2u << 17) | 19].size() == size_t(rayures::PAR_VEHICULE)); rayures::oublier((2u << 17) | 19); V(rayures::g_total == int((rayures::g_connues.size() - 0) * rayures::PAR_VEHICULE));
        rayures::g_connues.clear(), rayures::g_total = 0, rayures::g_etat = -1, pneus::g_tables = sauve;
    }
    // réparée pendant la prise : les anciennes prises aussi
    {
        using prise::EtatVoiture; const EtatVoiture casse{0.5f, 0.3f, 1, 0, 0xFF, 1, 0}, neuve{1, 1, 1, 0, 0x3C, 0, 0}, rebosse{0.99f, 1, 1, 0, 0x3C, 0, 0};
        V(lecture::repare(casse, neuve)); V(!lecture::repare(neuve, casse)); V(!lecture::repare(neuve, neuve)); V(!lecture::repare(neuve, rebosse)); V(lecture::repare({1, 1, 1, 1, 0, 0, 0}, {1, 1, 1, 0, 0, 0, 0}));
        V(lecture::degatsDUneAutre(casse, false, false)); V(lecture::degatsDUneAutre({0.3f, 0, 0}, false, false)); V(!lecture::degatsDUneAutre({1, 1, 1}, false, false)); V(!lecture::degatsDUneAutre(neuve, false, false)); V(lecture::degatsDUneAutre({1, 1, 1}, true, false)); V(lecture::degatsDUneAutre({1, 1, 1}, false, true));
        lecture::Prise P; P.o.assign(64, 0); P.o[20 + 4] = 9; P.o[40 + 4] = 9; lecture::Piste p; p.voitures = {{0.f, casse}, {5.f, neuve}, {12.f, rebosse}}; p.toles = {{0.f, 20, true}, {12.2f, 40, true}};
        lecture::Piste q = p; lecture::reparer(P, p); V(p.toles.size() == 3); V(p.toles[1].ou == 0 && !p.toles[1].entiere && fabsf(p.toles[1].t - 4.95f) < 1e-4f); V(p.toles[2].ou == 40);
        P.o[20 + 4] = 0; lecture::reparer(P, q); V(q.toles.size() == 2);  // la prise le disait déjà
        lecture::Piste r; r.voitures = p.voitures; lecture::reparer(P, r); V(r.toles.empty());
    }
    // l'objet est debout jusqu'au choc
    lecture::Prise P; lecture::Piste t; t.genre = 2, t.debut = 7.72f; t.cles.push_back({7.72f, {-2327.4f, -5552.8f, 2.4f}, {0.3f, 1.4f, -0.7f}}); P.pistes.push_back(t);
    for (int i = 0; i < 800; i++) P.cams.push_back({i * 0.01f, {-2330.f + (i < 200 ? 200.f : 0), -5550.f, 3.f}, {}, 50});
    lecture::Racine r; r.t = 7.72f, r.identifiant = 9001, r.piste = 0, r.p[0] = -2329.98f, r.p[1] = -5551.59f, r.p[2] = 1.9f; P.racines.push_back(r); lecture::enraciner(P, 0, 0);
    V(P.pistes[0].cles.size() == 3); V(fabsf(P.pistes[0].debut - 2.0f) < 0.02f); V(fabsf(P.pistes[0].cles[1].t - 7.64f) < 1e-3f); V(P.pistes[0].cles[0].p[0] == r.p[0]);
    P.cams.erase(P.cams.begin(), P.cams.begin() + 200); P.pistes[0] = t; lecture::enraciner(P, 0, 0); V(P.pistes[0].debut == 0);
    // vu bien après le choc : debout jusqu'au vrai choc, puis il vole en cloche jusqu'où la prise l'a vu
    {
        P.racines[0].t = 6.82f; P.pistes[0] = t; lecture::enraciner(P, 0, 0); const auto& c = P.pistes[0].cles; V(c.size() > 20); V(fabsf(c[1].t - 6.82f) < 1e-3f && c[1].p[0] == r.p[0]); V(P.pistes[0].ajoutees + 1 == c.size());
        float haut = 0; for (size_t i = 1; i < c.size(); i++) { V(c[i].t > c[i - 1].t); haut = std::max(haut, c[i].p[2]); } V(haut > 2.6f && haut < 4.5f); V(fabsf(c[c.size() - 2].p[0] - t.cles[0].p[0]) < 0.2f);
    }
    // le chargement d'un camion n'a jamais été posé sur la route, et il est là autant que son camion
    {
        P.pistes[0] = t; P.racines[0].t = 7.72f; P.racines[0].piste = 0; lecture::Piste cam; cam.genre = 1, cam.debut = 1.5f, cam.fin = 9; P.pistes.push_back(cam); auto& p = P.pistes[0]; p.porteur = 1, p.porte = {1}, p.dedans = p.cles, p.fin = 8;
        lecture::enraciner(P, 0, 0); V(p.cles.size() == 1 && p.racine == -1 && p.debut == 1.5f && p.fin == 9);
        p.debut = 7.72f, p.fin = 8, p.porte = {0}; P.racines[0].t = 7.72f; lecture::enraciner(P, 0, 0); V(p.cles.size() == 3 && p.dedans.size() == 3 && p.porte.size() == 3 && !p.porte[0] && p.fin == 8);
    }
    // il ne reste que le pied
    {
        objet(1, 444, 9100, 100.f, 100.f, true, true, true); decor::Vu v{}; V(decor::voir(pool + 0x110, v) && !v.entame); pool[0x110 + 0xB0] |= 2; V(decor::voir(pool + 0x110, v) && v.entame && !v.endormi);
        objet(2, 444, 9101, 101.f, 100.f, true, true, true); decor::Recherche z{444, {101.5f, 100.f, 2}, 8}; decor::origines(&z, 1); V(z.o.identifiant == 9100 && z.o.endormi);
    }
    printf(ko ? "%d ECHECS\n" : "decor et attache : bon\n", ko); return ko;
}
