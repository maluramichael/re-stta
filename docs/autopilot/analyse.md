# Autopilot "vom Start bis zum Ende": Lückenanalyse (#3547): Lückenanalyse (Abschnitte 1 bis 8)

Teil von [docs/autopilot.md](../autopilot.md).

## 1. Was heute vorhanden ist

| Baustein | Beleg | Was er kann | Grenze |
|---|---|---|---|
| Debug-Skripte `--script`, Live-Kanal `--debug-dir` | `engine/app/command_line.h:49-52`, `engine/app/debug_console.h:5-16` | Befehle Zeile für Zeile, Exit-Code 3 bei Fehler, 4 bei vorzeitigem Ende (`debug_console.h:92-93`) | Eigene Befehlssprache, kein Routenformat; Ablaufsteuerung `repeat`, `while`, `if` (`engine/core/debug_script.h:6`) |
| Eingaben | `engine/app/debug_console.h:22` | `click` (Name des Widgets oder Punkt), `drag`, `key`; zählen in Ticks | `click ExitDebrief` löst den Namen des Widgets aus dem Widget-Baum auf; ein Spieler sieht die Fläche, nicht den Namen |
| Spielerbefehle im Einsatz | `engine/mission/autopilot.h:10-36` | `select` (team, leader, unit:ID, label:NAME, squad:N, special), `order move\|attack\|follow\|stop\|hold\|behaviour\|weapon\|formation`, `team`, `nearest`, `waitcmd` | Erzeugt genau die `mission::Command` der Oberfläche (`engine/mission/commands.h:21-30`: Move, Attack, Stop, Hold, Follow, Behaviour, Weapon) |
| Entwicklerbefehle | `engine/mission/autopilot.h:31-34` | `teleport`, `god` nur mit `--dev`, jede Benutzung ins Log | Zählt als Cheat im Hilfenzähler, kein Abnahmelauf |
| Speed-Modus | `engine/app/command_line.h:86-92`, `engine/app/speed.h:1-12` | `--speed N`, `--headless`, Skript je Tick, feste Saat `--seed` | Der kopflose Lauf ist die Referenz; ein ganzer Einsatz dauert Sekunden (C1M2: 597 s Spielzeit in 4 s, `docs/archiv/engine-welle-09.md:73`) |
| Direktstart | `engine/app/command_line.h:55-64`, `98` | `--mission NAME`, `--platoon DATEI` | Beides sind Hilfen (Zug und Einsatzwahl am Menü vorbei) |
| Abnahmeskripte je Einsatz | `tools/restta-scripts/c1m1a-sieg.txt` bis `c1m7-sieg.txt` | Siege im Direktstart (siehe Abschnitt 3) | Die Köpfe von `c1m5-sieg.txt:1` ("NICHT gewonnen") und `c1m7-sieg.txt:1` ("NICHT gewinnbar", Tunneldecke) nennen einen älteren Stand; es gilt `docs/archiv/engine-welle-09.md:74` bzw. `1359` |
| Kampagnenlauf | `tools/restta-scripts/kampagne-c1.txt`, `tools/compose_kampagne.py:1-12`, `tools/restta-scripts/kampagne-c1-sieg.txt` | Neue Kampagne vom Hauptmenü, C1M2 bis C1M6 nacheinander gewonnen, Speichern und Laden nach C1M3, Besprechung C1M7 (`docs/archiv/engine-welle-09.md:74`) | Nur mit den Saaten 5 und 6 bis C1M6, andere Saaten enden bei C1M4 oder C1M5 (`docs/archiv/engine-welle-09.md:74`); C1M7 offen (`docs/archiv/engine-welle-09.md:118`) |
| Prüfläufe | `tools/simtests.py:5-25` | Alle Skripte mit `--headless` im Kopf, Vergleichsläufe über `simhash` | Kein Lauf über mehrere Saaten, keine Hilfenmessung |
| Gefechtstest ohne Fenster | `engine/app/mission_harness.h:1-16`, `engine/app/mission_harness.cpp:6-9` | Auf `master` nur ein Platzhalter: `run_fight` liefert "nicht umgesetzt" | Umsetzung `w10-gefecht-test` liegt in Welle 10 (nicht integriert) |
| Skripte der Einsätze | `engine/mission/scripts/` (C1M1A bis C3M7), Tests `engine/tests/mission/test_c*.cpp` | Jeder Einsatz außer ENDGAME hat ein Skript und einen Sieg im Unit-Test (Tabelle in Abschnitt 3) | Die Tests spielen Ereignisse ein, keine Spielerbefehle |
| Hilfenzähler | `engine/app/help_counter.h`, `engine/tests/app/test_help_counter.cpp` | Fester Seed, Direktstart, Eingriff in Daten, benutzter Cheat; Log am Ende ("Hilfen: n"), Befehl `helps` | Zählt nur, was die Startschalter und `--dev` bedeuten (Abschnitt 5) |
| Schaufenster | `engine/app/showcase.h`, `engine/tests/app/test_showcase.cpp` | `-showcase`, `-showcase-window`, `-showcase-speed`, `-showcase-sound`, `-showcase-hold`, Einblendung, Selbstende, Befehl `step` | Nicht sichtbar gefahren; es hat noch keine eigene Route (Abschnitt 6) |

## 2. Die Kette vom Programmstart bis zum Abspann

| Schritt | Heute | Beleg | Lücke |
|---|---|---|---|
| Launcher starten, Spiel starten | Der Launcher legt `restta.exe` an (Knopf Play, `-play`); Schalter des Laufs stehen im Launcher | `engine/launcher/launcher.cpp:208` (`play`), `:240` (`CreateProcessA`), `:56` (`kEngineExe`) | Kein Test startet den Launcher und die Engine nacheinander; die Route beginnt in der Engine |
| Intro-Filme | Fallen weg: kein Indeo-5-Dekoder (Entscheidung 13.26) | `docs/archiv/engine-welle-10.md:66`, `README.md:72` | Kein Schritt nötig; die Engine zeigt kein Video. Der Abspann ist **kein Film** (die Exe kennt nur drei Pfade mit ".avi", `fmv/` hat nur diese drei): Endsequenz und Namensliste laufen in der Engine (Abschnitt ENDGAME in `docs/engine.md`) |
| Hauptmenü, neue Kampagne | `click NewGame`, Name des Leutnants über `click 0x19` und Tasten, `click NP_OK` | `tools/restta-scripts/kampagne-c1.txt:16-32` | `0x19` ist die Nummer des Eingabefelds, kein sichtbarer Name; der Zugname kommt aus dem Abzeichen (Vorgabe) |
| Zug anlegen (Profil) | Platoon Setup: Reservist ziehen (`drag 395,40 395,366`), `click AutoSelect`, `click UnitEquip` | `kampagne-c1.txt:47-65` | Nur ein Ziehen, Ausrüstung nur über `SetDefaultWeapons` und `AutoSelect`; keine eigene Wahl der Gegenstände |
| Übersicht und Besprechung | `click c5` (Übersicht), `click MissionBriefing`, `click LaunchTeam` | `kampagne-c1.txt:35-40`, `66-73` | Gut, solange die Klicknamen stimmen; Wartepunkte lesen internen Zustand (Abschnitt 4) |
| Einsatz spielen | `select`, `order` aus `cXmY-sieg.txt` in `kampagne-c1-sieg.txt` | `tools/compose_kampagne.py:1-12` | Siehe Tabelle in Abschnitt 3 |
| Nachbesprechung | `key Space`, `click ExitDebrief` | `kampagne-c1.txt:88-95` | Läuft bis Kapitel 1 |
| Speichern und Laden | `click LS_1`, Name per `key`, `click LS_SAVE_OK`, später `click LoadGame`, `LS_LOAD_OK` | `kampagne-c1.txt:131-170` | Nur einmal nach C1M3, nicht nach jedem Abschnitt (Handbuch 30 verlangt Ablegen und sofortiges Laden je Abschnitt) |
| Kapitelwechsel | C1M7 nach C2M1: Besprechung C2M1 erreicht, kein Einsatz C2M1 gespielt | `kampagne-c1.txt:273-295` | Kapitel 2 und 3 fehlen im Lauf ganz |
| Ende | `quit 0` nach der Besprechung C2M1 | `kampagne-c1.txt:295` | Strecke: `tests/playthrough/22_ende.route` (als `gap`, bis C3M7 gespielt wird): Übersicht, Endsequenz, Liste, Schlusstext, Hauptmenü |

## 3. Einsatz für Einsatz

Spalten: **Lauf** = was es auf `master` gibt (Beleg), **Hilfen** = was der Hilfenzähler für den Lauf zählt (Direktstart `--mission` plus `--seed` = 2, Kampagnenlauf mit `--seed` = 1; die Kopfzeilen der Skripte nennen `--seed 1` bzw. `--seed 5`, `kampagne-c1-sieg.txt:2-4`), **Fehlt** = Eingaben, die der Autopilot noch nicht kann.

| Einsatz | Lauf | Hilfen | Fehlt |
|---|---|---|---|
| C1M1A (Training) | `c1m1a-sieg.txt`, nur `click`, `drag`, `key`: gewonnen, Exit 0 (`docs/archiv/engine-welle-09.md:77`, `c1m1a-sieg.txt:1-7`) | 2 (Seed, Direktstart) | Menüweg nur mit `training-weg.txt` (`training-weg.txt:1-6`); ob Training zur Strecke gehört, ist zu entscheiden |
| C1M1B, C1M1C, C1M1D (Training) | Skripte vorhanden, Sieg nur im Unit-Test (`engine/tests/mission/test_c1m1b.cpp:124`, `test_c1m1c.cpp:306`, `test_c1m1d.cpp:231`), keine Route | n/a | Route fehlt; C1M1B braucht die richtige Waffe je Ziel, C1M1D Formationstasten (`test_c1m1b.cpp:227`) |
| C1M2 | `c1m2-sieg.txt` gewonnen mit Saat 1, 12 Soldaten (3 tot), 597,3 s (`docs/archiv/engine-welle-09.md:73`, `140`) | 2, im Kampagnenlauf 1 | `order attack label:N` und `order move X,Y` mit Zahlen aus dem Wegnetz (`c1m2-sieg.txt:24`, `31`), Zählstand aus `waitcmd "objectives" "c1m2_löcher: 4"` (`c1m2-sieg.txt:56`); Ruf des Rückholboots über `click command_14` (`:222`) |
| C1M3 | gewonnen im Direktstart (`docs/archiv/engine-welle-09.md:75`), im Kampagnenlauf mit Saat 5 und 6 (`:74`) | wie C1M2 | Verwundete wecken und Einsteigen als Wiederholung des Befehls im Skript (`docs/archiv/engine-welle-09.md:110`); Medic und Heilen (H, laut Walkthrough) ohne Verb |
| C1M4 | Truck-Eskorte gewonnen (`docs/archiv/engine-welle-09.md:75`); im Direktstart endet das Skript mit Exit 3 in Zeile 66 (`docs/archiv/engine-welle-10.md:38`) | wie C1M2 | Truck an und aus ist ein Klick auf den Knopf im HUD (`engine/ui/ingame/hud.h:143-148`), im Skript als Marke gelöst; Fehler des Direktstart-Skripts in Welle 10 zugewiesen |
| C1M5 | mit dem Zug der Installation verliert der Leutnant an Hopper, mit dem Kampagnenzug gewonnen (`docs/archiv/engine-welle-09.md:75`) | wie C1M2 | Fanggewehr über `order weapon 2` (`docs/archiv/engine-welle-09.md:109`); Geschütze besetzen (Cap Troopers) und Fangablauf (Zielbug markieren, dann klicken) ohne Verb |
| C1M6 | gewonnen im Direktstart und Kampagne (`docs/archiv/engine-welle-09.md:74-75`) | wie C1M2 | Owen retten, Tür schließen, Minen des Combat Engineers, Fangen des Chariot-Bugs: kein Verb für Tür, Mine |
| C1M7 | **nicht gewonnen**: Team bleibt bei den Spuckern vor Sigma 5 hängen, Gewehre leer, Weg zum Depot misslang (`docs/archiv/engine-welle-09.md:118`); Skript 647 Zeilen, Test bis Sieg im Unit-Test (`engine/tests/mission/test_c1m7.cpp:511`) | n/a | Welle 10, Paket `w10-c1m7` (`docs/archiv/engine-welle-09.md:154`); Nachladen am Depot ist eine Bewegung, Spucker sind Gegner |
| C2M1 | Skript und Sieg im Unit-Test (`engine/tests/mission/test_c2m1.cpp:112`); keine Route, nie im echten Lauf | n/a | Flammenwerfer als Pflichtausrüstung der Besprechung (`docs/archiv/engine-welle-09.md:118`), Solargeneratoren schmelzen, Geschütze besetzen, Tür schließen: Verben fehlen; Wanzenlöcher nach Datei-id (`docs/archiv/engine-welle-09.md:121`) |
| C2M2 | Unit-Test `test_c2m2.cpp:91`; keine Route | n/a | Feuer löschen durch den Engineer, Rettung der Pioniere zur Landefläche |
| C2M3 | Unit-Test `test_c2m3.cpp:74`; keine Route | n/a | Selbstmordkommando durch die Leitung, Minen, Air Strike |
| C2M4 | Unit-Test `test_c2m4.cpp:198`; keine Route | n/a | Beacons auf sechs Farmen aktivieren, kein Air Strike, Kamera-Icons |
| C2M5 | Unit-Test `test_c2m5.cpp:86`; keine Route | n/a | Freiwilliger für das Selbstmordkommando, Medic, Engineer |
| C2M6 | Unit-Test `test_c2m6.cpp:88`; keine Route | n/a | MISt-Anzug aufnehmen und Snipe (Taste N), Tarnung |
| C2M7 | Unit-Test `test_c2m7.cpp:72`; keine Route | n/a | MISt-Snipe auf den Brain Bug, Wissenschaftler eskortieren, Dog Tags einsammeln |
| C3M1 | Unit-Test `test_c3m1.cpp:85`; keine Route | n/a | Nova-Bombe zünden (Nova-Bombe nicht umgesetzt, `docs/archiv/engine-welle-09.md:121`), 20 Zombie-Trooper |
| C3M2 | Unit-Test `test_c3m2.cpp:65`; keine Route | n/a | Transportsteine mit dem ganzen Team (Formation F6), Air Strike auf das Eiergelege, MISt getarnt |
| C3M3 | Unit-Test `test_c3m3.cpp:133`; im echten Lauf nicht gefahren (Stand 09.12.2026: das Skript liest den Sonderbefehl Truck, `engine/mission/scripts/c3m3.cpp:208-212`, und schaltet den HUD-Modus über `HudSpecialMode`, `c3m3.cpp:798`; die älteren Marken `c3m3_truck_mode` und `c3m3_truck_attach` sind ersetzt; ob der Einsatz im echten Lauf gewinnbar ist, ist nicht belegt) | n/a | Truck-Steuerung wie C1M4, Chameleons, Zwei-Minuten-Grenze |
| C3M4, C3M5 | Unit-Tests `test_c3m4.cpp:82`, `test_c3m5.cpp:70`; keine Route | n/a | Consort-Bug begleiten und an der richtigen Stelle töten, Royal Warriors, Rückholung unter Zeitdruck |
| C3M6 | Unit-Test `test_c3m6.cpp:59`; keine Route | n/a | Team in zwei Squads teilen (`select squad:N` ist da, `autopilot.h:10`), zehn Minuten Grenze |
| C3M7 | Unit-Test `test_c3m7.cpp:66`; Niederlage "weniger Bomben als offene Punkte"; Nova-Bombe: `NovaBombSystem` (`engine/game/nova_bomb.cpp`) erzeugt das Ereignis `NovaBomb` und liest die Signale des Skripts (`:111-112`, Sender `c3m7.cpp:39`, `:62`), wird aber nur in Unit-Tests angelegt (kein Treffer in `engine/app`): im echten Lauf fehlt das Anlegen des Systems weiterhin | n/a | Mindestens sechs Nova-Bomben legen, Teleporter am Ende |
| ENDGAME | **Hat ein Skript** (berichtigt #3547): Klasse 0x1d ist über `tables_register_all_51aa30` registriert (Handler `0x4ecc50`, 0x48 Byte) und `fn_4edb00` findet sie; die Engine setzt sie um (`engine/mission/scripts/endgame.h`). Die frühere Angabe "Kein Skript" und "Abspann vermutlich ein Film" war falsch. Ablauf: Übersicht zeigt "Story" und "Time" des Levels und startet ENDGAME ohne Besprechung (`0x52b1c2`), Endsequenz `Export/SSE/theend/endseq.SSE` (83 s), Namensliste über einer Kreisfahrt der Kamera, Schlusstext (Locale-Zeile 1001), Sieg (0x924 mit 1), Hauptmenü (`game/flow.cpp`, letzter Eintrag der Leveltabelle) | n/a | Umgesetzt; Belege und Abweichungen im Kopf von `endgame.h` und im Abschnitt ENDGAME in `docs/engine.md` |

Hinweis zu den Hilfen: Die Spalte rechnet mit dem Hilfenzähler dieses Zweigs (`help_counter.cpp`). Nicht gezählt sind bisher Hilfen, die in den Routen selbst stecken (Abschnitt 5).

## 4. Was an den heutigen Routen gegen Handbuch 30 verstößt oder fehlt

Handbuch 30: "Nur, was ein Spieler auch hat", "der Leser kennt nur Verben eines Spielers und weist alles andere ab", Routen als Dateien je Abschnitt, Ablegen und Laden je Abschnitt, `PLAY_FROM`/`PLAY_TO`, `gap`-Zeilen, Saat wählbar, Läufe in Bildern statt Sekunden, Hilfen über mehrere Saaten messen.

Stand 09.12.2026: Punkte 1 bis 3 sind in `02_c1m2.route` ersetzt (Abschnitt 11), die Route zählt keine Hilfe. Der Text darunter beschreibt den Zustand vorher.

1. **Lesende Befehle über Zustand, den ein Spieler nicht sieht.** `waitfor state "einsatz: C1M2 läuft"`, `"wurzelblende: aus"`, `"eingabe_frei: ja"` stehen in jeder Route (`kampagne-c1.txt:74-76`, `c1m2-sieg.txt:9-10`, `:14`); ihre Quelle ist `Engine::debug_state_text` (`engine/app/debug_engine.cpp:182-290` (Zeilen 231 und 278 für "einsatz" und "eingabe_frei")). Dazu `objectives`, `units`, `nodes`, `nearest`. Für einen Spieler sichtbar wären Texte und Widgets (`waitfor text`, `waitfor ui`).
2. **Koordinaten und Namen aus dem Wegnetz.** `order move 576,456`, `order attack label:2` (`c1m2-sieg.txt:24`, `31`): Beschriftungen der Wanzenlöcher und Weltpunkte kennt ein Spieler nicht als Zahl; er klickt auf die Karte (`click world:X,Y` ist vorhanden, `engine/app/debug_engine.cpp:336`).
3. **Skriptzähler als Wartebedingung.** `waitcmd "objectives" "c1m2_löcher: 4"` liest eine Skriptvariable (`c1m2-sieg.txt:56`); der Zieltext im HUD zeigt dieselbe Zahl.
4. **Kein Routenformat, kein Leser.** Es gibt nur Debug-Skripte; ein Test ohne Spieldaten, der alle Routen auf erlaubte Verben prüft, fehlt (Handbuch 30, "Keine Route kann schummeln").
5. **Kein `PLAY_FROM`/`PLAY_TO`, kein Stand nach jedem Abschnitt.** `kampagne-c1.txt` speichert einmal (`:131-170`).
6. **Keine `gap`-Zeilen:** Läuft ein Abschnitt nicht durch, endet das ganze Skript mit Exit 3 (`engine/app/debug_console.h:92`).
7. **Saat:** `--seed` ist da, aber Handbuch 30 nennt `-autopilot-seed` und ein Launcher-Feld; `--seed` steht im Launcher unter Developer (`engine/app/switch_table.cpp:41`). Keine Messung der Hilfen und Siege über mehrere Saaten im Werkzeug (nur von Hand: `docs/archiv/engine-welle-09.md:74`).
8. **Läufe in Sekunden:** `waitfor ... 6000` zählt Ticks (`c1m2-sieg.txt:9`), das passt; die Wachen von `tools/simtests.py` laufen in Sekunden (`TimeoutSec`, `simtests.py:20-25`).
9. **Lösungsweg und Durchspiel-Anleitung** (Aufbau nach silver) gab es nicht (heute: `docs/loesungsweg.md`).
10. **Spielerverben ohne Entsprechung im Autopiloten** (Befehle der Engine: `engine/mission/commands.h:21-30`; Sonderbefehle im HUD: `engine/ui/ingame/hud.h:143-148`): Benutzen und Besetzen von Geschützen und Türen, Minen (Engineer), Air Strike, Nuke und Nova-Bombe als Ziel, MISt-Snipe und Tarnung, Beacons und Transportsteine, Aufnehmen von Gegenständen (Dog Tags, MISt-Anzug). Vorhanden sind Auswahl, Marsch, Angriff, Folgen, Halten, Verhalten, Waffenwechsel, Formation sowie die HUD-Sonderbefehle Rückholung, Truck, Bounce, Bug aufnehmen.
11. **Ausrüstung (Stand 09.12. nach Abschnitt 14: Anzüge und Gegenstände wählbar, `item:NAME`; Pflichtausrüstung C1M5, C2M1, Kapitel 3 weiter ungeprüft):** Pflichtausrüstung verteilt nur `AutoSelect`; ob er in C1M5 das Fanggewehr, in C2M1 den Flammenwerfer, in C3 Nova-Bomben und MISt-Anzug richtig wählt, ist nicht belegt (`kampagne-c1.txt:57-65`, `docs/archiv/engine-welle-09.md:96`: die Besprechung C1M5 zeigt die Pflicht "1/1 Specimen Capture Weapon").
12. **Zufall des Gefechts:** nur Saat 5 und 6 gewinnen bis C1M6 (`docs/archiv/engine-welle-09.md:74`); Welle 10 verlangt mindestens drei Saaten aus 1 bis 13 (`docs/engine/architektur/entscheidungen.md:90`). Tödlich sind Hopper und Krieger im Nahkampf (`docs/archiv/engine-welle-09.md:119`).
13. **Sichtbar Fehlendes** (kein Hindernis für den Lauf, wohl aber für das Schaufenster): schwarzes Rückholboot in C1M6, fehlende Gesichter in den Zugseiten (`docs/archiv/engine-welle-09.md:120`).

## 5. Hilfenzähler

`engine/app/help_counter.h` zählt jede Art und jeden Text einmal:

| Art | Quelle | Beleg |
|---|---|---|
| fester Seed | `--seed N` | `engine/app/help_counter.cpp` (`add_from_command_line`) |
| Direktstart | `--mission`, `--sweep`, `--replay` | ebd. |
| Eingriff in Daten | `--platoon DATEI` | ebd. |
| Cheat | benutzter Entwicklerbefehl (`teleport`, `god`), erkannt an der Logzeile "Entwicklerbefehl: ..." (`engine/mission/autopilot.cpp:489`, `:515`) | `Engine::sync_cheats` |

`--dev` allein ist keine Hilfe. Ausgabe: Logzeile "Hilfen: n (...)" am Ende jedes Laufs mit Skript oder Schaufenster, Debug-Befehl `helps` (Liste), Einblendung im Schaufenster. Offen: Hilfen, die in Routen stecken (Abschnitt 4 Punkte 1 bis 3), und die Messung über mehrere Saaten.

## 6. Schaufenster (Handbuch 31)

Fertig und mit Unit-Tests belegt (`engine/tests/app/test_showcase.cpp`, `test_launcher.cpp`): Schalter mit einfachem und doppeltem Strich (Zeilen aus `showcase.ps1 -DryRun` als Testfall), Außenmaß in Pixeln (negative Lage erlaubt), Tempo 1 bis 128 und `max`, Tempotasten `+` und `-` (Zeichen, ohne Wiederholung, nicht mit Ton), Esc und Schließen beenden, alle anderen echten Eingaben fallen weg, Einblendung "Mission n" und Hilfen, am Ende "fertig, Hilfen: n" etwa 10 Sekunden (mit `-showcase-hold` nie), Launcher-Haken und -Felder unter Developer.

Gebaut, aber nicht sichtbar gefahren (Auftrag: nur trocken und per Unit-Test):

- Fenster auf der Kachel ohne Fokus (`Window::open` mit `WindowConfig::placed`, `SWP_NOACTIVATE`, `HWND_TOP`), `center()` bleibt aus; ein Klick holt den Fokus auf normalem Weg (das Fenster hat kein `WS_EX_NOACTIVATE`).
- Kein Vollbild, kein Alt+Enter (`activate = false`), kein Mausfang, `restta.ini` weder gelesen noch geschrieben, Spielstände in `<Benutzerordner>/showcase/` ohne `--settings`.

Bewusst offen:

- **Takt der Bildpause** (Handbuch 31: Pause ab dem Ende des Zeichnens, mindestens 7 ms und doppelt so lang wie das letzte Bild): die Rechnung steht in `showcase_frame_seconds`, die Verdrahtung gehört in `engine/app/loop.cpp` und `tick_runner.cpp` (Welle 10 in Integration, nicht angefasst).
- **Keine eigene Route:** `-showcase` ohne `--script` zeigt nur das Hauptmenü. In `showcase.json` des Playbooks gehört für stta ein Eintrag mit `"dash": "--"` und `--script <Route>` in die Argumente; `ready` bleibt `false`, bis eine Route vom Start bis zum Ende läuft.
- Die Einblendung trägt den Namen des Einsatzes aus der Szene; Schritte der Route setzt der Befehl `step TEXT` (nur ASCII, die Schrift liest cp1252).
- SDL2 (Linux) legt das Fenster wie bisher an; `placed` ist nur in `engine/platform/win32.cpp` umgesetzt.

## 7. Quellen für den Weg

Es gibt eine brauchbare Komplettlösung: das Walkthrough-PDF der Fan-Seite nightsolo.net (20 Einsätze, Training nicht behandelt), dazu deren Fan-FAQ und Tipps. GameFAQs (FAQ "Guide and Walkthrough" von Amika, laut Suchtreffer rund 250 KB), GameSpot, Fandom und Steam Workshop waren beim Abruf gesperrt (403, 402, 429), die YouTube-Listen ("Full Playthrough") nur als Treffer bekannt, nicht gelesen. Seiten auf der Sperrliste und web.archive.org wurden nicht aufgerufen. Die Zuordnung der 20 Einsatznummern des PDF auf die internen Namen ist eine Ableitung: Nr. 1 bis 6 = C1M2 bis C1M7, 7 bis 13 = C2M1 bis C2M7, 14 bis 20 = C3M1 bis C3M7. Sie passt zu den Zieltexten und Pflichtausrüstungen der Engine (C1M5 Fanggewehr `docs/archiv/engine-welle-09.md:96`, C2M1 Flammenwerfer `1359`, C1M7 Sigma Five `1342`), ist aber nicht für jeden Einsatz am Spiel geprüft. Die Stichpunkte sind Reihenfolge und Fakten, kein abgeschriebener Text.

- Quelle A: `https://www.nightsolo.net/games/stta/Walkthrough.pdf` (vollständig für C1M2 bis C3M7).
- Quelle B: `https://www.nightsolo.net/games/stta/faq.html` (Rückholung, Neuversuche, Freischaltungen, teilweise).
- Quelle C: `https://www.nightsolo.net/games/stta/tips.html` (Ausrüstung und Fallen, teilweise).

| Einsatz | Stichpunkte (Quelle) |
|---|---|
| C1M2 | Fünf Wanzenlöcher zerstören, danach ordnet DeSilva den Rückzug an; Plasma-Bug ignorieren oder mit Artillerie töten; Karte vor dem Rückzug räumen (mehr Erfahrung) (A, "Bughouse I") |
| C1M3 | Erst alle Bugs bis auf einen Plasma-Bug töten, dann Company J treffen (bringt einen Medic), danach etwa 3,5 Minuten bis zur Rückholzone; vorher speichern (A, "Bughouse II") |
| C1M4 | Trucks zum Flughafen eskortieren; Tanker-Bug mit eigenem Loch erst beschießen, wenn er ganz draußen ist; am Flughafen erst Warriors, dann das Loch; Trucks per Klick oder rotem HUD-Symbol starten und anhalten (A, "Paradise Lost") |
| C1M5 | Pflicht: Fanggewehr; Fort einnehmen, drei Cap Troopers an die Geschütze, Notruf im Norden (Tanker), dann einen fliegenden Bug fangen (Ziel markieren, Fangbefehl, anklicken); danach Rückholung (A, "Restore Hope") |
| C1M6 | Pflicht: Nuke Launcher, Fanggewehr, Combat Engineer; Chariot-Bug fangen, Colonel Owen am Whiskey Outpost holen, rund 16 Löcher beim Treffen: Tür schließen, Air Strike oder Geschütze; Rückholung wartet (A, "Royalty I") |
| C1M7 | Tunnelkarte ohne Nukes, drei Raketenwerfer, Scout-Rüstungen; DeSilva muss überleben; erst Ost zu den Spuckern über Strike Team Sigma Five, dann West; Zim geht mit dem gefangenen Brain Bug, dann Rückholung (A, "Royalty II") |
| C2M1 | Pflicht: zwei Cap Troopers, Flammenwerfer, zwei Nukes oder drei Raketenwerfer; drei Solargeneratoren schmelzen, Türen, Geschütze besetzen; vor Bishops Explosion draußen sein; danach endlose Warriors (A, "Black Ice"; Freischaltung Powerrüstung 2 in B) |
| C2M2 | Combat Engineer Pflicht; Ölfeld-Brände löschen, Rhinos auf Abstand, Pioniere zur Landefläche im Canyon, Air Strike auf den Brain Bug (A, "Desert Swarm") |
| C2M3 | Chameleons im Canyon, Spitter-Loch schnell ausschalten, Generator einschalten, Freiwilliger durch die Collection Duct schaltet den Schild ab, dann Flucht nach Süden (A, "Hydra") |
| C2M4 | Kein Air Strike; sechs Farmen mit je einem Beacon (Kamerastellen lösen nur Kommentare aus, keine Pflicht) (A, "Young Pioneers") |
| C2M5 | Medic und Engineer laut Anleitung, in den Daten steht `[mandatory]` leer; wenig Munition; östliches Tal meiden, Brücke bricht ein; Ziel Berg-Basis, am Ende ein Freiwilliger für das Selbstmordkommando (A, "Hell's Razor") |
| C2M6 | Drei Nukes, Medic, Engineer laut Anleitung (Daten: `[mandatory]` leer); MISt-Anzug aufnehmen, Snipe (Taste N) auf Brain Bugs, Vulkanausbruch (A, "Invisible Fist") |
| C2M7 | MIST ist nicht ausgeschlossen, keine Pflicht; Bugs nur aus Pillboxen; Wissenschaftler zur Landeplattform, Dog Tags, Brain Bug neben Holland per Snipe, sonst startet das Shuttle zerstört (A, "CLASSIFIED") |
| C3M1 | Nova-Bombe am markierten Punkt zünden, zurück zum Team, 20 Zombie-Trooper töten, 17 Trooper, MISt (A, "Recovery") |
| C3M2 | Vier Inseln, Transportsteine mit dem ganzen Team (Formation F6), Eiergelege per Air Strike, MISt getarnt auf die Mittelinsel, drei Brain Bugs (A, "Heaven's Gate") |
| C3M3 | Cheng am Landeplatz, Tech Engineers retten, Eiergelege per Air Strike, Schule: Trucks wie in C1M4, danach Zwei-Minuten-Grenze (A, "Mindsnare") |
| C3M4 | Royal Warriors fliegen an, sechs Plasma-Bugs, Brain Bugs per Snipe, danach den Consort-Bug begleiten, nicht töten (A, "Xenocide I") |
| C3M5 | Keine Nukes; dem Consort folgen, am Hügel töten, dann schnell zur Rückholung (A, "Xenocide II") |
| C3M6 | Zwei MISt, zwei Nukes, zehn Minuten; Team in zwei Squads, alle Plasma- und Brain-Bugs (A, "Xenocide III") |
| C3M7 | MISt, Medic, Engineer, mindestens sechs Nova-Bomben, 60 Minuten; durch den Tunnel, Königin, Bomben einzeln an den Markierungen, Ambrose-Teleporter (A, "Xenocide IV") |
| ENDGAME | Laut A nur die Endsequenz, wie ein normaler Einsatz geladen; keine weitere Quelle gefunden. Die Szene ist eine Skriptsequenz (`endseq.SSE`), danach läuft die Namensliste (Handler `0x4ecc50`); "THE END" ist der Story-Text von `missions/endgame/missiontext.eng` auf der Übersicht |
| Training C1M1A bis D | Keine Quelle (A sagt, die Tutorials würden nicht behandelt) |

## 8. Aufgabenliste für die nächste Welle (priorisiert)

Aufwand: S = unter einem halben Tag eines Agenten, M = bis zwei Tage, L = mehrere Tage oder mehrere Pakete.

1. **ERLEDIGT (d235dc1, Abschnitt 9)** Routenformat und Leser (`tests/playthrough/NN_name.route`, nur Spielerverben, Test ohne Spieldaten, `gap`-Zeilen, `PLAY_FROM`/`PLAY_TO`, Stand nach jedem Abschnitt speichern und laden). Grundlage für alles Weitere. M.
2. **ERLEDIGT (da9bf60, Abschnitt 11)** Informationshilfen ersetzen und zählen: `waitfor state ...` durch sichtbare Texte und Widgets, Löcher und Ziele per `click world:X,Y,Z` statt `label:N`, Zählstand aus dem Zieltext statt `waitcmd "objectives"`; der Leser zählt, was er nicht ersetzen kann, in den Hilfenzähler. `02_c1m2.route` läuft vom Menü bis zur Übersicht vor C1M3 mit 0 Hilfen der Route, 80 von 80 Saaten. M.
3. **Wellen-10-Stand integrieren und neu messen** (C1 mit mindestens drei Saaten, C1M7, Gefechtstest `run_fight`): Voraussetzung für Routen jenseits C1M6, läuft bei einem anderen Agenten. L (nicht hier).
4. **ERLEDIGT (8f6c146, b093cdd, Abschnitt 10)** Saat-Messung: `-autopilot-seed` (Engine, `tools/autopilot.py`, Launcher-Feld), Messwerkzeug für Siege und Hilfen über mehrere Saaten (Handbuch 30). S bis M.
5. **ERLEDIGT (8e87720, Abschnitt 12)** Kette vom Programmstart: Messwerkzeug startet den Launcher mit `-play` (`tools/autopilot.py --via-launcher`), dann Hauptmenü, neue Kampagne (Feld `0x19` durch `click field:2` ersetzt), Zug anlegen, eigene Ausrüstungswahl (Verben vorhanden, in `02_c1m2` benutzt). M.
6. **TEILWEISE ERLEDIGT (Abschnitt 14)** Verben für Spezialaktionen (Benutzen und Besetzen, Heilen, Minen und Reparatur, Air Strike, Nuke und Nova-Bombe, MISt-Snipe und Tarnung, Beacons, Transportstein, Aufnehmen) mit der Taste oder dem Klick des Spielers: Verben und Übersetzung stehen (18 Verben, Tastenkombinationen im Debug-Befehl `key`, Umschalttaste im Debug-Befehl `click`). Die Wirkung fehlt in der Engine fast überall (außer Heilen und Reparatur werden Sonderbefehle keiner Einheit angeboten und niemand liest ihr Ereignis, Nova-Bombe nicht verdrahtet; Taste, Zeigermodus und Ereignis stehen); das sind Aufgaben der Engine, keine der Route. L.
7. **Ausrüstungsseite prüfen:** `AutoSelect` und Pflichtausrüstung je Einsatz (Fanggewehr C1M5, Flammenwerfer C2M1, Nova-Bomben und MISt in Kapitel 3) gegen die Besprechungen aller Einsätze. M.
8. **Routen C2M1 bis C2M7** aus Walkthrough und Skripten, mit den Verben aus Punkt 6; Wanzenlöcher nach Datei-id (Welle 10, `w10-c2`). L.
9. **Routen C3M1 bis C3M7**, dazu C3M3 und die Nova-Bombe (C3M1, C3M7) im echten Lauf. L.
10. **ERLEDIGT (#3547, Abschnitt ENDGAME in `docs/engine.md`) ENDGAME und Abspann:** Klasse 0x1d gelesen und umgesetzt (`engine/mission/scripts/endgame.*`, Anzeige `ui/ingame/end_view.*`); der Abspann ist kein Film, es braucht keinen Dekoder. Route `22_ende.route` (als `gap`, solange C3M7 nicht gespielt wird). Namen der Mitwirkenden stehen nur in der Exe und sind nicht im Repo (die Liste zeigt Überschriften, Zeilen der Namen bleiben leer). S.
11. **ERLEDIGT als Entscheidung (52f7ef4, Abschnitt 13)** Training C1M1B bis D als Routen (oder Entscheidung, dass die Strecke bei C1M2 beginnt): Die Strecke beginnt bei C1M2, das Training ist optional; der Menüweg steht als Route in `tests/playthrough/training/`. Routen für C1M1A bis D bis zum Sieg fehlen (Aufwand in Abschnitt 13). S bis M.
12. **Schaufenster abrunden:** Bildpause in `loop`/`tick_runner` nach der Regel aus Handbuch 31, sichtbare Probe von Fokus, Klick und Esc, Eintrag `stta` in `showcase.json` (mit `"dash": "--"`) und Hinweis in den Eingang des Playbooks, sobald eine Route ganz läuft; schwarzes Rückholboot und fehlende Gesichter beheben. M.
