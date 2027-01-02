// Schritte der Sequenzklassen beim Anlegen (Nachricht 1) und am Ende der Sequenz (mission/sequence_class_table.h;
// Belege im Kopf von sequence_player.cpp und in sequence_class_table.cpp).
#include "mission/commands.h"
#include "mission/sequence_player_impl.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace restta::mission {

namespace units = game::units;
using game::EventKind;
using game::GameEvent;
using sequence_detail::kHalfPi;
using sequence_detail::kNoComponent;

namespace {

constexpr std::string_view kLaunchSignal = "launch_v";  // wie scripts::kSignalLaunch (c1m1a.h)

// Schritte, die ohne Eintrag der Sequenz auskommen; alle anderen brauchen ihn.
bool needs_component(SequenceStepKind kind) {
    return kind != SequenceStepKind::Message && kind != SequenceStepKind::Pause &&
           kind != SequenceStepKind::TeamPoints && kind != SequenceStepKind::SpawnAt &&
           kind != SequenceStepKind::Sound && kind != SequenceStepKind::Order;
}

}  // namespace

units::UnitId SequencePlayer::Impl::spawn(const SpawnRequest& req, vec3 pos, float yaw, const std::string& what) {
    const units::UnitId id = hooks.spawn ? hooks.spawn(req) : units::kNoUnit;
    if (units::Unit* u = units.find(id))
        u->place(pos, yaw);  // genau auf den Eintrag (0xc15), nicht auf den Boden
    else
        once("spawn:" + what, "Sequenz: " + what + " nicht angelegt");
    return id;
}

// Statist: Einheit wie im Original (dispatch_113 für den Spieler), aber nicht wählbar und ohne Schaden, damit die
// Fahrt keine Verluste erzeugt (ABWEICHUNG).
void SequencePlayer::Impl::make_extra(units::UnitId id) {
    if (units::Unit* u = units.find(id)) {
        u->flags |= units::UnitNoSelect | units::UnitScripted | units::UnitInvulnerable;
        // 0x503ace and 0x50afc9 clear the grid bit on Terran extras. The bridge rock is just a model.
        if (u->kind != units::UnitKind::Object) u->flags |= units::UnitPassable;
    }
}

void SequencePlayer::Impl::spawn_step(Seq& s, const SequenceStep& st, const StepRun& run) {
    Object& o = run.object;
    const size_t ci = run.comp;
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
    if (run.phase != StepPhase::End && !door) bind_unit(s, ci, id);
    if (st.message) push_message({st.message, st.b, id, s.comps[ci].pos}, std::string(o.cls->name));
}

void SequencePlayer::Impl::run_step(Seq& s, Object& o, const SequenceStep& st, StepPhase phase) {
    size_t ci = kNoComponent;
    if (st.component == "@")
        ci = o.comp;
    else if (!st.component.empty())
        ci = component(s, st.component);
    if (needs_component(st.kind) && ci == kNoComponent) {
        once("step:" + s.path + ":" + std::string(st.component),
             "Sequenz " + s.path + ": Eintrag [" + std::string(st.component) + "] fehlt");
        return;
    }
    const units::UnitId arg = s.args[static_cast<size_t>(st.b == 1 ? 1 : 0)];
    switch (st.kind) {
        case SequenceStepKind::Message:
            push_message({st.message, st.b, phase == StepPhase::End && ci == kNoComponent ? s.args[0] : units::kNoUnit,
                          ci != kNoComponent ? s.comps[ci].pos : vec3{}},
                         std::string(o.cls->name));
            break;
        case SequenceStepKind::Spawn:
            spawn_step(s, st, {o, ci, phase});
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
        case SequenceStepKind::TeamPoints:
            bind_team_points(s);
            break;
        case SequenceStepKind::Launch:
            launch(s, ci);
            break;
        case SequenceStepKind::Pause:
            s.rate = 0.0;
            break;
        case SequenceStepKind::RemoveBound:
            if (s.comps[ci].actor) remove_unit(s.comps[ci].bound);
            break;
        case SequenceStepKind::SpawnAt:
            spawn_at(o, st);
            break;
        case SequenceStepKind::Sound:
            if (hooks.play_effect) hooks.play_effect(st.sound, st.position);
            break;
        case SequenceStepKind::Order:
            order_placed(o, st);
            break;
    }
}

// Soldaten des Strike-Teams nach Platz p an die Komponente "Point%02d" (p + 1).
void SequencePlayer::Impl::bind_team_points(Seq& s) {
    std::vector<std::pair<int, units::UnitId>> team;
    units.for_each([&](const units::Unit& u) {
        const int place = strike_team_place(u);
        if (u.alive() && u.has(units::UnitStrikeTeam) && place >= 0 && place < 21) team.emplace_back(place, u.id);
    });
    for (const auto& [place, id] : team) {
        char name[24];
        std::snprintf(name, sizeof name, "Point%02d", place + 1);  // Zeiger ab 0x5894a0
        bind_unit(s, component(s, name), id);
    }
}

// Strike-Team an der Komponente absetzen.
void SequencePlayer::Impl::launch(const Seq& s, size_t ci) {
    GameEvent e;
    e.kind = EventKind::ScriptSignal;
    e.text = std::string(kLaunchSignal);  // dispatch_133_497b60 mit "launch_v" 0x57513c
    e.pos = s.comps[ci].pos;
    events.push(std::move(e));
}

void SequencePlayer::Impl::spawn_at(Object& o, const SequenceStep& st) {
    SpawnRequest req;
    req.type = static_cast<units::TypeId>(st.type);
    req.side = units::Side::Computer;
    req.position = st.position;
    req.yaw = std::atan2(st.facing.y, st.facing.x);
    o.placed = spawn(req, st.position, req.yaw, std::string(o.cls->name) + " Typ");
}

// Marschbefehl 0x266 der zuletzt mit SpawnAt angelegten Einheit.
void SequencePlayer::Impl::order_placed(const Object& o, const SequenceStep& st) {
    if (o.placed == units::kNoUnit) return;
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {o.placed};
    cmd.point = st.position;
    cmd.from_player = false;
    (void)apply_command(units, cmd, order_serial, &events);
}

}  // namespace restta::mission
