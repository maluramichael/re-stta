// Plattformschicht der Engine: Zeit, Dateisystem, Fenster mit OpenGL-Kontext, Eingabe, Ton, Einstieg.
// Nur engine/platform/ kennt Betriebssystem und Bibliotheken (Win32, SDL2, POSIX); alles andere sieht diese
// Schnittstelle.
//
// Backends:
//   system:  win32_system.cpp (Windows) | posix.cpp (Linux, macOS)       -> in restta_core, auch für die Tests
//   Fenster, Eingabe, Ton, Einstieg: win32.cpp + win32_audio.cpp (Windows) | sdl2.cpp (Linux, macOS) -> nur restta
#pragma once

#include "platform/display_mode.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Einstieg der Engine (engine/main.cpp). Das Backend ruft ihn aus WinMain bzw. main mit den Programmargumenten.
int restta_main(int argc, char** argv);

namespace restta::platform {

// ---------------------------------------------------------------- Zeit

// Monotone Zeit in Sekunden seit einem beliebigen festen Punkt.
double now_seconds();
// Schläft mindestens ms Millisekunden (Win32: Zeitgeber auf 1 ms gestellt, solange ein Fenster offen ist).
void sleep_ms(int ms);

// ---------------------------------------------------------------- Dateisystem (native Pfade)
// Spielcode nutzt core/files.h (Spielordner als Wurzel, Suche ohne Groß-/Kleinschreibung), nicht diese Funktionen.

enum class PathKind { None, File, Dir };

struct DirEntry {
    std::string name;  // nur der Name, ohne Ordner
    bool is_dir = false;
};

PathKind path_kind(const std::string& path);
bool file_exists(const std::string& path);  // Datei oder Ordner vorhanden
// Einträge eines Ordners ohne "." und "..", unsortiert. false, wenn der Ordner nicht lesbar ist.
bool list_dir(const std::string& dir, std::vector<DirEntry>& out);
bool make_dir(const std::string& path);  // true auch, wenn er schon da ist
bool remove_file(const std::string& path);
// Datei umbenennen; ein vorhandenes Ziel wird ersetzt (Win32 MoveFileExA mit MOVEFILE_REPLACE_EXISTING, sonst
// rename). Seit der Debug-Schnittstelle (3.12.): Antworten des Live-Kanals erscheinen am Stück (app/debug_console.h).
bool rename_file(const std::string& from, const std::string& to);
bool remove_dir(const std::string& path);  // nur leere Ordner
// Ordner der laufenden Exe bzw. das Arbeitsverzeichnis, jeweils mit abschließendem '/' (Windows: '\').
std::string exe_dir();
std::string current_dir();
// Ordner für Einstellungen des Benutzers, nativer Pfad mit abschließendem Trenner, ohne ihn anzulegen (Entscheidung
// 13.6, vom Orchestrator gesetzt): Windows %APPDATA%/restta, macOS ~/Library/Application Support/restta, sonst
// $XDG_CONFIG_HOME/restta bzw. ~/.config/restta. Leer, wenn die Umgebung keinen Ort nennt.
std::string user_config_dir();
// Umgebungsvariable des eigenen Prozesses setzen (leerer Wert löscht sie), so dass std::getenv sie sieht und
// gestartete Kindprozesse sie erben (seit der Vorbereitung von Welle 9: --background setzt RESTTA_BACKGROUND=1,
// Handbuch 18, app/background.h). Win32 _putenv_s, sonst setenv/unsetenv. false bei Fehler.
bool set_env(const char* name, const char* value);
// Trenner des Systems ('\\' unter Windows, sonst '/'); '/' geht unter Windows ebenso.
constexpr char kPathSep =
#ifdef _WIN32
    '\\';
#else
    '/';
#endif

// ---------------------------------------------------------------- Eingabe

// Tastencodes: Werte wie die PC-Scancodes Satz 1 mit 0x80 für erweiterte Tasten, also wie DirectInput DIK_*.
// Grund: Das Original liest die Tastatur als 256-Byte-Zustand nach diesen Codes (docs/eingabe.md,
// input_read_devices 0x532e30, GetDeviceState(256, ...)). So passen Belegungen aus dem Original ohne Umrechnung.
enum class Key : uint8_t {
    Unknown = 0x00,
    Escape = 0x01,
    D1 = 0x02,
    D2 = 0x03,
    D3 = 0x04,
    D4 = 0x05,
    D5 = 0x06,
    D6 = 0x07,
    D7 = 0x08,
    D8 = 0x09,
    D9 = 0x0A,
    D0 = 0x0B,
    Minus = 0x0C,
    Equals = 0x0D,
    Backspace = 0x0E,
    Tab = 0x0F,
    Q = 0x10,
    W = 0x11,
    E = 0x12,
    R = 0x13,
    T = 0x14,
    Y = 0x15,
    U = 0x16,
    I = 0x17,
    O = 0x18,
    P = 0x19,
    LeftBracket = 0x1A,
    RightBracket = 0x1B,
    Enter = 0x1C,
    LeftCtrl = 0x1D,
    A = 0x1E,
    S = 0x1F,
    D = 0x20,
    F = 0x21,
    G = 0x22,
    H = 0x23,
    J = 0x24,
    K = 0x25,
    L = 0x26,
    Semicolon = 0x27,
    Apostrophe = 0x28,
    Grave = 0x29,
    LeftShift = 0x2A,
    Backslash = 0x2B,
    Z = 0x2C,
    X = 0x2D,
    C = 0x2E,
    V = 0x2F,
    B = 0x30,
    N = 0x31,
    M = 0x32,
    Comma = 0x33,
    Period = 0x34,
    Slash = 0x35,
    RightShift = 0x36,
    KpMultiply = 0x37,
    LeftAlt = 0x38,
    Space = 0x39,
    CapsLock = 0x3A,
    F1 = 0x3B,
    F2 = 0x3C,
    F3 = 0x3D,
    F4 = 0x3E,
    F5 = 0x3F,
    F6 = 0x40,
    F7 = 0x41,
    F8 = 0x42,
    F9 = 0x43,
    F10 = 0x44,
    NumLock = 0x45,
    ScrollLock = 0x46,
    Kp7 = 0x47,
    Kp8 = 0x48,
    Kp9 = 0x49,
    KpMinus = 0x4A,
    Kp4 = 0x4B,
    Kp5 = 0x4C,
    Kp6 = 0x4D,
    KpPlus = 0x4E,
    Kp1 = 0x4F,
    Kp2 = 0x50,
    Kp3 = 0x51,
    Kp0 = 0x52,
    KpPeriod = 0x53,
    NonUsBackslash = 0x56,
    F11 = 0x57,
    F12 = 0x58,
    KpEnter = 0x9C,
    RightCtrl = 0x9D,
    KpDivide = 0xB5,
    PrintScreen = 0xB7,
    RightAlt = 0xB8,
    Pause = 0xC5,
    Home = 0xC7,
    Up = 0xC8,
    PageUp = 0xC9,
    Left = 0xCB,
    Right = 0xCD,
    End = 0xCF,
    Down = 0xD0,
    PageDown = 0xD1,
    Insert = 0xD2,
    Delete = 0xD3,
    LeftSuper = 0xDB,
    RightSuper = 0xDC,
    Menu = 0xDD,
};

// Bits wie im Gerätefeld der Maus des Originals (docs/eingabe.md: Bit 0 links, Bit 1 rechts, Bit 2 Mitte).
enum MouseButton : uint8_t { MouseLeft = 1, MouseRight = 2, MouseMiddle = 4 };

enum class EventType {
    Quit,        // Fenster soll schließen (Schließknopf, Alt+F4, Signal)
    KeyDown,     // key, repeat
    KeyUp,       // key
    Text,        // codepoint (Unicode), für Texteingabe (Namen), repeat (Win32); Steuerzeichen kommen nicht
    MouseMove,   // x, y (Fensterinhalt in Pixeln)
    MouseDown,   // x, y, button
    MouseUp,     // x, y, button
    MouseWheel,  // wheel (positiv: vom Benutzer weg), in Rasten
    FocusGained,
    FocusLost,
    Resized,     // x, y = neue Größe des Fensterinhalts
    MouseDelta,  // dx, dy = Rohbewegung der Maus in Zählimpulsen, auch am Bildrand und im Modus Captured
                 // (Wunsch docs/engine/eingabe.md 4.2; Umsetzung Paket w2-plattform, Win32 über WM_INPUT)
    // Alt+Enter (seit der Vorbereitung von Welle 9, Handbuch 7, Umsetzung w9-anzeige): einmal je Druck, ohne
    // Wiederholung; das Enter dazu kommt nicht als KeyDown/Text an. Die Engine schaltet daraufhin zwischen Fenster und
    // dem eingestellten Vollbildmodus (app/display_control.h). Im Hintergrundmodus schickt die Plattform es nicht.
    DisplayToggle,
};

struct Event {
    EventType type = EventType::Quit;
    Key key = Key::Unknown;
    bool repeat = false;
    uint32_t codepoint = 0;
    int x = 0, y = 0;
    uint8_t button = 0;
    int wheel = 0;
    int dx = 0, dy = 0;  // MouseDelta
};

// Zustand nach allen bisher abgeholten Ereignissen.
struct InputState {
    std::array<bool, 256> keys{};  // Index: Key
    uint8_t buttons = 0;           // MouseButton-Bits
    int mouse_x = 0, mouse_y = 0;
    bool focused = false;
    bool down(Key k) const { return keys[static_cast<uint8_t>(k)]; }
};

// Pflegt InputState aus Ereignissen (gemeinsam für alle Backends, in core/input_state.cpp).
void apply_event(InputState& state, const Event& e);

// ---------------------------------------------------------------- Fenster und OpenGL

struct WindowConfig {
    int width = 640;  // Front End des Originals: 640x480 (docs/start-und-schleife.md, game_init 0x401e70)
    int height = 480;
    const char* title = "Starship Troopers (restta)";
    bool fullscreen = false;  // Vollbild mit Moduswechsel auf width x height
    bool activate = true;     // false: Fenster ohne Fokus zeigen (Testläufe im Hintergrund)
    // false: Fenster nie zeigen, nur der OpenGL-Kontext lebt (kopfloser Lauf --headless, seit der Vorbereitung von
    // Welle 9, Entscheidung 13.42; Umsetzung w9-anzeige). Gezeichnet wird in den unsichtbaren Rückpuffer, --shot liest
    // ihn wie sonst; size() liefert die angelegte Größe.
    bool visible = true;
    // Schaufenster (Handbuch 31, app/showcase.h): Fenster genau auf diese Kachel, Außenmaß in Bildschirmpixeln samt
    // Rahmen (x und y auch negativ), nicht auf die Größe des Inhalts. Wird beim Anlegen ohne Aktivierung gezeigt und
    // nicht ganz nach hinten gelegt wie im Hintergrundmodus (activate = false); Window::center() lässt die Lage dann in
    // Ruhe. Nur Win32; das SDL2-Backend legt das Fenster wie sonst an.
    bool placed = false;
    int x = 0, y = 0;
    int outer_width = 0, outer_height = 0;
};

// Fenstermodus (seit der Vorbereitung von Welle 9, Handbuch 7, Umsetzung w9-anzeige): Fenster, randlos über den
// Bildschirm, auf dem das Fenster steht (ohne Moduswechsel), exklusiv mit Moduswechsel. Vorgabe für Vollbild ist
// randlos (Handbuch 7).
enum class WindowMode : uint8_t { Windowed, Borderless, Fullscreen };

// Mauszeiger des Systems (docs/engine/eingabe.md 4.2). Das Original versteckt ihn und zeichnet einen eigenen
// (main_wndproc 0x4021b0, SetCursor(nullptr)).
enum class CursorMode {
    Normal,    // Systemzeiger sichtbar
    Hidden,    // unsichtbar über dem Fenster, Maus frei
    Captured,  // unsichtbar, auf das Fenster beschränkt, nur MouseDelta zählt
};

// DisplayMode (Bildschirmmodus) steht in platform/display_mode.h, damit render/display.h ohne diese Datei auskommt.

struct GlInfo {
    std::string vendor;
    std::string renderer;
    std::string version;
};

class Window {
public:
    Window();
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Fenster und OpenGL-Kontext (Ziel 2.1, Kompatibilitätsprofil). false bei Fehler, Grund im Log.
    bool open(const WindowConfig& config);
    void close();
    bool is_open() const;

    // Nachrichten des Systems abholen und als Ereignisse puffern. false, sobald Quit kam (bleibt dann false).
    bool pump();
    // Nächstes gepuffertes Ereignis; false, wenn keins mehr da ist.
    bool poll_event(Event& out);
    const InputState& input() const;

    void swap();
    void set_vsync(bool on);  // best effort, ohne Rückmeldung
    bool set_fullscreen(bool on);
    bool fullscreen() const;
    // Seit der Vorbereitung von Welle 9 (Handbuch 7, Umsetzung w9-anzeige): Fenstermodus wechseln. Zurück ins Fenster
    // mit der letzten Fenstergröße und -lage. Exklusiv wählt den nächsten Modus nach Größe (bei Gleichstand die
    // höchste Rate), lehnt der Treiber ab, gilt randlos. false, wenn nichts geändert wurde. set_fullscreen(true)
    // entspricht set_window_mode(Fullscreen). Bis zur Umsetzung: nur Windowed und Fullscreen über set_fullscreen.
    bool set_window_mode(WindowMode mode);
    WindowMode window_mode() const;
    // Maus auf den Bildbereich einfangen (Handbuch 8): rect in Fensterpixeln (x, y, Breite, Höhe), nullptr gibt frei.
    // Die Entscheidung, wann gefangen wird, trifft die Engine (app/display_control.h, reine Funktion mit Tests); das
    // Fenster fängt nur, wenn es vorne ist und nicht minimiert, prüft je Aufruf mit GetClipCursor nach und gibt bei
    // Fokusverlust, Minimieren und WM_ENTERSIZEMOVE selbst frei (meldet dann FocusLost). Bis zur Umsetzung ohne
    // Wirkung.
    void set_mouse_clip(const int* rect);
    void size(int& width, int& height) const;  // Fensterinhalt in Pixeln
    // Fenster mittig auf den Bildschirm wie main_window_center 0x403a20 (game_init 0x401e70 und Wurzel bei jedem
    // Wechsel der Anzeige), ohne Größe, Z-Reihenfolge und Fokus zu ändern; die Lage steht danach im Log. Win32: Mitte
    // des Arbeitsbereichs des Bildschirms, auf dem das Fenster liegt; SDL2: SDL_WINDOWPOS_CENTERED. false, wenn kein
    // Fenster offen ist oder es Vollbild zeigt (dann nichts getan). Seit Welle 5 (w5-zusammenbau, additiv).
    bool center();
    GlInfo gl_info() const;
    // Umsetzung Paket w2-plattform; bis dahin nur deklariert.
    void set_cursor_mode(CursorMode mode);
    CursorMode cursor_mode() const;

    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
};

// Bildschirmmodi des Hauptbildschirms, ohne doppelte, sortiert nach Breite, Höhe, Farbtiefe. Umsetzung Paket
// w2-plattform; bis dahin nur deklariert.
std::vector<DisplayMode> display_modes();

// Größtes ganzes Vielfaches (mindestens 1), mit dem ein Fenster von src_w x src_h samt Rahmen auf die Arbeitsfläche des
// Hauptbildschirms passt (Handbuch 4, Startfenster). SDL2-Backend: re::sdl::Window::fitting_scale aus anvil; Win32
// liefert 1 (Startfenster bleibt dort wie eingestellt, DPI-Rechnung offen).
int fitting_scale(int src_w, int src_h);

// Adresse einer OpenGL-Funktion (für alles über 1.1 nötig). Erst nach Window::open gültig. nullptr, wenn es sie nicht
// gibt.
void* gl_proc(const char* name);

// ---------------------------------------------------------------- Ton

struct AudioSpec {
    int rate = 22050;          // Abtastrate in Hz
    int channels = 2;          // 1 oder 2, Samples verschränkt
    int buffer_frames = 1024;  // Frames je Puffer (Latenz etwa 4 Puffer)
};

// Füllt frames * channels Samples (int16, verschränkt). Läuft im Ton-Thread: kurz halten, nicht blockieren.
using AudioCallback = std::function<void(int16_t* out, int frames)>;

class AudioDevice {
public:
    AudioDevice();
    ~AudioDevice();
    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;

    // Öffnet das Standardgerät und startet sofort (anfangs Stille, bis der Rückruf etwas liefert).
    // false, wenn kein Gerät da ist; das Spiel läuft dann ohne Ton weiter.
    bool open(const AudioSpec& wanted, AudioCallback callback);
    void close();
    bool is_open() const;
    AudioSpec spec() const;  // tatsächlich geöffnetes Format
    void set_paused(bool paused);

    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::platform
