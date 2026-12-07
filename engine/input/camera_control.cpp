// Kamerasteuerung (Belege: fn_47aba0 0x47aba0 "CameraState", fn_47b420 0x47b420 Kamera, Nvidia-Stand; eingabe.md 3.10).
// Gleitkomma: Das Original rechnet auf dem x87 und speichert nach jedem Schritt als float; hier in double mit float
// nach jedem gespeicherten Feld (gleiche Konstanten als float wie in der Exe).
#include "input/camera_control.h"

#include <cmath>
#include <cstddef>

namespace restta::input {

namespace {

constexpr float kHalfPi = 1.57079637f;          // 0x55c3c0 (0x3fc90fdb)
constexpr float kPiF = 3.14159274f;             // 0x55c338 (0x40490fdb)
constexpr float kTwoPiF = 6.28318548f;          // 0x55c47c (0x40c90fdb)
constexpr double kTwoPiD = 6.2831854820251465;  // 0x55c500, 0x55c508 (negativ)

// clamp_float_47b3f0: unter lo (auch NaN) wird lo, über hi wird hi.
float clamp_like_original(float v, float lo, float hi) {
    if (!(v >= lo)) return lo;
    if (v > hi) return hi;
    return v;
}

}  // namespace

CameraPose interpolate(const CameraPose& a, const CameraPose& b, float t) {
    CameraPose r;
    r.target = restta::interpolate(a.target, b.target, t);
    r.eye = restta::interpolate(a.eye, b.eye, t);
    r.yaw = restta::interpolate_angle(a.yaw, b.yaw, t);
    r.pitch = restta::interpolate_angle(a.pitch, b.pitch, t);
    r.look_pitch = restta::interpolate_angle(a.look_pitch, b.look_pitch, t);
    r.look_yaw = restta::interpolate_angle(a.look_yaw, b.look_yaw, t);
    r.distance = restta::interpolate(a.distance, b.distance, t);
    return r;
}

float wrap_angle(float a) {
    // _CIfmod über 0x54e29a mit dem Winkel in ST(1) und dem Teiler in ST(0): fmod(Winkel, Teiler), Vorzeichen des
    // Winkels bleibt (CRT-Regel von fmod).
    if (a < 0.0f) a = static_cast<float>(std::fmod(static_cast<double>(a), -kTwoPiD));
    if (a > kTwoPiF) a = static_cast<float>(std::fmod(static_cast<double>(a), kTwoPiD));
    return a;
}

int zoom_class(float distance) {
    if (!(distance >= CameraControl::kClassLow)) return 1;
    return distance > CameraControl::kClassHigh ? 3 : 2;
}

float zoom_distance(int cls) {
    switch (cls) {
        case 1:
            return CameraControl::kMinDistance;
        case 2:
            return CameraControl::kMidDistance;
        case 3:
            return CameraControl::kMaxDistance;
        default:
            return -1.0f;
    }
}

float preset_offset(int n) {
    switch (n) {
        case 1:
            return 2.35619450f;  // 0x55c774, 3pi/4
        case 2:
            return kPiF;  // 0x55c338
        case 3:
            return 3.92699099f;  // 0x55c770, 5pi/4
        case 4:
            return kHalfPi;  // 0x55c3c0
        case 5:
            return kPiF;  // 0x55c338 (mit Nicken pi/2)
        case 6:
            return 4.71238899f;  // 0x55c76c, 3pi/2
        case 7:
            return 0.785398185f;  // 0x55c5b0, pi/4
        case 8:
            return 0.0f;  // L_47b7dc: ohne Addition
        case 9:
            return 5.49778748f;  // 0x55c768, 7pi/4
        default:
            return 0.0f;
    }
}

// 0x626: im freien Modus 0x616 an die Kamera (Ziel z -= v), sonst Abstand += v, geklemmt, Bit 2 aus (L_47acfd).
void CameraControl::change_distance(int v) {
    if (flags_ & CameraFree) {
        pose_.target.z = static_cast<float>(static_cast<double>(pose_.target.z) - v);
        return;
    }
    const float d = static_cast<float>(static_cast<double>(pose_.distance) + v);
    pose_.distance = clamp_like_original(d, kMinDistance, kMaxDistance);
    flags_ &= ~static_cast<uint32_t>(CameraDynamic);
}

void CameraControl::wheel(int notches) {
    // ORIGINAL: send_626_by_sign_47ece0 sendet je Bild nur das Vorzeichen (Rad z > 0: -10, z < 0: +10), mehrere
    // Rasten in einem Takt zählen wie eine.
    if (notches > 0)
        change_distance(-kWheelStep);
    else if (notches < 0)
        change_distance(kWheelStep);
}

void CameraControl::drag_zoom(int dy) {
    change_distance(dy);
}

// orbit_target_offset_47bd50: ohne Bit 0 und 3 der Verwaltung folgt der Blick dem Orbit (+0x44 = pi/2 - Nicken,
// +0x48 = 0, +0x4c = Gieren + pi, ohne Faltung). Den Feinschliff mit dem Augpunkt (orbit_pitch_47bda0, nur für die
// aktuelle Kamera) rechnet die Welt in follow, die camera_update_47bfa0 im selben Tick nachbildet.
void CameraControl::sync_look() {
    if (flags_ & (CameraFree | CameraLook)) return;
    pose_.look_pitch = static_cast<float>(static_cast<double>(kHalfPi) - pose_.pitch);
    pose_.look_yaw = static_cast<float>(static_cast<double>(pose_.yaw) + kPiF);
}

void CameraControl::drag_rotate(int dx, int dy) {
    const double rx = static_cast<double>(static_cast<float>(dx)) * kRadiansPerCount;
    const double ry = static_cast<double>(dy) * kRadiansPerCount;
    if (flags_ & (CameraFree | CameraLook)) {
        // 0x618 (L_47b5a3): Blicknicken -= dy * 0.01 in [0, pi], Blickgieren -= dx * 0.01, gefaltet.
        pose_.look_pitch = clamp_like_original(static_cast<float>(pose_.look_pitch - ry), 0.0f, kPiF);
        pose_.look_yaw = wrap_angle(static_cast<float>(pose_.look_yaw - rx));
    } else {
        // 0x617 (L_47b53b): Nicken += dy * 0.01 in [0, pi/2], Gieren -= dx * 0.01, gefaltet, Blick nachführen.
        pose_.pitch = clamp_like_original(static_cast<float>(pose_.pitch + ry), 0.0f, kHalfPi);
        pose_.yaw = wrap_angle(static_cast<float>(pose_.yaw - rx));
        sync_look();
    }
    flags_ &= ~static_cast<uint32_t>(CameraFlag10);  // L_47ad6d, L_47af18
}

void CameraControl::edge_pan(int dx, int dy, double dt) {
    // dispatch_614_47a770: Bit 0 an, 0x614(1) an die Kamera (Ziel = Augpunkt, L_47b4e9), Abstand 0.
    flags_ |= CameraFree;
    pose_.target = pose_.eye;
    pose_.distance = 0.0f;
    // 0x61b (L_47b629): Taktzeit gekappt (frame_seconds_capped 0x47bd30; das Original nimmt frame_seconds_avg, das
    // Mittel aus drei Bildern, hier die Taktzeit der Spiel-Uhr, bei festen Ticks dasselbe). NaN bleibt wie dort.
    const float t = static_cast<float>(dt > kPanMaxSeconds ? kPanMaxSeconds : dt);
    // vorwärts (move_by_angle_47bc50): um t * dy * -3 in Richtung Blickgieren + pi/2
    const float forward = static_cast<float>(static_cast<double>(t) * static_cast<float>(dy) * kPanForward);
    const double a1 = static_cast<float>(static_cast<double>(pose_.look_yaw) + kHalfPi);
    pose_.target.x = static_cast<float>(pose_.target.x + std::cos(a1) * forward);
    pose_.target.y = static_cast<float>(pose_.target.y + std::sin(a1) * forward);
    // seitwärts (move_by_angle_47bca0): um t * dx * 3 in Richtung Blickgieren
    const float side = static_cast<float>(static_cast<double>(t) * static_cast<float>(dx) * kPanSide);
    const double a2 = pose_.look_yaw;
    pose_.target.x = static_cast<float>(pose_.target.x + std::cos(a2) * side);
    pose_.target.y = static_cast<float>(pose_.target.y + std::sin(a2) * side);
}

void CameraControl::center_next_group(CameraWorld& world) {
    jump_ = true;
    if (flags_ & CameraFree) {
        // L_47ae07: Bit 0 aus, Abstand 7.5, 0x614(0) (ohne Wirkung, L_47b4e9 prüft a).
        flags_ &= ~static_cast<uint32_t>(CameraFree);
        pose_.distance = kFreeExitDistance;
        return;
    }
    bool created = false;
    const int next = world.next_group(group_, created);
    if (created) {  // L_47ae26: neue Gruppe mit eigener Kamera, Zähler +0x30, Bit 0x80
        flags_ |= CameraGroupCreated;
        ++groups_created_;
    }
    if (next == group_) return;
    // list_filter_copy_47a5f0 macht die Kamera der Gruppe zur aktuellen. Jede Gruppe hat im Original ihr eigenes
    // Kameraobjekt; hier wird die Pose je Gruppe gemerkt. Der Abstand gehört der Verwaltung und bleibt.
    if (group_ >= 0) {
        bool stored = false;
        for (Saved& s : saved_) {
            if (s.group == group_) {
                s.pose = pose_;
                stored = true;
            }
        }
        if (!stored) saved_.push_back({group_, pose_});
    }
    const float distance = pose_.distance;
    bool found = false;
    for (const Saved& s : saved_) {
        if (s.group == next) {
            pose_ = s.pose;
            found = true;
        }
    }
    // Neue Kamera (Anlage wie fn_47b420 L_47b4a7); vor der ersten Gruppe bleibt die bisherige Pose.
    if (!found && group_ >= 0) pose_ = CameraPose{};
    pose_.distance = distance;
    group_ = next;
}

void CameraControl::dynamic_distance() {
    flags_ |= CameraDynamic;
}  // L_47aeaf

void CameraControl::zoom_out() {  // L_47aeba
    int c = zoom_class(pose_.distance);
    if (c != 3) ++c;
    pose_.distance = zoom_distance(c);
    flags_ &= ~static_cast<uint32_t>(CameraDynamic);
}

void CameraControl::zoom_in() {  // L_47aecb
    int c = zoom_class(pose_.distance);
    if (c != 1) --c;
    pose_.distance = zoom_distance(c);
    flags_ &= ~static_cast<uint32_t>(CameraDynamic);
}

void CameraControl::set_shift(bool held) {  // L_47aeef
    if (held)
        flags_ |= CameraLook;
    else
        flags_ &= ~static_cast<uint32_t>(CameraLook);
    flags_ &= ~static_cast<uint32_t>(CameraFlag10);
}

void CameraControl::preset(int n, const CameraWorld& world) {
    flags_ &= ~static_cast<uint32_t>(CameraFlag10);  // L_47af10/L_47af18, nach der Nachricht in jedem Fall
    vec3 v;
    if (!world.group_direction(group_, v)) return;  // list_avg_vec3_47bb20 liefert 0: keine Wirkung
    // L_47b67a: Grundwinkel = acos(y / Länge), negiert bei x > 0 (Befehle d9 44 24 1c / d8 7c 24 78 in der Exe:
    // Zähler ist die zweite Komponente, Vorzeichen aus der ersten).
    const float len = static_cast<float>(
        std::sqrt(static_cast<double>(v.x) * v.x + static_cast<double>(v.y) * v.y + static_cast<double>(v.z) * v.z));
    // ABWEICHUNG: Länge 0 (Richtungen heben sich auf) teilt im Original durch 0 und setzt NaN als Gieren; hier ohne
    // Wirkung wie ohne Gruppe. Das Verhältnis wird auf [-1, 1] begrenzt (Rundung, sonst NaN aus acos).
    if (!(len > 0.0f)) return;
    double r = static_cast<double>(v.y) / len;
    if (r > 1.0) r = 1.0;
    if (r < -1.0) r = -1.0;
    double base = std::acos(r);
    if (v.x > 0.0f) base *= -1.0;  // 0x55c3a8 = -1.0
    if (n < 1 || n > 9) {
        pose_.yaw = wrap_angle(pose_.yaw);  // L_47b7f7: Grundwinkel verworfen, nur gefaltet
        return;
    }
    pose_.yaw = wrap_angle(static_cast<float>(base + preset_offset(n)));
    pose_.pitch = n == 5 ? kHalfPi : 0.5f;  // L_47b776: Draufsicht
    jump_ = true;
}

void CameraControl::cut(const CameraPose& pose) {
    pose_ = pose;
    jump_ = true;
}

void CameraControl::tick(double dt, CameraWorld& world) {
    world.follow(pose_, flags_, group_, dt);
}

bool CameraControl::take_jump() {
    const bool j = jump_;
    jump_ = false;
    return j;
}

void CameraControl::publish(Interpolated<CameraPose>& out, uint64_t tick) {
    if (take_jump())
        out.reset(pose_);
    else
        out.store(tick, pose_);
}

void CameraControl::drop_group(int group) {
    for (size_t i = 0; i < saved_.size(); ++i) {
        if (saved_[i].group == group) {
            saved_.erase(saved_.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

}  // namespace restta::input
