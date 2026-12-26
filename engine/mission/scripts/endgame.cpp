// Missionsskript ENDGAME (Klasse 0x1d). Ablauf und Belege im Kopf von endgame.h.
#include "mission/scripts/endgame.h"

#include "mission/mission_task.h"
#include "mission/scripts/script_support.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace restta::mission::scripts {

using game::FadeStep;

namespace {

constexpr double kPi = 3.14159265358979323846;

}  // namespace

std::vector<EndgameCreditRow> endgame_credit_rows(int group, int line, float scroll, float height) {
    std::vector<EndgameCreditRow> rows;
    float y = scroll;
    while (y < height && group >= 0 && group < kEndgameGroupCount) {
        rows.push_back({y, group, line});
        if (line < 0) y += kEndgameTitleExtra;
        y += kEndgameLineStep;
        ++line;
        if (line >= 0 && endgame_credit_name(group, line) < 0) {
            // Gruppenende: Abstand, nächste Gruppe mit Überschrift (hinter der letzten endet die Zeichnung).
            y += kEndgameGroupGap;
            ++group;
            line = -1;
        }
    }
    return rows;
}

bool EndgameScroll::advance(double dt) {
    const float step = static_cast<float>(dt);
    const std::span<const EndgameCreditGroup> groups = endgame_credit_groups();
    if (speed < kEndgameSpeedMax && group >= 0 && group < kEndgameGroupCount &&
        groups[static_cast<size_t>(group)].title_line > kEndgameFastAfterLine)
        speed = std::min(kEndgameSpeedMax, speed + step);
    y -= step * speed * kEndgameLineStep;
    while (y < -kEndgameLineStep)
        if (!next_line()) return false;
    return true;
}

// Eine Zeile weiter (L_4ece2f). false: die letzte Gruppe ist durch.
bool EndgameScroll::next_line() {
    y += kEndgameLineStep;
    ++line;
    if (line <= 0) {
        y += kEndgameTitleExtra;
        return true;
    }
    if (endgame_credit_name(group, line) >= 0) return true;
    y += kEndgameGroupGap;
    ++group;
    line = -1;
    return group < kEndgameGroupCount;
}

double endgame_credits_seconds(float height, double tick) {
    EndgameScroll r;
    r.y = height;
    r.group = 0;
    double seconds = 0.0;
    while (seconds < 36000.0) {
        seconds += tick;
        if (!r.advance(tick)) break;
    }
    return seconds;
}

EndgameScript::EndgameScript(float display_height) : display_height_(display_height) {
    fade_.value = 1.0f;  // das Bild ist sichtbar
}

void EndgameScript::create(ScriptHost& host) {
    host.log("ENDGAME: Create");
    // Five columns of dust (dispatch_effect_1c13_4ed5b0, points 0x57ca80).
    constexpr std::array<vec3, 5> kDust = {{{698.0f, 547.0f, 1.7f},
                                            {706.0f, 622.0f, 0.9f},
                                            {667.0f, 568.0f, 30.0f},
                                            {684.0f, 577.0f, 1.9f},
                                            {661.0f, 547.0f, 16.7f}}};
    for (const vec3& p : kDust) host.show({.kind = ScriptVisual::Kind::EndgameDust, .at = p});
    cursor_ = host.events().next_seq();
    // Das Strike-Team steht: weder die Karte noch das Wanzenloch H_1 stören die Endsequenz (Abweichung im Kopf).
    host.units().for_each([](game::units::Unit& u) {
        if (u.side == game::units::Side::Human) u.flags |= game::units::UnitScripted;
    });
    (void)start_sequence(host.events(), kEndgameSequenceId, kEndgameSequencePath, game::kSequenceCamera);
    publish(host);
}

void EndgameScript::destroy(ScriptHost& host) {
    host.log("ENDGAME: Destroy");
    host.camera_release();
    host.status().end_view = EndView{};
}

void EndgameScript::tick(ScriptHost& host, double seconds) {
    read_events(host);
    game::FadeRequest reached;
    if (game::fade_step(fade_, static_cast<float>(seconds), &reached) == FadeStep::Reached) on_fade_done();
    if (!finished_ && (flags_ & (kFadeIn | kFadeOut)) == 0) {
        if (phase_ == Phase::Credits) credits_tick(host, seconds);
        if (phase_ == Phase::Outro) outro_tick(host, seconds);
    }
    publish(host);
}

void EndgameScript::read_events(ScriptHost& host) {
    host.events().read(cursor_, [&](const game::GameEvent& e) {
        if (e.kind == EventKind::SequenceEnded && e.a == kEndgameSequenceId)
            on_sequence_end(host);
        else if (e.kind == EventKind::SequenceMessage && e.a == kEndgameMessageFade && phase_ == Phase::Sequence)
            start_dip();  // ETacFFade (vermutet, Kopf)
        else if (e.kind == EventKind::ScriptSignal && e.text == kSignalSkip)
            on_skip(host);
    });
}

void EndgameScript::fade_to(float target, double seconds, uint32_t flag) {
    flags_ |= flag;
    game::fade_begin(fade_, target, static_cast<float>(seconds));
}

// ETacFFade (0x1616 an das HUD): kurz nach Schwarz und zurück, am Schnitt der Kamera (Kopf von endgame.h).
void EndgameScript::start_dip() {
    dip_ = true;
    fade_to(0.0f, kEndgameDipOut, kFadeOut);
}

// 0xc13: die Sequenz ist zu Ende. Blende auf Schwarz, dann beginnt die Liste.
void EndgameScript::on_sequence_end(ScriptHost& host) {
    if (phase_ != Phase::Sequence) return;
    host.log("ENDGAME: Scripted sequence ended, credits");
    phase_ = Phase::Credits;
    dip_ = false;
    fade_to(0.0f, kEndgameFadeCredits, kFadeOut | kPending);
    countdown_ = 2.5;
    roll_ = EndgameScroll{display_height_, 1.0f, -1, -1};
    text_alpha_ = 0.0f;
    orbit_update(host, 0.0);
}

// 0x934: Esc, nur in Phase 4 und 5.
void EndgameScript::on_skip(ScriptHost& host) {
    if (phase_ != Phase::Credits && phase_ != Phase::Outro) return;
    host.log("ENDGAME: Skipped");
    fade_to(0.0f, kEndgameFadeOutro, kFadeOut);
    roll_.group = 0;
    roll_.line = 0;
    flags_ = 0;  // Liste und Schlusstext aus (der Handler löscht alle Schalter)
    phase_ = Phase::Done;
    countdown_ = 0.0;
    text_alpha_ = 0.0f;
    finished_ = true;
    host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
}

// 0x1016: Blende fertig.
void EndgameScript::on_fade_done() {
    flags_ &= ~(kFadeIn | kFadeOut);
    if (dip_) {  // das Bild war schwarz: wieder auf
        dip_ = false;
        fade_to(1.0f, kEndgameDipIn, kFadeIn);
    }
    flags_ &= ~kReleaseInput;  // der Handler gibt dann die Eingabe der Wurzel frei (input_dispatch_1018_1017)
}

void EndgameScript::credits_tick(ScriptHost& host, double seconds) {
    orbit_update(host, seconds);
    if (flags_ & kPending) {
        flags_ &= ~kPending;
        fade_to(1.0f, kEndgameFadeCredits, kFadeIn);
        flags_ |= kList | kReleaseInput;
        ++roll_.group;  // -1 -> 0
        host.log("ENDGAME: Credits");
        return;
    }
    if (!roll_.advance(seconds)) end_credits();
}

// L_4ece9b: Liste zu Ende, Blende aus, Schlusstext folgt.
void EndgameScript::end_credits() {
    flags_ &= ~(kList | 0x20u);
    phase_ = Phase::Outro;
    roll_.group = 0;
    countdown_ = kEndgameOutroHold;
    text_alpha_ = 0.0f;
    fade_to(0.0f, kEndgameFadeOutro, kFadeOut | kPending);
}

void EndgameScript::outro_tick(ScriptHost& host, double seconds) {
    if (flags_ & kPending) {
        flags_ &= ~kPending;
        fade_to(1.0f, kEndgameFadeOutro, kFadeIn);
        flags_ |= kFinalText;
        return;
    }
    countdown_ -= seconds;
    if (countdown_ < 0.0) {
        fade_to(0.0f, kEndgameFadeOutro, kFadeOut);
        flags_ &= ~kFinalText;
        countdown_ = 0.0;
        finished_ = true;
        host.log("ENDGAME: Mission completed");
        host.finish(MissionOutcome::Won, "Mission completed");  // 0x924 mit 1
    }
    text_alpha_ = std::min(1.0f, text_alpha_ + static_cast<float>(seconds));
}

// orbit_camera_update_4ed6e0: Kreisfahrt um die Mitte, Halbmesser zwischen 76 und 170.
void EndgameScript::orbit_update(ScriptHost& host, double seconds) {
    const double step = seconds * kEndgameOrbitRate;
    orbit_angle_ = std::fmod(orbit_angle_ + step, 2.0 * kPi);
    const float delta = static_cast<float>(step * 0.5);
    if (!orbit_shrinks_) {
        orbit_radius_ += delta;
        if (orbit_radius_ > kEndgameOrbitRadiusMax) {
            orbit_radius_ = kEndgameOrbitRadiusMax;
            orbit_shrinks_ = true;
        }
    } else {
        orbit_radius_ -= delta;
        if (orbit_radius_ < kEndgameOrbitRadiusMin) {
            orbit_radius_ = kEndgameOrbitRadiusMin;
            orbit_shrinks_ = false;
        }
    }
    const vec3 eye{kEndgameCentre.x + static_cast<float>(std::cos(orbit_angle_)) * orbit_radius_,
                   kEndgameCentre.y + static_cast<float>(std::sin(orbit_angle_)) * orbit_radius_,
                   kEndgameCentre.z + kEndgameOrbitHeight};
    host.camera_hold(kEndgameCentre, eye);
}

void EndgameScript::publish(ScriptHost& host) const {
    EndView& v = host.status().end_view;
    v.active = true;
    v.hud_hidden = true;  // send_714 mit 1 je Bild
    v.fade = fade_.value;
    v.credits = (flags_ & kList) != 0;
    v.final_text = (flags_ & kFinalText) != 0;
    v.text_alpha = text_alpha_;
    v.group = roll_.group;
    v.line = roll_.line;
    v.scroll = roll_.y;
}

std::string EndgameScript::debug_state() const {
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "endgame_phase: %d\nendgame_schalter: 0x%x\nendgame_gruppe: %d\nendgame_zeile: %d\n"
                  "endgame_lage: %.1f\nendgame_tempo: %.2f\nendgame_blende: %.2f",
                  static_cast<int>(phase_), static_cast<unsigned>(flags_), roll_.group, roll_.line,
                  static_cast<double>(roll_.y), static_cast<double>(roll_.speed), static_cast<double>(fade_.value));
    return buf;
}

std::unique_ptr<MissionScript> make_endgame() {
    return std::make_unique<EndgameScript>();
}

}  // namespace restta::mission::scripts
