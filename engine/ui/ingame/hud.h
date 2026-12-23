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
//     wechselt je Bild); Kompass gedreht um (W - 64 · s, H - 138 - 64) mit s = 0.5 unter 1024 Pixel Breite (0x55c810);
//     ist das HUD an: StrikeTeam mit Abschluss StrikeTeamEnd bzw. StrikeTeamEnd2 und Knöpfen, Formationsleiste nur mit
//     +0x1c Bit 8 (Knopf f, L_4a816d); mit gewählter Einheit Command mit Knöpfen (gedrückter Befehl rot mit white32,
//     0xffff0000) und UnitInfo.
//   Knöpfe handeln beim Drücken (Nachricht 0x81f, Zweig L_4a8552), nicht beim Loslassen; Verteiler über die Bytetabelle
//     0x4a9084 (Kennung - 0x15): Gruppen, f, Befehle, Waffe, Technik, agg_1..4, form_1..8, is.
//   Befehlsknöpfe: command_(b + 1) gehört zu Befehlsbit b (0x727 mit a = 1 drückt +0x1d20 + 4b, L_4a7d30). Bits 0..12
//   sind
//     die Standardbefehle (Bildkennung in commands_std, Logzeilen COM1 bis COM10, Ext COM1 bis 3 in
//     command_buttons_update_4a98f0); command_14..17 tragen die Sonderbefehle der Einheit (+0x1d54, gezählt über die
//     Maske +0xdc4 der gewählten Einheit).
//   Verhaltensmodus (0x21e an die Welt, send_125_49ab80): agg_1..4 senden 0, 1, 2, 3 (L_4a8a97 bis L_4a8b2b), ebenso
//     Nachricht 0x728 (Tasten V, C, X, Z, L_4a7f7b). 0 ist Stealth (C3M5 "switches to stealth mode" 0x4e1b70 sendet
//     0x21e(0)), 1 ist der Grundzustand (entity_reset_42cbc0 sendet 0x21e(1)), 2 Aggressive und 3 Berserk (C1M1A
//     c1m1a_update_4e7680: Ziele 4, 6, 8 prüfen 0x255 gegen 0, 2, 3, Logzeilen "C1M1A: Stealth mode" 0x57b04c,
//     "Aggressive mode" 0x57b004, "Berserk mode" 0x57afc8).
//   Formationen: form_1..8 und 0x731 (F1 bis F8) wählen die Vorlagen 0x56bd38 ("TPL_...").
//   Sprechkopf: eigenes Objekt (fn_530700 0x530700 lädt Common/TalkingHead.b2d, Rahmen TalkingHeadPanel 264x78;
//   Zeichner
//     widget_draw_530ae0 rechtsbündig, Gesicht in Box 1 und Text in Box 2 eingeblendet über 0.25 s). Der Rahmen
//     "talkhead" in hud.b2d steht in keiner Tabelle der Exe und hat in seinem Texturausschnitt Alpha 0 (nicht benutzt).
//     Seit w7-hud-ton (fn_530700 Nachricht 0x1716, widget_draw_530ae0): Gesicht = Box mit Kennung Kopf aus dem Rahmen
//     TalkingHeadIcons von common/common.b2d an Box 1 (Deckkraft als Alpha), Beschriftung = Locale-Zeile +0x08 des
//     STTH_DEF rechtsbündig an der rechten Kante von Box 2 in Schrift 1 mit Schatten, Farbe 0xcfe1ff (C1M1A: line908,
//     der Name des Sprechers; einen Untertitel des gesprochenen Texts zeichnet das Original nicht).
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
#pragma once

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/result.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "input/bindings.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/button.h"
#include "ui/canvas.h"
#include "ui/debug_ui.h"
#include "ui/frame_widget.h"
#include "ui/ingame/hud_table.h"
#include "ui/ingame/strike_slots.h"
#include "ui/ingame/ui_scale.h"
#include "ui/text.h"
#include "ui/widget.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::ui::ingame {

// ------------------------------------------------------------------------------------------------ Bits von hud_enabled
// MissionStatus::hud_enabled: Bit b (0..16) gibt command_(b + 1) frei, wie das Befehlsbit von 0x727 (mission/script.h).
// Für die übrigen Knopfgruppen hat das Original keine Bits in diesem Sinn (es sperrt über die Schalter +0x28 des HUD,
// 0x737 bis 0x73b); hier vom Paket gesetzt, Bestätigung durch die Missionssteuerung offen:
// Sind alle Bits ab 17 null (ein Skript, das nur die Befehlsbits kennt), gelten die vier Gruppen als frei; sperren
// lassen sie sich nur, wenn mindestens eines der oberen Bits gesetzt ist.
inline constexpr int kCommandBits = 17;
inline constexpr uint32_t kCommandMask = (1u << kCommandBits) - 1;
constexpr uint32_t command_bit(int b) {
    return 1u << b;
}
inline constexpr uint32_t kHudAggression = 1u << 24;  // agg_1..4 und Tasten V, C, X, Z
inline constexpr uint32_t kHudFormations = 1u << 25;  // f, form_1..8 und F1 bis F8
inline constexpr uint32_t kHudSelection = 1u << 26;   // slot_*, group_* und Tasten 1 bis 9
inline constexpr uint32_t kHudEquipment = 1u << 27;   // weapon_*, tech_*, is

// Standardbefehle, Bit wie 0x727 b und Bildkennung in commands_std (hud.b2d [F25]); Logzeilen in
// command_buttons_update_4a98f0: COM1 Move 0x56cbec, COM2 Freeze 0x56cbd4, COM3 Attack 0x56cbbc, COM4 Hold Ground
// 0x56cba0, COM5 Guard unit 0x56cb84, COM6 search light 0x56cb60, COM7 waypoints 0x56cb40, COM8 goto waypoints
// 0x56cb00, COM9 patrol 0x56cae0, COM10 retrieval zone 0x56cabc, Ext COM1 bounce 0x56caa0, Ext COM2 pick up bug
// 0x56ca80, C1M4 truck 0x56ca30.
enum class StdCommand : uint8_t {
    Move = 0,               // COM1: +0x68 = 1, +0x50 = 4, Ziel per Klick
    Stop = 1,               // COM2 "Freeze": sofort 0x27b und 0x26b an die Welt
    Attack = 2,             // COM3: +0x68 = 5, +0x50 = 2, Ziel per Klick
    Hold = 3,               // COM4 "Hold Ground": sofort 0x26d
    Guard = 4,              // COM5 "Guard unit": +0x68 = 8, +0x50 = 1, Einheit per Klick
    Light = 5,              // COM6 Suchscheinwerfer
    AssignWaypoints = 6,    // COM7
    GotoWaypoints = 7,      // COM8
    PatrolWaypoints = 8,    // COM9
    GotoRetrievalZone = 9,  // COM10
    Bounce = 10,            // Ext COM1
    BugRetrieval = 11,      // Ext COM2
    TruckControl = 12,      // Ext COM3 / C1M4
};
inline constexpr int kStdCommandCount = 13;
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

// Sonderbefehle (Ergänzung der Vorbereitung von Welle 8, additiv; Umsetzung Paket w8-hud). Im Original zeigen
// command_14..17 die Sonderbefehle der gewählten Einheit (Maske +0xdc4, command_buttons_update_4a98f0); "call
// retrieval" (0x56c96c, Sonderbefehl 0xc des Leutnants) ist frei, wenn MISSCONT owner_flag28_bit8_4aded0(1) gesetzt hat
// (mission/retrieval.h). Drücken: CallRetrieval schickt GameEvent RetrievalCalled (0x928, unit = Einheit), die übrigen
// GameEvent SpecialCommand (a = Wert unten, b = 1 an bzw. 0 aus). Die Bits liefert je Einheit die Quelle, die die
// Integration setzt (set_special_commands); ohne Quelle gibt es keine Sonderbefehle.
enum class SpecialCommand : uint8_t {
    CallRetrieval = 0,  // "call retrieval" 0x56c96c -> 0x928
    Truck = 1,          // C1M4 "move/stop the truck" 0x56ca30 (Ext COM3, StdCommand::TruckControl)
    Bounce = 2,         // Ext COM1 bounce 0x56caa0
    BugPickup = 3,      // Ext COM2 pick up bug 0x56ca80
    // Seit Aufgabe 6 (docs/autopilot.md 14): die übrigen Boxen von commands_unique (hud/hud.b2d), Bild und Index im
    // Original siehe original_special_index. Das Original bietet sie je Einheit über die Maske +0xdc4 an
    // (slot_flags_collect_4acf70); die Engine bietet Heal und Repair je Typ an (game/specialists.h), LayMines und
    // DetonateMines dem Combat Engineer (game/mines.h), Airstrike dem Leutnant (game/airstrike.h), Snipe dem MISt
    // (game/sniper.h), Medevac dem Sanitäter (game/medevac.h), die übrigen nur ein Skript (HudSpecialMode).
    Heal = 4,
    Repair,
    SenseBug,
    ControlMind,
    ForceShield,
    PsychicShadow,
    LayMines,
    Medevac,
    Snipe,
    DetonateMines,
    Cloak,
    PowerShield,
    Airstrike,
    SpyCam,
    MicroRocket,
    Artillery,
};
inline constexpr int kSpecialCommandCount = 20;
// Was der Klick nach dem Sonderbefehl treffen muss. ABGELEITET aus den Zeigerbildern (sprites/cursor: heal, repair,
// airstrike, artillery, microrockets, medivac, mind_control, lay_mine, docs/engine/eingabe.md 2.2); der Zeigermodus
// des Originals (mode_select_47e220) ist nicht je Befehl gelesen. SpyCam ist vermutet. Snipe hat
// kein Ziel: command_buttons_update_4a98f0 (L_4aa507) öffnet das Zielfernrohr (game/sniper.h).
enum class SpecialAim : uint8_t {
    None,    // wirkt sofort (Snipe, Cloak, DetonateMines, die Schilde, SenseBug, PsychicShadow)
    Unit,    // eine Einheit (Heal, Repair, Medevac, ControlMind)
    Ground,  // ein Punkt der Karte (LayMines, SpyCam)
    Either,  // Einheit oder Punkt (Airstrike, Artillery, MicroRocket)
};
SpecialAim special_aim(SpecialCommand c);
constexpr uint32_t special_bit(SpecialCommand c) {
    return 1u << static_cast<int>(c);
}
using SpecialCommandSource = std::function<uint32_t(const game::units::Unit& unit)>;
// Umsetzung w8-hud (neue Funktionen, additiv). Lage im Original (command_buttons_update_4a98f0, Sprungtabelle 0x4aafb4
// über Kennung - 0x19; panel_slot_buttons_update_4ab6f0): nur "call retrieval" ist ein Sonderbefehl im engeren Sinn
// ("SP Com", Index 12 der Tabelle 0x4ab070, Bild commands_unique Box 12) und liegt in command_14..17 (der k-te gesetzte
// Sonderbefehl in command_(14 + k), aufsteigend nach Index). Truck, Bounce und BugPickup sind die Standardbefehle 12,
// 10, 11 (Ext COM3, COM1, COM2) auf command_13, command_11, command_12 mit dem Bild aus commands_std; die Quelle
// schaltet sie für die Einheit frei (im Original +0xf70 = 0x1000 in C1M4 bzw. Bits 0x400, 0x800 aus
// slot_flags_collect_4acf70). Kurzname für Log und Debug ("call_retrieval", "truck", "bounce", "bug_pickup").
std::string_view special_command_name(SpecialCommand c);
// Index des Sonderbefehls im Original (Fall der Tabelle 0x4ab070, Bit der Maske +0xdc4, b von 0x727 mit a = 0), -1 für
// die drei Standardbefehle.
int original_special_index(SpecialCommand c);
// Befehlsbit des Knopfs für Truck, Bounce, BugPickup (StdCommand), -1 für CallRetrieval.
int special_std_bit(SpecialCommand c);

// Kurzname eines Befehlsbits für Log und Debug ("move", "stop", ...; Bits 13..16 "unique_1".."unique_4").
std::string_view command_name(int bit);

// Befehlsmaske einer Einheit (Bit b wie oben). ABWEICHUNG: Im Original kommt die Maske je Einheit aus der Platztabelle
// (+0xdc0 der 21 Einträge, 0x4a9820); deren Herkunft ist nicht belegt. Hier je Art: Soldaten Move, Stop, Attack, Hold,
// Guard und die Wegpunkte (abgelesen am Referenzbild 3175-d3d-off-95s.png, rote Knöpfe), sonst Move, Stop, Attack,
// Hold.
uint32_t unit_command_mask(const game::units::Unit& u);

// Verhaltensstufe des Originals (0x21e, 0x255) zu units::Behaviour und zurück (Belege im Kopf).
game::units::Behaviour behaviour_from_level(int level);
int level_from_behaviour(game::units::Behaviour b);

// Was ein Klick auf die Karte als nächstes tun soll (Zeigermodus des Originals, st_UserInput +0x50/+0x68).
enum class PendingCommand : uint8_t { None, Move, Attack, Guard, Special };
std::string_view pending_name(PendingCommand p);

// Zustand, den Knöpfe und Tasten ändern dürfen (je Tick übergeben).
struct HudContext {
    game::units::UnitList& units;
    mission::CommandSink& commands;
    game::EventQueue& events;
};

// Locale-Text einer Zeile (Engine: game_data::LocaleTable::line), leer ohne.
using LocaleText = std::function<std::string(int line)>;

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

    // ---------------------------------------------------------------- Aufbau
    // Rahmen und Knöpfe aus doc (hud.b2d) für eine logische Fläche width x height, dazu der Sprechkopf aus talking_head
    // (Common/TalkingHead.b2d, nullptr: ohne). false, wenn ein Rahmen der Liste fehlt, den das HUD braucht (StrikeTeam,
    // Command, UnitInfo, formation_panel); der Rest bleibt dann leer.
    // common (common/common.b2d, Ergänzung w7-hud-ton): Rahmen TalkingHeadIcons und RankIcons; nullptr: ohne Gesicht im
    // Sprechkopf und ohne Rangsymbole.
    bool build(const assets::B2dDocument& doc, const TextureLookup& textures, int width, int height,
               const assets::B2dDocument* talking_head = nullptr, const assets::B2dDocument* common = nullptr);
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
    // Gieren der Kamera für den Kompass (Bogenmaß); von der Integration je Tick gesetzt.
    void set_compass(float yaw) { compass_yaw_ = yaw; }
    // Open sniper scope: draws its picture on the HUD area (width, height) instead of the HUD, only the compass stays.
    // Empty: the HUD again.
    using ScopePainter = std::function<void(Canvas& canvas, const TextRenderer& text, float width, float height)>;
    void set_scope(ScopePainter painter) { scope_painter_ = std::move(painter); }

    // ---------------------------------------------------------------- Ergänzung w7-hud-ton
    // Sprechkopf, wie ihn der Ton gerade zeigt (audio::Voice: Zeile und Deckkraft, fn_530700 +0x30, +0x44, +0x38).
    // head = Bild in TalkingHeadIcons, caption_line = Locale-Zeile unter dem Kopf, alpha 0..1. Leer: kein Sprechkopf.
    // Ohne Quelle nimmt update() MissionStatus::dialogue_def und blendet selbst in 0,25 s ein und aus (13.11).
    struct TalkingHeadView {
        int head = -1;
        int caption_line = -1;
        float alpha = 0.0f;
    };
    using TalkingHeadSource = std::function<std::optional<TalkingHeadView>()>;
    void set_talking_head_source(TalkingHeadSource source) { talking_head_source_ = std::move(source); }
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
        std::array<std::string, 2> weapons{};
    };
    using SlotPortraitSource = std::function<SlotPortrait(const game::units::Unit& unit)>;
    void set_slot_portraits(SlotPortraitSource source) { slot_portraits_ = std::move(source); }
    // Kinobalken während einer Skriptfahrt der Kamera (camera_control_flag1_set_4f19e0 send_1213_to_5b7ffc_52cf50(1,
    // 0.5), camera_control_end_4f1bc0 (0, 0.5); draw_bars_52cec0 zeichnet oben und unten Balken der Höhe
    // Zustand · 64). Je update() läuft der Zustand in 0,5 s auf das Ziel.
    void set_letterbox(bool on) { letterbox_target_ = on ? 1.0f : 0.0f; }
    float letterbox() const { return letterbox_; }
    const TalkingHeadView& talking_head() const { return talking_head_; }
    // Ergänzung der Vorbereitung von Welle 8 (additiv, Umsetzung w8-hud): Quelle der Sonderbefehle je Einheit (Bits
    // special_bit); leer: keine. Debug "hud" zeigt die freien Sonderbefehle der aktuellen Einheit, Klickziel über den
    // Steuernamen des Knopfs (Befehl ui).
    void set_special_commands(SpecialCommandSource source) { special_source_ = std::move(source); }
    // Sonderbefehle, deren Bild ohne Freigabe dasteht (Luftschlag ohne Vorrat, L_4abbdd in 0x4ab6f0).
    void set_locked_special_commands(SpecialCommandSource source) { special_locked_source_ = std::move(source); }
    // Commands whose supply is used up: the button stays, but a press sends the event at once and without a target, so
    // that the system can answer (Medevac: voice 0x3d).
    void set_spent_special_commands(SpecialCommandSource source) { special_spent_source_ = std::move(source); }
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
    bool weapon_empty(int k) const { return k >= 0 && k < 2 && weapon_empty_[static_cast<size_t>(k)]; }

    // ---------------------------------------------------------------- je Tick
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

    // ---------------------------------------------------------------- Zeigermodus (für die Gesten)
    PendingCommand pending() const { return pending_; }
    void clear_pending();
    // Der Sonderbefehl, dessen Ziel der nächste Linksklick gibt (nur bei pending() == Special).
    SpecialCommand pending_special() const { return pending_special_; }
    // Klick auf das Ziel des gewählten Sonderbefehls (Aufgabe 6): GameEvent SpecialCommand mit unit = aktuelle Einheit,
    // other = Ziel (kNoUnit ohne), pos = Punkt, a = Befehl, b = 1, danach ist der Zeigermodus beendet. false: kein
    // Modus oder das Ziel passt nicht (special_aim), der Modus bleibt. target: Einheit unter dem Zeiger (kNoUnit ohne),
    // ground: Bodenpunkt unter dem Zeiger.
    bool give_special_target(game::units::UnitId target, const std::optional<vec3>& ground, HudContext& ctx);
    // The next click names a fallen soldier (Medevac) instead of a living unit.
    bool wants_fallen() const {
        return pending_ == PendingCommand::Special && pending_special_ == SpecialCommand::Medevac;
    }
    // Formationsvorlage für Move (0..7, -1 ohne).
    int formation() const { return formation_; }
    // Befehl über die Gesten (Klick auf die Karte): an den CommandSink, merkt sich den letzten Befehl für Debug.
    void issue(const mission::Command& cmd, HudContext& ctx, std::string_view how);

    // ---------------------------------------------------------------- Zeichnen
    void draw(Canvas& screen, const TextRenderer& text) const;

    // ---------------------------------------------------------------- Abfragen, Debug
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
    void on_widget(const WidgetEvent& e);
    void press(int id, HudContext& ctx);
    void press_command(int bit, HudContext& ctx);
    void set_behaviour(int level, HudContext& ctx);
    void select_slot(int slot, bool add, HudContext& ctx);
    void select_group(int group, HudContext& ctx);
    void select_squad(int squad, bool add, HudContext& ctx);
    void store_squad(int squad, HudContext& ctx);
    void set_formation(int index, std::string_view how, HudContext& ctx);
    // w8-hud: Sonderbefehle, HudState, Zieltext, Munition.
    bool press_special_std(int bit, HudContext& ctx);  // command_11..13 mit Bit der Quelle; false: kein Sonderbefehl
    void press_special(int slot, HudContext& ctx);     // command_(14 + slot)
    void push_special(SpecialCommand c, HudContext& ctx) const;  // SpecialCommand of the current unit, no target
    void push_hud_state(uint32_t bits, HudContext& ctx);
    void update_specials(const game::units::UnitList& list, const game::units::Unit* cur);
    void update_ammo(const game::units::Unit* cur);
    void draw_unit_info_extras(Canvas& canvas) const;
    // Rechteck eines Widgets in der HUD-Fläche (zum Zeichnen).
    RectF hud_rect(const Widget& w) const { return scale_.to_hud(w.screen_rect()); }
    void draw_widgets(Canvas& canvas, const Widget& parent) const;
    // Typsymbol aus UnitTypeIcons zum Typnamen, nullptr ohne.
    const FrameBox* type_icon(std::string_view type_name) const;
    void selection_changed(HudContext& ctx);
    void apply_visibility();
    bool button_usable(int id) const;
    const FrameBox* box(int frame, int id) const;
    void draw_box(Canvas& canvas, const FrameBox& b, float x, float y, Argb colour) const;
    void draw_box_in(Canvas& canvas, const FrameBox& b, const RectF& dst, Argb colour) const;

    UiRoot ui_;
    bool built_ = false;
    int width_ = 0, height_ = 0;
    // w10-hud: Maßstab und Lage aller Widgets in der HUD-Fläche (relativ zum Elter, wie gebaut).
    bool integer_scale_ = true;
    float max_scale_ = 0.0f;
    HudScale scale_;
    ScopePainter scope_painter_;
    std::vector<std::pair<Widget*, RectF>> design_rects_;
    StrikeSlots strike_slots_;
    std::array<const FrameBox*, kSlotCount> slot_type_icon_{};
    const FrameBox* current_type_icon_ = nullptr;
    TextureId greyout_tex_ = kNoTexture;  // sprites/effects/greyout.ppm über Gefallenen
    Panel strike_, command_, info_, formation_panel_widget_;
    FrameWidget* strike_end_ = nullptr;   // StrikeTeamEnd (Formationsleiste zu)
    FrameWidget* strike_end2_ = nullptr;  // StrikeTeamEnd2 (Formationsleiste offen)
    // Boxen aller Rahmen der Liste (Reihenfolge der Liste des Originals, umgekehrt zur Datei), Größe aus D=.
    std::array<std::vector<FrameBox>, kHudFrameCount> frame_boxes_;
    std::array<float, kHudFrameCount> frame_w_{}, frame_h_{};
    std::vector<FrameBox> talking_head_boxes_;  // TalkingHeadPanel (Listenreihenfolge)
    float talking_head_w_ = 0;
    // Ergänzung w7-hud-ton: Symbole aus common/common.b2d, Gesichter, Sprechkopf, Kinobalken.
    std::vector<FrameBox> talking_head_icons_;                  // TalkingHeadIcons, Box-Kennung = Kopf
    std::vector<FrameBox> rank_icons_;                          // RankIcons, Box-Kennung = Rang
    std::vector<std::pair<std::string, FrameBox>> type_icons_;  // UnitTypeIcons: Bildname (Typname) und Box mit Textur
    TextureLookup textures_;
    TalkingHeadSource talking_head_source_;
    SlotPortraitSource slot_portraits_;
    TalkingHeadView talking_head_;     // Stand nach dem letzten update
    std::string talking_head_text_;    // Locale-Text von caption_line
    int talking_head_number_ = -1;     // Dialog-Nummer (MissionStatus::dialogue_number)
    uint64_t talking_head_ticks_ = 0;  // Ticks seit Beginn des laufenden Dialogs
    std::array<SlotPortrait, kSlotCount> slot_portrait_{};
    std::array<TextureId, kSlotCount> slot_face_tex_{};
    SlotPortrait current_portrait_;
    TextureId current_face_tex_ = kNoTexture;
    float current_health_ = 0.0f, current_max_health_ = 0.0f;  // aktuelle Einheit, für den Lebensring
    std::array<const FrameBox*, 2> current_weapon_icons_{};
    float letterbox_ = 0.0f, letterbox_target_ = 0.0f;
    const FrameBox* head_icon(int head) const;
    const FrameBox* rank_icon(int rank) const;
    TextureId face_texture(int face, bool lit);
    void update_talking_head(const mission::MissionStatus& status);
    void draw_portraits(Canvas& canvas) const;
    void draw_talking_head(Canvas& canvas, const TextRenderer& text) const;
    mission::EndView end_view_;  // Endsequenz (ENDGAME, ui/ingame/end_view.h); mit hud_hidden zeichnet draw nur sie
    std::array<Button*, kHudButtonCount> buttons_{};
    SpecialCommandSource special_source_;  // Vorbereitung Welle 8 (w8-hud)
    SpecialCommandSource special_locked_source_;
    SpecialCommandSource special_spent_source_;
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
    int active_weapon_ = -1;
    bool has_weapon_ = false;
    std::array<bool, 2> weapon_empty_{};
    std::array<int32_t, 2> weapon_ammo_{-1, -1}, weapon_max_{-1, -1};

    // Stand
    std::array<game::units::UnitId, kSlotCount> slots_{};  // wählbare Mitglieder (strike_slots_.present)
    std::array<float, kSlotCount> slot_health_{};
    std::array<bool, kSlotCount> selected_slots_{};
    std::vector<game::units::UnitId> selected_;  // alle gewählten Einheiten nach dem letzten update
    game::units::UnitId current_ = game::units::kNoUnit;
    uint32_t enabled_ = 0xffffffffu;
    uint32_t current_mask_ = 0;
    int current_level_ = 1;  // Verhaltensstufe der aktuellen Einheit (0x255), Grundzustand 1
    bool shown_ = true;
    bool formation_panel_ = false;
    int formation_ = -1;
    PendingCommand pending_ = PendingCommand::None;
    SpecialCommand pending_special_ = SpecialCommand::CallRetrieval;  // gültig bei pending_ == Special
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
