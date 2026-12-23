// Teleporter und Transportsteine (C3M2, C3M7): Klasse 0xc2 (fn_4748f0, teleporter_init_475370, tele_reset_*,
// list_8c_process_474e70), Nvidia-Stand. Gelesen am Decompilat und an den Wegnetzen von C3M2 (Test unten).
//
// Aufbau im Wegnetz: Eine Plattform ist ein Saatknoten Typ 0 mit Schalter 0x2000000 (Auslöser) und der F-Liste der
// Objekte; dort stehen das Podest (Modell "TelePort Gate", wird übersprungen) und bis zu 5 Steine ("...IsleStat..").
// Jeder Stein hat einen eigenen Knoten Typ 6 (Notiz = Nummer des Steins) mit dem Stein in seiner F-Liste und genau
// einer Kante zu einem Knoten Typ 0: das Ziel. In C3M2 gibt es 9 Plattformen auf den drei Inseln und eine in der Mitte;
// 12 Steine verbinden sie. Das Wegnetz verbindet die Inseln nicht (49 Komponenten, Test), nur die Steine bringen den
// Trupp von einer Insel zur anderen.
//
// Ablauf (Nachricht 0x22d an die Plattform, Klick auf den Stein; 0x24f antwortet mit Modus 5):
//   Klick (UnitUsed auf den Stein, nur bei gesetztem Bit 0 des Eintrags): Zustand 1, Zeit 0, Ton 0x146; jede Einheit
//   auf der Plattform bekommt 0x17 (Halt) und wird beschäftigt (0x243).
//   Nach mehr als 0.9 s (0x55c4a8, je Bild 0x213 mit dt): jede Einheit auf der Plattform kommt zur Lage des Ziels plus
//   ihrer Verschiebung gegen die Mitte der Plattform (Boden neu gelesen), Ton 0x147, Zustand 2, Zeit 0.
//   Nach weiteren 0.9 s: Beschäftigt-Merker weg, Zustand 0.
// "Auf der Plattform" ist im Original die Liste +0x8c aus 0x913 (Einheit betritt den Knoten) und 0x914 (verlässt ihn);
// hier der Saatknoten der Region unter der Einheit (nav::region_at), geprüft beim Klick und beim Versetzen.
//
// Abbildung: Der Stein ist eine Einheit der Art Object mit UnitUsable und dem Namen der Kartenobjekts als Label
// (Autopilot "order use label:ic3m5IsleStat07", Klick im Spiel). Das Skript schaltet Steine im Original mit 0x1c13
// (Bit 0 des Eintrags); der Nachbau kennt das noch nicht, alle Steine sind aktiv.
// ABWEICHUNG: der Ton (0x146, 0x147) und das Aufleuchten der Steine beim Überfahren (0x22e) fehlen; die Meldungen
//   0x62c/0x62b an die Mission auch (im Skript von C3M2 liest sie niemand).
#pragma once

#include "core/frame_clock.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/units.h"
#include "nav/nav_mesh.h"

#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <vector>

namespace restta::mission {

inline constexpr double kTeleportDelaySeconds = 0.9;  // g_float_55c4a8
inline constexpr uint32_t kTeleportPadFlag = 0x2000000u;

// Ein Stein, wie ihn das Wegnetz beschreibt.
struct TeleportStone {
    std::string name;                     // Name des Kartenobjekts (F-Liste)
    std::string note;                     // Notiz des Steinknotens, in C3M2 "1" bis "11"
    nav::NodeIndex pad = nav::kNoIndex;   // Plattform, auf der er steht
    nav::NodeIndex dest = nav::kNoIndex;  // Ziel (Knoten Typ 0 am Ende der Kante)
};

// Alle Steine eines Wegnetzes: Knoten Typ 6 mit einer Kante, einem Objekt in der F-Liste und einer Plattform, die
// dasselbe Objekt nennt.
std::vector<TeleportStone> find_teleport_stones(const nav::NavMesh& net);

class TeleporterSystem {
public:
    // Legt je Stein eine bedienbare Einheit am Kartenobjekt gleichen Namens an (Rückgabe: Zahl). Ohne Wegnetz oder
    // Steine passiert nichts.
    int build(const nav::NavMesh& net, std::span<const MapFeature> features, game::units::UnitList& units);

    // Je Tick (nach den Klicks): liest UnitUsed auf Steinen und führt die Zustände aus.
    void tick(game::units::UnitList& units, game::EventQueue& events, const FrameTime& t, const GroundFn& ground);

    // Cloak of the travellers (0x25d): on for everybody on the platform at the click, off for all units at the end.
    void set_cloak_hook(std::function<void(game::units::Unit&, game::units::Cloak)> hook) { cloak_ = std::move(hook); }

    size_t stones() const { return stones_.size(); }
    // Läuft gerade ein Versetzen (Zustand 1 oder 2)?
    bool busy() const;

private:
    struct Gate {
        TeleportStone stone;
        game::units::UnitId unit = game::units::kNoUnit;
    };
    struct Pad {
        nav::NodeIndex node = nav::kNoIndex;
        int state = 0;  // 0 ruht, 1 wartet auf das Versetzen, 2 wartet auf das Ende
        double timer = 0.0;
        size_t gate = 0;  // Stein, der gerade läuft
    };

    std::vector<game::units::UnitId> on_pad(const game::units::UnitList& units, nav::NodeIndex pad) const;
    void halt(game::units::UnitList& units, nav::NodeIndex pad) const;
    void on_use(game::units::UnitList& units, game::units::UnitId stone_unit);
    void move_pad_units(game::units::UnitList& units, const TeleportStone& st, const GroundFn& ground);

    const nav::NavMesh* net_ = nullptr;
    std::vector<Gate> stones_;
    std::vector<Pad> pads_;
    std::function<void(game::units::Unit&, game::units::Cloak)> cloak_;
    uint64_t cursor_ = 0;
};

}  // namespace restta::mission
