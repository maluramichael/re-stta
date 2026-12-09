// Startschalter von restta (docs/engine/start-schleife.md 2.3, architektur.md 12: gehören nach app, nicht config).
//
// Originalschalter (game_winmain 0x401b10) ohne "--", eigene Schalter mit "--". Startschalter überschreiben
// gespeicherte Einstellungen nur für diesen Lauf (architektur.md 6); das Zusammenführen macht der Startablauf.
//
// Original: Jeder Schalter wird per strstr irgendwo in der Kommandozeile gesucht, Groß-/Kleinschreibung zählt, die
// Zahl dahinter per sscanf("<name> %d"). ABWEICHUNG: hier ganze Wörter (ein Argument je Wort), damit "sound" nicht
// in "sounddevice" oder "soundsetlatency" trifft (start-schleife.md 3.12). Groß-/Kleinschreibung zählt wie im
// Original. Die Zahl ist das nächste Argument, gelesen wie %d (data::Scanner); passt sie nicht, bleibt das Argument
// stehen und es gilt das Verhalten des Originals ohne Zahl:
//   sound N           Ton an, wenn N != 0 (0x5baf34, Vorgabe 1). Ohne Zahl bleibt die Vorgabe (sscanf scheitert).
//   sounddevice N     Tongerät (0x5baf2c). Ohne Zahl 0 (switch_value im Nachbau: 0, wenn keine Zahl folgt).
//   soundsoftwareonly nur Software-Ton (0x5baf30 = 1, überschreibt options_apply 0x402fe0)
//   soundsetlatency N Ton-Latenz (0x5baf38). Ohne Zahl 0.
//   nonexclusive      Eingabe nicht exklusiv (input_set_exclusive(0) 0x532d80)
//   nomovies          keine Intro-Filme (0x5b1b28): die Wurzel legt das Front End mit Modus 0 statt 4 an (13.17).
//                     --mission und --sweep starten ohne Front End und zeigen nie Filme (game/flow.h start_mission).
//   debuglog          Log der Engine an (0x5bc1bc). Das Log von restta ist immer an; der Schalter wird angenommen.
//   cbugeye           nach game_init 0x52b970(4, 1), Bedeutung offen
//
// Eigene Schalter:
//   --frames N        nach N gezeichneten Bildern beenden (LoopConfig::max_frames)
//   --ticks N         nach N Logik-Ticks beenden (LoopConfig::max_ticks)
//   --data ORDNER     Spielordner; sonst Ordner der Exe, dann RESTTA_DATA, dann Arbeitsverzeichnis
//   --fullscreen      Vollbild
//   -skipintro        keine Intro-Filme, wie nomovies; geht vor der Einstellung SkipIntro (Handbuch 11)
//   --background      Fenster ohne Fokus öffnen (Testläufe)
//   --tone            0,5 s Sinuston 440 Hz zum Prüfen des Tons
//   --nosound         kein Ton-Gerät
//   --novsync         ohne vsync (dann höchstens LoopConfig::max_fps Bilder je Sekunde)
//   --debug           Log-Stufe Debug, jedes Ereignis ins Log
//   --settings DATEI  Einstellungsdatei für diesen Lauf (statt restta.ini im Spielordner bzw. Benutzerordner,
//                     config::choose_settings_location); der Ordner wird angelegt
//
// Schalter für Testläufe ohne Fokus (Welle 4, w4-zusammenbau). BILD ist die Nummer des gezeichneten Bildes ab 1
// (DrawTime::frame); die Ereignisse gehen nach dem Zeichnen dieses Bildes in den Event-Sink, die Eingabe sieht sie
// also im nächsten Tick. Mehrfach erlaubt.
//   --click X,Y,BILD  linke Maustaste an X,Y (logische Pixel der Spielfläche, 640x480 im Front End): Bewegen und
//                     Drücken nach Bild BILD, Loslassen nach Bild BILD + 1; über render::Display in Fensterpixel
//   --key NAME,BILD[,BILDER]  Taste (Name wie Esc, Enter, Space, Up, F1, A, 0, KpMinus; key_from_name) drücken nach
//                     Bild BILD, loslassen nach Bild BILD + BILDER (Vorgabe 1; seit Welle 5, w5-zusammenbau: gehaltene
//                     Tasten wie Bildlauf und Drehen der Kamera im Einsatz). Die Eingabe sieht die Taste in jedem
//                     Tick dazwischen als gehalten (InputFrame::down), den Druck einmal (pressed).
//   --shot BILD[,BILD...]  Rückpuffer nach dem Zeichnen von Bild BILD (vor dem swap) als restta_shot_<BILD>.png
//                     neben die Exe (app/screenshot.h)
//
// Debug-Schnittstelle (seit 3.12., app/debug_console.h, docs/engine.md Abschnitt Debug-Schnittstelle). Ohne beide
// Schalter gibt es sie nicht (keine Kosten, kein anderes Verhalten).
//   --script DATEI    Befehle Zeile für Zeile (# Kommentar), abgearbeitet nach und nach je gezeichnetem Bild; ein
//                     Fehler oder eine Zeitüberschreitung beendet die Engine mit Exit-Code ungleich 0. Eine Datei .route
//                     oder ein Ordner ist eine Route (app/route.h, tests/playthrough): nur Verben eines Spielers
//   --debug-dir ORDNER  Live-Kanal: je Bild ORDNER/cmd.txt lesen und löschen, Antwort nach ORDNER/out.txt (beides
//                     über eine .tmp-Datei und Umbenennen); Client tools/restta_dbg.py
//
// Einsatz ohne Menü (seit Welle 6, w6-zusammenbau; Entscheidung 13.12):
//   --mission NAME    Start direkt in den Einsatz NAME der Leveltabelle 0x596478 (ohne Groß-/Kleinschreibung wie
//                     index_by_name_59647c_4f0380). Die Wurzel legt kein Front End an, sondern startet wie nach
//                     LaunchTeam den Übergang von 0x22 und danach Klasse 4 (game/flow.h FlowOptions::start_mission).
//                     Training ja/nein aus dem Level (Name unter den Trainingsknöpfen, mission::training_levels());
//                     Zug: training.plt bzw. Vorlage 0 für Trainings, sonst inplay.plt (app/mission_host.h
//                     mission_platoon_slot). Unbekannter Name: Fehler im Log, der Start scheitert (Exit-Code 1).
//   --seed N          Saat des Zufalls jedes Einsatzes (ein MsvcRand je Einsatz, architektur.md 6), N von 0 bis
//                     4294967295. Ohne Schalter die Uhrzeit wie srand(time(NULL)) in engine_init 0x533910. Die Saat
//                     steht beim Anlegen des Einsatzes im Log ("Zufall: Saat N (--seed)" bzw. "(Uhrzeit)").
//
// Autopilot (Handbuch 30, Karte #3547, docs/autopilot.md Abschnitt 10; einfacher und doppelter Strich wie beim
// Schaufenster):
//   -autopilot-seed N   Saat des Zufalls für einen Lauf des Autopiloten (tests/playthrough), N von 0 bis 4294967295;
//                     wirkt wie --seed (jeder Einsatz, auch neue Züge), steht im Launcher unter Developer und wird von
//                     tools/autopilot.ps1 -Seed N bzw. -Seeds gesetzt. Mit --seed zugleich gilt --seed (Warnung, wenn
//                     die Werte sich unterscheiden). Im Hilfenzähler zählt sie als fester Seed ("-autopilot-seed N").
//
// Durchlauf aller Einsätze (seit Welle 7, w7-ablauf; Entscheidung 13.19; app/sweep.h):
//   --sweep [N]       alle 25 Level der Leveltabelle 0x596478 in ihrer Reihenfolge in einem Prozess, je N Ticks ab
//                     dem ersten Tick des Einsatzes (Vorgabe 300), dann Ende mit Neustart (Ergebnis 4) auf den
//                     nächsten Level; nach dem letzten Ende mit Exit-Code 0, bei einem Ladefehler 5, bei vorzeitigem
//                     Programmende (--frames, Fenster zu) 6. Startet wie --mission ohne Front End und ohne Filme,
//                     Training je Level wie bei --mission. Logzeilen je Einsatz siehe app/sweep.h.
//                     N ist das nächste Argument, wenn es mit einer Ziffer oder einem Vorzeichen und einer Ziffer
//                     beginnt; dann muss es eine ganze Zahl ab 1 sein, sonst Warnung und Vorgabe 300 (das Argument
//                     gehört zum Schalter). Jedes andere nächste Argument bleibt stehen ("--sweep nomovies").
//                     Zusammen mit --mission: Fehler, der Start scheitert (Exit-Code 1, check_sweep). Grund: Beide
//                     wählen den Einsatz; ein stiller Vorrang ließe einen Prüflauf etwas anderes tun als verlangt, und
//                     ein Startlevel für den Durchlauf wäre ein eigener Schalter (offene Frage im Bericht).
//
// Seit der Vorbereitung von Welle 9 (eingefroren; Entscheidungen 13.41 bis 13.45, docs/engine.md "Speed-Modus"):
// Anzeige (Handbuch 5 bis 8, gehen vor restta.ini [Display], Umsetzung w9-anzeige):
//   --mode window|borderless|fullscreen   Fenstermodus für diesen Lauf (im Hintergrundmodus nie Vollbild)
//   --res BxH         Größe des Fensters bzw. des Vollbilds (wie [Display] Width, Height)
//   --integer 0|1     ganzzahlige Skalierung ohne Beschnitt (re::fit, 13.71)
//   --borders blur|black   Ränder neben dem Bild
//   --mousecapture 0|1     Maus im laufenden Einsatz einfangen
// Hintergrund (Handbuch 18): --background setzt zusätzlich RESTTA_BACKGROUND=1 für Kindprozesse (app/background.h).
// Speed-Modus (Entwicklerschalter, Handbuch 29; ohne sie bleibt alles wie bisher):
//   --speed N         Zeitraffer: N Logik-Ticks je 1/30 s echter Zeit ohne Bildbremse (vsync aus), 0 = so schnell wie
//                     möglich, 1 = Echtzeit (Vorgabe). Im Speed-Modus laufen Skript und Testeingaben je Tick statt je
//                     Bild (Wartezeiten in Ticks), damit das Ergebnis nicht von der Bildrate abhängt (13.41).
//   --headless        kopflos: Fenster unsichtbar (nur GL-Kontext), kein Ton, gezeichnet wird nur für --shot-tick und
//                     den Skriptbefehl shot; setzt den Hintergrundmodus und, ohne --speed, --speed 0 (13.42)
//   --shot-tick T[,T...]  Bild nach Logik-Tick T als restta_shot_t<T>.png neben die Exe (auch kopflos)
//   --dev             Entwicklerbefehle der Debug-Schnittstelle an (teleport, god); nie in Abnahmeläufen,
//                     Logzeile "Entwicklerbefehle an" beim Start und je Benutzung (13.46)
//   --record DATEI    Eingaben des Einsatzes je Tick aufzeichnen (app/replay.h), mit Level, Saat und Zug im Kopf
//   --replay DATEI    Einsatz aus der Aufzeichnung starten (Level, Saat, Zug aus dem Kopf) und bis zu ihrem Ende im
//                     Zeitraffer wiederholen, danach normal weiter: Schnappschuss mitten im Einsatz (13.43)
//   --platoon DATEI   Zug (.plt) für --mission und --sweep statt training.plt bzw. inplay.plt (fester Trupp)
//
// Schaufenster (Handbuch 31, Karte #3547, app/showcase.h): sichtbarer Lauf in einer Kachel, nur wenn der Projektinhaber
// ihn startet. Die Namen sind in allen Spielen gleich; showcase.ps1 schickt "-" oder "--" (Eintrag "dash"), die Engine
// nimmt beide. Kein Hintergrundmodus: das Fenster nimmt keinen Fokus, liegt aber vorn.
//   -showcase                  Schaufenster an (restta.ini wird weder gelesen noch geschrieben, nie Vollbild, kein
//                              Mausfang, Spielstände in einen eigenen Ordner, Echteingaben ändern den Lauf nicht)
//   -showcase-window x,y,b,h   Außenmaß des Fensters in echten Pixeln (Rahmen eingerechnet), x und y auch negativ
//   -showcase-speed n          Zeitraffer 1 bis 128 oder max (ungebremst); --speed geht vor
//   -showcase-sound            Ton an (sonst läuft der Lauf ohne Ton wie --headless)
//   -showcase-hold             Fenster am Ende offen lassen (sonst beendet sich das Spiel 10 s nach "fertig")
#pragma once

#include "app/showcase.h"
#include "config/setting_keys.h"
#include "config/settings.h"
#include "core/result.h"
#include "mission/level_table.h"
#include "platform/platform.h"

#include <cstdint>
#include <ctime>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::render {
class Display;
}

namespace restta::app {

// --click X,Y,BILD
struct ScriptedClick {
    int x = 0, y = 0;  // logische Pixel
    int frame = 0;     // Bild, nach dem gedrückt wird (ab 1)
};

// --key NAME,BILD[,BILDER]
struct ScriptedKey {
    platform::Key key = platform::Key::Unknown;
    int frame = 0;
    int hold = 1;  // Bilder bis zum Loslassen (ab 1)
};

struct CommandLine {
    // Originalschalter. Nicht angegeben: std::nullopt bzw. false (dann gilt die Einstellung oder die Vorgabe).
    std::optional<bool> sound;         // "sound N"
    std::optional<int> sound_device;   // "sounddevice N"
    bool sound_software_only = false;  // "soundsoftwareonly"
    std::optional<int> sound_latency;  // "soundsetlatency N"
    bool nonexclusive = false;         // "nonexclusive"
    bool no_movies = false;            // "nomovies"
    bool debug_log = false;            // "debuglog"
    bool cbugeye = false;              // "cbugeye"

    // Eigene Schalter.
    int frames = 0;        // --frames N, 0 = ohne Grenze
    int ticks = 0;         // --ticks N, 0 = ohne Grenze
    std::string data_dir;  // --data ORDNER, leer = suchen
    bool fullscreen = false;
    bool background = false;
    bool tone = false;
    bool no_sound = false;  // --nosound
    bool no_vsync = false;  // --novsync
    bool debug = false;
    std::string settings_path;               // --settings DATEI, leer = Ort nach Entscheidung 13.6
    std::vector<ScriptedClick> clicks;       // --click, in Reihenfolge der Angabe
    std::vector<ScriptedKey> keys;           // --key
    std::vector<int> shots;                  // --shot, aufsteigend ohne doppelte
    std::string script_path;                 // --script DATEI, leer = ohne
    std::string debug_dir;                   // --debug-dir ORDNER, leer = ohne
    std::string mission;                     // --mission NAME, leer = Start im Hauptmenü
    std::optional<uint32_t> seed;            // --seed N bzw. -autopilot-seed N (--seed geht vor), leer = Uhrzeit
    std::optional<uint32_t> autopilot_seed;  // -autopilot-seed N
    bool seed_from_autopilot = false;        // seed stammt aus -autopilot-seed (nicht aus --seed)
    int sweep = 0;                           // --sweep [N]: Ticks je Einsatz (ohne Zahl 300), 0 = kein Durchlauf

    // Seit der Vorbereitung von Welle 9 (Kopf dieser Datei). Nicht angegeben: std::nullopt bzw. leer.
    std::optional<config::ScreenMode> mode;      // --mode
    std::optional<int> res_width, res_height;    // --res BxH
    std::optional<bool> integer_scale;           // --integer 0|1
    std::optional<config::BorderStyle> borders;  // --borders
    std::optional<bool> mouse_capture;           // --mousecapture 0|1
    std::optional<int> speed;                    // --speed N (0 = so schnell wie möglich)
    bool headless = false;                       // --headless
    std::vector<int> shot_ticks;                 // --shot-tick, aufsteigend ohne doppelte
    bool dev = false;                            // --dev
    std::string record_path;                     // --record DATEI
    std::string replay_path;                     // --replay DATEI
    std::string platoon_path;                    // --platoon DATEI

    // Schaufenster (Kopf dieser Datei).
    bool showcase = false;                          // -showcase
    std::optional<ShowcaseWindow> showcase_window;  // -showcase-window x,y,b,h
    int showcase_speed = 1;                         // -showcase-speed (0 = max)
    bool showcase_sound = false;                    // -showcase-sound
    bool showcase_hold = false;                     // -showcase-hold

    // Debug-Schnittstelle an (--script oder --debug-dir).
    bool debug_interface() const { return !script_path.empty() || !debug_dir.empty(); }
    // Speed-Faktor dieses Laufs: --speed, sonst 0 mit --headless, sonst -showcase-speed im Schaufenster, sonst 1
    // (Echtzeit).
    int speed_factor() const {
        if (speed) return *speed;
        if (headless) return 0;
        return showcase ? showcase_speed : 1;
    }
    // Speed-Modus: Logik nicht in Echtzeit oder kopflos (Skript und Testeingaben dann je Tick, 13.41).
    bool speed_mode() const { return speed_factor() != 1 || headless; }
    // Hintergrundmodus aus Schaltern (die Umgebungsvariable prüft app::background_mode).
    bool background_requested() const { return background || headless; }

    // Was nicht passte: unbekannte Argumente und fehlerhafte Werte als fertiger Text für das Log.
    std::vector<std::string> warnings;

    // Ton insgesamt an: weder --nosound noch "sound 0".
    bool sound_enabled() const { return !no_sound && sound.value_or(true); }
};

// Argumente ohne Programmnamen.
CommandLine parse_command_line(std::span<const std::string_view> args);
// argv wie an main: argv[0] (Programmname) wird übersprungen.
CommandLine parse_command_line(int argc, const char* const* argv);

// Tastenname für --key ohne Groß-/Kleinschreibung: Esc/Escape, Enter/Return, Space, Tab, Backspace, Up, Down, Left,
// Right, Home, End, PageUp, PageDown, Insert, Delete, F1 bis F12, A bis Z, 0 bis 9; seit Vorbereitung Welle 5 auch
// der Ziffernblock (Kp0 bis Kp9, KpPlus, KpMinus, KpMultiply, KpDivide, KpPeriod, KpEnter) und Shift, Ctrl, Alt (je
// die linke Taste). nullopt bei unbekanntem Namen.
std::optional<platform::Key> key_from_name(std::string_view name);

// Ereignisse der Schalter --click und --key nach dem Zeichnen von Bild frame, in dieser Reihenfolge: erst das
// Loslassen (Klick aus Bild frame - 1, Taste aus Bild frame - BILDER), dann die neuen Drücke (Maus: Bewegen, dann
// Drücken). Mauspunkte sind Fensterpixel im
// Briefkasten der Anzeige (render::Display::viewport): das erste Fensterpixel, das die Eingabe (input::window_to_game)
// wieder auf den logischen Pixel abbildet; bei Fenstern ab der logischen Größe genau dieser Pixel.
std::vector<platform::Event> scripted_events(const CommandLine& cl, uint64_t frame, const render::Display& display);
// Fensterpunkt zum logischen Pixel (x, y) wie bei --click: das erste Fensterpixel im Briefkasten der Anzeige, das die
// Eingabe (input::window_to_game) wieder auf (x, y) abbildet. Seit der Debug-Schnittstelle öffentlich (click, drag).
void logical_to_window(const render::Display& display, int x, int y, int& window_x, int& window_y);
// Bild frame soll als Bildschirmfoto gespeichert werden (--shot).
bool wants_shot(const CommandLine& cl, uint64_t frame);
// Letztes Bild, für das ein Testschalter etwas vorhat (0 ohne): Klicks bis Bild + 1, Tasten bis Bild + BILDER, Fotos.
int last_scripted_frame(const CommandLine& cl);

// Einsatz aus --mission NAME: Eintrag der Leveltabelle und ob er ein Training ist (Name unter den Levelnamen der
// Trainingsknöpfe, ohne Groß-/Kleinschreibung). levels und training: in der Engine mission::level_table() und
// mission::training_levels(), im Test eigene Tabellen.
struct MissionChoice {
    const mission::LevelEntry* level = nullptr;
    bool training = false;
};
// Error bei leerem oder unbekanntem Namen (Text nennt die bekannten Namen).
Result<MissionChoice> resolve_mission(std::string_view name, std::span<const mission::LevelEntry> levels,
                                      std::span<const std::string_view> training);

// Saat des Einsatzes (Entscheidung 13.12): --seed N, sonst die Uhrzeit wie srand(time(NULL)) (engine_init 0x533910;
// die CRT nimmt die unteren 32 Bit von time_t).
struct SeedChoice {
    uint32_t seed = 1;
    bool from_command_line = false;
};
SeedChoice mission_seed(const CommandLine& cl, std::time_t now);

// Startschalter --sweep mit den übrigen verträglich? Error bei --sweep zusammen mit --mission (Kopf dieser Datei);
// Ok ohne --sweep.
Status check_sweep(const CommandLine& cl);

// Schaufenster mit den übrigen Schaltern verträglich? Error bei -showcase zusammen mit --headless (kopflos hat kein
// Fenster, das man sehen könnte). Die Prüfung steht hier und nicht im Parser, damit jeder Schalter allein ohne Warnung
// gelesen wird (tests/app/test_switches.cpp). Ok ohne -showcase.
Status check_showcase(const CommandLine& cl);
// Schalter -showcase-window, -showcase-speed, -showcase-sound oder -showcase-hold ohne -showcase: sie bleiben ohne
// Wirkung. Texte für das Log (leer, wenn alles passt).
std::vector<std::string> showcase_orphans(const CommandLine& cl);

// Bild nach Logik-Tick tick aufnehmen (--shot-tick)?
bool wants_shot_tick(const CommandLine& cl, uint64_t tick);

// ---------------------------------------------------------------- Liste aller Startschalter (seit Welle 9)

// Eine Zeile je Startschalter für Launcher (Handbuch 11: jeder Schalter hat ein Bedienelement), Hilfe und Tests.
// Eingefroren; neue Schalter kommen im selben Schritt in Parser, Tabelle und Launcher. Beschriftungen englisch.
enum class SwitchArg : uint8_t {
    None,    // Schalter allein (Haken)
    Int,     // ganze Zahl
    Text,    // Pfad oder Name
    Choice,  // ein Wort aus choices
    List,    // Werte mit Komma (--shot, --shot-tick, --click, --key)
};
// Reihenfolge der Felder wie in den Zeilen der Tabelle, nicht nach Füllbytes.
struct SwitchInfo {         // NOLINT(clang-analyzer-optin.performance.Padding)
    std::string_view name;  // wie auf der Kommandozeile, z.B. "--speed", "nomovies"
    SwitchArg arg = SwitchArg::None;
    std::string_view choices;  // Choice: "window|borderless|fullscreen"
    std::string_view example;  // gültiger Beispielwert (Tests), leer bei None
    config::LauncherTab tab = config::LauncherTab::Developer;
    std::string_view label;  // Beschriftung im Launcher (englisch)
};
std::span<const SwitchInfo> switch_table();

}  // namespace restta::app
