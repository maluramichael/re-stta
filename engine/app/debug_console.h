// Debug-Schnittstelle der Engine (Wunsch 3.12.; docs/engine.md, Abschnitt Debug-Schnittstelle): Agenten sehen,
// was die Engine tut, und bedienen sie ohne Maus und Tastatur des Desktops.
//
// Zwei Wege, ein Parser und ein Register (core/debug_commands.h):
//   --script DATEI      Befehle Zeile für Zeile, je gezeichnetem Bild so viele, bis einer wartet. Ein Fehler, eine
//                       Zeitüberschreitung oder ein unbekannter Befehl beendet die Engine mit Exit-Code 3; endet die
//                       Engine, bevor das Skript durch ist (--frames, Fenster zu), ist der Exit-Code 4.
//   --debug-dir ORDNER  Live-Kanal über Dateien (ohne Sockets, auf allen Systemen gleich): Der Client schreibt
//                       ORDNER/cmd.tmp und benennt sie in cmd.txt um. Die Engine prüft je Bild, ob cmd.txt da ist,
//                       solange keine Anfrage läuft, liest und löscht sie und führt die Zeilen aus. Die Antwort geht
//                       über out.txt.tmp nach out.txt:
//                         @antwort <laufende Nummer> <Kennung aus "@req KENNUNG" der Anfrage oder ->
//                         > befehl ...
//                         Ausgabezeilen, Fehler als "FEHLER: ..."
//                         @ende ok | @ende fehler
//                       Ein Fehler beendet nur die Anfrage, nicht die Engine. Client: tools/restta_dbg.py.
// Jede Zeile geht zusätzlich ins restta.log (Vorsatz "dbg| ") und, falls angegeben, nach debug_out.txt (die Engine legt
// sie neben die --settings-Datei bzw. in den Ordner von --debug-dir, nie in den Spielordner).
//
// Ablauf je Bild (Engine: Zeichenebene "scripted", nach Renderer::end_frame und vor dem swap): Texte des Bildes
// abschließen, fällige Eingaben einspeisen, Live-Kanal prüfen, Skript und Live-Anfrage je einen Schritt, Antwort
// veröffentlichen. Eingaben (click, drag, key) zählen in Logikticks, nicht in Bildern: Drücken sofort, Loslassen erst,
// wenn die Eingabe einen Tick gesehen hat; der Befehl wartet, bis auch das Loslassen verarbeitet ist.
//
// Speed-Modus (--speed, --headless; Entscheidung 13.41, app/speed.h): Die Schleife ruft after_tick nach jedem Tick,
// Skript, Live-Kanal und geplante Eingaben laufen dann dort; Wartezeiten (wait, waitfor ... T) zählen Ticks. Ein
// Befehl, der ein Bild braucht (shot, texts, ui, click ...), wird erst nach einem frisch gezeichneten Bild desselben
// Ticks ausgeführt (wants_draw, dann after_frame), also an derselben Stelle wie ohne Speed-Modus. Damit der Abarbeiter
// davor anhalten kann, bekommt er die Zeilen stückweise (Blöcke der Ablaufsteuerung am Stück). after_frame führt im
// Speed-Modus nur das aus, was auf das Bild gewartet hat; ein Bild, das nur wegen der Anzeige entsteht, ändert nichts.
//
// Ohne Schalter legt die Engine kein DebugConsole an: kein Beobachter an der Schrift, keine Logsenke, kein Register.
#pragma once

#include "app/loop.h"
#include "core/debug_commands.h"
#include "core/math.h"
#include "platform/platform.h"
#include "ui/debug_ui.h"
#include "ui/text.h"
#include "world/camera.h"

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

// Klickziele (seit Welle 6, w6-zusammenbau)

// Ergebnis der Auflösung eines Klickziels "art:name" (debug::Registry::add_target) für click, drag und waitfor ui.
struct TargetPoint {
    bool target = false;  // das Wort hat die Form art:name und die Art ist angemeldet (sonst: andere Formen versuchen)
    bool ok = false;      // Punkt gefunden und in der Fläche
    int x = 0, y = 0;     // logische Pixel
    std::string error;    // bei target && !ok: warum nicht
};
// Erst die Klickziele des Registers; ein Punkt außerhalb der logischen Fläche width x height ist ein Fehler (der
// Resolver soll nur Bildschirmpunkte liefern, Entscheidung 13.13).
TargetPoint resolve_target_point(const debug::Registry& registry, std::string_view word, int width, int height);

// Weltpunkt (m, z oben) im Bild der Ansicht cv nach der Konvention von world/camera.h: cv.world_to_view in den
// Sichtraum, render::project mit den Werten aus cv.view (wie die CPU-Pipeline), Pixelmitten auf ganzen Zahlen,
// gerundet. Leer mit Grund, wenn der Punkt nicht vor der nahen Ebene oder außerhalb der Fläche cv.width x cv.height
// liegt.
std::optional<debug::Point> world_to_screen(const world::CameraView& cv, vec3 p, std::string& error);
// Teil nach "world:": "X,Y" oder "X,Y,Z" in m (Dezimalpunkt). Ohne Z die Bodenhöhe aus ground (Karte mit
// Kartenobjekten); ground leer oder ohne Wert (außerhalb der Karte): Fehler.
using GroundQuery = std::function<std::optional<float>(float x, float y)>;
std::optional<vec3> parse_world_point(std::string_view spec, const GroundQuery& ground, std::string& error);

// Ein im letzten Bild gezeichneter Text (ui::DrawnText mit eigenem Speicher).
struct RecordedText {
    std::string text;  // cp1252
    float x = 0, y = 0, width = 0, height = 0;
    ui::FontId font = ui::FontId::FrontEnd;
    ui::TextAlign align = ui::TextAlign::Left;
    ui::Argb colour = 0xffffffff;
    float scale = 1.0f;
    bool block = false;
};

// Name einer Schrift bzw. Ausrichtung für die Ausgabe.
const char* font_name(ui::FontId font);
const char* align_name(ui::TextAlign align);

// Exit-Codes der Debug-Schnittstelle (quit CODE setzt einen eigenen).
inline constexpr int kExitScriptFailed = 3;      // Fehler oder Zeitüberschreitung im Skript
inline constexpr int kExitScriptUnfinished = 4;  // Engine endete vor dem Ende des Skripts
// Nicht lesbares Skript: der Start scheitert (Exit-Code 1 wie jeder gescheiterte Startschritt).

class DebugConsole {
public:
    struct Config {
        std::string script_path;  // leer: kein Skript
        // Skript aus dem Speicher statt aus script_path (Routen, app/route.h; script_path bestimmt dann nur den Ordner
        // für relative Pfade; adds the commands of routes, add_route_commands). script_error: das Skript ließ sich
        // nicht bauen, der Start scheitert mit dieser Meldung.
        std::optional<std::string> script_text;
        std::string script_error;
        std::string debug_dir;  // leer: kein Live-Kanal
        std::string out_file;   // nativer Pfad von debug_out.txt, leer: keine Datei
    };
    struct Hooks {
        std::function<uint64_t()> ticks;                     // ausgeführte Logikticks (MainLoop::ticks)
        std::function<void(const platform::Event&)> inject;  // Ereignis wie ein Testschalter (Engine::on_event)
        std::function<void()> request_quit;                  // Hauptschleife beenden
    };
    // Ebenen der Oberfläche (oberste zuerst) für ui, click und waitfor ui.
    using LayerSource = std::function<void(std::vector<ui::DebugLayer>&)>;

    DebugConsole(Config config, Hooks hooks);
    ~DebugConsole();  // gibt Logsenke und aktives Register frei
    DebugConsole(const DebugConsole&) = delete;
    DebugConsole& operator=(const DebugConsole&) = delete;
    DebugConsole(DebugConsole&&) = delete;
    DebugConsole& operator=(DebugConsole&&) = delete;

    // Skript lesen, Live-Ordner vorbereiten (alte cmd/out-Dateien weg), debug_out.txt anlegen, Logsenke und aktives
    // Register setzen. false: Skript nicht lesbar (Fehler im Log; der Startschritt scheitert).
    bool open();
    debug::Registry& registry() { return registry_; }

    // Zeichenschicht
    // Beobachter für ui::FontSet::set_observer.
    void record_text(const ui::DrawnText& text);
    // Texte des zuletzt abgeschlossenen Bildes.
    const std::vector<RecordedText>& last_texts() const { return last_texts_; }
    // Kommt needle (UTF-8, ohne Groß-/Kleinschreibung) in einem Text des letzten Bildes vor?
    bool text_visible(std::string_view needle) const;

    // Log
    // Kommt needle seit dem Start in einer Logzeile vor (ohne die eigenen Zeilen "dbg| ")? Threadsicher. Je needle wird
    // jede Zeile nur einmal durchsucht (waitfor log fragt im Speed-Modus nach jedem Tick).
    bool log_contains(std::string_view needle) const;
    // The same, but only lines written since the last mark_log_section (waitfor log: in a route an "expect log" must
    // not be met by a line of an earlier mission; without a mark it is the whole run).
    bool section_log_contains(std::string_view needle) const;
    // A route section begins (command route_section of a translated route).
    void mark_log_section();
    // Logzeilen der Stufe Error seit open() (ohne die eigenen Zeilen "dbg| "); seit Welle 7 für --sweep, weil der Log
    // nur eine Senke hat und sie hier liegt. Threadsicher.
    uint64_t log_errors() const { return log_errors_.load(std::memory_order_relaxed); }

    // Eingaben
    void inject(const platform::Event& e) const;
    // e einspeisen, sobald ticks() >= after_tick (geprüft je Bild in after_frame, Reihenfolge des Anmeldens).
    void schedule(const platform::Event& e, uint64_t after_tick);
    uint64_t ticks() const { return hooks_.ticks ? hooks_.ticks() : 0; }

    // Oberfläche
    void add_layer_source(LayerSource source) { layer_sources_.push_back(std::move(source)); }
    std::vector<ui::DebugLayer> layers() const;

    // Ablauf
    // Je gezeichnetem Bild (nach end_frame, vor swap).
    void after_frame(uint64_t frame);
    // Seit der Vorbereitung von Welle 9 (Speed-Modus, 13.41, Umsetzung w9-zeitraffer): im Speed-Modus ruft die Schleife
    // dies nach jedem Tick statt after_frame je Bild für Skript, Live-Kanal und geplante Eingaben (Wartezeiten zählen
    // dann Ticks); after_frame liest dann die Texte des Bildes und führt aus, was auf das Bild gewartet hat. Der erste
    // Aufruf schaltet um; after_tick(0) vor dem ersten Tick tut sonst nichts.
    void after_tick(uint64_t tick);
    // Outside speed mode: scripted inputs that are due go out after each tick. after_frame alone is too late when a
    // slow frame (a large screenshot) runs several ticks at once: a key and its modifier are then released together.
    void deliver_between_ticks(LoopConfig& config) {
        config.after_tick = [this](uint64_t) { deliver_scheduled(); };
    }
    // Der laufende Befehl braucht ein gezeichnetes Bild (shot, texts, ui, waitfor text): die Schleife zeichnet im
    // Speed-Modus nach diesem Tick eines (LoopConfig::draw_wanted).
    bool wants_draw() const { return wants_draw_; }
    // A mission begins: a running waitfor looks at the picture every few ticks counted from here. The fade before the
    // first mission of a program run is longer than before later ones; counted from the start of the waiting, the
    // script reacted at another tick of the mission and the run after -autopilot-from left the full one (RST-3984).
    void restart_watch();
    uint64_t frame() const { return frame_; }
    // Pfad eines Befehls (shot): "~/" am Anfang ist der Benutzerordner; relative Pfade gelten beim Skript ab dessen
    // Ordner, beim Live-Kanal ab ORDNER. Ziele unter ~/.claude/screenshots bekommen einen Unterordner je Prozess
    // (lauf-<Zeit>/) und überschreiben nichts.
    std::string resolve_path(std::string_view path) const;
    // Nach dem Ende der Hauptschleife: unfertiges Skript und offene Live-Anfrage abschließen. Rückgabe: Exit-Code der
    // Engine (quit CODE, Fehlercodes oben oder loop_code).
    int finish(int loop_code);
    // Exit-Code steht schon fest (quit oder Fehler im Skript)?
    std::optional<int> exit_code() const { return exit_code_; }

private:
    // Zeilen eines Befehlsgebers (Skript, Live-Anfrage), die der Abarbeiter noch nicht hat.
    struct Feed {
        std::vector<std::string> lines;
        size_t next = 0;
        uint64_t since = 0;          // Tick, in dem das laufende Warten begann (restart_watch: der Einsatz)
        int every = 0;               // beim Warten alle so viele Ticks ein Bild (0: keines)
        bool picture_block = false;  // laufender Block mit Bildbefehlen: Schritte nur nach einem Bild
        bool in_frame = false;       // der Schritt dieses Ticks folgt in after_frame
        void assign(std::string_view text);
        bool pending() const { return next < lines.size(); }
    };

    // Zeile einer Ausgabe: Fehler gehen als Warnung ins Log.
    enum class LineKind : uint8_t { Info, Error };
    static LineKind line_kind(bool error) { return error ? LineKind::Error : LineKind::Info; }
    void write_line(std::string_view line, LineKind kind, std::string* response);
    void deliver_scheduled();
    void follow();
    std::string follow_path_;  // RESTTA_FOLLOW: the script goes on with this file
    size_t follow_read_ = 0;
    void poll_live();
    void publish_response();
    // picture: gerade ist ein Bild dieses Ticks gezeichnet worden (nur im Speed-Modus von Bedeutung).
    debug::Runner::State run(debug::Runner& runner, Feed& feed, debug::Output& out, bool picture);
    // Speed-Modus: den nächsten Abschnitt des Skripts übergeben und einen Schritt tun. Leer: weiter mit dem nächsten.
    std::optional<debug::Runner::State> run_chunk(debug::Runner& runner, Feed& feed, debug::Output& out, bool picture);
    void step_script(bool picture);
    void step_live(bool picture);
    static bool needs_picture(const debug::Runner& runner, const Feed& feed, uint64_t tick);
    void quit_with(int code);

    Config config_;
    Hooks hooks_;
    debug::Registry registry_;
    debug::Runner script_;
    debug::Runner live_;
    Feed script_feed_;
    Feed live_feed_;
    bool per_tick_ = false;  // Speed-Modus: after_tick treibt Skript und Live-Kanal
    bool wants_draw_ = false;
    std::string script_dir_;
    std::string live_dir_;  // mit abschließendem Trenner
    std::string base_dir_;  // Ordner des gerade laufenden Befehls
    std::ofstream out_;     // debug_out.txt, geschlossen ohne Datei

    std::vector<RecordedText> current_texts_, last_texts_;

    struct Scheduled {
        uint64_t after_tick = 0;
        platform::Event event;
    };
    std::vector<Scheduled> scheduled_;

    std::vector<LayerSource> layer_sources_;

    // Live-Kanal
    bool live_open_ = false;       // Anfrage läuft
    std::string response_;         // Antwort der laufenden bzw. noch nicht veröffentlichten Anfrage
    bool response_ready_ = false;  // fertig, wartet auf das Umbenennen
    uint64_t sequence_ = 0;
    std::string request_token_;
    bool live_failed_ = false;

    bool script_done_logged_ = false;
    std::optional<int> exit_code_;
    uint64_t frame_ = 0;

    // Log (Senke läuft in jedem Thread)
    static void log_sink(log::Level level, const char* text, void* user);
    bool search_log(std::string_view needle, uint64_t from) const;  // caller holds log_lock_
    void add_route_commands();
    // Sperre ohne Betriebssystem: std::mutex der MSVC-Laufzeit braucht vermutlich Vista-Funktionen (nicht geprüft,
    // darum gemieden wie std::filesystem); die Senke hält sie nur für ein push_back.
    mutable std::atomic_flag log_lock_;
    std::vector<std::string> log_lines_;
    uint64_t log_first_ = 0;    // laufende Nummer von log_lines_[0]
    uint64_t log_section_ = 0;  // running number of the first line of the current route section
    // Stand der Suche je gesuchtem Text und Anfang: bis next gesehen.
    struct LogSearch {
        std::string needle;
        uint64_t from = 0;
        uint64_t next = 0;
        bool found = false;
    };
    mutable std::vector<LogSearch> log_searches_;
    std::atomic<uint64_t> log_errors_{0};
};

}  // namespace restta::app
