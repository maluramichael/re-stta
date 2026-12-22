// Tests der Eingabe im Einsatz (docs/engine/eingabe.md 3.8 bis 3.10, Arbeitspaket E7): erfundene InputFrame-Folgen
// über InputSampler, Kamera über CameraControl mit einer CameraWorld-Attrappe, Aktionen über einen ActionSink.
#include "test.h"

#include "input/mission_input.h"

#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using namespace restta::input;
using restta::DrawTime;
using restta::Interpolated;
using restta::kPi;
using restta::vec3;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;
using restta::platform::MouseLeft;
using restta::platform::MouseMiddle;
using restta::platform::MouseRight;

namespace {

constexpr double kTick = 1.0 / 30.0;
constexpr double kEps = 1e-5;
constexpr int kW = 800;
constexpr int kH = 600;

// Attrappe der Welt: zwei Gruppen mit fester Richtung; follow zählt nur.
class FakeWorld : public CameraWorld {
public:
    int count = 2;
    std::vector<vec3> directions{{0, 1, 0}, {1, 0, 0}};
    int follow_calls = 0;
    double last_dt = -1;

    int next_group(int current, bool& created) override {
        if (count == 0) {
            count = 1;
            created = true;
            return 0;
        }
        return current + 1 < count ? current + 1 : 0;
    }
    bool group_direction(int group, vec3& out) const override {
        if (group < 0 || group >= static_cast<int>(directions.size())) return false;
        out = directions[static_cast<size_t>(group)];
        return true;
    }
    void follow(CameraPose& pose, uint32_t, int, double dt) override {
        ++follow_calls;
        last_dt = dt;
        pose.eye = pose.target + vec3{0, 0, pose.distance};
    }
};

// Ereignisse eines Takts sammeln, dann end_tick. Anzeige kW x kH, Cursorbereich gleich groß: Fensterpunkt = Cursor.
class Feed {
public:
    Feed() {
        s.set_view(kW, kH);
        s.set_cursor_area(Rect{0, 0, kW, kH});
    }
    Feed& key_down(Key k) { return ev(EventType::KeyDown, k); }
    Feed& key_up(Key k) { return ev(EventType::KeyUp, k); }
    Feed& move(int to_x, int to_y) {
        Event e;
        e.type = EventType::MouseMove;
        e.x = x = to_x;
        e.y = y = to_y;
        s.on_event(e);
        return *this;
    }
    Feed& button_down(uint8_t b) { return button(EventType::MouseDown, b); }
    Feed& button_up(uint8_t b) { return button(EventType::MouseUp, b); }
    Feed& delta(int dx, int dy) {
        Event e;
        e.type = EventType::MouseDelta;
        e.dx = dx;
        e.dy = dy;
        s.on_event(e);
        return *this;
    }
    Feed& wheel(int w) {
        Event e;
        e.type = EventType::MouseWheel;
        e.wheel = w;
        s.on_event(e);
        return *this;
    }
    Feed& focus_lost() {
        Event e;
        e.type = EventType::FocusLost;
        s.on_event(e);
        return *this;
    }
    InputFrame end() { return s.end_tick(kTick); }

    InputSampler s;
    int x = 0, y = 0;

private:
    Feed& ev(EventType t, Key k) {
        Event e;
        e.type = t;
        e.key = k;
        s.on_event(e);
        return *this;
    }
    Feed& button(EventType t, uint8_t b) {
        Event e;
        e.type = t;
        e.button = b;
        e.x = x;
        e.y = y;
        s.on_event(e);
        return *this;
    }
};

struct Ev {
    Action action;
    int a = 0, b = 0;
};

// Ein Einsatz mit Kamera, Welt und aufgezeichneten Aktionen.
struct Rig {
    MissionInput input;
    CameraControl camera;
    FakeWorld world;
    std::vector<Ev> events;
    void tick(const InputFrame& in) {
        input.tick(in, kTick, kW, kH, camera, world,
                   [this](const ActionEvent& e) { events.push_back({e.action, e.a, e.b}); });
    }
};

bool same_pose(const CameraPose& a, const CameraPose& b) {
    auto eq = [](float x, float y) { return std::fabs(static_cast<double>(x) - y) <= kEps; };
    return eq(a.target.x, b.target.x) && eq(a.target.y, b.target.y) && eq(a.target.z, b.target.z) && eq(a.yaw, b.yaw) &&
           eq(a.pitch, b.pitch) && eq(a.look_pitch, b.look_pitch) && eq(a.look_yaw, b.look_yaw) &&
           eq(a.distance, b.distance);
}

std::string show(const std::vector<Ev>& v) {
    std::string s = "[";
    for (const Ev& e : v)
        s += " (" + std::to_string(static_cast<int>(e.action)) + "," + std::to_string(e.a) + "," + std::to_string(e.b) +
             ")";
    return s + " ]";
}

void check_events(const std::vector<Ev>& got, std::initializer_list<Ev> want, int line) {
    bool ok = got.size() == want.size();
    size_t i = 0;
    for (const Ev& w : want) {
        if (!ok) break;
        const Ev& g = got[i++];
        ok = g.action == w.action && g.a == w.a && g.b == w.b;
    }
    if (!ok) test::fail(__FILE__, line, "Aktionen " + show(got) + " != " + show(std::vector<Ev>(want)));
}

}  // namespace

TEST("input: MissionInput Ziffernblock - und + wechseln die Zoomstufe") {
    Rig r;
    Interpolated<CameraPose> out(r.camera.pose());
    CHECK_NEAR(r.camera.pose().distance, 32.5, kEps);

    Feed f;
    f.key_down(Key::KpMinus);
    r.tick(f.end());  // Tick 1: ab -> 0x62e, Stufe 2 -> 3
    CHECK_NEAR(r.camera.pose().distance, 50.0, kEps);
    CHECK((r.input.state().flags & UserKeypadMinus) != 0);
    r.camera.publish(out, 1);
    // Zoomstufen sind kein Sprung in CameraControl: publish speichert, die Zwischenbilder überblenden einen Tick.
    CHECK_NEAR(out.previous().distance, 32.5, kEps);
    CHECK_NEAR(out.current().distance, 50.0, kEps);
    CHECK_NEAR(out.at(DrawTime{1, 0.5f}).distance, 41.25, kEps);

    f.key_up(Key::KpMinus);
    r.tick(f.end());  // Tick 2: los, Bit 0x80 aus, Abstand bleibt
    CHECK_NEAR(r.camera.pose().distance, 50.0, kEps);
    CHECK((r.input.state().flags & UserKeypadMinus) == 0);
    r.camera.publish(out, 2);

    f.key_down(Key::KpMinus);
    r.tick(f.end());  // schon Stufe 3: bleibt
    CHECK_NEAR(r.camera.pose().distance, 50.0, kEps);
    f.key_up(Key::KpMinus);
    r.tick(f.end());

    f.key_down(Key::KpPlus);
    r.tick(f.end());  // 0x62f: zurück auf 32.5
    CHECK_NEAR(r.camera.pose().distance, 32.5, kEps);
    CHECK((r.input.state().flags & UserKeypadPlus) != 0);
    r.camera.publish(out, 5);
    CHECK_NEAR(out.previous().distance, 50.0, kEps);
    CHECK_NEAR(out.current().distance, 32.5, kEps);
    f.key_up(Key::KpPlus);
    r.tick(f.end());
    CHECK((r.input.state().flags & UserKeypadPlus) == 0);

    // Die Gehalten-Bits gehen auch an den Sink (Zustand von st_UserInput), die Zoomstufen nicht.
    check_events(r.events,
                 {{Action::KeypadMinusHeld, 1, 0},
                  {Action::KeypadMinusHeld, 0, 0},
                  {Action::KeypadMinusHeld, 1, 0},
                  {Action::KeypadMinusHeld, 0, 0},
                  {Action::KeypadPlusHeld, 1, 0},
                  {Action::KeypadPlusHeld, 0, 0}},
                 __LINE__);
    CHECK_EQ(r.world.follow_calls, 6);
    CHECK_NEAR(r.world.last_dt, kTick, 1e-12);
}

TEST("input: MissionInput Tipper wie --key im selben Tick") {
    // restta --key schickt KeyDown und nach hold Bildern KeyUp; bei mehreren Bildern je Tick landen beide in einem
    // Tick: pressed und released, down = false.
    Rig r;
    Interpolated<CameraPose> out(r.camera.pose());
    Feed f;
    f.key_down(Key::KpMinus).key_up(Key::KpMinus);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 50.0, kEps);
    CHECK((r.input.state().flags & UserKeypadMinus) == 0);  // ABWEICHUNG in bindings.cpp: a = gehalten
    r.camera.publish(out, 1);
    CHECK_NEAR(out.current().distance, 50.0, kEps);
    f.key_down(Key::KpPlus).key_up(Key::KpPlus);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 32.5, kEps);
    CHECK((r.input.state().flags & UserKeypadPlus) == 0);
}

TEST("input: MissionInput Rad zählt nur das Vorzeichen") {
    Rig r;
    Feed f;
    f.wheel(1);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 22.5, kEps);
    f.wheel(3);
    r.tick(f.end());  // drei Rasten in einem Takt: einmal -10
    CHECK_NEAR(r.camera.pose().distance, 15.0, kEps);
    f.wheel(-1);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 25.0, kEps);
    r.tick(f.end());  // kein Rad: nichts
    CHECK_NEAR(r.camera.pose().distance, 25.0, kEps);
    CHECK(r.events.empty());
}

TEST("input: MissionInput rechte Taste ziehen dreht Orbit oder Blick") {
    Rig r;
    CameraControl ref;
    Feed f;
    f.button_down(MouseRight);
    r.tick(f.end());  // gedrückt ohne Bewegung: drag_rotate(0, 0)
    ref.drag_rotate(0, 0);
    ref.set_shift(false);
    CHECK(same_pose(r.camera.pose(), ref.pose()));

    f.delta(10, 5);
    r.tick(f.end());
    ref.drag_rotate(10, 5);
    ref.set_shift(false);
    CHECK(same_pose(r.camera.pose(), ref.pose()));
    CHECK_NEAR(r.camera.pose().yaw, kPi - 0.1, 1e-5);
    CHECK_NEAR(r.camera.pose().pitch, 0.55, 1e-5);

    // Umschalt: im selben Takt dreht noch der Orbit (Maus vor Tastatur), ab dem nächsten der Blick.
    f.key_down(Key::LeftShift).delta(4, 0);
    r.tick(f.end());
    ref.drag_rotate(4, 0);
    ref.set_shift(true);
    CHECK(same_pose(r.camera.pose(), ref.pose()));
    CHECK(r.camera.look_mode());
    const float yaw = r.camera.pose().yaw;
    const float look_yaw = r.camera.pose().look_yaw;
    f.delta(20, 0);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().yaw, yaw, kEps);
    CHECK_NEAR(r.camera.pose().look_yaw, look_yaw - 0.2, 1e-5);
    // Mitte allein dreht nicht.
    f.key_up(Key::LeftShift).button_up(MouseRight).button_down(MouseMiddle).delta(30, 30);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().look_yaw, look_yaw - 0.2, 1e-5);
    CHECK(r.events.empty());
}

TEST("input: MissionInput beide Tasten zoomen über die senkrechte Bewegung") {
    Rig r;
    Feed f;
    f.button_down(MouseLeft).button_down(MouseRight).delta(3, 7);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 39.5, kEps);  // 0x626(dy): Abstand += 7
    const float yaw = r.camera.pose().yaw;
    CHECK_NEAR(yaw, kPi, kEps);  // dreht nicht
    f.delta(0, -100);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 15.0, kEps);  // geklemmt

    // Mit Umschalt: nichts (auch kein Drehen).
    f.key_down(Key::RightShift).delta(0, 10);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 15.0, kEps);
    CHECK_NEAR(r.camera.pose().yaw, yaw, kEps);
    f.key_up(Key::RightShift);
    r.tick(f.end());

    // st+0x5c Bit 0 (Formation wird gezogen): nichts.
    r.input.state().mouse_flags |= 1;
    f.delta(0, 10);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 15.0, kEps);
    r.input.state().mouse_flags &= ~1u;
    f.delta(0, 10);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 25.0, kEps);

    // Nur links: Auswahlrahmen, die Kamera bleibt.
    f.button_up(MouseRight).delta(10, 10);
    r.tick(f.end());
    CHECK_NEAR(r.camera.pose().distance, 25.0, kEps);
    CHECK_NEAR(r.camera.pose().yaw, yaw, kEps);
}

TEST("input: on_screen_edge Randbreite 1 Pixel") {
    CHECK(on_screen_edge(0, 300, kW, kH));
    CHECK(on_screen_edge(-3, 300, kW, kH));
    CHECK(on_screen_edge(799, 300, kW, kH));
    CHECK(!on_screen_edge(798, 300, kW, kH));
    CHECK(!on_screen_edge(1, 300, kW, kH));
    CHECK(on_screen_edge(400, 0, kW, kH));
    CHECK(on_screen_edge(400, 599, kW, kH));
    CHECK(!on_screen_edge(400, 598, kW, kH));
    CHECK(!on_screen_edge(400, 1, kW, kH));
    CHECK(!on_screen_edge(400, 300, kW, kH));
    CHECK(on_screen_edge(639, 300, 640, 480));
    CHECK(!on_screen_edge(638, 479 - 1, 640, 480));
    CHECK(on_screen_edge(638, 479, 640, 480));
}

TEST("input: MissionInput Bildrand schwenkt nur nach der belegten Regel") {
    // Vorgabe wie die Anlage (st[0] = 0x40): Bit 0 aus, kein Schwenk am Rand.
    {
        Rig r;
        CHECK(!r.input.edge_pan());
        Feed f;
        f.move(0, 300).delta(-5, 0);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
        CHECK_NEAR(r.camera.pose().distance, 32.5, kEps);
    }
    // Bit 0 an: Rand links, Bewegung -5, 2 ergibt edge_pan(-5, 2, dt).
    {
        Rig r;
        r.input.set_edge_pan(true);
        CameraControl ref;  // gleiche Folge von Hand: Maus (0x62a), Tastatur (0x630), Fortschreiben
        FakeWorld ref_world;
        Feed f;
        f.move(0, 300).delta(-5, 2);
        r.tick(f.end());
        ref.edge_pan(-5, 2, kTick);
        ref.set_shift(false);
        ref.tick(kTick, ref_world);
        CHECK(r.camera.free_mode());
        CHECK(same_pose(r.camera.pose(), ref.pose()));
        CHECK(r.camera.pose().target.x != 50.0f || r.camera.pose().target.y != 50.0f);  // geschwenkt
        CHECK_NEAR(r.camera.pose().distance, 0.0, kEps);
    }
    // Innen, knapp neben dem Rand: nichts.
    for (const auto& p : {std::pair{1, 300}, std::pair{798, 300}, std::pair{400, 1}, std::pair{400, 598}}) {
        Rig r;
        r.input.set_edge_pan(true);
        Feed f;
        f.move(p.first, p.second).delta(4, 4);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
    }
    // Alle vier Ränder: ja.
    for (const auto& p : {std::pair{0, 300}, std::pair{799, 300}, std::pair{400, 0}, std::pair{400, 599}}) {
        Rig r;
        r.input.set_edge_pan(true);
        Feed f;
        f.move(p.first, p.second).delta(4, 4);
        r.tick(f.end());
        CHECK(r.camera.free_mode());
    }
    // Richtung ist die Rohbewegung, nicht die Seite: Rand rechts, Bewegung nach links schwenkt nach links.
    {
        Rig a, b;
        a.input.set_edge_pan(true);
        b.input.set_edge_pan(true);
        Feed fa, fb;
        fa.move(799, 300).delta(-6, 0);
        fb.move(0, 300).delta(-6, 0);
        a.tick(fa.end());
        b.tick(fb.end());
        CHECK(same_pose(a.camera.pose(), b.camera.pose()));
    }
    // Linke oder rechte Taste gehalten: kein Schwenk; die Mitte zählt nicht.
    {
        Rig r;
        r.input.set_edge_pan(true);
        Feed f;
        f.move(0, 300).button_down(MouseLeft).delta(-5, 0);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
        f.button_up(MouseLeft).button_down(MouseRight).delta(-5, 0);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
        f.button_up(MouseRight).button_down(MouseMiddle).delta(-5, 0);
        r.tick(f.end());
        CHECK(r.camera.free_mode());
    }
    // ORIGINAL: Cursor auf dem Rand ohne Bewegung schaltet den freien Modus ein (Abstand 0, Ziel auf den Augpunkt),
    // ohne zu schwenken.
    {
        Rig r;
        r.input.set_edge_pan(true);
        Feed f;
        r.tick(f.end());  // Cursor (0, 0) ohne Bewegung liegt auf dem Rand
        CHECK(r.camera.free_mode());
        CHECK_NEAR(r.camera.pose().distance, 0.0, kEps);
    }
    {
        Rig r;
        r.input.set_edge_pan(true);
        Feed f;
        f.move(400, 300);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
        const vec3 eye = r.camera.pose().eye;
        f.move(0, 300);
        r.tick(f.end());
        CHECK(r.camera.free_mode());
        CHECK_NEAR(r.camera.pose().target.x, eye.x, kEps);
        CHECK_NEAR(r.camera.pose().target.y, eye.y, kEps);
        CHECK_NEAR(r.camera.pose().target.z, eye.z, kEps);
    }
}

TEST("input: MissionInput Ziffernblock 1 bis 9 mit und ohne Gruppe") {
    const Key keys[9] = {Key::Kp1, Key::Kp2, Key::Kp3, Key::Kp4, Key::Kp5, Key::Kp6, Key::Kp7, Key::Kp8, Key::Kp9};
    // Ohne Gruppe (group -1): keine Wirkung.
    {
        Rig r;
        const CameraPose before = r.camera.pose();
        Feed f;
        for (const Key k : keys) {
            f.key_down(k);
            r.tick(f.end());
            f.key_up(k);
            r.tick(f.end());
        }
        CHECK(same_pose(r.camera.pose(), before));
        CHECK(r.events.empty());
    }
    // Mit Gruppe 0 (Richtung (0, 1, 0), Grundwinkel 0): Gieren = Versatz, Nicken 0.5, bei 5 pi/2.
    for (int n = 1; n <= 9; ++n) {
        Rig r;
        CameraControl ref;
        FakeWorld ref_world;
        Feed f;
        f.key_down(Key::Space).key_up(Key::Space);  // Tipper: los -> 0x62c, Gruppe 0
        r.tick(f.end());
        CHECK_EQ(r.camera.group(), 0);
        ref.center_next_group(ref_world);
        f.key_down(keys[n - 1]);
        r.tick(f.end());
        ref.preset(n, ref_world);
        CHECK_NEAR(r.camera.pose().yaw, ref.pose().yaw, kEps);
        CHECK_NEAR(r.camera.pose().yaw, wrap_angle(preset_offset(n)), kEps);
        CHECK_NEAR(r.camera.pose().pitch, n == 5 ? kPi / 2 : 0.5, 1e-5);
        CHECK(r.events.empty());
    }
    // Mit Gruppe 1 (Richtung (1, 0, 0)): Grundwinkel -pi/2.
    {
        Rig r;
        Feed f;
        f.key_down(Key::Space).key_up(Key::Space);
        r.tick(f.end());
        f.key_down(Key::Space).key_up(Key::Space);
        r.tick(f.end());
        CHECK_EQ(r.camera.group(), 1);
        f.key_down(Key::Kp8);
        r.tick(f.end());
        CHECK_NEAR(r.camera.pose().yaw, wrap_angle(static_cast<float>(-kPi / 2)), 1e-5);
    }
}

TEST("input: MissionInput Umschalt jeden Takt") {
    Rig r;
    Feed f;
    r.tick(f.end());
    CHECK(!r.camera.look_mode());
    f.key_down(Key::LeftShift);
    r.tick(f.end());
    CHECK(r.camera.look_mode());
    r.tick(f.end());  // gehalten ohne Kante: weiter an
    CHECK(r.camera.look_mode());
    r.tick(f.end());
    CHECK(r.camera.look_mode());
    f.key_up(Key::LeftShift);
    r.tick(f.end());
    CHECK(!r.camera.look_mode());
    f.key_down(Key::RightShift);
    r.tick(f.end());
    CHECK(r.camera.look_mode());
    CHECK(r.events.empty());
}

TEST("input: MissionInput übrige Aktionen im Sink in Tabellenreihenfolge") {
    Rig r;
    Feed f;
    for (const Key k : {Key::F11, Key::A, Key::Space, Key::Tab, Key::Escape}) f.key_down(k);
    r.tick(f.end());
    for (const Key k : {Key::F11, Key::A, Key::Space, Key::Tab, Key::Escape}) f.key_up(k);
    r.tick(f.end());
    // Esc (L_47cb7b): 0x934, dann Kommando 0 -> 0x925; Tab 0x715; Leertaste an die Kamera; A 0x727(1, 2) beendet,
    // F11 kommt nicht mehr dran.
    check_events(r.events,
                 {{Action::SkipSequence, 0, 0},
                  {Action::GameMenu, 0, 0},
                  {Action::HudMessage715, 0, 0},
                  {Action::HudCommand, 1, 2}},
                 __LINE__);
    CHECK_EQ(r.camera.group(), 0);  // Leertaste: 0x62c

    // Ziffern mit Umschalt: 0x71a(n, 1); F-Tasten und Formation.
    r.events.clear();
    f.key_down(Key::LeftShift).key_down(Key::D3);
    r.tick(f.end());
    f.key_up(Key::D3);
    r.tick(f.end());
    f.key_up(Key::LeftShift).key_down(Key::F2).key_up(Key::F2);
    r.tick(f.end());
    f.key_down(Key::X).key_up(Key::X);
    r.tick(f.end());
    check_events(r.events, {{Action::SquadSelect, 3, 1}, {Action::HudSlot, 1, 0}, {Action::Formation, 2, 0}}, __LINE__);
}

TEST("input: MissionInput Leertaste bricht Kommando 0x1e ab und zentriert") {
    Rig r;
    r.input.state().command = 0x1e;
    r.input.state().special_mode = 3;
    Feed f;
    f.key_down(Key::Space).key_up(Key::Space);
    r.tick(f.end());
    check_events(r.events, {{Action::CancelCommand, 0, 0}}, __LINE__);
    CHECK_EQ(r.input.state().command, 0);
    CHECK_EQ(r.input.state().special_mode, 0);
    CHECK_EQ(r.camera.group(), 0);

    // Esc mit Kommando 2 (Tabelle 0x47da84[0] = 0): 0x934 und "Cancel command".
    r.events.clear();
    r.input.state().command = 2;
    f.key_down(Key::Escape).key_up(Key::Escape);
    r.tick(f.end());
    check_events(r.events, {{Action::SkipSequence, 0, 0}, {Action::CancelCommand, 0, 0}}, __LINE__);
    CHECK_EQ(r.input.state().command, 0);
}

TEST("input: MissionInput Torzeilen beenden die Auswertung") {
    // Bit 0x200: nur Esc, sonst nichts von der Tastatur; Maus und Kamera laufen weiter.
    {
        Rig r;
        r.input.state().flags |= UserEscOnly;
        Feed f;
        f.key_down(Key::KpMinus).key_down(Key::Tab).key_up(Key::Tab).key_down(Key::LeftShift).wheel(1);
        r.tick(f.end());
        CHECK(r.events.empty());
        CHECK_NEAR(r.camera.pose().distance, 22.5, kEps);  // Rad wirkt
        CHECK(!r.camera.look_mode());                      // 0x630 nicht erreicht
        CHECK((r.input.state().flags & UserKeypadMinus) == 0);
        CHECK_EQ(r.world.follow_calls, 1);
        f.key_down(Key::Escape).key_up(Key::Escape);
        r.tick(f.end());
        check_events(r.events, {{Action::SkipSequence, 0, 0}}, __LINE__);
    }
    // Sondermodus 0x10: Gehalten-Bits noch, dann Ende; der Mausteil endet sofort (kein Rad, kein Ziehen).
    for (const int mode : {0xf, 0x10}) {
        Rig r;
        r.input.state().special_mode = mode;
        Feed f;
        f.key_down(Key::KpMinus).key_down(Key::Tab).key_up(Key::Tab).wheel(1).button_down(MouseRight).delta(10, 10);
        r.tick(f.end());
        check_events(r.events, {{Action::KeypadMinusHeld, 1, 0}}, __LINE__);
        CHECK((r.input.state().flags & UserKeypadMinus) != 0);
        CHECK_NEAR(r.camera.pose().distance, 32.5, kEps);
        CHECK_NEAR(r.camera.pose().yaw, kPi, kEps);
        CHECK_EQ(r.world.follow_calls, 1);
    }
    // Sondermodus mit Bildrand: kein Schwenk.
    {
        Rig r;
        r.input.set_edge_pan(true);
        r.input.state().special_mode = 0xf;
        Feed f;
        f.move(0, 300).delta(-3, 0);
        r.tick(f.end());
        CHECK(!r.camera.free_mode());
    }
}

TEST("input: MissionInput Schalter / und Fokusverlust") {
    // Anlage mit Bit 0x40, ohne Tabelleneintrag: "/" wirkt nicht.
    {
        Rig r;
        Feed f;
        f.key_down(Key::Slash).key_up(Key::Slash);
        r.tick(f.end());
        CHECK((r.input.state().flags & UserDebugCamera) == 0);
        CHECK(r.events.empty());
    }
    {
        Rig r;
        r.input.state().debug_table = true;
        Feed f;
        f.key_down(Key::Slash).key_up(Key::Slash);
        r.tick(f.end());
        CHECK((r.input.state().flags & UserDebugCamera) != 0);
        check_events(r.events, {{Action::DebugCameraToggle, 0, 0}}, __LINE__);
        f.key_down(Key::Slash).key_up(Key::Slash);
        r.tick(f.end());
        CHECK((r.input.state().flags & UserDebugCamera) == 0);
    }
    // ABWEICHUNG: Fokusverlust löscht die Gehalten-Bits des Ziffernblocks.
    {
        Rig r;
        Feed f;
        f.key_down(Key::KpPlus);
        r.tick(f.end());
        CHECK((r.input.state().flags & UserKeypadPlus) != 0);
        f.focus_lost();
        r.tick(f.end());
        CHECK((r.input.state().flags & UserKeypadPlus) == 0);
    }
    // reset: Zustand wie bei der Anlage.
    {
        MissionInput m;
        m.state().command = 5;
        m.set_edge_pan(true);
        m.reset();
        CHECK_EQ(m.state().flags, static_cast<uint32_t>(UserFlag40));
        CHECK_EQ(m.state().command, 0);
        CHECK_EQ(m.state().mouse_flags, 0x80u);
    }
}
