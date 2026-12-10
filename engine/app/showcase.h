// Schaufenster: den automatischen Läufen zusehen (Handbuch 31, Karte #3547). Nur der Projektinhaber startet es, Tests
// bleiben unsichtbar.
//
// Startschalter (in allen Spielen gleich benannt; showcase.ps1 schickt je nach Eintrag "-" oder "--", die Engine nimmt
// beide, app/command_line.h):
//   -showcase                      sichtbarer Lauf; ohne --script zeigt das Fenster nur das Hauptmenü (der Weg vom
//                                  Programmstart bis zum Ende fehlt noch, docs/autopilot.md)
//   -showcase-window x,y,b,h       Außenmaß des Fensters in echten Pixeln, Rahmen eingerechnet (die Kachel)
//   -showcase-speed n              Zeitraffer 1 bis 128 oder max (ungebremst)
//   -showcase-sound                Ton an, sonst stumm gemischt
//   -showcase-hold                 Fenster am Ende offen lassen
//
// Was das Fenster tut: genau auf die Kachel, ohne den Fokus zu nehmen, nicht dauerhaft oben (SWP_NOACTIVATE, nicht
// HWND_BOTTOM wie im Hintergrundmodus; RESTTA_BACKGROUND wird nicht gesetzt), nie Vollbild, Alt+Enter wirkungslos,
// keine Maus einfangen, restta.ini weder lesen noch schreiben, Spielstände in einen eigenen Ordner. Echte Eingaben
// ändern den Lauf nicht (showcase_input): Esc und Schließen beenden, "+" und "-" ändern das Tempo (nicht mit Ton).
// Eine Einblendung zeigt Einsatz, Schritt, Hilfen und Tempo; am Ende "fertig, Hilfen: n" etwa 10 Sekunden, dann beendet
// sich das Spiel (mit -showcase-hold nicht).
//
// Dieser Header ist reine Rechnung ohne Fenster (Tests in tests/app/test_showcase.cpp); die Verdrahtung steht in
// app/engine.cpp.
#pragma once

#include "platform/platform.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::app {

// Außenmaß der Kachel in Fensterpixeln. x und y dürfen negativ sein (Bildschirme links vom Hauptbildschirm).
struct ShowcaseWindow {
    int x = 0, y = 0;
    int width = 0, height = 0;
    bool operator==(const ShowcaseWindow&) const = default;
};

// Kachel ohne -showcase-window (nur zum Ausprobieren von Hand; showcase.ps1 gibt immer eine an).
inline constexpr ShowcaseWindow kDefaultShowcaseWindow{64, 64, 960, 600};
inline constexpr int kShowcaseMaxSide = 16384;  // wie die Größengrenze des Fensters (platform/win32.cpp)
// Höchste Stufe der Tempotasten; darüber kommt "max".
inline constexpr int kShowcaseMaxSpeed = 128;
// So lange steht "fertig, Hilfen: n" (Handbuch 31), echte Sekunden.
inline constexpr double kShowcaseEndSeconds = 10.0;
// Pause zwischen zwei gezeichneten Bildern (Handbuch 31): mindestens 7 ms, höchstens 0,25 s.
inline constexpr double kShowcaseMinPause = 0.007;
inline constexpr double kShowcaseMaxPause = 0.25;

// "x,y,b,h" ohne Leerzeichen um die Zahlen; b und h von 1 bis kShowcaseMaxSide. nullopt sonst.
std::optional<ShowcaseWindow> parse_showcase_window(std::string_view value);
// "1" bis "128" oder "max" (ohne Groß-/Kleinschreibung) als Faktor für LoopConfig::speed (max ist 0). nullopt sonst.
std::optional<int> parse_showcase_speed(std::string_view value);

// Nächste Stufe der Tempotasten: 1 2 4 8 16 32 64 128, darüber max (0). direction > 0 schneller, < 0 langsamer. Aus max
// wird 128, aus 1 bleibt 1. Ein Wert zwischen den Stufen (etwa 3 von --speed) springt zur nächsten Stufe in der
// Richtung.
int showcase_speed_step(int speed, int direction);
// Text der Stufe für die Einblendung: "4x" bzw. "max".
std::string showcase_speed_text(int speed);
// Pause bis zum nächsten Bild, gezählt ab dem Ende des Zeichnens (Handbuch 31): mindestens 7 ms und doppelt so lang
// wie das letzte Bild gekostet hat, höchstens 0,25 s. Ab dem Beginn gemessen wäre sie bei Bildern über 7 ms schon um.
double showcase_frame_seconds(double last_frame_cost_seconds);

// Was mit einem Ereignis des echten Fensters geschieht (nicht mit den Ereignissen des Skripts oder der Testschalter,
// die gehen am Fenster vorbei in die Eingabe).
enum class ShowcaseInput : uint8_t {
    Pass,    // an die Engine: Schließen, Fokus, Größe
    Drop,    // Maus, Tasten, Text: ändert den Lauf nicht
    Quit,    // Esc: beenden
    Faster,  // "+" (auch Ziffernblock)
    Slower,  // "-" (auch Ziffernblock)
};
// sound: mit Ton gibt es keine Tempotasten (Handbuch 31), sie fallen dann wie alle Tasten weg. Gezählt wird der Druck
// ohne Wiederholbit (Event::repeat), ein Antippen geht nicht verloren und gehaltene Taste springt nicht.
ShowcaseInput showcase_input(const platform::Event& e, bool sound);

class Showcase {
public:
    struct Options {
        bool sound = false;
        bool hold = false;
        int speed = 1;  // wie LoopConfig::speed, 0 = max
    };
    explicit Showcase(Options options) : options_(options), speed_(options.speed) {}

    int speed() const { return speed_; }
    // Taste des echten Fensters auswerten: bei Faster und Slower die neue Stufe (nur wenn sie sich ändert), sonst
    // nichts.
    std::optional<int> on_input(ShowcaseInput in);

    // Einsatz und Schritt der Einblendung ("C1M2"; Schritt aus dem Befehl "step" der Routen).
    void set_mission(std::string name) { mission_ = std::move(name); }
    void set_step(std::string text) { step_ = std::move(text); }
    const std::string& mission() const { return mission_; }

    // Das Ende des Laufs ist da (das Skript hat quit gerufen): Einblendung "fertig", Selbstende nach 10 s (mit hold
    // nie). Der erste Aufruf zählt. now in echten Sekunden.
    void finish(double now, int exit_code);
    bool finished() const { return finished_; }
    bool quit_due(double now) const { return finished_ && !options_.hold && now - finished_at_ >= kShowcaseEndSeconds; }

    // Zeilen der Einblendung. helps: Zahl der Hilfen (app/help_counter.h).
    std::vector<std::string> overlay(int helps) const;

private:
    Options options_;
    int speed_ = 1;
    std::string mission_, step_;
    bool finished_ = false;
    double finished_at_ = 0.0;
    int exit_code_ = 0;
};

// Logische Fläche, auf die die Einblendung zeichnet.
struct ShowcaseArea {
    int width = 0;
    int height = 0;
    bool top_right = false;  // Videoaufnahme: oben rechts und mit der Fläche vergrößert
};

// Einblendung unten links über dem Zeiger (Ebene 940, die des internen Menüs liegt mit 950 darüber). Zeichnet nichts
// bei leerer Liste.
void draw_showcase_lines(ui::Canvas& canvas, const ui::TextRenderer& text, std::span<const std::string> lines,
                         const ShowcaseArea& area);

}  // namespace restta::app
