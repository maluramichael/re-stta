// Gemeinsame Teile der Bildschirme des Front Ends (Belege in frontend_screen.h).
#include "ui/frontend/frontend_screen.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_layout.h"
#include "ui/frontend/campaign.h"

#include <string>

namespace restta::ui::frontend {

namespace {

const assets::B2dDocument* load_once(const files::FileSystem& fs, std::string_view path,
                                     std::optional<assets::B2dDocument>& slot, bool& tried) {
    if (!tried) {
        tried = true;
        auto doc = assets::load_b2d(fs, path);
        if (doc) {
            slot = doc.take();
        } else {
            log::error("Front End: %s nicht lesbar: %s", std::string(path).c_str(), doc.error().c_str());
        }
    }
    return slot ? &*slot : nullptr;
}

// Dateiname ohne Ordner ("platoons/inplay.plt" -> "inplay.plt").
std::string_view file_part(std::string_view path) {
    const size_t p = path.find_last_of('/');
    return p == std::string_view::npos ? path : path.substr(p + 1);
}

std::tm local_now() {
    const std::time_t t = std::time(nullptr);
    std::tm out{};
    if (const std::tm* lt = std::localtime(&t)) out = *lt;
    return out;
}

// Je Diagnose eine Zeile auf Stufe debug, dazu eine Zusammenfassung (Vorlagensoldaten ohne Text melden je Platz).
void log_diagnostics(const char* what, const Diagnostics& diag) {
    if (diag.empty()) return;
    log::info("Front End: %s: %zu Hinweise (erster: %s %s)", what, diag.size(), diag.front().code.c_str(),
              diag.front().text.c_str());
    for (const Diagnostic& d : diag) log::debug("Front End: %s: %s %s", what, d.code.c_str(), d.text.c_str());
}

}  // namespace

// Tabellen für neue Züge (game::units::PresetContext), beim ersten Bedarf geladen.
struct FrontEndContext::UnitData {
    game::units::AttrTable attr;
    game::units::PromoteTable promote;
    game::units::LoadoutCatalog catalog = game::units::loadout_catalog(game::units::type_table());
    game::units::TypeCatalog types{game::units::type_table()};
};

FrontEndContext::FrontEndContext(FrontEndHost& h)
    : host_(h),
      rng_(h.random_seed().value_or(static_cast<uint32_t>(std::time(nullptr)))),
      clock_(local_now),
      names_(game::units::NameFile::load(h.files())),
      images_(dynamic_cast<ImageSource*>(&h)) {
    recruit_names_ = [this](bool female, int first, int last) { return names_.recruit(female, first, last); };
    if (names_.empty())
        log::info("Front End: %s fehlt, Soldaten ohne Namen aus der Installation heißen \"Name\"",
                  std::string(game::units::kNameFile).c_str());
    Diagnostics diag;
    auto doc = assets::load_b2d(host_.files(), kInterfaceB2d, &diag);
    if (doc) {
        interface_ = doc.take();
    } else {
        log::error("Front End: %s nicht lesbar: %s", std::string(kInterfaceB2d).c_str(), doc.error().c_str());
    }
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

FrontEndContext::~FrontEndContext() = default;

void FrontEndContext::register_debug(debug::Registry& registry) {
    debug_reg_ = debug::Registration(
        registry, registry.add("frontend", "frontend: Front End (Level, Zug, geschriebene Züge, Kampagnenseite)",
                               [this](const debug::Args&, debug::Output& out) {
                                   out.print("level: %s", campaign_.level.empty() ? "-" : campaign_.level.c_str());
                                   out.print("training: %s", campaign_.training ? "ja" : "nein");
                                   out.print("zugdatei: %s", std::string(platoon_file_name()).c_str());
                                   if (campaign_.platoon) {
                                       int n = 0;
                                       for (const auto& u : campaign_.platoon->units) n += u ? 1 : 0;
                                       out.print("zug: %s, %s, %d Soldaten, Level %s",
                                                 campaign_.platoon->lieutenant.c_str(),
                                                 campaign_.platoon->platoon_name.c_str(), n,
                                                 campaign_.platoon->current_level.c_str());
                                   } else {
                                       out.line("zug: keiner");
                                   }
                                   std::string w;
                                   for (const std::string& s : written_) w += (w.empty() ? "" : ", ") + s;
                                   out.print("geschrieben: %s", w.empty() ? "-" : w.c_str());
                                   out.print("namensdatei: %s", names_.empty() ? "fehlt" : "gelesen");
                                   if (page_info_) page_info_(out);
                                   return debug::Outcome::done();
                               }));
    item_reg_ = debug::Registration(
        registry,
        registry.add_target("item",
                            "item:NAME Gegenstand der Ausrüstungsseite (Anzug, Waffe, Technik) nach dem Namen seines "
                            "Symbols, z.B. SUIT_SCOUT_2 oder WEAPON_MISSILE_0; blättert die Listen",
                            [this](std::string_view spec, std::string& error) { return item_point(spec, error); }));
    campaign_reg_ = debug::Registration(
        registry, registry.add("campaign",
                               "campaign: Kampagne (Zug, Level, nächster Level, Punkte, Plätze, letzter Einsatz, "
                               "gespeicherte Züge)",
                               [this](const debug::Args&, debug::Output& out) {
                                   campaign_lines(out);
                                   return debug::Outcome::done();
                               }));
}

std::optional<debug::Point> FrontEndContext::item_point(std::string_view spec, std::string& error) const {
    if (!item_target_) {
        error = "keine Ausrüstungsseite offen";
        return std::nullopt;
    }
    return item_target_(spec, error);
}

void FrontEndContext::platoon_lines(debug::Output& out) const {
    const auto& p = campaign_.platoon;
    if (p) {
        int n = 0;
        for (const auto& u : p->units) n += u ? 1 : 0;
        out.print("zug: %s, %s, %d Soldaten", p->lieutenant.c_str(), p->platoon_name.c_str(), n);
    } else {
        out.line("zug: keiner");
    }
    out.print("level: %s", campaign_.level.empty() ? "-" : campaign_.level.c_str());
    const std::string next = next_level_name();
    out.print("naechster_level: %s", next.empty() ? "-" : next.c_str());
    out.print("training: %s", campaign_.training ? "ja" : "nein");
    if (p) {
        out.print("punkte: %d (zuletzt %d, %s)", p->upgrade_points, campaign_info_.score,
                  campaign_info_.debriefed ? (campaign_info_.points_awarded ? "vergeben" : "Wiederholung")
                                           : "keine Nachbesprechung");
    } else {
        out.line("punkte: -");
    }
}

void FrontEndContext::slot_lines(debug::Output& out) const {
    const auto& p = campaign_.platoon;
    const game::PlatoonRules* rules = host_.platoon_rules();
    const std::vector<int> places = (rules ? rules->layout : game_data::PlatoonLayout{}).strike_slots();
    int used = 0;
    if (p)
        for (const int slot : places) used += p->units[static_cast<size_t>(slot)] ? 1 : 0;
    out.print("plaetze: %d belegt, %d frei, Grenze %d", used, static_cast<int>(places.size()) - used,
              squad_size(campaign_.level, rules).troopers);
}

void FrontEndContext::campaign_lines(debug::Output& out) const {
    platoon_lines(out);
    slot_lines(out);
    const mission::MissionResult* r = host_.last_mission_result();
    out.print("letzter_einsatz: %s", r ? r->level.c_str() : "-");
    out.print("ausgang: %s", r ? outcome_name(r->outcome) : "-");
    if (campaign_info_.debriefed)
        out.print("nachbesprechung: Punkte %d, gefallen %d, Rekruten %d, weiter nach %s", campaign_info_.score,
                  campaign_info_.fallen, campaign_info_.recruits, campaign_info_.next_level.c_str());
    std::string w;
    for (const std::string& s : written_) w += (w.empty() ? "" : ", ") + s;
    out.print("gespeichert: %s", w.empty() ? "-" : w.c_str());
    // Seit Welle 8: Seite und Knopf zum Weitergehen (für Abnahmeskripte: click <weiter>).
    out.print("seite: %s", campaign_info_.page.empty() ? "-" : campaign_info_.page.c_str());
    out.print("weiter: %s", campaign_info_.next_click.empty() ? "-" : campaign_info_.next_click.c_str());
    if (!written_.empty()) out.print("zuletzt_geschrieben: %s", written_.back().c_str());
}

game::CampaignTables FrontEndContext::campaign_tables() {
    const UnitData& u = unit_data();
    const game::PlatoonRules* platoon = host_.platoon_rules();
    return game::CampaignTables{u.attr,
                                u.promote,
                                u.catalog,
                                u.types,
                                recruit_names_,
                                host_.research(),
                                career(),
                                host_.equipment_rules(),
                                platoon ? platoon->layout : game_data::PlatoonLayout{}};
}

CareerArt FrontEndContext::career_art() const {
    return {career(), [this](std::string_view path) { return images_ ? images_->image(path) : kNoTexture; }};
}

std::string FrontEndContext::next_level_name() const {
    const mission::LevelEntry* e = level_entry();
    if (!e) return {};
    const mission::LevelEntry* n = mission::next_level(host_.levels(), *e);  // copy_next_name_d8_4b1700
    return n ? std::string(n->name) : std::string();
}

const assets::B2dDocument* FrontEndContext::planets_doc() {
    return load_once(host_.files(), kPlanetsB2d, planets_, planets_tried_);
}

const assets::B2dDocument* FrontEndContext::tacmaps_doc() {
    return load_once(host_.files(), kTacMapsB2d, tacmaps_, tacmaps_tried_);
}

const assets::B2dDocument* FrontEndContext::common_doc() {
    return load_once(host_.files(), kCommonB2d, common_, common_tried_);
}

FrontEndContext::UnitData& FrontEndContext::unit_data() {
    if (!units_) {
        units_ = std::make_unique<UnitData>();
        Diagnostics diag;
        if (auto a = game::units::load_db_attr(host_.files(), &diag)) {
            units_->attr = a.take();
        } else {
            log::error("Front End: units/st_db_attr.txt nicht lesbar: %s", a.error().c_str());
        }
        if (auto p = game::units::load_promote(host_.files(), &diag)) {
            units_->promote = p.take();
        } else {
            log::error("Front End: units/st_promote.txt nicht lesbar: %s", p.error().c_str());
        }
        log_diagnostics("Einheitentabellen", diag);
    }
    return *units_;
}

std::string_view FrontEndContext::platoon_file_name() const {
    return file_part(game_data::platoon_path(campaign_.training ? game_data::kSlotTraining : game_data::kSlotInPlay));
}

std::optional<game_data::PlatoonFile> FrontEndContext::new_training_platoon(int preset) {
    const UnitData& u = unit_data();
    const game::units::PresetContext pc{
        u.attr, u.promote, u.catalog, u.types, game::units::installation_name_source(names_, host_.locale()), career()};
    Diagnostics diag;
    auto p = game::units::new_platoon_from_preset(preset, {pc, rng_, &diag}, clock_());
    log_diagnostics("Trainingszug", diag);
    if (!p) {
        log::error("Front End: Trainingszug %d: %s", preset, p.error().c_str());
        return std::nullopt;
    }
    return p.take();
}

game_data::PlatoonFile FrontEndContext::new_campaign_platoon() {
    const UnitData& u = unit_data();
    const game::units::PresetContext pc{
        u.attr, u.promote, u.catalog, u.types, game::units::installation_name_source(names_, host_.locale()), career()};
    game::units::PlatoonTemplate block;
    block.lieutenant = campaign_.lieutenant;
    block.platoon_name = campaign_.platoon_name;
    block.insignia = campaign_.insignia;  // Vorlage +0x80 -> Zug +0xd0
    block.profile = campaign_.profile;    // Vorlage +0x84 -> Zug +0xd4
    Diagnostics diag;
    game_data::PlatoonFile p = game::units::new_platoon_from_template(block, {pc, rng_, &diag}, clock_());
    log_diagnostics("neuer Zug", diag);
    return p;
}

bool FrontEndContext::write_platoon(const game_data::PlatoonFile& p) {
    return write_platoon_as(platoon_file_name(), p);
}

bool FrontEndContext::write_platoon_as(std::string_view name, const game_data::PlatoonFile& p) {
    Diagnostics diag;
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, game_data::ctime_text(clock_()), &diag);
    log_diagnostics("Zug schreiben", diag);
    const bool ok = host_.write_platoon(name, bytes);
    written_.push_back(std::string(name) + " (" + std::to_string(bytes.size()) + " Byte" + (ok ? ")" : ", abgelehnt)"));
    if (ok) {
        log::info("Front End: Zug geschrieben: %s (%zu Byte)", std::string(name).c_str(), bytes.size());
    } else {
        log::warn("Front End: Zug %s nicht geschrieben", std::string(name).c_str());
    }
    return ok;
}

const assets::B2dFrame* FrontEndContext::interface_frame(int frame_index) const {
    const auto list = frame_list();
    if (!interface_ || frame_index < 0 || frame_index >= static_cast<int>(list.size())) return nullptr;
    return interface_->find_frame(list[static_cast<size_t>(frame_index)].name);
}

const assets::B2dBitmap* FrontEndContext::bitmap(int frame_index, int id) const {
    const assets::B2dFrame* f = interface_frame(frame_index);
    return f ? f->find_id(id) : nullptr;
}

TextureId FrontEndContext::face_texture(const Portrait& portrait) const {
    const std::string_view path = game::units::face_image(portrait.face, portrait.lit);
    return path.empty() || !images_ ? kNoTexture : images_->image(path);
}

std::string FrontEndContext::face_info(const Portrait& portrait) const {
    const std::string_view path = game::units::face_image(portrait.face, portrait.lit);
    if (path.empty()) return std::to_string(portrait.face) + " ohne Bild";
    return std::to_string(portrait.face) + " " + std::string(path) +
           (face_texture(portrait) != kNoTexture ? " (Textur)" : " (ohne Textur)");
}

const mission::LevelEntry* FrontEndContext::level_entry() const {
    return mission::level_by_name(host_.levels(), campaign_.level);
}

int FrontEndContext::level_index() const {
    return mission::level_index(host_.levels(), campaign_.level);
}

void FrontEndContext::play_music(int track) {
    host_.stop_music();
    host_.play_music(track);
}

void FrontEndContext::stop_music() {
    host_.stop_music();
}

std::string format_line(std::string_view fmt, std::string_view arg) {
    std::string out;
    out.reserve(fmt.size() + arg.size());
    bool used = false;
    for (size_t i = 0; i < fmt.size(); ++i) {
        if (fmt[i] == '%' && i + 1 < fmt.size()) {
            if (fmt[i + 1] == 's' && !used) {
                out.append(arg);
                used = true;
                ++i;
                continue;
            }
            if (fmt[i + 1] == '%') {
                out.push_back('%');
                ++i;
                continue;
            }
        }
        out.push_back(fmt[i]);
    }
    return out;
}

FrontEndScreen::FrontEndScreen(int kind, FrontEndContext& ctx) : Screen(kind), ctx_(ctx) {}

void FrontEndScreen::on_widget(const WidgetEvent& e) {
    const int id = e.widget ? e.widget->id : -1;
    switch (e.type) {
        case UiEvent::HoverBegin:  // 0x821
            ctx_.host().play_effect(kEffectHover);
            on_hover(id);
            break;
        case UiEvent::HoverEnd:  // 0x822
            on_hover_end(id);
            break;
        case UiEvent::PressBegin:  // 0x81f
            ctx_.host().play_effect(kEffectPress);
            if (extra_press_effect_ >= 0) ctx_.host().play_effect(extra_press_effect_);
            on_press(id);
            break;
        case UiEvent::Click:  // 0x823
            if (!leaving()) on_click(id);
            break;
        case UiEvent::Pointer:  // 0x82e: Tooltip (0x52b3f3, 0x51d27e)
            if (id >= 0) ctx_.host().set_tooltip(ctx_.host().locale().line(kLineTooltipBase, id));
            break;
        default:
            break;
    }
}

FrameRefs FrontEndScreen::add_frame(int frame_index, Anchor anchor, Widget* parent, Buttons buttons) {
    const auto list = frame_list();
    if (frame_index < 0 || frame_index >= static_cast<int>(list.size())) return {};
    return add_frame_from({kInterfaceB2d, list[static_cast<size_t>(frame_index)].name}, anchor, parent, buttons);
}

FrameRefs FrontEndScreen::add_frame_from(const FrameSource& source, Anchor anchor, Widget* parent, Buttons buttons) {
    if (!host()) return {};
    FrameSpec spec;
    spec.b2d_path = source.b2d_path;
    spec.frame = source.frame;
    spec.names = button_names();
    spec.buttons = buttons == Buttons::With;
    FrameRefs refs = host()->build_frame(parent ? *parent : ui().widgets(), spec);
    if (!refs) return refs;
    const float w = refs.width, h = refs.height;
    float x = 0, y = 0;
    switch (anchor) {
        case Anchor::TopLeft:
            break;
        case Anchor::BottomRight:
            x = 640.0f - w;
            y = 480.0f - h;
            break;
        case Anchor::BottomLeft:
            y = 480.0f - h;
            break;
        case Anchor::TopRight:
            x = 640.0f - w;
            break;
        case Anchor::Center:
            x = 320.0f - w * 0.5f;
            y = 240.0f - h * 0.5f;
            break;
    }
    // Nur den Ursprung setzen: die Verwaltung darf das Rechteck über die D=-Größe hinaus anlegen (Knöpfe am Rand).
    refs.root->rect = refs.root->rect.offset(x - refs.root->rect.x0, y - refs.root->rect.y0);
    return refs;
}

void FrontEndScreen::set_enabled(const FrameRefs& refs, int id, bool enabled) {
    if (Button* b = refs.button(id)) b->enabled = enabled;
}

void FrontEndScreen::enable(const FrameRefs& refs, int id) {
    constexpr bool kOn = true;
    set_enabled(refs, id, kOn);
}

void FrontEndScreen::disable(const FrameRefs& refs, int id) {
    constexpr bool kOff = false;
    set_enabled(refs, id, kOff);
}

RectF FrontEndScreen::frame_rect(const FrameRefs& refs) {
    return refs.root ? refs.root->rect : RectF{};
}

void FrontEndScreen::leave(int64_t result) {
    if (leaving()) return;
    result_ = result;
    close(result);
}

void FrontEndScreen::draw_centered(Canvas& canvas, std::string_view text, const BitmapPlace& place,
                                   const LineStyle& style) const {
    const assets::B2dBitmap* b = place.bitmap;
    if (!b || text.empty()) return;
    // (w - (w >> 31)) >> 1 wie cdq/sub/sar: Division durch 2 mit Rundung zur Null. Schrift 1 ist global_5b1910_get
    // 0x402da0 (Kopf in frontend_screen.h).
    const int half = b->w / 2;
    LineStyle centred = style;
    centred.align = TextAlign::Center;
    draw_text(canvas, text,
              PointF{place.origin.x + static_cast<float>(b->x + half), place.origin.y + static_cast<float>(b->y)},
              centred);
}

void FrontEndScreen::draw_text(Canvas& canvas, std::string_view text, PointF at, const LineStyle& style) const {
    if (text.empty()) return;
    TextStyle ts;
    ts.font = style.font;
    ts.colour = style.colour;
    ts.align = style.align;
    ts.shadow = style.shadow == Shadow::On;
    ctx_.host().text().draw(canvas, text, at.x, at.y, ts);
}

void FrontEndScreen::draw_face(Canvas& canvas, const Portrait& portrait, PointF at) const {
    const TextureId texture = ctx_.face_texture(portrait);
    if (texture == kNoTexture) return;
    const float size = static_cast<float>(game::units::kPortraitSize);
    canvas.quad(texture, RectF::xywh(at.x, at.y, size, size), RectF{0, 0, 1, 1}, 0xffffffff);
}

bool draw_text_rotated(const TextRenderer& text, Canvas& canvas, std::string_view s, const RotatedLine& line) {
    const auto* fonts = dynamic_cast<const FontSet*>(&text);
    if (!fonts) return false;
    const assets::Font& f = fonts->font(line.font);
    const float x = line.at.x, y = line.at.y;
    float pen = 0;
    for (const char ch : s) {
        if (ch == '\0') break;  // strlen wie string_draw_5386a0
        const uint8_t c = static_cast<uint8_t>(ch);
        const assets::Glyph& g = f.glyphs[c];
        const TextureId tex = fonts->glyph_texture(line.font, c);
        if (g.present && tex != kNoTexture) {
            const RectF dst{x + pen, y, x + pen + static_cast<float>(g.w), y + static_cast<float>(g.h)};
            canvas.quad_rotated({tex, dst, RectF{g.u, g.v, g.u + g.du, g.v + g.dv}, line.colour, line.angle, x, y});
        }
        pen += static_cast<float>(g.w);
    }
    return true;
}

}  // namespace restta::ui::frontend
