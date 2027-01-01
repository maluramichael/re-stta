// Einheiten des Einsatzes anlegen (Belege im Kopf von mission/units.h; Nvidia-Stand, Basis 0x400000).
#include "mission/units.h"

#include "game/turrets.h"

#include "core/log.h"
#include "data/scan.h"
#include "game/units/model_names.h"
#include "game_data/platoon_layout.h"
#include "mission/move.h"
#include "mission/team_places.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

namespace restta::mission {

using game::units::kNoType;
using game::units::kNoUnit;
using game::units::Side;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;

namespace {

// Schalter der Typ-9-Knoten (misscont_spawn_uber_bugholes_4f1330 prüft Knoten +0xc).
constexpr uint32_t kNodeBughole = 0x1000000;   // Wanzenloch anlegen
constexpr uint32_t kNodeUber = 0x4000000;      // Uber-Wanzenloch (Notiz "%d %d %d")
constexpr uint32_t kUberMaxCandidates = 0x27;  // node_collect_4f1300: höchstens 39 Kandidaten
// Höchstzahl der Einheiten in formation_apply_492390 (Puffer von 24 Zeigern, cmp 0x18).
constexpr size_t kFormationMaxUnits = 0x18;
// Flag 2 der Attributzeile: weibliches Modell (model_names.h, SexPart::BySex).
constexpr uint32_t kAttrFemale = 0x2;

void emit(const SpawnContext& ctx, const std::string& line) {
    if (ctx.log)
        ctx.log(line);
    else
        log::info("%s", line.c_str());
}

void diagnose(const SpawnContext& ctx, std::string code, std::string text) {
    if (ctx.diag) ctx.diag->push_back(Diagnostic{0, std::move(code), std::move(text)});
}

std::string type_label(const game::units::TypeCatalog& types, TypeId type) {
    const std::string_view n = types.name_of(type);
    if (!n.empty()) return std::string(n);
    return "Typ " + std::to_string(type);
}

void count(SpawnReport* report, TypeId type) {
    if (report && game::units::valid_type(type)) ++report->per_type[static_cast<size_t>(type)];
}

vec3 ground_at(const GroundFn& ground, vec3 p) {
    if (ground) {
        if (const std::optional<float> z = ground(p.x, p.y)) p.z = *z;
    }
    return p;
}

vec3 grounded(const SpawnContext& ctx, vec3 p) {
    return ground_at(ctx.ground, p);
}

// Drehung, die a auf b dreht (quat_from_vectors_fallback_53c220 mit Ersatzachse (0, 0, 1) bei Gegenrichtung), als
// Funktion auf Vektoren (Rodrigues). Nullvektoren ergeben keine Drehung.
struct Rotation {
    vec3 axis{0.0f, 0.0f, 1.0f};
    float c = 1.0f, s = 0.0f;
    vec3 apply(vec3 v) const { return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1.0f - c)); }
};
Rotation rotation_between(vec3 a, vec3 b) {
    Rotation r;
    const float la = length(a), lb = length(b);
    if (!(la > 0.0f) || !(lb > 0.0f)) return r;
    a = a * (1.0f / la);
    b = b * (1.0f / lb);
    const vec3 x = cross(a, b);
    const float sx = length(x);
    const float d = dot(a, b);
    if (sx > 1e-6f) {
        r.axis = x * (1.0f / sx);
        r.c = d;
        r.s = sx;
    } else if (d < 0.0f) {
        r.axis = {0.0f, 0.0f, 1.0f};
        r.c = -1.0f;
        r.s = 0.0f;
    }
    return r;
}

const MissionDataFile* data_file_of(const MissionFiles& files, const PlacementUnit& pu) {
    if (pu.data_file < 0 || static_cast<size_t>(pu.data_file) >= files.data_files.size()) return nullptr;
    const MissionDataFile& f = files.data_files[static_cast<size_t>(pu.data_file)];
    return f.found ? &f : nullptr;
}

UnitId add_unit(UnitList& units, Unit u, SpawnReport* report) {
    const TypeId type = u.type;
    const UnitId id = units.add(std::move(u));
    count(report, type);
    return id;
}

// Integration Welle 9 (Befund w9-c1m2): Spezialistenzeilen der Soldaten (z.B. 120 TERRAN_MEDIC: HP 0, SPD 0) sind
// Zuschläge zum Grundtyp. unit_new_4aef70 legt den Soldaten mit Grundtyp 122 an, add_slot_block_4b1470 addiert die
// Zeile des Spezialisten; ohne das stand ein Sanitäter mit Tempo 0 und Gesundheit 1.
void apply_soldier_base(Unit& u, const game::units::AttrRecord& a, const SpawnContext& ctx) {
    const game::units::AttrRecord* base = ctx.attr.find(game::units::kDefaultSoldierType);
    if (!base) return;
    const float hp = base->stats.hp + a.stats.hp;
    if (hp > 0.0f) {
        u.health = hp;
        u.max_health = hp;
    }
    const float spd = base->stats.spd + a.stats.spd;
    if (spd > 0.0f) u.max_speed = spd * kSpeedFromSpd;
    u.psi += base->stats.psi;
}

// Werte aus st_db_attr (Kopf von units.h).
void apply_attr(Unit& u, const game::units::AttrRecord& a, const SpawnContext& ctx) {
    u.psi = a.stats.psi;
    u.mass = a.stats.mass;
    // HP +0x44 -> Einheit +0x84 (Kopf von units.h).
    // ABWEICHUNG (offen): Waffentypen als Einheit (Twin50 0xc6, Twin80 0xc7: HP-Spalte ist der Schaden, -30 und
    // -40) und Spezialisten-Zeilen (z.B. 116 TERRAN_COMBATENG: HP 0, nur Zuschlag zum Grundtyp) haben keine
    // positive Gesundheit. Wo das Original die Gesundheit solcher Einheiten hernimmt, ist nicht gelesen; hier
    // bleibt die Vorgabe 1, damit sie nicht schon beim Anlegen als tot gelten.
    if (a.stats.hp > 0.0f) {
        u.health = a.stats.hp;
        u.max_health = a.stats.hp;
    } else if (u.kind == UnitKind::Soldier) {
        apply_soldier_base(u, a, ctx);
    }
    // SIZE +0x64 -> Einheit +0xa4, Radius (vermutet); 0 bleibt bei der Vorgabe von Unit.
    if (a.stats.size > 0.0f) u.radius = a.stats.size;
}

// Animationsmodell des Typs (game::units::anims_rule); ohne Regel bleibt das Modell leer.
void apply_model(Unit& u, TypeId type, const SpawnContext& ctx) {
    const game::units::TypeEntry* e = ctx.types.entry(type);
    if (!e) return;
    const std::optional<game::units::AnimsRule> rule = game::units::anims_rule(type, e->class_id);
    if (!rule) return;
    bool female = false;
    if (const game::units::AttrRecord* m = ctx.attr.find(rule->model_type)) female = (m->flags & kAttrFemale) != 0;
    u.model = game::units::anims_model_path(*rule, ctx.types.entries(), female);
}

// Datendatei der Platzierung (PLParser-Wirkung) an die Einheit.
void apply_unit_data(Unit& u, const UnitData& d, const PlacementUnit& pu) {
    if (d.label) u.label = *d.label;
    // SetDormant (Nachricht 0x225) und Visible (0x228): Wirkung im Original nicht gelesen; Abbildung auf die
    // Flags der Laufzeiteinheit ist eine Festlegung der Engine.
    if (d.dormant && *d.dormant) u.flags |= game::units::UnitAsleep;
    if (d.visible && !*d.visible) u.flags |= game::units::UnitHidden;
    // ORIGINAL: plparse_scale_493570 multipliziert nur die Gesundheit +0x84 und nur, wenn die Einheit beim
    // Lesen der nächsten P-Zeile entsteht (PlacementUnit::runs_hp_scale).
    if (d.hp_scale && pu.runs_hp_scale) u.health *= *d.hp_scale;
}

// Kandidaten eines Uber-Wanzenlochs: Nachbarn über die Kanten ohne 0x4000000 (list_foreach_others_48d950,
// node_collect_4f1300), höchstens 39.
std::vector<nav::NodeIndex> uber_candidates(const nav::NavMesh& net, nav::NodeIndex i) {
    std::vector<nav::NodeIndex> candidates;
    for (const nav::LinkIndex l : net.node(i).links) {
        const nav::NodeIndex other = net.link(l).other(i);
        if (other == nav::kNoIndex || (net.node(other).flags & kNodeUber)) continue;
        if (candidates.size() < kUberMaxCandidates) candidates.push_back(other);
    }
    return candidates;
}

// Schritt 7: Wanzenlöcher an den Typ-9-Knoten, zählt die angelegten.
class NavSpawner {
public:
    NavSpawner(UnitList& units, const SpawnContext& ctx, SpawnReport* report)
        : units_(units), ctx_(ctx), report_(report) {}

    void at(const nav::NavNode& node) {
        if (!ctx_.attr.find(kTypeBughole)) {
            emit(ctx_, "[MISSCONT] Error: Failed to auto-create Dynamic Bughole Unit");  // 0x5856d4
            if (report_) ++report_->failed;
            return;
        }
        Unit u = make_unit(kTypeBughole, Side::Computer, {node.pos, 0.0f}, ctx_);
        // Beschreibung Wort 14 = Knoten: das Loch kennt seinen Knoten; hier über die Notiz (bh_<Notiz>.txt, 0x43cf10).
        u.label = node.note;
        add_unit(units_, std::move(u), report_);
        ++n_;
    }

    // Uber-Wanzenloch: "%d %d %d" (0x585714), zweite Zahl = Anzahl.
    void uber(const nav::NavMesh& net, nav::NodeIndex i) {
        const nav::NavNode& node = net.node(i);
        data::Scanner s(node.note);
        int32_t a = 0, k = 0, c = 0;
        s.i32(a).space().i32(k).space().i32(c);
        if (s.fields() != 3) {
            emit(ctx_, "[MISSCONT] Uber-bughole creation, failed to parse note string.");  // 0x58564c
            diagnose(ctx_, "mission.uber_note", "Knoten " + std::to_string(node.id) + ": Notiz " + node.note);
            return;
        }
        std::vector<nav::NodeIndex> candidates = uber_candidates(net, i);
        if (k < 0 || candidates.size() < static_cast<size_t>(k)) {
            emit(ctx_, "[MISSCONT] Uber-bughole creation, less than minimum number of nodes.");  // 0x58568c
            return;
        }
        for (int32_t left = k; left > 0; --left) {
            // ABWEICHUNG: ohne Zufall des Einsatzes immer der erste Kandidat (das Original zieht rand()).
            const size_t idx = ctx_.rng ? static_cast<size_t>(ctx_.rng->next()) % candidates.size() : 0;
            // Lage: Der Nachbau (text_4f.cpp) legt jedes Loch an der Lage des Uber-Knotens an, der gezogene Kandidat
            // wird nur aus der Liste genommen; ungeprüft, in der Installation gibt es kein Uber-Wanzenloch.
            at(node);
            candidates.erase(candidates.begin() + static_cast<std::ptrdiff_t>(idx));
        }
    }

    int count() const { return n_; }

private:
    UnitList& units_;
    const SpawnContext& ctx_;
    SpawnReport* report_;
    int n_ = 0;
};

// A soldier on a place only mods have (tables/limits.ini).
bool on_added_place(const Unit& u) {
    return u.has(game::units::UnitStrikeTeam) && game_data::strike_place(u.platoon_slot) >= game_data::kStrikeTeamSlots;
}

// formation_apply_492390: Einheiten der Gruppe mit Flag 23, höchstens 24, der Führer vorn (dort: Kennung gleich
// leader_key oder größter Rang +0x58; hier UnitLeader).
std::vector<Unit*> landing_team(UnitList& units) {
    std::vector<Unit*> team;
    units.for_each([&](Unit& u) {
        if (u.alive() && u.has(game::units::UnitCameraGroup) && (team.size() < kFormationMaxUnits || on_added_place(u)))
            team.push_back(&u);
    });
    for (size_t i = 1; i < team.size(); ++i) {
        if (team[i]->has(game::units::UnitLeader) && !team[0]->has(game::units::UnitLeader)) {
            std::rotate(team.begin(), team.begin() + static_cast<std::ptrdiff_t>(i),
                        team.begin() + static_cast<std::ptrdiff_t>(i) + 1);
            break;
        }
    }
    return team;
}

// Näherung des Bewegungstests (Kopf der Funktion in units.h): letzter Punkt im Netz auf der Strecke vom Führer zu p.
vec3 last_point_in_net(const nav::NavMesh& nav, const GroundFn& ground, vec3 lead, vec3 p) {
    float lo = 0.0f, hi = 1.0f;
    for (int k = 0; k < 16; ++k) {
        const float mid = 0.5f * (lo + hi);
        if (nav.region_at(ground_at(ground, lead + (p - lead) * mid)))
            lo = mid;
        else
            hi = mid;
    }
    return ground_at(ground, lead + (p - lead) * lo);
}

// Where the soldiers go the formation has no slot for. The wedge of Launch_V has rows 2 m apart with places 4 m apart,
// staggered; more such rows follow behind it. Where they leave the net, rings around the leader take over.
class ExtraPlaces {
public:
    ExtraPlaces(const LandingSite& site, const ai::Formation& formation, const Rotation& rot)
        : site_(site), lead_(ground_at(site.ground, site.position)) {
        const vec3 ahead = formation.slots[0].orientation;
        const vec3 back{-ahead.x, -ahead.y, 0.0f};
        const vec3 side{ahead.y, -ahead.x, 0.0f};
        float depth = 0.0f;
        for (const ai::FormationSlot& s : formation.slots) depth = std::max(depth, dot(s.offset, back));
        for (int row = 1; row <= kRows; ++row) {
            for (const float x : row % 2 ? kOddRow : kEvenRow) {
                if (row % 2 && x == 0.0f) continue;
                candidates_.push_back(site.position +
                                      rot.apply(back * (depth + 2.0f * static_cast<float>(row)) + side * x));
            }
        }
        for (int ring = 1; ring <= kRings; ++ring) {
            const int steps = 8 * ring;
            for (int k = 0; k < steps; ++k) {
                const float a = 6.2831853f * static_cast<float>(k) / static_cast<float>(steps);
                const float r = 2.0f * static_cast<float>(ring);
                candidates_.push_back(site.position + vec3{r * std::cos(a), r * std::sin(a), 0.0f});
            }
        }
    }

    // A free place in the net, first one reached in a straight line from the leader. Some levels put the leader next to
    // the net (C2M5): then from the first soldier who stands in it.
    std::optional<vec3> take(const std::vector<TeamPlace>& taken) const {
        vec3 from = lead_;
        if (site_.nav && !site_.nav->region_at(from)) {
            const auto in = std::find_if(taken.begin(), taken.end(), [this](const TeamPlace& t) {
                return site_.nav->region_at(t.position).has_value();
            });
            if (in != taken.end()) from = in->position;
        }
        for (const bool straight : {true, false}) {
            for (const vec3& c : candidates_) {
                const vec3 p = ground_at(site_.ground, c);
                if (free(p, taken) &&
                    (!site_.nav || (straight ? reachable(from, p) : site_.nav->region_at(p).has_value())))
                    return p;
            }
        }
        return std::nullopt;
    }

private:
    static constexpr int kRows = 10;
    static constexpr int kRings = 20;  // 40 m
    static constexpr float kApart = 1.5f;
    static constexpr std::array<float, 5> kOddRow{-6.0f, -2.0f, 0.0f, 2.0f, 6.0f};
    static constexpr std::array<float, 5> kEvenRow{-8.0f, -4.0f, 0.0f, 4.0f, 8.0f};

    static bool free(vec3 p, const std::vector<TeamPlace>& taken) {
        return std::none_of(taken.begin(), taken.end(), [p](const TeamPlace& t) {
            const float x = t.position.x - p.x, y = t.position.y - p.y;
            return x * x + y * y < kApart * kApart;
        });
    }
    bool reachable(vec3 from, vec3 p) const {
        const vec3 way = p - from;
        const int steps = 1 + static_cast<int>(length(way));
        for (int i = 1; i <= steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            if (!site_.nav->region_at(ground_at(site_.ground, from + way * t))) return false;
        }
        return true;
    }

    const LandingSite& site_;
    vec3 lead_;
    std::vector<vec3> candidates_;
};

}  // namespace

// Tabellen und Hilfen

std::span<const FeatureRule> feature_rules() {
    // mission_object_callbacks_register_4f0df0: Klassennamen 0x565b74, 0x5855d4, 0x5855c8, 0x5855b4, 0x5855a8,
    // 0x585598, 0x58558c; Partei über Nachricht 0x124 "Computer" (0x56107c) bzw. send_11b_49adc0 (Mensch).
    // GeoThermalGenerator nimmt den Besitzer der vorigen Zeile weiter (l[2] bleibt send_11b).
    static constexpr FeatureRule kRules[] = {
        {"TelePort Gate", 0x3f, Side::Computer},
        {"Twin50 Base", 0xc6, Side::Human},
        {"Twin80 Base", 0xc7, Side::Human},
        {"GeoThermalGenerator", 0x47, Side::Human},
        {"Target Red", kTypeTargetRed, Side::Computer},
        {"Target Green", kTypeTargetGreen, Side::Computer},
        {"Target Blue", kTypeTargetBlue, Side::Computer},
    };
    return kRules;
}

std::vector<MapFeature> map_features(const world::MapFile& map) {
    std::vector<MapFeature> out;
    out.reserve(map.instances.size());
    for (size_t i = 0; i < map.instances.size(); ++i) {
        const world::Instance& in = map.instances[i];
        MapFeature f;
        // Klasse des Modells (FOBJ+0x14); die Instanz trägt dieselbe Klasse in FOBI+0x14, sie gilt, wenn das Modell
        // fehlt.
        if (in.model < map.models.size()) f.class_name = map.models[in.model].class_name;
        if (f.class_name.empty()) f.class_name = in.class_name;
        f.name = in.name;
        f.position = transform_point(in.to_world, vec3{});
        f.instance = static_cast<uint32_t>(i);
        const vec3 x = transform_dir(in.to_world, vec3{1.0f, 0.0f, 0.0f});
        f.heading = std::atan2(x.y, x.x) - kPi / 2;
        out.push_back(std::move(f));
    }
    return out;
}

UnitKind unit_kind(TypeId type) {
    if (type >= 13 && type <= 28) return UnitKind::Bug;
    if ((type >= 92 && type <= 142) || (type >= 211 && type <= 213)) return UnitKind::Soldier;
    if (type == 201 || type == 198 || type == 199) return UnitKind::Vehicle;
    return UnitKind::Structure;
}

Side side_from_mask(uint32_t mask) {
    if (mask & 1u) return Side::Human;
    return Side::Computer;
}

float yaw_from_direction(vec3 dir) {
    if (dir.x == 0.0f && dir.y == 0.0f) return 0.0f;
    return std::atan2(dir.y, dir.x);
}

Unit make_unit(TypeId type, Side side, UnitPose pose, const SpawnContext& ctx) {
    Unit u;
    u.type = type;
    u.kind = unit_kind(type);
    u.side = side;
    if (const game::units::AttrRecord* a = ctx.attr.find(type)) apply_attr(u, *a, ctx);
    apply_model(u, type, ctx);
    if (u.kind == UnitKind::Structure) u.flags |= game::units::UnitNoSelect;
    u.place(grounded(ctx, pose.position), pose.yaw);
    return u;
}

// Schritte 5 bis 8

int spawn_placement(UnitList& units, const SpawnContext& ctx, SpawnReport* report) {
    if (!ctx.files || !ctx.files->placement) return 0;
    const MissionFiles& files = *ctx.files;
    int n = 0;
    for (size_t index = 0; index < files.placement->units.size(); ++index) {
        const PlacementUnit& pu = files.placement->units[index];
        if (!game::units::valid_type(pu.type)) {
            // Der Leser legt unbekannte Typen nicht an (placement.unknown_type); hier nur zur Sicherheit.
            diagnose(ctx, "mission.spawn_type",
                     "Platzierung Zeile " + std::to_string(pu.line) + ": Typ " + pu.type_name + " unbekannt");
            if (report) ++report->failed;
            continue;
        }
        const TypeId type = static_cast<TypeId>(pu.type);
        Unit u = make_unit(type, side_from_mask(pu.owner_mask),
                           {pu.position, yaw_from_direction(placement_facing(pu.facing))}, ctx);
        // Bauwerke behalten die Höhe der Platzierung (der Editor setzt sie auf den Boden an ihrer Stelle): Die
        // Bodenhöhe mit Kartenobjekten läge bei einem Schneehügel auf dem Hügel selbst, 7 bis 10 m über der Marke,
        // die C2M1 im Abstand von 5 m erwartet (0x573bb8, vec3_distance_53c990). Ohne Höhe (0) gilt der Boden.
        if (u.kind == UnitKind::Structure && pu.position.z != 0.0f) u.place(pu.position, u.yaw);
        if (const MissionDataFile* df = data_file_of(files, pu)) apply_unit_data(u, df->unit, pu);
        const UnitId id = add_unit(units, std::move(u), report);
        if (report) report->placement_units.emplace_back(index, id);
        ++n;
    }
    if (report) report->placement += n;
    return n;
}

int spawn_features(UnitList& units, const SpawnContext& ctx, SpawnReport* report) {
    int n = 0;
    for (const FeatureRule& rule : feature_rules()) {
        for (const MapFeature& f : ctx.features) {
            if (f.class_name != rule.class_name) continue;
            if (!ctx.attr.find(rule.type)) {
                // 0x4f0d40: Nachricht 0x113 scheitert -> Logzeile.
                emit(ctx, "[MISSCONT] Error: Failed to auto-create Feature");
                diagnose(ctx, "mission.feature_failed", f.class_name + " " + f.name + ": Typ ohne Attributzeile");
                if (report) ++report->failed;
                continue;
            }
            // misscont_feature_create_4f0d40: Lage = Kartenobjekt +0xc. Die Blickrichtung der Beschreibung ist nicht
            // gelesen; +y wie beim Strike-Team (vermutet, die Kartenobjekte drehen ihr Modell selbst).
            // The gun turrets aim from the heading of their map object.
            const float yaw = game::is_turret(rule.type) ? f.heading : yaw_from_direction({0.0f, 1.0f, 0.0f});
            Unit u = make_unit(rule.type, rule.side, {f.position, yaw}, ctx);
            if (game::is_turret(rule.type)) u.label = f.name;  // "order use label:twin50Base01"
            add_unit(units, std::move(u), report);
            ++n;
        }
    }
    if (report) report->features += n;
    return n;
}

int spawn_nav_objects(UnitList& units, const SpawnContext& ctx, SpawnReport* report) {
    if (!ctx.nav) return 0;
    const nav::NavMesh& net = *ctx.nav;
    NavSpawner spawner(units, ctx, report);
    net.for_each_of_type(nav::kTypeBughole, [&](nav::NodeIndex i) {
        const nav::NavNode& node = net.node(i);
        if (node.removed || !(node.flags & kNodeBughole)) return true;
        if (node.flags & kNodeUber)
            spawner.uber(net, i);
        else
            spawner.at(node);
        return true;
    });
    const int n = spawner.count();
    if (report) report->bugholes += n;
    return n;
}

int spawn_strike_team(UnitList& units, const SpawnContext& ctx, SpawnReport* report) {
    int n = 0;
    // By place, so the original's 36 to 56 come first; a platoon has soldiers only on the places its mods give it.
    for (int place = 0; place < game_data::kMaxStrikePlaces; ++place) {
        const int slot = game_data::strike_slot(place);
        if (static_cast<size_t>(slot) >= ctx.platoon.size() || !ctx.platoon[static_cast<size_t>(slot)]) continue;
        const game::units::Soldier& s = *ctx.platoon[static_cast<size_t>(slot)];
        char line[160];
        std::snprintf(line, sizeof line, "MISSCONT: Creating Unit [%d]: [%s],[%d]", slot, s.name.c_str(), s.slot);
        emit(ctx, line);
        const TypeId type = s.effective_type();
        if (!game::units::valid_type(type)) {
            diagnose(ctx, "mission.spawn_type", "Strike-Team Platz " + std::to_string(slot) + ": Typ ungültig");
            if (report) ++report->failed;
            continue;
        }
        // Lage (0, 0, 0) und Blick (0, 1, 0) wie die Beschreibung in 0x4f00e0; das Skript setzt das Team ab.
        Unit u = make_unit(type, Side::Human, {vec3{}, yaw_from_direction({0.0f, 1.0f, 0.0f})}, ctx);
        // Nachricht 0x233 mit add_slot_block_4b1470: wirksame Werte des Soldaten.
        const game::units::SoldierStats st = game::units::effective_stats(s, ctx.attr, ctx.career, {ctx.equipment});
        u.health = st[static_cast<size_t>(game::units::SoldierStat::Hp)];
        u.max_health = u.health;
        u.psi = st[static_cast<size_t>(game::units::SoldierStat::Psi)];
        // Integration Welle 9 (Befund w9-c1m2): auch das Tempo kommt aus dem Werteblock (SPD in km/h), sonst nahm die
        // Bewegung die SPD der Typzeile, bei Spezialisten 0.
        const float spd = st[static_cast<size_t>(game::units::SoldierStat::Spd)];
        if (spd > 0.0f) u.max_speed = spd * kSpeedFromSpd;
        // Nachricht 0x23c je Waffe (Soldat +0x88, +0x8c); die Werte setzt game::WeaponSystem beim Ausrüsten.
        // Tech items (+0x90, +0x94, message 0x240), game/tech.h.
        for (size_t k = 0; k < u.tech.size(); ++k)
            u.tech[k].type = game::units::item_in_use(s, game::units::kDevicePlaceOrder[k], ctx.equipment);
        for (size_t k = 0; k < u.weapons.size(); ++k)
            u.weapons[k].type = game::units::item_in_use(s, game::units::kWeaponPlaceOrder[k], ctx.equipment);
        u.flags |= game::units::UnitStrikeTeam | game::units::UnitCameraGroup;
        if (slot == game_data::kLieutenantSlot) u.flags |= game::units::UnitLeader;
        u.platoon_slot = slot;
        u.squads = game_data::starting_squads(place);
        const UnitId id = add_unit(units, std::move(u), report);
        if (report) report->names.emplace_back(id, s.name);
        ++n;
    }
    if (report) report->strike_team += n;
    return n;
}

UnitId spawn_unit(UnitList& units, const SpawnRequest& req, const SpawnContext& ctx, SpawnReport* report) {
    TypeId type = req.type;
    if (!req.type_name.empty()) {
        const std::optional<int> t = ctx.types.index_of(req.type_name);
        type = t ? static_cast<TypeId>(*t) : kNoType;
        if (!t) {
            diagnose(ctx, "mission.spawn_type", "Skript: Typ " + req.type_name + " unbekannt");
            if (report) ++report->failed;
            return kNoUnit;
        }
    }
    Unit u;
    if (game::units::valid_type(type)) {
        u = make_unit(type, req.side, {req.position, req.yaw}, ctx);
    } else if (!req.model.empty()) {
        // Reines Objekt (z.B. Käfig c1m1_bugcage.pow, c1m1a_create_bugcage_4e84e0): nur Modell, ohne Typ.
        u.kind = UnitKind::Object;
        u.side = req.side;
        u.flags |= game::units::UnitNoSelect;
        u.place(grounded(ctx, req.position), req.yaw);
    } else {
        diagnose(ctx, "mission.spawn_type", "Skript: weder Typ noch Modell");
        if (report) ++report->failed;
        return kNoUnit;
    }
    if (!req.model.empty()) u.model = req.model;
    u.label = req.label;
    u.flags |= req.flags;
    const UnitId id = add_unit(units, std::move(u), report);
    if (report) ++report->scripted;
    return id;
}

SpawnReport spawn_mission_units(UnitList& units, const SpawnContext& ctx) {
    SpawnReport r;
    spawn_placement(units, ctx, &r);    // 5: placement_file_import_487a90
    spawn_features(units, ctx, &r);     // 6: mission_object_callbacks_register_4f0df0
    spawn_nav_objects(units, ctx, &r);  // 7: misscont_spawn_uber_bugholes_4f1330
    spawn_strike_team(units, ctx, &r);  // 8: misscont_create_units_4f00e0
    // Eigene Zeilen (das Original zählt nicht je Typ).
    char line[200];
    for (size_t t = 0; t < r.per_type.size(); ++t) {
        if (r.per_type[t] == 0) continue;
        std::snprintf(line, sizeof line, "MISSCONT: Units [%s]: %d",
                      type_label(ctx.types, static_cast<TypeId>(t)).c_str(), r.per_type[t]);
        emit(ctx, line);
    }
    std::snprintf(line, sizeof line,
                  "MISSCONT: %d units created (placement %d, features %d, bugholes %d, strike team %d, failed %d)",
                  r.total(), r.placement, r.features, r.bugholes, r.strike_team, r.failed);
    emit(ctx, line);
    return r;
}

const ai::Formation* find_formation(const ai::FormationFile& file, std::string_view name) {
    for (const ai::Formation& f : file.formations) {
        if (f.name.size() != name.size()) continue;
        bool same = true;
        for (size_t i = 0; i < name.size() && same; ++i) {
            char x = f.name[i], y = name[i];
            if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
            same = x == y;
        }
        if (same) return &f;
    }
    return nullptr;
}

int land_strike_team(UnitList& units, vec3 position, vec3 facing, const ai::Formation* formation,
                     const GroundFn& ground) {
    return land_strike_team(units, position, facing, formation, ground, nullptr);
}

std::vector<TeamPlace> strike_team_places(UnitList& units, const LandingSite& site) {
    const auto& [position, facing, formation, ground, nav] = site;
    std::vector<Unit*> team = landing_team(units);
    std::vector<TeamPlace> out;
    if (team.empty()) return out;
    std::optional<ai::Formation> prepared;
    if (formation && !formation->slots.empty()) {
        prepared = *formation;
        ai::prepare_formation(*prepared);
    }
    const Rotation rot = prepared ? rotation_between(prepared->slots[0].orientation, facing) : Rotation{};
    size_t limit = team.size();
    if (prepared) limit = std::min(limit, static_cast<size_t>(std::max(prepared->count, 1)));
    // Without mods the soldiers beyond Count stay where they are, as in the original.
    std::optional<ExtraPlaces> extra;
    if (prepared && std::any_of(team.begin(), team.end(), [](const Unit* u) { return on_added_place(*u); }))
        extra.emplace(site, *prepared, rot);
    // Führer im Netz? Sonst prüft das Original die Plätze nicht (trace_point_move_4a0350 liefert 0).
    const vec3 lead = ground_at(ground, position);
    const bool lead_in_net = nav && nav->region_at(lead).has_value();
    for (size_t i = 0; i < team.size(); ++i) {
        vec3 p = position;
        vec3 dir = facing;
        if (prepared && i < limit && i < prepared->slots.size()) {
            p = position + rot.apply(prepared->slots[i].offset);
            dir = rot.apply(prepared->slots[i].orientation);
        } else if (prepared && i >= limit) {
            if (!extra) continue;  // dort: Schleife endet bei prog+0x68 (Count)
            if (const std::optional<vec3> free = extra->take(out))
                out.push_back({team[i]->id, *free, yaw_from_direction(dir)});
            else
                log::warn("Strike-Team: kein freier Platz für Einheit %u", team[i]->id);
            continue;
        }
        p = ground_at(ground, p);
        if (lead_in_net && i > 0 && !nav->region_at(p)) p = last_point_in_net(*nav, ground, lead, p);
        out.push_back({team[i]->id, p, yaw_from_direction(dir)});
    }
    return out;
}

int land_strike_team(UnitList& units, vec3 position, vec3 facing, const ai::Formation* formation,
                     const GroundFn& ground, const nav::NavMesh* nav) {
    const std::vector<TeamPlace> places = strike_team_places(units, {position, facing, formation, ground, nav});
    for (const TeamPlace& p : places) units.find(p.id)->place(p.position, p.yaw);
    return static_cast<int>(places.size());
}

std::optional<vec2> strike_team_centre(const UnitList& units) {
    float sx = 0.0f, sy = 0.0f;
    int n = 0;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        sx += u.position.x;
        sy += u.position.y;
        ++n;
    });
    if (n == 0) return std::nullopt;
    return vec2{sx / static_cast<float>(n), sy / static_cast<float>(n)};
}

int apply_placement_bug_data(UnitList& units, const MissionFiles& files, const SpawnReport& report,
                             const BugConfigFn& configure) {
    if (!configure) return 0;
    int n = 0;
    for (const auto& [index, id] : report.placement_units) {
        // unit_bug_data hat einen Eintrag je Einheit der Platzierung (load_mission_files), Daten nur für Bugs mit
        // gefundener Datendatei (bug_type_reads_bug_data).
        if (index >= files.unit_bug_data.size() || !files.unit_bug_data[index]) continue;
        Unit* u = units.find(id);
        if (!u) continue;
        configure(*u, *files.unit_bug_data[index]);
        ++n;
    }
    return n;
}

StrikeTeamCheck check_strike_team(const UnitList& units, const nav::NavMesh* nav, const GroundFn& ground) {
    StrikeTeamCheck c;
    units.for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam)) return;
        ++c.units;
        if (nav && nav->region_at(u.position)) ++c.in_nav;
        if (!ground || ground(u.position.x, u.position.y)) ++c.on_map;
    });
    return c;
}

world::GameCamera::MembersFn camera_members(const UnitList& units) {
    return [&units](std::vector<world::GameCamera::Member>& out) {
        out.clear();
        units.for_each([&](const Unit& u) {
            if (!u.alive() || !u.has(game::units::UnitCameraGroup)) return;
            world::GameCamera::Member m;
            m.unit = u.id;
            m.position = u.position;
            m.direction = {std::cos(u.yaw), std::sin(u.yaw), 0.0f};
            m.selected = u.selected();
            out.push_back(m);
        });
    };
}

}  // namespace restta::mission
