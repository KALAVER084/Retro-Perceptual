// Retro Perceptual: cadena de la imagen en la GPU (los sombreadores están en shaders/).
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ GPU
static IDXGISwapChain1* swap = nullptr;
static ID3D11RenderTargetView* rtv = nullptr;
static UINT gSwapFlags = 0; static HANDLE gLatWait = nullptr; static int gBeamBack = 0;
static bool gTearOk = false;   // la cadena admite presentar sin sincronía (frecuencia variable)
static ID3D11Texture2D* texIn = nullptr; static ID3D11ShaderResourceView* srvIn = nullptr;
static const int INW = 4096, INH = 2560;
static unsigned gDW = 0, gDH = 0;   // tamaño del cuadro que se está mostrando
static int TW = 4096, TH = 1024;      // tamaño de las texturas de la cadena (crece si hace falta, hasta 16384 de ancho)
static ID3D11Texture2D* tT[5] = {}; static ID3D11ShaderResourceView* tS[5] = {}; static ID3D11UnorderedAccessView* tU[5] = {};
static int gCur = 3;                 // textura con el cuadro actual ya procesado (3 o 4); la otra guarda el anterior
static bool gPrevOk = false;         // el cuadro anterior existe y tiene el mismo tamaño
static unsigned gPrevN = 0, gPrevH = 0;
static bool gBeamClk = false; static volatile long gSlotSeq = 0; static float gBeamKf = 0, gBeamTs = 0, gBeamTe = 0;
static float gBeamCc[4] = {}, gBeamCp[4] = {};   // cuenta de exposición (compilación 159): ver 40_present.hlsl   // barrido con reloj propio (compilación 149)
static float gBeamDim = 1.0f;        // brillo cuando el barrido está en pausa (igual al del barrido: sin saltos de brillo)
static int gBeamK = 0, gBeamSub = 0; // refrescos del monitor por cuadro del juego y refresco actual (0 = sin simulación)
static ID3D11ComputeShader *csPre = nullptr, *csDacS = nullptr, *csRfS = nullptr, *csRfN = nullptr;
static ID3D11ComputeShader *csEnc = nullptr, *csSep = nullptr, *csDec = nullptr, *csBeam = nullptr, *csSvm = nullptr;
static ID3D11VertexShader* vs = nullptr; static ID3D11PixelShader* ps = nullptr;
static ID3D11Buffer *cbP = nullptr, *cbF = nullptr, *cbE = nullptr;
static ID3D11PixelShader *psEH = nullptr, *psEV = nullptr;
// Recuadro de ayuda de la cámara lenta: texto dibujado con GDI en una textura y mezclado sobre la imagen (no sale en
// las capturas: F12 dibuja la imagen por su cuenta)
static ID3D11PixelShader* psLu = nullptr; static ID3D11Buffer* cbLu = nullptr; static ID3D11PixelShader* psYuv = nullptr; static ID3D11Buffer* cbYv = nullptr; static ID3D11ShaderResourceView* gCacheSRV = nullptr;
static ID3D11PixelShader* psOv = nullptr; static ID3D11BlendState* blendOv = nullptr; static ID3D11Buffer* cbO = nullptr;
static ID3D11Texture2D* ovTex = nullptr; static ID3D11ShaderResourceView* ovSRV = nullptr; static int ovW = 0, ovH = 0, ovFs = 0;
static std::wstring gOvText; static bool gOvDirty = true, gOvShow = true;
static ID3D11ComputeShader *csAblR = nullptr, *csAblS = nullptr, *csHD = nullptr, *csHL = nullptr;
static ID3D11Texture2D* haloTex[2] = {}; static ID3D11ShaderResourceView* haloSRV[2] = {}; static ID3D11UnorderedAccessView* haloUAV[2] = {};
static ID3D11Buffer* cbH = nullptr;
struct CBH { float k[640]; int32_t r, w, h; float p; };
static const int HALO_W = 80, HALO_H = 60;
// Cola larga del fósforo (csTail en 30_beam.hlsl): cuatro términos por color, en dos juegos de texturas que se
// alternan (el estado anterior se lee y el nuevo se escribe). En pausa no avanza: se recalcula desde el mismo estado.
static ID3D11ComputeShader* csTl = nullptr; static ID3D11Buffer* cbTl = nullptr;
static ID3D11Texture2D* tlT[4] = {}; static ID3D11ShaderResourceView* tlS[4] = {}; static ID3D11UnorderedAccessView* tlU[4] = {};
static int tlW = 0, tlH = 0, tlCur = 0; static unsigned tlN = 0, tlHh = 0; static bool gTailOn = false, gTailHold = false;
struct CBTL { float ag[4], ab[4], dg[4], db[4]; float rst, p1, p2, p3; };
// Amplitudes ajustadas a los datos de Sony (ver el sombreador); tiempos en ms
static const float TL_TAU[4] = { 15, 60, 240, 800 };
static const float TL_AG[4] = { 0.007433f, 0.003105f, 0.000077f, 0.001216f };
static const float TL_AB[4] = { 0.008222f, 0.002132f, 0.000294f, 0.000470f };
static bool tailTex() {
    if (tlW == TW && tlH == TH && tlT[3]) return true;
    for (int i = 0; i < 4; i++) {
        if (tlU[i]) { tlU[i]->Release(); tlU[i] = nullptr; } if (tlS[i]) { tlS[i]->Release(); tlS[i] = nullptr; } if (tlT[i]) { tlT[i]->Release(); tlT[i] = nullptr; }
        D3D11_TEXTURE2D_DESC t{}; t.Width = TW; t.Height = TH; t.MipLevels = 1; t.ArraySize = 1; t.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        if (FAILED(dev->CreateTexture2D(&t, nullptr, &tlT[i]))) { tlW = tlH = 0; return false; }
        dev->CreateShaderResourceView(tlT[i], nullptr, &tlS[i]); dev->CreateUnorderedAccessView(tlT[i], nullptr, &tlU[i]);
    }
    tlW = TW; tlH = TH; tlN = 0; return true;
}
static const float HALO_AMT = 0.035f;   // halación medida: 3.5 % (límite IEC; un Sony de 21" midió 3.88 %)
// Perfil del anillo: luz que sale con ángulo θ > θc (sen θc = 1/1.52) vuelve a la distancia ρ = 2·t·tan θ,
// atenuada por el vidrio (transmisión T por pasada a lo grueso, el camino es 2t / cos θ). Por unidad de área:
// 2 sen θ cos θ · T^(2/cos θ) / (2π ρ · dρ/dθ). Radio interior del anillo 0.043 del alto de la imagen (vidrio
// de ~10 mm en un tubo de 27"); vidrio semitintado de los 90, T = 0.55. Calibrado a la halación medida.
// Monitor de PC: vidrio del mismo grosor (~10 mm, supuesto) sobre una imagen más baja, así que el anillo empieza más
// lejos en altos de imagen (17.4 mm / alto visible), y vidrio oscuro de monitor, T = 0.46 (Philips M34EAQ).
static int haloKernel(double cellW, double cellH, float* k, double r0 = 0.043, double T = 0.55) {   // celdas en altos de imagen
    const double n = 1.52, thc = asin(1 / n), t = r0 / (2 * tan(thc)), pi = 3.141592653589793;
    auto dens = [&](double rho) {
        double th = atan(rho / (2 * t)); if (th <= thc) return 0.0;
        double drdth = 2 * t / (cos(th) * cos(th));
        return 2 * sin(th) * cos(th) * pow(T, 2 / cos(th)) / (2 * pi * rho * drdth);
    };
    int r = std::min(12, (int)ceil(std::max(0.16, 2.5 * r0) / std::min(cellW, cellH)));
    int w = 2 * r + 1; double sum = 0;
    std::vector<double> v(w * w, 0.0);
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        double a = 0; for (int sy = 0; sy < 8; sy++) for (int sx = 0; sx < 8; sx++) {
            double x = (i + (sx + 0.5) / 8 - 0.5) * cellW, y = (j + (sy + 0.5) / 8 - 0.5) * cellH;
            a += dens(sqrt(x * x + y * y));
        }
        v[(j + r) * w + (i + r)] = a; sum += a;
    }
    for (int q = 0; q < w * w; q++) k[q] = (float)(sum > 0 ? v[q] / sum : 0);
    return r;
}
static ID3D11Buffer* ablBuf = nullptr; static ID3D11UnorderedAccessView* ablUAV = nullptr; static ID3D11ShaderResourceView* ablSRV = nullptr;
static ID3D11Texture2D* eyeTex[2] = {}; static ID3D11ShaderResourceView* eyeSRV[2] = {}; static ID3D11RenderTargetView* eyeRTV[2] = {};
static int eyeW = 0, eyeH = 0;
struct CBE { float k[128]; int32_t r; float p[3]; };
static ID3D11SamplerState* sLin = nullptr;

// Los sombreadores HLSL están en shaders/*.hlsl, dentro del ejecutable como recursos (res.rc, 101 a 105). Se juntan
// en orden en un solo texto, el mismo que antes estaba aquí, y se compilan por punto de entrada.
static std::string gHlsl;
static const char* hlslText() {
    if (!gHlsl.empty()) return gHlsl.c_str();
    for (int id = 101; id <= 105; id++) {
        HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));   // 10 = RT_RCDATA
        HGLOBAL g = r ? LoadResource(nullptr, r) : nullptr;
        const char* p = g ? (const char*)LockResource(g) : nullptr;
        if (!p) { logf("Falta el sombreador %d en el ejecutable\n", id); continue; }
        gHlsl.append(p, SizeofResource(nullptr, r));
    }
    return gHlsl.c_str();
}

struct CBP {
    uint32_t W, H, N, cable;
    float spc, lineStep, framePhase, gam;
    int32_t rY, rC, rF, rT;
    float ilace; uint32_t spp; float bloom, sig0;
    float comb, q0, q1, q2;
    float kY[256], kC[256], kF[256];
    float cgaP[16][4], cgaK[4], cgaM[4];
    float kT[256]; int32_t rTr, ssX, nes; float svm;
    float svmT, pr1, pr2, pr3;
    float dm[8];
    float kP[256]; int32_t rP, dac; float dacR, dacF;
    float kR[256]; float rfN; uint32_t rfSeed; int32_t rR, rfOn;
    float tintC, tintS, tp1, tp2;
    float kQ[256]; int32_t rQ, iq; float iqC, iqS;   // demodulador I/Q (RCA CT-100): filtro propio de Q y eje de I
};
struct CBF { float rect[4]; float fW, fH, fN, sigV; float texW, texH, raw, pad; float beamBack, grille, beamK, beamSub; float gainB, prevOk, dimB, ssF; float cm[3][4]; float ovs, nesF, spotV, vScale; float eyeOn, ep1, ep2, ep3; float sm0[4], sm1[4], sm2[4], sm3[4]; float gr[4], gr2[4]; float bcC[4], bcP[4]; };
static CBP gP{};
static float gSigV = 0.45f;   // suavidad vertical en líneas de la imagen, calculada por sistema

// Texturas intermedias de la cadena (señal, separación, decodificación, haz actual y anterior)
static bool makeChainTex(int w, int h) {
    for (int i = 0; i < 5; i++) {
        if (tU[i]) { tU[i]->Release(); tU[i] = nullptr; } if (tS[i]) { tS[i]->Release(); tS[i] = nullptr; } if (tT[i]) { tT[i]->Release(); tT[i] = nullptr; }
        D3D11_TEXTURE2D_DESC t{}; t.Width = w; t.Height = h; t.MipLevels = 1; t.ArraySize = 1; t.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        if (FAILED(dev->CreateTexture2D(&t, nullptr, &tT[i]))) return false;
        dev->CreateShaderResourceView(tT[i], nullptr, &tS[i]); dev->CreateUnorderedAccessView(tT[i], nullptr, &tU[i]);
    }
    TW = w; TH = h; return true;
}
static bool compile(const char* entry, const char* target, ID3DBlob** out) {
    ID3DBlob* err = nullptr;
    HRESULT hr = D3DCompile(hlslText(), strlen(hlslText()), "retro", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, out, &err);
    if (FAILED(hr)) {
        std::string m = err ? (const char*)err->GetBufferPointer() : "D3DCompile falló";
        logf("Error de sombreador %s: %s\n", entry, m.c_str());
        MessageBoxA(nullptr, m.c_str(), "Retro Perceptual", MB_ICONERROR);
        return false;
    }
    if (err) err->Release();
    return true;
}
// Imagen final guardada: sin barrido del haz, el juego da 60 cuadros por segundo y el monitor 240 refrescos;
// la cadena final (haz vertical, halación, ojo) solo se recalcula cuando algo cambió, y en los demás refrescos
// se copia la imagen guardada (la cola de presentación exige volver a escribir el búfer en cada refresco).
static bool gDrawDirty = true; static ID3D11Texture2D* gCacheTex = nullptr; static double gLastRender = 0;

// ------------------------------------------------------------ salida HDR (experimental, compilación 111)
// SIN PROBAR EN UN MONITOR HDR REAL. Apagada por defecto (F3). Si está encendida y Windows tiene el HDR activo en el
// monitor donde está la ventana, la cadena de presentación pasa a scRGB (FP16, luz lineal, 1.0 = 80 nits): el blanco
// de la imagen queda en gHdrWhite nits y lo que el monitor da por encima se usa para lo que un CRT sí hacía y un
// monitor SDR no puede: la rejilla entera también sobre el blanco (la luz se concentra en las franjas) y el barrido
// del haz (F8) sin perder brillo. Si Windows no tiene el HDR activo, todo sigue en SDR, como siempre.
// Destino fuera de pantalla para exportar grabaciones y capturas en HDR: si está puesto, drawReal dibuja ahí, a ese tamaño
static ID3D11RenderTargetView* gOffRtv = nullptr; static int gOffW = 0, gOffH = 0;
// Lupa que redibuja (compilación 114): si gLuRtv está puesto, drawReal dibuja solo el cuadrado de la lupa, de lado
// gLuSide, centrado en el punto (gLuCx, gLuCy) de la ventana y gLuZ veces más grande: la última etapa del tubo (perfil
// del haz, rejilla) se calcula otra vez con gLuZ veces más píxeles, en vez de agrandar los de la pantalla
static ID3D11RenderTargetView* gLuRtv = nullptr; static float gLuSide = 0, gLuCx = 0, gLuCy = 0, gLuZ = 1; static bool gLuSdr = false;
static ID3D11Buffer* cbHd = nullptr;
static bool gHdrActive = false, gHdrAvail = false, gHdrRecheck = true; static float gHdrMonNits = 0;
static IDXGIFactory1* gHdrFac = nullptr;
static float hdrPeakNits() { float p = gHdrCap > 0 ? gHdrCap : (gHdrMonNits > 0 ? gHdrMonNits : 1000.0f); return std::max(p, gHdrWhite); }
// valores del cbuffer HD; sdrTarget: se dibuja a una textura en SDR (exportar, capturas) aunque la pantalla sea HDR
static void hdBind(bool sdrTarget) {
    if (!cbHd) return;
    float v[4] = { 0, 1, 1, 0 };
    if (gHdrActive && !sdrTarget) { v[0] = 1; v[1] = gHdrWhite / 80.0f; v[2] = hdrPeakNits() / gHdrWhite; }
    static float last[4] = { -1, -1, -1, -1 };
    if (memcmp(v, last, sizeof v)) { ctx->UpdateSubresource(cbHd, 0, nullptr, v, 0, 0); memcpy(last, v, sizeof v); }
    ctx->PSSetConstantBuffers(6, 1, &cbHd);
}
static void makeRtv(); static void syncSettings();
static void hdrCheck() {
    if (!swap || !dev) return;
    bool avail = false; float nits = 0;
    if (!gHdrFac || !gHdrFac->IsCurrent()) { if (gHdrFac) gHdrFac->Release(); gHdrFac = nullptr; CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&gHdrFac); }
    if (gHdrFac) {
        RECT wr; GetWindowRect(gWnd, &wr); POINT c{ (wr.left + wr.right) / 2, (wr.top + wr.bottom) / 2 };
        IDXGIAdapter1* ad = nullptr;
        for (UINT i = 0; gHdrFac->EnumAdapters1(i, &ad) != DXGI_ERROR_NOT_FOUND; i++) {
            IDXGIOutput* o = nullptr;
            for (UINT j = 0; ad->EnumOutputs(j, &o) != DXGI_ERROR_NOT_FOUND; j++) {
                DXGI_OUTPUT_DESC d; o->GetDesc(&d);
                if (PtInRect(&d.DesktopCoordinates, c)) {
                    IDXGIOutput6* o6 = nullptr;
                    if (SUCCEEDED(o->QueryInterface(__uuidof(IDXGIOutput6), (void**)&o6))) {
                        DXGI_OUTPUT_DESC1 d1; if (SUCCEEDED(o6->GetDesc1(&d1))) { avail = d1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020; nits = d1.MaxLuminance; }
                        o6->Release();
                    }
                }
                o->Release();
            }
            ad->Release();
        }
    }
    static int lastLog = -1;
    if (avail != gHdrAvail || nits != gHdrMonNits || lastLog < 0) { lastLog = 1; logf("HDR de Windows en este monitor: %s (pico informado %.0f nits)\n", avail ? "encendido" : "apagado", nits); }
    bool changed = avail != gHdrAvail || nits != gHdrMonNits;
    gHdrAvail = avail; gHdrMonNits = nits;
    if (changed) syncSettings();
    bool want = gHdrOn && avail && gSwapFlags != 0;   // solo con el modelo «flip» de presentación
    if (want == gHdrActive) return;
    IDXGISwapChain3* s3 = nullptr;
    if (FAILED(swap->QueryInterface(__uuidof(IDXGISwapChain3), (void**)&s3)) || !s3) { logf("HDR: la cadena de presentación no lo admite\n"); return; }
    {   CtxLock L;
        ctx->OMSetRenderTargets(0, nullptr, nullptr);
        if (rtv) { rtv->Release(); rtv = nullptr; }
        if (gCacheSRV) { gCacheSRV->Release(); gCacheSRV = nullptr; } if (gCacheTex) { gCacheTex->Release(); gCacheTex = nullptr; }
        ctx->Flush();
        HRESULT hr = swap->ResizeBuffers(0, 0, 0, want ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_B8G8R8A8_UNORM, gSwapFlags);
        if (SUCCEEDED(hr)) {
            DXGI_COLOR_SPACE_TYPE cs = want ? DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709 : DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
            UINT sup = 0;
            if (SUCCEEDED(s3->CheckColorSpaceSupport(cs, &sup)) && (sup & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT)) s3->SetColorSpace1(cs);
            else if (want) logf("HDR: el espacio de color scRGB no se puede presentar\n");
            gHdrActive = want;
            logf("Salida %s (blanco %.0f nits, pico %.0f nits)\n", want ? "HDR scRGB (experimental)" : "SDR", gHdrWhite, hdrPeakNits());
        } else logf("HDR: no se pudo cambiar el formato de la presentación (0x%08lx)\n", (unsigned long)hr);
        makeRtv();
    }
    s3->Release(); gDrawDirty = true;
    syncSettings();
}
static void makeRtv() {
    gDrawDirty = true; if (gCacheSRV) { gCacheSRV->Release(); gCacheSRV = nullptr; } if (gCacheTex) { gCacheTex->Release(); gCacheTex = nullptr; }
    if (rtv) { rtv->Release(); rtv = nullptr; }
    ID3D11Texture2D* bb = nullptr;
    swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    dev->CreateRenderTargetView(bb, nullptr, &rtv);
    bb->Release();
}
static bool gpuInit(HWND w) {
    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0, got;
    InitializeCriticalSection(&gCtxCs);
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, &fl, 1, D3D11_SDK_VERSION, &dev, &got, &ctx))) {
        MessageBoxW(nullptr, T(L"Hace falta una tarjeta gráfica compatible con Direct3D 11."), APPNAME, MB_ICONERROR); return false;
    }
    {   // el contexto inmediato puede usarse desde los hilos de un núcleo (PS2): Direct3D serializa cada llamada
        ID3D10Multithread* mt = nullptr;
        if (SUCCEEDED(ctx->QueryInterface(__uuidof(ID3D10Multithread), (void**)&mt))) { mt->SetMultithreadProtected(TRUE); mt->Release(); }
    }
    IDXGIDevice* dd = nullptr; IDXGIAdapter* ad = nullptr; IDXGIFactory2* fac = nullptr;
    dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dd); dd->GetAdapter(&ad); ad->GetParent(__uuidof(IDXGIFactory2), (void**)&fac);
    DXGI_ADAPTER_DESC adesc{}; ad->GetDesc(&adesc); logf("Tarjeta: %s\n", toUtf8(adesc.Description).c_str());
    DXGI_SWAP_CHAIN_DESC1 sd{}; sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM; sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    // cola de presentación de 1 cuadro como máximo (por defecto Windows deja hasta 3 en espera: hasta 3 refrescos
    // de retraso), y un aviso para empezar a emular justo cuando hay lugar: entrada leída lo más tarde posible
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    {   // compilación 161: el permiso de presentar sin sincronía (tearing) es lo que Microsoft pide para la frecuencia
        // variable; la bandera en la cadena no cambia nada mientras no se presente con DXGI_PRESENT_ALLOW_TEARING
        IDXGIFactory5* f5 = nullptr; BOOL ok = FALSE;
        if (SUCCEEDED(fac->QueryInterface(__uuidof(IDXGIFactory5), (void**)&f5))) { if (FAILED(f5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &ok, sizeof(ok)))) ok = FALSE; f5->Release(); }
        (void)ok;   // compilación 164: la bandera de tearing se quitó con la etapa 3; la cadena vuelve a ser la de la 159
    }
    gSwapFlags = sd.Flags;
    if (FAILED(fac->CreateSwapChainForHwnd(dev, w, &sd, nullptr, nullptr, &swap))) {
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD; sd.BufferCount = 1; sd.Flags = 0; gSwapFlags = 0; gTearOk = false;
        if (FAILED(fac->CreateSwapChainForHwnd(dev, w, &sd, nullptr, nullptr, &swap))) { MessageBoxW(nullptr, T(L"No se pudo crear la cadena de presentación."), APPNAME, MB_ICONERROR); return false; }
    }
    fac->MakeWindowAssociation(w, DXGI_MWA_NO_ALT_ENTER);
    {   IDXGISwapChain2* s2 = nullptr;
        if (gSwapFlags && SUCCEEDED(swap->QueryInterface(__uuidof(IDXGISwapChain2), (void**)&s2))) {
            s2->SetMaximumFrameLatency(1); gLatWait = s2->GetFrameLatencyWaitableObject(); s2->Release();
            logf("Presentación: cola de 1 cuadro con espera%s\n", gTearOk ? " (admite frecuencia variable)" : "");
        } else {
            IDXGIDevice1* d1 = nullptr;
            if (SUCCEEDED(dev->QueryInterface(__uuidof(IDXGIDevice1), (void**)&d1))) { d1->SetMaximumFrameLatency(1); d1->Release(); }
            logf("Presentación: cola de 1 cuadro\n");
        } }
    fac->Release(); ad->Release(); dd->Release();
    makeRtv();

    D3D11_TEXTURE2D_DESC td{}; td.Width = INW; td.Height = INH; td.MipLevels = 1; td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM; td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DYNAMIC;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE; td.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    dev->CreateTexture2D(&td, nullptr, &texIn); dev->CreateShaderResourceView(texIn, nullptr, &srvIn);
    if (!makeChainTex(TW, TH)) { MessageBoxW(nullptr, T(L"Sin memoria de video suficiente."), APPNAME, MB_ICONERROR); return false; }
    ID3DBlob* b = nullptr;
    if (!compile("csEncode", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csEnc); b->Release();
    if (!compile("csSeparate", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csSep); b->Release();
    if (!compile("csDecode", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csDec); b->Release();
    if (!compile("csBeam", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csBeam); b->Release();
    if (!compile("csTail", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csTl); b->Release();
    { D3D11_BUFFER_DESC bd{}; bd.ByteWidth = sizeof(CBTL); bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; dev->CreateBuffer(&bd, nullptr, &cbTl); }
    if (!compile("csPreY", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csPre); b->Release();
    if (!compile("csRf", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csRfS); b->Release();
    if (!compile("csRfNoise", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csRfN); b->Release();
    if (!compile("csDac", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csDacS); b->Release();
    if (!compile("csSvm", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csSvm); b->Release();
    if (!compile("vsMain", "vs_5_0", &b)) return false; dev->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs); b->Release();
    if (!compile("psMain", "ps_5_0", &b)) return false; dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps); b->Release();
    if (!compile("csAblRows", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csAblR); b->Release();
    if (!compile("csAbl", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csAblS); b->Release();
    if (!compile("csHaloDown", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csHD); b->Release();
    if (!compile("csHalo", "cs_5_0", &b)) return false; dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csHL); b->Release();
    {   D3D11_TEXTURE2D_DESC d{}; d.Width = HALO_W; d.Height = HALO_H; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
        for (int i = 0; i < 2; i++) if (SUCCEEDED(dev->CreateTexture2D(&d, nullptr, &haloTex[i]))) {
            dev->CreateShaderResourceView(haloTex[i], nullptr, &haloSRV[i]); dev->CreateUnorderedAccessView(haloTex[i], nullptr, &haloUAV[i]); }
        D3D11_BUFFER_DESC bd2{}; bd2.Usage = D3D11_USAGE_DEFAULT; bd2.BindFlags = D3D11_BIND_CONSTANT_BUFFER; bd2.ByteWidth = (sizeof(CBH) + 15) & ~15;
        dev->CreateBuffer(&bd2, nullptr, &cbH); }
    {   std::vector<float> init(4 + 4096, 1.0f);
        D3D11_BUFFER_DESC d{}; d.ByteWidth = (UINT)(init.size() * 4); d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
        d.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED; d.StructureByteStride = 4;
        D3D11_SUBRESOURCE_DATA sd{ init.data(), 0, 0 };
        dev->CreateBuffer(&d, &sd, &ablBuf);
        if (ablBuf) { dev->CreateUnorderedAccessView(ablBuf, nullptr, &ablUAV); dev->CreateShaderResourceView(ablBuf, nullptr, &ablSRV); } }
    if (!compile("psEyeH", "ps_5_0", &b)) return false; dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psEH); b->Release();
    if (!compile("psEyeV", "ps_5_0", &b)) return false; dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psEV); b->Release();
    if (compile("psOverlay", "ps_5_0", &b)) { dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psOv); b->Release(); }
    if (compile("psLupa", "ps_5_0", &b)) { dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psLu); b->Release(); }
    if (compile("psYuv", "ps_5_0", &b)) { dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &psYuv); b->Release(); }
    { D3D11_BUFFER_DESC hb{}; hb.Usage = D3D11_USAGE_DEFAULT; hb.BindFlags = D3D11_BIND_CONSTANT_BUFFER; hb.ByteWidth = 16; float v[4] = { 0, 1, 1, 0 };
      D3D11_SUBRESOURCE_DATA hs{ v, 0, 0 }; dev->CreateBuffer(&hb, &hs, &cbHd); }
    { D3D11_BUFFER_DESC yb{}; yb.Usage = D3D11_USAGE_DEFAULT; yb.BindFlags = D3D11_BIND_CONSTANT_BUFFER; yb.ByteWidth = 16; dev->CreateBuffer(&yb, nullptr, &cbYv); }
    { D3D11_BUFFER_DESC lb{}; lb.Usage = D3D11_USAGE_DEFAULT; lb.BindFlags = D3D11_BIND_CONSTANT_BUFFER; lb.ByteWidth = 32; dev->CreateBuffer(&lb, nullptr, &cbLu); }
    {   D3D11_BLEND_DESC bdsc{}; auto& rt = bdsc.RenderTarget[0];
        rt.BlendEnable = TRUE; rt.SrcBlend = D3D11_BLEND_ONE; rt.DestBlend = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOp = D3D11_BLEND_OP_ADD;
        rt.SrcBlendAlpha = D3D11_BLEND_ONE; rt.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA; rt.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL; dev->CreateBlendState(&bdsc, &blendOv);
        D3D11_BUFFER_DESC ob{}; ob.Usage = D3D11_USAGE_DEFAULT; ob.BindFlags = D3D11_BIND_CONSTANT_BUFFER; ob.ByteWidth = 16; dev->CreateBuffer(&ob, nullptr, &cbO); }
    D3D11_BUFFER_DESC bd{}; bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    bd.ByteWidth = (sizeof(CBP) + 15) & ~15; dev->CreateBuffer(&bd, nullptr, &cbP);
    bd.ByteWidth = (sizeof(CBF) + 15) & ~15; dev->CreateBuffer(&bd, nullptr, &cbF);
    bd.ByteWidth = (sizeof(CBE) + 15) & ~15; dev->CreateBuffer(&bd, nullptr, &cbE);
    D3D11_SAMPLER_DESC sm{}; sm.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR; sm.AddressU = sm.AddressV = sm.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sm.MaxLOD = D3D11_FLOAT32_MAX; dev->CreateSamplerState(&sm, &sLin);
    logf("GPU lista\n");
    return true;
}

// Codificador de la Mega Drive (Sony CXA1145): el brillo pasa por una trampa en la subportadora antes de mezclarse
// con el color (esquema del modelo 1: muesca en el brillo y paso de banda en el color). Trampa = circuito LC
// paralelo (L3 = 100 µH, C35 = 18 pF + la capacidad parásita: resuena en fsc) en serie con el camino del brillo;
// con R = resistencias del camino (1.2 kΩ de la salida Y del chip más la carga):
//   H(f) = R / (R + j·Z0·x/(1 - x²)),  x = f/fsc,  Z0 = √(L/C) = 2236 Ω
// Compilación 135 (revisión de beans, crt-beans): el chip no es lo que ablanda (la hoja de datos del CXA1145 da 5.0 MHz
// para Y); lo hace el condensador de 180 pF a tierra de la placa (C32, «180PF 50V CH» en la lista de partes del manual
// de servicio de la Mega Drive II con CXA1145) con R47 = 1.2 kΩ y R55 = 1 kΩ (misma lista, versión
// NTSC-S; que la Mega Drive 1 lleve lo mismo es supuesto): pasabajos de primer orden con R = 1.2 kΩ ∥ 1 kΩ = 545 Ω, fc = 1.62 MHz. La trampa se reajusta para
// que el total siga dando los -19 dB a 3.36 MHz de la captura de una consola real (la cascada de Sonic): Rt = 4718 Ω.
// Total: -1.5 dB a 1 MHz, -3 dB a 1.52 MHz (beans: 1.42), -4.6 a 2 MHz, -10.9 a 3 MHz. Antes, sin el condensador,
// Rt = 2.1 kΩ y la trampa sola hacía todo (-2.4 dB a 2 MHz).
static int mdTrapKernel(double R, float* out) {
    const double fsc = 3.579545, Z0 = 2236.0, Rt = 4718.0, pi = 3.141592653589793, Rsh = 1200.0 * 1000.0 / 2200.0, Csh = 180e-12;
    const int M = 2048;
    std::vector<double> h(256, 0.0);
    for (int n = 0; n < 256; n++) {
        double a = 1.0;                                     // f = 0: ganancia 1
        for (int m = 1; m <= M / 2; m++) {
            double f = (double)m * R / M, x = f / fsc, d = 1 - x * x; if (fabs(d) < 1e-6) d = 1e-6;
            double Z = Z0 * x / d;                          // reactancia del LC paralelo
            double re0 = Rt * Rt / (Rt * Rt + Z * Z), im0 = -Rt * Z / (Rt * Rt + Z * Z);
            double wr = 2 * pi * f * 1e6 * Rsh * Csh, dn = 1 + wr * wr;   // pasabajos RC: 1 / (1 + j·wr)
            double re = (re0 + im0 * wr) / dn, im = (im0 - re0 * wr) / dn;
            double w = (m == M / 2) ? 1.0 : 2.0, ang = 2 * pi * m * n / M;
            a += w * (re * cos(ang) - im * sin(ang));
        }
        h[n] = a / M;
    }
    double mx = 0; for (double v : h) mx = std::max(mx, fabs(v));
    int r = 255; while (r > 0 && fabs(h[r]) < 1e-4 * mx) r--;
    double sum = 0; for (int n = 0; n <= r; n++) sum += h[n];
    for (int n = 0; n <= r; n++) out[n] = (float)(h[n] / sum);
    return r;
}
// Codificador Sony CXA1645 (Saturn; PlayStation): con la salida compuesta, la hoja de datos pide en el pin YTRAP (17)
// un condensador, o un condensador y una bobina en serie, a tierra; no afecta a la salida Y del S-Video. Valores que
// recomienda para NTSC: L = 68 µH, C = 28 pF (resuena en 3.65 MHz). Con la resistencia de entrada del pin, 1.5 kΩ:
//   H(f) = jX / (Rs + jX),  X = 2πfL - 1/(2πfC)
// -2.0 dB a 2 MHz, -8.4 a 3 MHz, -28 en la subportadora, -5.1 a 5 MHz.
// Saturn: sigue con los valores de la hoja de datos (supuesto: no se encontraron los de la placa).
// PlayStation (compilación 135, revisión de beans): la PU-18 (SCPH-5500/5501) monta L507 = 33 µH (lista de partes de su
// manual de servicio) y 62 pF (leído por beans en las páginas 36-37 y 75-81; el escaneo que se consultó no lo deja leer):
// resuena en 3.52 MHz, -3 dB en 1.41 MHz, -6 a 2 MHz, -16 a 3 MHz, -35 en la subportadora (beans: -32). Las PlayStation siguientes
// (PU-22/PU-23, SCPH-7500/9000) cambian de chip: ROHM BH7240AKV-E2 con L507 = 56 µH y C523 = 33 pF (manual de la SCPH-9000).
static int cxa1645TrapKernel(double R, float* out, double L, double C) {
    const double Rs = 1500.0, pi = 3.141592653589793;
    const int M = 2048;
    std::vector<double> h(256, 0.0);
    for (int n = 0; n < 256; n++) {
        double a = 1.0;                                     // f = 0: ganancia 1
        for (int m = 1; m <= M / 2; m++) {
            double w = 2 * pi * ((double)m * R / M) * 1e6, X = w * L - 1 / (w * C);
            double re = X * X / (Rs * Rs + X * X), im = Rs * X / (Rs * Rs + X * X);
            double wt = (m == M / 2) ? 1.0 : 2.0, ang = 2 * pi * m * n / M;
            a += wt * (re * cos(ang) - im * sin(ang));
        }
        h[n] = a / M;
    }
    double mx = 0; for (double v : h) mx = std::max(mx, fabs(v));
    int r = 255; while (r > 0 && fabs(h[r]) < 1e-4 * mx) r--;
    double sum = 0; for (int n = 0; n <= r; n++) sum += h[n];
    for (int n = 0; n <= r; n++) out[n] = (float)(h[n] / sum);
    return r;
}
// Canal de RF (NTSC-M): el modulador de la consola limita el video a 4.2 MHz y la frecuencia intermedia de la tele,
// con su pendiente de Nyquist, lo deja plano tras demodular hasta cerca de ese límite; la trampa del sonido corta a
// 4.5 MHz. Respuesta usada: plana hasta 3.8 MHz y caída en coseno hasta 4.6 MHz (-3 dB en 4.2 MHz).
// Fase lineal (simétrico): las teles igualaban el retardo de grupo del filtro de FI. Ventana de Hann.
// Devuelve el radio; s2 = suma de los cuadrados de los coeficientes (para escalar el ruido).
static int rfKernel(double R, float* out, double* s2) {
    const double pi = 3.141592653589793, f1 = 3.8, f2 = 4.6;
    int r = std::clamp((int)ceil(5.0 * R), 8, 127);
    std::vector<double> h(r + 1, 0.0);
    double fmax = std::min(f2, R / 2), df = 0.0005;
    for (int n = 0; n <= r; n++) {
        double a = 0;
        for (double f = df / 2; f < fmax; f += df) {
            double Hf = f < f1 ? 1.0 : cos(pi / 2 * (f - f1) / (f2 - f1));
            a += Hf * cos(2 * pi * f * n / R) * df;
        }
        h[n] = 2 * a / R * 0.5 * (1 + cos(pi * n / (r + 1)));
    }
    double sum = h[0]; for (int n = 1; n <= r; n++) sum += 2 * h[n];
    double q = 0;
    for (int n = 0; n <= r; n++) { double v = h[n] / sum; out[r + n] = out[r - n] = (float)v; q += (n ? 2 : 1) * v * v; }
    *s2 = q;
    return r;
}
// Filtro de un circuito real: dos etapas RC (respuesta causal, arrastra hacia la derecha, en el
// sentido del barrido) con corte de -3 dB en fc. Opcionalmente, la corrección de apertura (realce) del
// televisor, como en los chips de las teles: una línea de retardo con tres tomas [-k/2, 1+k, -k/2] separadas
// τ = 1/(2·f0), que da 1 + k·(1 - cos 2πfτ): máximo en f0 y sin efecto en lo plano. Sony CXA2025AS: f0 de
// 2.5 a 4.0 MHz; ganancia en f0 de -8 dB a +5.1 dB, +1 dB en el centro del control (hoja de datos).
// apDb = ganancia total del brillo en f0 respecto a lo plano (NAN = sin realce).
// Se compensa el retardo medio para que la imagen no se desplace (la tele centraba la imagen).
static int causalKernel(double fcMHz, double R, double apDb, double f0MHz, float* out) {
    bool ap = !std::isnan(apDb);
    double tau = 0.1024 / fcMHz * R;                       // en muestras; dos RC en cascada: fc = 0.6436/(2·pi·tau)
    if (tau < 0.08 && !ap) { out[0] = 1; return 0; }
    int T = (int)ceil(tau * 12) + 1; if (T > 200) T = 200;
    std::vector<double> h(T, 0.0); double sum = 0;
    for (int t = 0; t < T; t++) {                           // integral de t/tau²·e^(-t/tau) en cada muestra
        auto F = [tau](double x) { return 1.0 - (1.0 + x / tau) * exp(-x / tau); };
        h[t] = F(t + 0.5) - F(t > 0 ? t - 0.5 : 0); sum += h[t];
    }
    for (auto& v : h) v /= sum;
    int off = 0;                                            // índice de h[0] dentro del vector final
    std::vector<double> k = h;
    if (ap) {
        const double pi = 3.141592653589793;
        double w = 2 * pi * f0MHz / R, re = 0, im = 0;       // respuesta del filtro RC en f0
        for (int t = 0; t < T; t++) { re += h[t] * cos(w * t); im -= h[t] * sin(w * t); }
        double hm = sqrt(re * re + im * im); if (hm < 0.05) hm = 0.05;
        double kk = (pow(10.0, apDb / 20.0) / hm - 1.0) / 2.0;   // 1 + 2k = ganancia buscada / la del filtro
        double d = R / (2.0 * f0MHz); int di = (int)floor(d); double fr = d - di;
        int rg = di + 1;
        std::vector<double> taps(2 * rg + 1, 0.0);
        taps[rg] = 1 + kk;
        taps[rg - di] += -kk / 2 * (1 - fr); taps[rg - di - 1] += -kk / 2 * fr;   // tomas a ±τ (con interpolación)
        taps[rg + di] += -kk / 2 * (1 - fr); taps[rg + di + 1] += -kk / 2 * fr;
        k.assign(T + 2 * rg, 0.0); off = rg;
        for (int t = 0; t < T; t++) for (int q = 0; q < 2 * rg + 1; q++) k[t + q] += h[t] * taps[q];
    }
    double mean = 0; for (int t = 0; t < T; t++) mean += t * h[t];
    int shift = (int)lround(mean) + off;                    // posición del centro dentro de k
    int r = std::max(shift, (int)k.size() - 1 - shift); if (r > 127) r = 127;
    for (int i = 0; i <= 2 * r; i++) out[i] = 0;
    for (int i = 0; i < (int)k.size(); i++) { int j = i - shift + r; if (j >= 0 && j <= 2 * r) out[j] = (float)k[i]; }
    return r;
}
// Paso de banda del separador: gaussiana (corte de -3 dB en ±bw) modulada a la subportadora.
// Ganancia 1 en la subportadora; lo que deja pasar se resta del brillo (filtro de muesca).
static int bandpassKernel(double bwMHz, double R, double spc, float* out) {
    double sg = 0.1325 / bwMHz * R; int r = (int)ceil(sg * 3.5); if (r > 127) r = 127;
    double gs = 0; for (int j = -r; j <= r; j++) gs += exp(-j * j / (2 * sg * sg));
    for (int j = -r; j <= r; j++) out[j + r] = (float)(2.0 * exp(-j * j / (2 * sg * sg)) / gs * cos(6.283185307179586 * j / spc));
    return r;
}
// Constantes de la señal compuesta de la CGA (modelo físico de reenigne, el mismo de DOSBox):
// por color, un coeficiente de nivel (RGBI) y la fase de su onda cuadrada de color.
// p[c] = (nivel RGBI, fase x0 en ciclos, tipo de croma 0/1/2 = nada/onda/constante, 0)
// k = (a, b, c, d) de la onda cuadrada limitada en banda; m = (coef. croma, saturación, nivel de negro, desplazamiento de tiempo)
static void cgaConstants(bool late, float p[16][4], float k[4], float m[4]) {
    const double tau = 6.283185307179586, ns = 567.0 / 440;
    double chromaC = late ? 0.29 : 0.72, bC = late ? 0.07 : 0, gC = late ? 0.22 : 0, rC = late ? 0.1 : 0, iC = late ? 0.32 : 0.28;
    double rgbi[16];
    for (int c = 0; c < 16; c++) rgbi[c] = ((c & 1) ? bC : 0) + ((c & 2) ? gC : 0) + ((c & 4) ? rC : 0) + ((c & 8) ? iC : 0);
    const double chromaDelay[8] = { 0, 35 * ns, 44.5 * ns, 39.5 * ns, 44.5 * ns, 39.5 * ns, 44.5 * ns, 39.5 * ns };
    double delay = (chromaDelay[7] * chromaC + 15.5 * ns * rgbi[15]) / (chromaC + rgbi[15]) - 21.5 * ns;  // borde negro
    const double ph[6] = { 270 - 21.5 * ns, 135 - 29.5 * ns, 180 - 21.5 * ns, 0 - 21.5 * ns, 315 - 29.5 * ns, 90 - 21.5 * ns };
    double duty = 0.5 - 2 * ns / 360.0;
    k[0] = (float)duty; k[1] = (float)(2 * (1 - cos(duty * tau)) / tau); k[2] = (float)(2 * sin(duty * tau) / tau); k[3] = (float)(2 * (1 - cos(duty * 2 * tau)) / (2 * tau));
    for (int c = 0; c < 16; c++) {
        int h = c & 7;
        p[c][0] = (float)rgbi[c];
        p[c][1] = h >= 1 && h <= 6 ? (float)((ph[h - 1] + 21.5 * ns + delay) / 360.0) : 0.f;
        p[c][2] = h == 0 ? 0.f : h == 7 ? 2.f : 1.f;
        p[c][3] = 0;
    }
    // DOSBox demodula con eje I = cos(2πt + ajuste), con ajuste = (-57° + retraso); el decodificador usa
    // U·sen φ + V·cos φ, cuyo eje I está en φ + 33°. La fase del decodificador es φ = 2π(t - m.w), con m.w = (90° - retraso)/360°
    m[0] = (float)chromaC; m[1] = late ? 0.7f : 0.6f; m[2] = 0.075f; m[3] = (float)((90.0 - delay) / 360.0);
}
static bool gCgaLoaded = false;
static double gFieldLines = 240;   // líneas del campo que se muestran (para el tamaño de cada línea en el monitor)
static bool gHaloOk = false; static double gDispAspect = 4.0 / 3.0;
// Curiosidad (compilación 134): multiplica la persistencia de los fósforos (cola y cámara lenta). No es física: el
// dato medido es ×1. Nunca se guarda: cada vez que se abre el programa vuelve a ×1. Con ×0 no hay cola.
static float gTailMul = 1.0f;
static bool gSpotTube = false; static float gSpotV = 0.0f, gVScale = 1.0f;   // punto medido de tele (alto en filas)
// Canal de color del televisor: paso de banda gaussiano entre 2.0 y 4.0 MHz (centro 3.0 MHz, ±1.0),
// como los circuitos de toma de croma de los receptores; ganancia 1 en la subportadora (3.58 MHz).
static int chromaTakeoffKernel(double R, double spc, float* out) {
    const double fsc = 3.579545, fc = 3.0, bw = 1.0;
    double sg = 0.1325 / bw * R; int r = (int)ceil(sg * 3.5); if (r > 127) r = 127;
    double h = 0;
    for (int j = -r; j <= r; j++) { double w = exp(-j * j / (2 * sg * sg)) * cos(6.283185307179586 * j * (fc / fsc) / spc); out[j + r] = (float)w; h += w * cos(6.283185307179586 * j / spc); }
    for (int j = -r; j <= r; j++) out[j + r] = (float)(out[j + r] / h);
    return r;
}
// Color del tubo: de los fósforos del CRT (primarios SMPTE C, los del NTSC) con su blanco, a sRGB de tu
// monitor. Sin adaptación cromática: el blanco de 9300 K se ve azulado, como lo veía quien estaba frente
// a esa tele. La matriz se escala para que el blanco no pase de 1 en ningún canal.
static void tubeColorMatrix(int mode, float m[3][4]) {
    for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) m[i][j] = (i == j) ? 1.0f : 0.0f;
    if (mode <= 0) return;
    // SMPTE C; en el modo 4, los fósforos medidos de una RCA ColorTrak de 1989 (colorímetro; PlainOldPants, foro de libretro)
    const double smpteC[3][2] = { { 0.630, 0.340 }, { 0.310, 0.595 }, { 0.155, 0.070 } };
    const double rca89[3][2] = { { 0.5986, 0.3562 }, { 0.3039, 0.5937 }, { 0.1532, 0.0664 } };
    // modo 5 (compilación 132): P22 de sulfuro, silicato y fosfato de los primeros tubos de color (RCA, "Phosphors for
    // Cathode-Ray Tubes", TPM-1508A, 1961): rojo Zn3(PO4)2:Mn, verde Zn2SiO4:Mn (willemita), azul ZnS:Ag; blanco del
    // iluminante C, el de la norma de 1953. El verde y el rojo quedan fuera de sRGB: se recortan en tu monitor.
    const double p22old[3][2] = { { 0.674, 0.326 }, { 0.218, 0.712 }, { 0.146, 0.052 } };
    const double (*prim)[2] = mode == 4 ? rca89 : mode == 5 ? p22old : smpteC;
    const double wp[6][2] = { { 0.3127, 0.3290 }, { 0.283, 0.298 }, { 0.3127, 0.3290 }, { 0.281, 0.311 }, { 0.280, 0.295 }, { 0.3101, 0.3162 } }; // -, D93, D65, 9300K+27MPCD, RCA medida, iluminante C
    double P[3][3], W[3] = { wp[mode][0] / wp[mode][1], 1.0, (1 - wp[mode][0] - wp[mode][1]) / wp[mode][1] };
    for (int c = 0; c < 3; c++) { double x = prim[c][0], y = prim[c][1]; P[0][c] = x / y; P[1][c] = 1.0; P[2][c] = (1 - x - y) / y; }
    // escala de cada primario para que R=G=B=1 dé el blanco: resolver P·S = W
    double det = P[0][0] * (P[1][1] * P[2][2] - P[1][2] * P[2][1]) - P[0][1] * (P[1][0] * P[2][2] - P[1][2] * P[2][0]) + P[0][2] * (P[1][0] * P[2][1] - P[1][1] * P[2][0]);
    double inv[3][3] = {
        { (P[1][1] * P[2][2] - P[1][2] * P[2][1]) / det, (P[0][2] * P[2][1] - P[0][1] * P[2][2]) / det, (P[0][1] * P[1][2] - P[0][2] * P[1][1]) / det },
        { (P[1][2] * P[2][0] - P[1][0] * P[2][2]) / det, (P[0][0] * P[2][2] - P[0][2] * P[2][0]) / det, (P[0][2] * P[1][0] - P[0][0] * P[1][2]) / det },
        { (P[1][0] * P[2][1] - P[1][1] * P[2][0]) / det, (P[0][1] * P[2][0] - P[0][0] * P[2][1]) / det, (P[0][0] * P[1][1] - P[0][1] * P[1][0]) / det } };
    double S[3]; for (int i = 0; i < 3; i++) S[i] = inv[i][0] * W[0] + inv[i][1] * W[1] + inv[i][2] * W[2];
    const double toSrgb[3][3] = { { 3.2404542, -1.5371385, -0.4985314 }, { -0.9692660, 1.8760108, 0.0415560 }, { 0.0556434, -0.2040259, 1.0572252 } };
    double M[3][3], mx = 0;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { double a = 0; for (int k = 0; k < 3; k++) a += toSrgb[i][k] * P[k][j] * S[j]; M[i][j] = a; }
    for (int i = 0; i < 3; i++) mx = std::max(mx, M[i][0] + M[i][1] + M[i][2]);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[i][j] = (float)(M[i][j] / mx);
}
// Parámetros de la cadena para el cuadro actual, según el sistema
static void updateChain() {
    unsigned W = gFW, H = gFH;
    // PS1 con resolución interna X: modelo "todo escalado" (consola, cable y tele X veces mejores).
    // Las decisiones físicas se toman con las dimensiones nativas; reloj de píxel, subportadora y anchos
    // de banda escalan juntos (×X²), así que los filtros por píxel son los mismos que en nativo.
    gWide16 = (gSys == SYS_PS2 || gSys == SYS_GC) && cfg.aspect == 2;
    unsigned X = 1;
    // PS1: la escala se decide con el propio cuadro. Beetle anuncia el ancho máximo nuevo en cuanto cambia
    // la opción, pero sus cuadros pueden seguir un rato (o del todo) en la escala anterior; fiarse solo del
    // anuncio partía un cuadro nativo a la mitad (líneas gruesas, imagen oscura). Una escala vale si deja un
    // cuadro nativo posible (de 240 a 720 de ancho, de 200 a 600 de alto); entre las que valen gana la pedida,
    // luego la anunciada, luego la mayor (1024×960 es 256×240 ×4, no 512×480 ×2).
    if (gSys == SYS_PS1) {
        auto ok = [&](unsigned x) { return W % x == 0 && H % x == 0 && W / x >= 240 && W / x <= 720 && H / x >= 200 && H / x <= 600; };
        unsigned want = (unsigned)psxScaleCfg(), hint = gAv.geometry.max_width >= 1400 ? (unsigned)lround(gAv.geometry.max_width / 700.0) : 1;
        if (ok(want)) X = want; else if (ok(hint)) X = hint; else if (ok(4)) X = 4; else if (ok(2)) X = 2; else X = 1;
        static unsigned lastX = 0;
        if (X != lastX) { logf("PlayStation: cuadro %ux%u, escala %u (pedida %u, anunciada %u)\n", W, H, X, want, hint); lastX = X; }
    }
    // N64 (Angrylion): la salida de la VI mide hasta 640 de ancho en nativo; la escala se ve en el propio cuadro
    if (gSys == SYS_N64) X = W >= 1800 ? 4 : W >= 900 ? 2 : 1;
    if (gSys == SYS_PS2) X = H >= 1500 ? 4 : H >= 750 ? 2 : 1;        // PS2: hasta 576 líneas en nativo
    if (gSys == SYS_GC) X = W >= 1200 ? (unsigned)lround(W / 640.0) : 1;   // GameCube: 640 de ancho en nativo
    if (X < 1) X = 1;
    unsigned Wn = W / X, Hn = H / X;
    bool tvNat = X > 1;                     // la consola promedia cada bloque X×X: cable y tele de siempre
    if (tvNat) { W = Wn; H = Hn; }          // la cadena entera es la nativa; la etapa de señal promedia X×X
    gP.ssX = tvNat ? (int)X : 1;
    unsigned spp = Wn <= 512 ? 8 : (Wn <= 1024 ? 4 : 2);
    if (spp * W > 16384) spp = std::max(2u, 16384u / W);   // límite de ancho de textura de Direct3D 11
    double pclkMHz, physLinesPerLine, pixPerScan;
    gP.lineStep = 1.0f / 3.0f; gP.ilace = 0.0f; gP.spc = 12; gP.rT = 6;
    double frameStep = 0;                                 // avance de fase de color por cuadro (en ciclos)
    double lineCycG = 227.5;                              // ciclos de color por línea (para el entrelazado)
    bool cga = gSys == SYS_PC && gPcMon == 2 && gCgaLoaded;
    if (cga) {
        // CGA: medio punto de 14.318 MHz = 1/4 de ciclo de color; 640 de ancho = 1 medio punto por píxel, 320 = 2.
        // 912 medios puntos por línea = 228 ciclos exactos: la fase no se mueve ni por línea ni por cuadro.
        double pclk = W > 400 ? 4.0 : 2.0;
        pclkMHz = pclk * 3.579545;
        gP.spc = (float)(spp * pclk); gP.lineStep = 0; gP.ilace = 0; gP.cable = 3;
        physLinesPerLine = 1.0; pixPerScan = (double)W / (4.0 / 3.0 * H);
    } else if (isTV(gSys)) {
        bool ilace = Hn > 300 && gSys != SYS_NAO;          // Naomi: 480 líneas progresivas a 31 kHz
        double pclk;                                      // reloj de píxel en múltiplos de la subportadora (3.579545 MHz)
        double lineCyc;                                   // ciclos de color por línea (solo importa la fracción)
        double dispAspect;                                // ancho de la imagen visible / alto
        if (gSys == SYS_SNES) {
            bool hires = W > 300;
            pclk = hires ? 3.0 : 1.5; lineCyc = 1364.0 / 6.0;  // 227.33
            dispAspect = 0;                               // se calcula aparte (píxel 8:7)
        } else if (gSys == SYS_NES) {
            // NES: 8 pasos del reloj de color (12 por ciclo) por píxel = 1.5 × subportadora; 341 puntos por
            // línea = 227 1/3 ciclos (la fase avanza 1/3 por línea) y cuadros alternos de 89341 y 89342 ciclos
            // de la PPU: el color alterna entre 2 posiciones, como en el Super Nintendo
            pclk = 1.5; lineCyc = 227.0 + 1.0 / 3.0; dispAspect = 0;
        } else if (gSys == SYS_MD) {
            // Mega Drive: reloj maestro 53.69 MHz = 15 × subportadora. Píxel cada 8 ciclos en el modo de 320
            // (1.875 × subportadora) y cada 10 en el de 256 (1.5 ×), y 3420 ciclos por línea = 228 ciclos de color
            // exactos: la fase no se mueve ni por línea ni por cuadro (los puntos de color quedan quietos,
            // por eso los artistas tramaban sabiendo cómo se mezclaba). Igual en los juegos de Master System.
            pclk = Wn >= 300 ? 1.875 : 1.5; lineCyc = 228.0; frameStep = 0; dispAspect = 0;
        } else if (gSys == SYS_PS1) {
            // reloj maestro 53.693 MHz = 15 × subportadora, divisor según el ancho; 3412.5 ciclos por línea = 227.5 de color
            // (compilación 135, revisión de beans: mediciones en hardware de psx-spx y pcsx-redux; Mednafen mide 63.55456 µs
            // por línea con el temporizador de la consola = 227.497 ciclos; antes 3413 = 227.533), 263 líneas
            int div = Wn <= 300 ? 10 : Wn <= 365 ? 8 : Wn <= 420 ? 7 : Wn <= 600 ? 5 : 4;  // anchos con o sin el borde (2800 o 2640 ciclos / divisor)
            // escalado: la fase del color avanza por línea y por cuadro lo mismo que en nativo, para que el
            // patrón de color sea el nativo a la nueva escala (multiplicar los ciclos por X cambiaba la
            // fracción: a 2× quedaba 0.067 por línea y el patrón se deslizaba lento, como agua)
            pclk = 15.0 / div; lineCyc = 227.5; frameStep = 0.5;
            if (gOldCrawl) { lineCyc = 3413.0 / 15.0; frameStep = fmod(263.0 * 3413.0 / 15.0, 1.0); }   // reptación de antes (beta 4)
            dispAspect = 4.0 / 3.0;
        } else if (gSys == SYS_PS2) {
            // PS2: el GS genera el video con un reloj de 54 MHz (cuatro veces la frecuencia de muestreo de video
            // estándar, 13.5 MHz) y 3432 de esos ciclos por línea = 227.5 ciclos de color, como el NTSC de
            // emisión: la fase se invierte en cada línea. Unos 2560 ciclos activos se reparten entre los píxeles.
            pclk = W * (54.0 / 2560.0) / 3.579545; lineCyc = 227.5; frameStep = (gOldCrawl && Hn > 300) ? 0.75 : 0.5;
            dispAspect = gWide16 ? 16.0 / 9.0 : 4.0 / 3.0;
        } else if (gSys == SYS_SAT) {
            // Saturn: reloj de video 28.63636 MHz (8 × subportadora), un punto cada 4 en baja resolución: 352 de ancho =
            // 2 × subportadora, 455 puntos por línea = 227.5 ciclos (la fase se invierte en cada línea, como en las
            // emisoras). 320 de ancho (compilación 135, revisión de beans): el PLL pasa ese reloj por 1708/1820 = 61/65
            // (Spritesmind; Sega Retro: 1708 relojes por línea) = 26.874 MHz, no los 26.8466 que se citan; 427 puntos
            // por línea siguen siendo 227.5 ciclos (antes 227.733). 263 líneas por cuadro. Alta resolución: el doble.
            bool b352 = (Wn > 336 && Wn <= 400) || Wn > 672;
            double base = b352 ? 2.0 : 2.0 * 61.0 / 65.0;
            pclk = Wn > 400 ? 2.0 * base : base;
            lineCyc = 227.5; frameStep = 0.5;
            if (gOldCrawl) {   // reptación de antes (beta 4): 320 de ancho a 1.875 × subportadora, 427 puntos = 227.733 ciclos
                double b0 = b352 ? 2.0 : 1.875; pclk = Wn > 400 ? 2.0 * b0 : b0; lineCyc = b352 ? 227.5 : 427.0 / 1.875;
                frameStep = Hn > 300 ? fmod(262.5 * lineCyc, 1.0) : fmod(263.0 * lineCyc, 1.0);
            }
            dispAspect = 0;
        } else if (gSys == SYS_GC) {
            // GameCube: la interfaz de video saca muestras a 13.5 MHz (la frecuencia de muestreo de video estándar),
            // 858 por línea = 227.5 ciclos de color (fase invertida en cada línea); 640 puntos del cuadro por línea
            pclk = Wn * (13.5 / 640.0) / 3.579545; lineCyc = 227.5; frameStep = (gOldCrawl && Hn > 300) ? 0.75 : 0.5;
            dispAspect = gWide16 ? 16.0 / 9.0 : 4.0 / 3.0;
        } else if (gSys == SYS_DC) {
            // Dreamcast: como la GameCube, se toma la frecuencia de muestreo de video estándar (13.5 MHz, 858 muestras
            // por línea = 227.5 ciclos de color) para 640 puntos (supuesto: el reloj de la salida de tele del Dreamcast
            // no está publicado)
            pclk = Wn * (13.5 / 640.0) / 3.579545; lineCyc = 227.5; frameStep = (gOldCrawl && Hn > 300) ? 0.75 : 0.5;
            dispAspect = 4.0 / 3.0;
        } else if (gSys == SYS_A26) {
            // Atari 2600: un punto del TIA dura un ciclo del reloj de color (3.579545 MHz) y una línea tiene 228 ciclos
            // exactos: la fase del color no se mueve ni por línea ni por cuadro. El núcleo entrega cada punto dos veces
            // (320 de ancho): 2 × subportadora por píxel entregado
            pclk = Wn >= 300 ? 2.0 : 1.0; lineCyc = 228.0; frameStep = 0; dispAspect = 0;
        } else if (gSys == SYS_PCE) {
            // PC Engine: el chip de video (HuC6260) cuenta 1365 ciclos del reloj maestro de 21.477 MHz (6 × subportadora)
            // por línea = 227.5 ciclos de color (la fase se invierte en cada línea) y saca un punto cada 4, 3 o 2 de
            // esos ciclos: 5.37, 7.16 o 10.74 MHz = 1.5, 2 o 3 × subportadora. Cuadro de 263 líneas (compilación 135,
            // revisión de beans: el bit 2 del registro de control del HuC6260 cambia entre 262 y 263 líneas, y la mayoría
            // de los juegos usa 263; MAME arranca en 263): la fase se invierte en cada cuadro. El núcleo no informa el bit.
            pclk = Wn <= 300 ? 1.5 : Wn <= 400 ? 2.0 : 3.0; lineCyc = 227.5; frameStep = gOldCrawl ? 0.0 : 0.5; dispAspect = 0;   // de antes: 262 líneas
        } else if (gSys == SYS_32X) {
            // 32X: la imagen sigue los tiempos de la Mega Drive (la 32X mezcla su video con el RGB de la consola y lo pasa
            // por su propio codificador, un Rohm a medida sin hoja de datos)
            pclk = Wn >= 300 ? 1.875 : 1.5; lineCyc = 228.0; frameStep = 0; dispAspect = 0;
        } else if (gSys == SYS_C64) {
            // Commodore 64 (VIC-II 6567, NTSC): reloj de puntos de 8.1818 MHz = 16/7 × subportadora, 520 puntos por línea =
            // 227.5 ciclos de color (fase invertida en cada línea) y 263 líneas: la fase avanza medio ciclo por cuadro
            pclk = Wn > 600 ? 32.0 / 7.0 : 16.0 / 7.0; lineCyc = 227.5; frameStep = 0.5; dispAspect = 0;   // ancho: píxeles duplicados = el doble por ciclo (compilación 135; antes 8/7, error de 4×)
        } else if (gSys == SYS_VID) {
            // Ventana de Windows: como la salida de un reproductor de DVD, 704 muestras activas a 13.5 MHz (la frecuencia
            // de muestreo de video estándar: 858 por línea = 227.5 ciclos de color, fase invertida en cada línea), 480i, 4:3
            pclk = Wn * (13.5 / 704.0) / 3.579545; lineCyc = 227.5; frameStep = (gOldCrawl && Hn > 300) ? 0.75 : 0.5;
            dispAspect = 4.0 / 3.0;
        } else if (gSys == SYS_NAO) {
            // Naomi a 31 kHz: se toman los tiempos de VGA (640 puntos a 25.175 MHz, línea de 31.78 µs); supuesto. RGB.
            pclk = Wn * (25.175 / 640.0) / 3.579545; lineCyc = 227.5; frameStep = 0; dispAspect = 4.0 / 3.0;
        } else if (gSys == SYS_ARC) {
            // Arcade: el reloj de píxel cambia de placa en placa (CPS-2: 8 MHz para 384 puntos; Neo Geo: 6 MHz para 320)
            // y el núcleo no lo informa. Se supone que la imagen llena los 52.6 µs visibles de una línea de 15.7 kHz,
            // como en una tele; el monitor es RGB, así que solo cuenta para su ancho de banda (12 MHz)
            pclk = Wn / (52.6 * 3.579545); lineCyc = 227.5; frameStep = 0;
            dispAspect = 4.0 / 3.0;
        } else {
            // N64: reloj de video 48.68 MHz = 13.6 × subportadora; el DAC saca un punto cada 4 → 3.4 × subportadora
            pclk = W > 400 ? 3.4 : 1.7; lineCyc = 227.5; frameStep = 0.5;
            dispAspect = 4.0 / 3.0;
        }
        if (!isRetro2D(gSys)) pixPerScan = (double)W / (dispAspect * H);   // ancho de una línea en píxeles (imagen 4:3)
        else { gParX = 1.5 / pclk * 8.0 / 7.0; pixPerScan = 1.0 / gParX; }  // píxel 8:7 a 1.5 × subportadora
        pclkMHz = pclk * 3.579545;
        gP.spc = (float)(spp * pclk);                     // muestras por ciclo de color (puede ser fraccionario)
        gP.lineStep = (float)fmod(lineCyc, 1.0); lineCycG = lineCyc;
        gP.ilace = ilace ? (gOldCrawl ? 2.0f : 1.0f) : 0.0f;   // 2: reptación de antes, segundo campo a +1 línea (beta 4)
        gP.cable = isArcadeSys(gSys) ? 2 : cfg.cable;      // el monitor de arcade solo tenía entrada RGB
        physLinesPerLine = ilace ? 0.5 : 1.0;
        if (pclk > 0) { gLineUs = lineCyc / 3.579545; gActUs = std::min(60.0, Wn / (pclk * 3.579545)); }   // para la cámara lenta
        gSmH0 = -1;
        if (gSys == SYS_NAO) { gLineUs = 31.778; gActUs = Wn / (pclk * 3.579545); gSmH0 = 3.81 + 1.91; gSmV0 = 34; }
    } else {
        // Monitor VGA: reloj de píxel según el ancho del modo; doble barrido en modos de 200/240 líneas.
        // Monitor CGA (IBM 5153): 14.318 MHz en 640 y la mitad en 320; 200 líneas a 15.7 kHz, sin doble barrido.
        bool ega = PC_MONS[gPcMon].card == 3 && gCardLoaded == 3;
        bool k15 = (PC_MONS[gPcMon].card == 1 && gCgaLoaded) || (ega && H <= 240);   // la EGA en 200 líneas es una CGA
        bool k22 = ega && !k15;                                                        // EGA de 350 líneas (21.85 kHz)
        if (k15) pclkMHz = W > 400 ? 14.31818 : 7.15909;
        else if (k22) pclkMHz = W > 400 ? 16.257 : 8.1285;
        else pclkMHz = W <= 320 ? 12.5875 : W <= 360 ? 14.161 : W <= 640 ? 25.175 : W <= 720 ? 28.322 : W <= 800 ? 40.0 : 65.0;
        gP.cable = 2;
        double phys = (H <= 300 && !k15 && !k22) ? 2.0 * H : H;
        // Tiempos para la cámara lenta.
        // VGA (tabla de tiempos de un manual de Sony, CPD-1304): línea de 31.78 µs (31.47 kHz) con 25.42 µs de imagen,
        // que empieza tras 3.81 µs de sincronía y 1.91 de pórtico trasero; antes de la primera línea con imagen,
        // 2 de sincronía vertical más 34 (modo de 400 líneas), 59 (350) o 32 (480) de pórtico trasero.
        // 800 × 600 a 56 Hz (misma tabla): línea de 28.44 µs, 3.11 + 2.67 µs antes de la imagen.
        // CGA (registros estándar del 6845): 912 medios puntos de 14.318 MHz por línea (63.70 µs), 640 con imagen;
        // la sincronía empieza en el carácter 90 de 114, así que la imagen llega 192 medios puntos (13.41 µs) después;
        // 262 líneas por cuadro, sincronía vertical en la línea 224: la imagen empieza 38 líneas después.
        // EGA de 350 líneas (registros del modo 10h): 93 caracteres de 8 puntos de 16.257 MHz por línea (45.77 µs,
        // 21.85 kHz), 80 con imagen; la sincronía empieza en el carácter 82, así que la imagen llega 88 puntos
        // (5.41 µs) después; 366 líneas por cuadro (59.7 Hz), sincronía vertical en la 350: 16 líneas antes de la imagen.
        if (k15) { gLineUs = 912 / 14.31818; gActUs = 640 / 14.31818; gSmH0 = 192 / 14.31818; gSmV0 = 38; }
        else if (k22) { gLineUs = 744 / 16.257; gActUs = 640 / 16.257; gSmH0 = 88 / 16.257; gSmV0 = 16; }
        else if (W <= 720) { gLineUs = 31.778; gActUs = W / pclkMHz; gSmH0 = 3.81 + 1.91; gSmV0 = phys > 450 ? 34 : phys > 375 ? 36 : 61; }
        else if (phys > 700) { gActUs = W / pclkMHz; gSmH0 = 296 / 65.0; gSmV0 = 35; }    // 1024 × 768 (VESA: 136 + 160 puntos de 65 MHz; 6 + 29 líneas)
        else { gLineUs = 28.44; gActUs = W / pclkMHz; gSmH0 = 3.11 + 2.67; gSmV0 = 24; }
        // El tiempo de línea sale de la frecuencia de cuadro real (la que informa el núcleo) y de las líneas totales de
        // cada modo, así el barrido termina justo al acabar el cuadro (con un tiempo fijo, a 1024 × 768 el cuadro se
        // acababa con el haz al 62 % de la pantalla y lo de abajo aparecía de golpe). Líneas totales: CGA 262, EGA 366,
        // VGA 449 (350 y 400 líneas) o 525 (480), VESA 625 (800 × 600) y 806 (1024 × 768)
        {   double fps = gAv.timing.fps > 1 ? gAv.timing.fps : 60.0;
            double tot = k15 ? 262 : k22 ? 366 : phys > 700 ? 806 : phys > 540 ? 625 : phys > 450 ? 525 : 449;
            tot = std::max(tot, gSmV0 + phys + 3);   // modos más altos que la tabla: que el cuadro nunca corte la imagen
            gLineUs = 1e6 / fps / tot; }
        physLinesPerLine = phys / H;
        pixPerScan = 0.75 * W / phys;                     // pantalla 4:3: ancho de una línea física en píxeles
    }
    double R = pclkMHz * spp;
    {   // DAC de la Super Nintendo de 2 chips (ver csDac): 10-90 % = 2.197 τ; τ rápida 100/2.197 ns (saltos a los extremos)
        // y lenta 330/2.197 ns (saltos a un nivel intermedio)
        gP.dac = (gSys == SYS_SNES && !cga && !cfg.snes1) ? 1 : 0;
        gP.dacR = (float)(1.0 - exp(-1.0 / (R * 0.100 / 2.197)));
        gP.dacF = (float)(1.0 - exp(-1.0 / (R * 0.330 / 2.197)));
    }
    gP.W = W; gP.H = H; gP.N = W * spp; gP.spp = spp;
    // La línea 240 de cada dos cuadros es 4 ciclos maestros más corta (2/3 de ciclo de color):
    // la fase avanza +1/3 y +2/3 alternadamente, así que el color alterna entre solo 2 posiciones.
    // Entrelazado (compilación 135, revisión de beans; Poynton, «Four-field NTSC sequence»): las sincronías horizontales
    // no se interrumpen, la media línea va en la sincronía vertical. Cada línea empieza en un número entero de líneas:
    // el segundo campo va 263 líneas después del primero (en el sombreador) y un cuadro de color (2 campos, 525 líneas)
    // avanza 525 × ciclos por línea (0.5 con 227.5: cuadros A y B a 0° y 180°). El contador cuenta campos: el avance
    // va cada 2. Antes: 0.75 por cuadro y el segundo campo a +1 línea (en 480i de la Super Nintendo, fase equivocada).
    if (!cfg.crawl || !isTV(gSys)) gP.framePhase = 0.0f;
    else if (gP.ilace > 0.5f && !gOldCrawl) gP.framePhase = (float)fmod((double)(gFrameCount >> 1) * fmod(525.0 * lineCycG, 1.0), 1.0);
    else if (gSys == SYS_SNES) gP.framePhase = (gFrameCount & 1) ? (1.0f / 3.0f) : 0.0f;
    else if (gSys == SYS_NES) gP.framePhase = (gFrameCount & 1) ? (2.0f / 3.0f) : 0.0f;   // 8 pasos de reloj tras el cuadro impar
    else gP.framePhase = (float)fmod(gFrameCount * frameStep, 1.0);
    gP.gam = cfg.gamma;
    memset(gP.kY, 0, sizeof(gP.kY)); memset(gP.kC, 0, sizeof(gP.kC)); memset(gP.kF, 0, sizeof(gP.kF));
    bool tvPeak = (isTV(gSys) || cga) && gP.cable != 2;      // el realce lo aplicaba el televisor a la luminancia
    gP.rY = causalKernel(cfg.bwY, R, tvPeak ? (double)cfg.peak : NAN, 2.5, gP.kY);   // f0 = 2.5 MHz (el mínimo del CXA2025AS)
    gP.rC = causalKernel(cfg.bwC, R, NAN, 1.0, gP.kC);
    // Demodulador I/Q de la norma de 1953 (decodificador 9, RCA CT-100): el croma se gira a los ejes I (123°) y Q (33°);
    // I usa el filtro del croma (1.5 MHz en su perfil) y Q un pasabajos de 0.5 MHz (Kirkwood y Torre, 1954)
    memset(gP.kQ, 0, sizeof(gP.kQ)); gP.iq = (cfg.dec == 9 && !cga && gP.cable != 2) ? 1 : 0;
    gP.rQ = gP.iq ? causalKernel(0.5, R, NAN, 1.0, gP.kQ) : 0;
    gP.iqC = (float)cos(123.0 * 3.141592653589793 / 180.0); gP.iqS = (float)sin(123.0 * 3.141592653589793 / 180.0);
    memset(gP.kT, 0, sizeof(gP.kT));
    bool compo = gP.cable == 0 || gP.cable == 3;
    gP.rT = compo ? chromaTakeoffKernel(R, gP.spc, gP.kF) : 0;          // color: 2 a 4 MHz
    gP.rTr = bandpassKernel(cfg.notch, R, gP.spc, gP.kT);   // trampa del brillo: ±notch (también la usa el SVM, con cualquier cable)
    // en la CGA y la Mega Drive la fase se repite en cada línea: un peine borraría el color
    // el peine adaptable viaja en la parte fraccionaria (+0.25) para no cambiar el bloque de constantes
    gP.comb = (cga || fabsf(gP.lineStep) < 1e-3f) ? 0.0f : (float)cfg.comb + (cfg.comb && cfg.combAd ? 0.25f : 0.0f);
    gP.nes = gSys == SYS_NES && !cga;
    {   static double lastR = -1; static float kp[256]; static int rp = 0;   // codificador de la Mega Drive
        static int lastS = -1;
        bool trapSys = gSys == SYS_MD || gSys == SYS_SAT || gSys == SYS_PS1;   // CXA1145 (Mega Drive) o CXA1645 (Saturn, PS1)
        if (trapSys && cfg.cable == 0 && !cga) {
            if (R != lastR || gSys != lastS) {
                rp = gSys == SYS_MD ? mdTrapKernel(R, kp) : gSys == SYS_PS1 ? cxa1645TrapKernel(R, kp, 33e-6, 62e-12) : cxa1645TrapKernel(R, kp, 68e-6, 28e-12); lastR = R; lastS = gSys;
                logf("Codificador de la consola: trampa del brillo de %d muestras\n", rp + 1); }
            gP.rP = rp; memcpy(gP.kP, kp, sizeof(kp)); }
        else gP.rP = 0; }
    {   static double lastR = -1; static float kr[256]; static int rr = 0; static double s2 = 1;
        gP.rfOn = (isTV(gSys) && !cga && gP.cable == 0 && cfg.rf) ? 1 : 0;
        if (gP.rfOn) {
            if (R != lastR) { rr = rfKernel(R, kr, &s2); lastR = R; logf("Canal de RF: filtro de %d muestras\n", 2 * rr + 1); }
            gP.rR = rr; memcpy(gP.kR, kr, sizeof(kr));
            // S/N del video (negro a blanco = 1 / ruido eficaz) = grado TASO (portadora/ruido en RF) - 4 dB
            static const double TASO[4] = { 45, 35, 29, 25 };
            double snr = TASO[std::clamp(cfg.rfq, 0, 3)] - 4.0;
            gP.rfN = (float)(pow(10.0, -snr / 20.0) / sqrt(s2));
            gP.rfSeed = gFrameCount * 2654435761u;
        } else gP.rR = 0; }
    {   double t = (gP.cable != 2 ? cfg.tint : 0.0) * 3.141592653589793 / 180.0;
        gP.tintC = (float)cos(t); gP.tintS = (float)sin(t); }
    if (!gGameKnobs) { gBri = cfg.bri; gCon = cfg.con; }
    gP.tp1 = gCon / 100.0f; gP.tp2 = gBri / 100.0f;   // perillas de la tele (por juego): 1 IRE = 1/100 de negro a blanco
    demodMatrix(cga ? 0 : cfg.dec, gP.dm);   // la CGA va a un monitor, no a una tele
    gP.dm[6] = (isTV(gSys) && cfg.setup) ? 0.075f : 0.0f;
    // SVM: desplazamiento máximo ~1.4 mm en un tubo de 29" (bobina de 1.7 mm/A con 0.8 A, patentes de Thomson y
    // Matsushita) sobre unos 550 mm de ancho visible = 0.12 µs de la línea; subida del brillo 0.35 / ancho de banda
    // Dato: bobina de Videocolor/Thomson (US 5,223,769): ~1.7 mm/A, ~1.3 A como máximo, ~2.2 mm de desvío; el valor en µs
    // depende del ancho de cada tele (ver Cfg::svmUs y svmForInches)
    gP.svm = (isTV(gSys) && cfg.svm) ? (float)(cfg.svmUs * R) : 0.0f;
    gP.svmT = (float)(0.35 / std::max(cfg.bwY, 1.0f) * R);
    // ABL: límite 1.4 mA / (4 mA × 0.75 del tiempo con imagen) = 0.47 de luz media. Constante de tiempo 55 ms (compilación
    // 126): Sony US 3,980,822 da 50 a 60 ms para el limitador de corriente media, unos 3 o 4 campos (antes 0.1 s estimado).
    // Su segundo limitador, de picos (~50 µs, umbral mucho más alto), no se modela.
    gP.pr2 = 1.4f / (4.0f * 0.75f);
    { double fps = gAv.timing.fps > 1 ? gAv.timing.fps : 60.0; gP.pr3 = (float)(1.0 - exp(-1.0 / (fps * 0.055))); }
    if (cga) {
        static bool done = false; if (!done) { cgaConstants(false, gP.cgaP, gP.cgaK, gP.cgaM); done = true; }
        gP.framePhase = -(0.125f + gP.cgaM[3]);   // fase del decodificador, enganchada a la ráfaga de la CGA
    }
    {   // ganancia compleja del peine de 2 líneas: g = (1 - e^(-i·2π·φ)) / 2, con φ = avance de fase por línea
        double phi = gP.lineStep, gr = (1 - cos(-6.283185307179586 * phi)) / 2, gi = -sin(-6.283185307179586 * phi) / 2;
        double mag = sqrt(gr * gr + gi * gi); if (mag < 0.2) mag = 0.2;
        gP.q0 = (float)atan2(gi, gr); gP.q1 = (float)(1.0 / mag);
        double g3 = (1 - cos(6.283185307179586 * phi)) / 2; if (g3 < 0.2) g3 = 0.2;   // peine de 3 líneas: ganancia real
        gP.q2 = (float)(1.0 / g3);
    }
    gSpotTube = true;                                     // tele: punto medido; monitor de PC: punto de la tabla (RAR)
    bool pcMon = gSys == SYS_PC && !cga;
    if (gSpotTube) {
        float sH, sV; spotFor(cfg.gun, cfg.spotK, sH, sV);
        if (gSys == SYS_NAO) {
            // monitor de 31 kHz hecho para 640 × 480: mismo criterio que los monitores de PC (FWHM = 1.3 × separación
            // entre píxeles); área visible de un tubo de 29" supuesta en 520 × 390 mm
            double lineMm = 390.0 / (H * physLinesPerLine);
            sH = sV = (float)(1.3 * 520.0 / 640.0 / 2.3548 / lineMm * cfg.spotK);
        } else if (pcMon) {
            // FWHM = 1.3 × separación entre píxeles a la resolución del monitor; σ = FWHM / 2.3548, en líneas físicas
            const PcMonitor& M = PC_MONS[pcRgbMon(gPcMon) ? gPcMon : PCM_NEC3D];
            double lineMm = M.hMm / (H * physLinesPerLine);
            sH = sV = (float)(1.3 * M.wMm / M.maxH / 2.3548 / lineMm * cfg.spotK);
        }
        // modo 16:9: el punto es el mismo, pero las líneas quedan a 3/4 de su separación: medido en líneas, crece 4/3
        if (gWide16) { sH *= 4.0f / 3.0f; sV *= 4.0f / 3.0f; }
        // en 480i una línea del campo ocupa 2 filas de la imagen; el punto se mide en líneas del campo
        double pixPerLine = (isRetro2D(gSys) || pcMon) ? pixPerScan : pixPerScan / physLinesPerLine;
        gP.sig0 = (float)(sH * pixPerLine * spp); gP.pr1 = 1.0f; gP.bloom = cfg.spotMin;   // en modo físico, bloom lleva el tamaño mínimo del punto
        gP.rF = (int)ceilf(3.5f * std::max(gP.sig0 * 1.17f, 0.6f)); if (gP.rF > 127) gP.rF = 127;
        gSpotV = (float)(sV / physLinesPerLine); gVScale = (float)physLinesPerLine;
    } else {
        gP.sig0 = (float)(cfg.focus * pixPerScan * spp); gP.pr1 = 0.0f;
        gP.bloom = cfg.bloom;
        gP.rF = (int)ceilf(3.5f * std::max(gP.sig0 * (1.0f + 1.5f * gP.bloom), 0.6f)); if (gP.rF > 127) gP.rF = 127;
        gSpotV = 0.0f; gVScale = 1.0f;
    }
    gSigV = (float)(cfg.vert / physLinesPerLine);         // de líneas físicas a líneas de la imagen
    gFieldLines = H * physLinesPerLine;
}
// Tiempo de cada etapa de la cadena en la tarjeta (versión 74): marcas de tiempo de la GPU entre etapas, en 4 juegos
// que se leen unos cuadros después sin esperar. Se suman por etapa y se anotan en la línea de diagnóstico.
static const int CQ_SL = 4, CQ_MX = 16;
static ID3D11Query* gCqDis[CQ_SL] = {}; static ID3D11Query* gCqTs[CQ_SL][CQ_MX] = {};
static const char* gCqNm[CQ_SL][CQ_MX] = {}; static int gCqN[CQ_SL] = {}; static bool gCqPend[CQ_SL] = {};
static int gCqSlot = 0; static bool gCqOn = false;
static const char* gCqAccNm[CQ_MX] = {}; static double gCqAcc[CQ_MX] = {}; static int gCqAccN = 0, gCqFrames = 0;
static void cqPoll() {
    for (int s = 0; s < CQ_SL; s++) {
        if (!gCqPend[s]) continue;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj{};
        if (ctx->GetData(gCqDis[s], &dj, sizeof(dj), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) continue;
        UINT64 t[CQ_MX] = {}; bool ok = !dj.Disjoint && dj.Frequency;
        for (int i = 0; i < gCqN[s] && ok; i++) if (ctx->GetData(gCqTs[s][i], &t[i], sizeof(UINT64), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) ok = false;
        if (!ok) { if (dj.Frequency || dj.Disjoint) gCqPend[s] = false; continue; }
        for (int i = 1; i < gCqN[s]; i++) {
            double ms = (double)(t[i] - t[i - 1]) * 1000.0 / (double)dj.Frequency; int k = 0;
            while (k < gCqAccN && strcmp(gCqAccNm[k], gCqNm[s][i])) k++;
            if (k == gCqAccN && gCqAccN < CQ_MX) { gCqAccNm[k] = gCqNm[s][i]; gCqAcc[k] = 0; gCqAccN++; }
            if (k < gCqAccN) gCqAcc[k] += ms;
        }
        gCqFrames++; gCqPend[s] = false;
    }
}
static void cqStamp(const char* nm) {
    if (!gCqOn) return; int s = gCqSlot; if (gCqN[s] >= CQ_MX) return;
    ctx->End(gCqTs[s][gCqN[s]]); gCqNm[s][gCqN[s]] = nm; gCqN[s]++;
}
static void cqBegin() {
    gCqOn = false; if (!dev) return;
    cqPoll();
    int s = gCqSlot; if (gCqPend[s]) return;           // ese juego de marcas todavía no se leyó: este cuadro no se mide
    if (!gCqDis[s]) {
        D3D11_QUERY_DESC q{ D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }; dev->CreateQuery(&q, &gCqDis[s]);
        q.Query = D3D11_QUERY_TIMESTAMP; for (int i = 0; i < CQ_MX; i++) dev->CreateQuery(&q, &gCqTs[s][i]);
        if (!gCqDis[s]) return;
    }
    ctx->Begin(gCqDis[s]); gCqN[s] = 0; gCqOn = true; cqStamp("inicio");
}
static void cqEnd() { if (!gCqOn) return; ctx->End(gCqDis[gCqSlot]); gCqPend[gCqSlot] = true; gCqSlot = (gCqSlot + 1) % CQ_SL; gCqOn = false; }
static const char* passName(ID3D11ComputeShader* cs);
static void dispatchPass(ID3D11ComputeShader* cs, int src, int dst) {
    ID3D11ShaderResourceView* srvs[2] = { gHwFrame && gHwSRV ? gHwSRV : srvIn, src >= 0 ? tS[src] : nullptr };
    ctx->CSSetShader(cs, nullptr, 0);
    ctx->CSSetShaderResources(0, 2, srvs);
    ctx->CSSetUnorderedAccessViews(0, 1, &tU[dst], nullptr);
    ctx->Dispatch((gP.N + 63) / 64, gP.H, 1);
    ID3D11ShaderResourceView* nullS[2] = {}; ID3D11UnorderedAccessView* nullU = nullptr;
    ctx->CSSetShaderResources(0, 2, nullS); ctx->CSSetUnorderedAccessViews(0, 1, &nullU, nullptr);
    cqStamp(passName(cs));
}
static void processFrame() {
    gDrawDirty = true;
    CtxLock L;                                    // el contexto se comparte con los hilos de un núcleo por hardware
    if (gHwCore) ctx->ClearState();               // el núcleo pudo dejar cualquier estado puesto
    if (!gHwFrame) { if (gFW > INW) gFW = INW; if (gFH > INH) gFH = INH; }
    gDW = gFW; gDH = gFH;
    D3D11_MAPPED_SUBRESOURCE m;
    if (!gHwFrame && SUCCEEDED(ctx->Map(texIn, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        for (unsigned y = 0; y < gFH; y++) memcpy((uint8_t*)m.pData + y * m.RowPitch, &gFrame[(size_t)y * FMAXW], gFW * 4);
        ctx->Unmap(texIn, 0);
    }
    updateChain();
    gDW = gP.W; gDH = gP.H;          // tamaño del cuadro tal como lo ve la cadena (nativo con la tele nativa)
    if (gP.N > (unsigned)TW || gP.H > (unsigned)TH) {
        int w = std::max(TW, (int)((gP.N + 255) & ~255u)), h = std::max(TH, (int)((gP.H + 63) & ~63u));
        if (w > 16384) w = 16384;
        gPrevOk = false; gPrevN = 0;
        if (!makeChainTex(w, h)) { logf("Sin memoria de video para %dx%d\n", w, h); makeChainTex(4096, 1024); return; }
        logf("Texturas de la cadena: %dx%d\n", w, h);
        if (gP.N > (unsigned)TW || gP.H > (unsigned)TH) return;
    }
    cqBegin();
    ctx->UpdateSubresource(cbP, 0, nullptr, &gP, 0, 0);
    ctx->CSSetConstantBuffers(0, 1, &cbP);
    int encSrc = -1;
    if (gP.dac) {   // bordes del DAC de la consola, una línea por hilo, a la textura 2 (libre hasta la decodificación)
        ID3D11ShaderResourceView* srvs[2] = { gHwFrame && gHwSRV ? gHwSRV : srvIn, nullptr };
        ctx->CSSetShader(csDacS, nullptr, 0); ctx->CSSetShaderResources(0, 2, srvs);
        ctx->CSSetUnorderedAccessViews(0, 1, &tU[2], nullptr); ctx->Dispatch((gP.H + 63) / 64, 1, 1);
        ID3D11ShaderResourceView* nullS[2] = {}; ID3D11UnorderedAccessView* nullU = nullptr;
        ctx->CSSetShaderResources(0, 2, nullS); ctx->CSSetUnorderedAccessViews(0, 1, &nullU, nullptr);
        encSrc = 2; cqStamp("DAC");
    }
    if (gP.rP > 0 && gP.cable == 0) { dispatchPass(csEnc, encSrc, 1); dispatchPass(csPre, 1, 0); }   // codificador con filtro de brillo
    else dispatchPass(csEnc, encSrc, 0);
    if (gP.rfOn) { dispatchPass(csRfN, 0, 2); dispatchPass(csRfS, 2, 0); }   // canal de RF: nieve (a la textura 2, libre hasta la decodificación) y filtro del canal
    dispatchPass(csSep, 0, 1);
    dispatchPass(csDec, 1, 2);
    // el cuadro que estaba en pantalla pasa a ser el anterior (sigue brillando arriba mientras el haz baja)
    gPrevOk = gPrevN == gP.N && gPrevH == gP.H; gPrevN = gP.N; gPrevH = gP.H;
    gCur = gCur == 3 ? 4 : 3;
    if (gP.svm > 0) {
        // la textura 0 (señal) ya no se usa en este cuadro: guarda el desplazamiento del haz
        dispatchPass(csSvm, 2, 0);
        ctx->CSSetShaderResources(5, 1, &tS[0]);
    }
    {   static float lastMul = 1.0f;
        if (gTailMul != lastMul) { lastMul = gTailMul; logf("Curiosidad (no es física): persistencia del fósforo ×%.2f\n", gTailMul); } }
    bool tail = cfg.tail && gTailMul > 0 && gSpotTube && csTl && cbTl && tailTex();
    if (!tail) { dispatchPass(csBeam, 2, gCur); gTailOn = false; }
    else {
        // haz a la textura 1 (libre desde la decodificación) y la cola la lleva a la del cuadro actual
        dispatchPass(csBeam, 2, 1);
        { ID3D11ShaderResourceView* n = nullptr; ctx->CSSetShaderResources(5, 1, &n); }
        static int tlColor = -1;   // al cambiar de fósforos la cola empieza de nuevo
        bool rst = !gTailOn || tlN != gP.N || tlHh != gP.H || tlColor != (cfg.color == 5);
        tlColor = cfg.color == 5;
        bool hold = gTailHold && !rst;
        int in = hold ? 1 - tlCur : tlCur, out = hold ? tlCur : 1 - tlCur;
        double fps = gAv.timing.fps > 1 ? gAv.timing.fps : 60.0;
        CBTL c{};
        if (cfg.color == 5) {   // fósforos de 1953 (RCA CT-100): verde y rojo exponenciales, 10 % a los 25 y 28 ms
            c.ag[0] = 1; c.dg[0] = (float)exp(-1000.0 / fps / (25.0 / log(10.0) * gTailMul));
            c.ab[0] = 1; c.db[0] = (float)exp(-1000.0 / fps / (28.0 / log(10.0) * gTailMul)); c.p1 = 1;
        } else for (int i = 0; i < 4; i++) {
            float d = (float)exp(-1000.0 / fps / (TL_TAU[i] * gTailMul));
            c.ag[i] = TL_AG[i]; c.ab[i] = TL_AB[i]; c.dg[i] = d; c.db[i] = d;
        }
        c.rst = rst ? 1.0f : 0.0f;
        ctx->UpdateSubresource(cbTl, 0, nullptr, &c, 0, 0); ctx->CSSetConstantBuffers(8, 1, &cbTl);
        ID3D11ShaderResourceView* srvs[2] = { tlS[in * 2], tlS[in * 2 + 1] };
        ID3D11UnorderedAccessView* uavs[2] = { tlU[out * 2], tlU[out * 2 + 1] };
        ctx->CSSetShader(csTl, nullptr, 0);
        ctx->CSSetShaderResources(1, 1, &tS[1]); ctx->CSSetShaderResources(13, 2, srvs);
        ctx->CSSetUnorderedAccessViews(0, 1, &tU[gCur], nullptr); ctx->CSSetUnorderedAccessViews(3, 2, uavs, nullptr);
        ctx->Dispatch((gP.N + 63) / 64, gP.H, 1);
        ID3D11ShaderResourceView* nS[2] = {}; ID3D11UnorderedAccessView* nU[2] = {};
        ctx->CSSetShaderResources(1, 1, nS); ctx->CSSetShaderResources(13, 2, nS);
        ctx->CSSetUnorderedAccessViews(0, 1, nU, nullptr); ctx->CSSetUnorderedAccessViews(3, 2, nU, nullptr);
        cqStamp("cola del fósforo");
        tlCur = out; tlN = gP.N; tlHh = gP.H; gTailOn = true;
    }
    { ID3D11ShaderResourceView* n = nullptr; ctx->CSSetShaderResources(5, 1, &n); }
    if (cfg.abl && gSpotTube && ablUAV && gP.H <= 4096) {
        // limitador de corriente: luz media del cuadro ya dibujado, y la ganancia filtrada en el tiempo
        ctx->CSSetShaderResources(1, 1, &tS[gCur]); ctx->CSSetUnorderedAccessViews(1, 1, &ablUAV, nullptr);
        ctx->CSSetShader(csAblR, nullptr, 0); ctx->Dispatch((gP.H + 63) / 64, 1, 1); cqStamp("limitador (filas)");
        ctx->CSSetShader(csAblS, nullptr, 0); ctx->Dispatch(1, 1, 1); cqStamp("limitador (suma)");
        ID3D11ShaderResourceView* n = nullptr; ID3D11UnorderedAccessView* nu = nullptr;
        ctx->CSSetShaderResources(1, 1, &n); ctx->CSSetUnorderedAccessViews(1, 1, &nu, nullptr);
    }
    if (cfg.halo && gSpotTube && haloUAV[1] && cbH) {
        // halación: imagen reducida y convolución con el anillo (celdas en altos de imagen, con la proporción mostrada)
        static CBH hb{}; static double lastA = -1;
        double asp = gDispAspect > 0.5 ? gDispAspect : 4.0 / 3.0;
        double hk = gWide16 ? 0.75 : 1.0;   // el anillo se mide en altos del tubo; en 16:9 la imagen ocupa 3/4 del alto
        bool pcm = gSys == SYS_PC && pcRgbMon(gPcMon);
        double r0 = pcm ? 0.043 * 405.6 / PC_MONS[gPcMon].hMm : 0.043, T = pcm ? 0.46 : 0.55;
        double ka = asp + hk + r0 * 7 + T * 3;
        if (ka != lastA) { hb.w = HALO_W; hb.h = HALO_H; hb.r = haloKernel(hk * asp / HALO_W, hk / HALO_H, hb.k, r0, T); lastA = ka; }
        ctx->UpdateSubresource(cbH, 0, nullptr, &hb, 0, 0); ctx->CSSetConstantBuffers(3, 1, &cbH);
        ID3D11ShaderResourceView* n = nullptr; ID3D11UnorderedAccessView* nu = nullptr;
        ctx->CSSetShaderResources(1, 1, &tS[gCur]); ctx->CSSetUnorderedAccessViews(2, 1, &haloUAV[0], nullptr);
        ctx->CSSetShader(csHD, nullptr, 0); ctx->Dispatch((HALO_W + 7) / 8, (HALO_H + 7) / 8, 1); cqStamp("halación (reducir)");
        ctx->CSSetUnorderedAccessViews(2, 1, &nu, nullptr); ctx->CSSetShaderResources(1, 1, &n);
        ctx->CSSetShaderResources(9, 1, &haloSRV[0]); ctx->CSSetUnorderedAccessViews(2, 1, &haloUAV[1], nullptr);
        ctx->CSSetShader(csHL, nullptr, 0); ctx->Dispatch((HALO_W + 7) / 8, (HALO_H + 7) / 8, 1); cqStamp("halación (anillo)");
        ctx->CSSetUnorderedAccessViews(2, 1, &nu, nullptr); ctx->CSSetShaderResources(9, 1, &n);
        gHaloOk = true;
    } else gHaloOk = false;
    cqEnd();
}
static const char* passName(ID3D11ComputeShader* cs) {
    return cs == csEnc ? "codificador" : cs == csPre ? "filtro de brillo" : cs == csRfN ? "nieve de RF" : cs == csRfS ? "canal de RF" :
           cs == csSep ? "separador" : cs == csDec ? "decodificador" : cs == csSvm ? "SVM" : cs == csBeam ? "haz" : "otra";
}
// MTF de la función de dispersión de línea de Westheimer (x en minutos de arco): 0.47 e^(-3.3x²) + 0.53 e^(-0.93|x|)
static double westheimerMtf(double f) {   // f en ciclos por minuto de arco, normalizada a 1 en f = 0
    const double pi = 3.141592653589793;
    double g = 0.47 * sqrt(pi / 3.3) * exp(-pi * pi * f * f / 3.3), e = 0.53 * 2 * 0.93 / (0.93 * 0.93 + 4 * pi * pi * f * f);
    return (g + e) / (0.47 * sqrt(pi / 3.3) + 0.53 * 2 / 0.93);
}
// Núcleo que falta, en píxeles del monitor: H(f) = MTF del ojo frente a la tele / MTF del ojo frente al monitor.
// pxLine = píxeles del monitor por línea del campo; mmPx = mm por píxel del monitor. Devuelve el radio (0 = nada).
static int eyeKernel(double pxLine, double mmPx, float* k) {
    double pitchTv = gView.tvIn * 25.4 * 0.6 / 225.0;           // separación entre líneas en la tele: ~225 líneas en el alto visible
    if (gWide16) pitchTv *= 0.75;                                  // modo 16:9 de la tele: las mismas líneas en 3/4 del alto
    double distTv = gView.sofaM * 1000.0;
    if (gSys == SYS_PC && pcRgbMon(gPcMon)) {
        // monitor de PC: sus líneas en su alto visible, mirado desde el escritorio a la misma distancia que el tuyo
        pitchTv = PC_MONS[gPcMon].hMm / std::max(1.0, gFieldLines); distTv = gView.deskCm * 10.0;
    }
    double aT = pitchTv / distTv * 10800.0 / 3.141592653589793;   // minutos de arco por línea
    double aM = pxLine * mmPx / (gView.deskCm * 10.0) * 10800.0 / 3.141592653589793;
    if (!gView.on || aM <= aT * 1.02 || pxLine < 1) return 0;   // si en tu monitor las líneas se ven más chicas, no hay nada que agregar
    double h[513]; const int NF = 512;
    for (int i = 0; i <= NF; i++) { double fl = (0.5 * i / NF) * pxLine; h[i] = westheimerMtf(fl / aT) / westheimerMtf(fl / aM); }
    double kk[64]; for (int n = 0; n < 64; n++) { double a = h[0] * 0.5 + h[NF] * 0.5 * cos(3.141592653589793 * n); for (int i = 1; i < NF; i++) a += h[i] * cos(2 * 3.141592653589793 * (0.5 * i / NF) * n); kk[n] = a / NF; }
    int r = 63; while (r > 0 && fabs(kk[r]) < 1e-4 * kk[0]) r--;
    double sum = kk[0]; for (int n = 1; n <= r; n++) sum += 2 * kk[n];
    for (int n = -r; n <= r; n++) k[n + r] = (float)(kk[abs(n)] / sum);
    return r;
}
static void ensureEyeTex(int w, int h) {
    if (w == eyeW && h == eyeH && eyeTex[0]) return;
    for (int i = 0; i < 2; i++) { if (eyeRTV[i]) eyeRTV[i]->Release(); if (eyeSRV[i]) eyeSRV[i]->Release(); if (eyeTex[i]) eyeTex[i]->Release(); eyeRTV[i] = nullptr; eyeSRV[i] = nullptr; eyeTex[i] = nullptr; }
    D3D11_TEXTURE2D_DESC d{}; d.Width = w; d.Height = h; d.MipLevels = 1; d.ArraySize = 1; d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    d.SampleDesc.Count = 1; d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    for (int i = 0; i < 2; i++) { dev->CreateTexture2D(&d, nullptr, &eyeTex[i]); if (eyeTex[i]) { dev->CreateShaderResourceView(eyeTex[i], nullptr, &eyeSRV[i]); dev->CreateRenderTargetView(eyeTex[i], nullptr, &eyeRTV[i]); } }
    eyeW = w; eyeH = h;
}
static void drawReal();
static double qpcMs();
// Tiempo de la tarjeta para la imagen completa (marcas de tiempo de D3D11, leídas sin esperar unos cuadros
// después): si pasa de un refresco del monitor, ese refresco se pierde. Se anota en el registro.
static ID3D11Query *gTqDis[4] = {}, *gTqA[4] = {}, *gTqB[4] = {}; static int gTqW = 0, gTqPend[4] = {};
static double gGpuMsSum = 0, gGpuMsMax = 0; static int gGpuMsN = 0;
// tiempo de la tarjeta de cada presentación, por número de presentación (para las trazas de refrescos perdidos)
static unsigned gPresN = 0, gTqPid[4] = {}; static float gGpuRing[32];
static void gpuTimeBegin() {
    int i = gTqW & 3; if (gTqPend[i]) return;
    if (!gTqDis[i]) { D3D11_QUERY_DESC q{ D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }; dev->CreateQuery(&q, &gTqDis[i]); q.Query = D3D11_QUERY_TIMESTAMP; dev->CreateQuery(&q, &gTqA[i]); dev->CreateQuery(&q, &gTqB[i]); }
    if (!gTqDis[i] || !gTqA[i] || !gTqB[i]) return;
    ctx->Begin(gTqDis[i]); ctx->End(gTqA[i]); gTqPend[i] = 1; gTqPid[i] = gPresN;
}
static void gpuTimeEnd() {
    int i = gTqW & 3; if (gTqPend[i] != 1) return;
    ctx->End(gTqB[i]); ctx->End(gTqDis[i]); gTqPend[i] = 2; gTqW++;
}
static void gpuTimePoll() {
    for (int i = 0; i < 4; i++) if (gTqPend[i] == 2) {
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj; UINT64 a, b;
        if (ctx->GetData(gTqDis[i], &dj, sizeof(dj), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) continue;
        if (ctx->GetData(gTqA[i], &a, sizeof(a), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK || ctx->GetData(gTqB[i], &b, sizeof(b), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) continue;
        if (!dj.Disjoint && dj.Frequency) { double ms = (double)(b - a) * 1000.0 / (double)dj.Frequency; gGpuMsSum += ms; gGpuMsN++; if (ms > gGpuMsMax) gGpuMsMax = ms; gGpuRing[gTqPid[i] & 31] = (float)ms; }
        gTqPend[i] = 0;
    }
}
static bool writeFile(const std::wstring& p, const void* d, size_t n);
static void setTitle(const wchar_t* extra);
// Captura: la imagen tal como sale (con tubo, ojo y todo), recortada a su rectángulo, en PNG, en Imágenes\Retro
// Perceptual. Con el barrido del haz, cada refresco muestra solo una franja: la captura se dibuja aparte con la
// imagen entera y el brillo de lo que se ve (el promedio del barrido es el brillo elegido para él).
static bool lupaShot(std::vector<uint8_t>& rgb, int& n);
static void takeShot(ID3D11Texture2D* bb) {
    if (!bb || !gLoaded) return;
    int sk = gBeamK, ss = gBeamSub; float sd = gBeamDim;
    if (gBeamK > 0) { gBeamK = 0; gBeamDim = cfg.gain; }
    // en HDR la pantalla es scRGB: la captura se dibuja aparte en SDR (el blanco de la imagen = blanco del PNG)
    D3D11_TEXTURE2D_DESC d0; bb->GetDesc(&d0); ID3D11Texture2D* sdr = nullptr; ID3D11RenderTargetView* sdrRtv = nullptr;
    if (d0.Format != DXGI_FORMAT_B8G8R8A8_UNORM) {
        D3D11_TEXTURE2D_DESC t{}; t.Width = d0.Width; t.Height = d0.Height; t.MipLevels = 1; t.ArraySize = 1; t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &sdr))) dev->CreateRenderTargetView(sdr, nullptr, &sdrRtv);
        if (!sdrRtv) { if (sdr) sdr->Release(); gBeamK = sk; gBeamSub = ss; gBeamDim = sd; return; }
        gOffRtv = sdrRtv; gOffW = (int)d0.Width; gOffH = (int)d0.Height; bb = sdr;
    }
    drawReal();
    if (sdrRtv) { gOffRtv = nullptr; gOffW = gOffH = 0; }
    std::vector<uint8_t> luRgb; int luN = 0; bool luOk = lupaShot(luRgb, luN);   // con la lupa puesta, también ella (otro archivo)
    gBeamK = sk; gBeamSub = ss; gBeamDim = sd;
    D3D11_TEXTURE2D_DESC d; bb->GetDesc(&d);
    D3D11_TEXTURE2D_DESC t = d; t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.MiscFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* st = nullptr; if (FAILED(dev->CreateTexture2D(&t, nullptr, &st)) || !st) return;
    std::vector<uint8_t> rgb;
    LONG x0 = std::max<LONG>(0, gImgRc.left), y0 = std::max<LONG>(0, gImgRc.top);
    LONG x1 = std::min<LONG>((LONG)d.Width, gImgRc.right), y1 = std::min<LONG>((LONG)d.Height, gImgRc.bottom);
    int W = x1 - x0, H = y1 - y0;
    {   CtxLock L; ctx->CopyResource(st, bb);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (W > 0 && H > 0 && SUCCEEDED(ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
            rgb.resize((size_t)W * H * 3);
            for (int y = 0; y < H; y++) {
                const uint8_t* r = (const uint8_t*)m.pData + (size_t)(y + y0) * m.RowPitch + (size_t)x0 * 4;
                uint8_t* o = &rgb[(size_t)y * W * 3];
                for (int x = 0; x < W; x++) { o[3 * x] = r[4 * x + 2]; o[3 * x + 1] = r[4 * x + 1]; o[3 * x + 2] = r[4 * x]; }   // BGRA a RGB
            }
            ctx->Unmap(st, 0);
        }
    }
    st->Release();
    if (sdrRtv) { sdrRtv->Release(); sdr->Release(); gDrawDirty = true; }
    drawReal();   // lo que se presenta sigue siendo la franja del barrido
    if (rgb.empty()) return;
    size_t len = 0; void* png = tdefl_write_image_to_png_file_in_memory_ex(rgb.data(), W, H, 3, &len, 6, MZ_FALSE);
    if (!png) return;
    PWSTR pics = nullptr; std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, 0, nullptr, &pics)) && pics) { dir = pics; CoTaskMemFree(pics); } else dir = gDataDir;
    dir += L"\\Retro Perceptual"; CreateDirectoryW(dir.c_str(), nullptr);
    SYSTEMTIME tm; GetLocalTime(&tm);
    wchar_t ts[64]; swprintf(ts, 64, L" %04d-%02d-%02d %02d-%02d-%02d", tm.wYear, tm.wMonth, tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);
    std::wstring f = dir + L"\\" + gRomBase + ts + L".png";
    bool ok = writeFile(f, png, len); mz_free(png);
    if (ok && luOk) {
        size_t l2 = 0; void* p2 = tdefl_write_image_to_png_file_in_memory_ex(luRgb.data(), luN, luN, 3, &l2, 6, MZ_FALSE);
        if (p2) {
            wchar_t zt[32]; swprintf(zt, 32, L" lupa %dx", gLupaZ);
            std::wstring f2 = dir + L"\\" + gRomBase + ts + zt + L".png";
            if (writeFile(f2, p2, l2)) logf("Captura de la lupa: %s (%dx%d, aumento %d)\n", toUtf8(f2).c_str(), luN, luN, gLupaZ); else luOk = false;
            mz_free(p2);
        } else luOk = false;
    }
    static std::wstring msg; msg = ok ? (luOk ? T(L"captura y lupa guardadas en Imágenes\\Retro Perceptual") : T(L"captura guardada en Imágenes\\Retro Perceptual")) : T(L"no se pudo guardar la captura");
    gMsg = msg; gMsgUntil = GetTickCount() + 2500; setTitle(msg.c_str());
    if (ok) logf("Captura: %s (%dx%d)\n", toUtf8(f).c_str(), W, H);
}
// Texto blanco sobre un recuadro oscuro semitransparente (alfa premultiplicado), en letra monoespaciada
static void ovBuild(int screenH, const std::wstring& text) {
    if (ovSRV) { ovSRV->Release(); ovSRV = nullptr; } if (ovTex) { ovTex->Release(); ovTex = nullptr; }
    int fs = std::max(14, screenH / 60); ovFs = fs;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT f = CreateFontW(-fs, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, L"Consolas");
    HGDIOBJ of = SelectObject(dc, f);
    RECT r{ 0, 0, 0, 0 }; DrawTextW(dc, text.c_str(), -1, &r, DT_CALCRECT | DT_NOPREFIX | DT_LEFT);
    int pad = fs * 2 / 3, w = r.right + 2 * pad, h = r.bottom + 2 * pad;
    BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bm && bits) {
        HGDIOBJ ob = SelectObject(dc, bm);
        memset(bits, 0, (size_t)w * h * 4);
        SetTextColor(dc, RGB(255, 255, 255)); SetBkMode(dc, TRANSPARENT);
        RECT tr{ pad, pad, w - pad, h - pad }; DrawTextW(dc, text.c_str(), -1, &tr, DT_NOPREFIX | DT_LEFT);
        GdiFlush();
        uint8_t* px = (uint8_t*)bits;
        for (int i = 0; i < w * h; i++) {
            float l = std::max({ px[4 * i], px[4 * i + 1], px[4 * i + 2] }) / 255.0f, a = 0.62f + 0.38f * l;
            uint8_t v = (uint8_t)lroundf(l * 255.0f);
            px[4 * i] = v; px[4 * i + 1] = v; px[4 * i + 2] = v; px[4 * i + 3] = (uint8_t)lroundf(a * 255.0f);
        }
        D3D11_TEXTURE2D_DESC td{}; td.Width = w; td.Height = h; td.MipLevels = 1; td.ArraySize = 1; td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_IMMUTABLE; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA sd{ bits, (UINT)(w * 4), 0 };
        if (SUCCEEDED(dev->CreateTexture2D(&td, &sd, &ovTex)) && ovTex) dev->CreateShaderResourceView(ovTex, nullptr, &ovSRV);
        ovW = w; ovH = h;
        SelectObject(dc, ob); DeleteObject(bm);
    }
    SelectObject(dc, of); DeleteObject(f); DeleteDC(dc);
    gOvDirty = false;
}
static void ovDraw(ID3D11Texture2D* bb) {
    if (!psOv || !blendOv || !cbO || !rtv || !bb) return;
    D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd);
    CtxLock lk; hdBind(false);
    // en pantalla completa, fuera de la cámara lenta, el recuadro muestra los avisos que en ventana van en el título
    static std::wstring built; const std::wstring want = gSlowMo ? gOvText : (GetTickCount() < gMsgUntil && !gMsg.empty()) ? gMsg : gStatsOv;
    if (want != built) { built = want; gOvDirty = true; }
    if (gOvDirty || !ovSRV) ovBuild((int)bd.Height, want);
    if (!ovSRV) return;
    float m = (float)std::max(12, (int)bd.Height / 70);
    float o[4] = { m, m, 0, 0 }; ctx->UpdateSubresource(cbO, 0, nullptr, o, 0, 0);
    D3D11_VIEWPORT vp{ m, m, (float)ovW, (float)ovH, 0, 1 }; ctx->RSSetViewports(1, &vp);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    float bf[4] = { 0, 0, 0, 0 }; ctx->OMSetBlendState(blendOv, bf, 0xffffffff);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(vs, nullptr, 0); ctx->PSSetShader(psOv, nullptr, 0);
    ctx->PSSetConstantBuffers(4, 1, &cbO); ctx->PSSetShaderResources(10, 1, &ovSRV);
    ctx->Draw(3, 0);
    ID3D11ShaderResourceView* n = nullptr; ctx->PSSetShaderResources(10, 1, &n);
    ctx->OMSetBlendState(nullptr, bf, 0xffffffff);
}
// Rótulo con la tele y el cable (compilación 110): abajo a la izquierda, unos 4 s después de cambiarlos, para que se
// lea qué se está viendo; se va solo. Va en la imagen (también en «grabar lo que ves», a diferencia de los avisos).
static std::wstring infoLabel();
static ID3D11Texture2D* lbTex = nullptr; static ID3D11ShaderResourceView* lbSRV = nullptr; static int lbW = 0, lbH = 0;
static void labelDraw(ID3D11Texture2D* bb) {
    if (!gLoaded || GetTickCount() >= gInfoUntil || !psOv || !blendOv || !cbO || !rtv || !bb) return;
    D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd);
    CtxLock lk; hdBind(false);
    static std::wstring built; static UINT builtH = 0;
    std::wstring want = infoLabel();
    if (want != built || builtH != bd.Height || !lbSRV) {
        // ovBuild arma la textura del recuadro de avisos: se usa prestada y se devuelve la de los avisos como estaba
        ID3D11Texture2D* t = ovTex; ID3D11ShaderResourceView* v = ovSRV; int w = ovW, h = ovH, fs = ovFs; bool d = gOvDirty;
        ovTex = nullptr; ovSRV = nullptr;
        ovBuild((int)bd.Height, want);
        if (lbSRV) lbSRV->Release(); if (lbTex) lbTex->Release();
        lbTex = ovTex; lbSRV = ovSRV; lbW = ovW; lbH = ovH;
        ovTex = t; ovSRV = v; ovW = w; ovH = h; ovFs = fs; gOvDirty = d;
        built = want; builtH = bd.Height;
    }
    if (!lbSRV) return;
    float m = (float)std::max(12, (int)bd.Height / 70), x = m, y = (float)bd.Height - lbH - m;
    float o[4] = { x, y, 0, 0 }; ctx->UpdateSubresource(cbO, 0, nullptr, o, 0, 0);
    D3D11_VIEWPORT vp{ x, y, (float)lbW, (float)lbH, 0, 1 }; ctx->RSSetViewports(1, &vp);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    float bf[4] = { 0, 0, 0, 0 }; ctx->OMSetBlendState(blendOv, bf, 0xffffffff);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(vs, nullptr, 0); ctx->PSSetShader(psOv, nullptr, 0);
    ctx->PSSetConstantBuffers(4, 1, &cbO); ctx->PSSetShaderResources(10, 1, &lbSRV);
    ctx->Draw(3, 0);
    ID3D11ShaderResourceView* n = nullptr; ctx->PSSetShaderResources(10, 1, &n);
    ctx->OMSetBlendState(nullptr, bf, 0xffffffff);
}
// Lupa (versión 103): se dibuja encima de la imagen ya guardada en gCacheTex (que no la lleva), así moverla no obliga
// a recalcular la cadena de la tele. Centrada en el ratón y siempre dentro de la ventana.
// Desde la compilación 114 la lupa no agranda los píxeles de la pantalla: vuelve a calcular la última etapa del tubo
// (perfil del haz, rejilla de fósforo, cámara lenta, F8) para su cuadrado con tantos píxeles como dé el aumento. Así la
// rejilla aparece también en los tubos de máscara fina, donde a tamaño normal no cabe (menos de 2.5 píxeles por
// terna): con lupa el ojo sí la ve, como al acercarse al vidrio. Dentro de la lupa no hay desenfoque del ojo.
static bool lupaGeom(float& x0, float& y0, float& side, float& cx, float& cy) {
    if (!gLupa || !gLoaded) return false;
    POINT pt; if (!GetCursorPos(&pt) || !ScreenToClient(gWnd, &pt)) return false;
    RECT rc; GetClientRect(gWnd, &rc);
    if (pt.x < 0 || pt.y < 0 || pt.x >= rc.right || pt.y >= rc.bottom) return false;
    side = floorf(std::min(rc.right, rc.bottom) * 0.32f);
    if (side < 8) return false;
    x0 = std::clamp((float)pt.x - side / 2, 0.0f, std::max(0.0f, rc.right - side)); y0 = std::clamp((float)pt.y - side / 2, 0.0f, std::max(0.0f, rc.bottom - side));
    // el punto bajo el ratón queda en el centro de la lupa; cerca del borde la lupa no sale de la ventana y el centro se corre
    cx = (float)pt.x + (x0 + side / 2 - pt.x) / gLupaZ; cy = (float)pt.y + (y0 + side / 2 - pt.y) / gLupaZ;
    return true;
}
// Textura de un tamaño y formato (se rehace si cambian)
struct LuTex { ID3D11Texture2D* t = nullptr; ID3D11RenderTargetView* r = nullptr; ID3D11ShaderResourceView* s = nullptr; UINT n = 0; DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN; };
static bool luEnsure(LuTex& x, UINT n, DXGI_FORMAT f, bool srv) {
    if (x.t && x.n == n && x.f == f) return true;
    if (x.s) x.s->Release(); if (x.r) x.r->Release(); if (x.t) x.t->Release(); x = LuTex{};
    D3D11_TEXTURE2D_DESC d{}; d.Width = d.Height = n; d.MipLevels = d.ArraySize = 1; d.Format = f; d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT; d.BindFlags = D3D11_BIND_RENDER_TARGET | (srv ? D3D11_BIND_SHADER_RESOURCE : 0);
    if (FAILED(dev->CreateTexture2D(&d, nullptr, &x.t)) || FAILED(dev->CreateRenderTargetView(x.t, nullptr, &x.r)) ||
        (srv && FAILED(dev->CreateShaderResourceView(x.t, nullptr, &x.s)))) {
        if (x.s) x.s->Release(); if (x.r) x.r->Release(); if (x.t) x.t->Release(); x = LuTex{}; return false;
    }
    x.n = n; x.f = f; return true;
}
static void lupaRender(ID3D11RenderTargetView* r, float side, float cx, float cy, bool sdr) {
    gLuRtv = r; gLuSide = side; gLuCx = cx; gLuCy = cy; gLuZ = (float)gLupaZ; gLuSdr = sdr;
    drawReal();
    gLuRtv = nullptr;
}
// Para F12: el cuadrado de la lupa, sin marco, en SDR (como la captura), leído a RGB
static bool lupaShot(std::vector<uint8_t>& rgb, int& n) {
    float x0, y0, side, cx, cy;
    if (!gP.spp || !lupaGeom(x0, y0, side, cx, cy)) return false;
    LuTex t; if (!luEnsure(t, (UINT)side, DXGI_FORMAT_B8G8R8A8_UNORM, false)) return false;
    bool ok = false; n = (int)side;
    {   CtxLock L;
        lupaRender(t.r, side, cx, cy, true);
        D3D11_TEXTURE2D_DESC d; t.t->GetDesc(&d); d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        ID3D11Texture2D* st = nullptr;
        if (SUCCEEDED(dev->CreateTexture2D(&d, nullptr, &st)) && st) {
            ctx->CopyResource(st, t.t);
            D3D11_MAPPED_SUBRESOURCE m{};
            if (SUCCEEDED(ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
                rgb.resize((size_t)n * n * 3);
                for (int y = 0; y < n; y++) {
                    const uint8_t* r = (const uint8_t*)m.pData + (size_t)y * m.RowPitch; uint8_t* o = &rgb[(size_t)y * n * 3];
                    for (int x = 0; x < n; x++) { o[3 * x] = r[4 * x + 2]; o[3 * x + 1] = r[4 * x + 1]; o[3 * x + 2] = r[4 * x]; }
                }
                ctx->Unmap(st, 0); ok = true;
            }
            st->Release();
        }
    }
    t.r->Release(); t.t->Release();
    return ok;
}
static LuTex gLuView;
static void lupaDraw() {
    if (!psLu || !cbLu || !rtv) return;
    float x0, y0, side, cx, cy;
    if (!lupaGeom(x0, y0, side, cx, cy)) return;
    RECT rc; GetClientRect(gWnd, &rc);
    CtxLock lk;
    ID3D11ShaderResourceView* src = gCacheSRV;
    float c[8] = { x0, y0, side, (float)gLupaZ, cx, cy, (float)rc.right, (float)rc.bottom };
    if (gP.spp) {   // redibujar el cuadrado en el formato de la pantalla (scRGB con HDR)
        DXGI_FORMAT fmt = DXGI_FORMAT_B8G8R8A8_UNORM;
        { ID3D11Resource* res = nullptr; rtv->GetResource(&res); if (res) { D3D11_TEXTURE2D_DESC d; ((ID3D11Texture2D*)res)->GetDesc(&d); fmt = d.Format; res->Release(); } }
        if (luEnsure(gLuView, (UINT)side, fmt, true)) {
            lupaRender(gLuView.r, side, cx, cy, false);
            src = gLuView.s;
            float c2[8] = { x0, y0, side, 1.0f, side / 2, side / 2, side, side };   // el cuadrado ya viene ampliado: copia 1:1
            memcpy(c, c2, sizeof(c));
        }
    }
    if (!src) return;
    hdBind(false);
    ctx->UpdateSubresource(cbLu, 0, nullptr, c, 0, 0);
    D3D11_VIEWPORT vp{ x0, y0, side, side, 0, 1 }; ctx->RSSetViewports(1, &vp);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(vs, nullptr, 0); ctx->PSSetShader(psLu, nullptr, 0);
    ctx->PSSetConstantBuffers(5, 1, &cbLu); ctx->PSSetShaderResources(11, 1, &src);
    ctx->Draw(3, 0);
    ID3D11ShaderResourceView* n = nullptr; ctx->PSSetShaderResources(11, 1, &n);
}
static void draw() {
    {   static DWORD tHdr = 0;   // ¿cambió el HDR de Windows, o la ventana pasó a otro monitor? (cada segundo)
        if (gHdrRecheck || GetTickCount() - tHdr > 1000) { tHdr = GetTickCount(); gHdrRecheck = false; hdrCheck(); } }
    ID3D11Texture2D* bb = nullptr;
    swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
    if (gShotReq) { gShotReq = false; takeShot(bb); gDrawDirty = true; }
    static float lastDim = 1.0f;
    static bool lastLabel = false; bool labelNow = gLoaded && GetTickCount() < gInfoUntil;
    bool need = gDrawDirty || !gCacheTex || gBeamK > 0 || gBeamDim != lastDim || qpcMs() - gLastRender > 250.0 || labelNow != lastLabel;
    lastLabel = labelNow;
    if (!need && bb) { { CtxLock lk; ctx->CopyResource(bb, gCacheTex); } lupaDraw(); scrCapture(bb); bb->Release(); return; }
    { CtxLock lk; gpuTimePoll(); gpuTimeBegin(); }
    drawReal();
    // mientras se graba lo que ves, los avisos van solo al título (no salen en el video)
    if (!gScrOn && ((gSlowMo && gOvShow && gLoaded) || (gFull && !gSlowMo && ((GetTickCount() < gMsgUntil && !gMsg.empty()) || (gLoaded && !gStatsOv.empty()))))) ovDraw(bb);
    labelDraw(bb);
    { CtxLock lk; gpuTimeEnd(); }
    gDrawDirty = false; lastDim = gBeamDim; gLastRender = qpcMs();
    if (bb) {
        if (!gCacheTex) { D3D11_TEXTURE2D_DESC d; bb->GetDesc(&d); d.BindFlags = D3D11_BIND_SHADER_RESOURCE; d.MiscFlags = 0; d.Usage = D3D11_USAGE_DEFAULT; d.CPUAccessFlags = 0;
                          if (FAILED(dev->CreateTexture2D(&d, nullptr, &gCacheTex))) { d.BindFlags = 0; dev->CreateTexture2D(&d, nullptr, &gCacheTex); }   // sin lupa, pero la copia sigue
                          else dev->CreateShaderResourceView(gCacheTex, nullptr, &gCacheSRV); }
        if (gCacheTex) { CtxLock lk; ctx->CopyResource(gCacheTex, bb); }
        lupaDraw();
        scrCapture(bb);
        bb->Release();
    }
}
// Rejilla de fósforo por perfil (versión 93): cuántos píxeles del monitor ocupa cada terna. Basta la imagen en píxeles
// y el tubo en mm (alto visible = 0.6 × diagonal visible en 4:3); no hace falta el tamaño del monitor. Por debajo de
// 2.5 píxeles por terna no se dibuja: los tres colores no caben y solo saldría moiré (y a su distancia de uso esas
// máscaras finas tampoco se veían). Ranuras: paso vertical 0.75 mm (el del tubo de la Nanao MS-2930; 0.6 a 1.0 mm en
// tubos de tele, patente US6570310) y puente de 0.2 del paso (0.142 mm con 0.600 de paso, US6781301).
static double grCov(double a, double lo, double hi, double P) {
    double s = 0;
    for (int j = -1; j <= 1; j++) s += std::max(0.0, std::min(a + 1, hi + j * P) - std::max(a, lo + j * P));
    return s;
}
// Máscara de puntos en triángulo (monitores de DOS desde la compilación 115; la RCA CT-100 desde la 132): pitch es el
// paso de puntos (distancia en diagonal entre dos puntos del mismo color) y pxmm, píxeles por mm del tubo
static void dotMaskParams(CBF& f, double pitch, double pxmm, bool quiet) {
    // Las filas de puntos van cada medio paso y el dibujo se redondea a píxeles enteros para que no lata contra la
    // pantalla (la fila se repite cada 3 puntos, rojo, azul, verde; en vertical, cada paso). Hasta la compilación 132 se
    // apagaba con filas de menos de 2.5 píxeles; el muestreo por área a tamaño real deja franjas de moiré de 5 a 7 % de
    // brillo (prueba de la 133), así que desde la 133 se dibuja redondeado si las filas quedan en 2 píxeles o más y el
    // redondeo cambia el tamaño 15 % como mucho (filas y terna horizontal). Si no, se apaga: solo con la lupa.
    double rowsE = pitch * pxmm / 2, X3e = 3 * pitch / sqrt(3.0) * pxmm;
    double rowsI = std::max(1.0, floor(rowsE + 0.5)), X3 = std::max(3.0, floor(X3e + 0.5));
    double eR = rowsI / rowsE - 1, eX = X3 / X3e - 1;
    bool fits = rowsI >= 2 && fabs(eR) <= 0.15 && fabs(eX) <= 0.15;
    static double lastD = -1;
    if (!quiet && fabs(rowsE - lastD) > 0.01) { lastD = rowsE;
        logf("máscara de puntos: filas a %.2f píxeles, dibujadas a %.0f (%+.0f %%), terna horizontal %.2f a %.0f (%+.0f %%)%s\n",
             rowsE, rowsI, eR * 100, X3e, X3, eX * 100, fits ? "" : " (no cabe: apagada)"); }
    if (!fits) return;
    double Vp = 2 * rowsI;
    double d = X3 / 3, r = sqrt(0.6 * d * (Vp / 2) / 3.14159265358979);
    // promedio y pico de la cobertura por píxel, con el mismo muestreo de 4 × 4 que la tarjeta
    double sum = 0, peak = 0; int np = 0;
    for (int ty = 0; ty < (int)Vp; ty++) for (int tx = 0; tx < (int)X3; tx++) {
        double cov[3] = { 0, 0, 0 };
        for (int sy = 0; sy < 4; sy++) for (int sx = 0; sx < 4; sx++) {
            double qx = tx + (sx + 0.5) / 4, qy = ty + (sy + 0.5) / 4, k0 = floor(qy / (Vp / 2) + 0.5);
            for (int dk = -1; dk <= 1; dk++) {
                double k = k0 + dk, odd = k - 2 * floor(k / 2), off = odd * d / 2, n0 = floor((qx - off) / d + 0.5);
                for (int dn = -1; dn <= 1; dn++) {
                    double n = n0 + dn, c = n - odd; c -= 3 * floor(c / 3);
                    double ex = qx - (off + n * d), ey = qy - k * Vp / 2;
                    if (ex * ex + ey * ey < r * r) cov[(int)(c + 0.5)] += 1.0 / 16;
                }
            }
        }
        for (int c = 0; c < 3; c++) { sum += cov[c]; peak = std::max(peak, cov[c]); } np += 3;
    }
    double norm = sum / np;
    f.grille = 3.0f; f.gr[0] = (float)d; f.gr[1] = (float)Vp; f.gr[2] = (float)r; f.gr[3] = (float)norm; f.gr2[0] = (float)(peak / norm);
}
// Rejilla de cada tele para la lista de F3 (compilación 137): con el alto de la imagen en píxeles (el del tubo), dice si
// la rejilla no cabe (0, solo con la lupa), se dibuja sin alinear (1) o con píxeles enteros por color (2: terna de 3
// píxeles o un múltiplo exacto). Misma regla que grilleParams y dotMaskParams; los puntos en filas desplazadas nunca dan
// píxeles enteros por color. ppt: píxeles por terna sin redondear (filas, en la máscara de puntos); minH: el alto mínimo
// de la imagen en que se dibuja.
static float gGrilleTubeH = 0;   // el alto del tubo en píxeles del último cuadro (sin la lupa)
static int tvGrilleState(int model, double tubeHpx, double* ppt, int* pDrawn, int* minH) {
    const TvMask& m = TV_MASKS[model];
    double inch = !tvOwn(model) ? TV_MODELS[model].inches : gView.tvIn, mmH = 0.6 * 25.4 * inch;
    if (tvHypo(model)) {   // tele hipotética: siempre 3 píxeles por terna; ppt devuelve el paso en mm
        if (ppt) *ppt = 3.0 * mmH / std::max(tubeHpx, 1.0); if (pDrawn) *pDrawn = 3; if (minH) *minH = 0; return 2; }
    auto st = [&](double H, double* pf, int* pd) -> int {
        double pxmm = H / mmH;
        if (m.slot == 2) {
            double rowsE = m.pitch * pxmm / 2, X3e = 3 * m.pitch / sqrt(3.0) * pxmm;
            double rowsI = std::max(1.0, floor(rowsE + 0.5)), X3 = std::max(3.0, floor(X3e + 0.5));
            if (pf) *pf = rowsE; if (pd) *pd = (int)rowsI;
            return (rowsI >= 2 && fabs(rowsI / rowsE - 1) <= 0.15 && fabs(X3 / X3e - 1) <= 0.15) ? 1 : 0;
        }
        double Pf = m.pitch * pxmm, P = floor(Pf + 0.5);
        if (pf) *pf = Pf; if (pd) *pd = (int)P;
        if (Pf < 2.5) return 0;
        return ((int)P % 3 == 0) ? 2 : 1;
    };
    if (minH) { *minH = 0; for (int H = 200; H <= 9000; H++) if (st(H, nullptr, nullptr)) { *minH = H; break; } }
    return st(tubeHpx, ppt, pDrawn);
}
static void refreshTvGrille();
static void grilleParams(CBF& f, float tubeHpx, bool quiet = false) {
    f.grille = 0;
    if (!gGrilleOn || !gSpotTube || gRaw) return;
    if (gSys == SYS_PC) {
        // Monitores de PC (compilación 115). El Sony 15sf es Trinitron (rejilla de apertura de 0.25 mm): franjas, como
        // las teles Trinitron. Los demás tienen máscara de puntos: el "paso de puntos" de la ficha es la distancia en
        // diagonal entre dos puntos del mismo color, y en horizontal da 0.866 de eso (0.28 mm → 0.24; Wikipedia, "Dot
        // pitch"; patentes US6342759 y US6486596). Puntos en triángulo regular, filas horizontales cada medio paso,
        // 60 % del área cubierta de fósforo (el mismo supuesto que las franjas). La CGA por compuesto va a una tele: sin
        // máscara de monitor.
        if (gPcMon == PCM_CGACOMP) return;
        const PcMonitor& M = PC_MONS[gPcMon];
        if (gPcMon == PCM_5153H) {
            // IBM 5153 hipotético: puntos de 2 × 2 píxeles de un solo color, en filas de 2 píxeles corridas medio punto;
            // cada color cubre un tercio de los píxeles (luz concentrada 3 veces, como la rejilla de 3 píxeles). Con la
            // lupa, la misma máscara ampliada. gr.x: lado del punto en píxeles
            double s = gGrilleTubeH > 100 ? tubeHpx / gGrilleTubeH : 1.0;
            static double lastD = -1;
            if (!quiet && fabs(s - lastD) > 0.01) { lastD = s; logf("5153 hipotético: puntos de %.2f píxeles (%.3f mm de paso)\n", 2 * s, 3.46 * M.hMm / std::max(1.0f, gGrilleTubeH)); }
            f.grille = 4.0f; f.gr[0] = (float)(2 * s); f.gr[1] = 0; f.gr[2] = 0; f.gr[3] = 1.0f / 3; f.gr2[0] = 3.0f;
            // con la lupa (compilación 146): en las mismas posiciones, puntos redondos con negro entre ellos, como los de
            // los perfiles reales (60 % del área cubierta de fósforo: radio = lado × raíz(0.6 / pi)); a tamaño normal, los
            // cuadros de 2 × 2 son lo que cabe de esos puntos en los píxeles de la pantalla
            if (s > 1.5) { f.gr[1] = 1; f.gr[2] = (float)(2 * s * sqrt(0.6 / 3.141592653589793)); f.gr[3] = 0.2f; f.gr2[0] = 5.0f; }
            return;
        }
        float pitch = (gPcMon == PCM_SONY15 || gPcMon == PCM_SONY15H) ? 0.25f : (gPcMon == PCM_5153 || gPcMon == PCM_5153H) ? 0.38f : gPcMon == PCM_5154 ? 0.31f : 0.28f;
        double pxmm = tubeHpx / M.hMm;
        if (gPcMon == PCM_SONY15 || gPcMon == PCM_SONY15H) {
            double Pf = pitch * pxmm;
            // 15sf hipotético: 3 píxeles por terna con la imagen normal; con la lupa, la misma máscara ampliada
            if (gPcMon == PCM_SONY15H && gGrilleTubeH > 100) Pf = 3.0 * tubeHpx / gGrilleTubeH;
            static double lastS = -1;
            if (!quiet && fabs(Pf - lastS) > 0.01) { lastS = Pf; logf("rejilla: %.2f píxeles por terna%s\n", Pf, Pf < 2.5 ? " (no cabe: apagada)" : ""); }
            if (Pf < 2.5) return;
            double P = floor(Pf + 0.5), hw = 0.1 * P, mh = 0;
            for (int a = 0; a < (int)P; a++) for (int k = 0; k < 3; k++) mh = std::max(mh, grCov(a, (2 * k + 1) * P / 6 - hw, (2 * k + 1) * P / 6 + hw, P));
            f.grille = 1.0f; f.gr[0] = (float)P; f.gr[1] = 1; f.gr[2] = 0; f.gr[3] = 0.2f; f.gr2[0] = (float)(mh / 0.2);
            return;
        }
        dotMaskParams(f, pitch, pxmm, quiet);
        return;
    }
    int slot; float pitch, inch;
    if (gSys == SYS_ARC) { slot = 1; pitch = 0.74f; inch = 18.0f; }        // Wells-Gardner K7000 de 19" (18" visibles): tubo Zenith de ranuras, 0.74 mm (A48ACB32X)
    else if (gSys == SYS_NAO) { slot = 1; pitch = 0.80f; inch = 27.0f; }   // Nanao de 29" (tubo de 68 cm): ranuras, 0.80 mm en el centro (A68KZN696X, el de la MS-2930)
    else { const TvMask& m = TV_MASKS[gTvModel]; slot = m.slot; pitch = m.pitch; inch = !tvOwn(gTvModel) ? TV_MODELS[gTvModel].inches : gView.tvIn; }
    bool hypo = gSys != SYS_ARC && gSys != SYS_NAO && tvHypo(gTvModel);
    if (hypo && gGrilleTubeH > 100) {
        // tele hipotética (compilación 138): rejilla de apertura con el paso que da 3 píxeles por terna en la imagen de
        // ahora (sin la lupa; con la lupa la misma máscara se ve ampliada)
        slot = gTvModel == 0 ? 0 : 1; pitch = (float)(3.0 * 0.6 * 25.4 * inch / gGrilleTubeH);
        static double lastH = -1;
        if (!quiet && fabs(gGrilleTubeH - lastH) > 0.5) { lastH = gGrilleTubeH; logf("tele hipotética: %ls de %.3f mm (3 píxeles por terna con %.0f líneas de tubo)\n", slot ? L"ranuras" : L"rejilla", pitch, (double)gGrilleTubeH); }
    }
    if (slot == 2) { dotMaskParams(f, pitch, tubeHpx / (0.6 * 25.4 * inch), quiet); return; }   // máscara de puntos (RCA CT-100)
    double pxmm = tubeHpx / (0.6 * 25.4 * inch), Pf = pitch * pxmm;
    static double lastP = -1;
    if (!quiet && fabs(Pf - lastP) > 0.01) { lastP = Pf; logf("rejilla: %.2f píxeles por terna%s\n", Pf, Pf < 2.5 ? " (no cabe: apagada)" : ""); }
    if (Pf < 2.5) return;
    double P = floor(Pf + 0.5), Pv = std::max(1.0, floor(0.75 * pxmm + 0.5)), bf = slot ? 0.2 : 0.0, hw = 0.1 * P;
    if (hypo && slot) Pv = 2 * P;   // Commodore 1084S hipotético: ranuras del doble de alto que la terna (ver TV_MODELS)
    double mh = 0, mv = 1;
    for (int a = 0; a < (int)P; a++) for (int k = 0; k < 3; k++) mh = std::max(mh, grCov(a, (2 * k + 1) * P / 6 - hw, (2 * k + 1) * P / 6 + hw, P));
    if (slot) {
        mv = 0;
        for (int o = 0; o < 2; o++) for (int y = 0; y < 2 * (int)Pv; y++) {
            double yy = y - o * Pv / 2; mv = std::max(mv, 1 - grCov(yy - floor(yy / Pv) * Pv, 0, bf * Pv, Pv));
        }
    }
    double norm = 0.2 * (1 - bf);                  // promedio de área cubierta: 60 % de un tercio, por lo que dejan los puentes
    f.grille = slot ? 2.0f : 1.0f;
    f.gr[0] = (float)P; f.gr[1] = (float)Pv; f.gr[2] = (float)bf; f.gr[3] = (float)norm; f.gr2[0] = (float)(mh * mv / norm);
    // Hilos amortiguadores (compilación 140), solo en la tele hipotética de rejilla: dos hilos de tungsteno horizontales
    // que sostienen la rejilla de apertura, repartidos a la misma distancia (a 1/3 y 2/3 del alto; manual de servicio
    // Sony CTV-25), de 10 a 30 µm de diámetro (patentes US5382871 y US4682965): 25 µm. Su sombra quita luz en la fila
    // que cruzan; con 27" y 1600 líneas, un 10 % de una fila. gr.y lleva la distancia al centro, gr2.w el ancho (px).
    if (hypo && !slot && gWires) { f.gr[1] = (float)(tubeHpx / 6.0); f.gr2[3] = (float)(0.025 * pxmm); }
}
// Destino fuera de pantalla para exportar grabaciones (versión 104): si está puesto, drawReal dibuja ahí, a ese tamaño
static void drawReal() {
    CtxLock L;
    if (gHwCore) ctx->ClearState();
    RECT rc; GetClientRect(gWnd, &rc);
    float cw = (float)(rc.right - rc.left), ch = (float)(rc.bottom - rc.top);
    bool lu = gLuRtv != nullptr;                  // lupa: el tubo se ubica con el tamaño de la ventana
    if (gOffRtv && !lu) { cw = (float)gOffW; ch = (float)gOffH; }
    ID3D11RenderTargetView* outRtv = lu ? gLuRtv : gOffRtv ? gOffRtv : rtv;
    hdBind(lu ? gLuSdr : gOffRtv != nullptr);
    if (cw < 1 || ch < 1) return;
    float a;
    if (isRetro2D(gSys)) {
        // Super Nintendo, NES y Mega Drive: píxel 8:7 a 1.5 × subportadora (32:35 en el modo de 320 de la Mega Drive)
        float lines = (float)(gDH > 300 ? gDH / 2 : gDH);
        float dispW = (cfg.aspect == 1) ? lines * 4.0f / 3.0f : (float)(gDW * gParX);
        a = dispW / lines;
    } else {
        // PC (VGA), PlayStation y Nintendo 64 llenaban una pantalla 4:3
        a = (cfg.aspect == 1) ? (float)gDW / (float)gDH : gWide16 ? 16.0f / 9.0f : 4.0f / 3.0f;
    }
    if (gRot & 1) a = 1.0f / a;   // monitor de arcade girado: la imagen 4:3 queda de pie (3:4)
    float w = cw, h = cw / a; if (h > ch) { h = ch; w = ch * a; }
    gDispAspect = a;
    CBF f{}; f.rect[0] = floorf((cw - w) / 2); f.rect[1] = floorf((ch - h) / 2); f.rect[2] = w; f.rect[3] = h;
    if (!lu) gImgRc = { (LONG)f.rect[0], (LONG)f.rect[1], (LONG)(f.rect[0] + w), (LONG)(f.rect[1] + h) };
    float tubeH = ((gRot & 1) ? w : h) / (gWide16 ? 0.75f : 1.0f);   // (modo 16:9 de la tele: la imagen ocupa 3/4 del alto del tubo)
    if (!lu && fabsf(tubeH - gGrilleTubeH) > 0.5f) { gGrilleTubeH = tubeH; refreshTvGrille(); }   // la lista de teles de F3
    if (lu) {   // el punto (gLuCx, gLuCy) de la ventana cae en el centro del cuadrado; todo gLuZ veces más grande
        f.rect[0] = gLuSide / 2 - (gLuCx - f.rect[0]) * gLuZ; f.rect[1] = gLuSide / 2 - (gLuCy - f.rect[1]) * gLuZ;
        f.rect[2] = w * gLuZ; f.rect[3] = h * gLuZ; tubeH *= gLuZ;
    }
    f.fW = (float)gDW; f.fH = (float)gDH; f.fN = (float)(gDW * gP.spp);
    f.sigV = gSigV; f.texW = (float)TW; f.texH = (float)TH; f.raw = (float)gRaw; f.pad = (float)gRot;
    f.spotV = gSpotV; f.vScale = gVScale;
    if (gSlowMo) {
        bool il = gDH > 300 && gSys != SYS_PC;
        double field = 1e6 / (gAv.timing.fps > 0 ? gAv.timing.fps : 60.0);
        double visLines = il ? gDH / 2.0 : gDH;
        // primera línea con imagen: tras unas 20 de borrado vertical (NTSC), centrada si el juego usa menos de 240
        double v0 = std::max(0.0, 20.0 + (240.0 - visLines) / 2.0);
        // la imagen empieza 9.4 µs después del pulso de sincronía (sincronía + pórtico trasero) y se centra en los
        // 52.6 µs con imagen de una línea NTSC
        double h0 = 9.4 + std::max(0.0, (52.6 - gActUs) / 2.0);
        if (gSys == SYS_PC && gSmH0 >= 0) { h0 = gSmH0; v0 = gSmV0; }   // monitor de PC: tiempos propios
        f.sm0[0] = 1; f.sm0[1] = (float)gSmT; f.sm0[2] = (float)gLineUs; f.sm0[3] = (float)gActUs;
        f.sm1[0] = (float)h0; f.sm1[1] = (float)v0; f.sm1[2] = (float)field; f.sm1[3] = il ? 1.0f : 0.0f;
        f.sm2[0] = (float)(850.0 / log(10.0)); f.sm2[1] = (float)(35.0 / (sqrt(10.0) - 1)); f.sm2[2] = (float)(0.2 / (sqrt(10.0) - 1));
        if (cfg.color == 5) {   // fósforos de 1953 (RCA, TPM-1508A, 1961): rojo y verde exponenciales, 10 % a los 28 y 25 ms;
            // azul ZnS:Ag al 10 % en 22 µs (la misma forma hiperbólica de los sulfuros)
            f.sm2[0] = (float)(28000.0 / log(10.0)); f.sm2[1] = (float)(-25000.0 / log(10.0)); f.sm2[2] = (float)(22.0 / (sqrt(10.0) - 1));
        }
        {   float k = std::max(gTailMul, 0.01f); f.sm2[0] *= k; f.sm2[1] *= k; f.sm2[2] *= k; }   // curiosidad (×1 = dato)
        f.sm2[3] = gSmGhost && !smEye() ? 0.2f : 0.0f;
        // exposición: lo que avanza el reloj de la tele en un refresco de tu monitor (también en pausa: es el
        // obturador de la cámara a esa velocidad); la ganancia solo amplifica para ver la cola, y se avisa en pantalla
        { double hz = gDispHz; if (hz < 30) hz = 60; f.sm3[0] = (float)std::max(0.01, gSmSpeed / hz); f.sm3[1] = (float)(ldexp(1.0, gSmExp) * smAutoGain()); }
    }
    if (gBeamK > 0 && gBeamClk) { f.beamK = gBeamKf; f.beamSub = gBeamTs; f.beamBack = gBeamTe; memcpy(f.bcC, gBeamCc, 16); memcpy(f.bcP, gBeamCp, 16); }   // reloj propio: intervalo en cuadros
    else if (gBeamK > 0) { float k = (float)gBeamK; f.beamK = k; f.beamSub = (gBeamSub - gBeamBack) / k; f.beamBack = (gBeamSub + 1) / k; }
    else { f.beamK = 0; f.beamSub = 0; f.beamBack = 0; }
    f.gr2[3] = 0; grilleParams(f, tubeH, lu); f.gr2[1] = lu ? 1.0f : 0.0f; f.gr2[2] = cfg.spotMin;   // lupa: rejilla entera (ver grilleMask)
    f.gainB = cfg.gain; f.prevOk = gPrevOk ? 1.0f : 0.0f; f.dimB = gBeamDim; f.ssF = (float)(gP.ssX > 1 ? gP.ssX : 1);
    tubeColorMatrix(cfg.color, f.cm); f.ovs = isTV(gSys) || (gSys == SYS_PC && gPcMon == 2) ? cfg.overscan : 0.0f; f.nesF = gSys == SYS_NES ? 1.0f : 0.0f;
    // desenfoque del ojo (solo con tubo de tele y sin píxeles crudos)
    static CBE e{}; static double lastKey = -1;
    int er = 0;
    if (gSpotTube && !gRaw && gLoaded && !lu) {   // con la lupa el ojo enfoca la máscara: sin desenfoque
        MONITORINFO mi{ sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTONEAREST), &mi);
        double mpw = mi.rcMonitor.right - mi.rcMonitor.left, mph = mi.rcMonitor.bottom - mi.rcMonitor.top;
        double monIn = gView.monIn > 0 ? gView.monIn : 24.0;
        double mmPx = monIn * 25.4 / sqrt(mpw * mpw + mph * mph);
        double pxLine = h / (gFieldLines * (1.0 - f.ovs));
        double key = pxLine * 1e3 + mmPx * 7 + gView.tvIn * 13 + gView.sofaM * 17 + gView.deskCm * 19 + gView.on * 23 + monIn * 29 + (gSys == SYS_PC ? 37 + gPcMon * 41 + gFieldLines * 0.01 : 0);
        if (key != lastKey) { e.r = eyeKernel(pxLine, mmPx, e.k); lastKey = key; if (e.r) logf("Desenfoque del ojo: %.2f px por línea, radio %d px\n", pxLine, e.r); }
        er = e.r;
    }
    f.eyeOn = er > 0 ? 1.0f : 0.0f;
    f.ep1 = (cfg.abl && gSpotTube && ablSRV && !gRaw) ? 1.0f : 0.0f;
    f.ep2 = (gHaloOk && cfg.halo && gSpotTube && !gRaw) ? HALO_AMT : 0.0f;
    ctx->UpdateSubresource(cbF, 0, nullptr, &f, 0, 0);
    D3D11_VIEWPORT vp{ 0, 0, lu ? gLuSide : cw, lu ? gLuSide : ch, 0, 1 };
    ctx->RSSetViewports(1, &vp);
    if (er > 0) ensureEyeTex((int)cw, (int)ch);
    if (er > 0 && !eyeRTV[1]) { er = 0; f.eyeOn = 0; ctx->UpdateSubresource(cbF, 0, nullptr, &f, 0, 0); }
    float black[4] = { 0, 0, 0, 1 };
    ctx->OMSetRenderTargets(1, er > 0 ? &eyeRTV[0] : &outRtv, nullptr);
    ctx->ClearRenderTargetView(er > 0 ? eyeRTV[0] : outRtv, black);
    if (gLoaded && gP.spp) {
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(vs, nullptr, 0); ctx->PSSetShader(ps, nullptr, 0);
        ctx->PSSetConstantBuffers(1, 1, &cbF);
        ID3D11ShaderResourceView* s[3] = { tS[gCur], gHwFrame && gHwSRV ? gHwSRV : srvIn, tS[gCur == 3 ? 4 : 3] };
        ctx->PSSetShaderResources(2, 3, s);
        ctx->PSSetShaderResources(7, 1, &ablSRV); ctx->PSSetShaderResources(8, 1, &haloSRV[1]);
        ctx->PSSetSamplers(0, 1, &sLin);
        ctx->Draw(3, 0);
        ID3D11ShaderResourceView* n[3] = {}; ctx->PSSetShaderResources(2, 3, n); ctx->PSSetShaderResources(7, 2, n);
        if (er > 0) {
            ctx->UpdateSubresource(cbE, 0, nullptr, &e, 0, 0);
            ctx->PSSetConstantBuffers(2, 1, &cbE);
            ID3D11ShaderResourceView* nul = nullptr;
            ctx->OMSetRenderTargets(1, &eyeRTV[1], nullptr); ctx->PSSetShader(psEH, nullptr, 0);
            ctx->PSSetShaderResources(6, 1, &eyeSRV[0]); ctx->Draw(3, 0); ctx->PSSetShaderResources(6, 1, &nul);
            ctx->OMSetRenderTargets(1, &outRtv, nullptr); ctx->PSSetShader(psEV, nullptr, 0);
            ctx->PSSetShaderResources(6, 1, &eyeSRV[1]); ctx->Draw(3, 0); ctx->PSSetShaderResources(6, 1, &nul);
        }
    } else if (er > 0) { ctx->OMSetRenderTargets(1, &outRtv, nullptr); ctx->ClearRenderTargetView(outRtv, black); }
}
static void resizeSwap() {
    CtxLock L;
    if (!swap) return;
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    if (rtv) { rtv->Release(); rtv = nullptr; }
    swap->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, gSwapFlags);
    makeRtv();
    if (gMouseCap) { RECT r; GetClientRect(gWnd, &r); MapWindowPoints(gWnd, nullptr, (POINT*)&r, 2); ClipCursor(&r); }
}
