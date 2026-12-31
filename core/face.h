// Les expressions du visage : lèvres, mâchoire, joues, paupières, sourcils, regard.
//
// La peau du visage ne suit aucun os. Le jeu la plie avec une centaine de commandes (« lèvre du bas », « coin gauche »…), chacune un nombre, rangées dans un petit
// tampon à part, que lui seul a. Une étape du calcul de l'animation (expr) les lit à chaque image, en pause comprise. Les écrire ailleurs, dans le grand tampon du
// corps, ne bouge que les dents et la langue, qui passaient à travers les lèvres.
//
// Tâche de cette étape : +0x28 le tampon, +0x30 son gabarit, +0x40 le personnage, dont +0x40 est le squelette S. Gabarit : +0 la table des cases (12 octets : nom,
// piste, genre, drapeaux, place en nombres), +0x28 une signature, +0x30 combien de cases, +0x34 octets du tampon, +0x40 et suivants combien de chaque genre (u16).
// Les noms sont les mêmes pour tout le monde : une prise les garde, et les retrouve quelle que soit la place qu'ils ont chez l'acteur.
#pragma once
#include "skeleton.h"

namespace visage {
constexpr int MAX = 160;
constexpr uint32_t COMMANDES = 0x364D3BDB, AUTRES = 0x833288FB;  // les deux pistes des commandes du visage
constexpr uint32_t VIDE = 0xFFFFFFFF;  // ce que le jeu met dans une case que rien ne règle

/// Un gabarit : ses commandes, triées par nom.
struct Gabarit { std::atomic<uint64_t> signature{0}; int n = 0; uint32_t cle[MAX]; uint16_t place[MAX]; };
inline Gabarit g_gabarits[64];
inline SRWLOCK g_verrouG = SRWLOCK_INIT;
template <class T> T lu(const uint8_t* p, size_t ou) { T v; memcpy(&v, p + ou, sizeof v); return v; }

/// À appeler sous garde. Nul : ce tampon n'est pas celui d'un visage.
inline const Gabarit* gabarit(const uint8_t* g) {
    const uint32_t total = lu<uint32_t>(g, 0x30), nombres = lu<uint32_t>(g, 0x34) / 4;
    if (total < 100 || total >= 420 || nombres > 4096 || lu<uint16_t>(g, 0x42) < 8 || lu<uint16_t>(g, 0x44) < 50) return nullptr;  // le corps en a 2 200 ; de loin, le visage n'a pas de calcul à lui
    const uint64_t s = lu<uint64_t>(g, 0x28);
    if (!s) return nullptr;
    for (const Gabarit& x : g_gabarits) { const uint64_t q = x.signature.load(std::memory_order_acquire); if (q == s) return x.n ? &x : nullptr; if (!q) break; }
    AcquireSRWLockExclusive(&g_verrouG);
    Gabarit* r = nullptr;
    for (Gabarit& x : g_gabarits) { if (x.signature == s) { r = &x; break; } if (!x.signature) { r = &x; break; } }
    if (r && !r->signature) {
        const uint8_t* t = lu<const uint8_t*>(g, 0);
        std::pair<uint32_t, uint16_t> v[MAX];
        int n = 0;
        for (uint32_t i = 0; i < total; i++, t += 12) {
            const uint32_t nom = lu<uint32_t>(t, 0), piste = lu<uint32_t>(t, 4);
            const int genre = t[8], place = lu<uint16_t>(t, 10);
            if ((piste != COMMANDES && piste != AUTRES) || (genre != 3 && genre != 4)) continue;  // 4 : un nombre ; 3 : deux (la direction d'un œil)
            for (int k = 0; k < (genre == 3 ? 2 : 1) && n < MAX && uint32_t(place + k) < nombres; k++) v[n++] = {(nom ^ (piste == AUTRES ? AUTRES : 0)) + uint32_t(k) * 0x9E3779B9u, uint16_t(place + k)};
        }
        std::sort(v, v + n);
        for (int i = 0; i < n; i++) r->cle[i] = v[i].first, r->place[i] = v[i].second;
        r->n = n >= 40 ? n : 0;
        r->signature.store(s, std::memory_order_release);
    }
    ReleaseSRWLockExclusive(&g_verrouG);
    return r && r->n ? r : nullptr;
}

/// Ce que le jeu vient de régler sur chaque visage, pour l'enregistreur.
struct Vu { std::atomic<const void*> s{nullptr}; std::atomic<uint32_t> tour{0}; const Gabarit* g = nullptr; ULONGLONG quand = 0; float v[MAX]; };
inline Vu g_vus[64];
inline std::atomic<bool> g_ecoute{false};
inline std::atomic<long> g_notes{0}, g_poses{0}, g_fautes{0};
inline void noter(const void* s, const Gabarit& g, const float* f) {
    Vu* x = nullptr;
    const ULONGLONG m = GetTickCount64();
    for (Vu& q : g_vus) if (q.s.load(std::memory_order_relaxed) == s) { x = &q; break; }
    for (Vu& q : g_vus) if (!x) {
        const void* a = q.s.load(std::memory_order_relaxed);
        if ((!a || m - q.quand > 2000) && q.s.compare_exchange_strong(a, s)) x = &q;
    }
    if (!x) return;
    x->tour.fetch_add(1, std::memory_order_acq_rel);  // impair : en train d'écrire
    x->g = &g, x->quand = m;
    for (int i = 0; i < g.n; i++) x->v[i] = f[g.place[i]];
    x->tour.fetch_add(1, std::memory_order_acq_rel);
    g_notes++;
}
/// Fil du script : ses commandes, si le jeu les a calculées il y a moins de MS. Rend combien.
inline int lire(const void* s, float* v, const Gabarit*& g, ULONGLONG ms = 250) {
    for (Vu& q : g_vus) if (s && q.s.load(std::memory_order_relaxed) == s) for (int essai = 0; essai < 4; essai++) {
        const uint32_t a = q.tour.load(std::memory_order_acquire);
        if (a & 1) { YieldProcessor(); continue; }
        if (!q.g || GetTickCount64() - q.quand > ms) return 0;
        g = q.g;
        memcpy(v, q.v, size_t(g->n) * 4);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (q.tour.load(std::memory_order_acquire) == a) return g->n;
    }
    return 0;
}

/// Labo : ce que le jeu a mis dans tout le tampon d'un visage, ce que la prise ne garde pas compris.
struct Fouille { std::atomic<const void*> s{nullptr}; std::atomic<int> n{0}; uint32_t nom[512], piste[512]; uint8_t genre[512]; float v[512][4]; bool garde[512]; };
inline Fouille g_fouille;
inline void fouiller(const void* s, const uint8_t* gab, const Gabarit& g, const float* f) {
    const uint8_t* t = lu<const uint8_t*>(gab, 0);
    const int total = int(std::min(lu<uint32_t>(gab, 0x30), 512u));
    for (int i = 0; i < total; i++, t += 12) {
        const int place = lu<uint16_t>(t, 10), k = t[8] == 4 ? 1 : t[8] == 3 ? 2 : 4;
        g_fouille.nom[i] = lu<uint32_t>(t, 0), g_fouille.piste[i] = lu<uint32_t>(t, 4), g_fouille.genre[i] = t[8];
        for (int j = 0; j < 4; j++) g_fouille.v[i][j] = j < k ? f[place + j] : 0;
        g_fouille.garde[i] = std::find(g.place, g.place + g.n, uint16_t(place)) != g.place + g.n;
    }
    g_fouille.s = nullptr, g_fouille.n = total;
}

/// Labo : le visage au repos, sauf une commande, poussée à fond.
struct Pousse { std::atomic<bool> oui{false}; std::atomic<uint32_t> cle{0}; std::atomic<float> v{0}; };
inline Pousse g_pousse;

inline int g_crochet;
inline HMODULE g_module;
inline squelette::CopieFn g_vraie;
inline relais::Reprise g_reprise;
inline void passer(const uint8_t* t) {
    __try {
        const uint8_t* gab = lu<const uint8_t*>(t, 0x30);
        const Gabarit* g = gab ? gabarit(gab) : nullptr;
        if (!g) return;
        const uint8_t* qui = lu<const uint8_t*>(t, 0x40);
        const void* s = qui ? lu<const void*>(qui, 0x40) : nullptr;
        float* f = lu<float*>(t, 0x28);
        if (!s || !f) return;
        if (g_ecoute) noter(s, *g, f);
        if (g_fouille.s.load(std::memory_order_relaxed) == s) fouiller(s, gab, *g, f);
        if (!squelette::g_nombre.load(std::memory_order_relaxed)) return;
        AcquireSRWLockShared(&squelette::g_verrou);
        __try {
            if (const squelette::Voulue* w = squelette::g_banques[squelette::g_devant].chercher(s); w && w->nv) {
                for (int i = 0, j = 0; i < g->n && j < w->nv;) {
                    if (g->cle[i] < w->vCle[j]) i++;
                    else if (g->cle[i] > w->vCle[j]) j++;
                    else {
                        float& y = f[g->place[i++]];
                        const float x = w->visage[size_t(j++)];
                        y = w->poids >= 1 ? x : (std::isfinite(y) ? y : 0) * (1 - w->poids) + x * w->poids;
                    }
                }
                g_poses++;
                if (g_pousse.oui) for (int i = 0; i < g->n; i++) f[g->place[i]] = g->cle[i] == g_pousse.cle ? g_pousse.v.load() : 0.f;
            }
        } __finally { ReleaseSRWLockShared(&squelette::g_verrou); }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fautes++;
    }
}
inline bool __fastcall expr(uint8_t* t) {
    squelette::g_dedans++;
    if (g_ecoute.load(std::memory_order_relaxed) || g_fouille.s.load(std::memory_order_relaxed) || squelette::g_nombre.load(std::memory_order_relaxed)) passer(t);
    const bool r = g_vraie(t);
    squelette::g_dedans--;
    return r;
}
inline bool accrocher() {
    if (g_crochet) return g_crochet > 0;
    if (!vh::hookInstall || !vh::hookRemove) return false;
    int n = 0;
    auto p = relais::chercher("41 57 41 56 41 55 41 54 56 57 55 53 48 81 EC C8 00 00 00 48 8B 51 68 48 8B 41 38 4C 8B 41 50 4C 8B 79 28 4C 8B 61 30 4C 8B 71 40 48 8B 59 48", &n);
    g_crochet = p && n == 1 ? vh::hookInstall(g_module, p, reinterpret_cast<void*>(&expr), reinterpret_cast<void**>(&g_vraie), nullptr, 0) : -1;
    if (g_crochet <= 0 && p && relais::reprendre(p, reinterpret_cast<void*>(&expr), reinterpret_cast<void**>(&g_vraie), g_reprise)) g_crochet = squelette::REPRIS;
    if (g_crochet <= 0) g_crochet = -1;
    return g_crochet > 0;
}
inline void decrocher() {  // avant squelette::decrocher, qui attend que plus personne ne soit dedans
    g_ecoute = false;
    if (g_crochet > 0 && !relais::rendre(g_reprise)) vh::hookRemove(g_crochet);
    g_crochet = 0;
}

// ---------------------------------------------------------------- dans le fichier : chaque commande sur deux octets
constexpr int16_t RIEN16 = -32768;
constexpr float PAS = 8000;  // jusqu'à ±4
inline int16_t serrer(float x) { return std::isfinite(x) ? int16_t(std::clamp(std::lround(std::clamp(x, -4.f, 4.f) * PAS), -32767l, 32767l)) : RIEN16; }
inline float ouvrir(int16_t x) { float f = float(x) / PAS; if (x == RIEN16) memcpy(&f, &VIDE, 4); return f; }
inline float meler(int16_t a, int16_t b, float k) { return a == RIEN16 || b == RIEN16 ? ouvrir(k < 0.5f ? a : b) : (float(a) + (float(b) - float(a)) * k) / PAS; }

/// Ce qu'une prise garde d'un visage : les noms de ses commandes, puis leurs valeurs, entières de temps en temps, sinon ce qui a changé.
struct Ref { float t; uint32_t ou; uint8_t quoi; uint16_t noms; };  // QUOI : 0 ce qui change, 1 tout, 2 plus rien à partir d'ici
struct Suite {
    std::vector<std::vector<uint32_t>> noms;
    std::vector<Ref> refs;
    int lu = -1;
    int16_t avant[MAX]{}, apres[MAX]{};
};
inline void deballer(const uint8_t* o, size_t taille, const Suite& s, int i, int16_t* v) {
    const Ref& r = s.refs[size_t(i)];
    const int n = int(s.noms[r.noms].size());
    size_t ou = r.ou + 5 + size_t(n + 7) / 8;
    if (r.quoi > 1 || ou > taille) return;
    for (int k = 0; k < n; k++) if (o[r.ou + 5 + size_t(k) / 8] >> (k % 8) & 1 && ou + 2 <= taille) memcpy(&v[k], o + ou, 2), ou += 2;
}
/// Le visage à l'instant T, dans V et CLE ; rend combien de commandes, 0 quand la prise n'en a pas à ce moment-là.
/// Seul l'instant compte : en arrière, au ralenti, arrêté ou à l'export, c'est la même image.
inline int aLinstant(const uint8_t* o, size_t taille, Suite& s, float t, float* v, uint32_t* cle) {
    auto it = std::upper_bound(s.refs.begin(), s.refs.end(), t, [](float x, const Ref& r) { return x < r.t; });
    if (it == s.refs.begin()) return 0;
    const int i = int(it - s.refs.begin()) - 1;
    const Ref& r = s.refs[size_t(i)];
    if (r.quoi == 2) return 0;
    if (s.lu != i) {
        int k = i;
        while (k > 0 && s.refs[size_t(k)].quoi != 1) k--;
        if (s.lu >= k && s.lu < i) k = s.lu + 1;
        else for (int16_t& x : s.avant) x = RIEN16;
        for (; k <= i; k++) deballer(o, taille, s, k, s.avant);
        s.lu = i;
        memcpy(s.apres, s.avant, sizeof s.apres);
        if (size_t(i) + 1 < s.refs.size() && s.refs[size_t(i) + 1].noms == r.noms) deballer(o, taille, s, i + 1, s.apres);
    }
    float k = 0;
    if (size_t(i) + 1 < s.refs.size()) if (const float tb = s.refs[size_t(i) + 1].t; tb > r.t && tb - r.t <= 0.5f && s.refs[size_t(i) + 1].noms == r.noms && s.refs[size_t(i) + 1].quoi < 2) k = std::clamp((t - r.t) / (tb - r.t), 0.f, 1.f);
    const auto& noms = s.noms[r.noms];
    for (size_t j = 0; j < noms.size(); j++) cle[j] = noms[j], v[j] = meler(s.avant[j], s.apres[j], k);
    return int(noms.size());
}
}  // namespace visage
