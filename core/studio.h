// Le studio photo : l'aperçu de chaque véhicule du menu (garage.h), pris dans le jeu lui-même. Outil d'atelier : seul le labo le met en route,
// quand le jeu change de version ; ce qu'il fabrique (ui\garage\) est livré avec le mod.
//
// Un véhicule après l'autre, au même endroit, à la même heure : il tourne sur lui-même devant une caméra fixe, un tour en IMAGES images, écrites
// aussitôt en vidéo. Pour les variantes, deux photos suffisent.
#pragma once
#include "garage.h"
#include "export.h"

#include <fstream>

namespace studio {
struct Reglages {
    float x = 0, y = 0, z = 0, cap = 0;       // où se pose le véhicule, et d'où on le regarde (cap de la caméra, en degrés)
    float champ = 24, haut = 0.62f, vise = 0.40f, marge = 0.90f, flou = 2.2f;  // hauteur de l'objectif et du point visé, en parts de celle du véhicule
    float pas = 3, attente = 900, depart = 38, cote = 0;   // images du jeu par image gardée ; ms avant de tourner ; angle de départ
    float images = 144, large = 640, haute = 360, debit = 1400, heure = 17, minute = 30;
};
inline Reglages g_r;
inline std::atomic<bool> actif{false}, g_arreter{false};
inline std::atomic<int> g_faits{0}, g_rates{0}, g_total{0};
inline std::string g_dit = "rien";
inline std::mutex g_v;
inline std::wstring g_liste;               // à faire ; vide : rien
inline std::wstring dossier;               // mods\vicecut\cache\studio

// ---------------------------------------------------------------- les images
constexpr int NP = 14;
struct Place { std::atomic<int> etat{0}; int numero = 0; ULONGLONG quand = 0; ID3D12Resource* r = nullptr; const uint8_t* o = nullptr; UINT pas = 0; int l = 0, h = 0; bool bleu = false; };
inline Place g_p[NP];
inline std::atomic<long> g_de{0};          // le rang de la première image à garder ; 0 : rien
inline std::atomic<int> g_prochaine{0}, g_voulues{0}, g_pasDe{3}, g_manquees{0};
inline std::string g_faute;
/// Sur le fil de l'affichage.
inline void prendre(ID3D12GraphicsCommandList* l, ID3D12Resource* i, ID3D12Device* c, int sl, int sh, uint32_t format, double rang) {
    const long de = g_de;
    const int k = g_prochaine;
    if (!de || k >= g_voulues || rang < double(de) + double(k) * g_pasDe) return;
    if (!affichage::lisible(format) || (format >= 23 && format <= 24)) return void(g_faute = "HDR");
    Place* p = nullptr;
    for (Place& q : g_p) if (!q.etat) { p = &q; break; }
    if (!p) return void(g_manquees++);
    const UINT pas = (UINT(sl) * 4 + 255) & ~255u;
    if (!p->r || p->l != sl || p->h != sh) {
        if (p->r) p->r->Release(), p->r = nullptr;
        void* q = nullptr;
        if (!film::memoireDe(c, D3D12_HEAP_TYPE_READBACK, UINT64(pas) * UINT64(sh), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, &p->r) || FAILED(p->r->Map(0, nullptr, &q)) || !q) return void(g_faute = "mémoire");
        p->o = static_cast<const uint8_t*>(q), p->pas = pas, p->l = sl, p->h = sh;
    }
    D3D12_RESOURCE_BARRIER b = film::passer(i, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    l->ResourceBarrier(1, &b);
    const D3D12_TEXTURE_COPY_LOCATION d{i, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION vers{p->r, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    vers.PlacedFootprint = {0, {affichage::franc(format), UINT(sl), UINT(sh), 1, pas}};
    l->CopyTextureRegion(&vers, 0, 0, 0, &d, nullptr);
    std::swap(b.Transition.StateBefore, b.Transition.StateAfter), l->ResourceBarrier(1, &b);
    p->bleu = affichage::franc(format) == DXGI_FORMAT_B8G8R8A8_UNORM, p->numero = k, p->quand = GetTickCount64(), p->etat = 1;
    g_prochaine = k + 1;
}
/// L'image K, réduite : le plus grand cadre de la bonne forme. SORTIE : l × h × 3, rouge d'abord.
inline void reduire(const Place& p, int l, int h, std::vector<uint8_t>& s) {
    s.resize(size_t(l) * size_t(h) * 3);
    const float k = std::min(float(p.l) / float(l), float(p.h) / float(h)), x0 = (float(p.l) - float(l) * k) / 2, y0 = (float(p.h) - float(h) * k) / 2;
    std::vector<uint8_t> ligne(size_t(p.pas));
    std::vector<uint32_t> t(size_t(l) * 4);
    for (int y = 0; y < h; y++) {
        std::fill(t.begin(), t.end(), 0);
        const int a = int(y0 + float(y) * k), b = std::max(a + 1, int(y0 + float(y + 1) * k));
        for (int v = a; v < b; v++) {
            memcpy(ligne.data(), p.o + size_t(v) * p.pas, size_t(p.l) * 4);
            for (int x = 0; x < l; x++)
                for (int u = int(x0 + float(x) * k), f = std::max(u + 1, int(x0 + float(x + 1) * k)); u < f; u++) {
                    const uint8_t* q = &ligne[size_t(u) * 4];
                    uint32_t* w = &t[size_t(x) * 4];
                    w[0] += q[p.bleu ? 2 : 0], w[1] += q[1], w[2] += q[p.bleu ? 0 : 2], w[3]++;
                }
        }
        for (int x = 0; x < l; x++) for (int c = 0; c < 3; c++) s[(size_t(y) * size_t(l) + size_t(x)) * 3 + size_t(c)] = uint8_t((t[size_t(x) * 4 + size_t(c)] + t[size_t(x) * 4 + 3] / 2) / std::max(1u, t[size_t(x) * 4 + 3]));
    }
}
inline void enNv12(const std::vector<uint8_t>& s, int l, int h, std::vector<uint8_t>& o) {
    o.resize(size_t(l) * size_t(h) * 3 / 2);
    auto px = [&](int x, int y) { return &s[(size_t(y) * size_t(l) + size_t(x)) * 3]; };
    for (int y = 0; y < h; y++) for (int x = 0; x < l; x++) { const uint8_t* p = px(x, y); o[size_t(y) * size_t(l) + size_t(x)] = uint8_t(16.5f + 0.18259f * p[0] + 0.61423f * p[1] + 0.06201f * p[2]); }
    uint8_t* c = &o[size_t(l) * size_t(h)];
    for (int y = 0; y < h; y += 2)
        for (int x = 0; x < l; x += 2, c += 2) {
            float r = 0, v = 0, b = 0;
            for (int k = 0; k < 4; k++) { const uint8_t* p = px(x + (k & 1), y + (k >> 1)); r += p[0], v += p[1], b += p[2]; }
            r /= 4, v /= 4, b /= 4;
            c[0] = uint8_t(128.5f - 0.10064f * r - 0.33857f * v + 0.43922f * b), c[1] = uint8_t(128.5f + 0.43922f * r - 0.39894f * v - 0.04027f * b);
        }
}
/// Fil à part : attend que la carte ait fini chaque copie, et l'écrit à sa place.
inline bool ecrire(const std::wstring& ou, bool video_, int n, int l, int h) {
    const std::wstring tmp = ou + L".tmp.mp4";
    video::Autre codeur;
    HANDLE brut = INVALID_HANDLE_VALUE;
    if (video_) {
        DeleteFileW(tmp.c_str());
        wchar_t o[700];
        swprintf_s(o, L"ecrire \"%s\" %d %d 30 h264 %u", tmp.c_str(), l, h, uint32_t(g_r.debit * 1000));
        if (!codeur.lancer(o, true)) return g_faute = "codeur", false;
    } else {
        brut = CreateFileW((dossier + L"\\photos.rgb").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
        if (brut == INVALID_HANDLE_VALUE) return g_faute = "photos.rgb", false;
    }
    std::vector<uint8_t> s, o;
    bool ok = true;
    for (int k = 0; k < n && ok; k++) {
        Place* p = nullptr;
        for (const ULONGLONG t = GetTickCount64(); !p && GetTickCount64() - t < 6000 && !g_arreter;) {
            for (Place& q : g_p) if (q.etat == 1 && q.numero == k && GetTickCount64() - q.quand > 130) p = &q;
            if (!p) Sleep(2);
        }
        if (!p) { ok = false, g_faute = "image " + std::to_string(k) + " jamais venue"; break; }
        reduire(*p, l, h, s), p->etat = 0;
        if (video_) enNv12(s, l, h, o), ok = codeur.ecrire(o.data(), o.size());
        else { DWORD e; ok = WriteFile(brut, s.data(), DWORD(s.size()), &e, nullptr) != 0; }
    }
    if (brut != INVALID_HANDLE_VALUE) CloseHandle(brut);
    if (video_) {
        std::string pourquoi;
        if (!codeur.finir(pourquoi)) ok = false, g_faute = pourquoi;
        ok = ok && MoveFileExW(tmp.c_str(), ou.c_str(), MOVEFILE_REPLACE_EXISTING);
        if (!ok) DeleteFileW(tmp.c_str());
    }
    return ok;
}

// ---------------------------------------------------------------- la scène, dans une fibre
constexpr uint64_t VMAX = 0x6EAD60F401AD0CBB, PLACES = 0x00C5E83C65A878C9;
inline int g_cam = 0;
inline float g_tour = 0;                  // l'angle du véhicule, en radians
struct Sujet { std::wstring nom; uint64_t modele = 0; uint32_t version = 0; bool exact = false; std::vector<uint32_t> pieces; Entite e{}; Vec bas{}, haut{}; };
inline void cadrer(const Sujet& s) {
    const float L = s.haut.y - s.bas.y, W = s.haut.x - s.bas.x, H = std::max(0.5f, s.haut.z - s.bas.z), rayon = std::hypot(L, W) / 2;
    const float v = std::tan(g_r.champ / 2 / 57.29578f), hz = v * 16 / 9;
    // Assez loin pour que le plus grand cercle qu'il décrit tienne dans l'image, et sa hauteur aussi.
    const float d = std::max(rayon / (hz * g_r.marge) + rayon * 0.35f, H * 0.5f / (v * 0.80f) + rayon);
    const float a = g_r.cap / 57.29578f, oeil = std::max(0.35f, H * g_r.haut + d * 0.10f), but = H * g_r.vise;
    const Vec p{g_r.x + std::sin(a) * d, g_r.y - std::cos(a) * d, g_r.z + oeil, 0}, r{std::atan2(but - oeil, d), 0, a, 0};
    if (!g_cam) {
        g_cam = vh::appel<int>(jeu::CREATE_CAMERA_WITH_PARAMS, lecture::DEFAULT_SCRIPTED_CAMERA, p, r, g_r.champ, true, 2);
        vh::appel(jeu::RENDER_SCRIPT_CAMS, true, false, 0, true, false, 0);
    }
    vh::appel(jeu::SET_CAM_COORD, g_cam, p), vh::appel(jeu::SET_CAM_ROT, g_cam, r, 2), vh::appel(jeu::SET_CAM_FOV, g_cam, g_r.champ);
    if (g_r.flou > 0) {
        struct { float n = 0, d[2]{0.5f, 256}, f = 35, g[2]{35, 50}; uint8_t oui[8]{1}; } o;
        o.n = g_r.flou;
        vh::appel(jeu::SET_CAM_DOF_PARAMS, g_cam, reinterpret_cast<uint64_t>(&o)), vh::appel(jeu::SET_CAM_FOCUS_DISTANCE, g_cam, d - W * 0.4f);
    }
}
inline void tourner(const Sujet& s) {
    vh::appel(jeu::SET_ENTITY_ROTATION, s.e, Vec{0, 0, std::remainder(g_tour, 6.2831853f), 0}, 2, true);
}
inline uint32_t g_ciel = 0x57f53c65u;       // AM_Sunny
/// Ce qui passe par là (un avion se pose sur la piste) sort de l'image, puis revient à la fin.
inline std::vector<Entite> g_ecartes, g_poses;   // cachés le temps de la séance ; ceux que l'on photographie
inline void ecarter() {
    static std::vector<Entite> t(4096);
    const int n = listes::toutes(1, t.data(), int(t.size()));
    for (int i = 0; i < n; i++) {
        const Entite e = t[size_t(i)];
        if (std::find(g_poses.begin(), g_poses.end(), e) != g_poses.end()) continue;
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
        if (std::hypot(p.x - g_r.x, p.y - g_r.y) > 150 || !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) continue;
        vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
        if (std::find(g_ecartes.begin(), g_ecartes.end(), e) == g_ecartes.end()) g_ecartes.push_back(e);
    }
}
/// Chaque image : personne d'autre, l'heure voulue, et le dessin vide qui fait compter les images.
inline void tic() {
    for (uint64_t f : {jeu::SET_PED_DENSITY, jeu::SET_SCENARIO_PED_DENSITY, jeu::SET_AMBIENT_PED_DENSITY, jeu::SET_PARKED_VEHICLE_DENSITY, jeu::SET_RANDOM_VEHICLE_DENSITY, jeu::SET_VEHICLE_DENSITY}) vh::appel(f, 0.0f);
    vh::appel(jeu::SET_CURR_WEATHER_STATE, g_ciel, g_ciel, 0.0f, false), vh::appel(jeu::SET_CLOCK_TIME, int(g_r.heure), int(g_r.minute), 0);
    if (static int k = 0; ++k % 6 == 0) ecarter();
    static trace::Dessin d;
    trace::demander(), trace::donner(d);
    vh::scriptWait(0);
}
inline bool naitre(Sujet& s, bool cache) {
    const Vec ici{g_r.x, g_r.y, g_r.z + 0.6f, 0};
    s.e = garage::creer(s.modele, s.version, ici, 0);
    if (!s.e) return false;
    g_poses.push_back(s.e);
    if (cache) vh::appel(jeu::SET_ENTITY_VISIBLE, s.e, false);
    vh::appel(jeu::SET_VEHICLE_AUTOMATICALLY_ATTACHES, s.e, false, false);
    if (vh::vehiclePlateSet) vh::vehiclePlateSet(s.e, "VICE CUT");
    garage::habiller(s.e, s.pieces, !s.exact);
    vh::appel(jeu::SET_VEHICLE_DIRT_LEVEL, s.e, 0.0f);
    alignas(16) float u[4]{}, w[4]{};
    vh::appel(jeu::GET_MODEL_DIMENSIONS, s.modele, static_cast<void*>(u), static_cast<void*>(w));
    s.bas = {u[0], u[1], u[2], 0}, s.haut = {w[0], w[1], w[2], 0};
    for (int i = 0; i < 6; i++) tic();
    vh::appel(garage::SUR_ROUES, s.e, true);
    for (int i = 0; i < 14; i++) tic();  // ses suspensions se posent
    vh::appel(jeu::FREEZE_ENTITY_POSITION, s.e, true), vh::appel(jeu::SET_ENTITY_COLLISION, s.e, false, false, false);
    if (feux::g_refaire) feux::refaire(s.e);
    return true;
}
/// PENDANT : ce que l'on fait en attendant ses textures.
inline void saisir(const Sujet& s, bool video_, std::vector<float> angles, const std::function<void()>& pendant) {
    const int n = video_ ? int(g_r.images) : int(angles.size()), l = int(g_r.large), h = int(g_r.haute);
    const int pas = video_ ? std::max(1, int(g_r.pas)) : 22;
    const float a0 = (g_r.cap + 180 + g_r.depart) / 57.29578f;
    for (Place& p : g_p) p.etat = 0;
    auto angle = [&](double r) { return video_ ? a0 + float(r / double(n * pas)) * 6.2831853f : (g_r.cap + 180 + angles[size_t(std::clamp(int(r / pas + 0.6), 0, n - 1))]) / 57.29578f; };
    g_tour = angle(-8);
    vh::appel(jeu::SET_ENTITY_VISIBLE, s.e, true), cadrer(s), tourner(s);
    const ULONGLONG t = GetTickCount64();
    if (pendant) pendant();
    while (GetTickCount64() - t < ULONGLONG(g_r.attente) && !g_arreter) tourner(s), tic();
    g_faute.clear(), g_prochaine = 0, g_voulues = n, g_pasDe = pas, g_manquees = 0;
    const long de = trace::g_rang + 8;
    std::atomic<bool> fini{false}, ok{false};
    const std::wstring ou = dossier + L"\\" + s.nom + L".mp4";
    std::thread f([&] { ok = ecrire(ou, video_, n, l, h), fini = true; });
    g_de = de;
    while (!fini && !*lecture::g_arret) g_tour = angle(double(trace::g_rang + 1 - de)), tourner(s), tic();
    if (*lecture::g_arret) g_arreter = true;
    f.join();
    g_de = 0;
    if (ok) g_faits++;
    else g_rates++, lecture::journal ? lecture::journal(L"studio : " + s.nom + L" raté, " + std::wstring(g_faute.begin(), g_faute.end())) : void();
    // Ce que le jeu en dit : vitesse de pointe (m/s), places, longueur.
    { std::ofstream i(dossier + L"\\mesures.txt", std::ios::app); i << std::string(s.nom.begin(), s.nom.end()) << " " << vh::appel<float>(VMAX, s.e) << " " << vh::appel<int>(PLACES, s.modele) << " " << s.haut.y - s.bas.y << "\n"; }
    if (ok && !video_) { std::ofstream i(dossier + L"\\photos.txt", std::ios::app); i << std::string(s.nom.begin(), s.nom.end()) << "\n"; }
}
inline void rendre() {
    if (g_cam) vh::appel(jeu::RENDER_SCRIPT_CAMS, false, false, 0, true, false, 0), vh::appel(jeu::DESTROY_CAM, g_cam, true);
    g_cam = 0;
    for (int i = 0; i < 12; i++) tic();
    for (const Entite& e : g_ecartes) if (garage::vit(e)) vh::appel(jeu::SET_ENTITY_VISIBLE, e, true);
    g_ecartes.clear(), g_poses.clear();
    trace::effacer(), affichage::g_oui = false, actif = false;
}
/// Une ligne : v|p <nom> <modèle> <version> x|f <pièces…>
inline bool lireLigne(const std::string& l, Sujet& s, bool& video_) {
    std::istringstream f(l);
    std::string g, n, m, v, c;
    if (!(f >> g >> n >> m >> v >> c)) return false;
    video_ = g == "v", s = {}, s.nom.assign(n.begin(), n.end()), s.modele = strtoull(m.c_str(), nullptr, 16), s.version = uint32_t(strtoul(v.c_str(), nullptr, 16)), s.exact = c == "x";
    for (std::string x; f >> x;) s.pieces.push_back(uint32_t(strtoul(x.c_str(), nullptr, 16)));
    return true;
}
inline void vivre() {
    while (!*lecture::g_arret) {
        std::wstring liste;
        { std::lock_guard g(g_v); liste.swap(g_liste); }
        if (liste.empty()) { vh::scriptWait(0); continue; }
        std::ifstream f(liste);
        std::vector<std::string> l;
        for (std::string x; std::getline(f, x);) if (x.size() > 4) l.push_back(x);
        uint64_t avant = 0, apres = 0, reste = 0;
        float melange = 0;
        vh::appel(jeu::GET_CURR_WEATHER_STATE, &avant, &apres, &reste), memcpy(&melange, &reste, 4);
        g_faits = g_rates = 0, g_total = int(l.size()), g_arreter = false, actif = true;
        affichage::g_rang = [] { return trace::g_rang.load(); }, affichage::accrocher(lecture::module_), affichage::repartir(), affichage::g_oui = true;
        // Le suivant naît caché pendant que l'autre tourne : le jeu a déjà ses textures quand vient son tour.
        Sujet s, suivant;
        bool video_ = false, lui = false;
        auto preparer = [&](size_t i, Sujet& q) {
            q = {};
            if (i >= l.size() || g_arreter || !lireLigne(l[i], q, video_)) return;
            if (!naitre(q, true)) { g_rates++; if (lecture::journal) lecture::journal(L"studio : " + q.nom + L" refusé par le jeu"); }
        };
        if (!l.empty()) preparer(0, s);
        for (size_t i = 0; i < l.size() && !g_arreter && !*lecture::g_arret; i++) {
            suivant = {}, lui = false;
            if (s.e) {
                saisir(s, video_, {g_r.depart}, [&] { preparer(i + 1, suivant), lui = true; });
                lecture::supprimer(s.e), std::erase(g_poses, s.e);
            }
            if (!lui) preparer(i + 1, suivant);
            s = suivant;
        }
        if (s.e) lecture::supprimer(s.e);
        rendre();
        vh::appel(jeu::SET_CURR_WEATHER_STATE, uint32_t(avant), uint32_t(apres), melange, false);
        if (lecture::journal) lecture::journal(L"studio : fini, " + std::to_wstring(g_faits) + L" faits, " + std::to_wstring(g_rates) + L" ratés");
    }
    lecture::fibres--;
}
/// studio liste <fichier> | arret | regle <clé> <valeur> … | etat
inline std::string ordre(std::istringstream& s) {
    std::string o;
    s >> o;
    if (o == "liste") { std::string f; std::getline(s >> std::ws, f); CreateDirectoryW(dossier.c_str(), nullptr); std::lock_guard g(g_v); g_liste = dossier + L"\\" + std::wstring(f.begin(), f.end()); return "à faire"; }
    if (o == "arret") return g_arreter = true, "arrêté";
    if (o == "regle") {
        struct { const char* n; float* v; } t[]{{"x", &g_r.x}, {"y", &g_r.y}, {"z", &g_r.z}, {"cap", &g_r.cap}, {"champ", &g_r.champ}, {"haut", &g_r.haut}, {"vise", &g_r.vise}, {"marge", &g_r.marge}, {"flou", &g_r.flou}, {"pas", &g_r.pas},
                                                {"attente", &g_r.attente}, {"depart", &g_r.depart}, {"images", &g_r.images}, {"large", &g_r.large}, {"haute", &g_r.haute}, {"debit", &g_r.debit}, {"heure", &g_r.heure}, {"minute", &g_r.minute}};
        std::string k;
        for (std::string u; s >> k >> u;) {
            if (k == "ciel") { g_ciel = uint32_t(strtoul(u.c_str(), nullptr, 16)); continue; }
            const float v = strtof(u.c_str(), nullptr);
            for (auto& x : t) if (k == x.n) *x.v = v;
        }
    }
    char b[300];
    snprintf(b, sizeof b, "actif %d, %d faits, %d ratés sur %d, faute « %s », image %d, manquées %d ; lieu %.2f %.2f %.2f cap %.1f", int(actif), int(g_faits), int(g_rates), int(g_total), g_faute.c_str(), int(g_prochaine), int(g_manquees),
             double(g_r.x), double(g_r.y), double(g_r.z), double(g_r.cap));
    return b;
}
}  // namespace studio
