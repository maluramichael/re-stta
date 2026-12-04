// Platzhalter aus der Vorbereitung von Welle 8 (mission/sequence_player.h). Paket w8-sequenzen ersetzt diese Datei.
// Bis dahin endet jede gestartete Sequenz im selben Tick (Logzeile "Sequenz übersprungen", wie die Filme vor dem
// Filmspieler), damit Skripte, die auf das Ende warten, weiterlaufen.
#include "mission/sequence_player.h"

#include "core/log.h"

#include <utility>

namespace restta::mission {

struct SequencePlayer::Impl {
    game::units::UnitList& units;
    game::EventQueue& events;
    Loader loader;
    Hooks hooks;
    uint64_t cursor = 0;
    debug::Registration reg;
};

SequencePlayer::SequencePlayer(game::units::UnitList& units, game::EventQueue& events, Loader loader, Hooks hooks)
    : impl_(std::make_unique<Impl>(Impl{units, events, std::move(loader), std::move(hooks), events.next_seq(), {}})) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

SequencePlayer::~SequencePlayer() = default;

void SequencePlayer::tick(double seconds) {
    (void)seconds;
    std::vector<game::GameEvent> ended;
    impl_->events.read(impl_->cursor, [&](const game::GameEvent& e) {
        if (e.kind != game::EventKind::SequenceStart) return;
        log::info("Sequenz übersprungen (Abspieler fehlt): %s (Kennung %d)", e.text.c_str(), e.a);
        if (e.b & game::kSequenceLoop) return;
        game::GameEvent out;
        out.kind = game::EventKind::SequenceEnded;
        out.a = e.a;
        out.text = e.text;
        ended.push_back(std::move(out));
    });
    for (game::GameEvent& e : ended) impl_->events.push(std::move(e));
    impl_->cursor = impl_->events.next_seq();
}

std::vector<SequencePlayer::Running> SequencePlayer::running() const { return {}; }

void SequencePlayer::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(
        registry, registry.add("sequences", "sequences: laufende Skriptsequenzen (Kennung, Pfad, Zeit, Länge)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

std::vector<std::string> SequencePlayer::debug_lines() const {
    return {"sequenzen: 0", "abspieler: platzhalter"};
}

}  // namespace restta::mission
