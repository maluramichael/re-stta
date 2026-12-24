// Befehl 8 der Skriptsequenzen: 0xc14 an ein Objekt, Wirkung je Fall der Klasse (mission/sequence_class_table.h;
// Belege im Kopf von sequence_player.cpp und an den Einträgen in sequence_class_table.cpp).
#include "core/files.h"
#include "core/log.h"
#include "data/scan.h"
#include "mission/sequence_player_impl.h"

#include <string>
#include <utility>

namespace restta::mission {

namespace units = game::units;
using game::EventKind;
using game::GameEvent;
using sequence_detail::kHalfPi;
using sequence_detail::kNoComponent;

namespace {

constexpr float kDegrees = 0.0174532924f;  // 0x55c368
constexpr size_t kMaxExtras = 20;          // C2M3Terran hält höchstens 20 Statisten (0x503800 Fall 9)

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

// Zustandsname der Sequenz ("running running", "communicating normal", "Salute") auf die Animationen der Engine.
// ABWEICHUNG: Das Original kennt Zustand und Animation getrennt (state_name_index_427880, anim_name_index_427990).
units::UnitAnim anim_of(const std::string& state) {
    if (files::iequals(state, "running") || files::iequals(state, "run")) return units::UnitAnim::Run;
    if (files::iequals(state, "walking") || files::iequals(state, "walk")) return units::UnitAnim::Walk;
    if (files::iequals(state, "idle") || files::iequals(state, "normal") || files::iequals(state, "stationary"))
        return units::UnitAnim::Idle;
    return units::UnitAnim::Special;
}

// SSDropShipLeave (class 0xf4, 0x50f730): one unit leaves every 0.8 s (0x55c330), 2 s (0x55c358) after the last one the
// class ends.
constexpr double kDisembarkStep = 0.8;
constexpr double kDisembarkTail = 2.0;

}  // namespace

void SequencePlayer::Impl::command(Seq& s, CommandCall c) {
    c.where = c.object->unit != units::kNoUnit ? object_position(s, *c.object) : s.comps[c.comp].pos;
    if (c.entry->sound >= 0 && hooks.play_effect) hooks.play_effect(c.entry->sound, c.where);
    c.words = words(c.value);
    if (!ship_command(s, c)) actor_command(s, c);
}

// Fälle der Schiffe und Objekte; false, wenn der Fall zu actor_command gehört.
bool SequencePlayer::Impl::ship_command(Seq& s, const CommandCall& c) {
    Object& o = *c.object;
    const SequenceCommandEntry& e = *c.entry;
    switch (e.action) {
        case SequenceAction::None:
        case SequenceAction::Sound:
            break;
        case SequenceAction::Unsupported:
            once("unsupported:" + o.cls_name + ":" + c.name,
                 "Sequenz: " + o.cls_name + " " + c.name + " nicht umgesetzt");
            break;
        case SequenceAction::CreateObject:
            create_model(s, c.comp, o, {first_word(c.value), e.text});
            break;
        case SequenceAction::DestroyObject: {
            const units::UnitId id = find_model(s, first_word(c.value));
            if (id != units::kNoUnit) remove_unit(id);
            break;
        }
        case SequenceAction::Die:
            if (o.cls->dropship) unbind_model(s, o.unit);  // entries_clear_bit1_by_key_51cba0 (Fall 11 in 0x512180)
            end_object(s, o);
            break;
        case SequenceAction::NotDestroy:
            o.destroy = false;
            break;
        case SequenceAction::DropshipLanded:
            push_landed(EventKind::DropshipLanded, c);  // 0x915
            break;
        case SequenceAction::BoatLanded:
            push_landed(EventKind::RetrievalBoatLanded, c);  // 0x917
            log::info("Sequenz %s: Rückholboot gelandet (%.1f, %.1f, %.1f)", s.path.c_str(), c.where.x, c.where.y,
                      c.where.z);
            break;
        case SequenceAction::CameraLock:
            camera_lock(s, c);
            break;
        case SequenceAction::Disembark:
            disembark(s, o);
            break;
        case SequenceAction::CameraTrack:
            if (!c.words.empty()) take_camera(s, o, c.words.front());
            break;
        case SequenceAction::Collapse:
            if (e.collapse) collapses.start(units, hooks, {s.args[0], *e.collapse, events.tick()});
            break;
        case SequenceAction::Message:
            push_message({e.message, 0, s.comps[c.comp].bound, c.where}, c.name);
            break;
        case SequenceAction::CreateModel:
            create_bound_model(s, c);
            break;
        case SequenceAction::Pause:
            s.rate = 0.0;  // field30_exchangef_51cbf0(Sequenz, 0)
            log::info("Sequenz angehalten: %s (Kennung %d)", s.path.c_str(), s.id);
            break;
        default:
            return false;
    }
    return true;
}

// Fälle der Darsteller, Statisten und Türen.
void SequencePlayer::Impl::actor_command(Seq& s, const CommandCall& c) {
    const SequenceCommandEntry& e = *c.entry;
    switch (e.action) {
        case SequenceAction::Anim:
            anim(s, c);
            break;
        case SequenceAction::BindArg:
            if (!c.words.empty()) bind_unit(s, component(s, c.words.front()), s.args[0]);
            break;
        case SequenceAction::BindFixed:
            bind_unit(s, component(s, e.text), s.args[0]);
            if (e.message) push_message({e.message, 0, s.args[0], c.where}, c.name);
            break;
        case SequenceAction::ReleaseFixed:
            if (const size_t at = component(s, e.text); at != kNoComponent) unbind_actor(s, at);
            break;
        case SequenceAction::ReleaseState:  // 0x27f
            release_state(s);
            break;
        case SequenceAction::SetActorPos:
            set_actor_pos(s, c);
            break;
        case SequenceAction::RestoreActorPos:
            if (units::Unit* u = units.find(s.args[0]); u && c.object->has_saved)
                u->place(c.object->saved_pos, c.object->saved_yaw);
            break;
        case SequenceAction::Hide:
            hide(s, c);
            break;
        case SequenceAction::CreateUnit:  // 0x503800 Fall 9: "%s %s" Typ und Eintrag
            create_unit(s, c);
            break;
        case SequenceAction::DestroyExtra:
            destroy_extra(s, c);
            break;
        case SequenceAction::RemoveUnit:
            if (s.comps[c.comp].actor) remove_unit(s.comps[c.comp].bound);
            break;
        case SequenceAction::LockGround:  // Fall 11, ebenfalls nur mit zwei Wörtern
            lock_ground(s, c);
            break;
        case SequenceAction::DoorOpen:
        case SequenceAction::DoorClose:
            door(s, c);
            break;
        case SequenceAction::Unbind:
            if (s.comps[c.comp].actor)
                unbind_actor(s, c.comp);
            else
                s.comps[c.comp].bound = units::kNoUnit;
            break;
        default:
            break;
    }
}

void SequencePlayer::Impl::push_landed(game::EventKind kind, const CommandCall& c) {
    GameEvent ev;
    ev.kind = kind;
    ev.unit = c.object->unit;
    ev.pos = c.where;
    events.push(std::move(ev));
}

void SequencePlayer::Impl::camera_lock(Seq& s, const CommandCall& c) {
    Object& o = *c.object;
    // "%f %f %f %f %f %f [%s]" (0x588460, DS10 0x58a514), ohne sechs Zahlen (30, 34, 40) ohne Winkel.
    // Die drei Winkel in Grad (0x55c368).
    float v[6] = {30.0f, 34.0f, 40.0f, 0.0f, 0.0f, 0.0f};
    float r[6] = {};
    data::Scanner sc(c.value);
    for (float& x : r) sc.space().f32(x);
    const bool six = sc.fields() == 6;
    if (six)
        for (int i = 0; i < 6; ++i) v[i] = r[i];
    o.lock_offset = {v[0], v[1], v[2]};
    o.lock_yaw = v[3] * kDegrees;
    o.lock_pitch = v[5] * kDegrees;
    // ORIGINAL: Gefolgt wird erst, wenn der Eintrag (Vorgabe "Camera" 0x58a344) vorhanden ist; die
    // Sequenzen von Kapitel 2 und 3 haben ihn nicht und schalten darum mit CameraTrack ein.
    take_camera(s, o, six && c.words.size() >= 7 ? std::string_view(c.words[6]) : std::string_view("Camera"));
}

// Modell e.text anlegen und an den Eintrag des Befehls binden (EndTacF).
void SequencePlayer::Impl::create_bound_model(Seq& s, const CommandCall& c) {
    const size_t ci = c.comp;
    SpawnRequest req;
    req.model = std::string(c.entry->text);
    req.side = units::Side::Computer;
    req.position = s.comps[ci].pos;
    req.yaw = component_yaw(s, ci);
    req.flags = units::UnitNoSelect;
    const units::UnitId id = spawn(req, s.comps[ci].pos, req.yaw, req.model);
    if (id == units::kNoUnit) return;
    c.object->extras.push_back({id, ci});
    if (!s.comps[ci].actor) s.comps[ci].bound = id;  // +0x8c, Bit 2
    s.comps[ci].camera = false;
}

void SequencePlayer::Impl::anim(Seq& s, const CommandCall& c) {
    const std::vector<std::string>& w = c.words;
    // "zustand animation [Komponente]"; ohne Argumente der Name des Befehls (Salute).
    const size_t at = argument_component(s, w, 2, c.comp);
    const units::UnitAnim want = anim_of(w.empty() ? c.name : w.front());
    Comp& comp = s.comps[at];
    // Nur die Einheit des Eintrags (+0x90); der Befehl ohne Argumente meint den ersten Darsteller (Salute).
    units::Unit* u = units.find(comp.actor ? comp.bound : (w.empty() ? s.args[0] : units::kNoUnit));
    if (!u || !u->alive()) return;
    u->set_anim(want, events.tick());
    if (comp.actor) {
        comp.anim = want;
        comp.anim_since = u->anim_since_tick;
    }
}

// Darsteller zurück in Ruhe (0x27f).
void SequencePlayer::Impl::release_state(Seq& s) {
    for (Comp& c : s.comps)
        if (c.actor && c.bound == s.args[0]) c.anim.reset();
    if (units::Unit* u = units.find(s.args[0]); u && u->alive()) u->set_anim(units::UnitAnim::Idle, events.tick());
}

void SequencePlayer::Impl::set_actor_pos(const Seq& s, const CommandCall& c) {
    vec3 p;
    data::Scanner sc(c.value);
    sc.space().f32(p.x).space().f32(p.y).space().f32(p.z);
    if (units::Unit* u = units.find(s.args[0]); u && sc.fields() == 3) u->place(p, u->yaw);
}

void SequencePlayer::Impl::hide(Seq& s, const CommandCall& c) {
    const std::vector<std::string>& w = c.words;
    // ORIGINAL: 0x503800 Fall 5 verlangt zwei Wörter ("%s %s"); "true" ohne Eintrag bleibt ohne Wirkung.
    const size_t at = w.size() >= 2 ? component(s, w[1]) : kNoComponent;
    units::Unit* u = at != kNoComponent && s.comps[at].actor ? units.find(s.comps[at].bound) : nullptr;
    if (!u) return;
    if (is_on(w.front())) {
        if (!u->has(units::UnitHidden)) s.hidden.push_back(u->id);
        u->flags |= units::UnitHidden;
    } else {
        u->flags &= ~static_cast<uint32_t>(units::UnitHidden);
        std::erase(s.hidden, u->id);
    }
}

void SequencePlayer::Impl::create_unit(Seq& s, const CommandCall& c) {
    const std::vector<std::string>& w = c.words;
    Object& o = *c.object;
    if (w.size() < 2 || o.extras.size() >= kMaxExtras) return;
    const size_t at = component(s, w[1]);
    if (at == kNoComponent) return;
    SpawnRequest req;
    req.type_name = w[0];
    req.side = units::Side::Human;
    req.position = s.comps[at].pos;
    req.yaw = -kHalfPi;
    const units::UnitId id = spawn(req, s.comps[at].pos, req.yaw, req.type_name);
    if (id == units::kNoUnit) return;
    make_extra(id);
    o.extras.push_back({id, at});
    bind_unit(s, at, id);
}

void SequencePlayer::Impl::destroy_extra(const Seq& s, const CommandCall& c) {
    const size_t at = argument_component(s, c.words, 0, c.comp);
    std::vector<units::UnitId> gone;
    for (const Extra& x : c.object->extras)
        if (x.comp == at) gone.push_back(x.unit);
    for (const units::UnitId id : gone) remove_unit(id);
}

void SequencePlayer::Impl::lock_ground(Seq& s, const CommandCall& c) {
    const std::vector<std::string>& w = c.words;
    if (w.size() < 2) return;
    if (const size_t at = component(s, w[1]); at != kNoComponent) s.comps[at].lock_ground = is_on(w.front());
}

void SequencePlayer::Impl::door(const Seq& s, const CommandCall& c) {
    const SequenceCommandEntry& e = *c.entry;
    units::UnitId id = s.args[1];
    if (!e.text.empty()) {
        const units::Unit* named = units.find_label(e.text);
        id = named ? named->id : units::kNoUnit;
    }
    if (units::Unit* u = units.find(id))
        u->set_anim(e.action == SequenceAction::DoorOpen ? units::UnitAnim::Special : units::UnitAnim::Idle,
                    events.tick());
}

// Eintrag aus dem Wort at der Argumente, sonst der Eintrag des Befehls.
size_t SequencePlayer::Impl::argument_component(const Seq& s, const std::vector<std::string>& w, size_t at, size_t ci) {
    if (at >= w.size()) return ci;
    const size_t i = component(s, w[at]);
    return i == kNoComponent ? ci : i;
}

// The original pauses the sequence while the strike team leaves the ship and gives the camera back when the last one is
// out (0x50f730 message 2: 0xc1a to the ship clears the follow flag +0x90). So the camera never sees the take-off,
// which would carry it past the edge of the map. DEVIATION: the sequence runs on and the team stands there already;
// only the camera holds for the same time.
void SequencePlayer::Impl::disembark(Seq& s, Object& o) const {
    if (!o.camera_lock) return;
    o.camera_lock = false;
    size_t team = 0;
    units.for_each([&team](const units::Unit& u) {
        if (u.platoon_slot >= 0 && u.alive()) ++team;
    });
    s.camera_release = static_cast<double>(team) * kDisembarkStep + kDisembarkTail;
}

// Der Eintrag gibt die Kamera ab, das Objekt führt sie (0x636/0x62c, +0x90 = 1); ohne Eintrag nichts.
void SequencePlayer::Impl::take_camera(Seq& s, Object& o, std::string_view name) {
    const size_t cam = component(s, name);
    if (cam == kNoComponent) return;
    s.comps[cam].camera = false;
    s.camera_release = 0.0;
    o.camera_lock = true;
}

}  // namespace restta::mission
