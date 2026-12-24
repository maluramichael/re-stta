// Kamerasteuerung im Einsatz: Eingabe zu Sollwerten der Kamera (docs/engine/eingabe.md 3.10, Arbeitspaket E6;
// architektur.md 12: input definiert CameraPose und CameraWorld, world setzt sie um).
//
// Ersatz für die Kameraverwaltung "CameraState" (Nachrichtenfunktion fn_47aba0 0x47aba0, Eintrag 0xcf) und die
// Nachrichten 0x613 bis 0x61c der Kamera (fn_47b420 0x47b420, Eintrag 0xd0). Was die Kamera je Tick aus der Welt
// macht (Folgen, Schwerpunkt, dynamischer Abstand, Augpunkt, Kartengrenzen, Boden; camera_update_47bfa0), gehört der
// Welt und läuft über CameraWorld::follow.
//
// Zwischenbilder (Entscheidung 13.2, architektur.md 3): CameraControl rechnet nur im Tick. Der Besitzer übergibt die
// Pose am Ende des Ticks mit publish() an ein Interpolated<CameraPose>; Sprünge (Voreinstellung, Gruppenwechsel,
// Skriptschnitt) gehen dort über reset statt store und werden nie überblendet.
#pragma once

#include <cstdint>
#include <vector>

#include "core/interp.h"
#include "core/math.h"

namespace restta::input {

// Was die Welt zum Zeichnen braucht. Felder wie das Kameraobjekt (Eintrag 0xd0) und die Verwaltung.
struct CameraPose {
    vec3 target{50.0f, 50.0f, 50.0f};  // Zielpunkt +0x10..+0x18 (Anlage: 50, 50, 50, fn_47b420 L_47b4a7)
    vec3 eye{50.0f, 50.0f, 50.0f};     // Augpunkt +0x28..+0x30 (orbit_pos_47c790, von der Welt in follow gesetzt)
    float yaw = kPi;                   // Orbit-Gieren +0x1c (Anlage: pi)
    float pitch = 0.5f;                // Orbit-Nicken +0x20 (Anlage: 0.5), [0, pi/2]
    float look_pitch = 0.0f;           // Blicknicken +0x44, [0, pi]
    float look_yaw = 0.0f;             // Blickgieren +0x4c
    float distance = 32.5f;  // Abstand der Verwaltung +0x38 (Anlage 32.5, fn_47aba0 L_47ac8a), 0 im freien Modus
};

// Überblendung für Interpolated<CameraPose>: Winkel über interpolate_angle (kürzester Weg), Punkte und Abstand linear.
CameraPose interpolate(const CameraPose& a, const CameraPose& b, float t);

// Schalter der Verwaltung (Feld +0x00 von "CameraState"). Namen nach Wirkung, wo sie belegt ist, sonst nach Bit.
enum CameraFlag : uint32_t {
    CameraFree = 0x1,           // freie Kamera (Bildrandschwenk), beendet durch Leertaste; Deutung vermutet
    CameraFlag02 = 0x2,         // von 0x635 gesetzt/gelöscht, Bedeutung offen
    CameraDynamic = 0x4,        // dynamischer Abstand (Ziffernblock-Enter, 0x62d)
    CameraLook = 0x8,           // Umschalt gehalten: Ziehen dreht den Blick statt des Orbits (0x630)
    CameraFlag10 = 0x10,        // Nicken aus der Gruppe (camera_pitch_from_list_47c3f0); 0x632 schaltet, Drehen löscht
    CameraFlag20 = 0x20,        // ohne Gruppenbildung im Takt (0x636), Bedeutung offen
    CameraGroupCreated = 0x80,  // Leertaste hat ohne vorhandene Gruppe eine neue angelegt (L_47ae26)
};

// Von der Welt bereitgestellt (Umsetzung Welle 4; Schnittstelle noch nicht von der Welt bestätigt).
class CameraWorld {
public:
    virtual ~CameraWorld() = default;
    // Leertaste ohne freien Modus (0x62c, L_47ae26): Gruppen neu bilden (list_collect_flag23_47a860,
    // cluster_groups_47a930) und die Gruppe nach current liefern, nach der letzten wieder die erste; gibt es keine,
    // eine neue anlegen und created setzen. current < 0: noch keine Gruppe gewählt.
    virtual int next_group(int current, bool& created) = 0;
    // Mittlere Richtung der Mitglieder der Gruppe (list_avg_vec3_47bb20, normiert); false ohne Mitglieder.
    virtual bool group_direction(int group, vec3& out) const = 0;
    // Je Tick: Takt der Verwaltung (Nachricht 8: Gruppen bilden ohne CameraFlag20, Liste altern) und Fortschreiben der
    // Kamera (0x615, camera_update_47bfa0): Schwerpunkt, dynamischer Abstand (setzt pose.distance), Augpunkt,
    // Blickwinkel aus dem Orbit ohne CameraFree und CameraLook (orbit_target_offset_47bd50, orbit_pitch_47bda0),
    // Kartengrenzen, Boden. dt = Taktzeit der Spiel-Uhr.
    virtual void follow(CameraPose& pose, uint32_t flags, int group, double dt) = 0;

protected:
    CameraWorld() = default;
    CameraWorld(const CameraWorld&) = default;
    CameraWorld& operator=(const CameraWorld&) = default;
    CameraWorld(CameraWorld&&) = default;
    CameraWorld& operator=(CameraWorld&&) = default;
};

class CameraControl {
public:
    // Grenzen und Stufen (fn_47aba0, value_class_47a6f0, set_value_by_class_47a730).
    static constexpr float kMinDistance = 15.0f;      // 0x41700000
    static constexpr float kMaxDistance = 50.0f;      // 0x42480000
    static constexpr float kMidDistance = 32.5f;      // 0x42020000
    static constexpr float kClassLow = 23.75f;        // 0x55c764
    static constexpr float kClassHigh = 41.25f;       // 0x55c760
    static constexpr float kFreeExitDistance = 7.5f;  // 0x40f00000 (L_47ae07)
    static constexpr int kWheelStep = 10;             // send_626_by_sign_47ece0
    static constexpr float kRadiansPerCount = 0.01f;  // 0x55c31c
    static constexpr float kPanForward = -3.0f;       // 0x55c778
    static constexpr float kPanSide = 3.0f;           // 0x55c340
    static constexpr double kPanMaxSeconds = 0.07f;   // 0x55c77c (float 0.07)

    CameraControl() = default;

    // Mausrad (send_626_by_sign_47ece0 -> 0x626): nur das Vorzeichen zählt, vom Benutzer weg -10, zu ihm hin +10.
    void wheel(int notches);
    // Beide Maustasten (input_flags_dispatch_47ec40 -> 0x626(dy)).
    void drag_zoom(int dy);
    // Rechte Maustaste (0x627): Orbit (0x617) oder mit CameraFree/CameraLook Blick (0x618).
    void drag_rotate(int dx, int dy);
    // Bildrand (0x62a): freier Modus, Ziel auf den Augpunkt, Abstand 0, dann Schwenk (0x61b). dt = Taktzeit.
    void edge_pan(int dx, int dy, double dt);
    // Leertaste (0x62c): freien Modus beenden oder zur nächsten Gruppe wechseln. Meldet einen Sprung.
    void center_next_group(CameraWorld& world);
    // Ziffernblock-Enter (0x62d).
    void dynamic_distance();
    // Ziffernblock - (0x62e): Zoomstufe weiter weg, bis 3; Ziffernblock + (0x62f): näher, bis 1.
    void zoom_out();
    void zoom_in();
    // Umschalt (0x630, jeden Takt).
    void set_shift(bool held);
    // Ziffernblock 1 bis 9 (0x631 -> 0x61c). Meldet einen Sprung, wenn die Gruppe eine Richtung hat.
    void preset(int n, const CameraWorld& world);
    // Skriptschnitt (Kamerafahrten der Missionsskripte): Pose setzen, Sprung.
    void cut(const CameraPose& pose);
    // Pose ohne Sprung setzen (Skriptfahrt nach dem ersten Schritt, Zwischenbilder bleiben; Ergänzung der Integration
    // Welle 7, additiv).
    void set_pose(const CameraPose& pose) { pose_ = pose; }

    // Fortschreiben am Ende des Eingabe-Teils eines Ticks (CameraWorld::follow).
    void tick(double dt, CameraWorld& world);

    // Übergabe an die Zwischenbilder am Ende des Ticks: nach einem Sprung reset, sonst store(tick, pose).
    void publish(Interpolated<CameraPose>& out, uint64_t tick);
    // true, wenn seit dem letzten Aufruf ein Sprung war; setzt die Meldung zurück (für Besitzer ohne publish).
    bool take_jump();

    const CameraPose& pose() const { return pose_; }
    uint32_t flags() const { return flags_; }
    bool free_mode() const { return (flags_ & CameraFree) != 0; }
    bool dynamic() const { return (flags_ & CameraDynamic) != 0; }
    bool look_mode() const { return (flags_ & CameraLook) != 0; }
    int group() const { return group_; }
    int groups_created() const { return groups_created_; }  // Zähler +0x30 der Verwaltung

    // Eine Gruppe ist aufgelöst: ihre gemerkte Pose verwerfen.
    void drop_group(int group);

private:
    void change_distance(int v);  // 0x626
    void sync_look();             // orbit_target_offset_47bd50 ohne Augpunkt-Teil

    CameraPose pose_;
    uint32_t flags_ = 0;
    int group_ = -1;
    int groups_created_ = 0;
    bool jump_ = false;
    // Gemerkte Posen der nicht gewählten Gruppen (im Original je Gruppe ein Kameraobjekt, Eintrag 0xd0).
    struct Saved {
        int group{};
        CameraPose pose;
    };
    std::vector<Saved> saved_;
};

// Gieren auf einen Umlauf falten wie float_range_wrap_47bce0 0x47bce0: unter 0 fmod mit -2pi (0x55c508), über 2pi
// (float 0x55c47c) fmod mit 2pi (0x55c500). ORIGINAL: Negative Winkel bleiben negativ (Ergebnis in (-2pi, 2pi]).
float wrap_angle(float a);
// Zoomstufe aus dem Abstand (value_class_47a6f0): unter 23.75 (auch NaN) 1, über 41.25 3, sonst 2.
int zoom_class(float distance);
// Abstand einer Zoomstufe (set_value_by_class_47a730): 1 = 15, 2 = 32.5, 3 = 50; andere ändern nichts (Rückgabe -1).
float zoom_distance(int cls);
// Versatz der Voreinstellung n = 1..9 zum Grundwinkel (fn_47b420 L_47b6e3, Sprungtabelle 0x47bad8).
float preset_offset(int n);

}  // namespace restta::input
