// HUD des Einsatzes (ui/ingame/hud.h). Belege im Kopf des Headers.
#include "ui/ingame/hud.h"

#include "core/files.h"
#include "core/log.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <utility>

namespace restta::ui::ingame {

namespace units = game::units;

namespace {

constexpr Argb kObjectiveColour = 0xffcfe1ff;  // fn_4a90f0, string_draw_5386a0
constexpr Argb kPressedColour = 0xffff0000;    // gedrückter Befehl (draw_quad_offset_4accf0 mit white32)
constexpr Argb kWhite = 0xffffffff;
// ABWEICHUNG (schlicht): Markierungen der Plätze. Das Original zeichnet Gesichter (Tabelle 0x592488) und Rangsymbole
// (uniticon.b2d) je Platz; beides ist hier nicht angebunden. Gewählt: white32 halbdurchsichtig grün, aktuelle Einheit
// mit gelbem Rand wie im Referenzbild.
constexpr Argb kSelectedColour = 0x6060ff60;
constexpr Argb kOccupiedColour = 0x40c8c8ff;
constexpr Argb kCurrentColour = 0xffffff00;
constexpr float kFormationPanelInset = 18.0f;  // 0x55c758
constexpr float kCompassMinWidth = 1024.0f;    // 0x55c810: darunter Kompass halb groß
constexpr int kHealthBoxFirst = 1000;          // Boxen 1000 + i im Rahmen StrikeTeam (panel_build_4ad2a0)

// Box einer B2D-Datei mit Textur über textures (gleiche Regel wie build_frame_widget, ui/frame_widget.cpp).
FrameBox make_box(const assets::B2dDocument& doc, const assets::B2dBitmap& b, const TextureLookup& textures) {
    FrameBox box;
    box.id = b.id;
    box.rect = RectF::xywh(static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w),
                           static_cast<float>(b.h));
    box.uv = RectF{b.u, b.v, b.u + b.du, b.v + b.dv};
    if (const assets::B2dTexture* t = doc.find_texture(b.texture_uid)) {
        const std::string path = doc.texture_path(*t);
        if (!path.empty() && textures) box.texture = textures(path);
    }
    return box;
}

// Boxen eines Rahmens in der Listenreihenfolge des Originals (0x539e90 hängt vorn an, also umgekehrt zur Datei).
std::vector<FrameBox> make_boxes(const assets::B2dDocument& doc, const assets::B2dFrame& f,
                                 const TextureLookup& textures) {
    std::vector<FrameBox> out;
    out.reserve(f.bitmaps.size());
    for (auto it = f.bitmaps.rbegin(); it != f.bitmaps.rend(); ++it) out.push_back(make_box(doc, *it, textures));
    return out;
}

const FrameBox* find_in(const std::vector<FrameBox>& boxes, int id) {
    for (const FrameBox& b : boxes)
        if (b.id == id) return &b;
    return nullptr;
}

std::string_view button_name(int id) {
    const auto names = hud_button_names();
    return id >= 0 && id < static_cast<int>(names.size()) ? names[static_cast<size_t>(id)].name : std::string_view{};
}

std::string_view behaviour_name(int level) {
    switch (level) {
        case 0: return "stealth";
        case 1: return "normal";
        case 2: return "aggressive";
        case 3: return "berserk";
        default: return "?";
    }
}

std::string format(const char* fmt, ...) RESTTA_PRINTF(1, 2);
std::string format(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

std::string id_list(const std::vector<units::UnitId>& ids) {
    std::string s;
    for (units::UnitId id : ids) {
        if (!s.empty()) s += ',';
        s += std::to_string(id);
    }
    return s.empty() ? "-" : s;
}

// Platz eines Knopfs der Gruppe g (0..2): sechs Plätze der Reihe und der rechte Platz (slots_dispatch_6_plus_1_4ace30;
// Lage der PB-Zeilen in hud.b2d: slot_1..6 und slot_19 in Reihe 1).
std::array<int, 7> group_slots(int g) {
    return {6 * g, 6 * g + 1, 6 * g + 2, 6 * g + 3, 6 * g + 4, 6 * g + 5, 18 + g};
}

}  // namespace

// ------------------------------------------------------------------------------------------------ freie Funktionen

std::string_view command_name(int bit) {
    static constexpr std::string_view kStd[kStdCommandCount] = {
        "move",         "stop",           "attack",          "hold",   "guard",         "light",        "waypoints",
        "goto_waypoints", "patrol",       "retrieval_zone",  "bounce", "bug_retrieval", "truck_control",
    };
    static constexpr std::string_view kUnique[4] = {"unique_1", "unique_2", "unique_3", "unique_4"};
    if (bit >= 0 && bit < kStdCommandCount) return kStd[bit];
    if (bit >= kStdCommandCount && bit < kCommandBits) return kUnique[bit - kStdCommandCount];
    return "?";
}

uint32_t unit_command_mask(const units::Unit& u) {
    using SC = StdCommand;
    auto bit = [](SC c) { return command_bit(static_cast<int>(c)); };
    const uint32_t base = bit(SC::Move) | bit(SC::Stop) | bit(SC::Attack) | bit(SC::Hold);
    if (u.kind == units::UnitKind::Soldier)
        return base | bit(SC::Guard) | bit(SC::AssignWaypoints) | bit(SC::GotoWaypoints) | bit(SC::PatrolWaypoints);
    if (u.kind == units::UnitKind::Vehicle) return base;
    return 0;
}

units::Behaviour behaviour_from_level(int level) {
    switch (level) {
        case 0: return units::Behaviour::Stealth;
        case 2: return units::Behaviour::Aggressive;
        case 3: return units::Behaviour::Berserk;
        default: return units::Behaviour::Normal;
    }
}

int level_from_behaviour(units::Behaviour b) {
    switch (b) {
        case units::Behaviour::Stealth: return 0;
        case units::Behaviour::Aggressive: return 2;
        case units::Behaviour::Berserk: return 3;
        case units::Behaviour::Normal: return 1;
    }
    return 1;
}

std::string_view pending_name(PendingCommand p) {
    switch (p) {
        case PendingCommand::None: return "-";
        case PendingCommand::Move: return "move";
        case PendingCommand::Attack: return "attack";
        case PendingCommand::Guard: return "guard";
    }
    return "?";
}

// ------------------------------------------------------------------------------------------------ Hud

Hud::Hud() {
    ui_.on_event = [this](const WidgetEvent& e) { on_widget(e); };
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

Hud::~Hud() = default;

bool Hud::build(const assets::B2dDocument& doc, const TextureLookup& textures, int width, int height,
                const assets::B2dDocument* talking_head) {
    // Alles vom vorigen Aufbau verwerfen.
    std::vector<Widget*> old;
    for (const auto& c : ui_.widgets().children()) old.push_back(c.get());
    for (Widget* w : old) ui_.destroy(*w);
    strike_ = command_ = info_ = formation_panel_widget_ = Panel{};
    strike_end_ = strike_end2_ = nullptr;
    buttons_.fill(nullptr);
    talking_head_boxes_.clear();
    talking_head_w_ = 0;
    built_ = false;

    const auto frames = hud_frames();
    bool ok = true;
    for (size_t i = 0; i < frames.size(); ++i) {
        frame_boxes_[i].clear();
        frame_w_[i] = frame_h_[i] = 0;
        if (const assets::B2dFrame* f = doc.find_frame(frames[i].name)) {
            frame_boxes_[i] = make_boxes(doc, *f, textures);
            frame_w_[i] = static_cast<float>(f->width);
            frame_h_[i] = static_cast<float>(f->height);
        }
    }
    if (talking_head)
        if (const assets::B2dFrame* f = talking_head->find_frame(kTalkingHeadFrame)) {
            talking_head_boxes_ = make_boxes(*talking_head, *f, textures);
            talking_head_w_ = static_cast<float>(f->width);
        }

    // Abschluss der Leiste als eigene Bilder vor der Leiste (sie liegen links neben deren Bildern, x 0..32).
    auto end_frame = [&](int index) -> FrameWidget* {
        if (frame_boxes_[static_cast<size_t>(index)].empty()) return nullptr;
        return &ui_.emplace<FrameWidget>(RectF::xywh(0, 0, frame_w_[static_cast<size_t>(index)],
                                                     frame_h_[static_cast<size_t>(index)]),
                                         frame_boxes_[static_cast<size_t>(index)], frame_w_[static_cast<size_t>(index)],
                                         frame_h_[static_cast<size_t>(index)]);
    };
    strike_end_ = end_frame(kFrameStrikeTeamEnd);
    strike_end2_ = end_frame(kFrameStrikeTeamEnd2);

    auto panel = [&](int index) -> Panel {
        Panel p;
        FrameSpec spec;
        spec.b2d_path = kHudB2dPath;
        spec.frame = frames[static_cast<size_t>(index)].name;
        spec.names = hud_button_names();
        spec.buttons = true;
        p.refs = build_frame_widget(ui_.widgets(), doc, spec, textures);
        p.frame = dynamic_cast<FrameWidget*>(p.refs.root);
        if (!p.frame) {
            log::error("HUD: Rahmen [%s] fehlt in %s", std::string(spec.frame).c_str(),
                       std::string(kHudB2dPath).c_str());
            ok = false;
            return p;
        }
        p.frame->frame_name = std::string(spec.frame);
        for (Button* b : p.refs.buttons)
            if (b && b->id >= 0 && b->id < kHudButtonCount) buttons_[static_cast<size_t>(b->id)] = b;
        return p;
    };
    // Reihenfolge wie fn_4a90f0: StrikeTeam, Formationsleiste, Command, UnitInfo.
    strike_ = panel(kFrameStrikeTeam);
    formation_panel_widget_ = panel(kFrameFormationPanel);
    command_ = panel(kFrameCommand);
    info_ = panel(kFrameUnitInfo);
    if (!ok) return false;

    // Knopfbilder, die das Original nach dem Bauen aus anderen Rahmen kopiert:
    // - form_1..8: Normalbild = Box i aus "formation" (panel_slots_init_4ada40, Vorlagen +0xf80 aus panel_build_4ad2a0)
    for (int i = 0; i < kFormCount; ++i)
        if (Button* b = buttons_[static_cast<size_t>(kFormButtonFirst + i)])
            if (const FrameBox* fb = box(kFrameFormation, i)) b->set_image(ButtonState::Normal, button_image(*fb));
    // - Farben beim Anlegen der Plätze und Befehle (panel_build_4ad2a0, 0x4ad880): gedrückt 0xffc8c8c8, Zeiger darüber
    //   0xffc8c8ff.
    for (Button* b : buttons_) {
        if (!b) continue;
        b->pressed_fallback = 0xffc8c8c8;
        b->hover_fallback = 0xffc8c8ff;
    }
    built_ = true;
    layout(width, height);
    apply_visibility();
    log::info("HUD: %s gebaut, %d Knöpfe, Fläche %dx%d", std::string(kHudB2dPath).c_str(),
              static_cast<int>(std::count_if(buttons_.begin(), buttons_.end(), [](Button* b) { return b; })), width,
              height);
    return true;
}

Status Hud::load(const files::FileSystem& fs, const TextureLookup& textures, int width, int height) {
    Diagnostics diag;
    auto doc = assets::load_b2d(fs, kHudB2dPath, &diag);
    for (const Diagnostic& d : diag)
        log::warn("HUD: %s Zeile %d [%s] %s", std::string(kHudB2dPath).c_str(), d.line, d.code.c_str(), d.text.c_str());
    if (!doc) return Error{doc.error()};
    auto head = assets::load_b2d(fs, kTalkingHeadB2dPath);
    if (!head) log::warn("HUD: %s fehlt, ohne Sprechkopf (%s)", std::string(kTalkingHeadB2dPath).c_str(),
                         head.error().c_str());
    if (!build(*doc, textures, width, height, head ? &*head : nullptr))
        return Error{"HUD: Rahmen fehlen in hud/hud.b2d"};
    return Ok{};
}

void Hud::layout(int width, int height) {
    width_ = width;
    height_ = height;
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    ui_.widgets().rect = RectF::xywh(0, 0, w, h);
    auto place = [](Widget* wdg, float x, float y) {
        if (!wdg) return;
        wdg->rect = RectF::xywh(x, y, wdg->rect.width(), wdg->rect.height());
    };
    // rects_update_screen_4ad1f0
    const float sx = w - frame_w_[kFrameStrikeTeam], sy = h - frame_h_[kFrameStrikeTeam];
    place(strike_.frame, sx, sy);
    place(strike_end_, sx, sy);
    place(strike_end2_, sx, sy);
    place(formation_panel_widget_.frame, sx - (frame_w_[kFrameFormationPanel] - kFormationPanelInset), sy);
    place(command_.frame, 0, h - frame_h_[kFrameCommand]);
    place(info_.frame, 0, 0);
}

Button* Hud::button(int id) const {
    return id >= 0 && id < kHudButtonCount ? buttons_[static_cast<size_t>(id)] : nullptr;
}

units::UnitId Hud::slot_unit(int slot) const {
    return slot >= 0 && slot < kSlotCount ? slots_[static_cast<size_t>(slot)] : units::kNoUnit;
}

const FrameBox* Hud::box(int frame, int id) const {
    if (frame < 0 || frame >= kHudFrameCount) return nullptr;
    return find_in(frame_boxes_[static_cast<size_t>(frame)], id);
}

void Hud::clear_pending() {
    pending_ = PendingCommand::None;
    pressed_command_ = -1;
}

bool Hud::over_hud(int x, int y) const {
    if (!built_) return false;
    const float fx = static_cast<float>(x), fy = static_cast<float>(y);
    for (const Widget* w : {static_cast<const Widget*>(strike_.frame), static_cast<const Widget*>(command_.frame),
                            static_cast<const Widget*>(info_.frame),
                            static_cast<const Widget*>(formation_panel_widget_.frame)}) {
        if (!w || !w->visible()) continue;
        if (w->screen_rect().contains(fx, fy)) return true;
    }
    return false;
}

// ------------------------------------------------------------------------------------------------ Eingabe

void Hud::tick_input(const input::InputFrame& in, HudContext& ctx) {
    if (!built_) return;
    ctx_ = &ctx;
    left_pressed_ = (in.mouse().pressed & platform::MouseLeft) != 0;
    ctrl_ = in.ctrl();
    ui_.update(in);
    ctx_ = nullptr;
    left_pressed_ = false;
}

void Hud::on_widget(const WidgetEvent& e) {
    // Knöpfe handeln beim Drücken (0x81f, L_4a8552), nur aus einem Linksklick dieses Ticks.
    if (e.type != UiEvent::PressBegin || !ctx_ || !left_pressed_) return;
    const auto* b = dynamic_cast<const Button*>(e.widget);
    if (!b || b->id < 0) return;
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
    if (id >= kSlotButtonFirst && id < kSlotButtonFirst + kSlotCount) {
        select_slot(id - kSlotButtonFirst, ctrl_, ctx);
    } else if (id >= kGroupButtonFirst && id < kGroupButtonFirst + kGroupCount) {
        select_group(id - kGroupButtonFirst, ctx);
    } else if (id == kFormationIconButton) {
        formation_panel_ = !formation_panel_;  // L_4a816d: +0x1c Bit 8 umschalten
        apply_visibility();
    } else if (id >= kCommandButtonFirst && id < kCommandButtonFirst + kCommandButtonCount) {
        press_command(id - kCommandButtonFirst, ctx);
    } else if (id >= kAggButtonFirst && id < kAggButtonFirst + kAggCount) {
        set_behaviour(id - kAggButtonFirst, ctx);  // L_4a8a97 bis L_4a8b2b: 0x21e(0..3)
    } else if (id >= kFormButtonFirst && id < kFormButtonFirst + kFormCount) {
        set_formation(id - kFormButtonFirst, "Knopf");
    } else {
        // weapon_*, tech_* (0x246 Waffe bzw. Technik der Einheit wechseln), is (0x734): nicht umgesetzt.
        log::info("HUD: Knopf %s ohne Wirkung (nicht umgesetzt)", std::string(button_name(id)).c_str());
    }
}

void Hud::press_command(int bit, HudContext& ctx) {
    if (bit < 0 || bit >= kCommandBits) return;
    ctx.events.push(game::EventKind::HudCommand, units::kNoUnit, units::kNoUnit, bit, 1);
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
        default:
            clear_pending();
            last_command_ = std::string(command_name(bit)) + " nicht umgesetzt";
            log::info("HUD: Befehl %s nicht umgesetzt", std::string(command_name(bit)).c_str());
            return;
    }
}

void Hud::issue(const mission::Command& cmd, HudContext& ctx, std::string_view how) {
    ctx.commands.issue(cmd);
    const std::vector<units::UnitId> ids = cmd.units.empty() ? ctx.units.selected() : cmd.units;
    last_command_ = std::string(how) + " an " + id_list(ids);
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

void Hud::set_formation(int index, std::string_view how) {
    const auto t = formation_templates();
    if (index < 0 || index >= static_cast<int>(t.size())) return;
    formation_ = index;
    last_command_ = format("formation %d %s (%s)", index, std::string(t[static_cast<size_t>(index)]).c_str(),
                           std::string(how).c_str());
    log::info("HUD: %s", last_command_.c_str());
}

void Hud::selection_changed(HudContext& ctx) {
    ctx.events.push(game::EventKind::SelectionChanged, units::kNoUnit, units::kNoUnit,
                    static_cast<int32_t>(ctx.units.selected().size()));
}

void Hud::select_slot(int slot, bool add, HudContext& ctx) {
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

void Hud::select_group(int group, HudContext& ctx) {
    if (group < 0 || group >= kGroupCount) return;
    if (!ctrl_) ctx.units.clear_selection();
    for (int s : group_slots(group))
        if (const units::UnitId id = slot_unit(s); id != units::kNoUnit) ctx.units.select(id);
    selection_changed(ctx);
}

void Hud::select_squad(int squad, bool add, HudContext& ctx) {
    if (!add) ctx.units.clear_selection();
    std::vector<units::UnitId> ids;
    ctx.units.for_each([&](const units::Unit& u) {
        if (u.squad == squad && u.side == units::Side::Human) ids.push_back(u.id);
    });
    for (units::UnitId id : ids) ctx.units.select(id);
    log::info("HUD: Trupp %d gewählt (%zu Einheiten)", squad, ids.size());
    selection_changed(ctx);
}

void Hud::store_squad(int squad, HudContext& ctx) {
    int n = 0;
    ctx.units.for_each([&](units::Unit& u) {
        if (u.selected()) {
            u.squad = squad;
            ++n;
        } else if (u.squad == squad) {
            u.squad = -1;
        }
    });
    log::info("HUD: Trupp %d gespeichert (%d Einheiten)", squad, n);
}

bool Hud::on_action(const input::ActionEvent& e, HudContext& ctx) {
    using input::Action;
    switch (e.action) {
        case Action::HudCommand:
            // 0x727(a, b), L_4a7d30: a = 1 drückt command_(b + 1), wenn der Befehl erlaubt ist; a = 0 führt einen
            // Sonderbefehl der gewählten Einheit aus (Maske +0xdc4), den es hier noch nicht gibt.
            if (e.a == 1) {
                if (e.b >= 0 && e.b < kCommandBits && button_usable(kCommandButtonFirst + e.b))
                    press_command(e.b, ctx);
            } else {
                log::debug("HUD: Sonderbefehl %d nicht umgesetzt", e.b);
            }
            return true;
        case Action::SquadSelect:  // 0x71a(n, Umschalt), L_4a797a "Group %d selected": Trupp wählen
            if (enabled_ & kHudSelection) select_squad(e.a, false, ctx);
            return true;
        case Action::SquadAssign:  // 0x71b(n), Strg, L_4a79bc: Trupp zur Auswahl dazu
            if (enabled_ & kHudSelection) select_squad(e.a, true, ctx);
            return true;
        case Action::SquadAlt:  // 0x71c(n), Alt, L_4a7a91 "Group %d stored": Auswahl als Trupp speichern
            if (enabled_ & kHudSelection) store_squad(e.a, ctx);
            return true;
        case Action::Formation:  // 0x728(a), L_4a7f7b: 0x21e(a) wie agg_1..4, also der Verhaltensmodus
            if (enabled_ & kHudAggression) set_behaviour(e.a, ctx);
            return true;
        case Action::HudSlot:  // 0x731(a), L_4a8030 "Set formation[%d]: %s"
            if (enabled_ & kHudFormations) set_formation(e.a, "Taste");
            return true;
        case Action::CancelCommand:  // state_reset_47ca20, obj_5b7f08_clear1d14
            clear_pending();
            last_command_ = "abgebrochen";
            return true;
        case Action::HudMessage715:  // Tab: 0x715 schaltet zwischen 0x713 (an) und 0x714 (aus)
            shown_ = !shown_;
            apply_visibility();
            return true;
        default:
            return false;
    }
}

// ------------------------------------------------------------------------------------------------ Stand

void Hud::update(const units::UnitList& list, const mission::MissionStatus& status) {
    ++ticks_;
    enabled_ = status.hud_enabled;
    // Kennt ein Skript nur die Befehlsbits (alle Bits ab 17 null), bleiben die übrigen Gruppen frei (hud.h).
    if ((enabled_ & ~kCommandMask) == 0) enabled_ |= kHudAggression | kHudFormations | kHudSelection | kHudEquipment;
    dialogue_ = status.dialogue;
    if (status.objective_line != objective_line_) {
        objective_line_ = status.objective_line;
        objective_text_ = objective_line_ >= 0 && locale_ ? locale_(objective_line_) : std::string();
        blink_ticks_ = objective_line_ >= 0 ? kObjectiveBlinkTicks : 0;  // 0x72b mit b = 1
    } else if (blink_ticks_ > 0) {
        --blink_ticks_;
    }

    // Plätze: Strike-Team nach platoon_slot (0x4a9820 übernimmt die 21 Plätze des Zugs), übrige Einheiten des
    // Strike-Teams ohne Platz in freie Plätze.
    slots_.fill(units::kNoUnit);
    slot_health_.fill(0.0f);
    std::vector<const units::Unit*> loose;
    list.for_each([&](const units::Unit& u) {
        if (!u.alive() || u.side != units::Side::Human || u.has(units::UnitHidden)) return;
        if (u.platoon_slot >= 0 && u.platoon_slot < kSlotCount && slots_[static_cast<size_t>(u.platoon_slot)] == 0)
            slots_[static_cast<size_t>(u.platoon_slot)] = u.id;
        else if (u.has(units::UnitStrikeTeam))
            loose.push_back(&u);
    });
    for (const units::Unit* u : loose)
        for (auto& s : slots_)
            if (s == units::kNoUnit) {
                s = u->id;
                break;
            }
    selected_slots_.fill(false);
    for (int i = 0; i < kSlotCount; ++i)
        if (const units::Unit* u = list.find(slots_[static_cast<size_t>(i)])) {
            slot_health_[static_cast<size_t>(i)] =
                u->max_health > 0 ? std::clamp(u->health / u->max_health, 0.0f, 1.0f) : 0.0f;
            selected_slots_[static_cast<size_t>(i)] = u->selected();
        }
    selected_ = list.selected();

    // Aktuelle Einheit (+0x30): bleibt, solange gewählt; sonst ein gewählter Platz, Vorrang 0, 6, 12 (0x4a9820), dann
    // der erste gewählte Platz, dann irgendeine gewählte eigene Einheit.
    const units::Unit* cur = list.find(current_);
    if (!cur || !cur->selected() || !cur->alive()) {
        current_ = units::kNoUnit;
        for (int s : {0, 6, 12}) {
            const units::Unit* u = list.find(slots_[static_cast<size_t>(s)]);
            if (u && u->selected()) {
                current_ = u->id;
                break;
            }
        }
        for (int s = 0; s < kSlotCount && current_ == units::kNoUnit; ++s) {
            const units::Unit* u = list.find(slots_[static_cast<size_t>(s)]);
            if (u && u->selected()) current_ = u->id;
        }
        if (current_ == units::kNoUnit)
            list.for_each([&](const units::Unit& u) {
                if (current_ == units::kNoUnit && u.selected() && u.side == units::Side::Human) current_ = u.id;
            });
        cur = list.find(current_);
    }
    current_mask_ = cur ? unit_command_mask(*cur) : 0;
    current_level_ = cur ? level_from_behaviour(cur->behaviour) : 1;
    if (pending_ != PendingCommand::None && !cur) clear_pending();

    if (!built_) return;
    apply_visibility();
    // Freigaben (command_buttons_update_4a98f0 schaltet Flag 4 der Knöpfe; greyout.ppm über gesperrten).
    for (int i = 0; i < kSlotCount; ++i)
        if (Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)])
            b->enabled = (enabled_ & kHudSelection) && slots_[static_cast<size_t>(i)] != units::kNoUnit;
    for (int g = 0; g < kGroupCount; ++g)
        if (Button* b = buttons_[static_cast<size_t>(kGroupButtonFirst + g)]) {
            bool any = false;
            for (int s : group_slots(g)) any = any || slots_[static_cast<size_t>(s)] != units::kNoUnit;
            b->enabled = (enabled_ & kHudSelection) && any;
        }
    if (Button* b = buttons_[kFormationIconButton]) b->enabled = (enabled_ & kHudFormations) != 0;
    for (int bit = 0; bit < kCommandBits; ++bit)
        if (Button* b = buttons_[static_cast<size_t>(kCommandButtonFirst + bit)])
            b->enabled = (enabled_ & command_bit(bit)) && (current_mask_ & command_bit(bit));
    for (int k = 0; k < 2; ++k) {
        if (Button* b = buttons_[static_cast<size_t>(kWeaponButtonFirst + k)])
            b->enabled = (enabled_ & kHudEquipment) && cur && cur->weapons[static_cast<size_t>(k)].type != units::kNoType;
        if (Button* b = buttons_[static_cast<size_t>(kTechButtonFirst + k)]) b->enabled = false;  // Technik fehlt
    }
    for (int k = 0; k < kAggCount; ++k)
        if (Button* b = buttons_[static_cast<size_t>(kAggButtonFirst + k)]) {
            b->enabled = (enabled_ & kHudAggression) && cur && cur->kind == units::UnitKind::Soldier;
            // Bild wie panel_init_1644_4ad520 und set_switch_4ae020: Stufe k zeigt Box k, die laufende Stufe Box k + 4.
            if (const FrameBox* fb = box(kFrameAgressionIcon, k == current_level_ ? k + 4 : k))
                b->set_image(ButtonState::Normal, button_image(*fb));
        }
    for (int k = 0; k < kFormCount; ++k)
        if (Button* b = buttons_[static_cast<size_t>(kFormButtonFirst + k)]) b->enabled = (enabled_ & kHudFormations) != 0;
    if (Button* b = buttons_[kIconSwapButton]) b->enabled = (enabled_ & kHudSelection) != 0;
}

void Hud::apply_visibility() {
    if (!built_) return;
    const bool unit = current_ != units::kNoUnit;
    if (strike_.frame) strike_.frame->set_visible(shown_);
    if (strike_end_) strike_end_->set_visible(shown_ && !formation_panel_);
    if (strike_end2_) strike_end2_->set_visible(shown_ && formation_panel_);
    if (formation_panel_widget_.frame) formation_panel_widget_.frame->set_visible(shown_ && formation_panel_);
    if (command_.frame) command_.frame->set_visible(shown_ && unit);
    if (info_.frame) info_.frame->set_visible(shown_ && unit);
}

// ------------------------------------------------------------------------------------------------ Zeichnen

void Hud::draw_box(Canvas& canvas, const FrameBox& b, float x, float y, Argb colour) const {
    if (!b.drawn()) return;
    canvas.quad(b.texture, b.rect.offset(x, y), b.uv, colour);
}

void Hud::draw_box_in(Canvas& canvas, const FrameBox& b, const RectF& dst, Argb colour) const {
    if (!b.drawn()) return;
    canvas.quad(b.texture, dst, b.uv, colour);
}

void Hud::draw(Canvas& canvas, const TextRenderer& text) const {
    if (!built_) return;
    const float w = static_cast<float>(width_), h = static_cast<float>(height_);
    canvas.set_layer(kLayerFrames);
    // InfoBar bei (0, 0), immer (fn_4a90f0 nach dem Kompass).
    for (const FrameBox& b : frame_boxes_[kFrameInfoBar]) draw_box(canvas, b, 0, 0, kWhite);
    // Kompass (draw_rotated_quad_4adbc0): Mitte (W - 64 · s, H - 138 - 64), vermutet Mitte statt Ecke.
    if (!frame_boxes_[kFrameCompass].empty()) {
        const FrameBox& c = frame_boxes_[kFrameCompass].front();
        const float s = w < kCompassMinWidth ? 0.5f : 1.0f;
        const float cw = c.rect.width() * s, ch = c.rect.height() * s;
        const float cx = w - frame_w_[kFrameCompass] * s, cy = h - frame_h_[kFrameStrikeTeam] - frame_h_[kFrameCompass];
        if (c.drawn())
            canvas.quad_rotated(c.texture, RectF::xywh(cx - cw * 0.5f, cy - ch * 0.5f, cw, ch), c.uv, kWhite,
                                compass_yaw_, cx, cy);
    }

    // Leisten mit Knöpfen (UiRoot zeichnet Rahmen vor den Kindern).
    ui_.draw(canvas);

    canvas.set_layer(kLayerOverlay);
    // Plätze: Gesundheit (Boxen 1000 + i, Bild health_small), Auswahl, aktuelle Einheit.
    if (strike_.frame && strike_.frame->visible()) {
        const RectF sr = strike_.frame->screen_rect();
        const FrameBox* bar = frame_boxes_[kFrameHealthSmall].empty() ? nullptr : &frame_boxes_[kFrameHealthSmall].front();
        const FrameBox* white = frame_boxes_[kFrameWhite32].empty() ? nullptr : &frame_boxes_[kFrameWhite32].front();
        for (int i = 0; i < kSlotCount; ++i) {
            const Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)];
            if (!b || slots_[static_cast<size_t>(i)] == units::kNoUnit) continue;
            const RectF br = b->screen_rect();
            if (white) draw_box_in(canvas, *white, br, kOccupiedColour);
            if (bar)
                if (const FrameBox* hb = strike_.frame->find_box(kHealthBoxFirst + i)) {
                    const RectF r = hb->rect.offset(sr.x0, sr.y0);
                    const float fill = r.width() * slot_health_[static_cast<size_t>(i)];
                    draw_box_in(canvas, *bar, RectF{r.x0, r.y0, r.x0 + fill, r.y1}, kWhite);
                }
        }
        if (white) {
            // Auswahl und aktuelle Einheit erst nach allen Plätzen.
            for (int i = 0; i < kSlotCount; ++i) {
                const Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)];
                const units::UnitId id = slots_[static_cast<size_t>(i)];
                if (!b || id == units::kNoUnit) continue;
                const RectF br = b->screen_rect();
                if (selected_slots_[static_cast<size_t>(i)]) draw_box_in(canvas, *white, br, kSelectedColour);
                if (id == current_) {
                    const float t = 1.0f;
                    draw_box_in(canvas, *white, RectF{br.x0, br.y0, br.x1, br.y0 + t}, kCurrentColour);
                    draw_box_in(canvas, *white, RectF{br.x0, br.y1 - t, br.x1, br.y1}, kCurrentColour);
                    draw_box_in(canvas, *white, RectF{br.x0, br.y0, br.x0 + t, br.y1}, kCurrentColour);
                    draw_box_in(canvas, *white, RectF{br.x1 - t, br.y0, br.x1, br.y1}, kCurrentColour);
                }
            }
        }
    }
    // Befehlsknöpfe: Bild aus commands_std (Box = Bit), gesperrte mit GreyOutFrame, gedrückter Befehl rot.
    if (command_.frame && command_.frame->visible()) {
        const FrameBox* grey = frame_boxes_[kFrameGreyOut].empty() ? nullptr : &frame_boxes_[kFrameGreyOut].front();
        const FrameBox* white = frame_boxes_[kFrameWhite32].empty() ? nullptr : &frame_boxes_[kFrameWhite32].front();
        for (int bit = 0; bit < kCommandBits; ++bit) {
            const Button* b = buttons_[static_cast<size_t>(kCommandButtonFirst + bit)];
            if (!b) continue;
            const RectF br = b->screen_rect();
            if (bit == pressed_command_ && pending_ != PendingCommand::None && white)
                draw_box_in(canvas, *white, br, kPressedColour);
            if (const FrameBox* icon = box(kFrameCommandsStd, bit); icon && bit < kStdCommandCount)
                draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()),
                            b->enabled ? kWhite : dimmed_colour(kWhite));
            if (!b->enabled && grey) draw_box_in(canvas, *grey, br, kWhite);
        }
    }
    // Sprechkopf solange ein Dialog läuft: TalkingHeadPanel rechtsbündig (widget_draw_530ae0), y vermutet. Gesicht
    // (Box 1) und Untertitel (Box 2) fehlen: MissionStatus nennt nur den Namen des Dialogs.
    if (!dialogue_.empty())
        for (const FrameBox& b : talking_head_boxes_) draw_box(canvas, b, w - talking_head_w_, kTalkingHeadY, kWhite);

    // Zielzeile bei (1, 1), Schrift 1, blinkt nach einer neuen Zeile (Bit 0x8000000 wechselt je Bild; hier je Tick).
    canvas.set_layer(kLayerText);
    if (!objective_text_.empty() && (blink_ticks_ == 0 || (ticks_ & 1) == 0)) {
        TextStyle st;
        st.font = FontId::TextBlocks;
        st.colour = kObjectiveColour;
        text.draw(canvas, objective_text_, 1.0f, 1.0f, st);
    }
}

// ------------------------------------------------------------------------------------------------ Debug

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
    reg_ = debug::Registration(
        registry, registry.add("hud", "hud: HUD des Einsatzes (Knöpfe mit Steuernamen und Freigabe, Zielzeile, "
                                      "Sprechkopf, Auswahl, letzter Befehl)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& l : debug_lines()) out.line(l);
                                   return debug::Outcome::done();
                               }));
}

std::vector<std::string> Hud::debug_lines() const {
    std::vector<std::string> out;
    out.push_back(format("hud: %s, gebaut %s, fläche %dx%d", shown_ ? "an" : "aus", built_ ? "ja" : "nein", width_,
                         height_));
    out.push_back(format("zielzeile: %d \"%s\"%s", objective_line_, debug::utf8_from_cp1252(objective_text_).c_str(),
                         blink_ticks_ > 0 ? " blinkt" : ""));
    out.push_back("sprechkopf: " + (dialogue_.empty() ? std::string("-") : dialogue_));
    out.push_back("auswahl: " + id_list(selected_));
    out.push_back(format("aktuell: %u", static_cast<unsigned>(current_)));
    out.push_back(format("freigabe: 0x%08x", static_cast<unsigned>(enabled_)));
    out.push_back("zeiger: " + std::string(pending_name(pending_)));
    out.push_back(format("modus: %s", std::string(behaviour_name(current_level_)).c_str()));
    out.push_back(formation_ >= 0 ? format("formation: %d %s", formation_,
                                           std::string(formation_templates()[static_cast<size_t>(formation_)]).c_str())
                                  : std::string("formation: -"));
    out.push_back(format("formationsleiste: %s", formation_panel_ ? "offen" : "zu"));
    out.push_back("letzter_befehl: " + (last_command_.empty() ? std::string("-") : last_command_));
    for (int id = 0; id < kHudButtonCount; ++id) {
        const Button* b = buttons_[static_cast<size_t>(id)];
        if (!b) continue;
        std::string meaning;
        if (id < kGroupButtonFirst) {
            const units::UnitId u = slots_[static_cast<size_t>(id)];
            meaning = u ? format("platz %d einheit %u", id + 1, static_cast<unsigned>(u)) : format("platz %d leer", id + 1);
        } else if (id < kFormationIconButton) {
            meaning = format("gruppe %d", id - kGroupButtonFirst + 1);
        } else if (id == kFormationIconButton) {
            meaning = "formationsleiste";
        } else if (id < kWeaponButtonFirst) {
            meaning = format("befehl %d %s", id - kCommandButtonFirst, std::string(command_name(id - kCommandButtonFirst)).c_str());
        } else if (id < kTechButtonFirst) {
            meaning = format("waffe %d", id - kWeaponButtonFirst + 1);
        } else if (id < kAggButtonFirst) {
            meaning = format("technik %d", id - kTechButtonFirst + 1);
        } else if (id < kFormButtonFirst) {
            meaning = format("modus %s", std::string(behaviour_name(id - kAggButtonFirst)).c_str());
        } else if (id < kIconSwapButton) {
            meaning = format("formation %s", std::string(formation_templates()[static_cast<size_t>(id - kFormButtonFirst)]).c_str());
        } else {
            meaning = "symbole";
        }
        bool visible = true;
        for (const Widget* p = b; p; p = p->parent()) visible = visible && p->visible();
        const RectF r = b->screen_rect();
        out.push_back(format("knopf: %s %s %s mitte %d,%d", b->control_name.c_str(), meaning.c_str(),
                             !visible ? "versteckt" : b->enabled ? "frei" : "gesperrt",
                             static_cast<int>(std::floor((r.x0 + r.x1) * 0.5f)),
                             static_cast<int>(std::floor((r.y0 + r.y1) * 0.5f))));
    }
    return out;
}

}  // namespace restta::ui::ingame
