// Sprache des Sprechkopfs (Schnittstelle und Belege in audio/voice.h).
#include "audio/voice.h"

#include "audio/sound_tables.h"
#include "audio/wav.h"
#include "core/log.h"

#include <algorithm>
#include <utility>

namespace restta::audio {

namespace {

namespace rlog = restta::log;

// Zustand der Deckkraft einer Zeile (0x530700 +0x38 Deckkraft, +0x3c Ziel) und Rest des Tons in Ticks.
struct HeadState {
    int64_t speech_left = 0;
    float alpha = 0.0f;
    float target = 0.0f;
};

// Ein Tick: zuerst die Deckkraft wie Nachricht 8 von 0x530700 (Takt der Objekte im Spielschritt), danach das Ende des
// Tons (0x1413 setzt das Ziel 0; im Original erkennt es sound_3d_update_4f4df0 erst beim Zeichnen nach dem Takt).
// true, wenn die Deckkraft 0 erreicht und das Ziel 0 ist (dann schickt das Original 0x1716, nächste Zeile).
// ORIGINAL: Steht die Deckkraft schon auf dem Ziel, passiert nichts, auch kein 0x1716.
bool head_step(HeadState& s, float step) {
    bool done = false;
    if (s.alpha != s.target) {
        if (s.alpha < s.target) {
            s.alpha += step;
            if (s.alpha > s.target) s.alpha = s.target;
        } else {
            s.alpha -= step;
            if (s.alpha < s.target) s.alpha = s.target;
        }
        done = s.alpha == s.target && s.alpha == 0.0f;
    }
    if (!done && s.speech_left > 0) {
        --s.speech_left;
        if (s.speech_left == 0) s.target = 0.0f;
    }
    return done;
}

// Ticks, bis eine Zeile ab s fertig ist (head_step liefert true); Schutz gegen Endlosschleifen.
int64_t ticks_until_done(HeadState s, float step) {
    constexpr int64_t kLimit = 100000000;
    for (int64_t n = 1; n <= kLimit; ++n)
        if (head_step(s, step)) return n;
    return kLimit;
}

// Priorität wie SoundSystem (sound_effect_load_4f42d0): nur mit kModePositional Spalte 1 bzw. 230 für Schleifen,
// sonst die Vorgabe von FMOD (Annahme 128, wie audio/sound_system.cpp).
int speech_priority(uint32_t mode, const EffectParams* p) {
    if (!(mode & kModePositional)) return 128;
    if (mode & kModeLoop) return 230;
    return p ? p->priority : 128;
}

}  // namespace

std::optional<SpeechLength> wav_speech_length(std::span<const uint8_t> wav) {
    auto info = parse_wav(wav);
    if (!info || info->rate <= 0) return std::nullopt;
    return SpeechLength{static_cast<uint64_t>(info->frames()), info->rate};
}

int64_t speech_ticks(uint64_t frames, int rate, int tick_rate) {
    if (rate <= 0 || tick_rate <= 0) return 0;
    const uint64_t r = static_cast<uint64_t>(rate);
    const uint64_t t = (frames * static_cast<uint64_t>(tick_rate) + r - 1) / r;
    return std::max<int64_t>(1, static_cast<int64_t>(t));
}

int64_t missing_speech_ticks(int tick_rate) {
    return static_cast<int64_t>(kMissingSpeechSeconds * tick_rate + 0.5);
}

// ---------------------------------------------------------------- Voice

Voice::Voice(SpeechOutput& output, int tick_rate) : out_(output), tick_rate_(tick_rate > 0 ? tick_rate : kTickRate) {}

Voice::~Voice() {
    release();
}

float Voice::fade_step() const {
    // 0x530700, Nachricht 8: frame_seconds / +0x40 mit +0x40 = 0,25.
    return (1.0f / static_cast<float>(tick_rate_)) / kHeadFadeSeconds;
}

const SpeechLine* Voice::line() const {
    if (!active_ || index_ <= 0 || index_ > static_cast<int>(lines_.size())) return nullptr;
    return &lines_[static_cast<size_t>(index_ - 1)];
}

int64_t Voice::line_ticks(const SpeechLine& line) {
    if (const auto len = out_.length(line.effect)) {
        const int64_t t = speech_ticks(len->frames, len->rate, tick_rate_);
        if (t > 0) return t;  // Rate 0 einer Attrappe oder kaputten Datei: wie ohne Datei, sonst endete der Dialog nie
    }
    rlog::warn("Ton: Sprachton %d fehlt, Sprechkopf endet nach %.1f s (Entscheidung 13.11)", line.effect,
               kMissingSpeechSeconds);
    return missing_speech_ticks(tick_rate_);
}

void Voice::play(int number, std::string name, std::span<const SpeechLine> lines) {
    // 0x1713: läuft ein Ablauf, beendet ihn 0x530cb0 über 0x1715 ohne 0x1717.
    if (active_) {
        ++interrupted_count_;
        rlog::debug("Ton: Sprechkopf %s abgebrochen durch %s", name_.c_str(), name.c_str());
        release();
    }
    lines_.clear();
    ticks_.clear();
    end_value_ = -1;
    for (const SpeechLine& l : lines) {
        if (l.head == kSpeechEndHead) {
            end_value_ = l.effect;
            break;
        }
        lines_.push_back(l);
    }
    for (const SpeechLine& l : lines_) ticks_.push_back(line_ticks(l));
    number_ = number;
    name_ = std::move(name);
    index_ = 0;
    elapsed_ = 0;
    speech_left_ = 0;
    // Deckkraft +0x38 bleibt, wie sie ist (0x1713 setzt sie nicht); das Ziel setzt die erste Zeile.
    active_ = true;
    out_.duck(true);  // sound_volumes_reapply_4f5810
    ducked_ = true;
    next_line();  // 0x1716 sofort
}

void Voice::next_line() {
    // 0x530700 Nachricht 0x1716, nur bei aktivem Ablauf (+0x1c == 1).
    if (!active_) return;
    target_ = 1.0f;  // ORIGINAL: auch vor dem Abschluss (danach entscheidet active(), ob der Kopf zu sehen ist)
    out_.stop(channel_);
    channel_ = kNoChannel;
    if (index_ >= static_cast<int>(lines_.size())) {
        // Abschluss: 0x1717 an den Besitzer, dann 0x530cb0 -> 0x1715.
        pending_.push_back(VoiceEnd{number_, name_, end_value_, elapsed_});
        release();
        return;
    }
    const SpeechLine& l = lines_[static_cast<size_t>(index_)];
    speech_left_ = ticks_[static_cast<size_t>(index_)];
    ++index_;
    channel_ = out_.start(l.effect);  // sound_play_dialogue_4f4c30
}

void Voice::release() {
    // 0x1715: nur bei aktivem Ablauf; Lautstärken zurück (sound_apply_volumes_4f5860), Ton stoppen.
    if (!active_) return;
    if (ducked_) out_.duck(false);
    ducked_ = false;
    out_.stop(channel_);
    channel_ = kNoChannel;
    speech_left_ = 0;
    active_ = false;
}

void Voice::stop() {
    if (active_) ++interrupted_count_;
    release();
}

void Voice::tick() {
    finished_.clear();
    if (active_) ++elapsed_;
    // Die Deckkraft läuft auch ohne Ablauf weiter (Nachricht 8 fragt +0x1c nicht); 0x1716 wirkt nur aktiv.
    HeadState s{speech_left_, alpha_, target_};
    const bool done = head_step(s, fade_step());
    speech_left_ = s.speech_left;
    alpha_ = s.alpha;
    target_ = s.target;
    if (done) next_line();
    if (!pending_.empty()) {
        for (VoiceEnd& e : pending_) {
            rlog::debug("Ton: Sprechkopf %s fertig nach %lld Ticks", e.name.c_str(), static_cast<long long>(e.ticks));
            ++finished_count_;
            finished_.push_back(std::move(e));
        }
        pending_.clear();
    }
}

int64_t Voice::remaining_ticks() const {
    if (!active_) return pending_.empty() ? 0 : 1;
    const float step = fade_step();
    int64_t total = ticks_until_done(HeadState{speech_left_, alpha_, target_}, step);
    // Folgende Zeilen beginnen bei Deckkraft 0 mit Ziel 1 (die vorige ist ganz ausgeblendet).
    for (size_t i = static_cast<size_t>(index_); i < ticks_.size(); ++i)
        total += ticks_until_done(HeadState{ticks_[i], 0.0f, 1.0f}, step);
    return total;
}

// ---------------------------------------------------------------- SoundSystemSpeech

SoundSystemSpeech::SoundSystemSpeech(SoundSystem& sound, const files::FileSystem& fs, std::string language_ext,
                                     const SoundDefTable* defs)
    : sound_(sound), fs_(fs), language_(std::move(language_ext)), defs_(defs) {}

SoundSystemSpeech::~SoundSystemSpeech() {
    if (ducked_) duck(false);
    stop_all();
}

const SoundDefTable* SoundSystemSpeech::defs() {
    if (defs_) return defs_;
    if (!defs_tried_) {
        defs_tried_ = true;
        auto t = load_sounddef(fs_);
        if (t) {
            own_defs_ = std::make_unique<SoundDefTable>(t.take());
            defs_ = own_defs_.get();
        }
    }
    return defs_;
}

SoundSystemSpeech::Entry& SoundSystemSpeech::entry(int effect, bool need_pcm) {
    Entry& e = cache_[effect];
    if (e.tried && (!need_pcm || e.pcm || !e.length)) return e;
    e.tried = true;
    const EffectDef* def = effect_def(effect);
    if (!def) return e;
    // Wie sound_effect_load_4f42d0: zuerst die Sprachfassung, dann der Pfad der Tabelle.
    std::optional<std::vector<uint8_t>> bytes;
    if (wants_localized_sound(language_)) bytes = fs_.read_all(localized_sound_path(def->path, language_));
    if (!bytes) bytes = fs_.read_all(def->path);
    if (!bytes) {
        rlog::error("Ton: Sprachton %d (%.*s) fehlt", effect, static_cast<int>(def->path.size()), def->path.data());
        return e;
    }
    auto info = parse_wav(*bytes);
    if (!info || info->rate <= 0) {
        rlog::error("Ton: Sprachton %d unbrauchbar", effect);
        return e;
    }
    e.length = SpeechLength{static_cast<uint64_t>(info->frames()), info->rate};
    if (need_pcm) {
        auto pcm = decode_wav(*info, *bytes);
        if (pcm) e.pcm = std::make_shared<const PcmBuffer>(pcm.take());
    }
    return e;
}

std::optional<SpeechLength> SoundSystemSpeech::length(int effect) {
    return entry(effect, false).length;
}

Channel SoundSystemSpeech::start(int effect) {
    if (!sound_.ready()) return kNoChannel;  // Ton aus: wie g_sound_enabled == 0, Kanal -1
    const EffectDef* def = effect_def(effect);
    if (!def) return kNoChannel;
    Entry& e = entry(effect, true);
    if (!e.pcm) return kNoChannel;
    const SoundDefTable* t = defs();
    const EffectParams* p = t ? &t->at(effect) : nullptr;
    VoiceStart v;
    v.pcm = e.pcm;
    v.bus = Bus::Dialogue;  // sound_play_dialogue_4f4c30: Lautstärke 0x5b86dc (Dialog)
    v.volume = p ? std::clamp(static_cast<float>(p->volume) / 255.0f, 0.0f, 1.0f) : 1.0f;
    v.priority = speech_priority(def->mode, p);
    v.loop = (def->mode & kModeLoop) != 0;
    // 0x4f4910 spielt ohne Position und außerhalb der Weltprüfung 2D (architektur.md 16).
    const Channel ch = sound_.mixer().start(v);
    if (ch != kNoChannel) {
        started_.push_back(ch);
        rlog::debug("Ton: Dialogkanal %d für Effekt %d", voice_index(ch), effect);  // vgl. 0x586bfc
    }
    return ch;
}

void SoundSystemSpeech::stop(Channel channel) {
    if (channel == kNoChannel) return;
    sound_.mixer().stop(channel);
    started_.erase(std::remove(started_.begin(), started_.end(), channel), started_.end());
}

void SoundSystemSpeech::duck(bool on) {
    if (on == ducked_) return;
    if (on) {
        // sound_volumes_reapply_4f5810: alte Werte merken, beide auf 10 %.
        saved_sfx_ = sound_.set_sfx(0.0f);
        saved_music_ = sound_.set_music(0.0f);
        sound_.set_sfx(saved_sfx_ * kDuckFactor);
        sound_.set_music(saved_music_ * kDuckFactor);
    } else {
        // sound_apply_volumes_4f5860.
        sound_.set_sfx(saved_sfx_);
        sound_.set_music(saved_music_);
    }
    ducked_ = on;
}

void SoundSystemSpeech::stop_all() {
    for (const Channel c : started_) sound_.mixer().stop(c);
    started_.clear();
}

void SoundSystemSpeech::forget_all() {
    stop_all();
    cache_.clear();
}

}  // namespace restta::audio
