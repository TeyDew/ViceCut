// Les images de l'export (export_frames.h). Trois mémoires vues comme de simples suites d'octets : ni texture ni table de descripteurs à partager avec le jeu.
//   fxc /nologo /O3 /T cs_5_0 /E accumuler /Fh export_accumulate.h /Vn g_accumuler export.hlsl
//   fxc /nologo /O3 /T cs_5_0 /E resoudre /Fh export_resolve.h /Vn g_resoudre export.hlsl
ByteAddressBuffer jeu : register(t0);      // l'image du jeu, ligne après ligne, 4 octets par pixel
RWByteAddressBuffer somme : register(u0);  // l'image du film en construction : rouge, vert, bleu et leur poids, en flottants
RWByteAddressBuffer sortie : register(u1); // la même, comme la veulent les vidéos : toutes les luminances, puis une couleur pour quatre pixels (NV12)
cbuffer Reglages : register(b0) {
    uint2 source; uint pas; uint neuf;     // l'image du jeu ; NEUF : on repart de zéro
    uint2 film; float2 coin;               // l'image du film, et où elle commence dans celle du jeu
    float parPixel; float loin; uint bleu; float net;  // pixels du jeu pour un du film ; distance de l'œil à l'image, en pixels ; BLEU : le bleu d'abord ; netteté
    float4 a, b, c;                        // de la vue droite à la vue décalée (trois lignes) ; a.w : la force du quadrillage photo ; b.w : on additionne de la lumière ; c.w : le fondu, vers le noir (0 à 1) ou le blanc (0 à -1)
};
// Une lecture hors de la mémoire fait tomber la carte : l'adresse est toujours ramenée dedans.
float3 pixel(int2 p) {
    const uint2 q = uint2(clamp(p, 0, int2(source) - 1));
    const uint v = jeu.Load(q.y * pas + q.x * 4);
    const float3 k = float3(v & 255, (v >> 8) & 255, (v >> 16) & 255) / 255;
    return (bleu ? k.bgr : k) * (b.w > 0 ? (bleu ? k.bgr : k) : 1);  // au carré : à très peu près la lumière que l'écran en fait
}
float lobe(float x) { x = abs(x); return x >= 2 ? 0 : x < 1e-4 ? 1 : sin(3.14159265 * x) * sin(1.5707963 * x) * 2 / (9.8696044 * x * x); }
[numthreads(8, 8, 1)]
void accumuler(uint3 n : SV_DispatchThreadID) {
    if (any(n.xy >= film)) return;
    // Où ce pixel du film tombe dans l'image du jeu, vue de la caméra décalée d'une fraction de pixel.
    float2 p = coin + (float2(n.xy) + 0.5) * parPixel;
    if (loin > 0) {
        const float2 m = float2(source) / 2;
        const float3 d = float3(p.x - m.x, loin, m.y - p.y), v = float3(dot(a.xyz, d), dot(b.xyz, d), dot(c.xyz, d));
        p = float2(m.x + v.x / v.y * loin, m.y - v.z / v.y * loin);
    }
    float4 s = 0;
    if (loin <= 0 && parPixel == 1) s = float4(pixel(int2(floor(p))), 1);
    else if (parPixel < 0.999 && b.w <= 0) {  // plus fin que le jeu : chaque image compte pour les pixels du film qu'elle touche vraiment
        const int2 i = int2(floor(p));
        for (int y = -1; y <= 1; y++)
            for (int x = -1; x <= 1; x++) {
                const float2 e = (float2(i) + float2(x, y) + 0.5 - p) / parPixel;
                const float w = exp(-2.2 * dot(e, e));
                s += float4(pixel(i + int2(x, y)) * w, w);
            }
    } else {
        // Avec le flou, chaque instant compte autant pour tous les pixels : pesés selon leur décalage, deux pixels voisins ne verraient pas les mêmes instants.
        const float g = max(parPixel, 1);
        const int r = int(ceil(2 * g));
        const int2 i = int2(floor(p));
        for (int y = -r; y <= r; y++)
            for (int x = -r; x <= r; x++) {
                const float2 e = (float2(i) + float2(x, y) + 0.5 - p) / g;
                const float w = lobe(e.x) * lobe(e.y);
                s += float4(pixel(i + int2(x, y)) * w, w);
            }
        s = float4(max(s.rgb / max(s.w, 1e-3), 0), 1);
    }
    const uint ou = (n.y * film.x + n.x) * 16;
    if (!neuf) s += asfloat(somme.Load4(ou));
    somme.Store4(ou, asuint(s));
}

float3 brut(int2 p) {
    const uint2 q = uint2(clamp(p, 0, int2(film) - 1));
    const float4 v = asfloat(somme.Load4((q.y * film.x + q.x) * 16));
    const float3 k = saturate(v.rgb / max(v.w, 1e-6));
    return b.w > 0 ? sqrt(k) : k;
}
/// Un peu de netteté rendue là où le mélange en a ôté, sans dépasser ce qu'il y a autour (pas de halo).
float3 fini(int2 p) {
    const float3 m = brut(p);
    if (net <= 0) return m;
    const float3 h = brut(p + int2(0, -1)), l = brut(p + int2(0, 1)), g = brut(p + int2(-1, 0)), d = brut(p + int2(1, 0));
    const float3 bas = min(m, min(min(h, l), min(g, d))), haut = max(m, max(max(h, l), max(g, d)));
    return clamp(m + net * (m - (h + l + g + d) / 4), bas, haut);
}
/// Une équerre à chaque coin d'un cadre. D : la distance aux deux bords les plus proches ; E : l'épaisseur ; B : la longueur des branches.
float equerre(float2 d, float e, float2 b) {
    const float2 dans = saturate(d + 0.5), mince = saturate(e - d + 0.5), longue = saturate(b - d + 0.5);
    return dans.x * dans.y * max(mince.y * longue.x, mince.x * longue.y);
}
/// Le viseur du téléphone, que l'éditeur dessine lui-même par-dessus le jeu : les mesures de #quadrillage, ui/style.css.
float3 viseur(float3 k, int2 p) {
    if (a.w <= 0) return k;
    const float c = float(min(film.x, film.y)) / 100;
    const float2 q = float2(p) + 0.5, milieu = abs(q - float2(film) / 2);
    const float v = max(equerre(min(q, float2(film) - q), 0.21 * c, 5.35 * c), equerre(float2(12, 6.75) * c - milieu, 0.28 * c, float2(2.7, 3) * c));
    return lerp(k, 200.0 / 255, a.w * v);
}
/// Le fondu d'une caméra, comme la page le montre par-dessus le jeu (#voile, ui/style.css).
float3 voile(float3 k) { return lerp(k, c.w < 0 ? 1 : 0, saturate(abs(c.w))); }
float luma(float3 k) { return dot(k, float3(0.2126, 0.7152, 0.0722)); }
/// Un grain d'un demi-niveau, toujours le même au même endroit : les dégradés n'ont pas de marches, et la vidéo n'a rien de plus à coder.
float grain(uint2 p) { return frac(52.9829189 * frac(dot(float2(p), float2(0.06711056, 0.00583715)))); }
[numthreads(8, 8, 1)]
void resoudre(uint3 n : SV_DispatchThreadID) {
    const uint2 o = n.xy * uint2(4, 2);
    if (any(o >= film)) return;
    float3 k[2][6];
    for (int y = 0; y < 2; y++) for (int x = 0; x < 6; x++) k[y][x] = voile(viseur(fini(int2(o) + int2(x - 1, y)), int2(o) + int2(x - 1, y)));
    for (int j = 0; j < 2; j++) {
        uint v = 0;
        for (int i = 0; i < 4; i++) v |= uint(clamp(floor(16 + 219 * luma(k[j][i + 1]) + grain(o + uint2(i, j))), 16, 235)) << (8 * i);
        sortie.Store((o.y + j) * film.x + o.x, v);
    }
    uint u = 0;
    for (int i = 0; i < 2; i++) {
        const int q = i * 2 + 1;  // la couleur se lit sur la première colonne de chaque paire, à mi-hauteur
        const float3 m = (k[0][q - 1] + k[1][q - 1] + k[0][q + 1] + k[1][q + 1]) / 8 + (k[0][q] + k[1][q]) / 4;
        const float t = luma(m), g = grain(o / 2 + uint2(i, 0) + 77);
        const float2 c2 = float2((m.b - t) / 1.8556, (m.r - t) / 1.5748);
        u |= uint(clamp(floor(128 + 224 * c2.x + g), 16, 240)) << (16 * i) | uint(clamp(floor(128 + 224 * c2.y + g), 16, 240)) << (16 * i + 8);
    }
    sortie.Store(film.x * film.y + (o.y / 2) * film.x + o.x, u);
}
