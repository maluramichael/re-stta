// Eingabe im Einsatz: je Tick aus dem InputFrame die Kamerasteuerung und die Aktionen der Belegung
// (docs/engine/eingabe.md 3.7 bis 3.10, Arbeitspaket E7; architektur.md 3, Phase::Input).
//
// Ersatz für st_UserInput (Tabelleneintrag 0xd1, Nachrichtenfunktion entry_d1_message_480d40 0x480d40, Daten 0x140
// Byte). Das Original bekommt die Geräte einzeln als Nachricht 7 vom Eingabedienst (input_poll 0x533660, über den
// Zeigerverwalter Klasse 2, input/input_task.h), in der Reihenfolge der Geräteliste: erst die Maus (Gerät 0,
// input_update_47ed40 0x47ed40), dann die Tastatur (Gerät 1, st_user_input_47ca70 0x47ca70). MissionInput::tick macht
// dasselbe in einem Aufruf je Tick und schreibt danach die Kamera fort (CameraControl::tick):
//
//   1. Maus (input_update_47ed40):
//      a. Sondermodus st+0x50 = 0xf oder 0x10 (state_input_messages_47dfe0 liefert dann 1): Ende des Mausteils, auch
//         ohne Rad. Was diese Modi senden (0x252, 0x254, 0x257, 0x258, 0x275 an die Welt), kommt mit den Modi selbst.
//      b. Treffer auf HUD und Kartenansicht, Auswahl, Zeigermodus (0x47f430, 0x47dce0, 0x47e910, 0x47e0f0): gehören HUD
//         und Mission (später), hier nicht.
//      c. Maustasten (input_flags_dispatch_47ec40): links und rechts gehalten, keine Umschalttaste (DIK 0x2a, 0x36)
//         und st+0x5c Bit 0 aus: CameraControl::drag_zoom(dy) (0x626); nur rechts: drag_rotate(dx, dy) (0x627); nur
//         links: Auswahlrahmen (size_state_47f010, später).
//      d. Bildrand (Block ab L_47ee1f): siehe on_screen_edge.
//      e. Rad (send_626_by_sign_47ece0): CameraControl::wheel.
//   2. Tastatur (st_user_input_47ca70): BindingEvaluator über default_mission_bindings(). Kamera-Aktionen gehen an
//      CameraControl, alle übrigen an den ActionSink, in Tabellenreihenfolge.
//   3. CameraControl::tick(dt, world): Fortschreiben über CameraWorld::follow (0x615, camera_update_47bfa0).
//
// Bit 0x200 (nur Esc) hält den Mausteil nicht an, nur die Tastatur (Torzeile der Belegung); die Sondermodi beenden
// beide Teile. Die Kamera schreibt tick in jedem Fall fort.
#pragma once

#include <cstdint>

#include "input/bindings.h"
#include "input/camera_control.h"
#include "input/input_frame.h"

namespace restta::input {

// Schalter st[0] von st_UserInput. Anlage: 0x40 (entry_d1_message_480d40 Zweig L_480d68, "mov [esi], 0x40").
enum UserInputFlag : uint32_t {
    // Bildrandschwenk erlaubt (input_update_47ed40: "test byte [esi], 1"). Kein Setzer gefunden: die Anlage schreibt
    // 0x40; st_user_input_47ca70 schreibt st[0] nur mit 0x2 (umschalten), 0x80 und 0x100; von den 15 Funktionen mit
    // 27 Aufrufstellen von global_5b7ed0_get 0x4f0040 (Zeiger auf st_UserInput) schreibt nur
    // set_flags_clear_unit_bits_4ed860 st[0] (Bit 0x200), geprüft je Aufruf das folgende Stück des Nachbaus.
    // Vermutet: Im Nvidia-Stand schwenkt der Bildrand nie. Vorgabe darum aus wie im Original.
    UserEdgePan = 0x1,
    UserDebugCamera = 0x2,   // Schalter "/" (Entwicklerkamera vermutet), BindingContext::debug_camera
    UserFlag40 = 0x40,       // aus: "/" immer erlaubt (BindingContext::debug_toggle_allowed); Bedeutung offen
    UserKeypadMinus = 0x80,  // Ziffernblock - gehalten (für die Sondermodi in 0x47dfe0)
    UserKeypadPlus = 0x100,  // Ziffernblock + gehalten
    UserEscOnly = 0x200,     // nur Esc (0x934 an die Mission); gesetzt von set_flags_clear_unit_bits_4ed860
};

// Zustand von st_UserInput, soweit die Eingabe ihn liest. Was HUD und Mission ändern (Kommando, Sondermodus,
// Zieh-Bits, Bit 0x200), setzen sie hier direkt; MissionInput führt selbst nur nach, was st_user_input_47ca70 am
// eigenen Zustand ändert (Bits 0x2, 0x80, 0x100 und "Cancel command").
struct UserInputState {
    uint32_t flags = UserFlag40;  // st[0]
    int command = 0;              // Kommando st+0x68 (0 = keins)
    int special_mode = 0;         // Zustand st+0x50 (0xf, 0x10: Sondermodi)
    // Zieh-Bits st+0x5c (Anlage 0x80). Bit 0: Formation wird gezogen (0x480d40 L_4810da), sperrt den Zoom mit beiden
    // Tasten (input_flags_dispatch_47ec40). Gesetzt und gelöscht von der Auswahl (später).
    uint32_t mouse_flags = 0x80;
    bool debug_table = false;        // Tabelle 0x58cd38[4] == 1 (table_58cd38_get4 0x52b950)
    bool debug_object = false;       // Nachricht 0x122 an die Welt liefert ein Objekt (send_122_49ab00)
    int cursor_x = 0, cursor_y = 0;  // st+0x48, st+0x4c: Cursor vor dem Mausteil (0x480d40 L_480f0a)

    // Sicht der Belegung auf diesen Zustand.
    BindingContext binding_context() const;
};

// Bildrand (input_update_47ed40 ab L_47ee1f, Befund am Nachbau src/re/game/text_47.cpp): der Cursor liegt auf der
// äußersten Zeile oder Spalte der Anzeige, y <= 0, y >= Höhe - 1, x <= 0 oder x >= Breite - 1 (Randbreite 1 Pixel;
// Größe aus display_get 0x402450 +0x10/+0x14, Vergleich als float gegen 0.0 0x55c324 und 1.0 0x55c30c). Breite und
// Höhe sind die logische Größe der Anzeige, x, y der Spielcursor in derselben Fläche.
bool on_screen_edge(int x, int y, int logical_w, int logical_h);

// Eingabe eines Ticks. logical_w, logical_h: logische Größe der Anzeige (Cursorbereich im Einsatz, wie die
// Cursor-Wurzel ihn bei jeder Mausnachricht setzt, fn_479580 L_479717).
struct MissionTick {
    const InputFrame& in;
    double dt = 0;
    int logical_w = 0, logical_h = 0;
};

class MissionInput {
public:
    MissionInput() = default;

    // Ein Tick: Maus, Tastatur, dann CameraControl::tick(dt, world).
    void tick(const MissionTick& t, CameraControl& camera, CameraWorld& world, const ActionSink& sink);

    // Einzelschritte von tick (für Tests und für Aufrufer, die zwischen den Geräten etwas tun).
    void tick_mouse(const MissionTick& t, CameraControl& camera);
    void tick_keys(const InputFrame& in, CameraControl& camera, CameraWorld& world, const ActionSink& sink);

    UserInputState& state() { return state_; }
    const UserInputState& state() const { return state_; }
    // Bildrandschwenk erlauben (st[0] Bit 0, Setzer im Original offen, siehe UserEdgePan).
    void set_edge_pan(bool on);
    bool edge_pan() const { return (state_.flags & UserEdgePan) != 0; }
    // Neuer Einsatz: Zustand wie bei der Anlage (0x480d40 L_480d68).
    void reset() { state_ = UserInputState{}; }

private:
    void apply(const ActionEvent& e, CameraControl& camera, CameraWorld& world, const ActionSink& sink);

    UserInputState state_;
    BindingEvaluator bindings_;
};

}  // namespace restta::input
