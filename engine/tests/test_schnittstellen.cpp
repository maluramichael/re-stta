// Übersetzt alle gemeinsamen Schnittstellen-Header (docs/engine/architektur.md, Abschnitt Gemeinsame Header), damit
// "kompilierbar" geprüft ist, auch solange es noch keine Umsetzung gibt. Nur Header-Inhalte nutzen, keine Funktionen
// ohne Umsetzung aufrufen.
#include "test.h"

#include "app/loop.h"
#include "assets/image.h"
#include "audio/pcm.h"
#include "config/options.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "core/result.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "data/ini.h"
#include "data/pow.h"
#include "game_data/unit_type_lookup.h"
#include "platform/platform.h"
#include "render/types.h"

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
    CHECK(restta::data::fourcc_is(restta::data::FourCC{'T', 'E', 'R', 'R'}, "TERR"));
    CHECK_EQ(restta::config::kOptionsBlobSize, size_t{0x3c});
    restta::audio::PcmBuffer pcm;
    pcm.channels = 2;
    pcm.samples.resize(10);
    CHECK_EQ(pcm.frames(), size_t{5});
    CHECK(!restta::TaskId{});
}
