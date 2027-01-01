// La relecture d'une prise. À l'arrêt, le monde est en pause (script.h le ralentit mille fois) ; pendant qu'elle joue, le
// temps du jeu coule normalement : les vêtements et les cheveux sont calculés par la carte graphique avec ce temps-là, et
// restaient en l'air derrière un corps qui, lui, avançait. Tout ce que la prise ne conduit pas est donc figé et caché.
//
// - Chaque personnage, véhicule et objet de la prise est joué par lui-même s'il est encore dans le jeu ; sinon ViceCut en
//   fait apparaître un autre du même modèle, avec sa tenue si elle est encore gardée. Des fibres s'en occupent.
// - Un véhicule plus abîmé aujourd'hui que dans la prise (choc, vitre, porte, pneu) est joué par une doublure neuve (mêmes
//   pièces, même plaque) du début à la fin, avec les bosses de l'instant montré (bodywork.h).
//   Un seul des deux se voit, jamais les deux : ce qui se voit est redit au jeu sans arrêt.
// - Un personnage assis dans un véhicule que personne ne joue est caché : il volerait.
// - Le script (tic) décide qui joue quoi ; à chaque image du jeu (image, voir frame_tick.h) les places, la caméra et les poses
//   sont remises. Personnages et véhicules sont figés : sans collision, la moindre chute les ferait passer sous le sol.
// - Leur place vient de la prise, comblée entre deux images ; leur pose aussi, os par os (skeleton.h).
// - Les autres personnages et véhicules sont cachés, la météo, l'heure et la caméra sont celles de la prise.
// - À la fin, tout est remis : places, vitesses, occupants, météo, heure ; ce que ViceCut a créé est supprimé.
#pragma once
#include "lightweight.h"
#include "display.h"
#include "appearance.h"
#include "suspect_parts.h"
#include "ambience.h"
#include "ground_snow.h"
#include "placed_vfx.h"
#include "attachment.h"
#include "held_items.h"
#include "axes.h"
#include "cameras.h"
#include "falling_snow.h"
#include "bushes.h"
#include "breakage.h"
#include "doors.h"
#include "wind.h"
#include "plants.h"
#include "mannequins.h"
#include "added_track.h"
#include "fixed_props.h"
#include "fragments.h"
#include "props.h"
#include "spawn_requests.h"
#include "script_owner.h"
#include "film_audio.h"
#include "recorder.h"
#include "streaming_focus.h"
#include "gizmo.h"
#include "clip_clock.h"
#include "highlight_only.h"
#include "leash.h"
#include "lights.h"
#include "memory_query.h"
#include "population.h"
#include "silhouette.h"
#include "skeleton.h"
#include "face.h"
#include "lip_sync.h"
#include "ride_height.h"
#include "bodywork.h"
#include "overlay.h"
#include "plate_seed.h"
#include "pristine.h"
#include "idle_camera.h"
#include "vfx.h"
#include "vicehook.h"
#include "export.h"

#include <set>
#include <map>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <future>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace lecture {
using prise::EtatPed;
using prise::EtatVoiture;
using squelette::Os;

struct Cle { float t; float p[3], r[3]; };
struct RefPose { float t; uint32_t ou; bool entiere; int forme = -1; };
struct Tordre { int piste = -1, os = -1; float q[4]{0, 0, 0, 1}, p[3]{}; };
inline std::string g_direMains;  // labo : ce que la recherche a trouvé, objet par objet
inline int g_mains = 1;  // labo : 0, les objets tenus suivent leur propre trace, comme avant
inline Tordre g_tordre;  // labo : un os tourné à la main, pour voir ce qu'il fait
struct Riche { int debut, pose, fin; };  // un moment où tous les os d'un personnage sont notés : ses poses, et la première où ses mains sont en place
struct Camera { float t; float p[3], r[3], champ; };
struct MondeCle { float t; uint32_t avant, apres; float melange; int32_t h, mn, s, jour, mois, annee; };

constexpr float TOUR = 6.2831853f;
struct Roue { int os; std::vector<int8_t> tours; std::vector<float> recale; };  // pour chaque pose, les tours entiers faits d'ici la suivante, en plus de l'angle qui se voit, et de combien la recaler
struct Ouvertures { float t; uint8_t p[8]; };  // les portières, sur 200

constexpr float SANS_TAILLE = -1;
constexpr uint32_t LED = 0x66b3ba3f;  // le_led_diode_01, née contre des armes de policiers
/// Un morceau arraché à une voiture, depuis T : la piste de l'objet qu'il est devenu, et les os de la voiture qu'il montre, dans son repère à lui.
/// TIENNENT : ceux de ses os qui restent sur la voiture (tenir) ; un entier, un bit chacun.
struct Arrache {
    int piste;
    float t;
    std::vector<uint16_t> os;
    std::vector<uint8_t> marques;
    std::vector<Os> ou;                                     // la place de chaque os dans le repère du morceau
    float sur = 0;                                          // quand la prise l'a connu : T peut être un peu avant (recoller)
    mutable uint64_t tiennent = 0;
    int relais = -1;                                        // la piste du double qui le montre quand sa voiture est loin (confier)
    mutable bool vu = false;
    std::vector<std::pair<float, std::vector<Os>>> formes;  // il s'est plié depuis (0.5.4) : ses os à chaque instant
    /// L'os K à l'instant X ; d'une forme à la suivante quand elles se suivent de près.
    Os forme(size_t k, float x) const {
        const auto it = std::upper_bound(formes.begin(), formes.end(), x, [](float v, const auto& f) { return v < f.first; });
        const Os& a = it == formes.begin() ? ou[k] : (it - 1)->second[k];
        const float de = it == formes.begin() ? t : (it - 1)->first;
        if (it == formes.end() || it->first - de > 0.4f || it->first <= de) return a;
        Os r = a;
        const Os& b = it->second[k];
        const float f = std::clamp((x - de) / (it->first - de), 0.f, 1.f);
        float s = 0, n = 0;
        for (int j = 0; j < 4; j++) s += a.q[j] * b.q[j];
        for (int j = 0; j < 4; j++) r.q[j] = a.q[j] * (1 - f) + (s < 0 ? -b.q[j] : b.q[j]) * f, n += r.q[j] * r.q[j];
        for (int j = 0; j < 4 && n > 0; j++) r.q[j] /= std::sqrt(n);
        for (int j = 0; j < 3; j++) r.p[j] += (b.p[j] - a.p[j]) * f;
        return r;
    }
};
/// Les os d'un rétroviseur tombé qui restent au pied, un par bit ; OU : leurs places à la rupture, LA : sur la voiture entière (nul si on ne les lit pas).
inline uint64_t piedDuFil(const std::vector<Os>& ou, const float (*la)[3]) {
    const auto carre = [](const float* a, const float* b) { float e = 0; for (int j = 0; j < 3; j++) e += (a[j] - b[j]) * (a[j] - b[j]); return e; };
    float bout = 0;  // plus le rétroviseur est grand, plus son pied l'est : 4 cm sur la Coquette, dont le fil restait
    for (const Os& o : ou) bout = std::max(bout, carre(o.p, ou[0].p));
    const float pres = std::max(0.03f * 0.03f, std::min(0.05f * 0.05f, bout * 0.2f * 0.2f));
    // Le fil est dessiné entre le premier os et le deuxième, si loin qu'il en soit : 8 et 15 cm sur la voiture de la station, dont les deux fils
    // restaient. Vu dans le jeu : le deuxième au pied, plus de fil, et le rétroviseur tombé se voit toujours.
    uint64_t pied = 2;
    // Un second os peut être posé pile sur le pied, et partir avec la glace : le fil allait jusqu'à lui, trente-sept mètres. Sur la voiture, il y est.
    for (size_t k = 0; k < ou.size(); k++) if (carre(ou[k].p, ou[0].p) < pres || (la && carre(la[k], la[0]) < 0.01f * 0.01f)) pied |= uint64_t(1) << k;
    // Un seul os suffit à montrer ce qui est tombé (la voiture de police). Sans aucun, le rétroviseur ne se verrait plus nulle part.
    return pied == (ou.size() < 64 ? (uint64_t(1) << ou.size()) - 1 : ~uint64_t(0)) ? 0 : pied;
}
constexpr float SOUS_TERRE = 50;  // à 60 m ou plus, squelette::lire ne croit plus un os
/// Un double ne montre que son morceau, ses os LIBRES : les autres, réduits à rien, sont posés dessus. Mais le jeu accroche à l'os racine ce qu'il range dans la voiture
/// (le fusil de la police), et n'en réduit que l'os : il restait en entier sur le débris. La racine part donc en BAS, dans le repère de la voiture.
inline void reduire(Os* O, int n, const Vec& bas) {
    int la = 0;
    while (la < n && !O[la].libre) la++;
    const Os c = la < n ? O[la] : Os{{0, 0, 0, 1}, {0, 0, 0}};
    const bool racine = n > 0 && !O[0].libre;
    for (int j = 0; j < n; j++) if (!O[j].libre) O[j] = c, O[j].la = false, O[j].parti = O[j].libre = true;
    if (racine) O[0].p[0] = bas.x, O[0].p[1] = bas.y, O[0].p[2] = bas.z;
}
inline std::atomic<int> g_fil{0};  // labo : ce qui reste au pied du rétroviseur

/// Une entité de la prise, de son arrivée à son départ.
struct Piste {
    bool avecEffets = false;    // sa prise garde tous ses effets (vfx.h) : le jeu ne lui en fait pas d'autres
    uint32_t id = 0;
    uint8_t genre = 0;
    bool joueur = false;
    bool duJoueur = false;      // un véhicule que le joueur conduit à un moment ou un autre
    bool copie = false;         // un joueur que le vrai ne joue pas : celui d'une autre piste, ou le vrai est resté libre
    int couche = 0;             // 0 : le clip ; 1, 2… : les pistes qu'on lui a ajoutées (fusionner)
    bool ecartee = false;       // rien à montrer : l'arme que le joueur porte rangée, et sans place connue
    uint32_t arme = 0;          // un objet qui est une arme en main : laquelle ; un personnage : celle à lui donner
    std::vector<std::pair<float, uint32_t>> nomsArme;  // les noms que la prise lui donne, et quand (nommer)
    int porteurArme = -1;       // la piste de celui qui la tient
    std::vector<std::pair<float, int>> porteurs;  // et les suivants, depuis quand (passer)
    int memeArme = -1;          // ramassée ou lâchée : la piste de cette arme chez son premier porteur
    uint64_t chez = 0;          // le modèle de ce premier porteur : le jeu choisit les pièces d'une arme selon celui à qui il la donne
    float canon = 0;            // jusqu'où va son canon d'après ses balles, 0 : elles ne le disent pas (provenances)
    std::vector<monture::Piece> monture;  // ses pièces, quand la prise les dit (weapon_parts.h) ; pour un personnage, celles de l'arme qu'il reçoit
    int monteeA = -1, montureFausse = 0;  // l'acteur chez qui on a vérifié qu'elle les a, et combien de fois elle ne les avait pas
    ULONGLONG montureA = 0;
    std::vector<std::pair<uint32_t, std::vector<monture::Piece>>> montures;  // telles que la prise les donne, par nom d'arme
    uint32_t lancee = 0;        // un objet qui se lance (seLance) : rejoué comme un objet, plus comme une arme
    int armeDe = -1;  // l'acteur à qui on l'a demandée
    monture::Essais essaisArme;
    bool armeRangee = false;    // un personnage qui n'a pas toujours son arme en main : elle attend, rangée, le moment de la prise
    bool enScene = false;       // on l'habille pendant qu'il joue
    bool nu = false;            // venu de trop loin pour qu'on l'habille : il le sera en approchant
    bool oublie = false;        // le jeu l'a retiré loin de l'image : on attend de le voir pour le refaire
    int rattrape = 0;           // combien de fois on a dû s'y reprendre pour ses vêtements (rattraper)
    int recouvre = 0;           // et pour les reposer d'un bloc
    std::vector<allure::Piece> avantBloc, sorties, aPart;  // portées juste avant ; ce que ce bloc a perdu ; et perdu deux fois : la sangle d'une arme n'y tient jamais
    ULONGLONG blocA = 0;
    int incomplet = 0;          // combien il lui en manque encore, tant qu'on y travaille
    ULONGLONG rattrapeA = 0;    // pas d'autre regard avant
    ULONGLONG guette = 0;       // l'export l'attend, depuis quand ; LASSE : en vain, le film continue sans lui
    bool lasse = false, jamais = false;  // JAMAIS : le jeu ne le dit jamais prêt, on ne l'attend plus
    ULONGLONG complet = 0;      // la dernière fois que le jeu était plein pour lui, sans personne de moins utile à renvoyer
    char manque = 0, parti = '-';  // ce qui lui manque (guetter), et comment son acteur l'a quitté : c a laissé sa place, r rendu au jeu qui l'a retiré, p perdu, v vide
    bool attendArme = false;    // elle vient de sa main : pas de copie, qui ne serait qu'une ébauche
    Entite e;
    uint64_t modele = 0;
    float debut = 0, fin = 1e9f;
    bool invente = false;       // un conducteur que le jeu n'avait pas créé (conduire)
    struct Tour { float de, a; int ped; };
    std::vector<Tour> conduite;  // un véhicule : qui le conduit, et quand
    float vue = 0;              // quand la prise l'a découvert : `debut` peut être avancé (enraciner)
    uint32_t tenue = 0;
    std::vector<Cle> cles;
    std::vector<std::pair<float, EtatPed>> peds;
    std::vector<std::pair<float, EtatVoiture>> voitures;
    std::vector<RefPose> poses, toles;                   // une tôle sans bloc (`ou` nul) : la voiture redevenue neuve
    std::vector<int> dits;                              // ses phrases (lip_sync.h), dans l'ordre : pour les moments sans visage
    visage::Suite mine;                                  // les commandes de son visage (face.h) ; vide : une prise qui ne les a pas
    std::vector<RefPose> rayures;                        // ses rayures ; `entiere` : toutes effacées à cet instant
    std::vector<std::pair<float, rayures::Salete>> saletes;
    std::vector<std::pair<float, rayures::Usure>> usures;
    std::vector<std::pair<float, vitres::Etat>> vitrages;  // ses vitres baissées, touchées ou parties, et les coups qu'elles reçoivent (1.33)
    std::vector<std::pair<float, vitres::Coup>> chocs;     // genre 2 : réparée, les coups d'avant ne comptent plus
    bool orpheline = false;                              // un bout de carrosserie que sa voiture n'attend plus (réparée depuis) : seul le vrai peut le jouer
    bool seul = false;                                   // un double d'une voiture, dont on ne voit que le morceau qu'elle a perdu (confier)
    bool enterre = false;                                // et qui se prépare, montré mais sous terre (reduit)
    bool morceau = false;                                // un objet : un bout de carrosserie. Sa voiture le montre elle-même (morceler)
    std::vector<Arrache> arraches;                       // et ceux d'une voiture
    std::vector<std::pair<float, std::vector<uint8_t>>> eclats;  // un bit par os : son verre est cassé
    std::vector<std::pair<float, int>> feux;             // ses lumières allumées (headlights.h) ; rien : une prise d'avant la 1.28
    std::vector<std::pair<float, std::vector<uint32_t>>> optiques;  // ses verres de phares et de feux cassés, quand ça change (1.33)
    std::vector<std::pair<float, std::vector<allure::Piece>>> tenues;  // ce qu'il porte, au fil du temps
    uint32_t nomTenue = 0;                                             // celui de la première dans le catalogue du jeu, quand elle en vient (0.5.4)
    bool sansLot = false;                                // une prise d'avant la 1.15 : les articles, sans leur lot
    std::vector<std::pair<float, allure::Crasse>> crasses;
    std::vector<std::pair<float, allure::Taches>> taches;
    float heureSang = 0;        // l'heure du jeu au début de la prise : ses taches disent la leur
    float feuDe = 1e9f, feuA = -1;                       // un personnage : de quand à quand il brûle (ses flammes le disent)
    std::vector<VhCorps> corps;
    std::vector<Ouvertures> portes;
    std::vector<std::vector<squelette::Partie>> formes;  // de quelles pièces son squelette est fait, au fil du temps
    // pendant la relecture
    int acteur = -1;            // qui la joue
    int doublure = -1;          // le véhicule neuf qui le remplace avant ses dégâts
    int joue = -1;              // lequel des deux, à cet instant
    bool demandee = false, demandeeD = false, veutDoublure = false;
    int essais = 0, essaisD = 0;
    double couleDe = 0;         // où en était le temps qui coule quand on l'a demandé (voir coule)
    int epave = -1;             // la copie déjà noircie qui prend sa place à l'instant où elle explose (preparerEpaves)
    bool demandeeE = false, epaveVient = false;
    int essaisE = 0;
    float mort = -2;            // quand elle devient une épave ; -1 jamais, -2 pas encore cherché
    ULONGLONG epaveDe = 0;      // depuis quand on l'attend
    ULONGLONG retenter = 0;     // refusé par le jeu : pas avant cette heure-là
    ULONGLONG perdu = 0;        // quand le jeu l'a retiré pour la dernière fois
    EtatVoiture vivant;         // l'état du vrai, maintenant
    std::vector<uint32_t> pieces;
    uint32_t version = 0;       // taxi ou berline ordinaire (vehicle_version.h) ; 0 : la prise ne le dit pas
    char plaque[16]{};
    int graine = -1;            // d'où le jeu tire sa plaque et ses autocollants (plate_seed.h) ; -1 : la prise ne le dit pas
    bool plaqueInventee = false, piecesPretees = false;
    std::vector<aspect::Etape> aspects;  // les suivantes, quand elle change en route
    const aspect::Pieces& piecesA(float x) const { const int k = aspect::etape(aspects, x); return k < 0 ? pieces : aspects[size_t(k)].pieces; }
    const char* plaqueA(float x) const { const int k = aspect::etape(aspects, x); return k < 0 ? plaque : aspects[size_t(k)].plaque; }
    std::vector<Roue> roues;    // ses os qui roulent, et leurs tours entre deux poses
    std::vector<int16_t> jantes, jantesNommees;  // celles de droite, que le jeu retourne (ride_height.h) : apprises, et données par leur nom
    int jantesDe = 0;  // combien d'os avait le corps où elles ont été apprises
    bool jantesVues = false;
    int lue = -1;               // la dernière pose déballée dans `avant`, la suivante dans `apres`
    int16_t premiersAvant = 0;  // les os du corps dans `avant` ; ceux d'`apres` sont dans `premiers`
    std::vector<Os> avant, apres;
    /// Son couvre-chef est tombé : la pièce qu'il n'a plus, quand, et l'objet que la prise a vu tomber (chapeaux).
    struct Tombe { uint32_t marque; float t; int objet; };
    struct Mue { float t; std::vector<allure::Piece> sans, plus; };  // ce qu'il a perdu et gagné depuis sa première tenue, jusqu'à la suivante
    std::vector<Mue> mues;
    std::vector<allure::Piece> sangles;                // les pièces de sa tenue qui vont et viennent avec son arme rangée (sangler)
    std::vector<Tombe> tombes;
    std::vector<float> mainsVides;                     // un personnage : quand il n'a plus rien en main
    std::vector<std::pair<float, uint32_t>> annoncees; // parmi elles, celles où il tenait telle arme, que l'enregistreur ne suivait pas encore
    bool regarde = false;                              // la prise dit ses mains vides dès le premier regard (Prise::regards)
    std::vector<std::pair<float, int>> enMain;         // et l'objet qu'il tient depuis tel instant ; -1 : rien (voir manier)
    ULONGLONG rangeeA = 0;      // une arme rangée : quand la chercher de nouveau sur lui
    uint32_t chargeurDe = 0;    // cet objet est un chargeur de cette arme
    std::vector<std::pair<float, float>> vides;  // une arme : de quand à quand elle n'a plus de chargeur, l'ancien parti et le neuf encore dans la main
    bool forgee = false;        // une arme que le jeu refuse de lui donner : refaite à part, à la place exacte de la prise
    std::vector<std::pair<uint64_t, float>> laches;  // les armes qu'il a lâchées : leur modèle, et quand
    int chapeauDe = -1;         // cet objet est le couvre-chef de cette piste
    int decoiffes = 0;          // combien de fois aucune tête ne l'a donnée
    int chapeauComme = -1;      // on ne sait pas de qui il est tombé, mais cette piste a perdu le même
    std::vector<Riche> riches;  // (Lecteur::completer)
    int jumeau = -2;            // une autre piste du même corps, vue de près ; -2 : pas encore cherchée
    bool richesVues = false;
    int richeDe[2]{-1, -1};
    std::vector<int16_t> richeOs[2];  // quel os de ces deux poses va sur chacun de ceux de l'acteur : ses pièces, yeux, dents et paupières compris, n'y sont pas au même rang
    std::vector<Os> riche[2];
    float richeK = 0;
    int richeForme[2]{-1, -1}, richeChez = -1;
    int mains = -2, mainsPose = -1; uint32_t mainsAuto = 0;  // chez quel autre conducteur, et dans quelle pose, prendre ses mains (mainsDe)
    std::vector<Os> droit;      // un objet de la carte : ses os avant le choc
    Entite original;            // la copie n'a pas de squelette : c'est l'objet du jeu qui joue à sa place
    int immobile = -1;          // seuls ses os bougent ; -1 : pas encore regardé
    int renverse = -1;          // ses os le couchent ou l'éparpillent (un tiroir ou un ventilateur : non) ; -1 : pas encore regardé
    int toleLue = -1;
    std::vector<tole::Point> points;
    std::vector<uint8_t> partis;
    std::shared_ptr<const tole::Etat> etatTole;
    std::shared_ptr<const tole::Etat> etatPlus, plusDe;  // le même, avec les verres cassés et les morceaux qui volent (habille)
    int eclatLu = -2;
    uint64_t volent = 0;        // ceux qui sont détachés à cet instant, un bit chacun
    int16_t premiers = 0;
    bool neuve = false;         // on l'a voulu sans ses dégâts, du début à la fin (garderNeuves)
    bool tu = false;            // un morceau d'un véhicule gardé neuf : il ne s'est jamais détaché
    float premier = -1;         // l'instant de ses premiers dégâts ; -1 : pas encore cherché
    std::vector<char> vivants;  // ses os qui bougent d'eux-mêmes : les autres, seul un choc les déplace
    std::vector<float> passages;  // quand quelqu'un y monte ou en descend
    bool repose = false;        // un véhicule garé : on a regardé s'il touche le sol (reposer)
    int racine = -1;            // un objet de la carte : son original (Prise::racines)
    bool deLaCarte = false;     // un arbre ou un buisson que la prise a seulement frôlé : c'est celui de la carte que l'on voit
    int bris = -1;              // un morceau d'un objet de la carte : l'original d'où il semble venir (rattacher)
    float taille = SANS_TAILLE; // celle que la prise a notée, moins un (place::lireTaille)
    int teinte = -1;            // sa couleur parmi celles du modèle ; -1 : ni la prise ni son original ne l'ont dite
    size_t ajoutees = 0;        // les clés que `enraciner` a mises devant
    int bagage = -1;            // une affaire rangée dans un véhicule (Prise::bagages), et quand la prise l'a vraiment vue bouger
    float bougeDe = 0, bougeA = 0;
    int eclatDe = -1;           // un débris d'un objet qui a éclaté : la piste de celui-ci, entier (eclater)
    int recherches = 0;         // vieille prise : combien de fois on l'a cherché
    int porteur = -1;           // un objet transporté : la piste de son véhicule, et sa place dedans à chaque clé (porter)
    std::vector<Cle> dedans;
    std::vector<char> porte;
    int main_ = -1;             // un objet tenu en main : la piste de celui qui le tient, et par quel os (held_items.h)
    std::vector<mains::Lien> liens;
    char mainVue = 0;           // 1 : on a cherché
};

/// Un objet de la carte bousculé pendant la prise : où il était, et depuis quand il n'y est plus.
struct Racine {
    uint64_t identifiant = 0;
    int piste = -1;             // l'objet qui le remplace ; -1 : disparu
    float t = 0;                // l'instant du choc
    float p[3]{}, r[3]{};
    // pendant la relecture : celui que le jeu a remis debout
    uint8_t* e = nullptr;
    Entite carte;
    bool cachee = false, debout = false;
    bool pied = false;          // l'original est cassé, il n'en reste que le pied
    float taille = SANS_TAILLE; // celle que la carte lui donne, moins un
    ULONGLONG teinteA = 0;      // quand relire sa couleur, tant qu'elle semble être la première
    bool exacte = false;        // l'instant du choc est connu, et c'est bien son original
    bool ajoutee = false, rangee = false, revue = false;  // sa pose est au début de la piste ; rangée par modèle ; vérifiée
    int refus = 0;              // labo : pourquoi l'original n'a pas été retenu
    int hote = -1;              // la piste du véhicule où il était rangé
    uint32_t hoteId = 0;        // et ce qu'en dit la prise ; hoteSu : elle le dit
    bool hoteSu = false;
    int tete = -1;              // le jeu l'avait remis à sa place, et on l'a retouché : la première fois
    std::vector<int> reprises;  // et, sur celle-ci, les suivantes dans l'ordre
    int couche = 0;             // la piste ajoutée qui l'a touché ; 0 : le clip
    int joue = -1;              // la piste dont cet original tient lui-même le rôle (voir jouerOriginal)
    std::vector<squelette::Os> osAvant;  // et ses os d'avant
    int suivante = -1;          // le clip et une piste ont touché le même : la suivante, en rond (voir jumeler)
    bool eclatee = false;       // il a éclaté en plusieurs débris : sa piste le montre entier jusque-là (eclater)
    bool entiere = false, prise = false, arretee = false;  // pendant l'ajout d'une piste : vu intact ; touché avant que le clip ne le fasse ; sans choc
};

constexpr uint64_t ARME_RANGEE = 0xAF1C624C4834319E;
/// Ce qui se lance : grenade aveuglante, grenade, cocktail Molotov, bombe collante. Tout est dans leur modèle, sans accessoire.
inline bool seLance(uint32_t arme) { return arme == 0x82ACE2D4 || arme == 0xC24E18BF || arme == 0x517AB3F0 || arme == 0x25EAE03C; }
constexpr uint32_t PISTOLET_ES9 = 0x362C337E, MAINS_NUES = 0x5595784F;  // l'arme de ce modèle ; et aucune

constexpr uint32_t DEFAULT_SCRIPTED_CAMERA = 0x019286A9;
inline bool g_oublieux = false;  // essai : comme si le jeu avait redémarré depuis la prise
inline int g_desarmes = 0;  // les armes que le jeu avait données de lui-même
inline int g_motifs[3]{};
inline long g_pertes[2][2]{};  // labo : retirés par le jeu, de près et de loin, hors de l'image et dedans
inline long g_otes = 0;  // labo : ceux que l'on a retirés pour faire de la place
inline int g_piecesUn = 0, g_piecesManque = 0, g_piecesTrop = 0, g_piecesVoulues = 0, g_piecesMs = 0;  // les passants habillés pièce par pièce
/// Une affaire rangée dans un véhicule : gobelet, mallette d'un coffre, chargement. Le jeu en met une pareille dans la copie du véhicule.
struct Bagage {
    uint64_t identifiant = 0;
    int hote = -1;
    std::vector<int> pistes;    // chaque fois qu'elle a bougé, dans l'ordre
    bool sortie = false;        // la dernière fois, elle en est tombée
    // pendant la relecture : celle du jeu
    uint8_t* e = nullptr;
    Entite x, vehicule;
    bool cachee = false;
};
struct Prise {
    std::string nom;
    int version = 0;
    int auteur = 0;             // la version de ViceCut qui l'a faite (versionDe) ; 0 : d'avant qu'on ne la garde
    bool regards = false;       // elle dit dès le premier regard qui a les mains vides (Piste::regarde)
    bool memeJeu = false;       // faite depuis le lancement du jeu : ses entités et ses tenues peuvent encore exister
    std::vector<uint8_t> o;
    float duree = 0;
    std::vector<float> images;
    std::unordered_map<int, std::vector<float>> imagesDe;      // celles de chaque piste ajoutée, tournée à une autre cadence
    const std::vector<float>& cadence(int couche) const { const auto i = imagesDe.find(couche); return i == imagesDe.end() ? images : i->second; }
    std::vector<Piste> pistes;
    std::vector<Camera> cams;
    std::vector<MondeCle> monde;
    std::vector<vent::Cle> vent;                                // depuis la 0.5.5
    std::unordered_map<uint32_t, int> parId;
    std::vector<Racine> racines;
    std::vector<Bagage> bagages;
    std::vector<std::pair<float, uint32_t>> fumees;             // l'instant, et où est le bloc dans `o`
    /// D'elles, un effet de roue du moment où il commence à celui où il cesse : la voiture, puis l'instant et le bloc de chaque image.
    struct Roue { int piste = 0; std::vector<std::pair<float, uint32_t>> blocs; vfx::Vie vie; };
    std::vector<Roue> roues;
    std::vector<vfx::Effet> particules;                         // tous les effets, depuis la 1.33
    std::unordered_map<uint32_t, size_t> parEffet;              // pendant la lecture du fichier : où est chacun
    bool avecEffets = false;                                    // cette prise les garde tous, même si elle n'en a pas
    bool avecDouilles = false;                                  // … et ses douilles aussi (0.5.4)
    bool avecFlammes = false;                                   // … et la flamme de ses coups de feu (0.6.1)
    void marquer(uint8_t m) { if (m == 3) avecGestes = true; else avecDouilles = true, avecFlammes |= m >= 2; }
    bool avecGestes = false;                                    // … et ceux d'un geste, posés dans le décor (après la 0.6.1)
    std::vector<float> tracesT;                                // les traces de pneus, dans l'ordre, et l'instant de chacune
    std::vector<pneus::BlocTrace> traces;
    std::vector<uint8_t> tracesDe;                             // de quelle couche est chacune ; vide : toutes du clip
    std::vector<std::pair<float, tirs::BlocTir>> tirs;          // les coups de feu, dans l'ordre
    struct Impact { float t; uint32_t id, ou; int couche; };     // 0 : le décor
    std::vector<Impact> impacts;                                // les marques dans le sol, les murs et les objets, dans l'ordre
    struct Buisson { float p[3]; std::vector<std::pair<float, float>> etats; };  // une plante touchée, et ce qu'il en reste à chaque instant (bushes.h)
    std::vector<Buisson> buissons;
    std::unordered_map<uint64_t, float> portes;                 // les portes du clip, comme il les a trouvées (doors.h)
    /// Ce qui a pu abîmer une plante à cet endroit, pour les prises d'avant la 0.5.4, qui ne le notaient pas ; négatif : rien.
    bool avecBuissons = false;
    void abimer(const float* p, float t, float reste) {
        auto it = std::find_if(buissons.begin(), buissons.end(), [&](const Buisson& b) { return decor::carre(b.p, p) < 0.2f * 0.2f; });
        if (it == buissons.end()) buissons.push_back({{p[0], p[1], p[2]}, {}}), it = buissons.end() - 1;
        it->etats.push_back({t, reste});
    }
    std::unordered_map<uint64_t, bris::Etats> bris;             // ce qui a cassé sur place dans un objet de la carte (breakage.h)
    struct Dit { uint64_t identifiant; float p[3], deja; };     // DEJA : quand la prise l'a vu pour la première fois, déjà cassé
    std::vector<Dit> brisDits;                                  // pendant la lecture du fichier : où est chacun
    bool avecBris = false;
    struct Rameau { float p[3]; std::vector<std::pair<float, uint32_t>> poses; };  // les branches d'une plante que l'on écarte : l'instant, et où dans O
    std::vector<Rameau> rameaux;
    void plier(const float* p, float t, uint32_t ou) {
        auto it = std::find_if(rameaux.rbegin(), rameaux.rend(), [&](const Rameau& b) { return decor::carre(b.p, p) < 0.2f * 0.2f; });
        if (it == rameaux.rend()) return rameaux.push_back({{p[0], p[1], p[2]}, {{t, ou}}});
        it->poses.push_back({t, ou});
    }
    bool avecImpacts = false;                                   // cette prise les garde toutes, même si elle n'en a pas
    std::unordered_map<uint16_t, uint32_t> dessins;
    // Pour y ajouter une piste (added_track.h) : le joueur reste libre, de DE à JUSQUA.
    bool tournage = false;
    float de = 0, jusqua = 1e9f;
    int voiture = -1;           // on lui donne le même véhicule que cette piste ; -1 : il garde le sien
    struct Couche { std::string nom; float a = 0, de = 0, fin = 0; int n = 0; std::vector<Camera> cams; };
    std::vector<paroles::Phrase> phrases;  // ce qui se dit pendant la prise, et la bouche de qui le dit
    std::vector<Couche> couches;  // les pistes ajoutées qu'on y a mêlées, avec la caméra de leur enregistrement
    int restes = 0, inventes = 0;  // conducteurs que le jeu avait retirés trop tôt, ou jamais créés (conduire)
    int descentes = 0;          // combien ont quitté leur siège avant que le jeu ne le dise
    std::vector<std::pair<int, Arrache>> laisses;  // les morceaux encore par terre d'une voiture réparée depuis (laisserLesVieux)
    mutable int recolles = 0;   // combien de morceaux arrachés ont retrouvé leur coque (recoller)
    int numero = 0;             // celui que la page a donné à cette ouverture ; tout ce qu'on lui dit de la lecture le porte
};

// ---------------------------------------------------------------- lecture du fichier (hors du fil du jeu)
template <class T>
bool prendre(const uint8_t* d, size_t n, size_t& i, T& v) {
    if (i + sizeof(T) > n) return false;
    memcpy(&v, d + i, sizeof(T)), i += sizeof(T);
    return true;
}
inline bool plusRecentQueLeJeu(const FILETIME& f) {
    FILETIME c, a, b, u;
    return GetProcessTimes(GetCurrentProcess(), &c, &a, &b, &u) && CompareFileTime(&f, &c) > 0;
}
inline std::vector<uint8_t> toutLire(const std::wstring& chemin, FILETIME* cree = nullptr) {
    std::vector<uint8_t> o;
    HANDLE h = CreateFileW(chemin.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (h == INVALID_HANDLE_VALUE) return o;
    LARGE_INTEGER t{};
    GetFileSizeEx(h, &t);
    if (cree) GetFileTime(h, nullptr, nullptr, cree);
    if (t.QuadPart > 0 && t.QuadPart < (3ll << 30)) {
        o.resize(size_t(t.QuadPart));
        size_t fait = 0;
        for (DWORD n = 0; fait < o.size(); fait += n)
            if (!ReadFile(h, o.data() + fait, DWORD(std::min<size_t>(o.size() - fait, 64u << 20)), &n, nullptr) || !n) break;
        o.resize(fait);
    }
    CloseHandle(h);
    return o;
}

/// Quand il change d'arme, le jeu donne déjà le nom de la suivante alors que l'objet est encore celui d'avant : un cocktail Molotov s'est
/// appelé pistolet pendant sa dernière demi-seconde, et la relecture mettait un pistolet en main. Le nom porté le plus longtemps est le bon.
/// Un nom ne vaut que tant que l'objet est en main : une fois dans le dos, l'arme gardait celui de la suivante, dit pendant la dernière demi-seconde. L'AK-47 des
/// deux premières minutes s'est appelé revolver parce qu'il est resté dans le dos jusqu'à la fin.
inline void nommer(Prise& P) {
    std::unordered_map<int, std::vector<float>> dits;  // porteur -> quand il a changé d'arme, ou vidé ses mains
    for (size_t i = 0; i < P.pistes.size(); i++) {
        const Piste& p = P.pistes[i];
        if (p.porteurArme >= 0) for (const auto& n : p.nomsArme) dits[p.porteurArme].push_back(n.first);
        for (float t : p.mainsVides) dits[int(i)].push_back(t);
    }
    for (auto& [i, l] : dits) std::sort(l.begin(), l.end());
    for (Piste& p : P.pistes) {
        if (p.nomsArme.empty()) continue;
        const float fin = std::min(p.fin, P.duree);
        const std::vector<float>& l = dits[p.porteurArme];
        std::unordered_map<uint32_t, float> dure;
        float mieux = -1;
        for (const auto& [t, nom] : p.nomsArme) {
            const auto suivant = std::upper_bound(l.begin(), l.end(), t);
            const float d = dure[nom] += std::max(0.f, (suivant == l.end() ? fin : std::min(fin, *suivant)) - t);
            if (d > mieux) mieux = d, p.arme = nom;
        }
    }
    for (Piste& p : P.pistes)
        if (p.genre == prise::Objet && p.arme && p.porteurArme >= 0)
            if (Piste& q = P.pistes[size_t(p.porteurArme)]; !q.arme && !seLance(p.arme)) q.arme = p.arme;
    // Une bouteille passe d'une main à l'autre, puis s'envole. Celle que le jeu met en main suit son animation à lui, pas la nôtre : elle flottait à trente
    // centimètres des doigts. Elle est donc rejouée comme n'importe quel objet, à la place exacte qu'elle avait.
    for (Piste& p : P.pistes) if (p.genre == prise::Objet && seLance(p.arme)) p.lancee = p.arme, p.arme = 0;
}

/// Ce que chacun a en main, au fil du clip. L'arme rangée reste un objet de la prise, dans le dos ou à la ceinture : les demander toutes en main à la fois faisait
/// alterner deux pistolets. Jusqu'à la 0.6.0, la prise ne disait pas quand il reprenait une arme déjà nommée : ses coups de feu, eux, le disent.
inline void manier(Prise& P) {
    std::unordered_map<int, std::vector<int>> siennes;
    for (size_t i = 0; i < P.pistes.size(); i++) {
        Piste& p = P.pistes[i];
        p.enMain.clear();
        for (float t : p.mainsVides) p.enMain.push_back({t, -1});
        if (p.genre == prise::Objet && p.porteurArme >= 0) siennes[p.porteurArme].push_back(int(i));
    }
    for (auto& [qui, l] : siennes) for (int i : l) for (const auto& n : P.pistes[size_t(i)].nomsArme) P.pistes[size_t(qui)].enMain.push_back({n.first, i});
    for (const auto& [t, b] : P.tirs) {
        const auto q = P.parId.find(b.id);
        const auto l = q == P.parId.end() ? siennes.end() : siennes.find(int(q->second));
        if (l == siennes.end()) continue;
        for (int i : l->second) if (const Piste& p = P.pistes[size_t(i)]; p.arme == b.arme && t >= p.debut && t < p.fin) { P.pistes[size_t(l->first)].enMain.push_back({t, i}); break; }
    }
    for (Piste& p : P.pistes) {
        std::stable_sort(p.enMain.begin(), p.enMain.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        if (!p.regarde) continue;
        for (const auto& [t, arme] : p.annoncees) {  // la même, suivie ensuite : il la tenait déjà
            const auto vide = std::find(p.enMain.begin(), p.enMain.end(), std::pair<float, int>{t, -1});
            if (vide == p.enMain.end() || vide + 1 == p.enMain.end() || (vide + 1)->second < 0) continue;
            const auto& noms = P.pistes[size_t((vide + 1)->second)].nomsArme;
            if (std::any_of(noms.begin(), noms.end(), [&](const auto& n) { return n.second == arme; })) vide->second = (vide + 1)->second;
        }
    }
}
/// L'objet que Q a en main à l'instant T ; -1 : rien. Celui qu'il tenait n'est plus là : le précédent qui l'est encore.
inline int tenue(const Prise& P, const Piste& q, float t) {
    const auto la = [&](int i) { return i >= 0 && t >= P.pistes[size_t(i)].debut - 0.001f && t < P.pistes[size_t(i)].fin; };
    const auto apres = std::upper_bound(q.enMain.begin(), q.enMain.end(), t, [](float x, const auto& c) { return x < c.first; });
    bool vide = false;
    for (auto it = apres; it != q.enMain.begin() && !vide;) {
        vide = (--it)->second < 0;
        if (la(it->second)) return it->second;
    }
    // Avant le premier regard, il tenait déjà ce qu'on y a vu : au début d'une prise, son tour vient parfois une seconde après.
    if (q.regarde && apres == q.enMain.begin()) return apres != q.enMain.end() && la(apres->second) ? apres->second : -1;
    // Celle qu'il sort n'est nommée qu'au regard suivant. Née depuis celui d'avant, elle est née dans sa main ; plus vieille, il ne l'a pas encore ramassée.
    if (q.regarde) {
        if (apres == q.enMain.end() || !la(apres->second) || apres->first >= t + 2.5f) return -1;
        const Piste& p = P.pistes[size_t(apres->second)];
        return std::min(p.debut, p.vue) > (apres - 1)->first + 0.001f ? apres->second : -1;  // une piste coupée commence plus tard, mais il l'avait vue avant
    }
    if (vide) return -1;
    // Avant qu'il ne la nomme, une demi-seconde passe : celle qu'il va tenir.
    for (auto it = apres; it != q.enMain.end() && it->first < t + 0.6f; ++it) if (la(it->second)) return it->second;
    return -1;
}

/// Ses taches n'ont été notées que toutes les demi-secondes, mais chacune dit depuis quand elle est là : elle revient à l'instant de l'impact, pas en paquet.
inline void saigner(Piste& p) {
    using allure::TACHE;
    if (p.taches.empty() || p.taches.size() > 400) return;
    auto numero = [](const uint8_t* t) { uint32_t n; memcpy(&n, t + 0x60, 4); return n; };
    // Deux au même point exact (une plaie et son auréole) : en les reposant, le jeu n'en gardait qu'une. Deux millimètres suffisent.
    for (auto& [t, la] : p.taches)
        for (size_t k = 0; k + TACHE <= la.size(); k += TACHE) {
            int avant = 0;
            for (size_t j = 0; j < k; j += TACHE) avant += !memcmp(&la[j] + 4, &la[k] + 4, 8);
            float x;
            memcpy(&x, &la[k], 4), x += 0.002f * float(avant), memcpy(&la[k], &x, 4);
        }
    p.heureSang = allure::heure(p.taches[0].second) - p.taches[0].first;
    for (const auto& [t, la] : p.taches) if (!la.empty()) { p.heureSang = allure::heure(la) - t; break; }
    std::vector<std::pair<float, allure::Taches>> tout;
    const allure::Taches rien;
    size_t octets = 0;
    for (size_t r = 0; r < p.taches.size(); r++) {
        const auto& [t, la] = p.taches[r];
        const allure::Taches& vieilles = r ? p.taches[r - 1].second : rien;
        std::vector<std::pair<float, size_t>> neuves;
        for (size_t k = 0; k + TACHE <= la.size(); k += TACHE) {
            bool connue = false;
            for (size_t j = 0; j + TACHE <= vieilles.size() && !connue; j += TACHE) connue = numero(&vieilles[j]) == numero(&la[k]);
            if (connue) continue;
            const float age = allure::age(&la[k]);
            // La toute première fois, il pouvait déjà saigner avant qu'on le voie.
            if (age > 0.02f && age < 3) neuves.push_back({std::max(t - age, r ? p.taches[r - 1].first + 0.01f : p.debut), k});
        }
        std::sort(neuves.begin(), neuves.end());
        allure::Taches v = vieilles;
        for (size_t k = 0; k < neuves.size() && octets < 48u << 20; k++) {
            v.insert(v.end(), la.begin() + ptrdiff_t(neuves[k].second), la.begin() + ptrdiff_t(neuves[k].second + TACHE));
            if (k + 1 < neuves.size() && neuves[k + 1].first < neuves[k].first + 0.02f) continue;
            octets += v.size();
            tout.push_back({neuves[k].first, v});
        }
        tout.push_back({t, la});
    }
    p.taches = std::move(tout);
}
/// Une arme lâchée : son porteur est mort, ou elle ne bouge plus alors qu'il bouge encore. L'objet que le jeu met en main restait pourtant dans la main du mort,
/// et une seule arme par personne y venait : la deuxième était une ébauche en gros blocs. Depuis cet instant c'est un objet à part, entier,
/// à la place exacte de la prise.
inline void placeEn(const Piste& p, float x, Vec& o, Vec& r);
inline float d2(const Vec& a, const Vec& b);
inline void lacher(Prise& P) {
    const size_t n = P.pistes.size();
    uint32_t neuf = 0;
    for (const auto& [id, i] : P.parId) neuf = std::max(neuf, id);
    std::unordered_map<uint64_t, uint32_t> noms;
    for (const Piste& p : P.pistes) if (p.genre == prise::Objet && p.arme && p.porteurArme >= 0) noms[p.modele] = p.arme;
    for (size_t i = 0; i < n; i++) {
        Piste& p = P.pistes[i];
        if (p.genre != prise::Objet || p.ecartee || p.cles.empty() || p.lancee) continue;
        if (!p.arme) {  // tombée sans que la prise dise son nom : une autre du même modèle l'a
            if (const auto q = noms.find(p.modele); q != noms.end() && p.porteur < 0 && !p.morceau) {
                p.lancee = q->second;
                int qui = -1;
                float mieux = 1.3f * 1.3f;
                for (size_t k = 0; k < n; k++) {
                    const Piste& c = P.pistes[k];
                    if (c.genre != prise::Ped || c.joueur || c.cles.empty() || p.debut < c.debut + 0.2f || p.debut > c.fin) continue;
                    Vec w, u;
                    placeEn(c, p.debut, w, u);
                    if (const float d = d2(w, vec(p.cles.front().p)); d < mieux) mieux = d, qui = int(k);
                }
                if (qui >= 0) P.pistes[size_t(qui)].laches.push_back({p.modele, p.debut}), p.chez = P.pistes[size_t(qui)].modele;
            }
            continue;
        }
        if (p.porteurArme < 0 || P.pistes[size_t(p.porteurArme)].joueur) continue;
        const Piste& q = P.pistes[size_t(p.porteurArme)];
        const float fin = std::min({p.fin, P.duree, q.fin});
        float t = p.cles.back().t + 0.3f;
        if (q.cles.empty() || q.cles.back().t < t + 0.5f) t = 1e9f;  // lui non plus ne bouge plus
        for (const auto& [x, e] : q.peds) if (e.mort) { t = std::min(t, std::max(x, p.debut)); break; }
        if (t > fin - 0.1f) continue;
        P.pistes[size_t(p.porteurArme)].laches.push_back({p.modele, t});
        Piste s = p;
        s.memeArme = p.memeArme >= 0 ? p.memeArme : int(i);
        s.id = ++neuf, s.lancee = p.arme, s.arme = 0, s.porteurArme = -1, s.nomsArme.clear(), s.racine = -1, s.debut = s.vue = t;
        Vec o, r;
        placeEn(p, t, o, r);
        std::erase_if(s.cles, [&](const Cle& c) { return c.t <= t; });
        s.cles.insert(s.cles.begin(), Cle{t, {o.x, o.y, o.z}, {r.x, r.y, r.z}}), s.ajoutees = 0;
        p.fin = t;
        P.parId[s.id] = int(P.pistes.size()), P.pistes.push_back(std::move(s));  // P et Q ne valent plus rien après
    }
}
/// Les chargeurs : nés contre l'arme de celui qui recharge. Le modèle d'un vrai ne va qu'avec une arme, et l'un d'eux au moins naît là où elle le porte. Faits
/// d'après leur seul modèle, ils sont noirs.
constexpr uint64_t CARTOUCHE = 0xAB51288FCABF6BF8;  // de calibre 12
inline int chargeurs(Prise& P) {
    struct Vu { uint32_t arme = 0; bool ailleurs = false; float pres = 1; std::vector<float> nes; bool traine = false; };
    std::map<uint64_t, Vu> vus;
    std::vector<int> armes;
    for (size_t k = 0; k < P.pistes.size(); k++) if (const Piste& a = P.pistes[k]; a.genre == prise::Objet && a.arme && a.porteurArme >= 0 && !a.cles.empty()) armes.push_back(int(k));
    const auto candidat = [](const Piste& p) { return p.genre == prise::Objet && !p.ecartee && !p.arme && !p.lancee && !p.morceau && p.racine < 0 && uint32_t(p.modele) != LED && p.eclatDe < 0 && p.chapeauDe < 0 && p.chapeauComme < 0 && !p.cles.empty(); };
    const auto contre = [&](const Piste& p, float& mieux) {  // l'arme tenue la plus proche de lui quand il naît
        int la = -1;
        for (const int k : armes) {
            const Piste& a = P.pistes[size_t(k)];
            if (p.modele == a.modele || p.debut < a.debut || p.debut >= a.fin || tenue(P, P.pistes[size_t(a.porteurArme)], p.debut) != k) continue;
            Vec w, u;
            placeEn(a, p.debut, w, u);
            if (const float d = d2(w, vec(p.cles.front().p)); d < mieux) mieux = d, la = k;
        }
        return la;
    };
    for (const Piste& p : P.pistes) {
        if (!candidat(p) || p.debut <= 0.3f) continue;
        float mieux = 0.6f * 0.6f;
        const int la = contre(p, mieux);
        if (la < 0) continue;
        const uint32_t arme = P.pistes[size_t(la)].arme;
        Vu& v = vus[p.modele];
        v.ailleurs |= v.arme && v.arme != arme, v.arme = arme, v.pres = std::min(v.pres, mieux);
        v.nes.push_back(p.debut), v.traine |= p.fin - p.debut > 4;
    }
    // Un fusil à pompe se charge cartouche par cartouche : aucune ne traîne par terre, et la première naît seule. Pris pour un chargeur, chacune montrait son garde-main.
    const auto cartouche = [&](uint64_t modele, const Vu& v) {
        if (modele == CARTOUCHE) return true;
        return !v.traine && v.nes.size() >= 3 && std::any_of(v.nes.begin(), v.nes.end(), [&](float t) { return std::count_if(v.nes.begin(), v.nes.end(), [&](float x) { return std::fabs(x - t) < 1; }) < 2; });
    };
    int n = 0;
    for (Piste& p : P.pistes)
        if (const auto v = candidat(p) ? vus.find(p.modele) : vus.end(); v != vus.end() && !v->second.ailleurs && v->second.pres < 0.15f * 0.15f && !cartouche(p.modele, v->second)) p.chargeurDe = v->second.arme, n++;
    // Une recharge en fait naître deux à moins d'une seconde : l'ancien quitte l'arme, le neuf y rentre et disparaît. Entre les deux l'arme est vide. L'ancien est
    // celui qui traîne par terre ; rangé dans une poche, il ne dure pas plus que l'autre, et c'est le plus près de l'arme à sa naissance.
    struct Ne { const Piste* p; int arme; float d; };
    std::vector<Ne> nes;
    for (Piste& p : P.pistes)
        if (p.chargeurDe && p.debut > 0.3f) {
            float d = 0.6f * 0.6f;
            if (const int k = contre(p, d); k >= 0) nes.push_back({&p, k, d}), p.chez = P.pistes[size_t(k)].chez;
        }
    for (size_t i = 0; i < nes.size(); i++)
        for (size_t j = i + 1; j < nes.size(); j++) {
            const Ne *a = &nes[i], *b = &nes[j];
            if (a->arme != b->arme || std::fabs(a->p->debut - b->p->debut) > 1) continue;
            const bool traineA = a->p->fin - a->p->debut > 4, traineB = b->p->fin - b->p->debut > 4;
            if (traineA && traineB) continue;
            if (traineA != traineB ? traineB : b->d < a->d) std::swap(a, b);
            if (b->p->fin > a->p->debut) P.pistes[size_t(a->arme)].vides.push_back({a->p->debut, b->p->fin});
        }
    return n;
}
/// Une arme ramassée sur quelqu'un reste pour le jeu le même objet. Donnée pour tout le clip à celui qui la prend en dernier, il l'avait dans le dos bien avant, et
/// l'autre gardait les mains vides : chacun a donc sa piste. Les nouvelles vont à la fin, les films désignent les autres par leur rang.
inline int passer(Prise& P) {
    const size_t n = P.pistes.size();
    uint32_t neuf = 0;
    int combien = 0;
    for (const auto& [id, i] : P.parId) neuf = std::max(neuf, id);
    for (size_t i = 0; i < n; i++) {
        const auto l = std::move(P.pistes[i].porteurs);
        P.pistes[i].porteurs.clear();
        size_t ici = i;
        for (size_t k = 1; k < l.size(); k++) {
            const float t = l[k].first;
            if (P.pistes[ici].cles.empty() || t <= P.pistes[ici].debut || t >= P.pistes[ici].fin) continue;
            Piste s = P.pistes[ici];
            Vec o, r;
            placeEn(s, t, o, r);
            s.id = ++neuf, s.debut = s.vue = t, s.racine = -1, s.porteurArme = l[k].second, s.ajoutees = 0, s.memeArme = int(i);
            std::erase_if(s.cles, [&](const Cle& c) { return c.t <= t; });
            s.cles.insert(s.cles.begin(), Cle{t, {o.x, o.y, o.z}, {r.x, r.y, r.z}});
            std::erase_if(s.nomsArme, [&](const auto& x) { return x.first < t; });
            if (!s.nomsArme.empty()) s.arme = s.nomsArme.back().second;
            Piste& p = P.pistes[ici];
            p.fin = t, p.porteurArme = l[k - 1].second;
            std::erase_if(p.cles, [&](const Cle& c) { return c.t > t; });
            std::erase_if(p.nomsArme, [&](const auto& x) { return x.first >= t; });
            if (!p.nomsArme.empty()) p.arme = p.nomsArme.back().second;
            for (vfx::Effet& e : P.particules) if (e.porteur == int(ici) && e.nait >= t) e.porteur = int(P.pistes.size());
            ici = P.pistes.size(), P.parId[s.id] = int(ici), P.pistes.push_back(std::move(s)), combien++;
        }
    }
    return combien;
}
/// Un rocher qu'une voiture emporte finit par disparaître, et le jeu remet celui de la carte : la prise le découvre alors comme un autre objet, déjà là. Son
/// passé allait jusqu'avant le choc, et l'on voyait deux rochers. C'est celui de la carte, qui revient de lui-même.
inline int revenus(Prise& P) {
    std::unordered_map<uint64_t, std::vector<int>> par;
    const auto utile = [](const Piste& p) { return p.genre == prise::Objet && !p.ecartee && !p.arme && !p.lancee && !p.morceau && p.porteur < 0 && p.eclatDe < 0 && p.chapeauDe < 0 && !p.cles.empty(); };
    for (size_t i = 0; i < P.pistes.size(); i++) if (utile(P.pistes[i])) par[P.pistes[i].modele].push_back(int(i));
    const auto bouge = [&](const Piste& p, float combien) { return std::any_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return decor::carre(c.p, p.cles.front().p) > combien * combien; }); };
    int combien = 0;
    for (auto& [modele, l] : par) {
        if (l.size() < 2) continue;
        for (const int b : l) {
            Piste& p = P.pistes[size_t(b)];
            if (p.vue <= 0.3f || (p.racine >= 0 && P.racines[size_t(p.racine)].identifiant)) continue;
            if (std::none_of(l.begin(), l.end(), [&](int a) {
                    const Piste& q = P.pistes[size_t(a)];
                    return a != b && q.vue < p.vue - 0.3f && q.fin <= p.vue + 0.1f && decor::carre(q.cles.front().p, p.cles.front().p) < 0.15f * 0.15f && bouge(q, 0.3f);
                })) continue;
            if (p.racine >= 0) {
                Racine& r = P.racines[size_t(p.racine)];
                r.piste = -1, r.t = 1e9f, r.rangee = true, p.racine = -1;
            }
            if (!bouge(p, 0.05f)) p.ecartee = true;
            combien++;
        }
    }
    return combien;
}
/// Une casquette tombée. Refaite d'après son seul modèle, elle était blanche et lisse, et la vraie restait sur la tête. Une petite pièce que quelqu'un
/// ne porte plus jamais, et un objet né à côté de lui au même moment : c'est elle.
/// Trois policiers perdent leur casquette et leurs lunettes dans la même explosion, au milieu des bouts de leur voiture : le plus proche ne suffit pas. La même
/// pièce donne presque toujours le même objet : ce que chacune donne le plus souvent dans la prise dit lequel est le sien, et ce qui reste va au plus proche.
inline void chapeaux(Prise& P) {
    struct Perte { int ped; uint32_t marque; float t; };
    struct Paire { int perte, objet; float note; bool pres; };
    std::vector<Perte> pertes;
    std::unordered_set<uint64_t> autos;
    for (size_t i = 0; i < P.pistes.size(); i++) {
        Piste& p = P.pistes[i];
        if (p.genre == prise::Voiture) autos.insert(p.modele);
        if (p.genre != prise::Ped || p.joueur || p.formes.size() < 2 || p.cles.empty()) continue;
        struct Vu { uint32_t marque; int os; float dernier; };
        std::vector<Vu> vus;
        float dernier = -1;
        for (const RefPose& r : p.poses) {
            if (r.forme < 0 || p.formes[size_t(r.forme)].size() < 4) continue;  // de loin, le corps seul
            dernier = r.t;
            for (const auto& q : p.formes[size_t(r.forme)]) {
                const auto it = std::find_if(vus.begin(), vus.end(), [&](const Vu& v) { return v.marque == q.marque; });
                if (it == vus.end()) vus.push_back({q.marque, q.os, r.t});
                else it->dernier = r.t;
            }
        }
        for (const Vu& v : vus) if (v.dernier <= dernier - 0.1f && v.os <= 20) pertes.push_back({int(i), v.marque, v.dernier});
    }
    if (pertes.empty()) return;
    std::vector<int> objets;
    for (size_t k = 0; k < P.pistes.size(); k++) {
        const Piste& o = P.pistes[k];
        if (o.genre == prise::Objet && !o.ecartee && !o.morceau && !o.arme && !o.lancee && o.chapeauDe < 0 && o.eclatDe < 0 && !o.cles.empty() && !autos.count(o.modele) && (o.racine < 0 || !P.racines[size_t(o.racine)].identifiant)) objets.push_back(int(k));
    }
    constexpr float TOT = 0.5f, TARD = 1, PRES = 1.8f, TRES_TARD = 3, LOIN = 4;  // plus tard ou plus loin : seulement si l'on sait déjà ce que donne cette pièce
    std::vector<Paire> paires;
    std::map<std::pair<uint32_t, uint64_t>, std::pair<int, float>> souvent;  // cette pièce, cet objet : combien de fois, et à quel point
    for (size_t i = 0; i < pertes.size(); i++) {
        std::map<uint64_t, float> ici;
        for (const int k : objets) {
            const Piste& o = P.pistes[size_t(k)];
            const float dt = o.debut - pertes[i].t;
            if (dt < -TOT || dt > TRES_TARD) continue;
            Vec w, u;
            placeEn(P.pistes[size_t(pertes[i].ped)], o.debut, w, u);
            // L'instant compte autant que la distance : une chose tombée une seconde après, plus près d'elle, passait pour la casquette de la caissière ; la
            // sienne volait, et elle en gardait une sur la tête.
            const float d = d2(w, vec(o.cles.front().p)), note = d + 6 * dt * dt;
            if (d >= LOIN * LOIN) continue;
            const bool pres = dt <= TARD && d < PRES * PRES;
            paires.push_back({int(i), k, note, pres});
            if (pres) if (const auto [it, neuf] = ici.try_emplace(o.modele, note); !neuf) it->second = std::min(it->second, note);
        }
        for (const auto& [m, note] : ici) { auto& x = souvent[{pertes[i].marque, m}]; x.first++, x.second += note; }
    }
    std::unordered_map<uint32_t, std::pair<uint64_t, int>> donne;  // ce que donne chaque pièce, et combien de fois on l'a vu
    for (const auto& [q, x] : souvent) {
        const auto it = donne.find(q.first);
        if (it == donne.end() || x.first > it->second.second || (x.first == it->second.second && x.second < souvent[{q.first, it->second.first}].second)) donne[q.first] = {q.second, x.first};
    }
    std::sort(paires.begin(), paires.end(), [](const Paire& a, const Paire& b) { return a.note < b.note; });
    std::vector<char> pris(pertes.size());
    for (int tour = 0; tour < 2; tour++)
        for (const Paire& x : paires) {
            const Perte& v = pertes[size_t(x.perte)];
            Piste& o = P.pistes[size_t(x.objet)];
            if (pris[size_t(x.perte)] || o.chapeauDe >= 0) continue;
            const auto it = donne.find(v.marque);
            const bool sien = it != donne.end() && it->second.first == o.modele, sur = it != donne.end() && it->second.second > 1;
            if (!tour ? !sien || !(x.pres || sur) : !x.pres) continue;
            pris[size_t(x.perte)] = 1, o.chapeauDe = v.ped;
            P.pistes[size_t(v.ped)].tombes.push_back({v.marque, o.debut, x.objet});
        }
    // La même casquette, tombée de quelqu'un que la prise n'a pas vu la perdre : elle a au moins les couleurs de celle d'un autre.
    for (const int k : objets) {
        Piste& o = P.pistes[size_t(k)];
        float mieux = 1e9f;
        if (o.chapeauDe < 0)
            for (const int j : objets)
                if (const Piste& q = P.pistes[size_t(j)]; q.chapeauDe >= 0 && q.modele == o.modele && std::fabs(q.debut - o.debut) < mieux) mieux = std::fabs(q.debut - o.debut), o.chapeauComme = q.chapeauDe;
    }
}
/// La sangle d'une arme est une pièce de la tenue : le jeu la met un tiers de seconde après l'arme dans le dos, et l'ôte quand il la reprend en main. Jusqu'à la 0.6.0,
/// la prise n'en voyait que la mise ; les os du corps, notés à chaque image, disent les deux.
constexpr struct { uint32_t piece, os; } SANGLES[]{{0xC23382AA, 0x11D35478}, {0xB991AF9E, 0x228CC603}};  // Jason, Lucia
inline void sangler(Prise& P) {
    using Tenue = std::vector<allure::Piece>;
    const auto moins = [](const Tenue& a, const Tenue& b) { return allure::Habilleur::manquent(a, b); };
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Ped || !(p.joueur || p.copie) || p.tenues.empty()) continue;
        std::vector<std::pair<float, int>> corps;
        for (const RefPose& r : p.poses)
            if (r.forme >= 0 && p.formes[size_t(r.forme)].size() >= 4 && (corps.empty() || corps.back().second != r.forme)) corps.push_back({r.t, r.forme});
        if (corps.size() < 2) continue;
        const auto a = [&](int forme, uint32_t marque) { const auto& f = p.formes[size_t(forme)]; return std::any_of(f.begin(), f.end(), [&](const auto& q) { return q.marque == marque; }); };
        std::vector<std::pair<uint32_t, allure::Piece>> liens;
        const auto lier = [&](uint32_t marque, const allure::Piece& q) {
            if (std::none_of(liens.begin(), liens.end(), [&](const auto& l) { return l.first == marque || l.second == q; })) liens.push_back({marque, q});
        };
        const auto portee = [&](uint32_t marque) { return std::any_of(corps.begin(), corps.end(), [&](const auto& c) { return a(c.second, marque); }); };
        // Partie sans que la prise le note : un vêtement, lui, change la tenue.
        const auto sansUnMot = [&](uint32_t marque) {
            for (size_t c = 1; c < corps.size(); c++)
                if (a(corps[c - 1].second, marque) && !a(corps[c].second, marque) && std::none_of(p.tenues.begin(), p.tenues.end(), [&](const auto& x) { return std::fabs(x.first - corps[c].first) < 0.3f; })) return true;
            return false;
        };
        for (const auto& [t, v] : p.tenues) for (const allure::Piece& q : v) for (const auto& [piece, os] : SANGLES) if (q.objet == piece && portee(os)) lier(os, q);
        for (size_t k = 1; k < p.tenues.size(); k++) {
            const Tenue neuves = moins(p.tenues[k].second, p.tenues[k - 1].second);
            if (neuves.size() != 1 || !moins(p.tenues[k - 1].second, p.tenues[k].second).empty()) continue;
            for (size_t c = 1; c < corps.size(); c++) {
                if (std::fabs(corps[c].first - p.tenues[k].first) > 0.15f) continue;
                std::vector<uint32_t> m;
                for (const auto& q : p.formes[size_t(corps[c].second)]) if (!a(corps[c - 1].second, q.marque)) m.push_back(q.marque);
                if (m.size() == 1 && sansUnMot(m[0])) lier(m[0], neuves[0]);
            }
        }
        if (liens.empty()) continue;
        std::vector<float> quand;
        for (const auto& c : p.tenues) quand.push_back(c.first);
        for (const auto& c : corps) if (c.first > quand.front()) quand.push_back(c.first);
        std::sort(quand.begin(), quand.end());
        std::vector<std::pair<float, Tenue>> suite;
        for (float t : quand) {
            const Tenue* v = &p.tenues.front().second;
            for (const auto& c : p.tenues) if (c.first <= t) v = &c.second;
            int forme = corps.front().second;
            for (const auto& c : corps) if (c.first <= t) forme = c.second;
            Tenue n = *v;
            for (const auto& [marque, q] : liens) {
                std::erase(n, q);
                if (a(forme, marque)) n.push_back(q);
            }
            if (suite.empty() || !moins(n, suite.back().second).empty() || !moins(suite.back().second, n).empty()) suite.push_back({t, std::move(n)});
        }
        p.tenues = std::move(suite);
        for (const auto& l : liens) p.sangles.push_back(l.second);
    }
}
/// Ce que quelqu'un perd en route. Pour le jeu, une tête emportée par une balle, une casquette et des lunettes qui tombent sont des pièces de sa tenue qui s'en vont,
/// et le moignon, une pièce de plus. La prise les avait toutes, mais la relecture ne remettait que la première tenue : le décapité gardait sa tête, et le policier sa
/// casquette en plus de celle qui roulait par terre.
/// La tenue n'est relue que de temps en temps, jusqu'à dix secondes après : l'instant exact est celui où l'objet naît par terre, ou celui où son corps change de forme.
inline void muer(Piste& p) {
    p.mues.clear();
    if (p.genre != prise::Ped || p.sansLot || p.tenues.size() < 2) return;
    std::vector<std::pair<float, uint32_t>> formes;  // les pièces qui s'en vont, d'après son corps
    int avant = -1;
    for (const RefPose& r : p.poses) {
        if (r.forme < 0 || p.formes[size_t(r.forme)].size() < 4 || r.forme == avant) continue;
        if (avant >= 0) {
            std::vector<uint32_t> la;
            for (const auto& q : p.formes[size_t(r.forme)]) la.push_back(q.marque);
            for (const auto& q : p.formes[size_t(avant)]) {
                const auto it = std::find(la.begin(), la.end(), q.marque);
                if (it != la.end()) la.erase(it); else formes.push_back({r.t, q.marque});
            }
        }
        avant = r.forme;
    }
    const std::vector<allure::Piece>& debut = p.tenues.front().second;
    const auto moins = [](const std::vector<allure::Piece>& a, const std::vector<allure::Piece>& b) {
        std::vector<allure::Piece> v;
        for (const allure::Piece& q : a) if (std::find(b.begin(), b.end(), q) == b.end()) v.push_back(q);
        return v;
    };
    float dernier = p.debut;
    for (size_t k = 1; k < p.tenues.size(); k++) {
        const auto &vieille = p.tenues[k - 1].second, &neuve = p.tenues[k].second;
        if (vieille.empty() || neuve.empty()) continue;
        const size_t partent = moins(vieille, neuve).size();
        if (!partent && moins(neuve, vieille).empty()) continue;  // la même, dans un autre ordre
        const float tk = p.tenues[k].first;
        std::vector<float> quand;
        for (const Piste::Tombe& x : p.tombes) if (x.t > dernier && x.t < tk + 0.2f) quand.push_back(x.t);
        if (quand.size() != partent) {
            quand.clear();
            for (const auto& [x, m] : formes) if (x > dernier && x < tk + 0.2f) quand.push_back(x);
        }
        std::sort(quand.begin(), quand.end());
        float t = tk;
        if (!quand.empty() && quand.size() == partent) t = std::min(tk, quand.front());
        else if (!quand.empty() && quand.back() > tk - 1.5f) t = std::min(tk, quand.back());
        t = std::max(t, dernier + 0.001f), dernier = t;
        p.mues.push_back({t, moins(debut, neuve), moins(neuve, debut)});
    }
}
inline void muer(Prise& P) {
    for (Piste& p : P.pistes) if (!p.joueur) muer(p);
}
/// La tenue de quelqu'un à cet instant.
inline std::vector<allure::Piece> tenueA(const Piste& p, float t) {
    std::vector<allure::Piece> v = p.tenues.front().second;
    const Piste::Mue* m = nullptr;
    for (const Piste::Mue& x : p.mues) if (x.t <= t) m = &x;
    if (!m) return v;
    std::erase_if(v, [&](const allure::Piece& q) { return std::find(m->sans.begin(), m->sans.end(), q) != m->sans.end(); });
    v.insert(v.end(), m->plus.begin(), m->plus.end());
    return v;
}
/// L'arme que le joueur porte rangée est un objet pour le jeu, qui ne la montre pas : refaite à part, elle flottait dans son
/// corps, en modèle grossier. Reconnue à ce qu'elle ne le quitte jamais.
inline void ecarter(Prise& P) {
    for (Piste& p : P.pistes) p.regarde = P.regards;
    nommer(P);
    const auto j = std::find_if(P.pistes.begin(), P.pistes.end(), [](const Piste& p) { return p.joueur && !p.cles.empty(); });
    auto ou = [](const Piste& p, float t) {
        auto it = std::upper_bound(p.cles.begin(), p.cles.end(), t, [](float x, const Cle& c) { return x < c.t; });
        return it == p.cles.begin() ? *it : *(it - 1);
    };
    for (Piste& p : P.pistes) {
        if (p.cles.empty()) { p.ecartee = true; continue; }
        if (p.genre != prise::Objet || p.modele != ARME_RANGEE || p.arme || p.lancee || j == P.pistes.end()) continue;
        const float fin = std::min(p.fin, P.duree);
        bool colle = true;
        for (int i = 0; i <= 16 && colle; i++) {
            const float t = p.debut + (fin - p.debut) * float(i) / 16;
            const Cle a = ou(p, t), b = ou(*j, t);
            colle = (a.p[0] - b.p[0]) * (a.p[0] - b.p[0]) + (a.p[1] - b.p[1]) * (a.p[1] - b.p[1]) + (a.p[2] - b.p[2]) * (a.p[2] - b.p[2]) < 1.6f * 1.6f;
        }
        // Depuis la version 7, seule une arme visible, donc en main, est dans la prise.
        if (colle && P.version >= 7) p.arme = PISTOLET_ES9, p.porteurArme = int(j - P.pistes.begin());
        else p.ecartee = colle;
    }
    // Un policier au volant a déjà son arme pour le jeu, qui ne la montre pas : relue, il conduisait pistolet au poing. Assis et sans tirer,
    // personne d'autre que le joueur n'a donc rien en main ; elle vient quand il descend.
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Objet || !p.arme || p.porteurArme < 0 || p.ecartee) continue;
        Piste& q = P.pistes[size_t(p.porteurArme)];
        if (q.joueur || std::any_of(P.tirs.begin(), P.tirs.end(), [&](const auto& x) { const auto i = P.parId.find(x.second.id); return i != P.parId.end() && int(i->second) == p.porteurArme && x.first >= p.debut - 1 && x.first <= p.fin + 1; })) continue;
        bool assis = false;
        float debout = p.fin;
        for (const auto& [t, e] : q.peds)
            if (t <= p.debut + 0.05f) assis = e.place >= -1;
            else if (e.place < -1) { debout = std::min(debout, t); break; }
        if (!assis) continue;
        if (debout >= std::min(p.fin, P.duree) - 0.05f) p.ecartee = true;
        else p.debut = debout;
    }
    // Le jeu met en main l'arme qu'on lui donne : à celui qui n'en sort aucune, on n'en donne pas ; à celui qui ne la sort que plus tard, on la donne rangée.
    for (size_t i = 0; i < P.pistes.size(); i++)
        if (Piste& q = P.pistes[i]; q.genre == prise::Ped && q.arme && !q.joueur) {
            bool une = false, retiree = false;
            float premiere = 1e9f, derniere = -1;
            for (const Piste& p : P.pistes)
                if (p.genre == prise::Objet && p.arme && p.porteurArme == int(i)) {
                    (p.ecartee ? retiree : une) = true;
                    if (!p.ecartee) premiere = std::min(premiere, p.debut), derniere = std::max(derniere, p.fin);
                }
            if (retiree && !une) q.arme = 0;
            else if (une) q.armeRangee = premiere > q.debut + 0.3f || derniere < std::min(q.fin, P.duree) - 0.3f;
        }
}

inline void porter(Prise& P);
inline void conduire(Prise& P);
inline void descendre(Prise& P);
inline void detacher(Prise& P);
inline void recoller(Prise& P);
inline int confier(Prise& P);
inline int retomber(Prise& P);
inline void entre(const Cle& a, const Cle& b, float x, Vec& o, Vec& r);
inline int sansEclairs(Prise& P, Piste& p);
inline void compterTours(const Prise& P, Piste& p);
inline void asseoir(const Prise& P);
inline int g_msRoues;  // labo : ce que compter leurs tours a pris

/// Un chargeur, une cigarette : tenu en main, il passait pour un objet immobile, et son premier geste pour une bousculade (prises
/// d'avant la 1.14). Il n'a pas d'identifiant et naît à hauteur de main d'un personnage, pas au sol.
inline bool sortiDeLaPoche(const Prise& P, const Piste& p, const Racine& q) {
    if (q.identifiant || p.cles.empty()) return false;
    for (const Piste& h : P.pistes) {
        if (h.genre != prise::Ped || h.cles.empty()) continue;
        auto it = std::upper_bound(h.cles.begin(), h.cles.end(), p.debut, [](float x, const Cle& c) { return x < c.t; });
        const Cle& c = it == h.cles.begin() ? *it : *(it - 1);
        const float x = c.p[0] - q.p[0], y = c.p[1] - q.p[1], z = q.p[2] - c.p[2];
        if (x * x + y * y < 1.2f * 1.2f && z > -0.35f && z < 1.2f) return true;
    }
    return false;
}

/// Quand un véhicule touche-t-il cet endroit, entre T0 et T1 ? L'instant où son pare-chocs y arrive, et à combien du milieu il passe.
/// Le jeu ne marque un poteau cassé qu'une demi-seconde plus tard : seul le passage de la voiture dit le choc.
inline std::pair<float, float> touche(const Prise& P, const float* o, float t0, float t1) {
    float mieux = 9, quand = 0;
    for (const Piste& a : P.pistes) {
        if (a.genre != prise::Voiture || a.cles.size() < 8) continue;
        float entree = -1;
        for (const Cle& c : a.cles) {
            if (c.t < t0) continue;
            if (c.t > t1) break;
            const float x = c.p[0] - o[0], y = c.p[1] - o[1], d = std::sqrt(x * x + y * y);
            if (d > 2.6f) entree = -1;
            else if (entree < 0) entree = c.t;
            if (d < mieux && std::fabs(c.p[2] - o[2]) < 3) mieux = d, quand = entree < 0 ? c.t : entree;
        }
    }
    return {quand, mieux};
}
/// Chaque affaire d'un véhicule bouge puis se rendort, et la prise en fait chaque fois un autre objet : ils se relaient, au lieu d'être tous là d'un bout à l'autre.
inline void bagager(Prise& P) {
    std::map<std::pair<int, uint64_t>, std::vector<int>> par;
    for (const Racine& q : P.racines) if (q.hote >= 0 && q.piste >= 0 && q.identifiant && !P.pistes[size_t(q.piste)].ecartee) par[{q.hote, q.identifiant}].push_back(q.piste);
    for (auto& [cle, l] : par) {
        std::sort(l.begin(), l.end(), [&](int a, int b) { return P.pistes[size_t(a)].bougeDe < P.pistes[size_t(b)].bougeDe; });
        l.erase(std::unique(l.begin(), l.end()), l.end());
        for (size_t k = 0; k < l.size(); k++) {
            Piste& p = P.pistes[size_t(l[k])];
            p.bagage = int(P.bagages.size());
            if (k + 1 < l.size()) p.fin = std::min(p.fin, P.pistes[size_t(l[k + 1])].bougeDe), p.bougeA = std::min(p.bougeA, p.fin);
            if (k) p.debut = std::max(p.debut, P.pistes[size_t(l[k - 1])].fin);
        }
        Bagage b;
        b.identifiant = cle.second, b.hote = cle.first, b.pistes = l;
        const Piste &p = P.pistes[size_t(l.back())], &v = P.pistes[size_t(b.hote)];
        const float t = std::min({p.bougeA, v.fin, P.duree}) - 0.02f;
        if (!p.cles.empty() && t > v.debut) {
            Vec o, r, w, u;
            placeEn(v, t, o, r), dedans(o, r, vec(p.cles.back().p), vec(p.cles.back().r), w, u);
            b.sortie = std::fabs(w.x) > 1.4f || std::fabs(w.y) > 5.5f || w.z < -0.6f;
        }
        P.bagages.push_back(std::move(b));
    }
}
/// Un objet de la rue que l'on renverse, que le jeu remet debout quand on s'éloigne, et que l'on renverse encore : la prise en fait deux objets, et chacun était là
/// depuis le début du clip. Le second n'existe qu'une fois le premier parti ; entre les deux, c'est celui de la rue.
inline int reprendreRacines(Prise& P) {
    std::unordered_map<uint64_t, std::vector<int>> par;
    for (size_t i = 0; i < P.racines.size(); i++)
        if (const Racine& q = P.racines[i]; q.identifiant && q.hote < 0 && q.piste >= 0 && std::fabs(q.t) < 1e8f && P.pistes[size_t(q.piste)].racine == int(i) && !P.pistes[size_t(q.piste)].ecartee) par[q.identifiant].push_back(int(i));
    int combien = 0;
    for (auto& [id, l] : par) {
        if (l.size() < 2) continue;
        std::stable_sort(l.begin(), l.end(), [&](int a, int b) { return P.racines[size_t(a)].t < P.racines[size_t(b)].t; });
        const Racine tete = P.racines[size_t(l[0])];
        int avant = l[0];
        for (size_t k = 1; k < l.size(); k++) {
            Racine& q = P.racines[size_t(l[k])];
            if (decor::carre(q.p, tete.p) > 0.5f * 0.5f) continue;
            Piste &p = P.pistes[size_t(q.piste)], &a = P.pistes[size_t(P.racines[size_t(avant)].piste)];
            if (a.fin > q.t) a.fin = std::max(a.debut, q.t);
            p.debut = std::max(p.debut, std::min(a.fin, q.t - 0.08f));
            q.tete = l[0], P.racines[size_t(l[0])].reprises.push_back(l[k]), avant = l[k], combien++;
        }
    }
    return combien;
}
/// L'original du poteau cassé est parfois lui-même dans la prise, immobile : sans cela il resterait debout après le choc.
/// Mais s'il s'y casse lui-même, os par os, c'est lui qu'il faut montrer : un de ses morceaux, découvert après et dit venir de lui, prenait sa place. Un tas de
/// palmes s'envolait d'un seul bloc, puis passait sous le sol avec ce morceau. Faux : cette racine-là ne sert plus.
inline bool unSeul(Prise& P, int racine) {
    Racine& elle = P.racines[size_t(racine)];
    const uint64_t id = elle.identifiant;
    if (!id) return true;
    const auto oublier = [](Racine& q) { q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.exacte = false, q.rangee = true; };
    if (elle.piste >= 0 && P.pistes[size_t(elle.piste)].arraches.empty())
        for (size_t i = 0; i < P.racines.size(); i++) {
            Racine& q = P.racines[i];
            if (int(i) == racine || q.identifiant != id || q.piste < 0 || q.piste == elle.piste) continue;
            const Piste& p = P.pistes[size_t(q.piste)];
            if (p.ecartee || p.poses.empty() || p.arraches.empty()) continue;
            Piste& bout = P.pistes[size_t(elle.piste)];
            q.t = std::min(q.t, elle.t);
            if (bout.poses.empty()) bout.ecartee = true;  // il n'en dit que la place, et sa copie serait l'objet entier
            bout.racine = -1, oublier(elle);
            return false;
        }
    for (size_t i = 0; i < P.racines.size(); i++) {
        Racine& q = P.racines[i];
        if (int(i) == racine || q.identifiant != id) continue;
        if (q.piste >= 0) P.pistes[size_t(q.piste)].ecartee = true, P.pistes[size_t(q.piste)].racine = -1;
        q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.rangee = true;
    }
    return true;
}

/// Un objet qui éclate (une pompe à essence) laisse plusieurs débris du même modèle, chacun n'étant qu'un bout de lui. On faisait tenir au
/// premier le rôle de l'objet encore debout : avant l'explosion, on ne voyait donc que ce bout ; et les débris suivants prenaient pour original la pompe d'à
/// côté, qui disparaissait aussi. Une piste montre l'objet entier jusqu'à l'instant où il éclate, et les débris n'existent qu'à partir de là.
/// Reconnu à trois choses : au moins deux débris nés en 0,6 s à moins de 2,5 m d'un objet immobile du même modèle, et le jeu a marqué un original de ce
/// modèle comme cassé à moins de 3 s de là. Rend combien d'objets ont éclaté.
inline int eclater(Prise& P) {
    struct Place { uint64_t identifiant, modele; float p[3], r[3]; int piste; };
    std::vector<Place> places;
    std::vector<std::pair<uint64_t, float>> casses;  // un original de ce modèle, marqué cassé à cet instant
    const auto utile = [&](const Piste& p) { return p.genre == prise::Objet && !p.ecartee && !p.arme && !p.morceau && p.porteur < 0 && !p.cles.empty(); };
    for (const Racine& q : P.racines) {
        if (!q.identifiant || q.piste < 0 || !utile(P.pistes[size_t(q.piste)])) continue;
        const Piste& p = P.pistes[size_t(q.piste)];
        if (q.exacte) casses.push_back({p.modele, q.t});
        const bool lui = !q.exacte && std::all_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return decor::carre(c.p, q.p) < 0.05f * 0.05f; });
        const auto it = std::find_if(places.begin(), places.end(), [&](const Place& x) { return x.identifiant == q.identifiant; });
        if (it != places.end()) { if (lui) it->piste = q.piste; continue; }
        places.push_back({q.identifiant, p.modele, {q.p[0], q.p[1], q.p[2]}, {q.r[0], q.r[1], q.r[2]}, lui ? q.piste : -1});
    }
    if (casses.empty()) return 0;
    std::vector<std::vector<int>> debris(places.size());
    for (size_t i = 0; i < P.pistes.size(); i++) {
        const Piste& p = P.pistes[i];
        if (!utile(p) || p.vue <= 0.3f) continue;
        if (p.racine >= 0 && P.racines[size_t(p.racine)].identifiant && !P.racines[size_t(p.racine)].exacte) continue;  // l'objet lui-même, que l'on pousse
        float mieux = 2.5f * 2.5f;
        int ou = -1;
        for (size_t k = 0; k < places.size(); k++)
            if (const float d = decor::carre(places[k].p, p.cles.front().p); places[k].modele == p.modele && d < mieux) mieux = d, ou = int(k);
        if (ou >= 0) debris[size_t(ou)].push_back(int(i));
    }
    const auto oublier = [&](int racine) {
        Racine& q = P.racines[size_t(racine)];
        if (q.piste >= 0) P.pistes[size_t(q.piste)].racine = -1;
        q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.exacte = false, q.rangee = true;
    };
    int combien = 0;
    for (size_t k = 0; k < places.size(); k++) {
        std::vector<int>& l = debris[k];
        std::sort(l.begin(), l.end(), [&](int a, int b) { return P.pistes[size_t(a)].vue < P.pistes[size_t(b)].vue; });
        // L'instant où il en naît le plus : un débris venu d'à côté a pu tomber là avant.
        size_t de = 0, n = 0;
        for (size_t a = 0; a < l.size(); a++) {
            size_t b = a;
            while (b < l.size() && P.pistes[size_t(l[b])].vue <= P.pistes[size_t(l[a])].vue + 0.6f) b++;
            if (b - a > n) de = a, n = b - a;
        }
        if (n < 2) continue;
        const Place& x = places[k];
        const float t = P.pistes[size_t(l[de])].vue;
        if (std::none_of(casses.begin(), casses.end(), [&](const auto& c) { return c.first == x.modele && std::fabs(c.second - t) < 3; })) continue;
        int qui = x.piste;
        if (qui >= 0 && P.pistes[size_t(qui)].vue >= t) qui = -1;
        if (qui < 0) {  // la prise ne le connaît que par ses débris
            Piste p;
            p.genre = prise::Objet, p.modele = x.modele, p.debut = p.vue = std::max(0.f, t - 0.05f);
            for (const auto& [id, i] : P.parId) p.id = std::max(p.id, id + 1);
            p.cles.push_back({p.debut, {x.p[0], x.p[1], x.p[2]}, {x.r[0], x.r[1], x.r[2]}});
            qui = int(P.pistes.size()), P.parId[p.id] = qui, P.pistes.push_back(std::move(p));
        }
        for (size_t i = 0; i < P.racines.size(); i++)
            if (P.racines[i].identifiant == x.identifiant) oublier(int(i));
        for (size_t i = de; i < de + n; i++) {
            Piste& p = P.pistes[size_t(l[i])];
            if (p.racine >= 0) oublier(p.racine);
            p.eclatDe = qui;
        }
        Piste& p = P.pistes[size_t(qui)];
        p.e = {}, p.poses.clear(), p.fin = t;  // celui du jeu n'est plus qu'un pied : une copie neuve joue le rôle
        Racine q;
        q.identifiant = x.identifiant, q.piste = qui, q.t = t, q.exacte = q.eclatee = true;
        memcpy(q.p, x.p, 12), memcpy(q.r, x.r, 12);
        p.racine = int(P.racines.size()), P.racines.push_back(q), combien++;
    }
    // Ceux que la prise a vus plus tard ou plus loin, déjà en vol ou retombés.
    for (Piste& p : P.pistes) {
        if (!combien || p.genre != prise::Objet || p.ecartee || p.arme || p.morceau || p.cles.empty() || p.eclatDe >= 0 || p.racine >= 0 || p.vue <= 0.3f) continue;
        float mieux = 20 * 20;
        for (const Racine& q : P.racines)
            if (q.eclatee && P.pistes[size_t(q.piste)].modele == p.modele && p.vue >= q.t)
                if (const float d = decor::carre(q.p, p.cles.front().p); d < mieux) mieux = d, p.eclatDe = q.piste;
    }
    return combien;
}
/// Une copie d'un débris est l'objet entier : si le jeu a encore certains des vrais, eux seuls jouent ; sinon un seul tombe, celui qui part le moins loin.
inline void trierDebris(Prise& P) {
    std::unordered_map<int, std::vector<int>> par;
    for (size_t i = 0; i < P.pistes.size(); i++) if (P.pistes[i].eclatDe >= 0 && !P.pistes[i].ecartee) par[P.pistes[i].eclatDe].push_back(int(i));
    for (auto& [de, l] : par) {
        const bool vrais = std::any_of(l.begin(), l.end(), [&](int i) { return P.pistes[size_t(i)].acteur >= 0; });
        const auto loin = [&](int i) {
            const Piste& p = P.pistes[size_t(i)];
            return decor::carre(p.cles.front().p, p.cles.back().p) + (p.vue > P.pistes[size_t(de)].fin + 0.6f ? 1e6f : 0);  // vu plus tard : il laisserait un trou
        };
        const int garde = vrais ? -1 : *std::min_element(l.begin(), l.end(), [&](int a, int b) { return loin(a) < loin(b); });
        for (const int i : l) if (i != garde) P.pistes[size_t(i)].orpheline = true;  // seul le vrai peut le jouer
    }
}

/// Du choc à l'instant où la prise a vu le morceau, il vole : une cloche, comme tout ce qu'on lance.
inline void voler(const Cle& a, const Cle& b, std::vector<Cle>& l) {
    const float T = b.t - a.t;
    if (T < 0.15f || T > 3) return;
    const float g = 4.9f, vz = (b.p[2] - a.p[2]) / T + g * T;
    for (int n = int(T * 30), i = 1; i < n; i++) {
        const float s = T * float(i) / float(n);
        Vec o, r;
        entre(a, b, a.t + s, o, r);
        l.push_back({a.t + s, {o.x, o.y, a.p[2] + vz * s - g * s * s}, {r.x, r.y, r.z}});
    }
}

/// Un objet né à l'intérieur d'une voiture qui n'est pas encore là : ce qu'elle a dans le coffre. Le jeu le pose dès qu'il la prépare, une demi-seconde avant
/// qu'elle se voie ; pris pour un objet de la carte, il traînait par terre depuis le début du clip. Il n'est là qu'avec elle.
inline const Piste* coffreAVenir(const Prise& P, const Piste& p) {
    if (p.genre != prise::Objet || p.arme || p.morceau || p.cles.empty() || p.debut <= 0.3f) return nullptr;
    const Cle& c = p.cles[std::min(p.ajoutees, p.cles.size() - 1)];
    for (const Piste& v : P.pistes) {
        if (v.genre != prise::Voiture || v.ecartee || v.cles.empty() || v.debut <= 0.3f || v.debut < p.debut - 0.05f || v.debut > p.debut + 3) continue;
        Vec q, u;
        dedans(vec(v.cles.front().p), vec(v.cles.front().r), vec(c.p), vec(c.r), q, u);
        if (std::fabs(q.x) < 1.2f && std::fabs(q.y) < 3 && q.z > -1 && q.z < 1.6f) return &v;
    }
    return nullptr;
}
/// Un objet découvert à l'intérieur d'un véhicule : ce qu'il transporte. Le jeu dit ces affaires comme des objets de la rue, avec un identifiant, et la prise ne les
/// voit que quand une balle, un choc ou un départ les fait bouger. Prises pour des objets posés là depuis toujours, les mallettes des coffres de police et les
/// gobelets flottaient au-dessus de la chaussée depuis le début du clip, à l'endroit où leur voiture finirait par être (60 sur 376).
/// Au-dessus de l'essieu et entre les roues, un objet de la rue ne peut pas y être.
inline int aBord(const Prise& P, const Piste& p, const Racine& q) {
    if (!q.identifiant || p.genre != prise::Objet || p.arme || p.morceau || p.cles.empty()) return -1;
    if (q.hoteSu) {
        const auto it = P.parId.find(q.hoteId);
        return q.hoteId && it != P.parId.end() && P.pistes[size_t(it->second)].genre == prise::Voiture ? it->second : -1;
    }
    int qui = -1;
    float mieux = 1e9f;
    for (size_t i = 0; i < P.pistes.size(); i++) {
        const Piste& v = P.pistes[i];
        if (v.genre != prise::Voiture || v.ecartee || v.cles.empty() || p.vue < v.debut - 0.1f || p.vue > v.fin + 0.1f) continue;
        Vec o, r, w, u;
        placeEn(v, std::clamp(p.vue, v.debut, std::max(v.debut, std::min(v.fin, P.duree))), o, r);
        if (d2(o, vec(q.p)) > 6 * 6) continue;
        dedans(o, r, vec(q.p), vec(q.r), w, u);
        if (std::fabs(w.x) < 1.0f && w.y > -4.8f && w.y < 2.2f && w.z > -0.36f && w.z < 2.2f && std::fabs(w.y) + std::fabs(w.x) < mieux) mieux = std::fabs(w.y) + std::fabs(w.x), qui = int(i);
    }
    return qui;
}
/// L'objet d'une piste est là, debout à sa place, bien avant le choc : aussi loin que la caméra a pu le voir.
inline void enraciner(Prise& P, int i, int racine) {
    Piste& p = P.pistes[size_t(i)];
    Racine& q = P.racines[size_t(racine)];
    if (sortiDeLaPoche(P, p, q)) { p.racine = q.piste = -1; return; }
    p.bougeDe = p.debut, p.bougeA = p.fin;
    if (const Piste* v = coffreAVenir(P, p)) {
        p.racine = -1, q.t = -1e9f;  // celui du jeu, s'il est là, reste caché
        if (q.identifiant) q.hote = int(v - P.pistes.data());
        if (p.fin <= v->debut + 0.05f) p.ecartee = true;  // refait en même temps qu'elle : c'est la piste d'après qui la suit
        else p.debut = std::max(p.debut, v->debut);
        return;
    }
    if (p.porteur >= 0 && !p.porte.empty() && p.porte[0]) {
        // Le chargement d'un camion : la prise le découvre en route, mais il n'a jamais été posé là. Pris pour un objet percuté, il
        // flottait au-dessus de la chaussée depuis le début du clip en attendant son camion. Il est là autant que lui.
        const Piste& v = P.pistes[size_t(p.porteur)];
        p.racine = -1, q.t = -1e9f;  // celui du jeu, s'il est encore là, reste caché
        if (q.identifiant && !p.arme) {
            q.hote = p.porteur;
            p.debut = std::min(p.debut, v.debut);
            if (p.porte.back()) p.fin = std::max(p.fin, v.fin);
        }
        return;
    }
    if (const int v = aBord(P, p, q); v >= 0) { p.racine = -1, q.t = -1e9f, q.hote = v; return; }  // avant, c'est le véhicule qui le montre
    p.racine = racine;
    if (p.debut <= 0.3f || p.cles.empty()) return;  // déjà bousculé au début de la prise
    const float t0 = std::min(p.debut - 0.08f, q.t);  // le choc
    float debut = p.debut;
    for (size_t k = P.cams.size(); k-- > 0;) {
        const Camera& c = P.cams[k];
        if (c.t > t0) continue;
        const float x = c.p[0] - q.p[0], y = c.p[1] - q.p[1], z = c.p[2] - q.p[2];
        if (x * x + y * y + z * z > 120 * 120) break;
        debut = k ? c.t : 0;
    }
    debut = std::min(debut, std::max(0.f, t0));
    Cle a{debut, {q.p[0], q.p[1], q.p[2]}, {q.r[0], q.r[1], q.r[2]}}, b = a;
    b.t = std::max(debut, t0);
    if (!p.poses.empty()) p.poses[0].t = std::min(p.poses[0].t, b.t);  // intact jusqu'au choc, puis ses os plient
    if (const Cle c = p.cles.front(); b.t < c.t) {
        std::vector<Cle> l{a, b};
        voler(b, c, l);
        p.cles.insert(p.cles.begin(), l.begin(), l.end()), p.ajoutees = l.size(), q.ajoutee = true;
        if (p.porteur >= 0) p.dedans.insert(p.dedans.begin(), l.begin(), l.end()), p.porte.insert(p.porte.begin(), l.size(), 0);
    }
    p.debut = debut;
}

/// Un morceau né tout près d'un objet du même modèle, après son choc : il a la taille que la carte donne à cet objet.
inline void rattacher(Prise& P) {
    std::unordered_multimap<uint64_t, int> la;
    for (size_t i = 0; i < P.racines.size(); i++)
        if (const Racine& q = P.racines[i]; q.piste >= 0 && std::fabs(q.t) < 1e8f) la.emplace(P.pistes[size_t(q.piste)].modele, int(i));
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Objet || p.ecartee || p.arme || p.morceau || uint32_t(p.modele) == LED || p.porteur >= 0 || p.racine >= 0 || p.vue <= 0.3f || p.cles.empty()) continue;
        float mieux = 8 * 8;
        for (auto [it, fin] = la.equal_range(p.modele); it != fin; ++it)
            if (const Racine& q = P.racines[size_t(it->second)]; q.t < p.vue + 0.1f)
                if (const float d = decor::carre(q.p, p.cles.front().p); d < mieux) mieux = d, p.bris = it->second;
    }
}
/// Un véhicule a-t-il été réparé entre deux états ? Il a retrouvé ce qu'il avait perdu.
inline bool repare(const EtatVoiture& avant, const EtatVoiture& apres) {
    return (avant.pneus & ~apres.pneus) || (avant.jantes & ~apres.jantes) || (avant.vitres & ~apres.vitres) || (avant.hautes & ~apres.hautes) || (avant.portes & ~apres.portes) || apres.carrosserie > avant.carrosserie + 0.004f;
}
/// Une copie qui vient de jouer une voiture abîmée, puis en reprend une dont la prise n'a noté aucun état : rien ne dirait plus de la réparer.
/// Ses vitres ne comptent pas : celles que son modèle n'a pas y sont dites cassées.
inline bool degatsDUneAutre(EtatVoiture porte, bool cuite, bool vitresBrisees) { return porte.vitres = porte.hautes = 0, cuite || vitresBrisees || repare(porte, EtatVoiture{1, 1, 1}); }
/// Les portières qu'une prise d'avant la 1.38.1 dit arrachées à tort (recorder.h).
inline void portieresCrues(const Prise& P, Piste& p) {
    for (auto& [t, v] : p.voitures) {
        if (!v.portes) continue;
        const auto it = std::upper_bound(p.toles.begin(), p.toles.end(), t + 0.05f, [](float x, const RefPose& c) { return x < c.t; });
        int tole = -1;
        if (it != p.toles.begin() && (it - 1)->ou) {
            const uint8_t* d = P.o.data() + (it - 1)->ou;
            uint16_t points = 0, os = 0;
            memcpy(&points, d + 4, 2), memcpy(&os, d + 6, 2);
            if (points) tole = std::any_of(d + 9, d + 9 + (size_t(os) + 7) / 8, [](uint8_t x) { return x != 0; });
        }
        v.portes = prise::portesCrues(v.portes, v.vitres, tole);
    }
}
/// Un instant avant de retirer une voiture, le jeu lui ôte sa tôle déformée, comme à une voiture réparée : une épave redevenait neuve juste avant de disparaître.
/// Son état, relu à ce moment-là, dit une caisse intacte et toutes les vitres absentes, même celles que son modèle n'a pas.
inline bool toleVidee(const Prise& P, Piste& p) {
    const auto vide = [](const EtatVoiture& v) { return v.carrosserie >= 0.995f && v.moteur >= 0.995f && !v.pneus && v.vitres == 0xFF && (v.hautes & 0x0F) == 0x0F; };
    while (p.voitures.size() > 1 && p.fin >= p.voitures.back().first && p.fin <= p.voitures.back().first + 0.6f && vide(p.voitures.back().second)) p.voitures.pop_back();
    const size_t n = p.toles.size();
    const auto points = [&](const RefPose& c) { uint16_t x = 0; if (c.ou) memcpy(&x, P.o.data() + c.ou + 4, 2); return x; };
    if (n < 2 || points(p.toles[n - 1]) || !points(p.toles[n - 2]) || p.fin < p.toles[n - 1].t || p.fin > p.toles[n - 1].t + 0.6f) return false;
    for (size_t i = 1; i < p.voitures.size(); i++) if (p.voitures[i].first >= p.toles[n - 2].t && repare(p.voitures[i - 1].second, p.voitures[i].second)) return false;
    p.toles.pop_back();
    return true;
}
/// Jusqu'à la 1.10.0, une prise ne disait pas qu'une voiture réparée n'avait plus ses bosses : la remontée de sa carrosserie le dit.
inline void reparer(const Prise& P, Piste& p) {
    for (size_t i = 1; i < p.voitures.size() && !p.toles.empty(); i++) {
        const auto &[t0, a] = p.voitures[i - 1];
        const auto &[t1, b] = p.voitures[i];
        if (b.carrosserie < 0.995f || b.carrosserie < a.carrosserie + 0.004f || b.portes) continue;
        auto it = std::upper_bound(p.toles.begin(), p.toles.end(), t1, [](float x, const RefPose& c) { return x < c.t; });
        if (it == p.toles.begin()) continue;
        const RefPose& c = *(it - 1);
        uint16_t points = 0;
        if (c.ou) memcpy(&points, P.o.data() + c.ou + 4, 2);
        if (points) p.toles.insert(it, {std::max(c.t, t1 - 0.05f), 0, false});
    }
}
inline void (*journal)(const std::wstring&);
/// La douille et la flamme d'un coup de feu. Le jeu ne les fait pas pour un tir demandé par un script, et la relecture tire ainsi : une prise les garde donc
/// comme les autres effets (douilles depuis la 0.5.4, flammes depuis la 0.6.1). Celles qui manquent sont posées ici, comme le jeu : la flamme au bout du canon,
/// la douille RECUL derrière, toutes deux dans l'axe de l'arme, toujours au même point d'elle. Pas au départ de la balle, que le jeu met parfois à quarante
/// centimètres de là. Le jeu ne fait pas non plus celles d'un tireur loin de l'image, ni la flamme de celui qui est hors du champ. Pas de douille pour un revolver, qui garde les siennes, ni pour un
/// fusil à pompe, qui ne les rend qu'une fois réarmé.
struct Douille { uint32_t arme, effet; float recul, montee; uint32_t flamme; float bout = 0, haut = 0; };  // BOUT, HAUT : celui du canon dans l'arme, 0 : pas relevé
inline const Douille* douilleDe(uint32_t arme) {
    using vfx::joaat;
    static constexpr uint32_t P9 = joaat("weap_eject_pistol_9"), P38 = joaat("weap_eject_pistol_380"), P45 = joaat("weap_eject_pistol_45"), P50 = joaat("weap_eject_pistol_50"), M9 = joaat("weap_eject_smg_9"), M57 = joaat("weap_eject_smg_570"),
        A556 = joaat("weap_eject_rifle_556"), AK = joaat("weap_eject_rifle_762x39_ak"), NATO = joaat("weap_eject_rifle_762x51_nato"), R22 = joaat("weap_eject_rifle_22"), L556 = joaat("weap_eject_mg_556"), C12 = joaat("weap_eject_shotgun"),
        FP = joaat("weap_muz_handgun"), FM = joaat("weap_muz_handgun_alt"), FF = joaat("weap_muz_rifle"), FC = joaat("weap_muz_mg_compensator_2"), F12 = joaat("weap_muz_shotgun");
    static constexpr Douille L[]{
        {0x63701876, P45, .18f, .68f, FP}, {0x29EB8AE0, P50, .2f, .68f, FP}, {0x362C337E, P9, .18f, .68f, FP}, {0x58A6DAA2, P9, .18f, .68f, FP}, {0x5875B5DC, P9, .158f, .68f, FP, .1f, .047f}, {0x7F0243FE, P9, .18f, .68f, FP},
        {0xA0F6D6A7, P38, .147f, .68f, FP, .078f, .012f}, {0x63900E61, 0, 0, 0, FP},
        {0x9FCAD864, P9, .18f, .68f, FP}, {0xB46F4EFE, P9, .18f, .68f, FP}, {0xB0942FB7, 0, 0, 0, FP, .098f, .033f},
        {0x78F78BAD, M57, .25f, .49f, FM}, {0x5EA6E528, M9, .15f, .49f, FM}, {0x3B209582, M9, .2f, .49f, FM}, {0x42A2194A, M9, .2f, .49f, FM}, {0x9B877501, M9, .2f, .49f, FM}, {0xEDDA1BF8, M9, .15f, .49f, FM},
        {0x241C85A2, M9, .202f, .49f, FM, .17f, .039f}, {0x817F229B, M9, .2f, .49f, FM},
        {0xD20C3144, A556, .35f, .17f, FF}, {0xA13BCF8E, A556, .35f, .17f, FF}, {0x298D4E30, A556, .35f, .17f, FC, .374f, .062f}, {0x1CDD313E, A556, .35f, .17f, FF}, {0xB371B958, A556, .35f, .17f, FF},
        {0x01B42DD9, AK, .45f, .84f, FF}, {0x5DD5E66D, AK, .468f, .84f, FF, .435f, .075f},
        {0xACBF3E81, NATO, .45f, .17f, FF}, {0xCF339C0D, NATO, .45f, .17f, FF}, {0x77080F3E, NATO, .45f, .17f, FF}, {0x2F824957, NATO, .45f, .17f, FF}, {0x5694B416, R22, .4f, .17f, FF},
        {0xD1882243, L556, .45f, .17f, FF}, {0xF2FB85F4, L556, .45f, .17f, FF}, {0xF238661C, 0, 0, 0, F12, .573f, .014f}, {0x62315124, C12, .4f, .17f, F12}, {0xA4C51AAE, C12, .4f, .17f, F12, .58f, .014f}};
    for (const Douille& d : L) if (d.arme == arme) return &d;
    return nullptr;
}
/// L'arme que le tireur B avait en main à cet instant, ou -1.
inline int armeDuTir(const Prise& P, const tirs::BlocTir& b, float quand) {
    const auto qui = P.parId.find(b.id);
    const int i = qui == P.parId.end() ? -1 : tenue(P, P.pistes[size_t(qui->second)], quand);
    if (i < 0) return -1;
    const Piste& p = P.pistes[size_t(i)];
    if (p.cles.empty() || (p.arme != b.arme && std::none_of(p.nomsArme.begin(), p.nomsArme.end(), [&](const auto& n) { return n.second == b.arme; }))) return -1;
    Vec o, r;
    placeEn(p, quand, o, r);
    return decor::carre(&o.x, b.a) < 1.5f * 1.5f ? i : -1;
}
/// D'où sont parties les balles de chaque arme, dans son repère, le long du canon et en hauteur : celles qui vont droit devant, quand l'arme ne bouge pas. La balle
/// est notée un peu après son départ, et l'arme d'une voiture lancée a déjà avancé.
using Departs = std::unordered_map<int, std::pair<std::vector<float>, std::vector<float>>>;
inline Departs departsDesBalles(const Prise& P) {
    Departs l;
    for (const auto& [quand, b] : P.tirs) {
        const Douille* const q = b.genre == tirs::BALLE ? douilleDe(b.arme) : nullptr;
        const int i = q ? armeDuTir(P, b, quand) : -1;
        if (i < 0) continue;
        Vec avant, o, t;
        placeEn(P.pistes[size_t(i)], quand - 0.05f, avant, t), placeEn(P.pistes[size_t(i)], quand, o, t);
        if (decor::carre(&avant.x, &o.x) > 0.05f * 0.05f) continue;
        const vfx::Repere m = vfx::repere(o, t);
        float a[3]{}, v[3]{}, n = 0;
        for (int k = 0; k < 3; k++) {
            for (int j = 0; j < 3; j++) a[k] += (b.a[j] - m.m[12 + j]) * m.m[k * 4 + j], v[k] += (b.b[j] - b.a[j]) * m.m[k * 4 + j];
            n += v[k] * v[k];
        }
        if (v[0] > 0.96f * std::sqrt(n) && a[0] > 0 && std::fabs(a[1]) < 0.04f && std::fabs(a[2]) < 0.12f) l[i].first.push_back(a[0]), l[i].second.push_back(a[2]);
    }
    return l;
}
inline float milieu(std::vector<float>& v) {
    std::nth_element(v.begin(), v.begin() + std::ptrdiff_t(v.size() / 2), v.end());
    return v[v.size() / 2];
}
/// Le bout du canon de chaque arme qui a tiré, dans son repère. Certaines en ont un plus long que celui qu'on connaît : leurs balles le disent.
inline std::unordered_map<int, std::pair<float, float>> canons(const Prise& P) {
    std::unordered_map<int, std::pair<float, float>> r;
    for (const auto& [quand, b] : P.tirs) {
        const Douille* const q = b.genre == tirs::BALLE ? douilleDe(b.arme) : nullptr;
        if (const int i = q && q->bout > 0 ? armeDuTir(P, b, quand) : -1; i >= 0) r.try_emplace(i, q->bout, q->haut);
    }
    for (auto& [i, x] : departsDesBalles(P)) {
        if (x.first.size() < 3) continue;
        const float bout = milieu(x.first), haut = milieu(x.second);
        if (const auto c = r.find(i); c == r.end()) r[i] = {bout, haut};
        else if (bout > c->second.first + 0.05f) c->second.first = bout;
    }
    return r;
}
/// Chez qui chaque arme est née, et jusqu'où va son canon : de quoi la refaire pareille, même passée d'une main à l'autre.
inline void provenances(Prise& P) {
    const auto nom = [&](int i) { const Piste& p = P.pistes[size_t(i)]; return p.lancee ? p.lancee : p.arme; };
    const auto premiere = [&](int i) { const int k = P.pistes[size_t(i)].memeArme; return k >= 0 && nom(k) == nom(i) ? k : i; };
    std::unordered_map<int, std::vector<float>> l;
    for (const auto& [i, x] : departsDesBalles(P)) { auto& v = l[premiere(i)]; v.insert(v.end(), x.first.begin(), x.first.end()); }
    for (size_t i = 0; i < P.pistes.size(); i++) {
        Piste& p = P.pistes[i];
        if (p.genre != prise::Objet || (!p.arme && !p.lancee)) continue;
        const int k = premiere(int(i)), qui = P.pistes[size_t(k)].porteurArme;
        if (qui >= 0 && P.pistes[size_t(qui)].genre == prise::Ped) p.chez = P.pistes[size_t(qui)].modele;
        if (const auto v = l.find(k); v != l.end() && v->second.size() >= 3) p.canon = milieu(v->second);
        for (const int j : {k, int(i)}) for (const auto& [arme, l_] : P.pistes[size_t(j)].montures) if (arme == nom(int(i))) p.monture = l_;
        if (Piste* q = p.porteurArme >= 0 ? &P.pistes[size_t(p.porteurArme)] : nullptr; q && q->genre == prise::Ped && q->arme == p.arme && !p.lancee && q->monture.empty()) q->monture = p.monture;
    }
}
/// Les flammes de canon que le jeu fait : il en alterne souvent deux pour une même arme. Celles qu'on ne connaît pas encore, la prise le dit, ou leur nom s'il est chargé.
inline bool estFlamme(uint32_t effet) {
    using vfx::joaat;
    static constexpr uint32_t L[]{joaat("weap_muz_handgun"), joaat("weap_muz_handgun_alt"), joaat("weap_muz_rifle"), joaat("weap_muz_rifle_alt"), joaat("weap_muz_mg_compensator_2"), joaat("weap_muz_shotgun"), joaat("weap_muz_shotgun_alt")};
    return std::find(std::begin(L), std::end(L), effet) != std::end(L) || vfx::flammeDeCanon(vfx::recetteDe(effet));
}
constexpr float AVANCE_FLAMME = 0.02f;  // la prise note la balle une image après sa flamme
/// Rend combien de douilles, puis combien de flammes, manquaient.
inline std::pair<int, int> ejecter(Prise& P) {
    if (!P.avecEffets) return {};
    std::unordered_map<uint32_t, bool> dejaLus;
    for (const vfx::Effet& e : P.particules) if (e.notee) dejaLus[e.effet] = true;
    const auto flamme = [&](uint32_t effet) { const auto [it, neuf] = dejaLus.try_emplace(effet, false); return neuf ? it->second = estFlamme(effet) : it->second; };
    std::vector<const vfx::Effet*> siennes;
    if (P.avecDouilles) {
        std::unordered_set<uint32_t> noms;
        for (const auto& [quand, b] : P.tirs) if (const Douille* q = douilleDe(b.arme); q && q->effet) noms.insert(q->effet);
        for (const vfx::Effet& e : P.particules) if (noms.contains(e.effet)) siennes.push_back(&e);
        std::sort(siennes.begin(), siennes.end(), [](const auto* a, const auto* b) { return a->nait < b->nait; });
    }
    std::vector<const vfx::Effet*> feux_;
    if (P.avecFlammes) {
        for (const vfx::Effet& e : P.particules) if (flamme(e.effet)) feux_.push_back(&e);
        std::sort(feux_.begin(), feux_.end(), [](const auto* a, const auto* b) { return a->nait < b->nait; });
    }
    std::vector<vfx::Effet> neuves;
    std::vector<char> prises(siennes.size(), 0), allumees(feux_.size(), 0);
    std::unordered_map<const vfx::Effet*, int> armeDe;  // l'arme dont sort chaque flamme de la prise
    manier(P);  // qui tient quoi : l'ouverture ne le dit que plus tard, une fois les pistes ajoutées
    const auto bouts = canons(P);
    int douilles = 0, flammes = 0;
    for (const auto& [quand, b] : P.tirs) {
        const Douille* const q = b.genre == tirs::BALLE ? douilleDe(b.arme) : nullptr;
        if (!q) continue;
        bool la = !q->effet;
        const auto de = std::lower_bound(siennes.begin(), siennes.end(), quand - 0.03f, [](const auto* e, float t) { return e->nait < t; });
        for (auto it = de; !la && it != siennes.end() && (*it)->nait < quand + 0.2f; ++it) {
            char& prise_ = prises[size_t(it - siennes.begin())];
            if (prise_ || (*it)->effet != q->effet || ((*it)->porteur < 0 && decor::carre((*it)->ou.front().v.p, b.a) > 1.5f * 1.5f)) continue;
            if (const int tenue_ = (*it)->porteur; tenue_ >= 0) {  // deux tireurs, la même arme : à chacun les siennes
                const int a_qui = P.pistes[size_t(tenue_)].genre == prise::Ped ? tenue_ : P.pistes[size_t(tenue_)].porteurArme;
                if (const auto qui = P.parId.find(b.id); a_qui >= 0 && qui != P.parId.end() && qui->second != a_qui) continue;
            }
            prise_ = 1, la = true;
        }
        const int arme = armeDuTir(P, b, quand);
        const auto bout = bouts.find(arme);
        const auto im = std::lower_bound(P.images.begin(), P.images.end(), quand - 1e-4f);
        const float des = im - P.images.begin() >= 4 ? std::min(quand - 0.08f, *(im - 4)) : quand - 0.08f;  // l'écart se compte en images : vue jusqu'à deux avant la balle, et née avant
        size_t sienne = feux_.size();
        for (size_t k = size_t(std::lower_bound(feux_.begin(), feux_.end(), des, [](const auto* e, float t) { return e->nait < t; }) - feux_.begin()); k < feux_.size() && feux_[k]->nait < quand + 0.03f; k++) {
            const vfx::Effet& e = *feux_[k];
            if (allumees[k] || (sienne < feux_.size() && std::fabs(e.nait - quand + AVANCE_FLAMME) >= std::fabs(feux_[sienne]->nait - quand + AVANCE_FLAMME))) continue;
            if (e.porteur >= 0) {
                const Piste& p = P.pistes[size_t(e.porteur)];
                const auto qui = P.parId.find(b.id);
                if (const int a_qui = p.genre == prise::Ped ? e.porteur : p.porteurArme; a_qui >= 0 && qui != P.parId.end() && qui->second != a_qui) continue;
            } else if (arme >= 0) {
                Vec o, r;
                placeEn(P.pistes[size_t(arme)], e.ou.front().t, o, r);
                const vfx::Repere w = vfx::repere(o, r);
                const bool su = bout != bouts.end();  // son bout est connu : deux tireurs côte à côte gardent chacun la leur
                float la_[3]{};
                for (int j = 0; j < 3; j++) la_[j] = w.m[12 + j] + (su ? bout->second.first * w.m[j] + bout->second.second * w.m[8 + j] : 0);
                if (decor::carre(e.ou.front().v.p, la_) > (su ? 0.4f * 0.4f : 1.2f * 1.2f)) continue;
            } else if (decor::carre(e.ou.front().v.p, b.a) > 1.5f * 1.5f) continue;
            sienne = k;
        }
        const bool feu = sienne < feux_.size();
        if (feu) allumees[sienne] = 1, armeDe[feux_[sienne]] = arme;
        if (la && feu) continue;
        float d[3]{b.b[0] - b.a[0], b.b[1] - b.a[1], b.b[2] - b.a[2]};
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), plat = std::sqrt(d[0] * d[0] + d[1] * d[1]);
        if (l < 0.05f || plat < 0.02f * l) continue;
        for (float& x : d) x /= l;
        const float h = plat / l, droite[3]{d[1] / h, -d[0] / h, 0}, haut[3]{-d[2] * d[0] / h, -d[2] * d[1] / h, h};
        // Son premier axe suit le canon ; le deuxième va vers la droite, relevé de MONTEE (la douille), ou vers la gauche (la flamme).
        const auto poser = [&](uint32_t effet, float quand_, float recul, float cote, float montee) {
            vfx::Repere m;
            vfx::Repere w{};
            float ici[3]{};
            bool dessus = bout != bouts.end();
            if (dessus || (arme >= 0 && recul <= 0)) {
                Vec o, t;
                placeEn(P.pistes[size_t(arme)], dessus ? quand_ : quand, o, t);
                w = vfx::repere(o, t);
                if (dessus) ici[0] = bout->second.first, ici[2] = bout->second.second;
                else {  // canon inconnu : elle ne suit l'arme que si la balle en sort bien, un tireur a parfois la même deux fois
                    for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) ici[k] += (b.a[j] - w.m[12 + j]) * w.m[k * 4 + j];
                    dessus = ici[0] > 0 && ici[0] < 1 && std::fabs(ici[1]) < 0.15f && std::fabs(ici[2]) < 0.2f && d[0] * w.m[0] + d[1] * w.m[1] + d[2] * w.m[2] > 0.94f;
                    placeEn(P.pistes[size_t(arme)], quand_, o, t), w = vfx::repere(o, t);
                }
            }
            if (dessus) {
                const float x = recul > 0 && q->bout > 0 ? q->bout - recul : ici[0] - recul;
                if (recul > 0) montee = montee > 0.6f ? 0.707f : 0, cote = montee > 0 ? 0.707f : 1.f; else montee = 0, cote = -1;  // les pistolets et les AK les jettent en biais, les autres à plat
                for (int k = 0; k < 3; k++) {
                    m.m[k] = w.m[k], m.m[4 + k] = montee * w.m[8 + k] - cote * w.m[4 + k], m.m[8 + k] = -cote * w.m[8 + k] - montee * w.m[4 + k];
                    m.m[12 + k] = w.m[12 + k] + x * w.m[k] + ici[1] * w.m[4 + k] + ici[2] * w.m[8 + k];
                }
            } else for (int k = 0; k < 3; k++) {
                m.m[k] = d[k], m.m[4 + k] = cote * droite[k] + montee * haut[k], m.m[8 + k] = montee * droite[k] - cote * haut[k];
                m.m[12 + k] = b.a[k] - d[k] * recul;
            }
            m.m[3] = m.m[7] = m.m[11] = 0, m.m[15] = 1;
            vfx::BlocEffet e{};
            e.effet = effet, e.taille = 1, e.loin = 1;
            const uint32_t rien = 0xFFFFFFFF;  // comme le jeu les donne aux siennes
            e.facteurs[0] = e.facteurs[1] = 1, memcpy(&e.facteurs[2], &rien, 4), e.facteurs[3] = 100, e.sol = 0xFFFF;
            for (float& x : e.teinte) x = 1;
            e.ou = vfx::dans(m.m, dessus ? &w : nullptr), e.dedans = vfx::dans(vfx::repere(Vec{}, Vec{}).m, nullptr);
            neuves.emplace_back(e, quand_), neuves.back().meurt = quand_ + 0.1f, neuves.back().arme = dessus ? arme : -1;  // comme les vraies
        };
        if (!la) poser(q->effet, quand + 0.045f, q->recul, std::sqrt(1 - q->montee * q->montee), q->montee), douilles++;
        if (!feu) poser(q->flamme, std::max(0.f, quand - AVANCE_FLAMME), 0, -0.976f, -0.218f), flammes++;
    }
    // Les vraies aussi suivent l'arme à chaque image, là où la prise l'a lue : une image derrière la main.
    std::unordered_set<uint32_t> noms;
    for (const auto& [quand, b] : P.tirs) if (const Douille* q = douilleDe(b.arme)) noms.insert(q->effet);
    noms.erase(0);
    for (vfx::Effet& e : P.particules) {
        if (e.arme >= 0 || (!noms.contains(e.effet) && !flamme(e.effet))) continue;
        if (e.porteur >= 0) { if (const Piste& p = P.pistes[size_t(e.porteur)]; p.arme && p.porteurArme >= 0) e.arme = std::exchange(e.porteur, -1); continue; }
        if (const auto sienne = armeDe.find(&e); sienne != armeDe.end()) e.arme = sienne->second;
        for (auto it = std::lower_bound(P.tirs.begin(), P.tirs.end(), e.nait - 0.2f, [](const auto& c, float t) { return c.first < t; }); it != P.tirs.end() && it->first < e.nait + 0.1f && e.arme < 0; ++it) {
            const Douille* const q = douilleDe(it->second.arme);
            const int i = q && (flamme(e.effet) || q->effet == e.effet) ? armeDuTir(P, it->second, it->first) : -1;
            if (i < 0) continue;
            Vec o, r;
            placeEn(P.pistes[size_t(i)], e.nait, o, r);
            if (decor::carre(e.ou.front().v.p, &o.x) < 0.8f * 0.8f) e.arme = i;
        }
        if (e.arme < 0) continue;
        for (auto& c : e.ou) {
            Vec o, r;
            placeEn(P.pistes[size_t(e.arme)], c.t, o, r);
            const vfx::Repere w = vfx::repere(o, r), m = vfx::hors(c.v, nullptr);
            c.v = vfx::dans(m.m, &w);
        }
    }
    P.particules.insert(P.particules.end(), std::make_move_iterator(neuves.begin()), std::make_move_iterator(neuves.end()));
    for (vfx::Effet& e : P.particules) e.flamme = e.arme >= 0 && flamme(e.effet);
    return {douilles, flammes};
}

constexpr float DEJA_LA = 0.15f;
/// L'aspect de chaque véhicule, une fois tout lu. Ce que la prise ne sait pas n'est plus tiré au sort par le jeu à chaque lecture : une voiture sans aucune pièce
/// connue prend celles d'une autre du même modèle, et une plaque inconnue est inventée, toujours la même.
inline void parfaire(Prise& P) {
    std::unordered_map<uint64_t, std::vector<const Piste*>> connues;
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Voiture) continue;
        aspect::ranger(p.pieces, p.plaque, p.aspects, p.vue);
        if (!p.pieces.empty()) connues[p.modele].push_back(&p);
    }
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Voiture) continue;
        if (!aspect::lisible(p.plaque)) {
            aspect::inventer(p.plaque, p.modele, p.id), p.plaqueInventee = true;
            for (aspect::Etape& e : p.aspects) if (!aspect::lisible(e.plaque)) memcpy(e.plaque, p.plaque, sizeof p.plaque);
        }
        // Changer de plaque ne change pas la graine : la première plaque que le jeu a tirée la dit, pour tout le clip.
        auto deviner = [&](const char* q) { if (p.graine < 0) p.graine = graine::deService(q) ? graine::de(q) : graine::ordinaire(q); };
        if (!p.plaqueInventee) deviner(p.plaque);
        for (const aspect::Etape& e : p.aspects) if (memcmp(e.plaque, p.plaque, 8)) deviner(e.plaque);
        if (p.graine < 0) p.graine = graine::de(p.plaque);
        const auto it = p.pieces.empty() ? connues.find(p.modele) : connues.end();
        if (it == connues.end()) continue;
        std::vector<const Piste*> v;
        for (const Piste* q : it->second) if (!p.version || q->version == p.version) v.push_back(q);
        if (!v.empty()) p.piecesPretees = true, p.pieces = v[p.id % v.size()]->pieces, p.version = v[p.id % v.size()]->version;
    }
}
/// Un objet qui casse est vu cassé un peu après le coup : il l'est à l'instant de la balle qui l'a touché. De loin, seulement quand on s'en approche.
inline void dater(Prise& P) {
    for (const Prise::Dit& d : P.brisDits)
        for (bris::Etat& x : P.bris[d.identifiant]) {
            if (x.t < 0 && d.deja > 0) for (const auto& [t, b] : P.tirs) if (t <= d.deja && bris::pres(d.p, b.impact)) x.t = t;
            if (x.t < 0) continue;
            auto q = std::upper_bound(P.tirs.begin(), P.tirs.end(), x.t, [](float t, const auto& b) { return t < b.first; });
            while (q != P.tirs.begin() && (--q)->first > x.t - bris::RETARD)
                if (bris::pres(d.p, q->second.impact)) { x.t = q->first; break; }
        }
    P.brisDits.clear();
}
/// Un objet de la carte qu'un script a désigné est suivi comme les autres, même si rien ne le touche. Sa copie le remplaçait dès le début, et ne cassait jamais :
/// quand c'est un objet que l'on casse sur place, on garde l'original. TOUS : pour filmer une piste, où le joueur peut en casser d'autres.
constexpr float JAMAIS = 1e9f;
inline void laisserEnPlace(Prise& P, bool tous = false) {
    const auto loin = [&](const Racine& q, float t) {  // la prise l'a perdu de vue en s'éloignant, il n'a pas disparu
        const float d = P.bris.count(q.identifiant) ? 60.f : 200.f;  // l'intérieur d'un magasin se décharge vers 80 m, avec de la marge
        auto c = std::upper_bound(P.cams.begin(), P.cams.end(), t, [](float x, const Camera& y) { return x < y.t; });
        return c != P.cams.begin() && decor::carre((c - 1)->p, q.p) > d * d;
    };
    for (Racine& q : P.racines) {
        if (!q.identifiant || q.piste < 0 || q.exacte || q.eclatee || q.tete >= 0 || q.hote >= 0 || !q.reprises.empty()) continue;
        const Piste& p = P.pistes[size_t(q.piste)];
        if (p.genre != prise::Objet || p.ecartee || p.porteur >= 0 || p.cles.empty() || (p.fin < P.duree && !loin(q, p.fin)) || !p.poses.empty() || !p.arraches.empty()) continue;
        const size_t n = std::min(p.ajoutees, p.cles.size() - 1);  // les clés ajoutées n'ont pas l'angle écrit de la même façon
        const Cle& a = p.cles[n];
        if (!std::all_of(p.cles.begin() + std::ptrdiff_t(n), p.cles.end(), [&](const Cle& c) { return decor::carre(c.p, q.p) < 0.02f * 0.02f && std::fabs(c.r[0] - a.r[0]) + std::fabs(c.r[1] - a.r[1]) + std::fabs(c.r[2] - a.r[2]) < 0.01f; })) continue;
        if (tous || P.bris.count(q.identifiant) || (!P.avecBris && std::any_of(P.tirs.begin(), P.tirs.end(), [&](const auto& b) { return bris::pres(q.p, b.second.impact); }))) q.t = JAMAIS;
    }
}
inline std::unique_ptr<Prise> charger(const std::wstring& dossier, const std::string& nom, std::string& raison) {
    auto P = std::make_unique<Prise>();
    P->nom = nom;
    FILETIME cree{};
    P->o = toutLire(dossier + L"\\" + std::wstring(nom.begin(), nom.end()) + L".prise", &cree);
    P->memeJeu = !g_oublieux && plusRecentQueLeJeu(cree);
    const auto& o = P->o;
    if (o.size() < 20 || memcmp(o.data(), "REGIEPRISE", 10)) return raison = "le fichier de cette prise est introuvable ou abîmé", nullptr;
    memcpy(&P->version, o.data() + 16, 4);
    if (P->version < 1 || P->version > 7) return raison = "cette prise vient d’une version plus récente de ViceCut", nullptr;
    float t = 0;
    double saute = 0, saute_ = 0;
    const std::vector<double> heures = P->version >= 5 ? horloge::juste(o, &saute, &saute_) : std::vector<double>{};
    if (saute > 0 && journal) journal(std::wstring(nom.begin(), nom.end()) + L" : heure des images recalée, les voitures sautaient de " + std::to_wstring(int(saute * 1000 + 0.5)) + L" mm, puis de " + std::to_wstring(int(saute_ * 1000 + 0.5)));
    auto piste = [&](uint32_t id) -> Piste* {
        auto it = P->parId.find(id);
        return it == P->parId.end() ? nullptr : &P->pistes[size_t(it->second)];
    };
    for (size_t i = 20; i + 3 <= o.size();) {
        const uint8_t type = o[i];
        uint16_t n;
        memcpy(&n, &o[i + 1], 2);
        i += 3;
        if (i + n > o.size()) break;  // coupé net : on garde ce qui précède
        const uint8_t* d = o.data() + i;
        size_t k = 0;
        uint32_t id = 0;
        switch (type) {
        case prise::Image: {
            double x;
            if (prendre(d, n, k, x)) t = float(P->images.size() < heures.size() ? heures[P->images.size()] : x), P->images.push_back(t);
            break;
        }
        case prise::Apparition: {
            Piste p;
            uint8_t j = 0, m = 0;
            uint32_t court = 0;
            if (!prendre(d, n, k, p.id) || !prendre(d, n, k, p.genre) || !prendre(d, n, k, p.e)) break;
            if (P->version == 1 ? !prendre(d, n, k, court) : !prendre(d, n, k, p.modele)) break;
            if (P->version == 1) p.modele = court;
            if (!prendre(d, n, k, j) || !prendre(d, n, k, m) || p.genre > 2) break;
            // Entrés pendant les premières images : ils étaient déjà là. L'enregistreur n'a pas le temps de noter toute une ville en une image, et à 0 s, là où un clip
            // s'ouvre, il manquait 36 personnes, 40 véhicules et un climatiseur au mur.
            p.joueur = j != 0, p.debut = p.vue = t <= DEJA_LA ? 0 : t;
            P->parId[p.id] = int(P->pistes.size());
            P->pistes.push_back(std::move(p));
            break;
        }
        case prise::Position: {
            Cle c{};
            c.t = t;
            float v[6];
            Piste* p;
            if (!prendre(d, n, k, id) || !prendre(d, n, k, v) || !(p = piste(id))) break;
            memcpy(c.p, v, 12), memcpy(c.r, v + 3, 12);
            // Rien n'est écrit tant que rien ne bouge : l'entité est restée là où elle était jusqu'à l'image d'avant.
            // Au loin, les véhicules ne sont notés qu'une image sur trois : une image sans eux n'est pas un arrêt. Prise pour telle jusqu'à la 1.33, elle les
            // figeait deux images sur trois, à l'export aussi.
            const bool auLoin = p->genre == prise::Voiture && !P->cams.empty() && decor::carre(c.p, P->cams.back().p) > 160 * 160;
            const size_t recul = P->version < 4 ? 7 : auLoin ? 5 : 2;
            if (!p->cles.empty() && P->images.size() >= recul) {
                const float avant = P->images[P->images.size() - recul];
                if (p->cles.back().t < avant) {
                    Cle h = p->cles.back();
                    h.t = avant;
                    p->cles.push_back(h);
                }
            }
            p->cles.push_back(c);
            break;
        }
        case prise::Depart:
            if (prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->fin = t;
            break;
        case prise::Vehicule: {
            EtatVoiture v;
            if (n < 20 || !prendre(d, n, k, id)) break;
            memcpy(&v, d + 4, std::min(size_t(n) - 4, sizeof v));  // un octet de moins jusqu'à la 1.32
            if (Piste* p = piste(id)) p->voitures.push_back({t, v});
            break;
        }
        case prise::Personne: {
            EtatPed v;
            if (prendre(d, n, k, id) && prendre(d, n, k, v))
                if (Piste* p = piste(id)) p->peds.push_back({t, v});
            break;
        }
        case prise::Tenue: {
            uint32_t x = 0;
            if (prendre(d, n, k, id) && prendre(d, n, k, x) && x)
                if (Piste* p = piste(id); p && !p->tenue) p->tenue = x;
            if (Piste* p = n >= 16 ? piste(id) : nullptr) {
                std::vector<allure::Piece> v;
                for (size_t i = 8; i + 8 <= n; i += 8) { allure::Piece q{}; memcpy(&q.objet, d + i, 4), v.push_back(q); }
                p->tenues.push_back({t, std::move(v)}), p->sansLot = true;
            }
            break;
        }
        case prise::Allure: {
            Piste* p = n >= 5 && prendre(d, n, k, id) ? piste(id) : nullptr;
            if (!p) break;
            const uint8_t* o = d + 5;
            const size_t m = n - 5;
            if (d[4] == prise::AllurePieces) {
                std::vector<allure::Piece> v(m / sizeof(allure::Piece));
                if (!v.empty()) memcpy(v.data(), o, v.size() * sizeof v[0]);
                if (p->sansLot && !p->tenues.empty() && p->tenues.back().first == t) p->tenues.pop_back();  // la même, en moins complet
                p->sansLot = false, p->tenues.push_back({t, std::move(v)});
            } else if (d[4] == prise::AllureCrasse && m == sizeof(allure::Crasse)) {
                allure::Crasse c;
                memcpy(&c, o, m), p->crasses.push_back({t, c});
            } else if (d[4] == prise::AllureTaches && m % allure::TACHE == 0)
                p->taches.push_back({t, allure::Taches(o, o + m)});
            else if (d[4] == prise::AllureNom && m == 4 && p->tenues.size() == 1) memcpy(&p->nomTenue, o, 4);
            else if (d[4] == prise::AllureCorps && p->corps.empty()) {
                p->corps.resize(m / sizeof(VhCorps));
                if (!p->corps.empty()) memcpy(p->corps.data(), o, p->corps.size() * sizeof(VhCorps));
            }
            break;
        }
        case prise::Vent:
            if (vent::Etat v; prendre(d, n, k, v) && vent::sain(v)) P->vent.push_back({t, v});
            break;
        case prise::Monde: {
            MondeCle m{};
            m.t = t;
            if (n >= 36) memcpy(&m.avant, d, 36), P->monde.push_back(m);
            break;
        }
        case prise::Camera: {
            // Le jeu donne la caméra de l'image qu'il vient d'afficher, donc celle du monde d'avant : sans ce recalage, la voiture
            // avançait et reculait de plusieurs centimètres à l'écran (2,2 cm d'une image à l'autre, 0,2 une fois recalée).
            Camera c{};
            c.t = P->images.size() > 1 ? P->images[P->images.size() - 2] : t;
            if (n >= 28) memcpy(c.p, d, 28), P->cams.push_back(c);
            break;
        }
        case prise::Pose:
            if (P->version >= 3 && n >= 9 && prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->poses.push_back({t, uint32_t(i), d[8] != 0, int(p->formes.size()) - 1});
            break;
        case prise::Auteur: {
            int a = 0, b = 0, c = 0;
            if (sscanf_s(std::string(reinterpret_cast<const char*>(d), n).c_str(), "%d.%d.%d", &a, &b, &c) >= 2) P->auteur = versionDe(a, b, c);
            break;
        }
        case prise::NomsVisage:
            if (prendre(d, n, k, id) && n >= 8 && (n - 4) / 4 <= visage::MAX)
                if (Piste* p = piste(id)) p->mine.noms.emplace_back(size_t(n - 4) / 4), memcpy(p->mine.noms.back().data(), d + 4, p->mine.noms.back().size() * 4);
            break;
        case prise::Visage:
            if (n >= 5 && prendre(d, n, k, id))
                if (Piste* p = piste(id); p && !p->mine.noms.empty() && d[4] <= 2 && (d[4] == 2 || size_t(n) >= 5 + (p->mine.noms.back().size() + 7) / 8)) p->mine.refs.push_back({t, uint32_t(i), d[4], uint16_t(p->mine.noms.size() - 1)});
            break;
        case prise::Tole:
            if (n >= 9 && prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->toles.push_back({t, uint32_t(i), d[8] != 0});
            break;
        case prise::Portes: {
            Ouvertures v{};
            v.t = t;
            if (n >= 12 && prendre(d, n, k, id))
                if (Piste* p = piste(id)) memcpy(v.p, d + 4, 8), p->portes.push_back(v);
            break;
        }
        case prise::Parties:
            if (prendre(d, n, k, id))
                if (Piste* p = piste(id)) {
                    std::vector<squelette::Partie> f;
                    squelette::Partie q;
                    while (f.size() < size_t(squelette::MAX_PARTIES) && prendre(d, n, k, q.adresse) && prendre(d, n, k, q.marque) && prendre(d, n, k, q.os)) {
                        if (!P->memeJeu) q.adresse = 0;
                        f.push_back(q);
                    }
                    p->formes.push_back(std::move(f));
                }
            break;
        case prise::Pieces:
            if (n >= 20 && prendre(d, n, k, id))
                if (Piste* p = piste(id)) {
                    memcpy(p->plaque, d + 4, 15);
                    p->pieces.resize((size_t(n) - 20) / 4);
                    if (!p->pieces.empty()) memcpy(p->pieces.data(), d + 20, p->pieces.size() * 4);
                }
            break;
        case prise::Aspect:
            if (aspect::Etape e; n >= 28 && prendre(d, n, k, id) && prendre(d, n, k, e.t))
                if (Piste* p = piste(id)) {
                    memcpy(e.plaque, d + 8, 15);
                    e.pieces.resize((size_t(n) - 24) / 4), memcpy(e.pieces.data(), d + 24, e.pieces.size() * 4);
                    p->aspects.push_back(std::move(e));
                }
            break;
        case prise::Version:
            if (uint32_t v = 0; prendre(d, n, k, id) && prendre(d, n, k, v))
                if (Piste* p = piste(id)) p->version = v;
            break;
        case prise::Graine:
            if (uint16_t v = 0; prendre(d, n, k, id) && prendre(d, n, k, v))
                if (Piste* p = piste(id)) p->graine = v;
            break;
        case prise::Arme:
            if (uint32_t qui = 0, arme = 0; prendre(d, n, k, id) && prendre(d, n, k, qui) && prendre(d, n, k, arme))
                if (Piste *o_ = piste(id), *q = piste(qui); !id && q) P->regards |= !std::exchange(q->regarde, true), q->mainsVides.push_back(t), arme && arme != MAINS_NUES ? q->annoncees.push_back({t, arme}) : void();
                else if (q) {
                    q->regarde = true;
                    if (!o_ || o_->genre != prise::Objet || q->genre != prise::Ped) break;
                    const int a_qui = P->parId[qui];
                    if (o_->porteurs.empty() || o_->porteurs.back().second != a_qui) o_->porteurs.push_back({t, a_qui});
                    o_->nomsArme.push_back({t, arme}), o_->arme = arme, o_->porteurArme = a_qui;
                }
            break;
        case prise::Monture:
            if (uint32_t arme = 0; prendre(d, n, k, id) && prendre(d, n, k, arme))
                if (Piste* p = piste(id)) {
                    p->montures.push_back({arme, {}});
                    for (monture::Piece q; prendre(d, n, k, q.ou) && prendre(d, n, k, q.quoi);) p->montures.back().second.push_back(q);
                }
            break;
        case prise::Tir:
            if (tirs::BlocTir b; n == sizeof b) memcpy(&b, d, sizeof b), P->tirs.push_back({t, b});
            break;
        case prise::Origine: {
            decor::BlocOrigine b;
            if (n < sizeof b) break;
            memcpy(&b, d, sizeof b);
            Racine q;
            q.identifiant = b.identifiant, q.t = t - b.depuis;
            if (n >= sizeof b + 4) memcpy(&q.hoteId, d + sizeof b, 4), q.hoteSu = true;
            memcpy(q.p, b.p, 12), memcpy(q.r, b.r, 12);
            if (auto it = P->parId.find(b.id); b.id && it != P->parId.end()) {
                Piste& p = P->pistes[size_t(it->second)];
                q.piste = it->second, q.exacte = b.identifiant && b.depuis > 0;
                if (!q.exacte) q.t = p.debut;
                if (p.racine >= 0) break;  // déjà dit à son arrivée
                p.racine = int(P->racines.size());
            } else if (b.id) break;
            P->racines.push_back(q);
            break;
        }
        case prise::Fumee:
            if (n == sizeof(pneus::BlocFumee)) P->fumees.push_back({t, uint32_t(i)});
            break;
        case prise::Effet:
            if (!n) P->avecEffets = true;
            if (n == 1) P->marquer(d[0]);
            if (vfx::BlocEffet b; n == sizeof b) {
                memcpy(&b, d, sizeof b);
                const auto q = P->parId.find(b.porteur);
                if (b.porteur && q == P->parId.end()) break;
                P->parEffet[b.n] = P->particules.size();
                P->particules.emplace_back(b, t);
                if (b.porteur) P->particules.back().porteur = q->second;
            }
            break;
        case prise::EffetChange:
            if (prendre(d, n, k, id))
                if (const auto q = P->parEffet.find(id); q != P->parEffet.end())
                    P->particules[q->second].changer(d + k, n - k, t, P->images.size() > 1 ? P->images[P->images.size() - 2] : t);
            break;
        case prise::EffetFini:
            if (vfx::BlocFinEffet b; n == sizeof b) {
                memcpy(&b, d, sizeof b);
                if (const auto q = P->parEffet.find(b.n); q != P->parEffet.end()) P->particules[q->second].meurt = t, P->particules[q->second].net = b.net && P->particules[q->second].sansFin;
            }
            break;
        case prise::Morceau: {
            uint32_t qui = 0;
            if (!prendre(d, n, k, id) || !prendre(d, n, k, qui)) break;
            Piste *o_ = piste(id), *v_ = piste(qui);
            if (!o_ || !v_ || o_ == v_ || o_->genre != prise::Objet || v_->genre == prise::Ped) break;
            Arrache m{P->parId[id], t};
            for (tole::OsMorceau x; prendre(d, n, k, x);) m.os.push_back(x.os), m.marques.push_back(x.marque), m.ou.push_back(squelette::ouvrirOs(x.c));
            if (m.os.empty()) break;
            // Les mêmes os, mais pas à la même place : il s'est plié.
            const auto meme = std::find_if(v_->arraches.rbegin(), v_->arraches.rend(), [&](const Arrache& x) { return x.piste == m.piste; });
            if (meme != v_->arraches.rend() && meme->os == m.os && meme->marques == m.marques) { meme->formes.push_back({t, std::move(m.ou)}); break; }
            if (v_->genre == prise::Objet) o_->ecartee = true;  // un panneau cassé : celui que la relecture crée est entier, elle déplace ses os
            o_->morceau = true, v_->arraches.push_back(std::move(m));
            break;
        }
        case prise::Eclats:
            if (n > 4 && prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->eclats.push_back({t, std::vector<uint8_t>(d + 4, d + n)});
            break;
        case prise::Optiques:
            if (prendre(d, n, k, id))
                if (Piste* p = piste(id)) {
                    std::vector<uint32_t> v((n - k) / 4);
                    if (!v.empty()) memcpy(v.data(), d + k, v.size() * 4);
                    p->optiques.push_back({t, std::move(v)});
                }
            break;
        case prise::Dessin:
            if (uint16_t q; n == 2 + pneus::DESSIN && prendre(d, n, k, q)) P->dessins[q] = uint32_t(i + 2);
            break;
        case prise::Trace:
            if (pneus::BlocTrace b; n == sizeof b && prendre(d, n, k, b) && P->dessins.count(b.dessin)) {
                // Le jeu marque la route avant de faire avancer la voiture : ce point est sous la roue de l'image d'avant (mesuré sur trois clips : 2 cm
                // d'écart ainsi, la trace traînait d'un demi-mètre à 70 km/h sinon).
                const size_t m = P->images.size();
                const float avant = m > 1 ? P->images[m - 2] : t;
                P->tracesT.push_back(t - avant < 0.15f ? avant : t), P->traces.push_back(b);
            }
            break;
        case prise::Rayure:
            if (n == 4 + rayures::TAILLE && prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->rayures.push_back({t, uint32_t(i + 4), false});
            break;
        case prise::Impact:
            P->avecImpacts = true;
            if (n == 4 + rayures::TAILLE && prendre(d, n, k, id)) P->impacts.push_back({t, id, uint32_t(i + 4), 0});
            break;
        case prise::Rameau:
            if (buissons::Rameau b; prendre(d, n, k, b) && std::isfinite(b.p[0] + b.p[1] + b.p[2]) && b.n >= 2 && b.n <= squelette::OS_CARTE && n >= sizeof b + (size_t(b.n) + 7) / 8) P->plier(b.p, t, uint32_t(i));
            break;
        case prise::Taille:
            if (float q; prendre(d, n, k, id) && prendre(d, n, k, q) && q > -0.99f && q < 20)
                if (Piste* p = piste(id)) p->taille = q;
            break;
        case prise::Teinte:
            if (int32_t q; prendre(d, n, k, id) && prendre(d, n, k, q) && q >= 0 && q < 256)
                if (Piste* p = piste(id)) p->teinte = q;
            break;
        case prise::Porte:
            if (portes::Bloc b; prendre(d, n, k, b) && std::isfinite(b.angle)) P->portes.try_emplace(b.identifiant, b.angle);
            break;
        case prise::Buisson:
            if (buissons::Bloc b; prendre(d, n, k, b) && std::isfinite(b.p[0] + b.p[1] + b.p[2] + b.reste)) P->avecBuissons = true, P->abimer(b.p, t, std::clamp(b.reste, 0.f, 1.f));
            break;
        case prise::Bris:
            if (bris::Bloc b; prendre(d, n, k, b) && std::isfinite(b.p[0] + b.p[1] + b.p[2] + b.depuis)) {
                P->avecBris = true;
                if (b.identifiant) P->bris[b.identifiant].push_back({b.deja ? -1.f : std::max(0.f, t - std::clamp(b.depuis, 0.f, 1.f)), b.parties}), P->brisDits.push_back({b.identifiant, {b.p[0], b.p[1], b.p[2]}, b.deja ? t : -1});
            }
            break;
        case prise::Efface:
            if (prendre(d, n, k, id))
                if (Piste* p = piste(id)) p->rayures.push_back({t, 0, true});
            break;
        case prise::Salete:
            if (rayures::Salete s; prendre(d, n, k, id) && prendre(d, n, k, s))
                if (Piste* p = piste(id)) p->saletes.push_back({t, s});
            break;
        case prise::Vitrage:
            if (vitres::Etat s; prendre(d, n, k, id) && prendre(d, n, k, s))
                if (Piste* p = piste(id)) p->vitrages.push_back({t, s});
            break;
        case prise::Choc:
            if (vitres::Coup c; prendre(d, n, k, id) && prendre(d, n, k, c.genre) && c.genre < 3 && (c.genre == 2 || n - k == c.taille()))
                if (Piste* p = piste(id)) {
                    if (c.genre < 2) memcpy(c.o, d + k, n - k);
                    p->chocs.push_back({t, c});
                }
            break;
        case prise::Usure:
            if (rayures::Usure s; prendre(d, n, k, id) && prendre(d, n, k, s))
                if (Piste* p = piste(id)) p->usures.push_back({t, s});
            break;
        case prise::Feux:
            if (uint32_t f; prendre(d, n, k, id) && prendre(d, n, k, f))
                if (Piste* p = piste(id)) p->feux.push_back({t, int(f)});
            break;
        case prise::Fin: {
            double x;
            if (prendre(d, n, k, x)) P->duree = float(x);
            break;
        }
        }
        i += n;
    }
    if (const int n = passer(*P); n && journal) journal(std::to_wstring(n) + L" armes passées d'une main à une autre : une piste pour chacun");
    if (P->duree <= 0) P->duree = t;
    parfaire(*P);
    for (Piste& p : P->pistes) if (p.genre == prise::Voiture && !p.version) p.version = version::deviner(p.pieces);
    if (P->images.empty() || P->pistes.empty()) return raison = "cette prise est vide", nullptr;
    // Les mannequins des vitrines : ceux de la rue restent, habillés par le jeu.
    for (Racine& q : P->racines)
        if (q.piste >= 0 && mannequins::en(P->pistes[size_t(q.piste)].modele)) P->pistes[size_t(q.piste)].racine = -1, q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.rangee = true;
    for (Piste& p : P->pistes) if (p.genre == prise::Objet && mannequins::en(p.modele)) p.ecartee = true;
    // Un personnage gardé en réserve : immobile au-dessus du joueur, il ne bouge que par bonds pour rester près de lui, et le jeu le dit visible. Un Jason de trop
    // flottait à 45 m dans le ciel d'une vidéo. Deux bonds de plus de 30 m après un arrêt : personne d'autre sur 8 292 passants.
    for (Piste& p : P->pistes) {
        if (p.genre != prise::Ped || p.joueur || p.ecartee) continue;
        int bonds = 0;
        float arret = p.cles.empty() ? 0 : p.cles[0].t;  // immobile depuis
        for (size_t i = 1; i < p.cles.size() && bonds < 2; i++) {
            const Cle &a = p.cles[i - 1], &b = p.cles[i];
            const float x = b.p[0] - a.p[0], y = b.p[1] - a.p[1], z = b.p[2] - a.p[2];
            const float loin2 = x * x + y * y + z * z;
            bonds += loin2 > 30 * 30 && b.t - arret > 1.5f;
            if (loin2 > 0.05f * 0.05f) arret = b.t;
        }
        if (bonds < 2) continue;
        p.ecartee = true;
        if (journal) journal(L"un personnage suspendu en l'air, tenu en réserve par le jeu, est écarté du clip");
    }
    for (Piste& p : P->pistes) if (p.genre == prise::Voiture) portieresCrues(*P, p), toleVidee(*P, p);
    detacher(*P);
    descendre(*P);
    for (Piste& p : P->pistes) saigner(p);
    ecarter(*P), lacher(*P), chapeaux(*P), sangler(*P), muer(*P);
    porter(*P);
    conduire(*P);
    const int eclates = P->version >= 7 ? eclater(*P) : 0;
    if (eclates && journal) journal(std::to_wstring(eclates) + L" objets de la carte ont éclaté : entiers jusque-là, puis leurs débris");
    for (size_t i_ = 0; i_ < P->racines.size(); i_++) {
        Racine& q = P->racines[i_];
        if (!q.exacte || q.piste < 0) continue;
        if (!unSeul(*P, int(i_))) continue;
        if (const auto [quand, d] = touche(*P, q.p, q.t - 1.2f, q.t + 0.05f); d < 2.6f) q.t = std::min(q.t, quand);
    }
    if (const int n = revenus(*P); n && journal) journal(std::to_wstring(n) + L" objets que le jeu avait remis à leur place après un choc : ceux de la carte");
    for (size_t i_ = 0; i_ < P->racines.size(); i_++) {
        Racine& q = P->racines[i_];
        if (q.piste < 0) continue;
        // Un pare-chocs tombé que l'on reheurte plus tard : la prise le prend pour un objet de la rue, qui aurait toujours été là.
        if (Piste& p = P->pistes[size_t(q.piste)]; p.morceau && !q.identifiant) { p.racine = -1, q.piste = -1, q.t = 1e9f, q.rangee = true; continue; }
        enraciner(*P, q.piste, int(i_));
    }
    bagager(*P);
    if (const int n = reprendreRacines(*P); (n || !P->bagages.empty()) && journal)
        journal(std::to_wstring(P->bagages.size()) + L" affaires rangées dans des véhicules, " + std::to_wstring(n) + L" objets de la rue renversés plusieurs fois");
    rattacher(*P);
    // Un buisson traversé : celui de la carte reste à sa place, et ce qui en volait n'était que des brindilles. Le montrer lancerait des buissons entiers.
    for (Piste& p : P->pistes) if (p.genre == prise::Objet && p.racine < 0 && !p.morceau && p.debut > 0.2f && p.fin - p.debut < 6 && vegetaux::en(p.modele)) p.ecartee = true;
    // Et celui qui a seulement plié sur place est celui de la carte (bushes.h).
    for (Piste& p : P->pistes) {
        if (p.genre != prise::Objet || p.racine < 0 || p.ecartee || P->racines[size_t(p.racine)].identifiant || p.cles.empty()) continue;
        // Un arbre frôlé, dont le tronc n'a pas bougé : le remplacer par une copie le faisait disparaître un instant (un palmier).
        const auto droit = [&] { return p.poses.empty() && std::all_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return std::fabs(c.r[0] - p.cles[0].r[0]) + std::fabs(c.r[1] - p.cles[0].r[1]) + std::fabs(c.r[2] - p.cles[0].r[2]) < 0.05f; }); };
        if (!vegetaux::en(p.modele) && !(vegetaux::arbre(p.modele) && droit())) continue;
        Racine& q = P->racines[size_t(p.racine)];
        if (std::any_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return decor::carre(c.p, q.p) > 0.4f * 0.4f; })) continue;
        p.ecartee = p.deLaCarte = true, p.racine = -1, q.piste = -1, q.t = 1e9f, q.rangee = true;
    }
    for (size_t i = 0; i < P->pistes.size(); i++)
        if (P->pistes[i].genre == prise::Ped && P->pistes[i].joueur)
            for (const auto& [quand, e] : P->pistes[i].peds)
                if (e.place == -1)
                    if (const auto it = P->parId.find(e.voiture); it != P->parId.end()) P->pistes[size_t(it->second)].duJoueur = true;
    const ULONGLONG avantRoues = GetTickCount64();
    int eclairs = 0;
    for (Piste& p : P->pistes) p.avecEffets = P->avecEffets, portieresCrues(*P, p), reparer(*P, p), eclairs += sansEclairs(*P, p), compterTours(*P, p);
    asseoir(*P);
    if (const int n = retomber(*P); n && journal) journal(std::to_wstring(n) + L" débris endormis en l'air au ralenti retombent quand leur appui s'en va");
    recoller(*P);  // après le nettoyage des poses : l'image fautive d'un choc tombe souvent sur la rupture même
    if (const int n = confier(*P); n && journal) journal(std::to_wstring(n) + L" morceaux de carrosserie confiés à un double : ils restent par terre quand leur voiture s'en va");
    P->parEffet.clear();
    static const uint32_t FLAMMES[]{vfx::joaat("fire_ped_body"), vfx::joaat("fire_ped_limb"), vfx::joaat("fire_ped_core")};
    for (const vfx::Effet& x : P->particules)
        if (x.porteur >= 0 && P->pistes[size_t(x.porteur)].genre == prise::Ped && std::find(std::begin(FLAMMES), std::end(FLAMMES), x.effet) != std::end(FLAMMES)) {
            Piste& q = P->pistes[size_t(x.porteur)];
            q.feuDe = std::min(q.feuDe, x.nait), q.feuA = std::max(q.feuA, x.meurt);
        }
    g_msRoues = int(GetTickCount64() - avantRoues);
    if (eclairs && journal) journal(std::to_wstring(eclairs) + L" poses de voitures remises à plat par un choc, ôtées");
    if (const auto [n, m] = ejecter(*P); (n || m) && journal) journal(std::to_wstring(n) + L" douilles et " + std::to_wstring(m) + L" flammes de canon posées : la prise ne les avait pas");
    provenances(*P);
    dater(*P), laisserEnPlace(*P);
    return P;
}

/// D'une piste ajoutée, ce qui était déjà cassé quand elle commence vient du clip ou de la rue : elle ne dit que ce qui casse ensuite.
inline void sansLeDeja(bris::Etats& l) {
    bris::Masque deja;
    for (const bris::Etat& x : l) if (x.t < 0) deja = deja | x.m;
    for (bris::Etat& x : l) x.m = x.m.sans(deja);
    std::erase_if(l, [](const bris::Etat& x) { return x.t < 0; });
}
/// Ses entités et ses tenues ne sont plus celles du jeu.
inline void sansLeJeu(Prise& x) {
    for (Piste& p : x.pistes) { p.e = {}, p.tenue = 0; for (auto& f : p.formes) for (auto& q : f) q.adresse = 0; }
}
/// D'une piste ajoutée, seulement ce qui se passe de DE à FIN. Rien ne change de rang : ce qui n'a plus lieu est écarté.
inline void rogner(Prise& Q, float de, float fin) {
    fin = std::min(fin, Q.duree);
    const auto dedans = [&](float t) { return t >= de && t < fin; };
    std::erase_if(Q.fumees, [&](const auto& x) { return !dedans(x.first); });
    std::erase_if(Q.particules, [&](const auto& x) { return x.nait >= fin || x.meurt <= de; });
    for (vfx::Effet& x : Q.particules) x.nait = std::max(x.nait, de), x.meurt = std::min(x.meurt, fin);
    std::erase_if(Q.tirs, [&](const auto& x) { return !dedans(x.first); });
    std::erase_if(Q.impacts, [&](const auto& x) { return !dedans(x.t); });
    for (Prise::Buisson& b : Q.buissons) std::erase_if(b.etats, [&](const auto& x) { return !dedans(x.first); });
    std::erase_if(Q.buissons, [](const Prise::Buisson& b) { return b.etats.empty(); });
    for (auto& [k, l] : Q.bris) {
        sansLeDeja(l);
        bris::Masque coupe;
        for (const bris::Etat& x : l) if (x.t < de) coupe = x.m;
        for (bris::Etat& x : l) x.m = x.m.sans(coupe);
        std::erase_if(l, [&](const bris::Etat& x) { return !dedans(x.t); });
    }
    std::erase_if(Q.bris, [](const auto& x) { return x.second.empty(); });
    for (Prise::Rameau& b : Q.rameaux) std::erase_if(b.poses, [&](const auto& x) { return !dedans(x.first); });
    std::erase_if(Q.rameaux, [](const Prise::Rameau& b) { return b.poses.empty(); });
    size_t n = 0;
    for (size_t i = 0; i < Q.traces.size(); i++) if (dedans(Q.tracesT[i])) Q.tracesT[n] = Q.tracesT[i], Q.traces[n++] = Q.traces[i];
    Q.tracesT.resize(n), Q.traces.resize(n);
    // Ce que l'on bouscule en dehors de ce passage n'a pas été touché : celui de la carte reste à sa place.
    for (Racine& q : Q.racines) {
        if (std::fabs(q.t) > 1e8f || dedans(std::max(q.t, 0.f))) continue;
        if (q.piste >= 0) Q.pistes[size_t(q.piste)].ecartee = true, Q.pistes[size_t(q.piste)].racine = -1;
        q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.rangee = true;
    }
    for (Piste& p : Q.pistes) {
        if (p.racine >= 0) continue;  // il finit de tomber, même après la fin
        p.debut = std::max(p.debut, de), p.fin = std::min(p.fin, fin);
        if (p.debut >= p.fin) p.ecartee = true;
    }
}
/// Mêle à P la prise Q, qui commence à l'instant A du clip : la couche N. Tout ce qu'elle numérote est décalé, pour ne se confondre avec rien.
inline void fusionner(Prise& P, Prise& Q, float a, int n) {
    const uint32_t ou = uint32_t(P.o.size()), id = uint32_t(n) << 22;
    const uint16_t petit = uint16_t(n << 13);  // fumées, traces et dessins : quelques centaines par prise
    const int np = int(P.pistes.size()), nr = int(P.racines.size());
    if (P.memeJeu != Q.memeJeu) sansLeJeu(P.memeJeu ? Q : P), P.memeJeu = true;
    for (auto& [t, k] : Q.fumees) {
        pneus::BlocFumee b;
        memcpy(&b, Q.o.data() + k, sizeof b);
        b.voiture += id, b.cle = uint16_t(b.cle ^ petit);
        memcpy(Q.o.data() + k, &b, sizeof b);
        P.fumees.push_back({t + a, k + ou});
    }
    P.o.insert(P.o.end(), Q.o.begin(), Q.o.end());
    for (float x : Q.images) P.imagesDe[n].push_back(x + a);
    for (vfx::Effet& x : Q.particules) {
        x.decaler(a), x.couche = n;
        for (int* k : {&x.porteur, &x.arme}) if (*k >= 0) *k += np;
        P.particules.push_back(std::move(x));
    }
    auto decaler = [a](auto& v) { for (auto& x : v) x.first += a; };
    auto reposer = [&](std::vector<RefPose>& v) { for (RefPose& x : v) { x.t += a; if (x.ou) x.ou += ou; } };
    for (Piste& p : Q.pistes) {
        p.id += id, p.couche = n;
        // Ce que l'on a fait tomber reste par terre jusqu'au bout du clip ; le reste s'en va avec la piste.
        if (p.racine < 0 || p.fin < Q.duree - 0.1f) p.fin = std::min(p.fin, Q.duree) + a;
        p.debut += a, p.vue += a;
        for (auto* v : {&p.cles, &p.dedans}) for (Cle& c : *v) c.t += a;
        for (auto& [t, q] : p.peds) if (q.voiture) q.voiture += id;
        for (Arrache& m : p.arraches) { if (m.relais >= 0) m.relais += np; m.piste += np, m.t += a, m.sur += a; for (auto& f : m.formes) f.first += a; }
        for (Piste::Tombe& x : p.tombes) x.t += a, x.objet += np;
        for (Piste::Mue& x : p.mues) x.t += a;
        if (p.eclatDe >= 0) p.eclatDe += np;
        decaler(p.eclats), decaler(p.peds), decaler(p.voitures), decaler(p.saletes), decaler(p.usures), decaler(p.vitrages), decaler(p.chocs), decaler(p.feux), decaler(p.tenues), decaler(p.crasses), decaler(p.taches), decaler(p.nomsArme);
        for (aspect::Etape& x : p.aspects) x.t += a;
        for (float& x : p.mainsVides) x += a;
        for (auto& x : p.annoncees) x.first += a;
        reposer(p.poses), reposer(p.toles), reposer(p.rayures);
        for (visage::Ref& x : p.mine.refs) x.t += a, x.ou += ou;
        for (Ouvertures& o : p.portes) o.t += a;
        for (int* k : {&p.porteur, &p.porteurArme, &p.chapeauDe, &p.chapeauComme}) if (*k >= 0) *k += np;
        for (Piste::Tour& x : p.conduite) x.de += a, x.a += a, x.ped += np;
        if (p.racine >= 0) p.racine += nr;
        if (p.bris >= 0) p.bris += nr;
        if (p.bagage >= 0) p.bagage += int(P.bagages.size());
        p.bougeDe += a, p.bougeA += a;
        P.parId[p.id] = int(P.pistes.size());
        P.pistes.push_back(std::move(p));
    }
    for (Racine& q : Q.racines) {
        if (std::fabs(q.t) < 1e8f) q.t += a;
        if (q.piste >= 0) q.piste += np;
        if (q.hote >= 0) q.hote += np;
        if (q.tete >= 0) q.tete += nr;
        for (int& k : q.reprises) k += nr;
        q.couche = n;
        P.racines.push_back(q);
    }
    for (Bagage& b : Q.bagages) {
        b.hote += np;
        for (int& k : b.pistes) k += np;
        P.bagages.push_back(std::move(b));
    }
    for (auto& [t, b] : Q.tirs) {
        b.id += id;
        if (b.touche) b.touche += id;
        P.tirs.push_back({t + a, b});
    }
    for (const Prise::Buisson& b : Q.buissons) for (const auto& [t, reste] : b.etats) P.abimer(b.p, t + a, reste);
    for (Prise::Buisson& b : P.buissons) std::stable_sort(b.etats.begin(), b.etats.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (auto& [k, l] : Q.bris) {
        sansLeDeja(l);
        if (l.empty()) continue;
        bris::Etats& m = P.bris[k];
        for (const bris::Etat& x : l) m.push_back({x.t + a, x.m, n});
        std::stable_sort(m.begin(), m.end(), [](const bris::Etat& x, const bris::Etat& y) { return x.t < y.t; });
    }
    for (const Prise::Rameau& b : Q.rameaux) for (const auto& [t, o] : b.poses) P.plier(b.p, t + a, o + ou);
    for (Prise::Rameau& b : P.rameaux) std::stable_sort(b.poses.begin(), b.poses.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (const auto& x : Q.impacts) P.impacts.push_back({x.t + a, x.id ? x.id + id : 0, x.ou + ou, n});
    std::stable_sort(P.impacts.begin(), P.impacts.end(), [](auto& x, auto& y) { return x.t < y.t; });
    std::stable_sort(P.fumees.begin(), P.fumees.end(), [](auto& x, auto& y) { return x.first < y.first; });
    std::stable_sort(P.tirs.begin(), P.tirs.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (const auto& [k, o] : Q.dessins) P.dessins[uint16_t(k ^ petit)] = o + ou;
    P.tracesDe.resize(P.traces.size());
    for (size_t i = 0; i < Q.traces.size(); i++) {
        pneus::BlocTrace b = Q.traces[i];
        b.cle = uint16_t(b.cle ^ petit), b.dessin = uint16_t(b.dessin ^ petit);
        P.tracesT.push_back(Q.tracesT[i] + a), P.traces.push_back(b), P.tracesDe.push_back(uint8_t(n));
    }
    std::vector<size_t> r(P.traces.size());
    for (size_t i = 0; i < r.size(); i++) r[i] = i;
    std::stable_sort(r.begin(), r.end(), [&](size_t x, size_t y) { return P.tracesT[x] < P.tracesT[y]; });
    auto ranger = [&](auto& v) { auto w = v; for (size_t i = 0; i < r.size(); i++) w[i] = v[r[i]]; v.swap(w); };
    ranger(P.tracesT), ranger(P.traces), ranger(P.tracesDe);
}
/// Pendant l'ajout d'une piste, un camion du clip passe avec son chargement, que le jeu a refait : jusqu'à la 1.28, ces cartons entraient dans la
/// piste comme des objets percutés, et flottaient au-dessus de la route en attendant de « tomber ». Ce qui avance avec un véhicule
/// d'ailleurs, à sa place dedans, n'est pas à la piste N. Ni ce qui file tout droit sans tourner, loin de ses voitures : c'est la benne d'un
/// camion du vrai jeu, caché dès son arrivée. Rend combien il y en avait.
inline void placeEn(const Piste& p, float x, Vec& o, Vec& r);
inline float d2(const Vec& a, const Vec& b);
inline bool dansLeCamion(const Vec& p) { return std::fabs(p.x) < 1.7f && std::fabs(p.y) < 4.5f && p.z > -0.6f && p.z < 3; }
inline int sansChargement(Prise& P, int n) {
    int combien = 0;
    for (Piste& p : P.pistes) {
        if (p.couche != n || p.genre != prise::Objet || p.ecartee || p.morceau || p.arme || p.porteur >= 0 || p.cles.size() < size_t(p.ajoutees) + 3) continue;
        const Cle *a = &p.cles[size_t(p.ajoutees)], *z = &p.cles.back();
        const float bouge = std::sqrt(d2(vec(a->p), vec(z->p)));
        if (bouge < 0.8f) continue;
        const auto oter = [&] {
            p.ecartee = true, combien++;
            if (p.racine >= 0) { Racine& q = P.racines[size_t(p.racine)]; q.identifiant = 0, q.piste = -1, q.t = 1e9f, q.rangee = true, p.racine = -1; }
        };
        const auto presDUne = [&](float t0) {  // une voiture de la piste à moins de 4 m, juste avant qu'il ne parte
            return std::any_of(P.pistes.begin(), P.pistes.end(), [&](const Piste& v) {
                return v.genre != prise::Objet && v.couche == n && std::any_of(v.cles.begin(), v.cles.end(), [&](const Cle& c) { return c.t > t0 - 1.5f && c.t < t0 + 0.1f && d2(vec(c.p), vec(a->p)) < 4 * 4; });
            });
        };
        const Cle* b = a + std::min<size_t>(size_t(z - a), 12);
        if (std::sqrt(d2(vec(a->p), vec(b->p))) > 0.8f && std::all_of(a, b + 1, [&](const Cle& c) { return std::fabs(std::remainder(c.r[0] - a->r[0], 6.2831853f)) + std::fabs(std::remainder(c.r[1] - a->r[1], 6.2831853f)) + std::fabs(std::remainder(c.r[2] - a->r[2], 6.2831853f)) < 0.35f; }) && !presDUne(a->t)) { oter(); continue; }
        for (const Piste& v : P.pistes) {
            if (v.genre != prise::Voiture || v.couche == n || v.cles.size() < 8 || a->t < v.debut || z->t >= v.fin) continue;
            Vec bas{1e9f, 1e9f, 1e9f, 0}, haut{-1e9f, -1e9f, -1e9f, 0};
            bool dedans_ = true;
            for (int k = 0; k < 9 && dedans_; k++) {
                const Cle& c = a[size_t(z - a) * size_t(k) / 8];
                Vec o, r, q, u;
                placeEn(v, c.t, o, r), dedans(o, r, vec(c.p), vec(c.r), q, u);
                dedans_ = dansLeCamion(q);
                bas = {std::min(bas.x, q.x), std::min(bas.y, q.y), std::min(bas.z, q.z), 0}, haut = {std::max(haut.x, q.x), std::max(haut.y, q.y), std::max(haut.z, q.z), 0};
            }
            if (!dedans_ || std::sqrt(d2(bas, haut)) > std::min(0.8f, bouge * 0.4f)) continue;
            oter();
            break;
        }
    }
    return combien;
}
/// Le même objet de la carte, touché par le clip et par une piste, n'est tombé qu'une fois : au premier choc. Sans cela celui de l'autre restait
/// debout au même endroit, puis tombait à son tour. Les cacher ne les efface pas : une piste cachée rend le sien au clip.
inline void jumeler(Prise& P) {
    std::unordered_map<uint64_t, int> premier;
    for (size_t i = 0; i < P.racines.size(); i++) {
        Racine& q = P.racines[i];
        if (!q.identifiant || q.tete >= 0 || q.hote >= 0) continue;
        const auto [it, neuf] = premier.try_emplace(q.identifiant, int(i));
        if (neuf) continue;
        Racine& a = P.racines[size_t(it->second)];
        q.suivante = a.suivante >= 0 ? a.suivante : it->second, a.suivante = int(i);
    }
}
constexpr int COUCHES = 7;  // au plus : leur rang tient sur trois bits (fumées, traces)
/// « <nom>@<instant>[@<de>@<fin>] … » : les pistes ajoutées au clip, dans l'ordre. Celle qui ne se lit plus garde son rang, vide. DE et FIN, au
/// temps de la piste : ce que l'on en garde.
struct Ajout { std::string nom; float a = 0, de = 0, fin = 1e9f; };
inline std::vector<Ajout> lireAjouts(const std::string& s) {
    std::vector<Ajout> l;
    std::istringstream f(s);
    for (std::string x; f >> x && l.size() < size_t(COUCHES);) {
        const size_t i = x.find('@');
        if (i == std::string::npos || !i || x.find_first_not_of("0123456789-_") != i) continue;
        Ajout y{x.substr(0, i)};
        sscanf_s(x.c_str() + i, "@%f@%f@%f", &y.a, &y.de, &y.fin);
        if (std::isfinite(y.a + y.de + y.fin)) l.push_back(y);
    }
    return l;
}
/// Donne à chaque phrase de la couche N celui qui la dit : le plus proche d'elle du début à la fin, jamais à plus de 1,3 m (un mort couché a la tête à un mètre du
/// milieu de son corps). Une phrase de personne (un haut-parleur, un passager que la prise n'a pas) reste sans bouche.
inline void repartir(Prise& P, std::vector<paroles::Phrase> lues, int n, float a, float de, float fin) {
    for (paroles::Phrase& x : lues) {
        if (x.t < de || x.t > fin || x.lieux.empty()) continue;
        x.t += a;
        const float milieu = x.t + float(x.pas.size()) * paroles::DT / 2;
        float mieux = 1.3f;
        int qui = -1;
        for (size_t i = 0; i < P.pistes.size(); i++) {
            const Piste& p = P.pistes[i];
            if (p.genre != prise::Ped || p.couche != n || p.ecartee || p.cles.empty() || milieu < p.debut || milieu > p.fin) continue;
            float s = 0;
            int m = 0;
            for (size_t k = 0; k < x.lieux.size(); k += 1 + x.lieux.size() / 12, m++) {
                const auto& l = x.lieux[k];
                auto it = std::upper_bound(p.cles.begin(), p.cles.end(), l.t + a, [](float t, const Cle& c) { return t < c.t; });
                const Cle& c = it == p.cles.begin() ? *it : it[-1];
                s += std::hypot(c.p[0] - l.p[0], c.p[1] - l.p[1], c.p[2] - l.p[2]);
                if (s > 1.3f * 13) break;
            }
            if (s / float(std::max(m, 1)) < mieux && m) mieux = s / float(m), qui = int(i);
        }
        if (qui < 0) continue;
        x.piste = qui;
        paroles::articuler(x);
        P.pistes[size_t(qui)].dits.push_back(int(P.phrases.size()));
        P.phrases.push_back(std::move(x));
    }
    for (Piste& p : P.pistes) std::sort(p.dits.begin(), p.dits.end(), [&](int u, int v) { return P.phrases[size_t(u)].t < P.phrases[size_t(v)].t; });
}
inline std::unique_ptr<Prise> chargerAvec(const std::wstring& dossier, const std::string& nom, const std::vector<Ajout>& ajouts, std::string& raison) {
    // Ses paroles, pendant que le reste se lit : une demi-seconde pour un clip de près de cinq minutes.
    const auto ecouter = [&](const std::string& x) { return std::async(std::launch::async, [c = dossier + L"\\" + std::wstring(x.begin(), x.end()) + L".voix"] { static const std::atomic<bool> non{false}; return paroles::lire(c, non); }); };
    auto dites = ecouter(nom);
    auto P = charger(dossier, nom, raison);
    if (auto l = dites.get(); P) repartir(*P, std::move(l), 0, 0, -1, 1e9f);
    int n = 0;
    for (const Ajout& x : ajouts) {
        n++;
        std::string pas;
        if (!P || P->version < 7) break;
        if (auto Q = charger(dossier, x.nom, pas); Q && Q->version == P->version) {
            // Coupée en deux, elle est là deux fois : chaque moitié a ses acteurs, le jeu n'en a qu'un de chaque.
            if (std::any_of(ajouts.begin(), ajouts.begin() + (n - 1), [&](const Ajout& y) { return y.nom == x.nom; })) Q->memeJeu = false, sansLeJeu(*Q);
            if (x.de > 0 || x.fin < Q->duree) rogner(*Q, x.de, x.fin);
            P->couches.push_back({x.nom, x.a, std::max(0.f, x.de), std::min(x.fin, Q->duree), n, std::move(Q->cams)});
            fusionner(*P, *Q, x.a, n);
            repartir(*P, ecouter(x.nom).get(), n, x.a, x.de, x.fin);
            if (const int k = sansChargement(*P, n); k && journal) journal(L"piste " + std::wstring(x.nom.begin(), x.nom.end()) + L" : " + std::to_wstring(k) + L" objets étaient le chargement d'un camion de passage");
        }
        else if (pas.empty()) pas = "autre version";
        if (!pas.empty() && journal) journal(L"piste " + std::wstring(x.nom.begin(), x.nom.end()) + L" laissée de côté");
    }
    if (P && n) laisserEnPlace(*P, true), jumeler(*P);  // comme pendant le tournage : sinon ce que le joueur y a renversé resterait debout
    return P;
}

/// Déballe la pose I d'une piste par-dessus la précédente.
inline void deballer(const Prise& P, Piste& p, int i, std::vector<Os>& v) {
    const uint32_t ou = p.poses[size_t(i)].ou;
    const uint8_t* d = P.o.data() + ou;
    uint16_t taille, n, premiers;
    memcpy(&taille, d - 2, 2), memcpy(&n, d + 4, 2), memcpy(&premiers, d + 6, 2);
    if (n > squelette::MAX_OS || size_t(9 + (n + 7) / 8) > taille) return;
    p.premiers = int16_t(premiers);
    if (v.size() != n || (d[8] && p.genre == prise::Ped)) v.assign(n, Os{});  // entière : rien ne reste d'une pose plus détaillée lue avant un retour en arrière
    const uint8_t *la = d + 9, *c = la + (n + 7) / 8, *fin = d + taille;
    for (int k = 0; k < n; k++)
        if (la[k / 8] >> (k % 8) & 1) {
            if (c + sizeof(squelette::OsCourt) > fin) return;
            squelette::OsCourt o;
            memcpy(&o, c, sizeof o), c += sizeof o;
            v[size_t(k)] = squelette::ouvrirOs(o, p.genre == prise::Objet ? squelette::PAS_OBJET : squelette::PAS_OS);
        }
}

/// Un objet que la prise plie est-il couché ou en morceaux ? Le tiroir d'une caisse qui s'ouvre, un ventilateur qui tourne : non, il se montre sans ses os plutôt
/// que de disparaître (les caisses d'un restaurant s'en allaient dès que le caissier les ouvrait).
inline bool renversee(const Prise& P, Piste& p) {
    if (p.renverse >= 0) return p.renverse == 1;
    p.renverse = 0;
    std::vector<Os> d, v;
    if (p.poses.empty()) return false;
    deballer(P, p, 0, d), v = d;
    const auto haut = [](const Os& o, float* r) { const float z[3]{0, 0, 1}; squelette::tourner(o.q, z, r); };
    for (int i = 1; i < int(p.poses.size()) && !p.renverse; i++) {
        deballer(P, p, i, v);
        if (v.size() != d.size()) { d = v; continue; }
        for (size_t k = 0; k < v.size(); k++) {
            if (!d[k].la || !v[k].la) continue;
            float a[3], b[3];
            haut(d[k], a), haut(v[k], b);
            const float x = v[k].p[0] - d[k].p[0], y = v[k].p[1] - d[k].p[1], z = v[k].p[2] - d[k].p[2];
            if (x * x + y * y + z * z > 0.6f * 0.6f || a[0] * b[0] + a[1] * b[1] + a[2] * b[2] < 0.77f) { p.renverse = 1; break; }  // 60 cm, ou penché de 40 degrés
        }
    }
    return p.renverse == 1;
}
/// Rotation B vue depuis A : l'angle autour de l'essieu (l'axe X d'une roue), et ce qui reste (le braquage) dans R.
inline float roule(const float* a, const float* b, float* r) {
    const float inv[4]{-a[0], -a[1], -a[2], a[3]};
    float q[4];
    squelette::multiplier(inv, b, q);
    const float n = std::sqrt(q[0] * q[0] + q[3] * q[3]);
    if (n < 0.2f) return memcpy(r, q, 16), 0;
    const float w[4]{-q[0] / n, 0, 0, q[3] / n};
    squelette::multiplier(w, q, r);
    if (r[3] < 0) for (int i = 0; i < 4; i++) r[i] = -r[i];
    return std::remainder(2 * std::atan2(q[0], q[3]), TOUR);
}
/// Au moment d'un choc, le jeu remet parfois tout le squelette d'une voiture à plat, le temps d'une image ou deux : ses roues de droite s'y retournent d'un
/// demi-tour, et la relecture les faisait passer de travers à l'aller et au retour. Ces poses-là s'en vont ; la suivante est réécrite entière,
/// puisqu'elle ne disait que ce qui changeait depuis elles.
inline int sansEclairs(Prise& P, Piste& p) {
    if (p.genre != prise::Voiture || p.poses.size() < 4) return 0;
    const size_t n = p.poses.size();
    auto tourne = [](const Os& a, const Os& b) {
        if (!a.la || !b.la) return false;
        // Ce qui reste du mouvement une fois ôté le roulement : le carré du sinus du demi-angle.
        const float y = a.q[3] * b.q[1] - a.q[1] * b.q[3] + a.q[0] * b.q[2] - a.q[2] * b.q[0], z = a.q[3] * b.q[2] - a.q[2] * b.q[3] + a.q[1] * b.q[0] - a.q[0] * b.q[1];
        return y * y + z * z > 0.64f;
    };
    std::vector<Os> v, w;
    std::vector<int> fois;  // ce qui tourne sans arrêt (un rotor, un ventilateur) ne compte pas
    int retournes = 0;
    for (size_t i = 0; i < n; i++) {
        w = v, deballer(P, p, int(i), v);
        if (!i || w.size() != v.size() || p.poses[i].forme != p.poses[i - 1].forme) { fois.resize(std::max(fois.size(), v.size())); continue; }
        for (size_t k = 0; k < v.size(); k++) if (memcmp(v[k].q, w[k].q, 16) && tourne(w[k], v[k])) fois[k]++, retournes++;
    }
    if (retournes < 4) return 0;
    const int trop = std::max(24, int(n / 20));
    std::vector<char> ote(n, 0);
    std::vector<Os> bonne;
    std::vector<std::pair<size_t, std::vector<Os>>> attente;
    auto autres = [&](const std::vector<Os>& x) {
        int c = 0;
        for (size_t k = 0; k < x.size() && k < bonne.size(); k++) c += fois[k] <= trop && memcmp(x[k].q, bonne[k].q, 16) && tourne(bonne[k], x[k]);
        return c;
    };
    std::vector<std::pair<size_t, std::vector<Os>>> refaire;
    v.clear();
    int otees = 0, forme = -2;
    for (size_t i = 0; i < n; i++) {
        deballer(P, p, int(i), v);
        const bool suite = p.poses[i].forme == forme && bonne.size() == v.size();
        if (suite && autres(v) >= 2 && (attente.empty() || p.poses[i].t - p.poses[attente[0].first].t < 0.2f)) { attente.push_back({i, {}}); continue; }
        if (suite && !attente.empty() && autres(v) < 2) {  // revenu comme avant : ce n'était qu'un éclair
            for (const auto& a : attente) ote[a.first] = 1, otees++;
            refaire.push_back({i, v});
        }
        attente.clear(), bonne = v, forme = p.poses[i].forme;
    }
    if (!otees) return 0;
    for (const auto& [i, x] : refaire) {
        std::vector<uint8_t> d(2 + 9 + (x.size() + 7) / 8);
        memcpy(d.data() + 2, P.o.data() + p.poses[i].ou, 8), d[10] = 1;
        for (size_t k = 0; k < x.size(); k++) {
            if (!x[k].la) continue;
            const squelette::OsCourt c = squelette::serrer(x[k]);
            d[11 + k / 8] |= uint8_t(1 << (k % 8));
            d.insert(d.end(), reinterpret_cast<const uint8_t*>(&c), reinterpret_cast<const uint8_t*>(&c) + sizeof c);
        }
        const uint16_t taille = uint16_t(d.size() - 2);
        memcpy(d.data(), &taille, 2);
        p.poses[i].ou = uint32_t(P.o.size() + 2), p.poses[i].entiere = true;
        P.o.insert(P.o.end(), d.begin(), d.end());
    }
    size_t k = 0;
    std::erase_if(p.poses, [&](const RefPose&) { return ote[k++] != 0; });
    return otees;
}

/// Entre deux poses, une roue peut faire plus d'un demi-tour (dès 80 km/h pour les autres voitures, gardées une image sur deux) : au plus
/// court, elle tournait à l'envers ou par à-coups, seulement pendant la lecture. La distance parcourue dit combien de tours elle a faits.
inline void compterTours(const Prise& P, Piste& p) {
    const size_t n = p.poses.size();
    if (p.genre != prise::Voiture || n < 4 || p.cles.size() < 2) return;
    auto en = [&](float t, float* o) {
        const size_t j = size_t(std::upper_bound(p.cles.begin(), p.cles.end(), t, [](float x, const Cle& c) { return x < c.t; }) - p.cles.begin());
        const Cle &a = p.cles[j ? j - 1 : 0], &b = p.cles[std::min(j, p.cles.size() - 1)];
        const float k = b.t > a.t ? std::clamp((t - a.t) / (b.t - a.t), 0.f, 1.f) : 0;
        for (int i = 0; i < 3; i++) o[i] = a.p[i] + (b.p[i] - a.p[i]) * k;
        o[3] = a.r[2];
    };
    // L'angle relevé est celui de l'image d'avant : dès que le jeu en sautait une pendant l'enregistrement, la roue ralentissait puis bondissait
    // (du simple au triple). QUAND : l'instant où chaque pose était vraie, à un retard constant près.
    std::vector<float> ecarts, quand(n);
    for (size_t i = 1; i < P.images.size(); i++) ecarts.push_back(P.images[i] - P.images[i - 1]);
    float retard = 0;
    if (!ecarts.empty()) std::nth_element(ecarts.begin(), ecarts.begin() + long(ecarts.size() / 2), ecarts.end()), retard = ecarts[ecarts.size() / 2];
    for (size_t i = 0; i < n; i++) {
        const float t = p.poses[i].t;
        const size_t j = size_t(std::lower_bound(P.images.begin(), P.images.end(), t - 0.0001f) - P.images.begin());
        quand[i] = j && j < P.images.size() && t - P.images[j - 1] < 0.25f ? P.images[j - 1] + retard : t;
    }
    std::vector<float> avance(n, 0);
    float loin = 0;
    for (size_t i = 0; i + 1 < n; i++) {
        if (p.poses[i + 1].t - p.poses[i].t > 1) continue;
        float a[4], b[4];
        en(quand[i] - retard, a), en(quand[i + 1] - retard, b);
        avance[i] = (b[1] - a[1]) * std::cos(a[3]) - (b[0] - a[0]) * std::sin(a[3]);
        loin = std::max(loin, std::fabs(avance[i]));
    }
    if (loin < 0.08f) return;  // elle ne roule presque pas
    std::vector<Os> v, w;
    std::vector<std::vector<float>> angles;  // par os : l'angle vu d'une pose à la suivante
    std::vector<float> biais;
    for (size_t i = 0; i < n; i++) {
        w = v, deballer(P, p, int(i), v);
        if (v.size() > angles.size()) angles.resize(v.size()), biais.resize(v.size(), 0);
        if (!i || w.size() != v.size() || p.poses[i].forme != p.poses[i - 1].forme) continue;
        for (size_t k = 0; k < v.size(); k++) {
            if (!v[k].la || !w[k].la || !memcmp(v[k].q, w[k].q, 16)) continue;
            float r[4];
            const float a = roule(w[k].q, v[k].q, r);
            if (angles[k].empty()) angles[k].assign(n, 0);
            angles[k][i - 1] = a, biais[k] += std::fabs(r[0]) + std::fabs(r[1]) + std::fabs(r[2]);
        }
    }
    std::vector<float> e;
    for (size_t k = 0; k < angles.size(); k++) {
        const auto& A = angles[k];
        float somme = 0;
        for (float a : A) somme += std::fabs(a);
        if (somme < 2 * TOUR || biais[k] > somme * 0.1f) continue;
        // Le rayon, et le sens, qui expliquent le mieux ce qui se voit.
        float bon = 0, mieux = 0.45f;
        for (float r = 0.2f; r < 0.6f; r += 0.004f)
            for (float s : {-1.f, 1.f}) {
                e.clear();
                for (size_t i = 0; i + 1 < n; i++)
                    if (A[i] && std::fabs(avance[i]) > 0.05f) e.push_back(std::fabs(std::remainder(s * avance[i] / r - A[i], TOUR)));
                if (e.size() < 6) continue;
                std::nth_element(e.begin(), e.begin() + long(e.size() / 2), e.end());
                if (e[e.size() / 2] < mieux) mieux = e[e.size() / 2], bon = s * r;
            }
        if (!bon) continue;
        Roue x{int(k), std::vector<int8_t>(n, 0), std::vector<float>(n, 0)};
        // Des tours possibles, ceux qui collent à la fois à la route et à son allure d'avant : une roue qui patine va bien plus vite que la route,
        // et passait alors pour une roue qui recule, une image par-ci par-là.
        float allure = 0;
        for (size_t i = 0; i + 1 < n; i++) {
            const float dt = std::max(0.001f, quand[i + 1] - quand[i]), route = avance[i] / bon / dt;
            if (!i || dt > 0.25f) allure = route;
            if (std::fabs(A[i]) <= 0.02f) { allure = 0; continue; }  // sans angle : elle est bloquée
            const long pres = std::lround((avance[i] / bon - A[i]) / TOUR);
            float moindre = 1e9f, prise_ = 0;
            for (long k_ = pres - 1; k_ <= pres + 1; k_++) {
                const float va = (A[i] + float(k_) * TOUR) / dt, cout = std::fabs(va - allure) + 1.1f * std::fabs(va - route);
                if (cout < moindre) moindre = cout, prise_ = va, x.tours[i] = int8_t(std::clamp(k_, -20L, 20L));
            }
            allure = prise_;
        }
        // De combien tourner chaque pose pour que l'angle soit celui de son instant.
        std::vector<double> C(n, 0);
        for (size_t d = 0, f; d < n; d = f + 1) {
            for (f = d; f + 1 < n && p.poses[f + 1].t - p.poses[f].t < 0.25f && p.poses[f + 1].forme == p.poses[f].forme && quand[f + 1] > quand[f]; f++)
                C[f + 1] = C[f] + A[f] + x.tours[f] * double(TOUR);
            if (f - d < 3) continue;
            for (size_t i = d, m = d; i <= f; i++) {
                while (m + 2 <= f && quand[m + 1] <= p.poses[i].t) m++;
                x.recale[i] = float(C[m] + (C[m + 1] - C[m]) * (double(p.poses[i].t) - quand[m]) / (double(quand[m + 1]) - quand[m]) - C[i]);
            }
        }
        p.roues.push_back(std::move(x));
    }
}

/// Comment ses voitures se tiennent sur leurs roues, modèle par modèle (ride_height.h) : d'après celles qui passent entières près de la caméra, en roulant.
inline void asseoir(const Prise& P) {
    const ULONGLONG m = GetTickCount64();
    assise::lireFichier();
    std::unordered_map<uint64_t, int> essais;
    int appris = 0;
    for (const Piste& q : P.pistes) {
        if (q.genre != prise::Voiture || q.ecartee || q.poses.size() < 20 || q.cles.size() < 4 || assise::connue(q.modele) || ++essais[q.modele] > 6) continue;
        if (GetTickCount64() - m > 1500) break;  // le prochain clip apprendra le reste
        Piste p;  // DEBALLER y note le compte des os : une à nous
        p.genre = q.genre, p.poses.assign(q.poses.begin(), q.poses.begin() + long(std::min<size_t>(q.poses.size(), 900)));
        appris += assise::apprendre(q.modele, int(p.poses.size()), [&](int i, std::vector<Os>& v) {
            deballer(P, p, i, v);
            const float t = p.poses[size_t(i)].t;
            for (const auto& [quand, e] : q.voitures) {
                if (quand > t) break;
                if (e.pneus || e.portes || e.carrosserie < 0.9f) return 0;
            }
            Vec a, b, r;
            placeEn(q, t - 0.15f, a, r), placeEn(q, t + 0.15f, b, r);
            return std::hypot(b.x - a.x, b.y - a.y) < 0.5f || std::fabs(r.x) > 0.3f || std::fabs(r.y) > 0.3f ? 0 : int(p.premiers);
        });
    }
    if (appris) assise::ecrireFichier();
    if (journal) journal(L"assises : " + std::to_wstring(appris) + L" modèles appris, " + std::to_wstring(assise::g_modeles.size()) + L" connus, " + std::to_wstring(GetTickCount64() - m) + L" ms");
}

/// Déballe l'état de tôle I par-dessus le précédent.
inline void deballerTole(const Prise& P, Piste& p, int i) {
    const uint8_t* d = P.o.data() + p.toles[size_t(i)].ou;
    uint16_t taille, n, os;
    memcpy(&taille, d - 2, 2), memcpy(&n, d + 4, 2), memcpy(&os, d + 6, 2);
    const size_t bits = 9 + (size_t(os) + 7) / 8, tete = bits + (size_t(n) + 7) / 8;
    if (tete > taille) return;
    p.points.resize(n), p.partis.resize(os);
    for (size_t k = 0; k < os; k++) p.partis[k] = d[9 + k / 8] >> (k % 8) & 1;
    const uint8_t *c = d + tete, *fin = d + taille;
    for (size_t k = 0; k < n; k++)
        if (d[bits + k / 8] >> (k % 8) & 1) {
            if (c + 6 > fin) return;
            memcpy(p.points[k].p, c, 6), c += 6;
        }
}

// ---------------------------------------------------------------- les ordres de l'interface
struct Ordres {
    std::mutex verrou;
    std::unique_ptr<Prise> neuve;     // chargée, à jouer
    double aller = -1;                // -1 : rien de demandé
    int jouer = -1;
    bool fermer = false;
    bool sortir = false;              // l'éditeur se ferme : ramener le joueur dans sa partie, puis le dire
    ULONGLONG demandee = 0;           // quand la page a demandé une prise ; 0 : elle l'a refermée
    bool attendre = false;            // le clip affiché s'en va
    std::vector<std::function<void()>> reglages;  // ceux du morceau suivant, pour quand il sera parti
};
inline Ordres ordres;
/// Un réglage du montage. Tant que le clip d'avant est à l'écran, il garde les siens : oubliés dès la demande, ses lampes s'éteignaient, son heure, sa
/// caméra et ses couleurs revenaient à celles de la prise pendant que l'on chargeait le suivant, et sur la dernière image gardée.
template <class F> void regler(F f) {
    {
        std::lock_guard<std::mutex> g(ordres.verrou);
        if (ordres.attendre) return void(ordres.reglages.push_back(std::move(f)));
    }
    f();
}
inline void reglerEnfin() {
    for (std::vector<std::function<void()>> l;; l.clear()) {
        {
            std::lock_guard<std::mutex> g(ordres.verrou);
            l.swap(ordres.reglages);
            if (l.empty()) return void(ordres.attendre = false);
        }
        for (const auto& f : l) f();
    }
}
inline std::thread chargeur;
inline std::atomic<int> tour{0};
inline std::atomic<bool> enPanne{false}, enChargement{false};
inline std::atomic<int> fibres{0};
constexpr int FIBRES = 24;                 // combien font apparaître les acteurs en même temps
inline std::function<void(const std::string&)> annoncer;
inline HMODULE module_;
inline std::atomic<int> g_montrer{-1};     // la piste dont la page veut le contour
/// Ce que la page veut écrire dans l'image : « etiquettes <hauteur de l'image dans la page> <point choisi de la caméra> <celui de la lumière> <clé>=<texte> … ».
/// Clés : c<rang> une caméra du passage, c-1 celle de l'enregistrement, l<rang> une lumière, s ce qui est choisi dans la scène.
struct Noms { float haut = 900; int pointCamera = -1, pointLumiere = -1, pointArtifice = -1; std::unordered_map<std::string, std::string> textes; };
inline std::mutex g_verrouNoms;
inline Noms g_noms;
inline std::atomic<int> g_nomsVersion{0};
inline void lireNoms(const std::string& a) {
    Noms n;
    int ou = 0;
    if (sscanf_s(a.c_str(), "%f %d %d %d%n", &n.haut, &n.pointCamera, &n.pointLumiere, &n.pointArtifice, &ou) < 4) return;
    n.haut = std::clamp(n.haut, 100.f, 5000.f);
    for (size_t i = size_t(ou); i < a.size() && n.textes.size() < 400;) {
        const size_t j = std::min(a.find(' ', i + 1), a.size()), e = a.find('=', i);
        if (e != std::string::npos && e < j) {
            std::string t;
            for (size_t k = e + 1; k < j; k++) {
                if (a[k] == '%' && k + 2 < j + 0 + 1 && k + 2 < a.size()) { const char h[3]{a[k + 1], a[k + 2], 0}; t += char(strtol(h, nullptr, 16)), k += 2; } else t += a[k];
            }
            n.textes[a.substr(i + 1, e - i - 1)] = t;
        }
        i = j;
    }
    std::lock_guard<std::mutex> g(g_verrouNoms);
    g_noms = std::move(n), g_nomsVersion++;
}
inline std::atomic<bool> g_sansPile{false};  // labo
inline std::atomic<bool> g_sansRepere{false};  // plein écran : on ne montre pas ce qui est choisi
inline std::mutex g_verrouNote;            // labo : le dernier contour envoyé
inline bool g_noter = false;
inline std::string g_note;
/// Ceux qu'une relecture a créés ou gardés : le jeu les dit de mission comme ceux d'un menu, mais ils ne sont à personne. Une clé porte
/// sa génération : jamais deux fois la même.
inline std::unordered_set<uint64_t> g_passees;
inline float g_flash[2]{0, 2.2f};  // la force du flash (en puissances de dix) à 0 %, et ce qu'elle gagne jusqu'à 100 %
inline std::atomic<bool> g_levres{true};    // labo : les lèvres d'après la voix
inline std::atomic<uint32_t> g_cachees{0};  // les couches que la page a cachées, une par bit
struct Visee { bool la = false, clic = false; float x = 0, y = 0; int apres = -1; };  // apres : reclic au même endroit, on veut celui d'en dessous
inline std::mutex g_viseesVerrou;
inline Visee g_visees[2];                  // ce que la souris survole dans l'image, et ce sur quoi elle clique
inline std::atomic<bool> g_scene{false};   // la page demande la liste de ce que contient la prise
inline std::atomic<bool> enMarche{false};  // le temps du jeu coule : la prise joue, ou les vêtements se posent
inline std::atomic<bool> affiner{false};     // à l'arrêt, le temps coule un peu : un passant dont la caméra s'approche attend ses détails (Lecteur::grossiers)
inline std::atomic<float> tempsVa{1.0f};    // et à quelle vitesse : celle du passage pendant qu'il joue, pour que tissu, fumée et ciel ralentissent avec lui

/// À quelle vitesse la prise défile, choisie au montage : V (fois la normale) à l'instant T de la prise, en ligne droite d'un point au
/// suivant ; et l'instant où s'arrête ce passage du film (0 : aucun), que la lecture ne dépasse pas : la page enchaîne.
struct Defilement {
    std::vector<std::pair<float, float>> cles;
    std::vector<double> film;  // le temps de film passé à chaque point, depuis le premier
    float fin = 0;
    /// Le temps de film entre deux points où la vitesse va en ligne droite.
    static double passe(double t0, double v0, double t1, double v1) {
        return std::fabs(v1 - v0) < 1e-6 ? (t1 - t0) / v0 : (t1 - t0) * std::log(v1 / v0) / (v1 - v0);
    }
    /// Le temps de film à l'instant T de la prise, depuis une origine qui ne change pas (cameras.h).
    double duree(float t) const {
        if (cles.empty()) return t;
        const size_t i = size_t(std::upper_bound(cles.begin(), cles.end(), t, [](float x, const auto& c) { return x < c.first; }) - cles.begin());
        if (!i) return (double(t) - cles[0].first) / cles[0].second;
        const auto& [t0, v0] = cles[i - 1];
        return film[i - 1] + (i == cles.size() ? (double(t) - t0) / v0 : passe(t0, v0, t, a(t)));
    }
    float a(float t) const {
        if (cles.empty()) return 1;
        const auto i = std::upper_bound(cles.begin(), cles.end(), t, [](float x, const auto& c) { return x < c.first; });
        if (i == cles.begin()) return i->second;
        if (i == cles.end()) return cles.back().second;
        const auto& [t0, v0] = i[-1];
        return i->first > t0 ? v0 + (i->second - v0) * (t - t0) / (i->first - t0) : i->second;
    }
};
inline std::mutex g_verrouDefilement;
inline Defilement g_defilement;
inline std::atomic<float> vitesse{1.0f};  // la dernière donnée par defiler
constexpr float VITESSE_MIN = 0.1f, VITESSE_MAX = 10.0f;
/// « vitesse <fin> <t>,<v>;… » ; seul : comme enregistré.
inline void lireVitesse(const std::string& a) {
    Defilement d;
    d.fin = std::max(0.f, strtof(a.c_str(), nullptr));
    if (size_t i = a.find(' '); i != std::string::npos) {
        for (i++; i < a.size() && d.cles.size() < 4000;) {
            const size_t f = std::min(a.find(';', i), a.size());
            float t = 0, v = 0;
            if (sscanf_s(a.substr(i, f - i).c_str(), "%f,%f", &t, &v) == 2 && std::isfinite(t + v) && (d.cles.empty() || t >= d.cles.back().first))
                d.cles.push_back({t, std::clamp(v, VITESSE_MIN, VITESSE_MAX)});
            i = f + 1;
        }
    }
    for (size_t i = 0; i < d.cles.size(); i++)
        d.film.push_back(!i ? 0 : d.film[i - 1] + (d.cles[i].first > d.cles[i - 1].first ? Defilement::passe(d.cles[i - 1].first, d.cles[i - 1].second, d.cles[i].first, d.cles[i].second) : 0));
    std::lock_guard<std::mutex> g(g_verrouDefilement);
    g_defilement = std::move(d);
}
/// L'instant de la prise DT secondes après T.
inline float defiler(float t, float dt) {
    std::lock_guard<std::mutex> g(g_verrouDefilement);
    const Defilement& d = g_defilement;
    const bool dedans = d.fin > 0 && t <= d.fin;
    float v = d.a(t);
    for (int i = 0; i < 4 && !d.cles.empty(); i++) v = d.a(t + d.a(t) * dt / 8), t += v * dt / 4;  // elle change pendant l'image
    if (d.cles.empty()) t += dt;
    vitesse = v;
    return dedans ? std::min(t, d.fin) : t;
}
/// Un écart entre deux passages plus grand que ce que fait la lecture, même accélérée.
inline bool bond(float d) { return std::fabs(d) > 0.3f * std::max(1.f, float(vitesse)); }

/// Les phares et les néons réglés au montage : « feux <n>,<t>,<p|n>,<valeur>;… », au temps du clip. Chacun vaut jusqu'au suivant du même véhicule.
/// p : 0 éteints, 1 allumés, 2 pleins phares ; n (néons) et g (gyrophares) : 0 ou 1 ; -1 : comme dans l'enregistrement, à partir de là. v : gardé neuf (pristine.h), sur tout le clip.
struct Reglage { float t; int masque, valeur; bool prise = false; };
inline std::mutex g_verrouFeux;
inline std::unordered_map<int, std::vector<Reglage>> g_feux;
inline void lireFeux(const std::string& a) {
    std::unordered_map<int, std::vector<Reglage>> l;
    std::unordered_set<int> neufs;
    std::istringstream s(a);
    for (std::string x; std::getline(s, x, ';');) {
        int n = 0, v = 0;
        float t = 0;
        char q = 0;
        if (sscanf_s(x.c_str(), "%d,%f,%c,%d", &n, &t, &q, 1u, &v) != 4 || n < 0 || !std::isfinite(t)) continue;
        if (q == 'p') l[n].push_back({t, feux::Phares | feux::Pleins | feux::Arriere, v <= 0 ? 0 : v == 1 ? feux::Phares : feux::Phares | feux::Pleins, v < 0});
        else if (q == 'n') l[n].push_back({t, feux::Neons, v > 0 ? feux::Neons : 0, v < 0});
        else if (q == 'g') l[n].push_back({t, feux::Gyrophares, v > 0 ? feux::Gyrophares : 0, v < 0});
        else if (q == 'v' && v) neufs.insert(n);
    }
    for (auto& [n, r] : l) std::stable_sort(r.begin(), r.end(), [](const Reglage& x, const Reglage& y) { return x.t < y.t; });
    neuve::vouloir(std::move(neufs));
    std::lock_guard<std::mutex> g(g_verrouFeux);
    g_feux.swap(l);
}

/// « ouvrir <nom> [<t> [<jouer 0|1> [#<numéro>]]] [<piste>@<instant>[@<de>@<fin>] …] », « jouer », « pause », « aller <t> », « fermer » (fil de l'interface) ;
/// le numéro revient avec chaque nouvelle de cette ouverture : le même clip se rouvre dès que ses pistes changent, et l'ancien parle encore ;
/// « scene » : la liste de ce que contient la prise ; « montrer <n|-1> » : le contour de l'un d'eux.
/// Pendant qu'une prise se charge, « aller » et « jouer » valent déjà pour elle : l'ancienne ne bouge plus.
/// « film … » : l'export (export_frames.h).
inline void ordre(const std::string& l) {
    const size_t s = l.find(' ');
    const std::string o = l.substr(0, s);
    std::string a = s == std::string::npos ? "" : l.substr(s + 1);
    // « couche <nom> <départ> <fin> <véhicule|-1> [<piste>@<instant> …] » : ajouter une piste à ce clip (added_track.h) ; seul : on renonce.
    const bool tournage = o == "couche";
    if (tournage && a.empty()) return void(couche::phase ? couche::maintenu = true : false);
    if (tournage && a == "appui") return void(couche::frappe = true);  // le bouton, pour les essais
    if (o == "cachees") return regler([n = uint32_t(strtoul(a.c_str(), nullptr, 10))] { g_cachees = n; });
    const auto oublier = [] { g_cachees = 0, ambiance::oublier(), cameras::oublier(), lumieres::oublier(), artifices::oublier(), lireVitesse(""), lireFeux(""); };
    if (o == "ouvrir" || tournage) {
        double depart = 0, fin = 0;
        int jouer = 0, voiture = -1, numero = 0;
        std::vector<Ajout> ajouts;
        if (const size_t e = a.find(' '); e != std::string::npos) {
            if (tournage) sscanf_s(a.c_str() + e, "%lf %lf %d", &depart, &fin, &voiture);
            else sscanf_s(a.c_str() + e, "%lf %d #%d", &depart, &jouer, &numero);
            ajouts = lireAjouts(a.substr(e));
            a.resize(e);
        }
        if (a.empty() || a.find_first_not_of("0123456789-_") != std::string::npos) return;  // un nom de prise, rien d'autre
        if (tournage) couche::oublier(), couche::phase = couche::Installe;
        g_montrer = -1;
        const int n = ++tour;
        if (chargeur.joinable()) chargeur.join();
        {
            std::lock_guard<std::mutex> g(ordres.verrou);
            ordres.neuve.reset(), ordres.aller = depart, ordres.jouer = jouer, ordres.fermer = false, ordres.demandee = GetTickCount64();
            ordres.attendre = true, ordres.reglages.push_back(oublier);  // la page redit aussitôt ce que veut le morceau
            enChargement = true;
        }
        chargeur = std::thread([=] {
            std::string raison;
            auto p = chargerAvec(prise::dossier, a, ajouts, raison);
            if (n != tour) return;
            if (tournage && p && p->version < 7) p.reset(), raison = "ce clip est trop ancien pour recevoir une piste";
            if (tournage && p) laisserEnPlace(*p, true), p->tournage = true, p->de = float(depart), p->jusqua = fin > depart ? float(fin) : p->duree, p->voiture = voiture;
            if (tournage && !p) couche::phase = couche::Rien;
            if (p) p->numero = numero;
            std::lock_guard<std::mutex> g(ordres.verrou);
            if (!p) ordres.aller = -1, ordres.jouer = -1, ordres.fermer = true, enChargement = false;
            ordres.neuve = std::move(p);
            if (!ordres.neuve && annoncer) annoncer((tournage ? "couche x " : "lecture x #" + std::to_string(numero) + " ") + raison);
        });
        return;
    }
    if (o == "film") return video::ordre(a);
    if (o == "timbres") {  // timbres [<effet>,<t>,<d>,<force>,<entrée>,<sortie>,<sur>;…] : les effets posés sur les sons du film (audio_effects.h)
        auto l = std::make_shared<const timbre::Liste>(timbre::lire(a));
        std::lock_guard<std::mutex> g(ecoute::g_verrou);
        ecoute::g_timbres = std::move(l);
        return;
    }
    if (o == "montrer") return void(g_montrer = a.empty() ? -1 : atoi(a.c_str()));
    if (o == "scene") return void(g_scene = true);
    if (o == "viser") {
        Visee v;
        int clic = 0;
        if (sscanf_s(a.c_str(), "%f %f %d %d", &v.x, &v.y, &clic, &v.apres) < 3) return;
        v.la = true, v.clic = clic != 0;
        std::lock_guard<std::mutex> g(g_viseesVerrou);
        return void(g_visees[v.clic] = v);
    }
    if (o == "traces") return void(pneus::g_force = std::clamp(float(atof(a.c_str())), 0.f, 1.f));
    if (o == "monde") return regler([a] { ambiance::lireMonde(a); });
    if (o == "effets") return regler([a] { ambiance::lireEffets(a); });
    if (o == "vitesse") return regler([a] { lireVitesse(a); });
    if (o == "feux") return regler([a] { lireFeux(a); });
    if (o == "nue") return void(g_sansRepere = a == "1");
    if (o == "etiquettes") return lireNoms(a);
    if (o == "cameras" || o == "voirCameras" || o == "guide" || o == "libre" || o == "pencher" || o == "champ" || o == "piloter") return regler([o, a] { cameras::ordre(o, a); });
    if (o == "lumieres" || o == "voirLumieres") return regler([o, a] { lumieres::ordre(o, a); });
    if (o == "artifices" || o == "voirArtifices") return regler([o, a] { artifices::ordre(o, a); });
    if (cameras::ordre(o, a) || artifices::ordre(o, a) || gizmo::ordre(o, a)) return;
    std::lock_guard<std::mutex> g(ordres.verrou);
    if (o == "sortir") ordres.sortir = true;
    if (o == "fermer" || o == "sortir") {
        const auto cacher = [] { lumieres::g_montrer = artifices::g_montrer = cameras::g_guide = false; };
        g_montrer = -1, cacher(), ordres.attendre = true, ordres.reglages.push_back([=] { oublier(), cacher(); });
        ++tour, ordres.demandee = 0, ordres.fermer = true, ordres.neuve.reset(), enChargement = false;
    }
    else if (o == "jouer") ordres.jouer = 1;
    else if (o == "pause") ordres.jouer = 0;
    else if (o == "aller") ordres.aller = std::max(0.0, atof(a.c_str()));
}

// ---------------------------------------------------------------- les apparitions (plusieurs fibres, même fil que le lecteur)
struct Demande { int session, piste; uint64_t modele; uint8_t genre; Vec p; float cap; uint32_t tenue; bool doublure = false, epave = false; Entite comme{}; std::vector<uint32_t> pieces{}; std::string plaque{};
                 Entite deja{}; bool neuf = false; uint32_t version = 0, arme = 0; bool chargeur = false; bool rangee = false, enScene = false; std::vector<allure::Piece> porte{};
                 std::vector<VhCorps> corps{}; bool mienne = false; uint64_t tete = 0; uint32_t nom = 0; bool sansTete = false;
                 uint64_t chez = 0; float canon = 0; std::vector<monture::Piece> monture{};  // une arme : le modèle à qui la donner, le canon et les pièces voulus (voir Piste)
                 std::vector<allure::Piece> aPart{}; bool plaqueInventee = false; float quand = 0; int graine = -1; };  // quand : l'instant de la prise dont il prend l'aspect ; sansTete : faute de tête à décoiffer, refait d'après son modèle ; mienne : le véhicule que l'on donne au joueur pour une piste ajoutée
                 // deja : il est là, à habiller ; neuf : le lecteur ne le connaît pas encore
struct Livree { int session, piste; Entite e; bool ok; uint64_t modele; uint8_t genre; bool doublure, modeleLa, neuf, complet = false; int manque = 0; bool epave = false; std::vector<allure::Piece> aPart{}; float quand = 0; };  // complet : refusé tout de suite, le script tient déjà trop d'acteurs
/// Une création demandée à ViceHook. Il attend que le jeu dise « fini », 300 images au plus ; parfois le jeu ne le dit jamais
/// alors que l'acteur est là. Jusqu'à la 1.7.3, personne ne le récupérait : 122 personnages perdus en une heure, plus que ce
/// que le jeu permet, et plus aucun ne venait dans les clips suivants.
struct Attente { Demande d; ULONGLONG depuis = 0, vu = 0; Entite e{}; bool livree = false, finie = false; };
inline std::list<Attente> attentes;
inline std::unordered_set<uint64_t> adoptes;
inline std::unordered_set<uint64_t> g_dejaLa;  // ce que le jeu avait avant l'ouverture : pas au clip
inline uint64_t g_naitModele = 0;              // le modèle que le menu est en train de créer
struct Mesure { long n = 0; double total = 0; void ajouter(double x) { n++, total += x; } double moyenne() const { return n ? total / double(n) : 0; } };
inline std::unordered_set<uint64_t> g_enPreparation;  // arrivés, mais pas encore remis au lecteur
inline std::unordered_set<uint64_t> g_scripts, g_modelesDemandes;  // au nom de qui le jeu a mis ce que l'on a créé ; et de quels modèles
constexpr uint64_t A_QUEL_SCRIPT = 0x5B4D4934A2E49B9E;
inline Mesure g_naissance[2], g_annonce;  // de la demande à l'acteur présent, puis de là à ce que ViceHook le dise (ms)
inline int g_adoptions, g_tardifs;
inline std::deque<Demande> aFaire;
inline std::vector<Livree> livrees;
inline int session, enAttente;
inline std::atomic<bool>* g_arret;  // l'arrêt du script

/// Les modèles à ne jamais rendre au jeu. Rendu puis laissé loin de la caméra, un véhicule passe en version allégée ; chez ceux-là,
/// habillés de pièces de la prise, le corps du squelette disparaît (une berline habillée en taxi, le seul des 79 modèles essayés, 20 fois
/// sur 29 ; gardé par le script, 0 sur 16). Un modèle pris sur le fait s'ajoute tout seul, et reste d'une partie à l'autre.
inline std::unordered_set<uint64_t> fragiles{0xbf0a70c52349c98f};
inline std::wstring g_fragiles;  // le fichier
inline void lireFragiles(const std::wstring& chemin) {
    g_fragiles = chemin;
    std::ifstream f(chemin.c_str());
    for (std::string x; f >> x;) if (const uint64_t m = strtoull(x.c_str(), nullptr, 16)) fragiles.insert(m);
}
inline void retenirFragile(uint64_t modele) {
    if (!modele || !fragiles.insert(modele).second || g_fragiles.empty()) return;
    char t[24];
    snprintf(t, sizeof t, "%llx\n", (unsigned long long)modele);
    std::ofstream(g_fragiles.c_str(), std::ios::app) << t;
}
/// Prend une entité au nom du script. Vrai si elle est à nous. Le jeu a refusé trois entités de suite après un saut dans un clip chargé, et ViceHook coupe alors
/// la fonction jusqu'au redémarrage : après un refus, elle sert une fois sur une entité déjà à nous, ce qui rompt la série, et l'entité refusée attend. Sans
/// entité à nous, jamais de troisième essai.
inline std::unordered_map<uint64_t, ULONGLONG> g_refuses;
inline std::deque<Entite> g_nees;  // nos dernières créations
inline int g_refus = 0, g_deSuite = 0;
// Les places de script (listes::placesDeScript) : sans aucune de libre, le jeu s'arrête net, et il en prend aussi pour lui, sur ses propres fils. Avec 32
// visées, il n'en est resté que 27, puis 16, puis zéro : on en vise le double, on ne crée plus rien sous 48, et on ne reprend plus rien au jeu sous 40 :
// retirer passe ainsi avant créer. Ce qui ne peut pas attendre a droit aux suivantes, jusqu'à 16.
constexpr int LIBRES = 48, AISE = 64, MENAGE = 40, PRESSE = 16;
inline int g_prises = 0, g_auPlusJuste = 1 << 20;
inline std::unordered_set<uint64_t> g_freinees;
inline std::unordered_set<uint64_t> g_ecartes;  // ceux que le jeu ne nous a pas encore laissés, cachés exprès : à ne pas remontrer
inline std::unordered_set<uint64_t> g_partants;  // DELETE_ENTITY envoyé : ils existent encore un instant, à moitié défaits
inline bool parti(const Entite& e) {
    if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) return false;
    const uint64_t c = prise::Enregistreur::cle(e);
    return g_ecartes.erase(c), g_partants.erase(c), true;
}
inline bool aLEtroit(int mini = MENAGE) {
    const int f = listes::placesDeScript();
    if (f >= 0) g_auPlusJuste = std::min(g_auPlusJuste, f);
    return f >= 0 && f - enAttente < mini;
}
/// Ceux qui venaient de tirer quand le clip s'est fermé : cachés, ils partent à cette heure du jeu (Lecteur::garderTireurs).
inline std::vector<std::pair<Entite, int>> g_tireurs;
inline bool tireurTenu(uint64_t k) { return std::any_of(g_tireurs.begin(), g_tireurs.end(), [&](const auto& x) { return prise::Enregistreur::cle(x.first) == k; }); }
inline Entite notre(const Entite& sauf) {
    for (auto it = g_nees.rbegin(); it != g_nees.rend(); ++it)
        if (!(*it == sauf) && !tireurTenu(prise::Enregistreur::cle(*it)) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, *it) && vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, *it)) return *it;
    return {};
}
inline bool rompre(const Entite& sauf) {
    const Entite x = notre(sauf);
    if (x) vh::appel(jeu::SET_ENTITY_AS_MISSION_ENTITY, x, true, true), g_deSuite = 0;
    return bool(x);
}
inline bool prendre(const Entite& e, const wchar_t* qui, bool presse = false) {
    if (vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e)) return true;
    const uint64_t c = prise::Enregistreur::cle(e);
    if (aLEtroit(presse ? PRESSE : MENAGE)) return g_freinees.insert(c), false;
    if (const auto it = g_refuses.find(c); it != g_refuses.end() && GetTickCount64() < it->second) return false;
    if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) || (g_deSuite >= 2 && !rompre(e))) return false;
    vh::appel(jeu::SET_ENTITY_AS_MISSION_ENTITY, e, true, true);
    if (vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e)) return g_deSuite = 0, g_prises++, g_refuses.erase(c), true;
    g_refuses[c] = GetTickCount64() + 2000;
    g_deSuite++, rompre(e);
    if (g_refus++ < 20 && journal) journal(std::wstring(L"le jeu refuse de nous laisser une entité (") + qui + L")");
    return false;
}
/// Le jeu ne supprime que ce que le script tient : un acteur rendu au jeu est repris d'abord. Vrai s'il est bien parti.
inline bool supprimer(Entite e) {
    if (parti(e)) return true;
    if (population::lire(e) == population::Rediffusion) population::mettre(e, population::Passant);
    if (squelette::sansCorps(e)) return false;  // le jeu le retirera lui-même
    const uint64_t c = prise::Enregistreur::cle(e);
    if (!prendre(e, L"suppression")) {
        if (parti(e)) return true;
        if (g_ecartes.count(c) && vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);  // le jeu remontre parfois ce qu'on cache
        return false;
    }
    g_passees.insert(c), g_partants.insert(c);
    Entite x = e;
    vh::appel(jeu::DELETE_ENTITY, &x);
    return parti(e);
}
/// Pas retiré parce que le jeu ne nous l'a pas laissé. Les autres sont en train de partir, ou n'ont plus de corps : on n'y touche plus.
inline bool refuse(const Entite& e) {
    return !g_partants.count(prise::Enregistreur::cle(e)) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) && !squelette::sansCorps(e) && !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e);
}
/// En attendant que le jeu nous laisse le retirer : ni vu, ni touché, et il ne tombe pas.
inline void ecarter(const Entite& e, int genre) {
    vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
    if (!refuse(e)) return;
    g_ecartes.insert(prise::Enregistreur::cle(e));
    if (genre < 2) vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
}
/// On renonce à le retirer : que sa place revienne au moins au jeu.
inline void rendrePlace(const Entite& e) {
    g_ecartes.erase(prise::Enregistreur::cle(e)), g_partants.erase(prise::Enregistreur::cle(e));
    if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) || squelette::sansCorps(e) || !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e)) return;
    const bool fige = vh::appel<bool>(jeu::IS_ENTITY_FROZEN, e);
    Entite x = e;  // la fonction efface la poignée qu'on lui passe
    vh::appel(vh::appel<bool>(jeu::IS_ENTITY_A_VEHICLE, e) ? jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED : vh::appel<bool>(jeu::IS_ENTITY_A_PED, e) ? jeu::SET_PED_AS_NO_LONGER_NEEDED : jeu::SET_OBJECT_AS_NO_LONGER_NEEDED, &x);
    if (fige) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);  // le rendre au jeu le dégèle dans l'appel même
}
inline void cacherTireur(const Entite& e, int m) {
    vh::appel(jeu::STOP_ENTITY_FIRE, e, true, true);
    vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
    g_tireurs.push_back({e, m});
}
/// Allégé malgré tout par le jeu, il part tout de suite : c'est vivant et incomplet qu'il est dangereux.
inline void laisserTireurs(bool tous = false) {
    if (g_tireurs.empty()) return;
    const int m = vh::appel<int>(jeu::GET_GAME_TIMER);
    std::erase_if(g_tireurs, [&](auto& x) {
        if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, x.first)) return true;
        if (m < x.second && !allure::complet(x.first)) {
            x.second = m;
            if (journal) journal(L"tireur caché devenu incomplet, supprimé tout de suite");
        }
        vh::appel(jeu::SET_ENTITY_VISIBLE, x.first, false);  // le jeu remontre parfois ce qu'on cache
        if (m > x.second + 30000 && !refuse(x.first)) return rendrePlace(x.first), true;
        return (tous || m >= x.second) && supprimer(x.first);
    });
}
inline void laisserTireursEnPanne(bool tous = false) {
    __try {
        laisserTireurs(tous);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_tireurs.clear();
    }
}
/// Un script du jeu retient la voiture du joueur et la recrée à son retour d'un clip lointain, même si elle n'est jamais partie : les deux se
/// chevauchaient et s'abîmaient. Celle qui n'y était pas avant, au même modèle et à la même plaque, est de trop si le joueur est dans l'autre.
struct Jumelle {
    uint64_t modele = 0;
    char plaque[16]{};
    Vec ou{};
    std::unordered_set<uint64_t> avant;
    int fin = 0, vu = 0;  // à l'horloge du jeu : en pause, il ne recrée rien
    int retirees = 0;
    bool armee = false;
    template <class F>
    void pareilles(F f) const {
        static std::vector<Entite> v(4096);
        const int n = listes::toutes(1, v.data(), int(v.size()));
        for (int i = 0; i < n; i++) {
            char p[16];
            const Entite e = v[size_t(i)];
            if (d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), ou) < 12 * 12 && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e) == modele && listes::plaque(e, p) && !memcmp(p, plaque, 8)) f(e);
        }
    }
    /// Un clip lointain s'ouvre : quelle voiture a le joueur, et lesquelles lui ressemblent déjà.
    void partir(const Entite& moi) {
        fin = 0;
        if (armee) return;  // un clip après l'autre : c'est le premier départ qui compte
        const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false);
        avant.clear();
        if (!v || !listes::plaque(v, plaque) || !plaque[0]) return;
        modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, v), ou = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, v, false), armee = true;
        pareilles([&](const Entite& e) { avant.insert(prise::Enregistreur::cle(e)); });
    }
    /// Sans clip ouvert, à chaque passage : les quatre-vingt-dix secondes de jeu qui suivent le dernier (il l'a recréée une fois plus de dix secondes après).
    void surveiller(const Entite& moi) {
        if (!armee) return;
        const int t = vh::appel<int>(jeu::GET_GAME_TIMER);
        if (!fin) fin = t + 90000, vu = t;
        if (t > fin) return void(armee = false);
        if (t - vu < 200) return;
        vu = t;
        const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false);
        if (!v || vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, v) != modele) return;
        std::vector<Entite> l;
        pareilles([&](const Entite& e) { if (!(e == v) && !avant.count(prise::Enregistreur::cle(e))) l.push_back(e); });
        if (retirees && l.empty() && journal) journal(L"voiture du joueur recréée en double par le jeu : la deuxième est retirée");
        retirees = int(l.size());  // partie au passage suivant : on ne le dit qu'une fois vérifié
        for (const Entite& e : l) supprimer(e);
    }
};
inline Jumelle g_jumelle;
/// Sa voiture détruite dans la scène, un script du jeu lui en pose une neuve à côté pendant qu'il regarde le clip, même tout près et à pied : il la
/// trouvait en double en sortant. Est de trop celle du même modèle que la sienne, née depuis l'ouverture, tenue par un script qui n'est pas
/// le nôtre, à moins de 30 m de l'originale, et que personne ne conduit.
inline std::unordered_set<uint64_t> g_duMenu;  // les véhicules que le joueur a sortis du menu (garage.h) : à lui, même pendant une piste
inline uint64_t g_notreScript = 0;             // celui qui tient ce que ViceCut crée (et tout autre mod de ViceHook)
struct Recreee {
    static constexpr uint64_t SCRIPT_DE = 0x5B4D4934A2E49B9E;
    std::vector<std::pair<Entite, uint64_t>> siennes;  // et leur modèle
    std::unordered_set<uint64_t> avant;
    int fin = 0, vu = 0;
    bool armee = false;
    template <class F>
    static void toutes(F f) {
        static std::vector<Entite> v(4096);
        const int n = listes::toutes(1, v.data(), int(v.size()));
        for (int i = 0; i < n; i++) f(v[size_t(i)]);
    }
    void partir() {
        fin = 0;
        if (armee) return;  // un clip après l'autre : c'est le premier départ qui compte
        armee = true, siennes.clear(), avant.clear();
        toutes([&](const Entite& e) { avant.insert(prise::Enregistreur::cle(e)); });
    }
    void sienne(const Entite& e) {
        if (!armee || !e || !avant.count(prise::Enregistreur::cle(e)) || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) return;
        if (std::none_of(siennes.begin(), siennes.end(), [&](const auto& x) { return x.first == e; })) siennes.push_back({e, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e)});
    }
    void surveiller() {
        if (!armee) return;
        const int t = vh::appel<int>(jeu::GET_GAME_TIMER);
        if (!fin) fin = t + 90000, vu = 0;
        if (t > fin || siennes.empty()) return void(armee = false);
        if (vu && t - vu < 500) return;
        vu = t;
        std::vector<Entite> l;
        toutes([&](const Entite& e) {
            const uint64_t k = prise::Enregistreur::cle(e);
            if (avant.count(k) || g_passees.count(k) || g_duMenu.count(k) || population::g_ou <= 0 || population::lire(e) != population::Mission) return;
            const uint64_t modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), script = vh::appel<uint64_t>(SCRIPT_DE, e);
            if (!script || script == g_notreScript || vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, e, -1)) return;
            const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
            for (const auto& [o, m] : siennes)
                if (m == modele && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, o) && d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, o, false), p) < 30 * 30) return void(l.push_back(e));
        });
        for (const Entite& e : l) {
            const bool partie = supprimer(e);
            if (!partie && aLEtroit()) continue;
            if (journal) journal(std::wstring(L"voiture du joueur recréée par le jeu à côté de la sienne : ") + (partie ? L"retirée" : L"le jeu la garde"));
            if (!partie) avant.insert(prise::Enregistreur::cle(e));  // on n'insiste pas
        }
    }
};
inline Recreee g_recreee;
/// Les mêmes pièces (peinture, jantes, carrosserie...) et la même plaque que l'original.
inline int g_incomplets, g_piecesRefusees;  // véhicules à qui il manque des pièces de la prise, et combien
inline int g_flocons[5]{};  // labo : cases de neige, sondées, couvertes, qui neigent, refusées
inline int g_essai;  // labo : 1 sans personnages, 2 sans objets, 4 véhicules sans leurs pièces, 8 sans alléger, 16 départs comptés, 32 pas de départ trop jeune, 64 aucun départ, 128 peau sans taches, 256 personne ne s'assoit, 512 peau sans crasse
inline bool g_devancer = true;  // labo : charger d'abord ce qui est devant la caméra
inline bool g_inspecter;  // labo : ce qui se voit et ne devrait pas, au journal
inline bool g_tracer;  // labo : le détail de chaque habillage au journal
inline std::wstring ossature(const Entite& e) {
    squelette::Partie o[squelette::MAX_PARTIES];
    const int n = squelette::parties(e, o);
    int os = 0;
    for (int i = 0; i < n; i++) os += o[i].os;
    return std::to_wstring(n) + L"/" + std::to_wstring(n ? o[0].os : 0) + L"/" + std::to_wstring(os);
}
inline int g_montees = 0, g_mauvaises = 0;
using Monture = std::vector<monture::Piece>;
inline std::map<std::pair<uint32_t, Monture>, Monture> g_eues;  // par arme et pièces de la prise : celles que le jeu a bien voulu y mettre, quand il en manque
inline std::unordered_map<uint64_t, Monture> g_refaites;        // par arme refaite à part : les pièces de la prise pour lesquelles elle l'a été
inline const Monture& possible(uint32_t arme, const Monture& m) { const auto i = g_eues.find({arme, m}); return i == g_eues.end() ? m : i->second; }
/// Met à l'arme que Q vient de recevoir les pièces de la prise, puis la range : elle ne les montre qu'une fois ressortie. Jamais au vrai joueur, dont l'arme
/// reste comme il l'a réglée. Faux : elle ne les a pas.
inline bool monter(const Demande& d, const Entite& q) {
    if (d.monture.empty() || q == vh::appel<Entite>(jeu::PLAYER_PED_ID)) return false;
    const auto passer = [&] { vh::scriptWait(0); return d.session == session && !*g_arret && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q); };
    const int sac = monture::sacDe(q);
    for (int i = 0; i < 120 && !monture::enMain(q, d.arme, sac); i++) {
        if (i % 20 == 0) vh::appel(jeu::SET_CURRENT_PED_WEAPON, q, d.arme, true, 0, false, false);
        if (!passer()) return false;
    }
    const Monture voulues = possible(d.arme, d.monture);
    Monture eues;
    const bool fait = monture::monter(q, d.arme, voulues, eues, passer, GetTickCount64);
    if (d.session != session || *g_arret || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q)) return false;
    if (fait && eues != voulues) g_eues[{d.arme, d.monture}] = eues;
    (fait ? g_montees : g_mauvaises)++;
    vh::appel(jeu::SET_CURRENT_PED_WEAPON, q, MAINS_NUES, true, 0, false, false);
    for (int i = 0; i < 60 && vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, q, 0); i++) if (!passer()) return false;
    return fait;
}
inline void plaquer(const Entite& e, const char* texte, int gardee) {
    graine::poser(e, texte, gardee);
    if (!listes::replaquer(e, texte) && vh::vehiclePlateSet) vh::vehiclePlateSet(e, texte);
}
inline void habiller(Entite e, const Demande& d) {
    uint32_t t[256];
    std::vector<uint32_t> veut = d.pieces;
    char plaque[16]{};
    if (d.comme && vh::getVehicleParts) {  // l'original en a peut-être perdu depuis : ce que dit la prise passe avant
        const int n = veut.empty() ? vh::getVehicleParts(d.comme, t, 256) : 0;
        if (n > 0) veut.assign(t, t + std::min(n, 256));
        if (d.plaque.empty() || d.plaqueInventee) listes::plaque(d.comme, plaque);
    }
    const std::string texte = aspect::lisible(plaque) ? plaque : d.plaque;
    if (aspect::lisible(texte.c_str())) plaquer(e, texte.c_str(), d.graine);
    else graine::poser(e, "", d.graine);
    std::erase_if(veut, suspectes::est);
    if (veut.empty() || !vh::getVehicleParts || !vh::addVehiclePart || !vh::removeVehiclePart) return;
    auto a = [&](uint32_t x) { return std::find(veut.begin(), veut.end(), x) != veut.end(); };
    // Une pièce peut en porter d'autres, le châssis aussi en est une, et deux véhicules du même modèle n'ont pas toujours le même. Tout
    // se fait donc dans le même passage : ajouter, retirer, remettre ce qui est parti avec. Jusqu'à la 1.9.0 on attendait une image
    // entre retirer et remettre, et on voyait des voitures à moitié démontées.
    int n = 0;
    auto relire = [&] { n = std::clamp(vh::getVehicleParts(e, t, 256), 0, 256); };
    auto dire = [&](const wchar_t* quoi, int combien) {
        if (!g_tracer) return;
        relire();
        wchar_t u[200];
        swprintf(u, 160, L"habiller %llx (piste %d%ls) %ls %d : veut %d, a %d, manque %d, ossature ", (unsigned long long)d.modele, d.piste, d.doublure ? L", doublure" : L"", quoi, combien, int(veut.size()), n,
                 int(std::count_if(veut.begin(), veut.end(), [&](uint32_t x) { return std::find(t, t + n, x) == t + n; })));
        swprintf(u + wcslen(u), 40, L"%ls, entité %p", ossature(e).c_str(), place::g_resoudre ? place::g_resoudre(&e) : nullptr);
        journal(u);
    };
    dire(L"début", 0);
    auto completer = [&] {
        int m = 0;
        relire();
        for (uint32_t x : veut)
            if (std::find(t, t + n, x) == t + n) vh::addVehiclePart(e, x), m++;  // prend la place de celle qu'il avait
        return m;
    };
    auto toutMettre = [&] {
        for (int k = 0, avant = 1 << 30; k < 6; k++) {
            const int m = completer();
            if (!m || m >= avant) break;  // tout y est, ou le jeu n'en veut pas tout de suite
            avant = m;
        }
    };
    int manque = 0;
    for (int tour_ = 0, avant = 1 << 30; tour_ < 4; tour_++) {
        toutMettre();
        dire(L"ajout", tour_);
        relire();
        int retirees = 0;
        for (int i = 0; i < n; i++) if (!a(t[i]) && !suspectes::est(t[i])) vh::removeVehiclePart(e, t[i]), retirees++;
        if (retirees) dire(L"retrait", retirees), toutMettre();
        dire(L"fin du passage", tour_);
        vh::scriptWait(0);
        if (d.session != session) return;
        dire(L"image suivante", tour_);
        relire();
        manque = int(std::count_if(veut.begin(), veut.end(), [&](uint32_t x) { return std::find(t, t + n, x) == t + n; }));
        const int trop = int(std::count_if(t, t + n, [&](uint32_t x) { return !a(x); }));
        if (manque + trop == 0 || manque + trop >= avant) break;
        avant = manque + trop;
    }
    if (manque) g_incomplets++, g_piecesRefusees += manque;
}
/// Ce qu'il faut encore lui mettre et lui ôter pour qu'il ait les pièces VEUT ; AVANT, s'il est donné : seulement ce qui change d'une liste à l'autre. Rend
/// combien n'allait pas, ou -1 si le jeu ne dit rien de lui pour l'instant. Le jeu perd parfois une pièce demandée : deux du même emplacement attendaient ensemble, et la première, tirée au sort, a gagné.
inline int ajuster(const Entite& e, aspect::Pieces veut, const aspect::Pieces* avant = nullptr, bool prudent = false) {
    if (veut.empty() || !vh::getVehicleParts || !vh::addVehiclePart || !vh::removeVehiclePart) return 0;
    uint32_t t[256];
    const auto lire = [&] { return aspect::Pieces(t, t + std::clamp(vh::getVehicleParts(e, t, 256), 0, 256)); };
    const auto fixe = [](uint32_t x) { return suspectes::est(x) || (voixmoteur::g_crochet <= 0 && voixmoteur::est(x)); };
    aspect::apprendre(e);
    const aspect::Pieces avait = lire();
    if (avait.empty()) return -1;
    aspect::Pieces plus = aspect::difference(avant ? aspect::difference(veut, *avant) : veut, avait), moins = avant ? aspect::difference(*avant, veut) : aspect::difference(avait, veut);
    std::erase_if(plus, fixe);
    // Ce que le jeu a mis de lui-même ne s'ôte que s'il prend la place d'une autre, ou dans le doute ; PRUDENT : plus dans le doute.
    std::erase_if(moins, [&](uint32_t x) { return fixe(x) || !aspect::a(avait, x) || (!avant && (prudent ? aspect::libre(x, plus) != 0 : aspect::libre(x, plus) > 0)); });
    if (plus.empty() && moins.empty()) return 0;
    for (uint32_t x : plus) vh::addVehiclePart(e, x);
    aspect::Pieces a = lire();
    for (uint32_t x : moins) if (aspect::a(a, x)) vh::removeVehiclePart(e, x);
    a = lire();
    for (uint32_t x : veut) if (!aspect::a(a, x) && !fixe(x) && (aspect::a(plus, x) || aspect::a(avait, x))) vh::addVehiclePart(e, x);  // partie avec ce qu'on vient d'ôter
    return int(plus.size() + moins.size());
}
/// Invisible, sourd à ce qui l'entoure, avec ses pièces ou sa tenue. Attend le jeu.
inline int preparer(Entite e, Demande& d) {  // rend combien de ses vêtements n'étaient pas encore chargés : ceux-là, on y reviendra
    int manque = 0, pasChargees_ = 0;
    if (!d.enScene) vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);  // enScene : il joue déjà, il ne manque que ses vêtements
    if (d.genre == prise::Voiture) vh::appel(jeu::SET_VEHICLE_AUTOMATICALLY_ATTACHES, e, false, false);  // sinon le jeu l'accroche lui-même à la remorque la plus proche, et les deux se tirent
    if (d.genre == prise::Voiture && !(g_essai & 4)) habiller(e, d);
    if (d.genre != prise::Ped) return 0;
    vh::appel(jeu::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, e, true);
    if (allure::Cle k; allure::liste(e, &k, 1) == 1 && k.k[8] != 3) allure::g_nes[d.modele] = k;
    if (vh::pedBodySet) for (const VhCorps& c : d.corps) vh::pedBodySet(e, c.numero, c.valeur);  // sa corpulence d'abord : sa tenue se pose dessus
    const int ecart = d.enScene && !d.nom && !allure::connue(d.modele, d.porte) ? -1 : allure::cataloguer(e, d.modele, d.porte, d.nom, d.enScene, [&] { return d.session == session; });
    if (ecart && (ecart > 0 || !allure::mettreTenue(e, d.tenue)) && !d.porte.empty()) {
        // Le jeu n'a plus sa tenue (il a redémarré, ou n'en gardait plus) : pièce par pièce.
        allure::Habilleur h;
        h.presse = true;
        h.lancer(e, d.porte);
        while (h.tic() && d.session == session) vh::scriptWait(0);
        const int avantCa = g_motifs[1];
        h.motifs(g_motifs), h.fini();
        // D'un bloc, toujours : mises une à une, les pièces ne cachent pas le corps qu'elles couvrent. Un Jason ajouté par une piste montrait le sien au travers de son
        // pantalon, et le débardeur d'un passant entrait dans son torse. Une copie du joueur passe avant les passants : ses pièces sont les plus nombreuses.
        // Une pièce perdue en route et remise à part découvre de nouveau le corps : une copie du joueur a donc droit à plus d'essais.
        const bool copie = !d.corps.empty();
        // La même perdue deux fois n'y tient pas (la sangle d'une arme) : elle reste à part.
        std::vector<allure::Piece> parties;
        for (int tour = 0, perdues = 1; tour < (copie ? 4 : 2) && perdues && d.session == session; tour++) {
            const std::vector<allure::Piece> avant = allure::pieces(e);
            perdues = 0;
            if (h.couvrir(copie || d.porte.size() >= size_t(allure::LISTE))) {
                // Le jeu ôte la sangle un instant après avoir posé le bloc : une copie du joueur doit donc rester entière un moment, et ce qui part ensuite ne revient pas.
                const ULONGLONG de = GetTickCount64();
                for (ULONGLONG m = de, entiere = 0, partie = 0; d.session == session && m - de < 1500; m = GetTickCount64()) {
                    perdues = allure::Habilleur::absentes(avant, allure::pieces(e));
                    if (!perdues && !entiere) entiere = m;
                    partie = !perdues ? 0 : partie ? partie : m;
                    if (!perdues ? !copie || m - entiere > 150 : entiere && m - partie > 400) break;
                    vh::scriptWait(0);
                }
                if (perdues && d.session == session) {  // ce qui s'est perdu en route est remis, pièce par pièce
                    const std::vector<allure::Piece> sorties = allure::Habilleur::manquent(avant, allure::pieces(e));
                    allure::g_perdues += perdues, h.lancer(e, d.porte);
                    while (h.tic() && d.session == session) vh::scriptWait(0);
                    h.fini(), allure::g_remises += perdues - allure::Habilleur::absentes(avant, allure::pieces(e));
                    if (sorties == parties) { d.aPart = sorties; break; }
                    parties = sorties;
                }
            }
        }
        pasChargees_ = g_motifs[1] - avantCa;
        manque = std::max(0, h.manque), g_piecesUn++, g_piecesManque += manque, g_piecesTrop += h.trop, g_piecesVoulues += int(d.porte.size()), g_piecesMs += int(GetTickCount64() - h.commence);
    }
    if (d.arme && vh::giveWeapon) {
        vh::giveWeapon(e, d.arme);
        if (!d.monture.empty() && vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, e, d.arme, 0, false)) {
            if (monter(d, e); !d.rangee) vh::appel(jeu::SET_CURRENT_PED_WEAPON, e, d.arme, true, 0, false, false);
        } else if (d.rangee) vh::appel(jeu::SET_CURRENT_PED_WEAPON, e, MAINS_NUES, true, 0, false, false);
    }
    return pasChargees_;
}
/// Le véhicule donné au joueur pour la piste en cours, et s'il n'a pas pu venir. Il reste à lui après.
inline Entite g_donnee;
inline bool g_donneeRefusee = false;
inline void livrer(const Demande& d, Entite e, bool ok, bool neuf, int manque = 0) {
    if (d.mienne) {
        if (d.session != session) return void(e ? supprimer(e) : false);
        g_donnee = ok ? e : Entite{}, g_donneeRefusee = !g_donnee;
        return;
    }
    if (e) g_passees.insert(prise::Enregistreur::cle(e));
    if (e && ok && neuf && (g_nees.push_back(e), g_nees.size() > 48)) g_nees.pop_front();
    if (const uint64_t x = e && neuf && !g_notreScript ? vh::appel<uint64_t>(Recreee::SCRIPT_DE, e) : 0) g_notreScript = x;
    if (d.session == session) livrees.push_back({d.session, d.piste, e, ok && e, d.modele, d.genre, d.doublure, e || vh::appel<bool>(jeu::HAS_MODEL_LOADED, d.modele), neuf, false, manque, d.epave, d.aPart, d.quand});
    else if (e && neuf) supprimer(e);
}
inline uint64_t cleDe(const Entite& e) { return prise::Enregistreur::cle(e); }
constexpr int NUMEROS = 128;  // des numéros d'entités laissés au jeu, en plus : sa rue en redemande pendant qu'un clip se charge
/// Une fois arrivées toutes les créations en cours, restera-t-il moins de MINI places ?
inline bool serre(int mini) {
    const int f = listes::placesDeScript(), n = listes::numerosLibres();
    return (f >= 0 && f - enAttente < mini) || (n >= 0 && n - enAttente < mini + NUMEROS);
}
/// Et pour habiller un personnage de plus ? (Une douzaine de vêtements chacun, qui ne sont comptés qu'une fois arrivés.)
inline int g_nus, g_vetementsAuPlus = 1 << 20;  // passages où l'on a attendu faute de place ; le moins qu'il en soit resté
inline bool sansVetements() {
    if (!allure::pret()) return false;
    const int n = allure::placesDeVetements();
    if (n >= 0) g_vetementsAuPlus = std::min(g_vetementsAuPlus, n);
    return !(g_essai & 1024) && allure::aLEtroit(12 * (enAttente + 1)) && ++g_nus;
}
/// Une arme n'est entière que faite par le jeu : seule, son objet n'est qu'une coque noire. On la donne donc à quelqu'un que personne ne voit, le jeu la lui
/// met en main, et on la lui retire : elle reste là, complète, et n'est plus à personne.
inline std::unordered_set<uint64_t> g_porteurs;  // ceux qui servent à ça : le lecteur ne les cache pas, sinon leur arme le reste aussi
inline std::vector<Vec> g_porteursANaitre;  // demandés au jeu, et pas encore de numéro
inline bool porteur(const Entite& e, const Vec& p) {
    return g_porteurs.count(cleDe(e)) || std::any_of(g_porteursANaitre.begin(), g_porteursANaitre.end(), [&](const Vec& o) { return std::fabs(o.x - p.x) < 1 && std::fabs(o.y - p.y) < 1 && std::fabs(o.z - p.z) < 3; });
}
inline bool naitrePorteur(uint64_t modele, const Vec& p, Entite& q) {
    g_modelesDemandes.insert(modele);
    g_porteursANaitre.push_back(p);
    const bool ne = vh::spawnPed(modele, p, 0, &q) && q;
    if (ne) g_porteurs.insert(cleDe(q));
    const auto i = std::find_if(g_porteursANaitre.begin(), g_porteursANaitre.end(), [&](const Vec& o) { return o.x == p.x && o.y == p.y && o.z == p.z; });
    if (i != g_porteursANaitre.end()) g_porteursANaitre.erase(i);
    return ne;
}
constexpr float AU_DESSUS = 120;
inline int g_forgees = 0, g_forgesRatees = 0, g_forgeAttente = 0, g_noyes = 0;
inline bool g_enHaut = false;  // dans ce clip, personne ne sort d'arme sous le sol
inline std::unordered_map<int, int> g_ratees;  // par piste, de suite
inline std::unordered_map<uint32_t, int> g_sansChargeur;  // par arme, échecs de suite
inline bool sansChargeur(const Demande& d) { const auto i = g_sansChargeur.find(d.arme); return d.chargeur && i != g_sansChargeur.end() && i->second >= 3; }
/// Le chargeur d'une arme est une de ses pièces, que le jeu appelle AAP_Mag.
inline int osChargeur(const Entite& e) { return squelette::piece(e, vfx::joaat("aap_mag")); }
inline bool forgerChez(const Demande& d, uint64_t chez, Entite& e, bool* montee = nullptr) {
    if (!vh::spawnPed || !vh::giveWeapon || sansChargeur(d)) return false;
    const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
    Entite q{};
    if (!moi) return g_forgesRatees++, false;
    // Sous le sol, mais visible : née dans la main de quelqu'un d'invisible, elle le restait pour toujours. Au bord de la mer, c'est sous l'eau, où personne ne
    // sort une arme : il l'avait sur lui, jamais en main, et l'ébauche la remplaçait. Là, il naît au-dessus de la scène, et les suivants aussi.
    const auto encore = [&] { return d.session == session && !*g_arret; };
    bool enHaut = g_enHaut;
    for (;;) {
        if (!naitrePorteur(chez ? chez : vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, moi), {d.p.x, d.p.y, d.p.z + (enHaut ? AU_DESSUS : -6)}, q)) return g_forgesRatees++, false;
        vh::appel(jeu::FREEZE_ENTITY_POSITION, q, true), vh::appel(jeu::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, q, true);
        bool noye = false;
        for (int i = 0; i < 4 && !enHaut && !noye && encore(); i++) vh::scriptWait(0), noye = !parti(q) && vh::appel<bool>(jeu::IS_ENTITY_IN_WATER, q);
        if (!noye || !encore()) break;
        g_noyes++, g_enHaut = enHaut = true;
        g_porteurs.erase(cleDe(q)), supprimer(q);
        for (int i = 0; i < 30 && !parti(q) && encore(); i++) vh::scriptWait(0);
        q = Entite{};
        if (!encore() || serre(LIBRES)) return false;
    }
    const bool donnee = vh::giveWeapon(q, d.arme);
    if (montee) *montee = !d.chargeur && !d.monture.empty() && vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, q, d.arme, 0, false) && monter(d, q);
    std::string suite;  // pour le journal, si elle ne vient pas
    uint64_t vu = ~0ull;
    for (int i = 0; i < 120 && !e && d.session == session && !*g_arret; i++) {
        if (i % 20 == 0) vh::appel(jeu::SET_CURRENT_PED_WEAPON, q, d.arme, true, 0, false, false);
        vh::scriptWait(0);
        const Entite enMain = vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, q, 0);
        const uint32_t nomme = vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, q);
        if (const uint64_t c = nomme ^ (enMain ? vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, enMain) : 0); c != vu && suite.size() < 300) {
            vu = c;
            char t_[96];
            snprintf(t_, sizeof t_, " %d:%x/%llx/%d", i, nomme, (unsigned long long)(enMain ? vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, enMain) : 0), int(vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, q, d.arme, 0, false)));
            suite += t_;
        }
        if (!enMain || nomme != d.arme) continue;
        // Le jeu la cache tant que le geste de la sortir n'est pas fini, et prise à ce moment-là, plus rien ne la montre.
        vh::appel(jeu::SET_PED_CURRENT_WEAPON_VISIBLE, q, true, false, false);
        if (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, enMain) || i > 100) g_forgeAttente = i, e = vh::appel<Entite>(jeu::GET_WEAPON_OBJECT_FROM_PED, q);
    }
    if (e && d.chargeur) {  // un revolver n'en a pas
        vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
        const auto la = [&] { return d.session == session && !(g_arret && *g_arret) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e); };
        for (int i = 0; i < 120 && la() && osChargeur(e) < 0; i++) vh::scriptWait(0);
        if (osChargeur(e) < 0) g_sansChargeur[d.arme] += la(), supprimer(e), e = Entite{};
        else g_sansChargeur.erase(d.arme);
    }
    if (e) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true), g_forgees++, g_ratees.erase(d.piste);
    else {
        g_forgesRatees++;
        if (vu == 0 && encore() && vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, q, d.arme, 0, false)) g_enHaut = true;  // il l'a, et ne l'a jamais sortie
        if (journal && d.session == session) journal(L"arme " + std::to_wstring(d.arme) + L" (piste " + std::to_wstring(d.piste) + L") pas faite, donnée " + std::to_wstring(donnee) + L" :" + std::wstring(suite.begin(), suite.end()));
    }
    g_porteurs.erase(prise::Enregistreur::cle(q));
    supprimer(q);
    return bool(e);
}
/// Le jeu choisit les pièces d'une arme selon le modèle de celui qui la reçoit : toujours les mêmes pour Jason, au hasard pour un policier. Elle est donc donnée au
/// même genre de personne que la vraie, puis redemandée tant que son canon n'a pas la longueur de celui de la prise. Personne ne l'a : elle reste comme elle vient.
constexpr uint64_t POLICIER = 0x292CE54B9C729BE0;
inline std::set<std::tuple<uint32_t, uint64_t, int>> g_sansCanon;  // cherchés en vain
inline int g_tirages = 0, g_canonsJustes = 0;
inline auto cleCanon(uint32_t arme, uint64_t chez, float canon) { return std::make_tuple(arme, chez, int(canon * 50 + 0.5f)); }
inline bool canonJuste(const float* bout, float canon) { return std::fabs(bout[0] - canon) < 0.03f; }
inline bool forger(const Demande& d, Entite& e) {
    const auto cle = cleCanon(d.arme, d.chez, d.canon);
    const auto fini = [&] { return d.session != session || *g_arret; };
    bool montee = false;
    const auto aDefaut = [&] { return !fini() && !serre(LIBRES) && forgerChez(d, 0, e, &montee); };
    if (!forgerChez(d, d.chez, e, &montee) && !(d.chez && aDefaut())) return false;
    if (montee || d.canon <= 0 || d.chargeur || g_sansCanon.count(cle)) return true;
    uint64_t chez = d.chez;
    float avant = -1;
    for (int n = 0, pareils = 0;; n++) {
        float bout[3];
        bool lu = false;
        for (int i = 0; i < 30 && !(lu = squelette::boutDuCanon(e, bout)) && !fini(); i++) vh::scriptWait(0);
        if (lu && canonJuste(bout, d.canon)) return g_canonsJustes++, true;
        if (!lu || fini() || serre(LIBRES)) return true;
        pareils = std::fabs(bout[0] - avant) < 0.0005f ? pareils + 1 : 0, avant = bout[0];
        bool dernier = false;
        if ((pareils >= 2 && chez != POLICIER) || n >= 7) {
            dernier = chez == POLICIER;
            if (dernier && chez == d.chez) return g_sansCanon.insert(cle), true;
            chez = dernier ? d.chez : POLICIER, n = -1, pareils = 0, avant = -1;
        }
        if (!supprimer(e)) return true;
        e = Entite{}, g_tirages++;
        if (!forgerChez(d, chez, e)) return aDefaut();
        if (dernier) return g_sansCanon.insert(cle), true;
    }
}
/// Le jeu ne l'a pas faite cette fois-ci : on la lui redemandera. Sa coque noire ne la remplace que s'il n'y arrive jamais (il refusait de créer celui
/// qui la porte, et l'AK du joueur n'était qu'une ébauche en gros blocs dans tout le clip).
inline bool sansCoque(const Demande& d) { return d.session != session || ++g_ratees[d.piste] <= 6; }
/// Une casquette comme celle qui est tombée : le jeu la fait tomber lui-même de la tête de quelqu'un habillé pareil, sous le sol. Faite d'après son seul modèle,
/// elle n'a ni couleur ni écusson. Ratée, personne ne la voit, et elle reste sur la tête.
inline int g_chapeaux = 0, g_chapeauxRates = 0, g_balayes = 0, g_decoiffent = 0;
struct SousSol { Vec p; Entite garde; ULONGLONG de; };
inline std::vector<SousSol> g_sousSol;
/// Celui qui sert à faire tomber une casquette perd parfois aussi ses lunettes, et rien ne les reprenait : posées au même endroit, elles faisaient double emploi à
/// chaque retour en arrière. Six mètres sous la rue, tout objet que personne ne connaît vient de lui.
template <class Connu>
void balayer(Connu connu) {
    const ULONGLONG m = GetTickCount64();
    if (g_sousSol.empty() || g_decoiffent || m - g_sousSol.back().de < 600) return;  // la casquette et les lunettes de quelqu'un tombent au même endroit : l'une ne doit pas emporter l'autre
    static std::vector<Entite> t(8192);
    const int n = listes::toutes(prise::Objet, t.data(), int(t.size()));
    for (int i = 0; i < n; i++) {
        const Entite& e = t[size_t(i)];
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
        for (const SousSol& s : g_sousSol) {
            const float x = p.x - s.p.x, y = p.y - s.p.y, z = p.z - s.p.z;
            if (x * x + y * y + z * z > 2.5f * 2.5f || std::any_of(g_sousSol.begin(), g_sousSol.end(), [&](const SousSol& o) { return e == o.garde; }) || connu(prise::Enregistreur::cle(e)) || vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e)) continue;
            supprimer(e), g_balayes++;
            break;
        }
    }
    std::erase_if(g_sousSol, [&](const SousSol& s) { return m - s.de > 3000; });
}
inline std::set<std::pair<int, uint64_t>> g_pasDeTete;  // par lecture : ces objets-là ne tombent d'aucune tête, inutile d'y revenir pour chacun de leurs pareils
inline bool decoiffer(const Demande& d, Entite& e) {
    struct Compte { Compte() { g_decoiffent++; } ~Compte() { g_decoiffent--; } } compte;
    Entite q{};
    const Vec p{d.p.x, d.p.y, d.p.z - 6};
    if (!vh::spawnPed || !naitrePorteur(d.tete, p, q)) return g_chapeauxRates++, false;
    vh::appel(jeu::FREEZE_ENTITY_POSITION, q, true);
    Demande x{d.session, d.piste, d.tete, prise::Ped, p, 0, d.tenue};
    x.porte = d.porte, x.nom = d.nom;
    preparer(q, x);
    static std::vector<Entite> t(8192);
    std::unordered_set<uint64_t> avant;  // un objet pareil était déjà là, à l'étage du dessous : ce n'est pas lui qui tombe
    for (int k = 0, n = listes::toutes(prise::Objet, t.data(), int(t.size())); k < n; k++)
        if (vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, t[size_t(k)]) == d.modele) avant.insert(cleDe(t[size_t(k)]));
    vh::appel(jeu::SET_ENTITY_VISIBLE, q, true);  // née de quelqu'un d'invisible, elle le resterait
    for (int i = 0; i < 150 && !e && d.session == session && !*g_arret; i++) {
        // La casquette, et les lunettes si elle ne vient pas ; jamais les quatre à la fois : le dernier fait aussi tomber sa montre, qui restait posée par terre
        // près de la casquette.
        if (i % 30 == 10) vh::appel(jeu::KNOCK_OFF_PED_PROP, q, i % 60 == 10, i % 60 == 10, i % 60 == 40, false);
        vh::scriptWait(0);
        if (const Entite c = vh::appel<Entite>(jeu::GET_PED_LAST_DROPPED_HAT, q); c && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, c) == d.modele) e = c;
        // Le jeu ne dit que le dernier chapeau. Les lunettes d'un policier qui en a un aussi ne venaient donc jamais : prises là où elles tombent.
        if (!e && i > 10 && i % 10 == 5) {
            const int n = listes::toutes(prise::Objet, t.data(), int(t.size()));
            for (int k = 0; k < n && !e; k++) {
                if (vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, t[size_t(k)]) != d.modele || avant.count(cleDe(t[size_t(k)])) || vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, t[size_t(k)])) continue;
                const Vec o = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, t[size_t(k)], false);
                const float x = o.x - p.x, y = o.y - p.y, z = o.z - p.z;
                if (x * x + y * y + z * z < 2.5f * 2.5f && !adoptes.count(cleDe(t[size_t(k)]))) e = t[size_t(k)];
            }
        }
    }
    if (e) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true), g_chapeaux++;
    else if (g_chapeauxRates++; d.sansTete && d.session == session) g_pasDeTete.insert({d.session, d.modele});
    g_sousSol.push_back({p, e, GetTickCount64()});  // ses lunettes, sa montre, tombées avec : voir balayer
    g_porteurs.erase(prise::Enregistreur::cle(q));
    supprimer(q);
    return bool(e);
}
inline void apparitions() {
    while (!*g_arret) {
        // Habiller passe avant créer, et garde toujours deux fibres : une création peut prendre plusieurs secondes.
        auto q = std::find_if(aFaire.begin(), aFaire.end(), [](const Demande& d) { return bool(d.deja); });
        if (q == aFaire.end() && !aFaire.empty() && enAttente < FIBRES - 2) {
            const bool nu = sansVetements();
            q = std::find_if(aFaire.begin(), aFaire.end(), [&](const Demande& d) { return !nu || d.genre != prise::Ped; });
        }
        if (q == aFaire.end() || (!q->deja && (serre(LIBRES) || epingles::serre(enAttente)))) { vh::scriptWait(0); continue; }
        Demande d = std::move(*q);
        aFaire.erase(q);
        if (d.deja) {
            const int manque = d.session == session ? preparer(d.deja, d) : 0;
            livrer(d, d.deja, true, d.neuf, manque);
            continue;
        }
        if (d.session != session) continue;
        if (d.genre < 2) g_modelesDemandes.insert(d.modele);
        const auto a = attentes.insert(attentes.end(), Attente{d, GetTickCount64()});
        Entite e{};
        const Vec p = d.p;
        const uint32_t lot = d.genre == prise::Voiture ? version::lotPour(d.modele, d.version) : 0;
        enAttente++;
        auto annonce = std::make_unique<version::Annonce>(d.modele, p, lot);
        const bool ok = d.genre == prise::Ped      ? vh::spawnPed && vh::spawnPed(d.modele, p, d.cap, &e)
                        : d.genre == prise::Voiture ? vh::spawnVehicle && vh::spawnVehicle(d.modele, p, d.cap, &e)
                        : d.tete && decoiffer(d, e)  ? true
                        : d.tete && (!d.sansTete || d.session != session || *g_arret) ? false
                        : d.arme && forger(d, e)    ? (g_refaites[cleDe(e)] = d.monture, true)
                        : d.arme && !sansChargeur(d) && sansCoque(d) ? false
                                                    : vh::spawnObject && vh::spawnObject(d.modele, p, &e);
        annonce.reset(), enAttente--;
        if (a->vu && ok) g_annonce.ajouter(double(GetTickCount64() - a->vu));
        if (const uint64_t x = ok && e && d.genre < 2 && g_scripts.size() < 16 ? vh::appel<uint64_t>(A_QUEL_SCRIPT, e) : 0) g_scripts.insert(x);
        if (a->livree) {  // adopté entre-temps
            if (e && !(e == a->e) && !adoptes.count(cleDe(e))) supprimer(e);
            attentes.erase(a);
            continue;
        }
        if (!ok || !e || adoptes.count(cleDe(e))) {
            a->finie = true;  // il peut encore arriver : voir retardataires
            version::refuser(d.modele, lot);
            livrer(d, {}, false, true);
            if (!d.mienne && !livrees.empty() && livrees.back().session == d.session && GetTickCount64() - a->depuis < 150) livrees.back().complet = true, a->livree = true;
            continue;
        }
        attentes.erase(a);
        const uint64_t numero_ = cleDe(e);
        g_enPreparation.insert(numero_);
        if (d.genre == prise::Voiture && version::g_etat == 1) {
            const uint32_t v = version::lire(e);
            version::apprendre(d.modele, lot, v);
            // Pas la bonne : un autre lot la donnera peut-être. Chaque essai en apprend un ; quand il n'y en a plus, on garde celui-ci.
            if (d.session == session && d.version && v && v != d.version && version::lotPour(d.modele, d.version) != lot && supprimer(e)) {
                aFaire.push_front(std::move(d)), g_enPreparation.erase(numero_);
                continue;
            }
        }
        const int manque = d.session == session ? preparer(e, d) : 0;
        livrer(d, e, true, true, manque), g_enPreparation.erase(numero_);
    }
    fibres--;
}
inline void noterDejaLa() {
    static std::vector<Entite> t(4096);
    g_dejaLa.clear();
    for (int genre = 0; genre < 2; genre++)
        for (int i = 0, n = listes::toutes(genre, t.data(), int(t.size())); i < n; i++) {
            const Entite& e = t[size_t(i)];
            if (std::none_of(attentes.begin(), attentes.end(), [&](const Attente& a) { return a.vu && a.e == e; })) g_dejaLa.insert(cleDe(e));  // déjà reconnu comme à nous
        }
}
inline bool auJoueur(const Entite& e);
inline void oublierDemandes() {
    const ULONGLONG m = GetTickCount64();
    attentes.remove_if([&](const Attente& a) { return a.finie && (a.livree || m - a.depuis > (attentes.size() > 300 ? 90000u : 300000u)); });
}
/// Les acteurs que le jeu a créés sans que ViceHook le sache : de mission, inconnus, du modèle et à l'endroit demandés. Clip ouvert seulement : fermé, voir
/// retirerRetardataires.
template <class Connu, class Donner>
void retardataires(Connu connu, Donner donner) {
    for (const Entite& e : epingles::g_nes) g_dejaLa.erase(cleDe(e));  // d'un clip fermé à l'instant, née juste avant que celui-ci s'ouvre
    oublierDemandes();
    if (attentes.empty()) return;
    const ULONGLONG m = GetTickCount64();
    static std::vector<Entite> t(4096);
    for (int genre = 0; genre < 2; genre++) {
        if (std::none_of(attentes.begin(), attentes.end(), [&](const Attente& a) { return a.d.genre == genre && !a.livree; })) continue;
        const int n = listes::toutes(genre, t.data(), int(t.size()));
        for (int i = 0; i < n; i++) {
            const Entite e = t[size_t(i)];
            if (population::g_ou > 0 ? population::lire(e) != population::Mission : !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e)) continue;
            const uint64_t k = cleDe(e);
            Vec p, r;
            if (connu(k) || adoptes.count(k) || g_dejaLa.count(k) || g_duMenu.count(k) || g_partants.count(k) || g_enPreparation.count(k) || !place::lire(e, p, r) || porteur(e, p)) continue;
            const uint64_t modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
            if (g_naitModele && modele == g_naitModele) continue;
            Attente* bon = nullptr;
            float pres = 0;
            for (Attente& a : attentes) {
                if (a.livree || a.d.genre != genre || a.d.modele != modele || (a.vu && !(a.e == e))) continue;
                const float x = p.x - a.d.p.x, y = p.y - a.d.p.y, z = p.z - a.d.p.z, d = x * x + y * y + z * z;
                const bool mieux = !bon || ((a.d.session == session) != (bon->d.session == session) ? a.d.session == session : d < pres);  // le même clip rouvert : pas à sa demande d'avant
                if (d < (a.vu || a.finie ? 60.f * 60 : 8.f * 8) && mieux) bon = &a, pres = d;
            }
            if (!bon) continue;
            if (const uint64_t s = vh::appel<uint64_t>(A_QUEL_SCRIPT, e); g_scripts.empty() ? g_notreScript && s != g_notreScript : !g_scripts.count(s)) continue;
            if (!bon->vu) bon->vu = m, bon->e = e, g_naissance[genre].ajouter(double(m - bon->depuis));
            // D'ordinaire ViceHook le voit au même moment, et un personnage n'est montrable qu'une fois ses vêtements chargés.
            if (!bon->finie && (m - bon->vu < 500 || (genre == 0 && m - bon->vu < 4000 && !vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, e)))) continue;
            adoptes.insert(k);
            (bon->finie ? g_tardifs : g_adoptions)++;
            bon->livree = true;
            donner(*bon, e);
        }
    }
}

inline void retirerPlusTard(const Entite& e);
inline bool temoinDuRetour(const Entite& e);
/// Clip fermé, une copie encore demandée arrive quand même. La reconnaître à son modèle et à sa place emportait les voitures du joueur et d'un autre mod :
/// seule part celle que la création abandonnée elle-même désigne.
inline void retirerRetardataires() {
    oublierDemandes();
    for (Attente& a : attentes) {  // reconnue pendant le clip, pas encore remise au lecteur
        if (!a.vu || !a.finie || a.livree) continue;
        a.livree = true;
        if (const uint64_t k = cleDe(a.e); vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e) && !tireurTenu(k) && !g_partants.count(k) && !g_duMenu.count(k) && !auJoueur(a.e) && !supprimer(a.e)) retirerPlusTard(a.e);
    }
    std::erase_if(epingles::g_nes, [](const Entite& e) {
        if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) return true;
        const uint64_t k = cleDe(e), modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), script = vh::appel<uint64_t>(A_QUEL_SCRIPT, e);
        const bool voiture = vh::appel<bool>(jeu::IS_ENTITY_A_VEHICLE, e);
        if (!voiture && !vh::appel<bool>(jeu::IS_ENTITY_A_PED, e)) return true;
        if (tireurTenu(k) || adoptes.count(k) || g_partants.count(k) || g_duMenu.count(k) || g_enPreparation.count(k) || temoinDuRetour(e)) return false;
        if (!g_modelesDemandes.count(modele) || (voiture && auJoueur(e))) return true;
        const auto attend = [&](const Attente& a) { return !a.livree && !a.vu && a.finie && a.d.modele == modele; };
        Vec p, r;
        if (!(g_scripts.empty() ? g_notreScript && script == g_notreScript : g_scripts.count(script)) || !place::lire(e, p, r))  // pas encore sûr : revu tant qu'on l'attend
            return std::none_of(attentes.begin(), attentes.end(), attend);
        Attente* bon = nullptr;
        float pres = 0;
        for (Attente& a : attentes)
            if (const float d = d2(a.d.p, p); attend(a) && (!bon || d < pres)) bon = &a, pres = d;
        if (voiture && !bon) return true;  // un autre mod passe par le même script : sans demande à nous, elle est à lui
        if (bon) bon->livree = true;
        if (journal) {
            wchar_t u[160];
            swprintf(u, 160, L"%ls arrivé après la fermeture, retiré : modèle %llx, à %.1f m de sa demande", voiture ? L"véhicule" : L"personnage", static_cast<unsigned long long>(modele), bon ? double(std::sqrt(pres)) : -1.0);
            journal(u);
        }
        if (!supprimer(e)) retirerPlusTard(e);
        return true;
    });
}

/// Les oubliés. Le temps du jeu arrêté, une création peut prendre des minutes : ViceHook l'abandonne au bout de 300 images, notre demande s'efface, et le personnage
/// arrive quand même, invisible, au nom de notre script. Le jeu n'en accorde que 148 à un script : au bout d'un quart d'heure de montage il y en avait 148 de
/// perdus, et plus un seul conducteur ne venait. Au nôtre, invisible, d'un modèle que l'on a demandé, et à personne depuis huit secondes : retiré.
struct Oublies {
    std::unordered_map<uint64_t, std::pair<ULONGLONG, int>> vus;
    std::unordered_map<uint64_t, int> tetus;  // le jeu refuse de les supprimer : trois essais, puis on le laisse faire
    ULONGLONG prochain = 0;
    int retires = 0;
    template <class Connu>
    void tic(Connu connu) {
        const ULONGLONG m = GetTickCount64();
        if (m < prochain || g_scripts.empty() || population::g_ou <= 0) return;
        prochain = m + 500;
        static std::vector<Entite> t(4096);
        std::unordered_map<uint64_t, std::pair<ULONGLONG, int>> ici;
        int faits = 0;
        const int avant_ = retires;
        for (int genre = 0; genre < 2; genre++) {
            const int n = listes::toutes(genre, t.data(), int(t.size()));
            for (int i = 0; i < n; i++) {
                const Entite e = t[size_t(i)];
                if (population::lire(e) != population::Mission) continue;
                const uint64_t k = cleDe(e);
                const auto x = tetus.find(k);
                if ((x != tetus.end() && x->second > 3) || connu(k) || adoptes.count(k) || g_duMenu.count(k) || g_enPreparation.count(k)) continue;
                if (x != tetus.end() && x->second == 3) { x->second++, rendrePlace(e); continue; }
                const uint64_t modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
                if (!g_modelesDemandes.count(modele) || !g_scripts.count(vh::appel<uint64_t>(A_QUEL_SCRIPT, e)) || vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) continue;
                if (genre && vh::appel<bool>(jeu::IS_ENTITY_FROZEN, e)) continue;  // un véhicule mis de côté exprès
                Vec p, u;
                if (!place::lire(e, p, u)) continue;
                // Une demande encore en route l'attend peut-être.
                if (std::any_of(attentes.begin(), attentes.end(), [&](const Attente& a) {
                        const float x = p.x - a.d.p.x, y = p.y - a.d.p.y;
                        return !a.livree && a.d.genre == genre && a.d.modele == modele && x * x + y * y < 60 * 60;
                    })) continue;
                const auto avant = vus.find(k);
                auto& v = ici[k] = avant == vus.end() ? std::pair<ULONGLONG, int>{m, 1} : std::pair<ULONGLONG, int>{avant->second.first, avant->second.second + 1};
                if (faits >= 12 || v.second < 10 || m - v.first < 8000) continue;
                faits++;
                if (supprimer(e)) retires++; else tetus[k]++;
            }
        }
        vus = std::move(ici);
        if (retires > avant_ && journal) journal(L"personnages et véhicules oubliés par une création trop lente : " + std::to_wstring(retires) + L" retirés");
    }
};
inline Oublies g_oublies;

/// Ce que notre script tient encore, une fois le clip fermé : une fuite se verrait d'une ouverture à l'autre.
struct Places {
    ULONGLONG a = 0;
    void ouvrir() {
        g_freinees.clear(), g_partants.clear(), g_prises = 0, g_auPlusJuste = 1 << 20;
        compter(a ? L"à l'ouverture, juste après un autre clip" : L"à l'ouverture"), a = 0;
    }
    void fermer() { a = GetTickCount64() + 3000; }
    void tic() { if (a && GetTickCount64() >= a) a = 0, compter(L"trois secondes après la fermeture"); }
    static void compter(const wchar_t* quand) {
        const int f = listes::placesDeScript();
        if (f < 0 || !journal) return;
        static std::vector<Entite> l(4096);
        int n[3]{}, menu = 0;
        for (int g = 0; g < 3 && !g_scripts.empty(); g++)
            for (int i = 0, k = std::clamp(listes::toutes(g, l.data(), int(l.size())), 0, int(l.size())); i < k; i++) {
                const Entite& e = l[size_t(i)];
                if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) || !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e) || !g_scripts.count(vh::appel<uint64_t>(A_QUEL_SCRIPT, e))) continue;
                (g_duMenu.count(cleDe(e)) ? menu : n[g])++;
            }
        wchar_t t[300];
        swprintf(t, 300, L"places de script %ls : %d libres, %d prises, dont par ViceHook %d personnages (%d tireurs qui attendent), %d véhicules, %d objets et %d véhicules du menu ; %d écartés", quand, f, listes::placesPrises(), n[0], int(g_tireurs.size()), n[1], n[2], menu, int(g_ecartes.size()));
        journal(t);
    }
};
inline Places g_places;

// ---------------------------------------------------------------- le lecteur
inline int g_suivi = -1;  // labo : la piste dont on note chaque passage (image, instant, écart à ce qu'on veut, écart à ce qu'on avait mis, place lue)
inline std::vector<std::array<float, 10>> g_suivis;
struct Acteur {
    Entite e;
    int pisteAllure = -1, crasse = -1, taches = -1;  // la peau qu'il a reçue de la prise
    uint64_t signeTaches = 0;       // celles que le jeu lui a comptées juste après : s'il en ajoute ou en efface, on les remet
    long tachesA = 0;
    int pisteMue = -1, mue = 0, mueFois = 0;  // combien de ses pertes il a déjà subies (lecteur::perdre)
    long mueA = 0;
    int tachesRelues = 0;           // reposées une fois tout chargé
    ULONGLONG tachesDepuis = 0;
    std::vector<Os> seule;          // une arme dont on ne montre que le chargeur
    uint8_t genre = 0;
    uint64_t modele = 0;
    uint32_t version = 0;           // un véhicule : celle que le jeu lui a donnée
    bool cree = false, montre = true, pris = false, doublure = false;
    bool entiere = false;           // une arme entière, dont on ne montre que le chargeur
    ULONGLONG ne = 0, montreA = 0;  // quand il est arrivé ; quand on l'a montré
    ULONGLONG vuDe = 0, vuA = 0;    // de laquelle de ces deux fois le jeu l'a fait apparaître, et quand
    bool gele = false, gele0 = false, sansGel = false;
    int tireA = -1;                 // son dernier coup de feu, à l'horloge du jeu
    bool garde = false, gardeDit = false, allegeDit = false;  // les témoins de ce coup de feu pensent encore à lui (garderTireurs)
    ULONGLONG grossierDe = 0;       // depuis quand il attend ses détails, à l'arrêt
    fragments::Casse casse;         // un objet : son squelette, qu'on attend, puis qu'on lui donne en le cassant
    int osPour = -1;                // pour quelle piste
    float taille = 0;               // celle qu'on lui a donnée, moins un
    ULONGLONG brise = 0;            // depuis quand il est cassé exprès
    int saut = 0, raz = 0;          // le dernier saut dans le clip qu'il a vu ; images où ses cheveux sont encore remis à zéro
    uint32_t razA = 0;
    float poseA = -1;               // l'instant du clip où on l'a replacé pour la dernière fois
    int tetu = 0;                   // images de suite où il n'est pas resté là où on l'a mis
    long regeler = 0;               // sansGel : quand réessayer de le figer
    float derive = 0; int derives = 0;  // labo : de combien le jeu l'a déplacé entre deux passages, au pire, et combien de fois
    int pisteAbimee = -1, abime = -1;  // les dégâts qu'il porte : ceux de quelle piste, à quel moment
    int piste = -1;                 // qui il joue à cette image
    int auto_ = -1, place = -3;     // véhicule (acteur) où il est assis
    int malAssis = 0;               // images de suite où il n'est pas à la place de la prise ; au troisième essai, on le porte
    int essaisAssis = 0, refusAssis = 0;
    bool porteArret = false;        // porté parce que le jeu, à l'arrêt, ne l'asseyait pas : il a droit à son siège quand la lecture part
    int siegePour = -1;             // la piste pour laquelle on compte ces essais
    bool enSiege = false;           // le jeu l'a vraiment assis là, et quand le revoir
    ULONGLONG deboutDe = 0;         // … et depuis quand il n'y est pas
    long siegeA = 0, assisLe = 0;   // … et depuis quel passage on le lui demande
    Vec attendu{};                  // où la prise le veut, à la dernière vérification
    EtatVoiture degats;             // ce qu'on lui a déjà cassé
    long repasser = 0;              // réparée : au quantième passage on lui recasse ce qui n'a pas pris, et combien de fois encore
    int repasses = 0;
    int optique = -1;               // ses verres de phares et de feux cassés : à quel moment de sa piste, et lesquels
    std::vector<uint32_t> brisees;
    bool emporte = false;           // ses marques sont parties avec celles du sol
    size_t chocs = 0;               // ses vitres : combien de coups de sa piste elle a reçus, quand donner les suivants, et combien d'essais pour le reste
    long chocsApres = 0;
    int essaisVitres = 0, levees = 0, vitrage = -1;
    int gyro = 0;                   // ses gyrophares : 1 allumés par nous
    ULONGLONG gyroVu = 0;
    int cuite = 0;                  // une épave : 1 partie se faire noircir en l'air, 2 le jeu la noircit, 3 redescendue elle finit de brûler, 4 noircie
    long cuiteApres = 0;
    int brulure = 0, brulePar = -1, bruleVu = 0;  // un corps : 1 il brûle, 2 il est éteint, noirci ; pour quelle piste ; l'horloge du jeu au dernier passage
    float brule = 0;                // depuis combien de secondes du jeu
    int battants[6]{-2, -1, -1, -1, -1, -1};  // les os de ses portières, de son capot et de son coffre (BATTANTS), pour une voiture gardée neuve
    bool aRefaire = false;          // ce qu'il porte ne s'enlève pas : une copie neuve le remplace (renouveler)
    float cuiteDe = 0;              // depuis quand elle en est une
    bool nuTete = false;            // il a perdu sa casquette ou ses lunettes pour de vrai (tomber) : ne pas les lui remettre
    int chutes = 0; long chuteA = 0;
    Entite chute;                   // ce que le jeu a fait tomber de lui, à enlever : la prise a déjà le sien
    struct Etui { int numero; Entite arme; float quand; };
    std::vector<Etui> etuis;        // les armes de ses étuis qu'on a cachées, et quand il les a lâchées
    bool marque = false;       // un objet qui porte des impacts de la prise
    int pisteRayee = -1, rayee = 0; // ses rayures : celles de quelle piste, et jusqu'où
    long rayerApres = 0;            // effacées : les suivantes attendent que le jeu l'ait fait
    bool raye = false;
    long verifier = 0;              // quand voir si elles ont pris, et combien de fois elles ont été refaites
    int refaites = 0;
    int salie = -1;                 // sa saleté : l'entrée de la piste, et quand on l'a vérifiée
    ULONGLONG salieVue = 0;
    int feux = -1, feux0 = -1;      // les lumières qu'on lui a données, et celles d'avant (headlights.h)
    int rampes = 0;                 // combien de fois on lui a demandé de refaire celles de sa rampe
    int feuxRefaits = 0;            // combien de fois on a demandé au jeu de refaire celles qui lui manquent
    ULONGLONG feuxVus = 0;
    int essaisTole = 0;             // une doublure : combien de fois on lui a demandé sa tôle
    long toleDe = 0;                // un double réduit à son morceau (confier) : l'image où il a eu la sienne, et pour quelle piste
    int toleA = -1;
    int portes[6]{-1, -1, -1, -1, -1, -1}, portes0[6]{};  // l'ouverture donnée à chaque portière (sur 200), et celle d'avant
    std::vector<Os> osAvant;        // un vrai véhicule : ses portes et ses roues avant la relecture
    std::vector<uint64_t> adresses; // les pièces de son squelette quand `os` a été fait, et pour quelle piste et forme
    int osPiste = -1, osForme = -2;
    std::vector<int16_t> os;        // quel os de la prise va sur chacun des siens
    std::vector<squelette::Partie> pieces;  // les pièces que ces os habillent, dans l'ordre
    Vec p{}, r{};                   // dernière place donnée
    bool pose = false;
    bool rendu = false;             // créé, puis rendu au jeu pour ne pas dépasser ce qu'il permet à un script
    bool leger = false;             // sans la pièce dont le jeu n'a que 150 places : voir lightweight.h
    bool loge = false;              // une fibre l'habille pour son prochain rôle
    int habits = -1;                // la piste dont il porte la tenue ou les pièces ; -1 : aucune
    long enMain = -100;             // la dernière image où il a été posé dans une main
    bool decor = false;             // un vrai objet de la carte, bousculé : tenu comme s'il était à nous
    Entite teint{};                 // l'objet que l'on a peint comme son original (teindre)
    int aspect = -1;                // celui de sa piste qu'il porte (Piste::aspects)
    int aspectFois = 0, aspectMuet = 0, aspectTotal = 0;  // combien de fois de suite il a fallu y revenir, ou le jeu ne disait rien de lui ; et en tout
    bool aspectBon = true;          // vérifié depuis qu'on le lui a donné
    ULONGLONG aspectA = 0;
    int plaqueFois = 0;             // combien de fois on lui a redonné sa plaque
    void vetir(int etape) { aspect = etape, aspectFois = aspectMuet = aspectTotal = plaqueFois = 0, aspectBon = false, aspectA = GetTickCount64() + 700; }
    int epaveDe = -1;               // une épave préparée d'avance : pour quelle piste
    float sol = 0;                  // … et à quelle hauteur elle attend
    int invisible = 0;              // le joueur, à montrer : depuis combien de passages le jeu le garde caché
    ULONGLONG ramene = 0;
    bool horsPrise = false;         // bousculé en dehors de la prise : remis debout le temps de la relecture
    Entite sage{};                  // le passant à qui l'on a interdit les petits gestes du jeu
    bool intrus = false;            // un objet que le jeu a fait apparaître pendant la relecture : il part avec elle
    // pour tout remettre
    Vec p0{}, r0{}, v0{};
    bool visible0 = true, choc0 = true, sansChoc = false, bouge = false;
    bool libre = false;             // personnage laissé à la physique du jeu, sans pesanteur
    int humain = -1; bool assis = false; Vec assisA{}; float assise = 0, assisEn = 0, assisDe = 0;  // ses semelles sur le sol (place::lireAssise)
    Entite voiture0{};
    int place0 = -3;
    uint64_t modeleV0 = 0;          // le modèle de cette voiture
    uint32_t arme = 0, arme0 = 0;   // un personnage : l'arme qu'on lui a mise en main, et celle d'avant
    bool estArme = false;           // un objet : l'arme de quelqu'un ; le jeu la cache lui-même quand elle est rangée
    ULONGLONG armeVue = 0;          // quand on lui a demandé de la sortir
    uint32_t munitions = 0;         // un tireur : le genre de ses balles, et combien il en avait
    int balles0 = 0;
    float utile = 0;                // dernier moment où il a servi
};

/// Ceux que ViceCut a remontrés à la fin d'une relecture : le jeu les dit encore cachés un moment. Fil du script.
inline std::unordered_set<uint64_t> g_remontres;
inline std::unordered_set<uint64_t> g_anciennes;  // ceux d'un essai d'avant, qu'il a quittés : une piste ne les montre plus
/// Une voiture cachée cache ses occupants, et ils le restent une fois dehors : ceux qui en sont sortis pendant le clip n'étaient jamais notés comme cachés
/// par nous, donc jamais remontrés. Des policiers invisibles entouraient le joueur à la sortie de l'éditeur. Revus dix secondes après la
/// fermeture ; et les objets du décor que le jeu n'a pas voulu supprimer se voient de nouveau.
struct Revenants {
    std::vector<std::pair<Entite, bool>> l;  // et si c'est un objet
    ULONGLONG de = 0, vu = 0;
    int gens = 0, objets = 0;
    void ouvrir(std::vector<std::pair<Entite, bool>>&& v) { l = std::move(v), de = GetTickCount64(), vu = 0, gens = objets = 0; }
    void revoir() {
        for (const auto& [e, objet] : l) {
            if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) || vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) continue;
            vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), vh::appel(jeu::SET_ENTITY_VISIBLE, e, true);
            g_remontres.insert(prise::Enregistreur::cle(e));
            (objet ? objets : gens)++;
        }
    }
    void finir() {
        if (l.empty()) return;
        int restent = 0;
        for (const auto& [e, objet] : l) restent += vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) && !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e);
        if (journal && gens + objets) journal(L"restés cachés après le clip, remontrés : " + std::to_wstring(gens) + L" fois des gens, " + std::to_wstring(objets) + L" fois des objets ; encore cachés : " + std::to_wstring(restent));
        l.clear();
    }
    void tic() {
        const ULONGLONG t = GetTickCount64();
        if (l.empty() || t - de < 300 || t - vu < 500) return;
        vu = t, revoir();
        if (t - de > 10000) finir();
    }
};
inline Revenants g_revenants;
/// La rue qui se repeuple à la sortie : le jeu y fait naître des passants cachés, et beaucoup le restaient plusieurs minutes, avec ou sans le nettoyage
/// de la partie (70 à 110 mesurés autour d'un ponton). Ils sont montrés ; ceux que le jeu cachait déjà avant l'ouverture restent cachés.
struct Fantomes {
    std::unordered_set<uint64_t> avant;                // cachés avant le clip : le jeu a ses raisons
    std::unordered_map<uint64_t, ULONGLONG> depuis;
    ULONGLONG de = 0, vu = 0;
    int montres = 0;
    template <class F>
    static void caches(F f) {
        static std::vector<Entite> t(4096);
        const int n = listes::toutes(0, t.data(), int(t.size()));
        for (int i = 0; i < n; i++) {
            const Entite& e = t[size_t(i)];
            const uint32_t type = population::lire(e);
            if (type >= 1 && type <= population::Passant && !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) f(e);
        }
    }
    void noter() {
        if (de) return void(de = 0);  // un clip après l'autre : ceux d'avant le premier
        avant.clear(), caches([&](const Entite& e) { avant.insert(prise::Enregistreur::cle(e)); });
    }
    void ouvrir() { de = GetTickCount64(), vu = 0, montres = 0, depuis.clear(); }
    void tic() {
        const ULONGLONG m = GetTickCount64();
        if (!de || m - vu < 400) return;
        vu = m;
        if (m - de > 30000) {
            if (journal && montres) journal(L"passants nés cachés à la sortie, montrés : " + std::to_wstring(montres));
            return void(de = 0);
        }
        caches([&](const Entite& e) {
            const uint64_t k = prise::Enregistreur::cle(e);
            if (avant.count(k) || g_ecartes.count(k) || vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, e, false)) return;
            if (const auto [i, neuf] = depuis.try_emplace(k, m); neuf || m - i->second < 700) return;  // il finit peut-être d'apparaître
            vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), vh::appel(jeu::SET_ENTITY_VISIBLE, e, true), depuis[k] = m, montres++;
        });
    }
};
inline Fantomes g_fantomes;
/// Les passants et les voitures de la partie s'en vont quand un clip s'ouvre, derrière l'écran de chargement : ils n'étaient que cachés, et il fallait les
/// tenir un par un (demandé). Le jeu nettoie lui-même et ne touche pas à ce qui est de mission ; ce qui doit rester passe
/// donc pour tel le temps qu'il finisse : les voitures du joueur, leurs passagers, et tout ce qui joue un rôle dans le clip. Presque personne ne
/// revient pendant le montage (tenirPause), quelques figurants cachés seulement, et la rue se repeuple à la sortie (Retour).
struct Nettoyage {
    static constexpr int VOITURES = 0x8, GENS = 0x40000;
    std::vector<Entite> conduites;                    // les dernières voitures où il est monté : à lui, même descendu depuis longtemps
    std::vector<std::pair<Entite, uint32_t>> abri;    // et ce que chacun était avant
    ULONGLONG vu = 0, de = 0;
    int avant[2]{}, apres[2]{}, passages = 0;
    bool coupe = false;                               // labo : comme avant, tout le monde reste
    static int compter(int g, std::vector<Entite>& t) { t.resize(4096); return listes::toutes(g, t.data(), int(t.size())); }
    /// Éditeur fermé, à chaque passage.
    void suivre(const Entite& moi) {
        const ULONGLONG t = GetTickCount64();
        if (t - vu < 500) return;
        vu = t;
        if (population::g_ou > 0) population::recompter();
        const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false);
        if (!v || (!conduites.empty() && conduites.back() == v)) return;
        std::erase(conduites, v), conduites.push_back(v);
        if (conduites.size() > 6) conduites.erase(conduites.begin());
    }
    template <class Garde>
    void vider(const Entite& moi, Garde garde) {
        rendre();
        if (coupe || population::g_ou <= 0) return;  // sans savoir abriter, on ne touche à rien
        static std::vector<Entite> t;
        std::unordered_set<uint64_t> k;
        const auto cle = [](const Entite& e) { return prise::Enregistreur::cle(e); };
        for (const Entite& v : conduites) k.insert(cle(v));
        for (const Entite& v : {vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false), vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE)}) if (v) k.insert(cle(v));
        k.insert(cle(moi));
        bool sur = true;
        for (int g : {1, 0}) {  // les voitures d'abord : leurs passagers en dépendent
            const int n = avant[g] = compter(g, t);
            for (int i = 0; i < n; i++) {
                const Entite& e = t[size_t(i)];
                const Entite tient = g ? vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{} : vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, e, false);
                if (!k.count(cle(e)) && !g_duMenu.count(cle(e)) && !garde(e) && !(tient && (k.count(cle(tient)) || g_duMenu.count(cle(tient))))) continue;
                k.insert(cle(e));
                const uint32_t type = population::lire(e);
                if (type == population::Mission) continue;
                if (type && population::mettre(e, population::Mission) && population::lire(e) == population::Mission) abri.push_back({e, type});
                else sur = false;
            }
        }
        if (!sur) {
            if (journal) journal(L"partie laissée telle quelle : une voiture du joueur ou du clip n'a pas pu être mise à l'abri");
            return rendre();
        }
        vh::appel(jeu::CLEAR_AREA, vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi, false), 1500.0f, VOITURES | GENS);
        de = GetTickCount64(), passages = 0;
    }
    /// Tout le monde redevient ce qu'il était.
    void rendre() {
        for (const auto& [e, type] : abri) if (population::lire(e) == population::Mission) population::mettre(e, type);
        abri.clear(), de = 0;
    }
    void tic() {
        static std::vector<Entite> t;
        if (de && ++passages == 3) for (int g : {0, 1}) apres[g] = compter(g, t);  // avant que ceux du clip n'arrivent
        if (!de || passages < 30 || GetTickCount64() - de < 700) return;  // le jeu finit de nettoyer aux images suivantes, et l'ouverture en est une longue
        int perdus = 0;
        for (const auto& [e, type] : abri) perdus += !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e);
        if (journal)
            journal(L"partie vidée : personnages " + std::to_wstring(avant[0]) + L" -> " + std::to_wstring(apres[0]) + L", véhicules " + std::to_wstring(avant[1]) + L" -> " + std::to_wstring(apres[1]) + L", " +
                    std::to_wstring(abri.size()) + L" mis à l'abri" + (perdus ? L", dont " + std::to_wstring(perdus) + L" perdus" : L""));
        rendre();
    }
};
inline Nettoyage g_nettoyage;
inline bool auJoueur(const Entite& e) {
    return std::find(g_nettoyage.conduites.begin(), g_nettoyage.conduites.end(), e) != g_nettoyage.conduites.end() || vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE) == e;
}
inline void confier(std::vector<Entite>&, std::vector<Entite>&, const Entite&);  // à la fermeture : ce qui n'a pas voulu partir, et les véhicules remis à leur place
inline bool seVoit(const Entite& e) { return vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e) || g_remontres.count(prise::Enregistreur::cle(e)); }

inline Vec g_dernierRegard;             // où regardait la dernière prise, et quand elle s'est fermée
inline ULONGLONG g_derniereFin = 0;

inline int g_cuisson = 24;              // labo : combien de passages une épave brûle après un saut
inline float d2(const Vec& a, const Vec& b) { return prise::Enregistreur::distance2(a, b); }

/// Trop loin pour un vrai mouvement (plus de 540 km/h) : l'entité ou la caméra a sauté.
inline bool saut(const Vec& a, const Vec& b, float mini, float dt) {
    const float m = std::max(mini, 150 * dt);
    return d2(a, b) > m * m;
}
/// Entre deux clés, à l'instant X.
inline void entre(const Cle& a, const Cle& b, float x, Vec& o, Vec& r) {
    float k = b.t > a.t ? (x - a.t) / (b.t - a.t) : 0;
    k = k < 0 ? 0 : k > 1 ? 1 : k;
    o = vec(a.p), r = vec(a.r);
    if (saut(o, vec(b.p), 15, b.t - a.t)) return;  // téléporté : pas de glissade
    o.x += (b.p[0] - a.p[0]) * k, o.y += (b.p[1] - a.p[1]) * k, o.z += (b.p[2] - a.p[2]) * k;
    r.x = melerAngle(a.r[0], b.r[0], k), r.y = melerAngle(a.r[1], b.r[1], k), r.z = melerAngle(a.r[2], b.r[2], k);
}
/// Les deux clés d'une piste autour de l'instant X.
inline std::pair<size_t, size_t> autour(const Piste& p, float x) {
    const size_t i = size_t(std::upper_bound(p.cles.begin(), p.cles.end(), x, [](float y, const Cle& c) { return y < c.t; }) - p.cles.begin());
    const size_t a = i ? i - 1 : 0;
    return {a, i < p.cles.size() ? i : a};
}
/// Un corps qui tombe est couché avec son repère ; quand le jeu en a fini avec sa chute, il redresse le repère d'un coup et recouche les os dedans. Entre ces deux
/// images, mêler deux repères faisait flotter le corps à trente centimètres du sol, un éclair à vitesse normale, bien visible au ralenti.
inline bool bascule(const Piste& p, size_t a, size_t b) {
    if (p.genre != prise::Ped || a == b) return false;
    const Cle &u = p.cles[a], &v = p.cles[b];
    if (v.t - u.t > 0.12f) return false;
    const float dz = std::fabs(v.p[2] - u.p[2]);
    if (std::max(place::ecartAngle(u.r[0], v.r[0]), place::ecartAngle(u.r[1], v.r[1])) > 0.6f) return true;
    return dz > 0.5f && a && std::fabs(u.p[2] - p.cles[a - 1].p[2]) < 0.03f;
}
inline bool bascule(const Piste& p, float x) {
    if (p.genre != prise::Ped || p.cles.empty()) return false;
    const auto [a, b] = autour(p, x);
    return bascule(p, a, b);
}
/// Son repère s'est-il redressé entre ces deux instants ?
inline bool redresse(const Piste& p, float x, float y) {
    if (p.genre != prise::Ped || p.cles.empty()) return false;
    for (size_t i = autour(p, std::min(x, y)).first, j = autour(p, std::max(x, y)).first; i < j; i++) if (bascule(p, i, i + 1)) return true;
    return false;
}
inline void placeEn(const Piste& p, float x, Vec& o, Vec& r) {
    const auto [a, b] = autour(p, x);
    if (bascule(p, a, b)) return void((o = vec(p.cles[a].p), r = vec(p.cles[a].r)));
    entre(p.cles[a], p.cles[b], x, o, r);
}

inline mains::Repere enRepere(const Vec& o, const Vec& r) {
    mains::Repere x;
    const Axes v = axes(r);
    squelette::quaternion(v.m, x.q);
    return x.p[0] = o.x, x.p[1] = o.y, x.p[2] = o.z, x;
}
inline void horsRepere(const mains::Repere& x, Vec& o, Vec& r) {
    Axes v{};
    for (int k = 0; k < 3; k++) {
        const float u[3]{k == 0 ? 1.f : 0.f, k == 1 ? 1.f : 0.f, k == 2 ? 1.f : 0.f};
        float z[3];
        squelette::tourner(x.q, u, z);
        for (int j = 0; j < 3; j++) v.m[j][k] = z[j];
    }
    o = {x.p[0], x.p[1], x.p[2], 0}, r = angles(v);
}
/// La place de P vue de celui qui le porte, Q, à l'instant X : chacun lu à l'image où il était vraiment avec l'autre (TARD, held_items.h).
inline mains::Repere vuDe(const Prise& P, const Piste& p, const Piste& q, float x, int tard) {
    const auto& l = P.cadence(p.couche);
    const auto ici = [&](std::ptrdiff_t k) {
        const auto im = [&](int d) { return l[size_t(std::clamp<std::ptrdiff_t>(k + d, 0, std::ptrdiff_t(l.size()) - 1))]; };
        Vec o, r, u, v;
        // L'image où son repère se redresse, les deux se lisent ensemble : vue du repère encore couché, l'arme partait un mètre au-dessus de lui.
        const float avant = im(tard / 3 - 1);
        placeEn(q, redresse(q, avant, im(0)) ? im(0) : avant, u, v), placeEn(p, im(tard % 3 - 1), o, r);
        return mains::dans(enRepere(u, v), enRepere(o, r));
    };
    if (l.empty()) { Vec o, r, u, v; placeEn(q, x, u, v), placeEn(p, x, o, r); return mains::dans(enRepere(u, v), enRepere(o, r)); }
    const std::ptrdiff_t k = std::max<std::ptrdiff_t>(std::upper_bound(l.begin(), l.end(), x) - l.begin() - 1, 0);
    mains::Repere a = ici(k);
    if (size_t(k) + 1 >= l.size() || x <= l[size_t(k)] || redresse(q, l[size_t(k)], l[size_t(k) + 1])) return a;
    const mains::Repere b = ici(k + 1);
    const float f = (x - l[size_t(k)]) / std::max(l[size_t(k) + 1] - l[size_t(k)], 1e-5f), s = a.q[0] * b.q[0] + a.q[1] * b.q[1] + a.q[2] * b.q[2] + a.q[3] * b.q[3] < 0 ? -1.f : 1.f;
    float n = 0;
    for (int i = 0; i < 3; i++) a.p[i] += (b.p[i] - a.p[i]) * f;
    for (int i = 0; i < 4; i++) a.q[i] += (s * b.q[i] - a.q[i]) * f, n += a.q[i] * a.q[i];
    for (float& i : a.q) i /= std::sqrt(n);
    return a;
}
/// L'arme refaite n'a pas toujours les pièces de la vraie, et son canon peut être plus long : la flamme, qui en sortait en ICI, passe au BOUT de celui que l'on voit.
inline void auBout(vfx::Repere& r, const float* ici, const float* bout) {
    for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) r.m[12 + k] += (bout[j] - ici[j]) * r.m[j * 4 + k];
}
/// Une arme là où on la voit : dans la main ou le dos de celui qui la porte, pas à sa propre trace, qui traîne d'une image derrière lui.
inline vfx::Repere surLui(const Prise& P, const Piste& arme, float x, Vec o, Vec r) {
    const mains::Repere e = vuDe(P, arme, P.pistes[size_t(arme.porteurArme)], x, mains::EnRetard);
    horsRepere(mains::suite(enRepere(o, r), e.q, e.p), o, r);
    return vfx::repere(o, r);
}

/// Au ralenti (la mort du joueur), le jeu endort un débris qui bouge à peine : une tôle appuyée contre la voiture restait pendue en l'air une fois la voiture
/// partie. Elle retombe quand son appui s'en va, aussi lentement que tout ce qui tombe alors autour d'elle.
inline int retomber(Prise& P) {
    int combien = 0;
    const auto distance = [](const Piste& v, float t, const Cle& c) { Vec o, r; placeEn(v, t, o, r); return std::sqrt(d2(o, vec(c.p))); };
    for (size_t i = 0; i < P.pistes.size(); i++) {
        Piste& p = P.pistes[i];
        if (p.genre != prise::Objet || p.ecartee || p.arme || p.porteur >= 0 || p.cles.size() < p.ajoutees + 8) continue;
        const Cle z = p.cles.back();
        const float fin = std::min(p.fin, P.duree);
        if (fin - z.t < 0.6f || d2(vec(p.cles[p.ajoutees].p), vec(z.p)) < 1) continue;
        // Une voiture tout près à cet instant, puis partie.
        float part = 1e9f;
        for (const Piste& v : P.pistes) {
            if (v.genre != prise::Voiture || v.ecartee || v.cles.empty() || z.t < v.debut || z.t >= v.fin) continue;
            const float la = distance(v, z.t, z);
            if (la > 3.5f) continue;
            for (float t = z.t; t < std::min(fin, v.fin); t += 0.1f) if (distance(v, t, z) > la + 1.2f) { part = std::min(part, t); break; }
        }
        if (part > fin - 0.3f) continue;
        // Le sol, d'après ce qui est tombé autour ; et la chute, d'après ce qui vole.
        float sol = z.p[2];
        std::vector<float> chutes;
        for (const Piste& q : P.pistes) {
            if (q.genre != prise::Objet || q.ecartee || q.cles.size() < 2 || &q == &p || q.fin < z.t || q.debut > part) continue;
            const Cle& c = q.cles.back();
            const float x = c.p[0] - z.p[0], y = c.p[1] - z.p[1];
            if (x * x + y * y < 6 * 6 && c.p[2] > z.p[2] - 3) sol = std::min(sol, c.p[2]);
            if (x * x + y * y > 40 * 40) continue;
            for (float t = part - 1; t < part + 1; t += 0.4f) {
                if (t < q.debut || t + 0.8f > q.cles.back().t) continue;
                Vec a, b, d, u;
                placeEn(q, t, a, u), placeEn(q, t + 0.4f, b, u), placeEn(q, t + 0.8f, d, u);
                const float g = -(d.z - 2 * b.z + a.z) / 0.16f, vx = d.x - a.x, vy = d.y - a.y;
                if (vx * vx + vy * vy > 0.2f * 0.2f && g > 0.1f && g < 14) chutes.push_back(g);
            }
        }
        const float h = z.p[2] - sol - 0.04f;
        if (h < 0.4f || h > 3 || chutes.size() < 4) continue;
        std::nth_element(chutes.begin(), chutes.begin() + long(chutes.size() / 2), chutes.end());
        const float g = chutes[chutes.size() / 2], T = std::sqrt(2 * h / g);
        if (g > 5) continue;  // au rythme normal, rien ne s'endort en l'air
        const float PI = 3.14159265f;
        Cle a = z, b = z;
        a.t = part, b.t = part + T, b.p[2] = z.p[2] - h, b.r[0] = 0, b.r[1] = std::round(z.r[1] / PI) * PI;  // elle finit à plat
        const int n = std::max(2, int(T * 30));
        p.cles.push_back(a);
        for (int k = 1; k <= n; k++) {
            const float s = T * float(k) / float(n);
            Vec o, u;
            entre(a, b, a.t + s, o, u);
            p.cles.push_back({a.t + s, {o.x, o.y, z.p[2] - g * s * s / 2}, {u.x, u.y, u.z}});
        }
        combien++;
    }
    return combien;
}

// ---- les objets que transporte un véhicule
/// Le chargement d'un camion, une bâche accrochée au coffre : le jeu ne les replace qu'après le véhicule, et la prise les a donc
/// lus une image trop tard. À 190 km/h la bâche flottait un mètre derrière. On retrouve qui porte quoi (l'objet n'y
/// bouge pas, avec ou sans cette image de retard), et l'objet suit ensuite son véhicule, à sa place dedans.
/// Un morceau est né un peu avant que la prise ne le voie : quand la tôle de sa voiture le dit parti. Il était alors encore à sa place, et vole de là.
/// Un panneau : les os portent sa tête en l'air, puis le jeu en fait un morceau, que la prise voit quelques images plus tard. On part de la dernière place
/// que les os lui donnaient.
inline void prolonger(const Prise& P, Piste& v, Arrache& m) {
    Piste& q = const_cast<Prise&>(P).pistes[size_t(m.piste)];
    m.t = q.debut;
    if (v.poses.empty() || m.ou.empty()) return;
    const size_t b = m.os[0];
    std::vector<Os> x, droit;
    deballer(P, v, 0, droit), x = droit;
    if (b >= x.size()) return;
    float t = -1;
    Os la{};
    for (size_t i = 1; i < v.poses.size() && v.poses[i].t <= q.debut + 0.001f; i++) {
        const Os avant = x[b];
        deballer(P, v, int(i), x);
        if (squelette::ecart(avant, x[b]) > 0.003f || t < 0) t = v.poses[i].t, la = x[b];
    }
    if (t < 0 || q.debut - t < 0.002f || q.debut - t > 0.6f) return;
    // Où est le repère du morceau, vu de l'objet : le parent de l'os n'a pas bougé, sa place se déduit de celle de l'os avant le choc.
    const auto suite = [](const Os& a, const Os& c) { Os r{}; squelette::multiplier(a.q, c.q, r.q), squelette::tourner(a.q, c.p, r.p); for (int k = 0; k < 3; k++) r.p[k] += a.p[k]; return r; };
    const auto inverse = [](const Os& a) { Os r{}; for (int k = 0; k < 4; k++) r.q[k] = k < 3 ? -a.q[k] : a.q[k]; float p[3]; squelette::tourner(r.q, a.p, p); for (int k = 0; k < 3; k++) r.p[k] = -p[k]; return r; };
    const Os lieu = suite(suite(suite(m.ou[0], inverse(droit[b])), la), inverse(m.ou[0]));
    Vec o, r, w, u;
    placeEn(v, t, o, r);
    Axes a;
    for (int k = 0; k < 3; k++) {
        const float e[3]{k == 0 ? 1.f : 0, k == 1 ? 1.f : 0, k == 2 ? 1.f : 0};
        float s_[3];
        squelette::tourner(lieu.q, e, s_);
        for (int j = 0; j < 3; j++) a.m[j][k] = s_[j];
    }
    dehors(o, r, Vec{lieu.p[0], lieu.p[1], lieu.p[2], 0}, angles(a), w, u);
    if (d2(w, vec(q.cles.front().p)) > 12 * 12) return;
    q.cles.insert(q.cles.begin(), Cle{t, {w.x, w.y, w.z}, {u.x, u.y, u.z}});
    m.t = q.debut = t;
}
/// Une voiture réparée a retrouvé ses roues et ses portes ; celles d'avant sont encore par terre. Un os de la voiture ne montre qu'un morceau, le plus récent.
inline void laisserLesVieux(Prise& P, Piste& v) {
    if (v.genre != prise::Voiture) return;
    const auto entiere = [&](const Arrache& m) {
        const RefPose* c = nullptr;
        for (const RefPose& x : v.toles) if (x.t <= m.t + 0.6f) c = &x;
        if (!c) {  // jamais cabossée : sa santé le dit
            const EtatVoiture* s = nullptr;
            for (const auto& x : v.voitures) if (x.first <= m.t + 0.6f) s = &x.second;
            return s && s->carrosserie >= 0.995f && !s->pneus && !s->portes;
        }
        uint16_t n = 0;
        if (c->ou) memcpy(&n, P.o.data() + c->ou + 6, 2);
        return !c->ou || (m.os[0] < n && !(P.o[c->ou + 9 + m.os[0] / 8] >> (m.os[0] % 8) & 1));
    };
    for (size_t i = 0; i < v.arraches.size();) {
        const Arrache& m = v.arraches[i];
        const bool double_ = std::any_of(v.arraches.begin() + long(i) + 1, v.arraches.end(), [&](const Arrache& x) { return x.piste != m.piste && x.os[0] == m.os[0]; });
        if (!double_ && !entiere(m)) { i++; continue; }
        P.pistes[size_t(m.piste)].orpheline = true;
        P.laisses.push_back({int(&v - P.pistes.data()), m}), P.laisses.back().second.sur = m.t;
        v.arraches.erase(v.arraches.begin() + long(i));
    }
}
/// L'os principal d'un pare-chocs porte sa coque, les autres ses phares et sa grille. Quand il s'arrache, le jeu ne déplace que ces derniers : le premier
/// garde la place qu'il avait sur la voiture, puis la même dans le repère du morceau. Rejouée telle quelle, la coque restait collée à la voiture un quart de
/// seconde pendant que ses phares volaient, puis partait loin d'eux, sous la route. Elle les suit donc depuis la rupture, à la place qu'elle
/// avait entre eux juste avant. VU : quand la prise a connu le morceau.
inline void recoller(const Prise& P, Piste& v, Piste& q, Arrache& m, float vu) {
    constexpr float REMONTE = 3, ACCORD = 0.15f;
    if (m.os.size() < 2 || v.poses.empty() || q.cles.empty()) return;
    const auto place = [](const float* a, const float* b) { return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); };
    const auto dans = [](const Os& a, const Os& b) {  // b, donné dans le repère de a
        Os r = b;
        float x[3];
        squelette::multiplier(a.q, b.q, r.q), squelette::tourner(a.q, b.p, x);
        for (int y = 0; y < 3; y++) r.p[y] = a.p[y] + x[y];
        return r;
    };
    const auto envers = [](const Os& a) {
        Os r = a;
        for (int y = 0; y < 3; y++) r.q[y] = -a.q[y];
        float x[3];
        squelette::tourner(r.q, a.p, x);
        for (int y = 0; y < 3; y++) r.p[y] = -x[y];
        return r;
    };
    // Les os du morceau sur la voiture, chacun d'après celui qui le porte, à chacune de ses poses avant VU.
    const auto apres = [](float x, const RefPose& c) { return x < c.t; };
    const int fin = int(std::upper_bound(v.poses.begin(), v.poses.end(), vu + 0.005f, apres) - v.poses.begin()) - 1;
    int de = std::max(0, int(std::upper_bound(v.poses.begin(), v.poses.end(), vu - REMONTE, apres) - v.poses.begin()) - 1), e = de;
    if (fin <= de) return;
    while (e > 0 && !v.poses[size_t(e)].entiere) e--;
    std::vector<std::vector<Os>> l;
    std::vector<Os> w;
    const int16_t garde = v.premiers;
    for (; e <= fin; e++) {
        deballer(P, v, e, w);
        if (e < de) continue;
        auto& x = l.emplace_back();
        for (const uint16_t o : m.os) x.push_back(o < w.size() ? w[o] : Os{});
    }
    v.premiers = garde;
    const int n = int(l.size());
    if (!l[size_t(n - 1)][0].la || !l[size_t(n - 1)][1].la || place(l[size_t(n - 1)][0].p, m.ou[0].p) > 0.4f) return;
    // Où serait le premier, d'après le K-ième, s'il était porté comme à la pose I.
    const auto selon = [&](int i, size_t k) { return dans(m.ou[k], envers(l[size_t(i)][k])); };
    std::vector<size_t> portes;  // ceux que le premier porte directement
    const Os la = selon(n - 1, 1);
    for (size_t k = 1; k < m.os.size(); k++) if (l[size_t(n - 1)][k].la && place(selon(n - 1, k).p, la.p) < 0.05f && (k == 1 || place(l[size_t(n - 1)][k].p, l[size_t(n - 1)][0].p) > 0)) portes.push_back(k);
    int r = n - 1;  // la dernière où ils tenaient encore : ils y sont tordus chacun à sa façon, ou ne bougent pas
    for (; r > 0; r--) {
        const Os a = selon(r, 1);
        if (std::any_of(portes.begin(), portes.end(), [&](size_t k) { return !l[size_t(r)][k].la || place(selon(r, k).p, a.p) > ACCORD; })) break;
        if (place(l[size_t(r)][1].p, l[size_t(r - 1)][1].p) < 0.01f) break;
    }
    if (r == n - 1) return;
    // Le choc les a tordus un moment : leur vraie place entre eux est celle d'avant lui, la dernière où rien ne bougeait. Vérifié dans le jeu :
    // ainsi seulement, le pare-chocs touche le sol, sans s'y enfoncer, aux trois endroits où il s'est posé.
    const auto calme = [&](int i) { return std::all_of(portes.begin(), portes.end(), [&](size_t k) { return l[size_t(i)][k].la && l[size_t(i - 1)][k].la && place(l[size_t(i)][k].p, l[size_t(i - 1)][k].p) < 0.003f; }); };
    int s = r;
    while (s >= 3 && !(calme(s) && calme(s - 1) && calme(s - 2))) s--;
    if (s < 3) s = 0;
    Os c{};
    std::vector<size_t> bons;
    for (const size_t k : portes) {
        if (!l[size_t(s)][k].la) continue;
        bons.push_back(k);
        const Os x = selon(s, k);
        float d = 0;
        for (int y = 0; y < 4; y++) d += c.q[y] * x.q[y];
        for (int y = 0; y < 4; y++) c.q[y] += d < 0 ? -x.q[y] : x.q[y];
    }
    const float norme = std::sqrt(c.q[0] * c.q[0] + c.q[1] * c.q[1] + c.q[2] * c.q[2] + c.q[3] * c.q[3]);
    if (bons.empty() || norme < 1e-4f) return;
    for (float& x : c.q) x /= norme;
    for (const size_t k : bons) {
        float x[3];
        squelette::tourner(c.q, l[size_t(s)][k].p, x);
        for (int y = 0; y < 3; y++) c.p[y] += (m.ou[k].p[y] - x[y]) / float(bons.size());
    }
    c.la = true;
    if (place(c.p, m.ou[0].p) < ACCORD) return;
    const Os vieux = m.ou[0], relie = dans(envers(m.ou[1]), c);
    const auto corriger = [&](std::vector<Os>& ou) {
        if (ou.size() != m.os.size() || place(ou[0].p, vieux.p) > 0.01f) return;
        const Os x = dans(ou[1], relie), avant = ou[0];
        for (Os& o : ou) if (place(o.p, avant.p) < 0.001f) { const Os y = o; o = x, o.la = y.la, o.parti = y.parti, o.libre = y.libre; }  // et ceux qui sont posés dessus
    };
    for (auto& f : m.formes) corriger(f.second);
    corriger(m.ou);
    // Son vol, de la rupture à VU : il reste dans le repère de la voiture, et ce sont ses os qui s'en éloignent. Ainsi il tourne sans à-coup.
    std::vector<Cle> cles;
    std::vector<std::pair<float, std::vector<Os>>> vol;
    for (int i = r; i < n; i++) {
        const float t = v.poses[size_t(de + i)].t;
        const auto& x = l[size_t(i)];
        if (t > vu - 0.002f || !x[0].la || !x[1].la) continue;
        const Os bloc = i == r ? dans(x[0], envers(c)) : dans(dans(x[0], x[1]), envers(m.ou[1]));
        auto& f = vol.emplace_back(t, m.ou).second;
        for (Os& o : f) o = dans(bloc, o);
        Vec o, u;
        placeEn(v, t, o, u);
        cles.push_back({t, {o.x, o.y, o.z}, {u.x, u.y, u.z}});
    }
    if (vol.empty()) return;
    for (const Cle& k : v.cles) if (k.t > vol[0].first && k.t < vu - 0.002f) cles.push_back(k);
    std::sort(cles.begin(), cles.end(), [](const Cle& a, const Cle& b) { return a.t < b.t; });
    q.cles.erase(q.cles.begin(), std::find_if(q.cles.begin(), q.cles.end(), [&](const Cle& x) { return x.t > vu - 0.002f; }));
    q.cles.insert(q.cles.begin(), cles.begin(), cles.end());
    m.t = q.debut = vol[0].first;
    m.formes.insert(m.formes.begin(), {vu, m.ou}), m.ou = vol[0].second;
    m.formes.insert(m.formes.begin(), vol.begin() + 1, vol.end());
    P.recolles++;
}
inline void recoller(Prise& P) {
    for (Piste& v : P.pistes)
        for (size_t i = 0; v.genre == prise::Voiture && i < v.arraches.size(); i++) {
            Arrache& m = v.arraches[i];
            if (std::none_of(v.arraches.begin(), v.arraches.begin() + long(i), [&](const Arrache& x) { return x.piste == m.piste; })) recoller(P, v, P.pistes[size_t(m.piste)], m, m.sur);
        }
}
/// Un morceau est dessiné par sa voiture, et le jeu ne dessine rien d'une voiture hors de l'image : elle s'en va, on regarde le pare-chocs resté par terre, il
/// disparaissait (à 130 m mais dans le champ, il se voit). Dès qu'elle s'en éloigne, un double de la voiture suit donc le morceau, sur ses propres
/// clés, réduit à lui. De même pour ceux que la voiture n'attend plus, réparée depuis. On ne le fait que pour ceux que la caméra du clip a pu voir.
inline int confier(Prise& P) {
    constexpr float LOIN = 4, PORTEE = 90;
    constexpr size_t AU_PLUS = 16;
    struct Choix { float poids; int v; size_t rang; Arrache m; float de; bool laisse; };
    std::vector<Choix> l;
    const auto retenir = [&](int iv, size_t rang, const Arrache& m, bool laisse) {
        const Piste &v = P.pistes[size_t(iv)], &q = P.pistes[size_t(m.piste)];
        if (v.ecartee || v.cles.empty() || v.poses.empty() || q.cles.empty() || m.ou.empty()) return;
        const float fin = std::min(q.fin, P.duree);
        float de = -1, poids = 0;
        for (float t = std::max(m.sur, q.debut) + (laisse ? 0 : 0.2f); t < fin && (de < 0 || t < fin); t += de < 0 ? 0.05f : 0.5f) {
            Vec o, r, w, u, x, y;
            placeEn(q, t, o, r), placeEn(v, t, w, u);
            dehors(o, r, vec(m.forme(0, t).p), {}, x, y);
            if (de < 0) {
                if (!laisse && d2(x, w) < LOIN * LOIN) continue;
                de = t;
            }
            if (P.cams.empty()) { poids += 1; continue; }
            auto c = std::upper_bound(P.cams.begin(), P.cams.end(), t, [](float a, const Camera& k) { return a < k.t; });
            const Vec cam = vec((c == P.cams.begin() ? c : c - 1)->p);
            if (x.z < cam.z - 25) continue;  // passé sous la route
            if (const float d = std::sqrt(d2(x, cam)); d < PORTEE) poids += 1 - d / PORTEE;
        }
        if (de >= 0 && poids > 0.2f) l.push_back({poids * (m.os.size() > 1 ? 2.f : 1.f), iv, rang, m, de, laisse});
    };
    for (size_t i = 0; i < P.pistes.size(); i++) {
        const Piste& v = P.pistes[i];
        for (size_t k = 0; v.genre == prise::Voiture && k < v.arraches.size(); k++)
            if (std::count_if(v.arraches.begin(), v.arraches.end(), [&](const Arrache& x) { return x.piste == v.arraches[k].piste; }) == 1) retenir(int(i), k, v.arraches[k], false);
    }
    for (const auto& [v, m] : P.laisses) if (P.pistes[size_t(v)].genre == prise::Voiture) retenir(v, 0, m, true);
    std::sort(l.begin(), l.end(), [](const Choix& a, const Choix& b) { return a.poids > b.poids; });
    if (l.size() > AU_PLUS) l.resize(AU_PLUS);
    uint32_t id = 0;
    for (const Piste& p : P.pistes) id = std::max(id, p.id);
    for (Choix& c : l) {
        const Piste& q = P.pistes[size_t(c.m.piste)];
        Piste p = P.pistes[size_t(c.v)];
        const auto apres = [&](float x, const RefPose& y) { return x < y.t; };
        const float quand = c.laisse ? c.m.t : c.de;
        // Les bosses et la pose de l'instant où il est parti ; les siennes ne changent plus.
        const auto pose = std::upper_bound(p.poses.begin(), p.poses.end(), quand, apres), tole = std::upper_bound(p.toles.begin(), p.toles.end(), quand + 0.6f, apres);
        size_t fin = size_t(std::max<long long>(1, pose - p.poses.begin())), debut = fin - 1;
        while (debut > 0 && !p.poses[debut].entiere) debut--;
        if (!p.poses[debut].entiere) continue;
        p.poses = std::vector<RefPose>(p.poses.begin() + long(debut), p.poses.begin() + long(fin));
        for (RefPose& x : p.poses) x.t = std::min(x.t, c.de - 0.01f);
        p.toles.erase(tole, p.toles.end());
        std::erase_if(p.eclats, [&](const auto& x) { return x.first > quand + 0.6f; });
        std::erase_if(p.rayures, [&](const RefPose& x) { return x.t > quand; });
        std::erase_if(p.saletes, [&](const auto& x) { return x.first > quand; });
        std::erase_if(p.usures, [&](const auto& x) { return x.first > quand; });
        p.voitures.clear(), p.peds.clear(), p.vitrages.clear(), p.chocs.clear(), p.optiques.clear(), p.portes.clear(), p.corps.clear(), p.roues.clear(), p.conduite.clear();
        p.feux = {{c.de, 0}};
        p.id = ++id, p.seul = p.repose = true, p.joueur = p.duJoueur = p.ecartee = false;
        p.e = {}, p.racine = p.porteur = -1, p.debut = p.vue = c.de, p.fin = q.fin;
        p.cles.clear();
        Vec o, r;
        placeEn(q, c.de, o, r), p.cles.push_back({c.de, {o.x, o.y, o.z}, {r.x, r.y, r.z}});
        for (const Cle& x : q.cles) if (x.t > c.de) p.cles.push_back(x);
        c.m.relais = -1, p.arraches = {c.m};
        if (!c.laisse) P.pistes[size_t(c.v)].arraches[c.rang].relais = int(P.pistes.size());
        P.parId[p.id] = int(P.pistes.size()), P.pistes.push_back(std::move(p));
    }
    return int(l.size());
}
inline void detacher(Prise& P) {
    for (Piste& v : P.pistes) laisserLesVieux(P, v);
    for (Piste& v : P.pistes)
        for (size_t i = 0; i < v.arraches.size(); i++) {
            Arrache& m = v.arraches[i];
            Piste& q = P.pistes[size_t(m.piste)];
            m.sur = m.t;
            if (q.cles.empty() || v.cles.empty() || std::any_of(v.arraches.begin(), v.arraches.begin() + long(i), [&](const Arrache& x) { return x.piste == m.piste; })) continue;
            if (v.genre == prise::Objet) { prolonger(P, v, m); continue; }
            const size_t os = m.os[0];
            float depart = -1;
            for (const RefPose& c : v.toles) {
                if (c.t > m.t + 0.05f) break;
                uint16_t n = 0;
                if (c.ou) memcpy(&n, P.o.data() + c.ou + 6, 2);
                const bool parti = os < n && P.o[c.ou + 9 + os / 8] >> (os % 8) & 1;
                depart = !parti ? -1 : depart < 0 ? c.t : depart;
            }
            if (depart < 0 || m.t - depart < 0.002f || m.t - depart > 0.8f || depart <= v.debut) continue;
            Vec o, r;
            placeEn(v, depart, o, r);
            q.cles.insert(q.cles.begin(), Cle{depart, {o.x, o.y, o.z}, {r.x, r.y, r.z}});
            m.t = q.debut = depart;
        }
}
/// Qui est assis où n'est lu que deux fois par seconde, et le jeu dit encore assis celui que l'on tire de sa voiture : gardé sur son siège, il se
/// téléportait à côté une demi-seconde plus tard. Ses places, elles, disent quand il l'a vraiment quitté.
inline void descendre(Prise& P) {
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Ped || p.cles.size() < 2) continue;
        for (size_t i = 0; i + 1 < p.peds.size(); i++) {
            const EtatPed &assis = p.peds[i].second, &apres = p.peds[i + 1].second;
            if (assis.place < -1 || (apres.place >= -1 && apres.voiture == assis.voiture)) continue;
            const auto it = P.parId.find(assis.voiture);
            if (it == P.parId.end() || P.pistes[size_t(it->second)].cles.size() < 2) continue;
            const Piste& v = P.pistes[size_t(it->second)];
            const float fin = p.peds[i + 1].first, de = std::max(p.peds[i].first, fin - 4.f);
            const auto dedans = [&](float t) {
                Vec o, r, w, u;
                placeEn(p, t, o, r), placeEn(v, t, w, u);
                const float c = std::cos(u.z), s = std::sin(u.z), x = o.x - w.x, y = o.y - w.y;
                return Vec{x * c + y * s, y * c - x * s, o.z - w.z, 0};
            };
            const Vec siege = dedans(de);
            float t = fin;
            while (t - 0.02f > de && d2(dedans(t - 0.02f), siege) > 0.07f * 0.07f) t -= 0.02f;
            if (t < fin) p.peds[i + 1].first = t, P.descentes++;
        }
    }
}
/// Loin du joueur, ou dans son dos, le jeu fait rouler des véhicules sans personne dedans : il n'y met quelqu'un qu'à l'approche, et l'en retire dès qu'on
/// s'éloigne. Le joueur ne le voit jamais ; dans un clip, si : un scooter roulait tout seul (287 des 1319 véhicules d'une prise en ville). Celui
/// que le jeu a retiré garde donc sa place tant que son véhicule est là ; à qui n'a jamais eu personne, on donne un conducteur de la même prise.
inline void conduire(Prise& P) {
    if (P.version < 2) return;
    struct Assis { float de, a; int ped; int8_t place; };
    std::unordered_map<int, std::vector<Assis>> dans;
    const auto finDe = [&](const Piste& p) { return std::min(p.fin, P.duree); };
    const auto compter = [&] {
        dans.clear();
        for (size_t i = 0; i < P.pistes.size(); i++) {
            const Piste& p = P.pistes[i];
            if (p.genre != prise::Ped || p.ecartee) continue;
            for (size_t k = 0; k < p.peds.size(); k++) {
                const EtatPed& e = p.peds[k].second;
                if (e.place < -1) continue;
                const float de = k ? p.peds[k].first : p.debut, a = k + 1 < p.peds.size() ? p.peds[k + 1].first : finDe(p);
                if (const auto v = P.parId.find(e.voiture); v != P.parId.end() && a > de) dans[v->second].push_back({de, a, int(i), e.place});
            }
        }
    };
    const auto brulee = [](const Piste& v) {
        for (const auto& [t, e] : v.voitures) if (e.moteur <= 0 && e.reservoir <= 0 && e.carrosserie < 0.6f) return t;
        return 1e9f;
    };
    // Combien de temps elle roule.
    const auto roule = [](const Piste& v) {
        float total = 0;
        for (size_t i = 0, j = 0; i < v.cles.size(); i++) {
            while (j + 1 < i && v.cles[i].t - v.cles[j + 1].t >= 0.5f) j++;
            const float dt = v.cles[i].t - v.cles[j].t;
            if (dt < 0.4f || dt > 3 || d2(vec(v.cles[i].p), vec(v.cles[j].p)) < 9 * dt * dt) continue;
            total += v.cles[i].t - v.cles[i - 1].t;
        }
        return total;
    };
    const auto siege = [&](const Piste& p, const Piste& v, float t) {
        Vec o, r, w, u, q, z;
        placeEn(p, t, o, r), placeEn(v, t, w, u), dedans(w, u, o, r, q, z);
        return Cle{t, {q.x, q.y, q.z}, {z.x, z.y, z.z}};
    };
    const auto cleDans = [&](const Piste& v, Cle s, float t) {
        Vec w, u, o, r;
        placeEn(v, t, w, u), dehors(w, u, vec(s.p), vec(s.r), o, r);
        return Cle{t, {o.x, o.y, o.z}, {r.x, r.y, r.z}};
    };
    // Le tenir dans V de T0 à T1, à la place S : avant ses propres clés, ou après.
    const auto tenir = [&](Piste& p, int v, Cle s, float t0, float t1, bool devant) {
        if (p.porteur >= 0 && p.porteur != v) return false;
        if (p.porteur < 0) p.porteur = v, p.dedans = p.cles, p.porte.assign(p.cles.size(), 0);
        const Cle c[]{cleDans(P.pistes[size_t(v)], s, t0), cleDans(P.pistes[size_t(v)], s, t1)};
        Cle d[]{s, s};
        d[0].t = t0, d[1].t = t1;
        const auto ou = std::ptrdiff_t(devant ? 0 : p.cles.size());
        p.cles.insert(p.cles.begin() + ou, c, c + 2), p.dedans.insert(p.dedans.begin() + ou, d, d + 2), p.porte.insert(p.porte.begin() + ou, 2, char(1));
        return true;
    };
    compter();
    for (int sens = 0; sens < 2; sens++) {  // d'abord ceux qui partent trop tôt, puis ceux qui arrivent trop tard
        if (sens) compter();
        for (size_t i = 0; i < P.pistes.size(); i++) {
            Piste& p = P.pistes[i];
            if (p.genre != prise::Ped || p.joueur || p.copie || p.ecartee || p.peds.empty() || p.cles.size() < 2) continue;
            const EtatPed e = sens ? p.peds.front().second : p.peds.back().second;
            if (e.place < -1 || (sens && p.peds.front().first > p.debut + 0.6f)) continue;
            const auto it = P.parId.find(e.voiture);
            if (it == P.parId.end()) continue;
            const Piste& v = P.pistes[size_t(it->second)];
            if (v.genre != prise::Voiture || v.ecartee || v.cles.size() < 2) continue;
            const float bord = sens ? p.debut : finDe(p);
            float jusqua = sens ? v.debut : std::min(finDe(v), brulee(v));
            for (const Assis& x : dans[it->second])
                if (x.ped != int(i) && x.place == e.place) {
                    if (!sens && x.a > bord) jusqua = std::min(jusqua, x.de);
                    if (sens && x.de < bord) jusqua = std::max(jusqua, x.a);
                }
            if (sens ? jusqua > bord - 0.1f : jusqua < bord + 0.1f) continue;
            const float t = sens ? std::max(bord, p.cles.front().t) : std::min(bord, p.cles.back().t);
            if (t < v.debut || t > finDe(v)) continue;
            const Cle s = siege(p, v, t);
            if (s.p[0] * s.p[0] + s.p[1] * s.p[1] + s.p[2] * s.p[2] > 8 * 8) continue;  // il n'y était plus vraiment
            if (!tenir(p, it->second, s, sens ? jusqua : t + 0.001f, sens ? t - 0.001f : jusqua, sens)) continue;
            if (sens) p.debut = p.peds.front().first = jusqua;
            else p.fin = jusqua >= P.duree - 0.01f ? 1e9f : jusqua;
            P.restes++;
        }
    }
    compter();
    std::vector<std::pair<int, int>> modeles;  // un conducteur connu, et son véhicule
    for (const auto& [v, l] : dans) for (const Assis& x : l) if (const Piste& p = P.pistes[size_t(x.ped)]; x.place == -1 && !p.joueur && !p.copie && !p.tenues.empty()) modeles.push_back({x.ped, v});
    std::sort(modeles.begin(), modeles.end());
    const size_t n = P.pistes.size();
    for (size_t i = 0; i < n && !modeles.empty(); i++) {
        if (const Piste& v = P.pistes[i]; v.genre != prise::Voiture || v.ecartee || v.duJoueur || v.joueur || v.cles.size() < 4) continue;
        const auto& l = dans[int(i)];
        if (std::any_of(l.begin(), l.end(), [](const Assis& x) { return x.place == -1; })) continue;
        const float de = P.pistes[i].debut, a = std::min(finDe(P.pistes[i]), brulee(P.pistes[i]));
        if (a - de < 1 || roule(P.pistes[i]) < 1) continue;
        // De préférence quelqu'un qui conduit le même modèle ; toujours le même d'une lecture à l'autre.
        std::vector<int> pareils;
        for (const auto& [q, v] : modeles) if (P.pistes[size_t(v)].modele == P.pistes[i].modele) pareils.push_back(q);
        const size_t hasard = size_t(P.pistes[i].id * 2654435761u >> 7);
        const Piste& m = P.pistes[size_t(pareils.empty() ? modeles[hasard % modeles.size()].first : pareils[hasard % pareils.size()])];
        Piste q;
        q.genre = prise::Ped, q.invente = true, q.id = 0x3F0000 + uint32_t(P.pistes.size() - n), q.modele = m.modele, q.tenue = m.tenue, q.sansLot = m.sansLot, q.corps = m.corps;
        if (!m.tenues.empty()) q.tenues.push_back(m.tenues.front()), q.tenues[0].first = de;
        q.debut = q.vue = de, q.fin = a >= P.duree - 0.01f ? 1e9f : a;
        EtatPed e = m.peds.front().second;
        e.mort = e.sol = 0, e.place = -1, e.voiture = P.pistes[i].id;
        q.peds.push_back({de, e});
        tenir(q, int(i), Cle{0, {-0.4f, 0.2f, 0.4f}, {}}, de, a, false);
        P.parId[q.id] = int(P.pistes.size());
        P.pistes.push_back(std::move(q)), P.inventes++;
    }
    compter();
    for (auto& [v, l] : dans) {
        for (const Assis& x : l) if (x.place == -1) P.pistes[size_t(v)].conduite.push_back({x.de, x.a, x.ped});
        std::sort(P.pistes[size_t(v)].conduite.begin(), P.pistes[size_t(v)].conduite.end(), [](const auto& a, const auto& b) { return a.de < b.de; });
    }
}
inline void porter(Prise& P) {
    constexpr size_t TEMOINS = 24;
    auto dansQui = [&](const Piste& v, const Cle& c, size_t retard, Vec& p, Vec& u) {
        const size_t k = size_t(std::lower_bound(P.images.begin(), P.images.end(), c.t) - P.images.begin());
        if (k < retard || k >= P.images.size()) return false;
        const float x = P.images[k - retard];
        if (x < v.debut - 0.001f || x >= v.fin) return false;
        Vec o, r;
        placeEn(v, x, o, r);
        return dedans(o, r, vec(c.p), vec(c.r), p, u), true;
    };
    for (Piste& p : P.pistes) {
        if (p.genre != prise::Objet || p.ecartee || p.morceau || p.cles.size() < 8) continue;  // même un objet de la carte : une bâche en est parfois un
        const Vec debut = vec(p.cles.front().p);
        if (std::none_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return d2(vec(c.p), debut) > 2 * 2; })) continue;
        const Cle& milieu = p.cles[p.cles.size() / 2];
        const size_t n = std::min(TEMOINS, p.cles.size());
        int qui = -1, mieux = 0;
        size_t retard = 0;
        float moindre = 0;
        Vec place{};
        for (size_t i = 0; i < P.pistes.size(); i++) {
            const Piste& v = P.pistes[i];
            if (v.genre != prise::Voiture || v.cles.size() < 8 || milieu.t < v.debut || milieu.t >= v.fin) continue;
            Vec o, r;
            placeEn(v, milieu.t, o, r);
            if (d2(o, vec(milieu.p)) > 15 * 15) continue;
            for (size_t e = 0; e < 2; e++) {
                std::vector<float> x[3];
                for (size_t k = 0; k < n; k++)
                    if (Vec q, u; dansQui(v, p.cles[k * (p.cles.size() - 1) / (n - 1)], e, q, u)) x[0].push_back(q.x), x[1].push_back(q.y), x[2].push_back(q.z);
                if (x[0].size() < 5) continue;
                float m[3], total = 0;
                for (int j = 0; j < 3; j++) {
                    std::vector<float> y = x[j];
                    std::nth_element(y.begin(), y.begin() + long(y.size() / 2), y.end());
                    m[j] = y[y.size() / 2];
                }
                int bons = 0;
                for (size_t k = 0; k < x[0].size(); k++) {
                    const float f = std::sqrt(d2({x[0][k], x[1][k], x[2][k], 0}, {m[0], m[1], m[2], 0}));
                    if (f < 0.12f) bons++, total += f;
                }
                if (bons > mieux || (bons == mieux && bons && total < moindre)) qui = int(i), mieux = bons, moindre = total, retard = e, place = {m[0], m[1], m[2], 0};
            }
        }
        if (qui < 0 || mieux < 5 || size_t(mieux) * 10 < n * 6) continue;
        p.porteur = qui, p.dedans = p.cles, p.porte.assign(p.cles.size(), 0);
        for (size_t k = 0; k < p.cles.size(); k++)
            if (Vec q, u; dansQui(P.pistes[size_t(qui)], p.cles[k], retard, q, u) && d2(q, place) < 0.25f * 0.25f)
                p.porte[k] = 1, p.dedans[k] = {p.cles[k].t, {q.x, q.y, q.z}, {u.x, u.y, u.z}};
        // Ses toutes premières et dernières images sont parfois lues de travers (son camion vient d'arriver) : il était déjà dedans.
        const size_t nb = p.cles.size(), oui = size_t(std::count(p.porte.begin(), p.porte.end(), char(1)));
        if (oui * 10 < nb * 8) continue;
        auto boucher = [&](size_t k, size_t modele) {
            p.dedans[k] = p.dedans[modele], p.dedans[k].t = p.cles[k].t, p.porte[k] = 1;
        };
        const size_t un = size_t(std::find(p.porte.begin(), p.porte.end(), char(1)) - p.porte.begin());
        size_t der = nb - 1;
        while (!p.porte[der]) der--;
        if (un <= 4) for (size_t k = 0; k < un; k++) boucher(k, un);
        if (nb - 1 - der <= 4) for (size_t k = der + 1; k < nb; k++) if (d2(vec(p.cles[k].p), vec(p.cles[der].p)) < 6 * 6) boucher(k, der);
    }
}

/// Ce qu'était vraiment le joueur avant la relecture. Il joue son propre rôle : à la fermeture, tout lui est rendu.
struct Vrai {
    Entite e;
    std::vector<allure::Piece> pieces;
    allure::Crasse crasse{};
    bool aCrasse = false;
    allure::Taches taches;
    std::vector<VhCorps> corps;
    uint32_t tenue = 0;         // la copie que le jeu en garde, au cas où
    uint32_t sienne = 0;        // celle de nos copies qu'il portait déjà en arrivant ; 0 : ce n'était pas l'une des nôtres
    /// Un moment après la fermeture : ce qu'il doit porter, et la copie pour le lui remettre s'il l'a perdu.
    struct Suite { Entite e; std::vector<allure::Piece> pieces; uint32_t tenue = 0; ULONGLONG fin = 0, vu = 0; int fois = 0; } suite;
    void finirSuite() { allure::lacher(suite.tenue), suite = {}; }
    void surveiller() {
        const ULONGLONG m = GetTickCount64();
        if (!suite.e || m < suite.vu) return;
        suite.vu = m + 500;
        if (m > suite.fin || suite.pieces.empty()) return finirSuite();
        const std::vector<allure::Piece> a = allure::pieces(suite.e);
        // Il lui en manque la moitié sans rien de nouveau à la place : il ne s'est pas changé, il s'est vidé.
        const int n = allure::Habilleur::absentes(suite.pieces, a);
        if (n * 2 < int(suite.pieces.size()) || allure::Habilleur::absentes(a, suite.pieces) || !allure::corps(suite.e)) return;
        if (suite.fois++ >= 3 || !allure::mettreTenue(suite.e, suite.tenue)) return finirSuite();
        if (journal) journal(L"le joueur avait perdu " + std::to_wstring(n) + L" pièces de sa tenue après le clip, remise");
        suite.vu = m + 1500;
    }
    std::vector<allure::Cle> cles;  // sa liste d'avant : la remettre efface tout ce que la relecture lui a mis
    allure::Habilleur h;
    std::vector<uint32_t> lots;
    bool dusHabits = false, duePeau = false;  // ce que la relecture lui a changé
    void retenir(const Entite& qui) {
        if (e) return;          // d'un clip à l'autre, il n'a pas encore repris ses affaires : celles d'avant sont les vraies
        std::vector<Entite> gens(1024);
        gens.resize(size_t(std::clamp(listes::toutes(0, gens.data(), int(gens.size())), 0, 1024)));
        if (lots.empty() || gens.size() > 20) lots = allure::lotsConnus(gens);
        e = qui, pieces = allure::pieces(e), aCrasse = allure::lireCrasse(e, crasse), taches = allure::taches(e);
        finirSuite();
        allure::g_reservee = sienne = allure::portee(e);
        tenue = vh::outfitSave ? vh::outfitSave(e) : 0;
        cles.resize(64);
        cles.resize(size_t(std::clamp(allure::pret() ? allure::liste(e, cles.data(), 64) : 0, 0, 64)));
        VhCorps c[128];
        const int n = vh::pedBody ? vh::pedBody(e, c, 128) : 0;
        corps.assign(c, c + std::clamp(n, 0, 128));
    }
    void rendre() {
        if (!e) return;
        if (!dusHabits) return laver();
        if (vh::pedBodySet) for (const VhCorps& c : corps) vh::pedBodySet(e, c.numero, c.valeur);
        h.rendre(e, pieces, cles, tenue, sienne);
        if (!h.occupe()) laver();
    }
    /// Ses taches en dernier : changer un vêtement emporte celles qu'il portait.
    void laver() {
        if (duePeau || dusHabits) {
            if (aCrasse) allure::salir(e, crasse);
            allure::tacher(e, taches);
        }
        oublier();
    }
    void oublier() {
        finirSuite();
        if (dusHabits && tenue) suite = {e, pieces, tenue, GetTickCount64() + 10000, GetTickCount64() + 500};  // la copie sera rendue après
        else allure::lacher(tenue);
        allure::g_reservee = sienne = 0;
        for (uint32_t t : allure::g_copies) allure::lacher(t);
        allure::g_copies.clear(), allure::rendrePortees(true);
        e = {}, tenue = 0, pieces.clear(), taches.clear(), corps.clear(), h.phase = 0, dusHabits = duePeau = false;
    }
    /// Hors relecture, à chaque passage. Vrai : il n'a pas encore tout repris.
    bool tic() {
        if (!e) return surveiller(), false;
        if (h.occupe() && h.tic()) return true;
        if (h.manque > 0 || h.trop > 0) {
            if (journal) journal(L"tenue du joueur : " + std::to_wstring(h.manque) + L" manquantes (" + h.dire() + L") et " + std::to_wstring(h.trop) + L" en trop, reprise à la copie du jeu");
            allure::mettreTenue(e, tenue);
        } else if (journal) journal(L"tenue du joueur rendue en " + std::to_wstring(GetTickCount64() - h.commence) + L" ms");
        return laver(), false;
    }
};
inline Vrai g_moi;

/// Un personnage garde à part le cap qu'il veut prendre, et SET_ENTITY_ROTATION n'y touche pas : remis à sa place, il se retournait ensuite, souvent vers le nord.
inline void remettreCap(const Entite& e, const Vec& r) {
    vh::appel(jeu::SET_ENTITY_ROTATION, e, r, 2, true), vh::appel(jeu::SET_PED_DESIRED_HEADING, e, r.z);
}

struct Lecteur {
    std::unique_ptr<Prise> P;
    float t = 0, tv = 0;        // où en est la lecture ; l'instant montré (la dernière image reste à l'écran)
    bool joue = false, pret = false;
    LARGE_INTEGER avant{}, freq{};
    std::vector<Acteur> acteurs;
    std::unordered_map<uint64_t, int> parEntite;
    std::vector<Entite> caches;                       // cachés parce qu'absents de la prise
    int decaches = 0;                                 // ceux qui étaient en fait des acteurs
    std::vector<Entite> geles;                        // parmi eux, ceux que ViceCut a figés
    std::vector<uint64_t> aCharger;                   // les modèles de la prise, demandés au jeu et gardés jusqu'à la fin
    size_t charges = 0;
    ULONGLONG avancee = 0;                            // quand le dernier modèle est arrivé
    size_t ronde = 0;
    int enHabillage = 0;                             // ceux qui jouent déjà et que l'on rhabille
    ULONGLONG habilleA = 0;                          // le dernier l'a été
    int attendusVus = 0;                              // de ceux-là, ceux qui sont dans l'image ou tout près
    int attendus = 0, attendusPres = 0;               // qui doit encore apparaître avant de pouvoir jouer ; et tout près
    ULONGLONG pose = 0;                               // jusque-là, le temps coule pour que les vêtements se posent
    float tvTic = -1;
    bool charge = false, protege = false;
    ULONGLONG attente = 0;  // depuis quand on attend ceux qui manquent après un saut
    long ticsSaut = 0;
    bool avance() const { return joue && pret && !attente; }
    long liberes = 0;
    size_t redits = 0;                                // où en est la redite de ce qui se voit ou non
    std::unordered_set<uint64_t> vus;                 // déjà regardés
    std::unordered_map<uint32_t, uint64_t> modeles;   // clé courte -> clé entière (prises de la version 1)
    std::vector<Entite> tampon = std::vector<Entite>(4096);
    int cam = 0;
    ULONGLONG ouvert = 0, balaye = 0, dit = 0;
    int secondeMise = -1, meteoMise = -1;
    MondeCle avantMonde{};
    Vec regard{}, sens{};       // la caméra : place, rotation
    float champ = 50;           // et son champ de haut en bas, en degrés
    int crees[3]{}, manquent = 0, la = 0;
    bool loin = false;
    double cout = 0, pire = 0, coutTic = 0;  // ms par image, ms par passage du script
    long images = 0, tics = 0;
    int remises = 0, doublures = 0;
    decltype(images) richesA = 0;  // une piste fouillée par image, pas plus (completer)
    int vuesV = 0, defaites = 0;  // poses de véhicules regardées avant d'être remises, et combien le jeu avait changées
    float posesA = -1;          // l'instant des dernières poses préparées
    long posesTic = 0;
    std::vector<pneus::Boule> boules;                 // où effacer les traces de pneus déjà sur la route
    size_t tracees = 0;                               // combien de points de la prise y sont maintenant
    uint32_t cacheesVues = 0;
    float forceVue = 0;
    pneus::Suites suites;
    std::vector<bool> choisies;
    uint32_t tourTraces = 0;
    bool tracesPretes = true;                         // toutes celles de cet instant sont sur la route
    bool effetsPrets = true;                          // tous les effets ont vécu jusqu'à cet instant : la fumée est là
    vfx::Enfants petits;
    long effetsLa = 0;
    long effaceA = -1, fumeesLa = 0, tracesLa = 0, effacementsVus = 0;
    std::atomic<long> effacements{0};  // par tracer(), au fil de l'image
    double coutPneus = 0, pirePneus = 0;

    static uint64_t cle(const Entite& e) { return prise::Enregistreur::cle(e); }

    int acteurDe(Entite e, uint8_t genre, uint64_t modele) {
        if (auto it = parEntite.find(cle(e)); it != parEntite.end()) return it->second;
        Acteur a;
        a.e = e, a.genre = genre, a.modele = modele;
        a.p0 = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), a.r0 = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, e, 2);
        // Arrivé en retard, il a pu être pris pour un étranger et caché. Il ne doit pas rester des deux côtés : à chaque passage l'un le
        // cachait et l'autre le remontrait, et la voiture clignotait (une Schafter pendant huit minutes).
        const bool etaitCache = std::erase_if(caches, [&](const Entite& c) { return cle(c) == cle(e); }) > 0;
        decaches += etaitCache;
        std::erase_if(voituresCachees, [&](const Entite& c) { return cle(c) == cle(e); });
        a.visible0 = etaitCache || seVoit(e);
        if (genre == prise::Voiture) a.version = version::lire(e);
        a.p = a.p0, a.r = a.r0, a.montre = a.visible0, a.pose = true;
        if (decor::Vu v{}; genre == prise::Objet && decor::fiche(e, v)) a.decor = v.peut && !v.identifiant;
        int k = int(acteurs.size());
        if (!vides_.empty()) k = vides_.back(), vides_.pop_back(), acteurs[size_t(k)] = std::move(a); else acteurs.push_back(std::move(a));
        return parEntite[cle(e)] = k;
    }
    /// Les places de ceux qui sont partis resservent, une fois que plus rien ne les désigne. Jusqu'à la 1.36.1 elles restaient jusqu'à la fermeture du
    /// clip, et chaque absent les parcourait toutes : après une heure de montage, le script prenait 65 à 130 ms par image au lieu de 5.
    std::vector<int> vides_;
    void recycler() {
        std::vector<char> mortes(acteurs.size(), 0);
        for (int k : vides_) mortes[size_t(k)] = 2;
        bool neuves = false;
        for (size_t k = 0; k < acteurs.size(); k++) if (!acteurs[k].e && !acteurs[k].cree && !mortes[k]) mortes[k] = 1, neuves = true;
        if (!neuves) return;
        const auto oublier_ = [&](int& i, int rien) { if (i >= 0 && size_t(i) < mortes.size() && mortes[size_t(i)]) i = rien; };
        for (Piste& p : P->pistes) oublier_(p.acteur, -1), oublier_(p.doublure, -1), oublier_(p.epave, -1), oublier_(p.joue, -1), oublier_(p.armeDe, -1);
        for (Acteur& a : acteurs) oublier_(a.auto_, -2);  // à rasseoir dans le suivant
        for (size_t k = 0; k < acteurs.size(); k++) if (mortes[k] == 1) acteurs[k] = Acteur{}, acteurs[k].montre = false, vides_.push_back(int(k));
    }

    /// Tous ceux du genre dans `tampon`, y compris les véhicules proches que les scripts ne connaissaient pas encore.
    int tous(int g) {
        const int n = listes::toutes(g, tampon.data(), int(tampon.size()));
        return g == 1 ? n + listes::sansNumero(regard, 200, tampon.data() + n, int(tampon.size()) - n) : n;
    }

    static void ignorer(bool oui) {
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        vh::appel(jeu::SET_EVERYONE_IGNORE_PLAYER, moi, oui), vh::appel(jeu::SET_POLICE_IGNORE_PLAYER, moi, oui);
    }

    /// Les véhicules du joueur (celui où il est assis, les derniers qu'il a pris) attendent la fin à leur place, figés et gardés. Seulement cachés, ils perdaient
    /// leur sol dès que la caméra s'en allait : ils tombaient, ou le jeu les laissait endormis en l'air.
    std::vector<Entite> empruntes;
    std::vector<Entite> suivies;  // celles qu'un script du jeu retenait à l'ouverture
    void garer(const Entite& moi) {
        suivies.clear();
        std::vector<Entite> siennes = g_nettoyage.conduites;  // celles d'avant aussi : loin de la caméra, le jeu les retirait
        siennes.push_back(vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false)), siennes.push_back(vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE));
        for (Entite v : siennes) {
            if (v && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, v) && !g_passees.count(cle(v)) && vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, v)) suivies.push_back(v);
            if (!v || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, v) || parEntite.count(cle(v))) continue;  // il joue déjà un rôle : remis à sa place comme les autres
            Acteur& a = acteurs[size_t(acteurDe(v, 1, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, v)))];
            prendreEnMain(a);
            a.gele = a.bouge = true;
            vh::appel(jeu::FREEZE_ENTITY_POSITION, v, true);
            if (!vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, v) && prendre(v, L"emprunt", true)) empruntes.push_back(v);
        }
    }

    /// Un script du jeu retient la voiture que le joueur conduit. Le joueur assis dans une copie, il lâche la vraie pour elle ; sans doute la refait-il ensuite,
    /// la copie supprimée. Avant que la copie parte, le joueur repasse donc par la sienne, le temps que ce script la retienne de nouveau. Rend celui qu'il faudra
    /// en faire descendre.
    Entite rattacher() {
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        if (suivies.empty() || std::none_of(acteurs.begin(), acteurs.end(), [&](const Acteur& a) { return a.e == moi && a.bouge; })) return {};  // rien ne le remettrait à sa place
        const auto l = std::exchange(suivies, {});
        for (auto i = l.rbegin(); i != l.rend(); ++i) {  // la dernière d'abord
            const Entite v = *i;
            const auto convient = [&] { return vh::appel<bool>(jeu::DOES_ENTITY_EXIST, v) && !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, v) && !vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, v, -1) && !squelette::sansCorps(v); };
            const auto passer = [&](float temps) {
                laisserTireurs();
                for (uint64_t f : {jeu::SET_PED_DENSITY, jeu::SET_SCENARIO_PED_DENSITY, jeu::SET_AMBIENT_PED_DENSITY, jeu::SET_PARKED_VEHICLE_DENSITY, jeu::SET_RANDOM_VEHICLE_DENSITY, jeu::SET_VEHICLE_DENSITY}) vh::appel(f, 0.0f);
                vh::appel(jeu::SET_TIME_SCALE, temps), vh::scriptWait(0);
            };
            if (!convient()) continue;
            cadence::mener(-1);
            const bool figee_ = trace::g_abonne > 0 && GetTickCount64() - trace::g_vuA < 500 && figee::garder([&] {
                for (const auto& x : allumees) lampe::poser(x);  // le jeu les oublie à chaque image : celle que l'on garde doit les avoir
                passer(0.001f);
            });
            if (!convient()) continue;  // le temps que l'image soit prise
            vh::appel(jeu::FREEZE_ENTITY_POSITION, v, true), vh::appel(jeu::SET_PED_INTO_VEHICLE, moi, v, -1);  // lâchée, le jeu l'a dégelée
            if (const auto x = parEntite.find(cle(v)); x != parEntite.end()) acteurs[size_t(x->second)].gele = true;  // pour que la fermeture la dégèle
            squelette::oublier(), tole::oublier();
            const ULONGLONG t = GetTickCount64();
            bool tenue = false, vu = false;
            while (!(tenue = vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, v)) && GetTickCount64() - t < (g_arret && *g_arret ? 300u : 1500u) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, v)) {
                passer(1);  // le temps arrêté, ce script peut dormir
                vu |= vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi);
            }
            if (journal) journal(std::wstring(L"voiture du joueur lâchée par le jeu pendant le clip : ") + (tenue ? L"retenue de nouveau en " : L"pas reprise en ") + std::to_wstring(GetTickCount64() - t) + L" ms, joueur " + (vu ? L"visible" : L"caché") + L", sa voiture " + (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, v) ? L"visible" : L"cachée") + (figee_ ? L", dernière image gardée à l'écran" : L", écran pas gardé"));
            return moi;
        }
        return {};
    }

    void commencer() {
        foyer::relacher();  // un clip après l’autre : figé par nous, il passerait pour figé par le jeu
        if (!P->cams.empty()) regard = vec(P->cams.front().p);
        session++, g_refuses.clear(), g_refaites.clear(), g_eues.clear(), g_ratees.clear(), g_enHaut = false;
        retirerRetardataires(), g_places.ouvrir(), noterDejaLa();
        aFaire.clear(), livrees.clear(), rattrapages.clear();
        for (const Piste& p : P->pistes) if (p.genre < 2 && !p.ecartee && P->version > 1) g_modelesDemandes.insert(p.modele);
        for (Mesure* m : {&g_naissance[0], &g_naissance[1], &g_annonce}) *m = {};
        population::chercher(), population::recompter();
        QueryPerformanceFrequency(&freq), QueryPerformanceCounter(&avant);
        ouvert = GetTickCount64();
        // Le monde tel qu'il est, pour le remettre.
        uint64_t a = 0, b = 0, c = 0;
        vh::appel(jeu::GET_CURR_WEATHER_STATE, &a, &b, &c);
        avantMonde.avant = uint32_t(a), avantMonde.apres = uint32_t(b);
        memcpy(&avantMonde.melange, &c, 4);
        avantMonde.h = vh::appel<int>(jeu::GET_CLOCK_HOURS), avantMonde.mn = vh::appel<int>(jeu::GET_CLOCK_MINUTES), avantMonde.s = vh::appel<int>(jeu::GET_CLOCK_SECONDS);
        // Qui est encore là.
        std::unordered_map<uint64_t, uint64_t> la_;  // entité -> modèle
        for (int g = 0; g < 3; g++) {
            const int n = tous(g);
            for (int i = 0; i < n; i++) {
                const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, tampon[i]);
                la_[cle(tampon[i])] = m;
                if (m) modeles.emplace(uint32_t(m), m);
            }
        }
        g_revenants.revoir(), g_revenants.finir(), g_fantomes.noter();  // un clip s'ouvre aussitôt après l'autre : ceux-là doivent être vus comme les autres
        dejaLa.clear();
        for (auto& [k, x] : la_) dejaLa.insert(k);
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        const uint64_t mienne = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, moi);
        auto meme = [&](uint64_t recherche, uint64_t m) { return P->version == 1 ? uint32_t(recherche) == uint32_t(m) : recherche == m; };
        int retrouves = 0;
        bool role = P->tournage;  // resté libre, il ne joue rien ; sinon un seul rôle : les autres joueurs sont des copies
        std::unordered_map<uint64_t, int> prises_;  // un vrai du jeu ne joue que dans une couche : la même voiture sert parfois à deux pistes
        // Avant de dire quels originaux jouent : sans les bosses, un original abîmé garde le rôle. (Fait après, le premier clip d'une partie n'en avait pas.)
        tole::pret();
        if (P->version >= 5) tole::accrocher(module_);
        int changes = 0;
        for (Piste& p : P->pistes) {
            if (p.joueur && !role && meme(p.modele, mienne)) { p.acteur = acteurDe(moi, 0, mienne), role = true; continue; }
            if (p.joueur) p.joueur = false, p.copie = true, muer(p);
            if (P->tournage && P->memeJeu && p.e) duClip.insert(cle(p.e));
            if (p.deLaCarte) continue;  // relu juste après la prise, son numéro mène encore au vrai palmier : pris pour acteur d'une piste écartée, il était caché
            if (!P->memeJeu || !p.e || cle(p.e) == cle(moi) || (P->tournage && p.genre != prise::Objet)) continue;
            if (p.genre == prise::Objet && !p.poses.empty() && !p.orpheline && p.eclatDe < 0) continue;  // l'original est resté cassé : il en faut un neuf, dont on plie les os
            if (auto it = la_.find(cle(p.e)); it != la_.end() && meme(p.modele, it->second) && !(aChange(p) && ++changes) && prises_.try_emplace(it->first, p.couche).first->second == p.couche)
                p.acteur = acteurDe(p.e, p.genre, it->second), retrouves++;
        }
        const int auxCopies = laisserChargements();
        retrouves -= auxCopies;
        trierDebris(*P);
        // Toujours suivi : au pire, caché. Et toujours remontré à la fin : le jeu le dit encore invisible juste après une relecture.
        if (!P->tournage) acteurs[size_t(acteurDe(moi, 0, mienne))].visible0 = true;
        for (size_t i = 0; i < P->pistes.size(); i++)
            if (Piste& p = P->pistes[i]; p.genre == prise::Objet && p.arme && !p.ecartee && p.porteurArme >= 0) armes.push_back(int(i)), p.attendArme = true;
        manier(*P);
        if (const int n = chargeurs(*P); n && journal) journal(std::to_wstring(n) + L" chargeurs, chacun tiré d'une arme entière");
        // Un bout de carrosserie est un objet qui porte le modèle de la voiture : recréé, c'était une voiture entière. L'original encore dans le jeu n'est
        // gardé que s'il traînait déjà là avant la prise (ou depuis une réparation) : les autres, sans leur voiture, faisaient apparaître deux
        // voitures au-dessus d'une explosion.
        for (Piste& p : P->pistes)
            if (p.genre == prise::Objet && P->version > 1 && vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, p.modele) && (p.acteur < 0 || (p.morceau && !p.orpheline) || (P->version >= 7 && !p.orpheline && p.debut > 0.3f))) p.ecartee = true, p.acteur = -1;
        if (!P->tournage) garer(moi), g_nettoyage.vider(moi, [&](const Entite& e) { return parEntite.count(cle(e)) != 0; });
        // Qui est assis où, pour rasseoir tout le monde à la fin.
        const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi, false);
        const int nv = listes::toutes(1, tampon.data(), int(tampon.size()));
        for (int i = 0; i < nv; i++) {
            const bool acteur = parEntite.count(cle(tampon[i])) != 0;
            if (!acteur && d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, tampon[i], false), ici) > 100) continue;
            int n = vh::appel<int>(jeu::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS, tampon[i]);
            for (int s = -1; s < n && s < 15; s++) {
                Entite q = vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, tampon[i], s);
                auto it = q ? parEntite.find(cle(q)) : parEntite.end();
                if (it == parEntite.end()) continue;
                Acteur& x = acteurs[size_t(it->second)];
                x.voiture0 = tampon[i], x.place0 = s, x.place = s, x.modeleV0 = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, tampon[i]);
                x.auto_ = acteur ? parEntite[cle(tampon[i])] : -2;
            }
        }
        doubler();
        demanderModeles();
        // Le temps va couler : rien ne doit arriver au joueur pendant qu'il est au cinéma.
        if (vh::appel<bool>(jeu::GET_ENTITY_CAN_BE_DAMAGED, moi)) vh::appel(jeu::SET_ENTITY_INVINCIBLE, moi, true), protege = true;
        // Le vrai monde continue derrière le décor : personne n'y réagit à ce que rejoue le clip, et seul le clip tire.
        if (!P->tournage) g_moi.retenir(moi);
        ignorer(true);
        tirs::g_retenus = 0, tirs::g_barrage = ::vitres::g_barrage = !P->tournage;
        const Camera& c0 = P->cams.empty() ? Camera{} : P->cams.front();
        regard = vec(c0.p);
        // Loin du joueur, la ville doit d'abord se charger ; pas si la prise d'avant se passait déjà là.
        loin = !P->cams.empty() && d2(regard, ici) > 300 * 300 && (GetTickCount64() - g_derniereFin > 3000 || d2(regard, g_dernierRegard) > 150 * 150);
        if (loin && !P->tournage) g_jumelle.partir(moi);
        else g_jumelle.fin = 0;
        g_recreee.partir();
        g_recreee.sienne(vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false)), g_recreee.sienne(vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE));
        for (const Piste& p : P->pistes) if (p.duJoueur && p.genre == prise::Voiture) g_recreee.sienne(p.e);
        if (P->tournage) {
            t = tv = tvTic = std::clamp(P->de, 0.f, P->duree), g_donnee = {}, g_donneeRefusee = false;
            sansEtoiles();  // pas d'étoiles pour une cascade : la police viendrait, cachée, lui tirer dessus
        }
        else if (!P->cams.empty()) {
            cam = vh::appel<int>(jeu::CREATE_CAMERA_WITH_PARAMS, DEFAULT_SCRIPTED_CAMERA, vec(c0.p), vec(c0.r), c0.champ, true, 2);
            if (cam) vh::appel(jeu::RENDER_SCRIPT_CAMS, true, false, 0, true, false, 0);
        }
        const bool aPoses = std::any_of(P->pistes.begin(), P->pistes.end(), [](const Piste& p) { return !p.poses.empty(); });
        if (!P->tournage) affichage::g_rang = [] { return trace::rangVivant(); }, chute::accrocher(), affichage::accrocher(module_), affichage::repartir(), affichage::g_oui = true;
        const bool gestes = aPoses && squelette::accrocher(module_) && (visage::accrocher(), true);
        if (!P->fumees.empty() || !P->traces.empty()) pneus::pret();
        if (!P->traces.empty() || !P->tirs.empty() || !P->impacts.empty()) direct::oterTraces.trouver();
        const bool garde = attache::accrocher(module_), versions = version::accrocher(module_);
        g_incomplets = g_piecesRefusees = 0;
        if (journal)
            journal(L"relecture de " + std::wstring(P->nom.begin(), P->nom.end()) + L" : " + std::to_wstring(P->pistes.size()) + L" entités, " +
                    std::to_wstring(retrouves) + L" encore dans le jeu (" + std::to_wstring(changes) + L" ont trop changé : des copies les remplacent ; " + std::to_wstring(auxCopies) + L" restés dans un véhicule remplacé), caméra " + std::to_wstring(cam) + (loin ? L", loin d'ici" : L"") +
                    (P->version >= 5 ? tole::g_crochet > 0 ? L", bosses prêtes" : L", bosses impossibles à montrer" : L"") + (gestes ? L", gestes prêts" : aPoses ? L", gestes impossibles à remettre" : L", prise sans gestes") +
                    (garde ? L"" : L", pièces sans os non surveillées") + (versions ? L"" : L", versions des véhicules non choisies") + L", " + std::to_wstring(P->racines.size()) + L" objets de la carte touchés, " +
                    std::to_wstring(P->fumees.size()) + L" fumées et " + std::to_wstring(P->traces.size()) + L" points de traces des pneus, " + std::to_wstring(P->tirs.size()) + L" coups de feu, " + std::to_wstring(P->impacts.size()) + L" impacts" + (pneus::g_etat == 0 ? L" (fonctions du jeu introuvables)" : L""));
    }

    /// Un vrai véhicule qui ne joue pas son rôle (percuté dans le clip, une copie neuve le remplace) est caché avec tout ce qui est encore accroché à lui.
    /// Le cône et le bidon de sa benne gardaient pourtant le leur, joué par ces vrais-là : clip rouvert juste après la prise, la benne était vide.
    /// Rend le nombre de pistes ainsi laissées à des copies.
    std::vector<std::pair<Entite, bool>> chargementsLaisses;  // ces vrais-là, et s'ils se voyaient avant le clip
    int laisserChargements() {
        int n = 0;
        for (const Piste& p : P->pistes) {
            if (p.genre != prise::Objet || p.acteur < 0 || p.arme || !vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, p.e)) continue;
            const Entite v = vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, p.e);
            if (!v || parEntite.count(cle(v)) || !vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, v))) continue;
            const int k = p.acteur;
            for (Piste& q : P->pistes) if (q.acteur == k) q.acteur = -1, n++;
            chargementsLaisses.push_back({p.e, acteurs[size_t(k)].visible0});
            parEntite.erase(cle(p.e)), acteurs[size_t(k)] = {};
        }
        return n;
    }
    /// Encore dans son véhicule : montré ou caché avec lui, jamais pris pour un objet de la carte.
    bool chargementLaisse(const Entite& e) const {
        return std::any_of(chargementsLaisses.begin(), chargementsLaisses.end(), [&](const auto& x) { return x.first == e; }) && vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e);
    }
    /// Après leur véhicule : le montrer les dit visibles, sans toujours les redessiner.
    void rendreChargements(std::unordered_set<uint64_t>& remontres) {
        for (const auto& [e, seVoyait] : chargementsLaisses) if (seVoyait && !defait(e)) remontrer(e), remontres.insert(cle(e));
        chargementsLaisses.clear();
    }
    /// L'original encore dans le jeu n'est-il plus celui du clip ? Une voiture cabossée ou brûlée depuis, un personnage blessé, mort ou carbonisé : rien de
    /// tout ça ne se rend, une copie neuve joue le rôle et l'original se cache avec les autres. Rouvrir un clip juste après l'avoir tourné donnait
    /// des pneus déjà crevés et des corps déjà brûlés.
    bool aChange(Piste& p) {
        if (P->version < 7 || P->tournage || p.cles.empty()) return false;
        if (p.genre == prise::Voiture) {
            if (repeinte(p)) return true;
            if (p.voitures.empty() || !neuves()) return false;
            p.vivant = prise::etatDuVehicule(p.e);
            return tropAbime(p) || brule(p.e);
        }
        if (p.genre != prise::Ped || p.peds.empty()) return false;
        const EtatPed& q = p.peds.front().second;
        const bool mort = vh::appel<bool>(jeu::IS_PED_DEAD_OR_DYING, p.e, true);
        // Pris de peur, au combat ou à terre : le jeu lui garde son geste sous celui de la prise. Un conducteur affalé, mort, tenait son volant.
        const bool agite = !mort && (vh::appel<bool>(jeu::IS_PED_FLEEING, p.e) || vh::appel<bool>(jeu::IS_PED_IN_COMBAT, p.e, Entite{}) || vh::appel<bool>(jeu::IS_PED_DUCKING, p.e) || vh::appel<bool>(jeu::IS_PED_RAGDOLL, p.e));
        return agite || mort != bool(q.mort) || vh::appel<int>(jeu::GET_ENTITY_HEALTH, p.e) < q.vie || (brule(p.e) && !q.mort);
    }
    /// Son aspect change dans le clip, ou une autre pièce tient depuis la place d'une des siennes : ça ne se rend pas à un vrai.
    static bool repeinte(const Piste& p) {
        const aspect::Pieces* de = &p.pieces;
        const char* plaque = p.plaque;
        for (const aspect::Etape& e : p.aspects) {
            if (memcmp(plaque, e.plaque, 8) || aspect::remplace(*de, e.pieces, true)) return true;
            de = &e.pieces, plaque = e.plaque;
        }
        if (p.piecesPretees) return false;
        uint32_t t[256];
        return aspect::remplace(p.pieces, {t, t + std::clamp(vh::getVehicleParts ? vh::getVehicleParts(p.e, t, 256) : 0, 0, 256)}, false);
    }
    /// Le feu l'a-t-il noirci ? Le bit que lit la fonction du jeu.
    static bool brule(const Entite& e) { return vh::appel<bool>(jeu::IS_ENTITY_CONSUMED_BY_FIRE, e); }
    /// Ce que B a perdu et que A avait encore : vitres, portes, pneus. Rien de tout ça ne se rend à une voiture.
    static bool manque(const EtatVoiture& a, const EtatVoiture& b) { return (b.pneus & ~a.pneus) || (b.jantes & ~a.jantes) || (b.vitres & ~a.vitres) || (b.hautes & ~a.hautes) || (b.portes & ~a.portes); }
    bool bosses() const { return P->version >= 5 && tole::g_crochet > 0; }
    /// Faut-il la doublure plutôt que le vrai, dans l'état V ? Avec les bosses, seulement s'il lui manque quelque chose. Sans
    /// elles (vieille prise), aussi tant que la prise le montre en bon état ; dès qu'il s'y abîme, le vrai porte des dégâts.
    bool autrePlutot(const Piste& p, const EtatVoiture& v) const {
        if (neuves() || p.neuve) return p.veutDoublure;  // la doublure sait montrer les bosses : elle joue du début à la fin
        if (manque(v, p.vivant) && (bosses() || !abime(p, v))) return true;
        return !bosses() && v.carrosserie > p.vivant.carrosserie + 0.02f && !abime(p, v);
    }
    bool neuves() const { return bosses() && tole::g_activer; }
    /// Le vrai porte-t-il plus de dégâts que la prise à un moment donné, ou pas assez pour les montrer ?
    bool tropAbime(const Piste& p) const {
        // La vraie voiture ne rejoue bien ni ses portières ni ses chocs (ce qui lui est arrivé depuis, son conducteur, ses portes
        // que le jeu referme) : dès que la prise y touche, une neuve la remplace.
        if (!p.toles.empty() || optiquesAutres(p)) return true;
        if (!p.rayures.empty() && p.rayures.back().t > p.debut + 0.2f) return true;
        // Lavée, rayée ou réparée depuis la prise.
        if (::rayures::Usure u; !p.usures.empty() && ::rayures::lireUsure(p.e, u) && std::any_of(p.usures.begin(), p.usures.end(), [&](auto& v) { return v.second.loin(u, 0.1f); })) return true;
        if (!p.saletes.empty() && ::rayures::g_etat == 1) {
            if (::rayures::Salete s; ::rayures::lireSalete(p.e, s) && std::any_of(p.saletes.begin(), p.saletes.end(), [&](auto& v) { return v.second.loin(s, 0.05f); })) return true;
            std::vector<::rayures::Evenement> l;
            ::rayures::deja(::rayures::numero(p.e), l);
            if (l.size() != p.rayures.size()) return true;
        }
        if (p.vitrages.size() > 1 || (!p.chocs.empty() && p.chocs.back().first > p.debut + 0.2f)) return true;
        if (::vitres::Etat la; !p.vitrages.empty() && ::vitres::etat(p.e, la) && !(la == p.vitrages.back().second)) return true;
        if (std::any_of(p.portes.begin(), p.portes.end(), [&](const Ouvertures& o) { return memcmp(o.p, p.portes.front().p, 8) != 0; })) return true;
        return std::any_of(p.voitures.begin(), p.voitures.end(), [&](auto& v) { return v.second.carrosserie > p.vivant.carrosserie + 0.004f || manque(v.second, p.vivant); });
    }
    /// Ses verres de phares et de feux ne sont-ils plus, ou pas toujours, ceux de la prise ?
    static bool optiquesAutres(const Piste& p) {
        std::vector<uint32_t> v;
        if (!p.avecEffets || !feux::cassees(p.e, v)) return false;  // avecEffets : une prise d'avant la 1.33 n'en dit rien
        if (!v.empty() && optiquesA(p, p.debut) < 0) return true;
        return std::any_of(p.optiques.begin(), p.optiques.end(), [&](auto& o) { return o.second != v; });
    }
    /// L'état de ses optiques à l'instant T : son rang dans la piste, -1 tant qu'elles sont toutes entières.
    static int optiquesA(const Piste& p, float t) {
        const int i = int(std::upper_bound(p.optiques.begin(), p.optiques.end(), t, [](float x, const auto& c) { return x < c.first; }) - p.optiques.begin()) - 1;
        return i < 0 && !p.optiques.empty() && p.optiques[0].first - p.debut < 0.6f ? 0 : i;  // lues juste après son arrivée
    }
    static bool abime(const Piste& p, const EtatVoiture& v) { return v.carrosserie < p.voitures.front().second.carrosserie - 0.02f; }
    /// Quels véhicules ont été abîmés depuis un instant de la prise : ils auront une doublure. Celui du joueur d'abord.
    void doubler() {
        std::unordered_set<uint32_t> miens;
        for (const Piste& p : P->pistes)
            if (p.joueur || p.copie) for (auto& [x, q] : p.peds) if (q.place >= -1) miens.insert(q.voiture);
        std::vector<std::pair<float, int>> l;
        const Vec c = P->cams.empty() ? Vec{} : vec(P->cams.front().p);
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (p.genre != prise::Voiture || p.acteur < 0 || p.voitures.empty() || p.cles.empty()) continue;
            p.vivant = prise::etatDuVehicule(p.e);
            if (neuves() ? tropAbime(p) : std::any_of(p.voitures.begin(), p.voitures.end(), [&](auto& v) { return autrePlutot(p, v.second); }))
                l.push_back({miens.count(p.id) ? -1.f : d2(vec(p.cles.front().p), c), int(i)});
        }
        std::sort(l.begin(), l.end());
        for (size_t k = 0; k < l.size() && k < 12; k++) P->pistes[size_t(l[k].second)].veutDoublure = true, doublures++;
    }

    /// Tous les modèles que la prise fera apparaître, demandés d'avance : dans l'ordre où ils servent, 160 au plus.
    void demanderModeles() {
        std::vector<std::pair<float, uint64_t>> l;
        for (const Piste& p : P->pistes)
            if ((p.acteur < 0 || p.veutDoublure) && P->version > 1 && p.modele && !p.ecartee && !p.orpheline) l.push_back({p.debut, p.modele});
        std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first < b.first; });
        std::unordered_set<uint64_t> deja;
        for (auto& [x, m] : l)
            if (aCharger.size() < 160 && deja.insert(m).second && vh::appel<bool>(jeu::IS_MODEL_VALID, m)) aCharger.push_back(m), vh::appel(jeu::REQUEST_MODEL, m, false);
    }
    /// Avance tant que les modèles arrivent, dans l'ordre. Vrai quand ils sont tous là.
    bool modelesLa() {
        const ULONGLONG m = GetTickCount64();
        if (!avancee) avancee = m;
        // Ceux qui sont là passent devant : un modèle qui ne vient pas ne cache pas les autres.
        for (size_t i = charges, n = 0; i < aCharger.size() && n < 48; i++, n++)
            if (vh::appel<bool>(jeu::HAS_MODEL_LOADED, aCharger[i])) std::swap(aCharger[i], aCharger[charges++]), avancee = m;
            else if (tics % 30 == 0) vh::appel(jeu::REQUEST_MODEL, aCharger[i], false);
        return charges >= aCharger.size() || m - avancee > 5000;  // le jeu n'a plus de place : tant pis pour ceux-là
    }

    bool vivante(const Piste& p, float x) const { return !p.ecartee && !p.tu && !(g_cachees >> p.couche & 1) && x >= p.debut - 0.001f && x < p.fin && (p.racine < 0 || laPremiere(p.racine)); }
    /// Parmi ceux qui ont touché le même objet, celui qui l'a fait le premier et que l'on n'a pas caché ; -1 : aucun.
    int premiere(int r) const {
        int m = -1, i = r;
        do {
            const Racine& q = P->racines[size_t(i)];
            if (!(g_cachees >> q.couche & 1) && (m < 0 || q.t < P->racines[size_t(m)].t)) m = i;
            i = q.suivante;
        } while (i >= 0 && i != r);
        return m;
    }
    bool laPremiere(int r) const { const Racine& q = P->racines[size_t(r)]; return !q.prise && (q.suivante < 0 || premiere(r) == r); }

    void placeA(const Piste& p, Vec& o, Vec& r) const { placeA(p, tv, o, r); }
    void placeA(const Piste& p, float x, Vec& o, Vec& r) const {
        const auto [a, b] = autour(p, x);
        if (p.porteur >= 0 && p.porte[a] && p.porte[b])
            if (const Piste& v = P->pistes[size_t(p.porteur)]; vivante(v, x)) {
                Vec vo, vr, q, u;
                placeEn(v, x, vo, vr), entre(p.dedans[a], p.dedans[b], x, q, u);
                return dehors(vo, vr, q, u, o, r);
            }
        if (bascule(p, a, b)) return void((o = vec(p.cles[a].p), r = vec(p.cles[a].r)));
        entre(p.cles[a], p.cles[b], x, o, r);
        if (p.enterre) o.z -= 8;
    }
    /// Vrai si cet objet est porté en ce moment par un véhicule qu'on ne voit pas : il volerait. Les véhicules ont leur acteur avant lui.
    bool sansPorteur(const Piste& p) const {
        if (p.porteur < 0) return false;
        const auto [a, b] = autour(p, tv);
        if (!p.porte[a] || !p.porte[b]) return false;
        const int v = P->pistes[size_t(p.porteur)].joue;
        return v < 0 || !acteurs[size_t(v)].montre;
    }
    template <class E>
    const E* etatA(const std::vector<std::pair<float, E>>& v) const {
        const E* r = v.empty() ? nullptr : &v.front().second;
        for (auto& x : v) { if (x.first > tv) break; r = &x.second; }
        return r;
    }

    void montrer(Acteur& a, bool oui) {
        if (a.montre == oui) return;
        a.montre = oui;
        if (oui) a.montreA = GetTickCount64();
        vh::appel(jeu::SET_ENTITY_VISIBLE, a.e, oui);
    }
    /// Ce qui se voit et ce qui est caché est redit au jeu en continu, par petits lots : il remontre parfois de lui-même ce qu'on lui
    /// a dit de cacher. En ville le tour prend plus d'une seconde ; près de la caméra, ce qui doit être caché est donc vérifié à
    /// chaque passage. Jusqu'à la 1.9.0, une voiture de la circulation y restait visible 1,2 s, et traversait celles de la prise.
    int recaches = 0, remontresIci = 0;
    /// « Montre-le » est ignoré par le jeu pour qui était caché avec sa voiture (Jason, assis à la fin d'un clip) : il faut le cacher d'abord.
    /// Le joueur, caché plus d'une image (la voiture où il était assis a été cachée ou refaite), ne revient pas quand on le lui dit : en rejouant le début d'une
    /// scène à pied, il restait invisible jusqu'à ce qu'il remonte en voiture. Il passe donc par une voiture montrée, comme à la sortie de l'éditeur.
    int ramenes = 0;
    void revoirJoueur() {
        if (P->tournage) return;
        for (Acteur& a : acteurs) {
            if (a.genre != prise::Ped || a.cree || !a.e || a.piste < 0 || !P->pistes[size_t(a.piste)].joueur) continue;
            const Acteur* const v = a.auto_ >= 0 ? &acteurs[size_t(a.auto_)] : nullptr;
            if (!a.montre || (a.auto_ != -1 && !(v && v->e && v->montre && a.enSiege)) || vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e)) { a.invisible = 0; continue; }
            const ULONGLONG m = GetTickCount64();
            if (++a.invisible < 3 || m - a.ramene < 1000) continue;
            a.ramene = m, ramenes++;
            // Assis, sa voiture le ramène avec elle : la montrer montre ceux qu'elle porte.
            if (v) remontrer(a.e), remontrer(v->e);
            else a.pose = false;
            const bool vu = v ? vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e) : passerParVoiture(a.e);
            if (ramenes <= 3 && journal) journal(std::wstring(L"le joueur du clip était resté caché") + (v ? L" au volant : " : L" : ") + (vu ? L"remontré" : L"toujours caché"));
        }
    }
    /// Celui que l'on voyait monter reste visible le temps que le jeu l'asseye : caché quelques images, il clignotait à la portière, et le joueur, lui, ne
    /// revenait plus. Un nouveau venu, ou celui que le jeu ne veut toujours pas asseoir, attend caché : il serait debout au milieu de la route. Après un saut
    /// aussi : il est encore là où il était avant.
    static constexpr long LE_TEMPS_DE_S_ASSEOIR = 12;
    bool avancait = false;
    bool resteVisible(const Acteur& a, const Piste& p) const { return a.montre && (p.joueur || (tics - a.assisLe < LE_TEMPS_DE_S_ASSEOIR && tics - ticsSaut > LE_TEMPS_DE_S_ASSEOIR)); }
    bool assisSeVoit(const Acteur& a, const Piste& p) const { return a.auto_ == -1 || a.enSiege || resteVisible(a, p); }
    /// Il est à sa place, ou non, à cet instant. Trois essais prenaient 1,7 s, et sa voiture roulait vide : passé ce délai, on le porte.
    static void asseoir(Acteur& a, bool la, ULONGLONG m, bool arret = false) {
        a.enSiege = la;
        if (la) a.deboutDe = 0;
        else if (!a.deboutDe) a.deboutDe = m, a.refusAssis = 1;
        else if (a.auto_ != -2 && ++a.refusAssis > 2 && m - a.deboutDe > 400) a.essaisAssis = 3, a.porteArret = arret;
    }
    static bool passerParVoiture(const Entite& moi);
    static void remontrer(const Entite& e) { vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), vh::appel(jeu::SET_ENTITY_VISIBLE, e, true); }
    /// Un nouveau venu ne se voit qu'une fois que le temps du jeu a coulé un peu : arrivé après l'arrêt, il restait invisible jusqu'à la
    /// lecture (un tracteur sans sa remorque, un chauffeur assis dans le vide). Le temps attend donc qu'il soit là.
    /// Quand la région charge encore, il lui faut plus de quatre secondes : arrêtées là, des voitures restaient à moitié transparentes.
    bool apparait(ULONGLONG ici_) {
        bool oui = false;
        for (Acteur& a : acteurs) {
            if (!a.cree || !a.e || !a.montre || a.piste < 0 || (a.genre == prise::Objet && !P->pistes[size_t(a.piste)].lancee)) continue;
            // Au loin, le jeu reprend et rend sans cesse les mêmes passants : chacun relançait le temps, et l'image d'après un saut ne s'arrêtait jamais
            // tout à fait, cheveux et feuillage compris (vu pendant une minute). Passé quatre secondes, seuls les tout proches comptent.
            // Et dès la première seconde, ceux que l'image ne montre pas n'ont pas à la retenir.
            if (ici_ - sautA > 4000 && d2(a.p, regard) > 40 * 40) continue;
            if (ici_ - sautA > 1000 && d2(a.p, regard) > 40 * 40 && (d2(a.p, regard) > 200 * 200 || !dansLeCadre(a.p))) continue;
            const ULONGLONG de = std::max(a.ne, a.montreA);
            if (a.vuDe == de) { oui |= ici_ - a.vuA < 500; continue; }  // le fondu finit juste après
            if (ici_ - de > (d2(a.p, regard) < 130 * 130 ? 20000u : 4000u)) continue;
            if (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e)) a.vuDe = de, a.vuA = ici_;
            oui = true;
        }
        return oui;
    }
    void redire() {
        constexpr float PRES2 = 130 * 130;
        auto cacher = [&](const Entite& e) { if (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), recaches++; };
        Vec o, w;
        // D'abord : montrer une voiture montre aussi tout ce qu'elle porte, même ce qu'on vient de cacher.
        const size_t n = acteurs.size() + caches.size();
        for (size_t k = 0; k < std::min<size_t>(n, 80); k++) {
            const size_t i = redits++ % n;
            const Entite& e = i >= acteurs.size() ? caches[i - acteurs.size()] : acteurs[i].e;
            Vec p, u;
            if (!e || !place::lire(e, p, u)) continue;  // parti
            if (i >= acteurs.size()) { vh::appel(jeu::SET_ENTITY_VISIBLE, e, false); continue; }
            const Acteur& a = acteurs[i];
            // Redire à un débris de se montrer remontre aussi ce que le jeu a mis dans sa benne.
            if (aNous(a) && !(a.montre && unDebris(a) && vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, a.e))) vh::appel(jeu::SET_ENTITY_VISIBLE, a.e, a.montre);
        }
        for (size_t i = 0; i < caches.size();) {
            if (!place::lire(caches[i], o, w) && place::g_etat == 1) { caches[i] = caches.back(), caches.pop_back(); continue; }  // parti
            if (d2(o, regard) < PRES2) cacher(caches[i]);
            i++;
        }
        // Et l'inverse : quand un clip en suit un autre, Jason pouvait rester invisible jusqu'au bout.
        for (const Acteur& a : acteurs) {
            if (!a.e || (a.genre == prise::Objet && (!a.horsPrise || a.montre)) || !place::lire(a.e, o, w) || d2(o, regard) >= PRES2) continue;
            if (!a.montre) cacher(a.e);
            else if (!vh::appel<bool>(jeu::IS_ENTITY_VISIBLE_TO_SCRIPT, a.e)) remontrer(a.e), remontresIci++;
        }
    }
    /// Le jeu continue d'animer ceux de la prise : une conductrice s'est mise à téléphoner, puis à fumer, au volant en pleine relecture, et il
    /// remontrait son téléphone à chaque image. Tous ces petits gestes passent par les tâches 354 et 355, en plus de la conduite. Leurs gestes viennent de la prise, ce qu'ils tiennent aussi : ces petites tâches sont coupées, et il
    /// range l'objet lui-même.
    static constexpr int GESTE = 354, GESTE_JOUE = 355;
    int gestesCoupes = 0;
    long sieges = 0;  // combien de fois il a fallu redire au jeu d'asseoir quelqu'un
    void assagir() {
        for (Acteur& a : acteurs) {
            if (a.genre != prise::Ped || !a.e || a.piste < 0 || P->pistes[size_t(a.piste)].joueur) continue;
            if (a.cree && !(a.sage == a.e)) a.sage = a.e, vh::appel(jeu::SET_PED_CAN_PLAY_AMBIENT_ANIMS, a.e, false);
            if (d2(a.p, regard) > 130 * 130) continue;
            if (vh::appel<bool>(jeu::GET_IS_TASK_ACTIVE, a.e, GESTE) || vh::appel<bool>(jeu::GET_IS_TASK_ACTIVE, a.e, GESTE_JOUE)) vh::appel(jeu::CLEAR_PED_SECONDARY_TASK, a.e), gestesCoupes++;
        }
    }
    /// Le jeu accroche lui-même un chargement (planches, sacs, outils) aux camions, même à celui qui attend son tour, caché : ce chargement
    /// restait visible, seul en l'air, jusqu'à 5 s. Il se cache et se remontre donc avec son véhicule. Par lots, tout le jeu en
    /// moins d'une demi-seconde.
    std::vector<Entite> chargements, seuls;
    size_t chargement = 0;
    int chargementsCaches = 0;
    /// Le chargement que le jeu a mis dans cette voiture n'a rien à faire là. Un débris de carrosserie est une voiture entière réduite à une pièce : chacun
    /// emportait son carton, et l'explosion d'une voiture en semait onze. Et celle dont la prise a noté le chargement en aurait deux.
    std::vector<char> chargees;  // par piste
    bool deTrop(const Entite& q) {
        const auto it = parEntite.find(cle(q));
        if (it == parEntite.end()) return false;
        const Acteur& a = acteurs[size_t(it->second)];
        const int i = a.piste;
        if (i < 0 || size_t(i) >= P->pistes.size()) return a.doublure;
        if (P->pistes[size_t(i)].seul || P->pistes[size_t(i)].morceau) return true;
        if (chargees.size() != P->pistes.size()) {
            chargees.assign(P->pistes.size(), 0);
            for (const Piste& p : P->pistes) if (p.genre == prise::Objet && p.porteur >= 0 && !p.ecartee) chargees[size_t(p.porteur)] = 1;
        }
        return chargees[size_t(i)] != 0;
    }
    /// Quand une copie explose, son coffre s'ouvre et le jeu en détache ce qu'il y avait mis lui-même : bonbonne, cartons et canettes restaient en l'air
    /// derrière Jason, alors que la prise n'en a aucun. On retient donc ce que portent nos copies, et ce qui s'en
    /// détache s'en va. Ce que la prise a vu tomber a sa piste à lui. Et un débris, lui, n'a pas de coffre : ce que le jeu y met est retiré, car
    /// caché, il revenait à chaque image d'un export.
    bool unDebris(const Acteur& a) const {
        return a.cree && a.genre == prise::Voiture && a.piste >= 0 && size_t(a.piste) < P->pistes.size() && (P->pistes[size_t(a.piste)].seul || P->pistes[size_t(a.piste)].morceau);
    }
    std::unordered_set<uint64_t> modelesDebris;
    size_t modelesLus = 0;
    bool debris(const Entite& q) {
        const auto it = parEntite.find(cle(q));
        if (it == parEntite.end()) return false;
        const Acteur& a = acteurs[size_t(it->second)];
        if (!a.cree || a.genre != prise::Voiture) return false;
        if (a.piste >= 0 && size_t(a.piste) < P->pistes.size()) return unDebris(a);
        // Celle qui attend son tour en sera peut-être un : vidée seulement à ce moment-là, la tente du coffre traversait tout un export.
        if (modelesLus != P->pistes.size()) {
            modelesLus = P->pistes.size(), modelesDebris.clear();
            for (const Piste& p : P->pistes) if (p.genre == prise::Voiture && (p.seul || p.morceau)) modelesDebris.insert(p.modele);
        }
        return modelesDebris.count(a.modele) != 0;
    }
    std::vector<Entite> coffres;
    int coffresCaches = 0;
    std::set<decltype(cle(Entite{}))> vus_;  // les objets de coffre déjà cachés
    std::vector<Entite> dansDebris;                          // ceux que portent nos débris, tant qu'ils existent
    std::unordered_map<uint64_t, ULONGLONG> retraits;        // quand réessayer de les retirer
    /// Parti, ou à moitié défait par le jeu : donné à une de ses fonctions, il la ferait tomber en faute.
    static bool defait(const Entite& e) {
        decor::Vu v{};
        return !e || !(place::g_etat == 1 ? decor::fiche(e, v) : vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e));
    }
    void noterDebris(const Entite& e) {
        if (std::none_of(dansDebris.begin(), dansDebris.end(), [&](const Entite& x) { return x == e; })) dansDebris.push_back(e);
        if (vus_.insert(cle(e)).second) cacherPourDeBon(e), coffresCaches++;
    }
    /// En dernier : montrer un débris, plus tôt dans le même passage, a pu montrer ce qu'il porte.
    void tenirDebris() {
        const ULONGLONG m = GetTickCount64();
        std::erase_if(retraits, [&](const auto& x) { return m > x.second + 10000; });
        std::erase_if(dansDebris, [&](const Entite& e) {
            if (parEntite.count(cle(e)) || defait(e)) return true;
            const Entite q = vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{};
            if (q && parEntite.count(cle(q)) && !debris(q)) {  // la copie joue maintenant un véhicule entier : son coffre se reverra avec elle
                vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
                if (vus_.erase(cle(e)) && std::none_of(seuls.begin(), seuls.end(), [&](const Entite& x) { return x == e; })) seuls.push_back(e);
                return true;
            }
            if (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) cacherPourDeBon(e), coffresCaches++;
            // Retiré d'un véhicule qui n'est pas figé, il fait planter le jeu ; et il existe encore un instant après son retrait.
            if (q && (!debris(q) || !unDebris(acteurs[size_t(parEntite[cle(q)])]) || !vh::appel<bool>(jeu::IS_ENTITY_FROZEN, q))) return false;
            if (ULONGLONG& quand = retraits[cle(e)]; m >= quand) quand = m + 2000, supprimer(e);
            return false;
        });
    }
    /// Ce que le jeu met dans le coffre d'un débris n'a pas de numéro : les scripts ne le voient pas, et la tente, le réchaud et les gobelets d'une voiture
    /// restaient en l'air au milieu de l'explosion. On va donc les prendre dans la réserve du jeu, autour de chaque débris, et on les retire.
    std::unordered_map<uint64_t, int> debrisVus;             // depuis combien de passages chacun se voit
    std::string direDebris;                                  // le dernier tour, pour le labo
    void viderDebris() {
        std::vector<const Acteur*> la;
        bool tout = false;
        for (const Acteur& a : acteurs) {
            if (!a.e || !a.cree || a.genre != prise::Voiture || a.piste < 0 || !debris(a.e) || d2(a.p, regard) > 250 * 250) continue;
            la.push_back(&a);
            int& n = debrisVus[cle(a.e)];
            tout |= n < 60 || GetTickCount64() - a.montreA < 1000, n++;
        }
        if (la.empty()) { debrisVus.clear(); return; }
        if (!tout && tics % 16) return;
        std::vector<decor::Vu> l;
        decor::parcourir([&](const decor::Vu& v) {
            if (l.size() >= 200) return;
            for (const Acteur* a : la) {
                const float x = v.p[0] - a->p.x, y = v.p[1] - a->p.y, z = v.p[2] - a->p.z;
                if (x * x + y * y + z * z < 16) { l.push_back(v); return; }
            }
        }, 0, 1, true);
        char dit[200];
        snprintf(dit, sizeof dit, "%zu débris, %zu objets autour :", la.size(), l.size()), direDebris = dit;
        for (const decor::Vu& v : l) {
            const Entite e = decor::numero(v.e);
            if (!e) continue;
            const Entite q = vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{};
            if (direDebris.size() < 3000) snprintf(dit, sizeof dit, " | %llx bits %x/%x accroché %d débris %d clip %d", (unsigned long long)vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), v.e[0x31], v.e[0xB0], int(bool(q)), int(q && debris(q)), int(parEntite.count(cle(e)))), direDebris += dit;
            if (q && !parEntite.count(cle(e)) && debris(q)) noterDebris(e);
        }
    }
    void suivreChargements() {
        auto visible = [](const Entite& e) { return vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e); };
        auto porteur = [](const Entite& e) { return vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{}; };
        std::erase_if(seuls, [&](const Entite& e) {
            if (defait(e)) return true;
            const Entite q = porteur(e);
            if (!q || !visible(q) || deTrop(q)) {
                // Redire au jeu qu'une voiture se voit remontre tout ce qu'elle porte : la bouée d'un pickup clignotait jusqu'au tour suivant.
                if (q && visible(e)) vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
                return false;
            }
            return remontrer(e), true;  // caché d'abord : le jeu le croit parfois déjà visible
        });
        std::erase_if(coffres, [&](const Entite& e) {
            if (defait(e)) return true;
            if (!porteur(e)) {
                if (visible(e)) cacherPourDeBon(e), coffresCaches++;
                return supprimer(e) || !aLEtroit();
            }
            return false;
        });
        if (chargement >= chargements.size()) {
            chargements.resize(4096), chargement = 0;
            chargements.resize(size_t(std::clamp(listes::toutes(prise::Objet, chargements.data(), int(chargements.size())), 0, 4096)));
        }
        for (int k = 0; k < 120 && chargement < chargements.size(); k++) {
            const Entite e = chargements[chargement++];
            Vec o, w;
            if (defait(e)) continue;
            const auto la = parEntite.find(cle(e));
            if (la != parEntite.end() && !acteurs[size_t(la->second)].horsPrise) continue;
            const Entite q = porteur(e);
            // Sans regarder où il est : sa place n'est pas toujours celle du débris qui le porte.
            if (q && debris(q)) {
                if (la == parEntite.end()) noterDebris(e);
                else if (acteurs[size_t(la->second)].montre = false; visible(e)) cacherPourDeBon(e);
                continue;
            }
            if (la != parEntite.end() || !place::lire(e, o, w) || d2(o, regard) > 200 * 200) continue;
            if (q && coffres.size() < 400)
                if (const auto it = parEntite.find(cle(q)); it != parEntite.end() && acteurs[size_t(it->second)].cree && acteurs[size_t(it->second)].genre == prise::Voiture &&
                    std::none_of(coffres.begin(), coffres.end(), [&](const Entite& x) { return x == e; })) coffres.push_back(e);
            if (!q || !visible(e) || (visible(q) && !deTrop(q))) continue;
            vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), chargementsCaches++;
            // Le jeu en remontre certains sans arrêt : ajoutés à chaque fois, ils étaient des milliers au bout de dix minutes de pause, et le passage du
            // script prenait 5 ms au lieu de 1.
            if (std::none_of(seuls.begin(), seuls.end(), [&](const Entite& x) { return x == e; })) seuls.push_back(e);
        }
    }
    /// Premier usage : sans chocs, pour que deux entités replacées l'une dans l'autre ne se repoussent pas.
    void prendreEnMain(Acteur& a) {
        if (a.pris) return;
        a.pris = true;
        if (a.genre == prise::Objet) return;
        a.v0 = vh::appel<Vec>(jeu::GET_ENTITY_SPEED_VECTOR, a.e, false);
        a.gele0 = !a.cree && vh::appel<bool>(jeu::IS_ENTITY_FROZEN, a.e);
        a.choc0 = a.cree || !vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, a.e);
        if (a.choc0 && a.place < -1) vh::appel(jeu::SET_ENTITY_COLLISION, a.e, false, false, false), a.sansChoc = true;
    }
    /// Ceux dont ViceCut décide s'ils se voient : tout, sauf les objets de la carte auxquels personne n'a touché.
    static bool aNous(const Acteur& a) { return a.genre != prise::Objet || a.cree || a.decor; }
    /// Couché ou en morceaux dans la prise, sans que l'objet lui-même ait bougé.
    bool tombeParSesOs(Piste& p) const { return p.poses.size() > 1 && p.porteur < 0 && !p.arme && renversee(*P, p); }
    /// Un objet : ni chute ni choc, il ne bouge que comme la prise le dit.
    void tenirObjet(Acteur& a) {
        if (!(a.cree || a.decor)) return;
        if (a.cree && a.piste >= 0) {
            const Piste& p = P->pistes[size_t(a.piste)];
            tailler(a, tailleDe(p));
            if (!p.arme && !p.lancee && !a.entiere) teindre(a, std::max(0, p.teinte));
        }
        if (a.cree && a.piste >= 0) {
            Piste& p = P->pistes[size_t(a.piste)];
            if (std::exchange(a.osPour, a.piste) != a.piste) a.casse = {}, a.casse.passages = a.gele ? fragments::ATTENTE : 0;
            // Un objet cassable ne reçoit son squelette qu'avec sa physique, un instant après sa naissance. Figé avant, il n'en a jamais et reste debout.
            if (p.poses.empty()) {}
            else if (squelette::deGarde(a.e)) a.casse.passages = fragments::ATTENTE;
            else {
                const bool tombe = tombeParSesOs(p);
                a.casse.passages++;
                if (!a.gele && a.casse.passages <= (tombe ? fragments::ATTENTE : fragments::SEULS)) return;
                if (a.gele && tombe && !p.original) briser(a);
            }
        }
        if (!a.gele) figerObjet(a);
    }
    /// Un objet que la carte pose à 80 % de son modèle : sa copie, entière, grossissait d'un coup au choc.
    float tailleDe(const Piste& p) const {
        if (p.taille != SANS_TAILLE) return p.taille;
        int i = p.racine;
        if (i < 0 && p.eclatDe >= 0) i = P->pistes[size_t(p.eclatDe)].racine;
        if (i < 0) i = p.bris;
        if (i < 0) return 0;
        const Racine* q = &P->racines[size_t(i)];
        if (q->tete >= 0) q = &P->racines[size_t(i = q->tete)];
        for (int k = q->suivante; q->taille == SANS_TAILLE && k >= 0 && k != i; k = q->suivante) q = &P->racines[size_t(k)];
        return q->taille == SANS_TAILLE ? 0 : q->taille;
    }
    int tailles = 0;
    void tailler(Acteur& a, float voulue) {
        float ici;
        if ((!voulue && !a.taille) || !place::lireTaille(a.e, ici)) return;
        if (ici == voulue || place::mettreTaille(a.e, voulue)) tailles += ici != voulue, a.taille = voulue;
    }
    void briser(Acteur& a) {
        const int c = a.casse.suivant(vh::appel<int>(jeu::GET_GAME_TIMER));
        if (c < 0 || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e)) return;
        // Ceux qui la voudraient intacte n'ont pas de pose à lui rendre : il leur en faut une autre.
        const int moi = int(&a - acteurs.data());
        for (Piste& q : P->pistes) if (q.acteur == moi && q.poses.empty()) q.acteur = -1;
        a.brise = GetTickCount64();
        vh::appel(buissons::CASSER, a.e, c);
    }
    void figerObjet(Acteur& a) {
        a.gele = true, a.gele0 = !a.cree && vh::appel<bool>(jeu::IS_ENTITY_FROZEN, a.e);
        vh::appel(jeu::FREEZE_ENTITY_POSITION, a.e, true);
        a.choc0 = a.cree || !vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, a.e);
        if (a.choc0) vh::appel(jeu::SET_ENTITY_COLLISION, a.e, false, false, false), a.sansChoc = true;
    }
    /// Le jeu rend d'office leurs chocs à ceux qui bougent, une seconde après qu'on les a coupés : un tracteur et sa remorque, l'un dans
    /// l'autre, se repoussaient de 1 à 3 m à chaque image, et vibraient. Relu à chaque passage, donc.
    int chocsRecoupes = 0;
    void taireChocs(Acteur& a) {
        if ((g_essai & 16384) && a.genre == prise::Voiture) return choc(a, true);  // labo : les cheveux butent-ils sur une voiture qui a ses chocs ?
        if (!a.sansChoc || a.auto_ != -1 || vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, a.e)) return;
        vh::appel(jeu::SET_ENTITY_COLLISION, a.e, false, false, false), chocsRecoupes++;
    }
    /// Figé tant qu'il est conduit par la prise (assis, c'est son véhicule qui le tient).
    void figer(Acteur& a, bool oui) {
        if (a.genre == prise::Objet) return;
        if (a.tetu > 20 && a.gele) a.sansGel = true, a.regeler = tics + 60;  // figé, il ne se laisse pas déplacer
        else if (a.sansGel && tics >= a.regeler) a.sansGel = false, a.tetu = 0;  // ça ne dure pas : on le refige
        oui = oui && !a.sansGel;
        if (oui == a.gele) return;
        a.gele = oui;
        vh::appel(jeu::FREEZE_ENTITY_POSITION, a.e, oui || a.gele0);
    }
    void choc(Acteur& a, bool oui) {
        if (!a.choc0 || oui != a.sansChoc) return;
        vh::appel(jeu::SET_ENTITY_COLLISION, a.e, oui, oui, false);
        a.sansChoc = !oui;
    }
    void liberer(Acteur& a, bool oui) {
        if (oui == a.libre || !allure::entier(a.e)) return;
        a.libre = oui, liberes += oui;
        vh::appel(jeu::SET_PED_GRAVITY, a.e, !oui), vh::appel(jeu::SET_PED_CAN_RAGDOLL, a.e, !oui);
    }
    /// Ses semelles sur le sol : le jeu ne s'en occupe plus quand il est figé, ni pendant une pause (voir place::lireAssise).
    void asseoir(Acteur& a) {
        if (a.humain < 0) a.humain = vh::appel<bool>(jeu::IS_PED_HUMAN, a.e);  // un animal n'a pas son bassin à un mètre du sol : 0, ses pattes y sont déjà
        float ici = 0;
        if (d2(a.p, regard) > 60.f * 60 || !place::lireAssise(a.e, ici)) return void(a.assis = false);
        const bool saute = !a.assis || std::fabs(tv - a.assisDe) > 0.5f || d2(a.p, a.assisA) > 1.5f * 1.5f;
        if (saute || d2(a.p, a.assisA) > 1e-6f) {
            const float h = vh::appel<float>(jeu::GET_ENTITY_HEIGHT_ABOVE_GROUND, a.e, false);
            a.assise = a.humain && std::fabs(h - 1) < 0.15f ? h - 1 : 0;  // couché, en l'air ou qui tombe : rien à corriger
            a.assisA = a.p;
        }
        const float pas = std::fabs(tv - std::exchange(a.assisDe, tv)) * 0.6f;
        a.assisEn = saute ? a.assise : a.assisEn + std::clamp(a.assise - a.assisEn, -pas, pas);
        a.assis = true;
        // Même vivant, le jeu ne la recalcule pas tant qu'on le replace à chaque image : il gardait celle de sa naissance.
        if (std::fabs(ici - a.assisEn) > 0.0005f) place::mettreAssise(a.e, a.assisEn);
    }
    /// Un personnage que la prise conduit. À pied et de près, il reste vivant pour la physique : sa vitesse
    /// est remise à zéro à chaque passage, et sa place à chaque image.
    void tenirPersonnage(Acteur& a, bool joueur) {
        const bool pied = a.auto_ == -1, pres = !P->tournage && (joueur || d2(a.p, regard) < (a.libre ? 20.f * 20 : 15.f * 15));  // le joueur est là pour de vrai : rien du clip ne le bouscule
        // Vivant et penché, le jeu le remet debout une image sur deux : un homme à terre sautait de couché à dressé, ou devenait à moitié transparent.
        // Figé, il garde l'orientation qu'on lui donne.
        const bool penche = a.pose && std::max(place::ecartAngle(a.r.x, 0), place::ecartAngle(a.r.y, 0)) > 0.01f;
        const bool l = pied && pres && a.pose && !penche;
        if (pied && a.pose && !joueur) asseoir(a);
        liberer(a, l);
        if (!l) {
            if (pied) choc(a, false);
            return figer(a, pied);
        }
        figer(a, false), choc(a, true);
        vh::appel(jeu::SET_ENTITY_VELOCITY, a.e, Vec{});
    }
    /// À chaque image : le remet à sa place s'il n'y est pas, au dixième de millimètre près.
    /// Est-ce loin de la caméra et nettement hors de son champ ? AVANT et BORD : sa direction, et le cosinus de ce qu'elle voit avec de la marge.
    Vec avantCam{};
    float bordCam = -1;
    void viserChamp() {
        constexpr float RAD = 3.14159265f / 180;
        // `sens` est en radians, `champ` en degrés. Converti deux fois, le regard restait au nord : tout ce qui était à plus de 40 m ailleurs que par là
        // n'avançait qu'une image sur quatre dans l'aperçu.
        const float cx = std::cos(sens.x), demi = std::tan(std::clamp(champ, 1.f, 130.f) * RAD / 2);
        avantCam = {-std::sin(sens.z) * cx, std::cos(sens.z) * cx, std::sin(sens.x), 0};
        bordCam = std::cos(std::min(3.1f, std::atan(demi * 2.05f) + 0.21f));  // la diagonale d'une image 16:9, et douze degrés de plus
    }
    bool horsChamp(const Vec& p) const {
        const float x = p.x - regard.x, y = p.y - regard.y, z = p.z - regard.z, d = x * x + y * y + z * z;
        return d > 40 * 40 && x * avantCam.x + y * avantCam.y + z * avantCam.z < bordCam * std::sqrt(d);
    }
    /// Pour le labo (« etapes », avec « essai 2048 ») : par genre, à l'image ou non, places et rotations redonnées, et leur coût en ms.
    struct Redonnes { long places = 0, rotations = 0; double msP = 0, msR = 0; } redonnes[3][2];
    static constexpr float SAUT = 3;  // au-delà, un personnage ne s'est pas déplacé, il a sauté : on le dit au jeu, sinon ses cheveux et ses vêtements partent d'un coup de vent
    float tvPosee = -1;
    int sauts = 1;                      // dans le clip
    long sautImage = 0;                 // l'image du dernier
    void poser(Acteur& a, Vec p, const Vec& r, bool fin = false) {
        if (a.cuite == 1 || a.cuite == 2) p.z += EN_LAIR;
        Vec c = a.p, u = a.r;
        if (place::g_etat == 1) {
            if (!place::lire(a.e, c, u)) return;
            a.tetu = a.pose && d2(c, a.p) > 0.05f * 0.05f ? a.tetu + 1 : 0;
            if (a.tetu) a.derive = std::max(a.derive, std::sqrt(d2(c, a.p))), a.derives++;
            if (a.piste == g_suivi && g_suivis.size() < 600) g_suivis.push_back({float(images), tv, p.x - c.x, p.y - c.y, p.z - c.z, a.p.x - c.x, a.p.y - c.y, a.p.z - c.z, c.x, c.y});
            a.pose = true;
        }
        const bool objet = a.genre == prise::Objet && !fin;
        const float dp = d2(p, c), dr = std::max({place::ecartAngle(r.x, u.x), place::ecartAngle(r.y, u.y), place::ecartAngle(r.z, u.z)});
        const bool mesure = g_essai & 2048;
        Redonnes& n = redonnes[std::clamp(int(a.genre), 0, 2)][mesure && horsChamp(p)];
        LARGE_INTEGER x0{}, x1{};
        if (mesure) QueryPerformanceCounter(&x0);
        // Après un saut dans le clip, le corps passe d'une pose à une autre sans bouger de place : ses cheveux et sa chaîne en prenaient un coup de fouet.
        // Il peut ne recevoir sa nouvelle pose que six images plus tard : on recommence jusque-là.
        if (a.saut != sauts) a.saut = sauts, a.raz = a.genre == prise::Ped && !(g_essai & 8388608) ? 12 : 0, a.razA = squelette::g_image;
        else if (a.raz > 1) {
            const squelette::Tissu* x = squelette::tissuDe(squelette::deGarde(a.e));
            if (x && x->tenue >= a.razA) a.raz = 1;
        }
        const bool raz = a.raz && a.raz--;
        const bool tourne = raz || !a.pose || dr > (objet ? 5e-3f : 2e-4f);
        // À la fin d'une chute, son repère se retourne mais son corps ne bouge pas. Remis à zéro, ses cheveux partent vers le haut dans une vidéo avec flou ; ailleurs, c'est les laisser qui fait ça.
        const bool debout = film::g_ouvert && film::g_r.sous && dr >= 1.5f && a.genre == prise::Ped && a.piste >= 0 && a.poseA >= 0 && redresse(P->pistes[size_t(a.piste)], a.poseA, tv);
        const bool seul = !raz && tourne && a.pose && a.genre == prise::Ped && (dr < 1.5f || debout) && dp < SAUT * SAUT && !(g_essai & 4194304) && place::tourner(a.e, r);  // sans secouer ses cheveux
        if (seul) n.rotations++;
        const bool place_ = raz || !a.pose || seul || dp > (objet ? 1e-4f : 1e-8f);
        if (place_) direct::poserPlace(a.e, p, false, false, raz || (a.genre == prise::Ped && dp > SAUT * SAUT), 0.0f), a.bouge = true, remises++, n.places++;
        // Donner sa place à quelqu'un de penché, même d'un degré, le remet debout, le cap à zéro : renversée par une voiture, Lucia restait droite, et un policier
        // à terre se retournait une image sur trois. On relit donc son orientation, et on la redit si elle a changé.
        if (Vec c2{}, u2{}; place_ && a.genre == prise::Ped && (seul || !tourne) && place::lire(a.e, c2, u2) &&
            std::max({place::ecartAngle(r.x, u2.x), place::ecartAngle(r.y, u2.y), place::ecartAngle(r.z, u2.z)}) > 1e-3f && !place::tourner(a.e, r)) direct::poserRotation(a.e, r, 2, true);
        if (mesure) QueryPerformanceCounter(&x1), n.msP += double(x1.QuadPart - x0.QuadPart) * 1000 / double(freq.QuadPart);
        if (tourne && !seul) direct::poserRotation(a.e, r, 2, true), a.bouge = true, remises++, n.rotations++;
        if (mesure) QueryPerformanceCounter(&x0), n.msR += double(x0.QuadPart - x1.QuadPart) * 1000 / double(freq.QuadPart);
        a.p = p, a.r = r, a.pose = true, a.poseA = tv;
        if (a.taille) tailler(a, a.taille);  // replacé, le jeu peut lui rendre celle de son modèle
    }
    void lever(Acteur& a) {
        if (a.auto_ == -1) return;
        vh::appel(jeu::CLEAR_PED_TASKS_IMMEDIATELY, a.e, false, false);
        a.auto_ = -1, a.place = -3, a.pose = false, a.bouge = true, a.tetu = 0, a.malAssis = 0;
        if (a.choc0) vh::appel(jeu::SET_ENTITY_COLLISION, a.e, false, false, false), a.sansChoc = true;
    }

    /// Le jeu lit le moteur de 0 à 1000 mais l'écrit de -4000 à 1000, les deux ramenés entre 0 et 1. Jusqu'à la 1.9.1, ViceCut
    /// récrivait ce qu'il avait lu : un moteur un peu abîmé devenait un moteur mort, la copie prenait feu et perdait ses portières.
    static float moteurAEcrire(float lu) { return 0.8f + 0.2f * std::clamp(lu, 0.f, 1.f); }
    /// Les dégâts d'un véhicule que ViceCut a créé (les autres portent encore les leurs). En revenant en arrière, il redevient neuf.
    void abimer(Acteur& a, const Piste& p, int piste) {
        const EtatVoiture* v = etatA(p.voitures);
        if (!a.cree) return;
        if (!v) {
            if (porteDUneAutre(a)) a.aRefaire = true;
            return;
        }
        if (p.neuve) {  // elle portait déjà des dégâts : une copie neuve la remplace, et n'en recevra aucun
            if (a.pisteAbimee >= 0) a.aRefaire = true;
            for (int d = 0; d < 6 && a.battants[0] == -2; d++) a.battants[5 - d] = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, BATTANTS[5 - d]);
            return;
        }
        if (!p.arraches.empty()) tenir(a, p);
        const int i = int(std::upper_bound(p.voitures.begin(), p.voitures.end(), tv, [](float x, const auto& c) { return x < c.first; }) - p.voitures.begin());
        static const std::vector<uint32_t> entieres;
        const int o = optiquesA(p, tv);
        const std::vector<uint32_t>& verres = o < 0 ? entieres : p.optiques[size_t(o)].second;
        const bool emporte = std::exchange(a.emporte, false);
        if (emporte && !a.chocs && a.raye) a.pisteRayee = -1, a.rayerApres = tics + 4;  // rayer() ôte ce qui en reste et recommence
        // Ses vitres ont reçu des coups qui ne sont pas encore partis. Ou bien leurs éclats sont partis, et l'on ne frappe pas deux fois la même vitre.
        const bool recule = chocsA(p) < a.chocs || (emporte && a.chocs);
        if (a.pisteAbimee == piste && a.abime == i && a.optique == o && !recule) {
            // Un moteur presque mort continue de mourir tout seul.
            if (v->moteur < 0.5f && std::fabs(vh::appel<float>(jeu::GET_VEHICLE_ENGINE_HEALTH, a.e) - v->moteur) > 0.002f)
                vh::appel(jeu::SET_VEHICLE_ENGINE_HEALTH, a.e, moteurAEcrire(v->moteur)), moteurs++;
            if (a.repasses && tics >= a.repasser) {
                casser(a, *v, {}, a.repasses == 3 && p.arraches.empty(), p.vitrages.empty(), rouesParties(a, p)), feux::briser(a.e, verres);
                a.repasser = tics + (a.repasses-- == 3 ? 8 : 20);
            }
            return;
        }
        // Une copie neuve n'a rien à réparer. Ensuite : elle joue une autre piste, on est revenu en arrière, et elle avait
        // alors moins de dégâts, ou la prise elle-même l'a réparée.
        // Une épave le reste tant qu'on n'est pas revenu avant le moment où elle l'est devenue : une portière qui bouge n'est pas une réparation.
        const bool epave = a.cuite >= 2 && a.pisteAbimee == piste && tv >= a.cuiteDe - 0.02f;
        if (!epave && a.pisteAbimee >= 0 && (a.pisteAbimee != piste || recule || repare(a.degats, *v) || !std::includes(verres.begin(), verres.end(), a.brisees.begin(), a.brisees.end()))) {
            // Le jeu ne lui rend ni les pièces que son explosion lui a prises (un rétroviseur restait par terre, au bout de son fil :), ni sa peinture.
            if (a.cuite >= 2) { a.aRefaire = true; return; }
            vh::appel(jeu::SET_VEHICLE_FIXED, a.e);
            a.degats = {}, a.essaisTole = 0, a.pisteRayee = -1, a.rayerApres = tics + 3, reparations++;
            a.chocs = 0, a.chocsApres = tics + 4, a.vitrage = -1, ::vitres::oublier(::rayures::numero(a.e));
            if (std::exchange(a.cuite, 0)) vh::appel(jeu::SET_VEHICLE_TYRES_CAN_BURST, a.e, true);
            a.repasses = 3, a.repasser = tics + 4;  // le jeu ne répare pas dans l'instant : ce qu'on casse aussitôt, il le répare aussi
        }
        const EtatVoiture deja = a.pisteAbimee >= 0 ? a.degats : EtatVoiture{};
        a.pisteAbimee = piste, a.abime = i, a.degats = *v, a.optique = o, a.brisees = verres;
        feux::briser(a.e, verres);
        casser(a, *v, deja, p.arraches.empty(), p.vitrages.empty(), rouesParties(a, p));  // une portière qui vole : la copie la montre, le jeu ne doit pas la lui retirer
    }
    /// Un rétroviseur tient à la portière par un fil, dessiné du pied jusqu'à lui : dans le jeu, le fil disparaît avec le bout qui s'en va. Ici, c'est la même
    /// voiture qui montre les deux, et le fil s'étirait jusqu'au rétroviseur tombé cent mètres derrière. Les os du pied restent donc à leur place.
    void tenir(const Acteur& a, const Piste& p) const {
        for (const Arrache& m : p.arraches) {
            if (std::exchange(m.vu, true) || m.os.size() < 3 || m.os.size() > 64) continue;
            const int g = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, vfx::joaat("mirror_l")), d = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, vfx::joaat("mirror_r"));
            const auto pied = std::find_if(m.os.begin(), m.os.end(), [&](uint16_t o) { return int(o) == g || int(o) == d; });
            if (pied != m.os.begin()) continue;  // parti avec toute la portière, il emporte son fil
            float la[64][3];
            m.tiennent = piedDuFil(m.ou, squelette::placesDe(a.e, m.os.data(), int(m.os.size()), la) ? la : nullptr);
        }
    }
    /// Les roues qui se sont détachées avec leur pneu, une par bit : au même moment, la prise s'est mise à les dire crevées.
    uint8_t rouesParties(const Acteur& a, const Piste& p) const {
        static constexpr const char* NOMS[]{"wheel_lf", "wheel_rf", "wheel_lm1", "wheel_rm1", "wheel_lr", "wheel_rr", "wheel_lf", "wheel_lr"};  // 6 et 7 : encore 0 et 4
        uint8_t r = 0;
        for (int k = 0; k < 8 && !p.arraches.empty(); k++) {
            const int os = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, vfx::joaat(NOMS[k]));
            const auto creve = std::find_if(p.voitures.begin(), p.voitures.end(), [&](const auto& x) { return x.second.pneus >> k & 1; });
            if (os < 0 || creve == p.voitures.end()) continue;
            for (const Arrache& m : p.arraches)
                if (creve->first > m.t - 0.5f && std::find(m.os.begin(), m.os.end(), uint16_t(os)) != m.os.end()) r |= uint8_t(1 << k);
        }
        return r;
    }
    /// Une carcasse est noircie par les foyers que son explosion y a mis, et le jeu n'a pas d'autre façon de le faire. La copie explose donc pour de bon,
    /// sans bruit ni flammes (celles de la prise suffisent), et bien au-dessus de la scène : sa vraie voiture, cachée au même endroit, n'y est pour rien.
    /// Redescendue, elle brûle encore un peu : c'est là que la suie gagne le toit et les côtés. Après un saut, le temps du jeu, arrêté, reprend juste pour ça.
    static constexpr float EN_LAIR = 220.f;
    /// Une épave ne se casse plus d'elle-même : seulement le temps de lui ôter ce que la prise lui ôte.
    struct Cassable {
        const Acteur& a;
        const bool epave;
        explicit Cassable(const Acteur& a_) : a(a_), epave(a_.cuite >= 2 && !(g_essai & 0x200000)) { if (epave) vh::appel(jeu::SET_VEHICLE_CAN_BREAK, a.e, true); }
        ~Cassable() { if (epave) vh::appel(jeu::SET_VEHICLE_CAN_BREAK, a.e, false); }
    };
    static bool carcasse(const EtatVoiture& v) { return v.moteur <= 0 && v.reservoir <= 0 && v.carrosserie < 0.6f; }  // noyée, elle garde son essence
    void cuire(Acteur& a, const Piste& p) {
        if (!a.cree || a.cuite == 4 || a.pisteAbimee < 0 || p.voitures.empty() || (a.repasses == 3 && tics < a.repasser)) return;
        const EtatVoiture& v = a.degats;
        if (!a.cuite) {
            if (!carcasse(v) || !a.montre) return;
            size_t i = size_t(std::clamp(a.abime - 1, 0, int(p.voitures.size()) - 1));
            while (i > 0 && carcasse(p.voitures[i - 1].second)) i--;
            a.cuiteDe = p.voitures[i].first, a.cuite = 1, a.cuiteApres = tics + 2;
            for (const Acteur& b : acteurs) if (b.genre == prise::Voiture && b.e && !b.cree && d2(b.p0, a.p) < 15 * 15) proteger(b.e);  // les vrais, cachés tout près
        }
        if (a.cuite == 3) {
            if (a.cuiteApres ? tics < a.cuiteApres : tv < a.cuiteDe + 1.5f) { cuissons += a.cuiteApres != 0; return; }
            vh::appel(jeu::STOP_ENTITY_FIRE, a.e, true, true);  // la suie reste, mais ses foyers prendraient l'herbe
            a.cuite = 4;
            return;
        }
        cuissons++;
        if (tics < a.cuiteApres) return;
        if (a.cuite == 1) {
            Vec o, r;
            if (!place::lire(a.e, o, r) || o.z < a.p.z - 1) return;
            // Rien ne doit s'en détacher : ce qui vole, la prise l'a.
            vh::appel(jeu::SET_VEHICLE_WHEELS_CAN_BREAK_OFF_WHEN_BLOW_UP, a.e, false), vh::appel(jeu::SET_VEHICLE_TYRES_CAN_BURST, a.e, false), vh::appel(jeu::SET_VEHICLE_CAN_BREAK, a.e, false);
            vh::appel(jeu::EXPLODE_VEHICLE, a.e, false, true, a.e);
            a.cuite = 2, a.cuiteApres = tics + 4, cuites++;
            return;
        }
        const uint8_t creves = uint8_t(v.pneus & ~rouesParties(a, p));
        for (int k = 0; k < 8; k++)
            if (!(creves >> k & 1) && vh::appel<bool>(jeu::IS_VEHICLE_TYRE_BURST, a.e, k, false)) vh::appel(jeu::SET_VEHICLE_TYRE_FIXED, a.e, k);
        if (g_essai & 0x200000) vh::appel(jeu::SET_VEHICLE_CAN_BREAK, a.e, true);  // labo : comme avant, elle perd des pièces d'elle-même
        a.cuite = 3, a.cuiteApres = a.epaveDe >= 0 || tv > a.cuiteDe + 0.5f || !avance() ? tics + g_cuisson : 0, a.repasses = 2, a.repasser = tics + 2;
    }
    /// Quelqu'un qui brûle noircit peu à peu, et le jeu ne sait le faire qu'en y mettant le feu. La copie prend donc feu pour de bon, au moment de la prise et
    /// aussi longtemps : intouchable dès la première flamme, elle n'en souffre pas, et les flammes que l'on voit restent celles de la prise. Après un saut, le
    /// temps du jeu, arrêté, reprend le temps qu'il lui faut. Rien ne la nettoie : avant le feu, c'est une copie neuve qui joue.
    static constexpr float BRULE = 6;     // au-delà, il n'y a plus rien à noircir
    void bruler(Acteur& a, const Piste& p, int piste) {
        if (!a.cree || P->tournage) return;
        const bool feu = p.feuA > p.feuDe && tv >= p.feuDe;
        const float veut = feu ? std::min(std::min(tv, p.feuA) - p.feuDe, BRULE) : 0;
        if (a.brulure && (!feu || a.brulePar != piste || a.brule > veut + 2.5f)) { a.aRefaire = true; return; }
        if (!feu || a.brulure == 2 || !a.montre) return;
        const int m = vh::appel<int>(jeu::GET_GAME_TIMER);
        if (!a.brulure) {
            vh::appel(jeu::SET_ENTITY_INVINCIBLE, a.e, false), vh::appel(jeu::START_ENTITY_FIRE, a.e, 1.0f, 0, 0), vh::appel(jeu::SET_ENTITY_INVINCIBLE, a.e, true);
            a.brulure = 1, a.brulePar = piste, a.brule = 0, a.bruleVu = m, brules++;
        }
        a.brule += float(std::clamp(m - a.bruleVu, 0, 200)) / 1000, a.bruleVu = m;
        if (a.brule < veut - 0.1f) cuissons++;
        else if (tv >= p.feuA || a.brule >= BRULE) vh::appel(jeu::STOP_ENTITY_FIRE, a.e, true, true), a.brulure = 2;
    }
    long brules = 0, refaits = 0;
    /// Les copies qui portent des marques que rien n'enlève, et qui n'en ont pas encore à cet instant du film.
    void renouveler() {
        for (size_t v = 0; v < acteurs.size(); v++) {
            Acteur& a = acteurs[v];
            if (!std::exchange(a.aRefaire, false) || !a.e || !a.cree) continue;
            for (Piste& q : P->pistes) {
                if (q.doublure == int(v)) q.doublure = -1, q.demandeeD = false;
                if (q.acteur == int(v)) q.retenter = q.perdu = 0;
            }
            for (Acteur& b : acteurs)
                if (b.auto_ == int(v)) {
                    if (b.garde && b.e) lever(b);  // son véhicule part, pas lui
                    else b.auto_ = -2;             // à rasseoir dans la suivante
                }
            oter(int(v)), refaits++;
            if (!attente) attente = GetTickCount64(), ticsSaut = tics;
        }
    }
    size_t chocsA(const Piste& p) const { return size_t(std::upper_bound(p.chocs.begin(), p.chocs.end(), tv, [](float x, const auto& c) { return x < c.first; }) - p.chocs.begin()); }
    /// Ses vitres à cet instant : les coups de la prise qu'elle n'a pas encore reçus, puis celles qui sont baissées ou parties.
    void vitrer(Acteur& a, const Piste& p) {
        if (!a.cree || p.neuve || ::vitres::g_etat != 1 || (p.chocs.empty() && p.vitrages.empty()) || tics < a.chocsApres) return;
        const uint32_t qui = ::rayures::numero(a.e);
        if (!qui) return;
        const size_t n = chocsA(p);
        if (a.chocs < n) {
            // Une vitre baissée ne reçoit rien : celles que ces coups touchent remontent d'abord.
            const auto v = std::upper_bound(p.vitrages.begin(), p.vitrages.end(), tv, [](float x, const auto& c) { return x < c.first; });
            if (::vitres::Etat la; v != p.vitrages.begin() && ::vitres::etat(a.e, la))
                if (const uint16_t lever = uint16_t((v - 1)->second.touchees & la.baissees & ~la.touchees); lever && a.levees < 4) {
                    for (uint32_t k = 0; k < ::vitres::NOMBRE; k++) if (lever >> k & 1) ::vitres::baisser(a.e, k, false, true), vitresGlissees++;
                    a.levees++, a.chocsApres = tics + 3;
                    return;
                }
            frapper(p, qui, a.chocs, n);
            a.chocs = n, a.essaisVitres = a.levees = 0, a.chocsApres = tics + 3;
            return;
        }
        if (::vitres::enAttente()) return;  // elle ne les a pas encore tous
        const int j = int(std::upper_bound(p.vitrages.begin(), p.vitrages.end(), tv, [](float x, const auto& c) { return x < c.first; }) - p.vitrages.begin()) - 1;
        if (j < 0 || (a.vitrage == j && a.essaisVitres >= 5)) return;
        if (std::exchange(a.vitrage, j) != j) a.essaisVitres = 0;
        const ::vitres::Etat& v = p.vitrages[size_t(j)].second;
        ::vitres::Etat la;
        if (!::vitres::etat(a.e, la)) return;
        const uint16_t manquent = uint16_t(v.touchees & ~la.touchees & ~la.absentes);
        if (manquent && !la.touchees && a.essaisVitres < 4) frapper(p, qui, 0, n);  // aucun n'a pris : elle venait d'arriver
        const uint16_t autres = uint16_t((v.baissees ^ la.baissees) & ~la.absentes & ~v.absentes);
        // Une vitre partie ; ou touchée par un coup que la prise n'a pas : il ne reste qu'à l'ôter.
        const uint16_t oter = uint16_t((v.absentes & ~la.absentes) | (a.essaisVitres >= 4 ? manquent : 0));
        for (uint32_t k = 0; k < ::vitres::NOMBRE; k++) {
            if (autres >> k & 1) ::vitres::baisser(a.e, k, v.baissees >> k & 1, !avance() || !a.essaisVitres), vitresGlissees++;
            if (oter >> k & 1) { const Cassable la_(a); vh::appel(jeu::REMOVE_VEHICLE_WINDOW, a.e, int(k)), vitresOtees++; }
        }
        a.chocsApres = tics + 6 * (a.essaisVitres + 1);
        a.essaisVitres = autres || oter || manquent ? a.essaisVitres + 1 : 5;
    }
    /// Les coups de DE à A, sans ceux d'avant la dernière réparation.
    void frapper(const Piste& p, uint32_t qui, size_t de, size_t a) {
        size_t i = a;
        while (i > de && p.chocs[i - 1].second.genre < 2) i--;
        for (; i < a; i++) ::vitres::demander(qui, p.chocs[i].second, p.chocs[i].first < tv - 0.25f), chocsLa++;
    }
    int enCuisson = 0, cuissons = 0;      // les épaves qui se font noircir : une image du film les attend
    long cuites = 0;
    long chocsLa = 0, vitresGlissees = 0, vitresOtees = 0;
    /// VITRES : ôter celles qui ne sont plus entières (une prise d'avant la 1.33 n'en dit pas plus).
    /// ENTIERS : ses roues qui volent (la prise les dit crevées) ; la copie les montre, avec leur pneu.
    void casser(Acteur& a, const EtatVoiture& v, const EtatVoiture& deja, bool portieres, bool vitres, uint8_t entiers = 0) {
        vh::appel(jeu::SET_VEHICLE_BODY_HEALTH, a.e, v.carrosserie), vh::appel(jeu::SET_VEHICLE_ENGINE_HEALTH, a.e, moteurAEcrire(v.moteur));
        const Cassable permis(a);
        for (int k = 0; k < 8; k++) {
            // Crevé, un pneu reste sur sa roue, à plat ; roulé ainsi, il finit par s'en aller et laisse la jante. Le jeu a un mot pour chacun, et la relecture disait
            // toujours le second : la moindre balle dans un pneu le faisait disparaître. Une prise d'avant ne dit que « crevé » : à plat.
            const bool jante = v.jantes >> k & 1;
            if ((((v.pneus & ~deja.pneus) | (v.jantes & ~deja.jantes)) & ~entiers) >> k & 1 && !vh::appel<bool>(jeu::IS_VEHICLE_TYRE_BURST, a.e, k, jante)) {
                if (a.cuite) vh::appel(jeu::SET_VEHICLE_TYRES_CAN_BURST, a.e, true);
                vh::appel(jeu::SET_VEHICLE_TYRE_BURST, a.e, k, jante, 1000.0f);
                if (a.cuite) vh::appel(jeu::SET_VEHICLE_TYRES_CAN_BURST, a.e, false);
            }
            if (portieres && k < 6 && (v.portes & ~deja.portes) >> k & 1) vh::appel(jeu::SET_VEHICLE_DOOR_BROKEN, a.e, k, true);
            // « Pas intacte » se dit aussi d'une vitre que ce modèle n'a pas : la copie sait lesquelles elle a.
            if (!vitres) continue;
            if ((v.vitres & ~deja.vitres) >> k & 1 && vh::appel<bool>(jeu::IS_VEHICLE_WINDOW_INTACT, a.e, k)) vh::appel(jeu::REMOVE_VEHICLE_WINDOW, a.e, k);
            if (k < 4 && (v.hautes & ~deja.hautes) >> k & 1 && vh::appel<bool>(jeu::IS_VEHICLE_WINDOW_INTACT, a.e, k + 8)) vh::appel(jeu::REMOVE_VEHICLE_WINDOW, a.e, k + 8);
        }
    }
    long reparations = 0, rayuresLa = 0, rayuresRefaites = 0;
    /// Les rayures de la prise jusqu'à cet instant, sur la copie. En arrière, ou quand la prise les efface : tout enlever, puis reposer.
    void rayer(Acteur& a, const Piste& p, int piste) {
        if (!a.cree || p.neuve || ::rayures::g_etat != 1 || ::rayures::g_crochet <= 0) return;
        const int n = int(std::upper_bound(p.rayures.begin(), p.rayures.end(), tv, [](float x, const RefPose& c) { return x < c.t; }) - p.rayures.begin());
        const bool voir = a.raye && tics >= a.verifier && a.refaites < 12;
        if (a.pisteRayee == piste && a.rayee == n && !voir) return;
        const uint32_t qui = ::rayures::numero(a.e);
        if (!qui) return;
        int debut = n;  // après le dernier effacement
        while (debut > 0 && !p.rayures[size_t(debut - 1)].entiere) debut--;
        if (a.pisteRayee != piste || n < a.rayee || a.rayee < debut) {
            if (a.raye || a.pisteRayee >= 0) ::rayures::nettoyer(a.e, qui), a.rayerApres = std::max<long>(a.rayerApres, tics + 3);
            a.pisteRayee = piste, a.rayee = debut, a.raye = false, a.refaites = 0;
        } else if (voir) {
            a.verifier = tics + 40;
            if (::rayures::avalees(qui)) a.rayee = debut, a.raye = false, a.refaites++, rayuresRefaites++;
            else a.refaites = 0;
        }
        if (tics < a.rayerApres) return;
        for (; a.rayee < n; a.rayee++) {
            const uint8_t* m = P->o.data() + p.rayures[size_t(a.rayee)].ou;
            if (!p.chocs.empty() && ::rayures::etoile(m)) continue;
            ::rayures::poser(qui, m), rayuresLa++, a.raye = true, a.verifier = tics + 15 + 10 * a.refaites;
        }
    }
    /// La peau d'un personnage à cet instant : saleté, sueur, eau, sang, plaies. Le vrai Jason, et ceux que ViceCut a créés.
    void maculer(Acteur& a, const Piste& p, int piste) {
        if ((!a.cree && !p.joueur) || (g_essai & 640) == 640) return;
        auto rang = [&](const auto& v) {
            const auto it = std::upper_bound(v.begin(), v.end(), tv, [](float x, const auto& c) { return x < c.first; });
            return v.empty() ? -1 : std::max(0, int(it - v.begin()) - 1);
        };
        if (a.pisteAllure != piste) a.pisteAllure = piste, a.taches = -2, a.tachesRelues = 0, a.tachesDepuis = GetTickCount64();
        if (const int i = rang(p.crasses); i >= 0 && !(g_essai & 512)) allure::salir(a.e, p.crasses[size_t(i)].second);  // le jeu les fait évoluer : à chaque passage
        // Avant sa première tache gardée, il n'en avait pas.
        int i = rang(p.taches);
        if (i == 0 && p.taches[0].first > tv + 0.02f) i = -1;
        if ((p.crasses.empty() && p.taches.empty()) || (g_essai & 128)) return;
        static const allure::Taches rien;
        const allure::Taches& veut = i >= 0 ? p.taches[size_t(i)].second : rien;
        if (i == a.taches) {
            // Les balles rejouées le touchent aussi, et le jeu y ajoutait les siennes, au hasard ; un vêtement qui arrive les emporte toutes.
            if (tics < a.tachesA || (p.taches.empty() && (tics + piste) % 8)) return;
            if (allure::numerosTaches(a.e) == a.signeTaches) {
                // Dessinées avant que ses vêtements soient tous là, elles manqueraient sur ceux qui arrivent : redemandées une fois tout chargé.
                if (!veut.empty() && a.tachesRelues < 3 && allure::g_budget > 160 && GetTickCount64() - a.tachesDepuis > std::array{300u, 1500u, 5000u}[size_t(a.tachesRelues)]) a.tachesRelues++, allure::redessiner(a.e);
                if (i >= 0) allure::vieillir(a.e, veut, p.heureSang + tv);
                return;
            }
            tachesRefaites++;
        }
        if (allure::g_budget < int(veut.size() / allure::TACHE)) return;  // au prochain passage
        const bool tout = a.taches < -1 || i == a.taches;
        if (tout) a.tachesRelues = 0, a.tachesDepuis = GetTickCount64();
        a.taches = i, allure::tacher(a.e, veut, tout), macules++;
        a.signeTaches = allure::numerosTaches(a.e), a.tachesA = tics + 4;
        if (i >= 0) allure::vieillir(a.e, veut, p.heureSang + tv);
        if (p.joueur) g_moi.duePeau = true;
    }
    int macules = 0, tachesRefaites = 0, porteA = -1;
    allure::Habilleur habit;
    ULONGLONG costumeA = 0, couvreA = 0;
    std::vector<allure::Piece> costumeManque, costumeAPart;  // ce qu'il a perdu la dernière fois ; et ce qui ne tient pas dans un bloc (Piste::aPart)
    bool dUnBloc() const { return costumeFois < 5 && (costumeAPart.empty() || !allure::Habilleur::manquent(costumeManque, costumeAPart).empty()); }
    bool enUnBloc() { return habit.tasser() && (blocA = GetTickCount64(), enBloc = true); }
    bool enBloc = false;
    ULONGLONG blocA = 0;            // et depuis quand il porte ce bloc
    int costumeFois = 0, couvreFois = 0;  // les essais pour sa tenue, et pour la poser d'un bloc quand le jeu a refusé
    /// La tenue que le joueur portait à cet instant de la prise.
    void costumer() {
        if (g_moi.e && g_moi.h.occupe()) g_moi.h.phase = 0;  // la prise d'avant la lui rendait : celle-ci reprend la main
        for (const Piste& p : P->pistes) {
            if (!p.joueur || p.acteur < 0 || p.tenues.empty()) continue;
            const auto it = std::upper_bound(p.tenues.begin(), p.tenues.end(), tv, [](float x, const auto& c) { return x < c.first; });
            const int i = std::max(0, int(it - p.tenues.begin()) - 1);
            const Entite e = acteurs[size_t(p.acteur)].e;
            if (i != porteA) {
                std::vector<allure::Piece> v = p.tenues[size_t(i)].second;
                // Seule la sangle change : le reste tient déjà d'un bloc, et elle se pose à part.
                const auto quelleSangle = [&](const std::vector<allure::Piece>& x, const std::vector<allure::Piece>& y) { return allure::Habilleur::manquent(allure::Habilleur::manquent(x, y), p.sangles).empty(); };
                if (allure::liste(e) == 1) enBloc = true;
                const bool sangle = porteA >= 0 && enBloc && !p.sangles.empty() && habit.e == e && (!habit.occupe() || costumeAPart == p.sangles) && quelleSangle(v, habit.veut) && quelleSangle(habit.veut, v);
                porteA = i, costumeFois = couvreFois = 0, costumeA = couvreA = 0, costumeManque.clear();
                if (sangle) costumeAPart = p.sangles;
                else costumeAPart.clear(), enBloc = false;
                if (p.sansLot) {  // les lots des mêmes pièces, sinon le plus courant : presque toutes ses affaires viennent du même
                    habit.lots = g_moi.lots;
                    const uint32_t courant = habit.lots.empty() ? 0 : habit.lots[0];
                    for (auto& q : v) {
                        const auto x = std::find(g_moi.pieces.begin(), g_moi.pieces.end(), q);
                        q.lot = x == g_moi.pieces.end() ? courant : x->lot;
                    }
                }
                g_moi.dusHabits = true;
                if (i == 0 && !sangle && P->memeJeu && p.tenue) habit.entiere(e, v, p.tenue);
                else habit.lancer(e, v);
                if (vh::pedBodySet) for (const VhCorps& c : p.corps) vh::pedBodySet(e, c.numero, c.valeur);
            }
            // Une tenue remise peut repartir : le jeu a rendu à Jason sa veste d'avant, sans le pantalon, 0,17 s après.
            if (!habit.occupe() && habit.manque <= 0 && GetTickCount64() > costumeA && costumeFois < 6) {
                costumeA = GetTickCount64() + 250;
                const std::vector<allure::Piece> porte = allure::pieces(e);
                const bool enTrop = allure::Habilleur::absentes(porte, habit.veut) > 0;  // c'est alors le jeu qui l'a rhabillé ; sinon, il charge peut-être encore le bloc
                if (!porte.empty() && allure::Habilleur::absentes(habit.veut, porte) && (enTrop || GetTickCount64() - blocA > 400)) {
                    costumeFois++;
                    std::vector<allure::Piece> s = allure::Habilleur::manquent(habit.veut, porte);
                    if (s == costumeManque && !enTrop) costumeAPart = s;
                    costumeManque = std::move(s);
                    if (journal) journal(L"tenue du clip perdue (" + std::to_wstring(allure::Habilleur::absentes(habit.veut, porte)) + L" pièces), remise n° " + std::to_wstring(costumeFois) + L" ; dernières : " + allure::g_dites);
                    habit.lancer(e, std::vector<allure::Piece>(habit.veut));
                }
            }
            if (!habit.occupe()) {
                if (const ULONGLONG m = GetTickCount64(); enMarche && couvreFois < 6 && dUnBloc() && m > couvreA && allure::liste(e) > 1) {
                    couvreA = m + 500, couvreFois++;
                    if (enUnBloc()) for (Acteur& a : acteurs) if (a.e == e) a.taches = -2;
                }
                return;
            }
            if (!habit.tic()) for (Acteur& a : acteurs) if (a.e == e) a.taches = -2;  // changer un vêtement emporte ses taches
            // Mises une à une, les pièces ne cachent pas toutes le corps qu'elles couvrent : la peau dépassait d'un short. D'un seul bloc, si, même
            // quand une pièce manque.
            // Une pièce perdue deux fois de suite n'y tient pas (la sangle d'une arme) : elle reste à part.
            if (!habit.occupe() && dUnBloc() && allure::liste(e) > 1 && enUnBloc()) for (Acteur& a : acteurs) if (a.e == e) a.taches = -2;
            if (!habit.occupe() && journal)
                journal(L"tenue du clip : " + std::to_wstring(p.tenues[size_t(i)].second.size()) + L" pièces, " + std::to_wstring(std::max(0, habit.manque)) + L" manquantes, " + std::to_wstring(habit.trop) + L" en trop, " + std::to_wstring(habit.inconnues) + L" inconnues (" + habit.dire() + L"), " + std::to_wstring(GetTickCount64() - habit.commence) + L" ms");
            return;
        }
    }
    void salir(Acteur& a, const Piste& p) {
        if (!a.cree || p.saletes.empty()) return;
        auto it = std::upper_bound(p.saletes.begin(), p.saletes.end(), tv, [](float x, const auto& c) { return x < c.first; });
        const int i = p.neuve || it == p.saletes.begin() ? 0 : int(it - p.saletes.begin()) - 1;  // gardée neuve : la saleté qu'elle avait au début
        const ULONGLONG m = GetTickCount64();
        if (a.salie == i && m - a.salieVue < 1000) return;
        a.salie = i, a.salieVue = m;
        const auto& s = p.saletes[size_t(i)].second;
        if (::rayures::Salete la_; ::rayures::lireSalete(a.e, la_) && la_.loin(s, 0.015f)) ::rayures::salir(a.e, s);
    }

    /// Ses phares, ses néons, ses clignotants : ceux de la prise, puis ce que l'on a réglé au montage.
    /// Les gyrophares, que la prise dit allumés ou non. Muets : leur sirène est déjà dans le son du clip.
    void tournoyer(Acteur& a, const Piste& p, int piste) {
        bool veut = false;
        if (const EtatVoiture* e = etatA(p.voitures)) veut = e->sirene;
        const bool sien = veut;
        {
            std::lock_guard<std::mutex> g(g_verrouFeux);
            if (const auto it = g_feux.find(piste); it != g_feux.end())
                for (const Reglage& r : it->second) { if (r.t > tv + 0.0005f) break; if (r.masque == feux::Gyrophares) veut = r.prise ? sien : r.valeur != 0; }
        }
        if (veut && a.cuite) veut = false;
        if (!veut && a.gyro <= 0) return void(a.gyro = 0);
        const ULONGLONG m = GetTickCount64();
        if (veut && a.gyro > 0 && a.cree && a.rampes < 12 && m - a.gyroVu >= 250 && feux::g_etat > 0 && feux::rampeEteinte(a.e)) return a.rampes++, a.gyroVu = m, void(feux::refaire(a.e));
        if (int(veut) == a.gyro && m - a.gyroVu < 500) return;
        a.gyroVu = m;
        if (int(veut) == a.gyro && vh::appel<bool>(jeu::IS_VEHICLE_SIREN_ON, a.e) == veut) return;
        if (veut) vh::appel(jeu::SET_VEHICLE_HAS_MUTED_SIRENS, a.e, true), vh::appel(jeu::SET_SIREN_WITH_NO_DRIVER, a.e, true);
        vh::appel(jeu::SET_VEHICLE_SIREN, a.e, veut), a.gyro = veut;
    }
    /// Le jeu fait clignoter tous les gyrophares d'après son horloge générale, en 32 temps qui durent 1 066,7 ms, sans regarder quand on les a allumés (mesuré le
    ///). Après un saut, l'horloge n'en était donc jamais au même point du cycle. On ne l'arrête, et l'on ne repart, que lorsqu'elle y est : un même
    /// instant du clip montre toujours les mêmes lampes. Vrai aussi quand il n'y en a aucun à l'image : rien n'attend.
    static constexpr double CYCLE_GYROS = 3200. / 3;
    bool aCaler = false;       // le temps du jeu a coulé sans le clip
    ULONGLONG calDe = 0;       // depuis quand on attend le bon point du cycle
    long cales = 0, calesPerdus = 0;
    double dephasage() const {
        const double d = std::fmod(double(vh::appel<int>(jeu::GET_GAME_TIMER)) - double(tv) * 1000, CYCLE_GYROS);
        return d < 0 ? d + CYCLE_GYROS : d;
    }
    bool gyrosCales() const {
        if (std::none_of(acteurs.begin(), acteurs.end(), [&](const Acteur& a) { return a.gyro > 0 && a.montre && a.piste >= 0 && d2(a.p, regard) < 200.f * 200.f; })) return true;
        const double d = dephasage();
        return d < 25 || d > CYCLE_GYROS - 10;
    }
    /// Vrai quand c'est le moment, ou quand on a assez attendu.
    bool caler(bool bon, ULONGLONG m) {
        if (!bon && !calDe) calDe = m;
        if (!bon && m - calDe < 1300) return false;
        (bon ? cales : calesPerdus)++, calDe = 0, aCaler = false;
        return true;
    }
    void allumer(Acteur& a, const Piste& p, int piste) {
        if (feux::g_etat <= 0) return;
        int veut = -1;
        if (!p.feux.empty()) {
            const auto it = std::upper_bound(p.feux.begin(), p.feux.end(), tv, [](float x, const auto& c) { return x < c.first; });
            veut = (it == p.feux.begin() ? it : it - 1)->second;
        } else if (a.cree && p.duJoueur) veut = 0;  // une prise d'avant la 1.28 n'en dit rien, et le jeu l'allumait une fois sur trois, au hasard
        const int sien = veut;  // -1 : la prise n'en dit rien, ce sont ceux que le véhicule avait
        {
            std::lock_guard<std::mutex> g(g_verrouFeux);
            if (const auto it = g_feux.find(piste); it != g_feux.end())
                for (const Reglage& r_ : it->second) {
                    if (r_.t > tv + 0.0005f) break;
                    if (r_.masque == feux::Gyrophares) continue;
                    if (veut < 0 && (veut = a.feux0 >= 0 ? a.feux0 : feux::lire(a.e)) < 0) return;
                    veut = (veut & ~r_.masque) | (r_.prise ? (sien >= 0 ? sien : a.feux0 >= 0 ? a.feux0 : veut) & r_.masque : r_.valeur);
                }
        }
        if (veut < 0 && (a.feux < 0 || (veut = a.feux0) < 0)) return;  // la prise n'en dit rien, et personne n'y a touché
        const ULONGLONG m = GetTickCount64();
        const bool manque = a.cree && a.feuxRefaits < 12 && (veut & ~feux::lire(a.e)) && a.feux >= 0;
        if (veut == a.feux && m - a.feuxVus < (manque ? 250 : 1000)) return;
        if (manque && veut == a.feux) a.feuxRefaits++, feux::refaire(a.e);
        if (a.feux0 < 0 && (a.feux0 = feux::lire(a.e)) < 0) return;
        if (feux::regler(a.e, veut)) a.feux = veut, a.feuxVus = m;
    }

    // ---- qui joue qui
    /// Combien ViceCut peut en créer : assez pour une rue pleine, sans jamais remplir les réserves du jeu (600 et 700).
    int plafond(int g) const { return plafonds[g]; }
    int plafonds[3]{80, 60, 140};
    ULONGLONG comptes = 0;
    void compterPlafonds() {
        if (GetTickCount64() - comptes < 500) return;
        comptes = GetTickCount64();
        plafonds[0] = std::clamp(520 - tous(0) + crees[0], 80, 380);
        plafonds[1] = std::clamp(660 - tous(1) + crees[1], 40, allege::pret() ? 440 : 240);
        // Les objets prennent ce que laissent les personnages et les véhicules : 154 places une fois les plus lointains rendus au jeu.
        if (const int f = listes::placesDeScript(); f >= 0) {
            int tenus = 0;
            for (const Acteur& a : acteurs) tenus += a.cree && a.e && !a.rendu && a.genre < 2;
            plafonds[2] = std::clamp(f + crees[2] - AISE - std::max(0, 154 - tenus), 30, 140);
        }
    }
    // Pourquoi il en manque, au pire moment de la relecture : pour le journal.
    struct Absents { int tous = 0, proches = 0, enVue = 0, plafond = 0, refuses = 0; } absents, pireAbsents;
    int rhabilles = 0;
    int refus = 0, sansModele = 0, revenus = 0, seules = 0;  // seules : copies restées sans leur original
    static constexpr int ESSAIS = 12;
    double coule = 0;           // ms pendant lesquelles le temps du jeu a coulé
    ULONGLONG couleVu = 0;
    long affames = 0;           // demandes perdues parce qu'il ne coulait plus
    /// Les pièces d'un passant, s'il est assez près pour qu'on le voie, et si la prise en dit assez.
    static bool habillable(const Piste& p) { return p.genre == prise::Ped && !p.joueur && !p.sansLot && !p.tenues.empty(); }
    std::vector<allure::Piece> porte(const Piste& p, float loin2) const {
        if (habillable(p) && (p.nomTenue || allure::connue(p.modele, p.tenues.front().second))) return p.tenues.front().second;  // de loin aussi : il ne se rhabillera pas en approchant
        if (file && absents.proches > 6 && !film::g_ouvert && !p.copie && loin2 > 12 * 12) return {};
        return habillable(p) && (p.copie || loin2 < 60 * 60) ? p.tenues.front().second : std::vector<allure::Piece>{};
    }
    static constexpr int VOITURES = 72;  // tenues et en cours : au-delà, le jeu perd les demandes sans le dire, malgré les 98 annoncées
    ULONGLONG plein[3]{}, arrive = 0, sautA = 0;  // pas de nouvelle demande avant ; le dernier arrivé ; le dernier saut
    int pleins[3]{};
    int oublies = 0;           // ceux que le jeu a retirés loin de l'image, et que l'on ne refait pas pour l'instant
    bool tempsArrete = false;  // le temps du jeu est arrêté
    int pourquoiMarche = 0;  // labo : ce qui garde le temps en marche, un bit par raison
    ULONGLONG avanceA = 0, pasA = 0;  // la dernière fois qu'il coulait pour la lecture ; la dernière image choisie à l'arrêt
    static constexpr float PRES = 70;  // en deçà, on attend toujours
    /// Le jeu garnit les rues de voitures garées, deux cents autour d'une prise en ville. ViceCut les cachait une à une, mais elles gardaient
    /// leurs places : autant qui manquait à celles du clip. Le temps de la relecture, il n'en met plus autour du trajet de la caméra.
    bool rueVide = false;
    Vec coin0{}, coin1{};
    void viderLaRue() {
        if (P->cams.empty()) return;
        // La vue libre, ou une caméra posée, peut s'en aller loin de ce trajet : la place vide s'étend jusqu'à elle.
        const bool hors = regard.x < coin0.x + 250 || regard.y < coin0.y + 250 || regard.x > coin1.x - 250 || regard.y > coin1.y - 250;
        if (rueVide && !hors) return;
        rendreLaRue();
        coin0 = coin1 = regard;
        for (const Camera& c : P->cams) {
            coin0.x = std::min(coin0.x, c.p[0]), coin0.y = std::min(coin0.y, c.p[1]), coin0.z = std::min(coin0.z, c.p[2]);
            coin1.x = std::max(coin1.x, c.p[0]), coin1.y = std::max(coin1.y, c.p[1]), coin1.z = std::max(coin1.z, c.p[2]);
        }
        coin0.x -= 500, coin0.y -= 500, coin0.z -= 200, coin1.x += 500, coin1.y += 500, coin1.z += 200;
        vh::appel(jeu::SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA, coin0, coin1, false, false), rueVide = true;
    }
    void rendreLaRue() {
        if (rueVide) vh::appel(jeu::SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA, coin0, coin1, true, false), rueVide = false;
    }
    /// Ce qu'est un modèle de véhicule, pour le jeu ; rien à conduire : une remorque, un bateau sur la sienne, un train.
    enum Sorte : uint8_t { Rien, Auto, DeuxRoues, Air };
    std::unordered_map<uint64_t, uint8_t> sortes;
    uint8_t sorte(uint64_t m) {
        const auto [it, neuf] = sortes.insert({m, Rien});
        if (!neuf) return it->second;
        const auto est = [&](uint64_t f) { return vh::appel<bool>(f, m); };
        if (vh::appel<int>(jeu::GET_VEHICLE_MODEL_NUMBER_OF_SEATS, m) < 1 || est(jeu::IS_THIS_MODEL_A_BOAT) || est(jeu::IS_THIS_MODEL_A_TRAIN)) return Rien;
        return it->second = est(jeu::IS_THIS_MODEL_A_HELI) || est(jeu::IS_THIS_MODEL_A_PLANE) ? Air : est(jeu::IS_THIS_MODEL_A_CAR) ? Auto : DeuxRoues;
    }
    /// Un deux-roues sans celui qui le monte : on attend qu'il soit là pour montrer les deux.
    bool sansPilote(const Piste& p) {
        if (p.conduite.empty() || sorte(p.modele) != DeuxRoues) return false;
        for (const Piste::Tour& x : p.conduite)
            if (tv >= x.de && tv < x.a) {
                const Piste& q = P->pistes[size_t(x.ped)];
                return vivante(q, tv) && !q.joueur && q.acteur < 0;
            }
        return false;
    }
    static constexpr int GARDE = 70, URGENCE = 35;  // places toujours laissées libres parmi les modèles détaillés
    int details_ = 0, detailsMax = 0, detailsPire = 0;
    /// Où la caméra sera dans deux secondes. À 180 km/h, le plus proche de maintenant est déjà derrière quand il arrive, et ceux de devant n'étaient pas prêts.
    Vec bientot{}, regardAvant{};
    /// Pendant un export : d'où l'on regardera après le prochain changement de plan, s'il vient dans les trois secondes. Ceux qu'il montrera viennent d'avance.
    Vec apresCoupe{};
    bool coupeProche = false;
    void prevoirCoupe() {
        coupeProche = false;
        if (!film::g_ouvert || planLa == -3) return;
        cameras::Vue v;
        const int ici = vueDuFilm(tv, v);
        for (float s = 0.5f; s < 3.1f && !coupeProche; s += 0.5f) {
            const float x = tv + s * std::max(0.2f, float(vitesse));
            if (x >= P->duree) break;
            if (vueDuFilm(x, v) != ici) apresCoupe = v.p, coupeProche = true;
        }
    }
    /// La caméra va vite (plus de 30 km/h) : habiller un passant pièce par pièce prend plus d'une seconde, et il est déjà passé. Il vient donc comme le jeu
    /// l'habille, et prend sa tenue si l'on ralentit. Un export attend tout le monde : lui n'en a pas besoin.
    bool file = false;
    float devantA = -1;
    void devancer() {
        const float dt = tv - devantA;
        if (!g_devancer || !avance() || dt < 0 || dt > 0.5f) bientot = regard, regardAvant = regard, devantA = tv, file = false;
        else if (dt > 0.08f) {
            const float k = std::min(2.f / dt, 150 / std::max(0.01f, std::sqrt(d2(regard, regardAvant))));
            bientot = {regard.x + (regard.x - regardAvant.x) * k, regard.y + (regard.y - regardAvant.y) * k, regard.z + (regard.z - regardAvant.z) * k, 0};
            if (std::sqrt(d2(regard, regardAvant)) > 90 * dt) bientot = regard;  // la caméra a changé de plan
            file = d2(regard, bientot) > (file ? 10 * 10 : 16 * 16);
            regardAvant = regard, devantA = tv;
        }
    }
    float presDe(const Vec& o, const Vec& bientot_) const { const float d = std::min(d2(o, regard), d2(o, bientot_)); return coupeProche ? std::min(d, d2(o, apresCoupe)) : d; }
    /// Ce qui passe en premier, et ce qui laisse sa place. Pendant un export, ceux que l'image montre d'abord : la réserve de vêtements du jeu (1300 pour toute la
    /// ville) allait aux plus proches, même dans le dos de la caméra, et des passants manquaient à 40 m en plein cadre.
    float loinDe(const Vec& o) const {
        const float d = presDe(o, bientot);
        return film::g_ouvert && d > 15 * 15 && !dansLeCadre(o) && !(coupeProche && d2(o, apresCoupe) < 80 * 80) ? d * 9 : d;
    }
    /// Noircir une épave, c'est la faire exploser en l'air pendant une demi-douzaine d'images. Tant que la voiture du clip s'en chargeait elle-même, elle manquait à
    /// l'écran pile à l'instant de l'explosion, puis revenait cassée d'un coup. Une seconde copie est donc noircie d'avance, hors de l'image, et
    /// prend sa place à cet instant. En revenant en arrière, la première est toujours là, entière.
    float mortDe(Piste& p) const {
        if (p.mort > -2) return p.mort;
        p.mort = -1;
        for (const auto& [quand, v] : p.voitures) if (carcasse(v)) { if (quand > p.debut + 0.3f) p.mort = quand; break; }
        return p.mort;
    }
    bool enEpave(const Piste& p) const { const EtatVoiture* v = etatA(p.voitures); return p.mort > 0 && tv >= p.mort && v && carcasse(*v); }
    bool epavePrete(const Piste& p) const { return p.epave >= 0 && acteurs[size_t(p.epave)].e && acteurs[size_t(p.epave)].cuite == 4; }
    /// Son épave la joue. La copie entière, cachée, rend alors sa place la première quand il en manque : l'épave disparaissait avec elle.
    bool relevee(const Piste& p) const { return epavePrete(p) && enEpave(p); }
    static constexpr int EPAVES = 4;
    int epavesLa = 0;
    void demanderEpaves() {
        if (P->tournage || film::g_route) return;
        int n = 0;
        for (const Piste& p : P->pistes) n += p.epave >= 0 || p.demandeeE;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (p.genre != prise::Voiture || p.voitures.empty() || p.cles.empty() || mortDe(p) < 0) continue;
            if (p.epave >= 0 && (t < p.mort - 40 || t > p.fin)) { const int k = std::exchange(p.epave, -1); oter(k), n--; }
            const bool sert = !p.ecartee && !p.neuve && vivante(p, t) && t > p.mort - 8 * std::max(1.f, float(vitesse)) && p.essaisE < 2;
            const int qui = p.acteur >= 0 ? p.acteur : p.doublure;
            if (sert && p.epave < 0 && !p.demandeeE && qui >= 0 && n < EPAVES && GetTickCount64() >= std::max(plein[prise::Voiture], p.retenter)) {
                Vec o, r;
                placeEn(p, p.mort, o, r);
                if (d2(o, regard) < 200 * 200) {
                    Demande d{session, int(i), acteurs[size_t(qui)].modele, p.genre, loinDuRegard(), r.z, 0};
                    d.doublure = d.epave = true, d.pieces = p.piecesA(p.mort), d.plaque = p.plaqueA(p.mort), d.plaqueInventee = p.plaqueInventee, d.quand = p.mort, d.version = p.version, d.graine = p.graine;
                    if (!acteurs[size_t(qui)].cree) d.comme = p.e;
                    crees[p.genre]++, n++, p.demandeeE = true, p.epaveDe = 0;
                    aFaire.push_back(std::move(d));
                }
            }
            // Attendue trop longtemps, elle ne viendra plus : la voiture du clip se noircit elle-même, comme avant.
            if (p.epaveVient && enEpave(p) && !epavePrete(p)) {
                if (!p.epaveDe) p.epaveDe = GetTickCount64();
                else if (GetTickCount64() - p.epaveDe > 10000) p.essaisE = 2;
            } else p.epaveDe = 0;
            p.epaveVient = p.essaisE < 2 && !p.neuve && (p.epave >= 0 || p.demandeeE);
        }
    }
    /// Derrière la caméra et bien au-dessus : là, rien ne se voit de ce qu'on y fait.
    Vec loinDuRegard() const {
        const float l = std::max(0.2f, std::sqrt(avantCam.x * avantCam.x + avantCam.y * avantCam.y));
        return {regard.x - avantCam.x / l * 60, regard.y - avantCam.y / l * 60, regard.z + 150, 0};
    }
    /// Celle qui attend son tour : cabossée et noircie comme elle le sera, puis gardée hors de l'image. À l'arrêt, le temps du jeu ne coule pas, et la suie non plus.
    void preparer(Acteur& a, Piste& p, int piste) {
        prendreEnMain(a), figer(a, true), taireChocs(a), montrer(a, true);
        a.utile = t;
        const bool presse = enEpave(p);
        if (!a.pose || a.p.z < regard.z + 100 || dansLeCadre(a.p) || d2(a.p, regard) > 420 * 420) {  // elle vient de jouer, ou la caméra a tourné
            Vec o, r;
            placeEn(p, p.mort, o, r), r.x = r.y = 0;
            poser(a, loinDuRegard(), r);
        } else {
            const Vec o = a.cuite == 1 || a.cuite == 2 ? Vec{a.p.x, a.p.y, a.sol, 0} : a.p;
            if (a.cuite == 1 || a.cuite == 2 || a.p.z > a.sol + 1) poser(a, {o.x, o.y, a.sol, 0}, a.r);
        }
        if (a.cuite != 1 && a.cuite != 2) a.sol = a.p.z;
        if (a.cuite == 4 && !presse) return;
        if (tempsArrete && !presse) { if (a.cuite) a.cuiteApres++; return; }
        const float garde = tv;
        const int attente_ = cuissons;
        if (!presse) tv = p.mort + 0.001f;
        abimer(a, p, piste), cuire(a, p), vitrer(a, p), rayer(a, p, piste), salir(a, p), donnerTole(a, p), portieres(a, p);
        tv = garde;
        if (!presse) cuissons = attente_; else if (a.cuite != 4) cuissons++;
        if (a.cuite == 4) epavesLa++, a.essaisTole = 0;  // hors de l'image, le jeu ne lui a peut-être pas donné sa tôle : elle la redemandera en scène
    }
    void demander() {
        LARGE_INTEGER ed;
        QueryPerformanceCounter(&ed);
        viderLaRue(), devancer(), prevoirCoupe();
        if (allege::details(details_, detailsMax)) {
            detailsPire = std::max(detailsPire, details_);
            if (details_ > detailsMax - URGENCE) place(prise::Voiture, 0);  // le jeu en a ajouté de son côté : le plus lointain s'en va
        } else detailsMax = 0;
        if (const int v = allure::pret() ? allure::placesDeVetements() : -1; v >= 0 && (g_vetementsAuPlus = std::min(g_vetementsAuPlus, v), v < allure::VETEMENTS_URGENCE))
            for (int k = 0; k < 3 && departs < 8 && place(prise::Ped, 0); k++) urgences++;
        for (Livree& l : livrees) {
            Piste& p = P->pistes[size_t(l.piste)];
            if (l.ok && l.manque > 0 && p.rattrape < RATTRAPAGES) p.incomplet = l.manque, p.rattrapeA = 0, rhabilles++;  // le jeu n'avait pas tout sous la main : on y reviendra
            (l.epave ? p.demandeeE : l.doublure ? p.demandeeD : p.demandee) = false;
            if (!l.neuf) {  // un acteur d'avant, habillé pour ce rôle
                if (auto it = parEntite.find(cle(l.e)); it != parEntite.end()) p.acteur = it->second, acteurs[size_t(it->second)].loge = false, acteurs[size_t(it->second)].vetir(aspect::etape(p.aspects, l.quand));
                p.aPart = l.aPart, separer(p, l.e), p.avantBloc.clear(), p.sorties.clear(), p.recouvre = 0;
                continue;
            }
            if (l.complet) {
                // Le jeu est plein. Redemander toutes les 0,4 s, c'était 130 refus par minute sans fin, et chacun prend une case d'un tableau
                // du jeu qui n'en rend pas : il plante quand elles sont prises (1494 refus à l'arrêt sur une rue de 621 véhicules).
                p.essaisE += l.epave, crees[l.genre]--, refus++, p.retenter = GetTickCount64() + 400;
                plein[l.genre] = GetTickCount64() + (500ull << std::min(++pleins[l.genre], 7));
                continue;
            }
            if (!l.ok) {
                // Le plus souvent, son modèle n'a pas eu le temps d'arriver : on y revient, de moins en moins vite.
                crees[l.genre]--, refus++, sansModele += !l.modeleLa;
                // À l'arrêt, le jeu ne crée plus personne : la demande se perd sans qu'il ait dit non. Comptée comme un refus, elle bannissait un conducteur après douze
                // arrêts, même devant la caméra, et sa voiture roulait seule.
                p.decoiffes += p.chapeauDe >= 0 && l.modeleLa && coule - p.couleDe > 500;
                if (!l.epave && !l.doublure && coule - p.couleDe < 4000) { affames++, p.retenter = GetTickCount64() + 300; continue; }
                (l.epave ? p.essaisE : l.doublure ? p.essaisD : p.essais)++;
                p.retenter = GetTickCount64() + (1500ull << std::min(p.essais, 4));
                continue;
            }
            revenus += !l.doublure && p.essais > 0;
            pleins[l.genre] = 0, arrive = GetTickCount64();
            const int k = acteurDe(l.e, l.genre, l.modele);
            (l.epave ? p.epave : l.doublure ? p.doublure : p.acteur) = k;
            if (!l.epave && !l.doublure) p.aPart = l.aPart, separer(p, l.e), p.avantBloc.clear(), p.sorties.clear(), p.recouvre = 0;
            if (P->tournage && l.genre == prise::Voiture) vh::appel(jeu::SET_VEHICLE_IS_CONSIDERED_BY_PLAYER, l.e, false);  // on ne monte pas dans une voiture du clip
            Acteur& a = acteurs[size_t(k)];
            a.horsPrise = a.intrus = false;  // livré en retard, il a pu passer pour un intrus
            a.entiere = p.chargeurDe && uint32_t(vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, l.e)) != uint32_t(l.modele);
            if (a.entiere) posesA = -1, a.seule.clear();
            a.cree = true, a.ne = GetTickCount64(), a.leger = false, a.doublure = l.doublure, a.montre = false, a.pose = false, a.utile = t, a.habits = l.piste, a.vetir(aspect::etape(p.aspects, l.quand)), a.epaveDe = l.epave ? l.piste : -1;
        }
        livrees.clear();
        recueillir();
        // Les demandes que personne n'a encore prises sont refaites à chaque passage, au plus pressé. Après un saut, ou à grande vitesse, la file restait
        // pleine de passants d'un endroit déjà quitté, qui attendaient une place pour leurs vêtements : plus personne n'arrivait (35 absents à moins de
        // 60 m, sans fin).
        std::erase_if(aFaire, [&](const Demande& d) {
            if (d.deja || d.mienne || d.doublure || d.session != session) return false;
            P->pistes[size_t(d.piste)].demandee = false, crees[d.genre]--;
            return true;
        });
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (!p.veutDoublure || p.doublure >= 0 || p.demandeeD || p.essaisD >= 2 || p.acteur < 0 || acteurs[size_t(p.acteur)].cree) continue;
            Demande d{session, int(i), acteurs[size_t(p.acteur)].modele, p.genre, vec(p.cles.front().p), p.cles.front().r[2], 0};
            d.p.z += 25;  // à l'écart du vrai, le temps de perdre ses chocs
            d.doublure = true, d.comme = p.e, d.pieces = p.piecesA(t), d.plaque = p.plaqueA(t), d.plaqueInventee = p.plaqueInventee, d.quand = t, d.version = p.version, d.graine = p.graine;
            crees[p.genre]++, p.demandeeD = true;
            aFaire.push_back(std::move(d));
        }
        demanderEpaves();
        chronoTic(41, ed);
        // Ce qui manque maintenant ou dans les quatre secondes, le plus près de la caméra d'abord.
        std::vector<std::pair<float, int>> m;
        manquent = la = attendus = attendusPres = attendusVus = enHabillage = 0;
        absents = {}, oublies = 0;
        std::erase_if(enTrop, [](const Entite& e) { return supprimer(e); });
        const ULONGLONG maintenant = GetTickCount64();
        for (const Piste& p : P->pistes)  // après un saut dans l'épave : la lecture attend celle que l'on prépare
            if (p.epaveVient && vivante(p, t) && enEpave(p) && !epavePrete(p)) attendus++, attendusPres++, attendusVus++;
        departager();
        vetementsRares = allure::pret() && allure::aLEtroit(vetementsRares ? 150 : 60);  // s'en souvenir un peu : sans ça, on ferait venir puis repartir les mêmes
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (p.ecartee || (p.orpheline && p.acteur < 0) || (p.attendArme && p.acteur < 0) || ((g_essai & 1) && !p.genre && !p.joueur) || ((g_essai & 2) && p.genre == 2)) continue;
            const bool ici = vivante(p, t);
            if (deguise(p, int(i), ici || (p.debut > t && p.debut < t + davance(p)))) {
                const int k = p.acteur;
                if (ici) for (Piste& q : P->pistes) if (q.acteur == k && !q.joueur && !vivante(q, t)) q.acteur = -1, q.retenter = std::max<ULONGLONG>(q.retenter, maintenant + 300);  // un rôle à venir la retiendrait
                p.acteur = -1, p.essais = 0, p.retenter = 0, p.oublie = false, deguises++;
            }
            if (p.acteur >= 0) {
                if (ici) la++;
                if (p.demandee) { enHabillage += p.enScene; continue; }
                // Créé au loin, le jeu l'a habillé au hasard : une autre tête à chaque lecture. De près, il reprend la sienne.
                if (!p.nu || !ici || (file && !film::g_ouvert) || aFaire.size() >= 2 * FIBRES || (allure::pret() && !(g_essai & 1024) && allure::aLEtroit(12))) continue;
                Acteur& q = acteurs[size_t(p.acteur)];
                Vec o, r;
                if (!q.cree || !q.e || q.loge || (placeA(p, o, r), d2(o, regard) >= 60 * 60) || (q.rendu && !reprendre(q))) continue;
                Demande x{session, int(i), q.modele, p.genre, q.p, 0, 0};
                x.deja = q.e, x.enScene = p.enScene = true, x.porte = p.tenues.front().second, x.nom = p.nomTenue, p.nu = false;
                q.loge = true, q.habits = int(i), p.demandee = true, enHabillage++, habilleA = maintenant;
                aFaire.push_back(std::move(x));
                continue;
            }
            if (!ici && !(p.debut > t && p.debut < t + davance(p))) continue;  // de l'avance : il a le temps de se charger
            if (ici && relevee(p)) { la++; continue; }
            Vec o = vec(p.cles.front().p), r;
            if (ici) placeA(p, o, r);
            const float loin2 = d2(o, regard);
            if (p.seul && loin2 > 90.f * 90) continue;
            if (p.invente) {  // on ne voit pas au travers d'un pare-brise de loin ; quelqu'un à moto, si
                const uint8_t s = sorte(P->pistes[size_t(p.porteur)].modele);
                if (!s) { p.ecartee = true; continue; }
                const float loupe = std::clamp(std::tan(champ / 2 / 57.29578f) / 0.466f, 0.3f, 1.f);  // une longue focale rapproche
                if (loin2 * loupe * loupe > (s == DeuxRoues ? 180.f * 180 : 80.f * 80) || loin2 > 250.f * 250) continue;
            }
            // Le jeu retire de lui-même ce qui est loin et hors de l'image. Le refaire aussitôt, c'était six voitures par seconde sans fin, même en pause
            // : il reviendra quand la caméra s'en approche ou le regarde, ou va le voir après une coupe.
            if (p.oublie) {
                if (ici && loin2 > 100 * 100 && !(coupeProche && d2(o, apresCoupe) < 150 * 150) && d2(o, bientot) > 100 * 100 && !dansLeCadre(o)) { oublies++; continue; }
                p.oublie = false, p.retenter = 0;
            }
            if (inutile(p, t)) continue;
            manquent += ici;
            if (ici && loin2 < 60 * 60) absents.proches++;
            if (ici && loin2 < 150 * 150) absents.enVue++;
            if (ici && p.essais) absents.refuses++;
            attendus += p.demandee, attendusPres += p.demandee && ici && loin2 < PRES * PRES, attendusVus += p.demandee && ici && (loin2 < PRES * PRES || dansLeCadre(o));
            if (p.demandee || p.essais >= ESSAIS) continue;
            if (maintenant < p.retenter || (p.essais && !charge && loin2 > 60 * 60)) continue;  // un refus au loin ne retarde pas le début
            m.push_back({loinDe(o) + (ici ? 0 : A_VENIR), int(i)});
        }
        std::sort(m.begin(), m.end());
        chronoTic(42, ed);
        soulager();
        if (!m.empty()) compterOccupes(), compterPlafonds(), laisserAller();
        // Les vêtements de ceux qui n'ont plus rien à jouer servent à ceux qui arrivent : les rendre d'avance, le jeu met quelques images à les reprendre.
        if (vetementsRares && !m.empty() && allure::aLEtroit(300)) for (int k = 0; k < 3 && departs < 4 && place(prise::Ped); k++) {}
        chronoTic(43, ed);
        alleger(), chronoTic(44, ed);
        // Ceux qui attendent un rôle, et ce qu'on a déjà cherché en vain : M va du plus proche au plus lointain, le suivant ne trouverait pas mieux.
        std::vector<int> oisifs;
        if (!m.empty()) for (size_t k = 0; k < acteurs.size() && k < occupes.size(); k++) if (acteurs[k].cree && !acteurs[k].doublure && !occupes[k]) oisifs.push_back(int(k));
        bool personne[3]{}, tousPres[3]{};
        const auto sansRole = [&](int g) { return !personne[g] && (place(g) || (personne[g] = true, false)); };
        epuise[0] = epuise[1] = epuise[2] = false;
        const auto plusLoin = [&](int g, float d) { return !tousPres[g] && (place(g, d) || (tousPres[g] = true, false)); };
        for (auto& [d, i] : m) {
            demandeur = i;
            deVue = dansLeCadre(vec(P->pistes[size_t(i)].cles.front().p));
            const bool ici_ = vivante(P->pistes[size_t(i)], t);
            if (ici_) { Vec o, r; placeA(P->pistes[size_t(i)], o, r), deVue = dansLeCadre(o); }
            const bool vu_ = ici_ && (d < PRES * PRES || deVue);
            if (aFaire.size() >= 2 * FIBRES) { attendus++, attendusPres += d < PRES * PRES, attendusVus += d < 150 * 150; break; }  // et d'autres derrière lui, que l'on n'a pas regardés
            Piste& p = P->pistes[size_t(i)];
            uint64_t modele = p.modele;
            if (P->version == 1) {
                auto it = modeles.find(uint32_t(modele));
                if (it == modeles.end()) { p.ecartee = true; continue; }  // clé entière inconnue
                modele = it->second;
            }
            // Un acteur que ViceCut a déjà créé, du même modèle et libre pour un moment : il change de rôle.
            const uint32_t tenue = p.genre == prise::Ped && P->memeJeu ? p.tenue : 0;
            const uint32_t arme = p.genre == prise::Ped && !p.joueur ? p.arme : p.genre == prise::Objet ? (p.lancee ? p.lancee : p.arme ? p.arme : p.chargeurDe) : 0;
            const bool habille = tenue || (arme && p.genre == prise::Ped) || !porte(p, d).empty() || (p.genre == prise::Voiture && !p.pieces.empty());
            int libre = -1;
            for (const int k : oisifs)
                if (acteurs[k].cree && !acteurs[k].doublure && acteurs[k].modele == modele && convient(acteurs[k], p) && !occupes[k] && (libre < 0 || acteurs[k].habits == i)) libre = int(k);
            if (libre >= 0) {
                Acteur& q = acteurs[size_t(libre)];
                occupes[size_t(libre)] = 1;
                if (!habille && q.habits != i) p.nu = habillable(p);
                if (q.entiere) posesA = -1;
                if (!habille && p.genre == prise::Voiture && q.habits != i) plaquer(q.e, p.plaqueA(t), p.graine), q.habits = i;
                if (!habille || q.habits == i) { p.acteur = libre; continue; }
                Demande x{session, i, modele, p.genre, q.p, 0, tenue};
                x.pieces = p.piecesA(t), x.plaque = p.plaqueA(t), x.quand = t, x.graine = p.graine, x.deja = q.e, x.arme = arme, x.monture = p.monture, x.rangee = p.armeRangee, x.porte = porte(p, d), x.nom = p.nomTenue, x.corps = p.copie ? p.corps : std::vector<VhCorps>{};
                reemplois += p.genre == prise::Voiture;
                q.loge = true, q.habits = i, p.demandee = true, p.enScene = false, p.nu = !tenue && x.porte.empty() && habillable(p), attendus++, attendusPres += d < PRES * PRES, attendusVus += vu_;
                aFaire.push_back(std::move(x));
                continue;
            }
            if (maintenant < plein[p.genre]) { absents.plafond++; continue; }
            // À l'arrêt, plus personne ne vient de loin : ils viendront à la lecture. Un camion sans sa remorque se voit de plus loin qu'un passant.
            if (tempsArrete && d > (p.genre == prise::Voiture ? 160.f * 160 : PRES * PRES)) continue;
            // Une demande que le jeu ne peut pas satisfaire n'est pas refusée : elle attend cinq secondes, puis se perd. Autant ne pas la faire.
            if (p.genre == prise::Voiture && places150 >= 0 && enVol[1] + 2 >= places150) { attendus++, attendusPres += d < PRES * PRES, attendusVus += vu_; continue; }
            if (p.genre < 2 && enVol[p.genre] >= libres_[p.genre]) { attendus++, attendusPres += d < PRES * PRES, attendusVus += vu_; continue; }
            if (crees[p.genre] >= plafond(p.genre) && !sansRole(p.genre) && !plusLoin(p.genre, d)) { absents.plafond += vivante(p, t); if (epuise[p.genre]) p.complet = maintenant; continue; }
            if (detailsMax && p.genre < 2 && details_ + enVol[0] + enVol[1] > detailsMax - GARDE && !plusLoin(p.genre, d)) { absents.plafond += vivante(p, t); if (epuise[p.genre]) p.complet = maintenant; continue; }
            // Plus de vêtements dans la réserve du jeu : celui-ci prend la place de quelqu'un qui n'a plus de rôle (après un saut, 130 en gardaient un millier et
            // la rue restait vide), ou d'un plus lointain, ou attend.
            if (p.genre == prise::Ped && allure::pret() && !(g_essai & 1024) && allure::aLEtroit(12 * (enVol[0] + 1)) && !(departs < 8 && sansRole(p.genre)) && !plusLoin(p.genre, d)) { absents.plafond += vivante(p, t); if (epuise[p.genre]) p.complet = maintenant; continue; }
            Vec o, r;
            placeA(p, o, r);
            crees[p.genre]++, enVol[p.genre]++, p.demandee = true, p.enScene = false, p.nu = !tenue && porte(p, d).empty() && habillable(p), attendus++, attendusPres += d < PRES * PRES, attendusVus += vu_;
            p.couleDe = coule;
            Demande x{session, i, modele, p.genre, o, r.z, tenue};
            if (const int chez = p.chapeauDe >= 0 ? p.chapeauDe : p.chapeauComme; chez >= 0 && P->pistes[size_t(chez)].tombes.size() && (p.chapeauDe >= 0 || ((P->memeJeu || habillable(P->pistes[size_t(chez)])) && !g_pasDeTete.count({session, p.modele})))) {
                const Piste& q = P->pistes[size_t(chez)];
                x.tete = q.modele, x.tenue = P->memeJeu ? q.tenue : 0, x.sansTete = p.chapeauDe < 0 || p.decoiffes > 2;
                if (habillable(q)) x.porte = q.tenues.front().second, x.nom = q.nomTenue;
            } else x.porte = porte(p, d), x.nom = p.nomTenue;
            x.pieces = p.piecesA(t), x.plaque = p.plaqueA(t), x.quand = t, x.version = p.version, x.graine = p.graine, x.arme = arme, x.chez = p.chez, x.canon = p.canon, x.monture = p.monture, x.chargeur = p.genre == prise::Objet && p.chargeurDe && !p.arme && !p.lancee, x.rangee = p.armeRangee, x.corps = p.copie ? p.corps : std::vector<VhCorps>{};
            aFaire.push_back(std::move(x));
        }
        chronoTic(45, ed);
        absents.tous = manquent;
        if (pret && !attente) {
            const int v = std::max(pireAbsents.enVue, absents.enVue);
            if (absents.tous > pireAbsents.tous) pireAbsents = absents;
            pireAbsents.enVue = v;
        }
    }
    /// Un acteur libre change de rôle, et l'ancien rôle garde son nom, pour un retour en arrière. Revenus tous deux au même instant, un seul était montré et l'autre
    /// restait absent pour de bon : des voitures roulaient seules, des policiers manquaient. Celui dont il porte les vêtements le garde, l'autre en
    /// redemande un.
    std::vector<int> proprietaires;
    int partages = 0;
    /// Revenu à ce rôle après en avoir joué un autre, il en a gardé la tenue ou les pièces : après un saut, une voiture de police avait l'équipement et la plaque d'une
    /// autre, et l'un de ses morceaux arrachés se changeait en fusil sur la route. Le rôle en redemande un, et celui-là, s'il est libre, se rhabille.
    int deguises = 0;
    bool deguise(Piste& p, int i, bool bientot_) {
        if (!bientot_ || p.acteur < 0 || size_t(p.acteur) >= acteurs.size() || p.joueur || p.demandee || p.nu || p.genre == prise::Objet) return false;
        Acteur& a = acteurs[size_t(p.acteur)];
        if (!a.cree || !a.e || a.loge || a.doublure || a.habits < 0 || a.habits == i || size_t(a.habits) >= P->pistes.size() || inutile(p, t)) return false;
        const Piste& q = P->pistes[size_t(a.habits)];
        const int joueur_ = proprietaires[size_t(p.acteur)];
        const bool autre = joueur_ >= 0 && joueur_ != i;  // à venir, et un autre rôle la joue en ce moment : elle garde son nom
        if (p.genre == prise::Voiture) {
            if (p.pieces.empty()) return !autre && (plaquer(a.e, p.plaqueA(t), p.graine), a.habits = i, false);  // la prise ne dit rien d'autre de lui
            const bool change = a.aspect >= 0 && size_t(a.aspect) < q.aspects.size();
            if (p.piecesA(t) != (change ? q.aspects[size_t(a.aspect)].pieces : q.pieces) || memcmp(p.plaqueA(t), change ? q.aspects[size_t(a.aspect)].plaque : q.plaque, 8)) return true;
            if (!autre) a.habits = i, a.vetir(aspect::etape(p.aspects, t));  // le double d'un morceau et sa voiture : la même
            return false;
        }
        if (P->memeJeu && p.tenue) return p.tenue != q.tenue;
        Vec o, r;
        placeA(p, o, r);
        if (!habillable(p) || (habillable(q) && p.tenues.front().second == q.tenues.front().second)) return false;
        return !porte(p, d2(o, regard)).empty() || (p.nu = vivante(p, t), false);  // trop loin pour l'habiller : il le sera en approchant, sans disparaître
    }
    void departager() {
        proprietaires.assign(acteurs.size(), -1);
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.acteur < 0 || size_t(p.acteur) >= acteurs.size() || p.joueur || (p.porteurArme >= 0 && !p.forgee) || !vivante(p, t)) continue;
            int& q = proprietaires[size_t(p.acteur)];
            if (q < 0) { q = int(i); continue; }
            const bool lui = acteurs[size_t(p.acteur)].habits == int(i);
            Piste& perd = P->pistes[lui ? size_t(q) : i];
            if (lui) q = int(i);
            perd.acteur = -1, perd.essais = 0, perd.retenter = 0, perd.oublie = false;
            if (!partages++ && journal) journal(L"deux rôles pour le même acteur (pistes " + std::to_wstring(q) + L" et " + std::to_wstring(&perd - P->pistes.data()) + L") : le second en redemande un");
        }
    }
    static bool porteDUneAutre(const Acteur& a) { return a.pisteAbimee >= 0 && degatsDUneAutre(a.degats, a.cuite, !a.brisees.empty()); }
    /// Un taxi ne peut pas devenir une berline ordinaire, ni l'inverse. Une prise qui ne dit rien veut la version de base.
    static bool convient(const Acteur& a, const Piste& p) {
        if (a.genre == prise::Voiture && a.cree && p.voitures.empty() && porteDUneAutre(a)) return false;
        if (a.genre == prise::Objet && !p.chargeurDe && a.cree && a.entiere) return false;  // elle montrerait toute l'arme
        if (a.brise && p.poses.empty()) return false;
        if (a.genre == prise::Objet && !p.monture.empty() && a.e) {
            const auto i = g_refaites.find(cleDe(a.e));
            if ((i == g_refaites.end() || i->second != p.monture) && !serre(LIBRES)) return false;
        } else if (float bout[3]; a.genre == prise::Objet && p.canon > 0 && a.e && !g_sansCanon.count(cleCanon(p.lancee ? p.lancee : p.arme, p.chez, p.canon)) && squelette::boutDuCanon(a.e, bout) && !canonJuste(bout, p.canon) && !serre(LIBRES)) return false;
        return (!a.brulure && a.cuite < 2) && (a.genre != prise::Voiture || (p.version ? a.version == p.version : !version::rare(a.version)));
    }
    /// Les acteurs arrivés en retard, que ViceHook n'attend plus ou n'a pas vus.
    void recueillir() {
        retardataires([&](uint64_t k) { return tireurTenu(k) || parEntite.count(k) || libres.count(k) || g_anciennes.count(k) || (g_donnee && cleDe(g_donnee) == k); }, [&](Attente& a, Entite e) {
            Demande d = a.d;
            if (d.session != session || d.mienne) return void(supprimer(e));
            Piste& p = P->pistes[size_t(d.piste)];
            bool& demandee = d.epave ? p.demandeeE : d.doublure ? p.demandeeD : p.demandee;
            if (!a.finie) {
                d.deja = e, d.neuf = true;
                aFaire.push_front(std::move(d));
            } else if (!demandee && (d.epave ? p.epave : d.doublure ? p.doublure : p.acteur) < 0) {
                crees[d.genre]++, demandee = true, d.deja = e, d.neuf = true;
                aFaire.push_front(std::move(d));
            } else {  // son rôle est pris : il attend le prochain
                const int k = acteurDe(e, d.genre, d.modele);
                crees[d.genre]++;
                Acteur& x = acteurs[size_t(k)];
                x.cree = true, x.ne = GetTickCount64(), x.pose = false, x.utile = t, x.montre = false;
                vh::appel(jeu::SET_ENTITY_VISIBLE, e, false);
            }
        });
    }
    std::vector<char> occupes;  // par acteur : il joue, ou jouera dans les cinq secondes
    /// Combien de secondes à l'avance on le fait venir. Quand les vêtements manquent, un passant attendu dans huit secondes ne prend pas la place d'un autre
    /// qu'on devrait déjà voir : au début d'un clip en ville, 58 manquaient à moins de 60 m.
    bool vetementsRares = false;
    float davance(const Piste& p) const { return (p.genre == prise::Ped && vetementsRares ? 2.f : 8.f) * std::max(1.f, float(vitesse)); }
    static constexpr float A_VENIR = 900;  // ce qui n'est attendu que tout à l'heure compte comme un peu plus loin (au carré)
    std::vector<float> promis;             // la distance, comptée ainsi, de l'objet que chacun attend de jouer
    void compterOccupes() {
        occupes.assign(acteurs.size(), 0);
        promis.assign(acteurs.size(), 1e18f);
        for (size_t k = 0; k < acteurs.size(); k++) occupes[k] = acteurs[k].doublure || acteurs[k].loge;
        for (const Piste& p : P->pistes)
            if (p.acteur >= 0 && (vivante(p, t) || (p.debut > t && p.debut < t + davance(p) + 1)) && !inutile(p, t)) {
                occupes[size_t(p.acteur)] = 1;
                if (p.debut > t && p.genre == prise::Objet) promis[size_t(p.acteur)] = std::min(promis[size_t(p.acteur)], loinDe(vec(p.cles.front().p)) + A_VENIR);
            }
        for (size_t k = 0; k < acteurs.size(); k++) if (acteurs[k].garde && !std::exchange(occupes[k], char(1))) direGarde(acteurs[k], L"libre pour un autre rôle");
    }
    /// Un témoin réagit à un coup de feu quelques instants après, et le jeu relit alors son auteur : allégé ou en train de partir, il faisait tomber le jeu
    /// (game+0x4EDB736), une seconde après un saut. Les derniers qui viennent de tirer, et leur véhicule, ne sont donc ni rendus, ni réemployés, ni supprimés.
    /// Compté à l'horloge du jeu : à l'arrêt, les témoins ne réagissent pas non plus. La durée est un choix, le délai du jeu n'est pas connu.
    static constexpr int REACTION = 8000;
    static constexpr size_t TIREURS = 16;
    int gardesDits = 0;
    static bool aTireIlYAPeu(const Acteur& a, int m) { return a.cree && a.e && a.genre == prise::Ped && a.tireA >= 0 && m >= a.tireA && m - a.tireA < REACTION; }
    void garderTireurs() {
        const int m = vh::appel<int>(jeu::GET_GAME_TIMER);
        std::vector<Acteur*> v;
        for (Acteur& a : acteurs) if (a.garde = false, aTireIlYAPeu(a, m)) v.push_back(&a);
        std::sort(v.begin(), v.end(), [](const Acteur* x, const Acteur* y) { return x->tireA > y->tireA; });
        if (v.size() > TIREURS) v.resize(TIREURS);
        for (Acteur* a : v) {
            a->garde = true;
            if (!a->allegeDit && !allure::complet(a->e)) {
                a->allegeDit = true;
                if (journal && gardesDits++ < 40) journal(L"tireur récent devenu incomplet alors qu'il était gardé");
            }
            if (a->auto_ >= 0) acteurs[size_t(a->auto_)].garde = true;
        }
    }
    void direGarde(Acteur& a, const wchar_t* quoi) {
        if (std::exchange(a.gardeDit, true) || !journal || gardesDits++ >= 40) return;
        journal(std::wstring(a.genre == prise::Ped ? L"tireur récent" : L"véhicule d'un tireur récent") + L" gardé, il allait être " + quoi);
    }
    /// Le jeu ne laisse à un script que 120 personnages et 98 véhicules. Quand on s'en approche, les plus loin de la caméra
    /// lui sont rendus : ils restent là, figés et conduits par la prise comme les autres, mais ne comptent plus. S'il en
    /// retire un, son rôle redevient libre et un autre vient le jouer un peu plus tard.
    ///
    /// ViceHook compte en parcourant tout le jeu, 25 ms à chaque fois : on ne le lui demande qu'au début, et après un refus
    /// tant que la lecture est arrêtée. La 1.7.1 le demandait à chaque passage : 10 images/s au lieu de 35.
    int rendus = 0, gardes = 0, partis = 0, vides = 0, permis_[2]{}, ailleurs[2]{}, refusVus = -1;
    ULONGLONG compteA = 0;
    int enVol[3]{}, libres_[2]{1000, 1000};  // créations en cours ; combien le jeu en permet encore à la fois
    void laisserAller() {
        int tenus[2]{};
        for (int g = 0; g < 3; g++) enVol[g] = crees[g];
        for (const Acteur& a : acteurs) if (a.cree && a.e) enVol[a.genre]--;
        if (!vh::scriptSpawnCount) return;
        for (const Acteur& a : acteurs) if (a.cree && a.e && !a.rendu && a.genre < 2) tenus[a.genre]++;
        if (refusVus < 0 || (refus != refusVus && !avance() && GetTickCount64() >= compteA)) {
            refusVus = refus, compteA = GetTickCount64() + 10000;
            for (int g = 0; g < 2; g++) {
                int n = 0;
                if (vh::scriptSpawnCount(g, &n, &permis_[g])) ailleurs[g] = std::max(0, n - tenus[g] - (g ? 0 : int(g_tireurs.size())));  // d'autres mods, ou des retardataires
            }
        }
        for (int g = 0; g < 2; g++) {
            const int n = tenus[g] + ailleurs[g] + (g ? 0 : int(g_tireurs.size())), permis = g == prise::Voiture ? std::min(permis_[g], VOITURES) : permis_[g];
            if (permis <= 0) continue;
            libres_[g] = std::max(3, permis - 1 - n);
            for (int trop = n - std::max(1, permis - FIBRES - 8); trop > 0; trop--) {
                Acteur* a = aLaisser(g, bientot);
                if (!a) break;
                laisser(*a), libres_[g]++;
            }
        }
    }
    /// Le jeu n'a presque plus de places pour les entités des scripts : les plus lointains lui sont rendus.
    ULONGLONG soulageA = 0;
    int serreAuPlus = 1 << 20;
    std::wstring quiEnPrend;  // à ce moment-là
    void compterPlaces(int f) {
        if (f >= serreAuPlus) return;
        serreAuPlus = f;
        int n[3]{}, debris_ = 0, attendent = 0;
        for (const Acteur& a : acteurs) if (a.cree && a.e && !a.rendu) n[a.genre]++;
        for (const Livree& l : livrees) attendent += l.e && l.neuf;
        auto aNous = [](const Entite& e) { return vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e) && vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, e); };
        for (const Entite& e : dansDebris) debris_ += aNous(e);
        const int trop = int(std::count_if(enTrop.begin(), enTrop.end(), aNous)), tireurs = int(g_tireurs.size());
        int copies = copiesJumeaux;
        for (const laisse::Fil& f : fils) for (const Entite& e : f.e) copies += bool(e);
        const int nous = n[0] + n[1] + n[2] + debris_ + attendent + trop + tireurs + copies;
        wchar_t t_[300];
        swprintf(t_, 300, L"à %.1f s : %d personnages, %d véhicules, %d objets, %d dans des débris, %d livrés, %d en cours, %d à retirer, %d tireurs, %d copies de la carte et laisses, %d au jeu ou à d'autres", double(t), n[0], n[1], n[2],
                 debris_, attendent, enAttente, trop, tireurs, copies, std::max(0, listes::placesPrises() - nous));
        quiEnPrend = t_;
    }
    void soulager() {
        const int f = listes::placesDeScript();
        if (f < 0) return;
        compterPlaces(f);
        if (!serre(AISE) || GetTickCount64() < soulageA) return;
        soulageA = GetTickCount64() + 200;  // la place se libère un peu après
        int tenus[2]{};
        for (const Acteur& a : acteurs) if (a.cree && a.e && !a.rendu && a.genre < 2) tenus[a.genre]++;
        const int num = listes::numerosLibres(), manque = std::max(AISE - (f - enAttente), num < 0 ? 0 : AISE + NUMEROS - (num - enAttente));
        for (int k = std::min(24, manque); k > 0; k--) {
            const int g = tenus[1] > tenus[0];
            Acteur* a = aLaisser(g, bientot);
            if (!a) a = aLaisser(!g, bientot);
            if (!a) break;
            tenus[a->genre]--, laisser(*a);
        }
    }
    /// Celui que l'on tient et qui est le plus loin des endroits où la caméra est, ou sera bientôt.
    Acteur* aLaisser(int g, const Vec& bientot) {
        Acteur *loin_ = nullptr, *garde_ = nullptr;
        float d = -1, dGarde = -1;
        for (Acteur& a : acteurs) {
            if (!a.cree || !a.e || a.rendu || a.doublure || a.loge || a.genre != g || fragiles.count(a.modele)) continue;
            // Rendu, le jeu le retire vite, même dans l'image à 150 m : pendant un export, ceux qu'elle ne montre pas partent les premiers.
            const float x = film::g_ouvert ? loinDe(a.p) : presDe(a.p, bientot);
            if (a.garde) { if (x > dGarde) dGarde = x, garde_ = &a; }
            else if (x > d) d = x, loin_ = &a;
        }
        if (garde_ && dGarde > d) direGarde(*garde_, L"rendu au jeu");
        return loin_;
    }
    /// Le rendre au jeu le dégèle dans l'appel même. Une remorque ainsi libre tombait dès que le temps coulait, et le jeu plantait sur le chargement qu'il en retirait.
    static void garderFige(const Acteur& a) { if (a.gele) vh::appel(jeu::FREEZE_ENTITY_POSITION, a.e, true); }
    void laisser(Acteur& a) {
        Entite x = a.e;  // la fonction efface la poignée qu'on lui passe
        vh::appel(a.genre ? jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED : jeu::SET_PED_AS_NO_LONGER_NEEDED, &x);
        garderFige(a);
        a.rendu = true, rendus++, gardes += population::mettre(a.e, population::Rediffusion);  // sinon le jeu le retire bientôt
    }
    bool reprendre(Acteur& a, bool presse = false) {
        if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e) || squelette::sansCorps(a.e)) return false;  // perdus() s'en occupe
        population::mettre(a.e, population::Passant);
        g_passees.insert(cle(a.e));
        if (prendre(a.e, L"reprise", presse)) return garderFige(a), rappeles++, a.rendu = false, true;
        population::mettre(a.e, population::Rediffusion);
        return false;
    }
    /// Un véhicule rendu au jeu passe pour de la circulation lointaine : il garde sa version allégée jusqu'à 25 m de la caméra, et on
    /// le voit en gros morceaux gris. La prise dit où ira la caméra : ceux dont elle s'approche sont repris un peu avant, et de plus
    /// lointains rendus à leur place (un trajet en ville : 45 des 48 véhicules allégés vus de près étaient rendus).
    int rappeles = 0, attentes = 0;
    ULONGLONG echangeA = 0;
    void echanger() {
        const ULONGLONG m = GetTickCount64();
        if (permis_[1] <= 0 || m < echangeA || P->cams.empty()) return;
        echangeA = m + 150;
        const Vec bientot = regardDans(2.5f);
        auto d = [&](const Acteur& a) { return std::sqrt(presDe(a.p, bientot)); };
        int tenus = ailleurs[1] + std::max(0, crees[1]);
        std::vector<std::pair<float, Acteur*>> v;
        for (Acteur& a : acteurs) {
            if (!a.cree || !a.e || a.genre != prise::Voiture) continue;
            if (a.rendu) tenus--;  // compté dans crees
            if (a.rendu && !a.loge && a.piste >= 0) if (const float x = d(a); x < 90) v.push_back({x, &a});
        }
        std::sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.first < y.first; });
        // La même limite que laisserAller : avec une autre, l'un reprenait ce que l'autre rendait, vingt fois par seconde.
        const int limite = std::max(1, std::min(permis_[1], VOITURES) - FIBRES - 8);
        for (size_t i = 0; i < std::min<size_t>(v.size(), 4); i++) {
            const bool juste = serre(AISE + 8);  // un peu plus que soulager, qui le rendrait aussitôt : un contre un seulement
            if (serre(LIBRES) || (detailsMax && details_ > detailsMax - GARDE)) break;
            Acteur* q = tenus >= limite || juste ? aLaisser(1, bientot) : nullptr;
            if ((tenus >= limite || juste) && (!q || d(*q) < v[i].first + 25)) break;  // personne de nettement plus loin
            if (!reprendre(*v[i].second)) continue;
            if (q) laisser(*q); else tenus++;
        }
    }
    /// Garde de la place dans la réserve du jeu qui n'en a que 150 : les voitures les plus loin de la caméra, et de là où elle sera dans
    /// deux secondes et demie, rendent la leur ; celles dont elle s'approche la retrouvent.
    int places150 = -1, alleges = 0, retablis = 0;
    ULONGLONG allegeA = 0;
    static constexpr int AISANCE150 = 45;
    static constexpr float LOIN150 = 70, PRES150 = 55;
    void alleger() {
        places150 = allege::libres();
        const ULONGLONG m = GetTickCount64();
        if (places150 < 0 || m < allegeA || P->cams.empty() || (g_essai & 8)) return;
        allegeA = m + 100;
        const Vec bientot = regardDans(2.5f);
        std::vector<std::pair<float, Acteur*>> loin_, pres;
        for (Acteur& a : acteurs) {
            if (!a.cree || !a.e || a.genre != prise::Voiture || a.loge || a.doublure) continue;
            const float d = std::sqrt(presDe(a.p, bientot));
            if (a.leger ? d < PRES150 : d > LOIN150) (a.leger ? pres : loin_).push_back({d, &a});
        }
        auto ordre = [](auto& x, auto& y) { return x.first < y.first; };
        std::sort(loin_.begin(), loin_.end(), ordre), std::sort(pres.begin(), pres.end(), ordre);
        for (int k = AISANCE150 - places150; k > 0 && !loin_.empty(); loin_.pop_back())
            if (Acteur& a = *loin_.back().second; allege::retirer(a.e)) a.leger = true, alleges++, k--;
        for (size_t i = 0; i < std::min<size_t>(pres.size(), 8); i++)
            if (Acteur& a = *pres[i].second; allege::remettre(a.e)) a.leger = false, retablis++;
        places150 = allege::libres();
    }
    /// Fait de la place : l'acteur créé qui sert depuis le plus longtemps à rien s'en va.
    int departs = 0;  // depuis le début de ce passage
    bool retenu(const Acteur& a) const { return a.garde || (a.brise && GetTickCount64() - a.brise < 1500) || ((g_essai & 32) && GetTickCount64() - a.ne < 1500); }
    bool place(int g) {
        if ((g_essai & 64) || ((g_essai & 16) && departs >= 2)) return false;
        int v = -1;
        for (size_t k = 0; k < acteurs.size(); k++) {
            const Acteur& a = acteurs[k];
            if (a.cree && a.e && a.genre == g && !occupes[k] && !retenu(a) && (v < 0 || std::fabs(a.utile - t) > std::fabs(acteurs[size_t(v)].utile - t))) v = int(k);
        }
        if (v >= 0) oter(v);
        return v >= 0;
    }
    std::vector<Entite> enTrop;  // ôtés, mais le jeu ne nous les a pas encore laissés
    void mettreDeCote(Acteur& a) {
        if (a.genre == prise::Ped && refuse(a.e)) lever(a);
        ecarter(a.e, a.genre);
    }
    void oter(int v) {
        Acteur& a = acteurs[size_t(v)];
        for (Piste& p : P->pistes) if (p.acteur == v) p.acteur = -1;
        parEntite.erase(cle(a.e));
        if (a.garde && a.genre == prise::Ped) lever(a), cacherTireur(a.e, a.tireA + REACTION);  // un autre joue son rôle, lui attend caché (garderTireurs)
        else if (!supprimer(a.e)) mettreDeCote(a), enTrop.push_back(a.e);
        a.e = {}, a.cree = a.garde = false, a.tireA = -1, occupes[size_t(v)] = 1;
        crees[a.genre]--, departs++, g_otes++;
    }

    /// Toutes les places jouent, et il en manque un à cette distance (au carré) : le plus lointain lui laisse la sienne, s'il est
    /// nettement plus loin. Sans ça, après un saut de 20 s et retour, des voitures à 300 m gardaient la place d'une camionnette à 17 m.
    int cedes = 0, demandeur = -1;
    struct Cession { int pour = -1, de = -1; float pres = 0, loin = 0; ULONGLONG quand = 0; } cessions[32];  // labo : qui a pris la place de qui
    ULONGLONG cedeA = 0;
    /// EPUISE : personne n'était plus loin. DEVUE : celui qui demande est dans l'image ; pendant un export les autres ne chassent personne, sinon chaque renvoyé
    /// en renvoie un autre à son retour, sans fin (300 en une minute).
    bool epuise[3]{}, deVue = true;
    bool place(int g, float loin2) {
        const ULONGLONG m = GetTickCount64();
        if (film::g_ouvert && !deVue && loin2 > 15 * 15) return epuise[g] = true, false;
        if (m < cedeA || (g_essai & 64) || ((g_essai & 16) && departs >= 2)) return false;
        int v = -1;
        // Un objet ne coûte presque rien à refaire : une montre par terre à 14 m attendait qu'un carton à 34 m s'en aille.
        float d = std::sqrt(loin2) + (g == prise::Objet ? 8 : film::g_ouvert ? 25 : 60);
        d *= d;
        // Il manque tout près, et d'autres attendent hors de l'image un rôle à venir : ils laissent leur place, et seront redemandés à temps. Un objet ne la laisse
        // qu'à plus proche que lui, d'après la même mesure que lorsqu'il la redemandera : sinon ceux d'à présent et ceux de tout à l'heure se chassaient les uns les
        // autres sans fin. Des plots clignotaient, et le temps coulait encore dix secondes après chaque saut.
        if (loin2 < 60 * 60)
            for (size_t k = 0; k < acteurs.size(); k++) {
                const Acteur& a = acteurs[k];
                if (a.cree && a.e && a.genre == g && a.piste < 0 && !a.loge && !a.doublure && !retenu(a) && m - a.ne > 400 && (g != prise::Objet || k >= promis.size() || promis[k] > d) && (v < 0 || std::fabs(a.utile - t) > std::fabs(acteurs[size_t(v)].utile - t))) v = int(k);
            }
        if (v >= 0) return oter(v), true;
        for (size_t k = 0; k < acteurs.size(); k++) {
            const Acteur& a = acteurs[k];
            if (!a.cree || !a.e || a.genre != g || a.doublure || a.loge || a.piste < 0 || retenu(a)) continue;
            const Piste& q = P->pistes[size_t(a.piste)];
            if (q.joueur || q.doublure >= 0 || q.acteur != int(k)) continue;
            if (const float x = loinDe(a.p); x > d) d = x, v = int(k);
        }
        if (v < 0) return epuise[g] = true, false;
        P->pistes[size_t(acteurs[size_t(v)].piste)].retenter = m + 3000, P->pistes[size_t(acteurs[size_t(v)].piste)].parti = 'c';
        for (Acteur& b : acteurs) if (b.auto_ == v) b.auto_ = -2;  // à rasseoir dans le suivant
        cessions[size_t(cedes) % 32] = {demandeur, acteurs[size_t(v)].piste, std::sqrt(loin2), std::sqrt(loinDe(acteurs[size_t(v)].p)), m};
        oter(v), cedes++, cedeA = m + (film::g_ouvert ? 150 : 30);  // le jeu met quelques images à reprendre ses vêtements : sans attendre, on en renvoyait dix pour un
        return true;
    }

    /// Le jeu retire parfois un figurant : son rôle redevient libre, un autre viendra le jouer.
    /// L'image le montre-t-elle, ou presque ? Large : la caméra peut tourner.
    bool dansLeCadre(const Vec& o) const {
        const silhouette::Camera c(regard, sens, champ);
        const silhouette::P3 v = c.voir({o.x, o.y, o.z});
        return v.y > 0 && std::fabs(v.x) * c.zoom < 2.2f * v.y + 6;
    }
    /// Ce qu'il manque aux passants qui jouent déjà. Une rue entière qui s'habille d'un coup demande plus vite que le jeu ne charge : l'habillage renonçait au
    /// bout de cinq secondes, et ils restaient sans torse, sans sac ou sans cheveux jusqu'à la fin (243 pièces manquaient à 71 passants, il n'en
    /// manquait plus que 19 après les avoir seulement redemandées). Seul ce qui manque est ajouté : rien de ce qu'il porte ne clignote.
    /// Ce qu'il a en plus, le jeu le lui a donné après sa naissance (un sac, un accessoire), comme pendant la prise, qui ne note que sa première tenue. Le retirer
    /// ne servait à rien : le jeu le remettait aussitôt, et ce sac clignotait pendant tout un export.
    static constexpr int RATTRAPAGES = 6, JAMAIS = 40;
    struct Rattrapage {
        int piste = -1;
        Entite e;
        allure::Habilleur h;
        std::vector<allure::Piece> manquaient;
        ~Rattrapage() { h.fini(); }
    };
    std::list<Rattrapage> rattrapages;
    size_t rondeHabits = 0;
    int rattrapes = 0, rattrapesPieces = 0;
    static bool reposer(Piste& p, allure::Habilleur& h, ULONGLONG m, bool important) {
        std::vector<allure::Piece> avant = allure::pieces(h.e);
        if (!h.couvrir(important)) return false;
        return p.avantBloc = std::move(avant), p.blocA = m, true;
    }
    size_t rondeAspects = 0;
    int aspectsRepris = 0, aspectsChanges = 0, reemplois = 0;  // … et les véhicules qui ont changé de rôle
    /// Le jeu lui a vraiment ôté des morceaux : ce qui lui manque ne manque plus. Quand la prise a gardé ceux qui volent, sa copie les porte toujours (casser).
    bool entamee(const Piste& p) const {
        if (p.neuve) return false;
        if (p.mort >= 0 && tv >= p.mort) return true;
        const EtatVoiture* v = p.arraches.empty() ? etatA(p.voitures) : nullptr;
        return v && v->portes;
    }
    /// L'export l'attend : une peinture qui change à l'image se verrait.
    bool aspectEnRoute(const Acteur& a) const {
        return a.genre == prise::Voiture && a.cree && !a.aspectBon && !a.rendu && !a.cuite && a.aspectFois + a.aspectMuet < 3 && a.habits >= 0 && !P->pistes[size_t(a.habits)].pieces.empty() && !(g_essai & 4);
    }
    /// Chaque véhicule a-t-il toujours les pièces de la prise ? Le jeu les dit là dès qu'on les demande, montées ou pas : on y revient donc un peu après.
    void tenirAspects() {
        if (g_essai & 4) return;
        const ULONGLONG m = GetTickCount64();
        for (size_t n = 0, lus = 0; n < acteurs.size() && n < 64 && lus < 2; n++) {
            const size_t i = rondeAspects++ % acteurs.size();
            Acteur& a = acteurs[i];
            if (a.genre != prise::Voiture || !a.cree || !a.e || a.loge || a.rendu || a.cuite || a.habits < 0) continue;
            const Piste& p = P->pistes[size_t(a.habits)];
            const bool epave = p.epave == int(i);
            if (p.pieces.empty() || (!epave && p.acteur != int(i) && p.doublure != int(i))) continue;
            const float quand = epave ? p.mort : tv;
            const int x = aspect::etape(p.aspects, quand);
            if (a.aspect != x) {
                if (a.aspectMuet && m < a.aspectA) continue;
                const float de = a.aspect < 0 ? -1e9f : p.aspects[size_t(a.aspect)].t;
                if (const char* q = p.plaqueA(quand); memcmp(q, p.plaqueA(de), 8)) plaquer(a.e, q, p.graine);
                lus++;
                if (ajuster(a.e, p.piecesA(quand), &p.piecesA(de)) < 0) { a.aspectMuet++, a.aspectA = m + 300; continue; }
                a.vetir(x), aspectsChanges++;
                continue;
            }
            if (m < a.aspectA || a.aspectTotal >= 12) continue;
            lus++;
            // Celle d'une voiture de police ou d'un taxi, le jeu la réécrit d'après sa graine : la reposer ne sert à rien.
            if (char lue[16]; a.plaqueFois < 3 && !graine::deService(p.plaqueA(quand)) && listes::plaque(a.e, lue) && aspect::lisible(lue) && memcmp(lue, p.plaqueA(quand), 8)) a.plaqueFois++, plaquer(a.e, p.plaqueA(quand), p.graine);
            if (!epave && entamee(p)) { a.aspectBon = true, a.aspectA = m + 2000; continue; }
            const int reste = ajuster(a.e, p.piecesA(quand), nullptr, a.aspectFois >= 2);
            if (!reste) { a.aspectBon = true, a.aspectFois = a.aspectMuet = 0, a.aspectA = m + 8000; continue; }
            if (reste < 0) { a.aspectA = m + (a.aspectMuet < 4 ? 700ull << a.aspectMuet++ : 8000ull); continue; }
            a.aspectTotal++, a.aspectMuet = 0, aspectsRepris += !a.aspectFois, a.aspectA = m + (a.aspectFois < 4 ? 700ull << a.aspectFois++ : 8000ull);
        }
    }
    std::string direAspects(bool tous) const {  // labo
        std::string r;
        int n = 0, manquent = 0, faux = 0;
        for (size_t i = 0; i < acteurs.size(); i++) {
            const Acteur& a = acteurs[i];
            if (a.genre != prise::Voiture || !a.cree || !a.e || a.rendu || a.habits < 0) continue;
            const Piste& p = P->pistes[size_t(a.habits)];
            if (p.acteur != int(i) && p.doublure != int(i)) continue;
            uint32_t t[256];
            const aspect::Pieces la(t, t + std::clamp(vh::getVehicleParts(a.e, t, 256), 0, 256));
            aspect::Pieces moins = aspect::difference(p.piecesA(tv), la), plus = aspect::difference(la, p.piecesA(tv));
            std::erase_if(moins, suspectes::est), std::erase_if(plus, suspectes::est);
            char texte[16]{};
            listes::plaque(a.e, texte);
            const bool autre = memcmp(texte, p.plaqueA(tv), 8) != 0;
            n++, manquent += !moins.empty(), faux += autre;
            if (!tous && moins.empty() && plus.empty() && !autre && a.aspectBon) continue;
            char u[160];
            snprintf(u, sizeof u, " | piste %d %llu:%llu modele %llx etape %d fois %d %d bon %d entamee %d plaque [%s] [%.8s] manque", a.habits, (unsigned long long)a.e.a, (unsigned long long)a.e.b, (unsigned long long)a.modele, a.aspect, a.aspectFois, a.aspectTotal, a.aspectBon, entamee(p), texte, p.plaqueA(tv));
            r += u;
            for (uint32_t x : moins) snprintf(u, sizeof u, " %x", x), r += u;
            r += " en trop";
            for (uint32_t x : plus) snprintf(u, sizeof u, " %x", x), r += u;
        }
        return std::to_string(n) + " vehicules, " + std::to_string(manquent) + " incomplets, " + std::to_string(faux) + " autres plaques, " + std::to_string(aspectsRepris) + " repris, " + std::to_string(aspectsChanges) + " changes, " + std::to_string(reemplois) + " reemployes, " + std::to_string(aspect::g_places.size()) + " places connues" + r;
    }
    void rattraper() {
        if (!allure::pret() || (g_essai & 1024) || acteurs.empty()) return;
        const ULONGLONG m = GetTickCount64();
        if (images % 16 == 0) allure::rendrePortees(false);
        for (auto x = rattrapages.begin(); x != rattrapages.end();) {
            Piste& p = P->pistes[size_t(x->piste)];
            const bool bon = p.acteur >= 0 && acteurs[size_t(p.acteur)].e == x->e && !p.demandee;
            if (bon && x->h.tic()) { ++x; continue; }
            if (bon && !allure::Habilleur::manquent(x->manquaient, p.aPart).empty()) reposer(p, x->h, m, p.copie || p.tenues.front().second.size() >= size_t(allure::LISTE));  // remise à part, une pièce ne cache pas le corps
            if (bon) {
                const int reste = allure::Habilleur::absentes(x->h.veut, allure::pieces(x->e));
                rattrapes++, rattrapesPieces += std::max(0, p.incomplet - reste), acteurs[size_t(p.acteur)].taches = -2;  // un vêtement ajouté emporte ses taches
                if (reste && reste <= x->h.inconnues) p.rattrape = JAMAIS;  // celles-là, le jeu ne les connaît pas
                p.incomplet = p.rattrape < RATTRAPAGES ? reste : 0, p.rattrapeA = m + (300ull << std::min(p.rattrape, 5));
            }
            x = rattrapages.erase(x);
        }
        for (int k = 0; k < 12 && rattrapages.size() < 10; k++) {
            const size_t i = rondeHabits++ % acteurs.size();
            const Acteur& a = acteurs[i];
            if (!a.cree || !a.e || a.genre != prise::Ped || a.loge || a.doublure || a.piste < 0) continue;
            Piste& p = P->pistes[size_t(a.piste)];
            if (p.acteur != int(i) || p.demandee || p.nu || a.nuTete || m < p.rattrapeA || !habillable(p) || d2(a.p, regard) > 60 * 60) continue;
            if (std::any_of(rattrapages.begin(), rattrapages.end(), [&](const Rattrapage& r) { return r.piste == a.piste; })) continue;
            const std::vector<allure::Piece> t = allure::pieces(a.e);
            if (t.empty() && !allure::corps(a.e)) continue;
            p.rattrapeA = m + 1500, p.incomplet = allure::Habilleur::absentes(tenueA(p, tv), t);
            if (!p.avantBloc.empty()) {
                std::vector<allure::Piece> s = allure::Habilleur::manquent(p.avantBloc, t);
                if (!s.empty() && m - p.blocA < 1500) { p.rattrapeA = m + 200; continue; }  // il les charge peut-être encore
                if (!s.empty() && s == p.sorties) p.aPart = s, separer(p, a.e);
                p.sorties = std::move(s), p.avantBloc.clear();
            }
            if (!p.incomplet) {  // rien ne manque, mais une pièce a été mise à part : le corps se voit au travers
                if (p.copie && p.recouvre < RATTRAPAGES && p.aPart.empty() && allure::liste(a.e) > 1) {
                    p.recouvre++;
                    allure::Habilleur h;
                    h.e = a.e, h.presse = true;
                    if (reposer(p, h, m, true)) acteurs[i].taches = -2, p.rattrapeA = m + 300;
                }
                continue;
            }
            const int manque = p.incomplet;
            if (p.rattrape >= RATTRAPAGES) p.incomplet = 0;  // l'export ne l'attend plus, mais on lui en redemande encore de temps en temps
            if (p.rattrape >= JAMAIS) continue;
            if (allure::aLEtroit(manque)) { p.rattrapeA = m + 300; continue; }
            p.rattrape++;
            Rattrapage& r = rattrapages.emplace_back();
            r.manquaient = allure::Habilleur::manquent(tenueA(p, tv), t);
            r.piste = a.piste, r.e = a.e, r.h.presse = r.h.garde = true, r.h.lancer(a.e, tenueA(p, tv));
        }
    }
    /// Pendant un export : combien de ceux que l'image montre ne sont pas encore là, ou pas encore visibles, ou pas encore dans leurs vêtements. Le film les
    /// attend tant que ça avance : quand plus rien ne bouge depuis 2,5 s, ce que le jeu ne donne pas ne viendra pas, et la vidéo continue sans. Au début d'un
    /// plan, vingt secondes au plus ; en cours de plan, six, car ce que le jeu anime lui-même (fumée, foule) vit pendant ce temps.
    int guettes = 0, lasses = 0, guettesPire = 0, urgences = 0;  // URGENCES : renvoyés parce que la réserve de vêtements allait manquer
    ULONGLONG planDe = 0, attenteDe = 0, bouge = 0, attenteTotale = 0, guetteA = 0;
    Vec regardGuette{};
    float credit = 20;
    long decidees = 0;
    void guetter(ULONGLONG m) {
        if (!film::g_ouvert || P->tournage) { guettes = lasses = 0, planDe = attenteDe = attenteTotale = 0; return; }
        if (!planDe || d2(regard, regardGuette) > 8 * 8 || !film::g_decidees) planDe = !planDe || film::g_decidees ? m : planDe;
        regardGuette = regard;
        const bool tient = !film::g_route;  // pendant la mise en route, rien n'est filmé : on ne s'arrête pas encore
        // Le temps qu'il reste à attendre : vingt secondes par plan, et quatre par seconde de vidéo.
        if (tient && attenteDe && guetteA) credit -= float(m - guetteA) / 1000;
        if (planDe == m) credit = 20;
        credit = std::min(20.f, credit + float(film::g_decidees - decidees) * 4 / float(std::max(1.0, film::g_r.ips))), decidees = film::g_decidees;
        const bool patience = tient && attenteDe && ((m - bouge > 2500) || credit <= 0 || m - attenteDe > (attenteDe < planDe + 1500 ? 20000u : 6000u));
        const float loupe = std::tan(champ / 2 / 57.29578f) / 0.466f;  // une longue focale rapproche
        int n = 0;
        for (Piste& p : P->pistes) {
            if (p.ecartee || (p.orpheline && p.acteur < 0) || (p.attendArme && p.acteur < 0) || p.essais >= ESSAIS || !vivante(p, tv) || (p.acteur < 0 && inutile(p, tv))) { p.guette = 0, p.manque = 0, p.lasse = false; continue; }
            Vec o, r;
            placeA(p, o, r);
            const float d = std::sqrt(d2(o, regard)), vue = d * loupe;
            char manque = 0;  // a : absent, d : demandé, n : nu, v : il lui manque des vêtements, p : ses pièces ne sont pas encore vérifiées, f : en fondu, r : pas prêt à être dessiné, c : pas encore cassé
            if (vue < (p.genre == prise::Voiture ? 220.f : p.genre == prise::Ped ? 110.f : 40.f) && (d < 12 || dansLeCadre(o)) && !(p.invente && vue > 60)) {
                const int k = p.joue;
                if (p.acteur < 0 && p.doublure < 0 && !relevee(p)) manque = p.demandee ? 'd' : p.complet && m - p.complet < 1000 ? 0 : 'a';
                else if (p.demandee && p.enScene) manque = vue < 55 ? 'h' : 0;
                else if (k >= 0) {
                    const Acteur& a = acteurs[size_t(k)];
                    if (p.nu && a.cree && vue < 55 && habillable(p)) manque = 'n';
                    else if (a.cree && vue < 55 && p.incomplet > 0) manque = 'v';
                    else if (vue < 90 && a.habits == int(&p - P->pistes.data()) && aspectEnRoute(a)) manque = 'p';
                    else if (a.cree && a.montre && a.genre != prise::Objet && tv - p.debut > 1) {  // celui qui naît dans la scène garde son fondu
                        const ULONGLONG de = std::max(a.ne, a.montreA);
                        manque = (a.vuDe != de ? m - de < 6000 : m - a.vuA < 500) ? 'f' : 0;
                    }
                    if (!manque && a.cree && a.genre == prise::Objet && !p.original && attendSesOs(p, a) && !a.casse.fini(vh::appel<int>(jeu::GET_GAME_TIMER))) manque = 'c';
                    if (!manque && a.cree && a.genre == prise::Ped && vue < 60 && !p.jamais) manque = vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, a.e) || allure::pieces(a.e).empty() ? 0 : 'r';  // sans la moindre pièce, il ne l'est jamais
                }
            }
            if (manque != p.manque) bouge = m;
            p.manque = manque;
            if (!manque) { p.guette = 0, p.lasse = false; continue; }
            if (patience && p.guette && !p.lasse) p.lasse = true, p.jamais = manque == 'r', lasses++;
            if (p.lasse) continue;
            if (!p.guette) p.guette = m;
            n++;
        }
        if (attenteDe && guetteA) attenteTotale += m - guetteA;
        if (!n || !tient) attenteDe = 0;
        else if (!attenteDe || patience) attenteDe = bouge = m;
        guetteA = m, guettes = n, guettesPire = std::max(guettesPire, n);
    }
    int tues = 0;  // des vrais tués dans la partie pendant le clip, remplacés
    /// Celui que joue l'acteur V est-il en vie à cet instant de la prise ?
    bool vivantIci(int v) const {
        for (const Piste& p : P->pistes) if (p.acteur == v && p.genre == prise::Ped) if (const EtatPed* e = etatA(p.peds)) return !e->mort;
        return false;
    }
    void perdus() {
        if (place::g_etat != 1) return;
        Vec p, r;
        for (size_t k = 0; k < std::min<size_t>(acteurs.size(), 40); k++) {
            const size_t i = ronde++ % acteurs.size();
            Acteur& a = acteurs[i];
            if (!a.e) continue;
            const bool vide = a.rendu && a.genre == prise::Voiture && squelette::sansCorps(a.e);
            // Un vrai, tué dans la partie depuis l'ouverture du clip, que la prise montre vivant : une copie prend son rôle.
            const bool tue = !vide && !a.cree && a.genre == prise::Ped && !P->tournage && !(a.e == vh::appel<Entite>(jeu::PLAYER_PED_ID)) && vivantIci(int(i)) && vh::appel<bool>(jeu::IS_PED_DEAD_OR_DYING, a.e, true);
            if (tue) montrer(a, false), caches.push_back(a.e), tues++;
            else if (!vide && place::lire(a.e, p, r)) continue;
            if (vide) {  // on ne le touche plus : caché, laissé au jeu, et un autre joue son rôle, sans être rendu cette fois
                montrer(a, false), population::mettre(a.e, population::Passant), retenirFragile(a.modele), vides++;
                if (a.gele) geles.push_back(a.e);
                wchar_t u[120];
                swprintf(u, 120, L"un véhicule rendu au jeu a perdu son corps : modèle %llx, gardé par ViceCut désormais", (unsigned long long)a.modele);
                journal(u);
            }
            for (Piste& q : P->pistes) {
                if (q.doublure == int(i)) q.doublure = -1;
                if (q.epave == int(i)) q.epave = -1;
                if (q.acteur != int(i)) continue;
                // Retiré pendant que la caméra était loin, et la revoilà : il revient tout de suite. Retiré deux fois de suite : on attend.
                const ULONGLONG m = GetTickCount64();
                Vec o, u;
                placeA(q, o, u);
                q.oublie = a.rendu && !vide && q.genre == prise::Voiture && !dansLeCadre(o);
                if (a.rendu && !vide) g_pertes[d2(o, regard) > 100 * 100][dansLeCadre(o)]++;
                const bool vite = vide || !a.rendu || (d2(o, regard) < 100 * 100 && m - q.perdu > 8000);
                q.acteur = -1, q.retenter = vite ? 0 : m + 4000, q.perdu = m, q.parti = vide ? 'v' : a.rendu ? 'r' : 'p';
                // La vraie voiture, restée loin de la caméra : le jeu la retire. Sa copie neuve joue alors seule ; jusqu'à la 1.9.1
                // elle disparaissait avec elle, et son conducteur aussi.
                if (q.doublure >= 0) q.acteur = std::exchange(q.doublure, -1), q.veutDoublure = false, acteurs[size_t(q.acteur)].doublure = false, seules++;
            }
            for (Acteur& b : acteurs) if (b.auto_ == int(i)) b.auto_ = -2;  // à rasseoir dans le suivant
            parEntite.erase(cle(a.e));
            if (a.cree) crees[a.genre]--;
            partis += a.rendu;
            a.e = {}, a.cree = false, a.rendu = false, a.piste = -1;
        }
    }

    /// Les personnages et véhicules que la prise ne connaît pas : cachés.
    /// Une balle rejouée tue pour de bon, même avec zéro dégât : le jeu comptait un meurtre au joueur à chaque relecture (honneur,
    /// avis de recherche). Le temps du clip, personne ne peut être blessé, ni ceux qu'il montre ni ceux qu'il cache.
    std::unordered_set<uint64_t> vusSains;
    std::vector<Entite> intouchables;
    void proteger(const Entite& e) {
        if (!vusSains.insert(cle(e)).second || !vh::appel<bool>(jeu::GET_ENTITY_CAN_BE_DAMAGED, e)) return;
        vh::appel(jeu::SET_ENTITY_INVINCIBLE, e, true), intouchables.push_back(e);
    }
    // ---- le joueur libre, pour ajouter une piste (added_track.h)
    std::unordered_set<uint64_t> libres;     // ce qui est à la piste : lui, son véhicule, ses passagers, ce qu'il a fait apparaître
    std::vector<std::pair<Entite, bool>> traverses;  // cachés : on passe au travers ; et si c'est un véhicule
    std::unordered_set<uint64_t> conduites;  // les véhicules où il est monté
    std::unordered_set<uint64_t> duClip;     // les vrais que le clip connaît déjà : sa copie y joue leur rôle
    Entite voiture0;                         // ce qu'il conduisait au départ de la piste
    /// Il garde celle-ci (aucune : vide) ; toutes les autres où il est monté s'effacent, le temps des pistes. Elles revenaient à côté de lui.
    void quitterLesAutres(const Entite& garde) {
        const uint64_t g = garde ? cle(garde) : 0;
        for (const uint64_t k : conduites) if (k != g) g_anciennes.insert(k), libres.erase(k);
        conduites.clear();
        if (g) conduites.insert(g), libres.insert(g), g_anciennes.erase(g);
    }
    /// Une voiture de mission peut aussi venir d'un script du jeu, avec ses gens : celle d'un menu est tout près, et personne d'autre n'est au volant.
    static bool aPersonne(const Entite& e) {
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, vh::appel<Entite>(jeu::PLAYER_PED_ID), false);
        if (d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), p) > 60 * 60) return false;
        const Entite q = vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, e, -1);
        return !q || vh::appel<bool>(jeu::IS_PED_A_PLAYER, q);
    }
    /// Celle que le menu est en train de créer : pas encore à lui, elle ne doit être ni cachée ni figée.
    bool naissante(const Entite& e) const {
        return g_naitModele && !duClip.count(cle(e)) && population::lire(e) == population::Mission && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e) == g_naitModele;
    }
    /// Le jeu regare une voiture là où le joueur a pris la sienne, à chaque fois qu'il y revient : même modèle, autre plaque, tenue par un script du jeu
    /// comme celles d'un menu. Le clip commence là : elle restait à côté de sa copie, et finissait dans la piste.
    std::unordered_set<uint64_t> regarees;
    bool regaree(const Entite& e) {
        const uint64_t k = cle(e);
        if (regarees.count(k)) return true;
        const uint64_t modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false);
        for (const Piste& q : P->pistes) {
            if (q.genre != prise::Voiture || q.couche || q.modele != modele || q.cles.empty()) continue;
            const auto i = std::lower_bound(q.cles.begin(), q.cles.end(), P->de, [](const Cle& c, float x) { return c.t < x; });
            for (const Cle& c : {q.cles.front(), i == q.cles.end() ? q.cles.back() : *i})  // sa place au début du clip, et à celui de la piste
                if (d2(vec(c.p), p) < 12 * 12) return regarees.insert(k), true;
        }
        return false;
    }
    bool estLibre(const Entite& e, int g) {
        const uint64_t k = cle(e);
        if (libres.count(k)) return true;
        const bool oui = g == prise::Ped ? vh::appel<bool>(jeu::IS_PED_A_PLAYER, e) || [&] { const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, e, false); return v && libres.count(cle(v)); }()
                         // Une voiture sortie d'un menu : le jeu la dit de mission. Jamais celles de la rue.
                         : duClip.count(k) || g_anciennes.count(k) ? false : g_duMenu.count(k) ? true
                         : population::g_ou > 0 && population::lire(e) == population::Mission && !g_passees.count(k) && seVoit(e) && !adoptes.count(k) && aPersonne(e) && !regaree(e) &&
                               std::none_of(lecture::attentes.begin(), lecture::attentes.end(), [&](const Attente& a) { return a.d.genre == g && !a.livree; });
        const Entite tient = !oui && vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{};
        if (!oui && !(tient && libres.count(cle(tient)))) return false;
        return libres.insert(k), true;
    }
    /// Une voiture de la rue que le jeu ne simule pas encore se dit sans chocs et figée ; près du joueur elle devient vraie, retrouve ses chocs et roule.
    /// Cachée une fois pour toutes, elle le percutait sans qu'il la voie. Relu à chaque passage pour toutes celles d'alentour.
    int resolides = 0;
    void tenirInvisible(const Entite& e, int g, bool geler) {
        Vec o, w;
        if ((place::lire(e, o, w) && d2(o, regard) > 200 * 200) || (g == prise::Ped && vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, e, false))) return;
        const auto deja = [&](const auto& x) { return cle(x) == cle(e); };
        if (!vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, e)) {
            vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false), resolides++;
            if (geler && std::none_of(traverses.begin(), traverses.end(), [&](const auto& x) { return deja(x.first); })) traverses.push_back({e, g == prise::Voiture});
        }
        if (geler && !vh::appel<bool>(jeu::IS_ENTITY_FROZEN, e)) {
            vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true);
            if (std::none_of(geles.begin(), geles.end(), deja)) geles.push_back(e);
        }
    }
    void traverser(const Entite& e, int g) {
        if (g == prise::Ped && vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, e, false)) return;
        if (vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, e)) return;
        vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false), traverses.push_back({e, g == prise::Voiture});
        if (g == prise::Voiture) vh::appel(jeu::SET_VEHICLE_IS_CONSIDERED_BY_PLAYER, e, false);
    }
    /// L'enregistreur demande si cette entité est à la piste. Un objet : ce que l'un d'eux tient ou porte, ou un objet du décor qui n'est pas au clip.
    bool aLaPiste(const Entite& e, int g, bool carte) {
        if (parEntite.count(cle(e))) return false;
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, vh::appel<Entite>(jeu::PLAYER_PED_ID), false);
        const auto pres = [&](float r) { return d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, e, false), p) < r * r; };
        if (g == prise::Voiture) return conduites.count(cle(e)) || (libres.count(cle(e)) && pres(40));  // sa voiture garée à côté compte ; celles d'une autre rue, non
        if (g != prise::Objet) return libres.count(cle(e)) != 0;
        if (carte) return t > P->de + 0.05f && pres(12) && std::none_of(P->racines.begin(), P->racines.end(), [&](const Racine& q) { return q.cachee && q.carte == e; });  // ce qui avait déjà bougé avant lui n'est pas de lui, ce que le clip a fait tomber non plus
        const Entite q = vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, e) ? vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, e) : Entite{};
        return q && libres.count(cle(q)) != 0;
    }
    int etape = 0;            // 0 : le mettre à sa place ; 1 : le sol s'y charge ; 2 : son véhicule arrive ; 3 : libre
    ULONGLONG etapeA = 0, decompteA = 0, redresseA = 0;
    int compte = 0;
    Vec depart0{}, departR{};
    bool enVoiture0 = false;  // celui du clip roulait
    /// Où était, au départ, celui que le clip suit : lui ou son véhicule.
    void situerDepart() {
        depart0 = regard, departR = sens;
        for (const Piste& p : P->pistes) {
            if (!p.copie || p.couche || p.cles.empty()) continue;
            const float x = std::clamp(t, p.debut, std::max(p.debut, p.fin - 0.001f));
            const EtatPed* q = etatA(p.peds);
            const auto v = q && q->place >= -1 ? P->parId.find(q->voiture) : P->parId.end();
            enVoiture0 = v != P->parId.end() && !P->pistes[size_t(v->second)].cles.empty();
            placeA(enVoiture0 ? P->pistes[size_t(v->second)] : p, x, depart0, departR);
            return;
        }
    }
    static bool sol(const Vec& p, float haut, float bas, float& z) {
        float de = p.z + haut;
        for (int i = 0; i < 6; i++) {  // au travers des voitures et des gens : c'est la route que l'on cherche
            Vec ou;
            Entite quoi;
            if (!tirs::toucher({p.x, p.y, de, 0}, {p.x, p.y, p.z - bas, 0}, vh::appel<Entite>(jeu::PLAYER_PED_ID), ou, quoi)) return false;
            if (!quoi) return z = ou.z, true;
            de = ou.z - 0.05f;
        }
        return false;
    }
    /// De combien l'origine d'un modèle est au-dessus du sol.
    static float dessous(uint64_t modele) {
        silhouette::P3 b[2];
        return silhouette::boiteDe(modele, b) && b[0].z < 0 && b[0].z > -5 ? -b[0].z : 0.5f;
    }
    void deplacer(const Entite& e, const Vec& p) {
        vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, e, p, false, false, false, 0.0f);
        if (vh::appel<bool>(jeu::IS_ENTITY_A_PED, e)) remettreCap(e, Vec{0, 0, departR.z, 0});
        else vh::appel(jeu::SET_ENTITY_ROTATION, e, Vec{0, 0, departR.z, 0}, 2, true);
        vh::appel(jeu::SET_ENTITY_VELOCITY, e, Vec{});
    }
    /// Quelqu'un du clip, ou d'une autre piste ajoutée, est-il là au départ ? Lu dans la prise : les siens n'arrivent qu'après.
    bool pris_(const Vec& ou, bool large_) const {
        const Vec droite{std::cos(departR.z), std::sin(departR.z), 0, 0}, avant_{-std::sin(departR.z), std::cos(departR.z), 0, 0};
        const float x = std::clamp(P->de, 0.f, P->duree);
        for (const Piste& p : P->pistes) {
            if (p.genre == prise::Objet || p.cles.empty() || !vivante(p, x)) continue;
            const bool v = p.genre == prise::Voiture;
            Vec o, r;
            placeA(p, x, o, r);
            const float a = o.x - ou.x, b = o.y - ou.y, l = std::fabs(a * avant_.x + b * avant_.y), c = std::fabs(a * droite.x + b * droite.y);
            if (std::fabs(o.z - ou.z) < 4 && l < (v ? large_ ? 5.f : 2.8f : large_ ? 2.8f : 0.8f) && c < (v ? large_ ? 2.6f : 1.4f : large_ ? 1.4f : 0.8f)) return true;
        }
        return false;
    }
    /// À côté de celui du clip, à droite ou à gauche, sinon derrière : là où il y a de la route et rien entre les deux.
    bool choisirPlace(Vec& ou) {
        const float a = departR.z, l = enVoiture0 ? 3.7f : 1.8f, d = enVoiture0 ? 8.5f : 2.5f;
        const Vec droite{std::cos(a), std::sin(a), 0, 0}, avant_{-std::sin(a), std::cos(a), 0, 0};
        const float essais_[][2]{{l, 0}, {-l, 0}, {0, -d}, {l, -d}, {-l, -d}, {0, d}, {l, d}, {-l, d}, {0, -2 * d}, {0, 0}};
        float z0 = depart0.z;
        if (!sol(depart0, 1.5f, 6, z0)) return false;  // le sol n'est pas encore chargé
        for (const auto& [x, y] : essais_) {
            Vec p{depart0.x + droite.x * x + avant_.x * y, depart0.y + droite.y * x + avant_.y * y, z0, 0}, mur;
            Entite quoi;
            float z = 0;
            const bool ici = !x && !y;
            if (!ici && pris_(p, enVoiture0)) continue;
            if (!ici && (!sol(p, 2, 3, z) || std::fabs(z - z0) > 0.35f + 0.12f * (std::fabs(x) + std::fabs(y)))) continue;
            if (!ici && tirs::toucher({depart0.x, depart0.y, z0 + 0.7f, 0}, {p.x + droite.x * x * 0.3f, p.y + droite.y * x * 0.3f, z + 0.7f, 0}, vh::appel<Entite>(jeu::PLAYER_PED_ID), mur, quoi) && !quoi) continue;
            const auto barre = [&](float large, float h) {  // un poteau, un muret : le long de chaque flanc
                const float n = enVoiture0 ? 2.8f : 0.5f, u = droite.x * large, w = droite.y * large;
                const Vec a_{p.x + u - avant_.x * n, p.y + w - avant_.y * n, z + h, 0}, b_{p.x + u + avant_.x * n, p.y + w + avant_.y * n, z + h, 0};
                const Entite j = vh::appel<Entite>(jeu::PLAYER_PED_ID);
                return (tirs::toucher(a_, b_, j, mur, quoi) && !quoi) || (tirs::toucher(b_, a_, j, mur, quoi) && !quoi);
            };
            const float f = enVoiture0 ? 1.15f : 0.35f;
            if (!ici && (barre(-f, 0.8f) || barre(-f / 2, 0.8f) || barre(0, 0.8f) || barre(f / 2, 0.8f) || barre(f, 0.8f))) continue;
            return p.z = ici ? z0 : z, ou = p, true;
        }
        return false;
    }
    void direCouche(const std::string& m) { if (annoncer) annoncer("couche " + m); }
    void changerPhase(int f) {
        couche::phase = f, couche::frappe = couche::maintenu = false;
        if (f == couche::Installe) direCouche("installe");
        if (f == couche::Prepare) direCouche("prepare");
    }
    static double instantDuClip();
    static bool gardeDuClip(const Entite& e, int g, bool carte);
    static bris::Masque casseDuClip(uint64_t identifiant);
    /// Mène la piste d'un bout à l'autre, à chaque passage du script.
    /// L'éditeur vient de rejouer une piste avec le vrai joueur, et le lâche pour la suivante : ses vêtements reviennent pièce par pièce, et il se rassoit
    /// dans sa voiture. Sans clip ouvert cela se finissait tout seul ; ici, non : il restait invisible et sans volant.
    bool enRetour = true;
    static bool revenir();
    static void reparaitre(const Entite& moi, const Entite& v);
    static void lacherSiege();  // il va ailleurs, ou dans une autre voiture
    /// Une fois en place il est libre, quoi qu'il arrive : visible, ni figé, ni sans chocs, et sa voiture aussi.
    int secourus = 0;
    void tenirLibre(const Entite& moi, const Entite& v) {
        if (!enRetour) reparaitre(moi, v);
        for (const Entite& e : {moi, v}) {
            if (!e || parEntite.count(cle(e))) continue;
            const bool cache = e == v && !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e), gele = vh::appel<bool>(jeu::IS_ENTITY_FROZEN, e), creux = e == v && vh::appel<bool>(jeu::GET_ENTITY_COLLISION_DISABLED, e);
            if (!cache && !gele && !creux) continue;
            if (cache) vh::appel(jeu::SET_ENTITY_VISIBLE, e, true);
            if (gele) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, false);
            if (creux) vh::appel(jeu::SET_ENTITY_COLLISION, e, true, true, false);
            if (secourus++ < 5 && journal) journal(std::wstring(L"piste ajoutée : ") + (e == v ? L"sa voiture" : L"le joueur") + L" était" + (cache ? L" caché" : L"") + (gele ? L" figé" : L"") + (creux ? L" sans chocs" : L"") + L", rendu");
        }
    }
    void tourner() {
        const ULONGLONG m = GetTickCount64();
        enRetour = revenir();
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID), v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false);
        libres.insert(cle(moi));
        if (v && !parEntite.count(cle(v))) {
            libres.insert(cle(v)), conduites.insert(cle(v)), g_anciennes.erase(cle(v));
            if (vus.erase(cle(v)))  // cachée, et il y est monté quand même : elle redevient une vraie voiture
                std::erase(caches, v), std::erase(voituresCachees, v), vh::appel(jeu::SET_ENTITY_VISIBLE, v, true), vh::appel(jeu::SET_ENTITY_COLLISION, v, true, true, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, v, false);
        }
        else if (libres.size() < 2)
            if (const Entite q = vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE); q && !parEntite.count(cle(q)) && !duClip.count(cle(q)) && !g_anciennes.count(cle(q)) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q)) libres.insert(cle(q));  // la sienne, garée
        couche::ecouter();
        const bool frappe = couche::frappe.exchange(false), maintenu = couche::maintenu.exchange(false);
        const int f = couche::phase;
        if (maintenu && (f == couche::Installe || f == couche::Prepare)) return renoncer("");
        if (f == couche::Installe) {
            installer(moi, v, m);
            if (etape == 3) tenirLibre(moi, v);
            if (etape == 3 && pret && !attente && (!enRetour || m - ouvert > 20000)) {
                vh::appel(jeu::SET_PED_GRAVITY, moi, true), vh::appel(jeu::SET_PED_CAN_RAGDOLL, moi, true);
                if (journal) journal(std::wstring(L"piste ajoutée : prêt, ") + (v ? L"au volant" : L"à pied") + (vh::appel<bool>(jeu::IS_PED_READY_TO_RENDER, moi) ? L"" : L", le jeu ne sait pas encore dessiner le joueur") + (enRetour ? L", ses affaires ne sont pas toutes revenues" : L""));
                changerPhase(couche::Prepare);
            }
            return;
        }
        tenirLibre(moi, v);
        if (f == couche::Prepare) {
            if (!frappe) return;
            couche::phase = couche::Compte, decompteA = m + couche::DECOMPTE * 1000, compte = 0;
        }
        if (couche::phase == couche::Compte) {
            if (f == couche::Compte && (frappe || maintenu)) return changerPhase(couche::Prepare);
            if (const int n = int((decompteA - std::min(decompteA, m) + 999) / 1000); n && n != compte) compte = n, direCouche("compte " + std::to_string(n));
            if (m < decompteA) return;
            couche::sujet = {P->nom, double(t), double(std::min(P->jusqua, P->duree)) - double(t), &instantDuClip, &gardeDuClip, &casseDuClip}, couche::jeter = false;
            couche::phase = couche::Tourne, prise::demande = true, decompteA = m, voiture0 = v;
            if (v) quitterLesAutres(v);  // essayées pendant la préparation, ou celle du clip d'où il descend
            return;
        }
        if (f != couche::Tourne) return;
        if (prise::enPanne || (!prise::actif && m - decompteA > 5000)) return renoncer("L’enregistrement n’a pas pu commencer.");
        if (prise::actif && !joue && t < P->jusqua) joue = true;  // le clip part quand l'enregistreur est prêt : rien ne manque au début
        if (maintenu) {  // raté : on recommence d'où l'on est parti
            couche::jeter = true, arreterPrise(), joue = false;
            t = std::clamp(P->de, 0.f, P->duree), etape = 0;
            if (voiture0) quitterLesAutres(v ? v : voiture0);  // il repart avec celle qu'il a maintenant ; parti à pied, rien ne bouge
            return changerPhase(couche::Installe);
        }
        if (!frappe && prise::actif && t < std::min(P->jusqua, P->duree) - 0.001f) return;
        if (!prise::actif && !frappe) return;
        joue = false, arreterPrise(), couche::phase = couche::Rien;
    }
    /// Arrête l'enregistreur tout de suite : il lit encore l'heure de ce clip-ci.
    static void arreterPrise() { prise::demande = false, prise::tenir(), couche::sujet = {}; }
    void renoncer(const char* raison) {
        if (couche::phase == couche::Tourne) couche::jeter = prise::actif.load(), arreterPrise();
        couche::phase = couche::Rien, direCouche(*raison ? std::string("x ") + raison : "x");
    }
    /// Au départ, il est posé près de celui du clip, avec son véhicule s'il en a un. Déjà tout près : il reste où il est.
    void installer(const Entite& moi, const Entite& v, ULONGLONG m) {
        const Entite q = v ? v : moi;
        if (etape == 0) {
            if (!etapeA) {
                etapeA = m;
                if (redresseA && voiture0 && !v && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, voiture0)) vh::appel(jeu::SET_PED_INTO_VEHICLE, moi, voiture0, -1);
                else if (redresseA && !voiture0 && v) vh::appel(jeu::CLEAR_PED_TASKS_IMMEDIATELY, moi, false, false);  // parti à pied, il repart à pied
            }
            if (m - etapeA < (enRetour ? 6000u : 400u)) return;  // le temps d'être assis, ou que la relecture d'avant l'ait rendu
            lacherSiege(), situerDepart();
            const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, q, false);
            const float d = d2(ici, depart0);
            if (d < 20 * 20 && d > 3 * 3 && !redresseA && P->voiture < 0 && !pris_(ici, bool(v))) { etape = 3, etapeA = 0, redresseA = m; return; }
            vh::appel(jeu::FREEZE_ENTITY_POSITION, q, true);
            if (d > 60 * 60) deplacer(q, {depart0.x, depart0.y, depart0.z + 1.5f, 0});  // la ville se charge autour de lui
            etape = 1, etapeA = m;
            return;
        }
        if (etape == 1) {
            vh::appel(jeu::REQUEST_COLLISION_AT_COORD, depart0);
            Vec ou;
            if (!choisirPlace(ou)) {
                if (m - etapeA < 12000) return;
                ou = {depart0.x, depart0.y, depart0.z, 0};
            }
            if (P->voiture >= 0 && size_t(P->voiture) < P->pistes.size() && !g_donnee && !g_donneeRefusee && !redresseA) {  // le même que dans le clip
                const Piste& p = P->pistes[size_t(P->voiture)];
                Demande x{session, P->voiture, p.modele, prise::Voiture, {ou.x, ou.y, ou.z + dessous(p.modele) + 0.1f, 0}, departR.z, 0};
                x.pieces = p.piecesA(P->de), x.plaque = p.plaqueA(P->de), x.version = p.version, x.graine = p.graine, x.mienne = true;
                aFaire.push_front(std::move(x));
                if (v) vh::appel(jeu::FREEZE_ENTITY_POSITION, v, false);  // le sien reste où il est
            } else {
                const uint64_t modele = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, q);
                deplacer(q, {ou.x, ou.y, ou.z + (v ? dessous(modele) + 0.05f : 1.0f), 0});
            }
            etape = 2, etapeA = m;
            return;
        }
        if (etape != 2) return;
        if (P->voiture >= 0 && !g_donneeRefusee && !redresseA) {  // la première fois ; ensuite, celle qu'il a choisie
            if (!g_donnee) {
                if (m - etapeA > 15000) g_donneeRefusee = true;
                return;
            }
            if (!(v == g_donnee)) {
                libres.insert(cle(g_donnee));
                vh::appel(jeu::SET_VEHICLE_AUTOMATICALLY_ATTACHES, g_donnee, true, true);
                vh::appel(jeu::SET_ENTITY_VISIBLE, g_donnee, true);
                vh::appel(jeu::FREEZE_ENTITY_POSITION, moi, false);
                vh::appel(jeu::SET_PED_INTO_VEHICLE, moi, g_donnee, -1);
                if (m - etapeA < 20000) return;
            }
        }
        if (v) vh::appel(jeu::SET_VEHICLE_ON_GROUND_PROPERLY, v, true, 0, false), vh::appel(jeu::SET_VEHICLE_ENGINE_ON, v, true, true, false);
        if (v && redresseA) reparer(v);
        vh::appel(jeu::FREEZE_ENTITY_POSITION, q, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, moi, false);
        etape = 3, etapeA = 0, redresseA = m;
    }
    /// Une cascade ratée ne doit rien coûter : ni feu, ni moteur qui explose une fois la prise finie.
    static void reparer(const Entite& v) {
        vh::appel(jeu::STOP_ENTITY_FIRE, v, false, false);
        vh::appel(jeu::STOP_FIRE_IN_RANGE, vh::appel<Vec>(jeu::GET_ENTITY_COORDS, v, false), 12.0f);
        vh::appel(jeu::SET_VEHICLE_FIXED, v);
    }
    /// À la fermeture : ceux que l'on traversait redeviennent solides, et ses véhicules sont rendus au jeu là où ils sont.
    void finirTournage() {
        for (const uint64_t k : conduites) g_anciennes.insert(k);  // la piste d'après ne la montre que s'il y est encore
        for (auto& [e, voiture] : traverses) {
            if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) continue;
            vh::appel(jeu::SET_ENTITY_COLLISION, e, true, true, false);
            if (voiture) vh::appel(jeu::SET_VEHICLE_IS_CONSIDERED_BY_PLAYER, e, true);
        }
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID), v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false);
        if (etape < 3) vh::appel(jeu::FREEZE_ENTITY_POSITION, v ? v : moi, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, moi, false);
        vh::appel(jeu::STOP_ENTITY_FIRE, moi, false, false);
        if (const Entite q = v ? v : vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE); q && conduites.count(cle(q)) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q)) reparer(q);
        if (Entite x = g_donnee) {
            if (etape < 3 && !(v == x)) supprimer(x);  // jamais servie
            else vh::appel(jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED, &x);
        }
        g_donnee = {};
    }

    /// Une voiture de la circulation que le jeu ne dessine qu'en gros blocs se dit cachée, et se voit pourtant. Prise au mot, elle n'était ni cachée ni
    /// arrêtée : elle roulait à travers les voitures du clip, même en pause (cinq d'un coup dans une rue). Tout de suite : on a d'abord attendu
    /// un quart de seconde, et l'on en revoyait une à chaque changement de caméra. Si ce n'était qu'une apparition en cours, elle est cachée avant d'être vue.
    int blocs = 0;
    static bool ambiante(const Entite& e) {
        const uint32_t type = population::lire(e);
        return type >= 1 && type <= population::Passant;
    }
    /// « Cache-la » seul ne fait rien à celles-là : elles se disent déjà cachées.
    static void cacherPourDeBon(const Entite& e) { vh::appel(jeu::SET_ENTITY_VISIBLE, e, true), vh::appel(jeu::SET_ENTITY_VISIBLE, e, false); }
    /// Et une voiture cachée entière peut passer en gros blocs plus tard, sans que rien ne le dise : toutes sont recachées sans cesse, par petits lots.
    std::vector<Entite> voituresCachees;
    size_t recachees = 0;
    void recacherVoitures() {
        Vec o, w;
        for (size_t k = 0, n = std::min<size_t>(voituresCachees.size(), 12); k < n && !voituresCachees.empty(); k++) {
            const size_t i = recachees++ % voituresCachees.size();
            const Entite e = voituresCachees[i];
            if (!place::lire(e, o, w) && place::g_etat == 1) { voituresCachees[i] = voituresCachees.back(), voituresCachees.pop_back(); continue; }  // partie
            if (d2(o, regard) < 400 * 400 && !parEntite.count(cle(e)) && !libres.count(cle(e))) cacherPourDeBon(e);
        }
    }
    std::unordered_map<uint64_t, Entite> passagers;  // cachés parce que leur voiture l'est
    void cacherLesAutres() {
        // Une piste s'ajoute : le temps coule et le jeu repeuple la rue. À chaque passage, sinon un passant se voit un dixième de seconde.
        if (!P->tournage && GetTickCount64() - balaye < (enMarche ? 100u : 300u)) return;
        balaye = GetTickCount64();
        for (int g = 0; g < 2; g++) {
            const int n = tous(g);
            for (int i = 0; i < n; i++) {
                const uint64_t k = cle(tampon[i]);
                if (parEntite.count(k) || g_porteurs.count(k)) continue;
                if (g == 0 && !passagers.count(k) && !seVoit(tampon[i]) && ambiante(tampon[i]) && vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, tampon[i], false)) passagers.emplace(k, tampon[i]);
                if (P->tournage) {
                    if (libres.count(k)) continue;
                    if (vus.count(k)) { tenirInvisible(tampon[i], g, true); continue; }
                    if (estLibre(tampon[i], g) || (g == 1 && naissante(tampon[i]))) continue;
                }
                // Une voiture cachée cache ses occupants, et ils le restent une fois dehors : on leur laisse le temps d'en sortir.
                if (g == 1 && GetTickCount64() - ouvert < 1000 &&
                    std::any_of(acteurs.begin(), acteurs.end(), [&](const Acteur& a) { return a.place0 >= -1 && a.voiture0 == tampon[i]; }))
                    continue;
                if (g_ecartes.count(k) || !vus.insert(k).second) continue;
                if (!seVoit(tampon[i])) {
                    if ((g != 1 && !P->tournage) || !ambiante(tampon[i])) {
                        if (P->tournage && g == 1 && g_passees.count(k)) tenirInvisible(tampon[i], g, false);  // une copie du clip rendue au jeu
                        vus.erase(k);
                        continue;
                    }  // caché par le jeu : revu plus tard
                    cacherPourDeBon(tampon[i]), blocs++;
                } else vh::appel(jeu::SET_ENTITY_VISIBLE, tampon[i], false);
                if ((g == 1 || P->tournage) && ambiante(tampon[i])) voituresCachees.push_back(tampon[i]);
                caches.push_back(tampon[i]);
                if (P->tournage) traverser(tampon[i], g);
                if (g == 0) proteger(tampon[i]);
                // Le temps coule pendant la lecture : personne ne doit en profiter pour s'en aller.
                if ((g == 1 || !vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, tampon[i], false)) && !vh::appel<bool>(jeu::IS_ENTITY_FROZEN, tampon[i]))
                    vh::appel(jeu::FREEZE_ENTITY_POSITION, tampon[i], true), geles.push_back(tampon[i]);
            }
        }
    }

    // ---- les objets de la carte
    /// L'instant où l'objet de la carte cède la place à celui de la prise.
    static float choc(const Racine& q) { return q.t - 0.08f; }
    /// Avant le choc, si le jeu a remis l'original à sa place, c'est lui que l'on voit : il est intact, le nôtre peut être en morceaux.
    /// Un objet que la prise plie, dont ni la copie ni l'original n'ont d'os : après le choc, plutôt rien qu'un panneau debout dans l'explosion.
    bool attendSesOs(Piste& p, const Acteur& a) const { return !p.poses.empty() && tv > p.poses[0].t + 0.1f && tombeParSesOs(p) && !squelette::deGarde(a.e); }
    bool cassee(Piste& p, const Acteur& a) const { return a.gele && attendSesOs(p, a); }
    bool encoreDebout(const Piste& p) const {
        if (p.racine < 0) return false;
        const Racine* q = &P->racines[size_t(p.racine)];
        const float t0 = choc(*q);
        for (int i = q->suivante; !q->carte && i >= 0 && i != p.racine; i = q->suivante) q = &P->racines[size_t(i)];  // une seule de ses jumelles le suit
        if (!q->carte && q->tete >= 0) q = &P->racines[size_t(q->tete)];  // la même, remise debout par le jeu puis retouchée
        return q->carte && q->debout && !q->pied && tv < t0 && !(relais && !q->identifiant && paquetCache(p.modele, q->p));  // son paquet est caché, ou va l'être : la carte ne le montre plus
    }
    std::unordered_map<uint64_t, int> parIdentifiant;       // identifiant -> racine
    // ---- les affaires rangées dans les véhicules : celles du jeu tant qu'elles n'ont pas bougé, celles de la prise ensuite
    std::unordered_multimap<uint64_t, int> parBagage;
    std::vector<uint8_t*> aVoirBagages;
    size_t bagagesVus = 0;
    static bool bougeA(const Piste& p, float x) { return x >= p.bougeDe - 0.001f && x < p.bougeA; }
    bool sienne(const Piste& p) const { return p.bagage >= 0 && P->bagages[size_t(p.bagage)].x; }  // le véhicule a déjà la sienne
    void suivreBagages() {
        for (uint8_t* e : aVoirBagages) {
            decor::Vu v{};
            if (!decor::voir(e, v) || v.endormi) continue;
            const Entite x = decor::numero(e);
            if (!x || parEntite.count(cle(x)) || !vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, x)) continue;
            const Entite q = vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, x);
            const auto it = q ? parEntite.find(cle(q)) : parEntite.end();
            if (it == parEntite.end()) continue;
            const int piste = acteurs[size_t(it->second)].piste;
            for (auto [b, z] = parBagage.equal_range(v.identifiant); b != z; ++b)
                if (Bagage& g = P->bagages[size_t(b->second)]; g.hote == piste) g.e = e, g.x = x, g.vehicule = q, g.cachee = false;
        }
        aVoirBagages.clear();
        for (Bagage& g : P->bagages) {
            if (!g.x) continue;
            decor::Vu v{};
            const int h = P->pistes[size_t(g.hote)].joue;
            if (!decor::voir(g.e, v) || v.identifiant != g.identifiant || h < 0 || !(acteurs[size_t(h)].e == g.vehicule)) { laisserBagage(g); continue; }
            bool cacher = g.sortie && tv >= P->pistes[size_t(g.pistes.back())].bougeA;
            for (const int k : g.pistes) if (const Piste& p = P->pistes[size_t(k)]; bougeA(p, tv)) { cacher = p.acteur >= 0; break; }
            // Redire au jeu que la voiture se voit remontre tout ce qu'elle porte : on y revient dans le même passage.
            if (cacher ? vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, g.x) : g.cachee) vh::appel(jeu::SET_ENTITY_VISIBLE, g.x, !cacher);
            g.cachee = cacher;
        }
    }
    void laisserBagage(Bagage& g) {
        if (g.cachee && g.e && !decor::defaitGarde(g.e) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, g.x)) vh::appel(jeu::SET_ENTITY_VISIBLE, g.x, true);
        g.e = nullptr, g.x = {}, g.vehicule = {}, g.cachee = false;
    }
    /// Rien à en montrer avant un moment : l'objet du jeu est là, intact, à sa place. Les places pour les objets sont comptées, et celles-là en prenaient les deux tiers.
    bool inutile(const Piste& p, float x) const {
        constexpr float DAVANCE = 12;
        if (p.genre != prise::Objet || P->tournage) return false;
        if (sienne(p)) return !(x >= p.bougeDe - DAVANCE && x < p.bougeA);
        if (p.racine < 0 || !encoreDebout(p)) return false;
        const Racine& q = P->racines[size_t(p.racine)];
        return choc(q) - x > DAVANCE && (q.identifiant || !paquetCache(p.modele, q.p, DAVANCE));  // un voisin emporté cache tout le paquet
    }
    std::unordered_multimap<uint64_t, int> parModele;       // celles qui n'en ont pas : modèle -> racine
    std::unordered_map<uint8_t*, ULONGLONG> inconnus;       // morceaux que la prise ne connaît pas, et depuis quand on les voit
    std::vector<Entite> aRedresser;                         // parmi eux, ceux dont on cherche d'où ils viennent
    uint32_t morceau = 0;
    size_t racinesVues = 0, dites = 0;
    ULONGLONG cherchees = 0;
    int deduites = 0, redresses = 0, intrus_ = 0;
    std::unordered_set<uint64_t> dejaLa;                    // tout ce qui était dans le jeu à l'ouverture
    /// Caché ; et s'il n'était pas là avant la relecture, il part avec elle. Ce qu'un autre mod a posé reste au joueur.
    void intrus(const Entite& x) {
        const bool neuf = !dejaLa.count(cle(x)) && !vh::appel<bool>(jeu::IS_ENTITY_A_MISSION_ENTITY, x);
        acteurs[size_t(horsPrise(x))].intrus = neuf, intrus_++;
    }
    // ---- les objets fixes de la carte (fixed_props.h)
    std::vector<fixes::Fixe> fixes_;
    fixes::Grille grilleFixes;
    std::vector<std::pair<uint8_t*, int>> aVoirFixes;
    int fixesCaches = 0, relais = 0;  // relais : ceux que des copies remplacent, juste avant, pendant et juste après
    // Le jeu cache un paquet dans l'image même, et ne dessine une copie qu'on lui montre que dans une des suivantes : entre les deux, les rochers manquaient.
    // Les copies se montrent donc d'abord, la carte s'efface après, et l'inverse au retour.
    static constexpr long RELAIS = 4;
    static constexpr float AVANCE = 0.12f;
    // Cacher un modèle à un endroit efface tout son paquet : des rochers voisins, que personne n'avait touchés, disparaissaient avec lui et revenaient à la fin.
    // Une copie prend la place de chacun tant que le paquet est caché.
    struct Jumeau { uint64_t modele; float p[3], r[3]; int teinte; Entite copie; bool montre; int essaye; float taille; };
    std::vector<Jumeau> jumeaux;
    std::unordered_map<uint64_t, uint64_t> fichesFixes;  // la fiche d'un modèle à cacher -> son nom
    std::vector<uint8_t*> aVoirJumeaux;
    static constexpr float PAQUET = 60;
    static constexpr size_t JUMEAUX = 400;
    static constexpr int COPIES = 40;
    int copiesJumeaux = 0;
    bool jumelle(const Entite& x) const {
        return copiesJumeaux && std::any_of(jumeaux.begin(), jumeaux.end(), [&](const Jumeau& j) { return j.copie && j.copie == x; });
    }
    /// Le paquet de cet objet est-il caché, ou va-t-il l'être dans AVANCE secondes ?
    bool paquetCache(uint64_t modele, const float* o, float avance = 0) const {
        for (const fixes::Fixe& f : fixes_) {
            if (!f.vu || f.modele != modele || decor::carre(f.p, o) > PAQUET * PAQUET) continue;
            if (f.relais) return true;
            if (avance <= 0) continue;
            const Piste& p = P->pistes[size_t(f.piste)];
            if (tv > (p.racine >= 0 ? choc(P->racines[size_t(p.racine)]) : p.debut) - avance && tv < p.fin) return true;
        }
        return false;
    }
    void tenirJumeaux() {
        for (uint8_t* e : aVoirJumeaux) {
            decor::Vu v{};
            if (jumeaux.size() >= JUMEAUX || !decor::voir(e, v) || v.identifiant || v.peut) continue;
            const auto m = fichesFixes.find(v.modele);
            Jumeau j{};
            if (m == fichesFixes.end() || !decor::angles(e, j.r)) continue;
            j.modele = m->second, memcpy(j.p, v.p, 12);
            const auto ici = [&](uint64_t q, const float* o) { return q == j.modele && decor::carre(o, j.p) < fixes::PRES * fixes::PRES; };
            if (std::any_of(jumeaux.begin(), jumeaux.end(), [&](const Jumeau& q) { return ici(q.modele, q.p); }) || std::any_of(fixes_.begin(), fixes_.end(), [&](const fixes::Fixe& f) { return ici(f.modele, f.p); })) continue;
            const Entite x = decor::numero(e);
            if (!x || parEntite.count(cle(x)) || vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x) != j.modele) continue;
            j.teinte = std::max(0, vh::appel<int>(jeu::GET_OBJECT_TINT_INDEX, x));
            if (!place::lireTaille(e, j.taille)) j.taille = 0;
            jumeaux.push_back(j);
        }
        aVoirJumeaux.clear();
        for (Jumeau& j : jumeaux) {
            const bool pres = d2(vec(j.p), regard) < 120 * 120;
            if (!j.copie) {
                if (!pres || copiesJumeaux >= COPIES || tics < j.essaye || serre(LIBRES) || !paquetCache(j.modele, j.p, 3)) continue;
                j.essaye = tics + 20;
                if (!vh::appel<bool>(jeu::HAS_MODEL_LOADED, j.modele)) { vh::appel(jeu::REQUEST_MODEL, j.modele, false); continue; }
                if (!vh::spawnObject || !vh::spawnObject(j.modele, vec(j.p), &j.copie) || !j.copie) { j.copie = {}; continue; }
                copiesJumeaux++, g_passees.insert(prise::Enregistreur::cle(j.copie));
                vh::appel(jeu::FREEZE_ENTITY_POSITION, j.copie, true), vh::appel(jeu::SET_ENTITY_COLLISION, j.copie, false, false, false);
                vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, j.copie, vec(j.p), false, false, false, 0.0f), vh::appel(jeu::SET_ENTITY_ROTATION, j.copie, vec(j.r), 2, true);
                vh::appel(jeu::SET_ENTITY_VISIBLE, j.copie, false), j.montre = false;
            }
            const bool oui = paquetCache(j.modele, j.p);
            if (float ici; j.taille && place::lireTaille(j.copie, ici) && ici != j.taille) place::mettreTaille(j.copie, j.taille);
            if (oui != j.montre) vh::appel(jeu::SET_ENTITY_VISIBLE, j.copie, oui), j.montre = oui;
            if (oui && j.teinte && vh::appel<int>(jeu::GET_OBJECT_TINT_INDEX, j.copie) != j.teinte) vh::appel(jeu::SET_OBJECT_TINT_INDEX, j.copie, j.teinte);
        }
    }
    void preparerFixes() {
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.genre != prise::Objet || p.ecartee || p.arme || p.lancee || p.morceau || p.porteur >= 0 || p.eclatDe >= 0 || p.chapeauDe >= 0 || p.vue <= 0.3f || p.cles.empty()) continue;
            const float* o = p.racine >= 0 ? P->racines[size_t(p.racine)].p : p.cles.front().p;
            grilleFixes.mettre(o, int(fixes_.size())), fixes_.push_back({int(i), p.modele, {o[0], o[1], o[2]}});
        }
    }
    void cacherFixe(fixes::Fixe& f, bool oui) {
        const Vec o{f.p[0], f.p[1], f.p[2], 0};
        if (oui) vh::appel(jeu::CREATE_MODEL_HIDE_EXCLUDING_SCRIPT_OBJECTS, o, fixes::PRES, f.modele, false);
        else vh::appel(jeu::REMOVE_MODEL_HIDE, o, fixes::PRES, f.modele, false);
        f.cache = oui, fixesCaches += oui ? 1 : -1;
    }
    void tenirFixes() {
        for (const auto& [e, i] : aVoirFixes) {
            fixes::Fixe& f = fixes_[size_t(i)];
            decor::Vu v{};
            if (f.vu || !decor::voir(e, v)) continue;
            const Entite x = decor::numero(e);
            if (x && !parEntite.count(cle(x)) && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x) == f.modele) {
                f.vu = true, memcpy(f.p, v.p, 12), fichesFixes[v.modele] = f.modele;
                // Reconnu tout de suite : attendre la copie pour savoir son modèle les montrait tous les deux.
                if (const int k = P->pistes[size_t(f.piste)].racine; k >= 0 && !P->racines[size_t(k)].identifiant && !std::exchange(P->racines[size_t(k)].rangee, true)) parModele.emplace(v.modele, k);
            }
        }
        aVoirFixes.clear(), relais = 0;
        for (fixes::Fixe& f : fixes_) {
            if (!f.vu) continue;
            const Piste& p = P->pistes[size_t(f.piste)];
            const bool oui = p.acteur >= 0 && tv >= (p.racine >= 0 ? choc(P->racines[size_t(p.racine)]) - AVANCE : p.debut) - 0.001f && tv < p.fin && d2(vec(f.p), regard) < fixes::LOIN * fixes::LOIN;
            if (oui != f.voulu && (!oui || fixesCaches < fixes::AU_PLUS)) f.voulu = oui, f.depuis = tics;
            const long la = tics - f.depuis;
            f.relais = f.voulu || f.cache || (f.depuis >= 0 && la < RELAIS), relais += f.relais;
            // Le sien d'abord, s'il doit venir.
            if (f.voulu && !f.cache && la >= RELAIS && (acteurs[size_t(p.acteur)].montre || la > 12)) cacherFixe(f, true);
            else if (!f.voulu && f.cache) cacherFixe(f, false);
        }
        tenirJumeaux();
    }
    void rendreFixes() {
        for (fixes::Fixe& f : fixes_) if (f.cache) cacherFixe(f, false);
        for (Jumeau& j : jumeaux) if (j.copie && !supprimer(j.copie)) vh::appel(jeu::SET_ENTITY_VISIBLE, j.copie, false);
        jumeaux.clear(), copiesJumeaux = 0;
    }
    // ---- les plantes (bushes.h)
    struct Verte {
        Entite x; float p[3]; float avant, ici, voulu; int b; float t;  // comme on l'a trouvée ; comme elle est ; ce que le clip en veut ; dans la prise ; l'instant du choc
        int r = -1;                      // ses branches dans la prise
        std::vector<squelette::Os> repos;  // ses branches, comme on les a trouvées
        bool pliee = false;
    };
    std::unordered_map<uint8_t*, Verte> vertes;
    buissons::Fiches fiches;
    std::vector<decor::Vu> aVoirVertes;
    int buissonDe(const float* p) const {
        for (size_t i = 0; i < P->buissons.size(); i++) if (decor::carre(P->buissons[i].p, p) < 0.3f * 0.3f) return int(i);
        return -1;
    }
    int rameauDe(const float* p) const {
        for (size_t i = 0; i < P->rameaux.size(); i++) if (decor::carre(P->rameaux[i].p, p) < 0.3f * 0.3f) return int(i);
        return -1;
    }
    /// Une pose de ces branches, telle que la prise la garde. Faux : pas le même nombre d'os.
    bool branches(uint32_t ou, std::vector<squelette::Os>& v) const {
        const uint8_t* d = P->o.data() + ou;
        uint16_t taille;
        buissons::Rameau b;
        memcpy(&taille, d - 2, 2), memcpy(&b, d, sizeof b);
        if (b.n != v.size()) return false;
        const uint8_t *la = d + sizeof b, *c = la + (size_t(b.n) + 7) / 8, *fin = d + taille;
        for (int k = 0; k < b.n; k++) {
            v[size_t(k)].la = false;
            if (!(la[k / 8] >> (k % 8) & 1)) continue;
            if (c + sizeof(squelette::OsCourt) > fin) return false;
            squelette::OsCourt o;
            memcpy(&o, c, sizeof o), c += sizeof o;
            v[size_t(k)] = squelette::ouvrirOs(o, squelette::PAS_OBJET);
        }
        return true;
    }
    long rameauxPoses = 0;
    /// Les branches que quelqu'un écarte dans le clip.
    void remuer(squelette::Banque& b, squelette::Banque& ancienne) {
        static std::vector<squelette::Os> A, B;
        for (auto& [e, w] : vertes) {
            if (w.r < 0) continue;
            const float loin[3]{regard.x, regard.y, regard.z};
            const auto& q = P->rameaux[size_t(w.r)].poses;
            const auto it = std::upper_bound(q.begin(), q.end(), tv, [](float t, const auto& x) { return t < x.first; });
            const bool avant = P->tournage || it == q.begin();
            if ((avant && !w.pliee) || decor::carre(w.p, loin) > 90 * 90) continue;
            uint8_t* s = squelette::deGarde(w.x);
            if (!s) continue;
            if (w.repos.empty()) {
                squelette::Os o[squelette::OS_CARTE];
                int premiers = 0;
                const int n = squelette::lireDeLaCarte(e, o, squelette::OS_CARTE, &premiers, false);
                if (n < 2) continue;
                w.repos.assign(o, o + n);
            }
            const size_t n = w.repos.size();
            if (avant) { w.pliee = false, squelette::remettre(s, w.repos.data(), int(n)); continue; }
            A.resize(n), B.resize(n);
            const auto& x = *(it - 1);
            if (!branches(x.second, A)) continue;
            float k = 0;
            if (it != q.end() && it->first - x.first < 0.3f && branches(it->second, B)) k = std::clamp((tv - x.first) / std::max(1e-4f, it->first - x.first), 0.f, 1.f);
            squelette::Voulue& o = b.ajouter(s);
            if (o.os.size() < n) o.os.resize(n);
            o.n = int(n), o.objet = true, w.pliee = true, rameauxPoses++;
            for (size_t j = 0; j < n; j++)
                if (k > 0 && A[j].la && B[j].la) meler(A[j], B[j], k, o.os[j]);
                else o.os[j] = A[j];
            if (squelette::Voulue* v = ancienne.chercher(s); !v || !v->passee) squelette::remettre(s, o.os.data(), int(n));
        }
    }
    /// Une prise d'avant la 0.5.4 ne dit rien de ses plantes : celle que l'on trouve abîmée l'a été par la première voiture passée dessus, ou par ce qui
    /// a sauté tout près. Négatif : rien dans le clip ne l'explique.
    float instantDuChoc(const float* p) const {
        const auto [quand, d] = touche(*P, p, 0, P->duree);
        float t = d < 2.2f ? quand : -1;
        const auto retenir = [&](float x) { if (x > 0 && (t < 0 || x < t)) t = x; };
        for (const Racine& q : P->racines) if (q.eclatee && decor::carre(q.p, p) < 9 * 9) retenir(q.t);
        for (const Piste& a : P->pistes) {
            if (a.genre != prise::Voiture || a.voitures.empty() || carcasse(a.voitures.front().second)) continue;
            const auto v = std::find_if(a.voitures.begin(), a.voitures.end(), [](const auto& x) { return carcasse(x.second); });
            if (v == a.voitures.end()) continue;
            Vec o, r;
            placeA(a, v->first, o, r);
            if (const float c[3]{o.x, o.y, o.z}; decor::carre(c, p) < 9 * 9) retenir(v->first);
        }
        return t;
    }
    /// Chaque plante est telle qu'à cet instant du clip : entière avant le choc, dépouillée après.
    void verdir() {
        for (const decor::Vu& v : aVoirVertes) {
            Entite e{};
            if (!fiches.demander(v, &e) || !e) continue;
            auto it = vertes.find(v.e);
            if (it != vertes.end() && decor::carre(it->second.p, v.p) < 0.3f * 0.3f) continue;
            Verte w{e, {v.p[0], v.p[1], v.p[2]}, 1, 1, -1, buissonDe(v.p), -1};  // voulu : pas encore dit
            w.r = rameauDe(v.p);
            if (w.r >= 0 && !v.peut) buissons::reveiller(e);
            if (v.peut) w.avant = w.ici = std::clamp(buissons::sante(e), 0.f, 1.f);
            if (w.b < 0 && w.avant < 0.995f && !P->avecBuissons) w.t = instantDuChoc(v.p);
            vertes[v.e] = w;
        }
        aVoirVertes.clear();
        for (auto it = vertes.begin(); it != vertes.end();) {
            Verte& w = it->second;
            decor::Vu v{};
            if (!decor::voir(it->first, v) || decor::carre(v.p, w.p) > 0.3f * 0.3f) { it = vertes.erase(it); continue; }  // partie avec son coin de carte
            float voulu = 1;
            if (w.b >= 0) { for (const auto& [t, reste] : P->buissons[size_t(w.b)].etats) if (t <= tv || t < 0.3f) voulu = reste; else break; }
            else if (w.avant < 0.995f && (w.t < 0 ? !P->avecBuissons : tv >= w.t)) voulu = w.avant;
            if (voulu != w.voulu) w.voulu = voulu, w.ici = buissons::mettre(w.x, w.ici, voulu);
            ++it;
        }
    }
    // ---- ce qui casse sur place dans un objet de la carte (breakage.h)
    struct Casse { Entite x; uint8_t* e; bris::Tenue t; bool laisse = false; int rallumer = 0; };
    std::unordered_map<uint64_t, Casse> cassees;
    struct AVoir { decor::Vu v; bris::Masque vu; };
    std::vector<AVoir> aVoirCasses;
    std::vector<decor::Vu> morceauxLa;  // à l'ouverture, les morceaux par terre
    /// Un objet que le clip bouscule : jusqu'au choc, tant que c'est bien l'original que l'on voit.
    bool enPlace(const decor::Vu& v) const {
        const auto it = parIdentifiant.find(v.identifiant);
        if (it == parIdentifiant.end()) return true;
        const Racine& q = P->racines[size_t(it->second)];
        // Ses os ont plié : réparé, il les garde mais se dessine entier (fragments.h), et on le verrait debout après le choc.
        const auto plie = [&](const Racine& r) { return r.piste >= 0 && !P->pistes[size_t(r.piste)].poses.empty(); };
        for (int i = it->second, k = 0; i >= 0 && k < 64; k++) {
            const Racine& r = P->racines[size_t(i)];
            if (tv >= choc(r) || plie(r) || std::any_of(r.reprises.begin(), r.reprises.end(), [&](int x) { return plie(P->racines[size_t(x)]); })) return false;
            if ((i = r.suivante) == it->second) break;
        }
        return !q.cachee && !q.prise && q.joue < 0 && (q.t >= JAMAIS || (q.e == v.e ? !q.pied : P->bris.count(v.identifiant) != 0));
    }
    void regarderCasse(const decor::Vu& v, float d, bool premier) {
        if (!premier && d > bris::LOIN * bris::LOIN) return;
        if (bris::Masque k; bris::lire(v.e, k) && (k || P->bris.count(v.identifiant) || cassees.count(v.identifiant)) && enPlace(v)) aVoirCasses.push_back({v, k});
    }
    /// Il est entamé, mais seulement de ce que le clip y casse : ce n'est pas un pied, c'est encore lui que l'on voit.
    /// Ce que le joueur casse en filmant compte aussi, mais d'un poteau qui tombe plus tard dans le clip, c'est qu'il l'a pris avant lui.
    bool casseConnue(uint64_t identifiant, float t) const {
        const auto c = cassees.find(identifiant);
        return c != cassees.end() && !c->second.laisse && (c->second.t.siens ? t >= JAMAIS : P->avecBris || !c->second.t.appris.empty());
    }
    static bool tient(const Casse& c) { return c.x && (!place::g_resoudre || place::g_resoudre(&c.x) == c.e); }
    void briser(bool premier) {
        static const bris::Etats aucun;
        const int libres = aVoirCasses.empty() ? -1 : listes::numerosLibres();
        for (const auto& [v, vu] : aVoirCasses) {
            if (libres >= 0 && libres < NUMEROS && !cassees.count(v.identifiant)) continue;
            auto [it, neuf] = cassees.try_emplace(v.identifiant);
            Casse& c = it->second;
            const auto l = P->bris.find(v.identifiant);
            if (neuf || c.e != v.e || !tient(c)) {  // ou le jeu a rechargé son coin : il l'a remis entier
                bris::Etats appris = std::move(c.t.appris);
                c = {decor::numero(v.e), v.e}, c.t.appris = std::move(appris);
                if (!c.x) { cassees.erase(it); continue; }
                for (const auto& [t, b] : P->tirs) if (bris::pres(v.p, b.impact)) c.t.coups.push_back(t);
                // Il était tombé avant que le clip ne s'ouvre, et son morceau est encore là : deduire() s'en charge.
                c.laisse = premier && l == P->bris.end() && v.entame && std::any_of(morceauxLa.begin(), morceauxLa.end(), [&](const decor::Vu& x) { return x.modele == v.modele && decor::carre(x.p, v.p) < 12 * 12; });
            }
            if (c.laisse) continue;
            const bris::Geste g = c.t.suivre(l == P->bris.end() ? aucun : l->second, vu, {tv, tics, P->avecBris, avance(), c.t.su && bond(tv - c.t.tv), P->tournage, premier});
            if (c.rallumer && c.rallumer--) bris::lumieres(v.e, true);  // le jeu a pu la redire morte juste après : il regardait encore l'objet d'avant
            if (g == bris::Reparer) bris::reparer(c.x, v.e), bris::casser(c.x, v.e, c.t.remis), battantsVus.erase(v.e), c.rallumer = 3;
            else if (g == bris::Casser) bris::casser(c.x, v.e, c.t.voulu.sans(vu));
        }
        aVoirCasses.clear(), morceauxLa.clear();
    }
    /// Ce que le clip a cassé lui-même à cet instant dans cet objet : une piste qui s'y ajoute n'a pas à le redire.
    bris::Masque casseParLeClip(uint64_t identifiant) const {
        bris::Masque r;
        if (const auto l = P->bris.find(identifiant); l != P->bris.end()) r = bris::aLinstant(l->second, tv);
        if (const auto c = cassees.find(identifiant); c != cassees.end()) r = r | bris::aLinstant(c->second.t.appris, tv);
        return r;
    }
    void rendreCassees() {
        for (auto& [k, c] : cassees) {
            decor::Vu v{};
            bris::Masque ici;
            const auto r = parIdentifiant.find(k);
            if (c.laisse || (r != parIdentifiant.end() && P->racines[size_t(r->second)].t < JAMAIS) || !decor::voir(c.e, v) || v.identifiant != k || !tient(c) || !bris::lire(c.e, ici) || ici == c.t.avant) continue;
            if (ici.sans(c.t.avant)) bris::reparer(c.x, c.e), ici = {};
            bris::casser(c.x, c.e, c.t.avant.sans(ici));
        }
        cassees.clear();
    }
    // ---- les portes que la prise n'a pas vues s'ouvrir (doors.h)
    struct Battant { Entite x; uint64_t identifiant; std::vector<squelette::Os> avant, repos; portes::Course course; bool tenue = false, pose = false; };  // comme on l'a trouvée ; comme le clip la veut
    std::unordered_map<uint8_t*, Battant> battants;
    struct Regarde { uint64_t identifiant; ULONGLONG revoir; };
    std::unordered_map<uint8_t*, Regarde> battantsVus;  // objets déjà regardés : inutile d'y revenir, sauf ceux qui n'avaient pas encore de squelette
    std::vector<decor::Vu> aVoirBattants;
    int portesDevinees = 0;
    void deviner() {
        for (auto it = battants.begin(); it != battants.end();) {
            decor::Vu v{};
            if (decor::voir(it->first, v) && v.identifiant == it->second.identifiant) { ++it; continue; }
            battantsVus.erase(it->first), it = battants.erase(it);  // partie avec son coin de carte
        }
        size_t vus = 0;
        for (; vus < aVoirBattants.size() && vus < 400; vus++) {
            const decor::Vu& v = aVoirBattants[vus];
            squelette::Os o[squelette::OS_CARTE];
            int premiers = 0;
            const int n = squelette::lireDeLaCarte(v.e, o, squelette::OS_CARTE, &premiers, true);
            battantsVus[v.e] = {v.identifiant, n < 2 ? GetTickCount64() + 2000 : ~0ull};
            if (n < 2) continue;
            float b[2];
            if (!portes::battant(o, n, b)) continue;
            if (const auto q = parIdentifiant.find(v.identifiant); q != parIdentifiant.end())
                if (const int k = P->racines[size_t(q->second)].piste; k >= 0 && !P->pistes[size_t(k)].poses.empty()) continue;  // celle-là, la prise la connaît
            // Le clip dit comment elle était : le jeu l'a peut-être ouverte ou refermée depuis.
            const float ici = portes::angle(o);
            if (const auto q = P->portes.find(v.identifiant); q != P->portes.end()) {
                if (std::fabs(q->second - ici) < 0.02f) continue;
                Battant w{decor::numero(v.e), v.identifiant};
                if (!w.x || squelette::lireDeLaCarte(v.e, o, squelette::OS_CARTE, &premiers, false) != n) continue;
                w.avant.assign(o, o + n), w.repos = w.avant, w.tenue = true;
                float* g = w.repos[portes::GOND].q;
                g[0] = g[1] = 0, g[2] = std::sin(q->second / 2), g[3] = std::cos(q->second / 2);
                battants[v.e] = std::move(w);
                continue;
            }
            // Un clip d'avant n'en dit rien : si quelqu'un la franchit fermée, elle s'ouvre. Le battant, dans le monde :
            const float x = v.axes[0] * b[0] - v.axes[1] * b[1], y = v.axes[1] * b[0] + v.axes[0] * b[1], l = std::hypot(x, y);
            if (l < 0.5f) continue;
            std::vector<std::vector<portes::Pas>> gens;
            for (const Piste& p : P->pistes) {
                if (p.genre != prise::Ped || p.ecartee || p.cles.size() < 2) continue;
                std::vector<portes::Pas> q;
                for (size_t i = 0; i < p.cles.size();) {
                    const Cle& c = p.cles[i];
                    const float dx = c.p[0] - v.p[0], dy = c.p[1] - v.p[1], dz = c.p[2] - v.p[2], d2 = dx * dx + dy * dy;
                    if (d2 > 9 * 9 && i + 16 < p.cles.size() && p.cles[i + 16].t - c.t < 0.6f) { i += 16; continue; }
                    if (d2 < portes::PORTEE * portes::PORTEE && dz > 0.1f && dz < 1.9f) q.push_back({c.t, (dx * x + dy * y) / l, (dy * x - dx * y) / l});
                    i++;
                }
                if (portes::franchit(q, l)) gens.push_back(std::move(q));
            }
            if (gens.empty()) continue;
            Battant w{decor::numero(v.e), v.identifiant, {}, {}, portes::ouvrir(gens, l)};
            const int m = squelette::lireDeLaCarte(v.e, o, squelette::OS_CARTE, &premiers, false);
            if (!w.x || m != n || w.course.empty()) continue;
            w.avant.assign(o, o + m), w.repos = w.avant, battants[v.e] = std::move(w), portesDevinees++;
        }
        aVoirBattants.clear();
    }
    void battre(squelette::Banque& b, squelette::Banque& ancienne) {
        for (auto& [e, w] : battants) {
            if (P->tournage) { if (std::exchange(w.pose, false)) rouvrir(w); continue; }  // la partie est vive : c'est lui qui la pousse
            const float a = portes::aLinstant(w.course, tv);
            if (a == 0 && !w.pose && !w.tenue) continue;
            uint8_t* s = squelette::deGarde(w.x);
            if (!s) continue;
            const int n = int(w.repos.size());
            squelette::Voulue& o = b.ajouter(s);
            if (int(o.os.size()) < n) o.os.resize(size_t(n));
            o.n = n, o.objet = true;
            std::copy(w.repos.begin(), w.repos.end(), o.os.begin());
            const float z[4]{0, 0, std::sin(a / 2), std::cos(a / 2)};
            float q[4];
            squelette::multiplier(z, w.repos[portes::GOND].q, q), memcpy(o.os[portes::GOND].q, q, 16);
            w.pose = a != 0 || w.tenue;
            if (squelette::Voulue* v = ancienne.chercher(s); !v || !v->passee) squelette::remettre(s, o.os.data(), n);
        }
    }
    void fermerPortes() {
        for (auto& [e, w] : battants) if (w.pose && !decor::defaitGarde(e)) rouvrir(w);
        battants.clear(), battantsVus.clear();
    }
    /// Le jeu la retrouve comme il l'avait laissée.
    static void rouvrir(const Battant& w) {
        if (uint8_t* s = vh::appel<bool>(jeu::DOES_ENTITY_EXIST, w.x) ? squelette::deGarde(w.x) : nullptr) squelette::remettre(s, w.avant.data(), int(w.avant.size()));
    }
    /// La relecture finie, la rue garde ses plantes comme on les avait trouvées.
    void rendreVertes() {
        for (auto& [e, w] : vertes) {
            decor::Vu v{};
            if (!decor::voir(e, v) || decor::carre(v.p, w.p) > 0.3f * 0.3f) continue;
            if (w.pliee) if (uint8_t* s = vh::appel<bool>(jeu::DOES_ENTITY_EXIST, w.x) ? squelette::deGarde(w.x) : nullptr) squelette::remettre(s, w.repos.data(), int(w.repos.size()));
            buissons::mettre(w.x, w.ici, w.avant);
        }
        vertes.clear();
    }
    /// L'objet intact que le jeu a remis est caché dès que la prise montre le sien, et ce que l'on a cassé en dehors de la prise ne se
    /// voit pas pendant la relecture.
    void decors() {
        for (; racinesVues < P->racines.size(); racinesVues++)
            if (const uint64_t k = P->racines[racinesVues].identifiant; k && P->racines[racinesVues].tete < 0) parIdentifiant.emplace(k, int(racinesVues));
        for (; bagagesVus < P->bagages.size(); bagagesVus++) parBagage.emplace(P->bagages[bagagesVus].identifiant, int(bagagesVus));
        const float c[3]{regard.x, regard.y, regard.z};
        const ULONGLONG m = GetTickCount64();
        std::vector<std::pair<uint8_t*, int>> neufs;  // un objet du jeu, et sa racine (-1 : inconnu de la prise)
        constexpr uint32_t PARTS = 4;
        const bool premier = tics == 0;
        if (premier) preparerFixes();
        if (premier) {  // savoir ce qui est une plante avant de juger ce que la prise ne connaît pas
            std::vector<decor::Vu> l;
            decor::parcourir([&](const decor::Vu& v) { if (v.peut && buissons::debout(v) && decor::carre(v.p, c) < 120 * 120) l.push_back(v); });
            for (const decor::Vu& v : l) fiches.demander(v);
        }
        decor::parcourir([&](const decor::Vu& v) {
            if (v.endormi) return;
            if (premier && !v.identifiant && v.peut) morceauxLa.push_back(v);
            if (v.identifiant) {
                regarderCasse(v, decor::carre(v.p, c), premier);
                if (v.peut && decor::carre(v.p, c) < 60 * 60)
                    if (const auto it = battantsVus.find(v.e); it == battantsVus.end() || it->second.identifiant != v.identifiant || m > it->second.revoir) aVoirBattants.push_back(v);
                if (const auto [b, z] = parBagage.equal_range(v.identifiant); b != z && std::none_of(b, z, [&](const auto& x) { return P->bagages[size_t(x.second)].e == v.e; })) aVoirBagages.push_back(v.e);
                if (auto it = parIdentifiant.find(v.identifiant); it != parIdentifiant.end())
                    if (Racine& q = P->racines[size_t(it->second)]; q.e != v.e) neufs.push_back({v.e, it->second});
                return;
            }
            if (decor::carre(v.p, c) > 120 * 120) return;
            if (buissons::debout(v) && fiches.dit(v) != 0 && (v.peut || (!P->buissons.empty() && buissonDe(v.p) >= 0) || (!P->rameaux.empty() && rameauDe(v.p) >= 0)) && !vertes.count(v.e)) return aVoirVertes.push_back(v);
            if (vertes.count(v.e) || (buissons::debout(v) && fiches.dit(v) == 1)) return;
            for (auto [it, fin] = parModele.equal_range(v.modele); it != fin; ++it)
                if (Racine& q = P->racines[size_t(it->second)]; !q.e && decor::carre(v.p, q.p) < 0.3f * 0.3f) { neufs.push_back({v.e, it->second}); return; }
            if (!v.peut) {
                if (const std::vector<int>* l = fixes_.empty() ? nullptr : grilleFixes.la(v.p))
                    for (const int i : *l) if (!fixes_[size_t(i)].vu && decor::carre(v.p, fixes_[size_t(i)].p) < fixes::PRES * fixes::PRES) aVoirFixes.push_back({v.e, i});
                if (!fichesFixes.empty() && fichesFixes.count(v.modele) && jumeaux.size() < JUMEAUX) aVoirJumeaux.push_back(v.e);
                return;
            }
            auto [it, neuf] = inconnus.try_emplace(v.e, m);
            if (P->tournage && neuf && !premier) it->second = 0;  // il vient de le casser : c'est à sa piste
            if (premier) it->second = 1, neuf = false;  // ViceCut n'a encore rien créé pour cette prise
            // Un objet que ViceCut est en train de créer passe aussi par là : on attend de savoir s'il est à nous.
            const bool venu = P->version >= 7 && it->second > 1;
            if (!neuf && it->second && m - it->second > (venu ? 1200u : 3000u)) it->second = 0, neufs.push_back({v.e, venu ? -2 : -1});
        }, premier ? 0 : morceau++ % PARTS, premier ? 1 : PARTS);
        verdir(), briser(premier), deviner(), tenirFixes();
        for (auto [e, r_] : neufs) {
            const Entite x = decor::numero(e);
            const auto dit = [&](int k) { if (r_ >= 0) P->racines[size_t(r_)].refus = k; return true; };
            if ((!x && dit(1)) || (parEntite.count(cle(x)) && dit(2))) continue;  // il joue son propre rôle
            // Un arbre frôlé se met à pouvoir bouger : toujours debout, c'est celui de la carte. Caché, le palmier disparaissait au passage de Jason.
            if (decor::Vu v{}; r_ < 0 && decor::fiche(x, v) && v.axes[5] > 0.8f && vegetaux::arbre(vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x))) continue;
            if ((duFil(x) && dit(3)) || (jumelle(x) && dit(4))) continue;  // le fil d'une laisse : pris pour un objet du jeu absent du clip, il était caché à chaque image
            if (mannequins::en(vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x)) && dit(5)) continue;
            if (chargementLaisse(x) && dit(7)) {  // encore dans son véhicule : rejugé plus tard, au cas où il en tombe
                if (r_ < 0 && !P->tournage) inconnus[e] = m;
                continue;
            }
            if (r_ >= 0 && P->racines[size_t(r_)].hote >= 0 && vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, x) && dit(7)) continue;
            // Le chargement que le jeu a mis dans une de nos voitures est au même endroit que celui de la prise : pris pour l'objet de la carte d'où celui-ci venait, il
            // était montré et caché tour à tour. C'était la bouée d'un pickup garé. suivreChargements s'en occupe.
            if (r_ >= 0 && vh::appel<bool>(jeu::IS_ENTITY_ATTACHED, x) && parEntite.count(cle(vh::appel<Entite>(jeu::GET_ENTITY_ATTACHED_TO, x))) && dit(6)) continue;
            if (r_ >= 0) {
                Racine& q = P->racines[size_t(r_)];
                rendre(q);
                q.e = e, q.carte = x;
            } else if (vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x))) r_ == -2 ? intrus(x) : void(horsPrise(x));  // un bout de carrosserie
            // La prise note tout ce qui se voit autour du joueur : ce qu'elle ne connaît pas, c'est le jeu qui vient de l'ajouter. Les sacs dont il charge
            // une camionnette recréée tombaient sur la route.
            else if (r_ == -2) intrus(x);
            else aRedresser.push_back(x);
        }
        if (m - cherchees > 500) cherchees = m, deduire(), recoller();
        for (Racine& q : P->racines) {
            if (!q.carte) continue;
            decor::Vu v{};
            if (!decor::voir(q.e, v) || v.identifiant != q.identifiant || v.endormi) { q.refus = 10 + int(v.endormi), rendre(q); continue; }  // rendormi ou parti : retrouvé à son retour
            const int w = q.suivante >= 0 || q.couche ? premiere(int(&q - P->racines.data())) : int(&q - P->racines.data());  // qui l'a touché le premier
            int actif = w;
            bool revenu = false;  // le jeu l'a remis debout depuis, dans le clip
            if (w >= 0)
                for (const int k : P->racines[size_t(w)].reprises) {
                    if (tv >= choc(P->racines[size_t(k)])) { actif = k; continue; }
                    const Racine& a = P->racines[size_t(actif)];
                    revenu = tv >= choc(a) && a.piste >= 0 && tv >= P->pistes[size_t(a.piste)].fin;
                    break;
                }
            const Racine& f = actif >= 0 ? P->racines[size_t(actif)] : q;
            Piste* p = f.piste >= 0 ? &P->pistes[size_t(f.piste)] : nullptr;
            if (P->version == 6 && p && !q.revue) replanter(q, *p, v);
            if (float x; q.taille == SANS_TAILLE && place::lireTaille(q.e, x)) q.taille = x;
            if (p) noterTeinte(q, *p);
            const bool plie = p && !p->poses.empty() && !droit(*p, v.e);
            q.debout = !plie && decor::carre(v.p, q.p) < 0.1f * 0.1f;  // sinon quelqu'un l'a bousculé depuis : le nôtre le remplace d'un bout à l'autre
            q.pied = v.entame && (!p || p->poses.empty()) && !casseConnue(q.identifiant, f.t);  // le pied reste : notre objet, entier, se pose dessus jusqu'au choc
            if (P->tournage && !q.prise) {  // il le touche avant que le clip ne le fasse : celui du clip s'efface, le vrai tombe
                if (q.debout && !q.pied) q.entiere = true;
                else if (q.entiere && w >= 0 && tv < choc(f)) {
                    q.prise = true;
                    for (int i = q.suivante; i >= 0 && &P->racines[size_t(i)] != &q; i = P->racines[size_t(i)].suivante) P->racines[size_t(i)].prise = true;
                }
            }
            if (q.joue >= 0 && q.joue != f.piste) laisserOriginal(q);
            jouerOriginal(q, p, w, plie);
            const bool cacher = q.joue >= 0 || q.prise || w < 0 || revenu || (q.pied && f.t > -1) ? false : f.eclatee ? tv >= choc(f) || !q.debout : p ? p->acteur >= 0 && (tv >= choc(f) || !q.debout) : tv >= f.t;
            if (cacher != q.cachee) q.cachee = cacher, vh::appel(jeu::SET_ENTITY_VISIBLE, q.carte, !cacher);
            // Caché mais encore solide, il retenait en l'air les tôles de l'explosion : elles restaient posées sur la pompe que l'on ne voit plus.
            if (cacher != q.arretee) arreter(q, cacher);
        }
        if (!P->racines.empty())
            if (const Racine& q = P->racines[dites++ % P->racines.size()]; q.cachee && laCarte(q)) vh::appel(jeu::SET_ENTITY_VISIBLE, q.carte, false);
    }
    /// La carte peint ses objets : un même modèle existe en plusieurs couleurs, et celui que l'on crée a la première. Le battant rouge d'une supérette devenait
    /// blanc dès qu'une voiture le touchait.
    /// Les prises d'avant n'en disent rien : on lit l'original tant qu'il est là. Seul `tenirObjet` peint.
    void noterTeinte(Racine& q, Piste& p) {
        if (p.teinte >= 0 || GetTickCount64() < q.teinteA) return;
        q.teinteA = GetTickCount64() + 1000;  // à peine chargé, le jeu ne l'a peut-être pas encore peint
        if (!laCarte(q)) return;
        if (const int c = vh::appel<int>(jeu::GET_OBJECT_TINT_INDEX, q.carte); c > 0) p.teinte = c, q.teinteA = 0;
    }
    void teindre(Acteur& a, int teinte) {
        // Peint avant d'être dessiné, il reprend la première couleur : on y revient tant qu'il ne l'a pas gardée.
        if (!teinte && !(a.teint == a.e)) return;
        if (vh::appel<int>(jeu::GET_OBJECT_TINT_INDEX, a.e) != teinte) a.teint = a.e, vh::appel(jeu::SET_OBJECT_TINT_INDEX, a.e, teinte);
    }
    /// Un modèle sur quelques-uns (un poteau, pas le panneau d'à côté) naît sans physique quand c'est ViceCut qui le crée, donc sans squelette : sa copie ne
    /// peut ni plier ni tomber. L'objet du jeu, lui, en a un : il joue son propre rôle, et la copie reste cachée. Sauf si le jeu en a déjà détaché un morceau.
    void jouerOriginal(Racine& q, Piste* p, int w, bool plie) {
        const auto muette = [&] {
            const Acteur* a = p->acteur >= 0 ? &acteurs[size_t(p->acteur)] : nullptr;
            return a && a->e && a->cree && a->gele && (a->brise || !squelette::deGarde(a->e));
        };
        const auto immobile = [&] {
            if (p->immobile < 0) p->immobile = std::all_of(p->cles.begin(), p->cles.end(), [&](const Cle& c) { return decor::carre(c.p, q.p) < 0.05f * 0.05f; });
            return p->immobile == 1;
        };
        const bool oui = p && !p->poses.empty() && !P->tournage && !q.prise && w >= 0 && immobile() && (q.joue >= 0 || (!plie || p->arraches.empty())) && muette();
        if (oui == (q.joue >= 0)) return;
        if (!oui) return laisserOriginal(q);
        squelette::Os v[squelette::OS_CARTE];
        int premiers = 0;
        const int n = squelette::lireDeLaCarte(q.e, v, squelette::OS_CARTE, &premiers, false);
        if (p->droit.empty()) deballer(*P, *p, 0, p->droit);
        if (n < 2 || size_t(n) != p->droit.size()) return;
        q.osAvant.assign(v, v + n), q.joue = int(p - P->pistes.data()), p->original = q.carte, originaux++;
    }
    int originaux = 0;
    /// L'objet de la carte est-il encore là, et entier (decor::defait) ?
    static bool laCarte(const Racine& q) { return q.carte && !decor::defaitGarde(q.e) && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q.carte); }
    void laisserOriginal(Racine& q) {
        if (q.joue < 0) return;
        P->pistes[size_t(std::exchange(q.joue, -1))].original = {};
        if (uint8_t* s = laCarte(q) ? squelette::deGarde(q.carte) : nullptr) squelette::remettre(s, q.osAvant.data(), int(q.osAvant.size()));
    }
    /// L'objet E du jeu a-t-il ses os comme ils étaient avant que la prise ne les voie plier ?
    bool droit(Piste& p, uint8_t* e) const {
        if (p.droit.empty()) deballer(*P, p, 0, p.droit);
        squelette::Os q[squelette::OS_CARTE];
        int premiers = 0;
        const int n = squelette::lireDeLaCarte(e, q, squelette::OS_CARTE, &premiers, false);
        return n < 2 || size_t(n) != p.droit.size() || squelette::ecart(q, p.droit.data(), n) < 0.04f;
    }
    /// Pendant l'ajout d'une piste, un objet que le clip a déjà fait tomber est caché, et on passe au travers.
    static void arreter(Racine& q, bool oui) {
        q.arretee = oui;
        vh::appel(jeu::SET_ENTITY_COLLISION, q.carte, !oui, !oui, false), vh::appel(jeu::FREEZE_ENTITY_POSITION, q.carte, oui);
    }
    /// L'objet du jeu redevient visible et n'est plus suivi.
    void rendre(Racine& q) {
        laisserOriginal(q);
        if (q.arretee && laCarte(q)) arreter(q, false);
        q.arretee = false;
        if (q.cachee && laCarte(q)) vh::appel(jeu::SET_ENTITY_VISIBLE, q.carte, true);
        q.e = nullptr, q.carte = {}, q.cachee = q.debout = false;
    }
    int horsPrise(const Entite& x) {
        const int k = acteurDe(x, prise::Objet, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, x));
        Acteur& a = acteurs[size_t(k)];
        a.horsPrise = a.decor = true;
        montrer(a, false);
        return k;
    }
    /// La version 6 notait où était l'objet juste après le choc : celui que le jeu a remis intact dit où il était vraiment.
    void replanter(Racine& q, Piste& p, const decor::Vu& v) {
        q.revue = true;
        float r_[3];
        if (!q.ajoutee || p.cles.size() < 3 || decor::carre(v.p, q.p) < 0.1f * 0.1f || decor::carre(v.p, q.p) > 8 * 8 || !decor::angles(v.e, r_)) return;
        memcpy(q.p, v.p, 12), memcpy(q.r, r_, 12);
        for (int k = 0; k < 2; k++) memcpy(p.cles[size_t(k)].p, q.p, 12), memcpy(p.cles[size_t(k)].r, q.r, 12);
        deduites++;
    }
    /// Le joueur passait-il tout près d'un endroit à cet instant ?
    bool joueurPres(const float* o, float quand) const {
        for (const Piste& p : P->pistes) {
            if (!p.joueur || p.cles.empty()) continue;
            auto it = std::lower_bound(p.cles.begin(), p.cles.end(), quand, [](const Cle& c, float x) { return c.t < x; });
            return decor::carre((it == p.cles.end() ? p.cles.back() : *it).p, o) < 12 * 12;
        }
        return false;
    }
    /// Jusqu'à la 1.21.0, l'enregistrement voyait le morceau d'un poteau cassé jusqu'à une seconde après le choc, loin de son pied : sans
    /// original, ou avec celui du poteau suivant. On cherche les originaux qu'un véhicule a touchés juste avant, et chaque morceau prend
    /// le premier touché. Tant que la carte n'est pas chargée à cet endroit, on y revient.
    std::vector<int> aRecoller;
    bool recolles = false;
    int relectures = 0;
    void recoller() {
        if (!recolles) {
            recolles = true;
            for (size_t i = 0; P->version >= 6 && i < P->pistes.size(); i++) {
                const Piste& p = P->pistes[i];
                if (p.genre != prise::Objet || p.ecartee || p.arme || p.eclatDe >= 0 || p.vue <= 0.3f || p.cles.size() <= p.ajoutees || (p.porteur >= 0 && p.porte[p.ajoutees])) continue;
                if (p.racine >= 0) {
                    const Racine& q = P->racines[size_t(p.racine)];
                    if (q.exacte || !q.identifiant || decor::carre(q.p, p.cles[p.ajoutees].p) < 0.5f * 0.5f) continue;
                }
                aRecoller.push_back(int(i));
            }
            std::sort(aRecoller.begin(), aRecoller.end(), [&](int a, int b) { return P->pistes[size_t(a)].vue < P->pistes[size_t(b)].vue; });
        }
        if (aRecoller.empty() || relectures++ > 120) return;
        struct Touche { decor::Vu v; uint64_t modele; float t; bool pris; };
        std::vector<Touche> touches;
        const float t0 = P->pistes[size_t(aRecoller.front())].vue - 2, t1 = P->pistes[size_t(aRecoller.back())].vue + 0.1f;
        std::vector<char> chargee(aRecoller.size(), 0);
        std::vector<decor::Vu> cartes;
        decor::parcourir([&](const decor::Vu& v) {
            if (!v.identifiant || !v.peut) return;
            bool pres = false;
            for (size_t i = 0; i < aRecoller.size(); i++) {
                const Piste& p = P->pistes[size_t(aRecoller[i])];
                if (decor::carre(v.p, p.cles[p.ajoutees].p) < 60 * 60) pres = true, chargee[i] = 1;
            }
            if (pres) cartes.push_back(v);
        });
        for (const decor::Vu& v : cartes) {
            const auto [quand, mieux] = touche(*P, v.p, t0, t1);
            // Au plus près : un pied cassé, sous la voiture ou à côté ; un original remis debout, sous la voiture.
            if (mieux > (v.entame || v.endormi ? 2.6f : 1.3f)) continue;
            if (const Entite e = decor::numero(v.e)) touches.push_back({v, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), quand, false});
        }
        std::sort(touches.begin(), touches.end(), [](const Touche& a, const Touche& b) { return a.t < b.t; });
        // Un choc déjà bien attribué ne sert pas deux fois.
        for (const Racine& q : P->racines)
            if (q.identifiant && q.piste >= 0 && std::find(aRecoller.begin(), aRecoller.end(), q.piste) == aRecoller.end() && (q.eclatee || bougee(P->pistes[size_t(q.piste)])))
                for (Touche& c : touches) if (c.v.identifiant == q.identifiant) c.pris = true;
        std::vector<int> reste;
        for (size_t i = 0; i < aRecoller.size(); i++) {
            const int k = aRecoller[i];
            Piste& p = P->pistes[size_t(k)];
            if (!chargee[i]) { reste.push_back(k); continue; }
            Touche* c = nullptr;
            for (Touche& x : touches) {
                const float T = p.vue - x.t, d = std::sqrt(decor::carre(x.v.p, p.cles[p.ajoutees].p));
                if (x.pris || x.modele != p.modele || T < -0.1f || T > 1.5f || d > 45 * std::max(T, 0.05f) + 2.5f) continue;
                c = &x;
                break;
            }
            float r_[3];
            if (!c || !decor::angles(c->v.e, r_)) continue;
            c->pris = true;
            if (p.racine >= 0 && P->racines[size_t(p.racine)].identifiant == c->v.identifiant) continue;
            replacer(k, *c, r_);
        }
        aRecoller = std::move(reste);
    }
    static bool bougee(const Piste& p) {
        return std::any_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return decor::carre(c.p, p.cles.front().p) > 0.3f * 0.3f; });
    }
    int recollees = 0;
    template <class T>
    void replacer(int k, const T& c, const float* r_) {
        Piste& p = P->pistes[size_t(k)];
        p.cles.erase(p.cles.begin(), p.cles.begin() + std::ptrdiff_t(p.ajoutees));
        if (p.porteur >= 0) p.dedans.erase(p.dedans.begin(), p.dedans.begin() + std::ptrdiff_t(p.ajoutees)), p.porte.erase(p.porte.begin(), p.porte.begin() + std::ptrdiff_t(p.ajoutees));
        p.ajoutees = 0, p.debut = p.vue;
        if (p.racine >= 0) {  // son ancien original n'a rien à voir avec lui
            Racine& vieux = P->racines[size_t(p.racine)];
            rendre(vieux), parIdentifiant.erase(vieux.identifiant), vieux.identifiant = 0, vieux.piste = -1, vieux.t = 1e9f, vieux.rangee = true;
        }
        Racine q;
        q.identifiant = c.v.identifiant, q.piste = k, q.t = std::min(c.t, p.vue), q.exacte = true;
        memcpy(q.p, c.v.p, 12), memcpy(q.r, r_, 12);
        P->racines.push_back(q);
        if (!unSeul(*P, int(P->racines.size()) - 1)) { racinesVues = P->racines.size(); return; }
        enraciner(*P, k, int(P->racines.size()) - 1);
        parIdentifiant[q.identifiant] = int(P->racines.size()) - 1, racinesVues = P->racines.size(), recollees++;
        if (journal) journal(L"objet cassé : la piste " + std::to_wstring(p.id) + L", vue à " + std::to_wstring(p.vue) + L" s, vient de l'original touché à " + std::to_wstring(c.t) + L" s");
    }
    /// Une prise d'avant la version 6 ne dit pas d'où venait un objet arrivé en route : l'original du même modèle, tout près. S'il
    /// n'y en a pas et que le joueur vient de le heurter, il était déjà là, à l'endroit où la prise le découvre.
    void deduire() {
        std::vector<decor::Recherche> q;
        std::vector<int> qui;
        for (size_t i = 0; P->version < 6 && i < P->pistes.size() && q.size() < 64; i++) {
            Piste& p = P->pistes[i];
            if (p.genre != prise::Objet || p.ecartee || p.racine >= 0 || p.acteur < 0 || p.recherches >= 10 || p.cles.empty()) continue;
            decor::Vu v{};
            if (!decor::fiche(acteurs[size_t(p.acteur)].e, v)) continue;
            p.recherches++;
            q.push_back({v.modele, {p.cles[0].p[0], p.cles[0].p[1], p.cles[0].p[2]}, p.debut > 0.3f ? 5.f : 0.5f, {}}), qui.push_back(int(i));
        }
        const size_t pistes = q.size();
        const std::vector<Entite> inconnus_ = std::exchange(aRedresser, {});
        for (size_t i = 0; i < inconnus_.size(); i++) {
            decor::Vu v{};
            if (decor::fiche(inconnus_[i], v)) q.push_back({v.modele, {v.p[0], v.p[1], v.p[2]}, 12, {}}), qui.push_back(int(i));
        }
        // Celles qui n'ont pas d'identifiant se reconnaissent au modèle, que l'acteur nous donne.
        for (size_t i = 0; i < P->racines.size(); i++) {
            Racine& r_ = P->racines[i];
            if (r_.identifiant || r_.rangee || r_.piste < 0 || P->pistes[size_t(r_.piste)].acteur < 0) continue;
            decor::Vu v{};
            if (decor::fiche(acteurs[size_t(P->pistes[size_t(r_.piste)].acteur)].e, v)) r_.rangee = true, parModele.emplace(v.modele, int(i));
        }
        if (q.empty()) return;
        decor::origines(q.data(), q.size());
        for (size_t i = 0; i < q.size(); i++) {
            const decor::Origine& o = q[i].o;
            if (Piste* p = i < pistes && !o.e ? &P->pistes[size_t(qui[i])] : nullptr; p && p->debut > 0.3f && joueurPres(p->cles[0].p, p->debut) && !coffreAVenir(*P, *p)) {
                // Il y était sûrement déjà. Mais ce qu'un véhicule porte n'est pas là avant lui : un chargement flottait seul au-dessus de la route.
                const float des = p->porteur >= 0 && p->porte[0] ? P->pistes[size_t(p->porteur)].debut : 0.0f;
                if (des < p->debut) p->debut = des, p->recherches = 10, deduites++;
            }
            if (!o.e) {
                if (i >= pistes && P->version >= 7) horsPrise(inconnus_[size_t(qui[i])]), redresses++;  // déjà là à l'ouverture, et inconnu de la prise
                continue;
            }
            if (i < pistes) {
                if (parIdentifiant.count(o.identifiant)) continue;  // déjà l'original d'un autre
                Racine r_;
                r_.identifiant = o.identifiant, r_.piste = qui[i], r_.t = P->pistes[size_t(qui[i])].debut;
                memcpy(r_.p, o.p, 12), memcpy(r_.r, o.r, 12);
                P->racines.push_back(r_), deduites++;
                enraciner(*P, qui[i], int(P->racines.size()) - 1);
                parIdentifiant.emplace(o.identifiant, int(P->racines.size()) - 1), racinesVues = P->racines.size();
            } else {
                Acteur& a = acteurs[size_t(horsPrise(inconnus_[size_t(qui[i])]))];
                if (o.endormi) tenirObjet(a), poser(a, Vec{o.p[0], o.p[1], o.p[2], 0}, Vec{o.r[0], o.r[1], o.r[2], 0}), montrer(a, true);
                redresses++;  // sinon le jeu a déjà remis l'original : le morceau reste caché
            }
        }
    }

    // ---- les gestes
    /// Un conducteur filmé de près, mais qui était loin à l'enregistrement : le jeu n'animait alors que 64 à 169 de ses 824 os, et ses mains flottaient à
    /// côté du volant, les autres os suivant ce que le jeu lui faisait faire. On les prend dans sa pose complète la plus proche dans la prise, au
    /// même siège ; entre deux, on passe de l'une à l'autre. Les os notés restent ceux de l'instant.
    static constexpr int OS_RICHE = 300;
    static constexpr float SE_POSE = 0.4f, RICHE_LOIN = 10;
    static void chercherRiches(const Prise& Q, Piste& p) {
        p.richesVues = true;
        std::vector<char> la;
        int combien = 0;
        for (size_t i = 0; i < p.poses.size(); i++) {
            const uint8_t* d = Q.o.data() + p.poses[i].ou;
            uint16_t taille, n;
            memcpy(&taille, d - 2, 2), memcpy(&n, d + 4, 2);
            if (n > squelette::MAX_OS || size_t(9 + (n + 7) / 8) > taille) continue;
            if (d[8] || la.size() != n) la.assign(n, 0), combien = 0;
            for (int k = 0; k < n && k < p.premiers; k++) if ((d[9 + k / 8] >> (k % 8) & 1) && !la[size_t(k)]) la[size_t(k)] = 1, combien++;
            if (combien < OS_RICHE) continue;
            if (p.riches.empty() || p.riches.back().fin + 1 != int(i)) p.riches.push_back({int(i), int(i), int(i)});
            Riche& r = p.riches.back();
            if (p.poses[size_t(r.pose)].t < p.poses[size_t(r.debut)].t + SE_POSE) r.pose = int(i);  // le jeu met un instant à lui poser les mains
            r.fin = int(i);
        }
    }
    static const EtatPed* etatVers(const Piste& p, float t) {
        const EtatPed* r = p.peds.empty() ? nullptr : &p.peds.front().second;
        for (auto& x : p.peds) { if (x.first > t) break; r = &x.second; }
        return r;
    }
    /// Le même corps, dans une autre piste qui l'a vu de près : pour qui n'a jamais été vu qu'en partie. Une piste regardée par image.
    int jumeau(Piste& p) {
        if (p.jumeau != -2) return p.jumeau;
        for (size_t k = 0; k < P->pistes.size(); k++) {
            Piste& q = P->pistes[k];
            if (&q == &p || q.genre != prise::Ped || q.modele != p.modele || q.premiers != p.premiers || q.poses.empty()) continue;
            if (!q.richesVues) {
                if (std::exchange(richesA, images) == images) return -1;
                chercherRiches(*P, q);
            }
            if (!q.riches.empty()) return p.jumeau = int(k);
        }
        return p.jumeau = -1;
    }
    /// Un conducteur que la prise n'a jamais vu de près : les mains d'un autre, au volant du même modèle, sinon d'un véhicule quelconque. Ses bras, il les a :
    /// seuls ses doigts et ses poignets suivaient l'animation du jeu, à côté du volant. Une piste regardée par image.
    int mainsDe(Piste& p, uint32_t voiture) {
        if (p.mainsAuto == voiture && p.mains != -2) return p.mains;
        const auto mien = P->parId.find(voiture);
        const uint64_t modele = mien == P->parId.end() ? 0 : P->pistes[size_t(mien->second)].modele;
        const auto genre = modele ? sorte(modele) : sorte(0);
        int autre = -1, autrePose = -1;
        for (size_t k = 0; k < P->pistes.size(); k++) {
            Piste& q = P->pistes[k];
            if (&q == &p || q.genre != prise::Ped || q.joueur || q.premiers != p.premiers || q.poses.empty() || std::none_of(q.peds.begin(), q.peds.end(), [](const auto& x) { return x.second.place == -1 && x.second.voiture; })) continue;
            if (!q.richesVues) {
                if (std::exchange(richesA, images) == images) return -1;
                chercherRiches(*P, q);
            }
            for (const Riche& x : q.riches) {
                const EtatPed* e = etatVers(q, q.poses[size_t(x.pose)].t);
                const auto v = e && e->place == -1 && !e->mort ? P->parId.find(e->voiture) : P->parId.end();
                if (v == P->parId.end()) continue;
                const uint64_t m = P->pistes[size_t(v->second)].modele;
                if (m == modele) return p.mainsAuto = voiture, p.mainsPose = x.pose, p.mains = int(k);
                if (autre < 0 && sorte(m) == genre) autre = int(k), autrePose = x.pose;
            }
        }
        return p.mainsAuto = voiture, p.mainsPose = autrePose, p.mains = autre;
    }
    /// Vrai si p.riche complète la pose de cet instant. Un conducteur : ses mains, dans une pose du même siège. Les autres, de près : leur visage, leurs doigts et
    /// leurs orteils. De loin, la prise n'a que 64 à 215 de leurs 560 os ; les autres suivaient l'animation que le jeu donnait à la copie, et des policiers
    /// avaient les yeux et les dents hors du visage, la pointe des pieds pliée vers le haut.
    bool completer(const Acteur& a, Piste& p, int i, float loin2) {
        if (!a.cree || p.genre != prise::Ped || p.joueur || p.avant.size() < 400 || (g_essai & 8192)) return false;
        const bool conduit = a.auto_ >= 0 && a.place == -1;
        if (!conduit && loin2 > 35 * 35) return false;
        if (!p.richesVues) {
            if (std::exchange(richesA, images) == images && !conduit) return false;
            chercherRiches(*P, p);
        }
        int de = -1;
        if (p.riches.empty() && !conduit && (de = jumeau(p)) < 0) return false;
        int avant = -1, apres = -1;
        if (de >= 0) avant = P->pistes[size_t(de)].riches.front().pose;
        else for (const Riche& r : p.riches) {
            if (i >= r.pose && i <= r.fin) return false;
            if (r.fin < i) avant = r.fin;
            else if (apres < 0) apres = r.pose;
        }
        const EtatPed* ici = etatVers(p, tv);
        auto bonne = [&](int k) {
            if (k < 0 || (conduit && !ici)) return false;
            if (!conduit) return true;
            const float t = p.poses[size_t(k)].t;
            const EtatPed* q = etatVers(p, t);
            return !conduit || (std::fabs(t - tv) < RICHE_LOIN && q && q->voiture == ici->voiture && q->place == ici->place);
        };
        if (!bonne(avant)) avant = -1;
        if (!bonne(apres)) apres = -1;
        const bool pretees = conduit && ici && !ici->mort && avant < 0 && apres < 0 && loin2 < 35 * 35 && (de = mainsDe(p, ici->voiture)) >= 0;
        if (pretees) avant = p.mainsPose;
        else if (avant < 0 && apres < 0) return false;
        Piste& s = de < 0 ? p : P->pistes[size_t(de)];
        if (p.richeChez != de) p.richeDe[0] = p.richeDe[1] = -1, p.richeChez = de;  // d'un autre : ses poses ne sont plus celles-là
        if (avant < 0) avant = apres;
        if (apres < 0) apres = avant;
        auto deplier = [&](int k, int& faite, std::vector<Os>& v) {
            if (faite == k) return;
            int e = k;
            while (e > 0 && !s.poses[size_t(e)].entiere) e--;
            const int16_t garde = s.premiers;
            for (v.clear(); e <= k; e++) deballer(*P, s, e, v);
            if (s.premiers != p.premiers) v.clear();  // un autre corps
            s.premiers = garde, faite = k;
        };
        deplier(avant, p.richeDe[0], p.riche[0]), deplier(apres, p.richeDe[1], p.riche[1]);
        if (p.riche[0].empty() || p.riche[1].empty()) return false;
        const float ta = s.poses[size_t(avant)].t, tb = s.poses[size_t(apres)].t, f = tb > ta ? std::clamp((tv - ta) / (tb - ta), 0.f, 1.f) : 0;
        p.richeK = f * f * (3 - 2 * f), p.richeForme[0] = s.poses[size_t(avant)].forme, p.richeForme[1] = s.poses[size_t(apres)].forme;
        p.richeChez = de;
        return true;
    }
    /// Les roues et les suspensions que la prise ne connaît pas, dans les N os O de la copie : celles de son modèle (ride_height.h).
    bool completerRoues(const Acteur& a, const Piste& p, Os* O, int n) {
        if (!a.cree || a.pieces.empty() || (g_essai & 131072)) return false;
        const assise::Modele* m = assise::de(p.modele);
        if (!m || int(m->os.size()) != int(a.pieces[0].os) || int(m->os.size()) > n) return false;
        if (const EtatVoiture* v = etatA(p.voitures); v && carcasse(*v)) return false;
        for (int j = 0; j < int(m->os.size()); j++) {
            const assise::Garde& g = m->os[size_t(j)];
            if (!g.la || O[j].la || O[j].parti || O[j].libre || std::find(a.battants, a.battants + 6, j) != a.battants + 6) continue;
            memcpy(O[j].p, g.p, 12), memcpy(O[j].q, g.q, 16), O[j].la = true, O[j].libre = false;
        }
        redresserJantes(p, O, int(m->os.size()));
        return true;
    }
    /// De loin, un passant n'a qu'une pièce : un mannequin sans visage. Le jeu ne l'affine qu'à son horloge, au bout d'un dixième de seconde ; en pause, elle va mille
    /// fois moins vite, et celui dont la vue libre s'approchait restait un mannequin. Elle coule donc un peu (script.h), le temps qu'il
    /// change, et seulement si la caméra a bougé depuis l'arrêt : sinon il ne manque rien, et la flamme d'un tir doit rester en l'air.
    Vec regardArret{};
    float tvArret = -1;
    long affines = 0;
    void grossiers() {
        if (!tempsArrete || tv != tvArret) {
            regardArret = regard, tvArret = tempsArrete ? tv : -1, affiner = false;
            for (Acteur& a : acteurs) a.grossierDe = 0;
            return;
        }
        if (tics % 4 || (!affiner && d2(regard, regardArret) < 3 * 3)) return;
        const ULONGLONG ici_ = GetTickCount64();
        const float loin = 45 * 50 / std::clamp(champ, 10.f, 90.f);
        bool oui = false;
        for (Acteur& a : acteurs) {
            if (a.genre != prise::Ped || !a.e || !a.montre || a.piste < 0 || P->pistes[size_t(a.piste)].tenues.empty() || P->pistes[size_t(a.piste)].tenues[0].second.size() < 2) continue;
            Vec o, r;  // assis en voiture, sa place n'est tenue à jour que dans la prise
            placeA(P->pistes[size_t(a.piste)], o, r);
            const float d = d2(o, regard);
            if (d > loin * loin || (d > 6 * 6 && !dansLeCadre(o))) continue;
            uint64_t q[squelette::MAX_PARTIES];
            if (squelette::adresses(a.e, q) != 1) { affines += a.grossierDe != 0, a.grossierDe = 0; continue; }
            if (!a.grossierDe) a.grossierDe = ici_;
            oui |= ici_ - a.grossierDe < 4000;  // celui-là n'en a pas d'autre
        }
        affiner = oui;
    }
    /// Depuis le script : ailleurs, le jeu refuse l'appel et répond 0. L'os 0 est la caisse, jamais une roue.
    void chercherJantes(const Acteur& a, Piste& p) {
        if (p.jantesVues || !squelette::deGarde(a.e)) return;
        p.jantesVues = true;
        if (const assise::Modele* m = assise::de(p.modele)) p.jantes = assise::retournees(*m), p.jantesDe = int(m->os.size());
        for (const char* nom : {"wheel_rf", "wheel_rm1", "wheel_rm2", "wheel_rm3", "wheel_rr"})
            if (const int os = vh::appel<int>(jeu::GET_ENTITY_BONE_INDEX_BY_NAME, a.e, vfx::joaat(nom)); os > 0 && os < 0x7FFF) p.jantesNommees.push_back(int16_t(os));
    }
    /// Dans les N os du corps V.
    static void redresserJantes(const Piste& p, Os* v, int n) {
        if (n == p.jantesDe) assise::redresser(p.jantes, true, v, n);
        assise::redresser(p.jantesNommees, false, v, n);
    }
    /// Celle dont la prise n'a aucune pose à cet instant.
    void poserRoues(Acteur& a, const Piste& p, int piste, squelette::Banque& b, squelette::Banque& ancienne) {
        uint64_t ici[squelette::MAX_PARTIES];
        const int na = squelette::adresses(a.e, ici);
        if (!na) return;
        if (a.osPiste != piste || a.osForme != -7 || a.adresses.size() != size_t(na) || memcmp(a.adresses.data(), ici, size_t(na) * 8)) {
            squelette::Partie q[squelette::MAX_PARTIES];
            const int k = squelette::parties(a.e, q);
            a.osPiste = piste, a.osForme = -7, a.adresses.assign(ici, ici + na), a.pieces.assign(q, q + k);
            int total = 0;
            for (int i = 0; i < k; i++) total += q[i].os;
            a.os.assign(size_t(total), int16_t(-1));
        }
        const int n = int(a.os.size());
        uint8_t* s = n ? squelette::deGarde(a.e) : nullptr;
        if (!s || !assise::de(p.modele)) return;
        static std::vector<Os> v;
        v.assign(size_t(n), Os{});
        if (!completerRoues(a, p, v.data(), n)) return;
        squelette::Voulue& w = b.ajouter(s);
        if (int(w.os.size()) < n) w.os.resize(size_t(n));
        w.n = n, w.objet = false;
        std::copy(v.begin(), v.end(), w.os.begin());
        assisesPosees++;
        if (squelette::Voulue* o = ancienne.chercher(s); !o || !o->passee) squelette::remettre(s, w.os.data(), n);
    }
    void isolerChargeur(Acteur& a, squelette::Banque& b, squelette::Banque& ancienne) {
        uint8_t* s = a.cree ? squelette::deGarde(a.e) : nullptr;
        uint64_t ici[squelette::MAX_PARTIES];
        const int k = s ? squelette::adresses(a.e, ici) : 0;
        if (!k) return;
        if (a.seule.empty() || a.adresses.size() != size_t(k) || memcmp(a.adresses.data(), ici, size_t(k) * 8)) {
            if (!a.entiere) return;  // l'ébauche, faute de mieux
            squelette::Partie q[squelette::MAX_PARTIES];
            int n = 0;
            for (int i = 0, m = squelette::parties(a.e, q); i < m; i++) n += q[i].os;
            a.seule.assign(size_t(n), Os{});
            const int os = osChargeur(a.e);
            if (os >= 0 && squelette::isoler(s, a.seule.data(), n, os)) a.adresses.assign(ici, ici + k), chargeursLa++;
            else if (a.adresses.clear(); !squelette::isoler(s, a.seule.data(), n, -1)) return a.seule.clear();
        }
        const int n = int(a.seule.size());
        squelette::Voulue& w = b.ajouter(s);
        if (int(w.os.size()) < n) w.os.resize(size_t(n));
        w.n = n, w.objet = false;
        std::copy(a.seule.begin(), a.seule.end(), w.os.begin());
        if (squelette::Voulue* o = ancienne.chercher(s); !o || !o->passee) squelette::remettre(s, w.os.data(), n);
    }
    /// L'arme de quelqu'un qui recharge : sa pièce AAP_Mag réduite à rien tant que son chargeur est ailleurs, puis remise comme elle était.
    void viderArme(Acteur& a, bool vide, squelette::Banque& b, squelette::Banque& ancienne) {
        uint8_t* s = vide || !a.osAvant.empty() ? squelette::deGarde(a.e) : nullptr;
        if (!s) return;
        squelette::Partie q[squelette::MAX_PARTIES];
        const int os = osChargeur(a.e), parts = squelette::parties(a.e, q);
        int n = 0, fin = -1;
        for (int i = 0; i < parts; i++) {
            if (n == os) fin = n + q[i].os;
            n += q[i].os;
        }
        if (os < 0 || fin < 0) return;  // illisible un instant : ce qu'on en sait reste bon
        if (a.osAvant.empty()) {
            static std::vector<Os> vu(squelette::MAX_OS);
            int pr = 0;
            const int m = squelette::lire(a.e, vu.data(), int(vu.size()), &pr);
            a.osAvant.assign(vu.begin(), vu.begin() + m);
        }
        if (n != int(a.osAvant.size())) return a.osAvant.clear();
        squelette::Voulue& w = b.ajouter(s);
        if (int(w.os.size()) < n) w.os.resize(size_t(n));
        w.n = n, w.objet = false;
        for (int i = 0; i < n; i++) {
            Os& o = w.os[size_t(i)] = Os{{0, 0, 0, 1}, {0, 0, 0}};
            if (i < os || i >= fin) continue;
            if (vide) o.libre = o.parti = true;
            else o = a.osAvant[size_t(i)];
        }
        if (squelette::Voulue* o = ancienne.chercher(s); !o || !o->passee || !vide) squelette::remettre(s, w.os.data(), n);
        if (!vide) a.osAvant.clear();
        armesVides += vide;
    }
    long chargeursLa = 0, armesVides = 0;
    long assisesPosees = 0;
    float gestesA = -1, tg = 0;  // l'instant des gestes : celui du clip, sauf dans un export avec flou (gesticuler)
    float tempsDe(const Piste& p) const { return p.genre != prise::Ped || tg == tv || bascule(p, tv) || bascule(p, tg) ? tv : tg; }
    void gestes() {
        // Rien n'a bougé (en pause) : les poses en place suffisent, revues de temps en temps.
        if (posesA == tv && gestesA == tg && images - posesTic < 8) return;
        posesA = tv, gestesA = tg, posesTic = images;
        const float cx = std::cos(sens.x);
        const Vec avantCam{-std::sin(sens.z) * cx, std::cos(sens.z) * cx, std::sin(sens.x), 0};
        squelette::Banque& b = squelette::derriere();
        squelette::Banque& ancienne = squelette::g_banques[squelette::g_devant];
        b.vider();
        for (size_t ip = 0; ip < P->pistes.size(); ip++) {
            Piste& p = P->pistes[ip];
            const float tv = tempsDe(p);
            const bool muette = p.genre == prise::Voiture && (p.poses.empty() || p.poses[0].t > tv + 0.5f);
            if (p.chargeurDe && p.joue >= 0 && acteurs[size_t(p.joue)].piste == int(ip)) { isolerChargeur(acteurs[size_t(p.joue)], b, ancienne); continue; }
            if (p.joue >= 0 && acteurs[size_t(p.joue)].piste == int(ip) && acteurs[size_t(p.joue)].e && (!p.vides.empty() || (p.genre == prise::Objet && !acteurs[size_t(p.joue)].osAvant.empty()))) {
                viderArme(acteurs[size_t(p.joue)], std::any_of(p.vides.begin(), p.vides.end(), [&](const auto& x) { return tv >= x.first && tv < x.second; }), b, ancienne);
                continue;
            }
            if ((p.poses.empty() && !muette) || p.joue < 0 || !vivante(p, this->tv)) continue;
            Acteur& a = acteurs[size_t(p.joue)];
            if (a.piste != int(ip)) continue;
            // Derrière la caméra, personne ne voit le geste.
            const Vec v{a.p.x - regard.x, a.p.y - regard.y, a.p.z - regard.z, 0};
            const float loinDe2 = v.x * v.x + v.y * v.y + v.z * v.z, devant = v.x * avantCam.x + v.y * avantCam.y + v.z * avantCam.z;
            if (a.auto_ == -1 && loinDe2 > 8 * 8 && devant < 0.4f * std::sqrt(loinDe2)) continue;
            if (muette) {  // pas de pose, ou pas encore
                if (loinDe2 < 150 * 150 && a.cree && !p.original) poserRoues(a, p, int(ip), b, ancienne);
                continue;
            }
            auto it = std::upper_bound(p.poses.begin(), p.poses.end(), tv, [](float x, const RefPose& c) { return x < c.t; });
            const int i = it == p.poses.begin() ? 0 : int(it - p.poses.begin()) - 1;
            if (p.lue != i) {
                int k = i;
                while (k > 0 && !p.poses[size_t(k)].entiere) k--;
                if (p.lue >= k && p.lue < i) k = p.lue + 1;  // la suite de ce qui est déjà déballé
                for (; k <= i; k++) deballer(*P, p, k, p.avant);
                p.lue = i, p.premiersAvant = p.premiers;
                p.apres = p.avant;
                if (size_t(i) + 1 < p.poses.size()) deballer(*P, p, i + 1, p.apres);
            }
            redresserJantes(p, p.avant.data(), std::min(int(p.premiersAvant), int(p.avant.size())));  // à chaque fois : elles ne sont parfois connues qu'après
            redresserJantes(p, p.apres.data(), std::min(int(p.premiers), int(p.apres.size())));
            uint8_t* s = squelette::deGarde(p.original ? p.original : a.e);
            if (!s || p.avant.empty()) continue;
            const bool combler = completer(a, p, i, loinDe2);
            const int n = p.original ? telsQuels(acteurs[size_t(p.joue)], int(p.avant.size())) : apparier(acteurs[size_t(p.joue)], p, int(ip), i);
            if (!n) continue;
            squelette::Voulue& w = b.ajouter(s);
            if (int(w.os.size()) < n) w.os.resize(size_t(n));
            w.n = n, w.objet = p.genre == prise::Objet;
            float k = 0;
            // Quand le jeu change un passant de niveau de détail, ses vêtements n'ont plus les mêmes os, mais son corps si. Sans mélange, il restait figé d'une pose
            // à l'autre pendant que ses pas avançaient, puis rattrapait trois centimètres d'un coup : les gens sautillaient.
            const bool pareil = size_t(i) + 1 < p.poses.size() && p.poses[size_t(i) + 1].forme == p.poses[size_t(i)].forme && p.apres.size() == p.avant.size();
            const int communs = !pareil && p.genre == prise::Ped && p.premiersAvant == p.premiers ? std::min({int(p.premiers), int(p.avant.size()), int(p.apres.size())}) : 0;
            if (size_t(i) + 1 < p.poses.size() && (pareil || communs > 0) && loinDe2 < (p.genre == prise::Voiture ? 130 * 130 : 70 * 70)) {
                const float ta = p.poses[size_t(i)].t, tb = p.poses[size_t(i) + 1].t;
                k = tb > ta && tb - ta <= 1.f ? (tv - ta) / (tb - ta) : 0;  // un trou : pas de geste inventé
                k = k < 0 ? 0 : k > 1 ? 1 : k;
                if (k > 0 && bascule(p, tv)) k = 0;
            }
            const Os *A = p.avant.data(), *B = p.apres.data();
            Os* O = w.os.data();
            for (int j = 0; j < n; j++) {
                const int x = a.os[size_t(j)];
                if (x < 0 || size_t(x) >= p.avant.size()) O[j].la = false;  // une pièce que la prise n'a pas : elle suit le corps
                else if (k <= 0 || (!pareil && (x >= communs || !A[x].la || !B[x].la))) O[j] = A[x];
                else meler(A[x], B[x], k, O[j]);
                // Ces cases servent d'une image à l'autre et changent de propriétaire : la marque d'une pièce arrachée à une voiture restait
                // sur le piéton suivant, dont ces os étaient réduits à rien (membres et tête en pointes, jusqu'à la 1.24.0).
                O[j].parti = O[j].libre = false;
            }
            if (combler) {
                // La tête est une pièce à part, avec les yeux, les paupières et les dents : complété sans elle, un policier gardait les yeux exorbités.
                const std::vector<std::vector<squelette::Partie>>& formes = (p.richeChez < 0 ? p : P->pistes[size_t(p.richeChez)]).formes;
                for (int g = 0; g < 2; g++) {
                    if (const int f = p.richeForme[g]; f >= 0 && size_t(f) < formes.size() && !a.pieces.empty()) squelette::correspondre(formes[size_t(f)], a.pieces.data(), int(a.pieces.size()), p.richeOs[g]);
                    else p.richeOs[g] = a.os;
                }
                for (int j = 0; j < n && size_t(j) < std::min(p.richeOs[0].size(), p.richeOs[1].size()); j++) {
                    const int x = a.os[size_t(j)], y = p.richeOs[0][size_t(j)], z = p.richeOs[1][size_t(j)];
                    if ((x >= 0 && size_t(x) < p.avant.size() && p.avant[size_t(x)].la) || y < 0 || z < 0 || size_t(y) >= p.riche[0].size() || size_t(z) >= p.riche[1].size() || !p.riche[0][size_t(y)].la || !p.riche[1][size_t(z)].la) continue;
                    if (p.richeChez >= 0 && y >= p.premiers) continue;  // le visage d'un autre
                    meler(p.riche[0][size_t(y)], p.riche[1][size_t(z)], p.richeK, O[j]), O[j].parti = O[j].libre = false;
                }
            }
            for (const Piste::Tombe& x : p.tombes) {  // sa casquette est par terre
                if (const Piste& c = P->pistes[size_t(x.objet)]; !a.cree || tv < x.t || (c.essais && c.acteur < 0)) continue;
                int de = 0;
                for (const squelette::Partie& q : a.pieces) {
                    if (q.marque == x.marque) for (int j = de; j < std::min(n, de + int(q.os)); j++) O[j].parti = true, O[j].la = false;
                    de += q.os;
                }
            }
            for (int j = 0; j < n && !p.roues.empty(); j++)
                for (Roue& r : p.roues)
                    if (r.os == a.os[size_t(j)] && A[r.os].la && O[j].la) {
                        const bool suite = k > 0 && B[r.os].la;
                        if (suite) rouler(A[r.os], B[r.os], k, r.tours[size_t(i)], O[j]);
                        const float r0 = r.recale[size_t(i)], r1 = suite ? r.recale[size_t(i) + 1] : r0;
                        tourner(O[j].q, r0 + (r1 - r0) * std::max(0.f, k));
                    }
            if (p.neuve && a.cree) {  // les os que seul un choc a bougés restent ceux de la copie
                if (p.vivants.size() != p.avant.size()) trierOs(p);
                int os[6];
                for (int d = 0; d < 6; d++) os[d] = battant(p, d) ? -1 : a.battants[d];
                for (int j = 0; j < n; j++) {
                    const int x = a.os[size_t(j)];
                    if (x < 0 || size_t(x) >= p.vivants.size() || !p.vivants[size_t(x)] || std::find(os, os + 6, j) != os + 6) O[j].la = false;
                }
            }
            if (p.genre == prise::Voiture) {
                Acteur& v_ = acteurs[size_t(p.joue)];
                // La tôle a les mêmes os, sauf ceux des pièces ajoutées (le porte-plaque), qui viennent après.
                const auto* tole_ = v_.cree && p.etatTole && int(p.etatTole->partis.size()) <= n ? p.etatTole.get() : nullptr;
                for (int j = 0; tole_ && j < int(tole_->partis.size()); j++) O[j].parti = tole_->partis[size_t(j)] != 0;
                if (v_.cree && !p.neuve && !p.arraches.empty()) morceler(p, a, O, n);
                if (!p.original) completerRoues(a, p, O, n);
                if (p.seul) {  // rien que son morceau (confier) : tout le reste réduit à rien, et dedans, sinon le fil d'un rétroviseur en sort
                    Vec bas, tr;
                    dedans({}, a.r, {0, 0, -SOUS_TERRE, 0}, {}, bas, tr);
                    reduire(O, n, bas);
                }
                static std::vector<Os> vu(squelette::MAX_OS);
                int pr = 0;
                if (!v_.cree && v_.osAvant.empty()) {
                    const int m = squelette::lire(a.e, vu.data(), int(vu.size()), &pr);
                    v_.osAvant.assign(vu.begin(), vu.begin() + m);
                } else if (squelette::Voulue* o = ancienne.chercher(s); o && images % 16 == 0 && loinDe2 < 30 * 30) {
                    // Le jeu a-t-il défait ce qu'on avait posé à l'image d'avant ? Pour le journal.
                    const int m = std::min(squelette::lire(a.e, vu.data(), int(vu.size()), &pr), o->n);
                    bool autre = false;
                    for (int j = 0; j < m && !autre; j++)
                        if (vu[size_t(j)].la && o->os[size_t(j)].la)
                            autre = std::fabs(vu[size_t(j)].p[0] - o->os[size_t(j)].p[0]) + std::fabs(vu[size_t(j)].p[1] - o->os[size_t(j)].p[1]) + std::fabs(vu[size_t(j)].p[2] - o->os[size_t(j)].p[2]) > 0.02f ||
                                    std::fabs(vu[size_t(j)].q[0] * o->os[size_t(j)].q[0] + vu[size_t(j)].q[1] * o->os[size_t(j)].q[1] + vu[size_t(j)].q[2] * o->os[size_t(j)].q[2] + vu[size_t(j)].q[3] * o->os[size_t(j)].q[3]) < 0.999f;
                    vuesV++, defaites += autre;
                }
            }
            if (p.genre == prise::Objet && a.cree && !p.arraches.empty()) morceler(p, a, O, n);
            if (p.genre == prise::Ped) squelette::recollerMontre(s, O, n);
            if (g_tordre.os >= 0 && g_tordre.piste >= 0 && &p == &P->pistes[size_t(g_tordre.piste)] && g_tordre.os < n) {
                Os& t = O[g_tordre.os];
                float q[4]; squelette::multiplier(t.q, g_tordre.q, q), memcpy(t.q, q, 16);
                for (int y = 0; y < 3; y++) t.p[y] += g_tordre.p[y];
            }
            if (!p.mine.refs.empty() && loinDe2 < 60 * 60) {
                if (w.visage.empty()) w.visage.resize(visage::MAX), w.vCle.resize(visage::MAX);
                w.nv = visage::aLinstant(P->o.data(), P->o.size(), p.mine, tv, w.visage.data(), w.vCle.data());
            }
            // Le jeu n'avait pas calculé son visage, et il parle : ses lèvres suivent sa voix.
            if (!w.nv && !p.dits.empty() && loinDe2 < 40 * 40 && g_levres) {
                auto it = std::upper_bound(p.dits.begin(), p.dits.end(), tv + paroles::BORD, [&](float x, int k) { return x < P->phrases[size_t(k)].t; });
                if (it != p.dits.begin()) {
                    if (w.visage.empty()) w.visage.resize(visage::MAX), w.vCle.resize(visage::MAX);
                    w.nv = paroles::aLinstant(P->phrases[size_t(it[-1])], tv, w.visage.data(), w.vCle.data(), w.poids), parlent += w.nv > 0;
                }
            }
            // Le jeu ne rebâtit pas toutes les poses à chaque image : les autres sont remises ici.
            squelette::Voulue* o = ancienne.chercher(s);
            if (!o || !o->passee) squelette::remettre(s, O, n);
        }
        battre(b, ancienne), remuer(b, ancienne);
        squelette::publier();
    }
    // ---- « Garder neuve » (pristine.h). Une copie neuve joue le rôle du début à la fin et ne reçoit rien de ce que la prise a abîmé. Ses os sont rejoués, sauf
    // ceux que les chocs ont déplacés : pare-chocs pendant, tôle enfoncée, capot qui bat. Mesuré sur plusieurs clips : roues et suspensions
    // changent sur 15 à 100 % des images, la tôle sur moins de 6 %.
    static constexpr uint32_t BATTANTS[]{vfx::joaat("door_dside_f"), vfx::joaat("door_dside_r"), vfx::joaat("door_pside_f"), vfx::joaat("door_pside_r"), vfx::joaat("bonnet"), vfx::joaat("boot")};
    int neuvesVues = -1;
    void garderNeuves() {
        if (const int v = neuve::g_version; std::exchange(neuvesVues, v) == v) return;
        const auto l = neuve::voulus();
        bool change = false;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            const bool oui = p.genre == prise::Voiture && l.count(int(i)) && !P->tournage;
            if (oui == p.neuve) continue;
            change = true;
            if (oui && p.premier < 0) chercherDegats(p);
            p.neuve = oui, p.essaisD = 0;
            for (const Arrache& m : p.arraches) { taire(size_t(m.piste), oui, 0); if (m.relais >= 0) P->pistes[size_t(m.relais)].tu = oui; }
            if (oui && !p.veutDoublure && p.acteur >= 0 && !acteurs[size_t(p.acteur)].cree) p.veutDoublure = true, doublures++;
        }
        if (change) poseA = -1, posesA = -1;  // les impacts et les poses sont à refaire
    }
    /// Un bout de carrosserie, et ceux qui s'en sont détachés à leur tour.
    void taire(size_t i, bool oui, int fond) {
        P->pistes[i].tu = oui;
        for (const Arrache& m : P->pistes[i].arraches) if (fond < 4) taire(size_t(m.piste), oui, fond + 1);
    }
    void chercherDegats(Piste& p) {
        p.premier = 1e9f;
        for (const RefPose& x : p.toles) if (x.ou) { p.premier = x.t; break; }
        for (const Arrache& m : p.arraches) p.premier = std::min(p.premier, m.t);
        p.passages.clear();
        for (const Piste& q : P->pistes)
            for (size_t k = 1; k < q.peds.size(); k++) {
                const EtatPed &a = q.peds[k - 1].second, &b = q.peds[k].second;
                if ((a.voiture == p.id) != (b.voiture == p.id)) p.passages.push_back(q.peds[k].first);
            }
    }
    /// Cette portière suit-elle la prise ? Après les premiers dégâts, seulement quand quelqu'un monte ou descend ; le capot et le coffre, plus jamais.
    bool battant(const Piste& p, int porte) const {
        if (tv < p.premier) return true;
        if (porte > 3) return false;
        return std::any_of(p.passages.begin(), p.passages.end(), [&](float x) { return tv > x - 4 && tv < x + 8; });
    }
    /// Quels os bougent d'eux-mêmes : ceux qui bougeaient déjà avant le premier dégât, et ceux qui n'arrêtent pas.
    void trierOs(Piste& p) const {
        std::vector<Os> v, w;
        std::vector<int> avant, tous;
        int na = 0, nt = 0;
        const int16_t garde = p.premiers;
        for (size_t i = 0; i < p.poses.size(); i++) {
            w = v, deballer(*P, p, int(i), v);
            if (v.size() != p.avant.size() || w.size() != v.size()) continue;
            avant.resize(v.size()), tous.resize(v.size());
            const bool sain = p.poses[i].t < p.premier;
            nt++, na += sain;
            for (size_t k = 0; k < v.size(); k++)
                if (v[k].la && w[k].la && (memcmp(v[k].q, w[k].q, 16) || memcmp(v[k].p, w[k].p, 12))) tous[k]++, avant[k] += sain;
        }
        p.premiers = garde;
        const bool longue = nt >= 400;
        p.vivants.assign(p.avant.size(), 0);
        for (size_t k = 0; k < tous.size(); k++) p.vivants[k] = avant[k] > 0 || float(tous[k]) > float(nt) * (longue ? 0.12f : na >= 20 ? 2.f : 0.5f);
    }
    /// Une voiture rejouée a encore toutes ses pièces : celles que la vraie a perdues sont là où elles volent, puis là où elles sont tombées. Rend leurs os,
    /// dans le repère de la voiture.
    /// Un double le montre-t-il déjà à sa place ? (confier)
    bool relaye(const Arrache& m) const {
        if (m.relais < 0) return false;
        const Piste& s = P->pistes[size_t(m.relais)];
        return s.joue >= 0 && vivante(s, tv) && !s.enterre && acteurs[size_t(s.joue)].montre && acteurs[size_t(s.joue)].e;
    }
    std::vector<tole::Envole> envoles(const Piste& p, const Acteur& a) const {
        std::vector<tole::Envole> r_;
        for (size_t i = 0; i < p.arraches.size(); i++) {
            if (!detache(p, i)) continue;
            const Arrache& m = p.arraches[i];
            if (relaye(m)) continue;
            Vec o, r;
            placeEn(P->pistes[size_t(m.piste)], tv, o, r);
            const Axes v = axes(a.r), w = axes(r);
            const float e[3]{o.x - a.p.x, o.y - a.p.y, o.z - a.p.z};
            float d[3]{}, l[3][3]{}, q[4];
            for (int x = 0; x < 3; x++)
                for (int k = 0; k < 3; k++) {
                    d[x] += v.m[k][x] * e[k];
                    for (int y = 0; y < 3; y++) l[x][y] += v.m[k][x] * w.m[k][y];
                }
            squelette::quaternion(l, q);
            for (size_t k = 0; k < m.os.size(); k++) {
                const int fil = g_fil;
                tole::Envole x{m.os[k], {}, {}, k < 64 && ((fil & 1 ? 0 : m.tiennent >> k & 1) || (m.tiennent && fil >> (k + 1) & 1))};
                const Os f = m.forme(k, tv);
                squelette::multiplier(q, f.q, x.q), squelette::tourner(q, f.p, x.p);
                for (int y = 0; y < 3; y++) x.p[y] += d[y];
                // DEPUIS = X x (l'os à la rupture) à l'envers : le mouvement du morceau, et ce qu'il s'est plié depuis.
                const float envers[4]{-m.ou[k].q[0], -m.ou[k].q[1], -m.ou[k].q[2], m.ou[k].q[3]};
                memcpy(x.avantQ, m.ou[k].q, 16), memcpy(x.avantP, m.ou[k].p, 12);
                if (g_essai & 0x100000) x.avantP[0] = NAN;  // labo : la tôle ne dit plus rien
                squelette::multiplier(x.q, envers, x.depuisQ), squelette::tourner(x.depuisQ, m.ou[k].p, x.depuisP);
                for (int y = 0; y < 3; y++) x.depuisP[y] = x.p[y] - x.depuisP[y];
                r_.push_back(x);
            }
        }
        return r_;
    }
    /// La place, dans la copie, de l'os que la prise appelle OS.
    static size_t osDe(const Acteur& a, uint16_t os) { return os < a.os.size() && a.os[os] == int16_t(os) ? os : size_t(std::find(a.os.begin(), a.os.end(), int16_t(os)) - a.os.begin()); }
    void morceler(const Piste& p, const Acteur& a, Os* O, int n) const {
        // Son double le montre par terre : ici il n'est plus là, quoi qu'en dise la tôle. Une roue se voyait aussi sur l'essieu.
        for (size_t i = 0; i < p.arraches.size(); i++) {
            const Arrache& m = p.arraches[i];
            if (!relaye(m) || !detache(p, i)) continue;
            for (size_t k = 0; k < m.os.size(); k++)
                if (const size_t j = osDe(a, m.os[k]); j < size_t(n) && !(k < 64 && m.tiennent >> k & 1)) O[j].la = O[j].libre = false, O[j].parti = true;
        }
        const auto l = envoles(p, a);
        tole::retablir(a.e, l);
        for (const tole::Envole& x : l) {
            if (x.tient) continue;  // le bout du fil resté au pied : réduit à rien, comme ce qui est parti
            const size_t j = osDe(a, x.os);
            if (j >= size_t(n)) continue;
            memcpy(O[j].q, x.q, 16), memcpy(O[j].p, x.p, 12);
            O[j].la = O[j].parti = false, O[j].libre = true;
        }
    }
    /// Ce morceau est-il détaché, à cet instant ? Pas si la voiture l'a retrouvé depuis (réparée), ni s'il s'est lui-même cassé en deux (le suivant le dit).
    bool detache(const Piste& p, size_t i) const {
        const Arrache& m = p.arraches[i];
        const Piste& q = P->pistes[size_t(m.piste)];
        if (q.cles.empty() || tv < std::max(m.t, q.debut) || tv >= q.fin) return false;
        if (const auto* e = p.etatTole.get(); e && !p.seul && tv > m.sur + 0.6f && (m.os[0] < e->partis.size() ? !e->partis[m.os[0]] : e->points.empty() && !p.toles.empty())) return false;
        return std::none_of(p.arraches.begin() + long(i) + 1, p.arraches.end(), [&](const Arrache& x) { return x.piste == m.piste && x.t <= tv; });
    }
    /// Ses bosses, avec les verres cassés et les morceaux qui sont détachés à cet instant. Refait quand l'un des trois change.
    std::shared_ptr<const tole::Etat> habille(Piste& p, const std::shared_ptr<const tole::Etat>& e) {
        if (p.eclats.empty() && p.arraches.empty()) return e;
        int k = int(std::upper_bound(p.eclats.begin(), p.eclats.end(), tv, [](float x, const auto& c) { return x < c.first; }) - p.eclats.begin()) - 1;
        if (k < 0 && !p.eclats.empty() && p.eclats[0].first - p.debut < 0.6f) k = 0;  // lus juste après son arrivée
        uint64_t volent = 0;
        for (size_t i = 0; i < p.arraches.size() && i < 64; i++) volent |= uint64_t(detache(p, i)) << i;
        if (p.etatPlus && p.plusDe == e && p.eclatLu == k && p.volent == volent) return p.etatPlus;
        auto x = std::make_shared<tole::Etat>(*e);
        // Le double d'un seul morceau (confier) : dès qu'une voiture a sa tôle, ses panneaux et sa caisse suivent celle-ci, plus leurs os.
        if (p.seul) x->partis.assign(e->points.empty() ? size_t(tole::MAX_OS) : e->partis.size(), 1);
        if (k >= 0) {
            const auto& b = p.eclats[size_t(k)].second;
            x->marques.resize(b.size() * 8);
            for (size_t j = 0; j < x->marques.size(); j++) x->marques[j] = b[j >> 3] >> (j & 7) & 1;
        }
        for (size_t i = 0; i < p.arraches.size() && i < 64; i++) {
            const Arrache& m = p.arraches[i];
            for (size_t j = 0; (volent >> i & 1) && j < m.os.size(); j++) {
                const size_t o = m.os[j];
                if (o >= x->partis.size() && e->points.empty()) x->partis.resize(o + 1);
                if (o >= x->marques.size()) x->marques.resize(o + 1);
                if (o < x->partis.size()) x->partis[o] = 2;
                x->marques[o] = m.marques[j] != 0;
            }
        }
        p.plusDe = e, p.eclatLu = k, p.volent = volent;
        return p.etatPlus = std::move(x);
    }
    /// Quel os de la prise va sur chaque os de l'acteur. Refait quand l'un des deux change de vêtements. Rend le nombre d'os.
    /// L'objet du jeu est celui que la prise a vu : ses os sont les mêmes, dans le même ordre.
    static int telsQuels(Acteur& a, int n) {
        if (a.osPiste != -2 || int(a.os.size()) != n) {
            a.osPiste = -2, a.os.resize(size_t(n));
            for (int k = 0; k < n; k++) a.os[size_t(k)] = int16_t(k);
        }
        return n;
    }
    int apparier(Acteur& a, const Piste& p, int piste, int i) {
        uint64_t ici[squelette::MAX_PARTIES];
        const int na = squelette::adresses(a.e, ici), forme = p.poses[size_t(i)].forme;
        if (!na) return 0;
        const int cle = forme >= 0 ? forme : -100 - int(p.avant.size());
        if (a.osPiste == piste && a.osForme == cle && a.adresses.size() == size_t(na) && !memcmp(a.adresses.data(), ici, size_t(na) * 8)) return int(a.os.size());
        a.osPiste = piste, a.osForme = cle, a.adresses.assign(ici, ici + na);
        squelette::Partie q[squelette::MAX_PARTIES];
        const int n = squelette::parties(a.e, q);
        a.pieces.assign(q, q + n);
        if (forme >= 0) return squelette::correspondre(p.formes[size_t(forme)], q, n, a.os), int(a.os.size());
        // Une vieille prise ne dit pas de quelles pièces : tout si le compte est bon, sinon le corps seul.
        int total = 0;
        for (int k = 0; k < n; k++) total += q[k].os;
        const int bons = total == int(p.avant.size()) && n > 0 && q[0].os == p.premiers ? total : n > 0 && q[0].os == p.premiers ? p.premiers : 0;
        a.os.resize(size_t(total));
        for (int k = 0; k < total; k++) a.os[size_t(k)] = k < bons ? int16_t(k) : int16_t(-1);
        return total;
    }

    /// Les portières, ouvertes par le jeu lui-même : sur une voiture cabossée, le panneau ne suit pas la pose, sa vitre si.
    /// Labo : les véhicules visibles à moins de 90 m que la prise ne montre pas, mal placés, ou dont le détail manque de près.
    struct Defaut { float t0 = 0, t1 = 0, d = 0; int n = 0; std::wstring quoi; };
    std::unordered_map<std::wstring, Defaut> defauts;
    void inspecter() {
        static std::vector<Entite> liste(4096);
        const int n = listes::toutes(1, liste.data(), int(liste.size()));
        for (int i = 0; i < n; i++) {
            const Entite e = liste[size_t(i)];
            Vec p, r;
            if (!place::lire(e, p, r)) continue;
            const float d = std::sqrt(d2(p, regard));
            if (d > 90 || !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, e)) continue;
            auto it = parEntite.find(cle(e));
            const Acteur* a = it != parEntite.end() ? &acteurs[size_t(it->second)] : nullptr;
            const wchar_t* quoi = !a ? L"INCONNU" : a->piste < 0 ? L"SANS ROLE" : nullptr;
            wchar_t u[260];
            if (!quoi) {
                Vec o = p, x;
                placeA(P->pistes[size_t(a->piste)], o, x);
                if (std::sqrt(d2(o, p)) > 1.5f) quoi = L"MAL PLACE";
                else if (d < 45) {
                    squelette::Partie q[squelette::MAX_PARTIES];
                    const int k = squelette::parties(e, q);
                    int os = 0;
                    for (int j = 0; j < k; j++) os += q[j].os;
                    allege(e, os, quoi);
                }
            }
            if (!quoi) continue;
            swprintf(u, 260, L"%ls %llx %ls piste %d, type %u", quoi, (unsigned long long)vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e), a ? a->cree ? L"créé" : L"vrai" : L"du jeu", a ? a->piste : -1, population::lire(e));
            Defaut& f = defauts[u + std::to_wstring(cle(e))];
            if (!f.n++) f.t0 = tv, f.d = d, f.quoi = u;
            f.t1 = tv, f.d = std::min(f.d, d);
        }
    }
    static void allege(const Entite& e, int os, const wchar_t*& quoi) {
        const int places = squelette::places(e);
        if (os > 60 && places > 0 && places < os * 6 / 10) quoi = L"ALLEGE";
    }
    void direDefauts() {
        for (auto& [c, f] : defauts) {
            wchar_t u[360];
            swprintf(u, 360, L"inspection : %ls, de %.2f à %.2f s, %d passages, au plus près %.1f m", f.quoi.c_str(), f.t0, f.t1, f.n, f.d);
            journal(u);
        }
        defauts.clear();
    }
    void portieres(Acteur& a, const Piste& p) {
        if (p.portes.empty()) return;
        auto it = std::upper_bound(p.portes.begin(), p.portes.end(), tv, [](float x, const Ouvertures& c) { return x < c.t; });
        const Ouvertures& u = it == p.portes.begin() ? *it : *(it - 1);
        const Ouvertures& v = it == p.portes.end() ? u : *it;
        float k = v.t > u.t && v.t - u.t < 0.25f ? (tv - u.t) / (v.t - u.t) : 0;  // un trou : elle n'a pas bougé
        k = k < 0 ? 0 : k > 1 ? 1 : k;
        for (int i = 0; i < 6; i++) {
            const int o = (p.neuve && !battant(p, i)) ? 0 : int(std::lround(u.p[i] + (int(v.p[i]) - int(u.p[i])) * k));
            if (a.portes[i] < 0) {
                a.portes0[i] = a.cree ? 0 : int(std::lround(std::clamp(vh::appel<float>(jeu::GET_VEHICLE_DOOR_RATIO, a.e, i), 0.f, 1.f) * 200));
                a.portes[i] = a.portes0[i];
            }
            // Le jeu referme de lui-même la portière d'une voiture occupée : ouverte, on la lui redit dès qu'elle bouge.
            if (o == a.portes[i] && (o < 4 || std::fabs(vh::appel<float>(jeu::GET_VEHICLE_DOOR_RATIO, a.e, i) - float(o) / 200) < 0.02f)) continue;
            vh::appel(jeu::SET_VEHICLE_DOOR_CONTROL, a.e, i, 1, float(o) / 200);
            ouvertures += o != a.portes[i], reouvertes += o == a.portes[i];
            a.portes[i] = o;
        }
    }
    long ouvertures = 0, reouvertes = 0, tolesDonnees = 0, moteurs = 0;
    /// Une doublure que la prise cabosse : ses points, au moment où ils servent et pas avant.
    void donnerTole(Acteur& a, const Piste& p) {
        if (!a.cree || p.neuve || !neuves() || (!p.seul && (p.toles.empty() || tv < p.toles[0].t)) || a.essaisTole >= 40 || tole::de(a.e)) return;
        a.essaisTole++;
        if (tole::activer(a.e)) tolesDonnees++;
    }

    /// Le double d'un morceau est-il réduit à lui ? Le jeu n'applique tôle et os qu'à ce qui se voit, et une image trop tard : montré à sa place, le châssis
    /// entier apparaissait une image, en l'air au milieu de l'explosion. Il se prépare donc sous terre, montré, pendant quelques images ; sa
    /// voiture garde le morceau en attendant.
    bool reduit(Acteur& a, int piste) {
        Piste& p = P->pistes[size_t(piste)];
        if (!tole::de(a.e)) return a.toleA = -1, p.enterre = true, false;
        if (a.toleA != piste || (!a.montre && images - a.toleDe > 60)) a.toleA = piste, a.toleDe = images;
        p.enterre = images - a.toleDe < 8;
        return images - a.toleDe >= 2;
    }

    /// Les bosses de chaque véhicule qui se voit, à l'instant montré ; celles d'une voiture encore neuve sont effacées.
    void toles() {
        if (!bosses()) return;
        voulues.clear();
        static const auto neuve = std::make_shared<const tole::Etat>();
        for (Piste& p : P->pistes) {
            if (p.genre != prise::Voiture || p.joue < 0 || !vivante(p, tv)) continue;
            const uint8_t* ici = tole::de(acteurs[size_t(p.joue)].e);
            if (p.neuve) p.etatTole = nullptr, p.toleLue = -1;
            if (p.neuve) { if (ici) voulues.push_back({ici, neuve, {}}); continue; }
            auto it = std::upper_bound(p.toles.begin(), p.toles.end(), tv, [](float x, const RefPose& c) { return x < c.t; });
            int i = int(it - p.toles.begin()) - 1;
            if (i < 0 && !p.toles.empty() && p.toles[0].t - p.debut < 0.6f) i = 0;  // lue juste après son arrivée
            const Acteur& a = acteurs[size_t(p.joue)];
            // Sans tôle encore, rien à montrer, mais ses os se règlent sur cet état : il ne doit pas rester celui d'un autre instant.
            const auto montrer = [&](const std::shared_ptr<const tole::Etat>& e) { if (ici) voulues.push_back({ici, habille(p, e), a.cree ? envoles(p, a) : std::vector<tole::Envole>{}}); };
            if (i < 0) { p.etatTole = nullptr, p.toleLue = -1, montrer(neuve); continue; }
            if (p.toleLue != i) {
                int k = i;
                while (k > 0 && !p.toles[size_t(k)].entiere) k--;
                if (p.toleLue >= k && p.toleLue < i) k = p.toleLue + 1;
                for (; k <= i; k++) if (p.toles[size_t(k)].ou) deballerTole(*P, p, k);
                p.toleLue = i;
                if (p.toles[size_t(i)].ou) {
                    auto e = std::make_shared<tole::Etat>();
                    e->points = p.points, e->partis = p.partis;
                    p.etatTole = std::move(e);
                } else p.etatTole = neuve;
            }
            if (a.cree && ici) tole::redemander(const_cast<uint8_t*>(ici));
            montrer(p.etatTole);
        }
        tole::publier(voulues);
    }
    tole::Voulues voulues;
    /// Une roue tournée de X autour de son essieu.
    static void tourner(float* q, float x) {
        if (!x) return;
        float avant[4];
        memcpy(avant, q, 16);
        const float t[4]{std::sin(x / 2), 0, 0, std::cos(x / 2)};
        squelette::multiplier(avant, t, q);
    }
    /// Une roue, à K entre les poses A et B, avec TOURS tours entiers en plus.
    static void rouler(const Os& a, const Os& b, float k, int tours, Os& o) {
        meler(a, b, k, o);
        if (!a.la || !b.la) return;
        float r[4], m[4], n = 0;
        const float t = (roule(a.q, b.q, r) + float(tours) * TOUR) * k / 2, q[4]{std::sin(t), 0, 0, std::cos(t)};
        for (int x = 0; x < 4; x++) r[x] = r[x] * k + (x == 3 ? 1 - k : 0), n += r[x] * r[x];
        for (float& x : r) x /= std::sqrt(n);
        squelette::multiplier(q, r, m), squelette::multiplier(a.q, m, o.q);
    }
    static void meler(const Os& a, const Os& b, float k, Os& o) {
        o = a;
        if (!a.la || !b.la || !memcmp(&a, &b, sizeof a)) return;
        const float c = a.q[0] * b.q[0] + a.q[1] * b.q[1] + a.q[2] * b.q[2] + a.q[3] * b.q[3], g = c < 0 ? -k : k;
        float n = 0;
        for (int x = 0; x < 4; x++) o.q[x] = a.q[x] * (1 - k) + b.q[x] * g, n += o.q[x] * o.q[x];
        n = 1 / std::sqrt(n > 1e-9f ? n : 1);
        for (int x = 0; x < 4; x++) o.q[x] *= n;
        for (int x = 0; x < 3; x++) o.p[x] = a.p[x] + (b.p[x] - a.p[x]) * k;
    }

    std::atomic<float> heureLa{12 * 3600.f};  // celle de l'image montrée, en secondes
    /// L'exposition que le jeu choisit de lui-même à cette heure, dehors, en diaphragmes (mesurée heure par heure).
    float exposition() const {
        static constexpr float T[][2]{{0, 0}, {5.9f, 0}, {6.5f, -4.1f}, {7, -7.4f}, {8, -11.4f}, {10, -12.5f}, {16, -12.5f}, {18, -7.9f}, {19, -0.4f}, {19.2f, 0}, {24, 0}};
        const float h = std::fmod(std::fmod(heureLa.load(), 86400.f) + 86400.f, 86400.f) / 3600;
        size_t i = 1;
        while (i + 1 < std::size(T) && T[i][0] < h) i++;
        return T[i - 1][1] + (T[i][1] - T[i - 1][1]) * (h - T[i - 1][0]) / (T[i][0] - T[i - 1][0]);
    }
    int mondeVu = -1;
    ambiance::Poseur effets;
    ambiance::Oeil oeil;
    /// L'horloge de la prise à l'instant X, en secondes, sans retomber à zéro à minuit.
    float horloge(float x) const {
        const auto& c = P->monde;
        double s = c.front().h * 3600 + c.front().mn * 60 + c.front().s;
        if (x <= c.front().t) return float(s + (x - c.front().t) * 30);
        for (size_t k = 1; k < c.size(); k++) {
            const int pas = ((c[k].h - c[k - 1].h) * 3600 + (c[k].mn - c[k - 1].mn) * 60 + c[k].s - c[k - 1].s + 86400) % 86400;
            if (x < c[k].t) return float(s + pas * double(x - c[k - 1].t) / std::max(0.001, double(c[k].t - c[k - 1].t)));
            s += pas;
        }
        return float(s + (x - c.back().t) * 30);  // l'allure normale du jeu
    }
    /// La neige : au sol, c'est celle du moteur (ground_snow.h). Dans l'air, une machine à flocons du jeu par case de deux grilles fixes dans le monde, l'une serrée
    /// autour de la caméra, l'autre large devant elle ; que l'on avance, saute ou exporte, chaque case neige pareil. Il ne neige pas sous un toit.
    struct Flocon { Vec p{}, r{}; int grille = 0; bool vu = false, garde = true, couvert = false, ici = false; vfx::Vie vie; };  // ici : à portée de la caméra maintenant, et pas seulement bientôt
    struct Grille { float pas, taille, de, a, bas; int etages; };
    static constexpr Grille GRILLES[2]{{2.5f, 1.8f, 0, 7, -2.5f, 3}, {5, 3.2f, 6, 21, -4, 3}};
    std::unordered_map<uint64_t, Flocon> flocons;
    float neigeAir = 0, neigeAir_ = 0;  // ce qu'il doit neiger ; la part des machines du jeu
    /// Pour la neige que l'on dessine (falling_snow.h) : la hauteur de ce qui couvre chaque case autour de la caméra, une fois pour toutes, les plus proches
    /// d'abord. Vrai quand celles qui comptent sont connues.
    struct Toit { int i = INT_MIN, j = 0; float z = 0; ULONGLONG revoir = 0; };
    std::vector<Toit> toits;
    int toitsConnus = 0;
    bool sonder(const Vec& o, int combien) {
        constexpr int R = 28;
        static const auto ordre = [] {
            std::vector<std::pair<int, int>> v;
            for (int i = -R; i <= R; i++) for (int j = -R; j <= R; j++) if (i * i + j * j <= R * R) v.push_back({i, j});
            std::stable_sort(v.begin(), v.end(), [](auto a, auto b) { return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second; });
            return v;
        }();
        if (toits.empty()) { toits.resize(chute::COTE * chute::COTE); const std::lock_guard<std::mutex> g(chute::g_verrou); std::fill_n(chute::g_toits, chute::COTE * chute::COTE, -1e6f); }
        const int ci = int(std::floor(o.x / chute::CASE)), cj = int(std::floor(o.y / chute::CASE));
        const ULONGLONG ici = GetTickCount64();
        bool pres = true;
        toitsConnus = 0;
        for (size_t n = 0; n < ordre.size(); n++) {
            const int i = ci + ordre[n].first, j = cj + ordre[n].second;
            const size_t ou = size_t(j & 63) * 64 + size_t(i & 63);
            Toit& t_ = toits[ou];
            const bool la = t_.i == i && t_.j == j;
            if (la && !(t_.revoir && ici > t_.revoir)) { toitsConnus++; continue; }
            if (combien-- <= 0) { pres &= la || n > 140; if (n > 140) break; continue; }
            const float x = (float(i) + 0.5f) * chute::CASE, y = (float(j) + 0.5f) * chute::CASE;
            Vec p{};
            Entite quoi{};
            const bool touche_ = tirs::toucher({x, y, o.z + 70, 0}, {x, y, o.z - 45, 0}, vh::appel<Entite>(jeu::PLAYER_PED_ID), p, quoi, 1);
            t_ = {i, j, touche_ ? p.z - 0.6f : -1e6f, touche_ ? 0 : ici + 3000};  // rien : la carte n'est peut-être pas encore chargée là
            chute::g_toits[ou] = t_.z;
        }
        return pres;
    }
    /// Les véhicules autour de la caméra : il ne neige pas dedans.
    struct Gabarit { float a[3]{}, b[3]{}; };
    std::unordered_map<uint64_t, Gabarit> gabarits;
    static constexpr float LOIN_AUTO = 20;
    /// Le script : ce que l'on ne sait pas encore de leurs modèles.
    void mesurer() {
        for (const Acteur& a : acteurs) {
            if (a.genre != prise::Voiture || !a.e || a.piste < 0 || d2(a.p, regard) > LOIN_AUTO * LOIN_AUTO) continue;
            const uint64_t m = P->pistes[size_t(a.piste)].modele;
            if (gabarits.count(m)) continue;
            Gabarit g;
            alignas(16) float u[4]{}, w[4]{};
            vh::appel(jeu::GET_MODEL_DIMENSIONS, m, static_cast<void*>(u), static_cast<void*>(w));
            memcpy(g.a, u, 12), memcpy(g.b, w, 12);
            gabarits.emplace(m, g);
        }
    }
    /// Le fil du jeu, une fois tout le monde à sa place pour l'image RANG.
    void abriter(long rang) {
        if (!chute::g_oui) return;
        static thread_local std::vector<std::pair<float, const Acteur*>> v;
        v.clear();
        for (const Acteur& a : acteurs) if (a.genre == prise::Voiture && a.e && a.montre && a.piste >= 0 && !P->pistes[size_t(a.piste)].seul) if (const float d = d2(a.p, regard); d < LOIN_AUTO * LOIN_AUTO) v.push_back({d, &a});
        std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        chute::Boite b[chute::AUTOS]{};
        uint32_t m = 0;
        for (const auto& [d, a] : v) {
            if (m == chute::AUTOS) break;
            const auto it = gabarits.find(P->pistes[size_t(a->piste)].modele);
            if (it == gabarits.end()) continue;
            const Gabarit& q = it->second;
            const trace::Repere r(a->p, a->r);
            const trace::V3 c = r((q.a[0] + q.b[0]) / 2, (q.a[1] + q.b[1]) / 2, (q.a[2] + q.b[2]) / 2);
            chute::Boite& x = b[m++];
            memcpy(x.c, &c, 12), memcpy(x.x, &r.d, 12), memcpy(x.y, &r.a, 12), memcpy(x.z, &r.h, 12);
            x.dx = (q.b[0] - q.a[0]) * 0.46f, x.dy = (q.b[1] - q.a[1]) * 0.47f, x.dz = (q.b[2] - q.a[2]) * 0.48f;
        }
        chute::donner(rang, dessin.oeil, tv, neigeAir);
        std::lock_guard<std::mutex> g(chute::g_verrou);
        memcpy(chute::g_autos, b, sizeof b), chute::g_combien = m;
    }
    bool chutePrete = true;  // tout ce qu'il faut autour de la caméra pour bien la montrer
    void neiger() {
        float sol;
        {
            std::lock_guard<std::mutex> g(ambiance::g_verrou);
            sol = ambiance::g_monde.neige, neigeAir = ambiance::g_monde.flocons;
        }
        ::neige::poser(sol > 0 && !P->tournage ? sol : -1);
        if (P->tournage) neigeAir = 0;
        const bool machines = chute::vouloir(neigeAir);  // les machines du jeu, si l'on ne peut pas la dessiner
        chutePrete = true;
        if (neigeAir > 0) mesurer();
        if (neigeAir > 0 && !machines) {
            chutePrete = sonder(regard, 40) && chute::pret();
            if (cameras::Vue v; planLa != -3 && (film::g_ouvert || avance()) && !P->cams.empty()) vueDuFilm(std::clamp(tv + 0.7f * float(vitesse), 0.f, P->duree), v), sonder(v.p, 24);
            neigeAir_ = 0;
        } else neigeAir_ = neigeAir;
        const float neigeAir = neigeAir_;
        // Le film est connu d'avance : les cases où la caméra sera dans une demi-seconde se remplissent déjà, sans que rien ne les attende.
        // Sans elles, un export patientait vingt-huit images à chaque mètre parcouru.
        struct Vu { Vec p; float ax, ay; } vus[2]{};
        int combien = 1;
        const auto voir = [](const Vec& p, const Vec& r) { return Vu{p, -std::sin(r.z), std::cos(r.z)}; };
        vus[0] = voir(regard, sens);
        if (cameras::Vue v; planLa != -3 && (film::g_ouvert || avance()) && !P->cams.empty()) vueDuFilm(std::clamp(tv + 0.5f * float(vitesse), 0.f, P->duree), v), vus[combien++] = voir(v.p, v.r);
        // Combien elle est loin d'être utile : devant la caméra et à portée. MOU : on ne l'éteint qu'un peu au-delà de là où on l'allume.
        const auto utile = [](const Vu& v, const Grille& g, const Vec& p, float mou) {
            const float x = p.x - v.p.x, y = p.y - v.p.y, d = std::hypot(x, y), z = p.z - v.p.z - g.bas;
            return d < g.a + mou && d > g.de - mou && z > -g.pas - mou && z < g.pas * float(g.etages) + mou && (!g.de || x * v.ax + y * v.ay > d * 0.35f - 2 * mou);
        };
        for (auto& [k, x] : flocons) {
            x.garde = false, x.ici = utile(vus[0], GRILLES[x.grille], x.p, 0);
            for (int i = 0; i < combien && neigeAir > 0; i++) x.garde |= utile(vus[i], GRILLES[x.grille], x.p, 2.5f);
        }
        if (neigeAir <= 0) return;
        int rayons = 16;
        for (int m = 0; m < combien; m++) for (int q = 0; q < 2; q++) {
            const Grille& g = GRILLES[q];
            const Vec& regard = vus[m].p;
            const int ci = int(std::floor(regard.x / g.pas)), cj = int(std::floor(regard.y / g.pas)), ck = int(std::floor((regard.z + g.bas) / g.pas)), n = int(g.a / g.pas) + 1;
            for (int i = ci - n; i <= ci + n; i++) for (int j = cj - n; j <= cj + n; j++) for (int k = ck; k < ck + g.etages; k++) {
                uint64_t h = 0xCBF29CE484222325ull + uint64_t(q);
                for (const int v : {i, j, k}) h = (h ^ uint32_t(v)) * 0x100000001B3ull, h ^= h >> 29;
                const auto part = [&](int d) { return float(h >> d & 0xFFF) / 4095.f; };
                if (part(0) > 0.2f + 0.8f * neigeAir) continue;  // plus il neige, plus de cases en font
                const Vec p{(float(i) + part(12)) * g.pas, (float(j) + part(24)) * g.pas, (float(k) + part(36)) * g.pas, 0};
                const uint64_t cle = uint64_t(q) << 63 | uint64_t(uint32_t(i) & 0x1FFFFF) << 42 | uint64_t(uint32_t(j) & 0x3FFFFF) << 20 | (uint32_t(k) & 0xFFFFF);
                auto it = flocons.find(cle);
                if (it != flocons.end() && it->second.vu) continue;
                if (it == flocons.end()) {
                    if (flocons.size() >= 180 || !utile(vus[m], g, p, 0)) continue;
                    it = flocons.emplace(cle, Flocon{p, {part(20) * 6.28f, part(32) * 6.28f, part(44) * 6.28f, 0}, q}).first;
                    it->second.ici = utile(vus[0], g, p, 0);
                }
                if (rayons-- <= 0) continue;
                Vec ou{};
                Entite quoi{};
                it->second.vu = true;
                // Une case couverte reste dans la liste, sans effet : on ne la sondera plus.
                if (tirs::toucher(p, {p.x, p.y, p.z + 60, 0}, vh::appel<Entite>(jeu::PLAYER_PED_ID), ou, quoi, 1)) it->second.couvert = true;
            }
        }
    }
    bool jouerFlocons(const vfx::Tableau& tab) {
        static const uint32_t MACHINE = vfx::numeroDe("ent_amb_snowmachine");
        vfx::Rythme y;
        y.avant = 6, y.pasMax = 0.25f, y.pasMin = 0.2f;
        bool la = chutePrete;
        const auto duree = [](float a, float b) { return b - a; };
        std::erase_if(flocons, [&](auto& f) {
            if (f.second.garde) return false;
            vfx::cesser(tab, f.second.vie, neigeAir_ <= 0);
            return true;
        });
        for (auto& [cle, x] : flocons) {
            const bool attendu = x.ici && !film::g_route;  // à venir, ou pendant la mise en route d'un export : on ne l'attend pas
            if (!x.vu) { la &= !attendu; continue; }
            if (x.couvert) continue;
            if (x.vie.phase == vfx::Vie::Finie) x.vie.phase = vfx::Vie::Absente;  // le jeu l'a éteinte
            const Flocon* const c = &x;
            const uint64_t k = cle;
            const bool prete = vfx::vivre(tab, x.vie, -1e6f, 1e9f, true, false, y, tv, [&](float, uint32_t tour) {
                vfx::Reglages g;
                g.ou = vfx::repere(c->p, c->r), g.taille = GRILLES[c->grille].taille;
                for (int i = 0; i < 4; i++) g.evo[i] = uint8_t(std::lround((0.45f + 0.55f * neigeAir_) * 255));
                bool neuf = false;
                return vfx::toucher(4, k, tour, MACHINE, false, g, neuf);
            }, duree);
            la &= prete || !attendu;
            effetsLa += x.vie.phase == vfx::Vie::La;
        }
        for (int& v : g_flocons) v = 0;
        for (const auto& [k, x] : flocons) g_flocons[0]++, g_flocons[1] += x.vu, g_flocons[2] += x.couvert, g_flocons[3] += x.vie.phase == vfx::Vie::La, g_flocons[4] += x.vie.refus > 0;
        return la || (!film::g_ouvert && avance());  // en lecture, on ne l'attend pas
    }
    void monde() {
        if (P->monde.empty()) return;
        auto it = std::upper_bound(P->monde.begin(), P->monde.end(), tv, [](float x, const MondeCle& c) { return x < c.t; });
        const int i = it == P->monde.begin() ? 0 : int(it - P->monde.begin()) - 1;
        const MondeCle& m = P->monde[size_t(i)];
        ambiance::Monde v;
        int version;
        {
            std::lock_guard<std::mutex> g(ambiance::g_verrou);
            v = ambiance::g_monde, version = ambiance::g_version;
        }
        const bool change = std::exchange(mondeVu, version) != version;
        if (change) oeil.surprendre(15000);  // le ciel du jeu met quelques secondes à changer
        if (v.heure) {
            const int s = int(std::floor(v.h * 3600 + v.mn * 60 + (v.fige ? 0 : horloge(tv) - horloge(v.ref)))), j = (s % 86400 + 86400) % 86400;
            // Entre deux secondes de la prise, l'horloge du jeu avance toute seule ; figée, elle est retenue à chaque passage.
            if (v.fige || change || secondeMise != i) vh::appel(jeu::SET_CLOCK_TIME, j / 3600, j / 60 % 60, j % 60, false);
        } else if (change || secondeMise != i) vh::appel(jeu::SET_CLOCK_TIME, m.h, m.mn, m.s, false);
        const float heureAvant = heureLa;
        heureLa = v.heure ? float(v.h * 3600 + v.mn * 60) + (v.fige ? 0 : horloge(tv) - horloge(v.ref)) : horloge(tv);
        if (change && secondeMise >= 0 && std::fabs(heureLa - heureAvant) > 60) meches::g_oeilJusque = GetTickCount64() + 6000;
        secondeMise = i;
        // À chaque image, sinon le jeu reprend la sienne.
        vh::appel(jeu::SET_CURR_WEATHER_STATE, v.meteo ? v.meteo : m.avant, v.meteo ? v.meteo : m.apres, v.meteo ? 0.0f : m.melange, false);
    }
    /// La caméra de l'enregistrement, à l'instant X.
    void enregistree(float x, Vec& p, Vec& r, float& c) const {
        auto it = std::upper_bound(P->cams.begin(), P->cams.end(), x, [](float y, const Camera& k) { return y < k.t; });
        const Camera& a = it == P->cams.begin() ? *it : *(it - 1);
        const Camera& b = it == P->cams.end() ? a : *it;
        float k = b.t > a.t ? (x - a.t) / (b.t - a.t) : 0;
        k = k < 0 ? 0 : k > 1 ? 1 : k;
        if (saut(vec(a.p), vec(b.p), 3, b.t - a.t)) k = 0;  // un changement de plan du jeu
        p = vec(a.p), r = vec(a.r);
        p.x += (b.p[0] - a.p[0]) * k, p.y += (b.p[1] - a.p[1]) * k, p.z += (b.p[2] - a.p[2]) * k;
        r.x = melerAngle(a.r[0], b.r[0], k), r.y = melerAngle(a.r[1], b.r[1], k), r.z = melerAngle(a.r[2], b.r[2], k);
        c = a.champ + (b.champ - a.champ) * k;
    }

    // ---- les caméras du montage (cameras.h)
    cameras::Film plans;                // celles de ce passage du film
    cameras::Vue optique;               // l'objectif de l'image en cours, que le script pose (objectif)
    int plansVus = -1, planLa = -9;     // la version reçue ; le plan montré : -1 l'enregistrement, -3 la vue libre
    bool trajetsDits = true;
    ULONGLONG trajetsA = 0, oeilA = 0;
    std::string oeilDit;
    cameras::Monde sujets{[this](int i, float x, Vec& o, Vec& r) {
                              if (i == lumieres::SUJET_CAMERA) {
                                  cameras::Vue v;
                                  return vueDuFilm(std::clamp(x, 0.f, P->duree), v), o = v.p, r = v.r, true;
                              }
                              if (i < 0 || size_t(i) >= P->pistes.size() || P->pistes[size_t(i)].ecartee || P->pistes[size_t(i)].cles.empty()) return false;
                              const Piste& p = P->pistes[size_t(i)];
                              return placeA(p, std::clamp(x, p.debut, std::max(p.debut, std::min(p.fin, P->duree) - 0.001f)), o, r), true;
                          },
                          [this](int i) { return i < 0 ? 0.f : P->pistes[size_t(i)].genre == prise::Ped ? 0.45f : P->pistes[size_t(i)].genre == prise::Voiture ? 0.3f : 0.f; }};
    /// De combien avance le film entre deux instants de la prise.
    double ecartDeFilm(float de, float a) const {
        std::lock_guard<std::mutex> g(g_verrouDefilement);
        return g_defilement.duree(a) - g_defilement.duree(de);
    }
    double filmA(float x) const {
        std::lock_guard<std::mutex> g(g_verrouDefilement);
        return plans.film + g_defilement.duree(x) - g_defilement.duree(plans.prise);
    }
    /// Ce que montre le film à l'instant X de la prise. Rend le rang du plan, ou -1 : la caméra de l'enregistrement.
    int vueDuFilm(float x, cameras::Vue& v) const {
        if (!plans.plans.empty()) {
            const float F = float(filmA(x));
            for (size_t i = 0; i < plans.plans.size(); i++)
                if (const auto& c = plans.plans[i]; F >= c.de - cameras::BORD && F < c.a - cameras::BORD) return v = cameras::voir(c, F, x, sujets), int(i);
        }
        v = {};
        enregistree(x, v.p, v.r, v.champ);
        return -1;
    }
    float ebloui = 0;  // le flash auquel l'œil du jeu s'est fait
    float eclair = 0;           // le flash de la caméra du film, de 0 à 1
    int planFilm = -1;          // dans la vue libre : le plan que montre le film, et sa vue
    cameras::Vue vueFilm;
    /// Où sera la caméra dans S secondes.
    Vec regardDans(float s) const {
        if (planLa == -3) return regard;
        cameras::Vue v;
        vueDuFilm(std::min(tv + s * std::max(1.f, float(vitesse)), P->duree), v);
        return v.p;
    }
    void camera(float dt) {
        if (P->tournage) {  // celle du jeu, derrière le joueur
            planLa = -3, regard = direct::vuePlace.operator()<Vec>(), sens = direct::vueRotation.operator()<Vec>(2), champ = direct::vueChamp.operator()<float>();
            return;
        }
        if (P->cams.empty()) return;
        if (const int n = cameras::g_version; n != plansVus && !enChargement) {
            {
                std::lock_guard<std::mutex> g(cameras::g_verrou);
                plans = cameras::g_film;
            }
            for (auto& c : plans.plans) cameras::preparer(c, sujets);
            plansVus = n, trajetsDits = false;
            direAncres();
        }
        cameras::Vue v;
        int plan = vueDuFilm(tv, v), pilote = -1;
        const cameras::Vue film = v;
        planFilm = plan, vueFilm = v;
        eclair = plan >= 0 ? plans.plans[size_t(plan)].flash : 0;
        if (cameras::voler(dt, v, pilote)) {
            plan = -3;
            if (pilote >= 0 && size_t(pilote) < plans.plans.size()) {  // on voit ce que verra la caméra que l'on déplace
                const auto& c = plans.plans[size_t(pilote)];
                cameras::Point s;
                cameras::entrePoints(c, float(filmA(tv)) - c.de, s);
                v.flou = c.flou, v.diaph = c.diaph, v.map = s.map;
                if (Vec o, r; c.nette && (cameras::mire(c, sujets, tv, o) || (c.genre == 'o' && cameras::milieu(c, sujets, tv, o)))) v.map = cameras::distance(v, o);
                else if (c.nette && sujets.ou(c.sujet, tv, o, r)) o.z += sujets.haut(c.sujet), v.map = cameras::distance(v, o);
            } else v.map = film.map;
        }
        if (std::exchange(planLa, plan) != plan && planLa != -3) oeil.surprendre(), film::couper();
        if (d2(regard, v.p) > 5 * 5) film::couper();
        regard = v.p, sens = v.r, champ = v.champ, optique = v, camDonnees[0] = v.p;
        entendre();
        Vec tourne = v.r;
        film::decaler(tourne, champ, trace::g_haut);
        for (const int c : {cam, camFloue})
            if (c) direct::camPlace(c, v.p, false), direct::camRotation(c, tourne, 2, false), direct::camChamp(c, champ);
        camMise = true;
        direOeil();
    }
    /// Ce que font entendre les VFX en ce moment. Un coup est dit un peu d'avance : le son se prépare avant l'image.
    void bruiter(bruitage::Liste& l) {
        prendreArtifices();
        const float F = magieA(tv);
        for (const auto& x : magie.l) {
            const auto& plan = x.l.plan;
            if (x.son <= 0 || x.volume <= 0) continue;
            Vec p, r;
            cameras::Point s;
            lumieres::placer(x.l, std::clamp(F, plan.de, plan.a), tv, sujets, p, r, s);
            const bool avantLui = x.deja || plan.de < magie.film - 0.05f;
            float v = x.volume;
            if (!x.coup) {
                v *= std::clamp((F - plan.de) / std::max(x.l.entree, avantLui ? 0.02f : 0.3f), 0.f, 1.f) * std::clamp(1 + (plan.a - F) / 0.4f, 0.f, 1.f);
                if (x.l.sortie > 0.001f) v *= std::clamp((plan.a - F) / x.l.sortie, 0.f, 1.f);
                if (v > 0 && l.n < bruitage::MAX) l.l[l.n++] = {x.cle << 16, x.son, avantLui ? plan.xde - x.avant : plan.xde, x.hauteur, v, p};
                continue;
            }
            int de, vers;
            artifices::compter(x, tv + 0.12f, de, vers);
            for (int n = std::max(de, vers - 5); n <= vers && l.n < bruitage::MAX; n++) {
                const float nait = plan.xde + float(n) * x.repete;
                if (tv >= nait - 0.12f && tv < nait + 20) l.l[l.n++] = {x.cle << 16 | uint64_t(n + 1), x.son, nait, x.hauteur, v, p};
            }
        }
    }
    /// Le son suit l'image, et vient de là où elle est prise.
    bool sonOuvert = false;
    void entendre() {
        if (!std::exchange(sonOuvert, true)) {
            auto poses = [](const std::vector<Camera>& l) {
                std::vector<ecoute::Pose> c;
                c.reserve(l.size());
                for (const Camera& k : l) c.push_back({k.t, vec(k.p), vec(k.r)});
                return c;
            };
            std::vector<ecoute::Ajout> ajouts;
            for (const auto& u : P->couches) {
                auto b = std::make_shared<ecoute::Bande>();
                b->nom = u.nom, b->cams = poses(u.cams);
                for (const Piste& p : P->pistes) {
                    if (p.couche != u.n || p.genre == prise::Objet || p.cles.empty()) continue;
                    ecoute::Trajet t;
                    t.rayon = p.genre == prise::Voiture ? 5.f : 3.f;
                    for (const Cle& c : p.cles) t.ou.push_back({c.t - u.a, vec(c.p)});
                    b->siens.push_back(std::move(t));
                }
                if (!b->siens.empty()) ajouts.push_back({std::move(b), u.a, u.de, u.fin, u.n});
            }
            ecoute::ouvrir(P->nom, poses(P->cams), std::move(ajouts));
        }
        ecoute::Ordre o;
        o.t = tv, o.film = filmA(tv), o.v = vitesse, o.joue = avance(), o.cachees = g_cachees, o.ailleurs = planLa != -1, o.plan = planLa, o.o = voix::oreille(regard, sens), o.clip = o.o, o.q = avant.QuadPart;
        if (Vec p, r; o.ailleurs) { float c_; enregistree(tv, p, r, c_), o.clip = voix::oreille(p, r); }
        bruiter(o.vfx);
        if (film::g_ouvert) o.joue = false, video::entendre(o);  // l'export mélange son son à part
        ecoute::suivre(o);
    }
    /// « ancres <plan>!<x>,<y>,<z>/…;… » : où était, à l'instant où l'on a posé chaque point, ce autour de quoi tourne une caméra. La page s'en
    /// sert pour la détacher sans rien changer à son mouvement.
    void direAncres() const {
        if (!annoncer) return;
        std::string s;
        char t_[96];
        for (size_t i = 0; i < plans.plans.size(); i++) {
            const auto& c = plans.plans[i];
            if (c.genre != 'o' || c.seul) continue;
            s += (s.empty() ? "" : ";") + std::to_string(i) + "!";
            for (size_t k = 0; k < c.points.size(); k++) {
                Vec o{};
                cameras::milieu(c, sujets, c.points[k].ta, o);
                snprintf(t_, sizeof t_, "%s%.4f,%.4f,%.4f", k ? "/" : "", double(o.x), double(o.y), double(o.z)), s += t_;
            }
        }
        annoncer("ancres " + s);
    }
    /// « oeil <plan> <x> <y> <z> <rx> <ry> <rz> <champ> <mise au point> » : d'où l'on voit. À chaque image tant que la page dessine par-dessus.
    /// Dans la vue libre, la même chose pour ce que montre le film. Puis, s'il y a lieu, ce que regarde la caméra du film et ce à quoi elle est accrochée.
    void direOeil() {
        if (!annoncer) return;
        const ULONGLONG ici_ = GetTickCount64();
        if (!cameras::g_montrer && planLa != -3 && ici_ - oeilA < 200) return;
        char t_[420];
        snprintf(t_, sizeof t_, "oeil %d %.3f %.3f %.3f %.5f %.5f %.5f %.3f %.3f", planLa, double(regard.x), double(regard.y), double(regard.z), double(sens.x), double(sens.y), double(sens.z), double(champ), double(optique.map));
        const cameras::Vue& f = vueFilm;
        if (planLa == -3) {  // et ce que montre le film à cet instant : la page y dessine sa caméra
            const size_t n = strlen(t_);
            snprintf(t_ + n, sizeof t_ - n, " %d %.3f %.3f %.3f %.5f %.5f %.5f %.3f %.3f", planFilm, double(f.p.x), double(f.p.y), double(f.p.z), double(f.r.x), double(f.r.y), double(f.r.z), double(f.champ), double(f.map));
        }
        const size_t bout = strlen(t_);
        if (f.la) snprintf(t_ + bout, sizeof t_ - bout, " %.3f %.3f %.3f %.3f %.3f %.3f", double(f.vise.x), double(f.vise.y), double(f.vise.z), double(f.autour.x), double(f.autour.y), double(f.autour.z));
        const size_t fin_ = strlen(t_);
        snprintf(t_ + fin_, sizeof t_ - fin_, " t%.4f", double(tv));  // l'instant de la prise que montre cette image : un point posé d'ici est le sien
        if (oeilDit == t_ && ici_ - oeilA < 1000) return;
        annoncer(t_), oeilDit = t_, oeilA = ici_;
        if (!cameras::g_montrer || trajetsDits || ici_ - trajetsA < 70) return;
        trajetsDits = true, trajetsA = ici_, annoncer(decrireTrajets());
    }
    /// « trajets <plan>!<x>,<y>,<z>,<rx>,<ry>,<rz>,<champ>,<instant de la prise>/…!<x>,<y>,<z>/…;… » : le chemin de chaque caméra du passage et ses points ; -1 : l'enregistrement.
    mutable std::vector<std::vector<Vec>> chemins;  // les mêmes, pour le tracé : l'enregistrement, puis chaque plan
    std::string decrireTrajets() const {
        std::string s = "trajets ";
        chemins.clear();
        char t_[160];
        auto un = [&](int k, float de, float a, auto&& vue) {
            const int n = std::clamp(int((a - de) * 8), 1, 60);
            s += std::to_string(k) + "!";
            chemins.emplace_back();
            for (int i = 0; i <= n; i++) {
                const float x = de + (a - de) * float(i) / float(n);
                const cameras::Vue v = vue(x);
                chemins.back().push_back(v.p);
                snprintf(t_, sizeof t_, "%s%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.2f,%.3f", i ? "/" : "", double(v.p.x), double(v.p.y), double(v.p.z), double(v.r.x), double(v.r.y), double(v.r.z), double(v.champ), double(x));
                s += t_;
            }
            s += "!";
        };
        un(-1, plans.prise, std::max(plans.prise + 0.01f, std::min(plans.fin, P->duree)), [&](float x) { cameras::Vue v; enregistree(x, v.p, v.r, v.champ); return v; });
        for (size_t k = 0; k < plans.plans.size(); k++) {
            const auto& c = plans.plans[k];
            s += ";";
            un(int(k), c.xde, c.xa, [&](float x) { return cameras::voir(c, std::clamp(float(filmA(x)), c.de, c.a), x, sujets); });
            for (size_t i = 0; i < c.points.size(); i++) {
                const float F = std::clamp(c.de + c.points[i].t, c.de, c.a);
                const cameras::Vue v = cameras::voir(c, F, c.points[i].tx, sujets);
                snprintf(t_, sizeof t_, "%s%.2f,%.2f,%.2f", i ? "/" : "", double(v.p.x), double(v.p.y), double(v.p.z)), s += t_;
            }
        }
        return s;
    }
    /// La profondeur de champ et le guide de mise au point, posés depuis le script quand ils changent.
    /// Une caméra du jeu garde son objectif une fois qu'on lui en a donné un : celui du montage a donc la sienne, et l'image de
    /// l'enregistrement reste exactement celle du jeu.
    int camFloue = 0;
    bool allait = false;        // la lecture avançait au passage d'avant
    cameras::Vue optiqueMise;
    bool guideMis = false;
    void objectif() {
        const bool guide = cameras::g_guide && optique.flou;
        if (std::exchange(guideMis, guide) != guide) vh::appel(jeu::GUIDE_MISE_AU_POINT, guide);
        if (!cam || (!optique.flou && !optiqueMise.flou)) return;
        if (!camFloue) camFloue = vh::appel<int>(jeu::CREATE_CAMERA_WITH_PARAMS, DEFAULT_SCRIPTED_CAMERA, optique.p, optique.r, optique.champ, false, 2), optiqueMise.diaph = 0;
        if (!camFloue) return;
        if (optique.flou && optique.diaph != optiqueMise.diaph) {
            // Diaphragme, deux distances, focale, deux focales, puis ce que le jeu doit en suivre : ici le diaphragme seul (mesuré).
            struct { float n = 0, d[2]{0.5f, 256}, f = 35, g[2]{35, 50}; uint8_t oui[8]{1}; } o;
            o.n = optique.diaph;
            vh::appel(jeu::SET_CAM_DOF_PARAMS, camFloue, reinterpret_cast<uint64_t>(&o));
        } else if (!optique.flou) optique.diaph = optiqueMise.diaph;
        if (optique.flou) vh::appel(jeu::SET_CAM_FOCUS_DISTANCE, camFloue, optique.map);
        if (optique.flou != optiqueMise.flou) vh::appel(jeu::SET_CAM_ACTIVE, optique.flou ? camFloue : cam, true), vh::appel(jeu::SET_CAM_ACTIVE, optique.flou ? cam : camFloue, false);
        optiqueMise = optique;
    }

    // ---- les lampes et les caméras tracées dans l'image du jeu (overlay.h)
    /// Rose : ce qui est choisi. Rose pâle : ce que montre le film. Le reste est blanc.
    static constexpr uint32_t ROSE = 0xFF8DB7, PALE = 0xFFD3E2, BLANC = 0xFFFFFF, SOMBRE = 0x1B1B26, ENCRE = 0x15151C;
    enum : uint32_t { CLE_CAMERA = 0x10000, CLE_CHEMIN = 0x20000, CLE_LUMIERE = 0x30000, CLE_CHEMIN_LUMIERE = 0x40000, CLE_CONTOUR = 0x50000, CLE_POINT = 0x60000, CLE_FLECHE = 0x70000, CLE_ARTIFICE = 0x80000 };
    trace::Dessin dessin;
    etiquette::Reserve reserve;
    Noms noms;
    int nomsVus = -1;
    float page = 1;  // pixels de l'image pour un pixel de la page
    std::string ciblesDites;
    const std::string* texteDe(const std::string& cle) const { const auto i = noms.textes.find(cle); return i == noms.textes.end() || i->second.empty() ? nullptr : &i->second; }
    /// Un nom au-dessus ou au-dessous de P, à RAYON pixels. CIBLE : ce que la page reçoit pour savoir où l'on clique.
    void nommer(const std::string& cle, const trace::V3& p, float rayon, bool dessous, uint32_t fond, uint32_t cible, const char* sous = "") {
        const std::string* t_ = texteDe(cle);
        if (!t_) return;
        const bool plein = fond != SOMBRE;
        const float dy = rayon + 20 * page;
        dessin.nom(p, 0, dessous ? dy : -dy, reserve.prendre(*t_, sous, {fond, plein ? ENCRE : BLANC, plein ? 1.f : 0.88f, false}, page), cible);
    }
    /// Les points d'un trajet : des losanges, numérotés sur celui qui est choisi.
    void losanges(uint32_t cle, const std::vector<std::pair<int, Vec>>& l, uint32_t teinte, bool choisie, int vise) {
        const float k = page / dessin.pixels();
        for (size_t n = 0; n < l.size(); n++) {
            const trace::V3 p{l[n].second.x, l[n].second.y, l[n].second.z};
            if (dessin.loin(p) < 0.3f) continue;
            const bool la = choisie && l[n].first == vise;
            dessin.groupe(cle + uint32_t(l[n].first), p);
            dessin.disque(p, (la ? 8 : 6) * k, trace::couleur(la ? BLANC : teinte, 1), trace::couleur(0, 0.75f), 2 * k, 4);
            if (choisie) dessin.nom(p, 20 * page, 0, reserve.prendre(std::to_string(n + 1), "", {SOMBRE, BLANC, 0.7f, true}, page), 0, false);
        }
    }
    void finirTrace() {
        std::string m = "cibles ";
        char t_[80];
        for (const auto& c : dessin.cibles) if (c.cle) snprintf(t_, sizeof t_, "%u,%d,%d,%d,%d;", c.cle, int(c.x * 10000 / float(trace::g_large)), int(c.y * 10000 / float(trace::g_haut)), int(c.l * 10000 / float(trace::g_large)), int(c.h * 10000 / float(trace::g_haut))), m += t_;
        if (film::g_ouvert) trace::sauter(cadence::manquees()), film::retenir(trace::g_rang + 1);
        abriter(trace::g_rang + 1);
        trace::donner(dessin);
        if (annoncer && m != ciblesDites) annoncer(m), ciblesDites.swap(m);
    }
    bool aTracer = false, traceBon = false;
    int traceDit = -1;
    /// La couleur d'une lumière, assez claire pour que ses bords se lisent.
    static uint32_t eclaircir(const float* v) {
        uint32_t c = 0;
        for (int i = 0; i < 3; i++) c = c << 8 | uint32_t(std::clamp(0.45f + 0.55f * v[i], 0.f, 1.f) * 255);
        return c;
    }
    void commencerTrace() {
        trace::demander();
        const bool bon = traceBon = trace::pret();
        if (annoncer && std::exchange(traceDit, int(bon)) != int(bon)) annoncer(bon ? "trace 1" : "trace 0");  // sinon la page dessine elle-même
        aTracer = bon && annoncer && !g_sansRepere && (planLa == -3 || !avance());
        if (const int n = g_nomsVersion; std::exchange(nomsVus, n) != n) { std::lock_guard<std::mutex> g(g_verrouNoms); noms = g_noms; }
        page = float(trace::g_haut) / noms.haut;
        dessin.debut(regard, sens, champ);
    }
    void nommerCamera(const std::string& cle, const Vec& p, bool dessous, uint32_t fond, uint32_t cible, const char* sous) {
        const trace::V3 q{p.x, p.y, p.z};
        if (dessin.loin(q) >= 0.3f) nommer(cle, q, 0.17f * trace::echelle(dessin, q) * dessin.parMetre(q), dessous, fond, cible, sous);
    }
    /// Les caméras du film, là où elles sont à cet instant, et leur chemin.
    void tracerCameras() {
        if (!aTracer) return;
        if (!cameras::g_montrer) {  // cachées : il ne reste que les poignées de celle que l'on déplace
            if (planLa == -3 && planFilm >= 0 && planFilm == cameras::g_choisie && cameras::g_vol.plan < 0 && !joue) gizmo::tracer(dessin, CLE_FLECHE, vueFilm.p, vueFilm.r, true, false, page / dessin.pixels());
            return;
        }
        const float format = float(trace::g_large) / float(std::max(1, int(trace::g_haut)));
        auto chemin = [&](size_t k, uint32_t c, float a) {
            if (k >= chemins.size() || chemins[k].empty()) return;
            dessin.groupe(CLE_CHEMIN + uint32_t(k), chemins[k][0]);
            for (size_t i = 1; i < chemins[k].size(); i++) {
                const Vec &p = chemins[k][i - 1], &q = chemins[k][i];
                dessin.ligne({p.x, p.y, p.z}, {q.x, q.y, q.z}, trace::couleur(c, a), 2);
            }
        };
        if (planLa == -3) {
            chemin(0, 0xFFFFFF, 0.45f);
            Vec p, r;
            float c = 0;
            if (planFilm < 0) p = vueFilm.p, r = vueFilm.r, c = vueFilm.champ; else enregistree(tv, p, r, c);
            const uint32_t teinte = planFilm < 0 ? PALE : BLANC;
            dessin.groupe(CLE_CAMERA + 0xFFFF, p), trace::camera(dessin, p, r, c, format, teinte, false);
            nommerCamera("c-1", p, false, planFilm < 0 ? PALE : SOMBRE, 0, "");
        }
        const float F = float(filmA(tv));
        for (size_t i = 0; i < plans.plans.size(); i++) {
            const auto& c = plans.plans[i];
            const bool filme = int(i) == planFilm, choisie = int(i) == cameras::g_choisie;
            const uint32_t teinte = choisie ? ROSE : filme ? PALE : BLANC;
            const bool dedans = planLa == int(i) || (cameras::g_vol.oui && cameras::g_vol.plan == int(i));
            if (!dedans || c.points.size() > 1) chemin(i + 1, teinte, choisie || filme ? 0.9f : 0.5f);
            if (c.points.size() > 1) {
                std::vector<std::pair<int, Vec>> l;
                for (size_t k = 0; k < c.points.size(); k++)
                    if (const float x = c.points[k].t; x >= -1e-3f && x <= c.a - c.de + 1e-3f) l.push_back({int(k), cameras::voir(c, std::clamp(c.de + x, c.de, c.a), c.points[k].tx, sujets).p});
                losanges(CLE_POINT + uint32_t(i) * 256, l, teinte, choisie, noms.pointCamera);
            }
            if (dedans) continue;
            const cameras::Vue v = filme ? vueFilm : cameras::voir(c, std::clamp(F, c.de, c.a), std::clamp(tv, std::min(c.xde, c.xa), std::max(c.xde, c.xa)), sujets);
            dessin.groupe(CLE_CAMERA + uint32_t(i), v.p), trace::camera(dessin, v.p, v.r, v.champ, format, teinte, choisie);
            char angle[16];
            snprintf(angle, sizeof angle, "%d°", int(std::lround(v.champ)));
            nommerCamera("c" + std::to_string(i), v.p, choisie && planLa == -3, teinte == BLANC ? SOMBRE : teinte, 100 + uint32_t(i), angle);
            if (choisie && filme && planLa == -3 && !joue) gizmo::tracer(dessin, CLE_FLECHE, v.p, v.r, true, false, page / dessin.pixels());
            if (v.la && c.genre != 'l') dessin.ligne({v.p.x, v.p.y, v.p.z}, {v.vise.x, v.vise.y, v.vise.z}, trace::couleur(teinte, 0.5f), 1.5f), dessin.point({v.vise.x, v.vise.y, v.vise.z}, trace::couleur(teinte, 1), 7);
        }
    }

    // ---- les lumières du montage (lights.h)
    lumieres::Film eclairage;
    int eclairageVu = -1, plansEclaires = -1;
    std::vector<lampe::Lampe> allumees;
    std::string lueursDites;
    ULONGLONG lueursA = 0;
    /// Si une lumière se dessine dans l'image à l'instant F. Dans la vue libre : allumée, ou choisie. Dans le film : allumée, et si elle est
    /// accrochée à la caméra, tant que c'est la caméra avec laquelle on l'a posée ; la suivante l'aurait devant l'objectif.
    bool seDessine(const lumieres::Lumiere& l, float F, bool allumee, bool choisie) const {
        if (planLa == -3) return allumee || choisie;
        if (!allumee || l.plan.sujet != lumieres::SUJET_CAMERA) return allumee;
        cameras::Point s;
        cameras::entrePoints(l.plan, F - l.plan.de, s);
        const float quand = std::clamp(l.plan.de + s.tc, l.plan.de, std::max(l.plan.de, l.plan.a - 0.01f));
        int sienne = -1;
        for (size_t i = 0; i < plans.plans.size() && sienne < 0; i++) if (const auto& c = plans.plans[i]; quand >= c.de - 0.002f && quand < c.a - 0.002f) sienne = int(i);
        return sienne == planFilm;
    }
    /// Le chemin de ce qui est choisi, tel qu'il est autour de ce qu'il suit à cet instant : dans l'image, et pour la page.
    void tracerChemin(const lumieres::Lumiere& l, uint32_t cle, uint32_t clePoints, int vise) {
        if (l.plan.points.size() < 2) return;
        const float a = l.plan.points.front().t, b = l.plan.points.back().t;
        trace::V3 avant_{};
        dessin.groupe(cle, l.plan.points.front().p);
        for (int i = 0; i <= 48; i++) {
            Vec p, r;
            cameras::Point s;
            lumieres::placer(l, l.plan.de + a + (b - a) * float(i) / 48, tv, sujets, p, r, s);
            const trace::V3 q{p.x, p.y, p.z};
            if (i) dessin.ligne(avant_, q, trace::couleur(ROSE, 0.9f), 2);
            avant_ = q;
        }
        std::vector<std::pair<int, Vec>> pl;
        for (size_t k = 0; k < l.plan.points.size(); k++) {
            const float u = l.plan.points[k].t;
            if (u < -1e-3f || u > l.plan.a - l.plan.de + 1e-3f) continue;
            Vec p, r;
            cameras::Point s;
            lumieres::placer(l, l.plan.de + u, tv, sujets, p, r, s), pl.push_back({int(k), p});
        }
        losanges(clePoints, pl, ROSE, true, vise);
    }
    void direChemin(const lumieres::Lumiere* l, std::string& m) const {
        if (!l || l->plan.points.size() < 2) return void(m += "!");
        char t_[80];
        auto un = [&](float u, bool premier) {
            Vec p, r;
            cameras::Point s;
            lumieres::placer(*l, l->plan.de + u, tv, sujets, p, r, s);
            snprintf(t_, sizeof t_, "%s%.2f,%.2f,%.2f", premier ? "" : "/", double(p.x), double(p.y), double(p.z)), m += t_;
        };
        const float a = l->plan.points.front().t, b = l->plan.points.back().t;
        for (int i = 0; i <= 32; i++) un(a + (b - a) * float(i) / 32, !i);
        m += "!";
        for (size_t i = 0; i < l->plan.points.size(); i++) un(l->plan.points[i].t, !i);
    }

    // ---- les effets spéciaux du montage (placed_vfx.h)
    artifices::Film magie;
    int magieVue = -1, plansMagie = -1;
    std::string artifsDits;
    ULONGLONG artifsA = 0;
    std::vector<artifices::Tir> aCouper;
    void prendreArtifices() {
        const int n = artifices::g_version, c = plansVus;
        if (n == magieVue && c == plansMagie) return;
        artifices::Film neuf;
        {
            std::lock_guard<std::mutex> g(artifices::g_verrou);
            neuf = artifices::g_film;
        }
        for (auto& x : neuf.l) cameras::preparer(x.l.plan, sujets);
        for (auto& t : artifices::reprendre(neuf, magie)) aCouper.push_back(std::move(t));
        magie = std::move(neuf), magieVue = n, plansMagie = c;
    }
    float magieA(float x) const { return magie.film + float(ecartDeFilm(magie.prise, x)); }
    /// Où ils sont, dans l'image et pour la page.
    void montrerArtifices() {
        if (enChargement) return;
        prendreArtifices();
        const bool dire = annoncer && (artifices::g_montrer || (!artifsDits.empty() && !magie.l.empty()));
        if (!dire) return;
        if (!artifices::g_montrer) return annoncer("artifs !!"), artifsDits.clear();
        const float F = magieA(tv);
        const int choisi_ = artifices::g_choisi;
        std::string m = "artifs ";
        char t_[160];
        for (size_t i = 0; i < magie.l.size(); i++) {
            const auto& x = magie.l[i];
            Vec p, r;
            cameras::Point s;
            lumieres::placer(x.l, F, tv, sujets, p, r, s);
            const bool dedans = F >= x.l.plan.de - cameras::BORD && F < x.l.plan.a - cameras::BORD, sien = int(i) == choisi_;
            snprintf(t_, sizeof t_, "%s%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%d", i ? ";" : "", int(i), double(p.x), double(p.y), double(p.z), double(r.x), double(r.y), double(r.z), int(dedans));
            m += t_;
            if (!aTracer || !(dedans || sien)) continue;
            const trace::V3 q{p.x, p.y, p.z};
            if (dessin.loin(q) < 0.3f) continue;
            const float k = page / dessin.pixels();
            dessin.groupe(CLE_ARTIFICE + uint32_t(i), q);
            // Une étincelle : quatre branches et un rond.
            const uint32_t c = trace::couleur(sien ? ROSE : BLANC, dedans ? 1 : 0.6f);
            const float grand = 15 * page / dessin.parMetre(q);
            for (const auto& [a, b] : {std::pair{0.f, 1.f}, {1.f, 0.f}, {0.62f, 0.62f}, {-0.62f, 0.62f}}) {
                const trace::V3 u = (dessin.oeil.d * a + dessin.oeil.h * b) * grand;
                if (sien && gizmo::g_mode == gizmo::Deplacer) break;  // le gizmo y est
                dessin.ligne(q - u, q + u, trace::couleur(0, 0.6f), 5 * k), dessin.ligne(q - u, q + u, c, 2.5f * k);
            }
            nommer("a" + std::to_string(i), q, sien ? 24 * page : 16 * page, true, sien ? ROSE : SOMBRE, 2000 + uint32_t(i));
            if (sien && !avance() && dedans) gizmo::tracer(dessin, CLE_FLECHE + 3, p, r, true, true, k);
        }
        if (aTracer && choisi_ >= 0 && size_t(choisi_) < magie.l.size()) tracerChemin(magie.l[size_t(choisi_)].l, CLE_CHEMIN_LUMIERE + 1, CLE_POINT + 0x9000, noms.pointArtifice);
        m += "!";
        direChemin(choisi_ >= 0 && size_t(choisi_) < magie.l.size() ? &magie.l[size_t(choisi_)].l : nullptr, m);
        const ULONGLONG ici_ = GetTickCount64();
        if (m == artifsDits && ici_ - artifsA < 1000) return;
        annoncer(m), artifsDits.swap(m), artifsA = ici_;
    }
    /// Une image de leur vie. Vrai quand ils sont tous à l'instant.
    bool jouerArtifices(const vfx::Tableau& tab, vfx::Rythme y) {
        prendreArtifices();
        for (auto& t_ : aCouper) for (vfx::Vie* v : {&t_.vie, &t_.suite}) vfx::cesser(tab, *v);
        aCouper.clear();
        bool la = true;
        const auto duree = [](float a, float b) { return b - a; };
        const float F = magieA(tv);
        y.reste = 26;
        for (auto& x : magie.l) {
            const auto& plan = x.l.plan;
            y.avant = x.avant;
            int de, vers;
            artifices::compter(x, tv, de, vers);
            std::erase_if(x.tirs, [&](auto& t_) {
                if (t_.n >= de && t_.n <= vers) return false;
                for (vfx::Vie* v : {&t_.vie, &t_.suite}) vfx::cesser(tab, *v);
                return true;
            });
            for (int n = de; n <= vers; n++) if (std::none_of(x.tirs.begin(), x.tirs.end(), [&](const auto& t_) { return t_.n == n; })) x.tirs.push_back({n}), x.tirs.back().pose = x.pose;
            cameras::Point ici;
            cameras::entrePoints(plan, std::clamp(F, plan.de, plan.a) - plan.de, ici);
            // Avant son début, celui qui doit être « déjà là » se prépare sans se voir. Un coup parti ou une fumée qui retombe se voient encore après la fin.
            float fondu = F < plan.de - cameras::BORD ? 0 : 1;
            if (x.l.entree > 0.001f) fondu *= std::clamp((F - plan.de) / x.l.entree, 0.f, 1.f);
            if (x.l.sortie > 0.001f) fondu *= std::clamp((plan.a - F) / x.l.sortie, 0.f, 1.f);
            if (std::any_of(plan.points.begin(), plan.points.end(), [](const cameras::Point& p) { return p.v[artifices::Rouge] != 1 || p.v[artifices::Vert] != 1 || p.v[artifices::Bleu] != 1; })) vfx::ouvrirTeinte(x.effet, x.chaud);
            const bool avantLui = x.deja || plan.de < magie.film - 0.05f;  // commencé avant ce morceau : sa fumée est déjà là
            for (auto& t_ : x.tirs) {
                const float nait = x.coup ? plan.xde + float(t_.n) * x.repete : avantLui ? plan.xde - x.avant : plan.xde, meurt = x.coup ? 1e9f : plan.xa;
                const auto vivre = [&](vfx::Vie& v, float voile) {
                    return vfx::vivre(tab, v, nait, meurt, false, x.coup, y, tv, [&](float u, uint32_t tour) {
                        cameras::Point s;
                        vfx::Reglages g;
                        Vec p, r;
                        lumieres::placer(x.l, std::clamp(magieA(u), plan.de, plan.a), u, sujets, p, r, s);
                        g.ou = vfx::repere(p, r);
                        for (int i = 0; i < 3; i++) g.teinte[i] = std::clamp(ici.v[artifices::Rouge + i], 0.f, 60.f);
                        g.teinte[3] = std::clamp(ici.v[artifices::Opacite], 0.f, 1.f) * fondu * voile, g.taille = std::clamp(s.v[artifices::Taille], 0.02f, 50.f);
                        if (x.force) for (int i = 0; i < 4; i++) g.evo[i] = uint8_t(std::lround(std::clamp(s.v[artifices::Force], 0.f, 1.f) * 255));
                        bool neuf = false;
                        uint8_t* e = vfx::toucher(3, x.cle, uint64_t(uint32_t(t_.n)) << 32 | tour, x.effet, x.coup, g, neuf, &v.p);
                        return vfx::colorer(e, g.teinte, x.chaud), e;
                    }, duree);
                };
                if (t_.pose != x.pose && !t_.refait) {
                    // À l'arrêt, le temps ne coule pas : pour que l'on voie ce que l'on vient de changer, un autre revit tout depuis le début, puis prend sa place.
                    if (avance() || film::g_ouvert || t_.vie.phase == vfx::Vie::Absente) t_.pose = x.pose;
                    else t_.refait = true, t_.prevu = x.pose, t_.suite = {}, t_.suite.tour = t_.vie.tour + 1000;
                }
                la &= vivre(t_.vie, 1);
                if (t_.refait) {
                    la = false;
                    if (vivre(t_.suite, 0)) {
                        vfx::cesser(tab, t_.vie);
                        t_.vie = std::exchange(t_.suite, {}), t_.pose = t_.prevu, t_.refait = false;
                    }
                }
                effetsLa += t_.vie.phase == vfx::Vie::La;
            }
        }
        return la;
    }
    /// Du bout d'un rayon, ce que la page demande. Sur le script.
    void sonder() {
        std::vector<artifices::Sonde> l;
        {
            std::lock_guard<std::mutex> g(artifices::g_verrou);
            l.swap(artifices::g_sondes);
        }
        for (const auto& s : l) {
            Vec ou{};
            Entite quoi{};
            const bool oui = tirs::toucher(s.a, s.b, vh::appel<Entite>(jeu::PLAYER_PED_ID), ou, quoi);
            char t_[120];
            snprintf(t_, sizeof t_, "touche %d %d %.3f %.3f %.3f", s.n, int(oui), double(ou.x), double(ou.y), double(ou.z));
            if (annoncer) annoncer(t_);
        }
    }
    /// Ce qu'il y a sous la souris, du plus proche au plus loin. Le rayon trie d'abord sur les boîtes ; le contour, le même que celui de ce qui est choisi, tranche.
    /// Ce que le décor cache n'y est pas. Fil du script.
    std::unordered_map<uint64_t, std::array<silhouette::P3, 2>> boites;
    struct Vise { int piste; float loin; };
    std::vector<Vise> sousLaSouris(silhouette::P2 u, std::vector<silhouette::Boucle>& premier) {
        using namespace silhouette;
        const silhouette::Camera c(regard, sens, champ);
        const float kx = u.x / c.zoom, kz = -u.y / c.zoom;
        P3 v{c.r.y.x + c.r.x.x * kx + c.r.z.x * kz, c.r.y.y + c.r.x.y * kx + c.r.z.y * kz, c.r.y.z + c.r.x.z * kx + c.r.z.z * kz};
        const float n = std::sqrt(carre(v, {}));
        v = {v.x / n, v.y / n, v.z / n};
        Vec mur{};
        Entite quoi{};
        const float porteeMax = 300;
        float fond = porteeMax;
        if (tirs::toucher({regard.x + v.x * 0.1f, regard.y + v.y * 0.1f, regard.z + v.z * 0.1f}, {regard.x + v.x * porteeMax, regard.y + v.y * porteeMax, regard.z + v.z * porteeMax}, {}, mur, quoi, 1)) fond = std::sqrt(d2(regard, mur));
        struct Cas { int piste, acteur; float entre; Vec o, r; };
        std::vector<Cas> cas;
        const auto essayer = [&](int piste, int acteur, const Vec& o, const Vec& r) {
            const float loin2 = d2(regard, o);
            if (loin2 > (porteeMax + 15) * (porteeMax + 15)) return;
            const Piste& p = P->pistes[size_t(piste)];
            const auto [it, neuf] = boites.insert({p.modele, {}});
            if (neuf && !boiteDe(p.modele, it->second.data())) return void(boites.erase(it));
            const Repere q = repere(o, r);
            const P3 d{regard.x - q.p.x, regard.y - q.p.y, regard.z - q.p.z};
            const auto dans = [](const P3& a, const P3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
            const float de[3]{dans(d, q.x), dans(d, q.y), dans(d, q.z)}, vers[3]{dans(v, q.x), dans(v, q.y), dans(v, q.z)};
            const float large = 0.05f + 0.012f * std::sqrt(loin2) / c.zoom + (p.genre == prise::Ped ? 0.6f : 0);  // un personnage étend les bras hors de sa boîte
            const auto &b = it->second[0], &h = it->second[1];
            const float bas[3]{b.x - large, b.y - large, b.z - large}, haut[3]{h.x + large, h.y + large, h.z + large};
            float t0 = 0, t1 = porteeMax;
            for (int i = 0; i < 3; i++) {
                if (std::fabs(vers[i]) < 1e-6f) { if (de[i] < bas[i] || de[i] > haut[i]) return; continue; }
                float x = (bas[i] - de[i]) / vers[i], y = (haut[i] - de[i]) / vers[i];
                if (x > y) std::swap(x, y);
                t0 = std::max(t0, x), t1 = std::min(t1, y);
            }
            if (t0 > t1 || t0 + large > fond + 0.4f || t1 < 0.3f) return;
            cas.push_back({piste, acteur, p.genre == prise::Ped ? std::max(0.f, std::sqrt(loin2) - 0.4f) : t0 + large, o, r});
        };
        for (size_t k = 0; k < acteurs.size(); k++) {
            const Acteur& a = acteurs[k];
            if (a.piste < 0 || size_t(a.piste) >= P->pistes.size() || !a.montre || a.modele != P->pistes[size_t(a.piste)].modele) continue;
            Vec o, r;
            if (place::lire(a.e, o, r)) essayer(a.piste, int(k), o, r);
        }
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.genre != prise::Objet || p.racine < 0 || p.joue >= 0 || !vivante(p, tv) || !encoreDebout(p)) continue;  // un objet de la carte, pas encore touché
            Vec o, r;
            placeA(p, o, r), essayer(int(i), -1, o, r);
        }
        std::sort(cas.begin(), cas.end(), [](const Cas& a, const Cas& b) { return a.entre < b.entre; });
        if (cas.size() > 14) cas.resize(14);
        struct Bon { Vise v; bool juste; std::vector<Boucle> l; };
        std::vector<Bon> bons;
        for (const Cas& x : cas) {
            const Piste& p = P->pistes[size_t(x.piste)];
            Forme f;
            Corps corps;
            const auto& b = boites[p.modele];
            if (x.acteur >= 0 && g_fautes < 20) lireGarde(&acteurs[size_t(x.acteur)].e, p.genre == prise::Ped, b.data(), &corps, &f);
            if (f.vide()) f.boite(b[0], b[1], {});
            std::vector<Boucle> l;
            if (!contour(f, repere(x.o, x.r), c, p.genre != prise::Voiture, l)) continue;
            bool juste = dedans(l, u);
            if (!juste && bord(l, u) > 0.012f) continue;  // six pixels en 1080 : un poteau au loin se vise quand même
            float loin_ = x.entre;
            if (p.genre == prise::Ped && x.acteur >= 0)  // sur un deux-roues, on voit d'abord celui qui le monte
                if (const int m = acteurs[size_t(x.acteur)].auto_; m >= 0 && size_t(m) < acteurs.size() && sorte(acteurs[size_t(m)].modele) == DeuxRoues) loin_ -= 3;
            if (p.genre == prise::Objet && p.arme) {
                // Devant celui qui la tient, dont le contour couvre aussi les mains ; même vu de dos.
                loin_ = std::sqrt(d2(regard, x.o)) - 0.45f;
                const float plat = std::max(1e-3f, std::hypot(v.x, v.y));
                const bool masquee = std::any_of(cas.begin(), cas.end(), [&](const Cas& y) {
                    const float dx = y.o.x - regard.x, dy = y.o.y - regard.y;
                    return P->pistes[size_t(y.piste)].genre == prise::Ped && y.entre < loin_ && std::fabs(dx * v.y - dy * v.x) / plat < 0.08f;  // en plein dans son dos : on ne la voit pas
                });
                if (!masquee) loin_ -= 1, juste = true;  // son contour est si mince que la souris tombe souvent juste à côté
            }
            bons.push_back({{x.piste, loin_}, juste, std::move(l)});
        }
        std::stable_sort(bons.begin(), bons.end(), [](const Bon& a, const Bon& b) { return a.juste != b.juste ? a.juste : a.v.loin < b.v.loin; });
        std::vector<Vise> o;
        for (const Bon& b : bons) if (std::none_of(o.begin(), o.end(), [&](const Vise& w) { return w.piste == b.v.piste; })) o.push_back(b.v);
        if (!bons.empty()) premier = std::move(bons[0].l);
        return o;
    }
    /// « vise s <n> <contour> » au survol, « vise c <n> » au clic ; -1 : rien.
    void viser() {
        Visee l[2];
        {
            std::lock_guard<std::mutex> g(g_viseesVerrou);
            for (int i = 0; i < 2; i++) l[i] = g_visees[i], g_visees[i].la = false;
        }
        for (const Visee& v : l) {
            if (!v.la || !annoncer) continue;
            std::vector<silhouette::Boucle> bords;
            const std::vector<Vise> o = P->tournage ? std::vector<Vise>{} : sousLaSouris({v.x, v.y}, bords);
            size_t k = 0;
            if (v.clic && v.apres >= 0)
                for (size_t i = 0; i < o.size(); i++) if (o[i].piste == v.apres) k = (i + 1) % o.size();
            std::string m = std::string("vise ") + (v.clic ? "c " : "s ") + std::to_string(o.empty() ? -1 : o[k].piste);
            if (!v.clic && !o.empty()) m += " ", silhouette::ecrire(bords, m);
            annoncer(m);
        }
    }
    void eclairer() {
        if (enChargement) {  // il reste éclairé, sans plus rien en dire à la page
            for (const auto& l : allumees) lampe::poser(l);
            return;
        }
        if (const int n = lumieres::g_version, c = plansVus; n != eclairageVu || c != plansEclaires) {
            {
                std::lock_guard<std::mutex> g(lumieres::g_verrou);
                eclairage = lumieres::g_film;
            }
            for (auto& l : eclairage.l) cameras::preparer(l.plan, sujets);
            if (eclairageVu >= 0 && n != eclairageVu && !avance()) oeil.surprendre(1500);  // en pause, l'œil du jeu ne s'y ferait pas
            eclairageVu = n, plansEclaires = c;
        }
        allumees.clear();
        const float F = eclairage.film + float(ecartDeFilm(eclairage.prise, tv));
        const bool dire = annoncer && (lumieres::g_montrer || (!lueursDites.empty() && !eclairage.l.empty()));
        std::string m = "lueurs ";
        char t_[160];
        for (size_t i = 0; i < eclairage.l.size(); i++) {
            const auto& l = eclairage.l[i];
            const float k = lumieres::fondu(l, F);
            if (k <= 0 && !dire) continue;
            Vec p, r;
            cameras::Point s;
            lumieres::placer(l, F, tv, sujets, p, r, s);
            if (k > 0) lumieres::lampes(l.genre, l.ombre ? uint32_t(i) + 1 : 0, p, r, s.v, k, allumees);
            snprintf(t_, sizeof t_, "%s%d,%.3f,%.3f,%.3f,%.4f,%.4f,%.4f,%d", i ? ";" : "", int(i), double(p.x), double(p.y), double(p.z), double(r.x), double(r.y), double(r.z), int(k > 0));
            m += t_;
            if (const bool choisie = int(i) == lumieres::g_choisie; aTracer && lumieres::g_montrer && seDessine(l, F, k > 0, choisie)) {
                Vec but, q;
                const bool vise = l.vise >= 0 && sujets.ou(l.vise, tv, but, q);
                if (vise) but.z += sujets.haut(l.vise);
                const trace::V3 q3{p.x, p.y, p.z};
                dessin.groupe(CLE_LUMIERE + uint32_t(i), q3);
                trace::lampe(dessin, l.genre, p, r, eclaircir(s.v), s.v[lumieres::Dedans], s.v[lumieres::Dehors], s.v[lumieres::Taille], s.v[lumieres::Portee], choisie, k > 0, vise ? &but : nullptr);
                if (dessin.loin(q3) >= 0.3f) {
                    const float gros = trace::echelle(dessin, q3);
                    nommer("l" + std::to_string(i), q3, 0.28f * gros * dessin.parMetre(q3), true, choisie ? ROSE : SOMBRE, 1000 + uint32_t(i));
                    if (choisie && !avance() && F >= l.plan.de && F < l.plan.a) {
                        gizmo::tracer(dessin, CLE_FLECHE + 1, p, r, l.genre != 'a' && !vise, false, page / dessin.pixels());
                        if (l.genre != 'a' && !vise && !gizmo::g_tient && (gizmo::g_mode != gizmo::Tourner)) {  // le bout du faisceau, à tirer pour la tourner
                            const float x_ = page / dessin.pixels();
                            const trace::V3 b = trace::Repere(p, r)(0, trace::poignee(gros, s.v[lumieres::Portee]), 0);
                            dessin.groupe(CLE_FLECHE + 2, b);
                            dessin.disque(b, 9 * x_, 0, trace::couleur(0, 0.7f), 5 * x_), dessin.disque(b, 9 * x_, 0, trace::couleur(BLANC, 1), 2.5f * x_), dessin.point(b, trace::couleur(BLANC, 1), 5 * x_);
                        }
                    }
                }
            }
        }
        if (std::exchange(ebloui, eclair) != eclair) oeil.surprendre(avance() ? 3000 : 8000);  // allumé, éteint ou réglé : que l'œil du jeu s'y fasse au plus vite
        // Le flash est dosé sur la lumière de l'heure : l'œil du jeu ne rattrape qu'un peu plus d'un diaphragme et demi par seconde (mesuré).
        if (eclair > 0.002f) {  // le flash : blanc, large, collé à l'objectif de la caméra du film ; ses ombres seraient cachées derrière les choses
            const float v[lumieres::VALEURS]{1, 0.97f, 0.92f, g_flash[0] + g_flash[1] * eclair - exposition() * 0.301f, 35, 35, 70, 0.1f, 1};
            lumieres::lampes('p', 0, vueFilm.p, vueFilm.r, v, 1, allumees);
        }
        for (const auto& l : allumees) lampe::poser(l);
        if (const int c = lumieres::g_choisie; aTracer && lumieres::g_montrer && c >= 0 && size_t(c) < eclairage.l.size() && seDessine(eclairage.l[size_t(c)], F, lumieres::fondu(eclairage.l[size_t(c)], F) > 0, true))
            tracerChemin(eclairage.l[size_t(c)], CLE_CHEMIN_LUMIERE, CLE_POINT + 0x8000, noms.pointLumiere);
        if (!dire) return;
        if (!lumieres::g_montrer) return annoncer("lueurs !!"), lueursDites.clear();
        m += "!";
        const int c = lumieres::g_choisie;
        direChemin(c >= 0 && size_t(c) < eclairage.l.size() ? &eclairage.l[size_t(c)] : nullptr, m);
        const ULONGLONG ici_ = GetTickCount64();
        if (m == lueursDites && ici_ - lueursA < 1000) return;
        annoncer(m), lueursDites.swap(m), lueursA = ici_;
    }

    // ---- le surlignage du jeu
    // Le jeu sait marquer une entité et tout ce qu'elle porte ; ce qui est marqué ne se voit que si une de ses « piles » d'effets s'en
    // sert. Celle-ci fait briller ce qui est marqué ; ses autres effets, sur toute l'image, sont coupés (highlight_only.h).
    static constexpr uint32_t PILE_SURLIGNE = 0x131b9e0a;
    Entite surlignee;
    bool pileJouee = false;
    ULONGLONG marqueA = 0;
    void surligner(bool fini = false) {
        const int i = fini || g_sansRepere ? -1 : int(g_montrer);
        Entite e{};
        if (i >= 0 && size_t(i) < P->pistes.size() && vivante(P->pistes[size_t(i)], tv)) {
            const int j = P->pistes[size_t(i)].joue;
            if (j >= 0 && size_t(j) < acteurs.size() && acteurs[size_t(j)].piste == i && acteurs[size_t(j)].montre) e = acteurs[size_t(j)].e;
        }
        if (!(e == surlignee)) {
            if (surlignee && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, surlignee)) vh::appel(jeu::REMOVE_ENTITY_FROM_ENTITY_MASK, surlignee);
            if (surlignee && !e) {
                if (std::exchange(pileJouee, false)) vh::appel(jeu::ANIMPOSTFX_STOP, int(PILE_SURLIGNE)), isole::rendre();
                vh::appel(jeu::DISABLE_ENTITYMASK), masque::g_veut = false;
            }
            if (e && !surlignee) vh::appel(jeu::ENABLE_ENTITYMASK), marqueA = GetTickCount64(), masque::g_veut = masque::g_permis.load();
            masque::g_veutA = GetTickCount64();
            surlignee = e;
        }
        if (!surlignee) return;
        // Le jeu ne fait que donner sa forme : la teinte et le trait sont à nous (overlay.h). S'il ne la donne pas, son propre surlignage.
        if (!pileJouee && !masque::sert() && GetTickCount64() - marqueA > 1500 && !g_sansPile) {
            hud::Nous n;
            isole::isoler(PILE_SURLIGNE), vh::appel(jeu::ANIMPOSTFX_PLAY, PILE_SURLIGNE), pileJouee = true;
        }
        vh::appel(jeu::ADD_ENTITY_TO_ENTITY_MASK_WITH_INTENSITY, surlignee, 0, pileJouee ? 0.7f + 0.3f * float(std::sin(double(GetTickCount64() % 1600) / 1600 * 6.283185307)) : 1.f);
    }

    /// Celui que la page a choisi : son contour lui est envoyé à chaque image où il change (silhouette.h).
    struct Choisi {
        int piste = -1;
        Entite e;
        silhouette::P3 boite[2]{};
        bool mesure = false;
        silhouette::Corps corps;
        silhouette::Forme forme;
        std::vector<silhouette::Boucle> boucles;
        std::string dit;
        ULONGLONG quand = 0;
        double cout = 0, pire = 0;
        long images = 0;
    } choisi;
    /// Fil du script : la boîte de son modèle, que seule une fonction du jeu donne. Tant que le modèle n'est pas chargé, une taille ordinaire.
    void mesurerChoisi() {
        const int i = g_montrer;
        if (i < 0 || size_t(i) >= P->pistes.size()) return;
        if (choisi.piste != i) {
            static const silhouette::P3 ordinaires[3][2]{{{-0.35f, -0.3f, -1}, {0.35f, 0.3f, 0.9f}}, {{-0.95f, -2.3f, -0.5f}, {0.95f, 2.3f, 0.9f}}, {{-0.3f, -0.3f, 0}, {0.3f, 0.3f, 0.6f}}};
            choisi.mesure = false, choisi.e = {}, choisi.corps = {}, choisi.dit.clear();
            std::copy_n(ordinaires[std::min<int>(P->pistes[size_t(i)].genre, 2)], 2, choisi.boite);
        }
        silhouette::P3 b[2];
        if (!choisi.mesure && silhouette::boiteDe(P->pistes[size_t(i)].modele, b)) choisi.mesure = true, std::copy_n(b, 2, choisi.boite);
        choisi.piste = i;  // en dernier : le contour ne part pas avant
    }
    /// La fiche de ce qu'on a choisi. « fiche <n> s <modèle>,<version>,<plaque>,<pièces> » une fois, puis dix fois par seconde
    /// « fiche <n> v <0 : pas là, 1, 2 : manque>,<place>,<rotation en degrés>,<km/h>,<1 : pas une copie> », la vie d'un personnage ou l'état d'un véhicule.
    struct { int de = -1; ULONGLONG quand = 0; std::string dit; } fiche;
    void direFiche() {
        const int i = choisi.piste;
        if (i < 0 || i != g_montrer || size_t(i) >= P->pistes.size() || !annoncer) return void(fiche.de = -1);
        const ULONGLONG ici_ = GetTickCount64();
        if (fiche.de == i && ici_ - fiche.quand < 100) return;
        const Piste& p = P->pistes[size_t(i)];
        char t_[320];
        if (std::exchange(fiche.de, i) != i) {
            std::string plaque;
            for (const char* c = p.plaqueA(tv); *c; c++) plaque += isalnum(uint8_t(*c)) ? *c : '_';
            snprintf(t_, sizeof t_, "fiche %d s %016llx,%x,", i, (unsigned long long)p.modele, p.version);
            std::string m = t_ + plaque + ",";
            const aspect::Pieces& v = p.piecesA(tv);
            for (size_t k = 0; k < v.size(); k++) snprintf(t_, sizeof t_, k ? ".%08x" : "%08x", v[k]), m += t_;
            annoncer(m), fiche.dit.clear();
        }
        fiche.quand = ici_;
        std::string m = "fiche " + std::to_string(i) + " v ";
        if (!vivante(p, tv)) m += "0";
        else {
            Vec o, r, a, b, u;
            const Acteur* q = p.joue >= 0 && size_t(p.joue) < acteurs.size() && acteurs[size_t(p.joue)].piste == i ? &acteurs[size_t(p.joue)] : nullptr;
            placeA(p, o, r);
            if (q && q->estArme) place::lire(q->e, o, r);  // dans la main
            const float t0 = std::max(p.debut, tv - 0.1f), t1 = std::min({p.fin, P->duree, tv + 0.1f});
            placeEn(p, t0, a, u), placeEn(p, t1, b, u);
            const float kmh = t1 > t0 ? std::sqrt(d2(a, b)) / (t1 - t0) * 3.6f : 0.f;
            constexpr double DEG = 57.29577951308232;
            snprintf(t_, sizeof t_, "%d,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.1f,%d", (q && q->montre) || encoreDebout(p) ? 1 : 2, double(o.x), double(o.y), double(o.z), r.x * DEG, r.y * DEG, r.z * DEG, double(kmh), int(!q || !q->cree));
            m += t_;
            if (const EtatPed* e = p.genre == prise::Ped ? etatA(p.peds) : nullptr) snprintf(t_, sizeof t_, ",%d,%d,%d", e->vie, e->mort, e->sol), m += t_;
            if (const EtatVoiture* la_ = p.genre == prise::Voiture ? etatA(p.voitures) : nullptr) {
                EtatVoiture entier = *la_;
                if (p.neuve) entier.carrosserie = entier.moteur = entier.reservoir = 1, entier.pneus = entier.jantes = entier.portes = 0;
                const EtatVoiture* e = &entier;
                const auto* s = p.neuve && !p.saletes.empty() ? &p.saletes.front().second : etatA(p.saletes);
                snprintf(t_, sizeof t_, ",%.3f,%.3f,%.3f,%d,%d,%d,%d,%.2f,%.2f,%.2f,%d,%d", double(e->carrosserie), double(e->moteur), double(e->reservoir), e->pneus, e->vitres, e->portes, e->sirene, double(s ? s->v[0] : 0), double(s ? s->v[1] : 0), double(s ? s->v[2] : 0), q ? feux::lire(q->e) | (q->gyro > 0 ? int(feux::Gyrophares) : 0) : -1, q ? feux::possede(q->e) : -1);
                m += t_;
                const auto [brisees, ouvertes] = p.neuve ? std::pair{0, 0} : vitresDe(p);
                snprintf(t_, sizeof t_, ",%d,%d", brisees, ouvertes), m += t_;
            }
        }
        if (m != fiche.dit) annoncer(m), fiche.dit.swap(m);
    }
    /// Combien de ses vitres sont brisées et ouvertes à cet instant ; ouvertes -1 : une prise d'avant la 1.33, qui ne distingue pas les deux.
    std::pair<int, int> vitresDe(const Piste& p) const {
        const auto combien = [](unsigned b) { int n = 0; for (; b; b &= b - 1) n++; return n; };
        if (!p.vitrages.empty()) {  // une vitre absente du début à la fin : le modèle ne l'a pas
            const ::vitres::Etat& v = *etatA(p.vitrages);
            unsigned jamais = 0xFFF;
            for (const auto& [t_, x] : p.vitrages) jamais &= x.absentes;
            return {combien((v.touchees | v.absentes) & ~jamais & 0xFFF), combien(v.baissees & ~v.touchees & ~v.absentes & 0xFFF)};
        }
        const auto cassees = [](const EtatVoiture& v) { return unsigned(v.vitres | v.hautes << 8); };
        unsigned toujours = 0xFFF;
        for (const auto& [t_, x] : p.voitures) toujours &= cassees(x);
        return {combien(cassees(*etatA(p.voitures)) & ~toujours), -1};
    }
    /// « forme <n> <0 : pas là à cet instant, 1 : là, 2 : le jeu ne l'a pas remis, 3 : là, et le jeu le fait briller> <mètres> <x> <y> <devant> <contour> » ; x et y : son milieu, en
    /// dix-millièmes de la demi-hauteur de l'image, ou seulement de quel côté il est quand il est derrière la caméra.
    void contourner() {
        const int i = choisi.piste;
        if (i < 0 || i != g_montrer || size_t(i) >= P->pistes.size() || !annoncer) return;
        const Piste& p = P->pistes[size_t(i)];
        std::string m = "forme " + std::to_string(i);
        if (!vivante(p, tv)) m += " 0";
        else {
            Vec o, r;
            const Acteur* a = p.joue >= 0 && size_t(p.joue) < acteurs.size() && acteurs[size_t(p.joue)].piste == i ? &acteurs[size_t(p.joue)] : nullptr;
            choisi.forme.vider();
            if (a && place::lire(a->e, o, r)) {
                if (!(choisi.e == a->e)) choisi.e = a->e, choisi.corps = {};
                if (silhouette::g_fautes < 20) silhouette::lireGarde(&a->e, p.genre == prise::Ped, choisi.mesure ? choisi.boite : nullptr, &choisi.corps, &choisi.forme);
            } else a = nullptr, placeA(p, o, r);
            if (choisi.forme.vide()) choisi.forme.boite(choisi.boite[0], choisi.boite[1], {});
            const silhouette::Repere q = silhouette::repere(o, r);
            const silhouette::Camera c(regard, sens, champ);
            silhouette::contour(choisi.forme, q, c, p.genre != prise::Voiture, choisi.boucles);
            const auto &b = choisi.boite[0], &h = choisi.boite[1];
            const silhouette::P3 mi = c.voir(q({(b.x + h.x) / 2, (b.y + h.y) / 2, (b.z + h.z) / 2}));
            const float loin_ = std::sqrt(silhouette::carre(mi, {}));
            const bool devant = mi.y > silhouette::PRES;
            silhouette::P2 e = devant ? c.ecran(mi) : silhouette::P2{mi.x, -mi.z};
            if (const float n = std::max(std::fabs(e.x), std::fabs(e.y)); n > 50 || (!devant && n > 1e-4f)) e.x *= 50 / n, e.y *= 50 / n;
            const int etat_ = a && surlignee && a->e == surlignee ? 3 : (a && a->montre) || encoreDebout(p) ? 1 : 2;
            char t_[96];
            snprintf(t_, sizeof t_, " %d %.1f %d %d %d ", etat_, double(loin_), int(e.x * 10000), int(e.y * 10000), int(devant));
            m += t_;
            silhouette::ecrire(choisi.boucles, m);
            // Le trait blanc autour de lui, dans l'image du jeu : un bord sombre dessous, pour se lire sur un fond clair.
            if (traceBon && !g_sansRepere && devant && !choisi.boucles.empty()) {
                float g0 = 1e9f, d0 = -1e9f, h0 = 1e9f, b0 = -1e9f;
                dessin.groupe(CLE_CONTOUR, o);
                for (const auto& [couleur_, epais] : {std::pair{trace::couleur(0, etat_ == 2 ? 0.25f : 0.45f), 5.f}, {trace::couleur(ROSE, etat_ == 2 ? 0.6f : 1), 2.5f}})
                    for (const auto& u : choisi.boucles)
                        for (size_t k = 0; k < u.size(); k++) {
                            const auto &f = u[k], &g = u[(k + 1) % u.size()];
                            g0 = std::min(g0, f.x), d0 = std::max(d0, f.x), h0 = std::min(h0, f.y), b0 = std::max(b0, f.y);
                            dessin.ligne(dessin.dansLeMonde(f.x, -f.y, mi.y), dessin.dansLeMonde(g.x, -g.y, mi.y), couleur_, epais);
                        }
                const float bord = float(trace::g_large) / float(std::max(1, int(trace::g_haut)));
                masque::cadrer(g0 / bord / 2 + 0.5f, h0 / 2 + 0.5f, d0 / bord / 2 + 0.5f, b0 / 2 + 0.5f);
                dessin.contour = CLE_CONTOUR, dessin.marque = etat_ == 3, dessin.centre = dessin.dansLeMonde(e.x, -e.y, mi.y);
                if (d0 > -bord && g0 < bord && h0 < 1) {  // sinon la page montre de quel côté il est
                    snprintf(t_, sizeof t_, loin_ < 10 ? "%.1f m" : "%.0f m", double(loin_));
                    for (char* x_ = t_; *x_; x_++) if (*x_ == '.') *x_ = ',';
                    nommer("s", dessin.dansLeMonde((std::max(g0, -bord) + std::min(d0, bord)) / 2, -std::max(h0, -1.f), mi.y), 0, false, ROSE, 0, t_);
                }
            }
        }
        const ULONGLONG ici_ = GetTickCount64();
        if (m == choisi.dit && ici_ - choisi.quand < 500) return;
        annoncer(m);
        if (std::lock_guard<std::mutex> tenu(g_verrouNote); g_noter) g_note = m;
        choisi.dit.swap(m), choisi.quand = ici_;
    }
    /// « scene <nom> <n>,<genre>,<1 joueur, 2 objet de la carte>,<modèle>,<arrivée>,<départ>,<véhicule>,<place>,<mètres au plus près de la caméra>,<plaque>;... »
    std::string decrire() const {
        std::string s = "scene " + P->nom + " ";
        char t_[160];
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.ecartee || p.seul || p.cles.empty()) continue;
            const float fin = std::min(p.fin, P->duree);
            int dans = p.porteur, place = -3;
            float assis = p.debut, leve = fin;  // de quand à quand il est assis dedans
            for (const auto& q : p.peds) {
                const auto it = q.second.place >= -1 ? P->parId.find(q.second.voiture) : P->parId.end();
                if (place >= -1 && (it == P->parId.end() || it->second != dans)) { leve = q.first; break; }
                if (place < -1 && it != P->parId.end()) dans = it->second, place = q.second.place, assis = q.first;
            }
            float pres = 1e12f;
            for (float x = p.debut; !P->cams.empty() && x <= fin; x += 0.5f) {
                auto c = std::upper_bound(P->cams.begin(), P->cams.end(), x, [](float u, const Camera& k) { return u < k.t; });
                Vec o, r;
                placeEn(p, x, o, r), pres = std::min(pres, d2(o, vec((c == P->cams.begin() ? c : c - 1)->p)));
            }
            std::string plaque;
            for (const char* c = p.plaque; *c && c < p.plaque + sizeof p.plaque; c++) if (isalnum(uint8_t(*c)) || (*c == ' ' && !plaque.empty())) plaque += *c;
            while (!plaque.empty() && plaque.back() == ' ') plaque.pop_back();
            if (const uint32_t arme = p.arme ? p.arme : p.lancee; arme && p.genre == prise::Objet && p.porteurArme >= 0) dans = p.porteurArme, snprintf(t_, sizeof t_, "@%08x", arme), plaque = t_;
            snprintf(t_, sizeof t_, "%zu,%d,%d,%016llx,%.2f,%.2f,%d,%d,%.0f,", i, p.genre, int(p.joueur || p.copie) | (p.racine >= 0) << 1 | p.couche << 2, (unsigned long long)p.modele, double(p.debut), double(fin), dans, place, std::sqrt(double(pres)));
            s += t_, s += plaque;
            if (place >= -1) snprintf(t_, sizeof t_, ",%.2f,%.2f", double(assis), double(leve)), s += t_;
            s += ';';
        }
        return s;
    }

    /// Les effets de la prise : fumées, feux, étincelles. Le jeu veut les revoir à chaque image, même à l'arrêt. Chacun vit au temps du film : après un
    /// saut, il revient un peu en arrière et rattrape, sur les traces de celui qui le porte, jusqu'à ce que toute sa fumée soit là.
    void fumer() {
        vfx::Tableau tab;
        if (!charge || !place::g_resoudre) return;
        if (vfx::g_horloge && tab.lire() && !P->tournage) vfx::g_gestes = P->avecGestes, vfx::fermer(tab, P->avecEffets ? vfx::Fermee : avance() || film::g_tourne ? vfx::Ouverte : vfx::SansBrefs);
        const bool sans = P->fumees.empty() && P->particules.empty();
        if (sans && magie.l.empty() && aCouper.empty() && flocons.empty() && artifices::g_version == magieVue) return;
        if (!vfx::g_horloge || !tab.lire()) return sans ? void() : fumerSimplement();
        if (P->roues.empty() && !P->fumees.empty()) rassemblerRoues();
        petits.recenser(tab);
        vfx::Rythme y;
        if (film::g_ouvert) y.pasMax = y.pasMin = 1 / 60.f, y.gros = 0.1f;  // une fumée née bien avant la première image : seule sa dernière seconde se voit de près
        bool la = true;
        const auto duree = [](float a, float b) { return b - a; };
        effetsLa = 0;
        for (size_t i = 0; i < P->particules.size(); i++) {
            vfx::Effet& e = P->particules[i];
            const Piste* const arme = e.arme >= 0 ? &P->pistes[size_t(e.arme)] : nullptr;
            const int sur = arme ? arme->porteurArme : e.porteur;
            const Piste* p = sur >= 0 ? &P->pistes[size_t(sur)] : nullptr;
            const bool absent = g_cachees >> e.couche & 1 || (p && (p->joue < 0 || !acteurs[size_t(p->joue)].e || p->ecartee || (p->neuve && neuve::casse(e.effet))));
            if (absent && e.vie.phase == vfx::Vie::Absente) continue;
            float bout[3];
            int vu = -1;
            const auto canon = [&] {  // lu une fois par image, et seulement pour une flamme qui brûle
                if (vu < 0) vu = arme->joue >= 0 && acteurs[size_t(arme->joue)].piste == e.arme && acteurs[size_t(arme->joue)].e && squelette::boutDuCanon(acteurs[size_t(arme->joue)].e, bout);
                return vu > 0;
            };
            la &= vfx::vivre(tab, e.vie, e.nait, e.meurt, e.net, !e.sansFin, y, absent ? -1e6f : tv, [&](float u, uint32_t tour) {
                vfx::Repere r;
                Vec o, w;
                bool neuf = false;
                if (arme && arme->porteur < 0) placeA(*p, u, o, w), r = surLui(*P, *arme, u, o, w);
                else if (arme) placeA(*arme, u, o, w), r = vfx::repere(o, w);  // posée dans une voiture : elle la suit
                else if (p) placeEn(*p, u, o, w), r = vfx::repere(o, w);
                if (e.flamme && !e.ou.empty() && canon()) auBout(r, e.ou.front().v.p, bout);
                return vfx::toucher(1, i, tour, e.effet, !e.sansFin, e.a(u, p || arme ? &r : nullptr), neuf, &e.vie.p);
            }, duree);
            effetsLa += e.vie.phase == vfx::Vie::La;
        }
        for (Prise::Roue& q : P->roues) {
            const Piste& p = P->pistes[size_t(q.piste)];
            Acteur* a = p.joue >= 0 ? &acteurs[size_t(p.joue)] : nullptr;
            const bool absent = !a || !a->e || p.ecartee || g_cachees >> p.couche & 1;
            if (absent && q.vie.phase == vfx::Vie::Absente) continue;
            la &= vfx::vivre(tab, q.vie, q.blocs.front().first, q.blocs.back().first + 0.03f, false, false, y, absent ? -1e6f : tv, [&](float u, uint32_t tour) -> uint8_t* {
                auto it = std::upper_bound(q.blocs.begin(), q.blocs.end(), u, [](float x, const auto& f) { return x < f.first; });
                pneus::BlocFumee b;
                memcpy(&b, P->o.data() + (it == q.blocs.begin() ? it : it - 1)->second, sizeof b);
                vfx::g_dernier = nullptr;
                if (!pneus::relancer(b, place::g_resoudre(&a->e), uint64_t(q.piste), tour) || !vfx::g_dernier) return nullptr;
                uint8_t* e = vfx::g_dernier;
                e[0x38A] = 0;
                if (e == q.vie.p.e) e[0x3C0] &= ~2;  // le jeu croit la voiture téléportée à chaque image : sa fumée n'aurait plus de vitesse, et la suivrait
                if (Vec o, r; std::fabs(u - tv) > 1e-4f && place::lire(a->e, o, r)) {  // il rattrape : là où était sa roue à ce moment-là
                    const vfx::Repere la_ = vfx::repere(o, r);
                    placeEn(p, u, o, r);
                    const vfx::Repere avant_ = vfx::repere(o, r), m = vfx::hors(vfx::dans(reinterpret_cast<const float*>(e + 0x190), &la_), &avant_);
                    memcpy(e + 0x190, m.m, 64);
                }
                return e;
            }, duree);
            effetsLa += q.vie.phase == vfx::Vie::La;
        }
        la &= jouerArtifices(tab, y);
        la &= jouerFlocons(tab);
        la &= petits.image(tab, tv, y);
        effetsPrets = la;
    }
    void rassemblerRoues() {
        std::unordered_map<uint64_t, size_t> en;
        for (const auto& [t_, ou] : P->fumees) {
            pneus::BlocFumee b;
            memcpy(&b, P->o.data() + ou, sizeof b);
            const auto q = P->parId.find(b.voiture);
            if (q == P->parId.end()) continue;
            const uint64_t k = uint64_t(b.voiture) << 16 | b.cle;
            const auto it = en.find(k);
            if (it == en.end() || t_ - P->roues[it->second].blocs.back().first > 0.09f) en[k] = P->roues.size(), P->roues.push_back({q->second, {}, {}});
            P->roues[en[k]].blocs.push_back({t_, ou});
        }
    }
    void eteindre() {
        vfx::Tableau tab;
        vfx::quiJoue(nullptr, 0), vfx::g_fermee = vfx::Ouverte, vfx::g_gestes = false, vfx::g_fige = false;
        if (!tab.lire()) return vfx::rendreTeintes();
        for (vfx::Effet& e : P->particules) vfx::cesser(tab, e.vie);
        for (Prise::Roue& q : P->roues) vfx::cesser(tab, q.vie);
        for (auto& x : magie.l) for (auto& t_ : x.tirs) aCouper.push_back(std::move(t_));
        for (auto& t_ : aCouper) for (vfx::Vie* v : {&t_.vie, &t_.suite}) vfx::cesser(tab, *v);
        aCouper.clear(), magie = {}, magieVue = -1;
        for (auto& [k, x] : flocons) vfx::cesser(tab, x.vie);
        flocons.clear();
        petits.finir(tab);
        vfx::rendreTeintes();
        for (auto& x : vfx::g_pas) x = -1;
    }
    /// Sans le moteur d'effets (le jeu a changé) : comme avant la 1.33, ceux des roues seulement, à l'horloge du jeu.
    void fumerSimplement() {
        if (P->fumees.empty()) return;
        auto it = std::upper_bound(P->fumees.begin(), P->fumees.end(), tv, [](float x, const auto& f) { return x < f.first; });
        uint16_t faites[128];
        int n = 0;
        while (it != P->fumees.begin() && n < 128) {
            --it;
            if (it->first < tv - 0.09f) break;
            pneus::BlocFumee b;
            memcpy(&b, P->o.data() + it->second, sizeof b);
            if (std::find(faites, faites + n, b.cle) != faites + n) continue;  // du plus récent au plus ancien : un seul par effet
            faites[n++] = b.cle;
            const auto q = P->parId.find(b.voiture);
            const int a = q == P->parId.end() ? -1 : P->pistes[size_t(q->second)].joue;
            if (a >= 0 && acteurs[size_t(a)].e) fumeesLa += pneus::relancer(b, place::g_resoudre(&acteurs[size_t(a)].e), uint64_t(q->second));
        }
    }
    /// Prolonge jusque sous la roue, à l'instant T, les traces qui ont encore un point à venir. Le jeu refuse un point à moins de 10 cm du précédent ; pendant
    /// la lecture on lui en donne moins, il n'a que 8192 places.
    void coller(float t) {
        const float pas = avance() ? 0.2f : 0.1f;
        uint16_t vues[64];
        int nv = 0;
        for (size_t i = tracees; i-- && nv < 64 && P->tracesT[i] > t - 0.1f;) {
            const uint16_t s = suites.suite[i];
            if (std::find(vues, vues + nv, s) != vues + nv) continue;
            vues[nv++] = s;
            const uint32_t k = suites.apres[i];
            if (!k || (!P->tracesDe.empty() && g_cachees >> P->tracesDe[i] & 1)) continue;
            const auto it = bouts.find(s);
            if (it == bouts.end() || t <= it->second.t || P->tracesT[k] <= t) continue;
            const pneus::BlocTrace b = pneus::bout(P->traces[i], P->tracesT[i], P->traces[k], P->tracesT[k], t);
            const float x = b.p[0] - it->second.p[0], y = b.p[1] - it->second.p[1], z = b.p[2] - it->second.p[2];
            if (x * x + y * y + z * z < pas * pas * 1.02f) continue;
            boutsLa += pneus::retracer(b, P->o.data() + P->dessins[b.dessin], pneus::cleTrace(s, tourTraces), pneus::g_force);
            it->second = {t, {b.p[0], b.p[1], b.p[2]}}, boutA = std::max(boutA, t);
        }
    }
    /// Les traces : la route est d'abord rendue nette, puis chaque point revient à son instant. En arrière, on recommence.
    float tvAvant_ = 0, pasTraces = 0.016f;
    struct Bout { float t, p[3]; };
    std::unordered_map<uint16_t, Bout> bouts;  // de chaque trace : le dernier point donné au jeu, et son instant
    float boutA = -1;                          // le plus tardif
    long boutsLa = 0;
    void tracer() {
        if (P->traces.empty() || !charge || pneus::g_etat != 1 || !direct::oterTraces.f) return;
        if (const uint32_t c = g_cachees; std::exchange(cacheesVues, c) != c) effaceA = -1;
        const float force = pneus::g_force;
        if (std::exchange(forceVue, force) != force) effaceA = -1;
        // Le jeu dessine à l'image d'après un point qu'on lui donne : pendant la lecture on le donne donc une image plus tôt. Jamais plus de 20 ms : la trace
        // doit finir sous la roue, même quand le jeu ralentit. Trois images d'avance la faisaient sortir de deux mètres devant la voiture à 30 images par
        // seconde, et elle y restait à la pause. À l'export, le temps est arrêté pendant qu'on calcule l'image : aucune avance.
        const float pas = !avance() ? 0 : tv - tvAvant_;
        tvAvant_ = tv;
        if (pas > 0 && pas < 0.1f) pasTraces += (pas - pasTraces) * 0.2f;
        const auto jusque = [&](float x) { return size_t(std::upper_bound(P->tracesT.begin(), P->tracesT.end(), x) - P->tracesT.begin()); };
        const float tot = !avance() || film::g_ouvert ? 0 : std::min(pasTraces * float(pneus::g_avance), 0.02f);
        const size_t ici = jusque(tv), veut = std::max(ici, jusque(tv + tot));
        const float reste = std::max(tracees > ici && tracees <= P->tracesT.size() ? P->tracesT[tracees - 1] : tv, boutA) - tv;
        if (effaceA < 0 || reste > 0.04f) {
            tracesPretes = false;
            if (boules.empty()) boules = pneus::couvrir(P->traces);
            for (const pneus::Boule& b : boules) direct::oterTraces(vec(b.p), b.rayon);
            pneus::retirer(boules), pneus::voirLoin(true);
            tracees = 0, effaceA = images, effacements++, tourTraces++, bouts.clear(), boutA = -1;  // les marques d'à côté sont parties avec : voir emporter()
            if (suites.suite.size() != P->traces.size()) suites = pneus::couper(P->traces, P->tracesT);
            choisies = pneus::choisir(suites, P->tracesT, veut, tv - 4);
        }
        if (images - effaceA < 3) return;  // le jeu efface à l'image suivante
        for (int i = 0; i < 1000 && tracees < veut; i++, tracees++) {
            if (!P->tracesDe.empty() && g_cachees >> P->tracesDe[tracees] & 1) continue;
            if (tracees < choisies.size() && !choisies[tracees]) continue;
            const pneus::BlocTrace& b = P->traces[tracees];
            tracesLa += pneus::retracer(b, P->o.data() + P->dessins[b.dessin], pneus::cleTrace(suites.suite[tracees], tourTraces), force);
            bouts[suites.suite[tracees]] = {P->tracesT[tracees], {b.p[0], b.p[1], b.p[2]}};
        }
        if (tracees >= veut) coller(tv + tot);
        pneus::tenir(suites, tracees, tourTraces);
        tracesPretes = tracees >= veut;
    }

    /// Un véhicule garé que la prise a vu suspendu au-dessus de la route : le jeu le crée parfois en l'air et l'y laisse figé, le temps que le joueur approche
    /// (un camion à 2,80 m du sol). Celui qui ne bouge jamais et n'a rien sous lui est posé, pour toute la prise.
    long reposes = 0;
    void reposer() {
        if (P->tournage || tics % 10) return;
        for (const Acteur& a : acteurs) {
            if (a.genre != prise::Voiture || !a.e || !a.cree || !a.montre || a.piste < 0 || d2(a.p, regard) > 150 * 150) continue;
            Piste& p = P->pistes[size_t(a.piste)];
            if (p.repose || p.cles.empty() || p.porteur >= 0) continue;
            const float *f = p.cles.front().p, *g = p.cles.front().r;
            const Vec o{f[0], f[1], f[2]}, r{g[0], g[1], g[2]};
            const bool fixe = std::all_of(p.cles.begin(), p.cles.end(), [&](const Cle& c) { return d2(Vec{c.p[0], c.p[1], c.p[2]}, o) < 0.0004f; });
            if (!fixe || std::fabs(r.x) > 0.35f || std::fabs(r.y) > 0.35f || !vh::appel<bool>(jeu::IS_THIS_MODEL_A_CAR, p.modele)) { p.repose = true; continue; }
            const bool surUnAutre = std::any_of(P->pistes.begin(), P->pistes.end(), [&](const Piste& q) {
                return &q != &p && q.genre == prise::Voiture && std::any_of(q.cles.begin(), q.cles.end(), [&](const Cle& c) { return c.p[2] < o.z - 0.3f && c.p[2] > o.z - 6 && std::hypot(c.p[0] - o.x, c.p[1] - o.y) < 7; });
            });
            if (surUnAutre) { p.repose = true; continue; }
            alignas(16) float u[4]{}, w[4]{};
            vh::appel(jeu::GET_MODEL_DIMENSIONS, p.modele, static_cast<void*>(u), static_cast<void*>(w));
            const float bas = o.z + std::min(u[2], 0.f);
            float haut = -1e6f;  // le plus haut de ce qui est sous lui : un trottoir, un rebord
            int vus = 0;
            for (int k = 0; k < 5; k++) {
                const float x = k ? (k & 1 ? 0.8f * u[0] : 0.8f * w[0]) : 0, y = k ? (k < 3 ? 0.7f * u[1] : 0.7f * w[1]) : 0, c = std::cos(r.z), t_ = std::sin(r.z);
                Vec ou{};
                Entite quoi{};
                const float X = o.x + x * c - y * t_, Y = o.y + x * t_ + y * c;
                if (tirs::toucher({X, Y, bas + 0.4f, 0}, {X, Y, bas - 9, 0}, a.e, ou, quoi)) haut = std::max(haut, ou.z), vus++;
            }
            if (vus < 5) continue;  // la carte n'est pas encore là
            p.repose = true;
            if (const float vide = bas - haut; vide > 0.6f) {
                for (Cle& c : p.cles) c.p[2] -= vide;
                reposes++;
                if (journal) journal(L"véhicule suspendu dans la prise, posé : piste " + std::to_wstring(p.id) + L", " + std::to_wstring(int(vide * 100)) + L" cm");
            }
        }
    }

    /// Les coups de feu : en passant dessus pendant la lecture, l'arme en main tire vraiment, vers le même point, sans rien blesser. En arrière, les
    /// impacts et le sang s'effacent ; ils s'effacent aussi à l'ouverture, car ceux de l'enregistrement sont parfois encore là.
    size_t tirsFaits = 0;
    float tvTir = -1;
    int maxRecherche = -1, maxMis = -1;
    /// Le jeu change lui-même ce maximum, et le met parfois à zéro un moment : ce zéro-là n'est ni retenu ni remis, sinon il restait pour toute la partie.
    void sansEtoiles() {
        maxRecherche = vh::appel<int>(jeu::GET_MAX_WANTED_LEVEL), maxMis = -1;
        if (maxRecherche > 0) vh::appel(jeu::SET_MAX_WANTED_LEVEL, maxMis = vh::appel<int>(jeu::GET_PLAYER_WANTED_LEVEL, vh::appel<Entite>(jeu::PLAYER_PED_ID)));
    }
    ULONGLONG dernierTir = 0;
    long tirsLa = 0, tirsSansArme = 0;
    void tirer() {
        if (P->tirs.empty() || !charge) return;
        if (maxRecherche < 0) sansEtoiles();  // tirer vaut des étoiles : le jeu n'en donne plus tant que le clip est ouvert
        if (dernierTir && GetTickCount64() - dernierTir < 3000) vh::appel(jeu::SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME);
        const size_t veut = size_t(std::upper_bound(P->tirs.begin(), P->tirs.end(), tv, [](float x, const auto& c) { return x < c.first; }) - P->tirs.begin());
        const float avant_ = std::exchange(tvTir, tv);
        if (avant_ < 0 || veut < tirsFaits) nettoyerTirs();
        else if (avance() && !bond(tv - avant_))
            for (size_t i = tirsFaits; i < veut; i++) tirer(P->tirs[i].first, P->tirs[i].second);
        tirsFaits = veut;
    }
    /// Cette balle a-t-elle manqué celui que la sonde croyait touché ? La sonde bute sur une forme bien plus large que le corps. Elle l'a manqué si elle est allée
    /// se planter plus loin que lui et que personne n'a saigné dans l'instant (une marque de genre 2 tout près).
    bool manquee(float quand, const tirs::BlocTir& b) const {
        const auto q = P->parId.find(b.touche);
        if (!b.touche || q == P->parId.end() || P->pistes[size_t(q->second)].genre != prise::Ped) return false;
        const float d[3]{b.b[0] - b.a[0], b.b[1] - b.a[1], b.b[2] - b.a[2]}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (l < 0.5f || ((b.b[0] - b.impact[0]) * d[0] + (b.b[1] - b.impact[1]) * d[1] + (b.b[2] - b.impact[2]) * d[2]) / l < 0.7f || !P->avecImpacts) return false;
        for (auto x = std::lower_bound(P->impacts.begin(), P->impacts.end(), quand - 0.02f, [](const auto& c, float t) { return c.t < t; }); x != P->impacts.end() && x->t < quand + 0.3f; ++x) {
            const uint8_t* m = P->o.data() + x->ou;
            float p[3];
            memcpy(p, m + 0x50, 12);
            if (m[0x10] == 2 && decor::carre(p, b.impact) < 5 * 5) return false;
        }
        return true;
    }
    long tirsManques = 0, tirsRetenus = 0;
    void tirer(float quand, const tirs::BlocTir& b) {
        if (b.genre != tirs::BALLE || b.arme == MAINS_NUES) return;  // une grenade, une roquette : la vraie ferait de vrais dégâts
        const auto q = P->parId.find(b.id);
        const int n = q == P->parId.end() ? -1 : P->pistes[size_t(q->second)].joue;
        if (n < 0 || !acteurs[size_t(n)].e) return;
        Acteur& a = acteurs[size_t(n)];
        const bool ailleurs_ = a.cree && a.rendu && !reprendre(a, true);
        if (ailleurs_ || !allure::complet(a.e)) {  // rendu au jeu, ou simple passant loin de tout, il a pu perdre de quoi tirer
            if (tirsRetenus++ < 20 && journal) journal((ailleurs_ ? L"tir retenu, le jeu garde son tireur : piste " : L"tir retenu, son tireur est incomplet : piste ") + std::to_wstring(P->pistes[size_t(q->second)].id));
            return;
        }
        // Une arme refaite à part n'est pas dans sa main : sans elle, les trous venaient de la prise mais ni les étincelles, ni la poussière. La balle part seule.
        const Entite w = vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, a.e) == b.arme ? vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, a.e, 0) : Entite{};
        if (!w && !place::g_resoudre) return;
        if (w && !a.munitions && (a.munitions = vh::appel<uint32_t>(jeu::GET_CURRENT_PED_WEAPON_AMMO_TYPE, a.e, w)) != 0) a.balles0 = vh::appel<int>(jeu::GET_PED_AMMO_BY_TYPE, a.e, a.munitions);
        if (w && a.munitions && a.balles0 < 50) vh::appel(jeu::SET_PED_AMMO_BY_TYPE, a.e, a.munitions, 50, RAISON);
        if (w) vh::appel<bool>(jeu::REFILL_AMMO_IN_CURRENT_PED_WEAPON, a.e);
        // Le point visé est souvent le point touché lui-même : la balle s'y arrêtait sans rien toucher, donc sans poussière ni étincelles.
        float d[3]{b.b[0] - b.a[0], b.b[1] - b.a[1], b.b[2] - b.a[2]};
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), k = l > 0.1f ? 1.5f / l : 0;
        float de[3]{b.a[0], b.a[1], b.a[2]};
        if (place::g_resoudre) {
            // Elle part d'où elle était partie. Celle qui a frôlé quelqu'un part juste devant ce qu'elle a fini par toucher : plus personne sur son chemin.
            if (l > 0.5f && manquee(quand, b)) {
                tirsManques++;
                for (int j = 0; j < 3; j++) de[j] = b.b[j] - d[j] * 0.25f / l;
            }
            tirs::permettre(place::g_resoudre(&a.e), de);
        }
        const Vec vers{b.b[0] + d[0] * k, b.b[1] + d[1] * k, b.b[2] + d[2] * k};
        if (w) vh::appel(jeu::SHOOT_TRIGGER_AT_COORDS, a.e, vers, true, 0.0f, 0, 1.0f);
        else {  // celle-ci s'arrête à son arrivée : elle va jusqu'à ce que la vraie a touché, souvent derrière le point visé ; sans dégât, personne ne saignerait
            const float suite = l > 0.1f ? std::max(0.f, ((b.impact[0] - b.b[0]) * d[0] + (b.impact[1] - b.b[1]) * d[1] + (b.impact[2] - b.b[2]) * d[2]) / l) / l : 0;
            vh::appel(jeu::SHOOT_SINGLE_BULLET_BETWEEN_COORDS, Vec{de[0], de[1], de[2]}, Vec{vers.x + d[0] * suite, vers.y + d[1] * suite, vers.z + d[2] * suite}, 1, true, b.arme, a.e, false, -1.0f, true), tirsSansArme++;
        }
        dernierTir = GetTickCount64(), tirsLa++;
        a.tireA = vh::appel<int>(jeu::GET_GAME_TIMER), a.garde = true, a.gardeDit = a.allegeDit = false;
        if (P->avecImpacts && !P->tournage) ::rayures::g_sansDecor = 30;
    }
    /// Les marques dans le sol, les murs et les objets reviennent chacune à son instant, qu'on ait vu la balle partir ou qu'on arrive d'un saut.
    size_t marquees = 0;
    long poseA = -1, impactsLa = 0, impactsPerdus = 0;
    uint32_t cacheesMarques = 0;
    /// Le jeu efface tout ce qui est collé dans une boule : en ôtant les traces de pneus du bord de la route, on ôtait aussi les éclats des pare-brise et les
    /// trous des carrosseries garées là, et les impacts du sol. Rien ne les redemandait : après chaque retour en arrière, ils avaient disparu pour de bon.
    /// Les voitures touchées reprennent donc leurs marques, et le sol les siennes.
    int emportees = 0;
    long parlent = 0;  // combien de fois des lèvres ont suivi une voix
    void emporter(const std::vector<Vec>& points, float rayon, bool traces) {
        for (Acteur& a : acteurs) {
            if (!a.cree || !a.e || a.genre != prise::Voiture || (!a.raye && !a.chocs)) continue;
            const auto pres = [&](const Vec& v, float r) { return d2(v, a.p) < (r + 4) * (r + 4); };
            if (std::any_of(points.begin(), points.end(), [&](const Vec& v) { return pres(v, rayon); }) ||
                (traces && std::any_of(boules.begin(), boules.end(), [&](const pneus::Boule& b) { return pres(vec(b.p), b.rayon); }))) a.emporte = true, emportees++;
        }
    }
    void marquer() {
        if (charge && !P->tournage && effacementsVus != effacements) {
            effacementsVus = effacements;
            emporter({}, 0, true);
            // Celles du décor : posées avant cet effacement, elles sont à reposer. Ce qui en reste s'en va d'abord, sinon il serait en double.
            if (marquees && poseA >= 0 && images - poseA > 3) oterImpacts(false), marquees = 0, poseA = images;
        }
        if (P->impacts.empty() || !charge || P->tournage || ::rayures::g_etat != 1 || ::rayures::g_crochet <= 0) return;
        const size_t veut = size_t(std::upper_bound(P->impacts.begin(), P->impacts.end(), tv, [](float x, const auto& c) { return x < c.t; }) - P->impacts.begin());
        if (poseA < 0 || veut < marquees || std::exchange(cacheesMarques, g_cachees) != g_cachees) nettoyerTirs();
        if (images - poseA < 3) return;                              // le jeu efface à l'image suivante
        if (veut > marquees + 800) marquees = veut - 800;              // il n'en tient que 2 500, les siennes comprises
        for (int i = 0; i < 48 && marquees < veut; i++, marquees++) {
            const Prise::Impact& x = P->impacts[marquees];
            if (g_cachees >> x.couche & 1) continue;
            ::rayures::Marque m;
            memcpy(m.o, P->o.data() + x.ou, sizeof m.o);
            uint32_t qui = ::rayures::DECOR;
            if (m.o[0x1C]) {
                const auto q = x.id ? P->parId.find(x.id) : P->parId.end();
                if (q != P->parId.end() && P->pistes[size_t(q->second)].neuve) continue;
                const int n = q == P->parId.end() ? -1 : P->pistes[size_t(q->second)].joue;
                if (n >= 0 && acteurs[size_t(n)].e) qui = ::rayures::numero(acteurs[size_t(n)].e), acteurs[size_t(n)].marque = true;
                else {  // un objet de la carte : celui qui est là
                    float p[3], a[3];
                    memcpy(p, m.o + 0x50, 12), memcpy(a, m.o + 0x80, 12);
                    Vec ou;
                    Entite e{};
                    if (tirs::toucher({p[0] + a[0] * 0.3f, p[1] + a[1] * 0.3f, p[2] + a[2] * 0.3f, 0}, {p[0] - a[0] * 0.3f, p[1] - a[1] * 0.3f, p[2] - a[2] * 0.3f, 0}, Entite{}, ou, e) && e) qui = ::rayures::numero(e);
                    if (qui != ::rayures::DECOR && (!::rayures::estObjet(qui) || !::rayures::attacher(qui, m.o))) qui = ::rayures::DECOR;
                }
                if (!qui || qui == ::rayures::DECOR) { impactsPerdus++; continue; }
            }
            ::rayures::poser(qui, m.o), impactsLa++;
        }
    }
    static constexpr uint32_t RAISON = 0xE4DF46D5;
    /// Ce qu'une explosion ou un feu incruste dans le sol n'est pas dans la liste des marques : le jeu le garde à part, toute la partie, et l'enregistrement
    /// comme chaque relecture y laissaient les leurs (la route était brûlée dès la première image). Seul ce réglage-là du nettoyage d'une zone, sur les 21
    /// essayés un par un, l'enlève, et il n'enlève que ça. À l'ouverture, et quand on repasse avant une brûlure.
    static constexpr int BRULURES = 0x100000;
    std::vector<std::pair<float, Vec>> brulures;
    float brulureVue = -1, laverA = 0;
    ULONGLONG laverFin = 0, laverVu = 0;
    void effacerBrulures(bool tout = false) {
        if (P->tournage) return;
        if (brulureVue < 0) {
            brulures.clear();
            const auto noter = [&](float quand, const Vec& v) {
                for (auto& b : brulures) if (d2(b.second, v) < 25) { b.first = std::min(b.first, quand); return; }
                if (brulures.size() < 120) brulures.push_back({quand, v});
            };
            for (const auto& x : P->impacts) {
                const uint8_t* m = P->o.data() + x.ou;
                float p[3];
                memcpy(p, m + 0x50, 12);
                if (m[0x10] == 6 || m[0x10] == 13 || m[0x10] == 14) noter(x.t, {p[0], p[1], p[2]});
            }
            for (const Piste& p : P->pistes) {
                Vec o, r;
                if (p.poses.empty()) continue;
                if (p.feuA > p.feuDe) placeA(p, p.feuDe, o, r), noter(p.feuDe, o);
                if (p.genre != prise::Voiture) continue;
                const auto q = std::find_if(p.voitures.begin(), p.voitures.end(), [](const auto& c) { return carcasse(c.second); });
                if (q != p.voitures.end()) placeA(p, q->first, o, r), noter(q->first, o);
            }
        }
        // Le jeu ne nettoie que si son temps coule, et ce qui brûlait encore juste avant le retour noircit une dernière fois : on repasse donc un moment.
        const ULONGLONG m = GetTickCount64();
        const auto efface = [&](float de, float a) {
            bool oui = false;
            for (const auto& [quand, v] : brulures) if (quand > de && quand <= a) vh::appel(jeu::CLEAR_AREA, v, 8.0f, BRULURES), oui = true;
            return oui;
        };
        if (tout) return void(efface(-1, 1e9f)), void(brulureVue = tv);
        if (brulureVue < 0 || brulureVue > tv) {
            const float a = brulureVue < 0 ? 1e9f : std::max(brulureVue, m < laverFin ? laverA : 0.f);
            if (efface(tv, a)) laverA = a, laverFin = m + 1000, laverVu = m, pose = std::max(pose, m + 1100);
        } else if (m < laverFin && m - laverVu >= 120) laverVu = m, efface(tv, laverA);
        brulureVue = tv;
    }
    /// Où ses balles ont laissé une marque : au plus un point par mètre.
    std::vector<Vec> pointsTirs;
    size_t pointsDe = 0;
    void chercherPoints() {
        std::vector<Vec>& ou = pointsTirs;
        if (std::exchange(pointsDe, P->tirs.size() + P->impacts.size()) == P->tirs.size() + P->impacts.size()) return;
        ou.clear();
        for (const auto& [quand, b] : P->tirs) {
            const Vec v{b.impact[0], b.impact[1], b.impact[2]};
            if (ou.size() < 200 && std::none_of(ou.begin(), ou.end(), [&](const Vec& u) { return d2(u, v) < 1; })) ou.push_back(v);
        }
        for (const auto& x : P->impacts) {
            float p[3];
            memcpy(p, P->o.data() + x.ou + 0x50, 12);
            const Vec v{p[0], p[1], p[2]};
            if (ou.size() < 600 && std::none_of(ou.begin(), ou.end(), [&](const Vec& u) { return d2(u, v) < 1; })) ou.push_back(v);
        }
    }
    void oterImpacts(bool large) {
        chercherPoints();
        for (Acteur& a : acteurs) if (a.e && a.genre == prise::Objet && std::exchange(a.marque, false)) vh::appel(jeu::REMOVE_DECALS_FROM_OBJECT, a.e);
        if (direct::oterTraces.f) for (const Vec& v : pointsTirs) direct::oterTraces(v, large ? 4.f : 1.5f);
        emporter(pointsTirs, large ? 4.f : 1.5f, false);
    }
    void nettoyerTirs() {
        chercherPoints();
        const std::vector<Vec>& ou = pointsTirs;
        // La première fois, plus large, et les feux du vrai monde s'éteignent : un cocktail Molotov jeté juste avant noircissait encore la route sous le clip.
        const bool premiere = poseA < 0 && P->avecImpacts && !P->tournage;
        if (premiere)
            for (const Vec& v : ou) if (vh::appel<int>(jeu::GET_NUMBER_OF_FIRES_IN_RANGE, v, 6.0f)) vh::appel(jeu::STOP_FIRE_IN_RANGE, v, 6.0f);
        marquees = 0, poseA = images;
        oterImpacts(premiere);
        effaceA = -1;  // les traces de pneus d'à côté sont parties avec
        for (const Acteur& a : acteurs)
            if (a.e && a.genre == prise::Ped && a.piste >= 0 && std::any_of(ou.begin(), ou.end(), [&](const Vec& v) { return d2(v, a.p) < 25; }) &&
                (!P->pistes[size_t(a.piste)].joueur || std::any_of(P->tirs.begin(), P->tirs.end(), [&](const auto& c) { const auto q = P->parId.find(c.second.touche); return q != P->parId.end() && q->second == a.piste; })))
                vh::appel(jeu::CLEAR_PED_BLOOD_DAMAGE, a.e);
    }
    /// À la fermeture : ni impacts, ni sang, ni étoiles, ni balles en moins, ni panique dans la rue.
    void finirTirs() {
        effacerBrulures(true);
        if (maxRecherche < 0) { if (impactsLa) nettoyerTirs(); return; }
        if (tirsLa) nettoyerTirs(), vh::appel(jeu::REMOVE_ALL_SHOCKING_EVENTS, true);
        else if (impactsLa) nettoyerTirs();
        for (const Acteur& a : acteurs)
            if (a.munitions && !a.cree && a.e && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e)) vh::appel(jeu::SET_PED_AMMO_BY_TYPE, a.e, a.munitions, a.balles0, RAISON);
        if (maxMis >= 0 && vh::appel<int>(jeu::GET_MAX_WANTED_LEVEL) == maxMis) vh::appel(jeu::SET_MAX_WANTED_LEVEL, maxRecherche);
        if (journal) journal(L"coups de feu : " + std::to_wstring(tirsLa) + L" tirés, dont " + std::to_wstring(tirsSansArme) + L" sans l'arme en main, " + std::to_wstring(P->tirs.size()) + L" dans la prise ; recherche au plus " + std::to_wstring(maxRecherche));
    }

    void instant() { tv = t < P->duree ? t : std::nextafter(P->duree, 0.f); }  // la dernière image reste à l'écran

    /// À chaque passage du script : les ordres, qui joue quoi, qui est assis où, qui se voit.
    /// Toutes les dix secondes, dans le journal : à quelle cadence ça tourne et ce que ViceCut y prend.
    struct Bilan { ULONGLONG quand = 0; long images = 0, tics = 0; double cout = 0, tic = 0; long long poses = 0; } b0;
    void bilan() {
        const ULONGLONG m = GetTickCount64();
        if (m - b0.quand < 10000) return;
        const Bilan b{m, long(images), long(tics), cout, coutTic, squelette::g_temps.load()};
        if (b0.quand && journal && b.images > b0.images && b.tics > b0.tics) {
            const double im = double(b.images - b0.images), s = double(m - b0.quand) / 1000;
            wchar_t l[400];
            swprintf_s(l, L"%s à %.1f s : %.1f images/s ; par image : places %.2f ms, script %.2f ms, poses %.2f ms (tous fils) ; %d là, %d manquent, %d refus ; mémoire %ld gardées, %ld demandées",
                       !charge ? L"chargement" : avance() ? L"lecture" : L"arrêt", t, im / s, (b.cout - b0.cout) / im, (b.tic - b0.tic) / im,
                       double(b.poses - b0.poses) * 1000 / double(freq.QuadPart) / im, la, manquent, refus, memoire::g_gardees.exchange(0), memoire::g_demandees.exchange(0));
            journal(l);
        }
        b0 = b;
    }
    /// Les armes : celui qui en tient une dans la prise la sort pour de bon, et l'objet que le jeu lui met en main joue le sien.
    /// Une arme n'est entière que faite par le jeu ; et tant qu'elle est rangée, il la garde cachée quoi qu'on lui demande.
    std::vector<int> armes;
    /// Le jeu arme lui-même un policier à sa naissance, et parfois plus tard : qui n'a rien en main dans la prise n'a rien en main ici.
    std::vector<char> armees;
    /// Une arme lâchée n'est plus à sa ceinture. Le jeu la rangeait dans l'étui de la copie, quoi qu'on lui dise : un policier mort en avait une par terre et une
    /// sur lui. On ne fait que la cacher, après la chute : la montrer de force avant, quand le jeu la cache parce qu'elle est en main, la faisait clignoter.
    /// Si l'on revient avant la chute, celles qu'on a cachées sont rendues, une fois.
    void vider(const Piste& p, Acteur& a) {
        bool apres = false;
        for (const auto& [modele, quand] : p.laches) apres |= tv >= quand;
        if (!apres && a.etuis.empty()) return;
        for (int etui = 1; etui < 8 && apres; etui++) {
            const Entite w = vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, a.e, etui);
            if (!w || !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, w)) continue;
            const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, w);
            for (const auto& [modele, quand] : p.laches) {
                if (modele != m || tv < quand) continue;
                // Le point d'attache d'abord : cacher l'arme seule ne tenait pas, le jeu la remontrait à l'image suivante et elle clignotait.
                if (std::none_of(a.etuis.begin(), a.etuis.end(), [&](const auto& q) { return q.arme == w && q.numero == etui; }))
                    a.etuis.push_back({etui, w, quand}), vh::appel(jeu::SET_PED_WEAPON_ATTACH_POINT_VISIBILITY, a.e, etui, false);
                vh::appel(jeu::SET_ENTITY_VISIBLE, w, false);
                break;
            }
        }
        std::erase_if(a.etuis, [&](const auto& q) {
            if (tv >= q.quand) return false;
            vh::appel(jeu::SET_PED_WEAPON_ATTACH_POINT_VISIBILITY, a.e, q.numero, true);
            if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, q.arme)) vh::appel(jeu::SET_ENTITY_VISIBLE, q.arme, true);
            return true;
        });
    }
    /// Sa casquette ou ses lunettes sont par terre : le jeu les lui enlève lui-même. Les réduire à rien laissait ses cheveux aplatis dessous, avec un crâne nu.
    /// Ce qu'il en fait tomber est retiré aussitôt, la prise a déjà le sien. En revenant avant, `rattraper` les lui remet.
    /// Les pièces à venir (un moignon), demandées au jeu d'avance et rendues ensuite.
    struct Prete { alignas(16) uint8_t k[16]; ULONGLONG vu; };
    std::vector<Prete> pretes;
    bool prete(const uint8_t* k) {
        const ULONGLONG m = GetTickCount64();
        for (Prete& x : pretes) if (!memcmp(x.k, k, 12)) return x.vu = m, allure::la(k) == 1;
        if (allure::la(k) == 1) return true;
        Prete x{};
        memcpy(x.k, k, 16), x.vu = m;
        if (pretes.size() < 24 && allure::vouloir(k)) pretes.push_back(x);
        return false;
    }
    void rendrePretes(bool toutes) {
        const ULONGLONG m = GetTickCount64();
        std::erase_if(pretes, [&](const Prete& x) { const bool fini = toutes || m - x.vu > 4000; if (fini) allure::plusVouloir(x.k); return fini; });
    }
    /// Une copie du joueur, déjà vêtue d'un bloc : sa sangle ira toujours à part.
    static void separer(Piste& p, const Entite& e) {
        if (!p.copie || (p.aPart.empty() && allure::liste(e) != 1)) return;
        for (const allure::Piece& q : allure::Habilleur::manquent(p.sangles, p.aPart)) p.aPart.push_back(q);
    }
    /// Ce qu'il perd à cet instant s'en va, ce qu'il gagne arrive ; en revenant en arrière, l'inverse. Voir muer.
    int muesFaites = 0, muesRendues = 0;
    void perdre() {
        if (!allure::pret() || !allure::g_oter) return;
        rendrePretes(false);
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (p.mues.empty() || p.acteur < 0) continue;
            Acteur& a = acteurs[size_t(p.acteur)];
            if (!a.e || !a.cree || a.piste != int(i)) continue;
            if (a.pisteMue != int(i)) a.pisteMue = int(i), a.mue = 0, a.mueFois = 0, a.mueA = 0;
            int veut = 0;
            for (const Piste::Mue& x : p.mues) veut += x.t <= tv;
            alignas(16) uint8_t k[16];
            if (size_t(veut) < p.mues.size() && p.mues[size_t(veut)].t < tv + 20) for (const allure::Piece& q : p.mues[size_t(veut)].plus) if (allure::cle(a.e, q, k)) prete(k);
            if (veut != a.mue) {
                if (veut < a.mue) {  // il les retrouve : sa tenue d'un bloc, si elle est à nous, d'un coup ; sinon pièce par pièce
                    if (const uint32_t t = allure::portee(a.e)) allure::mettreTenue(a.e, t);
                    p.rattrape = 0, p.rattrapeA = 0, a.taches = -2, muesRendues++;
                } else muesFaites++;
                a.mue = veut, a.mueFois = 0, a.mueA = 0;
            }
            if (tics < a.mueA || a.mueFois > 8) continue;
            const std::vector<allure::Piece> porte = allure::pieces(a.e);
            if (porte.empty()) continue;
            const Piste::Mue* m = veut ? &p.mues[size_t(veut) - 1] : nullptr;
            const auto dans = [](const std::vector<allure::Piece>& v, const allure::Piece& q) { return std::find(v.begin(), v.end(), q) != v.end(); };
            bool encore = false, change = false;
            if (m) for (const allure::Piece& q : m->sans) if (dans(porte, q)) allure::oter(a.e, q.objet), encore = change = true;
            for (const Piste::Mue& x : p.mues) if (&x != m) for (const allure::Piece& q : x.plus) if (dans(porte, q) && !(m && dans(m->plus, q))) allure::oter(a.e, q.objet), encore = change = true;
            if (m) for (const allure::Piece& q : m->plus) {
                if (dans(porte, q) || !allure::cle(a.e, q, k)) continue;
                encore = true;
                if (prete(k) && allure::liste(a.e) < allure::LISTE) allure::mettre(a.e, k, true), change = true;
            }
            a.mueA = tics + (encore ? 6 : 60), a.mueFois = encore ? a.mueFois + change : 0;
        }
    }
    void tomber() {
        perdre();
        for (size_t i = 0; i < P->pistes.size(); i++) {
            Piste& p = P->pistes[i];
            if (p.tombes.empty() || p.genre != prise::Ped || p.acteur < 0) continue;
            Acteur& a = acteurs[size_t(p.acteur)];
            if (!a.e || !a.cree || a.piste != int(i)) continue;
            // Sa tenue dit ce qu'il perd (perdre) : le jeu, à qui on demande de le faire tomber, en laisse un double par terre à chaque retour en arrière.
            if (!p.mues.empty() && habillable(p)) continue;
            if (a.chutes) {
                const Entite c = vh::appel<Entite>(jeu::GET_PED_LAST_DROPPED_HAT, a.e);
                if (c && !(c == a.chute) && std::none_of(acteurs.begin(), acteurs.end(), [&](const Acteur& q) { return q.e == c; })) {
                    if (supprimer(c) || !aLEtroit()) a.chute = c;
                    else vh::appel(jeu::SET_ENTITY_VISIBLE, c, false);
                }
            }
            const Piste::Tombe* du = nullptr;
            bool apres = false;
            for (const Piste::Tombe& x : p.tombes) {
                if (tv < x.t) continue;
                apres = true;
                if (std::any_of(a.pieces.begin(), a.pieces.end(), [&](const auto& q) { return q.marque == x.marque; })) du = &x;
            }
            if (!apres) {
                if (a.nuTete) a.nuTete = false, a.chutes = 0, a.taches = -2, p.rattrape = 0, p.rattrapeA = 0;
                continue;
            }
            a.nuTete = true;
            if (!du || tics < a.chuteA || a.chutes >= 12) continue;
            const bool lunettes = std::any_of(a.pieces.begin(), a.pieces.end(), [&](const auto& q) { return q.marque == du->marque && q.os < 11; }) != (a.chutes % 4 == 3);
            vh::appel(jeu::KNOCK_OFF_PED_PROP, a.e, !lunettes, !lunettes, lunettes, false);
            a.chutes++, a.chuteA = tics + 10;
        }
    }
    /// Une mission qui démarre, une scène du jeu ou un autre script peuvent prendre l'image avec leur caméra. L'image d'avant doit toujours montrer, au millimètre,
    /// la place qu'on lui a donnée (mesuré sur des dizaines de clips, même quand la caméra saute) : sinon ce n'était pas la nôtre.
    bool camMise = false;
    int perdues = 0;                // images de suite où une autre caméra se voit
    ULONGLONG perdueDe = 0, reprendreA = 0;
    int reprises = 0, reprisesDites = 0;
    Vec camVue;
    float camPire = 0;
    bool cameraNotre() {
        if (!cam || !camMise || images < 8) return true;
        camVue = direct::vuePlace.operator()<Vec>();
        if (!camVue.x && !camVue.y && !camVue.z) return true;  // le jeu ne le dit pas
        const float d = std::sqrt(d2(camVue, camDonnees[0]));
        if (d < 0.25f) return camPire = std::max(camPire, d), perdues = 0, true;
        if (!perdues++) perdueDe = GetTickCount64();
        return false;
    }
    /// On la redemande, puis on en refait une : la dernière créée passe devant. Sans insister si le jeu y tient.
    void garderCamera() {
        const ULONGLONG m = GetTickCount64();
        if (!perdues) { if (m > reprendreA + 3000) reprises = 0; return; }
        if (!cam || perdues < 3 || m - perdueDe < 100 || m < reprendreA) return;
        const bool joueur = vh::appel<bool>(jeu::IS_GAMEPLAY_CAM_RENDERING);
        if (reprises >= (joueur || film::g_ouvert ? 12 : 3)) return;
        reprendreA = m + 400;
        if (!reprises++ && reprisesDites++ < 5 && journal) {
            const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
            wchar_t l[400];
            swprintf_s(l, L"une autre caméra a pris l'image à %.2f s, à %.1f m de la nôtre (%.1f %.1f %.1f) : du joueur %d, cinématique %d, la nôtre active %d ; arrestation %d, mort %d, changement de personnage %d, écran noir %d, étoiles %d",
                       double(tv), double(std::sqrt(d2(camVue, camDonnees[0]))), double(camVue.x), double(camVue.y), double(camVue.z), int(joueur),
                       int(vh::appel<bool>(jeu::IS_CINEMATIC_CAM_RENDERING)), int(vh::appel<bool>(jeu::IS_CAM_RENDERING, optiqueMise.flou && camFloue ? camFloue : cam)),
                       int(vh::appel<bool>(jeu::IS_PED_BEING_ARRESTED, moi)), int(vh::appel<bool>(jeu::IS_PED_DEAD_OR_DYING, moi, true)), int(vh::appel<bool>(jeu::IS_PLAYER_SWITCH_IN_PROGRESS)),
                       int(vh::appel<bool>(jeu::IS_SCREEN_FADED_OUT)), vh::appel<int>(jeu::GET_PLAYER_WANTED_LEVEL, moi));
            journal(l);
        }
        if (reprises % 2 == 0) {
            const int neuve = vh::appel<int>(jeu::CREATE_CAMERA_WITH_PARAMS, DEFAULT_SCRIPTED_CAMERA, optique.p, optique.r, optique.champ, true, 2);
            if (neuve) {
                vh::appel(jeu::DESTROY_CAM, cam, false), cam = neuve;
                if (camFloue) vh::appel(jeu::DESTROY_CAM, camFloue, false), camFloue = 0;
                optiqueMise = {};
            }
        } else vh::appel(jeu::SET_CAM_ACTIVE, optiqueMise.flou && camFloue ? camFloue : cam, true);
        vh::appel(jeu::RENDER_SCRIPT_CAMS, true, false, 0, true, false, 0);
    }
    void desarmer() {
        const ULONGLONG m = GetTickCount64();
        armees.assign(P->pistes.size(), 0);
        for (int i : armes) if (const Piste& p = P->pistes[size_t(i)]; !p.forgee && vivante(p, tv) && tenue(*P, P->pistes[size_t(p.porteurArme)], tv) == i) armees[size_t(p.porteurArme)] = 1;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.genre != prise::Ped || p.acteur < 0 || armees[i]) continue;
            Acteur& a = acteurs[size_t(p.acteur)];
            if (a.e && a.cree && !p.laches.empty()) vider(p, a);
            if (!a.e || (!a.cree && !p.joueur) || ((!a.arme || a.arme == MAINS_NUES) && m - a.armeVue < 300)) continue;
            a.armeVue = m;
            const uint32_t en = vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, a.e);
            if (en && en != MAINS_NUES) {
                if (!a.cree && !a.arme) a.arme0 = en;  // ce que le joueur tenait lui sera rendu à la fermeture
                vh::appel(jeu::SET_CURRENT_PED_WEAPON, a.e, MAINS_NUES, true, 0, false, false), g_desarmes++;
                if (!a.cree) a.arme = MAINS_NUES;
            }
            if (a.cree) a.arme = 0;
            for (int j : armes) if (Piste& q = P->pistes[size_t(j)]; q.porteurArme == int(i) && q.acteur >= 0 && !q.forgee && !vivante(q, tv)) q.acteur = -1, q.attendArme = true, q.armeDe = -1;
        }
    }
    void armer() {
        const ULONGLONG m = GetTickCount64();
        for (int i : armes) {
            Piste& p = P->pistes[size_t(i)];
            const int o = P->pistes[size_t(p.porteurArme)].acteur;
            if (o < 0 || !acteurs[size_t(o)].e) continue;
            const auto refaire = [&] {
                if (journal) journal(L"arme " + std::to_wstring(p.arme) + L" refusée (piste " + std::to_wstring(i) + L") : refaite à part");
                p.forgee = true, p.attendArme = false, p.acteur = -1, p.essais = 0, p.retenter = 0, mainsA = 0;
            };
            if (p.forgee || !vivante(p, tv)) continue;
            if (p.armeDe != o) p.armeDe = o, p.acteur = -1, p.attendArme = true, p.essaisArme.zero(), p.monteeA = -1, p.montureFausse = 0;
            Acteur& a = acteurs[size_t(o)];
            const auto lier = [&](const Entite& e) {
                if (p.acteur >= 0 && acteurs[size_t(p.acteur)].e == e) return;
                p.acteur = acteurDe(e, prise::Objet, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e));
                Acteur& w = acteurs[size_t(p.acteur)];
                w.estArme = true, w.montre = w.decor = false;
                std::erase_if(caches, [&](const Entite& c) { return c == e; });
                std::erase_if(voituresCachees, [&](const Entite& c) { return c == e; });
            };
            if (tenue(*P, P->pistes[size_t(p.porteurArme)], tv) != i) {  // rangée : là où le jeu la met, dans le dos ou à la ceinture
                if (p.acteur < 0 && m < p.rangeeA) continue;
                p.rangeeA = m + 250;
                Entite e{};
                for (int etui = 1; etui < 8 && !e; etui++)
                    if (const Entite w = vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, a.e, etui); w && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, w) == p.modele) e = w;
                if (e) lier(e);
                else if (p.acteur >= 0) p.acteur = -1, p.attendArme = true;
                else if (!a.cree && !vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, a.e, p.arme, 0, false) && ++p.essaisArme.n >= 3) refaire();  // le vrai joueur ne l'a pas sur lui
                continue;
            }
            // L'objet dans la main fait foi, pas le nom que donne le jeu : en montant en voiture, l'arme est rangée et il la nomme encore.
            const uint32_t en = vh::appel<uint32_t>(jeu::GET_PED_CURRENT_HELD_WEAPON, a.e);
            const Entite e = en == p.arme ? vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, a.e, 0) : Entite{};
            if (!a.arme) a.arme0 = en ? en : MAINS_NUES;
            if (e) a.arme = en;
            else {
                p.essaisArme.lien(p.acteur >= 0);
                if (m - a.armeVue < 200 || p.essaisArme.assez()) continue;
                a.armeVue = m;
                const bool la = vh::appel<bool>(jeu::HAS_PED_GOT_WEAPON, a.e, p.arme, 0, false);
                if (!la && a.cree && p.essaisArme.n % 5 == 0 && vh::giveWeapon) vh::giveWeapon(a.e, p.arme);  // à sa naissance il n'en a reçu qu'une : un policier a aussi son pistolet électrique
                if (la) a.arme = p.arme, vh::appel(jeu::SET_CURRENT_PED_WEAPON, a.e, p.arme, true, 0, false, false);
                // Le jeu refuse parfois, sans fin, de la donner à quelqu'un (cinq policiers sur trente), et le vrai joueur n'a pas forcément celle du clip :
                // elle est alors refaite entière, à part, à la place exacte de la prise. Il gardait les mains vides, ou une ébauche en gros blocs.
                if (p.essaisArme.rate(la, a.cree, a.cree && serre(LIBRES), tics) && p.acteur < 0) refaire();
                continue;
            }
            p.essaisArme.zero();
            // Pas les pièces de la vraie : celle du joueur est comme il l'a réglée aujourd'hui, et on n'y touche pas.
            if (!p.monture.empty() && p.monteeA != o) {
                if (m < p.montureA) continue;
                p.montureA = m + 100;
                const Monture l = monture::lire(a.e, p.arme);
                const bool bonne = l == possible(p.arme, p.monture);
                if (!bonne && ++p.montureFausse < (l.empty() ? 10 : 3)) continue;
                if (!bonne && !l.empty()) { refaire(); continue; }
                p.monteeA = o;
            }
            lier(e);
        }
    }
    /// Le vrai joueur garde ses armes d'aujourd'hui : celle qu'il a dans le dos, à la main, à la ceinture n'est pas forcément dans le clip à cet instant. Le jeu
    /// cache alors lui-même la sangle qui les porte.
    std::array<int8_t, 13> etuis{};
    Entite etuisDe{};
    void rendreEtuis() {
        for (int k = 0; k < int(etuis.size()); k++)
            if (std::exchange(etuis[size_t(k)], int8_t(0)) && etuisDe && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, etuisDe)) vh::appel(jeu::SET_PED_WEAPON_ATTACH_POINT_VISIBILITY, etuisDe, k, true);
    }
    void voirEtuis() {
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (!p.joueur || p.acteur < 0 || !vivante(p, tv)) continue;
            const Acteur& a = acteurs[size_t(p.acteur)];
            if (!a.e || a.cree) continue;
            if (!(a.e == etuisDe)) rendreEtuis(), etuisDe = a.e;
            for (int k = 0; k < int(etuis.size()); k++) {
                const Entite w = vh::appel<Entite>(jeu::GET_CURRENT_PED_WEAPON_ENTITY_INDEX, a.e, k);
                if (!w) continue;
                const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, w);
                const bool sienne = std::any_of(armes.begin(), armes.end(), [&](int j) { const Piste& q = P->pistes[size_t(j)]; return q.porteurArme == int(i) && !q.forgee && vivante(q, tv) && (q.modele == m || (q.acteur >= 0 && acteurs[size_t(q.acteur)].e == w)); });
                if (!sienne || etuis[size_t(k)]) vh::appel(jeu::SET_PED_WEAPON_ATTACH_POINT_VISIBILITY, a.e, k, sienne), etuis[size_t(k)] = !sienne;
            }
            return;
        }
    }
    void tic() {
        LARGE_INTEGER x0, x;
        QueryPerformanceCounter(&x0);
        allure::g_budget = 700;
        bool demande = false;
        if (P->tournage) {
            tourner();
            if (!couche::phase) return;  // fini : le prochain passage ferme
            demande = std::fabs(t - tvTic) > 0.3f;
        } else if (!enChargement) {
            std::lock_guard<std::mutex> g(ordres.verrou);
            if (ordres.aller >= 0) t = std::clamp(float(ordres.aller), 0.f, P->duree), ordres.aller = -1, demande = std::fabs(t - tvTic) > 0.3f;
            if (ordres.jouer >= 0) {
                joue = ordres.jouer == 1, ordres.jouer = -1;
                if (joue && t >= P->duree - 0.02f) t = 0, demande = true;
            }
        }
        // Prête quand tous les modèles sont chargés et que tous ceux des premières secondes sont là, ou au bout d'un moment :
        // on ne fait pas attendre pour toujours. Puis une demi-seconde pour que les vêtements se posent.
        departs = 0;
        nouerFils(), chercherMains();
        LARGE_INTEGER et = x0;
        if (tics % 16 == 0) recycler();
        chronoTic(0, et);
        garderTireurs(), demander(), chronoTic(1, et);
        if (!P->tournage) costumer();
        chronoTic(2, et);
        if (P->tournage || P->cams.empty()) foyer::lacher();
        else foyer::suivre(regard, bientot, vh::appel<Vec>(jeu::GET_ENTITY_COORDS, vh::appel<Entite>(jeu::PLAYER_PED_ID), false));
        const ULONGLONG ici_ = GetTickCount64(), depuis = ici_ - ouvert;
        if (!charge) {
            const bool la_ = modelesLa();
            // Au bout de six secondes, ceux qui sont à plus de 70 m n'empêchent plus de commencer : ils finissent d'arriver pendant.
            if (depuis > (loin ? 4000u : 500u) && ((la_ && tics > 2 && !foyer::g_attendre && (!attendus || (depuis > 6000 && !attendusPres))) || depuis > 25000)) {
                charge = true, pose = ici_ + 700, sautA = ici_;
                if (journal) journal(L"scène prête en " + std::to_wstring(depuis / 1000) + L"," + std::to_wstring(depuis / 100 % 10) + L" s : " + std::to_wstring(charges) + L" modèles sur " + std::to_wstring(aCharger.size()) + L", " + std::to_wstring(la) + L" là, " + std::to_wstring(manquent) + L" manquent dont " + std::to_wstring(absents.proches) + L" à moins de 60 m, " + std::to_wstring(refus) + L" refus");
            }
        }
        const bool bonsGyros = gyrosCales();
        if (charge && !pret && ici_ >= pose && !habit.occupe() && caler(bonsGyros, ici_)) pret = true;
        if (const bool va = avance(); std::exchange(avancait, va) != va && va) for (Acteur& a : acteurs) if (std::exchange(a.porteArret, false)) a.essaisAssis = 0, a.deboutDe = 0;
        if (joue && pret && !attente && aCaler && !bonsGyros) attente = ici_;  // on relance avant que les gyrophares soient calés
        instant();
        const bool saute = demande || bond(tv - tvTic);
        if (!charge || saute) oeil.surprendre();
        if (charge && saute) { pose = ici_ + 450, attente = sautA = ici_, ticsSaut = tics; for (int g = 0; g < 3; g++) plein[g] = 0; for (Piste& q : P->pistes) { q.essaisArme.zero(), q.essais = std::min(q.essais, ESSAIS / 2); if (!q.essais) q.retenter = q.perdu = 0; } for (Acteur& a : acteurs) a.essaisAssis = 0, a.deboutDe = 0, a.porteArret = false; }  // un saut : les vêtements rattrapent le corps
        else if (charge && !avance() && tv != tvTic && !(std::fabs(tv - tvTic) < 0.07f && ici_ - avanceA < 300)) pose = std::max<ULONGLONG>(pose, ici_ + 350), pasA = ici_;  // image par image aussi
        // Après un saut, comme l'éditeur de Rockstar : la lecture ne repart que quand tous ceux du nouvel instant sont là.
        if (attente && ((tics > ticsSaut + 2 && !foyer::g_attendre && (!attendusVus || (ici_ - attente > 2500 && !attendusPres))) || ici_ - attente > 8000) && (!joue || caler(bonsGyros, ici_))) {
            if (ici_ - attente > 600) pose = ici_ + 450;
            attente = 0;
        }
        tvTic = tv;
        // Le jeu crée les personnages les uns après les autres, à son horloge : en pause (mille fois plus lent), 3 par seconde au
        // lieu de 25. Elle tourne donc aussi pendant qu'il en arrive après un saut ; la prise, elle, attend. Mais pas plus : jusqu'à la
        // 1.14.1 elle tournait tant qu'il en manquait un, donc toujours dans une rue pleine, et l'arrêt n'en était pas un (vent, passants).
        // Une simple pause, elle, arrête tout presque aussitôt : chaque nouveau venu, même au loin, gardait le temps en marche, et les arbres bougeaient encore quatre
        // secondes. Plus rien ne la retarde : la flamme d'un tir et ses étincelles restent en l'air. Avancer image par image laisse aux vêtements le temps de suivre.
        if (avance()) avanceA = ici_;
        const bool simplePause = charge && !attente && avanceA > sautA;
        enMarche = avance() || !charge || (simplePause ? pasA > avanceA && ici_ < pose : ici_ < pose || attente || habit.occupe() || apparait(ici_) || (attendusVus && ici_ - arrive < 700 && ici_ - sautA < 10000));
        if (enMarche) aCaler = !avance(), calDe = attente || !pret ? calDe : 0;
        else if (aCaler && charge && !caler(bonsGyros, ici_)) enMarche = true;
        tempsVa = avance() && !P->tournage ? float(vitesse) : 1.0f;
        enMarche = enMarche || P->tournage;
        pourquoiMarche = enMarche ? avance() << 0 | !charge << 1 | (ici_ < pose) << 2 | (attente != 0) << 3 | habit.occupe() << 4 | apparait(ici_) << 5 | (attendusVus > 0) << 6 | simplePause << 7 : 0;
        tempsArrete = !enMarche, vfx::g_fige = !enMarche && !enCuisson;
        if (enMarche && couleVu) coule += double(std::min<ULONGLONG>(ici_ - couleVu, 100));
        couleVu = ici_;
        chronoTic(3, et);
        garderNeuves(), perdus(), chronoTic(4, et), renouveler(), chronoTic(5, et);
        echanger(), chronoTic(6, et);
        if (!armes.empty()) armer();
        chronoTic(7, et);
        desarmer(), P->tournage ? rendreEtuis() : voirEtuis(), tomber(), garderCamera(), chronoTic(8, et);
        for (Acteur& a : acteurs) a.piste = -1;
        for (Piste& p : P->pistes) p.joue = -1;
        chronoTic(9, et);
        LARGE_INTEGER ev;
        for (int g : {1, 0, 2}) {  // les véhicules d'abord : on s'assoit dedans ensuite
            for (size_t i = 0; i < P->pistes.size(); i++) {
                Piste& p = P->pistes[i];
                if (p.genre != g || (p.acteur < 0 && p.doublure < 0 && !relevee(p)) || !vivante(p, tv)) continue;
                int qui = p.acteur >= 0 ? p.acteur : p.doublure;
                if (p.doublure >= 0)
                    if (const EtatVoiture* v = etatA(p.voitures); v && autrePlutot(p, *v)) qui = p.doublure;
                const bool epave = g == 1 && relevee(p);
                if (epave) qui = p.epave;
                Acteur& a = acteurs[size_t(qui)];
                if (a.piste >= 0 || !a.e) continue;
                a.piste = int(i), a.utile = t, p.joue = qui;
                QueryPerformanceCounter(&ev);
                prendreEnMain(a), chronoTic(28, ev);
                if (g == 0) {
                    const EtatPed* q = etatA(p.peds);
                    int v = -1;
                    const bool assis = q && q->place >= -1;
                    if (assis)
                        if (auto it = P->parId.find(q->voiture); it != P->parId.end()) v = P->pistes[size_t(it->second)].joue;
                    if (g_essai & 256) v = -1;
                    if (assis && v < 0) {  // son véhicule n'est pas là (ou pas encore) : assis dans le vide, il volerait
                        liberer(a, false), lever(a), figer(a, true), montrer(a, false);
                        continue;
                    }
                    if (v >= 0 && acteurs[size_t(v)].cuite) v = -1;  // une épave tuerait encore ses passagers : portés eux aussi
                    if (a.siegePour != int(i)) a.siegePour = int(i), a.essaisAssis = 0, a.porteArret = false, a.enSiege = false, a.siegeA = 0, a.deboutDe = 0;
                    if (v >= 0 && a.essaisAssis >= 3 && !p.invente) {  // il ne veut pas s'asseoir : porté à sa place exacte, dans sa pose
                        if (a.auto_ != -1) lever(a);
                        v = -1;
                    }
                    if (v < 0) lever(a);
                    else if (a.auto_ != v || a.place != q->place) {
                        if (a.auto_ != -1) lever(a);
                        else a.deboutDe = 0;
                        figer(a, false);
                        vh::appel(jeu::SET_PED_INTO_VEHICLE, a.e, acteurs[size_t(v)].e, int(q->place));
                        a.auto_ = v, a.place = q->place, a.bouge = true, a.pose = false, a.enSiege = false, a.siegeA = 0, a.assisLe = tics;
                    }
                    // Le jeu refuse parfois, sans le dire, d'asseoir quelqu'un dans une voiture à peine arrivée : un conducteur restait debout au milieu de la route, et sa
                    // voiture partait vide. On regarde donc s'il y est ; d'ici là il ne se voit pas.
                    if (v >= 0 && tics >= a.siegeA) {
                        const bool la = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, a.e, false) == acteurs[size_t(v)].e;
                        a.siegeA = tics + (la ? 15 : 4);
                        if (!la && a.enSiege) a.auto_ = -2, a.assisLe = tics;  // il en est tombé
                        else if (!la) sieges++, vh::appel(jeu::SET_PED_INTO_VEHICLE, a.e, acteurs[size_t(v)].e, int(q->place));
                        asseoir(a, la, ici_, !enMarche || !charge);
                    }
                }
                if (g == 0) QueryPerformanceCounter(&ev), tenirPersonnage(a, p.joueur), chronoTic(39, ev);
                else if (g == 1) figer(a, a.auto_ == -1);
                if (g != 2) taireChocs(a);
                else if (!a.estArme) a.decor |= !a.cree && (a.bouge || (p.racine >= 0 && p.cles.size() > 1)), tenirObjet(a);  // un vrai que la prise déplace : tenu lui aussi
                QueryPerformanceCounter(&ev);
                if (g == 0) maculer(a, p, int(i)), bruler(a, p, int(i)), chronoTic(40, ev);
                if (g == 1) {
                    chercherJantes(a, p);
                    abimer(a, p, int(i)), chronoTic(29, ev);
                    if (epave) { Vec o, r; placeA(p, o, r); if (d2(o, a.p) > 30 * 30) poser(a, o, r); }  // le relais se voit dans la même image
                    if (epave || !p.epaveVient) cuire(a, p);
                    chronoTic(30, ev), vitrer(a, p), chronoTic(31, ev), rayer(a, p, int(i)), chronoTic(32, ev), salir(a, p), chronoTic(33, ev);
                    allumer(a, p, int(i)), chronoTic(34, ev), tournoyer(a, p, int(i)), chronoTic(35, ev), donnerTole(a, p), chronoTic(36, ev), portieres(a, p), chronoTic(37, ev);
                }
                montrer(a, g == 1 ? !sansPilote(p) && (!p.seul || reduit(a, int(i))) : g == 0 ? assisSeVoit(a, p) : !(encoreDebout(p) || (sienne(p) && !bougeA(p, tv)) || sansPorteur(p) || p.original || cassee(p, a)));
                if (g == 1) chronoTic(38, ev);
            }
            chronoTic(g == 1 ? 10 : g == 0 ? 11 : 12, et);
        }
        for (Acteur& a : acteurs)
            if (a.e && a.piste < 0 && (aNous(a) || a.estArme) && !a.horsPrise) {
                if (a.epaveDe >= 0) { preparer(a, P->pistes[size_t(a.epaveDe)], a.epaveDe); continue; }
                montrer(a, false);
                if (a.libre) liberer(a, false), choc(a, false);
                if (a.genre != prise::Objet && !a.gele && a.auto_ == -1 && a.place0 < -1) prendreEnMain(a), figer(a, true);  // hors champ, il ne part pas
            }
        grossiers(), chronoTic(13, et);
        if (tics % 8 == 0 && vfx::g_etat == 1) {  // ceux dont la prise garde les effets n'en font pas d'autres
            std::vector<uint32_t> qui;
            for (const Acteur& a : acteurs)
                if (a.e && a.piste >= 0 && P->pistes[size_t(a.piste)].avecEffets && place::g_resoudre)
                    if (const uint8_t* e = place::g_resoudre(&a.e)) qui.push_back(pneus::numero(e));
            vfx::quiJoue(qui.data(), int(qui.size()));
        }
        if (tics % 8 == 0 && ::rayures::g_etat == 1) {  // les copies ne prennent que les rayures de la prise
            std::vector<uint32_t> muets;
            for (const Acteur& a : acteurs)
                if (a.e && a.cree && a.genre == prise::Voiture)
                    if (const uint32_t q = ::rayures::numero(a.e)) muets.push_back(q);
            ::rayures::taire(std::move(muets));
        }
        chronoTic(14, et);
        vh::appel(jeu::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS_FOR_AMBIENT_PEDS_THIS_FRAME, true);
        for (const Acteur& a : acteurs) if (a.genre == prise::Ped && a.e) proteger(a.e);
        chronoTic(15, et);
        cacherLesAutres(), chronoTic(16, et);
        // Les flammes de la prise sont des effets : un feu du vrai monde, lui, continuerait de brûler l'herbe au milieu de la scène.
        if (!P->tournage && tics == 1) vh::appel(jeu::STOP_FIRE_IN_RANGE, regard, 200.0f);
        if (g_inspecter) inspecter();
        else if (!defauts.empty()) direDefauts();
        decors(), chronoTic(17, et);
        if (tics % 4 == 0) assagir();
        redire(), revoirJoueur(), recacherVoitures(), suivreChargements(), suivreBagages(), viderDebris(), tenirDebris(), chronoTic(18, et);
        monde(), vent::mettre(P->vent, tv), neiger(), chronoTic(19, et);
        const double pas = ecartDeFilm(tv, tv + 0.01f);  // au ralenti, le même rien du film est plus court dans la prise
        effets.appliquer(tv, pas > 0 ? float(cameras::BORD * 0.01 / pas) : cameras::BORD);
        chronoTic(20, et);
        if (!P->tournage) {
            lampe::pret();  // les cherche une fois, ici : trop long pour une image
            surligner();
            // La lecture commence : l'œil reprend son pas, sans finir les quinze secondes que l'ouverture lui laisse pour le ciel. Une porte ouverte
            // sur le plein soleil éblouit alors comme en vrai (l'image tombait de 74 à 13 d'un coup).
            if (const bool va = avance(); std::exchange(allait, va) != va && va) oeil.jusque = std::min<ULONGLONG>(oeil.jusque, GetTickCount64() + 600);
            if (film::g_vif) oeil.surprendre(1); else if (film::g_tourne) oeil.jusque = 0;
            oeil.suivre(film::g_tourne || !avance());
            oeil.tenir(eclair > 0.002f, exposition());
            objectif();
        }
        chronoTic(21, et);
        effacerBrulures(), chronoTic(22, et), tirer(), chronoTic(23, et), marquer(), chronoTic(24, et), sonder(), chronoTic(25, et), viser(), chronoTic(26, et), reposer(), chronoTic(27, et), etapesTicDe++;
        rattraper(), tenirAspects(), guetter(GetTickCount64());
        if (film::g_ouvert) film::g_fichiers = vh::appel<int>(jeu::GET_NUMBER_OF_STREAMING_REQUESTS), film::g_passages++;
        QueryPerformanceCounter(&x);
        coutTic += double(x.QuadPart - x0.QuadPart) * 1000 / double(freq.QuadPart), enCuisson = std::exchange(cuissons, 0), tics++;
        mesurerChoisi(), direFiche();
        if (g_scene.exchange(false) && annoncer) annoncer(decrire());
        bilan();
        if (GetTickCount64() - dit >= 100 && !P->tournage) {
            dit = GetTickCount64();
            char m[200];
            const int total = int(aCharger.size()) + la + manquent, faits = int(charges) + la;
            snprintf(m, sizeof m, "lecture 1 %s %.3f %d %d %d %d %d %d %d", P->nom.c_str(), t, int(joue), int(pret && !(joue && attente)), la, manquent, total ? std::min(99, faits * 100 / total) : 99, absents.proches, P->numero);
            if (annoncer) annoncer(m);
        }
    }

    /// Le temps entre deux passages d'ici varie bien plus que le temps entre deux images à l'écran (le processeur a parfois un peu
    /// d'avance, parfois du retard) : avancer du temps mesuré faisait trembler les voitures. On avance d'un pas régulier, et ce qui
    /// reste dû se rattrape en quelques images ; après un vrai accroc, tout de suite.
    float moyen = 0, du = 0;
    float regulier(float dt) {
        if (!avance()) return moyen = du = 0, dt;
        moyen = moyen > 0 ? moyen + (dt - moyen) * 0.08f : dt;
        du += dt;
        const float pas = du > 2.2f * moyen || du < 0 ? std::max(du, 0.f) : std::clamp(moyen + (du - moyen) * 0.15f, 0.f, std::max(du, moyen));
        du -= pas;
        return pas;
    }
    /// Pour le journal : combien d'images après l'avoir donnée la caméra se voit, et de combien les pas varient.
    Vec camDonnees[4]{};
    double camEcarts[4]{};
    long camVues = 0;
    void surveillerCamera() {
        if (!cam || !avance()) return;
        const Vec v = direct::vuePlace.operator()<Vec>();
        if (images > 8 && d2(camDonnees[0], camDonnees[1]) > 0.02f * 0.02f) {
            camVues++;
            for (int i = 0; i < 4; i++) camEcarts[i] += std::sqrt(d2(v, camDonnees[i]));
        }
        for (int i = 3; i > 0; i--) camDonnees[i] = camDonnees[i - 1];
    }

    /// Ce que coûte chaque étape d'une image, pour le labo (« etapes ») : caméra, lumières, places, tôle, gestes, effets, traces, tracés.
    double etapes[8]{};
    long etapesDe = 0;
    void chrono(int k, LARGE_INTEGER& de) {
        LARGE_INTEGER x;
        QueryPerformanceCounter(&x);
        etapes[k] += double(x.QuadPart - de.QuadPart) * 1000 / double(freq.QuadPart), de = x;
    }

    /// Et chaque étape d'un passage du script (« etapes » aussi).
    static constexpr const char* NOMS_TIC[]{"ordres", "demander", "costumer", "prete", "perdus", "renouveler", "echanger", "armer", "desarmer", "roles vides", "vehicules", "personnages", "objets", "hors champ", "effets et rayures",
                                            "proteger", "cacher", "decors", "redire", "monde", "filtres", "camera", "brulures", "tirer", "marquer", "sonder", "viser", "reposer",
                                            "v main", "v abimer", "v cuire", "v vitrer", "v rayer", "v salir", "v allumer", "v tournoyer", "v tole", "v portieres", "v montrer", "p tenir", "p taches", "d arrivees", "d recensement", "d comptes", "d alleger", "d choix"};
    double etapesTic[std::size(NOMS_TIC)]{};
    long etapesTicDe = 0;
    void chronoTic(int k, LARGE_INTEGER& de) {
        LARGE_INTEGER x;
        QueryPerformanceCounter(&x);
        etapesTic[k] += double(x.QuadPart - de.QuadPart) * 1000 / double(freq.QuadPart), de = x;
    }

    /// À chaque image du jeu : avancer, et remettre la caméra, les places et les poses.
    // ---- le fil des laisses (leash.h)
    std::vector<laisse::Fil> fils;
    bool duFil(const Entite& x) const {
        return std::any_of(fils.begin(), fils.end(), [&](const laisse::Fil& f) { return std::any_of(std::begin(f.e), std::end(f.e), [&](const Entite& e) { return e && e == x; }); });
    }
    bool filsCherches = false;
    /// À chaque poignée, le chien le plus proche d'elle tout au long de la prise.
    void chercherFils() {
        filsCherches = true;
        std::vector<int> chiens;
        for (size_t i = 0; i < P->pistes.size(); i++) if (const Piste& p = P->pistes[i]; p.genre == prise::Ped && laisse::chien(p.modele) && !p.cles.empty()) chiens.push_back(int(i));
        if (chiens.empty()) return;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& p = P->pistes[i];
            if (p.genre != prise::Objet || !laisse::poignee(p.modele) || p.cles.empty()) continue;
            float mieux = laisse::TROP_LOIN * laisse::TROP_LOIN;
            int qui = -1;
            for (int c : chiens) {
                const Piste& q = P->pistes[size_t(c)];
                const float de = std::max({p.debut, q.debut, p.cles.front().t}), a = std::min({p.fin, q.fin, p.cles.back().t, P->duree});
                if (q.couche != p.couche || a < de) continue;
                float somme = 0;
                for (int k = 0; k < 9; k++) {
                    Vec x, y, r;
                    placeA(p, de + (a - de) * float(k) / 8, x, r), placeA(q, de + (a - de) * float(k) / 8, y, r);
                    somme += d2(x, y) / 9;
                }
                if (somme < mieux) mieux = somme, qui = c;
            }
            if (qui >= 0) fils.push_back({int(i), qui});
        }
        if (journal && !fils.empty()) journal(L"laisses dont il faut tendre le fil : " + std::to_wstring(fils.size()));
    }
    const Acteur* tenant(int piste) const {
        const int k = P->pistes[size_t(piste)].joue;
        return k >= 0 && vivante(P->pistes[size_t(piste)], tv) && acteurs[size_t(k)].e && acteurs[size_t(k)].montre ? &acteurs[size_t(k)] : nullptr;
    }
    void cacherFil(laisse::Fil& f, Vec ou) {
        ou.z -= laisse::DESSOUS;
        if (f.montre) for (const Entite& e : f.e) laisse::reduire(e), direct::poserPlace(e, ou, false, false, false, 0.0f);
        f.montre = false;
    }
    /// Fil du script : ses bouts naissent, sous terre, quand la poignée et le chien sont là.
    void nouerFils() {
        if (!filsCherches && charge) chercherFils();
        for (laisse::Fil& f : fils) {
            if (f.la || !laisse::g_oui || tics < f.essaye || serre(LIBRES + laisse::BOUTS) || place::g_etat != 1) continue;
            const Acteur *p = tenant(f.poignee), *c = tenant(f.chien);
            if (!p || !c || d2(c->p, regard) > 90 * 90) continue;
            f.essaye = tics + 20;
            if (!vh::appel<bool>(jeu::HAS_MODEL_LOADED, laisse::FIL)) { vh::appel(jeu::REQUEST_MODEL, laisse::FIL, false); continue; }
            bool tous = true;
            for (Entite& e : f.e) {
                if (e) continue;
                if (!vh::spawnObject || !vh::spawnObject(laisse::FIL, Vec{c->p.x, c->p.y, c->p.z - laisse::DESSOUS, 0}, &e) || !e) { e = {}, tous = false; break; }
                g_passees.insert(prise::Enregistreur::cle(e));
                vh::appel(jeu::FREEZE_ENTITY_POSITION, e, true), vh::appel(jeu::SET_ENTITY_COLLISION, e, false, false, false);
                laisse::reduire(e);
            }
            f.la = tous;
        }
    }
    // ---- ce que les gens tiennent (held_items.h)
    /// Le parent de chaque os du corps, par nombre d'os : les gens ont tous la même ossature, un chien a la sienne.
    std::unordered_map<int, std::vector<int16_t>> corps;
    int osDuCorps(const Piste& q) const {
        uint16_t n = 0;
        if (!q.poses.empty()) memcpy(&n, P->o.data() + q.poses[0].ou + 6, 2);
        return n;
    }
    size_t mainsA = 0;
    int mainsTrouvees = 0, mainsPosees = 0;
    static const mains::Lien* lienA(const Piste& p, float x) {
        for (const mains::Lien& l : p.liens) if (x >= l.de - 0.001f && x <= l.a + 0.001f) return &l;
        return nullptr;
    }
    float finDePiste(const Piste& p) const { return std::min(p.fin, P->duree); }
    /// Un objet par passage : l'ouverture d'un clip en laisse le temps.
    void chercherMains() {
        for (Acteur& a : acteurs) {
            if (!a.e || a.genre != prise::Ped || a.piste < 0) continue;
            const Piste& q = P->pistes[size_t(a.piste)];
            const int n = osDuCorps(q);
            if (!n || corps.count(n)) continue;
            if (std::vector<int16_t> v; mains::parents(a.e, v) && int(v.size()) == n) corps[n] = std::move(v), mainsA = 0;
        }
        for (; mainsA < P->pistes.size(); mainsA++) {
            Piste& p = P->pistes[mainsA];
            if (p.genre != prise::Objet || p.mainVue || p.ecartee || p.morceau || (p.arme && !p.forgee) || p.porteur >= 0 || p.cles.size() < 8) continue;
            const Vec z = vec(p.cles[p.cles.size() / 2].p);
            if (std::none_of(p.cles.begin(), p.cles.end(), [&](const Cle& k) { return d2(vec(k.p), z) > 0.02f * 0.02f; })) { p.mainVue = 1; continue; }
            bool tous = true;
            const bool fait = tenirEnMain(p, tous);
            if (fait || tous) p.mainVue = 1;
            mainsTrouvees += fait;
            if (fait || tous) return void(mainsA++);
        }
    }
    /// Qui le tient, et par quel os. TOUS : faux si l'un de ceux qui étaient près de lui n'a pas encore de corps connu.
    bool tenirEnMain(Piste& p, bool& tous) {
        constexpr int COUPS = 16;
        std::vector<std::pair<float, int>> pres;
        const float de = std::max(p.debut, p.cles.front().t), a = std::min(finDePiste(p), p.cles.back().t);
        if (a - de < 0.2f) return false;
        for (size_t i = 0; i < P->pistes.size(); i++) {
            const Piste& q = P->pistes[i];
            if (p.arme && p.porteurArme >= 0 && int(i) != p.porteurArme) continue;  // un voisin immobile la tiendrait mieux que celui qui court avec
            if (q.genre != prise::Ped || q.poses.size() < 8 || q.cles.empty() || q.ecartee || q.couche != p.couche) continue;
            int n = 0;
            float d = 0;
            for (int k = 0; k < COUPS; k++) {
                const float x = de + (a - de) * (float(k) + 0.5f) / COUPS;
                if (x < q.debut || x >= q.fin) continue;
                Vec o, r, u, v;
                placeEn(p, x, o, r), placeEn(q, x, u, v);
                if (d2(o, u) < 1.6f * 1.6f) n++, d += std::sqrt(d2(o, u));
            }
            if (n >= 3) pres.push_back({d / float(n) - float(n) * 0.2f, int(i)});
        }
        std::sort(pres.begin(), pres.end());
        if (pres.size() > 4) pres.resize(4);
        for (const auto& [x, i] : pres) if (!corps.count(osDuCorps(P->pistes[size_t(i)]))) tous = false;
        if (!tous && tics < 900) return false;  // son porteur est peut-être celui-là : on attend de l'avoir vu
        float mieux = 1e9f;
        for (const auto& [x, i] : pres) {
            if (!corps.count(osDuCorps(P->pistes[size_t(i)]))) continue;
            std::vector<mains::Lien> l;
            const float s = relier(p, P->pistes[size_t(i)], l);
            if (!l.empty() && s < mieux) mieux = s, p.liens = std::move(l), p.main_ = i;
        }
        // Quand aucun os ne la tient (il la dégaine, ou il était trop loin pour que la prise ait tous ses os), une arme est quand même sur lui.
        if (p.arme && p.porteurArme >= 0) {
            p.main_ = p.porteurArme;
            std::sort(p.liens.begin(), p.liens.end(), [](const auto& a, const auto& b) { return a.de < b.de; });
            std::vector<mains::Lien> tous_;
            float jusque = p.debut - 0.1f;
            for (const mains::Lien& l : p.liens) {
                if (l.de > jusque) tous_.push_back({jusque, l.de, -1, {}, 0, mains::EnRetard});
                tous_.push_back(l), jusque = std::max(jusque, l.a);
            }
            if (jusque < 1e8f) tous_.push_back({jusque, 1e9f, -1, {}, 0, mains::EnRetard});
            p.liens = std::move(tous_);
        }
        if (p.main_ < 0) return false;
        // Rangé, jeté : le jeu l'a supprimé à sa dernière place, mais la prise ne s'en aperçoit qu'au balayage suivant. Entre les deux, un téléphone restait figé en
        // l'air pendant que la main partait.
        const float der = p.cles.back().t;
        float tenu = -1;
        for (const mains::Lien& l : p.liens) tenu = std::max(tenu, l.a);
        if (!p.arme && tenu > der - 0.1f && tenu < der + 0.1f && p.fin > der + 0.02f && p.fin < der + 1.5f) p.fin = der + 0.01f;
        return true;
    }
    /// Les moments où P est dans une main de Q. Rend combien il s'en écarte.
    float relier(const Piste& p, const Piste& q_, std::vector<mains::Lien>& liens) const {
        const std::vector<int16_t>& pa = corps.at(osDuCorps(q_));
        Piste q;  // DEBALLER y note le compte des os : une à nous
        q.genre = q_.genre;
        const float t0 = std::max({p.debut, p.cles.front().t, q_.debut}), t1 = std::min({finDePiste(p), finDePiste(q_)});
        for (const RefPose& x : q_.poses) if (x.t <= t1) q.poses.push_back(x);
        size_t i0 = 0;
        while (i0 < q.poses.size() && q.poses[i0].t < t0) i0++;
        const size_t n = q.poses.size() - i0;
        if (n < 8) return 1e9f;
        const auto temoin = [&](size_t i, mains::Temoin& w) {
            const float x = q.poses[i].t;
            const auto& images_ = P->cadence(p.couche);
            const size_t k = size_t(std::lower_bound(images_.begin(), images_.end(), x - 0.0005f) - images_.begin());
            Vec o, r, u, v;
            w.t = x;
            const auto im = [&](int d) { const std::ptrdiff_t j = std::ptrdiff_t(k) + d; return j >= 0 && size_t(j) < images_.size() ? images_[size_t(j)] : x; };
            for (int e = 0; e < 9; e++) {
                placeEn(q_, im(e / 3 - 1), u, v), placeEn(p, im(e % 3 - 1), o, r);
                w.objet[e] = mains::dans(enRepere(u, v), enRepere(o, r));
            }
        };
        std::vector<Os> v;
        size_t lue = size_t(-1);
        const auto lire = [&](size_t i) {
            size_t k = i;
            while (k > 0 && !q.poses[k].entiere) k--;
            if (lue != size_t(-1) && lue >= k && lue < i) k = lue + 1;
            if (lue != i) for (; k <= i; k++) deballer(*P, q, int(k), v);
            lue = i;
            return size_t(q.premiers) == pa.size();
        };
        std::vector<std::pair<size_t, size_t>> restes{{i0, q.poses.size()}};
        float pire = 0;
        for (int tour = 0; tour < (p.arme ? 16 : 5) && !restes.empty(); tour++) {
            const auto [a, b] = restes.back();
            restes.pop_back();
            if (b - a < 8 || q.poses[b - 1].t - q.poses[a].t < 0.3f) continue;
            std::vector<mains::Temoin> w;
            const size_t m = std::min<size_t>(32, b - a);
            for (size_t k = 0; k < m; k++) {
                const size_t i = a + k * (b - a - 1) / (m - 1);
                if (!lire(i)) continue;
                w.emplace_back(), temoin(i, w.back()), mains::tous(v, pa, w.back().os, w.back().la);
            }
            mains::Lien l{};
            float r9[9]; std::fill_n(r9, 9, 9.f);
            l.os = mains::chercher(w, l.ou, l.reste, l.tard, r9, p.arme ? mains::EnRetard : -1);
            if (g_direMains.size() < 20000 && l.os >= 0 && l.reste < 0.1f) {
                char z[300];
                snprintf(z, sizeof z, "objet %u par %u, %.2f-%.2f : %d témoins, os %d, reste %.1f mm%s | %.1f %.1f %.1f / %.1f %.1f %.1f / %.1f %.1f %.1f\n", p.id, q_.id, double(q.poses[a].t), double(q.poses[b - 1].t), int(w.size()), l.os, double(l.reste * 1000), (" " + std::to_string(l.tard)).c_str(), double(r9[0] * 1000), double(r9[1] * 1000), double(r9[2] * 1000), double(r9[3] * 1000), double(r9[4] * 1000), double(r9[5] * 1000), double(r9[6] * 1000), double(r9[7] * 1000), double(r9[8] * 1000));
                g_direMains += z;
            }
            if (l.os < 0 || l.reste > mains::SERRE) {
                // Autant dans le dos que dans la main : aucun des deux ne l'emporte, et l'arme restait à sa trace, une image derrière lui.
                if (p.arme) restes.push_back({a, a + (b - a) / 2}), restes.push_back({a + (b - a) / 2, b});
                continue;
            }
            // Puis geste par geste : depuis quand, et jusqu'à quand.
            std::vector<mains::Repere> ici;
            size_t debut = size_t(-1), dernier = 0, plusTot = b, plusTard = a;
            const auto fermer = [&]() {
                if (debut == size_t(-1)) return;
                if (dernier - debut >= 4) {
                    l.de = debut == i0 ? p.debut - 0.1f : q.poses[debut].t, l.a = dernier + 1 >= q.poses.size() && finDePiste(p) - q.poses[dernier].t < 0.3f ? 1e9f : q.poses[dernier].t;
                    liens.push_back(l), plusTot = std::min(plusTot, debut), plusTard = std::max(plusTard, dernier + 1);
                }
                debut = size_t(-1);
            };
            for (size_t i = a; i < b; i++) {
                mains::Temoin x;
                mains::Repere main_;
                if (!lire(i) || !mains::remonter(v.data(), int(v.size()), pa, l.os, main_)) continue;
                temoin(i, x);
                const mains::Repere o = mains::dans(main_, x.objet[l.tard]);
                if (mains::loin(o, l.ou) < mains::TENU && mains::angle(o, l.ou) < 0.5f) { if (debut == size_t(-1)) debut = i; dernier = i; }
                else if (debut != size_t(-1) && q.poses[i].t - q.poses[dernier].t > 0.2f) fermer();
            }
            fermer();
            if (plusTard <= plusTot) continue;
            pire = std::max(pire, l.reste);
            restes.push_back({a, plusTot}), restes.push_back({plusTard, b});  // avant et après : peut-être dans l'autre main
        }
        return pire;
    }
    /// À chaque image, une fois les gestes donnés : l'objet va où la main sera dessinée.
    void poserMains() {
        mainsPosees = 0;
        for (Acteur& a : acteurs) {
            if (!a.e || a.genre != prise::Objet || a.piste < 0 || !a.pris || a.estArme) continue;
            const Piste& p = P->pistes[size_t(a.piste)];
            if (p.liens.empty() || !(g_mains & 1)) continue;
            if (!vivante(p, tv)) {  // il vient de disparaître : le script ne le cache qu'à son prochain passage, une image ou deux trop tard
                if (images - a.enMain < 3) direct::poserPlace(a.e, Vec{a.p.x, a.p.y, a.p.z - laisse::DESSOUS, 0}, false, false, false, 0.0f), a.pose = false, a.enMain = -100;
                continue;
            }
            const mains::Lien* l = lienA(p, tv);
            const Acteur* q = l ? tenant(p.main_) : nullptr;
            const auto c = q ? corps.find(osDuCorps(P->pistes[size_t(p.main_)])) : corps.end();
            if (!q || (c == corps.end() && !p.arme)) continue;
            Vec o = q->p, r = q->r;
            if (q->auto_ != -1 || !q->pose) placeA(P->pistes[size_t(p.main_)], o, r);  // assis : c'est son siège qui le tient
            mains::Repere ici{}, m;
            bool vue = false;
            if (l->os >= 0 && c != corps.end()) {
                const uint8_t* s = squelette::deGarde(q->e);
                const squelette::Voulue* w = s ? squelette::g_banques[squelette::g_devant].chercher(s) : nullptr;
                vue = w && mains::remonter(w->os.data(), std::min(w->n, int(w->os.size())), c->second, l->os, m);
                if (vue) ici = mains::suite(mains::suite(enRepere(o, r), m.q, m.p), l->ou.q, l->ou.p);
                else if (!p.arme) continue;
            }
            if (p.arme) {  // la place exacte de la prise, tant qu'elle s'accorde avec la main dessinée : un fusil bouge d'un centimètre dans la main qui court
                const mains::Repere e = vuDe(*P, p, P->pistes[size_t(p.main_)], tempsDe(P->pistes[size_t(p.main_)]), l->tard), vraie = mains::suite(enRepere(o, r), e.q, e.p);
                if (!vue && mains::loin(e, {}) > 1.2f) {  // lâchée
                    if (std::exchange(a.enMain, -100L) >= images - 3) placeA(p, o, r), poser(a, o, r, true);
                    continue;
                }
                if (!vue || mains::loin(vraie, ici) < mains::TENU) ici = vraie;
            }
            Vec u, v;
            horsRepere(ici, u, v), poser(a, u, v, true);
            a.enMain = images, mainsPosees++;
        }
    }
    /// À chaque image, une fois la poignée et le chien en place.
    void tendreFils() {
        for (laisse::Fil& f : fils) {
            if (!f.la) continue;
            const Acteur *p = tenant(f.poignee), *c = tenant(f.chien);
            Vec a, b;
            if (!laisse::g_oui || !p || !c || !laisse::bouts(p->e, c->e, a, b) || d2(a, b) > laisse::TROP_LOIN * laisse::TROP_LOIN) { cacherFil(f, regard); continue; }
            for (int i = 0; i < laisse::BOUTS; i++) {
                Vec m;
                if (laisse::etirer(f.e[i], laisse::point(a, b, float(i) / laisse::BOUTS), laisse::point(a, b, float(i + 1) / laisse::BOUTS), m)) direct::poserPlace(f.e[i], m, false, false, false, 0.0f);
            }
            f.montre = true;
        }
    }
    void denouerFils() {
        for (laisse::Fil& f : fils) for (Entite& e : f.e) if (e && !supprimer(e)) laisse::reduire(e);
        fils.clear(), filsCherches = true;
    }

    void image() {
        LARGE_INTEGER x;
        QueryPerformanceCounter(&x);
        float dt = float(double(x.QuadPart - avant.QuadPart) / double(freq.QuadPart));
        avant = x;
        if (dt > 0.1f) dt = 0.1f;
        cadence::accorder(), cadence::tenirCases();
        const float pas = regulier(dt);
        // Ce qu'un export attend avant d'avancer. Les personnages et les véhicules : guetter, qui ne s'occupe que de ce que l'image montre (jusqu'à la 1.40, tout
        // passant qu'on habillait, même dans le dos de la caméra, retenait la vidéo jusqu'à cinq secondes). Pour le labo (« film ») : combien d'images chaque raison a retenues.
        const bool raisons[]{!pret, attente != 0, !tracesPretes, !effetsPrets || !chutePrete, enCuisson != 0, false, false, guettes && !film::g_route};
        for (int k = 0; k < 8; k++) film::g_raisons[k] += raisons[k] && film::g_ouvert;
        const bool notre = cameraNotre();
        const bool filme = !P->tournage && film::avancer(t, std::none_of(std::begin(raisons), std::end(raisons), [](bool b) { return b; }), tics, notre);
        if (filme) joue = film::g_tourne;
        else if (avance()) {
            t = P->tournage ? std::min(t + pas, std::min(P->jusqua, P->duree)) : defiler(t, pas);
            if (t >= P->duree) t = P->duree, joue = false;
        }
        instant();
        tg = filme && cadence::g_voyage ? float(film::g_geste) : tv;
        images++, squelette::g_image++;
        squelette::g_export = film::g_ouvert && !video::g_apercu;
        surveillerCamera();
        LARGE_INTEGER et = x;
        camera(dt), chrono(0, et);
        if (!P->tournage) commencerTrace(), eclairer(), montrerArtifices();  // à chaque image, sinon la lumière scintille : le script en saute une sur sept
        chrono(1, et);
        viserChamp();
        const bool exact = film::g_ouvert || P->tournage || (g_essai & 4096);
        if (tv < tvPosee - 0.05f || (avance() || film::g_ouvert ? bond(tv - tvPosee) : tv > tvPosee + 0.05f)) sauts++, sautImage = images, meches::g_sautA = GetTickCount64();
        tvPosee = tv;
        for (size_t i = 0; i < acteurs.size(); i++) {
            Acteur& a = acteurs[i];
            if (!a.e || a.piste < 0 || !a.pris) continue;
            const Piste& p = P->pistes[size_t(a.piste)];
            if (!vivante(p, tv)) continue;
            if (a.auto_ != -1) {
                if (images - sautImage > 30) a.saut = sauts, a.raz = 0;  // s'il descend bien après le saut, ses cheveux n'ont plus à être remis à zéro
                Vec o, r, c, u;
                if (place::g_etat != 1 || (images + long(i)) % 4 || !place::lire(a.e, c, u)) continue;
                if (p.invente) { a.p = c; continue; }  // sa place exacte, seul le jeu la connaît
                placeA(p, o, r);
                const float retard = 1.2f + std::min(10.f, std::sqrt(d2(o, a.attendu)));  // il suit son véhicule d'une image ou deux
                a.p = c, a.attendu = o, a.malAssis = d2(o, c) > retard * retard ? a.malAssis + 1 : 0;
                if (a.malAssis > 5) a.malAssis = 0, a.essaisAssis++, a.auto_ = -2;  // au script de le rasseoir
                continue;
            }
            const int avec = p.porteur >= 0 ? P->pistes[size_t(p.porteur)].joue : -1;  // au même rythme que son véhicule
            // Au loin, un passant une image sur trois. Pas un véhicule : à 60 km/h il avançait par bonds d'un mètre, et sa remorque à un autre rythme.
            if (a.genre != prise::Voiture && avec < 0 && !a.tetu && !a.sansGel && a.pose && a.saut == sauts && !a.raz && d2(a.p, regard) > 120 * 120 && !film::g_ouvert && (images + long(avec >= 0 ? size_t(avec) : i)) % 3) continue;  // au loin, une image sur trois
            // Loin et hors du champ, une image sur quatre : en ville, replacer tout le monde prenait jusqu'à 3,8 ms par image. L'export, lui, replace tout.
            if (!exact && !a.tetu && a.pose && a.saut == sauts && !a.raz && (images + long(avec >= 0 ? size_t(avec) : i)) % 4 && horsChamp(a.p)) continue;
            Vec o, r;
            placeA(p, o, r);
            if (!p.liens.empty() && images - a.enMain < 3 && lienA(p, tv)) continue;  // dans une main : posé d'après elle, une fois le geste donné
            if (a.estArme) { a.p = o, a.r = r; continue; }  // le jeu la tient dans la main, qui suit la prise : replacée ici, elle traînait d'une image
            poser(a, o, r);
        }
        chrono(2, et);
        toles(), chrono(3, et);  // avant les gestes : ils demandent à la tôle ce qui est parti
        gestes(), poserMains(), tendreFils(), chrono(4, et);
        LARGE_INTEGER z0, z1;
        QueryPerformanceCounter(&z0);
        fumer(), chrono(5, et), tracer(), chrono(6, et);
        QueryPerformanceCounter(&z1);
        const double msP = double(z1.QuadPart - z0.QuadPart) * 1000 / double(freq.QuadPart);
        coutPneus += msP, pirePneus = std::max(pirePneus, msP);
        if (g_montrer >= 0) {
            contourner();
            QueryPerformanceCounter(&z0);
            const double msC = double(z0.QuadPart - z1.QuadPart) * 1000 / double(freq.QuadPart);
            choisi.cout += msC, choisi.pire = std::max(choisi.pire, msC), choisi.images++;
        }
        if (!P->tournage) tracerCameras(), finirTrace();
        chrono(7, et), etapesDe++;
        QueryPerformanceCounter(&x);
        const double ms = double(x.QuadPart - avant.QuadPart) * 1000 / double(freq.QuadPart);
        cout += ms, pire = std::max(pire, ms);
    }

    /// Tout ce que la prise a créé s'en va, même si une autre suit. De la 1.8.0 à la 1.9.0 ces acteurs y resservaient : le jeu, qui
    /// les dessinait encore avec des pièces déjà retirées de la mémoire, plantait une fois sur trois au retour en ville.
    void finir() {
        session++, g_refuses.clear();
        rattrapages.clear();
        enMarche = affiner = false;
        ecoute::fermer();
        finirTirs();
        if (journal) {  // avant rattacher, qui remet ces comptes à zéro
            const void* pire = nullptr;
            std::wstring d = squelette::bilanTissus(pire);
            bool la = false;
            for (const Acteur& a : acteurs) {
                if (!pire || !a.e || squelette::deGarde(a.e) != pire) continue;
                const squelette::Tissu* x = squelette::tissuDe(pire);
                wchar_t m[160];
                swprintf(m, 160, L" ; le pire : modèle %llx, %d images, %d sans la pose du clip, %d alternances, %d reprises", static_cast<unsigned long long>(vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, a.e)), x->images[0] + x->images[1], x->ratees[0] + x->ratees[1],
                         x->alternes[0] + x->alternes[1], x->reprises[0] + x->reprises[1]);
                d += m, la = true;
                break;
            }
            if (pire && !la) d += L" ; le pire : modèle inconnu";
            journal(d);
        }
        const Entite dedans = rattacher();  // le clip tient encore la rue, la police et l'image
        tirs::g_barrage = ::vitres::g_barrage = false, ::vitres::oublier(::vitres::PERSONNE);
        if (P->tournage) {
            finirTournage();
            if (journal) journal(L"piste ajoutée : " + std::to_wstring(regarees.size()) + L" regarés par le jeu, " + std::to_wstring(caches.size()) + L" cachés, chocs recoupés " + std::to_wstring(resolides) + L" fois");
        }
        denouerFils();
        effets.tout(), oeil.laisser(), ::neige::poser(-1), chute::g_oui = false;
        surligner(true);
        trace::effacer(), affichage::g_oui = false, reserve.vider();
        if (guideMis) vh::appel(jeu::GUIDE_MISE_AU_POINT, false), guideMis = false;
        rendreLaRue();
        ignorer(false);
        if (const long n = pieces::g_perdues.exchange(0); n && journal) journal(L"véhicules dont les pièces étaient déchargées, pas dessinés cette fois et refaits : " + std::to_wstring(n));
        if (const uint32_t n = std::exchange(reserves::g_pic, 0u); n >= 100 && journal) journal(L"morceaux ajoutés en même temps : " + std::to_wstring(n) + L" au plus (le jeu n'en acceptait que 150)");
        if (const long n = comptes::g_faux.exchange(0); n && journal) journal(L"morceaux de véhicules pas prêts, qui auraient fait tomber le jeu : " + std::to_wstring(n));
        if (const long n = comptes::g_sansForme.exchange(0); n && journal) {
            wchar_t m[20];
            swprintf(m, 20, L"%llx", static_cast<unsigned long long>(comptes::g_modele.load()));
            journal(L"morceaux de véhicules sans forme, laissés pour cette fois : " + std::to_wstring(n) + L" (le dernier : " + m + L")");
        }
        if (const long n = panneaux::g_mortes.exchange(0), v = panneaux::g_vides.exchange(0); (n || v) && journal)
            journal(L"panneaux publicitaires : " + std::to_wstring(n) + L" images pas chargées évitées, " + std::to_wstring(v) + L" fois aucune de prête");
        if (const long n = tirs::g_retenus; n && journal) journal(L"coups de feu étrangers au clip retenus : " + std::to_wstring(n));
        for (Demande& d : aFaire) if (d.deja && d.neuf) supprimer(d.deja);
        aFaire.clear();
        adoptes.clear();
        g_dernierRegard = regard, g_derniereFin = GetTickCount64();
        for (uint64_t m : aCharger) vh::appel(jeu::SET_MODEL_AS_NO_LONGER_NEEDED, m);
        for (Livree& l : livrees) if (l.e && l.neuf) supprimer(l.e);
        livrees.clear();
        squelette::oublier(), tole::oublier(), ::rayures::finir();
        if (cam) vh::appel(jeu::RENDER_SCRIPT_CAMS, false, false, 0, true, false, 0), vh::appel(jeu::DESTROY_CAM, cam, false);
        if (camFloue) vh::appel(jeu::DESTROY_CAM, camFloue, false);
        int remis = 0, supprimes = 0;
        std::unordered_set<uint64_t> remontres;
        std::vector<std::pair<Entite, bool>> revoir_;
        // Les personnages avant les véhicules ; et d'abord ceux que le script tient, pour pouvoir reprendre les autres.
        // Reprendre une voiture lointaine lui rend son modèle détaillé, et le jeu ne libère cette place qu'à l'image suivante. Quatre cents
        // d'un coup débordaient la réserve : l'erreur, rattrapée, laissait un verrou du jeu fermé pour toujours, et il se figeait.
        int restes = 0, reprises = 0, details = 0, detailsMax_ = 0;
        std::vector<Entite> aRetirer, aReposer;
        bool bouchee = false;  // la réserve ne se vide pas, d'autres que nous la tiennent : on ne l'attend qu'une fois
        auto souffler = [&] {
            const bool su = allege::details(details, detailsMax_);
            if (reprises < (su ? std::max(4, detailsMax_ - 100 - details) : 40) && (bouchee || !aLEtroit())) return;
            for (int i = 0; i < 12; i++) {
                vh::appel(jeu::SET_TIME_SCALE, 0.001f), vh::scriptWait(0), attentes++;
                if ((bouchee || !aLEtroit()) && (!su || (allege::details(details, detailsMax_) && details < detailsMax_ - 140))) break;
            }
            bouchee = bouchee || aLEtroit();
            reprises = 0;
        };
        for (const Entite& e : enTrop) {
            std::erase(caches, e);
            if (!supprimer(e)) restes++, vh::appel(jeu::SET_ENTITY_VISIBLE, e, false), aRetirer.push_back(e);
        }
        enTrop.clear();
        const int horloge = vh::appel<int>(jeu::GET_GAME_TIMER);
        for (Acteur& a : acteurs)
            if (aTireIlYAPeu(a, horloge) && !a.rendu) {
                lever(a), cacherTireur(a.e, a.tireA + REACTION), a.e = {};
                if (journal && gardesDits++ < 40) journal(L"tireur récent gardé, caché, après la fermeture");
            }
        const Entite temoin = notre(Entite{});
        for (int tour_ = 0; tour_ < 4; tour_++, bouchee = false)
            for (Acteur& a : acteurs)
                if (a.cree && a.e && a.rendu == bool(tour_ & 1) && (a.genre == prise::Ped) == (tour_ < 2)) {
                    if (temoin && a.e == temoin) { a.e = {}, supprimes++; continue; }
                    if (a.rendu) souffler(), reprises++;
                    if (!supprimer(a.e)) restes++, mettreDeCote(a), aRetirer.push_back(a.e);
                    a.e = {}, supprimes++;
                }
        for (Acteur& a : acteurs)
            if (a.intrus && !a.cree && a.e && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e)) {
                if (!supprimer(a.e)) std::erase(caches, a.e), vh::appel(jeu::SET_ENTITY_VISIBLE, a.e, false), aRetirer.push_back(a.e);
                a.e = {};
            }
        for (int g : {1, 0, 2})
            for (Acteur& a : acteurs) {
                if (a.genre != g || !a.e || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e)) continue;
                if (a.bouge && !a.estArme) {  // une arme suit la main
                    if (g == 0 && (a.auto_ != -1 || a.e == dedans)) vh::appel(jeu::CLEAR_PED_TASKS_IMMEDIATELY, a.e, false, false);
                    vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, a.e, a.p0, false, false, false, 0.0f);
                    if (g == 0) remettreCap(a.e, a.r0);
                    else vh::appel(jeu::SET_ENTITY_ROTATION, a.e, a.r0, 2, true);
                    remis++;
                }
                if (g == 1 && a.feux >= 0) feux::regler(a.e, a.feux0), feux::lacher(a.e);
                if (g == 1 && a.gyro > 0) vh::appel(jeu::SET_VEHICLE_SIREN, a.e, false), vh::appel(jeu::SET_VEHICLE_HAS_MUTED_SIRENS, a.e, false), vh::appel(jeu::SET_SIREN_WITH_NO_DRIVER, a.e, false);
                for (int i = 0; i < 6; i++)
                    if (a.portes[i] >= 0 && a.portes[i] != a.portes0[i]) vh::appel(jeu::SET_VEHICLE_DOOR_CONTROL, a.e, i, 1, float(a.portes0[i]) / 200);
                if (!a.osAvant.empty())
                    if (uint8_t* o = squelette::deGarde(a.e)) squelette::remettre(o, a.osAvant.data(), int(a.osAvant.size()));
                if (a.gele) vh::appel(jeu::FREEZE_ENTITY_POSITION, a.e, a.gele0);
                liberer(a, false);
                if (g == 2 && a.sansChoc) vh::appel(jeu::SET_ENTITY_COLLISION, a.e, true, true, false);
                if (a.pris && g != 2) {
                    if (a.sansChoc) vh::appel(jeu::SET_ENTITY_COLLISION, a.e, true, true, false);
                    if (a.bouge && a.place0 < -1) vh::appel(jeu::SET_ENTITY_VELOCITY, a.e, a.v0);
                }
                if (a.bouge && a.place0 >= -1 && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.voiture0))
                    vh::appel(jeu::SET_PED_INTO_VEHICLE, a.e, a.voiture0, a.place0);
                if (a.arme && a.arme != a.arme0) vh::appel(jeu::SET_CURRENT_PED_WEAPON, a.e, a.arme0, true, 0, false, false);
                if (a.estArme) { vh::appel(jeu::SET_ENTITY_VISIBLE, a.e, true); continue; }  // rangée, le jeu la cache lui-même
                if (g != 2 && a.visible0) remontrer(a.e);
                else if (g != 2 || a.montre != a.visible0) vh::appel(jeu::SET_ENTITY_VISIBLE, a.e, a.visible0);
                if (a.visible0) remontres.insert(cle(a.e));
                if (g == 1) aReposer.push_back(a.e);
            }
        if (temoin && aRetirer.empty()) supprimer(temoin);
        else if (temoin) vh::appel(jeu::SET_ENTITY_VISIBLE, temoin, false);
        confier(aRetirer, aReposer, aRetirer.empty() ? Entite{} : temoin);
        rendreEtuis();
        for (Entite e : empruntes) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) vh::appel(vh::appel<bool>(jeu::IS_MODEL_A_VEHICLE, vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e)) ? jeu::SET_VEHICLE_AS_NO_LONGER_NEEDED : jeu::SET_PED_AS_NO_LONGER_NEEDED, &e);
        empruntes.clear();
        rendreVertes(), rendreCassees(), fermerPortes(), rendreFixes();
        for (Racine& q : P->racines) {
            if (q.arretee && laCarte(q)) arreter(q, false);
            if (q.cachee && laCarte(q)) vh::appel(jeu::SET_ENTITY_VISIBLE, q.carte, true), remontres.insert(cle(q.carte));
        }
        for (Bagage& g : P->bagages) laisserBagage(g);
        for (Entite e : geles) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) vh::appel(jeu::FREEZE_ENTITY_POSITION, e, false);
        {
            const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID), v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false), q = v ? v : moi;
            foyer::retenir(q, vh::appel<Vec>(jeu::GET_ENTITY_COORDS, q, false));
        }
        rendrePretes(true);  // fermé juste avant qu'une tête parte : le moignon demandé d'avance restait pris jusqu'à la fin du jeu
        habit.fini(), g_moi.rendre();
        pneus::retirer({}), pneus::voirLoin(false);  // ses traces partent avec lui
        eteindre();
        if (!film::g_ouvert) neuronal::rendre(), natif::rendre();
        for (const Entite& e : intouchables) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) vh::appel(jeu::SET_ENTITY_INVINCIBLE, e, false);
        if (protege) vh::appel(jeu::SET_ENTITY_INVINCIBLE, vh::appel<Entite>(jeu::PLAYER_PED_ID), false);
        for (const Entite& e : seuls) if (!defait(e)) vh::appel(jeu::SET_ENTITY_VISIBLE, e, true);
        seuls.clear();
        for (Entite e : caches) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) remontrer(e), remontres.insert(cle(e)), revoir_.push_back({e, false});
        for (const auto& [k, e] : passagers) if (vh::appel<bool>(jeu::DOES_ENTITY_EXIST, e)) remontrer(e), remontres.insert(k), revoir_.push_back({e, false});
        rendreChargements(remontres);
        g_remontres.swap(remontres);
        g_revenants.ouvrir(std::move(revoir_)), g_fantomes.ouvrir();
        vh::appel(jeu::SET_CLOCK_TIME, avantMonde.h, avantMonde.mn, avantMonde.s, false);
        vh::appel(jeu::SET_CURR_WEATHER_STATE, avantMonde.avant, avantMonde.apres, avantMonde.melange, false);
        vh::appel(jeu::CLEAR_OVERRIDE_WEATHER), vh::appel(jeu::CLEAR_WEATHER_TYPE_PERSIST);
        vent::rendre();
        if (journal)
            if (blocs) journal(L"voitures du jeu en gros blocs, cachées pour de bon : " + std::to_wstring(blocs));
        if (journal)
            if (gestesCoupes) journal(L"gestes du jeu : " + std::to_wstring(gestesCoupes) + L" coupés pendant la relecture (téléphone, cigarette…)");
            if (const int n = decor::g_partis.exchange(0)) journal(L"objets de la carte partis avant d'être nommés : " + std::to_wstring(n));
            journal(L"relecture finie : " + std::to_wstring(remis) + L" remis à leur place, " + std::to_wstring(supprimes) + L" créés puis supprimés (" + std::to_wstring(rendus) + L" rendus au jeu entre-temps, " + std::to_wstring(cedes) + L" cédés à de plus proches, " + std::to_wstring(partis) + L" retirés par lui, " + std::to_wstring(gardes) + L" protégés, " + std::to_wstring(restes) + L" encore là au moment même), naissance " + std::to_wstring(int(g_naissance[0].moyenne())) + L" ms (personnages, " + std::to_wstring(g_naissance[0].n) + L") et " + std::to_wstring(int(g_naissance[1].moyenne())) + L" ms (véhicules, " + std::to_wstring(g_naissance[1].n) + L"), dite " + std::to_wstring(int(g_annonce.moyenne())) + L" ms après, " + std::to_wstring(std::exchange(g_adoptions, 0)) + L" adoptés et " + std::to_wstring(std::exchange(g_tardifs, 0)) + L" tardifs, caméra vue à " + std::to_wstring(camVues ? camEcarts[0] / double(camVues) * 100 : 0).substr(0, 5) + L" / " + std::to_wstring(camVues ? camEcarts[1] / double(camVues) * 100 : 0).substr(0, 5) + L" / " + std::to_wstring(camVues ? camEcarts[2] / double(camVues) * 100 : 0).substr(0, 5) + L" cm (1, 2, 3 images), " +
                    std::to_wstring(caches.size()) + L" autres remontrés, " + std::to_wstring(rappeles) + L" repris au jeu à l'approche, " + std::to_wstring(alleges) + L" allégés (" + std::to_wstring(retablis) + L" rétablis), au plus " + std::to_wstring(detailsPire) + L" modèles détaillés sur " + std::to_wstring(detailsMax) + L", " + std::to_wstring(attentes) + L" passages pour les retirer, " + std::to_wstring(vides) + L" sans corps, " + std::to_wstring(recaches) + L" recachés aussitôt, " + std::to_wstring(decaches) + L" repris parmi les cachés, " + std::to_wstring(remontresIci) + L" vrais remontrés, " + (serreAuPlus < 1 << 20 ? std::to_wstring(serreAuPlus) : L"?") + L" places de script libres au plus juste, " + std::to_wstring(squelette::g_remises.exchange(0)) + L" poses posées, " +
                    std::to_wstring(squelette::g_fautes.exchange(0)) + L" fautes de pose, " + std::to_wstring(images) + L" images (" +
                    std::to_wstring(images ? cout / double(images) : 0).substr(0, 5) + L" ms, au pire " + std::to_wstring(pire).substr(0, 5) + L"), " +
                    std::to_wstring(tics) + L" passages du script (" + std::to_wstring(tics ? coutTic / double(tics) : 0).substr(0, 5) + L" ms), " +
                    std::to_wstring(remises) + L" replacements, " + std::to_wstring(epavesLa) + L" épaves noircies d'avance, " + std::to_wstring(ramenes) + L" fois le joueur remontré, " + std::to_wstring(doublures) + L" doublures dont " + std::to_wstring(tues) + L" pour un vrai tué entre-temps et " + std::to_wstring(seules) + L" sans leur original (" + std::to_wstring(tolesDonnees) + L" tôles données, " + std::to_wstring(reparations) + L" réparations, " + std::to_wstring(rayuresLa) + L" rayures reposées, " + std::to_wstring(rayuresRefaites) + L" fois refaites, " + std::to_wstring(moteurs) + L" moteurs tenus), " + std::to_wstring(ouvertures) + L" gestes de portière (" + std::to_wstring(reouvertes) + L" redits), absents au pire " + std::to_wstring(pireAbsents.tous) + L" (" + std::to_wstring(pireAbsents.proches) + L" à moins de 60 m, " + std::to_wstring(pireAbsents.enVue) + L" à moins de 150 m, " +
                    std::to_wstring(pireAbsents.plafond) + L" faute de place, " + std::to_wstring(pireAbsents.refuses) + L" en attente d'un nouvel essai), " + std::to_wstring(refus) + L" refus du jeu (" + std::to_wstring(sansModele) + L" sans leur modèle, " + std::to_wstring(revenus) + L" venus ensuite), " + std::to_wstring(liberes) + L" personnages libres, " + std::to_wstring(squelette::g_aTemps.exchange(0)) + L" poses données avant les copies" + (squelette::g_crochetCopie > 0 ? L", " : L" (introuvables), ") + std::to_wstring(squelette::g_tard.exchange(0)) + L" après, " + std::to_wstring(squelette::g_refusees.exchange(0)) + L" refusées, " +
                    std::to_wstring(tole::g_remises.exchange(0)) + L" tôles montrées sur " + std::to_wstring(tole::g_passages.exchange(0)) + L" (" +
                    std::to_wstring(tole::g_fautes.exchange(0)) + L" fautes), poses de véhicules défaites par le jeu " + std::to_wstring(defaites) + L" sur " + std::to_wstring(vuesV) + L" ; " + attache::bilan() + L", " + std::to_wstring(g_incomplets) + L" véhicules incomplets (" +
                    std::to_wstring(g_piecesRefusees) + L" pièces), " + std::to_wstring(aspectsRepris) + L" complétés après coup, " + std::to_wstring(aspectsChanges) + L" changés en route ; objets de la carte : " + std::to_wstring(P->racines.size()) + L" remplacés dont " + std::to_wstring(deduites) + L" devinés, " + std::to_wstring(intrus_) + L" venus du jeu et cachés, " + std::to_wstring(redresses) + L" remis debout ; pneus : " + std::to_wstring(fumeesLa) + L" fumées relancées, " + std::to_wstring(tracesLa) + L" points de traces, route effacée " + std::to_wstring(effacements) + L" fois, " + std::to_wstring(images ? coutPneus / double(images) : 0).substr(0, 5) + L" ms par image, au pire " + std::to_wstring(pirePneus).substr(0, 5) + L", " + std::to_wstring(pneus::g_fautes.exchange(0)) + L" fautes" +
                    (choisi.images ? L" ; contours : " + std::to_wstring(choisi.images) + L" images, " + std::to_wstring(choisi.cout / double(choisi.images)).substr(0, 5) + L" ms, au pire " +
                                         std::to_wstring(choisi.pire).substr(0, 5) + L", " + std::to_wstring(silhouette::g_fautes) + L" fautes"
                                   : std::wstring()));
        if (journal && serreAuPlus < 1 << 20)
            journal(L"places de script : " + std::to_wstring(std::min(serreAuPlus, g_auPlusJuste)) + L" libres au plus juste ; " + quiEnPrend + L" ; " + std::to_wstring(g_prises) + L" prises au jeu, " + std::to_wstring(g_freinees.size()) + L" remises à plus tard");
        g_places.fermer(), figee::rendre();
        if (annoncer && !P->tournage) annoncer("lecture 0 " + std::to_string(P->numero));
    }
};
inline Lecteur* g_l;
inline double Lecteur::instantDuClip() { return g_l ? double(g_l->t) + double(g_l->du) : 0; }  // le temps qui a passé pour de vrai : le clip avance à pas réguliers (regulier), pas le jeu
inline bool Lecteur::gardeDuClip(const Entite& e, int g, bool carte) { return g_l && g_l->aLaPiste(e, g, carte); }
inline bris::Masque Lecteur::casseDuClip(uint64_t identifiant) { return g_l ? g_l->casseParLeClip(identifiant) : bris::Masque{}; }

/// Rasseoir le joueur là où il était. Si la prise se passait loin, le jeu a effacé sa voiture entre-temps et la recrée au
/// retour : ce n'est plus la même pour lui, on la retrouve à son modèle et à sa place. On insiste jusqu'à ce que le joueur y
/// soit resté une demi-seconde ; s'il s'est éloigné ou si elle ne revient pas, on le laisse.
struct Rassis { Entite ped, voiture; int place = 0; uint64_t modele = 0; Vec ou{}; ULONGLONG fin = 0, assis = 0, essai = 0; };
inline Rassis g_rassis;
inline Rassis g_attendu;  // un autre clip a été ouvert avant que sa voiture revienne : il y retourne après le dernier
inline bool rasseoir() {
    Rassis& r = g_rassis;
    const ULONGLONG t = GetTickCount64();
    if (!r.fin) return false;
    if (t >= r.fin || !vh::appel<bool>(jeu::DOES_ENTITY_EXIST, r.ped) || d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, r.ped, false), r.ou) > 8 * 8) return r.fin = 0, false;
    if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, r.voiture)) {
        if (t - r.essai < 200) return true;
        r.essai = t, r.voiture = {}, r.assis = 0;
        static std::vector<Entite> v(4096);
        float pres = 6 * 6;
        const int n = listes::toutes(1, v.data(), int(v.size()));
        for (int i = 0; i < n; i++) {
            const float d = d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, v[size_t(i)], false), r.ou);
            if (d < pres && vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, v[size_t(i)]) == r.modele) pres = d, r.voiture = v[size_t(i)];
        }
        if (!r.voiture) return true;  // pas encore revenue
        r.essai = 0;
    }
    const Entite v = vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, r.ped, false);
    if (v.a == r.voiture.a && v.b == r.voiture.b) {
        if (!r.assis) r.assis = t;
        if (t - r.assis > 500) return r.fin = 0, false;
    } else if (r.assis = 0; t - r.essai > 250) {
        r.essai = t;
        vh::appel(jeu::SET_PED_INTO_VEHICLE, r.ped, r.voiture, r.place);
    }
    return true;
}
/// Pour Jason et Lucia, le jeu tient une liste de raisons d'être figé (0), sans chocs (2) ou caché (3), chacune à son nom ; nos ordres n'y retirent que la
/// nôtre. Un script du jeu y met la sienne sur celui des deux qui n'est pas joué, et elle est restée sur le joueur : ni « libre » ni
/// « visible » n'avaient plus d'effet. Elle ne se retire qu'à lui : l'autre est rangé en l'air, et doit y rester.
inline void decrocher(const Entite& moi) {
    constexpr uint32_t JASON = 0x257E5BAC, LUCIA = 0x2FE5AF54, RANGE = 0x268DC584;
    const auto pris = [&] { return !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi) || vh::appel<bool>(jeu::IS_ENTITY_FROZEN, moi); };
    const bool jason = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, moi) == 0xFBF1DAE41545B75D;
    const uint32_t qui = jason ? JASON : LUCIA;
    for (int k : {0, 2, 3}) vh::appel(jeu::HEROS_RETIRER, qui, k, RANGE);
    if (!jason && pris()) for (int k : {0, 2, 3}) vh::appel(jeu::HEROS_AJOUTER, qui, k, RANGE);  // un autre modèle : ce n'était pas elle
}
/// Le joueur caché ne revient pas quand on lui dit « montre-toi » : une fois l'image passée, le jeu ignore l'ordre, assis comme à pied (mesuré le
///). L'éditeur refermé pendant que le clip chargeait encore le laissait donc invisible pour de bon. Une voiture que l'on montre montre aussi
/// ceux qui y sont : à pied, il passe par une voiture, le tout dans le même passage du script, et n'a pas bougé quand l'image se dessine.
struct Apparition { ULONGLONG fin = 0, cache = 0, essai = 0, vu = 0; int essais = 0; };
inline Apparition g_apparition;
inline Entite voitureDePassage(const Entite& moi, int& siege) {
    const auto libre = [&](const Entite& e) {
        for (int s : {-1, 0}) if (!vh::appel<Entite>(jeu::GET_PED_IN_VEHICLE_SEAT, e, s)) return siege = s, true;
        return false;
    };
    if (const Entite d = vh::appel<Entite>(jeu::GET_PLAYERS_LAST_VEHICLE); d && vh::appel<bool>(jeu::DOES_ENTITY_EXIST, d) && libre(d)) return d;
    static std::vector<Entite> t(4096);
    const Vec ici = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi, false);
    std::vector<std::pair<float, Entite>> l;
    const int n = listes::toutes(1, t.data(), int(t.size()));
    for (int i = 0; i < n; i++) l.emplace_back(d2(vh::appel<Vec>(jeu::GET_ENTITY_COORDS, t[size_t(i)], false), ici), t[size_t(i)]);
    std::sort(l.begin(), l.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& [d, e] : l) if (libre(e)) return e;
    return {};
}
inline bool Lecteur::passerParVoiture(const Entite& moi) {
    decrocher(moi), remontrer(moi);
    int siege = -1;
    if (const Entite q = vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi) ? Entite{} : voitureDePassage(moi, siege)) {
        const bool vue = vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, q);
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi, false), c = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, moi, 2);
        vh::appel(jeu::SET_PED_INTO_VEHICLE, moi, q, siege), remontrer(q);
        vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, moi, p, false, false, false, 0.0f), remettreCap(moi, c);
        if (!vue) vh::appel(jeu::SET_ENTITY_VISIBLE, q, false);
    }
    return vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi);
}
inline void Lecteur::reparaitre(const Entite& moi, const Entite& v) {
    Apparition& r = g_apparition;
    const ULONGLONG t = GetTickCount64();
    const auto cache = [&] { return !vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi); };
    const auto gele = [&] { return vh::appel<bool>(jeu::IS_ENTITY_FROZEN, moi); };
    if (!cache() && !gele()) { r.cache = 0, r.essais = 0; if (!r.vu) r.vu = t; return; }
    r.vu = 0;
    if (!r.cache) r.cache = t;
    if (t - r.cache < 250 || t - r.essai < 1000) return;  // le temps que le jeu le remontre de lui-même
    r.essai = t, r.essais++;
    const bool c0 = cache(), g0 = gele();
    decrocher(moi);
    if (g0) vh::appel(jeu::FREEZE_ENTITY_POSITION, moi, false);
    if (c0) vh::appel(jeu::SET_ENTITY_VISIBLE, moi, true);
    if (r.essais <= 3 && journal) journal(std::wstring(L"le joueur était resté") + (c0 ? L" caché" : L"") + (g0 ? L" figé" : L"") + (cache() || gele() ? L", décroché sans effet" : L", décroché"));
    if (!cache()) return;
    int siege = -1;
    const Entite q = v ? v : voitureDePassage(moi, siege);
    if (q) {
        const bool vue = v || vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, q);
        const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, moi, false), c = vh::appel<Vec>(jeu::GET_ENTITY_ROTATION, moi, 2);
        if (!v) vh::appel(jeu::SET_PED_INTO_VEHICLE, moi, q, siege);
        remontrer(q);
        if (!v) vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, moi, p, false, false, false, 0.0f), remettreCap(moi, c);
        if (!vue) vh::appel(jeu::SET_ENTITY_VISIBLE, q, false);
    }
    if (r.essais <= 3 && journal) journal(std::wstring(L"le joueur toujours caché, ") + (!q ? L"aucune voiture pour le ramener" : v ? L"ramené avec sa voiture" : L"ramené à pied") + (vh::appel<bool>(jeu::IS_ENTITY_VISIBLE, moi) ? L" : visible" : L" : pas encore visible"));
}
inline void Lecteur::lacherSiege() { g_rassis.fin = 0; }
inline bool Lecteur::revenir() { return bool(int(rasseoir()) | int(g_moi.tic())); }

/// La sortie de l'éditeur : la page garde son écran d'attente pendant que le jeu, qui coule de nouveau, recharge le sol, repeuple la rue et rassoit le
/// joueur ; il n'est ni vu ni attaqué avant que tout soit en place. (Rendu tout de suite, il se retrouvait dans une rue à moitié vide, et sa voiture, remise à
/// sa place avant que le sol soit là, restait en l'air.)
struct Retour {
    std::atomic<bool> actif{false};
    ULONGLONG de = 0, vu = 0, fin = 0;
    struct Reste { Entite e; ULONGLONG fin, limite; };
    std::vector<Reste> restes;                        // copies que le jeu a refusé de supprimer sur le coup
    struct Auto { Entite e; ULONGLONG reveil = 0; int essais = 0; };
    std::vector<Auto> autos;                          // véhicules remis à leur place : à reposer si rien ne les y retient
    int reposes = 0;
    static void proteger(bool oui) {
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        vh::appel(jeu::SET_ENTITY_INVINCIBLE, moi, oui), vh::appel(jeu::SET_EVERYONE_IGNORE_PLAYER, moi, oui), vh::appel(jeu::SET_POLICE_IGNORE_PLAYER, moi, oui);
    }
    void partir() {
        if (actif) return;
        de = GetTickCount64(), actif = true, proteger(true);
        vh::appel(jeu::INSTANTLY_FILL_PED_POPULATION), vh::appel(jeu::INSTANTLY_FILL_VEHICLE_POPULATION);
    }
    void arreter() { if (actif.exchange(false)) proteger(false); }
    /// Son dessous à combien du sol ? Rien si le sol n'est pas là, ou s'il vole ou flotte pour de bon.
    static float dessous(const Entite& e) {
        const uint64_t m = vh::appel<uint64_t>(jeu::GET_ENTITY_MODEL, e);
        for (uint64_t f : {jeu::IS_THIS_MODEL_A_HELI, jeu::IS_THIS_MODEL_A_PLANE, jeu::IS_THIS_MODEL_A_BOAT}) if (vh::appel<bool>(f, m)) return 0;
        alignas(16) float u[4]{}, w[4]{};
        vh::appel(jeu::GET_MODEL_DIMENSIONS, m, static_cast<void*>(u), static_cast<void*>(w));
        return vh::appel<float>(jeu::GET_ENTITY_HEIGHT_ABOVE_GROUND, e, false) + u[2];
    }
    void reposer() {
        const ULONGLONG t = GetTickCount64();
        std::erase_if(autos, [&](Auto& a) {
            if (!vh::appel<bool>(jeu::DOES_ENTITY_EXIST, a.e)) return true;
            const Vec p = vh::appel<Vec>(jeu::GET_ENTITY_COORDS, a.e, false);
            if (!foyer::solLa(p) || vh::appel<bool>(jeu::IS_ENTITY_FROZEN, a.e)) return t > fin;
            if (!a.reveil) return a.reveil = t, vh::appel(jeu::ACTIVATE_PHYSICS, a.e), false;  // le jeu la laisse dormir là où on l'a mise, même sans rien dessous
            if (t - a.reveil < 700) return false;
            const float h = dessous(a.e);
            if (h < 0.5f || h > 40 || d2(vh::appel<Vec>(jeu::GET_ENTITY_SPEED_VECTOR, a.e, false), Vec{}) > 1 || ++a.essais > 3) return true;
            vh::appel(jeu::SET_ENTITY_COORDS_NO_OFFSET, a.e, Vec{p.x, p.y, p.z - h + 0.15f, 0}, false, false, false, 0.0f), vh::appel(jeu::ACTIVATE_PHYSICS, a.e);
            if (journal) journal(L"véhicule remis en l'air, à " + std::to_wstring(int(h * 100)) + L" cm du sol : reposé");
            return reposes++, a.reveil = t, false;
        });
    }
    /// Sans clip ouvert, à chaque passage.
    void tic() {
        const ULONGLONG t = GetTickCount64();
        if (t - vu > 200) {
            vu = t, reposer();
            const Vec c = vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_COORD);
            calme = std::exchange(camera, c), derive = d2(c, calme);
            std::erase_if(restes, [&](Reste& r) {
                if (refuse(r.e)) r.fin = std::min(std::max(r.fin, t + 5000), r.limite);  // une fois pris, il lui faut encore le temps de partir
                if (t > r.fin) return rendrePlace(r.e), true;
                return supprimer(r.e);
            });
            if (temoin && restes.empty()) supprimer(std::exchange(temoin, {}));
        }
        if (!actif || t - de < 1200) return;
        const bool plein = vh::appel<bool>(jeu::IS_INSTANTLY_FILL_PED_POPULATION_FINISHED) && vh::appel<bool>(jeu::HAS_INSTANT_FILL_VEHICLE_POPULATION_FINISHED);
        const bool pose = !foyer::g_retenu.e && !g_rassis.fin && !g_moi.e && (g_apparition.vu || !g_apparition.fin) && autos.empty() && derive < 0.02f * 0.02f;  // la caméra du jeu a fini de revenir derrière lui : sans l'écran, on la voyait glisser depuis la scène du clip
        if (!((pose && (plein || t - de > 4000)) || t - de > 12000) || dit) return;
        dit = true;
        if (journal) journal(L"retour dans la partie en " + std::to_wstring(t - de) + L" ms" + (plein ? L", rue repeuplée" : L"") + (pose ? L"" : L", sans tout attendre"));
        if (annoncer) annoncer("lecture retour");
    }
    void ajouter(const Entite& e) { const ULONGLONG t = GetTickCount64(); restes.push_back({e, t + 30000, t + 330000}); }
    /// Le mod s'en va, personne ne reviendra les retirer : une demi-seconde, puis leurs places sont rendues.
    void vider() {
        for (const ULONGLONG t = GetTickCount64(); !restes.empty() && GetTickCount64() - t < 500;) std::erase_if(restes, [](const Reste& r) { return supprimer(r.e); }), vh::scriptWait(0);
        for (const Reste& r : restes) rendrePlace(r.e);
        restes.clear();
        if (temoin) supprimer(std::exchange(temoin, {}));
    }
    Entite temoin{};  // une des nôtres, gardée cachée tant qu'il reste à retirer : voir prendre
    bool dit = false;
    Vec camera{}, calme{};
    float derive = 1;
};
inline Retour g_retour;
inline void retirerPlusTard(const Entite& e) { g_retour.ajouter(e); }
inline bool temoinDuRetour(const Entite& e) { return g_retour.temoin && g_retour.temoin == e; }
inline void confier(std::vector<Entite>& restes, std::vector<Entite>& autos, const Entite& temoin) {
    g_retour.fin = GetTickCount64() + 30000;
    for (const Entite& e : restes) g_retour.ajouter(e);
    if (temoin) {
        if (g_retour.temoin) g_retour.ajouter(g_retour.temoin);
        g_retour.temoin = temoin;
    }
    g_retour.autos.clear();
    for (const Entite& e : autos) g_retour.autos.push_back({e});
}

inline void viderEnPanne() {
    __try {
        g_retour.vider();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

/// L'éditeur ouvert sans clip montre la caméra du jeu : au bout d'un moment sans toucher à rien, le jeu y lançait sa vue cinématique
/// d'inactivité. Une caméra à nous, posée à la même place, l'en empêche ; rendue dès qu'un clip s'ouvre ou que l'éditeur se ferme.
struct Veilleuse {
    int cam = 0;
    ULONGLONG depuis = 0;
    void lacher() {
        depuis = 0;
        if (!cam) return;
        vh::appel(jeu::RENDER_SCRIPT_CAMS, false, false, 0, true, false, 0), vh::appel(jeu::DESTROY_CAM, cam, false);
        cam = 0;
    }
    void tic() {
        if (cam) return;
        const ULONGLONG m = GetTickCount64();
        if (!vh::appel<bool>(jeu::IS_GAMEPLAY_CAM_RENDERING)) depuis = 0;
        else if (!depuis) depuis = m;
        else if (m - depuis > 2000) {
            cam = vh::appel<int>(jeu::CREATE_CAMERA_WITH_PARAMS, DEFAULT_SCRIPTED_CAMERA, vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_COORD),
                                 vh::appel<Vec>(jeu::GET_FINAL_RENDERED_CAM_ROT, 2), vh::appel<float>(jeu::GET_FINAL_RENDERED_CAM_FOV), true, 2);
            if (cam) vh::appel(jeu::RENDER_SCRIPT_CAMS, true, false, 0, true, false, 0);
        }
    }
};
inline Veilleuse g_veilleuse;
inline void tenirSansGarde(bool ouvert) {
    std::unique_ptr<Prise> neuve;
    bool fermer = !ouvert, sortir = false;
    {
        std::lock_guard<std::mutex> g(ordres.verrou);
        if (ouvert) neuve = std::move(ordres.neuve);
        // La page demande parfois le clip juste avant de dire que l'éditeur est ouvert (au retour d'une piste) : jeté, il ne s'ouvrait jamais.
        else if (GetTickCount64() - ordres.demandee > 10000) ordres.neuve.reset(), ordres.aller = -1, ordres.jouer = -1, enChargement = false, ++tour;
        if (neuve) enChargement = false;
        fermer |= ordres.fermer || (g_l && g_l->P->tournage && !couche::phase);
        ordres.fermer = false;
        sortir = std::exchange(ordres.sortir, false);
    }
    if (!ouvert || neuve) g_retour.arreter();
    if (g_l && (fermer || neuve)) {
        Lecteur* l = g_l;
        g_l = nullptr;
        // Fermé pendant qu'une piste s'ajoute : la page l'apprend, sinon elle restait sur « Prépare-toi ».
        if (!neuve && l->P->tournage && couche::phase) l->renoncer("");
        l->finir();
        const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
        for (const Acteur& a : l->acteurs) {
            if (!a.e || l->cle(a.e) != l->cle(moi)) continue;
            if (a.place0 >= -1) {
                if (a.bouge) g_rassis = {a.e, a.voiture0, a.place0, a.modeleV0, a.p0, GetTickCount64() + 10000};
            } else if (g_attendu.modele && d2(a.p0, g_attendu.ou) < 8 * 8)
                g_rassis = g_attendu, g_rassis.ped = a.e, g_rassis.assis = g_rassis.essai = 0, g_rassis.fin = GetTickCount64() + 10000;
        }
        g_attendu = {};
        g_apparition = {GetTickCount64() + 15000};
        delete l;
    }
    if (fermer || neuve) reglerEnfin();
    if (sortir && ouvert && !g_l && !neuve) g_retour.dit = false, g_retour.partir();
    if (neuve) {
        g_attendu = g_rassis.fin && !neuve->tournage ? g_rassis : Rassis{};
        if (!neuve->tournage) g_rassis.fin = 0;  // une piste s'ajoute : il s'y rassoit d'abord
        static bool dit = false;
        if (const bool ok = memoire::accrocher(GetModuleHandleW(L"ViceHook.dll")); !std::exchange(dit, true) && journal)
            journal(ok ? L"lectures de ViceHook allégées" : L"lectures de ViceHook laissées telles quelles : la relecture sera plus lente");
        g_veilleuse.lacher();  // dans le même passage : la caméra du clip prend la suite sans une image du jeu
        g_l = new Lecteur;
        g_l->P = std::move(neuve);
        for (const Retour::Reste& r : g_retour.restes) g_l->enTrop.push_back(r.e);  // hors d'un clip seulement, il s'en occupe
        g_retour.restes.clear();
        g_l->commencer();
    }
    if (ouvert || g_l || g_retour.actif) nom::noter();
    else if (!nom::g_noms.empty())
        if (const int n = nom::rendre(vh::appel<Entite>(jeu::PLAYER_PED_ID)); n && journal) journal(L"ViceHook a changé de script en cours de route : le joueur rendu aussi au nom de " + std::to_wstring(n) + L" autre(s)");
    allure::ticTenues(), g_nettoyage.tic(), laisserTireurs();
    g_oublies.tic([](uint64_t k) { return tireurTenu(k) || g_porteurs.count(k) != 0 || (g_l && (g_l->parEntite.count(k) || (g_l->vus.count(k) && g_dejaLa.count(k)))) || (g_retour.temoin && prise::Enregistreur::cle(g_retour.temoin) == k); });
    balayer([](uint64_t k) { return tireurTenu(k) || (g_l && g_l->parEntite.count(k) != 0); });
    if (!ouvert && !g_l) g_nettoyage.suivre(vh::appel<Entite>(jeu::PLAYER_PED_ID));
    if (ouvert || g_l) oisif::tic();  // jamais de vue d'inactivité dans l'éditeur
    memoire::g_actif = g_l != nullptr;
    if (!g_l) {
        if (!ouvert) g_veilleuse.lacher();
        else if (g_retour.actif) g_veilleuse.lacher();
        else if (!enChargement) g_veilleuse.tic();
        enMarche = affiner = false;
        retirerRetardataires();
        const bool assis = !rasseoir();
        if (Apparition& r = g_apparition; r.fin && assis) {  // un clip vient de se fermer
            const Entite moi = vh::appel<Entite>(jeu::PLAYER_PED_ID);
            Lecteur::reparaitre(moi, vh::appel<Entite>(jeu::GET_VEHICLE_PED_IS_USING, moi, false));
            if (GetTickCount64() > r.fin || (r.vu && GetTickCount64() - r.vu > 2000)) r.fin = 0;
        }
        g_jumelle.surveiller(vh::appel<Entite>(jeu::PLAYER_PED_ID));
        g_places.tic();
        g_recreee.surveiller(), g_revenants.tic(), g_fantomes.tic();
        foyer::tic();
        g_moi.tic();
        g_retour.tic();
        return;
    }
    g_l->tic();
    if (!rythme::tient()) g_l->image();
}
inline void imageSansGarde() { g_l->image(); }
inline int faute(unsigned code);
/// À chaque image du jeu (frame_tick.h).
inline void chaqueImage() {
    vfx::noterTableau();
    if (!g_l || enPanne) return;
    __try {
        imageSansGarde();
    } __except (faute(GetExceptionCode())) {
        direct::rendreVerrou();
    }
}
inline int faute(unsigned code) {
    enPanne = true;
    if (journal) journal(L"faute dans le lecteur (code " + std::to_wstring(code) + L") : relecture coupée jusqu'au prochain rechargement");
    if (annoncer) annoncer("lecture x la relecture a rencontré une erreur et s’est coupée");
    return EXCEPTION_EXECUTE_HANDLER;
}
/// Après une faute : rendre au moins l'image, les places et les gens, chacun sous sa garde.
inline void rendreSansGarde() {
    if (Lecteur* l = std::exchange(g_l, nullptr)) l->finir();
}
inline void rendre() {
    enMarche = affiner = false;
    squelette::g_nombre = 0, tole::g_nombre = 0;
    __try {
        rendreSansGarde();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    figee::rendre();
}
inline void tenir(bool ouvert) {
    figee::tic();
    if (enPanne) {
        if (g_l) rendre();  // la faute était dans une image : c'est au script de tout remettre
        laisserTireursEnPanne();
        return;
    }
    __try {
        tenirSansGarde(ouvert);
    } __except (faute(GetExceptionCode())) {
        rendre();
    }
}
}  // namespace lecture
