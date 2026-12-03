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
// Effekte zu Ereignissen: Welcher Effekt zu einem Schuss, Treffer oder Tod gehört, steht in den Daten der Waffen und
// Einheiten (Pakete w6-waffen, w6-einsatzeinheiten), nicht im Ereignis. Die Integration setzt dafür Regeln (Rules);
// ohne Regel bleibt das Ereignis stumm. Belegte Einzelheiten stehen am Code in mission_audio.cpp.
#pragma once

#include "audio/listener.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/voice.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/script.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

// Zeilen eines Sprechkopf-Ablaufs aus STTH_DEF (24 Byte = zwei Einträge zu 12 Byte, audio/voice.h): Zeile
// {head, speech, text_line} und Abschluss {unknown_0c, unknown_10, unknown_14}. Ist unknown_0c nicht -1, ist der
// zweite Eintrag eine weitere Zeile und der Ablauf endet ohne Abschlusseintrag (Wert -1).
std::vector<audio::SpeechLine> speech_lines(const mission::DialogueDef& def);

struct MissionAudioConfig {
    std::string language_ext = "eng";  // Endung der Locale (Sprachfassung der Töne, ton-video.md 2.5)
    int tick_rate = audio::kTickRate;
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
    void on_event(const game::GameEvent& e);
    std::optional<vec3> unit_position(game::units::UnitId id) const;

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
    debug::Registration reg_;
};

}  // namespace restta::app
