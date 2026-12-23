// Tontabellen (audio/sound_tables.h): Aufbau, Pfadbildung, Datentest gegen die Exe (docs/engine/architektur.md 15)
// und gegen die Dateien der Installation.
#include "exe_image.h"
#include "test.h"

#include "audio/sound_tables.h"
#include "core/files.h"

#include <cstdint>
#include <map>
#include <string>

using namespace restta;

namespace {

constexpr uint32_t kEffectTable = 0x597c78;
constexpr uint32_t kMusicTable = 0x59e218;
constexpr uint32_t kVoiceGroups = 0x5a3398;
constexpr uint32_t kEntrySize = 0x20;
// Zeiger der zehn Sprachgruppen (0x5a3398), Gruppe 2 im BSS.
constexpr uint32_t kVoiceTables[audio::kVoiceGroupCount] = {0x59e5f8, 0x59ee98, 0x5bb818, 0x59f738, 0x59ffd8,
                                                            0x5a0878, 0x5a1118, 0x5a19b8, 0x5a2258, 0x5a2af8};

bool starts_with_icase(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && files::iequals(s.substr(0, prefix.size()), prefix);
}

}  // namespace

TEST("audio: Effekttabelle 812 Einträge, Modi und Masken") {
    REQUIRE(audio::effect_table().size() == static_cast<size_t>(audio::kEffectCount));
    std::map<uint32_t, int> modes;
    for (const audio::EffectDef& e : audio::effect_table()) {
        CHECK(starts_with_icase(e.path, "sound/"));
        CHECK(e.path.ends_with(".wav"));
        ++modes[e.mode];
        CHECK((e.load_mask & 0xc0000003u) == 0u);  // Bits 2 bis 29 (ton-video.md 2.4)
    }
    CHECK_EQ(modes.size(), size_t{4});
    CHECK_EQ(modes[0x2000], 331);
    CHECK_EQ(modes[0x1000], 433);
    CHECK_EQ(modes[0x1002], 44);
    CHECK_EQ(modes[0x2002], 4);
    CHECK_EQ(std::string(audio::effect_table()[0].path), std::string("SOUND/Effects/FrontEnd/C1M1abriefing.wav"));
    CHECK(audio::effect_def(-1) == nullptr);
    CHECK(audio::effect_def(audio::kEffectCount) == nullptr);
    REQUIRE(audio::effect_def(811) != nullptr);
}

TEST("audio: Effekte des Front Ends (Maske 8)") {
    int n = 0;
    for (const audio::EffectDef& e : audio::effect_table()) n += (e.load_mask & audio::kFrontEndLoadMask) ? 1 : 0;
    CHECK_EQ(n, 12);
    // Hauptmenü: 0x52b500 spielt 0x37, 0x52b510 spielt 0x38; beide liegen in der Gruppe des Front Ends.
    CHECK(audio::effect_def(0x37)->load_mask & audio::kFrontEndLoadMask);
    CHECK(audio::effect_def(0x38)->load_mask & audio::kFrontEndLoadMask);
}

TEST("audio: Musiktabelle 31 Einträge, Eintrag 30 leer") {
    REQUIRE(audio::music_table().size() == static_cast<size_t>(audio::kMusicTableSize));
    for (int i = 0; i < audio::kMusicSlots; ++i) {
        const audio::MusicDef& m = *audio::music_def(i);
        CHECK(starts_with_icase(m.path, "Sound/Music/"));
        CHECK_EQ(m.stream_kind, audio::kStreamWav);
        const bool once = i == 0 || i == 9;  // DropshipSequence, endgame
        CHECK_EQ(m.mode, once ? audio::kModeFlat : (audio::kModeFlat | audio::kModeLoop));
    }
    CHECK(audio::music_def(30)->empty());
    CHECK(audio::music_def(31) == nullptr);
    CHECK_EQ(std::string(audio::music_def(audio::kMainMenuMusic)->path), std::string("Sound/Music/Genric theme.wav"));
}

TEST("audio: Sprachgruppen") {
    const int counts[audio::kVoiceGroupCount] = {58, 58, 0, 6, 6, 6, 15, 9, 10, 10};
    for (int g = 0; g < audio::kVoiceGroupCount; ++g) {
        const auto group = audio::voice_group(g);
        CHECK_EQ(static_cast<int>(group.size()), counts[g]);
        int last = -1;
        for (const audio::VoiceDef& v : group) {
            CHECK(v.entry > last);
            CHECK(v.entry < audio::kVoiceEntries);
            CHECK_EQ(v.mode, audio::kModeFlat);
            CHECK(starts_with_icase(v.path, "sound/profiles/"));
            CHECK(audio::voice_path(g, v.entry) == v.path);
            last = v.entry;
        }
    }
    CHECK(audio::voice_group(audio::kRuntimeVoiceGroup).empty());
    CHECK(audio::voice_group(-1).empty());
    CHECK(audio::voice_group(10).empty());
    CHECK(audio::voice_path(6, 1).empty());  // Gruppe 6 hat Lücken
    CHECK(!audio::voice_path(6, 0).empty());
}

TEST("audio: Sprachfassung des Pfads (0x4f42d0)") {
    CHECK_EQ(audio::localized_sound_path("SOUND/Effects/FrontEnd/C1M1abriefing.wav", "ger"),
             std::string("SOUND/Effects/FrontEnd/C1M1abriefing_ger.wav"));
    CHECK_EQ(audio::localized_sound_path("a.b/c", "fre"), std::string("a.b/c_fre"));
    CHECK_EQ(audio::localized_sound_path("x\\y.z.wav", "spa"), std::string("x\\y.z_spa.wav"));
    CHECK_EQ(audio::localized_sound_path("name.wav", "ger"), std::string("name_ger.wav"));
    CHECK(!audio::wants_localized_sound("eng"));
    CHECK(!audio::wants_localized_sound("ENG"));
    CHECK(!audio::wants_localized_sound(""));
    CHECK(audio::wants_localized_sound("ger"));
    CHECK(audio::wants_localized_sound("en"));
}

TEST("audio: Mischrate aus der Qualität (0x4f3ab0)") {
    CHECK_EQ(audio::sound_rate_for_quality(0), 22050);  // ABWEICHUNG: Original 22000
    CHECK_EQ(audio::sound_rate_for_quality(1), 44100);
    CHECK_EQ(audio::sound_rate_for_quality(2), 48000);
    CHECK_EQ(audio::sound_rate_for_quality(7), 44100);
}

namespace {

void check_effect_table(const test::ExeImage& exe) {
    for (int i = 0; i < audio::kEffectCount; ++i) {
        const uint32_t e = kEffectTable + kEntrySize * static_cast<uint32_t>(i);
        const audio::EffectDef& d = audio::effect_table()[static_cast<size_t>(i)];
        CHECK_EQ(exe.cstring(exe.u32(e)), std::string(d.path));
        CHECK_EQ(exe.u32(e + 4), d.mode);
        CHECK_EQ(exe.u32(e + 8), d.load_mask);
        for (uint32_t o = 0x0c; o < kEntrySize; o += 4) CHECK_EQ(exe.u32(e + o), 0u);  // Spalten der sounddef.txt
    }
    // Hinter dem letzten Eintrag beginnt kein weiterer (0x59e1f8 bis 0x59e218 ist 0).
    for (uint32_t o = 0; o < kEntrySize; o += 4)
        CHECK_EQ(exe.u32(kEffectTable + kEntrySize * audio::kEffectCount + o), 0u);
}

void check_music_table(const test::ExeImage& exe) {
    for (int i = 0; i < audio::kMusicTableSize; ++i) {
        const uint32_t e = kMusicTable + kEntrySize * static_cast<uint32_t>(i);
        const audio::MusicDef& d = audio::music_table()[static_cast<size_t>(i)];
        if (d.empty()) {
            CHECK_EQ(exe.u32(e), 0u);
        } else {
            CHECK_EQ(exe.cstring(exe.u32(e)), std::string(d.path));
        }
        CHECK_EQ(exe.u32(e + 4), d.mode);
        CHECK_EQ(exe.u32(e + 8), d.stream_kind);
        for (uint32_t o = 0x0c; o < kEntrySize; o += 4) CHECK_EQ(exe.u32(e + o), 0u);
    }
}

// Ein Eintrag j der Sprachgruppe g ab table.
void check_voice_entry(const test::ExeImage& exe, int g, uint32_t table, int j) {
    const uint32_t e = table + kEntrySize * static_cast<uint32_t>(j);
    const std::string_view path = audio::voice_path(g, j);
    if (path.empty()) {
        CHECK_EQ(exe.u32(e), 0u);
        CHECK_EQ(exe.u32(e + 4), 0u);
    } else {
        CHECK_EQ(exe.cstring(exe.u32(e)), std::string(path));
        uint32_t mode = 0;
        for (const audio::VoiceDef& v : audio::voice_group(g))
            if (v.entry == j) mode = v.mode;
        CHECK_EQ(exe.u32(e + 4), mode);
    }
    for (uint32_t o = 0x08; o < kEntrySize; o += 4) CHECK_EQ(exe.u32(e + o), 0u);
}

void check_voice_group(const test::ExeImage& exe, int g) {
    const uint32_t table = exe.u32(kVoiceGroups + 4u * static_cast<uint32_t>(g));
    CHECK_EQ(table, kVoiceTables[g]);
    if (g == audio::kRuntimeVoiceGroup) {
        CHECK(exe.bytes(table, kEntrySize).empty());  // BSS: keine Daten in der Datei
        return;
    }
    REQUIRE(!exe.bytes(table, kEntrySize * audio::kVoiceEntries).empty());
    for (int j = 0; j < audio::kVoiceEntries; ++j) check_voice_entry(exe, g, table, j);
}

}  // namespace

TEST("audio: Tontabellen gleich der Exe (0x597c78, 0x59e218, 0x5a3398)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");

    check_effect_table(exe);
    check_music_table(exe);
    for (int g = 0; g < audio::kVoiceGroupCount; ++g) check_voice_group(exe, g);
}

TEST("audio: Pfade der Tontabellen liegen in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    if (!fs.exists("sound/sounddef.txt")) SKIP("keine Installation mit Ton");
    int missing = 0;
    auto check = [&](std::string_view p) {
        if (fs.exists(p)) return;
        ++missing;
        test::fail(__FILE__, __LINE__, "fehlt: " + std::string(p));
    };
    for (const audio::EffectDef& e : audio::effect_table()) check(e.path);
    for (const audio::MusicDef& m : audio::music_table())
        if (!m.empty()) check(m.path);
    for (int g = 0; g < audio::kVoiceGroupCount; ++g)
        for (const audio::VoiceDef& v : audio::voice_group(g)) check(v.path);
    CHECK_EQ(missing, 0);
}
