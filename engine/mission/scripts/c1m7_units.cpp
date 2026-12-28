// Missionsskript C1M7: what the script does to units (finding, protecting, waking and moving them, Sigma 5 hauling the
// brain, fading at the exit, counting). The rest of the script is in c1m7.cpp and c1m7_trigger.cpp, the flow and
// evidence in the heads of c1m7.cpp and c1m7.h.
#include "mission/scripts/c1m7.h"

#include "core/files.h"
#include "game_data/platoon_layout.h"
#include "mission/commands.h"
#include "mission/scripts/script_support.h"

#include <algorithm>
#include <cstdlib>
#include <utility>
#include <vector>

namespace restta::mission::scripts {

namespace {

float dist_sq(vec3 a, vec3 b) {
    const vec3 d = a - b;
    return dot(d, d);
}

// Platz im Zug zu Gruppe und Platz in der Gruppe (Zugplätze 0..20 wie 0x5b7e90 +0x94 +500 .. +0x248).
struct SlotGroup {
    const char* fmt;
    int first, count;
};
constexpr SlotGroup kSlotGroups[] = {
    {"C1M7: Squad1 Slot=%d UnitID=%d set to non-passive", 0, 6},       // 0x575850, +500..+0x20c
    {"C1M7: Squad2 Slot=%d UnitID=%d set to non-passive", 6, 6},       // 0x57581c, +0x20c..+0x224
    {"C1M7: Squad3 Slot=%d UnitID=%d set to non-passive", 12, 6},      // 0x5757e8, +0x224..+0x23c
    {"C1M7: Specialist Slot=%d UnitID=%d set to non-passive", 18, 3},  // 0x5757b0, +0x23c..+0x248
    // Places of mods (tables/limits.ini), empty without.
    {"C1M7: Added Slot=%d UnitID=%d set to non-passive", game_data::kStrikeTeamSlots,
     game_data::kMaxStrikePlaces - game_data::kStrikeTeamSlots},
};

// Fields of a message to a unit besides its number (UnitControl, see c1m7.h): b = value, value = float value, pos.
struct ControlFields {
    int32_t b = 0;
    float value = 0.0f;
    vec3 pos;
};

// Nachricht des Originals an eine Einheit als EventKind::UnitControl (13.73); ohne Einheit nichts.
void unit_message(ScriptHost& host, UnitId unit, int32_t msg, const ControlFields& fields = {}) {
    if (unit == kNoUnit) return;
    GameEvent e;
    e.kind = EventKind::UnitControl;
    e.unit = unit;
    e.a = msg;
    e.b = fields.b;
    e.value = fields.value;
    e.pos = fields.pos;
    host.events().push(std::move(e));
}

bool alive(ScriptHost& host, UnitId id) {
    const Unit* u = host.units().find(id);
    return u && u->alive();
}

}  // namespace

// c1m7_find_troopers_cb_4d0cf0 für jede Einheit (Nachricht 0x12b an UNIMAN): DeSilva über den Typ, Zim über das Label,
// "Troop%i" über die ersten 5 Zeichen und sscanf, "Escort" in Reihenfolge der Einheiten.
void C1m7Script::find_troopers(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    std::vector<UnitId> ids;
    host.units().for_each([&](const Unit& u) {
        if (u.side == Side::Human && u.kind != game::units::UnitKind::Object) ids.push_back(u.id);
    });
    for (const UnitId id : ids) {
        Unit* u = host.units().find(id);
        if (!u) continue;
        if (u->type == static_cast<game::units::TypeId>(v.desilva_type)) {
            desilva_ = id;
            u->flags |= game::units::UnitAsleep;  // 0x225 mit 1 (SetDormant, L_427bf8)
            unit_message(host, id, 0x41c, {.b = 0xc0000});
            unit_message(host, id, 0x226, {.b = 1});
            u->flags |= game::units::UnitHidden;  // 0x228 mit 0 (Visible aus, L_427cfa)
            continue;
        }
        if (files::iequals(u->label, kC1m7Zim)) {
            zim_ = id;
            continue;
        }
        if (u->label.size() >= kC1m7Troop.size() &&
            files::iequals(std::string_view(u->label).substr(0, kC1m7Troop.size()), kC1m7Troop)) {
            // crt_sscanf("Troop%i"): Zahl nach "Troop" mit Basis wie %i ("Troop01" ist 1, oktal); +0x8c + i * 4
            // (i = 1..5 -> +0x90..+0xa0, i = 0 ist der Platz von Zim). ABWEICHUNG: Das Original schreibt ohne
            // Grenzprüfung; Nummern außerhalb 0..5 werden übergangen.
            const int i = static_cast<int>(std::strtol(u->label.c_str() + kC1m7Troop.size(), nullptr, 0));
            logf(host, "C1M7: Found Sigma5 trooper <%s> UnitID=%u", u->label.c_str(), id);  // 0x575314
            if (i == 0)
                zim_ = id;
            else if (i >= 1 && i <= 5)
                troops_[i - 1] = id;
            continue;
        }
        if (files::iequals(u->label, kC1m7Escort)) {
            // ABWEICHUNG: höchstens vier Begleiter (+0xa8..+0xb4); das Original zählt +0xb8 ohne Grenze weiter.
            if (escort_count_ >= 4) continue;
            escorts_[escort_count_++] = id;
            logf(host, "C1M7: Found Escort trooper UnitID=%u", id);  // 0x5752e4
        }
    }
}

// c1m7_protect_sigma5_4d1d40: 0x423 mit 1 an Zim und die fünf Soldaten (vermutet: unverwundbar).
void C1m7Script::protect_sigma5(ScriptHost& host) {
    host.log("C1M7: Protect Sigma 5");  // 0x575780
    const auto protect = [&](UnitId id) {
        if (Unit* u = host.units().find(id)) u->flags |= game::units::UnitInvulnerable;
    };
    protect(zim_);
    for (const UnitId id : troops_) protect(id);
}

// c1m7_protect_escorts_4d1dc0
void C1m7Script::protect_escorts(ScriptHost& host) {
    host.log("C1M7: Protect escorts");  // 0x575798
    for (const UnitId id : escorts_)
        if (Unit* u = host.units().find(id)) u->flags |= game::units::UnitInvulnerable;
}

// c1m7_make_strike_team_non_passive_4d1e10: 0x260 an jede Einheit der 21 Zugplätze, Logzeile je Gruppe.
void C1m7Script::make_strike_team_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Strike team non-passive");  // 0x575884
    for (const SlotGroup& g : kSlotGroups) {
        for (int i = 0; i < g.count; ++i) {
            UnitId id = kNoUnit;
            host.units().for_each([&](const Unit& u) {
                if (id == kNoUnit && u.has(game::units::UnitStrikeTeam) && strike_team_place(u) == g.first + i)
                    id = u.id;
            });
            if (id == kNoUnit) continue;
            logf(host, g.fmt, i, id);
            unit_message(host, id, 0x260);
        }
    }
}

// c1m7_make_sigma5_non_passive_4d33e0
void C1m7Script::make_sigma5_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Sigma5 non-passive");  // 0x575aac
    if (alive(host, zim_)) unit_message(host, zim_, 0x260);
    for (const UnitId id : troops_)
        if (host.units().find(id)) unit_message(host, id, 0x260);
}

// c1m7_escorts_non_passive_4d34a0
void C1m7Script::make_escorts_non_passive(ScriptHost& host) {
    host.log("C1M7: Make Escorts non-passive");  // 0x575acc
    for (const UnitId id : escorts_)
        if (host.units().find(id)) unit_message(host, id, 0x260);
}

// c1m7_enable_sigma5_4d1c00: Zim und die Soldaten aufwecken (0x225 mit 0), Steuerblock 0x20 mit 4, Laufen (0x266) zu
// 0x574be8 bzw. 0x574b28 + i, nicht mehr passiv (0x260). Flags +0x18 &= 0xefbfffff | 0x200000: Bedeutung offen.
void C1m7Script::enable_sigma5(ScriptHost& host) {
    host.log("C1M7: Enable Sigma5");  // 0x575768
    const auto enable = [&](UnitId id, vec3 target) {
        Unit* u = host.units().find(id);
        if (!u) return;
        unit_message(host, id, game::kUnitControlCostClass, {.b = 4});
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        move(host, id, target);
        unit_message(host, id, 0x260);
    };
    enable(zim_, c1m7_values().zim_target.p);
    for (int i = 0; i < 5; ++i) enable(troops_[i], c1m7_sigma5_targets()[static_cast<size_t>(i)].p);
}

// c1m7_enable_escorts_4d2180: aufwecken, sichtbar (0x228 mit 1), laufen zu 0x574ab8 + i.
void C1m7Script::enable_escorts(ScriptHost& host) {
    host.log("C1M7: Enable escorts");  // 0x5758a8
    for (int i = 0; i < escort_count_; ++i) {
        Unit* u = host.units().find(escorts_[i]);
        if (!u) continue;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden);
        move(host, escorts_[i], c1m7_escort_targets()[static_cast<size_t>(i)].p);
    }
}

// c1m7_send_escorts_to_retrieval_zone_4d2230
void C1m7Script::send_escorts_to_retrieval_zone(ScriptHost& host) {
    host.log("C1M7: Send escorts to retrieval zone");  // 0x5758c0
    for (int i = 0; i < escort_count_; ++i)
        if (host.units().find(escorts_[i])) move(host, escorts_[i], rzone_);
}

// c1m7_sigma5_begins_hauling_brain_4d22b0: 0x232 mit der Richtung (0, 1, 0) an die Soldaten; Ton 0x183 an Soldat 0,
// 0x18c an Soldat 1, y von Soldat 1 nach +0xfc.
// ABWEICHUNG: 0x232 startet im Original eine Trage-Animation, die die Soldaten in die Richtung bewegt (L_427ea6 mit
// wounded_pow_load_42bef0; ihr Tempo ist offen). Die Engine hat sie nicht, ohne Ersatz stünden Sigma 5 und das Gehirn
// still. Hier läuft jeder in der Richtung bis zur y-Lage des Ausgangs von Zim (0x574bf8), so langsam, dass der Weg die
// Kamerafahrt des Bergens dauert (30 s, 0x55c3bc; vermutet). Für den Sieg ohne Bedeutung.
void C1m7Script::sigma5_begins_hauling(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    host.log("C1M7: Sigma5 begins hauling brain to exit");  // 0x5758e8
    for (int i = 0; i < 5; ++i) {
        Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        unit_message(host, troops_[i], 0x232, {.pos = v.haul_direction.p});
        const float way = v.zim_exit.p.y - u->position.y;
        if (way > 0.0f) {
            u->max_speed = static_cast<float>(way / v.shot_end_seconds);  // one float division, rounded like it
            move(host, troops_[i], vec3{u->position.x, v.zim_exit.p.y, u->position.z});
        }
        if (i == 0) host.play_effect(v.haul_sound_a, u->position);
        if (i == 1) {
            brain_y_ = u->position.y;
            host.play_effect(v.haul_sound_b, u->position);
        }
    }
}

// clear_unit_flags_ee7fffff_4d1bb0: Flags +0x18 &= 0xee7fffff an Zim und den Soldaten (direkt, keine Nachricht). Das
// löscht Bit 0x1000000 (schlafen, gesetzt von 0x225 in unit_message_427ad0) und die Bits 0x10000000 und 0x800000
// (Bedeutung offen, Marke kSignalC1m7UnitFlags).
void C1m7Script::clear_sigma5_flags(ScriptHost& host) {
    const auto clear = [&](UnitId id) {
        Unit* u = host.units().find(id);
        if (!u) return;
        u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep);
        signal(host, kSignalC1m7UnitFlags, {.a = static_cast<int32_t>(0xee7fffffu), .unit = id});
    };
    clear(zim_);
    for (const UnitId id : troops_) clear(id);
}

// fn_4d2330: Modell flare.pow (Maßstab 2) je Punkt first..last, Licht (Radius 60, Farbe 0xffffc8ff) und Partikel
// (Punkt + (0, 0, 1,5625), Richtung 0x574c58) über die Marke.
void C1m7Script::create_flares(ScriptHost& host, int first, int last) {
    for (int i = first; i <= last; ++i) {
        const vec3 p = c1m7_flares()[static_cast<size_t>(i)].p;
        SpawnRequest req;
        req.model = std::string(kC1m7FlarePath);
        req.position = p;
        req.flags = game::units::UnitNoSelect;
        flares_[i] = host.spawn(req);
        signal(host, kSignalC1m7Flare, {.a = i, .unit = flares_[i], .pos = p, .value = 60.0f});
        host.show({.kind = ScriptVisual::Kind::Flare, .at = p, .seconds = 60.0f});  // 0x4d29d0
    }
}

// c1m7_spitters_attack_sigma_4d34f0: Spucker (Typ 0x18, Computer) höchstens 110 m (Quadrat 12100) um 0x574c98 laufen
// je nach x zum Knoten "Right" (x größer) bzw. "Left" (Nachricht 0x317; hier Befehl Move, vermutet).
void C1m7Script::spitters_attack(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    const vec3 left = host.node_position(kC1m7Left).value_or(vec3{});
    const vec3 right = host.node_position(kC1m7Right).value_or(vec3{});
    int n_left = 0, n_right = 0;
    std::vector<std::pair<UnitId, bool>> moves;
    host.units().for_each([&](const Unit& u) {
        if (u.side != Side::Computer || u.type != static_cast<game::units::TypeId>(v.spitbug_type)) return;
        if (dist_sq(v.spitter_centre.p, u.position) > v.spitter_dist_sq) return;
        const bool r = v.spitter_centre.p.x < u.position.x;
        (r ? n_right : n_left)++;
        moves.emplace_back(u.id, r);
    });
    for (const auto& [id, r] : moves) {
        unit_message(host, id, 0x317, {.pos = r ? right : left});
        move(host, id, r ? right : left);
    }
    logf(host, "C1M7: Left  spitters attack Sigma5 = %d", n_left);   // 0x575b18
    logf(host, "C1M7: Right spitters attack Sigma5 = %d", n_right);  // 0x575aec
}

// release_npc_88_c0_4d3270: DeSilva wach (0x225 mit 0), Flags |= 0xc00000, Zugplatz (unit_slot_assign_4f1fa0 mit
// +0xc0), Bit 0 in +0x04. Vermutet: sie gehört danach zum Strike-Team.
void C1m7Script::release_desilva(ScriptHost& host) {
    Unit* u = host.units().find(desilva_);
    if (!u) return;
    u->flags &= ~static_cast<uint32_t>(game::units::UnitAsleep | game::units::UnitHidden);
    u->flags |= game::units::UnitStrikeTeam;
    bits2_ |= 1u;
}

// c1m7_units_fade_421_4d2570 mit c1m7_light_fade_4d27d0: Zim und die Soldaten blenden am Ausgang (y 1260) über 15 m aus
// (0x421, Deckkraft (1260 - y) / 15, unter 0 auf 0). Zim bei Deckkraft unter 0 löst 0x40000 aus, über y 1230 einmal
// Ton 0x183. Das Gehirn folgt der y-Bewegung von Soldat 1 und schickt Zim zum Ausgang, sobald es 17 m vor y 1258 ist.
// ABWEICHUNG: Die Engine zeichnet noch keine Deckkraft je Einheit (UnitControl 0x421 ohne Leser); bei Deckkraft 0 wird
// die Einheit bzw. das Gehirn verborgen, damit sie nicht am Ausgang stehen bleiben.
void C1m7Script::units_fade(ScriptHost& host) {
    fade_zim(host);
    const float troop1_y = fade_troops(host);
    fade_brain(host, troop1_y);
    brain_y_ = troop1_y;
}

void C1m7Script::fade_zim(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    Unit* z = host.units().find(zim_);
    if (!z) return;
    const float f = v.exit_y - z->position.y;
    if (f < v.ss4_seconds) {  // 0x55c4e4 (15) ist hier eine Strecke
        float a = f * v.fade_scale;
        if (a < 0.0f) {
            a = 0.0f;
            if (!(bits_ & kC1m7BitShotDone)) trigger(host, kC1m7BitShotDone);
        }
        if (a != zim_fade_) unit_message(host, zim_, 0x421, {.value = a});
        zim_fade_ = a;
        if (a <= 0.0f) z->flags |= game::units::UnitHidden;
    }
    if (!(bits_ & kC1m7BitExitSound) && z->position.y > v.exit_sound_y) {
        bits_ |= kC1m7BitExitSound;
        host.play_effect(v.haul_sound_a, z->position);
    }
}

float C1m7Script::fade_troops(ScriptHost& host) {
    const C1m7Values& v = c1m7_values();
    float troop1_y = 0.0f;
    for (int i = 0; i < 5; ++i) {
        Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        const float f = v.exit_y - u->position.y;
        if (f < v.ss4_seconds) {
            float a = f * v.fade_scale;
            if (a < 0.0f) a = 0.0f;
            if (a != fade_[i]) unit_message(host, troops_[i], 0x421, {.b = 1, .value = a});
            fade_[i] = a;
            if (a <= 0.0f) u->flags |= game::units::UnitHidden;
        }
        if (i == 1) troop1_y = u->position.y;
    }
    return troop1_y;
}

// c1m7_light_fade_4d27d0(Gehirn, y von Soldat 1 - +0xfc).
void C1m7Script::fade_brain(ScriptHost& host, float troop1_y) {
    const C1m7Values& v = c1m7_values();
    Unit* b = host.units().find(brain_);
    if (!b) return;
    b->place(vec3{b->position.x, b->position.y + (troop1_y - brain_y_), b->position.z}, b->yaw);
    const float f = v.brain_exit_y - b->position.y;
    if (f < v.ss7b_seconds) {                              // 0x55c6b8 (17) als Strecke
        brain_fade_ = std::max(0.0f, f * (1.0f / 17.0f));  // 0x55c8a0
        if (brain_fade_ <= 0.0f) b->flags |= game::units::UnitHidden;
        if (!(bits_ & kC1m7BitZimExit)) send_zim_to_exit(host);
    }
}

// c1m7_send_zim_to_exit_4d2900
void C1m7Script::send_zim_to_exit(ScriptHost& host) {
    host.log("C1M7: Send Zim to exit");  // 0x575964
    bits_ |= kC1m7BitZimExit;
    if (host.units().find(zim_)) move(host, zim_, c1m7_values().zim_exit.p);
}

// grid_zone_query_4d1f90: lebende Spucker (Typ 0x18) im Umkreis von 40 m um 0x574c68 und 0x574c78 (Raster der Welt,
// global_5b7ff4_get mit Radius 0x42200000); Zahl nach +0xc4. 0 ohne Zim. Die Rückrufe 0x4d2040/0x4d20e0 räumen die
// Zonen: Läuft der Zähler +0x58 über 1 s, bekommt jeder gezählte Spucker höchstens 60 m um 0x574c88 die Nachricht
// 0x33d mit einem von 5 Punkten seiner Zone (rand() % 5), alle außerhalb der 40 m (hier Befehl Move, vermutet).
// Verborgene zählen nicht: Ein vom Fangschiff abgeholter Bug bleibt in der Engine lebend und verborgen in der Liste
// (ProjectileSystem::collect), im Original ist er aus der Welt (vermutet 0x114 mit der Nachricht 2 der Klasse 0xba).
// Sonst bliebe die Zone nach einem Schuss mit dem Fanggewehr für immer besetzt.
int C1m7Script::zone_query(ScriptHost& host) {
    if (!host.units().find(zim_)) return 0;
    const C1m7Values& v = c1m7_values();
    spitters_near_ = 0;
    const vec3 centres[2] = {v.zone_a.p, v.zone_b.p};
    for (int zone = 0; zone < 2; ++zone) {
        for (const UnitId id :
             host.units().within_xy(centres[zone], v.zone_radius, game::units::side_mask(Side::Computer))) {
            const Unit* u = host.units().find(id);
            if (!u || u->has(game::units::UnitHidden) || u->type != static_cast<game::units::TypeId>(v.spitbug_type))
                continue;
            ++spitters_near_;
            if (zone_timer_ > v.zone_timer_seconds && dist_sq(v.scatter_centre.p, u->position) <= v.scatter_dist_sq)
                move(host, id, c1m7_scatter_points(zone)[static_cast<size_t>(host.rng().next() % 5)].p);
        }
    }
    return spitters_near_ != 0 ? 1 : 0;
}

// c1m7_check_velocity_distance_4d2470: jeder vorhandene Sigma-5-Soldat steht (Geschwindigkeit im Quadrat höchstens
// 0,125) und ist höchstens 4 m (Quadrat 16) von seinem Ziel entfernt. ABWEICHUNG: Das Original ruft send_11a ohne
// Kennung (Register aus dem Aufrufer, je Durchlauf derselbe Soldat, vermutet Fehler); hier je Soldat sein Ziel. Die
// Logzeilen "Velocity" und "Distance" (0x575948, 0x57592c) schreibt es in jedem Bild; hier nicht (Log würde je Tick
// zehn Zeilen bekommen).
bool C1m7Script::sigma5_in_place(ScriptHost& host) const {
    const C1m7Values& v = c1m7_values();
    for (int i = 0; i < 5; ++i) {
        const Unit* u = host.units().find(troops_[i]);
        if (!u) continue;
        const vec3 s = u->velocity;
        if (s.x * s.x + s.y * s.y + s.z * s.z > v.stop_speed_sq) return false;
        if (dist_sq(u->position, c1m7_sigma5_targets()[static_cast<size_t>(i)].p) > v.target_dist_sq) return false;
    }
    return true;
}

// near_574ab8_4d3360: Kamera (global_5b7f18 +0x18, Augpunkt) höchstens 40 m (Quadrat 1600) von Begleiterziel 0, über
// ScriptHost::camera_look (Augpunkt). ABWEICHUNG nur ohne Kamera (Tests): Ersatz ist die erste lebende, sichtbare
// Einheit des Strike-Teams, der die Kamera in der Engine folgt (13.9).
bool C1m7Script::camera_near_escort_target(ScriptHost& host) {
    if (const auto look = host.camera_look())
        return dist_sq(look->eye, c1m7_escort_targets()[0].p) <= c1m7_values().escort_near_dist_sq;
    bool near = false;
    bool found = false;
    host.units().for_each([&](const Unit& u) {
        if (found || !u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        found = true;
        near = dist_sq(u.position, c1m7_escort_targets()[0].p) <= c1m7_values().escort_near_dist_sq;
    });
    return near;
}

// unit_count_flag_filter_497ba0(Partei, 0x1004000, 0x10000000): lebende Soldaten der 21 Zugplätze im Feld, die noch
// nicht zurückgeholt sind. Hier: lebende Einheiten mit UnitStrikeTeam, die weder UnitRetrieved gemeldet noch
// UnitHidden haben (die Rückholung setzt beides, retrieval.h).
int C1m7Script::player_troopers_left(ScriptHost& host) const {
    int n = 0;
    host.units().for_each([&](const Unit& u) {
        if (!u.alive() || !u.has(game::units::UnitStrikeTeam) || u.has(game::units::UnitHidden)) return;
        if (std::find(retrieved_.begin(), retrieved_.end(), u.id) != retrieved_.end()) return;
        ++n;
    });
    return n;
}

// Nachricht 0x266 an eine Einheit: Auftrag Art 3 mit Zielpunkt im KI-Zustand der Terraner (0x415314, Sprungtabelle
// 0x4163d0 Eintrag 0x17); vermutet laufen. Als Befehl Move des Skripts (mission/commands.h, from_player = false), nie
// mit leerer Liste (apply_command nähme sonst die Auswahl des Spielers).
void C1m7Script::move(ScriptHost& host, UnitId unit, vec3 point) {
    if (unit == kNoUnit) return;
    Command cmd;
    cmd.kind = CommandKind::Move;
    cmd.units = {unit};
    cmd.point = point;
    cmd.from_player = false;
    apply_command(host.units(), cmd, order_serial_, &host.events());
}

}  // namespace restta::mission::scripts
