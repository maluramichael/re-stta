// Gemeinsames der Missionsskripte von Kapitel 2 (Paket w9-skripte-c2): Verteilung der Ereignisse, Dialoge, Sequenzen,
// Zieltexte, Zeitgeber, Marken, Rückholzone, Uhr der Taktikkarte und Zählung des Strike-Teams. Die Handler der sieben
// Einsätze (0x4caaa0, 0x4c2db0, 0x4baeb0, 0x4c52f0, 0x4bdc00, 0x4b82f0, 0x4bffa0) sind im Original gleich gebaut:
// eine Nachrichtenfunktion mit Datenblock, Create (1), Destroy (2), je Bild (8) und die Nachrichten 0x9xx der
// Missionssteuerung, 0xc13 (Sequenz zu Ende) und 0x1717 (Sprechkopf fertig). Hier die Abbildung (Entscheidung 13.27):
//   0x913 Knoten betreten          -> ScriptSignal "node:<Notiz>"                    -> on_node
//   0x915 Landungsschiff gelandet  -> DropshipLanded (nur die erste, 13.27 c)        -> on_landed
//   0x918 Wanzenloch, 0x91a Terraner, 0x91b Bauwerk, 0x91c Bug tot -> UnitKilled     -> on_killed
//   0x928 Rückholung gerufen       -> RetrievalCalled (hier höchstens einmal)        -> on_retrieval_called
//   0x929 Uhr abgelaufen           -> eigene Uhr des Skripts (wie C1M3)              -> on_countdown
//   0xc13 Sequenz zu Ende          -> SequenceEnded mit a = Index der Tabelle        -> on_sequence_end
//   0x1717 Sprechkopf fertig       -> DialogueFinished mit a = Index der Tabelle     -> on_dialogue_end
//   alle übrigen                   -> on_event
//
// Marken (ScriptSignal), die alle Skripte des Kapitels senden, tragen das Präfix des Levels ("c2m1_..."); ihre
// Wirkung setzt die Integration um (13.27 d). Je Skript im Kopf seiner Header-Datei.
#pragma once

#include "core/files.h"
#include "core/log.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Sprechkopf-Dialog (STTH_DEF): Zeilen zu drei int32 {Kopf, Sprache, Text} in der Exe, Ende {-1, -1, 0}. Die Nummer ist
// der Index in der Tabelle des Skripts (DialogueFinished::a).
struct C2Dialogue {
    uint32_t address = 0;
    DialogueDef def;   // die ersten 24 Byte (erste Zeile und was folgt)
    int lines = 1;     // Zeilen vor dem Ende
};

// Skriptsequenz (scripted_sequence_load_51ad50 in Create). Die Nummer ist der Index in der Tabelle
// (SequenceStart/SequenceEnded::a, 13.27 b).
struct C2Sequence {
    uint32_t address = 0;   // Lage des Pfads in der Exe
    std::string_view path;  // Spielpfad wie in der Exe
    bool camera = false;    // die Datei führt die Kamera (CameraLock bzw. Befehl 1 an "Camera") -> kSequenceCamera, 13.28
};

// Spiegel eines Tors der Klasse 0xc1 (fn_46f6c0): Die Engine hat keine Türklasse; das Skript führt Zustand und Dauer
// der Animation selbst und erzeugt daraus die Meldung 0x921 (event_door_921_46f500, offen bzw. zu).
struct C2Door {
    enum class State : uint8_t { Closed, Opening, Open, Closing, Destroyed };
    State state = State::Closed;
    bool usable = false;  // 0x241: der Spieler darf es bedienen
    float left = 0.0f;

    // 0x23b (open) bzw. 0x23c: false, wenn zerstört oder schon in dieser Richtung.
    bool command(bool open, float seconds);
    // Zeit weiterführen; ist die Bewegung fertig: true = offen, false = zu.
    std::optional<bool> step(float seconds);
};
// Dauer der Türanimation (vermutet; die Spur des Modells ist nicht gelesen).
inline constexpr float kC2DoorSeconds = 3.0f;

class C2Script : public MissionScript {
public:
    void create(ScriptHost& host) final;
    void tick(ScriptHost& host, double seconds) final;
    void destroy(ScriptHost& host) final;
    std::string debug_state() const final;

    // Für Tests und Debug (nur lesen).
    bool landed() const { return landed_; }
    bool called() const { return called_; }
    bool finished() const { return finished_; }
    float countdown() const { return countdown_; }  // Uhr der Taktikkarte in s, < 0 ohne
    bool sequence_running(int id) const;
    bool retrieved(game::units::UnitId id) const;

protected:
    virtual std::span<const C2Dialogue> dialogue_table() const = 0;
    virtual std::span<const C2Sequence> sequence_table() const = 0;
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
    virtual void on_retrieval_called(ScriptHost& host) { (void)host; }
    virtual void on_countdown(ScriptHost& host) { (void)host; }
    virtual void on_event(ScriptHost& host, const game::GameEvent& e) { (void)host, (void)e; }
    // Zeilen für "objectives" (mit '\n' abgeschlossen).
    virtual std::string state_lines() const { return {}; }

    // ---------------------------------------------------------------- Dienste
    // Vergleich von Notizen wie _strcmpi im Handler.
    static bool is(std::string_view note, std::string_view name) { return files::iequals(note, name); }
    static void logf(ScriptHost& host, const char* fmt, ...) RESTTA_PRINTF(2, 3);  // bt_log
    // "<Level>: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)." (0x1717)
    void log_dialogue_end(ScriptHost& host, int number) const;
    void play(ScriptHost& host, int number);                 // send_1713_530c70
    void start(ScriptHost& host, int id, game::units::UnitId actor = game::units::kNoUnit,
               game::units::UnitId actor2 = game::units::kNoUnit);  // table_instance_new_1f_51ba50
    void stop(ScriptHost& host, int id);
    void objective(ScriptHost& host, int locale_line);       // send_72b_4add70(locale_get_string(Zeile))
    // Zieltext "%s (%d %s)" (0x56e440) aus Zeile, Zahl und Nachsatz; ohne Locale bleibt die Zeile.
    void objective_count(ScriptHost& host, int locale_line, int count, int suffix_line);
    void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0,
                game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {}, float value = 0.0f) const;
    void zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags = 0) const;
    void countdown_start(ScriptHost& host, float seconds, std::string_view mark);
    void countdown_stop(ScriptHost& host, std::string_view mark);
    // Kanten aller Verbindungen des Knotens sperren bzw. öffnen (node_flag31_set_by_name_4cf470 / _clear_4cf4c0,
    // link_set_dir_488240); ohne Wegnetz oder Knoten ohne Wirkung.
    static void block_node(ScriptHost& host, std::string_view note, bool blocked);
    static vec3 node(const ScriptHost& host, std::string_view note);  // Nullvektor ohne Knoten
    // Mitglieder des Strike-Teams, die leben und nicht an Bord sind (unit_count_flag_filter_497ba0 mit 0x1004000).
    int team_outside(ScriptHost& host) const;
    static bool team_has_weapon(ScriptHost& host, game::units::TypeId first, game::units::TypeId last);
    // Menschliche, bewegliche Einheit (Flag +0x18 & 0x10000 der Knotenauslöser; vermutet wie in C1M4).
    static bool human_mobile(const game::units::Unit& u);
    // Pionier: Typ 0x74/0x75 (count_units_74_75_4c4e90 liest +0x1c). ABWEICHUNG: Die Engine legt die Pionierrolle als
    // Ausrüstung in einen Waffenplatz (Pflichtausrüstung, 13.23) und lässt den Typ des Soldaten; darum zählen beide.
    static bool engineer(const game::units::Unit& u);
    // 0x266 (gehe zu) bzw. 0x17 (anhalten) an eine Einheit: Befehl des Skripts (from_player = false).
    void move(ScriptHost& host, game::units::UnitId unit, vec3 point);
    void halt(ScriptHost& host, game::units::UnitId unit);
    // Ausstieg aus dem Landungsschiff (0x92c) für Einheiten, die das Skript anlegt: neben den Leutnant stellen.
    static void place_by_leader(ScriptHost& host, game::units::UnitId unit, float offset = 3.0f);
    // Einheit zum Strike-Team nehmen (unit_slot_assign_4f1fa0, Flags |= 0x10000000, wählbar und steuerbar).
    static void join_team(ScriptHost& host, game::units::UnitId unit);
    // Neue menschliche Einheit eines Skripts (fn_4f2740, dispatch_113_49ade0).
    static game::units::UnitId spawn_soldier(ScriptHost& host, int type, vec3 position, float yaw,
                                             std::string_view label, uint32_t flags);
    void win(ScriptHost& host);                              // 0x924 mit 1
    void lose(ScriptHost& host, int locale_line, std::string_view reason);  // set_string_copy_4f25b0, 0x924 mit 2

private:
    std::string dialogue_name(int number) const;

    std::string level_;
    uint64_t cursor_ = 0;
    uint32_t order_serial_ = 0;
    bool created_ = false;
    bool landed_ = false;
    bool called_ = false;
    bool finished_ = false;
    float countdown_ = -1.0f;
    std::string countdown_mark_;
    std::vector<int> running_;                      // laufende Sequenzen
    std::vector<game::units::UnitId> retrieved_;    // UnitRetrieved
};

}  // namespace restta::mission::scripts
