// Retro Perceptual: ventana de mandos.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ ventana de mandos
static HWND gPadWin = nullptr, gPadInfo = nullptr, gDeadLbl = nullptr, gDeadTb = nullptr, gDpadChk = nullptr, gDosCombo = nullptr;
enum { ID_PDEAD = 400, ID_PDPAD = 401, ID_PDOS = 402 };
static void syncPads() {
    if (!gPadWin) return;
    std::wstring info = T(L"Mandos detectados:");
    int n = 0;
    for (auto& p : gPads) if (p.gc) { const char* nm = SDL_GameControllerName(p.gc); if (!nm) nm = "mando"; info += L"\n  • " + std::wstring(nm, nm + strlen(nm)); n++; }
    if (!n) info += T(L"\n  (ninguno; también puedes usar el teclado)");
    SetWindowTextW(gPadInfo, info.c_str());
    wchar_t b[120]; swprintf(b, 120, T(L"Zona muerta de las palancas: %d %%"), (int)lroundf(gDead * 100));
    SetWindowTextW(gDeadLbl, b);
    SendMessageW(gDeadTb, TBM_SETPOS, TRUE, lroundf(gDead * 100));
    swprintf(b, 120, T(L"La palanca izquierda también mueve la cruceta (%ls)"), T(CORES[gSys].name));
    SetWindowTextW(gDpadChk, b);
    SendMessageW(gDpadChk, BM_SETCHECK, gStickDpad[gSys] ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(gDosCombo, CB_SETCURSEL, gDosPad, 0);
}
static LRESULT CALLBACK padProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_HSCROLL: if ((HWND)l == gDeadTb) { gDead = (float)SendMessageW(gDeadTb, TBM_GETPOS, 0, 0) / 100.0f; syncPads(); } return 0;
    case WM_COMMAND:
        if (LOWORD(w) == ID_PDPAD) gStickDpad[gSys] = SendMessageW(gDpadChk, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (LOWORD(w) == ID_PDOS && HIWORD(w) == CBN_SELCHANGE) {
            gDosPad = (int)SendMessageW(gDosCombo, CB_GETCURSEL, 0, 0);
            if (gLoaded && gSys == SYS_PC) { core.set_controller_port_device(0, dosPadDevice(0)); core.set_controller_port_device(1, dosPadDevice(1)); }
        }
        return 0;
    case WM_CLOSE: saveCfg(); ShowWindow(h, SW_HIDE); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static void showPads() {
    mouseCapture(false);
    if (!gPadWin) {
        HINSTANCE hi = GetModuleHandleW(nullptr);
        WNDCLASSW wc{}; wc.lpfnWndProc = padProc; wc.hInstance = hi; wc.lpszClassName = L"RetroPercMandos";
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        UINT dpi = GetDpiForWindow(gWnd); auto S = [dpi](int v) { return MulDiv(v, dpi, 96); };
        gPadWin = CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName, T(L"Mandos"), WS_CAPTION | WS_SYSMENU,
                                  CW_USEDEFAULT, CW_USEDEFAULT, S(440), S(470), gWnd, nullptr, hi, nullptr);
        if (!gFont) { NONCLIENTMETRICSW nm{}; nm.cbSize = sizeof(nm); SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0);
                      nm.lfMessageFont.lfHeight = -S(13); gFont = CreateFontIndirectW(&nm.lfMessageFont); }
        auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, int x, int y, int ww, int hh, int id) {
            HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | st, S(x), S(y), S(ww), S(hh), gPadWin, (HMENU)(INT_PTR)id, hi, nullptr);
            SendMessageW(c, WM_SETFONT, (WPARAM)gFont, TRUE); return c; };
        int y = 10;
        gPadInfo = mk(L"STATIC", L"", 0, 14, y, 400, 54, 0); y += 62;
        gDeadLbl = mk(L"STATIC", L"", 0, 14, y, 400, 18, 0); y += 20;
        gDeadTb = mk(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 8, y, 404, 28, ID_PDEAD);
        SendMessageW(gDeadTb, TBM_SETRANGE, TRUE, MAKELPARAM(0, 40)); y += 32;
        mk(L"STATIC", T(L"Súbela si el personaje se mueve solo (palanca gastada); bájala si sientes que la palanca tarda en responder."), 0, 14, y, 400, 34, 0); y += 42;
        gDpadChk = mk(L"BUTTON", L"", BS_AUTOCHECKBOX | WS_TABSTOP, 14, y, 400, 22, ID_PDPAD); y += 26;
        mk(L"STATIC", T(L"Útil en juegos que solo usan la cruceta. Se guarda por sistema."), 0, 14, y, 400, 18, 0); y += 30;
        mk(L"STATIC", T(L"Mando en DOS (se aplica al momento)"), 0, 14, y, 400, 18, 0); y += 20;
        gDosCombo = mk(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 14, y, 396, 200, ID_PDOS);
        for (auto t : DOSPAD_NAMES) SendMessageW(gDosCombo, CB_ADDSTRING, 0, (LPARAM)T(t));
        y += 32;
        mk(L"STATIC", T(L"Cada juego de DOS esperaba un periférico distinto: elige el que el juego pide en su programa de instalación "
                      L"o de configuración (SETUP, INSTALL). Joystick para juegos de carreras o arcade, ThrustMaster para "
                      L"simuladores de vuelo, ratón para aventuras gráficas.\n\nPlayStation: L1 + R1 + Select alterna el modo analógico del DualShock."),
           0, 14, y, 400, 120, 0);
    }
    syncPads();
    ShowWindow(gPadWin, SW_SHOW); SetForegroundWindow(gPadWin);
}
