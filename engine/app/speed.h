// Speed-Modus (Paket w9-zeitraffer, Entscheidungen 13.41 bis 13.43, Handbuch 29): die Regeln ohne Fenster und Uhr,
// die Schleife (app/tick_runner), Debug-Schnittstelle (app/debug_console) und Debug "state" gemeinsam brauchen.
//
// Speed-Modus heißt: Zeitraffer (--speed N, N Ticks je 1/30 s, 0 so viele wie möglich) oder kopflos (--headless). Ohne
// beides gilt nichts davon. Im Speed-Modus
//   - laufen Skript, Live-Kanal und geplante Eingaben je Tick statt je Bild (LoopConfig::after_tick);
//   - wird kopflos nur gezeichnet, wenn ein Befehl oder --shot-tick ein Bild braucht (LoopConfig::draw_wanted), mit
//     Fenster höchstens etwa 30 Bilder je Sekunde echter Zeit; immer mit alpha 1 (Zustand nach dem letzten Tick);
//   - reicht ein einzelnes Bild für eine Aufnahme: Zwischenbilder, Animation und HUD hängen nur an Ticks, es gibt
//   keinen
//     Zustand, der erst über mehrere gezeichnete Bilder entsteht (nfsu zeichnet dafür 4 Bilder, Handbuch 29).
//
// Zeitquelle (Karte 3472, Entscheidung 13.76): Die Schleife besitzt die eine restta::TimeSource (app/tick_runner), ein
// Schritt je gelaufenem Tick, auch im Zeitraffer. Der Ton läuft im Zeitraffer nicht schneller mit (das Gerät spielt in
// echter Zeit); darum richtet ein Sprung beim Ende eines Zeitraffers alle Zuhörer neu aus. Hier stehen die Helfer, die
// Schleife, Ton und Film dafür gemeinsam brauchen.
#pragma once

#include "core/debug_commands.h"
#include "core/time_source.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace restta::app {

// ---------------------------------------------------------------- Zeitquelle

// Grund eines Sprungs als Wort für Log und Debug "time".
std::string_view jump_reason_name(JumpReason why);

// Anmeldung an der Zeitquelle mit Abmeldung beim Zerstören (wie debug::Registration). Die Zeitquelle muss länger leben
// als die Anmeldung.
class JumpSubscription {
public:
    JumpSubscription() = default;
    JumpSubscription(TimeSource& source, TimeSource::Listener fn)
        : source_(&source), id_(source.on_jump(std::move(fn))) {}
    JumpSubscription(JumpSubscription&& other) noexcept
        : source_(std::exchange(other.source_, nullptr)), id_(other.id_) {}
    JumpSubscription& operator=(JumpSubscription&& other) noexcept {
        if (this != &other) {
            reset();
            source_ = std::exchange(other.source_, nullptr);
            id_ = other.id_;
        }
        return *this;
    }
    JumpSubscription(const JumpSubscription&) = delete;
    JumpSubscription& operator=(const JumpSubscription&) = delete;
    ~JumpSubscription() { reset(); }

    void reset() {
        if (source_) source_->remove_listener(id_);
        source_ = nullptr;
    }

private:
    TimeSource* source_ = nullptr;
    TimeSource::ListenerId id_ = 0;
};

// ---------------------------------------------------------------- Speed-Modus

// Längste Strecke, die die Schleife im Speed-Modus am Stück rechnet, bevor sie wieder Nachrichten holt (und mit Fenster
// zeichnet).
inline constexpr double kSpeedSlice = 1.0 / 30.0;
// Ticks je Durchlauf bei Faktor 0, wenn der TickRunner keine Uhr hat (Tests).
inline constexpr int kUnclockedBatch = 64;
// Wartet ein Befehl auf etwas, das erst beim Zeichnen entsteht (waitfor text|ui), kommt alle so viele Ticks ein
// Bild.
inline constexpr int kWatchPictureTicks = 5;

constexpr bool is_speed_mode(int speed, bool headless) {
    return speed != 1 || headless;
}

// Schlusszeile eines Laufs im Speed-Modus: "x s Spielzeit in y s" (Ticks durch tick_hz gegen echte Zeit).
std::string speed_summary(uint64_t ticks, double tick_hz, double seconds);
// Zeilen für den Debug-Befehl "state": im Speed-Modus "speed: N" und "kopflos: ja|nein", sonst leer. Die Integration
// hängt das in Engine::debug_state_text (app/debug_engine.cpp) an.
std::string speed_state_text(int speed, bool headless);

// ---------------------------------------------------------------- Welcher Befehl braucht ein Bild?

enum class PictureNeed : uint8_t {
    None,   // liest nur Zustand der Logik (simhash, wait, waitfor log, order ...)
    Once,   // liest das gezeichnete Bild oder die gezeichnete Ansicht: vorher ein frisches Bild (shot, texts, ui ...)
    Input,  // Eingabe: vorher ein Bild und, solange sie läuft, nach jedem Tick eines (die Gesten der Maus rechnen mit
            // der zuletzt gezeichneten Ansicht, click, drag, key)
    Watch,  // wartet auf etwas aus dem Bild: vorher ein Bild, dann alle kWatchPictureTicks (waitfor text|ui; state
            // und log nur auf das, was erst beim Zeichnen entsteht: Kamera, Ladebildschirm, Bildzähler)
};

// name klein geschrieben wie aus debug::parse_line.
PictureNeed picture_need(std::string_view name, const debug::Args& args);

// Das nächste Stück eines Skripts, das auf einmal an den Abarbeiter geht: eine Zeile, oder ein ganzer Block der
// Ablaufsteuerung (repeat, while, if ... end, core/debug_script.h), weil dessen Zeilen zusammen vorliegen müssen.
struct ScriptChunk {
    size_t lines = 0;      // Zahl der Zeilen (mindestens 1, solange first im Skript liegt)
    bool command = false;  // false: Leerzeile oder Kommentar
    bool block = false;
    // Bei einem Block: Once, wenn irgendeine Zeile oder Bedingung darin ein Bild braucht (dann bekommt der ganze Block
    // nach jedem Tick eines), sonst None.
    PictureNeed need = PictureNeed::None;
};
ScriptChunk next_chunk(std::span<const std::string> lines, size_t first);

}  // namespace restta::app
