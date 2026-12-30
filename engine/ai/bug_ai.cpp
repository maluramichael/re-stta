#include "ai/bug_ai.h"

#include "core/zones.h"
#include "game/pounce.h"
#include "game/rhino_charge.h"
#include "game/weapon_table.h"
#include "game/weapons.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::ai {

using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;

namespace {

constexpr float kEruptFallbackSeconds = 2.0f;  // without models (tests)
constexpr int32_t kHoleMessageWake = 0x344;    // mission::kHoleMsgWake, ai lies below mission

constexpr float kNoTargetDistSq = 1e17f;       // 0x5bb1a2bc
constexpr float kRandScale = 1.0f / 32767.0f;  // 0x55c4ac (3,0518509e-05)
constexpr float kTwoPi = 6.28318530718f;

float dist_sq(vec3 a, vec3 b) {
    // Reihenfolge der Summe wie target_find_nearest_423260 (dz² + dy² + dx²).
    const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    return dz * dz + dy * dy + dx * dx;
}

// within_range_43d730 and target_find_nearest_423260: range times the sight factor of the target (answer to 0x250).
float seen_range_sq(float range, const Unit& target) {
    const float r = range * game::WeaponSystem::sight_factor(target);
    return r * r;
}

// Zeitgeber in ms wie MsTimers::update (core/timers.cpp, timers_ms_update 0x5377d0) ohne Überhang: läuft ab, sobald
// der Rest nicht mehr größer als die vergangene Zeit ist, und zieht dann die volle Periode auf.
bool countdown(uint32_t& left, uint32_t elapsed, uint32_t period) {
    if (left > elapsed) {
        left -= elapsed;
        return false;
    }
    left = period;
    return true;
}

// Bugs per target; empty without a mod that limits them.
std::map<UnitId, int> count_attackers(const std::map<UnitId, BugBrain>& brains, const game::BugRuleMap& rules) {
    std::map<UnitId, int> out;
    if (std::none_of(rules.begin(), rules.end(), [](const auto& r) { return r.second.attackers.has_value(); }))
        return out;
    for (const auto& [id, b] : brains)
        if (b.target != kNoUnit) ++out[b.target];
    return out;
}

// A living enemy of a type that is picked without an order, whatever the distance.
bool is_enemy_candidate(const Unit& self, const Unit& o) {
    if (!can_be_target(o)) return false;
    // Maske +0x14 gegen die Gegner der eigenen Partei (Antwort 0x123), für Kämpfer der Arena dazu die Consorts.
    if (!game::units::hostile(self, o)) return false;
    if (o.kind == UnitKind::Object) return false;  // ohne Typ: kein Objekt der Spielerlisten
    return !excluded_target_type(o.type);
}

}  // namespace

bool can_be_target(const Unit& u) {
    return u.alive() && !u.has(game::units::UnitHidden) && !u.unseen;
}

bool BugAi::countdown_think(BugBrain& b) const {
    return countdown(b.think_left_ms, elapsed_ms_, params_.think_ms);
}

const char* bug_ai_state_name(BugAiState s) {
    switch (s) {
        case BugAiState::Idle:
            return "ruht";
        case BugAiState::Choose:
            return "wählt";
        case BugAiState::Approach:
            return "nähert";
        case BugAiState::Wait:
            return "wartet";
        case BugAiState::Attack:
            return "greift_an";
        case BugAiState::Wander:
            return "wandert";
        case BugAiState::Pounce:
            return "springt";
    }
    return "?";
}

bool excluded_target_type(TypeId type, bool mode_le_1) {
    const int t = type;
    // target_find_nearest_423260: "ot >= 0x1d && (ot <= 0x1e || ot == 0x2d)" und is_33_36_or_39_3b_4a5730.
    if (t >= 0x1d && (t <= 0x1e || t == 0x2d)) return true;
    if ((t >= 0x33 && t <= 0x36) || (t >= 0x39 && t <= 0x3b)) return true;
    // field1c_not_10_1b: bei Modus <= 1 nie Typ 0x10 oder 0x1b.
    if (mode_le_1 && (t == 0x10 || t == kWorkerBugType)) return true;
    return false;
}

std::optional<UnitId> find_target(const UnitList& units, const Unit& self, const TargetQuery& query,
                                  float* out_dist_sq) {
    const prof::Scope zone(prof::Zone::TargetSearch);
    const UnitId current = query.current;
    const bool keep_current = query.keep_current;
    const bool check_los = query.los && *query.los;
    std::optional<UnitId> best;
    float best_d = kNoTargetDistSq;
    bool kept = false;
    // ABWEICHUNG: Das Original nimmt die Kandidaten aus der Sichtliste der Einheit (+0xf0, gefüllt von einem anderen
    // System) und fragt je Kandidat den Faktor über Nachricht 0x250. Hier sind es alle Einheiten der UnitList, die
    // Sichtlinie prüft los.
    const std::optional<game::units::Side> own =
        self.targets_consorts ? std::nullopt : std::optional(game::units::allegiance(self));
    const auto visit = [&](const Unit& o) {
        if (kept || !is_enemy_candidate(self, o)) return;
        const float d2 = dist_sq(self.position, o.position);
        if (d2 >= seen_range_sq(query.range, o)) return;  // ORIGINAL: FCOMPP mit TEST AH,1, NaN gilt als in Reichweite
        if (check_los && !(*query.los)(self, o)) return;
        if (o.id == current && keep_current) {
            best = o.id;
            best_d = d2;
            kept = true;
            return;
        }
        if (!(d2 >= best_d)) {
            best = o.id;
            best_d = d2;
        }
    };
    if (query.index)
        query.index->each_in(units, game::units::IndexBox::around(self.position, query.range), own, visit);
    else
        units.for_each(visit);
    if (out_dist_sq) *out_dist_sq = best ? best_d : kNoTargetDistSq;
    return best;
}

BugAi::BugAi(MsvcRand& rand, const nav::NavMesh* nav, LineOfSight los, BugAiParams params)
    : rand_(rand), nav_(nav), los_(std::move(los)), params_(params) {}

void BugAi::configure(Unit& u, const BugSettings& settings) {
    BugBrain& b = brain_for(u);
    b.settings = settings;
    b.configured = true;
}

BugBrain& BugAi::brain_for(Unit& u) {
    auto it = brains_.find(u.id);
    if (it != brains_.end()) return it->second;
    BugBrain b;
    b.unit = u.id;
    b.home = u.position;
    // ORIGINAL: state_reset_433750 zieht rand() % 15 für +0xc8 und setzt das Feld am Ende der Funktion wieder auf 0.
    // Der Zug zählt für die Folge des Zufalls, der Wert nicht.
    (void)rand_.next();
    return brains_.emplace(u.id, b).first->second;
}

const BugBrain* BugAi::brain(UnitId id) const {
    auto it = brains_.find(id);
    return it == brains_.end() ? nullptr : &it->second;
}

float BugAi::reach(const Unit& u, const Unit& t) const {
    // Reichweite des Angriffs: größte Reichweite eines belegten Waffenplatzes (Nahkampf der Bugs ist eine Waffe ohne
    // Geschoss, game/weapons). Eine Klaue misst bis zum Rand des Ziels (0x45b800: dazu SIZE des Ziels); 0,1 m weniger,
    // damit der Bug sicher in der Reichweite des Waffensystems anhält. Ohne Waffe: Berührung (eigene Annahme).
    float r = 0.0f;
    for (const auto& w : u.weapons) {
        if (w.type == game::units::kNoType || !(w.range > 0.0f)) continue;
        r = std::max(r, game::is_claw_weapon(w.type) ? w.range + t.radius - 0.1f : w.range);
    }
    if (r > 0.0f) return r;
    return u.radius + t.radius + params_.melee_extra;
}

void BugAi::alarm(BugBrain& b, UnitId attacker) {
    if (b.target != kNoUnit) return;
    b.alarm = attacker;
    b.target = attacker;
    b.state = BugAiState::Choose;
    b.min_dist_sq = kNoTargetDistSq;
}

void BugAi::retaliate(const UnitList& units, const Unit& u, BugBrain& b) {
    if (u.last_hit_tick == b.seen_hit_tick) return;
    b.seen_hit_tick = u.last_hit_tick;
    const Unit* a = units.find(u.last_attacker);
    if (!a || !can_be_target(*a) || !game::units::hostile(u, *a)) return;
    alarm(b, a->id);
    // 0x335 an die Gruppe (+0xb8 = letzter Gruppenschlüssel): Mitglieder ohne Ziel gehen mit.
    if (b.settings.groups.empty()) return;
    const int32_t group = b.settings.groups.back();
    for (auto& [id, other] : brains_) {
        if (id == u.id || other.settings.groups.empty() || other.settings.groups.back() != group) continue;
        const Unit* o = units.find(id);
        if (o && o->alive() && o->type != kWorkerBugType && game::units::hostile(*o, *a)) alarm(other, a->id);
    }
}

void BugAi::order(game::EventQueue& events, Unit& u, BugBrain& b, const OrderRequest& request) {
    const OrderKind kind = request.kind;
    const vec3 point = request.point;
    const UnitId target = request.target;
    const game::units::UnitOrder& cur = u.order;
    if (cur.from_mod && cur.kind != OrderKind::None) return;  // also against the brain that drafts this bug
    if (cur.kind == kind && cur.target == target) {
        if (kind != OrderKind::Move) return;
        if (game::units::distance_xy(cur.point, point) < params_.repath_distance) return;
    }
    game::units::UnitOrder o;
    o.kind = kind;
    o.point = point;
    o.target = target;
    // Eigener Bereich der serial ab kSerialBase: jeder Auftrag der KI hat eine neue Nummer (Bewegung und Waffen
    // erkennen ihn als neu), und keine fällt mit den Zählern der CommandSinks (ab 1) zusammen; mission/move gruppiert
    // Aufträge mit gleicher serial, gleichem Punkt und gleicher Formation zu einer Formation.
    if (++serial_ == cur.serial) ++serial_;
    o.serial = serial_;
    u.order = o;
    b.last_serial = o.serial;
    ++b.orders;
    events.push(game::EventKind::OrderIssued, u.id, target, static_cast<int32_t>(kind), static_cast<int32_t>(o.serial));
}

const game::BugRules* BugAi::rules_of(TypeId type) const {
    const auto it = world_.rules.find(type);
    return it == world_.rules.end() ? nullptr : &it->second;
}

std::optional<UnitId> BugAi::search(const UnitList& units, const Unit& u, const BugBrain& b, float* out_dist_sq) const {
    // Haltezeit wie +0x84: positiv hält das bisherige Ziel (target_find_nearest_423260, Modus 3 gibt es bei Bugs hier
    // nicht).
    TargetQuery query{sight_of(u), b.target, b.retain > 0.0f, &los_, &index_};
    const game::BugRules* r = rules_of(u.type);
    if (r && r->attackers) {
        const LineOfSight not_full = [&](const Unit& from, const Unit& to) {
            const auto it = attackers_.find(to.id);
            const int others = (it == attackers_.end() ? 0 : it->second) - (b.target == to.id ? 1 : 0);
            return others < *r->attackers && (!los_ || los_(from, to));
        };
        query.los = &not_full;
        if (const auto t = find_target(units, u, query, out_dist_sq)) return t;
        query.los = &los_;  // all full: a preference, no bug stands idle beside an enemy
    }
    return find_target(units, u, query, out_dist_sq);
}

void BugAi::retarget(BugBrain& b, UnitId target) {
    if (b.target != kNoUnit) --attackers_[b.target];
    if (target != kNoUnit) ++attackers_[target];
    b.target = target;
}

void BugAi::think(UnitList& units, Unit& u, BugBrain& b) {
    const bool keep = b.retain > 0.0f;
    float d2 = kNoTargetDistSq;
    std::optional<UnitId> t = search(units, u, b, &d2);
    // Vergeltung: Ohne Gegner in Sichtweite bleibt der Bug am Angreifer. With a mod's "pursuit" also at the target it
    // already has.
    const game::BugRules* r = rules_of(u.type);
    const bool pursue = r && r->pursuit;
    const UnitId chased = pursue && b.target != kNoUnit ? b.target : b.alarm;
    if (!t && chased != kNoUnit) {
        const Unit* a = units.find(chased);
        // The royal warrior keeps a target up to RANGE of its type (within_range_43d730), it leaps at far ones.
        float keep_range =
            u.type == game::kRoyalWarriorType && world_.attr_range ? world_.attr_range(u) : params_.alarm_range;
        if (pursue) keep_range = *r->pursuit;
        if (a && can_be_target(*a) && game::units::hostile(u, *a) &&
            dist_sq(u.position, a->position) < seen_range_sq(keep_range, *a)) {
            t = a->id;
            d2 = dist_sq(u.position, a->position);
        } else if (chased == b.alarm) {
            b.alarm = kNoUnit;
        }
    }
    if (t) {
        if (*t != b.target) {
            retarget(b, *t);
            b.state = BugAiState::Choose;
            b.min_dist_sq = kNoTargetDistSq;
        }
        if (!keep) b.retain = params_.retain_seconds;
        b.target_dist = std::sqrt(d2);
    } else {
        retarget(b, kNoUnit);
        b.retain = -1.0f;
        b.target_dist = -1.0f;
    }
}

void BugAi::wander(game::EventQueue& events, Unit& u, BugBrain& b) {
    // Ein Kämpfer der Arena bleibt, wohin ihn das Skript geschickt hat.
    if (!params_.wander || u.targets_consorts) {
        b.state = BugAiState::Idle;
        return;
    }
    b.state = BugAiState::Wander;
    if (u.order.kind == OrderKind::Move) return;  // läuft noch
    // An escort patrols the zone of its brain (radius 20, 0x43eb90).
    const float radius = u.type == kChariotBugType && b.master != kNoUnit ? 20.0f : params_.wander_radius;
    if (b.wander_left_ms > elapsed_ms_) {
        b.wander_left_ms -= elapsed_ms_;
        return;
    }
    // ABWEICHUNG: Im Original laufen Bugs ohne Ziel über ihren Zielstapel (fn_435240), etwa den Knotenlauf
    // node_walk_state_438e40 über Knoten des Netzes. Hier ein Zufallspunkt um den Startpunkt; mit Wegnetz nur Punkte
    // in einer Region (höchstens drei Versuche), sonst bleibt der Bug bis zur nächsten Pause stehen.
    const uint32_t span = params_.wander_pause_max_ms > params_.wander_pause_min_ms
                              ? params_.wander_pause_max_ms - params_.wander_pause_min_ms
                              : 0;
    for (int attempt = 0; attempt < 3; ++attempt) {
        const float ang = static_cast<float>(rand_.next()) * kRandScale * kTwoPi;
        const float dist = static_cast<float>(rand_.next()) * kRandScale * radius;
        const vec3 p{b.home.x + std::cos(ang) * dist, b.home.y + std::sin(ang) * dist, b.home.z};
        if (nav_ && !nav_->region_at(p)) continue;
        order(events, u, b, {OrderKind::Move, p, kNoUnit});
        break;
    }
    b.wander_left_ms = params_.wander_pause_min_ms + (span ? static_cast<uint32_t>(rand_.next()) % (span + 1) : 0u);
}

bool BugAi::approach(game::EventQueue& events, Unit& u, BugBrain& b, const Unit& t) {
    // Zustand 2: kleinsten Abstand merken; nahe dran (unter Radius + Radius + 10) folgt Zustand 3 (beim Rhino im
    // Original nach einem kurzen Satz, leap_forward_436080).
    const float d2 = dist_sq(u.position, t.position);
    const float d = std::sqrt(d2);
    const float rr = u.radius + t.radius + params_.contact_extra;
    // Rhino: charges while still closing or well away, else it chooses anew.
    if (u.type == game::kRhinoType) {
        if (d < rr || (d2 > b.min_dist_sq && d < rr + params_.leave_extra)) {
            b.state = BugAiState::Attack;
            return true;
        }
        u.charging = true;
    }
    if (d2 < b.min_dist_sq) b.min_dist_sq = d2;
    if (d < rr) b.state = BugAiState::Wait;
    order(events, u, b, {OrderKind::Move, t.position, kNoUnit});
    return false;
}

void BugAi::lose_target(game::EventQueue& events, Unit& u, BugBrain& b) {
    // Ziel verloren (dc_target_validate_43d6b0 liefert 0): eigenen Auftrag beenden, dann ohne Ziel weiter.
    const bool had = b.target != kNoUnit;
    b.target = kNoUnit;
    b.target_dist = -1.0f;
    if (had && (u.order.kind == OrderKind::Attack || u.order.kind == OrderKind::Move) &&
        u.order.serial == b.last_serial)
        order(events, u, b, {OrderKind::Stop, u.position, kNoUnit});
    u.target = kNoUnit;
    wander(events, u, b);
}

BugAiState BugAi::choose(Unit& u, BugBrain& b, const Unit& t, float d2) {
    if (u.type == game::kRoyalWarriorType) {
        // pursue_4369f0 state 1: leap, else approach_target_435c10.
        if (!may_pounce(u, t)) return BugAiState::Attack;
        start_pounce(u, b, t, tick_);
        return BugAiState::Pounce;
    }
    // Zustand 1: über 900 (30 m) annähern, sonst angreifen.
    b.min_dist_sq = kNoTargetDistSq;
    return d2 > params_.choose_far_sq ? BugAiState::Approach : BugAiState::Attack;
}

void BugAi::step(UnitList& units, game::EventQueue& events, Unit& u, BugBrain& b) {
    Unit* t = b.target != kNoUnit ? units.find(b.target) : nullptr;
    if (t && !can_be_target(*t)) t = nullptr;
    if (!t) {
        lose_target(events, u, b);
        return;
    }
    u.target = t->id;
    if (b.state == BugAiState::Idle || b.state == BugAiState::Wander) {
        b.state = BugAiState::Choose;
        b.min_dist_sq = kNoTargetDistSq;
    }
    const float d2 = dist_sq(u.position, t->position);
    const float d = std::sqrt(d2);
    b.target_dist = d;
    const float rr = u.radius + t->radius + params_.contact_extra;
    for (int pass = 0; pass < 3; ++pass) {
        switch (b.state) {
            case BugAiState::Choose:
                b.state = choose(u, b, *t, d2);
                if (b.state == BugAiState::Pounce) return;
                continue;
            case BugAiState::Approach:
                if (approach(events, u, b, *t)) continue;
                return;
            case BugAiState::Wait:
                // Zustand 3. ABWEICHUNG: kein kurzer Satz; der Bug läuft weiter zum Ziel und
                // wählt neu, sobald er es erreicht oder es sich über Berührung + 8 (0x55c380) entfernt.
                if (d <= reach(u, *t) || d >= rr + params_.leave_extra) {
                    b.state = BugAiState::Choose;
                    continue;
                }
                order(events, u, b, {OrderKind::Move, t->position, kNoUnit});
                return;
            case BugAiState::Attack:
                // Zustand 4 wie approach_target_435c10: in Reichweite (Nachricht 0x23f) angreifen, sonst Weg zum Ziel.
                // On a slope too steep for the claw the bug walks on and pushes its victim until the ground is flatter.
                if (d <= reach(u, *t) && !game::claw_blocked_by_slope(u, *t))
                    order(events, u, b, {OrderKind::Attack, t->position, t->id});
                else
                    order(events, u, b, {OrderKind::Move, t->position, kNoUnit});
                return;
            case BugAiState::Idle:
            case BugAiState::Wander:
            case BugAiState::Pounce:
                b.state = BugAiState::Choose;
                continue;
        }
    }
}

void BugAi::tick_unit(UnitList& units, game::EventQueue& events, Unit& u, BugBrain& b) {
    if (b.retain > 0.0f) b.retain -= elapsed_s_;
    // ABWEICHUNG (vermutet): Arbeiter-Bugs kämpfen nicht. Im Original laufen sie zu ihrem Loch und verschwinden
    // (follow_target_30_437e80 Stufe 3 bis 5 nur für Typ 0x1b); ein Angriffsweg für Typ 0x1b ist nicht gefunden.
    // Der Arbeiter-Bug im Käfig von C1M1A (c1m1a_respawn_worker_bug_4e8c30) bleibt so stehen.
    if (u.type == kWorkerBugType) {
        b.state = BugAiState::Idle;
        return;
    }
    if (emerging(u, tick_)) return;
    if (b.pounce) {
        pounce_step(units, u, b, tick_);
        return;
    }
    // An order of a mod runs to its end; then the AI starts afresh.
    if (u.order.from_mod && u.order.kind != OrderKind::None && !u.airborne) {
        b.state = BugAiState::Idle;
        b.alarm = kNoUnit;
        b.retain = -1.0f;
        retarget(b, u.order.kind == OrderKind::Attack ? u.order.target : kNoUnit);
        u.target = b.target;
        return;
    }
    retaliate(units, u, b);
    if (hopper(units, u, b, tick_)) return;
    if (b.going_home) {
        order(events, u, b, {OrderKind::Move, b.home, kNoUnit});
        return;
    }
    if (countdown_think(b)) think(units, u, b);
    if (is_brain_type(u.type))
        brain_step(units, events, u, b);
    else if (u.type == kChariotBugType)
        chariot_step(units, events, u, b);
    else
        step(units, events, u, b);
}

float BugAi::sight_of(const Unit& u) const {
    const float modify = u.factors.of(game::units::UnitStat::Sight);  // unit.modify of a mod
    if (const game::BugRules* r = rules_of(u.type); r && r->detection) return *r->detection * modify;
    if (is_brain_type(u.type)) return params_.brain_sight * modify;
    // The tanker init puts RANGE of its type into +0x88 (0x44dd00, message 1); the others keep 15 m.
    // attr_range already holds the factor.
    if (u.type == game::kTankerBugType && world_.attr_range) return world_.attr_range(u);
    return params_.sight_range * modify;
}

bool BugAi::emerging(Unit& u, uint64_t tick) const {
    if (u.emerge_left == 0.0f) return false;
    if (u.emerge_left < 0.0f) {
        const float clip = world_.clip_seconds ? world_.clip_seconds(u, "erupt") : 0.0f;
        u.emerge_left = clip > 0.0f ? clip : kEruptFallbackSeconds;
        u.set_anim(game::units::UnitAnim::Special, tick);
    }
    u.emerge_left = std::max(u.emerge_left - elapsed_s_, 0.0f);
    if (u.emerge_left > 0.0f) return true;
    u.set_anim(game::units::UnitAnim::Idle, tick);
    return false;
}

void BugAi::brain_step(UnitList& units, game::EventQueue& events, Unit& u, BugBrain& b) {
    // Rule list 1 of the brain (0x43fe40): stand (0xf), follow a path (0x29), strike (0x10). No command moves it to a
    // target; only scripts do, with their own orders.
    const Unit* t = b.target != kNoUnit ? units.find(b.target) : nullptr;
    if (t && !can_be_target(*t)) t = nullptr;
    u.target = t ? t->id : kNoUnit;
    if (!b.hive) b.hive.emplace();
    if (t && !b.group_opened) {
        // acquire_target_436d80: the first sighting wakes the holes with brain_bughole_group (0x344).
        b.group_opened = true;
        if (b.settings.brain_group) {
            game::GameEvent e;
            e.kind = game::EventKind::BugholeControl;
            e.unit = u.id;
            e.a = *b.settings.brain_group;
            e.b = kHoleMessageWake;
            events.push(std::move(e));
        }
    }
    // No strike while the mind control clip plays.
    if (t && !(b.hive->psy_left > 0.0f) && std::sqrt(dist_sq(u.position, t->position)) <= reach(u, *t)) {
        b.state = BugAiState::Attack;
        order(events, u, b, {OrderKind::Attack, t->position, t->id});
        return;
    }
    b.state = BugAiState::Idle;
    if (u.order.kind == OrderKind::Attack && u.order.serial == b.last_serial)
        order(events, u, b, {OrderKind::Stop, u.position, kNoUnit});
}

void BugAi::tick(UnitList& units, game::EventQueue& events, const FrameTime& time, uint64_t tick) {
    const prof::Scope zone(prof::Zone::BugAi);
    tick_ = tick;
    last_units_ = &units;
    if (!have_total_) {
        elapsed_ms_ = static_cast<uint32_t>(std::llround(time.ms));
        have_total_ = true;
    } else {
        elapsed_ms_ = static_cast<uint32_t>(time.total_ms - last_total_ms_);
    }
    last_total_ms_ = time.total_ms;
    elapsed_s_ = static_cast<float>(time.seconds);
    index_.build(units, [](const Unit&) { return 0.0f; });  // target search only, no sight candidates

    attackers_ = count_attackers(brains_, world_.rules);
    units.for_each([&](Unit& u) {
        if (u.kind != UnitKind::Bug) return;
        u.charging = false;
        u.strike = kNoUnit;
        u.landing = false;
        // A netted flyer hangs in its bubble until the drop ship takes it (video of C1M5), as does one a script holds;
        // a dead one still has to come down.
        const bool held = u.has(game::units::UnitScripted | game::units::UnitAsleep | game::units::UnitHidden);
        if (held || !u.alive()) {
            const auto it = brains_.find(u.id);
            const bool leaping = it != brains_.end() && it->second.pounce;
            if (u.airborne && !u.alive()) {
                if (leaping)
                    pounce_step(units, u, it->second, tick);
                else
                    fly(units, u, brain_for(u), tick);
            } else if (leaping) {
                end_pounce(u, it->second, tick);
            }
            return;
        }
        tick_unit(units, events, u, brain_for(u));
    });
    index_.clear();
    run_hives(units, events);
    tick_possessions(units);
    // Zustand verschwundener und toter Bugs verwerfen (ein toter Flieger erst, wenn er unten ist).
    for (auto it = brains_.begin(); it != brains_.end();) {
        const Unit* u = units.find(it->first);
        if (!u || (!u->alive() && !u->airborne))
            it = brains_.erase(it);
        else
            ++it;
    }
}

void BugAi::debug_lines(debug::Output& out) const {
    out.print("bugs_ki: %u", static_cast<unsigned>(brains_.size()));
    for (const auto& [id, b] : brains_) {
        const Unit* u = last_units_ ? last_units_->find(id) : nullptr;
        char line[256];
        std::snprintf(
            line, sizeof line, "bug: id=%u typ=%d ki=%s ziel=%u abstand=%.2f halten=%.2f auftrag=%s aufträge=%u",
            static_cast<unsigned>(id), u ? static_cast<int>(u->type) : -1, bug_ai_state_name(b.state),
            static_cast<unsigned>(b.target), static_cast<double>(b.target_dist), static_cast<double>(b.retain),
            u ? game::units::order_kind_name(u->order.kind) : "-", static_cast<unsigned>(b.orders));
        std::string s = line;
        if (b.alarm != kNoUnit) s += " vergeltung=" + std::to_string(b.alarm);
        if (b.configured) {
            char extra[128];
            std::snprintf(
                extra, sizeof extra, " daten: state=%d gruppe=%d aggression=%d psi=%d",
                b.settings.state ? *b.settings.state : -1, b.settings.groups.empty() ? -1 : b.settings.groups.back(),
                b.settings.aggression ? *b.settings.aggression : -1, b.settings.psi_level ? *b.settings.psi_level : -1);
            s += extra;
        }
        out.line(s);
    }
}

debug::Registration BugAi::register_debug(debug::Registry& registry) {
    return debug::Registration(registry, registry.add("bugs", "bugs: KI der Bugs (Zustand, Ziel, Abstand, Auftrag)",
                                                      [this](const debug::Args&, debug::Output& out) {
                                                          debug_lines(out);
                                                          return debug::Outcome::done();
                                                      }));
}

}  // namespace restta::ai
