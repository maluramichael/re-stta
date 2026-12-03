// Ton des Einsatzes (app/mission_audio.h): Ereignisse zu Effekten über das Tonsystem ohne Gerät (wie
// tests/audio/test_sound_system.cpp), Dialog mit DialogueStarted und DialogueFinished nach der richtigen Zahl Ticks,
// Ladegruppen, Musik, Debug-Befehl "sounds"; mit RESTTA_DATA die Dialoge von C1M1A.
#include "test.h"
#include "exe_image.h"

#include "app/mission_audio.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "audio/voice.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace restta;

namespace {

void put16(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(static_cast<uint8_t>(v));
    b.push_back(static_cast<uint8_t>(v >> 8));
}
void put32(std::vector<uint8_t>& b, uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}
void put_tag(std::vector<uint8_t>& b, const char* t) { b.insert(b.end(), t, t + 4); }

std::vector<uint8_t> pcm_wav(int frames, int rate, int channels = 1, int16_t value = 3000) {
    const uint32_t data = static_cast<uint32_t>(frames * channels * 2);
    std::vector<uint8_t> b;
    put_tag(b, "RIFF");
    put32(b, 36 + data);
    put_tag(b, "WAVE");
    put_tag(b, "fmt ");
    put32(b, 16);
    put16(b, 1);
    put16(b, static_cast<uint32_t>(channels));
    put32(b, static_cast<uint32_t>(rate));
    put32(b, static_cast<uint32_t>(rate * channels * 2));
    put16(b, static_cast<uint32_t>(channels * 2));
    put16(b, 16);
    put_tag(b, "data");
    put32(b, data);
    for (int i = 0; i < frames * channels; ++i) put16(b, static_cast<uint16_t>(value));
    return b;
}

struct Col {
    float max_distance = 0.0f;
};

// sounddef.txt mit Reichweiten je Effekt (Spalte 4), sonst 2D.
void write_sounddef(files::FileSystem& fs, const std::map<int, Col>& cols) {
    std::string t = "[SoundEffectRunTimeBindingData]\r\n";
    for (int n = 0; n < audio::kSoundDefCount; ++n) {
        const auto it = cols.find(n);
        const int maxd = it == cols.end() ? 0 : static_cast<int>(it->second.max_distance);
        t += "File" + std::to_string(n) + "=200,255,1," + std::to_string(maxd) + ",10000   ;T\r\n";
    }
    REQUIRE(fs.write_text(audio::kSoundDefPath, t));
}

int find_effect(uint32_t mode, int skip = 0) {
    for (int id = 0; id < audio::kEffectCount; ++id) {
        if (audio::effect_def(id)->mode != mode) continue;
        if (skip-- == 0) return id;
    }
    return -1;
}

// Ein Tick wie die Szene: begin_tick, Phase D (fn), Phase E (MissionAudio::tick).
template <typename Fn>
void run_tick(game::EventQueue& q, app::MissionAudio& audio, uint64_t tick, Fn&& phase_d) {
    q.begin_tick(tick);
    phase_d();
    audio.tick();
}

constexpr mission::DialogueDef kSS1{14, 65, 908, -1, -1, 0};  // wie 0x57a728

}  // namespace

TEST("app: MissionAudio STTH_DEF als Zeilen") {
    const auto lines = app::speech_lines(kSS1);
    REQUIRE(lines.size() == 2u);
    CHECK_EQ(lines[0].head, 14);
    CHECK_EQ(lines[0].effect, 65);
    CHECK_EQ(lines[0].caption_line, 908);
    CHECK_EQ(lines[1].head, audio::kSpeechEndHead);
    CHECK_EQ(lines[1].effect, -1);
}

TEST("app: MissionAudio Ereignisse zu Effekten") {
    files::FileSystem fs(test::temp_dir("app_maudio_fx"));
    const int shot = find_effect(audio::kModePositional);
    const int hit = find_effect(audio::kModePositional, 1);
    const int death = find_effect(audio::kModePositional, 2);
    REQUIRE(shot >= 0 && hit >= 0 && death >= 0);
    write_sounddef(fs, {{hit, Col{50.0f}}});
    for (const int id : {shot, hit, death}) REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(40000, 44100)));
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    game::EventQueue q;
    game::units::UnitList units;
    app::MissionAudio audio(snd, q, fs);
    audio.set_units(&units);
    std::vector<int> weapon_types;
    app::MissionAudio::Rules rules;
    rules.weapon_fired = [&](const game::GameEvent& e) {
        weapon_types.push_back(e.b);
        return shot;
    };
    rules.projectile_hit = [&](const game::GameEvent&) { return hit; };
    rules.unit_killed = [&](const game::GameEvent& e) { return e.a == 99 ? death : -1; };  // nur Typ 99 schreit
    audio.set_rules(rules);
    audio.begin();
    audio.update_listener(vec3{0, 0, 0}, mat4::look_at(vec3{0, 0, 0}, vec3{0, 10, 0}, vec3{0, 0, 1}));

    run_tick(q, audio, 1, [&] {
        game::GameEvent f;
        f.kind = game::EventKind::WeaponFired;
        f.b = 0x2a;
        f.pos = vec3{1, 2, 0};
        q.push(f);
        game::GameEvent h;
        h.kind = game::EventKind::ProjectileHit;
        h.pos = vec3{0, 10, 0};  // 10 m, Reichweite 50: hörbar
        q.push(h);
        q.push(game::EventKind::UnitKilled, 7, game::units::kNoUnit, 98);  // Typ 98: keine Regel greift
        q.push(game::EventKind::OrderIssued, 7);                             // keine Regel: stumm
        q.push(game::EventKind::SelectionChanged, game::units::kNoUnit, game::units::kNoUnit, 1);
    });
    CHECK_EQ(audio.effects_last_tick(), 2);
    CHECK_EQ(audio.requests_last_tick(), 2);
    CHECK_EQ(audio.culled_last_tick(), 0);
    REQUIRE(weapon_types.size() == 1u);
    CHECK_EQ(weapon_types[0], 0x2a);
    CHECK_EQ(snd.active_voices(), 2);

    // Treffer jenseits der Reichweite (Spalte 4) wird nicht gespielt (0x4f4910, Ausschluss 1); Tod Typ 99 an der Lage
    // der Einheit.
    run_tick(q, audio, 2, [&] {
        game::GameEvent h;
        h.kind = game::EventKind::ProjectileHit;
        h.pos = vec3{0, 80, 0};
        q.push(h);
        q.push(game::EventKind::UnitKilled, 7, game::units::kNoUnit, 99);
    });
    CHECK_EQ(audio.requests_last_tick(), 2);
    CHECK_EQ(audio.culled_last_tick(), 1);
    CHECK_EQ(audio.effects_last_tick(), 1);
    CHECK_EQ(audio.effects_total(), 3u);

    // Ruhiger Tick: nichts, und alte Ereignisse werden nicht doppelt gelesen.
    run_tick(q, audio, 3, [] {});
    CHECK_EQ(audio.effects_last_tick(), 0);
    CHECK_EQ(audio.requests_last_tick(), 0);
    snd.shutdown();
}

TEST("app: MissionAudio Dialog endet mit DialogueFinished nach der richtigen Zahl Ticks") {
    files::FileSystem fs(test::temp_dir("app_maudio_dlg"));
    write_sounddef(fs, {});
    // 1 s bei 22050 Hz: 30 Ticks Ton, dann 0,25 s Ausblenden (8 weitere Ticks, audio/voice.h).
    REQUIRE(fs.write_all(audio::effect_def(65)->path, pcm_wav(22050, 22050)));
    for (const bool device : {true, false}) {
        audio::SoundSystem snd;
        if (device) REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());  // Mischer ohne Ausgabegerät
        game::EventQueue q;
        app::MissionAudio audio(snd, q, fs);
        audio.begin();
        uint64_t reader = q.next_seq();
        std::vector<game::GameEvent> seen;
        uint64_t finished_tick = 0;
        for (uint64_t t = 1; t <= 200 && finished_tick == 0; ++t) {
            run_tick(q, audio, t, [&] {
                if (t == 1) audio.play_dialogue(1, "C1M1A_Dialogue_SS1", kSS1);
            });
            q.read(reader, [&](const game::GameEvent& e) {
                seen.push_back(e);
                if (e.kind == game::EventKind::DialogueFinished) finished_tick = e.tick;
            });
            if (t == 2) {
                CHECK_EQ(audio.voice().active(), true);
                CHECK_EQ(audio.voice().remaining_ticks(), 36);
            }
        }
        CHECK_EQ(finished_tick, 38u);  // gleich ob ein Gerät da ist (Entscheidung 13.11)
        REQUIRE(seen.size() == 2u);
        CHECK(seen[0].kind == game::EventKind::DialogueStarted);
        CHECK_EQ(seen[0].a, 1);
        CHECK_EQ(seen[0].tick, 1u);
        CHECK_EQ(seen[0].text, std::string("C1M1A_Dialogue_SS1"));
        CHECK(seen[1].kind == game::EventKind::DialogueFinished);
        CHECK_EQ(seen[1].a, 1);
        CHECK_EQ(seen[1].b, -1);  // Ton des Abschlusseintrags, wie 0x1717
        CHECK_EQ(seen[1].text, std::string("C1M1A_Dialogue_SS1"));
        CHECK(!audio.voice().active());
        if (device) CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 1.0, 1e-6);  // Absenken zurück
    }
}

TEST("app: MissionAudio Dialog ohne Datei, zweiter Dialog ersetzt den ersten") {
    files::FileSystem fs(test::temp_dir("app_maudio_dlg2"));
    write_sounddef(fs, {});
    REQUIRE(fs.write_all(audio::effect_def(66)->path, pcm_wav(44100, 44100)));  // 1 s
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    game::EventQueue q;
    app::MissionAudio audio(snd, q, fs);
    audio.begin();
    uint64_t reader = q.next_seq();
    std::vector<std::pair<uint64_t, int>> finished;
    const mission::DialogueDef missing{14, 65, 908, -1, -1, 0};  // Datei fehlt: 3 s
    const mission::DialogueDef ss2{14, 66, 908, -1, -1, 0};
    for (uint64_t t = 1; t <= 300; ++t) {
        run_tick(q, audio, t, [&] {
            if (t == 1) audio.play_dialogue(1, "A", missing);
            if (t == 120) audio.play_dialogue(2, "B", missing);
            if (t == 130) audio.play_dialogue(3, "C", ss2);  // bricht B ab: B meldet nichts
        });
        q.read(reader, [&](const game::GameEvent& e) {
            if (e.kind == game::EventKind::DialogueFinished) finished.emplace_back(e.tick, e.a);
        });
    }
    REQUIRE(finished.size() == 2u);
    CHECK_EQ(finished[0].first, 98u);  // 90 Ticks (3 s) + 8
    CHECK_EQ(finished[0].second, 1);
    CHECK_EQ(finished[1].first, 130u + 37u);  // Deckkraft steht bei 1: 30 Ticks Ton + 8, der Starttick zählt mit
    CHECK_EQ(finished[1].second, 3);
    CHECK_EQ(audio.voice().interrupted_count(), 1u);
}

TEST("app: MissionAudio Ladegruppen, Musik und Ende") {
    files::FileSystem fs(test::temp_dir("app_maudio_end"));
    write_sounddef(fs, {});
    int in_group = 0;
    for (int id = 0; id < audio::kEffectCount; ++id) {
        if (!(audio::effect_def(id)->load_mask & 0x4000000u)) continue;
        REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(100, 22050)));
        ++in_group;
    }
    CHECK_EQ(in_group, 14);  // C1M1A: Sprachtöne 65 bis 78
    REQUIRE(fs.write_all(audio::music_def(10)->path, pcm_wav(44100, 44100, 2)));
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    game::EventQueue q;
    {
        app::MissionAudio audio(snd, q, fs);
        audio.begin();
        CHECK_EQ(audio.load_group(0x4000000u), 14);
        CHECK_EQ(audio.loaded_groups(), 0x4000000u);
        CHECK(audio.play_music(10));  // C1M1A: Level +0x74
        CHECK(snd.music_active(10));
        CHECK_EQ(audio.music_track(), 10);
        CHECK(!audio.play_music(-1));  // C3M2 (+0x74 = -1): nur alle Ströme zu
        CHECK(!snd.music_active(10));
        CHECK(audio.play_music(10));
        audio.play_dialogue(1, "SS1", kSS1);
        CHECK_EQ(audio.voice().active(), true);
        audio.end();  // Destroy
        CHECK(!snd.music_active(10));
        CHECK_EQ(audio.loaded_groups(), 0u);
        CHECK(!audio.voice().active());
        CHECK_EQ(audio.music_track(), -1);
        CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 1.0, 1e-6);
    }
    // Zerstörer ohne end(): Musik und Dialog enden ebenfalls.
    {
        app::MissionAudio audio(snd, q, fs);
        CHECK(audio.play_music(10));
        audio.play_dialogue(2, "SS2", kSS1);
    }
    CHECK(!snd.music_active(10));
    CHECK_EQ(snd.active_voices(), 0);
    snd.shutdown();
}

TEST("app: MissionAudio Debug-Befehl sounds") {
    files::FileSystem fs(test::temp_dir("app_maudio_dbg"));
    write_sounddef(fs, {});
    REQUIRE(fs.write_all(audio::effect_def(65)->path, pcm_wav(22050, 22050)));
    audio::SoundSystem snd;
    game::EventQueue q;
    app::MissionAudio audio(snd, q, fs);
    debug::Registry reg;
    audio.register_debug(reg);
    const debug::Handler* h = reg.find("sounds");
    REQUIRE(h != nullptr);
    auto run = [&] {
        debug::Output out;
        const debug::Outcome o = (*h)(debug::Args{}, out);
        CHECK(o.kind() == debug::Outcome::Kind::Done);
        return out.lines();
    };
    auto has = [](const std::vector<std::string>& lines, const std::string& s) {
        for (const std::string& l : lines)
            if (l == s) return true;
        return false;
    };
    std::vector<std::string> lines = run();
    CHECK(has(lines, "dialog: keiner"));
    CHECK(has(lines, "hörer: keiner"));
    CHECK(has(lines, "ladegruppen: 0x00000000"));
    CHECK(has(lines, "musik: keine"));
    CHECK(has(lines, "tonsystem: aus"));

    audio.begin();
    audio.update_listener(vec3{1, 2, 3}, mat4::look_at(vec3{1, 2, 3}, vec3{1, 12, 3}, vec3{0, 0, 1}));
    audio.load_group(0x4000000u);
    audio.play_dialogue(1, "C1M1A_Dialogue_SS1", kSS1);
    q.begin_tick(1);
    audio.tick();
    lines = run();
    CHECK(has(lines, "dialog: C1M1A_Dialogue_SS1"));
    CHECK(has(lines, "dialog_nummer: 1"));
    CHECK(has(lines, "dialog_zeile: 1/1"));
    CHECK(has(lines, "dialog_kopf: 14"));
    CHECK(has(lines, "dialog_ton: 65"));
    CHECK(has(lines, "dialog_beschriftung: line908"));
    CHECK(has(lines, "dialog_rest_ticks: 37"));
    CHECK(has(lines, "gedämpft: ja"));
    CHECK(has(lines, "effekte_letzter_tick: 0"));
    CHECK(has(lines, "hörer: pos 1.00,2.00,3.00 vorn 0.00,1.00,0.00 oben 0.00,0.00,1.00"));
    CHECK(has(lines, "ladegruppen: 0x04000000"));
    // Abmelden mit dem Objekt.
}

TEST("app: MissionAudio Dialoge von C1M1A (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    files::FileSystem fs(dir);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());  // Mischer ohne Gerät
    game::EventQueue q;
    app::MissionAudio audio(snd, q, fs);
    audio.begin();
    CHECK_EQ(audio.load_group(0x4000000u), 14);  // Create von C1M1A (0x4e6b20)
    CHECK(audio.play_music(10));                 // "C1M1A: Play battle music", Level +0x74
    uint64_t reader = q.next_seq();
    uint64_t tick = 0;
    for (int i = 0; i < 13; ++i) {
        const uint32_t at = 0x57a728 + static_cast<uint32_t>(i) * 24;
        const mission::DialogueDef def{exe.i32(at),      exe.i32(at + 4),  exe.i32(at + 8),
                                       exe.i32(at + 12), exe.i32(at + 16), exe.i32(at + 20)};
        const audio::EffectDef* fx = audio::effect_def(def.speech);
        REQUIRE(fx != nullptr);
        const auto bytes = fs.read_all(fx->path);
        REQUIRE(bytes.has_value());
        const auto len = audio::wav_speech_length(*bytes);
        REQUIRE(len.has_value());
        const int64_t expected = audio::speech_ticks(len->frames, len->rate) + 8;
        const uint64_t start = tick + 1;
        uint64_t finished = 0;
        for (int n = 0; n < 30 * 200 && finished == 0; ++n) {
            ++tick;
            run_tick(q, audio, tick, [&] {
                if (tick == start) audio.play_dialogue(i + 1, "C1M1A_Dialogue", def);
            });
            q.read(reader, [&](const game::GameEvent& e) {
                if (e.kind == game::EventKind::DialogueFinished) finished = e.tick;
            });
        }
        CHECK_EQ(static_cast<int64_t>(finished - start + 1), expected);
    }
    audio.end();
    snd.shutdown();
}
