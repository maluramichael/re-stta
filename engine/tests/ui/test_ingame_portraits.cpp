// Tests der Ergänzung w7-hud-ton an ui/ingame/hud.h: Sprechkopf mit Gesicht und Beschriftung, Gesicht und Rangsymbol je
// Platz der Leiste, großes Gesicht in UnitInfo, Kinobalken, Debug-Befehl hud; mit RESTTA_DATA die Symbole aller 13
// Sprechköpfe von C1M1A und die Exe-Konstanten. Belege in ui/ingame/hud.h und hud_table.h.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/preset_table.h"
#include "game/units/unit.h"
#include "game_data/locale.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "mission/scripts/c1m1a.h"
#include "ui/canvas.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

// Erfundene Rahmen wie hud.b2d (nur, was build verlangt) und ein Platzknopf 32 x 32 bei (54, 12).
constexpr std::string_view kHudB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "B0=\"bg\" 1 0 32 0 185 138 0 0 0.0 0.0 0.5 0.5\r\n"
    "PB0=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "PB1=\"slot_2\" \"my_button\" 0 97 12 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "B0=\"bg\" 1 0 0 76 89 256 0 0 0.0 0.0 0.5 1.0\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n"
    "[F5]\r\nD=\"white32\" 32 32\r\nB0=\"w\" 1 0 0 0 32 32 0 0 0.0 0.0 1.0 1.0\r\n";

// TalkingHeadPanel 264 x 78 mit Box 1 (Gesicht) bei (189, 7) und Box 2 (Beschriftung) bei (10, 60, 170 x 12).
constexpr std::string_view kHeadB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\"..\\Hud\\a.ppm\"\r\nUId=2\r\n"
    "[F0]\r\nD=\"TalkingHeadPanel\" 264 78\r\n"
    "B0=\"panel\" 2 0 0 0 264 78 0 0 0.0 0.0 0.5 0.3\r\n"
    "B1=\"face\" -1 1 189 7 64 64 0 0 0.0 0.0 0.0 0.0\r\n"
    "B2=\"text\" -1 2 10 60 170 12 0 0 0.0 0.0 0.0 0.0\r\n";

// common.b2d: TalkingHeadIcons mit Kopf 14 (60 x 62), RankIcons 0 bis 8 (je 9 x 7).
std::string common_b2d() {
    std::string s =
        "; Blue Tongue 2D file\r\n"
        "[T0]\r\nF=\".\\icons.ppm\"\r\nUId=3\r\n"
        "[F0]\r\nD=\"TalkingHeadIcons\" 256 256\r\n"
        "B0=\"h14\" 3 14 0 0 60 62 0 0 0.5 0.0 0.25 0.25\r\n"
        "[F1]\r\nD=\"RankIcons\" 128 16\r\n";
    for (int r = 0; r < 9; ++r)
        s += "B" + std::to_string(r) + "=\"r\" 3 " + std::to_string(r) + " " + std::to_string(r * 10) +
             " 0 9 7 0 0 0." + std::to_string(r) + " 0.9 0.05 0.05\r\n";
    return s;
}

// Texturkennung je Pfad (fortlaufend), damit Gesichter und Symbole unterscheidbar sind.
struct Textures {
    std::map<std::string, ui::TextureId> ids;
    ui::TextureLookup lookup() {
        return [this](std::string_view p) {
            auto it = ids.find(std::string(p));
            if (it != ids.end()) return it->second;
            const ui::TextureId id = static_cast<ui::TextureId>(ids.size() + 10);
            ids.emplace(std::string(p), id);
            return id;
        };
    }
    ui::TextureId of(std::string_view p) const {
        auto it = ids.find(std::string(p));
        return it == ids.end() ? ui::kNoTexture : it->second;
    }
};

struct Recorded {
    std::string text;
    float x = 0, y = 0;
    ui::TextStyle style;
};
class RecordingText final : public ui::TextRenderer {
public:
    mutable std::vector<Recorded> drawn;
    int width(ui::FontId, std::string_view t) const override { return static_cast<int>(t.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view t, float) const override { return {t}; }
    float draw(ui::Canvas&, std::string_view t, float x, float y, const ui::TextStyle& s) const override {
        drawn.push_back({std::string(t), x, y, s});
        return static_cast<float>(t.size()) * 6;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

struct Fixture {
    Textures tex;
    assets::B2dDocument hud_doc, head_doc, common_doc;
    ingame::Hud hud;
    units::UnitList list;
    mission::MissionStatus status;
    units::UnitId a = 0, b = 0;

    explicit Fixture(bool with_common = true) {
        auto d = assets::parse_b2d(kHudB2d);
        REQUIRE(d.ok());
        hud_doc = d.take();
        hud_doc.path = "hud/hud.b2d";
        auto h = assets::parse_b2d(kHeadB2d);
        REQUIRE(h.ok());
        head_doc = h.take();
        head_doc.path = "Common/TalkingHead.b2d";
        const std::string c = common_b2d();
        auto cd = assets::parse_b2d(c);
        REQUIRE(cd.ok());
        common_doc = cd.take();
        common_doc.path = "common/common.b2d";
        REQUIRE(hud.build({hud_doc, &head_doc, with_common ? &common_doc : nullptr}, tex.lookup(), 640, 480));
        units::Unit u;
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam;
        u.platoon_slot = 0;
        u.label = "a";
        a = list.add(u);
        u.platoon_slot = 1;
        u.label = "b";
        b = list.add(u);
        hud.set_locale([](int line) { return line == 908 ? std::string("Sprecher") : std::string(); });
    }
};

std::vector<ui::DrawCall> quads_with(const ui::RecordingCanvas& c, ui::TextureId t) {
    std::vector<ui::DrawCall> r;
    for (const ui::DrawCall& q : c.quads())
        if (q.texture == t) r.push_back(q);
    return r;
}

}  // namespace

TEST("ui: ingame Sprechkopf zeichnet Gesicht und Beschriftung nur während eines Dialogs") {
    Fixture f;
    std::optional<ingame::Hud::TalkingHeadView> view;
    f.hud.set_talking_head_source([&] { return view; });
    const ui::TextureId icons = f.tex.of("common/icons.ppm");
    REQUIRE(icons != ui::kNoTexture);

    // Kein Dialog: weder Rahmen noch Gesicht noch Text.
    f.hud.update(f.list, f.status);
    ui::RecordingCanvas c0;
    const RecordingText t0;
    f.hud.draw(c0, t0);
    CHECK(quads_with(c0, icons).empty());
    CHECK(t0.drawn.empty());

    // Dialog: Kopf 14, Zeile 908, halb eingeblendet.
    view = ingame::Hud::TalkingHeadView{14, 908, 0.5f};
    f.status.dialogue = "C1M1A_Dialogue_SS1";
    f.status.dialogue_number = 1;
    f.hud.update(f.list, f.status);
    ui::RecordingCanvas c1;
    RecordingText t1;
    f.hud.draw(c1, t1);
    const float x = 640.0f - 264.0f, y = 0.0f;  // ohne Kinobalken (0x52ca80)
    const auto faces = quads_with(c1, icons);
    REQUIRE(faces.size() == 1);
    CHECK(faces[0].dst == ui::RectF::xywh(x + 189.0f, y + 7.0f, 60.0f, 62.0f));  // Box 1, Größe des Symbols
    CHECK_EQ(faces[0].colour, 0x7fffffffu);                                      // (int)(0.5 · 255) = 127
    REQUIRE(t1.drawn.size() == 1);
    CHECK_EQ(t1.drawn[0].text, std::string("Sprecher"));
    CHECK_NEAR(t1.drawn[0].x, x + 180.0f, 1e-4);  // rechte Kante von Box 2
    CHECK_NEAR(t1.drawn[0].y, y + 60.0f, 1e-4);
    CHECK(t1.drawn[0].style.align == ui::TextAlign::Right);
    CHECK(t1.drawn[0].style.font == ui::FontId::TextBlocks);
    CHECK(t1.drawn[0].style.shadow);
    CHECK_EQ(t1.drawn[0].style.colour, 0x7fcfe1ffu);
    // Rahmen TalkingHeadPanel rechtsbündig.
    const ui::TextureId panel = f.tex.of("Hud/a.ppm");
    const auto panels = quads_with(c1, panel);
    CHECK(std::any_of(panels.begin(), panels.end(),
                      [&](const ui::DrawCall& q) { return q.dst == ui::RectF::xywh(x, y, 264.0f, 78.0f); }));

    // Ende: Quelle leer, nichts mehr.
    view.reset();
    f.status.dialogue.clear();
    f.status.dialogue_number = -1;
    f.hud.update(f.list, f.status);
    ui::RecordingCanvas c2;
    const RecordingText t2;
    f.hud.draw(c2, t2);
    CHECK(quads_with(c2, icons).empty());
    CHECK(quads_with(c2, panel).empty());
    CHECK(t2.drawn.empty());
}

TEST("ui: ingame Sprechkopf ohne Ton blendet aus dem STTH_DEF in 0,25 s ein und aus") {
    Fixture f;
    f.status.dialogue = "C1M1A_Dialogue_SS2";
    f.status.dialogue_number = 2;
    f.status.dialogue_def = mission::DialogueDef{14, 0x42, 908, -1, -1, 0};
    std::vector<float> alpha;
    for (int i = 0; i < 10; ++i) {
        f.hud.update(f.list, f.status);
        alpha.push_back(f.hud.talking_head().alpha);
    }
    CHECK_EQ(f.hud.talking_head().head, 14);
    CHECK_EQ(f.hud.talking_head().caption_line, 908);
    CHECK_NEAR(alpha[0], 1.0f / 7.5f, 1e-5);
    for (size_t i = 1; i < alpha.size(); ++i) CHECK(alpha[i] >= alpha[i - 1]);
    CHECK_NEAR(alpha[7], 1.0f, 1e-6);  // 0,25 s sind 7,5 Takte: im achten voll
    f.status.dialogue.clear();
    f.status.dialogue_number = -1;
    int ticks = 0;
    while (f.hud.talking_head().alpha > 0.0f && ticks < 20) {
        f.hud.update(f.list, f.status);
        ++ticks;
    }
    CHECK_EQ(ticks, 8);
    CHECK_EQ(f.hud.talking_head().head, -1);
}

TEST("ui: ingame Leiste zeichnet Gesicht und Rang je Platz") {
    Fixture f;
    f.hud.set_slot_portraits([&](const units::Unit& u) {
        return u.label == "a" ? ingame::Hud::SlotPortrait{2, 3} : ingame::Hud::SlotPortrait{15, 8};
    });
    f.list.select(f.a);
    f.hud.update(f.list, f.status);
    ui::RecordingCanvas c;
    const RecordingText t;
    f.hud.draw(c, t);
    const auto faces = units::face_table();
    const ui::TextureId face_a = f.tex.of(faces[2].icon);
    const ui::TextureId face_b = f.tex.of(faces[15].icon);
    REQUIRE(face_a != ui::kNoTexture);
    REQUIRE(face_b != ui::kNoTexture);
    // StrikeTeam rechts unten: (640 - 321, 480 - 138) = (319, 342); slot_1 bei (54, 12), slot_2 bei (97, 12).
    const ui::RectF s1 = ui::RectF::xywh(319 + 54, 342 + 12, 32, 32);
    const ui::RectF s2 = ui::RectF::xywh(319 + 97, 342 + 12, 32, 32);
    const auto qa = quads_with(c, face_a);
    CHECK(std::any_of(qa.begin(), qa.end(), [&](const ui::DrawCall& q) { return q.dst == s1; }));
    const auto qb = quads_with(c, face_b);
    CHECK(std::any_of(qb.begin(), qb.end(), [&](const ui::DrawCall& q) { return q.dst == s2; }));
    // Rangsymbole 3 und 8 rechts oben mit 2 px Rand (slot_icons_submit_4abdb0), Ausschnitt der Box im Symbolrahmen.
    const ui::TextureId icons = f.tex.of("common/icons.ppm");
    const auto ranks = quads_with(c, icons);
    CHECK(std::any_of(ranks.begin(), ranks.end(), [&](const ui::DrawCall& q) {
        return q.dst == ui::RectF::xywh(s1.x1 - 9 - 2, s1.y0 + 2, 9, 7) && std::fabs(q.uv.x0 - 0.3f) < 1e-6f;
    }));
    CHECK(std::any_of(ranks.begin(), ranks.end(), [&](const ui::DrawCall& q) {
        return q.dst == ui::RectF::xywh(s2.x1 - 9 - 2, s2.y0 + 2, 9, 7) && std::fabs(q.uv.x0 - 0.8f) < 1e-6f;
    }));
    // UnitInfo (0, 0): großes Gesicht der aktuellen Einheit (a) bei (41, 56), 64 x 64.
    CHECK(std::any_of(qa.begin(), qa.end(),
                      [&](const ui::DrawCall& q) { return q.dst == ui::RectF::xywh(41, 56, 64, 64); }));
    // Debug-Zeilen
    const std::vector<std::string> lines = f.hud.debug_lines();
    CHECK(std::find(lines.begin(), lines.end(),
                    std::string("leiste: platz 1 einheit 1 gesicht 2 bild rang 3 symbol")) != lines.end());
    CHECK(std::find(lines.begin(), lines.end(),
                    std::string("leiste: platz 2 einheit 2 gesicht 15 bild rang 8 symbol")) != lines.end());
    CHECK(std::find(lines.begin(), lines.end(), std::string("einheiteninfo_gesicht: 2 bild")) != lines.end());
}

TEST("ui: ingame Leiste ohne Quelle und ohne common.b2d bleibt ohne Gesicht und Rang") {
    Fixture f(false);
    f.hud.set_slot_portraits([](const units::Unit&) { return ingame::Hud::SlotPortrait{-1, 4}; });
    f.hud.update(f.list, f.status);
    const std::vector<std::string> lines = f.hud.debug_lines();
    CHECK(std::find(lines.begin(), lines.end(),
                    std::string("leiste: platz 1 einheit 1 gesicht -1 ohne_bild rang 4 ohne_symbol")) != lines.end());
}

TEST("ui: ingame Kinobalken laufen in 0,5 s ein und aus und schieben den Sprechkopf") {
    Fixture f;
    f.hud.set_letterbox(true);
    for (int i = 0; i < 14; ++i) f.hud.update(f.list, f.status);
    CHECK(f.hud.letterbox() < 1.0f);
    f.hud.update(f.list, f.status);
    CHECK_NEAR(f.hud.letterbox(), 1.0f, 1e-6);
    std::optional<ingame::Hud::TalkingHeadView> view = ingame::Hud::TalkingHeadView{14, 908, 1.0f};
    f.hud.set_talking_head_source([&] { return view; });
    f.hud.update(f.list, f.status);
    ui::RecordingCanvas c;
    RecordingText t;
    f.hud.draw(c, t);
    // Seit der Integration von Welle 7 volle Farbflächen ohne Textur (Box White32 deckt im Lauf nicht).
    const auto bars = quads_with(c, ui::kNoTexture);
    CHECK(std::any_of(bars.begin(), bars.end(), [&](const ui::DrawCall& q) {
        return q.dst == ui::RectF{0, 0, 640, 64} && q.colour == 0xff000000u;
    }));
    CHECK(std::any_of(bars.begin(), bars.end(), [&](const ui::DrawCall& q) {
        return q.dst == ui::RectF{0, 480 - 64, 640, 480} && q.colour == 0xff000000u;
    }));
    REQUIRE(t.drawn.size() == 1);
    CHECK_NEAR(t.drawn[0].y, 64.0f + 60.0f, 1e-4);  // Sprechkopf unter dem oberen Balken (vermutet)
    f.hud.set_letterbox(false);
    for (int i = 0; i < 15; ++i) f.hud.update(f.list, f.status);
    CHECK_NEAR(f.hud.letterbox(), 0.0f, 1e-6);
}

TEST("ui: ingame Kinobalken: a locked view shows only bars and talking head, the HUD returns with the release") {
    Fixture f;
    f.list.select(f.a);
    f.hud.set_locale([](int line) { return line == 611 ? std::string("Ziel") : std::string("Sprecher"); });
    f.status.objective_line = 611;
    std::optional<ingame::Hud::TalkingHeadView> view;
    f.hud.set_talking_head_source([&] { return view; });
    for (int i = 0; i < 40; ++i) f.hud.update(f.list, f.status);
    const auto draw = [&](RecordingText& text) {
        ui::RecordingCanvas c;
        f.hud.draw(c, text);
        return c.quads();
    };
    RecordingText free_text;
    const size_t free_quads = draw(free_text).size();
    CHECK(free_quads > 2);
    REQUIRE(free_text.drawn.size() == 1);
    CHECK_EQ(free_text.drawn[0].text, std::string("Ziel"));

    // Locked: gone at once, before the bars have moved in (set_input_locked_52cfe0 sends 0x714).
    f.hud.set_letterbox(true);
    RecordingText locked_text;
    CHECK(draw(locked_text).empty());
    CHECK(locked_text.drawn.empty());
    f.hud.update(f.list, f.status);
    CHECK_EQ(draw(locked_text).size(), size_t{2});  // the two bars
    CHECK(locked_text.drawn.empty());

    // The talking head stays (widget_draw_530ae0 does not know the lock).
    view = ingame::Hud::TalkingHeadView{14, 908, 1.0f};
    f.hud.update(f.list, f.status);
    CHECK_EQ(draw(locked_text).size(), size_t{4});  // bars, panel, face
    REQUIRE(locked_text.drawn.size() == 1);
    CHECK_EQ(locked_text.drawn[0].text, std::string("Sprecher"));

    // Released: back at once, the bars still move out.
    view.reset();
    f.hud.set_letterbox(false);
    f.hud.update(f.list, f.status);
    CHECK(f.hud.letterbox() > 0.0f);
    RecordingText back_text;
    CHECK_EQ(draw(back_text).size(), free_quads + 2);
    REQUIRE(back_text.drawn.size() == 1);
    CHECK_EQ(back_text.drawn[0].text, std::string("Ziel"));
}

TEST("ui: ingame Sprechköpfe von C1M1A mit Gesicht und Beschriftung (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto common = assets::load_b2d(fs, ingame::kCommonB2dPath);
    REQUIRE(common.ok());
    const assets::B2dFrame* heads = common->find_frame(ingame::kTalkingHeadIconsFrame);
    const assets::B2dFrame* ranks = common->find_frame(ingame::kRankIconsFrame);
    REQUIRE(heads != nullptr);
    REQUIRE(ranks != nullptr);
    auto has_id = [](const assets::B2dFrame& f, int id) {
        return std::any_of(f.bitmaps.begin(), f.bitmaps.end(), [&](const assets::B2dBitmap& b) { return b.id == id; });
    };
    for (int r = 0; r < ingame::kRankIconCount; ++r) CHECK(has_id(*ranks, r));
    auto panel = assets::load_b2d(fs, ingame::kTalkingHeadB2dPath);
    REQUIRE(panel.ok());
    const assets::B2dFrame* p = panel->find_frame(ingame::kTalkingHeadFrame);
    REQUIRE(p != nullptr);
    CHECK(has_id(*p, ingame::kTalkingHeadFaceBox));
    CHECK(has_id(*p, ingame::kTalkingHeadCaptionBox));
    auto locale = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(locale.ok());
    const auto dialogues = mission::scripts::c1m1a_dialogues();
    CHECK_EQ(static_cast<int>(dialogues.size()), 13);
    for (const auto& d : dialogues) {
        CHECK(d.def.head >= 0 && d.def.head < ingame::kTalkingHeadIconCount);
        CHECK(has_id(*heads, d.def.head));
        CHECK(!locale->line(d.def.text_line).empty());
    }
    // Mit den Dateien gebaut: das Symbol des Kopfs hat eine Textur, die Beschriftung kommt aus der Locale.
    auto hud_doc = assets::load_b2d(fs, ingame::kHudB2dPath);
    REQUIRE(hud_doc.ok());
    Textures tex;
    ingame::Hud hud;
    REQUIRE(hud.build({*hud_doc, &*panel, &*common}, tex.lookup(), 1040, 827));
    const game_data::LocaleTable& loc = *locale;
    hud.set_locale([&loc](int line) { return std::string(loc.line(line)); });
    const units::UnitList list;
    mission::MissionStatus st;
    for (const auto& d : dialogues) {
        st.dialogue_number = d.number;
        st.dialogue_def = d.def;
        hud.update(list, st);
        ui::RecordingCanvas c;
        RecordingText t;
        hud.draw(c, t);
        REQUIRE(t.drawn.size() == 1);
        CHECK_EQ(t.drawn[0].text, std::string(loc.line(d.def.text_line)));
        const std::vector<std::string> lines = hud.debug_lines();
        CHECK(std::find(lines.begin(), lines.end(), "sprechkopf_gesicht: " + std::to_string(d.def.head) + " bild") !=
              lines.end());
    }
}

TEST("ui: ingame Symbole und Sprechkopf gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    CHECK_EQ(exe.cstring(0x56665c), std::string(ingame::kCommonB2dPath));
    CHECK_EQ(exe.cstring(0x56d43c), std::string(ingame::kRankIconsFrame));
    CHECK_EQ(exe.cstring(0x56d40c), std::string(ingame::kTalkingHeadIconsFrame));
    // table_entry_4aeb50 (lea ecx,[eax+eax*2+0x282] ... +0xd6) und table_entry_4aec60 (0x2d3, 0xf1): Start der Gruppen.
    CHECK_EQ(exe.u32(0x4aeb57), 0x282u);
    CHECK_EQ(exe.u32(0x4aec67), 0x2d3u);
    // icon_tables_load_4ae7e0: Gruppen RankIcons 9 ab 0, TalkingHeadIcons 27 ab 0 -> Einträge 214 und 241.
    CHECK_EQ((16 * 0x282 + 4 * 0xd6) / 0x34, 214);
    CHECK_EQ((16 * 0x2d3 + 4 * 0xf1) / 0x34, 214 + 9 + 8 + 10);
    // Ausblenden 0,25 s (fn_530700: mov [esi+0x40], 0x3e800000), Kinobalken 64 (0x55c6a0), Farbe der Beschriftung.
    CHECK_NEAR(exe.f32(0x55c6a0), 64.0f, 0.0);
    CHECK_NEAR(exe.f32(0x55c358), ingame::kRankIconMargin, 0.0);
    // Lebensring (draw_rotated_quad_flat_4aca20, slot_fade_quad_4ac960): Mitte, Winkel, Farbe; Rahmen UnitTypeIcons.
    CHECK_NEAR(exe.f32(0x55c81c), ingame::kHealthRingX, 0.0);
    CHECK_NEAR(exe.f32(0x55c4e0), ingame::kHealthRingY, 0.0);
    CHECK_NEAR(exe.f32(0x55c608), 2.4f, 0.0);
    CHECK_NEAR(exe.f32(0x55c824), 111.0f, 0.0);
    CHECK_NEAR(exe.f32(0x55c820), 114.0f, 0.0);
    CHECK_NEAR(exe.f32(0x55c828), 58.0f, 0.0);
    CHECK_EQ(exe.cstring(0x56d448), std::string(ingame::kUnitTypeIconsFrame));
}

TEST("ui: ingame Lebensring: Winkel und Farbe aus dem Anteil des Lebens") {
    // Volles Leben: kein Winkel, Rot ftol(111 + 114) = 225, Grün und Blau 0.
    const ingame::HealthRing full = ingame::health_ring(140.5f, 140.5f);
    CHECK_NEAR(full.angle, 0.0, 1e-6);
    CHECK_EQ(full.colour, 0xffe10000u);
    // Halbes Leben: (1 - 0,5) · 2,4 = 1,2; Rot ftol(55,5 + 114) = 169, Grün und Blau ftol(29) = 29.
    const ingame::HealthRing half = ingame::health_ring(50.0f, 100.0f);
    CHECK_NEAR(half.angle, 1.2, 1e-6);
    CHECK_EQ(half.colour, 0xffa91d1du);
    // Mehr als der Höchstwert zählt als voll, tot als leer: Winkel 2,4, Rot 114, Grün und Blau 58.
    CHECK_EQ(ingame::health_ring(200.0f, 100.0f).colour, 0xffe10000u);
    const ingame::HealthRing dead = ingame::health_ring(0.0f, 100.0f);
    CHECK_NEAR(dead.angle, 2.4, 1e-6);
    CHECK_EQ(dead.colour, 0xff723a3au);
}

}  // namespace restta
