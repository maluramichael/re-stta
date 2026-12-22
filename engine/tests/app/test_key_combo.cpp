// Tastenkombinationen des Debug-Befehls "key" (app/key_combo.h): Namen, Ereignisfolge und die Wirkung auf die
// Tastenbelegung des Einsatzes (input/bindings.h). Ohne Spieldaten und ohne Fenster.
#include "test.h"

#include "app/key_combo.h"
#include "input/bindings.h"
#include "input/input_frame.h"
#include "input/text_edit.h"

#include <algorithm>
#include <string>
#include <vector>

using restta::app::TimedKeyEvent;
using restta::platform::EventType;
using restta::platform::Key;
namespace input = restta::input;

namespace {

constexpr double kTick = 1.0 / 30.0;

struct Hud {
    int a = 0;
    int b = 0;
    bool operator==(const Hud& o) const { return a == o.a && b == o.b; }
};

// Spielt die Ereignisse tickweise gegen die Belegung des Einsatzes und sammelt alle HudCommand-Aktionen.
std::vector<Hud> hud_commands(const std::vector<TimedKeyEvent>& events, int ticks) {
    input::InputSampler sampler;
    const input::BindingEvaluator evaluator;
    std::vector<Hud> out;
    for (int tick = 0; tick < ticks; ++tick) {
        for (const TimedKeyEvent& e : events)
            if (e.after_ticks == static_cast<uint64_t>(tick)) sampler.on_event(e.event);
        const input::InputFrame frame = sampler.end_tick(kTick);
        for (const input::ActionEvent& a :
             evaluator.evaluate(frame, input::BindingContext{}, input::default_mission_bindings()))
            if (a.action == input::Action::HudCommand) out.push_back({a.a, a.b});
    }
    return out;
}

std::vector<Hud> press(const std::string& name, int hold = 1) {
    const auto combo = restta::app::key_combo_from_name(name);
    if (!combo) {
        test::fail(__FILE__, __LINE__, "Name nicht gelesen: " + name);
        return {};
    }
    return hud_commands(restta::app::key_combo_events(*combo, hold),
                        static_cast<int>(restta::app::key_combo_ticks(*combo, hold)) + 1);
}

bool has(const std::vector<Hud>& v, int a, int b) {
    return std::find(v.begin(), v.end(), Hud{a, b}) != v.end();
}

}  // namespace

TEST("app: Tastenkombination, Namen mit Modifikatoren werden gelesen") {
    const auto plain = restta::app::key_combo_from_name("A");
    REQUIRE(plain);
    CHECK(plain->modifiers.empty());
    CHECK(plain->key == Key::A);

    const auto ctrl = restta::app::key_combo_from_name("ctrl+a");
    REQUIRE(ctrl);
    CHECK_EQ(ctrl->modifiers.size(), static_cast<size_t>(1));
    CHECK(ctrl->modifiers[0] == Key::LeftCtrl);
    CHECK(ctrl->key == Key::A);

    const auto two = restta::app::key_combo_from_name("Shift+Ctrl+F1");
    REQUIRE(two);
    CHECK_EQ(two->modifiers.size(), static_cast<size_t>(2));
    CHECK(two->key == Key::F1);

    const auto alt = restta::app::key_combo_from_name("Alt+3");
    REQUIRE(alt);
    CHECK(alt->modifiers[0] == Key::LeftAlt);
    CHECK(alt->key == Key::D3);

    // Eine Modifikatortaste allein ist wie bisher eine Taste.
    const auto shift = restta::app::key_combo_from_name("Shift");
    REQUIRE(shift);
    CHECK(shift->modifiers.empty());
}

TEST("app: Tastenkombination, falsche Namen werden abgewiesen") {
    for (const char* bad : {"", "+", "Ctrl+", "+A", "A+B", "Ctrl+Ctrl+A", "Ctrl+Alt", "Ctrl+Foo", "Foo+A", "Ctrl++A"})
        CHECK(!restta::app::key_combo_from_name(bad));
}

TEST("app: Tastenkombination, ohne Modifikator dieselbe Folge wie der einfache key") {
    const auto combo = restta::app::key_combo_from_name("Space");
    REQUIRE(combo);
    const std::vector<TimedKeyEvent> ev = restta::app::key_combo_events(*combo, 3);
    REQUIRE(ev.size() == 2);
    CHECK(ev[0].event.type == EventType::KeyDown);
    CHECK_EQ(ev[0].after_ticks, static_cast<uint64_t>(0));
    CHECK(ev[1].event.type == EventType::KeyUp);
    CHECK_EQ(ev[1].after_ticks, static_cast<uint64_t>(3));
    CHECK_EQ(restta::app::key_combo_ticks(*combo, 3), static_cast<uint64_t>(4));
}

TEST("app: Tastenkombination, die Modifikatoren werden erst einen Tick nach der Taste losgelassen") {
    const auto combo = restta::app::key_combo_from_name("Ctrl+A");
    REQUIRE(combo);
    const std::vector<TimedKeyEvent> ev = restta::app::key_combo_events(*combo, 1);
    REQUIRE(ev.size() == 4);
    CHECK(ev[0].event.key == Key::LeftCtrl);
    CHECK(ev[0].event.type == EventType::KeyDown);
    CHECK(ev[1].event.key == Key::A);
    CHECK(ev[1].event.type == EventType::KeyDown);
    CHECK(ev[2].event.key == Key::A);
    CHECK(ev[2].event.type == EventType::KeyUp);
    CHECK_EQ(ev[2].after_ticks, static_cast<uint64_t>(1));
    CHECK(ev[3].event.key == Key::LeftCtrl);
    CHECK(ev[3].event.type == EventType::KeyUp);
    CHECK_EQ(ev[3].after_ticks, static_cast<uint64_t>(2));
    CHECK_EQ(restta::app::key_combo_ticks(*combo, 1), static_cast<uint64_t>(3));
}

TEST("app: Tastenkombination, Strg+A löst den Sonderbefehl 13 aus, nicht den Angriff") {
    const std::vector<Hud> ctrl = press("Ctrl+A");
    CHECK(has(ctrl, 0, 13));  // Luftschlag, 0x727(0, 13)
    CHECK(!has(ctrl, 1, 2));  // A allein: Knopf command_3 (Angriff)
    const std::vector<Hud> plain = press("A");
    CHECK(has(plain, 1, 2));
    CHECK(!has(plain, 0, 13));
}

TEST("app: Tastenkombination, die Tasten der Sonderbefehle des Spielers") {
    CHECK(has(press("N"), 0, 8));        // Snipe
    CHECK(has(press("L"), 0, 6));        // Minen legen
    CHECK(has(press("D"), 0, 9));        // Minen zünden
    CHECK(has(press("J"), 0, 10));       // Tarnung
    CHECK(has(press("H"), 0, 0));        // Heilen
    CHECK(has(press("H"), 0, 1));        // Reparieren (dieselbe Taste)
    CHECK(has(press("Ctrl+H"), 0, 7));   // Medevac
    CHECK(has(press("Ctrl+R"), 0, 12));  // Ruf des Rückholboots
}

TEST("app: Tastenkombination, Alt+Ziffer speichert einen Trupp, Strg+Ziffer fügt ihn hinzu") {
    const auto combo = restta::app::key_combo_from_name("Alt+3");
    REQUIRE(combo);
    input::InputSampler sampler;
    const input::BindingEvaluator evaluator;
    std::vector<input::ActionEvent> all;
    const std::vector<TimedKeyEvent> ev = restta::app::key_combo_events(*combo, 1);
    for (int tick = 0; tick < 4; ++tick) {
        for (const TimedKeyEvent& e : ev)
            if (e.after_ticks == static_cast<uint64_t>(tick)) sampler.on_event(e.event);
        for (const input::ActionEvent& a :
             evaluator.evaluate(sampler.end_tick(kTick), input::BindingContext{}, input::default_mission_bindings()))
            all.push_back(a);
    }
    bool stored = false, selected = false;
    for (const input::ActionEvent& a : all) {
        if (a.action == input::Action::SquadAlt && a.a == 3) stored = true;
        if (a.action == input::Action::SquadSelect) selected = true;
    }
    CHECK(stored);
    CHECK(!selected);
}

// The route verb type "rico" becomes key R, key I, key C, key O (app/route_verbs.cpp). The keys alone have to fill a
// text field: no platform sends a text event for scripted keys (RST-5734).
TEST("app: Tastenkombination, scripted keys type into a text field without a text event") {
    input::InputSampler sampler;
    input::TextEdit edit(32);
    for (const char* name : {"R", "I", "C", "O", "Space", "2"}) {
        const auto combo = restta::app::key_combo_from_name(name);
        REQUIRE(combo);
        const std::vector<TimedKeyEvent> events = restta::app::key_combo_events(*combo, 1);
        for (uint64_t tick = 0; tick < restta::app::key_combo_ticks(*combo, 1); ++tick) {
            for (const TimedKeyEvent& e : events)
                if (e.after_ticks == tick) sampler.on_event(e.event);
            edit.update(sampler.end_tick(kTick), input::Layout::English);
        }
    }
    CHECK_EQ(edit.text(), std::string("rico 2"));
}
