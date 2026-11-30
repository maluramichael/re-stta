// Probe für SPPD_Configure (#3175): Das Spiel ruft den Export nie, darum lädt dieses Programm die D3D.dll des
// Spielordners (argv[1]) und ruft SPPD_Configure(0, 0). Die Dialoge 0x65, 0x67, 0x68 und 0x69 schließen sich mit
// dwInitParam 0 selbst; ein Hilfsthread drückt OK in jedem anderen Dialog des Prozesses (0x66, Treiberwahl) und
// danach Ja in einer Rückfrage. Ausgabe: Rückgabewert. Schreibt über prefs_save nach HKLM\software\BTS\SPPD
// (vorher mit reg export /reg:32 sichern, danach vergleichen).
#include <windows.h>

#include <cstdint>
#include <cstdio>

namespace {

DWORD g_thread_id = 0;

BOOL CALLBACK press(HWND w, LPARAM cmd) {
    char cls[16] = {};
    GetClassNameA(w, cls, sizeof(cls));
    if (lstrcmpA(cls, "#32770") == 0 && IsWindowVisible(w)) {
        char title[128] = {};
        char text[256] = {};
        GetWindowTextA(w, title, sizeof(title));
        GetDlgItemTextA(w, 0xffff, text, sizeof(text));  // Text des MessageBox-Felds
        std::printf("Dialog %p \"%s\" \"%s\": Befehl %d\n", static_cast<void*>(w), title, text, static_cast<int>(cmd));
        PostMessageA(w, WM_COMMAND, static_cast<WPARAM>(cmd), 0);
    }
    return TRUE;
}

DWORD WINAPI clicker(void*) {
    for (int i = 0; i < 60; ++i) {
        Sleep(500);
        EnumThreadWindows(g_thread_id, press, (i % 4 == 3) ? IDYES : IDOK);
    }
    std::printf("Zeitlimit, Abbruch\n");
    ExitProcess(2);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2 || !SetCurrentDirectoryA(argv[1])) {
        std::printf("Aufruf: d3d_configure_probe <Spielordner>\n");
        return 1;
    }
    HMODULE d3d = LoadLibraryA("D3D.dll");
    auto* configure = d3d ? reinterpret_cast<int(__cdecl*)(uint32_t, uint32_t*)>(GetProcAddress(d3d, "SPPD_Configure"))
                          : nullptr;
    if (!configure) {
        std::printf("D3D.dll oder SPPD_Configure fehlt (%lu)\n", GetLastError());
        return 1;
    }
    g_thread_id = GetCurrentThreadId();
    CloseHandle(CreateThread(nullptr, 0, clicker, nullptr, 0, nullptr));
    const int r = configure(0, nullptr);
    std::printf("SPPD_Configure: %d\n", r);
    FreeLibrary(d3d);
    return r == -1 ? 3 : 0;
}
