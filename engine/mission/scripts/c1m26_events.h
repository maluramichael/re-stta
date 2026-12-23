// Gemeinsame Ereignisse der Skripte C1M2 bis C1M6 seit Welle 10 (game/events.h, Entscheidung 13.73): Binden an eine
// laufende Sequenz (C1M4 Transporter, table_entry_by_name_51bb70, mitransport_reset_4b6620; C1M5 Darsteller,
// c1m5_ss2_on_message_502480) und Nachrichten an die Wanzenlöcher einer Datei-id (die Skripte suchen sie mit 0x34e,
// z.B. computer_state2_send_35b_4b8030, collect_type_22_by_34e_4e3430).
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/bughole_messages.h"
#include "mission/script.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace restta::mission::scripts {

// Note of the node from a mark "node:<note>" (0x913, MissionController); empty for any other text.
inline std::string_view c1_node_note(std::string_view text) {
    if (text.size() <= kSignalNodePrefix.size() || !text.starts_with(kSignalNodePrefix)) return {};
    return text.substr(kSignalNodePrefix.size());
}

// Nachrichten an die Löcher als BugholeControl::b (Nummern wie in entry_b5_message_439d20).
inline constexpr int32_t kC1HoleUnitAtHole = 0x113;  // value = Typ der neuen Einheit am Loch (UNIMAN, L_4e3124)
inline constexpr int32_t kC1HoleActivate = 0x342;
inline constexpr int32_t kC1HoleWake = 0x344;
inline constexpr int32_t kC1HoleDormant = 0x358;  // value != 0: schläft, 0: wach ohne Ausbruch
inline constexpr int32_t kC1HoleImmune = 0x35b;   // value != 0: nimmt keinen Schaden
inline constexpr int32_t kC1HoleRetreat = 0x35c;  // die Bugs des Lochs zurück zum Loch

enum class BindingKind : uint8_t { Attach, Detach };

// Darsteller einer laufenden Sequenz: sequence = Kennung (SequenceStart a), actor = Index des Darstellers in der
// Klassentabelle.
struct SequenceBinding {
    int32_t sequence = 0;
    int32_t actor = 0;
    game::units::UnitId unit = game::units::kNoUnit;
};

// how: SequenceAttach oder SequenceDetach. Dazu die alte Marke old_mark mit denselben Feldern: Der Abspieler liest bis
// zur Integration nur sie (die zweite Meldung entfällt mit der Integration von Welle 10).
inline void send_sequence_binding(game::EventQueue& events, BindingKind how, std::string_view old_mark,
                                  const SequenceBinding& binding) {
    game::GameEvent e;
    e.kind = how == BindingKind::Attach ? game::EventKind::SequenceAttach : game::EventKind::SequenceDetach;
    e.a = binding.sequence;
    e.b = binding.actor;
    e.unit = binding.unit;
    game::GameEvent mark = e;
    mark.kind = game::EventKind::ScriptSignal;
    mark.text = std::string(old_mark);
    events.push(std::move(e));
    events.push(std::move(mark));
}

// BugholeControl an die Löcher der Datei-id: message.what = Modus 0 bis 2 (Nachricht 0x353) oder die Nummer der
// Nachricht (kC1Hole...), message.value = erster Wert der Nachricht (Leser mission/bugholes, w10-wanzenloecher).
inline void send_bughole_control(game::EventQueue& events, int32_t file_id, const HoleMessage& message) {
    game::GameEvent e;
    e.kind = game::EventKind::BugholeControl;
    e.a = file_id;
    e.b = message.what;
    e.value = message.value;
    e.pos = message.pos;
    events.push(std::move(e));
}

}  // namespace restta::mission::scripts
