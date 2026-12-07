// Tests für ui/frame_widget.h und ScreenManager::build_frame: Bildreihenfolge (0x53b030), Boxen ohne Bild, Knöpfe aus
// PB-Zeilen (0x404e50, 0x405230), Namenstabelle (0x4051e0), fehlende Datei oder fehlender Rahmen. Die B2D-Texte hier
// sind erfunden (keine Zeilen aus Spieldateien). Mit RESTTA_DATA: Interface/Interface.b2d, Rahmen SelectOption und
// TrainingSelect mit den Knopfkennungen aus docs/engine/oberflaeche.md 2.6.
#include "../test.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "ui/frame_widget.h"
#include "ui/screen_manager.h"

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using ui::RectF;

namespace {

// Erfundenes Dokument: drei Texturen (UId ungleich Index), ein Rahmen mit sechs Boxen und sechs Knöpfen, ein
// Knopfrahmen mit 100, 102, 101 in dieser Dateireihenfolge.
constexpr std::string_view kB2d =
    "; Blue Tongue 2D file\r\n"
    "[Document]\r\n"
    "User=Test\r\n"
    "[T0]\r\n"
    "F=\".\\tex\\a.ppm\"\r\n"
    "UId=4\r\n"
    "[T1]\r\n"
    "F=\".\\tex\\b.ppm\"\r\n"
    "UId=9\r\n"
    "[T2]\r\n"
    "F=\".\\tex\\c.ppm\"\r\n"
    "UId=5\r\n"
    "[F0]\r\n"
    "D=\"Leiste\" 200 60\r\n"
    "B0=\"hinten\" 4 0 0 0 200 60 0 0 0.000000 0.000000 0.500000 0.250000\r\n"
    "B1=\"markierung\" -1 3 10 20 30 4 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "B2=\"vorn\" 9 7 5 6 20 10 0 0 0.250000 0.500000 0.125000 0.062500\r\n"
    "B3=\"ohne T\" 12 0 1 1 2 2 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "B4=\"doppelt\" 4 7 50 6 20 10 0 0 0.500000 0.500000 0.125000 0.062500\r\n"
    "B5=\"nicht geladen\" 5 0 3 3 4 4 0 0 0.000000 0.000000 0.000000 0.000000\r\n"
    "PB0=\"Eins\" \"knopfbild\" 0 10 10 40 40\r\n"
    "PB1=\"zwei\" \"KNOPFBILD\" 0 60 10 40 40\r\n"
    "PB2=\"Fremd\" \"knopfbild\" 0 110 10 40 40\r\n"
    "PB3=\"Leer\" \" \" 0 160 10 30 30\r\n"
    "PB4=\"Wert\" \"knopfbild\" 1 0 0 5 5\r\n"
    "PB5=\"Drei\" \"fehlt\" 0 0 40 10 10\r\n"
    "[F1]\r\n"
    "D=\"Knopfbild\" 40 120\r\n"
    "B0=\"n\" 9 100 0 0 40 40 0 0 0.000000 0.000000 0.250000 0.250000\r\n"
    "B1=\"h\" 9 102 0 40 40 40 0 0 0.000000 0.250000 0.250000 0.250000\r\n"
    "B2=\"p\" 9 101 0 80 40 40 0 0 0.000000 0.500000 0.250000 0.250000\r\n"
    "[F2]\r\n"
    "D=\"Breit\" 20 20\r\n"
    "B0=\"x\" 4 0 0 0 20 20 0 0 0.000000 0.000000 0.125000 0.125000\r\n"
    "PB0=\"Eins\" \" \" 0 15 15 30 25\r\n";

constexpr ui::TextureId kTexA = 11, kTexB = 12;

// Texturkennung je Spielpfad; c.ppm "lädt nicht" (0). Zählt die Anfragen.
struct Textures {
    std::map<std::string, int> calls;
    ui::TextureLookup lookup() {
        return [this](std::string_view path) -> ui::TextureId {
            ++calls[std::string(path)];
            if (path == "Menu/tex/a.ppm") return kTexA;
            if (path == "Menu/tex/b.ppm") return kTexB;
            return ui::kNoTexture;
        };
    }
};

assets::B2dDocument sample_doc() {
    auto r = assets::parse_b2d(kB2d);
    REQUIRE(r.ok());
    assets::B2dDocument doc = r.take();
    doc.path = "Menu/test.b2d";
    return doc;
}

const ui::NameId kNames[] = {{"eins", 1}, {"Zwei", 2}, {"Drei", 3}, {"Eins", 99}};

ui::FrameSpec leiste_spec() {
    ui::FrameSpec spec;
    spec.b2d_path = "Menu/test.b2d";
    spec.frame = "leiste";
    spec.x = 100;
    spec.y = 50;
    spec.names = kNames;
    spec.id_offset = 0x10;
    return spec;
}

}  // namespace

TEST("ui: name_table_lookup wie 0x4051e0") {
    const ui::NameId names[] = {{"ContinueGame", 0}, {"OP_32COLUP", 0xb9}, {"op_32colup", 1}, {"TR_1", 0x93}};
    CHECK_EQ(ui::name_table_lookup(names, "continuegame"), 0);
    CHECK_EQ(ui::name_table_lookup(names, "OP_32ColUp"), 0xb9);  // erster Treffer gewinnt
    CHECK_EQ(ui::name_table_lookup(names, "TR_1"), 0x93);
    CHECK_EQ(ui::name_table_lookup(names, "TR_"), -1);
    CHECK_EQ(ui::name_table_lookup(names, "TR_10"), -1);
    CHECK_EQ(ui::name_table_lookup({}, "TR_1"), -1);
    // Name 0 beendet die Tabelle wie im Original.
    const ui::NameId cut[] = {{"a", 1}, {std::string_view(), 0}, {"b", 2}};
    CHECK_EQ(ui::name_table_lookup(cut, "b"), -1);
    CHECK_EQ(ui::name_table_lookup(cut, "A"), 1);
    // Nur ASCII ohne Groß-/Kleinschreibung (_strcmpi ohne Locale).
    const ui::NameId umlaut[] = {{"\xc4rger", 5}};
    CHECK_EQ(ui::name_table_lookup(umlaut, "\xe4rger"), -1);
}

TEST("ui: FrameWidget Bilder umgekehrt zur Datei, nur mit Textur") {
    const assets::B2dDocument doc = sample_doc();
    Textures tex;
    ui::UiRoot root;
    ui::FrameSpec spec = leiste_spec();
    spec.buttons = false;
    const ui::FrameRefs refs = ui::build_frame_widget(root.widgets(), doc, spec, tex.lookup());
    REQUIRE(refs);
    CHECK_EQ(refs.width, 200.0f);
    CHECK_EQ(refs.height, 60.0f);
    CHECK(refs.buttons.empty());
    auto* fw = dynamic_cast<ui::FrameWidget*>(refs.root);
    REQUIRE(fw);
    CHECK(fw->children().empty());
    CHECK(fw->rect == RectF::xywh(100, 50, 200, 60));

    // Alle sechs Boxen in Listenreihenfolge (B5 zuerst), auch die ohne Bild.
    REQUIRE(fw->boxes().size() == 6u);
    const std::vector<int> ids = {0, 7, 0, 7, 3, 0};
    for (size_t i = 0; i < ids.size(); ++i) CHECK_EQ(fw->boxes()[i].id, ids[i]);
    CHECK_EQ(fw->boxes()[0].texture, ui::kNoTexture);  // B5: Textur lädt nicht
    CHECK_EQ(fw->boxes()[1].texture, kTexA);           // B4
    CHECK_EQ(fw->boxes()[2].texture, ui::kNoTexture);  // B3: UId ohne [T]
    CHECK_EQ(fw->boxes()[3].texture, kTexB);           // B2
    CHECK_EQ(fw->boxes()[4].texture, ui::kNoTexture);  // B1: UId -1
    CHECK_EQ(fw->boxes()[5].texture, kTexA);           // B0

    // Doppelte Kennung: die letzte der Datei (B4 bei x 50).
    const ui::FrameBox* seven = fw->find_box(7);
    REQUIRE(seven);
    CHECK(seven->rect == RectF::xywh(50, 6, 20, 10));
    const ui::FrameBox* mark = fw->find_box(3);
    REQUIRE(mark);
    CHECK(!mark->drawn());
    CHECK(mark->rect == RectF::xywh(10, 20, 30, 4));
    CHECK(fw->find_box(42) == nullptr);

    // Gezeichnet: B4, B2, B0 (0x53b030), an Ursprung + Box, mit UV u, v, u + du, v + dv.
    ui::RecordingCanvas c;
    root.draw(c);
    const auto q = c.quads();
    REQUIRE(q.size() == 3u);
    CHECK_EQ(q[0].texture, kTexA);
    CHECK(q[0].dst == RectF::xywh(150, 56, 20, 10));
    CHECK(q[0].uv == (RectF{0.5f, 0.5f, 0.625f, 0.5625f}));
    CHECK_EQ(q[0].colour, 0xffffffffu);
    CHECK_EQ(q[1].texture, kTexB);
    CHECK(q[1].dst == RectF::xywh(105, 56, 20, 10));
    CHECK(q[1].uv == (RectF{0.25f, 0.5f, 0.375f, 0.5625f}));
    CHECK_EQ(q[2].texture, kTexA);
    CHECK(q[2].dst == RectF::xywh(100, 50, 200, 60));
    CHECK(q[2].uv == (RectF{0.0f, 0.0f, 0.5f, 0.25f}));
}

TEST("ui: FrameWidget Knöpfe aus PB-Zeilen mit Kennung, Bildern und Lage") {
    const assets::B2dDocument doc = sample_doc();
    Textures tex;
    ui::UiRoot root;
    const ui::FrameRefs refs = ui::build_frame_widget(root.widgets(), doc, leiste_spec(), tex.lookup());
    REQUIRE(refs);
    // PB4 (Wert 1) fehlt: 0x405230 überspringt Einträge mit +8 != 0.
    REQUIRE(refs.buttons.size() == 5u);
    const std::vector<int> ids = {0x11, 0x12, -1, -1, 0x13};  // Eins, zwei, Fremd, Leer, Drei
    for (size_t i = 0; i < ids.size(); ++i) CHECK_EQ(refs.buttons[i]->id, ids[i]);
    CHECK(refs.button(0x12) == refs.buttons[1]);
    CHECK(refs.button(0x14) == nullptr);
    // Lage relativ zum Rahmen, Knöpfe hängen unter dem Rahmenwidget, sichtbar und aktiv.
    CHECK(refs.buttons[0]->rect == RectF::xywh(10, 10, 40, 40));
    CHECK(refs.buttons[0]->parent() == refs.root);
    CHECK(refs.buttons[0]->screen_rect() == RectF::xywh(110, 60, 40, 40));
    CHECK(refs.buttons[0]->visible());
    CHECK(refs.buttons[0]->enabled);
    CHECK(refs.buttons[0]->mode() == ui::ButtonMode::ClickOnRelease);

    // Zustandsbilder: Box 100 Normal, 101 Pressed, 102 Hover; Rahmenname ohne Groß-/Kleinschreibung.
    for (int i = 0; i < 3; ++i) {
        const ui::Button& b = *refs.buttons[static_cast<size_t>(i)];
        REQUIRE(b.image(ui::ButtonState::Normal).has_value());
        REQUIRE(b.image(ui::ButtonState::Pressed).has_value());
        REQUIRE(b.image(ui::ButtonState::Hover).has_value());
        CHECK(*b.image(ui::ButtonState::Normal) == (ui::ButtonImage{kTexB, RectF{0, 0, 0.25f, 0.25f}, 40, 40}));
        CHECK(*b.image(ui::ButtonState::Hover) == (ui::ButtonImage{kTexB, RectF{0, 0.25f, 0.25f, 0.5f}, 40, 40}));
        CHECK(*b.image(ui::ButtonState::Pressed) == (ui::ButtonImage{kTexB, RectF{0, 0.5f, 0.25f, 0.75f}, 40, 40}));
    }
    // " " und ein fehlender Rahmen: keine Bilder, nur Trefferfläche.
    for (size_t i : {size_t{3}, size_t{4}}) {
        CHECK(!refs.buttons[i]->image(ui::ButtonState::Normal).has_value());
        CHECK(!refs.buttons[i]->image(ui::ButtonState::Pressed).has_value());
        CHECK(!refs.buttons[i]->image(ui::ButtonState::Hover).has_value());
    }
    // Rahmen zuerst, dann die Knöpfe mit Bild (Normalbild), die anderen zeichnen nichts.
    ui::RecordingCanvas c;
    root.draw(c);
    const auto q = c.quads();
    REQUIRE(q.size() == 6u);
    CHECK(q[3].dst == RectF::xywh(110, 60, 40, 40));
    CHECK(q[4].dst == RectF::xywh(160, 60, 40, 40));
    CHECK(q[5].dst == RectF::xywh(210, 60, 40, 40));
    // Treffer: der Zeiger trifft den Knopf, nicht den Rahmen (Group).
    CHECK(root.hit_test(115, 65) == refs.buttons[0]);
    CHECK(root.hit_test(101, 51) == nullptr);
}

TEST("ui: FrameWidget unbekannter Name bleibt -1 auch mit Versatz") {
    const assets::B2dDocument doc = sample_doc();
    Textures tex;
    ui::UiRoot root;
    ui::FrameSpec spec = leiste_spec();
    spec.id_offset = 100;
    const ui::FrameRefs refs = ui::build_frame_widget(root.widgets(), doc, spec, tex.lookup());
    REQUIRE(refs.buttons.size() == 5u);
    CHECK_EQ(refs.buttons[0]->id, 101);
    CHECK_EQ(refs.buttons[2]->id, -1);  // Original: -1 + a4 (einziger Aufrufer übergibt a4 = 0)
    // Ohne Namenstabelle haben alle Knöpfe -1.
    ui::UiRoot root2;
    spec.names = {};
    const ui::FrameRefs none = ui::build_frame_widget(root2.widgets(), doc, spec, tex.lookup());
    REQUIRE(none.buttons.size() == 5u);
    for (const ui::Button* b : none.buttons) CHECK_EQ(b->id, -1);
}

TEST("ui: FrameWidget Knopf außerhalb des Rahmens bleibt erreichbar") {
    const assets::B2dDocument doc = sample_doc();
    Textures tex;
    ui::UiRoot root;
    ui::FrameSpec spec;
    spec.frame = "Breit";
    spec.names = kNames;
    const ui::FrameRefs refs = ui::build_frame_widget(root.widgets(), doc, spec, tex.lookup());
    REQUIRE(refs);
    REQUIRE(refs.buttons.size() == 1u);
    CHECK_EQ(refs.width, 20.0f);
    CHECK(refs.root->rect == RectF::xywh(0, 0, 45, 40));
    CHECK(root.hit_test(40, 35) == refs.buttons[0]);
}

TEST("ui: FrameWidget fehlender Rahmen ergibt leere FrameRefs") {
    const assets::B2dDocument doc = sample_doc();
    Textures tex;
    ui::UiRoot root;
    ui::FrameSpec spec = leiste_spec();
    spec.frame = "gibtsnicht";
    const ui::FrameRefs refs = ui::build_frame_widget(root.widgets(), doc, spec, tex.lookup());
    CHECK(!refs);
    CHECK(refs.buttons.empty());
    CHECK(root.widgets().children().empty());
    // Ohne Texturfunktion: Rahmen ja, Bilder nein.
    spec.frame = "Leiste";
    const ui::FrameRefs bare = ui::build_frame_widget(root.widgets(), doc, spec, ui::TextureLookup{});
    REQUIRE(bare);
    ui::RecordingCanvas c;
    root.draw(c);
    for (const ui::DrawCall& d : c.quads()) CHECK_EQ(d.texture, ui::kNoTexture);
}

TEST("ui: ScreenManager build_frame lädt die Datei einmal, fehlende Datei und fehlender Rahmen") {
    const std::string dir = test::temp_dir("ui_build_frame");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text("Menu/test.b2d", kB2d));
    Textures tex;
    ui::ScreenManager m(fs, tex.lookup());
    ui::UiRoot root;

    const ui::FrameRefs a = m.build_frame(root.widgets(), leiste_spec());
    REQUIRE(a);
    CHECK_EQ(a.buttons.size(), 5u);
    // Datei weg: der zweite Bau nutzt das gemerkte Dokument; Texturen werden je Pfad einmal angefragt.
    const auto native = fs.find("Menu/test.b2d");
    REQUIRE(native.has_value());
    CHECK(std::remove(native->c_str()) == 0);
    fs.clear_cache();
    ui::FrameSpec spec = leiste_spec();
    spec.b2d_path = "menu\\TEST.b2d";
    const ui::FrameRefs b = m.build_frame(root.widgets(), spec);
    CHECK(b);
    CHECK_EQ(tex.calls["Menu/tex/a.ppm"], 1);
    CHECK_EQ(tex.calls["Menu/tex/b.ppm"], 1);

    // Fehlender Rahmen und fehlende Datei: leere FrameRefs, nichts angehängt.
    const size_t before = root.widgets().children().size();
    spec.frame = "gibtsnicht";
    CHECK(!m.build_frame(root.widgets(), spec));
    spec.b2d_path = "Menu/fehlt.b2d";
    spec.frame = "Leiste";
    const ui::FrameRefs c = m.build_frame(root.widgets(), spec);
    CHECK(!c);
    CHECK(c.buttons.empty());
    CHECK(m.document("Menu/fehlt.b2d") == nullptr);
    CHECK_EQ(root.widgets().children().size(), before);
}

// ---------------------------------------------------------------- mit Spieldateien

namespace {

// Knopfkennungen aus docs/engine/oberflaeche.md 2.6 (Front-End-Tabelle 0x58bb28, nur die hier gebrauchten Namen).
const ui::NameId kMenuNames[] = {
    {"ContinueGame", 0x00}, {"NewGame", 0x01},  {"LoadGame", 0x02},  {"GameOptions", 0x03},
    {"ExitGame", 0x04},     {"Training", 0x05}, {"TR_CANCEL", 0x92}, {"TR_1", 0x93},
    {"TR_2", 0x94},         {"TR_3", 0x95},     {"TR_4", 0x96},
};

ui::TextureLookup any_texture() {
    return [](std::string_view path) -> ui::TextureId { return static_cast<ui::TextureId>(path.size() + 1); };
}

}  // namespace

TEST("ui: build_frame Interface.b2d SelectOption und TrainingSelect") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    ui::ScreenManager m(fs, any_texture());
    ui::UiRoot root;

    ui::FrameSpec spec;
    spec.b2d_path = "Interface/Interface.b2d";
    spec.frame = "SelectOption";
    spec.names = kMenuNames;
    const ui::FrameRefs menu = m.build_frame(root.widgets(), spec);
    REQUIRE(menu);
    REQUIRE(menu.buttons.size() == 6u);
    for (int id = 0; id <= 5; ++id) {
        const ui::Button* b = menu.button(id);
        REQUIRE(b);
        // Jeder Hauptmenüknopf hat ein Normalbild mit Textur.
        REQUIRE(b->image(ui::ButtonState::Normal).has_value());
        CHECK(b->image(ui::ButtonState::Normal)->texture != ui::kNoTexture);
    }
    // Belegte Klickpunkte aus oberflaeche.md 3.6: der Rahmen liegt bei (640 - Breite, 480 - Höhe).
    ui::UiRoot placed;
    spec.x = 640.0f - menu.width;
    spec.y = 480.0f - menu.height;
    const ui::FrameRefs at = m.build_frame(placed.widgets(), spec);
    REQUIRE(at);
    const ui::Widget* options = placed.hit_test(554, 445);
    const ui::Widget* training = placed.hit_test(380, 445);
    REQUIRE(options);
    REQUIRE(training);
    CHECK_EQ(options->id, 0x03);
    CHECK_EQ(training->id, 0x05);

    spec = ui::FrameSpec{};
    spec.b2d_path = "Interface/Interface.b2d";
    spec.frame = "TrainingSelect";
    spec.names = kMenuNames;
    const ui::FrameRefs train = m.build_frame(root.widgets(), spec);
    REQUIRE(train);
    CHECK_EQ(train.width, 640.0f);
    CHECK_EQ(train.height, 480.0f);
    REQUIRE(train.buttons.size() == 5u);
    for (int id = 0x92; id <= 0x96; ++id) CHECK(train.button(id) != nullptr);
    auto* fw = dynamic_cast<const ui::FrameWidget*>(train.root);
    REQUIRE(fw);
    // Boxen ohne Bild bleiben als Lage erhalten (Texte der Trainingsauswahl).
    size_t without = 0;
    for (const ui::FrameBox& b : fw->boxes()) without += b.drawn() ? 0u : 1u;
    CHECK(without > 0u);
    CHECK(fw->boxes().size() > without);
}
