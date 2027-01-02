// Ton des Einsatzes (app/mission_audio.h): Ereignisse zu Effekten über das Tonsystem ohne Gerät (wie
// tests/audio/test_sound_system.cpp), Dialog mit DialogueStarted und DialogueFinished nach der richtigen Zahl Ticks,
// Ladegruppen, Musik, Debug-Befehl "sounds"; mit RESTTA_DATA die Dialoge von C1M1A.
#include "exe_image.h"
#include "test.h"

#include "app/mission_audio.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "audio/voice.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/preset_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>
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
void put_tag(std::vector<uint8_t>& b, const char* t) {
    b.insert(b.end(), t, t + 4);
}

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

// Erster Tick von "Ereignisse zu Effekten": Schuss, hörbarer Treffer und Ereignisse ohne Regel.
void push_effect_events(game::EventQueue& q) {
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
    q.push(game::EventKind::OrderIssued, 7);                           // keine Regel: stumm
    q.push(game::EventKind::SelectionChanged, game::units::kNoUnit, game::units::kNoUnit, 1);
}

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
    const bool all_found = shot >= 0 && hit >= 0 && death >= 0;
    REQUIRE(all_found);
    write_sounddef(fs, {{hit, Col{50.0f}}});
    for (const int id : {shot, hit, death}) REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(40000, 44100)));
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());
    game::EventQueue q;
    const game::units::UnitList units;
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

    run_tick(q, audio, 1, [&] { push_effect_events(q); });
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
        if (device) REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());  // Mischer ohne Ausgabegerät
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
    REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());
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

TEST("app: MissionAudio sequence sample replaces music and only the beacon channel stops") {
    files::FileSystem fs(test::temp_dir("app_maudio_beacon"));
    write_sounddef(fs, {});
    REQUIRE(fs.write_all(audio::music_def(10)->path, pcm_wav(44100, 44100, 2)));
    for (const int id : {0x9e, 0x9f, 0x31f}) REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(100, 22050)));
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());
    game::EventQueue q;
    app::MissionAudio mission(snd, q, fs);
    mission.begin();
    REQUIRE(mission.play_music(10));
    run_tick(q, mission, 1, [&] { q.push({.kind = game::EventKind::SequenceSample, .a = 0x9f}); });
    CHECK(!snd.music_active(10));
    CHECK_EQ(mission.music_track(), -1);
    CHECK(!mission.voice().active());
    CHECK_EQ(snd.active_voices(), 1);
    uint64_t tick = 1;
    for (const int id : {0x9e, 0x31f}) {
        const auto other = snd.play(id);
        REQUIRE(other != audio::kNoChannel);
        run_tick(q, mission, ++tick, [&] { q.push({.kind = game::EventKind::BeaconSound, .a = id}); });
        CHECK_EQ(snd.active_voices(), 3);
        run_tick(q, mission, ++tick, [&] { q.push({.kind = game::EventKind::BeaconSound, .a = -1}); });
        CHECK_EQ(snd.active_voices(), 2);
        CHECK(snd.mixer().playing(other));
        snd.stop(other);
    }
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
    REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());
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
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    files::FileSystem fs(test::temp_dir("app_maudio_dbg"));
    write_sounddef(fs, {});
    REQUIRE(fs.write_all(audio::effect_def(65)->path, pcm_wav(22050, 22050)));
    audio::SoundSystem snd;
    game::EventQueue q;
    app::MissionAudio audio(snd, q, fs);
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
    const files::FileSystem fs(dir);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());  // Mischer ohne Gerät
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

// w7-hud-ton: Regeln

namespace {

// Typ mit der Klasse cls aus dem Typkatalog (erster Treffer), -1 ohne.
int type_of_class(int32_t cls) {
    const auto t = game::units::type_table();
    for (size_t i = 0; i < t.size(); ++i)
        if (t[i].class_id == cls) return static_cast<int>(i);
    return -1;
}

struct RuleRig {
    files::FileSystem fs;
    audio::SoundSystem snd;
    game::EventQueue q;
    game::units::UnitList units;
    std::unique_ptr<app::MissionAudio> audio;
    uint64_t tick = 0;
    explicit RuleRig(const char* name) : fs(test::temp_dir(name)) {
        write_sounddef(fs, {});
        for (int id = 0; id < audio::kEffectCount; ++id) {
            const audio::EffectDef* d = audio::effect_def(id);
            const bool wanted = (id >= 551 && id <= 563) || (id >= 578 && id <= 580) || (id >= 595 && id <= 612) ||
                                (id >= 622 && id <= 680) || (id >= 718 && id <= 760);
            if (wanted && !fs.read_all(d->path)) REQUIRE(fs.write_all(d->path, pcm_wav(4410, 44100)));
        }
        for (const int e : {0xe, 0xf, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39}) {
            const std::string_view p = audio::voice_path(0, e);
            if (!p.empty() && !fs.read_all(p)) REQUIRE(fs.write_all(p, pcm_wav(4410, 44100)));
        }
        REQUIRE(snd.init(fs, audio::SoundConfig{}, {44100, 2}).ok());  // Mischer ohne Gerät: Stimmen laufen bis stop
        audio = std::make_unique<app::MissionAudio>(snd, q, fs);
        audio->set_units(&units);
        audio->begin();
    }
    ~RuleRig() { snd.shutdown(); }
    RuleRig(const RuleRig&) = delete;
    RuleRig& operator=(const RuleRig&) = delete;
    RuleRig(RuleRig&&) = delete;
    RuleRig& operator=(RuleRig&&) = delete;
    game::units::UnitId add(int type, game::units::UnitKind kind, vec3 pos, int slot = -1) {
        game::units::Unit u;
        u.type = static_cast<game::units::TypeId>(type);
        u.kind = kind;
        u.position = pos;
        u.platoon_slot = slot;
        u.max_health = 10.0f;
        u.health = 10.0f;
        return units.add(u);
    }
    template <typename Fn>
    void step(Fn&& fn) {
        ++tick;
        run_tick(q, *audio, tick, fn);
    }
    void fire(game::units::UnitId shooter, int weapon_type, vec3 muzzle) {
        game::GameEvent f;
        f.kind = game::EventKind::WeaponFired;
        f.unit = shooter;
        f.a = 0;
        f.b = weapon_type;
        f.pos = muzzle;
        q.push(f);
    }
    // Ein Tick: Schuss aus (0.5, 0, 1) und Treffer auf target an at.
    void shot_hits(game::units::UnitId shooter, int weapon_type, game::units::UnitId target, vec3 at) {
        step([&] {
            fire(shooter, weapon_type, {0.5f, 0, 1});
            damage(target, shooter, at);
        });
    }
    void damage(game::units::UnitId target, game::units::UnitId shooter, vec3 at) {
        game::GameEvent d;
        d.kind = game::EventKind::UnitDamaged;
        d.unit = target;
        d.other = shooter;
        d.value = 1.0f;
        d.pos = at;
        q.push(d);
    }
    void kill(game::units::UnitId victim) {
        game::GameEvent k;
        k.kind = game::EventKind::UnitKilled;
        k.unit = victim;
        k.a = units.find(victim)->type;
        k.pos = units.find(victim)->position;
        q.push(k);
    }
};

}  // namespace

TEST("app: MissionAudio Regeln Smart Rifle: Treffer je Zieltyp, Kanal belegt, Fehlschuss") {
    RuleRig r("app_maudio_rifle");
    using Cue = app::MissionAudio::Cue;
    const int rifle = type_of_class(app::kSmartRifleClass);
    REQUIRE(rifle >= 0);
    const auto shooter = r.add(1, game::units::UnitKind::Soldier, {0, 0, 0}, 0);
    const auto warrior = r.add(26, game::units::UnitKind::Bug, {10, 0, 0});
    const auto plasma = r.add(21, game::units::UnitKind::Bug, {0, 10, 0});
    const auto rhino = r.add(22, game::units::UnitKind::Bug, {0, -10, 0});
    // Treffer auf einen Warrior: Moritaloop 718 (ohne Zufall die erste Variante) an der Mündung.
    r.shot_hits(shooter, rifle, warrior, {10, 0, 1});
    CHECK_EQ(r.audio->cue(Cue::Shot).played, 1u);
    CHECK_EQ(r.audio->last_cue_sound(), 718);
    CHECK_EQ(r.audio->effects_last_tick(), 1);
    // Zweiter Treffer, solange der Ton der Waffe läuft (Mischer ohne Gerät): belegt (+0x168 != -1).
    r.shot_hits(shooter, rifle, warrior, {10, 0, 1});
    CHECK_EQ(r.audio->cue(Cue::Shot).played, 1u);
    CHECK_EQ(r.audio->cue(Cue::Shot).busy, 1u);
    r.snd.stop_all();
    // Plasma-Bug: plashit 578; Rhino: ricochet 757 am Treffpunkt.
    r.shot_hits(shooter, rifle, plasma, {0, 10, 1});
    CHECK_EQ(r.audio->last_cue_sound(), 578);
    r.snd.stop_all();
    r.shot_hits(shooter, rifle, rhino, {0, -10, 1});
    CHECK_EQ(r.audio->last_cue_sound(), 757);
    CHECK_EQ(r.audio->cue(Cue::Shot).played, 3u);
    // Fehlschuss (kein UnitDamaged): Querschläger, auch wenn der Kanal der Waffe belegt ist.
    r.units.find(shooter)->target = warrior;
    r.step([&] { r.fire(shooter, rifle, {0.5f, 0, 1}); });
    CHECK_EQ(r.audio->cue(Cue::Miss).played, 1u);
    CHECK_EQ(r.audio->last_cue_sound(), 757);
    // Mit Zufall: Varianten im Bereich der Tabelle.
    MsvcRand rng(7);
    r.audio->set_rng(&rng);
    for (int i = 0; i < 20; ++i) {
        r.snd.stop_all();
        r.shot_hits(shooter, rifle, warrior, {10, 0, 1});
        CHECK(r.audio->last_cue_sound() >= 718 && r.audio->last_cue_sound() <= 722);
    }
    // Andere Waffenklassen bleiben stumm.
    const uint64_t before = r.audio->cue(Cue::Shot).requested;
    r.step([&] {
        r.fire(shooter, type_of_class(0xa6), {0, 0, 0});
        r.damage(warrior, shooter, {10, 0, 1});
    });
    CHECK_EQ(r.audio->cue(Cue::Shot).requested, before);
    r.audio->end();
}

TEST("app: MissionAudio Regeln Leichtgewehr: Ton bis 0,3 s ohne Treffer") {
    RuleRig r("app_maudio_beam");
    using Cue = app::MissionAudio::Cue;
    const int beam = type_of_class(app::kLightRifleClass);
    REQUIRE(beam >= 0);
    const auto shooter = r.add(1, game::units::UnitKind::Soldier, {0, 0, 0}, 0);
    const auto target = r.add(26, game::units::UnitKind::Bug, {10, 0, 0});
    for (int i = 0; i < 5; ++i)
        r.step([&] {
            r.fire(shooter, beam, {0.5f, 0, 1});
            r.damage(target, shooter, {10, 0, 1});
        });
    CHECK_EQ(r.audio->cue(Cue::Shot).played, 1u);  // nur der erste Treffer startet den Ton (+0x48)
    CHECK_EQ(r.audio->cue(Cue::Shot).busy, 4u);
    CHECK_EQ(r.audio->last_cue_sound(), 725);
    CHECK_EQ(r.snd.active_voices(), 1);
    // 9 Ticks ohne Treffer (0,3 s): läuft noch; im zehnten über 0,3 s: aus.
    for (int i = 0; i < 9; ++i) r.step([] {});
    CHECK_EQ(r.snd.active_voices(), 1);
    r.step([] {});
    CHECK_EQ(r.snd.active_voices(), 0);
    // Fehlschuss des Leichtgewehrs: kein Ton.
    r.step([&] { r.fire(shooter, beam, {0.5f, 0, 1}); });
    CHECK_EQ(r.audio->cue(Cue::Shot).requested, 1u);
    CHECK_EQ(r.audio->cue(Cue::Miss).requested, 0u);
}

TEST("app: MissionAudio Regeln Tod je Bug-Klasse") {
    RuleRig r("app_maudio_death");
    using Cue = app::MissionAudio::Cue;
    const auto warrior = r.add(26, game::units::UnitKind::Bug, {10, 0, 0});  // Klasse 146 = 0x92
    const auto worker = r.add(27, game::units::UnitKind::Bug, {20, 0, 0});   // 147 = 0x93
    const auto hopper = r.add(19, game::units::UnitKind::Bug, {30, 0, 0});   // 145 = 0x91: ohne Ton
    r.step([&] { r.kill(warrior); });
    CHECK_EQ(r.audio->last_cue_sound(), 551);
    r.step([&] { r.kill(worker); });
    CHECK_EQ(r.audio->last_cue_sound(), 561);
    r.step([&] { r.kill(hopper); });
    CHECK_EQ(r.audio->cue(Cue::Death).requested, 2u);
    CHECK_EQ(r.audio->cue(Cue::Death).played, 2u);
    // Mit Zufall: Warrior 551 bis 555.
    MsvcRand rng(3);
    r.audio->set_rng(&rng);
    for (int i = 0; i < 12; ++i) {
        r.step([&] { r.kill(warrior); });
        CHECK(r.audio->last_cue_sound() >= 551 && r.audio->last_cue_sound() <= 555);
    }
    // Eigene Regel ersetzt die des Originals.
    app::MissionAudio::Rules own;
    own.unit_killed = [](const game::GameEvent&) { return -1; };
    r.audio->set_rules(own);
    const uint64_t before = r.audio->cue(Cue::Death).requested;
    r.step([&] { r.kill(warrior); });
    CHECK_EQ(r.audio->cue(Cue::Death).requested, before);
}

TEST("app: MissionAudio Regeln Schrei und Verwundungsruf über die Sprachgruppe des Gesichts") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    RuleRig r("app_maudio_say");
    using Cue = app::MissionAudio::Cue;
    // Ohne Gesicht und ohne Zufall: keine Rufe.
    const auto s0 = r.add(1, game::units::UnitKind::Soldier, {0, 0, 0}, 0);
    r.units.find(s0)->health = 1.0f;
    r.step([&] { r.damage(s0, game::units::kNoUnit, {}); });
    CHECK_EQ(r.audio->cue(Cue::Wound).requested, 0u);
    // Gesicht 2 (Gruppe 0): Verwundungsruf 0xe beim ersten Unterschreiten von 0,2, danach nicht mehr.
    r.audio->set_face_source([](const game::units::Unit& u) { return u.platoon_slot >= 0 ? 2 : -1; });
    REQUIRE(game::units::face_table()[2].voice_group == 0);
    r.step([&] { r.damage(s0, game::units::kNoUnit, {}); });
    CHECK_EQ(r.audio->cue(Cue::Wound).played, 1u);
    CHECK_EQ(r.audio->last_cue_sound(), 0 * 1000 + 0xe);
    r.snd.stop_all();
    r.step([&] { r.damage(s0, game::units::kNoUnit, {}); });
    CHECK_EQ(r.audio->cue(Cue::Wound).requested, 1u);
    // Schrei: 10 % je Tod (rand() % 100 < 10), dann 0x30 + rand() % 10; nur mit Gesicht und freier Stimme.
    MsvcRand rng(11), expect(11);
    r.audio->set_rng(&rng);
    int expected = 0;
    const int soldier_type = 1;
    const auto types = game::units::type_table();
    const bool soldier_has_death = app::death_sound(types[soldier_type].class_id) != nullptr;
    REQUIRE(!soldier_has_death);
    for (int i = 0; i < 200; ++i) {
        const auto s = r.add(soldier_type, game::units::UnitKind::Soldier, {0, 0, 0}, i % 21);
        if (expect.next() % 100 < 10) {
            ++expected;
            const int entry = 0x30 + expect.next() % 10;
            r.step([&] { r.kill(s); });
            CHECK_EQ(r.audio->last_cue_sound(), entry);
        } else {
            r.step([&] { r.kill(s); });
        }
    }
    CHECK(expected > 5 && expected < 40);
    CHECK_EQ(r.audio->cue(Cue::Scream).played, static_cast<uint64_t>(expected));
    // Zähler im Debug-Befehl.
    r.audio->register_debug(reg);
    debug::Output out;
    (void)(*reg.find("sounds"))(debug::Args{}, out);
    const std::string want = "zähler_schrei: angefordert " + std::to_string(expected) + ", gespielt " +
                             std::to_string(expected) + ", ausgeschlossen 0, belegt 0";
    bool found = false;
    for (const std::string& l : out.lines()) found = found || l == want;
    CHECK(found);
}

TEST("app: MissionAudio Regeln gegen die Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    auto check_pick = [&](const app::SoundPick& p) {
        CHECK_EQ(exe.u32(p.base_at), static_cast<uint32_t>(p.base));
        if (p.count_at) {
            const uint32_t v = exe.u32(p.count_at);
            if (p.count_from_and)
                CHECK_EQ(v, 0x80000000u | static_cast<uint32_t>(p.count - 1));
            else
                CHECK_EQ(v, static_cast<uint32_t>(p.count));
        } else {
            CHECK_EQ(p.count, 1);
        }
    };
    const auto types = game::units::type_table();
    for (const app::DeathSound& d : app::death_sounds()) {
        check_pick(d.pick);
        for (int k = 0; k < d.pick.count; ++k) {
            const std::string_view path = audio::effect_def(d.pick.base + k)->path;
            CHECK(path.find("die") != std::string_view::npos);
        }
        // Es gibt einen Bug-Typ dieser Klasse.
        CHECK(std::any_of(types.begin(), types.end(), [&](const auto& t) { return t.class_id == d.class_id; }));
    }
    const app::DeathSound* worker = app::death_sound(0x93);
    REQUIRE(worker != nullptr);
    CHECK_EQ(exe.u32(worker->extra_at[0]), 0x232u);
    CHECK_EQ(exe.u32(worker->extra_at[1]), 0x233u);
    const app::RifleSounds& r = app::rifle_sounds();
    check_pick(r.smart_hit);
    check_pick(r.smart_plasma);
    check_pick(r.smart_armour);
    check_pick(r.smart_miss);
    check_pick(r.beam_hit);
    // Zieltypen: sub ebp,0x15 (0x469722), dec ebp, sub ebp,3 (0x46972a).
    CHECK_EQ(static_cast<int>(exe.bytes(0x469724, 1)[0]), r.plasma_type);
    CHECK_EQ(static_cast<int>(exe.bytes(0x46972c, 1)[0]) + r.rhino_type, r.tanker_type);
    CHECK_NEAR(exe.f32(0x55c320), r.beam_stop_seconds, 0.0);
    CHECK_NEAR(exe.f32(0x55c32c), app::kWoundRatio, 0.0);
    CHECK(audio::voice_path(0, app::kScreamEntry).find("scream") != std::string_view::npos);
    CHECK(audio::voice_path(1, app::kScreamEntry + 9).find("scream") != std::string_view::npos);
}
