// Retro Perceptual: grabadora de video (versión 104).
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).
//
// Grabar (Ctrl+F12) guarda lo que sale del núcleo, tal cual: cada cuadro que se muestra (o la marca de cuadro
// repetido) y el sonido. No pasa nada por la cadena mientras se juega, así que no cuesta fluidez y no depende de que
// el núcleo repita exacto (vale para todos los sistemas, también los de render por hardware y DOS).
// Exportar pasa esos cuadros, uno por uno y sin prisa, por la cadena de la tele con los ajustes de ese momento y a la
// resolución elegida (hasta 4K), y los manda a ffmpeg.exe (si está al lado del programa) junto con el sonido. Sin
// ffmpeg se guarda una secuencia de imágenes PNG y el sonido en WAV. Como la grabación es la salida del núcleo, la
// misma partida se puede exportar con otra tele, otro cable u otra resolución.
//
// Archivo .rpv: cabecera ("RPV1", versión, sistema, cuadros por segundo, frecuencia del sonido, nombre del juego) y
// después un registro por cuadro: tipo (0 cuadro normal RGBA, 1 cuadro de la tarjeta en su formato, 2 repetido),
// compresión (0 sin, 1 zlib), ancho, alto, formato DXGI, número de cuadro del juego (fase del color), tamaño sin
// comprimir y tamaño guardado. El sonido va aparte, en un .wav con el mismo nombre (16 bits, estéreo, a la frecuencia
// del núcleo).

enum { REC_SW = 0, REC_HW = 1, REC_DUP = 2 };
struct RecItem { uint8_t type; uint16_t w, h; uint32_t fmt; uint64_t frameNo; std::vector<uint8_t> data; };
static CRITICAL_SECTION gRecCs; static bool gRecCsInit = false;
static std::deque<RecItem> gRecQ; static std::vector<int16_t> gRecAud;
static HANDLE gRecThread = nullptr, gRecWake = nullptr; static volatile bool gRecStop = false;
static FILE* gRecF = nullptr; static FILE* gRecW = nullptr;
static std::wstring gRecPath; static uint64_t gRecFrames = 0, gRecBytes = 0, gRecAudFrames = 0, gRecForcedDup = 0;
static DWORD gRecT0 = 0; static unsigned gRecRate = 44100;
static ID3D11Texture2D* gRecStage = nullptr;
#define gExpRes gExpResIni   // resolución del video exportado: 0 tamaño de la ventana, 1 1080p, 2 1440p, 3 4K (por defecto)

static unsigned fmtBpp(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: case DXGI_FORMAT_R8G8B8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_TYPELESS:
    case DXGI_FORMAT_B8G8R8X8_UNORM: case DXGI_FORMAT_R10G10B10A2_UNORM: case DXGI_FORMAT_R10G10B10A2_TYPELESS: return 4;
    case DXGI_FORMAT_R16G16B16A16_FLOAT: case DXGI_FORMAT_R16G16B16A16_UNORM: case DXGI_FORMAT_R16G16B16A16_TYPELESS: return 8;
    default: return 0;
    }
}
static void recPush(RecItem&& it) {
    EnterCriticalSection(&gRecCs);
    // si el disco no da abasto (más de 4 s en cola), el cuadro se anota como repetido: el video no se desfasa del sonido
    if (gRecQ.size() > 240 && it.type != REC_DUP) { it.type = REC_DUP; it.data.clear(); gRecForcedDup++; }
    gRecQ.push_back(std::move(it));
    LeaveCriticalSection(&gRecCs);
    SetEvent(gRecWake);
}
static void recVideo(const uint32_t* rgba, unsigned w, unsigned h, unsigned stride) {
    if (!gRecOn || !w || !h) return;
    RecItem it; it.type = REC_SW; it.w = (uint16_t)w; it.h = (uint16_t)h; it.fmt = DXGI_FORMAT_R8G8B8A8_UNORM; it.frameNo = gFrameCount + 1;   // el cuadro en vivo se procesa después de contar el cuadro (fase del color)
    it.data.resize((size_t)w * h * 4);
    for (unsigned y = 0; y < h; y++) memcpy(&it.data[(size_t)y * w * 4], rgba + (size_t)y * stride, (size_t)w * 4);
    recPush(std::move(it));
}
static void recDup() {
    if (!gRecOn) return;
    RecItem it; it.type = REC_DUP; it.w = it.h = 0; it.fmt = 0; it.frameNo = gFrameCount + 1;   // el cuadro en vivo se procesa después de contar el cuadro (fase del color) recPush(std::move(it));
}
// cuadro de un núcleo con render por la tarjeta: se lee de vuelta de la copia (gHwCopy) en su propio formato
static void recHw(unsigned w, unsigned h, DXGI_FORMAT fmt) {
    if (!gRecOn || !gHwCopy) return;
    unsigned bpp = fmtBpp(fmt);
    if (!bpp) { static bool warned = false; if (!warned) { warned = true; logf("Grabadora: formato de cuadro %d no soportado; se graban cuadros repetidos\n", (int)fmt); } recDup(); return; }
    D3D11_TEXTURE2D_DESC sd{}; if (gRecStage) gRecStage->GetDesc(&sd);
    if (!gRecStage || sd.Width < w || sd.Height < h || sd.Format != fmt) {
        if (gRecStage) { gRecStage->Release(); gRecStage = nullptr; }
        D3D11_TEXTURE2D_DESC t{}; t.Width = w; t.Height = h; t.MipLevels = 1; t.ArraySize = 1; t.Format = fmt; t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_STAGING; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (FAILED(dev->CreateTexture2D(&t, nullptr, &gRecStage))) { gRecStage = nullptr; recDup(); return; }
    }
    RecItem it; it.type = REC_HW; it.w = (uint16_t)w; it.h = (uint16_t)h; it.fmt = (uint32_t)fmt; it.frameNo = gFrameCount + 1;   // el cuadro en vivo se procesa después de contar el cuadro (fase del color)
    it.data.resize((size_t)w * h * bpp);
    {   CtxLock L;
        D3D11_BOX b{ 0, 0, 0, w, h, 1 };
        ctx->CopySubresourceRegion(gRecStage, 0, 0, 0, 0, gHwCopy, 0, &b);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(ctx->Map(gRecStage, 0, D3D11_MAP_READ, 0, &m))) { recDup(); return; }
        for (unsigned y = 0; y < h; y++) memcpy(&it.data[(size_t)y * w * bpp], (const uint8_t*)m.pData + (size_t)y * m.RowPitch, (size_t)w * bpp);
        ctx->Unmap(gRecStage, 0);
    }
    recPush(std::move(it));
}
static void recAudio(const int16_t* d, size_t frames) {
    if (!gRecOn) return;
    EnterCriticalSection(&gRecCs); gRecAud.insert(gRecAud.end(), d, d + frames * 2); LeaveCriticalSection(&gRecCs);
}
static void wavHeader(FILE* f, unsigned rate, uint32_t dataBytes) {
    auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); u32(36 + dataBytes); fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(rate); u32(rate * 4); u16(4); u16(16);
    fwrite("data", 1, 4, f); u32(dataBytes);
}
static DWORD WINAPI recWriter(void*) {
    std::vector<uint8_t> z;
    for (;;) {
        WaitForSingleObject(gRecWake, 200);
        for (;;) {
            RecItem it; bool have = false; std::vector<int16_t> aud; size_t backlog = 0;
            EnterCriticalSection(&gRecCs);
            if (!gRecQ.empty()) { it = std::move(gRecQ.front()); gRecQ.pop_front(); have = true; backlog = gRecQ.size(); }
            aud.swap(gRecAud);
            LeaveCriticalSection(&gRecCs);
            if (!aud.empty() && gRecW) { fwrite(aud.data(), 2, aud.size(), gRecW); gRecAudFrames += aud.size() / 2; }
            if (!have) break;
            uint8_t comp = 0; uint32_t raw = (uint32_t)it.data.size(), stored = raw; const uint8_t* src = it.data.data();
            if (raw) {   // zlib rápido (nivel 1); con atraso, sin comprimir para alcanzar
                mz_ulong zl = mz_compressBound(raw); z.resize(zl);
                if (backlog < 60 && mz_compress2(z.data(), &zl, it.data.data(), raw, 1) == MZ_OK && zl < raw) { comp = 1; stored = (uint32_t)zl; src = z.data(); }
            }
            uint8_t hd[4] = { it.type, comp, 0, 0 }; fwrite(hd, 1, 4, gRecF);
            fwrite(&it.w, 2, 1, gRecF); fwrite(&it.h, 2, 1, gRecF); fwrite(&it.fmt, 4, 1, gRecF); fwrite(&it.frameNo, 8, 1, gRecF);
            fwrite(&raw, 4, 1, gRecF); fwrite(&stored, 4, 1, gRecF); if (stored) fwrite(src, 1, stored, gRecF);
            gRecFrames++; gRecBytes += 32 + stored;
        }
        if (gRecStop) {   // lo último que quedó en la cola ya se escribió arriba
            EnterCriticalSection(&gRecCs); bool empty = gRecQ.empty() && gRecAud.empty(); LeaveCriticalSection(&gRecCs);
            if (empty) break;
        }
    }
    return 0;
}
static std::wstring videosDir() {
    PWSTR v = nullptr; std::wstring dir;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Videos, 0, nullptr, &v)) && v) { dir = v; CoTaskMemFree(v); } else dir = gDataDir;
    dir += L"\\Retro Perceptual"; CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}
static void recMsg(const std::wstring& m, DWORD ms) { static std::wstring s; s = m; gMsg = s; gMsgUntil = GetTickCount() + ms; setTitle(s.c_str()); gDrawDirty = true; }
static void recStop();
static void recStart() {
    if (!gLoaded) { recMsg(T(L"la grabadora necesita un juego abierto"), 3000); return; }
    if (!gRecCsInit) { InitializeCriticalSection(&gRecCs); gRecCsInit = true; gRecWake = CreateEventW(nullptr, FALSE, FALSE, nullptr); }
    emuSync();
    SYSTEMTIME tm; GetLocalTime(&tm);
    wchar_t ts[64]; swprintf(ts, 64, L" %04d-%02d-%02d %02d-%02d-%02d", tm.wYear, tm.wMonth, tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);
    if (gScrOn) scrStop();
    gRecPath = videosDir() + L"\\" + gRomBase + ts;
    gRecF = _wfopen((gRecPath + L".rpv").c_str(), L"wb"); gRecW = _wfopen((gRecPath + L".wav").c_str(), L"wb");
    if (!gRecF || !gRecW) { if (gRecF) fclose(gRecF); if (gRecW) fclose(gRecW); gRecF = gRecW = nullptr; recMsg(T(L"no se pudo crear el archivo de la grabación"), 4000); return; }
    gRecRate = (unsigned)lround(gAv.timing.sample_rate > 0 ? gAv.timing.sample_rate : 44100.0);
    double fps = gAv.timing.fps > 0 ? gAv.timing.fps : 60.0, rate = gAv.timing.sample_rate > 0 ? gAv.timing.sample_rate : 44100.0;
    uint32_t ver = 1, sys = (uint32_t)gSys; std::string rom = toUtf8(gRomBase); uint32_t rl = (uint32_t)rom.size();
    fwrite("RPV1", 1, 4, gRecF); fwrite(&ver, 4, 1, gRecF); fwrite(&sys, 4, 1, gRecF); fwrite(&fps, 8, 1, gRecF); fwrite(&rate, 8, 1, gRecF);
    fwrite(&rl, 4, 1, gRecF); fwrite(rom.data(), 1, rl, gRecF);
    wavHeader(gRecW, gRecRate, 0);
    gRecFrames = gRecBytes = gRecAudFrames = gRecForcedDup = 0; gRecStop = false; gRecQ.clear(); gRecAud.clear();
    gRecThread = CreateThread(nullptr, 0, recWriter, nullptr, 0, nullptr);
    gRecT0 = GetTickCount(); gRecOn = true;
    logf("Grabadora: grabando en %s (%.4f cuadros/s, sonido %u Hz)\n", toUtf8(gRecPath).c_str(), fps, gRecRate);
    recMsg(gSys == SYS_PC ? T(L"● grabando · Ctrl+Alt+Mayús+F12 para parar") : T(L"● grabando · Ctrl+F12 para parar"), 3000);
}
static void recStop() {
    if (!gRecOn && !gRecThread) return;
    emuSync();
    gRecOn = false; gRecStop = true; SetEvent(gRecWake);
    if (gRecThread) { WaitForSingleObject(gRecThread, INFINITE); CloseHandle(gRecThread); gRecThread = nullptr; }
    uint32_t dataBytes = (uint32_t)std::min<uint64_t>(gRecAudFrames * 4, 0xFFFFFFF0u);
    if (gRecW) { wavHeader(gRecW, gRecRate, dataBytes); fclose(gRecW); gRecW = nullptr; }
    if (gRecF) { fclose(gRecF); gRecF = nullptr; }
    double secs = (GetTickCount() - gRecT0) / 1000.0;
    logf("Grabadora: %llu cuadros, %.1f s, %.1f MB%s\n", (unsigned long long)gRecFrames, secs, gRecBytes / 1048576.0,
         gRecForcedDup ? (" (" + std::to_string(gRecForcedDup) + " cuadros repetidos porque el disco no alcanzaba)").c_str() : "");
    wchar_t b[300]; swprintf(b, 300, T(L"grabación guardada en Videos\\Retro Perceptual (%.0f s, %.0f MB) · Imagen > Exportar grabación"), secs, gRecBytes / 1048576.0);
    recMsg(b, 6000);
}
static void recToggle() { if (gRecOn) recStop(); else recStart(); }

// ------------------------------------------------------------ exportar
static bool rdAll(FILE* f, void* p, size_t n) { return n == 0 || fread(p, 1, n, f) == n; }
static bool expCancelled();
static bool expCancelled() {
    // se atienden los mensajes de la ventana para que no quede "sin responder"; Esc cancela
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { PostQuitMessage((int)msg.wParam); return true; }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) return true;
        if ((msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST) || (msg.message >= WM_MOUSEFIRST && msg.message <= WM_MOUSELAST) || msg.message == WM_COMMAND || msg.message == WM_DROPFILES) continue;
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return false;
}
// ffmpeg (versión 105): se busca al lado del programa, en su carpeta de datos, en el PATH de Windows (winget, Chocolatey,
// Scoop o una instalación a mano) y en los lugares típicos. Tiene que traer libx264 (el codificador del video); si no
// aparece, se ofrece descargar la versión «essentials» de gyan.dev, verificada con su suma SHA-256.
static std::string gFfEncoders;   // la lista de codificadores del último ffmpeg revisado (para elegir NVENC al grabar lo que ves)
static bool ffmpegHasX264(const std::wstring& exe) {
    static std::wstring lastExe; static bool lastOk = false;
    if (exe == lastExe) return lastOk;
    SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE }; HANDLE r = nullptr, w = nullptr;
    if (!CreatePipe(&r, &w, &sa, 1 << 20)) return false;
    SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    std::wstring cmd = L"\"" + exe + L"\" -hide_banner -encoders";
    STARTUPINFOW si{ sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = w; si.hStdError = w; si.hStdInput = nullptr;
    PROCESS_INFORMATION pi{}; std::string out;
    if (CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        CloseHandle(w); w = nullptr;
        char buf[4096]; DWORD n = 0; DWORD t0 = GetTickCount();
        while (ReadFile(r, buf, sizeof(buf), &n, nullptr) && n) { out.append(buf, n); if (GetTickCount() - t0 > 15000) break; }
        WaitForSingleObject(pi.hProcess, 5000); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    if (w) CloseHandle(w); CloseHandle(r);
    lastExe = exe; lastOk = out.find("libx264") != std::string::npos; gFfEncoders = out;
    logf("ffmpeg: %s %s libx264\n", toUtf8(exe).c_str(), lastOk ? "con" : "sin");
    return lastOk;
}
static std::wstring ffmpegFind(std::wstring* noX264 = nullptr) {
    std::vector<std::wstring> c = { gExeDir + L"\\ffmpeg.exe", gDataDir + L"\\ffmpeg\\ffmpeg.exe" };
    wchar_t sp[MAX_PATH]; if (SearchPathW(nullptr, L"ffmpeg.exe", nullptr, MAX_PATH, sp, nullptr)) c.push_back(sp);
    auto env = [](const wchar_t* v) { wchar_t b[MAX_PATH]; DWORD n = GetEnvironmentVariableW(v, b, MAX_PATH); return n && n < MAX_PATH ? std::wstring(b) : std::wstring(); };
    std::wstring la = env(L"LOCALAPPDATA"), pf = env(L"ProgramFiles"), up = env(L"USERPROFILE"), pd = env(L"ProgramData");
    if (!la.empty()) {
        c.push_back(la + L"\\Microsoft\\WinGet\\Links\\ffmpeg.exe");
        // winget: Packages\Gyan.FFmpeg_...\ffmpeg-<versión>-full_build\bin\ffmpeg.exe
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((la + L"\\Microsoft\\WinGet\\Packages\\Gyan.FFmpeg*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) { do { std::wstring p1 = la + L"\\Microsoft\\WinGet\\Packages\\" + fd.cFileName;
            WIN32_FIND_DATAW f2; HANDLE h2 = FindFirstFileW((p1 + L"\\ffmpeg-*").c_str(), &f2);
            if (h2 != INVALID_HANDLE_VALUE) { do c.push_back(p1 + L"\\" + f2.cFileName + L"\\bin\\ffmpeg.exe"); while (FindNextFileW(h2, &f2)); FindClose(h2); }
        } while (FindNextFileW(h, &fd)); FindClose(h); }
    }
    if (!pd.empty()) c.push_back(pd + L"\\chocolatey\\bin\\ffmpeg.exe");
    if (!up.empty()) c.push_back(up + L"\\scoop\\shims\\ffmpeg.exe");
    if (!pf.empty()) c.push_back(pf + L"\\ffmpeg\\bin\\ffmpeg.exe");
    c.push_back(L"C:\\ffmpeg\\bin\\ffmpeg.exe");
    for (auto& p : c) {
        if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        if (ffmpegHasX264(p)) return p;
        if (noX264 && noX264->empty()) *noX264 = p;
    }
    return L"";
}
// descarga por HTTPS a memoria, con el avance en el título; Esc cancela
static bool httpGet(const std::wstring& url, std::vector<uint8_t>& out, const wchar_t* what, bool* cancelled) {
    out.clear();
    URL_COMPONENTS uc{ sizeof(uc) }; wchar_t host[256], path[2048]; uc.lpszHostName = host; uc.dwHostNameLength = 256; uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return false;
    HINTERNET s = WinHttpOpen(L"Retro Perceptual", 4 /* WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY */, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) s = WinHttpOpen(L"Retro Perceptual", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return false;
    bool ok = false; HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0), r = nullptr;
    if (c) r = WinHttpOpenRequest(c, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
        DWORD code = 0, sz = sizeof(code); WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &sz, nullptr);
        DWORD len = 0; sz = sizeof(len); WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &len, &sz, nullptr);
        if (code == 200) {
            if (len) out.reserve(len);
            std::vector<uint8_t> buf(1 << 16); DWORD n = 0, last = 0; ok = true;
            while (WinHttpReadData(r, buf.data(), (DWORD)buf.size(), &n) && n) {
                out.insert(out.end(), buf.begin(), buf.begin() + n);
                if (GetTickCount() - last > 250) {
                    last = GetTickCount(); wchar_t t[200];
                    if (len) swprintf(t, 200, T(L"descargando %ls: %.0f de %.0f MB · Esc cancela"), what, out.size() / 1048576.0, len / 1048576.0);
                    else swprintf(t, 200, T(L"descargando %ls: %.0f MB · Esc cancela"), what, out.size() / 1048576.0);
                    setTitle(t);
                    if (expCancelled()) { *cancelled = true; ok = false; break; }
                }
            }
            if (ok && len && out.size() != len) ok = false;
        } else logf("Descarga: %s respondió %lu\n", toUtf8(url).c_str(), (unsigned long)code);
    } else logf("Descarga: no se pudo conectar con %s (error %lu)\n", toUtf8(url).c_str(), GetLastError());
    if (r) WinHttpCloseHandle(r); if (c) WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    return ok;
}
static std::string sha256Hex(const std::vector<uint8_t>& d) {
    BCRYPT_ALG_HANDLE a = nullptr; BCRYPT_HASH_HANDLE h = nullptr; uint8_t out[32]; std::string hex;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) return hex;
    if (BCryptCreateHash(a, &h, nullptr, 0, nullptr, 0, 0) == 0) {
        size_t off = 0; while (off < d.size()) { ULONG n = (ULONG)std::min<size_t>(d.size() - off, 1u << 30); BCryptHashData(h, (PUCHAR)d.data() + off, n, 0); off += n; }
        if (BCryptFinishHash(h, out, 32, 0) == 0) { char b[3]; for (int i = 0; i < 32; i++) { snprintf(b, 3, "%02x", out[i]); hex += b; } }
        BCryptDestroyHash(h);
    }
    BCryptCloseAlgorithmProvider(a, 0);
    return hex;
}
static std::wstring ffmpegDownload() {
    const wchar_t* URL = L"https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip";
    std::vector<uint8_t> zip, sum; bool cancelled = false;
    logf("ffmpeg: descargando %s\n", toUtf8(URL).c_str());
    if (!httpGet(std::wstring(URL) + L".sha256", sum, L"ffmpeg", &cancelled) || !httpGet(URL, zip, L"ffmpeg", &cancelled)) {
        setTitle();
        if (!cancelled) MessageBoxW(gWnd, T(L"No se pudo descargar ffmpeg. Revisa la conexión, o bájalo a mano y pon ffmpeg.exe al lado del programa."), APPNAME, MB_ICONWARNING);
        return L"";
    }
    // la suma publicada: los primeros 64 caracteres hexadecimales del archivo .sha256
    std::string want; for (uint8_t ch : sum) { if (isxdigit(ch)) want += (char)tolower(ch); else if (!want.empty() && want.size() < 64) want.clear(); if (want.size() == 64) break; }
    std::string got = sha256Hex(zip);
    logf("ffmpeg: %zu bytes, SHA-256 %s (publicada %s)\n", zip.size(), got.c_str(), want.c_str());
    if (want.size() != 64 || got != want) { setTitle(); MessageBoxW(gWnd, T(L"La descarga de ffmpeg no coincide con la suma publicada por gyan.dev: no se usó. Prueba otra vez más tarde."), APPNAME, MB_ICONERROR); return L""; }
    setTitle(T(L"descomprimiendo ffmpeg…"));
    mz_zip_archive za{}; std::wstring dst;
    if (mz_zip_reader_init_mem(&za, zip.data(), zip.size(), 0)) {
        int cnt = (int)mz_zip_reader_get_num_files(&za);
        for (int i = 0; i < cnt; i++) {
            mz_zip_archive_file_stat st; if (!mz_zip_reader_file_stat(&za, i, &st)) continue;
            std::string fn = st.m_filename; size_t L = fn.size();
            if (L < 15 || fn.compare(L - 15, 15, "/bin/ffmpeg.exe") != 0) continue;
            size_t n = 0; void* p = mz_zip_reader_extract_to_heap(&za, i, &n, 0);
            if (p) {
                // al lado del programa; si esa carpeta no deja escribir (Archivos de programa), en la carpeta de datos
                if (writeFile(gExeDir + L"\\ffmpeg.exe", p, n)) dst = gExeDir + L"\\ffmpeg.exe";
                else { CreateDirectoryW((gDataDir + L"\\ffmpeg").c_str(), nullptr); if (writeFile(gDataDir + L"\\ffmpeg\\ffmpeg.exe", p, n)) dst = gDataDir + L"\\ffmpeg\\ffmpeg.exe"; }
                mz_free(p);
            }
            break;
        }
        mz_zip_reader_end(&za);
    }
    setTitle();
    if (dst.empty()) { MessageBoxW(gWnd, T(L"No se pudo guardar ffmpeg.exe."), APPNAME, MB_ICONERROR); return L""; }
    logf("ffmpeg: instalado en %s\n", toUtf8(dst).c_str());
    return ffmpegHasX264(dst) ? dst : L"";
}
// sin un ffmpeg útil: descargar, abrir la página o seguir con imágenes PNG. Devuelve la ruta, o "" para PNG; false = cancelar
static bool ffmpegResolve(std::wstring& ff) {
    std::wstring bad; ff = ffmpegFind(&bad);
    if (!ff.empty()) return true;
    std::wstring body = bad.empty() ? std::wstring(T(L"Para crear el video hace falta ffmpeg, y no lo encontré en esta computadora."))
                                    : std::wstring(T(L"Encontré ffmpeg, pero sin el codificador libx264 que hace falta:")) + L"\n" + bad;
    TASKDIALOG_BUTTON bt[] = { { 1001, T(L"Descargarlo ahora (unos 110 MB de gyan.dev)\nSe comprueba con la suma SHA-256 publicada y se guarda al lado del programa.") },
                               { 1002, T(L"Abrir la página para bajarlo a mano\nPon ffmpeg.exe (de la carpeta bin) al lado del programa.") },
                               { 1003, T(L"Exportar como imágenes PNG\nUna imagen por cuadro y el sonido en WAV, sin ffmpeg.") } };
    TASKDIALOGCONFIG tc{ sizeof(tc) }; tc.hwndParent = gWnd; tc.dwFlags = TDF_USE_COMMAND_LINKS | TDF_ALLOW_DIALOG_CANCELLATION;
    tc.pszWindowTitle = APPNAME; tc.pszMainInstruction = T(L"Falta ffmpeg"); tc.pszContent = body.c_str();
    tc.cButtons = 3; tc.pButtons = bt; tc.dwCommonButtons = TDCBF_CANCEL_BUTTON;
    int pressed = 0;
    if (FAILED(TaskDialogIndirect(&tc, &pressed, nullptr, nullptr))) pressed = 1003;
    if (pressed == 1001) { ff = ffmpegDownload(); return !ff.empty(); }   // si la descarga falló, no se exporta
    if (pressed == 1002) { ShellExecuteW(gWnd, L"open", L"https://www.gyan.dev/ffmpeg/builds/", nullptr, nullptr, SW_SHOWNORMAL); return false; }
    if (pressed == 1003) { ff.clear(); return true; }
    return false;
}
// el núcleo por la tarjeta: la copia (gHwCopy) en el formato del cuadro grabado
static bool expHwUpload(unsigned w, unsigned h, DXGI_FORMAT fmt, const uint8_t* data) {
    unsigned bpp = fmtBpp(fmt); if (!bpp) return false;
    CtxLock L;
    D3D11_TEXTURE2D_DESC cd{}; if (gHwCopy) gHwCopy->GetDesc(&cd);
    if (!gHwCopy || cd.Width < w || cd.Height < h || cd.Format != fmt) {
        if (gHwSRV) { gHwSRV->Release(); gHwSRV = nullptr; } if (gHwCopy) { gHwCopy->Release(); gHwCopy = nullptr; }
        D3D11_TEXTURE2D_DESC t{}; t.Width = std::max(w, 16u); t.Height = std::max(h, 16u); t.MipLevels = 1; t.ArraySize = 1; t.Format = fmt;
        t.SampleDesc.Count = 1; t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(dev->CreateTexture2D(&t, nullptr, &gHwCopy))) return false;
        D3D11_SHADER_RESOURCE_VIEW_DESC vd{}; vd.Format = srvFormat(fmt); vd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; vd.Texture2D.MipLevels = 1;
        dev->CreateShaderResourceView(gHwCopy, &vd, &gHwSRV);
    }
    D3D11_BOX b{ 0, 0, 0, w, h, 1 };
    ctx->UpdateSubresource(gHwCopy, 0, &b, data, w * bpp, 0);
    gFW = w; gFH = h; gHwFrame = true;
    return true;
}
// nombre del video: la grabación + con qué se exportó (tele, cable, tamaño), para poder exportar la misma grabación
// con varios ajustes sin pisar ninguno (versión 106). Solo letras, números, espacios y . _ - en el nombre.
// la tele (o el monitor) y el cable, en palabras: para el rótulo en pantalla y el nombre de los videos
static void devCable(std::wstring& dev, std::wstring& cable) {
    static const wchar_t* cab[3] = { L"compuesto", L"S-Video", L"RGB" };
    static const wchar_t* rfq[4] = { L"RF 45 dB", L"RF 35 dB", L"RF 29 dB", L"RF 25 dB" };
    dev.clear(); cable.clear();
    if (gRaw) dev = T(L"píxeles crudos");
    else if (gSys == SYS_PC) dev = T(PC_MONS[gPcMon].shortName);
    else if (isArcadeSys(gSys)) dev = T(L"monitor de arcade");
    else {
        if (!tvOwn(gTvModel)) { dev = T(TV_MODELS[gTvModel].name); size_t k = dev.find_first_of(L"(:,"); if (k != std::wstring::npos) dev.resize(k); while (!dev.empty() && dev.back() == L' ') dev.pop_back(); }
        else dev = T(L"perfil de la consola");
        cable = cfg.rf ? rfq[std::clamp(cfg.rfq, 0, 3)] : T(cab[std::min(cfg.cable, 2)]);
    }
}
static std::wstring infoLabel() { std::wstring d, c; devCable(d, c); return c.empty() ? d : d + L"  ·  " + c; }
static std::wstring exportName(const std::wstring& base, int W, int H, const wchar_t* ext) {
    std::wstring dev, cable; devCable(dev, cable);
    wchar_t res[32]; swprintf(res, 32, L"%dx%d", W, H);
    std::wstring tag = dev + (cable.empty() ? L"" : L" - " + cable) + L" - " + res, clean;
    for (wchar_t ch : tag) clean += (iswalnum(ch) || (ch >= 0xC0 && ch <= 0x24F && ch != 0xD7 && ch != 0xF7) || ch == L' ' || ch == L'.' || ch == L'_' || ch == L'-') ? ch : L' ';
    std::wstring t2; for (wchar_t ch : clean) if (!(ch == L' ' && !t2.empty() && t2.back() == L' ')) t2 += ch;
    while (!t2.empty() && t2.back() == L' ') t2.pop_back();
    std::wstring name = base + L" - " + t2;
    for (int i = 2; GetFileAttributesW((name + ext).c_str()) != INVALID_FILE_ATTRIBUTES && i < 1000; i++) {
        name = base + L" - " + t2 + L" " + std::to_wstring(i);
        if (GetFileAttributesW((name + ext).c_str()) == INVALID_FILE_ATTRIBUTES) break;
    }
    return name;
}
static void exportRecording(const std::wstring& rpv) {
    FILE* f = _wfopen(rpv.c_str(), L"rb");
    if (!f) { MessageBoxW(gWnd, T(L"No se pudo abrir la grabación."), APPNAME, MB_ICONERROR); return; }
    char mg[4]; uint32_t ver = 0, sys = 0, rl = 0; double fps = 60, rate = 44100;
    bool ok = rdAll(f, mg, 4) && !memcmp(mg, "RPV1", 4) && rdAll(f, &ver, 4) && rdAll(f, &sys, 4) && rdAll(f, &fps, 8) && rdAll(f, &rate, 8) && rdAll(f, &rl, 4) && rl < 4096;
    std::string rom(rl, '\0'); ok = ok && rdAll(f, rom.data(), rl);
    if (!ok) { fclose(f); MessageBoxW(gWnd, T(L"Este archivo no es una grabación de Retro Perceptual."), APPNAME, MB_ICONERROR); return; }
    // la cadena usa los datos del juego abierto (sistema, señal, ajustes): tiene que ser el mismo juego
    if (!gLoaded || (int)sys != gSys || toUtf8(gRomBase) != rom) {
        fclose(f);
        std::wstring m = std::wstring(T(L"Para exportar esta grabación, abre primero el mismo juego:")) + L"\n\n" + fromUtf8(rom.c_str());
        MessageBoxW(gWnd, m.c_str(), APPNAME, MB_ICONINFORMATION); return;
    }
    if (gRecOn) recStop();
    if (gSlowMo) toggleSlow();
    emuSync();
    // tamaño del video
    int W, H;
    if (gExpRes == 0) { RECT rc; GetClientRect(gWnd, &rc); W = rc.right & ~1; H = rc.bottom & ~1; }
    else if (gExpRes == 1) { W = 1920; H = 1080; } else if (gExpRes == 2) { W = 2560; H = 1440; } else { W = 3840; H = 2160; }
    if (W < 64 || H < 64) { fclose(f); return; }
    std::wstring base = rpv.substr(0, rpv.size() - 4), wav = base + L".wav", ff;
    if (!ffmpegResolve(ff)) { fclose(f); setTitle(); return; }
    // destino fuera de pantalla y su copia legible
    ID3D11Texture2D *rt = nullptr, *st = nullptr; ID3D11RenderTargetView* rv = nullptr;
    {   D3D11_TEXTURE2D_DESC t{}; t.Width = W; t.Height = H; t.MipLevels = 1; t.ArraySize = 1; t.Format = DXGI_FORMAT_B8G8R8A8_UNORM; t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &rt))) dev->CreateRenderTargetView(rt, nullptr, &rv);
        t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ; dev->CreateTexture2D(&t, nullptr, &st); }
    if (!rt || !rv || !st) { if (rv) rv->Release(); if (rt) rt->Release(); if (st) st->Release(); fclose(f); MessageBoxW(gWnd, T(L"No hay memoria de video para ese tamaño."), APPNAME, MB_ICONERROR); return; }
    // ffmpeg: video por la tubería (BGRA crudo), sonido del .wav. H.264 4:4:4 (sin perder la resolución del color:
    // la rejilla sobrevive) con calidad constante alta; AAC de 320 kb/s
    HANDLE pipeR = nullptr, pipeW = nullptr; PROCESS_INFORMATION pi{}; std::wstring out, pngDir;
    bool useFf = !ff.empty();
    if (useFf) {
        out = exportName(base, W, H, L".mp4") + L".mp4";
        SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE };
        HANDLE logH = CreateFileW((out.substr(0, out.size() - 4) + L" ffmpeg.txt").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
        if (CreatePipe(&pipeR, &pipeW, &sa, 8 << 20)) {
            SetHandleInformation(pipeW, HANDLE_FLAG_INHERIT, 0);
            wchar_t cmd[2048];
            swprintf(cmd, 2048, L"\"%ls\" -hide_banner -y -f rawvideo -pix_fmt bgra -s %dx%d -framerate %.6f -i - -i \"%ls\" -map 0:v:0 -map 1:a:0 "
                                L"-c:v libx264 -preset medium -crf 12 -pix_fmt yuv444p -c:a aac -b:a 320k -shortest -movflags +faststart \"%ls\"",
                     ff.c_str(), W, H, fps, wav.c_str(), out.c_str());
            STARTUPINFOW si{ sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = pipeR; si.hStdOutput = logH; si.hStdError = logH;
            if (!CreateProcessW(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { useFf = false; logf("Exportar: no se pudo iniciar ffmpeg\n"); }
            else logf("Exportar: %s\n", toUtf8(cmd).c_str());
            CloseHandle(pipeR); pipeR = nullptr;
        } else useFf = false;
        if (logH != INVALID_HANDLE_VALUE) CloseHandle(logH);
        if (!useFf && pipeW) { CloseHandle(pipeW); pipeW = nullptr; }
    }
    if (!useFf) { pngDir = exportName(base, W, H, L"") + L" cuadros"; CreateDirectoryW(pngDir.c_str(), nullptr); }
    // se guarda el cuadro en vivo para dejarlo como estaba
    std::vector<uint32_t> liveFrame = gFrame; unsigned liveW = gFW, liveH = gFH; bool liveHw = gHwFrame; uint64_t liveCount = gFrameCount;
    int sk = gBeamK; float sd = gBeamDim; bool sraw = gRaw;
    gBeamK = 0; gBeamDim = 1.0f;
    gOffRtv = rv; gOffW = W; gOffH = H;
    long pos0 = ftell(f); fseek(f, 0, SEEK_END); long fileLen = ftell(f); fseek(f, pos0, SEEK_SET);
    std::vector<uint8_t> zb, raw, bgra((size_t)W * H * 4), rgb;
    uint64_t n = 0; bool cancelled = false, writeFail = false; bool haveFrame = false;
    DWORD lastUi = 0; double t0 = qpcMs();
    for (;;) {
        uint8_t hd[4]; uint16_t w, h; uint32_t fmt, rsz, ssz; uint64_t fno;
        if (!rdAll(f, hd, 4) || !rdAll(f, &w, 2) || !rdAll(f, &h, 2) || !rdAll(f, &fmt, 4) || !rdAll(f, &fno, 8) || !rdAll(f, &rsz, 4) || !rdAll(f, &ssz, 4)) break;
        if (rsz > (64u << 20) || ssz > (64u << 20)) break;
        zb.resize(ssz); if (!rdAll(f, zb.data(), ssz)) break;
        if (hd[0] != REC_DUP) {
            raw.resize(rsz);
            if (hd[1] == 1) { mz_ulong rl2 = rsz; if (mz_uncompress(raw.data(), &rl2, zb.data(), ssz) != MZ_OK || rl2 != rsz) break; }
            else raw = zb;
            gFrameCount = fno;
            if (hd[0] == REC_SW && rsz >= (size_t)w * h * 4) {
                if (gFrame.size() < (size_t)FMAXW * h) gFrame.resize((size_t)FMAXW * h);
                for (unsigned y = 0; y < h; y++) memcpy(&gFrame[(size_t)y * FMAXW], &raw[(size_t)y * w * 4], (size_t)w * 4);
                gFW = w; gFH = h; gHwFrame = false; processFrame(); haveFrame = true;
            } else if (hd[0] == REC_HW && expHwUpload(w, h, (DXGI_FORMAT)fmt, raw.data())) { processFrame(); haveFrame = true; }
        } else gPrevOk = false;   // cuadro repetido: el anterior es el mismo que el actual
        if (haveFrame) {
            drawReal();
            CtxLock L; ctx->CopyResource(st, rt);
            D3D11_MAPPED_SUBRESOURCE m{};
            if (SUCCEEDED(ctx->Map(st, 0, D3D11_MAP_READ, 0, &m))) {
                for (int y = 0; y < H; y++) memcpy(&bgra[(size_t)y * W * 4], (const uint8_t*)m.pData + (size_t)y * m.RowPitch, (size_t)W * 4);
                ctx->Unmap(st, 0);
            }
        }
        if (useFf) {
            DWORD wr = 0; size_t left = bgra.size(); const uint8_t* p = bgra.data();
            while (left > 0) { DWORD chunk = (DWORD)std::min<size_t>(left, 1 << 24); if (!WriteFile(pipeW, p, chunk, &wr, nullptr) || !wr) { writeFail = true; break; } p += wr; left -= wr; }
            if (writeFail) break;
        } else {
            rgb.resize((size_t)W * H * 3);
            for (size_t i = 0, k = (size_t)W * H; i < k; i++) { rgb[3 * i] = bgra[4 * i + 2]; rgb[3 * i + 1] = bgra[4 * i + 1]; rgb[3 * i + 2] = bgra[4 * i]; }
            size_t len = 0; void* png = tdefl_write_image_to_png_file_in_memory_ex(rgb.data(), W, H, 3, &len, 1, MZ_FALSE);
            wchar_t pn[64]; swprintf(pn, 64, L"\\%06llu.png", (unsigned long long)n);
            bool okw = png && writeFile(pngDir + pn, png, len); if (png) mz_free(png);
            if (!okw) { writeFail = true; break; }
        }
        n++;
        if (GetTickCount() - lastUi > 250) {
            lastUi = GetTickCount();
            double pct = fileLen > pos0 ? 100.0 * (ftell(f) - pos0) / (double)(fileLen - pos0) : 0, el = (qpcMs() - t0) / 1000.0;
            wchar_t b[200]; swprintf(b, 200, T(L"exportando %dx%d: %llu cuadros (%.0f %%, %.1f cuadros/s) · Esc cancela"), W, H, (unsigned long long)n, pct, el > 0 ? n / el : 0.0);
            setTitle(b);
            if (expCancelled()) { cancelled = true; break; }
        }
    }
    fclose(f);
    gOffRtv = nullptr; gOffW = gOffH = 0;
    DWORD exitCode = 1;
    if (pipeW) CloseHandle(pipeW);
    if (pi.hProcess) {
        if (cancelled) TerminateProcess(pi.hProcess, 1);
        setTitle(T(L"exportando: ffmpeg termina el archivo…"));
        while (WaitForSingleObject(pi.hProcess, 100) == WAIT_TIMEOUT) expCancelled();
        GetExitCodeProcess(pi.hProcess, &exitCode); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    }
    rv->Release(); rt->Release(); st->Release();
    // el cuadro en vivo, como estaba
    gFrameCount = liveCount; gBeamK = sk; gBeamDim = sd; gRaw = sraw;
    gFrame = liveFrame; gFW = liveW; gFH = liveH; gHwFrame = liveHw; gPrevOk = false;
    if (!liveHw && liveW && liveH) processFrame();
    gDrawDirty = true; setTitle();
    double el = (qpcMs() - t0) / 1000.0;
    logf("Exportar: %llu cuadros a %dx%d en %.1f s%s%s\n", (unsigned long long)n, W, H, el, cancelled ? " (cancelado)" : "", writeFail ? " (falló la escritura)" : "");
    std::wstring m;
    if (cancelled) m = T(L"Exportación cancelada.");
    else if (useFf && exitCode == 0 && !writeFail) m = std::wstring(T(L"Video listo:")) + L"\n" + out;
    else if (useFf) m = std::wstring(T(L"ffmpeg no pudo crear el video. Revisa este archivo:")) + L"\n" + out.substr(0, out.size() - 4) + L" ffmpeg.txt\n\n" + T(L"Hace falta un ffmpeg con libx264 (por ejemplo, la versión «essentials» de gyan.dev).");
    else if (writeFail) m = T(L"No se pudieron escribir las imágenes (¿disco lleno?).");
    else m = std::wstring(T(L"No está ffmpeg.exe al lado del programa: se guardaron imágenes PNG y el sonido en WAV:")) + L"\n" + pngDir + L"\n" + wav;
    MessageBoxW(gWnd, m.c_str(), APPNAME, (cancelled || (useFf && exitCode != 0) || writeFail) ? MB_ICONWARNING : MB_ICONINFORMATION);
}
static void exportDialog() {
    if (gRecOn) recStop();
    wchar_t file[MAX_PATH] = L""; std::wstring dir = videosDir();
    OPENFILENAMEW of{ sizeof(of) }; of.hwndOwner = gWnd; of.lpstrFile = file; of.nMaxFile = MAX_PATH; of.lpstrInitialDir = dir.c_str();
    of.lpstrFilter = T(L"Grabaciones de Retro Perceptual (*.rpv)\0*.rpv\0");
    of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&of)) exportRecording(file);
}

// ------------------------------------------------------------ grabar lo que ves (versión 107)
// Guarda la imagen final de la pantalla, tal cual: cámara lenta, lupa, pausa y barrido F8 incluidos, a 60 cuadros por
// segundo y al tamaño de la ventana al empezar. Cada refresco que toca (por el reloj) se pasa a YUV 4:4:4 en la
// tarjeta (psYuv), se copia a una de tres texturas legibles en rotación (se lee la anterior, así no se frena el
// dibujo) y un hilo la manda a ffmpeg, que la codifica con NVENC (la tarjeta) si existe; si no, con libx264. Si algún
// momento se atrasa, se repite el cuadro anterior: el video no se desfasa del reloj. El sonido es el que sale por los
// parlantes (con sus silencios), adelantado lo que tarda en sonar; al terminar se une al video.
struct ScrItem { std::vector<uint8_t> yuv; int repeat; };
static CRITICAL_SECTION gScrCs; static bool gScrCsInit = false;
static std::deque<ScrItem> gScrQ; static std::vector<int16_t> gScrAud; static bool gScrAudFirst = true;
static HANDLE gScrThread = nullptr, gScrWake = nullptr; static volatile bool gScrStop = false;
static HANDLE gScrPipe = nullptr; static PROCESS_INFORMATION gScrPi{};
static FILE* gScrWav = nullptr; static uint64_t gScrAudFrames = 0;
static int gScrW = 0, gScrH = 0; static double gScrT0 = 0; static uint64_t gScrIssued = 0, gScrWritten = 0, gScrDropped = 0;
static ID3D11Texture2D *gScrCap = nullptr, *gScrYuv = nullptr, *gScrStage[3] = {}; static ID3D11ShaderResourceView* gScrCapSRV = nullptr;
static ID3D11RenderTargetView* gScrYuvRtv = nullptr; static int gScrRep[3] = {}; static bool gScrBusy[3] = {}; static int gScrSlot = 0;
static std::wstring gScrBase, gScrOut;
static void scrAudio(const int16_t* d, unsigned frames, unsigned latency) {
    if (!gScrOn || !gScrCsInit) return;
    EnterCriticalSection(&gScrCs);
    // lo que se escribe ahora suena dentro de «latency» cuadros: el sonido empieza con ese silencio para quedar en su sitio
    if (gScrAudFirst) { gScrAudFirst = false; gScrAud.insert(gScrAud.end(), (size_t)latency * 2, 0); }
    gScrAud.insert(gScrAud.end(), d, d + (size_t)frames * 2);
    LeaveCriticalSection(&gScrCs);
}
static DWORD WINAPI scrWriter(void*) {
    for (;;) {
        WaitForSingleObject(gScrWake, 100);
        for (;;) {
            ScrItem it; bool have = false; std::vector<int16_t> aud;
            EnterCriticalSection(&gScrCs);
            if (!gScrQ.empty()) { it = std::move(gScrQ.front()); gScrQ.pop_front(); have = true; }
            aud.swap(gScrAud);
            LeaveCriticalSection(&gScrCs);
            if (!aud.empty() && gScrWav) { fwrite(aud.data(), 2, aud.size(), gScrWav); gScrAudFrames += aud.size() / 2; }
            if (!have) break;
            for (int r = 0; r < it.repeat && gScrPipe; r++) {
                size_t left = it.yuv.size(); const uint8_t* p = it.yuv.data();
                while (left) { DWORD w = 0, chunk = (DWORD)std::min<size_t>(left, 1 << 24);
                    if (!WriteFile(gScrPipe, p, chunk, &w, nullptr) || !w) { CloseHandle(gScrPipe); gScrPipe = nullptr; break; }
                    p += w; left -= w; }
                gScrWritten++;
            }
        }
        if (gScrStop) { EnterCriticalSection(&gScrCs); bool e = gScrQ.empty(); LeaveCriticalSection(&gScrCs); if (e) break; }
    }
    return 0;
}
static void scrRelease() {
    for (auto& t : gScrStage) if (t) { t->Release(); t = nullptr; }
    if (gScrYuvRtv) { gScrYuvRtv->Release(); gScrYuvRtv = nullptr; } if (gScrYuv) { gScrYuv->Release(); gScrYuv = nullptr; }
    if (gScrCapSRV) { gScrCapSRV->Release(); gScrCapSRV = nullptr; } if (gScrCap) { gScrCap->Release(); gScrCap = nullptr; }
}
// lee la textura de una rotación ya terminada y la pone en la cola del hilo
static void scrCollect(int slot) {
    if (!gScrBusy[slot]) return;
    gScrBusy[slot] = false;
    ScrItem it; it.repeat = gScrRep[slot]; size_t row = (size_t)gScrW, rows = (size_t)gScrH * 3;
    EnterCriticalSection(&gScrCs); bool full = gScrQ.size() >= 6; LeaveCriticalSection(&gScrCs);
    if (full) {   // el codificador no alcanza: este cuadro se cuenta como repetición del último en cola
        EnterCriticalSection(&gScrCs); if (!gScrQ.empty()) gScrQ.back().repeat += it.repeat; LeaveCriticalSection(&gScrCs);
        gScrDropped += it.repeat; return;
    }
    it.yuv.resize(row * rows);
    CtxLock L; D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(ctx->Map(gScrStage[slot], 0, D3D11_MAP_READ, 0, &m))) return;
    for (size_t y = 0; y < rows; y++) memcpy(&it.yuv[y * row], (const uint8_t*)m.pData + y * m.RowPitch, row);
    ctx->Unmap(gScrStage[slot], 0);
    EnterCriticalSection(&gScrCs); gScrQ.push_back(std::move(it)); LeaveCriticalSection(&gScrCs);
    SetEvent(gScrWake);
}
static void scrCapture(ID3D11Texture2D* bb) {
    if (!gScrOn || !bb || !psYuv || !cbYv) return;
    uint64_t due = (uint64_t)floor((qpcMs() - gScrT0) * 60.0 / 1000.0) + 1;
    if (due <= gScrIssued) return;
    int rep = (int)std::min<uint64_t>(due - gScrIssued, 600); gScrIssued = due;
    CtxLock L; hdBind(false);   // en HDR, psYuv pasa la pantalla scRGB a SDR
    D3D11_TEXTURE2D_DESC bd; bb->GetDesc(&bd);
    D3D11_TEXTURE2D_DESC cd{}; if (gScrCap) gScrCap->GetDesc(&cd);
    if (!gScrCap || cd.Width != bd.Width || cd.Height != bd.Height || cd.Format != bd.Format) {
        if (gScrCapSRV) { gScrCapSRV->Release(); gScrCapSRV = nullptr; } if (gScrCap) { gScrCap->Release(); gScrCap = nullptr; }
        D3D11_TEXTURE2D_DESC t = bd; t.BindFlags = D3D11_BIND_SHADER_RESOURCE; t.MiscFlags = 0; t.Usage = D3D11_USAGE_DEFAULT; t.CPUAccessFlags = 0;
        if (FAILED(dev->CreateTexture2D(&t, nullptr, &gScrCap))) return;
        dev->CreateShaderResourceView(gScrCap, nullptr, &gScrCapSRV);
    }
    ctx->CopyResource(gScrCap, bb);
    float c[4] = { (float)gScrW, (float)gScrH, (float)bd.Width, (float)bd.Height };
    ctx->UpdateSubresource(cbYv, 0, nullptr, c, 0, 0);
    D3D11_VIEWPORT vp{ 0, 0, (float)gScrW, (float)(gScrH * 3), 0, 1 }; ctx->RSSetViewports(1, &vp);
    ctx->OMSetRenderTargets(1, &gScrYuvRtv, nullptr); ctx->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST); ctx->IASetInputLayout(nullptr);
    ctx->VSSetShader(vs, nullptr, 0); ctx->PSSetShader(psYuv, nullptr, 0);
    ctx->PSSetConstantBuffers(7, 1, &cbYv); ctx->PSSetShaderResources(12, 1, &gScrCapSRV);
    ctx->Draw(3, 0);
    ID3D11ShaderResourceView* n = nullptr; ctx->PSSetShaderResources(12, 1, &n);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    // la rotación: se copia a la textura de ahora y se lee la de hace dos capturas (ya terminada en la tarjeta)
    int s = gScrSlot; gScrSlot = (gScrSlot + 1) % 3;
    if (gScrBusy[s]) scrCollect(s);
    ctx->CopyResource(gScrStage[s], gScrYuv); gScrRep[s] = rep; gScrBusy[s] = true;
    scrCollect((s + 2) % 3);
}
static void scrStop();
static void scrStart() {
    if (!gLoaded) { recMsg(T(L"la grabadora necesita un juego abierto"), 3000); return; }
    if (gRecOn) recStop();
    std::wstring ff;
    if (!ffmpegResolve(ff)) { setTitle(); return; }
    if (ff.empty()) { MessageBoxW(gWnd, T(L"Grabar lo que ves necesita ffmpeg (no se puede guardar como imágenes)."), APPNAME, MB_ICONINFORMATION); return; }
    ffmpegHasX264(ff);   // deja la lista de codificadores
    if (!gScrCsInit) { InitializeCriticalSection(&gScrCs); gScrCsInit = true; gScrWake = CreateEventW(nullptr, FALSE, FALSE, nullptr); }
    RECT rc; GetClientRect(gWnd, &rc); gScrW = rc.right & ~1; gScrH = rc.bottom & ~1;
    if (gScrW < 64 || gScrH < 64 || gScrH * 3 > 16384) { recMsg(T(L"la ventana no tiene un tamaño que se pueda grabar"), 3000); return; }
    scrRelease();
    {   D3D11_TEXTURE2D_DESC t{}; t.Width = gScrW; t.Height = gScrH * 3; t.MipLevels = 1; t.ArraySize = 1; t.Format = DXGI_FORMAT_R8_UNORM; t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT; t.BindFlags = D3D11_BIND_RENDER_TARGET;
        bool ok = SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &gScrYuv)) && SUCCEEDED(dev->CreateRenderTargetView(gScrYuv, nullptr, &gScrYuvRtv));
        t.Usage = D3D11_USAGE_STAGING; t.BindFlags = 0; t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        for (auto& st : gScrStage) ok = ok && SUCCEEDED(dev->CreateTexture2D(&t, nullptr, &st));
        if (!ok) { scrRelease(); recMsg(T(L"no hay memoria de video para grabar"), 3000); return; } }
    SYSTEMTIME tm; GetLocalTime(&tm);
    wchar_t ts[64]; swprintf(ts, 64, L" %04d-%02d-%02d %02d-%02d-%02d", tm.wYear, tm.wMonth, tm.wDay, tm.wHour, tm.wMinute, tm.wSecond);
    gScrBase = videosDir() + L"\\" + gRomBase + ts;
    gScrOut = exportName(gScrBase + L" - " + T(L"pantalla"), gScrW, gScrH, L".mp4") + L".mp4";
    std::wstring tmpV = gScrBase + L" (video).mkv", tmpA = gScrBase + L" (sonido).wav";
    gScrWav = _wfopen(tmpA.c_str(), L"wb");
    if (!gScrWav) { scrRelease(); recMsg(T(L"no se pudo crear el archivo de la grabación"), 4000); return; }
    wavHeader(gScrWav, OUT_RATE, 0);
    // codificador: NVENC (la tarjeta, 4:4:4) si este ffmpeg lo trae; si no, libx264 lo más rápido posible
    bool nv = gFfEncoders.find("h264_nvenc") != std::string::npos;
    const wchar_t* enc = nv ? L"-c:v h264_nvenc -profile:v high444p -preset p4 -rc vbr -cq 16 -b:v 0"
                            : L"-c:v libx264 -preset ultrafast -crf 14";
    SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE }; HANDLE pr = nullptr;
    HANDLE logH = CreateFileW((gScrBase + L" ffmpeg.txt").c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
    if (!CreatePipe(&pr, &gScrPipe, &sa, 32 << 20)) { fclose(gScrWav); gScrWav = nullptr; scrRelease(); return; }
    SetHandleInformation(gScrPipe, HANDLE_FLAG_INHERIT, 0);
    wchar_t cmd[2048];
    swprintf(cmd, 2048, L"\"%ls\" -hide_banner -y -f rawvideo -pix_fmt yuv444p -color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709 "
                        L"-s %dx%d -framerate 60 -i - %ls -pix_fmt yuv444p \"%ls\"", ff.c_str(), gScrW, gScrH, enc, tmpV.c_str());
    STARTUPINFOW si{ sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdInput = pr; si.hStdOutput = logH; si.hStdError = logH;
    gScrPi = {};
    bool started = CreateProcessW(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &gScrPi);
    CloseHandle(pr); if (logH != INVALID_HANDLE_VALUE) CloseHandle(logH);
    if (!started) { CloseHandle(gScrPipe); gScrPipe = nullptr; fclose(gScrWav); gScrWav = nullptr; scrRelease(); recMsg(T(L"no se pudo iniciar ffmpeg"), 4000); return; }
    logf("Grabar lo que ves: %s\n", toUtf8(cmd).c_str());
    gScrQ.clear(); gScrAud.clear(); gScrAudFirst = true; gScrAudFrames = 0; gScrIssued = gScrWritten = gScrDropped = 0;
    for (int i = 0; i < 3; i++) gScrBusy[i] = false; gScrSlot = 0; gScrStop = false;
    gScrThread = CreateThread(nullptr, 0, scrWriter, nullptr, 0, nullptr);
    gScrT0 = qpcMs(); gScrOn = true; gDrawDirty = true; infoFlash();   // el video empieza diciendo qué se ve
    static std::wstring m; m = std::wstring(T(L"● grabando lo que ves")) + (nv ? L" (NVENC)" : L" (libx264)") + T(L" · Ctrl+Mayús+F12 para parar");
    setTitle(m.c_str());
}
static void scrStop() {
    if (!gScrOn) return;
    gScrOn = false;
    for (int k = 0; k < 3; k++) scrCollect((gScrSlot + k) % 3);   // lo que quedaba en la tarjeta, en orden
    gScrStop = true; SetEvent(gScrWake);
    if (gScrThread) { WaitForSingleObject(gScrThread, INFINITE); CloseHandle(gScrThread); gScrThread = nullptr; }
    if (gScrPipe) { CloseHandle(gScrPipe); gScrPipe = nullptr; }
    if (gScrWav) { wavHeader(gScrWav, OUT_RATE, (uint32_t)std::min<uint64_t>(gScrAudFrames * 4, 0xFFFFFFF0u)); fclose(gScrWav); gScrWav = nullptr; }
    scrRelease();
    setTitle(T(L"grabación: ffmpeg termina el video…"));
    DWORD code = 1;
    if (gScrPi.hProcess) { while (WaitForSingleObject(gScrPi.hProcess, 100) == WAIT_TIMEOUT) expCancelled();
        GetExitCodeProcess(gScrPi.hProcess, &code); CloseHandle(gScrPi.hProcess); CloseHandle(gScrPi.hThread); gScrPi = {}; }
    double secs = gScrWritten / 60.0;
    logf("Grabar lo que ves: %llu cuadros (%.1f s), %llu repetidos porque el codificador no alcanzaba\n", (unsigned long long)gScrWritten, secs, (unsigned long long)gScrDropped);
    std::wstring tmpV = gScrBase + L" (video).mkv", tmpA = gScrBase + L" (sonido).wav";
    // unir el sonido al video, sin volver a codificar la imagen
    bool ok = false;
    if (code == 0) {
        std::wstring ff = ffmpegFind();
        wchar_t cmd[2048];
        swprintf(cmd, 2048, L"\"%ls\" -hide_banner -y -i \"%ls\" -i \"%ls\" -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 320k -shortest -movflags +faststart \"%ls\"",
                 ff.c_str(), tmpV.c_str(), tmpA.c_str(), gScrOut.c_str());
        SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE };
        HANDLE logH = CreateFileW((gScrBase + L" ffmpeg.txt").c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, &sa, OPEN_ALWAYS, 0, nullptr);
        STARTUPINFOW si{ sizeof(si) }; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = logH; si.hStdError = logH;
        PROCESS_INFORMATION pi{};
        if (!ff.empty() && CreateProcessW(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
            setTitle(T(L"grabación: uniendo el sonido…"));
            while (WaitForSingleObject(pi.hProcess, 100) == WAIT_TIMEOUT) expCancelled();
            DWORD c2 = 1; GetExitCodeProcess(pi.hProcess, &c2); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
            ok = c2 == 0;
        }
        if (logH != INVALID_HANDLE_VALUE) CloseHandle(logH);
    }
    if (ok) { DeleteFileW(tmpV.c_str()); DeleteFileW(tmpA.c_str()); DeleteFileW((gScrBase + L" ffmpeg.txt").c_str()); }
    setTitle();
    wchar_t b[200]; swprintf(b, 200, T(L"video guardado (%.0f s)"), secs);
    if (ok) { recMsg(b, 5000); if (gScrDropped > 30) logf("Aviso: el codificador se atrasó; prueba con la ventana más chica\n"); }
    else MessageBoxW(gWnd, (std::wstring(T(L"No se pudo terminar el video. Quedaron estos archivos:")) + L"\n" + tmpV + L"\n" + tmpA + L"\n" + gScrBase + L" ffmpeg.txt").c_str(), APPNAME, MB_ICONWARNING);
}
static void scrToggle() { if (gScrOn) scrStop(); else scrStart(); }
