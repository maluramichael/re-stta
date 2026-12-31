// The brain bug's chariots and its mind control (brain_message_440190, chariot_message_443c90;
// docs/engine/bug-flight.md has the addresses and what is left out).
#include "ai/bug_ai.h"

#include "core/log.h"
#include "game/units/presence.h"
#include "game/weapons.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace restta::ai {

using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;

namespace {

constexpr int kEscorts = 10;                  // patrol zone of the brain: at most ten members (0x43eb90)
constexpr float kEscortZone = 20.0f;          // its radius, also the radius of the swarm's node
constexpr float kReportExtra = 3.0f;          // 0x55c340: a chariot is at its brain within the radii plus this
constexpr float kHoleArrive = 3.0f;           // assumption: this close it is in the hole
constexpr double kThinkSeconds = 0.2;         // message 0x213 (assumption: the think interval of the other bugs)
constexpr double kVisitSeconds = 10.0;        // timer 6
constexpr double kRememberSeconds = 15.0;     // 0x55c4e4
constexpr size_t kRememberMax = 25;           // slots at +0x234
constexpr size_t kSwarmMax = 6;               //
constexpr float kRallyDistance = 10.0f;       // assumption: the swarm's node "near the brain towards the cluster"
constexpr float kClusterRadiusSq = 400.0f;    // cluster_collect_441540
constexpr double kClipFallbackSeconds = 1.0;  // without models (tests)
constexpr int kPossessSound = 0x298;          // brainpsi.wav

// select_group_member_43e2e0: only the mobile infantry (types 0x7a, 0x7b).
bool can_be_possessed(const Unit& u) {
    return (u.type == 0x7a || u.type == 0x7b) && !u.possessed;
}

// Its order of choice: behaviour first (struct +0x64, assumption: the more aggressive the higher), then the weapon.
int choice_of(const Unit& u) {
    constexpr int kBehaviour[] = {1, 0, 2, 3};  // Normal, Stealth, Aggressive, Berserk
    constexpr TypeId kWeapons[] = {0x9e, 0x9f, 0xaa, 0xab, 0xac, 0xad};
    int weapon = 0;
    for (const auto& w : u.weapons)
        for (int i = 0; i < 6; ++i)
            if (w.type == kWeapons[i]) weapon = std::max(weapon, i + 1);
    return kBehaviour[static_cast<size_t>(u.behaviour)] * 8 + weapon;
}

bool is_enemy(const Unit& brain, const Unit& o) {
    return can_be_target(o) && game::units::hostile(brain, o) && o.kind != UnitKind::Object &&
           !excluded_target_type(o.type);
}

float dist(vec3 a, vec3 b) {
    const vec3 d = b - a;
    return std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
}

// The best cluster of enemies (cluster_collect_441540, entry_weights_4417d0): the more and the farther, the better;
// within 20 m of the brain the weight is not positive.
std::optional<vec3> best_cluster(const UnitList& units, const Unit& brain) {
    struct Cluster {
        vec3 centre;
        float weight = 0.0f;
    };
    std::vector<Cluster> clusters;
    units.for_each([&](const Unit& o) {
        if (!o.alive() || !is_enemy(brain, o) || game::WeaponSystem::sight_factor(o) < 0.2f) return;
        auto it = std::find_if(clusters.begin(), clusters.end(), [&](const Cluster& c) {
            const vec3 d = o.position - c.centre;
            return d.x * d.x + d.y * d.y + d.z * d.z <= kClusterRadiusSq;
        });
        if (it == clusters.end()) it = clusters.insert(clusters.end(), Cluster{o.position});
        it->weight += game::units::presence_weight(o) * game::WeaponSystem::sight_factor(o);
    });
    std::optional<vec3> best;
    float best_weight = 0.0f;
    for (const Cluster& c : clusters) {
        const float d = dist(brain.position, c.centre);
        const float w = d > 0.0f ? c.weight * (1.0f - kEscortZone / d) : 0.0f;
        if (w > best_weight) {
            best_weight = w;
            best = c.centre;
        }
    }
    return best;
}

std::optional<vec3> nearest(const std::vector<vec3>& points, vec3 from) {
    std::optional<vec3> best;
    for (const vec3& p : points)
        if (!best || dist(from, p) < dist(from, *best)) best = p;
    return best;
}

void prune(std::vector<UnitId>& ids, const UnitList& units) {
    std::erase_if(ids, [&](UnitId id) {
        const Unit* u = units.find(id);
        return !u || !u->alive();
    });
}

// Escorts and swarm without the dead, soldiers forgotten after their time.
void forget_lost(const UnitList& units, Hive& h) {
    prune(h.escorts, units);
    prune(h.swarm, units);
    for (auto& k : h.known) k.second -= kThinkSeconds;
    std::erase_if(h.known, [&](const auto& k) {
        const Unit* o = units.find(k.first);
        return !(k.second > 0.0f) || !o || !o->alive();
    });
}

}  // namespace

void BugAi::send(game::EventQueue& events, Unit& u, BugBrain& b, vec3 point) {
    if (game::units::distance_xy(b.home, point) < params_.repath_distance) return;
    b.home = point;
    b.wander_left_ms = 0;
    if (b.target == kNoUnit) order(events, u, b, {OrderKind::Move, point, kNoUnit});
}

void BugAi::chariot_step(UnitList& units, game::EventQueue& events, Unit& u, BugBrain& b) {
    u.target = kNoUnit;  // no weapon: it sees, it never fights
    const Unit* brain = b.master != kNoUnit ? units.find(b.master) : nullptr;
    if (!brain || !brain->alive()) {
        wander(events, u, b);
        return;
    }
    // A run to the brain goes on after the chariot has lost sight of the enemy.
    if (b.report == kNoUnit) {
        if (b.target == kNoUnit)
            b.reported = kNoUnit;
        else if (b.target != b.reported)
            b.report = b.target;
    }
    if (b.communicate_left > 0.0f) {
        b.communicate_left -= elapsed_s_;
        if (b.communicate_left > 0.0f) return;
        u.set_anim(UnitAnim::Idle, tick_);
        // 0x316: the zone is alerted, the brain has heard of the enemy.
        if (auto it = brains_.find(b.master); it != brains_.end() && it->second.hive) {
            Hive& h = *it->second.hive;
            h.alerted = true;
            std::erase_if(h.known, [&](const auto& k) { return k.first == b.report; });
            if (h.known.size() < kRememberMax) h.known.emplace_back(b.report, kRememberSeconds);
        }
        b.reported = b.report;
        b.report = kNoUnit;
    }
    if (b.report != kNoUnit) {
        // follow_target_fc_438810: run to the brain, stop, "communicate".
        b.state = BugAiState::Approach;
        if (game::units::distance_xy(u.position, brain->position) > u.radius + brain->radius + kReportExtra) {
            order(events, u, b, {OrderKind::Move, brain->position, kNoUnit});
            return;
        }
        order(events, u, b, {OrderKind::Stop, u.position, kNoUnit});
        b.communicate_left = clip_time(u, "communicate");
        u.set_anim(UnitAnim::Special, tick_);
        return;
    }
    wander(events, u, b);
}

void BugAi::run_hives(UnitList& units, game::EventQueue& events) {
    // follow_target_30_437e80: at its hole the bug is deleted (message 0x114).
    if (world_.remove)
        for (const auto& [id, b] : brains_) {
            const Unit* u = b.going_home ? units.find(id) : nullptr;
            if (u && u->alive() && game::units::distance_xy(u->position, b.home) <= kHoleArrive) world_.remove(id);
        }
    // std::map: the chariots spawned here are inserted without moving the other entries.
    for (auto& [id, b] : brains_) {
        if (!b.hive) continue;
        const Unit* u = units.find(id);
        if (!u || !u->alive()) {
            disband(units, events, *b.hive);
            b.hive.reset();
        } else if (!u->has(game::units::UnitScripted | game::units::UnitAsleep | game::units::UnitHidden)) {
            run_hive(units, events, id, *b.hive);
        }
    }
}

void BugAi::listen(const UnitList& units, const Unit& brain, Hive& h) const {
    // send_362_to_targets_43e230: the brain and the bugs that serve it pass every enemy they see on.
    std::vector<std::pair<const Unit*, float>> ears{{&brain, sight_of(brain)}};
    for (const auto* ids : {&h.escorts, &h.swarm})
        for (const UnitId id : *ids)
            if (const Unit* u = units.find(id)) {
                // Not sight_of: a served bug hears with 15 m, a tanker too.
                const game::BugRules* r = rules_of(u->type);
                const float range = r && r->detection ? *r->detection : params_.sight_range;
                ears.emplace_back(u, range * u->factors.of(game::units::UnitStat::Sight));
            }
    units.for_each([&](const Unit& o) {
        if (!o.alive() || !is_enemy(brain, o)) return;
        const bool heard = std::any_of(ears.begin(), ears.end(), [&](const auto& ear) {
            return dist(ear.first->position, o.position) < ear.second * game::WeaponSystem::sight_factor(o) &&
                   (!los_ || los_(*ear.first, o));
        });
        if (!heard) return;
        auto it = std::find_if(h.known.begin(), h.known.end(), [&](const auto& k) { return k.first == o.id; });
        if (it != h.known.end())
            it->second = kRememberSeconds;
        else if (h.known.size() < kRememberMax)
            h.known.emplace_back(o.id, kRememberSeconds);
    });
}

double BugAi::clip_time(const Unit& u, const char* clip) const {
    const double length = world_.clip_seconds ? world_.clip_seconds(u, clip) : 0.0f;
    return length > 0.0 ? length : kClipFallbackSeconds;
}

// nearest_entry_assign_441cc0: one more bug per think, only from the hole nearest to the brain.
Unit* BugAi::draft_bug(UnitList& units, const Unit& brain) const {
    const UnitId hole = world_.nearest_hole ? world_.nearest_hole(brain.position) : kNoUnit;
    if (hole == kNoUnit) return nullptr;
    Unit* draft = nullptr;
    units.for_each([&](Unit& o) {
        if (o.kind != UnitKind::Bug || !o.alive() || o.airborne || o.owner != hole) return;
        if (o.type == kChariotBugType || o.type == kWorkerBugType || is_brain_type(o.type)) return;
        if (o.has(game::units::UnitScripted | game::units::UnitAsleep | game::units::UnitHidden)) return;
        const auto it = brains_.find(o.id);
        if (it == brains_.end() || it->second.master != kNoUnit) return;
        if (!draft || dist(brain.position, o.position) < dist(brain.position, draft->position)) draft = &o;
    });
    return draft;
}

void BugAi::run_swarm(UnitList& units, game::EventQueue& events, const Unit& brain, Hive& h) {
    if (h.swarm.empty()) h.attacking = false;
    const std::optional<vec3> cluster = best_cluster(units, brain);
    if (!cluster || (h.swarm.empty() && !h.alerted)) return;
    if (!h.attacking) {
        const vec3 to = *cluster - brain.position;
        const float len = std::sqrt(to.x * to.x + to.y * to.y);
        const float k = len > 0.0f ? kRallyDistance / len : 0.0f;
        const vec3 rally{brain.position.x + to.x * k, brain.position.y + to.y * k, brain.position.z};
        Unit* draft = h.swarm.size() < kSwarmMax ? draft_bug(units, brain) : nullptr;
        if (draft) {
            brains_.at(draft->id).master = brain.id;
            h.swarm.push_back(draft->id);
        }
        // entry_update_441bd0: it moves off only with all six places filled and gathered.
        bool there = h.swarm.size() == kSwarmMax;
        for (const UnitId id : h.swarm) {
            Unit* u = units.find(id);
            send(events, *u, brains_.at(id), rally);
            there = there && game::units::distance_xy(u->position, rally) <= kEscortZone;
        }
        h.attacking = there;
    }
    if (h.attacking)
        for (const UnitId id : h.swarm) send(events, *units.find(id), brains_.at(id), *cluster);
}

void BugAi::run_hive(UnitList& units, game::EventQueue& events, UnitId brain_id, Hive& h) {
    Unit* brain = units.find(brain_id);
    if (h.psy_left > 0.0f) {
        h.psy_left -= elapsed_s_;
        if (!(h.psy_left > 0.0f)) finish_psy(units, *brain, h);
    }
    h.think_left -= elapsed_s_;
    if (h.think_left > 0.0f) return;
    h.think_left += kThinkSeconds;  // keeps the timers below in step with the clock

    forget_lost(units, h);
    listen(units, *brain, h);
    // The node of the zone follows the brain; an enemy in it alerts it (assumption, as at the bug holes).
    units.for_each([&](const Unit& o) {
        if (o.alive() && is_enemy(*brain, o) && game::units::distance_xy(o.position, brain->position) <= kEscortZone)
            h.alerted = true;
    });
    for (const UnitId id : h.escorts) brains_.at(id).home = brain->position;
    run_swarm(units, events, *brain, h);
    start_possession(units, *brain, h);

    const std::vector<vec3> holes = world_.open_holes ? world_.open_holes() : std::vector<vec3>{};
    send_visitor(units, events, h, holes);
    // Spawning comes last: it may move the units in memory.
    spawn_escorts(units, events, h,
                  {.brain = brain_id, .at = brain->position, .hole = nearest(holes, brain->position)});
}

void BugAi::send_visitor(UnitList& units, game::EventQueue& events, Hive& h, const std::vector<vec3>& holes) {
    h.visit_left -= kThinkSeconds;
    if (h.visit_left > 0.0f) return;
    // random_entry_dispatch_441450: one chariot walks to a bug hole (message 0x33b).
    h.visit_left = kVisitSeconds;
    if (h.escorts.empty() || holes.empty()) return;
    const UnitId id = h.escorts[static_cast<size_t>(rand_.next()) % h.escorts.size()];
    const vec3 to = holes[static_cast<size_t>(rand_.next()) % holes.size()];
    BugBrain& b = brains_.at(id);
    if (b.target == kNoUnit) order(events, *units.find(id), b, {OrderKind::Move, to, kNoUnit});
}

// Ten chariots at the start (dispatch_113_loop_441280), then one per think from the nearest open hole
// (dispatch_113_337_441e60).
void BugAi::spawn_escorts(UnitList& units, game::EventQueue& events, Hive& h, const EscortOrigin& origin) {
    if (!world_.spawn_chariot) return;
    const std::optional<vec3> hole = h.spawned ? origin.hole : std::optional<vec3>(origin.at);
    const int missing = h.spawned ? std::min(1, kEscorts - static_cast<int>(h.escorts.size())) : kEscorts;
    h.spawned = true;
    if (!hole) return;
    for (int i = 0; i < missing; ++i) {
        const UnitId id = world_.spawn_chariot(units, events, *hole);
        Unit* u = units.find(id);
        if (!u) break;
        BugBrain& b = brain_for(*u);
        b.master = origin.brain;
        b.home = origin.at;
        h.escorts.push_back(id);
    }
}

// The hit goes to the brain's current target (+0xe4, else +0xdc), and its target rules keep one only within its own
// sight (dc_target_validate_43d6b0, acquire_target_436d80). assumption: the "stand" rule does not get past them.
bool BugAi::in_reach(const Unit& brain, const Unit& o) const {
    return dist(brain.position, o.position) <= sight_of(brain) * game::WeaponSystem::sight_factor(o);
}

void BugAi::start_possession(UnitList& units, Unit& brain, Hive& h) {
    // +0x308: one victim at a time.
    if (h.psy_left > 0.0f) return;
    for (const auto& [id, p] : possessed_)
        if (p.brain == brain.id) return;
    const Unit* pick = nullptr;
    for (const auto& k : h.known) {
        const Unit* o = units.find(k.first);
        if (o && can_be_possessed(*o) && in_reach(brain, *o) && (!pick || choice_of(*o) > choice_of(*pick))) pick = o;
    }
    if (!pick) return;
    h.psy_target = pick->id;
    h.psy_left = clip_time(brain, "psyattack");
    brain.set_anim(UnitAnim::Psi, tick_);
}

void BugAi::finish_psy(UnitList& units, Unit& brain, Hive& h) {
    // Clip event of "psyattack" -> message 0x21b with 2 (0x44061c).
    brain.set_anim(UnitAnim::Idle, tick_);
    Unit* v = units.find(h.psy_target);
    h.psy_target = kNoUnit;
    if (!v || !v->alive() || !can_be_possessed(*v) || !in_reach(brain, *v)) return;
    if (v->has(game::units::UnitHidden | game::units::UnitScripted)) return;
    // 0x55c580 = 0.04 per root metre, 0x55c308 = 0.5 s per point.
    const float power = brain.psi - std::sqrt(dist(brain.position, v->position)) * 0.04f - v->psi;
    const double seconds = std::trunc(power * 0.5f);
    if (!(seconds > 0.0)) return;
    v->possessed = true;
    v->possessed_left = static_cast<float>(seconds);
    v->order = {};
    v->velocity = {};
    if (v->state == game::units::UnitState::Moving || v->state == game::units::UnitState::Attacking)
        v->state = game::units::UnitState::Idle;
    possessed_[v->id] = {brain.id, 0, clip_time(*v, "H1_gotopossessed")};
    if (world_.sound) world_.sound(kPossessSound, v->position);
    log::info("brain: unit %u takes over unit %u for %.0f s", brain.id, v->id, seconds);
}

// State 0xf of the soldier (order 0x11 in unit_command_update_424f70): going under (stage 0), held (1), coming out
// (2). False once he is himself again.
bool BugAi::step_possession(Unit& v, Possession& p) {
    if (p.stage == 1) {
        v.possessed_left -= elapsed_s_;
        if (!(v.possessed_left > 0.0f)) {
            p.stage = 2;
            p.stage_left = clip_time(v, "H1_outofpossessed");
        }
        return true;
    }
    p.stage_left -= elapsed_s_;
    if (p.stage_left > 0.0f) return true;
    if (p.stage == 0) {
        p.stage = 1;
        return true;
    }
    v.possessed = false;
    v.possessed_left = 0.0f;
    v.set_anim(UnitAnim::Idle, tick_);
    return false;
}

void BugAi::tick_possessions(UnitList& units) {
    constexpr UnitAnim kStage[] = {UnitAnim::GotoPossessed, UnitAnim::Possessed, UnitAnim::OutOfPossessed};
    for (auto it = possessed_.begin(); it != possessed_.end();) {
        Unit* v = units.find(it->first);
        if (!v || !v->alive()) {
            if (v) v->possessed = false;
            it = possessed_.erase(it);
            continue;
        }
        const Unit* brain = units.find(it->second.brain);
        if (!brain || !brain->alive()) v->possessed_left = 0.0f;
        if (!step_possession(*v, it->second)) {
            it = possessed_.erase(it);
            continue;
        }
        if (v->anim != UnitAnim::Hit) v->set_anim(kStage[it->second.stage], tick_);
        ++it;
    }
}

// send_23b_32c_to_targets_441fe0: the brain is dead, its bugs go home to the nearest open hole.
// Without an open hole they stay and wander.
void BugAi::disband(UnitList& units, game::EventQueue& events, const Hive& h) {
    const std::vector<vec3> holes = world_.open_holes ? world_.open_holes() : std::vector<vec3>{};
    for (const auto* ids : {&h.escorts, &h.swarm}) {
        for (const UnitId id : *ids) {
            Unit* u = units.find(id);
            const auto it = brains_.find(id);
            if (!u || !u->alive() || it == brains_.end()) continue;
            it->second.master = kNoUnit;
            if (const std::optional<vec3> home = nearest(holes, u->position)) {
                it->second.home = *home;
                it->second.going_home = true;
                order(events, *u, it->second, {OrderKind::Move, *home, kNoUnit});
            }
        }
    }
}

}  // namespace restta::ai
