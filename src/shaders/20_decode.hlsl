// 3) Filtros, decodificación a RGB y curva del tubo (voltaje -> luz)
[numthreads(64, 1, 1)] void csDecode(uint3 id : SV_DispatchThreadID) {
    uint k = id.x, y = id.y; if (k >= N || y >= H) return;
    float3 v = 0;
    if (cable == 2) {
        for (int j = -rY; j <= rY; j++) { int t = clamp((int)k + j, 0, (int)N - 1); v += KY(j + rY) * srcT.Load(int3(t, y, 0)).rgb; }
    } else {
        float Yv = 0, U = 0, V = 0;
        for (int j = -rY; j <= rY; j++) { int t = clamp((int)k + j, 0, (int)N - 1); Yv += KY(j + rY) * srcT.Load(int3(t, y, 0)).x; }
        if (iq == 0) {
            for (int j2 = -rC; j2 <= rC; j2++) { int t = clamp((int)k + j2, 0, (int)N - 1); float2 uv = srcT.Load(int3(t, y, 0)).yz; U += KC(j2 + rC) * uv.x; V += KC(j2 + rC) * uv.y; }
        } else {
            // demodulador I/Q (RCA CT-100): I = eje de 123°, Q = eje de 33° (90° antes); cada uno con su filtro y vuelta a U, V
            float2 eI = float2(iqC, iqS), eQ = float2(iqS, -iqC); float I = 0, Q = 0;
            for (int j2 = -rC; j2 <= rC; j2++) { int t = clamp((int)k + j2, 0, (int)N - 1); I += KC(j2 + rC) * dot(srcT.Load(int3(t, y, 0)).yz, eI); }
            for (int j3 = -rQ; j3 <= rQ; j3++) { int t = clamp((int)k + j3, 0, (int)N - 1); Q += KQ(j3 + rQ) * dot(srcT.Load(int3(t, y, 0)).yz, eQ); }
            U = I * eI.x + Q * eQ.x; V = I * eI.y + Q * eQ.y;
        }
        // CGA: nivel de negro con el 7.5 % de NTSC y la saturación del monitor (valores de reenigne)
        if (cable == 3) { float sat = cgaM.y / (1 - cgaM.z); Yv = (Yv - cgaM.z) / (1 - cgaM.z); U *= sat; V *= sat; }
        // perilla de tinte: corre la fase de la referencia del demodulador, es decir, gira (U, V)
        { float U2 = U * tintC - V * tintS; V = U * tintS + V * tintC; U = U2; }
        v = float3(Yv + dm0.x * U + dm0.y * V, Yv + dm0.z * U + dm0.w * V, Yv + dm1.x * U + dm1.y * V);
    }
    // tele americana ajustada para el negro de emisión de EE. UU. (7.5 IRE): lo que queda debajo se hunde en negro
    v = (v - dm1.z) / (1 - dm1.z);
    // perillas de contraste (ganancia) y brillo (nivel del negro) de la tele, antes del tubo (versión 96)
    v = v * tp1 + tp2;
    dstT[uint2(k, y)] = float4(pow(max(v, 0), gam), 1);
}
