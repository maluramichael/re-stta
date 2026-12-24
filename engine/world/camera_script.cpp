// Skriptfahrten der Kamera (world/camera.h, GameCamera::begin_script bis step_script; Paket w7-hud-ton).
//
// Belegt am Original (Nvidia-Stand, Nachbau src/re/game/text_4f.cpp und Disassembly):
// - camera_control_setup_4f18b0(Lage von, Drehung von, Lage nach, Drehung nach, Dauer): Lage = Augpunkt der Kamera
//   (3 float), Drehung = Quaternion x, y, z, w (4 float); fehlt "nach", gilt "von". Setzt Bit 2 (Fahrt) und löscht
//   Bit 1 im Zustand 0x5b859c, Zeit 0x5b85fc = 0, Dauer 0x5b8600, dann camera_control_flag1_set_4f19e0.
// - camera_control_flag1_set_4f19e0: Bit 0 (Skript führt), Eingabe gesperrt (set_input_locked_52cfe0(0)), Richtung
//   0x5b85ec = normiert(nach - von), Länge 0x5b85f8; Bit 3 (fährt) nur bei Länge > 0 und Dauer > 0 (Vergleich gegen
//   0x55c324 = 0). Die Kamera 0x5b7f18 bekommt sofort Lage und Drehung "von" (memcpy der 7 Wörter nach +0x18).
// - camera_control_update_4f1c20 (je Bild, nur bei Bit 0; Aufrufer z.B. C1M1A 0x4e6bfb): mit Bit 3 Zeit += Bildzeit,
//   Anteil v = 1 - (Dauer - Zeit) / Dauer, auf [0, 1] begrenzt (0x55c324, 0x55c30c); Drehung = quat_nlerp_53cde0(von,
//   nach, v) (nach negiert bei Skalarprodukt < 0, Summe normiert), Lage = von + Richtung · Länge · v; beides in die
//   Kamera. Danach, auch ohne Bit 3: Zeit >= Dauer: Bit 3 löschen, mit Bit 6 (0x40) Nachricht 0x931 an das Skript,
//   ohne Bit 7 (0x80) camera_control_end_4f1bc0.
// - camera_control_end_4f1bc0: Nachrichten 0x636 und 0x640 an die Kameraverwaltung, Eingabe frei
//   (set_input_locked_52cfe0(1)), Bit 0 löschen.
// Die Bits 6 und 7 setzt das Skript vor dem Aufruf (C1M1A c1m1a_begin_mission_4e7ab0 und L_4e72f7: 0xc0, also melden
// und halten; C1M7 0x4d3460: 0x80; C1M7 0x4d1380: 0).
//
// Abbildung auf die Engine:
// - ScriptHost::camera_move liefert Ziel und Augpunkt statt der Quaternionen. Die Drehung wird aus der Blickrichtung
//   (Ziel - Augpunkt) ohne Rollen wieder aufgebaut: q = Rz(Blickgieren) · Rx(Blicknicken) wie camera_apply_view_47be00
//   (world/camera.cpp). Die drei Halte von C1M1A (0x57a980 bis 0x57a9a0) haben kein Rollen (Test), dort ist die
//   Fahrt damit genau die des Originals.
// - ScriptHost kennt die Bits 6 und 7 nicht. Gewählt (vom Paket gesetzt, Bestätigung offen): melden und halten wie
//   C1M1A (0xc0). step_script meldet das Ende (true), danach hält die Kamera die letzte Pose, bis end_script kommt;
//   script_active() bleibt so lange true (die Integration hält solange die Eingabe gesperrt).
// - ABWEICHUNG: Im Original schickt camera_control_update_4f1c20 bei gehaltener Kamera (Bit 7) in jedem Bild erneut
//   0x931, weil Zeit >= Dauer weiter gilt (C1M1A schreibt dann je Bild "Camera Control End (3)"). Hier meldet
//   step_script das Ende genau einmal (eingefrorene Zusage in world/camera.h).
// - ORIGINAL: Eine Fahrt ohne Weg (Augpunkt von = nach) oder ohne Dauer fährt nicht (Bit 3 fehlt): Die Kamera steht auf
//   "von". Mit Dauer > 0 endet sie nie von selbst (Zeit bleibt 0), nur über end_script (C1M7 0x4d1380 und C1M1D
//   0x4ebe00 halten so die Kamera); mit Dauer <= 0 endet sie im ersten Schritt. Tests in
//   tests/world/test_camera_script.cpp.
// - Die Pose: eye = Augpunkt, target = Augpunkt + Blick · Zielabstand (linear zwischen den Abständen von und nach),
//   look_yaw und look_pitch aus der Drehung; yaw, pitch und distance (Orbit der Kameraverwaltung) bleiben unverändert,
//   damit follow nach dem Ende dort weitermacht.
#include "world/camera.h"

#include "core/log.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace restta::world {

namespace {

constexpr float kNoLength = 0.0f;  // 0x55c324 (g_volume_min)

// Quaternion zu Rz(gieren) · Rx(nicken) (euler_xyz_to_quat_53d170 mit y = 0).
vec4 rotation_from_angles(float look_yaw, float look_pitch) {
    const float cz = std::cos(look_yaw * 0.5f), sz = std::sin(look_yaw * 0.5f);
    const float cx = std::cos(look_pitch * 0.5f), sx = std::sin(look_pitch * 0.5f);
    return {cz * sx, sz * sx, sz * cx, cz * cx};
}

// Blickwinkel einer Blickrichtung (Umkehrung von camera_basis in world/camera.cpp: Blick = (-sin g · sin n,
// cos g · sin n, -cos n)). Ohne waagerechten Anteil bleibt fallback_yaw.
void angles_from_forward(vec3 f, float fallback_yaw, float& look_yaw, float& look_pitch) {
    const float flat = std::sqrt(f.x * f.x + f.y * f.y);
    look_pitch = std::atan2(flat, -f.z);
    look_yaw = flat > 1e-6f ? std::atan2(-f.x, f.y) : fallback_yaw;
}

vec3 rotate_vec(vec4 q, vec3 v) {
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}

// quat_nlerp_53cde0: t auf [0, 1], b negiert bei a · b < 0, a + (b - a) · t, auf Länge 1 (0x5ad054) gebracht.
vec4 nlerp(vec4 a, vec4 b, float t) {
    if (!(t >= 0.0f))
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0f) b = -b;
    vec4 r = a + (b - a) * t;
    const float len = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    if (len > 0.0f) r = r / len;
    // vec4_negate_if_leading_below (0x53cfb0) ändert nur das Vorzeichen, nicht die Drehung.
    return r;
}

std::string vtext(vec3 v) {
    char b[96];
    std::snprintf(b, sizeof b, "%.2f,%.2f,%.2f", static_cast<double>(v.x), static_cast<double>(v.y),
                  static_cast<double>(v.z));
    return b;
}

}  // namespace

void GameCamera::begin_script(ScriptCameraPoint from, ScriptCameraPoint to, float seconds) {
    const vec3 target_from = from.target, eye_from = from.eye;
    const vec3 target_to = to.target, eye_to = to.eye;
    script_debug_register();
    ScriptRide& s = script_;
    const uint64_t rides = s.rides, ends = s.ends, aborts = s.aborts;
    s = ScriptRide{};
    s.rides = rides + 1;
    s.ends = ends;
    s.aborts = aborts;
    s.active = true;
    s.target_from = target_from;
    s.eye_from = eye_from;
    s.target_to = target_to;
    s.eye_to = eye_to;
    s.seconds = seconds;
    s.elapsed = 0.0f;

    // Drehungen aus den Blickrichtungen (ohne Rollen); Zielabstände für die Pose.
    const vec3 f0 = target_from - eye_from, f1 = target_to - eye_to;
    s.target_distance_from = length(f0);
    s.target_distance_to = length(f1);
    float yaw0 = 0.0f, pitch0 = 0.0f, yaw1 = 0.0f, pitch1 = 0.0f;
    if (s.target_distance_from > 0.0f) angles_from_forward(f0 / s.target_distance_from, 0.0f, yaw0, pitch0);
    if (s.target_distance_to > 0.0f)
        angles_from_forward(f1 / s.target_distance_to, yaw0, yaw1, pitch1);
    else {
        yaw1 = yaw0;
        pitch1 = pitch0;
    }
    s.rotation_from = rotation_from_angles(yaw0, pitch0);
    s.rotation_to = rotation_from_angles(yaw1, pitch1);

    // camera_control_flag1_set_4f19e0: Richtung, Länge, Bit 3.
    const vec3 d = eye_to - eye_from;
    const float len = length(d);
    s.length = len;
    s.direction = len > 0.0f ? d / len : vec3{};
    s.moving = len > kNoLength && seconds > kNoLength;

    // Sofort die Pose "von" (memcpy nach Kamera +0x18).
    s.pose.eye = eye_from;
    s.pose.look_yaw = yaw0;
    s.pose.look_pitch = pitch0;
    s.pose.target = target_from;
    s.progress = 0.0f;
    log::info("Kamera: Skriptfahrt %.1f s von %s nach %s%s", static_cast<double>(seconds), vtext(eye_from).c_str(),
              vtext(eye_to).c_str(), s.moving ? "" : " (ohne Weg oder Dauer: Kamera steht)");
}

void GameCamera::end_script() {
    script_debug_register();
    ScriptRide& s = script_;
    if (!s.active) return;
    // camera_control_end_4f1bc0: Bit 0 löschen; eine laufende Fahrt bricht ab (ohne Ende-Meldung).
    if (!s.done) ++s.aborts;
    s.active = false;
    s.moving = false;
    log::info("Kamera: Skriptfahrt beendet (%s)", s.done ? "nach dem Ende" : "abgebrochen");
}

bool GameCamera::script_active() const {
    script_debug_register();
    return script_.active;
}

bool GameCamera::step_script(input::CameraPose& pose, double dt) {
    script_debug_register();
    ScriptRide& s = script_;
    if (!s.active) return false;
    ++s.steps;
    if (s.moving) {
        // camera_control_update_4f1c20: Zeit als float fortschreiben, Anteil, Drehung und Lage.
        s.elapsed = static_cast<float>(static_cast<double>(s.elapsed) + dt);
        float v = 1.0f - (s.seconds - s.elapsed) / s.seconds;
        if (!(v >= 0.0f))
            v = 0.0f;
        else if (v > 1.0f)
            v = 1.0f;
        s.progress = v;
        const vec4 q = nlerp(s.rotation_from, s.rotation_to, v);
        s.pose.eye = s.eye_from + s.direction * (s.length * v);
        const vec3 forward = rotate_vec(q, vec3{0.0f, 0.0f, -1.0f});
        const vec3 right = rotate_vec(q, vec3{1.0f, 0.0f, 0.0f});
        float yaw = std::atan2(right.y, right.x), pitch = 0.0f;
        angles_from_forward(forward, yaw, yaw, pitch);
        s.pose.look_yaw = yaw;
        s.pose.look_pitch = pitch;
        const float dist = s.target_distance_from + (s.target_distance_to - s.target_distance_from) * v;
        s.pose.target = s.pose.eye + forward * dist;
    }
    pose.eye = s.pose.eye;
    pose.target = s.pose.target;
    pose.look_yaw = s.pose.look_yaw;
    pose.look_pitch = s.pose.look_pitch;
    if (s.done) return false;
    if (s.elapsed >= s.seconds) {
        // Ende: Bit 3 löschen, 0x931 an das Skript (Bit 6); die Kamera hält (Bit 7, Kopf).
        s.moving = false;
        s.done = true;
        ++s.ends;
        log::info("Kamera: Skriptfahrt am Ende (%.2f s), Kamera hält bis zur Freigabe", static_cast<double>(s.elapsed));
        return true;
    }
    return false;
}

void GameCamera::hold_script(vec3 target, vec3 eye) {
    ScriptRide& s = script_;
    if (!s.active) {
        begin_script({target, eye}, {target, eye}, 1.0f);
        return;
    }
    s.target_from = s.target_to = target;
    s.eye_from = s.eye_to = eye;
    s.pose.target = target;
    s.pose.eye = eye;
    const vec3 f = target - eye;
    const float dist = length(f);
    if (dist > 0.0f) angles_from_forward(f / dist, s.pose.look_yaw, s.pose.look_yaw, s.pose.look_pitch);
    s.target_distance_from = s.target_distance_to = dist;
    s.length = 0.0f;
    s.direction = vec3{};
    s.moving = false;
    s.done = false;
}

void GameCamera::script_debug_register() const {
    if (script_debug_tried_) return;
    debug::Registry* r = debug::active();
    if (!r) return;
    script_debug_tried_ = true;
    const ScriptRide* s = &script_;
    script_debug_ = debug::Registration(
        *r, r->add("camera",
                   "camera: Skriptfahrt der Kamera (fahrt, t, dauer, ziel, auge, blick, eingabe gesperrt, Zähler)",
                   [s](const debug::Args&, debug::Output& out) {
                       const char* state = !s->active ? "aus" : s->done ? "hält" : s->moving ? "fährt" : "steht";
                       out.print("fahrt: %s", state);
                       out.print("t: %.3f", static_cast<double>(s->elapsed));
                       out.print("dauer: %.3f", static_cast<double>(s->seconds));
                       out.print("anteil: %.3f", static_cast<double>(s->progress));
                       out.line("auge_von: " + vtext(s->eye_from));
                       out.line("auge_nach: " + vtext(s->eye_to));
                       out.line("ziel_von: " + vtext(s->target_from));
                       out.line("ziel_nach: " + vtext(s->target_to));
                       out.line("auge: " + vtext(s->pose.eye));
                       out.line("ziel: " + vtext(s->pose.target));
                       out.print("blick: gieren %.3f nicken %.3f", static_cast<double>(s->pose.look_yaw),
                                 static_cast<double>(s->pose.look_pitch));
                       // Die Integration sperrt die Eingabe genau, solange script_active() gilt (Kopf).
                       out.print("eingabe_gesperrt: %s", s->active ? "ja" : "nein");
                       out.print("fahrten: %llu, enden: %llu, abbrüche: %llu, schritte: %llu",
                                 static_cast<unsigned long long>(s->rides), static_cast<unsigned long long>(s->ends),
                                 static_cast<unsigned long long>(s->aborts), static_cast<unsigned long long>(s->steps));
                       return debug::Outcome::done();
                   }));
}

}  // namespace restta::world
