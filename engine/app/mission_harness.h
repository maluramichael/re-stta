// Testrahmen "Gefecht mit echten Systemen" (Vorbereitung Welle 10, architektur.md 7, Entscheidung 13.77).
//
// Eingefroren seit der Vorbereitung von Welle 10. Umsetzung `w10-gefecht-test` (app/mission_harness.cpp, Aufbau und
// Nullwege dort im Kopf; restta_tests braucht dazu bis zur Trennung vom GL-Teil
// tests/app/test_mission_fight_ohne_gl.cpp).
//
// Befehle: eine Zeile läuft, sobald die vorigen erledigt sind, frühestens in ihrem Tick (0: sofort der Reihe nach).
// Es gibt die Befehle der Spielsysteme (select, order, team, objectives, retrieval, units, sequences, simhash, ...),
// die Ablaufsteuerung der Debug-Skripte (repeat, while, if, else, end, waitcmd) und von den Befehlen der Engine wait,
// echo, state (nur die Zeilen des Einsatzes), waitfor ui|log|state und click auf Knöpfe des HUD; shot und texts tun
// nichts. teleport und god werden abgelehnt (13.46). Scheitert ein Befehl, endet der Lauf in diesem Tick (Logzeile
// "run_fight: Befehle in Tick N abgebrochen"); ein unbekannter Befehl ist ein Fehler vor dem ersten Tick.
//
// Zweck: Ein Einsatz läuft in restta_tests ohne Fenster, ohne OpenGL und ohne Ton mit allen Systemen, die
// app::MissionSystems im Spiel zusammensteckt (Wegnetz, Einheiten, Bewegung, Waffen, Geschosse, Bug-KI, Wanzenlöcher,
// Missionsskript, Sequenzen, Rückholung, Wecken), über eine feste Zahl Ticks mit Saat und einer Befehlsliste in der
// Sprache des Autopiloten (mission/autopilot.h). Damit laufen Gefechte der Abnahmeskripte (c1m2-sieg.txt ...) und
// Saatreihen (1 bis 13) als Test statt nur im echten Lauf, und der Abbau mitten in einer Sequenz ist prüfbar (Audit
// nach Welle 9: Use-after-free in ~MissionSystems). Entscheidung 13.42 (Gefechtstest nur als kopfloser Skriptlauf) ist
// damit ergänzt: beides gilt, der kopflose Lauf bleibt der Beleg im echten Programm.
//
// Regeln für die Umsetzung: dieselben Codepfade wie im Spiel (MissionSystems selbst, kein Nachbau der Verdrahtung);
// was das Fenster liefert (Renderer, Texturen, Kamera), wird weggelassen oder durch die vorhandenen Nullwege ersetzt;
// Befehle sind Spielerbefehle (from_player, keine Entwicklerbefehle, 13.46); Zufall nur aus der Saat.
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace restta::render {
class Renderer;
class TerrainRenderer;
}  // namespace restta::render
namespace restta::gfx {
class TextureRegistry;
}  // namespace restta::gfx

namespace restta::mods {
struct ModSet;
}  // namespace restta::mods

namespace restta::app {

class EngineMissionScene;

// A window to draw into (all three set, renderer initialised), for restta_simbench. Empty: nothing is drawn.
struct FightGraphics {
    render::Renderer* renderer = nullptr;
    gfx::TextureRegistry* textures = nullptr;
    render::TerrainRenderer* terrain = nullptr;
};

struct FightSetup {
    std::string level;        // Name der Leveltabelle ("C1M2")
    uint32_t seed = 1;        // wie --seed
    uint64_t ticks = 900;     // höchstens so viele Ticks (30 je Sekunde Spielzeit)
    uint64_t idle_ticks = 0;  // ticks the program runs before the mission starts (front end, earlier missions)
    std::string platoon;      // Spielpfad einer .plt wie --platoon (leer: Zug wie --mission)
    // Befehle des Autopiloten, je Zeile "<tick> <befehl>" (z.B. "30 select team", "31 order move world:812,640").
    // Sonderzeile "<tick> abort" bricht den Einsatz ab (Prüfung des Abbaus mitten im Lauf).
    std::vector<std::string> commands;
    bool stop_on_end = true;  // beim Ausgang des Einsatzes (gewonnen, verloren) anhalten
    // Called before the first tick and after every tick, may change the world; false ends the run.
    std::function<bool(EngineMissionScene&, uint64_t tick)> probe;
    FightGraphics graphics;
    const mods::ModSet* mods = nullptr;  // like --mods
};

struct FightReport {
    uint64_t ticks_run = 0;
    bool won = false;        // Missionssteuerung: Ausgang gewonnen
    bool lost = false;       // Ausgang verloren (Ziele verfehlt, Leutnant tot)
    std::string outcome;     // Ausgang als Text wie in "objectives" (leer: läuft noch)
    int soldiers_alive = 0;  // Strike-Team am Ende
    int soldiers_dead = 0;
    int enemies_dead = 0;
    bool sequence_running = false;  // beim Ende lief eine Sequenz mit Kamera (Abbautest)
    uint64_t sim_hash = 0;          // mission/sim_hash.h am Ende
    std::vector<std::string> log;   // Logzeilen des Laufs ab Stufe info (für CHECKs auf Logmarken)
};

// Einsatz ohne Fenster mit allen Systemen. Fehler: Level unbekannt, Dateien fehlen, Befehlszeile unlesbar.
Result<FightReport> run_fight(const files::FileSystem& fs, const FightSetup& setup);

}  // namespace restta::app
