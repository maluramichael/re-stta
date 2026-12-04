// Platzhalter aus der Vorbereitung von Welle 8 (mission/retrieval.h). Paket w8-rueckholung ersetzt diese Datei. Bis
// dahin merkt sich die Rückholung nur die Zonen aus RetrievalZone und gibt "call retrieval" nie frei.
#include "mission/retrieval.h"

#include "core/log.h"

#include <utility>

namespace restta::mission {

struct Retrieval::Impl {
    game::units::UnitList& units;
    game::EventQueue& events;
    Hooks hooks;
    uint64_t cursor = 0;
    std::vector<RetrievalZone> zones;
    debug::Registration reg;
};

Retrieval::Retrieval(game::units::UnitList& units, game::EventQueue& events, Hooks hooks)
    : impl_(std::make_unique<Impl>(Impl{units, events, std::move(hooks), events.next_seq(), {}, {}})) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

Retrieval::~Retrieval() = default;

void Retrieval::tick(double seconds) {
    (void)seconds;
    impl_->events.read(impl_->cursor, [&](const game::GameEvent& e) {
        if (e.kind != game::EventKind::RetrievalZone) return;
        if (static_cast<RetrievalAction>(e.a) == RetrievalAction::Create) {
            RetrievalZone z;
            z.index = static_cast<int>(impl_->zones.size());
            z.note = e.text;
            z.position = e.pos;
            z.flags = static_cast<uint32_t>(e.b);
            impl_->zones.push_back(std::move(z));
        }
        log::info("Rückholzone %s: Aktion %d ohne Umsetzung (Platzhalter)", e.text.c_str(), e.a);
    });
}

bool Retrieval::call_enabled() const { return false; }

int Retrieval::strike_team_outside() const {
    int n = 0;
    impl_->units.for_each([&](const game::units::Unit& u) {
        if (u.alive() && u.has(game::units::UnitStrikeTeam) && !u.has(game::units::UnitHidden)) ++n;
    });
    return n;
}

std::span<const RetrievalZone> Retrieval::zones() const { return impl_->zones; }

void Retrieval::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(
        registry, registry.add("retrieval", "retrieval: Rückholzonen, Ruf frei, Strike-Team draußen",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

std::vector<std::string> Retrieval::debug_lines() const {
    std::vector<std::string> out;
    out.push_back("zonen: " + std::to_string(impl_->zones.size()));
    for (const RetrievalZone& z : impl_->zones) out.push_back("zone " + std::to_string(z.index) + " notiz=" + z.note);
    out.push_back(std::string("ruf_frei: ") + (call_enabled() ? "ja" : "nein"));
    out.push_back("draußen: " + std::to_string(strike_team_outside()));
    return out;
}

}  // namespace restta::mission
