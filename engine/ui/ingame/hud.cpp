// HUD des Einsatzes, Aufbau und Stand (ui/ingame/hud.h). Belege im Kopf des Headers.
#include "ui/ingame/hud.h"

#include "core/files.h"
#include "core/log.h"
#include "game/cloak.h"
#include "game/units/preset_table.h"
#include "game/units/type_catalog.h"
#include "ui/ingame/hud_detail.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <utility>

namespace restta::ui::ingame {

namespace units = game::units;
using hud_detail::find_in;
using hud_detail::group_slots;

namespace {

// The buttons of the extra places of mods: one row at the bottom of UnitInfo (155 x 156), sized as weapon_1.
constexpr float kExtraButtonSize = 32.0f;
constexpr float kExtraButtonY = 126.0f;
constexpr std::array<std::pair<int, const char*>, 4> kExtraButtons{{
    {tech_button(2), "tech_3"},
    {tech_button(3), "tech_4"},
    {weapon_button(2), "weapon_3"},
    {weapon_button(3), "weapon_4"},
}};

// Kinobalken: Wechsel in 0,5 s (send_1213_to_5b7ffc_52cf50 mit 0x3f000000).
constexpr float kLetterboxSeconds = 0.5f;
constexpr float kFormationPanelInset = 18.0f;  // 0x55c758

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
    if (units::is_mod_item(type)) return units::mod_item_key(type);
    const auto types = units::type_table();
    return type >= 0 && static_cast<size_t>(type) < types.size() ? types[static_cast<size_t>(type)].name
                                                                 : std::string_view{};
}

}  // namespace

// Gemeinsame Helfer (ui/ingame/hud_detail.h)

const FrameBox* hud_detail::find_in(const std::vector<FrameBox>& boxes, int id) {
    for (const FrameBox& b : boxes)
        if (b.id == id) return &b;
    return nullptr;
}

void hud_detail::draw_box_in(Canvas& canvas, const FrameBox& b, const RectF& dst, Argb colour) {
    if (!b.drawn()) return;
    canvas.quad(b.texture, dst, b.uv, colour);
}

std::string hud_detail::format(const char* fmt, ...) {
    char buf[512];
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start setzt es
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    return buf;
}

std::string hud_detail::id_list(const std::vector<units::UnitId>& ids) {
    std::string s;
    for (const units::UnitId id : ids) {
        if (!s.empty()) s += ',';
        s += std::to_string(id);
    }
    return s.empty() ? "-" : s;
}

std::array<int, 7> hud_detail::group_slots(int g) {
    std::array<int, 7> out{};
    for (int k = 0; k < kSlotRowSize; ++k) out[static_cast<size_t>(k)] = game_data::trooper_place(kSlotRowSize * g + k);
    out.back() = kSpecialistPlaceFirst + g;
    return out;
}

// Hud

Hud::Hud() {
    ui_.set_on_event([this](const WidgetEvent& e) { on_widget(e); });
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

Hud::~Hud() = default;

bool Hud::build(const Documents& docs, const TextureLookup& textures, int width, int height) {
    const assets::B2dDocument& doc = docs.hud;
    textures_ = textures;
    load_common(docs.common, textures);
    clear_built(textures);
    load_frames(doc, docs.talking_head, textures);
    // Abschluss der Leiste als eigene Bilder vor der Leiste (sie liegen links neben deren Bildern, x 0..32).
    strike_end_ = end_frame(kFrameStrikeTeamEnd);
    strike_end2_ = end_frame(kFrameStrikeTeamEnd2);
    // Reihenfolge wie fn_4a90f0: StrikeTeam, Formationsleiste, Command, UnitInfo.
    strike_ = build_panel(doc, kFrameStrikeTeam, textures);
    formation_panel_widget_ = build_panel(doc, kFrameFormationPanel, textures);
    command_ = build_panel(doc, kFrameCommand, textures);
    info_ = build_panel(doc, kFrameUnitInfo, textures);
    if (!strike_.frame || !formation_panel_widget_.frame || !command_.frame || !info_.frame) return false;
    add_platoon_places();
    init_button_images();
    add_extra_buttons();
    // Lage aller Widgets in der HUD-Fläche, wie gebaut; layout streckt sie auf logische Pixel.
    remember_design_rects(ui_.widgets());
    built_ = true;
    layout(width, height);
    apply_visibility();
    log::info("HUD: %s gebaut, %d Knöpfe, Fläche %dx%d", std::string(kHudB2dPath).c_str(),
              static_cast<int>(std::count_if(buttons_.begin(), buttons_.end(), [](Button* b) { return b; })), width,
              height);
    return true;
}

void Hud::add_extra_buttons() {
    if (!equipment_ || (equipment_->weapon_places <= 2 && equipment_->device_places <= 2)) return;
    float x = 6.0f;
    for (const auto& [id, name] : kExtraButtons) {
        Button& b = info_.frame->emplace<Button>(RectF::xywh(x, kExtraButtonY, kExtraButtonSize, kExtraButtonSize), id);
        b.set_control_name(name);
        b.set_image(ButtonState::Normal, {kNoTexture, {}, kExtraButtonSize, kExtraButtonSize});
        b.set_tint(0x80000000);  // no panel art behind it
        b.set_visible(false);
        buttons_[static_cast<size_t>(id)] = &b;
        x += kExtraButtonSize + 3.0f;
    }
}

void Hud::load_common(const assets::B2dDocument* common, const TextureLookup& textures) {
    talking_head_.set_icons({});
    rank_icons_.clear();
    misc_icons_.clear();
    if (!common) return;
    // w8-hud: MiscIcons für das Leer-Symbol (slot_entry_draw_4ac7a0, table_entry_4aeb70).
    if (const assets::B2dFrame* f = common->find_frame(kMiscIconsFrame))
        misc_icons_ = make_frame_boxes(*common, *f, textures);
    if (const assets::B2dFrame* f = common->find_frame(kTalkingHeadIconsFrame))
        talking_head_.set_icons(make_frame_boxes(*common, *f, textures));
    if (const assets::B2dFrame* f = common->find_frame(kRankIconsFrame))
        rank_icons_ = make_frame_boxes(*common, *f, textures);
    add_career_ranks();
    // unit_type_icons_load_4b08e0: je Typ das Bild mit dem Typnamen, nur mit Textur.
    type_icons_.clear();
    if (const assets::B2dFrame* f = common->find_frame(kUnitTypeIconsFrame))
        for (const assets::B2dBitmap& bm : f->bitmaps)
            if (const FrameBox b = make_frame_box(*common, bm, textures); b.drawn())
                type_icons_.emplace_back(bm.name, b);
    if (equipment_)  // the devices of mods, by the key type_name_of gives for them
        for (const units::ModDevice& d : equipment_->devices) {
            FrameBox b;
            b.rect = RectF::xywh(0.0f, 0.0f, kExtraButtonSize, kExtraButtonSize);
            b.uv = RectF{0.0f, 0.0f, 1.0f, 1.0f};
            b.texture = textures ? textures(d.icon) : kNoTexture;
            if (b.drawn()) type_icons_.emplace_back(std::string(units::mod_item_key(d.id)), b);
        }
    if (!talking_head_.has_icons() || rank_icons_.empty())
        log::warn("HUD: %s ohne [%s] oder [%s]", std::string(kCommonB2dPath).c_str(),
                  std::string(kTalkingHeadIconsFrame).c_str(), std::string(kRankIconsFrame).c_str());
}

void Hud::clear_built(const TextureLookup& textures) {
    // Alles vom vorigen Aufbau verwerfen.
    std::vector<Widget*> old;
    for (const auto& c : ui_.widgets().children()) old.push_back(c.get());
    for (Widget* w : old) ui_.destroy(*w);
    strike_ = command_ = info_ = formation_panel_widget_ = Panel{};
    strike_end_ = strike_end2_ = nullptr;
    buttons_.fill(nullptr);
    design_rects_.clear();
    strike_slots_ = StrikeSlots{layout_};  // Plätze gehören zum Einsatz
    map_ = TacticalMap{};                  // its frames were destroyed above
    slot_type_icon_.fill(nullptr);
    current_type_icon_ = nullptr;
    greyout_tex_ = textures ? textures(kGreyoutSpritePath) : kNoTexture;
    talking_head_.set_panel({}, 0.0f);
    built_ = false;
}

void Hud::load_frames(const assets::B2dDocument& doc, const assets::B2dDocument* talking_head,
                      const TextureLookup& textures) {
    const auto frames = hud_frames();
    for (size_t i = 0; i < frames.size(); ++i) {
        frame_boxes_[i].clear();
        frame_w_[i] = frame_h_[i] = 0;
        if (const assets::B2dFrame* f = doc.find_frame(frames[i].name)) {
            frame_boxes_[i] = make_frame_boxes(doc, *f, textures);
            frame_w_[i] = static_cast<float>(f->width);
            frame_h_[i] = static_cast<float>(f->height);
        }
    }
    if (talking_head)
        if (const assets::B2dFrame* f = talking_head->find_frame(kTalkingHeadFrame))
            talking_head_.set_panel(make_frame_boxes(*talking_head, *f, textures), static_cast<float>(f->width));
}

FrameWidget* Hud::end_frame(int index) {
    const auto i = static_cast<size_t>(index);
    if (frame_boxes_[i].empty()) return nullptr;
    return &ui_.emplace<FrameWidget>(RectF::xywh(0, 0, frame_w_[i], frame_h_[i]), frame_boxes_[i], frame_w_[i],
                                     frame_h_[i]);
}

Hud::Panel Hud::build_panel(const assets::B2dDocument& doc, int index, const TextureLookup& textures) {
    Panel p;
    FrameSpec spec;
    spec.b2d_path = kHudB2dPath;
    spec.frame = hud_frames()[static_cast<size_t>(index)].name;
    spec.names = hud_button_names();
    spec.buttons = true;
    p.refs = build_frame_widget(ui_.widgets(), doc, spec, textures);
    p.frame = dynamic_cast<FrameWidget*>(p.refs.root);
    if (!p.frame) {
        log::error("HUD: Rahmen [%s] fehlt in %s", std::string(spec.frame).c_str(), std::string(kHudB2dPath).c_str());
        return p;
    }
    p.frame->set_frame_name(std::string(spec.frame));
    for (Button* b : p.refs.buttons)
        if (b && b->id >= 0 && b->id < kHudButtonCount) buttons_[static_cast<size_t>(b->id)] = b;
    return p;
}

void Hud::init_button_images() {
    // Knopfbilder, die das Original nach dem Bauen aus anderen Rahmen kopiert:
    // - form_1..8: Normalbild = Box i aus "formation" (panel_slots_init_4ada40, Vorlagen +0xf80 aus panel_build_4ad2a0)
    for (int i = 0; i < kFormCount; ++i)
        if (Button* b = buttons_[static_cast<size_t>(kFormButtonFirst + i)])
            if (const FrameBox* fb = box(kFrameFormation, i)) b->set_image(ButtonState::Normal, button_image(*fb));
    // - Farben beim Anlegen der Plätze und Befehle (panel_build_4ad2a0, 0x4ad880): gedrückt 0xffc8c8c8, Zeiger darüber
    //   0xffc8c8ff.
    for (Button* b : buttons_) {
        if (!b) continue;
        b->set_pressed_fallback(0xffc8c8c8);
        b->set_hover_fallback(0xffc8c8ff);
    }
}

void Hud::remember_design_rects(const Widget& parent) {
    for (const auto& c : parent.children()) {
        design_rects_.emplace_back(c.get(), c->rect);
        remember_design_rects(*c);
    }
}

Status Hud::load_map(const files::FileSystem& fs, const TextureLookup& textures, std::string_view level) {
    auto small = assets::load_b2d(fs, "hud/small_tactmap.b2d");
    if (!small) return Error{small.error()};
    auto big = assets::load_b2d(fs, "hud/big_tactmap.b2d");
    if (!big) return Error{big.error()};
    auto pictures = assets::load_b2d(fs, "Interface/FrontEndTacMaps.b2d");
    if (!pictures) return Error{pictures.error()};
    if (!add_map({*small, *big, *pictures}, textures, level)) return Error{"frames of the tactical map are missing"};
    return Ok{};
}

bool Hud::add_map(const TacticalMapDocs& docs, const TextureLookup& textures, std::string_view level) {
    if (!built_ || map_.built()) return false;
    const size_t first = ui_.widgets().children().size();
    const bool ok = map_.build(docs, ui_.widgets(), textures, level);
    for (size_t i = first; i < ui_.widgets().children().size(); ++i) {
        Widget& added = *ui_.widgets().children()[i];
        design_rects_.emplace_back(&added, added.rect);
        remember_design_rects(added);
    }
    layout(width_, height_);
    return ok;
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
    if (!build({*doc, head ? &*head : nullptr, common ? &*common : nullptr}, textures, width, height))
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
    place(formation_panel_widget_.frame, sx - (frame_w_[kFrameFormationPanel] - kFormationPanelInset),
          sy + platoon_height_);  // stays at the bottom
    place(command_.frame, 0, h - frame_h_[kFrameCommand]);
    place(info_.frame, 0, 0);
    map_.layout(scale_);
}

void Hud::set_scale_options(bool integer_scale, float max_scale) {
    integer_scale_ = integer_scale;
    max_scale_ = max_scale;
    if (built_) layout(width_, height_);
}

Button* Hud::button(int id) const {
    return id >= 0 && id < kHudButtonIds ? buttons_[static_cast<size_t>(id)] : nullptr;
}

units::UnitId Hud::slot_unit(int slot) const {
    return slot >= 0 && slot < kSlotPlaces ? slots_[static_cast<size_t>(slot)] : units::kNoUnit;
}

const FrameBox* Hud::box(int frame, int id) const {
    if (frame < 0 || frame >= kHudFrameCount) return nullptr;
    return find_in(frame_boxes_[static_cast<size_t>(frame)], id);
}

// Stand

void Hud::update(const units::UnitList& list, const mission::MissionStatus& status) {
    ++ticks_;
    end_view_ = status.end_view;
    enabled_ = status.hud_enabled;
    // Kennt ein Skript nur die Befehlsbits (alle Bits ab 17 null), bleiben die übrigen Gruppen frei (hud.h).
    if ((enabled_ & ~kCommandMask) == 0) enabled_ |= kHudAggression | kHudFormations | kHudSelection | kHudEquipment;
    dialogue_ = status.dialogue;
    update_objective(status);
    update_slots(list);
    const units::Unit* cur = pick_current(list);
    current_mask_ = cur ? unit_command_mask(*cur) : 0;
    if (lamps_ && cur && cur->side == units::Side::Human && cur->kind == units::UnitKind::Soldier)
        current_mask_ |= command_bit(static_cast<int>(StdCommand::Light));
    update_specials(list, cur);  // ergänzt current_mask_ um die Knöpfe der Sonderbefehle
    update_ammo(cur);
    store_bar_ = cur && cur->alive() && store_source_ ? store_source_(*cur) : std::nullopt;
    store_cloak_ = cur && game::cloaks(cur->type);
    current_level_ = cur ? level_from_behaviour(cur->behaviour) : 1;
    if (pending_ != PendingCommand::None && !cur) clear_pending();
    update_portraits(list, cur);
    talking_head_.update(status, locale_);
    map_.update(list, waypoints());
    map_.tick(hud_detail::kTickSeconds);
    update_letterbox();

    if (!built_) return;
    apply_visibility();
    // Freigaben (command_buttons_update_4a98f0 schaltet Flag 4 der Knöpfe; greyout.ppm über gesperrten).
    update_selection_buttons();
    update_unit_buttons(cur);
    for (int k = 0; k < kFormCount; ++k)
        if (Button* b = buttons_[static_cast<size_t>(kFormButtonFirst + k)])
            b->enabled = (enabled_ & kHudFormations) != 0;
    if (Button* b = buttons_[kIconSwapButton]) b->enabled = (enabled_ & kHudSelection) != 0;
}

void Hud::update_objective(const mission::MissionStatus& status) {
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
}

void Hud::update_slots(const units::UnitList& list) {
    // Plätze der Leiste (ui/ingame/strike_slots.h).
    strike_slots_.update(list, [this](const units::Unit& u) {
        const SlotPortrait p = slot_portraits_ ? slot_portraits_(u) : SlotPortrait{};
        return StrikeSlots::Standing{p.rank, p.experience, p.kills, p.hp};
    });
    slot_health_.fill(0.0f);
    for (int i = 0; i < kSlotPlaces; ++i) slots_[static_cast<size_t>(i)] = strike_slots_.present(i);
    selected_slots_.fill(false);
    for (int i = 0; i < kSlotPlaces; ++i)
        if (const units::Unit* u = list.find(slots_[static_cast<size_t>(i)])) {
            slot_health_[static_cast<size_t>(i)] =
                u->max_health > 0 ? std::clamp(u->health / u->max_health, 0.0f, 1.0f) : 0.0f;
            selected_slots_[static_cast<size_t>(i)] = u->selected();
        }
    selected_ = list.selected();
}

const units::Unit* Hud::pick_current(const units::UnitList& list) {
    // Aktuelle Einheit (+0x30): bleibt, solange gewählt; sonst ein gewählter Platz, Vorrang 0, 6, 12 (0x4a9820, die
    // Reihenanfänge), dann der erste gewählte Platz, dann irgendeine gewählte eigene Einheit.
    const units::Unit* cur = list.find(current_);
    if (cur && cur->selected() && cur->alive()) return cur;
    current_ = units::kNoUnit;
    for (int g = 0; g < game_data::kMaxSquads; ++g) {
        const int s = game_data::trooper_place(kSlotRowSize * g);
        const units::Unit* u = list.find(slots_[static_cast<size_t>(s)]);
        if (u && u->selected()) {
            current_ = u->id;
            break;
        }
    }
    for (int s = 0; s < kSlotPlaces && current_ == units::kNoUnit; ++s) {
        const units::Unit* u = list.find(slots_[static_cast<size_t>(s)]);
        if (u && u->selected()) current_ = u->id;
    }
    if (current_ == units::kNoUnit)
        list.for_each([&](const units::Unit& u) {
            if (current_ == units::kNoUnit && u.selected() && u.side == units::Side::Human) current_ = u.id;
        });
    return list.find(current_);
}

void Hud::update_portraits(const units::UnitList& list, const units::Unit* cur) {
    // Gesicht und Rang je Platz und für UnitInfo (w7-hud-ton); ohne Gesicht das Typsymbol (w10-hud).
    const auto symbol_of = [this](const units::Unit* u, TextureId face) -> const FrameBox* {
        return u && face == kNoTexture ? type_icon(type_name_of(u->type)) : nullptr;
    };
    for (int i = 0; i < kSlotPlaces; ++i) {
        const units::UnitId id =
            slots_[static_cast<size_t>(i)] != units::kNoUnit ? slots_[static_cast<size_t>(i)] : strike_slots_.fallen(i);
        const units::Unit* u = list.find(id);
        SlotPortrait p;
        if (u && slot_portraits_) p = slot_portraits_(*u);
        slot_portrait_[static_cast<size_t>(i)] = p;
        slot_on_turret_[static_cast<size_t>(i)] = u && u->alive() && u->order.kind == units::OrderKind::Man;
        slot_face_tex_[static_cast<size_t>(i)] = face_texture(p.face, FaceImage::Normal);
        slot_type_icon_[static_cast<size_t>(i)] = symbol_of(u, slot_face_tex_[static_cast<size_t>(i)]);
    }
    current_portrait_ = cur && slot_portraits_ ? slot_portraits_(*cur) : SlotPortrait{};
    current_face_tex_ = face_texture(current_portrait_.face, FaceImage::Normal);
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
    // Tech items: an unused one shows its symbol; a used one disappears from the soldier (walkthrough and 0x4a73d0).
    for (size_t k = 0; k < current_tech_icons_.size(); ++k) {
        current_tech_icons_[k] = nullptr;
        if (cur && cur->tech[k].type != units::kNoType && !cur->tech[k].used)
            current_tech_icons_[k] = type_icon(type_name_of(cur->tech[k].type));
    }
}

void Hud::update_letterbox() {
    // Kinobalken (Nachricht 8 des Objekts 0x5b7ffc, vermutet linear wie die Blende).
    const float step = hud_detail::kTickSeconds / kLetterboxSeconds;
    if (letterbox_ < letterbox_target_)
        letterbox_ = std::min(letterbox_target_, letterbox_ + step);
    else if (letterbox_ > letterbox_target_)
        letterbox_ = std::max(letterbox_target_, letterbox_ - step);
    if (std::fabs(letterbox_ - letterbox_target_) < 1e-4f) letterbox_ = letterbox_target_;  // Rundung der Summe
}

void Hud::update_selection_buttons() {
    for (int i = 0; i < kSlotPlaces; ++i)
        if (Button* b = buttons_[static_cast<size_t>(slot_button(i))])
            b->enabled = (enabled_ & kHudSelection) && slots_[static_cast<size_t>(i)] != units::kNoUnit;
    for (int g = 0; g < game_data::kMaxSquads; ++g)
        if (Button* b = buttons_[static_cast<size_t>(group_button(g))]) {
            bool any = false;
            for (const int s : group_slots(g)) any = any || slots_[static_cast<size_t>(s)] != units::kNoUnit;
            b->enabled = (enabled_ & kHudSelection) && any;
        }
    if (Button* b = buttons_[kFormationIconButton]) b->enabled = (enabled_ & kHudFormations) != 0;
}

void Hud::update_equipment_buttons(const units::Unit* cur) {
    static_assert(units::kWeaponSlots == units::kTechSlots);
    for (int k = 0; k < units::kWeaponSlots; ++k) {
        const bool weapon = cur && cur->weapons[static_cast<size_t>(k)].type != units::kNoType;
        const bool tech = cur && cur->tech[static_cast<size_t>(k)].type != units::kNoType;
        if (Button* b = buttons_[static_cast<size_t>(weapon_button(k))]) {
            b->enabled = (enabled_ & kHudEquipment) && weapon;
            if (k >= 2) b->set_visible(weapon);  // no panel art: only there when the unit has something in it
        }
        if (Button* b = buttons_[static_cast<size_t>(tech_button(k))]) {
            b->enabled = (enabled_ & kHudEquipment) && tech && !cur->tech[static_cast<size_t>(k)].used;
            if (k >= 2) b->set_visible(tech);
        }
    }
}

void Hud::update_unit_buttons(const units::Unit* cur) {
    update_equipment_buttons(cur);
    for (int bit = 0; bit < kCommandBits; ++bit)
        if (Button* b = buttons_[static_cast<size_t>(kCommandButtonFirst + bit)])
            b->enabled = (enabled_ & command_bit(bit)) && (current_mask_ & command_bit(bit));
    for (int k = 0; k < kAggCount; ++k)
        if (Button* b = buttons_[static_cast<size_t>(kAggButtonFirst + k)]) {
            b->enabled = (enabled_ & kHudAggression) && cur && cur->kind == units::UnitKind::Soldier;
            // Bild wie panel_init_1644_4ad520 und set_switch_4ae020: Stufe k zeigt Box k, die laufende Stufe Box k + 4.
            if (const FrameBox* fb = box(kFrameAgressionIcon, k == current_level_ ? k + 4 : k))
                b->set_image(ButtonState::Normal, button_image(*fb));
        }
}

// Sonderbefehle

int Hud::supply_of(const units::UnitList& list, const MineSource& source, SpecialCommand command, uint32_t& locked) {
    if (!source) return 0;
    int most = 0;
    for (const units::UnitId id : list.selected())
        if (const units::Unit* u = list.find(id)) most = std::max(most, source(*u));
    if (most == 0 && (special_bits_ & special_bit(command))) {
        special_bits_ &= ~special_bit(command);
        locked |= special_bit(command);
    }
    return most;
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
    mines_shown_ = supply_of(list, mine_source_, SpecialCommand::LayMines, locked);
    rockets_shown_ = supply_of(list, rocket_source_, SpecialCommand::MicroRocket, locked);
    const int k = assign_special_slots(cur, locked);
    for (int s = 0; s < k; ++s)
        if (!special_locked_[static_cast<size_t>(s)]) current_mask_ |= command_bit(kStdCommandCount + s);
    for (const SpecialCommand c : {SpecialCommand::Truck, SpecialCommand::Bounce, SpecialCommand::BugPickup})
        if (special_bits_ & special_bit(c)) current_mask_ |= command_bit(special_std_bit(c));
    update_truck_mode(list);
}

int Hud::assign_special_slots(const units::Unit* cur, uint32_t locked) {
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
    return k;
}

void Hud::update_truck_mode(const units::UnitList& list) {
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

// Munition

void Hud::update_ammo(const units::Unit* cur) {
    // Das Original zeichnet den Anteil aus der Antwort auf 0x247 (+0x08, +0x0c, Herkunft nicht belegt, vermutet
    // Munition / Vorrat beim Ausrüsten); hier WeaponState::ammo durch max_ammo (13.37 c).
    has_weapon_ = false;
    active_weapon_ = -1;
    ammo_bar_ = 0.0f;
    weapon_empty_.fill(false);
    weapon_ammo_.fill(-1);
    weapon_max_.fill(-1);
    if (!cur || !cur->alive()) return;
    const int hand = hand_slot(*cur);
    if (hand < 0) return;
    has_weapon_ = true;
    ammo_bar_ = ammo_share(cur->weapons[static_cast<size_t>(hand)]);
    active_weapon_ = hand;
    for (size_t k = 0; k < weapon_ammo_.size(); ++k) {
        const units::WeaponState& w = cur->weapons[k];
        weapon_ammo_[k] = w.ammo;
        weapon_max_[k] = w.max_ammo;
        // slot_entry_draw_4ac7a0: Leer-Symbol, wenn der Platz eine Waffe hat (Typ != -1) und ihr Anteil <= 0 ist.
        weapon_empty_[k] = w.type != units::kNoType && !(ammo_share(w) > 0.0f);
    }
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
    map_.apply_visibility(shown_ && !view_locked());  // hidden in cinematics (message 0xb2c)
}

// Gesichter und Symbole

void Hud::add_career_ranks() {
    if (!career_.rules || career_.rules->ranks.empty()) return;
    const std::vector<FrameBox> game = rank_icons_;
    const auto of_game = [&game](int rank) { return find_in(game, rank); };
    for (int rank = 0; rank < game::units::rank_count(career_.rules); ++rank) {
        const std::optional<FrameBox> own = rank_box(rank, career_, of_game);
        if (!own) continue;
        std::erase_if(rank_icons_, [rank](const FrameBox& b) { return b.id == rank; });
        rank_icons_.push_back(*own);
        rank_icons_.back().id = rank;
    }
}

const FrameBox* Hud::rank_icon(int rank) const {
    return rank >= 0 ? find_in(rank_icons_, rank) : nullptr;
}

const FrameBox* Hud::type_icon(std::string_view type_name) const {
    for (const auto& [name, icon] : type_icons_)
        if (files::iequals(name, type_name)) return &icon;
    return nullptr;
}

TextureId Hud::face_texture(int face, FaceImage image) {
    const auto faces = game::units::face_table();
    if (face < 0 || face >= static_cast<int>(faces.size()) || !textures_) return kNoTexture;
    // renderer_view_reset_4aebb0: Bild +0x0c (hervorgehoben) bei c == 1, sonst +0x08.
    const std::string_view path =
        image == FaceImage::Lit ? faces[static_cast<size_t>(face)].icon_lit : faces[static_cast<size_t>(face)].icon;
    return path.empty() ? kNoTexture : textures_(path);
}

}  // namespace restta::ui::ingame
