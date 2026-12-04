// Abspieler der Skriptsequenzen (mission/sequence_player.h, Paket w8-sequenzen): Klasse 0x1f des Originals.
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
// - Kamera nur mit kSequenceCamera; am Ende, bei SequenceStop und im Destruktor immer camera(nullopt).
// - Darsteller aus SequenceStart (unit, other) an die Komponenten "Trooper01"/"Troop01" bzw. "Trooper02"/"Troop02"
//   (vom Paket festgelegt: im Original bindet jede Sequenzklasse selbst, SSC1M6SS3/SS4 den ersten Darsteller an
//   "Troop01" 0x58827c mit Bit 4 und +0x90).
#include "mission/sequence_player.h"

#include "core/files.h"
#include "core/log.h"
#include "data/scan.h"
#include "mission/sequence_class_table.h"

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
// Abstand in Einheiten der Datei für das Ende der Zeit. ABWEICHUNG: Das Original summiert float-Sekunden und kann
// dadurch ein Bild später enden; hier endet eine Sequenz nach genau ceil(Length / Einheiten je Tick) Ticks.
constexpr double kTimeEpsilon = 1e-6;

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

std::string first_word(const std::string& s) {
    std::string w;
    std::string_view in = s;
    if (!data::scan_word(in, w)) return {};
    return w;
}

}  // namespace

struct SequencePlayer::Impl {
    struct Comp {
        bool camera = false;               // Bit 1: Kamera
        units::UnitId bound = units::kNoUnit;  // Bit 2 bzw. 4: gebundenes Objekt oder Darsteller
        bool actor = false;                // bound ist ein Darsteller
        vec3 pos;
        bool has_pos = false;
        Quat rot;
        bool has_rot = false;
        std::vector<bool> done;            // je Befehlsschlüssel: schon ausgeführt (Bit 0 in +4)
    };
    struct Object {
        const SequenceClassEntry* cls = nullptr;  // nullptr: Klasse in der Engine unbekannt
        std::string cls_name;
        std::string name;                  // Name aus Befehl 7 (Ziel von Befehl 8)
        size_t comp = 0;                   // Komponente, in der Befehl 7 stand
        units::UnitId unit = units::kNoUnit;  // Modell
        bool destroy = true;               // Modell am Ende entfernen (NotDestroy setzt false)
        bool alive = true;
        bool camera_lock = false;
        vec3 lock_offset;
    };
    struct Actor {
        units::UnitId id = units::kNoUnit;
        bool had_scripted = false;
        std::string component;
    };
    struct Seq {
        int32_t id = 0;
        std::string path;
        int32_t flags = 0;
        world::SseFile file;
        double time = 0.0;      // Einheiten der Datei
        int32_t prev = 0;       // vorige Zeit in Einheiten (Beginn: -Length wie v = -1.0)
        double rate = 1.0;
        bool loop = false;
        bool camera_driving = false;
        std::vector<Comp> comps;
        std::vector<Object> objects;
        std::vector<Actor> actors;
        bool fresh = true;      // in diesem Tick angelegt: Zeit läuft ab dem nächsten Tick
        bool dead = false;      // beendet, wird am Ende des Ticks entfernt
        bool camera() const { return (flags & game::kSequenceCamera) != 0; }
    };

    units::UnitList& units;
    game::EventQueue& events;
    Loader loader;
    Hooks hooks;
    uint64_t cursor = 0;
    debug::Registration reg;
    std::vector<std::unique_ptr<Seq>> seqs;
    std::set<std::string> logged;

    Impl(units::UnitList& u, game::EventQueue& e, Loader l, Hooks h)
        : units(u), events(e), loader(std::move(l)), hooks(std::move(h)), cursor(e.next_seq()) {}

    // Logzeile je Inhalt einmal (unbekannte Klassen, Befehle, Namen).
    void once(const std::string& key, const std::string& line) {
        if (logged.insert(key).second) log::info("%s", line.c_str());
    }

    void push_ended(int32_t id, const std::string& path) {
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = id;
        e.text = path;
        events.push(std::move(e));
    }

    void camera(Seq& s, std::optional<CameraLook> look) {
        if (!s.camera()) return;
        if (!look) s.camera_driving = false;
        else s.camera_driving = true;
        if (hooks.camera) hooks.camera(look);
    }

    vec3 object_position(const Seq& s, const Object& o) const {
        if (const units::Unit* u = units.find(o.unit)) return u->position;
        return s.comps[o.comp].pos;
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
        s->file = r.take();
        s->comps.resize(s->file.components.size());
        for (size_t i = 0; i < s->comps.size(); ++i) s->comps[i].done.assign(s->file.components[i].commands.size(), false);
        log::info("Sequenz gestartet: %s (Kennung %d, Länge %.2f s%s)", s->path.c_str(), s->id, s->file.seconds(),
                  s->camera() ? ", Kamera" : "");  // "SS: [%s] Starting!" 0x58ac58
        bind_actor(*s, e.unit, {"Trooper01", "Troop01"});
        bind_actor(*s, e.other, {"Trooper02", "Troop02"});
        // Nachricht 1: sofortiger Schritt mit Befehlen bis zu einem Tick nach Beginn, danach Zeit 0, vorige -1.0.
        const int32_t length = static_cast<int32_t>(s->file.length);
        const double first = seconds * s->rate * world::kSseTicksPerSecond;
        step(*s, -length, clamp_time(*s, first), true);
        s->time = 0.0;
        s->prev = -length;
        seqs.push_back(std::move(s));
    }

    void bind_actor(Seq& s, units::UnitId id, std::initializer_list<std::string_view> names) {
        if (id == units::kNoUnit) return;
        units::Unit* u = units.find(id);
        if (!u) return;
        for (std::string_view n : names) {
            for (size_t i = 0; i < s.file.components.size(); ++i) {
                if (!files::iequals(s.file.components[i].name, n)) continue;
                Actor a;
                a.id = id;
                a.had_scripted = u->has(units::UnitScripted);
                a.component = s.file.components[i].name;
                u->flags |= units::UnitScripted;
                s.actors.push_back(a);
                s.comps[i].bound = id;
                s.comps[i].actor = true;
                return;
            }
        }
        once("actor:" + s.path, "Sequenz " + s.path + ": keine Komponente für Darsteller " + std::to_string(id));
    }

    void release_actors(Seq& s) {
        for (const Actor& a : s.actors)
            if (units::Unit* u = units.find(a.id))
                if (!a.had_scripted) u->flags &= ~static_cast<uint32_t>(units::UnitScripted);
        s.actors.clear();
    }

    void unbind(Seq& s, units::UnitId id) {
        if (id == units::kNoUnit) return;
        for (Comp& c : s.comps)
            if (c.bound == id && !c.actor) c.bound = units::kNoUnit;
    }

    void remove_model(units::UnitId id, bool dropship) {
        if (id == units::kNoUnit) return;
        for (auto& other : seqs) unbind(*other, id);
        for (auto& other : seqs)
            for (Object& o : other->objects)
                if (o.unit == id) o.unit = units::kNoUnit;
        if (hooks.remove) hooks.remove(id);
        else units.remove(id);
        if (dropship) {
            // vermutet: In der Exe sendet kein Code 0x916 als Direktwert (nur Vergleiche in den Empfängern); der
            // Abspieler meldet DropshipDone, wenn er das Modell eines Landungsschiffs entfernt (Kopf des Headers).
            GameEvent e;
            e.kind = EventKind::DropshipDone;
            e.unit = id;
            events.push(std::move(e));
        }
    }

    // Nachricht 2 an ein Objekt: Modell frei, wenn die Klasse es so hält und NotDestroy nicht kam.
    void end_object(Seq& s, Object& o) {
        if (!o.alive) return;
        o.alive = false;
        if (o.camera_lock) {
            o.camera_lock = false;
            if (s.camera_driving) camera(s, std::nullopt);
        }
        if (o.cls && o.cls->remove_at_end && o.destroy && o.unit != units::kNoUnit) {
            const units::UnitId id = o.unit;
            o.unit = units::kNoUnit;
            remove_model(id, o.cls->dropship);
        }
    }

    // Ende (ended = true: SequenceEnded) oder Abbruch: Kamera frei, Objekte enden, Darsteller frei.
    void finish(Seq& s, bool ended) {
        if (ended) {
            push_ended(s.id, s.path);  // 0xc13 an den Besitzer
            log::info("Sequenz zu Ende: %s (Kennung %d)", s.path.c_str(), s.id);  // "SS: [%s] Killed!" 0x58abec
        } else {
            log::info("Sequenz abgebrochen: %s (Kennung %d)", s.path.c_str(), s.id);
        }
        if (s.camera()) camera(s, std::nullopt);  // 13.28: immer frei
        for (Object& o : s.objects) end_object(s, o);  // 0xc13 an jedes Objekt, dort Nachricht 2
        release_actors(s);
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
        step(s, s.prev, now, true);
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

    // Ein Schritt aller Komponenten: Lage, Drehung, Kamera, gebundene Einheiten, fällige Befehle.
    void step(Seq& s, int32_t prev, int32_t now, bool exec) {
        const uint64_t tick = events.tick();
        for (size_t i = 0; i < s.comps.size(); ++i) {
            const world::SseComponent& fc = s.file.components[i];
            Comp& c = s.comps[i];
            if (!fc.positions.empty()) {
                c.pos = world::sse_position_at(fc, static_cast<double>(now));
                c.has_pos = true;
            }
            const world::SseComponent* target = fc.target.empty() ? nullptr : s.file.find(fc.target);
            if (target) {
                c.has_rot = false;  // Blick zur Zielkomponente (quat_look_at_51c880), nur für die Kamera genutzt
            } else if (!fc.rotations.empty()) {
                c.rot = rotation_at(fc, now);
                c.has_rot = true;
            }
            if (c.camera && s.camera()) {
                CameraLook look;
                look.eye = c.pos;
                look.target = target ? world::sse_position_at(*target, static_cast<double>(now))
                                     : c.pos + (c.has_rot ? rotate(c.rot, vec3{0.0f, 0.0f, -1.0f}) : vec3{0.0f, 1.0f, 0.0f});
                camera(s, look);
            }
            if (c.bound != units::kNoUnit) {
                if (units::Unit* u = units.find(c.bound)) {
                    if (c.has_pos) {
                        u->position = c.pos;
                        u->draw_position.store(tick, c.pos);
                    }
                    if (c.has_rot && !c.actor) {
                        u->yaw = yaw_of(c.rot);
                        u->draw_yaw.store(tick, units::Heading{u->yaw});
                    }
                }
            }
            if (!exec) continue;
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
            const vec3 p = object_position(s, o);
            camera(s, CameraLook{p, p + o.lock_offset});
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
                once("bind:" + arg(0), "Sequenz " + s.path + ": Objekt [" + arg(0) + "] nicht gefunden");  // 0x58adb0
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
                once("task:" + s.path + ":" + arg(0), "Sequenz " + s.path + ": Objekt [" + arg(0) + "] nicht angelegt");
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
        for (Object& o : s.objects)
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
        if (!o.cls)
            once("class:" + cls_name, "Sequenz: Klasse " + cls_name + " nicht umgesetzt (Objekt " + name + ")");
        s.objects.push_back(std::move(o));
        Object& obj = s.objects.back();
        if (!obj.cls) return;
        if (!obj.cls->init_object.empty()) create_model(s, ci, obj, std::string(obj.cls->init_object));
        for (const SequenceInitMessage& m : obj.cls->init_messages) {
            GameEvent e;
            e.kind = EventKind::SequenceMessage;
            e.a = m.message;
            e.b = m.b;
            e.text = std::string(obj.cls->name);
            events.push(std::move(e));
        }
    }

    // 0xc19 der Schiffsklassen: Objekt mit dem Namen suchen oder das Modell der Klasse anlegen.
    void create_model(Seq& s, size_t ci, Object& o, const std::string& name) {
        if (name.empty()) return;
        if (const units::Unit* u = units.find_label(name)) {
            o.unit = u->id;
            return;
        }
        SpawnRequest req;
        req.model = std::string(o.cls->model);
        req.side = units::Side::Computer;
        req.position = s.comps[ci].pos;
        req.yaw = s.comps[ci].has_rot ? yaw_of(s.comps[ci].rot) : 0.0f;
        req.label = name;
        req.flags = units::UnitNoSelect;
        o.unit = hooks.spawn ? hooks.spawn(req) : units::kNoUnit;
        if (o.unit == units::kNoUnit)
            once("spawn:" + name, "Sequenz " + s.path + ": Modell " + req.model + " für " + name + " nicht angelegt");
    }

    void command(Seq& s, size_t ci, Object& o, const SequenceCommandEntry& e, const std::string& cmd_name,
                 const std::string& value) {
        const vec3 where = o.unit != units::kNoUnit ? object_position(s, o) : s.comps[ci].pos;
        if (e.sound >= 0 && hooks.play_effect) hooks.play_effect(e.sound, where);
        switch (e.action) {
        case SequenceAction::None:
        case SequenceAction::Sound:
            break;
        case SequenceAction::Unsupported:
            once("unsupported:" + o.cls_name + ":" + cmd_name,
                 "Sequenz: " + o.cls_name + " " + cmd_name + " nicht umgesetzt");
            break;
        case SequenceAction::CreateObject:
            create_model(s, ci, o, first_word(value));
            break;
        case SequenceAction::DestroyObject: {
            const std::string n = first_word(value);
            const units::UnitId id = find_model(s, n);
            if (id != units::kNoUnit) remove_model(id, false);
            break;
        }
        case SequenceAction::Die:
            if (o.cls->dropship) unbind(s, o.unit);  // entries_clear_bit1_by_key_51cba0 (Fall 11 in 0x512180)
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
            log::info("Sequenz %s: Rückholboot gelandet (%.1f, %.1f, %.1f)", s.path.c_str(), where.x, where.y, where.z);
            break;
        }
        case SequenceAction::CameraLock: {
            // "%f %f %f %f %f %f" (0x588460), ohne sechs Zahlen (30, 34, 40). Die drei Winkel (Grad, 0x55c368) drehen
            // den Blick zusätzlich; vereinfacht: Blick vom Versatz auf das Modell (vermutet, Winkel 0 in den Daten von
            // C1 außer c1m4_dropship "40 40 42 0 0 0").
            float v[6] = {30.0f, 34.0f, 40.0f, 0.0f, 0.0f, 0.0f};
            float r[6] = {};
            data::Scanner sc(value);
            for (float& x : r) sc.space().f32(x);
            if (sc.fields() == 6)
                for (int i = 0; i < 6; ++i) v[i] = r[i];
            o.lock_offset = {v[0], v[1], v[2]};
            o.camera_lock = true;
            for (size_t i = 0; i < s.comps.size(); ++i)
                if (files::iequals(s.file.components[i].name, "Camera")) s.comps[i].camera = false;  // 0x58a344
            break;
        }
        case SequenceAction::Message: {
            GameEvent ev;
            ev.kind = EventKind::SequenceMessage;
            ev.a = e.message;
            ev.unit = s.comps[ci].bound;
            ev.text = cmd_name;
            events.push(std::move(ev));
            break;
        }
        }
    }
};

SequencePlayer::SequencePlayer(game::units::UnitList& units, game::EventQueue& events, Loader loader, Hooks hooks)
    : impl_(std::make_unique<Impl>(units, events, std::move(loader), std::move(hooks))) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

SequencePlayer::~SequencePlayer() {
    // 13.28: Kamera immer frei; Darsteller frei. Keine Ereignisse und keine Einheiten mehr anlegen oder entfernen.
    bool camera = false;
    for (auto& s : impl_->seqs) {
        camera = camera || s->camera();
        impl_->release_actors(*s);
    }
    if (camera && impl_->hooks.camera) impl_->hooks.camera(std::nullopt);
}

void SequencePlayer::tick(double seconds) {
    Impl& m = *impl_;
    std::vector<GameEvent> in;
    m.events.read(m.cursor, [&](const GameEvent& e) {
        if (e.kind == EventKind::SequenceStart || e.kind == EventKind::SequenceStop || e.kind == EventKind::SequenceRate)
            in.push_back(e);
    });
    for (auto& s : m.seqs) s->fresh = false;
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
    m.cursor = m.events.next_seq();  // eigene Meldungen nicht wieder lesen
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
        for (const Impl::Object& o : s->objects)
            if (o.unit != game::units::kNoUnit) r.objects.push_back(o.unit);
        for (const Impl::Actor& a : s->actors) r.objects.push_back(a.id);
        out.push_back(std::move(r));
    }
    return out;
}

void SequencePlayer::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(
        registry, registry.add("sequences",
                               "sequences: laufende Skriptsequenzen (Kennung, Pfad, Zeit, Länge, Rate, Kamera, Objekte)",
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
                std::snprintf(line, sizeof line, "  objekt %s %s: einheit=%u lage=(%.1f, %.1f, %.1f)%s", o.cls_name.c_str(),
                              o.name.c_str(), u->id, u->position.x, u->position.y, u->position.z,
                              o.camera_lock ? " kamera" : "");
            else
                std::snprintf(line, sizeof line, "  objekt %s %s: einheit=-", o.cls_name.c_str(), o.name.c_str());
            out.emplace_back(line);
        }
        for (const Impl::Actor& a : s->actors) {
            const game::units::Unit* u = impl_->units.find(a.id);
            std::snprintf(line, sizeof line, "  darsteller %u an %s: lage=(%.1f, %.1f, %.1f)", a.id, a.component.c_str(),
                          u ? u->position.x : 0.0f, u ? u->position.y : 0.0f, u ? u->position.z : 0.0f);
            out.emplace_back(line);
        }
    }
    return out;
}

}  // namespace restta::mission
