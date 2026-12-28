// Retro Perceptual: ventana de Windows por la tele (compilación 120).
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).
//
// Cualquier ventana (el navegador con YouTube, un reproductor, otro programa) entra a la cadena como si fuera una
// consola más: se captura con Windows.Graphics.Capture (Windows 10 1903 o posterior), se reduce en la tarjeta a 704 × 480
// (las muestras activas de un reproductor de DVD a 13.5 MHz, imagen 4:3) y se entrega a 59.94 cuadros por segundo por el
// mismo camino que los núcleos: cable, tele, tubo, lupa y cámara lenta funcionan igual. Se captura la ventana aunque
// otra la tape (no si está minimizada). El sonido lo sigue dando el programa capturado; aquí solo va silencio para que
// el reloj del sonido funcione como con un juego.
//
// La captura se ve desde el resto del programa como un núcleo de libretro más (las mismas funciones), así que abrir,
// cerrar, pausar, grabar y cambiar de tele no necesitan casos aparte.

#include <roapi.h>
#include <winstring.h>
#include <inspectable.h>

// Interfaces de Windows.Graphics.Capture. Las cabeceras de MinGW traen solo una parte, así que se declaran aquí con
// el orden de métodos de las del SDK de Windows (los GUID son los del SDK).
namespace wgc {
struct SizeI { INT32 w, h; };
static const GUID IID_ItemInterop = { 0x3628E81B, 0x3CAC, 0x4C60, { 0xB7, 0xF4, 0x23, 0xCE, 0x0E, 0x0C, 0x33, 0x56 } };
static const GUID IID_Item        = { 0x79C3F95B, 0x31F7, 0x4EC2, { 0xA4, 0x64, 0x63, 0x2E, 0xF5, 0xD3, 0x07, 0x60 } };
static const GUID IID_Frame       = { 0xFA50C623, 0x38DA, 0x4B32, { 0xAC, 0xF3, 0xFA, 0x97, 0x34, 0xAD, 0x80, 0x0E } };
static const GUID IID_Pool        = { 0x24EB6D22, 0x1975, 0x422E, { 0x82, 0xE7, 0x78, 0x0D, 0xBD, 0x8D, 0xDF, 0x24 } };
static const GUID IID_PoolStat2   = { 0x589B103F, 0x6BBC, 0x5DF5, { 0xA9, 0x91, 0x02, 0xE2, 0x8B, 0x3B, 0x66, 0xD5 } };
static const GUID IID_Session     = { 0x814E42A9, 0xF70F, 0x4AD7, { 0x93, 0x9B, 0xFD, 0xDC, 0xC6, 0xEB, 0x88, 0x0D } };
static const GUID IID_Session2    = { 0x2C39AE40, 0x7D2E, 0x5044, { 0x80, 0x4E, 0x8B, 0x67, 0x99, 0xD4, 0xCF, 0x9E } };
static const GUID IID_DxgiAccess  = { 0xA9B3D012, 0x3DF2, 0x4EE3, { 0xB8, 0xD1, 0x86, 0x95, 0xF4, 0x57, 0xD3, 0xC1 } };
static const GUID IID_Closable    = { 0x30D5A829, 0x7FA4, 0x4026, { 0x83, 0xBB, 0xD7, 0x5B, 0xAE, 0x4E, 0xA9, 0x9E } };
struct IItemInterop : IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateForWindow(HWND window, REFIID riid, void** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateForMonitor(HMONITOR monitor, REFIID riid, void** result) = 0;
};
struct IItem : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_DisplayName(HSTRING* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Size(SizeI* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_Closed(void* handler, INT64* token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_Closed(INT64 token) = 0;
};
struct IFrame : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Surface(IInspectable** value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_SystemRelativeTime(INT64* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ContentSize(SizeI* value) = 0;
};
struct IPool : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE Recreate(IInspectable* device, INT32 pixelFormat, INT32 numberOfBuffers, SizeI size) = 0;
    virtual HRESULT STDMETHODCALLTYPE TryGetNextFrame(IFrame** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_FrameArrived(void* handler, INT64* token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_FrameArrived(INT64 token) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateCaptureSession(IItem* item, IInspectable** result) = 0;
};
struct IPoolStatics2 : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE CreateFreeThreaded(IInspectable* device, INT32 pixelFormat, INT32 numberOfBuffers, SizeI size, IPool** result) = 0;
};
struct ISession : IInspectable { virtual HRESULT STDMETHODCALLTYPE StartCapture() = 0; };
struct ISession2 : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_IsCursorCaptureEnabled(boolean* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_IsCursorCaptureEnabled(boolean value) = 0;
};
struct IDxgiAccess : IUnknown { virtual HRESULT STDMETHODCALLTYPE GetInterface(REFIID iid, void** p) = 0; };
struct IClosable : IInspectable { virtual HRESULT STDMETHODCALLTYPE Close() = 0; };
static const INT32 FMT_BGRA8 = 87;   // DirectXPixelFormat_B8G8R8A8UIntNormalized
}
static void coreMsg(const std::wstring& m, DWORD ms);
extern "C" HRESULT WINAPI CreateDirect3D11DeviceFromDXGIDevice(IDXGIDevice* dxgiDevice, IInspectable** graphicsDevice);

static const unsigned CAP_W = 704, CAP_H = 480;
static HWND gCapHwnd = nullptr;                 // ventana elegida
static std::wstring gCapTitle;                  // su título, para el registro y la barra de título
static IInspectable* gCapDev = nullptr;         // nuestro dispositivo de Direct3D 11, envuelto para WinRT
static wgc::IItem* gCapItem = nullptr;
static wgc::IPool* gCapPool = nullptr;
static IInspectable* gCapSess = nullptr;
static wgc::SizeI gCapPoolSz{};                 // tamaño con el que se creó el grupo de cuadros
static ID3D11Texture2D* gCapTex = nullptr; static ID3D11ShaderResourceView* gCapSrv = nullptr;   // copia del último cuadro
static UINT gCapTexW = 0, gCapTexH = 0;
static wgc::SizeI gCapContent{};                // parte del cuadro con la ventana
static ID3D11Texture2D* gCapOut = nullptr; static ID3D11UnorderedAccessView* gCapOutU = nullptr;
static ID3D11Texture2D* gCapStg[2] = {}; static bool gCapStgOk[2] = {}; static int gCapStgCur = 0;
static ID3D11ComputeShader* csCap = nullptr; static ID3D11Buffer* cbCap = nullptr;
static std::vector<uint32_t> gCapBuf;           // el cuadro que se entrega, XRGB8888
static bool gCapGot = false;                    // ya llegó al menos un cuadro
static bool gCapGone = false;                   // la ventana se cerró
static double gCapAud = 0;                      // muestras de silencio pendientes
static unsigned long long gCapRuns = 0;
// Compilación 168: recorte de bordes negros. Un juego en ventana sin bordes que dibuja su imagen 4:3 en una pantalla
// ancha deja franjas negras a los lados; al meter la ventana entera en la tele 4:3 aparecían además franjas arriba y
// abajo. Cada 15 cuadros la ventana entera se reduce a 704 × 480 en otra textura y se lee (un análisis de retraso); se
// busca el rectángulo con algo más claro que 10/255. Se juntan 8 análisis (unos 2 s) y el recorte cambia solo si el
// rectángulo se mantiene, para que una escena oscura no lo achique. Si aparece imagen fuera del recorte, se amplía en
// el siguiente análisis. Las fracciones son del interior de la ventana, así que sobreviven a un cambio de tamaño.
static bool gCapCrop = true;                    // menú Archivo; encendido por defecto
static float gCropF[4] = { 0, 0, 1, 1 };        // recorte vigente: x0, y0, x1, y1 en fracciones del interior
static float gCropAcc[4] = { 1, 1, 0, 0 };      // unión de los análisis de esta tanda
static int gCropN = 0, gCropStable = 0; static float gCropCand[4] = { 0, 0, 1, 1 };
static ID3D11Texture2D* gCapAn = nullptr; static ID3D11UnorderedAccessView* gCapAnU = nullptr;
static ID3D11Texture2D* gCapAnStg = nullptr; static bool gCapAnPending = false;
// Compilación 169: el recorte nunca es más angosto que 4:3. Quitar todo lo negro también quitaba el negro del propio
// juego (filas oscuras arriba o abajo de su imagen): la imagen crecía y el sobrebarrido de la tele cortaba el marcador.
// Ahora el rectángulo hallado se amplía alrededor de su centro hasta 4:3 (en píxeles de la ventana): se quitan solo las
// franjas que agrega la ventana, y la imagen del juego entra entera, como en la tele con la consola.
static void capCrop43(float sw, float sh) {
    float w = (gCropF[2] - gCropF[0]) * sw, h = (gCropF[3] - gCropF[1]) * sh;
    if (w < 1 || h < 1) return;
    if (w * 3 < h * 4) {   // más angosto que 4:3: se ensancha
        float nw = std::min(sw, h * 4 / 3) / sw, c = (gCropF[0] + gCropF[2]) / 2;
        gCropF[0] = c - nw / 2; gCropF[2] = c + nw / 2;
        if (gCropF[0] < 0) { gCropF[2] -= gCropF[0]; gCropF[0] = 0; } if (gCropF[2] > 1) { gCropF[0] -= gCropF[2] - 1; gCropF[2] = 1; }
    } else {               // más ancho que 4:3: se agranda en alto
        float nh = std::min(sh, w * 3 / 4) / sh, c = (gCropF[1] + gCropF[3]) / 2;
        gCropF[1] = c - nh / 2; gCropF[3] = c + nh / 2;
        if (gCropF[1] < 0) { gCropF[3] -= gCropF[1]; gCropF[1] = 0; } if (gCropF[3] > 1) { gCropF[1] -= gCropF[3] - 1; gCropF[3] = 1; }
    }
    for (int i = 0; i < 4; i++) gCropF[i] = std::clamp(gCropF[i], 0.0f, 1.0f);
}

static HSTRING capStr(const wchar_t* s) { HSTRING h = nullptr; WindowsCreateString(s, (UINT32)wcslen(s), &h); return h; }
template <class T> static void capRel(T*& p) { if (p) { p->Release(); p = nullptr; } }
static void capCloseObj(IInspectable* o) {
    if (!o) return;
    wgc::IClosable* c = nullptr;
    if (SUCCEEDED(o->QueryInterface(wgc::IID_Closable, (void**)&c)) && c) { c->Close(); c->Release(); }
}

// Libretro: las llamadas de vuelta las pone el programa (las mismas que para los núcleos)
static retro_video_refresh_t gCapVideo = nullptr;
static retro_audio_sample_batch_t gCapAudio = nullptr;
static void capInit() {}
static void capDeinit() {}
static unsigned capApi() { return RETRO_API_VERSION; }
static void capSysInfo(retro_system_info* i) {
    *i = {}; i->library_name = "Captura de ventana"; i->library_version = "1"; i->valid_extensions = ""; i->need_fullpath = true;
}
static void capAvInfo(retro_system_av_info* a) {
    *a = {};
    a->geometry.base_width = CAP_W; a->geometry.base_height = CAP_H;
    a->geometry.max_width = CAP_W; a->geometry.max_height = CAP_H; a->geometry.aspect_ratio = 4.0f / 3.0f;
    a->timing.fps = 60000.0 / 1001.0;             // 59.94: los campos del NTSC en color
    a->timing.sample_rate = 48000.0;
}
static void capSetEnv(retro_environment_t) {}
static void capSetVideo(retro_video_refresh_t f) { gCapVideo = f; }
static void capSetSample(retro_audio_sample_t) {}
static void capSetBatch(retro_audio_sample_batch_t f) { gCapAudio = f; }
static void capSetPoll(retro_input_poll_t) {}
static void capSetState(retro_input_state_t) {}
static void capSetPort(unsigned, unsigned) {}
static void capReset() {}
static size_t capSerSize() { return 0; }
static bool capSer(void*, size_t) { return false; }
static bool capUnser(const void*, size_t) { return false; }
static void* capMem(unsigned) { return nullptr; }
static size_t capMemSize(unsigned) { return 0; }

static void capStop() {
    if (gCapSess) { capCloseObj(gCapSess); capRel(gCapSess); }
    if (gCapPool) { capCloseObj(gCapPool); capRel(gCapPool); }
    if (gCapItem) { capRel(gCapItem); }
    if (gCapDev) { capCloseObj(gCapDev); capRel(gCapDev); }
    capRel(gCapSrv); capRel(gCapTex); gCapTexW = gCapTexH = 0;
    for (int i = 0; i < 2; i++) { capRel(gCapStg[i]); gCapStgOk[i] = false; }
    capRel(gCapOutU); capRel(gCapOut);
    capRel(gCapAnU); capRel(gCapAn); capRel(gCapAnStg); gCapAnPending = false;
    for (int i = 0; i < 4; i++) gCropF[i] = (i < 2) ? 0.0f : 1.0f;
    gCropAcc[0] = gCropAcc[1] = 1; gCropAcc[2] = gCropAcc[3] = 0; gCropN = 0; gCropStable = 0;
    gCapGot = false;
}
static void capUnload() { capStop(); logf("Captura de ventana: terminada\n"); }

// Arranca la captura de gCapHwnd sobre nuestro propio dispositivo de Direct3D 11
static bool capLoad(const retro_game_info*) {
    capStop();
    gCapGone = false; gCapAud = 0; gCapRuns = 0;
    HRESULT hr;
    auto fail = [&](const char* what) { logf("Captura de ventana: falló %s (0x%08lX)\n", what, (unsigned long)hr); capStop(); return false; };
    {   IDXGIDevice* dx = nullptr;
        hr = dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dx); if (FAILED(hr)) return fail("IDXGIDevice");
        hr = CreateDirect3D11DeviceFromDXGIDevice(dx, &gCapDev); dx->Release(); if (FAILED(hr)) return fail("CreateDirect3D11DeviceFromDXGIDevice"); }
    {   HSTRING cls = capStr(L"Windows.Graphics.Capture.GraphicsCaptureItem");
        wgc::IItemInterop* io = nullptr;
        hr = RoGetActivationFactory(cls, wgc::IID_ItemInterop, (void**)&io); WindowsDeleteString(cls);
        if (FAILED(hr)) return fail("GraphicsCaptureItem (hace falta Windows 10 1903 o posterior)");
        hr = io->CreateForWindow(gCapHwnd, wgc::IID_Item, (void**)&gCapItem); io->Release();
        if (FAILED(hr)) return fail("CreateForWindow"); }
    wgc::SizeI sz{}; gCapItem->get_Size(&sz);
    if (sz.w < 1 || sz.h < 1) sz = { 640, 480 };
    {   HSTRING cls = capStr(L"Windows.Graphics.Capture.Direct3D11CaptureFramePool");
        wgc::IPoolStatics2* st = nullptr;
        hr = RoGetActivationFactory(cls, wgc::IID_PoolStat2, (void**)&st); WindowsDeleteString(cls);
        if (FAILED(hr)) return fail("Direct3D11CaptureFramePool");
        hr = st->CreateFreeThreaded(gCapDev, wgc::FMT_BGRA8, 2, sz, &gCapPool); st->Release();
        if (FAILED(hr)) return fail("CreateFreeThreaded"); }
    gCapPoolSz = sz;
    hr = gCapPool->CreateCaptureSession(gCapItem, &gCapSess); if (FAILED(hr)) return fail("CreateCaptureSession");
    {   wgc::ISession2* s2 = nullptr;   // sin el puntero del ratón (Windows 10 2004 o posterior; si no se puede, sigue)
        if (SUCCEEDED(gCapSess->QueryInterface(wgc::IID_Session2, (void**)&s2)) && s2) { s2->put_IsCursorCaptureEnabled(0); s2->Release(); } }
    {   wgc::ISession* s = nullptr;
        hr = gCapSess->QueryInterface(wgc::IID_Session, (void**)&s); if (FAILED(hr)) return fail("IGraphicsCaptureSession");
        hr = s->StartCapture(); s->Release(); if (FAILED(hr)) return fail("StartCapture"); }
    // salida de 704 × 480 en la tarjeta y dos copias legibles: se lee la del cuadro anterior, que ya está lista,
    // para no esperar a la tarjeta (un cuadro de retraso)
    {   D3D11_TEXTURE2D_DESC t{}; t.Width = CAP_W; t.Height = CAP_H; t.MipLevels = 1; t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM; t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
        hr = dev->CreateTexture2D(&t, nullptr, &gCapOut); if (FAILED(hr)) return fail("textura de salida");
        dev->CreateUnorderedAccessView(gCapOut, nullptr, &gCapOutU);
        t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        for (int i = 0; i < 2; i++) { hr = dev->CreateTexture2D(&t, nullptr, &gCapStg[i]); if (FAILED(hr)) return fail("copia legible"); gCapStgOk[i] = false; }
        hr = dev->CreateTexture2D(&t, nullptr, &gCapAnStg); if (FAILED(hr)) return fail("copia del análisis de bordes");
        t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_UNORDERED_ACCESS; t.CPUAccessFlags = 0;
        hr = dev->CreateTexture2D(&t, nullptr, &gCapAn); if (FAILED(hr)) return fail("textura del análisis de bordes");
        dev->CreateUnorderedAccessView(gCapAn, nullptr, &gCapAnU); }
    if (!csCap) { ID3DBlob* b = nullptr; if (compile("csCapScale", "cs_5_0", &b)) { dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &csCap); b->Release(); } }
    if (!cbCap) { D3D11_BUFFER_DESC bd{}; bd.ByteWidth = 32; bd.Usage = D3D11_USAGE_DEFAULT; bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER; dev->CreateBuffer(&bd, nullptr, &cbCap); }
    if (!csCap || !cbCap) { hr = E_FAIL; return fail("sombreador de la captura"); }
    gCapBuf.assign((size_t)CAP_W * CAP_H, 0);
    logf("Captura de ventana: \"%s\", %dx%d\n", toUtf8(gCapTitle).c_str(), sz.w, sz.h);
    return true;
}

// Toma el cuadro más nuevo que haya dejado Windows (si hay) y lo copia
static void capPoll() {
    wgc::IFrame* last = nullptr;
    for (int i = 0; i < 8; i++) {
        wgc::IFrame* f = nullptr;
        if (FAILED(gCapPool->TryGetNextFrame(&f)) || !f) break;
        if (last) { capCloseObj(last); last->Release(); }
        last = f;
    }
    if (!last) return;
    wgc::SizeI cs{}; last->get_ContentSize(&cs);
    IInspectable* surf = nullptr; wgc::IDxgiAccess* acc = nullptr; ID3D11Texture2D* ft = nullptr;
    if (SUCCEEDED(last->get_Surface(&surf)) && surf && SUCCEEDED(surf->QueryInterface(wgc::IID_DxgiAccess, (void**)&acc)) && acc)
        acc->GetInterface(__uuidof(ID3D11Texture2D), (void**)&ft);
    if (ft) {
        D3D11_TEXTURE2D_DESC d{}; ft->GetDesc(&d);
        if (!gCapTex || gCapTexW != d.Width || gCapTexH != d.Height) {
            capRel(gCapSrv); capRel(gCapTex);
            D3D11_TEXTURE2D_DESC t{}; t.Width = d.Width; t.Height = d.Height; t.MipLevels = 1; t.ArraySize = 1; t.Format = d.Format;
            t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &gCapTex))) { dev->CreateShaderResourceView(gCapTex, nullptr, &gCapSrv); gCapTexW = d.Width; gCapTexH = d.Height; }
        }
        if (gCapTex) {
            ctx->CopyResource(gCapTex, ft);
            gCapContent = { std::min<INT32>(cs.w, (INT32)gCapTexW), std::min<INT32>(cs.h, (INT32)gCapTexH) };
            gCapGot = gCapContent.w > 0 && gCapContent.h > 0;
        }
        ft->Release();
    }
    capRel(acc); capRel(surf);
    capCloseObj(last); last->Release();
    // la ventana cambió de tamaño: el grupo de cuadros se rehace con el tamaño nuevo
    if (cs.w > 0 && cs.h > 0 && (cs.w != gCapPoolSz.w || cs.h != gCapPoolSz.h)) {
        if (SUCCEEDED(gCapPool->Recreate(gCapDev, wgc::FMT_BGRA8, 2, cs))) { gCapPoolSz = cs; logf("Captura de ventana: nuevo tamaño %dx%d\n", cs.w, cs.h); }
    }
}

// Parte del cuadro con el interior de la ventana (sin barra de título ni bordes), en píxeles del cuadro
static void capClientRect(float& x0, float& y0, float& w, float& h) {
    x0 = 0; y0 = 0; w = (float)gCapContent.w; h = (float)gCapContent.h;
    RECT fr{}, cr{};
    if (FAILED(DwmGetWindowAttribute(gCapHwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &fr, sizeof fr)) || !GetClientRect(gCapHwnd, &cr)) return;
    POINT a{ cr.left, cr.top }, b{ cr.right, cr.bottom };
    if (!ClientToScreen(gCapHwnd, &a) || !ClientToScreen(gCapHwnd, &b)) return;
    float fw = (float)(fr.right - fr.left), fh = (float)(fr.bottom - fr.top);
    if (fw < 1 || fh < 1) return;
    float sx = gCapContent.w / fw, sy = gCapContent.h / fh;   // por si el cuadro y la ventana no miden lo mismo
    float cx0 = std::clamp((a.x - fr.left) * sx, 0.0f, (float)gCapContent.w), cy0 = std::clamp((a.y - fr.top) * sy, 0.0f, (float)gCapContent.h);
    float cx1 = std::clamp((b.x - fr.left) * sx, 0.0f, (float)gCapContent.w), cy1 = std::clamp((b.y - fr.top) * sy, 0.0f, (float)gCapContent.h);
    if (cx1 - cx0 >= 16 && cy1 - cy0 >= 16) { x0 = cx0; y0 = cy0; w = cx1 - cx0; h = cy1 - cy0; }
}

static void capRun() {
    gCapRuns++;
    if (!gCapGone && gCapRuns % 30 == 0 && !IsWindow(gCapHwnd)) {
        gCapGone = true; logf("Captura de ventana: la ventana se cerró\n");
        coreMsg(T(L"la ventana capturada se cerró: queda la última imagen"), 5000);
        PostMessageW(gWnd, WM_APP + 21, 0, 0);   // si la tele estaba encima del juego para jugarlo, deja de estarlo
    }
    if (gCapPool && !gCapGone) capPoll();
    if (gCapGot && csCap) {
        float sx, sy, sw, sh; capClientRect(sx, sy, sw, sh);
        if (gCapCrop && gCapAnU && gCapAnStg && gCapRuns % 15 == 0) {
            // lee el análisis anterior (ya listo) y pide uno nuevo de la ventana entera, estirada a 704 × 480
            if (gCapAnPending) {
                D3D11_MAPPED_SUBRESOURCE m{};
                if (SUCCEEDED(ctx->Map(gCapAnStg, 0, D3D11_MAP_READ, 0, &m))) {
                    int x0 = CAP_W, y0 = CAP_H, x1 = -1, y1 = -1; unsigned lit = 0;
                    for (unsigned y = 0; y < CAP_H; y++) {
                        const uint32_t* s = (const uint32_t*)((const uint8_t*)m.pData + (size_t)y * m.RowPitch);
                        for (unsigned x = 0; x < CAP_W; x++) {
                            uint32_t c = s[x]; unsigned mx = std::max({ c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF });
                            if (mx > 10) { lit++; if ((int)x < x0) x0 = x; if ((int)x > x1) x1 = x; if ((int)y < y0) y0 = y; if ((int)y > y1) y1 = y; }
                        }
                    }
                    ctx->Unmap(gCapAnStg, 0);
                    if (lit > CAP_W * CAP_H / 50) {   // con casi todo negro (un fundido) el análisis no cuenta
                        float f[4] = { (float)x0 / CAP_W, (float)y0 / CAP_H, (float)(x1 + 1) / CAP_W, (float)(y1 + 1) / CAP_H };
                        gCropAcc[0] = std::min(gCropAcc[0], f[0]); gCropAcc[1] = std::min(gCropAcc[1], f[1]);
                        gCropAcc[2] = std::max(gCropAcc[2], f[2]); gCropAcc[3] = std::max(gCropAcc[3], f[3]);
                        // imagen fuera del recorte vigente: se amplía ya
                        if (f[0] < gCropF[0] - 0.005f || f[1] < gCropF[1] - 0.005f || f[2] > gCropF[2] + 0.005f || f[3] > gCropF[3] + 0.005f) {
                            gCropF[0] = std::min(gCropF[0], f[0]); gCropF[1] = std::min(gCropF[1], f[1]);
                            gCropF[2] = std::max(gCropF[2], f[2]); gCropF[3] = std::max(gCropF[3], f[3]);
                            capCrop43(sw, sh);
                            logf("Captura de ventana: recorte ampliado a %.3f %.3f %.3f %.3f\n", gCropF[0], gCropF[1], gCropF[2], gCropF[3]);
                        }
                        if (++gCropN >= 8) {
                            float* a = gCropAcc;
                            bool big = a[2] - a[0] > 0.25f && a[3] - a[1] > 0.25f;
                            bool same = fabsf(a[0] - gCropCand[0]) < 0.005f && fabsf(a[1] - gCropCand[1]) < 0.005f &&
                                        fabsf(a[2] - gCropCand[2]) < 0.005f && fabsf(a[3] - gCropCand[3]) < 0.005f;
                            gCropStable = same ? gCropStable + 1 : 0;
                            for (int i = 0; i < 4; i++) gCropCand[i] = a[i];
                            float old[4]; for (int i = 0; i < 4; i++) { old[i] = gCropF[i]; gCropF[i] = a[i]; }
                            capCrop43(sw, sh);   // se compara el recorte ya llevado a 4:3 con el vigente
                            bool differs = fabsf(old[0] - gCropF[0]) > 0.005f || fabsf(old[1] - gCropF[1]) > 0.005f ||
                                           fabsf(old[2] - gCropF[2]) > 0.005f || fabsf(old[3] - gCropF[3]) > 0.005f;
                            if (!(big && gCropStable >= 1 && differs)) for (int i = 0; i < 4; i++) gCropF[i] = old[i];
                            else {   // el mismo rectángulo dos tandas seguidas (unos 4 s)
                                logf("Captura de ventana: bordes negros recortados: %.3f %.3f %.3f %.3f\n", gCropF[0], gCropF[1], gCropF[2], gCropF[3]);
                            }
                            gCropAcc[0] = gCropAcc[1] = 1; gCropAcc[2] = gCropAcc[3] = 0; gCropN = 0;
                        }
                    }
                }
            }
            float cbA[8] = { sx, sy, sw, sh, 0, 0, (float)CAP_W, (float)CAP_H };
            ctx->UpdateSubresource(cbCap, 0, nullptr, cbA, 0, 0);
            ctx->CSSetShader(csCap, nullptr, 0); ctx->CSSetConstantBuffers(9, 1, &cbCap);
            ctx->CSSetShaderResources(15, 1, &gCapSrv); ctx->CSSetUnorderedAccessViews(5, 1, &gCapAnU, nullptr);
            ctx->Dispatch((CAP_W + 7) / 8, (CAP_H + 7) / 8, 1);
            ID3D11ShaderResourceView* nS0 = nullptr; ID3D11UnorderedAccessView* nU0 = nullptr;
            ctx->CSSetShaderResources(15, 1, &nS0); ctx->CSSetUnorderedAccessViews(5, 1, &nU0, nullptr);
            ctx->CopyResource(gCapAnStg, gCapAn); gCapAnPending = true;
        }
        if (gCapCrop) {   // el recorte vigente, dentro del interior de la ventana
            float nx = sx + gCropF[0] * sw, ny = sy + gCropF[1] * sh;
            sw *= gCropF[2] - gCropF[0]; sh *= gCropF[3] - gCropF[1]; sx = nx; sy = ny;
        }
        // imagen 4:3 en 704 × 480 (píxel de 10/11): la ventana entra entera, con franjas negras si no es 4:3
        double ar = (double)sw / sh, dw = CAP_W, dh = CAP_H;
        if (ar > 4.0 / 3.0) dh = CAP_H * (4.0 / 3.0) / ar; else dw = CAP_W * ar / (4.0 / 3.0);
        float cb[8] = { sx, sy, sw, sh, (float)((CAP_W - dw) / 2), (float)((CAP_H - dh) / 2), (float)dw, (float)dh };
        ctx->UpdateSubresource(cbCap, 0, nullptr, cb, 0, 0);
        ctx->CSSetShader(csCap, nullptr, 0); ctx->CSSetConstantBuffers(9, 1, &cbCap);
        ctx->CSSetShaderResources(15, 1, &gCapSrv); ctx->CSSetUnorderedAccessViews(5, 1, &gCapOutU, nullptr);
        ctx->Dispatch((CAP_W + 7) / 8, (CAP_H + 7) / 8, 1);
        ID3D11ShaderResourceView* nS = nullptr; ID3D11UnorderedAccessView* nU = nullptr;
        ctx->CSSetShaderResources(15, 1, &nS); ctx->CSSetUnorderedAccessViews(5, 1, &nU, nullptr);
        int w = gCapStgCur, r = 1 - gCapStgCur;
        ctx->CopyResource(gCapStg[w], gCapOut); gCapStgOk[w] = true;
        if (gCapStgOk[r]) {
            D3D11_MAPPED_SUBRESOURCE m{};
            if (SUCCEEDED(ctx->Map(gCapStg[r], 0, D3D11_MAP_READ, 0, &m))) {
                for (unsigned y = 0; y < CAP_H; y++) {
                    const uint32_t* s = (const uint32_t*)((const uint8_t*)m.pData + (size_t)y * m.RowPitch);
                    uint32_t* d = &gCapBuf[(size_t)y * CAP_W];
                    for (unsigned x = 0; x < CAP_W; x++) { uint32_t c = s[x]; d[x] = ((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF); }   // RGBA → XRGB
                }
                ctx->Unmap(gCapStg[r], 0);
            }
        }
        gCapStgCur = r;
    }
    // la tele recibe siempre un cuadro (en 480i cada uno da su campo, aunque la ventana no cambie)
    if (gCapVideo) gCapVideo(gCapBuf.data(), CAP_W, CAP_H, CAP_W * 4);
    if (gCapAudio) {
        static const int16_t zero[2 * 1024] = {};
        gCapAud += 48000.0 / (60000.0 / 1001.0);
        size_t n = (size_t)gCapAud; gCapAud -= (double)n;
        while (n > 0) { size_t k = std::min<size_t>(n, 1024); gCapAudio(zero, k); n -= k; }
    }
}
static void capUnloadGame() { capUnload(); }

// El "núcleo" de la captura, con las mismas funciones que un núcleo de libretro
static void capBind(Core& c) {
    c.init = capInit; c.deinit = capDeinit; c.api_version = capApi;
    c.get_system_info = capSysInfo; c.get_system_av_info = capAvInfo;
    c.set_environment = capSetEnv; c.set_video_refresh = capSetVideo;
    c.set_audio_sample = capSetSample; c.set_audio_sample_batch = capSetBatch;
    c.set_input_poll = capSetPoll; c.set_input_state = capSetState;
    c.set_controller_port_device = capSetPort;
    c.reset = capReset; c.run = capRun;
    c.serialize_size = capSerSize; c.serialize = capSer; c.unserialize = capUnser;
    c.load_game = capLoad; c.unload_game = capUnloadGame;
    c.get_memory_data = capMem; c.get_memory_size = capMemSize;
}

// Ventanas que se pueden capturar: visibles, con título, de primer nivel, no de herramientas, no ocultas por Windows
// (las aplicaciones de la tienda suspendidas quedan "encubiertas") y que no sean las de este programa
struct CapCand { HWND h; std::wstring title; };
static BOOL CALLBACK capEnum(HWND h, LPARAM lp) {
    auto& v = *(std::vector<CapCand>*)lp;
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) return TRUE;
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE); if (ex & WS_EX_TOOLWINDOW) return TRUE;
    DWORD cloaked = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof cloaked); if (cloaked) return TRUE;
    wchar_t t[256]; int n = GetWindowTextW(h, t, 256); if (n <= 0) return TRUE;
    RECT r{}; GetWindowRect(h, &r); if (r.right - r.left < 64 || r.bottom - r.top < 48) return TRUE;
    std::wstring s(t, n); if (s == L"Program Manager") return TRUE;
    v.push_back({ h, s });
    return TRUE;
}
