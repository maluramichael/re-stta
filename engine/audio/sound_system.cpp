// Tonsystem (Schnittstelle in audio/sound_system.h; docs/engine/ton-video.md 3.2 bis 3.7, Paket T8).
//
// Zustand wie im Original, aber an einem Objekt statt in Globals:
//   Effekte    0x5ba074[812] Samples      -> effects (dekodierte Puffer, geteilt mit dem Mischer)
//              0x5b92b0[812] Zähler       -> counts (Höchstzahl, Spalte 5 der sounddef.txt)
//   Kanäle     0x5cdd60[56] zu 0x4c Byte  -> channels (Quelle je Index der VoiceId, wie handle & 0xfff)
//   Musik      0x5baeb0[30] Ströme, 0x5bae2c[30] Kanäle -> music
//   Lautstärken 0x5b92ac Master, 0x5b86d8 SFX, 0x5b9f64 Musik, 0x5b86dc Dialog
// Den Kanal wählt der Mischer (Raub nach Priorität, Annahme nach FMOD-3-Doku). Wie sound_sample_play_4f4910 nach
// FSOUND_PlaySoundAttrib sample_stop_4f4c70 auf den alten Eintrag desselben Index ruft, gibt claim() den vorigen
// Besitzer eines Index frei, bevor der neue eingetragen wird (Zähler sinkt, Musikplatz vergisst seine Stimme).
#include "audio/sound_system.h"

#include "audio/music_stream.h"
#include "audio/sound_def.h"
#include "audio/sound_tables.h"
#include "audio/wav.h"
#include "core/log.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <string>
#include <utility>

namespace restta::audio {

namespace {

namespace rlog = restta::log;

// 0x4f42d0: Schleifen bekommen Priorität 0xe6 statt Spalte 1.
constexpr int kLoopPriority = 230;
// Annahme (nicht gemessen): Vorgabepriorität von FSOUND_Sample_LoadWav nach FMOD-3-Doku. Sie bleibt bei allen
// Effekten ohne kModePositional stehen, weil 0x4f42d0 vor dem Setzen der Priorität zurückkehrt.
constexpr int kFmodDefaultPriority = 128;
constexpr int kPlasmaSequenceMusic = 127, kFortSequenceMusic = 159;
// Musik: Priorität und Grundlautstärke 255 (0x4f3ab0 setzt +0x0c und +0x10 der Musiktabelle).
constexpr int kMusicVolume = 255;
constexpr int kMusicPriority = 255;

// Klemme der Setzer 0x4f5620, 0x4f56a0, 0x4f5770, 0x4f5720 (FCOM gegen 0x55c324 = 0 und 0x55c30c = 1): unter 0 und
// NaN ergeben 0, über 1 ergibt 1.
float clamp_volume(float v) {
    if (!(v >= 0.0f)) return 0.0f;
    return v > 1.0f ? 1.0f : v;
}

// Priorität eines Effekts (sound_effect_load_4f42d0 0x4f42d0): nur mit kModePositional setzt das Original
// FSOUND_Sample_SetDefaults, dann Schleife 230, sonst Spalte 1 der sounddef.txt.
// ORIGINAL: Effekte ohne kModePositional behalten die Vorgabe von FMOD, Spalte 1 wirkt dort nicht (Test
// "audio: SoundSystem Priorität nur bei positionierten Effekten").
int effect_priority(uint32_t mode, const EffectParams& p) {
    if (!(mode & kModePositional)) return kFmodDefaultPriority;
    return (mode & kModeLoop) ? kLoopPriority : p.priority;
}

// Musikstrom mit Zähler der gelieferten Frames (music_frames). Liest nur im Ton-Thread; der Zähler ist atomar.
class CountingStream final : public StreamSource {
public:
    explicit CountingStream(std::shared_ptr<MusicStream> inner) : inner_(std::move(inner)) {}
    int rate() const override { return inner_->rate(); }
    int channels() const override { return inner_->channels(); }
    int read(int16_t* out, int max_frames) override {
        const int n = inner_->read(out, max_frames);
        if (n > 0) frames_.fetch_add(static_cast<uint64_t>(n), std::memory_order_relaxed);
        return n;
    }
    uint64_t frames() const { return frames_.load(std::memory_order_relaxed); }

private:
    std::shared_ptr<MusicStream> inner_;
    std::atomic<uint64_t> frames_{0};
};

enum class Owner : uint8_t { None, Effect, Music };

// Eintrag der Kanaltabelle 0x5cdd60 (nur die hier gebrauchten Felder: +0x00 Handle, +0x08 Quelle).
struct ChannelEntry {
    VoiceId id = kNoVoice;
    Owner owner = Owner::None;
    int source = -1;  // Effekt-ID bzw. Musikplatz
};

struct MusicSlot {
    VoiceId id = kNoVoice;                   // 0x5bae2c[i]
    std::shared_ptr<CountingStream> stream;  // 0x5baeb0[i]
};

// Fehlende Datei melden oder still übergehen (Sprachfassung, danach kommt der normale Pfad).
enum class IfMissing : uint8_t { Log, Quiet };

}  // namespace

struct SoundSystem::Impl {
    Mixer mixer;
    const files::FileSystem* fs = nullptr;
    SoundConfig config;
    SoundDefTable defs;
    bool ready = false;

    std::array<std::shared_ptr<const PcmBuffer>, kEffectCount> effects{};
    std::array<int, kEffectCount> counts{};
    std::array<ChannelEntry, kVoices> channels{};
    std::array<MusicSlot, kMusicSlots> music{};

    // Gruppenlautstärken wie gespeichert (0x4f3ab0 übernimmt die Optionen ungeklemmt, die Setzer klemmen).
    float sfx = 1.0f;
    float music_volume = 0.3f;
    bool no_music = false;
    float dialogue = 0.8f;
    float master_option = 1.0f;  // 0x5b92ac, Faktor in 0x4f5720

    // Teil von sample_stop_4f4c70 ohne FSOUND_StopSound: Eintrag frei, Zähler der Quelle herunter (nicht unter 0).
    void release_entry(int index) {
        ChannelEntry& e = channels[static_cast<size_t>(index)];
        if (e.owner == Owner::Effect && e.source >= 0 && e.source < kEffectCount) {
            int& c = counts[static_cast<size_t>(e.source)];
            c = c > 0 ? c - 1 : 0;
        } else if (e.owner == Owner::Music && e.source >= 0 && e.source < kMusicSlots) {
            MusicSlot& m = music[static_cast<size_t>(e.source)];
            if (m.id == e.id) m.id = kNoVoice;
        }
        e = ChannelEntry{};
    }

    // Neue Stimme eintragen; ein anderer Besitzer desselben Index (geraubt oder ausgelaufen, ohne dass update es
    // schon gesehen hat) wird vorher freigegeben, wie 0x4f4910 es mit sample_stop_4f4c70 tut.
    void claim(VoiceId id, Owner owner, int source) {
        const int index = voice_index(id);
        if (index < 0 || index >= kVoices) return;
        if (channels[static_cast<size_t>(index)].id != kNoVoice) release_entry(index);
        channels[static_cast<size_t>(index)] = ChannelEntry{id, owner, source};
    }

    // Datei lesen und ganz dekodieren; nullptr, wenn sie fehlt oder kaputt ist.
    std::shared_ptr<const PcmBuffer> decode(std::string_view path, IfMissing missing) const {
        auto bytes = fs->read_all(path);
        if (!bytes) {
            if (missing == IfMissing::Log) rlog::error("Ton: %.*s fehlt", static_cast<int>(path.size()), path.data());
            return nullptr;
        }
        Diagnostics diag;
        auto pcm = decode_wav(*bytes, &diag);
        for (const Diagnostic& d : diag)
            rlog::debug("Ton: %.*s: %s %s", static_cast<int>(path.size()), path.data(), d.code.c_str(), d.text.c_str());
        if (!pcm) {
            rlog::error("Ton: %.*s unbrauchbar: %s", static_cast<int>(path.size()), path.data(), pcm.error().c_str());
            return nullptr;
        }
        return std::make_shared<const PcmBuffer>(pcm.take());
    }

    void stop_entry(int index) {
        const ChannelEntry& e = channels[static_cast<size_t>(index)];
        if (e.id == kNoVoice) return;
        mixer.stop(e.id);
        release_entry(index);
    }

    bool load(int id);
    Channel play(int id, const vec3* pos, Bus bus = Bus::Sfx);
};

SoundSystem::SoundSystem() : impl_(std::make_unique<Impl>()) {}

SoundSystem::~SoundSystem() {
    shutdown();
}

Status SoundSystem::init(const files::FileSystem& fs, const SoundConfig& config, DeviceFormat device,
                         Diagnostics* diag) {
    shutdown();
    Impl& s = *impl_;
    // sound_init_4f3ab0: sounddef.txt lesen; fehlt sie oder ist sie kaputt, scheitert die Initialisierung (und mit
    // ihr game_init, Befund Welle 3 zu ton-video.md 3.3).
    auto defs = load_sounddef(fs, diag);
    if (!defs) return Error{"Ton: " + defs.error()};
    s.defs = defs.take();
    s.fs = &fs;
    s.config = config;
    s.effects = {};
    s.counts = {};
    s.channels = {};
    s.music = {};

    s.mixer.configure(device.rate, device.channels);
    // 0x4f3ab0 übernimmt die vier Lautstärken aus den Optionen (+0x28 bis +0x34) ohne Klemme.
    s.master_option = config.master;
    s.sfx = config.sfx;
    s.music_volume = config.music;
    s.dialogue = config.dialogue;
    s.mixer.set_bus_volume(Bus::Sfx, clamp_volume(s.sfx));
    s.no_music = config.no_music;
    s.mixer.set_bus_volume(Bus::Music, s.no_music ? 0.0f : clamp_volume(s.music_volume));
    s.mixer.set_bus_volume(Bus::Dialogue, clamp_volume(s.dialogue));
    s.mixer.set_bus_volume(Bus::Video, 1.0f);  // ton-video.md 3.9.4, Vorschlag 7.10
    // ORIGINAL: 0x4f3ab0 ruft FSOUND_SetSFXMasterVolume nicht; die Master-Option wirkt erst über die Blende
    // (set_master_fade, 0x4f5720). Bis dahin volle Lautstärke (Test "audio: SoundSystem Master nur über die Blende").
    s.mixer.set_master(1.0f);
    s.ready = true;
    rlog::info("Ton: sounddef.txt mit %d von %d Einträgen, Mischer %d Hz, %d Kanäle", s.defs.read_count, s.defs.size(),
               s.mixer.device_rate(), s.mixer.device_channels());
    return Ok{};
}

void SoundSystem::shutdown() {
    Impl& s = *impl_;
    if (!s.ready) return;
    music_stop_all();
    stop_all();
    s.mixer.stop_all();
    s.mixer.poll();
    s.effects = {};
    s.counts = {};
    s.channels = {};
    s.fs = nullptr;
    s.ready = false;
}

bool SoundSystem::ready() const {
    return impl_->ready;
}

Mixer& SoundSystem::mixer() {
    return impl_->mixer;
}

// Effekte

bool SoundSystem::Impl::load(int id) {
    // sound_effect_load_4f42d0 0x4f42d0.
    if (!ready) return false;
    const EffectDef* def = effect_def(id);
    if (!def) {
        // Original: bt_fatal bei id >= 812; eine negative id prüft es nicht (ABWEICHUNG: abgelehnt).
        rlog::error("Ton: Effekt %d außerhalb der Tabelle", id);
        return false;
    }
    auto& slot = effects[static_cast<size_t>(id)];
    if (slot) return true;
    // ton-video.md 2.5: zuerst die Sprachfassung, bei Fehlschlag der normale Pfad.
    if (wants_localized_sound(config.language_ext))
        slot = decode(localized_sound_path(def->path, config.language_ext), IfMissing::Quiet);
    if (!slot) slot = decode(def->path, IfMissing::Log);
    // Original: bt_fatal "Unable to load sound effect" (0x586b0c), ohne debuglog läuft das Spiel stumm weiter.
    return slot != nullptr;
}

bool SoundSystem::load_effect(int id) {
    return impl_->load(id);
}

int SoundSystem::load_effects(uint32_t mask) {
    const Impl& s = *impl_;
    if (!s.ready) return 0;
    int loaded = 0;
    for (int id = 0; id < kEffectCount; ++id) {
        if (!(effect_table()[static_cast<size_t>(id)].load_mask & mask)) continue;
        if (load_effect(id)) ++loaded;
    }
    return loaded;
}

void SoundSystem::free_effects(uint32_t mask) {
    Impl& s = *impl_;
    if (!s.ready) return;
    for (int id = 0; id < kEffectCount; ++id) {
        if (!(effect_table()[static_cast<size_t>(id)].load_mask & mask)) continue;
        if (!s.effects[static_cast<size_t>(id)]) continue;
        // Annahme nach FMOD-3-Doku: FSOUND_Sample_Free stoppt Kanäle, die das Sample spielen. Ohne das liefe eine
        // Schleife nach dem Freigeben endlos weiter (der Mischer hält den Puffer selbst).
        for (int i = 0; i < kVoices; ++i) {
            const ChannelEntry& e = s.channels[static_cast<size_t>(i)];
            if (e.owner == Owner::Effect && e.source == id) s.stop_entry(i);
        }
        s.effects[static_cast<size_t>(id)].reset();
    }
}

Channel SoundSystem::Impl::play(int id, const vec3* pos, Bus bus) {
    // sound_play_slot_plain_4f4870: Lautstärke SFX, Zähler 0x5b92b0[id] unter Spalte 5.
    if (!ready) return kNoChannel;
    const EffectDef* def = effect_def(id);
    if (!def) return kNoChannel;  // ABWEICHUNG: Original prüft id hier nicht
    auto& pcm = effects[static_cast<size_t>(id)];
    if (!pcm) {
        // ABWEICHUNG: Original bricht mit "Attempt to play an unopened sound" (0x586b88) ab und spielt nichts; hier
        // wird nachgeladen, damit ein Bildschirm ohne passende Ladegruppe nicht stumm bleibt.
        if (!load(id)) return kNoChannel;
    }
    const EffectParams& p = defs.at(id);
    int& count = counts[static_cast<size_t>(id)];
    if (count >= p.max_instances) return kNoChannel;

    VoiceStart v;
    v.pcm = pcm;
    v.bus = bus;
    v.volume = static_cast<float>(p.volume) / 255.0f;  // Grundlautstärke Spalte 2, Faktor (Bus) im Mischer
    v.priority = effect_priority(def->mode, p);
    v.loop = (def->mode & kModeLoop) != 0;
    // 0x4f4910 spielt mit Position 3D (x negiert für FMOD, hier nicht nötig, audio/spatial.h). Annahme: FMOD
    // ignoriert die Position bei Samples ohne FSOUND_HW3D; darum nur mit kModePositional räumlich.
    // Den Ausschluss nach Reichweite (Spalte 4) prüft das Original nur mit vorhandenem Hörer (0x4f0090); den Hörer
    // bekommt SoundSystem erst mit dem 3D-Teil einer späteren Welle.
    if (pos && (def->mode & kModePositional)) {
        v.positional = true;
        v.pos = *pos;
        v.min_distance = p.min_distance;
    }
    // Effects 127 and 159 are music pieces of two mission sequences (sounddef.txt: ..._SEQUENCE_MUSIC).
    if (no_music && (id == kPlasmaSequenceMusic || id == kFortSequenceMusic)) v.bus = Bus::Music;
    const VoiceId vid = mixer.start(v);
    if (vid == kNoVoice) return kNoChannel;
    claim(vid, Owner::Effect, id);
    ++count;
    return vid;
}

Channel SoundSystem::play(int id) {
    return impl_->play(id, nullptr);
}

Channel SoundSystem::play_dialogue(int id) {
    return impl_->play(id, nullptr, Bus::Dialogue);
}

Channel SoundSystem::play_at(int id, const vec3& pos) {
    return impl_->play(id, &pos);
}

void SoundSystem::stop(Channel channel) {
    // sample_stop_4f4c70. ABWEICHUNG: Das Original nimmt nur den Index und stoppt, was dort gerade läuft; hier muss
    // die Generation passen, ein alter Griff stoppt keinen fremden Ton.
    Impl& s = *impl_;
    const int index = voice_index(channel);
    if (index < 0 || index >= kVoices) return;
    const ChannelEntry& e = s.channels[static_cast<size_t>(index)];
    if (e.id != channel || e.owner != Owner::Effect) return;
    s.stop_entry(index);
}

void SoundSystem::stop_all() {
    // ORIGINAL: sample_stop_all_4f4d60 stoppt nur die 56 Einträge der Kanaltabelle, Musikströme laufen weiter (Test
    // "audio: SoundSystem stop_all lässt die Musik laufen").
    Impl& s = *impl_;
    for (int i = 0; i < kVoices; ++i)
        if (s.channels[static_cast<size_t>(i)].owner == Owner::Effect) s.stop_entry(i);
}

// Musik

bool SoundSystem::music_play(int track) {
    Impl& s = *impl_;
    if (!s.ready) return false;
    // ABWEICHUNG: Original prüft nur track < 0; über 29 läge der Platz hinter 0x5bae2c[30].
    if (track < 0 || track >= kMusicSlots) {
        rlog::error("Ton: Musikstück %d außerhalb der Tabelle", track);
        return false;
    }
    music_stop(track);  // sound_stream_play_4f5260 schließt vorher nur diesen Platz
    const MusicDef& def = *music_def(track);
    if (def.empty()) {
        rlog::error("Ton: Musikstück %d ohne Pfad", track);
        return false;
    }
    const uint32_t kind = def.stream_kind & 3u;
    if (kind != kStreamWav) {
        // 0x4f50f0: Stromart weder 1 noch 2 ist ein Fehler; MPEG (2) kommt in der Tabelle nicht vor.
        rlog::error("Ton: Musikstück %d, Stromart %u nicht unterstützt", track, kind);
        return false;
    }
    Diagnostics diag;
    auto data = load_music(*s.fs, def.path, &diag);
    for (const Diagnostic& d : diag) rlog::debug("Ton: Musik %d: %s %s", track, d.code.c_str(), d.text.c_str());
    if (!data) {
        rlog::error("Ton: Musikstück %d: %s", track, data.error().c_str());
        return false;
    }
    auto inner = std::make_shared<MusicStream>(data.take(), (def.mode & kModeLoop) != 0);
    auto counted = std::make_shared<CountingStream>(inner);
    // Stream_PlayAttrib mit (int)(255 * Musik), danach SetVolume(Musik * 255): Grundlautstärke 255, Faktor im Bus.
    VoiceStart v = music_voice(inner, kMusicVolume, kMusicPriority);
    v.stream = counted;
    const VoiceId vid = s.mixer.start(v);
    if (vid == kNoVoice) {
        rlog::error("Ton: Musikstück %d, kein Kanal frei", track);
        return false;
    }
    s.claim(vid, Owner::Music, track);
    MusicSlot& slot = s.music[static_cast<size_t>(track)];
    slot.id = vid;
    slot.stream = std::move(counted);
    return true;
}

void SoundSystem::music_stop(int track) {
    // sound_stream_close_4f51e0: Stream_Stop, Kanal -1, Stream_Close.
    Impl& s = *impl_;
    if (track < 0 || track >= kMusicSlots) return;
    MusicSlot& slot = s.music[static_cast<size_t>(track)];
    if (slot.id != kNoVoice) {
        const int index = voice_index(slot.id);
        s.mixer.stop(slot.id);
        if (index >= 0 && index < kVoices && s.channels[static_cast<size_t>(index)].id == slot.id)
            s.channels[static_cast<size_t>(index)] = ChannelEntry{};
    }
    slot = MusicSlot{};
}

void SoundSystem::music_stop_all() {
    for (int i = 0; i < kMusicSlots; ++i) music_stop(i);  // sound_stream_close_all_4f5230: alle 30
}

bool SoundSystem::music_active(int track) const {
    const Impl& s = *impl_;
    if (track < 0 || track >= kMusicSlots) return false;
    const MusicSlot& slot = s.music[static_cast<size_t>(track)];
    return slot.id != kNoVoice && s.mixer.playing(slot.id);
}

uint64_t SoundSystem::music_frames(int track) const {
    const Impl& s = *impl_;
    if (track < 0 || track >= kMusicSlots) return 0;
    const MusicSlot& slot = s.music[static_cast<size_t>(track)];
    return slot.stream ? slot.stream->frames() : 0;
}

// Lautstärken

float SoundSystem::set_sfx(float v) {
    // sound_set_volume_plain 0x4f5620: alle belegten Kanäle ohne Dialog-Bit, Grundlautstärke mal v (hier der Bus).
    Impl& s = *impl_;
    const float old = s.sfx;
    s.sfx = clamp_volume(v);
    s.mixer.set_bus_volume(Bus::Sfx, s.sfx);
    return old;
}

float SoundSystem::set_music(float v) {
    // sound_set_volume_channels 0x4f56a0: alle 30 Stromkanäle auf v * 255.
    Impl& s = *impl_;
    const float old = s.music_volume;
    s.music_volume = clamp_volume(v);
    s.mixer.set_bus_volume(Bus::Music, s.no_music ? 0.0f : s.music_volume);
    return old;
}

float SoundSystem::set_dialogue(float v) {
    // sound_set_volume_flag4 0x4f5770: Kanäle mit Dialog-Bit.
    Impl& s = *impl_;
    const float old = s.dialogue;
    s.dialogue = clamp_volume(v);
    s.mixer.set_bus_volume(Bus::Dialogue, s.dialogue);
    return old;
}

void SoundSystem::set_master_fade(float v) {
    // sound_set_sfx_master_volume_4f5720: FSOUND_SetSFXMasterVolume(klemme(v) * 0x5b92ac * 255).
    // Annahme: Die SFX-Master-Lautstärke von FMOD 3 wirkt auch auf die Musikströme; der Mischer wendet den Master auf
    // alle Busse an.
    Impl& s = *impl_;
    s.mixer.set_master(clamp_volume(clamp_volume(v) * s.master_option));
}

// Takt

void SoundSystem::update() {
    // ABWEICHUNG: Natürlich ausgelaufene Stimmen bemerkt im Original nur sound_3d_update_4f4df0 (Weltbild über
    // sound_listener_update_4f4f60 und Kamera-Bildschirm 0x52d700). Im Front End sinkt der Zähler 0x5b92b0 dort erst,
    // wenn derselbe Kanalindex wieder belegt oder gestoppt wird. Hier gibt jeder Tick ausgelaufene Stimmen frei, damit
    // eine fertige Instanz die Höchstzahl nicht blockiert (Test "audio: SoundSystem Zähler sinkt nach dem Ende").
    Impl& s = *impl_;
    for (const VoiceId id : s.mixer.take_ended()) {
        const int index = voice_index(id);
        if (index < 0 || index >= kVoices) continue;
        if (s.channels[static_cast<size_t>(index)].id == id) s.release_entry(index);
    }
}

int SoundSystem::active_voices() const {
    return impl_->mixer.active_voices();
}

}  // namespace restta::audio
