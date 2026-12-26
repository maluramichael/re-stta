// SSDropShipLeave (class 0xf4, ssdropship_leave_message_50f730): when the door of the landing dropship opens, the
// sequence is paused (rate 0) and the strike team leaves the ship one by one, a soldier every 0.8 s (0x55c330) at one
// of the two doors in turn (0x24b: placed there, looking out), who then walks (0x266) to his place in the formation
// "launch_v" 32 m (default of field +0x60) in front of the doors, offsets times 1.2. 2 s (0x55c358) after the last one
// the sequence runs on and the camera goes back to the team, so it never follows the take-off past the edge of the map.
#include "mission/sequence_player_impl.h"

#include "core/log.h"
#include "mission/commands.h"

#include <algorithm>
#include <cmath>

namespace restta::mission {

namespace units = game::units;

namespace {

constexpr double kDisembarkStep = 0.8;
constexpr double kDisembarkTail = 2.0;
constexpr float kDisembarkDistance = 32.0f;

// The child nodes "DL" and "DR" of the ship models and the direction of "DL" (spw_find_named_child 0x541a60, callbacks
// 0x514010 and 0x516e40), in m in the model, where -y is the nose. Rest positions of ds10.pdo and dropship.pdo.
struct ShipDoors {
    vec3 left, right, out;
};
constexpr ShipDoors kDs10Doors{{-3.37f, -3.93f, 1.59f}, {3.58f, -3.95f, 1.60f}, {0.129f, -0.992f, 0.0f}};
constexpr ShipDoors kDropShipDoors{{2.17f, 1.35f, 1.61f}, {-2.51f, 1.27f, 1.57f}, {0.0f, -1.0f, 0.0f}};

// Like game::units::unit_model_to_world: turned about z by yaw + 90 degrees.
vec3 turned(vec3 v, float yaw) {
    const float c = std::cos(yaw + sequence_detail::kHalfPi), n = std::sin(yaw + sequence_detail::kHalfPi);
    return {c * v.x - n * v.y, n * v.x + c * v.y, v.z};
}

}  // namespace

// The door of a ship opens. With the team aboard it gets out, else the camera only holds as long as the class of the
// original would (RST-5916).
void SequencePlayer::Impl::disembark(Seq& s, Object& o, std::string_view command) {
    if (s.leaving) return;
    if (!aboard.empty()) {
        start_leaving(s, o, command);
        return;
    }
    if (!o.camera_lock) return;
    o.camera_lock = false;
    size_t team = 0;
    units.for_each([&team](const units::Unit& u) {
        if (u.platoon_slot >= 0 && u.alive()) ++team;
    });
    s.camera_release = static_cast<double>(team) * kDisembarkStep + kDisembarkTail;
}

void SequencePlayer::Impl::start_leaving(Seq& s, Object& o, std::string_view command) {
    const units::Unit* ship = units.find(o.unit);
    if (!ship) {
        everyone_out(nullptr);
        return;
    }
    const ShipDoors& d = command == "DoorOpen" ? kDs10Doors : kDropShipDoors;
    const vec3 out = turned(d.out, ship->yaw);
    Leaving l;
    l.doors = {ship->position + turned(d.left, ship->yaw), ship->position + turned(d.right, ship->yaw)};
    l.yaw = std::atan2(out.y, out.x);
    l.object = static_cast<size_t>(&o - s.objects.data());
    l.rate = s.rate;
    const vec3 centre = (l.doors[0] + l.doors[1]) * 0.5f + out * kDisembarkDistance;
    if (hooks.team_places)
        for (const auto& [id, place] : hooks.team_places(centre, out))
            if (std::find(aboard.begin(), aboard.end(), id) != aboard.end()) l.team.push_back({id, place});
    // Whoever the formation has no place for walks to where he stood.
    for (const units::UnitId id : aboard) {
        const bool placed = std::any_of(l.team.begin(), l.team.end(), [id](const Passenger& p) { return p.id == id; });
        if (const units::Unit* u = units.find(id); u && !placed) l.team.push_back({id, u->position});
    }
    s.leaving = std::move(l);
    s.rate = 0.0;
    log::info("Strike-Team steigt aus: %zu Soldaten, Sequenz %s angehalten", s.leaving->team.size(), s.path.c_str());
}

// Out of the ship; false if there is nobody left to move.
bool SequencePlayer::Impl::step_out(units::UnitId id) {
    std::erase(aboard, id);
    units::Unit* u = units.find(id);
    if (!u || !u->alive()) return false;
    u->flags &= ~static_cast<uint32_t>(units::UnitHidden | units::UnitAsleep);
    return true;
}

void SequencePlayer::Impl::leave_tick(Seq& s, double seconds) {
    Leaving& l = *s.leaving;
    l.timer += seconds;
    if (l.next < l.team.size()) {
        if (l.timer <= kDisembarkStep) return;
        l.timer = 0.0;
        const Passenger p = l.team[l.next];
        vec3 door = l.doors[l.next++ % 2];
        if (!step_out(p.id)) return;
        if (hooks.ground)
            if (const auto z = hooks.ground(door.x, door.y)) door.z = *z;
        units.find(p.id)->place(door, l.yaw);
        Command cmd;
        cmd.kind = CommandKind::Move;
        cmd.units = {p.id};
        cmd.point = p.place;
        cmd.from_player = false;
        (void)apply_command(units, cmd, order_serial, &events);
        return;
    }
    if (l.timer <= kDisembarkTail) return;
    s.rate = l.rate;
    if (l.object < s.objects.size() && s.objects[l.object].camera_lock) {
        s.objects[l.object].camera_lock = false;
        camera(s, std::nullopt);
    }
    s.leaving.reset();
    log::info("Strike-Team ausgestiegen, Sequenz %s läuft weiter", s.path.c_str());
}

// The sequence ends before the team is out: whoever is still aboard stands at his place at once.
void SequencePlayer::Impl::everyone_out(Seq* s) {
    if (s && s->leaving) {
        for (size_t i = s->leaving->next; i < s->leaving->team.size(); ++i) {
            const Passenger& p = s->leaving->team[i];
            if (step_out(p.id)) units.find(p.id)->place(p.place, s->leaving->yaw);
        }
        s->leaving.reset();
    }
    while (!aboard.empty()) (void)step_out(aboard.back());
}

}  // namespace restta::mission
