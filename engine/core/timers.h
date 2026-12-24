// Zeitgeber: alle N Ticks bzw. alle N Millisekunden eine Nachricht an einen Task.
// Belege: timers_update 0x5376d0 (Art 8, Periode in Frames), timers_ms_update 0x5377d0 (Art 6, Periode in ms,
// Überhang-Flag), docs/engine/start-schleife.md 3.6.
//
// Im Neubau zählen Tick-Zeitgeber feste 30-Hz-Ticks statt Bilder (architektur.md, Zeit).
// Umsetzung: Paket w2-kern (timers.cpp). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include "core/tasks.h"

#include <cstdint>
#include <memory>

namespace restta {

enum TimerFlags : uint32_t {
    TimerRepeat = 1,  // nach dem Auslösen wieder aufziehen, sonst einmalig
    TimerCarry = 2,   // Überhang in die nächste Periode mitnehmen (nur ms-Zeitgeber)
    TimerPaused = 8,  // zählt nicht
};

class FrameTimers {
public:
    FrameTimers();
    ~FrameTimers();
    FrameTimers(const FrameTimers&) = delete;
    FrameTimers& operator=(const FrameTimers&) = delete;
    FrameTimers(FrameTimers&&) = delete;
    FrameTimers& operator=(FrameTimers&&) = delete;
    // Alle period Ticks Msg::FrameTimer an target. Rückgabe: Griff (> 0) zum Löschen.
    uint32_t add(TaskId target, uint32_t period, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void set_paused(uint32_t handle, bool paused);
    // Einmal je Tick. ticks_in_period geht als Wert b mit (wie time_now 0x533ef0).
    // Zeitgeber dürfen sich im eigenen Rückruf löschen.
    void update(TaskKernel& k, uint32_t ticks_in_period);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class MsTimers {
public:
    MsTimers();
    ~MsTimers();
    MsTimers(const MsTimers&) = delete;
    MsTimers& operator=(const MsTimers&) = delete;
    MsTimers(MsTimers&&) = delete;
    MsTimers& operator=(MsTimers&&) = delete;
    uint32_t add(TaskId target, uint32_t period_ms, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void set_paused(uint32_t handle, bool paused);
    // elapsed_ms: Zeit seit dem letzten Aufruf; total_ms geht als Wert b mit.
    void update(TaskKernel& k, uint32_t elapsed_ms, uint64_t total_ms);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta
