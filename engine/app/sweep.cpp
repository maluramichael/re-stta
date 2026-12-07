// Durchlauf aller Einsätze (app/sweep.h).
#include "app/sweep.h"

#include "core/files.h"

#include <cstdio>
#include <utility>

namespace restta::app {

namespace {

const char* outcome_text(mission::MissionOutcome o) {
    switch (o) {
        case mission::MissionOutcome::Running:
            return "läuft";
        case mission::MissionOutcome::Won:
            return "gewonnen";
        case mission::MissionOutcome::Lost:
            return "verloren";
        case mission::MissionOutcome::Aborted:
            return "abgebrochen";
        case mission::MissionOutcome::Restart:
            return "Neustart";
        case mission::MissionOutcome::LieutenantDead:
            return "Leutnant tot";
    }
    return "?";
}

}  // namespace

std::vector<SweepLevel> sweep_levels(std::span<const mission::LevelEntry> levels,
                                     std::span<const std::string_view> training) {
    std::vector<SweepLevel> out;
    out.reserve(levels.size());
    for (const mission::LevelEntry& e : levels) {
        SweepLevel l;
        l.name = std::string(e.name);
        for (const std::string_view t : training)
            if (files::iequals(t, e.name)) l.training = true;
        out.push_back(std::move(l));
    }
    return out;
}

SweepCounts count_units(const game::units::UnitList& units, const NavQuery& in_nav) {
    namespace u = game::units;
    SweepCounts c;
    if (in_nav) c.strike_in_nav = 0;
    units.for_each([&](const u::Unit& unit) {
        if (!unit.alive()) return;
        ++c.units;
        if (unit.kind == u::UnitKind::Bug) ++c.bugs;
        if (unit.side != u::Side::Human || unit.platoon_slot < 0) return;
        ++c.strike_team;
        if (in_nav && in_nav(unit.position)) ++c.strike_in_nav;
    });
    return c;
}

Sweep::Sweep(std::vector<SweepLevel> levels, int ticks_per_mission, SweepHooks hooks)
    : levels_(std::move(levels)),
      target_(ticks_per_mission >= 1 ? ticks_per_mission : kDefaultSweepTicks),
      hooks_(std::move(hooks)) {}

void Sweep::log(std::string_view line) const {
    if (hooks_.log)
        hooks_.log(line);
    else
        log::info("%.*s", static_cast<int>(line.size()), line.data());
}

void Sweep::fail(std::string_view line, int code) {
    log(line);
    state_ = State::Failed;
    code_ = code;
    if (hooks_.quit) hooks_.quit();
}

uint64_t Sweep::mission_errors() const {
    const uint64_t now = errors_now();
    return now >= errors_start_ ? now - errors_start_ : 0;
}

bool Sweep::start() {
    if (levels_.empty()) {
        fail("Durchlauf: keine Level in der Leveltabelle", kExitSweepLoadFailed);
        return false;
    }
    char line[96];
    std::snprintf(line, sizeof line, "Durchlauf: %zu Einsätze je %d Ticks", levels_.size(), target_);
    log(line);
    index_ = 0;
    state_ = State::Waiting;
    if (hooks_.select) hooks_.select(levels_[0]);
    return true;
}

void Sweep::mission_created(std::string_view level) {
    if (halted_ || state_ != State::Waiting || index_ >= levels_.size()) return;
    const SweepLevel& want = levels_[index_];
    mission_ = std::string(level);
    if (!files::iequals(level, want.name)) {
        // Darf nicht vorkommen (die Engine wählt genau diesen Level); der Lauf zählt trotzdem unter dem erwarteten.
        const std::string w = "Durchlauf: erwartet " + want.name + ", angelegt " + mission_;
        if (hooks_.log)
            hooks_.log(w);
        else
            log::warn("%s", w.c_str());
    }
    char line[160];
    std::snprintf(line, sizeof line, "Durchlauf: Start %zu/%zu %s", index_ + 1, levels_.size(), want.name.c_str());
    // Fehlerstand vor der Startzeile: Fehler dieses Einsatzes zählen ab hier (auch beim Laden).
    errors_start_ = errors_now();
    log(line);
    state_ = State::Loading;
    ticks_ = 0;
    cursor_ = 0;  // neue EventQueue je Einsatz, Kennungen ab 1
    events_ = SweepEvents{};
}

bool Sweep::tick(const game::units::UnitList& units, const game::EventQueue& events,
                 mission::MissionOutcome script_outcome, const NavQuery& in_nav) {
    if (halted_) return false;
    if (state_ == State::Loading) state_ = State::Running;  // erster Tick der Szene
    if (state_ != State::Running) return false;
    events.read(cursor_, [&](const game::GameEvent& e) {
        if (e.kind == game::EventKind::UnitDamaged) {
            ++events_.damaged;
            events_.damage += static_cast<double>(e.value);
        } else if (e.kind == game::EventKind::UnitKilled) {
            ++events_.killed;
        }
    });
    ++ticks_;
    const bool early = script_outcome != mission::MissionOutcome::Running;
    if (ticks_ < target_ && !early) return false;

    const SweepLevel& level = levels_[index_];
    char line[320];
    if (early && ticks_ < target_) {
        std::snprintf(line, sizeof line,
                      "Durchlauf: %s: Skript meldet Ausgang %s nach %d von %d Ticks, Ende mit Neustart",
                      level.name.c_str(), outcome_text(script_outcome), ticks_, target_);
        log(line);
        early_.push_back(level.name);
    }
    const SweepCounts c = count_units(units, in_nav);
    char nav[16];
    if (c.strike_in_nav >= 0)
        std::snprintf(nav, sizeof nav, "%d", c.strike_in_nav);
    else
        std::snprintf(nav, sizeof nav, "?");
    std::snprintf(line, sizeof line,
                  "Durchlauf: %s fertig, %d Ticks, Einheiten %d (Strike-Team %d, davon im Wegnetz %s), Bugs %d, "
                  "Schaden %u, Tote %u, Fehler %llu",
                  level.name.c_str(), ticks_, c.units, c.strike_team, nav, c.bugs, events_.damaged, events_.killed,
                  static_cast<unsigned long long>(mission_errors()));
    log(line);
    ++finished_;

    if (index_ + 1 < levels_.size()) {
        // Nächsten Level wählen, solange die Szene noch lebt: Der Neustart der Wurzel (Ergebnis 4) legt über den
        // Übergang von 0x22 den nächsten Einsatz an und fragt dabei MissionHost::selected_level.
        ++index_;
        state_ = State::Ending;
        if (hooks_.select) hooks_.select(levels_[index_]);
        return true;
    }
    // Nach dem letzten Level direkt beenden, ohne Neustart (sonst lüde die Wurzel ihn noch einmal).
    std::snprintf(line, sizeof line, "Durchlauf: %zu von %zu Einsätzen gelaufen", finished_, levels_.size());
    log(line);
    if (!early_.empty()) {
        std::string names;
        for (const std::string& n : early_) names += (names.empty() ? "" : ", ") + n;
        std::snprintf(line, sizeof line, "Durchlauf: davon %zu vor %d Ticks vom Skript beendet: ", early_.size(),
                      target_);
        log(std::string(line) + names);
    }
    state_ = State::Done;
    if (hooks_.quit) hooks_.quit();
    return false;
}

void Sweep::scene_closed(bool started) {
    if (halted_) return;
    char line[200];
    const char* name = index_ < levels_.size() ? levels_[index_].name.c_str() : "?";
    switch (state_) {
        case State::Ending:
            state_ = State::Waiting;  // der nächste Einsatz kommt über den Neustart der Wurzel
            return;
        case State::Loading:
        case State::Running:
            if (!started) {
                std::snprintf(line, sizeof line, "Durchlauf: Ladefehler in %s (%zu/%zu), Ende mit Exit-Code %d", name,
                              index_ + 1, levels_.size(), kExitSweepLoadFailed);
                fail(line, kExitSweepLoadFailed);
            } else {
                std::snprintf(line, sizeof line,
                              "Durchlauf: %s endete nach %d Ticks ohne Ende des Durchlaufs (%zu/%zu), Ende mit "
                              "Exit-Code %d",
                              name, ticks_, index_ + 1, levels_.size(), kExitSweepUnfinished);
                fail(line, kExitSweepUnfinished);
            }
            return;
        default:
            return;
    }
}

void Sweep::halt() {
    if (halted_) return;
    if (state_ != State::Done && state_ != State::Failed) {
        char line[128];
        std::snprintf(line, sizeof line, "Durchlauf: abgebrochen nach %zu von %zu Einsätzen (Programmende)", finished_,
                      levels_.size());
        log(line);
        state_ = State::Failed;
        code_ = kExitSweepUnfinished;
    }
    halted_ = true;
}

int Sweep::exit_code(int loop_code) const {
    if (state_ == State::Done) return loop_code;
    if (state_ == State::Failed) return code_ != 0 ? code_ : kExitSweepUnfinished;
    return kExitSweepUnfinished;
}

const char* sweep_state_name(Sweep::State s) {
    switch (s) {
        case Sweep::State::Waiting:
            return "wartet";
        case Sweep::State::Loading:
            return "lädt";
        case Sweep::State::Running:
            return "läuft";
        case Sweep::State::Ending:
            return "endet";
        case Sweep::State::Done:
            return "fertig";
        case Sweep::State::Failed:
            return "fehlgeschlagen";
    }
    return "?";
}

std::vector<std::string> Sweep::debug_lines() const {
    std::vector<std::string> out;
    char buf[160];
    out.push_back(std::string("aktiv: ") + (active() ? "ja" : "nein"));
    out.push_back(std::string("zustand: ") + sweep_state_name(state_));
    const size_t shown = index_ < levels_.size() ? index_ + 1 : levels_.size();
    std::snprintf(buf, sizeof buf, "einsatz: %zu/%zu", shown, levels_.size());
    out.push_back(buf);
    out.push_back("level: " + (index_ < levels_.size() ? levels_[index_].name : std::string("-")));
    out.push_back("ticks: " + std::to_string(ticks_));
    out.push_back("ziel_ticks: " + std::to_string(target_));
    out.push_back("fertig: " + std::to_string(finished_));
    out.push_back("fehler: " + std::to_string(mission_errors()));
    std::snprintf(buf, sizeof buf, "schaden: %u (summe %.1f)", events_.damaged, events_.damage);
    out.push_back(buf);
    out.push_back("tote: " + std::to_string(events_.killed));
    return out;
}

debug::Registry::Handle register_sweep_debug(debug::Registry& registry, std::function<const Sweep*()> sweep) {
    return registry.add("sweep", "sweep: Stand des Durchlaufs (--sweep): aktiv, einsatz i/25, level, ticks, ziel_ticks",
                        [sweep = std::move(sweep)](const debug::Args&, debug::Output& out) {
                            const Sweep* s = sweep ? sweep() : nullptr;
                            if (!s) {
                                out.line("aktiv: nein");
                                out.line("zustand: kein Durchlauf (ohne --sweep)");
                                return debug::Outcome::done();
                            }
                            for (const std::string& l : s->debug_lines()) out.line(l);
                            return debug::Outcome::done();
                        });
}

void LogErrorCounter::sink(log::Level level, const char*, void* user) {
    if (level != log::Level::Error || !user) return;
    static_cast<LogErrorCounter*>(user)->errors_.fetch_add(1, std::memory_order_relaxed);
}

}  // namespace restta::app
