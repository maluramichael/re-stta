// Tests der Zwischenbilder (core/interp.h, Entscheidung architektur.md 4).
#include "test.h"

#include "core/interp.h"

using restta::DrawTime;
using restta::Interpolated;
using restta::vec3;

TEST("core: Interpolated überblendet zwischen den letzten beiden Ticks") {
    Interpolated<float> x(0.0f);
    x.store(1, 10.0f);
    CHECK_EQ(x.at(DrawTime{1, 0.0f}), 0.0f);
    CHECK_EQ(x.at(DrawTime{1, 0.5f}), 5.0f);
    CHECK_EQ(x.at(DrawTime{1, 1.0f}), 10.0f);
    x.store(2, 12.0f);
    x.store(2, 20.0f);  // mehrmals im selben Tick: der letzte Wert gilt, "vorher" bleibt der Wert von Tick 1
    CHECK_EQ(x.previous(), 10.0f);
    CHECK_EQ(x.at(DrawTime{2, 0.5f}), 15.0f);
}

TEST("core: Interpolated ohne Speichern im letzten Tick zeichnet den aktuellen Wert") {
    Interpolated<vec3> p(vec3{0, 0, 0});
    p.store(1, vec3{2, 4, 6});
    // Tick 2 und 3 ohne store (Welt pausiert): kein Hin- und Herspringen mit alpha.
    const vec3 a = p.at(DrawTime{3, 0.25f});
    CHECK_EQ(a.x, 2.0f);
    CHECK_EQ(a.z, 6.0f);
    p.store(4, vec3{4, 4, 6});
    CHECK_EQ(p.at(DrawTime{4, 0.5f}).x, 3.0f);  // vorher ist der zuletzt gespeicherte Wert, nicht der von Tick 3
}

TEST("core: Interpolated reset springt ohne Überblendung") {
    Interpolated<float> x(0.0f);
    x.store(5, 100.0f);
    x.reset(-1.0f);
    CHECK_EQ(x.at(DrawTime{5, 0.5f}), -1.0f);
    CHECK_EQ(x.at(DrawTime{6, 0.5f}), -1.0f);
}

TEST("core: interpolate_angle nimmt den kürzeren Weg") {
    constexpr float kPi = 3.14159265f;
    CHECK_NEAR(restta::interpolate_angle(0.1f, 0.3f, 0.5f), 0.2, 1e-6);
    // von knapp unter +pi nach knapp über -pi: über pi hinweg, nicht über 0
    CHECK_NEAR(restta::interpolate_angle(kPi - 0.1f, -kPi + 0.1f, 0.5f), kPi, 1e-5);
}
