// HUD des Einsatzes, Debug-Befehl "hud" und Debug-Ebene (ui/ingame/hud.h).
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_detail.h"

#include <cmath>
#include <utility>

namespace restta::ui::ingame {

namespace units = game::units;
using hud_detail::format;

namespace {

// Ist der Knopf mit allen Eltern sichtbar?
bool visible_chain(const Widget* w) {
    bool visible = true;
    for (const Widget* p = w; p; p = p->parent()) visible = visible && p->visible();
    return visible;
}

const char* button_state(const Button& b) {
    if (!visible_chain(&b)) return "versteckt";
    return b.enabled ? "frei" : "gesperrt";
}

}  // namespace

void Hud::debug_layers(std::vector<DebugLayer>& out) const {
    if (!built_) return;
    DebugLayer l;
    l.title = "hud";
    l.root = &ui_;
    l.input = true;
    l.closing = false;
    out.push_back(std::move(l));
}

void Hud::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(registry,
                               registry.add("hud",
                                            "hud: HUD des Einsatzes (Knöpfe mit Steuernamen und Freigabe, Zielzeile, "
                                            "Sprechkopf, Auswahl, letzter Befehl, Sonderbefehle mit Knopf, hudstate, "
                                            "Munition)",
                                            [this](const debug::Args&, debug::Output& out) {
                                                for (const std::string& l : debug_lines()) out.line(l);
                                                return debug::Outcome::done();
                                            }));
}

std::vector<std::string> Hud::debug_lines() const {
    std::vector<std::string> out;
    out.push_back(
        format("hud: %s, gebaut %s, fläche %dx%d", shown_ ? "an" : "aus", built_ ? "ja" : "nein", width_, height_));
    out.push_back(format("massstab: %.3f hud %dx%d ganzzahlig %s", static_cast<double>(scale_.factor),
                         static_cast<int>(std::lround(scale_.width)), static_cast<int>(std::lround(scale_.height)),
                         integer_scale_ ? "ja" : "nein"));
    out.push_back(format("zielzeile: %d \"%s\"%s", objective_line_, debug::utf8_from_cp1252(objective_text_).c_str(),
                         blink_ticks_ > 0 ? " blinkt" : ""));
    out.push_back("sprechkopf: " + (dialogue_.empty() ? std::string("-") : dialogue_));
    talking_head_.debug_lines(out);
    debug_slot_lines(out);
    debug_unit_lines(out);
    debug_button_lines(out);
    // w8-hud: Zieltext, Sonderbefehle mit Knopf (Klickziel für click), HudState, Munition.
    debug_special_lines(out);
    debug_ammo_lines(out);
    return out;
}

void Hud::debug_slot_lines(std::vector<std::string>& out) const {
    int taken = 0, fallen = 0, joined = 0;
    for (int i = 0; i < kSlotPlaces; ++i) {
        const units::UnitId present = slots_[static_cast<size_t>(i)];
        const units::UnitId u = present != units::kNoUnit ? present : strike_slots_.fallen(i);
        if (u == units::kNoUnit) continue;
        ++(present != units::kNoUnit ? taken : fallen);
        if (strike_slots_.joined(i)) ++joined;
        const SlotPortrait& p = slot_portrait_[static_cast<size_t>(i)];
        const FrameBox* r = rank_icon(p.rank);
        const char* image = " ohne_bild";
        if (slot_face_tex_[static_cast<size_t>(i)] != kNoTexture)
            image = " bild";
        else if (slot_type_icon_[static_cast<size_t>(i)])
            image = " typsymbol";
        out.push_back(format("leiste: platz %d einheit %u gesicht %d%s rang %d%s%s%s", i + 1, static_cast<unsigned>(u),
                             p.face, image, p.rank, r ? " symbol" : " ohne_symbol",
                             strike_slots_.joined(i) ? " angeschlossen" : "",
                             present != units::kNoUnit ? "" : " gefallen"));
    }
    out.push_back(format("plaetze: %d belegt, %d gefallen, %d angeschlossen, %d ohne platz", taken, fallen, joined,
                         strike_slots_.homeless()));
}

void Hud::debug_unit_lines(std::vector<std::string>& out) const {
    out.push_back(
        format("einheiteninfo_gesicht: %d%s", current_portrait_.face, current_face_tex_ != kNoTexture ? " bild" : ""));
    if (info_.frame && info_.frame->visible()) {
        const HealthRing ring = health_ring(current_health_, current_max_health_);
        out.push_back(format("lebensring: %.1f/%.1f winkel %.3f farbe 0x%08x", static_cast<double>(current_health_),
                             static_cast<double>(current_max_health_), static_cast<double>(ring.angle),
                             static_cast<unsigned>(ring.colour)));
    } else {
        out.push_back("lebensring: -");
    }
    for (size_t k = 0; k < current_weapon_icons_.size(); ++k)
        if (k < 2 || !current_portrait_.weapons[k].empty())
            out.push_back(format("waffe_%zu: %s%s", k + 1,
                                 current_portrait_.weapons[k].empty() ? "-" : current_portrait_.weapons[k].c_str(),
                                 current_weapon_icons_[k] ? " symbol" : ""));
    out.push_back(format("kinobalken: %.3f", static_cast<double>(letterbox_)));
    out.push_back("auswahl: " + hud_detail::id_list(selected_));
    out.push_back(format("aktuell: %u", static_cast<unsigned>(current_)));
    out.push_back(format("freigabe: 0x%08x", static_cast<unsigned>(enabled_)));
    out.push_back("zeiger: " + std::string(pending_name(pending_)));
    out.push_back(format("modus: %s", std::string(behaviour_name(current_level_)).c_str()));
    out.push_back(formation_ >= 0 ? format("formation: %d %s", formation_,
                                           std::string(formation_templates()[static_cast<size_t>(formation_)]).c_str())
                                  : std::string("formation: -"));
    out.push_back(format("formationsleiste: %s", formation_panel_ ? "offen" : "zu"));
    out.push_back("letzter_befehl: " + (last_command_.empty() ? std::string("-") : last_command_));
    out.push_back(format("karte: %s, sicht %s, marken %d, punkte %d, uhr %s", map_.built() ? "ja" : "nein",
                         std::string(map_view_name(map_.view())).c_str(), static_cast<int>(map_.marks().marks().size()),
                         static_cast<int>(map_.points().size()), map_.marks().clock().c_str()));
}

std::string Hud::button_meaning(int id) const {
    if (const int place = slot_of_button(id); place >= 0) {
        const units::UnitId u = slots_[static_cast<size_t>(place)];
        return u ? format("platz %d einheit %u", place + 1, static_cast<unsigned>(u))
                 : format("platz %d leer", place + 1);
    }
    if (const int group = group_of_button(id); group >= 0) return format("gruppe %d", group + 1);
    if (id == kFormationIconButton) return "formationsleiste";
    if (id >= kHudButtonCount)
        return id < tech_button(2) ? format("waffe %d", id - weapon_button(2) + 3)
                                   : format("technik %d", id - tech_button(2) + 3);
    if (id < kWeaponButtonFirst)
        return format("befehl %d %s", id - kCommandButtonFirst,
                      std::string(command_name(id - kCommandButtonFirst)).c_str());
    if (id < kTechButtonFirst) return format("waffe %d", id - kWeaponButtonFirst + 1);
    if (id < kAggButtonFirst) return format("technik %d", id - kTechButtonFirst + 1);
    if (id < kFormButtonFirst) return format("modus %s", std::string(behaviour_name(id - kAggButtonFirst)).c_str());
    if (id < kIconSwapButton)
        return format("formation %s",
                      std::string(formation_templates()[static_cast<size_t>(id - kFormButtonFirst)]).c_str());
    return "symbole";
}

void Hud::debug_button_lines(std::vector<std::string>& out) const {
    for (int id = 0; id < kHudButtonIds; ++id) {
        const Button* b = buttons_[static_cast<size_t>(id)];
        if (!b) continue;
        const std::string meaning = button_meaning(id);
        const RectF r = b->screen_rect();
        out.push_back(format("knopf: %s %s %s mitte %d,%d", b->control_name().c_str(), meaning.c_str(),
                             button_state(*b), static_cast<int>(std::floor((r.x0 + r.x1) * 0.5f)),
                             static_cast<int>(std::floor((r.y0 + r.y1) * 0.5f))));
    }
}

void Hud::debug_special_lines(std::vector<std::string>& out) const {
    const char* source = "-";
    if (!objective_status_text_.empty())
        source = "text";
    else if (objective_line_ >= 0)
        source = "zeile";
    out.push_back(std::string("zieltext_quelle: ") + source);
    std::string names;
    for (int v = 0; v < kSpecialCommandCount; ++v)
        if (special_bits_ & special_bit(static_cast<SpecialCommand>(v))) {
            if (!names.empty()) names += '|';
            names += special_command_name(static_cast<SpecialCommand>(v));
        }
    out.push_back("sonderbefehle: " + (names.empty() ? std::string("-") : names));
    for (int v = 0; v < kSpecialCommandCount; ++v) {
        const auto c = static_cast<SpecialCommand>(v);
        if (!(special_bits_ & special_bit(c))) continue;
        const Button* b = button(special_button(c));
        if (!b) {
            out.push_back(format("sonderbefehl: %s knopf -", std::string(special_command_name(c)).c_str()));
            continue;
        }
        out.push_back(format("sonderbefehl: %s knopf %s %s", std::string(special_command_name(c)).c_str(),
                             b->control_name().c_str(), button_state(*b)));
    }
    for (int k = 0; k < kSpecialButtonCount; ++k)
        if (special_locked_[static_cast<size_t>(k)] && special_slot_[static_cast<size_t>(k)] >= 0)
            out.push_back(format(
                "sonderbefehl: %s knopf command_%d gesperrt (nicht frei)",
                std::string(special_command_name(static_cast<SpecialCommand>(special_slot_[static_cast<size_t>(k)])))
                    .c_str(),
                kStdCommandCount + 1 + k));
    if (mine_source_ && mines_shown_ > 0) out.push_back(format("minen: %d", mines_shown_));
    if (rocket_source_ && rockets_shown_ > 0) out.push_back(format("raketensalven: %d", rockets_shown_));
    debug_stock_lines(out);
    out.push_back(format("truck: %s%s", truck_on_ ? "an" : "aus", truck_mode_ ? "" : " (ohne modus)"));
    out.push_back(format("hudstate: 0x%08x", static_cast<unsigned>(hud_state_)));
}

void Hud::debug_stock_lines(std::vector<std::string>& out) const {
    for (const SpecialCommand c : {SpecialCommand::Airstrike, SpecialCommand::Medevac})
        if (const int left = stock_source_ && button(special_button(c)) ? stock_source_(c) : 0; left > 0)
            out.push_back(format("vorrat: %s %d", std::string(special_command_name(c)).c_str(), left));
}

void Hud::debug_ammo_lines(std::vector<std::string>& out) const {
    if (!has_weapon_) {
        out.push_back("munition: -");
        return;
    }
    out.push_back(format("munition: anteil %.3f aktiv %d", static_cast<double>(ammo_bar_), active_weapon_ + 1));
    for (size_t k = 0; k < weapon_ammo_.size(); ++k)
        if (k < 2 || weapon_max_[k] >= 0)
            out.push_back(format("munition_%zu: %d/%d%s", k + 1, weapon_ammo_[k], weapon_max_[k],
                                 weapon_empty_[k] ? " leer" : ""));
}

}  // namespace restta::ui::ingame
