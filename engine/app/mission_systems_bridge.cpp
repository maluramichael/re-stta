// Brücke der Skriptmarken, Sequenzen, Rückholung und Sonderbefehle des Einsatzes (app/mission_systems.h).
#include "app/mission_systems.h"

#include "ai/formation_file.h"
#include "core/log.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/c1m4.h"
#include "mission/scripts/c1m6.h"
#include "mission/scripts/c1m7.h"
#include "mission/team_places.h"
#include "world/sse_file.h"

#include <algorithm>
#include <utility>

namespace restta::app {

namespace units = game::units;

// Brücke der Skriptmarken

// Marken der Skripte, die kein Paket selbst umsetzt (Bericht w6-missionsskript, "Jemand muss ... umsetzen"):
//   launch_v        Landung des Strike-Teams an pos (c1m1a_message_4e6b20 L_4e71ef -> dispatch_133_497b60 -> UNIMAN
//                   0x133 -> formation_apply_492390 mit Launch_V): mission::land_strike_team. Blick (0, 1, 0) wie im
//                   Bericht w6-einsatzeinheiten; der Kommentar in c1m1a.cpp nennt (1, 0, 0) (offen).
//   poptarget_23b   Klappziele des Typs a auf- (b = 1) bzw. abklappen: WeaponSystem::raise_targets (0x23b).
//   poptarget_241   Aufklappen bei Nähe erlauben bzw. sperren: WeaponSystem::enable_targets (0x241).
//   cage_open/close Käfig (Einheit unit): Animation Special bzw. Idle (Spur "open", unit_anim_table.h, vermutet).
// Nicht umgesetzt (nur Debug-Log): poptarget_242 (Kennwert), camera_yaw (0x629), mouse_look, event_icon.
void MissionSystems::bridge_signals(uint64_t tick) {
    rt_.events().read(bridge_cursor_, [&](const game::GameEvent& e) {
        // Kinds of their own for script effects outside the script (13.73).
        if (e.kind == game::EventKind::UnitControl) {
            apply_unit_control(e.unit, e.a, e.b);
            return;
        }
        if (e.kind == game::EventKind::HudSpecialMode) {
            set_special_mode(e.a, e.unit, e.b != 0);
            return;
        }
        if (e.kind != game::EventKind::ScriptSignal) return;
        if (hud_)
            hud_->tactical_map().marks().on_signal(e, [this](std::string_view note) -> std::optional<vec3> {
                return controller_ ? controller_->node_position(note) : std::nullopt;
            });
        script_signal(e, tick);
    });
}

void MissionSystems::script_signal(const game::GameEvent& e, uint64_t tick) {
    namespace sc = mission::scripts;
    if (e.text == sc::kSignalLaunch) {
        land_by_signal(e);
    } else if (e.text == sc::kSignalPopTarget23b) {
        if (weapons_) {
            const int n = weapons_->raise_targets(rt_.units(), static_cast<units::TypeId>(e.a), e.b != 0, tick);
            log::info("Klappziele Typ %d %s: %d", e.a, e.b ? "auf" : "ab", n);
        }
    } else if (e.text == sc::kSignalPopTarget241) {
        if (weapons_) {
            const int n = weapons_->enable_targets(rt_.units(), static_cast<units::TypeId>(e.a), e.b != 0);
            log::info("Klappziele Typ %d bei Nähe %s: %d", e.a, e.b ? "frei" : "gesperrt", n);
        }
    } else if (e.text == sc::kSignalCageOpen || e.text == sc::kSignalCageClose) {
        if (units::Unit* u = rt_.units().find(e.unit))
            u->set_anim(e.text == sc::kSignalCageOpen ? units::UnitAnim::Special : units::UnitAnim::Idle, tick);
    } else {
        log::debug("Skriptmarke %s (a=%d b=%d) ohne Umsetzung", e.text.c_str(), e.a, e.b);
    }
}

// Landung über launch_v. Seit Welle 7: Plätze gegen das Wegnetz gekürzt (13.21 c), Blick aus der Startplatz-Tabelle
// (belegt je Level: C1M1A (0, 1, 0), C1M1B (1, 0, 0), C1M7 (0, 1, 0)). Das float-Feld der Marke taugt dafür nicht:
// C1M1A schickt 0 ohne Richtung, C1M1B atan2 von (1, 0, 0), ebenfalls 0.
void MissionSystems::land_by_signal(const game::GameEvent& e) {
    const mission::StartPlacement* sp = mission::find_start_placement(scene_.map_name());
    const vec3 facing = sp ? sp->facing : vec3{0.0f, 1.0f, 0.0f};
    const ai::Formation* f = mission::find_formation(formations_, mission::kLandingFormation);
    const int n = mission::land_strike_team(rt_.units(), e.pos, facing, f, ground(), nav_ ? &*nav_ : nullptr);
    log::info("Strike-Team abgesetzt: %d Einheiten bei (%.1f, %.1f, %.1f), Formation %s", n, e.pos.x, e.pos.y, e.pos.z,
              f ? "Launch_V" : "keine");
    mission::StartLanding sl;
    sl.landed = n > 0;
    sl.units = n;
    sl.position = e.pos;
    sl.facing = facing;
    sl.formation = f ? "Launch_V" : "";
    sl.how = "skript";
    after_landing(sl, "skript launch_v");
}

// Sequenzen und Rückholung (Vorbereitung Welle 8)

void MissionSystems::make_sequences_and_retrieval() {
    const files::FileSystem* fs = services_.files;
    mission::SequencePlayer::Hooks sh;
    sh.spawn = [this](const mission::SpawnRequest& req) { return spawn(req); };
    sh.remove = [this](units::UnitId id) { return remove(id); };
    sh.play_effect = [this](int effect, std::optional<vec3> pos) {
        if (controller_) controller_->play_effect(effect, pos);
    };
    sh.ground = [this](float x, float y) { return scene_.ground_height(x, y); };
    // Where the soldiers leaving the dropship walk to: "launch_v" with the offsets times 1.2 (0x50f730).
    sh.team_places = [this](vec3 centre, vec3 facing) {
        std::vector<std::pair<units::UnitId, vec3>> out;
        const ai::Formation* f = mission::find_formation(formations_, mission::kLandingFormation);
        std::optional<ai::Formation> wide;
        if (f) {
            wide = *f;
            for (ai::FormationSlot& slot : wide->slots) slot.offset = slot.offset * 1.2f;
        }
        const mission::LandingSite site{centre, facing, wide ? &*wide : nullptr, ground(), nav_ ? &*nav_ : nullptr};
        for (const mission::TeamPlace& p : mission::strike_team_places(rt_.units(), site))
            out.emplace_back(p.id, p.position);
        return out;
    };
    // Kamera der Sequenz (kSequenceCamera, 13.28): seit der Integration von Welle 9 verbunden (sequence_camera).
    sh.camera = [this](std::optional<mission::CameraLook> look) { sequence_camera(look); };
    // Einsturz einer Wand (C1M7 SS5, c1m7_ss5_message_509c80 Fall 0): das Kartenobjekt der Struktur (entry_eb_message_
    // 494d30) wird umgeschaltet. Ohne diese Verbindung blieb die Felswand stehen, Soldaten liefen auf ihr.
    sh.map_structure = [this](units::UnitId id, mission::MapStructureState state) -> std::optional<vec3> {
        const units::Unit* u = rt_.units().find(id);
        if (!u) return std::nullopt;
        return mission::set_map_structure(scene_.world(), *u, state);
    };
    sequences_ = std::make_unique<mission::SequencePlayer>(
        rt_.units(), rt_.events(),
        [fs](std::string_view path) -> Result<world::SseFile> {
            if (!fs) return Error{"keine Dateischicht"};
            return world::load_sse(*fs, path);
        },
        std::move(sh));
    mission::Retrieval::Hooks rh;
    rh.node_position = [this](std::string_view note) -> std::optional<vec3> {
        return controller_ ? controller_->node_position(note) : std::nullopt;
    };
    // Integration Welle 8 (Verbindung 3): Zone über die Region des Knotens im Wegnetz und angrenzende "RWall"
    // (rwall_check_4f3620, find_rzone_4f2c90). nav_ ist vor retrieval_ deklariert und lebt länger.
    if (nav_) rh.inside = mission::retrieval_nav_inside(*nav_);
    retrieval_ = std::make_unique<mission::Retrieval>(rt_.units(), rt_.events(), std::move(rh));
    if (hud_) offer_special_commands();
}

namespace {

// Mask +0xdc4 per type (slot_flags_collect_4acf70): medic Heal and Medevac, Combat Engineer Repair and the mines,
// MISt Snipe and Cloak, command suit its shield, psychic his four powers.
uint32_t special_bits_of_type(const units::Unit& u) {
    using ui::ingame::special_bit;
    using ui::ingame::SpecialCommand;
    if (!u.alive() || u.side != units::Side::Human) return 0;
    uint32_t bits = 0;
    if (const auto kind = game::treatment_of(u.type))
        bits |= special_bit(*kind == units::OrderKind::Heal ? SpecialCommand::Heal : SpecialCommand::Repair);
    if (game::lays_mines(u.type))
        bits |= special_bit(SpecialCommand::LayMines) | special_bit(SpecialCommand::DetonateMines);
    if (game::fires_rockets(u.type)) bits |= special_bit(SpecialCommand::MicroRocket);
    if (game::snipes(u.type)) bits |= special_bit(SpecialCommand::Snipe);
    if (game::carries_spy_cam(u.type)) bits |= special_bit(SpecialCommand::SpyCam);
    if (game::cloaks(u.type)) bits |= special_bit(SpecialCommand::Cloak);
    if (game::raises_power_shield(u.type)) bits |= special_bit(SpecialCommand::PowerShield);
    if (game::is_psychic(u.type))
        bits |= special_bit(SpecialCommand::SenseBug) | special_bit(SpecialCommand::ControlMind) |
                special_bit(SpecialCommand::ForceShield) | special_bit(SpecialCommand::PsychicShadow);
    if (game::calls_medevac(u.type)) bits |= special_bit(SpecialCommand::Medevac);
    return bits;
}

// Air strikes or medevac boats left in the mission, the numbers on their HUD buttons.
int stock_left(const game::AirstrikeSystem* strikes, const game::MedevacSystem* boats, ui::ingame::SpecialCommand c) {
    if (c == ui::ingame::SpecialCommand::Airstrike) return strikes ? strikes->left() : 0;
    return boats ? boats->supply() : 0;
}

// What is left of the shield or cloak store of a unit, 0..1, for the bar in the HUD; nothing for a unit without one.
std::optional<float> store_left(const game::units::Unit& u, const game::ShieldSystem* shields,
                                const game::CloakSystem* cloaks) {
    if (shields && (game::raises_power_shield(u.type) || game::raises_force_shield(u.type)))
        return static_cast<float>(shields->energy(u) / game::shield_store(u.type).seconds);
    if (cloaks && game::cloaks(u.type) && cloaks->full() > 0.0)
        return static_cast<float>(cloaks->energy(u.id) / cloaks->full());
    return std::nullopt;
}

}  // namespace

// Bit of the special command Artillery when the selection of u gets exactly this offer, else 0. The button counts for
// the whole selection, not for the current soldier alone (0x4a98f0).
static uint32_t artillery_bit(const game::WeaponSystem* weapons, const units::UnitList& units, const units::Unit& u,
                              game::ArtilleryOffer offer) {
    if (!weapons || !u.selected() || weapons->artillery_offer(units) != offer) return 0;
    return ui::ingame::special_bit(ui::ingame::SpecialCommand::Artillery);
}

// "call retrieval" am Leutnant, solange die Rückholung ihn freigibt (owner_flag28_bit8_4aded0).
void MissionSystems::offer_special_commands() {
    // Integration Welle 9 (w9-c1m4): Truck am Strike-Team, solange C1M4 den Modus setzt.
    hud_->set_special_commands([this](const units::Unit& u) -> uint32_t {
        uint32_t bits = 0;
        // Vorbereitung Welle 10 (13.73): angebotene Sonderbefehle aus HudSpecialMode (Strike-Team bzw. Einheit).
        if (u.has(units::UnitStrikeTeam)) bits |= special_team_bits_;
        bits |= special_bits_of_type(u);
        for (const auto& [id, b] : special_unit_bits_)
            if (id == u.id) bits |= b;
        if (retrieval_ && u.has(units::UnitLeader) && retrieval_->call_enabled())
            bits |= ui::ingame::special_bit(ui::ingame::SpecialCommand::CallRetrieval);
        if (airstrikes_ && airstrikes_->ready(u))
            bits |= ui::ingame::special_bit(ui::ingame::SpecialCommand::Airstrike);
        return bits | artillery_bit(weapons_.get(), rt_.units(), u, game::ArtilleryOffer::Ready);
    });
    hud_->set_locked_special_commands([this](const units::Unit& u) -> uint32_t {
        const uint32_t bits = artillery_bit(weapons_.get(), rt_.units(), u, game::ArtilleryOffer::Empty);
        if (!airstrikes_ || !airstrikes_->offered(u) || airstrikes_->ready(u)) return bits;
        return bits | ui::ingame::special_bit(ui::ingame::SpecialCommand::Airstrike);
    });
    hud_->set_mine_source([this](const units::Unit& u) {
        return mines_ && u.alive() && game::lays_mines(u.type) ? mines_->left(u.id) : 0;
    });
    hud_->set_store_source([this](const units::Unit& u) { return store_left(u, tech_.shields.get(), cloaks_.get()); });
    hud_->set_rocket_source(
        [this](const units::Unit& u) { return tech_.rockets && u.alive() ? tech_.rockets->left(u) : 0; });
    hud_->set_stock_source(
        [this](ui::ingame::SpecialCommand c) { return stock_left(airstrikes_.get(), medevac_.get(), c); });
    hud_->set_spent_special_commands([this](const units::Unit&) -> uint32_t {
        if (!medevac_ || medevac_->supply() > 0) return 0;
        return ui::ingame::special_bit(ui::ingame::SpecialCommand::Medevac);
    });
}

void MissionSystems::sequence_camera(const std::optional<mission::CameraLook>& look) {
    world::GameCamera* cam = scene_.camera();
    if (!cam) return;
    if (look) {
        if (!view_lock_.held_by(mission::ViewOwner::Sequence)) {
            if (view_lock_.acquire(mission::ViewOwner::Sequence)) set_view_locked(true);
            log::info("Sequenz führt die Kamera, Eingabe gesperrt");
        }
        cam->hold_script(look->target, look->eye);
    } else if (view_lock_.held_by(mission::ViewOwner::Sequence)) {
        // Vorbereitung Welle 10 (Audit, 13.74): Eine laufende Skriptfahrt behält Kamera, Sperre und Balken.
        const bool freed = view_lock_.release(mission::ViewOwner::Sequence);
        if (!view_lock_.held_by(mission::ViewOwner::ScriptCamera)) cam->end_script();
        if (freed) set_view_locked(false);
        log::info("Sequenz gibt die Kamera frei, %s", freed ? "Eingabe frei" : "Skriptfahrt behält die Sperre");
    }
}

static_assert(game::kSpecialHeal == static_cast<int32_t>(ui::ingame::SpecialCommand::Heal));
static_assert(game::kSpecialRepair == static_cast<int32_t>(ui::ingame::SpecialCommand::Repair));
static_assert(game::kSpecialLayMines == static_cast<int32_t>(ui::ingame::SpecialCommand::LayMines));
static_assert(game::kSpecialMicroRockets == static_cast<int32_t>(ui::ingame::SpecialCommand::MicroRocket));
static_assert(game::kSpecialArtillery == static_cast<int32_t>(ui::ingame::SpecialCommand::Artillery));
static_assert(game::kSpecialDetonateMines == static_cast<int32_t>(ui::ingame::SpecialCommand::DetonateMines));
static_assert(game::kSpecialCloak == static_cast<int32_t>(ui::ingame::SpecialCommand::Cloak));
static_assert(game::kSpecialSenseBug == static_cast<int32_t>(ui::ingame::SpecialCommand::SenseBug));
static_assert(game::kSpecialControlMind == static_cast<int32_t>(ui::ingame::SpecialCommand::ControlMind));
static_assert(game::kSpecialPsychicShadow == static_cast<int32_t>(ui::ingame::SpecialCommand::PsychicShadow));
static_assert(game::kSpecialForceShield == static_cast<int32_t>(ui::ingame::SpecialCommand::ForceShield));
static_assert(game::kSpecialPowerShield == static_cast<int32_t>(ui::ingame::SpecialCommand::PowerShield));
static_assert(game::kSpecialMedevac == static_cast<int32_t>(ui::ingame::SpecialCommand::Medevac));
static_assert(game::kSpecialSnipe == static_cast<int32_t>(ui::ingame::SpecialCommand::Snipe));
static_assert(game::kSpecialAirstrike == static_cast<int32_t>(ui::ingame::SpecialCommand::Airstrike));
static_assert(game::kSpecialSpyCam == static_cast<int32_t>(ui::ingame::SpecialCommand::SpyCam));

void MissionSystems::set_view_locked(bool locked) {
    if (locked && sniper_) {
        sniper_->close(rt_.units());  // the view belongs to the sequence
        present_scope();
    }
    if (locked) close_spycam();
    if (services_.set_input_enabled) (void)services_.set_input_enabled(!locked);
    if (hud_) hud_->set_letterbox(locked);
}

void MissionSystems::apply_unit_control(units::UnitId unit, int32_t block, int32_t value) {
    if (block == game::kUnitControlCostClass) {
        // Steuerblock 0x20 mit Wert b an die Einheit; vermutet die höchste Kostenklasse der Wegsuche (13.67 j, Sigma 5
        // erreicht die Grube in C1M7 mit Kanten der Klasse 3 nur so).
        if (movement_ && value > 0) movement_->set_max_cost_class(unit, static_cast<uint32_t>(value));
        log::info("Steuerblock 0x20: Einheit %u Kostenklasse %d", unit, value);
        return;
    }
    if (block == mission::scripts::kC1m6OwenMessage) {
        // 0x277 (L_415574 in entry_c8_message_413930): In den KI-Zuständen 8 und 9 (tot) und bei Zustand 1 der Funktion
        // field3c_in_10_14 geschieht nichts; sonst beginnt der KI-Zustand 0xf mit der Dauer value in Sekunden (ein
        // laufender Zustand 0xf bekommt nur die neue Dauer in +0x70). Was dieser Zustand tut, ist nicht belegt; die
        // Engine kennt für Soldaten keine KI-Zustände, darum bleibt es bei der Meldung.
        const units::Unit* u = rt_.units().find(unit);
        if (u && u->alive())
            log::info("Steuerblock 0x277: Einheit %u KI-Zustand 0xf für %d s (Wirkung nicht belegt)", unit, value);
        return;
    }
    log::debug("Steuerblock 0x%x (Wert %d) an Einheit %u ohne Umsetzung", static_cast<unsigned>(block), value, unit);
}

void MissionSystems::set_special_mode(int32_t command, units::UnitId unit, bool on) {
    if (command < 0 || command >= ui::ingame::kSpecialCommandCount) {
        log::warn("Sonderbefehl %d unbekannt (HudSpecialMode)", command);
        return;
    }
    if (command == game::kSpecialAirstrike) {  // Nachricht 0x738: Luftunterstützung des Einsatzes
        if (airstrikes_) airstrikes_->set_enabled(on);
        return;
    }
    const uint32_t bit = ui::ingame::special_bit(static_cast<ui::ingame::SpecialCommand>(command));
    if (unit == units::kNoUnit) {
        special_team_bits_ = on ? (special_team_bits_ | bit) : (special_team_bits_ & ~bit);
    } else {
        auto it = std::find_if(special_unit_bits_.begin(), special_unit_bits_.end(),
                               [unit](const auto& p) { return p.first == unit; });
        if (it == special_unit_bits_.end()) it = special_unit_bits_.insert(special_unit_bits_.end(), {unit, 0u});
        it->second = on ? (it->second | bit) : (it->second & ~bit);
    }
    log::info("Sonderbefehl %d %s (%s)", command, on ? "an" : "aus",
              unit == units::kNoUnit ? "Strike-Team" : "Einheit");
}

}  // namespace restta::app
