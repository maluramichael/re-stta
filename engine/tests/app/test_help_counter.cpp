// Zähler für die Hilfen eines Laufs (app/help_counter.h): jede Art hat einen Fall, doppelte zählen einmal.
#include "test.h"

#include "app/help_counter.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

using restta::app::CommandLine;
using restta::app::HelpCounter;
using restta::app::HelpKind;

namespace {

CommandLine parse(std::vector<std::string_view> args) {
    return restta::app::parse_command_line(std::span<const std::string_view>(args));
}

HelpCounter from(std::vector<std::string_view> args) {
    HelpCounter h;
    h.add_from_command_line(parse(std::move(args)));
    return h;
}

}  // namespace

TEST("app: Hilfenzähler, ohne Schalter keine Hilfe") {
    const HelpCounter h = from({});
    CHECK_EQ(h.count(), 0);
    CHECK_EQ(h.summary(), std::string("Hilfen: 0"));
    // Schalter, die nichts erleichtern, zählen nicht (auch --dev allein nicht: erst der benutzte Befehl).
    const HelpCounter other = from({"--speed", "8", "--headless", "--shot-tick", "30", "--dev", "nomovies"});
    CHECK_EQ(other.count(), 0);
}

TEST("app: Hilfenzähler, fester Seed") {
    const HelpCounter h = from({"--seed", "5"});
    REQUIRE(h.count() == 1);
    CHECK(h.items()[0].kind == HelpKind::FixedSeed);
    CHECK_EQ(h.items()[0].what, std::string("--seed 5"));
    CHECK_EQ(h.summary(), std::string("Hilfen: 1 (fester Seed 1)"));
}

TEST("app: Hilfenzähler, Direktstart statt Menüweg") {
    CHECK_EQ(from({"--mission", "C1M2"}).count(HelpKind::DirectStart), 1);
    CHECK_EQ(from({"--sweep"}).count(HelpKind::DirectStart), 1);
    CHECK_EQ(from({"--replay", "a.rinp"}).count(HelpKind::DirectStart), 1);
    // Zwei Wege in den Einsatz sind zwei Hilfen.
    CHECK_EQ(from({"--mission", "C1M2", "--replay", "a.rinp"}).count(HelpKind::DirectStart), 2);
}

TEST("app: Hilfenzähler, Eingriff in Daten") {
    const HelpCounter h = from({"--platoon", "platoons/test.plt"});
    REQUIRE(h.count() == 1);
    CHECK(h.items()[0].kind == HelpKind::DataTamper);
}

TEST("app: Hilfenzähler, benutzter Cheat zählt je Befehl einmal") {
    HelpCounter h;
    CHECK(h.add_cheat("teleport"));
    CHECK(!h.add_cheat("teleport"));
    CHECK(h.add_cheat("god"));
    CHECK_EQ(h.count(HelpKind::Cheat), 2);
    CHECK_EQ(h.summary(), std::string("Hilfen: 2 (Cheat 2)"));
}

TEST("app: Hilfenzähler, Summe und doppeltes Aufrufen") {
    HelpCounter h;
    const CommandLine cl = parse({"--seed", "1", "--mission", "C1M2", "--platoon", "p.plt"});
    h.add_from_command_line(cl);
    h.add_from_command_line(cl);  // ändert nichts
    h.add_cheat("god");
    CHECK_EQ(h.count(), 4);
    CHECK_EQ(h.summary(), std::string("Hilfen: 4 (fester Seed 1, Direktstart 1, Eingriff in Daten 1, Cheat 1)"));
}

TEST("app: Hilfenzähler, Zustandswissen aus der Route und Zusammenführen") {
    HelpCounter route;
    route.add(HelpKind::Insight, "click 0x19: Kennung statt sichtbarem Namen (01_menue:16)");
    route.add(HelpKind::Insight, "waitfor state \"x\": Zustand statt sichtbarem Bild (02_c1m2:9)");
    route.add(HelpKind::DirectStart, "Einstieg ab 03_c (RESTTA_PLAY_FROM)");
    CHECK_EQ(restta::app::help_kind_name(HelpKind::Insight), std::string_view("Zustandswissen"));
    HelpCounter h = from({"--seed", "1"});
    h.merge(route);
    h.merge(route);  // doppelt ändert nichts
    CHECK_EQ(h.count(), 4);
    CHECK_EQ(h.count(HelpKind::Insight), 2);
    CHECK_EQ(h.summary(), std::string("Hilfen: 4 (fester Seed 1, Direktstart 1, Zustandswissen 2)"));
}

TEST("app: Hilfenzähler, -autopilot-seed ist ein fester Seed mit eigenem Text") {
    const HelpCounter h = from({"-autopilot-seed", "5"});
    REQUIRE(h.count() == 1);
    CHECK(h.items()[0].kind == HelpKind::FixedSeed);
    CHECK_EQ(h.items()[0].what, std::string("-autopilot-seed 5"));
    CHECK_EQ(h.summary(), std::string("Hilfen: 1 (fester Seed 1)"));
    // Mit --seed zugleich gilt --seed und zählt einmal.
    const HelpCounter both = from({"-autopilot-seed", "9", "--seed", "5"});
    REQUIRE(both.count() == 1);
    CHECK_EQ(both.items()[0].what, std::string("--seed 5"));
}
