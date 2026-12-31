// Le garage : le menu des véhicules en mode libre. La page dit quoi montrer, quoi créer et quelles pièces changer ; tout se fait ici, dans une
// fibre à part, parce que créer un véhicule attend que le jeu charge son modèle.
//
// Le véhicule est habillé avant d'être montré, puis posé devant le joueur, là où rien ne gêne.
// Tant que le menu est ouvert, le jeu garde la souris, les bâtons et les gâchettes : seules les touches du menu lui sont retirées (core.cpp).
#pragma once
#include "playback.h"

#include <atomic>
#include <cmath>
#include <deque>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

namespace garage {
constexpr uint64_t SOL = 0x9CE61954D5D63565, EAU = 0xD77EC09603574DC0, A_LUI = 0x12C6863A44A5C057, SUR_ROUES = 0x6188D2D66A786EC4, PORTES = 0xA4EE0DA55B00329B, OUVRIR = 0x457EB1302A80EF14;
constexpr size_t MAX = 40;            // au-delà, le plus vieux est rendu au jeu
inline std::atomic<bool> ouvert{false};  // le menu est à l'écran
inline std::atomic<bool> saisie{false};  // une page du menu attend un texte : les lettres du clavier sont pour elle
inline std::function<void(const std::string&)> annoncer;

inline std::mutex g_v;
inline std::deque<std::string> g_ordres;
inline std::deque<Entite> g_miens;
inline std::wstring dossier;  // mods\vicecut\cache

/// Appelée par le fil qui lit la page.
inline void ordre(const std::string& l) {
    if (l.starts_with("saisie ")) return void(saisie = l[7] == '1');
    std::lock_guard g(g_v);
    g_ordres.push_back(l);
}
inline Entite moi() { return vh::appel<Entite>(jeu::PLAYER_PED_ID); }
inline bool vit(const Entite& e) { return e && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e); }
inline uint64_t cle(const Entite& e) { return prise::Enregistreur::cle(e); }

/// Une voiture que ViceCut cache pendant une piste : ni gênante, ni à personnaliser.
inline bool cachee(const Entite& e) { return couche::phase && !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e); }

/// Le sol sous un point, ou l'eau si elle est au-dessus.
inline float sol(Vec p, float sinon) {
    alignas(16) float z[4]{}, n[4]{}, w[4]{};
    p.z += 2.5f;
    const bool terre = vh::appel<bool>(SOL, p, static_cast<void*>(z), static_cast<void*>(n));
    const bool mer = vh::appel<bool>(EAU, p, static_cast<void*>(w));
    float r = terre && std::fabs(z[0] - sinon) < 4 ? z[0] : sinon;
    if (mer && w[0] > r && w[0] - r < 6) r = w[0];
    return r;
}
/// Une place libre près du joueur : devant la caméra d'abord, puis en s'écartant. Faux s'il n'y en a pas.
inline bool placer(uint64_t modele, Vec& p, float& cap) {
    alignas(16) float u[4]{}, w[4]{};
    vh::appel(jeu::GET_MODEL_DIMENSIONS, modele, static_cast<void*>(u), static_cast<void*>(w));
    const float rayon = std::clamp(std::hypot(w[0] - u[0], w[1] - u[1]) / 2, 1.f, 25.f), large = std::clamp((w[0] - u[0]) / 2, 0.5f, 25.f);
    const Entite lui = moi(), v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, lui, false);
    const Vec j = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, lui, false), r = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_ROT, 2);
    static std::vector<Entite> t(4096);
    const int n = listes::toutes(1, t.data(), int(t.size()));
    std::vector<Vec> autres;  // z : ce qu'il prend de place
    for (int i = 0; i < n; i++) {
        const Entite e = t[size_t(i)];
        if (cachee(e)) continue;
        const Vec q = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
        if (std::hypot(q.x - j.x, q.y - j.y) > 70 || std::fabs(q.z - j.z) > 6) continue;
        vh::appel(jeu::GET_MODEL_DIMENSIONS, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), static_cast<void*>(u), static_cast<void*>(w));
        autres.push_back({q.x, q.y, std::hypot(w[0] - u[0], w[1] - u[1]) / 2 * 0.8f, 0});
    }
    for (int essai = 0; essai < 27; essai++) {
        static constexpr float COTES[]{0, 0.45f, -0.45f, 0.95f, -0.95f, 1.6f, -1.6f, 2.4f, -2.4f};
        const float a = r.z + COTES[essai % 9], loin = rayon + (v ? 4.5f : 2.2f) + float(essai / 9) * 4;
        p = {j.x - std::sin(a) * loin, j.y + std::cos(a) * loin, 0, 0};
        p.z = sol({p.x, p.y, j.z, 0}, j.z - 1.f);
        if (std::fabs(p.z - j.z) > 4) continue;
        if (std::any_of(autres.begin(), autres.end(), [&](const Vec& q) { return std::hypot(q.x - p.x, q.y - p.y) < q.z + rayon * 0.7f + large * 0.3f; })) continue;
        cap = a + 1.5708f;  // de profil : on le voit entier, la portière du conducteur vers le joueur
        return true;
    }
    return false;
}
/// Le détour qui choisit la version, comme pour une prise.
inline Entite creer(uint64_t modele, uint32_t version, const Vec& p, float cap) {
    if (!vh::spawnVehicle || epingles::serre(0)) return {};
    const bool choisir = version && version::accrocher(lecture::module_);
    for (int k = 0; k < 12 && !lecture::aLEtroit(); k++) {
        const uint32_t lot = choisir ? version::lotPour(modele, version) : 0;
        Entite e{};
        bool ok;
        {
            version::Annonce annonce(modele, p, lot);
            ok = vh::spawnVehicle(modele, p, cap, &e);
        }
        if (!ok || !e) { version::refuser(modele, lot); if (!lot) return {}; continue; }
        const uint32_t v = version::lire(e);
        version::apprendre(modele, lot, v);
        if (!version || !v || v == version || version::lotPour(modele, version) == lot) return e;
        lecture::supprimer(e);
        if (*lecture::g_arret) return {};
    }
    return {};
}
inline std::string plaque() {
    static uint32_t s = uint32_t(GetTickCount64()) | 1;
    auto n = [&](int m) { s = s * 1664525u + 1013904223u; return int((s >> 16) % uint32_t(m)); };
    char t[12];
    snprintf(t, sizeof t, "%c%c%d  %d%d%c", 'A' + n(26), 'A' + n(26), n(10), n(10), n(10), 'A' + n(26));
    return t;
}
/// FUSION : ce qui manque est mis, ce qui est en trop reste (un modèle préparé dont la liste est incomplète).
inline void habiller(const Entite& e, const std::vector<uint32_t>& pieces, bool fusion) {
    if (pieces.empty()) return;
    lecture::Demande d;
    d.session = lecture::session, d.genre = prise::Voiture, d.pieces = pieces;
    if (fusion) {
        for (uint32_t x : pieces) if (!suspectes::est(x)) vh::addVehiclePart(e, x);
        vh::scriptWait(0);
        for (uint32_t x : pieces) if (!suspectes::est(x)) vh::addVehiclePart(e, x);  // celles qui attendaient leur support
        return;
    }
    lecture::habiller(e, d);
}
/// Le traceur antivol (l'icône rouge au-dessus de la carte, qui prévient la police) est une pièce comme une autre, que le jeu met de lui-même aux voitures
/// de valeur : intégré, avancé ou militaire, deux de chaque.
constexpr uint32_t TRACEURS[]{0x24532939, 0x3A402C7E, 0x2650B00F, 0xBCD8A25F, 0x6CFDDD3E, 0xAC17B5F3};
inline bool traceur(uint32_t id) { return std::find(std::begin(TRACEURS), std::end(TRACEURS), id) != std::end(TRACEURS); }
inline int sansTraceur(const Entite& e) {
    if (!vh::getVehicleParts || !vh::removeVehiclePart) return 0;
    uint32_t t[256];
    int otes = 0;
    const int n = std::clamp(vh::getVehicleParts(e, t, 256), 0, 256);
    for (int i = 0; i < n; i++) if (traceur(t[i]) && vh::removeVehiclePart(e, t[i])) otes++;
    return otes;
}
inline void adopter(const Entite& e) {
    if (std::find(g_miens.begin(), g_miens.end(), e) != g_miens.end()) return;
    g_miens.push_back(e);
    while (g_miens.size() > MAX) {
        Entite x = g_miens.front();
        g_miens.pop_front();
        if (vit(x)) vh::appel(jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED, &x);
    }
}
/// Celui que l'on personnalise : sous le joueur, sinon le plus proche à dix mètres.
inline Entite cible() {
    if (const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi(), false)) return v;
    static std::vector<Entite> t(4096);
    const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi(), false);
    Entite r{};
    float pres = 10 * 10;
    const int n = listes::toutes(1, t.data(), int(t.size()));
    for (int i = 0; i < n; i++) {
        const Entite e = t[size_t(i)];
        if (cachee(e)) continue;
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
        const float d = (p.x - ici.x) * (p.x - ici.x) + (p.y - ici.y) * (p.y - ici.y) + (p.z - ici.z) * (p.z - ici.z);
        if (d < pres && vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) r = e, pres = d;
    }
    return r;
}
inline Entite g_cible{};
/// La plaque, sans espace pour voyager dans un ordre : « AB1__23C ».
inline std::string plaqueDe(const Entite& e) {
    char t[32]{};
    if (!vh::vehiclePlateGet || !vh::vehiclePlateGet(e, t, sizeof t)) return "";
    std::string r = t;
    for (char& c : r) if (c == ' ') c = '_'; else if (uint8_t(c) < 0x21) c = '-';
    return r;
}
inline std::string texteDe(std::string t) {
    for (char& c : t) if (c == '_') c = ' ';
    return t.substr(0, 8);
}
/// NUMERO : celui de la demande, rendu tel quel ; le menu écarte ainsi une réponse partie avant son dernier changement.
inline void direCible(const std::string& numero = "") {
    if (!vit(g_cible)) return annoncer("garage cible 0");
    uint32_t t[256];
    const int n = std::clamp(vh::getVehicleParts(g_cible, t, 256), 0, 256);
    char b[96];
    const bool dedans = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi(), false) == g_cible;
    snprintf(b, sizeof b, "garage cible 1 %016llx %08x %d %d", (unsigned long long)vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, g_cible), version::lire(g_cible),
             int(std::find(g_miens.begin(), g_miens.end(), g_cible) != g_miens.end()), int(dedans));
    std::string r = b;
    for (int i = 0; i < n; i++) snprintf(b, sizeof b, " %08x", t[i]), r += b;
    if (const std::string p = plaqueDe(g_cible); !p.empty()) r += " p=" + p;
    if (!numero.empty()) r += " n=" + numero;
    annoncer(r);
}
/// creer <modèle> <version> <x|f> <pièces…> [p=<plaque>] : x exactement celles-là, f celles-là en plus des siennes
inline void naitre(std::istringstream& s) {
    std::string m, v, comment;
    s >> m >> v >> comment;
    const uint64_t modele = strtoull(m.c_str(), nullptr, 16);
    const uint32_t version = uint32_t(strtoul(v.c_str(), nullptr, 16));
    std::vector<uint32_t> pieces;
    std::string sienne;  // p=<plaque> : celle d'un véhicule enregistré
    for (std::string x; s >> x;) if (x.starts_with("p=")) sienne = texteDe(x.substr(2)); else pieces.push_back(uint32_t(strtoul(x.c_str(), nullptr, 16)));
    Vec p{};
    float cap = 0;
    if (!placer(modele, p, cap)) return annoncer("garage cree place");
    if (lecture::aLEtroit()) return annoncer("garage cree plein");
    lecture::g_naitModele = modele;
    const Entite e = creer(modele, version, {p.x, p.y, p.z + 0.6f, 0}, cap);
    lecture::g_naitModele = 0;
    if (e) lecture::g_duMenu.insert(cle(e));
    if (!e) return annoncer("garage cree 0");
    vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
    if (vh::vehiclePlateSet) vh::vehiclePlateSet(e, sienne.empty() ? plaque().c_str() : sienne.c_str());
    std::erase_if(pieces, traceur);
    habiller(e, pieces, comment != "x");
    sansTraceur(e);
    vh::appel(jeu::FREEZE_ENTITY_POSITION, e, false);
    vh::appel(SUR_ROUES, e, true);
    vh::appel(A_LUI, e, true);
    vh::appel(jeu::SET_VEHICLE_IS_CONSIDERED_BY_PLAYER, e, true);
    vh::appel(jeu::SET_ENTITY_VISIBLE, e, true);
    if (feux::g_refaire) feux::refaire(e);
    adopter(e), g_cible = e;
    annoncer("garage cree 1");
    vh::scriptWait(0);
    if (vit(e)) sansTraceur(e);  // s'il est venu avec les dernières pièces
    direCible();
}
inline void executer(const std::string& l) {
    std::istringstream s(l);
    std::string o;
    s >> o;
    if (o == "creer") return naitre(s);
    if (o == "vider") {
        for (const Entite& e : g_miens) if (vit(e)) lecture::supprimer(e);
        return g_miens.clear();
    }
    if (o == "cible") return g_cible = cible(), direCible();
    if (!vit(g_cible)) return annoncer("garage cible 0");
    if (o == "pieces") {  // pieces [+id|-id …] : tout de suite, sans relire ; celles dont le jeu ne veut pas ici sont dites, le menu passe à la suivante
        std::string non;
        for (std::string x; s >> x;) {
            const uint32_t id = uint32_t(strtoul(x.c_str() + 1, nullptr, 16));
            if (x[0] == '-') { if (!suspectes::est(id)) vh::removeVehiclePart(g_cible, id); continue; }
            if (suspectes::est(id) || (voixmoteur::g_crochet <= 0 && voixmoteur::est(id)) || !vh::addVehiclePart(g_cible, id)) non += " " + x.substr(1);
        }
        if (feux::g_refaire) feux::refaire(g_cible);
        if (!non.empty()) annoncer("garage refus" + non);
    } else if (o == "plaque") {  // plaque <texte, _ pour une espace>
        std::string x;
        s >> x;
        if (const std::string t = texteDe(x); !listes::replaquer(g_cible, t.c_str()) && vh::vehiclePlateSet) vh::vehiclePlateSet(g_cible, t.c_str());
    } else if (o == "tenue") {  // tenue <pièces> : exactement celles-là
        std::vector<uint32_t> p;
        for (std::string x; s >> x;) p.push_back(uint32_t(strtoul(x.c_str(), nullptr, 16)));
        std::erase_if(p, traceur);
        habiller(g_cible, p, false);
    } else if (o == "lire") {
        std::string n;
        s >> n;
        vh::scriptWait(0);
        direCible(n);
    } else if (o == "reparer") {
        vh::appel(jeu::SET_VEHICLE_FIXED, g_cible), vh::appel(jeu::REMOVE_DECALS_FROM_VEHICLE, g_cible), vh::appel(jeu::SET_VEHICLE_DIRT_LEVEL, g_cible, 0.0f);
    } else if (o == "salir") {
        float x = 0;
        s >> x;
        vh::appel(jeu::SET_VEHICLE_DIRT_LEVEL, g_cible, x);
    } else if (o == "moteur") {
        int x = 1;
        s >> x;
        vh::appel(jeu::SET_VEHICLE_ENGINE_ON, g_cible, x != 0, true, false);
    } else if (o == "droit") {
        vh::appel(SUR_ROUES, g_cible, true);
    } else if (o == "monter") {
        vh::appel(jeu::SET_PED_INTO_VEHICLE, moi(), g_cible, -1);
    } else if (o == "supprimer") {
        const Entite e = g_cible;
        std::erase(g_miens, e);
        g_cible = {};
        lecture::supprimer(e);
        annoncer("garage cible 0");
    }
}
/// Recharger le mod ne fait pas oublier les véhicules créés : leurs poignées restent bonnes tant que le jeu n'est pas relancé.
inline void noter() {
    std::ofstream f(dossier + L"\\garage.txt");
    f << GetCurrentProcessId() << "\n" << std::hex;
    for (const Entite& e : g_miens) if (vit(e)) f << e.a << " " << e.b << " " << vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e) << "\n";
}
inline void retrouver() {
    std::ifstream f(dossier + L"\\garage.txt");
    DWORD jeu_ = 0;
    if (!(f >> jeu_) || jeu_ != GetCurrentProcessId()) return;
    Entite e;
    for (uint64_t m; f >> std::hex >> e.a >> e.b >> m;) if (vit(e) && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e) == m) g_miens.push_back(e), lecture::g_duMenu.insert(cle(e)), sansTraceur(e);
}
/// La fibre, confiée à ViceHook.
inline void vivre() {
    retrouver();
    while (!*lecture::g_arret) {
        std::string l;
        {
            std::lock_guard g(g_v);
            if (!g_ordres.empty()) l = std::move(g_ordres.front()), g_ordres.pop_front();
        }
        if (!l.empty()) executer(l);
        else vh::scriptWait(0);
    }
    noter();
    lecture::fibres--;
}
}  // namespace garage
