// Runner der Engine-Tests: alle registrierten Tests, optional gefiltert nach Teil des Namens. Rückgabe 1 bei Fehlern.
#include "test.h"

#include "core/log.h"
#include "platform/platform.h"
#ifdef _WIN32
#include "mem_limit.h"
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <vector>

namespace test {
namespace {

struct Entry {
    const char* name;
    const char* file;
    Fn fn;
};

std::vector<Entry>& registry() {
    static std::vector<Entry> r;
    return r;
}

int g_failures = 0;  // im laufenden Test
std::string g_temp_root;  // je Lauf eigener Ordner, damit parallele Läufe (mehrere Agents) sich nicht stören

void remove_tree(const std::string& dir) {
    std::vector<restta::platform::DirEntry> entries;
    if (!restta::platform::list_dir(dir, entries)) return;
    for (const auto& e : entries) {
        const std::string p = dir + "/" + e.name;
        if (e.is_dir) remove_tree(p);
        else restta::platform::remove_file(p);
    }
    restta::platform::remove_dir(dir);
}

}  // namespace

Registrar::Registrar(const char* name, const char* file, Fn fn) { registry().push_back({name, file, fn}); }

void fail(const char* file, int line, const std::string& what) {
    ++g_failures;
    std::printf("    %s:%d: %s\n", file, line, what.c_str());
}

std::string data_dir() {
    const char* d = std::getenv("RESTTA_DATA");
    if (!d || !*d) return {};
    std::string s(d);
    if (s.back() != '/' && s.back() != '\\') s += '/';
    return s;
}

std::string temp_dir(const char* name) {
    if (g_temp_root.empty()) {
        std::string base;
        for (const char* var : {"TMPDIR", "TEMP", "TMP"}) {
            if (const char* v = std::getenv(var); v && *v) {
                base = v;
                break;
            }
        }
        if (base.empty()) base = "/tmp";
        if (base.back() != '/' && base.back() != '\\') base += '/';
        const auto stamp = static_cast<long long>(restta::platform::now_seconds() * 1e6);
        g_temp_root = base + "restta_tests_" + std::to_string(stamp);
        restta::platform::make_dir(g_temp_root);
    }
    const std::string dir = g_temp_root + "/" + name;
    remove_tree(dir);
    restta::platform::make_dir(dir);
    return dir + "/";
}

}  // namespace test

int main(int argc, char** argv) {
#ifdef _WIN32
    limit_test_memory();  // Handbuch 18: 4 GB je Prozess, auch für Kindprozesse
#endif
    restta::log::set_level(restta::log::Level::Warn);  // Tests sollen still sein, Warnungen sichtbar
    restta::log::set_echo(true);
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int passed = 0, failed = 0, skipped = 0;
    for (const auto& t : test::registry()) {
        if (filter && !std::strstr(t.name, filter)) continue;
        test::g_failures = 0;
        const char* status = "ok";
        std::string note;
        try {
            t.fn();
        } catch (const test::Abort&) {
        } catch (const test::Skip& s) {
            status = "übersprungen";
            note = s.reason;
        } catch (const std::exception& e) {
            test::fail(t.file, 0, std::string("Ausnahme: ") + e.what());
        }
        if (test::g_failures) {
            status = "FEHLER";
            ++failed;
        } else if (!note.empty()) {
            ++skipped;
        } else {
            ++passed;
        }
        std::printf("%-12s %s%s%s\n", status, t.name, note.empty() ? "" : "  (", note.empty() ? "" : (note + ")").c_str());
    }
    std::printf("\n%d ok, %d Fehler, %d übersprungen\n", passed, failed, skipped);
    if (!test::g_temp_root.empty()) test::remove_tree(test::g_temp_root);  // nichts im Temp-Ordner zurücklassen
    return failed ? 1 : 0;
}
