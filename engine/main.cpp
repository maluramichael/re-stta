// restta: eigene Engine für Starship Troopers: Terran Ascendancy. Liegt im Ordner einer Installation und spielt
// das Spiel mit deren Dateien. Stand: Welle 4 (app::Engine mit Einstellungen, Locale, Renderer samt Texturen,
// Eingabe und Ablaufsteuerung; die Oberfläche steckt die Integration ein).
//
// Aufruf: restta [Originalschalter] [--frames N] [--ticks N] [--data ORDNER] [--fullscreen] [--background] [--tone]
//                [--nosound] [--novsync] [--debug] [--settings DATEI] [--click X,Y,BILD] [--key NAME,BILD]
//                [--shot BILD[,BILD...]] [--script DATEI] [--debug-dir ORDNER]
// Alle Schalter: engine/app/command_line.h.
//
// Takt (Entscheidung 30.11., docs/engine/architektur.md 4): Die Logik tickt fest mit 30 Hz, gezeichnet wird
// so oft wie der Bildschirm (vsync; ohne vsync höchstens 250 Bilder je Sekunde), Bewegungen werden zwischen den Ticks
// interpoliert. Das Original hat keine feste Rate (game_winmain 0x401b10 zeichnet so oft es kann), sein Zeitfaktor
// der Welt ist ms / 30 je Bild (set_time_scale 0x536630). Gründe für den festen Takt:
//   - gleiche Weltgeschwindigkeit wie das Original: 30 Ticks mit Zeitfaktor 33,33 / 30 = 1,111 ergeben je Sekunde
//     dieselbe Summe 33,3 wie das Original bei jeder Bildrate;
//   - Tick-Zeitgeber und Sprite-Animation zählen im Original Bilder und laufen je nach Rechner verschieden schnell,
//     mit festen Ticks immer gleich (dass das Spiel auf etwa 30 Bilder abgestimmt war, ist vermutet: Startwerte
//     0x3d088889 = 1/30 in engine_init 0x533910);
//   - Tests und Vergleichsläufe sind wiederholbar, weil die Logik nur an Ticks hängt;
//   - flüssige Kamera auf schnellen Bildschirmen über Zwischenbilder statt schnellerer Logik.
#include "app/background.h"
#include "app/command_line.h"
#include "app/engine.h"
#include "app/startup_log.h"
#include "core/log.h"
#include "platform/platform.h"

namespace pf = restta::platform;
namespace rlog = restta::log;

int restta_main(int argc, char** argv) {
    // A game folder under Program Files is not writable: the log then goes where the saves go (RST-5473).
    const restta::app::CommandLine cmd = restta::app::parse_command_line(argc, argv);
    const std::string log_path = cmd.log_path.empty() ? pf::exe_dir() + "restta.log" : cmd.log_path;
    if (!rlog::open(log_path) && !pf::user_config_dir().empty()) {
        pf::make_dir(pf::user_config_dir());
        rlog::open(pf::user_config_dir() + "restta.log");
    }
    if (cmd.debug) rlog::set_level(rlog::Level::Debug);

    const std::string dir = restta::app::find_game_dir(cmd.data_dir);
    restta::app::log_startup_header(dir);

    // Without the files of the game there is nothing to show: say so instead of running on a black screen.
    if (const std::string missing = restta::app::missing_game_folders(dir); !missing.empty()) {
        const std::string text = "Not a Starship Troopers: Terran Ascendancy folder:\n" + dir +
                                 "\n\nMissing: " + missing +
                                 "\n\nPut restta into the folder of the installed game, choose that folder in "
                                 "restta-launcher, or start with --data <folder>.";
        rlog::error("%s", text.c_str());
        if (!cmd.background_requested() && !restta::app::background_mode()) pf::show_error("re-stta", text.c_str());
        rlog::close();
        return 1;
    }

    int exit_code = 1;
    {
        // Die Engine hängt Eingabe (Event-Sink, Phase::Input) und Zeichenebenen selbst ein (app/engine.h).
        restta::app::Engine engine(cmd);
        if (engine.start()) exit_code = engine.run();
        engine.stop();
        rlog::info("Ende, Exit-Code %d", exit_code);
    }
    rlog::close();
    return exit_code;
}
