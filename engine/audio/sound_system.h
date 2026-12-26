// Tonsystem im Spielthread: Regeln des Originals über dem Mischer (docs/engine/ton-video.md 3.2 bis 3.7, 4.2 Skizze
// sound_system.h, 4.3; Arbeitspaket T8). Erster Umfang für Meilenstein 4: Effekte laden und abspielen (Knopfklick),
// Musik der Musiktabelle, Lautstärken. Sprache, 3D-Hörer und Ende-Empfänger kommen additiv in späteren Wellen dazu.
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-ton (audio/sound_system.cpp, Exe-Tabellen
// audio/sound_tables.h/.cpp: Effekttabelle 0x597c78, Musiktabelle 0x59e218, Sprachgruppen 0x5a3398).
//
// Threads (architektur.md 6): Alles hier läuft im Spielthread. Der Ton-Thread der Plattform ruft nur
// mixer().render; die Engine öffnet platform::AudioDevice und gibt dessen Rate und Kanäle an init.
#pragma once

#include "audio/mixer.h"
#include "core/files.h"
#include "core/math.h"
#include "core/result.h"

#include <cstdint>
#include <memory>
#include <string>

namespace restta::audio {

// Kanal wie im Original: Index 0..kVoices-1 der Kanaltabelle 0x5cdd60 mit Generation (VoiceId des Mischers).
using Channel = VoiceId;
inline constexpr Channel kNoChannel = kNoVoice;

struct SoundConfig {
    // Sprachendung der Locale (eng, ger, ...). Ungleich eng wird zuerst <name>_<ext>.wav versucht (ton-video.md 2.5).
    std::string language_ext = "eng";
    // Lautstärken aus den Optionen (+0x28 Master, +0x2c SFX, +0x30 Musik, +0x34 Dialog; ton-video.md 3.7).
    float master = 1.0f;
    float sfx = 1.0f;
    float music = 0.3f;
    float dialogue = 0.8f;
    bool no_music =
        false;  // music bus stays silent whatever the options say; the streams still run (-showcase-nomusic)
};

// Rate (Hz) und Kanäle des geöffneten Tongeräts (Mixer::configure).
struct DeviceFormat {
    int rate = 44100;
    int channels = 2;
};

class SoundSystem {
public:
    SoundSystem();
    ~SoundSystem();
    SoundSystem(const SoundSystem&) = delete;
    SoundSystem& operator=(const SoundSystem&) = delete;
    SoundSystem(SoundSystem&&) = delete;
    SoundSystem& operator=(SoundSystem&&) = delete;

    // Liest sound/sounddef.txt (audio/sound_def.h), verbindet sie mit den Exe-Tabellen und stellt den Mischer auf
    // Rate und Kanäle des geöffneten Geräts (Mixer::configure, bevor das Gerät rendert). Error: sounddef.txt fehlt oder
    // ist unbrauchbar (Original: game_init scheitert, Befund Welle 3 zu ton-video.md 3.3).
    Status init(const files::FileSystem& fs, const SoundConfig& config, DeviceFormat device,
                Diagnostics* diag = nullptr);
    // Alle Stimmen stoppen, Puffer frei. Danach nur noch init.
    void shutdown();
    bool ready() const;

    // Für den Rückruf des Ton-Geräts (Ton-Thread): nur mixer().render aufrufen.
    Mixer& mixer();

    // Effekte
    // Lädt Effekt id (0..811) über die Dateischicht und dekodiert ihn ganz (sound_load 0x4f42d0). false: Datei fehlt
    // oder kaputt (Log), der Effekt bleibt stumm.
    bool load_effect(int id);
    // Alle Effekte, deren Ladegruppen-Maske (Tabelle +0x08) ein Bit mit mask teilt (0x4f4550 bzw. 0x4f4590).
    // Rückgabe: Zahl der danach geladenen Effekte.
    int load_effects(uint32_t mask);
    void free_effects(uint32_t mask);
    // Abspielen ohne Position (2D) bzw. an pos; lädt bei Bedarf. kNoChannel: stumm, nicht geladen, Höchstzahl
    // erreicht oder kein Platz.
    Channel play(int id);
    Channel play_at(int id, const vec3& pos);
    Channel play_dialogue(int id);  // sound_play_dialogue_4f4c30: play() on the dialogue volume
    void stop(Channel channel);
    void stop_all();  // 0x4f4d60

    // Musik
    // Stück track der Musiktabelle (sound_stream_play_4f5260): schließt vorher nur diesen Platz, Schleife nach dem
    // Modus-Bit 2 der Tabelle, Lautstärke über den Bus Musik. false: Datei fehlt oder kaputt (Log).
    bool music_play(int track);
    void music_stop(int track);  // sound_stream_close_4f51e0
    void music_stop_all();       // sound_stream_close_all_4f5230
    bool music_active(int track) const;
    // Vom Strom des Platzes track bisher gelieferte Frames (Rate der Datei), 0 ohne Strom. Für Log und Tests; der
    // Zähler läuft im Ton-Thread und ist aus dem Spielthread lesbar (Ergänzung w4-ton, additiv).
    uint64_t music_frames(int track) const;

    // Lautstärken (geben den alten Wert zurück)
    float set_sfx(float v);         // sound_set_volume_plain 0x4f5620
    float set_music(float v);       // sound_set_volume_channels 0x4f56a0
    float set_dialogue(float v);    // sound_set_volume_flag4 0x4f5770
    void set_master_fade(float v);  // sound_set_sfx_master_volume_4f5720 (Blende)

    // Je Tick: Rückmeldungen des Mischers abholen (Mixer::poll, take_ended) und Kanaltabelle nachführen.
    void update();
    int active_voices() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::audio
