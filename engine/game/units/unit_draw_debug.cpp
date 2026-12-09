// Debug-Befehl "unitdraw" des UnitDrawer (Belege im Kopf von unit_draw.h).
#include "game/units/unit_draw.h"

#include "game/units/model_names.h"

#include <cstdio>
#include <string>

namespace restta::game::units {

namespace {

std::string_view file_name(std::string_view path) {
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

// Zeile "einheit ..." mit Modell, Animation, Regel der Strukturen und Grundfarbe.
void print_unit(debug::Output& out, const UnitDrawInfo& i) {
    const std::string model(file_name(i.model));
    std::string extra;
    if (i.rule != StructureAnims::None) extra += " regel=" + std::string(structure_anims_name(i.rule));
    if (i.damaged) extra += " zerstört";
    if (i.bughole)
        extra += " loch=" + std::string(bughole_shape_name(i.bughole->shape)) + "/" +
                 std::string(bughole_phase_name(i.bughole->phase));
    if (i.reason) extra += " ohne_eigenes_modell=" + std::string(no_model_reason_name(*i.reason));
    char colour[64];
    std::snprintf(colour, sizeof colour, " farbe=%.0f,%.0f,%.0f%s", static_cast<double>(i.colour.x),
                  static_cast<double>(i.colour.y), static_cast<double>(i.colour.z),
                  i.world_colour ? "(welt)" : (i.lit ? "" : "(fest)"));
    extra += colour;
    out.print(
        "einheit %u: label=%s modell=%s anim=%s animation=%s(%d) zeit=%.0f/%.0f tempo=%.3f %s stufe=%u "
        "waffen=%zu gezeichnet=%s%s",
        i.id, i.label.empty() ? "-" : i.label.c_str(), model.empty() ? "-" : model.c_str(),
        std::string(unit_anim_name(i.anim)).c_str(), i.animation.empty() ? "-" : i.animation.c_str(), i.animation_index,
        static_cast<double>(i.time), static_cast<double>(i.length), static_cast<double>(i.speed),
        i.mode == anim::EndMode::Hold ? "halt" : "schleife", i.level, i.weapons, i.drawn ? "ja" : "nein",
        extra.c_str());
}

}  // namespace

void UnitDrawer::debug_light(debug::Output& out) const {
    if (map_light_.ground) {
        std::string sun;
        if (const LevelSceneLight* l = map_light_.scene) {
            const vec3 dir = normalize(l->sun_position);
            char text[128];
            std::snprintf(text, sizeof text, " objekte=%.0f,%.0f,%.0f sonne=%.0f,%.0f,%.0f richtung=%.2f,%.2f,%.2f",
                          l->object_colour.x, l->object_colour.y, l->object_colour.z, l->sun_colour.x, l->sun_colour.y,
                          l->sun_colour.z, dir.x, dir.y, dir.z);
            sun = text;
        }
        out.print("licht: karte versatz=%.0f,%.0f,%.0f lichter=%zu%s", static_cast<double>(map_light_.offset.x),
                  static_cast<double>(map_light_.offset.y), static_cast<double>(map_light_.offset.z), lights_.size(),
                  sun.c_str());
    } else {
        out.print("licht: fest grund=%.0f,%.0f,%.0f lichter=%zu", static_cast<double>(lighting_.ambient.x),
                  static_cast<double>(lighting_.ambient.y), static_cast<double>(lighting_.ambient.z), lights_.size());
    }
}

void UnitDrawer::debug_types(debug::Output& out) const {
    const auto type_name = [this](TypeId t) {
        const TypeEntry* te = type_entry(t);
        return te ? std::string(te->name) : std::string("-");
    };
    for (const UnitTypeCount& c : missing_)
        out.print("ohne_modell_typ %d %s: %u", c.type, type_name(c.type).c_str(), c.count);
    for (const UnitTypeCount& c : without_) {
        std::string why = c.reason ? std::string(no_model_reason_name(*c.reason)) : std::string("-");
        if (const StructureWithoutModel* w = structure_without_model(c.type); w && !w->map_object.empty())
            why += " " + std::string(w->map_object);
        out.print("ohne_eigenes_modell_typ %d %s: %u grund=%s", c.type, type_name(c.type).c_str(), c.count,
                  why.c_str());
    }
}

void UnitDrawer::debug_lines(debug::Output& out) const {
    const UnitDrawStats& s = last_stats_;
    out.print("einheiten: %u", s.units);
    out.print("gezeichnet: %u", s.drawn);
    out.print("verworfen: %u", s.culled);
    out.print("versteckt: %u", s.hidden);
    out.print("ohne_modell: %u", s.no_model);
    out.print("polygone: %u", s.polygons);
    out.print("abgelehnt: %u", s.rejected);
    out.print("waffen: %u", s.weapons);
    out.print("markierungen: %u", s.markers);
    out.print("spieler: %zu", players());
    // Seit Welle 7.
    out.print("ohne_eigenes_modell: %u", s.no_own_model);
    out.print("teile: %u", s.parts);
    debug_light(out);
    debug_types(out);
    for (const UnitDrawInfo& i : infos()) print_unit(out, i);
}

void UnitDrawer::register_debug(debug::Registry& registry) {
    debug_reg_ = debug::Registration(
        registry, registry.add("unitdraw",
                               "unitdraw: Einheiten im Bild (Zählung des letzten Bildes, Typen ohne Modell mit Grund, "
                               "Licht, je Einheit Modell, Animation, Regel der Strukturen, Grundfarbe)",
                               [this](const debug::Args&, debug::Output& out) {
                                   debug_lines(out);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game::units
