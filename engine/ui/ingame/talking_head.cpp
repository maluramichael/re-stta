// Sprechkopf des Einsatzes (ui/ingame/talking_head.h). Belege im Kopf des Headers.
#include "ui/ingame/talking_head.h"

#include "core/debug_commands.h"
#include "ui/ingame/hud_detail.h"
#include "ui/ingame/hud_table.h"

#include <algorithm>
#include <cmath>

namespace restta::ui::ingame {

using hud_detail::find_in;
using hud_detail::format;

namespace {

// Sprechkopf (widget_draw_530ae0): Gesicht 0xffffff, Beschriftung 0xcfe1ff, Alpha = (int)(Deckkraft · 255) & 0xff
// (0x55c314 = 255.0); Rahmen ohne Alpha (list58_call_53a780_53b030).
constexpr Argb kHeadFaceRgb = render::kWhite & 0x00ffffffu;
constexpr Argb kHeadCaptionRgb = 0x00cfe1ff;
// Ein- und Ausblenden des Sprechkopfs: Bildzeit / 0,25 je Takt (fn_530700 +0x40 = 0x3e800000).
constexpr float kHeadFadeSeconds = 0.25f;

}  // namespace

const FrameBox* TalkingHead::icon(int head) const {
    return head >= 0 ? find_in(icons_, head) : nullptr;
}

// fn_530700: Nachricht 0x1716 setzt Bild (+0x30 = table_entry_4aec60(Symbole, Kopf)) und Beschriftung (+0x44 = Zeile);
// Nachricht 8 führt die Deckkraft +0x38 mit Bildzeit / 0,25 auf das Ziel +0x3c (1 beim Start einer Zeile, 0 nach dem
// Ende des Tons). Die Deckkraft liefert in der Engine audio::Voice (Quelle der Integration).
void TalkingHead::update(const mission::MissionStatus& status, const LocaleText& locale) {
    if (status.dialogue_number != number_) {
        number_ = status.dialogue_number;
        ticks_ = 0;
    } else if (status.dialogue_number >= 0) {
        ++ticks_;
    }
    std::optional<TalkingHeadView> view;
    if (source_) {
        view = source_();
    } else {
        // Ohne Ton: Bild und Zeile aus dem STTH_DEF des Status (Zeile 1), Deckkraft wie Nachricht 8. Das Ausblenden
        // beginnt hier erst, wenn die Steuerung den Dialog beendet (im Original nach dem Ende des Tons, also vorher).
        const float step = hud_detail::kTickSeconds / kHeadFadeSeconds;
        TalkingHeadView t = view_;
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
    const int old_line = view_.caption_line;
    view_ = view ? *view : TalkingHeadView{};
    view_.alpha = std::clamp(view_.alpha, 0.0f, 1.0f);
    if (!view) {
        text_.clear();
    } else if (view_.caption_line != old_line || text_.empty()) {
        // ABWEICHUNG: Zeile 0 und negative Zeilen ohne Text (widget_draw_530ae0 prüft nur +0x44 != 0).
        text_ = view_.caption_line > 0 && locale ? locale(view_.caption_line) : std::string();
    }
}

void TalkingHead::draw(Canvas& canvas, const TextRenderer& text, const TalkingHeadPlace& place) const {
    if (boxes_.empty() || (view_.head < 0 && view_.alpha <= 0.0f)) return;
    // widget_draw_530ae0: x = Breite der Anzeige - Rahmenbreite (+0x4c), y aus Nachricht 0x1215 an das Objekt 0x5b7ffc
    // (die Kinobalken, draw_bars_52cec0); Handler 0x52ca80 gibt Grad (+0x10) mal 64.0 (0x55c6a0) zurück.
    const float x = std::floor(place.right) - width_;
    const float y = place.top;
    canvas.set_layer(place.frame_layer);
    for (const FrameBox& b : boxes_) hud_detail::draw_box_in(canvas, b, b.rect.offset(x, y), hud_detail::kWhite);
    const uint32_t a = static_cast<uint32_t>(static_cast<int>(view_.alpha * 255.0f) & 0xff) << 24;
    // Gesicht: Box 1 des Rahmens, Bild TalkingHeadIcons[Kopf] in seiner Größe (quad_submit_53a900, z 1.5).
    if (const FrameBox* face_box = find_in(boxes_, kTalkingHeadFaceBox))
        if (const FrameBox* head = icon(view_.head); head && head->drawn())
            canvas.quad(
                head->texture,
                RectF::xywh(x + face_box->rect.x0, y + face_box->rect.y0, head->rect.width(), head->rect.height()),
                head->uv, a | kHeadFaceRgb);
    // Beschriftung: Locale-Zeile rechtsbündig an der rechten Kante der Box 2, oben bündig, Schrift 1 mit Schatten
    // (string_draw_minus_width_shadow_538860, z 1.0).
    if (text_.empty()) return;
    if (const FrameBox* cap = find_in(boxes_, kTalkingHeadCaptionBox)) {
        canvas.set_layer(place.text_layer);
        TextStyle st;
        st.font = FontId::TextBlocks;
        st.colour = a | kHeadCaptionRgb;
        st.align = TextAlign::Right;
        st.shadow = true;
        st.shadow_colour = a;
        text.draw(canvas, text_, x + cap->rect.x1, y + cap->rect.y0, st);
    }
}

void TalkingHead::debug_lines(std::vector<std::string>& out) const {
    if (view_.head < 0 && view_.alpha <= 0.0f) {
        out.push_back("sprechkopf_gesicht: -");
        return;
    }
    const FrameBox* head = icon(view_.head);
    out.push_back(
        format("sprechkopf_gesicht: %d %s", view_.head, head ? (head->drawn() ? "bild" : "ohne_textur") : "fehlt"));
    out.push_back(
        format("sprechkopf_zeile: line%d \"%s\"", view_.caption_line, debug::utf8_from_cp1252(text_).c_str()));
    out.push_back(format("sprechkopf_deckkraft: %.3f", static_cast<double>(view_.alpha)));
    out.push_back(format("sprechkopf_zeit: %llu ticks", static_cast<unsigned long long>(ticks_)));
    out.push_back(format("sprechkopf_quelle: %s", source_ ? "ton" : "status"));
}

}  // namespace restta::ui::ingame
