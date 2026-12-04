// Klassen der Objekte, die Skriptsequenzen mit Befehl 7 anlegen (privater Header des Pakets w8-sequenzen, Tabelle aus
// der Exe nach docs/engine/architektur.md 15; Einträge und Belege in sequence_class_table.cpp).
//
// Im Original sucht ss_sequence_update_51be70 den Klassennamen aus Befehl 7 über table_500_find_by_name_538280 (ohne
// Groß-/Kleinschreibung) und legt eine Instanz an; deren Nachricht 1 löst alle Befehle 8 der Sequenz über die eigene
// Paartabelle (Name, Wert) auf (entries_resolve_type8_pairs_51ca70, pair_table_lookup_51ca20: erster Treffer ohne
// Groß-/Kleinschreibung, sonst -1), Befehl 8 schickt dann 0xc14 mit diesem Wert, und die Nachrichtenfunktion der
// Klasse verzweigt nach dem Wert. Die Tabelle hier hält je Klasse die Paartabelle der Exe in Tabellenreihenfolge und
// die Wirkung jedes Falls, soweit die Engine sie braucht (Ereignisse an die Mission, Modelle, Töne, Kamera).
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace restta::mission {

// Wirkung eines Falls der Nachricht 0xc14 im Abspieler.
enum class SequenceAction : uint8_t {
    None,            // in der Engine ohne Wirkung (Triebwerke, Spuren, Sprites, Debugtext)
    Unsupported,     // im Original mit Wirkung, in der Engine nicht umgesetzt (einmal ins Log)
    CreateObject,    // Modell der Klasse anlegen bzw. vorhandenes Objekt mit dem Namen aus dem Argument nehmen (0xc19)
    DestroyObject,   // Objekt mit dem Namen aus dem Argument entfernen
    Die,             // Objekt endet (Nachricht 2 an sich selbst)
    NotDestroy,      // Modell am Ende nicht entfernen
    DropshipLanded,  // Nachricht 0x915 an die Mission (game::EventKind::DropshipLanded)
    BoatLanded,      // Nachricht 0x917 an die Mission (game::EventKind::RetrievalBoatLanded)
    CameraLock,      // Kamera folgt dem Modell mit Versatz (Argument "%f %f %f %f %f %f")
    Message,         // Nachricht message an die Mission (game::EventKind::SequenceMessage)
    Sound,           // nur der Ton sound an der Komponente
};

struct SequenceCommandEntry {
    std::string_view name;   // Name in der Paartabelle der Exe
    int32_t value = 0;       // Wert in der Paartabelle (Fall der Nachricht 0xc14)
    SequenceAction action = SequenceAction::None;
    int32_t sound = -1;      // Ton (Effekttabelle wie ScriptHost::play_effect), -1 ohne
    int32_t message = 0;     // Nachricht an die Mission (Message, DropshipLanded 0x915, BoatLanded 0x917), 0 ohne
};

// Nachricht an die Mission, die die Klasse schon beim Anlegen schickt (Nachricht 1).
struct SequenceInitMessage {
    int32_t message = 0;
    int32_t b = 0;            // zweites Argument im Original (Nummer des Platzes)
};

struct SequenceClassEntry {
    std::string_view name;          // Klassenname (Befehl 7), Vergleich ohne Groß-/Kleinschreibung
    uint32_t name_address = 0;      // Zeichenkette der Anmeldung
    int32_t class_id = 0;           // Tabelleneintrag
    uint32_t handler = 0;           // Nachrichtenfunktion der Klasse
    uint32_t code = 0;              // Funktion mit den Fällen von 0xc14 (bei *M-Klassen die Grundklasse)
    uint32_t code_size = 0;         // Größe von code in Byte (Datentest: Nummern als push im Code)
    uint32_t table_address = 0;     // Paartabelle (Name, Wert), 0 ohne
    std::span<const SequenceCommandEntry> commands;  // in Reihenfolge der Paartabelle
    std::string_view model;         // Modell der Klasse (Export/Pows/...), leer ohne
    uint32_t model_address = 0;
    std::string_view init_object;   // Objekt, das Nachricht 1 sucht oder anlegt (0xc19), leer ohne
    uint32_t init_object_address = 0;
    bool remove_at_end = false;     // Nachricht 2 gibt das Modell frei (Ende der Sequenz, Die), außer NotDestroy
    bool dropship = false;          // Landungsschiff: DropshipDone beim Entfernen des Modells (vermutet)
    std::span<const SequenceInitMessage> init_messages;
};

std::span<const SequenceClassEntry> sequence_classes();
// Klasse nach Namen ohne Groß-/Kleinschreibung (table_500_find_by_name_538280), nullptr ohne.
const SequenceClassEntry* find_sequence_class(std::string_view name);
// Erster Eintrag mit dem Namen ohne Groß-/Kleinschreibung wie pair_table_lookup_51ca20, nullptr ohne (Wert -1: der
// Befehl bleibt im Original ohne Wirkung).
const SequenceCommandEntry* find_sequence_command(const SequenceClassEntry& c, std::string_view name);

}  // namespace restta::mission
