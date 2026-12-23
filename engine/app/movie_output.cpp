// Engine-Seite des Filmbildschirms (Kopf in movie_output.h, Paket w7-film).
//
// start öffnet video::MoviePlayer, legt eine Streaming-Textur "movie:<Pfad>" an und startet den Tonstrom als Stimme im
// Mischer; tick rückt die Zeit vor und lädt neue Bilder hoch; draw zeichnet schwarzen Grund und das Bild; stop beendet
// Stimme und Textur.
//
// Belege am Original:
//   Platzierung: Der Filmbildschirm 0x52d1a0 legt den Rahmen "movieplayer" (0x58cf58) aus Interface/Interface.b2d an
//     (640 x 480, sechs Bilder auf loada.ppm bis loade.ppm, alle schwarz) und übergibt ihn mit Flag 8 an
//     SPPD_CreateVideoFrame (video_stream_open_10015250). video_frame_update_10015580 bildet das Hüllrechteck aller
//     Bilder des Rahmens (0, 0, 640, 480) und kopiert das Videobild mit video_frame_blit_entry_10014cb0 mittig hinein,
//     Maßstab 1, weil fit = Bit 2 der Flags 8 = 0 ist. Also: schwarzer Grund 640 x 480, Bild 1:1 mittig (Hasbro y 0,
//     Bluetongue y 68, Starship Troopers y 112).
//   Ton: DirectShow spielt den Ton über den Standard-Renderer (AMMSF_ADDDEFAULTRENDERER), unabhängig von den
//     Lautstärken des Spiels (ton-video.md 3.8); hier Bus Video mit 1,0 (ton-video.md 3.9.4, SoundSystem setzt den Bus
//     auf 1,0), Lautstärke der Stimme 1,0, Priorität 255 (darf nicht geraubt werden).
//   ABWEICHUNG: Der Master des Mischers (Blende der Bildschirmverwaltung, set_master_fade) wirkt auch auf den Bus
//     Video; im Original berührt die Blende nur FMOD, nicht DirectShow. Folge: Ton der Filme blendet mit dem Bild
//     ein und aus (0,4 s). Ändern ginge nur im Mischer (Wunsch im Bericht).
//   Ende: Am Ende des Videostroms stoppt 0x10015800 Bild und Ton; das letzte Bild bleibt in der Textur stehen, bis der
//     Bildschirm schließt. Darum gibt tick false und stoppt die Stimme, die Textur bleibt bis stop.
//
// Zeit (Karte 3472, 13.76): Mit Zeitquelle gilt Filmzeit = base + seconds_since(anchor): anchor ist der Tick von
// start(), base die Filmzeit beim letzten Sprung. Der Ton läuft im Gerät in echter Zeit ab Start der Stimme; er und das
// Bild zählen also ab demselben Tick. Nach einem Sprung wird nur neu verankert (der Film selbst springt nicht).
//
// Debug-Befehl "movie" (nur lesen, Entscheidung 13.13): datei, bild, bilder, zeit, laeuft, fertig, tonframes, fehler;
// nach dem Ende bleiben die Werte des letzten Films stehen.
// ABWEICHUNG von der üblichen Anmeldung über debug::Registration: Die Engine hält DebugConsole hinter
// EngineMovieOutput (app/engine.h, debug_ nach movies_), zerstört also das Register zuerst. Abgemeldet wird darum nur,
// solange debug::active() noch dasselbe Register ist (DebugConsole setzt es im Destruktor auf nullptr).
#include "app/movie_output.h"

#include "app/speed.h"
#include "core/debug_commands.h"
#include "core/log.h"
#include "video/movie_player.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace restta::app {

namespace {

constexpr float kScreenW = 640.0f;  // Rahmen "movieplayer" in Interface/Interface.b2d (D= 640 480)
constexpr float kScreenH = 480.0f;
constexpr ui::Argb kBlack = 0xff000000u;
constexpr ui::Argb kWhite = 0xffffffffu;

}  // namespace

struct EngineMovieOutput::Impl {
    const files::FileSystem* fs = nullptr;
    gfx::TextureRegistry* textures = nullptr;
    audio::SoundSystem* sound = nullptr;

    std::optional<video::MoviePlayer> player;
    std::string path;
    gfx::TextureId texture = gfx::kNoTexture;
    bool uploaded = false;  // Textur hat ein Bild (vorher ist ihr Inhalt undefiniert)
    float u_max = 1.0f, v_max = 1.0f;
    audio::VoiceId voice = audio::kNoVoice;
    uint64_t discarded = 0;        // ohne Stimme selbst gelesene Tonframes
    std::vector<int16_t> scratch;  // Puffer dafür
    bool running = false;
    int starts = 0;  // Zähler für eindeutige Texturnamen

    // Zeitquelle (set_time_source): Filmzeit = base + seconds_since(anchor).
    TimeSource* time = nullptr;
    uint64_t anchor = 0;
    double base = 0.0;
    JumpSubscription jump;

    void anchor_now() {
        if (!time) return;
        anchor = time->tick();
        base = player ? player->time() : 0.0;
    }

    // Stand für den Debug-Befehl, bleibt nach dem Ende stehen.
    struct Stats {
        std::string path;
        int frame = -1;
        int frames = 0;
        double time = 0.0;
        bool running = false;
        bool finished = false;
        uint64_t audio_frames = 0;
        int errors = 0;
    } stats;

    debug::Registry* debug_registry = nullptr;
    debug::Registry::Handle debug_handle = 0;

    void snapshot() {
        if (!player) return;
        stats.frame = player->frame_index();
        stats.frames = player->info().frame_count;
        stats.time = player->time();
        stats.finished = player->finished();
        stats.audio_frames = player->audio_frames_queued();
        stats.errors = player->decode_errors();
        stats.running = running;
    }

    bool name_taken(const std::string& name) const {
        const std::string key = gfx::texture_key(name);
        for (gfx::TextureId id = 1; id <= textures->size(); ++id) {
            const gfx::TextureInfo* e = textures->info(id);
            if (e && gfx::texture_key(e->name) == key) return true;
        }
        return false;
    }

    // Streaming-Textur des laufenden Films. create_streaming lehnt vergebene Namen ab, und unload lässt den Namen
    // stehen; ein zweiter Start desselben Films (Hauptmenü, Knopf Movies) bekommt darum "movie:<Pfad>#n".
    void create_texture(int width, int height) {
        std::string name = "movie:" + path;
        for (int n = 2; name_taken(name) && n < 1000; ++n) name = "movie:" + path + "#" + std::to_string(n);
        texture = textures->create_streaming(name, width, height);
        if (texture == gfx::kNoTexture) {
            log::warn("Film %s: keine Streaming-Textur %dx%d, ohne Bild", path.c_str(), width, height);
            return;
        }
        if (const gfx::TextureInfo* e = textures->info(texture)) {
            u_max = e->u_max;
            v_max = e->v_max;
        }
    }

    void free_texture() {
        if (texture == gfx::kNoTexture) return;
        // Nur die eigene Textur freigeben: Nach purge wären Kennungen neu vergeben.
        const gfx::TextureInfo* e = textures ? textures->info(texture) : nullptr;
        if (e && e->streaming && e->state == gfx::TextureState::Ready) textures->unload(texture);
        texture = gfx::kNoTexture;
        uploaded = false;
    }

    // Ends the voice and logs what reached the mixer: the proof that a film is audible in the real game flow (a
    // silent film has no line, or peak 0).
    void stop_voice() {
        if (voice != audio::kNoVoice && sound && player) {
            const audio::MixedVideo mixed = sound->mixer().take_mixed_video();
            log::info("Filmton: %.2f s übergeben, %.2f s gemischt, Spitze %d",
                      static_cast<double>(player->audio_frames_queued()) / player->info().audio_rate,
                      static_cast<double>(mixed.frames) / sound->mixer().device_rate(), mixed.peak);
            sound->mixer().stop(voice);
        }
        voice = audio::kNoVoice;
    }

    // Ohne Stimme (kein Tonsystem, --nosound, keine Stimme frei) liest niemand den Tonstrom: Der Spieler würde nach
    // dem vollen Ringpuffer keinen Ton mehr zählen. Hier wird der Ton im Takt verworfen.
    void discard_audio() {
        if (voice != audio::kNoVoice || !player) return;
        const std::shared_ptr<audio::StreamSource> src = player->audio();
        if (!src) return;
        const uint64_t avail = player->audio_frames_queued() - discarded;
        if (avail == 0) return;
        const int n = static_cast<int>(std::min<uint64_t>(avail, 1u << 16));
        scratch.resize(static_cast<size_t>(n) * static_cast<size_t>(src->channels()));
        discarded += static_cast<uint64_t>(src->read(scratch.data(), n));
    }

    void upload() {
        if (texture == gfx::kNoTexture || !player) return;
        if (textures->update_streaming(texture, player->rgba())) uploaded = true;
    }

    void register_debug() {
        if (debug_handle) return;
        debug::Registry* r = debug::active();
        if (!r) return;
        debug_registry = r;
        debug_handle = r->add("movie", "movie: Film des Filmbildschirms 0x32 (Datei, Bild, Zeit, Ton, Fehler)",
                              [this](const debug::Args&, debug::Output& out) {
                                  snapshot();
                                  const Stats& s = stats;
                                  out.print("datei: %s", s.path.empty() ? "-" : s.path.c_str());
                                  out.print("bild: %d", s.frame);
                                  out.print("bilder: %d", s.frames);
                                  out.print("zeit: %.3f", s.time);
                                  out.print("laeuft: %s", s.running ? "ja" : "nein");
                                  out.print("fertig: %s", s.finished ? "ja" : "nein");
                                  out.print("tonframes: %llu", static_cast<unsigned long long>(s.audio_frames));
                                  out.print("fehler: %d", s.errors);
                                  return debug::Outcome::done();
                              });
    }

    void unregister_debug() {
        if (debug_handle && debug_registry && debug::active() == debug_registry) debug_registry->remove(debug_handle);
        debug_handle = 0;
        debug_registry = nullptr;
    }
};

EngineMovieOutput::EngineMovieOutput(const files::FileSystem& fs, gfx::TextureRegistry* textures,
                                     audio::SoundSystem* sound)
    : impl_(std::make_unique<Impl>()) {
    impl_->fs = &fs;
    impl_->textures = textures;
    impl_->sound = sound;
    impl_->register_debug();
}

EngineMovieOutput::~EngineMovieOutput() {
    Impl& m = *impl_;
    m.stop_voice();
    m.free_texture();
    m.unregister_debug();
}

bool EngineMovieOutput::start(std::string_view path) {
    Impl& m = *impl_;
    if (m.player) stop();
    m.register_debug();  // falls die Debug-Schnittstelle erst nach dem Anlegen kam
    m.path = std::string(path);
    m.stats = Impl::Stats{};
    m.stats.path = m.path;
    Result<video::MoviePlayer> r = video::MoviePlayer::open(*m.fs, path);
    if (!r.ok()) {
        log::error("Film nicht abspielbar: %s", r.error().c_str());
        return false;
    }
    m.player.emplace(r.take());
    const video::MovieInfo& info = m.player->info();
    ++m.starts;
    if (m.textures) m.create_texture(info.width, info.height);
    // Bild 0 liegt bei Zeit 0; der Ton ist schon vorgefüllt (open), bevor der Mischer zum ersten Mal liest.
    m.discarded = 0;
    if (m.player->advance(0.0)) m.upload();
    if (m.sound && m.sound->ready() && m.player->audio()) {
        audio::VoiceStart vs;
        vs.stream = m.player->audio();
        vs.bus = audio::Bus::Video;
        vs.volume = 1.0f;
        vs.priority = 255;
        m.sound->mixer().take_mixed_video();  // counters from zero for this film
        m.voice = m.sound->mixer().start(vs);
        if (m.voice == audio::kNoVoice) log::warn("Film %s: keine Stimme frei, ohne Ton", m.path.c_str());
    }
    m.running = true;
    m.anchor_now();
    m.discard_audio();
    m.snapshot();
    if (info.audio_rate > 0) {
        log::info("Film gestartet: %s (%dx%d, %d Bilder, %.2f B/s, Ton %d Hz)", m.path.c_str(), info.width, info.height,
                  info.frame_count, info.frames_per_second, info.audio_rate);
    } else {
        log::info("Film gestartet: %s (%dx%d, %d Bilder, %.2f B/s, ohne Ton)", m.path.c_str(), info.width, info.height,
                  info.frame_count, info.frames_per_second);
    }
    return true;
}

bool EngineMovieOutput::tick(float seconds) {
    Impl& m = *impl_;
    if (!m.running || !m.player) return false;
    // Mit Zeitquelle zählen nur die Ticks seit dem Anker, nicht die übergebene Dauer.
    const double step =
        m.time ? m.base + m.time->seconds_since(m.anchor) - m.player->time() : static_cast<double>(seconds);
    if (m.player->advance(step)) m.upload();
    m.discard_audio();
    if (!m.player->finished()) {
        m.snapshot();
        return true;
    }
    // Ende mit dem letzten Bild: Ton aus, das letzte Bild bleibt bis stop (Ausblende des Bildschirms).
    m.stop_voice();
    m.running = false;
    m.snapshot();
    log::info("Film zu Ende: %s, %d Bilder, %.2f s", m.path.c_str(), m.player->frame_index() + 1, m.player->time());
    if (m.player->decode_errors() > 0)
        log::warn("Film %s: %d Bilder nicht dekodierbar", m.path.c_str(), m.player->decode_errors());
    return false;
}

void EngineMovieOutput::draw(ui::Canvas& canvas) const {
    const Impl& m = *impl_;
    canvas.quad(ui::kNoTexture, ui::RectF::xywh(0, 0, kScreenW, kScreenH), ui::RectF::xywh(0, 0, 1, 1), kBlack);
    if (!m.player || m.texture == gfx::kNoTexture || !m.uploaded) return;
    const video::MovieInfo& info = m.player->info();
    const float w = static_cast<float>(info.width);
    const float h = static_cast<float>(info.height);
    // Mittig im Rahmen, ganzzahlig wie das Rechteck der Kopie (0x10014cb0).
    const int left = (static_cast<int>(kScreenW) - info.width) / 2;
    const int top = (static_cast<int>(kScreenH) - info.height) / 2;
    const float x = static_cast<float>(left);
    const float y = static_cast<float>(top);
    canvas.push_clip(ui::RectF::xywh(0, 0, kScreenW, kScreenH));
    canvas.quad(m.texture, ui::RectF::xywh(x, y, w, h), ui::RectF{0, 0, m.u_max, m.v_max}, kWhite);
    canvas.pop_clip();
}

void EngineMovieOutput::stop() {
    Impl& m = *impl_;
    if (!m.player) return;
    const bool aborted = m.running;
    if (aborted) {
        m.snapshot();
        log::info("Film abgebrochen: %s bei Bild %d", m.path.c_str(), m.player->frame_index());
    }
    m.stop_voice();
    m.free_texture();
    m.running = false;
    m.stats.running = false;
    m.player.reset();
    // Überspringen eines laufenden Films: ein Sprung ohne Zeitversatz (13.76).
    if (aborted && m.time) m.time->jump(m.time->tick(), JumpReason::Skip);
}

void EngineMovieOutput::set_time_source(TimeSource* time) {
    Impl& m = *impl_;
    m.jump.reset();
    m.time = time;
    if (!time) return;
    m.jump = JumpSubscription(*time, [&m](const TimeSource&, JumpReason) {
        if (m.running) m.anchor_now();
    });
    m.anchor_now();
}

bool EngineMovieOutput::playing() const {
    return impl_->running;
}

}  // namespace restta::app
