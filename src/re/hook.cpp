#include "re.h"

#include <windows.h>

#include <cstring>
#include <fstream>
#include <unordered_map>

namespace re {

std::vector<Hook>& hooks() {
    static std::vector<Hook> list;  // Funktions-Static: unabhängig von der Init-Reihenfolge der Übersetzungseinheiten
    return list;
}

int register_hook(uint32_t addr, void* fn, const char* name, const char* expect) {
    hooks().push_back({addr, fn, name, expect});
    return static_cast<int>(hooks().size());
}

std::vector<Redirect>& redirects() {
    static std::vector<Redirect> list;
    return list;
}

int register_redirect(uint32_t ref, void* fn, uint32_t old, const char* owner) {
    redirects().push_back({ref, fn, old, owner});
    return static_cast<int>(redirects().size());
}

static void* g_resource_module;

void set_resource_module(void* module) {
    g_resource_module = module;
}

void* resource_module() {
    return g_resource_module ? g_resource_module : global<void*>(0x5bc838);
}

static int hexval(char c) {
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

bool listed(std::string_view list, std::string_view name, uint32_t addr) {
    while (!list.empty()) {
        size_t comma = list.find(',');
        std::string_view item = list.substr(0, comma);
        if (item == "all" || item == name) return true;
        if (size_t dash = item.find('-'); addr && dash != std::string_view::npos) {
            const unsigned long lo = std::strtoul(std::string(item.substr(0, dash)).c_str(), nullptr, 16);
            const unsigned long hi = std::strtoul(std::string(item.substr(dash + 1)).c_str(), nullptr, 16);
            if (addr >= lo && addr < hi) return true;
        }
        if (comma == std::string_view::npos) break;
        list.remove_prefix(comma + 1);
    }
    return false;
}

// Eingänge, die install_all ersetzt (true: JMP gesetzt) oder als Fragment geprüft hat (false), für poison_bodies.
static std::unordered_map<uint32_t, bool>& installed() {
    static std::unordered_map<uint32_t, bool> m;
    return m;
}

int install_all(std::string_view disabled, bool image) {
    int ok = 0;
    std::vector<uint8_t> want;
    for (const Hook& h : hooks()) {
        auto* target = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(h.addr));
        if (listed(disabled, h.name, h.addr)) {
            log("aus    0x%06x %s (STTA_RE_OFF)\n", h.addr, h.name);
            continue;
        }
        if (!parse_hex(h.expect, want) || want.empty()) {
            log("FEHLER 0x%06x %s: erwartete Bytes ungültig\n", h.addr, h.name);
            continue;
        }
        if (!image && std::memcmp(target, want.data(), want.size()) != 0) {
            log("FEHLER 0x%06x %s: Bytes am Original stimmen nicht, Original bleibt aktiv\n", h.addr, h.name);
            continue;
        }
        if (want.size() < 5) {
            // Fragment kürzer als ein JMP (die ganze Funktion; check_hooks.py prüft das gegen die Funktionsliste):
            // nicht patchen. Die Aufrufer sind nachgebaut und rufen den Nachbau direkt.
            log("geprüft 0x%06x %s (Fragment, %u Byte, nicht gepatcht)\n", h.addr, h.name,
                static_cast<unsigned>(want.size()));
            installed()[h.addr] = false;
            continue;
        }
        DWORD old = 0;
        if (!VirtualProtect(target, 5, PAGE_EXECUTE_READWRITE, &old)) {
            log("FEHLER 0x%06x %s: VirtualProtect %lu\n", h.addr, h.name, GetLastError());
            continue;
        }
        int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(h.fn) - (h.addr + 5));
        target[0] = 0xE9;
        std::memcpy(target + 1, &rel, 4);
        VirtualProtect(target, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), target, 5);
        log("ersetzt 0x%06x %s\n", h.addr, h.name);
        installed()[h.addr] = true;
        ++ok;
    }
    for (const Redirect& r : redirects()) {
        auto* slot = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(r.ref));
        if (listed(disabled, r.owner, r.old)) continue;
        if (*slot != r.old) {
            log("FEHLER Zeiger 0x%06x (%s): 0x%06x statt 0x%06x, bleibt\n", r.ref, r.owner, *slot, r.old);
            continue;
        }
        DWORD old = 0;
        if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) {
            log("FEHLER Zeiger 0x%06x (%s): VirtualProtect %lu\n", r.ref, r.owner, GetLastError());
            continue;
        }
        *slot = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(r.fn));
        VirtualProtect(slot, 4, old, &old);
        log("umgeleitet Zeiger 0x%06x (0x%06x -> %s)\n", r.ref, r.old, r.owner);
    }
    return ok;
}

int poison_bodies(const char* path) {
    std::ifstream in(path);
    if (!in) {
        log("FEHLER STTA_RE_POISON: %s nicht lesbar\n", path);
        return 0;
    }
    uint32_t entry = 0, lo = 0, hi = 0, bytes = 0, ranges = 0, skipped = 0;
    while (in >> std::hex >> entry >> lo >> hi) {
        auto it = installed().find(entry);
        if (it == installed().end() || hi < lo) {
            ++skipped;
            continue;
        }
        if (it->second && lo == entry) lo += 5;  // JMP am Eingang bleibt
        if (lo > hi) continue;
        auto* p = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(lo));
        size_t n = hi - lo + 1;
        DWORD old = 0;
        if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old)) continue;
        std::memset(p, 0xCC, n);
        VirtualProtect(p, n, old, &old);
        bytes += static_cast<uint32_t>(n);
        ++ranges;
    }
    FlushInstructionCache(GetCurrentProcess(), nullptr, 0);
    log("STTA_RE_POISON: %u Bereiche, %u Byte mit 0xCC gefüllt, %u ohne ersetzten Eingang übersprungen\n", ranges,
        bytes, skipped);
    return static_cast<int>(ranges);
}

}  // namespace re
