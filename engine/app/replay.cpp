// Aufzeichnung und Wiederholung der Eingabe (Kopf in replay.h). Platzhalter der Vorbereitung von Welle 9: nimmt nichts
// auf, gibt jeden Takt unverändert weiter, --replay scheitert mit Fehler. Umsetzung w9-schnappschuss.
#include "app/replay.h"

#include <utility>

namespace restta::app {

Result<InputLog> parse_input_log(std::string_view /*text*/) {
    return Error{"Eingabeaufzeichnung: noch nicht umgesetzt (w9-schnappschuss)"};
}

std::string format_input_log(const InputLog& /*log*/) { return {}; }

ReplayControl::ReplayControl(const CommandLine& cl, Links links) : cl_(cl), links_(std::move(links)) {}

Status ReplayControl::load() {
    if (cl_.replay_path.empty()) return Ok{};
    return Error{"--replay: noch nicht umgesetzt (w9-schnappschuss)"};
}

const InputLogHeader* ReplayControl::replay_header() const { return replay_ ? &replay_->header : nullptr; }

void ReplayControl::mission_started(const InputLogHeader& header) {
    record_ = InputLog{};
    record_.header = header;
    in_mission_ = true;
    mission_tick_ = 0;
}

void ReplayControl::mission_ended() { in_mission_ = false; }

input::InputFrame ReplayControl::filter(const input::InputFrame& sampled, bool /*in_mission*/, uint64_t /*tick*/) {
    return sampled;
}

bool ReplayControl::replaying() const { return false; }

void ReplayControl::register_debug(debug::Registry& /*reg*/) {}

}  // namespace restta::app
