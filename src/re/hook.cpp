#include "re.h"

#include <windows.h>

#include <cstring>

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

bool listed(std::string_view list, std::string_view name) {
    while (!list.empty()) {
        size_t comma = list.find(',');
        std::string_view item = list.substr(0, comma);
        if (item == "all" || item == name) return true;
        if (comma == std::string_view::npos) break;
        list.remove_prefix(comma + 1);
    }
    return false;
}

int install_all(std::string_view disabled) {
    int ok = 0;
    std::vector<uint8_t> want;
    for (const Hook& h : hooks()) {
        auto* target = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(h.addr));
        if (listed(disabled, h.name)) {
            log("aus    0x%06x %s (STTA_RE_OFF)\n", h.addr, h.name);
            continue;
        }
        if (!parse_hex(h.expect, want) || want.empty()) {
            log("FEHLER 0x%06x %s: erwartete Bytes ungültig\n", h.addr, h.name);
            continue;
        }
        if (std::memcmp(target, want.data(), want.size()) != 0) {
            log("FEHLER 0x%06x %s: Bytes am Original stimmen nicht, Original bleibt aktiv\n", h.addr, h.name);
            continue;
        }
        if (want.size() < 5) {
            // Fragment kürzer als ein JMP (die ganze Funktion; check_hooks.py prüft das gegen die Funktionsliste):
            // nicht patchen. Die Aufrufer sind nachgebaut und rufen den Nachbau direkt.
            log("geprüft 0x%06x %s (Fragment, %u Byte, nicht gepatcht)\n", h.addr, h.name,
                static_cast<unsigned>(want.size()));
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
        ++ok;
    }
    for (const Redirect& r : redirects()) {
        auto* slot = reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(r.ref));
        if (listed(disabled, r.owner)) continue;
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

}  // namespace re
