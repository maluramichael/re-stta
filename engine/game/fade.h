// Blende: eine Logik, zwei Nutzer (docs/engine/architektur.md 5). Der Blende-Task 0x3a ("Transition controller",
// Handler fadeblank_message_403b00) nutzt sie für Übergänge zwischen den großen Zuständen, der ScreenManager der
// Oberfläche für Wechsel zwischen Bildschirmen. Verhalten: docs/engine/start-schleife.md 3.8.
//
// Die Blende zeichnet nicht selbst. fade_overlay_alpha liefert die Deckkraft des schwarzen Bildes
// (sprites/effects/fadeblank.ppm, kFadeImagePath); gezeichnet wird über einen Zeichner (app::MainLoop::add_draw) und
// den Renderer als letzte Ebene. Die Blende bewegt sich in ganzen Ticks wie im Original, ohne Zwischenbilder
// (architektur.md 3: Oberfläche und HUD in ganzen Ticks).
//
// Zahlen wie im Original in float: Das Original rechnet mit float bei 24 Bit Mantisse (FPU-Modus der D3D.dll), der
// Vergleich "Wert gleich Ziel" ist exakt (fcomp in 0x403c90). Mit float ergibt sich dieselbe Tickzahl.
#pragma once

#include "core/tasks.h"
#include "core/timers.h"

#include <cstdint>
#include <functional>

namespace restta::game {

inline constexpr TaskClass kFadeClass = 0x3a;
// Bild der Blende (String 0x560af8). Lädt der Zeichner, nicht die Blende.
inline constexpr const char* kFadeImagePath = "sprites/effects/fadeblank.ppm";

// Auftrag an die Blende, die vier Wörter {Modus, Ziel, x, y} aus 0x1014 (Datenblock +0x14 bis +0x20).
// Modus 0: aus (zeichnet nichts), 1: läuft, 2: gezeichnet ohne Bewegung (Setzer offen, start-schleife.md 7 Frage 14).
// notify bekommt FadeDone, wenn das Ziel erreicht ist; x und y sind freie Werte des Auftraggebers und kommen mit
// FadeDone zurück (der Übergang unterscheidet so Ein- und Ausblenden).
struct FadeRequest {
    int32_t mode = 0;
    TaskId notify;
    int64_t x = 0;
    int64_t y = 0;
};

// Zustand (Datenblock der Instanz, 0x34 Byte, beim Anlegen genullt: Klassenflag 8, 0x403aa0 und 0x5379f0).
struct FadeState {
    FadeRequest request;        // +0x14 .. +0x20
    int32_t sound_follows = 0;  // +0x24: 1 = Effekt-Lautstärke folgt dem Wert (Vergleich == 1 in 0x403c90)
    float value = 0.0f;         // +0x28: 1.0 = Bild voll sichtbar (Blende durchsichtig), 0.0 = schwarz
    float target = 0.0f;        // +0x2c
    float duration = 0.0f;      // +0x30: Sekunden für den Weg 0 bis 1
};

// Ergebnis eines Schritts.
enum class FadeStep : uint8_t {
    Idle,     // Modus nicht 1: nichts getan
    Moved,    // Wert bewegt (danach folgt die Lautstärke, fade_volume)
    Reached,  // Wert war beim Eintritt gleich dem Ziel: gestoppt, Rückmeldung fällig
};

// Rückmeldung eines Auftrags (FadeRequest ohne Modus): notify bekommt FadeDone mit a = x und b = y.
struct FadeReply {
    TaskId notify;
    int64_t x = 0;
    int64_t y = 0;
};

// Ziel und Dauer eines Auftrags in Modus 1 (Sekunden für den Weg 0 bis 1).
struct FadeMove {
    float target = 0.0f;
    float duration = 0.0f;
};

// Auftrag setzen wie 0x1014 (Handler 0x403b00, Fall 0x1014): übernimmt die vier Wörter; Ziel und Dauer nur bei
// Modus 1 (sonst bleiben sie stehen). Der Wert bleibt in jedem Fall stehen.
void fade_apply(FadeState& s, const FadeRequest& request, float target, float duration);
// Starten (Modus 1) wie input_dispatch_1014_p4_404210 und Anhalten (alles 0) wie input_dispatch_1014_zero_4041f0.
void fade_begin(FadeState& s, float target, float duration, const FadeReply& reply = {});
void fade_halt(FadeState& s);

// Ein Tick (Art 8 in 0x403c90), nur in Modus 1:
//   Wert gleich Ziel beim Eintritt: Auftrag nach *reached kopieren, anhalten (fade_halt), Reached.
//   Sonst Schritt = tick_seconds / duration, Wert um den Schritt Richtung Ziel, beim Überschießen auf das Ziel
//   klemmen, Moved. Erreicht wird das Ziel also in einem Tick, festgestellt erst im folgenden.
// Gerechnet wird wie im Original in float: tick_seconds wird vor der Teilung auf float gerundet (wie bisher an der
// Schnittstelle), die Tickzahl bleibt dieselbe.
FadeStep fade_step(FadeState& s, double tick_seconds, FadeRequest* reached = nullptr);

// Effekt-Gesamtlautstärke nach einem Schritt mit Moved: der Wert, wenn sound_follows == 1, sonst 1.0 (0x403d2c).
float fade_volume(const FadeState& s);
// Zeichnet die Blende? Nur in Modus 1 und 2 (debug_overlay_draw_403e30).
bool fade_draws(const FadeState& s);
// Deckkraft des schwarzen Bildes: (1 - value) * 255 abgeschnitten (__ftol, & 0xff) in Modus 1 und 2, sonst 0.
// Farbe im Original: (alpha << 24) | 0xffffff über fadeblank.ppm, vollflächig.
uint8_t fade_overlay_alpha(const FadeState& s);

// --- Task 0x3a ---

// Was der Blende-Task von außen braucht.
struct FadeServices {
    FrameTimers* timers = nullptr;              // Zeitgeber jeden Tick (timer_add_537610(self, 1, 0, 1))
    std::function<float()> tick_seconds;        // Dauer eines Ticks (Spiel-Uhr; Original frame_seconds_get)
    std::function<void(float)> set_sfx_volume;  // sound_set_sfx_master_volume_4f5720
    std::function<void()> reload_image;         // GraphicsReload: fadeblank.ppm neu laden (Renderertabelle +0x7c)
    std::function<void(TaskId)> announce;       // beim Anlegen: "die" Blende (Global 0x5b1bb0)
};

// Nachrichten (Handler 0x403b00):
//   Create        Zeitgeber, fade_halt, sound_follows = 1 (0x404250), GraphicsReload an sich selbst
//   Destroy       Zeitgeber weg
//   FrameTimer    fade_step; Reached: FadeDone an notify (falls gesetzt), a = x, b = y, data = FadeRequest (Kopie
//                 vor dem Anhalten, Modus also 1); Moved: Lautstärke
//   GraphicsReload reload_image
//   FadeGet       eigene Id, gepackt (pack_task_id)
//   FadeSet       data = FadeCommand (fade_apply)
//   FadeActive    Modus
//   FadeSoundSet  sound_follows = a;  FadeSoundGet: sound_follows
//
// Zeitgeber nur bei Destroy abmelden, nicht im Destruktor: Beim Abbau des Kerns kann FrameTimers schon weg sein;
// Zeitgeber toter Ziele räumt FrameTimers selbst auf (core/timers.cpp).
class FadeTask : public Task {
public:
    explicit FadeTask(FadeServices services);
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override;
    const FadeState& state() const { return state_; }

private:
    void on_create(TaskKernel& k);
    void on_frame_timer(TaskKernel& k);
    void on_fade_set(const MsgArgs& args);

    FadeServices services_;
    FadeState state_;
    uint32_t timer_ = 0;
};

// Nutzdaten von Msg::FadeSet (im Original zwei Blöcke: a = {Modus, Ziel, x, y}, b = {_, Zielwert, Dauer}).
struct FadeCommand {
    FadeRequest request;
    float target = 0.0f;
    float duration = 0.0f;
};

void register_fade_class(TaskKernel& k, FadeServices services);

// Helfer für Auftraggeber (sofort zugestellt wie input_dispatch):
// fade_start wie input_dispatch_1014_p4_404210(ziel, x, y, zielwert, dauer): Modus 1.
void fade_start(TaskKernel& k, TaskId fade, const FadeReply& reply, FadeMove move);
// fade_stop wie input_dispatch_1014_zero_4041f0: Modus 0, Ziel 0, x = y = 0.
void fade_stop(TaskKernel& k, TaskId fade);
// Zustand für den Zeichner; nullptr, wenn fade kein lebender Blende-Task ist.
const FadeState* fade_state(const TaskKernel& k, TaskId fade);

// TaskId als eine Zahl (Rückgabe von FadeGet): Generation oben, Index unten.
int64_t pack_task_id(TaskId id);
TaskId unpack_task_id(int64_t packed);

}  // namespace restta::game
