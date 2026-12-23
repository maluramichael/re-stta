// Ton des Einsatzes (Paket w6-ton-einsatz; docs/engine/ton-video.md 3.3 bis 3.7, oberflaeche.md 3.8): Ladegruppen,
// Musik, Sprechkopf-Dialoge der Missionssteuerung, 3D-Hörer an der Kamera und die Brücke von Ereignissen des Einsatzes
// (game/events.h) zu Effekten an der Lage.
//
// Belegt am Original (Nachbau src/re/game/text_4e.cpp, c1m1a_message_4e6b20 0x4e6b20; ebenso C1M1D 0x4eb210):
// - Create eines Missionsskripts: sound_init_block_4f4f40 (Hörerzustand zurück), sound_table_597c80_by_mask_4f4550
//   mit der Ladegruppe des Skripts (C1M1A 0x4000000: die 14 Sprachtöne 65 bis 78, C1M1D 0x20000000), Logzeile
//   "C1M1A: Play battle music" (0x57aedc) und sound_stream_close_then_play_field_74_4f2330 (alle Ströme zu, dann Stück
//   aus Level +0x74; C1M1A: 10).
// - Destroy: eigenen Ton stoppen, sample_free_by_mask_4f4590 mit derselben Maske, sound_stream_close_all_4f5230.
// - Dialoge: send_1713_530c70(Sprechkopf, STTH_DEF); Ende als Nachricht 0x1717 an das Skript (Logzeile
//   "C1M1A: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)." 0x57ace0). Ablauf in audio/voice.h.
//
// Phasen (architektur.md 3 und 14, Verbindungen 2):
// - Ladeschritt des Einsatzes bzw. Create des Skripts: begin(), load_group(maske), play_music(stück).
// - Phase Input nach der Kamera: update_listener(CameraView::eye, CameraView::world_to_view).
// - Phase D (Missionssteuerung): play_dialogue und play_effect als Umsetzung von ScriptHost; DialogueStarted geht
//   sofort in die Warteschlange.
// - Phase E: tick() liest die Ereignisse des Ticks (Effekte), schreitet den Sprechkopf fort und legt
//   DialogueFinished ab; das Skript liest es im nächsten Tick in Phase D.
// - Ende des Einsatzes: end() (oder der Zerstörer).
//
// Zeit (Karte 3472, Entscheidung 13.76): Mit MissionAudioConfig::time zählt allein die Zeitquelle der Schleife; die
// Stelle der Musik und der laufenden Sprachzeile ist der Abstand in Ticks seit ihrem Start (music_seconds,
// speech_seconds). Bei einem Sprung richtet sich der Ton neu aus:
//   Szenenwechsel  Musik von vorn; ein laufender Dialog beginnt von vorn (Kopf und Ton). Nichts geht verloren, auch
//                  kein Dialog aus dem Create des Skripts.
//   Laden          Der alte Stand ist weg: Dialog ohne Ende-Meldung ab, Töne der Waffen und Einheiten aus, alte
//                  Ereignisse ungelesen, Hörer zurück, Musik von vorn.
//   Überspringen   Der Sprechkopf läuft um die übersprungenen Ticks weiter (mit Ende-Meldungen). Der Rest der dann
//                  laufenden Zeile bleibt stumm, weil eine Stimme nicht spulen kann; die nächste Zeile passt wieder.
//                  Musik von vorn, Töne der Waffen und Einheiten aus.
// Im Zeitraffer läuft das Gerät nicht schneller mit; sein Ende meldet die Schleife als Überspringen.
// Steht die Welt (Ticks ohne tick(): Einblende nach dem Laden, Pause), hat das Gerät weitergespielt: ein noch nicht
// gelaufener Dialog beginnt beim nächsten tick() neu, ein laufender lässt den Rest der Zeile stumm.
//
// Effekte zu Ereignissen (seit w7-hud-ton): Ohne eigene Regel gelten die Regeln des Originals aus dem Klassencode der
// Exe (Tabellen und Belege in mission_audio.cpp): Schuss und Treffer der Smart Rifle (Klasse 0xa0) und des
// Leichtgewehrs (0x9c), Fehlschuss der Smart Rifle, Tod je Bug-Klasse, Schrei und Verwundungsruf der Soldaten über die
// Sprachgruppe ihres Gesichts (sound_say_for_unit_4f53c0, Tabelle 0x592488 +0x10). Eine gesetzte Regel (Rules) ersetzt
// die des Originals für ihre Ereignisart (Tests, spätere Feinheiten). Zufall der Varianten über set_rng.
// Der Kanal einer Waffe bzw. die Stimme einer Einheit gilt als belegt, solange Mixer::playing ihn meldet; ausgelaufene
// Stimmen gibt erst SoundSystem::update frei (je Tick in app/engine.cpp). Ohne diesen Takt bliebe jeder Kanal belegt.
#pragma once

#include "app/speed.h"
#include "audio/listener.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/voice.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/math.h"
#include "core/random.h"
#include "core/time_source.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

// Regeln des Originals als Exe-Tabelle (Entscheidung 13.1; Werte und Fundstellen in mission_audio.cpp, Datentest jeder
// Zeile in tests/app/test_mission_audio.cpp gegen die Exe). Ein Ton ist base + rand() % count.
struct SoundPick {
    int32_t base = -1;            // Effekt-ID (0x597c78)
    int32_t count = 1;            // Zahl der Varianten
    uint32_t base_at = 0;         // Adresse des Operanden (push imm32, add reg,imm32) im Code
    uint32_t count_at = 0;        // Adresse von mov ecx,N bzw. and eax,0x8000000X; 0 bei einer Variante
    bool count_from_and = false;  // count_at ist and eax,0x8000000X (count = X + 1)
};
// Tod je Bug-Klasse (Typkatalog +0x04): Klassencode der Bugs spielt beim Sterben base + rand() % count an der Lage.
struct DeathSound {
    int32_t class_id = 0;
    uint32_t handler = 0;  // Nachrichtenfunktion der Klasse (Beleg)
    SoundPick pick;
    uint32_t extra_at[2] = {0, 0};  // Arbeiter: weitere push-Operanden der Sprungtabelle (0x232, 0x233)
};
std::span<const DeathSound> death_sounds();
const DeathSound* death_sound(int32_t class_id);
// Smart Rifle (Klasse 0xa0, entry_a0_message_468f70) und Leichtgewehr (0x9c, entry_9c_message_462c80).
struct RifleSounds {
    SoundPick smart_hit;     // Treffer: Moritaloop 718 + rand() % 5 an der Mündung
    SoundPick smart_plasma;  // Treffer auf Typ 21 (Plasma-Bug): 578 + rand() % 3 an der Mündung
    SoundPick smart_armour;  // Treffer auf Typ 22 oder 25 (Rhino, Tanker): Querschläger 757 + rand() % 4 am Ziel
    SoundPick smart_miss;    // Fehlschuss (0x80): Querschläger 757 + rand() % 4 am Zielpunkt
    SoundPick beam_hit;      // Leichtgewehr: 725 an der Waffe, solange kein Ton der Waffe läuft
    int32_t plasma_type = 21, rhino_type = 22, tanker_type = 25;
    float beam_stop_seconds = 0.3f;  // 0x55c320: Ton der Waffe aus, wenn so lange kein Treffer kam
};
const RifleSounds& rifle_sounds();
inline constexpr int32_t kSmartRifleClass = 0xa0;
// Explosion des Cherrybombers (Klasse 0xa8, entry_a8_message_45bb50): Ton 0x27f beim Anlegen.
inline constexpr int32_t kExplosionClass = 0xa8;
inline constexpr int kExplosionSound = 0x27f;
inline constexpr int32_t kLightRifleClass = 0x9c;
// Rufe der Soldaten (unit_voice_event_42c190 über sound_say_for_unit_4f53c0): Eintrag der Sprachgruppe des Gesichts.
inline constexpr int kScreamEntry = 0x30;  // Fall 0x8000: 0x30 + rand() % 10 (Mscream1..10 bzw. Fscream)
inline constexpr int kScreamVariants = 10;
inline constexpr int kScreamChance = 10;    // low_health_notify_42c760: rand() % 100 < 10 bei Gesundheit < 0
inline constexpr int kWoundEntry = 0xe;     // Fall 8: 0xe + rand() % 2
inline constexpr float kWoundRatio = 0.2f;  // 0x55c32c: erstes Unterschreiten von Gesundheit / Höchstwert

// Zeilen eines Sprechkopf-Ablaufs aus STTH_DEF (24 Byte = zwei Einträge zu 12 Byte, audio/voice.h): Zeile
// {head, speech, text_line} und Abschluss {unknown_0c, unknown_10, unknown_14}. Ist unknown_0c nicht -1, ist der
// zweite Eintrag eine weitere Zeile und der Ablauf endet ohne Abschlusseintrag (Wert -1).
std::vector<audio::SpeechLine> speech_lines(const mission::DialogueDef& def);

struct MissionAudioConfig {
    std::string language_ext = "eng";  // Endung der Locale (Sprachfassung der Töne, ton-video.md 2.5)
    int tick_rate = audio::kTickRate;
    // Die eine Zeitquelle der Schleife (siehe Kopf); sie muss länger leben als MissionAudio. nullptr (Prüfläufe ohne
    // Schleife): MissionAudio zählt seine Aufrufe von tick() selbst, Sprünge gibt es dann nicht.
    TimeSource* time = nullptr;
};

class MissionAudio {
public:
    // Effekt-ID (0x597c78) zu einem Ereignis oder -1 für keinen.
    using EffectRule = std::function<int(const game::GameEvent& e)>;
    struct Rules {
        EffectRule weapon_fired;    // WeaponFired: Lage pos (Mündung)
        EffectRule projectile_hit;  // ProjectileHit: Lage pos
        EffectRule unit_killed;     // UnitKilled: Lage der Einheit (UnitList), sonst pos
        EffectRule order_issued;    // OrderIssued: Lage der Einheit; ORIGINAL ohne Ruf, siehe mission_audio.cpp
    };

    MissionAudio(audio::SoundSystem& sound, game::EventQueue& events, const files::FileSystem& fs,
                 MissionAudioConfig config = {});
    ~MissionAudio();
    MissionAudio(const MissionAudio&) = delete;
    MissionAudio& operator=(const MissionAudio&) = delete;

    void set_rules(Rules rules) { rules_ = std::move(rules); }
    // Einheiten für die Lage von UnitKilled und OrderIssued (nullptr: pos des Ereignisses).
    void set_units(const game::units::UnitList* units) { units_ = units; }

    // ---------------------------------------------------------------- Ergänzung w7-hud-ton
    // Zufall für die Wahl der Varianten (rand() % n im Klassencode) und die Rufe (rand() % 100 < 10). nullptr: immer
    // die erste Variante, keine Rufe. ABWEICHUNG: Das Original zieht aus demselben rand() wie die Spielregeln; die
    // Engine gibt dem Ton einen eigenen MsvcRand, damit Ton an oder aus den Ablauf nicht ändert (Vorschlag an die
    // Integration: eigene Instanz mit der Saat des Einsatzes).
    void set_rng(MsvcRand* rng) { rng_ = rng; }
    // Gesicht (Index in game::units::face_table(), Soldat +0x84) einer Einheit des Strike-Teams; -1 ohne. Aus dem
    // Gesicht folgt die Sprachgruppe (FaceEntry::voice_group) für Schrei und Verwundungsruf.
    using FaceFn = std::function<int(const game::units::Unit& unit)>;
    void set_face_source(FaceFn fn) { face_of_ = std::move(fn); }
    // Zähler je Ereignisart der Regeln (für "sounds" und Tests).
    enum class Cue : uint8_t { Shot, Miss, Death, Scream, Wound, Order, Hit, Count };
    struct CueCount {
        uint64_t requested = 0;  // Regel hat einen Ton gewählt
        uint64_t played = 0;     // Kanal gestartet
        uint64_t culled = 0;     // nach Reichweite ausgeschlossen
        uint64_t busy = 0;       // nicht gestartet, weil der Kanal der Waffe bzw. die Stimme der Einheit noch läuft
    };
    const CueCount& cue(Cue c) const { return cues_[static_cast<size_t>(c)]; }
    // Zuletzt von einer Regel gewählter Ton (Effekt-ID bzw. 1000 · Gruppe + Eintrag bei Rufen), -1 ohne.
    int last_cue_sound() const { return last_cue_sound_; }

    // ---------------------------------------------------------------- Lebenslauf
    // Create des Skripts: Hörerzustand zurück (sound_init_block_4f4f40), Ereignisse ab jetzt lesen.
    void begin();
    // Destroy: Dialog abbrechen (ohne Ende-Meldung), Sprache frei, Ladegruppen frei (sample_free_by_mask_4f4590),
    // alle Musikströme zu (sound_stream_close_all_4f5230). Mehrfacher Aufruf schadet nicht.
    void end();
    // Ladegruppe laden (sound_table_597c80_by_mask_4f4550) und für end() merken. Rückgabe: Zahl der geladenen
    // Effekte (SoundSystem::load_effects).
    int load_group(uint32_t mask);
    uint32_t loaded_groups() const { return groups_; }

    // ---------------------------------------------------------------- Musik
    // Wie sound_stream_close_then_play_field_74_4f2330: alle Ströme zu, dann Stück track. track < 0: nur zu (Level
    // +0x74 ist bei C3M2 -1). false: kein Stück läuft danach.
    bool play_music(int track);
    int music_track() const { return music_; }

    // ---------------------------------------------------------------- Umsetzung von ScriptHost
    // Sprechkopf (send_1713_530c70); ein laufender Dialog endet ohne DialogueFinished (ORIGINAL, audio/voice.h).
    // Legt DialogueStarted (a = number, text = name) sofort ab.
    void play_dialogue(int number, std::string_view name, const mission::DialogueDef& def);
    // Effekt 2D bzw. an der Lage (sound_play_slot_plain_4f4870): mit Hörer und Reichweite (Spalte 4) über dem
    // Abstand nicht gespielt (audio::culled). kNoChannel: nicht gespielt.
    audio::Channel play_effect(int effect, std::optional<vec3> position = std::nullopt);
    // Radio voice in 2D (sound_say_channel_4f5350), entry of a group of the voice table.
    void play_voice(int group, int entry);
    // Schleife an einer bewegten Quelle (Triebwerk des Luftschlags): beginnt in Hörweite, folgt der Lage und endet
    // außerhalb oder ohne Lage. channel ist die Rückgabe des letzten Aufrufs, am Anfang kNoChannel.
    audio::Channel follow_effect(audio::Channel channel, int effect, std::optional<vec3> position);

    // ---------------------------------------------------------------- Takt
    // Phase Input nach der Kamera: Hörer setzen (sound_listener_update_4f4f60) und an den Mischer geben.
    void update_listener(const vec3& eye, const mat4& world_to_view);
    // Phase E: Ereignisse zu Effekten, Sprechkopf ein Tick, DialogueFinished (a = number, b = Wert des Abschlusses,
    // text = name).
    void tick();

    // ---------------------------------------------------------------- Zustand
    const audio::Voice& voice() const { return *voice_; }
    const audio::ListenerTracker& listener() const { return listener_; }
    int effects_last_tick() const { return last_.played; }      // gestartete Effekte im letzten Tick
    int requests_last_tick() const { return last_.requested; }  // angeforderte (auch stumme)
    int culled_last_tick() const { return last_.culled; }       // nach Reichweite ausgeschlossen
    uint64_t effects_total() const { return effects_total_; }
    uint64_t ticks() const { return ticks_; }

    // Stelle laut Zeitquelle in Sekunden: seit dem Start des laufenden Musikstücks bzw. der laufenden Sprachzeile.
    // Leer ohne Musik bzw. ohne hörbare Zeile (kein Dialog oder nach einem Überspringen stumm).
    std::optional<double> music_seconds() const;
    std::optional<double> speech_seconds() const;
    uint64_t jumps_handled() const { return jumps_handled_; }

    // Debug-Befehl "sounds" (docs/engine.md, Debug-Schnittstelle, nur lesend nach 13.13). Der Konstruktor meldet ihn
    // an, wenn debug::active() gesetzt ist; Tests rufen register_debug mit einem eigenen Register.
    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct Counts {
        int requested = 0;
        int played = 0;
        int culled = 0;
    };
    void on_event(const std::vector<game::GameEvent>& batch, size_t index);
    std::optional<vec3> unit_position(game::units::UnitId id) const;
    // Zeit: Stand der Zeitquelle (ohne Quelle die eigenen Aufrufe) und Sekunden seit einem Tick.
    uint64_t now_tick() const;
    double seconds_since(uint64_t from) const;
    void on_jump(const TimeSource& time, JumpReason why);
    void advance_voice();  // ein Tick Sprechkopf mit Ende-Meldung und Startpunkt der nächsten Zeile
    void line_started();
    void restart_dialogue();  // laufender Ablauf von vorn (Kopf und Ton)
    void mute_line();         // Ton der laufenden Zeile ab, der Kopf läuft weiter
    void resume_after_standstill();
    void stop_effects();  // Dauertöne der Waffen und Rufe der Einheiten
    // Regeln des Originals (mission_audio.cpp).
    int pick(int base, int count);
    audio::Channel cue_effect(Cue c, int effect, std::optional<vec3> pos);
    void original_weapon(const std::vector<game::GameEvent>& batch, size_t index);
    void original_death(const game::GameEvent& e);
    void original_wound(const game::GameEvent& e);
    void say(Cue c, const game::units::Unit& u, int entry);
    void beam_tick();
    std::shared_ptr<const audio::PcmBuffer> voice_pcm(int group, int entry);

    MsvcRand* rng_ = nullptr;
    FaceFn face_of_;
    std::array<CueCount, static_cast<size_t>(Cue::Count)> cues_{};
    int last_cue_sound_ = -1;
    struct WeaponSound {
        audio::Channel channel = audio::kNoChannel;  // Smart Rifle +0x168, Leichtgewehr +0x48
        uint64_t last_hit_tick = 0;                  // Leichtgewehr +0x34 (Zeit seit dem letzten Treffer)
        bool beam = false;
    };
    std::map<uint64_t, WeaponSound> weapon_sounds_;                       // Schlüssel: Einheit · 8 + Waffenplatz
    std::map<game::units::UnitId, audio::Channel> unit_voices_;           // Stimme je Einheit (+0x37 der Steuerung)
    std::map<game::units::UnitId, bool> wounded_;                         // Verwundungsruf gemeldet (+0x2c Bit 0x800)
    std::map<int, std::shared_ptr<const audio::PcmBuffer>> voice_cache_;  // 1000 · Gruppe + Eintrag
    std::map<int, bool> voice_tried_;

    audio::SoundSystem& sound_;
    game::EventQueue& events_;
    const files::FileSystem& fs_;
    MissionAudioConfig config_;
    std::unique_ptr<audio::SoundDefTable> defs_;
    std::unique_ptr<audio::SoundSystemSpeech> speech_;
    std::unique_ptr<audio::Voice> voice_;
    audio::ListenerTracker listener_;
    Rules rules_;
    const game::units::UnitList* units_ = nullptr;
    uint64_t cursor_ = 0;
    uint32_t groups_ = 0;
    int music_ = -1;
    Counts current_, last_;
    uint64_t effects_total_ = 0;
    uint64_t ticks_ = 0;
    // Zeit (13.76)
    mission::DialogueDef dialogue_{};  // laufender Ablauf, für den Neustart beim Szenenwechsel
    uint64_t music_since_ = 0;         // Tick, in dem das laufende Stück begann
    uint64_t line_since_ = 0;          // Tick, in dem die laufende Sprachzeile begann
    int line_ = -1;                    // Voice::line_index() dieser Zeile
    bool line_silent_ = false;         // nach Überspringen oder Stillstand: Rest der Zeile ohne Ton
    uint64_t seen_tick_ = 0;           // Stand beim letzten tick(), Beginn einer Lücke (Überspringen, Stillstand)
    uint64_t jumps_handled_ = 0;
    debug::Registration reg_;
    JumpSubscription jump_;  // zuletzt: meldet sich vor allem anderen ab
};

}  // namespace restta::app
