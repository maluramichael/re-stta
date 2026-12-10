# Eigene STTA-Engine (Branch `engine`, #3251): Welle 7

Teil von [docs/engine.md](../engine.md).

## Vorbereitung Welle 7 (3.12.)

Architektur-Schritt vor zehn parallelen Paketen. Ziel der Welle ist Meilenstein 7 nach dem Kriterium der Schleife: alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (Testschalter, Log je Einsatz); Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite; `.plt`-Spielstände werden geschrieben und vom eigenen Leser byte-gleich gelesen; Besprechungen mit Karte, Text und Zugplätzen; Videos über den eigenen Indeo-5-Dekoder. Eingearbeitet sind das Gate und die Abnahme von Welle 6 (Commit `1163e7f`): Den Angriff der Bugs belegt der Durchlauf über seine Zählung je Einsatz (C1M3), Strukturen bekommen Modelle (`w7-strukturen`), Sprechkopf, Effekte und Kamerafahrten kommen mit `w7-hud-ton`, die Nachbesprechung nach dem Training zeigt den richtigen Zug (`w7-ablauf`, `w7-kampagne`), das Strike-Team landet in allen Einsätzen (`w7-einsatzstart`), der Filmspieler kommt mit `w7-film`. Aufträge mit vollständigem Text: `work/welle7.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14.

### Umfang

| Kriterium Meilenstein 7 | Pakete | Beleg bei der Integration |
|---|---|---|
| 25 Einsätze je 300 Ticks | `w7-ablauf` (`--sweep`), `w7-einsatzstart` (Strike-Team landet überall), `w7-strukturen` | `--sweep` Exit 0, je Einsatz eine Logzeile mit Strike-Team im Wegnetz, Schaden und Toten |
| Sieg führt weiter | `w7-ablauf` (Ergebnis, Trainingsweg), `w7-kampagne` (Nachbesprechung, nächster Level), Skripte | C1M1A gewinnen, Trainingsauswahl, C1M1B startet; C1M2 gewinnen (wenn das Skript es trägt), Nachbesprechung, Besprechung C1M3 (13.18) |
| Spielstände | `w7-kampagne` | `inplay.plt` nach der Nachbesprechung geschrieben, byte-gleich gelesen und wieder geschrieben |
| Besprechungen | `w7-kampagne` | je Kapitel ein Bild der Besprechung mit Karte, Text und Plätzen |
| Videos | `w7-film` | je Film ein Bild während des Films (Debug `movie`) |

Missionsskripte: In dieser Welle kommen die Trainings C1M1B bis C1M1D und das erste Kapitel C1M2 bis C1M7 (vier Skript-Pakete). Die Skripte der Kapitel 2 und 3 und ENDGAME (Klassen 15 bis 29) kommen später; diese Einsätze laufen bis dahin ohne Ziele, was das Kriterium "laden und laufen" nicht berührt.

Einen Missionsfilm gibt es nicht (Entscheidung 13.17): Die Videotabelle `0x58cf04` hat drei Einträge, die Exe nennt keine weitere AVI, `fmv/` der Installation und der CD (`troopers.iso`, nur gelesen) enthalten nur die drei Intro-Filme. Das Kriterium "ein Missionsfilm als Bild" ist darum nicht erfüllbar; belegt werden alle drei Filme. offene Frage.

### Nahtstellen (in diesem Schritt umgesetzt)

- `game::EventQueue`: Ereignisse vor dem ersten `begin_tick` (Ladeschritte, Create des Skripts) bekommen den Tick des ersten Aufrufs und bleiben zwei Ticks (Test). Die Brücke der Skriptmarken läuft weiter direkt nach Create, damit die Klappziele vor dem ersten Tick gesperrt sind.
- `mission::MissionStatus::dialogue_number`, `dialogue_def` (Sprechkopf für das HUD), gesetzt und gelöscht in `MissionController`.
- `gfx::TextureRegistry::create_streaming`, `update_streaming`: Streaming-Textur als gewöhnliche Kennung für Canvas und Renderer (Test mit Attrappe des Backends).
- Filme: Die Wurzel legt ohne `nomovies` das Front End mit Modus 4 an (`game/flow.cpp`, wie das Original); das Front End öffnet `ui::MovieScreen` je Film und danach das Hauptmenü (Art 5 Fall 6, `ui/frontend/front_end.cpp`). `ui::MovieOutput` liefert die Engine über `FrontEndHost::movie_output` (`app::EngineMovieOutput`, Platzhalter: liefert false, der Bildschirm schreibt "Video übersprungen: <Pfad>" und schließt). Tests der Wurzel und des Front Ends nachgeführt.
- `FrontEndHost::last_mission_result` (Vorgabe `nullptr`) und `EngineFrontEndHost::Links::last_mission_result`, `movie_output`.
- Skriptklassen 6 bis 14 in `mission/script_registry` eingetragen (Handler und Datengröße aus `tables_register_all_4ed8e0`), Fabriken in `mission/scripts/scripts.h` mit Platzhaltern (liefern `nullptr`, Logzeile "noch ohne Skript"); der Test der Registrierung prüft ENDGAME statt C1M1D.
- `world::GameCamera::begin_script`, `end_script`, `script_active`, `step_script` deklariert (Umsetzung `w7-hud-ton` in der neuen Datei `world/camera_script.cpp`).
- Kommentar zu `0x93a` in `game/events.h` ("Stop pressed", Befund `w6-missionsskript`).

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `video/movie_player.h` | `MoviePlayer`, `MovieInfo` | `w7-film` |
| `ui/movie_screen.h` | `MovieOutput`, `MovieScreen` (nur Header) | Rümpfe `w7-film` |
| `app/movie_output.h` | `EngineMovieOutput` | `w7-film` |
| `mission/mission_result.h` | `MissionResult`, `SoldierResult`, `make_mission_result` | fertig (inline, Test); erzeugt `w7-ablauf`, ausgewertet `w7-kampagne` |
| `mission/start_positions.h` | `StartPlacement`, `StartKind`, `start_placements`, `find_start_placement`, `resolve_start` | `w7-einsatzstart` |
| `mission/scripts/scripts.h` | Fabriken `make_c1m1b` bis `make_c1m7` | die vier Skript-Pakete |
| `game/events.h`, `mission/script.h`, `gfx/texture_registry.h`, `ui/frontend/front_end.h`, `world/camera.h` (Ergänzungen) | siehe Nahtstellen | fertig bzw. `w7-hud-ton` (Kamera) |

### Entscheidungen 13.17 bis 13.20 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.17: Es gibt genau drei Filme, keinen Missionsfilm; belegt werden alle drei. Die Filme laufen im Front End (Modus 4, Bildschirm 0x32), 13.3 ist aufgehoben. Abnahmeläufe ab dem Hauptmenü bekommen den Originalschalter `nomovies`.
- 13.18: Sieg im Training führt wie das Original in die Trainingsauswahl (`0x5bb1a4` = 1), Sieg in der Kampagne in die Nachbesprechung mit Fortschreiben des Zugs und dann zum nächsten Level. Beleg im Lauf: C1M1A, Trainingsauswahl, C1M1B; für die Kampagne C1M2, wenn das Skript den Sieg trägt, sonst nur ein Test über `MissionResult` (Abbruch und Niederlage führen ins Hauptmenü, nicht in die Nachbesprechung). Befund: Die Engine setzte `0x5bb1a4` nie; daher die Nachbesprechung mit 12/12 nach dem Training.
- 13.19: `--sweep [N]`: alle 25 Einsätze in einem Prozess, je N Ticks ab dem ersten Tick des Einsatzes (Vorgabe 300), Ende per Neustart auf den nächsten Level, Logzeilen "Durchlauf: Start i/25 NAME" und je Einsatz das Ergebnis mit Zählung von Schaden und Toten; kein Absturzschutz im Prozess.
- 13.20: Ohne Landung des Skripts setzt die Integration das Strike-Team nach `mission/start_positions` sofort ab.

### Weitere Festlegungen

- Kein Paket ändert `mission/controller.*`, `mission/script_registry.*`, `mission/script.h` und `app/mission_systems.*`; Wünsche der Skript-Pakete an die Steuerung gehen über eigene `ScriptSignal`-Marken mit Präfix des Levels, die die Integration in `bridge_signals` umsetzt.
- Debug-Befehle je Paket mit festen Namen: `movie` (`w7-film`), `start` (`w7-einsatzstart`), `sweep`, `result` (`w7-ablauf`), `campaign` und Erweiterung von `frontend` (`w7-kampagne`), `unitdraw` erweitert (`w7-strukturen`), `hud`, `sounds` erweitert und neu `camera` (`w7-hud-ton`); die Skripte melden ihren Zustand über `MissionScript::debug_state` im vorhandenen `objectives`.
- Bauen: Jedes Paket baut nur `restta_tests` und seine Werkzeuge (`restta_unitshot`, `restta_hudshot`); `restta` braucht die Dateien aller Pakete und läuft erst bei der Integration.

### Prüfung (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, die 15 Engine-Ziele: 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1082 ok, 0 Fehler, 135 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1217 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 7, Ereignisse vor dem ersten Tick, Streaming-Textur; nachgeführt: Wurzel mit Modus 4, Front End mit Filmbildschirm, Registrierung der Skripte). `tools/check_xp.py` für alle 15 Exes: XP ok.
- Meilenstein 6 unverändert (Kopie von `tools/restta-scripts/c1m1a-sieg.txt` mit Bildnamen `welle7-vorbereitung-*.png`, `--mission C1M1A --seed 1`, `--data D:/Games/stta/restta`, `--settings <Temp>`): Exit 0, "Klappziele Typ 44/42 bei Nähe gesperrt: 6", "Worker bug killed ID=15" bei 163,1 s, "C1M1A: Mission completed" bei 186,2 s wie nach Welle 6; die Ereignisse aus Create, die jetzt auch die übrigen Leser sehen, ändern den Ablauf nicht.
- Meilenstein 5 (Kopie von `tools/restta-scripts/c1m1a.txt`, Bilder `welle7-vorbereitung-m5-*.png`): Exit 0; die drei Filme laufen jetzt über den Filmbildschirm des Front Ends und werden dort übersprungen (drei Zeilen "Video übersprungen" in 0,15 s), danach Hauptmenü, Training bis C1M1A; Zählungen wie nach Welle 6 (Start 3 Kacheln, 8192 Dreiecke, 9 Kartenobjekte; nach `KpPlus` 10240 Dreiecke, 13 Kartenobjekte).
- Meilenstein 4: `--frames 400 --click 389,445,150`: "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 219351 Frames geliefert", Exit 0.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich).
- Trockenbau aller zehn `RESTTA_ONLY`-Ausdrücke aus `work/welle7.json` (je eigener Ordner `build/probe-<paket>`, danach gelöscht) mit vorübergehenden Linkproben für die neuen Testdateien (Film: AVI, Indeo 5, Streaming-Textur, Mischer, Filmbildschirm; Startplätze und Skripte: Missionsdateien, Wegnetz, Karte; Ablauf: `MissionRuntime`, `MissionResult`; Kampagne: Spielstand, `next_level`; Kamera: `World`), Proben danach gelöscht: 10 von 10 ohne Warnung, `restta_tests` ohne und mit Daten grün, XP ok. Zwei Ausdrücke dabei korrigiert: `w7-einsatzstart` braucht `world/camera.cpp` (die Tests von `mission/units` legen `GameCamera` an), darum setzt `w7-hud-ton` die Skriptfahrten in der neuen Datei `world/camera_script.cpp` um; `w7-strukturen` braucht `render/gl_terrain.cpp` für `restta_unitshot`. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Pakets (auch künftige Dateien unter `ui/frontend/` und `ui/ingame/`), jeder trifft die eigenen.
- Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt, 30.11. und 2.12.).

## Welle 7 (3.12.)

Zehn Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle zehn fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Verbunden sind sie in `app/mission_systems.cpp` (Startplätze, Bug-Daten, Kamerafahrten, Sprechkopf, Leiste, Ton, Licht der Karte, Wanzenlöcher, Pflichtausrüstung), `app/mission_scene.cpp` (Skriptfahrt statt Folgen) und den schon von `w7-ablauf` verdrahteten Stellen in `app/engine.cpp` (`--sweep`, Ergebnis, Trainingsweg). Im echten Lauf belegt: alle 25 Einsätze je 300 Ticks (`--sweep`), Sieg in C1M1A führt über die Trainingsauswahl nach C1M1B, Speichern und Laden über 0x25 mit `.plt`, Besprechungen mit Karte, Text und Zugplätzen, alle drei Filme über den eigenen Indeo-5-Dekoder. Nicht belegt: ein Missionsfilm (gibt es im Spiel nicht, Entscheidung 13.17) und ein Sieg in einem Kampagneneinsatz (C1M2 bis C1M7 brauchen Sequenzen, Rückholzone und Spezialbefehle, siehe Offen); den Weg Sieg, Nachbesprechung, nächster Level belegt nur der Test über `MissionResult` (13.18). **Meilenstein 7 ist damit nicht erreicht, bestätigt bleibt Meilenstein 6:** Das Kriterium verlangt einen Missionsfilm als Bild; nach Kriterium fehlt nur er, sobald der Auftraggeber 13.17 bestätigt, dazu fehlt im Lauf ein Kampagnensieg ("Kampagne spielbar").

| Paket | Ergebnis |
|---|---|
| `w7-film` | `video::MoviePlayer` (AVI, Indeo 5, PCM und MS ADPCM, Takt nach `strh`), `EngineMovieOutput` (Streaming-Textur, Tonstrom auf `Bus::Video`), Filmbildschirm 0x32 mit Abbruch nur über Escape und Leertaste (0x52d1a0), Debug `movie`; alle drei Filme bitgleich zum direkten Dekoderlauf |
| `w7-einsatzstart` | Startplatz-Tabelle aller 25 Level mit Beleg (`launch_v`, SSDropShipLeave 0xf4, Punkte aus `.sse`), `land_at_start`, Kürzen der Formation auf das Wegnetz, Bug-Daten der Platzierung, Debug `start` |
| `w7-ablauf` | `--sweep [N]` (13.19), `MissionResult` an das Front End, Trainingsweg über 0x5bb1a4 (13.18), Ende von außen, Debug `sweep`, `result` |
| `w7-kampagne` | `game/campaign` (Punkte 0x4b18f0, Nachschub, Beförderung, nächster Level), Nachbesprechung mit Ergebnis, `inplay.plt` schreiben, Besprechungen aller 25 Level, Laden und Speichern 0x25, Debug `campaign`, `frontend` erweitert |
| `w7-skripte-training` | Skripte C1M1B, C1M1C, C1M1D (Klassen 6 bis 8) mit Tests bis Sieg und Niederlage |
| `w7-skripte-c1m2` | Skripte C1M2, C1M3 (Klassen 9, 10) |
| `w7-skripte-c1m4` | Skripte C1M4, C1M5 (Klassen 11, 12) |
| `w7-skripte-c1m6` | Skripte C1M6, C1M7 (Klassen 13, 14) |
| `w7-strukturen` | Modelle aller Einheitentypen der 25 Einsätze (Klappziele 0xf7, Käfig, Wanzenlöcher, Twin-Geschütze), Licht der Karte an den Einheiten, Debug `unitdraw` erweitert |
| `w7-hud-ton` | Skriptfahrten der Kamera (`world/camera_script.cpp`, nlerp wie 0x4f1c20), Sprechkopf mit Gesicht und Beschriftung, Gesicht und Rang je Platz der Leiste, Kinobalken, Effekte zu Schuss und Tod (Smart Rifle, Leichtgewehr, zwölf Bug-Klassen, Rufe der Soldaten), Debug `camera`, `hud` und `sounds` erweitert |

### Prüfung der Integration (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release), alle 15 Engine-Ziele: 0 Warnungen (`/W4`), 0 Fehler in `engine/`.
- `restta_tests` ohne `RESTTA_DATA`: 1208 ok, 0 Fehler, 176 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1384 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes: XP ok.
- Durchlauf (`tools/restta-scripts/durchlauf.txt`, `--sweep --seed 1`): Exit 0, 25 Zeilen "Durchlauf: NAME fertig, 300 Ticks, ...", "Durchlauf: 25 von 25 Einsätzen gelaufen", kein Einsatz vor 300 Ticks vom Skript beendet, 0 Fehlerzeilen. Strike-Team im Wegnetz (lebende Einheiten am Ende): Training 1 von 1 (Zug aus `training.plt` mit Johnny), Kampagne 12 von 12 (C3M4 1 von 1, die übrigen elf gefallen), ENDGAME 0 von 12 (Wegnetz ohne Regionen, 13.21 b). Schaden und Tote aus den Ereignissen: C1M2 27 Schaden, 3 Tote; C3M1 5 und 1; C3M4 27 und 12 (elf Soldaten des Strike-Teams fallen in 10 s, Debug `sweep` bei Tick 211: Schadenssumme 733,2 aus 26 Ereignissen); C3M5 4 und 0. Damit ist der Angriff der Bugs im Lauf belegt. Vor der Integration lief derselbe Durchlauf ebenfalls durch, aber mit "im Wegnetz ?" (Abfrage nicht verbunden), dem Strike-Team bei (0, 0) in allen Einsätzen ohne Landung im Skript und C1M1C nach 1 Tick verloren (Pflichtausrüstung).
- Trainingsweg (`tools/restta-scripts/training-weg.txt`, `nomovies --seed 1`): Exit 0. Hauptmenü, Training, TR_1, Besprechung C1M1A, Sieg nach der Klickfolge von Welle 6 ("C1M1A: Mission completed" bei 189,7 s), "Ergebnis des Einsatzes: C1M1A gewonnen, 1 Soldaten (0 tot), 1 Feinde tot", zurück in die Trainingsauswahl, TR_3 ("Weapons Proficiency"), Besprechung C1M1B mit 12/12, "Einsatz C1M1B: Zug NoName aus platoons/training.plt (12 Soldaten)", "Strike-Team abgesetzt: 12 Einheiten bei (103.9, 288.3, 7.7)" über `launch_v` des Skripts im ersten Tick (Debug `start`: "abgesetzt: skript launch_v").
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt` mit Bildnamen `welle7-m6-*`, `--mission C1M1A --seed 1`): Exit 0, "C1M1A: Mission completed" bei 185,9 s, SUCCESS. Neu im Ablauf: zwei Kamerafahrten des Skripts (10 s und 4 s, "Camera Control End (2)" und "(3)"), Eingabe gesperrt bis zum Ende von SS1 ("Kamerafahrt des Skripts beendet, Eingabe frei" bei 19,1 s); die Klickfolge brauchte keine Änderung.
- Spielstände (`tools/restta-scripts/kampagne.txt`, `nomovies --seed 1`): Exit 0. Weiterspielen mit `inplay.plt` der Installation (C1M2, 19 Soldaten), Besprechung C1M2, Speichern auf Platz 1 unter "welle 7" ("Spielstand platoons/sg1.plt geschrieben ... 4728 Byte" neben `--settings`), Hauptmenü, Laden von Platz 1 (`LS_LOAD_OK` schreibt `inplay.plt`, 4728 Byte), C1M2 startet mit "Zug welle 7 aus platoons/inplay.plt" und 12 von 12 im Wegnetz. `sg1.plt` und das daraus geladene und neu geschriebene `inplay.plt` sind bis auf die Zeile "Auto-Generated on <Zeit>" (Zeitpunkt des Schreibens) und die Prüfsumme am Ende gleich (`cmp`: 2 Bytes verschieden, beide in diesen Feldern). Byte-gleiches Lesen und Schreiben aller `platoons/*.plt` der Installation belegt der Datentest von `w7-kampagne`.
- Filme (`tools/restta-scripts/filme.txt`, ohne `nomovies`): Exit 0. "Film gestartet: FMV/Hasbro Logo.avi (640x480, 223 Bilder, 30.00 B/s, Ton 22050 Hz)", "Film zu Ende ... 223 Bilder, 7.43 s"; Bluetongue 379 Bilder, 12,67 s; "Starship Troopers.avi (640x256, 1973 Bilder, 25.00 B/s, Ton 44100 Hz)", per Escape "Film abgebrochen ... bei Bild 703"; danach das Hauptmenü. Debug `movie` je Film mit `fehler: 0` und laufenden Tonframes.
- Meilenstein 5 (Kopie von `c1m1a.txt`, Bilder `welle7-m5-*`, `nomovies`): Exit 0. Das Skript wartet seit dieser Welle auf das Ende der Kamerafahrt; danach Gieren 3,142 auf 1,942 per `drag` und Abstand 32,5 auf 15,0 per `key KpPlus`, 24576 bzw. 10240 Dreiecke.
- Meilenstein 4 (`nomovies --frames 400 --click 389,445,150`): "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 223451 Frames geliefert", Exit 0. Im Einsatz: "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Spielordner `D:/Games/stta/restta` nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich; `restta.exe` ersetzt, `restta.log` je Lauf neu), `platoons/inplay.plt` und `training.plt` unverändert (sha256). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle7-film-hasbro.png` | Hasbro-Film bei Bild 91: dunkle, golden und violett beleuchtete Metallformen, Vollbild 640x480 | |
| `welle7-film-bluetongue.png` | Bluetongue bei Bild 168: Schriftzug "bluetongue" mit fliegendem Bug vor hellem Himmel, 640x344 mittig mit schwarzen Rändern oben und unten | |
| `welle7-film-intro-a.png` | Vorspann bei Bild 234: Landekapsel an Seilen über einer roten Wüste, 640x256 mittig | |
| `welle7-film-intro-b.png` | Vorspann bei Bild 703: grünes Streifenrauschen über die ganze Bildfläche | ist Inhalt des Films: libavcodec zeigt bei 28,12 s dasselbe Bild (Abgleich mit ffmpeg 7.1.1, nur als Vergleich gelesen) |
| `welle7-film-hauptmenue.png` | Hauptmenü nach dem Abbruch des Vorspanns | |
| `welle7-weg-*.png` | Menüweg, C1M1A mit Kamerafahrt (Kinobalken), Sprechkopf mit Gesicht von Major Reid und Beschriftung, Sieg, Trainingsauswahl, Übersicht und Besprechung C1M1B (Text "Weapons Proficiency", Karte der Halle, Strike Team 12/12 mit Gesichtern), C1M1B nach der Landung: zwölf Soldaten in Launch_V auf dem Hallenboden, Leiste mit zwölf Gesichtern und Rangsymbolen, Sprechkopf | Klappziele in C1M1B sind im Startbild nicht im Ausschnitt |
| `welle7-m6-*.png` | Meilenstein 6 wie in Welle 6; Klappziele jetzt als Pfosten auf dem Boden sichtbar, Einheiten mit dem Licht der Karte (flacher als vorher) | |
| `welle7-m5-*.png` | Karte C1M1A nach dem Menüweg: Start während der Kamerafahrt (Halle von oben, Kinobalken), nach der Fahrt (Soldat auf dem Gras), gedreht, 15 m | |
| `welle7-kampagne-uebersicht.png`, `-c1m2-besprechung.png` | Übersicht mit dem Text des Lagebilds und Besprechung C1M2: Text links, Karte "Mission Sector" mit sechs Symbolen rechts oben, Strike Team 12/12 mit Gesichtern | |
| `welle7-kampagne-speichern.png`, `-laden.png` | 0x25 mit dem Eintrag "welle 7" auf Platz 1 | |
| `welle7-kampagne-c1m2-start.png` | C1M2 bei Dämmerung: zwölf Soldaten auf dunklem Boden vor einem Hang, Leiste mit zwölf Gesichtern | keine Zielzeile im Bild |
| `welle7-durchlauf-c1m1c.png`, `-c1m3.png`, `-c2m1.png`, `-c3m4.png`, `-endgame.png` | Bilder während des Durchlaufs; C1M1C: Johnny vor der Hallenwand (Waffen laut Log Fanggewehr und Rakete), Zielzeile, Kinobalken der Kamerafahrt; C3M4: elf gefallene Soldaten in der Formation, einer steht | Ursache der Toten in C3M4 nicht untersucht (kein Bug im Ausschnitt) |

Logs im Scratchpad der Integration, Kopien unter `~/.claude/screenshots/re-stta/3251/welle7-*-restta.log` (Durchlauf, Trainingsweg, Meilenstein 6, Spielstände, Filme, Meilenstein 5 und 4).

### Behobene Brüche

- Kein Paket hat die Systeme der Welle 7 im Einsatz verbunden (Absicht, 14 Verbindungen 1 bis 3). In `MissionSystems` neu: Abfrage "im Wegnetz" für den Durchlauf (`set_nav_query`), Absetzen nach der Tabelle nach Create bzw. nach dem ersten Tick, wenn ein landendes Skript (C1M1B, C1M7) kein `launch_v` geschickt hat, Debug `start`, Landung des Skripts mit Kürzen auf das Wegnetz und Blick aus der Tabelle, Marke der Landung an die Skripte (`dropship_landed`, `c1m4_`/`c1m5_dropship_landed`, `c1m6_msg` 0x915), Bug-Daten der Platzierung an die Bug-KI, Zustand der Wanzenlöcher und Licht der Karte an den Zeichner, Sprechkopf und Leiste an das HUD, Zufall und Gesichter an `MissionAudio`, Ladegruppen C1M1B, C1M1C, C1M2 bis C1M5.
- Blick der Landung: Das float-Feld von `launch_v` taugt nicht (C1M1A schickt 0 ohne Richtung, C1M1B atan2 von (1, 0, 0), ebenfalls 0). Die Brücke nimmt den Blick aus der Startplatz-Tabelle (C1M1A (0, 1, 0), C1M1B (1, 0, 0)).
- Zugplätze: `mission/units.cpp` setzt `Unit::platoon_slot` auf 36 bis 56 (Platz in der `.plt`), `game/units/unit.h` und die Skripte C1M1C, C1M1D, C1M6, C1M7 zählen 0 bis 20. C1M1C fand darum nie ein Fanggewehr, C1M1D nie seine Trupps. Neu `mission::strike_team_place` in `mission/script.h`, die vier Skripte rechnen damit.
- C1M1C endete im ersten Tick (Pflichtausrüstung fehlt, Bericht `w7-skripte-training`): Pflichtausrüstung aus `interface.txt` beim Einsatzstart (Entscheidung 13.23). Danach läuft C1M1C im Durchlauf 300 Ticks.
- Kamerafahrten: Die Szene ruft während einer Fahrt `GameCamera::step_script` statt `follow` und meldet das Ende als `ScriptSignal "camera"`; `CameraControl::set_pose` (additiv) setzt die Pose ohne Sprung, damit die Fahrt Zwischenbilder hat.
- Kinobalken: Die Box `White32` aus `hud.b2d` deckt nicht, im Lauf blieben von den Balken nur die Ränder (in `restta_hudshot` auf schwarzem Grund unsichtbar). Jetzt volle Farbflächen; Test nachgeführt.
- Test der Steuerung erwartete C1M1D ohne Skript; jetzt ENDGAME.

### Ergänzungen der Integration (additiv)

- `mission/script.h`: `strike_team_place`. `input/camera_control.h`: `set_pose`. `app/mission_scene.h`: Merker der Skriptfahrt.
- Abnahmeskripte `tools/restta-scripts/durchlauf.txt`, `training-weg.txt`, `kampagne.txt`, `filme.txt`; `c1m1a.txt` wartet auf das Ende der Kamerafahrt.

### Offen nach Welle 7

- Kampagne im Lauf nicht gewinnbar: C1M2 bis C1M7 brauchen einen Abspieler der Skriptsequenzen (`.sse`, Ende als `sequence_end`/`sse_end`/`c1m6_msg` 0xc13), die Rückholzone von MISSCONT (Zone, Boot, Zurückholen), den HUD-Spezialbefehl "call retrieval" (0x928) und den Truck-Knopf, das Fanggerät (0x91f) und die Sonderbefehle an Einheiten (`*_unit_msg`). Die Marken der Skripte stehen in den Berichten (`work/welle7.json` und unten im Vorschlag); die Brücke kennt sie noch nicht und schreibt sie nur ins Debug-Log.
- Kein Missionsfilm (13.17, offene Frage). Ohne Bestätigung ist das Kriterium "ein Missionsfilm als `--shot`" nicht erfüllbar.
- Besprechungen der Kapitel 2 und 3 nur im Datentest (`w7-kampagne`, 24 Karten und 24 Texte), im Lauf nur Training und C1M2, weil kein Spielstand der Installation dort steht und kein Sieg dorthin führt.
- Nachbesprechung, Beförderung und Fortschreiben des Zugs nur im Test (kein Kampagnensieg im Lauf); Zählanimation, Medaillen, Aufrüstungsseite, Xenograph fehlen.
- HUD-Marke `c1m1d_hud` (Formation, gespeicherte Gruppe) sendet niemand: C1M1D ist ab Übung 3 nicht zu gewinnen. C1M1B: falsche Waffe vergleicht Waffentyp statt Geschosstyp (`w6-waffen`), Schaden gilt auch bei falscher Waffe.
- Eingabesperre: Ein Skript mit `camera_move` ohne `camera_release` sperrt die Eingabe bis zum Ende des Einsatzes (C1M7 hält die Kamera bis zur Freigabe; geprüft nur C1M1A im Lauf).
- Tote in C3M4 (elf Soldaten in 10 s ab der Landung, 26 Schadensereignisse mit zusammen 733,2): Ursache nicht untersucht; im Bild steht kein Bug neben dem Team, sechs Plasma-Bugs (300 Gesundheit) liegen auf der Karte verteilt. Zu prüfen: Reichweite und Schaden der Plasma-Geschosse oder ein Fehler der Schadensrechnung.
- `app/engine.h`: `debug_` steht nach `movies_` (Wunsch `w7-film`), nicht umgestellt, weil die Reihenfolge den Abbau der Logsenke trägt; die Abmeldung von `movie` ist abgesichert.
- Wünsche der Pakete an gemeinsame Header (nicht umgesetzt): Mischer ohne Master auf `Bus::Video`, Name einer Streaming-Textur bei `unload` frei, `ScriptHost` mit Kameralage, Effekt stoppen, Zieltext mit Zahl und Ergebnistext, `SpawnRequest` mit Gesicht, Rang und Waffe, eigene `EventKind` für Rückholung und Sequenzende, `LevelEntry` mit Lichtversatz, Unit-Zustand "verwundet", Blick der Merkmal-Einheiten aus der Kartenmatrix, `FrontEndHost::recruit_name`, `SoldierResult` mit Wanzenlöchern, Gefangenen und Erfahrung.
- Befunde der Pakete für architektur.md 16 (u. a. 0x473b10 ist das Klappziel, Blick C1M1A (0, 1, 0), 0x5bb1a4 ist der Trainingszug, Nachschub widerspricht K 3.6, Absender von 0x917, 0x918, 0x919, 0x91f, 0x928) stehen in den Berichten und sind noch nicht eingetragen.
- Offene Fragen: Entscheidungen 13.17 bis 13.25 (13.22 bis 13.25 neu aus dieser Welle).

## Vorschlag Welle 8: Meilenstein 7 "Kampagne spielbar" schließen

Ziel: ein Kampagneneinsatz im echten Lauf gewonnen (zuerst C1M2), danach Nachbesprechung, Fortschreiben des Zugs in `inplay.plt` und Besprechung C1M3 im Lauf; C1M3 bis C1M7 gewinnbar; Besprechungen der Kapitel 2 und 3 im Lauf erreichbar; dazu die Entscheidung zu 13.17 (Missionsfilm).

Architektur-Schritt vor Welle 8 (kein Paket):

- Eine gemeinsame Marken-Schnittstelle für Sequenzen und Rückholung statt Präfixen je Level: `EventKind` `SequenceStarted`/`SequenceEnded`, `RetrievalCalled`, `UnitRetrieved`, `DropshipLanded`, `Captured` in `game/events.h`; die Skripte von Welle 7 auf diese Arten umstellen (eine Brücke in `app/mission_systems.cpp` bis dahin).
- Header einfrieren: `world/sse_file.h` (Leser der `export/sse/*.SSE`: Schlüssel, Befehle `N<i>C0`, Länge, Einträge TrooperNN, Kamera), `mission/sequence_player.h` (Abspielen je Tick, Befehle als Ereignisse, gebundene Einheiten), `mission/retrieval.h` (Zonentabelle 0x5b8620, Zustandsmaschine `table_entries_update_4f2ea0`, Boot), HUD-Spezialbefehle in `ui/ingame/hud.h`.
- `Unit::platoon_slot` auf eine Regel festlegen (0 bis 20 wie `unit.h` oder 36 bis 56) und alle Nutzer nachziehen; `ScriptHost` um Kameralage und Ergebnistext ergänzen; Befunde der Welle 7 in architektur.md 16; Entscheidungen 13.17 bis 13.25 klären.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w8-sequenzen` | Leser und Abspieler der Skriptsequenzen (Takt vermutet 4800 je s, am Original prüfen), Befehle und Ende als Ereignisse, Kamera der Sequenz über `GameCamera::begin_script` | `world/sse_file.*`, `mission/sequence_player.*`, Tests | alle `.sse` der 25 Einsätze gelesen; C1M2 "DropShip" endet nach seiner Länge |
| `w8-rueckholung` | Rückholzone und Boot (MISSCONT 0x4f2ea0, 0x4f2b10, 0x4f3470), Zurückholen des Strike-Teams, Zähler je Zone | `mission/retrieval.*`, Tests | C1M2 im Test mit echter Zone bis Won |
| `w8-hud-spezial` | Spezialbefehle des HUD (call retrieval 0x928, Truck-Knopf C1M4, Ext COM3 0x92b), Formations- und Gruppenmarke für C1M1D | `ui/ingame/*`, Tests | Knopf "call retrieval" per `click` im Lauf |
| `w8-fang` | Fanggerät (Klasse 0xba, `entry_ba_message_50de30`), Bergen des Bugs, Treffer nur mit passendem Geschosstyp (C1M1B) | `game/weapons*`, Tests | C1M1C und C1M6 Fang im Test |
| `w8-skripte-c2` | Missionsskripte C2M1 bis C2M7 (Klassen 15 bis 21) | `mission/scripts/c2m*`, Tests | jedes Skript bis Sieg im Test |
| `w8-skripte-c3` | Missionsskripte C3M1 bis C3M7 und ENDGAME (Klassen 22 bis 29) | `mission/scripts/c3m*`, `endgame*`, Tests | wie oben |
| `w8-nachbesprechung` | Zählanimation, Medaillen, Aufrüstungsseite 0x51fdd0, Xenograph, Ausrüstungsbildschirm mit Pflichtausrüstung (ersetzt 13.23) | `ui/frontend/*`, Tests | Bild der Nachbesprechung nach dem Sieg in C1M2 |

Unabhängig baubar: jedes Paket hängt nur an den neuen Headern und an Welle 2 bis 7. Die Integration von Welle 8 spielt C1M2 per Skript bis zum Sieg, zeigt Nachbesprechung, `inplay.plt` mit C1M3 und die Besprechung C1M3, wiederholt den Durchlauf und die Läufe für Meilenstein 4 bis 6 und prüft auf dem XP-Testrechner, sobald es wieder läuft.
