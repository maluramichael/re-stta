// HUD des Einsatzes, Knöpfe, Tasten und Sonderbefehle (ui/ingame/hud.h, ui/ingame/hud_commands.h). Belege im Kopf der
// Header.
#include "ui/ingame/hud.h"

#include "core/log.h"
#include "game/route.h"
#include "game/tech.h"
#include "ui/ingame/hud_detail.h"

#include <utility>

namespace restta::ui::ingame {

namespace units = game::units;
using hud_detail::format;

namespace {

std::string_view button_name(int id) {
    const auto names = hud_button_names();
    return id >= 0 && id < static_cast<int>(names.size()) ? names[static_cast<size_t>(id)].name : std::string_view{};
}

// 0x934 an die Mission (Esc): nur ENDGAME wertet es aus (mission::kSignalSkip).
void push_skip(HudContext& ctx) {
    game::GameEvent skip;
    skip.kind = game::EventKind::ScriptSignal;
    skip.text = std::string(mission::kSignalSkip);
    ctx.events.push(std::move(skip));
}

}  // namespace

void Hud::clear_pending() {
    pending_ = PendingCommand::None;
    pending_special_ = SpecialCommand::CallRetrieval;
    pressed_command_ = -1;
}

bool Hud::over_hud(int x, int y) const {
    if (!built_) return false;
    const float fx = static_cast<float>(x), fy = static_cast<float>(y);
    for (const Widget* w :
         {static_cast<const Widget*>(strike_.frame), static_cast<const Widget*>(command_.frame),
          static_cast<const Widget*>(info_.frame), static_cast<const Widget*>(formation_panel_widget_.frame)}) {
        if (!w || !w->visible()) continue;
        if (w->screen_rect().contains(fx, fy)) return true;
    }
    return map_.over(x, y);
}

void Hud::tick_input(const input::InputFrame& in, HudContext& ctx) {
    if (!built_) return;
    ctx_ = &ctx;
    left_pressed_ = (in.mouse().pressed & platform::MouseLeft) != 0;
    ctrl_ = in.ctrl();
    ui_.update(in);
    // Not in the original: T cycles the map too, F10 opens the internal menu by default (docs/engine/tactical-map.md).
    if (in.released(platform::Key::T)) cycle_map();
    if (const std::optional<vec3> click = map_.input(in, scale_)) map_order(*click, ctx);
    ctx_ = nullptr;
    left_pressed_ = false;
}

void Hud::on_widget(const WidgetEvent& e) {
    // Knöpfe handeln beim Drücken (0x81f, L_4a8552), nur aus einem Linksklick dieses Ticks.
    if (e.type != UiEvent::PressBegin || !ctx_ || !left_pressed_) return;
    const auto* b = dynamic_cast<const Button*>(e.widget);
    if (!b || b->id < 0) return;
    if (b->id >= TacticalMap::kButtonBase) {
        map_.press(b->id - TacticalMap::kButtonBase);
        return;
    }
    press(b->id, *ctx_);
}

bool Hud::button_usable(int id) const {
    const Button* b = button(id);
    if (!b || !b->enabled) return false;
    for (const Widget* w = b; w; w = w->parent())
        if (!w->visible()) return false;
    return true;
}

void Hud::press(int id, HudContext& ctx) {
    if (const int place = slot_of_button(id); place >= 0) {
        select_slot(place, ctrl_, ctx);
    } else if (const int group = group_of_button(id); group >= 0) {
        select_group(group, ctx);
    } else if (id == kFormationIconButton) {
        formation_panel_ = !formation_panel_;  // L_4a816d: +0x1c Bit 8 umschalten
        apply_visibility();
    } else if (id >= kCommandButtonFirst && id < kCommandButtonFirst + kCommandButtonCount) {
        press_command(id - kCommandButtonFirst, ctx);
    } else if (id >= kAggButtonFirst && id < kAggButtonFirst + kAggCount) {
        set_behaviour(id - kAggButtonFirst, ctx);  // L_4a8a97 bis L_4a8b2b: 0x21e(0..3)
    } else if (id >= kFormButtonFirst && id < kFormButtonFirst + kFormCount) {
        set_formation(id - kFormButtonFirst, "Knopf", ctx);
    } else if ((id >= kWeaponButtonFirst && id < kWeaponButtonFirst + 2) || id == weapon_button(2) ||
               id == weapon_button(3)) {
        // Integration Welle 9: weapon_1/2 (0x246 an die gewählten Einheiten) nimmt die Waffe des Platzes in die Hand.
        mission::Command cmd;
        cmd.kind = mission::CommandKind::Weapon;
        cmd.weapon = id < kHudButtonCount ? id - kWeaponButtonFirst : id - weapon_button(2) + 2;
        issue(cmd, ctx, "waffe " + std::to_string(cmd.weapon + 1));
    } else if ((id >= kTechButtonFirst && id < kTechButtonFirst + 2) || id == tech_button(2) || id == tech_button(3)) {
        press_tech(id < kHudButtonCount ? id - kTechButtonFirst : id - tech_button(2) + 2, ctx);  // 0x4a73d0
    } else {
        // is (0x734): nicht umgesetzt.
        log::info("HUD: Knopf %s ohne Wirkung (nicht umgesetzt)", std::string(button_name(id)).c_str());
    }
}

void Hud::press_command(int bit, HudContext& ctx) {
    if (bit < 0 || bit >= kCommandBits) return;
    ctx.events.push(game::EventKind::HudCommand, units::kNoUnit, units::kNoUnit, bit, 1);
    // command_14..17: Sonderbefehle (Fälle 13 bis 16 der Tabelle 0x4aafb4, "SP Com" L_4aa344).
    if (bit >= kStdCommandCount) {
        press_special(bit - kStdCommandCount, ctx);
        return;
    }
    // command_11..13 mit Bit der Quelle: Ext COM1 bis 3 (L_4aa224, L_4aa2bd, L_4aa2dd).
    if (press_special_std(bit, ctx)) return;
    pressed_command_ = bit;
    mission::Command cmd;
    switch (static_cast<StdCommand>(bit)) {
        case StdCommand::Move:
            pending_ = PendingCommand::Move;  // COM1: Ziel per Klick
            last_command_ = "move gewählt, Ziel per Klick";
            log::info("HUD: Befehl move gewählt");
            return;
        case StdCommand::Attack:
            pending_ = PendingCommand::Attack;  // COM3
            last_command_ = "attack gewählt, Ziel per Klick";
            log::info("HUD: Befehl attack gewählt");
            return;
        case StdCommand::Guard:
            pending_ = PendingCommand::Guard;  // COM5
            last_command_ = "guard gewählt, Einheit per Klick";
            log::info("HUD: Befehl guard gewählt");
            return;
        case StdCommand::Stop:
            clear_pending();  // COM2 "Freeze": sofort
            cmd.kind = mission::CommandKind::Stop;
            issue(cmd, ctx, "stop (Knopf)");
            return;
        case StdCommand::Hold:
            clear_pending();  // COM4 "Hold Ground": sofort
            cmd.kind = mission::CommandKind::Hold;
            issue(cmd, ctx, "hold (Knopf)");
            return;
        case StdCommand::AssignWaypoints:
        case StdCommand::GotoWaypoints:
        case StdCommand::PatrolWaypoints:
            press_route(bit, ctx);
            return;
        case StdCommand::Light:  // the HudCommand event above is all (game/lamps.h)
            clear_pending();
            return;
        default:
            clear_pending();
            last_command_ = std::string(command_name(bit)) + " nicht umgesetzt";
            log::info("HUD: Befehl %s nicht umgesetzt", std::string(command_name(bit)).c_str());
            return;
    }
}

// COM7 to COM9 (0x4a98f0 cases 0x1f to 0x21): COM7 places points by clicks and cancels on the second press, COM8
// and COM9 send them (0x21f) and walk the route once or as a patrol (0x26a). Without new points the stored route is
// walked again.
void Hud::press_route(int bit, HudContext& ctx) {
    const bool placing = pending_ == PendingCommand::Waypoints;
    if (bit == static_cast<int>(StdCommand::AssignWaypoints)) {
        if (placing) {
            clear_pending();
        } else {
            route_.clear();
            pending_ = PendingCommand::Waypoints;
        }
        last_command_ = placing ? "waypoints cancelled" : "waypoints: points by clicks";
        log::info("HUD: %s", last_command_.c_str());
        return;
    }
    if (placing && !route_.empty()) store_route(ctx);
    clear_pending();
    mission::Command cmd;
    const bool once = bit == static_cast<int>(StdCommand::GotoWaypoints);
    cmd.kind = once ? mission::CommandKind::GotoRoute : mission::CommandKind::Patrol;
    issue(cmd, ctx, once ? "goto waypoints" : "patrol waypoints");
}

void Hud::store_route(HudContext& ctx) {
    mission::Command cmd;
    cmd.kind = mission::CommandKind::SetRoute;
    cmd.route = route_;
    issue(cmd, ctx, std::to_string(route_.size()) + " waypoints");
}

void Hud::add_waypoint(const vec3& point, HudContext& ctx) {
    if (route_.size() >= game::kMaxRoutePoints) {  // state 0xc of the original
        store_route(ctx);
        clear_pending();
        return;
    }
    route_.push_back(point);
    last_command_ =
        "waypoint " + std::to_string(route_.size()) + format(" bei %.1f,%.1f,%.1f", point.x, point.y, point.z);
    log::info("HUD: %s", last_command_.c_str());
}

void Hud::issue(const mission::Command& cmd, HudContext& ctx, std::string_view how) {
    ctx.commands.issue(cmd);
    const std::vector<units::UnitId> ids = cmd.units.empty() ? ctx.units.selected() : cmd.units;
    last_command_ = std::string(how) + " an " + hud_detail::id_list(ids);
    if (cmd.kind == mission::CommandKind::Move || cmd.kind == mission::CommandKind::Attack)
        last_command_ += format(" bei %.1f,%.1f,%.1f", cmd.point.x, cmd.point.y, cmd.point.z);
    if (cmd.target != units::kNoUnit) last_command_ += " Ziel " + std::to_string(cmd.target);
    if (cmd.formation >= 0) last_command_ += " Formation " + std::to_string(cmd.formation);
    log::info("HUD: Befehl %s", last_command_.c_str());
}

void Hud::set_behaviour(int level, HudContext& ctx) {
    if (level < 0 || level > 3) return;
    mission::Command cmd;
    cmd.kind = mission::CommandKind::Behaviour;
    cmd.behaviour = behaviour_from_level(level);
    current_level_ = level;
    issue(cmd, ctx, std::string("modus ") + std::string(behaviour_name(level)));
}

void Hud::set_formation(int index, std::string_view how, HudContext& ctx) {
    const auto t = formation_templates();
    if (index < 0 || index >= static_cast<int>(t.size())) return;
    formation_ = index;
    last_command_ = format("formation %d %s (%s)", index, std::string(t[static_cast<size_t>(index)]).c_str(),
                           std::string(how).c_str());
    log::info("HUD: %s", last_command_.c_str());
    // +0x3060 |= 1 << index: Knopf form_n (L_4a882b, "Form%d pressed" 0x56c6e8) und Taste (0x731, L_4a8030, "Set
    // formation[%d]" 0x56c81c) springen beide nach L_4a8880.
    push_hud_state(1u << index, ctx);
}

// Sonderbefehle

void Hud::push_hud_state(uint32_t bits, HudContext& ctx) {
    // Das Original ODER-t in +0x3060, das Skript liest mit owner_flags3060_test_4ae2e0 und löscht mit
    // owner_flags3060_take_4ae310. Das Ereignis trägt nur die Bits dieses Drucks (das Skript sammelt selbst); eine
    // Summe brächte Bits zurück, die das Skript schon genommen hat.
    hud_state_ |= bits;
    game::GameEvent e;
    e.kind = game::EventKind::HudState;
    e.a = static_cast<int32_t>(bits);
    ctx.events.push(std::move(e));
    log::debug("HUD: HudState 0x%08x (gesamt 0x%08x)", static_cast<unsigned>(bits), static_cast<unsigned>(hud_state_));
}

int Hud::special_button(SpecialCommand c) const {
    if (!(special_bits_ & special_bit(c))) return -1;
    if (const int bit = special_std_bit(c); bit >= 0) return kCommandButtonFirst + bit;
    for (int k = 0; k < kSpecialButtonCount; ++k)
        if (special_slot_[static_cast<size_t>(k)] == static_cast<int>(c)) return kSpecialButtonFirst + k;
    return -1;
}

void Hud::press_tech(int slot, HudContext& ctx) {
    const units::Unit* cur = ctx.units.find(current_);
    if (!cur || !game::tech_ready(*cur, slot)) return;  // used, empty, or an item without a button function
    if (game::is_booster(cur->tech[static_cast<size_t>(slot)].type)) {
        mission::Command cmd;
        cmd.kind = mission::CommandKind::Tech;
        cmd.units = {current_};
        cmd.weapon = slot;
        issue(cmd, ctx, "technik " + std::to_string(slot + 1));
        return;
    }
    const bool cancel = pending_ == PendingCommand::Tech && pending_tech_ == slot;  // pressed again
    clear_pending();
    if (cancel) return;
    pending_ = PendingCommand::Tech;
    pending_tech_ = slot;
    log::info("HUD: Technik %d, Ziel per Klick", slot + 1);
}

bool Hud::tech_wants_unit(const units::UnitList& list) const {
    const units::Unit* cur = list.find(current_);
    return pending_ == PendingCommand::Tech && cur &&
           cur->tech[static_cast<size_t>(pending_tech_)].type == game::kNerveGasType;
}

bool Hud::give_tech_target(units::UnitId target, const std::optional<vec3>& ground, HudContext& ctx) {
    if (pending_ != PendingCommand::Tech) return false;
    const units::Unit* cur = ctx.units.find(current_);
    if (!cur || !game::tech_ready(*cur, pending_tech_)) {
        clear_pending();
        return false;
    }
    mission::Command cmd;
    cmd.kind = mission::CommandKind::Tech;
    cmd.units = {current_};
    cmd.weapon = pending_tech_;
    if (tech_wants_unit(ctx.units)) {
        const units::Unit* hole = ctx.units.find(target);
        if (!hole || !hole->alive() || hole->type != units::kBugholeType) return false;  // the gas pointer wants a hole
        cmd.target = target;
        cmd.point = hole->position;
    } else {
        if (!ground) return false;
        cmd.point = *ground;
    }
    clear_pending();
    issue(cmd, ctx, "technik " + std::to_string(cmd.weapon + 1) + " Ziel");
    return true;
}

bool Hud::press_special_std(int bit, HudContext& ctx) {
    for (const SpecialCommand c : {SpecialCommand::Truck, SpecialCommand::Bounce, SpecialCommand::BugPickup}) {
        if (special_std_bit(c) != bit || !(special_bits_ & special_bit(c))) continue;
        clear_pending();
        game::GameEvent e;
        e.kind = game::EventKind::SpecialCommand;
        e.unit = current_;
        e.a = static_cast<int32_t>(c);
        e.b = 1;
        switch (c) {
            case SpecialCommand::Truck:
                // L_4aa2dd: Logzeile 0x56ca4c, mit +0xf70 & 0x1000 (C1M4) 0x56ca30, Bit 0 von +0x3054 umschalten und
                // 0x92b mit dem neuen Stand (1 fährt, 0 hält) an die Mission.
                log::info("HUD: Ext COM3 pressed: This shouldn't get call normally");
                log::info("HUD: C1M4: move/stop the truck");
                truck_on_ = !truck_on_;
                e.b = truck_on_ ? 1 : 0;
                break;
            case SpecialCommand::Bounce:
                log::info("HUD: Ext COM1 pressed: bounce");  // 0x56caa0 (L_4aa224)
                break;
            case SpecialCommand::BugPickup:
                log::info("HUD: EXt COM2 pressed: pick up bug");  // 0x56ca80 (L_4aa2bd)
                break;
            default:
                break;
        }
        // ABWEICHUNG: Bounce und pick up bug setzen im Original einen Zeigermodus (+0x50 = 4 bzw. 2, Ziel per Klick);
        // hier nur das Ereignis an das Skript, das Ziel wählt die Integration.
        last_command_ = format("%s %s an %u", std::string(special_command_name(c)).c_str(), e.b ? "an" : "aus",
                               static_cast<unsigned>(current_));
        ctx.events.push(std::move(e));
        return true;
    }
    return false;
}

void Hud::press_special(int slot, HudContext& ctx) {
    clear_pending();
    if (slot < 0 || slot >= kSpecialButtonCount) return;
    const int v = special_slot_[static_cast<size_t>(slot)];
    if (v < 0) {
        log::debug("HUD: command_%d ohne Sonderbefehl", kStdCommandCount + 1 + slot);
        return;
    }
    const auto c = static_cast<SpecialCommand>(v);
    if (special_locked_[static_cast<size_t>(slot)]) {
        // L_4aa714: gesperrter Ruf, im Original nur Ton 0x3b (Integration).
        log::debug("HUD: %s gesperrt", std::string(special_command_name(c)).c_str());
        return;
    }
    if (c == SpecialCommand::CallRetrieval) {
        // L_4aa6c7: "SP Com pressed: " 0x56ca1c und "call retrieval" 0x56c96c, 0x928 an die Mission (global_5b7e88);
        // Ton 0x3a über sound_say_channel_4f5350 (Integration). Mit Schalter 0x100 in +0x28 (Ruf gesperrt) nur Ton
        // 0x3b; hier entscheidet die Quelle, ein gesperrter Ruf hat keinen Knopf.
        log::info("HUD: SP Com pressed: call retrieval");
        ctx.events.push(game::EventKind::RetrievalCalled, current_);
        last_command_ = format("call_retrieval an %u", static_cast<unsigned>(current_));
        return;
    }
    const units::Unit* cur = ctx.units.find(current_);
    const bool spent = cur && special_spent_source_ && (special_spent_source_(*cur) & special_bit(c));
    if (special_aim(c) != SpecialAim::None && !spent) {
        // Sonderbefehle der Spieler mit Ziel (Aufgabe 6): der Knopf wählt den Zeigermodus, der nächste Linksklick gibt
        // das Ziel (give_special_target); Rechtsklick und Abbrechen verwerfen ihn wie bei Move.
        pending_ = PendingCommand::Special;
        pending_special_ = c;
        pressed_command_ = kStdCommandCount + slot;
        log::info("HUD: SP Com pressed: %s, Ziel per Klick", std::string(special_command_name(c)).c_str());
        last_command_ = format("%s gewählt, Ziel per Klick", std::string(special_command_name(c)).c_str());
        return;
    }
    push_special(c, ctx);
    log::info("HUD: SP Com pressed: %s", std::string(special_command_name(c)).c_str());
    last_command_ = format("%s an %u", std::string(special_command_name(c)).c_str(), static_cast<unsigned>(current_));
}

void Hud::push_special(SpecialCommand c, HudContext& ctx) const {
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.unit = current_;
    e.a = static_cast<int32_t>(c);
    e.b = 1;
    ctx.events.push(std::move(e));
}

bool Hud::give_special_target(units::UnitId target, const std::optional<vec3>& ground, HudContext& ctx) {
    if (pending_ != PendingCommand::Special) return false;
    const SpecialAim aim = special_aim(pending_special_);
    const units::Unit* t = ctx.units.find(target);
    const bool unit = t && t->alive() != wants_fallen();
    const bool use_unit = unit && aim != SpecialAim::Ground;
    if (!use_unit && (!ground || aim == SpecialAim::Unit)) return false;
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.unit = current_;
    e.other = use_unit ? target : units::kNoUnit;
    e.pos = use_unit ? t->position : *ground;
    e.a = static_cast<int32_t>(pending_special_);
    e.b = 1;
    last_command_ = format("%s an %u Ziel %u", std::string(special_command_name(pending_special_)).c_str(),
                           static_cast<unsigned>(current_), static_cast<unsigned>(e.other));
    log::info("HUD: Sonderbefehl %s, Ziel %u bei %.1f,%.1f,%.1f",
              std::string(special_command_name(pending_special_)).c_str(), static_cast<unsigned>(e.other),
              static_cast<double>(e.pos.x), static_cast<double>(e.pos.y), static_cast<double>(e.pos.z));
    ctx.events.push(std::move(e));
    clear_pending();
    return true;
}

// Auswahl

void Hud::selection_changed(HudContext& ctx) {
    ctx.events.push(game::EventKind::SelectionChanged, units::kNoUnit, units::kNoUnit,
                    static_cast<int32_t>(ctx.units.selected().size()));
}

void Hud::select_slot(int slot, bool add, HudContext& ctx) const {
    const units::UnitId id = slot_unit(slot);
    if (id == units::kNoUnit) return;
    const units::Unit* u = ctx.units.find(id);
    if (!u) return;
    if (add) {
        // Mit Strg: umschalten (0x120 abwählen bzw. 0x11f wählen, L_4a8651).
        ctx.units.select(id, !u->selected());
    } else {
        ctx.units.clear_selection();  // 0x11e
        ctx.units.select(id);         // 0x11f
    }
    selection_changed(ctx);
}

void Hud::select_group(int group, HudContext& ctx) const {
    if (group < 0 || group >= layout_.squads) return;
    if (!ctrl_) ctx.units.clear_selection();
    for (const int s : hud_detail::group_slots(group))
        if (const units::UnitId id = slot_unit(s); id != units::kNoUnit) ctx.units.select(id);
    selection_changed(ctx);
}

void Hud::select_squad(int squad, SquadPick pick, HudContext& ctx) {
    if (pick == SquadPick::Replace) ctx.units.clear_selection();
    std::vector<units::UnitId> ids;
    ctx.units.for_each([&](const units::Unit& u) {
        if ((u.squads & 1u << squad) != 0 && u.side == units::Side::Human) ids.push_back(u.id);
    });
    for (const units::UnitId id : ids) ctx.units.select(id);
    log::info("HUD: Trupp %d gewählt (%zu Einheiten)", squad, ids.size());
    selection_changed(ctx);
}

// In the original a stored soldier also stays in the other squads (store_prog_direction_48e910).
void Hud::store_squad(int squad, HudContext& ctx) {
    const uint32_t bit = 1u << squad;
    int n = 0;
    ctx.units.for_each([&](units::Unit& u) {
        if (u.selected()) {
            u.squads = bit;
            ++n;
        } else {
            u.squads &= ~bit;
        }
    });
    log::info("HUD: Trupp %d gespeichert (%d Einheiten)", squad, n);
    // L_4a7a91 ("Group %d stored" 0x56c8b0, nur n = 1..9): +0x3060 |= 1 << (n + 7) über L_4a8880.
    if (squad >= 1 && squad <= 9) push_hud_state(1u << (squad + 7), ctx);
}

// Tactical map

void Hud::cycle_map() {
    if (!view_locked()) map_.cycle();  // not during a cinematic (input_dispatch_1718_530d00)
}

// A click on the big map (entry_c7_message_4f5a10, messages 7 and 8): attack while the attack button is armed (only
// an enemy beside the point gets one, apply_command), a move otherwise. The original moves the camera from neither map.
void Hud::map_order(const vec3& point, HudContext& ctx) {
    if (ctx.units.selected().empty()) return;
    const float z = ground_ ? ground_(point.x, point.y).value_or(0.0f) : 0.0f;
    if (pending_ == PendingCommand::Waypoints) {
        add_waypoint({point.x, point.y, z}, ctx);
        return;
    }
    if (pending_ != PendingCommand::None && pending_ != PendingCommand::Move && pending_ != PendingCommand::Attack)
        return;
    mission::Command cmd;
    cmd.kind = pending_ == PendingCommand::Attack ? mission::CommandKind::Attack : mission::CommandKind::Move;
    cmd.point = {point.x, point.y, z};
    if (cmd.kind == mission::CommandKind::Move) cmd.formation = formation();
    clear_pending();
    issue(cmd, ctx, "tactical map");
}

// Tasten

void Hud::on_hud_command(const input::ActionEvent& e, HudContext& ctx) {
    // 0x727(a, b), L_4a7d30: a = 1 drückt command_(b + 1), wenn der Befehl erlaubt ist; a = 0 führt einen
    // Sonderbefehl der gewählten Einheit aus (Maske +0xdc4), den es hier noch nicht gibt.
    if (e.a == 1) {
        if (e.b >= 0 && e.b < kCommandBits && button_usable(kCommandButtonFirst + e.b)) press_command(e.b, ctx);
        return;
    }
    // L_4a7d98: b ist der Index des Sonderbefehls (Strg+R: 12 "call retrieval"); hat die Einheit ihn, drückt 0x81f den
    // Knopf, auf dem er liegt.
    int id = -1;
    for (int v = 0; v < kSpecialCommandCount && id < 0; ++v)
        if (original_special_index(static_cast<SpecialCommand>(v)) == e.b)
            id = special_button(static_cast<SpecialCommand>(v));
    if (id >= 0 && button_usable(id))
        press_command(id - kCommandButtonFirst, ctx);
    else
        log::debug("HUD: Sonderbefehl %d nicht frei", e.b);
}

bool Hud::on_action(const input::ActionEvent& e, HudContext& ctx) {
    using input::Action;
    switch (e.action) {
        case Action::HudCommand:
            on_hud_command(e, ctx);
            return true;
        case Action::SquadSelect:  // 0x71a(n, Umschalt), L_4a797a "Group %d selected": Trupp wählen
            if (enabled_ & kHudSelection) select_squad(e.a, SquadPick::Replace, ctx);
            return true;
        case Action::SquadAssign:  // 0x71b(n), Strg, L_4a79bc: Trupp zur Auswahl dazu
            if (enabled_ & kHudSelection) select_squad(e.a, SquadPick::Add, ctx);
            return true;
        case Action::SquadAlt:  // 0x71c(n), Alt, L_4a7a91 "Group %d stored": Auswahl als Trupp speichern
            if (enabled_ & kHudSelection) store_squad(e.a, ctx);
            return true;
        case Action::Formation:  // 0x728(a), L_4a7f7b: 0x21e(a) wie agg_1..4, also der Verhaltensmodus
            if (enabled_ & kHudAggression) set_behaviour(e.a, ctx);
            return true;
        case Action::HudSlot:  // 0x731(a), L_4a8030 "Set formation[%d]: %s"
            if (enabled_ & kHudFormations) set_formation(e.a, "Taste", ctx);
            return true;
        case Action::CancelCommand:  // state_reset_47ca20, obj_5b7f08_clear1d14
            clear_pending();
            last_command_ = "abgebrochen";
            return true;
        case Action::SkipSequence:
            push_skip(ctx);
            return true;
        case Action::TacMapCycle:  // F10
            cycle_map();
            return true;
        case Action::HudMessage715:  // Tab: 0x715 schaltet zwischen 0x713 (an) und 0x714 (aus)
            shown_ = !shown_;
            apply_visibility();
            return true;
        default:
            return false;
    }
}

}  // namespace restta::ui::ingame
