// Tests für config/options.h (Optionsblob) und config::options_or_defaults.
#include "test.h"

#include "exe_image.h"

#include "config/legacy_registry.h"
#include "config/options.h"

#include <array>
#include <cstring>
#include <string>
#include <vector>

using restta::config::GameOptions;
using restta::config::kOptionsBlobSize;

namespace {

// Standardwerte nach options_defaults 0x402f10: Kennung (0x55c2f8), +0x10/+0x18/+0x1c = 2, +0x14/+0x20/+0x24 = 1,
// +0x28/+0x2c = 1.0f, +0x30 = 0.3f, +0x34 = 0.8f; +0x38 setzt das Original nicht, hier 0.
constexpr std::array<uint8_t, kOptionsBlobSize> kDefaultBlob = {
    0x58, 0x4f, 0xa6, 0xea, 0x5e, 0x03, 0xfa, 0x4e, 0x82, 0x4b, 0x90, 0x8d, 0xa8, 0xb8, 0xd9, 0x11,  // GUID
    0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,  // +0x10
    0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x80, 0x3f,  // +0x20
    0x9a, 0x99, 0x99, 0x3e, 0xcd, 0xcc, 0x4c, 0x3f, 0x00, 0x00, 0x00, 0x00,                          // +0x30
};

GameOptions sample() {
    GameOptions o;
    o.detail_10 = 0;
    o.unknown_14 = -7;
    o.level_18 = 1;
    o.flag_1c = 0;
    o.sound_quality = 2;
    o.hardware_sound = 0;
    o.value_28 = 0.25f;
    o.volume_effects = 0.1f;
    o.volume_music = 0.0f;
    o.volume_speech = 1.0f;
    o.unknown_38 = 0xdeadbeef;
    return o;
}

}  // namespace

TEST("config: Standardwerte wie options_defaults") {
    CHECK(GameOptions{}.to_blob() == kDefaultBlob);
    const auto o = GameOptions::from_blob(kDefaultBlob);
    REQUIRE(o.has_value());
    CHECK_EQ(o->detail_10, 2);
    CHECK_EQ(o->volume_music, 0.3f);
    CHECK_EQ(o->volume_speech, 0.8f);
}

TEST("config: Optionsblob rund") {
    const GameOptions a = sample();
    const auto blob = a.to_blob();
    const auto b = GameOptions::from_blob(blob);
    REQUIRE(b.has_value());
    CHECK(b->to_blob() == blob);
    CHECK_EQ(b->unknown_14, -7);
    CHECK_EQ(b->sound_quality, 2);
    CHECK_EQ(b->hardware_sound, 0);
    CHECK_EQ(b->value_28, 0.25f);
    CHECK_EQ(b->volume_effects, 0.1f);
    CHECK_EQ(b->unknown_38, 0xdeadbeefu);
    // Feldlage: +0x14 little endian, +0x38 zuletzt.
    CHECK_EQ(blob[0x14], uint8_t{0xf9});
    CHECK_EQ(blob[0x17], uint8_t{0xff});
    CHECK_EQ(blob[0x38], uint8_t{0xef});
    CHECK_EQ(blob[0x3b], uint8_t{0xde});
}

TEST("config: falsche Kennung ergibt Standardwerte und Diagnose") {
    for (const size_t i : {size_t{0}, size_t{7}, size_t{15}}) {
        auto blob = sample().to_blob();
        blob[i] ^= 0x01;
        CHECK(!GameOptions::from_blob(blob).has_value());
        restta::Diagnostics diag;
        const GameOptions o = restta::config::options_or_defaults(blob, &diag);
        CHECK(o.to_blob() == kDefaultBlob);
        REQUIRE(diag.size() == 1);
        CHECK_EQ(diag[0].code, std::string("options.guid"));
    }
    // Passende Kennung, Felder übernommen, keine Diagnose.
    restta::Diagnostics diag;
    const auto blob = sample().to_blob();
    CHECK(restta::config::options_or_defaults(blob, &diag).to_blob() == blob);
    CHECK(diag.empty());
}

TEST("config: Optionsblob mit falscher Länge ergibt Standardwerte und Diagnose") {
    const auto full = sample().to_blob();
    for (const size_t n : {size_t{0}, size_t{16}, kOptionsBlobSize - 1, kOptionsBlobSize + 1}) {
        std::vector<uint8_t> blob(full.begin(), full.end());
        blob.resize(n, 0);
        restta::Diagnostics diag;
        CHECK(restta::config::options_or_defaults(blob, &diag).to_blob() == kDefaultBlob);
        REQUIRE(diag.size() == 1);
        CHECK_EQ(diag[0].code, std::string("options.size"));
    }
}

TEST("config: Kennung gleich den Bytes bei 0x55c2f8 der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.ok()) SKIP("StarshipTroopers.exe fehlt");
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe ist nicht der Nvidia-Stand");
    const auto guid = exe.bytes(0x55c2f8, 16);
    REQUIRE(guid.size() == 16);
    const auto blob = GameOptions{}.to_blob();
    CHECK(std::memcmp(guid.data(), blob.data(), 16) == 0);
    // Die Gleitkomma-Vorgaben stehen als Direktwerte im Code von options_defaults 0x402f10 bis 0x402f90 (kein
    // Befehlsdekoder: es wird nur geprüft, dass die Bitmuster von 1.0f, 0.3f und 0.8f darin vorkommen).
    const auto code = exe.bytes(0x402f10, 0x80);
    REQUIRE(code.size() == 0x80);
    auto contains = [&code](float f) {
        uint32_t bits = 0;
        std::memcpy(&bits, &f, 4);
        const uint8_t le[4] = {static_cast<uint8_t>(bits), static_cast<uint8_t>(bits >> 8),
                               static_cast<uint8_t>(bits >> 16), static_cast<uint8_t>(bits >> 24)};
        for (size_t i = 0; i + 4 <= code.size(); ++i)
            if (std::memcmp(code.data() + i, le, 4) == 0) return true;
        return false;
    };
    const GameOptions d;
    CHECK(contains(d.value_28));
    CHECK(contains(d.volume_music));
    CHECK(contains(d.volume_speech));
}
