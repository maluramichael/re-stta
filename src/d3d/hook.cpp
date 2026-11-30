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

}  // namespace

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
    g_orig = LoadLibraryA("D3D_orig.dll");
    if (!g_orig) {
        log("FEHLER: D3D_orig.dll nicht geladen (%lu)\n", GetLastError());
        return nullptr;
    }
    g_delta = reinterpret_cast<intptr_t>(g_orig) - static_cast<intptr_t>(kGhidraBase);
    log("D3D_orig.dll bei %p, delta %+lld\n", static_cast<void*>(g_orig), static_cast<long long>(g_delta));
    install_all();
    return g_orig;
}

}  // namespace d3d

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_DETACH) {
        if (d3d::g_orig) FreeLibrary(d3d::g_orig);
    }
    return TRUE;
}
