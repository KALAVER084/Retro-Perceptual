// Salida HDR (experimental): hd.x = esta salida es scRGB (luz lineal, 1.0 = 80 nits); hd.y = nits del blanco / 80;
// hd.z = cuánto más que el blanco da el monitor (pico / blanco, al menos 1). En SDR, hd = (0, 1, 1, 0).
cbuffer HD : register(b6) { float4 hd; };
float3 srgbToLin(float3 s) { return s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4); }
float3 toSrgb(float3 c) { c = saturate(c); return c <= 0.0031308 ? 12.92 * c : 1.055 * pow(c, 1.0 / 2.4) - 0.055; }
float3 hdrOut(float3 lin) { return min(max(lin, 0), hd.z) * hd.y; }
float hdrHead() { return hd.x > 0.5 ? hd.z : 1.0; }
cbuffer P : register(b0) {
    uint W, H, N, cable;
    float spc, lineStep, framePhase, gam;
    int rY, rC, rF, rT;
    float ilace; uint spp; float bloom; float sig0;
    float comb; float q0, q1, q2;
    float4 kY[64]; float4 kC[64]; float4 kF[64];
    float4 cgaP[16]; float4 cgaK; float4 cgaM;
    float4 kT[64]; int rTr, ssX, nes; float svm;
    float svmT, pr1, pr2, pr3;
    float4 dm0, dm1;        // matriz del decodificador de color de la tele
    float4 kP[64]; int rP, dac; float dacR, dacF;   // filtro del brillo del codificador; bordes del DAC de la consola
    float4 kR[64]; float rfN; uint rfSeed; int rR, rfOn;   // RF: banda del canal y nieve
    float tintC, tintS, tp1, tp2;                          // perilla de tinte: coseno y seno del giro; contraste y brillo
    float4 kQ[64]; int rQ, iq; float iqC, iqS;             // demodulador I/Q (RCA CT-100): filtro de Q; eje de I
};
#define KQ(i) kQ[(i) >> 2][(i) & 3]
#define KR(i) kR[(i) >> 2][(i) & 3]
#define KP(i) kP[(i) >> 2][(i) & 3]
#define KY(i) kY[(i) >> 2][(i) & 3]
#define KC(i) kC[(i) >> 2][(i) & 3]
#define KF(i) kF[(i) >> 2][(i) & 3]
#define KT(i) kT[(i) >> 2][(i) & 3]
Texture2D<float4> inTex : register(t0);
Texture2D<float4> srcT : register(t1);
RWTexture2D<float4> dstT : register(u0);
static const float TAU = 6.28318530718;
// fase de la subportadora: 1/3 de ciclo por línea; en entrelazado, cada fila pertenece a un campo
// entrelazado: el segundo campo (filas impares) va 263 líneas después del primero (compilación 135; antes +1)
float phaseAt(uint k, uint y) { float ln = (float)(ilace > 0.5 ? (y >> 1) : y); float f2 = ilace > 0.5 ? (float)(y & 1) * (ilace > 1.5 ? lineStep : frac(263.0 * lineStep)) : 0;   /* ilace 2: reptación de antes (+1 línea) */ return TAU * (k / spc + ln * lineStep + f2 + framePhase); }

// Tarjeta CGA: la señal compuesta sale de los 16 colores RGBI. Cada color tiene un nivel fijo y una
// onda cuadrada a la frecuencia del color, con una fase distinta por color (modelo medido por reenigne).
// Con el blanco y negro a 640 puntos, el propio patrón de píxeles forma esa onda: de ahí los colores de artefacto.
static const float3 CGAPAL[16] = { float3(0,0,0), float3(0,0,.667), float3(0,.667,0), float3(0,.667,.667), float3(.667,0,0), float3(.667,0,.667), float3(.667,.333,0), float3(.667,.667,.667),
    float3(.333,.333,.333), float3(.333,.333,1), float3(.333,1,.333), float3(.333,1,1), float3(1,.333,.333), float3(1,.333,1), float3(1,1,.333), float3(1,1,1) };
float cgaSignal(float3 c, uint k) {
    uint best = 0; float bd = 1e9;
    for (uint i = 0; i < 16; i++) { float3 d = c - CGAPAL[i]; float e = dot(d, d); if (e < bd) { bd = e; best = i; } }
    float4 p = cgaP[best];
    float t = k / spc - 0.125, x = p.y + t;      // t en ciclos de color; el centro de cada medio punto cae en t = n/4
    float ch = p.z < 0.5 ? 0 : (p.z > 1.5 ? 1 : cgaK.x + cgaK.y * sin(x * TAU) + cgaK.z * cos(x * TAU) + cgaK.w * sin(2 * x * TAU));
    return ch * cgaM.x + p.x;
}

// NES: el chip de video (2C02) no tiene RGB. Cada píxel es un número de color (tono 0-15, nivel 0-3 y los
// tres bits de énfasis) y la señal sale directamente como una onda cuadrada entre dos voltajes, con 12
// pasos de reloj por ciclo de color y la fase según el tono. Voltajes medidos (wiki de nesdev), ya
// normalizados con el negro en 0.312 V y el blanco en 1.100 V; los 4 últimos, con énfasis (atenuados).
static const float NLO[8] = { -0.107, 0.000, 0.305, 0.721, -0.152, -0.071, 0.173, 0.508 };
static const float NHI[8] = { 0.386, 0.670, 1.000, 1.000, 0.239, 0.462, 0.741, 0.741 };
// la ráfaga de color de la NES es el tono 8; la tele se engancha a ella (75° respecto a nuestra referencia)
static const float NESROT = 1.30899694;
// Control automático de color (ACC) de la tele: ajusta la ganancia del color para que la ráfaga, ya
// filtrada (solo su fundamental), mida 40 IRE. La ráfaga de la NES es una onda cuadrada de 0.148 a
// 0.524 V; su fundamental mide 0.376 V × 4/π = 0.479 V p-p, o 0.608 en nuestras unidades (negro 0.312 V,
// blanco 1.100 V). La normal equivale a 40/92.5 = 0.432, así que la tele baja el color de la NES a 0.712.
static const float NESACC = 0.712;
bool nesOn(float u) { return frac(u) < 0.5; }
float nesSig(float3 c, float x) {       // x: fase en ciclos de color; cada muestra cae en el centro de un paso de reloj
    int hue = (int)round(c.r * 15), lvl = (int)round(c.g * 3), em = (int)round(c.b * 7);
    if (hue >= 14) lvl = 1;             // los tonos 14 y 15 salen siempre al nivel del negro
    float u = x + 1.0 / 24.0;
    bool hi = hue == 0 ? true : (hue >= 13 ? false : nesOn(u + hue / 12.0));
    // énfasis: atenúa la señal durante la mitad del ciclo que corresponde al rojo, al verde o al azul
    bool att = hue < 14 && (((em & 1) && nesOn(u)) || ((em & 2) && nesOn(u + 4.0 / 12.0)) || ((em & 4) && nesOn(u + 8.0 / 12.0)));
    int i = lvl + (att ? 4 : 0);
    return hi ? NHI[i] : NLO[i];
}
// lo que decodifica una tele ideal de un color de la NES (para S-Video, RGB y los píxeles crudos)
float3 nesYUV(float3 c) {
    float Yv = 0, U = 0, V = 0;
    for (int k = 0; k < 12; k++) {
        float x = k / 12.0, s = nesSig(c, x), ph = TAU * x + NESROT;
        Yv += s; U += 2 * s * sin(ph); V += 2 * s * cos(ph);
    }
    return float3(Yv, U * NESACC, V * NESACC) / 12.0;
}
float3 yuvToRgb(float3 q) { return float3(q.x + 1.140 * q.z, q.x - 0.395 * q.y - 0.581 * q.z, q.x + 2.032 * q.y); }

float3 consolePix(uint k, uint y) {
    float3 c;
    if (ssX > 1) {
        // tele nativa con la consola a X×: la consola promedia cada bloque X×X de subpíxeles en un píxel
        // nativo antes de sacarlo por el cable (supermuestreo); lo 2D queda igual y los bordes 3D, suaves
        uint px = k / spp; c = 0;
        for (int j = 0; j < ssX; j++) for (int i = 0; i < ssX; i++) c += inTex.Load(int3(px * ssX + i, y * ssX + j, 0)).rgb;
        c /= (float)(ssX * ssX);
    } else c = inTex.Load(int3(k / spp, y, 0)).rgb;
    return c;
}
