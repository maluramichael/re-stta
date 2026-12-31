# Autopilot "vom Start bis zum Ende": Lückenanalyse (#3547)

Ziel nach Handbuch 30: ein Lauf vom Programmstart (Launcher, Hauptmenü, Zug anlegen, Besprechung, Einsatzwahl) durch alle Einsätze der Kampagne (C1M1 bis C1M7, Kapitel 2 und 3) bis zum Abspann, **nur mit Befehlen, die ein Spieler hat**. Jede verbliebene Hilfe wird gezählt (`engine/app/help_counter.h`), Ziel null.

Stand der Analyse: `master` bei `7975c38` (Engine, Wellen 1 bis 9 und Vorbereitung Welle 10). Welle 10 liegt noch nicht auf `master` (ihre Integration läuft getrennt); was sie ändert, ist hier **nicht** belegt und steht nur als Abhängigkeit in der Aufgabenliste. Belegt heißt: gelesen in der genannten Datei und Zeile oder in `docs/engine.md`, ein Lauf ist nicht neu gefahren worden (kein Spielstart in dieser Arbeit).

## Teile

- [Lückenanalyse (Abschnitte 1 bis 8)](autopilot/analyse.md): 1. Was heute vorhanden ist; 2. Die Kette vom Programmstart bis zum Abspann; 3. Einsatz für Einsatz; 4. Was an den heutigen Routen gegen Handbuch 30 verstößt oder fehlt; 5. Hilfenzähler; 6. Schaufenster (Handbuch 31); 7. Quellen für den Weg; 8. Aufgabenliste für die nächste Welle (priorisiert)
- [Umsetzung: Routen, Saaten, Verben (Abschnitte 9 bis 15)](autopilot/umsetzung.md): 9. Routenformat und Leser (Aufgabe 1); 10. Saat-Messung (Aufgabe 4); 11. C1M2 ohne Informationshilfen (Aufgabe 2); 12. Kette vom Programmstart (Aufgabe 5); 13. Training (Aufgabe 11); 14. Verben für Spezialaktionen (Aufgabe 6); 15. Ausrüstung als Spielerbefehl (#3251, #3547)
- [Kapitel 1 (Abschnitte 16 bis 19)](autopilot/kapitel-1.md): 16. C1M3 und C1M4 ohne Informationshilfen (RST-5640); 17. C1M5; 18. C1M6 without information helps (RST-5641); 19. C1M7 as a route (RST-5642)
- [Chapter 2 (section 20)](autopilot/kapitel-2.md): 20. C2M1 as a route (RST-5644), 21. C2M2 (RST-5645)

## Messstand 22.12.2026

Gemessen auf `master` bei `1e22524` (Release-Build, kopflos, `--speed 0`, Spielordner mit dem Nvidia-Stand).

| Lauf | Ergebnis |
|---|---|
| `tools/autopilot.py --seeds 1..13 --to 04` (Routen, nach RST-5640) | 13 von 13 Saaten bis zur Übersicht vor C1M5, 1 Hilfe (feste Saat) |
| `tools/autopilot.py --seeds 1-26` (all routes, macOS, after RST-5641 on top of RST-4084) | 26 of 26 seeds (1 to 26) up to the overview before C1M7, end at the `gap` line of `22_ende.route`, 1 help (fixed seed) |
| `tools/autopilot.py --seeds 1-8` (all routes, Windows, RST-5642) | **seed 1 wins C1M7** and ends before C2M1 (1 of 8); seeds 2, 3, 4, 7, 8 lose C1M7, seeds 5 and 6 stop in C1M4; 5 helps |
| all routes, seeds 1 to 8, one run each (Windows, RST-5644) | **seed 1 wins C2M1** and ends before C2M2 (1 of 8); seeds 2, 3, 4, 7, 8 lose C1M7, seeds 5 and 6 stop in C1M4; 5 helps |
| all routes, seed 1 (Windows, RST-5645) | **seed 1 wins C2M2** and ends before C2M3; 5 helps |
| `tools/autopilot.py --seeds 1..5` (Routen) | 5 von 5 gewinnen C1M2, Ende an der `gap`-Zeile von `22_ende.route`, 1 Hilfe (feste Saat) |
| `kampagne-c1-sieg.txt`, Saaten 1 bis 13 | 11 Saaten gewinnen C1M2 bis C1M6, Saaten 9 und 12 verlieren in C1M4; **keine gewinnt C1M7** (RST-4084; nach dessen Sichtfix Saaten 1 bis 8 nachgemessen: 8 von 8 gewinnen C1M2 bis C1M6, 0 C1M7) |
| `kampagne-c1-sieg.txt`, seeds 1 to 8 (Windows, RST-5913) | **seed 4 wins C1M7** and the whole chapter; seeds 1, 2, 3, 6 and 8 lose before C1M7, seeds 5 and 7 reach it and fail there |
| `tools/autopilot.py --seeds 1-8 --to 05` (Windows, RST-6250) | **8 of 8 seeds** green to the end of C1M5 (before: 6 of 8, seeds 3 and 8 lost C1M5; seeds 5 and 6 no longer stop in C1M4); 1 help (fixed seed) |
| all routes, seed 1 (Windows, RST-6250) | **seed 1 wins C1M2 to C2M2** and ends at the `gap` line of `22_ende.route`; 1 help (fixed seed) |
| all routes, seed 1 (Windows, RST-6220) | **seed 1 wins C1M2 to C2M2** after soldiers stopped walking through walls to a target; 07 and 08 recorded again, 09 wins unchanged; 1 help (fixed seed) |
| all routes, seed 1 (macOS, RST-6191) | **seed 1 wins C1M2 to C2M2** after a bug on a steep slope pushes on instead of standing still; 07, 08 and 09 recorded again; 1 help (fixed seed) |
| all routes, seed 1 (macOS, RST-6240) | **seed 1 wins C1M2 to C2M2** after stealth, cloak and mass count for the bug holes; 07, 08 and 09 recorded again; 1 help (fixed seed). Seeds 1 to 13 to the end of C1M6: 12 of 13 before and after |
| `tools/simtests.py` (RST-6082, Windows; seeds counted again with RST-6191) | all default scripts green; pinned seeds, since RST-6191: `c1m5-sieg` 3 (8 of 1 to 24 win, 7 before), `kampagne-c1-sieg` 14 since RST-6240 (14, 22, 24, 34 and 36 of 1 to 36 win, before 13, 16 and 32). Never won, marked `# entwurf:` and skipped: `c1m7-sieg` and `gefecht-spucker` (seeds 1 to 24), `c2m1-sieg`, `c2m2-sieg`, `c2m3-sieg` |

Das Kampagnenskript ist keine Route: es wartet auf Zustand und Log (`waitfor state`, `waitfor log`, `waitcmd`) und zielt über `label:`, `nearest:` und Einheitenkennungen. Der Hilfenzähler sieht das nicht (er zählt dort nur die Saat); Ziel nach Handbuch 30 sind Routen je Einsatz. `simtests.py` wertet ein `-sieg`-Skript seit diesem Stand nur dann als "ok", wenn im Log ein Einsatz gewonnen und keiner verloren wurde (vorher galt `c2m1-sieg` trotz Niederlage als "ok").

## Recorded wins (RST-5862)

The "winnable" lines of `progress/features.txt` ask for the case `win: <mission>`. It exists when the mission is in
`progress/engine-wins.json`, which `tools/autopilot.py --record` writes after a full run (no `--from`, `--to`,
`--probe-gaps`, `--via-launcher`). The file holds mission, lowest seed that won it, commit and route file; a route of
another folder (training) keeps the missions the other one recorded.

A mission is recorded when, in the run of that seed:

- the exit code is 0 or 20 (the run came through or ended at a known `gap`),
- the last route file of the mission ended (`route: ende`) and the log has its win line (`Missionssteuerung: Ausgang gewonnen`,
  the line of the `waitfor log` command does not count),
- no help but the fixed seed belongs to it. The log lists the helps of the route at the start (`Route: Hilfe <kind>: <text> (<file>:<line>)`);
  such a help counts against the mission of its file only. A help of no mission (the menu route) or one that is not
  in the route (a cheat, a direct start) counts against the whole run.

Seed 1 (RST-5644): C1M2, C1M3, C1M4, C1M6, C1M7, C2M1 and C2M2 are recorded. C1M5 is won too, but its route still holds four target
searches (`attack nearest:bug`, RST-6187). Everything not recorded is listed in [release-gaps.md](release-gaps.md);
`tools/engine_progress.py --check` fails when an open feature is missing there. Tests: `tools/test_autopilot.py`,
`tools/test_engine_progress.py` (the pre-push hook runs both).

## Test from the changed place (RST-3984)

After one full green run, enter at the section that the change touches instead of playing everything again:

```sh
uv run --no-project python -I tools/autopilot.py --exe <restta> --data <game folder> --seeds 1-13             # full, keeps the states
uv run --no-project python -I tools/autopilot.py --exe <restta> --data <game folder> --seeds 1 --from 03 --to 03
restta --script tests/playthrough -autopilot-seed 1 -autopilot-from 03 -autopilot-to 03                      # the engine directly
```

`tools/affected.py` (the pre-push hook) does this by itself and keeps the states of the last run from the start in `.local/route-states` of the main work tree. Measured on 2026-12-28 (Windows, seed 1, each section alone with the state the same code had just written): `02` to `06` and `22_ende` are green, `07_c1m7`, `08_c2m1` and `09_c2m2` stopped at a click that lies outside the picture. Since RST-6247 (2026-12-30) those three win alone as well and end with the same `Mission end: simhash` as in the full run: a mission counts from its own first tick, a route from the first HUD of the mission ([section 19](autopilot/kapitel-1.md)).

Measured on 2026-12-22 (macOS, release build, headless): seeds 1 to 13 are green up to the gap in `04_c1m4`, and for each seed the entries at 02, 03 and 04 give the same log per section as the full run (camera tick numbers left out). Details: [section 9](autopilot/umsetzung.md).

## Video (#3890)

`restta.exe -showcase-record DATEI.mp4` (auch im Launcher unter Developer) nimmt den Lauf auf: unsichtbar wie `--headless`, ohne Tongerät, ein Bild je Logiktick (30 Bilder/s, ohne `--res` 1920x1080), 48 kHz Ton aus dem Software-Mischer, Kodierung durch `ffmpeg` aus dem PATH (`engine/app/recorder.h`, das Bild und Ton an `re::VideoRecorder` aus anvil gibt). Das Video läuft in Spielgeschwindigkeit, egal wie schnell gerechnet wird.

For YouTube (handbook 42): `-showcase-nomusic` keeps the music bus and the two sequence music effects silent and skips the movies (effects and speech stay). `-showcase-tempo N` shortens a long run: missions write one video frame per N ticks, a spoken dialogue and the menus stay at one. The logic ticks are the same either way.

`tools/video.py` records the routes under `tests/playthrough/` with seed 1 (no music, tempo 3) and writes a `.txt` next to the video with commit, length, tempo, end point and helps. The routes click by screen position and only hold in the 640x480 view they were recorded in (a 16:9 view loses missions), so `-showcase-classicview` keeps that view and scales it into the 1920x1080 picture with blurred borders.

The pictures of a mission come from a follow camera (`engine/app/director_camera.h`): it stays on the squad and turns slowly. Input and simulation keep the camera of the route. `tools/video.py` cuts a picture that stands still for more than 18 s down to 15 s in the finished file. Mission and current `step` line of the route are drawn top right (`step` lines cost no ticks).

```sh
uv run --no-project python -I tools/video.py --data <game folder> --out <video folder>
```

## Gezielt anspielen (#3753)

`uv run --no-project python -I tools/try.py <stelle>` startet die Engine direkt an einer Stelle (Einsatz per `--mission`, Kampagnenskript), ohne Argument kommt die Liste. Mit `--shot N` läuft sie im Hintergrund ohne Fokus und legt das Bild nach N Bildern unter `work/try/<stelle>.png` ab, `alle` geht jede Stelle durch, `--seed` setzt die Saat. Pro neuem Merkmal eine Zeile in der Tabelle am Anfang des Skripts.
