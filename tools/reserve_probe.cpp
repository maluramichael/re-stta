// Messung zu #3175, Schritt 3 (docs/architektur.md): Lässt sich der Adressbereich der Original-Exe
// (0x400000 bis 0x871000) in einem eigenen Prozess belegen, bevor dort etwas anderes liegt?
//
// Ablauf je Durchgang: sich selbst angehalten als Kind starten (eigene Basis 0x20000000, ohne ASLR), den Bereich
// per VirtualQueryEx ansehen und per VirtualAllocEx(MEM_RESERVE) belegen, fortsetzen. Das Kind committet den
// Bereich selbst, schreibt und liest an Anfang und Ende und meldet das Ergebnis als Exitcode.
//   reserve_probe.exe [durchgänge]     Rückgabe 0, wenn jeder Durchgang geklappt hat
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

constexpr uintptr_t kBase = 0x400000;
constexpr SIZE_T kSize = 0x871000 - 0x400000;

int child() {
    auto* p = static_cast<volatile unsigned char*>(VirtualAlloc(reinterpret_cast<void*>(kBase), kSize, MEM_COMMIT, PAGE_READWRITE));
    if (reinterpret_cast<uintptr_t>(p) != kBase) return 2;
    p[0] = 0xAB;
    p[kSize - 1] = 0xCD;
    return p[0] == 0xAB && p[kSize - 1] == 0xCD ? 0 : 3;
}

// belegte Regionen im Bereich ausgeben, Anzahl zurück
int show_busy(HANDLE proc) {
    int busy = 0;
    for (uintptr_t a = kBase; a < kBase + kSize;) {
        MEMORY_BASIC_INFORMATION mi{};
        if (!VirtualQueryEx(proc, reinterpret_cast<void*>(a), &mi, sizeof mi)) break;
        if (mi.State != MEM_FREE) {
            std::printf("  belegt: %08zx +%zx state %lx type %lx\n", reinterpret_cast<uintptr_t>(mi.BaseAddress),
                        mi.RegionSize, mi.State, mi.Type);
            ++busy;
        }
        a = reinterpret_cast<uintptr_t>(mi.BaseAddress) + mi.RegionSize;
    }
    return busy;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "child")) return child();
    const int runs = argc > 1 ? std::atoi(argv[1]) : 20;
    char self[MAX_PATH];
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    int ok = 0;
    for (int i = 0; i < runs; ++i) {
        char cmd[MAX_PATH + 16];
        std::snprintf(cmd, sizeof cmd, "\"%s\" child", self);
        STARTUPINFOA si{sizeof si};
        PROCESS_INFORMATION pi{};
        if (!CreateProcessA(self, cmd, nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, nullptr, &si, &pi)) {
            std::printf("%2d: CreateProcess %lu\n", i, GetLastError());
            continue;
        }
        const int busy = show_busy(pi.hProcess);
        void* r = VirtualAllocEx(pi.hProcess, reinterpret_cast<void*>(kBase), kSize, MEM_RESERVE, PAGE_NOACCESS);
        const DWORD err = r ? 0 : GetLastError();
        ResumeThread(pi.hThread);
        WaitForSingleObject(pi.hProcess, 10000);
        DWORD code = 99;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        const bool good = busy == 0 && r == reinterpret_cast<void*>(kBase) && code == 0;
        ok += good;
        std::printf("%2d: belegt %d, Reservierung %s (Fehler %lu), Kind %lu: %s\n", i, busy, r ? "ok" : "abgelehnt", err,
                    code, good ? "ok" : "FEHLER");
    }
    std::printf("%d von %d Durchgängen ok\n", ok, runs);
    return ok == runs ? 0 : 1;
}
