// Systeme des Einsatzes zusammengesteckt (Integration Welle 6, architektur.md 14 Welle 6, Verbindungen 1 bis 4).
// MissionSystems hängt sich an die Einhängestellen der Szene (app/mission_scene.h) und besitzt alles, was die Pakete
// der Welle 6 einzeln gebaut haben:
//   Ladeschritte (Reihenfolge fn_4edb00, ki-missionen.md 3.1)
//     Wegnetz       nav::load_nav_file, NavMesh::build
//     Verwaltung    st_db_attr, ST_WeaponMods, formations.txt, Missionsdateien (mission::load_mission_files); danach
//                   Bewegung (mission/move), Geschosse und Waffen (game/projectiles, game/weapons), Bug-KI (ai/bug_ai),
//                   Modellbibliothek und Zeichner der Einheiten (gfx::ModelLibrary je Einsatz, game/units/unit_draw)
//     Ton           MissionAudio (app/mission_audio): Ereignisse, Hörer, Sprechköpfe
//     Objekte       Einheiten der Platzierung, an Kartenobjekten und Typ-9-Knoten (mission/units), Wanzenlöcher
//                   (mission/bugholes)
//     Strike-Team   Einheiten aus dem Zug, Waffen ausrüsten, Kameragruppen, HUD (ui/ingame), Debug units
//     Skript        MissionController mit dem Skript der Leveltabelle, Create; Ladegruppe des Skripts
//   Phasen je Tick (architektur.md 14 Verbindungen 2)
//     Input         HUD (Knöpfe), Gesten (Auswahl, Befehle, Umsehen); Belegung über set_action_sink an das HUD
//     A             Bewegung, Geschosse
//     B             Wanzenlöcher, Bug-KI
//     C             Waffen
//     D             Missionssteuerung und Skript, Brücke der Skriptmarken (Landung launch_v, Klappziele, Käfig),
//                   seit der Vorbereitung von Welle 8 Abspieler der Skriptsequenzen und Rückholung (Ereignisse aus
//                   game/events.h, 13.27), Stand nach
//                   MissionRuntime::status, HUD aus dem Stand
//     E             Hörer und Ton, Modelle und Animation der Einheiten
//   Zeichnen        Einheiten und Geschosse in der Welt, HUD und Auswahlrahmen in der Ebene Oberfläche
//
// Debug-Befehle der Pakete melden sich selbst an (debug::active()); dazu hier "nodes" (Knoten mit Notiz des
// Wegnetzes, nur lesen, Entscheidung 13.13), damit Prüfläufe Punkte wie SS2 über world:X,Y anklicken können.
#pragma once

#include "ai/bug_ai.h"
#include "ai/formation_file.h"
#include "app/mission_audio.h"
#include "app/mission_menu_flow.h"
#include "app/mission_scene.h"
#include "app/mission_services.h"
#include "app/mission_systems_tech.h"
#include "audio/sound_system.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/airstrike.h"
#include "game/airstrike_draw.h"
#include "game/cloak.h"
#include "game/effects/effects.h"
#include "game/lamps.h"
#include "game/medevac.h"
#include "game/mines.h"
#include "game/mines_draw.h"
#include "game/projectiles.h"
#include "game/sniper.h"
#include "game/specialists.h"
#include "game/spycam.h"
#include "game/turrets.h"
#include "game/units/attr_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game/units/unit_draw.h"
#include "game/units/weapon_mods.h"
#include "game/weapons.h"
#include "game_data/locale.h"
#include "gfx/model_library.h"
#include "gfx/texture_registry.h"
#include "mission/autopilot.h"
#include "mission/bugholes.h"
#include "mission/controller.h"
#include "mission/mission_files.h"
#include "mission/move.h"
#include "mission/retrieval.h"
#include "mission/sequence_player.h"
#include "mission/sim_hash.h"
#include "mission/start_positions.h"
#include "mission/teleporter.h"
#include "mission/units.h"
#include "mission/view_lock.h"
#include "mission/wake.h"
#include "mods/mod_scripts.h"
#include "nav/nav_mesh.h"
#include "ui/ingame/fallen_view.h"
#include "ui/ingame/gestures.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/scope_view.h"
#include "ui/ingame/spycam_view.h"
#include "ui/ingame/unit_marks.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::app {

// Ladegruppe der Effekte je Missionsskript (Create lädt, Destroy gibt frei): C1M1A 0x4000000 (c1m1a_message_4e6b20),
// C1M1D 0x20000000 (0x4eb210), sonst keine (Bericht w6-ton-einsatz, Befund 7). 0 ohne.
uint32_t mission_sound_group(std::string_view level);

// The pose of a view from eye along a normalised direction (sniper scope, spy cam).
EngineMissionScene::EyeView look_from(vec3 eye, vec3 direction);

// Shared by the parts of MissionSystems (app/mission_systems_marks.cpp).
// Screen point (logical pixels) of a world point, empty behind the near plane; depth: distance along the view.
std::optional<vec2> screen_of(const world::CameraView& cv, vec3 p, float* depth = nullptr);
// Soldier of the platoon on the slot of the unit, nullptr without.
const game::units::Soldier* soldier_in(const game::units::PlatoonSoldiers& soldiers, const game::units::Unit& u);
// The rank on the HUD, the ranks of mods included.
int shown_rank(const game::units::Soldier& s, const mods::ModSet* mods);

class MissionSystems final : public SceneExtension {
public:
    MissionSystems(EngineMissionScene& scene, MissionSystemsServices services);
    ~MissionSystems() override;
    MissionSystems(const MissionSystems&) = delete;
    MissionSystems& operator=(const MissionSystems&) = delete;
    MissionSystems(MissionSystems&&) = delete;
    MissionSystems& operator=(MissionSystems&&) = delete;

    void draw_surface(ui::Canvas& canvas, const ui::TextRenderer& text) override;
    bool speaking() const override { return audio_ && audio_->voice().active(); }
    void debug_layers(std::vector<ui::DebugLayer>& out) const override;
    // A unit like the script spawns it: weapons equipped, UnitCreated pushed (also restta_simbench).
    game::units::UnitId spawn(const mission::SpawnRequest& req);
    const nav::NavMesh* nav_mesh() const { return nav_ ? &*nav_ : nullptr; }

private:
    class Picker;

    Status load_nav(Diagnostics* diag);
    Status load_managers(Diagnostics* diag);
    Status load_sound(Diagnostics* diag);
    Status load_objects(Diagnostics* diag);
    Status load_strike_team(Diagnostics* diag);
    Status load_script(Diagnostics* diag);

    bool remove(game::units::UnitId id);
    void equip(game::units::Unit& u);
    void bridge_signals(uint64_t tick);
    // Seit Welle 8 sprechen C1M1B bis C1M7 nur die gemeinsamen Ereignisse (13.27); die Übergangsbrücke der Marken je
    // Level ist entfallen (Integration Welle 8).
    void make_sequences_and_retrieval();
    void offer_special_commands();  // HUD: special commands each unit offers
    // Bit of the special command Artillery when the selection of u gets exactly this offer, else 0.
    uint32_t artillery_bit(const game::units::Unit& u, game::ArtilleryOffer offer) const;
    // Integration Welle 9 (w9-sequenzen, 13.28): Kamera einer Sequenz führen bzw. freigeben (nullopt). Gibt nur frei,
    // was die Sequenz selbst genommen hat: der Abspieler ruft nullopt auch ohne vorherige Pose, das darf keine
    // Skriptfahrt der Mission beenden.
    void sequence_camera(const std::optional<mission::CameraLook>& look);
    // Vorbereitung Welle 10 (13.74): Eingabe und Kinobalken, wenn die Sperre der Ansicht beginnt bzw. endet.
    void set_view_locked(bool locked);
    // Vorbereitung Welle 10 (13.73): Arten UnitControl und HudSpecialMode (früher Marken je Level).
    void apply_unit_control(game::units::UnitId unit, int32_t block, int32_t value);
    void set_special_mode(int32_t command, game::units::UnitId unit, bool on);
    std::optional<game::CombatValues> combat_values(const game::units::Unit& u) const;
    mission::GroundFn ground() const;
    void make_airstrikes();
    void make_mines();
    void make_turrets();
    void make_tech();
    // Sniper scope (game/sniper.h): input of the player while it is open, its picture and the view through it.
    void make_sniper();
    void make_cloaks();
    void make_medevac();
    void draw_fallen_marks(ui::Canvas& canvas, const ui::TextRenderer& text) const;
    void draw_living_marks(ui::Canvas& canvas) const;
    ui::ingame::UnitFacts unit_facts(const game::units::Unit& u) const;
    ui::ingame::MarkView mark_view() const;
    bool scope_open() const { return sniper_ && sniper_->scope().has_value(); }
    void steer_scope(const input::InputFrame& in, uint64_t tick);
    bool scope_action(const input::ActionEvent& e);
    std::optional<EngineMissionScene::EyeView> scope_view() const;
    void present_scope();  // HUD, cursor and drawer follow the state of the scope

    // Spy cam of the scout suit (game/spycam.h, app/mission_systems_spycam.cpp).
    void make_spycam();
    bool spycam_open() const { return spycam_ && spycam_->camera().has_value(); }
    void steer_spycam(const input::InputFrame& in);
    bool spycam_action(const input::ActionEvent& e);
    void close_spycam();
    std::optional<EngineMissionScene::EyeView> spycam_view() const;
    void present_spycam();  // HUD and cursor follow the state of the camera
    void register_nodes_command();
    void start_mod_scripts();                 // nach Create des Skripts
    mods::SupportCounts mod_support() const;  // tables/support.csv of the mods for this level
    mods::ModSupport make_mod_support();
    void apply_mod_combat();    // tables/combat.ini of the mods
    void apply_mod_research();  // cells of the researched entries into this mission's attribute table
    // Seit Welle 7: Absetzen nach der Startplatz-Tabelle (13.20), Pflichtausrüstung, Einhänger für Kamera, HUD, Ton.
    void land_from_table(const char* why);
    void after_landing(const mission::StartLanding& landing, const char* source);
    void equip_mandatory(const game_data::PlatoonFile& platoon, Diagnostics* diag);
    void connect_presentation();
    // Teile von Konstruktor, Ladeschritten (mission_systems_load.cpp) und bridge_signals (mission_systems_bridge.cpp).
    void tick_input(const input::InputFrame& in, const FrameTime& t);
    void stage_c(const FrameTime& t);
    void stage_d(const FrameTime& t);
    void stage_e(const FrameTime& t);
    void draw_world(render::SceneSink& sink, const world::CameraView& view, const DrawTime& t);
    void prepare_drawer();  // Modelle der Einheiten vorbereiten, Meldungen ins Log
    // Cursor of the waypoint mode: placing or not possible here, the arrow otherwise.
    void present_cursor(const input::InputFrame& in, const ui::ingame::WorldPicker& picker);
    void set_cursor(int shape);
    Status load_tables(Diagnostics* diag);
    void make_movement();
    void make_combat();
    void wire_hives(ai::BugWorld& world);
    void make_unit_drawer(Diagnostics* diag);
    void make_bugholes(Diagnostics* diag);
    void make_hud();
    ui::ingame::WorldPicker& make_picker();
    mission::MissionController::Links script_links();
    void add_camera_links(mission::MissionController::Links& l);
    void script_signal(const game::GameEvent& e, uint64_t tick);
    void land_by_signal(const game::GameEvent& e);

    EngineMissionScene& scene_;
    MissionSystemsServices services_;
    MissionRuntime& rt_;

    // Daten des Einsatzes (vor den Systemen: die Systeme zeigen darauf).
    game::units::TypeCatalog catalog_;
    std::optional<game::units::AttrTable> attr_;
    std::optional<game::units::WeaponMods> mods_;
    ai::FormationFile formations_;
    std::optional<nav::NavMesh> nav_;
    std::optional<mission::MissionFiles> files_;
    std::vector<mission::MapFeature> features_;
    game::units::PlatoonSoldiers soldiers_{};
    std::optional<mission::SpawnContext> spawn_ctx_;
    mission::SpawnReport report_;
    // Debug "start" (w7-einsatzstart): nach dem Wegnetz deklariert, damit es vor ihm abgebaut wird.
    std::unique_ptr<mission::StartDebug> start_dbg_;
    MsvcRand audio_rng_{1};

    // Systeme (Abbau in umgekehrter Reihenfolge: Gesten vor HUD, Wanzenlöcher vor Bug-KI, Waffen vor Geschossen,
    // Zeichner vor der Modellbibliothek).
    std::unique_ptr<gfx::ModelLibrary> models_;
    std::unique_ptr<game::units::UnitDrawer> drawer_;
    std::unique_ptr<mission::MovementSystem> movement_;
    std::unique_ptr<game::ProjectileSystem> projectiles_;
    std::unique_ptr<game::effects::EffectSystem> effects_;  // display only, after projectiles_
    std::unique_ptr<game::WeaponSystem> weapons_;
    std::unique_ptr<game::SpecialistSystem> specialists_;
    std::unique_ptr<game::AirstrikeSystem> airstrikes_;
    std::unique_ptr<game::AirstrikeDrawer> airstrike_drawer_;  // Modelle aus models_
    MissionTech tech_;
    std::unique_ptr<game::MineSystem> mines_;
    std::unique_ptr<game::TurretSystem> turrets_;
    std::unique_ptr<game::MineDrawer> mine_drawer_;  // Modell aus models_
    std::unique_ptr<game::CloakSystem> cloaks_;
    void load_lamps();  // after drawer_: switch, ground texture and flare textures of the search lights
    void load_effect_models(const render::MeshLighting& lighting);  // after models_, for effects_
    void show(const mission::ScriptVisual& v);
    const std::vector<game::effects::TrailSource>& jet_sources();
    std::vector<game::effects::TrailSource> jets_;  // of the tick
    game::LampSystem lamps_;
    std::vector<render::Lamp> lamp_list_;  // of the frame, filled before the terrain is drawn
    std::unique_ptr<game::MedevacSystem> medevac_;
    ui::ingame::FallenIcons fallen_icons_;
    ui::ingame::MarkIcons mark_icons_;
    DrawTime draw_time_;  // of the last drawn world, for marks that move with their unit
    std::unique_ptr<game::SniperSystem> sniper_;
    game::ScopeInput scope_input_;  // keypad and cancel, until the next steer_scope
    ui::ingame::ScopeTextures scope_textures_;
    double scope_seconds_ = 0.0;
    bool scope_shown_ = false;
    int cursor_shape_ = 0;
    std::unique_ptr<game::SpyCamSystem> spycam_;
    ui::TextureId spycam_ring_ = ui::kNoTexture;
    audio::Channel spycam_channel_ = audio::kNoChannel;
    bool spycam_shown_ = false;
    std::unique_ptr<ai::BugAi> bug_ai_;
    std::unique_ptr<mission::Bugholes> bugholes_;
    std::unique_ptr<mission::MissionController> controller_;
    std::unique_ptr<mission::SequencePlayer> sequences_;  // Vorbereitung Welle 8 (w8-sequenzen)
    std::unique_ptr<mission::Retrieval> retrieval_;       // Vorbereitung Welle 8 (w8-rueckholung)
    std::unique_ptr<MissionAudio> audio_;
    std::unique_ptr<mission::UnitDebug> unit_debug_;
    std::unique_ptr<ui::ingame::Hud> hud_;
    MissionMenuFlow menu_flow_;
    std::unique_ptr<Picker> picker_;
    std::unique_ptr<ui::ingame::MissionGestures> gestures_;
    std::unique_ptr<mission::Autopilot> autopilot_;  // Vorbereitung Welle 9 (w9-autopilot)
    std::unique_ptr<mods::ModScripts> mod_scripts_;  // Lua-Mods dieses Einsatzes

    render::Light light_;
    uint64_t bridge_cursor_ = 0;
    bool landed_ = false;            // Strike-Team abgesetzt (Skript launch_v oder Tabelle)
    bool landing_fallback_ = false;  // Skript soll im ersten Tick landen; sonst danach nach der Tabelle
    // Vorbereitung Welle 10 (13.74): Besitzer von Kamera, Eingabesperre und Kinobalken (Sequenz, Skriptfahrt).
    mission::ViewLock view_lock_;
    mission::WakeSystem wake_;               // Vorbereitung Welle 10 (13.75, Umsetzung w10-wecken)
    mission::TeleporterSystem teleporters_;  // Transportsteine (mission/teleporter.h)
    // Vorbereitung Welle 10 (13.73, HudSpecialMode): Sonderbefehle, die ein Skript anbietet (Bits wie
    // ui::ingame::special_bit), für das ganze Strike-Team bzw. je Einheit. Seit Welle 9 Truck in C1M4, jetzt auch C3M3.
    uint32_t special_team_bits_ = 0;
    std::vector<std::pair<game::units::UnitId, uint32_t>> special_unit_bits_;
    uint32_t sound_group_ = 0;
    debug::Registration reg_nodes_;
    debug::Registration reg_simhash_;  // Vorbereitung Welle 9 (mission/sim_hash.h)
};

}  // namespace restta::app
