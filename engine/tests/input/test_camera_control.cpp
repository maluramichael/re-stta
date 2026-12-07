// Tests der Kamerasteuerung (docs/engine/eingabe.md 3.10 und 5; Zwischenbilder architektur.md 3).
#include "test.h"

#include "exe_image.h"
#include "input/camera_control.h"

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

using namespace restta::input;
using restta::DrawTime;
using restta::Interpolated;
using restta::kPi;
using restta::vec3;

namespace {

constexpr double kTick = 1.0 / 30.0;
constexpr double kEps = 1e-5;

// Attrappe der Welt: Gruppen 0..count-1, Richtung je Gruppe, follow zählt Aufrufe und setzt den Augpunkt wie eine
// Kreisbahn (für die Tests genügt: Augpunkt = Ziel + (0, 0, Abstand)).
class FakeWorld : public CameraWorld {
public:
    int count = 2;
    std::vector<vec3> directions{{0, 1, 0}, {1, 0, 0}};
    int follow_calls = 0;
    uint32_t last_flags = 0;
    int last_group = -2;
    double last_dt = 0;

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
    void follow(CameraPose& pose, uint32_t flags, int group, double dt) override {
        ++follow_calls;
        last_flags = flags;
        last_group = group;
        last_dt = dt;
        pose.eye = pose.target + vec3{0, 0, pose.distance};
    }
};

// Winkel gleich bis auf Vielfache von 2pi.
bool same_angle(double a, double b, double eps = kEps) {
    double d = std::fmod(a - b, 2.0 * kPi);
    if (d > kPi) d -= 2.0 * kPi;
    if (d < -kPi) d += 2.0 * kPi;
    return std::fabs(d) <= eps;
}

}  // namespace

TEST("input: Kamera Anfangswerte") {
    const CameraControl c;
    CHECK_NEAR(c.pose().distance, 32.5, 0);  // fn_47aba0 L_47ac8a: 0x42020000
    CHECK_NEAR(c.pose().yaw, kPi, 0);        // fn_47b420 L_47b4a7: 0x40490fdb
    CHECK_NEAR(c.pose().pitch, 0.5, 0);      // 0x3f000000
    CHECK_NEAR(c.pose().target.x, 50.0, 0);  // 0x42480000
    CHECK_EQ(c.flags(), 0u);
    CHECK_EQ(c.group(), -1);
}

TEST("input: Kamera Abstand beim Rad in [15, 50]") {
    CameraControl c;
    c.wheel(1);  // vom Benutzer weg: -10
    CHECK_NEAR(c.pose().distance, 22.5, kEps);
    c.wheel(1);
    CHECK_NEAR(c.pose().distance, 15.0, 0);  // geklemmt
    c.wheel(-1);
    CHECK_NEAR(c.pose().distance, 25.0, 0);
    c.wheel(-3);  // ORIGINAL: nur das Vorzeichen zählt
    CHECK_NEAR(c.pose().distance, 35.0, 0);
    c.wheel(-1);
    c.wheel(-1);
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.wheel(0);
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.drag_zoom(-7);  // beide Tasten: dy direkt
    CHECK_NEAR(c.pose().distance, 43.0, 0);
    c.drag_zoom(-100);
    CHECK_NEAR(c.pose().distance, 15.0, 0);
}

TEST("input: Kamera Zoomstufen und Klassen") {
    CHECK_EQ(zoom_class(15.0f), 1);
    CHECK_EQ(zoom_class(23.74f), 1);
    CHECK_EQ(zoom_class(23.75f), 2);  // value_class_47a6f0: >= 23.75 ist 2
    CHECK_EQ(zoom_class(41.25f), 2);  // > 41.25 ist 3
    CHECK_EQ(zoom_class(41.26f), 3);
    CHECK_EQ(zoom_class(std::nanf("")), 1);
    CHECK_EQ(zoom_class(0.0f), 1);
    CHECK_NEAR(zoom_distance(1), 15.0, 0);
    CHECK_NEAR(zoom_distance(2), 32.5, 0);
    CHECK_NEAR(zoom_distance(3), 50.0, 0);

    CameraControl c;
    c.zoom_out();
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.zoom_out();  // bleibt bei 3
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.zoom_in();
    CHECK_NEAR(c.pose().distance, 32.5, 0);
    c.zoom_in();
    CHECK_NEAR(c.pose().distance, 15.0, 0);
    c.zoom_in();  // bleibt bei 1
    CHECK_NEAR(c.pose().distance, 15.0, 0);
    // Zwischenwerte rasten auf die Stufe ein: 45 (Stufe 3) weiter weg bleibt 50, 20 (Stufe 1) näher bleibt 15
    c.wheel(-1);
    c.wheel(-1);
    c.wheel(-1);  // 45
    c.zoom_out();
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.wheel(1);
    c.wheel(1);
    c.wheel(1);  // 20
    c.zoom_in();
    CHECK_NEAR(c.pose().distance, 15.0, 0);
}

TEST("input: Kamera dynamischer Abstand wird von Rad und Stufen beendet") {
    CameraControl c;
    c.dynamic_distance();
    CHECK(c.dynamic());
    c.wheel(1);
    CHECK(!c.dynamic());
    c.dynamic_distance();
    c.zoom_out();
    CHECK(!c.dynamic());
    c.dynamic_distance();
    c.zoom_in();
    CHECK(!c.dynamic());
    c.dynamic_distance();
    c.drag_rotate(5, 5);  // Drehen lässt Bit 2 stehen
    CHECK(c.dynamic());
}

TEST("input: Kamera Orbit Nicken [0, pi/2], Gieren gefaltet, Blick folgt") {
    CameraControl c;
    c.drag_rotate(0, 10);  // Nicken += 0.1
    CHECK_NEAR(c.pose().pitch, 0.6, 1e-6);
    c.drag_rotate(0, 1000);
    CHECK_NEAR(c.pose().pitch, kPi / 2, 1e-6);
    c.drag_rotate(0, -1000);
    CHECK_NEAR(c.pose().pitch, 0.0, 0);
    // Blick folgt dem Orbit (orbit_target_offset_47bd50): pi/2 - Nicken, Gieren + pi
    CHECK_NEAR(c.pose().look_pitch, kPi / 2, 1e-6);
    CHECK_NEAR(c.pose().look_yaw, c.pose().yaw + kPi, 1e-5);

    CameraControl d;
    d.drag_rotate(-400, 0);  // Gieren = pi + 4 > 2pi: gefaltet
    CHECK_NEAR(d.pose().yaw, kPi + 4.0 - 2.0 * kPi, 1e-5);
    CameraControl e;
    e.drag_rotate(400, 0);  // Gieren = pi - 4 < 0: ORIGINAL bleibt negativ
    CHECK_NEAR(e.pose().yaw, kPi - 4.0, 1e-5);
    CHECK(e.pose().yaw < 0.0f);
}

TEST("input: Kamera Faltung wie float_range_wrap_47bce0") {
    CHECK_NEAR(wrap_angle(1.0f), 1.0, 0);
    CHECK_NEAR(wrap_angle(-1.0f), -1.0, 0);
    CHECK_NEAR(wrap_angle(7.0f), 7.0 - 2.0 * kPi, 1e-6);
    CHECK_NEAR(wrap_angle(-7.0f), -7.0 + 2.0 * kPi, 1e-6);
    CHECK_NEAR(wrap_angle(2.0f * kPi), 2.0 * kPi, 0);  // genau 2pi bleibt
    CHECK_NEAR(wrap_angle(0.0f), 0.0, 0);
}

TEST("input: Kamera Blick mit Umschalt und im freien Modus") {
    CameraControl c;
    c.set_shift(true);
    CHECK(c.look_mode());
    const float yaw = c.pose().yaw, pitch = c.pose().pitch;
    c.drag_rotate(10, 50);                    // Blicknicken -= 0.5, Blickgieren -= 0.1
    CHECK_NEAR(c.pose().look_pitch, 0.0, 0);  // von 0 aus geklemmt
    CHECK_NEAR(c.pose().look_yaw, -0.1, 1e-6);
    CHECK_EQ(c.pose().yaw, yaw);
    CHECK_EQ(c.pose().pitch, pitch);
    c.drag_rotate(0, -1000);
    CHECK_NEAR(c.pose().look_pitch, kPi, 1e-6);  // [0, pi]
    c.set_shift(false);
    CHECK(!c.look_mode());

    CameraControl f;
    f.edge_pan(0, 0, kTick);
    CHECK(f.free_mode());
    f.drag_rotate(0, -10);
    CHECK_NEAR(f.pose().look_pitch, 0.1, 1e-6);
    CHECK_NEAR(f.pose().pitch, 0.5, 0);
}

TEST("input: Kamera Voreinstellungen 1 bis 9") {
    const double offset[10] = {0, 3 * kPi / 4, kPi, 5 * kPi / 4, kPi / 2, kPi, 3 * kPi / 2, kPi / 4, 0, 7 * kPi / 4};
    for (int n = 1; n <= 9; ++n) CHECK_NEAR(preset_offset(n), offset[n], 1e-6);
    FakeWorld w;
    // Richtung (0, 1, 0): Grundwinkel acos(1) = 0
    w.directions = {{0, 1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}};
    w.count = 4;
    for (int n = 1; n <= 9; ++n) {
        CameraControl c;
        c.center_next_group(w);  // Gruppe 0
        c.take_jump();
        c.preset(n, w);
        CHECK(same_angle(c.pose().yaw, offset[n]));
        CHECK_NEAR(c.pose().pitch, n == 5 ? kPi / 2 : 0.5, 1e-6);
        CHECK(c.take_jump());
    }
    // Richtung (1, 0, 0): acos(0) = pi/2, negiert bei x > 0
    CameraControl c;
    c.center_next_group(w);
    c.center_next_group(w);  // Gruppe 1
    CHECK_EQ(c.group(), 1);
    c.preset(8, w);
    CHECK_NEAR(c.pose().yaw, -kPi / 2, 1e-6);  // ORIGINAL: gefaltet bleibt negativ
    c.preset(2, w);
    CHECK_NEAR(c.pose().yaw, kPi / 2, 1e-6);
    // Richtung (-1, 0, 0): +pi/2
    c.center_next_group(w);  // Gruppe 2
    c.preset(8, w);
    CHECK_NEAR(c.pose().yaw, kPi / 2, 1e-6);
    // Richtung (0, -1, 0): acos(-1) = pi
    c.center_next_group(w);  // Gruppe 3
    c.preset(8, w);
    CHECK_NEAR(c.pose().yaw, kPi, 1e-6);
    c.preset(9, w);  // pi + 7pi/4 > 2pi: gefaltet
    CHECK(same_angle(c.pose().yaw, kPi + 7 * kPi / 4));
    CHECK(c.pose().yaw >= 0.0f && c.pose().yaw <= 2 * kPi);
}

TEST("input: Kamera Voreinstellung ohne Gruppe oder außerhalb 1..9") {
    FakeWorld w;
    CameraControl c;  // noch keine Gruppe: group_direction(-1) liefert nichts
    c.preset(1, w);
    CHECK_NEAR(c.pose().yaw, kPi, 0);
    CHECK(!c.take_jump());
    c.center_next_group(w);
    c.take_jump();
    c.drag_rotate(-400, 0);  // Gieren gefaltet in [0, 2pi]
    const float before = c.pose().yaw;
    c.preset(0, w);
    c.preset(10, w);
    CHECK_EQ(c.pose().yaw, before);
    CHECK_NEAR(c.pose().pitch, 0.5, 0);
    CHECK(!c.take_jump());
    // Länge 0: ABWEICHUNG, ohne Wirkung
    w.directions[0] = vec3{0, 0, 0};
    c.preset(1, w);
    CHECK_EQ(c.pose().yaw, before);
    CHECK(!std::isnan(c.pose().yaw));
}

TEST("input: Kamera Bildrandschwenk") {
    CameraControl c;
    FakeWorld w;
    c.tick(kTick, w);  // Augpunkt = Ziel + (0, 0, 32.5)
    const vec3 eye = c.pose().eye;
    c.edge_pan(0, 0, kTick);  // Bewegung 0: freier Modus, Ziel auf den Augpunkt, kein Schwenk
    CHECK(c.free_mode());
    CHECK_NEAR(c.pose().distance, 0.0, 0);
    CHECK_NEAR(c.pose().target.x, eye.x, 0);
    CHECK_NEAR(c.pose().target.z, eye.z, 0);
    c.tick(kTick, w);
    CHECK_EQ(w.last_flags & CameraFree, uint32_t{CameraFree});
    // Blickgieren 0: seitwärts entlang +x um dt * dx * 3, vorwärts entlang +y (Winkel pi/2) um dt * dy * -3
    const vec3 start = c.pose().target;
    c.edge_pan(10, 0, kTick);
    CHECK_NEAR(c.pose().target.x - start.x, kTick * 10 * 3, 1e-4);
    CHECK_NEAR(c.pose().target.y - start.y, 0.0, 1e-4);
    c.tick(kTick, w);
    const vec3 s2 = c.pose().target;
    c.edge_pan(0, 10, kTick);
    CHECK_NEAR(c.pose().target.x - s2.x, 0.0, 1e-4);
    CHECK_NEAR(c.pose().target.y - s2.y, kTick * 10 * -3, 1e-4);
    // Taktzeit gekappt auf 0.07 s
    c.tick(kTick, w);
    const vec3 s3 = c.pose().target;
    c.edge_pan(-10, 0, 1.0);
    CHECK_NEAR(c.pose().target.x - s3.x, 0.07 * -10 * 3, 1e-4);
    // Rad im freien Modus: Ziel z -= v, Abstand bleibt 0
    c.tick(kTick, w);
    const float z = c.pose().target.z;
    c.wheel(1);
    CHECK_NEAR(c.pose().target.z, z + 10.0, 1e-4);
    CHECK_NEAR(c.pose().distance, 0.0, 0);
    // Zoomstufe im freien Modus setzt den Abstand, Bit 0 bleibt
    c.zoom_out();
    CHECK_NEAR(c.pose().distance, 32.5, 0);
    CHECK(c.free_mode());
}

TEST("input: Kamera Leertaste beendet den freien Modus oder wechselt die Gruppe") {
    CameraControl c;
    FakeWorld w;
    c.edge_pan(1, 1, kTick);
    c.take_jump();
    c.center_next_group(w);  // L_47ae07
    CHECK(!c.free_mode());
    CHECK_NEAR(c.pose().distance, 7.5, 0);
    CHECK(c.take_jump());
    CHECK_EQ(c.group(), -1);  // kein Gruppenwechsel
    c.center_next_group(w);
    CHECK_EQ(c.group(), 0);
    c.center_next_group(w);
    CHECK_EQ(c.group(), 1);
    c.center_next_group(w);  // am Ende wieder die erste
    CHECK_EQ(c.group(), 0);
    CHECK(c.take_jump());
    CHECK_EQ(c.flags() & CameraGroupCreated, 0u);
    // ohne Gruppe: neue anlegen (L_47ae26)
    CameraControl d;
    FakeWorld none;
    none.count = 0;
    d.center_next_group(none);
    CHECK_EQ(d.group(), 0);
    CHECK_EQ(d.flags() & CameraGroupCreated, uint32_t{CameraGroupCreated});
    CHECK_EQ(d.groups_created(), 1);
}

TEST("input: Kamera merkt die Pose je Gruppe, Abstand gehört der Verwaltung") {
    CameraControl c;
    FakeWorld w;
    c.center_next_group(w);  // Gruppe 0
    c.drag_rotate(50, 20);
    const float yaw0 = c.pose().yaw, pitch0 = c.pose().pitch;
    c.zoom_out();
    c.center_next_group(w);  // Gruppe 1: neue Kamera (Anlage)
    CHECK_NEAR(c.pose().yaw, kPi, 0);
    CHECK_NEAR(c.pose().pitch, 0.5, 0);
    CHECK_NEAR(c.pose().distance, 50.0, 0);
    c.center_next_group(w);  // zurück zu Gruppe 0
    CHECK_EQ(c.pose().yaw, yaw0);
    CHECK_EQ(c.pose().pitch, pitch0);
    c.drop_group(1);
    c.center_next_group(w);  // Gruppe 1 ohne gemerkte Pose
    CHECK_NEAR(c.pose().yaw, kPi, 0);
}

TEST("input: Kamera tick ruft follow der Welt") {
    CameraControl c;
    FakeWorld w;
    c.dynamic_distance();
    c.tick(kTick, w);
    CHECK_EQ(w.follow_calls, 1);
    CHECK_EQ(w.last_flags, uint32_t{CameraDynamic});
    CHECK_EQ(w.last_group, -1);
    CHECK_NEAR(w.last_dt, kTick, 0);
    CHECK_NEAR(c.pose().eye.z, 50.0 + 32.5, 1e-4);
}

TEST("input: Kamera Interpolated<CameraPose> über zwei Ticks") {
    CameraControl c;
    FakeWorld w;
    Interpolated<CameraPose> view(c.pose());
    // Tick 1: Gieren von pi auf 2pi - 0.1 (dx = -(pi - 0.1) / 0.01 Zählimpulse, gerundet)
    c.drag_rotate(-304, 0);  // Gieren = pi + 3.04 = 6.1816 (unter 2pi)
    c.tick(kTick, w);
    c.publish(view, 1);
    const float y1 = c.pose().yaw;
    CHECK(y1 > 6.0f && y1 < 2 * kPi);
    // Tick 2: über 2pi hinaus, gefaltet auf kleinen Wert
    c.drag_rotate(-20, 0);  // + 0.2: 6.3816 -> 0.0984
    c.tick(kTick, w);
    c.publish(view, 2);
    const float y2 = c.pose().yaw;
    CHECK(y2 > 0.0f && y2 < 0.2f);
    // Zwischenbild: kürzester Weg über 0/2pi, kein Umweg über pi
    const CameraPose mid = view.at(DrawTime{2, 0.5f});
    CHECK(same_angle(mid.yaw, (static_cast<double>(y1) + y2 + 2 * kPi) / 2, 1e-4));
    CHECK(std::fabs(mid.yaw - kPi) > 2.5);
    // Abstand und Ziel linear: Tick 3 zoomt von 32.5 auf 50
    c.zoom_out();
    c.tick(kTick, w);
    c.publish(view, 3);
    CHECK_NEAR(view.at(DrawTime{3, 0.5f}).distance, (32.5 + 50.0) / 2, 1e-4);
    // Gieren über 0 ins Negative (ORIGINAL: negative Werte bleiben negativ): Umweg wäre fast 2pi
    CameraControl n;
    Interpolated<CameraPose> v2(n.pose());
    n.cut(CameraPose{});
    n.publish(v2, 1);
    CameraPose p;
    p.yaw = 0.05f;
    n.cut(p);
    n.publish(v2, 2);
    n.drag_rotate(10, 0);  // 0.05 - 0.1 = -0.05
    n.publish(v2, 3);
    CHECK_NEAR(n.pose().yaw, -0.05, 1e-6);
    CHECK_NEAR(v2.at(DrawTime{3, 0.5f}).yaw, 0.0, 1e-5);
}

TEST("input: Kamera Sprung ohne Überblendung") {
    CameraControl c;
    FakeWorld w;
    Interpolated<CameraPose> view(c.pose());
    c.center_next_group(w);  // Gruppenwechsel ist ein Sprung
    c.tick(kTick, w);
    c.publish(view, 1);
    CHECK_EQ(view.at(DrawTime{1, 0.5f}).yaw, c.pose().yaw);
    c.drag_rotate(100, 0);
    c.tick(kTick, w);
    c.publish(view, 2);  // normaler Tick: überblendet
    CHECK(view.at(DrawTime{2, 0.5f}).yaw != c.pose().yaw);
    c.preset(7, w);  // Voreinstellung: Sprung
    c.tick(kTick, w);
    c.publish(view, 3);
    const CameraPose at = view.at(DrawTime{3, 0.5f});
    CHECK_EQ(at.yaw, c.pose().yaw);
    CHECK_EQ(at.pitch, c.pose().pitch);
    CHECK(!c.take_jump());  // publish hat die Meldung verbraucht
    // Skriptschnitt
    CameraPose p = c.pose();
    p.target = vec3{1, 2, 3};
    c.cut(p);
    c.publish(view, 4);
    CHECK_EQ(view.at(DrawTime{4, 0.25f}).target.x, 1.0f);
    // Zoomstufe ist kein Sprung
    c.publish(view, 5);
    c.zoom_in();
    c.publish(view, 6);
    CHECK(view.at(DrawTime{6, 0.5f}).distance != c.pose().distance);
}

TEST("input: Kamerakonstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.f32(0x55c764), CameraControl::kClassLow);
    CHECK_EQ(exe.f32(0x55c760), CameraControl::kClassHigh);
    CHECK_EQ(exe.f32(0x55c31c), CameraControl::kRadiansPerCount);
    CHECK_EQ(exe.f32(0x55c778), CameraControl::kPanForward);
    CHECK_EQ(exe.f32(0x55c340), CameraControl::kPanSide);
    CHECK_EQ(static_cast<double>(exe.f32(0x55c77c)), CameraControl::kPanMaxSeconds);
    CHECK_EQ(exe.f32(0x55c3a8), -1.0f);  // Vorzeichen des Grundwinkels
    // Versätze der Voreinstellungen (Sprungtabelle 0x47bad8)
    const uint32_t addr[10] = {0, 0x55c774, 0x55c338, 0x55c770, 0x55c3c0, 0x55c338, 0x55c76c, 0x55c5b0, 0, 0x55c768};
    for (int n = 1; n <= 9; ++n) {
        if (addr[n] == 0)
            CHECK_EQ(preset_offset(n), 0.0f);
        else
            CHECK_EQ(exe.f32(addr[n]), preset_offset(n));
    }
    // Faltung: Grenze 2pi als float, Teiler als double
    CHECK_EQ(exe.f32(0x55c47c), 6.28318548f);
    const auto d = exe.bytes(0x55c500, 8);
    REQUIRE(d.size() == 8);
    double two_pi = 0;
    std::memcpy(&two_pi, d.data(), 8);
    CHECK_EQ(two_pi, 6.2831854820251465);
    // Abstände der Zoomstufen: Direktwerte der drei mov [reg+0x38], imm32 in set_value_by_class_47a730
    CHECK_EQ(exe.f32(0x47a730 + 0x14), zoom_distance(3));
    CHECK_EQ(exe.f32(0x47a730 + 0x20), zoom_distance(2));
    CHECK_EQ(exe.f32(0x47a730 + 0x2c), zoom_distance(1));
}
