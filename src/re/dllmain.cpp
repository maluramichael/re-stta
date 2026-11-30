// stta-re.dll: wird vom Launcher (stta.exe) am Einsprungpunkt der Original-Exe geladen, bevor Spielcode läuft.
// Setzt die Hooks aller Nachbauten. STTA_RE_OFF=all, eine Komma-Liste von Funktionsnamen oder @datei schaltet
// Nachbauten ab (Gegenprobe mit dem Original).
#include "re.h"

#include <windows.h>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

namespace {
// Hintergrund-Modus (re::background_mode): Die Exe ruft SetFocus und SetWindowPos, beides kann das Spielfenster
// aktivieren. Im Testmodus wirkungslos bzw. mit SWP_NOACTIVATE.
HWND WINAPI no_set_focus(HWND) {
    return GetFocus();
}
BOOL WINAPI set_window_pos_noactivate(HWND w, HWND after, int x, int y, int cx, int cy, UINT flags) {
    return SetWindowPos(w, after, x, y, cx, cy, flags | SWP_NOACTIVATE);
}

// Import name (nach Name in der Importtabelle) des Moduls bei base auf repl umbiegen.
void patch_import(uint8_t* base, const char* name, void* repl) {
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); imp->Name; ++imp) {
        if (!imp->OriginalFirstThunk) continue;
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + imp->OriginalFirstThunk);
        auto* t = reinterpret_cast<IMAGE_THUNK_DATA*>(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++t) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            auto* by_name = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
            if (std::strcmp(reinterpret_cast<const char*>(by_name->Name), name) != 0) continue;
            DWORD old;
            VirtualProtect(&t->u1.Function, sizeof t->u1.Function, PAGE_READWRITE, &old);
            t->u1.Function = reinterpret_cast<uintptr_t>(repl);
            VirtualProtect(&t->u1.Function, sizeof t->u1.Function, old, &old);
            re::log("Hintergrund-Modus: Import %s umgebogen\n", name);
        }
    }
}
}  // namespace

void re::background_imports(uint8_t* base) {
    if (!re::background_mode()) return;
    patch_import(base, "SetFocus", reinterpret_cast<void*>(&no_set_focus));
    patch_import(base, "SetWindowPos", reinterpret_cast<void*>(&set_window_pos_noactivate));
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    re::log_open("stta-re.log");

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(GetModuleHandleA(nullptr));
    if (reinterpret_cast<uintptr_t>(dos) != 0x400000) {
        // Wirt eines eigenen Images (stta.exe, STTA_HOST=1) oder Setup: die Hooks setzt re_image_start (image.cpp).
        re::log("stta-re: Hauptmodul bei %p statt 0x400000, kein Hook-Betrieb\n", static_cast<void*>(dos));
        return TRUE;
    }
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uint8_t*>(dos) + dos->e_lfanew);
    re::log("stta-re: Exe bei %p, TimeDateStamp 0x%08lx (Nvidia: 0x3bdd24e3)\n", static_cast<void*>(dos),
            nt->FileHeader.TimeDateStamp);

    // Länge erst abfragen: Die Liste aller Namen ist länger als jeder feste Puffer (512 Byte reichten nicht, dann
    // wurde stillschweigend nichts abgeschaltet).
    std::string off(GetEnvironmentVariableA("STTA_RE_OFF", nullptr, 0), '\0');
    if (!off.empty()) off.resize(GetEnvironmentVariableA("STTA_RE_OFF", off.data(), static_cast<DWORD>(off.size())));
    // STTA_RE_OFF=@datei: Namen aus der Datei (Komma, Leerzeichen oder Zeilenumbruch getrennt). Umgebungsvariablen
    // sind auf 32767 Zeichen begrenzt, die Liste ganzer Wellen ist länger.
    if (off.size() > 1 && off[0] == '@') {
        std::ifstream in(off.substr(1), std::ios::binary);
        off.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        for (char& c : off)
            if (c == '\r' || c == '\n' || c == ' ' || c == '\t') c = ',';
        re::log("STTA_RE_OFF aus Datei, %zu Zeichen\n", off.size());
    }
    int ok = re::install_all(off.c_str());
    if (char poison[MAX_PATH] = {}; GetEnvironmentVariableA("STTA_RE_POISON", poison, MAX_PATH) > 0)
        re::poison_bodies(poison);
    re::background_imports(reinterpret_cast<uint8_t*>(dos));
    re::log("stta-re: %d von %zu Funktionen ersetzt\n", ok, re::hooks().size());
    return TRUE;
}
