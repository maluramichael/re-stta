# Autopilot "vom Start bis zum Ende": Routen für Kapitel 1 (Abschnitte 16 bis 19)

Teil von [docs/autopilot.md](../autopilot.md). Format und Verben: Abschnitt 9 in [umsetzung.md](umsetzung.md).

## 16. C1M3 und C1M4 ohne Informationshilfen (RST-5640)

`tests/playthrough/03_c1m3.route` und `04_c1m4.route` führen die Strecke bis zur Übersicht vor C1M5. Sie zählen keine Hilfe, der Lauf zählt nur die feste Saat.

Gemessen am 22.12.2026 mit `uv run --no-project python -I tools/autopilot.py --seeds 1-13 --to 04` (Release, kopflos): **13 von 13 Saaten** bis zur Übersicht vor C1M5, je Lauf 35 bis 62 s Wanduhr. Darunter 9 und 12, mit denen das Debug-Skript `kampagne-c1-sieg.txt` C1M4 verlor.

### C1M3 "Bughouse II"

Die Plasma-Bugs stehen still (ihre Lage ändert sich im ganzen Einsatz nicht), darum trifft ein Rechtsklick auf ihren Weltpunkt. Sie schießen nur bis 15 m. Aus 60 m und mehr gewinnt der Zug nichts: Raketen- und Granatwerfer haben dort keine freie Sicht (`weapons`: `prüfung 0x8`), ein Angriff auf den Boden (`attack X,Y`) trifft den Bug nicht. Aus 12 bis 20 m erledigen ihn die Gewehre mit drei Angriffsklicks.

| Plasma-Bug | Weltpunkt (X,Y,Z) | Halteplatz (`move`) | Drehung der Kamera (Zähler, Summe) |
|---|---|---|---|
| Nordwest | 257.59,835.42,45 | 268,826 | -75 (-75) |
| Nordost | 847.86,223.54,23 | 800,262, dann 836,236 | +313 (238) |
| Nord | 369.08,127.71,42 | 430,140, dann 378,140 | +139 (377, gleich -251) |

Die Zähler folgen wie in Abschnitt 11 aus der Peilung vom Halteplatz zum Ziel (`atan2(dx, dy) * 100`). Dazwischen: die sechs Verwundeten an ihren Plätzen um (500 bis 560, 430 bis 470), zweimal Nachschub am Depot (691,378), weil die Gewehre sonst leer werden.

Rückweg: ab dem letzten Plasma-Bug laufen 210 s. Die Route setzt `behaviour berserk` (der Zug bleibt unterwegs nicht zum Schießen stehen), marschiert auf (170,555) und ruft, sobald der Knopf `command_14` erscheint. Danach vierzehnmal alle 75 Ticks der Befehl auf die Zonenmitte, weil ein Soldat, der an einem Kameraden lehnt, seinen Auftrag beendet (gemessen: alle an Bord nach 600 Ticks, Einsatzende frühestens nach 1220, danach darf kein Befehl mehr kommen; RST-5641). Der Umweg über das Depot 2 (235,483) aus `c1m3-sieg.txt` ließ die Uhr ablaufen.

### C1M4 "Paradise Lost"

- Die Zielzeile "Locate Munitions Depot" steht schon während der Landung, Befehle nimmt der Einsatz erst rund 900 Ticks später an ("eingabe: gesperrt"). Kein sichtbares Zeichen zeigt den Wechsel, darum `waitticks 1500`.
- Am Depot (752.4,910.3) erscheint der Knopf `command_13` und startet die Transporter. Der Zug läuft voraus zum Flughafen (383,126) und wartet auf "Go to Retrieval Zone".
- Ruf von (357,138) in Formation 5, Einsteigen in Formation 0 mit zehn Befehlen auf (383.3,126.2). Eine Route hat keine Schleife, darum mit Reserve: nach dem Ende des Einsatzes werden `select` und die Befehle ignoriert wie Eingaben auf der Nachbesprechung (RST-5811).

### `expect log` gilt je Abschnitt (RST-5811)

`expect log` und `waitfor log` sehen in einer Route nur Zeilen, die seit dem Beginn des Abschnitts (Datei) geschrieben wurden: der Übersetzer setzt dort `route_section`. Vorher fand "Missionssteuerung: Ausgang gewonnen" aus C1M2 auch ein verlorenes C1M3. Die Routen nennen den Einsatz trotzdem ("Einsatz beendet: C1M3, gewonnen"), das liest sich im Log eindeutig. Test ohne Spieldaten: `engine/tests/app/test_debug_console.cpp`.

### Pre-Push

`.githooks/pre-push` baut `restta` und fährt `tools/autopilot.py --seeds 1` über alle Routen, wenn ein Spielordner da ist (`RESTTA_DATA`, sonst die Vorgabe von `tools/check.py`). Ein grüner Lauf wird in `.local/autopilot-passed.txt` gemerkt, spätere reine Doku-Änderungen laufen nicht neu.

## 17. C1M5 without information helps (RST-5641)

`tests/playthrough/05_c1m5.route` plays from the overview before C1M5 to the one before C1M6. Measured on 2026-12-22 (macOS, release build, headless): **26 of 26 seeds** in the full run from the program start, and 39 of 39 runs of the section alone (13 seeds, each with 0, 7 and 19 extra ticks before the first order). Usually nobody or one soldier dies, in the worst run six.

- **Equipment:** `AutoSelect` hands out the capture gun and gives it to the lieutenant. It is his only weapon, no weapon switch is needed.
- **Rallying points:** without waits on the way the lieutenant runs ahead and reaches the fort alone. The route stops at (640,180), (410,164) and (232,178).
- **Detour:** the straight way from the engineers to the family passes the tanker hole at (332,795) and costs half the platoon. The way over (235,721), (281,684) and (378,690) costs nobody.
- **Tanker (since RST-5861):** it sees 151 m like in the original, leaves its hole and follows. After the family scene the rocket launchers shoot it (RST-6187): the camera is turned and tilted east and it is clicked at (291, 778, 18), no help (RST-6250). That is where it stands with seed 1; a pick through its legs takes a bug hole far behind it, so check the `Ziel` of the `HUD: Befehl` line in the log when the point changes (seed 1: unit 91). Since RST-6247 the route clicks five times instead of four: with seed 1 only one of the launchers is still alive there. Measured on 2026-12-30 (Windows), seeds 1, 2 and 4 to 8 run green to the end of C1M5. With seed 3 the tanker kills the launcher on the way to the family, the lieutenant shoots alone and dies. Tried for seed 3 without success: two more launchers or pulling the lieutenant back wins seeds 1 to 8 but changes the platoon of seed 1, which breaks the recordings of 06 to 09 (the launchers break 09, the retreat 06). The seed counts above are from before.
- **Locked input:** after "Rescue family" (about 2600 ticks) and "Capture Hopper" (about 260 ticks) a scene holds the input and orders are lost. No visible sign shows the end, hence fixed waits.
- **Way out of the family scene (RST-5921):** the route marches straight back through the engineers and the family. In the original they stand in nobody's way: the creation code `0x4b7dc0` clears type flag `0x400000` (found by others) in unit `+0x18` of all five, and neither the script (`0x4b6d20`) nor the scene classes (`0x502480`, `0x5028d0`) set it again. The engine does the same with `UnitPassable`; before, soldiers wedged at about (495,752).

**Catching the Hopper.** Three Hoppers sit still on a plateau at about (191.4,484), height 45, until somebody disturbs them. The gun reaches 80 m but needs a free line of fire over the edge. Of twelve places tried only (258,505) and (262,500) hit all three in each of four seeds; the route stands at (260,502). Three right clicks throw a net each (5 s between two shots), further right clicks on a captured bug call the capture ship. A click that misses the bugs is a move order and sends the lieutenant towards the plateau, so the route clicks two short rounds and then orders everybody back at once.

**Retrieval:** ammunition at the depot (325,485), march in formation 5 with normal behaviour, call with `command_14` from (764,478), wait outside until the boat is down, seven boarding orders 60 ticks apart (measured: all aboard after 220 ticks, the mission ends after 440 at the earliest).

## 18. C1M6 without information helps (RST-5641)

`tests/playthrough/06_c1m6.route` plays on to the overview before C1M7. Measured like section 17: **26 of 26 seeds** in the full run, 39 of 39 runs of the section alone, nobody lost in 35 of them. The route does not catch a Chariot, the mission does not need it.

- **Landing:** the input is locked for about 840 ticks, "Capture Chariot" only appears at the first node (231.7,1116.5).
- **March:** one order to the outpost stretches the platoon over 100 m and costs up to four soldiers at the bug holes around (700,170). With rallying points at (160,461.5) and (621,111) all twelve arrive.
- **Ammunition:** the rifles fire at the bug holes all the time and up to eight are empty during the 165 s in the outpost. Without a refill the lieutenant died in 2 of 13 full runs. The depot at (518.5,1180.2) reaches about 9 m, a column is 15 m long: a second point behind it, (511,1193), brings the rear half past it.
- **Owen at the gate:** the script waits until Owen himself crosses (645,1089.8). He walks last, and a platoon that stops there blocks him, so the mission stands still. The route marches on to (632.6,1140), then everybody crosses the gate.
- **Holding:** at (640,1108), inside the walls and outside the landing zone. In front of the gate the platoon lost up to six soldiers, inside hardly anyone.
- **Boarding:** five orders 200 ticks apart. Three are too few for twelve or more soldiers. The mission ends about 1000 ticks after the last one is aboard, and then `select` no longer exists.

### Lesson: 13 green seeds are one sample

The first version of C1M6 won 13 of 13 runs entered at the section and lost 2 of 13 full runs. Extra ticks in front of the first order give new samples at no cost. They must come after the last `waitfor text` of the landing: before it the wait falls back into step and all runs are the same.

## C1M7 in the debug script (RST-5913)

`tools/restta-scripts/c1m7-sieg.txt` (generator `tools/gen_c1m7_sieg.py`, last leg of `kampagne-c1-sieg.txt`) is not a route: it uses `waitfor log` and `nearest:`. What decides the mission:

- **Equipment:** eight missile launchers (`s2` to `s9`), a grenade launcher for the lieutenant and two medics.
- **Lieutenant:** never gets an attack order. Without sight of the target they walk up to it and die.
- **Tanker at SS5:** only two scouts step on the trigger, the squad waits 90 m back and the launchers shoot.
- **Spit bugs:** the whole squad walks to the near trigger (875, 1053). After the attack the engine moves most spit bugs out of the two 40 m zones, as the original does (`0x4d2040`, `0x4d20e0`). The outer ones stay and are attacked with `order attack nearest:type:24@X,Y`.
- **Retrieval:** the medics and DeSilva need their own move order into the zone.


## 19. C1M7 as a route (RST-5642)

`tests/playthrough/07_c1m7.route` plays C1M7 with a player's inputs only and ends in the overview before C2M1. Briefing, equipment and debriefing are written by hand. The mission block between the two marker lines is **recorded** by `tools/record_c1m7.py`: a fixed list of moves, clicks on bugs, camera drags, squad keys and waits, too long to write by hand (about 25 minutes of game time).

**How it is recorded.** The tool plays the route from the main menu and takes over after the equipment screen (`RESTTA_FOLLOW`, `engine/app/debug_console.h`: the engine reads further script lines from a file and stands still until they are there). It decides from what the program knows (`nearest`, `team`, `objectives`) and keeps only the inputs. It starts the engine with the line of `tools/autopilot.py`, so the recorded run is the run of the hook.

```sh
uv run --no-project python -I tools/record_c1m7.py --exe build/Release/restta.exe --data <game folder> --near 20
```

`--state <06_c1m6.plt>` (kept by a green `tools/autopilot.py` run, `autopilot/seed-1/` below its `--out`) enters at the section instead of the main menu and records the same run in about 90 seconds. `--near` is the distance at which a bug stops the march (16 to 30); try several when a recording is lost.

**What the recording is tied to.** The seed, the window size and the platoon that the sections before leave behind. The start tick no longer matters (RST-6247): `--from 07` plays the same mission as the full run, `Mission end: simhash f1f39f8e182bae63` at mission tick 37138 both ways (start at program tick 484 and at 138080, seed 1, 2026-12-30). Two things had made it matter:

- **The mission got the clock of the program.** 1/30 s is no whole number of milliseconds, so the steps of the bug AI and the bug holes came as 33, 33, 34 ms in another phase for every start tick. Now `EngineMissionScene` counts ticks and milliseconds from its own first tick. Test: `app: a fight gives the same state hash whatever tick it starts at`.
- **The routes counted from the click on `LaunchTeam`.** The first transition after the program start fades for 0.4 s, later ones do not: the first mission begins 28 ticks after the click, every later one 15. Routes 06 to 09 now wait for the HUD (`waitfor ui is`) and count from there, `tools/test_scripts.py` refuses a `waitticks` in between.

**How the original counts** (`nvidia`): it has no tick counter at all. The game logic steps by the length of the frame, averaged over three (`frame_seconds_avg` `0x533f10`). `time_update` `0x537790` adds up differences of `timeGetTime`, and only `timers_ms_update` `0x5377d0` reads the sum, to take the time since its last pass off the remaining time of each timer. So a mission does not depend on how long the program has been running, and the engine now keeps to that.

**The way that wins:**

- **Equipment:** eight missile launchers, the lieutenant keeps a rifle so that "select special" means the launchers only.
- **Spit bugs:** one salvo at each bug 31 to 60 m away. Attack on the ground does nothing in the engine, so the bug itself is clicked, after the camera is turned and tilted onto it.
- **DeSilva:** everybody else is stored as squad 1 before the rescue, DeSilva becomes squad 2 and waits until the zones are clear.
- **Tanker at SS5:** the launchers step on the trigger, fall back to (452,506) and shoot.
- **Sigma 5:** no path leads up to the two zones. From (900,1085) the launchers see the bugs that stay there.
- **Retrieval:** the squad walks to the pickup zone first, then DeSilva follows alone in stealth over the cleared way.

**Measured** (2026-12-24, with an older recording, Windows, full run from the main menu, seeds 1 to 8): **seed 1 wins C1M7** and ends at the `gap` line of `22_ende.route` with the overview before C2M1; a run with one extra section opened the C2M1 briefing from there. Seeds 2, 3, 4, 7 and 8 reach C1M7 and lose it (a recording fits one seed), seeds 5 and 6 already stop in C1M4 (RST-6250). The only help counted is the fixed seed.
