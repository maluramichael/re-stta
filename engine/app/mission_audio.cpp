// Ton des Einsatzes (Schnittstelle und Belege in app/mission_audio.h).
//
// Effekte zu Ereignissen, Regeln des Originals (Paket w7-hud-ton; Nvidia-Stand, Basis 0x400000, gelesen aus der
// Disassembly der Klassenfunktionen; Datentest jeder Zahl in tests/app/test_mission_audio.cpp über test::ExeImage):
// - Smart Rifle, entry_a0_message_468f70 (Klasse 0xa0), Nachricht 0x23b: Nach dem Treffer (fn_4a5280 bei 0x4696f6)
//   und nur, wenn der Kanal der Waffe (+0x168) frei ist (-1; 0x1413 setzt ihn zurück), nach dem Typ des Ziels (+0x1c):
//   21 (Plasma-Bug) 578 + rand() % 3 (plashit, 0x469779 add edx,0x242; mov ecx,3), 22 und 25 (Rhino, Tanker)
//   757 + rand() % 4 (ricochet, 0x46975f add eax,0x2f5; and eax,0x80000003) am Zielpunkt, sonst 718 + rand() % 5
//   (Moritaloop, 0x469741 add edx,0x2ce; mov ecx,5) an der Mündung; Kanal nach +0x168 (sound_set_entry_value_4f5410).
//   Fehlschuss (Ergebnis 0x80, 0x4697c5): 757 + rand() % 4 am Zielpunkt (0x469831), ohne Kanalprüfung.
// - Leichtgewehr, entry_9c_message_462c80 (Klasse 0x9c): Nach dem Treffer (0x4632a5) Zeit +0x34 = 0 und, wenn kein
//   Kanal läuft (+0x48 < 0), Effekt 725 (firelrB, push 0x2d5 bei 0x4632cb) an der Waffe; Nachricht 8 zählt +0x34
//   hoch und stoppt den Kanal, sobald +0x34 > 0,3 s (0x55c320, 0x462f92).
// - Granatwerfer (0x9b): nur der Ladeton 746 (reldgrn4, 0x460ae0) beim Nachladen, das hier kein Ereignis hat; Bug-
//   Klauen (0xa6) ohne Ton. Übrige Waffenklassen nicht gelesen: stumm.
// - Tod der Bugs: Jede Bug-Klasse spielt beim Wechsel in die Todesanimation ihren Ton an der Lage (Tabelle
//   kDeathSounds); Hopper (0x91) und Plasma-Bug (0x98) spielen keinen.
// - Soldaten: low_health_notify_42c760 meldet 0x283 mit Bit 8 beim ersten Unterschreiten von Gesundheit / Höchstwert
//   unter 0,2 (0x55c32c) und mit Bit 0x8000, wenn der Wert unter 0 fällt und rand() % 100 < 10; unit_voice_event_42c190
//   spielt dann über sound_say_for_unit_4f53c0 Eintrag 0xe + rand() % 2 bzw. 0x30 + rand() % 10 der Sprachgruppe des
//   Gesichts (0x592488 +0x10), nur ohne laufende Stimme der Einheit (+0x37 == -1). Lautstärke 220 (0x4f3ab0) auf dem
//   Bus SFX, 2D (Reichweite 0, sound_say_channel_4f5350).
// - Treffer an Panzeranzügen (hit_message_1c14_408110: 0x196/0x19d, 0x408350: 0x197) gehören zu Nachrichten 0x1c14 und
//   0x1c15 bestimmter Arten (Schutzschild), nicht zu Ereignissen dieses Stands.
// - Befehle: unit_voice_event_42c190 hat für Bit 2 (Bewegungsbefehl per Maus) keinen Fall: kein Bestätigungsruf.
// ABWEICHUNG: Die Exe-Tabellen dieser Regeln stehen hier statt in app/mission_audio_table.cpp (Dateiliste des Pakets).
#include "app/mission_audio.h"

#include "audio/mixer.h"
#include "audio/sound_tables.h"
#include "audio/wav.h"
#include "core/log.h"
#include "game/units/preset_table.h"
#include "game/units/type_catalog.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <utility>

namespace restta::app {

namespace {

namespace rlog = restta::log;

// Tod je Bug-Klasse (Klassen 0x8c bis 0x99, Nachrichtenfunktionen entry_XX_message_*). base_at: Operand der push
// bzw. add-Anweisung, count_at: mov ecx,N (idiv) bzw. and eax,0x8000000X. 12 Einträge.
constexpr std::array<DeathSound, 12> kDeathSounds = {{
    {0x8c, 0x440190, {659, 1, 0x440cfa, 0, false}, {0, 0}},                       // brandie
    {0x8d, 0x4427b0, {622, 1, 0x443119, 0, false}, {0, 0}},                       // chamdie1
    {0x8e, 0x443c90, {666, 1, 0x4443cb, 0, false}, {0, 0}},                       // chrtdie1
    {0x8f, 0x444bf0, {633, 1, 0x445204, 0, false}, {0, 0}},                       // chbmdie
    {0x90, 0x445dc0, {645, 2, 0x44642c, 0x44641d, true}, {0, 0}},                 // consdie1, consdie2
    {0x92, 0x44fc80, {551, 5, 0x4506d7, 0x4506cf, false}, {0, 0}},                // warrdie1..5
    {0x93, 0x450da0, {561, 3, 0x4517fa, 0x4517c5, false}, {0x4517ec, 0x4517de}},  // workdie1..3 (Sprungtabelle)
    {0x94, 0x44a700, {655, 1, 0x44afe0, 0, false}, {0, 0}},                       // rhnodie
    {0x95, 0x44b840, {678, 3, 0x44c061, 0x44c052, false}, {0, 0}},                // roywdie1 (dreimal derselbe Pfad)
    {0x96, 0x44cdc0, {595, 1, 0x44d5d7, 0, false}, {0, 0}},                       // spitdie
    {0x97, 0x44dd00, {602, 1, 0x44e3c4, 0, false}, {0, 0}},                       // tankdie
    {0x99, 0x448230, {611, 2, 0x448a16, 0x448a07, true}, {0, 0}},                 // lavadie1 (zweimal derselbe Pfad)
}};

constexpr RifleSounds kRifles = {
    {718, 5, 0x469743, 0x46973b, false},  // Moritaloop
    {578, 3, 0x46977b, 0x469773, false},  // plashit
    {757, 4, 0x469760, 0x469754, true},   // ricochet (Treffer auf Panzer)
    {757, 4, 0x469832, 0x469826, true},   // ricochet (Fehlschuss)
    {725, 1, 0x4632cc, 0, false},         // firelrB
    21,
    22,
    25,
    0.3f,
};

constexpr int kVoiceVolume = 220;    // 0x4f3ab0: Lautstärke aller Einträge der Sprachgruppen
constexpr int kVoicePriority = 240;  // 0x4f3ab0: Priorität der Sprachgruppen

std::string vec_text(const vec3& v) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%.2f,%.2f,%.2f", static_cast<double>(v.x), static_cast<double>(v.y),
                  static_cast<double>(v.z));
    return buf;
}

}  // namespace

std::span<const DeathSound> death_sounds() {
    return kDeathSounds;
}

const DeathSound* death_sound(int32_t class_id) {
    for (const DeathSound& d : kDeathSounds)
        if (d.class_id == class_id) return &d;
    return nullptr;
}

const RifleSounds& rifle_sounds() {
    return kRifles;
}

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
    seen_tick_ = now_tick();
    if (config_.time)
        jump_ = JumpSubscription(*config_.time, [this](const TimeSource& t, JumpReason why) { on_jump(t, why); });
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

MissionAudio::~MissionAudio() {
    jump_.reset();
    reg_.reset();
    end();
}

void MissionAudio::begin() {
    listener_.reset();  // sound_init_block_4f4f40
    cursor_ = events_.next_seq();
    seen_tick_ = now_tick();
}

void MissionAudio::end() {
    // Destroy des Skripts (c1m1a_message_4e6b20 Nachricht 2).
    if (voice_) voice_->stop();
    if (speech_) speech_->forget_all();
    stop_effects();
    wounded_.clear();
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
    music_since_ = now_tick();
    return true;
}

void MissionAudio::play_dialogue(int number, std::string_view name, const mission::DialogueDef& def) {
    const std::vector<audio::SpeechLine> lines = speech_lines(def);
    voice_->play(number, std::string(name), lines);
    dialogue_ = def;
    line_started();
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

void MissionAudio::play_voice(int group, int entry) {
    if (!sound_.ready()) return;
    ++current_.requested;
    audio::VoiceStart v;
    v.pcm = voice_pcm(group, entry);
    if (!v.pcm) return;
    v.bus = audio::Bus::Sfx;
    v.volume = static_cast<float>(kVoiceVolume) / 255.0f;
    v.priority = kVoicePriority;
    if (sound_.mixer().start(v) == audio::kNoChannel) return;
    ++current_.played;
    ++effects_total_;
}

audio::Channel MissionAudio::follow_effect(audio::Channel channel, int effect, std::optional<vec3> position) {
    const bool heard = position && listener_.has_listener() && defs_ &&
                       !audio::culled(listener_.listener(), *position, defs_->at(effect).max_distance);
    if (!heard) {
        if (channel != audio::kNoChannel) sound_.stop(channel);
        return audio::kNoChannel;
    }
    if (channel == audio::kNoChannel) return play_effect(effect, position);
    if (sound_.ready()) sound_.mixer().set_voice_spatial(channel, *position, vec3{});
    return channel;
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

void MissionAudio::on_event(const std::vector<game::GameEvent>& batch, size_t index) {
    using game::EventKind;
    const game::GameEvent& e = batch[index];
    const EffectRule* rule = nullptr;
    std::optional<vec3> pos = e.pos;
    Cue cue_kind = Cue::Order;
    switch (e.kind) {
        case EventKind::SequenceSample:
            // ORIGINAL: C1M6 SS3 (0x4e35f0) plays the sequence music through the dialogue channel.
            play_music(-1);
            sound_.play_dialogue(e.a);
            return;
        case EventKind::BeaconSound:
            stop_beacon();
            if (e.a >= 0) beacon_ = play_effect(e.a, e.pos);
            return;
        case EventKind::WeaponFired:
            if (!rules_.weapon_fired) return original_weapon(batch, index);
            rule = &rules_.weapon_fired;
            cue_kind = Cue::Shot;
            break;
        case EventKind::ProjectileHit:
            if (!rules_.projectile_hit) return;  // Geschosse: Töne der Emitter, nicht gelesen (Kopf)
            rule = &rules_.projectile_hit;
            cue_kind = Cue::Hit;
            break;
        case EventKind::UnitKilled:
            if (!rules_.unit_killed) return original_death(e);
            rule = &rules_.unit_killed;
            cue_kind = Cue::Death;
            if (auto p = unit_position(e.unit)) pos = p;
            break;
        case EventKind::UnitDamaged:
            if (!rules_.unit_killed) original_wound(e);
            return;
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
    (void)cue_effect(cue_kind, effect, pos);
}

// Regeln des Originals

int MissionAudio::pick(int base, int count) {
    if (count <= 1 || !rng_) return base;
    return base + rng_->next() % count;
}

audio::Channel MissionAudio::cue_effect(Cue c, int effect, std::optional<vec3> pos) {
    CueCount& n = cues_[static_cast<size_t>(c)];
    ++n.requested;
    last_cue_sound_ = effect;
    const int culled = current_.culled;
    const audio::Channel ch = play_effect(effect, pos);
    if (ch != audio::kNoChannel) ++n.played;
    if (current_.culled != culled) ++n.culled;
    return ch;
}

namespace {

// Treffer: UnitDamaged desselben Schützen im selben Tick (Sofortschuss, game/weapons.cpp), vor seinem nächsten Schuss.
const game::GameEvent* same_tick_hit(const std::vector<game::GameEvent>& batch, size_t index) {
    const game::GameEvent& e = batch[index];
    for (size_t j = index + 1; j < batch.size(); ++j) {
        const game::GameEvent& x = batch[j];
        if (x.kind == game::EventKind::WeaponFired && x.unit == e.unit) return nullptr;
        if (x.kind == game::EventKind::UnitDamaged && x.other == e.unit) return &x;
    }
    return nullptr;
}

// Ziel der Einheit id; leer ohne Einheitenliste oder Einheit.
std::optional<game::units::UnitId> target_of_unit(const game::units::UnitList* units, game::units::UnitId id) {
    if (!units) return std::nullopt;
    if (const game::units::Unit* u = units->find(id)) return u->target;
    return std::nullopt;
}

// Typ der Einheit id; -1 ohne Einheitenliste oder Einheit.
int type_of_unit(const game::units::UnitList* units, game::units::UnitId id) {
    if (!units) return -1;
    if (const game::units::Unit* u = units->find(id)) return u->type;
    return -1;
}

// Treffer der Smart Rifle: Ton nach dem Typ des Ziels, gespielt an der Mündung bzw. am Ziel (at_target).
struct SmartHitSound {
    SoundPick pick;
    bool at_target = false;
};

SmartHitSound smart_hit_sound(const RifleSounds& r, int target_type) {
    if (target_type == r.plasma_type) return {r.smart_plasma, false};
    if (target_type == r.rhino_type || target_type == r.tanker_type) return {r.smart_armour, true};
    return {r.smart_hit, false};
}

}  // namespace

void MissionAudio::original_weapon(const std::vector<game::GameEvent>& batch, size_t index) {
    const game::GameEvent& e = batch[index];
    const auto types = game::units::type_table();
    if (e.b < 0 || e.b >= static_cast<int>(types.size())) return;
    const int32_t cls = types[static_cast<size_t>(e.b)].class_id;
    if (cls == kExplosionClass) {
        (void)cue_effect(Cue::Shot, kExplosionSound, e.pos);
        return;
    }
    if (cls != kSmartRifleClass && cls != kLightRifleClass) return;
    const game::GameEvent* hit = same_tick_hit(batch, index);
    const uint64_t key = static_cast<uint64_t>(e.unit) * 8u + static_cast<uint64_t>(e.a & 7);
    WeaponSound& w = weapon_sounds_[key];
    const bool busy = w.channel != audio::kNoChannel && sound_.ready() && sound_.mixer().playing(w.channel);
    if (!busy) w.channel = audio::kNoChannel;
    const RifleSounds& r = kRifles;
    if (cls == kLightRifleClass) {
        if (!hit) return;  // 0x462c80: Fehlschuss ohne Ton
        w.beam = true;
        w.last_hit_tick = now_tick();
        if (busy) {
            ++cues_[static_cast<size_t>(Cue::Shot)].busy;
            return;
        }
        w.channel = cue_effect(Cue::Shot, pick(r.beam_hit.base, r.beam_hit.count), e.pos);
        return;
    }
    if (!hit) {
        // Fehlschuss: Querschläger am Zielpunkt (Ziel der Einheit, sonst Mündung), ohne Kanalprüfung.
        std::optional<vec3> at = e.pos;
        if (const std::optional<game::units::UnitId> target = target_of_unit(units_, e.unit))
            if (auto p = unit_position(*target)) at = p;
        (void)cue_effect(Cue::Miss, pick(r.smart_miss.base, r.smart_miss.count), at);
        return;
    }
    if (busy) {
        ++cues_[static_cast<size_t>(Cue::Shot)].busy;
        return;
    }
    const SmartHitSound sh = smart_hit_sound(r, type_of_unit(units_, hit->unit));
    w.channel = cue_effect(Cue::Shot, pick(sh.pick.base, sh.pick.count), sh.at_target ? hit->pos : e.pos);
}

void MissionAudio::beam_tick() {
    // Nachricht 8 des Leichtgewehrs: Kanal aus, sobald seit dem letzten Treffer mehr als 0,3 s vergangen sind.
    for (auto& [key, w] : weapon_sounds_) {
        if (!w.beam || w.channel == audio::kNoChannel) continue;
        if (seconds_since(w.last_hit_tick) > static_cast<double>(kRifles.beam_stop_seconds)) {
            sound_.stop(w.channel);
            w.channel = audio::kNoChannel;
        }
    }
}

void MissionAudio::original_death(const game::GameEvent& e) {
    std::optional<vec3> pos = e.pos;
    if (auto p = unit_position(e.unit)) pos = p;
    const auto types = game::units::type_table();
    const int type = e.a;
    if (type >= 0 && type < static_cast<int>(types.size()))
        if (const DeathSound* d = death_sound(types[static_cast<size_t>(type)].class_id))
            (void)cue_effect(Cue::Death, pick(d->pick.base, d->pick.count), pos);
    // Schrei (low_health_notify_42c760 Bit 0x8000, 10 %), nur Einheiten mit Gesicht.
    if (!units_ || !rng_) return;
    const game::units::Unit* u = units_->find(e.unit);
    if (!u) return;
    if (rng_->next() % 100 >= kScreamChance) return;
    say(Cue::Scream, *u, pick(kScreamEntry, kScreamVariants));
}

void MissionAudio::original_wound(const game::GameEvent& e) {
    // low_health_notify_42c760 Bit 8: einmal je Einheit, wenn Gesundheit / Höchstwert unter 0,2 fällt.
    if (!units_ || !face_of_) return;
    const game::units::Unit* u = units_->find(e.unit);
    if (!u || u->max_health <= 0.0f || !u->alive()) return;
    if (wounded_[u->id]) return;
    if (u->health / u->max_health >= kWoundRatio) return;
    wounded_[u->id] = true;
    say(Cue::Wound, *u, pick(kWoundEntry, 2));
}

void MissionAudio::say(Cue c, const game::units::Unit& u, int entry) {
    // sound_say_for_unit_4f53c0: Gesicht des Platzes -> Sprachgruppe; unit_voice_event_42c190 nur ohne laufende Stimme.
    if (!face_of_) return;
    const int face = face_of_(u);
    const auto faces = game::units::face_table();
    if (face < 0 || face >= static_cast<int>(faces.size())) return;
    const int group = faces[static_cast<size_t>(face)].voice_group;
    CueCount& n = cues_[static_cast<size_t>(c)];
    auto it = unit_voices_.find(u.id);
    if (it != unit_voices_.end() && it->second != audio::kNoChannel && sound_.ready() &&
        sound_.mixer().playing(it->second)) {
        ++n.busy;
        return;
    }
    ++n.requested;
    ++current_.requested;
    last_cue_sound_ = group * 1000 + entry;
    if (!sound_.ready()) return;  // g_sound_enabled == 0: kein Kanal
    std::shared_ptr<const audio::PcmBuffer> pcm = voice_pcm(group, entry);
    if (!pcm) return;
    audio::VoiceStart v;
    v.pcm = std::move(pcm);
    v.bus = audio::Bus::Sfx;  // sound_say_channel_4f5350: Lautstärke SFX
    v.volume = static_cast<float>(kVoiceVolume) / 255.0f;
    v.priority = kVoicePriority;
    const audio::Channel ch = sound_.mixer().start(v);  // 2D: Sprachdateien haben Modus 0x2000
    unit_voices_[u.id] = ch;
    if (ch != audio::kNoChannel) {
        ++n.played;
        ++effects_total_;
        ++current_.played;
    }
}

std::shared_ptr<const audio::PcmBuffer> MissionAudio::voice_pcm(int group, int entry) {
    const int key = group * 1000 + entry;
    if (auto it = voice_cache_.find(key); it != voice_cache_.end()) return it->second;
    if (voice_tried_[key]) return nullptr;
    voice_tried_[key] = true;
    const std::string_view path = audio::voice_path(group, entry);
    if (path.empty()) {
        rlog::warn("Ton des Einsatzes: Sprachgruppe %d Eintrag %d ohne Pfad", group, entry);
        return nullptr;
    }
    // voice_samples_load_4f45d0: zuerst die Sprachfassung, dann der Pfad der Tabelle.
    std::optional<std::vector<uint8_t>> bytes;
    if (audio::wants_localized_sound(config_.language_ext))
        bytes = fs_.read_all(audio::localized_sound_path(path, config_.language_ext));
    if (!bytes) bytes = fs_.read_all(path);
    if (!bytes) {
        rlog::warn("Ton des Einsatzes: %.*s fehlt", static_cast<int>(path.size()), path.data());
        return nullptr;
    }
    auto info = audio::parse_wav(*bytes);
    if (!info) return nullptr;
    auto pcm = audio::decode_wav(*info, *bytes);
    if (!pcm) return nullptr;
    auto shared = std::make_shared<const audio::PcmBuffer>(pcm.take());
    voice_cache_[key] = shared;
    return shared;
}

void MissionAudio::tick() {
    ++ticks_;
    if (config_.time && now_tick() > seen_tick_ + 1) resume_after_standstill();
    std::vector<game::GameEvent> batch;
    events_.read(cursor_, [&batch](const game::GameEvent& e) { batch.push_back(e); });
    for (size_t i = 0; i < batch.size(); ++i) on_event(batch, i);
    beam_tick();
    advance_voice();
    // Die eigenen Meldungen nicht noch einmal lesen.
    cursor_ = events_.next_seq();
    last_ = current_;
    current_ = Counts{};
    seen_tick_ = now_tick();
}

// Zeit (13.76)

uint64_t MissionAudio::now_tick() const {
    return config_.time ? config_.time->tick() : ticks_;
}

double MissionAudio::seconds_since(uint64_t from) const {
    if (config_.time) return config_.time->seconds_since(from);
    return from >= ticks_ ? 0.0 : static_cast<double>(ticks_ - from) / config_.tick_rate;
}

std::optional<double> MissionAudio::music_seconds() const {
    if (music_ < 0) return std::nullopt;
    return seconds_since(music_since_);
}

std::optional<double> MissionAudio::speech_seconds() const {
    if (!voice_->line() || line_silent_) return std::nullopt;
    return seconds_since(line_since_);
}

void MissionAudio::line_started() {
    line_ = voice_->line_index();
    line_since_ = now_tick();
    line_silent_ = false;
}

void MissionAudio::advance_voice() {
    voice_->tick();
    if (voice_->active() && voice_->line_index() != line_) line_started();
    for (const audio::VoiceEnd& end : voice_->finished()) {
        game::GameEvent e;
        e.kind = game::EventKind::DialogueFinished;
        e.a = end.number;
        e.b = end.end_value;
        e.text = end.name;
        events_.push(std::move(e));
    }
}

void MissionAudio::restart_dialogue() {
    const std::string name = voice_->name();  // play() ersetzt den Namen des laufenden Ablaufs
    voice_->play(voice_->number(), name, speech_lines(dialogue_));
    line_started();
}

void MissionAudio::mute_line() {
    speech_->stop_all();
    line_silent_ = voice_->active();
}

// Die Welt stand: Ticks der Zeitquelle ohne Ton-Phase und ohne Sprung (Einblende nach dem Laden, Pause). Das Gerät hat
// weitergespielt, eine Stimme kann weder anhalten noch spulen. Ein Ablauf, der noch keinen Tick lief, beginnt neu (das
// ändert die Logik nicht), sonst bleibt der Rest der Zeile stumm. Die Musik hängt nicht an der Logik und läuft weiter.
void MissionAudio::resume_after_standstill() {
    if (!voice_->active() || line_since_ > seen_tick_) return;
    if (voice_->elapsed_ticks() == 0)
        restart_dialogue();
    else
        mute_line();
}

void MissionAudio::stop_beacon() {
    if (beacon_ != audio::kNoChannel) sound_.stop(beacon_);
    beacon_ = audio::kNoChannel;
}

void MissionAudio::stop_effects() {
    stop_beacon();
    for (const auto& [key, w] : weapon_sounds_)
        if (w.channel != audio::kNoChannel) sound_.stop(w.channel);
    weapon_sounds_.clear();
    for (const auto& [id, channel] : unit_voices_)
        if (channel != audio::kNoChannel && sound_.ready()) sound_.mixer().stop(channel);
    unit_voices_.clear();
}

void MissionAudio::on_jump(const TimeSource& time, JumpReason why) {
    ++jumps_handled_;
    switch (why) {
        case JumpReason::SceneChange:
            // Was gerade läuft, gehört zur neuen Szene (Create des Skripts vor dem Sprung): von vorn.
            if (voice_->active()) restart_dialogue();
            break;
        case JumpReason::Load:
            // Der alte Stand ist weg: kein Dialogende, keine alten Ereignisse, kein Doppler aus der alten Lage.
            voice_->stop();
            wounded_.clear();
            listener_.reset();
            cursor_ = events_.next_seq();
            break;
        case JumpReason::Skip:
            // Die übersprungene Zeit ist vorbei: der Kopf läuft um die Lücke weiter, der Rest der Zeile bleibt stumm.
            // Abstand 1 ist keine Lücke: Ein Sprung ohne Versatz (Filmabbruch, Ende eines Zeitraffers) kann mitten in
            // einem Tick vor der Ton-Phase kommen, und der Kopf liefe sonst einen Tick zu weit (die Logik wiche ab).
            if (time.tick() > seen_tick_ + 1)
                for (uint64_t t = seen_tick_; t < time.tick() && voice_->active(); ++t) advance_voice();
            mute_line();
            break;
    }
    stop_effects();
    // Das Stück läuft im Gerät weiter und kann nicht spulen: von vorn, die Stelle zählt ab jetzt.
    if (music_ >= 0) play_music(music_);
    seen_tick_ = time.tick();
}

namespace {

// "sounds": laufender Sprechkopf (tick_rate: Ticks je Sekunde).
void append_dialog_lines(std::vector<std::string>& out, const MissionAudio& a, int tick_rate) {
    char buf[256];
    const audio::Voice& v = a.voice();
    const audio::SpeechLine* l = v.line();
    if (!l) {
        out.emplace_back("dialog: keiner");
        return;
    }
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
    std::snprintf(buf, sizeof buf, "dialog_rest_s: %.2f", static_cast<double>(rest) / static_cast<double>(tick_rate));
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "dialog_deckkraft: %.3f", static_cast<double>(v.alpha()));
    out.emplace_back(buf);
    if (const std::optional<double> s = a.speech_seconds()) {
        std::snprintf(buf, sizeof buf, "dialog_ton_stelle_s: %.2f", *s);
        out.emplace_back(buf);
    } else {
        out.emplace_back("dialog_ton_stelle_s: stumm");
    }
}

// "sounds": feste Regeln des Originals (Waffen, Tod, Rufe).
void append_rule_table_lines(std::vector<std::string>& out) {
    char buf[256];
    const RifleSounds& r = kRifles;
    std::snprintf(buf, sizeof buf,
                  "regel_waffen: smart_rifle 0x%x treffer %d+%d plasma %d+%d panzer %d+%d fehlschuss %d+%d; "
                  "leichtgewehr 0x%x %d bis %.1f s ohne treffer",
                  static_cast<unsigned>(kSmartRifleClass), r.smart_hit.base, r.smart_hit.count, r.smart_plasma.base,
                  r.smart_plasma.count, r.smart_armour.base, r.smart_armour.count, r.smart_miss.base,
                  r.smart_miss.count, static_cast<unsigned>(kLightRifleClass), r.beam_hit.base,
                  static_cast<double>(r.beam_stop_seconds));
    out.emplace_back(buf);
    std::string deaths = "regel_tod:";
    for (const DeathSound& d : kDeathSounds) {
        std::snprintf(buf, sizeof buf, " 0x%x=%d+%d", static_cast<unsigned>(d.class_id), d.pick.base, d.pick.count);
        deaths += buf;
    }
    out.push_back(deaths);
    std::snprintf(buf, sizeof buf, "regel_rufe: schrei 0x%x+%d bei %d %%, verwundet 0x%x+2 unter %.1f", kScreamEntry,
                  kScreamVariants, kScreamChance, kWoundEntry, static_cast<double>(kWoundRatio));
    out.emplace_back(buf);
}

// "sounds": Zähler je Ereignisart.
void append_cue_lines(std::vector<std::string>& out, const MissionAudio& a) {
    char buf[256];
    static constexpr const char* kCueNames[] = {"schuss",    "fehlschuss", "tod",    "schrei",
                                                "verwundet", "befehl",     "treffer"};
    for (size_t i = 0; i < static_cast<size_t>(MissionAudio::Cue::Count); ++i) {
        const MissionAudio::CueCount& c = a.cue(static_cast<MissionAudio::Cue>(i));
        std::snprintf(buf, sizeof buf,
                      "zähler_%s: angefordert %" PRIu64 ", gespielt %" PRIu64 ", ausgeschlossen %" PRIu64
                      ", belegt %" PRIu64,
                      kCueNames[i], c.requested, c.played, c.culled, c.busy);
        out.emplace_back(buf);
    }
}

}  // namespace

std::vector<std::string> MissionAudio::debug_lines() const {
    std::vector<std::string> out;
    char buf[256];
    append_dialog_lines(out, *this, config_.tick_rate);
    const audio::Voice& v = *voice_;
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
    // Regeln (w7-hud-ton): Quelle je Ereignisart und Zähler.
    auto src = [](bool own) { return own ? "eigen" : "original"; };
    std::snprintf(buf, sizeof buf, "regeln: schuss %s, treffer %s, tod %s, befehl %s; zufall %s; gesichter %s",
                  src(static_cast<bool>(rules_.weapon_fired)), rules_.projectile_hit ? "eigen" : "keine",
                  src(static_cast<bool>(rules_.unit_killed)), rules_.order_issued ? "eigen" : "keine",
                  rng_ ? "eigener" : "keiner (erste Variante, keine Rufe)", face_of_ ? "ja" : "nein");
    out.emplace_back(buf);
    append_rule_table_lines(out);
    append_cue_lines(out, *this);
    std::snprintf(buf, sizeof buf, "letzter_ton: %d", last_cue_sound_);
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
    if (const std::optional<double> s = music_seconds()) {
        std::snprintf(buf, sizeof buf, "musik_stelle_s: %.2f", *s);
        out.emplace_back(buf);
    }
    std::snprintf(buf, sizeof buf, "zeitquelle: %s, sprünge %" PRIu64, config_.time ? "schleife" : "eigene takte",
                  jumps_handled_);
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "stimmen: %d", sound_.active_voices());
    out.emplace_back(buf);
    out.emplace_back(std::string("tonsystem: ") + (sound_.ready() ? "bereit" : "aus"));
    return out;
}

void MissionAudio::register_debug(debug::Registry& registry) {
    reg_ = debug::Registration(registry, registry.add("sounds",
                                                      "sounds: Ton des Einsatzes (Sprechkopf mit Restdauer, Effekte im "
                                                      "letzten Tick, Regeln und Zähler je Ereignisart, Hörer, "
                                                      "Ladegruppen, Musik)",
                                                      [this](const debug::Args&, debug::Output& out) {
                                                          for (const std::string& line : debug_lines()) out.line(line);
                                                          return debug::Outcome::done();
                                                      }));
}

}  // namespace restta::app
