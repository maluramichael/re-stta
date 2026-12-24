// Gerätezustand je Logiktakt (docs/engine/eingabe.md 3.2 bis 3.4, 4.1, 4.3; architektur.md 3).
//
// InputSampler sammelt alle Plattform-Ereignisse zwischen zwei Takten und bildet je Takt genau eine Momentaufnahme
// InputFrame. Das Original liest einmal je Bild einen 256-Byte-Zustand (input_read_devices 0x532e30) und bildet
// Kanten aus dem Vergleich zweier Momentaufnahmen (table_280_not_284_5334d0 0x5334d0, table_284_not_280_5334a0
// 0x5334a0); Drücken und Loslassen innerhalb eines Bildes gehen dort verloren.
// ABWEICHUNG: Kanten werden aus den Ereignissen gesammelt, ein Tipper innerhalb eines Takts ergibt beide Kanten
// (pressed und released, down = false). Grund: fester 30-Hz-Takt statt Bildrate, ohne das gingen schnelle Tipper
// verloren (eingabe.md 4.1).
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "input/keyboard_layout.h"
#include "platform/platform.h"

namespace restta::input {

using platform::Key;

enum Mod : uint8_t { ModShift = 1, ModCtrl = 2, ModAlt = 4 };

struct Point {
    int x = 0, y = 0;
};

// Rechteck in ganzen Pixeln. Als Cursorbereich wie die Felder +0x2ac bis +0x2b8 der Maus (min x, min y, Breite,
// Höhe; Front End 0, 0, 640, 480, docs/eingabe.md).
struct Rect {
    int x = 0, y = 0, w = 640, h = 480;
};

struct MouseFrame {
    int x = 0, y = 0;      // Spielcursor, immer in [area.x, area.x + area.w - 1] bzw. y (wie +0x28c, +0x290)
    int dx = 0, dy = 0;    // Rohbewegung seit dem letzten Takt in Zählimpulsen (wie +0x294, +0x298), aus MouseDelta
    int wheel = 0;         // Rasten seit dem letzten Takt, positiv vom Benutzer weg (Vorzeichen wie +0x29c)
    uint8_t buttons = 0;   // platform::MouseButton-Bits, gehalten (wie +0x27c)
    uint8_t pressed = 0;   // im Takt gedrückt (wie +0x280)
    uint8_t released = 0;  // im Takt losgelassen (wie +0x284)
};

// Alle Werte eines Takts als offene Daten (seit der Vorbereitung von Welle 9, Entscheidung 13.43): Aufzeichnung und
// Wiederholung der Eingabe (app/replay.h) schreiben und lesen einen Takt ohne Zugriff auf die privaten Felder.
struct InputFrameData {
    std::array<bool, 256> down{}, pressed{}, released{};
    uint8_t mods = 0;
    MouseFrame mouse;
    std::vector<Key> presses;
    std::string text;
    double dt = 0;
    Rect area;
    bool yz_swapped = false;
    bool focus_lost = false;
    bool focused = true;
};

class InputFrame {
public:
    InputFrameData data() const {
        return InputFrameData{down_, pressed_, released_, mods_,       mouse_,      presses_,
                              text_, dt_,      area_,     yz_swapped_, focus_lost_, focused_};
    }
    static InputFrame from_data(const InputFrameData& d) {
        InputFrame f;
        f.down_ = d.down;
        f.pressed_ = d.pressed;
        f.released_ = d.released;
        f.mods_ = d.mods;
        f.mouse_ = d.mouse;
        f.presses_ = d.presses;
        f.text_ = d.text;
        f.dt_ = d.dt;
        f.area_ = d.area;
        f.yz_swapped_ = d.yz_swapped;
        f.focus_lost_ = d.focus_lost;
        f.focused_ = d.focused;
        return f;
    }

    bool down(Key k) const { return down_[key_index(k)]; }          // wie table280_bit7_533480
    bool pressed(Key k) const { return pressed_[key_index(k)]; }    // wie table_280_not_284_5334d0
    bool released(Key k) const { return released_[key_index(k)]; }  // wie table_284_not_280_5334a0
    bool shift() const { return (mods_ & ModShift) != 0; }          // shift_down_533860: 0x2a oder 0x36
    bool ctrl() const { return (mods_ & ModCtrl) != 0; }            // ctrl_down_533890: 0x1d oder 0x9d
    bool alt() const { return (mods_ & ModAlt) != 0; }              // alt_down_5338d0: 0x38 oder 0xb8
    uint8_t mods() const { return mods_; }
    const MouseFrame& mouse() const { return mouse_; }
    // Tastendrücke dieses Takts in der Reihenfolge des Eintreffens (nach dem Y/Z-Tausch), auch mehrfach dieselbe
    // Taste. Nur echte Drücke aus Ereignissen; Kanten aus dem Umschalten des Y/Z-Tauschs stehen nur in pressed().
    const std::vector<Key>& presses() const { return presses_; }
    // Texteingabe dieses Takts aus platform::EventType::Text, auf cp1252 abgebildet; Zeichen, die es dort nicht
    // gibt, sind verworfen (architektur.md 7).
    const std::string& text() const { return text_; }
    double dt() const { return dt_; }  // Taktlänge in Sekunden
    const Rect& area() const { return area_; }
    // true, wenn Y und Z in diesem Takt vertauscht sind (Deutsch und Tausch an, wie 0x401a90).
    bool yz_swapped() const { return yz_swapped_; }
    // true, wenn seit dem letzten Takt der Fokus verloren ging. Alle Tasten sind dann ohne Loslass-Kante los;
    // Verbraucher, die Zustand an Loslass-Kanten hängen, setzen ihn hier zurück.
    bool focus_lost() const { return focus_lost_; }
    bool focused() const { return focused_; }

private:
    friend class InputSampler;
    std::array<bool, 256> down_{}, pressed_{}, released_{};
    uint8_t mods_ = 0;
    MouseFrame mouse_;
    std::vector<Key> presses_;
    std::string text_;
    double dt_ = 0;
    Rect area_;
    bool yz_swapped_ = false;
    bool focus_lost_ = false;
    bool focused_ = true;
};

class InputSampler {
public:
    InputSampler();

    // Sprache und Y/Z-Tausch: getauscht wird nur bei Deutsch und eingeschaltetem Tausch, wie der Rückruf
    // input_swap_keys_2c_15_401a90 (+0x488 der Tastatur, prüft selbst die Sprache) und sein Schalter
    // field488_set_from_flag_401ad0 0x401ad0. Vorgabe: aus. Der Tausch wirkt auf die Ausgabe je Takt, nicht auf den
    // gespeicherten Zustand; Umschalten bei gehaltener Taste ergibt Kanten wie im Original (Puffervergleich).
    void set_layout(Layout layout) { layout_ = layout; }
    Layout layout() const { return layout_; }
    void set_yz_swap(bool on) { yz_swap_ = on; }
    bool yz_swap() const { return yz_swap_; }

    // Cursorbereich wie set_4_fields_2ac_533820 0x533820. Breite oder Höhe unter 1 gilt als 1.
    void set_cursor_area(const Rect& area);
    const Rect& cursor_area() const { return area_; }

    // Fensterinhalt und, falls das Spielbild mit Rand gezeigt wird, dessen Rechteck im Fenster (Briefkasten).
    // Ohne Briefkasten füllt das Spielbild den ganzen Fensterinhalt. Resized setzt die Fenstergröße, ein
    // gesetzter Briefkasten bleibt, bis set_view ihn neu setzt.
    void set_view(int client_w, int client_h, const Rect* letterbox = nullptr);

    // Cursorquelle. Aus (Vorgabe): der Spielcursor folgt dem Systemcursor, abgebildet mit window_to_game (wie der
    // Mausfix des Nachbaus, src/re/game/cursor.h). An: der Spielcursor bewegt sich um MouseDelta mal scale und
    // wird auf den Bereich geklemmt, wie das Original (0x532e30: alter Cursor plus Rohbewegung, geklemmt).
    void set_relative_cursor(bool on, double scale = 1.0);
    // Setzt den Spielcursor (z.B. beim Wechsel der Cursorquelle); wird auf den Bereich geklemmt. Wirkt nur im
    // relativen Modus dauerhaft, im absoluten überschreibt der nächste end_tick ihn aus dem Systemcursor.
    void set_cursor(int x, int y);

    // Ein Ereignis der Plattform. Key::Unknown wird ignoriert, ebenso KeyDown mit repeat (Wiederholung macht
    // TextEdit selbst) und Loslassen einer Taste, die nicht gedrückt ist.
    void on_event(const platform::Event& e);

    // Momentaufnahme des Takts mit allen Kanten seit dem letzten Aufruf; setzt die Sammelwerte zurück.
    InputFrame end_tick(double dt);

    // Wie table280_284_clear_533500 0x533500 für alle 256 Codes (Anlegen eines Textfelds, entry_c4_message_407060
    // Schleife L_40714f): verwirft gesammelte Kanten und Text. Gehaltene Tasten außer Umschalt, Strg und Alt gelten
    // als los, bis sie losgelassen und neu gedrückt werden; ihr Loslassen ergibt keine Kante.
    // ABWEICHUNG: Im Original zeigt der Puffervergleich eine weiter gehaltene Taste im nächsten Bild wieder als neu
    // gedrückt (0x532e30 liest den vollen Zustand in den gelöschten Puffer), ein gehaltenes Enter bestätigte das
    // neue Feld sofort. Hier bleibt sie stumm, wie es der Zweck des Löschens verlangt. Umschalt, Strg und Alt
    // bleiben gehalten, damit Großschreibung beim Öffnen des Felds stimmt.
    void clear_keys();

private:
    bool swap_active() const { return layout_ == Layout::German && yz_swap_; }
    void remember_yz();
    void clamp_cursor();
    void on_key_down(const platform::Event& e);
    void on_key_up(const platform::Event& e);
    void on_mouse_button(const platform::Event& e);
    void on_focus_lost();

    Layout layout_ = Layout::English;
    bool yz_swap_ = false;
    Rect area_;
    int client_w_ = 640, client_h_ = 480;
    bool has_letterbox_ = false;
    Rect letterbox_;
    bool relative_ = false;
    double scale_ = 1.0;

    // Gespeicherter Zustand in Positionscodes ohne Tausch; muted_ = nach clear_keys stumm bis zum Loslassen.
    std::array<bool, 256> down_{}, pressed_{}, released_{}, muted_{};
    // Ausgabe des letzten Takts für Y und Z und ob dort getauscht war, für die Kanten beim Umschalten des Tauschs.
    bool last_out_y_ = false, last_out_z_ = false, last_swapped_ = false;
    std::vector<Key> presses_;
    std::string text_;
    uint8_t buttons_ = 0, button_pressed_ = 0, button_released_ = 0;
    int window_x_ = 0, window_y_ = 0;     // letzte Fensterposition des Systemcursors
    double cursor_x_ = 0, cursor_y_ = 0;  // Spielcursor im relativen Modus (mit Nachkommastellen bei scale != 1)
    int dx_ = 0, dy_ = 0, wheel_ = 0;
    bool focus_lost_ = false;
    bool focused_ = true;
};

}  // namespace restta::input
