// Zeitmarken im Log, Ersatz für die [BTPROFILE]-Marken des Originals: profile_clock_reset 0x534bf0 (Bezug auf jetzt)
// und profile_checkpoint 0x534c10 (Text, Gesamtzeit, Zeit seit der letzten Marke, Anteil). Belege:
// src/re/game/profile.cpp, docs/engine/start-schleife.md 3.2 und 3.6.6.
//
// Abweichungen vom Original (start-schleife.md 3.12):
// - ABWEICHUNG: Zeit über platform::now_seconds (double, monoton) statt timeGetTime und float; kein TSC (profile_init
//   0x534800 misst ihn, die Division bei 0x5348a3 läuft auf schnellen CPUs über).
// - ABWEICHUNG: Die Marken stehen immer im Log (Stufe Info). Im Original schreibt sie bt_log nur mit "debuglog".
// - ABWEICHUNG: Ist die Gesamtzeit 0 (Marke direkt nach reset), ist der Anteil 0 statt 0/0 (im Original NaN).
//
// Kein globaler Zustand: der Besitzer (app::Engine) hält eine Instanz.
#pragma once

#include "core/log.h"

#include <string>
#include <string_view>

namespace restta {

// Zeile einer Marke wie 0x534c10: "[BTPROFILE]: [<text>]-> ET=[<gesamt s>], DT=[<seit letzter Marke s>], %<anteil>",
// Zahlen mit %f (sechs Nachkommastellen) wie im Original.
std::string format_checkpoint(std::string_view text, double total_seconds, double delta_seconds);

class Profiler {
public:
    using NowFn = double (*)();
    // now: Zeitquelle in Sekunden (Tests geben eine eigene); nullptr = platform::now_seconds. Startet mit reset().
    explicit Profiler(NowFn now = nullptr);

    // Bezug für Gesamtzeit und letzte Marke auf jetzt (profile_clock_reset 0x534bf0; im Original aus profile_init
    // 0x534800 in engine_init und noch einmal vor der Marke "START" in game_init 0x401e70).
    void reset();
    // Marke mit printf-Text ins Log (Stufe Info). Gibt die Zeile zurück (ohne Zeitstempel des Logs).
    std::string checkpoint(const char* fmt, ...) RESTTA_PRINTF(2, 3);

    double total() const;             // Sekunden seit reset()
    double since_checkpoint() const;  // Sekunden seit der letzten Marke bzw. reset()

private:
    NowFn now_;
    double start_ = 0.0;
    double last_ = 0.0;
};

}  // namespace restta
