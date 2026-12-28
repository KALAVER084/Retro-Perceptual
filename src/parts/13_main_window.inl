// Retro Perceptual: ventana principal y arranque.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ ventana principal
enum { M_OPEN = 1, M_RESET, M_SAVE, M_LOAD, M_EXIT, M_COMP, M_SVID, M_RGB, M_RAW, M_SET, M_FULL, M_HELP, M_STATS, M_PADS, M_BEAM,
       M_CONT, M_DISC, M_SHOT, M_SLOTUP, M_SLOTDN, M_SLOW, M_LANG_EN, M_LANG_ES, M_RF, M_RFQ0, M_RFQ1, M_RFQ2, M_RFQ3, M_FOLDERS, M_REC, M_SCR, M_EXPORT, M_EXPRES0, M_EXPRES1, M_EXPRES2, M_EXPRES3, M_CABLENEXT, M_CABLEPREV, M_CAPWIN, M_CAPPLAY, M_CAPCROP, M_RECENT0 = 1000 };
static WINDOWPLACEMENT gPrevPl{ sizeof(WINDOWPLACEMENT) };
// Pantalla completa: el puntero se ve al moverlo y se esconde tras 2 s quieto, solo sobre la ventana del juego
// (antes se ocultaba para todo el programa y no se podían usar los ajustes)
static DWORD gCurMove = 0; static POINT gCurPos{ -1, -1 };
static bool cursorHidden() { return gFull && !gMouseCap && GetTickCount() - gCurMove > 2000; }
static HMENU gMenu = nullptr;
// Elegir la ventana que pasa por la tele: un menú con las ventanas abiertas, donde esté el puntero
static void pickWindow() {
    std::vector<CapCand> v; EnumWindows(capEnum, (LPARAM)&v);
    if (v.empty()) { MessageBoxW(gWnd, T(L"No hay otras ventanas abiertas para pasar por la tele."), APPNAME, MB_ICONINFORMATION); return; }
    if (v.size() > 40) v.resize(40);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING | MF_GRAYED, 0, T(L"Elige la ventana (puede quedar tapada, no minimizada):"));
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    for (size_t i = 0; i < v.size(); i++) {
        std::wstring t = v[i].title; if (t.size() > 70) t = t.substr(0, 67) + L"…";
        for (size_t k = 0; (k = t.find(L'&', k)) != std::wstring::npos; k += 2) t.insert(k, 1, L'&');   // & se vería como atajo
        AppendMenuW(m, MF_STRING | (IsIconic(v[i].h) ? MF_GRAYED : 0), 100 + i, t.c_str());
    }
    POINT p; GetCursorPos(&p);
    int id = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN, p.x, p.y, 0, gWnd, nullptr);
    DestroyMenu(m);
    if (id >= 100 && id < 100 + (int)v.size()) startCapture(v[id - 100].h, v[id - 100].title);
}
// Compilación 167: jugar la ventana capturada. El teclado, el mando y el ratón van a la ventana que tiene el foco, y
// muchos juegos ignoran la entrada (o se pausan) cuando no lo tienen. Así que la tele se queda encima de todo
// (HWND_TOPMOST) sin poder tomar el foco (WS_EX_NOACTIVATE), y el foco vuelve al juego, que queda tapado debajo; la
// captura de ventanas de Windows sigue funcionando con la ventana tapada. Como la tele ya no recibe teclas, la salida
// es un atajo global (RegisterHotKey): Ctrl+Alt+F11. También se sale si la tele toma el foco (Alt+Tab, un clic en la
// barra de tareas), si la ventana capturada se cierra o al cargar otra cosa.
// Límites: el juego tiene que estar en ventana o en ventana sin bordes (la pantalla completa exclusiva no se puede
// capturar ni tapar), y el ratón llega a la ventana real del juego, que no coincide con la imagen de la tele.
static const int HK_PASS = 0x5250;
static bool gPassThru = false;
static void passThruOff(bool activate) {
    if (!gPassThru) return;
    gPassThru = false;
    UnregisterHotKey(gWnd, HK_PASS);
    SetWindowLongW(gWnd, GWL_EXSTYLE, GetWindowLongW(gWnd, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetWindowPos(gWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (activate) SetForegroundWindow(gWnd);
    logf("Jugar la ventana: terminado\n");
    static std::wstring msg; msg = T(L"Retro Perceptual tiene el control otra vez");
    gMsg = msg; gMsgUntil = GetTickCount() + 2500; setTitle(msg.c_str());
    if (gMenu) CheckMenuItem(gMenu, M_CAPPLAY, MF_UNCHECKED);
}
static void passThruOn() {
    if (gPassThru || gSys != SYS_VID || !gLoaded || !IsWindow(gCapHwnd)) return;
    if (!RegisterHotKey(gWnd, HK_PASS, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_F11)) {
        logf("Jugar la ventana: Ctrl+Alt+F11 ocupado (error %lu)\n", GetLastError());
        MessageBoxW(gWnd, T(L"No se pudo reservar Ctrl+Alt+F11 (otro programa lo usa), así que no se le dio el control a la ventana."), APPNAME, MB_ICONWARNING);
        return;
    }
    gPassThru = true;
    mouseCapture(false); releaseAllKeys();
    SetWindowLongW(gWnd, GWL_EXSTYLE, GetWindowLongW(gWnd, GWL_EXSTYLE) | WS_EX_NOACTIVATE);
    SetWindowPos(gWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (IsIconic(gCapHwnd)) ShowWindow(gCapHwnd, SW_RESTORE);
    SetForegroundWindow(gCapHwnd);
    logf("Jugar la ventana: \"%s\" tiene el foco, la tele queda encima\n", toUtf8(gCapTitle).c_str());
    static std::wstring msg; msg = T(L"El juego tiene el control y la tele queda encima. Ctrl+Alt+F11 se lo devuelve a Retro Perceptual.");
    gMsg = msg; gMsgUntil = GetTickCount() + 6000; setTitle(msg.c_str());
    if (gMenu) CheckMenuItem(gMenu, M_CAPPLAY, MF_CHECKED);
}
static void updateMenu() {
    {   int cur = cfg.rf ? M_RF : (cfg.cable <= 2 ? M_COMP + cfg.cable : -1);
        for (int i : { (int)M_COMP, (int)M_SVID, (int)M_RGB, (int)M_RF }) {
            CheckMenuItem(gMenu, i, i == cur ? MF_CHECKED : MF_UNCHECKED);
            EnableMenuItem(gMenu, i, (gSys == SYS_PC || isArcadeSys(gSys)) ? MF_GRAYED : MF_ENABLED); }
        for (int q = 0; q < 4; q++) {
            CheckMenuItem(gMenu, M_RFQ0 + q, cfg.rfq == q ? MF_CHECKED : MF_UNCHECKED);
            EnableMenuItem(gMenu, M_RFQ0 + q, (gSys != SYS_PC && !isArcadeSys(gSys) && cfg.rf) ? MF_ENABLED : MF_GRAYED); } }
    CheckMenuItem(gMenu, M_RAW, gRaw ? MF_CHECKED : MF_UNCHECKED);
    EnableMenuItem(gMenu, M_CAPPLAY, (gSys == SYS_VID && gLoaded) ? MF_ENABLED : MF_GRAYED);
    CheckMenuItem(gMenu, M_CAPPLAY, gPassThru ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(gMenu, M_CAPCROP, gCapCrop ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(gMenu, M_REC, gRecOn ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(gMenu, M_SCR, gScrOn ? MF_CHECKED : MF_UNCHECKED);
    for (int r = 0; r < 4; r++) CheckMenuItem(gMenu, M_EXPRES0 + r, gExpRes == r ? MF_CHECKED : MF_UNCHECKED);
}
// Pantalla completa: la ventana cubre el monitor justo. La prueba de la compilación 124 (una línea de más con F8, para
// que la compusiera el escritorio) se quitó en la 129: Windows seguía usando el plano superpuesto, y los refrescos
// perdidos con F8 venían de la frecuencia variable del monitor (G-SYNC), no de la pantalla completa.
static void fullPos(const MONITORINFO& mi, UINT fl) {
    int w = mi.rcMonitor.right - mi.rcMonitor.left, h = mi.rcMonitor.bottom - mi.rcMonitor.top;
    SetWindowPos(gWnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, w, h, fl);
    logf("Pantalla completa: %dx%d\n", w, h);
}
static void refitFull() {   // al prender o apagar F8 ya en pantalla completa
    if (!gFull) return;
    MONITORINFO mi{ sizeof(mi) };
    if (GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTOPRIMARY), &mi)) fullPos(mi, SWP_NOOWNERZORDER);
}
static void toggleFull() {
    DWORD st = GetWindowLongW(gWnd, GWL_STYLE);
    if (!gFull) {
        MONITORINFO mi{ sizeof(mi) };
        if (GetWindowPlacement(gWnd, &gPrevPl) && GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetMenu(gWnd, nullptr);
            SetWindowLongW(gWnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            fullPos(mi, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            gFull = true; gCurMove = 0;   // el puntero se oculta solo sobre la imagen y reaparece al mover el ratón
        }
    } else {
        SetWindowLongW(gWnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW);
        SetMenu(gWnd, gMenu);
        SetWindowPlacement(gWnd, &gPrevPl);
        SetWindowPos(gWnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        gFull = false;
    }
}
static void toggleSlow();
static void setLang(int l);
static void rebuildRecentMenu() {
    if (!gRecentMenu) return;
    while (GetMenuItemCount(gRecentMenu) > 0) DeleteMenu(gRecentMenu, 0, MF_BYPOSITION);
    if (gRecent.empty()) { AppendMenuW(gRecentMenu, MF_STRING | MF_GRAYED, 0, T(L"(todavía ninguno)")); return; }
    for (size_t i = 0; i < gRecent.size(); i++) {
        std::wstring n = gRecent[i].substr(gRecent[i].find_last_of(L"\\/") + 1);
        std::wstring t = (i < 9 ? L"&" + std::to_wstring(i + 1) + L"  " : L"10  ") + n;
        AppendMenuW(gRecentMenu, MF_STRING, M_RECENT0 + i, t.c_str());
    }
}
static void command(int id) {
    if (id >= M_RECENT0 && id < M_RECENT0 + 10) {
        size_t i = id - M_RECENT0;
        if (i < gRecent.size()) { std::wstring p = gRecent[i]; if (!loadGame(p) && GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) { gRecent.erase(gRecent.begin() + i); saveRecents(); rebuildRecentMenu(); } }
        return;
    }
    switch (id) {
    case M_CONT: continueLast(); break;
    case M_DISC: nextDisc(); break;
    case M_SHOT: gShotReq = true; break;
    case M_REC: recToggle(); updateMenu(); break;
    case M_SCR: scrToggle(); updateMenu(); break;
    case M_EXPORT: exportDialog(); break;
    case M_EXPRES0: case M_EXPRES1: case M_EXPRES2: case M_EXPRES3: gExpRes = id - M_EXPRES0; saveCfg(); updateMenu(); break;
    case M_SLOW: toggleSlow(); break;
    case M_LANG_EN: setLang(1); break;
    case M_LANG_ES: setLang(0); break;
    case M_SLOTUP: changeSlot(1); break;
    case M_SLOTDN: changeSlot(-1); break;
    case M_OPEN: openDialog(); break;
    case M_CAPWIN: pickWindow(); break;
    case M_CAPPLAY: if (gPassThru) passThruOff(true); else passThruOn(); break;
    case M_CAPCROP: gCapCrop = !gCapCrop; if (!gCapCrop) { gCropF[0] = gCropF[1] = 0; gCropF[2] = gCropF[3] = 1; } updateMenu(); break;
    case M_FOLDERS: showFolders(); break;
    case M_RESET: if (gLoaded) { emuSync(); emuCall([] { core.reset(); }); setTitle(L"reiniciado"); } break;
    case M_SAVE: saveState(); break;
    case M_LOAD: loadState(); break;
    case M_EXIT: PostMessageW(gWnd, WM_CLOSE, 0, 0); break;
    case M_COMP: case M_SVID: case M_RGB: if (isTV(gSys) && !isArcadeSys(gSys)) { cfg.cable = id - M_COMP; cfg.rf = 0; syncSettings(); setTitle(); updateMenu(); saveCfg(); infoFlash(); } break;
    case M_RF: if (isTV(gSys) && !isArcadeSys(gSys)) { cfg.cable = 0; cfg.rf = 1; syncSettings(); setTitle(); updateMenu(); saveCfg(); infoFlash(); } break;
    case M_RFQ0: case M_RFQ1: case M_RFQ2: case M_RFQ3: cfg.rfq = id - M_RFQ0; setTitle(); updateMenu(); saveCfg(); syncSettings(); infoFlash(); break;
    // Ctrl+K: todos los cables, del más limpio al más sucio (RGB, S-Video, compuesto, RF de 45 a 25 dB); Ctrl+Mayús+K al revés
    case M_CABLENEXT: case M_CABLEPREV:
        if (gLoaded && isTV(gSys) && !isArcadeSys(gSys) && gSys != SYS_PC) {
            int cur = cfg.rf ? 3 + std::clamp(cfg.rfq, 0, 3) : (cfg.cable == 2 ? 0 : cfg.cable == 1 ? 1 : 2);
            int nx = (cur + (id == M_CABLENEXT ? 1 : 6)) % 7;
            if (nx >= 3) { cfg.rf = 1; cfg.cable = 0; cfg.rfq = nx - 3; } else { cfg.rf = 0; cfg.cable = nx == 0 ? 2 : nx == 1 ? 1 : 0; }
            syncSettings(); setTitle(); updateMenu(); saveCfg(); infoFlash(); gDrawDirty = true;
        }
        break;
    case M_RAW: gRaw = !gRaw; setTitle(); infoFlash(); break;
    case M_SET: showSettings(); break;
    case M_PADS: showPads(); break;
    case M_BEAM: toggleBeam(); break;
    case M_FULL: toggleFull(); break;
    case M_STATS: gStats = !gStats; if (!gStats) { setTitle(); gStatsOv.clear(); gDrawDirty = true; } break;
    case M_HELP:
        mouseCapture(false);
        MessageBoxW(gWnd,
            T(L"SUPER NINTENDO\n"
            L"Teclado: flechas · Z = B · X = A · A = Y · S = X · Q = L · W = R · Enter = Start · Mayús derecha o Retroceso = Select\n"
            L"Atajos: Ctrl+O abrir · F1 reiniciar · F2 píxeles crudos · F3 ajustes · F4 velocidad y sonido · F6 mandos · F8 barrido del haz (experimental)\n"
            L"F5 guardar estado · F7 cargar estado · F9 / Mayús+F9 espacio de guardado (0 a 9) · F12 captura\nCtrl+P o Pausa: pausa · Ctrl+punto: un cuadro · Ctrl+L: lupa (la rueda cambia el aumento) · Ctrl+F12: grabar el juego · Ctrl+Mayús+F12: grabar lo que ves\nCtrl+↑↓ brillo y Ctrl+←→ contraste de la tele (de este juego) · Ctrl+K / Ctrl+Mayús+K: siguiente / anterior cable\n"
            L"Ctrl+R seguir donde lo dejé · Ctrl+D cambiar de disco · F11 o Alt+Enter pantalla completa · Esc salir de ella\n"
            L"Ctrl+M (Ctrl+Alt+M en DOS) cámara lenta del haz: + y - velocidad, espacio pausa, flechas izquierda/derecha un octavo de línea,\n"
            L"arriba/abajo una línea, G muestra u oculta lo ya dibujado, Esc salir\n\n"
            L"ATAJOS DESDE EL MANDO (con el botón central apretado: PS, Xbox o Home)\n"
            L"R1 guardar · L1 cargar · cruceta derecha / izquierda espacio de guardado · triángulo (Y en Xbox) cambiar de disco\n"
            L"cuadrado (X en Xbox) captura · círculo (B en Xbox) cámara lenta del haz · cruz (A en Xbox) pausa · cruceta abajo un cuadro · cruceta arriba grabar · gatillo izquierdo (L2) siguiente cable · Options (Start) seguir donde lo dejé · Share (Back) pantalla completa\n\n"
            L"DOS (Doom, Duke Nukem 3D...)\n"
            L"El teclado y el ratón son del juego. Haz clic en la imagen para capturar el ratón; Ctrl+F10 lo suelta.\n"
            L"Los atajos llevan Ctrl+Alt delante: Ctrl+Alt+F2, Ctrl+Alt+F3, Ctrl+Alt+F11... (Alt+Enter también sirve).\n\n"
            L"MANDOS (Xbox, PlayStation, Switch Pro y compatibles, hasta dos)\n"
            L"Se usan por posición: el botón de abajo (A en Xbox, cruz en PlayStation) es el B del Super Nintendo,\n"
            L"el de la derecha es A, el de la izquierda es Y y el de arriba es X. Gatillos = L y R.\n"
            L"En DOS, DOSBox Pure asigna el mando a las teclas de cada juego conocido.\n\n"
            L"Partidas y ajustes: %APPDATA%\\RetroPerceptual"),
            (std::wstring(T(L"Controles")) + L" — Retro Perceptual " + RP_VERSION_W + L" (" + T(L"compilación") + L" " + std::to_wstring(RP_BUILD) + L")").c_str(), MB_OK);
        break;
    }
    updateMenu();
}
// Atajos. En DOS solo con Ctrl+Alt, para no robarle teclas al juego.
// Frecuencia real del monitor según el compositor de Windows (estable; la medida propia varía si se pierde un refresco)
static double dwmHz() {
    DWM_TIMING_INFO ti{}; ti.cbSize = sizeof(ti);
    if (FAILED(DwmGetCompositionTimingInfo(nullptr, &ti)) || !ti.rateRefresh.uiDenominator) return 0;
    return (double)ti.rateRefresh.uiNumerator / ti.rateRefresh.uiDenominator;
}
// Diagnóstico de rendimiento (desde la versión 72, por el cuelgue al salir de la cámara lenta): memoria privada del
// programa, memoria de video en uso y disponible, identificadores y objetos GDI. Se anota cada segundo durante
// un minuto al salir de la cámara lenta, y siempre que se pierda más del 10 % de los refrescos.
static DWORD gDiagUntil = 0; static int gDiagLines = 0;
static double gTWait = 0, gTProc = 0, gTDraw = 0, gTPres = 0; static int gNProc = 0;
static int gMissN = 0; static long gVrrEv = 0;   // refrescos alargados en una fracción (señal de frecuencia variable)   // refrescos perdidos desde que arrancó el programa
// Menús y ventanas propias (F3, mandos, abrir juego, la barra de menús) frenan el bucle o hacen que Windows deje de
// presentar directo unos instantes: eso no es un refresco perdido del monitor. Hasta este momento no se cuentan
// (compilación 131: antes soltaban F8 como si fuera G-SYNC y no volvía a engancharse).
static DWORD gUiQuietUntil = 0;
static DWORD gLockT = 0;  // cuándo se enganchó F8 (los refrescos perdidos del cambio no cuentan)
static int gDeferRuns = 0;   // F8 enganchado: cuadros a emular después de presentar (ver el bucle principal)
static int gDeferStart = 0; static bool gDeferProc = false; static bool gProcLate = false; static volatile bool gDeferJob = false;   // ídem con el hilo aparte
// Traza de las últimas vueltas del bucle (versión 76): al perder un refresco con F8 enganchado se anotan las 12
// anteriores, para ver qué pasaba justo antes (espera, cuadro nuevo, emulación lanzada, refresco del ciclo de 4)
struct LoopTr { double t, wait, gap; int sub; bool emu, proc, busy; unsigned pid; };
static LoopTr gTr[16]; static int gTrI = 0, gTrDumps = 0; static LoopTr gTrCur{};   // ms en el último segundo
static void diagMem(char* out, size_t n) {
    PROCESS_MEMORY_COUNTERS_EX pm{}; pm.cb = sizeof(pm);
    double priv = K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pm, sizeof(pm)) ? pm.PrivateUsage / 1048576.0 : -1;
    DWORD hc = 0; GetProcessHandleCount(GetCurrentProcess(), &hc);
    DWORD gdi = GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS), usr = GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
    double vUse = -1, vBud = -1;
    if (dev) {
        IDXGIDevice* dd = nullptr; IDXGIAdapter* ad = nullptr; IDXGIAdapter3* a3 = nullptr;
        if (SUCCEEDED(dev->QueryInterface(__uuidof(IDXGIDevice), (void**)&dd)) && dd && SUCCEEDED(dd->GetAdapter(&ad)) && ad &&
            SUCCEEDED(ad->QueryInterface(__uuidof(IDXGIAdapter3), (void**)&a3)) && a3) {
            DXGI_QUERY_VIDEO_MEMORY_INFO vi{};
            if (SUCCEEDED(a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &vi))) { vUse = vi.CurrentUsage / 1048576.0; vBud = vi.Budget / 1048576.0; }
        }
        if (a3) a3->Release(); if (ad) ad->Release(); if (dd) dd->Release();
    }
    snprintf(out, n, "memoria %.0f MB · video %.0f de %.0f MB · identificadores %lu · GDI %lu · USER %lu", priv, vUse, vBud, (unsigned long)hc, (unsigned long)gdi, (unsigned long)usr);
}
static void toggleBeam() {
    cfg.beam = !cfg.beam; saveCfg(); syncSettings();
    refitFull();
    gMsg = cfg.beam ? T(L"Barrido del haz (experimental): activado; mejor en pantalla completa, 120 Hz o más") : T(L"Barrido del haz: desactivado"); gMsgUntil = GetTickCount() + 2500; setTitle(gMsg.c_str());
}
static double smPeriod() {   // un campo (o dos si la imagen es entrelazada), en µs de la tele
    double field = 1e6 / (gAv.timing.fps > 0 ? gAv.timing.fps : 60.0);
    return (gDH > 300 && gSys != SYS_PC) ? 2 * field : field;
}
// Último paso de velocidad: la exposición dura un período entero (un campo, o dos si es entrelazado). La cámara junta
// toda la luz de un barrido, que es exactamente el cuadro normal: lo que suma el ojo, sin parpadeo.
static double smEyeSpeed() { double hz = gDispHz; if (hz < 30) hz = 60; return smPeriod() * hz; }
static bool smEye() { return gSmSpeed >= smEyeSpeed() * 0.999; }
// Exposición automática (versión 95). Con la cámara muy lenta cada refresco junta muy poco tiempo de tele y casi toda la
// luz del fósforo queda fuera (el verde decae en 35 µs, el rojo en 850): la imagen sale casi negra, como en una cámara
// de alta velocidad. La automática sube la ganancia hasta que la ventana valga como 35 µs (el decaimiento del verde):
// el punto y la estela se ven. Es una ayuda visual, como G; A la apaga y queda la luz real.
static double smAutoGain() {
    if (!gSmAuto || smEye()) return 1.0;
    double hz = gDispHz; if (hz < 30) hz = 60;
    return std::max(1.0, 35.0 / std::max(1e-3, gSmSpeed / hz));
}
static int gSmRuns = 0;   // cuadros de la consola que tocan: uno por cada campo que el barrido termina
static void smAdvance(double us) {
    double P = smPeriod(), field = 1e6 / (gAv.timing.fps > 0 ? gAv.timing.fps : 60.0);
    if (us > 0) gSmRuns += (int)(floor((gSmT + us) / field) - floor(gSmT / field));
    gSmT = fmod(gSmT + us, P); if (gSmT < 0) gSmT += P; gDrawDirty = true;
}
static void smStatus() {
    static std::wstring m; wchar_t b[200];
    double field = 1e6 / (gAv.timing.fps > 0 ? gAv.timing.fps : 60.0);
    int fieldNo = (int)(gSmT / field), line = (int)(fmod(gSmT, field) / gLineUs) + 1, lines = (int)lround(field / gLineUs);
    double lps = gSmSpeed / gLineUs;
    std::wstring sp = smEye() ? std::wstring(T(L"un campo por refresco")) : lps >= 1 ? std::to_wstring((int)lround(lps)) + T(L" líneas/s") : T(L"1 línea cada ") + std::to_wstring((int)lround(1 / lps)) + L" s";
    double hz = gDispHz; if (hz < 30) hz = 60;
    wchar_t ex[120]; double expUs = gSmSpeed / hz;
    if (smEye()) swprintf(ex, 120, T(L"exposición de un campo completo: lo que ve el ojo%s"), gSmExp ? T(L" · AMPLIFICADA") : L"");
    else if (smAutoGain() > 1.0001) swprintf(ex, 120, T(L"exposición %.3g µs · AUTOMÁTICA ×%.0f"), expUs, smAutoGain() * (1 << gSmExp));
    else if (gSmExp == 0) swprintf(ex, 120, T(L"exposición %.3g µs · luz real"), expUs);
    else swprintf(ex, 120, T(L"exposición %.3g µs · AMPLIFICADA ×%d"), expUs, 1 << gSmExp);
    const wchar_t* fl = smPeriod() > field * 1.5 ? (fieldNo ? T(L" (campo impar)") : T(L" (campo par)")) : L"";
    swprintf(b, 200, T(L"cámara lenta: %s · línea %d de %d%s%s · %s"), sp.c_str(),
             line, lines, fl, gSmPause ? T(L" · PAUSA") : L"",
             T(L"+/- velocidad, espacio pausa, flechas línea a línea, E/D exposición, G ayuda, Esc salir"));
    m = b; setTitle(m.c_str());
    // recuadro en la esquina: estado y teclas
    wchar_t st[200]; swprintf(st, 200, T(L"línea %d de %d%s"), line, lines, fl);
    std::wstring ov = std::wstring(T(L"CÁMARA LENTA DEL HAZ")) + (gSmPause ? T(L"  ·  PAUSA") : L"") + L"\n" + sp + L"  ·  " + st + L"\n" + ex + L"\n\n" +
        T(L"La consola avanza un cuadro en cada barrido, sin mandos; hay sonido solo a velocidad real.") + L"\n\n" +
        T(L"+ / -    velocidad (×2 o ÷2)") + L"\n" + T(L"Espacio  pausa / seguir") + L"\n" + T(L"← →      un octavo de línea") + L"\n" +
        T(L"↑ ↓      una línea entera") + L"\n" + T(L"E / D    exposición (×2 o ÷2)") + L"\n" + T(L"A        exposición automática (sí / no)") + L"\n" + (gSmGhost ? T(L"G        ocultar lo ya dibujado") : T(L"G        mostrar lo ya dibujado")) + L"\n" +
        T(L"H        ocultar esta ayuda") + L"\n" + T(L"Esc o Start del mando: salir") + L"\n\n" +
        T(L"Mando: cruceta línea a línea · cruz/A pausa") + L"\n" + T(L"R1/L1 velocidad · triángulo/Y lo dibujado") + L"\n" +
        T(L"cuadrado/X ayuda · Start o central+círculo/B salir");
    if (ov != gOvText) { gOvText = ov; gOvDirty = true; gDrawDirty = true; }
}
static void toggleSlow() {
    if (!gSlowMo && (!gLoaded || (gSys == SYS_PC && !pcRgbMon(gPcMon)))) {
        static std::wstring m; m = !gLoaded ? T(L"la cámara lenta necesita un juego abierto") : T(L"la cámara lenta no está hecha para la tele por compuesto de la CGA");
        gMsg = m; gMsgUntil = GetTickCount() + 3000; setTitle(m.c_str()); gDrawDirty = true; return; }
    gSlowMo = !gSlowMo; gSmPause = false; gPaused = false; gSmLastQ = 0; gSmRuns = 0; gDrawDirty = true;
    char dm[200]; diagMem(dm, sizeof(dm));
    if (gSlowMo) { gSmT = 0; logf("Cámara lenta del haz: activada (%s)\n", dm); smStatus(); }
    else { logf("Cámara lenta del haz: desactivada (%s)\n", dm); gDiagUntil = GetTickCount() + 60000; setTitle(T(L"cámara lenta: desactivada")); }
}
// Pausa (versión 103): el juego se detiene y la imagen queda en pantalla con toda la simulación de la tele (sin el
// barrido de F8, que con la imagen quieta solo parpadearía). Ctrl+punto avanza un cuadro: para buscar el instante
// exacto de una captura. Mientras dura, el título lo dice; en pantalla completa, el aviso dura unos segundos y se va
// para no tapar la imagen.
static void pauseMsg() {
    static std::wstring m;
    bool dos = gSys == SYS_PC;
    m = gPaused ? std::wstring(T(L"PAUSA")) + L" · " + (dos ? T(L"Ctrl+Alt+P seguir · Ctrl+Alt+punto un cuadro") : T(L"Ctrl+P seguir · Ctrl+punto un cuadro"))
                : std::wstring(T(L"sigue el juego"));
    gMsg = m; gMsgUntil = GetTickCount() + (gPaused ? 3000 : 1200); setTitle(m.c_str()); gDrawDirty = true;
}
static void togglePause() {
    if (!gLoaded || gSlowMo) return;
    gPaused = !gPaused; gStepReq = 0;
    logf("%s\n", gPaused ? "Pausa" : "Fin de la pausa");
    pauseMsg();
}
static void stepFrame() {
    if (!gLoaded || gSlowMo) return;
    if (!gPaused) { gPaused = true; logf("Pausa\n"); }
    InterlockedIncrement(&gStepReq); pauseMsg();
}
static void cableNext() { command(M_CABLENEXT); }
static bool hotkey(WPARAM vk) {
    bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0, alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
    bool dosKeys = gSys == SYS_PC && gLoaded;   // en DOS los atajos llevan Ctrl+Alt: Ctrl+M queda para el juego
    if (vk == 'M' && ctrl && (dosKeys ? alt : !alt)) { toggleSlow(); return true; }
    if (vk == 'P' && ctrl && (dosKeys ? alt : !alt)) { togglePause(); return true; }
    if (vk == 'K' && ctrl && !alt && !dosKeys) { command((GetKeyState(VK_SHIFT) & 0x8000) ? M_CABLEPREV : M_CABLENEXT); return true; }
    // grabar: Ctrl+F12 (en DOS Ctrl+Alt+Mayús+F12: Ctrl+Alt+F12 es la captura)
    if (vk == VK_F12 && ctrl && !alt && !dosKeys && (GetKeyState(VK_SHIFT) & 0x8000)) { command(M_SCR); return true; }   // grabar lo que ves
    if (vk == VK_F12 && ctrl && (dosKeys ? (alt && (GetKeyState(VK_SHIFT) & 0x8000)) : !alt)) { command(M_REC); return true; }
    if (vk == VK_PAUSE && !dosKeys && !ctrl && !alt) { togglePause(); return true; }   // en DOS la tecla Pausa es del juego
    if ((vk == VK_OEM_PERIOD || vk == VK_DECIMAL) && ctrl && (dosKeys ? alt : !alt)) { stepFrame(); return true; }
    if (vk == 'L' && ctrl && (dosKeys ? alt : !alt)) {
        gLupa = !gLupa; gDrawDirty = true;
        // compilación 147: en DOS el ratón capturado por el juego no deja mover la lupa ni cambiar el aumento con la rueda;
        // al encender la lupa se suelta (un clic lo vuelve a capturar cuando la lupa se apaga)
        if (gLupa && gMouseCap) { mouseCapture(false); setTitle(); }
        static std::wstring m; m = gLupa ? T(L"lupa: mueve el ratón sobre la imagen; la rueda cambia el aumento (Ctrl+L la quita)") : T(L"lupa: apagada");
        gMsg = m; gMsgUntil = GetTickCount() + 3000; setTitle(m.c_str()); return true;
    }
    // perillas de brillo y contraste jugando (versión 96): Ctrl+flechas (Ctrl+Alt+flechas en DOS); quedan para el juego
    if (ctrl && (dosKeys ? alt : !alt) && gLoaded && (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT)) {
        if (!gGameKnobs) { gBri = cfg.bri; gCon = cfg.con; }
        if (vk == VK_UP) gBri = std::min(20.0f, gBri + 1); if (vk == VK_DOWN) gBri = std::max(-20.0f, gBri - 1);
        if (vk == VK_RIGHT) gCon = std::min(150.0f, gCon + 5); if (vk == VK_LEFT) gCon = std::max(50.0f, gCon - 5);
        gGameKnobs = true; saveKnobs(); if (gSet) syncSettings(); gDrawDirty = true;
        static std::wstring m; wchar_t b[200]; swprintf(b, 200, T(L"brillo %+.0f IRE · contraste %.0f %% (%s) · Ctrl+↑↓ brillo, Ctrl+←→ contraste"), gBri, gCon, T(L"de este juego"));
        m = b; gMsg = m; gMsgUntil = GetTickCount() + 2500; setTitle(m.c_str()); return true;
    }
    if (gSlowMo) {
        switch (vk) {
        case VK_ADD: case VK_OEM_PLUS: gSmSpeed = gSmSpeed >= 1e6 ? smEyeSpeed() : std::min(1e6, gSmSpeed * 2); gDrawDirty = true; smStatus(); return true;
        case VK_SUBTRACT: case VK_OEM_MINUS: gSmSpeed = smEye() ? 1e6 : std::max(gLineUs / 8, gSmSpeed / 2); gDrawDirty = true; smStatus(); return true;
        case VK_SPACE: gSmPause = !gSmPause; smStatus(); return true;
        case VK_RIGHT: gSmPause = true; smAdvance(gLineUs / 8); smStatus(); return true;     // un octavo de línea
        case VK_LEFT: gSmPause = true; smAdvance(-gLineUs / 8); smStatus(); return true;
        case VK_DOWN: gSmPause = true; smAdvance(gLineUs); smStatus(); return true;          // una línea entera
        case VK_UP: gSmPause = true; smAdvance(-gLineUs); smStatus(); return true;
        case 'G': gSmGhost = !gSmGhost; gDrawDirty = true; smStatus(); return true;
        case 'A': if (ctrl || alt) break; gSmAuto = !gSmAuto; gDrawDirty = true; smStatus(); return true;
        case 'E': if (ctrl || alt) break; gSmExp = std::min(10, gSmExp + 1); gDrawDirty = true; smStatus(); return true;
        case 'D': if (ctrl || alt) break; gSmExp = std::max(0, gSmExp - 1); gDrawDirty = true; smStatus(); return true;
        case 'H': gOvShow = !gOvShow; gDrawDirty = true; return true;
        case VK_ESCAPE: toggleSlow(); return true;
        }
    }
    if (vk == VK_F10 && ctrl && !alt) { mouseCapture(false); setTitle(); return true; }
    if (vk == VK_RETURN && alt && !ctrl) { toggleFull(); return true; }
    bool dos = gSys == SYS_PC && gLoaded;
    if (dos && !(ctrl && alt)) return false;
    switch (vk) {
    case VK_F1: command(M_RESET); return true;
    case VK_F2: command(M_RAW); return true;
    case VK_F3: command(M_SET); return true;
    case VK_F4: command(M_STATS); return true;
    case VK_F6: command(M_PADS); return true;
    case VK_F8: toggleBeam(); return true;
    case VK_F5: command(M_SAVE); return true;
    case VK_F7: command(M_LOAD); return true;
    case VK_F9: command((GetKeyState(VK_SHIFT) & 0x8000) ? M_SLOTDN : M_SLOTUP); return true;
    case VK_F12: command(M_SHOT); return true;   // Ctrl+F12 (grabar) se atiende arriba
    case 'R': if (ctrl) { command(M_CONT); return true; } return false;
    case 'D': if (ctrl) { command(M_DISC); return true; } return false;
    case VK_F11: if (ctrl && alt && gSys == SYS_VID) { passThruOn(); return true; } toggleFull(); return true;
    case VK_ESCAPE: if (gFull) { toggleFull(); return true; } return dos ? true : false;
    case 'O': if (ctrl) { command(M_OPEN); return true; } return false;
    case 'M': if (dos) { mouseCapture(false); setTitle(); return true; } return false;
    }
    return false;
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_COMMAND || m == WM_KEYDOWN || m == WM_SYSKEYDOWN || m == WM_SIZE) gDrawDirty = true;
    switch (m) {
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT && gLupa && gLoaded && !gMouseCap) { SetCursor(nullptr); return TRUE; }   // la lupa ocupa el lugar del puntero
        if (LOWORD(l) == HTCLIENT && gFull && !gMouseCap) { SetCursor(cursorHidden() ? nullptr : LoadCursor(nullptr, IDC_ARROW)); return TRUE; }
        break;
    case WM_SIZE: if (swap && w != SIZE_MINIMIZED) resizeSwap(); return 0;
    case WM_COMMAND: command(LOWORD(w)); return 0;
    case WM_HOTKEY: if ((int)w == HK_PASS) { passThruOff(true); return 0; } break;
    case WM_APP + 21: passThruOff(false); return 0;   // la ventana capturada se cerró
    case WM_ACTIVATE: if (gPassThru && LOWORD(w) != WA_INACTIVE) passThruOff(false); break;   // Alt+Tab o un clic en la barra: vuelve el control
    case WM_DROPFILES: {
        wchar_t f[MAX_PATH]; if (DragQueryFileW((HDROP)w, 0, f, MAX_PATH)) loadGame(f);
        DragFinish((HDROP)w); return 0;
    }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        bool repeat = (l & (1 << 30)) != 0;
        if (!repeat && hotkey(w)) return 0;
        if (gSlowMo) return 0;   // en la cámara lenta las teclas no van al juego (tampoco las repetidas)
        if (gPaused && !(gSys == SYS_PC && gLoaded)) return 0;   // en pausa tampoco (en DOS las teclas sueltas siguen al núcleo al reanudar)
        if (gSys == SYS_PC && gLoaded) {
            unsigned k = scToRetro((l >> 16) & 0xFF, (l & (1 << 24)) != 0, w);
            sendKey(k, true);
            return 0; // también evita que Alt o F10 abran el menú
        }
        if (m == WM_SYSKEYDOWN) break; // Alt+F4 y demás, normales
        return 0;
    }
    case WM_KEYUP: case WM_SYSKEYUP:
        if (gSys == SYS_PC && gLoaded) { sendKey(scToRetro((l >> 16) & 0xFF, (l & (1 << 24)) != 0, w), false); return 0; }
        if (m == WM_SYSKEYUP) break;
        return 0;
    case WM_SYSCHAR: if (gSys == SYS_PC && gLoaded) return 0; break;
    case WM_SYSCOMMAND: if ((w & 0xFFF0) == SC_KEYMENU && gSys == SYS_PC && gLoaded) return 0; break;
    case WM_LBUTTONDOWN: if (gSys == SYS_PC && gLoaded && !gMouseCap && !gLupa) { mouseCapture(true); setTitle(); return 0; } break;
    case WM_MOUSEWHEEL:
        if (gLupa) {
            if (gMouseCap) { mouseCapture(false); setTitle(); }
            static const int zs[] = { 2, 3, 4, 6, 8, 12, 16 }; int i = 0; while (i < 6 && zs[i] < gLupaZ) i++;
            i = std::clamp(i + ((SHORT)HIWORD(w) > 0 ? 1 : -1), 0, 6); gLupaZ = zs[i];
            static std::wstring m; m = std::wstring(T(L"lupa: aumento ")) + std::to_wstring(gLupaZ) + L"×";
            gMsg = m; gMsgUntil = GetTickCount() + 1500; setTitle(m.c_str()); gDrawDirty = true; return 0;
        }
        break;
    case WM_INPUT: {
        if (!gMouseCap) break;
        RAWINPUT ri; UINT sz = sizeof(ri);
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) {
            const RAWMOUSE& rm = ri.data.mouse;
            if (!(rm.usFlags & MOUSE_MOVE_ABSOLUTE)) { gMAccX += rm.lLastX; gMAccY += rm.lLastY; }
            USHORT f = rm.usButtonFlags;
            if (f & RI_MOUSE_LEFT_BUTTON_DOWN) gMBtn[0] = true; if (f & RI_MOUSE_LEFT_BUTTON_UP) gMBtn[0] = false;
            if (f & RI_MOUSE_RIGHT_BUTTON_DOWN) gMBtn[1] = true; if (f & RI_MOUSE_RIGHT_BUTTON_UP) gMBtn[1] = false;
            if (f & RI_MOUSE_MIDDLE_BUTTON_DOWN) gMBtn[2] = true; if (f & RI_MOUSE_MIDDLE_BUTTON_UP) gMBtn[2] = false;
            if (f & RI_MOUSE_WHEEL) gMWheelAcc += (SHORT)rm.usButtonData > 0 ? 1 : -1;
        }
        break;
    }
    case WM_KILLFOCUS: releaseAllKeys(); mouseCapture(false); if (gLoaded) setTitle(); break;
    case WM_ENTERMENULOOP: mouseCapture(false); break;
    case WM_CLOSE: unloadGame(); saveCfg(); DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// Si el programa (o un núcleo) se cae, deja anotado dónde: código, dirección, módulo y desplazamiento, y un
// volcado pequeño (fallo.dmp) en la carpeta de datos. Así un cierre inesperado se puede investigar.
// Además, las excepciones graves de cualquier hilo se anotan en cuanto ocurren (las 5 primeras), aunque un
// núcleo las maneje por su cuenta o el proceso termine sin pasar por el filtro de abajo
static LONG WINAPI vectoredLog(EXCEPTION_POINTERS* ep) {
    DWORD c = ep->ExceptionRecord->ExceptionCode;
    if (c != EXCEPTION_ACCESS_VIOLATION && c != EXCEPTION_STACK_OVERFLOW && c != EXCEPTION_ILLEGAL_INSTRUCTION && c != 0xC0000409 /* fin forzado */ && c != EXCEPTION_INT_DIVIDE_BY_ZERO)
        return EXCEPTION_CONTINUE_SEARCH;
    static volatile LONG n = 0; if (InterlockedIncrement(&n) > 5) return EXCEPTION_CONTINUE_SEARCH;
    void* addr = ep->ExceptionRecord->ExceptionAddress; HMODULE mod = nullptr; wchar_t mn[MAX_PATH] = L"?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &mod) && mod) GetModuleFileNameW(mod, mn, MAX_PATH);
    const wchar_t* base = wcsrchr(mn, L'\\'); base = base ? base + 1 : mn;
    logf("Excepción 0x%08lx en %p (%s + 0x%llx), hilo %lu (puede que el núcleo la maneje)\n", (unsigned long)c, addr, toUtf8(base).c_str(),
         (unsigned long long)((uintptr_t)addr - (uintptr_t)mod), GetCurrentThreadId());
    return EXCEPTION_CONTINUE_SEARCH;
}
static LONG WINAPI crashFilter(EXCEPTION_POINTERS* ep) {
    static volatile LONG once = 0; if (InterlockedExchange(&once, 1)) return EXCEPTION_CONTINUE_SEARCH;
    void* addr = ep->ExceptionRecord->ExceptionAddress; HMODULE mod = nullptr; wchar_t mn[MAX_PATH] = L"?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)addr, &mod) && mod)
        GetModuleFileNameW(mod, mn, MAX_PATH);
    const wchar_t* base = wcsrchr(mn, L'\\'); base = base ? base + 1 : mn;
    logf("FALLO: código 0x%08lx en %p (%s + 0x%llx), hilo %lu\n", (unsigned long)ep->ExceptionRecord->ExceptionCode, addr,
         toUtf8(base).c_str(), (unsigned long long)((uintptr_t)addr - (uintptr_t)mod), GetCurrentThreadId());
    if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && ep->ExceptionRecord->NumberParameters >= 2)
        logf("       %s en la dirección %p\n", ep->ExceptionRecord->ExceptionInformation[0] ? "escritura" : "lectura", (void*)ep->ExceptionRecord->ExceptionInformation[1]);
    typedef BOOL (WINAPI* PDump)(HANDLE, DWORD, HANDLE, int, void*, void*, void*);
    struct MDEI { DWORD tid; EXCEPTION_POINTERS* ep; BOOL client; } mi{ GetCurrentThreadId(), ep, FALSE };
    if (HMODULE dh = LoadLibraryW(L"dbghelp.dll")) if (auto dump = (PDump)GetProcAddress(dh, "MiniDumpWriteDump")) {
        HANDLE f = CreateFileW((gDataDir + L"\\fallo.dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) { dump(GetCurrentProcess(), GetCurrentProcessId(), f, 0 /* MiniDumpNormal */, &mi, nullptr, nullptr); CloseHandle(f); logf("       volcado: fallo.dmp\n"); }
    }
    if (gLog) fflush(gLog);
    return EXCEPTION_CONTINUE_SEARCH;
}
// Salidas que no pasan por el filtro de excepciones: una excepción de C++ sin atrapar (std::terminate), abort()
// y la salida normal del proceso. Cada una deja su línea en el registro.
static void onTerminate() {
    const char* what = "desconocida";
    try { if (auto e = std::current_exception()) std::rethrow_exception(e); }
    catch (const std::exception& x) { what = x.what(); } catch (...) {}
    logf("FALLO: excepción de C++ sin atrapar (%s), hilo %lu\n", what, GetCurrentThreadId());
    if (gLog) fflush(gLog);
    std::abort();
}
static void onAbort(int) { logf("FALLO: abort(), hilo %lu\n", GetCurrentThreadId()); if (gLog) fflush(gLog); }
static void onExit() { logf("Salida del proceso\n"); }
// Menú principal (se vuelve a armar al cambiar de idioma)
static void buildMenu() {
    gMenu = CreateMenu();
    HMENU mf = CreatePopupMenu(), mc = CreatePopupMenu(), mi = CreatePopupMenu(), mh = CreatePopupMenu();
    AppendMenuW(mf, MF_STRING, M_OPEN, T(L"Abrir juego…\tCtrl+O"));
    AppendMenuW(mf, MF_STRING, M_CAPWIN, T(L"Pasar una ventana por la tele…"));
    AppendMenuW(mf, MF_STRING, M_CAPPLAY, T(L"Dejarle el control a la ventana (para jugar)\tCtrl+Alt+F11"));
    AppendMenuW(mf, MF_STRING, M_CAPCROP, T(L"Recortar los bordes negros de la ventana"));
    AppendMenuW(mf, MF_STRING, M_FOLDERS, T(L"Carpetas de juegos y BIOS…"));
    gRecentMenu = CreatePopupMenu(); if (gRecent.empty()) loadRecents(); rebuildRecentMenu();
    AppendMenuW(mf, MF_POPUP, (UINT_PTR)gRecentMenu, T(L"Juegos recientes"));
    AppendMenuW(mf, MF_STRING, M_CONT, T(L"Seguir donde lo dejé (último juego)\tCtrl+R"));
    AppendMenuW(mf, MF_STRING, M_DISC, T(L"Cambiar de disco\tCtrl+D"));
    AppendMenuW(mf, MF_STRING, M_RESET, T(L"Reiniciar\tF1"));
    AppendMenuW(mf, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(mf, MF_STRING, M_SAVE, T(L"Guardar estado\tF5"));
    AppendMenuW(mf, MF_STRING, M_LOAD, T(L"Cargar estado\tF7"));
    AppendMenuW(mf, MF_STRING, M_SLOTUP, T(L"Siguiente espacio de guardado\tF9"));
    AppendMenuW(mf, MF_STRING, M_SLOTDN, T(L"Espacio de guardado anterior\tMayús+F9"));
    AppendMenuW(mf, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(mf, MF_STRING, M_EXIT, T(L"Salir"));
    AppendMenuW(mc, MF_STRING, M_COMP, T(L"Compuesto"));
    AppendMenuW(mc, MF_STRING, M_SVID, L"S-Video");
    AppendMenuW(mc, MF_STRING, M_RGB, L"RGB");
    AppendMenuW(mc, MF_STRING, M_RF, T(L"RF (antena / coaxial)"));
    AppendMenuW(mc, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(mc, MF_STRING, M_RFQ0, T(L"Señal RF de 45 dB: consola por coaxial"));
    AppendMenuW(mc, MF_STRING, M_RFQ1, T(L"Señal RF de 35 dB"));
    AppendMenuW(mc, MF_STRING, M_RFQ2, T(L"Señal RF de 29 dB"));
    AppendMenuW(mc, MF_STRING, M_RFQ3, T(L"Señal RF de 25 dB: canal lejano"));
    AppendMenuW(mi, MF_STRING, M_RAW, T(L"Comparar con píxeles crudos\tF2"));
    AppendMenuW(mi, MF_STRING, M_SET, T(L"Ajustes…\tF3"));
    AppendMenuW(mi, MF_STRING, M_STATS, T(L"Mostrar velocidad y sonido\tF4"));
    AppendMenuW(mi, MF_STRING, M_PADS, T(L"Mandos…\tF6"));
    AppendMenuW(mi, MF_STRING, M_BEAM, T(L"Barrido del haz, experimental (emisión de cada punto en el tiempo)\tF8"));
    AppendMenuW(mi, MF_STRING, M_FULL, T(L"Pantalla completa\tF11"));
    AppendMenuW(mi, MF_STRING, M_SHOT, T(L"Guardar captura (en Imágenes)\tF12"));
    AppendMenuW(mi, MF_STRING, M_REC, T(L"Grabar video (en Videos)\tCtrl+F12"));
    AppendMenuW(mi, MF_STRING, M_SCR, T(L"Grabar lo que ves (pantalla, con cámara lenta y lupa)\tCtrl+Mayús+F12"));
    AppendMenuW(mi, MF_STRING, M_EXPORT, T(L"Exportar grabación…"));
    {   HMENU mr = CreatePopupMenu();
        AppendMenuW(mr, MF_STRING, M_EXPRES0, T(L"Tamaño de la ventana"));
        AppendMenuW(mr, MF_STRING, M_EXPRES1, L"1920 × 1080");
        AppendMenuW(mr, MF_STRING, M_EXPRES2, L"2560 × 1440");
        AppendMenuW(mr, MF_STRING, M_EXPRES3, T(L"3840 × 2160 (4K, la mejor para YouTube)"));
        AppendMenuW(mi, MF_POPUP, (UINT_PTR)mr, T(L"Resolución del video exportado")); }
    AppendMenuW(mi, MF_STRING, M_SLOW, T(L"Cámara lenta del haz (ver cómo se forma la imagen)\tCtrl+M"));
    AppendMenuW(mh, MF_STRING, M_HELP, T(L"Controles y atajos"));
    AppendMenuW(gMenu, MF_POPUP, (UINT_PTR)mf, T(L"Archivo"));
    AppendMenuW(gMenu, MF_POPUP, (UINT_PTR)mc, T(L"Cable (consolas)"));
    AppendMenuW(gMenu, MF_POPUP, (UINT_PTR)mi, T(L"Imagen"));
    AppendMenuW(gMenu, MF_POPUP, (UINT_PTR)mh, T(L"Ayuda"));
    HMENU ml = CreatePopupMenu();
    AppendMenuW(ml, MF_STRING, M_LANG_EN, L"English");
    AppendMenuW(ml, MF_STRING, M_LANG_ES, L"Español");
    CheckMenuRadioItem(ml, M_LANG_EN, M_LANG_ES, gLang == 1 ? M_LANG_EN : M_LANG_ES, MF_BYCOMMAND);
    AppendMenuW(gMenu, MF_POPUP, (UINT_PTR)ml, L"Language / Idioma");
}
static void updateMenu();
static void setLang(int l) {
    if (l == gLang) return;
    gLang = l; saveCfg();
    HMENU old = gMenu; buildMenu();
    if (!gFull) SetMenu(gWnd, gMenu);
    if (old) DestroyMenu(old);
    // las ventanas de ajustes y de mandos se vuelven a crear con el idioma nuevo la próxima vez que se abran
    if (gSet) { DestroyWindow(gSet); gSet = nullptr; }
    if (gPadWin) { DestroyWindow(gPadWin); gPadWin = nullptr; }
    updateMenu(); setTitle();
    logf("Idioma: %s\n", l ? "inglés" : "español");
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR, int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    wchar_t buf[MAX_PATH]; GetModuleFileNameW(nullptr, buf, MAX_PATH);
    gExeDir = buf; gExeDir = gExeDir.substr(0, gExeDir.find_last_of(L"\\/"));
    PWSTR app = nullptr; SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &app);
    gDataDir = std::wstring(app) + L"\\RetroPerceptual"; CoTaskMemFree(app);
    gSaveDir = gDataDir + L"\\partidas";
    CreateDirectoryW(gDataDir.c_str(), nullptr); CreateDirectoryW(gSaveDir.c_str(), nullptr);
    gSysDirU8 = toUtf8(gDataDir); gSaveDirU8 = toUtf8(gSaveDir);
    // el registro de la sesión anterior se guarda aparte (si se cayó, ahí está lo que pasó)
    MoveFileExW((gDataDir + L"\\registro.txt").c_str(), (gDataDir + L"\\registro_anterior.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
    gLog = _wfopen((gDataDir + L"\\registro.txt").c_str(), L"w");
    SetUnhandledExceptionFilter(crashFilter); AddVectoredExceptionHandler(1, vectoredLog); std::set_terminate(onTerminate); signal(SIGABRT, onAbort); atexit(onExit);
    {   // trae las partidas de la versión anterior (SNES Perceptual), si las hay
        std::wstring old = gDataDir.substr(0, gDataDir.find_last_of(L'\\')) + L"\\SNESPerceptual\\partidas";
        WIN32_FIND_DATAW fd; HANDLE fh = FindFirstFileW((old + L"\\*").c_str(), &fd);
        if (fh != INVALID_HANDLE_VALUE) {
            do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                     CopyFileW((old + L"\\" + fd.cFileName).c_str(), (gSaveDir + L"\\" + fd.cFileName).c_str(), TRUE);
            } while (FindNextFileW(fh, &fd));
            FindClose(fh);
        }
    }
    logf("Retro Perceptual %s (compilación %d)\n", RP_VERSION_STR, RP_BUILD);
    loadCfg();
    initFolders();
    INITCOMMONCONTROLSEX ic{ sizeof(ic), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES }; InitCommonControlsEx(&ic);
    timeBeginPeriod(1);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    // Mandos: SDL reconoce Xbox, DualShock 4, DualSense, Switch Pro y muchos más, por USB o Bluetooth
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS4_RUMBLE, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE, "1");
    gSdlOk = SDL_Init(SDL_INIT_GAMECONTROLLER) == 0;
    if (!gSdlOk) logf("SDL no se pudo iniciar: %s\n", SDL_GetError());

    WNDCLASSW wc{}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = L"RetroPerceptual";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassW(&wc);
    buildMenu();

    RECT r{ 0, 0, 1170, 896 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, TRUE);
    gWnd = CreateWindowExW(WS_EX_ACCEPTFILES, wc.lpszClassName, APPNAME, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, nullptr, gMenu, hi, nullptr);
    RAWINPUTDEVICE rid{ 0x01, 0x02, 0, gWnd }; RegisterRawInputDevices(&rid, 1, sizeof(rid));
    updateMenu();
    if (!gpuInit(gWnd)) return 1;
    audioOpen();
    InitializeCriticalSection(&gMsgCs); gMsgCsInit = true;
    emuOpen();
    ShowWindow(gWnd, show);
    setTitle();
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc > 1) loadGame(argv[1]);
    LocalFree(argv);

    // Ritmo: el reloj del juego se mide en tiempo real todo el rato (no depende del monitor).
    // Si el monitor refresca casi a la misma frecuencia que el juego (±0.6 %), se emula
    // exactamente un cuadro por refresco y el sonido absorbe la diferencia: movimiento perfecto.
    LARGE_INTEGER qf, q0; QueryPerformanceFrequency(&qf); QueryPerformanceCounter(&q0);
    auto now = [&]() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return (double)(q.QuadPart - q0.QuadPart) / qf.QuadPart; };
    double anchor = now(), done = 0, lastPresent = now(), emaDt = 0.001; bool locked = false;
    // Con el monitor a un múltiplo de la frecuencia del juego (K = 2, 3, 4...), cada cuadro dura exactamente
    // K refrescos: así se puede simular el barrido del haz. Cada ~1000 cuadros se añade un refresco
    // para que el patrón cambie de paridad (evita la retención de imagen en LCD con K par).
    int lockK = 0, sub = 0, subLen = 0; long period = 0; int lostRef = 0; int gMissLog = 0;
    // F8 con reloj propio (compilación 149): el reloj del haz manda. Corre al ritmo exacto de la consola (en cuadros) y la
    // emulación sigue al haz: el cuadro siguiente se emula justo cuando el haz lo va a necesitar.
    double clkHz = 0, clkFps = 0; bool clkWant = false, clkOn = false;
    double clkAnchor = 0, clkGrid = 0, clkV0 = 0, clkLastBe = 0, clkR = 0, clkS = 0; long clkSeq = 0, clkClip = 0;
    // Compilación 153: cuántas vueltas tarda en llegar un cuadro pedido (1 sin hilo, 2 con el hilo y un núcleo rápido,
    // 3 o más con uno lento como la PS1 con adelanto: 7 a 8 ms). Se mide y el pedido se adelanta lo que haga falta;
    // con la anticipación fija de la 152, Doom esperaba al cuadro en casi cada uno (14292 esperas, parpadeos)
    long clkReqN = -1; int clkLag = 1, clkLagOk = 0;
    // compilación 154: la anticipación es la mayor de las últimas 60 llegadas sin contar las 2 más lentas: un cuadro
    // lento suelto (un pico del núcleo de 30 ms) ya no la sube a 8 vueltas por 10 s (registro de la 153)
    int clkLagHist[60] = {}; int clkLagI = 0, clkLagN = 0;
    // compilación 156: si el juego está a menos del 0.3 % de un divisor del monitor (Doom PS1: 59.826 en 240 Hz, 4.011
    // refrescos por cuadro), el reloj del haz va a ese divisor exacto (60.000): cada fila se enciende siempre cada 4
    // refrescos. Con 4.011 las filas del borde entre franjas quedaban a veces a 3 o a 5 y se veía una línea que camina
    // (registro de la 155, con y sin franjas enteras). El juego corre lo mismo que con el ritmo enganchado (+0.29 % en
    // Doom) y el sonido lo absorbe con su corrección de ±0.5 %. Fuera de ese margen sigue a la velocidad exacta.
    int clkK = 0; double clkHzI = 0;
    // compilación 157: con la relación entera el haz cuenta refrescos (como el F8 normal) en vez de medir tiempo: medido
    // con la hora y una frecuencia leída una vez, un 0.01 % de diferencia con la real hacía subir despacio los límites
    // entre franjas (prueba de la 156). clkVn: vblanks contados; clkAn: refresco en que el haz empezó el cuadro 0
    double clkVn = 0, clkAn = 0, clkVprev = 0;
    // compilación 158: Windows da a veces una lectura suelta de la frecuencia (241.7 o 238.9 Hz en el registro de la 157) y
    // el reloj soltaba la relación entera y la retomaba enseguida: el haz se movía y se veía un parpadeo. Ahora, como el
    // ritmo enganchado, se suelta (o cambia de frecuencia) solo tras 3 s seguidos fuera de rango.
    DWORD clkIntBadT = 0, clkHzBadT = 0;
    // tras un reinicio (un parón: abrir un menú o cambiar de ventana a pantalla completa congela unos 130 ms) se pide con
    // una vuelta más de anticipación durante 2 s: el núcleo y la tarjeta tardan más los primeros cuadros
    DWORD clkBoostUntil = 0; double clkTwPrev = 0;
    // Etapa 2, cuenta de exposición (compilación 159): cada presentación guarda la hora de la llamada y el intervalo del haz
    // que muestra. Cuando Windows informa un refresco perdido, la imagen repetida es la última presentada antes del vblank
    // anterior al hueco (la hora la da SyncQPCTime). Su intervalo se descuenta en el cuadro siguiente que el haz no empezó.
    struct ClkShot { LONGLONG q; double a, b; }; ClkShot clkShots[16] = {}; int clkShotI = 0;
    struct ClkComp { double a, b; float n; long fc; }; ClkComp clkComp[4] = {}; int clkCompN = 0; long clkCompLastFc = -1, clkCompDone = 0;
    double clkDrawA = 0, clkDrawB = 0; bool clkDrawn = false;
    // Compilación 161, F8 con G-SYNC o FreeSync (prueba): con frecuencia variable cada refresco dura lo que hay entre dos
    // presentaciones, así que el programa marca el ritmo: presenta sin sincronía (DXGI_PRESENT_ALLOW_TEARING, lo que pide
    // Microsoft para la frecuencia variable) a horas exactas, con un número entero de refrescos por cuadro que quepa con
    // margen bajo el máximo del monitor (3 % abajo: 240 Hz → 3 por cuadro, 180.3 Hz; 144 o 165 Hz → 2, 120 Hz). En la 160 se
    // presentaba «en cuanto se podía» (vueltas de 1.5 a 5.4 ms) y a 4 × 60.1 = 240.4 Hz, por encima del máximo: cada franja
    // duraba distinto y el parpadeo era intenso. Si en 2.5 s las estadísticas no muestran imágenes que duran el período
    // elegido (G-SYNC apagado: con frecuencia fija se verían cortes), se vuelve a la frecuencia fija.
    bool vrrPace = false, vrrLastFull = false, vrrLastOpt = false; int vrrState = 0, vrrK = 0;   // estado: 0 comprobando, 1 confirmada, 2 no hay
    double vrrT = 0, vrrP = 0, vrrDelta = 0; long vrrLate = 0, vrrFit = 0, vrrN = 0, vrrResched = 0; DWORD vrrT0 = 0;
    // compilación 162: en la 161 la comprobación por estadísticas falló (6 y 7 de 120) aunque Windows informaba que el
    // monitor iba a 181.4 Hz, casi el ritmo pedido (180.3): con frecuencia variable SyncQPCTime no es la hora de cada
    // imagen. Ahora también se mira la frecuencia que informa Windows (DwmGetCompositionTimingInfo), y el máximo del
    // monitor se toma del modo de pantalla (esa lectura sigue al ritmo y no sirve como máximo)
    long vrrB[4] = {}, vrrNear1 = 0; double vrrSum = 0; int vrrDwmOk = 0, vrrDwmN = 0; double vrrDwmLast = 0;
    auto modeHz = [&]() -> double { MONITORINFOEXW mi{}; mi.cbSize = sizeof(mi); DEVMODEW dm{}; dm.dmSize = sizeof(dm);
        if (GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTONEAREST), (MONITORINFO*)&mi) && EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) return (double)dm.dmDisplayFrequency;
        return 0; };
    HANDLE vrrTimer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!vrrTimer) vrrTimer = CreateWaitableTimerW(nullptr, TRUE, nullptr);
    // Compilación 166, contra la retención de imagen de los LCD: el panel invierte la polaridad en cada refresco; con K par
    // cada fila se enciende siempre en refrescos del mismo signo y el cristal acumula carga (siluetas que quedaban en la
    // pantalla de prueba tras usar F8 con 4 refrescos exactos, desde la 156). Cada ANTIRET cuadros, uno dura K+1 refrescos
    // con la misma potencia de luz (como el F8 normal antes de la versión 86): la fila pasa a encenderse con el otro signo.
    // Con K impar no hace falta. Costo: el juego un 1/(ANTIRET·K) más lento (0.17 % con K = 4), que el sonido absorbe.
    const int ANTIRET = 150;
    auto clkRef2F = [&](double r, int K) {   // refrescos desde el origen del haz → cuadros
        if (K % 2) return r / K;
        double C = (double)ANTIRET * K + 1, cyc = floor(r / C), rr = r - cyc * C, a = (double)(ANTIRET - 1) * K;
        return cyc * ANTIRET + (rr < a ? rr / K : (ANTIRET - 1) + (rr - a) / (K + 1)); };
    auto clkF2Ref = [&](double f, int K) {   // y al revés
        if (K % 2) return f * K;
        double cyc = floor(f / ANTIRET), ff = f - cyc * ANTIRET;
        return cyc * ((double)ANTIRET * K + 1) + (ff < ANTIRET - 1 ? ff * K : (ANTIRET - 1) * K + (ff - (ANTIRET - 1)) * (K + 1)); };
    auto clkPos = [&](double x, double Tr) { return clkK ? clkRef2F(clkVn + x - clkAn, clkK) : (clkV0 + x * Tr - clkAnchor) * clkFps; };
    auto clkArrive = [&]() {
        if (gSlotSeq == clkSeq) return;
        clkS += (double)(gSlotSeq - clkSeq); clkSeq = gSlotSeq; if (clkS > clkR) clkS = clkR;
        if (clkReqN >= 0) {
            int d = std::clamp((int)(gPresN - clkReqN), 1, 8); clkReqN = -1;
            clkLagHist[clkLagI] = d; clkLagI = (clkLagI + 1) % 60; if (clkLagN < 60) clkLagN++;
            int a = 0, b = 0, c = 0;   // las tres mayores
            for (int i = 0; i < clkLagN; i++) { int v = clkLagHist[i]; if (v > a) { c = b; b = a; a = v; } else if (v > b) { c = b; b = v; } else if (v > c) c = v; }
            // compilación 155: sube con la tercera mayor de las últimas 60 (un pico suelto no la sube), pero baja solo si
            // en 3 s seguidos ninguna llegada tardó lo de ahora. En la 154 bajaba de 4 a 3 en cuanto pasaban los picos,
            // el siguiente cuadro de 4 vueltas llegaba tarde y el haz esperaba: un parpadeo suelto
            // compilación 156: con la tercera mayor, las 2 llegadas más lentas de cada 60 hacían esperar al haz (7 a 24
            // esperas cada 10 s con Doom, registro de la 155): ahora manda la más lenta, con un tope de 6 vueltas (25 ms)
            // para que un pico suelto del núcleo no dispare el retraso
            (void)b; (void)c; int want = std::min(a, 6);
            if (want > clkLag) {
                static DWORD lgL = 0; if (GetTickCount() - lgL > 5000) { lgL = GetTickCount(); logf("F8 con reloj propio: el cuadro tarda %d vueltas en llegar; se pide antes\n", want); }
                clkLag = want; clkLagOk = 0;
            } else if (std::min(a, 6) < clkLag) { if (++clkLagOk >= 180) { clkLag--; clkLagOk = 0; } }
            else clkLagOk = 0;
        }
    };
    double sysHz = dwmHz(); DWORD lastHzCheck = GetTickCount(); int badBeat = 0; if (sysHz > 1) gDispHz = sysHz;
    // Frecuencia REAL de presentación, contada en ventanas de 2 s: es la que marca la velocidad del juego
    // cuando está enganchado, así que el enganche se decide con ella y no con la nominal de Windows.
    double winT0 = now(), presRate = 0; long winN = 0;
    int guardCool = 0; long catchups = 0, skips = 0;
    double statT = now(); long emuFrames = 0, presents = 0, logEvery = 0;
    DWORD lastAuto = GetTickCount();
    MSG msg{};
    for (;;) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto done;
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        static double tWaitEnd = 0;
        { double w0 = qpcMs(); if (gLatWait) WaitForSingleObjectEx(gLatWait, 100, TRUE); tWaitEnd = now();
          if (vrrPace) {   // ritmo propio: se espera hasta la hora planeada (temporizador y, el último milisegundo, espera activa)
              double rem = vrrT - now();
              if (rem > 0.0015 && vrrTimer) { LARGE_INTEGER due; due.QuadPart = -(LONGLONG)((rem - 0.0012) * 1e7); if (SetWaitableTimer(vrrTimer, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(vrrTimer, 50); }
              while (now() < vrrT) YieldProcessor();
              double tn = now(); vrrDelta = tn - vrrT;
              if (vrrDelta > vrrP) { vrrT = tn; vrrDelta = 0; vrrResched++; }   // muy tarde (un parón): se replanea desde ahora
              tWaitEnd = vrrT; vrrT += vrrP;
          } gTWait += qpcMs() - w0; gTrCur = {}; gTrCur.pid = gPresN; gGpuRing[gPresN & 31] = -1; gTrCur.t = w0; gTrCur.wait = qpcMs() - w0; }   // hay lugar en la cola: emular y leer la entrada ahora
        padsEvents();
        gRunAhead = (cfg.ahead > 0 && gLoaded && !gHwCore && gSys != SYS_PC && gSys != SYS_N64 && gSys != SYS_PS2 && !gRaFail) ? cfg.ahead : 0;
        if (gRunAhead > 0 && !gSecondTried) { emuSync(); ensureSecond(); }
        if (gFull && !gMouseCap) {   // mostrar el puntero al moverlo; esconderlo de nuevo cuando se queda quieto
            POINT p; GetCursorPos(&p);
            static bool wasHidden = false;
            if (p.x != gCurPos.x || p.y != gCurPos.y) { gCurPos = p; gCurMove = GetTickCount(); }
            bool hid = cursorHidden();
            if (hid != wasHidden && WindowFromPoint(p) == gWnd) SetCursor(hid ? nullptr : LoadCursor(nullptr, IDC_ARROW));
            wasHidden = hid;
        }
        if (gShutdownReq) { gShutdownReq = false; unloadGame(); setTitle(); }
        padActions();
        {   // cámara lenta: el reloj del haz avanza con el tiempo real por la velocidad elegida; la emulación se detiene
            static bool wasSlow = false; static DWORD lastStat = 0;
            if (gSlowMo && !gLoaded) gSlowMo = false;
            if (gSlowMo) {
                double q = qpcMs(); double dt = gSmLastQ > 0 ? (q - gSmLastQ) / 1000.0 : 0; gSmLastQ = q;
                // en el paso "ojo" el reloj va en tiempo real (la exposición dura un campo, pero el juego no se acelera)
                if (!gSmPause && dt < 0.25) smAdvance(dt * (smEye() ? 1e6 : gSmSpeed)); else gDrawDirty = true;
                gSmSound = smEye() && !gSmPause;   // a velocidad real el juego avanza a su ritmo: su sonido vale
                if (GetTickCount() - lastStat > 250) { lastStat = GetTickCount(); smStatus(); }
            } else if (wasSlow) { anchor = now(); done = 0; }
            if (!gSlowMo) gSmSound = false;
            wasSlow = gSlowMo;
            static bool wasPaused = false;
            if (!gLoaded) gPaused = false;
            if (wasPaused && !gPaused) { anchor = now(); done = 0; }   // al seguir, el reloj del juego arranca de nuevo (sin carrera)
            wasPaused = gPaused;
        }
        if (IsIconic(gWnd)) { Sleep(20); anchor = now(); done = 0; continue; }
        if (gLoaded) {
            clkWant = false;   // se decide de nuevo en cada vuelta (solo en el ritmo de tiempo real)
            double fps = gAv.timing.fps > 0 ? gAv.timing.fps : 60.0;
            if (GetTickCount() - lastHzCheck > 1000) { sysHz = dwmHz(); lastHzCheck = GetTickCount(); if (sysHz > 1) gDispHz = sysHz; }
            double meas = 1.0 / emaDt;
            double hz = presRate > 0 ? presRate : meas;
            // El enganche se decide con la frecuencia del monitor que informa Windows, no con la de presentación medida:
            // sin enganche se pierde un refresco por cuadro (180 de 240), y si el enganche dependía de la medida, tras
            // un solo refresco perdido no volvía nunca (registros de la versión 72 a la 74)
            double hzL = sysHz > 1 ? sysHz : hz;
            int K = (int)floor(hzL / fps + 0.5); if (K < 1) K = 1;
            double off = fabs(hzL / (K * fps) - 1.0);
            // se suelta solo si se pierden muchos refrescos seguidos (más del 5 % en 2 s) y no vuelve hasta cambiar
            // a ventana o pantalla completa, o apagar y prender F8
            static DWORD mw0 = GetTickCount(), relockAt = 0; static int mwBase = 0; bool storm = false;
            static bool stormFull = false, stormBeam = false;
            if (relockAt == 0xFFFFFFFFu && (gFull != stormFull || (stormBeam && !cfg.beam))) { relockAt = GetTickCount() + 1000; stormBeam = false; }
            if (GetForegroundWindow() != gWnd) gUiQuietUntil = GetTickCount() + 1500;
            if (GetTickCount() < gUiQuietUntil) { mwBase = gMissN; mw0 = GetTickCount(); }
            else if (GetTickCount() - mw0 >= 2000) { int m = gMissN - mwBase; mwBase = gMissN; mw0 = GetTickCount(); storm = locked && m > 24 && gFrameCount > 300; }
            // el sonido corrige hasta ±0.5 %: solo se engancha con margen dentro de ese rango.
            // Engancharse al refresco solo hace falta para la simulación del barrido del haz. Sin ella se va siempre
            // a tiempo real: un refresco perdido mientras está enganchado retrasa el juego y vacía el sonido (los
            // chasquidos de PS1 de la versión 36.1 caían justo en esos cambios).
            if (!locked && cfg.beam && !gBeamClock && K >= 2 && K <= 8 && off < 0.003 && GetTickCount() >= relockAt) {
                locked = true; lockK = K; sub = 0; subLen = K; period = 0;
                if (K % 2 == 0) logf("Ritmo: contra la retención de imagen, un cuadro de %d refrescos cada %d\n", K + 1, ANTIRET);
                // Sin enganche se pierde un refresco por cuadro (180 de 240) y eso dejaba el barrido en pausa los 2 s
                // siguientes al enganche: tardaba en verse y parpadeaba al entrar (registro de la 86). Se empieza limpio.
                badBeat = 0; gLockT = GetTickCount();
                mwBase = gMissN; mw0 = GetTickCount();   // los refrescos perdidos se cuentan desde el enganche, no de antes
                logf("Ritmo: un cuadro cada %d refrescos (monitor %.2f Hz, juego %.3f)\n", K, hzL, fps);
            }
            // Una lectura suelta de la frecuencia del monitor (Windows informó 239.18 Hz un momento en el registro de la
            // 85) soltaba el enganche y la imagen saltaba de brillo. Ahora tiene que estar fuera de rango 3 s seguidos.
            static DWORD hzBadSince = 0;
            bool hzBad = locked && (off > 0.0045 || K != lockK);
            if (!hzBad) hzBadSince = 0; else if (!hzBadSince) hzBadSince = GetTickCount();
            bool hzGone = hzBad && GetTickCount() - hzBadSince >= 3000;
            if (locked && gBeamClock) { locked = false; lockK = 0; hzBadSince = 0; logf("Ritmo: se suelta el enganche: F8 con reloj propio\n"); }
            if (locked && (hzGone || !cfg.beam || storm)) {
                logf("Ritmo: se suelta el enganche por %s (monitor %.2f Hz, K %d de %d, desvío %.4f)\n",
                     storm ? "refrescos perdidos" : !cfg.beam ? "F8 apagado" : "frecuencia fuera de rango", hzL, K, lockK, off);
                locked = false; lockK = 0; hzBadSince = 0;
                if (storm) {
                    relockAt = 0xFFFFFFFFu; stormFull = gFull; stormBeam = true;
                    logf("Ritmo: tiempo real por refrescos perdidos (presentaciones %.1f/s); no se reintenta hasta cambiar a ventana o pantalla completa, o apagar y prender F8\n", hz);
                    logf("Ritmo: causa más probable, la frecuencia variable del monitor (G-SYNC, FreeSync o frecuencia dinámica de Windows); F8 necesita una frecuencia fija\n");
                    static std::wstring m; m = T(L"F8 pierde refrescos: si el monitor usa G-SYNC, FreeSync o frecuencia dinámica, ponlo en frecuencia fija y vuelve a prender F8");
                    gMsg = m; gMsgUntil = GetTickCount() + 10000; setTitle(m.c_str());
                }
                else if (hzGone) {
                    logf("Ritmo: tiempo real (monitor %.2f Hz, juego %.3f); la frecuencia medida del monitor cambia: ¿G-SYNC, FreeSync o frecuencia dinámica?\n", hzL, fps);
                    static std::wstring m; m = T(L"F8: la frecuencia del monitor cambia (G-SYNC, FreeSync o frecuencia dinámica); ponla fija para el barrido");
                    gMsg = m; gMsgUntil = GetTickCount() + 10000; setTitle(m.c_str());
                }
                else logf("Ritmo: tiempo real (monitor %.2f Hz, juego %.3f)\n", hzL, fps);
            }
            int runs;
            if (locked) {
                // El cuadro nuevo se prepara (emulación y cadena) justo después de presentar el último refresco del ciclo,
                // con un refresco entero de ventaja; el refresco 0 solo lo dibuja. Antes se emulaba en el refresco 0,
                // entre la espera y la presentación, y esa vuelta no cabía en 4.17 ms (trazas de la versión 78).
                // Con el hilo aparte todavía activo (recién enganchado) se sigue como antes hasta que pase al principal.
                // Con el hilo aparte: la emulación arranca después de presentar el penúltimo refresco (dos refrescos de
                // ventaja) y la cadena se calcula después de presentar el último (versión 80). Sin hilo: todo después
                // del último (versión 79).
                bool deferOk = !coreOnWorker();
                int startAt = gThreaded ? std::max(0, subLen - 2) : subLen - 1;
                // Refresco perdido: el ciclo sigue al reloj del monitor y no a las presentaciones. Antes cada refresco
                // perdido alargaba el ciclo y el juego bajaba a 57-58 cuadros/s con cortes de sonido (registro de la 80).
                // Los refrescos saltados se cuentan como pasados, y lo que tocaba en ellos (emulación, cadena) se hace ahora.
                bool hitStart = false, hitProc = false, hitZero = false;
                for (int i = 0; i < lostRef && locked; i++) {
                    if (sub == startAt) hitStart = true;
                    if (sub == subLen - 1) hitProc = true;
                    if (++sub >= subLen) { sub = 0; period++; subLen = (lockK % 2 == 0 && period % ANTIRET == ANTIRET - 1) ? lockK + 1 : lockK; }   // compilación 166: vuelve el refresco extra contra la retención (ver ANTIRET)
                    if (sub == 0) hitZero = true;
                    startAt = gThreaded ? std::max(0, subLen - 2) : subLen - 1;
                }
                int backN = lostRef;
                lostRef = 0;
                if (sub == startAt) hitStart = true;
                if (sub == subLen - 1) hitProc = true;
                if (sub == 0) hitZero = true;
                runs = deferOk ? (hitStart ? 1 : 0) : (hitZero ? 1 : 0); anchor = now(); done = 0;
                gDeferProc = deferOk && gThreaded && hitProc;
                // Si el refresco saltado junta en esta vuelta el arranque de la emulación y la cadena, no se espera a la
                // emulación: la cadena se hace en cuanto termine, en la vuelta siguiente. Esperarla aquí atrasaba la
                // cadena, se perdía otro refresco y se repetía ciclo tras ciclo (trazas de la versión 81).
                if (gDeferProc && hitStart) { gDeferProc = false; gProcLate = true; }
                // Protección del sonido: si el búfer se vacía (se perdieron refrescos) se emula un cuadro extra;
                // si se llena de más, se salta uno. Así el sonido nunca se corta aunque el monitor falle.
                if (gAudOk) {
                    double fillMs = ringMs();
                    if (runs == 0 && fillMs < 12 && guardCool == 0) { runs = 1; guardCool = lockK * 30; catchups++; }
                    else if (runs == 1 && fillMs > 120) { runs = 0; skips++; }
                    if (guardCool > 0) guardCool--;
                }
                // el barrido solo se usa si no se están perdiendo refrescos: con refrescos perdidos parpadearía a saltos
                bool steady = badBeat == 0;
                // en el período con el refresco extra el haz recorre la pantalla en K+1 refrescos con la misma
                // potencia de luz: el cuadro dura un refresco más, pero el brillo no cambia
                bool beamWanted = cfg.beam && lockK >= 2 && !gRaw;
                gBeamK = (beamWanted && steady) ? subLen : 0; gBeamSub = sub; gBeamBack = std::min(backN, sub);
                gBeamDim = (beamWanted && !steady) ? cfg.gain : 1.0f;
                if (++sub >= subLen) { sub = 0; period++; subLen = (lockK % 2 == 0 && period % ANTIRET == ANTIRET - 1) ? lockK + 1 : lockK; }   // compilación 166: vuelve el refresco extra contra la retención (ver ANTIRET)
                if (deferOk) { if (gThreaded) gDeferStart = runs; else gDeferRuns = runs; runs = 0; }
            }
            else {
                double due = (now() - anchor) * fps;
                runs = (int)floor(due - done);
                if (runs > 4 || runs < -2) { anchor = now(); done = 0; runs = 1; } // tras un parón, se resincroniza sin acelerar
                if (runs < 0) runs = 0;
                gBeamK = 0; gBeamDim = 1.0f; gBeamBack = 0;
                // F8 con reloj propio (compilación 149): el haz lleva su propio reloj y la emulación lo sigue
                clkHz = hzL; clkFps = fps; clkWant = cfg.beam && gBeamClock && !gRaw && hzL / fps >= 1.6 && !gSlowMo && !gPaused;
                {   // F8 con G-SYNC o FreeSync (compilación 161): se decide aquí y vale desde la vuelta siguiente
                    bool vw = clkWant && gBeamVrr && gFull && gTearOk && sysHz > 1 && fps > 1;
                    if (gFull != vrrLastFull || gBeamVrr != vrrLastOpt) { vrrState = 0; vrrLastFull = gFull; vrrLastOpt = gBeamVrr; }
                    static double maxHz = 0; static DWORD maxT = 0;
                    if (!maxHz || GetTickCount() - maxT > 2000) { double m = modeHz(); maxHz = m > 1 ? m : sysHz; maxT = GetTickCount(); }
                    int Kv = fps > 1 ? (int)floor(maxHz * 0.97 / fps) : 0;
                    if (vw && vrrState != 2 && Kv >= 2) {
                        if (!vrrPace) {
                            vrrPace = true; vrrK = Kv; vrrP = 1.0 / (Kv * fps); vrrT = now() + vrrP; vrrT0 = GetTickCount(); vrrFit = vrrN = 0; vrrSum = 0; for (auto& b : vrrB) b = 0; vrrNear1 = 0; vrrDwmOk = vrrDwmN = 0; vrrDwmLast = 0;
                            clkOn = false; clkK = 0; clkGrid = 0;   // el haz vuelve a empezar con el ritmo nuevo
                            logf("F8 con G-SYNC o FreeSync: ritmo propio a %.2f Hz (%d refrescos por cuadro, monitor hasta %.0f Hz, juego a su velocidad exacta); comprobando la frecuencia variable\n", Kv * fps, Kv, maxHz);
                        }
                    } else if (vrrPace) {
                        vrrPace = false; clkOn = false; clkK = 0; clkGrid = 0;
                        logf("F8 con G-SYNC o FreeSync: vuelve a la frecuencia fija\n");
                    }
                }
                if (clkWant) {
                    if (vrrPace) { clkK = vrrK; clkHzI = vrrK * fps; clkFps = fps; clkHz = clkHzI; }
                    else {   // relación entera (compilación 156); se suelta con margen (0.45 %), como el ritmo enganchado
                        int Ki = (int)floor(hzL / fps + 0.5); double offI = Ki >= 2 ? fabs(hzL / (Ki * fps) - 1.0) : 1.0;
                        bool wantInt = Ki >= 2 && Ki <= 8 && offI < (clkK == Ki ? 0.0045 : 0.003);
                        DWORD tk = GetTickCount();
                        if (clkK && !wantInt) { if (!clkIntBadT) clkIntBadT = tk; if (tk - clkIntBadT < 3000) wantInt = true, Ki = clkK; } else clkIntBadT = 0;
                        bool hzMoved = clkK == Ki && fabs(hzL / clkHzI - 1.0) > 0.0005;
                        if (hzMoved) { if (!clkHzBadT) clkHzBadT = tk; if (tk - clkHzBadT < 3000) hzMoved = false; } else clkHzBadT = 0;
                        if (wantInt && (clkK != Ki || hzMoved)) {
                            clkHzBadT = 0;
                            if (clkK != Ki && clkOn) { double pos = clkPos(0, 1.0 / clkHz); clkAn = clkVn - clkF2Ref(pos, Ki); }   // el haz sigue donde iba
                            if (clkK != Ki) logf("F8 con reloj propio: %d refrescos por cuadro exactos (juego a %.3f en vez de %.3f, %+.2f %%)\n", Ki, hzL / Ki, fps, (hzL / (Ki * fps) - 1.0) * 100);
                            clkK = Ki; clkHzI = hzL;
                        } else if (!wantInt && clkK) { double pos = clkPos(0, 0); clkK = 0; clkIntBadT = 0; clkAnchor = clkV0 - pos / fps; logf("F8 con reloj propio: el juego vuelve a su velocidad exacta (%.3f refrescos por cuadro durante 3 s)\n", hzL / fps); }
                        clkFps = clkK ? clkHzI / clkK : fps;
                        if (clkK) clkHz = clkHzI;   // la misma frecuencia para la rejilla y para el haz: K exacto en el sombreador
                    }
                    double Tr = 1.0 / clkHz;
                    double tw = gLatWait ? tWaitEnd : now();
                    // rejilla de vblanks: la espera termina justo después de uno; se redondea a la rejilla y se corrige despacio
                    if (!clkOn || clkGrid <= 0) clkGrid = tw;
                    double n = floor((tw - clkGrid) / Tr + 0.5), V0 = clkGrid + n * Tr;
                    // fuera de la rejilla: se rehace en este vblank. Compilación 151: antes se rehacía la rejilla pero se le
                    // sumaban los n refrescos de la vieja, y el vblank saltaba segundos hacia adelante: el haz se reiniciaba
                    // y luego quedaba muy por detrás, sin pedir cuadros (el juego a 0 cuadros por segundo, registro de la 150)
                    if (fabs(tw - V0) < 0.25 * Tr) { clkGrid += (tw - V0) * 0.02; clkV0 = clkGrid + n * Tr; }
                    else { clkGrid = tw; clkV0 = tw; }
                    if (n > 1e6) { clkGrid = clkV0; }
                    if (clkOn) { double st = floor((clkV0 - clkVprev) / Tr + 0.5); if (st > 0) clkVn += st; }
                    clkVprev = clkV0;   // la rejilla no se aleja: se renueva cada tanto con el vblank actual
                    if (!clkOn) {   // el haz arranca en lo alto del cuadro que se está mostrando
                        clkOn = true; clkCompN = 0; clkCompLastFc = -1; clkCompDone = 0; for (auto& x : clkShots) x = {}; clkIntBadT = 0; clkHzBadT = 0; clkTwPrev = 0; clkBoostUntil = 0; clkR = 0; clkS = 0; clkSeq = gSlotSeq; clkClip = 0; clkReqN = -1; clkLag = 1; clkLagOk = 0; clkLagI = 0; clkLagN = 0; gLockT = GetTickCount();
                        clkAnchor = clkV0 + Tr; clkVn = 0; clkAn = 1; clkLastBe = 0;
                        logf("F8 con reloj propio: %.3f refrescos por cuadro (monitor %.2f Hz, juego %.3f)%s\n", hzL / clkFps, hzL, fps, clkK && clkK % 2 == 0 ? "; contra la retención de imagen, un cuadro de K+1 refrescos cada 150" : "");
                    }
                    // Como con el ritmo enganchado, la emulación y la cadena van DESPUÉS de presentar (compilación 150): antes
                    // de presentar no cabían en el refresco y se perdía uno por cuadro (180 presentaciones de 240). El cuadro
                    // pedido ahora se dibuja desde la vuelta siguiente (con el hilo aparte, desde la otra): se pide cuando el
                    // haz vaya a entrar en él durante lo que mostrará ese refresco
                    // Compilación 152: si un pedido se perdió (por ejemplo al pasar la emulación al hilo aparte), el haz quedaba
                    // un cuadro por delante de lo que había llegado y esperaba en casi cada refresco (19949 esperas en una
                    // sesión de la 151). Sin nada pendiente, lo pedido se iguala a lo que llegó.
                    clkArrive();
                    if (clkR > clkS && !gEmuBusy && !gDeferJob && gDeferStart == 0 && gDeferRuns == 0 && gPendingRuns == 0) clkR = clkS;
                    bool deferOk = !coreOnWorker();
                    double gapMs = clkTwPrev > 0 ? (tw - clkTwPrev) * 1000 : 0; clkTwPrev = tw;   // lo que duró la vuelta anterior
                    int ahead = 2 + std::max(clkLag, deferOk ? (gThreaded ? 2 : 1) : 1) + (GetTickCount() < clkBoostUntil ? 1 : 0);
                    double need = clkPos(ahead, Tr);
                    if (need > clkR + 3 || need < clkR - 2) {   // tras un parón (o un salto del reloj): el haz vuelve a empezar en el cuadro siguiente
                        clkAnchor = clkV0 + ahead * Tr - (clkR + 1) / clkFps; clkAn = clkVn + ahead - (clkK ? clkF2Ref(clkR + 1, clkK) : clkR + 1); clkLastBe = std::max(clkLastBe, clkS);
                        static DWORD lgR = 0; if (GetTickCount() - lgR > 2000) { lgR = GetTickCount(); logf("F8 con reloj propio: el haz se reinicia (iba %.2f cuadros %s; %s)\n", fabs(need - clkR - 1), need > clkR ? "atrasado" : "adelantado", gapMs > 3 * Tr * 1000 ? "tras un parón del programa" : (clkS < clkR ? "esperaba un cuadro pedido" : "sin parón ni cuadro pendiente")); }
                        if (gapMs > 3 * Tr * 1000) clkBoostUntil = GetTickCount() + 2000;
                        need = clkR + 1;
                    }
                    runs = need >= clkR + 1 ? 1 : 0;
                    if (deferOk && gThreaded && (gDeferJob || gEmuBusy)) runs = 0;   // el cuadro anterior todavía no termina: se pide en la vuelta siguiente
                    if (runs) { clkR += 1; clkReqN = gPresN; }
                    anchor = now(); done = 0;   // el reloj de tiempo real queda listo por si se apaga el reloj propio
                    if (deferOk) { if (gThreaded) gDeferStart = runs; else gDeferRuns = runs; runs = 0; }
                }
            }
            // ¿el núcleo cabe en un refresco? si no, se emula en el hilo aparte (nunca en DOS: su teclado
            // y su ratón entran desde la ventana, en este hilo)
            double budget = 1000.0 / (hz > 1 ? hz : 60.0);
            // la N64 vive siempre en el hilo de emulación (ver coreOnWorker); los demás pasan a él solo si no caben
            // a 120 Hz o más (refrescos de 8.3 ms o menos) siempre: la vuelta con un cuadro nuevo suma el núcleo, el
            // adelanto y la preparación de la cadena, y en pantalla completa se pasaba del refresco (versión 73)
            // con F8 enganchado, no: en la versión 72 (emulación en el hilo principal, en el refresco que le toca) presentaba en
            // los 240 refrescos; desde la 73, con el hilo aparte, se perdían (registros de la 75 y la 76)
            bool wantThr = coreOnWorker() || (gSys != SYS_PC && gSys != SYS_VID && (budget < 8.5 || (gThreaded ? gCoreMs > 0.35 * budget : gCoreMs > 0.55 * budget)));
            // Con el hilo aparte, el que dibuja nunca espera a la emulación: si el cuadro todavía no está (un cuadro
            // del núcleo más largo que de costumbre, por ejemplo al abrir un menú), se presenta otra vez la imagen
            // anterior y se mira de nuevo en el refresco siguiente. Los cuadros que tocaban quedan pendientes.
            // cámara lenta: la consola avanza un cuadro cada vez que el barrido termina un campo; sin barrido normal
            if (gSlowMo || gPaused) clkWant = false;
            if (gSlowMo) { runs = std::min(gSmRuns, 2); gSmRuns = 0; gBeamK = 0; gBeamDim = 1.0f; gDeferRuns = 0; gDeferStart = 0; }
            else if (gPaused) {   // pausa: solo los cuadros pedidos con Ctrl+punto, de a uno
                runs = InterlockedExchange(&gStepReq, 0) > 0 ? 1 : 0; gBeamK = 0; gBeamDim = 1.0f; gDeferRuns = 0; gDeferStart = 0;
                if (runs) gDrawDirty = true;
                // En pausa la consola sigue mandando el mismo cuadro: si se cambia el cable, la tele o un ajuste, el
                // cambio tiene que verse. El cuadro guardado vuelve a pasar por la cadena 10 veces por segundo (cuesta
                // 1 a 2 ms de tarjeta cada vez). La fase del color y la nieve dependen del número de cuadro, que no
                // avanza: la imagen queda quieta, sin parpadeo.
                else if (gLoaded && gFW && !gEmuBusy && !gDeferJob && gPendingRuns == 0) {
                    static double tRe = 0;
                    if (qpcMs() - tRe > 100.0) { tRe = qpcMs(); gPrevOk = false; gTailHold = true; processFrame(); gTailHold = false; }
                }
            }
            static int owed = 0;
            if (gThreaded) {
                if (runs > 0) { owed += runs; done += runs; }
                if (!gEmuBusy && !gDeferJob) {
                    if (gPendingRuns > 0) {   // terminó la tanda anterior
                        gSlotSeq++;   // un cuadro nuevo (o repetido) para el barrido con reloj propio
                        if (gNewFrame) { gNewFrame = false; double p0 = qpcMs(); processFrame(); gTProc += qpcMs() - p0; gNProc++; gTrCur.proc = true; } else gPrevOk = false;
                        gPendingRuns = 0;
                    }
                    if (!wantThr) { gThreaded = false; owed = 0; logf("Emulación en el hilo principal (%.1f ms por cuadro)\n", gCoreMs); }
                    else if (owed > 0) {
                        if (owed > 3) { static DWORD lastLog = 0; if (GetTickCount() - lastLog > 10000) { logf("Emulación atrasada (el núcleo no alcanza 60 cuadros por segundo): se descartan cuadros\n"); lastLog = GetTickCount(); } owed = 1; }   // sin carreras tras un parón
                        int r = std::min(owed, 2); sampleInput(); emuStart(r); gPendingRuns = r; owed -= r; emuFrames += r; gTrCur.emu = true;
                    }
                }
            } else if (wantThr && (locked || (clkWant && !coreOnWorker())) && gDeferRuns == 0 && !gEmuBusy) {
                // F8 enganchado: pasar al hilo aparte sin lanzar nada (la emulación la lanza el ciclo, ver más abajo)
                gThreaded = true; owed = 0; logf("Emulación en hilo aparte con F8 (%.1f ms por cuadro, refresco de %.1f ms)\n", gCoreMs, budget);
            } else if (wantThr && runs > 0) {
                gThreaded = true; owed = 0; logf("Emulación en hilo aparte (%.1f ms por cuadro, refresco de %.1f ms)\n", gCoreMs, budget);
                sampleInput(); emuStart(runs); gPendingRuns = runs; done += runs; emuFrames += runs; gTrCur.emu = true;
            } else {
                for (int i = 0; i < runs && gLoaded; i++) { runCoreTimed(); done++; emuFrames++; gTrCur.emu = true; }
                if (runs > 0) gSlotSeq++;
                if (gNewFrame) { gNewFrame = false; double p0 = qpcMs(); processFrame(); gTProc += qpcMs() - p0; gNProc++; gTrCur.proc = true; }
                else if (runs > 0) gPrevOk = false;   // cuadro repetido: el anterior es el mismo que el actual
            }
            // vigilancia: colgado = el hilo de emulación lleva más de 5 s sin terminar ningún cuadro (un núcleo lento,
            // aunque vaya a 10 cuadros por segundo, termina cuadros y no cuenta)
            {   static bool warned = false;
                double since = qpcMs() - std::max((double)gEmuLastDone, (double)gEmuStartT);
                if (gThreaded && gEmuBusy && since > 5000.0) {
                    if (!warned) { warned = true; gCoreHung = true; logf("El núcleo dejó de responder (más de 5 s sin terminar un cuadro)\n");
                                   coreMsg(T(L"El núcleo dejó de responder: cierra el programa y vuelve a abrir el juego."), 60000); } }
                else if (gCoreHung && since < 1000.0) { gCoreHung = false; warned = false; logf("El núcleo volvió a responder\n"); } }
            if (GetTickCount() - lastAuto > 30000 && !(gThreaded && gEmuBusy)) { emuSync(); saveSram(); lastAuto = GetTickCount(); }
        }
        static double lastShownInput = 0; bool fresh = gInputT != lastShownInput;
        // F8 con reloj propio: el intervalo del haz que muestra este refresco (ver el ritmo, arriba)
        if (!gLoaded) clkWant = false;
        if (clkOn && clkWant) {
            clkArrive();
            double Tr = 1.0 / clkHz, Trf = Tr * clkFps;
            double be = clkPos(vrrPace ? 1 : 2, Tr), bs   /* con ritmo propio la imagen sale al presentarla */ = clkLastBe;
            if (be > clkS + 1) { be = clkS + 1; clkClip++; }   // el cuadro siguiente todavía no llegó: el haz espera
            if (bs < be - 1) bs = be - 1;                      // como mucho un cuadro de luz atrasada
            if (bs > be) bs = be;
            clkLastBe = be;
            clkDrawA = bs; clkDrawB = be; clkDrawn = true;
            {   // cuenta de exposición: la del cuadro actual va en el término del cuadro, la del anterior en su cola
                long S = (long)floor(clkS + 0.5); gBeamCc[3] = 0; gBeamCp[3] = 0;
                for (int i = 0; i < clkCompN; ) {
                    ClkComp& c = clkComp[i];
                    if (c.fc < S - 1) { clkComp[i] = clkComp[--clkCompN]; continue; }   // ya pasó
                    float* d = c.fc == S ? gBeamCc : c.fc == S - 1 ? gBeamCp : nullptr;
                    if (d) { d[0] = (float)(c.a - c.fc); d[1] = (float)(c.b - c.fc); d[2] = c.n; d[3] = 1; }
                    i++;
                }
            }
            gBeamClk = true; gBeamKf = clkK ? (float)((clkK % 2 == 0 && ((long long)floor(bs + 1e-6) % ANTIRET + ANTIRET) % ANTIRET == ANTIRET - 1) ? clkK + 1 : clkK) : (float)(1.0 / Trf); gBeamTs = (float)(bs - clkS); gBeamTe = (float)(be - clkS);
            gBeamK = std::max(2, (int)lround(1.0 / Trf)); gBeamDim = 1.0f; gBeamSub = 0; gBeamBack = 0;
        } else if (clkOn) { clkOn = false; clkK = 0; gBeamClk = false; if (!locked) gBeamK = 0; anchor = now(); done = 0; logf("F8 con reloj propio: apagado (%ld esperas del haz)\n", clkClip); }
        if (clkDrawn) {
            // con ritmo propio, una presentación tarde por δ deja la imagen anterior δ más en pantalla y esta δ menos: la
            // cuenta de exposición descuenta lo de más en una y repone lo de menos en la otra (n negativo)
            if (vrrPace && clkOn && vrrDelta > 0.05 * vrrP && clkCompN <= 2) {
                const ClkShot& pv = clkShots[(clkShotI + 15) % 16]; double f = std::min(vrrDelta / vrrP, 1.0);
                if (pv.b > pv.a) { long fc = std::max((long)floor(clkLastBe) + 1, clkCompLastFc + 1); clkComp[clkCompN++] = { pv.a, pv.b, (float)f, fc }; clkCompLastFc = fc; }
                if (clkDrawB > clkDrawA) { long fc = std::max((long)floor(clkLastBe) + 1, clkCompLastFc + 1); clkComp[clkCompN++] = { clkDrawA, clkDrawB, (float)-f, fc }; clkCompLastFc = fc; }
                vrrLate++; clkCompDone++;
            }
            LARGE_INTEGER q; QueryPerformanceCounter(&q); clkShots[clkShotI] = { q.QuadPart, clkDrawA, clkDrawB }; clkShotI = (clkShotI + 1) % 16; clkDrawn = false; }
        { double d0 = qpcMs(); draw(); double d1 = qpcMs(); if (FAILED(vrrPace ? swap->Present(0, DXGI_PRESENT_ALLOW_TEARING) : swap->Present(1, 0))) Sleep(5); gTDraw += d1 - d0; gTPres += qpcMs() - d1; }
        // F8 enganchado con el hilo aparte: arrancar la emulación del próximo cuadro, o pasarlo por la cadena
        if (gDeferStart > 0) {
            int r = gDeferStart; gDeferStart = 0;
            if (gLoaded && gThreaded && !gEmuBusy && !gDeferJob) { sampleInput(); emuStart(r); gDeferJob = true; emuFrames += r; gTrCur.emu = true; }
        }
        if (gDeferJob && (gDeferProc || ((!locked || gProcLate) && !gEmuBusy))) {
            gDeferProc = false; gProcLate = false; emuSync(); gDeferJob = false;
            gSlotSeq++;   // reloj propio: llegó el cuadro pedido
            if (gNewFrame) { gNewFrame = false; double p0 = qpcMs(); processFrame(); { CtxLock L; ctx->Flush(); } gTProc += qpcMs() - p0; gNProc++; gTrCur.proc = true; }
            else gPrevOk = false;
        }
        gDeferProc = false;
        // F8 enganchado sin hilo: el cuadro del próximo ciclo se emula y se pasa por la cadena ahora, recién presentado
        if (gDeferRuns > 0) {
            int r = gDeferRuns; gDeferRuns = 0;
            if (gLoaded && !gThreaded) {
                for (int i = 0; i < r && gLoaded; i++) { runCoreTimed(); emuFrames++; gTrCur.emu = true; }
                gSlotSeq++;
                if (gNewFrame) { gNewFrame = false; double p0 = qpcMs(); processFrame(); { CtxLock L; ctx->Flush(); } gTProc += qpcMs() - p0; gNProc++; gTrCur.proc = true; }
                else gPrevOk = false;
            }
        }
        if (fresh && gLoaded) {   // de la lectura de la entrada a la imagen: hasta el cambio de búfer y medio barrido del monitor
            lastShownInput = gInputT;
            double hzNow = sysHz > 1 ? sysHz : 60.0, l = qpcMs() - gInputT + 1500.0 / hzNow;
            gLatMs = gLatMs <= 0 ? l : gLatMs * 0.95 + l * 0.05;
        }
        presents++; gPresN++;
        double t = now(), dt = t - lastPresent; lastPresent = t;
        if (dt >= 0.1) gUiQuietUntil = GetTickCount() + 1500;   // el bucle estuvo parado (menú, cuadro de diálogo)
        // ¿Se perdió un refresco de verdad? Windows dice en qué refresco del monitor salió cada presentación (DXGI).
        // Antes se adivinaba por el tiempo entre vueltas (más de 1.6 refrescos) y muchos "perdidos" de 6.7 a 7.1 ms
        // no lo eran: el ciclo saltaba una franja sin necesidad y eso era el destello (registros de la 83 y la 84).
        bool missNow = false; int missN = 0;
        bool missUse;   // solo cuentan con F8 enganchado, fuera de la cámara lenta y pasado medio segundo del enganche
        LONGLONG missQ = 0; double missEx = 0;   // hora del vblank cuya imagen se repitió y cuánto de más duró (en refrescos)
        {   static UINT lastPC = 0, lastRC = 0; static int statsState = 0;   // 0 sin probar, 1 funciona, 2 no hay
            static LONGLONG lastSQ = 0;
            DXGI_FRAME_STATISTICS st{};
            if (statsState != 2 && SUCCEEDED(swap->GetFrameStatistics(&st)) && st.PresentCount) {
                if (statsState == 0) { statsState = 1; logf("Refrescos perdidos: los informa Windows (estadísticas de presentación)\n"); }
                if (vrrPace && lastPC && st.PresentCount == lastPC + 1 && lastSQ && vrrState == 0) {
                    static LONGLONG qpf2 = 0; if (!qpf2) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); qpf2 = f.QuadPart; }
                    double dsec = (double)(st.SyncQPCTime.QuadPart - lastSQ) / (double)qpf2;
                    vrrN++; vrrSum += dsec; if (fabs(dsec - vrrP) < 0.0003) vrrFit++; if (fabs(dsec - vrrP) < 0.001) vrrNear1++;
                    double Tm = sysHz > 1 && fabs(sysHz * vrrP - 1) > 0.05 ? 1.0 / sysHz : 1.0 / 240;   // una vuelta de refresco fijo
                    vrrB[fabs(dsec - vrrP) < 0.0003 ? 0 : fabs(dsec - Tm) < 0.0003 ? 1 : fabs(dsec - 2 * Tm) < 0.0003 ? 2 : 3]++;
                }
                if (vrrPace && vrrState == 0 && sysHz != vrrDwmLast) { vrrDwmLast = sysHz; vrrDwmN++; if (fabs(sysHz * vrrP - 1) < 0.03) vrrDwmOk++; }
                if (vrrPace && vrrState == 0 && (vrrN >= 120 || GetTickCount() - vrrT0 > 2500)) {
                    logf("F8 con G-SYNC o FreeSync: comprobación · Windows informa %.2f Hz (pedido %.2f) · imágenes según estadísticas: %ld con el período elegido, %ld de un refresco fijo, %ld de dos, %ld otras (media %.2f ms, %ld a menos de 1 ms del período)\n",
                         sysHz, 1.0 / vrrP, vrrB[0], vrrB[1], vrrB[2], vrrB[3], vrrN ? vrrSum / vrrN * 1000 : 0.0, vrrNear1);
                    // compilación 163: con frecuencia fija y presentación sin sincronía, la hora que dan las estadísticas es la
                    // del vblank: las duraciones caen en 1 o 2 refrescos fijos. En la prueba de la 162 solo 13 de 120 cayeron
                    // ahí y la media fue 6.04 ms (período 5.55): el monitor seguía al programa aunque la hora de cada imagen
                    // tenga ruido. Se confirma si pocas caen en refrescos fijos y la media está cerca del período.
                    bool fixedLike = vrrN >= 60 && (vrrB[1] + vrrB[2]) * 10 >= vrrN * 4;
                    bool meanOk = vrrN >= 60 && fabs(vrrSum / vrrN / vrrP - 1) < 0.15;
                    if (!fixedLike && meanOk) vrrDwmOk++;
                    if ((vrrN >= 60 && vrrFit >= vrrN * 7 / 10) || vrrDwmOk > 0) { vrrState = 1; logf("F8 con G-SYNC o FreeSync: frecuencia variable confirmada (%s)\n", vrrDwmOk ? "las imágenes no caen en refrescos fijos o Windows informa el ritmo pedido" : "las imágenes duran el período elegido"); }
                    else { vrrState = 2; vrrPace = false; clkOn = false; clkK = 0; clkGrid = 0;
                           logf("F8 con G-SYNC o FreeSync: no se detecta frecuencia variable (%ld de %ld imágenes con el período elegido); vuelve a la frecuencia fija. Hace falta G-SYNC o FreeSync encendido para pantalla completa\n", vrrFit, vrrN); }
                }
                if (!vrrPace && lastPC && st.PresentCount > lastPC && st.SyncRefreshCount >= lastRC) {
                    long d = (long)(st.SyncRefreshCount - lastRC) - (long)(st.PresentCount - lastPC);
                    if (d > 0 && d < 1000) { missNow = true; missN = (int)d; missQ = lastSQ; missEx = (double)d; }
                    // Compilación 160 (etapa 3, quitada en la 164; queda como aviso): con G-SYNC o FreeSync un atraso alarga el refresco en vez de repetirlo, y
                    // el contador de refrescos de Windows no sirve para medirlo. Se mide con la hora de cada imagen en
                    // pantalla (SyncQPCTime): con frecuencia fija sale un número entero de refrescos de más; con frecuencia
                    // variable, una fracción. Solo cuando avanzó una presentación, para saber cuál duró de más.
                    if (st.PresentCount == lastPC + 1 && lastSQ && sysHz > 1) {
                        static LONGLONG qpf = 0; if (!qpf) { LARGE_INTEGER f; QueryPerformanceFrequency(&f); qpf = f.QuadPart; }
                        double D = (double)(st.SyncQPCTime.QuadPart - lastSQ) / (double)qpf * sysHz;   // refrescos que estuvo en pantalla
                        if (D > 1.15 && D < 6) {
                            double ex = D - 1.0, fr = fabs(ex - floor(ex + 0.5));
                            // compilación 164: solo como aviso. Con frecuencia fija la hora de Windows tiene ruido y a veces da
                            // fracciones sueltas; en la 160 a 163 se contaban como refrescos perdidos y se compensaban de más
                            if (fr > 0.15) gVrrEv++;
                        }
                    }
                }
                if (st.PresentCount != lastPC) { lastPC = st.PresentCount; lastRC = st.SyncRefreshCount; lastSQ = st.SyncQPCTime.QuadPart; }
            } else if (statsState == 0 && presents > 600) { statsState = 2; logf("Refrescos perdidos: Windows no da estadísticas, se miden por tiempo\n"); }
            // Modo en que Windows presenta (prueba de la 124): compuesto por el escritorio, plano superpuesto u otro.
            {   static IDXGISwapChainMedia* med = nullptr; static int medState = 0, lastMode = -1; static bool lastFull = false;
                if (medState == 0) medState = SUCCEEDED(swap->QueryInterface(__uuidof(IDXGISwapChainMedia), (void**)&med)) && med ? 1 : 2;
                DXGI_FRAME_STATISTICS_MEDIA sm{};
                if (medState == 1 && presents % 60 == 0 && SUCCEEDED(med->GetFrameStatisticsMedia(&sm))) {
                    int mo = (int)sm.CompositionMode;
                    if (mo != lastMode || gFull != lastFull) {
                        static const char* nm[] = { "compuesto por el escritorio", "plano superpuesto", "ninguno (directo)", "falla de composición" };
                        logf("Presentación: %s (%s, F8 %s)\n", mo >= 0 && mo < 4 ? nm[mo] : "?", gFull ? "pantalla completa" : "ventana", cfg.beam ? "sí" : "no");
                        lastMode = mo; lastFull = gFull;
                    }
                }
            }
            if (!vrrPace && statsState != 1 && sysHz > 0 && dt > 1.9 / sysHz) { missNow = true; missN = std::max(1, (int)floor(dt * sysHz + 0.5) - 1); }
        }
        missUse = missNow && locked && !gSlowMo && GetTickCount() - gLockT > 500 && GetTickCount() >= gUiQuietUntil;
        {   gTrCur.gap = dt * 1000.0; gTrCur.sub = locked ? sub : -1; gTrCur.busy = gEmuBusy; gTr[gTrI] = gTrCur; gTrI = (gTrI + 1) % 16;
            static int dumpIn = 0; static double dumpDt = 0;
            if (dumpIn == 0 && missUse && gTrDumps < 6 && gFrameCount > 600) { dumpIn = 5; dumpDt = dt; }   // no al cargar el juego
            if (dumpIn > 0 && --dumpIn == 0) {   // cuatro vueltas después, para que ya estén los tiempos de la tarjeta
                gTrDumps++; logf("traza: refresco perdido con F8 enganchado (%.1f ms, la vuelta marcada). Vueltas (espera, intervalo, refresco del ciclo, emulación lanzada, cadena, núcleo ocupado, dibujo en la tarjeta):\n", dumpDt * 1000.0);
                for (int k = 14; k >= 1; k--) { const LoopTr& r = gTr[(gTrI - k + 16) % 16]; float g = gGpuRing[r.pid & 31];
                    char gs[24]; if (g >= 0) snprintf(gs, 24, "%.2f ms", g); else snprintf(gs, 24, "?");
                    logf(" %s espera %5.2f · intervalo %5.2f ms · ciclo %d%s%s%s · tarjeta %s\n", k == 5 ? ">" : " ", r.wait, r.gap, r.sub, r.emu ? " · emula" : "", r.proc ? " · cadena" : "", r.busy ? " · núcleo ocupado" : "", gs); }
            } }
        winN++; if (t - winT0 >= 2.0) { presRate = winN / (t - winT0); winT0 = t; winN = 0; }
        if (dt > 0.0005 && dt < 0.1) emaDt = emaDt * 0.97 + dt * 0.03;
        static double dtMax = 0; if (dt > dtMax && dt < 5.0) dtMax = dt;
        static double dtMax1 = 0; if (dt > dtMax1 && dt < 5.0) dtMax1 = dt;   // la más larga del último segundo
        // refresco perdido (el intervalo duró ~2 refrescos o más): se pausa el barrido unos 2 segundos
        if (missUse) gMissN += missN;
        // con el reloj propio también se cuentan (compilación 153), para que F4 y el registro digan cuántos se pierden
        if (missNow && clkOn && !gSlowMo && GetTickCount() - gLockT > 500 && GetTickCount() >= gUiQuietUntil) {
            gMissN += missN;
            // cuenta de exposición: solo refrescos perdidos sueltos (1 o 2); un parón largo ya reinicia el haz
            if (missQ && missEx > 0 && missEx <= 2.2 && clkCompN < 4) {
                int best = -1; LONGLONG bq = 0;
                for (int i = 0; i < 16; i++) if (clkShots[i].q && clkShots[i].q < missQ && clkShots[i].q > bq) { bq = clkShots[i].q; best = i; }
                if (best >= 0 && clkShots[best].b > clkShots[best].a) {
                    long fc = std::max((long)floor(clkLastBe) + 1, clkCompLastFc + 1);   // un cuadro que el haz todavía no empezó
                    clkComp[clkCompN++] = { clkShots[best].a, clkShots[best].b, (float)missEx, fc }; clkCompLastFc = fc; clkCompDone++;
                }
            }
        }
        // Un refresco perdido suelto no mueve el ciclo: el monitor repite la franja anterior y el barrido sigue en
        // orden (el cuadro dura un refresco más; el sonido absorbe esa diferencia). Saltar una franja, como en la 81
        // a la 84, agregaba una franja sin luz al destello. Solo un parón de 2 refrescos o más (por tiempo) mueve el ciclo.
        if (locked && sysHz > 0 && dt * sysHz >= 2.5 && dt < 0.1) lostRef = std::min(subLen - 1, (int)floor(dt * sysHz + 0.5) - 1);
        // Un refresco perdido aislado ya no pausa el barrido: desde la versión 81 el ciclo sigue el reloj del monitor y
        // solo falta una franja durante un cuadro (1/60 s), invisible. La pausa (imagen a brillo completo 2 s) cambiaba
        // el brillo de la pantalla cada vez y se notaba mucho. Solo se pausa si se pierden más de 5 en un segundo.
        if (missUse) {
            static double missT[6] = {}; static int missI = 0; static DWORD ringLock = 0;
            if (ringLock != gLockT) { ringLock = gLockT; for (double& m : missT) m = 0; missI = 0; }
            missT[missI] = t; missI = (missI + 1) % 6;
            bool cluster = t - missT[missI] < 1.0 && missT[missI] > 0;   // el sexto anterior fue hace menos de 1 s
            static DWORD lastIso = 0;
            if (cluster) { if (badBeat == 0) logf("Refrescos perdidos seguidos (%d, intervalo %.1f ms): barrido en pausa\n", missN, dt * 1000); badBeat = (int)(sysHz * 2); }
            else if (GetTickCount() - lastIso > 2000) { lastIso = GetTickCount(); logf("Refresco perdido (%d, intervalo %.1f ms): aislado, el barrido sigue\n", missN, dt * 1000); }
        }
        else if (badBeat > 0) badBeat--;
        if (dt < 0.002) Sleep(1); // si el controlador ignora la sincronía vertical, no saturar el procesador
        if (gPendNew) { EnterCriticalSection(&gMsgCs); gMsg = gPendMsg; gMsgUntil = gPendUntil; gPendNew = false; LeaveCriticalSection(&gMsgCs); }
        if (t - statT >= 1.0) {
            double el = t - statT; statT = t;
            if (gLoaded && !gMsg.empty() && GetTickCount() < gMsgUntil) setTitle(gMsg.c_str());
            else if (!gMsg.empty()) { gMsg.clear(); if (!gStats) setTitle(); }
            if (gStats && gLoaded && gMsg.empty()) {
                wchar_t st[200];
                wchar_t hz[60]; if (gBeamK && gBeamClk) swprintf(hz, 60, T(L" · barrido ×%.2f (reloj propio)"), (double)gBeamKf); else if (gBeamK) swprintf(hz, 60, T(L" · barrido ×%d"), gBeamK); else hz[0] = 0;
                wchar_t ra[40]; if (gRunAhead) swprintf(ra, 40, T(L" − %d cuadro%ls adelantado%ls"), (int)gRunAhead, gRunAhead > 1 ? L"s" : L"", gRunAhead > 1 ? L"s" : L""); else ra[0] = 0;
                swprintf(st, 200, T(L"%.1f cuadros/s · monitor %.1f Hz%ls · núcleo %.1f ms%ls · retraso del programa %.0f ms%ls · sonido %.0f ms · %ux%u"), emuFrames / el, presents / el, hz, (double)gCoreMs, gThreaded ? T(L" (hilo aparte)") : L"", gLatMs, ra, ringMs(), gDW, gDH);
                setTitle(st); gStatsOv = st;
            }
            if (++logEvery % 10 == 0 && gLoaded)
                { logf("juego %.2f c/s · presentaciones %.2f/s (monitor %.1f Hz, la más larga %.1f ms) · núcleo %.1f ms (máx %.1f)%s · tarjeta %.1f ms (máx %.1f) · sonido %.0f ms · cortes %ld · desbordes %ld · cuadros extra %ld · saltados %ld · sonido %s · imagen %ux%u · refrescos perdidos %d\n",
                     emuFrames / el, presents / el, sysHz, dtMax * 1000.0, (double)gCoreMs, (double)gCoreMsMax, gThreaded ? " (hilo)" : "", gGpuMsN ? gGpuMsSum / gGpuMsN : 0.0, gGpuMsMax, ringMs(), (long)gUnderruns, (long)gOverflows, catchups, skips, gAudOk ? "ok" : "sin dispositivo", gDW, gDH, gMissN - gMissLog); gMissLog = gMissN;
                  gGpuMsSum = 0; gGpuMsMax = 0; gGpuMsN = 0; gCoreMsMax = 0; dtMax = 0;
                  static long clipLog = 0; if (clkClip < clipLog) clipLog = 0; if (clkOn) { static long compLog = 0; if (clkCompDone < compLog) compLog = 0;
                    static long vrrLog = 0; if (gVrrEv < vrrLog) vrrLog = 0;
                    logf("F8 con reloj propio: %ld esperas del haz en 10 s · anticipación %d vueltas · %ld refrescos perdidos o alargados compensados%s\n", clkClip - clipLog, clkLag + 2, clkCompDone - compLog,
                         gVrrEv - vrrLog >= 20 && !vrrPace ? " · muchos refrescos alargados en fracciones: ¿G-SYNC o FreeSync encendidos? F8 necesita frecuencia fija" : ""); vrrLog = gVrrEv;
                    if (vrrPace) { logf("F8 con G-SYNC o FreeSync: %.2f Hz, %s · %ld presentaciones tarde · %ld replaneadas\n", 1.0 / vrrP, vrrState == 1 ? "confirmada" : "comprobando", vrrLate, vrrResched); vrrLate = 0; vrrResched = 0; } clipLog = clkClip; compLog = clkCompDone; } else clipLog = 0; }
            {   // diagnóstico por segundo: tras salir de la cámara lenta, o si se presenta menos de la mitad de los refrescos
                double pr = presents / el;
                bool low = gLoaded && sysHz > 1 && pr < 0.9 * sysHz && !IsIconic(gWnd) && GetForegroundWindow() == gWnd;
                if (gLoaded && (GetTickCount() < gDiagUntil || low) && gDiagLines < 600) {
                    char dm[200]; diagMem(dm, sizeof(dm)); gDiagLines++;
                    double np = presents > 0 ? presents : 1;
                    logf("diag: juego %.1f c/s · presentaciones %.1f/s · más larga %.1f ms · núcleo %.1f ms%s · tarjeta %.2f ms · por vuelta: espera %.2f, dibujo %.2f, presentar %.2f ms · cadena %.2f ms por cuadro · %s%s\n",
                         emuFrames / el, pr, dtMax1 * 1000.0, (double)gCoreMs, gThreaded ? " (hilo)" : "", gGpuMsN ? gGpuMsSum / gGpuMsN : 0.0,
                         gTWait / np, gTDraw / np, gTPres / np, gNProc ? gTProc / gNProc : 0.0, dm, gSlowMo ? " · cámara lenta" : "");
                }
                if (gLoaded && (GetTickCount() < gDiagUntil || low) && gDiagLines < 600 && gCqFrames > 0) {
                    std::string c; double tot = 0; char b[96];
                    for (int k = 0; k < gCqAccN; k++) { double ms = gCqAcc[k] / gCqFrames; tot += ms; snprintf(b, sizeof(b), "%s%s %.2f", c.empty() ? "" : ", ", gCqAccNm[k], ms); c += b; }
                    logf("diag: cadena en la tarjeta por cuadro: %.2f ms (%s) · %d cuadros medidos\n", tot, c.c_str(), gCqFrames);
                }
                for (int k = 0; k < gCqAccN; k++) gCqAcc[k] = 0; gCqFrames = 0;
                dtMax1 = 0; gTWait = gTProc = gTDraw = gTPres = 0; gNProc = 0;
            }
            emuFrames = 0; presents = 0;
        }
    }
done:
    if (gCoreHung) { logf("Cierre con el núcleo colgado\n"); if (gLog) fflush(gLog); ExitProcess(0); }
    unloadCore();   // antes de cerrar el hilo de emulación: la N64 se cierra en él
    emuClose();
    audioClose();
    if (gSdlOk) SDL_Quit();
    timeEndPeriod(1);
    if (gLog) fclose(gLog);
    return 0;
}
