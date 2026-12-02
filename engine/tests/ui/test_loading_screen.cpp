// Tests für ui/loading_screen.h: Balken je Fortschritt (RecordingCanvas), Stil, Texte, Übernahme aus
// game::TransitionState; Rahmenliste 0x58cec0 gegen die Exe; mit RESTTA_DATA der echte Rahmen aus Interface.b2d. Die
// B2D hier ist erfunden (nur die Rahmennamen aus der Exe-Tabelle, keine Zeilen aus Spieldateien).
#include "../exe_image.h"
#include "../test.h"

#include "core/files.h"
#include "game/transition.h"
#include "ui/frame_widget.h"
#include "ui/loading_screen.h"
#include "ui/screen_manager.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using ui::RectF;

namespace {

constexpr std::string_view kB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\n"
    "F=\".\\textures\\lade.ppm\"\r\n"
    "UId=3\r\n"
    "[F0]\r\n"
    "D=\"load_1\" 640 480\r\n"
    "B0=\"bild\" 3 0 100 50 128 64 0 0 0.000000 0.000000 0.500000 0.250000\r\n"
    "B1=\"platz\" -1 3 40 400 200 4 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "B2=\"name\" -1 2 300 380 100 10 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "B3=\"zeile\" -1 1 200 300 120 9 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "[F1]\r\n"
    "D=\"LoadingDead\" 640 480\r\n"
    "B0=\"tot\" 3 0 0 0 64 64 0 0 0.500000 0.000000 0.250000 0.250000\r\n"
    "B1=\"zeile\" -1 1 10 10 100 8 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "[F2]\r\n"
    "D=\"LoadingMissionFailed\" 640 480\r\n"
    "B0=\"weg\" 3 0 0 0 32 32 0 0 0.750000 0.000000 0.125000 0.125000\r\n"
    "[F3]\r\n"
    "D=\"load_bar\" 200 5\r\n"
    "B0=\"balken\" 3 0 0 0 200 5 0 0 0.250000 0.500000 0.500000 0.062500\r\n";

constexpr ui::TextureId kTex = 21;

ui::TextureLookup lookup() {
    return [](std::string_view path) -> ui::TextureId {
        return path == "Interface/textures/lade.ppm" ? kTex : ui::kNoTexture;
    };
}

// Schrift-Attrappe: zeichnet nichts, merkt sich die Aufrufe.
class FakeText final : public ui::TextRenderer {
public:
    struct Call {
        std::string text;
        float x, y;
        ui::TextStyle style;
    };
    mutable std::vector<Call> calls;

    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 8; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle& style) const override {
        calls.push_back({std::string(text), x, y, style});
        return static_cast<float>(text.size()) * 8.0f;
    }
    float draw_block(ui::Canvas&, std::string_view, const RectF&, const ui::TextStyle&) const override { return 0; }
};

struct Rig {
    std::string dir = test::temp_dir("ui_loading");
    files::FileSystem fs{dir};
    FakeText text;  // lebt länger als die Verwaltung und damit der Bildschirm
    ui::ScreenManager m{fs, lookup()};
    ui::LoadingScreen* screen = nullptr;

    explicit Rig(bool with_text = false) {
        REQUIRE(fs.write_text("Interface/Interface.b2d", kB2d));
        screen = &static_cast<ui::LoadingScreen&>(
            m.set_root(std::make_unique<ui::LoadingScreen>(with_text ? &text : nullptr)));
    }
    std::vector<ui::DrawCall> quads() const {
        ui::RecordingCanvas c;
        screen->draw(c);
        return c.quads();
    }
};

const ui::DrawCall* bar_quad(const std::vector<ui::DrawCall>& q) {
    // Der Balken ist das einzige Viereck mit Ursprung (40, 400).
    for (const ui::DrawCall& d : q)
        if (d.dst.x0 == 40.0f && d.dst.y0 == 400.0f) return &d;
    return nullptr;
}

}  // namespace

TEST("ui: Ladebildschirm baut die vier Rahmen aus 0x58cec0") {
    Rig r;
    CHECK_EQ(r.screen->kind(), 0x3b);
    for (int i = 0; i < ui::kLoadingFrameCount; ++i) {
        const ui::FrameWidget* f = r.screen->frame(i);
        REQUIRE(f);
        CHECK(!f->visible());
        CHECK(f->children().empty());  // keine Knöpfe
    }
    CHECK(r.screen->frame(4) == nullptr);
    CHECK(r.screen->frame(-1) == nullptr);
}

TEST("ui: Ladebildschirm zeichnet den Balken je Fortschritt") {
    Rig r;
    // Fortschritt 0: schwarz, Hintergrund, Balken der Breite 0 (das Original zeichnet ihn auch dann).
    auto q = r.quads();
    REQUIRE(q.size() == 3u);
    CHECK_EQ(q[0].texture, ui::kNoTexture);
    CHECK(q[0].dst == RectF::xywh(0, 0, 640, 480));
    CHECK_EQ(q[0].colour, 0xff000000u);
    CHECK_EQ(q[1].texture, kTex);
    CHECK(q[1].dst == RectF::xywh(100, 50, 128, 64));
    CHECK(q[2].dst == RectF::xywh(40, 400, 0, 5));

    for (const float p : {0.25f, 0.5f, 1.0f}) {
        r.screen->set_progress(p);
        q = r.quads();
        const ui::DrawCall* bar = bar_quad(q);
        REQUIRE(bar);
        CHECK(bar == &q.back());  // nach dem Hintergrund
        CHECK_EQ(bar->texture, kTex);
        CHECK_EQ(bar->colour, 0xffffffffu);
        // Breite und UV-Breite mal Fortschritt (0x53abe0, abgeschnitten), Höhe aus load_bar.
        CHECK(bar->dst == RectF::xywh(40, 400, 200.0f * p, 5));
        CHECK(bar->uv == (RectF{0.25f, 0.5f, 0.25f + 0.5f * p, 0.5625f}));
    }
}

TEST("ui: Ladebildschirm Fortschritt aus Zählern und geklemmt") {
    ui::LoadingScreen s;
    s.set_progress(int64_t{3}, int64_t{4});
    CHECK_EQ(s.progress(), 0.75f);
    s.set_progress(int64_t{5}, int64_t{0});  // +0x228 == 0: 0
    CHECK_EQ(s.progress(), 0.0f);
    s.set_progress(int64_t{5}, int64_t{4});
    CHECK_EQ(s.progress(), 1.0f);
    s.set_progress(int64_t{-1}, int64_t{4});
    CHECK_EQ(s.progress(), 0.0f);
    s.set_progress(2.0f);
    CHECK_EQ(s.progress(), 1.0f);
    s.set_progress(-0.5f);
    CHECK_EQ(s.progress(), 0.0f);
}

TEST("ui: Ladebildschirm Stil wählt den Hintergrund") {
    Rig r;
    r.screen->set_progress(0.5f);
    r.screen->set_style(1);
    CHECK(r.screen->style() == ui::LoadingStyle::Dead);
    auto q = r.quads();
    // LoadingDead hat keine Box 3: kein Balken.
    REQUIRE(q.size() == 2u);
    CHECK(q[1].uv == (RectF{0.5f, 0.0f, 0.75f, 0.25f}));
    CHECK(bar_quad(q) == nullptr);
    r.screen->set_style(2);
    q = r.quads();
    REQUIRE(q.size() == 2u);
    CHECK(q[1].dst == RectF::xywh(0, 0, 32, 32));
    r.screen->set_style(7);  // außerhalb: Normal
    CHECK(r.screen->style() == ui::LoadingStyle::Normal);
    r.screen->set_style(-1);
    CHECK(r.screen->style() == ui::LoadingStyle::Normal);
    CHECK(bar_quad(r.quads()) != nullptr);
}

TEST("ui: Ladebildschirm Texte mittig an Box 1, zweiter Text nie") {
    Rig r(true);
    r.screen->set_texts("eins", "zwei", 0xff102030u);
    (void)r.quads();
    // ORIGINAL: Box 2 wird im Rahmen load_bar gesucht, der zweite Text erscheint nicht.
    REQUIRE(r.text.calls.size() == 1u);
    const FakeText::Call& c = r.text.calls[0];
    CHECK_EQ(c.text, std::string("eins"));
    CHECK_EQ(c.x, 260.0f);  // 200 + 120 * 0.5
    CHECK_EQ(c.y, 300.0f);
    CHECK(c.style.font == ui::FontId::TextBlocks);
    CHECK(c.style.align == ui::TextAlign::Center);
    CHECK(c.style.shadow);
    CHECK_EQ(c.style.colour, 0xff102030u);
    // Ohne Schrift keine Texte, aber Bilder.
    Rig plain;
    plain.screen->set_texts("eins", "zwei", 0xffffffffu);
    CHECK_EQ(plain.quads().size(), 3u);
}

TEST("ui: Ladebildschirm übernimmt den Zustand des Übergangs") {
    Rig r(true);
    game::TransitionState s;
    s.style = 0;
    s.text1 = "lade";
    s.text2 = "karte";
    s.text_arg = -1;  // 0x52c400 schickt bei Nachricht 1 Text "" mit b = -1
    s.flag_a = 8;
    s.flag_b = 2;
    r.screen->apply(s);
    CHECK_EQ(r.screen->progress(), 0.25f);
    CHECK_EQ(r.screen->text1(), std::string("lade"));
    CHECK_EQ(r.screen->text2(), std::string("karte"));
    const auto q = r.quads();
    const ui::DrawCall* bar = bar_quad(q);
    REQUIRE(bar);
    CHECK_EQ(bar->dst.width(), 50.0f);
    REQUIRE(r.text.calls.size() == 1u);
    CHECK_EQ(r.text.calls[0].style.colour, 0xffffffffu);
    s.style = 2;
    r.screen->apply(s);
    CHECK(r.screen->style() == ui::LoadingStyle::MissionFailed);
}

TEST("ui: Ladebildschirm ohne B2D zeichnet nur schwarz") {
    const std::string dir = test::temp_dir("ui_loading_leer");
    files::FileSystem fs(dir);
    ui::ScreenManager m(fs, lookup());
    auto& s = static_cast<ui::LoadingScreen&>(m.set_root(std::make_unique<ui::LoadingScreen>()));
    CHECK(s.frame(0) == nullptr);
    ui::RecordingCanvas c;
    s.draw(c);
    REQUIRE(c.quads().size() == 1u);
    CHECK_EQ(c.quads()[0].colour, 0xff000000u);
}

// ---------------------------------------------------------------- mit Spieldateien

TEST("ui: Rahmenliste des Ladebildschirms gleich der Exe (0x58cec0)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    constexpr uint32_t kTable = 0x58cec0;
    for (int i = 0; i < ui::kLoadingFrameCount; ++i) {
        const uint32_t at = kTable + 12u * static_cast<uint32_t>(i);
        CHECK_EQ(exe.cstring(exe.u32(at)), std::string(ui::kLoadingFrames[static_cast<size_t>(i)]));
        CHECK_EQ(exe.u32(at + 4), 0u);
        CHECK_EQ(exe.u32(at + 8), 0u);
    }
    // Pfad der B2D (0x58caf4) und Maßstab 1/640, 1/480 (0x55c6f0, 0x55c968).
    CHECK_EQ(exe.cstring(0x58caf4), std::string(ui::kLoadingB2dPath));
    CHECK_EQ(exe.f32(0x55c6f0), 1.0f / 640.0f);
    CHECK_EQ(exe.f32(0x55c968), 1.0f / 480.0f);
}

TEST("ui: Ladebildschirm mit Interface.b2d") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    ui::ScreenManager m(fs, [](std::string_view p) { return static_cast<ui::TextureId>(p.size() + 1); });
    auto& s = static_cast<ui::LoadingScreen&>(m.set_root(std::make_unique<ui::LoadingScreen>()));
    for (int i = 0; i < ui::kLoadingFrameCount; ++i) CHECK(s.frame(i) != nullptr);
    const ui::FrameWidget* bg = s.frame(0);
    const ui::FrameWidget* bar = s.frame(ui::kLoadingBarFrame);
    REQUIRE(bg);
    REQUIRE(bar);
    const ui::FrameBox* slot = bg->find_box(ui::kLoadingBarSlotBox);
    const ui::FrameBox* img = bar->find_box(ui::kLoadingBarImageBox);
    REQUIRE(slot);
    REQUIRE(img);
    CHECK(!slot->drawn());
    CHECK(img->drawn());
    CHECK(bg->find_box(ui::kLoadingTextBox) != nullptr);
    CHECK(bar->find_box(ui::kLoadingText2Box) == nullptr);  // darum erscheint Text 2 nie
    // Die beiden anderen Hintergründe haben keinen Platz für den Balken.
    for (int i = 1; i <= 2; ++i) {
        REQUIRE(s.frame(i));
        CHECK(s.frame(i)->find_box(ui::kLoadingBarSlotBox) == nullptr);
    }
    s.set_progress(0.5f);
    ui::RecordingCanvas c;
    s.draw(c);
    const auto q = c.quads();
    REQUIRE(!q.empty());
    const ui::DrawCall& last = q.back();
    CHECK(last.dst == RectF::xywh(slot->rect.x0, slot->rect.y0, img->rect.width() * 0.5f, img->rect.height()));
    CHECK_EQ(last.texture, img->texture);
}
