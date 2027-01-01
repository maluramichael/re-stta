// Runner der Engine-Tests: alle registrierten Tests, optional gefiltert nach Teil des Namens oder, mit
// "tests/<folder>/", nach dem Ordner der Testdatei (tools/affected.py); mehrere Filter addieren sich. Rückgabe 1 bei
// Fehlern.
// Ein Lauf ohne Filter schreibt test-results.json neben die Exe (Handbuch 16), Eingabe für tools/engine_progress.py.
#include "test.h"

#include "core/log.h"
#include "platform/platform.h"
#include "re/leak_check.h"
#ifdef _WIN32
#include "mem_limit.h"  // bringt windows.h mit
#endif
#ifdef _MSC_VER
#include <crtdbg.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <map>
#include <set>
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

// Zustand des Laufs, den fail() und temp_dir() von überall erreichen.
struct RunState {
    int failures = 0;       // im laufenden Test
    std::string temp_root;  // je Lauf eigener Ordner, damit parallele Läufe (mehrere Agents) sich nicht stören
};

RunState& run_state() {
    static RunState s;
    return s;
}

void remove_tree(const std::string& dir) {
    std::vector<restta::platform::DirEntry> entries;
    if (!restta::platform::list_dir(dir, entries)) return;
    for (const auto& e : entries) {
        const std::string p = dir + "/" + e.name;
        if (e.is_dir)
            remove_tree(p);
        else
            restta::platform::remove_file(p);
    }
    restta::platform::remove_dir(dir);
}

// Nie ein Dialog auf dem Desktop (Handbuch 18): Prüfungen der Debug-Laufzeit, abort() und Abstürze gehen nach stderr
// und beenden den Lauf, statt auf einen Klick zu warten.
void no_dialogs() {
#ifdef _MSC_VER
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _CALL_REPORTFAULT);
#ifdef _DEBUG
    for (const int kind : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}) {
        _CrtSetReportMode(kind, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(kind, _CRTDBG_FILE_STDERR);
    }
#endif
#endif
}

// Ergebnis eines vollen Laufs. Sortiert nach Namen; tragen zwei Tests denselben Namen, zählt er nur, wenn beide
// bestanden.
struct Results {
    std::map<std::string, bool> cases;
    std::set<std::string> skipped;
    int failures = 0;
};

std::string json_string(const std::string& s) {
    std::string o = "\"";
    for (const char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        if (static_cast<unsigned char>(c) < 0x20) continue;
        o += c;
    }
    return o + "\"";
}

std::string results_json(const Results& r) {
    std::string o = "{\n  \"failures\": " + std::to_string(r.failures) + ",\n  \"cases\": {";
    const char* sep = "";
    for (const auto& [name, ok] : r.cases) {
        o += sep + std::string("\n    ") + json_string(name) + (ok ? ": true" : ": false");
        sep = ",";
    }
    o += "\n  },\n  \"skipped\": [";
    sep = "";
    for (const std::string& name : r.skipped) {
        o += sep + std::string("\n    ") + json_string(name);
        sep = ",";
    }
    return o + "\n  ],\n  \"progress\": {}\n}\n";
}

bool write_text(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    out.close();
    return !out.fail();
}

// Ein Testfall; note nennt den Grund eines SKIP, sonst ist es leer.
void run_case(const Entry& t, std::string& note) {
    note.clear();
    try {
        t.fn();
    } catch (const Abort&) {  // NOLINT(bugprone-empty-catch): REQUIRE hat den Fehler schon gezählt
    } catch (const Skip& s) {
        note = s.reason;
    } catch (const std::exception& e) {
        fail(t.file, 0, std::string("Ausnahme: ") + e.what());
    }
}

struct Tally {
    int passed = 0;
    int failed = 0;
    int skipped = 0;
};

constexpr bool kPassedSoFar = true;  // ein Name zählt als bestanden, bis ein Fall dieses Namens scheitert

// Ein Fall mit Leckprüfung, Zählung, Eintrag ins Ergebnis und Ausgabezeile.
void run_and_report(const Entry& t, Results& results, Tally& tally) {
    run_state().failures = 0;
    const char* status = "ok";
    std::string note;
    // Im Debug-Build läuft jeder Fall zweimal, und was der zweite Lauf liegen lässt, ist ein Fehler (Handbuch 26).
    const long long leaked = re::leaked_bytes([&] { run_case(t, note); });
    if (leaked > 0 && note.empty()) fail(t.file, 0, "Speicherleck, " + std::to_string(leaked) + " Byte");
    if (!note.empty()) status = "übersprungen";
    const bool has_failures = run_state().failures != 0;
    if (has_failures) {
        status = "FEHLER";
        ++tally.failed;
    } else if (!note.empty()) {
        ++tally.skipped;
    } else {
        ++tally.passed;
    }
    if (!has_failures && !note.empty()) {
        results.skipped.insert(t.name);
    } else {
        const auto [it, fresh] = results.cases.try_emplace(t.name, kPassedSoFar);
        it->second = it->second && !has_failures;
    }
    std::printf("%-12s %s%s%s\n", status, t.name, note.empty() ? "" : "  (", note.empty() ? "" : (note + ")").c_str());
}

void write_results(const std::string& results_path, const Results& results) {
    if (write_text(results_path, results_json(results)))
        std::printf("Ergebnisse: %s\n", results_path.c_str());
    else
        std::printf("Hinweis: %s nicht geschrieben\n", results_path.c_str());
}

// A filter with a '/' at its end names the folder of a test file, any other one a part of the test name.
bool matches(const Entry& t, const std::string& file, const std::string& f) {
    return f.back() == '/' ? file.find(f) != std::string::npos : std::strstr(t.name, f.c_str()) != nullptr;
}

// A filter with a '!' in front leaves out what it names (tools/affected.py splits the run with "tests/app/" and
// "!tests/app/"); with nothing but such filters all other cases run.
bool selected(const Entry& t, const std::vector<std::string>& filters) {
    if (filters.empty()) return true;
    std::string file = t.file;
    for (char& c : file)
        if (c == '\\') c = '/';
    bool wanted = false, any_wanted = false;
    for (const std::string& f : filters) {
        if (f.size() > 1 && f.front() == '!') {
            if (matches(t, file, f.substr(1))) return false;
            continue;
        }
        any_wanted = true;
        wanted = wanted || matches(t, file, f);
    }
    return wanted || !any_wanted;
}

}  // namespace

Registrar::Registrar(const char* name, const char* file, Fn fn) {
    registry().push_back({name, file, fn});
}

void fail(const char* file, int line, const std::string& what) {
    ++run_state().failures;
    std::printf("    %s:%d: %s\n", file, line, what.c_str());
}

std::string data_dir() {
    const char* d = std::getenv("RESTTA_DATA");
    if (!d || !*d) return {};
    std::string s(d);
    if (s.back() != '/' && s.back() != '\\') s += '/';
    return s;
}

std::string repo_dir() {
    std::string dir = restta::platform::exe_dir();  // build/Release or .local/bin-asan, both inside the repository
    while (!dir.empty() && !restta::platform::file_exists(dir + "engine/tests/test.h")) {
        dir.pop_back();
        dir.erase(dir.find_last_of("/\\") + 1);  // npos + 1 is 0: ends the loop
    }
    return dir;
}

std::string temp_dir(const char* name) {
    std::string& temp_root = run_state().temp_root;
    if (temp_root.empty()) {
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
        temp_root = base + "restta_tests_" + std::to_string(stamp);
        restta::platform::make_dir(temp_root);
    }
    const std::string dir = temp_root + "/" + name;
    remove_tree(dir);
    restta::platform::make_dir(dir);
    return dir + "/";
}

}  // namespace test

int main(int argc, char** argv) {
#ifdef _WIN32
    limit_test_memory();  // Handbuch 18: 4 GB je Prozess, auch für Kindprozesse
#endif
    test::no_dialogs();
    std::setvbuf(stdout, nullptr, _IONBF, 0);          // bei einem Absturz steht der letzte Fall in der Ausgabe
    restta::log::set_level(restta::log::Level::Warn);  // Tests sollen still sein, Warnungen sichtbar
    restta::log::set_echo(true);
    std::vector<std::string> filters;
    std::string filter_list;
    for (int i = 1; i < argc; ++i) {
        if (!*argv[i]) continue;
        filters.emplace_back(argv[i]);
        filter_list += " " + filters.back();
    }
    // Vor dem Lauf entfernen: bricht er ab, bleibt kein altes Ergebnis zum Aufzeichnen liegen.
    const std::string results_path = restta::platform::exe_dir() + "test-results.json";  // mit '/' am Ende
    if (filters.empty()) restta::platform::remove_file(results_path);
    test::Results results;
    test::Tally tally;
    for (const auto& t : test::registry()) {
        if (!test::selected(t, filters)) continue;
        test::run_and_report(t, results, tally);
    }
    // Ein Lauf, in dem nichts lief, ist kein grüner Lauf (Tippfehler im Filter, Datenordner als Argument, Fälle nicht
    // gelinkt; Handbuch 26).
    if (tally.passed + tally.failed + tally.skipped == 0) {
        std::printf("FEHLER: kein Testfall lief%s%s\n", filters.empty() ? "" : " mit dem Filter", filter_list.c_str());
        ++tally.failed;
    }
    // The filters name the run when tools/affected.py runs two side by side on one console.
    std::printf("\n%d ok, %d Fehler, %d übersprungen%s\n", tally.passed, tally.failed, tally.skipped,
                filter_list.c_str());
    const std::string& temp_root = test::run_state().temp_root;
    if (!temp_root.empty()) test::remove_tree(temp_root);  // nichts im Temp-Ordner zurücklassen
    if (filters.empty()) {
        results.failures = tally.failed;
        test::write_results(results_path, results);
    }
    return tally.failed ? 1 : 0;
}
