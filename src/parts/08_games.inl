// Retro Perceptual: núcleos, juegos y partidas.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ núcleos, juegos y partidas
static void setTitle(const wchar_t* extra = nullptr);
static void emuCallWorker(const std::function<void()>& fn);
static void unloadCore() {
    if (!core.h) return;
    // la N64 se prepara y se cierra en el hilo de emulación, el mismo donde corre (ver coreOnWorker)
    if (core.sys == SYS_N64) emuCallWorker([] { core.deinit(); }); else core.deinit();
    if (core.sys != SYS_VID) FreeLibrary(core.h);   // la captura de ventana no es una DLL
    core = Core(); gKbCb = nullptr; gDisk = {}; gDiskOk = false; gDiskClose = 0;
}
// Enlaza las funciones del núcleo y le da las llamadas de vuelta del programa (las mismas para las dos copias)
static bool bindCore(Core& c) {
    bool ok = true;
#define LOADF(field, name) c.field = (decltype(c.field))GetProcAddress(c.h, name); if (!c.field) { logf("Al núcleo le falta %s\n", name); ok = false; }
    LOADF(init, "retro_init") LOADF(deinit, "retro_deinit") LOADF(api_version, "retro_api_version")
    LOADF(get_system_info, "retro_get_system_info") LOADF(get_system_av_info, "retro_get_system_av_info")
    LOADF(set_environment, "retro_set_environment") LOADF(set_video_refresh, "retro_set_video_refresh")
    LOADF(set_audio_sample, "retro_set_audio_sample") LOADF(set_audio_sample_batch, "retro_set_audio_sample_batch")
    LOADF(set_input_poll, "retro_set_input_poll") LOADF(set_input_state, "retro_set_input_state")
    LOADF(set_controller_port_device, "retro_set_controller_port_device")
    LOADF(reset, "retro_reset") LOADF(run, "retro_run")
    LOADF(serialize_size, "retro_serialize_size") LOADF(serialize, "retro_serialize") LOADF(unserialize, "retro_unserialize")
    LOADF(load_game, "retro_load_game") LOADF(unload_game, "retro_unload_game")
    LOADF(get_memory_data, "retro_get_memory_data") LOADF(get_memory_size, "retro_get_memory_size")
#undef LOADF
    if (ok) {
        c.set_environment(envCb); c.set_video_refresh(videoCb);
        c.set_audio_sample(audioSampleCb); c.set_audio_sample_batch(audioBatchCb);
        c.set_input_poll(inputPollCb); c.set_input_state(inputStateCb);
    }
    return ok;
}
// Nintendo 64: si junto al programa está Mupen64Plus-Next (mupen64plus_next_libretro.dll), se usa ese en vez de
// ParaLLEl N64. La versión de ParaLLEl que traemos no dibuja a Link en el menú de equipo de Zelda OoT y ahí se
// vuelve muy lenta (100 ms por cuadro); Mupen64Plus-Next es el núcleo de N64 mantenido de libretro y también
// usa Angrylion (el dibujante exacto, por software) con el RSP de bajo nivel.
static std::wstring coreDll(int sys) {
    if (sys == SYS_N64) {
        std::wstring m = gExeDir + L"\\mupen64plus_next_libretro.dll";
        if (GetFileAttributesW(m.c_str()) != INVALID_FILE_ATTRIBUTES) return L"mupen64plus_next_libretro.dll";
    }
    return CORES[sys].dll;
}
static bool loadCore(int sys) {
    if (core.h && core.sys == sys) return true;
    unloadCore();
    if (sys == SYS_VID) {   // la captura de ventana va dentro del programa (07b_capture)
        core.h = GetModuleHandleW(nullptr); capBind(core); core.sys = sys;
        core.set_video_refresh(videoCb); core.set_audio_sample_batch(audioBatchCb); core.init();
        return true;
    }
    std::wstring p = gExeDir + L"\\" + coreDll(sys);
    core.h = LoadLibraryW(p.c_str());
    if (!core.h) {
        std::wstring m = T(L"Falta el núcleo ") + coreDll(sys) + T(L" junto al programa.");
        MessageBoxW(gWnd, m.c_str(), APPNAME, MB_ICONERROR); return false;
    }
    bool ok = bindCore(core);
    if (!ok) { FreeLibrary(core.h); core = Core(); MessageBoxW(gWnd, T(L"El núcleo está incompleto."), APPNAME, MB_ICONERROR); return false; }
    core.sys = sys;
    core.set_environment(envCb);
    core.set_video_refresh(videoCb);
    core.set_audio_sample(audioSampleCb);
    core.set_audio_sample_batch(audioBatchCb);
    core.set_input_poll(inputPollCb);
    core.set_input_state(inputStateCb);
    // la N64 corre en fibras (libco): Windows las ata al hilo que las crea. Si el núcleo se prepara en un hilo
    // y emula en otro, se cae al saltar a su fibra (Mupen64Plus-Next en el primer cuadro; ParaLLEl al cambiar
    // de hilo). Por eso la N64 hace todo, también retro_init, en el hilo de emulación.
    if (sys == SYS_N64) emuCallWorker([] { core.init(); }); else core.init();
    retro_system_info si{}; core.get_system_info(&si);
    logf("Núcleo: %s %s\n", si.library_name ? si.library_name : "?", si.library_version ? si.library_version : "");
    return true;
}
static std::wstring sramPath() { return gSaveDir + L"\\" + gRomBase + L".srm"; }
static std::wstring statePath() {   // espacio 0 = el archivo de siempre (.estado); 1 a 9 = .estado1 ... .estado9
    return gSaveDir + L"\\" + gRomBase + L".estado" + (gSlot > 0 ? std::to_wstring(gSlot) : L"");
}
static std::wstring autoStatePath() { return gSaveDir + L"\\" + gRomBase + L".auto.estado"; }
static bool readFile(const std::wstring& p, std::vector<uint8_t>& out) {
    FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    out.resize(n > 0 ? n : 0); size_t r = n > 0 ? fread(out.data(), 1, n, f) : 0; fclose(f);
    return r == (size_t)n;
}
static bool writeFile(const std::wstring& p, const void* d, size_t n) {
    FILE* f = _wfopen(p.c_str(), L"wb"); if (!f) return false;
    size_t w = fwrite(d, 1, n, f); fclose(f); return w == n;
}
static std::vector<uint8_t> gLastSram;
static void saveSram() {
    if (!gLoaded) return;
    size_t n = core.get_memory_size(RETRO_MEMORY_SAVE_RAM); void* d = core.get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (!n || !d) return;
    if (gLastSram.size() == n && !memcmp(gLastSram.data(), d, n)) return;
    if (writeFile(sramPath(), d, n)) { gLastSram.assign((uint8_t*)d, (uint8_t*)d + n); logf("Partida guardada (%zu bytes)\n", n); }
}
static bool gStats = false;
static void setTitle(const wchar_t* extra) {
    static const wchar_t* cab[3] = { L"compuesto", L"S-Video", L"RGB" };
    static const wchar_t* rfq[4] = { L"RF", L"RF (35 dB)", L"RF (29 dB)", L"RF (25 dB)" };
    wchar_t t[600];
    if (gLoaded) {
        const wchar_t* img = gRaw ? T(L"píxeles crudos") : (gSys == SYS_PC ? T(PC_MONS[gPcMon].shortName) : isArcadeSys(gSys) ? T(L"monitor de arcade") : cfg.rf ? T(rfq[std::clamp(cfg.rfq, 0, 3)]) : T(cab[std::min(cfg.cable, 2)]));
        const wchar_t* hint = (gSys == SYS_PC && !gMouseCap && !extra) ? T(L" — clic para capturar el ratón (Ctrl+F10 lo suelta)") : L"";
        if (gPaused && !extra) extra = T(L"PAUSA");
        if ((gRecOn || gScrOn) && !extra) extra = T(L"● GRABANDO");
        swprintf(t, 600, L"%ls — %ls — %ls%ls%ls%ls", gRomBase.c_str(), APPNAME, img, extra ? L" — " : L"", extra ? extra : L"", hint);
    } else swprintf(t, 600, T(L"%ls — arrastra aquí un juego (suelto o en .zip): Atari 2600, NES, Super Nintendo, Mega Drive, PlayStation, Nintendo 64, PlayStation 2, Saturn, Dreamcast, GameCube, PC Engine, 32X, Commodore 64, arcade o DOS"), APPNAME);
    SetWindowTextW(gWnd, t);
}
