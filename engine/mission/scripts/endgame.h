// Missionsskript ENDGAME (Klasse 0x1d = 29): die Endsequenz und der Abspann (#3251, #3547).
//
// Gelesen am Nachbau des Handlers (src/re/game/text_w24_8.cpp, entry_1d_message_4ecc50 0x4ecc50, 0x5e8 Byte, Daten 0x48
// Byte) und den Helfern (Nvidia-Stand, Basis 0x400000):
//   0x4ecbf0 table_entry_init_id1d  trägt Klasse 0x1d mit Handler 0x4ecc50 und Daten 0x48 ein; Aufrufer ist
//                                   tables_register_all_51aa30 (nicht tables_register_all_4ed8e0). fn_4edb00 sucht die
//                                   Klasse des Levels in derselben 500er-Tabelle (table_500_find_by_key_5382c0) und
//                                   findet sie: ENDGAME HAT ein Missionsskript (die frühere Annahme "nicht registriert"
//                                   in architektur.md 16 war falsch).
//   0x4ed240 name_list_draw         zeichnet die Namensliste (Zeichennachricht 0x10, Art 1)
//   0x4ed5b0 dispatch_effect_1c13   fünf Effekte 0x2e2 an 0x57ca80 (Create)
//   0x4ed6e0 orbit_camera_update    Kreisfahrt der Kamera um (698, 547, 1,7)
//   0x4ed860 set_flags_clear_unit_bits  HUD und Einheiten aus, st_UserInput Bit 0x200 (nur Esc, Aktion 0x934)
//
// Es ist KEIN Film: Die Exe kennt nur drei Pfade mit ".avi" (0x58cf10, 0x58cf2c, 0x58cf44: die Intro-Filme der
// Videotabelle 0x58cf04), fmv/ enthält nur diese drei. Der Abspann ist die Skriptsequenz Export/SSE/theend/endseq.SSE
// (0x584b54, 398400 Einheiten bei 4800 je Sekunde = 83 s, Flug von Landungsschiffen und Jägern über der Karte
// queen_dead) und danach eine Namensliste, die der Handler selbst über einer Kreisfahrt der Kamera zeichnet. Musik ist
// die Stufenmusik der Leveltabelle (+0x70 = 9, Sound/Music/endgame.wav).
//
// Zustand +0x0c (Phase) und Schalter +0x08, wie im Handler:
//   Phase 0  Sequenz: Create lädt die Modelle (TacfighterEndSeq, Tacfighter, CaptureBoat, DropshipEndSeq, Dropship,
//            DS10 .pow), die Sequenz endseq.SSE (Instanz der Klasse 0x1f, +0x14/+0x18), fünf Effekte, Eingabe frei.
//            Je Bild (Nachricht 8) HUD aus; sonst geschieht nichts, bis die Sequenz 0xc13 meldet. Esc zählt hier nicht.
//   0xc13    Phase 4, Schalter 2|4 (Blende aus läuft, Wechsel offen), Blende auf Schwarz in 3 s, Gruppe -1, Zeile -1,
//            Lage +0x40 = Höhe der Anzeige, Geschwindigkeit +0x44 = 1, Kreisfahrt einmal, Ton 0x87 an der Mitte.
//   Phase 4  Bei Schalter 1|2 (Blende läuft) nichts. Kreisfahrt je Bild. Schalter 4: Blende ein in 3 s (Schalter 1),
//            Schalter 0x10 (Liste) und 0x80, Gruppe 0. Sonst scrollt die Liste: Lage -= dt * Geschwindigkeit * 32;
//            ab Lage < -32 eine Zeile weiter (+32; Überschrift +16; Gruppenende +102,4, nächste Gruppe). Die
//            Geschwindigkeit wächst je Sekunde um 1 bis 3, solange die Überschrift der Gruppe über Zeile 953 liegt.
//            Nach Gruppe 79: Schalter 0x10 aus, 2|4, Phase 5, Zähler +0x10 = 5 s, Blende aus in 1 s.
//   Phase 5  Schalter 4: Blende ein in 1 s (Schalter 1), Schalter 0x40 (Schlusstext, Locale-Zeile 1001, Deckkraft
//            +0x24 wächst in 1 s auf 1). Sonst zählt +0x10 um dt herunter; unter 0: Schalter 2, Blende aus in 1 s,
//            0x924 mit 1 (Sieg) an den Einsatz, Schalter 0x40 aus.
//   0x934    (Esc) nur in Phase 4 und 5: Schalter 2, Blende aus in 1 s, Liste und Text aus, Phase 6, 0x924 mit 1.
//   0x1016   (Blende fertig) löscht die Schalter 1|2; bei 0x80 gibt der Handler die Eingabe der Wurzel frei.
//   0xc13 des Besitzers kommt von der Sequenz, 0x1616 (ETacFFade) schickt die Sequenz an das HUD (0x5b7ef0).
// Das Ende ist 0x924 mit 1 (Ziele erreicht): der Einsatz endet wie nach jedem Sieg, die Wurzel geht danach ins
// Hauptmenü, weil ENDGAME der letzte Eintrag der Leveltabelle ist (game/flow.cpp, kLastCampaignLevel 0x18).
//
// ABWEICHUNGEN:
//   - Namen: g_names_57cabc (95 Namen der Mitwirkenden) steht nur in der Exe; sie stehen nicht im Repo (Entscheidung
//     13.1, öffentliches Repo). Die Tabelle kennt je Gruppe die Überschrift (Locale-Zeile 921 bis 1000) und die Zahl
//     der Namen samt Nummern; das HUD zeichnet Überschriften und Schlusstext, die Namenszeilen bleiben leer, der Ablauf
//     und die Dauer bleiben wie im Original.
//   - Die fünf Effekte (Partikel), der Ton 0x87 (Eintrag 135 der Effekttabelle ist ein C1M3-Ton; die Tabelle dieses
//     Rufs ist nicht geklärt), ships_set_flag4 (0x4ed6b0) und die Schalter, die set_flags_clear_unit_bits setzt
//     (Einheiten verbergen), sind nicht umgesetzt. Das Strike-Team steht (UnitScripted), damit weder die Karte noch das
//     Wanzenloch H_1 den Abspann stört.
//   - ETacFFade (Befehl 4 des Jägers, in endseq.SSE bei 112960 Einheiten = 23,5 s der Komponente "Scene Root", 1,3 s
//   vor
//     dem Schnitt der Kamera bei 24,8 s) schickt 0x1616 an das HUD (Zustand 0x47f8, Handler um 0x52e82f). Das ist hier
//     ein kurzes Abblenden nach Schwarz (1,2 s) und Aufblenden (1,0 s); die Dauern sind vermutet (nicht gelesen).
//   - Zeiten: Das Original rechnet mit frame_seconds_avg (geglättet), hier die Tickdauer.
#pragma once

#include "game/fade.h"
#include "mission/script.h"

#include <array>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Sequenz der Endsequenz (0x584b54) und ihre Kennung.
inline constexpr std::string_view kEndgameSequencePath = "Export/SSE/theend/endseq.SSE";
inline constexpr int32_t kEndgameSequenceId = 0;
// 0x1616: ETacFFade (Befehl 4 des Jägers der Schlusssequenz) an das HUD; als SequenceMessage a = 0x1616.
inline constexpr int32_t kEndgameMessageFade = 0x1616;
// Locale-Zeile des Schlusstextes (0x3e9) und der ersten Überschrift (0x399).
inline constexpr int kEndgameFinalTextLine = 1001;
inline constexpr int kEndgameCreditsFirstLine = 921;

// Eine Gruppe der Namensliste (g_name_groups_57cc38, 80 Gruppen zu 97 Wörtern): Überschrift als Locale-Zeile, dahinter
// die Nummern der Namen in g_names_57cabc (0 bis 94, Ende mit -1).
inline constexpr int kEndgameMaxNames = 12;
struct EndgameCreditGroup {
    int16_t title_line;
    int16_t names;                               // Zahl der Namen
    std::array<uint8_t, kEndgameMaxNames> name;  // Nummern in g_names_57cabc
};
inline constexpr int kEndgameGroupCount = 80;  // Obergrenze 0x50 in 0x4ecc50
std::span<const EndgameCreditGroup> endgame_credit_groups();
// Nummer des Namens k der Gruppe g; -1 hinter dem letzten (wie die Endmarke der Exe).
int endgame_credit_name(int group, int k);

// Maße der Liste (Konstanten 0x55c75c, 0x55c568, 0x55c90c, 0x55c910, 0x55c340, 0x55c30c).
inline constexpr float kEndgameLineStep = 32.0f;
inline constexpr float kEndgameTitleExtra = 16.0f;
inline constexpr float kEndgameGroupGap = 102.4f;
inline constexpr float kEndgameSpeedMax = 3.0f;
inline constexpr int kEndgameFastAfterLine = 953;   // 0x3b9: ab dieser Überschrift (größer) wächst die Geschwindigkeit
inline constexpr double kEndgameFadeCredits = 3.0;  // Blende vor und nach Beginn der Liste (0xc13, Zeile 4)
inline constexpr double kEndgameFadeOutro = 1.0;    // Blenden am Ende der Liste und des Schlusstextes
inline constexpr double kEndgameDipOut = 1.2;     // ETacFFade: Blende aus (vermutet, 23,5 s bis zum Schnitt bei 24,8 s)
inline constexpr double kEndgameDipIn = 1.0;      // und wieder ein (vermutet)
inline constexpr double kEndgameOutroHold = 5.0;  // +0x10 beim Eintritt in Phase 5

// Kreisfahrt (orbit_camera_update_4ed6e0): Mitte 0x57ca80, Höhe über der Mitte 76, Winkelgeschwindigkeit 0.05
// (0x55c360), Halbmesser 76 bis 170 (0x55c91c, 0x55c918), Änderung des Halbmessers mit der halben
// Winkelgeschwindigkeit.
inline constexpr vec3 kEndgameCentre{698.0f, 547.0f, 1.7f};
inline constexpr float kEndgameOrbitHeight = 76.0f;
inline constexpr float kEndgameOrbitRadiusMin = 76.0f;
inline constexpr float kEndgameOrbitRadiusMax = 170.0f;
inline constexpr double kEndgameOrbitRate = 0.05;

// Zeile der Liste: y = obere Kante in Pixeln, line -1 = Überschrift der Gruppe.
struct EndgameCreditRow {
    float y = 0.0f;
    int group = 0;
    int line = -1;
};
// Sichtbare Zeilen wie name_list_draw_4ed240 (Zeichnung ab scroll, bis height).
std::vector<EndgameCreditRow> endgame_credit_rows(int group, int line, float scroll, float height);

// Lage der Liste (+0x20, +0x28, +0x40, +0x44) und ihr Schritt (Nachricht 8 in Phase 4, 0x4ecdb7 bis 0x4ece9b).
struct EndgameScroll {
    float y = 0.0f;      // Lage der obersten Zeile in Pixeln
    float speed = 1.0f;  // Vielfaches von 32 Pixeln je Sekunde
    int group = 0;       // Gruppe
    int line = -1;       // Zeile der Gruppe, -1 = Überschrift

    // Um dt Sekunden weiter; false, wenn die letzte Gruppe durch ist.
    bool advance(double dt);

private:
    bool next_line();
};

// Dauer des Abspanns in Sekunden bei fester Tickdauer, von der Lage height bis zum Ende der Liste ohne Blenden (Tests
// und Läufe: so viele Ticks braucht ein Lauf bis zum Sieg).
double endgame_credits_seconds(float height, double tick);

class EndgameScript final : public MissionScript {
public:
    // Zustand +0x0c.
    enum class Phase : int { Sequence = 0, Credits = 4, Outro = 5, Done = 6 };

    // Höhe der Anzeige in Pixeln für die Anfangslage der Liste (+0x40 = display_get()->+0x14).
    explicit EndgameScript(float display_height = 480.0f);

    std::string_view name() const override { return "ENDGAME"; }
    void create(ScriptHost& host) override;
    void tick(ScriptHost& host, double seconds) override;
    void destroy(ScriptHost& host) override;
    std::string debug_state() const override;

    // Nur lesen (Tests, Debug).
    Phase phase() const { return phase_; }
    uint32_t flags() const { return flags_; }
    int group() const { return roll_.group; }
    int line() const { return roll_.line; }
    float scroll() const { return roll_.y; }
    float speed() const { return roll_.speed; }
    float text_alpha() const { return text_alpha_; }
    float fade() const { return fade_.value; }
    bool finished() const { return finished_; }
    bool fading() const { return (flags_ & (kFadeIn | kFadeOut)) != 0; }

    // Schalter +0x08.
    static constexpr uint32_t kFadeIn = 0x1;      // Blende ein läuft
    static constexpr uint32_t kFadeOut = 0x2;     // Blende aus läuft
    static constexpr uint32_t kPending = 0x4;     // der Wechsel nach der Blende steht aus
    static constexpr uint32_t kList = 0x10;       // Namensliste zeichnen
    static constexpr uint32_t kFinalText = 0x40;  // Schlusstext zeichnen
    static constexpr uint32_t kReleaseInput = 0x80;

private:
    void read_events(ScriptHost& host);
    void on_sequence_end(ScriptHost& host);  // 0xc13
    void on_skip(ScriptHost& host);          // 0x934
    void on_fade_done();                     // 0x1016
    void start_dip();                        // ETacFFade
    void fade_to(float target, double seconds, uint32_t flag);
    void credits_tick(ScriptHost& host, double seconds);
    void end_credits();
    void outro_tick(ScriptHost& host, double seconds);
    void orbit_update(ScriptHost& host, double seconds);
    void publish(ScriptHost& host) const;

    float display_height_;
    Phase phase_ = Phase::Sequence;
    uint32_t flags_ = 0;
    double countdown_ = 0.0;   // +0x10
    EndgameScroll roll_;       // +0x20, +0x28, +0x40, +0x44
    float text_alpha_ = 0.0f;  // +0x24
    double orbit_angle_ = 0.0;
    float orbit_radius_ = kEndgameOrbitRadiusMax;  // 0x584588
    bool orbit_shrinks_ = true;                    // 0x58458c = 1
    bool finished_ = false;
    bool dip_ = false;  // ETacFFade: nach Schwarz wieder aufblenden
    uint64_t cursor_ = 0;
    game::FadeState fade_;
};

}  // namespace restta::mission::scripts
