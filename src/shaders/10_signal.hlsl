// 0) Salida del DAC de la consola (Super Nintendo de 2 chips). Compilación 135 (revisión de beans; Chris Covell, «Super
//    Famicom / SNES Model 1 Blurry RGB»): la lentitud depende del nivel al que se va, no de si sube o baja. Los saltos
//    a negro, blanco o un primario puro son rápidos (de negro a blanco ~113 ns, de blanco a negro ~90 ns, salir del gris
//    87-120 ns; 10-90 %) y los que terminan en un nivel intermedio, lentos (de negro a gris 335-382 ns, de blanco a gris
//    277-337 ns; Covell: de negro a gris medio, «unos 0.6 µs» hasta asentarse). Primer orden por canal con la constante
//    del nivel de destino d: τ(d) = τ rápida + (τ lenta - τ rápida) · 4d(1 - d) (máxima en el gris medio: la forma
//    de esa curva entre los extremos es supuesta). dacR = coeficiente rápido (100 ns), dacF = lento (330 ns).
//    Un hilo por línea, porque cada muestra depende de la anterior. Antes: 100 ns de subida y 250 de bajada fijos.
[numthreads(64, 1, 1)] void csDac(uint3 id : SV_DispatchThreadID) {
    uint y = id.x; if (y >= H) return;
    float3 o = consolePix(0, y);
    for (uint k = 0; k < N; k++) {
        float3 c = consolePix(k, y);
        o += (c - o) * lerp(float3(dacR, dacR, dacR), float3(dacF, dacF, dacF), saturate(4 * c * (1 - c)));
        dstT[uint2(k, y)] = float4(o, 0);
    }
}
// 1) El sistema genera la señal: varias muestras por píxel
[numthreads(64, 1, 1)] void csEncode(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float3 c = dac != 0 ? srcT.Load(int3(k, y, 0)).rgb : consolePix(k, y);
    if (cable == 3) { dstT[uint2(k, y)] = float4(cgaSignal(c, k), 0, 0, 0); return; }
    if (nes) {
        float4 q;
        if (cable == 0) q = float4(nesSig(c, phaseAt(k, y) / TAU), 0, 0, 0);
        else { float3 yuv = nesYUV(c); q = cable == 1 ? float4(yuv, 0) : float4(yuvToRgb(yuv), 0); }
        dstT[uint2(k, y)] = q; return;
    }
    float Yv = dot(c, float3(0.299, 0.587, 0.114));
    float U = 0.492 * (c.b - Yv), V = 0.877 * (c.r - Yv);
    float4 o;
    if (cable == 0) {
        float ph = phaseAt(k, y), Cm = U * sin(ph) + V * cos(ph);
        // con filtro del codificador, el brillo y el color salen por separado y se mezclan en la pasada siguiente
        o = rP > 0 ? float4(Yv, Cm, 0, 0) : float4(Yv + Cm, 0, 0, 0);
    }
    else if (cable == 1) o = float4(Yv, U, V, 0);
    else o = float4(c, 0);
    dstT[uint2(k, y)] = o;
}
// 1b) Codificador de la consola: el brillo pasa por su filtro (respuesta causal del circuito) y se suma al color
[numthreads(64, 1, 1)] void csPreY(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float a = 0;
    for (int j = 0; j <= rP; j++) a += KP(j) * srcT.Load(int3(max((int)k - j, 0), y, 0)).x;
    dstT[uint2(k, y)] = float4(a + srcT.Load(int3(k, y, 0)).y, 0, 0, 0);
}
// 1c) RF: la consola entra por la antena. El canal de TV limita el video a 4.2 MHz (entrada del modulador y
//     filtro de frecuencia intermedia de la tele, con la trampa del sonido a 4.5 MHz), y al video se le suma
//     ruido blanco del receptor: la "nieve". Se genera nuevo en cada cuadro y pasa por el mismo filtro del canal.
//     rfN = ruido por muestra, ya escalado para que tras el filtro quede el ruido eficaz de la S/N elegida.
uint pcgH(uint v) { uint st = v * 747796405u + 2891336453u; uint w = ((st >> ((st >> 28u) + 4u)) ^ st) * 277803737u; return (w >> 22u) ^ w; }
float gaussN(uint k, uint y) {
    uint ha = pcgH(k + pcgH(y + pcgH(rfSeed))), hb = pcgH(ha ^ 0x9e3779b9u);
    float u1 = ((float)(ha >> 8) + 0.5) / 16777216.0, u2 = (float)(hb >> 8) / 16777216.0;
    return sqrt(-2.0 * log(u1)) * cos(TAU * u2);
}
// primero la nieve, una muestra por punto (antes se recalculaba en cada toma del filtro: 255 veces más trabajo)
[numthreads(64, 1, 1)] void csRfNoise(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    dstT[uint2(k, y)] = float4(srcT.Load(int3(k, y, 0)).x + rfN * gaussN(k + 4096, y), 0, 0, 0);
}
// después el canal (señal y nieve juntas)
[numthreads(64, 1, 1)] void csRf(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float acc = 0;
    for (int j = -rR; j <= rR; j++) { int t = clamp((int)k + j, 0, (int)N - 1); acc += KR(j + rR) * srcT.Load(int3(t, y, 0)).x; }
    dstT[uint2(k, y)] = float4(acc, 0, 0, 0);
}
// 2) El televisor separa brillo y color. Filtro de muesca: un paso de banda centrado en la
//    subportadora saca el color y el brillo es lo que queda (pierde solo esa franja de detalle).
//    Filtro peine: el color se toma de la diferencia con la línea anterior del mismo campo, donde
//    la fase del color está invertida (NTSC estándar), y el brillo conserva casi todo su detalle.
[numthreads(64, 1, 1)] void csSeparate(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float4 s0 = srcT.Load(int3(k, y, 0));
    if (cable != 0 && cable != 3) { dstT[uint2(k, y)] = s0; return; }
    int yp = (int)y - (ilace > 0.5 ? 2 : 1), yn = (int)y + (ilace > 0.5 ? 2 : 1);
    bool useComb = comb > 0.5 && yp >= 0;
    // peine de 3 líneas (teles de los 2000): la línea de arriba y la de abajo, C = (2·actual − arriba − abajo) / 4.
    // Con la fase invertida en cada línea separa del todo; si avanza φ por línea (SNES, NES) deja (1 + cos φ) / 2 del
    // color en el brillo: con φ = 1/3 de ciclo, una cuarta parte (el de 2 líneas deja la mitad).
    bool comb3 = useComb && comb > 1.5 && yn < (int)H;
    // Como en los receptores: el color se toma con un paso de banda de 2 a 4 MHz, y al brillo se le quita
    // solo una franja estrecha alrededor de la subportadora (trampa). Lo que la trampa deja pasar de las
    // bandas laterales del color queda en el brillo: son los puntos del dot crawl en los bordes.
    // peine adaptable (compilación 127): la parte fraccionaria de comb lo enciende
    bool adapt = useComb && frac(comb) > 0.1;
    float C = 0, Cr = 0, T = 0;
    for (int j = -rT; j <= rT; j++) {
        int t = clamp((int)k + j, 0, (int)N - 1);
        float v = srcT.Load(int3(t, y, 0)).x, vr = v;
        if (comb3) v = 0.25 * (2 * v - srcT.Load(int3(t, yp, 0)).x - srcT.Load(int3(t, yn, 0)).x);
        else if (useComb) v = 0.5 * (v - srcT.Load(int3(t, yp, 0)).x);
        C += KF(j + rT) * v; Cr += KF(j + rT) * vr;
    }
    if (!useComb || adapt) for (int j2 = -rTr; j2 <= rTr; j2++) { int t = clamp((int)k + j2, 0, (int)N - 1); T += KT(j2 + rTr) * srcT.Load(int3(t, y, 0)).x; }
    float ph = phaseAt(k, y);
    // con el peine, la ráfaga de color de referencia pasa por el mismo filtro: la tele se engancha a ella,
    // así que el tono se conserva (q0 = giro, q1 = ganancia inversa); el brillo queda con el residuo real
    float rot = (useComb && !comb3 ? q0 : 0) + (nes ? NESROT : 0), gn = (comb3 ? q2 : (useComb ? q1 : 1)) * (nes ? NESACC : 1);
    float Yc = s0.x - (useComb ? C : T);
    float2 uv = 2 * C * gn * float2(sin(ph + rot), cos(ph + rot));
    if (adapt) {
        // Lógica de la patente de Raytheon (US 5,663,771): el color del peine es "legal" si no supera al de un simple
        // paso de banda ni en amplitud ni en fase; si no, se usa el paso de banda (con la muesca en el brillo), con un
        // fundido entre los dos. Amplitud y fase se estiman demodulando ~2 ciclos de subportadora (ventana de Hann).
        // Los umbrales (25 % de exceso, 60° de desfase) no están en la patente: son estimados.
        int W = clamp((int)ceil(spc), 2, 12);
        float2 zc = 0, zb = 0, se = 0; float ws = 0, sx = 0, sxc = 0;
        for (int j3 = -W; j3 <= W; j3++) {
            int t = clamp((int)k + j3, 0, (int)N - 1);
            float w = 0.5 + 0.5 * cos(3.14159265 * j3 / (W + 1)), p = phaseAt(t, y);
            float x = srcT.Load(int3(t, y, 0)).x, xc;
            if (comb3) xc = 0.25 * (2 * x - srcT.Load(int3(t, yp, 0)).x - srcT.Load(int3(t, yn, 0)).x);
            else xc = 0.5 * (x - srcT.Load(int3(t, yp, 0)).x);
            float2 e = float2(cos(p), -sin(p));
            zb += w * x * e; zc += w * xc * e; ws += w; se += w * e; sx += w * x; sxc += w * xc;
        }
        // quitar el brillo medio de la ventana (si no, se cuela en la estimación del color)
        zb -= sx / ws * se; zc -= sxc / ws * se;
        // deshacer la ganancia compleja del peine para comparar con el paso de banda
        if (comb3) zc *= q2;
        else zc = q1 * float2(zc.x * cos(q0) + zc.y * sin(q0), -zc.x * sin(q0) + zc.y * cos(q0));
        float mb = length(zb), mc = length(zc), kk = 1;
        if (max(mb, mc) > 0.02 * ws) {
            float r = mc / max(mb, 1e-6), cd = dot(zc, zb) / max(mb * mc, 1e-9);
            kk = saturate((1.25 - r) * 4) * saturate((cd - 0.5) * 2);
        }
        float rb = nes ? NESROT : 0, gb = nes ? NESACC : 1;
        float2 uvb = 2 * Cr * gb * float2(sin(ph + rb), cos(ph + rb));
        Yc = lerp(s0.x - T, Yc, kk); uv = lerp(uvb, uv, kk);
    }
    dstT[uint2(k, y)] = float4(Yc, uv, 0);
}
