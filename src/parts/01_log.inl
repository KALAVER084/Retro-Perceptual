// Retro Perceptual: registro.
// Se incluye desde main.cpp (compilación única: todo comparte el mismo ámbito, en este orden).

#ifndef DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
#define DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 ((HANDLE)-4)
#endif

static const wchar_t* APPNAME = L"Retro Perceptual";

// ============================================================ registro
static std::wstring gDataDir, gSaveDir, gExeDir;
static std::wstring gGamesDir, gBiosDir;   // carpetas de juegos y de BIOS (elegibles; ver initFolders)
static FILE* gLog = nullptr;
static void logf(const char* fmt, ...) {
    if (!gLog) return;
    va_list ap; va_start(ap, fmt); vfprintf(gLog, fmt, ap); va_end(ap);
    fflush(gLog);
}
static std::string toUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    s.resize(n - 1);
    return s;
}
static std::wstring fromUtf8(const char* s) {
    if (!s || !*s) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring w(n, 0); MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n); w.resize(n - 1);
    return w;
}
