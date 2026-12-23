// HUD des Einsatzes (ui/ingame/hud.h). Belege im Kopf des Headers.
#include "ui/ingame/hud.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/preset_table.h"
#include "game/units/type_catalog.h"
#include "ui/ingame/end_view.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iterator>
#include <utility>

namespace restta::ui::ingame {

namespace units = game::units;

namespace {

constexpr Argb kObjectiveColour = 0xffcfe1ff;  // fn_4a90f0, string_draw_5386a0
constexpr Argb kPressedColour = 0xffff0000;    // gedrückter Befehl (draw_quad_offset_4accf0 mit white32)
constexpr Argb kWhite = 0xffffffff;
// ABWEICHUNG (schlicht): Markierungen der gewählten Plätze. Das Original markiert über slots_draw_all_4acc00
// (draw_quad_offset_4accf0, 0xffffed52 bzw. 0xffffa800); hier white32 halbdurchsichtig grün, aktuelle Einheit mit
// gelbem Rand wie im Referenzbild. Gesicht und Rangsymbol je Platz seit w7-hud-ton (draw_portraits).
constexpr Argb kSelectedColour = 0x6060ff60;
// Sprechkopf (widget_draw_530ae0): Gesicht 0xffffff, Beschriftung 0xcfe1ff, Alpha = (int)(Deckkraft · 255) & 0xff
// (0x55c314 = 255.0); Rahmen ohne Alpha (list58_call_53a780_53b030).
constexpr Argb kHeadFaceRgb = 0x00ffffff;
constexpr Argb kHeadCaptionRgb = 0x00cfe1ff;
// Ein- und Ausblenden des Sprechkopfs: Bildzeit / 0,25 je Takt (fn_530700 +0x40 = 0x3e800000).
constexpr float kHeadFadeSeconds = 0.25f;
// Kinobalken: Höhe Zustand · 64 (0x55c6a0), Wechsel in 0,5 s (send_1213_to_5b7ffc_52cf50 mit 0x3f000000).
constexpr float kLetterboxHeight = 64.0f;
constexpr float kLetterboxSeconds = 0.5f;
constexpr float kTickSeconds = 1.0f / 30.0f;
constexpr Argb kLetterboxColour = 0xff000000;
constexpr Argb kOccupiedColour = 0x40c8c8ff;
constexpr Argb kCurrentColour = 0xffffff00;
constexpr float kFormationPanelInset = 18.0f;  // 0x55c758
constexpr float kCompassMinWidth = 1024.0f;    // 0x55c810: darunter Kompass halb groß
constexpr int kHealthBoxFirst = 1000;          // Boxen 1000 + i im Rahmen StrikeTeam (panel_build_4ad2a0)

// Box einer B2D-Datei mit Textur über textures (gleiche Regel wie build_frame_widget, ui/frame_widget.cpp).
FrameBox make_box(const assets::B2dDocument& doc, const assets::B2dBitmap& b, const TextureLookup& textures) {
    FrameBox box;
    box.id = b.id;
    box.rect =
        RectF::xywh(static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.w), static_cast<float>(b.h));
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
        case 0:
            return "stealth";
        case 1:
            return "normal";
        case 2:
            return "aggressive";
        case 3:
            return "berserk";
        default:
            return "?";
    }
}

std::string format(const char* fmt, ...) RESTTA_PRINTF(1, 2);
std::string format(const char* fmt, ...) {
    char buf[512];
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start setzt es
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

std::string id_list(const std::vector<units::UnitId>& ids) {
    std::string s;
    for (const units::UnitId id : ids) {
        if (!s.empty()) s += ',';
        s += std::to_string(id);
    }
    return s.empty() ? "-" : s;
}

// Platz eines Knopfs der Gruppe g (0..2): sechs Plätze der Reihe und der rechte Platz (slots_dispatch_6_plus_1_4ace30;
// Lage der PB-Zeilen in hud.b2d: slot_1..6 und slot_19 in Reihe 1).
std::array<int, 7> group_slots(int g) {
    const int r = kSlotRowSize * g;
    return {r, r + 1, r + 2, r + 3, r + 4, r + 5, kSpecialistPlaceFirst + g};
}

// Platz der Waffe in der Hand: Unit::active_weapon, wenn belegt, sonst der erste belegte, -1 ohne. Dieselbe Regel wie
// game::WeaponSystem::active_slot (im Original Bit 0 von +0x24 der Antwort auf 0x247, entry_flag1_or_minus1_4ab320).
int hand_slot(const units::Unit& u) {
    const auto armed = [&u](int i) { return u.weapons[static_cast<size_t>(i)].type != units::kNoType; };
    if (u.active_weapon >= 0 && u.active_weapon < units::kWeaponSlots && armed(u.active_weapon)) return u.active_weapon;
    for (int i = 0; i < units::kWeaponSlots; ++i)
        if (armed(i)) return i;
    return -1;
}

// Anteil des Vorrats: Munition durch den Höchstvorrat beim Ausrüsten; unbegrenzt oder ohne Höchstwert voll.
float ammo_share(const units::WeaponState& w) {
    if (w.type == units::kNoType) return 0.0f;
    if (w.ammo < 0) return 1.0f;
    if (w.max_ammo <= 0) return w.ammo > 0 ? 1.0f : 0.0f;
    return std::clamp(static_cast<float>(w.ammo) / static_cast<float>(w.max_ammo), 0.0f, 1.0f);
}

// Typname aus dem Katalog, leer für kNoType und unbekannte Nummern.
std::string_view type_name_of(units::TypeId type) {
    const auto types = units::type_table();
    return type >= 0 && static_cast<size_t>(type) < types.size() ? types[static_cast<size_t>(type)].name
                                                                 : std::string_view{};
}

// Porträt oder Typsymbol quadratisch in einen Platz: oben bündig, waagerecht mittig.
RectF square_in(const RectF& slot) {
    const float side = std::min(slot.width(), slot.height());
    return RectF::xywh(slot.x0 + (slot.width() - side) * 0.5f, slot.y0, side, side);
}

}  // namespace

// ------------------------------------------------------------------------------------------------ freie Funktionen

std::string_view command_name(int bit) {
    static constexpr std::string_view kStd[kStdCommandCount] = {
        "move",           "stop",   "attack",         "hold",   "guard",         "light",         "waypoints",
        "goto_waypoints", "patrol", "retrieval_zone", "bounce", "bug_retrieval", "truck_control",
    };
    static constexpr std::string_view kUnique[4] = {"unique_1", "unique_2", "unique_3", "unique_4"};
    if (bit >= 0 && bit < kStdCommandCount) return kStd[bit];
    if (bit >= kStdCommandCount && bit < kCommandBits) return kUnique[bit - kStdCommandCount];
    return "?";
}

std::string_view special_command_name(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::CallRetrieval:
            return "call_retrieval";
        case SpecialCommand::Truck:
            return "truck";
        case SpecialCommand::Bounce:
            return "bounce";
        case SpecialCommand::BugPickup:
            return "bug_pickup";
        default:
            break;
    }
    static constexpr std::string_view kUnique[] = {
        "heal",      "repair",  "sense_bug",    "control_mind",   "force_shield", "psychic_shadow",
        "lay_mines", "medevac", "snipe",        "detonate_mines", "cloak",        "power_shield",
        "airstrike", "spy_cam", "micro_rocket", "artillery",
    };
    const int k = static_cast<int>(c) - static_cast<int>(SpecialCommand::Heal);
    return k >= 0 && k < static_cast<int>(std::size(kUnique)) ? kUnique[static_cast<size_t>(k)] : "?";
}

int original_special_index(SpecialCommand c) {
    if (c == SpecialCommand::CallRetrieval) return kSpecialCallRetrieval;
    // Index = Schlüssel der Box in commands_unique (hud.b2d): Heal 0, Repair 1, SenseBug 2, ControlMind 3, ForceShield
    // 4, PsychicShadow 5, LayMines 6, Medevac 7, Snipe 8, DetonateMines 9, Cloak 10, PowerShield 11, (12 ist
    // CallRetrieval), Airstrike 13, SpyCam 14, MicroRocket 15, Artillery 16.
    const int k = static_cast<int>(c) - static_cast<int>(SpecialCommand::Heal);
    if (k < 0) return -1;
    return k < kSpecialCallRetrieval ? k : k + 1;
}

SpecialAim special_aim(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::Heal:
        case SpecialCommand::Repair:
        case SpecialCommand::Medevac:
        case SpecialCommand::ControlMind:
            return SpecialAim::Unit;
        case SpecialCommand::LayMines:
        case SpecialCommand::SpyCam:
            return SpecialAim::Ground;
        case SpecialCommand::Airstrike:
        case SpecialCommand::Artillery:
        case SpecialCommand::MicroRocket:
            return SpecialAim::Either;
        default:
            return SpecialAim::None;
    }
}

int special_std_bit(SpecialCommand c) {
    switch (c) {
        case SpecialCommand::Truck:
            return static_cast<int>(StdCommand::TruckControl);  // Ext COM3, command_13
        case SpecialCommand::Bounce:
            return static_cast<int>(StdCommand::Bounce);  // Ext COM1, command_11
        case SpecialCommand::BugPickup:
            return static_cast<int>(StdCommand::BugRetrieval);  // Ext COM2, command_12
        case SpecialCommand::CallRetrieval:
            return -1;
    }
    return -1;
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
        case 0:
            return units::Behaviour::Stealth;
        case 2:
            return units::Behaviour::Aggressive;
        case 3:
            return units::Behaviour::Berserk;
        default:
            return units::Behaviour::Normal;
    }
}

int level_from_behaviour(units::Behaviour b) {
    switch (b) {
        case units::Behaviour::Stealth:
            return 0;
        case units::Behaviour::Aggressive:
            return 2;
        case units::Behaviour::Berserk:
            return 3;
        case units::Behaviour::Normal:
            return 1;
    }
    return 1;
}

std::string_view pending_name(PendingCommand p) {
    switch (p) {
        case PendingCommand::None:
            return "-";
        case PendingCommand::Move:
            return "move";
        case PendingCommand::Attack:
            return "attack";
        case PendingCommand::Guard:
            return "guard";
        case PendingCommand::Special:
            return "special";
    }
    return "?";
}

// ------------------------------------------------------------------------------------------------ Lebensring

HealthRing health_ring(float health, float max_health) {
    // slot_fade_quad_4ac960: r = 1, wenn Leben >= Höchstwert (oder der Quotient über 1 liegt), sonst Leben /
    // Höchstwert.
    float r = 1.0f;
    if (!(health >= max_health)) {
        r = health / max_health;
        if (r > 1.0f) r = 1.0f;
    }
    if (!(r > 0.0f)) r = 0.0f;  // ABWEICHUNG: tot oder ohne Höchstwert kein negativer Winkel (das Original prüft nicht)
    // draw_rotated_quad_flat_4aca20: __ftol schneidet ab.
    const uint32_t red = static_cast<uint32_t>(static_cast<int>(r * 111.0f + 114.0f)) & 0xffu;
    const uint32_t gb = static_cast<uint32_t>(static_cast<int>((1.0f - r) * 58.0f)) & 0xffu;
    return HealthRing{(1.0f - r) * 2.4f, 0xff000000u | (red << 16) | (gb << 8) | gb};
}

// ------------------------------------------------------------------------------------------------ Hud

Hud::Hud() {
    ui_.on_event = [this](const WidgetEvent& e) { on_widget(e); };
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

Hud::~Hud() = default;

bool Hud::build(const assets::B2dDocument& doc, const TextureLookup& textures, int width, int height,
                const assets::B2dDocument* talking_head, const assets::B2dDocument* common) {
    textures_ = textures;
    talking_head_icons_.clear();
    rank_icons_.clear();
    misc_icons_.clear();
    if (common) {
        // w8-hud: MiscIcons für das Leer-Symbol (slot_entry_draw_4ac7a0, table_entry_4aeb70).
        if (const assets::B2dFrame* f = common->find_frame(kMiscIconsFrame))
            misc_icons_ = make_boxes(*common, *f, textures);
        if (const assets::B2dFrame* f = common->find_frame(kTalkingHeadIconsFrame))
            talking_head_icons_ = make_boxes(*common, *f, textures);
        if (const assets::B2dFrame* f = common->find_frame(kRankIconsFrame))
            rank_icons_ = make_boxes(*common, *f, textures);
        // unit_type_icons_load_4b08e0: je Typ das Bild mit dem Typnamen, nur mit Textur.
        type_icons_.clear();
        if (const assets::B2dFrame* f = common->find_frame(kUnitTypeIconsFrame))
            for (const assets::B2dBitmap& bm : f->bitmaps)
                if (const FrameBox b = make_box(*common, bm, textures); b.drawn()) type_icons_.emplace_back(bm.name, b);
        if (talking_head_icons_.empty() || rank_icons_.empty())
            log::warn("HUD: %s ohne [%s] oder [%s]", std::string(kCommonB2dPath).c_str(),
                      std::string(kTalkingHeadIconsFrame).c_str(), std::string(kRankIconsFrame).c_str());
    }
    // Alles vom vorigen Aufbau verwerfen.
    std::vector<Widget*> old;
    for (const auto& c : ui_.widgets().children()) old.push_back(c.get());
    for (Widget* w : old) ui_.destroy(*w);
    strike_ = command_ = info_ = formation_panel_widget_ = Panel{};
    strike_end_ = strike_end2_ = nullptr;
    buttons_.fill(nullptr);
    design_rects_.clear();
    strike_slots_ = StrikeSlots{};  // Plätze gehören zum Einsatz
    slot_type_icon_.fill(nullptr);
    current_type_icon_ = nullptr;
    greyout_tex_ = textures ? textures(kGreyoutSpritePath) : kNoTexture;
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
        return &ui_.emplace<FrameWidget>(
            RectF::xywh(0, 0, frame_w_[static_cast<size_t>(index)], frame_h_[static_cast<size_t>(index)]),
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
    // Lage aller Widgets in der HUD-Fläche, wie gebaut; layout streckt sie auf logische Pixel.
    auto remember = [this](auto&& self, const Widget& parent) -> void {
        for (const auto& c : parent.children()) {
            design_rects_.emplace_back(c.get(), c->rect);
            self(self, *c);
        }
    };
    remember(remember, ui_.widgets());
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
    if (!head)
        log::warn("HUD: %s fehlt, ohne Sprechkopf (%s)", std::string(kTalkingHeadB2dPath).c_str(),
                  head.error().c_str());
    // icon_tables_load_4ae7e0: Symbole aus common/common.b2d.
    auto common = assets::load_b2d(fs, kCommonB2dPath);
    if (!common)
        log::warn("HUD: %s fehlt, ohne Gesicht im Sprechkopf und ohne Rangsymbole (%s)",
                  std::string(kCommonB2dPath).c_str(), common.error().c_str());
    if (!build(*doc, textures, width, height, head ? &*head : nullptr, common ? &*common : nullptr))
        return Error{"HUD: Rahmen fehlen in hud/hud.b2d"};
    return Ok{};
}

void Hud::layout(int width, int height) {
    width_ = width;
    height_ = height;
    scale_ = hud_scale(width, height, integer_scale_, max_scale_);
    ui_.widgets().rect = RectF::xywh(0, 0, static_cast<float>(width), static_cast<float>(height));
    for (const auto& [wdg, design] : design_rects_) wdg->rect = scale_.to_screen(design);
    const float w = scale_.width, h = scale_.height, f = scale_.factor;
    auto place = [f](Widget* wdg, float x, float y) {
        if (!wdg) return;
        wdg->rect = RectF::xywh(x * f, y * f, wdg->rect.width(), wdg->rect.height());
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

void Hud::set_scale_options(bool integer_scale, float max_scale) {
    integer_scale_ = integer_scale;
    max_scale_ = max_scale;
    if (built_) layout(width_, height_);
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
        set_formation(id - kFormButtonFirst, "Knopf", ctx);
    } else if (id >= kWeaponButtonFirst && id < kWeaponButtonFirst + 2) {
        // Integration Welle 9: weapon_1/2 (0x246 an die gewählten Einheiten) nimmt die Waffe des Platzes in die Hand.
        mission::Command cmd;
        cmd.kind = mission::CommandKind::Weapon;
        cmd.weapon = id - kWeaponButtonFirst;
        issue(cmd, ctx, "waffe " + std::to_string(cmd.weapon + 1));
    } else {
        // tech_* (0x246 Technik der Einheit wechseln), is (0x734): nicht umgesetzt.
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

// ------------------------------------------------------------------------------------------------ Sonderbefehle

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
            case SpecialCommand::CallRetrieval:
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

void Hud::update_specials(const units::UnitList& list, const units::Unit* cur) {
    special_bits_ = cur && special_source_ ? special_source_(*cur) : 0;
    special_slot_.fill(-1);
    special_locked_.fill(false);
    // ORIGINAL: Der Leutnant (Platz +0xdbc, panel_slot_buttons_update_4ab6f0 setzt dann Bit 0x1000) hat "call
    // retrieval" immer; frei ist der Knopf nur ohne Schalter 0x100 in +0x28 (Fall 12 der Tabelle 0x4abd7c, L_4ab9c2).
    // Das Referenzbild 3175-d3d-off-95s.png (C1M1A) zeigt das Bild darum gesperrt in command_14. Hier: mit Quelle und
    // ohne Bit das Bild ohne Freigabe; klicken lässt sich nur der freie Knopf.
    const bool leader = special_source_ && cur && cur->has(units::UnitLeader);
    uint32_t locked = cur && special_locked_source_ ? special_locked_source_(*cur) : 0;
    if (leader) locked |= special_bit(SpecialCommand::CallRetrieval);
    // panel_slot_buttons_update_4ab6f0: Sonderbefehle aufsteigend nach Index in command_14..17.
    int k = 0;
    for (int index = 0; index < kCommandBits; ++index)
        for (int v = 0; v < kSpecialCommandCount; ++v) {
            const auto c = static_cast<SpecialCommand>(v);
            if (original_special_index(c) != index) continue;
            const bool on = (special_bits_ & special_bit(c)) != 0;
            if (!on && !(locked & special_bit(c))) continue;
            if (k < kSpecialButtonCount) {
                special_locked_[static_cast<size_t>(k)] = !on;
                special_slot_[static_cast<size_t>(k++)] = v;
            } else {
                // ABWEICHUNG: Das Original bricht mit bt_fatal ab (0x56cc00, "more than 4 special command").
                log::warn("HUD: Einheit %u hat mehr als 4 Sonderbefehle, %s entfällt", static_cast<unsigned>(cur->id),
                          std::string(special_command_name(c)).c_str());
            }
        }
    for (int s = 0; s < k; ++s)
        if (!special_locked_[static_cast<size_t>(s)]) current_mask_ |= command_bit(kStdCommandCount + s);
    for (const SpecialCommand c : {SpecialCommand::Truck, SpecialCommand::Bounce, SpecialCommand::BugPickup})
        if (special_bits_ & special_bit(c)) current_mask_ |= command_bit(special_std_bit(c));

    // Truck-Modus (+0xf70 = 0x1000) gilt im Original für das ganze HUD. Hier: eine Einheit der Leiste hat das Bit.
    bool mode = false;
    if (special_source_)
        for (const units::UnitId id : slots_)
            if (const units::Unit* u = list.find(id); u && (special_source_(*u) & special_bit(SpecialCommand::Truck))) {
                mode = true;
                break;
            }
    // ORIGINAL: owner_set_mode_f70_4ade10(1) löscht beim Eintritt in den Modus Bit 0 von +0x3054 (Truck steht); der
    // nächste Druck schickt also "an".
    if (mode && !truck_mode_) truck_on_ = false;
    truck_mode_ = mode;
}

// ------------------------------------------------------------------------------------------------ Munition

void Hud::update_ammo(const units::Unit* cur) {
    // Das Original zeichnet den Anteil aus der Antwort auf 0x247 (+0x08, +0x0c, Herkunft nicht belegt, vermutet
    // Munition / Vorrat beim Ausrüsten); hier WeaponState::ammo durch max_ammo (13.37 c).
    has_weapon_ = false;
    active_weapon_ = -1;
    ammo_bar_ = 0.0f;
    weapon_empty_ = {false, false};
    weapon_ammo_ = {-1, -1};
    weapon_max_ = {-1, -1};
    if (!cur || !cur->alive()) return;
    const int hand = hand_slot(*cur);
    if (hand < 0) return;
    has_weapon_ = true;
    ammo_bar_ = ammo_share(cur->weapons[static_cast<size_t>(hand)]);
    active_weapon_ = hand < 2 ? hand : -1;
    for (size_t k = 0; k < 2; ++k) {
        const units::WeaponState& w = cur->weapons[k];
        weapon_ammo_[k] = w.ammo;
        weapon_max_[k] = w.max_ammo;
        // slot_entry_draw_4ac7a0: Leer-Symbol, wenn der Platz eine Waffe hat (Typ != -1) und ihr Anteil <= 0 ist.
        weapon_empty_[k] = w.type != units::kNoType && !(ammo_share(w) > 0.0f);
    }
}

void Hud::draw_unit_info_extras(Canvas& canvas) const {
    if (!info_.frame || !info_.frame->visible() || !has_weapon_) return;
    const RectF ir = hud_rect(*info_.frame);
    // Munitionsbalken (draw_quad_scaled_4ac4b0): Mitte = Box 1000 mit ganzzahliger Halbierung (panel_init_1644_4ad520),
    // linke obere Ecke = Mitte - Bildgröße / 2 (ganzzahlig), Breite und u auf den Anteil gekürzt.
    if (!frame_boxes_[kFrameAmmoBar].empty() && ammo_bar_ > 0.0f)
        if (const FrameBox* slot = info_.frame->find_box(kAmmoBarBox)) {
            const FrameBox& bar = frame_boxes_[kFrameAmmoBar].front();
            const int cx = static_cast<int>(slot->rect.x0) + static_cast<int>(slot->rect.width()) / 2;
            const int cy = static_cast<int>(slot->rect.y0) + static_cast<int>(slot->rect.height()) / 2;
            const int left = cx - static_cast<int>(bar.rect.width()) / 2;  // ganzzahlig wie das Original
            const int top = cy - static_cast<int>(bar.rect.height()) / 2;
            const float x0 = ir.x0 + static_cast<float>(left);
            const float y0 = ir.y0 + static_cast<float>(top);
            const float f = ammo_bar_;
            if (bar.drawn())
                canvas.quad(bar.texture, RectF{x0, y0, x0 + bar.rect.width() * f, y0 + bar.rect.height()},
                            RectF{bar.uv.x0, bar.uv.y0, bar.uv.x0 + bar.uv.width() * f, bar.uv.y1}, kWhite);
        }
    // Markierung der aktiven Waffe (draw_quad_offset_4accf0 mit dem Bild +0x20 = white32): Bildgröße, eine Einheit
    // links oben vor dem Knopf.
    if (active_weapon_ >= 0 && !frame_boxes_[kFrameWhite32].empty())
        if (const Button* b = buttons_[static_cast<size_t>(kWeaponButtonFirst + active_weapon_)]) {
            const FrameBox& white = frame_boxes_[kFrameWhite32].front();
            const RectF br = hud_rect(*b);
            draw_box_in(canvas, white, RectF::xywh(br.x0 - 1.0f, br.y0 - 1.0f, white.rect.width(), white.rect.height()),
                        kActiveWeaponColour);
        }
    // Leer-Symbol (quad_submit_53a900 mit MiscIcons[4]) oben links auf dem Knopf der leeren Waffe.
    if (const FrameBox* icon = find_in(misc_icons_, kNoAmmoIcon); icon && icon->drawn())
        for (int k = 0; k < 2; ++k)
            if (weapon_empty_[static_cast<size_t>(k)])
                if (const Button* b = buttons_[static_cast<size_t>(kWeaponButtonFirst + k)]) {
                    const RectF br = hud_rect(*b);
                    draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()),
                                kWhite);
                }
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
    for (const int s : group_slots(group))
        if (const units::UnitId id = slot_unit(s); id != units::kNoUnit) ctx.units.select(id);
    selection_changed(ctx);
}

void Hud::select_squad(int squad, bool add, HudContext& ctx) {
    if (!add) ctx.units.clear_selection();
    std::vector<units::UnitId> ids;
    ctx.units.for_each([&](const units::Unit& u) {
        if (u.squad == squad && u.side == units::Side::Human) ids.push_back(u.id);
    });
    for (const units::UnitId id : ids) ctx.units.select(id);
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
    // L_4a7a91 ("Group %d stored" 0x56c8b0, nur n = 1..9): +0x3060 |= 1 << (n + 7) über L_4a8880.
    if (squad >= 1 && squad <= 9) push_hud_state(1u << (squad + 7), ctx);
}

bool Hud::on_action(const input::ActionEvent& e, HudContext& ctx) {
    using input::Action;
    switch (e.action) {
        case Action::HudCommand:
            // 0x727(a, b), L_4a7d30: a = 1 drückt command_(b + 1), wenn der Befehl erlaubt ist; a = 0 führt einen
            // Sonderbefehl der gewählten Einheit aus (Maske +0xdc4), den es hier noch nicht gibt.
            if (e.a == 1) {
                if (e.b >= 0 && e.b < kCommandBits && button_usable(kCommandButtonFirst + e.b)) press_command(e.b, ctx);
            } else {
                // L_4a7d98: b ist der Index des Sonderbefehls (Strg+R: 12 "call retrieval"); hat die Einheit ihn,
                // drückt 0x81f den Knopf, auf dem er liegt.
                int id = -1;
                for (int v = 0; v < kSpecialCommandCount && id < 0; ++v)
                    if (original_special_index(static_cast<SpecialCommand>(v)) == e.b)
                        id = special_button(static_cast<SpecialCommand>(v));
                if (id >= 0 && button_usable(id))
                    press_command(id - kCommandButtonFirst, ctx);
                else
                    log::debug("HUD: Sonderbefehl %d nicht frei", e.b);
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
            if (enabled_ & kHudFormations) set_formation(e.a, "Taste", ctx);
            return true;
        case Action::CancelCommand:  // state_reset_47ca20, obj_5b7f08_clear1d14
            clear_pending();
            last_command_ = "abgebrochen";
            return true;
        case Action::SkipSequence: {  // 0x934 an die Mission (Esc): nur ENDGAME wertet es aus (mission::kSignalSkip)
            game::GameEvent skip;
            skip.kind = game::EventKind::ScriptSignal;
            skip.text = std::string(mission::kSignalSkip);
            ctx.events.push(std::move(skip));
            return true;
        }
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
    end_view_ = status.end_view;
    enabled_ = status.hud_enabled;
    // Kennt ein Skript nur die Befehlsbits (alle Bits ab 17 null), bleiben die übrigen Gruppen frei (hud.h).
    if ((enabled_ & ~kCommandMask) == 0) enabled_ |= kHudAggression | kHudFormations | kHudSelection | kHudEquipment;
    dialogue_ = status.dialogue;
    // Zieltext (w8-hud): ein zusammengesetzter Text des Skripts (MissionStatus::objective_text, C1M2 "%s %d %s"
    // 0x56dd30 aus 0x292, Zahl, 0x293) geht vor der Locale-Zeile; jeder Wechsel blinkt wie 0x72b mit b = 1.
    if (status.objective_line != objective_line_ || status.objective_text != objective_status_text_) {
        objective_line_ = status.objective_line;
        objective_status_text_ = status.objective_text;
        if (!objective_status_text_.empty())
            objective_text_ = objective_status_text_;
        else
            objective_text_ = objective_line_ >= 0 && locale_ ? locale_(objective_line_) : std::string();
        blink_ticks_ = objective_line_ >= 0 || !objective_status_text_.empty() ? kObjectiveBlinkTicks : 0;
    } else if (blink_ticks_ > 0) {
        --blink_ticks_;
    }

    // Plätze der Leiste (ui/ingame/strike_slots.h).
    strike_slots_.update(list, [this](const units::Unit& u) {
        const SlotPortrait p = slot_portraits_ ? slot_portraits_(u) : SlotPortrait{};
        return StrikeSlots::Standing{p.rank, p.experience, p.kills, p.hp};
    });
    slot_health_.fill(0.0f);
    for (int i = 0; i < kSlotCount; ++i) slots_[static_cast<size_t>(i)] = strike_slots_.present(i);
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
        for (const int s : {0, 6, 12}) {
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
    update_specials(list, cur);  // ergänzt current_mask_ um die Knöpfe der Sonderbefehle
    update_ammo(cur);
    current_level_ = cur ? level_from_behaviour(cur->behaviour) : 1;
    if (pending_ != PendingCommand::None && !cur) clear_pending();

    // Gesicht und Rang je Platz und für UnitInfo (w7-hud-ton); ohne Gesicht das Typsymbol (w10-hud).
    const auto symbol_of = [this](const units::Unit* u, TextureId face) -> const FrameBox* {
        return u && face == kNoTexture ? type_icon(type_name_of(u->type)) : nullptr;
    };
    for (int i = 0; i < kSlotCount; ++i) {
        const units::UnitId id =
            slots_[static_cast<size_t>(i)] != units::kNoUnit ? slots_[static_cast<size_t>(i)] : strike_slots_.fallen(i);
        const units::Unit* u = list.find(id);
        SlotPortrait p;
        if (u && slot_portraits_) p = slot_portraits_(*u);
        slot_portrait_[static_cast<size_t>(i)] = p;
        slot_face_tex_[static_cast<size_t>(i)] = face_texture(p.face, false);
        slot_type_icon_[static_cast<size_t>(i)] = symbol_of(u, slot_face_tex_[static_cast<size_t>(i)]);
    }
    current_portrait_ = cur && slot_portraits_ ? slot_portraits_(*cur) : SlotPortrait{};
    current_face_tex_ = face_texture(current_portrait_.face, false);
    current_type_icon_ = symbol_of(cur, current_face_tex_);
    current_health_ = cur ? cur->health : 0.0f;
    current_max_health_ = cur ? cur->max_health : 0.0f;
    for (size_t k = 0; k < current_weapon_icons_.size(); ++k) {
        current_weapon_icons_[k] = nullptr;
        std::string& type = current_portrait_.weapons[k];
        // Angeschlossene ohne Zugeintrag: das Symbol der Waffe, die die Einheit trägt (im Original hat jedes Mitglied
        // einen Eintrag, panel_slots_refresh_4ab3c0).
        if (type.empty() && cur && cur->has(units::UnitStrikeTeam)) type = type_name_of(cur->weapons[k].type);
        if (!type.empty()) current_weapon_icons_[k] = type_icon(type);
    }
    update_talking_head(status);
    // Kinobalken (Nachricht 8 des Objekts 0x5b7ffc, vermutet linear wie die Blende).
    const float step = kTickSeconds / kLetterboxSeconds;
    if (letterbox_ < letterbox_target_)
        letterbox_ = std::min(letterbox_target_, letterbox_ + step);
    else if (letterbox_ > letterbox_target_)
        letterbox_ = std::max(letterbox_target_, letterbox_ - step);
    if (std::fabs(letterbox_ - letterbox_target_) < 1e-4f) letterbox_ = letterbox_target_;  // Rundung der Summe

    if (!built_) return;
    apply_visibility();
    // Freigaben (command_buttons_update_4a98f0 schaltet Flag 4 der Knöpfe; greyout.ppm über gesperrten).
    for (int i = 0; i < kSlotCount; ++i)
        if (Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)])
            b->enabled = (enabled_ & kHudSelection) && slots_[static_cast<size_t>(i)] != units::kNoUnit;
    for (int g = 0; g < kGroupCount; ++g)
        if (Button* b = buttons_[static_cast<size_t>(kGroupButtonFirst + g)]) {
            bool any = false;
            for (const int s : group_slots(g)) any = any || slots_[static_cast<size_t>(s)] != units::kNoUnit;
            b->enabled = (enabled_ & kHudSelection) && any;
        }
    if (Button* b = buttons_[kFormationIconButton]) b->enabled = (enabled_ & kHudFormations) != 0;
    for (int bit = 0; bit < kCommandBits; ++bit)
        if (Button* b = buttons_[static_cast<size_t>(kCommandButtonFirst + bit)])
            b->enabled = (enabled_ & command_bit(bit)) && (current_mask_ & command_bit(bit));
    for (int k = 0; k < 2; ++k) {
        if (Button* b = buttons_[static_cast<size_t>(kWeaponButtonFirst + k)])
            b->enabled =
                (enabled_ & kHudEquipment) && cur && cur->weapons[static_cast<size_t>(k)].type != units::kNoType;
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
        if (Button* b = buttons_[static_cast<size_t>(kFormButtonFirst + k)])
            b->enabled = (enabled_ & kHudFormations) != 0;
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

// ------------------------------------------------------------------------------------------------ Sprechkopf,
// Gesichter

const FrameBox* Hud::head_icon(int head) const {
    return head >= 0 ? find_in(talking_head_icons_, head) : nullptr;
}

const FrameBox* Hud::rank_icon(int rank) const {
    return rank >= 0 ? find_in(rank_icons_, rank) : nullptr;
}

const FrameBox* Hud::type_icon(std::string_view type_name) const {
    for (const auto& [name, icon] : type_icons_)
        if (files::iequals(name, type_name)) return &icon;
    return nullptr;
}

TextureId Hud::face_texture(int face, bool lit) {
    const auto faces = game::units::face_table();
    if (face < 0 || face >= static_cast<int>(faces.size()) || !textures_) return kNoTexture;
    // renderer_view_reset_4aebb0: Bild +0x0c (hervorgehoben) bei c == 1, sonst +0x08.
    const std::string_view path =
        lit ? faces[static_cast<size_t>(face)].icon_lit : faces[static_cast<size_t>(face)].icon;
    return path.empty() ? kNoTexture : textures_(path);
}

// fn_530700: Nachricht 0x1716 setzt Bild (+0x30 = table_entry_4aec60(Symbole, Kopf)) und Beschriftung (+0x44 = Zeile);
// Nachricht 8 führt die Deckkraft +0x38 mit Bildzeit / 0,25 auf das Ziel +0x3c (1 beim Start einer Zeile, 0 nach dem
// Ende des Tons). Die Deckkraft liefert in der Engine audio::Voice (Quelle der Integration).
void Hud::update_talking_head(const mission::MissionStatus& status) {
    if (status.dialogue_number != talking_head_number_) {
        talking_head_number_ = status.dialogue_number;
        talking_head_ticks_ = 0;
    } else if (status.dialogue_number >= 0) {
        ++talking_head_ticks_;
    }
    std::optional<TalkingHeadView> view;
    if (talking_head_source_) {
        view = talking_head_source_();
    } else {
        // Ohne Ton: Bild und Zeile aus dem STTH_DEF des Status (Zeile 1), Deckkraft wie Nachricht 8. Das Ausblenden
        // beginnt hier erst, wenn die Steuerung den Dialog beendet (im Original nach dem Ende des Tons, also vorher).
        const float step = kTickSeconds / kHeadFadeSeconds;
        TalkingHeadView t = talking_head_;
        if (status.dialogue_number >= 0) {
            t.head = status.dialogue_def.head;
            t.caption_line = status.dialogue_def.text_line;
            t.alpha = std::min(1.0f, t.alpha + step);
            view = t;
        } else if (t.alpha > 0.0f) {
            t.alpha = std::max(0.0f, t.alpha - step);
            if (t.alpha > 0.0f) view = t;
        }
    }
    const int old_line = talking_head_.caption_line;
    talking_head_ = view ? *view : TalkingHeadView{};
    talking_head_.alpha = std::clamp(talking_head_.alpha, 0.0f, 1.0f);
    if (!view) {
        talking_head_text_.clear();
    } else if (talking_head_.caption_line != old_line || talking_head_text_.empty()) {
        // ABWEICHUNG: Zeile 0 und negative Zeilen ohne Text (widget_draw_530ae0 prüft nur +0x44 != 0).
        talking_head_text_ =
            talking_head_.caption_line > 0 && locale_ ? locale_(talking_head_.caption_line) : std::string();
    }
}

void Hud::draw_portraits(Canvas& canvas) const {
    // Gesicht und Rangsymbol je belegtem Platz (vor den Markierungen der Auswahl), Gefallene grau.
    const RectF full{0.0f, 0.0f, 1.0f, 1.0f};
    for (int i = 0; i < kSlotCount; ++i) {
        const Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)];
        const bool fallen = strike_slots_.fallen(i) != units::kNoUnit;
        if (!b || (slots_[static_cast<size_t>(i)] == units::kNoUnit && !fallen)) continue;
        const RectF br = hud_rect(*b);
        // Gesicht laut Auftrag w7-hud-ton (nicht belegt; das Referenzbild 3175-d3d-off-95s.png zeigt im Platz eher ein
        // Typsymbol aus UnitTypeIcons, Index über +0x20 der Typtabelle 0x5b7b3c, Herkunft offen): Bild der
        // Gesichtertabelle 0x592488 +0x08, quadratisch in die Höhe bzw. Breite des Platzes eingepasst, oben bündig und
        // waagerecht mittig. Ohne Gesicht das Typsymbol an derselben Stelle (ABWEICHUNG: im Original hat jedes
        // Mitglied ein Gesicht, hier fehlt Angeschlossenen der Zugeintrag).
        if (const TextureId t = slot_face_tex_[static_cast<size_t>(i)]; t != kNoTexture)
            canvas.quad(t, square_in(br), full, kWhite);
        else if (const FrameBox* icon = slot_type_icon_[static_cast<size_t>(i)])
            draw_box_in(canvas, *icon, square_in(br), kWhite);
        // Rangsymbol (slot_icons_submit_4abdb0): RankIcons[Rang] rechts oben, x = rechte Kante - Breite - 2, y = oben
        // + 2.
        if (const FrameBox* r = rank_icon(slot_portrait_[static_cast<size_t>(i)].rank); r && r->drawn())
            canvas.quad(r->texture,
                        RectF::xywh(br.x1 - r->rect.width() - kRankIconMargin, br.y0 + kRankIconMargin, r->rect.width(),
                                    r->rect.height()),
                        r->uv, kWhite);
        // slots_draw_all_4acc00: über den Einträgen der Gefallenen das Bild greyout.ppm (+0xf6c).
        if (fallen && greyout_tex_ != kNoTexture) canvas.quad(greyout_tex_, br, full, kWhite);
    }
}

void Hud::draw_talking_head(Canvas& canvas, const TextRenderer& text) const {
    if (talking_head_boxes_.empty() || (talking_head_.head < 0 && talking_head_.alpha <= 0.0f)) return;
    const float w = scale_.width;
    // widget_draw_530ae0: x = Breite der Anzeige - Rahmenbreite (+0x4c), y aus Nachricht 0x1215 an das Objekt 0x5b7ffc
    // (die Kinobalken, draw_bars_52cec0); Handler 0x52ca80 gibt Grad (+0x10) mal 64.0 (0x55c6a0) zurück.
    const float x = std::floor(w) - talking_head_w_;
    const float y = letterbox_ * kLetterboxHeight;
    canvas.set_layer(kLayerOverlay);
    for (const FrameBox& b : talking_head_boxes_) draw_box(canvas, b, x, y, kWhite);
    const uint32_t a = static_cast<uint32_t>(static_cast<int>(talking_head_.alpha * 255.0f) & 0xff) << 24;
    // Gesicht: Box 1 des Rahmens, Bild TalkingHeadIcons[Kopf] in seiner Größe (quad_submit_53a900, z 1.5).
    if (const FrameBox* face_box = find_in(talking_head_boxes_, kTalkingHeadFaceBox))
        if (const FrameBox* icon = head_icon(talking_head_.head); icon && icon->drawn())
            canvas.quad(
                icon->texture,
                RectF::xywh(x + face_box->rect.x0, y + face_box->rect.y0, icon->rect.width(), icon->rect.height()),
                icon->uv, a | kHeadFaceRgb);
    // Beschriftung: Locale-Zeile rechtsbündig an der rechten Kante der Box 2, oben bündig, Schrift 1 mit Schatten
    // (string_draw_minus_width_shadow_538860, z 1.0).
    if (!talking_head_text_.empty())
        if (const FrameBox* cap = find_in(talking_head_boxes_, kTalkingHeadCaptionBox)) {
            canvas.set_layer(kLayerText);
            TextStyle st;
            st.font = FontId::TextBlocks;
            st.colour = a | kHeadCaptionRgb;
            st.align = TextAlign::Right;
            st.shadow = true;
            st.shadow_colour = a;
            text.draw(canvas, talking_head_text_, x + cap->rect.x1, y + cap->rect.y0, st);
        }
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

void Hud::draw_widgets(Canvas& canvas, const Widget& parent) const {
    // Wie UiRoot::draw (Elter vor den Kindern), aber in der HUD-Fläche.
    for (const auto& c : parent.children()) {
        if (!c->visible()) continue;
        c->draw(canvas, hud_rect(*c));
        draw_widgets(canvas, *c);
    }
}

void Hud::draw(Canvas& screen, const TextRenderer& text) const {
    if (!built_) return;
    // Ab hier alles in der HUD-Fläche; ScaledCanvas streckt auf logische Pixel.
    ScaledCanvas canvas(screen, scale_);
    const float w = scale_.width, h = scale_.height;
    // Endsequenz (ENDGAME): das Skript hält das HUD aus (send_714 je Bild), gezeichnet wird nur die Liste mit Blende.
    if (end_view_.active && end_view_.hud_hidden) {
        draw_end_view(canvas, text, end_view_, {locale_, w, h});
        return;
    }
    canvas.set_layer(kLayerFrames);
    // Kinobalken oben und unten (draw_bars_52cec0, Höhe Zustand · 64; vermutet schwarz, das Original zeichnet Box 0x65
    // einer Liste des Objekts 0x5b7ff8).
    // Integration Welle 7: als volle Farbfläche (kNoTexture). Die Box White32 aus hud.b2d ist nicht durchgehend
    // deckend, im Lauf blieben von den Balken nur die Ränder (Bild welle7-m6-c1m1a-ss1-sprechkopf.png vor der
    // Korrektur).
    if (letterbox_ > 0.0f) {
        const float bar = letterbox_ * kLetterboxHeight;
        canvas.quad(kNoTexture, RectF{0.0f, 0.0f, w, bar}, RectF{}, kLetterboxColour);
        canvas.quad(kNoTexture, RectF{0.0f, h - bar, w, h}, RectF{}, kLetterboxColour);
    }
    if (scope_painter_) {
        scope_painter_(canvas, text, w, h);
        canvas.set_layer(kLayerFrames);
    }
    // InfoBar bei (0, 0), immer (fn_4a90f0 nach dem Kompass), außer im Zielfernrohr (0x714 blendet das HUD aus).
    for (const FrameBox& b : frame_boxes_[kFrameInfoBar])
        if (!scope_painter_) draw_box(canvas, b, 0, 0, kWhite);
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
    if (scope_painter_) return;

    // Lebensring der aktuellen Einheit vor dem Rahmen UnitInfo (fn_4a90f0: slot_fade_quad_4ac960 vor
    // list58_call_53a780_53b030, z 2.0 hinter 1.8), um die feste Mitte, nicht relativ zum Rahmen.
    if (info_.frame && info_.frame->visible() && !frame_boxes_[kFrameHealthDial].empty()) {
        const FrameBox& d = frame_boxes_[kFrameHealthDial].front();
        if (d.drawn()) {
            const HealthRing ring = health_ring(current_health_, current_max_health_);
            const float dw = d.rect.width(), dh = d.rect.height();
            canvas.set_layer(kLayerFrames - 1);
            canvas.quad_rotated(d.texture, RectF::xywh(kHealthRingX - dw * 0.5f, kHealthRingY - dh * 0.5f, dw, dh),
                                d.uv, ring.colour, ring.angle, kHealthRingX, kHealthRingY);
            canvas.set_layer(kLayerFrames);
        }
    }

    // Leisten mit Knöpfen (Rahmen vor den Kindern).
    draw_widgets(canvas, ui_.widgets());

    canvas.set_layer(kLayerOverlay);
    // Plätze: Gesundheit (Boxen 1000 + i, Bild health_small), Auswahl, aktuelle Einheit.
    if (strike_.frame && strike_.frame->visible()) {
        const RectF sr = hud_rect(*strike_.frame);
        const FrameBox* bar =
            frame_boxes_[kFrameHealthSmall].empty() ? nullptr : &frame_boxes_[kFrameHealthSmall].front();
        const FrameBox* white = frame_boxes_[kFrameWhite32].empty() ? nullptr : &frame_boxes_[kFrameWhite32].front();
        for (int i = 0; i < kSlotCount; ++i) {
            const Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)];
            if (!b || slots_[static_cast<size_t>(i)] == units::kNoUnit) continue;
            const RectF br = hud_rect(*b);
            if (white && slot_face_tex_[static_cast<size_t>(i)] == kNoTexture &&
                !slot_type_icon_[static_cast<size_t>(i)])
                draw_box_in(canvas, *white, br, kOccupiedColour);
            if (bar)
                if (const FrameBox* hb = strike_.frame->find_box(kHealthBoxFirst + i)) {
                    const RectF r = hb->rect.offset(sr.x0, sr.y0);
                    const float fill = r.width() * slot_health_[static_cast<size_t>(i)];
                    draw_box_in(canvas, *bar, RectF{r.x0, r.y0, r.x0 + fill, r.y1}, kWhite);
                }
        }
        draw_portraits(canvas);
        if (white) {
            // Auswahl und aktuelle Einheit erst nach allen Plätzen.
            for (int i = 0; i < kSlotCount; ++i) {
                const Button* b = buttons_[static_cast<size_t>(kSlotButtonFirst + i)];
                const units::UnitId id = slots_[static_cast<size_t>(i)];
                if (!b || id == units::kNoUnit) continue;
                const RectF br = hud_rect(*b);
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
            const RectF br = hud_rect(*b);
            if (bit == pressed_command_ && pending_ != PendingCommand::None && white)
                draw_box_in(canvas, *white, br, kPressedColour);
            if (const FrameBox* icon = box(kFrameCommandsStd, bit); icon && bit < kStdCommandCount)
                draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()),
                            b->enabled ? kWhite : dimmed_colour(kWhite));
            // command_14..17: Bild des Sonderbefehls aus commands_unique (Box = Index, panel_slot_buttons_update_4ab6f0
            // kopiert +0x2aa8 + 0x34 · Index in den Knopf); unbelegte bleiben ohne Bild und gesperrt.
            if (bit >= kStdCommandCount) {
                const int v = special_slot_[static_cast<size_t>(bit - kStdCommandCount)];
                if (v >= 0)
                    if (const FrameBox* icon =
                            box(kFrameCommandsUnique, original_special_index(static_cast<SpecialCommand>(v))))
                        draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()),
                                    b->enabled ? kWhite : dimmed_colour(kWhite));
            }
            if (!b->enabled && grey) draw_box_in(canvas, *grey, br, kWhite);
        }
    }
    // Großes Gesicht der aktuellen Einheit in UnitInfo (fn_4a90f0: Tabelle 0x592488 +0x08 über
    // renderer_view_reset_4aebb0, 64 x 64 bei (41, 56) im Rahmen).
    if (info_.frame && info_.frame->visible()) {
        const RectF ir = hud_rect(*info_.frame);
        const RectF face = RectF::xywh(ir.x0 + kUnitInfoFaceX, ir.y0 + kUnitInfoFaceY, kFaceSize, kFaceSize);
        if (current_face_tex_ != kNoTexture)
            canvas.quad(current_face_tex_, face, RectF{0.0f, 0.0f, 1.0f, 1.0f}, kWhite);
        else if (current_type_icon_)
            draw_box_in(canvas, *current_type_icon_, face, kWhite);
    }
    // Waffensymbole in weapon_1/2 (panel_slots_refresh_4ab3c0 setzt sie als Knopfbild, gezeichnet in ihrer Größe an der
    // linken oberen Ecke). ABWEICHUNG: hier über den Knopf gezeichnet, das Knopfbild selbst bleibt.
    if (info_.frame && info_.frame->visible())
        for (size_t k = 0; k < current_weapon_icons_.size(); ++k) {
            const FrameBox* icon = current_weapon_icons_[k];
            const Button* b = buttons_[kWeaponButtonFirst + k];
            if (!icon || !b) continue;
            const RectF br = hud_rect(*b);
            draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()), kWhite);
        }
    // Munitionsbalken, aktive Waffe, Leer-Symbol (slot_entry_draw_4ac7a0, w8-hud).
    draw_unit_info_extras(canvas);
    // Sprechkopf: TalkingHeadPanel rechtsbündig mit Gesicht und Beschriftung (widget_draw_530ae0).
    draw_talking_head(canvas, text);
    canvas.set_layer(kLayerOverlay);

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
    if (talking_head_.head >= 0 || talking_head_.alpha > 0.0f) {
        const FrameBox* icon = head_icon(talking_head_.head);
        out.push_back(format("sprechkopf_gesicht: %d %s", talking_head_.head,
                             icon ? (icon->drawn() ? "bild" : "ohne_textur") : "fehlt"));
        out.push_back(format("sprechkopf_zeile: line%d \"%s\"", talking_head_.caption_line,
                             debug::utf8_from_cp1252(talking_head_text_).c_str()));
        out.push_back(format("sprechkopf_deckkraft: %.3f", static_cast<double>(talking_head_.alpha)));
        out.push_back(format("sprechkopf_zeit: %llu ticks", static_cast<unsigned long long>(talking_head_ticks_)));
        out.push_back(format("sprechkopf_quelle: %s", talking_head_source_ ? "ton" : "status"));
    } else {
        out.push_back("sprechkopf_gesicht: -");
    }
    int taken = 0, fallen = 0, joined = 0;
    for (int i = 0; i < kSlotCount; ++i) {
        const units::UnitId present = slots_[static_cast<size_t>(i)];
        const units::UnitId u = present != units::kNoUnit ? present : strike_slots_.fallen(i);
        if (u == units::kNoUnit) continue;
        ++(present != units::kNoUnit ? taken : fallen);
        if (strike_slots_.joined(i)) ++joined;
        const SlotPortrait& p = slot_portrait_[static_cast<size_t>(i)];
        const FrameBox* r = rank_icon(p.rank);
        out.push_back(format("leiste: platz %d einheit %u gesicht %d%s rang %d%s%s%s", i + 1, static_cast<unsigned>(u),
                             p.face,
                             slot_face_tex_[static_cast<size_t>(i)] != kNoTexture ? " bild"
                             : slot_type_icon_[static_cast<size_t>(i)]            ? " typsymbol"
                                                                                  : " ohne_bild",
                             p.rank, r ? " symbol" : " ohne_symbol", strike_slots_.joined(i) ? " angeschlossen" : "",
                             present != units::kNoUnit ? "" : " gefallen"));
    }
    out.push_back(format("plaetze: %d belegt, %d gefallen, %d angeschlossen, %d ohne platz", taken, fallen, joined,
                         strike_slots_.homeless()));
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
        out.push_back(format("waffe_%zu: %s%s", k + 1,
                             current_portrait_.weapons[k].empty() ? "-" : current_portrait_.weapons[k].c_str(),
                             current_weapon_icons_[k] ? " symbol" : ""));
    out.push_back(format("kinobalken: %.3f", static_cast<double>(letterbox_)));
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
            meaning =
                u ? format("platz %d einheit %u", id + 1, static_cast<unsigned>(u)) : format("platz %d leer", id + 1);
        } else if (id < kFormationIconButton) {
            meaning = format("gruppe %d", id - kGroupButtonFirst + 1);
        } else if (id == kFormationIconButton) {
            meaning = "formationsleiste";
        } else if (id < kWeaponButtonFirst) {
            meaning = format("befehl %d %s", id - kCommandButtonFirst,
                             std::string(command_name(id - kCommandButtonFirst)).c_str());
        } else if (id < kTechButtonFirst) {
            meaning = format("waffe %d", id - kWeaponButtonFirst + 1);
        } else if (id < kAggButtonFirst) {
            meaning = format("technik %d", id - kTechButtonFirst + 1);
        } else if (id < kFormButtonFirst) {
            meaning = format("modus %s", std::string(behaviour_name(id - kAggButtonFirst)).c_str());
        } else if (id < kIconSwapButton) {
            meaning = format("formation %s",
                             std::string(formation_templates()[static_cast<size_t>(id - kFormButtonFirst)]).c_str());
        } else {
            meaning = "symbole";
        }
        bool visible = true;
        for (const Widget* p = b; p; p = p->parent()) visible = visible && p->visible();
        const RectF r = b->screen_rect();
        out.push_back(format("knopf: %s %s %s mitte %d,%d", b->control_name.c_str(), meaning.c_str(),
                             !visible     ? "versteckt"
                             : b->enabled ? "frei"
                                          : "gesperrt",
                             static_cast<int>(std::floor((r.x0 + r.x1) * 0.5f)),
                             static_cast<int>(std::floor((r.y0 + r.y1) * 0.5f))));
    }
    // w8-hud: Zieltext, Sonderbefehle mit Knopf (Klickziel für click), HudState, Munition.
    out.push_back(std::string("zieltext_quelle: ") + (!objective_status_text_.empty() ? "text"
                                                      : objective_line_ >= 0          ? "zeile"
                                                                                      : "-"));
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
        const int id = special_button(c);
        const Button* b = button(id);
        if (!b) {
            out.push_back(format("sonderbefehl: %s knopf -", std::string(special_command_name(c)).c_str()));
            continue;
        }
        bool visible = true;
        for (const Widget* p = b; p; p = p->parent()) visible = visible && p->visible();
        out.push_back(format("sonderbefehl: %s knopf %s %s", std::string(special_command_name(c)).c_str(),
                             b->control_name.c_str(),
                             !visible     ? "versteckt"
                             : b->enabled ? "frei"
                                          : "gesperrt"));
    }
    for (int k = 0; k < kSpecialButtonCount; ++k)
        if (special_locked_[static_cast<size_t>(k)] && special_slot_[static_cast<size_t>(k)] >= 0)
            out.push_back(format(
                "sonderbefehl: %s knopf command_%d gesperrt (nicht frei)",
                std::string(special_command_name(static_cast<SpecialCommand>(special_slot_[static_cast<size_t>(k)])))
                    .c_str(),
                kStdCommandCount + 1 + k));
    out.push_back(format("truck: %s%s", truck_on_ ? "an" : "aus", truck_mode_ ? "" : " (ohne modus)"));
    out.push_back(format("hudstate: 0x%08x", static_cast<unsigned>(hud_state_)));
    if (has_weapon_) {
        out.push_back(format("munition: anteil %.3f aktiv %d", static_cast<double>(ammo_bar_), active_weapon_ + 1));
        for (size_t k = 0; k < 2; ++k)
            out.push_back(format("munition_%zu: %d/%d%s", k + 1, weapon_ammo_[k], weapon_max_[k],
                                 weapon_empty_[k] ? " leer" : ""));
    } else {
        out.push_back("munition: -");
    }
    return out;
}

}  // namespace restta::ui::ingame
