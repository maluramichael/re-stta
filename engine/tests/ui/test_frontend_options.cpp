// Options page 0x36 through the front end: clicks on its buttons, what reaches the host, what it draws.
#include "../test.h"

#include "frontend_flow_rig.h"

#include "ui/frontend/main_menu.h"
#include "ui/frontend/options_screen.h"

#include <string>

namespace {

using namespace frontend_flow;
namespace fe = restta::ui::frontend;

// Ids of the buttons used here (frontend_table: OP_*).
constexpr int kRow0 = 0xa8, kRow1 = 0xa9, kListUp = 0xb3, kListDown = 0xb4, kTextureLess = 0xb5, kTextureMore = 0xb6,
              kColourArrow = 0xb9, kHardwareOff = 0xc1, kHardwareOn = 0xc2, kEffectsLess = 0xc5, kEffectsMore = 0xc6,
              kSpeechLess = 0xc9;

bool shown(const Rig& r, int id) {
    restta::ui::Widget* w = r.widget(id);
    return w && w->visible();
}

struct OptionsRig {
    bool data = false;
    std::string dir;
    Rig r;

    explicit OptionsRig(const char* name, int modes = 3) : dir(game_root(name, &data)), r(dir, data) {
        for (int i = 0; i < modes; ++i) r.host.sizes.push_back({640 + 160 * i, 480 + 120 * i});
        r.host.options.volumes = {1.0f, 0.3f, 0.8f};
    }
    void open() {
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kGameOptions));
        REQUIRE(r.top_kind() == fe::OptionsScreen::kKind);
    }
};

}  // namespace

TEST("ui: frontend Optionen OK speichert die geänderten Werte") {
    OptionsRig o("options_ok");
    Rig& r = o.r;
    o.open();
    CHECK(!r.enabled(kTextureMore));  // texture quality starts at the highest step
    CHECK(!r.enabled(kEffectsMore));  // volume 10
    CHECK(!r.enabled(kColourArrow));  // 32 bit only: grey
    CHECK(!r.enabled(kHardwareOn));   // already on
    REQUIRE(r.click(kTextureLess));
    CHECK(r.enabled(kTextureMore));
    REQUIRE(r.click(kEffectsLess));
    REQUIRE(r.click(kHardwareOff));
    CHECK(r.enabled(kHardwareOn));
    REQUIRE(r.click(kRow1));
    CHECK(r.host.stored.empty());  // nothing is stored before OK
    REQUIRE(r.click(fe::kOptionsOk));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.host.stored.size() == 1);
    const fe::OptionsValues& v = r.host.stored[0];
    CHECK_EQ(v.texture, 1);
    CHECK_EQ(restta::ui::ingame::volume_mark(v.volumes.effects), 9);
    CHECK_EQ(restta::ui::ingame::volume_mark(v.volumes.music), 3);
    CHECK(!v.hardware_sound);
    CHECK_EQ(v.size.width, 800);
    CHECK_EQ(v.size.height, 600);
}

TEST("ui: frontend Optionen OK ohne Änderung speichert nichts") {
    OptionsRig o("options_same");
    o.open();
    REQUIRE(o.r.click(fe::kOptionsOk));
    CHECK(o.r.host.stored.empty());
}

TEST("ui: frontend Optionen Abbrechen stellt die Lautstärke zurück") {
    OptionsRig o("options_cancel");
    Rig& r = o.r;
    o.open();
    REQUIRE(r.click(kEffectsLess));
    REQUIRE(r.host.previews.size() == 1);  // heard at once
    CHECK_EQ(restta::ui::ingame::volume_mark(r.host.previews[0].effects), 9);
    REQUIRE(r.click(fe::kOptionsCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.host.previews.size() == 2);
    CHECK_EQ(restta::ui::ingame::volume_mark(r.host.previews[1].effects), 10);
    CHECK(r.host.stored.empty());
}

TEST("ui: frontend Optionen Dialoglautstärke spielt die Sprachprobe") {
    OptionsRig o("options_speech");
    o.open();
    REQUIRE(o.r.click(kEffectsLess));
    CHECK(o.r.host.dialogue.empty());
    REQUIRE(o.r.click(kSpeechLess));
    REQUIRE(o.r.host.dialogue.size() == 1);
    CHECK_EQ(o.r.host.dialogue[0], fe::OptionsScreen::kSpeechSample);
}

TEST("ui: frontend Optionen Auflösungsliste blättert") {
    OptionsRig o("options_list", fe::OptionsScreen::kRows + 2);
    Rig& r = o.r;
    o.open();
    CHECK(shown(r, kRow0));
    CHECK(!r.enabled(kListUp));
    CHECK(r.enabled(kListDown));
    REQUIRE(r.click(kListDown));
    REQUIRE(r.click(kListDown));
    CHECK(r.enabled(kListUp));
    CHECK(!r.enabled(kListDown));
    REQUIRE(r.click(kRow0));  // now the third mode
    REQUIRE(r.click(fe::kOptionsOk));
    REQUIRE(r.host.stored.size() == 1);
    CHECK_EQ(r.host.stored[0].size.width, 960);
}

TEST("ui: frontend Optionen zeichnet Werte und gewählte Auflösung") {
    OptionsRig o("options_draw");
    Rig& r = o.r;
    r.host.locale_table.set_line(0x3f3, "%d Bit");
    r.host.locale_table.set_line(0x3fa, "Ja");
    o.open();
    r.draw();
    const FakeText& text = r.host.text_renderer;
    REQUIRE(text.find("640 x 480") != nullptr);
    CHECK_EQ(text.find("640 x 480")->colour, fe::OptionsScreen::kSelectedColour);
    REQUIRE(text.find("800 x 600") != nullptr);
    CHECK_EQ(text.find("800 x 600")->colour, restta::ui::kUiTextColour);
    CHECK(text.find("32 Bit") != nullptr);
    CHECK(text.find("Ja") != nullptr);
    CHECK(text.find("10") != nullptr);  // effects volume
}
