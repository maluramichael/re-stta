// HUD des Einsatzes, Zeichnen (ui/ingame/hud.h). Belege im Kopf des Headers.
#include "ui/ingame/end_view.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_detail.h"

#include <algorithm>

namespace restta::ui::ingame {

namespace units = game::units;
using hud_detail::draw_box_in;
using hud_detail::find_in;
using hud_detail::kWhite;

namespace {

constexpr Argb kObjectiveColour = kUiTextColour;  // fn_4a90f0, string_draw_5386a0
constexpr Argb kPressedColour = 0xffff0000;       // gedrückter Befehl (draw_quad_offset_4accf0 mit white32)
// ABWEICHUNG (schlicht): Markierungen der gewählten Plätze. Das Original markiert über slots_draw_all_4acc00
// (draw_quad_offset_4accf0, 0xffffed52 bzw. 0xffffa800); hier white32 halbdurchsichtig grün, aktuelle Einheit mit
// gelbem Rand wie im Referenzbild. Gesicht und Rangsymbol je Platz seit w7-hud-ton (draw_portraits).
constexpr Argb kSelectedColour = 0x6060ff60;
constexpr Argb kLetterboxColour = 0xff000000;
constexpr Argb kOccupiedColour = 0x40c8c8ff;
constexpr Argb kCurrentColour = 0xffffff00;
constexpr Argb kCountColour = 0xffffff00;    // numbers on the command buttons (fn_4a90f0)
constexpr float kCompassMinWidth = 1024.0f;  // 0x55c810: darunter Kompass halb groß

// Porträt oder Typsymbol quadratisch in einen Platz: oben bündig, waagerecht mittig.
RectF square_in(const RectF& slot) {
    const float side = std::min(slot.width(), slot.height());
    return RectF::xywh(slot.x0 + (slot.width() - side) * 0.5f, slot.y0, side, side);
}

// Erste Box eines Rahmens, nullptr ohne.
const FrameBox* first_box(const std::vector<FrameBox>& boxes) {
    return boxes.empty() ? nullptr : &boxes.front();
}

// Kinobalken oben und unten (draw_bars_52cec0, Höhe Zustand · 64; vermutet schwarz, das Original zeichnet Box 0x65
// einer Liste des Objekts 0x5b7ff8).
// Integration Welle 7: als volle Farbfläche (kNoTexture). Die Box White32 aus hud.b2d ist nicht durchgehend deckend,
// im Lauf blieben von den Balken nur die Ränder (Bild welle7-m6-c1m1a-ss1-sprechkopf.png vor der Korrektur).
void draw_letterbox(Canvas& canvas, float letterbox, const HudScale& scale) {
    if (!(letterbox > 0.0f)) return;
    const float w = scale.width, h = scale.height;
    const float bar = letterbox * hud_detail::kLetterboxHeight;
    canvas.quad(kNoTexture, RectF{0.0f, 0.0f, w, bar}, RectF{}, kLetterboxColour);
    canvas.quad(kNoTexture, RectF{0.0f, h - bar, w, h}, RectF{}, kLetterboxColour);
}

}  // namespace

// Lebensring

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

// Zeichnen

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
    draw_letterbox(canvas, letterbox_, scale_);
    // A locked view hides the whole HUD (set_input_locked_52cfe0 -> owner_flag40000_set_4ae280 sends 0x714, and
    // hud_draw_cb_4a90f0 then skips info bar, compass and objective line too). The talking head is a class of its own.
    if (view_locked()) {
        draw_talking_head(canvas, text);
        return;
    }
    if (scope_painter_) {
        scope_painter_(canvas, text, w, h);
        canvas.set_layer(kLayerFrames);
    }
    // InfoBar bei (0, 0), immer (fn_4a90f0 nach dem Kompass), außer im Zielfernrohr (0x714 blendet das HUD aus).
    if (!scope_painter_)
        for (const FrameBox& b : frame_boxes_[kFrameInfoBar]) draw_box_in(canvas, b, b.rect.offset(0, 0), kWhite);
    draw_compass(canvas);
    if (scope_painter_) return;
    draw_health_ring(canvas);
    // Leisten mit Knöpfen (Rahmen vor den Kindern).
    draw_widgets(canvas, ui_.widgets());
    map_.draw(canvas, text);
    canvas.set_layer(kLayerOverlay);
    draw_slots(canvas);
    draw_squad_digit(canvas);
    draw_commands(canvas);
    draw_counts(canvas, text);
    draw_unit_face(canvas);
    // Munitionsbalken, aktive Waffe, Leer-Symbol (slot_entry_draw_4ac7a0, w8-hud).
    draw_unit_info_extras(canvas);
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

void Hud::draw_talking_head(Canvas& canvas, const TextRenderer& text) const {
    // TalkingHeadPanel rechtsbündig mit Gesicht und Beschriftung (widget_draw_530ae0), unter dem oberen Kinobalken.
    talking_head_.draw(canvas, text,
                       {scale_.width, letterbox_ * hud_detail::kLetterboxHeight, kLayerOverlay, kLayerText});
}

void Hud::draw_compass(Canvas& canvas) const {
    // Kompass (draw_rotated_quad_4adbc0): (W - 64 · s, H - 138 - 64) is the centre, the function builds the four
    // corners at half the image size (times s) around it and turns them clockwise by the angle (set_compass).
    if (frame_boxes_[kFrameCompass].empty()) return;
    const float w = scale_.width, h = scale_.height;
    const FrameBox& c = frame_boxes_[kFrameCompass].front();
    const float s = w < kCompassMinWidth ? 0.5f : 1.0f;
    const float cw = c.rect.width() * s, ch = c.rect.height() * s;
    const float cx = w - frame_w_[kFrameCompass] * s, cy = h - frame_h_[kFrameStrikeTeam] - frame_h_[kFrameCompass];
    if (c.drawn())
        canvas.quad_rotated(
            {c.texture, RectF::xywh(cx - cw * 0.5f, cy - ch * 0.5f, cw, ch), c.uv, kWhite, compass_yaw_, cx, cy});
}

void Hud::draw_health_ring(Canvas& canvas) const {
    // Lebensring der aktuellen Einheit vor dem Rahmen UnitInfo (fn_4a90f0: slot_fade_quad_4ac960 vor
    // list58_call_53a780_53b030, z 2.0 hinter 1.8), um die feste Mitte, nicht relativ zum Rahmen.
    if (!info_.frame || !info_.frame->visible() || frame_boxes_[kFrameHealthDial].empty()) return;
    const FrameBox& d = frame_boxes_[kFrameHealthDial].front();
    if (!d.drawn()) return;
    const HealthRing ring = health_ring(current_health_, current_max_health_);
    const float dw = d.rect.width(), dh = d.rect.height();
    canvas.set_layer(kLayerFrames - 1);
    canvas.quad_rotated({d.texture, RectF::xywh(kHealthRingX - dw * 0.5f, kHealthRingY - dh * 0.5f, dw, dh), d.uv,
                         ring.colour, ring.angle, kHealthRingX, kHealthRingY});
    canvas.set_layer(kLayerFrames);
}

void Hud::draw_slots(Canvas& canvas) const {
    // Plätze: Gesundheit (Boxen 1000 + i, Bild health_small), Auswahl, aktuelle Einheit.
    if (!strike_.frame || !strike_.frame->visible()) return;
    const FrameBox* white = first_box(frame_boxes_[kFrameWhite32]);
    draw_slot_health(canvas, white);
    draw_portraits(canvas);
    // Auswahl und aktuelle Einheit erst nach allen Plätzen.
    if (white) draw_slot_marks(canvas, *white);
}

void Hud::draw_slot_health(Canvas& canvas, const FrameBox* white) const {
    const RectF sr = hud_rect(*strike_.frame);
    const FrameBox* bar = first_box(frame_boxes_[kFrameHealthSmall]);
    for (int i = 0; i < kSlotPlaces; ++i) {
        const Button* b = buttons_[static_cast<size_t>(slot_button(i))];
        if (!b || slots_[static_cast<size_t>(i)] == units::kNoUnit) continue;
        const RectF br = hud_rect(*b);
        if (white && slot_face_tex_[static_cast<size_t>(i)] == kNoTexture && !slot_type_icon_[static_cast<size_t>(i)])
            draw_box_in(canvas, *white, br, kOccupiedColour);
        if (!bar) continue;
        if (const FrameBox* hb = strike_.frame->find_box(kHealthBoxFirst + i)) {
            const RectF r = hb->rect.offset(sr.x0, sr.y0);
            const float fill = r.width() * slot_health_[static_cast<size_t>(i)];
            draw_box_in(canvas, *bar, RectF{r.x0, r.y0, r.x0 + fill, r.y1}, kWhite);
        }
    }
}

void Hud::draw_slot_marks(Canvas& canvas, const FrameBox& white) const {
    for (int i = 0; i < kSlotPlaces; ++i) {
        const Button* b = buttons_[static_cast<size_t>(slot_button(i))];
        const units::UnitId id = slots_[static_cast<size_t>(i)];
        if (!b || id == units::kNoUnit) continue;
        const RectF br = hud_rect(*b);
        if (selected_slots_[static_cast<size_t>(i)]) draw_box_in(canvas, white, br, kSelectedColour);
        if (id != current_) continue;
        const float t = 1.0f;
        draw_box_in(canvas, white, RectF{br.x0, br.y0, br.x1, br.y0 + t}, kCurrentColour);
        draw_box_in(canvas, white, RectF{br.x0, br.y1 - t, br.x1, br.y1}, kCurrentColour);
        draw_box_in(canvas, white, RectF{br.x0, br.y0, br.x0 + t, br.y1}, kCurrentColour);
        draw_box_in(canvas, white, RectF{br.x1 - t, br.y0, br.x1, br.y1}, kCurrentColour);
    }
}

void Hud::draw_portraits(Canvas& canvas) const {
    // Gesicht und Rangsymbol je belegtem Platz (vor den Markierungen der Auswahl), Gefallene grau.
    const RectF full{0.0f, 0.0f, 1.0f, 1.0f};
    for (int i = 0; i < kSlotPlaces; ++i) {
        const Button* b = buttons_[static_cast<size_t>(slot_button(i))];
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
        if (slot_on_turret_[static_cast<size_t>(i)])
            if (const FrameBox* icon = find_in(misc_icons_, kTurretIcon); icon && icon->drawn())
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

const FrameBox* Hud::command_icon(int bit) const {
    if (bit < kStdCommandCount) return box(kFrameCommandsStd, bit);
    // command_14..17: Bild des Sonderbefehls aus commands_unique (Box = Index, panel_slot_buttons_update_4ab6f0 kopiert
    // +0x2aa8 + 0x34 · Index in den Knopf); unbelegte bleiben ohne Bild und gesperrt.
    const int v = special_slot_[static_cast<size_t>(bit - kStdCommandCount)];
    return v >= 0 ? box(kFrameCommandsUnique, original_special_index(static_cast<SpecialCommand>(v))) : nullptr;
}

void Hud::draw_commands(Canvas& canvas) const {
    // Befehlsknöpfe: Bild aus commands_std (Box = Bit), gesperrte mit GreyOutFrame, gedrückter Befehl rot.
    if (!command_.frame || !command_.frame->visible()) return;
    const FrameBox* grey = first_box(frame_boxes_[kFrameGreyOut]);
    const FrameBox* white = first_box(frame_boxes_[kFrameWhite32]);
    for (int bit = 0; bit < kCommandBits; ++bit) {
        const Button* b = buttons_[static_cast<size_t>(kCommandButtonFirst + bit)];
        if (!b) continue;
        const RectF br = hud_rect(*b);
        if (bit == pressed_command_ && pending_ != PendingCommand::None && white)
            draw_box_in(canvas, *white, br, kPressedColour);
        if (const FrameBox* icon = command_icon(bit))
            draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()),
                        b->enabled ? kWhite : dimmed_colour(kWhite));
        if (!b->enabled && grey) draw_box_in(canvas, *grey, br, kWhite);
    }
}

void Hud::draw_counts(Canvas& canvas, const TextRenderer& text) const {
    draw_count(canvas, text, SpecialCommand::LayMines, mines_shown_);
    draw_count(canvas, text, SpecialCommand::MicroRocket, rockets_shown_);
    if (!stock_source_) return;
    for (const SpecialCommand c : {SpecialCommand::Airstrike, SpecialCommand::Medevac})
        draw_count(canvas, text, c, stock_source_(c));
}

void Hud::draw_count(Canvas& canvas, const TextRenderer& text, SpecialCommand command, int count) const {
    // fn_4a90f0: the number right aligned in font 1 at the right edge of the button - 1, its lower edge - 8.
    if (!command_.frame || !command_.frame->visible() || count <= 0) return;
    const Button* b = button(special_button(command));
    if (!b) return;
    const RectF br = hud_rect(*b);
    TextStyle style;
    style.font = FontId::TextBlocks;
    style.colour = kCountColour;
    style.align = TextAlign::Right;
    canvas.set_layer(kLayerText);
    text.draw(canvas, std::to_string(count), br.x1 - 1.0f, br.y1 - 8.0f, style);
    canvas.set_layer(kLayerOverlay);
}

void Hud::draw_unit_face(Canvas& canvas) const {
    if (!info_.frame || !info_.frame->visible()) return;
    // Großes Gesicht der aktuellen Einheit in UnitInfo (fn_4a90f0: Tabelle 0x592488 +0x08 über
    // renderer_view_reset_4aebb0, 64 x 64 bei (41, 56) im Rahmen).
    const RectF ir = hud_rect(*info_.frame);
    const RectF face = RectF::xywh(ir.x0 + kUnitInfoFaceX, ir.y0 + kUnitInfoFaceY, kFaceSize, kFaceSize);
    if (current_face_tex_ != kNoTexture)
        canvas.quad(current_face_tex_, face, RectF{0.0f, 0.0f, 1.0f, 1.0f}, kWhite);
    else if (current_type_icon_)
        draw_box_in(canvas, *current_type_icon_, face, kWhite);
    // Waffensymbole in weapon_1/2 (panel_slots_refresh_4ab3c0 setzt sie als Knopfbild, gezeichnet in ihrer Größe an der
    // linken oberen Ecke). ABWEICHUNG: hier über den Knopf gezeichnet, das Knopfbild selbst bleibt.
    for (size_t k = 0; k < current_weapon_icons_.size(); ++k) {
        const FrameBox* icon = current_weapon_icons_[k];
        const Button* b = buttons_[static_cast<size_t>(weapon_button(static_cast<int>(k)))];
        if (!icon || !b) continue;
        const RectF br = hud_rect(*b);
        draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()), kWhite);
    }
    if (info_.frame && info_.frame->visible())
        for (size_t k = 0; k < current_tech_icons_.size(); ++k) {
            const FrameBox* icon = current_tech_icons_[k];
            const Button* b = buttons_[static_cast<size_t>(tech_button(static_cast<int>(k)))];
            if (!icon || !b) continue;
            const RectF br = hud_rect(*b);
            draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()), kWhite);
        }
}

void Hud::draw_store_bar(Canvas& canvas) const {
    if (!store_bar_) return;
    const FrameBox* slot = info_.frame->find_box(kAmmoBarBox);
    if (!slot) return;
    const RectF ir = hud_rect(*info_.frame);
    const RectF ground =
        RectF::xywh(ir.x0 + slot->rect.x1 + kStoreBarGap, ir.y0 + slot->rect.y0, kStoreBarWidth, slot->rect.height());
    const float share = std::clamp(*store_bar_, 0.0f, 1.0f);
    canvas.quad(kNoTexture, ground, {}, kStoreGroundColour);  // white32 of hud.b2d is only an outline
    if (share <= 0.0f) return;
    // Shield in the colour of the original's dot over the suit: red 255, green 255 - 100 * share.
    const Argb colour =
        store_cloak_ ? kCloakStoreColour : 0xffff0000u | static_cast<uint32_t>(255.0f - 100.0f * share) << 8;
    canvas.quad(kNoTexture, RectF{ground.x0, ground.y0, ground.x0 + ground.width() * share, ground.y1}, {}, colour);
}

void Hud::draw_unit_info_extras(Canvas& canvas) const {
    if (!info_.frame || !info_.frame->visible()) return;
    draw_store_bar(canvas);
    if (!has_weapon_) return;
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
        if (const Button* b = buttons_[static_cast<size_t>(weapon_button(active_weapon_))]) {
            const FrameBox& white = frame_boxes_[kFrameWhite32].front();
            const RectF br = hud_rect(*b);
            draw_box_in(canvas, white, RectF::xywh(br.x0 - 1.0f, br.y0 - 1.0f, white.rect.width(), white.rect.height()),
                        kActiveWeaponColour);
        }
    // Leer-Symbol (quad_submit_53a900 mit MiscIcons[4]) oben links auf dem Knopf der leeren Waffe.
    const FrameBox* icon = find_in(misc_icons_, kNoAmmoIcon);
    if (!icon || !icon->drawn()) return;
    for (int k = 0; k < game::units::kWeaponSlots; ++k)
        if (weapon_empty_[static_cast<size_t>(k)])
            if (const Button* b = buttons_[static_cast<size_t>(weapon_button(k))]) {
                const RectF br = hud_rect(*b);
                draw_box_in(canvas, *icon, RectF::xywh(br.x0, br.y0, icon->rect.width(), icon->rect.height()), kWhite);
            }
}

}  // namespace restta::ui::ingame
