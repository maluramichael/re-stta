# Eigene STTA-Engine (Branch `engine`, #3251): Welle 9

Teil von [docs/engine.md](../engine.md).

## Vorbereitung Welle 9 (6.12.)

Architektur-Schritt vor 17 parallelen Paketen. Ziel der Schleife (06.12.): Kampagne C1 von vorn durchspielbar. Abnahme in zwei Stufen:

- Meilenstein 7 (unverändert): alle 25 Einsätze laden und laufen je mindestens 300 Ticks (`--sweep`), Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite, `.plt` byte-gleich, Besprechungen mit Karte, Text und Zugplätzen, und im echten Lauf ist mindestens ein Kampagneneinsatz (nicht Training) per `--script` ohne Cheats gewonnen (Logmarke und `shot`). Offen ist nur dieser Sieg.
- Stufe 8 "C1 durchspielbar" (nicht Meilenstein 8 der Tabelle oben): vom Hauptmenü eine neue Kampagne, C1M2 bis C1M7 in Spielreihenfolge per `--script` ohne Cheats gewonnen, je Einsatz Logmarke, Bild und Übergang in die nächste Besprechung, zwischendurch ein Spielstand gespeichert und geladen, nichts sichtbar Kaputtes (fehlende Einheiten, Schiffe, Texte, HUD); jede Auffälligkeit wird genannt.

Dazu kommen der Speed-Modus (06.12., Abschnitt unten) und die Angleichung ans Playbook (Karte 3335: Anzeige, Hintergrundmodus, gemeinsamer Code und Prüfwerkzeuge, Fortschritt und Galerie, `docs/architecture.md`, Launcher, Prüfung der Entscheidungen 13.9 bis 13.40). Aufträge mit vollständigem Text: `work/welle9.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14, Entscheidungen 13.41 bis 13.50 (entschieden, Delegation 06.12.2026), Befunde aus Welle 8 in 16.

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `app/command_line.h` | Schalter `--mode`, `--res`, `--integer`, `--borders`, `--mousecapture`, `--speed`, `--headless`, `--shot-tick`, `--dev`, `--record`, `--replay`, `--platoon`; `switch_table()` (alle Schalter für den Launcher) | fertig (gelesen, Test `tests/app/test_switches.cpp`) |
| `config/setting_keys.h` | alle Schlüssel von `restta.ini` mit Art, Vorgabe, Reiter, Beschriftung | fertig (Test `tests/config/test_setting_keys.cpp`) |
| `config/settings.h` | `ScreenMode`, `BorderStyle`, neue Felder von `DisplaySettings` | Felder fertig, Lesen und Schreiben `w9-anzeige` |
| `app/loop.h` | `LoopConfig::speed`, `headless`, `draw_wanted`, `after_tick`, `MainLoop::set_speed` | `w9-zeitraffer` (Platzhalter: Echtzeit) |
| `app/debug_console.h` | `after_tick`, `wants_draw` | `w9-zeitraffer` (Platzhalter) |
| `app/display_control.h` | Fenstermodus, Alt+Enter, Mausfang, reine Entscheidungen | `w9-anzeige` (Platzhalter ohne Wirkung) |
| `app/replay.h` | Aufzeichnung und Wiederholung der Eingabe | `w9-schnappschuss` (Platzhalter) |
| `app/background.h` | `RESTTA_BACKGROUND` über `re::background_mode` | fertig; Wirkung `w9-anzeige` |
| `mission/autopilot.h` | Spielerbefehle aus Skripten, Entwicklerbefehle mit `--dev` | `w9-autopilot` (Platzhalter) |
| `mission/sim_hash.h` | Prüfsumme des Zustands, Debug `simhash` | `w9-zeitraffer` (Platzhalter liefert 0; Befehl in `app/mission_systems.cpp` fertig) |
| `mission/script_registry.h`, `mission/scripts/scripts.h` | Klassen 15 bis 28 mit Handleradressen, Fabriken `make_c2m1` bis `make_c3m7` | `w9-skripte-c2`, `w9-skripte-c3` (Platzhalter liefern nullptr) |
| `game/units/unit.h` | `last_attacker`, `last_hit_tick`, `active_weapon`, `WeaponState::max_ammo` | `w9-gefecht` (setzen), HUD liest |
| `input/input_frame.h` | `InputFrameData`, `data()`, `from_data()` | fertig |
| `platform/platform.h` | `WindowConfig::visible` (fertig), `WindowMode`, `set_window_mode`, `window_mode`, `set_mouse_clip`, `EventType::DisplayToggle`, `set_env` (fertig) | `w9-anzeige` |

Schon verbunden in `app/engine.cpp`: `RESTTA_BACKGROUND` beim Start, kopflos ohne sichtbares Fenster und ohne Ton, nie Vollbild im Hintergrundmodus, `LoopConfig` aus den Speed-Schaltern (im Speed-Modus ohne vsync), Bild nach Tick (`--shot-tick` schreibt `restta_shot_t<TICK>.png` neben die Exe), `DisplayControl` je Ereignis und Bild, `ReplayControl` im Startschritt CommandLine und in Phase Input, fester Trupp `--platoon` beim Laden des Zugs, Autopilot in `MissionSystems` (Entwicklerbefehle nur mit `--dev`, Logzeile "Entwicklerbefehle an (--dev): kein Abnahmelauf"). `common/` (Playbook-Stand `3202c70`) liegt im Repo, `tools/sync-common.ps1 -Check` passt, `restta_core` hat `common/include` im Suchpfad. Der Launcher bekommt ein CMake-Ziel `restta-launcher` aus `engine/launcher/*.cpp` und `*.rc` (nur Windows), sobald Dateien da sind.

### Probelauf (vor dem Einfrieren)

`restta --data D:/Games/stta/restta --headless --nosound --mission C1M2 --seed 1 --ticks 200 --shot-tick 150 --settings <Temp>/restta.ini`: Exit 0, kein sichtbares Fenster, `restta_shot_t150.png` (2560x1440, logische Fläche aus den Registry-Werten der ersten `restta.ini`) mit dem Strike-Team in Keilform und der Leiste mit zwölf Gesichtern (`~/.claude/screenshots/re-stta/3251/welle9-vorbereitung-c1m2-kopflos-tick150.png`, Log daneben). Auffällig: Die Leiste des HUD ist bei 2560x1440 in Originalgröße winzig unten rechts (die Oberfläche skaliert im Einsatz nicht mit, Handbuch 4: Oberfläche virtuell, an den Rand verankert; offen für eine spätere Welle). Der Leser der Wanzenlöcher meldet für C1M2 die Vorlage `bh_sample.txt` mit unbekannten Schlüsseln (Befund in architektur.md 16, `w9-c1m2`).

### Prüfung (Build-Rechner, 6.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release, alle Ziele): 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1276 ok, 0 Fehler, 199 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1475 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 9, Startschalter, Schlüsseltabelle). `tools/check_xp.py`: XP ok für alle 17 Engine-Exes und `stta.exe` (nicht XP-tauglich wie bisher nur die Prüfprogramme des Nachbaus `re_tests.exe` und `d3d_configure_probe.exe`). `tools/check-names.ps1`: 692 Typen eindeutig. `tools/sync-common.ps1 -Check`: passt.
- `restta --frames 60 --background --nosound`: Exit 0, keine Fehlerzeile. Kopfloser Lauf siehe Probelauf.
- Trockenbau aller 16 `RESTTA_ONLY`-Ausdrücke aus `work/welle9.json` (je `build/probe-<paket>`, danach gelöscht): 16 von 16 ohne Warnung, `restta_tests` ohne und mit Daten grün. Dabei ergänzt: `w9-c1m2` baut `ai/bug_ai.cpp` mit (`mission/bugholes` linkt die Bug-KI; Datei gehört `w9-gefecht`, ausdrückliche Ausnahme wie `config/settings.cpp` für `w9-launcher`). Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft außer diesen beiden Ausnahmen eine Datei eines anderen Pakets (auch typische künftige Dateien), jeder trifft eigene Dateien.

## Welle 9 (7.12.)

17 Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), integriert von einem Agenten. Die Integration hat die Verbindungen 1 bis 4 aus architektur.md 14 hergestellt, die Abnahme 5 gefahren und vor allem das Gefecht so weit gebracht, dass die Kampagne C1 bis C1M6 im echten Lauf gewonnen wird. **Meilenstein 7 ist erreicht** (C1M2 per `--script` ohne Cheats gewonnen, Logmarke und `shot`, Nachbesprechung, `inplay.plt` mit C1M3, Besprechung C1M3; Durchlauf aller 25 Einsätze; Spielstände; Besprechungen). **Stufe 8 "C1 durchspielbar" ist bis C1M6 belegt, C1M7 ist offen**: vom Hauptmenü eine neue Kampagne, C1M2, C1M3, C1M4, C1M5 und C1M6 nacheinander gewonnen, Speichern auf Platz 1 nach C1M3 und Laden, Besprechung C1M7 und Start von C1M7; in C1M7 bleibt das Team bei den Spuckern vor Sigma 5 hängen (Abschnitt Offen).

| Paket | Ergebnis |
|---|---|
| `w9-trennen` | Trennen der Einheiten wie `repel_accumulate_49cb30` mit Veto 0x2f, Anlehnen an besetzte Ziele, Rückweg nach Verdrängung, Formationsplätze auf Ringen (13.59) |
| `w9-gefecht` | Schadensmeldung 0x219 an Soldaten (keine Vergeltung, wie das Original), Zielhaltezeit 0,4 s, Sonderwaffen nur auf Befehl, Waffenwechsel bei leerer Waffe, Anhalten zum Kämpfen (`halted`), Raketenwerfer mit Mindestabstand, Bug-KI mit Alarm und Gruppenereignis 0x12, Klauentakt des Kriegers (13.55) |
| `w9-c1m2` | C1M2 mit Autopilot gewinnbar, Wecken der Verwundeten in C1M3, Marke `kSignalBugholeMode` (0x353), Zonenalarm 40 s (13.57) |
| `w9-c1m4` | Transporter von C1M4 aus `c1m4_init.sse`, sichtbar abgestellt; Darsteller von C1M5 verborgen und per Marke gebunden (13.60) |
| `w9-c1m6` | Knotenauslöser in C1M6/C1M7 nur von Soldaten, Türen und Owen bis zum Sieg, Kostenklasse der Grube (13.61) |
| `w9-sequenzen` | Klassentabelle mit 61 Einträgen (alle 135 `.sse`), Binden über Marken, Türen und Owen in C1M6, Kamerafolge im Test (13.51) |
| `w9-skripte-c2`, `w9-skripte-c3` | Skripte C2M1 bis C3M7 (Klassen 15 bis 28), Sieg und Niederlage im Test; ENDGAME ist Klasse 0x1d über `tables_register_all_51aa30` (13.62, 13.63) |
| `w9-kampagne` | Platoon Setup, AutoSelect 0x33, Ziehen zwischen Reserve und Strike Team, Speichern und Laden mit Platznummern, Sperre 13.36 aufgehoben (13.52) |
| `w9-zeitraffer` | Zeitraffer und kopfloser Lauf in der Schleife, Skript je Tick, `simhash`, Determinismus über `tools/simtests.ps1` (13.56) |
| `w9-schnappschuss` | Aufzeichnung und Wiederholung der Eingabe, `snapshot save` (13.64) |
| `w9-autopilot` | `select`, `order`, `team`, `nearest`, `waitcmd`, Ablaufsteuerung `repeat`/`while`/`if` (`core/debug_script.h`) (13.65) |
| `w9-anzeige` | Fenster, randlos, Vollbild, Alt+Enter, Mausfang, ganzzahlige Skalierung mit unscharfen Rändern, Pflichttests unsichtbar (13.53) |
| `w9-werkzeuge` | `tools/check.ps1` (Format, Lint, ASan, Lecks), `/WX` für die Engine, Speichergrenze der Tests (13.58) |
| `w9-fortschritt` | `tools/engine_progress.py`, Kurve, Galerie `tools/shots.ps1`, Hook und CI (13.66) |
| `w9-launcher` | `restta-launcher.exe` mit Reitern aus `setting_keys()` und `switch_table()` (13.54) |
| `w9-doku` | `docs/architecture.md` (englisch), Entscheidungen 13.9 bis 13.40 geprüft |

### Prüfung der Integration (Build-Rechner, 7.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release, alle Ziele, `/WX`): 0 Warnungen, 0 Fehler, schon vor den Änderungen der Integration (die Pakete passten ohne Bruch zusammen) und nach jeder Änderung.
- `restta_tests` ohne `RESTTA_DATA`: 1473 ok, 0 Fehler, 238 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1711 ok, 0 Fehler, 0 übersprungen (neu von der Integration: `tests/mission/test_move_attack.cpp`, `tests/game/test_weapons_dump.cpp`).
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 16 Engine-Exes in `build/Release` (darunter `restta.exe`, `restta_tests.exe`, `restta-launcher.exe`): XP ok. `tools/check-names.ps1`: 780 Typen eindeutig.
- Meilenstein 7 (`restta.exe` im Spielordner, `tools/restta-scripts/c1m2-sieg.txt`, `--headless --background --nosound --mission C1M2 --seed 1`, Bilder `welle9-int2-m7-*` bzw. `welle9-int-m7-*`): Exit 0 in 4 s echter Zeit. Log: "objectives have been met! SUCCESS!! Hooray!!! :)", "Missionssteuerung: Ausgang gewonnen (Mission completed)", "Ergebnis des Einsatzes: C1M2 gewonnen, 12 Soldaten (3 tot), 35 Feinde tot, 597.3 s", "Spielstand platoons/inplay.plt geschrieben ... 4149 Byte", Nachbesprechung, Übersicht, Besprechung C1M3.
- Stufe 8 (`tools/restta-scripts/kampagne-c1-sieg.txt`, erzeugt von `tools/compose_kampagne.py`, `--headless --background --nosound --seed 5`, Bilder `welle9-int3-s8-*`, Log `welle9-int3-s8-restta.log`): neue Kampagne (Leutnant "rico", Zug "Apache"), Platoon Setup, Ziehen eines Reservisten, AutoSelect, Ausrüstung; "Einsatz beendet: C1M2, gewonnen", C1M3 gewonnen, Speichern auf Platz 1 ("Spielstand platoons/sg1.plt geschrieben ... 3829 Byte"), zurück ins Hauptmenü, Laden von Platz 1, C1M4 gewonnen ("Zug c1m4 aus platoons/inplay.plt"), C1M5 gewonnen, C1M6 gewonnen, Besprechung und Start von C1M7; Ende mit Exit 3 in C1M7 ('waitfor log "Haul the brain away"'). Mit den Saaten 1 bis 13 gewinnen 5 und 6 bis C1M6, 1, 4, 9, 11 und 13 kommen bis C1M4 bzw. C1M5 (Zufall des Gefechts).
- Direktstart je Einsatz mit Saat 1 (`cXmY-sieg.txt`): C1M2, C1M3, C1M4, C1M6 gewonnen (Exit 0); C1M5 verliert mit dem Zug der Installation den Leutnant an die Hopper (mit dem Kampagnenzug gewonnen); C1M7 wie oben.
- Durchlauf (Kopie von `durchlauf.txt`, `--sweep --seed 1 --headless`, Log `welle9-int-sweep-restta.log`): Exit 0, "Durchlauf: 25 von 25 Einsätzen gelaufen", je Einsatz "Fehler 0", Strike-Team im Wegnetz (ENDGAME 0 von 12 wie bisher, "Schaden 649" an der Startlage).
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt`, `--background --speed 8 --mission C1M1A --seed 1`, Log `welle9-int-m6c-restta.log`): Exit 0, "ausgang: gewonnen (Mission completed)". Meilenstein 5 (Kopie von `c1m1a.txt`, `nomovies --background --speed 4 --frames 6000`): Exit 0, "Einsatz geladen: C1M1A".
- Galerie neu aufgenommen (`pwsh -File tools/shots.ps1`, 6 Bilder), `tools/engine_progress.py --record`: 142 von 183 Funktionen.
- Alle Läufe im Hintergrund (`--background` bzw. `--headless`, `--nosound`), Original-Spiel nicht gestartet.

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle9-int-m7-c1m2-ap-sieg.png` | C1M2 nach dem letzten Loch: Zieltext "All bugholes have been destroyed!", Sprechkopf DeSilva oben rechts, neun Soldaten auf dunklem Boden, Leiste mit neun Gesichtern | Rückholboot nicht im Ausschnitt |
| `welle9-int-m7-c1m2-ap-nachbesprechung-ende.png` | Nachbesprechung C1M2 mit Text und Seite "Upgrades for Apache" (Punkte 11) | |
| `welle9-int-m7-c1m2-ap-besprechung-c1m3.png` | Besprechung C1M3: Text, Karte "Mission Sector" mit Symbolen, Strike Team 9/12, "No required items" | |
| `welle9-int3-s8-kampagne-02-neuer-zug.png` | Neuer Zug: Leutnant "rico", Abzeichen, Zugname "Apache" | Gesicht des Leutnants fehlt (leerer Rahmen) |
| `welle9-int3-s8-kampagne-10-c1m2-start.png` | Start C1M2: vier Landungsschiffe der Sequenz im Bild (Kamera der Sequenz), Leiste mit zwölf Gesichtern | HUD links während der Sequenz ausgeblendet (gewollt) |
| `welle9-int3-s8-c1m3-plasma6.png` | C1M3: Strike-Team in Extended Line, Zieltext "Eliminate all Plasma Bugs (1 Left)" | Leiste zeigt zwölf Plätze, die geweckten Verwundeten fehlen dort |
| `welle9-int3-s8-c1m3-boot.png` | C1M3 "Call for Retrieval", acht Soldaten | Rückholboot nicht im Ausschnitt; Leiste mit vier Gesichtern bei acht Soldaten |
| `welle9-int3-s8-kampagne-19-laden.png` | Laden: Platz 1 "c1m4" | |
| `welle9-int3-s8-c1m4-sieg.png` | C1M4 Sieg: Rückholboot texturiert über der Steppe, Kinobalken, Zieltext "Go to Retrieval Zone" | |
| `welle9-int3-s8-kampagne-23-besprechung-c1m5.png` | Besprechung C1M5: Karte, Text, 12/12, Pflicht "1/1 Specimen Capture Weapon" | |
| `welle9-int-s8-c1m5-fangschiff.png` | C1M5 Fang: Leutnant mit Fanggewehr (Symbol im Waffenplatz), Zieltext "Capture Hopper Bug specimen" | Fangschiff nicht im Ausschnitt |
| `welle9-int-s8-c1m6-sieg.png` | C1M6 Sieg: Station mit Bunkern, Rückholboot, Kinobalken, Zieltext "Await Retrieval Boat" | **Rückholboot schwarz ohne Textur** (Licht der Sequenzobjekte in C1M6), Leiste leer (alle an Bord) |
| `welle9-int3-s8-kampagne-28-c1m6-nachbesprechung.png` | Nachbesprechung C1M6, Aufrüstungen mit 46 Punkten | |
| `welle9-int3-s8-kampagne-29-besprechung-c1m7.png` | Besprechung C1M7: Text, Karte, 12/12 | |
| `welle9-int-s8-c1m7-spucker.png` | C1M7 in der Höhle vor Sigma 5, Zieltext "Kill all bugs around Strike Team Sigma Five", sechs Gesichter | |
| `welle9-int-sweep-*.png`, `welle9-int-m6c-*.png`, `welle9-int-m5-*.png` | Durchlauf, Meilenstein 6 und 5 wie in Welle 8 | |

Logs der Läufe: `welle9-int2-m7-restta.log`, `welle9-int3-s8-restta.log`, `welle9-int-sweep-restta.log`, `welle9-int-m6c-restta.log`, `welle9-int-m5-restta.log` im selben Ordner.

### Behobene Brüche und Verbindungen

- Gefecht (Ursachen der Verluste im Lauf): (1) Ein Soldat, den `w9-gefecht` zum Kämpfen anhielt, fuhr in der Bewegung weiter (keine Verbindung) und drehte sich als "unterwegs" nicht zum Ziel, darum Ergebnis 0x20 (nicht gezielt) und Tod ohne Gegenwehr: jetzt `MovementSystem::set_hold_source` und Drehen bei `halted`. (2) Strukturen hielten einen Soldaten für immer an (Klappziel fällt und steht wieder auf; C1M1A): Strukturen halten nicht an (13.67 c). (3) Angriffsbefehle führten nicht in Reichweite: `set_attack_range_source` (13.67 d). (4) Die Gewehre waren nach dem ersten Plasma-Bug leer (Fehlschüsse verbrauchen wie im Original je Tick Munition): Munitionsdepot nach `unit_refill_in_range_46d0d0` (13.67 e). Ein einzelner Krieger tötete vorher fünf Soldaten nacheinander.
- C1M5: Fanggewehr im zweiten Waffenplatz ohne Wahl: `CommandKind::Weapon` (HUD weapon_1/2, `order weapon`) (13.67 f).
- C1M3: Sanitäter mit Tempo 0 und Gesundheit 1 (Spezialistenzeile): Grundtyp addiert (13.67 g). Einsteigen scheiterte an Soldaten, die an Kameraden lehnen und ihren Auftrag beenden: Skript wiederholt den Befehl.
- C1M7: Soldaten standen im Tunnel auf der Decke (Bodenhöhe aus allen Objekten): `World::ground_below` (13.67 h); Sigma 5 ohne Weg in die Grube: Steuerblock 0x20 setzt die Kostenklasse (13.67 j).
- Determinismus: Zug einer neuen Kampagne zog aus der Uhrzeit, Läufe über eine neue Kampagne waren nicht wiederholbar: `--seed` gilt auch dort (13.67 k). Treffertests rechneten auf dem gezeichneten Zwischenbild (kopflos ohne Bild): Pose des Ticks (13.67 a).
- Verbunden nach den Diffs der Pakete: Ablaufsteuerung im `debug::Runner` (w9-autopilot), Eingabesperre des Autopiloten, `waitcmd` im Front End, Kamera der Sequenzen (w9-sequenzen, `GameCamera::hold_script`), Truck-Knopf C1M4 (w9-c1m4), Anzeige in `app/engine.cpp` (w9-anzeige: Hintergrund ohne `restta.ini`, `--res`, Fensterbild, stummer Hintergrundton), `speed_state_text` in `state` (w9-zeitraffer), Fläche der Aufnahme bei `--replay` (w9-schnappschuss), Knotenauslöser nur für bewegliche Einheiten (w9-c1m6).
- Abnahmeskripte: `c1m2-sieg.txt` bis `c1m7-sieg.txt` auf Autopilot umgestellt (Klickteile von C1M6/C1M7 in gleichwertige `order move` umgesetzt), vor jedem Befehl `waitfor state "eingabe_frei: ja"`, "angekommen" als Schleife ohne Fehler bei Zeitüberschreitung; `tools/compose_kampagne.py` setzt sie in `kampagne-c1.txt` ein. `c1m1a-sieg.txt` wartet nach einem Befehl auf die Ankunft statt einer festen Zeit.

### Offen nach Welle 9

- Stufe 8: C1M7. Nach dem Tunnel (jetzt passierbar) und DeSilva müssen 20 Spucker um Sigma 5 fallen ("c1m7_spucker_nahe"); die Gewehre sind leer, der Weg zum Depot (1187, 746) gelang nicht. Danach ungeprüft: Bergen des Gehirns ("Haul the brain away") mit Kostenklasse 0x20, Rückholung, Sieg, Ende von Kapitel 1 und Besprechung C2M1 (verlangt einen Flammenwerfer).
- Gefecht hängt am Zufall: mit dem Kampagnenzug gewinnen nur einige Saaten bis C1M6; Hopper töten Soldaten mit zwei Hieben, Krieger halten lange durch. Gegen das Original vergleichen (Schaden mit Panzerung, Takt der Klauen außer Krieger, Niederwerfen).
- Sichtbar: Rückholboot in C1M6 schwarz; Gesicht des Leutnants im neuen Zug und alle Gesichter im Soldatenblatt fehlen; Reservisten heißen "Name" (13.10); geweckte Verwundete (C1M3), Owen (C1M6) und Peatree ohne Platz in der Leiste; Rückholboot und Fangschiff selten im Ausschnitt; Zug heißt nach dem Laden wie der Spielstand ("c1m4").
- Nicht umgesetzt: Hinderniskugeln des Wegnetzes (0x49ca20), Marken `c1m4_bugholes`, `c1m5_bugholes`, `c1m6_*`, `c1m7_*` außer 0x20, Wanzenlöcher nach Datei-id für C2/C3, Nova-Bombe (C3M1, C3M7), Tanker und Wandeinsturz in C1M7 SS5, CameraTrack, Partikel, ENDGAME (Klasse 0x1d), Nachrüsten der Gegenstände 0xc3 am Depot.
- Prüfwerkzeuge: erledigt an der Wellengrenze (Abschnitt "Wellengrenze nach Welle 9").
- `--speed 1` als Vergleichslauf mit Skript je Tick (w9-zeitraffer, Punkt 2), Zeitraffer bis zum Ende der Wiederholung (w9-schnappschuss, Punkt 2), Spielordnerprüfung im Launcher (w9-launcher, Punkt 1), Kommentare in `mission/scripts/scripts.h` und architektur.md 16 (ENDGAME), `README` "Where it stands".
- Nachgetragen in der Vorbereitung von Welle 10 (Code-Audit): C3M3 ist nicht gewinnbar (`c3m3_truck_mode` und `c3m3_truck_attach` ohne Leser, `truck_go_` bleibt false), C3M7 verliert die Niederlage "weniger Bomben als offene Punkte", `c3m_novabomb` hat keinen Erzeuger; Use-after-free beim Abbau während einer Sequenz (behoben in der Vorbereitung).
- Offene Fragen: Entscheidungen 13.51 bis 13.67, besonders 13.67 c (Strukturen halten nicht an), 13.67 e (Bedarf in ganzen Magazinen), 13.67 j (0x20 als Kostenklasse); `w9-gefecht`: Granaten und Raketen nur auf Befehl; `w9-anzeige`: 10-%-Regel schneidet bei 1600x900 Bedienelemente an.

## Wellengrenze nach Welle 9 (7.12.)

Prüfsystem und Aufräumen, keine neuen Spielfunktionen (Entscheidungen 13.68 bis 13.72).

- `/W4 /WX` für jedes Ziel, auch Nachbau und Setup.
- `tools/check.ps1` grün ohne `RE_CHECK_SKIP`: Testfehler (Registry-Lebenszeit in 18 Fällen, Zugriff hinter ein Feld, Zeiger in eine freigegebene Kopie) und Lint-Funde der geänderten Dateien behoben; ASan und Leckprüfung ohne und mit Spieldaten ohne Fund.
- Playbook nachgezogen (`common/` auf `62db3ef`, Vorlagen auf `8d632d1`; Prüf-Builds jetzt in `.local/build-check`, Exes in `.local/bin-asan` und `.local/bin-leak`; Lint nur über das, was sich seit dem letzten Push geändert hat), allen eigenen Code formatiert (eigener Commit, in `.git-blame-ignore-revs`).
- Mutationsprobe von `check.ps1` (`-Only asan,leak`): sauber Exit 0 (`leaks: 0 bytes in 1712 measurements`); ein absichtlicher Testfehler bricht `asan` ab (Exit 1), ein absichtliches Leck bricht `leak` ab (Exit 1, `leaks: 64 bytes in 1713 measurements`), ein Runner ohne `re::leaked_bytes` ebenso (Exit 1, "hat nichts gemessen"); danach wieder Exit 0. Ein Lauf ohne Testfall endet mit Fehler (bisher grün).
- `re_tests` läuft nicht in `check.ps1` (die Vorlage kennt ein Testprogramm); es misst selbst über `re::leaked_bytes`, von Hand im Debug-Heap geprüft (0 Byte, mit absichtlichem Leck 64 Byte und Exit 1).
- Skalierung schneidet nichts mehr ab: 640x480 in 1600x900 ergibt 1,875.
- Galerie ohne Textseite (Feuergefecht statt Besprechung), README mit dem Fortschritt der Engine oben. Das entfernte Bild `docs/images/briefing.jpg` steht noch in der Geschichte von `origin/engine`; entfernen ginge nur mit neu geschriebener Geschichte und erzwungenem Push (der Auftraggeber entscheidet).
- Lint über die unveränderten Dateien einmal angesehen (`-All`, ohne die Nachbauten): 62 Funde in 36 Dateien, meist Tests und Werkzeuge. Die drei nach Fehler aussehenden (`parse_uuid`, `screen_manager.cpp` Zeiger, `test_files.cpp` nach `std::move`) sind Fehlalarm bzw. Absicht, die übrigen nicht einzeln geprüft; sie werden Pflicht, sobald die Datei geändert wird.

Abnahme (Build-Rechner, 7.12.): Neubau mit `--clean-first` (VS 2022, Win32, Release, alle Ziele, `/WX`) ohne Warnung; `re_tests` ok; `restta_tests` 1474 ok, 238 übersprungen ohne `RESTTA_DATA`, 1712 ok mit; `check_xp.py` XP ok für 16 Engine-Exes, `stta.exe`, `stta-re.dll`, `D3D.dll`; `check-names` ok; Pre-Push-Hook samt `check.ps1` grün ohne `RE_CHECK_SKIP`; `check.ps1 -Only asan,leak -Full` mit Spieldaten ohne Fund (1712 ok, `leaks: 0 bytes in 1712 measurements`); `c1m2-sieg.txt` kopflos mit Saat 1 gewonnen (Exit 0, 12 Soldaten, 3 tot, 35 Feinde, 597,3 s Spielzeit wie in Welle 9). Logs `wellengrenze9-*` unter `~/.claude/screenshots/re-stta/3251/`.

## Vorschlag Welle 10: Stufe 8 schließen, Kapitel 2

Ziel: C1M7 im echten Lauf gewonnen (damit Stufe 8 vollständig), Gefecht nahe am Original statt vom Zufall abhängig, erste Siege in Kapitel 2.

Architektur-Schritt vor Welle 10 (kein Paket):

- Header einfrieren: Ereignisse `SequenceAttach`/`SequenceDetach` statt Marken, Steuerblock 0x20 als eigene Art (statt `c1m7_unit_msg`), Wanzenlöcher nach Datei-id als Schnittstelle (C2, C3), Nova-Bombe als Ereignis (`c3m_novabomb`).
- Testrahmen "Gefecht mit echten Systemen" aus `app/mission_systems` herauslösen (Einsatz ohne Fenster über N Ticks mit Befehlsliste), damit Gefechte der Abnahmeskripte als Test laufen.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w10-gefecht-original` | Schaden mit Panzerung, Klauentakt aller Bugs, Niederwerfen, Fehlschuss und Munition gegen das Original (`fn_4a5280`, `0x45b800`, `0x468f70`) | `game/weapons*`, `game/projectiles*`, Tests | Gefechtstest Hopper und Krieger gegen sechs Soldaten mit Zahlen des Originals |
| `w10-c1m7` | Spucker um Sigma 5, Bergen des Gehirns, Rückholung, Ende von Kapitel 1, Abnahmeskript | `mission/scripts/c1m7*`, `tools/restta-scripts/c1m7-sieg.txt` | C1M7 per Skript gewonnen, Besprechung C2M1 |
| `w10-wegnetz` | Hinderniskugeln (0x49ca20), Bodenhöhe nach `ground_height_objects_488fd0` (Objekte am Knoten) statt Näherung 13.67 h | `mission/move.*`, `nav/*`, `world/world.*` | Tunnel C1M7 und C1M2 ohne Kletterer, Test |
| `w10-hud-zug` | Leiste für geweckte und angeschlossene Einheiten (`unit_slot_assign_4f1fa0`), Gesichter im Front End (Texturlader am `FrontEndHost`), Namen der Reservisten aus der Installation (13.10) | `ui/ingame/*`, `ui/frontend/*`, `game/units/preset_table*` | Bilder ohne leere Rahmen |
| `w10-sequenzen-rest` | Tanker und Wandeinsturz C1M7, CameraTrack, Licht der Sequenzobjekte (Boot C1M6 schwarz), Partikel | `mission/sequence_*`, `game/units/unit_draw*` | Bilder |
| `w10-c2` | Wanzenlöcher nach Datei-id, Torbedienung C2M1, Abnahmeskripte C2M1 bis C2M3 | `mission/bugholes*`, `mission/scripts/c2m*`, `tools/restta-scripts/c2m*-sieg.txt` | C2M1 per Skript gewonnen |
| `w10-endgame` | Klasse 0x1d: Endsequenz und Abspann | `mission/scripts/endgame*` | Test und Bild |

Unabhängig baubar: jedes Paket hängt nur an den Headern des Architektur-Schritts und an Welle 2 bis 9. Die Integration von Welle 10 spielt `kampagne-c1-sieg.txt` bis zur Besprechung C2M1 und `c2m1-sieg.txt` bis zum Sieg.
