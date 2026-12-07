// Klassen der Objekte, die Skriptsequenzen mit Befehl 7 anlegen (privater Header der Sequenz-Pakete w8-sequenzen und
// w9-sequenzen, Tabelle aus der Exe nach docs/engine/architektur.md 15; Einträge und Belege in
// sequence_class_table.cpp).
//
// Im Original sucht ss_sequence_update_51be70 den Klassennamen aus Befehl 7 über table_500_find_by_name_538280 (ohne
// Groß-/Kleinschreibung) und legt eine Instanz an; deren Nachricht 1 löst alle Befehle 8 der Sequenz über die eigene
// Paartabelle (Name, Wert) auf (entries_resolve_type8_pairs_51ca70, pair_table_lookup_51ca20: erster Treffer ohne
// Groß-/Kleinschreibung, sonst -1), Befehl 8 schickt dann 0xc14 mit diesem Wert, und die Nachrichtenfunktion der
// Klasse verzweigt nach dem Wert. Die Tabelle hier hält je Klasse die Paartabelle der Exe in Tabellenreihenfolge, die
// Wirkung jedes Falls, soweit die Engine sie braucht, und was die Klasse beim Anlegen (Nachricht 1) und am Ende der
// Sequenz (0xc13 bzw. Nachricht 2) tut.
//
// Darsteller (Vertrag mit den Missionsskripten): Das Original reicht jeder Sequenz zwei Argumente mit
// (table_instance_new_1f_51ba50), die Klasse bindet sie an benannte Einträge; hier sind es SequenceStart unit (erstes)
// und other (zweites). Wo eine Klasse sich eine Einheit mit einer Nachricht vom Skript holt (Rückgabewert, z.B.
// 0x93d in SSC2M1SS2), gibt das Skript sie ebenfalls als unit bzw. other mit; die Nachricht kommt trotzdem als
// SequenceMessage an.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::mission {

// Wirkung eines Falls der Nachricht 0xc14 im Abspieler.
enum class SequenceAction : uint8_t {
    None,             // in der Engine ohne Wirkung (Triebwerke, Spuren, Sprites, Kopfmodus, Debugtext)
    Unsupported,      // im Original mit Wirkung, in der Engine nicht umgesetzt (einmal ins Log)
    CreateObject,     // Modell der Klasse anlegen bzw. vorhandenes Objekt mit dem Namen aus dem Argument nehmen (0xc19)
    DestroyObject,    // Objekt mit dem Namen aus dem Argument entfernen
    Die,              // Objekt endet (Nachricht 2 an sich selbst)
    NotDestroy,       // Modell am Ende nicht entfernen
    DropshipLanded,   // Nachricht 0x915 an die Mission (game::EventKind::DropshipLanded)
    BoatLanded,       // Nachricht 0x917 an die Mission (game::EventKind::RetrievalBoatLanded)
    CameraLock,       // Kamera folgt dem Modell mit Versatz (Argument "%f %f %f %f %f %f")
    Message,          // Nachricht message an die Mission (game::EventKind::SequenceMessage)
    Sound,            // nur der Ton sound an der Komponente
    CreateModel,      // Modell text anlegen und an die Komponente des Befehls binden (EndTacF, SSC2M6SS0)
    Anim,             // Animation der Einheit der Komponente (Argument "zustand animation [Komponente]")
    BindArg,          // ersten Darsteller an die Komponente aus dem Argument binden (BindTerran)
    BindFixed,        // ersten Darsteller an die Komponente text binden, dazu message (BindBishop)
    ReleaseFixed,     // Komponente text lösen (UnBindBishop)
    ReleaseState,     // Darsteller zurück in Ruhe (0x27f)
    SetActorPos,      // ersten Darsteller an "x y z" setzen (0x13)
    RestoreActorPos,  // ersten Darsteller an die Lage beim Anlegen der Klasse setzen
    Hide,             // "true|false Komponente": Einheit der Komponente verbergen bzw. zeigen
    CreateUnit,       // "TYP Komponente": Statist des Typs anlegen und binden (CreateAndBindNewTerran)
    DestroyExtra,     // "[Komponente]": angelegten Statisten der Komponente entfernen
    RemoveUnit,       // Einheit der Komponente entfernen (0x114 an UNIMAN)
    LockGround,       // "true|false Komponente": Höhe der Komponente auf den Boden
    Pause,            // Sequenz anhalten (Rate 0, field30_exchangef_51cbf0), weiter mit SequenceRate
    DoorOpen,         // Tür öffnen (0x23b): Einheit mit dem Label text, ohne text der zweite Darsteller
    DoorClose,        // Tür schließen (0x23c), wie DoorOpen
    Unbind,           // Komponente des Befehls lösen (UnbindDObject)
};

struct SequenceCommandEntry {
    std::string_view name;  // Name in der Paartabelle der Exe
    int32_t value = 0;      // Wert in der Paartabelle (Fall der Nachricht 0xc14)
    SequenceAction action = SequenceAction::None;
    int32_t sound = -1;       // Ton (Effekttabelle wie ScriptHost::play_effect), -1 ohne
    int32_t message = 0;      // Nachricht an die Mission (Message, DropshipLanded 0x915, BoatLanded 0x917), 0 ohne
    std::string_view text{};  // Modellpfad (CreateModel), Komponente (BindFixed, ReleaseFixed), Label (DoorOpen)
};

// Schritt einer Klasse beim Anlegen (Nachricht 1) bzw. am Ende der Sequenz.
enum class SequenceStepKind : uint8_t {
    Message,  // SequenceMessage message, b; pos = Lage der Komponente, ohne Komponente unit = erster Darsteller (Ende)
    Spawn,    // Einheit (type) bzw. Objekt (model) an die Komponente setzen und binden, dann message mit der Einheit
    BindActor,    // Darsteller b (0 erster, 1 zweiter) an die Komponente binden
    PlaceActor,   // Darsteller b einmal an die Lage der Komponente setzen (0xc15)
    BindNamed,    // Einheit mit dem Label wie die Komponente an sie binden (SSC2M7SS6, Hopper1 bis Hopper5)
    TeamPoints,   // Soldaten des Strike-Teams nach Platz p an die Komponente "Point%02d" (p + 1) binden
    Launch,       // Strike-Team an der Komponente absetzen (ScriptSignal "launch_v")
    Pause,        // Sequenz anhalten (SSC2M6SS3), weiter mit SequenceRate
    RemoveBound,  // Einheit der Komponente entfernen (0x114)
};

// Schalter eines Schritts Spawn.
inline constexpr uint8_t kStepHuman = 0x1;  // Partei des Spielers (send_11b), sonst Computer
inline constexpr uint8_t kStepTeam = 0x2;   // gehört zum Zug (fn_4f2740): Strike-Team, wählbar
inline constexpr uint8_t kStepExtra = 0x4;  // Statist: nur zu sehen (UnitKind::Object), verschwindet mit der Sequenz
inline constexpr uint8_t kStepOpen = 0x8;   // Tür beim Anlegen offen (0x23b)

struct SequenceStep {
    SequenceStepKind kind = SequenceStepKind::Message;
    std::string_view component{};    // Name des Eintrags der Sequenz; "@": Komponente des Befehls 7; leer ohne
    uint32_t component_address = 0;  // Zeichenkette in der Exe (Datentest), 0 ohne
    int32_t message = 0;             // Nachricht an die Mission, 0 ohne
    int32_t b = 0;                   // zweites Argument (Rolle, Platz) bzw. Nummer des Darstellers
    int32_t type = -1;               // Typ im Typkatalog, -1 ohne
    std::string_view model{};        // Modellpfad (Spawn ohne Typ)
    uint32_t model_address = 0;
    uint8_t flags = 0;  // kStep...
};

struct SequenceClassEntry {
    std::string_view name;       // Klassenname (Befehl 7), Vergleich ohne Groß-/Kleinschreibung
    uint32_t name_address = 0;   // Zeichenkette der Anmeldung, 0: in der Exe nicht angemeldet
    int32_t class_id = 0;        // Tabelleneintrag
    uint32_t handler = 0;        // Nachrichtenfunktion der Klasse
    uint32_t code = 0;           // Funktion mit den Fällen von 0xc14 (bei *M- und Farm-Klassen die Grundklasse)
    uint32_t code_size = 0;      // Größe von code in Byte (Datentest: Nummern im Code)
    uint32_t table_address = 0;  // Paartabelle (Name, Wert), 0 ohne
    std::span<const SequenceCommandEntry> commands{};  // in Reihenfolge der Paartabelle
    std::string_view model{};                          // Modell der Klasse (Export/Pows/...), leer ohne
    uint32_t model_address = 0;
    std::string_view init_object{};  // Objekt, das Nachricht 1 sucht oder anlegt (0xc19), leer ohne
    uint32_t init_object_address = 0;
    bool remove_at_end = false;            // Nachricht 2 gibt das Modell frei (Ende der Sequenz, Die), außer NotDestroy
    bool dropship = false;                 // Landungsschiff: DropshipDone beim Entfernen des Modells (vermutet)
    std::span<const SequenceStep> init{};  // Nachricht 1 in dieser Reihenfolge
    std::span<const SequenceStep> end{};   // Ende der Sequenz (nicht bei SequenceStop)
};

// Binden an Einträge einer laufenden Sequenz durch das Missionsskript (table_entry_by_name_51bb70 im Skript, in
// C1M4 und C1M5): ScriptSignal "<prefix>_sse_attach" bzw. "<prefix>_sse_detach" mit a = Kennung der Sequenz, b = Index
// in components, unit. Bis game/events.h eine eigene Art hat (Wunsch w9-sequenzen).
struct SequenceAttachEntry {
    std::string_view prefix;  // "c1m4"
    std::span<const std::string_view> components;
    std::span<const uint32_t> addresses;  // Zeichenketten in der Exe
};

// Weiter nach dem Anhalten durch SSC2M6SS3: Das Skript C2M6 schickt dafür ScriptSignal "c2m6_transports" mit a = 1
// (im Original 0xc19, c2m6.h kSignalC2m6Transports).
inline constexpr std::string_view kSequenceResumeSignal = "c2m6_transports";
inline constexpr std::string_view kSequenceResumeClass = "SSC2M6SS3";

std::span<const SequenceClassEntry> sequence_classes();
// Klasse nach Namen ohne Groß-/Kleinschreibung (table_500_find_by_name_538280), nullptr ohne.
const SequenceClassEntry* find_sequence_class(std::string_view name);
// Erster Eintrag mit dem Namen ohne Groß-/Kleinschreibung wie pair_table_lookup_51ca20, nullptr ohne (Wert -1: der
// Befehl bleibt im Original ohne Wirkung).
const SequenceCommandEntry* find_sequence_command(const SequenceClassEntry& c, std::string_view name);
std::span<const SequenceAttachEntry> sequence_attach_entries();

}  // namespace restta::mission
