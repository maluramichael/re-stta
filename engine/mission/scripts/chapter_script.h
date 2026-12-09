// Gemeinsame Grundklasse der Missionsskripte von Kapitel 2 und 3 (Entscheidung 13.79, Paket w10-kapitel23): Verteilung
// der Ereignisse, Dialoge, Sequenzen, Zieltexte, Uhr der Taktikkarte, Wanzenlöcher, Rückholzone, Zählung des
// Strike-Teams und die kleinen Befehle an Einheiten. Die Handler der vierzehn Einsätze (C2: 0x4caaa0, 0x4c2db0,
// 0x4baeb0, 0x4c52f0, 0x4bdc00, 0x4b82f0, 0x4bffa0; C3: 0x4d3790, 0x4d5600, 0x4d7850, 0x4dccf0, 0x4e0640, 0x4e3ee0,
// 0x4e5600) sind im Original gleich gebaut: eine Nachrichtenfunktion mit Datenblock, Create (1), Destroy (2), je Bild
// (8) und die Nachrichten 0x9xx der Missionssteuerung, 0xc13 (Sequenz zu Ende) und 0x1717 (Sprechkopf fertig). Hier die
// Abbildung (Entscheidung 13.27):
//   0x913 Knoten betreten          -> ScriptSignal "node:<Notiz>"                    -> on_node
//   0x915 Landungsschiff gelandet  -> DropshipLanded (nur die erste, 13.27 c)        -> on_landed
//   0x918 Wanzenloch, 0x91a Terraner, 0x91b Bauwerk, 0x91c Bug tot -> UnitKilled     -> on_killed
//   0x928 Rückholung gerufen       -> RetrievalCalled                                -> on_retrieval_called
//   0x929 Uhr abgelaufen           -> eigene Uhr des Skripts (wie C1M3)              -> on_countdown
//   0xc13 Sequenz zu Ende          -> SequenceEnded mit a = Index der Tabelle        -> on_sequence_end
//   0x1717 Sprechkopf fertig       -> DialogueFinished mit a = Index der Tabelle     -> on_dialogue_end
//   alle übrigen                   -> on_event
//
// Marken (ScriptSignal), die ein Skript selbst sendet, tragen das Präfix des Levels ("c2m1_..."); ihre Wirkung setzt
// die Integration um (13.27 d). Je Skript im Kopf seiner Header-Datei.
#pragma once

#include "core/files.h"
#include "core/log.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/bughole_messages.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Sprechkopf-Dialog (STTH_DEF): Zeilen zu drei int32 {Kopf, Sprache, Text} in der Exe, Ende {-1, -1, 0}. Die Nummer ist
// der Index in der Tabelle des Skripts (DialogueFinished::a).
struct ChapterDialogue {
    uint32_t address = 0;
    DialogueDef def;  // die ersten 24 Byte (erste Zeile und was folgt)
    int lines = 1;    // Zeilen vor dem Ende
};

// Skriptsequenz (scripted_sequence_load_51ad50 in Create). Die Nummer ist der Index in der Tabelle
// (SequenceStart/SequenceEnded::a, 13.27 b).
struct ChapterSequence {
    uint32_t address = 0;   // Lage des Pfads in der Exe
    std::string_view path;  // Spielpfad wie in der Exe
    bool camera = false;  // die Datei führt die Kamera (CameraLock bzw. Befehl 1 an "Camera") -> kSequenceCamera, 13.28
};

// Nachrichten an die Wanzenlöcher einer Datei-id (game::EventKind::BugholeControl: a = Datei-id, b = Nachricht,
// value, pos). Nummern wie im Handler der Löcher entry_b5_message_439d20; 0x34e liefert die Datei-id (+0x04), danach
// suchen die Skripte ihre Löcher.
inline constexpr int32_t kBugholeSpawn = 0x341;     // einen Bug erzeugen, value = Typ
inline constexpr int32_t kBugholeActivate = 0x342;  // aktiv
inline constexpr int32_t kBugholeDeactivate = 0x343;
inline constexpr int32_t kBugholeWake = 0x344;      // wecken
inline constexpr int32_t kBugholeInterval = 0x345;  // value = Takt im Modus speziell in ms
inline constexpr int32_t kBugholeCount = 0x346;     // value = Zahl im Modus speziell
inline constexpr int32_t kBugholeTankerTo = 0x35e;  // den Tanker des Lochs nach pos schicken (C2M1)
// Zusatz zur Nachricht, wenn das Original je Datei-id nur ein Loch anspricht (mehrere Knoten mit derselben bh-Datei;
// dieselben Werte wie mission::kHoleOnlyFirst und kHoleOnlyLast in mission/bugholes.h):
inline constexpr int32_t kBugholeOnlyFirst = 0x10000;  // C3M1, computer_spawn_markers_4d48f0
inline constexpr int32_t kBugholeOnlyLast = 0x20000;   // C2M1, computer_register_units_352_4ce980 (+0x294 + id * 4)

// Mitglied des Strike-Teams, das lebt (Flag 0x10000000 des Originals).
inline bool chapter_team_member(const game::units::Unit& u) {
    return u.alive() && u.has(game::units::UnitStrikeTeam);
}

class ChapterScript : public MissionScript {
public:
    void create(ScriptHost& host) final;
    void tick(ScriptHost& host, double seconds) final;
    void destroy(ScriptHost& host) final;
    std::string debug_state() const final;

    // Für Tests und Debug (nur lesen).
    bool landed() const { return landed_; }
    bool called() const { return called_; }
    bool finished() const { return finished_; }
    double countdown() const { return countdown_; }  // Uhr der Taktikkarte in s, < 0 ohne
    bool sequence_running(int id) const;
    bool retrieved(game::units::UnitId id) const;

protected:
    virtual std::span<const ChapterDialogue> dialogue_table() const = 0;
    virtual std::span<const ChapterSequence> sequence_table() const = 0;
    virtual void on_create(ScriptHost& host) = 0;
    virtual void on_destroy(ScriptHost& host) { (void)host; }
    // Nachricht 8 (je Bild), nach allen neuen Ereignissen.
    virtual void on_frame(ScriptHost& host, double seconds) = 0;
    virtual void on_node(ScriptHost& host, game::units::Unit& unit, std::string_view note) {
        (void)host, (void)unit, (void)note;
    }
    virtual void on_landed(ScriptHost& host) { (void)host; }
    // unit ist die tote Einheit (nullptr, wenn schon entfernt; dann gilt e.a als Typ).
    virtual void on_killed(ScriptHost& host, const game::GameEvent& e, const game::units::Unit* unit) {
        (void)host, (void)e, (void)unit;
    }
    virtual void on_dialogue_end(ScriptHost& host, int number) { (void)host, (void)number; }
    virtual void on_sequence_end(ScriptHost& host, int id) { (void)host, (void)id; }
    // Jeder Ruf kommt an wie im Original (0x928); first nur beim ersten. Was eine Sequenz startet, tut es nur dann
    // (ABWEICHUNG: das Original legt bei jedem Ruf eine neue Instanz an, in der Engine ist die Kennung einer Sequenz je
    // Einsatz eindeutig, 13.27 b).
    virtual void on_retrieval_called(ScriptHost& host, bool first) { (void)host, (void)first; }
    virtual void on_countdown(ScriptHost& host) { (void)host; }
    // Alle übrigen Ereignisse; UnitRetrieved hat die Grundklasse dann schon gemerkt.
    virtual void on_event(ScriptHost& host, const game::GameEvent& e) { (void)host, (void)e; }
    // Zeilen für "objectives", durch '\n' getrennt.
    virtual std::string state_lines() const { return {}; }

    // Dienste
    // Vergleich von Notizen wie _strcmpi im Handler.
    static bool is(std::string_view note, std::string_view name) { return files::iequals(note, name); }
    static void logf(ScriptHost& host, const char* fmt, ...) RESTTA_PRINTF(2, 3);  // bt_log
    // "<Level>: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)." (0x1717)
    void log_dialogue_end(ScriptHost& host, int number) const;
    void play(ScriptHost& host, int number) const;  // send_1713_530c70, Name "<Level>_Dialogue_<n>"
    void start(ScriptHost& host, int id, game::units::UnitId actor = game::units::kNoUnit,
               game::units::UnitId actor2 = game::units::kNoUnit);  // table_instance_new_1f_51ba50
    void stop(ScriptHost& host, int id);
    static void objective(ScriptHost& host, int locale_line);  // send_72b_4add70(locale_get_string(Zeile))
    // Zieltext "%s (%d %s)" (0x56e440) aus Zeile, Zahl und Nachsatz; ohne Locale bleibt die Zeile.
    static void objective_count(ScriptHost& host, int locale_line, int count, int suffix_line);
    // Felder einer Marke (ScriptSignal) außer dem Text.
    struct SignalFields {
        int32_t a = 0;
        int32_t b = 0;
        game::units::UnitId unit = game::units::kNoUnit;
        vec3 pos;
        float value = 0.0f;
    };
    static void signal(ScriptHost& host, std::string_view text, const SignalFields& fields = {});
    // Nachricht message (kBughole...) an alle Löcher mit der Datei-id.
    static void bughole(ScriptHost& host, int id, const HoleMessage& message);
    // Rückholzone am Knoten note (Lage aus dem Wegnetz).
    static void zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags = 0);
    // Uhr der Taktikkarte: Marke mark mit a = 1 (value = Sekunden) beim Start, a = 0 beim Ende; abgelaufen ruft sie
    // on_countdown. double: float liefe bei 3600 s um 12 s vor (13.63 c).
    void countdown_start(ScriptHost& host, double seconds, std::string_view mark);
    void countdown_stop(ScriptHost& host, std::string_view mark);
    // Kanten aller Verbindungen des Knotens sperren bzw. öffnen (node_flag31_set_by_name_4cf470 / _clear_4cf4c0,
    // foreach_node_cb_4d4c10_4d4bd0 / _4d4c70_4d4c30, link_set_dir_488240); ohne Wegnetz oder Knoten ohne Wirkung.
    static void block_node(ScriptHost& host, std::string_view note, bool blocked);
    static vec3 node(const ScriptHost& host, std::string_view note);  // Nullvektor ohne Knoten
    // Mitglieder des Strike-Teams, die leben und nicht an Bord sind (unit_count_flag_filter_497ba0 mit 0x1004000):
    // weder UnitRetrieved gemeldet noch von der Rückholung verborgen.
    int team_in_field(ScriptHost& host) const;
    // Menschliche, bewegliche Einheit (Flag +0x18 & 0x10000 der Knotenauslöser; vermutet wie in C1M4).
    static bool human_mobile(const game::units::Unit& u);
    // 0x266 (gehe zu, auch 0x317) bzw. 0x17 (anhalten) an eine Einheit: Befehl des Skripts (from_player = false).
    void move(ScriptHost& host, game::units::UnitId unit, vec3 point);
    void halt(ScriptHost& host, game::units::UnitId unit);
    // Ausstieg aus dem Landungsschiff (0x92c) für Einheiten, die das Skript anlegt: neben den Leutnant stellen.
    static void place_by_leader(ScriptHost& host, game::units::UnitId unit, float offset = 3.0f);
    // Einheit zum Strike-Team nehmen (unit_slot_assign_4f1fa0, Flags |= 0x10000000, wählbar und steuerbar).
    static void join_team(ScriptHost& host, game::units::UnitId unit);
    // Neue menschliche Einheit eines Skripts (fn_4f2740, dispatch_113_49ade0).
    struct SoldierSpec {
        int type = 0;
        vec3 position;
        float yaw = 0.0f;
        std::string_view label;
        uint32_t flags = 0;
    };
    static game::units::UnitId spawn_soldier(ScriptHost& host, const SoldierSpec& spec);
    // Einsatz beenden (0x924), nur einmal.
    void finish_once(ScriptHost& host, MissionOutcome outcome, std::string_view reason);
    void win(ScriptHost& host);  // 0x924 mit 1, "Mission completed"
    // 0x924 mit 2; locale_line >= 0 ist der Grund der Nachbesprechung (set_string_copy_4f25b0).
    void lose(ScriptHost& host, int locale_line, std::string_view reason);

private:
    std::string dialogue_name(int number) const;
    void dispatch(ScriptHost& host, const game::GameEvent& e);

    std::string level_;
    uint64_t cursor_ = 0;
    uint32_t order_serial_ = 0;
    bool created_ = false;
    bool landed_ = false;
    bool called_ = false;
    bool finished_ = false;
    double countdown_ = -1.0;
    std::string countdown_mark_;
    std::vector<int> running_;                    // laufende Sequenzen
    std::vector<game::units::UnitId> retrieved_;  // UnitRetrieved
};

}  // namespace restta::mission::scripts
