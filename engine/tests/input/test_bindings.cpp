// Tests der Tastenbelegung im Einsatz (docs/engine/eingabe.md 3.8 und 5: ein Fall je Tabellenzeile, Vorrang, Esc mit
// der Kommandotabelle 0x47da84). Die erwarteten Aktionen stehen hier unabhängig von default_mission_bindings(), nach
// den Zweigen von st_user_input_47ca70 0x47ca70.
#include "test.h"

#include "exe_image.h"
#include "input/bindings.h"

#include <initializer_list>
#include <source_location>
#include <string>
#include <vector>

using namespace restta::input;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

constexpr double kTick = 1.0 / 30.0;

struct Ev {
    Action action;
    int a = 0, b = 0;
};

Event key_event(EventType t, Key k) {
    Event e;
    e.type = t;
    e.key = k;
    return e;
}

// Taste k wird losgelassen, während mods gehalten sind.
InputFrame released(Key k, std::initializer_list<Key> mods = {}) {
    InputSampler s;
    for (const Key m : mods) s.on_event(key_event(EventType::KeyDown, m));
    s.on_event(key_event(EventType::KeyDown, k));
    s.end_tick(kTick);
    s.on_event(key_event(EventType::KeyUp, k));
    return s.end_tick(kTick);
}
// Taste k wird gedrückt (mods schon gehalten).
InputFrame pressed(Key k, std::initializer_list<Key> mods = {}) {
    InputSampler s;
    for (const Key m : mods) s.on_event(key_event(EventType::KeyDown, m));
    s.end_tick(kTick);
    s.on_event(key_event(EventType::KeyDown, k));
    return s.end_tick(kTick);
}
// Tasten gehalten, ohne Kante in diesem Takt.
InputFrame held(std::initializer_list<Key> keys) {
    InputSampler s;
    for (const Key k : keys) s.on_event(key_event(EventType::KeyDown, k));
    s.end_tick(kTick);
    return s.end_tick(kTick);
}
// Mehrere Tasten im selben Takt losgelassen.
InputFrame released_together(std::initializer_list<Key> keys) {
    InputSampler s;
    for (const Key k : keys) s.on_event(key_event(EventType::KeyDown, k));
    s.end_tick(kTick);
    for (const Key k : keys) s.on_event(key_event(EventType::KeyUp, k));
    return s.end_tick(kTick);
}

std::string show(const std::vector<Ev>& v) {
    std::string s = "[";
    for (const Ev& e : v) {
        s += " (" + std::to_string(static_cast<int>(e.action)) + "," + std::to_string(e.a) + "," + std::to_string(e.b) +
             ")";
    }
    return s + " ]";
}

// Ausgelöste Aktionen; CameraShift (jeden Takt) nur, wenn keep_shift.
std::vector<Ev> run(const InputFrame& f, const BindingContext& ctx, bool keep_shift) {
    std::vector<Ev> out;
    for (const ActionEvent& e : BindingEvaluator{}.evaluate(f, ctx, default_mission_bindings())) {
        if (e.action == Action::CameraShift && !keep_shift) continue;
        out.push_back({e.action, e.a, e.b});
    }
    return out;
}

constexpr bool kKeepShift = true;  // CameraShift (jeden Takt) mit vergleichen

// Ein Fall: Name, ob CameraShift zählt, und die Stelle des Aufrufs für die Meldung.
struct Case {
    const char* label = nullptr;
    bool keep_shift = false;
    std::source_location where = std::source_location::current();
};

void expect(const Case& c, const InputFrame& f, const BindingContext& ctx, const std::vector<Ev>& want) {
    const std::vector<Ev> got = run(f, ctx, c.keep_shift);
    bool same = got.size() == want.size();
    for (size_t i = 0; same && i < got.size(); ++i) {
        same = got[i].action == want[i].action && got[i].a == want[i].a && got[i].b == want[i].b;
    }
    if (!same)
        test::fail(__FILE__, static_cast<int>(c.where.line()),
                   std::string(c.label) + ": " + show(got) + " erwartet " + show(want));
}

constexpr BindingContext kNone{};

BindingContext with_command(int c) {
    BindingContext ctx;
    ctx.command = c;
    return ctx;
}

}  // namespace

TEST("input: Belegung Vorspann je Zeile") {
    // "/" los, nur wenn erlaubt (Anfang bis L_47cb15)
    BindingContext dbg;
    dbg.debug_toggle_allowed = true;
    expect({"/ erlaubt"}, released(Key::Slash), dbg, {{Action::DebugCameraToggle}});
    expect({"/ gesperrt"}, released(Key::Slash), kNone, {});
    // L_47cb15: Bit 0x200: Esc sendet 0x934, sonst wird nichts ausgewertet (auch nicht Umschalt)
    BindingContext esc_only;
    esc_only.esc_only = true;
    expect({"Esc mit 0x200", kKeepShift}, released(Key::Escape), esc_only, {{Action::SkipSequence}});
    expect({"A mit 0x200", kKeepShift}, released(Key::A), esc_only, {});
    expect({"Leertaste mit 0x200", kKeepShift}, released(Key::Space), esc_only, {});
    // L_47cb4e: Leertaste bei Kommando 0x1e bricht ab, danach weiter zu 0x62c
    expect({"Leertaste Kommando 0x1e"}, released(Key::Space), with_command(0x1e),
           {{Action::CancelCommand}, {Action::CameraCenterGroup}});
    // L_47cb7b: Esc
    expect({"Esc ohne Kommando"}, released(Key::Escape), kNone, {{Action::SkipSequence}, {Action::GameMenu}});
    expect({"Esc Kommando 2"}, released(Key::Escape), with_command(2),
           {{Action::SkipSequence}, {Action::CancelCommand}});
    expect({"Esc Kommando 3"}, released(Key::Escape), with_command(3), {{Action::SkipSequence}, {Action::GameMenu}});
    // L_47cbec bis L_47cc2c und L_47ccba, L_47cce0: Ziffernblock -/+
    expect({"Kp- ab"}, pressed(Key::KpMinus), kNone, {{Action::KeypadMinusHeld, 1}, {Action::CameraZoomOut}});
    expect({"Kp- los"}, released(Key::KpMinus), kNone, {{Action::KeypadMinusHeld, 0}});
    expect({"Kp+ ab"}, pressed(Key::KpPlus), kNone, {{Action::KeypadPlusHeld, 1}, {Action::CameraZoomIn}});
    expect({"Kp+ los"}, released(Key::KpPlus), kNone, {{Action::KeypadPlusHeld, 0}});
    // L_47cc42: Sondermodi kehren nach den Ziffernblock-Bits zurück
    for (const int mode : {0xf, 0x10}) {
        BindingContext sm;
        sm.special_mode = mode;
        expect({"Sondermodus Tab", kKeepShift}, released(Key::Tab), sm, {});
        expect({"Sondermodus Kp-", kKeepShift}, pressed(Key::KpMinus), sm, {{Action::KeypadMinusHeld, 1}});
        expect({"Sondermodus Esc", kKeepShift}, released(Key::Escape), sm,
               {{Action::SkipSequence}, {Action::GameMenu}});
    }
    BindingContext other_mode;
    other_mode.special_mode = 0x11;
    expect({"anderer Zustand"}, released(Key::Tab), other_mode, {{Action::HudMessage715}});
    expect({"Tab"}, released(Key::Tab), kNone, {{Action::HudMessage715}});                   // L_47cc42
    expect({"Leertaste"}, released(Key::Space), kNone, {{Action::CameraCenterGroup}});       // L_47cc6b
    expect({"Kp-Enter"}, released(Key::KpEnter), kNone, {{Action::CameraDynamicDistance}});  // L_47cc91
    expect({"Enter ist nicht Kp-Enter"}, released(Key::Enter), kNone, {});
    // L_47cd06: Umschalt jeden Takt
    expect({"Umschalt gehalten", kKeepShift}, held({Key::LeftShift}), kNone, {{Action::CameraShift, 1}});
    expect({"Umschalt rechts", kKeepShift}, held({Key::RightShift}), kNone, {{Action::CameraShift, 1}});
    expect({"ohne Umschalt", kKeepShift}, held({}), kNone, {{Action::CameraShift, 0}});
    // L_47cd06 bis L_47ce84: Ziffernblock 1 bis 9 ab
    const Key kp[9] = {Key::Kp1, Key::Kp2, Key::Kp3, Key::Kp4, Key::Kp5, Key::Kp6, Key::Kp7, Key::Kp8, Key::Kp9};
    for (int n = 1; n <= 9; ++n) {
        expect({"Ziffernblock ab"}, pressed(kp[n - 1]), kNone, {{Action::CameraPreset, n}});
        expect({"Ziffernblock los"}, released(kp[n - 1]), kNone, {});
    }
    // Kanten: Vorspannzeilen mit "ab" reagieren nicht auf "los" und umgekehrt
    expect({"Tab ab"}, pressed(Key::Tab), kNone, {});
    expect({"Leertaste ab"}, pressed(Key::Space), kNone, {});
}

TEST("input: Belegung Befehle je Zeile") {
    const Key ctrl = Key::LeftCtrl;
    const Key alt = Key::LeftAlt;
    expect({"Strg+A"}, released(Key::A, {ctrl}), kNone, {{Action::HudCommand, 0, 13}});
    expect({"A"}, released(Key::A), kNone, {{Action::HudCommand, 1, 2}});
    expect({"B"}, released(Key::B), kNone, {{Action::HudCommand, 1, 10}});
    expect({"D"}, released(Key::D), kNone, {{Action::HudCommand, 0, 9}});
    expect({"Strg+E"}, released(Key::E, {ctrl}), kNone, {{Action::HudCommand, 0, 2}});
    expect({"E"}, released(Key::E), kNone, {{Action::HudCommand, 0, 14}});
    expect({"F"}, released(Key::F), kNone, {{Action::HudCommand, 0, 16}});
    expect({"Strg+G"}, released(Key::G, {ctrl}), kNone, {{Action::HudCommand, 1, 3}});
    expect({"G"}, released(Key::G), kNone, {{Action::HudCommand, 1, 4}});
    expect({"Strg+H"}, released(Key::H, {ctrl}), kNone, {{Action::HudCommand, 0, 7}});
    expect({"H"}, released(Key::H), kNone, {{Action::HudCommand, 0, 0}, {Action::HudCommand, 0, 1}});
    expect({"I"}, released(Key::I), kNone, {{Action::HudCommand, 1, 5}});
    expect({"J"}, released(Key::J), kNone, {{Action::HudCommand, 0, 10}, {Action::HudCommand, 0, 5}});
    expect({"K"}, released(Key::K), kNone, {{Action::HudCommand, 0, 3}});
    expect({"L"}, released(Key::L), kNone, {{Action::HudCommand, 0, 6}});
    expect({"M"}, released(Key::M), kNone, {{Action::HudCommand, 1, 0}});
    expect({"N"}, released(Key::N), kNone, {{Action::HudCommand, 0, 8}});
    expect({"O"}, released(Key::O), kNone, {{Action::UiSound, 0x3b}, {Action::HudMessage72c, 1}});
    expect({"Strg+P"}, released(Key::P, {ctrl}), kNone, {{Action::HudCommand, 1, 8}});
    expect({"P"}, released(Key::P), kNone, {{Action::HudCommand, 1, 6}});
    expect({"Q"}, released(Key::Q), kNone, {{Action::HudCommand, 0, 11}, {Action::HudCommand, 0, 4}});
    expect({"Strg+R"}, released(Key::R, {ctrl}), kNone, {{Action::HudCommand, 0, 12}});
    expect({"Alt+R"}, released(Key::R, {alt}), kNone, {{Action::HudCommand, 1, 11}});
    expect({"R"}, released(Key::R), kNone, {{Action::HudCommand, 1, 9}});
    expect({"S"}, released(Key::S), kNone, {{Action::HudCommand, 1, 1}});
    expect({"U"}, released(Key::U), kNone, {{Action::HudCommand, 1, 7}});
    expect({"W"}, released(Key::W), kNone, {{Action::HudMessage73e}});
    expect({"Y"}, released(Key::Y), kNone, {{Action::HudCommand, 0, 15}});
    // L_47d372 bis L_47d6dc: Ziffern
    const Key digit[9] = {Key::D1, Key::D2, Key::D3, Key::D4, Key::D5, Key::D6, Key::D7, Key::D8, Key::D9};
    for (int n = 1; n <= 9; ++n) {
        const Key k = digit[n - 1];
        expect({"Ziffer"}, released(k), kNone, {{Action::SquadSelect, n, 0}});
        expect({"Umschalt+Ziffer"}, released(k, {Key::LeftShift}), kNone, {{Action::SquadSelect, n, 1}});
        expect({"Strg+Ziffer"}, released(k, {ctrl}), kNone, {{Action::SquadAssign, n, 0}});
        expect({"Alt+Ziffer"}, released(k, {alt}), kNone, {{Action::SquadAlt, n, 0}});
    }
    expect({"Ziffer 0 ist nicht belegt"}, released(Key::D0), kNone, {});
    // L_47d6ea bis L_47d7ac: F1 bis F8
    const Key fkey[8] = {Key::F1, Key::F2, Key::F3, Key::F4, Key::F5, Key::F6, Key::F7, Key::F8};
    for (int i = 0; i < 8; ++i) expect({"F1..F8"}, released(fkey[i]), kNone, {{Action::HudSlot, i, 0}});
    expect({"Gravis"}, released(Key::Grave), kNone, {{Action::HudMessage725}});  // L_47d7c9
    expect({"V"}, released(Key::V), kNone, {{Action::Formation, 0}});            // L_47d7e6
    expect({"C"}, released(Key::C), kNone, {{Action::Formation, 1}});
    expect({"X"}, released(Key::X), kNone, {{Action::Formation, 2}});
    expect({"Z"}, released(Key::Z), kNone, {{Action::Formation, 3}});  // L_47d83d
    // Befehle reagieren auf "los", nicht auf "ab"; T ist nicht belegt
    expect({"A ab"}, pressed(Key::A), kNone, {});
    expect({"T"}, released(Key::T), kNone, {});
}

TEST("input: Belegung nach den Befehlen je Zeile") {
    expect({"F10"}, released(Key::F10), kNone, {{Action::TacMapCycle}});                                   // L_47d85a
    expect({"F9"}, released(Key::F9), kNone, {{Action::HudMessage732, 1, 1}});                             // L_47d955
    expect({"F11"}, released(Key::F11), kNone, {{Action::UiSound, 0x3b}, {Action::HudMessage734, 1, 0}});  // L_47d972
    expect({"Strg+Einfg"}, released(Key::Insert, {Key::RightCtrl}), kNone, {{Action::NameEasterEgg}});     // L_47d9a4
    expect({"Einfg"}, released(Key::Insert), kNone, {});
    // L_47d9c0: Objekt aus 0x122 jeden Takt zurücksetzen, Pfeile nur mit Schalter "/"
    BindingContext obj;
    obj.debug_object = true;
    expect({"Objekt ohne Schalter"}, held({Key::Up}), obj, {{Action::DebugOffsetReset}});
    BindingContext cam = obj;
    cam.debug_camera = true;
    expect({"oben"}, held({Key::Up}), cam, {{Action::DebugOffsetReset}, {Action::DebugOffset, -1, 0}});
    expect({"unten"}, held({Key::Down}), cam, {{Action::DebugOffsetReset}, {Action::DebugOffset, 1, 0}});
    expect({"links"}, held({Key::Left}), cam, {{Action::DebugOffsetReset}, {Action::DebugOffset, 0, -1}});
    expect({"rechts"}, held({Key::Right}), cam, {{Action::DebugOffsetReset}, {Action::DebugOffset, 0, 1}});
    expect({"oben und links"}, held({Key::Up, Key::Left}), cam,
           {{Action::DebugOffsetReset}, {Action::DebugOffset, -1, 0}, {Action::DebugOffset, 0, -1}});
    BindingContext no_obj;
    no_obj.debug_camera = true;
    expect({"Schalter ohne Objekt"}, held({Key::Up}), no_obj, {});
}

TEST("input: Belegung Vorrang der Modifikatoren") {
    // Ziffern: Alt vor Strg (L_47d372: erst cmp ebx (Alt), dann cmp ebp (Strg))
    expect({"Strg+Alt+1"}, released(Key::D1, {Key::LeftCtrl, Key::LeftAlt}), kNone, {{Action::SquadAlt, 1, 0}});
    expect({"Strg+Umschalt+1"}, released(Key::D1, {Key::LeftCtrl, Key::LeftShift}), kNone,
           {{Action::SquadAssign, 1, 0}});
    // Buchstaben: Strg vor ohne; bei R Strg vor Alt
    expect({"Strg+Alt+R"}, released(Key::R, {Key::RightCtrl, Key::RightAlt}), kNone, {{Action::HudCommand, 0, 12}});
    expect({"Strg+Umschalt+A"}, released(Key::A, {Key::LeftCtrl, Key::LeftShift}), kNone,
           {{Action::HudCommand, 0, 13}});
    expect({"Alt+A"}, released(Key::A, {Key::LeftAlt}), kNone, {{Action::HudCommand, 1, 2}});
    expect({"Strg+H"}, released(Key::H, {Key::RightCtrl}), kNone, {{Action::HudCommand, 0, 7}});
    // Rechte Modifikatoren zählen wie linke (ctrl_down_533890: 0x1d oder 0x9d, alt_down_5338d0: 0x38 oder 0xb8)
    expect({"rechte Alt+2"}, released(Key::D2, {Key::RightAlt}), kNone, {{Action::SquadAlt, 2, 0}});
}

TEST("input: Belegung höchstens ein Befehl je Takt") {
    expect({"A und B"}, released_together({Key::A, Key::B}), kNone, {{Action::HudCommand, 1, 2}});
    expect({"B und A"}, released_together({Key::B, Key::A}), kNone,
           {{Action::HudCommand, 1, 2}});  // Tabelle, nicht Eingang
    expect({"Z und 1"}, released_together({Key::Z, Key::D1}), kNone, {{Action::SquadSelect, 1, 0}});
    // Vorspann läuft mit: Tab und Leertaste vor dem Befehl
    expect({"Tab, Leertaste und B"}, released_together({Key::Tab, Key::Space, Key::B}), kNone,
           {{Action::HudMessage715}, {Action::CameraCenterGroup}, {Action::HudCommand, 1, 10}});
    // Ein Befehl beendet auch den Teil danach (F10, F11)
    expect({"A und F10"}, released_together({Key::A, Key::F10}), kNone, {{Action::HudCommand, 1, 2}});
    expect({"F10 und F11"}, released_together({Key::F10, Key::F11}), kNone,
           {{Action::TacMapCycle}, {Action::UiSound, 0x3b}, {Action::HudMessage734, 1, 0}});
    // F9 kehrt zurück: F11 und Strg+Einfg nicht mehr
    expect({"F9 und F11"}, released_together({Key::F9, Key::F11}), kNone, {{Action::HudMessage732, 1, 1}});
    expect({"Esc und A"}, released_together({Key::Escape, Key::A}), kNone,
           {{Action::SkipSequence}, {Action::GameMenu}, {Action::HudCommand, 1, 2}});
}

TEST("input: Belegung Abbruch wirkt auf die folgenden Zeilen") {
    // state_reset_47ca20 nullt +0x68 und +0x50: Esc nach der Leertaste sieht Kommando 0 und öffnet das Menü.
    expect({"Leertaste und Esc bei 0x1e"}, released_together({Key::Space, Key::Escape}), with_command(0x1e),
           {{Action::CancelCommand}, {Action::SkipSequence}, {Action::GameMenu}, {Action::CameraCenterGroup}});
    // Sondermodus und Kommando 0x1e: der Abbruch beendet den Sondermodus, die Torzeile hält nicht mehr an.
    BindingContext sm = with_command(0x1e);
    sm.special_mode = 0xf;
    expect({"Leertaste im Sondermodus"}, released(Key::Space), sm,
           {{Action::CancelCommand}, {Action::CameraCenterGroup}});
    sm.command = 2;
    expect({"Esc und Tab im Sondermodus"}, released_together({Key::Escape, Key::Tab}), sm,
           {{Action::SkipSequence}, {Action::CancelCommand}, {Action::HudMessage715}});
    sm.command = 3;  // Esc öffnet das Menü, der Sondermodus bleibt
    expect({"Esc Menü im Sondermodus"}, released_together({Key::Escape, Key::Tab}), sm,
           {{Action::SkipSequence}, {Action::GameMenu}});
    // Schalter "/" wirkt im selben Takt auf die Pfeilzeilen (st[0] Bit 0x2, L_47d9c0)
    InputSampler s;
    s.on_event(key_event(EventType::KeyDown, Key::Up));
    s.on_event(key_event(EventType::KeyDown, Key::Slash));
    s.end_tick(kTick);
    s.on_event(key_event(EventType::KeyUp, Key::Slash));
    const InputFrame f = s.end_tick(kTick);
    BindingContext dbg;
    dbg.debug_toggle_allowed = true;
    dbg.debug_object = true;
    expect({"/ mit Pfeil"}, f, dbg,
           {{Action::DebugCameraToggle}, {Action::DebugOffsetReset}, {Action::DebugOffset, -1, 0}});
    dbg.debug_camera = true;
    expect({"/ aus mit Pfeil"}, f, dbg, {{Action::DebugCameraToggle}, {Action::DebugOffsetReset}});
}

TEST("input: Belegung Ziffernblock-Bits bei Tipper in einem Takt") {
    // ABWEICHUNG (bindings.cpp): beide Kanten in einem Takt; das Bit folgt dem gehaltenen Zustand (los).
    InputSampler s;
    s.on_event(key_event(EventType::KeyDown, Key::KpMinus));
    s.on_event(key_event(EventType::KeyUp, Key::KpMinus));
    const InputFrame f = s.end_tick(kTick);
    expect({"Kp- Tipper"}, f, kNone,
           {{Action::KeypadMinusHeld, 0}, {Action::KeypadMinusHeld, 0}, {Action::CameraZoomOut}});
}

TEST("input: Esc-Kommandotabelle mit allen 32 Einträgen") {
    // Bytetabelle 0x47da84 (Index = Kommando - 2), unabhängig abgeschrieben aus der Exe des Nvidia-Stands.
    const uint8_t expected[32] = {0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 1, 1, 0, 0,
                                  0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0};
    const auto& table = esc_command_table();
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(int{table[static_cast<size_t>(i)]}, int{expected[i]});
        const int command = i + 2;
        CHECK_EQ(esc_cancels_command(command), expected[i] == 0);
        const Action second = expected[i] == 0 ? Action::CancelCommand : Action::GameMenu;
        expect({"Esc je Kommando"}, released(Key::Escape), with_command(command), {{Action::SkipSequence}, {second}});
    }
    // Außerhalb 2..33: Menü (vorzeichenloser Vergleich, L_47cb7b)
    for (const int command : {0, 1, 34, 35, -1, 0x1000}) {
        CHECK(!esc_cancels_command(command));
        expect({"Esc außerhalb"}, released(Key::Escape), with_command(command),
               {{Action::SkipSequence}, {Action::GameMenu}});
    }
}

TEST("input: Esc-Kommandotabelle gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto bytes = exe.bytes(0x47da84, 32);
    REQUIRE(bytes.size() == 32);
    const auto& table = esc_command_table();
    for (size_t i = 0; i < 32; ++i) CHECK_EQ(int{table[i]}, int{bytes[i]});
}

TEST("input: Belegungstabelle ist wohlgeformt") {
    const auto table = default_mission_bindings();
    REQUIRE(!table.empty());
    for (const Binding& r : table) {
        CHECK_EQ(r.trigger == Trigger::Always, r.key == Key::Unknown);
        if (r.action == Action::None) CHECK(r.stop_after);  // nur Torzeilen ohne Aktion
    }
    // Ohne Eingabe und ohne Zustand: nur Umschalt (0x630 mit 0).
    expect({"leer", kKeepShift}, held({}), kNone, {{Action::CameraShift, 0}});
    // Senke und Liste liefern dasselbe.
    const InputFrame f = released(Key::H);
    std::vector<ActionEvent> via_sink;
    BindingEvaluator{}.evaluate(f, kNone, table, [&](const ActionEvent& e) { via_sink.push_back(e); });
    const auto via_list = BindingEvaluator{}.evaluate(f, kNone, table);
    REQUIRE(via_sink.size() == via_list.size());
    for (size_t i = 0; i < via_sink.size(); ++i) CHECK(via_sink[i].binding == via_list[i].binding);
}
