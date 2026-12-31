// Le son du film, joué par le mod lui-même et entendu d'où est la caméra.
//
// Ce sont les bruits gardés un par un (sound_sources.h), remélangés pour la place de la caméra, celle de l'enregistrement comprise. Le .wav gardé à
// côté (game_audio.h) ne sert qu'à les caler : Windows y a mêlé tout ce que joue le jeu, donc aussi ce qu'il envoie à la manette (vibrations, petit
// haut-parleur) et les sons de ses menus. Un clip d'avant la 1.18.0 n'a que lui : on l'éloigne et on l'étouffe à mesure que la caméra s'écarte.
//
// Une piste ajoutée au clip a ses propres bruits. On n'en garde que ce qui se passe tout près de ce que l'on y joue, et l'on verse le tout dans
// le même mélange : la ville, l'ambiance et ses échos y sont déjà, du clip.
//
// Quatre fils : celui de l'image dit où en est la prise et d'où l'on regarde (suivre) ; deux lisent les fichiers d'avance, l'un du clip, l'autre
// des pistes ajoutées ; un autre remplit la carte son. Le jeu, coupé pendant l'édition, a sa piste dans le mélangeur de Windows ; ce son-ci a la sienne.
#pragma once
#include "vfx_sound.h"
#include "audio_effects.h"
#include "game_audio.h"
#include "sound_sources.h"

#include <avrt.h>

#pragma comment(lib, "avrt.lib")

namespace ecoute {
using voix::HZ;
using voix::Oreille;
inline void (*journal)(const std::wstring&);
inline std::function<void(const std::string&)> annoncer;
inline std::wstring dossier;
constexpr int TRANCHE = 24576, PAS = voix::PAS_FILM;
constexpr double DEMI = double(TRANCHE) / HZ;

struct Pose { float t; Vec p, r; };
/// Ce que montre l'image : l'instant de la prise, sa vitesse, et d'où l'on regarde (AILLEURS : pas de la caméra de l'enregistrement, qui est en CLIP).
struct Ordre {
    double t = 0, film = -1;  // l'instant de la prise, et celui du film
    float v = 1;
    bool joue = false, ailleurs = false;
    int plan = -1;
    Oreille o, clip;
    LONGLONG q = 0;
    uint32_t cachees = 0;  // les pistes que l'on ne montre pas : un bit chacune
    bruitage::Liste vfx;   // ce que font entendre les effets du montage
};
inline double frequence() { return voix::Capture::frequence(); }
inline LONGLONG heure() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return q.QuadPart; }

/// Où passe quelqu'un ou quelque chose, au temps de sa prise. RAYON : jusqu'où un bruit vient de lui.
struct Trajet { std::vector<std::pair<float, Vec>> ou; float rayon = 4; };
/// Le retard et le volume trouvés pour une prise : un clip que l'on rouvre ne se recale pas.
struct Calage { double retard; float gain; };
inline std::mutex g_verrouCales;
inline std::map<std::string, Calage> g_cales;

/// Le son d'une prise : ses fichiers, et ce qui en est chargé autour de la lecture.
struct Bande {
    std::string nom;
    std::vector<Trajet> siens;          // d'une piste ajoutée : on ne garde que ses bruits à eux
    std::vector<Pose> cams;
    HANDLE wav = INVALID_HANDLE_VALUE;
    int64_t trames = 0;
    std::unique_ptr<voix::Fichier> f;
    std::atomic<bool> prete{false};     // les fichiers sont ouverts
    std::atomic<double> la{0};          // où en est la lecture
    std::atomic<float> vite{1};
    bool seule = false;                 // l'export : pas de fil qui lit d'avance, elle va chercher elle-même ce qu'on lui demande
    std::mutex verrou;
    using Tranche = std::vector<int16_t>;
    std::map<int, std::shared_ptr<Tranche>> tranches;
    std::map<int, std::shared_ptr<voix::Page>> pages;
    ~Bande() { if (wav != INVALID_HANDLE_VALUE) CloseHandle(wav); }

    Oreille clip(double x) const {
        if (cams.empty()) return {};
        const auto i = std::upper_bound(cams.begin(), cams.end(), float(x), [](float t, const Pose& p) { return t < p.t; });
        const Pose& p = i == cams.begin() ? *i : i[-1];
        return voix::oreille(p.p, p.r);
    }
    /// Ce bruit de la page P vient-il de l'un des siens ? Le son a jusqu'à un dixième de seconde sur l'image : à 200 km/h, c'est six mètres.
    bool leSien(const voix::Page& p, const voix::Page::Suite& s) const {
        if (s.h.genre != 1 || (s.h.sorte != voix::PLACE && s.h.sorte != voix::CUIT)) return false;
        const float* v = s.cles[s.cles.size() / 2].p;
        const float x = float(p.film + (s.h.de + s.h.n / 2) * voix::DT);
        for (const Trajet& t : siens) {
            auto i = std::lower_bound(t.ou.begin(), t.ou.end(), x - 0.12f, [](const auto& a, float y) { return a.first < y; });
            if (i != t.ou.begin()) --i;
            for (bool encore = true; encore && i != t.ou.end(); ++i) {
                const Vec a = i->second, b = i + 1 != t.ou.end() ? i[1].second : a;  // au plus près du chemin de l'un à l'autre
                const float d[3]{b.x - a.x, b.y - a.y, b.z - a.z}, w[3]{v[0] - a.x, v[1] - a.y, v[2] - a.z};
                const float l = d[0] * d[0] + d[1] * d[1] + d[2] * d[2], k = l > 1e-6f ? std::clamp((w[0] * d[0] + w[1] * d[1] + w[2] * d[2]) / l, 0.f, 1.f) : 0;
                float e = 0;
                for (int j = 0; j < 3; j++) e += (w[j] - d[j] * k) * (w[j] - d[j] * k);
                if (e < t.rayon * t.rayon) return true;
                encore = i->first < x + 0.12f;
            }
        }
        return false;
    }
    void ouvrir() {
        const std::wstring base = dossier + L"\\" + std::wstring(nom.begin(), nom.end());
        wav = CreateFileW((base + L".wav").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        uint8_t e[44];
        DWORD n = 0;
        LARGE_INTEGER t{};
        if (wav != INVALID_HANDLE_VALUE && ReadFile(wav, e, sizeof e, &n, nullptr) && n == sizeof e && !memcmp(e + 36, "data", 4) && voix::a<uint32_t>(e, 24) == HZ && GetFileSizeEx(wav, &t))
            trames = std::min<int64_t>(voix::a<uint32_t>(e, 40), t.QuadPart - 44) / 4;
        auto v = std::make_unique<voix::Fichier>();
        if (v->ouvrir(base + L".voix")) f = std::move(v);
    }
    /// Une fois pour toutes, d'un fil à elle.
    void preparer(bool avant) {
        ouvrir();
        bool su = false;
        if (std::lock_guard<std::mutex> g(g_verrouCales); f)
            if (const auto i = g_cales.find(nom); i != g_cales.end()) f->retard = i->second.retard, f->gain = i->second.gain, su = true;
        if (avant) prete = true;
        if (!su) caler();
        prete = true;
    }
    std::shared_ptr<Tranche> lire(int k) const {
        auto s = std::make_shared<Tranche>(size_t(TRANCHE) * 2);
        const int64_t de = int64_t(k) * TRANCHE;
        if (k >= 0 && de < trames) {
            OVERLAPPED o{};
            const uint64_t ou = 44 + uint64_t(de) * 4;
            o.Offset = DWORD(ou), o.OffsetHigh = DWORD(ou >> 32);
            DWORD n;
            ReadFile(wav, s->data(), DWORD(std::min<int64_t>(TRANCHE, trames - de) * 4), &n, &o);
        }
        return s;
    }
    std::shared_ptr<voix::Page> deplier(int k) const {
        auto p = f->decoder(k);
        if (p && !siens.empty()) std::erase_if(p->suites, [&](const voix::Page::Suite& s) { return !leSien(*p, s); });
        return p;
    }
    std::shared_ptr<Tranche> tranche(int k) {
        if (seule) return k >= 0 && int64_t(k) * TRANCHE < trames ? lire(k) : nullptr;
        std::lock_guard<std::mutex> g(verrou);
        const auto i = tranches.find(k);
        return i == tranches.end() ? nullptr : i->second;
    }
    std::shared_ptr<voix::Page> page(int k) {
        if (seule) return deplier(k);
        std::lock_guard<std::mutex> g(verrou);
        const auto i = pages.find(k);
        return i == pages.end() ? nullptr : i->second;
    }
    bool chargee(double x) {
        if (!prete) return false;
        if (!f) return tranche(int(std::max(0., x) / DEMI)) != nullptr;
        const int k = f->page(x - f->retard);
        return k < 0 || page(k);
    }
    /// Un pas du chargement : rend vrai s'il reste à lire. Rien d'autre que ce fil n'ajoute ni ne retire.
    bool charger() {
        const double x = la, loin = 0.8 + 0.8 * vite;
        const int a = int(std::max(0., x - 0.1) / DEMI), b = int(std::max(0., x + loin) / DEMI);
        int c = -1, d = -1;
        if (f) c = std::max(0, f->page(std::max(x - 0.1 - f->retard, f->pages.front().film))), d = std::min(int(f->pages.size()) - 1, c + b - a + 1);
        int t = -1, p = -1;
        {
            std::lock_guard<std::mutex> g(verrou);
            std::erase_if(tranches, [&](const auto& y) { return y.first < a - 2 || y.first > b + 2; });
            std::erase_if(pages, [&](const auto& y) { return y.first < c - 2 || y.first > d + 2; });
            for (int k = a; k <= b && t < 0 && !f; k++) if (!tranches.count(k)) t = k;
            for (int k = c; k >= 0 && k <= d && p < 0; k++) if (!pages.count(k)) p = k;
        }
        std::shared_ptr<Tranche> nt = t >= 0 ? lire(t) : nullptr;
        std::shared_ptr<voix::Page> np = p >= 0 ? deplier(p) : nullptr;
        std::lock_guard<std::mutex> g(verrou);
        if (nt) tranches[t] = nt;
        if (np) pages[p] = np;
        return nt || np;
    }

    /// Cale les bruits sur le son de la prise : on remélange deux secondes depuis la caméra de l'enregistrement, et on cherche où et à quel
    /// volume elles s'y retrouvent. Le retard dépend de la carte son, le volume des réglages du jeu. Le .wav a aussi ce qui est parti vers la
    /// manette : seul compte le passage qui ressemble le plus, et le volume se lit sur ce qu'ils ont en commun.
    void caler() {
        if (!f || trames < HZ) return;
        const double duree = double(trames) / HZ, L = std::min(2.0, duree - 0.3);
        if (L < 0.5) return;
        struct Essai { double x, fort; bool manette; };
        std::vector<Essai> e;
        std::vector<int16_t> s(size_t(L * HZ) * 2);
        auto lit = [&](double x) {
            OVERLAPPED o{};
            const uint64_t ou = 44 + uint64_t(x * HZ) * 4;
            o.Offset = DWORD(ou), o.OffsetHigh = DWORD(ou >> 32);
            DWORD n = 0;
            return ReadFile(wav, s.data(), DWORD(s.size() * 2), &n, &o) && n == s.size() * 2;
        };
        for (double x = 0.15; x + L < duree && e.size() < 60; x += std::max(L, duree / 60)) {
            if (!lit(x)) continue;
            double r = 0;
            for (size_t i = 0; i < s.size(); i += 7) r += double(s[i]) * s[i];
            bool manette = false;
            for (const auto& p : f->pages) manette |= p.choc > 0.002f && p.film < x + L && p.film > x - 0.6;
            e.push_back({x, r, manette});
        }
        std::sort(e.begin(), e.end(), [](const Essai& u, const Essai& v) { return u.manette != v.manette ? v.manette : u.fort > v.fort; });
        double mieux = 0, retard = 0, gain = 1;
        const double sait = f->retard;
        f->retard = 0;
        std::vector<float> v;
        constexpr size_t FOIS = 8;
        for (size_t j = 0; j < FOIS && mieux < 0.97; j++) {
            const size_t i = e.size() * j / FOIS;
            if (i >= e.size() || (j && i == e.size() * (j - 1) / FOIS)) continue;
            if (!lit(e[i].x) || !voix::rendre(*f, e[i].x, e[i].x + L, [&](double x) { return clip(x); }, [&](double x) { return clip(x); }, v)) continue;
            const int n = int(std::min(s.size(), v.size()) / 2), MAX = HZ * 15 / 100;
            std::vector<float> W(static_cast<size_t>(n)), V(W);
            for (int j = 0; j < n; j++) W[size_t(j)] = float(s[size_t(j) * 2] + s[size_t(j) * 2 + 1]) / 65536, V[size_t(j)] = (v[size_t(j) * 2] + v[size_t(j) * 2 + 1]) / 2;
            double vv0 = 0;
            for (int j = 0; j < n; j++) vv0 += double(V[size_t(j)]) * V[size_t(j)];
            if (vv0 < n * 1e-10) continue;
            for (int j = n - 1; j > 0; j--) W[size_t(j)] -= 0.95f * W[size_t(j) - 1], V[size_t(j)] -= 0.95f * V[size_t(j) - 1];  // les graves ne disent pas l'heure
            struct Accord { double pareil, volume; };
            auto pareil = [](const std::vector<float>& w, const std::vector<float>& b, int r) -> Accord {  // w retardé de r par rapport à b
                double wb = 0, ww = 0, q = 0;
                for (size_t j = 0; j + size_t(r) < w.size(); j++) wb += double(w[j + size_t(r)]) * b[j], ww += double(w[j + size_t(r)]) * w[j + size_t(r)], q += double(b[j]) * b[j];
                if (!(ww > 0 && q > 0)) return {0, 1};
                return {wb / std::sqrt(ww * q), wb / q};
            };
            std::vector<float> w8, v8;
            for (int j = 0; j + 8 <= n; j += 8) { float x = 0, y = 0; for (int k = 0; k < 8; k++) x += W[size_t(j + k)], y += V[size_t(j + k)]; w8.push_back(x), v8.push_back(y); }
            int gros = 0;
            double c = -1;
            for (int r = 0; r < MAX / 8; r++) if (const double x = pareil(w8, v8, r).pareil; x > c) c = x, gros = r * 8;
            c = -1;
            int fin = 0;
            double volume = 1;
            for (int r = std::max(0, gros - 10); r <= gros + 10; r++) if (const Accord x = pareil(W, V, r); x.pareil > c) c = x.pareil, volume = x.volume, fin = r;
            if (c > mieux) mieux = c, retard = double(fin) / HZ, gain = volume;
        }
        f->retard = mieux > 0.5 ? retard : sait;
        f->gain = mieux > 0.8 ? float(std::clamp(gain, 0.25, 1.5)) : 1;  // en dessous, ce qui les sépare fausserait la mesure
        if (std::lock_guard<std::mutex> g(g_verrouCales); true) g_cales[nom] = {f->retard, f->gain};
        if (journal) {
            wchar_t t[160];
            swprintf_s(t, L"bruits calés sur le son du clip : %.1f ms, volume × %.2f, ressemblance %.0f %%%s", f->retard * 1000, double(f->gain), mieux * 100, mieux > 0.5 ? L"" : L" (trop faible : réglages d'office)");
            journal(t);
        }
    }
};

inline std::mutex g_verrou;               // l'ordre et la bande, entre le fil de l'image et les deux autres
inline Ordre g_ordre;
inline std::shared_ptr<Bande> g_bande;
/// Une piste ajoutée : sa bande commence à l'instant A du clip ; on en garde de DE à FIN, à son temps. RANG : son bit dans Ordre::cachees.
struct Ajout { std::shared_ptr<Bande> b; double a = 0, de = 0, fin = 0; int rang = 0; };
using Ajouts = std::shared_ptr<const std::vector<Ajout>>;
inline Ajouts g_ajouts;
inline std::shared_ptr<const timbre::Liste> g_timbres = std::make_shared<timbre::Liste>();  // les effets posés sur les sons du film
inline std::atomic<float> g_niveau{1};  // le volume du son des clips, sous la musique du film
inline std::atomic<bool> g_muet{false}, g_arret{false}, g_pret{false}, g_ajoutsLa{false};
inline HANDLE g_lire, g_lireAjouts, g_jouer;
inline std::thread g_filLecture, g_filAjouts, g_filSon;
struct Mesures { std::atomic<long> trous{0}, sauts{0}, blocs{0}; std::atomic<float> ecart{0}, cout{0}, pire{0}; std::atomic<double> pos{0}; };
inline Mesures g_mesures;
inline std::mutex g_verrouTemoin;         // labo : ce qui est parti vers la carte son
inline std::vector<float> g_temoin;
inline std::atomic<size_t> g_temoinVoulu{0};

/// Les pages qui servent en ce moment, pour ne pas les redemander à chaque pas.
struct Pages {
    std::shared_ptr<voix::Page> pg[2];
    int kp[2]{-1, -1};
    const voix::Page* de(Bande& b, int k) {
        if (kp[k & 1] != k || !pg[k & 1]) pg[k & 1] = b.page(k), kp[k & 1] = k;
        return pg[k & 1].get();
    }
    void lacher() { pg[0].reset(), pg[1].reset(), kp[0] = kp[1] = -1; }
};

/// Le son du film, dans l'ordre, à la vitesse du film.
struct Moteur {
    std::shared_ptr<Bande> b;
    Ajouts ajouts;
    struct Voie { voix::Table table; Pages pages; float monte = 0; };
    std::vector<Voie> voies;        // une par piste ajoutée
    Ordre o;
    voix::Table table;
    voix::Limiteur limite, limiteT;
    timbre::Bus timbres;            // les effets posés sur le son des clips
    bruitage::Melange vfx;
    Oreille oreille;
    int plan = -99;
        double pos = 0;                 // le prochain échantillon à jouer, compté dans la prise
    int64_t fin = 0;                // la suite de la prise déjà mélangée s'arrête là
    static constexpr int N = 1024;  // et tient ici
    float G[N]{}, D[N]{};
    float env = 0, ecart = 0, niveau = 1;
    float passe[2]{}, eloigne = 0, bouche = 1;
    bool tient = false;             // on suit l'image ; sinon on se tait et on repart d'où elle est
    std::shared_ptr<Bande::Tranche> tr;
    int kt = -1;
    Pages pages;

    void repartir(double x) {
        pos = std::floor(x * HZ), fin = int64_t(pos) - 2, table.oublier(), ecart = 0, plan = -99, tient = true;
        for (Voie& v : voies) v.table.oublier(), v.monte = 0;
        vfx.oublier();
        passe[0] = passe[1] = 0;
    }
    void lacher() { b.reset(), ajouts.reset(), voies.clear(), tr.reset(), kt = -1, pages.lacher(); }
    /// Les bruits des pistes ajoutées, par-dessus. Elles arrivent et s'en vont en quelques millisecondes, sans claquement.
    void lesAjouts(double x, float* g, float* d) {
        for (size_t i = 0; ajouts && i < ajouts->size(); i++) {
            const Ajout& p = (*ajouts)[i];
            Voie& v = voies[i];
            const double y = x - p.a;
            const bool la = y >= p.de && y < p.fin && !(o.cachees >> p.rang & 1);
            if (!p.b->prete || !p.b->f || (!la && v.monte <= 0)) continue;
            if (v.monte <= 0) v.table.oublier();
            const float avant = v.monte;
            v.monte = std::clamp(v.monte + (la ? 0.17f : -0.17f), 0.f, 1.f);
            float eg[PAS]{}, ed[PAS]{};
            const Oreille clip = p.b->clip(y - p.b->f->retard);
            v.table.f = p.b->f.get();
            if (!v.table.ajouter(y, PAS, o.ailleurs ? oreille : b->clip(x), clip, eg, ed, [&](int k) { return v.pages.de(*p.b, k); })) g_mesures.trous++;
            for (int j = 0; j < PAS; j++) {
                const float k = (avant + (v.monte - avant) * float(j) / PAS) * p.b->f->gain;
                g[j] += eg[j] * k, d[j] += ed[j] * k;
            }
        }
    }
    /// Les 64 échantillons suivants de la prise.
    void bloc() {
        float g[PAS]{}, d[PAS]{};
        const double x = double(fin) / HZ;
        float d2 = 0;
        for (int i = 0; i < 3; i++) d2 += (o.o.p[i] - oreille.p[i]) * (o.o.p[i] - oreille.p[i]);
        if (plan != o.plan || d2 > 25) oreille = o.o, plan = o.plan;  // une coupe : on y est tout de suite
        else for (int i = 0; i < 3; i++) oreille.p[i] += (o.o.p[i] - oreille.p[i]) * 0.1f, oreille.d[i] += (o.o.d[i] - oreille.d[i]) * 0.1f;
        if (b->f) {
            table.f = b->f.get();
            const Oreille clip = b->clip(x - b->f->retard);
            if (!table.ajouter(x, PAS, o.ailleurs ? oreille : clip, clip, g, d, [&](int k) { return pages.de(*b, k); })) g_mesures.trous++;
            for (int i = 0; i < PAS; i++) g[i] *= b->f->gain, d[i] *= b->f->gain;
        } else duClip(g, d);
        lesAjouts(x, g, d);
        vfx.verser(o.vfx, x, PAS, o.ailleurs ? oreille : b->clip(x), g, d);
        for (int i = 0; i < PAS; i++) G[(fin + i) & (N - 1)] = g[i], D[(fin + i) & (N - 1)] = d[i];
        fin += PAS;
    }
    /// Un clip sans ses bruits : tout vient d'où était la caméra, là où se passait la scène.
    void duClip(float* g, float* d) {
        float sg[PAS]{}, sd[PAS]{};
        for (int i = 0; i < PAS; i++) {
            const int64_t n = fin + i;
            if (n < 0) continue;
            if (const int q = int(n / TRANCHE); q != kt || !tr) {
                tr = b->tranche(q), kt = q;
                if (!tr) { if (n < b->trames) g_mesures.trous++; break; }
            }
            const int16_t* s = tr->data() + (n % TRANCHE) * 2;
            sg[i] = float(s[0]) / 32768, sd[i] = float(s[1]) / 32768;
        }
        float loin = 0, cote = 0;
        if (o.ailleurs) {
            for (int i = 0; i < 3; i++) { const float v = o.clip.p[i] - oreille.p[i]; loin += v * v, cote += v * oreille.d[i]; }
            loin = std::sqrt(loin), cote /= std::max(loin, 1.f);
        }
        eloigne += (loin - eloigne) * 0.1f;
        if (eloigne > 3) {
            const float e = eloigne - 3, vol = std::pow(1 + e / 6, -0.75f), rond = std::min(1.f, e / 20), a = (cote * 0.85f + 1) * place::PI / 4;
            const float coupe = 1 - std::exp(-2 * place::PI * (18000 / (1 + e / 25)) / HZ), vg = 1.4142f * std::cos(a), vd = 1.4142f * std::sin(a);
            for (int i = 0; i < PAS; i++) {
                const float m = (sg[i] + sd[i]) / 2;
                passe[0] += ((sg[i] + (m * vg - sg[i]) * rond) - passe[0]) * coupe, passe[1] += ((sd[i] + (m * vd - sd[i]) * rond) - passe[1]) * coupe;
                sg[i] = passe[0] * vol, sd[i] = passe[1] * vol;
            }
        } else passe[0] = sg[PAS - 1], passe[1] = sd[PAS - 1];
        for (int i = 0; i < PAS; i++) g[i] += sg[i], d[i] += sd[i];
    }
    /// Les N échantillons suivants, à la vitesse PAS.
    void derouler(float* s, int n, double pas) {
        float g[PAS], d[PAS];
        for (int fait = 0; fait < n;) {
            const int m = std::min(PAS, n - fait);
            for (int i = 0; i < m; i++) {
                const int64_t k = int64_t(pos);
                while (fin < k + 3) { if (fin < k - 1) fin = k - 1; bloc(); }
                const float f = float(pos - double(k));
                auto lire = [&](const float* t) {
                    const float a = t[(k - 1) & (N - 1)], x = t[k & (N - 1)], y = t[(k + 1) & (N - 1)], z = t[(k + 2) & (N - 1)];
                    return x + 0.5f * f * (y - a + f * (2 * a - 5 * x + 4 * y - z + f * (3 * (x - y) + z - a)));
                };
                env = std::clamp(env + (tient ? 1.f : -1.f) / (0.008f * HZ), 0.f, 1.f);
                g[i] = lire(G) * env, d[i] = lire(D) * env;
                pos += pas;
            }
            limite.passer(g, d, m);
            for (int i = 0; i < m; i++) s[(fait + i) * 2] = g[i], s[(fait + i) * 2 + 1] = d[i];
            fait += m;
        }
    }
    /// Les effets posés dans le film sur le son des clips. FILM : l'instant du film de la première trame.
    void timbrer(const timbre::Liste& l, float* s, int n, double film) {
        if (!timbres.sert(l, 1)) return;
        timbres.passer(l, 1, s, n, film);
        for (int de = 0; de < n; de += PAS) {  // des basses poussées ne craquent pas
            const int m = std::min(PAS, n - de);
            float g[PAS], d[PAS];
            for (int i = 0; i < m; i++) g[i] = s[(de + i) * 2], d[i] = s[(de + i) * 2 + 1];
            limiteT.passer(g, d, m);
            for (int i = 0; i < m; i++) s[(de + i) * 2] = g[i], s[(de + i) * 2 + 1] = d[i];
        }
    }
    /// L'export : ce que l'on entend pendant une image du film, qui va de l'instant X de la prise à X + DUREE × PAS. Sans carte son ni horloge, le
    /// même film donne toujours le même son. SORT : ce sont les derniers instants avant une coupe.
    void image(const Ordre& quoi, float* s, int n, double pas, bool sort) {
        o = quoi;
        if (!tient && env <= 0) repartir(o.t);
        tient = !sort, derouler(s, n, pas);
    }
    /// N échantillons pour la carte son, qui seront entendus dans AVANCE secondes.
    void remplir(float* s, int n, double avance) {
        std::shared_ptr<Bande> b2;
        Ajouts a2;
        std::shared_ptr<const timbre::Liste> t2;
        {
            std::lock_guard<std::mutex> g(g_verrou);
            o = g_ordre, b2 = g_bande, a2 = g_ajouts, t2 = g_timbres;
        }
        const double age = double(heure() - o.q) / frequence(), vise = o.t + o.v * (age + avance);
        const bool jouer = b2 && b2 == b && o.joue && !g_muet && age < 0.35 && b->prete;
        if (jouer && tient) {
            const double e = vise * HZ - pos, large = std::max(1.f, o.v);
            ecart += (float(e / HZ) - ecart) * 0.03f;
            if (std::fabs(e) > 0.25 * HZ * large || std::fabs(ecart) > 0.07 * large) tient = false, g_mesures.sauts++;
        } else if (!jouer) tient = false;
        if (!tient && env <= 0) {
            if (b2 != b) lacher(), b = b2, ajouts = a2, voies.resize(a2 ? a2->size() : 0);
            if (b && o.joue && !g_muet && age < 0.35 && b->chargee(vise)) repartir(vise);
        }
        if (!tient && env <= 0) return void(memset(s, 0, size_t(n) * 8));
        const double reste = std::fabs(ecart) > 0.008f ? ecart - std::copysign(0.008, double(ecart)) : 0;
        const double pas = o.v * (1 + std::clamp(reste * 0.4, -0.01, 0.01));  // un écart se rattrape sans que la hauteur du son change
        derouler(s, n, pas);
        timbrer(*t2, s, n, jouer && o.film >= 0 ? std::max(0.0, o.film + age + avance) : -1);
        const float vers = g_niveau, de = niveau;
        if (vers != 1 || de != 1) for (int i = 0; i < n; i++) { const float k = de + (vers - de) * float(i + 1) / float(n); s[i * 2] *= k, s[i * 2 + 1] *= k; }
        niveau = vers;
        g_mesures.pos = pos / HZ, g_mesures.ecart = ecart;
    }
};

inline void dire(bool oui) {
    if (g_pret.exchange(oui) != oui && annoncer) annoncer(oui ? "son 1" : "son 0");
}
inline void lire() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    std::shared_ptr<Bande> faite;
    while (!g_arret) {
        std::shared_ptr<Bande> b;
        {
            std::lock_guard<std::mutex> g(g_verrou);
            b = g_bande;
        }
        if (b != faite) {
            if (b) b->preparer(true);
            faite = b;
        }
        if (!b || !b->charger()) WaitForSingleObject(g_lire, b ? 40 : INFINITE);
    }
}
/// La même chose pour les pistes ajoutées, à part : le clip n'attend pas qu'elles soient calées.
inline void lireAjouts() {
    bruitage::charger();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    while (!g_arret) {
        Ajouts l;
        {
            std::lock_guard<std::mutex> g(g_verrou);
            l = g_ajouts;
        }
        bool reste = false, neuve = false;
        for (size_t i = 0; l && i < l->size() && !g_arret; i++) {
            Bande& b = *(*l)[i].b;
            if (b.prete) reste |= b.f && b.charger();
            else if (!neuve) b.preparer(false), reste = neuve = true;  // une à la fois : les autres se remplissent entre-temps
        }
        l.reset();
        if (!reste) WaitForSingleObject(g_lireAjouts, g_ajoutsLa ? 40 : INFINITE);
    }
}
/// Une sortie de son, jusqu'à ce qu'elle disparaisse, que Windows en préfère une autre, ou que plus rien ne soit à jouer. Rend faux si elle ne s'ouvre pas.
inline bool sortie(Moteur& m) {
    son::Com<IMMDeviceEnumerator> e;
    son::Com<IMMDevice> d;
    son::Com<IAudioClient> c;
    son::Com<IAudioRenderClient> r;
    son::Com<IAudioSessionControl> s;
    son::Com<IAudioSessionControl2> s2;
    LPWSTR id = nullptr;
    WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 2, HZ, HZ * 8, 8, 32, 0};
    UINT32 taille = 0;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), e.vide())) || FAILED(e->GetDefaultAudioEndpoint(eRender, eConsole, &d.p)) ||
        FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, c.vide())) ||
        FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 400000, 0, &f, &son::NOUS)) ||
        FAILED(c->SetEventHandle(g_jouer)) || FAILED(c->GetBufferSize(&taille)) || FAILED(c->GetService(__uuidof(IAudioRenderClient), r.vide())))
        return false;
    if (SUCCEEDED(c->GetService(__uuidof(IAudioSessionControl), s.vide())) && SUCCEEDED(s->QueryInterface(__uuidof(IAudioSessionControl2), s2.vide()))) {
        s->SetDisplayName(L"ViceCut", nullptr);
        son::Com<ISimpleAudioVolume> v;
        if (SUCCEEDED(c->GetService(__uuidof(ISimpleAudioVolume), v.vide()))) v->SetMute(FALSE, nullptr);
    }
    if (FAILED(d->GetId(&id))) id = nullptr;
    const std::wstring moi = id ? id : L"";
    CoTaskMemFree(id);
    REFERENCE_TIME latence = 0;
    c->GetStreamLatency(&latence);
    if (FAILED(c->Start())) return false;
    dire(true);
    ULONGLONG regarde = GetTickCount64(), silence = regarde;
    bool va = true;
    while (va && !g_arret) {
        WaitForSingleObject(g_jouer, 200);
        UINT32 plein = 0;
        if (FAILED(c->GetCurrentPadding(&plein))) break;
        if (const UINT32 n = taille - plein; n >= 128) {
            BYTE* o;
            if (FAILED(r->GetBuffer(n, &o))) break;
            const LONGLONG q = heure();
            m.remplir(reinterpret_cast<float*>(o), int(n), double(plein) / HZ + double(latence) / 1e7);
            const float ms = float(double(heure() - q) * 1000 / frequence());
            g_mesures.blocs++, g_mesures.cout = g_mesures.cout + (ms - g_mesures.cout) * 0.02f;
            if (ms > g_mesures.pire) g_mesures.pire = ms;
            if (g_temoinVoulu) {
                std::lock_guard<std::mutex> g(g_verrouTemoin);
                const float* x = reinterpret_cast<const float*>(o);
                g_temoin.insert(g_temoin.end(), x, x + size_t(n) * 2);
                if (g_temoin.size() >= g_temoinVoulu) g_temoinVoulu = 0;
            }
            if (FAILED(r->ReleaseBuffer(n, 0))) break;
        }
        const ULONGLONG t = GetTickCount64();
        if (t - regarde > 2000) {  // un casque branché, une autre sortie choisie : on y passe
            regarde = t;
            son::Com<IMMDevice> x;
            LPWSTR y = nullptr;
            if (SUCCEEDED(e->GetDefaultAudioEndpoint(eRender, eConsole, &x.p)) && SUCCEEDED(x->GetId(&y))) va = moi == y;
            CoTaskMemFree(y);
        }
        {
            std::lock_guard<std::mutex> g(g_verrou);
            if (g_bande) silence = t;
        }
        if (t - silence > 1500) va = false;
    }
    c->Stop();
    return true;
}
inline void jouer() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD tache = 0;
    HANDLE pro = AvSetMmThreadCharacteristicsW(L"Pro Audio", &tache);
    auto m = std::make_unique<Moteur>();
    bool dit = false;
    while (!g_arret) {
        bool rien;
        {
            std::lock_guard<std::mutex> g(g_verrou);
            rien = !g_bande;
        }
        if (rien) { m->lacher(), WaitForSingleObject(g_jouer, INFINITE); continue; }
        if (!sortie(*m)) {
            dire(false);  // la page joue alors le son du clip, comme avant
            if (!dit && journal) journal(L"son du film : aucune sortie de son ne s'ouvre");
            dit = true;
            for (int i = 0; i < 20 && !g_arret; i++) Sleep(100);
        }
    }
    m.reset();
    if (pro) AvRevertMmThreadCharacteristics(pro);
    CoUninitialize();
}

/// Fil de l'image, à chaque image.
inline void suivre(const Ordre& o) {
    std::lock_guard<std::mutex> g(g_verrou);
    g_ordre = o;
    if (g_bande) g_bande->la = o.t, g_bande->vite = o.v;
    if (g_ajouts) for (const Ajout& p : *g_ajouts) p.b->la = std::max(p.de, o.t - p.a), p.b->vite = o.v;
}
/// Un clip s'ouvre : NOM, la caméra de son enregistrement, et les pistes qu'on lui a ajoutées.
inline void ouvrir(const std::string& nom, std::vector<Pose> cams, std::vector<Ajout> ajouts = {}) {
    for (Ajout& p : ajouts) p.b->la = p.de;
    auto b = std::make_shared<Bande>();
    b->nom = nom, b->cams = std::move(cams);
    {
        std::lock_guard<std::mutex> g(g_verrou);
        g_ajoutsLa = !ajouts.empty();
        g_ajouts = ajouts.empty() ? nullptr : std::make_shared<const std::vector<Ajout>>(std::move(ajouts));
        g_bande = std::move(b), g_ordre = {};
    }
    g_mesures.trous = g_mesures.sauts = g_mesures.blocs = 0, g_mesures.pire = 0;
    if (!g_lire) {
        for (HANDLE* e : {&g_lire, &g_lireAjouts, &g_jouer}) *e = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        g_filLecture = std::thread(lire), g_filAjouts = std::thread(lireAjouts), g_filSon = std::thread(jouer);
    }
    SetEvent(g_lire), SetEvent(g_lireAjouts), SetEvent(g_jouer);
    if (annoncer && g_pret) annoncer("son 1");
}
inline void fermer() {
    std::shared_ptr<Bande> b;
    Ajouts a;
    std::lock_guard<std::mutex> g(g_verrou);
    if (g_bande && journal && g_mesures.blocs) {
        wchar_t t[200];
        swprintf_s(t, L"son du film : %ld blocs, %.2f ms chacun, au pire %.2f, %ld reprises, %ld trous", long(g_mesures.blocs), double(g_mesures.cout), double(g_mesures.pire), long(g_mesures.sauts), long(g_mesures.trous));
        journal(t);
    }
    b.swap(g_bande), a.swap(g_ajouts), g_ajoutsLa = false;
}
/// Avant que le mod soit retiré de la mémoire.
inline void arreter() {
    if (!g_lire) return;
    fermer();
    g_arret = true;
    SetEvent(g_lire), SetEvent(g_lireAjouts), SetEvent(g_jouer);
    g_filLecture.join(), g_filAjouts.join(), g_filSon.join();
    for (HANDLE* e : {&g_lire, &g_lireAjouts, &g_jouer}) CloseHandle(*e), *e = nullptr;
}
}  // namespace ecoute
