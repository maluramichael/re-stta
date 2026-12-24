// Tastenbelegung im Einsatz als Tabelle (docs/engine/eingabe.md 3.8, Arbeitspaket E5).
//
// Das Original prüft die Tasten in st_user_input_47ca70 0x47ca70 als feste if-Kette, einmal je Bild. Hier steht
// dieselbe Kette als Tabelle (default_mission_bindings, Zeilen in Originalreihenfolge mit Sprungmarke L_xxxxxx als
// Beleg), ausgewertet von BindingEvaluator. Regeln wie im Original:
//   - Zeilen werden in Tabellenreihenfolge geprüft; eine Zeile trifft, wenn ihre Kante, ihre Modifikatoren und ihre
//     Bedingung erfüllt sind.
//   - Modifikatoren: verlangt wird nur, dass die genannten gehalten sind (Strg+Umschalt+A trifft die Strg-Zeile von
//     A). Den Vorrang regelt allein die Reihenfolge: bei Ziffern Alt vor Strg (L_47d372), bei R Strg vor Alt
//     (L_47d257), sonst Strg vor ohne.
//   - stop_after beendet die Auswertung nach einem Treffer (ret im Original). Ab Block "Befehle" (A, L_47ce84) hat
//     jede Taste eine solche Zeile, darum wirkt dort höchstens ein Befehl je Takt.
//   - Torzeilen (Trigger::Always, ohne Taste, Action::None, stop_after) beenden die Auswertung, sobald ihre Bedingung
//     gilt (Rücksprünge nach L_47da73 bei Bit 0x200 und bei den Sondermodi).
// Die Nachrichtennummern des Originals stehen nur als Kommentar an den Aktionen (architektur.md 5 und 12). Was eine
// Aktion im Spiel bewirkt, entscheidet der Empfänger (HUD, Mission, Kamera); die Belegung meldet nur, was ausgelöst
// ist.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

#include "input/input_frame.h"

namespace restta::input {

enum class Trigger : uint8_t {
    Released,  // "los": table_284_not_280_5334a0 0x5334a0
    Pressed,   // "ab": table_280_not_284_5334d0 0x5334d0
    Held,      // "hält": table280_bit7_533480 0x533480
    Always,    // jeden Takt, ohne Taste
};

// Zustandsbedingung einer Zeile, ausgewertet gegen BindingContext.
enum class Guard : uint8_t {
    None,
    DebugToggleAllowed,  // Schalter "/": BindingContext::debug_toggle_allowed
    EscOnly,             // st[0] Bit 0x200 (L_47cb15)
    CommandIs1e,         // Kommando st+0x68 gleich 0x1e (L_47cb4e)
    SpecialMode,         // Zustand st+0x50 gleich 0xf oder 0x10 (L_47cc42)
    DebugObject,         // Objekt aus Nachricht 0x122 an die Welt vorhanden (L_47d9c0)
    DebugCamera,         // dazu st[0] Bit 0x2 (Schalter "/" an)
};

// Ausgelöste Aktion. Kommentar: Originalnachricht oder -aufruf und Ziel (Ziele: Mission 0x5b7e88, Kamera 0x5b7ecc,
// HUD 0x5b7f08, Welt 0x5b7ec4, eingabe.md 3.8). Namen mit Nummer, wo die Bedeutung offen ist (eingabe.md 7 Frage 1).
enum class Action : uint16_t {
    None,                   // nur Torzeilen
    DebugCameraToggle,      // "/": st[0] Bit 0x2 umschalten; an: 0x124 an Welt, Ergebnis als 0x63b an Kamera; aus:
                            // 0x11b (send_11b_49adc0). Entwicklerfunktion vermutet
    SkipSequence,           // 0x934 an Mission (Sequenz überspringen, Empfänger 0x4ecc50 Endsequenz)
    CancelCommand,          // "Cancel command": state_reset_47ca20, obj_5b7f08_clear1d14
    GameMenu,               // 0x925 an Mission (Spielmenü vermutet)
    KeypadMinusHeld,        // st[0] Bit 0x80 = a (Ziffernblock - gehalten, für die Sondermodi in 0x47dfe0)
    KeypadPlusHeld,         // st[0] Bit 0x100 = a (Ziffernblock + gehalten)
    HudMessage715,          // 0x715 an HUD (send_715_4a7210), Tab
    CameraCenterGroup,      // 0x62c an Kamera
    CameraDynamicDistance,  // 0x62d an Kamera
    CameraZoomOut,          // 0x62e an Kamera
    CameraZoomIn,           // 0x62f an Kamera
    CameraShift,            // 0x630(a = Umschalt gehalten) an Kamera, jeden Takt
    CameraPreset,           // 0x631(a = 1..9) an Kamera
    HudCommand,             // 0x727(a, b) an HUD: a = 1 Schaltfläche drücken, 0 direkt ausführen; b = Befehlsbit
    UiSound,                // Klang a (sound_play_slot_plain_4f4870(a, 0))
    HudMessage72c,          // 0x72c(a) an HUD (send_72c_4adda0)
    HudMessage73e,          // 0x73e an HUD (dispatch_73e_4ae2c0)
    SquadSelect,            // 0x71a(a = n, b = Umschalt) an HUD (Trupp wählen vermutet)
    SquadAssign,            // 0x71b(a = n, 0) an HUD (mit Strg, Trupp zuweisen vermutet)
    SquadAlt,               // 0x71c(a = n, 0) an HUD (mit Alt)
    HudSlot,                // 0x731(a = 0..7, 0) an HUD (F1 bis F8)
    HudMessage725,          // 0x725 an HUD (Gravis)
    Formation,              // 0x728(a = 0..3, 0) an HUD (V, C, X, Z)
    TacMapCycle,            // F10: Taktische Karte weiterschalten (L_47d85a); Bedingungen input_dispatch_1718_530d00
                            // und st+0x5c Bit 0x40, Zustandswechsel und Klang 0x3b beim Empfänger
    HudMessage732,          // 0x732(1, 1) an HUD (F9)
    HudMessage734,          // 0x734(1, 0) an HUD (F11)
    NameEasterEgg,          // name_easter_egg_47c840 (Strg+Einfg)
    DebugOffsetReset,       // Objekt aus 0x122: +0x84 und +0x88 auf 0 (jeden Takt, L_47d9c0)
    DebugOffset,            // Objekt aus 0x122: +0x84 += a, +0x88 += b (Pfeiltasten, 1.0 aus 0x55c30c)
};

// Werte, die erst beim Auswerten feststehen.
enum class Dynamic : uint8_t {
    None,
    AShift,           // a = Umschalt gehalten (0x630)
    BShift,           // b = Umschalt gehalten (0x71a)
    AKeyDown,         // a = Taste gehalten (Ziffernblock -/+ Bits, siehe default_mission_bindings)
    EscCancelOrMenu,  // Aktion = CancelCommand, wenn esc_cancels_command(Kommando), sonst GameMenu (L_47cb7b)
};

struct Binding {
    Key key = Key::Unknown;  // Unknown bei Trigger::Always
    Trigger trigger = Trigger::Released;
    uint8_t mods = 0;  // verlangte Modifikatoren (ModCtrl, ModAlt), 0 = gleich welche
    Guard guard = Guard::None;
    Action action = Action::None;
    int16_t a = 0, b = 0;
    Dynamic dynamic = Dynamic::None;
    bool stop_after = false;  // Treffer beendet die Auswertung
};

// Zustand von st_UserInput, den die Belegung liest (vom Einsatz bereitgestellt). Die Auswertung arbeitet auf einer
// Kopie und führt sie wie das Original nach: CancelCommand setzt Kommando und Zustand auf 0 (state_reset_47ca20
// 0x47ca20), DebugCameraToggle schaltet debug_camera um. Den echten Zustand ändert der Empfänger der Aktion.
struct BindingContext {
    int command = 0;                    // Kommando st+0x68 (0 = keins)
    int special_mode = 0;               // Zustand st+0x50 (0xf, 0x10: Sondermodi, eingabe.md 3.9)
    bool esc_only = false;              // st[0] Bit 0x200
    bool debug_toggle_allowed = false;  // Tabelle 0x58cd38[4] == 1 (table_58cd38_get4) oder st[0] Bit 0x40 aus
    bool debug_object = false;          // Nachricht 0x122 an die Welt (send_122_49ab00) liefert ein Objekt
    bool debug_camera = false;          // st[0] Bit 0x2
};

struct ActionEvent {
    Action action = Action::None;
    int a = 0, b = 0;                  // mit eingesetzten Dynamic-Werten
    const Binding* binding = nullptr;  // auslösende Zeile
};

using ActionSink = std::function<void(const ActionEvent&)>;

// Standardbelegung exakt wie st_user_input_47ca70, in derselben Reihenfolge (eingabe.md 3.8).
std::span<const Binding> default_mission_bindings();

// Bytetabelle 0x47da84 (32 Einträge, Index = Kommando - 2): 0 = Esc bricht das Kommando ab, 1 = Esc öffnet das
// Spielmenü. Exe-Tabelle (architektur.md 15), Datentest in tests/input/test_bindings.cpp.
const std::array<uint8_t, 32>& esc_command_table();
// Esc bei Kommando command: true = "Cancel command", false = 0x925. Kommandos außerhalb 2..33 (vorzeichenloser
// Vergleich Kommando - 2 > 0x1f, L_47cb7b) öffnen das Menü.
bool esc_cancels_command(int command);

class BindingEvaluator {
public:
    // Ruft sink für jede ausgelöste Aktion in Tabellenreihenfolge; beachtet stop_after.
    static void evaluate(const InputFrame& in, const BindingContext& start, std::span<const Binding> table,
                         const ActionSink& sink);
    // Dasselbe als Liste.
    static std::vector<ActionEvent> evaluate(const InputFrame& in, const BindingContext& ctx,
                                             std::span<const Binding> table);
};

}  // namespace restta::input
