// Gesten der Maus im Einsatz: Auswahl per Klick und Rahmen, Befehl per Klick, Umsehen mit der rechten Taste
// (docs/engine/eingabe.md 3.9, input_update_47ed40 0x47ed40; architektur.md 2: liegt in ui/ingame, weil die Gesten
// Einheiten und Befehle kennen; Paket w6-hud).
//
// Original (Nvidia-Stand, eingabe.md 3.9, gelesen am Nachbau text_47.cpp):
//   - point_hit_47f430: liegt der Zeiger über HUD oder Kartenansicht, gehört der Klick dem HUD.
//   - input_state_select_47e910: links ab beginnt das Ziehen (Startpunkt Bildschirm +0x120/+0x124), links los beendet
//     es. Rahmenfläche bis 16 (0x55c568) gilt als Klick (rect_click_apply_47f4d0: Auswahl, Angriff 0x264, Bewegung
//     0x266/0x283), größer als Rahmenauswahl (screen_rect_select_47fe40, bis 50 Einheiten, Strg ergänzt).
//   - input_flags_dispatch_47ec40: nur rechts gehalten dreht die Kamera (0x627 mit der Rohbewegung); beide Tasten
//     zoomen (0x626). Das macht input::MissionInput; die Geste meldet nur das Umsehen.
//   - C1M1A wartet in Ziel 2 auf das Umsehen mit der rechten Taste (c1m1a_get_rmb_event_4e8480, "Mouse look").
// Maßstab (seit w10-hud, ui/ingame/ui_scale.h): Zeiger und Weltabfragen bleiben in logischen Pixeln; die Schwelle
// zwischen Klick und Rahmen und die Strichbreite des Rahmens gelten in Punkten der HUD-Fläche, wachsen also mit.
// Umsetzung:
//   - Linksklick auf eine eigene Einheit wählt sie (Umschalt oder Strg fügen hinzu), auf einen Gegner mit Auswahl
//     greift an, auf den Boden mit Auswahl bewegt (wie rect_click_apply_47f4d0). Ist im HUD ein Befehl gewählt (Move,
//     Attack, Guard), gibt der nächste Linksklick diesen Befehl.
//   - Rahmen (Fläche über 16): eigene, wählbare Einheiten im Rahmen werden die Auswahl (Umschalt oder Strg ergänzen).
//   - Rechtsklick (ohne Bewegung): auf den Boden Move, auf einen Gegner Attack; mit gewähltem HUD-Befehl bricht er ihn
//     ab. ABWEICHUNG: Im Original gibt die linke Taste den Befehl; der Rechtsklick kommt aus dem Auftrag der Welle 6
//     (Gewohnheit heutiger Spiele), beide Wege gehen.
//   - Rechte Taste gehalten und bewegt: GameEvent CameraRotated, einmal je Ziehen; kein Befehl beim Loslassen.
//   - Jede Änderung der Auswahl meldet GameEvent SelectionChanged (a = Zahl der gewählten Einheiten).
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "input/input_frame.h"
#include "mission/commands.h"
#include "ui/canvas.h"
#include "ui/ingame/hud_commands.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace restta::ui::ingame {

class Hud;
struct HudContext;

// Weltabfragen unter dem Zeiger; umgesetzt von der Integration mit Kamera (world::CameraView) und Welt.
class WorldPicker {
public:
    virtual ~WorldPicker() = default;

protected:
    WorldPicker() = default;
    WorldPicker(const WorldPicker&) = default;
    WorldPicker& operator=(const WorldPicker&) = default;
    WorldPicker(WorldPicker&&) = default;
    WorldPicker& operator=(WorldPicker&&) = default;

public:
    // Einheit unter dem Bildschirmpunkt (logische Pixel), kNoUnit ohne (pick_under_cursor_47fc30, Reichweite 1000).
    virtual game::units::UnitId unit_at(int x, int y) const = 0;
    // Fallen soldier of the platoon under the point: the target of the medevac.
    virtual game::units::UnitId fallen_at(int x, int y) const {
        (void)x, (void)y;
        return game::units::kNoUnit;
    }
    // Einheiten, deren Bildschirmlage im Rechteck liegt (screen_rect_select_47fe40).
    virtual std::vector<game::units::UnitId> units_in_rect(const RectF& screen) const = 0;
    // Bodenpunkt unter dem Bildschirmpunkt (Strahl gegen das Terrain); leer ohne Treffer.
    virtual std::optional<vec3> ground_at(int x, int y) const = 0;
};

// Can the player select it with a click?
bool selectable(const game::units::Unit& u);

class MissionGestures {
public:
    static constexpr float kClickArea = 16.0f;  // 0x55c568: Rahmenfläche (HUD-Punkte) bis hier gilt als Klick
    static constexpr int kRotateThreshold = 3;  // Rohbewegung (Zählimpulse), ab der rechts gehalten als Umsehen gilt
    static constexpr int kMaxBoxUnits = 50;     // screen_rect_select_47fe40

    explicit MissionGestures(WorldPicker& picker) : picker_(picker) {}

    // HUD für Klicktest (Hud::over_hud), Zeigermodus und Formation; nullptr: ohne HUD.
    void set_hud(Hud* hud) { hud_ = hud; }
    // The setting AttackMove: while it says yes, Ctrl + click on the ground is an attack-move. Empty: never.
    void set_attack_move(std::function<bool()> enabled) { attack_move_ = std::move(enabled); }

    // Ein Tick (Phase Input, nach Hud::tick_input).
    void tick(const input::InputFrame& in, game::units::UnitList& list, mission::CommandSink& commands,
              game::EventQueue& events);
    // Ziehen abbrechen (Fokusverlust, neuer Einsatz).
    void reset();

    // Rahmen, solange links gezogen wird (Bildschirm, logische Pixel); leer sonst oder solange er ein Klick wäre.
    std::optional<RectF> drag_rect() const;
    // Rahmen als vier Linien (ein HUD-Punkt breit, ganze Pixel) in colour; ohne Textur.
    void draw(Canvas& canvas, Argb colour = 0xff00ff00) const;

    // Für Debug und Tests.
    bool rotating() const { return right_down_ && rotated_; }
    const std::string& last() const { return last_; }

private:
    // Punkt eines Klicks mit der Einheit darunter (kNoUnit und nullptr ohne).
    struct ClickTarget {
        int x = 0, y = 0;
        game::units::UnitId id = game::units::kNoUnit;
        const game::units::Unit* unit = nullptr;
    };
    // Text für last() bei Angriff und Bewegung.
    struct ClickWords {
        const char* attack;
        const char* move;
    };
    // Logische Pixel je HUD-Punkt, 1 ohne HUD.
    float scale() const;
    // Fläche zwischen Start und Zeiger in HUD-Punkten.
    float drag_area() const;
    bool over_hud(int x, int y) const;
    void left_button(const input::MouseFrame& m, bool add, HudContext& ctx);
    void right_button(const input::MouseFrame& m, HudContext& ctx);
    void middle_button(const input::MouseFrame& m, HudContext& ctx);
    void left_click(int x, int y, bool add, HudContext& ctx);
    void right_click(int x, int y, HudContext& ctx);
    // Befehl des HUD-Zeigermodus für den Klick, leer, wenn das Ziel nicht passt.
    std::optional<mission::Command> pending_command(PendingCommand pending, const ClickTarget& t) const;
    void special_click(const ClickTarget& t, HudContext& ctx);
    // Angriff auf einen Gegner unter dem Zeiger, sonst Bewegung zum Bodenpunkt (rect_click_apply_47f4d0).
    void attack_or_move(const ClickTarget& t, HudContext& ctx, const ClickWords& words);
    void box_select(const RectF& r, bool add, game::units::UnitList& list, game::EventQueue& events);
    void command(const mission::Command& cmd, HudContext& ctx, const char* how);

    WorldPicker& picker_;
    Hud* hud_ = nullptr;
    std::function<bool()> attack_move_;
    bool ctrl_ = false;  // Ctrl held in this tick
    bool left_down_ = false;
    int left_x0_ = 0, left_y0_ = 0, left_x_ = 0, left_y_ = 0;
    bool right_down_ = false;
    bool rotated_ = false;
    int right_moved_ = 0;
    std::string last_;
};

}  // namespace restta::ui::ingame
