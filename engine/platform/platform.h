// Plattformschicht der Engine: Zeit, Dateisystem, Fenster mit OpenGL-Kontext, Eingabe, Ton, Einstieg.
// Nur engine/platform/ kennt Betriebssystem und Bibliotheken (Win32, SDL2, POSIX); alles andere sieht diese
// Schnittstelle.
//
// Backends:
//   system:  win32_system.cpp (Windows) | posix.cpp (Linux, macOS)       -> in restta_core, auch für die Tests
//   Fenster, Eingabe, Ton, Einstieg: win32.cpp (Windows) | sdl2.cpp (Linux, macOS), Ton: audio.cpp -> nur restta
#pragma once

#include "platform/display_mode.h"
#include "platform/input_events.h"
#include "re/clock.h"
#include "re/file.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Einstieg der Engine (engine/main.cpp). Das Backend ruft ihn aus WinMain bzw. main mit den Programmargumenten.
int restta_main(int argc, char** argv);

namespace restta::platform {

// Zeit

// Monotone Zeit in Sekunden seit einem beliebigen festen Punkt.
inline double now_seconds() {
    return re::now_seconds();
}
// Schläft mindestens ms Millisekunden. Nichtpositive Werte schlafen nicht.
inline void sleep_ms(int ms) {
    re::sleep_ms(ms > 0 ? static_cast<uint32_t>(ms) : 0U);
}

// Dateisystem (native Pfade)
// Spielcode nutzt core/files.h (Spielordner als Wurzel, Suche ohne Groß-/Kleinschreibung), nicht diese Funktionen.

enum class PathKind { None, File, Dir };

struct DirEntry {
    std::string name;  // nur der Name, ohne Ordner
    bool is_dir = false;
};

// Arbeitsverzeichnis mit abschließendem '/' (Windows: '\\').
std::string current_dir();
// Ordner für Einstellungen des Benutzers, nativer Pfad mit abschließendem Trenner, ohne ihn anzulegen (Entscheidung
// 13.6, vom Orchestrator gesetzt): Windows %APPDATA%/restta, macOS ~/Library/Application Support/restta, sonst
// $XDG_CONFIG_HOME/restta bzw. ~/.config/restta. Leer, wenn die Umgebung keinen Ort nennt.
std::string user_config_dir();
// Umgebungsvariable des eigenen Prozesses setzen (leerer Wert löscht sie), so dass std::getenv sie sieht und
// gestartete Kindprozesse sie erben (seit der Vorbereitung von Welle 9: --background setzt RESTTA_BACKGROUND=1,
// Handbuch 18, app/background.h). Win32 _putenv_s, sonst setenv/unsetenv. false bei Fehler.
bool set_env(const char* name, const char* value);
// A message box with an error, for a start that cannot go on. Never call it in background mode (app/background.h).
void show_error(const char* title, const char* text);
// Trenner des Systems ('\\' unter Windows, sonst '/'); '/' geht unter Windows ebenso.
constexpr char kPathSep =
#ifdef _WIN32
    '\\';
#else
    '/';
#endif

// The file helpers are anvil's (re/file.h), which takes UTF-8. A path of the engine is in the code page of the process,
// as fopen takes it: UTF-8 through utf8.manifest, ANSI before Windows 10 1903. Each forward converts at this border.
inline PathKind path_kind(const std::string& path) {
    const std::string p = re::from_ansi(path);
    if (re::dir_exists(p)) return PathKind::Dir;
    return re::file_exists(p) ? PathKind::File : PathKind::None;
}
inline bool file_exists(const std::string& path) {  // Datei oder Ordner vorhanden
    return path_kind(path) != PathKind::None;
}
// Einträge eines Ordners ohne "." und "..", erst Dateien, dann Ordner. false, wenn es den Ordner nicht gibt.
inline bool list_dir(const std::string& dir, std::vector<DirEntry>& out) {
    const std::string d = dir.empty() ? std::string(".") : re::from_ansi(dir);
    if (!re::dir_exists(d)) return false;
    for (const bool folders : {false, true}) {
        for (const std::string& name : re::list_dir(d, folders)) {
            std::string native;
            re::to_ansi(name, &native);  // a character outside the code page becomes '?', as from the ANSI functions
            out.push_back({native, folders});
        }
    }
    return true;
}
inline bool make_dir(const std::string& path) {  // mit allen fehlenden Ordnern; true auch, wenn er schon da ist
    return re::make_dirs(re::from_ansi(path));
}
inline bool remove_file(const std::string& path) {  // true auch, wenn es die Datei nicht gab
    return re::remove_file(re::from_ansi(path));
}
// Datei umbenennen; ein vorhandenes Ziel wird ersetzt.
inline bool rename_file(const std::string& from, const std::string& to) {
    return re::replace_file(re::from_ansi(from), re::from_ansi(to));
}
inline bool remove_dir(const std::string& path) {  // nur leere Ordner
    return re::remove_dir(re::from_ansi(path));
}
// Ordner der laufenden Exe mit abschließendem '/' (Windows: '\\').
inline std::string exe_dir() {
    std::string dir;
    re::to_ansi(re::executable_dir(), &dir);
    if (dir.empty()) return current_dir();
    if (dir.back() != '/' && dir.back() != kPathSep) dir += kPathSep;
    return dir;
}

// Eingabe (Tastencodes, Ereignisse, InputState): platform/input_events.h

// Fenster und OpenGL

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
    // Ruhe. SDL2: Lage und Größe gelten für den Inhalt, in Punkten (re::WindowOptions::tile aus anvil).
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
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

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
    // entspricht set_window_mode(Fullscreen). SDL2: exklusiv ist randlos in der Größe des Bildschirms (anvil).
    bool set_window_mode(WindowMode mode);
    WindowMode window_mode() const;
    // Maus auf den Bildbereich einfangen (Handbuch 8): rect in Fensterpixeln (x, y, Breite, Höhe), nullptr gibt frei.
    // Die Entscheidung, wann gefangen wird, trifft die Engine (app/display_control.h, reine Funktion mit Tests); das
    // Fenster fängt nur, wenn es vorne ist und nicht minimiert, prüft je Aufruf mit GetClipCursor nach und gibt bei
    // Fokusverlust, Minimieren und WM_ENTERSIZEMOVE selbst frei (meldet dann FocusLost). SDL2: fängt auf das ganze
    // Fenster, im Fenstermodus erst nach einem Klick hinein (re::sdl::Window::set_mouse_confined).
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

// Ton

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
    AudioDevice(AudioDevice&&) = delete;
    AudioDevice& operator=(AudioDevice&&) = delete;

    // Opens the default device and starts at once. Without a device and in background mode it is silent and the
    // callback still runs at the pace of the clock. false: not stereo, no rate or no callback.
    bool open(const AudioSpec& wanted, AudioCallback callback);
    void close();
    bool is_open() const;
    bool has_output() const;     // false: silent, no device
    uint32_t underruns() const;  // how often the device ran dry (SDL does not tell, always 0)
    AudioSpec spec() const;      // tatsächlich geöffnetes Format

    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::platform
