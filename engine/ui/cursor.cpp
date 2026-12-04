// Spielcursor: Zeigerbilder, Animation in Ticks, Zeichnen und Tooltip (ui/cursor.h).
//
// Original (Nvidia-Stand, Basis 0x400000): Zeigerverwalter fn_479580 0x479580 (Klasse 2, Daten ab 0x5b1c30, Ziel
// g_5b1c28 der Nachrichten 0x14 bis 0x17). Belegt am Nachbau:
//   Nachricht 1 (L_4795aa)  Zeitgeber, Eingabeempfänger, Zeigerform 0 (input_dispatch_14_479fe0(0)), Animationszeit
//                           0x5b1eb4 und Bild 0x5b1eb8 auf 0, Ebene 2 (swap_5b1eb0_resort_47a560(2)).
//   Nachricht 0xe13         Zeigerknoten (screen_nodes_create_479a40), 31 Texturen (load_cursor_sprites_47a190),
//                           Tooltip-Rahmen (tooltip_boxes_load_47a2a0).
//   Nachricht 7 (L_4796e1)  Maus: Cursorbereich = Anzeige (L_479717), Lage und Tasten merken, Treffertest-Ereignisse
//                           an die Oberfläche (timed_state_init_47a000: Zustände 4 bis 8 über hit_test_dispatch_404700;
//                           startet keine Animation, anders als docs/engine/eingabe.md 3.4 vermutet).
//   Nachricht 8 (L_4797ca)  Tooltip-Verzögerung (input::HoverTimer); bei Bewegung oder Tastenwechsel Tooltip-Text
//                           löschen (L_47988b: call_47a170_47a510(0), also Nachricht 0x17 mit 0).
//   Nachricht 0x14 (L_4798ab)  Zeigerform 0x5b1ccc setzen, Rückgabe die alte (input_dispatch_14_479fe0, nur < 0x1f).
//   Nachricht 0x15 (L_479930)  Eingabeempfänger 0x5b1c4c setzen (aktiver Bildschirm), Rückgabe der alte
//                              (send_15_479fc0). In der Engine verbindet die Schleife den Empfänger, nicht der Zeiger.
//   Nachricht 0x16 (L_4798bf)  Ziehbild: Knoten a hängt am Zeiger (0x5b1cf0), Griffpunkt aus dem Ereignis b
//                              (+0x1c/+0x20 nach 0x5b1ec0/0x5b1ec4), Versatz über view_point_offset_405500 nach
//                              0x5b1cf4/0x5b1cf8; gezeichnet als Zustandsbox des Knopfs mit Alpha 0x80 an Zeiger plus
//                              Versatz (quad_submit_rect_53a780). a = 0 beendet. Noch nicht umgesetzt (keine
//                              Schnittstelle in ui/cursor.h).
//   Nachricht 0x17 (L_479944)  Tooltip-Text: strcpy nach 0x5b1cfc (256 Byte), Zeiger 0x5b1dfc; 0 löscht.
// Gezeichnet in sorted_entry_draw_479b20: erst das Ziehbild (z 2.0), dann der Zeiger (z 1.5), dann der Tooltip
// (z 1.0, text_box_draw_47a330); die Engine zeichnet in Aufrufreihenfolge, draw_tooltip gehört nach draw.
#include "ui/cursor.h"

#include "input/cursor.h"
#include "ui/cursor_table.h"

#include <array>
#include <cstdint>

namespace restta::ui {

static_assert(kCursorTableCount == kCursorCount, "Tabelle 0x565e98 hat 31 Einträge");

namespace {

// Puffer 0x5b1cfc bis 0x5b1dfc.
constexpr size_t kTooltipBuffer = 0x100;

struct TooltipBox {
    bool present = false;
    TextureId texture = kNoTexture;
    float w = 0, h = 0;  // +0x14/+0x18 der Box (B2D-Felder 4 und 5)
    RectF uv;            // +0x20..+0x2c: u, v, u + du, v + dv (quad_submit_53a900)
};

}  // namespace

struct MouseCursor::Impl {
    std::array<TextureId, kCursorCount> textures{};
    std::array<TooltipBox, 3> boxes{};

    int shape = kCursorDefault;  // 0x5b1ccc
    int frame = 0;               // 0x5b1eb8
    float anim_time = 0;         // 0x5b1eb4, Sekunden

    int x = 0, y = 0;            // Cursor 0x5b1cd8/0x5b1cdc
    uint8_t buttons = 0;         // Tasten 0x5b1cec
    input::Rect area;            // Grenzen des Tooltips (Anzeige, L_479717)

    input::HoverTimer hover;
    std::string tooltip;         // 0x5b1cfc; leer = Zeiger 0x5b1dfc ist 0
};

MouseCursor::MouseCursor() : impl_(std::make_unique<Impl>()) {}
MouseCursor::~MouseCursor() = default;

void MouseCursor::load(const TextureLookup& textures) {
    // load_cursor_sprites_47a190: je Eintrag SPPD_TextureGetID mit dem Pfad, Ergebnis nach 0x5b1c50 + 4 * Index.
    const auto table = cursor_table();
    for (size_t i = 0; i < table.size(); ++i) {
        impl_->textures[i] = textures ? textures(table[i].path) : kNoTexture;
    }
}

void MouseCursor::load_tooltip_frame(const assets::B2dDocument& common, const TextureLookup& textures) {
    // tooltip_boxes_load_47a2a0: Rahmen "ToolTipBox", Boxen mit Kennung 0, 1, 2 (Suche ab Listenanfang, also bei
    // doppelter Kennung das letzte Bild der Datei, B2dFrame::find_id) nach +0x1e0, +0x214, +0x248.
    // ABWEICHUNG: Fehlt der Rahmen oder eine Box, stürzt das Original ab (memcpy von 0); hier fehlt nur das Teil.
    impl_->boxes = {};
    const assets::B2dFrame* frame = common.find_frame(kTooltipFrame);
    if (!frame) return;
    const int ids[3] = {kTooltipBoxLeft, kTooltipBoxMiddle, kTooltipBoxRight};
    for (size_t i = 0; i < 3; ++i) {
        const assets::B2dBitmap* b = frame->find_id(ids[i]);
        if (!b) continue;
        TooltipBox& box = impl_->boxes[i];
        box.present = true;
        box.w = static_cast<float>(b->w);
        box.h = static_cast<float>(b->h);
        box.uv = {b->u, b->v, b->u + b->du, b->v + b->dv};
        if (const assets::B2dTexture* t = common.find_texture(b->texture_uid); t && textures) {
            const std::string path = common.texture_path(*t);
            if (!path.empty()) box.texture = textures(path);
        }
    }
}

void MouseCursor::set_shape(int shape) {
    // ABWEICHUNG: input_dispatch_14_479fe0 übergeht Werte ab 0x1f (unsigned); hier gilt der normale Zeiger
    // (Vorgabe von ui/cursor.h).
    if (shape < 0 || shape >= kCursorCount) shape = kCursorDefault;
    if (shape == impl_->shape) return;
    impl_->shape = shape;
    // ABWEICHUNG: Nachricht 0x14 (L_4798ab) setzt nur 0x5b1ccc, Bild 0x5b1eb8 und Zeit 0x5b1eb4 laufen weiter. Ein
    // Bild über der Bildzahl der neuen Form (select2 hat 16, move2 8) läge mit u über 1 in einer fremden Zeile des
    // Blatts oder ganz außerhalb; die Animation beginnt darum bei jedem Wechsel bei Bild 0.
    impl_->frame = 0;
    impl_->anim_time = 0;
}

int MouseCursor::shape() const { return impl_->shape; }

void MouseCursor::set_tooltip(std::string_view text) {
    // ABWEICHUNG: Nachricht 0x17 kopiert ohne Grenze in den 256-Byte-Puffer 0x5b1cfc (dahinter liegt der Zeiger
    // 0x5b1dfc); hier wird auf 255 Zeichen gekürzt.
    if (text.size() > kTooltipBuffer - 1) text = text.substr(0, kTooltipBuffer - 1);
    impl_->tooltip.assign(text.data(), text.size());
}

void MouseCursor::tick(const input::InputFrame& in, float tick_seconds) {
    Impl& s = *impl_;
    const input::MouseFrame& m = in.mouse();

    // Nachricht 7: Lage und Tasten merken; Nachricht 8: Verzögerung. Verändert heißt wie im HoverTimer: x, y oder
    // Tasten anders als beim vorigen Takt.
    const bool changed = m.x != s.x || m.y != s.y || m.buttons != s.buttons;
    s.x = m.x;
    s.y = m.y;
    s.buttons = m.buttons;
    s.area = in.area();
    s.hover.on_mouse(m);
    s.hover.tick(static_cast<double>(tick_seconds));
    // ORIGINAL: L_47988b löscht bei jeder Bewegung den Tooltip-Text (call_47a170_47a510(0)). Bildschirme setzen ihn
    // darum in jedem Takt neu, solange der Zeiger über dem Knopf steht (Test in tests/ui/test_cursor.cpp).
    if (changed) s.tooltip.clear();

    // Animation (sorted_entry_draw_479b20 0x479bd3..0x479c4a, im Original je gezeichnetem Bild, hier je Takt nach
    // architektur.md 3): nur bei mehr als einem Bild. Zeit += Taktlänge; ist sie echt größer als die Bilddauer, so
    // oft Bilddauer abziehen und Bild = (Bild + 1) % Bildzahl, bis sie es nicht mehr ist.
    // ORIGINAL: Gerechnet wird wie auf dem x87 (Summe und Vergleich in double, gespeichert als float); bei 30 Hz und
    // 0.1 s wechselt das Bild darum nach 3, 6, 9 Takten (3 * 1/30f liegt über 0.1f), bei 0.05 s nach 2, 3, 5, 6.
    const CursorSprite& c = cursor_sprite(s.shape);
    if (c.frame_count > 1) {
        const double dur = static_cast<double>(c.frame_seconds);
        double t = static_cast<double>(s.anim_time) + static_cast<double>(tick_seconds);
        // ABWEICHUNG: Bilddauer 0 oder kleiner ergäbe im Original eine Endlosschleife; die Tabelle hat keine.
        if (dur > 0 && t > dur) {
            do {
                t -= dur;
                s.frame = (s.frame + 1) % c.frame_count;
            } while (t > dur);
        }
        s.anim_time = static_cast<float>(t);
    }
}

float MouseCursor::x() const { return static_cast<float>(impl_->x); }
float MouseCursor::y() const { return static_cast<float>(impl_->y); }
int MouseCursor::frame() const { return impl_->frame; }

void MouseCursor::draw(Canvas& canvas) const {
    const Impl& s = *impl_;
    const TextureId tex = s.textures[static_cast<size_t>(s.shape)];
    // Ohne Textur (load fehlt oder Bild fehlt) kein Zeiger statt eines weißen Vierecks.
    if (tex == kNoTexture) return;
    const CursorSprite& c = cursor_sprite(s.shape);

    // UV (0x479bd3..0x479cea): eine Kachel des Blatts, bei einem Bild die ganze Textur.
    RectF uv{0.0f, 0.0f, 1.0f, 1.0f};
    if (c.frame_count > 1) {
        float u = static_cast<float>(s.frame) * c.frame_du + c.start_u;
        float v = c.start_v;
        while (u >= 1.0f) {  // 0x55c30c, Vergleich test ah, 1: weiter bei u >= 1
            u -= 1.0f;
            v += c.frame_dv;
        }
        uv = {u, v, u + c.frame_du, v + c.frame_dv};
    }

    // Lage (L_479cea): Cursor plus Versatz der Tabelle, 32 x 32, weiß.
    const float x0 = static_cast<float>(s.x + c.offset_x);
    const float y0 = static_cast<float>(s.y + c.offset_y);
    canvas.set_layer(kCursorLayer);
    canvas.quad(tex, {x0, y0, x0 + kCursorQuadSize, y0 + kCursorQuadSize}, uv, 0xffffffffu);
}

void MouseCursor::draw_tooltip(Canvas& canvas, const TextRenderer& text) const {
    const Impl& s = *impl_;
    // sorted_entry_draw_479b20: nur mit Text (0x5b1dfc) und sichtbar (0x5b1e0c == 1).
    if (s.tooltip.empty() || !s.hover.visible()) return;

    // text_box_draw_47a330 mit x = Cursor x, y = Cursor y + 18, z 1.0, Farbe 0xffffffff.
    constexpr FontId kFont = FontId::TextBlocks;  // global_5b1910_get 0x402da0
    const TooltipBox& left = s.boxes[0];
    const TooltipBox& middle = s.boxes[1];
    const TooltipBox& right = s.boxes[2];
    const float text_w = static_cast<float>(text.width(kFont, s.tooltip));  // string_sum_table_1c_5384b0
    const float glyph_h = static_cast<float>(text.line_height(kFont));      // Wort +0 der Schrift: größte Höhe
    // Höhe des Tooltips = Höhe der mittleren Box (+0x22c). Ohne Rahmen (Engine) die Zeilenhöhe.
    const float box_h = middle.present ? middle.h : glyph_h;
    const float text_dy = (box_h - glyph_h) * kTooltipTextCenter;
    const float total_w = left.w + text_w + right.w;  // +0x1f4 + Breite + +0x25c

    float x = static_cast<float>(s.x);
    float y = static_cast<float>(s.y) + kTooltipOffsetY;
    // Im Bild halten: rechte und untere Kante aus der ungeklemmten Lage, dann links/oben auf 0 (0x55c324), dann
    // rechts/unten an die Anzeige (Ansicht +0x50, +0x10/+0x14). Die Anzeigegröße ist hier der Cursorbereich, den
    // L_479717 im Original auf 0, 0, Breite, Höhe der Anzeige setzt (vermutet gleichwertig).
    const float right_edge = x + total_w;
    const float bottom_edge = y + box_h;
    const float min_x = static_cast<float>(s.area.x);
    const float min_y = static_cast<float>(s.area.y);
    const float max_x = static_cast<float>(s.area.x + s.area.w);
    const float max_y = static_cast<float>(s.area.y + s.area.h);
    if (x < min_x) x = min_x;
    if (y < min_y) y = min_y;
    if (right_edge > max_x) x = max_x - total_w;
    if (bottom_edge > max_y) y = max_y - box_h;

    // Deckkraft mal 255, abgeschnitten (__ftol); Rahmen weiß mit diesem Alpha, Text schwarz (Farbe = nur Alpha,
    // push ebx vor string_draw_5386a0).
    const double alpha = static_cast<double>(s.hover.alpha()) * static_cast<double>(kTooltipAlphaScale);
    const Argb a = static_cast<Argb>(static_cast<uint8_t>(static_cast<int>(alpha))) << 24;
    const Argb box_colour = a | 0x00ffffffu;

    canvas.set_layer(kCursorLayer);
    // Links (quad_submit_53a900 in Boxgröße), Mitte gestreckt auf Textbreite x Höhe der Mitte (0x53ad60), rechts
    // an x + Gesamtbreite - rechte Breite (0x53a900). Die B2D-Lage der Boxen (+0x0c/+0x10) nutzt das Original nicht.
    if (left.present) canvas.quad(left.texture, RectF::xywh(x, y, left.w, left.h), left.uv, box_colour);
    if (middle.present) canvas.quad(middle.texture, RectF::xywh(x + left.w, y, text_w, middle.h), middle.uv, box_colour);
    if (right.present) {
        canvas.quad(right.texture, RectF::xywh(x + total_w - right.w, y, right.w, right.h), right.uv, box_colour);
    }
    // Vor dem Text ruft das Original die Methode +0x40 der Renderertabelle der Ansicht (Bedeutung offen, vermutet
    // Abschluss der Rahmenvierecke); der Canvas zeichnet ohnehin in Aufrufreihenfolge.
    TextStyle style;
    style.font = kFont;
    style.colour = a;
    style.align = TextAlign::Left;
    text.draw(canvas, s.tooltip, x + left.w, y + text_dy, style);
}

}  // namespace restta::ui
