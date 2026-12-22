// Einheiten des Einsatzes anlegen (Belege im Kopf von mission/units.h; Nvidia-Stand, Basis 0x400000).
#include "mission/units.h"

#include "core/log.h"
#include "data/scan.h"
#include "game/units/model_names.h"
#include "mission/move.h"
#include "nav/nav_mesh.h"
#include "render/projection.h"
#include "render/scene_state.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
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

vec3 grounded(const SpawnContext& ctx, vec3 p) {
    if (ctx.ground) {
        if (const std::optional<float> z = ctx.ground(p.x, p.y)) p.z = *z;
    }
    return p;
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

}  // namespace

// ---------------------------------------------------------------------------------------------------------------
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

Unit make_unit(TypeId type, Side side, vec3 p, float yaw, const SpawnContext& ctx) {
    Unit u;
    u.type = type;
    u.kind = unit_kind(type);
    u.side = side;
    if (const game::units::AttrRecord* a = ctx.attr.find(type)) {
        // HP +0x44 -> Einheit +0x84 (Kopf von units.h).
        // ABWEICHUNG (offen): Waffentypen als Einheit (Twin50 0xc6, Twin80 0xc7: HP-Spalte ist der Schaden, -30 und
        // -40) und Spezialisten-Zeilen (z.B. 116 TERRAN_COMBATENG: HP 0, nur Zuschlag zum Grundtyp) haben keine
        // positive Gesundheit. Wo das Original die Gesundheit solcher Einheiten hernimmt, ist nicht gelesen; hier
        // bleibt die Vorgabe 1, damit sie nicht schon beim Anlegen als tot gelten.
        if (a->stats.hp > 0.0f) {
            u.health = a->stats.hp;
            u.max_health = a->stats.hp;
        } else if (u.kind == UnitKind::Soldier) {
            // Integration Welle 9 (Befund w9-c1m2): Spezialistenzeilen der Soldaten (z.B. 120 TERRAN_MEDIC: HP 0, SPD
            // 0) sind Zuschläge zum Grundtyp. unit_new_4aef70 legt den Soldaten mit Grundtyp 122 an,
            // add_slot_block_4b1470 addiert die Zeile des Spezialisten; ohne das stand ein Sanitäter mit Tempo 0 und
            // Gesundheit 1.
            if (const game::units::AttrRecord* base = ctx.attr.find(game::units::kDefaultSoldierType)) {
                const float hp = base->stats.hp + a->stats.hp;
                if (hp > 0.0f) {
                    u.health = hp;
                    u.max_health = hp;
                }
                const float spd = base->stats.spd + a->stats.spd;
                if (spd > 0.0f) u.max_speed = spd * kSpeedFromSpd;
            }
        }
        // SIZE +0x64 -> Einheit +0xa4, Radius (vermutet); 0 bleibt bei der Vorgabe von Unit.
        if (a->stats.size > 0.0f) u.radius = a->stats.size;
    }
    if (const game::units::TypeEntry* e = ctx.types.entry(type)) {
        if (const std::optional<game::units::AnimsRule> rule = game::units::anims_rule(type, e->class_id)) {
            bool female = false;
            if (const game::units::AttrRecord* m = ctx.attr.find(rule->model_type))
                female = (m->flags & kAttrFemale) != 0;
            u.model = game::units::anims_model_path(*rule, ctx.types.entries(), female);
        }
    }
    if (u.kind == UnitKind::Structure) u.flags |= game::units::UnitNoSelect;
    u.place(grounded(ctx, p), yaw);
    return u;
}

// ---------------------------------------------------------------------------------------------------------------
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
        Unit u = make_unit(type, side_from_mask(pu.owner_mask), pu.position,
                           yaw_from_direction(placement_facing(pu.facing)), ctx);
        // Bauwerke behalten die Höhe der Platzierung (der Editor setzt sie auf den Boden an ihrer Stelle): Die
        // Bodenhöhe mit Kartenobjekten läge bei einem Schneehügel auf dem Hügel selbst, 7 bis 10 m über der Marke,
        // die C2M1 im Abstand von 5 m erwartet (0x573bb8, vec3_distance_53c990). Ohne Höhe (0) gilt der Boden.
        if (u.kind == UnitKind::Structure && pu.position.z != 0.0f) u.place(pu.position, u.yaw);
        if (const MissionDataFile* df = data_file_of(files, pu)) {
            const UnitData& d = df->unit;
            if (d.label) u.label = *d.label;
            // SetDormant (Nachricht 0x225) und Visible (0x228): Wirkung im Original nicht gelesen; Abbildung auf die
            // Flags der Laufzeiteinheit ist eine Festlegung der Engine.
            if (d.dormant && *d.dormant) u.flags |= game::units::UnitAsleep;
            if (d.visible && !*d.visible) u.flags |= game::units::UnitHidden;
            // ORIGINAL: plparse_scale_493570 multipliziert nur die Gesundheit +0x84 und nur, wenn die Einheit beim
            // Lesen der nächsten P-Zeile entsteht (PlacementUnit::runs_hp_scale).
            if (d.hp_scale && pu.runs_hp_scale) u.health *= *d.hp_scale;
        }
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
            Unit u = make_unit(rule.type, rule.side, f.position, yaw_from_direction({0.0f, 1.0f, 0.0f}), ctx);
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
    int n = 0;
    const auto spawn_at = [&](const nav::NavNode& node) {
        if (!ctx.attr.find(kTypeBughole)) {
            emit(ctx, "[MISSCONT] Error: Failed to auto-create Dynamic Bughole Unit");  // 0x5856d4
            if (report) ++report->failed;
            return;
        }
        Unit u = make_unit(kTypeBughole, Side::Computer, node.pos, 0.0f, ctx);
        // Beschreibung Wort 14 = Knoten: das Loch kennt seinen Knoten; hier über die Notiz (bh_<Notiz>.txt, 0x43cf10).
        u.label = node.note;
        add_unit(units, std::move(u), report);
        ++n;
    };
    net.for_each_of_type(nav::kTypeBughole, [&](nav::NodeIndex i) {
        const nav::NavNode& node = net.node(i);
        if (node.removed || !(node.flags & kNodeBughole)) return true;
        if (!(node.flags & kNodeUber)) {
            spawn_at(node);
            return true;
        }
        // Uber-Wanzenloch: "%d %d %d" (0x585714), zweite Zahl = Anzahl.
        data::Scanner s(node.note);
        int32_t a = 0, k = 0, c = 0;
        s.i32(a).space().i32(k).space().i32(c);
        if (s.fields() != 3) {
            emit(ctx, "[MISSCONT] Uber-bughole creation, failed to parse note string.");  // 0x58564c
            diagnose(ctx, "mission.uber_note", "Knoten " + std::to_string(node.id) + ": Notiz " + node.note);
            return true;
        }
        // Kandidaten: Nachbarn über die Kanten ohne 0x4000000 (list_foreach_others_48d950, node_collect_4f1300).
        std::vector<nav::NodeIndex> candidates;
        for (const nav::LinkIndex l : node.links) {
            const nav::NodeIndex other = net.link(l).other(i);
            if (other == nav::kNoIndex || (net.node(other).flags & kNodeUber)) continue;
            if (candidates.size() < kUberMaxCandidates) candidates.push_back(other);
        }
        if (k < 0 || candidates.size() < static_cast<size_t>(k)) {
            emit(ctx, "[MISSCONT] Uber-bughole creation, less than minimum number of nodes.");  // 0x58568c
            return true;
        }
        for (int32_t left = k; left > 0; --left) {
            // ABWEICHUNG: ohne Zufall des Einsatzes immer der erste Kandidat (das Original zieht rand()).
            const size_t idx = ctx.rng ? static_cast<size_t>(ctx.rng->next()) % candidates.size() : 0;
            // Lage: Der Nachbau (text_4f.cpp) legt jedes Loch an der Lage des Uber-Knotens an, der gezogene Kandidat
            // wird nur aus der Liste genommen; ungeprüft, in der Installation gibt es kein Uber-Wanzenloch.
            spawn_at(node);
            candidates.erase(candidates.begin() + static_cast<std::ptrdiff_t>(idx));
        }
        return true;
    });
    if (report) report->bugholes += n;
    return n;
}

int spawn_strike_team(UnitList& units, const SpawnContext& ctx, SpawnReport* report) {
    int n = 0;
    for (int slot = kStrikeTeamFirstSlot; slot < kStrikeTeamFirstSlot + kStrikeTeamSlots; ++slot) {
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
        Unit u = make_unit(type, Side::Human, vec3{}, yaw_from_direction({0.0f, 1.0f, 0.0f}), ctx);
        // Nachricht 0x233 mit add_slot_block_4b1470: wirksame Werte des Soldaten.
        const game::units::SoldierStats st = game::units::effective_stats(s, ctx.attr);
        u.health = st[static_cast<size_t>(game::units::SoldierStat::Hp)];
        u.max_health = u.health;
        // Integration Welle 9 (Befund w9-c1m2): auch das Tempo kommt aus dem Werteblock (SPD in km/h), sonst nahm die
        // Bewegung die SPD der Typzeile, bei Spezialisten 0.
        const float spd = st[static_cast<size_t>(game::units::SoldierStat::Spd)];
        if (spd > 0.0f) u.max_speed = spd * kSpeedFromSpd;
        // Nachricht 0x23c je Waffe (Soldat +0x88, +0x8c); die Werte setzt game::WeaponSystem beim Ausrüsten.
        // Technik (+0x90, +0x94, Nachricht 0x240) hat in der Laufzeiteinheit keinen Platz.
        u.weapons[0].type = s.equipment[game::units::kWeapon0];
        u.weapons[1].type = s.equipment[game::units::kWeapon1];
        u.flags |= game::units::UnitStrikeTeam | game::units::UnitCameraGroup;
        if (slot == kLieutenantSlot) u.flags |= game::units::UnitLeader;
        u.platoon_slot = slot;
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
        u = make_unit(type, req.side, req.position, req.yaw, ctx);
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

int land_strike_team(UnitList& units, vec3 position, vec3 facing, const ai::Formation* formation,
                     const GroundFn& ground, const nav::NavMesh* nav) {
    // formation_apply_492390: Einheiten der Gruppe mit Flag 23, höchstens 24.
    std::vector<Unit*> team;
    units.for_each([&](Unit& u) {
        if (u.alive() && u.has(game::units::UnitCameraGroup) && team.size() < kFormationMaxUnits) team.push_back(&u);
    });
    if (team.empty()) return 0;
    // Führer nach vorn (dort: Kennung gleich leader_key oder größter Rang +0x58; hier UnitLeader).
    for (size_t i = 1; i < team.size(); ++i) {
        if (team[i]->has(game::units::UnitLeader) && !team[0]->has(game::units::UnitLeader)) {
            std::rotate(team.begin(), team.begin() + static_cast<std::ptrdiff_t>(i),
                        team.begin() + static_cast<std::ptrdiff_t>(i) + 1);
            break;
        }
    }
    std::optional<ai::Formation> prepared;
    if (formation && !formation->slots.empty()) {
        prepared = *formation;
        ai::prepare_formation(*prepared);
    }
    const Rotation rot = prepared ? rotation_between(prepared->slots[0].orientation, facing) : Rotation{};
    size_t limit = team.size();
    if (prepared) limit = std::min(limit, static_cast<size_t>(std::max(prepared->count, 1)));
    const auto ground_at = [&](vec3 p) {
        if (ground) {
            if (const std::optional<float> z = ground(p.x, p.y)) p.z = *z;
        }
        return p;
    };
    // Führer im Netz? Sonst prüft das Original die Plätze nicht (trace_point_move_4a0350 liefert 0).
    const vec3 lead = ground_at(position);
    const bool lead_in_net = nav && nav->region_at(lead).has_value();
    int n = 0;
    for (size_t i = 0; i < team.size(); ++i) {
        vec3 p = position;
        vec3 dir = facing;
        if (prepared && i < limit && i < prepared->slots.size()) {
            p = position + rot.apply(prepared->slots[i].offset);
            dir = rot.apply(prepared->slots[i].orientation);
        } else if (prepared && i >= limit) {
            continue;  // dort: Schleife endet bei prog+0x68 (Count)
        }
        p = ground_at(p);
        if (lead_in_net && i > 0 && !nav->region_at(p)) {
            // Näherung des Bewegungstests (Kopf der Funktion in units.h): letzter Punkt im Netz auf der Strecke.
            float lo = 0.0f, hi = 1.0f;
            for (int k = 0; k < 16; ++k) {
                const float mid = 0.5f * (lo + hi);
                if (nav->region_at(ground_at(lead + (p - lead) * mid)))
                    lo = mid;
                else
                    hi = mid;
            }
            p = ground_at(lead + (p - lead) * lo);
        }
        team[i]->place(p, yaw_from_direction(dir));
        ++n;
    }
    return n;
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

// ---------------------------------------------------------------------------------------------------------------
// Debug

std::string_view unit_kind_name(UnitKind kind) {
    switch (kind) {
        case UnitKind::Soldier:
            return "soldat";
        case UnitKind::Bug:
            return "bug";
        case UnitKind::Vehicle:
            return "fahrzeug";
        case UnitKind::Structure:
            return "struktur";
        case UnitKind::Object:
            return "objekt";
    }
    return "?";
}

std::string_view side_name(Side side) {
    return side == Side::Human ? "mensch" : "computer";
}

std::string_view order_name(game::units::OrderKind kind) {
    switch (kind) {
        case game::units::OrderKind::None:
            return "keiner";
        case game::units::OrderKind::Move:
            return "bewegen";
        case game::units::OrderKind::Attack:
            return "angreifen";
        case game::units::OrderKind::Stop:
            return "halt";
        case game::units::OrderKind::Hold:
            return "halten";
        case game::units::OrderKind::Follow:
            return "folgen";
        case game::units::OrderKind::Heal:
            return "heilen";
        case game::units::OrderKind::Repair:
            return "reparieren";
        case game::units::OrderKind::LayMines:
            return "minen legen";
    }
    return "?";
}

std::string unit_flag_names(uint32_t flags) {
    static constexpr std::pair<uint32_t, std::string_view> kNames[] = {
        {game::units::UnitSelected, "gewählt"},      {game::units::UnitDead, "tot"},
        {game::units::UnitHidden, "verborgen"},      {game::units::UnitInvulnerable, "unverwundbar"},
        {game::units::UnitScripted, "skript"},       {game::units::UnitStrikeTeam, "striketeam"},
        {game::units::UnitNoSelect, "nichtwählbar"}, {game::units::UnitLeader, "leutnant"},
        {game::units::UnitAsleep, "schläft"},        {game::units::UnitCameraGroup, "kamera"},
    };
    std::string s;
    uint32_t rest = flags;
    for (const auto& [bit, name] : kNames) {
        if (!(flags & bit)) continue;
        if (!s.empty()) s += ',';
        s += name;
        rest &= ~bit;
    }
    if (rest) {
        char b[16];
        std::snprintf(b, sizeof b, "0x%x", rest);
        if (!s.empty()) s += ',';
        s += b;
    }
    return s.empty() ? std::string("-") : s;
}

namespace {

std::string_view state_name(game::units::UnitState s) {
    switch (s) {
        case game::units::UnitState::Idle:
            return "ruht";
        case game::units::UnitState::Moving:
            return "bewegt";
        case game::units::UnitState::Attacking:
            return "greift an";
        case game::units::UnitState::Dying:
            return "stirbt";
        case game::units::UnitState::Dead:
            return "tot";
    }
    return "?";
}

std::string_view behaviour_name(game::units::Behaviour b) {
    switch (b) {
        case game::units::Behaviour::Normal:
            return "normal";
        case game::units::Behaviour::Stealth:
            return "stealth";
        case game::units::Behaviour::Aggressive:
            return "aggressive";
        case game::units::Behaviour::Berserk:
            return "berserk";
    }
    return "?";
}

std::string_view anim_name(game::units::UnitAnim a) {
    switch (a) {
        case game::units::UnitAnim::Idle:
            return "idle";
        case game::units::UnitAnim::Walk:
            return "walk";
        case game::units::UnitAnim::Run:
            return "run";
        case game::units::UnitAnim::Fire:
            return "fire";
        case game::units::UnitAnim::Hit:
            return "hit";
        case game::units::UnitAnim::Die:
            return "die";
        case game::units::UnitAnim::Dead:
            return "dead";
        case game::units::UnitAnim::Special:
            return "special";
        case game::units::UnitAnim::Treat:
            return "treat";
    }
    return "?";
}

std::string short_type(const game::units::TypeCatalog& types, TypeId type) {
    if (type == kNoType) return "-";
    std::string_view n = types.name_of(type);
    if (n.empty()) return std::to_string(type);
    constexpr std::string_view kPrefix = "ST_UNIT_TYPE_";
    if (n.substr(0, kPrefix.size()) == kPrefix) n.remove_prefix(kPrefix.size());
    return std::string(n);
}

std::string vec_text(vec3 v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.2f,%.2f,%.2f", v.x, v.y, v.z);
    return b;
}

}  // namespace

UnitDebug::UnitDebug(const UnitList& units, const game::units::TypeCatalog& types) : units_(units), types_(types) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

void UnitDebug::register_debug(debug::Registry& registry) {
    reg_units_ = debug::Registration(
        registry, registry.add("units",
                               "units: Einheiten des Einsatzes (Kennung, Label, Typ, Art, Partei, Lage, Gesundheit, "
                               "Auftrag, Flags) und Zahl je Partei",
                               [this](const debug::Args& a, debug::Output& out) { return cmd_units(a, out); }));
    reg_unit_ = debug::Registration(
        registry, registry.add("unit", "unit ID|LABEL: alle Felder einer Einheit",
                               [this](const debug::Args& a, debug::Output& out) { return cmd_unit(a, out); }));
    reg_target_ = debug::Registration(
        registry,
        registry.add_target("unit", "unit:LABEL|ID|NAME: Bildschirmpunkt einer Einheit",
                            [this](std::string_view name, std::string& error) { return resolve(name, error); }));
}

std::string_view UnitDebug::name_of(UnitId id) const {
    for (const auto& [uid, name] : names_)
        if (uid == id) return name;
    return {};
}

const Unit* UnitDebug::lookup(std::string_view name) const {
    if (name.empty()) return nullptr;
    if (const Unit* u = units_.find_label(name)) return u;
    int id = 0;
    if (debug::parse_int(name, id) && id > 0) {
        if (const Unit* u = units_.find(static_cast<UnitId>(id))) return u;
    }
    for (const auto& [uid, n] : names_) {
        if (n.size() != name.size()) continue;
        bool same = true;
        for (size_t i = 0; i < n.size() && same; ++i) {
            char x = n[i], y = name[i];
            if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
            same = x == y;
        }
        if (same) return units_.find(uid);
    }
    return nullptr;
}

debug::Outcome UnitDebug::cmd_units(const debug::Args& args, debug::Output& out) const {
    (void)args;
    int alive[2] = {0, 0}, dead[2] = {0, 0};
    units_.for_each([&](const Unit& u) {
        const std::string_view name = name_of(u.id);
        out.print(
            "%u label=%s name=%.*s typ=%s art=%.*s partei=%.*s lage=%s gesundheit=%.1f/%.1f auftrag=%.*s "
            "flags=%s",
            u.id, u.label.empty() ? "-" : u.label.c_str(), static_cast<int>(name.empty() ? 1 : name.size()),
            name.empty() ? "-" : name.data(), short_type(types_, u.type).c_str(),
            static_cast<int>(unit_kind_name(u.kind).size()), unit_kind_name(u.kind).data(),
            static_cast<int>(side_name(u.side).size()), side_name(u.side).data(), vec_text(u.position).c_str(),
            u.health, u.max_health, static_cast<int>(order_name(u.order.kind).size()), order_name(u.order.kind).data(),
            unit_flag_names(u.flags).c_str());
        const int s = u.side == Side::Human ? 0 : 1;
        if (u.alive())
            ++alive[s];
        else
            ++dead[s];
    });
    out.print("mensch: %d lebend, %d tot", alive[0], dead[0]);
    out.print("computer: %d lebend, %d tot", alive[1], dead[1]);
    out.print("gesamt: %zu", units_.size());
    return debug::Outcome::done();
}

debug::Outcome UnitDebug::cmd_unit(const debug::Args& args, debug::Output& out) const {
    if (args.empty()) return debug::Outcome::failed("unit: ID oder LABEL fehlt");
    const Unit* u = lookup(args[0]);
    if (!u) return debug::Outcome::failed("unit: Einheit " + args[0] + " nicht gefunden");
    const std::string_view name = name_of(u->id);
    out.print("kennung: %u", u->id);
    out.print("label: %s", u->label.empty() ? "-" : u->label.c_str());
    out.print("name: %.*s", static_cast<int>(name.empty() ? 1 : name.size()), name.empty() ? "-" : name.data());
    out.print("typ: %s (%d)", short_type(types_, u->type).c_str(), u->type);
    out.print("art: %.*s", static_cast<int>(unit_kind_name(u->kind).size()), unit_kind_name(u->kind).data());
    out.print("partei: %.*s", static_cast<int>(side_name(u->side).size()), side_name(u->side).data());
    out.print("flags: %s", unit_flag_names(u->flags).c_str());
    out.print("zugplatz: %d", u->platoon_slot);
    out.print("trupp: %d", u->squad);
    out.print("besitzer: %u", u->owner);
    out.print("lage: %s", vec_text(u->position).c_str());
    out.print("blick: %.3f", u->yaw);
    out.print("tempo: %s", vec_text(u->velocity).c_str());
    out.print("radius: %.2f", u->radius);
    out.print("höhe: %.2f", u->height);
    out.print("höchsttempo: %.2f", u->max_speed);
    out.print("zustand: %.*s", static_cast<int>(state_name(u->state).size()), state_name(u->state).data());
    out.print("verhalten: %.*s", static_cast<int>(behaviour_name(u->behaviour).size()),
              behaviour_name(u->behaviour).data());
    out.print("gesundheit: %.2f/%.2f", u->health, u->max_health);
    out.print("auftrag: %.*s punkt=%s ziel=%u formation=%d nummer=%u",
              static_cast<int>(order_name(u->order.kind).size()), order_name(u->order.kind).data(),
              vec_text(u->order.point).c_str(), u->order.target, u->order.formation, u->order.serial);
    out.print("ziel: %u", u->target);
    out.print("getötet von: %u", u->killer);
    for (size_t i = 0; i < u->weapons.size(); ++i) {
        const game::units::WeaponState& w = u->weapons[i];
        out.print("waffe %zu: %s reichweite=%.1f..%.1f munition=%d abklingen=%d schüsse=%u", i,
                  short_type(types_, w.type).c_str(), w.min_range, w.range, w.ammo, w.cooldown_ticks, w.shots);
    }
    out.print("animation: %.*s seit tick %llu", static_cast<int>(anim_name(u->anim).size()), anim_name(u->anim).data(),
              static_cast<unsigned long long>(u->anim_since_tick));
    out.print("modell: %s", u->model.empty() ? "-" : u->model.c_str());
    return debug::Outcome::done();
}

std::optional<debug::Point> UnitDebug::resolve(std::string_view name, std::string& error) const {
    const Unit* u = lookup(name);
    if (!u) {
        error = "Einheit " + std::string(name) + " nicht gefunden";
        return std::nullopt;
    }
    if (u->has(game::units::UnitHidden)) {
        error = "Einheit " + std::string(name) + " ist verborgen";
        return std::nullopt;
    }
    const std::optional<world::CameraView> cv = view_ ? view_() : std::nullopt;
    if (!cv) {
        error = "keine Ansicht (noch kein Bild des Einsatzes)";
        return std::nullopt;
    }
    // Mitte in halber Höhe (Lage nach dem letzten Tick; die Zwischenbilder weichen höchstens einen Tick ab).
    const vec3 p = u->position + vec3{0.0f, 0.0f, u->height * 0.5f};
    const vec3 v = transform_point(cv->world_to_view, p);
    if (!(v.z < -cv->view.near_z)) {
        error = "Einheit " + std::string(name) + " liegt hinter der Kamera";
        return std::nullopt;
    }
    const render::ScreenVertex s = render::project(render::derive_terms(cv->view), v);
    if (!(s.x >= 0.0f && s.y >= 0.0f && s.x < static_cast<float>(cv->width) && s.y < static_cast<float>(cv->height))) {
        error = "Einheit " + std::string(name) + " liegt außerhalb der Fläche";
        return std::nullopt;
    }
    return debug::Point{static_cast<int>(std::floor(s.x)), static_cast<int>(std::floor(s.y))};
}

}  // namespace restta::mission
