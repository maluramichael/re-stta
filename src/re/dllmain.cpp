// stta-re.dll: wird vom Launcher (stta.exe) am Einsprungpunkt der Original-Exe geladen, bevor Spielcode läuft.
// Setzt die Hooks aller Nachbauten. STTA_RE_OFF=all oder eine Komma-Liste von Funktionsnamen schaltet
// Nachbauten ab (Gegenprobe mit dem Original).
#include "re.h"

#include <windows.h>

#include <cstdlib>
#include <string>

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    re::log_open("stta-re.log");

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(GetModuleHandleA(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uint8_t*>(dos) + dos->e_lfanew);
    re::log("stta-re: Exe bei %p, TimeDateStamp 0x%08lx (Nvidia: 0x3bdd24e3)\n", static_cast<void*>(dos),
            nt->FileHeader.TimeDateStamp);

    // Länge erst abfragen: Die Liste aller Namen ist länger als jeder feste Puffer (512 Byte reichten nicht, dann
    // wurde stillschweigend nichts abgeschaltet).
    std::string off(GetEnvironmentVariableA("STTA_RE_OFF", nullptr, 0), '\0');
    if (!off.empty()) off.resize(GetEnvironmentVariableA("STTA_RE_OFF", off.data(), static_cast<DWORD>(off.size())));
    int ok = re::install_all(off.c_str());
    re::log("stta-re: %d von %zu Funktionen ersetzt\n", ok, re::hooks().size());
    return TRUE;
}
