// restta: eigene Engine für Starship Troopers: Terran Ascendancy. Liegt im Ordner einer Installation und spielt
// das Spiel mit deren Dateien. Stand: Welle 3 (Startablauf mit Logmarken, Hauptschleife mit festen Ticks und
// Zwischenbildern, Dienste in app::Engine).
//
// Aufruf: restta [Originalschalter] [--frames N] [--ticks N] [--data ORDNER] [--fullscreen] [--background] [--tone]
//                [--nosound] [--novsync] [--debug]
// Alle Schalter: engine/app/command_line.h.
//
// Takt (Entscheidung Michael 30.11., docs/engine/architektur.md 4): Die Logik tickt fest mit 30 Hz, gezeichnet wird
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
#include "app/command_line.h"
#include "app/engine.h"
#include "core/log.h"
#include "platform/gl.h"
#include "platform/platform.h"

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;

const char* event_name(pf::EventType t) {
    switch (t) {
    case pf::EventType::Quit: return "Quit";
    case pf::EventType::KeyDown: return "KeyDown";
    case pf::EventType::KeyUp: return "KeyUp";
    case pf::EventType::Text: return "Text";
    case pf::EventType::MouseMove: return "MouseMove";
    case pf::EventType::MouseDown: return "MouseDown";
    case pf::EventType::MouseUp: return "MouseUp";
    case pf::EventType::MouseWheel: return "MouseWheel";
    case pf::EventType::FocusGained: return "FocusGained";
    case pf::EventType::FocusLost: return "FocusLost";
    case pf::EventType::Resized: return "Resized";
    case pf::EventType::MouseDelta: return "MouseDelta";
    }
    return "?";
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta.log");
    const restta::app::CommandLine cmd = restta::app::parse_command_line(argc, argv);
    if (cmd.debug) rlog::set_level(rlog::Level::Debug);

    int exit_code = 1;
    {
        restta::app::Engine engine(cmd);
        if (engine.start()) {
            restta::app::MainLoop& loop = engine.loop();
            // Bis die Eingabe (input::InputSampler) eingehängt ist: Ereignisse nur ins Debug-Log, Esc beendet.
            loop.set_event_sink([&loop](const pf::Event& e) {
                if (e.type == pf::EventType::MouseDelta) {
                    rlog::debug("Ereignis MouseDelta dx=%d dy=%d", e.dx, e.dy);
                } else {
                    rlog::debug("Ereignis %s key=0x%02x text=%u x=%d y=%d button=%u wheel=%d", event_name(e.type),
                                static_cast<unsigned>(e.key), e.codepoint, e.x, e.y, e.button, e.wheel);
                }
                if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) loop.request_quit();
            });
            // Einziger Zeichner bis zur Integration des Renderers: Bild schwarz löschen.
            loop.add_draw([](const restta::DrawTime&) {
                glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            });
            exit_code = engine.run();
        }
        engine.stop();
        rlog::info("Ende, Exit-Code %d", exit_code);
    }
    rlog::close();
    return exit_code;
}
