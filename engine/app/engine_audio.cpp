// Ton-Gerät und Tonsystem der Engine (app/engine.h, Startschritt Root): Gerät öffnen und schließen, Tonsystem am Gerät
// oder, bei der Videoaufnahme, ohne Gerät einstellen.
#include "app/engine.h"

#include "audio/sound_tables.h"
#include "core/log.h"
#include "core/tone.h"

#include <cstring>
#include <memory>
#include <string>

namespace restta::app {

namespace {

// Werte von sound_live_: der Ton-Thread rendert den Mischer nur, solange das Tonsystem bereit ist.
constexpr bool kSoundLive = true;
constexpr bool kSoundDown = false;

}  // namespace

void Engine::open_audio() {
    // Aufnahme: kein Gerät, den Mischer liest app/recorder.h je Tick. --nosound und --headless gelten dafür nicht.
    if (recorder_) {
        start_sound(kRecordAudioRate, 2);
        return;
    }
    // Ton-Gerät immer öffnen (Stille), Sinuston nur mit --tone. Kein Gerät ist kein Fehler: das Spiel läuft ohne Ton.
    // Beide Backends liefern Rate und Kanalzahl wie verlangt, nur die Puffergröße kann abweichen.
    // Schaufenster ohne -showcase-sound: wie kopflos ohne Gerät, damit der sichtbare Lauf dieselben Takte hat wie der
    // unsichtbare (Handbuch 31: sonst kein Ton).
    if (!command_line_.sound_enabled() || command_line_.headless || (showcase_ && !command_line_.showcase_sound)) {
        log::info("Ton aus (Startschalter)");
        return;
    }
    // Mischrate aus der Option +0x20 wie sound_init_4f3ab0, Stereo.
    platform::AudioSpec want;
    want.rate = audio::sound_rate_for_quality(settings_.options.sound_quality);
    auto tone = std::make_shared<SineTone>(440.0, want.rate);
    const int ch = want.channels;
    std::atomic<int>& left_frames = tone_frames_;
    std::atomic<bool>& live = sound_live_;
    audio::SoundSystem& sound = sound_;
    // Hintergrundmodus (13.45): mischen wie sonst, damit Zählungen und Logzeilen gleich bleiben, Ausgabe stumm.
    const bool silent = background_;
    // Bis SoundSystem::init den Mischer eingestellt hat (Mixer::configure), liefert der Rückruf Stille; danach rendert
    // er den Mischer. Mit --tone überdeckt der Sinus die ersten 0,5 s.
    if (!audio_.open(want, [tone, ch, silent, &left_frames, &live, &sound](int16_t* out, int frames) {
            if (live.load(std::memory_order_acquire)) {
                sound.mixer().render(out, frames);
            } else {
                std::memset(out, 0, static_cast<size_t>(frames) * ch * sizeof(int16_t));
            }
            const int left = left_frames.load();
            if (left > 0) {
                const int n = left < frames ? left : frames;
                tone->render(out, n, ch);
                left_frames -= n;
            }
            if (silent) std::memset(out, 0, static_cast<size_t>(frames) * ch * sizeof(int16_t));
        })) {
        return;
    }
    if (command_line_.tone) tone_frames_ = want.rate / 2;

    const platform::AudioSpec spec = audio_.spec();
    log::info("Ton: %d Hz, %d Kanäle%s", spec.rate, spec.channels, audio_.has_output() ? "" : ", stumm ohne Gerät");
    start_sound(spec.rate, spec.channels);
}

void Engine::start_sound(int rate, int channels) {
    audio::SoundConfig sc;
    sc.language_ext = std::string(game_data::language_ext(language_));
    sc.master = settings_.options.value_28;
    sc.sfx = settings_.options.volume_effects;
    sc.music = settings_.options.volume_music;
    sc.dialogue = settings_.options.volume_speech;
    sc.no_music = command_line_.no_music;
    if (sc.no_music) log::info("Musik aus (-showcase-nomusic)");
    if (recorder_) sc.master /= 2;  // Aufnahme: bei voller Lautstärke übersteuert der Mix (Musik plus Waffen)
    Diagnostics diag;
    const Status st = sound_.init(files_, sc, {rate, channels}, &diag);
    for (const Diagnostic& d : diag) log::warn("Ton, Zeile %d: %s (%s)", d.line, d.text.c_str(), d.code.c_str());
    if (!st) {
        // Original: game_init scheitert ohne sounddef.txt. ABWEICHUNG: weiter ohne Tonsystem (Gerät bleibt still).
        log::error("Tonsystem: %s, weiter ohne Ton", st.error().c_str());
        return;
    }
    sound_live_.store(kSoundLive, std::memory_order_release);
    // Die Effekte des Front Ends (Ladegruppe 8) lädt seit Welle 6 der Front-End-Task selbst beim Anlegen von 0x22 und
    // gibt sie beim Beenden frei (w6-oberflaeche, sound_table_597c80_by_mask_4f4550(8), 0x52aef9); das Vorladen hier
    // entfällt (Integration Welle 6: sonst zweimal geladen und nach dem Freigeben des Front Ends nicht mehr gezählt).
    log::info("Tonsystem: %d Hz, %d Kanäle, gestartet", rate, channels);
}

void Engine::close_audio() {
    // Erst das Gerät (danach ruft der Ton-Thread nichts mehr), dann das Tonsystem (architektur.md 6, w4-ton).
    if (sound_live_) {
        for (int track = 0; track < 30; ++track) {
            if (!sound_.music_active(track)) continue;
            log::info("Musik %d: %llu Frames geliefert", track,
                      static_cast<unsigned long long>(sound_.music_frames(track)));
        }
    }
    if (audio_.is_open()) log::info("Ton: %u Underruns", audio_.underruns());
    audio_.close();
    sound_live_.store(kSoundDown, std::memory_order_release);
    if (sound_.ready()) sound_.shutdown();
}

}  // namespace restta::app
