// Les portes devinées : qui franchit le battant l'ouvre, qui passe devant ne l'ouvre pas.
#include "../core/doors.h"
#include <cstdio>
struct Os { float p[3]; bool la = true; };
static int rates = 0;
static void vrai(bool b, const char* q) { std::printf("%s  %s\n", b ? "ok  " : "RATE", q); rates += !b; }
static std::vector<portes::Pas> marche(float t0, float u0, float w0, float u1, float w1, float v) {
    std::vector<portes::Pas> r;
    const float d = std::hypot(u1 - u0, w1 - w0);
    for (float s = 0; s <= d; s += v / 60) r.push_back({t0 + s / v, u0 + (u1 - u0) * s / d, w0 + (w1 - w0) * s / d});
    return r;
}
int main() {
    float b[2];
    Os o[9]{{{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}}, {{0.91f, 0, 1.1f}}, {{0.91f, -.09f, 1.1f}}, {{0.91f, .09f, 1.1f}}, {{0.5f, 0, 1.65f}}, {{0.5f, 0, .56f}}};
    vrai(portes::battant(o, 9, b) && std::fabs(b[0] - 0.99f) < .01f, "le battant du restaurant est reconnu");
    Os f[9]; std::copy(o, o + 9, f); f[4].p[0] = -.1f, f[4].p[1] = -.16f;
    vrai(!portes::battant(f, 9, b), "une porte de frigo, non");
    const auto droit = marche(10, .7f, -2.5f, .7f, 2.5f, 1.5f);
    vrai(portes::franchit(droit, .99f), "celui qui entre franchit le battant");
    vrai(!portes::franchit(marche(0, -3, -.3f, 3, -.3f, 1.5f), .99f), "celui qui longe le mur ne le franchit pas");
    vrai(!portes::franchit(marche(0, 1.4f, -2, 1.4f, 2, 1.5f), .99f), "celui qui passe à côté non plus");
    const auto c = portes::ouvrir({droit}, .99f);
    float haut = 0, saut = 0; bool touche = false;
    for (size_t i = 1; i < c.size(); i++) haut = std::max(haut, c[i].second), saut = std::max(saut, std::fabs(c[i].second - c[i - 1].second));
    for (const auto& p : droit) {  // le battant ne coupe jamais le milieu du corps
        const float a = portes::aLinstant(c, p.t), d = std::hypot(p.u, p.w), ec = std::atan2(p.w, p.u) - a;
        if (d < .9f && std::fabs(std::sin(ec)) * d < .15f && std::cos(ec) > 0) touche = true;
    }
    std::printf("      ouvert de %.2f, au plus %.3f d'une image à l'autre, %d images\n", double(haut), double(saut), int(c.size()));
    vrai(haut > 1.f && haut < 1.76f, "il s'ouvre en grand, du bon côté");
    vrai(saut < .12f, "sans à-coup");
    vrai(!touche, "et ne traverse pas celui qui passe");
    vrai(portes::aLinstant(c, 9) == 0 && portes::aLinstant(c, 60) == 0, "fermé avant et bien après");
    vrai(portes::aLinstant(c, 10 + 3.7f / 1.5f) > .8f, "encore ouvert juste derrière lui");
    float bas = 0; for (const auto& x : portes::ouvrir({marche(5, .6f, 2, .6f, -2, 1.5f)}, .99f)) bas = std::min(bas, x.second);
    vrai(bas < -1.f, "dans l'autre sens, il s'ouvre de l'autre côté");
    std::printf("%d rate\n", rates);
    return rates;
}
