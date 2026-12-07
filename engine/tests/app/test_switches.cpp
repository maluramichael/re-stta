// Startschalter der Vorbereitung von Welle 9 (app/command_line.h): Anzeige, Speed-Modus, Wiederholung, fester Trupp,
// und die Liste aller Schalter für den Launcher (switch_table, Handbuch 11).
#include "test.h"

#include "app/command_line.h"

#include <cstdio>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using restta::app::CommandLine;
using restta::app::parse_command_line;

namespace {

CommandLine parse(std::vector<std::string_view> args) {
    return parse_command_line(std::span<const std::string_view>(args));
}

}  // namespace

TEST("app: Startschalter der Welle 9 (Anzeige, Speed-Modus, Wiederholung, Trupp)") {
    using restta::config::BorderStyle;
    using restta::config::ScreenMode;
    const CommandLine cl = parse({"--mode",     "borderless",  "--res",          "1280x960", "--integer", "0",
                                  "--borders",  "black",       "--mousecapture", "1",        "--speed",   "8",
                                  "--headless", "--shot-tick", "300,30,300",     "--dev",    "--record",  "a.rinp",
                                  "--replay",   "b.rinp",      "--platoon",      "p.plt"});
    CHECK(cl.warnings.empty());
    REQUIRE(cl.mode.has_value());
    CHECK(*cl.mode == ScreenMode::Borderless);
    CHECK_EQ(cl.res_width.value_or(0), 1280);
    CHECK_EQ(cl.res_height.value_or(0), 960);
    CHECK(cl.integer_scale.has_value() && !*cl.integer_scale);
    CHECK(cl.borders.has_value() && *cl.borders == BorderStyle::Black);
    CHECK(cl.mouse_capture.value_or(false));
    CHECK_EQ(cl.speed_factor(), 8);
    CHECK(cl.headless);
    CHECK(cl.speed_mode());
    CHECK(cl.background_requested());
    REQUIRE(cl.shot_ticks.size() == 2);
    CHECK_EQ(cl.shot_ticks[0], 30);
    CHECK_EQ(cl.shot_ticks[1], 300);
    CHECK(restta::app::wants_shot_tick(cl, 300));
    CHECK(!restta::app::wants_shot_tick(cl, 31));
    CHECK(cl.dev);
    CHECK_EQ(cl.record_path, std::string("a.rinp"));
    CHECK_EQ(cl.replay_path, std::string("b.rinp"));
    CHECK_EQ(cl.platoon_path, std::string("p.plt"));

    // Ohne Schalter: Echtzeit, kein Speed-Modus, nichts gesetzt (Original-Modus unberührt).
    const CommandLine none = parse({});
    CHECK_EQ(none.speed_factor(), 1);
    CHECK(!none.speed_mode());
    CHECK(!none.background_requested());
    CHECK(!none.mode.has_value());
    CHECK(!none.dev);

    // Falsche Werte: Warnung, Wert bleibt leer.
    const CommandLine bad = parse({"--mode", "kiosk", "--res", "320x200", "--integer", "2", "--borders", "pink",
                                   "--speed", "-1", "--shot-tick", "0"});
    CHECK_EQ(bad.warnings.size(), 6u);
    CHECK(!bad.mode.has_value());
    CHECK(!bad.res_width.has_value());
    CHECK(!bad.integer_scale.has_value());
    CHECK(!bad.borders.has_value());
    CHECK(!bad.speed.has_value());
    CHECK(bad.shot_ticks.empty());
}

TEST("app: switch_table nennt jeden Schalter genau einmal, jeder Beispielwert wird ohne Warnung gelesen") {
    std::set<std::string> names;
    for (const restta::app::SwitchInfo& s : restta::app::switch_table()) {
        CHECK(names.insert(std::string(s.name)).second);
        CHECK(!s.label.empty());
        std::vector<std::string_view> args{s.name};
        if (s.arg != restta::app::SwitchArg::None) {
            CHECK(!s.example.empty());
            args.push_back(s.example);
        }
        const CommandLine cl = parse(args);
        if (!cl.warnings.empty()) {
            std::fprintf(stderr, "  Schalter %.*s: %s\n", static_cast<int>(s.name.size()), s.name.data(),
                         cl.warnings.front().c_str());
        }
        CHECK(cl.warnings.empty());
    }
    // Stichproben: alte und neue Schalter sind dabei.
    for (const char* n : {"nomovies", "--mission", "--sweep", "-skipintro", "--speed", "--headless", "--shot-tick",
                          "--dev", "--record", "--replay", "--platoon", "--mode", "--res", "--integer", "--borders",
                          "--mousecapture", "--background", "--script", "--seed"})
        CHECK(names.count(n) == 1);
}
