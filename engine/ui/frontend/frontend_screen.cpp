// Gemeinsame Teile der Bildschirme des Front Ends (Belege in frontend_screen.h).
#include "ui/frontend/frontend_screen.h"

#include "core/files.h"
#include "core/log.h"

#include <string>

namespace restta::ui::frontend {

FrontEndContext::FrontEndContext(FrontEndHost& h) : host(h) {
    Diagnostics diag;
    auto doc = assets::load_b2d(host.files(), kInterfaceB2d, &diag);
    if (doc) {
        interface_ = doc.take();
    } else {
        log::error("Front End: %s nicht lesbar: %s", std::string(kInterfaceB2d).c_str(), doc.error().c_str());
    }
}

const assets::B2dDocument* FrontEndContext::planets_doc() {
    if (!planets_tried_) {
        planets_tried_ = true;
        auto doc = assets::load_b2d(host.files(), kPlanetsB2d);
        if (doc) {
            planets_ = doc.take();
        } else {
            log::error("Front End: %s nicht lesbar: %s", std::string(kPlanetsB2d).c_str(), doc.error().c_str());
        }
    }
    return planets_ ? &*planets_ : nullptr;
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

const mission::LevelEntry* FrontEndContext::level_entry() const {
    return mission::level_by_name(host.levels(), campaign.level);
}

int FrontEndContext::level_index() const { return mission::level_index(host.levels(), campaign.level); }

void FrontEndContext::play_music(int track) {
    host.stop_music();
    host.play_music(track);
}

void FrontEndContext::stop_music() { host.stop_music(); }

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
        ctx_.host.play_effect(kEffectHover);
        on_hover(id);
        break;
    case UiEvent::HoverEnd:  // 0x822
        on_hover_end(id);
        break;
    case UiEvent::PressBegin:  // 0x81f
        ctx_.host.play_effect(kEffectPress);
        if (extra_press_effect_ >= 0) ctx_.host.play_effect(extra_press_effect_);
        on_press(id);
        break;
    case UiEvent::Click:  // 0x823
        if (!leaving()) on_click(id);
        break;
    default:
        break;
    }
}

FrameRefs FrontEndScreen::add_frame(int frame_index, Anchor anchor, Widget* parent, bool buttons) {
    const auto list = frame_list();
    if (frame_index < 0 || frame_index >= static_cast<int>(list.size())) return {};
    return add_frame_from(kInterfaceB2d, list[static_cast<size_t>(frame_index)].name, anchor, parent, buttons);
}

FrameRefs FrontEndScreen::add_frame_from(std::string_view b2d_path, std::string_view frame, Anchor anchor,
                                         Widget* parent, bool buttons) {
    if (!host()) return {};
    FrameSpec spec;
    spec.b2d_path = b2d_path;
    spec.frame = frame;
    spec.names = button_names();
    spec.buttons = buttons;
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

RectF FrontEndScreen::frame_rect(const FrameRefs& refs) { return refs.root ? refs.root->rect : RectF{}; }

void FrontEndScreen::leave(int64_t result) {
    if (leaving()) return;
    result_ = result;
    close(result);
}

void FrontEndScreen::draw_centered(Canvas& canvas, std::string_view text, const assets::B2dBitmap* b, float ox,
                                   float oy, bool shadow, Argb colour) const {
    if (!b || text.empty()) return;
    TextStyle style;
    style.font = FontId::TextBlocks;  // global_5b1910_get 0x402da0 (Kopf in frontend_screen.h)
    style.colour = colour;
    style.align = TextAlign::Center;
    style.shadow = shadow;
    // (w - (w >> 31)) >> 1 wie cdq/sub/sar: Division durch 2 mit Rundung zur Null.
    const int half = b->w / 2;
    ctx_.host.text().draw(canvas, text, ox + static_cast<float>(b->x + half), oy + static_cast<float>(b->y), style);
}

}  // namespace restta::ui::frontend
