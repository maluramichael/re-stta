// Eingabe-Task Klasse 2: Zeigerverwalter und Verteiler der Eingabe (docs/engine/start-schleife.md 3.5.1, Marke
// "ROOT: Input task"; docs/engine/eingabe.md 3.4).
//
// Im Original trägt table_entry_02_479520 0x479520 die Klasse mit Handler fn_479580 0x479580, Flags 8 und 0x28c Byte
// Daten ein; die Wurzel legt sie beim Start an (0x4025f0). Rolle (Befund am Nachbau src/re/game/text_w24_6.cpp):
//   - Einziger Empfänger des Eingabedienstes: input_listener_add_533730(1, 3, self) bei der Anlage (Maske 3: Maus und
//     Tastatur). Jede Gerätenachricht 7 geht, solange die Eingabe frei ist (0x5b1cd4 = 1), weiter an den aktuellen
//     Empfänger 0x5b1c4c (Bildschirm des Front Ends oder st_UserInput im Einsatz, gesetzt mit Nachricht 0x15,
//     send_15_479fc0 0x479fc0). Gesperrt (set_input_locked_52cfe0 0x52cfe0 mit 0) bekommt niemand etwas.
//   - Cursorbereich: Bei jeder Mausnachricht setzt sie, wenn 0x5b1cd0 = 1, den Bereich der Maus auf 0, 0, Breite,
//     Höhe der Anzeige (Zweig L_479717, set_4_fields_2ac_533820).
//   - Zeigerverwalter: Zeigerbild (Nachricht 0x14, input_dispatch_14_479fe0 0x479fe0), Tooltip-Anker (0x16,
//     input_dispatch_16_47a150) und Tooltip-Text (0x17, input_dispatch_17_47a170), Zeigerbilder, Bildschirmknoten und
//     Tooltip-Rahmen laden (Anlage und Rundruf 0xe13: screen_nodes_create_479a40, load_cursor_sprites_47a190,
//     tooltip_boxes_load_47a2a0), Tooltip-Verzögerung im Zeitgeber je Bild (Nachricht 8, L_4797ca).
//
// Im Neubau (architektur.md 5): Bilder, Animation, Tooltip-Verzögerung und Zeichnen gehören ui::MouseCursor und
// input::HoverTimer, die Geräte und der Takt input::InputSampler. Der Task hält den Zustand, den das Original in
// seinen Globals 0x5b1c28 bis 0x5b1eb8 führt, und verteilt je Tick den InputFrame (deliver). Die Nachrichten 0x14 bis
// 0x17 sind typisierte Aufrufe; Msg kennt sie nicht (core/tasks.h ist eingefroren, Nummern nur als Kommentar).
// Was nur die Plattform kann, macht die Engine: Cursor des Systems verstecken (SetCursor(nullptr) am Ende von
// input_poll 0x533660), Geräte exklusiv und im Vordergrund (input_create_mouse 0x533180, input_create_keyboard
// 0x5332f0), Rohbewegung (platform::CursorMode::Captured im Einsatz).
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include "core/tasks.h"
#include "input/input_frame.h"

namespace restta::input {

// Klassennummer (start-schleife.md 3.5.1). Gleich game::kInputTaskClass (game/flow.h); input darf game nicht
// einbinden (Modulkarte), die Gleichheit prüft tests/input/test_input_task.cpp.
inline constexpr TaskClass kInputTaskClass = 2;
// Name im Kern (Logmarke der Wurzel "ROOT: Input task").
inline constexpr std::string_view kInputTaskName = "Input task";
// Zeigerbilder: input_dispatch_14_479fe0 sendet nur Werte unter 0x1f (31 Einträge der Tabelle 0x565e98).
inline constexpr int kCursorShapeCount = 0x1f;
// Tooltip-Text: Puffer 0x5b1cfc bis 0x5b1dfc (0x100 Byte mit Endnull).
inline constexpr size_t kTooltipMaxLength = 0xff;
// Zeichenebene des Zeigers nach der Anlage (swap_5b1eb0_resort_47a560(2): Eintrag 2 der Tabelle 0x560990).
inline constexpr int kCursorLayer = 2;

// Empfänger der Eingabe eines Ticks (Ersatz für den Empfänger 0x5b1c4c und Nachricht 7 je Gerät).
using InputReceiver = std::function<void(const InputFrame&)>;

// Rückrufe in die Oberfläche (ui::MouseCursor), verbunden von der Engine. Alle dürfen leer sein.
struct InputTaskHooks {
    // Anlage und Msg::GraphicsReload: Zeigerbilder und Tooltip-Rahmen laden (0x479a40, 0x47a190, 0x47a2a0).
    std::function<void()> reload_graphics;
    // Zeigerbild gewechselt (0x14): ui::MouseCursor::set_shape.
    std::function<void(int)> cursor_shape;
    // Tooltip-Text gesetzt oder gelöscht (0x17, leer = keiner): ui::MouseCursor::set_tooltip.
    std::function<void(std::string_view)> tooltip;
};

class InputTask final : public Task {
public:
    explicit InputTask(InputTaskHooks hooks = {});

    // Create (L_4795aa), Destroy (L_479661), GraphicsReload (0x479982). Andere Arten haben keine Wirkung.
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override;

    // Je Tick in Phase::Input mit dem InputFrame aus InputSampler::end_tick (Nachricht 7, Zweig L_4796e1). Gesperrt:
    // nichts, Rückgabe false. Sonst: Folgt der Cursorbereich der Anzeige, bekommt der Sampler den Bereich
    // 0, 0, display_w, display_h (wirkt ab dem nächsten Tick, im Original ab dem nächsten Lesen); dann geht der Frame
    // an den Empfänger. Rückgabe true, wenn ein Empfänger ihn bekommen hat.
    bool deliver(const InputFrame& in, InputSampler& sampler, int display_w, int display_h);

    // Empfänger tauschen (0x15, Zweig L_479930): Rückgabe der bisherige, damit ein Bildschirm ihn beim Schließen
    // zurücksetzen kann. Leer: keiner.
    InputReceiver set_receiver(InputReceiver receiver);
    bool has_receiver() const { return static_cast<bool>(receiver_); }

    // Eingabe frei (0x5b1cd4, swap_5b1cd4_47a540): Rückgabe der alte Wert. Löscht den Tooltip (call_47a170_47a510(0)).
    bool set_enabled(bool on);
    bool enabled() const { return enabled_; }
    // Cursorbereich folgt der Anzeige (0x5b1cd0, swap_5b1cd0_47a520): Rückgabe der alte Wert. Löscht den Tooltip.
    bool set_area_follows_display(bool on);
    bool area_follows_display() const { return area_follows_display_; }

    // Zeigerbild (0x14 über input_dispatch_14_479fe0, Zweig L_4798ab): Rückgabe das bisherige. Werte ab
    // kCursorShapeCount sendet das Original nicht: keine Änderung, Rückgabe 0 (auch negative Werte, Vergleich
    // vorzeichenlos "cmp ecx, 0x1f; jae").
    int set_cursor_shape(int shape);
    int cursor_shape() const { return cursor_shape_; }

    // Tooltip-Text (0x17, Zweig L_479944): kopiert den Text; leer löscht ihn (0x5b1dfc = 0).
    // ABWEICHUNG: höchstens kTooltipMaxLength Byte; das Original kopiert ohne Grenze in den 0x100-Byte-Puffer.
    void set_tooltip(std::string_view text);
    const std::string& tooltip() const { return tooltip_; }
    bool has_tooltip() const { return has_tooltip_; }

    // Zeichenebene des Zeigers (0x5b1eb0, swap_5b1eb0_resort_47a560): Rückgabe die bisherige.
    int set_cursor_layer(int layer);
    int cursor_layer() const { return cursor_layer_; }

    // Wie oft Zeigerbilder geladen wurden (Anlage und GraphicsReload).
    int graphics_loads() const { return graphics_loads_; }

private:
    void clear_tooltip();
    void reload_graphics();

    InputTaskHooks hooks_;
    InputReceiver receiver_;
    bool enabled_ = false;
    bool area_follows_display_ = false;
    int cursor_shape_ = 0;
    int cursor_layer_ = 0;
    std::string tooltip_;
    bool has_tooltip_ = false;
    int graphics_loads_ = 0;
};

// Trägt Klasse 2 beim Kern ein (Teil von tables_register_all_403110 im Original). Die Rückrufe gelten für jede
// angelegte Instanz.
void register_input_task_class(TaskKernel& kernel, InputTaskHooks hooks = {});

// Der Task hinter id, wenn er lebt und von Klasse 2 ist, sonst nullptr (Ersatz für das Global 0x5b1c28).
InputTask* find_input_task(TaskKernel& kernel, TaskId id);

}  // namespace restta::input
