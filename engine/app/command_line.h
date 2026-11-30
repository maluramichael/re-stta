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
//   nomovies          keine Intro-Filme (0x5b1b28). Bis Meilenstein 7 laufen ohnehin keine Videos (13.3).
//   debuglog          Log der Engine an (0x5bc1bc). Das Log von restta ist immer an; der Schalter wird angenommen.
//   cbugeye           nach game_init 0x52b970(4, 1), Bedeutung offen
//
// Eigene Schalter:
//   --frames N        nach N gezeichneten Bildern beenden (LoopConfig::max_frames)
//   --ticks N         nach N Logik-Ticks beenden (LoopConfig::max_ticks)
//   --data ORDNER     Spielordner; sonst Ordner der Exe, dann RESTTA_DATA, dann Arbeitsverzeichnis
//   --fullscreen      Vollbild
//   --background      Fenster ohne Fokus öffnen (Testläufe)
//   --tone            0,5 s Sinuston 440 Hz zum Prüfen des Tons
//   --nosound         kein Ton-Gerät
//   --novsync         ohne vsync (dann höchstens LoopConfig::max_fps Bilder je Sekunde)
//   --debug           Log-Stufe Debug, jedes Ereignis ins Log
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

struct CommandLine {
    // Originalschalter. Nicht angegeben: std::nullopt bzw. false (dann gilt die Einstellung oder die Vorgabe).
    std::optional<bool> sound;           // "sound N"
    std::optional<int> sound_device;     // "sounddevice N"
    bool sound_software_only = false;    // "soundsoftwareonly"
    std::optional<int> sound_latency;    // "soundsetlatency N"
    bool nonexclusive = false;           // "nonexclusive"
    bool no_movies = false;              // "nomovies"
    bool debug_log = false;              // "debuglog"
    bool cbugeye = false;                // "cbugeye"

    // Eigene Schalter.
    int frames = 0;         // --frames N, 0 = ohne Grenze
    int ticks = 0;          // --ticks N, 0 = ohne Grenze
    std::string data_dir;   // --data ORDNER, leer = suchen
    bool fullscreen = false;
    bool background = false;
    bool tone = false;
    bool no_sound = false;  // --nosound
    bool no_vsync = false;  // --novsync
    bool debug = false;

    // Was nicht passte: unbekannte Argumente und fehlerhafte Werte als fertiger Text für das Log.
    std::vector<std::string> warnings;

    // Ton insgesamt an: weder --nosound noch "sound 0".
    bool sound_enabled() const { return !no_sound && sound.value_or(true); }
};

// Argumente ohne Programmnamen.
CommandLine parse_command_line(std::span<const std::string_view> args);
// argv wie an main: argv[0] (Programmname) wird übersprungen.
CommandLine parse_command_line(int argc, const char* const* argv);

}  // namespace restta::app
