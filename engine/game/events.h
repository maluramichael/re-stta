// Ereignisse des Einsatzes zwischen den Systemen (Vorbereitung Welle 6, architektur.md 5 und 7).
//
// Eingefroren seit der Vorbereitung von Welle 6. Nur Header. Ersetzt im Einsatz die Nachrichten des Originals zwischen
// Einheiten, Missionssteuerung, HUD und Ton (z.B. 0x93a an die Mission, c1m1a_dispatch_93a_4e8360: der Stop-Knopf,
// "Stop pressed", Befund w6-missionsskript; als OrderIssued mit OrderKind::Stop;
// Tod einer Einheit an das Skript, "C1M1A: Worker bug killed ID=%d" 0x57ae60; Ende eines Sprechkopfs,
// "C1M1A: TalkingHead dialogue finished" 0x57ace0). Die Nummern stehen nur als Kommentar an der Art (architektur.md 5).
//
// Regeln:
// - Erzeuger rufen push; Kennung (seq) und Tick setzt die Warteschlange.
// - Jeder Leser hält einen eigenen Zeiger (cursor, Anfang 0) und liest mit read() alles ab dort. Wer jeden Tick liest,
//   verpasst nichts, auch Ereignisse, die nach ihm im selben Tick entstehen (er sieht sie im nächsten Tick).
// - Der Besitzer (Szene des Einsatzes) ruft begin_tick am Anfang jedes Ticks; dabei fallen Ereignisse weg, die älter
//   als der vorige Tick sind.
#pragma once

#include "core/math.h"
#include "game/units/unit.h"

#include <cstdint>
#include <deque>
#include <string>
#include <utility>

namespace restta::game {

enum class EventKind : uint16_t {
    // Einheiten
    UnitCreated,  // unit
    UnitRemoved,  // unit
    UnitDamaged,  // unit = getroffen, other = Schütze, value = Schaden; seit Welle 8 a = Typ der Quelle, b = 1 bei
                  // einem Geschoss (w8-waffen)
    UnitKilled,   // unit = Opfer, other = Schütze (kNoUnit ohne), a = Typ des Opfers
    UnitAwake,    // unit ("Terran awake", 0x57adb0)
    OrderIssued,  // unit, a = units::OrderKind, b = serial; einmal je Einheit eines Befehls
    UnitArrived,  // unit hat das Ziel eines Move-Befehls erreicht (Nachricht 0x17, object_follow_route_49d030)
    UnitStopped,  // unit steht (Geschwindigkeit unter der Grenze, C1M1A speed_sq_below_limit_4e83a0)
    ModeChanged,  // unit, a = units::Behaviour
    // Kampf
    WeaponFired,    // unit = Schütze, a = Waffenplatz, b = Waffentyp, pos = Mündung
    ProjectileHit,  // unit = Schütze, other = getroffene Einheit (kNoUnit: Welt), a = Instanz der Karte (-1), pos
    BugSpawned,     // unit = neuer Bug, other = Wanzenloch (Einheit), a = Typ
    // Spieler und Oberfläche
    SelectionChanged,  // a = Zahl der gewählten Einheiten
    HudCommand,        // a = Befehlsknopf (Bit wie 0x727 b, input::Action::HudCommand), b = 1 gedrückt
    CameraRotated,     // Kamera mit der rechten Maustaste gedreht (C1M1A "Mouse look", c1m1a_get_rmb_event_4e8480)
    // Missionssteuerung und Ton
    DialogueStarted,   // a = Dialog-Nummer des Skripts, text = Name ("C1M1A_Dialogue_SS1")
    DialogueFinished,  // a = Dialog-Nummer, text = Name (Sprechkopf fertig, 0x57ace0)
    SoundFinished,     // a = Kanal, b = Ton (0x57a9d0)
    ObjectiveChanged,  // a = Zielnummer, b = Locale-Zeile des Zieltexts (-1 ohne)
    ScriptSignal,      // freie Marke eines Skripts: a, b, text

    // Seit der Vorbereitung von Welle 8 (additiv, hinten angehängt; architektur.md 7, Entscheidung 13.27): eine
    // gemeinsame Schnittstelle für Skriptsequenzen, Landungsschiffe, Rückholung, Fang und Sonderbefehle statt der
    // Marken
    // mit Präfix je Level ("c1m4_sse_end", "c1m6_msg" mit a = 0xc13 ...). Erzeuger und Leser stehen je Art dabei.
    // Skriptsequenzen (mission/sequence_player.h; im Original table_instance_new_1f_51ba50 legt eine Instanz der
    // Klasse 0x1f an, scripted_sequence_message_51ac90 reicht 0xc13 an den Besitzer weiter):
    SequenceStart,  // Skript -> Abspieler: text = Spielpfad der .sse, a = Kennung des Skripts (frei, je Einsatz
                    // eindeutig, z.B. Index der eigenen Sequenztabelle), b = Schalter (kSequence...), unit = Darsteller
                    // (an die erste Komponente "Trooper.." gebunden, kNoUnit ohne), other = zweiter Darsteller
    SequenceStop,   // Skript -> Abspieler: a = Kennung; Abbruch ohne SequenceEnded
    SequenceRate,   // Skript -> Abspieler: a = Kennung, value = Rate (field30_exchangef_51cbf0, 1 = normal)
    SequenceEnded,  // Abspieler -> Skript: a = Kennung, text = Pfad (0xc13 "Scripted Sequence Dying"); genau einmal
    SequenceMessage,  // Abspieler -> Skript: Nachricht eines Objekts der Sequenz an die Mission ohne eigene Art
                      // (z.B. 0x93a bis 0x940 der Sequenzklassen ssc1m*_on_message): a = Nummer des Originals,
                      // b = Wert, unit = Einheit der Komponente (kNoUnit ohne), text = Befehl der .sse ("StopTrucks")
    DropshipLanded,   // Landungsschiff gelandet (0x915, dropship_on_message_512180): unit = Schiff (kNoUnit ohne),
                      // pos = Landepunkt. Sender: Abspieler (Objekt SSDropShip) bzw. die Tabellenlandung (13.20, 13.27)
    DropshipDone,     // Landungsschiff fertig und weg (0x916, "Dropship complete!"): unit = Schiff
    // Rückholung (mission/retrieval.h; MISSCONT Tabelle 0x5b8620, table_entries_update_4f2ea0):
    RetrievalZone,    // Skript -> Rückholung: a = mission::RetrievalAction, b = Schalter der Zone, text = Notiz des
                      // Knotens ("RZone", "T1DOOR"), pos = Lage (Nullvektor: aus dem Wegnetz)
    RetrievalState,   // Rückholung -> HUD, Skript, Debug: a = Index der Zone, b = mission::RetrievalZoneState,
                      // value = Zähler +8 (Terraner in der Region der Zone), text = Notiz, pos = Lage (w8-rueckholung)
    RetrievalCalled,  // HUD -> Skript und Rückholung: unit = Leutnant (0x928, Sonderbefehl "call retrieval" 0x56c96c)
    RetrievalBoatLanded,  // Rückholboot gelandet (0x917, Rückholboot von Kapitel 1 0x518d70 Fall 9 "Land"; 0x5048a0 ist
                          // SSC2M4_FarmOUT, Befund w8-sequenzen): pos, unit = Boot
    UnitRetrieved,        // Einheit des Strike-Teams ist an Bord (Flags 0x1000000/0x4000 im Original): unit, a = Zone
    // Fang (game/weapons; Klasse 0xba entry_ba_message_50de30, Bug-Klasse bug_message_431da0):
    BugCaptured,       // unit = Bug, other = Schütze, a = Typ des Bugs (0x91d)
    CaptureCollected,  // gefangener Bug abgeholt: unit = Bug, a = Typ (0x91f), b = 1 bei Erfolg (w8-waffen)
    // Oberfläche:
    SpecialCommand,  // HUD -> Skript: Sonderbefehl der gewählten Einheit außer "call retrieval" (command_14..17,
                     // Maske +0xdc4): unit, a = ui::ingame::SpecialCommand, b = 1 an, 0 aus (Truck C1M4 Ext COM3)
    HudState,        // HUD -> Skript: a = Bitmaske wie +0x3060 des HUD (C1M1D: form_n 1 << (n - 1), Gruppe n
                     // gespeichert 1 << (n + 7)), gesendet je Druck mit den Bits dieses
                     // Drucks (seit Welle 8; das Skript sammelt selbst, Befund w8-training/w8-hud)

    // Seit der Vorbereitung von Welle 10 (additiv, hinten angehängt; architektur.md 7, Entscheidung 13.73): Arten für
    // die Marken, die bis Welle 9 als ScriptSignal mit Präfix je Level liefen ("c1m4_sse_attach", "c1m7_unit_msg",
    // "c1m4_truck_mode", "c3m3_truck_mode", "c3m_novabomb" ...). Die alten Marken gelten bis zum Ende von Welle 10
    // weiter (Leser verstehen beide), danach entfallen sie.
    SequenceAttach,  // Skript -> Abspieler: Einheit an eine Komponente einer laufenden Sequenz binden. a = Kennung der
                     // Sequenz (wie SequenceStart a), b = Index des Darstellers in der Klassentabelle
                     // (mission/sequence_class_table.h), unit = Einheit. Ersetzt "<level>_sse_attach".
    SequenceDetach,  // Skript -> Abspieler: Bindung lösen, Felder wie SequenceAttach. Ersetzt "<level>_sse_detach".
    UnitControl,     // Skript -> Systeme: Steuerblock an eine Einheit (im Original Nachricht an das Objekt mit Nummer
                     // und Wert). unit = Einheit, a = Nummer des Steuerblocks (kUnitControl...), b = Wert. Ersetzt
                     // "c1m7_unit_msg".
    HudSpecialMode,  // Skript -> HUD: Sonderbefehl am Strike-Team an- bzw. abbieten (owner_set_mode_f70_4ade10, Modus
                     // 0x1000 für Truck). a = ui::ingame::SpecialCommand, b = 1 an, 0 aus, unit = einzelne Einheit
                     // (kNoUnit: alle des Strike-Teams). Ersetzt "c1m4_truck_mode" und "c3m3_truck_mode".
    BugholeControl,  // Skript -> Wanzenlöcher: Nachricht 0x353 an die Löcher einer Datei. a = Datei-id (Nummer der
                     // Lochdatei des Levels), b = Modus (wie mission::kSignalBugholeMode b, 13.57), value = Wert
                     // (frei je Modus). Ersetzt ScriptSignal kSignalBugholeMode und "<level>_bugholes".
    NovaBomb,        // Waffe -> Skript: Nova-Bombe gelegt bzw. gezündet (Kapitel 3, C3M1 und C3M7). unit = Schütze,
                     // a = Typ der Bombe, b = 0 gelegt, 1 gezündet, pos = Lage. Ersetzt "c3m_novabomb".

    // Seit #3251 (Tore von C2M1, additiv, hinten angehängt):
    UnitUsed,  // HUD, Autopilot -> Skript: Klick auf ein bedienbares Objekt (UnitUsable); im Original fragt der Klick
               // das
               // Ziel mit 0x24f (Modus 3 oder 4) und schickt ihm 0x22f (rect_click_apply_47f4d0). unit = Ziel, other =
               // erste gewählte Einheit (kNoUnit ohne)
    TechCommand,  // HUD/autopilot -> TechSystem: unit, a = tech slot, b = serial, other = target, pos = point

    // For Lua mods (docs/modding.md), appended:
    UnitHealed,    // unit = patient, other = medic, value = hit points of one finished treatment
    UnitRepaired,  // unit = patient, other = combat engineer, value = armour points of one finished treatment
    TechUsed,      // unit, a = type of the tech item it used up
};

// Nummern der Steuerblöcke von EventKind::UnitControl (a), seit der Vorbereitung von Welle 10.
// 0x20: höchste Kostenklasse der Wegsuche der Einheit (C1M7 Sigma 5; vermutet, 13.67 j, Prüfung w10-wegnetz).
inline constexpr int32_t kUnitControlCostClass = 0x20;

// Schalter von SequenceStart (b), seit der Vorbereitung von Welle 8.
inline constexpr int32_t kSequenceCamera =
    0x1;                                       // die Kamera der Sequenz übernimmt die Ansicht (Kinobalken, Eingabe zu)
inline constexpr int32_t kSequenceLoop = 0x2;  // am Ende von vorn (Spur ohne Bit 8 in 0x5422a0), kein SequenceEnded

struct GameEvent {
    EventKind kind = EventKind::ScriptSignal;
    units::UnitId unit = units::kNoUnit;
    units::UnitId other = units::kNoUnit;
    int32_t a = 0;
    int32_t b = 0;
    float value = 0.0f;
    vec3 pos;
    std::string text;
    uint64_t seq = 0;   // von push gesetzt, ab 1 fortlaufend
    uint64_t tick = 0;  // von push gesetzt: Tick des Erzeugens
};

class EventQueue {
public:
    // Am Anfang jedes Ticks (Besitzer): Ereignisse vor dem vorigen Tick fallen weg.
    // Seit der Vorbereitung von Welle 7 (Befund Integration Welle 6): Ereignisse, die vor dem ersten begin_tick
    // entstanden sind (Ladeschritte und Create des Skripts, Tick 0), bekommen beim ersten Aufruf dessen Tick und leben
    // damit wie Ereignisse des ersten Ticks. Vorher verwarf der erste begin_tick des Einsatzes (globaler Tick der
    // Spiel-Uhr, weit über 1) sie, bevor ein Leser sie sah.
    void begin_tick(uint64_t tick) {
        if (!started_) {
            started_ = true;
            for (GameEvent& e : events_) e.tick = tick;
        }
        tick_ = tick;
        while (!events_.empty() && events_.front().tick + 1 < tick) events_.pop_front();
    }
    uint64_t tick() const { return tick_; }

    uint64_t push(GameEvent e) {
        e.seq = ++last_seq_;
        e.tick = tick_;
        events_.push_back(std::move(e));
        return last_seq_;
    }
    // Kurzform für die häufigen Fälle.
    uint64_t push(EventKind kind, units::UnitId unit = units::kNoUnit, units::UnitId other = units::kNoUnit,
                  int32_t a = 0, int32_t b = 0) {
        GameEvent e;
        e.kind = kind;
        e.unit = unit;
        e.other = other;
        e.a = a;
        e.b = b;
        return push(std::move(e));
    }

    // fn(const GameEvent&) für alle Ereignisse mit seq >= cursor in Reihenfolge; danach steht cursor hinter dem
    // letzten. Ereignisse, die fn dabei erzeugt, werden im selben Aufruf mitgelesen.
    template <typename Fn>
    void read(uint64_t& cursor, Fn&& fn) const {
        for (size_t i = 0; i < events_.size(); ++i) {
            if (events_[i].seq < cursor) continue;
            const GameEvent e = events_[i];  // Kopie: fn darf push rufen
            cursor = e.seq + 1;
            fn(e);
        }
    }
    uint64_t next_seq() const { return last_seq_ + 1; }  // Zeiger für einen Leser, der nur Neues will
    const std::deque<GameEvent>& events() const { return events_; }
    void clear() { events_.clear(); }

private:
    std::deque<GameEvent> events_;
    uint64_t last_seq_ = 0;
    uint64_t tick_ = 0;
    bool started_ = false;  // erster begin_tick gelaufen
};

}  // namespace restta::game
