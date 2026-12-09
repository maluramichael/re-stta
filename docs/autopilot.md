# Autopilot "vom Start bis zum Ende": Lückenanalyse (#3547)

Ziel nach Handbuch 30: ein Lauf vom Programmstart (Launcher, Hauptmenü, Zug anlegen, Besprechung, Einsatzwahl) durch alle Einsätze der Kampagne (C1M1 bis C1M7, Kapitel 2 und 3) bis zum Abspann, **nur mit Befehlen, die ein Spieler hat**. Jede verbliebene Hilfe wird gezählt (`engine/app/help_counter.h`), Ziel null.

Stand der Analyse: `master` bei `7975c38` (Engine, Wellen 1 bis 9 und Vorbereitung Welle 10). Welle 10 liegt noch nicht auf `master` (ihre Integration läuft getrennt); was sie ändert, ist hier **nicht** belegt und steht nur als Abhängigkeit in der Aufgabenliste. Belegt heißt: gelesen in der genannten Datei und Zeile oder in `docs/engine.md`, ein Lauf ist nicht neu gefahren worden (kein Spielstart in dieser Arbeit).

## 1. Was heute vorhanden ist

| Baustein | Beleg | Was er kann | Grenze |
|---|---|---|---|
| Debug-Skripte `--script`, Live-Kanal `--debug-dir` | `engine/app/command_line.h:49-52`, `engine/app/debug_console.h:5-16` | Befehle Zeile für Zeile, Exit-Code 3 bei Fehler, 4 bei vorzeitigem Ende (`debug_console.h:92-93`) | Eigene Befehlssprache, kein Routenformat; Ablaufsteuerung `repeat`, `while`, `if` (`engine/core/debug_script.h:6`) |
| Eingaben | `engine/app/debug_console.h:22` | `click` (Name des Widgets oder Punkt), `drag`, `key`; zählen in Ticks | `click ExitDebrief` löst den Namen des Widgets aus dem Widget-Baum auf; ein Spieler sieht die Fläche, nicht den Namen |
| Spielerbefehle im Einsatz | `engine/mission/autopilot.h:10-36` | `select` (team, leader, unit:ID, label:NAME, squad:N, special), `order move\|attack\|follow\|stop\|hold\|behaviour\|weapon\|formation`, `team`, `nearest`, `waitcmd` | Erzeugt genau die `mission::Command` der Oberfläche (`engine/mission/commands.h:21-30`: Move, Attack, Stop, Hold, Follow, Behaviour, Weapon) |
| Entwicklerbefehle | `engine/mission/autopilot.h:31-34` | `teleport`, `god` nur mit `--dev`, jede Benutzung ins Log | Zählt als Cheat im Hilfenzähler, kein Abnahmelauf |
| Speed-Modus | `engine/app/command_line.h:86-92`, `engine/app/speed.h:1-12` | `--speed N`, `--headless`, Skript je Tick, feste Saat `--seed` | Der kopflose Lauf ist die Referenz; ein ganzer Einsatz dauert Sekunden (C1M2: 597 s Spielzeit in 4 s, `docs/engine.md:1314`) |
| Direktstart | `engine/app/command_line.h:55-64`, `98` | `--mission NAME`, `--platoon DATEI` | Beides sind Hilfen (Zug und Einsatzwahl am Menü vorbei) |
| Abnahmeskripte je Einsatz | `tools/restta-scripts/c1m1a-sieg.txt` bis `c1m7-sieg.txt` | Siege im Direktstart (siehe Abschnitt 3) | Die Köpfe von `c1m5-sieg.txt:1` ("NICHT gewonnen") und `c1m7-sieg.txt:1` ("NICHT gewinnbar", Tunneldecke) nennen einen älteren Stand; es gilt `docs/engine.md:1315` bzw. `1359` |
| Kampagnenlauf | `tools/restta-scripts/kampagne-c1.txt`, `tools/compose_kampagne.py:1-12`, `tools/restta-scripts/kampagne-c1-sieg.txt` | Neue Kampagne vom Hauptmenü, C1M2 bis C1M6 nacheinander gewonnen, Speichern und Laden nach C1M3, Besprechung C1M7 (`docs/engine.md:1315`) | Nur mit den Saaten 5 und 6 bis C1M6, andere Saaten enden bei C1M4 oder C1M5 (`docs/engine.md:1315`); C1M7 offen (`docs/engine.md:1359`) |
| Prüfläufe | `tools/simtests.ps1:5-25` | Alle Skripte mit `--headless` im Kopf, Vergleichsläufe über `simhash` | Kein Lauf über mehrere Saaten, keine Hilfenmessung |
| Gefechtstest ohne Fenster | `engine/app/mission_harness.h:1-16`, `engine/app/mission_harness.cpp:6-9` | Auf `master` nur ein Platzhalter: `run_fight` liefert "nicht umgesetzt" | Umsetzung `w10-gefecht-test` liegt in Welle 10 (nicht integriert) |
| Skripte der Einsätze | `engine/mission/scripts/` (C1M1A bis C3M7), Tests `engine/tests/mission/test_c*.cpp` | Jeder Einsatz außer ENDGAME hat ein Skript und einen Sieg im Unit-Test (Tabelle in Abschnitt 3) | Die Tests spielen Ereignisse ein, keine Spielerbefehle |
| Hilfenzähler | `engine/app/help_counter.h`, `engine/tests/app/test_help_counter.cpp` | Fester Seed, Direktstart, Eingriff in Daten, benutzter Cheat; Log am Ende ("Hilfen: n"), Befehl `helps` | Zählt nur, was die Startschalter und `--dev` bedeuten (Abschnitt 5) |
| Schaufenster | `engine/app/showcase.h`, `engine/tests/app/test_showcase.cpp` | `-showcase`, `-showcase-window`, `-showcase-speed`, `-showcase-sound`, `-showcase-hold`, Einblendung, Selbstende, Befehl `step` | Nicht sichtbar gefahren; es hat noch keine eigene Route (Abschnitt 6) |

## 2. Die Kette vom Programmstart bis zum Abspann

| Schritt | Heute | Beleg | Lücke |
|---|---|---|---|
| Launcher starten, Spiel starten | Der Launcher legt `restta.exe` an (Knopf Play, `-play`); Schalter des Laufs stehen im Launcher | `engine/launcher/launcher.cpp:208` (`play`), `:240` (`CreateProcessA`), `:56` (`kEngineExe`) | Kein Test startet den Launcher und die Engine nacheinander; die Route beginnt in der Engine |
| Intro-Filme | Fallen weg: kein Indeo-5-Dekoder (Entscheidung 13.26) | `docs/engine.md:1465`, `README.md:72` | Kein Schritt nötig; die Engine zeigt kein Video. Der Abspann ist **kein Film** (die Exe kennt nur drei Pfade mit ".avi", `fmv/` hat nur diese drei): Endsequenz und Namensliste laufen in der Engine (Abschnitt ENDGAME in `docs/engine.md`) |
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
| C1M1A (Training) | `c1m1a-sieg.txt`, nur `click`, `drag`, `key`: gewonnen, Exit 0 (`docs/engine.md:1318`, `c1m1a-sieg.txt:1-7`) | 2 (Seed, Direktstart) | Menüweg nur mit `training-weg.txt` (`training-weg.txt:1-6`); ob Training zur Strecke gehört, ist zu entscheiden |
| C1M1B, C1M1C, C1M1D (Training) | Skripte vorhanden, Sieg nur im Unit-Test (`engine/tests/mission/test_c1m1b.cpp:209`, `test_c1m1c.cpp:303`, `test_c1m1d.cpp:217`), keine Route | n/a | Route fehlt; C1M1B braucht die richtige Waffe je Ziel, C1M1D Formationstasten (`test_c1m1b.cpp:312`) |
| C1M2 | `c1m2-sieg.txt` gewonnen mit Saat 1, 12 Soldaten (3 tot), 597,3 s (`docs/engine.md:1314`, `1381`) | 2, im Kampagnenlauf 1 | `order attack label:N` und `order move X,Y` mit Zahlen aus dem Wegnetz (`c1m2-sieg.txt:24`, `31`), Zählstand aus `waitcmd "objectives" "c1m2_löcher: 4"` (`c1m2-sieg.txt:56`); Ruf des Rückholboots über `click command_14` (`:222`) |
| C1M3 | gewonnen im Direktstart (`docs/engine.md:1316`), im Kampagnenlauf mit Saat 5 und 6 (`:1315`) | wie C1M2 | Verwundete wecken und Einsteigen als Wiederholung des Befehls im Skript (`docs/engine.md:1351`); Medic und Heilen (H, laut Walkthrough) ohne Verb |
| C1M4 | Truck-Eskorte gewonnen (`docs/engine.md:1316`); im Direktstart endet das Skript mit Exit 3 in Zeile 66 (`docs/engine.md:1437`) | wie C1M2 | Truck an und aus ist ein Klick auf den Knopf im HUD (`engine/ui/ingame/hud.h:143-148`), im Skript als Marke gelöst; Fehler des Direktstart-Skripts in Welle 10 zugewiesen |
| C1M5 | mit dem Zug der Installation verliert der Leutnant an Hopper, mit dem Kampagnenzug gewonnen (`docs/engine.md:1316`) | wie C1M2 | Fanggewehr über `order weapon 2` (`docs/engine.md:1350`); Geschütze besetzen (Cap Troopers) und Fangablauf (Zielbug markieren, dann klicken) ohne Verb |
| C1M6 | gewonnen im Direktstart und Kampagne (`docs/engine.md:1315-1316`) | wie C1M2 | Owen retten, Tür schließen, Minen des Combat Engineers, Fangen des Chariot-Bugs: kein Verb für Tür, Mine, Reparatur |
| C1M7 | **nicht gewonnen**: Team bleibt bei den Spuckern vor Sigma 5 hängen, Gewehre leer, Weg zum Depot misslang (`docs/engine.md:1359`); Skript 647 Zeilen, Test bis Sieg im Unit-Test (`engine/tests/mission/test_c1m7.cpp:389`) | n/a | Welle 10, Paket `w10-c1m7` (`docs/engine.md:1395`); Nachladen am Depot ist eine Bewegung, Spucker sind Gegner |
| C2M1 | Skript und Sieg im Unit-Test (`engine/tests/mission/test_c2m1.cpp:112`); keine Route, nie im echten Lauf | n/a | Flammenwerfer als Pflichtausrüstung der Besprechung (`docs/engine.md:1359`), Solargeneratoren schmelzen, Geschütze besetzen, Tür schließen: Verben fehlen; Wanzenlöcher nach Datei-id (`docs/engine.md:1362`) |
| C2M2 | Unit-Test `test_c2m2.cpp:91`; keine Route | n/a | Feuer löschen durch den Engineer, Rettung der Pioniere zur Landefläche |
| C2M3 | Unit-Test `test_c2m3.cpp:74`; keine Route | n/a | Selbstmordkommando durch die Leitung, Minen, Air Strike |
| C2M4 | Unit-Test `test_c2m4.cpp:198`; keine Route | n/a | Beacons auf sechs Farmen aktivieren, kein Air Strike, Kamera-Icons |
| C2M5 | Unit-Test `test_c2m5.cpp:86`; keine Route | n/a | Freiwilliger für das Selbstmordkommando, Medic, Engineer |
| C2M6 | Unit-Test `test_c2m6.cpp:88`; keine Route | n/a | MISt-Anzug aufnehmen und Snipe (Taste N), Tarnung |
| C2M7 | Unit-Test `test_c2m7.cpp:72`; keine Route | n/a | MISt-Snipe auf den Brain Bug, Wissenschaftler eskortieren, Dog Tags einsammeln |
| C3M1 | Unit-Test `test_c3m1.cpp:85`; keine Route | n/a | Nova-Bombe zünden (Nova-Bombe nicht umgesetzt, `docs/engine.md:1362`), 20 Zombie-Trooper |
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
7. **Saat:** `--seed` ist da, aber Handbuch 30 nennt `-autopilot-seed` und ein Launcher-Feld; `--seed` steht im Launcher unter Developer (`engine/app/switch_table.cpp:41`). Keine Messung der Hilfen und Siege über mehrere Saaten im Werkzeug (nur von Hand: `docs/engine.md:1315`).
8. **Läufe in Sekunden:** `waitfor ... 6000` zählt Ticks (`c1m2-sieg.txt:9`), das passt; die Wachen von `tools/simtests.ps1` laufen in Sekunden (`TimeoutSec`, `simtests.ps1:20-25`).
9. **`docs/loesungsweg.md` und `docs/durchspielen.md`** (Aufbau nach silver) gibt es nicht.
10. **Spielerverben ohne Entsprechung im Autopiloten** (Befehle der Engine: `engine/mission/commands.h:21-30`; Sonderbefehle im HUD: `engine/ui/ingame/hud.h:143-148`): Benutzen und Besetzen von Geschützen und Türen, Heilen (Medic), Minen und Reparatur (Engineer), Air Strike, Nuke und Nova-Bombe als Ziel, MISt-Snipe und Tarnung, Beacons und Transportsteine, Aufnehmen von Gegenständen (Dog Tags, MISt-Anzug). Vorhanden sind Auswahl, Marsch, Angriff, Folgen, Halten, Verhalten, Waffenwechsel, Formation sowie die HUD-Sonderbefehle Rückholung, Truck, Bounce, Bug aufnehmen.
11. **Ausrüstung (Stand 09.12. nach Abschnitt 14: Anzüge und Gegenstände wählbar, `item:NAME`; Pflichtausrüstung C1M5, C2M1, Kapitel 3 weiter ungeprüft):** Pflichtausrüstung verteilt nur `AutoSelect`; ob er in C1M5 das Fanggewehr, in C2M1 den Flammenwerfer, in C3 Nova-Bomben und MISt-Anzug richtig wählt, ist nicht belegt (`kampagne-c1.txt:57-65`, `docs/engine.md:1337`: die Besprechung C1M5 zeigt die Pflicht "1/1 Specimen Capture Weapon").
12. **Zufall des Gefechts:** nur Saat 5 und 6 gewinnen bis C1M6 (`docs/engine.md:1315`); Welle 10 verlangt mindestens drei Saaten aus 1 bis 13 (`docs/engine/architektur.md:410`). Tödlich sind Hopper und Krieger im Nahkampf (`docs/engine.md:1360`).
13. **Sichtbar Fehlendes** (kein Hindernis für den Lauf, wohl aber für das Schaufenster): schwarzes Rückholboot in C1M6, fehlende Gesichter in den Zugseiten (`docs/engine.md:1361`).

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

Es gibt eine brauchbare Komplettlösung: das Walkthrough-PDF der Fan-Seite nightsolo.net (20 Einsätze, Training nicht behandelt), dazu deren Fan-FAQ und Tipps. GameFAQs (FAQ "Guide and Walkthrough" von Amika, laut Suchtreffer rund 250 KB), GameSpot, Fandom und Steam Workshop waren beim Abruf gesperrt (403, 402, 429), die YouTube-Listen ("Full Playthrough") nur als Treffer bekannt, nicht gelesen. Seiten auf der Sperrliste und web.archive.org wurden nicht aufgerufen. Die Zuordnung der 20 Einsatznummern des PDF auf die internen Namen ist eine Ableitung: Nr. 1 bis 6 = C1M2 bis C1M7, 7 bis 13 = C2M1 bis C2M7, 14 bis 20 = C3M1 bis C3M7. Sie passt zu den Zieltexten und Pflichtausrüstungen der Engine (C1M5 Fanggewehr `docs/engine.md:1337`, C2M1 Flammenwerfer `1359`, C1M7 Sigma Five `1342`), ist aber nicht für jeden Einsatz am Spiel geprüft. Die Stichpunkte sind Reihenfolge und Fakten, kein abgeschriebener Text.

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
4. **ERLEDIGT (8f6c146, b093cdd, Abschnitt 10)** Saat-Messung: `-autopilot-seed` (Engine, `tools/autopilot.ps1`, Launcher-Feld), Messwerkzeug für Siege und Hilfen über mehrere Saaten (Handbuch 30). S bis M.
5. **ERLEDIGT (8e87720, Abschnitt 12)** Kette vom Programmstart: Messwerkzeug startet den Launcher mit `-play` (`tools/autopilot.py --via-launcher`), dann Hauptmenü, neue Kampagne (Feld `0x19` durch `click field:2` ersetzt), Zug anlegen, eigene Ausrüstungswahl (Verben vorhanden, in `02_c1m2` benutzt). M.
6. **TEILWEISE ERLEDIGT (Abschnitt 14)** Verben für Spezialaktionen (Benutzen und Besetzen, Heilen, Minen und Reparatur, Air Strike, Nuke und Nova-Bombe, MISt-Snipe und Tarnung, Beacons, Transportstein, Aufnehmen) mit der Taste oder dem Klick des Spielers: Verben und Übersetzung stehen (18 Verben, Tastenkombinationen im Debug-Befehl `key`, Umschalttaste im Debug-Befehl `click`). Die Wirkung fehlt in der Engine fast überall (Sonderbefehle werden keiner Einheit angeboten, niemand liest das Ereignis, keine Heilung, Nova-Bombe nicht verdrahtet; Taste, Zeigermodus und Ereignis stehen); das sind Aufgaben der Engine, keine der Route. L.
7. **Ausrüstungsseite prüfen:** `AutoSelect` und Pflichtausrüstung je Einsatz (Fanggewehr C1M5, Flammenwerfer C2M1, Nova-Bomben und MISt in Kapitel 3) gegen die Besprechungen aller Einsätze. M.
8. **Routen C2M1 bis C2M7** aus Walkthrough und Skripten, mit den Verben aus Punkt 6; Wanzenlöcher nach Datei-id (Welle 10, `w10-c2`). L.
9. **Routen C3M1 bis C3M7**, dazu C3M3 und die Nova-Bombe (C3M1, C3M7) im echten Lauf. L.
10. **ERLEDIGT (#3547, Abschnitt ENDGAME in `docs/engine.md`) ENDGAME und Abspann:** Klasse 0x1d gelesen und umgesetzt (`engine/mission/scripts/endgame.*`, Anzeige `ui/ingame/end_view.*`); der Abspann ist kein Film, es braucht keinen Dekoder. Route `22_ende.route` (als `gap`, solange C3M7 nicht gespielt wird). Namen der Mitwirkenden stehen nur in der Exe und sind nicht im Repo (die Liste zeigt Überschriften, Zeilen der Namen bleiben leer). S.
11. **ERLEDIGT als Entscheidung (52f7ef4, Abschnitt 13)** Training C1M1B bis D als Routen (oder Entscheidung, dass die Strecke bei C1M2 beginnt): Die Strecke beginnt bei C1M2, das Training ist optional; der Menüweg steht als Route in `tests/playthrough/training/`. Routen für C1M1A bis D bis zum Sieg fehlen (Aufwand in Abschnitt 13). S bis M.
12. **Schaufenster abrunden:** Bildpause in `loop`/`tick_runner` nach der Regel aus Handbuch 31, sichtbare Probe von Fokus, Klick und Esc, Eintrag `stta` in `showcase.json` (mit `"dash": "--"`) und Hinweis in den Eingang des Playbooks, sobald eine Route ganz läuft; schwarzes Rückholboot und fehlende Gesichter beheben. M.

## 9. Routenformat und Leser (Aufgabe 1)

Umgesetzt in `engine/app/route.h`, `route.cpp`, `route_verbs.cpp` (Leser, plattformfrei) und `route_host.cpp` (Dateien und Umgebung); die Engine hängt den Leser vor die Debug-Schnittstelle (`Engine::open_debug`, `app/debug_engine.cpp`): `--script` nimmt statt einer Skriptdatei eine Route (Datei `.route` oder Ordner), der Leser übersetzt sie in das Debug-Skript, das die Engine abarbeitet. Es gibt keinen zweiten Weg in die Spiellogik, die Debug-Schnittstelle selbst blieb unverändert (`DebugConsole::Config` nimmt das Skript als Text, `script_error` lässt den Start scheitern).

```sh
restta.exe nomovies --data <Spielordner> --settings <Temp>/restta.ini --background --nosound --headless --speed 0 \
           --seed 1 --script tests/playthrough                   # alle Abschnitte
RESTTA_PLAY_FROM=02 RESTTA_PLAY_TO=02_c1m2 restta.exe ...        # Teilstrecke
RESTTA_PLAY_PROBE_GAPS=1 restta.exe ...                          # Lücken proben
```

**Dateien:** `tests/playthrough/NN_name.route` (zwei Ziffern, Kleinbuchstaben), je Abschnitt eine, zur Laufzeit gelesen, gespielt wird nach dem Namen. Jeder Abschnitt beginnt und endet in der Kampagnenübersicht (Knopf `c5` zur Besprechung, `c4` zum Speichern). Heute: `01_menue` (Hauptmenü, neue Kampagne, Leutnant benennen) und `02_c1m2` (Besprechung, Zug, Einsatz bis zum Sieg, Nachbesprechung). Quellen: `kampagne-c1.txt` und `c1m2-sieg.txt`, Namen der Widgets von dort. Stand 09.12.2026: beide Routen sind gefahren (Abschnitt 11), die erste Fassung (aus den Skripten übersetzt, mit `gap` ab dem ersten Marsch) ist ersetzt.

**Verben** (Zeile, `#` Kommentar, Wörter wie `debug::parse_line`):

| Route | Debug-Befehl | Bemerkung |
|---|---|---|
| `click NAME\|X,Y\|world:X,Y[,Z]\|unit:NAME\|field:N [right]` | `click ...` | Widgets der Oberfläche und der HUD-Leiste (`command_N`, `form_N`, `weapon_N`) nach Name; `unit:` nur mit dem Namen der Figur; `field:N` das N-te Eingabefeld des Bildschirms (Abschnitt 12); `world:` mit Z klickt die Mitte eines Ziels (Abschnitt 11) |
| `drag A B [left\|right] [SCHRITTE]` | `drag ...` | Anfang und Ende sind Punkte |
| `key NAME [TICKS]`, `type "TEXT"` | `key ...` | Namen wie `--key` (geprüft mit `key_from_name`); `type` nur Buchstaben, Ziffern, Leerzeichen |
| `select team\|leader\|special\|rifles\|squad:N` | `select ...` | Auswahl wie im HUD |
| `move X,Y [F]`, `attack X,Y`, `formation N`, `behaviour W`, `weapon 1\|2`, `hold`, `stop` | `order ...` | Befehle des Spielers an die Auswahl, Weltpunkt in m |
| `wait N`, `waitfor text "X" [T]`, `waitfor ui NAME [T]` | wie gleichnamig | Warten auf Sichtbares |
| `expect log "X" [T]` | `waitfor log ...` | Prüfung am Ende eines Abschnitts, keine Hilfe |
| `step TEXT`, `shot PFAD`, `echo TEXT` | wie gleichnamig | Beschriftung des Schaufensters, Bild, Ausgabe |
| `save off`, `gap MELDUNG` | (Leser) | siehe unten |

**Abgewiesen** (Fehler mit `Abschnitt:Zeile`, die Engine startet dann nicht, Exit 1): alle übrigen Verben, mit Grund in der Meldung. Namentlich `state`, `units`, `objectives`, `nodes`, `team`, `nearest`, `ui`, `texts`, `order`, `teleport`, `god`, `give`, `set`, `waitcmd`, `quit` und die Ablaufsteuerung `repeat`, `while`, `if`, `else`, `end` (über `if cmd "state" ...` ließe sich jede Abfrage einschmuggeln). Verbotene Argumente in erlaubten Verben: `label:N` und `unit:ID` als Ziel, Kennungen statt Namen bei `unit:`, `select unit:...`, unbekannte Tasten, Formationen über 7. Test: `engine/tests/app/test_route.cpp` (jedes Verb, jeder verbotene Fall, Zählung).

**Als Hilfe gezählt** (`HelpKind::Insight`, "Zustandswissen", **je Zeile eine**, der Text nennt `Abschnitt:Zeile`; ohne die Zeilenangabe würden 50 gleiche Wartezeilen zu einer Hilfe): `waitfor state` und `waitfor log` (Zustand bzw. Log statt Bild), `click` mit Kennung statt Name (ein Eingabefeld ist `click field:N`, keine Hilfe), `attack nearest:bug|bughole|structure` (Zielsuche im Programm statt Klick auf das Ziel). Der Einstieg mit `RESTTA_PLAY_FROM` zählt als Direktstart. Die Hilfen der gespielten Zeilen kommen beim Start in den Zähler des Laufs (`helps`, Logzeile "Hilfen: n" am Ende, Einblendung des Schaufensters). `01_menue` und `02_c1m2` zählen keine (`click 0x19` ist seit Abschnitt 12 `click field:2`) (seit Abschnitt 11 ohne `gap`; die Probe der Lücken ist dort nicht mehr nötig).

**Lücken:** `gap MELDUNG` in einer Route: der Abschnitt endet dort. Der Leser übersetzt zu `echo "route: gap NAME: MELDUNG"` und `quit 20`; der Lauf endet mit Exit 20 und gilt als grün, die Lücke steht im Bericht (Logzeile "Route: endet an der Lücke ..." beim Start, Marke `route: gap` in `debug_out.txt`). Alle Abschnitte dahinter laufen nicht (ihr Stand fehlt), nach einer Lücke wird kein Spielstand abgelegt. Zeilen hinter `gap` im selben Abschnitt sind die **Probe**: sie werden gelesen und geprüft, aber nur mit `RESTTA_PLAY_PROBE_GAPS=1` gespielt. Läuft der Abschnitt dann durch, endet der Lauf mit Exit 21 (rot: Zeile `gap` entfernen). Eine Probe braucht eine Prüfung am Ende (`expect log`), sonst bestünde sie immer; ohne Zeilen hinter `gap` gibt es keine Probe. **Offen:** Handbuch 30 verlangt auch Rot, wenn sich die Meldung der Lücke ändert; der Leser kennt die Fehlermeldung der Engine nicht, vergleichen müsste das Messwerkzeug. Exit-Codes: 3 und 4 gehören der Debug-Schnittstelle (Fehler, vorzeitiges Ende), 5 und 6 `--sweep`, 124 dem Testrahmen; 20 und 21 sind frei (`route::kExitGap`, `kExitGapClosed`).

**Spielstand nach jedem Abschnitt:** nach jedem Abschnitt außer dem letzten der ganzen Strecke und außer einer Lücke legt der Lauf in der Übersicht einen Spielstand ab und lädt ihn sofort wieder (Knöpfe wie `kampagne-c1.txt`: `c4`, `LS_n`, Name `S<NN>` über Tasten, `LS_SAVE_OK`, `c6`, `LoadGame`, `LS_n`, `LS_LOAD_OK`, `c5`). Der Platz `LS_n` dreht sich nach der Nummer des Abschnitts über zehn Plätze (`route::save_slot`). `save off` lässt den Block weg. **Nicht verifiziert:** der Block ist aus dem Skript übersetzt (dort einmal nach C1M3 gefahren); ob `c4` in der Übersicht vor C1M2 aktiv ist, folgt nur aus `ui/frontend/campaign.cpp:317` (nur im Training gesperrt); das Speichern auf einen belegten Platz ist nie gefahren (eine Rückfrage ist möglich).

**Einstieg:** `RESTTA_PLAY_FROM=<Abschnitt>` (Nummer `2` oder `02`, Name `02_c1m2` oder Titel `c1m2`) und `RESTTA_PLAY_TO` wählen eine Teilstrecke; die Namen werden in allen Routen geprüft, auch außerhalb der Strecke. Der Einstieg lädt über Hauptmenü und `LoadGame` den Platz, den der Vorgänger belegt hat. Er braucht darum den Spielstand eines früheren Laufs im selben `--settings`-Ordner (dort liegen die Spielstände, Handbuch 18) und gelingt nur für einen Vorgänger unter den letzten zehn Ablagen. Weil er eine Abkürzung ist, zählt er als Hilfe.

**Trockenübersetzung ohne Spiel:** `RESTTA_ROUTE_DUMP=<Datei> build/Release/restta_tests.exe Trockenübersetzung` schreibt das übersetzte Skript (mit `RESTTA_PLAY_FROM`, `_TO`, `_PROBE_GAPS` wie im Spiel) und nennt Abschnitte, Hilfen und Lücke auf stderr. `engine/tests/app/test_route_files.cpp` liest alle Dateien unter `tests/playthrough/` (auch in der CI, der Ordner kommt aus dem Pfad der Datei oder `RESTTA_PLAYTHROUGH`), scheitert bei leerem Ordner und prüft jede Datei einzeln, alle zusammen (mit und ohne Probe) und jeden Abschnitt als Einstieg.

**Noch offen (Aufgabe 1):** Ausgabe von Figuren, Ausgängen und Rucksack bei einem Hänger (Handbuch 30; die Debug-Schnittstelle bricht bei Fehlern ab, ohne einen Haken dafür); die vorhandenen Skripte `c1m2-sieg.txt` usw. sind nicht umgestellt; Routen jenseits C1M2 fehlen (Aufgaben 8, 9, 11).

## 10. Saat-Messung (Aufgabe 4)

Handbuch 30: die Routen waren in anderen Projekten unbemerkt an einen Startwert angepasst, die Zahl der Hilfen schwankt je Startwert (59 bis 125 in einem Abschnitt); vor einer Änderung an Zufall oder Regeln mit mehreren Startwerten messen, nicht mit einem.

**Schalter:** `-autopilot-seed N` (auch `--autopilot-seed N`, N von 0 bis 4294967295; `engine/app/command_line.cpp`, `switch_table.cpp`). Er setzt dieselbe Saat wie `--seed` (`CommandLine::seed`, damit gilt sie für jeden Einsatz und für neue Züge, `mission_seed`, `FrontEndHost::random_seed`), das Verhalten von `--seed` ist unverändert. Sind beide da, gilt `--seed` (Reihenfolge egal), bei verschiedenen Werten steht eine Warnung im Log. Launcher: Feld "Autopilot seed" unter Developer (kommt mit der Zeile in `switch_table` von selbst, Test aus Handbuch 11); `prefill` nimmt auch die Schreibweise mit doppeltem Strich. Tests: `test_command_line.cpp`, `test_launcher.cpp`, `test_help_counter.cpp`.

**Hilfenzähler, Entscheidung offen:** `help_counter.h` zählt einen festen Startwert als Hilfe. `-autopilot-seed` bleibt deshalb ein `FixedSeed` mit eigenem Text ("-autopilot-seed 5"), jeder Lauf zählt also mindestens eine Hilfe. Silver und sacred zählen den Startwert nicht (dort ist er Teil des Autopiloten, deterministisch), "Ziel null" ist so nicht erreichbar; die Umstellung ist eine Zeile in `HelpCounter::add_from_command_line` (kein Eintrag, wenn `autopilot_seed` gesetzt ist) und ein Testfall. Das entscheidet der Projektinhaber.

**Messwerkzeug:** `tools/autopilot.ps1` ruft `tools/autopilot.py` (nur Standardbibliothek). Je Saat ein Lauf, nacheinander (`restta.log` liegt neben der Exe), kopflos, im Hintergrund, mit eigener `restta.ini` und eigenem Benutzerordner unter `work/autopilot/saat-N/` (dort Log, `debug_out.txt`, Spielstände).

```sh
pwsh -File tools/autopilot.ps1 -Data <Spielordner> -Seeds 1..8                    # Standardlauf: Saaten 1 bis 8
pwsh -File tools/autopilot.ps1 -Seeds 1,2,5 -From 02 -To 03 -Ticks 200000          # Teilstrecke (RESTTA_PLAY_FROM/_TO)
pwsh -File tools/autopilot.ps1 -Seeds 1..3 -DryRun                                # nur die Kommandozeilen zeigen
uv run --no-project python -I tools/autopilot.py --exe build/Release/restta.exe --data <Spielordner> --seeds 1-8
```

Kommandozeile je Lauf: `restta.exe nomovies --data D --settings I --background --nosound --headless --speed 0 -autopilot-seed N --ticks T --script tests/playthrough` (nie `--dev`, nie `--mission`: der Weg beginnt am Programmstart). Die Grenze sind Logikticks (`--ticks`, Vorgabe 300000), die Wanduhr (`-TimeoutSec`, Vorgabe 3600) nur eine Wache gegen Hänger (Handbuch 30). Ausgabe: Tabelle je Saat (Exit, Ergebnis, Abschnitte fertig/begonnen, zuletzt, Siege, Hilfen, Sekunden) und Zusammenfassung (grüne Saaten, bis zum Ende durchgelaufene, kleinste/mittlere/größte Hilfenzahl, erste Fehlerzeile der nicht grünen), auch nach `work/autopilot/tabelle.txt`. Exit-Code 0, wenn jede Saat durchläuft (0) oder an einer bekannten Lücke endet (20); 3 ist ein Hänger, 4 die Tickgrenze, 21 eine geschlossene Lücke (rot), `None` die Wache.

Ausgewertet werden: die letzte Zeile "Hilfen: n (Art k, ...)" des Logs (`Engine::run` schreibt sie am Ende jedes Laufs mit Skript; Artnamen mit Leerzeichen, "Eingriff in Daten", werden von rechts zerlegt), die Zeile "Missionssteuerung: Ausgang gewonnen" je gewonnenem Einsatz (Siege) und die Marken `route: abschnitt|ende|gap|gap geschlossen` aus `debug_out.txt` (die Zeilen der Befehle `> [n] echo "route: ..."` zählen nicht doppelt). Test: `tools/test_autopilot.py` (`uv run --no-project python -m unittest tools/test_autopilot.py`): Saaten, Hilfenzeile, Marken, Urteil je Exit-Code, Tabelle, Kommandozeile und Umgebung, `--dry-run` ohne Exe.

**Nicht gefahren:** das Werkzeug wurde in dieser Arbeit nicht gegen die Engine gestartet (kein Spielstart); Aufruf und Auswertung sind nur dokumentiert und per Unit-Test und `-DryRun` belegt. Offen: Vergleich der Meldung einer Lücke zwischen den Saaten (Handbuch 30: "ändert sich die Meldung, wird er rot"), ein Merker "dieser Stand ist durchgelaufen" nur für den Standard-Startwert (Handbuch 26), Aufnahme in den Pre-Push.

## 11. C1M2 ohne Informationshilfen (Aufgabe 2)

`tests/playthrough/02_c1m2.route` spielt C1M2 vom Knopf `c5` der Übersicht bis zur Übersicht vor C1M3 nur mit Verben eines Spielers und zählt **keine Hilfe**; im Log des Laufs steht "Route: 2 Abschnitte, Hilfen: 0" und am Ende "Hilfen: 1 (fester Seed n)", das ist die Saat des Autopiloten (Abschnitt 10, Entscheidung offen). Gemessen mit `tools/autopilot.py` (Abschnitt 10), Saat 1 bis 80: **80 von 80 Saaten durch**, je Lauf vier bis sechs Sekunden Wanduhr, rund 19000 Ticks im Einsatz (Saat 1: "C1M2 gewonnen, 12 Soldaten (2 tot), 632.6 s"). Die Fassung ohne die Ausrüstungswahl (Abschnitt 12) verlor in Saat 62 den Leutnant auf dem Rückzug (49 von 50 in 31 bis 80); mit ihr fiel keine Saat aus. Hilfen aus der alten Fassung, die entfallen sind:

| Hilfe vorher | Ersatz | Beleg |
|---|---|---|
| `waitfor state "einsatz: C1M2 läuft"`, `"wurzelblende: aus"`, `"eingabe_frei: ja"`, `"zeile 658)"` | `waitfor text "There are 5 Bugholes left to destroy"` | Die Zielzeile oben links erscheint bei Tick 1264, im selben Tick wird `eingabe_frei` wieder `ja` (davor, ab Tick 309: `nein`, Landung mit Kinobalken, Zielzeile leer; Lauf mit `state`, `texts`). Ein Spieler sieht die Zeile und kann ab dann Befehle geben |
| `waitcmd "objectives" "c1m2_löcher: N"` | `waitfor text "There are N Bugholes left to destroy"`, bei einem Loch "Bughole left to destroy", bei keinem "All bugholes have been destroyed" | `texts` im Einsatz (HUD-Zielzeile, Text aus der Locale 0x291 bis 0x293, `engine/mission/scripts/c1m2.cpp`); `waitfor text` liest dieselben Texte wie `texts` |
| `if not cmd "team" "in_bewegung: 0"` (Warten auf die Ankunft) | feste Wartezeit `wait N` | Kein Bildmerkmal zeigt die Ankunft; gemessene Marschzeiten im alten Lauf (Saat 1): 1350, 1919, 1769, 779, 2969 Ticks. Die Wartezeiten der Route (1800, 2400, 2200, 1200, 3600) liegen darüber; ein früh angekommener Zug steht am Halteplatz, der außerhalb der Reichweite des Lochs liegt |
| `order attack label:N` | `click world:X,Y,Z right` auf das Loch | siehe unten |
| `waitcmd "retrieval" "ruf_frei: ja"` | `select leader`, `waitfor ui command_14` | Der Knopf `command_14` (Befehl `unique_1`, Ruf des Rückholboots) ist in der Leiste versteckt, bis der Ruf frei ist; `waitfor ui` wartet auf sichtbar und aktiv |
| `waitfor state "dialog: -"`, `"einsatz: nein"`, `"bildschirmblende: aus"` | entfallen; nach dem Sieg `key Space` und `waitfor ui ExitDebrief` | die Route lief ohne die Zustandswartezeiten durch |

**Weltpunkte der Löcher** (Marke `unit N` im Einsatz, Lage; das Loch hat Höhe 2 m und Radius 5 m, die Engine nimmt beim Anklicken die Mitte in halber Höhe, `MissionSystems::Picker::unit_at`; Z ist darum Lage-z plus 1). Dieselben x und y tragen die Wegnetzknoten mit der Notiz 1 bis 5 (`nodes`: Knoten 642, 647, 651, 653, 658, dort z plus 3):

| Loch | Weltpunkt (X,Y,Z) | Halteplatz (`move`, aus `c1m2-sieg.txt`) | Wartezeit | Drehung der Kamera (Zähler, Summe) |
|---|---|---|---|---|
| 2 | 598.48,453.67,15.09 | 576,456 | 1800 | +167 (167) |
| 5 | 246.04,648.79,11.80 | 266,651 | 2400 | +293 (460, gleich -168) |
| 3 | 301.76,355.11,22.13 | 296,376 | 2200 | -173 (287) |
| 4 | 152.57,325.42,15.74 | 161,345 | 1200 | +67 (354) |
| 1 | 686.90,716.95,14.36 | 665,716, Formation 5 | 3600 | -201 (153) |

Reihenfolge 2, 5, 3, 4, 1 und die Halteplätze stammen aus der Welle 10 (`c1m2-sieg.txt`, Kopf: 43 Zufallsläufe, 13 Siege in 13 Saaten). Rückzug: Formation 5, `move 594.3,145.3` (Knoten MDoor, 594.31,145.27), 3500 Ticks warten, dann `select leader` und der Ruf. Die Kamera zoomt vorher mit `key KpMinus` dreimal heraus (Abstand 50).

**Warum die Kamera gedreht wird (belegt, mit Läufen):**

- Die Kamera folgt dem Zug mit festem Gieren (3,142, Blick nach +y). Vom Halteplatz liegt das Loch 20 bis 22 m entfernt; `click world:` meldet dann "Punkt außerhalb des Bildes" (866,338 bei Loch 2) oder der Punkt liegt unter den HUD-Rahmen (Zugleiste `StrikeTeam` ab x 274, y 301; Befehlsleiste links): dort gehört der Klick dem HUD (`Hud::over_hud`), ein Befehl entsteht nicht.
- `drag A B right` dreht die Kamera um 0,01 rad je Zähler (`CameraControl::kRadiansPerCount`, Probe: +157 Zähler drehen Osten nach oben, das Loch 22 m östlich erscheint bei (373,116)). Die Drehungen oben zeigen das Loch vom Halteplatz aus geradeaus nach oben, bei 640x480 zwischen Zeile 100 und 280 und außerhalb der HUD-Rahmen. Der Peilwinkel je Loch folgt aus Halteplatz und Loch (96, 264, 164,5, 203 und 87,5 Grad); die Drehungen sind die Unterschiede.
- Ein Rechtsklick auf den Boden unter dem Loch trifft meist einen Krieger neben dem Loch (Ziel 37, 57): der Zug steht dann im Befehl "angreifen" still (Lauf: Leutnant 1800 Ticks lang auf demselben Fleck, Loch auf 141,5 von 150). Darum trägt der Klick die Höhe der Mitte (Z); Z 14 traf den Krieger, Z 17 und 20 das Loch (Lauf an Loch 2).

**Verworfene Wege (gemessen, Saat 1 bis 13, außer wo anders genannt):**

- Näher heranmarschieren (4 bis 12 m vor das Loch, Loch im Bild ohne Drehung): der Leutnant stirbt am dritten oder vierten Loch, weil der Zug nach der Ankunft bis zum Klick am Loch steht (im Lauf starb er nach rund 1000 Ticks Stillstand am Loch 4). Mit den Halteplätzen der Skripte außerhalb der Reichweite der Löcher läuft der Zug dagegen durch.
- Drei Klicks je Loch statt acht (60 Ticks Abstand): 29 von 30 Saaten (Saat 14 verliert den Leutnant); acht Klicks: 30 von 30.
- Anderes Gesicht des Leutnants in `01_menue`: 9 von 13 Saaten (Abschnitt 12).

**Nicht ersetzt, was bleibt:** die Wartezeiten sind feste Zahlen aus Messungen (Ankunft, Rückzug), kein Bildmerkmal zeigt sie. Ein Zug, der in einer anderen Saat später ankommt, wartet mit dem Klick bis die Zeit um ist; in 80 Saaten reichte das. Eine zu kurze Wartezeit würde sich als Hänger ("kein Eingabefeld", "Punkt außerhalb des Bildes") zeigen, nicht als stiller Fehler. Hilfen bleiben sonst in keiner Route: `attack nearest:...`, `waitfor state` und `waitfor log` kommen in `tests/playthrough` nicht mehr vor; der Leser zählt sie weiter, wo sie jemand schreibt.

**Aufruf:**

```sh
pwsh -File tools/autopilot.ps1 -Data <Spielordner> -Seeds 1..30   # Tabelle; 80 von 80 mit dem Stand dieses Abschnitts
```

## 12. Kette vom Programmstart (Aufgabe 5)

Handbuch 30: der Lauf beginnt am Programmstart. Die Kette ist jetzt in einem Lauf belegt: **Launcher `-play` -> Engine -> Hauptmenü -> neue Kampagne -> Zug anlegen (Platoon Setup) -> Übersicht -> Besprechung -> Ausrüstung -> Start -> C1M2 bis zum Sieg -> Übersicht vor C1M3**.

**Programmstart über den Launcher.** `tools/autopilot.py --via-launcher` (`tools/autopilot.ps1 -ViaLauncher`) ruft statt `restta.exe` den `restta-launcher.exe` neben ihr: `restta-launcher.exe nomovies --data D --settings I --background --nosound --headless --speed 0 -autopilot-seed N --ticks T --script S -background -play -quit`. Die Schalter der Engine belegen die Bedienelemente des Launchers vor (alle stehen in `switch_table`), `-play` löst dieselbe Funktion aus wie der Knopf Play (`play` in `engine/launcher/launcher.cpp`: Einstellungen speichern, `restta.exe` aus dem Ordner des Launchers anlegen, im Hintergrundmodus auf sie warten und ihren Exit-Code übernehmen). Gemessen, Saat 1 und 2: beide durch (Exit 0, Tabelle des Werkzeugs), `restta-launcher.log` nennt "Start: ...restta.exe nomovies ..." und "Engine beendet, Exit-Code 0". **Fund:** ohne `-quit` bleibt der Launcher nach dem Lauf mit seinem Fenster stehen (Prozess lief über die Wache hinaus); mit `-quit` schließt er es. Test der Kommandozeile: `tools/test_autopilot.py` (`test_launcher_command_starts_the_engine_like_a_player`). **Nicht gefahren:** ein Klick auf das Launcher-Fenster selbst (der Knopf ruft dieselbe Funktion), die Intro-Filme (`nomovies`; die Engine hat keinen Dekoder).

**Eingabefeld des Namens.** `click 0x19` (Kennung des Programms, zählte als Hilfe) ist ersetzt durch `click field:2`: neues Klickziel `field:N` (Engine: `Engine::register_debug_commands`, `engine/app/debug_engine.cpp`; Leser: `engine/app/route_verbs.cpp`, `Target::Field`) für das N-te sichtbare, aktive Eingabefeld auf der Ebene mit Eingabe, in der Reihenfolge des Widget-Baums (auf dem Bildschirm "Neuer Zug": 1 = Zugname unter "Enter Platoon Name", 2 = Leutnant unter "Enter Lieutenant Name", Ausgabe von `ui`). Die Mitte muss das Feld selbst treffen (sonst "das Eingabefeld ist verdeckt"). `waitfor ui field:N` wartet auf das Feld. Danach `type "rico"` und `waitfor text "Welcome Lieutenant rico."`: die Begrüßung oben und der Text im Feld sind für einen Spieler sichtbar, erst dann gibt `NP_OK` frei (`NewPlatoonScreen::update_ok`). Tests: `engine/tests/app/test_route.cpp` ("field:N klickt das N-te Eingabefeld ..."). Der Name des Zugs bleibt die Vorgabe zum Abzeichen.

**Eigene Wahl beim Anlegen.** `01_menue` klickt `NP_PlatoonRight` und `NP_PlatoonLeft` (anderes Abzeichen, dann das erste zurück; der Zugname folgt dem Abzeichen). Das Gesicht des Leutnants (`NP_NameLeft`, `NP_NameRight`) bleibt: mit dem nächsten Gesicht gewann der Zug C1M2 nur in 9 von 13 Saaten (Lauf mit dem Stand von Abschnitt 11 und `NP_NameRight` einmal), mit dem ersten in 80 von 80. Der Ausgang hängt also am Profil (die Gründe stehen nicht in dieser Arbeit).

**Ausrüstung.** Die Besprechung C1M2 verlangt "1/1 MXL Grenade Launcher" und "2/2 MR59 Missile Launchers" (Texte "Required Items", links unten); `AutoSelect` erfüllt beides. Die Wahl der Gegenstände ist mit Klicks möglich, neue Verben braucht sie nicht: `click s<N>` wählt den Soldaten im Strike Team, `click UnitEquip` die Seite, `click eqw1` bis `eqw3` (Waffen) bzw. `eqt1` bis `eqt3` (Technik) den Gegenstand in der Liste, `click eqi1` bis `eqi4` legt ihn auf den Platz (Waffenplätze eqi1, eqi2, Technik eqi3, eqi4), `UEWeaponUp/Down` und `UETechUp/Down` blättern; der Zustand "ausruestung: Platz N ..." steht in `frontend`. In `02_c1m2.route` benutzt: Soldat `s5` (Platz 40), `eqt1` (Kampfgurt, `ST_UNIT_TYPE_TECH_COMBAT_HARNESS`) auf `eqi3`, danach steht "2/2 MR59 Missile Launchers" weiter da (Lauf mit `frontend`: Technik des Platzes 40 vorher NULL, danach Kampfgurt, Pflicht erfüllt). Die Route trägt die Wahl, weil sie der Zug ändert; mit ihr 80 von 80 Saaten. **Nicht gefahren:** die Pflichtausrüstung von C1M5 (Fanggewehr), C2M1 (Flammenwerfer) und Kapitel 3, die Route kommt dort noch nicht hin (Aufgaben 7 bis 9). Die Klickfolge (Soldat wählen, `eqw` wählen, `eqi1` legen) ist für das Fanggewehr in C1M1C als Unit-Test belegt (`engine/tests/ui/test_frontend_flow.cpp`, Ausrüstung C1M1C: `pick_weapon`, `kEquipSlot1`).

## 13. Training (Aufgabe 11)

**Entscheidung: die Strecke vom Start bis zum Ende beginnt bei C1M2.** Das Training (C1M1A bis C1M1D) gehört nicht zur Kampagne und ist im Original wählbar; Belege:

- Das Hauptmenü hat zwei getrennte Knöpfe, `NewGame` und `Training` (`engine/ui/frontend/frontend_table.cpp`, Kennungen 0x01 und 0x05). Nach `NewGame`, Zug anlegen und `NP_OK` zeigt die Übersicht die Besprechung von C1M2 ("Operation: Bughouse", "Mission Sector: 470"; `texts`, Lauf von `01_menue` und `02_c1m2`), nicht die eines Trainings. Der Weg Neue Kampagne -> Sieg C1M2 -> Übersicht C1M3 läuft durch (Abschnitt 11), ohne dass ein Training dazwischen lag.
- Die Trainings starten über die Trainingsauswahl (`TR_1` bis `TR_4`) und haben einen eigenen Zug: `training.plt` bzw. Vorlage 0, die Kampagne `inplay.plt` (`engine/app/command_line.h`, Schalter `--mission`; `mission_platoon_slot`). Die Reihenfolge der Knöpfe ist C1M1A, C1M1D, C1M1B, C1M1C (`engine/mission/level_table.cpp`, Kopf).
- Die Komplettlösung (Quelle A, Abschnitt 7) behandelt das Training nicht und beginnt mit "Bughouse I" (C1M2).

Das Training ist damit keine Voraussetzung eines späteren Einsatzes. **Nicht belegt:** ob die Kampagne im Original eine Aufforderung zum Training zeigt; der Nachbau zeigt keine.

**Menüweg als Route:** `tests/playthrough/training/00_training.route` (eigener Ordner, damit der Lauf der Kampagne ihn nicht abspielt): Hauptmenü -> `Training` -> `TR_1` (Sanctuary Officer Training School, "Training Selection") -> `c5` -> Besprechung ("Training Hangar: 457") -> `LaunchTeam` -> erste Zielzeile "Follow Major Reid's orders", Prüfung "C1M1A: Dropship landed". Aus den Zeilen 10 bis 44 von `tools/restta-scripts/training-weg.txt`, die Zustandswartezeiten durch Texte und Widgets ersetzt; **0 Hilfen**.

```sh
restta.exe nomovies --data <Spielordner> --settings <Temp>/restta.ini --background --nosound --headless --speed 0 -autopilot-seed 1 --ticks 5000 --script tests/playthrough/training
```

Gefahren: Exit 0, "Route: 1 Abschnitte, Hilfen: 0", rund eine Sekunde. Der Leser prüft die Datei im Test ohne Spieldaten (`engine/tests/app/test_route_files.cpp`, zweiter Fall).

**Was für den Sieg im Training fehlt** (nicht gebaut, Aufwand M bis L): `c1m1a-sieg.txt` (nur `click`, `drag`, `key`) hat 37 Zeilen mit `waitfor log`, `waitfor state` und `click unit:13` (Kennung statt Name); jedes der neun Ziele wartet auf das Ende eines Sprechkopf-Dialogs (`docs/engine.md`, Zielkette von C1M1A). Als Route bräuchte es sichtbare Wartepunkte für jeden Dialog (Texte der Sprechköpfe, "Major Reid" und die Zielzeile; sie stehen in `texts`) und einen Namen für den Trainingssoldaten. C1M1B bis D (Waffe je Ziel, Formationstasten) haben ihren Sieg nur im Unit-Test (`test_c1m1b.cpp:209`, `test_c1m1c.cpp:303`, `test_c1m1d.cpp:217`).

## 14. Verben für Spezialaktionen (Aufgabe 6)

Jedes Verb löst dieselbe Eingabe aus wie der Spieler: die Taste des Sonderbefehls und danach ein Linksklick auf das Ziel, oder die vorhandenen Verben der Route. Der Leser (`engine/app/route_special.cpp`, Tabelle `kSpecials` und fünf kleine Funktionen, eingehängt in `translate_line`) kennt nur die Eingabe; ob die Einheit den Befehl hat und was er bewirkt, entscheidet die Engine. Kein Verb liest oder setzt Zustand, keines zählt als Hilfe (`nuke` und `novabomb` erben nur die Hilfe von `attack nearest:...`, wenn jemand sie so schreibt).

**Beleg der Tasten.** Die Sonderbefehle eines Spielers sind die 17 Boxen von `commands_unique` in `hud/hud.b2d` (Rahmen F26 der Datei des Spiels). Die zweite Zahl hinter dem Namen ist der Index des Befehls: 0 Heal, 1 Repair, 2 SenseBug, 3 ControlMind, 4 ForceShield, 5 PsychicShadow, 6 LayMines, 7 Medevac, 8 Snipe, 9 DetonateMines, 10 Cloak, 11 PowerShield, 12 CallRetrieval, 13 Airstrike, 14 SpyCam, 15 MicroRocket, 16 Artillery. Für `commands_std` stimmt dieselbe Zahl mit `StdCommand` überein (`engine/ui/ingame/hud.h`), für CallRetrieval mit dem Index 12 der Tabelle 0x4ab070 (`hud.h`, "SP Com"). Die Belegung der Tasten schickt `0x727(0, b)` mit b = Index (`docs/engine/eingabe.md` 3.8, `engine/input/bindings.cpp`; HUD-Zweig L_4a7d98: "drückt den Knopf, auf dem der Sonderbefehl liegt", `Hud::on_action`). Daraus folgen: H = 0 und 1 (Heal und Repair, die Einheit hat nur einen), L = 6, N = 8, D = 9, J = 10 und 5, Strg+H = 7, Strg+R = 12, Strg+A = 13, F = 16, Y = 15 (E = 14 SpyCam, Strg+E = 2, K = 3, Q = 4 und 11). Strg+R für den Ruf des Rückholboots stimmt mit dem Hud-Code der Engine überein, N für Snipe mit dem Walkthrough (Abschnitt 7, C2M6). Die Knöpfe command_14 bis command_17 tragen die ersten vier Sonderbefehle der gewählten Einheit nach Index; welcher Platz welchen trägt, hängt von der Einheit ab, darum benutzen die Verben die Tasten.

**Zielwahl im Original.** Nach der Taste zeigt der Zeiger das Bild des Befehls (`sprites/cursor`: heal und healno, repair, airstrike, artillery_cant, microrockets_cant, medivac, mind_control, lay_mine, Tabelle in `docs/engine/eingabe.md` 2.2, Modus je Kommando in `mode_select_47e220`), der nächste Linksklick gibt das Ziel (`rect_click_apply_47f4d0`). Das Zielbild von Snipe fehlt in der Tabelle; dass Snipe wie Heal ein Ziel per Klick nimmt, ist **vermutet**.

| Aktion | Spielereingabe mit Beleg | Verb | Stand |
|---|---|---|---|
| Heilen (Medic) | Taste H (`0x727(0, 0)`, `bindings.cpp`, L_47d003), danach Linksklick auf die Figur (Zeiger `heal`) | `heal unit:NAME` oder `heal world:X,Y[,Z]` | Verb und Übersetzung da (`key H`, `click ...`), Test. Engine: Eingabeweg gebaut (siehe "Eingabeweg der Engine" unten: Taste, Zeigermodus, Ereignis `SpecialCommand` mit Ziel); keine Einheit bietet den Befehl an (keine Quelle je Einheit, Maske +0xdc4 nicht gelesen), niemand liest das Ereignis, keine Heilung: Wirkung offen |
| Reparieren (Engineer) | Taste H (`0x727(0, 1)`), Klick auf das Ziel (Zeiger `repair`) | `repair unit:NAME` oder `world:...` | wie Heilen |
| Minen legen (Engineer) | Taste L (`0x727(0, 6)`, L_47d10d), Klick auf den Platz (Zeiger `lay_mine`) | `mines X,Y` (nur Punkt) | wie Heilen |
| Minen zünden | Taste D (`0x727(0, 9)`, L_47cf04), kein Ziel | `detonate` | wie Heilen, ohne Zielwahl |
| Air Strike | Strg+A (`0x727(0, 13)`, L_47ce84), Klick auf das Ziel (Zeiger `airstrike`) | `airstrike X,Y` oder `unit:NAME` | wie Heilen; die Engine hat keinen Luftschlag (Original: Typ 0xee, `docs/engine/objekte-einheiten.md`) |
| Artillerie, Mikroraketen | F (`0x727(0, 16)`), Y (`0x727(0, 15)`), Klick auf das Ziel | `artillery`, `microrockets` | wie Heilen; in den Walkthroughs von Kapitel 1 bis 3 nicht genannt, der Vollständigkeit halber |
| Medevac | Strg+H (`0x727(0, 7)`), Klick (Zeiger `medivac`) | `medevac unit:NAME` | wie Heilen; im Walkthrough nicht genannt |
| MISt-Snipe | Taste N (`0x727(0, 8)`, L_47d169; Walkthrough C2M6, C2M7, C3M4), Klick auf das Ziel (vermutet) | `snipe unit:NAME` oder `snipe world:X,Y,Z` | wie Heilen; die Engine hat weder Snipe-Waffe noch MISt-Anzug als Gegenstand |
| Tarnung (MISt) | Taste J (`0x727(0, 10)` Cloak, daneben `(0, 5)` PsychicShadow, L_47d09a), kein Ziel; das Walkthrough nennt für die Tarnung keine Taste (nicht nachgelesen), die Zuordnung zu J folgt nur aus der Tabelle | `cloak` | wie Heilen, ohne Zielwahl; Stealth als Verhalten (Taste V, `order behaviour stealth`) ist etwas anderes und wirkt |
| Nuke | Waffe des Platzes in die Hand (Knopf weapon_1/2, Nachricht 0x246), Angriff auf den Boden (Zeiger `attackground`) | `nuke 1\|2 X,Y` = `order weapon N` + `order attack X,Y` | Eingabe wirkt als `CommandKind::Weapon` und `CommandKind::Attack` auf den Boden (`commands.h`). Eine Nuke-Waffe führt die Waffentabelle der Engine nicht: offen |
| Nova-Bombe | Gegenstand 0xc4; Benutzen (0x23b) kommt im Original aus dem Angriffsbefehl mit der Bombe in der Hand (`game/nova_bomb.h`); das Original wählt sie über den Technikknopf, den die Engine nicht hat (`tech_*`: "nicht umgesetzt") | `novabomb 1\|2 X,Y` = Waffe, Angriff | `NovaBombSystem` ist im Unit-Test belegt, aber nirgends in `MissionSystems` angelegt (`grep NovaBomb engine/app`: keine Treffer); die Bombe fehlt in der Ausrüstung. Wirkung: offen, "ohne Erzeuger" (Abschnitt 3, C3M1, C3M7) gilt weiter |
| Beacons aktivieren (C2M4) | Marsch des Teams auf das Landefeld; das Skript prüft je Tick die Lage des Strike-Teams am Platz (`mission/scripts/c2m4.h`, Zustand 6 "Baken aller Höfe (Strike-Team an HPadNe)"); kein eigener Befehl | `beacon X,Y` = `order move X,Y` | gleiche Eingabe wie `move`, Engine hat die Auslöser |
| Transportstein betreten (C3M2) | Formationstaste F6 (`0x731(5)`, `bindings.cpp`), dann Marsch auf den Stein (Walkthrough, Abschnitt 7) | `transport X,Y` = `order formation 5` + `order move X,Y 5` | Eingabe läuft; wie das Skript den Stein auswertet, ist nicht belegt (`c3m2.h` erwähnt nur die Teleporter der Bugs) |
| Squads teilen (C3M6) | Auswahl der Soldaten, Alt+Ziffer speichert sie als Trupp N (`0x71c`, `Hud::store_squad`), Ziffer wählt ihn (`0x71a`) | `squad store N`, `squad select N` (und das vorhandene `select squad:N`) | Eingabeweg in der Engine vorhanden und im Unit-Test der Tasten belegt |
| Benutzen und Besetzen (Tür, Schalter, Geschütz) | Linksklick auf das Ziel; im Original antwortet das Ziel auf 0x24f (`hover_target_update_47dce0`), bei 3 oder 4 folgt 0x22f, bei 5 0x22d an das Ziel (`rect_click_apply_47f4d0`); ob ein Geschütz so besetzt wird, ist nicht belegt | `use unit:NAME` oder `use world:X,Y,Z` | Verb da (Linksklick). Engine: keine Befehlsklasse für Benutzen, Türen sind keine Einheiten (`c2m1.h`), `c2m1_door_use` hat außer den Tests keinen Erzeuger; der Klick wählt, bewegt oder greift an: offen |
| Aufnehmen (Dog Tags) | Marsch auf den Platz: die Engine sammelt in C3M1 jede Marke ein, der eine Einheit des Spielers unter 3 m nahe kommt (`mission/scripts/c3m1.cpp`, `collect_tags`); einen Befehl zum Aufnehmen hat der Spieler nicht (Befund der Prüfung der Komplettlösung) | `pickup X,Y` = `order move X,Y` | Eingabe läuft; Dog Tags der Gefallenen in C2M7 und Medevac fehlen, weil nichts das Flag 8 am Gefallenen setzt (Befund der Prüfung, nicht von mir nachgelesen): offen. Der MISt-Anzug ist kein Gegenstand zum Aufnehmen: Kursov tritt nach der Sequenz dem Team bei (`c2m6.cpp`), kein Verb nötig |
| Figuren wählen (Freiwilliger C2M5, Trupp von Hand) | Linksklick auf die Figur, jede weitere mit gehaltener Umschalttaste (`MissionGestures::left_click`); C2M5 verlangt erst genau zwei Gewählte mit Bishop, dann genau einen Soldaten (`mission/scripts/c2m5.h`, Zustände 7 und 8) | `pick unit:A unit:B ...` (Debug: `click unit:A`, `click unit:B shift`) | Verb da, im Spiel gefahren (Probe unten); die Route kennt die Namen der Figuren |
| Ruf des Rückholboots | Strg+R (`0x727(0, 12)`) oder Knopf command_14 des Leutnants | vorhanden: `click command_14` (`02_c1m2.route`) | läuft, der Sonderbefehl ist in der Engine umgesetzt |

**Befehlsklasse der Engine.** `mission::Command` (`commands.h`) hat Move, Attack, Stop, Hold, Follow, Behaviour, Weapon. Nuke, Nova-Bombe, Transportstein und Beacon sind Folgen davon (Waffe, Angriff auf den Boden, Formation, Marsch). Die Sonderbefehle (Heilen bis Artillerie) sind im Original Knöpfe mit Zeigermodus und im Nachbau `GameEvent::SpecialCommand` (HUD zum Skript), keine `Command`; `CommandKind` wurde nicht erweitert. Benutzen gibt es als Klasse nicht.

**Eingabeweg der Engine (neu, ohne Spiellogik).** `ui::ingame::SpecialCommand` (`hud.h`) kennt jetzt alle 17 Befehle von `commands_unique` (Werte 4 bis 19 angehängt, die vorhandenen 0 bis 3 unverändert, weil Skripte sie als Zahl benutzen); `original_special_index` liefert den Index der Box in `hud.b2d` und damit die Taste. Drückt der Spieler Taste oder Knopf eines angebotenen Befehls, wirkt er sofort (Tarnung, Zünden, Schilde: Ereignis `SpecialCommand`) oder, mit Ziel, wählt er den Zeigermodus `PendingCommand::Special` (roter Knopf, `special_aim`: Einheit bei Heal, Repair, Medevac, ControlMind, Snipe; Punkt bei LayMines, SpyCam; Einheit oder Punkt bei Airstrike, Artillery, MicroRocket). Der nächste Linksklick (`MissionGestures::left_click`, `Hud::give_special_target`) schickt `SpecialCommand` mit `unit` = Handelnder, `other` = Ziel, `pos`, `a` = Befehl, `b` = 1 und beendet den Modus; passt das Ziel nicht, bleibt der Modus (kein Move, kein Angriff), Rechtsklick und Abbrechen verwerfen ihn. Welche Aufgabe jeder Befehl hat (`special_aim`) ist aus den Zeigerbildern **abgeleitet**, nicht je Befehl im Original gelesen. Tests: `test_ingame_special.cpp`, `test_ingame_gestures.cpp`.

**Achtung.** Angeboten wird ein Sonderbefehl bisher nur von einem Skript (`HudSpecialMode`) oder, für den Ruf, von der Rückholung; welche Einheit im Original welchen Befehl hat (Maske +0xdc4 je Einheit), ist nicht gelesen. Ein Verb mit Ziel schickt nach der Taste einen Linksklick: bietet die Einheit den Befehl nicht an, tut die Taste nichts und der Klick wählt, bewegt oder greift an. Darum stehen diese Verben in Routen nur hinter einer `gap`-Zeile, bis die Engine die Befehle je Einheit anbietet (Handbuch 30: Scheitert die bekannte Lösung in der Engine, ist das ein Fehler der Engine, keiner der Route).

**Tastenkombinationen im Debug-Befehl `key`.** Strg+A, Strg+H und Alt+Ziffer brauchen eine gehaltene Modifikatortaste. `key Ctrl+A [TICKS]` (auch `Alt+3`, `Shift+Ctrl+F1`; `engine/app/key_combo.cpp`) drückt Modifikatoren und Taste im selben Tick und lässt die Taste nach TICKS Ticks los, die Modifikatoren **einen Tick später**: die Belegung wertet fast alle Befehle beim Loslassen aus und liest Strg und Alt aus dem gehaltenen Zustand; beim gleichzeitigen Loslassen fiele Strg+A auf A (Angriff) durch, ohne Fehler. Test: `engine/tests/app/test_key_combo.cpp` spielt die Folge gegen `default_mission_bindings()` und prüft `HudCommand(0, 13)` statt `(1, 2)`. Die Route selbst hat kein `key Ctrl+A`: Kombinationen gibt es dort nur über die Verben.

**Umschalttaste beim Klick.** `click ZIEL [right] [shift|ctrl]` hält die Taste von vor dem Klick bis einen Tick nach dem Loslassen der Maustaste; die Route benutzt es nur über `pick`.

**Im Spiel gefahren (Probe, nicht eingecheckt).** Der übersetzte Lauf von `02_c1m2.route` (Saat 1, kopflos) mit `key Ctrl+R` statt `click command_14`, davor `click unit:rico shift`, `key Alt+1` und `key 1`: das Log zeigt "HUD: Trupp 1 gespeichert (1 Einheiten)", "HUD: Trupp 1 gewählt", "HUD: SP Com pressed: call retrieval" und "Missionssteuerung: Ausgang gewonnen". Damit sind die Tastenfolge mit Modifikator, die Umschalttaste und der Trupp (Speichern und Wählen) in der echten Engine belegt; Ctrl+R ist der einzige Sonderbefehl mit Index, den die Engine schon anbietet.

**Lücken der Wirkung (je eine spätere Fehlerkarte; Befunde der Prüfung der Komplettlösung, soweit nicht anders genannt).**

- Fast alle Marken der Skripte von Kapitel 2 und 3 haben in der Engine keinen Leser, nur ein Debug-Log "ohne Umsetzung" (`engine/app/mission_systems.cpp:825`; `c2m6_transports`, `c3m4_consort_spawn` und `c3m3_hole` haben einen). Betroffen sind Türen in C2M3, Brandzonen in C2M2, Teleporter in C3M2 (Transportstein), das Tor `c2m1_door_use`.
- Air Strike, Minen, MISt-Snipe, Tarnung, Schild, Heilen, Medevac und Reparatur haben keine Wirkung; Bounce und "Bug aufnehmen" sind nur HUD-Ereignisse. Der Combat Engineer hat laut Prüfung keine Waffe in `type_catalog_table.cpp`. Keine Einheit bietet die Sonderbefehle an (Maske +0xdc4 je Einheit ungelesen).
- Dog Tags in C2M7 und Medevac: nichts setzt das Flag 8 am Gefallenen.
- Nova-Bombe: `NovaBombSystem` nicht verdrahtet (Grep `NovaBomb` in `engine/app`: keine Treffer).
- C3M4: Consorts kämpfen nicht gegeneinander; gewinnbar nur, wenn der Spieler alle bis auf einen erschießt (Prüfung; Verb dafür ist `attack`).

## 15. Ausrüstung als Spielerbefehl (#3251, #3547)

**Was ein Spieler im Platoon Setup tut und was das Original zulässt.** Seite UnitEquip: Soldat im Strike Team anklicken (`s1` bis `s21`), in den Listen rechts Anzug (`eqs1` bis `eqs7`), Waffe (`eqw1` bis `eqw3`, mit `UEWeaponUp/Down` blättern) oder Technik (`eqt1` bis `eqt3`) wählen und Waffe/Technik auf den Platz legen (`eqi1` bis `eqi4`). Der Anzug braucht kein Ablegen: der Klick auf `eqs<N>` ruft `unit_slot_assign_4aeec0` (Nachricht 0x823 mit 0x81 bis 0x87 in `entry_2e_message_522140`, `0x522140`); der Typ steht im Feld +0x9c des Knopfs, gefüllt von `unit_hires_view_setup_523f00` (`0x523f00`). Gelesen aus der Exe (Dump `ghidra/dump.py`), im Nachbau seit diesem Stand:

| Frage | Beleg |
|---|---|
| Welche Anzüge stehen auf den sieben Knöpfen? | `collect_matching_records_523ab0` (`0x523ab0`): Typen mit `(Flags & 5) == 5` (`record_with_flags_5_4b0c30`, `0x4b0c30`), die `slot_rule_check_4b0f30` (`0x4b0f30`) durchlässt. In der Nachbildung `game::suit_choices` (`engine/game/campaign.cpp`) |
| Rang | Tabelle `0x56cffc`, neun Zeilen zu 18 Typen je Rang, endet bei -1 (`units::suit_row`, gegen die Exe geprüft in `test_unit_tables.cpp`). Rang 0 und 7 und 8: keine Anzüge; Rang 1: Scout 2 und Marauder 2; Rang 2: dazu Scout 1 und Marauder 1; Rang 3: alle Klassen von Scout, Marauder, Command 2; Rang 4 und 5: Marauder 0, Command 1 und 2; Rang 6: Command 0 bis 2 |
| Kapitel (Freischaltung der Klassen) | Der dritte Parameter von `slot_rule_check_4b0f30` ist das Feld +0xc der Leveltabelle (Kampagne 0 bis 2): Kapitel 1 lässt nur Klasse 2 durch, Kapitel 2 Klasse 1 und 2, Kapitel 3 alle. Das deckt sich mit der Freischaltung der Anleitung (dritte Klasse ab C1M2, zweite ab C2M1, erste ab C3M1). Klasse 2 ist die schwächste: ARM 25 (Scout), 50 (Marauder), 75 (Command) gegen 145, 250, 300 in Klasse 0 (`st_db_attr.txt` Typ 92 bis 109) |
| Geschlecht | Flag 2 des Anzugs muss zum Gesicht des Soldaten passen (`table_592488_entry(face)+4`) |
| Spezialisten | `slot_rule_check_4b0f30` gibt für einen Soldaten mit Spezialisten -1 zurück; `weapon_choices` und `tech_choices` liefern für Spezialisten nichts. MISt, Medic, Engineer sind darum **kein Anzug**, sondern ein Truppführer-Typ (Pfeile `s19up` bis `s21down`, `game::step_specialist`); in C1M7 ist MISt per `[excluded]` gesperrt |
| Waffen nach dem Anzug | `unit_slot_assign_4aeec0` setzt die Vorgabewaffen des Anzugstyps (`apply_defaults`): der Soldat verliert Raketen- oder Granatwerfer und muss sie neu wählen (gemessen: Command 2 gibt die Schrotflinte, Scout 2 das leichte Gewehr). Pflichtausrüstung der Besprechung kann dabei verloren gehen (C1M2: Pflicht "fehlt", `LaunchTeam` gesperrt, bis die Waffe wieder liegt) |
| Wirkung im Gefecht | Soldat: `effective_stats` (`soldier.cpp`) addiert den Werteblock des Anzugs (ARM, RANGE, SPD ...), `MissionSystems::combat_values` gibt ARM als Panzerung an das Geschosssystem; Schaden nach `float_pair_step_4a5660` (Treffer gehen erst an die Panzerung). Test: `app: Gefecht Rüstung ...` (Zug mit Command 2 und Scout 2, Befehl `weapons`: "panzerung 75.0" und "25.0", ohne Anzüge keine). Ein Spuckschuss (ARM -16, HP -16, Zeile 78) wird von 25 Panzerung einmal ganz aufgefangen, der zweite zerbricht sie und trifft voll (`apply_hit`: ist die Panzerung danach aufgebraucht, geht der ganze Gesundheitsschaden durch); 75 Panzerung fängt vier Schüsse. Gegen den Splash eines Rudels aus 20 Spuckern ist das wenig |
| Technik | **nicht belegt:** ob das Original Technik (Zielsystem ACC +5/+10, Fernglas RANGE, Booster HP +25/+50) über die Nachricht 0x240 wirken lässt, ist nicht gelesen; die Engine ignoriert sie (`engine/mission/units.cpp`, "Technik hat in der Laufzeiteinheit keinen Platz"). Für C1M7 nicht verwendet |
| Erfahrung | Mindeststufe der Waffen (Spalte Grade Needed): anfangs tragen nur Leutnant und die beiden Beförderten Waffen mit Stufe über 0. Ausrüstung blockiert das hier nicht (die Raketenwerfer der Zugspieler liegen auf Stufe 0), nur im Bericht genannt |

**Verb.** Neues Klickziel `item:NAME` (Route und Debug-Skript; Leser `engine/app/route_verbs.cpp`, Engine `FrontEndContext::item_target`, Auflösung `CampaignScreen::item_point` in `engine/ui/frontend/campaign_team.cpp`): der Knopf der Ausrüstungsseite, dessen Symbol den Gegenstand zeigt, Name wie im Katalog ohne `ST_UNIT_TYPE_` und ohne `_FEM` (`item:SUIT_SCOUT_2`, `item:WEAPON_MISSILE_0`). Anzüge stehen alle auf den Knöpfen; Waffen und Technik blättert die Seite wie ein Spieler (`UEWeaponDown`, `UETechDown`), bis der Eintrag unter `eqw`/`eqt` steht. Steht der Gegenstand für den gewählten Soldaten in keiner Liste, scheitert der Klick mit Meldung (z.B. Rang 0 und ein Anzug). Das ist **keine Hilfe**: ein Spieler erkennt das Symbol (der Nachbau hat keine Tooltips, der Name ersetzt sie in der Route); der Leser kennt nur die Form des Namens, nicht den Katalog. Eine Wahl über Listenplätze (`click eqw3`) bleibt möglich, ist aber brüchig: die Liste hängt vom Soldaten und seinem Anzug ab (Scout 2: Granatwerfer, leichte Kanone, leichtes Gewehr, dahinter erst der Raketenwerfer). Tests: `test_route.cpp` (Leser), `test_frontend_flow.cpp` (Anzugliste je Rang und Geschlecht, Klick, `item:`), `test_campaign_team.cpp` (Regel), `test_unit_tables.cpp` (Tabelle gegen die Exe).

**Einsatz in der Kampagne.** `tools/restta-scripts/kampagne-c1.txt` wählt vor dem Start von C1M7 (nach AutoSelect, Strike Team nach Rang sortiert) für die ersten sechs Soldaten (`s1` bis `s6`): bietet die Anzugliste Scout 2, legt er ihn an und nimmt den Raketenwerfer (`eqi1`), sonst Command 2 mit dem Granatwerfer (die Vorgabewaffe des Anzugs ersetzt die vorige), sonst nichts. Der letzte Soldat (`s12`, Rang 0) bekommt den dritten Raketenwerfer. Die Bedingungen lesen die Zeile `anzugliste` der Seite (`if cmd "frontend" "SCOUT_2, -"`): was die Symbole auf `eqs1` bis `eqs7` zeigen. Das Roster hängt von der Saat ab: in der Saat 5 hat der Zug beim Start von C1M7 Soldaten mit Rang 4, 2 und 1 (Command 2 für den Leutnant, Scout 2 für die beiden anderen), in der Saat 1 nur den Leutnant mit Rang (die übrigen Soldaten haben Rang 0 und dürfen keinen Anzug tragen). Eine starre Wahl (immer `s2` und `s3`) scheiterte darum in 9 von 13 Saaten an "steht in keiner Liste". Das Debug-Skript braucht die Bedingung, weil es kein Routenformat ist; eine Route (Abschnitt 9) müsste die Wahl je Zug über die Anzeige treffen, die der Leser nicht kennt.

**Hilfen dieses Abschnitts:** keine neuen. Der Lauf in der Kampagne zählt sie wie vorher (Saat, Debug-Skript mit `waitfor state/log`, `label:`, `unit:ID` in `c1m2-sieg.txt` bis `c1m7-sieg.txt`; das sind keine Routen im Sinn von Abschnitt 9). Die Ausrüstung kommt nur über Klicks.
