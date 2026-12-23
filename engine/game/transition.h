// Übergangsbildschirm, Task 0x3b (Handler entry_3b_message_52c400, Klasse eingetragen von register_entry_3b_52c3a0
// mit Flag 8 und 0x234 Byte Daten). Nur das Protokoll (docs/engine/start-schleife.md 3.9); Aufbau und Aussehen
// (Interface/Interface.b2d, Zeichenrückruf 0x52c760) gehören der Oberfläche, die den Zustand über transition_state
// liest.
//
// Ablauf mit der Wurzel (3.7, 3.9):
//   Create(a = Herkunft, b = Ergebnis)  Blende auf 1.0 in 0.4 s, Rückmeldung an sich selbst mit x = 0
//   FadeDone, x = 0                     TransitionShown(Herkunft, Ergebnis) an den Elter (der legt den neuen Zustand
//   an) TransitionNext vom Elter            Blende auf 0.0 in 0.4 s, Rückmeldung mit x = 1 FadeDone, x = 1
//   TransitionNext(Herkunft, Ergebnis) an den Elter, dann finish(self, 0)
#pragma once

#include "core/tasks.h"
#include "core/timers.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

namespace restta::game {

inline constexpr TaskClass kTransitionClass = 0x3b;
// Dauer von Ein- und Ausblenden (0x3ecccccd in 0x52c400 und 0x4025f0).
inline constexpr float kTransitionFadeSeconds = 0.4f;
// Platz je Textzeile im Original (strncpy mit 0x100 nach +0x20 bzw. +0x120).
inline constexpr size_t kTransitionTextSize = 256;

// Zustand (Datenblock 0x234 Byte, beim Anlegen genullt).
struct TransitionState {
    int64_t origin = 0;    // +0x18: a aus Create, Klasse des Vorgängers (0x22, 4, 0xfb)
    int64_t result = 0;    // +0x1c: b aus Create, Ergebnis des Vorgängers
    float elapsed = 0.0f;  // +0x14: Laufzeit in Sekunden (Art 8 addiert die Tickdauer)
    std::string text1;     // +0x20  (TransitionText1)
    std::string text2;     // +0x120 (TransitionText2)
    int64_t text_arg = 0;  // +0x220: b der letzten Textnachricht (Bedeutung beim UI-Nachbarn)
    int64_t style = 0;     // +0x224: TransitionStyle (0x111a; die Wurzel setzt 1 bzw. 2 bei Einsatz-Ergebnis 3 bzw. 2)
    int64_t flag_a = 0;    // +0x228: TransitionFlagA (0x1117)
    int64_t flag_b = 0;    // +0x22c: TransitionFlagB (0x1118), gelesen mit TransitionFlagBGet (0x1119)
};

struct TransitionServices {
    FrameTimers* timers = nullptr;              // Zeitgeber jeden Tick
    std::function<float()> tick_seconds;        // Dauer eines Ticks (Original frame_seconds_get)
    std::function<TaskId()> fade;               // die Blende (Global 0x5b1bb0)
    std::function<void()> close_sound_streams;  // sound_stream_close_all_4f5230 beim Anlegen
};

// Nachrichten (Handler 0x52c400):
//   Create             Zeitgeber, Laufzeit 0, Herkunft und Ergebnis merken, Tonströme schließen, Text 1 leeren
//                      (0x1115 mit "" und b = -1 an sich selbst), Blende ein (fade_start(self, 0, 0, 1.0, 0.4))
//   Destroy            Zeitgeber weg
//   FrameTimer         Laufzeit += Tickdauer
//   FadeDone           a = x der Blende: 1 -> TransitionNext an den Elter und Ende; sonst TransitionShown an den Elter
//   TransitionNext     Blende aus (fade_start(self, 1, 0, 0.0, 0.4))
//   TransitionText1/2  data = std::string, b nach text_arg
//   TransitionFlagA/B  setzen auf a, Rückgabe alter Wert;  TransitionFlagBGet: flag_b;  TransitionStyle: style = a
// Nicht nachgebildet, weil sie der Oberfläche und Eingabe gehören: Ansicht und Zeichenrückruf, Interface.b2d,
// 0x404300(1), 0x47a170(0) und swap_5b1cd4_47a540(0) nach +0x230 (vermutet Eingabe sperren).
// Zeitgeber nur bei Destroy abmelden, nicht im Destruktor (wie FadeTask): beim Abbau des Kerns kann FrameTimers schon
// weg sein.
class TransitionTask : public Task {
public:
    explicit TransitionTask(TransitionServices services);
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override;
    const TransitionState& state() const { return state_; }

private:
    void on_create(TaskKernel& k, const MsgArgs& args);
    void on_fade_done(TaskKernel& k, const MsgArgs& args);

    TransitionServices services_;
    TransitionState state_;
    uint32_t timer_ = 0;
};

void register_transition_class(TaskKernel& k, TransitionServices services);

// Helfer (sofort zugestellt wie send_1115_to_5b191c_52c990 usw.).
void transition_set_text1(TaskKernel& k, TaskId t, std::string_view text, int64_t arg);
void transition_set_text2(TaskKernel& k, TaskId t, std::string_view text, int64_t arg);
int64_t transition_swap_flag_a(TaskKernel& k, TaskId t, int64_t value);
int64_t transition_swap_flag_b(TaskKernel& k, TaskId t, int64_t value);
void transition_set_style(TaskKernel& k, TaskId t, int64_t style);
// Zustand für die Oberfläche; nullptr, wenn t kein lebender Übergang ist.
const TransitionState* transition_state(const TaskKernel& k, TaskId t);

}  // namespace restta::game
