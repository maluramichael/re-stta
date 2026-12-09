// Testrahmen Gefecht (app/mission_harness.h, Paket w10-gefecht-test) ohne Spieldateien: unbekannter Level, Lesen der
// Befehlszeilen, fehlende Dateien. Läufe mit Spieldateien: test_mission_fight.cpp.
#include "test.h"

#include "app/mission_harness.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/log.h"

#include <string>
#include <vector>

using namespace restta;

namespace {

// Die Läufe fangen ihr Log selbst ein; auf stderr soll davon nichts erscheinen.
struct Quiet {
    Quiet() { log::set_echo(false); }
    ~Quiet() { log::set_echo(true); }
    Quiet(const Quiet&) = delete;
    Quiet& operator=(const Quiet&) = delete;
};

std::string error_of(const Result<app::FightReport>& r) {
    return r ? std::string("kein Fehler") : r.error();
}

bool contains(const std::string& text, const char* part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST("app: run_fight unbekannter Level ist ein Fehler") {
    const Quiet quiet;
    const files::FileSystem fs(test::temp_dir("app_harness_level"));
    app::FightSetup setup;
    setup.level = "C9M9";
    const auto r = app::run_fight(fs, setup);
    CHECK(!r);
    CHECK(contains(error_of(r), "unbekannter Einsatz C9M9"));
    setup.level.clear();
    CHECK(!app::run_fight(fs, setup));
}

TEST("app: run_fight lehnt unlesbare Befehlszeilen ab") {
    const Quiet quiet;
    const files::FileSystem fs(test::temp_dir("app_harness_lines"));
    app::FightSetup setup;
    setup.level = "C1M2";
    const std::vector<const char*> bad = {
        "",                       // leer
        "select team",            // ohne Tick
        "30",                     // ohne Befehl
        "30   ",                  // ohne Befehl
        "30select team",          // Tick und Befehl nicht getrennt
        "-1 select team",         // negativer Tick
        "1234567890 stop",        // Tick zu groß
        "5 # nur Kommentar",      // kein Befehl
        "5 echo \"offen",         // Anführungszeichen ohne Ende
        "5 teleport unit:1 0,0",  // Entwicklerbefehl (13.46)
        "5 god on",               // Entwicklerbefehl
        "5 abort jetzt",          // abort ohne Argumente
        "5 ab_tick 3",            // intern
    };
    for (const char* line : bad) {
        setup.commands = {"0 select team", line};
        const auto r = app::run_fight(fs, setup);
        CHECK(!r);
        if (!contains(error_of(r), "Befehlszeile 2 unlesbar"))
            test::fail(__FILE__, __LINE__, std::string("'") + line + "': " + error_of(r));
    }
}

TEST("app: run_fight ohne Spieldateien liefert den Grund und räumt auf") {
    const Quiet quiet;
    const files::FileSystem fs(test::temp_dir("app_harness_empty"));
    debug::Registry* const before = debug::active();
    const log::Level level = log::level();
    app::FightSetup setup;
    setup.level = "C1M2";
    // Gut lesbare Zeilen aller Formen: gelesen wird vor dem Laden.
    setup.commands = {"0 select team",
                      "30\torder move 812,640",
                      "  31 waitfor state \"eingabe_frei: ja\" 90",
                      "40 repeat 2",
                      "40   wait 1",
                      "40 end",
                      "900 abort"};
    const auto r = app::run_fight(fs, setup);
    CHECK(!r);
    CHECK(contains(error_of(r), "Karte"));
    CHECK(!contains(error_of(r), "unlesbar"));
    CHECK(debug::active() == before);
    CHECK(log::level() == level);
}
