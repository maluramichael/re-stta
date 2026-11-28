// stta-re.dll: wird vom Launcher (stta.exe) am Einsprungpunkt der Original-Exe geladen, bevor Spielcode läuft.
// Setzt die Hooks aller Nachbauten. STTA_RE_OFF=all oder eine Komma-Liste von Funktionsnamen schaltet
// Nachbauten ab (Gegenprobe mit dem Original).
#include "re.h"

#include <windows.h>

#include <cstdlib>

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    re::log_open("stta-re.log");

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(GetModuleHandleA(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uint8_t*>(dos) + dos->e_lfanew);
    re::log("stta-re: Exe bei %p, TimeDateStamp 0x%08lx (Nvidia: 0x3bdd24e3)\n", static_cast<void*>(dos),
            nt->FileHeader.TimeDateStamp);

    char off[512] = {};
    size_t n = 0;
    getenv_s(&n, off, sizeof off, "STTA_RE_OFF");
    int ok = re::install_all(off);
    re::log("stta-re: %d von %zu Funktionen ersetzt\n", ok, re::hooks().size());
    return TRUE;
}
