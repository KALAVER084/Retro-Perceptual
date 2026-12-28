// Retro Perceptual: hilo de emulación, dibujo y cámara lenta.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ hilo de emulación
// Con monitores rápidos (240 Hz = 4.2 ms por refresco) un núcleo pesado (N64, PS1 escalada) no cabe
// en un refresco: se pierden refrescos y sufre el sonido. Entonces el núcleo emula el cuadro siguiente
// en este hilo mientras la pantalla muestra el actual (un cuadro más de retraso, solo en ese caso).
static HANDLE gEmuThr = nullptr, gEmuGo = nullptr, gEmuIdle = nullptr;
static volatile bool gEmuQuit = false, gEmuBusy = false;
static volatile int gEmuRuns = 0;
static std::function<void()> gEmuFn;          // llamada suelta al núcleo que debe hacerse en el hilo de emulación
static volatile double gEmuLastDone = 0;      // cuándo terminó el último cuadro del hilo de emulación (ms)
static volatile double gCoreMs = 0;          // tiempo medio de un cuadro del núcleo
static int gPendingRuns = 0;
static double qpcMs() { static LARGE_INTEGER f{}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER q; QueryPerformanceCounter(&q); return q.QuadPart * 1000.0 / f.QuadPart; }
// Adelanto de cuadros (como el "run-ahead" de RetroArch): casi todos los juegos tardan 1 o 2 cuadros en mostrar
// lo que se pulsó (su propio retraso interno). Se emula el cuadro real sin mostrarlo, se guarda el estado, se
// emulan N cuadros más con la misma entrada y se muestra el último; luego se vuelve al estado guardado.
// La imagen llega N cuadros antes y el juego sigue igual. Cuesta N+1 veces la emulación y un guardado por cuadro.
static volatile int gRunAhead = 0; static bool gRaFail = false; static std::vector<uint8_t> gRaBuf;
static bool gRaFailReset() { gRaFail = false; return true; }
// Adelanto con segunda copia (como "Run-Ahead Use Second Instance" de RetroArch): la copia principal emula el
// cuadro real con su sonido y nunca vuelve atrás; su estado se pasa a una segunda copia del núcleo, que emula
// los cuadros adelantados (solo imagen). Así el sonido no pasa nunca por una carga de estado: si un núcleo no
// guarda en el estado algún resto interno de su sonido, no se oye. Windows carga un mismo DLL una sola vez,
// así que la segunda copia es un duplicado del archivo en la carpeta de datos (segunda\). Si algo falla,
// se vuelve al adelanto con una sola copia.
static bool gSecondTried = false, gSecondOk = false;
static void unloadSecond() {
    if (!core2.h) return;
    gInSecond = true;
    if (gSecondOk) core2.unload_game();
    core2.deinit(); gInSecond = false;
    FreeLibrary(core2.h); core2 = Core(); gSecondOk = false;
}
static void ensureSecond() {
    if (gSecondTried) return;
    gSecondTried = true;
    if (core.sys == SYS_VID) return;   // la captura de ventana no tiene estado: sin adelanto
    std::wstring dir = gDataDir + L"\\segunda"; SHCreateDirectoryExW(nullptr, (dir + L"\\partidas").c_str(), nullptr);
    std::wstring src = gExeDir + L"\\" + coreDll(core.sys), dst = dir + L"\\" + coreDll(core.sys);
    CopyFileW(src.c_str(), dst.c_str(), FALSE);
    core2.h = LoadLibraryW(dst.c_str());
    if (!core2.h || core2.h == core.h || !bindCore(core2)) { if (core2.h && core2.h != core.h) FreeLibrary(core2.h); core2 = Core(); logf("Adelanto: sin segunda copia del núcleo (se usa una sola)\n"); return; }
    core2.sys = core.sys;
    gInSecond = true;
    core2.init();
    std::string u8 = toUtf8(gRomPath);
    retro_game_info gi{}; gi.path = u8.c_str(); gi.data = gRomData.empty() ? nullptr : gRomData.data(); gi.size = gRomData.size();
    gSecondOk = core2.load_game(&gi);
    if (gSecondOk) { unsigned dt = core.sys == SYS_PS1 ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_ANALOG, 1) : RETRO_DEVICE_JOYPAD;
                     core2.set_controller_port_device(0, dt); core2.set_controller_port_device(1, dt);
                     if (core.sys == SYS_DC || core.sys == SYS_NAO) { core2.set_controller_port_device(2, RETRO_DEVICE_NONE); core2.set_controller_port_device(3, RETRO_DEVICE_NONE); } }
    gInSecond = false;
    if (!gSecondOk) { unloadSecond(); logf("Adelanto: la segunda copia no pudo cargar el juego (se usa una sola)\n"); }
    else logf("Adelanto: segunda copia del núcleo lista (el sonido no pasa por cargas de estado)\n");
}
static void runOne() {
    int ra = gRunAhead;
    if (ra <= 0) { core.run(); return; }
    if (gSecondOk) {
        gSuppressVideo = true; core.run(); gSuppressVideo = false;      // el cuadro real, con su sonido
        size_t n = core.serialize_size(); if (gRaBuf.size() < n) gRaBuf.resize(n);
        bool ok = n && core.serialize(gRaBuf.data(), n);
        gInSecond = true;
        ok = ok && core2.unserialize(gRaBuf.data(), n);
        if (ok) { gSuppressAudio = true; for (int i = 0; i < ra; i++) { gSuppressVideo = i < ra - 1; core2.run(); } }
        gSuppressVideo = false; gSuppressAudio = false; gInSecond = false;
        if (!ok) { gRaFail = true; logf("Adelanto de cuadros: no se pudo pasar el estado a la segunda copia; desactivado\n"); }
        return;
    }
    gSuppressVideo = true; core.run(); gSuppressVideo = false;          // el cuadro real (con su sonido)
    size_t n = core.serialize_size(); if (gRaBuf.size() < n) gRaBuf.resize(n);
    if (!n || !core.serialize(gRaBuf.data(), n)) { gRaFail = true; logf("Adelanto de cuadros: el núcleo no pudo guardar el estado; desactivado\n"); return; }
    gSuppressAudio = true;
    for (int i = 0; i < ra; i++) { gSuppressVideo = i < ra - 1; core.run(); }
    gSuppressVideo = false; gSuppressAudio = false;
    if (!core.unserialize(gRaBuf.data(), n)) { gRaFail = true; logf("Adelanto de cuadros: el núcleo no pudo volver al estado; desactivado\n"); }
}
static volatile double gCoreMsMax = 0;   // el cuadro más lento del núcleo desde la última anotación
static void runCoreTimed() {
    bool tr = gFrameCount < 3;   // los primeros cuadros de cada juego, paso a paso
    if (tr) logf("Cuadro %llu: empieza\n", (unsigned long long)gFrameCount);
    double a = qpcMs(); runOne();
    if (tr) logf("Cuadro %llu: terminado (%.1f ms)\n", (unsigned long long)gFrameCount, qpcMs() - a); double ms = qpcMs() - a; gCoreMs = gCoreMs * 0.9 + ms * 0.1; if (ms > gCoreMsMax) gCoreMsMax = ms; gFrameCount++;
}
static DWORD WINAPI emuThread(void*) {
    for (;;) {
        WaitForSingleObject(gEmuGo, INFINITE);
        if (gEmuQuit) break;
        if (gEmuFn) { gEmuFn(); gEmuFn = nullptr; }
        else for (int i = 0; i < gEmuRuns && gLoaded; i++) { runCoreTimed(); gEmuLastDone = qpcMs(); }
        gEmuBusy = false; SetEvent(gEmuIdle);
    }
    return 0;
}
static volatile bool gCoreHung = false;   // el núcleo se quedó colgado en un cuadro: no se le espera más
static void emuSync() { if (gEmuBusy && !gCoreHung) WaitForSingleObject(gEmuIdle, INFINITE); }
static volatile double gEmuStartT = 0;
static void emuStart(int runs) { gEmuStartT = qpcMs(); gEmuRuns = runs; gEmuBusy = true; ResetEvent(gEmuIdle); SetEvent(gEmuGo); }
// Núcleos que deben vivir siempre en el mismo hilo, desde la carga hasta el cierre: la N64 (ParaLLEl) se cayó
// al pasar de un hilo a otro a mitad de partida (versión 35), y en el hilo principal no cabe en un refresco
// de 240 Hz (2 a 8 ms por cuadro: trabones). Todo lo suyo (cargar, emular, estados, reiniciar, cerrar) va
// al hilo de emulación.
static bool coreOnWorker() { return gSys == SYS_N64; }
static void emuCallWorker(const std::function<void()>& fn) {
    if (!gEmuThr) { fn(); return; }
    emuSync(); gEmuFn = fn; gEmuBusy = true; ResetEvent(gEmuIdle); SetEvent(gEmuGo); emuSync();
}
static void emuCall(const std::function<void()>& fn) {
    if (!coreOnWorker() || !gEmuThr) { fn(); return; }
    emuSync(); gEmuFn = fn; gEmuBusy = true; ResetEvent(gEmuIdle); SetEvent(gEmuGo); emuSync();
}
static void emuOpen() {
    gEmuGo = CreateEventW(nullptr, FALSE, FALSE, nullptr); gEmuIdle = CreateEventW(nullptr, TRUE, TRUE, nullptr);
    gEmuThr = CreateThread(nullptr, 0, emuThread, nullptr, 0, nullptr);
}
static void emuClose() { emuSync(); gEmuQuit = true; SetEvent(gEmuGo); if (gEmuThr) { WaitForSingleObject(gEmuThr, 2000); CloseHandle(gEmuThr); gEmuThr = nullptr; } }
// mensajes de los núcleos (pueden llegar desde el hilo de emulación)
static CRITICAL_SECTION gMsgCs; static bool gMsgCsInit = false; static std::wstring gPendMsg; static DWORD gPendUntil = 0; static bool gPendNew = false;
static void coreMsg(const std::wstring& m, DWORD ms) {
    if (!gMsgCsInit) return;
    EnterCriticalSection(&gMsgCs); gPendMsg = m; gPendUntil = GetTickCount() + ms; gPendNew = true; LeaveCriticalSection(&gMsgCs);
}
static void passThruOff(bool activate);
static void unloadGame() {
    passThruOff(false);   // compilación 167: la tele deja de quedar encima del juego capturado
    if (gRecOn) recStop();
    if (gScrOn) scrStop();
    if (gCoreHung) { gLoaded = false; return; }   // no se puede cerrar un núcleo que sigue atascado dentro de un cuadro
    emuSync(); gPendingRuns = 0; gThreaded = false;
    if (!gLoaded) return;
    saveSram();
    mouseCapture(false); releaseAllKeys();
    // DOSBox Pure: si la última llamada fue al guardar estado, el núcleo quedó en pausa y necesita
    // un cuadro más antes de cerrarse (si no, se queda esperando para siempre).
    if (gSys == SYS_PC) core.run();
    // guardado automático al cerrar o cambiar de juego ("seguir donde lo dejé"); en DOS no (su estado deja al
    // núcleo en pausa, ver arriba)
    if (gSys != SYS_PC && gFrameCount > 60) {
        size_t n = core.serialize_size(); std::vector<uint8_t> b(n); bool ok = false;
        if (n) emuCall([&] { ok = core.serialize(b.data(), n); });
        if (ok && writeFile(autoStatePath(), b.data(), n)) logf("Guardado automático al salir (%zu KB)\n", n / 1024);
    }
    if (gDiskOk && gDisk.get_eject_state && gDiskClose) { emuCall([] { gDisk.set_eject_state(false); }); gDiskClose = 0; }
    unloadSecond(); gSecondTried = false;
    emuCall([] { core.unload_game(); });
    { CtxLock L; gHwCore = false; gHwFrame = false; gHwSetTex = nullptr; }
    gLoaded = false; gLastSram.clear(); gP.spp = 0;
    ringClear();
}
static void syncSettings();
static void toggleBeam();
// Tamaño del contenido de una imagen de disco: el archivo, la suma de los que lista un .cue o un .m3u,
// o el tamaño lógico que declara la cabecera de un .chd (versión 5)
static unsigned long long discBytes(const std::wstring& path, int depth = 0) {
    WIN32_FILE_ATTRIBUTE_DATA fa{}; if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fa)) return 0;
    unsigned long long sz = ((unsigned long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow;
    std::wstring low = path; for (auto& c : low) c = towlower(c);
    auto ends = [&](const wchar_t* x) { size_t n = wcslen(x); return low.size() > n && low.compare(low.size() - n, n, x) == 0; };
    std::wstring dir = path.substr(0, path.find_last_of(L"\\/") + 1);
    if ((ends(L".cue") || ends(L".m3u")) && depth < 2) {
        std::vector<uint8_t> t; if (!readFile(path, t)) return sz;
        std::string txt(t.begin(), t.end()); unsigned long long total = 0; size_t p = 0;
        while (p < txt.size()) {
            size_t e = txt.find('\n', p); std::string ln = txt.substr(p, e == std::string::npos ? std::string::npos : e - p); p = e == std::string::npos ? txt.size() : e + 1;
            while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
            std::string f;
            if (ends(L".cue")) { size_t a = ln.find("FILE \""); if (a == std::string::npos) continue; size_t b = ln.find('"', a + 6); if (b == std::string::npos) continue; f = ln.substr(a + 6, b - a - 6); }
            else { if (ln.empty() || ln[0] == '#') continue; f = ln; }
            total += discBytes(dir + fromUtf8(f.c_str()), depth + 1);
        }
        return total ? total : sz;
    }
    if (ends(L".chd")) {
        HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            uint8_t hd[48] = {}; DWORD got = 0; ReadFile(h, hd, sizeof(hd), &got, nullptr); CloseHandle(h);
            if (got >= 40 && !memcmp(hd, "MComprHD", 8) && hd[15] == 5) { unsigned long long v = 0; for (int i = 0; i < 8; i++) v = (v << 8) | hd[32 + i]; return v; }
        }
    }
    return sz;
}
// Reconoce el disco por su contenido: Saturn ("SEGA SEGASATURN" al principio de la pista de datos) y GameCube
// (número mágico 0xC2339F3D en el byte 0x1C de la imagen). 'S', 'G' u 0. Las imágenes .chd van comprimidas: no se leen.
static char discKind(const std::wstring& path, int depth = 0) {
    if (depth > 2) return 0;
    size_t dot = path.find_last_of(L'.'); if (dot == std::wstring::npos) return 0;
    std::wstring e = path.substr(dot + 1); for (auto& c : e) c = towlower(c);
    std::wstring dir = path.substr(0, path.find_last_of(L"\\/") + 1);
    auto head = [](const std::wstring& f, char& out) {
        FILE* h = _wfopen(f.c_str(), L"rb"); if (!h) return;
        unsigned char b[64] = {}; size_t n = fread(b, 1, sizeof(b), h); fclose(h);
        if (n >= 32 && b[0x1C] == 0xC2 && b[0x1D] == 0x33 && b[0x1E] == 0x9F && b[0x1F] == 0x3D) { out = 'G'; return; }
        for (size_t o : { (size_t)0, (size_t)16 }) if (n >= o + 15 && !memcmp(b + o, "SEGA SEGASATURN", 15)) { out = 'S'; return; }
        for (size_t o : { (size_t)0, (size_t)16 }) if (n >= o + 15 && !memcmp(b + o, "SEGA SEGAKATANA", 15)) { out = 'D'; return; }
    };
    char k = 0;
    if (e == L"iso" || e == L"bin" || e == L"img" || e == L"gcm") { head(path, k); return k; }
    if (e == L"ccd") { head(path.substr(0, dot) + L".img", k); return k; }
    if (e == L"cue" || e == L"m3u") {
        FILE* h = _wfopen(path.c_str(), L"rb"); if (!h) return 0;
        char line[1024]; std::string first;
        while (fgets(line, sizeof(line), h)) {
            std::string l = line; while (!l.empty() && (l.back() == '\n' || l.back() == '\r' || l.back() == ' ')) l.pop_back();
            if (e == L"m3u") { if (!l.empty() && l[0] != '#') { first = l; break; } continue; }
            size_t q1 = l.find('"'), q2 = q1 == std::string::npos ? q1 : l.find('"', q1 + 1);
            if (l.find("FILE") != std::string::npos && q2 != std::string::npos) { first = l.substr(q1 + 1, q2 - q1 - 1); break; }
        }
        fclose(h);
        if (first.empty()) return 0;
        int n = MultiByteToWideChar(CP_UTF8, 0, first.c_str(), -1, nullptr, 0);
        std::wstring w(n ? n - 1 : 0, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, first.c_str(), -1, &w[0], n);
        std::wstring f = (w.size() > 1 && (w[1] == L':' || w[0] == L'\\')) ? w : dir + w;
        if (e == L"m3u") return discKind(f, depth + 1);
        head(f, k); return k;
    }
    return 0;
}
#include "../arcade_names.h"
// ¿Es el .zip un juego de arcade? FinalBurn Neo reconoce cada juego por el nombre exacto de su .zip
static int zipCandidate(const std::wstring& name, unsigned long long size, int& rank);
static bool isArcadeSet(const std::wstring& path) {
    static std::unordered_set<std::string> set;
    if (set.empty()) { const char* p = ARCADE_NAMES; while (*p) { const char* q = strchr(p, '\n'); if (!q) q = p + strlen(p); set.emplace(p, q - p); p = *q ? q + 1 : q; } }
    size_t sl = path.find_last_of(L"\\/"); std::wstring b = sl == std::wstring::npos ? path : path.substr(sl + 1);
    size_t dot = b.find_last_of(L'.'); if (dot == std::wstring::npos) return false;
    std::wstring e = b.substr(dot + 1); for (auto& c : e) c = towlower(c);
    if (e != L"zip" && e != L"7z") return false;
    std::string n; for (wchar_t c : b.substr(0, dot)) { if (c > 127) return false; n += (char)towlower(c); }
    if (!set.count(n)) return false;
    // un juego de DOS con el mismo nombre (tetris.zip, por ejemplo) trae un .exe, .com o .bat: ese no es de arcade
    if (e == L"zip") {
        FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) return true;
        mz_zip_archive za{}; if (!mz_zip_reader_init_cfile(&za, f, 0, 0)) { fclose(f); return true; }
        bool dos = false; int cnt = (int)mz_zip_reader_get_num_files(&za);
        for (int i = 0; i < cnt && !dos; i++) {
            mz_zip_archive_file_stat st; if (!mz_zip_reader_file_stat(&za, i, &st)) continue;
            std::string fn = st.m_filename; for (auto& c : fn) c = (char)tolower((unsigned char)c);
            for (const char* x : { ".exe", ".com", ".bat" }) if (fn.size() > 4 && fn.compare(fn.size() - 4, 4, x) == 0) dos = true;
            // una ROM de consola con el nombre de un juego de arcade (sonic.zip con el Sonic de Mega Drive dentro):
            // los juegos de arcade no traen .md, .sfc, .nes, etc. (.bin sí, así que ese no cuenta)
            int r = -1; std::wstring wn; for (char c : fn) wn += (wchar_t)(unsigned char)c;
            if (fn.size() > 4 && fn.compare(fn.size() - 4, 4, ".bin") != 0 && zipCandidate(wn, st.m_uncomp_size, r) >= 0) dos = true;
        }
        mz_zip_reader_end(&za); fclose(f);
        if (dos) return false;
    }
    return true;
}
#include "../naomi_names.h"
static bool isNaomiSet(const std::wstring& path) {
    static std::unordered_set<std::string> set;
    if (set.empty()) { const char* p = NAOMI_NAMES; while (*p) { const char* q = strchr(p, '\n'); if (!q) q = p + strlen(p); set.emplace(p, q - p); p = *q ? q + 1 : q; } }
    size_t sl = path.find_last_of(L"\\/"); std::wstring b = sl == std::wstring::npos ? path : path.substr(sl + 1);
    size_t dot = b.find_last_of(L'.'); if (dot == std::wstring::npos) return false;
    std::wstring e = b.substr(dot + 1); for (auto& c : e) c = towlower(c);
    if (e != L"zip" && e != L"7z") return false;
    std::string n; for (wchar_t c : b.substr(0, dot)) { if (c > 127) return false; n += (char)towlower(c); }
    return set.count(n) > 0;
}
static int sysFromFolder(const std::wstring& path);
static void syncBios();
static int gForcedSys = -1;   // sistema decidido por la carpeta del .zip original (al abrir lo que trae dentro)
static int sysForPath(const std::wstring& path) {
    if (gForcedSys >= 0) return gForcedSys;
    {   int f = sysFromFolder(path); if (f >= 0) return f; }
    size_t dot = path.find_last_of(L'.'); if (dot == std::wstring::npos) return -1;
    std::wstring e = L" " + path.substr(dot + 1) + L" "; for (auto& c : e) c = towlower(c);
    if (isNaomiSet(path)) return SYS_NAO;
    if (isArcadeSet(path)) return SYS_ARC;
    {   char k = discKind(path); if (k == 'S') return SYS_SAT; if (k == 'G') return SYS_GC; if (k == 'D') return SYS_DC; }
    // un .bin chico es un cartucho de Atari 2600 (4 a 32 KB; los de Mega Drive empiezan en 128 KB)
    { unsigned long long bs = e == L" bin " ? discBytes(path) : 0; if (bs > 0 && bs <= 65536) return SYS_A26; }
    int first = -1; bool ps2 = false;
    for (int s = 0; s < SYS_COUNT; s++) if (wcsstr(CORES[s].exts, e.c_str())) { if (s == SYS_PS2) ps2 = true; else if (first < 0) first = s; }
    if (!ps2) return first;
    if (first < 0) return SYS_PS2;
    // la misma extensión sirve a PS2 y a PS1 (o a DOS): los DVD de PS2 pasan de 900 MB, un CD no llega
    return discBytes(path) > 900ull * 1024 * 1024 ? (int)SYS_PS2 : first;
}
static void updateMenu();
// Juegos dentro de un .zip. Si el zip trae una ROM o un disco de consola, se descomprime en la carpeta de datos
// (descomprimido\) y se abre como si fuera el archivo suelto; si no trae nada de consola, es un juego de DOS y
// DOSBox Pure lo abre tal cual. Un disco (.cue, .m3u, .ccd, .toc) se descomprime entero (sus pistas vienen
// aparte). La partida guardada lleva el nombre del archivo de dentro, igual que suelto.
static int zipCandidate(const std::wstring& name, unsigned long long size, int& rank) {
    size_t dot = name.find_last_of(L'.'); if (dot == std::wstring::npos) return -1;
    std::wstring e = name.substr(dot + 1); for (auto& c : e) c = towlower(c);
    std::wstring k = L" " + e + L" ";
    if (e == L"zip" || e == L"dosz") return -1;
    if (e == L"bin" && size > 8ull * 1024 * 1024) return -1;          // pista de CD: se entra por su .cue
    if (e == L"bin" && size <= 65536) { rank = 3; return SYS_A26; }   // cartucho de Atari 2600
    if (e == L"iso" && size <= 900ull * 1024 * 1024) return -1;       // imagen chica: DOS
    for (int s = 0; s < SYS_COUNT; s++) if (s != SYS_PC && wcsstr(CORES[s].exts, k.c_str())) {
        rank = (e == L"m3u") ? 6 : (e == L"cue") ? 5 : (e == L"ccd" || e == L"toc") ? 4 : 3;
        return s;
    }
    return -1;
}
// 1: descomprimido en out; 0: no trae juego de consola (DOS); -1: error
static int unzipGame(const std::wstring& zip, std::wstring& out) {
    static std::wstring lastZip, lastOut;
    FILE* f = _wfopen(zip.c_str(), L"rb"); if (!f) return -1;
    mz_zip_archive za{}; if (!mz_zip_reader_init_cfile(&za, f, 0, 0)) { fclose(f); return -1; }
    int n = (int)mz_zip_reader_get_num_files(&za), best = -1, bestRank = -1; unsigned long long bestSz = 0;
    std::vector<std::wstring> names(n);
    for (int i = 0; i < n; i++) {
        mz_zip_archive_file_stat st; if (!mz_zip_reader_file_stat(&za, i, &st) || st.m_is_directory) continue;
        if (st.m_bit_flag & 0x800) names[i] = fromUtf8(st.m_filename);   // nombre en UTF-8
        else {   // sin la marca de UTF-8 el nombre va en la página de códigos 437 (la del zip original de DOS)
            int k = MultiByteToWideChar(437, 0, st.m_filename, -1, nullptr, 0);
            names[i].resize(k > 0 ? k - 1 : 0); if (k > 1) MultiByteToWideChar(437, 0, st.m_filename, -1, &names[i][0], k);
        }
        int r = -1; if (zipCandidate(names[i], st.m_uncomp_size, r) < 0) continue;
        if (r > bestRank || (r == bestRank && st.m_uncomp_size > bestSz)) { best = i; bestRank = r; bestSz = st.m_uncomp_size; }
    }
    if (best < 0) { mz_zip_reader_end(&za); fclose(f); return 0; }
    std::wstring dir = gDataDir + L"\\descomprimido";
    auto dest = [&](int i) { std::wstring r = names[i]; for (auto& c : r) if (c == L'/') c = L'\\'; return dir + L"\\" + r; };
    if (zip == lastZip && dest(best) == lastOut && GetFileAttributesW(lastOut.c_str()) != INVALID_FILE_ATTRIBUTES) {
        mz_zip_reader_end(&za); fclose(f); out = lastOut; return 1;   // el mismo zip otra vez: ya está descomprimido
    }
    // vaciar lo descomprimido antes (un disco de PS2 ocupa gigas)
    { std::wstring dd = dir + L'\0'; SHFILEOPSTRUCTW op{}; op.wFunc = FO_DELETE; op.pFrom = dd.c_str();
      op.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT; SHFileOperationW(&op); }
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    std::wstring bn = names[best]; for (auto& c : bn) c = towlower(c);
    bool all = bestRank >= 4;   // .m3u, .cue, .ccd, .toc: descomprimir también sus pistas
    if (gWnd) { SetWindowTextW(gWnd, (std::wstring(APPNAME) + T(L" — descomprimiendo…")).c_str()); }
    bool ok = true;
    for (int i = 0; i < n && ok; i++) {
        if (names[i].empty() || (!all && i != best)) continue;
        // nada fuera de la carpeta: sin rutas absolutas ni ".."
        if (names[i].find(L"..") != std::wstring::npos || names[i][0] == L'/' || names[i][0] == L'\\' || names[i].find(L':') != std::wstring::npos) continue;
        std::wstring d = dest(i); size_t sl = d.find_last_of(L'\\');
        SHCreateDirectoryExW(nullptr, d.substr(0, sl).c_str(), nullptr);
        FILE* o = _wfopen(d.c_str(), L"wb"); if (!o) { ok = false; break; }
        ok = mz_zip_reader_extract_to_cfile(&za, i, o, 0) != 0; fclose(o);
    }
    mz_zip_reader_end(&za); fclose(f);
    if (!ok) return -1;
    out = dest(best); lastZip = zip; lastOut = out;
    logf("Descomprimido de %s: %s\n", toUtf8(zip).c_str(), toUtf8(names[best]).c_str());
    return 1;
}
// La PS2 necesita el BIOS de una consola propia, en la carpeta de datos del programa
static bool ps2BiosReady() {
    std::wstring dir = gDataDir + L"\\pcsx2\\bios";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd); bool any = false;
    if (h != INVALID_HANDLE_VALUE) { do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.nFileSizeLow >= 4u * 1024 * 1024) any = true; } while (!any && FindNextFileW(h, &fd)); FindClose(h); }
    if (any) return true;
    MessageBoxW(gWnd, (T(L"Para la PlayStation 2 hace falta el BIOS de tu consola (un archivo .bin de 4 MB, por ejemplo SCPH-39001.bin).\n\n"
                       L"Cópialo en esta carpeta y vuelve a abrir el juego:\n") + gBiosDir).c_str(), APPNAME, MB_ICONINFORMATION);
    ShellExecuteW(nullptr, L"open", gBiosDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return false;
}
// Saturn: el núcleo exige el BIOS de una consola propia en la carpeta de datos (la de sistema del núcleo)
static bool saturnBiosReady() {
    for (const wchar_t* n : { L"mpr-17933.bin", L"sega_101.bin" })
        if (GetFileAttributesW((gDataDir + L"\\" + n).c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    MessageBoxW(gWnd, (T(L"Para la Sega Saturn hace falta el BIOS de tu consola: mpr-17933.bin (americana o europea) o "
                       L"sega_101.bin (japonesa).\n\nCópialo en esta carpeta y vuelve a abrir el juego:\n") + gBiosDir).c_str(), APPNAME, MB_ICONINFORMATION);
    ShellExecuteW(nullptr, L"open", gBiosDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return false;
}
// GameCube: Dolphin necesita su carpeta Sys en dolphin-emu\Sys dentro de la carpeta de sistema; se copia sola si
// viene junto al programa (carpeta "dolphin-emu\Sys" al lado del .exe)
static bool dolphinSysReady() {
    std::wstring dst = gDataDir + L"\\dolphin-emu\\Sys";
    if (GetFileAttributesW((dst + L"\\GameSettings").c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring src = exe; src = src.substr(0, src.find_last_of(L"\\")) + L"\\dolphin-emu\\Sys";
    if (GetFileAttributesW(src.c_str()) != INVALID_FILE_ATTRIBUTES) {
        SHCreateDirectoryExW(nullptr, (gDataDir + L"\\dolphin-emu").c_str(), nullptr);
        std::wstring from = src + L'\0', to = dst + L'\0';   // dobles ceros finales para SHFileOperation
        from.push_back(0); to.push_back(0);
        SHFILEOPSTRUCTW op{}; op.wFunc = FO_COPY; op.pFrom = from.c_str(); op.pTo = to.c_str();
        op.fFlags = FOF_NOCONFIRMATION | FOF_NOCONFIRMMKDIR | FOF_SILENT | FOF_NOERRORUI;
        if (SHFileOperationW(&op) == 0 && GetFileAttributesW((dst + L"\\GameSettings").c_str()) != INVALID_FILE_ATTRIBUTES) { logf("Carpeta Sys de Dolphin copiada\n"); return true; }
    }
    SHCreateDirectoryExW(nullptr, dst.c_str(), nullptr);
    MessageBoxW(gWnd, (T(L"Para la GameCube, el núcleo Dolphin necesita su carpeta Sys (viene con Dolphin).\n\nCopia el contenido de esa "
                       L"carpeta Sys aquí y vuelve a abrir el juego:\n") + dst).c_str(), APPNAME, MB_ICONINFORMATION);
    ShellExecuteW(nullptr, L"open", dst.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return false;
}
static bool gRaFailReset();
// Juegos de varios discos sueltos: "Juego (Disc 1).cue", "Juego (Disc 2).cue"... Si al abrir uno están los otros en
// la misma carpeta, se arma una lista .m3u (en la carpeta de datos, con el nombre del disco 1 para que las partidas
// sigan siendo las mismas) y se abre esa: así el núcleo puede cambiar de disco. Devuelve la lista o "" si no aplica.
static int gStartDisc = 0;   // disco con el que arrancar (el que se abrió), índice desde 0
static std::wstring multiDiscM3u(const std::wstring& path) {
    size_t sl = path.find_last_of(L"\\/"), dot = path.find_last_of(L'.');
    if (sl == std::wstring::npos || dot == std::wstring::npos || dot < sl) return L"";
    std::wstring ext = path.substr(dot); for (auto& c : ext) c = towlower(c);
    if (ext != L".cue" && ext != L".chd" && ext != L".ccd" && ext != L".iso") return L"";
    std::wstring name = path.substr(sl + 1), low = name; for (auto& c : low) c = towlower(c);
    size_t at = std::wstring::npos;
    for (const wchar_t* k : { L"(disc ", L"(disk ", L"(cd ", L"(cd" }) {
        size_t q = low.find(k); if (q != std::wstring::npos) { at = q + wcslen(k); break; }
    }
    if (at == std::wstring::npos || at >= name.size() || name[at] < L'1' || name[at] > L'9') return L"";
    if (at + 1 < name.size() && iswdigit(name[at + 1])) return L"";
    std::wstring dir = path.substr(0, sl + 1);
    std::vector<std::wstring> discs; int opened = -1;
    for (wchar_t d = L'1'; d <= L'9'; d++) {
        std::wstring n = name; n[at] = d; std::wstring f = dir + n;
        if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES) { if (d > L'1') break; else continue; }
        if (d == name[at]) opened = (int)discs.size();
        discs.push_back(f);
    }
    if (discs.size() < 2 || opened < 0) return L"";
    std::wstring first = discs[0].substr(discs[0].find_last_of(L"\\/") + 1);
    first = first.substr(0, first.find_last_of(L'.'));
    std::wstring mdir = gDataDir + L"\\discos"; CreateDirectoryW(mdir.c_str(), nullptr);
    std::wstring m3u = mdir + L"\\" + first + L".m3u";
    std::string body; for (auto& f : discs) body += toUtf8(f) + "\n";
    if (!writeFile(m3u, body.data(), body.size())) return L"";
    gStartDisc = opened;
    logf("Juego de %zu discos: lista %s (arranca en el disco %d)\n", discs.size(), toUtf8(m3u).c_str(), opened + 1);
    return m3u;
}
// Juegos recientes (los últimos 10, el primero es el último abierto)
static std::vector<std::wstring> gRecent;
static HMENU gRecentMenu = nullptr;
static void rebuildRecentMenu();
static void loadRecents() {
    gRecent.clear();
    for (int i = 0; i < 10; i++) {
        wchar_t b[MAX_PATH * 2] = L""; GetPrivateProfileStringW(L"recientes", (L"r" + std::to_wstring(i)).c_str(), L"", b, MAX_PATH * 2, iniPath().c_str());
        if (b[0]) gRecent.push_back(b);
    }
}
static void saveRecents() {
    for (int i = 0; i < 10; i++)
        WritePrivateProfileStringW(L"recientes", (L"r" + std::to_wstring(i)).c_str(), i < (int)gRecent.size() ? gRecent[i].c_str() : L"", iniPath().c_str());
}
static void addRecent(const std::wstring& p) {
    std::wstring low = p; for (auto& c : low) c = towlower(c);
    for (size_t i = 0; i < gRecent.size(); i++) { std::wstring l = gRecent[i]; for (auto& c : l) c = towlower(c); if (l == low) { gRecent.erase(gRecent.begin() + i); break; } }
    gRecent.insert(gRecent.begin(), p); if (gRecent.size() > 10) gRecent.resize(10);
    saveRecents(); rebuildRecentMenu();
}
static bool loadGameImpl(const std::wstring& path);
static bool loadGame(const std::wstring& path) {
    gStartDisc = 0;
    bool ok = loadGameImpl(path);
    if (ok) addRecent(path);
    return ok;
}
// Juegos del motor Build (Duke Nukem 3D, Blood, Shadow Warrior, Redneck Rampage): con el búfer lineal de VESA,
// DOSBox deja partes de la imagen sin redibujar. Se reconocen por su ejecutable, dentro del .zip o en la carpeta.
static bool isBuildExe(std::wstring n) {
    size_t sl = n.find_last_of(L"\\/"); if (sl != std::wstring::npos) n = n.substr(sl + 1);
    for (auto& c : n) c = towlower(c);
    for (auto x : { L"duke3d.exe", L"blood.exe", L"sw.exe", L"redneck.exe" }) if (n == x) return true;
    return false;
}
static bool isBuildGame(const std::wstring& path) {
    std::wstring low = path; for (auto& c : low) c = towlower(c);
    if (low.size() > 4 && low.compare(low.size() - 4, 4, L".zip") == 0) {
        FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) return false;
        mz_zip_archive za{}; if (!mz_zip_reader_init_cfile(&za, f, 0, 0)) { fclose(f); return false; }
        bool hit = false; int n = (int)mz_zip_reader_get_num_files(&za);
        for (int i = 0; i < n && !hit; i++) { mz_zip_archive_file_stat st; if (mz_zip_reader_file_stat(&za, i, &st)) hit = isBuildExe(fromUtf8(st.m_filename)); }
        mz_zip_reader_end(&za); fclose(f); return hit;
    }
    DWORD a = GetFileAttributesW(path.c_str()); if (a == INVALID_FILE_ATTRIBUTES) return false;
    std::wstring dir = path;
    if (!(a & FILE_ATTRIBUTE_DIRECTORY)) { size_t sl = path.find_last_of(L"\\/"); dir = sl == std::wstring::npos ? L"." : path.substr(0, sl); }
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((dir + L"\\*.exe").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) return false;
    bool hit = false; do hit = isBuildExe(fd.cFileName); while (!hit && FindNextFileW(h, &fd));
    FindClose(h); return hit;
}
static bool loadGameImpl(const std::wstring& path) {
    if (gCoreHung) { MessageBoxW(gWnd, T(L"El núcleo anterior quedó colgado. Cierra el programa y vuelve a abrirlo."), APPNAME, MB_ICONWARNING); return false; }
    logf("Abriendo: %s\n", toUtf8(path).c_str());
    syncBios();
    gRaFailReset();
    emuSync();
    {   std::wstring low = path; for (auto& c : low) c = towlower(c);
        int fs = gForcedSys >= 0 ? -1 : sysFromFolder(path);
        bool keepZip = fs == SYS_ARC || fs == SYS_NAO || fs == SYS_PC;   // arcade y DOS abren el .zip tal cual
        if (low.size() > 4 && low.compare(low.size() - 4, 4, L".zip") == 0 && !keepZip && (fs >= 0 || (!isArcadeSet(path) && !isNaomiSet(path)))) {
            logf("Buscando la ROM dentro del .zip (carpeta de sistema: %d)\n", fs);
            std::wstring inner; int r = unzipGame(path, inner);
            if (r < 0) { MessageBoxW(gWnd, T(L"No se pudo descomprimir el archivo .zip."), APPNAME, MB_ICONERROR); setTitle(); return false; }
            if (r > 0) { gForcedSys = fs; bool ok = loadGameImpl(inner); gForcedSys = -1; return ok; }   // la ROM o el disco de dentro, como si fuera suelto
        }   // sin juego de consola dentro: DOS
    }
    {   std::wstring m = multiDiscM3u(path); if (!m.empty()) { int sd = gStartDisc; bool r = loadGameImpl(m); gStartDisc = sd; return r; } }
    int sys = sysForPath(path);
    if (sys < 0) { MessageBoxW(gWnd, T(L"No reconozco este tipo de archivo.\nSuper Nintendo: .sfc .smc\nNES: .nes\nMega Drive / Master System: .md .gen .bin .sms\nPlayStation: .cue .chd .pbp .m3u\nNintendo 64: .z64 .n64 .v64\nPlayStation 2: .iso .chd\nSega Saturn: .cue .ccd .m3u (no .chd)\nGameCube: .iso .gcm .gcz .rvz .ciso\nDreamcast: .gdi .cdi .cue\nAtari 2600: .a26 .bin\nPC Engine: .pce .sgx\nSega 32X: .32x\nCommodore 64: .d64 .t64 .prg .crt .tap\nArcade: el .zip con el nombre del juego (FinalBurn Neo; Naomi y Atomiswave con Flycast)\nDOS: .zip .exe .com .bat .iso .img\nCualquiera de ellos también dentro de un .zip."), APPNAME, MB_ICONWARNING); return false; }
    logf("Sistema: %ls\n", CORES[sys].name);
    unloadGame();
    if (!loadCore(sys)) return false;
    switchSys(sys);
    retro_system_info si{}; core.get_system_info(&si);
    std::vector<uint8_t> data;
    if (!si.need_fullpath) {
        if (!readFile(path, data) || data.empty()) { MessageBoxW(gWnd, T(L"No se pudo leer el archivo."), APPNAME, MB_ICONERROR); return false; }
    }
    gRomData.swap(data); gRomPath = path;
    size_t sl = path.find_last_of(L"\\/"); std::wstring base = path.substr(sl == std::wstring::npos ? 0 : sl + 1);
    size_t dot = base.find_last_of(L'.'); gRomBase = dot == std::wstring::npos ? base : base.substr(0, dot);
    std::string u8 = toUtf8(path);
    retro_game_info gi{}; gi.path = u8.c_str(); gi.data = gRomData.empty() ? nullptr : gRomData.data(); gi.size = gRomData.size();
    gShutdownReq = false;
    gRot = 0;
    // Juego de DOS: nombre para recordar su monitor y su tarjeta; el monitor guardado para él (o el general) antes de
    // arrancar, porque de él depende la tarjeta que emula DOSBox
    std::wstring dosKey;
    if (sys == SYS_PC) {
        size_t s2 = path.find_last_of(L"\\/"); dosKey = s2 == std::wstring::npos ? path : path.substr(s2 + 1);
        if (dosKey.empty() && s2 != std::wstring::npos) { std::wstring p2 = path.substr(0, s2); size_t s3 = p2.find_last_of(L"\\/"); dosKey = s3 == std::wstring::npos ? p2 : p2.substr(s3 + 1); }
        for (auto& c : dosKey) { c = towlower(c); if (c == L'=' || c == L'[' || c == L']' || c == L';') c = L'_'; }
        int m = (int)GetPrivateProfileIntW(L"monitor_por_juego", dosKey.c_str(), -1, iniPath().c_str());
        if (m < 0 || m >= PCM_COUNT) m = gPcMonGen;
        if (m != gPcMon) {
            gCfgSys[slotOf(gSys)] = cfg; gPcMon = m; cfg = gCfgSys[slotOf(gSys)]; pcPreset(cfg, m);
            logf("Monitor de este juego: %s\n", toUtf8(PC_MONS[m].shortName).c_str());
        }
    }
    gCardLoaded = sys == SYS_PC ? PC_MONS[gPcMon].card : 0;      // la tarjeta gráfica se elige al arrancar el DOS
    // motor Build con la tarjeta por defecto: "S3 sin búfer lineal" sola (si se eligió otra a mano, manda esa)
    // Tarjeta SVGA de este juego: la que se eligió para él antes; si no, S3 sin búfer lineal en el motor Build
    // (con la general por defecto); si no, la general
    gSvgaNow = -1; gSvgaKey.clear();
    if (sys == SYS_PC) {
        const std::wstring& k = dosKey;
        gSvgaKey = k;
        int st = (int)GetPrivateProfileIntW(L"tarjeta_por_juego", k.c_str(), -1, iniPath().c_str());
        if (st >= 0 && st < SVGA_COUNT) { gSvgaNow = st; logf("Tarjeta SVGA guardada para este juego: %s\n", SVGA_KEYS[st]); }
        else if (gCardLoaded == 0 && gDosSvga == 0 && isBuildGame(path)) { gSvgaNow = 1; logf("Juego del motor Build: tarjeta SVGA S3 sin búfer lineal\n"); }
        else gSvgaNow = gDosSvga;
    }
    gCgaLoaded = gCardLoaded == 1 || gCardLoaded == 2;
    gHwCore = false; gHwFrame = false; gHwSetTex = nullptr; gHwVersion = 1; gHw = {};
    if (sys == SYS_PS2 && !ps2BiosReady()) return false;
    if (sys == SYS_SAT && !saturnBiosReady()) return false;
    if (sys == SYS_GC && !dolphinSysReady()) return false;
    if (sys == SYS_DC) SHCreateDirectoryExW(nullptr, (gDataDir + L"\\dc").c_str(), nullptr);   // ahí guarda Flycast la VMU (vmu_save_A1.bin)
    // juego de varios discos abierto por un disco que no es el primero: el núcleo arranca en ese (si lo permite)
    if (gStartDisc > 0 && gDisk.set_initial_image) { std::string pth = u8; gDisk.set_initial_image((unsigned)gStartDisc, pth.c_str()); }
    gDiskClose = 0;
    bool loadedOk = false; emuCall([&] { loadedOk = core.load_game(&gi); });
    if (!loadedOk) {
        MessageBoxW(gWnd, sys == SYS_PS2 ? T(L"El núcleo de PS2 no pudo cargar este juego. Revisa el BIOS y el registro (registro.txt).") : T(L"El núcleo no pudo cargar este juego."), APPNAME, MB_ICONERROR);
        gHwCore = false; return false;
    }
    if (gHwCore && gHw.context_reset) { logf("Contexto gráfico listo para el núcleo\n"); gHw.context_reset(); }
    core.get_system_av_info(&gAv);
    unsigned devType = sys == SYS_PS1 ? RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_ANALOG, 1) : RETRO_DEVICE_JOYPAD; // PS1: DualShock
    emuCall([&] { core.set_controller_port_device(0, sys == SYS_PC ? dosPadDevice(0) : devType);
                  core.set_controller_port_device(1, sys == SYS_PC ? dosPadDevice(1) : devType);
                  // Flycast lee las ranuras de los mandos (VMU, vibración) solo cuando ya se le dijeron los 4 puertos:
                  // con 2, el mando quedaba sin VMU (versión 101)
                  if (sys == SYS_DC || sys == SYS_NAO) { core.set_controller_port_device(2, RETRO_DEVICE_NONE); core.set_controller_port_device(3, RETRO_DEVICE_NONE); } });
    gLoaded = true; gFrameCount = 0; loadKnobs();
    std::vector<uint8_t> sram;
    size_t n = core.get_memory_size(RETRO_MEMORY_SAVE_RAM); void* d = core.get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (n && d && readFile(sramPath(), sram) && !sram.empty()) { memcpy(d, sram.data(), sram.size() < n ? sram.size() : n); logf("Partida cargada\n"); }
    if (n && d) gLastSram.assign((uint8_t*)d, (uint8_t*)d + n);
    logf("Juego: %s  [%ls]  (%.4f cuadros/s, sonido %.1f Hz)\n", u8.c_str(), CORES[sys].name, gAv.timing.fps, gAv.timing.sample_rate);
    syncSettings(); updateMenu(); setTitle();
    return true;
}
// Ventana de Windows por la tele (compilación 120): la captura entra como un sistema más (ver 07b_capture)
static bool startCapture(HWND h, const std::wstring& title) {
    if (gCoreHung) { MessageBoxW(gWnd, T(L"El núcleo anterior quedó colgado. Cierra el programa y vuelve a abrirlo."), APPNAME, MB_ICONWARNING); return false; }
    emuSync();
    unloadGame();
    if (!loadCore(SYS_VID)) return false;
    switchSys(SYS_VID);
    gCapHwnd = h; gCapTitle = title;
    gHwCore = false; gHwFrame = false; gHwSetTex = nullptr; gHw = {};
    gFmt = RETRO_PIXEL_FORMAT_XRGB8888;
    gRomData.clear(); gRomPath.clear();
    // nombre para las capturas F12 y las grabaciones: el título, sin caracteres que no valen en un archivo
    gRomBase = title.substr(0, 60);
    for (auto& c : gRomBase) if (wcschr(L"\\/:*?\"<>|", c) || c < 32) c = L'_';
    while (!gRomBase.empty() && (gRomBase.back() == L' ' || gRomBase.back() == L'.')) gRomBase.pop_back();
    if (gRomBase.empty()) gRomBase = L"Ventana";
    gShutdownReq = false; gRot = 0;
    if (!core.load_game(nullptr)) {
        MessageBoxW(gWnd, T(L"No se pudo capturar esa ventana. Hace falta Windows 10 (versión 1903) o posterior; los detalles quedan en registro.txt."), APPNAME, MB_ICONERROR);
        return false;
    }
    core.get_system_av_info(&gAv);
    gLoaded = true; gFrameCount = 0; loadKnobs();
    logf("Juego: ventana \"%s\"  [%ls]  (%.4f cuadros/s, sonido %.1f Hz)\n", toUtf8(title).c_str(), CORES[SYS_VID].name, gAv.timing.fps, gAv.timing.sample_rate);
    syncSettings(); updateMenu(); setTitle();
    return true;
}
static void saveState() {
    emuSync();
    if (!gLoaded) return;
    size_t n = core.serialize_size(); std::vector<uint8_t> b(n);
    bool sok = false; if (n) emuCall([&] { sok = core.serialize(b.data(), n); });
    static std::wstring m;
    m = (sok && writeFile(statePath(), b.data(), n)) ? T(L"estado guardado en el espacio ") + std::to_wstring(gSlot)
                                                     : std::wstring(T(L"este juego no permite guardar estado ahora"));
    setTitle(m.c_str());
}
static void loadState() {
    emuSync();
    if (!gLoaded) return;
    std::vector<uint8_t> b;
    bool rok = false; if (readFile(statePath(), b)) emuCall([&] { rok = core.unserialize(b.data(), b.size()); });
    static std::wstring m;
    m = rok ? T(L"estado cargado del espacio ") + std::to_wstring(gSlot) : T(L"no hay estado guardado en el espacio ") + std::to_wstring(gSlot);
    setTitle(m.c_str());
}
static void changeSlot(int d) {
    gSlot = (gSlot + d + 10) % 10;
    std::vector<uint8_t> tmp; bool has = gLoaded && GetFileAttributesW(statePath().c_str()) != INVALID_FILE_ATTRIBUTES;
    static std::wstring m; m = T(L"espacio de guardado ") + std::to_wstring(gSlot) + (has ? T(L" (tiene un estado)") : T(L" (vacío)"));
    gMsg = m; gMsgUntil = GetTickCount() + 2500; setTitle(m.c_str());
}
static void nextDisc() {
    static std::wstring m;
    if (!gLoaded || !gDiskOk) { m = T(L"este juego no tiene cambio de disco"); setTitle(m.c_str()); return; }
    emuSync();
    unsigned n = 0, idx = 0; emuCall([&] { n = gDisk.get_num_images(); idx = gDisk.get_image_index ? gDisk.get_image_index() : 0; });
    if (n < 2) { m = T(L"este juego tiene un solo disco"); setTitle(m.c_str()); return; }
    unsigned nx = (idx + 1) % n;
    // como en la consola: se abre la tapa, se cambia el disco y se cierra un momento después (si se hace todo en el
    // mismo instante, algunos juegos no notan el cambio)
    emuCall([&] { gDisk.set_eject_state(true); gDisk.set_image_index(nx); });
    gDiskClose = GetTickCount() + 700;
    m = T(L"disco ") + std::to_wstring(nx + 1) + T(L" de ") + std::to_wstring(n) + T(L": cerrando la tapa…");
    gMsg = m; gMsgUntil = GetTickCount() + 3000; setTitle(m.c_str());
    logf("Cambio al disco %u de %u\n", nx + 1, n);
}
static void continueLast() {
    if (gRecent.empty()) { MessageBoxW(gWnd, T(L"Todavía no hay juegos recientes."), APPNAME, MB_ICONINFORMATION); return; }
    std::wstring p = gRecent[0];
    if (!loadGame(p)) return;
    gAutoLoadPending = GetFileAttributesW(autoStatePath().c_str()) != INVALID_FILE_ATTRIBUTES;
    if (!gAutoLoadPending) setTitle(T(L"no había guardado automático: empieza desde el principio"));
}
// Cosas pendientes que se hacen fuera de un cuadro del núcleo: atajos del mando, cerrar la tapa del disco,
// cargar el guardado automático
static void command(int id); static void cableNext();
static void toggleFull();
static void toggleSlow(); static void togglePause(); static void stepFrame(); static void recToggle();
static bool hotkey(WPARAM vk);
// Cámara lenta con el mando (sin el botón central): cruceta línea a línea (con repetición al mantener), cruz/A pausa,
// R1/L1 velocidad, triángulo/Y lo ya dibujado, cuadrado/X ocultar la ayuda. Start sale (ver sampleInput).
static void slowPad() {
    static uint32_t prev = 0; static DWORD rep[4] = {};
    uint32_t cur = gPadBtn[0] | gPadBtn[1];
    if (!gSlowMo || (cur & (1u << SDL_CONTROLLER_BUTTON_GUIDE))) { prev = cur; return; }
    auto down = [&](int k) { return (cur >> k & 1u) != 0; };
    auto press = [&](int k) { return down(k) && !(prev >> k & 1u); };
    if (press(SDL_CONTROLLER_BUTTON_A)) hotkey(VK_SPACE);
    if (press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) hotkey(VK_ADD);
    if (press(SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) hotkey(VK_SUBTRACT);
    if (press(SDL_CONTROLLER_BUTTON_Y)) hotkey('G');
    if (press(SDL_CONTROLLER_BUTTON_X)) hotkey('H');
    const int dk[4] = { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_UP };
    const WPARAM vk[4] = { VK_RIGHT, VK_LEFT, VK_DOWN, VK_UP };
    DWORD now = GetTickCount();
    for (int d = 0; d < 4; d++) {
        if (press(dk[d])) { hotkey(vk[d]); rep[d] = now + 400; }
        else if (down(dk[d]) && (LONG)(now - rep[d]) >= 0) { hotkey(vk[d]); rep[d] = now + 70; }
    }
    prev = cur;
}
static void padActions() {
    if (!gLoaded || gSlowMo || gPaused) { static DWORD t = 0; if (GetTickCount() - t > 30) { t = GetTickCount(); sampleInput(); } }   // sin juego, el mando se lee aquí
    LONG c = InterlockedExchange(&gPadCmd, 0);
    if (c & PC_CONT) continueLast();
    if (c & PC_SAVE) saveState();
    if (c & PC_LOAD) loadState();
    if (c & PC_SLOTUP) changeSlot(1);
    if (c & PC_SLOTDN) changeSlot(-1);
    if (c & PC_DISC) nextDisc();
    if (c & PC_SHOT) gShotReq = true;
    if (c & PC_FULL) toggleFull();
    if (c & PC_SMEXIT) { if (gSlowMo) toggleSlow(); }
    if (c & PC_SLOW) toggleSlow();
    if (c & PC_PAUSE) togglePause();
    if (c & PC_STEP) stepFrame();
    if (c & PC_REC) recToggle();
    if (c & PC_CABLE) cableNext();
    slowPad();
    if (gDiskClose && GetTickCount() >= gDiskClose && gLoaded && gDiskOk) {
        emuSync(); unsigned n = 0, idx = 0;
        emuCall([&] { gDisk.set_eject_state(false); n = gDisk.get_num_images(); idx = gDisk.get_image_index ? gDisk.get_image_index() : 0; });
        gDiskClose = 0;
        static std::wstring m; m = T(L"disco ") + std::to_wstring(idx + 1) + T(L" de ") + std::to_wstring(n) + T(L" puesto");
        gMsg = m; gMsgUntil = GetTickCount() + 2500; setTitle(m.c_str());
    }
    if (gAutoLoadPending && gLoaded && gFrameCount >= 3) {
        gAutoLoadPending = false; emuSync();
        std::vector<uint8_t> b; bool ok = false;
        if (readFile(autoStatePath(), b)) emuCall([&] { ok = core.unserialize(b.data(), b.size()); });
        setTitle(ok ? T(L"seguimos donde lo dejaste") : T(L"no se pudo cargar el guardado automático"));
    }
}
