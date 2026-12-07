// Gemeinsames der Missionsskripte von Kapitel 3 (C3M1 bis C3M7, Paket w9-skripte-c3): Grundklasse mit Ereignisschleife,
// Rückholung, Sequenzen, Dialogen, Zieltext und Marken, dazu kleine Helfer. Die Ablauflogik steht je Einsatz in
// c3mN.cpp.
//
// Gemeinsame Abläufe des Originals, die hier einmal stehen:
//   unit_count_flag_filter_497ba0 0x497ba0     lebende Mitglieder des Strike-Teams, die noch nicht an Bord sind
//   foreach_node_cb_4d4c10_4d4bd0 0x4d4bd0     alle Kanten des Knotens mit einer Notiz sperren (link_dir0_cb_4d4c10)
//   foreach_node_cb_4d4c70_4d4c30 0x4d4c30     dieselben Kanten wieder öffnen (link_dir1_cb_4d4c70)
//   table_add_entry_4f2a80 und Folgende        Rückholzone (mission::retrieval_zone, mission/retrieval.h)
//   table_instance_new_1f_51ba50               Skriptsequenz (mission::start_sequence)
//   send_1713_530c70                           Sprechkopf (ScriptHost::play_dialogue)
//
// Reiner Skriptbaustein: nur ScriptHost und die gemeinsamen Ereignisse (Entscheidung 13.27).
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/retrieval.h"
#include "mission/script.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission::scripts {

// Sprechkopf-Dialog (STTH_DEF): Zeilen zu drei int32 {Kopf, Sprache, Text} bis {-1, -1, 0}; def sind die ersten 24
// Byte.
struct C3mDialogue {
    uint32_t address = 0;
    DialogueDef def;
    int lines = 1;  // Zeilen vor dem Ende
};

// Skriptsequenz: Lage des Pfads in der Exe, Spielpfad und ob die Datei die Kamera führt (Befehl "1 1" an einer
// Kamerakomponente; Datentest gegen die Datei, 13.28).
struct C3mSequence {
    uint32_t address = 0;
    std::string_view path;
    bool camera = false;
};

// Eingehend: eine Nova-Bombe (ST_UNIT_TYPE_TECH_NOVABOMB) ist detoniert. Im Original schickt ihre Explosion 0x930 mit
// 0xc4 an die Missionssteuerung (fn_4642e0), die es mit dem Ort an das Skript weiterreicht (fn_4edb00 L_4ef2dd). Für
// die Engine gibt es dafür keine eigene Art (13.27 d): a = kC3mNovaBombType, pos = Ort. Leser: C3M1 und C3M7.
inline constexpr std::string_view kSignalC3mNovaBomb = "c3m_novabomb";
inline constexpr int32_t kC3mNovaBombType = 0xc4;

// Notiz des Knotens aus dem Ereignis "node:<Notiz>" (mission/script.h), leer bei anderen Ereignissen.
std::string_view c3m_node_note(const game::GameEvent& e);

// Mitglied des Strike-Teams, das lebt (Flag 0x10000000 des Originals).
bool c3m_team_member(const game::units::Unit& u);

// Grundklasse der Skripte von Kapitel 3. tick() liest erst alle neuen Ereignisse (on_event), dann folgt das Bild
// (on_frame, Nachricht 8). UnitRetrieved merkt die Grundklasse selbst.
class C3mScript : public MissionScript {
public:
    void tick(ScriptHost& host, double seconds) final;

    // Für Tests und Debug (nur lesen).
    bool sequence_running(int id) const { return id >= 0 && id < kMaxSequences && running_[static_cast<size_t>(id)]; }
    bool retrieved(game::units::UnitId id) const;
    int retrieved_count() const { return static_cast<int>(retrieved_.size()); }
    bool finished() const { return finished_; }

protected:
    static constexpr int kMaxSequences = 16;

    // Am Anfang von create(): Zeiger auf neue Ereignisse, Zustand der Grundklasse leeren.
    void begin(ScriptHost& host);

    virtual void on_event(ScriptHost& host, const game::GameEvent& e) = 0;
    virtual void on_frame(ScriptHost& host, double seconds) = 0;

    // Sprechkopf: Nummer = Index in der Dialogtabelle, Name "<Level>_Dialogue_<n>".
    void say(ScriptHost& host, std::span<const C3mDialogue> table, int index) const;
    // Sequenz mit der Kennung id (je Einsatz eindeutig, 13.27 b); Kamera nach der Tabelle.
    void play_sequence(ScriptHost& host, int id, const C3mSequence& s,
                       game::units::UnitId actor = game::units::kNoUnit);
    // SequenceEnded: true, wenn die Sequenz id lief (genau einmal je Start).
    bool sequence_ended(const game::GameEvent& e);

    // Rückholzone am Knoten note (Lage aus dem Wegnetz).
    void zone(ScriptHost& host, RetrievalAction action, std::string_view note, int32_t flags = 0) const;
    // Zonen an einer Tür ("RDoor", "SDoor", "TDoor"): Name der Zone ist die Notiz der Tür, ihre Lage der erste
    // Nachbarknoten "RZone" (node_find_rzone_4b8230); ohne Wegnetz die Lage der Tür.
    static vec3 door_position(ScriptHost& host, std::string_view door);
    void door_zone(ScriptHost& host, RetrievalAction action, std::string_view door, int32_t flags = 0) const;
    // Kostenklasse der Kanten des Zonenknotens außer zur "RWall" (link_bits22_except_rwall_4c79c0).
    static void door_link_class(ScriptHost& host, std::string_view door, int cost_class);

    // Lebende Mitglieder des Strike-Teams, die noch nicht an Bord sind.
    int team_in_field(ScriptHost& host) const;
    // Marschbefehl des Skripts an eine Einheit (Nachricht 0x317 bzw. 0x13 des Originals): mission::apply_command mit
    // from_player = false.
    void order_move(ScriptHost& host, game::units::UnitId unit, vec3 point);
    // Einsatz beenden (0x924), nur einmal.
    void finish_once(ScriptHost& host, MissionOutcome outcome, std::string_view reason);

    // Zieltext "<Text> <Zahl> <Text>" aus zwei Locale-Zeilen (Format "%s %d %s" bzw. "%s: %d %s" 0x56e440).
    void show_count(ScriptHost& host, int before_line, int count, int after_line) const;

    static void signal(ScriptHost& host, std::string_view text, int32_t a = 0, int32_t b = 0,
                       game::units::UnitId unit = game::units::kNoUnit, vec3 pos = {}, float value = 0.0f);
    // Alle Kanten des Knotens mit der Notiz sperren bzw. öffnen; ohne Wegnetz ohne Wirkung.
    static void block_node_links(ScriptHost& host, std::string_view note, bool blocked);
    static void log_line(ScriptHost& host, const char* format, ...);

private:
    uint64_t cursor_ = 0;
    bool created_ = false;
    bool finished_ = false;
    std::array<bool, kMaxSequences> running_{};
    std::vector<game::units::UnitId> retrieved_;
    uint32_t order_serial_ = 0;
};

}  // namespace restta::mission::scripts
