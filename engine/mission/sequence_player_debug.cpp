// Debug-Befehl "sequences" des Abspielers (mission/sequence_player.h, Kopf dort; liest nur, 13.13).
#include "mission/sequence_player_impl.h"

#include <cstdio>
#include <string>
#include <utility>

namespace restta::mission {

namespace units = game::units;
using sequence_detail::kNoComponent;

namespace {

std::string_view kind_name(units::UnitKind kind) {
    switch (kind) {
        case units::UnitKind::Soldier:
            return "soldat";
        case units::UnitKind::Bug:
            return "bug";
        case units::UnitKind::Vehicle:
            return "fahrzeug";
        case units::UnitKind::Structure:
            return "struktur";
        case units::UnitKind::Object:
            return "objekt";
    }
    return "?";
}

}  // namespace

std::string SequencePlayer::Impl::describe(const units::Unit& u) const {
    const std::string_view kind = kind_name(u.kind);
    const bool ground = u.kind == units::UnitKind::Soldier || u.kind == units::UnitKind::Bug;
    char text[160];
    std::snprintf(text, sizeof text, " art=%.*s licht=%s", static_cast<int>(kind.size()), kind.data(),
                  ground ? "boden" : (u.kind == units::UnitKind::Object ? "welt" : "karte"));
    std::string out = text;
    if (const auto c = hooks.light ? hooks.light(u.id) : std::nullopt) {
        std::snprintf(text, sizeof text, " farbe=%.0f,%.0f,%.0f", c->x, c->y, c->z);
        out += text;
    }
    std::snprintf(text, sizeof text, " lage=(%.1f, %.1f, %.1f)", u.position.x, u.position.y, u.position.z);
    return out + text;
}

void SequencePlayer::Impl::debug_sequence(const Seq& s, std::vector<std::string>& out) const {
    char line[320];
    const double t = s.time / world::kSseTicksPerSecond;
    std::snprintf(line, sizeof line, "sequenz %d: pfad=%s zeit=%.2f/%.2f s rate=%.2f kamera=%s schleife=%s", s.id,
                  s.path.c_str(), t, s.file.seconds(), s.rate,
                  !s.camera() ? "nein" : (s.camera_driving ? "führt" : "ja"), s.loop ? "ja" : "nein");
    out.emplace_back(line);
    for (const Object& o : s.objects)
        if (o.alive) debug_object(s, o, out);
    for (const Actor& a : s.actors) {
        const units::Unit* u = units.find(a.id);
        std::snprintf(line, sizeof line, "  darsteller %u an %s:%s", a.id, s.file.components[a.comp].name.c_str(),
                      u ? describe(*u).c_str() : " -");
        out.emplace_back(line);
    }
}

void SequencePlayer::Impl::debug_object(const Seq& s, const Object& o, std::vector<std::string>& out) const {
    char line[320];
    const units::Unit* u = units.find(o.unit);
    if (u)
        std::snprintf(line, sizeof line, "  objekt %s %s: einheit=%u%s%s", o.cls_name.c_str(), o.name.c_str(), u->id,
                      describe(*u).c_str(), o.camera_lock ? " kamera" : "");
    else
        std::snprintf(line, sizeof line, "  objekt %s %s: einheit=-", o.cls_name.c_str(), o.name.c_str());
    out.emplace_back(line);
    for (const Extra& x : o.extras) {
        const units::Unit* e = units.find(x.unit);
        if (!e) continue;
        std::snprintf(line, sizeof line, "  statist %u an %s:%s", x.unit,
                      x.comp == kNoComponent ? "-" : s.file.components[x.comp].name.c_str(), describe(*e).c_str());
        out.emplace_back(line);
    }
    if (const units::Unit* p = units.find(o.placed)) {
        std::snprintf(line, sizeof line, "  gesetzt %u:%s", o.placed, describe(*p).c_str());
        out.emplace_back(line);
    }
}

void SequencePlayer::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(
        registry,
        registry.add("sequences",
                     "sequences: laufende Skriptsequenzen (Kennung, Pfad, Zeit, Länge, Rate, Kamera, Objekte und "
                     "Darsteller mit Art und Licht, Einstürze)",
                     [this](const debug::Args&, debug::Output& out) {
                         for (const std::string& l : debug_lines()) out.line(l);
                         return debug::Outcome::done();
                     }));
}

std::vector<std::string> SequencePlayer::debug_lines() const {
    std::vector<std::string> out;
    char line[320];
    std::snprintf(line, sizeof line, "sequenzen: %zu", impl_->seqs.size());
    out.emplace_back(line);
    for (const auto& s : impl_->seqs) impl_->debug_sequence(*s, out);
    for (std::string& l : impl_->collapses.debug_lines(impl_->units)) out.push_back(std::move(l));
    return out;
}

}  // namespace restta::mission
