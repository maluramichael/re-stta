// HUD des Einsatzes (Klasse 0xc5, Nachrichtenfunktion fn_4a73d0 0x4a73d0, Zeichner fn_4a90f0 0x4a90f0;
// docs/engine/oberflaeche.md 3.8, 3.9; docs/engine/eingabe.md 3.8; Paket w6-hud).
//
// Was das Original baut und zeichnet (Nvidia-Stand, Nachbau src/re/game/text_w24_7.cpp, text_4a.cpp, text_4a_w161.cpp,
// text_4a_w201.cpp gelesen):
//   Anlegen (fn_4a73d0 Nachricht 1): Rahmen und Knöpfe aus hud/hud.b2d (ui/ingame/hud_table.h), dann
//     panel_build_4ad2a0 (StrikeTeam mit 21 Platzknöpfen), panel_init_1644_4ad520 (UnitInfo: Waffe, Technik, vier
//     Modusknöpfe), panel_init_obj_slots_4ad880 (Command: 17 Befehlsknöpfe, Kennung 0x19 + i an +0x1d20 + 4i),
//     panel_slots_init_4ada40 (formation_panel: acht Formationsknöpfe). Sichtbar ist das HUD danach (+0x18 = 1).
//   Lage (rects_update_screen_4ad1f0 0x4ad1f0, W x H die logische Fläche; in der Engine die HUD-Fläche aus
//   ui/ingame/ui_scale.h, seit w10-hud: über 1024x768 gestreckt, an denselben Rändern):
//     StrikeTeam       (W - 321, H - 138), rechts unten bündig
//     formation_panel  (W - 321 - (61 - 18), H - 138)   (18.0 = 0x55c758)
//     Command          (0, H - 332), links unten bündig
//     UnitInfo         (0, 0)
//   Zeichnen je Bild (fn_4a90f0): InfoBar bei (0, 0); Zielzeile bei (1, 1) in Schrift 1 (global_5b1910_get, "text
//     blocks") Farbe 0xffcfe1ff, nach einer neuen Zeile (0x72b mit b = 1) 1 s blinkend (+0x3050 = 1.0, Bit 0x8000000
//     wechselt je Bild); Kompass mit Mitte (W - 64 · s, H - 138 - 64), s = 0.5 unter 1024 Pixel Breite (0x55c810),
//     gedreht um das Blickgieren der Kamera (set_compass);
//     ist das HUD an: StrikeTeam mit Abschluss StrikeTeamEnd bzw. StrikeTeamEnd2 und Knöpfen, Formationsleiste nur mit
//     +0x1c Bit 8 (Knopf f, L_4a816d); mit gewählter Einheit Command mit Knöpfen (gedrückter Befehl rot mit white32,
//     0xffff0000) und UnitInfo.
//   Knöpfe, Befehle, Verhaltensmodus und Formationen: ui/ingame/hud_commands.h. Sprechkopf: ui/ingame/talking_head.h.
//   Leiste (seit w7-hud-ton): je Platz Rangsymbol RankIcons[Rang] rechts oben (slot_icons_submit_4abdb0) und das
//     Gesicht laut Auftrag (Befund: das Referenzbild zeigt im Platz eher ein Typsymbol aus UnitTypeIcons, offen); in
//     UnitInfo das große Gesicht der aktuellen Einheit (fn_4a90f0). Seit w10-hud: Wer welchen Platz bekommt, regelt
//     ui/ingame/strike_slots.h; ohne Gesicht (Angeschlossene ohne Zugeintrag) steht das Typsymbol im Platz.
//
// Maßstab (seit w10-hud, ui/ingame/ui_scale.h): Der Widget-Baum liegt in logischen Pixeln des Spielbilds (Treffer der
// Maus, over_hud, Debug ui und click), gezeichnet wird in der HUD-Fläche über ScaledCanvas.
//
// Zeit (architektur.md 3): Das HUD ändert sich nur in ganzen Ticks; draw ist konstant und darf je Bild beliebig oft
// laufen.
//
// Aufrufreihenfolge je Tick (Integration, architektur.md 14 Verbindungen 2):
//   Phase Input: EventQueue::begin_tick, Hud::tick_input, MissionGestures::tick, MissionInput::tick mit einem
//   ActionSink, der Hud::on_action ruft; nach Phase D: Hud::update(units, status). Zeichnen in der Ebene Oberfläche.
//
// Die Umsetzung liegt nach Aufgabe in hud.cpp (Aufbau, Stand), hud_input.cpp (Knöpfe, Tasten, Sonderbefehle),
// hud_draw.cpp (Zeichnen) und hud_debug.cpp (Befehl "hud").
#pragma once

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/result.h"
#include "game/events.h"
#include "game/units/equipment_rules.h"
#include "game/units/unit.h"
#include "input/bindings.h"
#include "input/camera_control.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/button.h"
#include "ui/canvas.h"
#include "ui/career_view.h"
#include "ui/debug_ui.h"
#include "ui/frame_widget.h"
#include "ui/ingame/hud_commands.h"
#include "ui/ingame/hud_table.h"
#include "ui/ingame/strike_slots.h"
#include "ui/ingame/tactical_map.h"
#include "ui/ingame/talking_head.h"
#include "ui/ingame/ui_scale.h"
#include "ui/text.h"
#include "ui/widget.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::ui::ingame {

// Lebensring um das Gesicht in UnitInfo (slot_fade_quad_4ac960 0x4ac960, draw_rotated_quad_flat_4aca20 0x4aca20): erste
// Box von health_dial, gedreht um die feste Mitte (73, 90) (0x55c81c, 0x55c4e0) um (1 - r) · 2.4 (0x55c608), z 2.0
// hinter dem Rahmen UnitInfo (z 1.8). r = Leben / Höchstwert, höchstens 1. Farbe 0xffRRGGBB mit RR = ftol(r · 111 +
// 114) (0x55c824, 0x55c820), GG = BB = ftol((1 - r) · 58) (0x55c828). ABWEICHUNG: Das Original teilt durch einen Wert
// aus add_slot_block_4b1470 (vermutet der Höchstwert des Platzes), hier Unit::max_health.
inline constexpr float kHealthRingX = 73.0f;
inline constexpr float kHealthRingY = 90.0f;
struct HealthRing {
    float angle = 0.0f;
    uint32_t colour = 0;
};
HealthRing health_ring(float health, float max_health);

// Zustand, den Knöpfe und Tasten ändern dürfen (je Tick übergeben).
struct HudContext {
    game::units::UnitList& units;
    mission::CommandSink& commands;
    game::EventQueue& events;
};

class Hud {  // NOLINT(clang-analyzer-optin.performance.Padding): Gruppen nach Aufgabe statt nach Größe
public:
    // Blinkdauer der Zielzeile nach 0x72b mit b = 1 (+0x3050 = 1.0 s), in Ticks zu 30 Hz.
    static constexpr int kObjectiveBlinkTicks = 30;
    // Ebenen des Canvas (Ansicht des HUD: Eintrag 4 der Tabelle 0x560990, Schlüssel 300; die z-Stufen 2.0, 1.8, 1.0
    // des Zeichners als aufsteigende Schlüssel).
    static constexpr int kLayerFrames = 300;
    static constexpr int kLayerOverlay = 310;
    static constexpr int kLayerText = 320;
    // Sprechkopf: Rahmen TalkingHeadPanel aus Common/TalkingHead.b2d am rechten Rand (widget_draw_530ae0: x = Breite
    // der Anzeige - Rahmenbreite), y = Höhe des oberen Kinobalkens (Nachricht 0x1215 an 0x5b7ffc, Handler 0x52ca80:
    // Grad +0x10 mal 64.0 aus 0x55c6a0), ohne Kinobalken also 0.

    // Ohne debug::active() keine Anmeldung; sonst Befehl "hud" (Entscheidung 13.13: liest nur).
    Hud();
    ~Hud();
    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;
    Hud(Hud&&) = delete;
    Hud& operator=(Hud&&) = delete;

    // Aufbau
    // Rahmen und Knöpfe aus docs.hud (hud.b2d) für eine logische Fläche width x height, dazu der Sprechkopf aus
    // talking_head (Common/TalkingHead.b2d, nullptr: ohne). false, wenn ein Rahmen der Liste fehlt, den das HUD braucht
    // (StrikeTeam, Command, UnitInfo, formation_panel); der Rest bleibt dann leer. common (common/common.b2d, Ergänzung
    // w7-hud-ton): Rahmen TalkingHeadIcons und RankIcons; nullptr: ohne Gesicht im Sprechkopf und ohne Rangsymbole.
    struct Documents {
        const assets::B2dDocument& hud;
        const assets::B2dDocument* talking_head = nullptr;
        const assets::B2dDocument* common = nullptr;
    };
    bool build(const Documents& docs, const TextureLookup& textures, int width, int height);
    // hud/hud.b2d (Pflicht), Common/TalkingHead.b2d und common/common.b2d (fehlen sie: Warnung, ohne Sprechkopf bzw.
    // ohne Symbole) über die Dateischicht laden und bauen. Fehler: hud.b2d fehlt oder build scheitert.
    Status load(const files::FileSystem& fs, const TextureLookup& textures, int width, int height);
    // Neue Fläche (rects_update_screen_4ad1f0): Maßstab bestimmen und Rahmen neu setzen.
    void layout(int width, int height);
    bool built() const { return built_; }
    int width() const { return width_; }
    int height() const { return height_; }
    // w10-hud: IntegerScale und MaxScale der Anzeige (Vorgabe ganzzahlig, ohne Grenze); setzt neu, wenn gebaut.
    void set_scale_options(bool integer_scale, float max_scale);
    // Abbildung HUD-Fläche <-> logische Pixel nach dem letzten layout.
    const HudScale& scale() const { return scale_; }
    // Platzvergabe der Leiste nach dem letzten update.
    const StrikeSlots& strike_slots() const { return strike_slots_; }

    void set_locale(LocaleText text) { locale_ = std::move(text); }
    // Devices of mods, for their icons and the buttons of the extra places; before load() or build().
    void set_equipment(const game::units::EquipmentRules* equipment) { equipment_ = equipment; }
    // Places and squads of a mod platoon (hud_platoon.cpp); before load() or build().
    void set_layout(const game_data::PlatoonLayout& layout);
    // The compass turns by the look direction of the camera, clockwise on screen: up is north, looking east it points
    // left. hud_draw_cb_4a90f0 reads camera +0x3c (message 0x639), which camera_update_47bfa0 copies from +0x4c
    // (look yaw, orbit yaw + pi), not the orbit yaw +0x1c. Set every tick.
    void set_compass(const input::CameraPose& camera) { compass_yaw_ = camera.look_yaw; }
    // Open sniper scope: draws its picture on the HUD area (width, height) instead of the HUD, only the compass stays.
    // Empty: the HUD again.
    using ScopePainter = std::function<void(Canvas& canvas, const TextRenderer& text, float width, float height)>;
    void set_scope(ScopePainter painter) { scope_painter_ = std::move(painter); }

    // Ergänzung w7-hud-ton
    // Sprechkopf (ui/ingame/talking_head.h). Leer: kein Sprechkopf.
    using TalkingHeadView = ingame::TalkingHeadView;
    using TalkingHeadSource = ingame::TalkingHeadSource;
    void set_talking_head_source(TalkingHeadSource source) { talking_head_.set_source(std::move(source)); }
    // Gesicht (Index in game::units::face_table(), Soldat +0x84) und Rang (0..8, Soldat +0x54) einer Einheit des
    // Strike-Teams; -1 ohne. Die Engine liefert sie aus dem Zug (Unit kennt beides nicht).
    struct SlotPortrait {
        int face = -1;
        int rank = -1;
        // Weitere Werte des Soldaten für das Nachrücken in der Leiste (StrikeSlots::Standing): +0x7c, +0x78, +0x68.
        int experience = 0;
        int kills = 0;
        float hp = 0.0f;
        // Typnamen der Waffenplätze (Soldat +0x88, +0x8c), leer ohne. panel_slots_refresh_4ab3c0 setzt in weapon_1/2
        // das Symbol des Typs (Tabelle 0x5b7ff0, UnitTypeIcons; Bild per Typname, unit_type_icons_load_4b08e0).
        std::array<std::string, game::units::kWeaponSlots> weapons{};
    };
    using SlotPortraitSource = std::function<SlotPortrait(const game::units::Unit& unit)>;
    void set_slot_portraits(SlotPortraitSource source) { slot_portraits_ = std::move(source); }
    // Rank pictures of mods (game/units/career.h); before load.
    void set_career(CareerArt art) { career_ = std::move(art); }
    // Kinobalken während einer Skriptfahrt der Kamera (camera_control_flag1_set_4f19e0 send_1213_to_5b7ffc_52cf50(1,
    // 0.5), camera_control_end_4f1bc0 (0, 0.5); draw_bars_52cec0 zeichnet oben und unten Balken der Höhe
    // Zustand · 64). Je update() läuft der Zustand in 0,5 s auf das Ziel.
    void set_letterbox(bool on) { letterbox_target_ = on ? 1.0f : 0.0f; }
    // Tactical map (ui/ingame/tactical_map.h): its frames after build(), marks and camera through tactical_map().
    bool add_map(const TacticalMapDocs& docs, const TextureLookup& textures, std::string_view level);
    Status load_map(const files::FileSystem& fs, const TextureLookup& textures, std::string_view level);
    TacticalMap& tactical_map() { return map_; }
    // Terrain height for the orders of a click on the big map.
    void set_ground(std::function<std::optional<float>(float, float)> ground) { ground_ = std::move(ground); }
    float letterbox() const { return letterbox_; }
    // A sequence or script camera holds the view: only bars and talking head are drawn. Ends before the bars are gone.
    bool view_locked() const { return letterbox_target_ > 0.0f; }
    const TalkingHeadView& talking_head() const { return talking_head_.view(); }
    // Ergänzung der Vorbereitung von Welle 8 (additiv, Umsetzung w8-hud): Quelle der Sonderbefehle je Einheit (Bits
    // special_bit); leer: keine. Debug "hud" zeigt die freien Sonderbefehle der aktuellen Einheit, Klickziel über den
    // Steuernamen des Knopfs (Befehl ui).
    void set_special_commands(SpecialCommandSource source) { special_source_ = std::move(source); }
    // Dark level: the soldiers have search lights and command_6 is offered (game/lamps.h).
    void set_lamps(bool on) { lamps_ = on; }
    // Sonderbefehle, deren Bild ohne Freigabe dasteht (Luftschlag ohne Vorrat, L_4abbdd in 0x4ab6f0).
    void set_locked_special_commands(SpecialCommandSource source) { special_locked_source_ = std::move(source); }
    // Commands whose supply is used up: the button stays, but a press sends the event at once and without a target, so
    // that the system can answer (Medevac: voice 0x3d).
    void set_spent_special_commands(SpecialCommandSource source) { special_spent_source_ = std::move(source); }
    // Mines a unit still carries (0 for everybody else). The button "Lay mines" shows the most of all selected units in
    // yellow in its lower right corner; at 0 it is locked (panel_slot_buttons_update_4ab6f0 case 6).
    using MineSource = std::function<int(const game::units::Unit& unit)>;
    void set_mine_source(MineSource source) { mine_source_ = std::move(source); }
    // What is left of the shield or cloak store of a unit, 0..1; nothing for a unit without one.
    using StoreSource = std::function<std::optional<float>(const game::units::Unit& unit)>;
    void set_store_source(StoreSource source) { store_source_ = std::move(source); }
    // Micro rocket salvos a unit still carries, shown the same way on the button "Micro Rocket".
    void set_rocket_source(MineSource source) { rocket_source_ = std::move(source); }
    // Air strikes and medevac boats left in the mission, the same for every caller. Their buttons show the number like
    // the mines, at 0 none (hud_draw_cb_4a90f0, panel +0x2e1c and +0x2e20).
    using StockSource = std::function<int(SpecialCommand command)>;
    void set_stock_source(StockSource source) { stock_source_ = std::move(source); }
    // Umsetzung w8-hud (neue Abfragen): Bits der Quelle für die aktuelle Einheit nach dem letzten update.
    uint32_t special_commands() const { return special_bits_; }
    // Kennung des Knopfs, der den Sonderbefehl gerade trägt (command_14..17 bzw. command_11..13), -1 ohne.
    int special_button(SpecialCommand c) const;
    // Truck in C1M4 an (Bit 0 von +0x3054 des HUD, umgeschaltet von Ext COM3).
    bool truck_on() const { return truck_on_; }
    // Bits wie +0x3060 des HUD seit dem Anlegen (nur Debug; die Ereignisse HudState tragen je Druck nur ihre Bits).
    uint32_t hud_state() const { return hud_state_; }
    // UnitInfo der aktuellen Einheit (slot_entry_draw_4ac7a0): Anteil der Munition der aktiven Waffe (Breite des
    // Munitionsbalkens, 0..1; Munition durch WeaponState::max_ammo), aktive Waffe (Unit::active_weapon; 0, 1 oder -1)
    // und leere Waffen (Leer-Symbol auf weapon_1/2).
    float ammo_fraction() const { return ammo_bar_; }
    int active_weapon() const { return active_weapon_; }
    bool weapon_empty(int k) const {
        return k >= 0 && k < game::units::kWeaponSlots && weapon_empty_[static_cast<size_t>(k)];
    }

    // je Tick
    // Phase Input: Zeigerereignisse an die Knöpfe (UiRoot::update); gedrückte Knöpfe wirken sofort (0x81f).
    void tick_input(const input::InputFrame& in, HudContext& ctx);
    // Belegung (st_user_input_47ca70, input/bindings.h): HudCommand, SquadSelect, SquadAssign, SquadAlt, Formation,
    // HudSlot, CancelCommand, HudMessage715. true, wenn die Aktion dem HUD gehört.
    bool on_action(const input::ActionEvent& e, HudContext& ctx);
    // Nach Phase D: Einheitenleiste, Knopfzustände, Zielzeile, Sprechkopf aus dem Stand des Einsatzes.
    void update(const game::units::UnitList& list, const mission::MissionStatus& status);

    // Liegt (x, y) über einem sichtbaren Rahmen des HUD (point_hit_47f430 prüft die Rechtecke der Tafeln)? Klicks dort
    // gehen an das HUD, nicht an die Karte.
    bool over_hud(int x, int y) const;

    // Zeigermodus (für die Gesten)
    PendingCommand pending() const { return pending_; }
    void clear_pending();
    // COM7: the points placed so far, empty outside the placing mode (maps and world show them).
    std::span<const vec3> waypoints() const {
        return pending_ == PendingCommand::Waypoints ? std::span<const vec3>(route_) : std::span<const vec3>();
    }
    // A click while placing (world or big map); the ninth stores the route and ends placing.
    void add_waypoint(const vec3& point, HudContext& ctx);
    // Der Sonderbefehl, dessen Ziel der nächste Linksklick gibt (nur bei pending() == Special).
    SpecialCommand pending_special() const { return pending_special_; }
    // Klick auf das Ziel des gewählten Sonderbefehls (Aufgabe 6): GameEvent SpecialCommand mit unit = aktuelle Einheit,
    // other = Ziel (kNoUnit ohne), pos = Punkt, a = Befehl, b = 1, danach ist der Zeigermodus beendet. false: kein
    // Modus oder das Ziel passt nicht (special_aim), der Modus bleibt. target: Einheit unter dem Zeiger (kNoUnit ohne),
    // ground: Bodenpunkt unter dem Zeiger.
    bool give_special_target(game::units::UnitId target, const std::optional<vec3>& ground, HudContext& ctx);
    // The click after a tech button (pending() == Tech): the point for the nova bomb, the bug hole for the nerve gas.
    bool give_tech_target(game::units::UnitId target, const std::optional<vec3>& ground, HudContext& ctx);
    // The tech waiting for its click names a unit (the bug hole of the nerve gas), not a point.
    bool tech_wants_unit(const game::units::UnitList& list) const;
    // The next click names a fallen soldier (Medevac) instead of a living unit.
    bool wants_fallen() const {
        return pending_ == PendingCommand::Special && pending_special_ == SpecialCommand::Medevac;
    }
    // Formationsvorlage für Move (0..7, -1 ohne).
    int formation() const { return formation_; }
    // Befehl über die Gesten (Klick auf die Karte): an den CommandSink, merkt sich den letzten Befehl für Debug.
    void issue(const mission::Command& cmd, HudContext& ctx, std::string_view how);

    // Zeichnen
    void draw(Canvas& screen, const TextRenderer& text) const;

    // Abfragen, Debug
    const UiRoot& ui() const { return ui_; }
    Button* button(int id) const;
    bool shown() const { return shown_; }
    bool formation_panel_shown() const { return formation_panel_; }
    uint32_t enabled_bits() const { return enabled_; }
    game::units::UnitId current_unit() const { return current_; }
    game::units::UnitId slot_unit(int slot) const;
    const std::string& objective_text() const { return objective_text_; }
    const std::string& last_command() const { return last_command_; }
    // Ebene für die Debug-Schnittstelle (Titel "hud", nimmt Eingabe); leer, solange nicht gebaut.
    void debug_layers(std::vector<DebugLayer>& out) const;
    void register_debug(debug::Registry& registry);
    // Ausgabe des Befehls "hud", eine Zeile je Eintrag.
    std::vector<std::string> debug_lines() const;

private:
    struct Panel {
        FrameRefs refs;
        FrameWidget* frame = nullptr;
    };
    // Bild eines Gesichts der Tabelle 0x592488: +0x08 normal, +0x0c hervorgehoben.
    enum class FaceImage : uint8_t { Normal, Lit };
    // Trupp wählen: Auswahl ersetzen oder ergänzen.
    enum class SquadPick : uint8_t { Replace, Add };

    // Aufbau (hud.cpp)
    void load_common(const assets::B2dDocument* common, const TextureLookup& textures);
    void clear_built(const TextureLookup& textures);
    void load_frames(const assets::B2dDocument& doc, const assets::B2dDocument* talking_head,
                     const TextureLookup& textures);
    FrameWidget* end_frame(int index);
    Panel build_panel(const assets::B2dDocument& doc, int index, const TextureLookup& textures);
    void init_button_images();
    void remember_design_rects(const Widget& parent);
    // More rows of places and group_4 for a mod platoon (hud_platoon.cpp)
    int rows() const;
    void add_platoon_places();
    Button& add_strike_button(const Button& like, const RectF& rect, int id, const std::string& name);
    void draw_squad_digit(Canvas& canvas) const;
    // Stand (hud.cpp)
    void update_objective(const mission::MissionStatus& status);
    void update_slots(const game::units::UnitList& list);
    const game::units::Unit* pick_current(const game::units::UnitList& list);
    void update_portraits(const game::units::UnitList& list, const game::units::Unit* cur);
    void update_item_icons(const game::units::Unit* cur);  // weapons and tech items of the current unit
    void update_letterbox();
    void update_selection_buttons();
    void update_equipment_buttons(const game::units::Unit* cur);  // weapon_N and tech_N
    void update_unit_buttons(const game::units::Unit* cur);
    void update_specials(const game::units::UnitList& list, const game::units::Unit* cur);
    int assign_special_slots(const game::units::Unit* cur, uint32_t locked);
    void update_truck_mode(const game::units::UnitList& list);
    void update_ammo(const game::units::Unit* cur);
    void apply_visibility();
    // Eingabe (hud_input.cpp)
    void on_widget(const WidgetEvent& e);
    void on_hud_command(const input::ActionEvent& e, HudContext& ctx);
    void press(int id, HudContext& ctx);
    void press_command(int bit, HudContext& ctx);
    void press_tech(int slot, HudContext& ctx);
    void press_route(int bit, HudContext& ctx);  // COM7 to COM9
    void store_route(HudContext& ctx);
    void set_behaviour(int level, HudContext& ctx);
    void select_slot(int slot, bool add, HudContext& ctx) const;
    void select_group(int group, HudContext& ctx) const;
    static void select_squad(int squad, SquadPick pick, HudContext& ctx);
    void store_squad(int squad, HudContext& ctx);
    void set_formation(int index, std::string_view how, HudContext& ctx);
    void cycle_map();
    void map_order(const vec3& point, HudContext& ctx);
    // w8-hud: Sonderbefehle, HudState, Zieltext, Munition.
    bool press_special_std(int bit, HudContext& ctx);  // command_11..13 mit Bit der Quelle; false: kein Sonderbefehl
    void press_special(int slot, HudContext& ctx);     // command_(14 + slot)
    void push_special(SpecialCommand c, HudContext& ctx) const;  // SpecialCommand of the current unit, no target
    void push_hud_state(uint32_t bits, HudContext& ctx);
    static void selection_changed(HudContext& ctx);
    bool button_usable(int id) const;
    // Zeichnen (hud_draw.cpp)
    void draw_talking_head(Canvas& canvas, const TextRenderer& text) const;
    void draw_compass(Canvas& canvas) const;
    void draw_health_ring(Canvas& canvas) const;
    void draw_slots(Canvas& canvas) const;
    void draw_slot_health(Canvas& canvas, const FrameBox* white) const;
    void draw_slot_marks(Canvas& canvas, const FrameBox& white) const;
    void draw_portraits(Canvas& canvas) const;
    void draw_commands(Canvas& canvas) const;
    void draw_counts(Canvas& canvas, const TextRenderer& text) const;
    void draw_count(Canvas& canvas, const TextRenderer& text, SpecialCommand command, int count) const;
    // Most of the selected units, locks the button at 0.
    int supply_of(const game::units::UnitList& list, const MineSource& source, SpecialCommand command,
                  uint32_t& locked);
    const FrameBox* command_icon(int bit) const;
    void draw_unit_face(Canvas& canvas) const;
    void draw_unit_info_extras(Canvas& canvas) const;
    void draw_store_bar(Canvas& canvas) const;
    // Rechteck eines Widgets in der HUD-Fläche (zum Zeichnen).
    RectF hud_rect(const Widget& w) const { return scale_.to_hud(w.screen_rect()); }
    void draw_widgets(Canvas& canvas, const Widget& parent) const;
    // Debug (hud_debug.cpp)
    void debug_slot_lines(std::vector<std::string>& out) const;
    void debug_unit_lines(std::vector<std::string>& out) const;
    void debug_button_lines(std::vector<std::string>& out) const;
    std::string button_meaning(int id) const;
    void debug_special_lines(std::vector<std::string>& out) const;
    void debug_ammo_lines(std::vector<std::string>& out) const;
    void debug_stock_lines(std::vector<std::string>& out) const;
    // Symbole
    const FrameBox* type_icon(std::string_view type_name) const;  // UnitTypeIcons zum Typnamen, nullptr ohne
    const FrameBox* rank_icon(int rank) const;
    void add_career_ranks();
    CareerArt career_;
    TextureId face_texture(int face, FaceImage image);
    const FrameBox* box(int frame, int id) const;

    UiRoot ui_;
    bool built_ = false;
    int width_ = 0, height_ = 0;
    // w10-hud: Maßstab und Lage aller Widgets in der HUD-Fläche (relativ zum Elter, wie gebaut).
    bool integer_scale_ = true;
    float max_scale_ = 0.0f;
    HudScale scale_;
    ScopePainter scope_painter_;
    std::vector<std::pair<Widget*, RectF>> design_rects_;
    game_data::PlatoonLayout layout_;
    float platoon_height_ = 0.0f;  // the added rows of the strike team panel, HUD points
    StrikeSlots strike_slots_;
    std::array<const FrameBox*, kSlotPlaces> slot_type_icon_{};
    std::array<bool, kSlotPlaces> slot_on_turret_{};
    const FrameBox* current_type_icon_ = nullptr;
    TextureId greyout_tex_ = kNoTexture;  // sprites/effects/greyout.ppm über Gefallenen
    Panel strike_, command_, info_, formation_panel_widget_;
    FrameWidget* strike_end_ = nullptr;   // StrikeTeamEnd (Formationsleiste zu)
    FrameWidget* strike_end2_ = nullptr;  // StrikeTeamEnd2 (Formationsleiste offen)
    // Boxen aller Rahmen der Liste (Reihenfolge der Liste des Originals, umgekehrt zur Datei), Größe aus D=.
    std::array<std::vector<FrameBox>, kHudFrameCount> frame_boxes_;
    std::array<float, kHudFrameCount> frame_w_{}, frame_h_{};
    // Ergänzung w7-hud-ton: Symbole aus common/common.b2d, Gesichter, Sprechkopf, Kinobalken.
    TalkingHead talking_head_;
    std::vector<FrameBox> rank_icons_;                          // RankIcons, Box-Kennung = Rang
    std::vector<std::pair<std::string, FrameBox>> type_icons_;  // UnitTypeIcons: Bildname (Typname) und Box mit Textur
    TextureLookup textures_;
    SlotPortraitSource slot_portraits_;
    std::array<SlotPortrait, kSlotPlaces> slot_portrait_{};
    std::array<TextureId, kSlotPlaces> slot_face_tex_{};
    SlotPortrait current_portrait_;
    TextureId current_face_tex_ = kNoTexture;
    float current_health_ = 0.0f, current_max_health_ = 0.0f;  // aktuelle Einheit, für den Lebensring
    std::array<const FrameBox*, game::units::kTechSlots> current_tech_icons_{};
    std::array<const FrameBox*, game::units::kWeaponSlots> current_weapon_icons_{};
    float letterbox_ = 0.0f, letterbox_target_ = 0.0f;
    mission::EndView end_view_;  // Endsequenz (ENDGAME, ui/ingame/end_view.h); mit hud_hidden zeichnet draw nur sie
    void add_extra_buttons();    // weapon_3/4 and tech_3/4 of the places of mods, hidden until the unit uses one
    std::array<Button*, kHudButtonIds> buttons_{};
    const game::units::EquipmentRules* equipment_ = nullptr;
    SpecialCommandSource special_source_;  // Vorbereitung Welle 8 (w8-hud)
    SpecialCommandSource special_locked_source_;
    SpecialCommandSource special_spent_source_;
    MineSource mine_source_;
    int mines_shown_ = 0;  // +0x2e30 of the original
    StockSource stock_source_;
    MineSource rocket_source_;
    int rockets_shown_ = 0;  // +0x2e2c of the original
    // w8-hud: Stand der Sonderbefehle (aktuelle Einheit), Belegung von command_14..17 (Wert von SpecialCommand, -1
    // leer).
    uint32_t special_bits_ = 0;
    std::array<int, 4> special_slot_{-1, -1, -1, -1};
    std::array<bool, 4> special_locked_{};  // Bild ohne Freigabe (call retrieval am Leutnant, Ruf nicht frei)
    bool truck_on_ = false;                 // +0x3054 Bit 0
    bool truck_mode_ = false;  // eine Einheit der Leiste hat Truck (+0xf70 = 0x1000, owner_set_mode_f70_4ade10)
    uint32_t hud_state_ = 0;   // +0x3060 (Debug)
    std::string objective_status_text_;  // MissionStatus::objective_text beim letzten Wechsel
    std::vector<FrameBox> misc_icons_;   // MiscIcons aus common/common.b2d, Box-Kennung = Schlüssel
    float ammo_bar_ = 0.0f;
    StoreSource store_source_;
    std::optional<float> store_bar_;  // of the current unit
    bool store_cloak_ = false;
    int active_weapon_ = -1;
    bool has_weapon_ = false;
    std::array<bool, game::units::kWeaponSlots> weapon_empty_{};
    std::array<int32_t, game::units::kWeaponSlots> weapon_ammo_{-1, -1, -1, -1}, weapon_max_{-1, -1, -1, -1};

    // Stand
    std::array<game::units::UnitId, kSlotPlaces> slots_{};  // wählbare Mitglieder (strike_slots_.present)
    std::array<float, kSlotPlaces> slot_health_{};
    std::array<bool, kSlotPlaces> selected_slots_{};
    std::vector<game::units::UnitId> selected_;  // alle gewählten Einheiten nach dem letzten update
    game::units::UnitId current_ = game::units::kNoUnit;
    uint32_t enabled_ = 0xffffffffu;
    uint32_t current_mask_ = 0;
    bool lamps_ = false;
    int current_level_ = 1;  // Verhaltensstufe der aktuellen Einheit (0x255), Grundzustand 1
    bool shown_ = true;
    TacticalMap map_;
    std::function<std::optional<float>(float, float)> ground_;
    bool formation_panel_ = false;
    int formation_ = -1;
    PendingCommand pending_ = PendingCommand::None;
    SpecialCommand pending_special_ = SpecialCommand::CallRetrieval;  // gültig bei pending_ == Special
    int pending_tech_ = 0;                                            // tech slot, valid with pending_ == Tech
    std::vector<vec3> route_;                                         // valid with pending_ == Waypoints
    int pressed_command_ = -1;  // +0x2e3c: zuletzt gedrückter Befehlsknopf (Bit), rot hinterlegt
    int objective_line_ = -1;
    std::string objective_text_;
    int blink_ticks_ = 0;
    uint64_t ticks_ = 0;
    std::string dialogue_;
    std::string last_command_;
    float compass_yaw_ = 0.0f;
    LocaleText locale_;
    HudContext* ctx_ = nullptr;  // nur während tick_input gesetzt
    bool left_pressed_ = false;  // linke Taste in diesem Tick gedrückt (nur dann wirkt PressBegin)
    bool ctrl_ = false;          // Strg im laufenden Tick (Platz- und Gruppenknöpfe ergänzen dann, L_4a8651)
    debug::Registration reg_;
};

}  // namespace restta::ui::ingame
