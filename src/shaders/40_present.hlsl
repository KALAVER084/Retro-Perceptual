// 5) Lectura final por el monitor: perfil vertical del punto medido (de ahí salen las líneas de barrido); sin máscara
cbuffer F : register(b1) {
    float4 rect;            // x0, y0, ancho, alto en píxeles del monitor
    float fW, fH, fN, sigV;
    float texW, texH, raw, rotQ;           // rotQ: monitor girado (×90° contra el reloj), juegos de arcade verticales
    float beamBack, grille, beamK, beamSub;    // barrido (compilación 149): fin del intervalo del haz; rejilla de fósforo (1 = sí); refrescos por cuadro (no tiene que ser entero); inicio del intervalo
    float gainB, prevOk, dimB, ssF;
    float4 cm0, cm1, cm2;                  // matriz de color del tubo (filas)
    float ovs, nesF, spotV, vScale;        // sobrebarrido; NES (colores en crudo); punto del haz en alto (filas) y 1/filas por línea
    float eyeOn, ep1, ep2, ep3;            // 1 = la salida es luz lineal para el desenfoque del ojo (pasa después)
    float4 sm0, sm1, sm2;                  // cámara lenta: (activa, tiempo, línea, parte activa) (inicio horiz., primera línea, campo, entrelazado) (rojo, verde, azul, ayuda)
    float4 sm3;                            // cámara lenta: (exposición en µs de tele, ganancia, libre, libre)
    float4 gr;                             // rejilla: (terna en píxeles, paso vertical de las ranuras en píxeles, puente / paso, normalización)
    float4 gr2;                            // rejilla: (ganancia del píxel más cubierto, 1 = lupa, tamaño mínimo del punto, ancho de los hilos amortiguadores en px)
    float4 bcC, bcP;                       // reloj propio, cuenta de exposición (compilación 159): (inicio, fin del intervalo repetido, veces, activa) para el cuadro actual y el anterior
};
Texture2D<float4> beamT : register(t2);
// Cuenta de exposición: qué parte de la luz de cada fila (que dura L cuadros desde que pasa el haz) cayó en el intervalo
// repetido c.xy, contado desde el inicio del cuadro que compensa (los cuadros 1 a 3 anteriores); c.z = veces repetido
float3 expoComp(float y, float3 L, float4 c) {
    float3 d = 0;
    [unroll] for (int n = 1; n <= 3; n++) { float s0 = y - n; d += max(0, min(s0 + L, c.y) - max(s0, c.x)); }
    return saturate(1 - c.z * d / max(L, 1e-4));
}
Texture2D<float4> rawT : register(t3);
Texture2D<float4> prevT : register(t4);
StructuredBuffer<float> ablB : register(t7);
Texture2D<float4> haloT : register(t8);
SamplerState lin : register(s0);
float4 vsMain(uint i : SV_VertexID) : SV_Position {
    float2 p = float2((i << 1) & 2, i & 2);
    return float4(p * float2(2, -2) + float2(-1, 1), 0, 1);
}
// Lectura vertical. Sin líneas: mezcla gaussiana normalizada entre líneas (sin huecos).
// Con líneas (solo 240p): cada línea es un trazo del haz con perfil gaussiano que conserva la energía
// y se ensancha con su propio brillo, así que las zonas claras tapan los huecos y las oscuras los dejan ver.
float3 vertical(Texture2D<float4> t, float u, float ty) {
    float3 acc = 0; float ws = 0;
    if (spotV > 0) {
        // Tele: cada línea es un trazo del haz con perfil gaussiano del alto del punto, que conserva la energía.
        // En lo claro el punto crece y tapa los huecos entre líneas; en lo oscuro se achica y se ven.
        // Monitor VGA en un modo de 200/240 líneas (vScale = 2): cada fila se dibuja en dos líneas, a ±1/4 de fila,
        // cada una con la mitad de la energía de la fila
        int r = (int)ceil(spotV * 1.17 * 3.5) + 1;
        bool dbl = vScale > 1.5;
        for (int j = (int)floor(ty) - r; j <= (int)ceil(ty) + r; j++) {
            int jj = clamp(j, 0, (int)fH - 1); float d = j - ty;
            float3 L = t.SampleLevel(lin, float2(u, (jj + 0.5) / texH), 0).rgb;
            float3 s = spotV * spotGrow(L, gr2.z), w3;
            if (dbl) {
                float da = d - 0.25, db = d + 0.25;
                w3 = 0.5 * (exp(-da * da / (2 * s * s)) + exp(-db * db / (2 * s * s))) / (2.5066283 * s);
            } else w3 = exp(-d * d / (2 * s * s)) / (2.5066283 * s) * vScale;
            acc += L * w3;
        }
        return acc;
    }
    int r = (int)ceil(sigV * 3.5);
    for (int j = (int)floor(ty) - r; j <= (int)ceil(ty) + r; j++) {
        int jj = clamp(j, 0, (int)fH - 1); float d = j - ty;
        float w = exp(-d * d / (2 * sigV * sigV));
        acc += w * t.SampleLevel(lin, float2(u, (jj + 0.5) / texH), 0).rgb; ws += w;
    }
    return acc / ws;
}
// Cámara lenta del haz. Apagado de cada fósforo del P22 tras el paso del haz (e en µs, 1 al pasar):
// rojo Y2O2S:Eu exponencial, 10 % a los 850 µs; verde ZnS:Cu,Al,Au y azul ZnS:Ag, caída rápida al 10 % (35 µs y
// 0.2 µs) y luego una cola larga (forma hiperbólica de los sulfuros de zinc)
// Con los fósforos de 1953 (RCA CT-100) el verde de willemita es exponencial: va con la constante en negativo (sm2.y < 0).
float3 phosDecay(float e) {
    float g = 1 + e / abs(sm2.y), b = 1 + e / sm2.z;
    return float3(exp(-e / sm2.x), sm2.y < 0 ? exp(e / sm2.y) : 1 / (g * g), 1 / (b * b));
}
// Fracción de la luz de un paso del haz que cada fósforo ya emitió e µs después (0 al pasar, 1 al final del período P).
// Integral de phosDecay, normalizada: cada fósforo entrega en total la luz del cuadro normal, aunque la reparta en
// tiempos muy distintos (el azul en una fracción de µs, el rojo en más de un milisegundo).
float3 phosCum(float e, float P) {
    float3 t = sm2.xyz; bool ge = t.y < 0; float ty = abs(t.y);
    float3 c = float3(1 - exp(-e / t.x), ge ? 1 - exp(-e / ty) : 1 - 1 / (1 + e / ty), 1 - 1 / (1 + e / t.z));
    float3 n = float3(1 - exp(-P / t.x), ge ? 1 - exp(-P / ty) : 1 - 1 / (1 + P / ty), 1 - 1 / (1 + P / t.z));
    return c / n;
}
// Cámara de alta velocidad: luz emitida en la ventana de exposición que termina ahora (de e - D a e). Sumando las
// ventanas de todo un período sale exactamente el cuadro normal.
float3 phosWindow(float e, float D, float P) {
    D = min(D, P);
    return e >= D ? phosCum(e, P) - phosCum(e - D, P) : phosCum(e, P) + 1 - phosCum(e - D + P, P);
}
// Peso vertical de una línea del haz (perfil gaussiano del punto, que crece con el brillo L); q: media línea en VGA
float3 spotW(float3 L, float d, int q, bool dbl) {
    float3 sg = spotV * spotGrow(L, gr2.z);
    if (dbl) { float dd = d + (q ? 0.25 : -0.25); return exp(-dd * dd / (2 * sg * sg)) / (2.5066283 * sg) * 0.5; }
    return exp(-d * d / (2 * sg * sg)) / (2.5066283 * sg) * vScale;
}
// La cámara lenta avanza la consola: al terminar cada barrido entra el cuadro siguiente. Donde el haz ya pasó en este
// período brilla el cuadro actual (beamT); donde todavía no llega, la cola del paso anterior, que era del cuadro
// anterior (prevT). Con la exposición de un período entero, cerca del haz se mezclan los dos, como en una foto.
float3 slowVertical(float u, float x, float ty) {
    float3 acc = 0; float ws = 0;
    float per = sm1.w > 0.5 ? 2 * sm1.z : sm1.z;                 // período del barrido: un campo, o dos si es entrelazado
    float D = min(sm3.x, per);                                   // exposición
    int r = spotV > 0 ? (int)ceil(spotV * 1.17 * 3.5) + 1 : (int)ceil(sigV * 3.5);
    bool dbl = spotV > 0 && vScale > 1.5;                         // monitor VGA en 200/240 líneas: dos líneas por fila
    for (int j = (int)floor(ty) - r; j <= (int)ceil(ty) + r; j++) {
        int jj = clamp(j, 0, (int)fH - 1); float d = j - ty;
        float3 Lc = beamT.SampleLevel(lin, float2(u, (jj + 0.5) / texH), 0).rgb;
        float3 Lp = prevOk > 0.5 ? prevT.SampleLevel(lin, float2(u, (jj + 0.5) / texH), 0).rgb : Lc;
        for (int q = 0; q < (dbl ? 2 : 1); q++) {
            float pl = dbl ? 2 * jj + q : jj, fo = 0;               // número de línea física en el cuadro
            if (sm1.w > 0.5) { fo = (jj & 1) * sm1.z; pl = jj >> 1; }  // entrelazado: primero las líneas pares, luego las impares
            float tp = fo + (sm1.y + pl) * sm0.z + sm1.x + x * sm0.w;    // momento en que el haz pasa por este punto
            float e = sm0.y - tp; bool drawn = e >= 0; if (e < 0) e += per;
            // luz de la ventana: A, del último paso del haz; B, del paso anterior
            float3 A, B;
            if (!drawn) { A = 0; B = phosWindow(e, D, per); }
            else if (e >= D) { A = phosCum(e, per) - phosCum(e - D, per); B = 0; }
            else { A = phosCum(e, per); B = 1 - phosCum(e - D + per, per); }
            float3 wc, wp;
            if (spotV > 0) { wc = spotW(Lc, d, q, dbl); wp = spotW(Lp, d, q, dbl); }
            else { float w = exp(-d * d / (2 * sigV * sigV)); wc = w; wp = w; ws += w; }
            acc += (Lc * wc * A + Lp * wp * B) * sm3.y + (drawn ? Lc * wc * sm2.w : 0);
        }
    }
    return spotV > 0 ? acc : acc / max(ws, 1e-6);
}
cbuffer O : register(b4) { float4 ovr; };
Texture2D<float4> ovT : register(t10);
float4 psOverlay(float4 p : SV_Position) : SV_Target {
    float4 c = ovT.Load(int3(int2(p.xy - ovr.xy), 0));
    if (hd.x > 0.5) c.rgb = srgbToLin(c.rgb) * hd.y;   // en HDR, el recuadro con el brillo del blanco
    return c;
}
// Lupa (versión 103): un cuadrado que sigue al ratón con la imagen final ampliada sin suavizar (cada píxel del monitor
// se vuelve un bloque), para ver la rejilla, el perfil del haz y el sangrado de color. lu = esquina, lado y aumento;
// lv = punto bajo el ratón y tamaño de la imagen. Borde claro de 2 píxeles y uno negro por dentro.
// Grabar lo que ves (versión 107): la imagen final pasada a YUV 4:4:4 (BT.709, rango de video) en tres planos
// apilados (Y, Cb, Cr), así ffmpeg la recibe lista para el codificador sin convertir nada en el procesador.
// yv = ancho y alto de cada plano, ancho y alto de la imagen de origen (si la ventana cambió de tamaño, se escala).
cbuffer YV : register(b7) { float4 yv; };
Texture2D<float4> yvT : register(t12);
float psYuv(float4 p : SV_Position) : SV_Target {
    float plane = floor(p.y / yv.y);
    float2 q = float2(p.x, p.y - plane * yv.y);
    int2 s = int2(floor(q * yv.zw / yv.xy));
    float3 c = yvT.Load(int3(s, 0)).rgb;
    c = hd.x > 0.5 ? toSrgb(c / hd.y) : saturate(c);   // en HDR la pantalla es scRGB: el video se graba en SDR (blanco = blanco)
    float Y = dot(c, float3(0.2126, 0.7152, 0.0722));
    float v = plane < 0.5 ? 16 + 219 * Y : plane < 1.5 ? 128 + 224 * (c.b - Y) / 1.8556 : 128 + 224 * (c.r - Y) / 1.5748;
    return v / 255;
}
cbuffer LU : register(b5) { float4 lu; float4 lv; };
Texture2D<float4> luT : register(t11);
float4 psLupa(float4 p : SV_Position) : SV_Target {
    float2 d = p.xy - lu.xy;
    float e = min(min(d.x, d.y), lu.z - max(d.x, d.y));
    if (e < 2) return float4(hd.x > 0.5 ? srgbToLin(0.8) * hd.y : 0.8, 1);
    if (e < 3) return float4(0, 0, 0, 1);
    int2 s = int2(floor(lv.xy + (d - lu.z * 0.5) / lu.w));
    if (s.x < 0 || s.y < 0 || s.x >= (int)lv.z || s.y >= (int)lv.w) return float4(0, 0, 0, 1);
    return luT.Load(int3(s, 0));
}
// salida: luz lineal al desenfoque del ojo; si no, sRGB al monitor, o scRGB en HDR (experimental)
float4 outC(float3 lin) { return eyeOn > 0.5 ? float4(max(lin, 0), 1) : hd.x > 0.5 ? float4(hdrOut(lin), 1) : float4(toSrgb(lin), 1); }
// Rejilla de fósforo (versión 93). La luz no sale pareja: sale de franjas de fósforo rojas, verdes y azules separadas
// por grafito negro (el fósforo ocupa un 60 % de cada tercio de terna: relación 3:2 en las patentes de los fabricantes).
// En la Trinitron (rejilla de apertura) las franjas son continuas; en las de ranuras, el haz pasa por ranuras cortas y
// los puentes de la máscara dejan cortes horizontales, desplazados media ranura entre una terna y la siguiente.
// Cada píxel del monitor muestra la luz de la parte de la máscara que le cae encima (área cubierta), concentrada: el
// promedio de la terna es la luz sin rejilla. La terna se redondea a un número entero de píxeles (si no, el patrón
// late contra los píxeles y salen franjas falsas). La luz se concentra mientras el canal más fuerte del píxel más
// cubierto quepa en el máximo del monitor; más arriba la rejilla se desvanece (ver abajo, versión 100). El frijolito sale solo: la franja cortada por el perfil vertical del haz.
float cov1(float a, float lo, float hi, float P) {    // parte de [a, a + 1] que cae dentro de [lo, hi] repetido cada P
    float s = 0;
    for (int j = -1; j <= 1; j++) s += max(0, min(a + 1, hi + j * P) - max(a, lo + j * P));
    return s;
}
float3 grilleMask(float3 c, float2 pos) {
    if (grille < 0.5) return c;
    bool r = (rotQ > 0.5 && rotQ < 1.5) || rotQ > 2.5;     // la máscara sigue al tubo
    float tx = floor(r ? pos.y - rect.y : pos.x - rect.x), ty = floor(r ? pos.x - rect.x : pos.y - rect.y);
    float3 h; float v = 1;
    if (grille > 3.5) {
        // puntos hipotéticos (compilación 145; IBM 5153 hipotético): cuadros de gr.x de lado de un solo color, rotando
        // rojo, azul y verde en la fila; cada fila corrida medio punto. Se mira el centro del píxel
        float D = gr.x;
        if (gr.y > 0.5) {
            // con la lupa: puntos redondos de radio gr.z en el centro de cada cuadro, negro alrededor; 4 × 4 muestras por píxel
            float r2 = gr.z * gr.z; h = 0;
            for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
                float2 q = float2(tx, ty) + (float2(sx, sy) + 0.5) * 0.25;
                float k0 = floor(q.y / D);
                for (int dk = -1; dk <= 1; dk++) {
                    float k = k0 + dk, odd = k - 2 * floor(k / 2), n0 = floor((q.x - odd * D * 0.5) / D);
                    for (int dn = -1; dn <= 1; dn++) {
                        float n = n0 + dn, c = n - odd; c = c - 3 * floor(c / 3);
                        float2 e = q - float2((n + 0.5) * D + odd * D * 0.5, (k + 0.5) * D);
                        if (dot(e, e) < r2) h += c < 0.5 ? float3(1, 0, 0) : c < 1.5 ? float3(0, 0, 1) : float3(0, 1, 0);
                    }
                }
            }
            h *= 1.0 / 16;
        } else {
            float k = floor((ty + 0.5) / D), odd = k - 2 * floor(k / 2);
            float n = floor((tx + 0.5 - odd * D * 0.5) / D), c = n - odd; c = c - 3 * floor(c / 3);
            h = c < 0.5 ? float3(1, 0, 0) : c < 1.5 ? float3(0, 0, 1) : float3(0, 1, 0);
        }
    } else if (grille > 2.5) {
        // Máscara de puntos (compilación 115; monitores de PC): puntos de fósforo en triángulo, en filas horizontales
        // separadas gr.y/2, cada punto a gr.x del siguiente en su fila y las filas impares corridas medio punto. El
        // color va rotando (rojo, azul, verde) de modo que los del mismo color forman triángulos de lado gr.y = paso
        // de puntos (diagonal). Radio gr.z (60 % del área cubierta). Cada píxel promedia 4 × 4 muestras.
        float d = gr.x, rs = gr.y * 0.5, r2 = gr.z * gr.z; h = 0;
        for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
            float2 q = float2(tx, ty) + (float2(sx, sy) + 0.5) * 0.25;
            float3 m = 0; float k0 = round(q.y / rs);
            for (int dk = -1; dk <= 1; dk++) {
                float k = k0 + dk, odd = k - 2 * floor(k / 2), off = odd * d * 0.5;
                float n0 = round((q.x - off) / d);
                for (int dn = -1; dn <= 1; dn++) {
                    float n = n0 + dn, c = n - odd; c = c - 3 * floor(c / 3);   // 0 rojo, 1 azul, 2 verde
                    float2 e = q - float2(off + n * d, k * rs);
                    float hit = dot(e, e) < r2 ? 1.0 : 0.0;
                    m += hit * (c < 0.5 ? float3(1, 0, 0) : c < 1.5 ? float3(0, 0, 1) : float3(0, 1, 0));
                }
            }
            h += min(m, 1);
        }
        h *= 1.0 / 16;
    } else {
    float P = gr.x, n = floor(tx / P), a = tx - n * P, hw = 0.1 * P;   // medio ancho del fósforo: 60 % de P/3, a la mitad
    h = float3(cov1(a, P / 6 - hw, P / 6 + hw, P), cov1(a, P / 2 - hw, P / 2 + hw, P), cov1(a, 5 * P / 6 - hw, 5 * P / 6 + hw, P));
    if (grille > 1.5) {                                     // ranuras: puentes cada gr.y, media ranura corridos en ternas impares
        float y = ty - (n - 2 * floor(n / 2)) * gr.y / 2;
        v = 1 - cov1(y - floor(y / gr.y) * gr.y, 0, gr.z * gr.y, gr.y);
    }
    }
    // hilos amortiguadores (compilación 140; tele hipotética de rejilla): dos hilos a gr.y del centro, de gr2.w píxeles;
    // su sombra quita luz también en el blanco (no es luz concentrada: va fuera del desvanecimiento de la rejilla)
    float wf = 1;
    if (gr2.w > 0 && grille < 1.5) {
        float yc = 0.5 * (r ? rect.z : rect.w), hw2 = 0.5 * gr2.w;
        for (int k = -1; k <= 1; k += 2) { float y0 = yc + k * gr.y; wf -= max(0, min(ty + 1, y0 + hw2) - max(ty, y0 - hw2)); }
    }
    // versión 100: en lo claro la rejilla pierde contraste en vez de recortar. m promedia 1 y su pico es gr2.x; con
    // profundidad d la luz es c·(1 − d + d·m): el promedio queda exacto y el pico toca justo el máximo del monitor.
    // Hasta 1/gr2.x la rejilla está entera; en el blanco puro desaparece (sin HDR no hay más luz que concentrar).
    // compilación 121: en la lupa la rejilla va siempre entera, como en una foto macro bien expuesta. La exposición baja
    // lo justo (fija, no depende de la imagen) para que el fósforo más encendido del blanco toque el máximo: el blanco se
    // ve como franjas puras separadas y lo oscuro guarda su proporción con el blanco. Con HDR la baja es menor o nula.
    if (gr2.y > 0.5) return c * min(1, hdrHead() / gr2.x) * h * v / gr.w * wf;
    float mx = max(max(c.r, max(c.g, c.b)), 1e-6);
    // con HDR (experimental) hay luz por encima del blanco: la rejilla se concentra entera hasta ese pico (hdrHead)
    float d = saturate((hdrHead() / mx - 1) / max(gr2.x - 1, 1e-3));
    return c * (1 - d + d * h * v / gr.w) * wf;
}
float4 psMain(float4 pos : SV_Position) : SV_Target {
    float2 uv = (pos.xy - rect.xy) / rect.zw;
    if (any(uv < 0) || any(uv >= 1)) return float4(0, 0, 0, 1);
    // monitor girado: la pantalla muestra la imagen del tubo rotada (las líneas de barrido quedan verticales)
    if (rotQ > 0.5) { float2 q = uv; uv = rotQ < 1.5 ? float2(1 - q.y, q.x) : rotQ < 2.5 ? 1 - q : float2(q.y, 1 - q.x); }
    if (raw > 0.5) { float3 c = rawT.Load(int3(uv.x * fW * ssF, uv.y * fH * ssF, 0)).rgb; c = nesF > 0.5 ? saturate(yuvToRgb(nesYUV(c))) : c; return float4(hd.x > 0.5 ? srgbToLin(c) * hd.y : c, 1); }
    uv = 0.5 + (uv - 0.5) * (1 - ovs);            // la tele dejaba fuera del cristal los bordes de la imagen
    float u = clamp(uv.x * fN, 0.5, fN - 0.5) / texW;
    float ty = uv.y * fH - 0.5;
    if (sm0.x > 0.5) {
        float3 c = slowVertical(u, uv.x, ty);
        return outC(grilleMask(max(float3(dot(cm0.xyz, c), dot(cm1.xyz, c), dot(cm2.xyz, c)), 0), pos.xy));
    }
    float3 cur = vertical(beamT, u, ty), prv = prevOk > 0.5 ? vertical(prevT, u, ty) : cur;
    if (ep2 > 0) {   // halación: luz que vuelve del vidrio; el blanco lleno queda igual (1 + h) / (1 + h)
        float3 hl = haloT.SampleLevel(lin, uv, 0).rgb;
        cur = (cur + ep2 * hl) / (1 + ep2); prv = (prv + ep2 * hl) / (1 + ep2);
    }
    if (ep1 > 0.5) { float g = ablB[0]; cur *= g; prv *= g; }   // limitador de corriente
    cur = max(float3(dot(cm0.xyz, cur), dot(cm1.xyz, cur), dot(cm2.xyz, cur)), 0);   // fósforos y blanco del tubo
    prv = max(float3(dot(cm0.xyz, prv), dot(cm1.xyz, prv), dot(cm2.xyz, prv)), 0);
    if (abs(beamK) < 1.5) return outC(grilleMask(cur * dimB, pos.xy));
    // Barrido del haz (Blur Busters / Timothy Lottes, licencia MIT): cada punto se enciende cuando el haz
    // llega a su altura y emite durante un tiempo proporcional a su brillo, repartido entre los refrescos
    // del monitor. Los puntos oscuros duran muy poco y los claros más (persistencia variable por punto).
    // Compilación 149: el tiempo se mide en cuadros del juego desde que el haz empieza el cuadro actual. Este refresco
    // muestra la luz que el haz emitió entre ts (beamSub) y te (beamBack) y dura 1/K cuadros en pantalla, así que su
    // brillo es la luz del intervalo por K. Con el ritmo enganchado, ts y te caen en refrescos enteros (lo de siempre);
    // con el reloj propio, en cualquier punto, y un refresco perdido solo hace más ancho el intervalo siguiente.
    float K = abs(beamK), ts = beamSub, te = beamBack, tb = uv.y;   // momento (en cuadros) en que el haz pasa por esta altura
    // (las «franjas enteras» de la 154 a la 157 se quitaron en la 158: con la relación entera no hacen falta, y al mover
    // los ojos se notaban los escalones entre franjas)
    float t0 = tb, t1 = tb - 1;
    // con HDR (experimental) cada refresco puede emitir hasta hb veces el blanco: la emisión dura 1/hb y se ve igual de brillante
    float hb = hdrHead();
    float3 Lc = saturate(cur) * gainB / hb, Lp = saturate(prv) * gainB / hb, o;
    // Cuenta de exposición (compilación 159, etapa 2): cuando Windows pierde un refresco, el monitor repite la imagen
    // anterior y las filas de ese intervalo del haz reciben su luz dos veces. El cuadro siguiente que pasa por esas filas
    // emite de menos lo mismo: la parte de la luz de cada fila que cayó en el intervalo repetido.
    float3 kc = bcC.w > 0.5 ? expoComp(tb, Lc, bcC) : 1, kp = bcP.w > 0.5 ? expoComp(tb, Lp, bcP) : 1;
    o = (max(0, min(t0 + Lc, te) - max(t0, ts)) * kc               // cuadro actual: empieza cuando pasa el haz
       + max(0, min(t1 + Lp, te) - max(t1, ts)) * kp) * K;         // cola del cuadro anterior
    return outC(grilleMask(o * hb, pos.xy));
}
// Desenfoque del ojo: lo que le falta a tu vista frente al monitor para ver la imagen como desde el sofá frente a
// la tele (función de dispersión de línea del ojo de Westheimer, 1986, pupila de 3 mm). Dos pasadas separables
// sobre la luz lineal de la pantalla; el núcleo lo calcula el programa según los tamaños y las distancias.
cbuffer E : register(b2) { float4 kE[32]; int rE; float3 eP; };
Texture2D<float4> eyeT : register(t6);
#define KE(i) kE[(i) >> 2][(i) & 3]
float4 psEyeH(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy); uint w, h; eyeT.GetDimensions(w, h); float3 a = 0;
    for (int j = -rE; j <= rE; j++) a += KE(j + rE) * eyeT.Load(int3(clamp(p.x + j, 0, (int)w - 1), p.y, 0)).rgb;
    return float4(a, 1);
}
float4 psEyeV(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy); uint w, h; eyeT.GetDimensions(w, h); float3 a = 0;
    for (int j = -rE; j <= rE; j++) a += KE(j + rE) * eyeT.Load(int3(p.x, clamp(p.y + j, 0, (int)h - 1), 0)).rgb;
    return hd.x > 0.5 ? float4(hdrOut(a), 1) : float4(toSrgb(max(a, 0)), 1);
}
