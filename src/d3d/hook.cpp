// Laden von D3D_orig.dll und Setzen der Hooks relativ zur Ladeadresse (siehe hook.h).
#include "hook.h"
#include "reloc.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "../launcher/mode.h"
#include "../re/image.h"
#include "../setup/sha256.h"

namespace d3d {
namespace {

// stta-d3d-image.bin (#3175 Schritt 5b): D3D.dll des Nvidia-Stands mit gelöschten Rümpfen der ersetzten Funktionen.
constexpr char kImageFile[] = "stta-d3d-image.bin";
constexpr char kDllSha256[] = "47da49497be2f0c0688411e01936e530beefc0e3284002c22ed639b109168faa";
constexpr re::Body kBodies[] = {
#include "bodies.inc"
};

struct Hook {
    uint32_t va;
    void* fn;
    const char* name;
    const char* expect;
};

std::vector<Hook>& hooks() {
    static std::vector<Hook> list;  // Funktions-Static: unabhängig von der Init-Reihenfolge
    return list;
}

std::vector<void (*)()>& inits() {
    static std::vector<void (*)()> list;
    return list;
}

HMODULE g_orig = nullptr;
bool g_mapped = false;  // g_orig selbst angelegt (stta-d3d-image.bin), sonst vom Windows-Lader
intptr_t g_delta = 0;
FILE* g_log = nullptr;

int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool parse_hex(std::string_view text, std::vector<uint8_t>& out) {
    out.clear();
    int hi = -1;
    for (char c : text) {
        if (c == ' ') continue;
        int v = hexval(c);
        if (v < 0) return false;
        if (hi < 0) {
            hi = v;
        } else {
            out.push_back(static_cast<uint8_t>(hi << 4 | v));
            hi = -1;
        }
    }
    return hi < 0;
}

// Stellen (als Ghidra-Adresse) mit absoluter 32-Bit-Adresse laut Relocation-Tabelle des geladenen Moduls.
std::vector<uint32_t> highlow_relocs(HMODULE mod) {
    std::vector<uint32_t> out;
    auto* base = reinterpret_cast<uint8_t*>(mod);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    for (uint32_t pos = 0; pos + sizeof(IMAGE_BASE_RELOCATION) <= dir.Size;) {
        auto* blk = reinterpret_cast<IMAGE_BASE_RELOCATION*>(base + dir.VirtualAddress + pos);
        if (blk->SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION)) break;
        auto* e = reinterpret_cast<uint16_t*>(blk + 1);
        for (size_t i = 0; i < (blk->SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / 2; ++i) {
            if (e[i] >> 12 == IMAGE_REL_BASED_HIGHLOW)
                out.push_back(kGhidraBase + blk->VirtualAddress + (e[i] & 0xfff));
        }
        pos += blk->SizeOfBlock;
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Erwartete Bytes am Hook-Ziel: Fenster mit 3 Byte Rand aus dem geladenen Modul, absolute Adressen um delta
// zurückrechnen, dann mit den Bytes der Datei vergleichen (reloc.h). Fehler werden geloggt.
bool bytes_match(const Hook& h, const uint8_t* target, const std::vector<uint32_t>& relocs) {
    std::vector<uint8_t> want;
    if (!parse_hex(h.expect, want) || want.empty()) {
        log("FEHLER 0x%08x %s: erwartete Bytes ungültig\n", h.va, h.name);
        return false;
    }
    std::vector<uint8_t> win(want.size() + 6);
    std::memcpy(win.data(), target - 3, win.size());
    unrelocate(win.data(), win.size(), h.va - 3, relocs, g_delta);
    if (std::memcmp(win.data() + 3, want.data(), want.size()) != 0) {
        log("FEHLER 0x%08x %s: Bytes am Original stimmen nicht, Original bleibt aktiv\n", h.va, h.name);
        return false;
    }
    return true;
}

// wiped: Image mit gelöschten Rümpfen, dort entfällt der Bytevergleich (die SHA256-Prüfung in d3d_make_image steht
// dafür) und STTA_D3D_OFF ist leer (sonst wäre das Image nicht gewählt, ensure_orig).
void install_all(bool wiped) {
    for (auto* fn : inits()) fn();  // Zellen der naked-Nachbauten füllen (delta steht fest), vor dem ersten Hook
    std::vector<uint32_t> relocs = g_delta && !wiped ? highlow_relocs(g_orig) : std::vector<uint32_t>{};
    int ok = 0;
    for (const Hook& h : hooks()) {
        auto* target = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(h.va) + g_delta);
        if (!wiped && off(h.name)) {
            log("aus    0x%08x %s (STTA_D3D_OFF)\n", h.va, h.name);
            continue;
        }
        if (!wiped && !bytes_match(h, target, relocs)) continue;
        if (std::vector<uint8_t> want; parse_hex(h.expect, want) && want.size() < 5) {
            // Fragment kürzer als ein JMP (die ganze Funktion, weniger als 5 Byte; check_d3d_hooks.py prüft das gegen
            // die Funktionsliste): nicht patchen. Die Aufrufer sind nachgebaut und rufen den Nachbau über ihre Zelle.
            log("geprüft 0x%08x %s (Fragment, nicht gepatcht)\n", h.va, h.name);
            continue;
        }
        DWORD old = 0;
        if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) {
            log("FEHLER 0x%08x %s: VirtualProtect %lu\n", h.va, h.name, GetLastError());
            continue;
        }
        int32_t rel =
            static_cast<int32_t>(reinterpret_cast<uintptr_t>(h.fn) - (reinterpret_cast<uintptr_t>(target) + 5));
        target[0] = 0xE9;
        std::memcpy(target + 1, &rel, 4);
        VirtualProtect(target, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), target, 5);
        log("ersetzt 0x%08x %s\n", h.va, h.name);
        ++ok;
    }
    log("stta-d3d: %d von %zu Funktionen ersetzt\n", ok, hooks().size());
}

using DllEntry = BOOL(WINAPI*)(HINSTANCE, DWORD, LPVOID);

// Original-DLL selbst anlegen statt LoadLibraryA (#3175 Schritt 5, docs/architektur.md): Abschnitte kopieren,
// Relocations um delta verschieben, Importe auflösen. Der Windows-Lader kennt das Modul nicht, darum laufen
// GetProcAddress und FreeLibrary darauf nicht (orig_export, DllMain unten). TLS hat die DLL nicht, ihre CRT ist
// single-threaded (Thread-Meldungen wirkungslos), hInstance nutzen nur die Dialoge von SPPD_Configure.
// ponytail: alles PAGE_EXECUTE_READWRITE statt Schutz je Abschnitt; Schutz setzen, falls je etwas darauf baut.
uint8_t* map_dll(const char* path) {
    std::vector<uint8_t> file;
    if (FILE* f = nullptr; fopen_s(&f, path, "rb") == 0 && f) {
        std::fseek(f, 0, SEEK_END);
        file.resize(static_cast<size_t>(std::ftell(f)));
        std::fseek(f, 0, SEEK_SET);
        if (std::fread(file.data(), 1, file.size(), f) != file.size()) file.clear();
        std::fclose(f);
    }
    if (file.size() < 0x400) return nullptr;
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(file.data());
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || static_cast<size_t>(dos->e_lfanew) + 0x200 > file.size()) return nullptr;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(file.data() + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.ImageBase != kGhidraBase) return nullptr;
    const uint32_t size = nt->OptionalHeader.SizeOfImage;
    auto* base = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(static_cast<uintptr_t>(kGhidraBase)), size,
                                                    MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    if (!base)
        base = static_cast<uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    if (!base) return nullptr;
    std::memcpy(base, file.data(), nt->OptionalHeader.SizeOfHeaders);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        const uint32_t n = sec->SizeOfRawData < sec->Misc.VirtualSize ? sec->SizeOfRawData : sec->Misc.VirtualSize;
        std::memcpy(base + sec->VirtualAddress, file.data() + sec->PointerToRawData, n);  // Rest bleibt 0 (BSS)
    }
    const intptr_t delta = reinterpret_cast<intptr_t>(base) - static_cast<intptr_t>(kGhidraBase);
    if (delta) {
        for (uint32_t at : highlow_relocs(reinterpret_cast<HMODULE>(base))) {
            auto& cell = *reinterpret_cast<uint32_t*>(base + (at - kGhidraBase));
            // In gelöschten Rümpfen bleibt 0xCC stehen (Falle für den Fänger unten), keine gültige Adresse der DLL.
            if (cell != 0xCCCCCCCC) cell += static_cast<uint32_t>(delta);
        }
    }
    const auto& imports = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    for (auto* imp = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + imports.VirtualAddress); imp->Name; ++imp) {
        const char* dll = reinterpret_cast<const char*>(base + imp->Name);
        HMODULE m = LoadLibraryA(dll);
        if (!m) {
            log("FEHLER: %s für D3D_orig nicht ladbar (%lu)\n", dll, GetLastError());
            return nullptr;
        }
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA32*>(
            base + (imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk));
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA32*>(base + imp->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            const bool by_ordinal = IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal);
            const char* name =
                by_ordinal ? reinterpret_cast<const char*>(static_cast<uintptr_t>(IMAGE_ORDINAL32(names->u1.Ordinal)))
                           : reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name;
            FARPROC fn = GetProcAddress(m, name);
            if (!fn) {
                log("FEHLER: %s!%s für D3D_orig fehlt\n", dll, by_ordinal ? "#" : name);
                return nullptr;
            }
            slots->u1.Function = static_cast<DWORD>(reinterpret_cast<uintptr_t>(fn));
        }
    }
    return base;
}

// Läuft in der Image-DLL ein gelöschter Rumpf (0xCC im Code der DLL), Adresse loggen und beenden, wie image_veh
// der Exe (src/re/image.cpp).
uint32_t g_code_lo = 0, g_code_hi = 0;

LONG CALLBACK image_veh(EXCEPTION_POINTERS* e) {
    const auto* r = e->ExceptionRecord;
    const auto at = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(r->ExceptionAddress));
    if (r->ExceptionCode == EXCEPTION_BREAKPOINT && at >= g_code_lo && at < g_code_hi) {
        log("IMAGE: Originalcode der DLL bei 0x%08x (Ghidra) ausgeführt, Ende\n", static_cast<uint32_t>(at - g_delta));
        TerminateProcess(GetCurrentProcess(), 0xDEAD0004);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void watch_code(uint8_t* base) {
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        g_code_lo = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(base)) + sec->VirtualAddress;
        g_code_hi = g_code_lo + sec->Misc.VirtualSize;
    }
    AddVectoredExceptionHandler(1, image_veh);
}

DllEntry entry_of(HMODULE mod) {
    auto* base = reinterpret_cast<uint8_t*>(mod);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return reinterpret_cast<DllEntry>(base + nt->OptionalHeader.AddressOfEntryPoint);
}

}  // namespace

void* orig_export(const char* name) {
    auto* base = reinterpret_cast<uint8_t*>(ensure_orig());
    if (!base) return nullptr;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* exp = reinterpret_cast<IMAGE_EXPORT_DIRECTORY*>(
        base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress);
    auto* names = reinterpret_cast<uint32_t*>(base + exp->AddressOfNames);
    auto* ordinals = reinterpret_cast<uint16_t*>(base + exp->AddressOfNameOrdinals);
    auto* functions = reinterpret_cast<uint32_t*>(base + exp->AddressOfFunctions);
    for (uint32_t i = 0; i < exp->NumberOfNames; ++i) {
        if (std::strcmp(reinterpret_cast<const char*>(base + names[i]), name) == 0)
            return base + functions[ordinals[i]];
    }
    log("FEHLER: Export %s fehlt in D3D_orig\n", name);
    return nullptr;
}

void log(const char* fmt, ...) {
    if (!g_log) fopen_s(&g_log, "stta-d3d.log", "w");
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fflush(g_log);
}

bool off(const char* name) {
    std::string v(GetEnvironmentVariableA("STTA_D3D_OFF", nullptr, 0), '\0');
    if (v.empty()) return false;
    v.resize(GetEnvironmentVariableA("STTA_D3D_OFF", v.data(), static_cast<DWORD>(v.size())));
    std::string_view list = v;
    while (!list.empty()) {
        size_t comma = list.find(',');
        std::string_view item = list.substr(0, comma);
        if (item == "all" || item == name) return true;
        if (comma == std::string_view::npos) break;
        list.remove_prefix(comma + 1);
    }
    return false;
}

int register_hook(uint32_t va, void* fn, const char* name, const char* expect) {
    hooks().push_back({va, fn, name, expect});
    return static_cast<int>(hooks().size());
}

int register_init(void (*fn)()) {
    inits().push_back(fn);
    return static_cast<int>(inits().size());
}

intptr_t delta() {
    return g_delta;
}

HMODULE ensure_orig() {
    if (g_orig) return g_orig;
    // Image wie bei der Exe (launcher::use_image): sobald stta-d3d-image.bin da ist, außer STTA_IMAGE=0 oder
    // STTA_D3D_OFF (braucht den Originalcode). Sonst, oder wenn das Image nicht anzulegen ist, D3D_orig.dll.
    char image_env[4] = {};
    GetEnvironmentVariableA("STTA_IMAGE", image_env, sizeof image_env);
    const bool d3d_off = GetEnvironmentVariableA("STTA_D3D_OFF", nullptr, 0) > 1;
    bool wiped = launcher::use_image(GetFileAttributesA(kImageFile) != INVALID_FILE_ATTRIBUTES, image_env, d3d_off);
    uint8_t* base = wiped ? map_dll(kImageFile) : nullptr;
    if (!base && wiped) log("FEHLER: %s nicht angelegt, weiter mit D3D_orig.dll\n", kImageFile);
    g_mapped = base != nullptr;
    if (!base) {
        // Ohne Image der Windows-Lader wie vor #3175 (Startcode läuft dabei im LoadLibraryA, Hooks danach):
        // Hook-Betrieb und Gegenproben bleiben so auch unter XP beim geprüften Weg.
        wiped = false;
        g_orig = LoadLibraryA("D3D_orig.dll");
        if (!g_orig) {
            log("FEHLER: D3D_orig.dll nicht geladen (%lu)\n", GetLastError());
            return nullptr;
        }
        g_delta = reinterpret_cast<intptr_t>(g_orig) - static_cast<intptr_t>(kGhidraBase);
        log("D3D_orig.dll bei %p, delta %+lld\n", static_cast<void*>(g_orig), static_cast<long long>(g_delta));
        install_all(false);
        return g_orig;
    }
    if (!base) {
        log("FEHLER: D3D_orig.dll nicht angelegt (%lu)\n", GetLastError());
        return nullptr;
    }
    g_orig = reinterpret_cast<HMODULE>(base);
    g_delta = reinterpret_cast<intptr_t>(g_orig) - static_cast<intptr_t>(kGhidraBase);
    log("%s selbst angelegt bei %p, delta %+lld, Dialog 0x65 %s\n", kImageFile, static_cast<void*>(g_orig),
        static_cast<long long>(g_delta), FindResourceA(g_orig, MAKEINTRESOURCEA(0x65), RT_DIALOG) ? "da" : "FEHLT");
    // Im Image sind die Rümpfe der Nachbauten gelöscht, die der Startcode der DLL ruft: erst die Hooks, dann
    // _CRT_INIT und DllMain der DLL.
    watch_code(base);
    install_all(true);
    if (!entry_of(g_orig)(reinterpret_cast<HINSTANCE>(g_orig), DLL_PROCESS_ATTACH, nullptr)) {
        log("FEHLER: Startcode der DLL meldet Fehler\n");
        return g_orig = nullptr;
    }
    return g_orig;
}

}  // namespace d3d

// stta-d3d-image.bin aus D3D_orig.dll erzeugen (Nvidia-Stand, SHA256-Prüfung), Rümpfe aller per D3D_HOOK ersetzten
// Funktionen mit 0xCC gefüllt. Aufruf: stta.exe --make-image. Rückgabe: Zahl der gelöschten Byte, 0 bei Fehler
// Testschalter STTA_WIPE_TEXT=exe|d3d|all (#3175): ganzen Codeabschnitt dieses Moduls im Image löschen.
static bool wipe_text(const char* module) {
    char v[16] = {};
    GetEnvironmentVariableA("STTA_WIPE_TEXT", v, sizeof v);
    return std::strcmp(v, "all") == 0 || std::strcmp(v, module) == 0;
}

// (Grund in stta-d3d.log).
extern "C" __declspec(dllexport) int __cdecl d3d_make_image(const char* src, const char* out) {
    using namespace d3d;
    std::vector<uint8_t> file;
    if (FILE* f = nullptr; fopen_s(&f, src, "rb") == 0 && f) {
        std::fseek(f, 0, SEEK_END);
        file.resize(static_cast<size_t>(std::ftell(f)));
        std::fseek(f, 0, SEEK_SET);
        if (std::fread(file.data(), 1, file.size(), f) != file.size()) file.clear();
        std::fclose(f);
    }
    char hex[65] = {};
    if (!file.empty()) sha256_hex(file.data(), static_cast<unsigned>(file.size()), hex);
    if (std::strcmp(hex, kDllSha256) != 0) {
        log("d3d_make_image: %s fehlt oder ist nicht die D3D.dll des Nvidia-Stands (SHA256 %s)\n", src, hex);
        return 0;
    }
    std::unordered_set<uint32_t> hooked;
    for (const Hook& h : hooks()) hooked.insert(h.va);
    auto* nt =
        reinterpret_cast<IMAGE_NT_HEADERS32*>(file.data() + reinterpret_cast<IMAGE_DOS_HEADER*>(file.data())->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    size_t wiped = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        wiped += re::wipe_bodies(file.data(), file.size(), kGhidraBase + sec->VirtualAddress, sec->PointerToRawData,
                                 sec->SizeOfRawData, kBodies, [&](uint32_t e) { return hooked.count(e) != 0; });
        // Testschalter (#3175): ganzen Codeabschnitt löschen, auch Lücken und Sprungtabellen. Läuft das Spiel damit,
        // liest und führt kein Nachbau mehr Originalbytes aus .text aus.
        if (wipe_text("d3d") && sec->PointerToRawData < file.size()) {
            const size_t len = (std::min)(static_cast<size_t>(sec->SizeOfRawData),
                                          static_cast<size_t>(file.size() - sec->PointerToRawData));
            std::memset(file.data() + sec->PointerToRawData, 0xCC, len);
            wiped = len;
        }
    }
    FILE* f = nullptr;
    if (fopen_s(&f, out, "wb") != 0 || !f || std::fwrite(file.data(), 1, file.size(), f) != file.size()) {
        if (f) std::fclose(f);
        log("d3d_make_image: %s nicht schreibbar\n", out);
        return 0;
    }
    std::fclose(f);
    log("d3d_make_image: %s geschrieben, %zu Byte Originalcode gelöscht (%zu Hooks)\n", out, wiped, hooked.size());
    return static_cast<int>(wiped);
}

namespace d3d {}  // namespace d3d

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    // Statt FreeLibrary: Ende-Code der selbst angelegten DLL (CRT: Dateien schließen, Heap freigeben).
    if (reason == DLL_PROCESS_DETACH && d3d::g_orig && !d3d::g_mapped) FreeLibrary(d3d::g_orig);
    if (reason == DLL_PROCESS_DETACH && d3d::g_orig && d3d::g_mapped) {
        d3d::entry_of(d3d::g_orig)(reinterpret_cast<HINSTANCE>(d3d::g_orig), DLL_PROCESS_DETACH, nullptr);
    }
    return TRUE;
}
