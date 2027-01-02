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
#include "mission/sequence_player_impl.h"
#include "mission/team_places.h"
#include "mission/units.h"

#include "core/files.h"
#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace restta::mission {

namespace units = game::units;
using game::EventKind;
using game::GameEvent;
using sequence_detail::kNoComponent;
using sequence_detail::Quat;

namespace {

// Abstand in Einheiten der Datei für das Ende der Zeit. ABWEICHUNG: Das Original summiert float-Sekunden und kann
// dadurch ein Bild später enden; hier endet eine Sequenz nach genau ceil(Length / Einheiten je Tick) Ticks.
constexpr double kTimeEpsilon = 1e-6;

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
    return std::atan2(x.y, x.x) - sequence_detail::kHalfPi;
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

// Ereignisse, die der Abspieler liest.
bool for_player(const GameEvent& e) {
    return e.kind == EventKind::SequenceStart || e.kind == EventKind::SequenceStop ||
           e.kind == EventKind::SequenceRate || e.kind == EventKind::SequenceAttach ||
           e.kind == EventKind::SequenceDetach || e.kind == EventKind::SequencePlace ||
           (e.kind == EventKind::ScriptSignal && e.text == kSequenceResumeSignal);
}

}  // namespace

void SequencePlayer::Impl::once(const std::string& key, const std::string& line) {
    if (logged.insert(key).second) log::info("%s", line.c_str());
}

void SequencePlayer::Impl::push_ended(int32_t id, const std::string& path) {
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = id;
    e.text = path;
    events.push(std::move(e));
}

void SequencePlayer::Impl::push_message(const Note& note, std::string text) {
    GameEvent e;
    e.kind = EventKind::SequenceMessage;
    e.a = note.message;
    e.b = note.b;
    e.unit = note.unit;
    e.pos = note.pos;
    e.text = std::move(text);
    events.push(std::move(e));
}

void SequencePlayer::Impl::camera(Seq& s, std::optional<CameraLook> look) const {
    if (!s.camera()) return;
    s.camera_driving = look.has_value();
    if (hooks.camera) hooks.camera(look);
}

vec3 SequencePlayer::Impl::object_position(const Seq& s, const Object& o) const {
    if (const units::Unit* u = units.find(o.unit)) return u->position;
    return s.comps[o.comp].pos;
}

size_t SequencePlayer::Impl::component(const Seq& s, std::string_view name) {
    for (size_t i = 0; i < s.file.components.size(); ++i)
        if (files::iequals(s.file.components[i].name, name)) return i;
    return kNoComponent;
}

// Eingang, Anlegen und Ende

std::vector<GameEvent> SequencePlayer::Impl::read_input() {
    std::vector<GameEvent> in;
    events.read(cursor, [&](const GameEvent& e) {
        if (for_player(e)) in.push_back(e);
    });
    return in;
}

void SequencePlayer::Impl::handle(const GameEvent& e, double seconds) {
    switch (e.kind) {
        case EventKind::SequenceStart:
            start(e, seconds);
            break;
        case EventKind::SequenceStop:
            stop(e.a);
            break;
        case EventKind::SequenceRate:
            set_rate(e);
            break;
        case EventKind::ScriptSignal:  // for_player lets only kSequenceResumeSignal through
            resume(e);
            break;
        case EventKind::SequenceAttach:
        case EventKind::SequenceDetach:
            attach_event(e);
            break;
        case EventKind::SequencePlace:
            for (const auto& s : seqs) {
                if (s->dead || s->id != e.a) continue;
                const size_t i = component(*s, e.text);
                if (i == kNoComponent || !s->comps[i].has_pos) continue;
                // STTA 0x4b4490 takes the rotated Y axis for 0x24b.
                const vec3 d = rotate(s->comps[i].rot, {0, 1, 0});
                if (units::Unit* u = units.find(e.unit)) u->place(s->comps[i].pos, std::atan2(d.y, d.x));
            }
            break;
        default:
            break;
    }
}

void SequencePlayer::Impl::start(const GameEvent& e, double seconds) {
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
    for (size_t i = 0; i < s->comps.size(); ++i) s->comps[i].done.assign(s->file.components[i].commands.size(), false);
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

void SequencePlayer::Impl::stop(int32_t id) {
    for (auto& s : seqs)
        if (s->id == id && !s->dead) {
            finish(*s, Finish::Stopped);
            s->dead = true;
        }
}

void SequencePlayer::Impl::set_rate(const GameEvent& e) {
    for (auto& s : seqs)
        if (s->id == e.a && !s->dead) s->rate = static_cast<double>(e.value);  // field30_exchangef_51cbf0
}

// vermutet: In der Exe sendet kein Code 0x916 als Direktwert (nur Vergleiche in den Empfängern); der Abspieler meldet
// DropshipDone, wenn er das Modell eines Landungsschiffs entfernt (Kopf des Headers).
void SequencePlayer::Impl::dropship_done(units::UnitId id) {
    GameEvent e;
    e.kind = EventKind::DropshipDone;
    e.unit = id;
    events.push(std::move(e));
}

void SequencePlayer::Impl::remove_extras(Object& o) {
    const std::vector<Extra> extras = std::move(o.extras);
    o.extras.clear();
    for (const Extra& x : extras) remove_unit(x.unit);
}

// Nachricht 2 an ein Objekt: Statisten weg, Modell frei, wenn die Klasse es so hält und NotDestroy nicht kam.
void SequencePlayer::Impl::end_object(Seq& s, Object& o) {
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
        remove_unit(id);
        if (o.cls->dropship) dropship_done(id);
    }
}

// Ende (Finish::Ended: SequenceEnded) oder Abbruch: Kamera frei, Objekte enden, Darsteller frei.
// Die Schritte der Klassen am Ende laufen vor SequenceEnded, damit das Skript ihre Meldungen (z.B. 0x93d mit dem
// neuen Soldaten) vor dem Ende der Sequenz liest. Im Original kommen sie aus Nachricht 2 der Objekte, die nach dem
// 0xc13 an den Besitzer läuft.
void SequencePlayer::Impl::finish(Seq& s, Finish how) {
    // Skipped, stopped or without a door: nobody stays in the ship.
    if (s.leaving || s.camera()) everyone_out(&s);
    if (how == Finish::Ended) {
        for (size_t i = 0; i < s.objects.size(); ++i) {
            Object& o = s.objects[i];
            if (!o.alive || !o.cls) continue;
            for (const SequenceStep& st : o.cls->end) run_step(s, o, st, StepPhase::End);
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

// Zeit

int32_t SequencePlayer::Impl::clamp_time(const Seq& s, double t) {
    const double l = static_cast<double>(s.file.length);
    if (t < 0.0) return 0;
    if (t + kTimeEpsilon >= l) return static_cast<int32_t>(s.file.length);
    return static_cast<int32_t>(std::floor(t + kTimeEpsilon));
}

void SequencePlayer::Impl::advance(Seq& s, double seconds) {
    s.time += seconds * s.rate * world::kSseTicksPerSecond;
    if (s.time < 0.0) s.time = 0.0;
    if (s.leaving) leave_tick(s, seconds);
    if (s.camera_release > 0.0) {
        s.camera_release -= seconds;  // real time like the class of the original, whatever the rate
        if (s.camera_release <= 0.0) camera(s, std::nullopt);
    }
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
    finish(s, Finish::Ended);
    s.dead = true;
}

// Lage und Drehung eines Eintrags zur Zeit now.
const world::SseComponent* SequencePlayer::Impl::evaluate(Seq& s, size_t i, int32_t now) {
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
void SequencePlayer::Impl::apply(Seq& s, size_t i, const world::SseComponent* target, int32_t now) {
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
void SequencePlayer::Impl::step(Seq& s, int32_t prev, int32_t now) {
    for (size_t i = 0; i < s.comps.size(); ++i) {
        const world::SseComponent* target = evaluate(s, i, now);
        if (s.comps[i].camera && s.camera()) camera(s, component_look(s, i, target, now));
        apply(s, i, target, now);
        run_due_commands(s, i, prev, now);
    }
    // CameraLock (dropship_on_message_512180 Nachricht 8 mit +0x90): Kamera = Lage des Modells + Versatz.
    for (const Object& o : s.objects) {
        if (!o.alive || !o.camera_lock || !s.camera()) continue;
        camera(s, lock_look(object_position(s, o), o.lock_offset, o.lock_yaw, o.lock_pitch));
    }
}

// Kamera eines Eintrags mit Kamerabit: Auge an der Lage, Blick zur Zielkomponente oder nach der Drehung.
CameraLook SequencePlayer::Impl::component_look(const Seq& s, size_t i, const world::SseComponent* target,
                                                int32_t now) {
    const Comp& c = s.comps[i];
    CameraLook look;
    look.eye = c.pos;
    look.target = target ? s.origin + world::sse_position_at(*target, static_cast<double>(now))
                         : c.pos + (c.has_rot ? rotate(c.rot, vec3{0.0f, 0.0f, -1.0f}) : vec3{0.0f, 1.0f, 0.0f});
    return look;
}

// Befehlsschlüssel im Fenster (prev, now], je Schlüssel einmal (keyframe_index_range_51c4e0, Bit 0 in +4).
void SequencePlayer::Impl::run_due_commands(Seq& s, size_t i, int32_t prev, int32_t now) {
    const world::SseComponent& fc = s.file.components[i];
    for (size_t k = 0; k < fc.commands.size(); ++k) {
        const int32_t kt = static_cast<int32_t>(fc.commands[k].time);
        if (kt > now) break;
        if (kt <= prev || s.comps[i].done[k]) continue;
        s.comps[i].done[k] = true;
        for (const world::SseCommand& cmd : fc.commands[k].commands) execute(s, i, cmd);
    }
}

// Befehle der Datei (0x51be70)

void SequencePlayer::Impl::execute(Seq& s, size_t ci, const world::SseCommand& cmd) {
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
            command(s, {.comp = ci, .object = o, .entry = e, .name = arg(1), .value = arg(2)});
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

SequencePlayer::Impl::Object* SequencePlayer::Impl::find_object(Seq& s, const std::string& name) {
    for (Object& o : s.objects)
        if (o.alive && files::iequals(o.name, name)) return &o;
    return nullptr;
}

// Objekt der Welt mit dem Namen (list_28_find_by_name_542750): zuerst die Modelle dieser Sequenz, dann alle
// Einheiten mit dem Label.
units::UnitId SequencePlayer::Impl::find_model(Seq& s, const std::string& name) {
    for (const Object& o : s.objects)
        if (o.unit != units::kNoUnit)
            if (const units::Unit* u = units.find(o.unit))
                if (files::iequals(u->label, name)) return o.unit;
    if (const units::Unit* u = units.find_label(name)) return u->id;
    return units::kNoUnit;
}

void SequencePlayer::Impl::create_object(Seq& s, size_t ci, const std::string& cls_name, const std::string& name) {
    Object o;
    o.cls = find_sequence_class(cls_name);
    o.cls_name = o.cls ? std::string(o.cls->name) : cls_name;
    o.name = name;
    o.comp = ci;
    if (units::Unit* u = units.find(s.args[0])) {
        if (o.cls_name == "C2M3Terran") {  // 0x5038e4, even without a BindTerran command
            u->flags |= units::UnitPassable;
            s.restore_actor_collision = true;
        }
        o.has_saved = true;
        o.saved_pos = u->position;
        o.saved_yaw = u->yaw;
    }
    if (!o.cls)
        once("class:" + cls_name, "Sequenz: Klasse " + cls_name + " nicht umgesetzt (Objekt " + name + ")");
    else if (o.cls->name_address == 0)
        once("class:" + cls_name, "Sequenz: Klasse " + cls_name + " ist im Original nicht angemeldet (ohne Wirkung)");
    s.objects.push_back(std::move(o));
    Object& obj = s.objects.back();
    if (!obj.cls) return;
    if (!obj.cls->init_object.empty()) create_model(s, ci, obj, {obj.cls->init_object, {}});
    for (const SequenceStep& st : obj.cls->init) run_step(s, obj, st, StepPhase::Init);
}

void SequencePlayer::Impl::create_model(Seq& s, size_t ci, Object& o, const ModelSpec& spec) {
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

// Lage und Blick eines Eintrags; ohne Lageschlüssel der Nullvektor.
float SequencePlayer::Impl::component_yaw(const Seq& s, size_t ci) {
    return s.comps[ci].has_rot ? yaw_of(s.comps[ci].rot) : 0.0f;
}

// Schnittstelle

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
    const std::vector<GameEvent> in = m.read_input();
    for (auto& s : m.seqs) s->fresh = false;
    // Vor den Sequenzen: ein in diesem Tick begonnener Einsturz zählt erst ab dem nächsten.
    m.collapses.tick(m.units, m.hooks, seconds, m.events.tick());
    for (const GameEvent& e : in) m.handle(e, seconds);
    for (size_t i = 0; i < m.seqs.size(); ++i) {
        Impl::Seq& s = *m.seqs[i];
        if (s.dead || s.fresh) continue;
        m.advance(s, seconds);
    }
    std::erase_if(m.seqs, [](const std::unique_ptr<Impl::Seq>& s) { return s->dead; });
    if (m.seqs.empty()) m.everyone_out(nullptr);
    // Eigene Meldungen nicht wieder lesen; das eigene ScriptSignal "launch_v" passt auf keine Marke oben.
    m.cursor = m.events.next_seq();
}

void SequencePlayer::board_strike_team() {
    // Without a formation the places are just the team, in its order.
    for (const TeamPlace& p : strike_team_places(impl_->units, {.position = {}, .facing = {0.0f, 1.0f, 0.0f}})) {
        game::units::Unit* u = impl_->units.find(p.id);
        if (u->has(game::units::UnitHidden | game::units::UnitAsleep)) continue;
        u->flags |= game::units::UnitHidden | game::units::UnitAsleep;
        impl_->aboard.push_back(u->id);
    }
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

}  // namespace restta::mission
