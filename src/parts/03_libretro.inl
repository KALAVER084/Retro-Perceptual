// Retro Perceptual: núcleo libretro.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ núcleo libretro
struct Core {
    HMODULE h = nullptr; int sys = -1;
    void (*init)(void); void (*deinit)(void); unsigned (*api_version)(void);
    void (*get_system_info)(retro_system_info*); void (*get_system_av_info)(retro_system_av_info*);
    void (*set_environment)(retro_environment_t); void (*set_video_refresh)(retro_video_refresh_t);
    void (*set_audio_sample)(retro_audio_sample_t); void (*set_audio_sample_batch)(retro_audio_sample_batch_t);
    void (*set_input_poll)(retro_input_poll_t); void (*set_input_state)(retro_input_state_t);
    void (*set_controller_port_device)(unsigned, unsigned);
    void (*reset)(void); void (*run)(void);
    size_t (*serialize_size)(void); bool (*serialize)(void*, size_t); bool (*unserialize)(const void*, size_t);
    bool (*load_game)(const retro_game_info*); void (*unload_game)(void);
    void* (*get_memory_data)(unsigned); size_t (*get_memory_size)(unsigned);
} core, core2;   // core2: segunda copia del núcleo para el adelanto de cuadros (ver ensureSecond)
static volatile bool gInSecond = false;   // la llamada en curso es de la segunda copia
static retro_disk_control_ext_callback gDisk{}; static bool gDiskOk = false;   // cambio de disco (si el núcleo lo ofrece)
static DWORD gDiskClose = 0;                                                    // momento de cerrar la tapa tras cambiar
static int gSlot = 0;                                                           // espacio de guardado (0 a 9)
static bool gAutoLoadPending = false;                                           // "seguir donde lo dejé": cargar al arrancar
static volatile bool gShotReq = false;                                          // captura pedida (F12)
static RECT gImgRc{};                                                           // rectángulo de la imagen en la ventana
// Cámara lenta del haz: el último cuadro, congelado, vuelto a barrer con un reloj propio (microsegundos de la tele)
static bool gSlowMo = false, gSmPause = false, gSmGhost = true;
// pausa del juego y avance de un cuadro (versión 103); lupa que sigue al ratón (versión 103)
static bool gPaused = false; static volatile LONG gStepReq = 0;
// grabadora (versión 104): lo que sale del núcleo (cuadros y sonido) se guarda tal cual; después se exporta pasándolo por la cadena
static volatile bool gRecOn = false;
static void recVideo(const uint32_t* rgba, unsigned w, unsigned h, unsigned stride); static void recHw(unsigned w, unsigned h, DXGI_FORMAT fmt);
static void recDup(); static void recAudio(const int16_t* d, size_t frames); static void recStop();
// grabar lo que ves (versión 107): la imagen final de cada refresco y el sonido que sale por los parlantes
static volatile bool gScrOn = false; static void scrCapture(ID3D11Texture2D* bb); static void scrStop(); static void scrAudio(const int16_t* d, unsigned frames, unsigned latency);
static DWORD gInfoUntil = 0;   // rótulo con la tele y el cable, unos segundos después de cambiarlos (versión 1.0.0-beta.1)
static void infoFlash() { gInfoUntil = GetTickCount() + 4000; }
static volatile bool gSmSound = false;   // cámara lenta a velocidad real (paso «ojo», sin pausa): el sonido suena (versión 107)
static bool gLupa = false; static int gLupaZ = 4;
static double dwmHz(); static bool smEye(); static double smAutoGain();
static double gDispHz = 60;   // frecuencia del monitor, actualizada una vez por segundo en el bucle principal
// Prueba a ciegas de las líneas de barrido: la misma imagen detenida, una vez con el punto del haz tal cual (líneas
// visibles) y otra con el mismo punto pero normalizado entre líneas (mismo desenfoque vertical, sin huecos). El orden
// es al azar en cada prueba y se elige la que se ve más nítida.
static double gSmT = 0, gSmSpeed = 4000.0, gSmLastQ = 0;
static bool gSmAuto = true;   // cámara lenta: exposición automática (versión 95; ayuda visual, no física)
static int gSmExp = 0;                                       // exposición de la cámara lenta: ×2^gSmExp (0 = luz real)   // tiempo dentro del barrido; µs de tele por segundo real
static double gLineUs = 63.556, gActUs = 52.6;              // duración de una línea y de su parte con imagen (de la consola)
static double gSmH0 = -1, gSmV0 = 0;                          // monitor de PC: inicio de la imagen en la línea (µs) y en el cuadro (líneas)
static bool gLoaded = false, gShutdownReq = false;
static retro_system_av_info gAv{};
static retro_pixel_format gFmt = RETRO_PIXEL_FORMAT_0RGB1555;
static std::string gSysDirU8, gSaveDirU8;
static std::wstring gRomPath, gRomBase;
// Perillas de brillo y contraste de la tele (versión 96). Cada sistema tiene las suyas (Cfg.bri, Cfg.con) y cada juego
// puede guardar las propias encima: un juego oscuro se jugaba con la perilla más arriba. Brillo: nivel del negro, en IRE
// (0 = negro de la consola en negro). Contraste: ganancia de la señal en % (100 = blanco de fábrica); como es la
// corriente del haz, también agranda el punto en lo claro y hace actuar antes al limitador.
static float gBri = 0.0f, gCon = 100.0f;   // las que valen ahora (las del juego o, si no tiene, las del sistema)
static bool gGameKnobs = false;            // el juego abierto tiene perillas propias
static std::wstring knobKey() {
    std::wstring k = gRomBase;
    for (auto& c : k) { c = towlower(c); if (c == L'=' || c == L'[' || c == L']' || c == L';') c = L'_'; }
    return k;
}
static void loadKnobs() {
    gGameKnobs = false;
    if (gRomBase.empty()) return;
    std::wstring ini = gDataDir + L"\\ajustes.ini", k = knobKey(); wchar_t b[32], c2[32];
    GetPrivateProfileStringW(L"brillo_por_juego", k.c_str(), L"", b, 32, ini.c_str());
    GetPrivateProfileStringW(L"contraste_por_juego", k.c_str(), L"", c2, 32, ini.c_str());
    if (!b[0] && !c2[0]) return;
    gGameKnobs = true;
    gBri = b[0] ? std::clamp((float)_wtof(b), -20.0f, 20.0f) : 0.0f;
    gCon = c2[0] ? std::clamp((float)_wtof(c2), 50.0f, 150.0f) : 100.0f;
}
static void saveKnobs() {   // guarda las del juego, o las borra si ya no tiene propias
    if (gRomBase.empty()) return;
    std::wstring ini = gDataDir + L"\\ajustes.ini", k = knobKey(); wchar_t b[32];
    swprintf(b, 32, L"%g", gBri); WritePrivateProfileStringW(L"brillo_por_juego", k.c_str(), gGameKnobs ? b : nullptr, ini.c_str());
    swprintf(b, 32, L"%g", gCon); WritePrivateProfileStringW(L"contraste_por_juego", k.c_str(), gGameKnobs ? b : nullptr, ini.c_str());
}
static std::vector<uint8_t> gRomData;
static retro_keyboard_event_t gKbCb = nullptr;
static std::wstring gMsg; static DWORD gMsgUntil = 0;
static std::wstring gStatsOv;   // compilación 148: los números de F4, que en pantalla completa van en el recuadro (no hay título)
static bool gFull = false;   // pantalla completa
// Valores por defecto de las opciones que declara cada núcleo (clave → valor)
static std::vector<std::pair<std::string, std::string>> gOptDef;
static void optDefault(const char* k, const std::string& v) {
    for (auto& o : gOptDef) if (o.first == k) { o.second = v; return; }
    gOptDef.emplace_back(k, v);
}

// cuadro del sistema convertido a RGBA8 (ancho máximo 2048)
static const unsigned FMAXW = 4096, FMAXH = 4096;   // PS1 a 4×: hasta 2800×2304
static std::vector<uint32_t> gFrame(FMAXW * 1024);
static unsigned gFW = 256, gFH = 224;
static bool gNewFrame = false;
static unsigned gFrameCount = 0;
static int gRot = 0;   // giro de la pantalla pedido por el núcleo (×90°, contra el reloj)

static void RETRO_CALLCONV coreLog(enum retro_log_level lvl, const char* fmt, ...) {
    if (!gLog || lvl < RETRO_LOG_WARN) return;
    va_list ap; va_start(ap, fmt); fprintf(gLog, "[núcleo %d] ", (int)lvl); vfprintf(gLog, fmt, ap); va_end(ap); fflush(gLog);
}

static ID3D11Device* dev = nullptr;
static ID3D11DeviceContext* ctx = nullptr;
