// Ton des Einsatzes (Schnittstelle und Belege in app/mission_audio.h).
//
// Effekte zu Ereignissen, was am Original belegt ist (für die Regeln der Integration):
// - Treffer: hit_message_1c14_408110 0x408110 spielt nach Nachricht 0x1c14 Effekt 0x196 bzw. 0x19d (große Arten
//   0x7e, 0x7f, 0x84) an der Lage des Getroffenen, hit_message_1c15_408350 0x408350 Effekt 0x197; beides nur für die
//   Arten 0x5c..0x5f, 0x7e, 0x7f, 0x84. Schüsse und Flammen spielen Töne aus Feldern ihres Emitters
//   (generic_flame_emit_48f550 0x48f550: +0x58, Nachricht 0x1c13: +0x54), die Werte kommen aus den Waffendaten.
// - Tod (vermutet): low_health_notify_42c760 0x42c760 schickt, wenn der übergebene Wert *q unter der Konstante
//   0x55c324 (0) liegt, mit rand() % 100 < 10 die Nachricht 0x283 mit Bit 0x8000 (dass *q der Lebenswert nach dem
//   Treffer ist, ist vermutet); unit_voice_event_42c190 0x42c190 spielt dann Eintrag 0x30 + rand() % 10 der
//   Sprachgruppe des Porträts (belegt: sound_say_for_unit_4f53c0, Tabelle 0x592488 +0x10; Gruppe 0 Mscream1..10).
// - Befehle: Ein Bewegungsbefehl per Maus schickt 0x283 mit Bit 2 über send_125_49ab80 (rect_click_apply_47f4d0
//   0x47f4d0, state_flag1_clear_dispatch_47dec0 0x47dec0); dass der Empfänger von 0x125 sie an die gewählten
//   Einheiten weiterreicht, ist vermutet (Handler nicht gelesen). Belegt: unit_voice_event_42c190 hat für den Wert 2
//   keinen Fall, Bit 2 allein ergibt also keinen Bestätigungsruf. Rufe gibt es beim
//   Ende einer Auswahl (select_release_47fb50 0x47fb50: Bit 1, Fall 1 mit Rang und Auswahl) und bei weiteren Bits.
// Die Sprachgruppen der Porträts spielt SoundSystem noch nicht (Änderungswunsch im Bericht); bis dahin liefern die
// Regeln Effekt-IDs.
#include "app/mission_audio.h"

#include "core/log.h"

#include <cinttypes>
#include <cstdio>
#include <utility>

namespace restta::app {

namespace {

namespace rlog = restta::log;

std::string vec_text(const vec3& v) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%.2f,%.2f,%.2f", static_cast<double>(v.x), static_cast<double>(v.y),
                  static_cast<double>(v.z));
    return buf;
}

}  // namespace

std::vector<audio::SpeechLine> speech_lines(const mission::DialogueDef& def) {
    // Zwei Einträge zu 12 Byte (0x530700, Schrittweite 3 Wörter); Voice endet am ersten Kopf -1.
    return {audio::SpeechLine{def.head, def.speech, def.text_line},
            audio::SpeechLine{def.unknown_0c, def.unknown_10, def.unknown_14}};
}

MissionAudio::MissionAudio(audio::SoundSystem& sound, game::EventQueue& events, const files::FileSystem& fs,
                           MissionAudioConfig config)
    : sound_(sound), events_(events), fs_(fs), config_(std::move(config)) {
    // Spalte 2 (Lautstärke der Sprache) und Spalte 4 (Reichweite für den Ausschluss) der sounddef.txt. SoundSystem
    // liest sie auch, gibt sie aber nicht heraus (Änderungswunsch im Bericht).
    Diagnostics diag;
    if (auto t = audio::load_sounddef(fs_, &diag)) {
        defs_ = std::make_unique<audio::SoundDefTable>(t.take());
    } else {
        rlog::warn("Ton des Einsatzes: %s, ohne Reichweiten", t.error().c_str());
    }
    speech_ = std::make_unique<audio::SoundSystemSpeech>(sound_, fs_, config_.language_ext, defs_.get());
    voice_ = std::make_unique<audio::Voice>(*speech_, config_.tick_rate);
    cursor_ = events_.next_seq();
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

MissionAudio::~MissionAudio() {
    reg_.reset();
    end();
}

void MissionAudio::begin() {
    listener_.reset();  // sound_init_block_4f4f40
    cursor_ = events_.next_seq();
}

void MissionAudio::end() {
    // Destroy des Skripts (c1m1a_message_4e6b20 Nachricht 2).
    if (voice_) voice_->stop();
    if (speech_) speech_->forget_all();
    if (groups_ != 0) {
        sound_.free_effects(groups_);  // sample_free_by_mask_4f4590
        groups_ = 0;
    }
    sound_.music_stop_all();  // sound_stream_close_all_4f5230
    music_ = -1;
}

int MissionAudio::load_group(uint32_t mask) {
    groups_ |= mask;
    const int n = sound_.load_effects(mask);
    rlog::info("Ton des Einsatzes: Ladegruppe 0x%08x, %d Effekte geladen", mask, n);
    return n;
}

bool MissionAudio::play_music(int track) {
    // sound_stream_close_then_play_field_74_4f2330: erst alle Ströme zu.
    sound_.music_stop_all();
    music_ = -1;
    if (track < 0) return false;
    if (!sound_.music_play(track)) return false;
    music_ = track;
    return true;
}

void MissionAudio::play_dialogue(int number, std::string_view name, const mission::DialogueDef& def) {
    const std::vector<audio::SpeechLine> lines = speech_lines(def);
    voice_->play(number, std::string(name), lines);
    game::GameEvent e;
    e.kind = game::EventKind::DialogueStarted;
    e.a = number;
    e.text = std::string(name);
    events_.push(std::move(e));
}

audio::Channel MissionAudio::play_effect(int effect, std::optional<vec3> position) {
    ++current_.requested;
    if (position && listener_.has_listener() && defs_) {
        // 0x4f4910 mit Ausschluss 1 (sound_play_slot_plain_4f4870): Abstand zum Hörer über der Reichweite spielt
        // nicht. Reichweite 0 heißt 2D, dort prüft das Original nicht (audio::culled).
        if (audio::culled(listener_.listener(), *position, defs_->at(effect).max_distance)) {
            ++current_.culled;
            return audio::kNoChannel;
        }
    }
    const audio::Channel ch = position ? sound_.play_at(effect, *position) : sound_.play(effect);
    if (ch != audio::kNoChannel) {
        ++current_.played;
        ++effects_total_;
    }
    return ch;
}

void MissionAudio::update_listener(const vec3& eye, const mat4& world_to_view) {
    listener_.update(eye, world_to_view);
    listener_.apply(sound_);
}

std::optional<vec3> MissionAudio::unit_position(game::units::UnitId id) const {
    if (!units_) return std::nullopt;
    if (const game::units::Unit* u = units_->find(id)) return u->position;
    return std::nullopt;
}

void MissionAudio::on_event(const game::GameEvent& e) {
    using game::EventKind;
    const EffectRule* rule = nullptr;
    std::optional<vec3> pos = e.pos;
    switch (e.kind) {
        case EventKind::WeaponFired:
            rule = &rules_.weapon_fired;
            break;
        case EventKind::ProjectileHit:
            rule = &rules_.projectile_hit;
            break;
        case EventKind::UnitKilled:
            rule = &rules_.unit_killed;
            if (auto p = unit_position(e.unit)) pos = p;
            break;
        case EventKind::OrderIssued:
            rule = &rules_.order_issued;
            if (auto p = unit_position(e.unit)) pos = p;
            break;
        default:
            return;
    }
    if (!rule || !*rule) return;
    const int effect = (*rule)(e);
    if (effect < 0) return;
    play_effect(effect, pos);
}

void MissionAudio::tick() {
    ++ticks_;
    events_.read(cursor_, [this](const game::GameEvent& e) { on_event(e); });
    voice_->tick();
    for (const audio::VoiceEnd& end : voice_->finished()) {
        game::GameEvent e;
        e.kind = game::EventKind::DialogueFinished;
        e.a = end.number;
        e.b = end.end_value;
        e.text = end.name;
        events_.push(std::move(e));
    }
    // Die eigenen Meldungen nicht noch einmal lesen.
    cursor_ = events_.next_seq();
    last_ = current_;
    current_ = Counts{};
}

std::vector<std::string> MissionAudio::debug_lines() const {
    std::vector<std::string> out;
    char buf[256];
    const audio::Voice& v = *voice_;
    if (const audio::SpeechLine* l = v.line()) {
        out.push_back("dialog: " + v.name());
        std::snprintf(buf, sizeof buf, "dialog_nummer: %d", v.number());
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_zeile: %d/%d", v.line_index() + 1, v.line_count());
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_kopf: %d", l->head);
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_ton: %d", l->effect);
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_beschriftung: line%d", l->caption_line);
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_ton_rest_ticks: %" PRId64, v.speech_ticks_left());
        out.emplace_back(buf);
        const int64_t rest = v.remaining_ticks();
        std::snprintf(buf, sizeof buf, "dialog_rest_ticks: %" PRId64, rest);
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_rest_s: %.2f",
                      static_cast<double>(rest) / static_cast<double>(config_.tick_rate));
        out.emplace_back(buf);
        std::snprintf(buf, sizeof buf, "dialog_deckkraft: %.3f", static_cast<double>(v.alpha()));
        out.emplace_back(buf);
    } else {
        out.emplace_back("dialog: keiner");
    }
    std::snprintf(buf, sizeof buf, "dialoge_fertig: %" PRIu64, v.finished_count());
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "dialoge_abgebrochen: %" PRIu64, v.interrupted_count());
    out.emplace_back(buf);
    out.emplace_back(std::string("gedämpft: ") + (speech_->ducked() ? "ja" : "nein"));
    std::snprintf(buf, sizeof buf, "effekte_letzter_tick: %d", last_.played);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "effekte_angefordert_letzter_tick: %d", last_.requested);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "effekte_ausgeschlossen_letzter_tick: %d", last_.culled);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "effekte_gesamt: %" PRIu64, effects_total_);
    out.emplace_back(buf);
    if (listener_.has_listener()) {
        const audio::Listener& l = listener_.listener();
        out.push_back("hörer: pos " + vec_text(l.pos) + " vorn " + vec_text(l.forward) + " oben " + vec_text(l.up));
    } else {
        out.emplace_back("hörer: keiner");
    }
    std::snprintf(buf, sizeof buf, "ladegruppen: 0x%08x", groups_);
    out.emplace_back(buf);
    if (music_ >= 0) {
        std::snprintf(buf, sizeof buf, "musik: %d", music_);
        out.emplace_back(buf);
    } else {
        out.emplace_back("musik: keine");
    }
    std::snprintf(buf, sizeof buf, "stimmen: %d", sound_.active_voices());
    out.emplace_back(buf);
    out.emplace_back(std::string("tonsystem: ") + (sound_.ready() ? "bereit" : "aus"));
    return out;
}

void MissionAudio::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(
        registry, registry.add("sounds",
                               "sounds: Ton des Einsatzes (Sprechkopf mit Restdauer, Effekte im letzten Tick, Hörer, "
                               "Ladegruppen, Musik)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& line : debug_lines()) out.line(line);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::app
