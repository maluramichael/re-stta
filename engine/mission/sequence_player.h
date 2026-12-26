// Abspieler der Skriptsequenzen im Einsatz (Vorbereitung Welle 8, architektur.md 7; Umsetzung Paket w8-sequenzen).
//
// Eingefroren seit der Vorbereitung von Welle 8. Im Original legt ein Missionsskript mit table_instance_new_1f_51ba50
// eine Instanz der Klasse 0x1f an (Daten aus scripted_sequence_load_51ad50, world/sse_file.h); die Instanz bewegt ihre
// Komponenten je Bild nach den Schlüsseln, legt in den Befehlsschlüsseln Objekte an (Befehl 7, z.B. "SSDropShipM",
// "ExplosionEffect", Klassen der Exe), schickt ihnen Befehle (8, z.B. "DropShipFly", "DropShipDoorOpen") und meldet am
// Ende 0xc13 ("Scripted Sequence Dying", scripted_sequence_message_51ac90) an ihren Besitzer.
//
// Schnittstelle in der Engine (Entscheidung 13.27): nur Ereignisse aus game/events.h, keine Marken je Level.
//   ein   SequenceStart (a = Kennung, text = Pfad, b = Schalter kSequenceCamera/kSequenceLoop, unit/other =
//   Darsteller, pos = Ort, der zu jeder Lage der Datei addiert wird, 0x51cb70),
//         SequenceStop (a), SequenceRate (a, value)
//   aus   SequenceEnded (a, text) genau einmal je gestarteter Sequenz ohne kSequenceLoop (auch wenn die Datei fehlt:
//         dann sofort, mit Logzeile), SequenceMessage (Nachrichten der Objekte an die Mission), DropshipLanded und
//         DropshipDone (Objekt SSDropShip*), RetrievalBoatLanded (Rückholboot, 0x917)
// Objekte mit Modell (Landungsschiff, Rückholboot, Transporter) legt der Abspieler über Hooks::spawn als Einheiten der
// Art Object an und bewegt sie je Tick (Unit::place beim Anlegen, danach store in die Zwischenbilder); am Ende der
// Sequenz bzw. bei "...Die" entfernt er sie über Hooks::remove. Darsteller (SequenceStart unit/other, Komponenten
// "Trooper01" ...) bewegt er, solange die Sequenz läuft, und setzt sie danach frei (Flag UnitScripted).
// Kamera: Nur mit kSequenceCamera führt die Komponente "Camera" (Ziel über Target=) die Ansicht über Hooks::camera;
// "CameraLock"/"CameraTrack" eines Schiffs folgen dessen Modell mit Versatz und Winkeln, bis das Schiff die Tür
// öffnet: dann hält die Sequenz an, das Strike-Team steigt einzeln aus (board_strike_team, sequence_disembark.cpp),
// und die Kamera geht zum Trupp zurück. Am Ende und bei SequenceStop
// ruft der Abspieler immer camera(std::nullopt) (Kamera zurück, Eingabe frei), damit keine Sequenz die Eingabe bis zum
// Ende des Einsatzes sperrt (Befund nach Welle 7).
//
// Abbau (seit Welle 10, Audit nach Welle 9): Der Destruktor ruft KEINEN Einhänger und erzeugt keine Ereignisse. Er
// fällt in den Abbau des Einsatzes, in dem HUD, Kamera und Szene schon halb weg sein können (Use-after-free nach
// Welle 9); wer die Ansicht besitzt, räumt der Besitzer selbst (mission::ViewLock::clear, app/mission_systems.cpp).
// Er gibt nur die Darsteller in der UnitList frei, die laut Vertrag länger lebt als der Abspieler. Wer eine laufende
// Sequenz mitten im Einsatz beenden will, schickt SequenceStop. Die angelegten Objekte bleiben in der Liste.
//
// Einsturz (SSC1M7SS5 "CollapseWall"): läuft über Hooks::map_structure (in der Engine set_map_structure unten),
// Trümmer über Hooks::rng und Hooks::floor; beides läuft nach dem Ende der Sequenz weiter.
//
// Zeit: tick(seconds) mit der Dauer des Ticks ohne Zeitfaktor (0x51bbc0 nutzt frame_seconds_get, Befund w8-sequenzen);
// Umrechnung in Einheiten der Datei über world::kSseTicksPerSecond. Phase D nach der Missionssteuerung (Ereignisse des
// Skripts aus demselben Tick).
//
// Debug: Befehl "sequences" (nur lesen, 13.13): je laufender Sequenz Kennung, Pfad, Zeit, Länge, Objekte mit Art,
// Licht und Lage, Statisten, Darsteller, Kamera; dazu laufende Einstürze und fliegende Trümmer.
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/script.h"
#include "world/sse_file.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::world {
class World;
}

namespace restta::mission {

// Zustand einer Struktur aus Kartenobjekten (Klasse 0xeb, entry_eb_message_494d30): heil (Nachricht 1: heiles Objekt
// sichtbar, zerstörtes verborgen), im Einsturz (0x1c17 mit Einsturzmodell: beide verborgen), zerstört.
enum class MapStructureState : uint8_t { Intact, Collapsing, Destroyed };

// Kartenobjekte der Struktur unit umschalten: je das nächste mit dem Klassennamen der heilen bzw. zerstörten Fassung
// (obj_nearest_by_name1c_c8_54ab50, Namen aus game::units::structure_without_model). Rückgabe: Lage der heilen
// Instanz (dort legt das Original das Einsturzmodell an); leer, wenn unit keine solche Struktur ist oder die Karte das
// Objekt nicht hat.
std::optional<vec3> set_map_structure(world::World& world, const game::units::Unit& unit, MapStructureState state);

class SequencePlayer {
public:
    struct Hooks {
        // Objekt mit Modell anlegen (SpawnRequest::model, side Computer, flags UnitNoSelect); kNoUnit bei Fehler.
        std::function<game::units::UnitId(const SpawnRequest& req)> spawn;
        std::function<bool(game::units::UnitId id)> remove;
        // Kamera der Sequenz je Tick; nullopt gibt die Kamera zurück (siehe Kopf).
        std::function<void(std::optional<CameraLook> look)> camera;
        // Effekt (Explosionen der Sequenz, Tabelle wie ScriptHost::play_effect) und Ton an einem Ort.
        std::function<void(int effect, std::optional<vec3> position)> play_effect;
        // Bodenhöhe für Objekte, die auf den Boden gesetzt werden; leer: Höhe aus der Datei.
        std::function<std::optional<float>(float x, float y)> ground;
        // Seit Welle 10 (additiv):
        // Boden unter dem Punkt (Trümmer im Tunnel; world::World::ground_below); leer: ground.
        std::function<std::optional<float>(vec3 point)> floor;
        // Struktur aus Kartenobjekten umschalten (in der Engine set_map_structure); leer: kein Einsturz.
        std::function<std::optional<vec3>(game::units::UnitId structure, MapStructureState state)> map_structure;
        // Zufall des Einsatzes für die Trümmer (rand des Originals); nullptr: keine Trümmer.
        MsvcRand* rng = nullptr;
        // Grundfarbe, mit der die Einheit gezeichnet wird (RGB 0..255), nur für "sequences"; leer: ohne Angabe.
        std::function<std::optional<vec3>(game::units::UnitId id)> light;
        // Where each soldier of the strike team walks to after leaving the dropship: the formation "launch_v" around
        // centre, looking along facing, in the order in which they leave. Empty: each to where he stood.
        std::function<std::vector<std::pair<game::units::UnitId, vec3>>(vec3 centre, vec3 facing)> team_places;
    };
    // Lädt eine Sequenz über ihren Spielpfad; Engine: world::load_sse über die Dateischicht, Tests: Daten im Speicher.
    using Loader = std::function<Result<world::SseFile>(std::string_view path)>;

    struct Running {
        int32_t id = 0;  // Kennung aus SequenceStart::a
        std::string path;
        double time = 0.0;  // Einheiten der Datei
        double length = 0.0;
        double rate = 1.0;
        bool camera = false;
        std::vector<game::units::UnitId> objects;  // angelegte Objekte und gebundene Darsteller
    };

    // units und events müssen länger leben als der Abspieler. Ohne debug::active() keine Anmeldung von "sequences".
    SequencePlayer(game::units::UnitList& units, game::EventQueue& events, Loader loader, Hooks hooks);
    // Ohne Hooks (Vorgabe als eigener Konstruktor: ein Standardargument {} braucht die Vorgaben von Hooks::rng schon
    // innerhalb der Klasse, das erlaubt der Standard nicht).
    SequencePlayer(game::units::UnitList& units, game::EventQueue& events, Loader loader)
        : SequencePlayer(units, events, std::move(loader), Hooks{}) {}
    ~SequencePlayer();
    SequencePlayer(const SequencePlayer&) = delete;
    SequencePlayer& operator=(const SequencePlayer&) = delete;
    SequencePlayer(SequencePlayer&&) = delete;
    SequencePlayer& operator=(SequencePlayer&&) = delete;

    // Je Tick in Phase D nach der Missionssteuerung: neue Ereignisse lesen, alle Sequenzen um seconds weiterführen.
    void tick(double seconds);
    // The strike team that has just been set down is still in the dropship: hidden until the door of the landing
    // sequence opens (SSDropShipLeave, sequence_disembark.cpp). Without a running sequence they come out at once.
    void board_strike_team();
    // Laufende Sequenzen (Debug, Tests).
    std::vector<Running> running() const;
    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Kurzform für Skripte: Sequenz starten (SequenceStart mit a = id, text = path, b = flags).
inline uint64_t start_sequence(game::EventQueue& events, int32_t id, std::string_view path, int32_t flags = 0,
                               game::units::UnitId actor = game::units::kNoUnit,
                               game::units::UnitId actor2 = game::units::kNoUnit) {
    game::GameEvent e;
    e.kind = game::EventKind::SequenceStart;
    e.a = id;
    e.b = flags;
    e.unit = actor;
    e.other = actor2;
    e.text = std::string(path);
    return events.push(std::move(e));
}

}  // namespace restta::mission
