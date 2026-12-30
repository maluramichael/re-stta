// Tests für ui/cursor.h und ui/cursor_table.h: Exe-Tabelle 0x565e98, Animation in Ticks, Zeichnen über
// RecordingCanvas, Tooltip mit Verzögerung, Einblenden und Rahmen aus common/common.b2d.
#include "exe_image.h"
#include "input_feed.h"
#include "test.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "input/input_frame.h"
#include "ui/canvas.h"
#include "ui/cursor.h"
#include "ui/cursor_table.h"
#include "ui/ingame/hover_cursor.h"
#include "ui/text.h"

#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace restta;

namespace {

constexpr float kTick = 1.0f / 30.0f;

uint32_t float_bits(float f) {
    uint32_t u = 0;
    std::memcpy(&u, &f, 4);
    return u;
}

// Eingabe über den echten InputSampler (Fenster 640x480 = Cursorbereich, Abbildung 1:1).
struct Feed : test_ui::InputFeed {
    void tick(ui::MouseCursor& c) { c.tick(sampler.end_tick(kTick), kTick); }
};

// Texturkennung je Pfad, gleiche Pfade gleiche Kennung (wie das Texturregister); merkt die Anfragen.
struct Lookup {
    std::map<std::string, ui::TextureId> ids;
    std::vector<std::string> asked;
    ui::TextureLookup fn() {
        return [this](std::string_view p) {
            asked.emplace_back(p);
            auto [it, fresh] = ids.try_emplace(std::string(p), static_cast<ui::TextureId>(ids.size() + 1));
            (void)fresh;
            return it->second;
        };
    }
    ui::TextureId id(const std::string& p) const {
        const auto it = ids.find(p);
        return it == ids.end() ? ui::kNoTexture : it->second;
    }
};

// Attrappe der Schrift: jedes Zeichen 6 Pixel breit, Zeilenhöhe 10; merkt die Zeichenaufrufe.
class FakeText final : public ui::TextRenderer {
public:
    struct Call {
        std::string text;
        float x, y;
        ui::TextStyle style;
    };
    mutable std::vector<Call> calls;

    int width(ui::FontId, std::string_view text) const override { return 6 * static_cast<int>(text.size()); }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle& style) const override {
        calls.push_back({std::string(text), x, y, style});
        return static_cast<float>(width(style.font, text));
    }
    float draw_block(ui::Canvas& c, std::string_view text, const ui::RectF& box,
                     const ui::TextStyle& style) const override {
        draw(c, text, box.x0, box.y0, style);
        return 10.0f;
    }
};

// Eigener Rahmen (keine Spieldaten): Boxen 0 links 4x13, 1 Mitte 2x13, 2 rechts 4x13 auf einer Textur 16x16.
assets::B2dDocument tooltip_doc() {
    assets::B2dDocument d;
    d.path = "common/common.b2d";
    d.textures.push_back({0, 7, ".\\textures\\tip.ppm"});
    assets::B2dFrame f;
    f.index = 0;
    f.name = "ToolTipBox";
    f.width = 12;
    f.height = 13;
    auto box = [](int id, int w, float u, float du) {
        assets::B2dBitmap b;
        b.texture_uid = 7;
        b.id = id;
        b.w = w;
        b.h = 13;
        b.u = u;
        b.v = 0.0f;
        b.du = du;
        b.dv = 0.8125f;
        return b;
    };
    f.bitmaps.push_back(box(2, 4, 0.25f, 0.25f));
    f.bitmaps.push_back(box(1, 2, 0.25f, 0.125f));
    f.bitmaps.push_back(box(0, 4, 0.0f, 0.25f));
    d.frames.push_back(f);
    return d;
}

std::vector<int> frames_over(ui::MouseCursor& c, Feed& feed, int ticks) {
    std::vector<int> out;
    for (int i = 0; i < ticks; ++i) {
        feed.tick(c);
        out.push_back(c.frame());
    }
    return out;
}

}  // namespace

TEST("ui: cursor Tabelle hat 31 Einträge mit Pfaden unter sprites/cursor") {
    const auto t = ui::cursor_table();
    REQUIRE(t.size() == static_cast<size_t>(ui::kCursorCount));
    for (const ui::CursorSprite& c : t) {
        const std::string_view p = c.path;
        CHECK(p.starts_with("sprites/cursor/"));
        CHECK(p.ends_with(".ppm"));
        CHECK(c.frame_count == 1 || c.frame_count == 4 || c.frame_count == 8 || c.frame_count == 16);
        CHECK(c.frame_seconds > 0.0f);
        // Ein Blatt mit mehreren Bildern hat eine Kachelgröße, Einzelbilder nutzen die ganze Textur.
        if (c.frame_count > 1) CHECK(c.frame_du > 0.0f && c.frame_dv > 0.0f);
    }
    CHECK_EQ(std::string(ui::cursor_sprite(ui::kCursorDefault).path), std::string("sprites/cursor/select2.ppm"));
    CHECK_EQ(ui::cursor_sprite(-1).path, ui::cursor_sprite(0).path);
    CHECK_EQ(ui::cursor_sprite(31).path, ui::cursor_sprite(0).path);
}

TEST("ui: cursor Tabelle gleich der Exe (0x565e98)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto t = ui::cursor_table();
    for (int i = 0; i < ui::kCursorTableCount; ++i) {
        const uint32_t e = ui::kCursorTableAddress + ui::kCursorTableEntrySize * static_cast<uint32_t>(i);
        const ui::CursorSprite& c = t[static_cast<size_t>(i)];
        CHECK_EQ(exe.cstring(exe.u32(e)), std::string(c.path));
        CHECK_EQ(exe.i32(e + 0x04), c.offset_x);
        CHECK_EQ(exe.i32(e + 0x08), c.offset_y);
        CHECK_EQ(exe.i32(e + 0x0c), c.frame_count);
        CHECK_EQ(exe.u32(e + 0x10), float_bits(c.start_u));
        CHECK_EQ(exe.u32(e + 0x14), float_bits(c.start_v));
        CHECK_EQ(exe.u32(e + 0x18), float_bits(c.frame_du));
        CHECK_EQ(exe.u32(e + 0x1c), float_bits(c.frame_dv));
        CHECK_EQ(exe.u32(e + 0x20), float_bits(c.frame_seconds));
    }
    // Ende der Schleife in load_cursor_sprites_47a190 (0x5662f4): dort beginnen die Pfade, der letzte zuerst.
    const uint32_t end = ui::kCursorTableAddress + ui::kCursorTableEntrySize * ui::kCursorTableCount;
    CHECK_EQ(end, 0x5662f4u);
    CHECK_EQ(exe.u32(end - ui::kCursorTableEntrySize), end);
    // Zahlen aus sorted_entry_draw_479b20 und text_box_draw_47a330.
    CHECK_EQ(exe.u32(0x55c75c), float_bits(ui::kCursorQuadSize));
    CHECK_EQ(exe.u32(0x55c758), float_bits(ui::kTooltipOffsetY));
    CHECK_EQ(exe.u32(0x55c308), float_bits(ui::kTooltipTextCenter));
    CHECK_EQ(exe.u32(0x55c314), float_bits(ui::kTooltipAlphaScale));
    CHECK_EQ(exe.u32(0x55c30c), float_bits(1.0f));  // Grenze u beim Zeilenwechsel
    // Ebenentabelle 0x560990 (20 Byte je Eintrag, Wort 4): Eintrag 2 Zeiger, Eintrag 0 Zeiger über Dialogen.
    CHECK_EQ(exe.i32(0x560990 + 2 * 20 + 0x10), ui::kCursorLayer);
    CHECK_EQ(exe.i32(0x560990 + 0 * 20 + 0x10), ui::kCursorLayerOverDialog);
    // Tooltip-Rahmen und Schrift.
    CHECK_EQ(exe.cstring(0x56665c), std::string(ui::kTooltipB2dPath));
    CHECK_EQ(exe.cstring(0x566650), std::string(ui::kTooltipFrame));
    CHECK_EQ(exe.cstring(0x5608d8), std::string("text blocks"));  // zweite Schrift = 0x5b1910
}

TEST("ui: cursor Pfade der Tabelle liegen in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const ui::CursorSprite& c : ui::cursor_table()) {
        if (!fs.exists(c.path)) test::fail(__FILE__, __LINE__, std::string("fehlt: ") + c.path);
    }
}

TEST("ui: cursor Animation wechselt nach der belegten Zeit bei 30 Hz") {
    Feed feed;
    ui::MouseCursor c;
    // select2 (Index 0): 16 Bilder zu 0.1 s; 3 * 1/30f liegt über 0.1f, also Wechsel nach 3, 6, 9 Takten.
    CHECK_EQ(c.shape(), ui::kCursorDefault);
    const std::vector<int> a = frames_over(c, feed, 9);
    CHECK((a == std::vector<int>{0, 0, 1, 1, 1, 2, 2, 2, 3}));
    // Nach 48 Takten (16 Bilder) wieder Bild 0.
    frames_over(c, feed, 39);
    CHECK_EQ(c.frame(), 0);

    // attack2 (Index 4): 8 Bilder zu 0.05 s, Wechsel nach 2, 3, 5, 6 Takten.
    c.set_shape(4);
    const std::vector<int> b = frames_over(c, feed, 6);
    CHECK((b == std::vector<int>{0, 1, 2, 2, 3, 4}));
    // Bildzahl 8: nach 8 Wechseln wieder 0 (12 Takte zu 1.5 Takten je Bild).
    c.set_shape(16);
    CHECK_EQ(c.frame(), 0);
    frames_over(c, feed, 12);
    CHECK_EQ(c.frame(), 0);
}

TEST("ui: cursor Einzelbild animiert nicht") {
    Feed feed;
    ui::MouseCursor c;
    c.set_shape(1);  // hand.ppm
    frames_over(c, feed, 20);
    CHECK_EQ(c.frame(), 0);
}

TEST("ui: cursor Formwechsel beginnt bei Bild 0") {
    Feed feed;
    ui::MouseCursor c;
    frames_over(c, feed, 15);  // select2 Bild 5
    CHECK_EQ(c.frame(), 5);
    c.set_shape(0);  // gleiche Form: nichts beginnt von vorn
    CHECK_EQ(c.frame(), 5);
    c.set_shape(2);  // move2
    CHECK_EQ(c.shape(), 2);
    CHECK_EQ(c.frame(), 0);
    // Die Zeit beginnt auch von vorn: erster Wechsel wieder nach 3 Takten.
    CHECK((frames_over(c, feed, 3) == std::vector<int>{0, 0, 1}));
    // Ungültige Formen setzen den normalen Zeiger.
    c.set_shape(31);
    CHECK_EQ(c.shape(), ui::kCursorDefault);
    CHECK_EQ(c.frame(), 0);
    c.set_shape(5);
    c.set_shape(-3);
    CHECK_EQ(c.shape(), ui::kCursorDefault);
}

TEST("ui: cursor Zeichnen mit Hotspot, UV des laufenden Bildes und Ebene") {
    Feed feed;
    Lookup look;
    ui::MouseCursor c;
    c.load(look.fn());
    CHECK_EQ(look.asked.size(), static_cast<size_t>(ui::kCursorCount));
    CHECK_EQ(look.asked[1], std::string("sprites/cursor/hand.ppm"));

    feed.move(100, 200);
    feed.tick(c);
    CHECK_EQ(c.x(), 100.0f);
    CHECK_EQ(c.y(), 200.0f);

    // hand: Versatz -16, -12, ein Bild, ganze Textur.
    c.set_shape(1);
    ui::RecordingCanvas rc;
    c.draw(rc);
    REQUIRE(rc.calls().size() == 2u);
    CHECK(rc.calls()[0].kind == ui::DrawCall::Kind::Layer);
    CHECK_EQ(rc.calls()[0].layer, ui::kCursorLayer);
    const ui::DrawCall& q = rc.calls()[1];
    CHECK(q.kind == ui::DrawCall::Kind::Quad);
    CHECK_EQ(q.texture, look.id("sprites/cursor/hand.ppm"));
    CHECK((q.dst == ui::RectF{84.0f, 188.0f, 116.0f, 220.0f}));
    CHECK((q.uv == ui::RectF{0.0f, 0.0f, 1.0f, 1.0f}));
    CHECK_EQ(q.colour, 0xffffffffu);

    // select2 Bild 5: Spalte 1, Zeile 1 im 4x4-Blatt, Versatz 0, 0.
    c.set_shape(0);
    frames_over(c, feed, 15);
    REQUIRE(c.frame() == 5);
    rc.clear();
    c.draw(rc);
    REQUIRE(rc.quads().size() == 1u);
    CHECK((rc.quads()[0].dst == ui::RectF{100.0f, 200.0f, 132.0f, 232.0f}));
    CHECK((rc.quads()[0].uv == ui::RectF{0.25f, 0.25f, 0.5f, 0.5f}));

    // move2 zweite Fassung (Index 3, Start v 0.5) Bild 4: u läuft über 1, also u 0 in der nächsten Zeile.
    c.set_shape(3);
    frames_over(c, feed, 12);
    REQUIRE(c.frame() == 4);
    rc.clear();
    c.draw(rc);
    REQUIRE(rc.quads().size() == 1u);
    CHECK_EQ(rc.quads()[0].texture, look.id("sprites/cursor/move2.ppm"));
    CHECK((rc.quads()[0].dst == ui::RectF{84.0f, 188.0f, 116.0f, 220.0f}));
    CHECK((rc.quads()[0].uv == ui::RectF{0.0f, 0.75f, 0.25f, 1.0f}));

    // draw ist konstant: zweimal gezeichnet, gleiches Bild.
    ui::RecordingCanvas rc2;
    c.draw(rc2);
    CHECK(rc2.quads() == rc.quads());
}

TEST("ui: cursor ohne Texturen zeichnet nichts") {
    Feed feed;
    ui::MouseCursor c;
    feed.move(10, 10);
    feed.tick(c);
    ui::RecordingCanvas rc;
    c.draw(rc);
    CHECK(rc.quads().empty());
}

TEST("ui: cursor Tooltip erscheint nach 0.15 s ohne Bewegung und blendet mit 10 je Sekunde ein") {
    Feed feed;
    Lookup look;
    FakeText text;
    ui::MouseCursor c;
    c.load_tooltip_frame(tooltip_doc(), look.fn());
    CHECK((look.asked ==
           std::vector<std::string>{"common/textures/tip.ppm", "common/textures/tip.ppm", "common/textures/tip.ppm"}));

    feed.move(100, 100);
    std::vector<int> alpha;  // Alphabyte des Textes je Takt, -1 = nicht gezeichnet
    for (int i = 0; i < 10; ++i) {
        c.set_tooltip("Hallo");  // wie ein Bildschirm, der den Text in jedem Takt über dem Knopf setzt
        feed.tick(c);
        ui::RecordingCanvas rc;
        text.calls.clear();
        c.draw_tooltip(rc, text);
        alpha.push_back(text.calls.empty() ? -1 : static_cast<int>(text.calls[0].style.colour >> 24));
    }
    // Takt 1 bewegt (Verzögerung 0), Takte 2 bis 5 zählen 4/30 s, Takt 6 liegt mit 5/30 s über 0.15 s: sichtbar mit
    // Deckkraft 0, dann je Takt + 1/3 (10 je Sekunde) bis 1.
    CHECK((alpha == std::vector<int>{-1, -1, -1, -1, -1, 0, 85, 170, 255, 255}));

    // Lage: x = Cursor, y = Cursor + 18; links 4, Mitte auf Textbreite 30 gestreckt, rechts 4; Text schwarz.
    ui::RecordingCanvas rc;
    text.calls.clear();
    c.draw_tooltip(rc, text);
    REQUIRE(rc.calls().size() == 4u);
    CHECK(rc.calls()[0].kind == ui::DrawCall::Kind::Layer);
    CHECK_EQ(rc.calls()[0].layer, ui::kCursorLayer);
    const auto q = rc.quads();
    REQUIRE(q.size() == 3u);
    CHECK((q[0].dst == ui::RectF{100.0f, 118.0f, 104.0f, 131.0f}));
    CHECK((q[0].uv == ui::RectF{0.0f, 0.0f, 0.25f, 0.8125f}));
    CHECK((q[1].dst == ui::RectF{104.0f, 118.0f, 134.0f, 131.0f}));
    CHECK((q[1].uv == ui::RectF{0.25f, 0.0f, 0.375f, 0.8125f}));
    CHECK((q[2].dst == ui::RectF{134.0f, 118.0f, 138.0f, 131.0f}));
    for (const ui::DrawCall& d : q) {
        CHECK_EQ(d.colour, 0xffffffffu);
        CHECK_EQ(d.texture, look.id("common/textures/tip.ppm"));
    }
    REQUIRE(text.calls.size() == 1u);
    CHECK_EQ(text.calls[0].text, std::string("Hallo"));
    CHECK_EQ(text.calls[0].x, 104.0f);
    CHECK_EQ(text.calls[0].y, 119.5f);  // 118 + (13 - 10) * 0.5
    CHECK(text.calls[0].style.font == ui::FontId::TextBlocks);
    CHECK_EQ(text.calls[0].style.colour, 0xff000000u);
}

TEST("ui: cursor Tooltip-Text verschwindet bei Bewegung") {
    Feed feed;
    FakeText text;
    ui::MouseCursor c;
    feed.move(50, 50);
    feed.tick(c);
    c.set_tooltip("Hallo");
    for (int i = 0; i < 6; ++i) feed.tick(c);
    ui::RecordingCanvas rc;
    c.draw_tooltip(rc, text);
    CHECK_EQ(text.calls.size(), 1u);  // ohne Rahmen nur der Text
    CHECK(rc.quads().empty());

    // ORIGINAL: Bewegung löscht den Text (L_47988b); ohne neues set_tooltip bleibt er weg, auch nach langer Ruhe.
    feed.move(51, 50);
    feed.tick(c);
    for (int i = 0; i < 20; ++i) feed.tick(c);
    text.calls.clear();
    c.draw_tooltip(rc, text);
    CHECK(text.calls.empty());

    // Ein Tastenwechsel zählt wie Bewegung.
    c.set_tooltip("Hallo");
    feed.left(true);
    feed.tick(c);
    for (int i = 0; i < 20; ++i) feed.tick(c);
    c.draw_tooltip(rc, text);
    CHECK(text.calls.empty());
}

TEST("ui: cursor Tooltip bleibt im Bild") {
    Feed feed;
    Lookup look;
    const FakeText text;
    ui::MouseCursor c;
    c.load_tooltip_frame(tooltip_doc(), look.fn());
    feed.move(630, 470);
    for (int i = 0; i < 8; ++i) {
        c.set_tooltip("Hallo");
        feed.tick(c);
    }
    ui::RecordingCanvas rc;
    c.draw_tooltip(rc, text);
    const auto q = rc.quads();
    REQUIRE(q.size() == 3u);
    // Gesamtbreite 4 + 30 + 4 = 38: x = 640 - 38; Höhe 13: y = 480 - 13.
    CHECK((q[0].dst == ui::RectF{602.0f, 467.0f, 606.0f, 480.0f}));
    CHECK((q[2].dst == ui::RectF{636.0f, 467.0f, 640.0f, 480.0f}));
}

TEST("ui: cursor Tooltip-Text wird auf 255 Zeichen gekürzt") {
    Feed feed;
    FakeText text;
    ui::MouseCursor c;
    feed.move(5, 5);
    feed.tick(c);
    c.set_tooltip(std::string(300, 'x'));
    for (int i = 0; i < 6; ++i) feed.tick(c);
    ui::RecordingCanvas rc;
    c.draw_tooltip(rc, text);
    REQUIRE(text.calls.size() == 1u);
    CHECK_EQ(text.calls[0].text.size(), 255u);
}

TEST("ui: cursor Tooltip-Rahmen aus common/common.b2d der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto doc = assets::load_b2d(fs, ui::kTooltipB2dPath);
    REQUIRE(doc.ok());
    const assets::B2dFrame* frame = doc->find_frame(ui::kTooltipFrame);
    REQUIRE(frame != nullptr);
    CHECK_EQ(frame->width, 12);
    CHECK_EQ(frame->height, 13);

    Lookup look;
    ui::MouseCursor c;
    c.load_tooltip_frame(*doc, look.fn());
    REQUIRE(look.asked.size() == 3u);
    for (const std::string& p : look.asked) {
        if (!fs.exists(p)) test::fail(__FILE__, __LINE__, "Textur fehlt: " + p);
    }

    Feed feed;
    const FakeText text;
    feed.move(200, 100);
    for (int i = 0; i < 8; ++i) {
        c.set_tooltip("abc");
        feed.tick(c);
    }
    ui::RecordingCanvas rc;
    c.draw_tooltip(rc, text);
    const auto q = rc.quads();
    REQUIRE(q.size() == 3u);
    const int ids[3] = {ui::kTooltipBoxLeft, ui::kTooltipBoxMiddle, ui::kTooltipBoxRight};
    float x = 200.0f;
    for (int i = 0; i < 3; ++i) {
        const assets::B2dBitmap* b = frame->find_id(ids[i]);
        REQUIRE(b != nullptr);
        const float w = i == 1 ? 18.0f : static_cast<float>(b->w);  // Mitte auf Textbreite 3 * 6
        CHECK((q[static_cast<size_t>(i)].dst == ui::RectF::xywh(x, 118.0f, w, static_cast<float>(b->h))));
        CHECK((q[static_cast<size_t>(i)].uv == ui::RectF{b->u, b->v, b->u + b->du, b->v + b->dv}));
        x += w;
    }
}

// One row per line of the normal mode (docs/engine/eingabe/dateien-und-verhalten.md 2.2).
TEST("ui: cursor normal mode shape per target, with and without a selection") {
    using ui::ingame::HoverTarget;
    using Unit = HoverTarget::Unit;
    struct Row {
        HoverTarget target;
        int shape = 0;
    };
    const Row rows[] = {
        {{Unit::Usable, false, false}, ui::kCursorHand},       {{Unit::Usable, true, false}, ui::kCursorHand},
        {{Unit::Selectable, false, false}, ui::kCursorSelect}, {{Unit::Selectable, true, false}, ui::kCursorSelect},
        {{Unit::Own, false, false}, ui::kCursorSelectBlocked}, {{Unit::Own, true, true}, ui::kCursorMove},
        {{Unit::Own, true, false}, ui::kCursorMoveBlocked},    {{Unit::Enemy, true, false}, ui::kCursorAttack},
        {{Unit::Enemy, false, false}, ui::kCursorDefault},     {{Unit::None, true, true}, ui::kCursorMove},
        {{Unit::None, true, false}, ui::kCursorMoveBlocked},   {{Unit::None, false, false}, ui::kCursorDefault},
    };
    for (const Row& r : rows) CHECK_EQ(ui::ingame::hover_cursor_shape(r.target), r.shape);
}

namespace {

using ui::ingame::HoverMode;
using Under = ui::ingame::HoverTarget::Unit;

constexpr bool kOnGround = true;
constexpr bool kBesideGround = false;
constexpr bool kTechOnUnit = true;

// The shape of a mode over a unit (or none), on ground or beside it.
int mode_shape(HoverMode mode, Under unit, bool ground) {
    const bool selection = true;
    return ui::ingame::hover_cursor_shape({unit, selection, ground, mode});
}

// Allowed over units of one kind only, whatever the ground.
void check_unit_mode(HoverMode mode, Under wanted, int allowed, int blocked) {
    for (const Under u : {Under::None, Under::Selectable, Under::Own, Under::Enemy, Under::Fallen}) {
        const bool fits = u == wanted || (wanted == Under::Own && u == Under::Selectable);
        CHECK_EQ(mode_shape(mode, u, kOnGround), fits ? allowed : blocked);
    }
}

// Allowed on ground, whatever unit stands there.
void check_ground_mode(HoverMode mode, int allowed, int blocked) {
    for (const Under u : {Under::None, Under::Selectable, Under::Enemy}) {
        CHECK_EQ(mode_shape(mode, u, kOnGround), allowed);
        CHECK_EQ(mode_shape(mode, u, kBesideGround), blocked);
    }
}

// A shot: at a foreign unit, else at the ground.
void check_shot_mode(HoverMode mode, int allowed, int blocked) {
    CHECK_EQ(mode_shape(mode, Under::Enemy, kBesideGround), allowed);
    CHECK_EQ(mode_shape(mode, Under::Enemy, kOnGround), allowed);
    CHECK_EQ(mode_shape(mode, Under::None, kOnGround), ui::kCursorAttackGround);
    CHECK_EQ(mode_shape(mode, Under::Selectable, kOnGround), ui::kCursorAttackGround);
    CHECK_EQ(mode_shape(mode, Under::None, kBesideGround), blocked);
}

}  // namespace

TEST("ui: cursor every mode shows the hand over a thing to use") {
    for (int m = 0; m <= static_cast<int>(HoverMode::Waypoints); ++m)
        CHECK_EQ(mode_shape(static_cast<HoverMode>(m), Under::Usable, kOnGround), ui::kCursorHand);
}

TEST("ui: cursor move mode") {
    check_ground_mode(HoverMode::Move, ui::kCursorMove, ui::kCursorMoveBlocked);
}

TEST("ui: cursor attack mode") {
    check_unit_mode(HoverMode::Attack, Under::Enemy, ui::kCursorAttack, ui::kCursorAttackBlocked);
}

TEST("ui: cursor guard mode") {
    check_unit_mode(HoverMode::Guard, Under::Own, ui::kCursorGuard, ui::kCursorGuardBlocked);
    CHECK_EQ(ui::ingame::hud_cursor_shape(HoverMode::Guard), ui::kCursorGuardBlocked);
    CHECK_EQ(ui::ingame::hud_cursor_shape(HoverMode::Move), ui::kCursorDefault);
}

TEST("ui: cursor heal mode") {
    check_unit_mode(HoverMode::Heal, Under::Own, ui::kCursorHeal, ui::kCursorHealBlocked);
    CHECK_EQ(ui::ingame::hud_cursor_shape(HoverMode::Heal), ui::kCursorHealBlocked);
}

TEST("ui: cursor repair mode") {
    check_unit_mode(HoverMode::Repair, Under::Own, ui::kCursorRepair, ui::kCursorRepairBlocked);
    CHECK_EQ(ui::ingame::hud_cursor_shape(HoverMode::Repair), ui::kCursorRepairBlocked);
}

TEST("ui: cursor control mind mode") {
    check_unit_mode(HoverMode::ControlMind, Under::Enemy, ui::kCursorControlMind, ui::kCursorControlMindBlocked);
}

TEST("ui: cursor lay mines mode") {
    check_ground_mode(HoverMode::LayMines, ui::kCursorLayMines, ui::kCursorLayMinesBlocked);
}

TEST("ui: cursor medevac mode") {
    check_unit_mode(HoverMode::Medevac, Under::Fallen, ui::kCursorMedevac, ui::kCursorMedevacBlocked);
    CHECK_EQ(ui::ingame::hud_cursor_shape(HoverMode::Medevac), ui::kCursorMedevacBlocked);
}

TEST("ui: cursor airstrike mode") {
    CHECK_EQ(mode_shape(HoverMode::Airstrike, Under::None, kOnGround), ui::kCursorAirstrike);
    CHECK_EQ(mode_shape(HoverMode::Airstrike, Under::Enemy, kBesideGround), ui::kCursorAirstrike);
    CHECK_EQ(mode_shape(HoverMode::Airstrike, Under::None, kBesideGround), ui::kCursorAirstrikeBlocked);
    CHECK_EQ(mode_shape(HoverMode::Airstrike, Under::Selectable, kBesideGround), ui::kCursorAirstrikeBlocked);
}

TEST("ui: cursor pick up bug mode") {
    check_unit_mode(HoverMode::PickUpBug, Under::Enemy, ui::kCursorPickUpBug, ui::kCursorPickUpBugBlocked);
}

TEST("ui: cursor micro rocket mode") {
    check_shot_mode(HoverMode::MicroRocket, ui::kCursorMicroRocket, ui::kCursorMicroRocketBlocked);
}

TEST("ui: cursor artillery mode") {
    check_shot_mode(HoverMode::Artillery, ui::kCursorArtillery, ui::kCursorArtilleryBlocked);
}

TEST("ui: cursor tech on a unit mode") {
    check_unit_mode(HoverMode::TechOnUnit, Under::Enemy, ui::kCursorAttack, ui::kCursorAttackBlocked);
}

TEST("ui: cursor tech on the ground mode") {
    check_ground_mode(HoverMode::TechOnGround, ui::kCursorAttack, ui::kCursorAttackBlocked);
}

TEST("ui: cursor mode of the command the next click gives") {
    using ui::ingame::PendingCommand;
    using ui::ingame::SpecialCommand;
    const auto mode = [](PendingCommand p, SpecialCommand s = SpecialCommand::CallRetrieval, bool unit = !kTechOnUnit) {
        return static_cast<int>(ui::ingame::hover_mode(p, s, unit));
    };
    CHECK_EQ(mode(PendingCommand::None), static_cast<int>(HoverMode::Normal));
    CHECK_EQ(mode(PendingCommand::Move), static_cast<int>(HoverMode::Move));
    CHECK_EQ(mode(PendingCommand::Attack), static_cast<int>(HoverMode::Attack));
    CHECK_EQ(mode(PendingCommand::Guard), static_cast<int>(HoverMode::Guard));
    CHECK_EQ(mode(PendingCommand::Waypoints), static_cast<int>(HoverMode::Waypoints));
    CHECK_EQ(mode(PendingCommand::Tech), static_cast<int>(HoverMode::TechOnGround));
    CHECK_EQ(mode(PendingCommand::Tech, SpecialCommand::CallRetrieval, kTechOnUnit),
             static_cast<int>(HoverMode::TechOnUnit));
    const std::pair<SpecialCommand, HoverMode> specials[] = {
        {SpecialCommand::Heal, HoverMode::Heal},
        {SpecialCommand::Repair, HoverMode::Repair},
        {SpecialCommand::ControlMind, HoverMode::ControlMind},
        {SpecialCommand::LayMines, HoverMode::LayMines},
        {SpecialCommand::Medevac, HoverMode::Medevac},
        {SpecialCommand::Airstrike, HoverMode::Airstrike},
        {SpecialCommand::MicroRocket, HoverMode::MicroRocket},
        {SpecialCommand::Artillery, HoverMode::Artillery},
    };
    for (const auto& [command, expected] : specials)
        CHECK_EQ(mode(PendingCommand::Special, command), static_cast<int>(expected));
}
