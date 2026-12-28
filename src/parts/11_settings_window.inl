static void refitFull();   // en 13_main_window
// Retro Perceptual: ventana de ajustes.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ ventana de ajustes
static HWND gSet = nullptr;
enum { ID_CABLE = 100, ID_TB = 200, ID_CRAWL = 300, ID_ASPECT = 301, ID_RESET = 302, ID_SYS = 303, ID_COMB = 304, ID_BEAM = 305, ID_SCALE = 306, ID_COLOR = 307, ID_ILACE = 308, ID_SVM = 309, ID_PRESET = 310, ID_GUN = 311, ID_EYE = 312, ID_DEC = 313, ID_ABL = 314, ID_SETUP = 315, ID_AHEAD = 316, ID_HALO = 317, ID_TVMODEL = 318, ID_SNES1 = 319, ID_PCMON = 320, ID_SVGA = 321, ID_GRILLE = 322, ID_KNOBRESET = 323, ID_KNOBSYS = 324, ID_HDR = 325, ID_TAIL = 326, ID_COMBAD = 327, ID_ADV = 328, ID_WIRES = 329, ID_BEAMCLK = 330, ID_OLDCRAWL = 331 };
struct Slider { const wchar_t* name; float* v; float lo, hi, step; const wchar_t* unit; HWND tb, lbl; };
static Slider gSl[20] = {
    { L"Ancho de banda del brillo (en RGB, de cada canal)", &cfg.bwY, 2.0f, 10.0f, 0.1f, L"MHz" },
    { L"Ancho de banda del color", &cfg.bwC, 0.4f, 2.5f, 0.05f, L"MHz" },
    { L"Gamma del tubo", &cfg.gamma, 2.0f, 2.8f, 0.05f, L"" },
    { L"Foco del haz (horizontal)", &cfg.focus, 0.0f, 0.8f, 0.02f, L"" },
    { L"Suavidad vertical", &cfg.vert, 0.2f, 0.9f, 0.01f, L"" },
    { L"Realce de bordes del televisor en 2.5 MHz (+1 = centro del control; de -8 a +5.1)", &cfg.peak, -8.0f, 5.1f, 0.1f, L"dB" },
    { L"Ensanchamiento del haz con el brillo (estimado)", &cfg.bloom, 0.0f, 1.0f, 0.05f, L"" },
    { L"Trampa de color en el brillo (± ; típica 0.31, más ancha = menos puntos)", &cfg.notch, 0.2f, 1.5f, 0.01f, L"MHz" },
    { L"Brillo con el barrido del haz (menos brillo = emisión más corta de cada punto)", &cfg.gain, 0.4f, 1.0f, 0.05f, L"" },
    { L"Sobrebarrido de la tele (bordes fuera del cristal; típico 0.05 a 0.10)", &cfg.overscan, 0.0f, 0.12f, 0.01f, L"" },
    { L"Tamaño de la tele", &gView.tvIn, 12.0f, 36.0f, 1.0f, L"pulgadas" },
    { L"Distancia del sofá a la tele", &gView.sofaM, 1.0f, 4.0f, 0.1f, L"m" },
    { L"Tamaño de tu monitor", &gView.monIn, 10.0f, 40.0f, 0.5f, L"pulgadas" },
    { T(L"Distancia de tus ojos al monitor"), &gView.deskCm, 30.0f, 150.0f, 5.0f, L"cm" },
    { L"Tinte de la tele (perilla; − hacia morado, + hacia verde; los chips dan ±50)", &cfg.tint, -50.0f, 50.0f, 1.0f, L"°" },
    { L"Intensidad de la modulación de velocidad (estimada; el único dato, 2.2 mm, da 0.21 en 27\")", &cfg.svmUs, 0.05f, 0.30f, 0.01f, L"µs" },
    { L"Brillo de la tele (perilla; nivel del negro)", &gBri, -20.0f, 20.0f, 1.0f, L"IRE" },
    { L"Contraste de la tele (perilla; corriente del haz)", &gCon, 50.0f, 150.0f, 1.0f, L"%" },
    { L"Blanco en HDR (brillo del blanco de la imagen)", &gHdrWhite, 80.0f, 480.0f, 10.0f, L"nits" },
    { L"Curiosidad, no es física: persistencia del fósforo multiplicada (×1 = dato medido; vuelve a ×1 al abrir el programa)", &gTailMul, 0.0f, 8.0f, 0.25f, L"×" },   // compilación 134: nunca se guarda
};
static HWND gBeamChk = nullptr, gScale = nullptr, gColor = nullptr, gIlace = nullptr, gSvm = nullptr, gGun = nullptr, gEye = nullptr, gDec = nullptr, gAbl = nullptr, gSetup = nullptr, gAhead = nullptr, gHalo = nullptr, gTail = nullptr, gSnes1 = nullptr, gGrille = nullptr, gKnobReset = nullptr, gKnobSys = nullptr;
static HWND gHdrChk = nullptr, gHdrLbl = nullptr;   // salida HDR (experimental, compilación 111)
static HWND gTvSel = nullptr, gTvLbl = nullptr, gMonSel = nullptr, gSvgaSel = nullptr, gTvGrid = nullptr;
// Vista simple de F3 (compilación 139): solo lo que cambia la experiencia; lo demás, detrás de «Avanzado…». Cada tele
// trae sus valores de fábrica igual que siempre: solo dejan de estar a la vista. La ventana se arma entera (vista
// avanzada) y la simple esconde el resto y apila lo suyo en una columna.
static HWND gWiresChk = nullptr, gBeamClkChk = nullptr, gOldCrawlChk = nullptr;
static HWND gMonLbl = nullptr, gCableLbl = nullptr, gAspectLbl = nullptr, gAheadLbl = nullptr, gResetBtn = nullptr, gAdvBtn = nullptr;
struct F3Pos { HWND h; RECT r; };
static std::vector<F3Pos> gF3Pos;   // posición de cada control en la vista avanzada
static SIZE gF3AdvSize{}, gF3SimpleSize{};
static void applyF3View() {
    if (!gSet || gF3Pos.empty()) return;
    for (auto& p : gF3Pos) {
        INT_PTR sx = (INT_PTR)GetPropW(p.h, L"rp_sx"), sy = (INT_PTR)GetPropW(p.h, L"rp_sy");
        bool inSimple = sx && sy;
        if (gF3Adv) { SetWindowPos(p.h, nullptr, p.r.left, p.r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); ShowWindow(p.h, SW_SHOW); }
        else if (inSimple) { SetWindowPos(p.h, nullptr, (int)sx - 1, (int)sy - 1, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); ShowWindow(p.h, SW_SHOW); }
        else ShowWindow(p.h, SW_HIDE);
    }
    SetWindowTextW(gAdvBtn, gF3Adv ? T(L"Vista simple") : T(L"Avanzado…"));
    SIZE z = gF3Adv ? gF3AdvSize : gF3SimpleSize;
    SetWindowPos(gSet, nullptr, 0, 0, z.cx, z.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    InvalidateRect(gSet, nullptr, TRUE);
}
// ¿Cambió el usuario a mano algo que el perfil de tele había fijado en esta consola?
static bool tvModified() {
    if (tvOwn(gTvModel) || !isTvSlot(slotOf(gSys))) return false;
    Cfg t = cfg; applyTv(t, slotOf(gSys), gTvModel);
    return t.dec != cfg.dec || t.color != cfg.color || t.comb != cfg.comb || t.svm != cfg.svm || t.gun != cfg.gun ||
           fabsf(t.spotK - cfg.spotK) > 1e-3f || fabsf(t.peak - cfg.peak) > 1e-3f || fabsf(t.overscan - cfg.overscan) > 1e-3f ||
           t.setup != cfg.setup || t.combAd != cfg.combAd || fabsf(t.bwC - cfg.bwC) > 0.01f || fabsf(t.svmUs - cfg.svmUs) > 0.005f || fabsf(gView.tvIn - TV_MODELS[gTvModel].inches) > 0.01f;
}
// La lista de teles de F3 dice, para la imagen que hay ahora en pantalla, cómo sale la rejilla de cada una, y la línea
// de abajo da el detalle de la elegida (compilación 137). El alto sale del último cuadro; sin cuadro todavía, del monitor.
static void refreshTvGrille() {
    if (!gSet || !gTvSel || !IsWindow(gTvSel)) return;
    if (SendMessageW(gTvSel, CB_GETDROPPEDSTATE, 0, 0)) return;   // con la lista abierta no se rehace
    double H = gGrilleTubeH;
    if (H < 100) { MONITORINFO mi{ sizeof(mi) }; if (GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTONEAREST), &mi)) H = mi.rcMonitor.bottom - mi.rcMonitor.top; }
    int sel = (int)SendMessageW(gTvSel, CB_GETCURSEL, 0, 0);
    SendMessageW(gTvSel, WM_SETREDRAW, FALSE, 0);
    SendMessageW(gTvSel, CB_RESETCONTENT, 0, 0);
    HDC dc = GetDC(gTvSel); HGDIOBJ old = SelectObject(dc, (HGDIOBJ)SendMessageW(gTvSel, WM_GETFONT, 0, 0)); int wMax = 0;
    for (int i = 0; i < TV_MODEL_COUNT; i++) {
        int s = tvGrilleState(i, H, nullptr, nullptr, nullptr);
        wchar_t t[300]; swprintf(t, 300, L"%ls  ·  %ls", T(TV_MODELS[i].name),
            s == 2 ? T(L"rejilla nítida") : s == 1 ? T(L"rejilla visible") : T(L"rejilla solo con lupa"));
        SendMessageW(gTvSel, CB_ADDSTRING, 0, (LPARAM)t);
        SIZE z; if (GetTextExtentPoint32W(dc, t, (int)wcslen(t), &z)) wMax = std::max(wMax, (int)z.cx);
    }
    SelectObject(dc, old); ReleaseDC(gTvSel, dc);
    SendMessageW(gTvSel, CB_SETDROPPEDWIDTH, wMax + 24, 0);
    SendMessageW(gTvSel, CB_SETCURSEL, sel >= 0 ? sel : gTvModel, 0);
    SendMessageW(gTvSel, WM_SETREDRAW, TRUE, 0); InvalidateRect(gTvSel, nullptr, TRUE);
    if (!gTvGrid) return;
    double pf; int pd, minH, s = tvGrilleState(gTvModel, H, &pf, &pd, &minH);
    wchar_t t[400];
    if (gTvModel == 0)
        swprintf(t, 400, T(L"Imagen de %.0f líneas: tele hipotética, rejilla de apertura de %.2f mm, ajustada a 3 píxeles por terna (un píxel por color). Cambia con el tamaño de la imagen."), H, pf);
    else if (gTvModel == TV_HYPO_SLOT)
        swprintf(t, 400, T(L"Imagen de %.0f líneas: Commodore 1084S hipotético, ranuras de %.2f mm, ajustadas a 3 píxeles por terna y 6 de alto. Cambia con el tamaño de la imagen."), H, pf);
    else if (TV_MASKS[gTvModel].slot == 2)
        swprintf(t, 400, s ? T(L"Imagen de %.0f líneas: máscara de puntos, filas a %.2f píxeles (dibujadas a %d): rejilla visible. Se dibuja desde %d líneas.")
                           : T(L"Imagen de %.0f líneas: máscara de puntos, filas a %.2f píxeles (%d): no cabe, rejilla solo con la lupa. Se dibuja desde %d líneas."),
                 H, pf, pd, minH);
    else
        swprintf(t, 400, s == 2 ? T(L"Imagen de %.0f líneas: %.2f píxeles por terna, dibujada a %d: píxeles enteros por color, rejilla nítida. Se dibuja desde %d líneas.")
                       : s == 1 ? T(L"Imagen de %.0f líneas: %.2f píxeles por terna, dibujada a %d: rejilla visible, sin alinear con los píxeles. Se dibuja desde %d líneas.")
                                : T(L"Imagen de %.0f líneas: %.2f píxeles por terna (%d): no cabe, rejilla solo con la lupa. Se dibuja desde %d líneas."),
                 H, pf, pd, minH);
    SetWindowTextW(gTvGrid, t);
}
static void updateTvLabel() {
    if (!gTvLbl) return;
    SetWindowTextW(gTvLbl, tvModified() ? T(L"Tele (marca y modelo) — modificada a mano: vuelve a elegirla para restaurarla")
                                         : T(L"Tele (marca y modelo: ajusta todo lo que depende de la tele, en todas las consolas)"));
}
static HWND gCable = nullptr, gCrawl = nullptr, gAspect = nullptr, gSysLbl = nullptr, gComb = nullptr, gCombAd = nullptr;
static HFONT gFont = nullptr;
static void syncSettings() {
    if (!gSet) return;
    bool pc = gSys == SYS_PC, cga = pc && gPcMon == PCM_CGACOMP, vga = pc && !cga;
    wchar_t t[200]; swprintf(t, 200, T(L"Sistema: %ls%ls"), T(CORES[gSys].name),
        cga ? T(L" — tarjeta CGA por compuesto") : pc ? T(L" — monitor de PC (cable RGB)") : gSys == SYS_ARC ? T(L" — monitor de arcade (RGB, 15 kHz)") : gSys == SYS_NAO ? T(L" — monitor de arcade (RGB, 31 kHz)") : T(L" — televisor"));
    SetWindowTextW(gSysLbl, t);
    // la tele es para las consolas y el monitor para la PC: el que no aplica queda en gris
    static int listFor = -1; int want = pc ? 1 : 0;
    if (listFor != want) {
        SendMessageW(gCable, CB_RESETCONTENT, 0, 0);
        if (pc) for (auto x : { T(L"RGB (cable del monitor)"), T(L"Compuesto (salida de la tarjeta CGA a una tele)") }) SendMessageW(gCable, CB_ADDSTRING, 0, (LPARAM)x);
        else for (auto x : { T(L"Compuesto (lo que veía casi todo el mundo en casa)"), L"S-Video", T(L"RGB (monitor de estudio)"),
                             T(L"RF, señal de 45 dB (consola por coaxial)"), T(L"RF, señal de 35 dB"), T(L"RF, señal de 29 dB"), T(L"RF, señal de 25 dB (canal lejano)") })
            SendMessageW(gCable, CB_ADDSTRING, 0, (LPARAM)x);   // versión 98: la calidad de la señal RF también aquí, no solo en el menú
        listFor = want;
    }
    EnableWindow(gCable, !pc && !isArcadeSys(gSys));
    for (int i = 0; i < PCM_COUNT; i++) if (PCM_ORDER[i] == gPcMon) SendMessageW(gMonSel, CB_SETCURSEL, i, 0);
    EnableWindow(gMonSel, pc);
    SendMessageW(gSvgaSel, CB_SETCURSEL, (gLoaded && gSys == SYS_PC && gSvgaNow >= 0) ? gSvgaNow : gDosSvga, 0); EnableWindow(gSvgaSel, pc && PC_MONS[gPcMon].card == 0);
    // el punto sale de datos en todos los casos: en la tele, medido; en el monitor de PC, del ajuste típico (RAR)
    bool tube = true;
    gSl[3].name = tube ? T(L"Tamaño del punto (variación de un tubo a otro; 1 = medido)") : T(L"Foco del haz (horizontal)");
    gSl[3].v = tube ? &cfg.spotK : &cfg.focus; gSl[3].lo = tube ? 0.8f : 0.0f; gSl[3].hi = tube ? 1.2f : 0.8f;
    SendMessageW(gSl[3].tb, TBM_SETRANGE, TRUE, MAKELPARAM(0, lroundf((gSl[3].hi - gSl[3].lo) / gSl[3].step)));
    // Con el punto medido, el ensanchamiento sale de la ley de 3/8 y este control pasa a ser su tamaño mínimo (compilación 125)
    gSl[6].name = tube ? T(L"Tamaño mínimo del haz con poca corriente (estimado; fracción del tamaño en blanco)") : T(L"Ensanchamiento del haz con el brillo (estimado)");
    gSl[6].v = tube ? &cfg.spotMin : &cfg.bloom; gSl[6].lo = tube ? 0.25f : 0.0f; gSl[6].hi = tube ? 0.65f : 1.0f; gSl[6].step = tube ? 0.01f : 0.05f;
    SendMessageW(gSl[6].tb, TBM_SETRANGE, TRUE, MAKELPARAM(0, lroundf((gSl[6].hi - gSl[6].lo) / gSl[6].step)));
    EnableWindow(gSl[6].tb, TRUE); EnableWindow(gGun, !vga);
    SendMessageW(gEye, BM_SETCHECK, gView.on ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(gHdrChk, BM_SETCHECK, gHdrOn ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(gSl[18].tb, gHdrOn);
    {   wchar_t b[300];
        if (!gHdrOn) swprintf(b, 300, L"%ls", T(L"(apagada: la imagen sale en SDR, como siempre)"));
        else if (gHdrActive) swprintf(b, 300, T(L"activa: blanco %.0f nits, pico %.0f nits (lo que informa el monitor)"), gHdrWhite, hdrPeakNits());
        else if (!gHdrAvail) swprintf(b, 300, L"%ls", T(L"Windows no tiene el HDR encendido en este monitor: sigue en SDR"));
        else swprintf(b, 300, L"%ls", T(L"no se pudo activar (mira registro.txt): sigue en SDR"));
        SetWindowTextW(gHdrLbl, b); }
    for (int i = 10; i < 14; i++) EnableWindow(gSl[i].tb, gView.on && (i >= 12 || !vga));   // con monitor de PC no hay sofá
    SendMessageW(gGun, CB_SETCURSEL, cfg.gun, 0);
    SendMessageW(gHalo, BM_SETCHECK, cfg.halo ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gHalo, tube);
    SendMessageW(gTail, BM_SETCHECK, cfg.tail ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gTail, tube); EnableWindow(gSl[19].tb, tube && cfg.tail);
    SendMessageW(gBeamClkChk, BM_SETCHECK, gBeamClock ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(gOldCrawlChk, BM_SETCHECK, gOldCrawl ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(gWiresChk, BM_SETCHECK, gWires ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gWiresChk, gTvModel == 0 && gGrilleOn && !pc);
    SendMessageW(gGrille, BM_SETCHECK, gGrilleOn ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gGrille, tube && gSys != SYS_PC);
    SendMessageW(gSnes1, BM_SETCHECK, cfg.snes1 ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gSnes1, gSys == SYS_SNES);
    SendMessageW(gAhead, CB_SETCURSEL, cfg.ahead, 0); EnableWindow(gAhead, !pc && gSys != SYS_N64 && gSys != SYS_PS2 && gSys != SYS_GC && gSys != SYS_DC && gSys != SYS_NAO && gSys != SYS_VID);
    SendMessageW(gSetup, BM_SETCHECK, cfg.setup ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gSetup, isTV(gSys));
    SendMessageW(gAbl, BM_SETCHECK, cfg.abl ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gAbl, tube);
    SendMessageW(gTvSel, CB_SETCURSEL, gTvModel, 0); EnableWindow(gTvSel, !pc); updateTvLabel();
    SendMessageW(gDec, CB_SETCURSEL, cfg.dec, 0); EnableWindow(gDec, tube && !cga && cfg.cable != 2);
    gSl[0].name = vga ? T(L"Ancho de banda del monitor (cada canal)") : T(L"Ancho de banda del brillo (en RGB, de cada canal)");
    gSl[0].lo = vga ? 8.0f : 2.0f; gSl[0].hi = vga ? 60.0f : 10.0f; gSl[0].step = vga ? 0.5f : 0.1f;
    SendMessageW(gSl[0].tb, TBM_SETRANGE, TRUE, MAKELPARAM(0, lroundf((gSl[0].hi - gSl[0].lo) / gSl[0].step)));
    bool composite = cga || (!pc && cfg.cable == 0);
    EnableWindow(gSl[1].tb, !vga); EnableWindow(gCrawl, !pc); EnableWindow(gSl[5].tb, !vga && cfg.cable != 2);
    bool md = gSys == SYS_MD;   // fase fija en cada línea: el peine no sirve (la tele usaba muesca)
    EnableWindow(gComb, !pc && !md && cfg.cable == 0); EnableWindow(gSl[7].tb, composite && (cga || md || !cfg.comb || cfg.combAd));
    SendMessageW(gComb, CB_SETCURSEL, (cga || md) ? 0 : cfg.comb, 0);
    SendMessageW(gCombAd, BM_SETCHECK, cfg.combAd ? BST_CHECKED : BST_UNCHECKED, 0); EnableWindow(gCombAd, !pc && !md && !cga && cfg.cable == 0 && cfg.comb);
    EnableWindow(gSvm, !pc);
    EnableWindow(gSl[15].tb, !pc && cfg.svm);
    if (!gGameKnobs) { gBri = cfg.bri; gCon = cfg.con; }
    gSl[16].name = gGameKnobs ? T(L"Brillo de la tele (perilla; nivel del negro) · de este juego") : T(L"Brillo de la tele (perilla; nivel del negro) · del sistema");
    gSl[17].name = gGameKnobs ? T(L"Contraste de la tele (perilla; corriente del haz) · de este juego") : T(L"Contraste de la tele (perilla; corriente del haz) · del sistema");
    EnableWindow(gKnobReset, gLoaded && gGameKnobs); EnableWindow(gKnobSys, gLoaded && gGameKnobs);
    SendMessageW(gSvm, BM_SETCHECK, cfg.svm ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(gSl[4].tb, false);   // la suavidad vertical sale del punto del haz
    EnableWindow(gSl[8].tb, cfg.beam != 0);
    SendMessageW(gBeamChk, BM_SETCHECK, cfg.beam ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(gScale, gSys == SYS_PS1 || gSys == SYS_N64 || gSys == SYS_PS2);
    SendMessageW(gColor, CB_SETCURSEL, cfg.color, 0);
    SendMessageW(gIlace, BM_SETCHECK, cfg.ilaceTv ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(gIlace, gSys == SYS_PS1 || gSys == SYS_N64 || gSys == SYS_PS2);
    EnableWindow(gSl[9].tb, !vga);
    EnableWindow(gSl[14].tb, !vga && cfg.cable != 2);
    SendMessageW(gScale, CB_SETCURSEL, cfg.scale == 4 ? 2 : cfg.scale == 2 ? 1 : 0, 0);
    SendMessageW(gCable, CB_SETCURSEL, pc ? (cga ? 1 : 0) : (cfg.rf ? 3 + std::clamp(cfg.rfq, 0, 3) : cfg.cable), 0);
    for (auto& s : gSl) {
        if (*s.v < s.lo) *s.v = s.lo; if (*s.v > s.hi) *s.v = s.hi;
        SendMessageW(s.tb, TBM_SETPOS, TRUE, (LPARAM)lroundf((*s.v - s.lo) / s.step));
        int dec = s.step >= 0.999f ? 0 : s.step >= 0.099f ? 1 : 2;   // tantos decimales como el paso del control
        wchar_t b[160]; swprintf(b, 160, L"%ls: %.*f %ls", T(s.name), dec, *s.v, T(s.unit)); SetWindowTextW(s.lbl, b);
    }
    SendMessageW(gCrawl, BM_SETCHECK, cfg.crawl ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(gAspect, CB_RESETCONTENT, 0, 0);
    bool snes = isRetro2D(gSys);
    SendMessageW(gAspect, CB_ADDSTRING, 0, (LPARAM)(snes ? T(L"Píxel real de la consola (8:7; 32:35 en el modo de 320 de Mega Drive)") : T(L"4:3, como llenaba la pantalla")));
    SendMessageW(gAspect, CB_ADDSTRING, 0, (LPARAM)(snes ? T(L"Estirar a 4:3") : T(L"Píxel cuadrado (sin estirar)")));
    if (gSys == SYS_PS2 || gSys == SYS_GC)
        SendMessageW(gAspect, CB_ADDSTRING, 0, (LPARAM)T(L"16:9 (juego panorámico; tele 4:3 con modo 16:9, como las Sony WEGA FV)"));
    else if (cfg.aspect > 1) cfg.aspect = 0;
    SendMessageW(gAspect, CB_SETCURSEL, cfg.aspect, 0);
}
// Cambia el monitor de la PC. Pasar a CGA o salir de ella cambia la tarjeta emulada: el juego se reinicia.
static void setPcMonitor(int mon) {
    if (mon == gPcMon || mon < 0 || mon >= PCM_COUNT) return;
    bool cardChange = strcmp(pcMachine(mon), pcMachine(gPcMon)) != 0;
    if (cardChange && gLoaded && gSys == SYS_PC &&
        MessageBoxW(gSet ? gSet : gWnd, PC_MONS[mon].card == 3 ? T(L"Para usar la tarjeta EGA hay que reiniciar el juego (se pierde lo que no hayas guardado). ¿Continuar?")
                                       : PC_MONS[mon].card ? T(L"Para usar la tarjeta CGA hay que reiniciar el juego (se pierde lo que no hayas guardado). ¿Continuar?")
                                                 : T(L"Para volver a la tarjeta VGA hay que reiniciar el juego (se pierde lo que no hayas guardado). ¿Continuar?"),
                    APPNAME, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    gCfgSys[slotOf(gSys)] = cfg;
    gPcMon = mon;
    cfg = gCfgSys[slotOf(gSys)];
    resetKeepChoices(cfg, slotOf(gSys));   // versión 95: el monitor nuevo llega con sus valores de fábrica
    pcPreset(cfg, mon);
    // con un juego de DOS abierto, el monitor queda guardado para ese juego; sin juego, es el general
    if (gLoaded && gSys == SYS_PC && !gSvgaKey.empty()) {
        wchar_t b[8]; swprintf(b, 8, L"%d", mon); WritePrivateProfileStringW(L"monitor_por_juego", gSvgaKey.c_str(), b, iniPath().c_str()); }
    else gPcMonGen = mon;
    saveCfg();
    if (cardChange && gLoaded && gSys == SYS_PC) { std::wstring p = gRomPath; loadGame(p); }
}
static LRESULT CALLBACK setProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_COMMAND || m == WM_HSCROLL) gDrawDirty = true;   // un ajuste cambió: volver a dibujar
    switch (m) {
    case WM_HSCROLL:
        for (auto& s : gSl) if (s.tb && (HWND)l == s.tb) { *s.v = s.lo + s.step * (float)SendMessageW(s.tb, TBM_GETPOS, 0, 0); }
        if ((HWND)l == gSl[16].tb || (HWND)l == gSl[17].tb) {
            if (gLoaded) { gGameKnobs = true; saveKnobs(); }        // con un juego abierto, quedan para ese juego
            else { cfg.bri = gBri; cfg.con = gCon; saveCfg(); }    // sin juego, son las del sistema
        }
        syncSettings(); return 0;
    case WM_COMMAND:
        if (LOWORD(w) == ID_CABLE && HIWORD(w) == CBN_SELCHANGE) {
            infoFlash();
            int sel = (int)SendMessageW(gCable, CB_GETCURSEL, 0, 0);
            if (gSys != SYS_PC && !isArcadeSys(gSys)) { cfg.rf = sel >= 3; cfg.cable = sel >= 3 ? 0 : sel; if (sel >= 3) cfg.rfq = sel - 3; saveCfg(); }
            syncSettings(); setTitle(); updateMenu();
        }
        if (LOWORD(w) == ID_SVGA && HIWORD(w) == CBN_SELCHANGE) {
            int sel = std::clamp((int)SendMessageW(gSvgaSel, CB_GETCURSEL, 0, 0), 0, SVGA_COUNT - 1);
            bool game = gLoaded && gSys == SYS_PC && !gSvgaKey.empty();
            if (sel != (game ? gSvgaNow : gDosSvga)) {
                bool restart = game;
                if (!restart || MessageBoxW(gSet, T(L"La tarjeta queda guardada para este juego y el juego se reinicia (se pierde lo que no hayas guardado). ¿Continuar?"),
                                            APPNAME, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    // con un juego abierto, la tarjeta queda guardada para ese juego; sin juego, es la general
                    if (game) { wchar_t b[8]; swprintf(b, 8, L"%d", sel); WritePrivateProfileStringW(L"tarjeta_por_juego", gSvgaKey.c_str(), b, iniPath().c_str()); }
                    else { gDosSvga = sel; saveCfg(); }
                    if (restart) { std::wstring p = gRomPath; loadGame(p); }
                }
            }
            syncSettings();
        }
        if (LOWORD(w) == ID_PCMON && HIWORD(w) == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(gMonSel, CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < PCM_COUNT && gSys == SYS_PC) setPcMonitor(PCM_ORDER[sel]);
            syncSettings(); setTitle(); updateMenu();
        }
        if (LOWORD(w) == ID_ASPECT && HIWORD(w) == CBN_SELCHANGE) { cfg.aspect = (int)SendMessageW(gAspect, CB_GETCURSEL, 0, 0); saveCfg(); }
        if (LOWORD(w) == ID_COMB && HIWORD(w) == CBN_SELCHANGE) { cfg.comb = (int)SendMessageW(gComb, CB_GETCURSEL, 0, 0); syncSettings(); }
        if (LOWORD(w) == ID_SCALE && HIWORD(w) == CBN_SELCHANGE) {
            int i = (int)SendMessageW(gScale, CB_GETCURSEL, 0, 0); int x = i == 2 ? 4 : i == 1 ? 2 : 1;
            if (x != cfg.scale) {
                // la PS2 solo la aplica al arrancar el juego
                if (gSys == SYS_PS2 && gLoaded && MessageBoxW(gSet, T(L"En PlayStation 2 la resolución interna se aplica al reiniciar el juego (se pierde lo que no hayas guardado). ¿Reiniciar ahora?"),
                                                              APPNAME, MB_YESNO | MB_ICONQUESTION) != IDYES) { syncSettings(); return 0; }
                cfg.scale = x; gVarDirty = true; saveCfg(); logf("Resolución interna (%ls): %dx\n", CORES[gSys].name, x);
                if (gSys == SYS_PS2 && gLoaded) { std::wstring p = gRomPath; loadGame(p); }
            }
        }
        if (LOWORD(w) == ID_COLOR && HIWORD(w) == CBN_SELCHANGE) { cfg.color = (int)SendMessageW(gColor, CB_GETCURSEL, 0, 0); saveCfg(); }
        if (LOWORD(w) == ID_ILACE) { cfg.ilaceTv = SendMessageW(gIlace, BM_GETCHECK, 0, 0) == BST_CHECKED; gVarDirty = true; saveCfg(); }
        if (LOWORD(w) == ID_BEAM) { cfg.beam = SendMessageW(gBeamChk, BM_GETCHECK, 0, 0) == BST_CHECKED; syncSettings(); refitFull(); }
        if (LOWORD(w) == ID_HDR) { gHdrOn = SendMessageW(gHdrChk, BM_GETCHECK, 0, 0) == BST_CHECKED; gHdrRecheck = true; saveCfg(); syncSettings(); gDrawDirty = true; }
        if (LOWORD(w) == ID_EYE) { gView.on = SendMessageW(gEye, BM_GETCHECK, 0, 0) == BST_CHECKED; syncSettings(); saveCfg(); }
        if (LOWORD(w) == ID_HALO) { cfg.halo = SendMessageW(gHalo, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); }
        if (LOWORD(w) == ID_TAIL) { cfg.tail = SendMessageW(gTail, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); syncSettings(); }
        if (LOWORD(w) == ID_KNOBRESET) { gGameKnobs = false; saveKnobs(); gBri = cfg.bri; gCon = cfg.con; syncSettings(); }
        if (LOWORD(w) == ID_KNOBSYS) { cfg.bri = gBri; cfg.con = gCon; gGameKnobs = false; saveKnobs(); saveCfg(); syncSettings(); }
        if (LOWORD(w) == ID_OLDCRAWL) { gOldCrawl = SendMessageW(gOldCrawlChk, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); logf("Reptación de antes: %s\n", gOldCrawl ? "sí" : "no"); }
        if (LOWORD(w) == ID_BEAMCLK) { gBeamClock = SendMessageW(gBeamClkChk, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); logf("F8 con reloj propio: %s\n", gBeamClock ? "sí" : "no"); }
        if (LOWORD(w) == ID_WIRES) { gWires = SendMessageW(gWiresChk, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); gDrawDirty = true; }
        if (LOWORD(w) == ID_GRILLE) { gGrilleOn = SendMessageW(gGrille, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); gDrawDirty = true; }
        if (LOWORD(w) == ID_SNES1) { cfg.snes1 = SendMessageW(gSnes1, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); }
        if (LOWORD(w) == ID_AHEAD && HIWORD(w) == CBN_SELCHANGE) { cfg.ahead = (int)SendMessageW(gAhead, CB_GETCURSEL, 0, 0); gRaFail = false; saveCfg(); }
        if (LOWORD(w) == ID_COMBAD) { cfg.combAd = SendMessageW(gCombAd, BM_GETCHECK, 0, 0) == BST_CHECKED; syncSettings(); updateTvLabel(); }
        if (LOWORD(w) == ID_SETUP) { cfg.setup = SendMessageW(gSetup, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); }
        if (LOWORD(w) == ID_ABL) { cfg.abl = SendMessageW(gAbl, BM_GETCHECK, 0, 0) == BST_CHECKED; saveCfg(); }
        if (LOWORD(w) == ID_TVMODEL && (HIWORD(w) == CBN_SELCHANGE || HIWORD(w) == CBN_SELENDOK)) {
            infoFlash();   // SELENDOK: también al volver a elegir la misma
            // la tele es la misma para todas las consolas: se aplica a todas de una vez
            gTvModel = std::clamp((int)SendMessageW(gTvSel, CB_GETCURSEL, 0, 0), 0, TV_MODEL_COUNT - 1);
            gCfgSys[slotOf(gSys)] = cfg;
            for (int k = 0; k < CFG_COUNT; k++) {
                if (isTvSlot(k)) resetKeepChoices(gCfgSys[k], k);   // versión 95: la tele nueva llega con sus valores de fábrica
                applyTv(gCfgSys[k], k, gTvModel);
            }
            cfg = gCfgSys[slotOf(gSys)];
            gView.tvIn = !tvOwn(gTvModel) ? TV_MODELS[gTvModel].inches : 27.0f;
            syncSettings(); saveCfg(); refreshTvGrille();
        }
        if (LOWORD(w) == ID_ADV) { gF3Adv = !gF3Adv; applyF3View(); saveCfg(); }
        if (LOWORD(w) == ID_DEC && HIWORD(w) == CBN_SELCHANGE) { cfg.dec = (int)SendMessageW(gDec, CB_GETCURSEL, 0, 0); saveCfg(); }
        if (LOWORD(w) == ID_GUN && HIWORD(w) == CBN_SELCHANGE) { cfg.gun = (int)SendMessageW(gGun, CB_GETCURSEL, 0, 0); saveCfg(); }
        if (LOWORD(w) == ID_SVM) { cfg.svm = SendMessageW(gSvm, BM_GETCHECK, 0, 0) == BST_CHECKED; syncSettings(); }
        if (LOWORD(w) == ID_CRAWL) cfg.crawl = SendMessageW(gCrawl, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (LOWORD(w) == ID_RESET) { gTailMul = 1.0f; gVarDirty = gVarDirty || cfg.scale != 1; cfg = defaultsFor(slotOf(gSys)); applyTv(cfg, slotOf(gSys), gTvModel); if (gSys == SYS_PC) pcPreset(cfg, gPcMon); syncSettings(); setTitle(); updateMenu(); }
        updateTvLabel();
        return 0;
    case WM_CLOSE: saveCfg(); ShowWindow(h, SW_HIDE); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void showSettings() {
    mouseCapture(false);
    if (!gSet) {
        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSW wc{}; wc.lpfnWndProc = setProc; wc.hInstance = hi; wc.lpszClassName = L"RetroPercAjustes";
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        UINT dpi = GetDpiForWindow(gWnd); auto S = [dpi](int v) { return MulDiv(v, dpi, 96); };
        gSet = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, T(L"Ajustes de imagen"), WS_CAPTION | WS_SYSMENU,
                               CW_USEDEFAULT, CW_USEDEFAULT, S(870), S(600), gWnd, nullptr, hi, nullptr);
        NONCLIENTMETRICSW nm{}; nm.cbSize = sizeof(nm); SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0);
        nm.lfMessageFont.lfHeight = -S(13); gFont = CreateFontIndirectW(&nm.lfMessageFont);
        int xo = 0;   // dos columnas: la ventana cabe en pantallas de poca altura
        const int CW = 500;   // ancho real de cada columna (versión 98: antes 400; los textos en inglés no cabían)
        auto X = [&](int v) { return v * CW / 400; };
        int y = 10, yLeft = 0;
        // textos que no caben en una línea (sobre todo en inglés): van en dos y lo de abajo baja (versión 98)
        HDC mdc = GetDC(gSet); HGDIOBJ mOld = SelectObject(mdc, gFont);
        auto tooWide = [&](const wchar_t* t, int avail) { SIZE sz{}; GetTextExtentPoint32W(mdc, t, (int)wcslen(t), &sz); return sz.cx > S(avail); };
        auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, int x, int yy, int ww, int hh, int id) {
            bool chk = !wcscmp(cls, L"BUTTON") && (st & 0xF) == BS_AUTOCHECKBOX, stat = !wcscmp(cls, L"STATIC") && txt[0];
            if ((chk && tooWide(txt, X(ww) - 24)) || (stat && hh <= 18 && tooWide(txt, X(ww) - 4))) { if (chk) st |= BS_MULTILINE | BS_TOP; hh += 17; y += 17; }
            HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | st, S(X(x + xo)), S(yy), S(X(ww)), S(hh), gSet, (HMENU)(INT_PTR)id, hi, nullptr);
            SendMessageW(c, WM_SETFONT, (WPARAM)gFont, TRUE); return c; };
        gSysLbl = mk(L"STATIC", L"", 0, 14, y, 400, 18, ID_SYS); y += 26;
        gTvLbl = mk(L"STATIC", T(L"Tele (marca y modelo: ajusta todo lo que depende de la tele, en todas las consolas)"), 0, 14, y, 400, 18, 0); y += 20;
        gTvSel = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 300, ID_TVMODEL);
        for (int i = 0; i < TV_MODEL_COUNT; i++) SendMessageW(gTvSel, CB_ADDSTRING, 0, (LPARAM)T(TV_MODELS[i].name));
        y += 28;
        gTvGrid = mk(L"STATIC", L"", 0, 14, y, 400, 34, 0); y += 40;
        gMonLbl = mk(L"STATIC", T(L"Monitor de PC (juegos de DOS: punto, ancho de banda y tamaño de cada modelo)"), 0, 14, y, 400, 18, 0); y += 20;
        gMonSel = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 300, ID_PCMON);
        for (int i = 0; i < PCM_COUNT; i++) SendMessageW(gMonSel, CB_ADDSTRING, 0, (LPARAM)T(PC_MONS[PCM_ORDER[i]].name));
        y += 30;
        gSvgaSel = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 300, ID_SVGA);
        for (int i = 0; i < SVGA_COUNT; i++) SendMessageW(gSvgaSel, CB_ADDSTRING, 0, (LPARAM)T(SVGA_NAMES[i]));
        y += 36;
        gCableLbl = mk(L"STATIC", T(L"Cable"), 0, 14, y, 400, 18, 0); y += 20;
        gCable = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_CABLE);
        y += 32;

        gComb = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_COMB);
        SendMessageW(gComb, CB_ADDSTRING, 0, (LPARAM)T(L"Separador de compuesto: filtro de muesca (tele típica)"));
        SendMessageW(gComb, CB_ADDSTRING, 0, (LPARAM)T(L"Separador de compuesto: filtro peine de 2 líneas (gama alta de los 90)"));
        SendMessageW(gComb, CB_ADDSTRING, 0, (LPARAM)T(L"Separador de compuesto: filtro peine de 3 líneas (teles de los 2000)"));
        y += 32;
        gCombAd = mk(L"BUTTON", T(L"Peine adaptable: donde la línea vecina tiene otro color, usa la muesca (solo documentado en la XBR48)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_COMBAD); y += 32;
        mk(L"STATIC", T(L"Color del tubo (fósforos y blanco de la tele)"), 0, 14, y, 400, 18, 0); y += 20;
        gColor = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_COLOR);
        for (auto t : { T(L"Neutro (los colores tal cual, en tu monitor)"), T(L"Tele japonesa: blanco D93 de 9300 K (lo que veían los artistas en Japón)"),
                        T(L"Tele americana de norma: blanco D65 de 6500 K"), T(L"Tele de consumo típica: blanco 9300 K+27 MPCD (muchas teles de EE. UU. y Japón)"),
                        T(L"RCA ColorTrak de 1989, medida: fósforos y blanco de 9300 K de una tele real"),
                        T(L"Fósforos de 1953 (RCA CT-100): blanco del iluminante C; el verde y el rojo duran casi dos campos") })
            SendMessageW(gColor, CB_ADDSTRING, 0, (LPARAM)t);
        y += 32;
        mk(L"STATIC", T(L"Cañón del tubo (tamaño del punto medido en un tubo de 27\")"), 0, 14, y, 400, 18, 0); y += 20;
        gGun = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_GUN);
        for (auto t : { T(L"Típico: punto de 2.30 × 3.49 mm en blanco (ancho × alto)"), T(L"Mejorado (teles nítidas de los 90): 1.94 × 3.44 mm") })
            SendMessageW(gGun, CB_ADDSTRING, 0, (LPARAM)t);
        y += 32;
        mk(L"STATIC", T(L"Decodificador de color de la tele (compuesto y S-Video)"), 0, 14, y, 400, 18, 0); y += 20;
        gDec = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_DEC);
        for (auto t : { T(L"Norma NTSC (matriz de estudio)"), T(L"Tele japonesa (chip Sony CXA2025AS, eje de Japón: R-Y a 95°)"),
                        T(L"Tele americana (chip Sony CXA2025AS, eje de EE. UU.: R-Y a 112°)"),
                        T(L"Sanyo LA7610 (RCA de los 90): R-Y a 104° × 0.90"), T(L"Philips TDA837x/884x, matriz de EE. UU.: B-Y a −10°, R-Y a 100°"),
                        T(L"Sanyo LA76814 (teles económicas desde 1999): R-Y a 105° × 0.90"), T(L"Panasonic AN5308NK: casi de norma (R-Y a 88°)"),
                        T(L"Toshiba TB1253AN (JVC serie D, 2001): R-Y a 105° × 0.89"),
                        T(L"RCA ColorTrak de 1989, medida: R-Y a 97° × 0.90, G-Y a 257°"),
                        T(L"Demodulador I/Q de 1953 (RCA CT-100): ejes de norma, I hasta 1.5 MHz y Q hasta 0.5 MHz"),
                        T(L"Sony CXA1870S (Trinitron de 13\" y 20\", 1996): R-Y a 112° × 0.80") })
            SendMessageW(gDec, CB_ADDSTRING, 0, (LPARAM)t);
        y += 32;
        gSetup = mk(L"BUTTON", T(L"Tele americana con el negro en 7.5 IRE (las consolas sacaban 0: los grises muy oscuros se hunden)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_SETUP); y += 28;
        gIlace = mk(L"BUTTON", T(L"Imágenes entrelazadas (480i) campo a campo, como la tele (sin peines al moverse)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_ILACE); y += 30;
        auto mkSlider = [&](int i) {
            std::wstring probe = std::wstring(i == 16 ? T(L"Brillo de la tele (perilla; nivel del negro) · de este juego")
                                            : i == 17 ? T(L"Contraste de la tele (perilla; corriente del haz) · de este juego") : T(gSl[i].name))
                                 + L": -000.00 " + T(gSl[i].unit);
            bool two = tooWide(probe.c_str(), X(396));
            gSl[i].lbl = mk(L"STATIC", L"", 0, 14, y, 400, two ? 35 : 18, 0); y += two ? 37 : 20;
            gSl[i].tb = mk(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 8, y, 404, 24, ID_TB + i);
            SendMessageW(gSl[i].tb, TBM_SETRANGE, TRUE, MAKELPARAM(0, lroundf((gSl[i].hi - gSl[i].lo) / gSl[i].step)));
            y += 32; };
        mkSlider(14);
        mkSlider(16); mkSlider(17);
        gKnobReset = mk(L"BUTTON", T(L"Volver a los del sistema"), BS_PUSHBUTTON | WS_TABSTOP, 14, y, 196, 26, ID_KNOBRESET);
        gKnobSys = mk(L"BUTTON", T(L"Usar estos en todo el sistema"), BS_PUSHBUTTON | WS_TABSTOP, 214, y, 196, 26, ID_KNOBSYS); y += 34;
        for (int i = 0; i < 10; i++) {
            if (i == 6) { yLeft = y; xo = 430; y = 10; }   // segunda columna
            if (i == 4 || i == 6) continue;   // suavidad vertical y ensanchamiento: los fija el punto medido del haz (siempre gris)
            if (i == 8) { gBeamChk = mk(L"BUTTON", T(L"Barrido del haz (experimental): cada punto emite cuando pasa el haz (mejor en pantalla completa, 120 Hz o más)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_BEAM); y += 28; }
            mkSlider(i);
        }
        gSvm = mk(L"BUTTON", T(L"Modulación de velocidad del haz (SVM, teles de los 90): bordes más definidos"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_SVM); y += 28;
        mkSlider(15);
        gHalo = mk(L"BUTTON", T(L"Halación del vidrio (3.5 %: el negro junto a lo brillante no era del todo negro)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_HALO); y += 28;
        gTail = mk(L"BUTTON", T(L"Cola del fósforo (verde y azul: lo que se mueve deja una estela tenue sobre lo oscuro)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_TAIL); y += 28;
        mkSlider(19);
        gGrille = mk(L"BUTTON", T(L"Rejilla de fósforo: la máscara de cada tubo (franjas en las Sony, ranuras en las demás; se apaga si no cabe)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_GRILLE); y += 28;
        gWiresChk = mk(L"BUTTON", T(L"Hilos amortiguadores (tele hipotética de rejilla): las dos líneas finas que sostienen la rejilla de un Trinitron"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_WIRES); y += 28;
        gBeamClkChk = mk(L"BUTTON", T(L"F8 con reloj propio (prueba): el haz sigue al tiempo real y un refresco perdido no repite una franja"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_BEAMCLK); y += 28;
        gOldCrawlChk = mk(L"BUTTON", T(L"Reptación de antes (estética, no exacta): fase de color de la beta 4 en PlayStation, Saturn, PC Engine y 480i"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_OLDCRAWL); y += 28;
        gSnes1 = mk(L"BUTTON", T(L"Super Nintendo de 1 chip (1CHIP, desde 1995): sin la estela del chip de video de la de 2 chips"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_SNES1); y += 28;
        gAbl = mk(L"BUTTON", T(L"Limitador de corriente (ABL): una pantalla casi toda clara se ve más apagada"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_ABL); y += 28;
        gCrawl = mk(L"BUTTON", T(L"Movimiento de puntos del color, cuadro a cuadro (como la tele)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_CRAWL); y += 30;
        gAspectLbl = mk(L"STATIC", T(L"Proporción"), 0, 14, y, 400, 18, 0); y += 20;
        gAspect = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_ASPECT);
        y += 34;
        mk(L"STATIC", T(L"Resolución interna (PlayStation, Nintendo 64 y PlayStation 2)"), 0, 14, y, 400, 18, 0); y += 20;
        gScale = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_SCALE);
        for (auto t : { T(L"1× nativa (como era)"), T(L"2× (bordes 3D más suaves; cable y tele de siempre)"), T(L"4× (bordes 3D aún más suaves; cable y tele de siempre)") }) SendMessageW(gScale, CB_ADDSTRING, 0, (LPARAM)t);
        y += 38;
        gAheadLbl = mk(L"STATIC", T(L"Adelanto de cuadros (quita el retraso propio del juego; cuesta más proceso)"), 0, 14, y, 400, 18, 0); y += 20;
        gAhead = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_AHEAD);
        for (auto t : { T(L"Sin adelanto (como la consola)"), T(L"1 cuadro (la mayoría de los juegos de NES, Mega Drive y PS1)"), T(L"2 cuadros (muchos juegos de Super Nintendo)") })
            SendMessageW(gAhead, CB_ADDSTRING, 0, (LPARAM)t);
        y += 34;
        // compilación 122: si lo que falta no cabe en la altura de la pantalla, pasa a una tercera columna (si hay ancho)
        int yMid = 0, cols = 2;
        {   MONITORINFO mi{ sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTONEAREST), &mi);
            int availH = MulDiv(mi.rcWork.bottom - mi.rcWork.top, 96, (int)dpi) - 50;   // menos la barra de título
            int availW = MulDiv(mi.rcWork.right - mi.rcWork.left, 96, (int)dpi);
            const int rest = 28 + 26 + 22 + 5 * 52 + 4 + 28 + 14 + 34;   // ojo, HDR, aviso, 5 deslizadores, botón (y textos en dos líneas)
            if (y + rest > availH && X(430 * 3 + 10) + 20 <= availW) { yMid = y; xo = 860; y = 10; cols = 3; }
        }
        gEye = mk(L"BUTTON", T(L"Experimental: desenfoque del ojo desde el sofá (apagado; suele verse más borroso que la tele)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_EYE); y += 28;
        gHdrChk = mk(L"BUTTON", T(L"Experimental, sin probar en un monitor HDR real: salida HDR (solo con el HDR de Windows encendido; la rejilla se ve entera también en el blanco)"), BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_HDR); y += 26;
        gHdrLbl = mk(L"STATIC", T(L"Windows no tiene el HDR encendido en este monitor: sigue en SDR"), 0, 34, y, 380, 18, 0); y += 22;
        mkSlider(18);
        for (int i = 10; i < 14; i++) mkSlider(i);
        y += 4;
        gResetBtn = mk(L"BUTTON", T(L"Valores de fábrica (de esta consola, con la tele elegida)"), BS_PUSHBUTTON | WS_TABSTOP, 14, y, 396, 28, ID_RESET);
        y += 34;
        gAdvBtn = mk(L"BUTTON", T(L"Vista simple"), BS_PUSHBUTTON | WS_TABSTOP, 14, y, 396, 28, ID_ADV);
        y += 28;
        // listas desplegadas tan anchas como su texto más largo (la elegida sigue cortada en el cuadro)
        for (HWND cb : { gTvSel, gMonSel, gSvgaSel, gCable, gComb, gColor, gGun, gDec, gAspect, gScale, gAhead }) {
            int n = (int)SendMessageW(cb, CB_GETCOUNT, 0, 0), wmax = 0; wchar_t tb[400];
            for (int k = 0; k < n; k++) { if (SendMessageW(cb, CB_GETLBTEXTLEN, k, 0) >= 400) continue; SendMessageW(cb, CB_GETLBTEXT, k, (LPARAM)tb);
                SIZE sz{}; GetTextExtentPoint32W(mdc, tb, (int)wcslen(tb), &sz); wmax = std::max(wmax, (int)sz.cx); }
            SendMessageW(cb, CB_SETDROPPEDWIDTH, std::max(wmax + S(24), S(X(396))), 0);
        }
        SelectObject(mdc, mOld); ReleaseDC(gSet, mdc);
        // tamaño justo para el contenido, y dentro del área visible del monitor
        RECT r{ 0, 0, S(X(430 * cols + 10)), S(std::max({ y, yLeft, yMid }) + 14) };
        AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_TOOLWINDOW);
        int ww = r.right - r.left, wh = r.bottom - r.top;
        MONITORINFO mi{ sizeof(mi) }; GetMonitorInfoW(MonitorFromWindow(gWnd, MONITOR_DEFAULTTONEAREST), &mi);
        RECT wa = mi.rcWork; RECT pw; GetWindowRect(gWnd, &pw);
        int px = std::clamp((int)pw.left + 40, (int)wa.left, std::max((int)wa.left, (int)wa.right - ww));
        int py = std::clamp((int)pw.top + 40, (int)wa.top, std::max((int)wa.top, (int)wa.bottom - wh));
        SetWindowPos(gSet, nullptr, px, py, ww, wh, SWP_NOZORDER | SWP_NOACTIVATE);
        // vista simple: guarda dónde quedó cada control y arma la columna corta
        gF3Pos.clear(); gF3AdvSize = { ww, wh };
        EnumChildWindows(gSet, [](HWND c, LPARAM) -> BOOL {
            if (GetParent(c) != gSet) return TRUE;
            RECT r; GetWindowRect(c, &r); MapWindowPoints(nullptr, gSet, (POINT*)&r, 2); gF3Pos.push_back({ c, r }); return TRUE; }, 0);
        {   std::vector<HWND> keep = { gSysLbl, gTvLbl, gTvSel, gTvGrid, gMonLbl, gMonSel, gSvgaSel, gCableLbl, gCable, gAspectLbl, gAspect,
                                       gSl[16].lbl, gSl[16].tb, gSl[17].lbl, gSl[17].tb, gKnobReset, gKnobSys, gEye, gBeamChk, gAheadLbl, gAhead, gResetBtn, gAdvBtn };
            int colW = S(X(430)), yS = S(10), prevTop = -1, prevY = 0, prevBottom = S(10);
            for (HWND c : keep) {
                auto it = std::find_if(gF3Pos.begin(), gF3Pos.end(), [&](const F3Pos& p) { return p.h == c; });
                if (it == gF3Pos.end()) continue;
                RECT r = it->r; int left = r.left - (r.left / colW) * colW, hgt = r.bottom - r.top;
                wchar_t cls[16]; GetClassNameW(c, cls, 16);
                int yy;
                if (r.top == prevTop) yy = prevY;   // misma fila que el anterior (los dos botones de las perillas)
                else yy = prevBottom;
                SetPropW(c, L"rp_sx", (HANDLE)(INT_PTR)(left + 1)); SetPropW(c, L"rp_sy", (HANDLE)(INT_PTR)(yy + 1));
                prevTop = r.top; prevY = yy;
                bool isLabel = !wcscmp(cls, L"Static") && hgt <= S(40) && c != gTvGrid && c != gSysLbl;
                prevBottom = std::max(prevBottom, yy + hgt + (isLabel ? S(2) : S(8)));
            }
            RECT rs{ 0, 0, S(X(430 + 10)), prevBottom + S(6) };
            AdjustWindowRectEx(&rs, WS_CAPTION | WS_SYSMENU, FALSE, WS_EX_TOOLWINDOW);
            gF3SimpleSize = { rs.right - rs.left, rs.bottom - rs.top };
        }
    }
    applyF3View();
    syncSettings();
    refreshTvGrille(); ShowWindow(gSet, SW_SHOW); SetForegroundWindow(gSet);
}
