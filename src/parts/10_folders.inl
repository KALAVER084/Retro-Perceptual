// Retro Perceptual: carpetas de juegos y BIOS.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

// ============================================================ carpetas de juegos y BIOS
// Juegos: una subcarpeta por sistema; un juego dentro de una de ellas se abre con ese sistema (las extensiones que
// comparten varios, como .cue, .bin, .zip o .iso, dejan de ser ambiguas). BIOS: todas en una carpeta; al abrir un juego
// se copian a donde las busca cada núcleo (la carpeta de datos). Por defecto en Documentos\Retro Perceptual; el
// usuario puede elegir otras y mover lo que ya tenga.
struct SysFolder { const wchar_t* name; int sys; };
static const SysFolder SYS_FOLDERS[] = {
    { L"Atari 2600", SYS_A26 }, { L"NES", SYS_NES }, { L"Super Nintendo", SYS_SNES }, { L"Mega Drive", SYS_MD },
    { L"32X", SYS_32X }, { L"PC Engine", SYS_PCE }, { L"Commodore 64", SYS_C64 }, { L"PlayStation", SYS_PS1 },
    { L"PlayStation 2", SYS_PS2 }, { L"Nintendo 64", SYS_N64 }, { L"Saturn", SYS_SAT }, { L"Dreamcast", SYS_DC },
    { L"GameCube", SYS_GC }, { L"Arcade", SYS_ARC }, { L"Naomi", SYS_NAO }, { L"DOS", SYS_PC } };
static std::wstring lowerW(std::wstring x) { for (auto& c : x) c = towlower(c); return x; }
static std::wstring defaultFolder(const wchar_t* sub) {
    PWSTR d = nullptr; std::wstring r;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &d))) r = std::wstring(d) + L"\\Retro Perceptual\\" + sub;
    if (d) CoTaskMemFree(d);
    if (r.empty()) r = gDataDir + L"\\" + sub;
    return r;
}
static void writeFolderNotes() {
    std::wstring t = gLang ? L"Put each console's BIOS here with its exact name; the program copies it where each core looks for it.\r\n\r\n"
        L"PlayStation: scph5501.bin (USA), scph5500.bin (Japan), scph5502.bin (Europe)\r\nPlayStation 2: your console's 4 MB .bin (e.g. SCPH-39001.bin)\r\n"
        L"Saturn: mpr-17933.bin (USA/Europe) or sega_101.bin (Japan)\r\nDreamcast (optional): dc_boot.bin, dc_flash.bin\r\n"
        L"Naomi / Atomiswave: naomi.zip, naomi2.zip, awbios.zip\r\nNeo Geo: neogeo.zip\r\nPC Engine CD: syscard3.pce\r\nFamicom Disk System: disksys.rom\r\n"
        L"GameCube: Dolphin's Sys folder (as a folder named Sys)\r\n"
      : L"Pon aquí el BIOS de cada consola con su nombre exacto; el programa lo copia a donde lo busca cada núcleo.\r\n\r\n"
        L"PlayStation: scph5501.bin (EE. UU.), scph5500.bin (Japón), scph5502.bin (Europa)\r\nPlayStation 2: el .bin de 4 MB de tu consola (por ejemplo SCPH-39001.bin)\r\n"
        L"Saturn: mpr-17933.bin (EE. UU./Europa) o sega_101.bin (Japón)\r\nDreamcast (opcional): dc_boot.bin, dc_flash.bin\r\n"
        L"Naomi / Atomiswave: naomi.zip, naomi2.zip, awbios.zip\r\nNeo Geo: neogeo.zip\r\nPC Engine CD: syscard3.pce\r\nFamicom Disk System: disksys.rom\r\n"
        L"GameCube: la carpeta Sys de Dolphin (como carpeta llamada Sys)\r\n";
    std::wstring f = gBiosDir + (gLang ? L"\\README.txt" : L"\\LEEME.txt");
    if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES) {
        FILE* h = _wfopen(f.c_str(), L"wb"); if (h) { std::string u = toUtf8(t); fwrite("\xEF\xBB\xBF", 1, 3, h); fwrite(u.data(), 1, u.size(), h); fclose(h); } }
}
static void ensureFolders() {
    SHCreateDirectoryExW(nullptr, gGamesDir.c_str(), nullptr); SHCreateDirectoryExW(nullptr, gBiosDir.c_str(), nullptr);
    for (auto& f : SYS_FOLDERS) CreateDirectoryW((gGamesDir + L"\\" + f.name).c_str(), nullptr);
    writeFolderNotes();
}
static void initFolders() {
    wchar_t b[MAX_PATH * 2];
    GetPrivateProfileStringW(L"carpetas", L"juegos", L"", b, MAX_PATH * 2, iniPath().c_str()); gGamesDir = b;
    GetPrivateProfileStringW(L"carpetas", L"bios", L"", b, MAX_PATH * 2, iniPath().c_str()); gBiosDir = b;
    if (gGamesDir.empty()) gGamesDir = defaultFolder(L"Juegos");
    if (gBiosDir.empty()) gBiosDir = defaultFolder(L"BIOS");
    ensureFolders();
    logf("Carpeta de juegos: %s\nCarpeta de BIOS: %s\n", toUtf8(gGamesDir).c_str(), toUtf8(gBiosDir).c_str());
}
// Sistema según la subcarpeta de la carpeta de juegos donde está el archivo (-1 si no está en ninguna)
static int sysFromFolder(const std::wstring& path) {
    if (gGamesDir.empty()) return -1;
    std::wstring p = lowerW(path), root = lowerW(gGamesDir) + L"\\";
    for (auto& c : p) if (c == L'/') c = L'\\';
    if (p.compare(0, root.size(), root) != 0) return -1;
    std::wstring rest = p.substr(root.size()); size_t sl = rest.find(L'\\'); if (sl == std::wstring::npos) return -1;
    std::wstring sub = rest.substr(0, sl);
    for (auto& f : SYS_FOLDERS) if (lowerW(f.name) == sub) return f.sys;
    return -1;
}
// Copia las BIOS de la carpeta de BIOS a donde las busca cada núcleo (solo si faltan o cambiaron de tamaño)
static void syncBios() {
    if (gBiosDir.empty()) return;
    auto copyIf = [](const std::wstring& from, const std::wstring& toDir, const std::wstring& name) {
        SHCreateDirectoryExW(nullptr, toDir.c_str(), nullptr);
        std::wstring to = toDir + L"\\" + name;
        WIN32_FILE_ATTRIBUTE_DATA a{}, b{};
        if (!GetFileAttributesExW(from.c_str(), GetFileExInfoStandard, &a)) return;
        if (GetFileAttributesExW(to.c_str(), GetFileExInfoStandard, &b) && a.nFileSizeLow == b.nFileSizeLow && a.nFileSizeHigh == b.nFileSizeHigh) return;
        if (CopyFileW(from.c_str(), to.c_str(), FALSE)) logf("BIOS copiada: %s\n", toUtf8(to).c_str());
    };
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((gBiosDir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::wstring n = fd.cFileName, l = lowerW(n), from = gBiosDir + L"\\" + n;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (l == L"sys" && GetFileAttributesW((gDataDir + L"\\dolphin-emu\\Sys\\GameSettings").c_str()) == INVALID_FILE_ATTRIBUTES) {
                SHCreateDirectoryExW(nullptr, (gDataDir + L"\\dolphin-emu").c_str(), nullptr);
                std::wstring f2 = from + L'\0', t2 = gDataDir + L"\\dolphin-emu\\Sys" + L'\0'; f2.push_back(0); t2.push_back(0);
                SHFILEOPSTRUCTW op{}; op.wFunc = FO_COPY; op.pFrom = f2.c_str(); op.pTo = t2.c_str();
                op.fFlags = FOF_NOCONFIRMATION | FOF_NOCONFIRMMKDIR | FOF_SILENT | FOF_NOERRORUI; SHFileOperationW(&op);
            }
            continue;
        }
        unsigned long long sz = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        if (l == L"dc_boot.bin" || l == L"dc_flash.bin" || l == L"dc_nvmem.bin" || l == L"naomi.zip" || l == L"naomi2.zip" || l == L"awbios.zip" ||
            l == L"airlbios.zip" || l == L"f355bios.zip" || l == L"f355dlx.zip" || l == L"segasp.zip") copyIf(from, gDataDir + L"\\dc", n);
        else if (l.size() > 4 && l.compare(l.size() - 4, 4, L".bin") == 0 && sz >= 4ull * 1024 * 1024) copyIf(from, gDataDir + L"\\pcsx2\\bios", n);
        else if (l == L"leeme.txt" || l == L"readme.txt") {}
        else copyIf(from, gDataDir, n);   // PlayStation, Saturn, Neo Geo, PC Engine CD, Disk System y demás: en la raíz
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
// Elegir carpeta con el diálogo de Windows
static bool pickFolder(HWND owner, const std::wstring& start, std::wstring& out) {
    IFileOpenDialog* d = nullptr; bool ok = false;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d)))) return false;
    DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    IShellItem* si = nullptr;
    if (SUCCEEDED(SHCreateItemFromParsingName(start.c_str(), nullptr, IID_PPV_ARGS(&si)))) { d->SetFolder(si); si->Release(); }
    if (SUCCEEDED(d->Show(owner))) {
        IShellItem* r = nullptr;
        if (SUCCEEDED(d->GetResult(&r))) { PWSTR p = nullptr; if (SUCCEEDED(r->GetDisplayName(SIGDN_FILESYSPATH, &p))) { out = p; CoTaskMemFree(p); ok = true; } r->Release(); }
    }
    d->Release(); return ok;
}
// Cambia una de las dos carpetas; si el usuario quiere, mueve lo que había en la anterior
static void changeFolder(HWND owner, bool games) {
    std::wstring& cur = games ? gGamesDir : gBiosDir;
    std::wstring nw; if (!pickFolder(owner, cur, nw)) return;
    while (nw.size() > 3 && (nw.back() == L'\\' || nw.back() == L'/')) nw.pop_back();
    if (lowerW(nw) == lowerW(cur)) return;
    if (lowerW(nw + L"\\").compare(0, cur.size() + 1, lowerW(cur + L"\\")) == 0) {
        MessageBoxW(owner, T(L"La carpeta nueva no puede estar dentro de la actual."), APPNAME, MB_ICONWARNING); return; }
    bool any = false;
    { WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((cur + L"\\*").c_str(), &fd);
      if (h != INVALID_HANDLE_VALUE) { do { std::wstring n = fd.cFileName; if (n == L"." || n == L"..") continue;
          if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { WIN32_FIND_DATAW f2; HANDLE h2 = FindFirstFileW((cur + L"\\" + n + L"\\*").c_str(), &f2);
              if (h2 != INVALID_HANDLE_VALUE) { do { std::wstring m = f2.cFileName; if (m != L"." && m != L"..") any = true; } while (!any && FindNextFileW(h2, &f2)); FindClose(h2); } }
          else { std::wstring l = lowerW(n); if (l != L"leeme.txt" && l != L"readme.txt") any = true; }
        } while (!any && FindNextFileW(h, &fd)); FindClose(h); } }
    int r = IDNO;
    if (any) {
        std::wstring q = std::wstring(T(L"¿Mover a la carpeta nueva todo lo que hay en la actual?\n\nActual: ")) + cur + T(L"\nNueva: ") + nw +
                         T(L"\n\nSí: se mueve todo.  No: la carpeta nueva queda vacía y lo de la actual se queda donde está.");
        r = MessageBoxW(owner, q.c_str(), APPNAME, MB_YESNOCANCEL | MB_ICONQUESTION);
        if (r == IDCANCEL) return;
    }
    SHCreateDirectoryExW(nullptr, nw.c_str(), nullptr);
    if (r == IDYES) {
        std::wstring from = cur + L"\\*" + L'\0', to = nw + L'\0'; from.push_back(0); to.push_back(0);
        SHFILEOPSTRUCTW op{}; op.hwnd = owner; op.wFunc = FO_MOVE; op.pFrom = from.c_str(); op.pTo = to.c_str();
        op.fFlags = FOF_NOCONFIRMMKDIR;   // con la ventana de progreso de Windows (y su pregunta si un archivo ya existe)
        if (SHFileOperationW(&op) != 0 || op.fAnyOperationsAborted) { MessageBoxW(owner, T(L"No se pudo mover todo; revisa las dos carpetas."), APPNAME, MB_ICONWARNING); }
        else {
            RemoveDirectoryW(cur.c_str());
            // los juegos recientes que estaban en la carpeta vieja ahora están en la nueva
            std::wstring oldP = lowerW(cur) + L"\\"; bool ch = false;
            for (auto& g : gRecent) if (lowerW(g).compare(0, oldP.size(), oldP) == 0) { g = nw + L"\\" + g.substr(oldP.size()); ch = true; }
            if (games && lowerW(gRomPath).compare(0, oldP.size(), oldP) == 0) gRomPath = nw + L"\\" + gRomPath.substr(oldP.size());
            if (ch) { saveRecents(); rebuildRecentMenu(); }
        }
    }
    cur = nw;
    WritePrivateProfileStringW(L"carpetas", games ? L"juegos" : L"bios", cur.c_str(), iniPath().c_str());
    ensureFolders();
    logf("Carpeta de %s cambiada a %s\n", games ? "juegos" : "BIOS", toUtf8(cur).c_str());
}
// Ventana "Carpetas": las dos rutas, con botones para cambiarlas, abrirlas o volver a la de fábrica
static HWND gFolWin = nullptr, gFolLbl[2] = {};
enum { ID_FOL_CHG = 600, ID_FOL_OPEN = 602, ID_FOL_DEF = 604 };
static void folUpdate() { if (gFolWin) { SetWindowTextW(gFolLbl[0], gGamesDir.c_str()); SetWindowTextW(gFolLbl[1], gBiosDir.c_str()); } }
static LRESULT CALLBACK folProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_COMMAND && HIWORD(w) == BN_CLICKED) {
        int id = LOWORD(w);
        if (id == ID_FOL_CHG || id == ID_FOL_CHG + 1) { changeFolder(h, id == ID_FOL_CHG); folUpdate(); }
        if (id == ID_FOL_OPEN || id == ID_FOL_OPEN + 1) ShellExecuteW(nullptr, L"open", (id == ID_FOL_OPEN ? gGamesDir : gBiosDir).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        if (id == ID_FOL_DEF || id == ID_FOL_DEF + 1) {
            bool games = id == ID_FOL_DEF; std::wstring& cur = games ? gGamesDir : gBiosDir;
            std::wstring def = defaultFolder(games ? L"Juegos" : L"BIOS");
            if (lowerW(def) != lowerW(cur)) {
                int r = MessageBoxW(h, (std::wstring(T(L"¿Volver a la carpeta de fábrica?\n")) + def + T(L"\n\nLo que hay en la actual se queda donde está.")).c_str(), APPNAME, MB_OKCANCEL | MB_ICONQUESTION);
                if (r == IDOK) { cur = def; WritePrivateProfileStringW(L"carpetas", games ? L"juegos" : L"bios", nullptr, iniPath().c_str()); ensureFolders(); folUpdate(); }
            }
        }
        return 0;
    }
    if (m == WM_CLOSE) { DestroyWindow(h); return 0; }
    if (m == WM_DESTROY) { gFolWin = nullptr; return 0; }
    return DefWindowProcW(h, m, w, l);
}
static void showFolders() {
    if (gFolWin) { SetForegroundWindow(gFolWin); return; }
    static bool reg = false;
    if (!reg) { WNDCLASSW wc{}; wc.lpfnWndProc = folProc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"RPFolders";
                wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); RegisterClassW(&wc); reg = true; }
    UINT dpi = GetDpiForWindow(gWnd); auto S = [&](int v) { return MulDiv(v, (int)dpi, 96); };
    RECT r{ 0, 0, S(620), S(230) }; AdjustWindowRectExForDpi(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0, dpi);
    gFolWin = CreateWindowExW(0, L"RPFolders", T(L"Carpetas de juegos y BIOS"), WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, gWnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    HFONT f = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    auto mk = [&](const wchar_t* cls, const wchar_t* t, DWORD st, int x, int y, int w, int h, int id) {
        HWND c = CreateWindowExW(0, cls, t, WS_CHILD | WS_VISIBLE | st, S(x), S(y), S(w), S(h), gFolWin, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
        SendMessageW(c, WM_SETFONT, (WPARAM)f, TRUE); return c; };
    for (int i = 0; i < 2; i++) {
        int y = 12 + i * 104;
        mk(L"STATIC", i == 0 ? T(L"Juegos (una subcarpeta por sistema: el juego se abre con el sistema de su carpeta)") : T(L"BIOS (se copian solas a donde las busca cada núcleo; ver LEEME.txt dentro)"), 0, 12, y, 596, 20, 0);
        gFolLbl[i] = mk(L"EDIT", L"", ES_READONLY | ES_AUTOHSCROLL | WS_BORDER, 12, y + 24, 596, 24, 0);
        mk(L"BUTTON", T(L"Cambiar…"), BS_PUSHBUTTON | WS_TABSTOP, 12, y + 56, 150, 28, ID_FOL_CHG + i);
        mk(L"BUTTON", T(L"Abrir carpeta"), BS_PUSHBUTTON | WS_TABSTOP, 172, y + 56, 150, 28, ID_FOL_OPEN + i);
        mk(L"BUTTON", T(L"Volver a la de fábrica"), BS_PUSHBUTTON | WS_TABSTOP, 332, y + 56, 190, 28, ID_FOL_DEF + i);
    }
    folUpdate();
}
static void openDialog() {
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW of{}; of.lStructSize = sizeof(of); of.hwndOwner = gWnd;
    static bool first = true;   // la primera vez en la sesión empieza en la carpeta de juegos
    if (first && !gGamesDir.empty()) { of.lpstrInitialDir = gGamesDir.c_str(); first = false; }
    of.lpstrFilter = T(L"Juegos compatibles\0*.sfc;*.smc;*.swc;*.fig;*.cue;*.chd;*.pbp;*.toc;*.ccd;*.m3u;*.n64;*.v64;*.z64;*.ndd;*.md;*.gen;*.smd;*.bin;*.68k;*.sgd;*.sms;*.nes;*.fds;*.unf;*.unif;*.zip;*.dosz;*.exe;*.com;*.bat;*.iso;*.img;*.ima;*.vhd;*.conf;*.gcm;*.gcz;*.rvz;*.ciso;*.gdi;*.cdi;*.a26;*.pce;*.sgx;*.32x;*.d64;*.t64;*.prg;*.crt;*.tap;*.g64;*.d81\0"
                     L"Super Nintendo (*.sfc;*.smc)\0*.sfc;*.smc;*.swc;*.fig\0"
                     L"PlayStation (*.cue;*.chd;*.pbp)\0*.cue;*.chd;*.pbp;*.toc;*.ccd;*.m3u\0"
                     L"Nintendo 64 (*.z64;*.n64;*.v64)\0*.z64;*.n64;*.v64;*.ndd\0"
                     L"DOS (*.zip;*.exe;*.com;*.bat;*.iso)\0*.zip;*.dosz;*.exe;*.com;*.bat;*.iso;*.img;*.ima;*.vhd;*.conf\0"
                     L"Todos los archivos\0*.*\0");
    of.lpstrFile = file; of.nMaxFile = MAX_PATH; of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    mouseCapture(false);
    if (GetOpenFileNameW(&of)) loadGame(file);
}
