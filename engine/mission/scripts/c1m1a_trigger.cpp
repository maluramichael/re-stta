// Missionsskript C1M1A: the events of fn_4e7bd0 (one bit per event: dialogues SS1 to SS14, modes, popup targets,
// victory). The rest of the script is in c1m1a.cpp, the flow and evidence in the head of c1m1a.h.
#include "mission/scripts/c1m1a.h"

#include "mission/scripts/script_support.h"

#include <array>

namespace restta::mission::scripts {

// Event that only plays a dialogue (log_flag_send): log line, bits kept, dialogue number.
struct C1m1aPlayEvent {
    uint32_t bit;
    std::string_view line;
    uint32_t keep;
    int number;
};

namespace {

constexpr std::array<C1m1aPlayEvent, 12> kPlayEvents{{
    {kBitSs1, "C1M1A: Play SS1 dialogue", 0xffffffffu, 1},     // 0x57b1f8
    {kBitSs2, "C1M1A: Play SS2 dialogue", 0xbfffffffu, 2},     // 0x57b1dc
    {kBitSs4, "C1M1A: Play SS4 dialogue", 0xbfffffffu, 4},     // 0x57b1c0
    {kBitSs5, "C1M1A: Play SS5 dialogue", 0xbfffffffu, 5},     // 0x57b1a4
    {kBitSs7, "C1M1A: Play SS7 dialogue", 0xbfffffffu, 7},     // 0x57b188
    {kBitSs8, "C1M1A: Play SS8 dialogue", 0xbfffffffu, 8},     // 0x57b16c
    {kBitSs9, "C1M1A: Play SS9 dialogue", 0xefffffffu, 9},     // 0x57b134
    {kBitSs10, "C1M1A: Play SS10 dialogue", 0xefffffffu, 10},  // 0x57b150
    {kBitSs11, "C1M1A: Play SS11 dialogue", 0xffffffffu, 11},  // 0x57b118
    {kBitSs12, "C1M1A: Play SS12 dialogue", 0xffffffffu, 12},  // 0x57b0fc
    {kBitSs13, "C1M1A: Play SS13 dialogue", 0xffffffffu, 13},  // 0x57b0e0
    {kBitSs14, "C1M1A: Play SS14 dialogue", 0xffffffffu, 14},  // 0x57b094
}};

}  // namespace

// Ereignisse (0x4e7bd0)

void C1m1aScript::log_play(ScriptHost& host, const C1m1aPlayEvent& event) {
    host.log(event.line);
    bits_ = (bits_ & event.keep) | event.bit;
    play(host, event.number);
    timer_ = 0.0f;
}

void C1m1aScript::trigger(ScriptHost& host, uint32_t ev) {
    for (const C1m1aPlayEvent& p : kPlayEvents) {
        if (p.bit != ev) continue;
        log_play(host, p);
        return;
    }
    switch (ev) {
        case kBitStopIssuedSs4:
        case kBitStopIssuedSs5:
        case kBitStopIssuedSs7:
            stop_issued(host, ev);
            return;
        case kBitStealth:
            host.log("C1M1A: Stealth mode");  // 0x57b04c
            bits_ |= kBitStopped | kBitStealth;
            return;
        case kBitAggressive:
            host.log("C1M1A: Aggressive mode");  // 0x57b004
            bits_ |= kBitStopped | kBitAggressive;
            return;
        case kBitBerserk:
            host.log("C1M1A: Berserk mode");  // 0x57afc8
            bits_ |= kBitStopped | kBitBerserk;
            return;
        case kBitPopup1:
        case kBitPopup2:
            popups(host, ev);
            return;
        case kBitCompleted:
            host.log("C1M1A: Mission completed");  // 0x57af88
            bits_ |= kBitCompleted;
            host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1 an den Einsatz
            objective_ = 10;
            timer_ = 0.0f;
            return;
        default:
            return;  // das Original liefert nur einen Rückgabewert
    }
}

// Stop issued at SS4, SS5 or SS7: dialogue SS3 and the stop exam.
void C1m1aScript::stop_issued(ScriptHost& host, uint32_t ev) {
    int objective = 7;
    if (ev == kBitStopIssuedSs4) {
        host.log("C1M1A: Play SS3 dialgoue. Stop issued (SS4)");  // 0x57b0b0 (Schreibfehler wie im Original)
        objective = 3;
    } else if (ev == kBitStopIssuedSs5) {
        host.log("C1M1A: Play SS3 dialgoue. Stop issued (SS5)");  // 0x57b064
        objective = 5;
    } else {
        host.log("C1M1A: Play SS3 dialgoue. Stop issued (SS7)");  // 0x57b01c
    }
    bits_ = (bits_ & 0xbfffffffu) | kBitStopCheck | ev;
    play(host, 3);
    show_objective(host, objective);
    if (ev == kBitStopIssuedSs5)
        signal(host, kSignalPopTarget241,
               {.a = c1m1a_values().poptarget_blue, .b = 1});  // send_241_to_computer_type_4e8b50
    timer_ = 0.0f;
}

// Popup targets 1 up (red) or 2 down (blue).
void C1m1aScript::popups(ScriptHost& host, uint32_t ev) {
    const C1m1aValues& v = c1m1a_values();
    if (ev == kBitPopup1) {
        host.log("C1M1A: PopUp targets 1 activated");  // 0x57afe0
        bits_ |= kBitPopup1 | kBitPopup1Active;
        signal(host, kSignalPopTarget23b, {.a = v.poptarget_red, .b = 1});  // send_23b_to_computer_type_4e8ae0
    } else {
        host.log("C1M1A: PopUp targets 2 deactivated");  // 0x57afa4
        bits_ |= kBitPopup2 | kBitPopup2Done;
        signal(host, kSignalPopTarget241, {.a = v.poptarget_blue});
        signal(host, kSignalPopTarget23b, {.a = v.poptarget_blue});
    }
    timer_ = 0.0f;
}

}  // namespace restta::mission::scripts
