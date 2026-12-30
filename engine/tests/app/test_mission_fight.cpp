// Gefechte mit echten Systemen (app::run_fight, Paket w10-gefecht-test, Entscheidung 13.77). Alle mit RESTTA_DATA:
//   (a) C1M2 mit Saat 1 über 900 Ticks, Strike-Team abgesetzt
//   (b) Abbau mitten in der Sequenz DropShip, die die Kamera führt (Audit nach Welle 9, Use-after-free in
//       ~MissionSystems; scharf wird der Test erst unter ASan, tools/check.py --full)
//   (c) Gefecht am Loch 2 von C1M2 mit den Befehlen aus tools/restta-scripts/c1m2-sieg.txt über die Saaten 1 bis 13
//   (d) auf Wunsch ganze Einsätze über 13 Saaten: RESTTA_FIGHT_SERIES="C1M2,C1M3" (Tabelle für die Abnahme, 13.78),
//       mit RESTTA_FIGHT_PLATOON=<Datei.plt> mit dem Zug dieser Datei statt dem des Spielordners
// Dazu die Fehler der Befehle, die erst mit geladenem Einsatz auffallen.
#include "test.h"

#include "app/mission_harness.h"
#include "core/files.h"
#include "core/log.h"
#include "game/units/platoon_presets.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "quiet_log.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;

namespace {

constexpr uint32_t kSeeds = 13;
constexpr uint64_t kMissionTicks = 90000;  // 50 Minuten Spielzeit; ein Abnahmeskript endet weit vorher

files::FileSystem game_files() {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    return files::FileSystem(dir);
}

bool has_line(const std::vector<std::string>& log, std::string_view part) {
    for (const std::string& l : log)
        if (l.find(part) != std::string::npos) return true;
    return false;
}

// Zahlen aller Zeilen "dbg| <key>: N" (Ausgabe eines Befehls) in der Reihenfolge des Logs.
std::vector<int> values(const std::vector<std::string>& log, const std::string& key) {
    const std::string head = "dbg| " + key + ": ";
    std::vector<int> out;
    for (const std::string& l : log)
        if (l.starts_with(head)) out.push_back(std::atoi(l.c_str() + head.size()));
    return out;
}

double seconds_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

// Die letzten Zeilen eines Laufs, damit ein roter Test sagt, woran es lag.
void dump_tail(const std::vector<std::string>& log, size_t count = 25) {
    for (size_t i = log.size() > count ? log.size() - count : 0; i < log.size(); ++i)
        std::printf("      | %s\n", log[i].c_str());
}

// Befehle im Einsatz aus einem Abnahmeskript: die Zeilen zwischen den Marken ">>>" und "<<<" (wie
// tools/compose_kampagne.py), bis einschließlich der Zeile, die last enthält (leer: alle). Jede mit Tick 0.
std::vector<std::string> script_commands(const char* file, std::string_view last = {}) {
    const files::FileSystem repo(test::repo_dir());
    const auto text = repo.read_text(std::string("tools/restta-scripts/") + file);
    std::vector<std::string> out;
    if (!text) return out;
    bool inside = false;
    size_t pos = 0;
    while (pos < text->size()) {
        size_t nl = text->find('\n', pos);
        if (nl == std::string::npos) nl = text->size();
        std::string line = text->substr(pos, nl - pos);
        pos = nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.starts_with("# >>>")) {
            inside = true;
            continue;
        }
        if (line.starts_with("# <<<")) break;
        const size_t first = line.find_first_not_of(" \t");
        if (!inside || first == std::string::npos || line[first] == '#') continue;
        out.push_back("0 " + line);
        if (!last.empty() && line.find(last) != std::string::npos) break;
    }
    return out;
}

// Der Leutnant (Einheit 85) bekommt keinen eigenen Angriffsbefehl: Ohne Sicht läuft er sonst bis zum Ziel und stirbt,
// und sein Tod verliert den Einsatz (RST-5920). Streicht in der Route jedes "select unit:85" samt "order attack"
// danach.
void keep_lieutenant_back(std::vector<std::string>& commands) {
    for (size_t i = 0; i + 1 < commands.size();) {
        if (commands[i].ends_with(" select unit:85") && commands[i + 1].find(" order attack ") != std::string::npos)
            commands.erase(commands.begin() + static_cast<ptrdiff_t>(i),
                           commands.begin() + static_cast<ptrdiff_t>(i) + 2);
        else
            ++i;
    }
}

// Der Zug für C1M7, für den die Route geschrieben ist: aus der Vorlage eines neuen Kampagnenzugs mit fester Saat, das
// Strike-Team auf den Plätzen 36 bis 47, der Leutnant mit Granatwerfer, zwei Soldaten mit Raketenwerfer. Der Test liest
// so nicht platoons/inplay.plt des Spielordners, die auf jedem Rechner ein anderer Spielstand ist (RST-5920). Rückgabe:
// Pfad der geschriebenen Datei, leer bei Fehlern.
std::string c1m7_platoon(const files::FileSystem& fs) {
    auto attr = game::units::load_db_attr(fs, nullptr);
    auto promote = game::units::load_promote(fs, nullptr);
    if (!attr || !promote) return {};
    const auto catalog = game::units::loadout_catalog(game::units::type_table());
    const game::units::TypeCatalog types(game::units::type_table());
    const game_data::LocaleTable empty;
    const game::units::PresetContext ctx{*attr, *promote, catalog, types, game::units::locale_name_source(empty)};
    MsvcRand rng(1);
    const game_data::PlatoonFile fresh =
        game::units::new_platoon_from_template({"Johnny", "Apache", 0, 2}, {ctx, rng}, std::tm{});
    game_data::PlatoonFile p = fresh;
    for (auto& u : p.units) u.reset();
    // Plätze der Vorlage in der Reihenfolge der Plätze 36 bis 47 (Einheiten 85 bis 96 im Einsatz).
    constexpr int kFrom[] = {36, 0, 6, 11, 16, 5, 15, 4, 10, 2, 7, 9};
    int slot = 36;
    for (const int from : kFrom) {
        p.units[slot] = fresh.units[from];
        if (!p.units[slot++]) return {};
    }
    p.units[36]->type_names[3] = "ST_UNIT_TYPE_WEAPON_GRENADE_0";
    p.units[37]->type_names[3] = "ST_UNIT_TYPE_WEAPON_MISSILE_0";
    p.units[38]->type_names[3] = "ST_UNIT_TYPE_WEAPON_MISSILE_0";
    const std::string dir = test::temp_dir("fight_c1m7");
    files::FileSystem out(dir);
    if (!out.write_all("c1m7.plt", game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001\n"))) return {};
    return dir + "/c1m7.plt";
}

}  // namespace

TEST("app: Gefecht C1M2 Saat 1 läuft 900 Ticks mit abgesetztem Strike-Team") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    const auto t0 = std::chrono::steady_clock::now();
    app::FightSetup setup;
    setup.level = "C1M2";
    setup.seed = 1;
    setup.ticks = 900;
    setup.commands = {"899 team", "899 objectives"};
    const auto r = app::run_fight(fs, setup);
    if (!r) test::fail(__FILE__, __LINE__, r.error());
    REQUIRE(r);
    CHECK_EQ(r->ticks_run, 900u);
    CHECK(!r->won);
    CHECK(!r->lost);
    CHECK(r->outcome.empty());
    CHECK(r->soldiers_alive > 0);
    CHECK_EQ(r->soldiers_dead, 0);
    const std::vector<int> alive = values(r->log, "lebend");
    REQUIRE(alive.size() == 1);
    CHECK_EQ(alive.front(), r->soldiers_alive);
    CHECK(r->sim_hash != 0);
    // Abgesetzt: Die Landung meldet die Sequenz DropShip bzw. die Startplatz-Tabelle (13.20).
    CHECK(has_line(r->log, "Strike-Team abgesetzt") || has_line(r->log, "Startplatz C1M2"));
    if (r->soldiers_alive <= 0) dump_tail(r->log);

    // Gleiche Saat, gleicher Stand: derselbe Lauf (13.43).
    const auto again = app::run_fight(fs, setup);
    REQUIRE(again);
    CHECK_EQ(again->sim_hash, r->sim_hash);
    std::printf("    C1M2 Saat 1, 900 Ticks: %d Soldaten, %d Feinde tot, zweimal in %.1f s\n", r->soldiers_alive,
                r->enemies_dead, seconds_since(t0));
}

TEST("app: Gefecht C1M2 Abbau mitten in der Sequenz DropShip") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    const auto t0 = std::chrono::steady_clock::now();
    app::FightSetup setup;
    setup.level = "C1M2";
    setup.seed = 1;
    setup.ticks = 900;
    setup.commands = {"5 abort"};
    // Zweimal im selben Prozess: Nach dem Abbau bleibt nichts angemeldet, was der nächste Lauf träfe.
    for (int run = 0; run < 2; ++run) {
        const auto r = app::run_fight(fs, setup);
        if (!r) test::fail(__FILE__, __LINE__, r.error());
        REQUIRE(r);
        CHECK_EQ(r->ticks_run, 5u);
        CHECK(r->sequence_running);
        CHECK_EQ(r->outcome, std::string("abgebrochen"));
        CHECK(has_line(r->log, "Sequenz führt die Kamera"));
        CHECK(has_line(r->log, ">!Exiting mission controller<"));  // Szene samt MissionSystems abgebaut
        if (!r->sequence_running) dump_tail(r->log);
    }
    // Ende über die Tickgrenze mitten in der Sequenz: derselbe Abbau.
    setup.commands.clear();
    setup.ticks = 30;
    const auto r = app::run_fight(fs, setup);
    REQUIRE(r);
    CHECK_EQ(r->ticks_run, 30u);
    CHECK(r->sequence_running);
    CHECK(r->outcome.empty());
    std::printf("    Abbau in der Sequenz dreimal in %.1f s\n", seconds_since(t0));
}

TEST("app: Gefecht Fehler der Befehle: unbekannter Befehl, gescheiterter Befehl beendet den Lauf") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    app::FightSetup setup;
    setup.level = "C1M2";
    setup.ticks = 900;
    setup.commands = {"0 fliege nach 1,2"};
    const auto unknown = app::run_fight(fs, setup);
    CHECK(!unknown);
    if (!unknown) CHECK(unknown.error().find("unbekannter Befehl: fliege") != std::string::npos);

    // Ein Befehl, der scheitert (kein solcher Knopf), beendet den Lauf im selben Tick statt bis ticks zu laufen.
    setup.commands = {"10 click gibtsnicht"};
    const auto r = app::run_fight(fs, setup);
    REQUIRE(r);
    CHECK_EQ(r->ticks_run, 10u);
    CHECK(has_line(r->log, "run_fight: Befehle in Tick 10 abgebrochen"));
    CHECK(r->outcome.empty());
}

TEST("app: Gefecht C1M2 am Loch 2 über die Saaten 1 bis 13") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    std::vector<std::string> commands = script_commands("c1m2-sieg.txt", "echo Loch 2");
    REQUIRE(commands.size() > 10);
    REQUIRE(commands.back().find("echo Loch 2") != std::string::npos);
    commands.insert(commands.begin(), "0 team");
    commands.emplace_back("0 team");
    commands.emplace_back("0 abort");  // das Gefecht am Loch ist entschieden, der Rest des Einsatzes zählt hier nicht
    const auto t0 = std::chrono::steady_clock::now();
    int destroyed = 0;
    for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
        app::FightSetup setup;
        setup.level = "C1M2";
        setup.seed = seed;
        setup.ticks = 9000;
        setup.commands = commands;
        const auto r = app::run_fight(fs, setup);
        if (!r) test::fail(__FILE__, __LINE__, "Saat " + std::to_string(seed) + ": " + r.error());
        REQUIRE(r);
        // "Strike-Team lebt am Start": die erste Ausgabe von team vor dem ersten Tick.
        const std::vector<int> alive = values(r->log, "lebend");
        const int at_start = alive.empty() ? -1 : alive.front();
        CHECK(at_start > 0);
        CHECK(r->ticks_run > 0);
        const bool hole = has_line(r->log, "dbg| Loch 2 zerstört");
        destroyed += hole ? 1 : 0;
        std::printf("    C1M2 Loch 2, Saat %2u: %s nach %5llu Ticks, Soldaten %d/%d, Feinde tot %d, Hash %016llx\n",
                    seed, hole ? "zerstört" : "offen   ", static_cast<unsigned long long>(r->ticks_run),
                    r->soldiers_alive, at_start, r->enemies_dead, static_cast<unsigned long long>(r->sim_hash));
        if (!hole) dump_tail(r->log, 4);
    }
    std::printf("    C1M2 Loch 2: mit %d von %u Saaten zerstört, %.1f s\n", destroyed, kSeeds, seconds_since(t0));
}

// The program ran for a while before the mission: menus and earlier missions of a full run (docs/autopilot.md).
TEST("app: a fight gives the same state hash whatever tick it starts at") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    app::FightSetup setup;
    setup.level = "C1M2";
    setup.ticks = 9000;
    setup.commands = script_commands("c1m2-sieg.txt", "echo Loch 2");
    REQUIRE(setup.commands.size() > 10);
    setup.commands.emplace_back("0 abort");
    const auto early = app::run_fight(fs, setup);
    REQUIRE(early);
    CHECK(early->enemies_dead > 0);
    // Not a multiple of 3: 1/30 s is no whole number of ms, the rounding of the game clock repeats every 3 ticks.
    setup.idle_ticks = 130000;
    const auto late = app::run_fight(fs, setup);
    REQUIRE(late);
    CHECK(late->ticks_run == early->ticks_run);
    CHECK(late->enemies_dead == early->enemies_dead);
    CHECK(late->sim_hash == early->sim_hash);
}

TEST("app: Gefecht C1M7 SS5: Felswand stürzt ein, Tanker fällt nur durch die Sonderwaffen") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    std::vector<std::string> commands = script_commands("c1m7-sieg.txt", "(pSSTask=00000001)");
    REQUIRE(commands.size() > 100);
    keep_lieutenant_back(commands);
    commands.emplace_back("0 team");
    commands.emplace_back("0 abort");  // bis zum Ende von SS5; der Rest des Wegs zählt hier nicht
    app::FightSetup setup;
    setup.level = "C1M7";
    setup.ticks = 20000;
    setup.commands = commands;
    setup.platoon = c1m7_platoon(fs);
    REQUIRE(!setup.platoon.empty());
    // Die Route ist auf keine Saat abgestimmt: Es genügt eine Saat, in der alles zutrifft (RST-5920, gemessen in
    // docs/engine.md). Windows and Linux run the same fight (platform/posix_math.cpp, RST-6051).
    bool passed = false;
    for (uint32_t seed = 1; seed <= kSeeds && !passed; ++seed) {
        setup.seed = seed;
        const auto r = app::run_fight(fs, setup);
        if (!r) test::fail(__FILE__, __LINE__, r.error());
        REQUIRE(r);
        // Das Kartenobjekt der Wand (Hook map_structure der Sequenz, in MissionSystems verbunden), nicht nur die
        // Hilfseinheit der Sequenz: Vorher blieb die Felswand stehen ("Einsturz ohne Kartenobjekt").
        const bool wall = has_line(r->log, "Wand stürzt ein: Export/Pows/collapsing_wall.pow");
        CHECK(!has_line(r->log, "Einsturz ohne Kartenobjekt"));
        // Der Tanker (Typ 25, Panzerung 200) fällt, nachdem die Raketen und Granaten, die der Spieler Schuss für Schuss
        // befiehlt, die Panzerung abgetragen haben ("Tod: Einheit N (Typ 25) durch Typ ..." ohne die Zeile, in der er
        // tötet).
        bool tanker_dead = false;
        for (const std::string& l : r->log)
            tanker_dead =
                tanker_dead || (l.starts_with("Tod: Einheit ") && l.find("(Typ 25) durch Typ") != std::string::npos &&
                                l.find("(Typ 25) durch Typ") < l.find(" von Einheit "));
        // Die Tankerflamme kostet Überlebende (#3858); die Route ist darauf nicht abgestimmt (#3895).
        passed = wall && tanker_dead && !r->lost && r->soldiers_alive >= 4;
        std::printf("    C1M7 SS5, Saat %2u: Wand %d, Tanker tot %d, verloren %d, Soldaten %d\n", seed, wall,
                    tanker_dead, r->lost, r->soldiers_alive);
        if (!passed) dump_tail(r->log, 4);
    }
    CHECK(passed);
}

namespace {

// Anzahl der Zeilen "dbg| einheit ..." des Befehls weapons, die "panzerung <wert>" nennen.
int count_armor_lines(const std::vector<std::string>& log, std::string_view armor) {
    const std::string key = "panzerung " + std::string(armor);
    int n = 0;
    for (const std::string& l : log)
        n += (l.find("dbg| einheit ") != std::string::npos && l.find(key) != std::string::npos);
    return n;
}

}  // namespace

TEST("app: Gefecht Rüstung: der Anzug aus dem Zug wird zur Panzerung der Einheit (Scout 2: 25, Command 2: 75)") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    auto plain = game_data::load_platoon(fs, game_data::kSlotInPlay);
    REQUIRE(plain.ok());
    game_data::PlatoonFile suited = *plain;
    // Platz 36 (Leutnant, Rang 4) Command 2, Platz 37 (Rang 2) Scout 2: Spalte ARM der Attributzeilen 96 und 108.
    suited.units[36]->type_names[1] = "ST_UNIT_TYPE_SUIT_COMMAND_2";
    suited.units[37]->type_names[1] = "ST_UNIT_TYPE_SUIT_SCOUT_2";
    const std::string dir = test::temp_dir("fight_armor");
    files::FileSystem out(dir);
    REQUIRE(out.write_all("suited.plt", game_data::write_platoon(suited, "Mon Jan 01 00:00:00 2001\n")));
    REQUIRE(out.write_all("plain.plt", game_data::write_platoon(*plain, "Mon Jan 01 00:00:00 2001\n")));
    int armored[2] = {};
    int run = 0;
    for (const char* file : {"plain.plt", "suited.plt"}) {
        app::FightSetup setup;
        setup.level = "C1M7";
        setup.seed = 1;
        setup.ticks = 120;
        setup.platoon = dir + "/" + file;
        setup.commands = {"100 weapons"};
        const auto r = app::run_fight(fs, setup);
        if (!r) test::fail(__FILE__, __LINE__, r.error());
        REQUIRE(r);
        armored[run++] = count_armor_lines(r->log, "25.0") * 100 + count_armor_lines(r->log, "75.0");
    }
    CHECK_EQ(armored[0], 0);    // Zug ohne Anzüge: Panzerung 0 (docs/engine.md, C1M7 Befund 3)
    CHECK_EQ(armored[1], 101);  // je eine Einheit mit 25 und mit 75
}

namespace {

// Zeile des Einsatzergebnisses und Hash aus dem Log eines Laufs (Abbruch der Befehle bzw. Ergebniszeile, simhash zum
// Vergleich mit dem Lauf von restta).
struct LogMarks {
    std::string stop;
    std::string hash;
};

LogMarks marks_of(const std::vector<std::string>& log) {
    LogMarks m;
    for (const std::string& l : log) {
        if (l.starts_with("dbg| FEHLER")) m.stop = l.substr(5);
        if (l.starts_with("Ergebnis des Einsatzes: ")) m.stop = "[" + l + "]";
        if (l.starts_with("dbg| simhash: ")) m.hash = ", " + l.substr(5);
    }
    return m;
}

// Eine Saatreihe eines Levels mit dem Abnahmeskript; Rückgabe: Zahl der gewonnenen Läufe.
int run_level_series(const files::FileSystem& fs, const std::string& level, const std::vector<std::string>& commands) {
    int won = 0;
    for (uint32_t seed = 1; seed <= kSeeds; ++seed) {
        app::FightSetup setup;
        setup.level = level;
        setup.seed = seed;
        setup.ticks = kMissionTicks;
        setup.commands = commands;
        // Zug einer eigenen Ausrüstung (Skript tools/restta-scripts/ausruestung-c1m7.txt, docs/autopilot.md 15).
        if (const char* plt = std::getenv("RESTTA_FIGHT_PLATOON"); plt && *plt) setup.platoon = plt;
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = app::run_fight(fs, setup);
        if (!r) test::fail(__FILE__, __LINE__, level + " Saat " + std::to_string(seed) + ": " + r.error());
        if (!r) continue;
        won += r->won ? 1 : 0;
        const LogMarks marks = marks_of(r->log);
        std::printf("    %s Saat %2u: %-12s %5llu Ticks, Soldaten %d (tot %d), Feinde tot %d, %.1f s %s%s\n",
                    level.c_str(), seed, r->outcome.empty() ? "läuft" : r->outcome.c_str(),
                    static_cast<unsigned long long>(r->ticks_run), r->soldiers_alive, r->soldiers_dead, r->enemies_dead,
                    seconds_since(t0), marks.stop.c_str(), marks.hash.c_str());
    }
    return won;
}

}  // namespace

TEST("app: Gefecht Saatreihe ganzer Einsätze (RESTTA_FIGHT_SERIES)") {
    const char* want = std::getenv("RESTTA_FIGHT_SERIES");
    if (!want || !*want) SKIP("RESTTA_FIGHT_SERIES fehlt");
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    std::string rest = want;
    while (!rest.empty()) {
        const size_t comma = rest.find(',');
        const std::string level = rest.substr(0, comma);
        rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
        std::string file = level + "-sieg.txt";
        for (char& c : file) c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        const std::vector<std::string> commands = script_commands(file.c_str());
        if (commands.empty()) test::fail(__FILE__, __LINE__, file + ": keine Befehle im Einsatz");
        if (commands.empty()) continue;
        const int won = run_level_series(fs, level, commands);
        std::printf("    %s: %d von %u Saaten gewonnen\n", level.c_str(), won, kSeeds);
    }
}
