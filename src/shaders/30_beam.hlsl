// 4) Haz: cada punto se reparte con una gaussiana que se ensancha con su propia luz
//    (más corriente en el cañón = punto más grande); conserva la energía de cada punto.
//    Modulación de velocidad (SVM, teles de los 90): una bobina auxiliar en el cuello del tubo, alimentada con
//    la derivada del brillo, corre el haz hacia un lado en cada borde. El punto se frena en la parte clara del
//    borde y se acelera en la oscura: lo claro se estrecha y gana brillo, y el borde se ve más definido.
//    Desplazamiento máximo (con limitador) svm, en muestras; svmT = tiempo de subida del brillo, en muestras.
//    El circuito de la bobina no toma el brillo tal cual: antes del derivador lleva una segunda trampa centrada
//    en la subportadora, de unos -6 dB (patente de Philips US 5,619,279: el residuo del color que deja el
//    separador desviaría el haz en cada punto). Aquí: Y - 0.5 × (paso de banda de la trampa).
Texture2D<float4> dispT : register(t5);
// Tamaño del punto según la corriente (la luz de cada cañón): la corriente que cabe en un punto crece con la
// potencia 8/3 de su tamaño (carga espacial; Morrell, RCA 1974), así que el tamaño crece con la potencia 3/8.
// Con poca corriente no se achica más allá de un 35 % del tamaño en blanco (aberraciones de la lente; además
// los fabricantes evitaban el punto muy chico por el moiré con la máscara y las líneas). 1 = blanco.
float3 spotGrow(float3 L, float mn) { return max(pow(clamp(L, 0, 1.5), 0.375), mn); }   // mn: tamaño mínimo (ajuste, 0.35 por defecto)
float lumaSig(float3 L) { return dot(pow(max(L, 0), 1.0 / gam), float3(0.299, 0.587, 0.114)); }
float svmLuma(int t, uint y) {
    float B = 0;
    for (int j = -rTr; j <= rTr; j++) B += KT(j + rTr) * lumaSig(srcT.Load(int3(clamp(t + j, 0, (int)N - 1), y, 0)).rgb);
    return lumaSig(srcT.Load(int3(clamp(t, 0, (int)N - 1), y, 0)).rgb) - 0.5 * B;
}
// desplazamiento del haz en cada muestra: derivada (sobre el tiempo de subida), con limitador
[numthreads(64, 1, 1)] void csSvm(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    int h = max(1, (int)round(svmT * 0.5));
    float d = (svmLuma((int)k + h, y) - svmLuma((int)k - h, y)) / (2.0 * h) * svmT;
    dstT[uint2(k, y)] = float4(svm * clamp(d, -1.0, 1.0), 0, 0, 0);
}
float svmShift(int t, uint y) { return dispT.Load(int3(t, y, 0)).x; }
[numthreads(64, 1, 1)] void csBeam(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float3 a = 0;
    int D = svm > 0 ? (int)ceil(svm) : 0;
    for (int j = -rF - D; j <= rF + D; j++) {
        int t = clamp((int)k + j, 0, (int)N - 1);
        float3 L = srcT.Load(int3(t, y, 0)).rgb;
        float3 s = pr1 > 0.5 ? max(sig0 * spotGrow(L, bloom), 0.6) : max(sig0 * (1 + bloom * min(L, 1.5)), 0.6);
        float dx = (float)j;
        if (D > 0) dx += svmShift(t, y);                         // cada punto cae donde lo dejó el haz desviado
        a += L * exp(-dx * dx / (2 * s * s)) / (2.5066283 * s);
    }
    dstT[uint2(k, y)] = float4(a, 1);
}

// Limitador de corriente (ABL): la tele mide la corriente media del haz y, si pasa del límite, baja el contraste.
// Corriente de cada cañón ~ su luz; la media de los tres, con el blanco = 1. Límite típico 1.4 mA de corriente
// media (patente de Thomson US 5,313,294) con unos 4 mA en el blanco (corriente de pico de una tele) y el 75 %
// del tiempo con imagen (el resto es retorno): a partir de una luz media del 47 % el limitador actúa.
RWStructuredBuffer<float> ablRW : register(u1);
[numthreads(64, 1, 1)] void csAblRows(uint3 id : SV_DispatchThreadID) {
    uint y = id.x; if (y >= H) return;
    float a = 0;
    for (uint k = 0; k < N; k++) { float3 L = max(srcT.Load(int3(k, y, 0)).rgb, 0); a += (L.r + L.g + L.b) / 3; }
    ablRW[4 + y] = a / N;
}
[numthreads(1, 1, 1)] void csAbl(uint3 id : SV_DispatchThreadID) {
    float a = 0; for (uint y = 0; y < H; y++) a += ablRW[4 + y]; a /= max(H, 1);
    float tgt = min(1.0, pr2 / max(a, 1e-4));
    ablRW[0] = lerp(ablRW[0], tgt, pr3);   // filtro del circuito: no reacciona de golpe
    ablRW[1] = a;
}

// Halación: la luz del fósforo que entra en el vidrio con más de 41° (ángulo crítico, n = 1.52) se refleja
// entera en la cara de afuera y vuelve a la pantalla en un anillo; el fósforo la devuelve hacia adelante.
// Se calcula sobre una copia reducida de la imagen (80 × 60) con el perfil físico del anillo.
cbuffer HL : register(b3) { float4 kH[160]; int rH; int hW; int hH; float hP; };
#define KH(i) kH[(i) >> 2][(i) & 3]
RWTexture2D<float4> haloRW : register(u2);
Texture2D<float4> haloSrc : register(t9);
[numthreads(8, 8, 1)] void csHaloDown(uint3 id : SV_DispatchThreadID) {
    if ((int)id.x >= hW || (int)id.y >= hH) return;
    uint x0 = id.x * N / hW, x1 = max((id.x + 1) * N / hW, x0 + 1), y0 = id.y * H / hH, y1 = max((id.y + 1) * H / hH, y0 + 1);
    uint sx = max((x1 - x0) / 16, 1u);    // basta con unas 16 columnas por celda (la celda mide varios píxeles)
    float3 a = 0; float n = 0;
    for (uint y = y0; y < y1; y++) for (uint x = x0; x < x1; x += sx) { a += max(srcT.Load(int3(x, y, 0)).rgb, 0); n += 1; }
    haloRW[id.xy] = float4(a / max(n, 1), 1);
}
[numthreads(8, 8, 1)] void csHalo(uint3 id : SV_DispatchThreadID) {
    if ((int)id.x >= hW || (int)id.y >= hH) return;
    float3 a = 0; int w = 2 * rH + 1;
    for (int j = -rH; j <= rH; j++) for (int i = -rH; i <= rH; i++) {
        int x = (int)id.x + i, y = (int)id.y + j;
        if (x < 0 || y < 0 || x >= hW || y >= hH) continue;           // fuera de la imagen el vidrio está oscuro
        a += KH((j + rH) * w + (i + rH)) * haloSrc.Load(int3(x, y, 0)).rgb;
    }
    haloRW[id.xy] = float4(a, 1);
}


// Cola larga del fósforo. Los sulfuros de zinc del verde (ZnS:Cu,Al) y del azul (ZnS:Ag) no se apagan del todo en un
// cuadro: Sony midió, tras cortar la excitación, 0.95 % y 0.6 % del brillo en el verde y 0.9 % y 0.5 % en el azul a
// los 8 y 16 ms; el rojo (Y2O2S:Eu) llega a 0 (patente US 5,825,124, tablas 1 a 3). Pasados los 16 ms no hay medición:
// SUPUESTO, la cola sigue la ley de potencia que pasa por esos dos puntos, t^-0.66 en el verde y t^-0.85 en el azul,
// aproximada con cuatro exponenciales (15, 60, 240 y 800 ms) y que se acaba hacia 1.5 s.
// Cada término i es un filtro de primer orden: y_i += (a_i·L - y_i)(1 - d_i) por cuadro. Lo que se ve es
// L·(1 - Σa_i) + Σy_i: con una imagen fija queda L (la luz total no cambia) y al apagarse algo queda Σa_i·d_i^k.
// Fósforos de 1953 (RCA CT-100, compilación 132; tlP1 = 1): el rojo de fosfato de zinc y el verde de willemita caen
// en exponencial al 10 % en 28 y 25 ms (RCA, TPM-1508A, 1961), casi dos campos; el azul ZnS:Ag en 22 µs, sin cola.
// Entonces el segundo juego lleva el rojo en vez del azul, cada uno con un solo término de amplitud 1: el filtro
// y += (L - y)(1 - d) por cuadro es la luz de una caída exponencial integrada en cada campo.
cbuffer TL : register(b8) { float4 tlAg, tlAb, tlDg, tlDb; float tlRst, tlP1, tlP2, tlP3; };
Texture2D<float4> tlInG : register(t13);
Texture2D<float4> tlInB : register(t14);
RWTexture2D<float4> tlOutG : register(u3);
RWTexture2D<float4> tlOutB : register(u4);
[numthreads(64, 1, 1)] void csTail(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float4 c = srcT.Load(int3(k, y, 0)); float3 L = max(c.rgb, 0);
    float4 g = tlRst > 0.5 ? tlAg * L.g : tlInG.Load(int3(k, y, 0));
    bool red = tlP1 > 0.5; float Lb = red ? L.r : L.b;
    float4 b = tlRst > 0.5 ? tlAb * Lb : tlInB.Load(int3(k, y, 0));
    g = g * tlDg + tlAg * L.g * (1 - tlDg);
    b = b * tlDb + tlAb * Lb * (1 - tlDb);
    tlOutG[uint2(k, y)] = g; tlOutB[uint2(k, y)] = b;
    float sb = (red ? c.r : c.b) * (1 - dot(tlAb, 1)) + dot(b, 1);
    dstT[uint2(k, y)] = float4(red ? sb : c.r, c.g * (1 - dot(tlAg, 1)) + dot(g, 1), red ? c.b : sb, c.a);
}

// Ventana de Windows por la tele (compilación 120). La ventana capturada se lleva a lo que recibía una tele NTSC de un
// reproductor de DVD: 704 muestras activas por línea a 13.5 MHz (la frecuencia de muestreo de video estándar, imagen
// 4:3) y 480 líneas. Cada muestra promedia el área de la ventana que le cae, como un escalador; si la ventana no es
// 4:3 quedan franjas negras arriba y abajo, o a los lados, como un DVD en una tele 4:3.
cbuffer CAP : register(b9) { float4 capSrc; float4 capDst; };   // fuente x0, y0, ancho, alto (píxeles); destino igual
Texture2D<float4> capIn : register(t15);
RWTexture2D<float4> capOut : register(u5);
[numthreads(8, 8, 1)] void csCapScale(uint3 id : SV_DispatchThreadID) {
    if (id.x >= 704 || id.y >= 480) return;
    float2 p = float2(id.xy) - capDst.xy;
    if (p.x < 0 || p.y < 0 || p.x >= capDst.z || p.y >= capDst.w) { capOut[id.xy] = float4(0, 0, 0, 1); return; }
    float2 sc = capSrc.zw / capDst.zw;                  // píxeles de la ventana por muestra
    float2 a = capSrc.xy + p * sc, b = a + sc;
    int2 i0 = (int2)floor(a), i1 = (int2)ceil(b) - 1;
    float3 s = 0; float ws = 0;
    for (int y = i0.y; y <= i1.y; y++) {
        float wy = min(b.y, y + 1.0) - max(a.y, (float)y);
        for (int x = i0.x; x <= i1.x; x++) {
            float w = wy * (min(b.x, x + 1.0) - max(a.x, (float)x));
            s += capIn.Load(int3(x, y, 0)).rgb * w; ws += w;
        }
    }
    capOut[id.xy] = float4(s / max(ws, 1e-6), 1);
}
