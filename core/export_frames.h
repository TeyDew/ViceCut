// L'export : le film image par image, de la carte graphique jusqu'au programme qui écrit la vidéo (video\video.cpp).
//
// Le jeu n'affiche que ce qu'il a le temps de calculer. Ici, c'est l'inverse : il avance d'une image du film (export_clock.h), puis son temps s'arrête
// et la même image se recalcule plusieurs fois. Les ombres, les reflets et les bords finissent de se poser, puis l'image part vers la vidéo.
// Quand la vidéo est plus grande que l'image du jeu, la caméra se décale chaque fois d'une fraction de pixel (moins d'un centième de degré) : chaque
// image montre des détails qui tombaient entre les pixels de l'autre, et l'on en compose une plus grande. Rien n'est inventé.
//
// Avec le flou de mouvement, le temps ne s'arrête plus : l'obturateur reste ouvert un moment, et l'image du film est la moyenne de tous les instants que
// le jeu a calculés pendant ce moment. Rien n'est étalé après coup : une roue floue est une roue vue vingt fois en train de tourner.
//
// Trois fils : celui du jeu décide ce que montrera chaque image (avancer), celui de l'affichage les ramasse (ramasser), le nôtre les donne à la vidéo.
#pragma once
#include "display.h"
#include "axes.h"
#include "export_clock.h"
#include "focus.h"
#include "fps_counter.h"
#include "native_dlss.h"
#include "dlss5.h"

#include <d3d12.h>

#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace film {
#include "shaders/export_accumulate.h"
#include "shaders/export_resolve.h"

struct Reglages {
    int l = 0, h = 0;                          // l'image de la vidéo
    double ips = 60;
    int pose = 2, cote = 1, repos = 4, gardees = 2;  // images du jeu pour que tout se pose ; décalages par côté ; images par décalage, et combien on en garde
    float net = 0;
    // Le flou : combien d'instants d'une image à la suivante (0 : pas de flou), combien l'obturateur en garde (plus d'une image, s'il reste ouvert plus
    // longtemps), et quelle part du temps il est ouvert quand c'est moins d'une image.
    int sous = 0, expo = 1;
    float ouvert = 1;
    int couchee = 0;                           // la vidéo tournée d'un quart de tour ; ici rien ne change, c'est le codeur qui la tourne
    int ouvertes() const { return sous ? (expo + sous - 1) / sous : 1; }  // combien d'images du film se construisent en même temps
};
constexpr int OUVERTES = 8;
inline Reglages g_r;
inline std::atomic<bool> g_ouvert{false};
inline std::atomic<bool> g_tourne{false};      // un passage est en cours : le lecteur obéit à `avancer`
// ---------------------------------------------------------------- le fil du jeu
/// Les instants de la prise à montrer, image après image. Les CHAUFFE premiers mettent la scène en route et ne vont pas dans la vidéo.
/// VISEUR : la force du quadrillage photo à chaque image gardée ; vide : nulle part.
/// VOILE : le fondu d'une caméra, de 0 à 1 vers le noir, de 0 à -1 vers le blanc.
struct Passage { std::vector<double> t; std::vector<float> viseur, voile; int chauffe = 0; long premiere = 0; };
/// Ce que montre une image du jeu.
/// AGE : combien d'instants avant la fin de son image ; PLAN : change quand la vue saute, une image ne mélange pas deux plans.
struct Tic { long rang = -1, image = -1, plan = 0; int age = 0; bool garde = false, dernier = false; float loin = 0, viseur = 0, voile = 0; float m[9]{}; };
constexpr int NT = 256;
inline std::mutex g_verrou;                    // tics et passage
inline Tic g_tics[NT];
inline std::unique_ptr<Passage> g_passage;
inline size_t g_i;                             // où en est le passage
inline int g_s, g_coupe;                       // l'image du jeu dans celle du film ; combien en plus après un changement de plan
inline int g_patience;
inline std::atomic<long> g_decidees{0}, g_ecrites{0}, g_ramassees{0};
inline std::atomic<long> g_attentes{0}, g_trous{0}, g_videes{0};
inline Tic g_tic;                              // celui de l'image en cours
inline std::atomic<bool> g_vif{false};         // l'œil du jeu doit se faire tout de suite à une autre lumière
inline long g_script;                          // passages du script depuis que cette image du film est là
inline size_t g_iVu;                           // l'image du film que montre celle en cours
inline float g_dette;                          // le temps que les attentes ont laissé passer en trop ; les images suivantes le rendent
inline double g_depuis = -1, g_ici;            // après un changement de plan au milieu d'une image : d'où elle repart ; et l'instant montré
inline long g_plan;
constexpr int PLACES = 8;
constexpr ULONGLONG SANS_SUITE = 3000;  // ms
// Ce qui se charge encore. Au début d'un clip et à chaque changement de plan, le film attend que le jeu n'ait plus rien à lire sur le disque pour ce qu'il
// montre (textures, détails, bâtiments) : lui-même en dit le nombre, zéro quand tout est là. S'il ne descend plus, ou au bout de huit secondes, on y va.
inline std::atomic<int> g_fichiers{-1};        // au dernier passage du script ; -1 : on ne sait pas
inline std::atomic<long> g_passages{0};        // du script, qui l'a compté
inline std::atomic<bool> g_charge{false};      // le film attend que la scène soit là, pour la page
inline std::atomic<long> g_msFichiers{0}, g_calages{0};
inline long g_vague;                           // change à chaque plan
struct Chargement { long cle = -1, vus = 0; bool fini = false; int mini = 1 << 30, vides = 0; ULONGLONG de = 0, mieux = 0; };
inline Chargement g_chargement;
/// QUAND : lequel des moments d'attente de ce plan. Vrai : rien n'est plus attendu.
inline bool charge(int quand) {
    Chargement& c = g_chargement;
    const int n = g_fichiers;
    const long cle = g_vague * 4 + quand, vus = g_passages;
    const ULONGLONG t = GetTickCount64();
    if (n < 0) return true;
    if (c.cle != cle) c = {cle, vus, false, 1 << 30, 0, t, t};
    if (c.fini) return true;
    if (vus != c.vus) {
        c.vus = vus, c.vides = n ? 0 : c.vides + 1;
        if (n < c.mini) c.mini = n, c.mieux = t;
        if (c.vides >= 3 || t - c.mieux > 1500 || t - c.de > 8000) return c.fini = true, g_msFichiers += long(t - c.de), g_calages++, true;
    }
    return t - c.de > 9000;
}
constexpr int COUPE = 42, ECLAT = 18;          // images du jeu en plus après un changement de plan : le pas s'allonge jusqu'à celle qui est pour l'œil, puis revient

inline float pasDe(size_t i) {
    const auto& t = g_passage->t;
    if (!i || i >= t.size()) return cadence::ARRET;
    const double d = t[i] - t[i - 1];
    if (d <= 0 && int(i) <= g_passage->chauffe) return 1.0f / 60;  // rien avant dans la prise : le jeu vit un peu sur la première image, vêtements et cheveux retombent
    return float(std::clamp(d, double(cadence::ARRET), 0.5));
}
/// Une image de plus, arrêtée elle aussi, que l'on ne photographie pas : le rang d'une image affichée est une estimation, parfois d'un cran trop tôt. La
/// dernière prise de vue montrait alors déjà l'instant suivant, et l'image du film mélangeait les deux (à 117 km/h en ville).
constexpr int GARDE = 1;
/// En combien d'images du jeu faire ce pas : au-delà d'un trentième de seconde, la physique du jeu se fait en plusieurs fois.
/// Dans le film, quatre au moins : d'un seul bond, le corps tirait sur ses cheveux et sa robe.
inline int morceaux(size_t i) {
    // La mise en route avance au plus d'un soixantième de seconde à la fois : à trente par seconde, la hanche passait à travers la robe et y restait.
    if (int(i) < g_passage->chauffe) return std::max(1, int(std::ceil(pasDe(i) * 60 - 0.01)));
    return std::max(4, int(std::ceil(pasDe(i) * 30 - 0.01)));
}
inline int images(size_t i) {
    const int m = morceaux(i);
    return int(i) < g_passage->chauffe ? m : m - 1 + g_r.pose + g_coupe + g_r.cote * g_r.cote * g_r.repos + GARDE;
}
/// Sans flou, et si les cheveux se laissent tenir : le corps fait tout son chemin dès les premières images du jeu, comme en jeu, puis le temps s'arrête jusqu'à
/// l'image du film suivante. Partagé en douze petits pas, leur calcul les durcissait et les secouait deux fois trop.
inline bool g_plein, g_marches;                // choisis au début de chaque image du film
inline bool plein() { return g_plein; }
inline void choisir() {
    const bool tenus = cadence::g_tenable && !cadence::g_secours;
    g_plein = !g_r.sous && tenus, g_marches = g_r.sous && tenus;
}
inline int chemin(size_t i) {
    const int m = morceaux(i);
    return !plein() || int(i) < g_passage->chauffe ? m : std::clamp(int(std::ceil(pasDe(i) * 60 - 0.2)), 1, m);
}
/// Le pas d'une image de la mise en route.
inline float marche(size_t i) { return std::max(cadence::ARRET, pasDe(i) / float(morceaux(i))); }
/// Le décalage numéro D, en pixels ; `decaler` en fait des angles.
inline void decalage(int d) {
    if (g_r.cote > 1) g_tic.m[0] = (float(d % g_r.cote) + 0.5f) / float(g_r.cote) - 0.5f, g_tic.m[1] = (float(d / g_r.cote) + 0.5f) / float(g_r.cote) - 0.5f, g_tic.loin = 1;
}
/// Avec le flou, un ordre qui ne se répète pas : revenir au même décalage tous les quatre instants dessinait des anneaux autour de ce qui brille.
inline void decalageSuivant(long n) {
    if (g_r.cote <= 1) return;
    const auto suite = [](long i, int b) { float f = 1, r = 0; for (; i; i /= b) f /= float(b), r += f * float(i % b); return r - 0.5f; };
    g_tic.m[0] = suite(n % 4096 + 1, 2), g_tic.m[1] = suite(n % 4096 + 1, 3), g_tic.loin = 1;
}
/// Avec le flou. Une image du film : le temps où l'obturateur est fermé (SAUTS images du jeu), ou la vue qui se pose après un changement de plan (g_coupe),
/// puis ses instants, tous gardés.
struct Suite { double de, a; int sauts, n; };
constexpr double FERME = 1.0 / 100;            // les cheveux ont leur propre horloge : l'obturateur fermé se passe en pas égaux, pas plus longs que ça
constexpr float RAMPE = 1.25f;                 // le pas du jeu : au plus tant de fois plus long, ou plus court, que celui d'avant
/// L'obturateur fermé, sans image à garder, on va plus vite, mais peu à peu : les N premiers de ces M pas, en longueurs d'instant. Pas plus vite que
/// RAMPE : le temps du jeu ne suivait pas, et avec un petit angle la fumée et les cheveux vivaient au ralenti.
inline double monte(int n, int m) {
    double r = 0;
    for (int j = 0; j < n; j++) r += std::pow(double(RAMPE), std::min(j + 1, m - j));
    return r;
}
inline int sautsPour(double instants) {
    int m = 1;
    while (m < 90 && monte(m, m) < instants) m++;
    return m;
}
/// FERME : combien de temps il reste fermé, et OUVERT le temps d'un instant, en secondes. Jamais plus fin que les instants : un clip accéléré y passerait sa vie.
inline int sautsVite(double ferme, double ouvert) { return std::clamp(int(std::ceil(ferme / std::max(FERME, ouvert) - 0.01)), ferme > 2 * ouvert ? 2 : 1, 90); }
inline Suite suiteDe(size_t i) {
    const auto& t = g_passage->t;
    Suite s{g_depuis >= 0 ? g_depuis : i ? t[i - 1] : t[0], t[i], 0, 0};
    if (int(i) < g_passage->chauffe) return s.sauts = s.n = morceaux(i), s;
    if (!g_coupe && g_r.ouvert < 0.999f) s.sauts = g_marches ? sautsVite((s.a - s.de) * (1 - g_r.ouvert), (s.a - s.de) * g_r.ouvert / g_r.sous) : sautsPour(double(1 - g_r.ouvert) / g_r.ouvert * g_r.sous);
    return s.n = s.sauts + g_coupe + g_r.sous, s;
}
inline double instantDe(size_t i, const Suite& s, int k) {
    const double d = s.a - s.de;
    if (int(i) < g_passage->chauffe) return s.de + d * (k + 1) / s.n;
    const double ferme = std::max(s.de, s.a - (i ? s.a - g_passage->t[i - 1] : d) * g_r.ouvert);  // quand l'obturateur s'ouvre
    if (k < s.sauts) return s.de + (ferme - s.de) * (g_marches ? double(k + 1) / s.sauts : monte(k + 1, s.sauts) / monte(s.sauts, s.sauts));
    if (k < s.sauts + g_coupe) return s.de;
    return s.a - (s.a - ferme) * (s.n - 1 - k) / g_r.sous;
}
inline float pasVers(double de, double a) { return float(std::clamp(a - de, double(cadence::ARRET), 0.5)); }
inline void commencer() {  // le premier de la vidéo après une mise en route : ce qui précède est d'un autre plan
    g_coupe = 0, g_depuis = -1;
    const Passage& p = *g_passage;
    if (int(g_i) == p.chauffe && p.chauffe != 1) g_plan++, g_vague++, g_dette = 0, g_coupe = COUPE, g_depuis = p.t[g_i ? g_i - 1 : 0];
}
// Le tissu et les cheveux des personnages vivent du temps du jeu, et gardent leur élan d'une image à l'autre. Presque arrêter ce temps puis le relancer
// d'un coup les faisait éclater : cheveux dressés, peau à travers la robe, motifs qui scintillent (vu et refait ; le tremblement d'une chemise passe
// de 3 pixels à 0,4). Le temps ne s'arrête donc plus : une image du film se partage en pas égaux, même pendant que la scène se tient immobile, et d'un
// pas à un autre on passe peu à peu, comme le jeu le fait lui-même au ralenti.
inline float g_pasDit = 1.0f / 60;             // le dernier pas donné
inline void dire(float pas) { cadence::mener(g_pasDit = pas); }
inline void versLe(float pas) { if (plein() || g_marches) return dire(pas); dire(std::clamp(pas, g_pasDit / RAMPE, g_pasDit * RAMPE)); }
/// Le pas de chaque image du jeu, là où l'on en est.
inline float finesse() {
    if (plein()) return int(g_i) < g_passage->chauffe ? 1.0f / 60 : cadence::ARRET;
    const auto& t = g_passage->t;
    const size_t i = std::min(std::max(g_i, size_t(std::max(1, g_passage->chauffe + (g_r.sous ? 0 : 1)))), t.size() - 1);  // sans flou, la première image vient de la mise en route
    const double d = i ? t[i] - t[i - 1] : 0;
    return float(std::clamp((d > 0 ? d : 1 / g_r.ips) * (g_r.sous ? std::min(1.f, g_r.ouvert) / g_r.sous : 1.0 / (images(i) - g_coupe)), double(cadence::ARRET), 1.0 / 30));
}
/// Un pas du film, de PAS en temps ordinaire. Pendant une attente la fumée avance et le film non : les pas suivants sont plus courts d'autant.
inline float cible(float pas) { return plein() ? pas : pas * std::clamp(1 - g_dette / (pas * float(g_r.sous ? g_r.sous : images(g_i) - g_coupe)), 0.25f, 1.25f); }
inline void devoir(float x) { if (!plein()) g_dette = std::clamp(g_dette + x, -0.05f, 0.05f); }
/// D'une image du jeu à la suivante, dans une image du film.
inline void suivre() {
    if (!plein()) return void((versLe(cible(finesse())), devoir(g_pasDit - finesse())));
    dire(g_s < chemin(g_i) ? std::max(cadence::ARRET, pasDe(g_i) / float(chemin(g_i))) : cadence::ARRET);
}
inline void marcher(float pas) { versLe(cible(pas)), devoir(g_pasDit - pas); }
/// Attendre un instant, sans changer d'allure, ou plus longtemps : le temps s'arrête alors presque, mais peu à peu.
inline void souffler() { versLe(cible(finesse())), devoir(g_pasDit); }
inline void patienter() { versLe(cadence::ARRET), devoir(g_pasDit); }
/// Avec le flou, une image du film en fait des dizaines du jeu : calculés à chacune, les cheveux se durcissent et frisent. Ils sont rangés dans le repère de la
/// personne, pas dans celui de sa tête : tenus pendant que la tête bouge, ils se pliaient à la racine. Les gestes avancent donc avec eux, par marches d'au
/// moins ASSEZ, et la place de la personne, la caméra et le décor à chaque instant. L'obturateur ouvert se partage en marches égales ; fermé, il y en a tant
/// qu'il reste de quoi finir la dernière.
constexpr double MARCHE = 1.0 / 240, ASSEZ = MARCHE * 0.9;
inline double g_geste, g_calcul, g_vecu;  // l'instant des gestes ; celui du dernier calcul ; ce que les cheveux vivent à cette image
inline void gesticuler(const Suite& s, int k) {
    const double x = g_ici, de = x - g_calcul, d = s.a - (g_i ? g_passage->t[g_i - 1] : s.a - 1 / g_r.ips), ouvert = d * std::min(1.0f, g_r.ouvert);
    const int j = k - s.sauts - g_coupe, n = std::clamp(std::min(int(ouvert / MARCHE + 0.2), int(g_r.sous / std::max(1.0, std::ceil(ASSEZ * g_r.sous / std::max(ouvert, 1e-9))))), 1, g_r.sous);
    const bool chauffe = int(g_i) < g_passage->chauffe, saut = de < -1e-6 || de > 0.5;
    const double assez = std::min(ASSEZ, d * 0.9);  // au ralenti, une marche par image du film quand même
    if (!chauffe && !(d <= 0 ? !j : saut || (de >= assez && (j < 0 ? instantDe(g_i, s, s.sauts + g_coupe) - x >= assez : !j || j * n / g_r.sous != (j - 1) * n / g_r.sous)))) return;
    g_vecu = saut ? 1.0 / 60 : std::max(de, 0.0), g_calcul = x;
    g_geste = x + (chauffe || d <= 0 ? 0 : (ouvert / n - ouvert / g_r.sous) / 2);  // au milieu de sa marche
}
inline bool avancerFlou(float& t, long tics) {
    const Passage& p = *g_passage;
    const Suite s = suiteDe(g_i);
    const int k = std::min(g_s, s.n - 1), c = g_coupe && int(g_i) >= p.chauffe ? k - s.sauts : 1000;
    g_iVu = g_i, g_ici = instantDe(g_i, s, k), t = float(g_ici);
    if (g_marches) gesticuler(s, k);
    if (int(g_i) >= p.chauffe) {
        g_tic.image = p.premiere + long(g_i) - p.chauffe, g_tic.plan = g_plan, g_tic.age = s.n - 1 - k;
        if (const size_t v = g_i - size_t(p.chauffe); v < p.viseur.size()) g_tic.viseur = p.viseur[v];
        if (const size_t v = g_i - size_t(p.chauffe); v < p.voile.size()) g_tic.voile = p.voile[v];
        const int instant = k - s.sauts - g_coupe;
        g_tic.garde = g_s < s.n && instant >= 0, g_tic.dernier = g_s == s.n - 1;
        decalageSuivant(g_tic.image * g_r.sous + std::max(0, instant));
    }
    // Comme sans flou : après un changement de plan on attend le script et les fichiers, la nouvelle vue déjà là, puis l'œil du jeu s'habitue.
    if (c == 0) g_script = tics;
    g_vif = c <= ECLAT + 1 || int(g_i) < p.chauffe - 12;
    if (c == 2 && !charge(1)) return g_charge = true, versLe(finesse()), g_attentes++, true;
    if (c == 2 && tics < g_script + 3 && g_patience++ < 60) return versLe(finesse()), true;
    // Le dernier avant les instants : le pas doit être redescendu au leur.
    if (c == g_coupe - 1 && (tics < g_script + 4 || g_pasDit > finesse() * RAMPE || g_pasDit < finesse() / RAMPE) && g_patience++ < 200) return versLe(finesse()), true;
    g_patience = 0;
    if (g_s + 1 < s.n) {
        g_s++;
        const double a = instantDe(g_i, s, g_s);
        if (int(g_i) < p.chauffe) dire(s.a <= s.de ? 1.0f / 60 : pasVers(g_ici, a));  // rien avant dans la prise : le jeu vit un peu sur sa première image
        else if (c >= 2 && c + 1 <= ECLAT) versLe(1.0f / 60);
        else if (a > g_ici) marcher(pasVers(g_ici, a));
        else versLe(finesse());
        return true;
    }
    if (g_i + 1 < p.t.size() && int(g_i) + 1 >= p.chauffe && p.premiere + long(g_i) + 1 - p.chauffe - g_ecrites >= PLACES - 1) return g_s = s.n, patienter(), g_attentes++, true;
    if (int(g_i) >= p.chauffe) g_decidees = p.premiere + long(g_i) - p.chauffe + 1;
    g_i++, g_s = 0;
    if (g_i >= p.t.size()) return g_i = p.t.size() - 1, versLe(finesse()), g_i = p.t.size(), true;
    commencer();
    const Suite q = suiteDe(g_i);
    const double a = instantDe(g_i, q, 0);
    if (int(g_i) < p.chauffe && q.a <= q.de) dire(1.0f / 60);
    else if (a > g_ici) marcher(pasVers(g_ici, a));
    else versLe(finesse());
    return true;
}
/// Le DLSS vient d'être coupé : le jeu refait ses images à la bonne taille, et il leur faut un moment pour redevenir nettes.
inline int g_natif;
inline bool g_route;  // un export se met en route : ces images-là ne sont pas gardées
inline long g_raisons[8];  // scène, saut, traces, effets, cuisson, absents, habillage, à l'image
inline std::string g_erreur;
inline std::atomic<bool> g_rate{false};
inline void rater(const char* quoi) { if (!g_rate.exchange(true)) g_erreur = quoi; }
inline int g_modele;  // images passées à attendre le DLSS 5
inline bool netPret() {
    // Demandé, il doit tourner sur toutes les images : s'il s'arrête en route, le film l'attend.
    if (!neuronal::pret()) return ++g_modele == 1800 && (rater("le DLSS 5 ne se met pas en route. Vérifie dans les réglages de Tequila qu’il est installé"), true), false;
    g_modele = 0;
    if (!natif::g_mis || g_natif >= 60 || g_natif < -600) return true;
    if (!natif::pose()) return g_natif = std::min(g_natif, 0) - 1, g_natif < -600;
    return g_natif = std::max(g_natif, 0) + 1, false;
}
// Une autre caméra du jeu peut prendre l'image. On ne l'apprend qu'à l'image suivante, avant que la carte graphique ait rendu la mauvaise : elle n'est pas gardée,
// le film attend sur le même instant, l'œil du jeu et les bords se reposent comme après un changement de plan, puis l'instant est refait. Rien de ce qui était
// déjà pris n'est perdu, et le temps ne revient jamais en arrière : la fumée repartirait de zéro.
constexpr int REPRISE = COUPE, TROP_REPRIS = 50;
constexpr ULONGLONG ABANDON = 5000;
constexpr const char* PRISE = "une autre caméra du jeu a pris l’image. Ferme le clip, rouvre-le, puis relance l’export";
struct Avant { size_t i = 0; int s = 0, coupe = 0; long decidees = 0; double depuis = -1; float dette = 0; };
inline Avant g_avant;                          // où l'on en était avant l'image du jeu précédente
inline long g_rangDonne = -1, g_rangPris = -1; // la dernière décidée, et la dernière prise par l'affichage
inline int g_repose;                           // images du jeu qu'il reste à attendre une fois la caméra revenue
inline ULONGLONG g_perdueDe;
inline long g_perdueVues;
inline float g_detteAvant;
inline std::atomic<long> g_reprises{0}, g_tropTot{0};
inline ULONGLONG (*g_montre)() = [] { return ULONGLONG(GetTickCount64()); };
inline void perdre() {
    if (g_perdueDe) return;
    g_perdueDe = std::max<ULONGLONG>(1, g_montre()), g_perdueVues = 0, g_detteAvant = g_dette, g_vague++;
    if (++g_reprises > TROP_REPRIS) rater(PRISE);
    Tic& x = g_tics[size_t(std::max(0L, g_rangDonne)) % NT];
    if (g_rangDonne < 0 || x.rang != g_rangDonne || !x.garde) return;
    if (g_rangPris >= x.rang) return rater(PRISE);
    x.garde = x.dernier = false;
    g_i = g_avant.i, g_s = g_avant.s, g_coupe = std::max(g_coupe, g_avant.coupe), g_decidees = g_avant.decidees, g_depuis = g_avant.depuis, g_detteAvant = g_avant.dette;
}
/// La caméra vient de revenir. Vrai tant qu'il faut encore attendre.
inline bool reposer() {
    const int c = REPRISE - g_repose;
    g_vif = c <= ECLAT + 1;
    // Déjà décalée comme l'image à refaire : les bords se posent à leur place.
    if (!g_r.sous && int(g_i) >= g_passage->chauffe)
        if (const int x = std::min(g_s, images(g_i) - 1) - (morceaux(g_i) - 1 + g_r.pose + g_coupe); x >= 0) decalage(std::min(x / std::max(1, g_r.repos), g_r.cote * g_r.cote - 1));
    if (c == 2 && !charge(3)) return g_charge = true, g_attentes++, versLe(finesse()), true;
    if (g_repose > 1) return g_repose--, versLe(c >= 2 && c + 1 <= ECLAT ? 1.0f / 60 : finesse()), true;
    if ((g_pasDit > finesse() * RAMPE || g_pasDit < finesse() / RAMPE) && g_patience++ < 200) return versLe(finesse()), true;
    g_repose = g_patience = 0, g_perdueDe = 0, g_dette = g_detteAvant;
    return false;
}
/// Ce que le corps vit à cette image, pour ses cheveux : le chemin fait depuis l'image d'avant, et rien pendant une attente, ni pendant que
/// l'œil se fait à une autre caméra : ils gardent leur élan. Sans mise en route, ils ont le temps normal à la première image pour se poser.
struct Corps {
    const float& t;
    static inline double vu = -1;
    ~Corps() {
        const double x = std::abs(double(t) - std::exchange(vu, double(t))), d = g_marches ? std::exchange(g_vecu, 0) : x;
        cadence::g_voyage = g_ouvert && g_passage && g_tourne && g_marches;
        if (!g_ouvert || !g_passage || !g_tourne || !(plein() || g_marches) || int(g_i) < g_passage->chauffe) { cadence::g_corps = -1.0f; return; }
        const bool saute = g_coupe > 0 && !g_i && g_s <= morceaux(g_i) + ECLAT + 2;
        const float a = saute || d > 0.5 ? 1.0f / 60 : std::clamp(float(d), cadence::ARRET, 0.05f);
        cadence::g_corpsVecu = cadence::g_corpsVecu + double(a > cadence::ARRET * 1.01f ? a : 0), cadence::g_corps = a;
    }
};
/// Une fois par image du jeu : l'instant à montrer. PRET : la scène est là ; NOTRE : l'image d'avant montrait bien notre caméra. Faux : le lecteur fait comme d'habitude.
inline bool avancer(float& t, bool pret, long tics, bool notre = true) {
    std::lock_guard<std::mutex> g(g_verrou);
    const Corps corps{t};
    g_tic = {};
    if (!g_ouvert || !g_passage) return g_route = g_charge = false, g_pasDit = 1.0f / 60, cadence::mener(-1), false;
    const Passage& p = *g_passage;
    if (!g_s) choisir();
    g_route = int(g_i) < p.chauffe - 1;
    if (!notre) perdre();
    if (g_i >= p.t.size()) g_perdueDe = 0, g_repose = 0;  // la dernière était bonne : plus rien à refaire
    else if (!notre) {
        if (++g_perdueVues > 60 && g_montre() - g_perdueDe > ABANDON) rater(PRISE);
        g_repose = int(g_i) >= p.chauffe - 30 ? REPRISE : 0;  // au début de la mise en route, l'œil a encore le temps de se faire
        pret = false;
    } else if (!g_repose) g_perdueDe = 0;
    g_charge = !pret;
    // Au milieu d'un plan, le jeu attend lui aussi : à vitesse normale autour de corps figés, les cheveux et le tissu retombaient puis repartaient.
    if (!pret || !netPret()) return g_i && int(g_i) >= p.chauffe ? patienter() : (g_pasDit = 1.0f / 60, cadence::mener(-1)), g_attentes++, t = float(g_i || g_s ? g_ici : p.t[0]), true;
    if (g_repose && reposer()) return t = float(g_i || g_s ? g_ici : p.t[0]), true;
    // Après une attente, le temps reprend son pas avant que le film reparte.
    if (plein() && g_i < p.t.size() && int(g_i) >= p.chauffe && g_s < chemin(g_i))
        if (const float a = g_pasDit; suivre(), g_pasDit > a * 1.01f) return t = float(g_i || g_s ? g_ici : p.t[0]), true;
    if (!g_marches && g_i && g_i < p.t.size() && int(g_i) >= p.chauffe && g_pasDit * RAMPE < cible(finesse()) * 0.99f) return souffler(), t = float(g_ici), true;
    if (g_i >= p.t.size()) {  // fini : il reste arrêté sur la dernière
        g_tourne = false, g_vif = false, g_i = p.t.size() - 1, versLe(finesse()), g_passage.reset();
        return true;
    }
    // Rien ne se met en route avant que tout soit là : la fumée et les vêtements bougeraient dans une scène à moitié vide.
    if (!g_i && !g_s && p.chauffe != 1 && !charge(0)) return g_charge = true, versLe(finesse()), g_attentes++, t = float(p.t[0]), true;
    g_avant = {g_i, g_s, g_coupe, g_decidees, g_depuis, g_dette};
    if (g_r.sous) return avancerFlou(t, tics);
    const int m = morceaux(g_i), k = chemin(g_i), n = images(g_i), fixe = m - 1 + g_r.pose + g_coupe;
    const double de = g_i ? p.t[g_i - 1] : p.t[0];
    t = float(g_ici = g_s < k - 1 ? de + (p.t[g_i] - de) * (g_s + 1) / k : p.t[g_i]);
    if (int(g_i) >= p.chauffe) {
        const int x = std::min(g_s, n - 1) - fixe, d = std::max(0, x) / std::max(1, g_r.repos);
        g_tic.image = p.premiere + long(g_i) - p.chauffe;
        if (const size_t v = g_i - size_t(p.chauffe); v < p.viseur.size()) g_tic.viseur = p.viseur[v];
        if (const size_t v = g_i - size_t(p.chauffe); v < p.voile.size()) g_tic.voile = p.voile[v];
        g_tic.garde = g_s < n - GARDE && x >= 0 && x % g_r.repos >= g_r.repos - g_r.gardees, g_tic.dernier = g_s == n - 1 - GARDE;
        decalage(std::min(d, g_r.cote * g_r.cote - 1));
    }
    // Lumières, effets, météo et dégâts sont posés par le script, qui ne passe pas à chaque image du jeu : on ne photographie pas avant lui.
    if (g_s <= m - 1) g_script = tics;
    // L'œil du jeu s'habitue avec le temps du jeu, au plus d'un trois-centième de seconde près : presque arrêté, il lui faudrait mille images. Après un
    // changement de plan, le temps reprend donc peu à peu sa vitesse normale, la nouvelle vue déjà là, puis ralentit ; et la mise en route se fait l'œil grand ouvert.
    const int c = g_coupe > 0 ? g_s - m : 1000;
    const bool premiere = int(g_i) == p.chauffe && p.chauffe != 1;
    g_vif = g_coupe > 0 ? c <= ECLAT + 1 : int(g_i) < p.chauffe - 12;
    if ((c == 2 || (g_coupe <= 0 && premiere && g_s == fixe - 1)) && !charge(premiere ? 2 : 1)) return g_charge = true, versLe(finesse()), g_attentes++, true;
    if (c == 2 && tics < g_script + 3 && g_patience++ < 60) return versLe(finesse()), true;
    if (int(g_i) >= p.chauffe && g_s == fixe - 1 && (tics < g_script + 2 || ((g_coupe > 0 || premiere) && (g_pasDit > finesse() * RAMPE || g_pasDit < finesse() / RAMPE))) && g_patience++ < 200)
        return g_coupe > 0 || premiere ? versLe(finesse()) : souffler(), true;
    g_patience = 0;
    if ((g_coupe > 0 || premiere) && g_s <= fixe) g_dette = 0;  // la vue vient de sauter : rien à rattraper
    if (g_s + 1 < n) {
        g_s++;
        if (int(g_i) < p.chauffe) dire(marche(g_i));
        else if (g_coupe > 0) versLe(c >= 2 && c + 1 <= ECLAT ? 1.0f / 60 : finesse());
        else suivre();
    } else if (g_i + 1 < p.t.size() && int(g_i) + 1 >= p.chauffe && p.premiere + long(g_i) + 1 - p.chauffe - g_ecrites >= PLACES) g_s = n, patienter(), g_attentes++;  // la vidéo est en retard : on l'attend
    else {
        if (int(g_i) >= p.chauffe) g_decidees = p.premiere + long(g_i) - p.chauffe + 1;
        g_i++, g_s = 0, g_coupe = 0;
        if (g_i < p.t.size() && int(g_i) < p.chauffe) dire(marche(g_i));
        else if (g_i < p.t.size()) suivre();
    }
    return true;
}
/// Un changement de plan : les images d'avant ne servent plus à rien, il faut plus longtemps pour que tout se pose.
inline void couper() {
    if (!g_tourne) return;
    if (!g_r.sous) return void((g_coupe = COUPE, g_dette = 0, g_vague++));
    std::lock_guard<std::mutex> g(g_verrou);
    if (!g_passage || int(g_iVu) < g_passage->chauffe) return;
    // La vue a sauté entre deux instants d'une image : elle repart d'ici, avec le nouveau plan seulement.
    g_dette = 0, g_i = g_iVu, g_s = 0, g_coupe = COUPE, g_depuis = g_ici, g_plan++, g_vague++, g_patience = 0;
    g_decidees = g_passage->premiere + long(g_i) - g_passage->chauffe;
    g_tic.garde = g_tic.dernier = false, g_vif = true, versLe(finesse());
}
/// La caméra de cette image, décalée s'il le faut ; HAUT : l'image du jeu, en pixels.
inline void decaler(Vec& r, float champ, int haut) {
    if (!g_tourne || g_tic.loin <= 0) return;
    const float loin = float(haut) / 2 / std::tan(champ / 2 / 57.29578f), x = g_tic.m[0], y = g_tic.m[1];
    const lecture::Axes a = lecture::axes(r), l = lecture::axes(Vec{std::atan(y / loin), 0, -std::atan(x / loin), 0});
    lecture::Axes b{};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) b.m[i][j] += a.m[i][k] * l.m[k][j];
    r = lecture::angles(b), g_tic.loin = loin;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) g_tic.m[i * 3 + j] = l.m[j][i];
}
/// Après la caméra : ce que montrera l'image de ce RANG.
inline void retenir(long rang) {
    std::lock_guard<std::mutex> g(g_verrou);
    g_tic.rang = rang, g_tics[size_t(rang) % NT] = g_tic, g_rangDonne = rang;
}

// ---------------------------------------------------------------- la carte graphique
struct Constantes { uint32_t sl, sh, pas, neuf, fl, fh; float cx, cy, parPixel, loin; uint32_t bleu; float net; float a[4], b[4], c[4]; };
struct Place { std::atomic<int> etat{0}; long image = -1; uint64_t barriere = 0; };  // 0 libre, 1 sur la carte, 2 relue, 3 réservée
/// Une image du film en construction, dans sa part de `somme`.
struct Chantier { long image = -1, plan = 0; int gardees = 0; float viseur = 0, voile = 0; };
struct Atelier {
    ID3D12Device* carte = nullptr;
    ID3D12RootSignature* racine = nullptr;
    ID3D12PipelineState *accumuler = nullptr, *resoudre = nullptr;
    ID3D12Resource *copie = nullptr, *somme = nullptr, *sortie = nullptr, *lecture = nullptr;
    ID3D12Fence* barriere = nullptr;
    HANDLE sonne = nullptr;
    const uint8_t* octets = nullptr;
    int l = 0, h = 0, sl = 0, sh = 0;
    uint32_t format = 0, pas = 0;
    uint64_t donnee = 0, signee = 0;
    size_t taille = 0;
    Place places[PLACES];
    Chantier chantiers[OUVERTES];
    long prochaine = 0;                    // la première image du film qui n'est pas finie : elles finissent dans l'ordre, une seule fois
};
inline Atelier g_a;
inline std::mutex g_rendu;

inline void lacher() {
    for (IUnknown* u : {static_cast<IUnknown*>(g_a.lecture), static_cast<IUnknown*>(g_a.sortie), static_cast<IUnknown*>(g_a.somme), static_cast<IUnknown*>(g_a.copie), static_cast<IUnknown*>(g_a.barriere),
                        static_cast<IUnknown*>(g_a.resoudre), static_cast<IUnknown*>(g_a.accumuler), static_cast<IUnknown*>(g_a.racine)}) if (u) u->Release();
    if (g_a.sonne) CloseHandle(g_a.sonne);
    g_a.lecture = g_a.sortie = g_a.somme = g_a.copie = nullptr, g_a.barriere = nullptr, g_a.resoudre = g_a.accumuler = nullptr, g_a.racine = nullptr, g_a.sonne = nullptr;
    g_a.carte = nullptr, g_a.octets = nullptr, g_a.donnee = g_a.signee = 0, g_a.prochaine = 0;
    for (Place& p : g_a.places) p.etat = 0, p.image = -1;
    for (Chantier& c : g_a.chantiers) c = {};
}
inline bool memoireDe(ID3D12Device* c, D3D12_HEAP_TYPE genre, UINT64 taille, D3D12_RESOURCE_FLAGS f, D3D12_RESOURCE_STATES e, ID3D12Resource** r) {
    const D3D12_HEAP_PROPERTIES t{genre, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    const D3D12_RESOURCE_DESC b{D3D12_RESOURCE_DIMENSION_BUFFER, 0, taille, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, f};
    return SUCCEEDED(c->CreateCommittedResource(&t, D3D12_HEAP_FLAG_NONE, &b, e, nullptr, IID_PPV_ARGS(r)));
}
inline bool preparer(ID3D12Device* c, int sl, int sh, uint32_t format) {
    if (g_a.carte) return c == g_a.carte && sl == g_a.sl && sh == g_a.sh && format == g_a.format ? true : (rater("l’image du jeu a changé de taille ou de format pendant l’export"), false);
    if (!affichage::lisible(format) || (format >= 23 && format <= 24)) return rater("le jeu affiche en HDR : coupe le HDR de Windows avant d’exporter"), false;
    g_a.carte = c, g_a.sl = sl, g_a.sh = sh, g_a.format = format, g_a.l = g_r.l, g_a.h = g_r.h;
    g_a.pas = (uint32_t(sl) * 4 + 255) & ~255u, g_a.taille = size_t(g_r.l) * size_t(g_r.h) * 3 / 2;
    const auto ecrire = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(GetProcAddress(GetModuleHandleW(L"d3d12.dll"), "D3D12SerializeRootSignature"));
    D3D12_ROOT_PARAMETER p[4]{};
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV, p[0].Descriptor = {0, 0};
    p[1].ParameterType = p[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV, p[1].Descriptor = {0, 0}, p[2].Descriptor = {1, 0};
    p[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS, p[3].Constants = {0, 0, sizeof(Constantes) / 4};
    const D3D12_ROOT_SIGNATURE_DESC r{4, p, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE};
    ID3DBlob* o = nullptr;
    if (!ecrire || FAILED(ecrire(&r, D3D_ROOT_SIGNATURE_VERSION_1, &o, nullptr)) || !o) return rater("la carte graphique a refusé l’export (signature)"), false;
    const HRESULT hr = c->CreateRootSignature(0, o->GetBufferPointer(), o->GetBufferSize(), IID_PPV_ARGS(&g_a.racine));
    o->Release();
    D3D12_COMPUTE_PIPELINE_STATE_DESC e{};
    e.pRootSignature = g_a.racine;
    bool ok = SUCCEEDED(hr);
    e.CS = {g_accumuler, sizeof g_accumuler}, ok = ok && SUCCEEDED(c->CreateComputePipelineState(&e, IID_PPV_ARGS(&g_a.accumuler)));
    e.CS = {g_resoudre, sizeof g_resoudre}, ok = ok && SUCCEEDED(c->CreateComputePipelineState(&e, IID_PPV_ARGS(&g_a.resoudre)));
    if (!ok) return rater("la carte graphique a refusé l’export (calcul)"), false;
    ok = memoireDe(c, D3D12_HEAP_TYPE_DEFAULT, UINT64(g_a.pas) * UINT64(sh), D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COMMON, &g_a.copie) &&
         memoireDe(c, D3D12_HEAP_TYPE_DEFAULT, UINT64(g_a.l) * UINT64(g_a.h) * 16 * UINT64(g_r.ouvertes()), D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON, &g_a.somme) &&
         memoireDe(c, D3D12_HEAP_TYPE_DEFAULT, g_a.taille, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON, &g_a.sortie) &&
         memoireDe(c, D3D12_HEAP_TYPE_READBACK, UINT64(g_a.taille) * PLACES, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, &g_a.lecture);
    void* q = nullptr;
    if (!ok || FAILED(g_a.lecture->Map(0, nullptr, &q)) || !q) return rater("il ne reste pas assez de mémoire sur la carte graphique"), false;
    g_a.octets = static_cast<const uint8_t*>(q);
    if (FAILED(c->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_a.barriere)))) return rater("la carte graphique a refusé l’export (barrière)"), false;
    g_a.sonne = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    return true;
}
inline D3D12_RESOURCE_BARRIER passer(ID3D12Resource* r, D3D12_RESOURCE_STATES de, D3D12_RESOURCE_STATES a) {
    return {D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, D3D12_RESOURCE_BARRIER_FLAG_NONE, {{r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, de, a}}};
}
inline D3D12_RESOURCE_BARRIER finir(ID3D12Resource* r) { D3D12_RESOURCE_BARRIER b{D3D12_RESOURCE_BARRIER_TYPE_UAV, D3D12_RESOURCE_BARRIER_FLAG_NONE, {}}; return b.UAV.pResource = r, b; }

/// Où l'image de la vidéo commence dans celle du jeu, et combien de ses pixels en font un : le plus grand cadre de sa forme, au milieu.
inline void cadre(int sl, int sh, int l, int h, float& x, float& y, float& parPixel) {
    parPixel = std::min(float(sl) / float(l), float(sh) / float(h));
    if (std::fabs(parPixel - 1) < 0.002f) parPixel = 1;
    x = (float(sl) - float(l) * parPixel) / 2, y = (float(sh) - float(h) * parPixel) / 2;
    if (parPixel == 1) x = std::floor(x), y = std::floor(y);
}
inline size_t rangee(long image) { return size_t(image % g_r.ouvertes()); }
inline void lier(ID3D12GraphicsCommandList* l, const Constantes& k, long image) {
    l->SetComputeRootSignature(g_a.racine);
    l->SetComputeRootShaderResourceView(0, g_a.copie->GetGPUVirtualAddress());
    l->SetComputeRootUnorderedAccessView(1, g_a.somme->GetGPUVirtualAddress() + UINT64(rangee(image)) * UINT64(g_a.l) * UINT64(g_a.h) * 16), l->SetComputeRootUnorderedAccessView(2, g_a.sortie->GetGPUVirtualAddress());
    l->SetComputeRoot32BitConstants(3, sizeof(Constantes) / 4, &k, 0);
}
/// L'image qui devait suivre est complète, ou ne le sera jamais plus : elle part. Une image dont rien n'a été vu sera remplacée par sa voisine (porter).
inline void rendreImage(ID3D12GraphicsCommandList* l, Constantes k) {
    const long image = g_a.prochaine++;
    Chantier& c = g_a.chantiers[rangee(image)];
    if (c.image != image || !c.gardees) return;
    Place* p = nullptr;
    for (int i = 0; !p && i < 5000 && g_ouvert; i++) {  // la vidéo prend du retard (disque occupé) : le jeu l'attend un peu
        for (Place& x : g_a.places) if (int libre = 0; x.etat.compare_exchange_strong(libre, 3)) { p = &x; break; }
        if (!p) Sleep(1);
    }
    if (!p) return void(g_ouvert ? rater("la vidéo ne s’écrit pas assez vite : le disque est peut-être occupé") : void());
    k.net = g_r.net, k.a[3] = c.viseur, k.c[3] = c.voile, lier(l, k, image), l->SetPipelineState(g_a.resoudre);
    D3D12_RESOURCE_BARRIER b[2]{finir(g_a.somme), passer(g_a.sortie, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS)};
    l->ResourceBarrier(2, b);
    l->Dispatch((UINT(g_a.l) / 4 + 7) / 8, (UINT(g_a.h) / 2 + 7) / 8, 1);
    b[0] = passer(g_a.sortie, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE), l->ResourceBarrier(1, b);
    l->CopyBufferRegion(g_a.lecture, UINT64(p - g_a.places) * g_a.taille, g_a.sortie, 0, g_a.taille);
    b[0] = passer(g_a.sortie, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON), l->ResourceBarrier(1, b);
    p->image = image, p->barriere = ++g_a.donnee, p->etat = 1;
    g_ramassees++, c = {};
}
inline long g_rangVu = -1;
inline std::atomic<long> g_doubles{0}, g_sansRepere{0}, g_ecartees{0};
/// À chaque image affichée, dans l'ordre. RANG : celle du jeu qu'elle montre ; BRUT : avant d'être corrigé (overlay.h, `suivi`).
inline void ramasser(ID3D12GraphicsCommandList* l, ID3D12Resource* i, ID3D12CommandQueue* file, ID3D12Device* c, int sl, int sh, uint32_t format, long rang, long brut = -1) {
    if (!g_ouvert || g_rate) return;
    std::lock_guard<std::mutex> tenir(g_rendu);
    // Le travail confié à l'image d'avant est parti vers la carte : elle nous dira quand il est fini.
    if (g_a.barriere && file && g_a.signee < g_a.donnee) file->Signal(g_a.barriere, g_a.signee = g_a.donnee);
    Tic t;
    long finies = 0;  // jusqu'où les images du film sont complètes
    {
        std::lock_guard<std::mutex> g(g_verrou);
        t = g_tics[size_t(rang) % NT];
        // Les deux rangs ne sont pas de la même image du film, ou du même plan : plutôt la perdre que mélanger.
        if (const Tic& v = g_tics[size_t(std::max(0L, brut)) % NT]; brut >= 0 && brut != rang && (t.rang != rang || v.rang != brut || v.image != t.image || v.plan != t.plan)) return void(g_ecartees++);
        if (rang > g_rangPris && t.rang == rang) g_rangPris = rang, g_tropTot += t.garde && rang >= g_rangDonne;
        if (g_rangVu >= 0 && rang != g_rangVu + 1) g_trous++;
        // Une image du jeu qui n'a pas été affichée : son contenu est le même que celle-ci tant que le temps est arrêté.
        if (g_rangVu >= 0 && rang > g_rangVu + 1 && rang < g_rangVu + NT / 2)
            for (long r = g_rangVu + 1; r < rang; r++) if (const Tic& s = g_tics[size_t(r) % NT]; s.rang == r && s.dernier) finies = std::max(finies, s.image + 1);
    }
    // Le rang est une estimation, qui revient parfois d'un cran en arrière. La même image comptée deux fois finissait une image du film déjà partie, et
    // la place qu'elle prenait ne se libérait jamais : au bout de six, l'export s'arrêtait (à 26 s sur 27).
    if (rang <= g_rangVu) return void(g_doubles++);
    g_rangVu = rang;
    if (!preparer(c, sl, sh, format)) return;
    Constantes k{};
    k.sl = uint32_t(sl), k.sh = uint32_t(sh), k.pas = g_a.pas, k.fl = uint32_t(g_a.l), k.fh = uint32_t(g_a.h), k.bleu = affichage::franc(format) == DXGI_FORMAT_B8G8R8A8_UNORM;
    cadre(sl, sh, g_a.l, g_a.h, k.cx, k.cy, k.parPixel);
    k.b[3] = g_r.sous ? 1.f : 0.f;  // le flou se fait sur la lumière : un phare qui file laisse une vraie traînée
    // Celle qui devait la finir n'a pas été affichée : elle se finit avec ce qu'elle a.
    if (t.rang == rang && t.garde) finies = std::max(finies, t.image);
    if (g_a.prochaine < finies) {
        const D3D12_RESOURCE_BARRIER d = passer(g_a.somme, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS), f = passer(g_a.somme, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON);
        l->ResourceBarrier(1, &d);
        while (g_a.prochaine < finies && !g_rate) rendreImage(l, k);
        l->ResourceBarrier(1, &f);
    }
    if (t.rang != rang || !t.garde || t.image < g_a.prochaine) return;
    D3D12_RESOURCE_BARRIER b[2]{passer(i, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE), passer(g_a.copie, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST)};
    l->ResourceBarrier(2, b);
    const D3D12_TEXTURE_COPY_LOCATION de{i, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}};
    D3D12_TEXTURE_COPY_LOCATION vers{g_a.copie, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
    vers.PlacedFootprint = {0, {affichage::franc(format), UINT(sl), UINT(sh), 1, g_a.pas}};
    l->CopyTextureRegion(&vers, 0, 0, 0, &de, nullptr);
    std::swap(b[0].Transition.StateBefore, b[0].Transition.StateAfter);
    b[1] = passer(g_a.copie, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    l->ResourceBarrier(2, b);
    k.loin = t.loin;
    memcpy(k.a, t.m, 12), memcpy(k.b, t.m + 3, 12), memcpy(k.c, t.m + 6, 12);
    b[0] = passer(g_a.somme, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS), b[1] = finir(g_a.somme), l->ResourceBarrier(2, b);
    // L'obturateur d'une image peut s'ouvrir avant la fin de la précédente : cet instant compte pour toutes celles où il était ouvert.
    for (int q = 0; q < g_r.ouvertes(); q++) {
        if (g_r.sous && t.age + q * g_r.sous >= g_r.expo) break;
        Chantier& h = g_a.chantiers[rangee(t.image + q)];
        if (h.image != t.image + q || h.plan != t.plan) h = {t.image + q, t.plan, 0, 0};
        if (!q) h.viseur = t.viseur, h.voile = t.voile;
        k.neuf = !h.gardees++, lier(l, k, h.image), l->SetPipelineState(g_a.accumuler);
        l->Dispatch((UINT(g_a.l) + 7) / 8, (UINT(g_a.h) + 7) / 8, 1);
    }
    if (t.dernier) rendreImage(l, k);
    b[0] = finir(g_a.somme), b[1] = passer(g_a.somme, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON), l->ResourceBarrier(2, b);
    b[0] = passer(g_a.copie, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON), l->ResourceBarrier(1, b);
}

// ---------------------------------------------------------------- vers la vidéo
inline std::thread g_fil;
inline std::atomic<bool> g_stop{false};
inline std::function<bool(const uint8_t*, size_t)> g_ecrire;  // une image du film, dans l'ordre ; faux : elle n'a pas pu être écrite
inline std::function<void()> g_apresImage;                    // après chacune, et de temps en temps quand rien n'arrive
inline void porter() {
    long voulue = 0;
    Place* ecrite = nullptr;  // la dernière partie dans la vidéo
    ULONGLONG depuis = GetTickCount64();
    for (int rien = 0; !g_stop;) {
        Place* p = nullptr;
        if (g_a.octets) for (Place& x : g_a.places) if (x.etat == 1) {
            if (x.image == voulue) p = &x;
            else if (x.image < voulue && g_a.barriere->GetCompletedValue() >= x.barriere) x.etat = 0;  // sa voisine l'a déjà remplacée
        }
        if (!p && g_a.octets) {  // elles arrivent dans l'ordre : si une suivante est là, celle-ci ne viendra plus ; on la remplace par sa voisine
            for (Place& x : g_a.places) if (x.etat == 1 && x.image > voulue && (!p || x.image < p->image)) p = &x;
            if (p && g_a.barriere->GetCompletedValue() < p->barriere) p = nullptr;
            if (p) {
                if (!g_rate && !g_ecrire(g_a.octets + size_t(p - g_a.places) * g_a.taille, g_a.taille)) rater("la vidéo n’a pas pu être écrite");
                voulue++, g_ecrites = voulue, g_videes++, depuis = GetTickCount64();
                continue;
            }
        }
        if (g_tourne) depuis = GetTickCount64();  // la dernière peut être longue à faire : on ne compte qu'une fois le passage fini
        // Le passage est fini et rien n'a été vu des dernières : pas de suivante pour les remplacer, l'export attendait pour toujours. Celle d'avant sert.
        if (!p && ecrite && !g_tourne && g_decidees > voulue && GetTickCount64() - depuis > SANS_SUITE) {
            int libre = 0;
            if (ecrite->etat.compare_exchange_strong(libre, 2)) {
                if (!g_rate && !g_ecrire(g_a.octets + size_t(ecrite - g_a.places) * g_a.taille, g_a.taille)) rater("la vidéo n’a pas pu être écrite");
                ecrite->etat = 0, voulue++, g_ecrites = voulue, g_videes++;
                if (g_apresImage) g_apresImage();
                continue;
            }
        }
        if (!p) {
            if (++rien % 32 == 0 && g_apresImage) g_apresImage();
            Sleep(1);
            continue;
        }
        if (g_a.barriere->GetCompletedValue() < p->barriere) {
            g_a.barriere->SetEventOnCompletion(p->barriere, g_a.sonne);
            // La sonnerie peut dater d'une attente abandonnée : partie trop tôt, l'image avait le contenu de la précédente.
            if (WaitForSingleObject(g_a.sonne, 200) != WAIT_OBJECT_0 || g_a.barriere->GetCompletedValue() < p->barriere) continue;
        }
        if (!g_rate && !g_ecrire(g_a.octets + size_t(p - g_a.places) * g_a.taille, g_a.taille)) rater("la vidéo n’a pas pu être écrite");
        p->etat = 0, ecrite = p, voulue++, g_ecrites = voulue, rien = 0, depuis = GetTickCount64();
        if (g_apresImage) g_apresImage();
    }
}
/// Plus rien ne part vers la vidéo, le jeu reprend son rythme.
inline void fermer() {
    static std::mutex un;  // la fin d'un aperçu et son annulation peuvent se croiser
    std::lock_guard<std::mutex> seul(un);
    const bool avant = g_ouvert.exchange(false);
    compteur::rendre(), g_tourne = false, g_vif = false, cadence::g_voyage = false, cadence::rendre(), focus::g_sansInvention = false, affichage::g_patient = false;  // le DLSS revient quand on quitte la page (export.h)
    { std::lock_guard<std::mutex> g(g_verrou); g_passage.reset(); }
    g_stop = true;
    if (g_fil.joinable()) g_fil.join();
    if (avant) Sleep(200);  // la carte finit ses images
    std::lock_guard<std::mutex> tenir(g_rendu);
    lacher();
}
inline bool ouvrir(const Reglages& r, std::function<bool(const uint8_t*, size_t)> ecrire, std::function<void()> apres = {}) {
    fermer();
    g_rate = false, g_erreur.clear();
    if (!cadence::prendre()) return rater("cette version du jeu ne laisse pas mener son temps"), false;
    focus::accrocher();
    g_r = r, g_stop = false, g_decidees = g_ecrites = g_ramassees = 0, g_attentes = g_trous = g_videes = 0, g_doubles = g_sansRepere = g_ecartees = 0, g_rangVu = g_rangDonne = g_rangPris = -1, g_reprises = g_tropTot = 0, g_msFichiers = g_calages = 0, g_chargement = {};
    for (long& x : g_raisons) x = 0;
    g_ecrire = std::move(ecrire), g_apresImage = std::move(apres);
    g_natif = natif::g_mis && natif::pose() ? 60 : 0, natif::mettre(), g_modele = 0, compteur::eteindre();
    focus::g_sansInvention = true, affichage::g_patient = true, g_ouvert = true;
    g_fil = std::thread(porter);
    return true;
}
/// Les images suivantes du film, prises dans le clip ouvert.
inline void passage(std::vector<double> t, int chauffe, std::vector<float> viseur = {}, std::vector<float> voile = {}) {
    if (!g_ouvert || t.empty()) return;
    std::lock_guard<std::mutex> g(g_verrou);
    g_passage = std::make_unique<Passage>(), choisir();
    g_passage->t = std::move(t), g_passage->viseur = std::move(viseur), g_passage->voile = std::move(voile), g_passage->chauffe = chauffe, g_passage->premiere = g_decidees;
    g_iVu = 0, g_geste = g_calcul = g_ici = g_passage->t[0], g_vecu = 0;  // une vue qui saute avant la première image repart de celle-ci, pas de la dernière du passage d'avant
    g_i = 0, g_s = 0, g_coupe = chauffe ? 0 : COUPE, g_dette = 0, g_depuis = -1, g_patience = 0, g_vague++, g_repose = 0, g_perdueDe = 0;
    if (g_r.sous) commencer();
    g_tourne = true;
}
}  // namespace film
