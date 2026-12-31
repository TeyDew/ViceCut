// Les traits, les faces, les étiquettes et le surlignage de overlay.h : tout arrive déjà placé à l'écran.
//   fxc /nologo /O3 /T vs_5_0 /E sommet /Fh overlay_vertex.h /Vn g_sommet overlay.hlsl
//   fxc /nologo /O3 /T ps_5_0 /E point_ /Fh overlay_pixel.h /Vn g_point overlay.hlsl
struct Sommet { float4 p : SV_Position; float2 bord : BORD; float4 c : COULEUR; nointerpolation uint2 image : IMAGE; };
Sommet sommet(float2 p : PLACE, float2 bord : BORD, float4 c : COULEUR, uint2 image : IMAGE) {
    Sommet s;
    s.p = float4(p, 0, 1), s.bord = bord, s.c = c, s.image = image;
    return s;
}
ByteAddressBuffer images : register(t0);
ByteAddressBuffer masque : register(t1);  // la forme de ce qui est choisi (mask.h)
cbuffer Reglages : register(b0) { uint2 taille; uint pas; float rayon; };
// La carte peut faire une lecture que le code écarte ensuite, et une adresse hors de la mémoire la fait tomber :
// l'adresse est donc toujours ramenée dedans, et c'est le résultat qui est annulé.
float4 texel(uint2 image, int2 p) {
    const int2 t = int2(image.y & 0xFFFF, image.y >> 16);
    const int2 q = clamp(p, 0, max(t - 1, 0));
    const bool nom = image.y && image.y != 0xFFFFFFFF;
    const uint v = images.Load(nom ? image.x + uint(q.y * t.x + q.x) * 4 : 0);
    const float4 c = nom && all(p == q) ? float4(v & 255, (v >> 8) & 255, (v >> 16) & 255, v >> 24) / 255 : 0;
    return float4(c.rgb * c.a, c.a);
}
float un(int2 p) {
    const int2 q = clamp(p, 0, max(int2(taille) - 1, 0));
    return all(p == q) ? saturate(float(masque.Load(uint(q.y) * pas + uint(q.x) * 4) & 255) / 130) : 0;
}
float forme(float2 p) {
    const float2 q = p - 0.5, f = frac(q);
    const int2 i = int2(floor(q));
    return lerp(lerp(un(i), un(i + int2(1, 0)), f.x), lerp(un(i + int2(0, 1)), un(i + int2(1, 1)), f.x), f.y);
}
float4 point_(Sommet s) : SV_Target {
    // Bord : à combien de pixels du milieu du trait, et sa demi-largeur. Le bord est adouci sur un pixel.
    [branch] if (!s.image.y) return float4(s.c.rgb, s.c.a * saturate(s.bord.y + 0.5 - abs(s.bord.x)));
    [branch] if (s.image.y == 0xFFFFFFFF) {
        // Ce qui est choisi : une teinte dessus, un trait autour, et une ombre au-delà du trait pour qu'il se lise sur un fond clair.
        const float dedans = forme(s.bord);
        float trait = 0, ombre = 0;
        for (int k = 0; k < 16; k++) {
            float2 d;
            sincos(k * 0.39269908, d.y, d.x);
            trait = max(trait, forme(s.bord + d * rayon)), ombre = max(ombre, forme(s.bord + d * rayon * 1.8));
        }
        if (max(ombre, dedans) < 0.004) discard;
        trait = max(trait - dedans, 0), ombre = max(ombre - trait - dedans, 0) * 0.4;
        const float a = dedans * s.c.a, tout = trait + a + ombre;
        return float4(s.c.rgb * (trait + a) / max(tout, 0.001), saturate(tout));
    }
    // Une étiquette, au pixel près : elle glisse sans sauter d'un pixel à l'autre.
    const float2 q = s.bord - 0.5, f = frac(q);
    const int2 i = int2(floor(q));
    const float4 c = lerp(lerp(texel(s.image, i), texel(s.image, i + int2(1, 0)), f.x), lerp(texel(s.image, i + int2(0, 1)), texel(s.image, i + int2(1, 1)), f.x), f.y);
    return float4(c.rgb / max(c.a, 0.001), c.a * s.c.a);
}
