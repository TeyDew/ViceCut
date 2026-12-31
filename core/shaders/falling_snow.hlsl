// La neige qui tombe (falling_snow.h) : des boîtes de flocons qui suivent la caméra sans que les flocons, eux, ne bougent avec elle.
//   fxc /nologo /O3 /T vs_5_0 /E flocon /Fh falling_snow_flake.h /Vn g_flocon falling_snow.hlsl
//   fxc /nologo /O3 /T ps_5_0 /E blanc /Fh falling_snow_white.h /Vn g_blanc falling_snow.hlsl
cbuffer K : register(b0) {
    float3 o; float t;          // la caméra, et l'instant du film
    float3 d; float kx;         // sa droite ; de l'écart à l'écran
    float3 a; float ky;         // devant elle
    float3 h; float haut;       // son haut ; l'image, en pixels
    float3 o2; float large;     // la caméra un instant plus tôt : ce qui file s'étire
    float3 d2; float force;
    float3 a2; float cote;      // la boîte
    float3 h2; float rayon;     // un flocon moyen, en mètres
    float3 teinte; float proche; // la profondeur du jeu vaut PROCHE / distance
    float2 vent; uint graine; uint pas;  // PAS : une rangée de la profondeur, en octets ; 0 : aucune
    uint2 taille; float dense; float recul;
    float3 o3; float kx3;       // la caméra de l'image dont on a la profondeur : une image inventée par la carte n'en a pas à elle
    float3 d3; float ky3;
    float3 a3; float rang;      // VOILE : une rangée de la copie de l'image, en octets (0 : aucune) ; GRAINE y dit la sorte de ses pixels ; pour les flocons, c'est DENSE
};
ByteAddressBuffer profondeur : register(t0);
ByteAddressBuffer couleurs : register(t2);
ByteAddressBuffer abris : register(t1);     // 64 x 64 toits (cases de 2 m), puis des véhicules : leur nombre, et pour chacun un centre, trois axes et trois demi-côtés
struct Vu { float4 p : SV_Position; nointerpolation float3 r : TAILLE; float2 q : PLACE; nointerpolation float z : LOIN; };

uint melange(uint x) { x ^= x >> 16; x *= 0x7FEB352D; x ^= x >> 15; x *= 0x846CA68B; return x ^ x >> 16; }
float part(uint x) { return float(x & 0xFFFFFF) / 16777216.0; }
bool abrite(float3 p) {
    const uint2 c = uint2(int2(floor(p.xy / 2)) & 63);
    if (p.z < asfloat(abris.Load((c.y * 64 + c.x) * 4))) return true;
    const uint n = min(abris.Load(16384), 8u);
    for (uint i = 0; i < n; i++) {
        const uint b = 16400 + i * 64;
        const float3 q = p - asfloat(abris.Load3(b));
        const float3 u = float3(dot(q, asfloat(abris.Load3(b + 16))), dot(q, asfloat(abris.Load3(b + 32))), dot(q, asfloat(abris.Load3(b + 48))));
        if (all(abs(u) < float3(asfloat(abris.Load(b + 12)), asfloat(abris.Load(b + 28)), asfloat(abris.Load(b + 44))))) return true;
    }
    return false;
}
Vu flocon(uint s : SV_VertexID, uint n : SV_InstanceID) {
    Vu v;
    v.p = float4(2, 2, 2, 1), v.r = 0, v.q = 0, v.z = 0;
    const uint g = melange(n + graine), g2 = melange(g + 0x9E3779B9), g3 = melange(g2 + 0x9E3779B9), g4 = melange(g3 + 0x9E3779B9), g5 = melange(g4 + 0x9E3779B9);
    const float3 h0 = float3(part(g), part(g2), part(g3));
    const float vite = 0.9 + 0.8 * part(g4), phase = 6.2831853 * part(g5);
    // Il tombe, le vent le porte, et il se balance.
    const float3 va = float3(vent * t + vent * 0.8 * float2(sin(t * 0.31), sin(t * 0.23 + 1)), -vite * t);
    const float3 r = (frac(h0 + va / cote - o / cote) - 0.5) * cote + 0.12 * float3(sin(t * (1.1 + vite) + phase), cos(t * (0.8 + vite) + phase * 1.7), 0);
    const float z = dot(r, a), loin = length(r);
    float opaque = saturate((loin - 0.4) * 1.6) * (1 - smoothstep(cote * 0.36, cote * 0.5, loin));
    if (z < 0.2 || opaque <= 0) return v;
    const float2 e = float2(dot(r, d) * kx, dot(r, h) * ky) / z;
    if (any(abs(e) > 1.1) || abrite(o + r)) return v;
    const float3 r2 = r + o - o2 + float3(-vent * recul, vite * recul);
    const float z2 = max(dot(r2, a2), 0.05);
    float2 file = (e - float2(dot(r2, d2) * kx, dot(r2, h2) * ky) / z2) * float2(large, -haut) * 0.5;
    const float m = length(file);
    file = m > 60 ? file * (60 / m) : file;
    float px = rayon * (0.55 + 0.9 * part(g5 >> 3)) * ky * haut * 0.5 / z;
    // Plus petit qu'un pixel, il devient transparent plutôt que de scintiller. Trop près, il est flou.
    if (px < 0.75) opaque *= px / 0.75, px = 0.75;
    const float demi = min(m, 60) * 0.5;
    opaque *= (0.55 + 0.4 * part(g4 >> 5)) * sqrt(px / (px + demi)) * saturate(26 / px);
    const float2 u = m > 0.01 ? file / max(length(file), 0.001) : float2(1, 0), w = float2(-u.y, u.x);
    const float2 c = float2(s == 1 ? 3 : -1, s == 2 ? 3 : -1);  // un seul triangle, qui déborde : deux fois moins de sommets
    const float2 q = c * float2(px + demi + 1, px + 1), x = u * (q.x - demi) + w * q.y;
    v.p = float4(e + x * float2(2 / large, -2 / haut), 0, 1), v.q = q, v.r = float3(px, demi, opaque), v.z = z;
    return v;
}
float lointain(int2 p) {
    const uint2 q = uint2(clamp(p, 0, int2(taille) - 1));
    return proche / max(asfloat(profondeur.Load(q.y * pas + q.x * 4)), 1e-7);
}
/// Où regarder dans la profondeur pour ce que montre le pixel P de cette image : la caméra a pu bouger entre les deux.
float2 ailleurs(float2 p) {
    const float2 e = float2(p.x / large * 2 - 1, 1 - p.y / haut * 2) / float2(kx, ky);
    const float3 r = a + d * e.x + h * e.y, h3 = cross(d3, a3);
    float2 q = p * float2(taille) / float2(large, haut);
    for (int k = 0; k < 2; k++) {
        const float3 x = o - o3 + r * min(lointain(int2(q)), 5000);
        const float z = dot(x, a3);
        if (z < 0.05) break;
        q = (float2(dot(x, d3) * kx3, -dot(x, h3) * ky3) / z * 0.5 + 0.5) * float2(taille);
    }
    return q;
}
float3 couleur(int2 p, bool dix) {
    const uint2 q = uint2(clamp(p, 0, int2(large, haut) - 1));
    const uint u = couleurs.Load(q.y * uint(rang) + q.x * 4);
    if (dix) return float3(u & 1023, u >> 10 & 1023, u >> 20 & 1023) / 1023;
    return float3(u & 255, u >> 8 & 255, u >> 16 & 255) / 255;
}
float4 blanc(Vu v) : SV_Target {
    const float l = length(float2(max(abs(v.q.x) - v.r.y, 0), v.q.y));
    float x = v.r.z * smoothstep(v.r.x + 0.6, v.r.x * 0.25, l);
    [branch] if (pas && x > 0.003) x *= saturate((lointain(int2(ailleurs(v.p.xy))) - v.z) * 3 + 0.2);
    if (rang <= 0) return float4(teinte, x);
    // Devant un ciel clair ou la brume, un flocon n'est pas une tache sombre : il est toujours un peu plus clair que ce qu'il cache, et presque gris.
    const float3 c = couleur(int2(v.p.xy), dense > 1);
    return float4(max(teinte, saturate(lerp(c, dot(c, float3(0.21, 0.72, 0.07)), 0.7) * 1.16 + 0.015)), x);
}
