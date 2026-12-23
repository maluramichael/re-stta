// Abspieler der Skriptsequenzen (mission/sequence_player.h, Pakete w8-sequenzen und w9-sequenzen): Klasse 0x1f des
// Originals.
//
// Belege (Nvidia-Stand):
// - Anlegen: table_instance_new_1f_51ba50 (Daten aus scripted_sequence_load_51ad50, zwei Argumente b, c für die
//   Klassen der Sequenz, z.B. der erste Darsteller bei SSC1M6SS3/SS4).
// - Nachrichtenfunktion ss_sequence_message_51bbc0 (Klasse 0x1f, angemeldet in tables_register_all_51aa30):
//   1: Zustand leeren, Rate 1.0 (field30_exchangef_51cbf0), Zeitgeber je Bild, dann zwei sofortige Schritte (Nachricht
//      8, erst nur Lagen, dann mit Befehlen), danach Zeit wieder 0 und vorige Zeit -1.0; Log "SS: [%s] Starting!".
//   8: Zeit += frame_seconds_get * Rate (+0xc += 0x533f00 * +0x30), v = Zeit / Länge in s (+0x2c der Daten, Length mal
//      1/4800 0x55c95c); je Komponente ohne Bit 8 ss_sequence_update_51be70(vorige v, v); vorige v = v; ist Zeit >=
//      Länge: mit Schleifenbit (+0x20 & 2, Befehl 9) entries_reset_51ba80 und Zeit 0 ("Looped!"), sonst 0xc13 an den
//      Besitzer (Ende), 0xc13 an jedes angelegte Objekt, Nachricht 2 an sich ("Killed!").
//   2: Abbau; Komponenten mit Kamerabit geben die Eingabe frei (send_926_4f0cd0(1)).
//   0xc16: Pause an/aus (Bit 0 in +8).
// - Schritt je Komponente ss_sequence_update_51be70: Lage aus den Lageschlüsseln (keyframe_find_fraction_51c3f0,
//   curve_eval_51c5a0, world::sse_position_at), Drehung zur Zielkomponente (Bit 0x10, quat_look_at_51c880) oder aus
//   den Drehschlüsseln; Bit 1: Kamera übernimmt Lage und Drehung; Bit 2: das gebundene dynamische Objekt; Bit 4: 0xc15
//   an die gebundene Einheit. Befehlsschlüssel im Fenster (vorige, jetzige] (keyframe_index_range_51c4e0), je Schlüssel
//   einmal (Bit 0 in +4): 0 Log, 1 Kamera an/aus (löscht Bits 1, 2, 4), 3 an ein Objekt der Welt binden, 7 Objekt
//   einer Klasse anlegen, 8 Befehl an ein Objekt (0xc14), 9 Schleife an/aus.
//
// Abbildung auf die Engine (Entscheidung 13.27, 13.28):
// - Objekte der Klassen (mission/sequence_class_table.h) mit Modell legt Hooks::spawn als Einheiten an (Name als
//   Label, wie set_name_field_148_542720), vorhandene Einheiten gleichen Labels werden wie list_28_find_by_name_542750
//   wieder genommen (ret_out findet das Boot von ret_in). Befehl 3 bindet die Komponente an die Einheit mit dem Label.
// - Nachrichten an die Mission: 0x915 DropshipLanded, 0x917 RetrievalBoatLanded, sonst SequenceMessage.
// - Was die Klassen beim Anlegen und am Ende tun (Türen, Colonel Owen, Statisten, gebundene Darsteller, Meldungen,
//   Tanker, Marschbefehl), steht als Daten in der Klassentabelle; hier nur die Ausführung. Der Einsturz mit Trümmern
//   liegt in mission/sequence_collapse.cpp, weil er die Sequenz überdauert.
// - Kamera nur mit kSequenceCamera; am Ende und bei SequenceStop immer camera(nullopt). Der Destruktor ruft keinen
//   Einhänger (Kopf von sequence_player.h).
// - Darsteller aus SequenceStart (unit, other) an die Komponenten "Trooper01"/"Troop01" bzw. "Trooper02"/"Troop02"
//   (vom Paket w8 festgelegt) und an die Komponenten, die eine Klasse beim Anlegen nennt.
#include "mission/sequence_player.h"

#include "core/files.h"
#include "core/log.h"
#include "data/scan.h"
#include "mission/commands.h"
#include "mission/sequence_class_table.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>

namespace restta::mission {

namespace units = game::units;
using game::EventKind;
using game::GameEvent;

namespace {

constexpr float kHalfPi = 1.57079632679f;
constexpr float kDegrees = 0.0174532924f;  // 0x55c368
// Zähler der Befehle (Auftrag +serial), die der Abspieler selbst erteilt: eigener Bereich, damit sie sich nicht mit
// denen der Engine (ab 1) decken.
constexpr uint32_t kSequenceOrderSerial = 0x80000000u;
// Abstand in Einheiten der Datei für das Ende der Zeit. ABWEICHUNG: Das Original summiert float-Sekunden und kann
// dadurch ein Bild später enden; hier endet eine Sequenz nach genau ceil(Length / Einheiten je Tick) Ticks.
constexpr double kTimeEpsilon = 1e-6;
constexpr size_t kNoComponent = static_cast<size_t>(-1);
constexpr size_t kMaxExtras = 20;  // C2M3Terran hält höchstens 20 Statisten (0x503800 Fall 9)
// Marken der Skripte zum Binden an eine laufende Sequenz (c1m4.h, c1m5.h: "c1m4_sse_attach" ...).
constexpr std::string_view kAttachSuffix = "_sse_attach";
constexpr std::string_view kDetachSuffix = "_sse_detach";
constexpr std::string_view kLaunchSignal = "launch_v";  // wie scripts::kSignalLaunch (c1m1a.h)

struct Quat {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};

Quat normalized(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n <= 0.0f) return {};
    return {q.x / n, q.y / n, q.z / n, q.w / n};
}

Quat slerp(Quat a, Quat b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.0f) {
        b = {-b.x, -b.y, -b.z, -b.w};
        d = -d;
    }
    if (d > 0.9995f)
        return normalized({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
    const float th = std::acos(d), s = std::sin(th);
    const float wa = std::sin((1.0f - t) * th) / s, wb = std::sin(t * th) / s;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}

vec3 rotate(Quat q, vec3 v) {
    const vec3 u{q.x, q.y, q.z};
    const vec3 t = cross(u, v) * 2.0f;
    return v + t * q.w + cross(u, t);
}

// Drehung eines Schlüssels: zweites Quaternion (0x51be70 kopiert +0x18 bei lo == hi), x, y, z beim Lesen negiert
// (0x51ad50, FCHS auf +0x18, +0x1c, +0x20).
Quat key_rotation(const world::SseRotationKey& k) {
    return normalized({-k.values[4], -k.values[5], -k.values[6], k.values[7]});
}

// Drehung zur Zeit t wie die Lage (erster Schlüssel mit Zeit > t). ABWEICHUNG: slerp der Schlüssel statt squad
// (quat_squad_obj_51c6b0); die Engine nutzt daraus nur das Gieren.
Quat rotation_at(const world::SseComponent& c, int32_t t) {
    const auto& r = c.rotations;
    if (r.size() == 1) return key_rotation(r.front());
    size_t i = 0;
    while (i < r.size() && !(t < static_cast<int32_t>(r[i].time))) ++i;
    if (i == 0) return key_rotation(r.front());
    if (i == r.size()) return key_rotation(r.back());
    const int32_t t0 = static_cast<int32_t>(r[i - 1].time), t1 = static_cast<int32_t>(r[i].time);
    const float u = static_cast<float>(static_cast<double>(t - t0) / static_cast<double>(t1 - t0));
    return slerp(key_rotation(r[i - 1]), key_rotation(r[i]), u);
}

// Gieren für Unit::yaw (vermutet): Modellachse x nach der Drehung, abzüglich der Vierteldrehung, die
// game::units::unit_model_to_world (rotate_z(yaw + pi/2)) wieder aufschlägt. Nicken und Rollen gehen verloren.
float yaw_of(Quat q) {
    const vec3 x = rotate(q, vec3{1.0f, 0.0f, 0.0f});
    return std::atan2(x.y, x.x) - kHalfPi;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> out;
    std::string_view in = s;
    std::string w;
    while (data::scan_word(in, w)) out.push_back(w);
    return out;
}

std::string first_word(const std::string& s) {
    const std::vector<std::string> w = words(s);
    return w.empty() ? std::string{} : w.front();
}

// "true" bzw. "on" (0x5643d8, 0x588458); alles andere schaltet aus.
bool is_on(const std::string& s) {
    return files::iequals(s, "true") || files::iequals(s, "on");
}

// Kamera eines CameraLock (0x514780 Nachricht 8 mit Euler 0x53d170): Auge = Modell + Versatz, Blick aus Gieren
// atan2 der Richtung zum Modell plus erstem Winkel, Nicken sin(Richtung z) plus drittem Winkel.
// ORIGINAL: sin statt asin; der Blick liegt darum etwas über dem Modell. Der zweite Winkel (Rollen) fehlt.
CameraLook lock_look(vec3 model, vec3 offset, float yaw_add, float pitch_add) {
    const vec3 eye = model + offset;
    const float distance = length(offset);
    const vec3 d = distance > 0.0f ? offset * (-1.0f / distance) : vec3{};
    const float yaw = std::atan2(d.y, d.x) + yaw_add;
    const float pitch = std::sin(d.z) + pitch_add;
    const vec3 view{std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)};
    return CameraLook{eye + view * std::max(distance, 1.0f), eye};
}

std::string_view kind_name(units::UnitKind kind) {
    switch (kind) {
        case units::UnitKind::Soldier:
            return "soldat";
        case units::UnitKind::Bug:
            return "bug";
        case units::UnitKind::Vehicle:
            return "fahrzeug";
        case units::UnitKind::Structure:
            return "struktur";
        case units::UnitKind::Object:
            return "objekt";
    }
    return "?";
}

// Zustandsname der Sequenz ("running running", "communicating normal", "Salute") auf die Animationen der Engine.
// ABWEICHUNG: Das Original kennt Zustand und Animation getrennt (state_name_index_427880, anim_name_index_427990).
units::UnitAnim anim_of(const std::string& state) {
    if (files::iequals(state, "running") || files::iequals(state, "run")) return units::UnitAnim::Run;
    if (files::iequals(state, "walking") || files::iequals(state, "walk")) return units::UnitAnim::Walk;
    if (files::iequals(state, "idle") || files::iequals(state, "normal") || files::iequals(state, "stationary"))
        return units::UnitAnim::Idle;
    return units::UnitAnim::Special;
}

}  // namespace

struct SequencePlayer::Impl {
    struct Comp {
        bool camera = false;                   // Bit 1: Kamera
        units::UnitId bound = units::kNoUnit;  // Bit 2 bzw. 4: gebundenes Objekt oder Darsteller
        bool actor = false;                    // bound ist ein Darsteller (Einheit, die nicht nur das Modell ist)
        vec3 pos;
        bool has_pos = false;
        Quat rot;
        bool has_rot = false;
        bool lock_ground = false;             // LockZToTerrain
        std::optional<units::UnitAnim> anim;  // Animation, die der Darsteller hier behält
        uint64_t anim_since = 0;
        std::vector<bool> done;  // je Befehlsschlüssel: schon ausgeführt (Bit 0 in +4)
    };
    struct Extra {
        units::UnitId unit = units::kNoUnit;
        size_t comp = kNoComponent;
    };
    struct Object {
        const SequenceClassEntry* cls = nullptr;  // nullptr: Klasse in der Engine unbekannt
        std::string cls_name;
        std::string name;                     // Name aus Befehl 7 (Ziel von Befehl 8)
        size_t comp = 0;                      // Komponente, in der Befehl 7 stand
        units::UnitId unit = units::kNoUnit;  // Modell
        bool destroy = true;                  // Modell am Ende entfernen (NotDestroy setzt false)
        bool alive = true;
        bool camera_lock = false;
        vec3 lock_offset;
        float lock_yaw = 0.0f;                  // erster Winkel von CameraLock (rad)
        float lock_pitch = 0.0f;                // dritter Winkel
        units::UnitId placed = units::kNoUnit;  // mit SpawnAt angelegt, bleibt nach der Sequenz
        std::vector<Extra> extras;              // Statisten und weitere Modelle, verschwinden mit dem Objekt
        bool has_saved = false;                 // Lage des ersten Darstellers beim Anlegen (RestoreTerranPos)
        vec3 saved_pos;
        float saved_yaw = 0.0f;
    };
    struct Actor {
        units::UnitId id = units::kNoUnit;
        bool had_scripted = false;
        size_t comp = 0;
    };
    struct Seq {
        int32_t id = 0;
        std::string path;
        int32_t flags = 0;
        world::SseFile file;
        double time = 0.0;  // Einheiten der Datei
        int32_t prev = 0;   // vorige Zeit in Einheiten (Beginn: -Length wie v = -1.0)
        double rate = 1.0;
        bool loop = false;
        bool camera_driving = false;
        std::array<units::UnitId, 2> args{units::kNoUnit, units::kNoUnit};  // SequenceStart unit, other
        vec3 origin;  // SequenceStart pos, added to every key position (obj_inner_set_1c_51cb70, 0x51be70)
        std::vector<Comp> comps;
        std::vector<Object> objects;
        std::vector<Actor> actors;
        std::vector<units::UnitId> hidden;  // von dieser Sequenz verborgen, am Ende wieder sichtbar
        bool fresh = true;                  // in diesem Tick angelegt: Zeit läuft ab dem nächsten Tick
        bool dead = false;                  // beendet, wird am Ende des Ticks entfernt
        bool camera() const { return (flags & game::kSequenceCamera) != 0; }
    };

    units::UnitList& units;
    game::EventQueue& events;
    Loader loader;
    Hooks hooks;
    uint64_t cursor = 0;
    double dt = 0.0;  // Dauer des laufenden Ticks (Geschwindigkeit der Darsteller)
    debug::Registration reg;
    std::vector<std::unique_ptr<Seq>> seqs;
    std::set<std::string> logged;
    SequenceCollapses collapses;
    uint32_t order_serial = kSequenceOrderSerial;

    Impl(units::UnitList& u, game::EventQueue& e, Loader l, Hooks h)
        : units(u), events(e), loader(std::move(l)), hooks(std::move(h)), cursor(e.next_seq()) {}

    // Logzeile je Inhalt einmal (unbekannte Klassen, Befehle, Namen).
    void once(const std::string& key, const std::string& line) {
        if (logged.insert(key).second) log::info("%s", line.c_str());
    }

    // Art, Licht und Lage einer Einheit für "sequences". Licht: Objekte zeichnet das Original mit der Weltfarbe des
    // Levels, Soldaten und Bugs mit der Bodenfarbe (game/units/unit_draw.h); die Farbe selbst liefert hooks.light.
    std::string describe(const units::Unit& u) const {
        const std::string_view kind = kind_name(u.kind);
        const bool ground = u.kind == units::UnitKind::Soldier || u.kind == units::UnitKind::Bug;
        char text[160];
        std::snprintf(text, sizeof text, " art=%.*s licht=%s", static_cast<int>(kind.size()), kind.data(),
                      ground ? "boden" : (u.kind == units::UnitKind::Object ? "welt" : "karte"));
        std::string out = text;
        if (const auto c = hooks.light ? hooks.light(u.id) : std::nullopt) {
            std::snprintf(text, sizeof text, " farbe=%.0f,%.0f,%.0f", c->x, c->y, c->z);
            out += text;
        }
        std::snprintf(text, sizeof text, " lage=(%.1f, %.1f, %.1f)", u.position.x, u.position.y, u.position.z);
        return out + text;
    }

    void push_ended(int32_t id, const std::string& path) {
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = id;
        e.text = path;
        events.push(std::move(e));
    }

    void push_message(int32_t message, int32_t b, units::UnitId unit, vec3 pos, std::string text) {
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = message;
        e.b = b;
        e.unit = unit;
        e.pos = pos;
        e.text = std::move(text);
        events.push(std::move(e));
    }

    void camera(Seq& s, std::optional<CameraLook> look) const {
        if (!s.camera()) return;
        s.camera_driving = look.has_value();
        if (hooks.camera) hooks.camera(look);
    }

    vec3 object_position(const Seq& s, const Object& o) const {
        if (const units::Unit* u = units.find(o.unit)) return u->position;
        return s.comps[o.comp].pos;
    }

    size_t component(const Seq& s, std::string_view name) const {
        for (size_t i = 0; i < s.file.components.size(); ++i)
            if (files::iequals(s.file.components[i].name, name)) return i;
        return kNoComponent;
    }

    // ---------------------------------------------------------------- Darsteller

    // Einheit an eine Komponente hängen (Eintrag +0x90, Bit 4): sie folgt ihr, solange die Sequenz läuft.
    bool bind_unit(Seq& s, size_t ci, units::UnitId id) {
        if (ci == kNoComponent || id == units::kNoUnit) return false;
        units::Unit* u = units.find(id);
        if (!u) return false;
        Comp& c = s.comps[ci];
        if (c.actor && c.bound == id) return true;
        if (c.actor) unbind_actor(s, ci);
        Actor a;
        a.id = id;
        a.comp = ci;
        a.had_scripted = u->has(units::UnitScripted);
        for (const Actor& o : s.actors)
            if (o.id == id) a.had_scripted = o.had_scripted;
        u->flags |= units::UnitScripted;
        s.actors.push_back(a);
        c.bound = id;
        c.actor = true;
        c.camera = false;
        c.anim.reset();
        return true;
    }

    // Darsteller von der Komponente lösen und, wenn er nirgends mehr hängt, freigeben.
    void unbind_actor(Seq& s, size_t ci) {
        Comp& c = s.comps[ci];
        if (!c.actor) return;
        const units::UnitId id = c.bound;
        c.bound = units::kNoUnit;
        c.actor = false;
        const bool animated = c.anim.has_value();
        c.anim.reset();
        bool had = true;
        for (const Actor& a : s.actors)
            if (a.id == id && a.comp == ci) had = a.had_scripted;
        std::erase_if(s.actors, [&](const Actor& a) { return a.id == id && a.comp == ci; });
        const bool still = std::any_of(s.actors.begin(), s.actors.end(), [id](const Actor& a) { return a.id == id; });
        if (units::Unit* u = units.find(id); u && !still) {
            if (!had) u->flags &= ~static_cast<uint32_t>(units::UnitScripted);
            u->velocity = {};
            if (animated && u->alive()) u->set_anim(units::UnitAnim::Idle, events.tick());
        }
    }

    void bind_default_actor(Seq& s, units::UnitId id, std::initializer_list<std::string_view> names) {
        if (id == units::kNoUnit) return;
        for (const std::string_view n : names)
            if (bind_unit(s, component(s, n), id)) return;
    }

    void release_actors(Seq& s) {
        for (const Actor& a : s.actors)
            if (units::Unit* u = units.find(a.id)) {
                if (!a.had_scripted) u->flags &= ~static_cast<uint32_t>(units::UnitScripted);
                u->velocity = {};
                if (s.comps[a.comp].anim && u->alive()) u->set_anim(units::UnitAnim::Idle, events.tick());
            }
        s.actors.clear();
        for (Comp& c : s.comps) {
            if (!c.actor) continue;
            c.bound = units::kNoUnit;
            c.actor = false;
            c.anim.reset();
        }
        for (const units::UnitId id : s.hidden)
            if (units::Unit* u = units.find(id)) u->flags &= ~static_cast<uint32_t>(units::UnitHidden);
        s.hidden.clear();
    }

    // ---------------------------------------------------------------- Anlegen und Ende

    void start(const GameEvent& e, double seconds) {
        auto r = loader ? loader(e.text) : Result<world::SseFile>(Error{"kein Lader"});
        if (!r) {
            log::warn("Sequenz %s (Kennung %d) nicht geladen: %s", e.text.c_str(), e.a, r.error().c_str());
            // ABWEICHUNG: Ohne Datei läuft im Original keine Sequenz (0x51ad50 liefert 0); hier endet sie sofort.
            if (!(e.b & game::kSequenceLoop)) push_ended(e.a, e.text);
            return;
        }
        auto s = std::make_unique<Seq>();
        s->id = e.a;
        s->path = e.text;
        s->flags = e.b;
        s->loop = (e.b & game::kSequenceLoop) != 0;
        s->args = {e.unit, e.other};
        s->origin = e.pos;
        s->file = r.take();
        s->comps.resize(s->file.components.size());
        for (size_t i = 0; i < s->comps.size(); ++i)
            s->comps[i].done.assign(s->file.components[i].commands.size(), false);
        log::info("Sequenz gestartet: %s (Kennung %d, Länge %.2f s%s)", s->path.c_str(), s->id, s->file.seconds(),
                  s->camera() ? ", Kamera" : "");  // "SS: [%s] Starting!" 0x58ac58
        bind_default_actor(*s, e.unit, {"Trooper01", "Troop01"});
        bind_default_actor(*s, e.other, {"Trooper02", "Troop02"});
        // Nachricht 1: zwei sofortige Schritte (erst nur Lagen, dann mit Befehlen bis zu einem Tick nach Beginn), damit
        // die Klassen beim Anlegen die Lagen aller Einträge kennen; danach Zeit 0, vorige -1.0.
        // Schon vor den Schritten in der Liste, damit entfernte Einheiten auch hier vergessen werden.
        seqs.push_back(std::move(s));
        Seq& q = *seqs.back();
        const int32_t length = static_cast<int32_t>(q.file.length);
        const int32_t now = clamp_time(q, seconds * q.rate * world::kSseTicksPerSecond);
        for (size_t i = 0; i < q.comps.size(); ++i) evaluate(q, i, now);
        step(q, -length, now);
        q.time = 0.0;
        q.prev = -length;
    }

    // Einheit aus allen Sequenzen lösen und entfernen.
    void remove_unit(units::UnitId id) {
        if (id == units::kNoUnit) return;
        for (auto& other : seqs) forget(*other, id);
        if (hooks.remove)
            hooks.remove(id);
        else
            units.remove(id);
    }

    void forget(Seq& s, units::UnitId id) {
        for (Comp& c : s.comps)
            if (c.bound == id) {
                c.bound = units::kNoUnit;
                c.actor = false;
                c.anim.reset();
            }
        std::erase_if(s.actors, [id](const Actor& a) { return a.id == id; });
        std::erase(s.hidden, id);
        for (units::UnitId& a : s.args)
            if (a == id) a = units::kNoUnit;
        for (Object& o : s.objects) {
            if (o.unit == id) o.unit = units::kNoUnit;
            if (o.placed == id) o.placed = units::kNoUnit;
            std::erase_if(o.extras, [id](const Extra& x) { return x.unit == id; });
        }
    }

    void remove_model(units::UnitId id, bool dropship) {
        if (id == units::kNoUnit) return;
        remove_unit(id);
        if (dropship) {
            // vermutet: In der Exe sendet kein Code 0x916 als Direktwert (nur Vergleiche in den Empfängern); der
            // Abspieler meldet DropshipDone, wenn er das Modell eines Landungsschiffs entfernt (Kopf des Headers).
            GameEvent e;
            e.kind = EventKind::DropshipDone;
            e.unit = id;
            events.push(std::move(e));
        }
    }

    void remove_extras(Object& o) {
        const std::vector<Extra> extras = std::move(o.extras);
        o.extras.clear();
        for (const Extra& x : extras) remove_unit(x.unit);
    }

    // Nachricht 2 an ein Objekt: Statisten weg, Modell frei, wenn die Klasse es so hält und NotDestroy nicht kam.
    void end_object(Seq& s, Object& o) {
        if (!o.alive) return;
        o.alive = false;
        if (o.camera_lock) {
            o.camera_lock = false;
            if (s.camera_driving) camera(s, std::nullopt);
        }
        remove_extras(o);
        if (o.cls && o.cls->remove_at_end && o.destroy && o.unit != units::kNoUnit) {
            const units::UnitId id = o.unit;
            o.unit = units::kNoUnit;
            remove_model(id, o.cls->dropship);
        }
    }

    // Ende (ended = true: SequenceEnded) oder Abbruch: Kamera frei, Objekte enden, Darsteller frei.
    // Die Schritte der Klassen am Ende laufen vor SequenceEnded, damit das Skript ihre Meldungen (z.B. 0x93d mit dem
    // neuen Soldaten) vor dem Ende der Sequenz liest. Im Original kommen sie aus Nachricht 2 der Objekte, die nach dem
    // 0xc13 an den Besitzer läuft.
    void finish(Seq& s, bool ended) {
        if (ended) {
            for (size_t i = 0; i < s.objects.size(); ++i) {
                Object& o = s.objects[i];
                if (!o.alive || !o.cls) continue;
                for (const SequenceStep& st : o.cls->end) run_step(s, o, st, true);
            }
            push_ended(s.id, s.path);                                             // 0xc13 an den Besitzer
            log::info("Sequenz zu Ende: %s (Kennung %d)", s.path.c_str(), s.id);  // "SS: [%s] Killed!" 0x58abec
        } else {
            log::info("Sequenz abgebrochen: %s (Kennung %d)", s.path.c_str(), s.id);
        }
        if (s.camera()) camera(s, std::nullopt);       // 13.28: immer frei
        for (Object& o : s.objects) end_object(s, o);  // 0xc13 an jedes Objekt, dort Nachricht 2
        release_actors(s);
    }

    // ---------------------------------------------------------------- Schritte der Klassen

    // Lage und Blick eines Eintrags; ohne Lageschlüssel der Nullvektor.
    float component_yaw(const Seq& s, size_t ci) const { return s.comps[ci].has_rot ? yaw_of(s.comps[ci].rot) : 0.0f; }

    units::UnitId spawn(const SpawnRequest& req, vec3 pos, float yaw, const std::string& what) {
        const units::UnitId id = hooks.spawn ? hooks.spawn(req) : units::kNoUnit;
        if (units::Unit* u = units.find(id))
            u->place(pos, yaw);  // genau auf den Eintrag (0xc15), nicht auf den Boden
        else
            once("spawn:" + what, "Sequenz: " + what + " nicht angelegt");
        return id;
    }

    // Statist: Einheit wie im Original (dispatch_113 für den Spieler), aber nicht wählbar und ohne Schaden, damit die
    // Fahrt keine Verluste erzeugt (ABWEICHUNG).
    void make_extra(units::UnitId id) {
        if (units::Unit* u = units.find(id))
            u->flags |= units::UnitNoSelect | units::UnitScripted | units::UnitInvulnerable;
    }

    void spawn_step(Seq& s, Object& o, const SequenceStep& st, size_t ci, bool end) {
        SpawnRequest req;
        req.side = (st.flags & kStepHuman) ? units::Side::Human : units::Side::Computer;
        req.position = s.comps[ci].pos;
        req.label = s.file.components[ci].name;
        if (st.type >= 0) req.type = static_cast<units::TypeId>(st.type);
        req.model = std::string(st.model);
        const bool door = st.type < 0 && !(st.flags & kStepExtra);
        if (door) req.flags = units::UnitNoSelect;
        if (st.flags & kStepTeam) req.flags = units::UnitStrikeTeam | units::UnitCameraGroup;
        // Gieren: Türen und Modelle aus den Drehschlüsseln, Soldaten mit Blick (0, -1, 0) wie fn_4f2740 (0xbf800000).
        const float yaw = st.type >= 0 ? -kHalfPi : component_yaw(s, ci);
        req.yaw = yaw;
        const units::UnitId id = spawn(req, s.comps[ci].pos, yaw, req.label);
        if (st.flags & kStepExtra) {
            make_extra(id);
            if (id != units::kNoUnit) o.extras.push_back({id, ci});
        }
        if (units::Unit* u = units.find(id); u && (st.flags & kStepOpen))
            u->set_anim(units::UnitAnim::Special, events.tick());  // 0x23b
        // Einheiten (Owen, Bugs) und Statisten hängen am Eintrag (+0x90, Bit 4), Türen stehen nur dort.
        if (!end && !door) bind_unit(s, ci, id);
        if (st.message) push_message(st.message, st.b, id, s.comps[ci].pos, std::string(o.cls->name));
    }

    void run_step(Seq& s, Object& o, const SequenceStep& st, bool end) {
        size_t ci = kNoComponent;
        if (st.component == "@")
            ci = o.comp;
        else if (!st.component.empty())
            ci = component(s, st.component);
        const bool needs = st.kind != SequenceStepKind::Message && st.kind != SequenceStepKind::Pause &&
                           st.kind != SequenceStepKind::TeamPoints && st.kind != SequenceStepKind::SpawnAt &&
                           st.kind != SequenceStepKind::Sound && st.kind != SequenceStepKind::Order;
        if (needs && ci == kNoComponent) {
            once("step:" + s.path + ":" + std::string(st.component),
                 "Sequenz " + s.path + ": Eintrag [" + std::string(st.component) + "] fehlt");
            return;
        }
        const units::UnitId arg = s.args[static_cast<size_t>(st.b == 1 ? 1 : 0)];
        switch (st.kind) {
            case SequenceStepKind::Message:
                push_message(st.message, st.b, end && ci == kNoComponent ? s.args[0] : units::kNoUnit,
                             ci != kNoComponent ? s.comps[ci].pos : vec3{}, std::string(o.cls->name));
                break;
            case SequenceStepKind::Spawn:
                spawn_step(s, o, st, ci, end);
                break;
            case SequenceStepKind::BindActor:
                if (bind_unit(s, ci, arg))
                    units.find(arg)->flags &= ~static_cast<uint32_t>(units::UnitHidden);  // 0x228 mit 1: sichtbar
                break;
            case SequenceStepKind::PlaceActor:
                if (units::Unit* u = units.find(arg)) u->place(s.comps[ci].pos, component_yaw(s, ci));
                break;
            case SequenceStepKind::BindNamed:
                if (const units::Unit* u = units.find_label(st.component)) bind_unit(s, ci, u->id);
                break;
            case SequenceStepKind::TeamPoints: {
                std::vector<std::pair<int, units::UnitId>> team;
                units.for_each([&](const units::Unit& u) {
                    const int place = strike_team_place(u);
                    if (u.alive() && u.has(units::UnitStrikeTeam) && place >= 0 && place < 21)
                        team.emplace_back(place, u.id);
                });
                for (const auto& [place, id] : team) {
                    char name[16];
                    std::snprintf(name, sizeof name, "Point%02d", place + 1);  // Zeiger ab 0x5894a0
                    bind_unit(s, component(s, name), id);
                }
                break;
            }
            case SequenceStepKind::Launch: {
                GameEvent e;
                e.kind = EventKind::ScriptSignal;
                e.text = std::string(kLaunchSignal);  // dispatch_133_497b60 mit "launch_v" 0x57513c
                e.pos = s.comps[ci].pos;
                events.push(std::move(e));
                break;
            }
            case SequenceStepKind::Pause:
                s.rate = 0.0;
                break;
            case SequenceStepKind::RemoveBound:
                if (s.comps[ci].actor) remove_unit(s.comps[ci].bound);
                break;
            case SequenceStepKind::SpawnAt: {
                SpawnRequest req;
                req.type = static_cast<units::TypeId>(st.type);
                req.side = units::Side::Computer;
                req.position = st.position;
                req.yaw = std::atan2(st.facing.y, st.facing.x);
                o.placed = spawn(req, st.position, req.yaw, std::string(o.cls->name) + " Typ");
                break;
            }
            case SequenceStepKind::Sound:
                if (hooks.play_effect) hooks.play_effect(st.sound, st.position);
                break;
            case SequenceStepKind::Order: {
                if (o.placed == units::kNoUnit) break;
                Command cmd;
                cmd.kind = CommandKind::Move;
                cmd.units = {o.placed};
                cmd.point = st.position;
                cmd.from_player = false;
                (void)apply_command(units, cmd, order_serial, &events);
                break;
            }
        }
    }

    // ---------------------------------------------------------------- Zeit

    int32_t clamp_time(const Seq& s, double t) const {
        const double l = static_cast<double>(s.file.length);
        if (t < 0.0) return 0;
        if (t + kTimeEpsilon >= l) return static_cast<int32_t>(s.file.length);
        return static_cast<int32_t>(std::floor(t + kTimeEpsilon));
    }

    void advance(Seq& s, double seconds) {
        s.time += seconds * s.rate * world::kSseTicksPerSecond;
        if (s.time < 0.0) s.time = 0.0;
        const int32_t now = clamp_time(s, s.time);
        step(s, s.prev, now);
        s.prev = now;
        if (s.time + kTimeEpsilon < static_cast<double>(s.file.length)) return;
        if (s.loop) {
            // ORIGINAL: entries_reset_51ba80 löscht die Ausführungsbits, die Zeit beginnt bei 0, die vorige Zeit bleibt
            // beim Ende ("Looped!  I need to do a bit more logic here ..." 0x58ac00): Befehle des ersten Ticks nach dem
            // Neubeginn fallen aus, weil das Fenster (Länge, jetzt] leer ist.
            for (Comp& c : s.comps) c.done.assign(c.done.size(), false);
            s.time = 0.0;
            log::info("Sequenz von vorn: %s (Kennung %d)", s.path.c_str(), s.id);
            return;
        }
        finish(s, true);
        s.dead = true;
    }

    // Lage und Drehung eines Eintrags zur Zeit now.
    const world::SseComponent* evaluate(Seq& s, size_t i, int32_t now) {
        const world::SseComponent& fc = s.file.components[i];
        Comp& c = s.comps[i];
        if (!fc.positions.empty()) {
            c.pos = s.origin + world::sse_position_at(fc, static_cast<double>(now));
            c.has_pos = true;
        }
        const world::SseComponent* target = fc.target.empty() ? nullptr : s.file.find(fc.target);
        if (target) {
            c.has_rot = false;  // Blick zur Zielkomponente (quat_look_at_51c880)
        } else if (!fc.rotations.empty()) {
            c.rot = rotation_at(fc, now);
            c.has_rot = true;
        }
        return target;
    }

    // Gebundene Einheit an den Eintrag setzen (0xc15). Darsteller blicken zum Ziel des Eintrags (Transporter an ihren
    // Lenkpunkt), sonst in die Richtung ihrer Bewegung (ABWEICHUNG: die Drehschlüssel der Figuren sind nicht gedeutet);
    // Modelle der Klassen drehen nach den Drehschlüsseln.
    void apply(Seq& s, size_t i, const world::SseComponent* target, int32_t now) {
        Comp& c = s.comps[i];
        if (c.bound == units::kNoUnit) return;
        units::Unit* u = units.find(c.bound);
        if (!u || (c.actor && !u->alive())) return;
        const uint64_t tick = events.tick();
        if (c.has_pos) {
            vec3 p = c.pos;
            if (c.lock_ground && hooks.ground)
                if (const auto z = hooks.ground(p.x, p.y)) p.z = *z;
            if (c.actor) {
                vec3 d = p - u->position;
                if (target) d = s.origin + world::sse_position_at(*target, static_cast<double>(now)) - p;
                if (d.x * d.x + d.y * d.y > 1e-4f) {
                    u->yaw = std::atan2(d.y, d.x);
                    u->draw_yaw.store(tick, units::Heading{u->yaw});
                }
                // Tempo der Lauf- und Gehbewegung zeichnet UnitDrawer aus der Geschwindigkeit.
                u->velocity = dt > 0.0 ? (p - u->position) * static_cast<float>(1.0 / dt) : vec3{};
            }
            u->position = p;
            u->draw_position.store(tick, p);
        }
        if (c.has_rot && !c.actor) {
            u->yaw = yaw_of(c.rot);
            u->draw_yaw.store(tick, units::Heading{u->yaw});
        }
        if (c.anim) {
            // Bewegung und Waffen setzen die Animation im selben Tick vorher; ihr Beginn bleibt erhalten.
            u->anim = *c.anim;
            u->anim_since_tick = c.anim_since;
        }
    }

    // Ein Schritt aller Komponenten: Lage, Drehung, Kamera, gebundene Einheiten, fällige Befehle.
    void step(Seq& s, int32_t prev, int32_t now) {
        for (size_t i = 0; i < s.comps.size(); ++i) {
            const world::SseComponent& fc = s.file.components[i];
            Comp& c = s.comps[i];
            const world::SseComponent* target = evaluate(s, i, now);
            if (c.camera && s.camera()) {
                CameraLook look;
                look.eye = c.pos;
                look.target =
                    target ? s.origin + world::sse_position_at(*target, static_cast<double>(now))
                           : c.pos + (c.has_rot ? rotate(c.rot, vec3{0.0f, 0.0f, -1.0f}) : vec3{0.0f, 1.0f, 0.0f});
                camera(s, look);
            }
            apply(s, i, target, now);
            for (size_t k = 0; k < fc.commands.size(); ++k) {
                const int32_t kt = static_cast<int32_t>(fc.commands[k].time);
                if (kt > now) break;
                if (kt <= prev || c.done[k]) continue;
                c.done[k] = true;
                for (const world::SseCommand& cmd : fc.commands[k].commands) execute(s, i, cmd);
            }
        }
        // CameraLock (dropship_on_message_512180 Nachricht 8 mit +0x90): Kamera = Lage des Modells + Versatz.
        for (const Object& o : s.objects) {
            if (!o.alive || !o.camera_lock || !s.camera()) continue;
            camera(s, lock_look(object_position(s, o), o.lock_offset, o.lock_yaw, o.lock_pitch));
        }
    }

    // ---------------------------------------------------------------- Befehle der Datei (0x51be70)

    void execute(Seq& s, size_t ci, const world::SseCommand& cmd) {
        const auto arg = [&](size_t i) -> const std::string& {
            static const std::string empty;
            return i < cmd.args.size() ? cmd.args[i] : empty;
        };
        Comp& c = s.comps[ci];
        switch (cmd.op) {
            case 1: {  // SSCOMMAND_BINDCAMERA (0x58ae1c): löscht Bits 1, 2, 4, setzt 1 bei Wert 1
                const bool on = std::atoi(arg(0).c_str()) == 1;
                if (!c.actor) c.bound = units::kNoUnit;
                const bool was = c.camera;
                c.camera = on;
                if (was && !on && s.camera_driving) camera(s, std::nullopt);  // send_926_4f0cd0(1), 0x640
                break;
            }
            case 3: {  // SSCOMMAND_BINDDOBJ (0x58ade0)
                const units::UnitId id = find_model(s, arg(0));
                if (id == units::kNoUnit) {
                    once("bind:" + arg(0),
                         "Sequenz " + s.path + ": Objekt [" + arg(0) + "] nicht gefunden");  // 0x58adb0
                    break;
                }
                c.camera = false;
                if (!c.actor) c.bound = id;
                break;
            }
            case 7:  // SSCOMMAND_CREATETASK (0x58ad34)
                create_object(s, ci, arg(0), arg(1));
                break;
            case 8: {  // SSCOMMAND_SENDMESSAGE (0x58acd4): 0xc14 an das Objekt mit dem Namen
                Object* o = find_object(s, arg(0));
                if (!o) {
                    once("task:" + s.path + ":" + arg(0),
                         "Sequenz " + s.path + ": Objekt [" + arg(0) + "] nicht angelegt");
                    break;
                }
                if (!o->cls) break;  // Klasse unbekannt (beim Anlegen gemeldet)
                const SequenceCommandEntry* e = find_sequence_command(*o->cls, arg(1));
                if (!e) {
                    // Wert -1 (pair_table_lookup_51ca20): im Original ohne Wirkung.
                    once("cmd:" + o->cls_name + ":" + arg(1),
                         "Sequenz: Befehl " + arg(1) + " ist in " + o->cls_name + " nicht bekannt (ohne Wirkung)");
                    break;
                }
                command(s, ci, *o, *e, arg(1), arg(2));
                break;
            }
            case 9:  // SSCOMMAND_LOOP (0x58ac78)
                s.loop = std::atoi(arg(0).c_str()) == 1;
                break;
            default:
                once("op:" + std::to_string(cmd.op), "Sequenz: Befehl " + std::to_string(cmd.op) + " ohne Wirkung");
                break;
        }
    }

    Object* find_object(Seq& s, const std::string& name) {
        for (Object& o : s.objects)
            if (o.alive && files::iequals(o.name, name)) return &o;
        return nullptr;
    }

    // Objekt der Welt mit dem Namen (list_28_find_by_name_542750): zuerst die Modelle dieser Sequenz, dann alle
    // Einheiten mit dem Label.
    units::UnitId find_model(Seq& s, const std::string& name) {
        for (const Object& o : s.objects)
            if (o.unit != units::kNoUnit)
                if (const units::Unit* u = units.find(o.unit))
                    if (files::iequals(u->label, name)) return o.unit;
        if (const units::Unit* u = units.find_label(name)) return u->id;
        return units::kNoUnit;
    }

    void create_object(Seq& s, size_t ci, const std::string& cls_name, const std::string& name) {
        Object o;
        o.cls = find_sequence_class(cls_name);
        o.cls_name = o.cls ? std::string(o.cls->name) : cls_name;
        o.name = name;
        o.comp = ci;
        if (const units::Unit* u = units.find(s.args[0])) {
            o.has_saved = true;
            o.saved_pos = u->position;
            o.saved_yaw = u->yaw;
        }
        if (!o.cls)
            once("class:" + cls_name, "Sequenz: Klasse " + cls_name + " nicht umgesetzt (Objekt " + name + ")");
        else if (o.cls->name_address == 0)
            once("class:" + cls_name,
                 "Sequenz: Klasse " + cls_name + " ist im Original nicht angemeldet (ohne Wirkung)");
        s.objects.push_back(std::move(o));
        Object& obj = s.objects.back();
        if (!obj.cls) return;
        if (!obj.cls->init_object.empty()) create_model(s, ci, obj, {obj.cls->init_object, {}});
        for (const SequenceStep& st : obj.cls->init) run_step(s, obj, st, false);
    }

    // 0xc19 der Schiffsklassen: Objekt mit dem Namen suchen oder das Modell der Klasse anlegen.
    struct ModelSpec {
        std::string_view name;   // Name des Objekts
        std::string_view model;  // Eintrag der Tabelle (EndGameCreate), leer: das Modell der Klasse
    };
    void create_model(Seq& s, size_t ci, Object& o, const ModelSpec& spec) {
        const std::string name(spec.name);
        const std::string_view model = spec.model;
        if (name.empty()) return;
        if (const units::Unit* u = units.find_label(name)) {
            o.unit = u->id;
            return;
        }
        SpawnRequest req;
        req.model = std::string(model.empty() ? o.cls->model : model);  // model: Eintrag der Tabelle (EndGameCreate)
        req.side = units::Side::Computer;
        req.position = s.comps[ci].pos;
        req.yaw = component_yaw(s, ci);
        req.label = name;
        req.flags = units::UnitNoSelect;
        o.unit = hooks.spawn ? hooks.spawn(req) : units::kNoUnit;
        if (o.unit == units::kNoUnit)
            once("spawn:" + name, "Sequenz " + s.path + ": Modell " + req.model + " für " + name + " nicht angelegt");
    }

    // Eintrag aus dem Wort at der Argumente, sonst der Eintrag des Befehls.
    size_t argument_component(const Seq& s, const std::vector<std::string>& w, size_t at, size_t ci) const {
        if (at >= w.size()) return ci;
        const size_t i = component(s, w[at]);
        return i == kNoComponent ? ci : i;
    }

    void command(Seq& s, size_t ci, Object& o, const SequenceCommandEntry& e, const std::string& cmd_name,
                 const std::string& value) {
        const vec3 where = o.unit != units::kNoUnit ? object_position(s, o) : s.comps[ci].pos;
        if (e.sound >= 0 && hooks.play_effect) hooks.play_effect(e.sound, where);
        const uint64_t tick = events.tick();
        const std::vector<std::string> w = words(value);
        switch (e.action) {
            case SequenceAction::None:
            case SequenceAction::Sound:
                break;
            case SequenceAction::Unsupported:
                once("unsupported:" + o.cls_name + ":" + cmd_name,
                     "Sequenz: " + o.cls_name + " " + cmd_name + " nicht umgesetzt");
                break;
            case SequenceAction::CreateObject:
                create_model(s, ci, o, {first_word(value), e.text});
                break;
            case SequenceAction::DestroyObject: {
                const units::UnitId id = find_model(s, first_word(value));
                if (id != units::kNoUnit) remove_model(id, false);
                break;
            }
            case SequenceAction::Die:
                if (o.cls->dropship) unbind_model(s, o.unit);  // entries_clear_bit1_by_key_51cba0 (Fall 11 in 0x512180)
                end_object(s, o);
                break;
            case SequenceAction::NotDestroy:
                o.destroy = false;
                break;
            case SequenceAction::DropshipLanded: {
                GameEvent ev;
                ev.kind = EventKind::DropshipLanded;  // 0x915
                ev.unit = o.unit;
                ev.pos = where;
                events.push(std::move(ev));
                break;
            }
            case SequenceAction::BoatLanded: {
                GameEvent ev;
                ev.kind = EventKind::RetrievalBoatLanded;  // 0x917
                ev.unit = o.unit;
                ev.pos = where;
                events.push(std::move(ev));
                log::info("Sequenz %s: Rückholboot gelandet (%.1f, %.1f, %.1f)", s.path.c_str(), where.x, where.y,
                          where.z);
                break;
            }
            case SequenceAction::CameraLock: {
                // "%f %f %f %f %f %f [%s]" (0x588460, DS10 0x58a514), ohne sechs Zahlen (30, 34, 40) ohne Winkel.
                // Die drei Winkel in Grad (0x55c368).
                float v[6] = {30.0f, 34.0f, 40.0f, 0.0f, 0.0f, 0.0f};
                float r[6] = {};
                data::Scanner sc(value);
                for (float& x : r) sc.space().f32(x);
                const bool six = sc.fields() == 6;
                if (six)
                    for (int i = 0; i < 6; ++i) v[i] = r[i];
                o.lock_offset = {v[0], v[1], v[2]};
                o.lock_yaw = v[3] * kDegrees;
                o.lock_pitch = v[5] * kDegrees;
                // ORIGINAL: Gefolgt wird erst, wenn der Eintrag (Vorgabe "Camera" 0x58a344) vorhanden ist; die
                // Sequenzen von Kapitel 2 und 3 haben ihn nicht und schalten darum mit CameraTrack ein.
                take_camera(s, o, six && w.size() >= 7 ? std::string_view(w[6]) : std::string_view("Camera"));
                break;
            }
            case SequenceAction::CameraTrack:
                if (!w.empty()) take_camera(s, o, w.front());
                break;
            case SequenceAction::Collapse:
                if (e.collapse) collapses.start(units, hooks, {s.args[0], *e.collapse, tick});
                break;
            case SequenceAction::Message:
                push_message(e.message, 0, s.comps[ci].bound, where, cmd_name);
                break;
            case SequenceAction::CreateModel: {
                SpawnRequest req;
                req.model = std::string(e.text);
                req.side = units::Side::Computer;
                req.position = s.comps[ci].pos;
                req.yaw = component_yaw(s, ci);
                req.flags = units::UnitNoSelect;
                const units::UnitId id = spawn(req, s.comps[ci].pos, req.yaw, req.model);
                if (id == units::kNoUnit) break;
                o.extras.push_back({id, ci});
                if (!s.comps[ci].actor) s.comps[ci].bound = id;  // +0x8c, Bit 2
                s.comps[ci].camera = false;
                break;
            }
            case SequenceAction::Anim: {
                // "zustand animation [Komponente]"; ohne Argumente der Name des Befehls (Salute).
                const size_t at = argument_component(s, w, 2, ci);
                const units::UnitAnim anim = anim_of(w.empty() ? cmd_name : w.front());
                Comp& c = s.comps[at];
                // Nur die Einheit des Eintrags (+0x90); der Befehl ohne Argumente meint den ersten Darsteller (Salute).
                units::Unit* u = units.find(c.actor ? c.bound : (w.empty() ? s.args[0] : units::kNoUnit));
                if (!u || !u->alive()) break;
                u->set_anim(anim, tick);
                if (c.actor) {
                    c.anim = anim;
                    c.anim_since = u->anim_since_tick;
                }
                break;
            }
            case SequenceAction::BindArg:
                if (!w.empty()) bind_unit(s, component(s, w.front()), s.args[0]);
                break;
            case SequenceAction::BindFixed:
                bind_unit(s, component(s, e.text), s.args[0]);
                if (e.message) push_message(e.message, 0, s.args[0], where, cmd_name);
                break;
            case SequenceAction::ReleaseFixed:
                if (const size_t at = component(s, e.text); at != kNoComponent) unbind_actor(s, at);
                break;
            case SequenceAction::ReleaseState:  // 0x27f
                for (Comp& c : s.comps)
                    if (c.actor && c.bound == s.args[0]) c.anim.reset();
                if (units::Unit* u = units.find(s.args[0]); u && u->alive()) u->set_anim(units::UnitAnim::Idle, tick);
                break;
            case SequenceAction::SetActorPos: {
                vec3 p;
                data::Scanner sc(value);
                sc.space().f32(p.x).space().f32(p.y).space().f32(p.z);
                if (units::Unit* u = units.find(s.args[0]); u && sc.fields() == 3) u->place(p, u->yaw);
                break;
            }
            case SequenceAction::RestoreActorPos:
                if (units::Unit* u = units.find(s.args[0]); u && o.has_saved) u->place(o.saved_pos, o.saved_yaw);
                break;
            case SequenceAction::Hide: {
                // ORIGINAL: 0x503800 Fall 5 verlangt zwei Wörter ("%s %s"); "true" ohne Eintrag bleibt ohne Wirkung.
                const size_t at = w.size() >= 2 ? component(s, w[1]) : kNoComponent;
                units::Unit* u = at != kNoComponent && s.comps[at].actor ? units.find(s.comps[at].bound) : nullptr;
                if (!u) break;
                if (is_on(w.front())) {
                    if (!u->has(units::UnitHidden)) s.hidden.push_back(u->id);
                    u->flags |= units::UnitHidden;
                } else {
                    u->flags &= ~static_cast<uint32_t>(units::UnitHidden);
                    std::erase(s.hidden, u->id);
                }
                break;
            }
            case SequenceAction::CreateUnit: {  // 0x503800 Fall 9: "%s %s" Typ und Eintrag
                if (w.size() < 2 || o.extras.size() >= kMaxExtras) break;
                const size_t at = component(s, w[1]);
                if (at == kNoComponent) break;
                SpawnRequest req;
                req.type_name = w[0];
                req.side = units::Side::Human;
                req.position = s.comps[at].pos;
                req.yaw = -kHalfPi;
                const units::UnitId id = spawn(req, s.comps[at].pos, req.yaw, req.type_name);
                if (id == units::kNoUnit) break;
                make_extra(id);
                o.extras.push_back({id, at});
                bind_unit(s, at, id);
                break;
            }
            case SequenceAction::DestroyExtra: {
                const size_t at = argument_component(s, w, 0, ci);
                std::vector<units::UnitId> gone;
                for (const Extra& x : o.extras)
                    if (x.comp == at) gone.push_back(x.unit);
                for (const units::UnitId id : gone) remove_unit(id);
                break;
            }
            case SequenceAction::RemoveUnit:
                if (s.comps[ci].actor) remove_unit(s.comps[ci].bound);
                break;
            case SequenceAction::LockGround:  // Fall 11, ebenfalls nur mit zwei Wörtern
                if (w.size() >= 2) {
                    if (const size_t at = component(s, w[1]); at != kNoComponent)
                        s.comps[at].lock_ground = is_on(w.front());
                }
                break;
            case SequenceAction::Pause:
                s.rate = 0.0;  // field30_exchangef_51cbf0(Sequenz, 0)
                log::info("Sequenz angehalten: %s (Kennung %d)", s.path.c_str(), s.id);
                break;
            case SequenceAction::DoorOpen:
            case SequenceAction::DoorClose: {
                units::UnitId door = s.args[1];
                if (!e.text.empty()) {
                    const units::Unit* named = units.find_label(e.text);
                    door = named ? named->id : units::kNoUnit;
                }
                if (units::Unit* u = units.find(door))
                    u->set_anim(e.action == SequenceAction::DoorOpen ? units::UnitAnim::Special : units::UnitAnim::Idle,
                                tick);
                break;
            }
            case SequenceAction::Unbind:
                if (s.comps[ci].actor)
                    unbind_actor(s, ci);
                else
                    s.comps[ci].bound = units::kNoUnit;
                break;
        }
    }

    // Der Eintrag gibt die Kamera ab, das Objekt führt sie (0x636/0x62c, +0x90 = 1); ohne Eintrag nichts.
    void take_camera(Seq& s, Object& o, std::string_view name) const {
        const size_t cam = component(s, name);
        if (cam == kNoComponent) return;
        s.comps[cam].camera = false;
        o.camera_lock = true;
    }

    // Bindung der Modelle (nicht der Darsteller) an ein Objekt lösen.
    void unbind_model(Seq& s, units::UnitId id) {
        if (id == units::kNoUnit) return;
        for (Comp& c : s.comps)
            if (c.bound == id && !c.actor) c.bound = units::kNoUnit;
    }

    // Marke, mit der das Skript eine von ihrer Klasse angehaltene Sequenz weiterlaufen lässt (0xc19 -> 0xc16 mit 0).
    void resume(const GameEvent& e) {
        if (e.a != 1) return;
        for (auto& s : seqs)
            for (const Object& o : s->objects)
                if (o.alive && files::iequals(o.cls_name, kSequenceResumeClass) && !s->dead) {
                    s->rate = 1.0;
                    log::info("Sequenz läuft weiter: %s (Kennung %d)", s->path.c_str(), s->id);
                }
    }

    // Einheit an den Eintrag binden und gleich dorthin setzen bzw. lösen. Doppelte Meldungen (neue Art und alte
    // Marke bis zur Integration von Welle 10) ändern beim zweiten Mal nichts.
    void bind_by_script(Seq& s, size_t ci, units::UnitId unit, bool on) {
        const Comp& c = s.comps[ci];
        if (!on) {
            if (c.actor && c.bound == unit) unbind_actor(s, ci);
            return;
        }
        if ((c.actor && c.bound == unit) || !bind_unit(s, ci, unit)) return;
        const int32_t now = clamp_time(s, s.time);
        apply(s, ci, evaluate(s, ci, now), now);
    }

    // SequenceAttach/SequenceDetach (13.73): a = Kennung, b = Index in der Namensliste, die zur Sequenz passt.
    void attach_event(const GameEvent& e) {
        bool found = false;
        for (auto& s : seqs) {
            if (s->id != e.a || s->dead) continue;
            for (const SequenceAttachEntry& a : sequence_attach_entries()) {
                if (e.b < 0 || static_cast<size_t>(e.b) >= a.components.size()) continue;
                const size_t ci = component(*s, a.components[static_cast<size_t>(e.b)]);
                if (ci == kNoComponent) continue;
                bind_by_script(*s, ci, e.unit, e.kind == EventKind::SequenceAttach);
                found = true;
                break;
            }
        }
        if (!found)
            once("attach:" + std::to_string(e.a) + ":" + std::to_string(e.b),
                 "Sequenz: Bindung ohne Ziel (Kennung " + std::to_string(e.a) + ", Index " + std::to_string(e.b) + ")");
    }

    // Alte Marken "<level>_sse_attach"/"_sse_detach" (entfallen mit der Integration von Welle 10).
    void attach_mark(const GameEvent& e) {
        const std::string_view text = e.text;
        const bool on = text.ends_with(kAttachSuffix);
        const std::string_view prefix = text.substr(0, text.size() - (on ? kAttachSuffix : kDetachSuffix).size());
        for (const SequenceAttachEntry& a : sequence_attach_entries()) {
            if (a.prefix != prefix || e.b < 0 || static_cast<size_t>(e.b) >= a.components.size()) continue;
            const std::string_view name = a.components[static_cast<size_t>(e.b)];
            for (auto& s : seqs) {
                if (s->id != e.a || s->dead) continue;
                const size_t ci = component(*s, name);
                if (ci != kNoComponent) bind_by_script(*s, ci, e.unit, on);
            }
            return;
        }
        once("attach:" + e.text, "Sequenz: Bindung " + e.text + " " + std::to_string(e.b) + " unbekannt");
    }
};

SequencePlayer::SequencePlayer(game::units::UnitList& units, game::EventQueue& events, Loader loader, Hooks hooks)
    : impl_(std::make_unique<Impl>(units, events, std::move(loader), std::move(hooks))) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

SequencePlayer::~SequencePlayer() {
    // Kopf des Headers: keine Einhänger und keine Ereignisse beim Abbau, nur die Darsteller frei.
    for (auto& s : impl_->seqs) impl_->release_actors(*s);
}

void SequencePlayer::tick(double seconds) {
    Impl& m = *impl_;
    m.dt = seconds;
    std::vector<GameEvent> in;
    m.events.read(m.cursor, [&](const GameEvent& e) {
        if (e.kind == EventKind::SequenceStart || e.kind == EventKind::SequenceStop ||
            e.kind == EventKind::SequenceRate || e.kind == EventKind::SequenceAttach ||
            e.kind == EventKind::SequenceDetach ||
            (e.kind == EventKind::ScriptSignal &&
             (e.text.ends_with(kAttachSuffix) || e.text.ends_with(kDetachSuffix) || e.text == kSequenceResumeSignal)))
            in.push_back(e);
    });
    for (auto& s : m.seqs) s->fresh = false;
    // Vor den Sequenzen: ein in diesem Tick begonnener Einsturz zählt erst ab dem nächsten.
    m.collapses.tick(m.units, m.hooks, seconds, m.events.tick());
    for (const GameEvent& e : in) {
        switch (e.kind) {
            case EventKind::SequenceStart:
                m.start(e, seconds);
                break;
            case EventKind::SequenceStop:
                for (auto& s : m.seqs)
                    if (s->id == e.a && !s->dead) {
                        m.finish(*s, false);
                        s->dead = true;
                    }
                break;
            case EventKind::SequenceRate:
                for (auto& s : m.seqs)
                    if (s->id == e.a && !s->dead) s->rate = static_cast<double>(e.value);  // field30_exchangef_51cbf0
                break;
            case EventKind::ScriptSignal:
                if (e.text == kSequenceResumeSignal)
                    m.resume(e);
                else
                    m.attach_mark(e);
                break;
            case EventKind::SequenceAttach:
            case EventKind::SequenceDetach:
                m.attach_event(e);
                break;
            default:
                break;
        }
    }
    for (size_t i = 0; i < m.seqs.size(); ++i) {
        Impl::Seq& s = *m.seqs[i];
        if (s.dead || s.fresh) continue;
        m.advance(s, seconds);
    }
    std::erase_if(m.seqs, [](const std::unique_ptr<Impl::Seq>& s) { return s->dead; });
    // Eigene Meldungen nicht wieder lesen; das eigene ScriptSignal "launch_v" passt auf keine Marke oben.
    m.cursor = m.events.next_seq();
}

std::vector<SequencePlayer::Running> SequencePlayer::running() const {
    std::vector<Running> out;
    for (const auto& s : impl_->seqs) {
        Running r;
        r.id = s->id;
        r.path = s->path;
        r.time = s->time;
        r.length = static_cast<double>(s->file.length);
        r.rate = s->rate;
        r.camera = s->camera();
        const auto add = [&r](game::units::UnitId id) {
            if (id != game::units::kNoUnit && std::find(r.objects.begin(), r.objects.end(), id) == r.objects.end())
                r.objects.push_back(id);
        };
        for (const Impl::Object& o : s->objects) {
            add(o.unit);
            for (const Impl::Extra& x : o.extras) add(x.unit);
        }
        for (const Impl::Actor& a : s->actors) add(a.id);
        out.push_back(std::move(r));
    }
    return out;
}

void SequencePlayer::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(
        registry,
        registry.add("sequences",
                     "sequences: laufende Skriptsequenzen (Kennung, Pfad, Zeit, Länge, Rate, Kamera, Objekte und "
                     "Darsteller mit Art und Licht, Einstürze)",
                     [this](const debug::Args&, debug::Output& out) {
                         for (const std::string& l : debug_lines()) out.line(l);
                         return debug::Outcome::done();
                     }));
}

std::vector<std::string> SequencePlayer::debug_lines() const {
    std::vector<std::string> out;
    char line[320];
    std::snprintf(line, sizeof line, "sequenzen: %zu", impl_->seqs.size());
    out.emplace_back(line);
    for (const auto& s : impl_->seqs) {
        const double t = s->time / world::kSseTicksPerSecond;
        std::snprintf(line, sizeof line, "sequenz %d: pfad=%s zeit=%.2f/%.2f s rate=%.2f kamera=%s schleife=%s", s->id,
                      s->path.c_str(), t, s->file.seconds(), s->rate,
                      !s->camera() ? "nein" : (s->camera_driving ? "führt" : "ja"), s->loop ? "ja" : "nein");
        out.emplace_back(line);
        for (const Impl::Object& o : s->objects) {
            if (!o.alive) continue;
            const game::units::Unit* u = impl_->units.find(o.unit);
            if (u)
                std::snprintf(line, sizeof line, "  objekt %s %s: einheit=%u%s%s", o.cls_name.c_str(), o.name.c_str(),
                              u->id, impl_->describe(*u).c_str(), o.camera_lock ? " kamera" : "");
            else
                std::snprintf(line, sizeof line, "  objekt %s %s: einheit=-", o.cls_name.c_str(), o.name.c_str());
            out.emplace_back(line);
            for (const Impl::Extra& x : o.extras) {
                const game::units::Unit* e = impl_->units.find(x.unit);
                if (!e) continue;
                std::snprintf(line, sizeof line, "  statist %u an %s:%s", x.unit,
                              x.comp == kNoComponent ? "-" : s->file.components[x.comp].name.c_str(),
                              impl_->describe(*e).c_str());
                out.emplace_back(line);
            }
            if (const game::units::Unit* p = impl_->units.find(o.placed)) {
                std::snprintf(line, sizeof line, "  gesetzt %u:%s", o.placed, impl_->describe(*p).c_str());
                out.emplace_back(line);
            }
        }
        for (const Impl::Actor& a : s->actors) {
            const game::units::Unit* u = impl_->units.find(a.id);
            std::snprintf(line, sizeof line, "  darsteller %u an %s:%s", a.id, s->file.components[a.comp].name.c_str(),
                          u ? impl_->describe(*u).c_str() : " -");
            out.emplace_back(line);
        }
    }
    for (std::string& l : impl_->collapses.debug_lines(impl_->units)) out.push_back(std::move(l));
    return out;
}

}  // namespace restta::mission
