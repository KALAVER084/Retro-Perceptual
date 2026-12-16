// Retro Perceptual: sonido (WASAPI) y control de ritmo.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ sonido (WASAPI + control dinámico de ritmo)
#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#endif
static const int OUT_RATE = 48000;
static HANDLE gAudThread = nullptr;
static volatile bool gAudRun = false, gAudOk = false;
static CRITICAL_SECTION gRingCs;
static std::vector<int16_t> gRing(OUT_RATE * 2); // 1 s estéreo
static size_t gRingR = 0, gRingW = 0, gRingN = 0;   // en cuadros estéreo
static const size_t RING_TARGET = OUT_RATE * 40 / 1000;
// Remuestreo de banda limitada (sinc con ventana de Kaiser, 32 tomas, 512 fases), el mismo tipo que el
// remuestreador "sinc" de RetroArch: la interpolación lineal de antes dejaba imágenes y mellas audibles en los
// agudos, sobre todo desde los 32 kHz de Super Nintendo y Nintendo 64.
static const int RS_N = 16, RS_P = 512;              // medio ancho (tomas a cada lado) y fases por muestra
static std::vector<float> gRsTab;                    // (RS_P + 1) fases × 2·RS_N tomas
static double gRsFin = 0;                            // frecuencia de entrada para la que se hizo la tabla
static std::vector<float> gRsL, gRsR; static double gResPos = 0;
static void rsInit(double fin) {
    gRsFin = fin;
    // corte: 0.92 de la Nyquist menor (entrada o salida); ventana de Kaiser β = 8.5 (≈ -85 dB fuera de banda)
    double fc = 0.92 * std::min(1.0, (double)OUT_RATE / fin), beta = 8.5;
    auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    double ib = i0(beta);
    gRsTab.assign((size_t)(RS_P + 1) * 2 * RS_N, 0.0f);
    for (int p = 0; p <= RS_P; p++) {
        double fr = (double)p / RS_P, sum = 0; float* row = &gRsTab[(size_t)p * 2 * RS_N];
        for (int k = 0; k < 2 * RS_N; k++) {
            double x = (k - (RS_N - 1)) - fr;   // distancia de la toma al punto que se calcula
            double sn = x == 0 ? 1.0 : sin(3.141592653589793 * fc * x) / (3.141592653589793 * fc * x);
            double w = fabs(x) >= RS_N ? 0 : i0(beta * sqrt(1 - (x / RS_N) * (x / RS_N))) / ib;
            row[k] = (float)(fc * sn * w); sum += row[k];
        }
        for (int k = 0; k < 2 * RS_N; k++) row[k] = (float)(row[k] / sum);   // ganancia 1 en continua
    }
    gRsL.assign(RS_N * 2, 0.0f); gRsR.assign(RS_N * 2, 0.0f); gResPos = RS_N - 1;
}
static volatile long gUnderruns = 0, gOverflows = 0;

static void ringPush(int16_t l, int16_t r) {
    if (gRingN >= gRing.size() / 2) { gOverflows++; return; }
    gRing[gRingW * 2] = l; gRing[gRingW * 2 + 1] = r;
    gRingW = (gRingW + 1) % (gRing.size() / 2); gRingN++;
}
static void ringClear() { EnterCriticalSection(&gRingCs); gRingR = gRingW = gRingN = 0; gRsFin = 0; LeaveCriticalSection(&gRingCs); }
// El hilo de sonido abre el dispositivo por defecto y lo vuelve a abrir si cambia (auriculares, HDMI...).
static DWORD WINAPI audThread(void*) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    typedef HANDLE (WINAPI* PAvSet)(LPCWSTR, LPDWORD);
    HMODULE avrt = LoadLibraryW(L"avrt.dll"); DWORD ti = 0;
    if (avrt) { auto f = (PAvSet)GetProcAddress(avrt, "AvSetMmThreadCharacteristicsW"); if (f) f(L"Pro Audio", &ti); }
    HANDLE evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    while (gAudRun) {
        IMMDeviceEnumerator* en = nullptr; IMMDevice* dv = nullptr; IAudioClient* ac = nullptr; IAudioRenderClient* rc = nullptr;
        UINT32 bufFrames = 0; bool ok = false;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&en)) &&
            SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dv)) &&
            SUCCEEDED(dv->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&ac))) {
            WAVEFORMATEX wf{}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = OUT_RATE;
            wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = OUT_RATE * 4;
            HRESULT hr = ac->Initialize(AUDCLNT_SHAREMODE_SHARED,
                AUDCLNT_STREAMFLAGS_EVENTCALLBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
                400000 /* 40 ms */, 0, &wf, nullptr);
            if (SUCCEEDED(hr) && SUCCEEDED(ac->SetEventHandle(evt)) && SUCCEEDED(ac->GetBufferSize(&bufFrames)) &&
                SUCCEEDED(ac->GetService(__uuidof(IAudioRenderClient), (void**)&rc)) && SUCCEEDED(ac->Start())) ok = true;
            else logf("WASAPI: no se pudo iniciar (0x%08lx)\n", (unsigned long)hr);
        }
        gAudOk = ok;
        if (ok) logf("Sonido WASAPI listo: búfer de %u cuadros\n", bufFrames);
        while (ok && gAudRun) {
            WaitForSingleObject(evt, 100);
            UINT32 pad = 0;
            if (FAILED(ac->GetCurrentPadding(&pad))) { logf("Sonido: el dispositivo cambió, reabriendo\n"); break; }
            UINT32 n = bufFrames - pad; if (!n) continue;
            BYTE* d = nullptr; if (FAILED(rc->GetBuffer(n, &d))) break;
            int16_t* o = (int16_t*)d; bool under = false;
            EnterCriticalSection(&gRingCs);
            for (UINT32 f = 0; f < n; f++) {
                if (gRingN) { o[f * 2] = gRing[gRingR * 2]; o[f * 2 + 1] = gRing[gRingR * 2 + 1]; gRingR = (gRingR + 1) % (gRing.size() / 2); gRingN--; }
                else { o[f * 2] = 0; o[f * 2 + 1] = 0; under = true; }
            }
            LeaveCriticalSection(&gRingCs);
            if (under && gLoaded) gUnderruns++;
            if (gScrOn) scrAudio(o, n, pad);
            rc->ReleaseBuffer(n, 0);
        }
        gAudOk = false;
        if (ac) ac->Stop();
        if (rc) rc->Release(); if (ac) ac->Release(); if (dv) dv->Release(); if (en) en->Release();
        if (gAudRun) Sleep(ok ? 50 : 1000);
    }
    CloseHandle(evt); CoUninitialize();
    return 0;
}
static void audioOpen() {
    InitializeCriticalSection(&gRingCs);
    gAudRun = true; gAudThread = CreateThread(nullptr, 0, audThread, nullptr, 0, nullptr);
}
static void audioClose() {
    gAudRun = false; if (gAudThread) { WaitForSingleObject(gAudThread, 2000); CloseHandle(gAudThread); gAudThread = nullptr; }
}
static double ringMs() { return gRingN * 1000.0 / OUT_RATE; }
// Remuestreo lineal desde la frecuencia del núcleo a 48 kHz, ajustando el ritmo ±0.5 %
// para que el búfer se mantenga a media carga: absorbe la pequeña diferencia entre relojes.
static size_t RETRO_CALLCONV audioBatchCb(const int16_t* data, size_t frames) {
    if (gRecOn && !gSuppressAudio && !gSlowMo) recAudio(data, frames);
    if (gSuppressAudio || (gSlowMo && !gSmSound)) return frames;   // la cámara lenta va en silencio, salvo a velocidad real
    EnterCriticalSection(&gRingCs);
    double fill = (double)gRingN;
    double adj = 1.0 + 0.005 * (RING_TARGET - fill) / (double)RING_TARGET;
    if (adj < 0.995) adj = 0.995; if (adj > 1.005) adj = 1.005;
    double step = gAv.timing.sample_rate > 0 ? (gAv.timing.sample_rate / OUT_RATE) / adj : 32040.0 / OUT_RATE;
    double fin = gAv.timing.sample_rate > 0 ? gAv.timing.sample_rate : 32040.0;
    if (fin != gRsFin) rsInit(fin);
    for (size_t i = 0; i < frames; i++) { gRsL.push_back(data[i * 2]); gRsR.push_back(data[i * 2 + 1]); }
    // cada salida usa las tomas desde floor(pos) - (N-1) hasta floor(pos) + N
    while (gResPos + RS_N < (double)gRsL.size()) {
        int ip = (int)gResPos; double fr = gResPos - ip; int ph = (int)(fr * RS_P); float a = (float)(fr * RS_P - ph);
        const float* t0 = &gRsTab[(size_t)ph * 2 * RS_N]; const float* t1 = t0 + 2 * RS_N;
        const float* xl = &gRsL[ip - (RS_N - 1)]; const float* xr = &gRsR[ip - (RS_N - 1)];
        float sl = 0, sr = 0;
        for (int k = 0; k < 2 * RS_N; k++) { float h = t0[k] + (t1[k] - t0[k]) * a; sl += h * xl[k]; sr += h * xr[k]; }
        auto cl = [](float v) { return (int16_t)(v > 32767.f ? 32767 : v < -32768.f ? -32768 : lrintf(v)); };
        ringPush(cl(sl), cl(sr));
        gResPos += step;
    }
    {   int drop = (int)gResPos - (RS_N - 1);   // lo que ya no hace falta
        if (drop > 0) { gRsL.erase(gRsL.begin(), gRsL.begin() + drop); gRsR.erase(gRsR.begin(), gRsR.begin() + drop); gResPos -= drop; } }
    // si el sonido se acumula demasiado (por ejemplo tras una pausa del sistema), se descarta lo viejo
    if (gRingN > RING_TARGET * 4) { size_t drop = gRingN - RING_TARGET; gRingR = (gRingR + drop) % (gRing.size() / 2); gRingN -= drop; }
    LeaveCriticalSection(&gRingCs);
    return frames;
}
static void RETRO_CALLCONV audioSampleCb(int16_t l, int16_t r) { int16_t d[2] = { l, r }; audioBatchCb(d, 1); }
