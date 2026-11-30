// Laden von D3D_orig.dll und Setzen der Hooks relativ zur Ladeadresse (siehe hook.h).
#include "hook.h"
#include "reloc.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace d3d {
namespace {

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
            if (e[i] >> 12 == IMAGE_REL_BASED_HIGHLOW) out.push_back(kGhidraBase + blk->VirtualAddress + (e[i] & 0xfff));
        }
        pos += blk->SizeOfBlock;
    }
    std::sort(out.begin(), out.end());
    return out;
}

void install_all() {
    for (auto* fn : inits()) fn();  // Zellen der naked-Nachbauten füllen (delta steht fest), vor dem ersten Hook
    std::vector<uint32_t> relocs = g_delta ? highlow_relocs(g_orig) : std::vector<uint32_t>{};
    int ok = 0;
    std::vector<uint8_t> want;
    for (const Hook& h : hooks()) {
        auto* target = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(h.va) + g_delta);
        if (off(h.name)) {
            log("aus    0x%08x %s (STTA_D3D_OFF)\n", h.va, h.name);
            continue;
        }
        if (!parse_hex(h.expect, want) || want.size() < 5) {
            log("FEHLER 0x%08x %s: erwartete Bytes ungültig oder kürzer als 5\n", h.va, h.name);
            continue;
        }
        // Fenster mit 3 Byte Rand aus dem geladenen Modul, absolute Adressen um delta zurückrechnen, dann mit den
        // Bytes der Datei vergleichen (reloc.h).
        std::vector<uint8_t> win(want.size() + 6);
        std::memcpy(win.data(), target - 3, win.size());
        unrelocate(win.data(), win.size(), h.va - 3, relocs, g_delta);
        if (std::memcmp(win.data() + 3, want.data(), want.size()) != 0) {
            log("FEHLER 0x%08x %s: Bytes am Original stimmen nicht, Original bleibt aktiv\n", h.va, h.name);
            continue;
        }
        DWORD old = 0;
        if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) {
            log("FEHLER 0x%08x %s: VirtualProtect %lu\n", h.va, h.name, GetLastError());
            continue;
        }
        int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(h.fn) - (reinterpret_cast<uintptr_t>(target) + 5));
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
    if (!base) base = static_cast<uint8_t*>(VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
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
            *reinterpret_cast<uint32_t*>(base + (at - kGhidraBase)) += static_cast<uint32_t>(delta);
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
            const char* name = by_ordinal ? reinterpret_cast<const char*>(static_cast<uintptr_t>(IMAGE_ORDINAL32(names->u1.Ordinal)))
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
        if (std::strcmp(reinterpret_cast<const char*>(base + names[i]), name) == 0) return base + functions[ordinals[i]];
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
    auto* base = map_dll("D3D_orig.dll");
    if (!base) {
        log("FEHLER: D3D_orig.dll nicht angelegt (%lu)\n", GetLastError());
        return nullptr;
    }
    g_orig = reinterpret_cast<HMODULE>(base);
    g_delta = reinterpret_cast<intptr_t>(g_orig) - static_cast<intptr_t>(kGhidraBase);
    log("D3D_orig.dll selbst angelegt bei %p, delta %+lld, Dialog 0x65 %s\n", static_cast<void*>(g_orig),
        static_cast<long long>(g_delta), FindResourceA(g_orig, MAKEINTRESOURCEA(0x65), RT_DIALOG) ? "da" : "FEHLT");
    // Wie bisher beim LoadLibraryA: erst der Startcode der DLL (_CRT_INIT, DllMain), dann die Hooks.
    if (!entry_of(g_orig)(reinterpret_cast<HINSTANCE>(g_orig), DLL_PROCESS_ATTACH, nullptr)) {
        log("FEHLER: Startcode von D3D_orig.dll meldet Fehler\n");
        return g_orig = nullptr;
    }
    install_all();
    return g_orig;
}

}  // namespace d3d

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    // Statt FreeLibrary: Ende-Code der selbst angelegten DLL (CRT: Dateien schließen, Heap freigeben).
    if (reason == DLL_PROCESS_DETACH && d3d::g_orig) {
        d3d::entry_of(d3d::g_orig)(reinterpret_cast<HINSTANCE>(d3d::g_orig), DLL_PROCESS_DETACH, nullptr);
    }
    return TRUE;
}
