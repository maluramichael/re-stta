# Neubau: Eingabe (Maus, Tastatur, Tastenbelegung, Kamerasteuerung): Umsetzung (4)

Teil von [docs/engine/eingabe.md](../eingabe.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Ein Modul `engine/input/` ohne Betriebssystem-Code. Plattformteile (Rohbewegung, Cursor verstecken, Fokus) nur über `engine/platform/platform.h`.
- Takt statt Frame: Die Engine tickt fest mit 30 Hz (`engine/main.cpp`). Die Eingabe sammelt alle Ereignisse zwischen zwei Takten und bildet daraus genau eine Momentaufnahme `InputFrame`. Kanten gehen dabei nicht verloren: Drücken und Loslassen im selben Takt ergeben beide Kanten (Abweichung zum Original, bewusst; die Logik "erst los, dann Befehl" bleibt gleich).
- Codes bleiben DIK-Positionen (`platform::Key`, bereits so in `platform.h`). Die Belegung wird als Tabelle im Code geführt (Abschnitt 3.8), nicht als verstreute `if`-Kette; Reihenfolge und "erster Treffer gewinnt" bleiben.
- Kamerasteuerung als reine Rechnung (Winkel, Abstand, Modi), ohne OpenGL. Die Welt wendet das Ergebnis an.
- XP und OpenGL 2.1 berühren die Eingabe nur über die Plattform: Rohbewegung per Raw Input (`RegisterRawInputDevices`, `WM_INPUT`, ab XP vorhanden; `xp_check.py` prüft die Importe), unter SDL2 relative Mausbewegung.

### 4.2 Plattform: benötigte Ergänzungen (Wunsch an den Plattform-Agenten)

```cpp
// engine/platform/platform.h (Ergänzung)
enum class EventType { /* ... */ MouseDelta };  // dx, dy: Rohbewegung in Zählimpulsen (WM_INPUT / SDL xrel), auch am Bildrand
enum class CursorMode {
    Normal,    // Systemcursor sichtbar (Fenster, Menüs ohne eigenen Cursor)
    Hidden,    // Systemcursor versteckt, Position weiter absolut (Front End mit Spielcursor)
    Captured,  // versteckt und im Fenster gehalten, MouseDelta läuft weiter (Einsatz, Bildrandschwenk wie im Original)
};
class Window {
public:
    void set_cursor_mode(CursorMode mode);
    // ...
};
```

### 4.3 Header und Kernschnittstellen (Skizze)

`engine/input/input_frame.h`: Gerätezustand je Takt.

```cpp
namespace restta::input {
using platform::Key;

enum Mod : uint8_t { ModShift = 1, ModCtrl = 2, ModAlt = 4 };

struct Rect { int x = 0, y = 0, w = 640, h = 480; };

struct MouseFrame {
    int x = 0, y = 0;          // Spielcursor, immer in [area.x, area.x + area.w - 1] usw.
    int dx = 0, dy = 0;        // Rohbewegung seit dem letzten Takt (Zählimpulse, wie +0x294/+0x298)
    int wheel = 0;             // Rasten, positiv vom Benutzer weg (Original: Vorzeichen von +0x29c)
    uint8_t buttons = 0;       // platform::MouseButton-Bits wie +0x27c
    uint8_t pressed = 0;       // wie +0x280
    uint8_t released = 0;      // wie +0x284
};

class InputFrame {
public:
    bool down(Key k) const;
    bool pressed(Key k) const;   // wie table_280_not_284_5334d0
    bool released(Key k) const;  // wie table_284_not_280_5334a0
    uint8_t mods() const;        // aus down(): Shift 0x2a/0x36, Ctrl 0x1d/0x9d, Alt 0x38/0xb8
    const MouseFrame& mouse() const;
    const std::vector<uint32_t>& text() const;  // Zeichen aus platform Text, falls genutzt (Abschnitt 7)
    double dt() const;           // Taktlänge in Sekunden
};

class InputSampler {
public:
    void set_layout(Layout layout);                          // Deutsch: Y/Z-Tausch wie 0x401a90, wenn eingeschaltet
    void set_yz_swap(bool on);                               // wie field488_set_from_flag_401ad0
    void set_cursor_area(const Rect& area);                  // wie set_4_fields_2ac_533820
    void set_view(int client_w, int client_h, const Rect* letterbox);
    void on_event(const platform::Event& e);                 // alle Ereignisse zwischen zwei Takten
    InputFrame end_tick(double dt);                          // Momentaufnahme mit Kanten, setzt Sammelwerte zurück
    void clear_keys();                                       // wie table280_284_clear_533500 für alle 256 Codes
};
}  // namespace restta::input
```

`engine/input/cursor.h`: Abbildung, Cursorbilder, Tooltip-Zeit.

```cpp
namespace restta::input {
// Fensterpunkt auf Spielcursor; Ergebnis immer im Bereich (wie re::cursor_to_game, src/re/game/cursor.h).
// Through the pixel centre (cx + 0.5), so the click hits the pixel shown at factors such as 1.5 (RST-5601).
Point window_to_game(int cx, int cy, int client_w, int client_h, const Rect& area);

struct CursorSprite {          // ein Eintrag der Tabelle 0x565e98
    const char* file;          // z. B. "sprites/cursor/select2.ppm"
    int hotspot_x, hotspot_y;  // +0x04, +0x08
    int frames;                // +0x0c
    float v_start, u_size, v_size, frame_seconds;  // +0x14..+0x20 (Deutung vermutet)
};
enum class CursorId : uint8_t { Select, Hand, Move, MoveB, Attack, AttackCant, /* ... 31 Einträge */ AttackGround };
const CursorSprite& cursor_sprite(CursorId id);

class HoverTimer {             // fn_479580 Nachricht 8
public:
    void on_mouse(const MouseFrame& m);  // Änderung von x, y oder Tasten setzt zurück
    void tick(double dt);                // > 0.15 s: sichtbar, Deckkraft + dt * 10 bis 1
    bool visible() const;
    float alpha() const;
};
}
```

`engine/input/keyboard_layout.h` und `engine/input/text_edit.h`: Sprache und Textfeld.

```cpp
namespace restta::input {
enum class Layout { English, German };  // aus locale: Index 1 = German
// Latin-1-Zeichen für Positionscode und Umschalt; 0 = kein Zeichen (wie char_table_lookup_407010)
uint8_t char_for(Layout layout, Key key, bool shift);
void swap_yz(std::array<bool, 256>& keys);  // wie input_swap_keys_2c_15_401a90

enum class TextEditResult { None, Confirm, Cancel };  // 0x8ab bzw. 0x8a5/0x8ac
class TextEdit {
public:
    explicit TextEdit(int max_len);                     // Grenze wie +0x32c
    TextEditResult update(const InputFrame& in, Layout layout);  // Wiederholung 0.3 s + 0.03 s, Pfeile, Pos1, Ende, Rücktaste, Entf
    const std::string& text() const;                    // Latin-1
    int cursor() const;
    int anchor() const;
};
}
```

`engine/input/bindings.h`: Tastenbelegung als Daten.

```cpp
namespace restta::input {
enum class Trigger : uint8_t { Pressed, Released, Held };
enum class Action : uint16_t {
    CameraCenterGroup, CameraDynamicDistance, CameraZoomOut, CameraZoomIn, CameraShift, CameraPreset,
    HudCommand,        // a = Schaltfläche drücken (1) oder direkt (0), b = Befehlsbit
    SquadSelect, SquadAssign, SquadAlt,  // 0x71a / 0x71b / 0x71c, Parameter n und Umschalt
    HudSlot,           // 0x731(n)
    Formation,         // 0x728(n)
    HudToggle, HudMessage, Escape, CancelCommand, TacMapCycle, /* ... */
};
struct Binding {
    Key key;
    Trigger trigger;
    uint8_t mods_required;   // z. B. ModCtrl
    Action action;
    int16_t a, b;
    bool stop_after;         // erster Treffer beendet die Auswertung (Block "Befehle")
};
// Standardbelegung exakt wie st_user_input_47ca70, in derselben Reihenfolge (Abschnitt 3.8).
std::span<const Binding> default_mission_bindings();

class BindingEvaluator {
public:
    // Ruft sink für jede ausgelöste Aktion in Tabellenreihenfolge; beachtet stop_after.
    void evaluate(const InputFrame& in, std::span<const Binding> table, const std::function<void(const Binding&)>& sink) const;
};
}
```

Hinweis zu `std::span`: nur wenn der Compiler C++20 hat; sonst Zeiger und Anzahl. Beim XP-Build (`v141_xp` oder neuer mit `xp_thunks`) die verfügbare Sprachversion prüfen.

`engine/input/mission_input.h`: Eingabe im Einsatz (Ersatz für `st_UserInput`).

```cpp
namespace restta::input {
struct MissionContext {         // vom Spiel bereitgestellt
    int command;                // wie st+0x68
    int special_mode;           // wie st+0x50 (0xf, 0x10)
    bool cursor_over_hud;       // point_hit_47f430
    bool edge_scroll_enabled;   // st[0] Bit 0 (Herkunft offen)
    int screen_w, screen_h;     // display_get +0x10/+0x14
};
class MissionSink {             // Spiel und HUD implementieren das
public:
    virtual ~MissionSink() = default;
    virtual void action(const Binding& b, uint8_t mods) = 0;
    virtual void click(int x, int y, Mod mods) = 0;                         // rect_click_apply_47f4d0
    virtual void drag_select(const Rect& r, Mod mods) = 0;                  // screen_rect_select_47fe40
    virtual void formation_drag(int x0, int y0, int x, int y, bool active) = 0;  // +0x60 = 1.4
    virtual void special_mode_input(const MouseFrame& m, uint8_t held_bits) = 0; // state_input_messages_47dfe0
};
class MissionInput {
public:
    void update(const InputFrame& in, const MissionContext& ctx, MissionSink& game, CameraControl& camera);
};
}
```

`engine/input/camera_control.h`: Kamerasteuerung (Ersatz für "CameraState" und die Nachrichten `0x614` bis `0x61c`).

```cpp
namespace restta::input {
struct CameraPose {             // Übergabe an die Welt
    Vec3 target;                // Zielpunkt
    float yaw = 0, pitch = 0;   // Orbit (+0x1c, +0x20)
    float look_yaw = 0, look_pitch = 0;  // Blick (+0x4c, +0x44)
    float distance = 32.5f;     // 15..50 (0 im freien Modus)
};
class CameraWorld {             // von der Welt bereitgestellt
public:
    virtual ~CameraWorld() = default;
    virtual bool group_direction(int group, Vec3& out) const = 0;  // list_avg_vec3_47bb20
    virtual int next_group(int current) = 0;                       // Gruppen bilden und weiterschalten
    virtual void follow(CameraPose& pose, double dt) = 0;          // camera_update_47bfa0
};
class CameraControl {
public:
    void wheel(int notches);                 // 0x626(-10 * notches): Abstand oder Höhe
    void drag_zoom(int dy);                  // beide Tasten: 0x626(dy)
    void drag_rotate(int dx, int dy);        // 0x627 -> Orbit oder Blick je nach Umschalt
    void edge_pan(int dx, int dy, double dt);// 0x62a -> freier Modus, Schwenk mit Faktor 3
    void center_next_group();                // 0x62c
    void dynamic_distance();                 // 0x62d
    void zoom_step(int dir);                 // 0x62e / 0x62f, Stufen 15 / 32.5 / 50
    void set_shift(bool held);               // 0x630
    void preset(int n);                      // 0x631 / 0x61c, n = 1..9
    void tick(double dt, CameraWorld& world);
    const CameraPose& pose() const;
    bool free_mode() const;                  // Bit 0
    bool dynamic() const;                    // Bit 2
};
}
```

### 4.4 Datenfluss

```
platform::Window::pump  ->  Event (Key, Text, MouseMove, MouseDelta, Buttons, Wheel, Focus)
        |
InputSampler::on_event (Y/Z-Tausch, Cursorbereich, Kanten sammeln)
        |  je Takt (30 Hz)
InputFrame
        |-- Oberfläche: Treffer, Schaltflächen, TextEdit, HoverTimer, Cursorbild
        |-- Front-End-Bildschirme: Esc / Leertaste
        '-- MissionInput (nur im Einsatz, nicht bei gesperrter Eingabe durch Skripte)
               |-- BindingEvaluator -> MissionSink::action (HUD, Auswahl) und CameraControl
               |-- Mausgesten -> MissionSink (Klick, Rahmen, Formation) und CameraControl
               '-- CameraControl::tick -> CameraPose -> Welt (Sichtmatrix, Renderer)
```

Abhängigkeiten: `input` hängt nur von `platform` (Typen), `core/log` und einer kleinen Vektorstruktur (`core` Mathematik) ab. Oberfläche, Spiel und Welt hängen von `input` ab, nicht umgekehrt; Rückwege nur über die Schnittstellen `MissionSink` und `CameraWorld`.

### 4.5 Entscheidungen mit Begründung

- **Cursor**: Im Front End absolut (Systemcursor versteckt, Spielcursor folgt dem Systemcursor, wie der Mausfix). Im Einsatz `Captured`, damit Rohbewegung am Rand weiterläuft und Bildrandschwenk und Drehen wie im Original funktionieren. Der Spielcursor bewegt sich dann aus der Rohbewegung mit einem Skalierungsfaktor (Vorschlag: 1.0 = Original, Option). Entscheidung (Abschnitt 7).
- **Kanten je Takt statt je Frame** (oben).
- **Belegung als Tabelle**: macht Prüfung gegen das Original zeilenweise möglich und erlaubt später eine Datei zum Umbelegen, ohne Verhalten zu ändern.
- **Keine DirectInput-Nachbildung**: Raw Input für Bewegung, Fensternachrichten für Tasten (Scancodes aus `lParam`, schon in `win32.cpp`).
