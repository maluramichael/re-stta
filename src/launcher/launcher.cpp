// stta.exe: startet StarshipTroopers.exe aus demselben Ordner und lädt stta-re.dll hinein, bevor Spielcode läuft.
//
// Ablauf: Prozess angehalten starten, an den Einsprungpunkt der Exe einen JMP auf einen Stub im Zielprozess
// schreiben, fortsetzen. Der Stub stellt die 5 Originalbytes am Einsprungpunkt wieder her, ruft
// LoadLibraryA("...stta-re.dll") (die DLL setzt in DllMain ihre Hooks, auch einen am Einsprungpunkt) und springt dorthin. Zu diesem Zeitpunkt hat der
// Windows-Loader alle Importe der Exe aufgelöst (D3D.dll, fmod.dll, ...). Scheitert LoadLibrary, beendet der Stub
// den Prozess mit Code 0xDEAD0001.
//
// Kommandozeile wird an das Spiel durchgereicht (z.B. "stta.exe nomovies debuglog"). Rückgabe: Exitcode des Spiels.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "mode.h"

namespace {

void fail(const char* what) {
    char msg[512];
    std::snprintf(msg, sizeof msg, "%s (Fehler %lu)", what, GetLastError());
    MessageBoxA(nullptr, msg, "stta", MB_ICONERROR);
    ExitProcess(1);
}

std::string dir_of_self() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s(path, n);
    return s.substr(0, s.find_last_of("\\/") + 1);
}

uint32_t entry_point_of(const std::string& exe) {
    HANDLE f = CreateFileA(exe.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) fail("StarshipTroopers.exe nicht gefunden");
    std::vector<uint8_t> head(4096);
    DWORD got = 0;
    ReadFile(f, head.data(), static_cast<DWORD>(head.size()), &got, nullptr);
    CloseHandle(f);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(head.data());
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(head.data() + dos->e_lfanew);
    if (got < 1024 || dos->e_magic != IMAGE_DOS_SIGNATURE || nt->Signature != IMAGE_NT_SIGNATURE) {
        fail("StarshipTroopers.exe ist keine PE-Datei");
    }
    return nt->OptionalHeader.ImageBase + nt->OptionalHeader.AddressOfEntryPoint;
}

void put32(std::vector<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back(static_cast<uint8_t>(x >> (8 * i)));
}

// Eigenes Image (#3175, docs/architektur.md): Bereich der Original-Exe. stta.exe liegt dafür fest bei 0x20000000.
constexpr uint32_t kImageBase = 0x400000, kImageEnd = 0x871000;

FARPROC re_export(const std::string& dir, const char* name) {
    HMODULE re = LoadLibraryA((dir + "stta-re.dll").c_str());
    if (!re) fail("stta-re.dll lässt sich nicht laden");
    FARPROC fn = GetProcAddress(re, name);
    if (!fn) fail("stta-re.dll ist zu alt (Export fehlt)");
    return fn;
}

// Wirt (STTA_HOST=1): Der Starter hat 0x400000..0x871000 reserviert. stta-re.dll legt dort das Image aus
// stta-image.bin an und setzt die Hooks, danach geht es am Einsprungpunkt der Exe weiter wie beim Original.
[[noreturn]] void host_main(const std::string& dir) {
    auto start = reinterpret_cast<int(__cdecl*)()>(re_export(dir, "re_image_start"));
    if (!start()) ExitProcess(0xDEAD0002);
    reinterpret_cast<void(__cdecl*)()>(static_cast<uintptr_t>(0x54eb3a))();
    ExitProcess(0);
}

// stta-image.bin aus der Original-Exe erzeugen (Rümpfe der ersetzten Funktionen gelöscht, image.cpp). Ohne
// Meldungsfenster: Das Setup ruft das mit /quiet auf, der Grund eines Fehlers steht in stta-re.log.
// Dazu stta-d3d-image.bin aus D3D_orig.dll (src/d3d/hook.cpp, Grund eines Fehlers in stta-d3d.log).
// Rückgabe: 0 beide erzeugt, Bit 1 Exe-Image fehlt, Bit 2 D3D-Image fehlt.
int make_image(const std::string& dir, const std::string& exe) {
    using Make = int(__cdecl*)(const char*, const char*);
    auto make = reinterpret_cast<Make>(re_export(dir, "re_make_image"));
    int rc = make(exe.c_str(), (dir + "stta-image.bin").c_str()) > 0 ? 0 : 1;
    HMODULE d3d = LoadLibraryA((dir + "D3D.dll").c_str());
    auto make_d3d = d3d ? reinterpret_cast<Make>(GetProcAddress(d3d, "d3d_make_image")) : nullptr;
    if (!make_d3d || make_d3d((dir + "D3D_orig.dll").c_str(), (dir + "stta-d3d-image.bin").c_str()) <= 0) rc |= 2;
    return rc;
}

// Sich selbst als Wirt angehalten starten, den Bereich des Images reservieren, fortsetzen. false: Image lief nicht
// an, bevor Spielcode lief, dann Hook-Betrieb versuchen. Sonst steht in rc der Exitcode des Spiels.
bool run_image(const std::string& dir, LPSTR args, int& rc) {
    char self[MAX_PATH];
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string cmdline = std::string("\"") + self + "\" " + args;
    SetEnvironmentVariableA("STTA_HOST", "1");
    STARTUPINFOA si{};
    si.cb = sizeof si;
    GetStartupInfoA(&si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(self, cmdline.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, dir.c_str(), &si,
                        &pi)) {
        fail("Wirt lässt sich nicht starten");
    }
    void* got = VirtualAllocEx(pi.hProcess, reinterpret_cast<void*>(static_cast<uintptr_t>(kImageBase)),
                               kImageEnd - kImageBase, MEM_RESERVE, PAGE_NOACCESS);
    if (got != reinterpret_cast<void*>(static_cast<uintptr_t>(kImageBase))) {
        // Unter XP nicht gemessen (#3175 Schritt 2): dann wie vor dem Image über die Original-Exe.
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return false;
    }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    // 0xDEAD0002: re_image_start gescheitert (Grund in stta-re.log), noch kein Spielcode gelaufen.
    rc = static_cast<int>(exit_code);
    return exit_code != 0xDEAD0002;
}

bool env_is(const char* name, const char* value) {
    char v[16] = {};
    return GetEnvironmentVariableA(name, v, sizeof v) > 0 && lstrcmpA(v, value) == 0;
}

}  // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR args, int) {
    const std::string dir = dir_of_self();
    if (env_is("STTA_HOST", "1")) host_main(dir);
    // Eigenes Image statt Original-Exe, sobald stta-image.bin da ist (Setup legt sie an). Regeln: mode.h.
    char image_env[4] = {};
    GetEnvironmentVariableA("STTA_IMAGE", image_env, sizeof image_env);
    const bool off_or_poison = GetEnvironmentVariableA("STTA_RE_OFF", nullptr, 0) > 1 ||
                               GetEnvironmentVariableA("STTA_RE_POISON", nullptr, 0) > 1;
    const bool image_file = GetFileAttributesA((dir + "stta-image.bin").c_str()) != INVALID_FILE_ATTRIBUTES;
    if (lstrcmpA(args, "--make-image") != 0 && launcher::use_image(image_file, image_env, off_or_poison)) {
        int rc = 0;
        if (run_image(dir, args, rc)) return rc;
        // Grund des Rückfalls aufheben, der Hook-Betrieb schreibt stta-re.log neu.
        MoveFileExA((dir + "stta-re.log").c_str(), (dir + "stta-re-image.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    }
    // Nach dem Setup (src/setup) steht dieser Starter selbst unter StarshipTroopers.exe, das Original des
    // Nvidia-Stands liegt als StarshipTroopers.orig.exe daneben. Im Entwicklungsordner fehlt die .orig.exe.
    std::string exe = dir + "StarshipTroopers.orig.exe";
    if (GetFileAttributesA(exe.c_str()) == INVALID_FILE_ATTRIBUTES) {
        exe = dir + "StarshipTroopers.exe";
        char self[MAX_PATH];
        GetModuleFileNameA(nullptr, self, MAX_PATH);
        if (lstrcmpiA(self, exe.c_str()) == 0) fail("StarshipTroopers.orig.exe fehlt (Original-Exe des Spiels)");
    }
    const std::string dll = dir + "stta-re.dll";
    if (GetFileAttributesA(dll.c_str()) == INVALID_FILE_ATTRIBUTES) fail("stta-re.dll fehlt neben stta.exe");
    if (lstrcmpA(args, "--make-image") == 0) return make_image(dir, exe);
    const uint32_t entry = entry_point_of(exe);

    std::string cmdline = "\"" + exe + "\" " + args;
    STARTUPINFOA si{};
    si.cb = sizeof si;
    GetStartupInfoA(&si);  // ShowWindow-Wunsch des Aufrufers weitergeben
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(exe.c_str(), cmdline.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, dir.c_str(),
                        &si, &pi)) {
        fail("StarshipTroopers.exe lässt sich nicht starten");
    }

    // Stub-Speicher: [DLL-Pfad 260][Originalbytes 8][Code]
    const uint32_t size = 512;
    auto base = reinterpret_cast<uintptr_t>(
        VirtualAllocEx(pi.hProcess, nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!base) fail("VirtualAllocEx");
    const uint32_t path_at = static_cast<uint32_t>(base), saved_at = path_at + 260, code_at = saved_at + 8;

    uint8_t original[5];
    SIZE_T io = 0;
    if (!ReadProcessMemory(pi.hProcess, reinterpret_cast<void*>(static_cast<uintptr_t>(entry)), original, 5, &io)) {
        fail("Einsprungpunkt nicht lesbar");
    }

    // kernel32 liegt in allen 32-Bit-Prozessen einer Sitzung an derselben Adresse.
    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    const auto load_library = reinterpret_cast<uint32_t>(GetProcAddress(k32, "LoadLibraryA"));
    const auto exit_process = reinterpret_cast<uint32_t>(GetProcAddress(k32, "ExitProcess"));

    std::vector<uint8_t> code;
    code.push_back(0x60);                         // pushad
    // Originalbytes zuerst zurück: so findet stta-re.dll in DllMain den echten Einsprungpunkt vor und darf ihn
    // selbst per RE_HOOK ersetzen (CRT-Startcode, #3174).
    code.push_back(0xBE); put32(code, saved_at);  // mov esi, saved
    code.push_back(0xBF); put32(code, entry);     // mov edi, entry
    code.push_back(0xB9); put32(code, 5);         // mov ecx, 5
    code.insert(code.end(), {0xF3, 0xA4});        // rep movsb
    code.push_back(0x68); put32(code, path_at);   // push dll_path
    code.push_back(0xB8); put32(code, load_library);  // mov eax, LoadLibraryA
    code.insert(code.end(), {0xFF, 0xD0});        // call eax
    code.insert(code.end(), {0x85, 0xC0});        // test eax, eax
    code.insert(code.end(), {0x75, 0x0C});        // jnz +12
    code.push_back(0x68); put32(code, 0xDEAD0001);    // push exitcode
    code.push_back(0xB8); put32(code, exit_process);  // mov eax, ExitProcess
    code.insert(code.end(), {0xFF, 0xD0});        // call eax
    code.push_back(0x61);                         // popad
    code.push_back(0x68); put32(code, entry);     // push entry
    code.push_back(0xC3);                         // ret

    std::vector<uint8_t> block(size, 0);
    std::memcpy(block.data(), dll.c_str(), dll.size() + 1);
    std::memcpy(block.data() + 260, original, 5);
    std::memcpy(block.data() + 268, code.data(), code.size());
    if (!WriteProcessMemory(pi.hProcess, reinterpret_cast<void*>(base), block.data(), size, &io)) {
        fail("Stub nicht schreibbar");
    }

    // Einsprungpunkt beschreibbar machen (bleibt so, der Stub schreibt die Originalbytes zurück) und umbiegen.
    DWORD old = 0;
    auto* ep = reinterpret_cast<void*>(static_cast<uintptr_t>(entry));
    if (!VirtualProtectEx(pi.hProcess, ep, 5, PAGE_EXECUTE_READWRITE, &old)) fail("VirtualProtectEx");
    uint8_t jmp[5] = {0xE9};
    const int32_t rel = static_cast<int32_t>(code_at - (entry + 5));
    std::memcpy(jmp + 1, &rel, 4);
    if (!WriteProcessMemory(pi.hProcess, ep, jmp, 5, &io)) fail("Einsprungpunkt nicht schreibbar");
    FlushInstructionCache(pi.hProcess, ep, 5);

    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    if (exit_code == 0xDEAD0001) {
        MessageBoxA(nullptr, "stta-re.dll konnte im Spielprozess nicht geladen werden.", "stta", MB_ICONERROR);
    }
    return static_cast<int>(exit_code);
}
