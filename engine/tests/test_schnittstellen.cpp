// Übersetzt alle gemeinsamen Schnittstellen-Header (docs/engine/architektur.md, Abschnitt Gemeinsame Header), damit
// "kompilierbar" geprüft ist, auch solange es noch keine Umsetzung gibt. Nur Header-Inhalte nutzen, keine Funktionen
// ohne Umsetzung aufrufen.
#include "test.h"

#include "app/loop.h"
#include "assets/image.h"
#include "audio/pcm.h"
#include "audio/sound_system.h"
#include "config/options.h"
#include "core/fourcc.h"
#include "core/frame_clock.h"
#include "core/interp.h"
#include "core/random.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "data/ini.h"
#include "data/pow.h"
#include "data/scan.h"
#include "game/units/type_catalog.h"
#include "game/units/unit_types.h"
#include "game_data/unit_type_lookup.h"
#include "mission/level_table.h"
#include "platform/display_mode.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/canvas_renderer.h"
#include "render/display.h"
#include "render/scene_state.h"  // zusammen mit blend_state.h: kDefaultFogColour nur einmal definiert
#include "render/types.h"
#include "ui/cursor.h"
#include "ui/frontend/front_end.h"
#include "ui/screen.h"
#include "ui/text.h"
#include "video/video_table.h"

#include <cstdlib>

namespace {

restta::Result<int> half(int v) {
    if (v % 2) return restta::Error{"ungerade"};
    return v / 2;
}

}  // namespace

TEST("schnittstellen: Result trägt Wert oder Fehler") {
    auto a = half(4);
    REQUIRE(a.ok());
    CHECK_EQ(*a, 2);
    auto b = half(3);
    CHECK(!b.ok());
    CHECK_EQ(b.error(), std::string("ungerade"));
}

TEST("schnittstellen: MsvcRand folgt rand() der MSVC-CRT") {
    restta::MsvcRand r;  // Vorgabe-Saat 1 wie ohne srand
    CHECK_EQ(r.next(), 41);
    CHECK_EQ(r.next(), 18467);
    CHECK_EQ(r.next(), 6334);
#ifdef _MSC_VER
    // Gegenprobe mit der CRT selbst (nur MSVC hat dieselbe Formel).
    std::srand(12345);
    restta::MsvcRand m(12345);
    for (int i = 0; i < 1000; ++i) CHECK_EQ(m.next(), std::rand());
#endif
}

TEST("schnittstellen: Typen und Konstanten") {
    CHECK_EQ(restta::render::kNoTexture, 0u);
    CHECK_EQ(restta::render::argb(0x11, 0x22, 0x33, 0x44), 0x11223344u);
    CHECK_EQ(static_cast<int>(restta::render::Pass::AlphaSorted), 12);
    CHECK(restta::passes_block(restta::Msg::Destroy));
    CHECK(!restta::passes_block(restta::Msg::ChildEnded));
    CHECK(restta::passes_block(restta::Msg::GraphicsReload));
    CHECK(restta::fourcc_is(restta::fourcc("TERR"), "TERR"));
    CHECK_EQ(restta::fourcc_text(restta::FourCC{'0', '0', 'd', '\x01'}), std::string("00d."));
    CHECK_EQ(restta::config::kOptionsBlobSize, size_t{0x3c});
    restta::audio::PcmBuffer pcm;
    pcm.channels = 2;
    pcm.samples.resize(10);
    CHECK_EQ(pcm.frames(), size_t{5});
    CHECK(!restta::TaskId{});
    CHECK_EQ(restta::app::kPhaseCount, 6);
    CHECK_EQ(restta::app::LoopConfig{}.tick_hz, 30.0);
    CHECK_EQ(restta::game::units::kTypeCount, restta::game_data::kUnitTypeCount);
    CHECK(!restta::game::units::valid_type(restta::game::units::kNoType));
    restta::Interpolated<float> x(1.0f);
    CHECK_EQ(x.at(restta::DrawTime{}), 1.0f);
}

TEST("schnittstellen: Header von Welle 4") {
    // Nur Header-Inhalte: die Umsetzungen kommen von den Paketen der Welle 4 (architektur.md 7, 14).
    CHECK_EQ(restta::ui::kFontCount, 4);
    CHECK_EQ(restta::ui::kCursorCount, 31);
    CHECK_EQ(restta::mission::kLevelCount, 25);
    CHECK_EQ(restta::mission::kTrainingLevelCount, 4);
    CHECK_EQ(restta::video::kIntroMovieCount, 3);
    CHECK_EQ(restta::audio::kNoChannel, restta::audio::kNoVoice);
    const restta::ui::TextStyle style;
    CHECK(style.font == restta::ui::FontId::FrontEnd);
    CHECK_EQ(style.scale, 1.0f);
    const restta::ui::FrameRefs none;
    CHECK(!none);
    CHECK(none.button(3) == nullptr);
    const restta::game::units::TypeEntry type;
    CHECK_EQ(type.default_weapon, restta::game::units::kNoType);
    const restta::platform::DisplayMode mode;
    CHECK_EQ(mode.hz, 0);
    // Suchfunktionen der Leveltabelle sind inline und arbeiten auf jeder Tabelle.
    restta::mission::LevelEntry levels[3];
    levels[0].name = "C1M1A";
    levels[1].name = "C1M1D";
    levels[2].name = "ENDGAME";
    CHECK_EQ(restta::mission::level_index(levels, "c1m1d"), 1);
    CHECK_EQ(restta::mission::level_index(levels, "C1M2"), -1);
    CHECK(restta::mission::level_by_name(levels, "Endgame") == &levels[2]);
    CHECK(restta::mission::next_level(levels, levels[0]) == &levels[1]);
    CHECK(restta::mission::next_level(levels, levels[2]) == nullptr);
}
