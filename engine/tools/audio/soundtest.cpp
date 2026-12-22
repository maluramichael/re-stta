// restta_soundtest: spielt Menümusik oder einen Effekt über audio::SoundSystem am Ton-Gerät der Plattform
// (Paket w4-ton, docs/engine/ton-video.md 4.3). Log: exe_dir() + restta_soundtest.log.
//
// Aufruf: restta_soundtest [--music N] [--effect ID] [--seconds S] [--quality Q] [--data DIR] [--background]
//   --music N      Stück N der Musiktabelle (Vorgabe 6, "Genric theme": das Hauptmenü entry_23_message_529c00
//                  0x529c00 spielt es beim Anlegen über sound_stream_play_4f5260); -1 ohne Musik
//   --effect ID    zusätzlich Effekt ID einmal spielen (z.B. 0x37 oder 55, Klick des Hauptmenüs über 0x52b500)
//   --seconds S    Laufzeit in Sekunden (Vorgabe 3)
//   --quality Q    Option +0x20: 0, 1 oder 2 (Mischrate wie sound_init_4f3ab0, Vorgabe 1 = 44100 Hz)
//   --data DIR     Spielordner (Vorgabe: Arbeitsverzeichnis)
//   --background   für automatische Läufe; das Werkzeug öffnet ohnehin kein Fenster
//
// Log: geöffnetes Format des Geräts, je Sekunde die aktiven Stimmen und die vom Musikstrom gelieferten Frames, Ende.
// Exit 0, wenn Gerät und Tonsystem bereit sind, Musik bzw. Effekt starten und (mit Musik) die Frames des Stroms
// steigen; 1 bei Fehlern, 2 ohne Ton-Gerät.
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "core/files.h"
#include "core/log.h"
#include "platform/platform.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace audio = restta::audio;

struct Options {
    int music = audio::kMainMenuMusic;
    int effect = -1;
    double seconds = 3.0;
    int quality = 1;
    std::string data;
    bool background = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        const bool more = i + 1 < argc;
        if (!std::strcmp(a, "--music") && more)
            o.music = static_cast<int>(std::strtol(argv[++i], nullptr, 0));
        else if (!std::strcmp(a, "--effect") && more)
            o.effect = static_cast<int>(std::strtol(argv[++i], nullptr, 0));
        else if (!std::strcmp(a, "--seconds") && more)
            o.seconds = std::atof(argv[++i]);
        else if (!std::strcmp(a, "--quality") && more)
            o.quality = std::atoi(argv[++i]);
        else if (!std::strcmp(a, "--data") && more)
            o.data = argv[++i];
        else if (!std::strcmp(a, "--background"))
            o.background = true;
        else
            rlog::warn("Unbekanntes Argument: %s", a);
    }
    if (!(o.seconds > 0.0)) o.seconds = 1.0;
    if (o.data.empty()) o.data = pf::current_dir();
    return o;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_soundtest.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_soundtest: Musik %d, Effekt %d, %.1f s, Qualität %d, Spielordner %s%s", opt.music, opt.effect,
               opt.seconds, opt.quality, opt.data.c_str(), opt.background ? ", Hintergrund" : "");

    const restta::files::FileSystem fs(opt.data);
    audio::SoundSystem sound;  // Mischer besteht ab hier, mixer() ist vor init gültig
    std::atomic<bool> live{false};
    std::atomic<uint64_t> device_frames{0};

    // Das Gerät startet sofort. Bis init den Mischer auf das geöffnete Format gestellt hat, liefert der Rückruf
    // Stille (Mixer::configure nur, solange render nicht läuft).
    pf::AudioSpec wanted;
    wanted.rate = audio::sound_rate_for_quality(opt.quality);
    wanted.channels = 2;
    wanted.buffer_frames = 1024;
    pf::AudioDevice device;
    const bool opened = device.open(wanted, [&](int16_t* out, int frames) {
        if (live.load(std::memory_order_acquire)) {
            sound.mixer().render(out, frames);
        } else {
            std::memset(out, 0, sizeof(int16_t) * static_cast<size_t>(frames) * 2u);
        }
        device_frames.fetch_add(static_cast<uint64_t>(frames), std::memory_order_relaxed);
    });
    if (!opened) {
        rlog::error("Ton-Gerät: nicht geöffnet (%d Hz, stereo)", wanted.rate);
        rlog::close();
        return 2;
    }
    const pf::AudioSpec spec = device.spec();
    rlog::info("Ton-Gerät: geöffnet mit %d Hz, %d Kanäle, %d Frames je Puffer", spec.rate, spec.channels,
               spec.buffer_frames);
    if (spec.channels != 2) {
        // Der Rückruf oben füllt stereo; das Backend öffnet immer, was verlangt wurde (1 oder 2).
        rlog::error("Ton-Gerät: %d Kanäle statt 2", spec.channels);
        device.close();
        rlog::close();
        return 1;
    }

    restta::Diagnostics diag;
    const audio::SoundConfig config;
    const restta::Status st = sound.init(fs, config, spec.rate, spec.channels, &diag);
    for (const restta::Diagnostic& d : diag)
        rlog::warn("sounddef.txt Zeile %d: %s %s", d.line, d.code.c_str(), d.text.c_str());
    if (!st) {
        rlog::error("SoundSystem::init: %s", st.error().c_str());
        device.close();
        rlog::close();
        return 1;
    }
    live.store(true, std::memory_order_release);

    bool ok = true;
    if (opt.music >= 0) {
        if (sound.music_play(opt.music)) {
            const audio::MusicDef* def = audio::music_def(opt.music);
            rlog::info("Musik %d gestartet: %.*s", opt.music, static_cast<int>(def->path.size()), def->path.data());
        } else {
            rlog::error("Musik %d: Start fehlgeschlagen", opt.music);
            ok = false;
        }
    }
    if (opt.effect >= 0) {
        const audio::Channel ch = sound.play(opt.effect);
        rlog::info("Effekt %d: Kanal %d (Index %d)", opt.effect, ch, audio::voice_index(ch));
        if (ch == audio::kNoChannel) ok = false;
    }

    // Takt wie die Logik (30 Hz): update holt Ende-Meldungen ab; je Sekunde eine Logzeile.
    const double start = pf::now_seconds();
    double next_report = 1.0;
    int max_voices = 0;
    uint64_t first_frames = 0, last_frames = 0;
    for (;;) {
        sound.update();
        const double t = pf::now_seconds() - start;
        const int voices = sound.active_voices();
        if (voices > max_voices) max_voices = voices;
        if (t >= next_report || t >= opt.seconds) {
            const uint64_t frames = opt.music >= 0 ? sound.music_frames(opt.music) : 0;
            if (next_report <= 1.0) first_frames = frames;
            last_frames = frames;
            rlog::info("t=%.1f s: %d aktive Stimmen, Musikstrom %llu Frames%s, Gerät %llu Frames", t, voices,
                       static_cast<unsigned long long>(frames),
                       opt.music >= 0 && sound.music_active(opt.music) ? " (läuft)" : "",
                       static_cast<unsigned long long>(device_frames.load(std::memory_order_relaxed)));
            next_report += 1.0;
        }
        if (t >= opt.seconds) break;
        pf::sleep_ms(33);
    }

    if (opt.music >= 0 && (last_frames <= first_frames || first_frames <= 0)) {
        rlog::error("Musikstrom: Frames steigen nicht (%llu, dann %llu)", static_cast<unsigned long long>(first_frames),
                    static_cast<unsigned long long>(last_frames));
        ok = false;
    }
    if (max_voices < 1) {
        rlog::error("keine aktive Stimme");
        ok = false;
    }

    // Reihenfolge: erst das Gerät (kein render mehr), dann das Tonsystem.
    device.close();
    live.store(false, std::memory_order_release);
    sound.shutdown();
    rlog::info("Ende: höchstens %d aktive Stimmen, Musikstrom %llu Frames, Ergebnis %s", max_voices,
               static_cast<unsigned long long>(last_frames), ok ? "ok" : "FEHLER");
    rlog::close();
    return ok ? 0 : 1;
}
