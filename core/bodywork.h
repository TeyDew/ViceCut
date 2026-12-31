// Les bosses de carrosserie : les lire, et les montrer telles qu'elles étaient à un autre moment, sans toucher à la voiture.
//
// Le jeu déforme une voiture par quelques centaines de points, rangés par groupes (un par pièce). À chaque image, pour
// chaque voiture visible qui en a, une fonction (MOTIF) calcule « point actuel moins point neuf » pour la carte graphique ;
// un groupe dont l'os est à l'état 1 (pièce partie) reçoit des octets FF et n'est pas dessiné. On passe juste après elle et
// on remplace son résultat : la voiture elle-même garde ses vraies bosses, il n'y a rien à remettre à la fin.
//
//   entité -> +0x18 du composant X ; X+0x170 -> physique ; +0x118 -> tôle T (nul : jamais cabossée, ou loin)
//   T : +0x78 modèle, +0x108 nombre d'os, +0x110 os (0x80 chacun, état en +0x0C), +0x138 nombre de points, +0x140 points (4 f)
//   un os : quatre places (3 f, puis un quaternion à +0x10) : neuve dans son parent, neuve dans la voiture (+0x20), actuelle dans l'un puis dans l'autre
//   modèle : +0x30 groupes (22 octets : +4 nombre, +6 premier point, +0x0C os), +0x38 leur nombre, +0x40 points neufs (3 f)
#pragma once
#include "skeleton.h"

#include <memory>

namespace tole {
struct Point { int16_t p[3]; };  // au demi-millimètre
constexpr float PAS = 2000.f;
constexpr int MAX_POINTS = 6000, MAX_OS = 2048;

using VersXFn = uint8_t*(__fastcall*)(void*);
using CalculFn = void(__fastcall*)(uint8_t*, uint8_t*, int, const uint32_t*);
inline VersXFn g_versX;
inline uint8_t* g_calcul;
inline CalculFn g_vraie;
using ActiverFn = bool(__fastcall*)(uint8_t*, uint8_t*, int);
inline ActiverFn g_activer;   // donne sa tôle à une voiture qui n'a jamais été cabossée ; nul : introuvable
inline int g_etat = -1, g_crochet;
inline relais::Reprise g_reprise;  // détour repris à une ancienne copie du mod
inline std::atomic<int> g_nombre{0}, g_dedans{0}, g_passages{0}, g_remises{0}, g_fautes{0}, g_parPoints{0};
inline const char* g_pourquoi = "pas encore cherché";

/// Fil du script. Vrai quand le code du jeu est bien celui que l'on connaît.
inline bool pret() {
    if (g_etat >= 0) return g_etat == 1;
    g_etat = 0;
    auto non = [](const char* p) { g_pourquoi = p; return false; };
    if (!squelette::pret() || !place::g_resoudre) return g_etat = -1, non("le squelette ou les places ne sont pas prêts");
    // ped.skeleton commence par : push rsi ; sub rsp, 20h ; mov rsi, rcx ; call versX
    uint8_t c[0x18];
    static const uint8_t debut[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xCE, 0xE8};
    int32_t d;
    auto s = reinterpret_cast<uint8_t*>(squelette::g_squel);
    if (!vh::memRead(s, c, sizeof c) || memcmp(c, debut, sizeof debut)) return non("le chemin vers la tôle est différent");
    memcpy(&d, c + 9, 4);
    int n = 0;
    auto p = static_cast<uint8_t*>(relais::chercher(
        "41 57 41 56 41 54 56 57 53 48 83 EC 38 66 83 B9 98 00 00 00 FF 0F 84 ? ? ? ? 48 89 CE 48 8D 4C 24 28 4C 89 CF 44 89 C3 49 89 D6 "
        "E8 ? ? ? ? 48 8B 46 78 44 0F B7 78 38 4D 85 FF 0F 84 ? ? ? ? 45 31 E4 48 8B 46 78 4B 8D 0C A4 49 8D 14 8C 4C 01 E2 48 8B 40 30 "
        "0F B7 4C 10 06 44 0F B7 44 10 04 45 8D 0C 08 41 39 D9 0F 8F ? ? ? ? 48 01 D0 4C 8B 8E 10 01 00 00 0F B7 50 0C", &n));
    if (!p || n != 1) return non("le calcul des bosses est introuvable");
    g_versX = reinterpret_cast<VersXFn>(s + 13 + d), g_calcul = p;
    int na = 0;
    auto a = static_cast<uint8_t*>(vh::patternFind("41 57 41 56 56 57 53 48 83 EC 20 48 83 B9 18 01 00 00 00 B0 01 0F 85 ? ? ? ? 48 89 CE 48 8B 89 00 01 00 00 "
                                                   "44 89 C3 49 89 D7 48 8B 01 FF 90 78 01 00 00 84 C0 0F 84", &na));
    if (a && na == 1) g_activer = reinterpret_cast<ActiverFn>(a);
    g_etat = 1, g_pourquoi = "prêt";
    return true;
}

struct Vue {
    int points = 0, os = 0, groupes = 0;
    const uint8_t *etats = nullptr, *groupe = nullptr;
    const float *actuels = nullptr, *neufs = nullptr;
};
/// Sous garde.
inline bool ouvrir(const uint8_t* t, Vue& v) {
    if (!t || *reinterpret_cast<const uint16_t*>(t + 0x98) == 0xFFFF) return false;
    auto m = *reinterpret_cast<uint8_t* const*>(t + 0x78);
    if (!m) return false;
    v.os = *reinterpret_cast<const int*>(t + 0x108), v.etats = *reinterpret_cast<uint8_t* const*>(t + 0x110);
    v.points = *reinterpret_cast<const int*>(t + 0x138), v.actuels = *reinterpret_cast<float* const*>(t + 0x140);
    v.groupe = *reinterpret_cast<uint8_t* const*>(m + 0x30), v.groupes = *reinterpret_cast<const uint16_t*>(m + 0x38);
    v.neufs = *reinterpret_cast<float* const*>(m + 0x40);
    return v.os > 0 && v.os <= MAX_OS && v.points > 0 && v.points <= MAX_POINTS && v.groupes > 0 && v.groupes < 2000 && v.etats && v.actuels && v.groupe && v.neufs;
}
/// La tôle d'un véhicule, nulle s'il n'en a pas.
inline uint8_t* de(const Entite& e) {
    __try {
        if (!pret()) return nullptr;
        uint8_t* p = place::g_resoudre(&e);
        if (!p || p[0x30] != 2) return nullptr;
        uint8_t* x = g_versX(p);
        uint8_t* f = x ? *reinterpret_cast<uint8_t**>(x + 0x170) : nullptr;
        uint8_t* t = f ? *reinterpret_cast<uint8_t**>(f + 0x118) : nullptr;
        Vue v;
        return ouvrir(t, v) ? t : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
// ---------------------------------------------------------------- l'état de chaque os
// La physique d'un véhicule (F) a trois nombres de 16 bits par os : +0x144 combien d'os, +0x1C8 où ils sont. Le troisième est fait de drapeaux :
// 1 il existe, 4 il peut se détacher, 0x100 sa vitre a éclaté, 0x200 il porte autre chose (la plaque), 0x800 son optique est cassée, 0x1000 il est
// parti (vu en comparant une épave et une voiture neuve). Un morceau arraché est un objet qui a la même physique : tous ses os sont
// partis, sauf les siens.
enum Drapeaux : uint16_t { Detachable = 4, Eclatee = 0x100, Optique = 0x800, Parti = 0x1000 };
struct Etats { uint16_t* d = nullptr; int n = 0; };  // d[i * 3 + 2]
/// Sous garde. GENRE : 2 un véhicule, 4 un morceau.
inline Etats etatsDe(const Entite& e, int genre) {
    if (!pret()) return {};
    uint8_t* p = place::g_resoudre(&e);
    if (!p || p[0x30] != genre) return {};
    uint8_t* x = g_versX(p);
    uint8_t* f = x ? *reinterpret_cast<uint8_t**>(x + 0x170) : nullptr;
    if (!f) return {};
    Etats r{*reinterpret_cast<uint16_t**>(f + 0x1C8), *reinterpret_cast<int*>(f + 0x144)};
    return r.d && r.n > 0 && r.n <= MAX_OS && *reinterpret_cast<int*>(f + 0x1C4) == r.n ? r : Etats{};
}
/// L'adresse de la fiche de son modèle : la même pour une voiture et pour ses morceaux.
inline uint64_t modele(const Entite& e) {
    __try {
        const uint8_t* p = place::g_resoudre ? place::g_resoudre(&e) : nullptr;
        return p ? *reinterpret_cast<const uint64_t*>(p + 0x20) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
/// Un bit par os dont la vitre a éclaté ou dont l'optique est cassée : le jeu les donne à la carte graphique avec les bosses, et le verre ne se
/// dessine plus (game+0x5473780). Rend combien d'os, 0 si rien ne se lit.
inline int marques(const Entite& e, uint8_t* bits) {
    __try {
        const Etats s = etatsDe(e, 2);
        for (int i = 0; i < s.n; i++)
            if (s.d[i * 3 + 2] >> 8 & ~(Parti >> 8)) bits[i >> 3] |= uint8_t(1 << (i & 7));
        return s.n;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
/// Un os qui n'est plus sur sa voiture, et sa place dans le repère de la voiture.
/// TIENT : montré par le jeu, mais resté à sa place. AVANT : où l'os était à la rupture, dans le repère de sa voiture ; DEPUIS : ce qui est arrivé au morceau.
struct Envole { uint16_t os; float q[4], p[3]; bool tient = false; float avantQ[4]{0, 0, 0, 1}, avantP[3]{}, depuisQ[4]{0, 0, 0, 1}, depuisP[3]{}; };
#pragma pack(push, 1)
struct OsMorceau { uint16_t os; uint8_t marque; squelette::OsCourt c; };
#pragma pack(pop)
/// Les os que montre un morceau arraché, et leur place dans son repère : celui de sa voiture au moment où il s'en est détaché.
inline int osDuMorceau(const Entite& e, OsMorceau* o, int max) {
    __try {
        const Etats s = etatsDe(e, 4);
        squelette::Vue v;
        uint8_t* q = s.n ? squelette::duMorceau(e) : nullptr;
        if (!q || !squelette::ouvrir(q, v)) return 0;
        int n = 0;
        for (int i = 0; i < s.n && i < v.os && n < max; i++) {
            const uint16_t d = s.d[i * 3 + 2];
            const int k = v.place[i];
            if (d & Parti || k < 0 || k >= v.places) continue;
            squelette::Os x{};
            memcpy(x.q, v.objet[k].q, 16), memcpy(x.p, v.objet[k].p, 12);
            o[n].os = uint16_t(i), o[n].marque = uint8_t(d >> 8), o[n++].c = squelette::serrer(x);
        }
        return n < s.n ? n : 0;  // il montre tout : ce n'est pas un morceau
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
/// Un morceau est lui-même articulé : un pare-chocs arraché se replie en tombant, et l'explosion d'après le tord encore. Gardé tel qu'au premier instant,
/// il restait en l'air à 1,5 m du sol. Un centimètre et demi, ou deux degrés environ.
inline bool plie(const squelette::OsCourt& a, const squelette::OsCourt& b) {
    const squelette::Os x = squelette::ouvrirOs(a), y = squelette::ouvrirOs(b);
    float d = 0, q = 0;
    for (int k = 0; k < 3; k++) d += (x.p[k] - y.p[k]) * (x.p[k] - y.p[k]);
    for (int k = 0; k < 4; k++) q += x.q[k] * y.q[k];
    return d > 0.015f * 0.015f || std::fabs(q) < 0.99985f;
}
/// Tous ces os sont-ils partis de ce véhicule ?
inline bool manquent(const Entite& e, const OsMorceau* o, int n) {
    __try {
        const Etats s = etatsDe(e, 2);
        for (int i = 0; i < n; i++) if (o[i].os >= s.n || !(s.d[o[i].os * 3 + 2] & Parti)) return false;
        return n > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Une copie doit montrer ces os-là : le jeu les a cachés avec la portière ou la vitre qu'on lui a fait casser.
inline void retablir(const Entite& e, const std::vector<Envole>& os) {
    const Envole* o = os.data();
    const size_t n = os.size();
    if (!n) return;
    __try {
        const Etats s = etatsDe(e, 2);
        for (size_t i = 0; i < n; i++) if (o[i].os < s.n && s.d[o[i].os * 3 + 2] & Parti) s.d[o[i].os * 3 + 2] &= uint16_t(~Parti);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_fautes++; }
}
/// Cet os n'est-il plus sur ce véhicule ? Se lit aussi quand sa physique dort (une voiture figée : F+0x144 y vaut 0). Sous garde.
/// SAUF : pas s'il porte aussi l'un de ces drapeaux.
inline bool parti(const Entite& e, int os, uint16_t sauf = 0) {
    __try {
        uint8_t* p = pret() && os >= 0 ? place::g_resoudre(&e) : nullptr;
        uint8_t* x = p && p[0x30] == 2 ? g_versX(p) : nullptr;
        uint8_t* f = x ? *reinterpret_cast<uint8_t**>(x + 0x170) : nullptr;
        const uint16_t* d = f ? *reinterpret_cast<uint16_t**>(f + 0x1C8) : nullptr;
        const int n = d ? *reinterpret_cast<int*>(f + 0x1C4) : 0;
        return os < n && n <= MAX_OS && d[os * 3 + 2] & Parti && !(d[os * 3 + 2] & sauf);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
/// Labo : pose ou ôte des drapeaux sur un os.
inline int drapeau(const Entite& e, int os, uint16_t bits, bool oui) {
    __try {
        const Etats s = etatsDe(e, 2);
        if (os < 0 || os >= s.n) return -1;
        uint16_t& d = s.d[os * 3 + 2];
        d = uint16_t(oui ? d | bits : d & ~bits);
        return d;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -2; }
}

/// Labo : ce que porte un morceau arraché : composant, physique, tôle, et l'état de ses os.
inline int decrireMorceauSansGarde(const Entite& e, char* t, int max) {
    uint8_t* p = place::g_resoudre(&e);
    uint8_t* x = p && (p[0x30] == 4 || p[0x30] == 2) ? g_versX(p) : nullptr;
    uint8_t* f = x ? *reinterpret_cast<uint8_t**>(x + 0x170) : nullptr;
    uint8_t* q = f ? *reinterpret_cast<uint8_t**>(f + 0x118) : nullptr;
    int n = snprintf(t, size_t(max), "E %p X %p F %p T %p", (void*)p, (void*)x, (void*)f, (void*)q);
    Vue v;
    if (!q) return n;
    if (!ouvrir(q, v)) return n + snprintf(t + n, size_t(max - n), " fermée");
    n += snprintf(t + n, size_t(max - n), " %d os %d points :", v.os, v.points);
    for (int i = 0; i < v.os && n < max - 40; i++)
        if (const uint32_t k = *reinterpret_cast<const uint32_t*>(v.etats + size_t(i) * 0x80 + 0x0C); k != 1) n += snprintf(t + n, size_t(max - n), " %d(%u)", i, k);
    return n;
}
inline const char* decrireMorceau(const Entite& e) {
    static char t[8000];
    __try {
        if (!pret() || !decrireMorceauSansGarde(e, t, int(sizeof t))) return "illisible";
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "illisible";
    }
    return t;
}
/// Une voiture neuve n'a pas de points à bouger : le jeu ne les crée qu'au premier choc. Ici, on les lui demande, par sa
/// propre fonction. Fil du script, véhicules seulement. Vrai quand elle les a.
inline bool activer(const Entite& e) {
    if (de(e)) return true;
    __try {
        if (!pret() || !g_activer) return false;
        uint8_t* p = place::g_resoudre(&e);
        if (!p || p[0x30] != 2) return false;
        uint8_t* x = g_versX(p);
        uint8_t* f = x ? *reinterpret_cast<uint8_t**>(x + 0x170) : nullptr;
        uint8_t* q = f ? *reinterpret_cast<uint8_t**>(f + 0x100) : nullptr;
        if (!q || !*reinterpret_cast<uint8_t**>(q + 0x1A0)) return false;  // pas encore de squelette : plus tard
        g_activer(f, nullptr, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_activer = nullptr;
        return false;
    }
    return de(e) != nullptr;
}
/// Le jeu ne calcule les bosses d'une voiture que si elle s'est déjà déformée d'elle-même (T+0xF4 non nul). Une copie, jamais :
/// jusqu'à la 1.9.1, il ne l'appelait qu'une fois ou deux à sa naissance, et elle restait souvent lisse. (Vu dans game+0xB1B1D0.)
inline void redemander(uint8_t* t) {
    __try {
        if (!t[0xF4]) t[0xF4] = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
/// Les points et les pièces parties, maintenant. Rend le nombre de points, 0 si rien ne se lit.
inline int lire(const uint8_t* t, Point* p, uint8_t* partis, int* os) {
    __try {
        Vue v;
        if (!ouvrir(t, v)) return 0;
        *os = v.os;
        for (int i = 0; i < v.os; i++) partis[i] = *reinterpret_cast<const uint32_t*>(v.etats + size_t(i) * 0x80 + 0x0C) == 1;
        for (int i = 0; i < v.points; i++)
            for (int j = 0; j < 3; j++) {
                const float x = v.actuels[i * 4 + j] * PAS;
                p[i].p[j] = int16_t(!(x > -32767) ? -32767 : x > 32767 ? 32767 : std::lround(x));
            }
        return v.points;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

// ---------------------------------------------------------------- pendant la relecture
/// Un état voulu ; sans points : la voiture neuve.
/// PARTIS, par os : 1 n'est plus là, 2 est un morceau arraché que la copie montre là où il est (Envole), sans ses bosses comme le jeu. MARQUES, par os :
/// son verre est cassé ; vide, ce que le jeu en dit.
struct Etat { std::vector<Point> points; std::vector<uint8_t> partis, marques; };
/// Ce que montre une tôle à cette image. Un panneau envolé change de place à chacune, l'état non.
struct Voulue { const void* t; std::shared_ptr<const Etat> etat; std::vector<Envole> envoles; };
using Voulues = std::vector<Voulue>;  // triées par tôle
inline SRWLOCK g_verrou = SRWLOCK_INIT;
inline Voulues g_voulues;

inline void publier(Voulues& v) {
    std::sort(v.begin(), v.end(), [](const Voulue& a, const Voulue& b) { return a.t < b.t; });
    AcquireSRWLockExclusive(&g_verrou);
    g_voulues.swap(v), g_nombre = int(g_voulues.size());
    ReleaseSRWLockExclusive(&g_verrou);
}
inline float g_ecarts[512];  // labo : par os, le dernier écart trouvé
/// L'os d'un morceau mettait-il son panneau à plus de 35 cm, en moyenne, de l'endroit où sa tôle était à la rupture, alors qu'elle n'a guère quitté sa
/// place d'origine ? L'inverse ne prouve rien : après une explosion, la voiture emporte les points d'un pare-chocs resté accroché un moment.
inline bool loinDesPoints(const Vue& v, const Etat& e, const Envole& m, const float* neuf, int premier, int n) {
    const float retour[4]{-neuf[4], -neuf[5], -neuf[6], neuf[7]};
    float tour[4], somme = 0, bouge = 0;
    squelette::multiplier(m.avantQ, retour, tour);
    for (int i = premier; i < premier + n; i++) {
        const float* a = v.neufs + size_t(i) * 3;
        const float r[3]{a[0] - neuf[0], a[1] - neuf[1], a[2] - neuf[2]};
        float s[3], d = 0, b = 0;
        squelette::tourner(tour, r, s);
        for (int j = 0; j < 3; j++) {
            const float x = e.points[size_t(i)].p[j] / PAS;
            s[j] += m.avantP[j] - x, d += s[j] * s[j], b += (a[j] - x) * (a[j] - x);
        }
        somme += std::sqrt(d), bouge += std::sqrt(b);
    }
    if (m.os < 512) g_ecarts[m.os] = somme / float(n > 0 ? n : 1);
    return n > 3 && somme > 0.35f * float(n) && bouge * 2 < somme;
}
inline void ecrireSansGarde(const uint8_t* t, uint8_t* sortie, int max, const uint32_t* masque, const Voulue& w_) {
    const Etat& e = *w_.etat;
    Vue v;
    if (!ouvrir(t, v)) return;
    const bool neuve = e.points.empty();
    if (!neuve && (int(e.points.size()) != v.points || int(e.partis.size()) != v.os)) return;  // une autre carrosserie
    for (int g = 0; g < v.groupes; g++) {
        auto d = reinterpret_cast<const uint16_t*>(v.groupe + size_t(g) * 22);
        const int n = d[2], premier = d[3], os = d[6];
        if (premier + n > max || premier + n > v.points || os >= v.os) continue;
        const uint8_t parti = size_t(os) < e.partis.size() ? e.partis[size_t(os)] : 0;
        // Dès qu'une voiture a sa tôle, ses panneaux ne suivent plus leurs os mais ces points-là : ceux d'un panneau envolé partent avec lui.
        const Envole* m = nullptr;
        for (size_t i = 0; parti == 2 && !m && i < w_.envoles.size(); i++) if (w_.envoles[i].os == os) m = &w_.envoles[i];
        if (parti == 1 || (parti && !m)) { memset(sortie + size_t(premier) * 16, 0xFF, size_t(n) * 16); continue; }
        const float* neuf = reinterpret_cast<const float*>(v.etats + size_t(os) * 0x80 + 0x20);
        float tour[4]{};
        if (m) {
            const float retour[4]{-neuf[4], -neuf[5], -neuf[6], neuf[7]};
            squelette::multiplier(m->q, retour, tour);
        }
        // Un capot dont l'attache casse : son os se dresse à 75°, sa tôle reste pliée au ras du moteur, et c'est elle que le jeu dessine. À la
        // rupture, les points de la voiture se figent, dans le repère qui devient celui du morceau : quand l'os en est loin, ils disent seuls la forme.
        const bool points = m && !neuve && loinDesPoints(v, e, *m, neuf, premier, n);
        if (points) g_parPoints++;
        const uint32_t w = (size_t(os) < e.marques.size() ? e.marques[size_t(os)] != 0 : masque && (masque[os >> 5] >> (os & 31) & 1)) ? 0x80000000u : 0;
        for (int i = premier; i < premier + n; i++) {
            float s[4]{};
            const float* a = v.neufs + size_t(i) * 3;
            if (points) {
                const float r[3]{e.points[size_t(i)].p[0] / PAS, e.points[size_t(i)].p[1] / PAS, e.points[size_t(i)].p[2] / PAS};
                squelette::tourner(m->depuisQ, r, s);
                for (int j = 0; j < 3; j++) s[j] += m->depuisP[j] - a[j];
            } else if (m) {
                const float r[3]{a[0] - neuf[0], a[1] - neuf[1], a[2] - neuf[2]};
                squelette::tourner(tour, r, s);
                for (int j = 0; j < 3; j++) s[j] += m->p[j] - a[j];
            } else if (!neuve) for (int j = 0; j < 3; j++) s[j] = e.points[size_t(i)].p[j] / PAS - a[j];
            memcpy(&s[3], &w, 4);
            memcpy(sortie + size_t(i) * 16, s, 16);
        }
    }
    g_remises++;
}
inline void ecrire(const uint8_t* t, uint8_t* sortie, int max, const uint32_t* masque, const Voulue& e) {
    __try {
        ecrireSansGarde(t, sortie, max, masque, e);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
inline void __fastcall passe(uint8_t* t, uint8_t* sortie, int max, const uint32_t* masque) {
    g_dedans++, g_passages++;
    g_vraie(t, sortie, max, masque);
    if (g_nombre.load(std::memory_order_relaxed)) {
        AcquireSRWLockShared(&g_verrou);
        auto it = std::lower_bound(g_voulues.begin(), g_voulues.end(), static_cast<const void*>(t), [](const Voulue& a, const void* b) { return a.t < b; });
        if (it != g_voulues.end() && it->t == t && it->etat) ecrire(t, sortie, max, masque, *it);
        ReleaseSRWLockShared(&g_verrou);
    }
    g_dedans--;
}
inline bool accrocher(HMODULE m) {
    if (g_crochet > 0) return true;
    if (!pret() || !vh::hookInstall || !vh::hookRemove) return false;
    g_crochet = vh::hookInstall(m, g_calcul, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), nullptr, 0);
    if (g_crochet <= 0 && relais::reprendre(g_calcul, reinterpret_cast<void*>(&passe), reinterpret_cast<void**>(&g_vraie), g_reprise)) g_crochet = squelette::REPRIS;
    return g_crochet > 0;
}
inline void oublier() {
    Voulues v;
    publier(v);
}
inline bool decrocher() {
    if (g_crochet <= 0) return true;
    g_nombre = 0;
    if (!relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
    for (int i = 0; i < 50 && g_dedans; i++) Sleep(2);
    Sleep(20);
    return !g_dedans;
}
}  // namespace tole
