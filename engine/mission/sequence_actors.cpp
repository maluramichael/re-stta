// Darsteller der Skriptsequenzen: Binden an Einträge, Freigeben, Entfernen und Binden durch das Skript
// (mission/sequence_player.h; Belege im Kopf von sequence_player.cpp).
#include "core/files.h"
#include "core/log.h"
#include "mission/sequence_player_impl.h"

#include <algorithm>
#include <string>

namespace restta::mission {

namespace units = game::units;
using game::EventKind;
using game::GameEvent;
using sequence_detail::kAttachSuffix;
using sequence_detail::kDetachSuffix;
using sequence_detail::kNoComponent;

// Einheit an eine Komponente hängen (Eintrag +0x90, Bit 4): sie folgt ihr, solange die Sequenz läuft.
bool SequencePlayer::Impl::bind_unit(Seq& s, size_t ci, units::UnitId id) {
    if (ci == kNoComponent || id == units::kNoUnit) return false;
    units::Unit* u = units.find(id);
    if (!u) return false;
    Comp& c = s.comps[ci];
    if (c.actor && c.bound == id) return true;
    if (c.actor) unbind_actor(s, ci);
    Actor a;
    a.id = id;
    a.comp = ci;
    a.had_scripted = u->has(units::UnitScripted);
    for (const Actor& o : s.actors)
        if (o.id == id) a.had_scripted = o.had_scripted;
    u->flags |= units::UnitScripted;
    s.actors.push_back(a);
    c.bound = id;
    c.actor = true;
    c.camera = false;
    c.anim.reset();
    return true;
}

// Darsteller von der Komponente lösen und, wenn er nirgends mehr hängt, freigeben.
void SequencePlayer::Impl::unbind_actor(Seq& s, size_t ci) {
    Comp& c = s.comps[ci];
    if (!c.actor) return;
    const units::UnitId id = c.bound;
    c.bound = units::kNoUnit;
    c.actor = false;
    const bool animated = c.anim.has_value();
    c.anim.reset();
    bool had = true;
    for (const Actor& a : s.actors)
        if (a.id == id && a.comp == ci) had = a.had_scripted;
    std::erase_if(s.actors, [&](const Actor& a) { return a.id == id && a.comp == ci; });
    const bool still = std::any_of(s.actors.begin(), s.actors.end(), [id](const Actor& a) { return a.id == id; });
    if (units::Unit* u = units.find(id); u && !still) {
        if (!had) u->flags &= ~static_cast<uint32_t>(units::UnitScripted);
        u->velocity = {};
        if (animated && u->alive()) u->set_anim(units::UnitAnim::Idle, events.tick());
    }
}

void SequencePlayer::Impl::bind_default_actor(Seq& s, units::UnitId id, std::initializer_list<std::string_view> names) {
    if (id == units::kNoUnit) return;
    for (const std::string_view n : names)
        if (bind_unit(s, component(s, n), id)) return;
}

void SequencePlayer::Impl::release_actors(Seq& s) {
    for (const Actor& a : s.actors)
        if (units::Unit* u = units.find(a.id)) {
            if (!a.had_scripted) u->flags &= ~static_cast<uint32_t>(units::UnitScripted);
            u->velocity = {};
            if (s.comps[a.comp].anim && u->alive()) u->set_anim(units::UnitAnim::Idle, events.tick());
        }
    s.actors.clear();
    for (Comp& c : s.comps) {
        if (!c.actor) continue;
        c.bound = units::kNoUnit;
        c.actor = false;
        c.anim.reset();
    }
    for (const units::UnitId id : s.hidden)
        if (units::Unit* u = units.find(id)) u->flags &= ~static_cast<uint32_t>(units::UnitHidden);
    s.hidden.clear();
}

// Einheit aus allen Sequenzen lösen und entfernen.
void SequencePlayer::Impl::remove_unit(units::UnitId id) {
    if (id == units::kNoUnit) return;
    for (auto& other : seqs) forget(*other, id);
    if (hooks.remove)
        hooks.remove(id);
    else
        units.remove(id);
}

void SequencePlayer::Impl::forget(Seq& s, units::UnitId id) {
    for (Comp& c : s.comps)
        if (c.bound == id) {
            c.bound = units::kNoUnit;
            c.actor = false;
            c.anim.reset();
        }
    std::erase_if(s.actors, [id](const Actor& a) { return a.id == id; });
    std::erase(s.hidden, id);
    for (units::UnitId& a : s.args)
        if (a == id) a = units::kNoUnit;
    for (Object& o : s.objects) {
        if (o.unit == id) o.unit = units::kNoUnit;
        if (o.placed == id) o.placed = units::kNoUnit;
        std::erase_if(o.extras, [id](const Extra& x) { return x.unit == id; });
    }
}

// Bindung der Modelle (nicht der Darsteller) an ein Objekt lösen.
void SequencePlayer::Impl::unbind_model(Seq& s, units::UnitId id) {
    if (id == units::kNoUnit) return;
    for (Comp& c : s.comps)
        if (c.bound == id && !c.actor) c.bound = units::kNoUnit;
}

// Marke, mit der das Skript eine von ihrer Klasse angehaltene Sequenz weiterlaufen lässt (0xc19 -> 0xc16 mit 0).
void SequencePlayer::Impl::resume(const GameEvent& e) {
    if (e.a != 1) return;
    for (auto& s : seqs)
        for (const Object& o : s->objects)
            if (o.alive && files::iequals(o.cls_name, kSequenceResumeClass) && !s->dead) {
                s->rate = 1.0;
                log::info("Sequenz läuft weiter: %s (Kennung %d)", s->path.c_str(), s->id);
            }
}

// Einheit an den Eintrag binden und gleich dorthin setzen bzw. lösen. Doppelte Meldungen (neue Art und alte
// Marke bis zur Integration von Welle 10) ändern beim zweiten Mal nichts.
void SequencePlayer::Impl::bind_by_script(Seq& s, size_t ci, units::UnitId unit, bool on) {
    const Comp& c = s.comps[ci];
    if (!on) {
        if (c.actor && c.bound == unit) unbind_actor(s, ci);
        return;
    }
    if ((c.actor && c.bound == unit) || !bind_unit(s, ci, unit)) return;
    const int32_t now = clamp_time(s, s.time);
    apply(s, ci, evaluate(s, ci, now), now);
}

// SequenceAttach/SequenceDetach (13.73): a = Kennung, b = Index in der Namensliste, die zur Sequenz passt.
void SequencePlayer::Impl::attach_event(const GameEvent& e) {
    bool found = false;
    for (auto& s : seqs) {
        if (s->id != e.a || s->dead) continue;
        for (const SequenceAttachEntry& a : sequence_attach_entries()) {
            if (e.b < 0 || static_cast<size_t>(e.b) >= a.components.size()) continue;
            const size_t ci = component(*s, a.components[static_cast<size_t>(e.b)]);
            if (ci == kNoComponent) continue;
            bind_by_script(*s, ci, e.unit, e.kind == EventKind::SequenceAttach);
            found = true;
            break;
        }
    }
    if (!found)
        once("attach:" + std::to_string(e.a) + ":" + std::to_string(e.b),
             "Sequenz: Bindung ohne Ziel (Kennung " + std::to_string(e.a) + ", Index " + std::to_string(e.b) + ")");
}

// Alte Marken "<level>_sse_attach"/"_sse_detach" (entfallen mit der Integration von Welle 10).
void SequencePlayer::Impl::attach_mark(const GameEvent& e) {
    const std::string_view text = e.text;
    const bool on = text.ends_with(kAttachSuffix);
    const std::string_view prefix = text.substr(0, text.size() - (on ? kAttachSuffix : kDetachSuffix).size());
    for (const SequenceAttachEntry& a : sequence_attach_entries()) {
        if (a.prefix != prefix || e.b < 0 || static_cast<size_t>(e.b) >= a.components.size()) continue;
        const std::string_view name = a.components[static_cast<size_t>(e.b)];
        for (auto& s : seqs) {
            if (s->id != e.a || s->dead) continue;
            const size_t ci = component(*s, name);
            if (ci != kNoComponent) bind_by_script(*s, ci, e.unit, on);
        }
        return;
    }
    once("attach:" + e.text, "Sequenz: Bindung " + e.text + " " + std::to_string(e.b) + " unbekannt");
}

}  // namespace restta::mission
