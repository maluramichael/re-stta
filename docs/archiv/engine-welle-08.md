# Eigene STTA-Engine (Branch `engine`, #3251): Welle 8

Teil von [docs/engine.md](../engine.md).

## Vorbereitung Welle 8 (4.12.)

Architektur-Schritt vor neun parallelen Paketen. Ziel der Welle ist der Teil von Meilenstein 7, der nach der Abnahme von Welle 7 fehlt: ein Kampagneneinsatz im echten Lauf per `--script` ohne Cheats gewonnen (zuerst C1M2), danach Nachbesprechung, `inplay.plt` mit C1M3 und Besprechung C1M3 (Entscheidung 13.30). Alle übrigen Teile des Kriteriums sind seit Welle 7 belegt (`--sweep` über 25 Einsätze, Spielstände, Besprechungen); Videos gehören seit 13.26 nicht mehr dazu, die Frage nach einem Missionsfilm entfällt (13.31). Eingearbeitet sind die Rückmeldung der Abnahme und des Gates von Welle 7 (bestätigt bleibt Meilenstein 6), die HUD-Änderungen vom 4.12. (`67cfd52`, `d4c3391`; offen Munitionsbalken, aktive Waffe, Leer-Symbol, jetzt in `w8-hud`) und Entscheidung 13.26 (`509e14d`). Aufträge mit vollständigem Text: `work/welle8.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14.

### Probe im echten Lauf (vor dem Einfrieren)

Mit dem Stand nach Welle 7 (`--mission C1M2 --seed 1`, Live-Kanal `--debug-dir`, nur `click`, `drag`, `key`):

- Wanzenlöcher fallen unter Gewehrfeuer: Strike-Team in Schritten von etwa 40 m nach Osten (Kamera per `drag 220,240 425,240 right 10` und `drag 320,300 280,300 right 10` auf Gieren 1,49, zweimal `KpMinus`), neben Loch 1 bei (686,9, 716,95) war es nach etwa 10 s zerstört (`gesundheit=0.0/150.0`, `zustand=zerstört`), das Skript zählte "c1m2_löcher: 4" und setzte Zieltext 0x292 (Zeile 658). `click unit:9 right` traf das Loch nicht (der Picker lieferte einen Bewegungsbefehl), das Team schoss trotzdem: Verbindung 4 der Integration.
- Geografie C1M2 für das Abnahmeskript (an `w8-c1m2` übergeben): Strike-Team nach der Landung um (466,5, 718,8), Leutnant Einheit 14; Löcher 9 bis 13 bei (686,90, 716,95), (598,48, 453,67), (301,76, 355,11), (152,57, 325,42), (246,04, 648,79); Knoten RZone (607,85, 133,58), MDoor (594,31, 145,27), SS7 (630,83, 116,18). Klicks auf die Karte, die auf einer HUD-Tafel landen (UnitInfo links oben), gehen ans HUD, nicht an die Karte.
- Ohne Brücke blieb C1M2 in Zustand 4 mit "c1m2_sequenz_läuft: 1" und "c1m2_landung_fertig: 0" stehen (keine Sequenz endete, keine Landung erreichte das Skript).

### Gemeinsame Ereignisse und Header (architektur.md 7, Entscheidung 13.27)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `game/events.h` (Ergänzung) | Arten `SequenceStart` bis `HudState` hinten angehängt, Schalter `kSequenceCamera`, `kSequenceLoop` | fertig (nur Header) |
| `world/sse_file.h` | Datentypen der `.sse`, `parse_sse`, `load_sse`, `sse_position_at` | `w8-sequenzen` (Platzhalter liefert Error) |
| `mission/sequence_player.h` | `SequencePlayer`, Kurzform `start_sequence` | `w8-sequenzen` (Platzhalter beendet jede Sequenz sofort mit "Sequenz übersprungen") |
| `mission/retrieval.h` | `Retrieval`, `RetrievalAction`, `RetrievalZoneState`, Kurzform `retrieval_zone` | `w8-rueckholung` (Platzhalter merkt nur Zonen) |
| `mission/script.h` (Ergänzung) | `MissionStatus::objective_text`, `result_line`, `CameraLook`, `ScriptHost::show_objective_text`, `set_result_text`, `camera_look` (mit Vorgaben) | fertig; Engine-Seite `MissionController::Links::camera_look` |
| `ui/ingame/hud.h` (Ergänzung) | `SpecialCommand`, `special_bit`, `SpecialCommandSource`, `Hud::set_special_commands` | `w8-hud` |
| `game/units/unit.h` (Kommentar) | `platoon_slot` ist der Platz in der `.plt` (13.24, 13.29) | fertig |

### Nahtstellen (in diesem Schritt umgesetzt, `app/mission_systems.cpp`)

- `SequencePlayer` und `Retrieval` werden vor Create des Skripts angelegt (C1M2 startet die Sequenz DropShip in Create) und in Phase D nach Skript und Brücke getickt; Quelle der Sonderbefehle: "call retrieval" am Leutnant, solange `Retrieval::call_enabled()`; Blick der Kamera an die Steuerung (`camera_look`). Der Kamera-Einhänger der Sequenzen bleibt unverbunden (13.28).
- Die Tabellenlandung meldet `DropshipLanded` (unit = `kNoUnit`) statt der Marken je Level.
- Übergangsbrücke `bridge_legacy`: ausgehend `c1m2_sequence`, `c1m3_sequence` (Pfad aus der Sequenztabelle des Skripts) und `c1m2_rzone`, `c1m3_rzone` (Create und Activate bzw. Unlock); eingehend `SequenceEnded`, die erste `DropshipLanded`, `RetrievalCalled`, `RetrievalBoatLanded` (C1M7), `UnitRetrieved` (C1M3) als die alten Marken von C1M2 bis C1M7. Teile entfallen, sobald ein Skript umgestellt ist (Skript-Pakete nennen sie im Bericht).
- Lauf danach (`--mission C1M2 --seed 1`, 200 Bilder): Landung erreicht das Skript ("c1m2_landung_fertig: 1"), Sequenz DropShip endet über den Platzhalter, Sprechkopf C1M2_Dialogue_DropShip mit Gesicht, Zieltext Zeile 658; `sequences` und `retrieval` antworten.

### Umfang

| Teil des Kriteriums | Pakete | Beleg bei der Integration |
|---|---|---|
| Kampagneneinsatz gewonnen | `w8-sequenzen`, `w8-rueckholung`, `w8-hud` ("call retrieval"), `w8-c1m2` (Skript und Entwurf `tools/restta-scripts/c1m2-sieg.txt`), `w8-waffen` (Strukturen als Ziel) | C1M2 per Skript gewonnen: Logzeile, `objectives` mit Ausgang gewonnen, `shot` des Endbildschirms |
| Sieg führt weiter | `w8-nachbesprechung` | Nachbesprechung, `inplay.plt` mit C1M3 byte-gleich gelesen, Besprechung C1M3 im Bild |
| Kampagne darüber hinaus | `w8-c1m4`, `w8-c1m6`, `w8-training`, `w8-waffen` (Fang, Geschosstyp, C3M4) | Skripte C1M1B bis C1M7 im Test bis Sieg mit echten Ereignissen |

Später (Welle 9): Skripte C2M1 bis C3M7 und ENDGAME, Taktikkarten, Läufe auf dem XP-Testrechner, Linux und macOS.

### Entscheidungen 13.27 bis 13.31 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.27: gemeinsame Ereignisse statt Marken je Level; Kennung der Sequenz wählt das Skript; `DropshipLanded` von Tabellenlandung und Landungsschiff, Skripte zählen nur die erste Landung; Nachrichten ohne eigene Art bleiben Marken mit Präfix.
- 13.28: Kamera der Sequenzen nur mit `kSequenceCamera`, Freigabe immer am Ende; in der Vorbereitung nicht verbunden.
- 13.29: `Unit::platoon_slot` bleibt der `.plt`-Platz (13.24).
- 13.30: Umfang der Welle (oben).
- 13.31: kein Video in Meilenstein 7, keine Frage nach dem Missionsfilm.

### Prüfung (Build-Rechner, 4.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release): 0 Warnungen, 0 Fehler. `restta_tests` ohne `RESTTA_DATA` 1203 ok, 0 Fehler, 173 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 1376 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 8). `tools/check_xp.py`: XP ok für alle Exes in `build/Release` (14 Engine-Ziele, dazu die alte `restta_movieshot.exe` aus der Zeit vor 13.26).
- Meilenstein 6 unverändert (Kopie von `tools/restta-scripts/c1m1a-sieg.txt` mit Bildnamen `welle8-vorbereitung-*.png`, `--mission C1M1A --seed 1`): Exit 0, "C1M1A: Worker bug killed ID=15" bei 163,0 s, "C1M1A: Mission completed" bei 186,1 s wie nach Welle 7.
- Trockenbau aller neun `RESTTA_ONLY`-Ausdrücke aus `work/welle8.json` (je eigener Ordner `build/probe-<paket>`, danach gelöscht), für `w8-sequenzen` und `w8-rueckholung` mit vorübergehenden Linkproben (Leser, Abspieler, Rückholung, Wegnetz, Welt, INI), danach gelöscht: 9 von 9 ohne Warnung, `restta_tests` ohne und mit Daten grün, XP ok. Zwei Ausdrücke dabei ergänzt: `w8-hud` braucht `mission/scripts/c1m1a_table.cpp` (Test der Leiste nutzt die Dialoge von C1M1A), `w8-waffen` die Welt (`World::raycast` für die Sichtlinie). Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Pakets (auch typische künftige Dateien unter `ui/ingame/`, `ui/frontend/`, `mission/sequence_*`, `world/sse_file_*`, `tests/game/test_weapons_*`), jeder trifft die eigenen.
- Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

## Welle 8 (4.12.)

Neun Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle neun fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Verbunden sind sie in `app/mission_systems.cpp`: Die Übergangsbrücke der Marken je Level (`bridge_legacy`) ist entfernt, weil C1M1B bis C1M7 nur noch die gemeinsamen Ereignisse sprechen (13.27); die Rückholzone liegt über `retrieval_nav_inside` im Wegnetz; die Formationen der Befehle sind erstmals verbunden. Im echten Lauf belegt: `--sweep` über alle 25 Einsätze, Meilenstein 4, 5 und 6 im selben Stand, Speichern und Laden, Sequenzen mit Landungsschiffen und Rückholboot in echter Zeit (C1M2 DropShip 33,3 s), Wanzenlöcher fallen unter dem Feuer des Strike-Teams. Nicht belegt: ein Kampagnensieg per `--script`. Der Abnahmelauf `tools/restta-scripts/c1m2-sieg.txt` zerstört vier der fünf Löcher und verliert am letzten den Leutnant an Krieger im Nahkampf; Rückholzone, Ruf, Nachbesprechung nach einem Sieg, `inplay.plt` mit C1M3 und Besprechung C1M3 liefen darum im echten Lauf nicht (nur in den Tests der Pakete). **Meilenstein 7 ist damit nicht erreicht, bestätigt bleibt Meilenstein 6.**

| Paket | Ergebnis |
|---|---|
| `w8-sequenzen` | Leser der `.sse` (`scripted_sequence_load_51ad50`, Zeitbasis 4800 je s, Lagen mal 0.01f, kubische Bézier), Abspieler der Klasse 0x1f mit Klassentabelle (SSDropShip, SSDropShipM, SSRetrievalBoat, SSDS10Ship, SSCargoShip, Explosionen, Klassen der Skripte C1M2 bis C1M7), `SequenceEnded`, `SequenceMessage` 0x93a bis 0x93f, `DropshipLanded`, `DropshipDone`, `RetrievalBoatLanded`, Debug `sequences`; alle 135 `.sse` ohne Fehler gelesen |
| `w8-rueckholung` | Zonentabelle 0x5b8620 mit Zuständen 0 bis 5 wie `table_entry_set_state_4f3020`, Leutnant in 40 m (Raum), Zähler +8 der Terraner in der Region der Zone, Ruf frei bei Ready, Einsteigen beim Betreten, Wegnetz-Helfer `retrieval_zone_node`, `retrieval_nav_inside`, Debug `retrieval` |
| `w8-hud` | Sonderbefehle auf command_14 bis 17 ("call retrieval" schickt `RetrievalCalled`, Truck und Ext COM als `SpecialCommand`), `HudState` je Druck, Munitionsbalken, Markierung der aktiven Waffe, Leer-Symbol (`slot_entry_draw_4ac7a0`), Debug `hud` erweitert |
| `w8-waffen` | Fanggewehr (Klassen 0xd8, 0xd9) und Fangschiff (0xba), `BugCaptured`, `CaptureCollected`; Geschosstyp an den Klappzielen; Granate im Bogen (0x453ec0, Ursache der Toten in C3M4); Plasma-Bug ohne Schaden; Zielwahl nach Waffe (`cmd_allowed_for_type_429d40`) |
| `w8-c1m2` | C1M2 und C1M3 auf die Ereignisse umgestellt, Sieg im Test; Entwurf `c1m2-sieg.txt` |
| `w8-c1m4` | C1M4 und C1M5 umgestellt, Sieg im Test (Transporter, Truck, Hopper fangen) |
| `w8-c1m6` | C1M6 und C1M7 umgestellt, Sonderbefehle an Einheiten über Flags und Befehle, Sieg im Test |
| `w8-training` | C1M1B, C1M1C, C1M1D umgestellt (Rückholung und Fang C1M1C, `HudState` C1M1D), Sieg im Test |
| `w8-nachbesprechung` | Zählung der Nachbesprechung mit Zeiten und Tönen, Medaillen, Beförderung, Aufrüstungsseite 0x51fdd0, `inplay.plt` mit dem nächsten Level, Ausrüstungsbildschirm, LaunchTeam nach `entry_limits_ok_529300` |

### Prüfung der Integration (Build-Rechner, 4.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release): 0 Warnungen, 0 Fehler. Erster Build nach dem Zusammenführen brach mit 17 Fehlern in `app/mission_systems.cpp` (Marken, die die Skript-Pakete entfernt hatten, siehe Behobene Brüche).
- `restta_tests` ohne `RESTTA_DATA`: 1270 ok, 0 Fehler, 199 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1469 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes in `build/Release` (14 Engine-Ziele und die alte `restta_movieshot.exe` aus der Zeit vor 13.26): XP ok.
- Durchlauf (Kopie von `durchlauf.txt` mit Bildnamen `welle8-durchlauf-*`, `--sweep --seed 1`): Exit 0, 25 Zeilen "Durchlauf: NAME fertig, 300 Ticks", "Durchlauf: 25 von 25 Einsätzen gelaufen", 0 Fehlerzeilen. Strike-Team im Wegnetz wie in Welle 7 (Training 1 von 1, Kampagne 12 von 12, ENDGAME 0 von 12). C3M4 jetzt 5 Schaden und 1 Toter statt 27 und 12 (Granate im Bogen, `w8-waffen`); C1M2 41 Schaden, 3 Tote (die drei Soldaten der Sequenz am Rand der Karte, nicht das Strike-Team).
- Meilenstein 6 (Kopie von `c1m1a-sieg.txt` mit Bildnamen `welle8-m6-*`, `--mission C1M1A --seed 1`): Exit 0, "Tod: Einheit 15 (Typ 27) durch Typ 190 von Einheit 13" (Arbeiter-Bug durch die Smart Rifle) bei 162,8 s, "C1M1A: Mission completed" und SUCCESS bei 185,9 s, Endbildschirm Trainingsauswahl.
- Meilenstein 5 (Kopie von `c1m1a.txt`, Bilder `welle8-m5-*`, `--frames 6000`): Exit 0, Menüweg Training, TR_1, Besprechung, LaunchTeam bis zur Karte C1M1A; nach der Kamerafahrt Gieren 3,142 auf 1,942 per `drag`, 26624 bzw. 10240 Dreiecke in `stats`.
- Spielstände (Kopie von `kampagne.txt`, Bilder `welle8-kampagne-*`, `nomovies --seed 1`): Exit 0. Weiterspielen mit `inplay.plt` der Installation, Besprechung C1M2 mit Karte, Text und Strike Team 12/12, Speichern auf Platz 1 (`sg1.plt`, 4728 Byte neben `--settings`), Laden (`inplay.plt`, 4728 Byte), Start von C1M2 mit "Zug welle 7 aus platoons/inplay.plt (19 Soldaten)". Neu: LaunchTeam schreibt `inplay.plt` noch einmal (`w8-nachbesprechung`, Ausrüstung). `sg1.plt` und `inplay.plt` unterscheiden sich in 2 Bytes (Zeitstempel und Prüfsumme wie in Welle 7).
- Meilenstein 4 (`nomovies --frames 400 --click 389,445,150`): Exit 0, "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Musik 6 gestartet", "Effekt 55 abgespielt", "Musik 6: 223451 Frames geliefert". Im Einsatz (Lauf Meilenstein 6): "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Kampagnensieg C1M2 (`tools/restta-scripts/c1m2-sieg.txt`, `nomovies --seed 1`, Weiterspielen mit `inplay.plt` der Installation): Exit 3. Ablauf im Lauf: Besprechung C1M2, Start, Sequenz DropShip mit vier Landungsschiffen über 33,4 s (`sequences`), Dialog, Zieltext "There are 6 Bugholes left to destroy!" (fünf Löcher in der Karte, Zählung des Skripts 5, siehe Offen), Löcher 1, 5 und 4 ohne Verluste zerstört, am Loch 3 fallen vier Soldaten an Krieger (Zieltext bis "There is 1 Bughole left to destroy!"), am Loch 2 tötet ein Krieger nacheinander drei Soldaten und den Leutnant ("Tod: Einheit 14 (Typ 122) durch Typ 148 von Einheit 78 (Typ 26)" bei 758,5 s), "Ausgang leutnant_tot", `waitfor log "Unit entering SS6"` läuft ab. Vorher rund zehn Läufe über den Live-Kanal (`--debug-dir`) zur Suche der Brüche, Todesursachen jeweils aus der neuen Logzeile "Tod: ...".
- Spielordner `D:/Games/stta/restta` nach allen Läufen ohne neue Dateien (`restta.exe` ersetzt, `restta.log` je Lauf neu), `platoons/inplay.plt` und `training.plt` unverändert (sha256 vorher und nachher gleich). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle8-c1m2-start.png` | C1M2 bei Dämmerung kurz nach dem Start: zwölf Soldaten in Keilform auf dunklem Boden vor einem Hang, Leiste mit zwölf Gesichtern | Landungsschiffe der Sequenz nicht im Ausschnitt (sie fliegen über und hinter der Kamera ein; der Kamera-Einhänger der Sequenz ist nicht verbunden) |
| `welle8-c1m2-dropship-dialog.png` | Ende der Sequenz DropShip: Zieltext "There are 6 Bugholes left to destroy!" oben links, Rahmen des Sprechkopfs oben rechts, Team unverändert | Gesicht im Sprechkopf nicht zu sehen; Zahl 6 bei fünf Löchern |
| `welle8-c1m2-loch1.png`, `-loch5.png`, `-loch4.png`, `-loch3.png` | nach jedem zerstörten Loch: Strike-Team in Extended Line mit grünen Auswahlringen, Leuchtspuren der Smart Rifles, Krater mit Arbeiter-Bugs am Rand, Zieltext zählt herunter ("There are 2 Bugholes left", "There is 1 Bughole left"), links das Feld der gewählten Einheit mit Lebensring | `-loch3.png`: zwei Krieger mitten in der Linie, Leiste nur noch mit acht Gesichtern |
| `welle8-durchlauf-c1m1c.png`, `-c1m3.png`, `-c2m1.png`, `-c3m4.png`, `-endgame.png` | Bilder während des Durchlaufs; C3M4: zwölf Soldaten stehend in der Formation (Welle 7: elf gefallen) | |
| `welle8-m6-*.png` | Meilenstein 6 wie in Welle 7, Endbildschirm Trainingsauswahl mit vier Übungen | |
| `welle8-m5-*.png` | Menüweg bis C1M1A; nach der Drehung: Johnny auf dem Grasstreifen zwischen Straße und rotem Boden, Zieltext "Follow Major Reid's orders", Leiste mit einem Gesicht | |
| `welle8-kampagne-*.png` | Übersicht, Besprechung C1M2 (Text links, Karte "Mission Sector" mit Symbolen, Strike Team 12/12, Required Items), Speichern und Laden auf Platz 1, C1M2 nach dem Start | |

Logs der Läufe: `welle8-c1m2-restta.log`, `welle8-durchlauf-restta.log`, `welle8-m6-restta.log`, `welle8-m5-restta.log`, `welle8-kampagne-restta.log`, `welle8-m4-restta.log` im selben Ordner.

### Behobene Brüche

- Build: Die Skript-Pakete entfernten die Marken je Level (`kSignalC1m2Sequence`, `kSignalSequenceEnd`, `kSignalCallRetrieval` ...), `bridge_legacy` in `app/mission_systems.cpp` nutzte sie noch (17 Fehler). Die Brücke ist ganz entfallen: Alle Skripte von C1M1B bis C1M7 lesen und schreiben die gemeinsamen Ereignisse; eine zweite Wirkung der alten Marken gibt es nicht mehr (Tests der Pakete mit `old_signals() == 0`). Dabei entfiel auch die geratene Abbildung `RetrievalCalled` auf 0x935 für C1M6 (Befund `w8-c1m6`: 0x935 hat keinen Absender).
- Rückholzone ohne Wegnetz: `Retrieval::Hooks::inside` war leer, die Zone galt als Kreis von 10 m. Jetzt `retrieval_nav_inside(*nav_)` (Region des Knotens und angrenzende "RWall"); `nav_` lebt länger als `retrieval_`.
- Formationen nie verbunden (seit Welle 6): `MovementSystem::set_formation_names` rief niemand auf, jeder Formationsindex aus HUD und Tasten F1 bis F8 galt als "keine Formation". Befehle übernahmen nur die Abstände zum Schwerpunkt; fiel ein Platz auf den Befehlspunkt (Bewegungstest), standen danach alle Soldaten auf einem Punkt und blieben dort, versperrten sich gegenseitig die Sicht und schossen nicht (Lauf C1M2: Strike-Team am Loch 1 gestapelt und getötet). Jetzt die Namen der Vorlagen aus `ui::ingame::formation_templates()`; im Lauf wählt `key F3` Extended Line, die Befehle tragen "Formation 2".
- Kampfregeln im Lauf C1M2 (Entscheidung 13.40, Bestätigung offen; Tests in `tests/game/test_weapons_combat.cpp` nur für Einheiten auf dem Ziel und für Strukturen als Ziel, ohne Test bleiben Rand des Ziels, unerreichbares Ziel und Halbieren der Formationsplätze): Arbeiter auf dem Wanzenloch und Krieger auf dem angegriffenen Soldaten versperrten jede Sichtlinie; ein verdecktes oder unerreichbares Ziel haftete, während ein Krieger im Team angriff; der Rand eines Lochs (Radius 5 m) verdeckte das Loch von jedem Platz aus; Plätze der Formation fielen bei engem Wegnetz ganz auf den Befehlspunkt. Nach den Änderungen fielen die Löcher 1, 5 und 4 im Abnahmelauf ohne Verluste und Loch 3 mit vier; alle Todesursachen dort sind Krallen der Krieger im Nahkampf (siehe Offen).
- Logzeile "Tod: Einheit N (Typ T) durch Typ Q von Einheit S (Typ U), Abstand D" je Tod (`ProjectileSystem::apply_damage`), damit Läufe die Ursache zeigen (Granate des Leutnants traf in einem Live-Lauf zwei eigene Soldaten, sonst Krallen der Krieger, Typ 148).
- Kommentare nach den Wünschen der Pakete: `game/events.h` (`UnitDamaged` a/b, `RetrievalState` value, `CaptureCollected` b, `HudState` je Druck, Rückholboot 0x518d70 statt 0x5048a0), `world/sse_file.h` (mal 0.01f), `mission/sequence_player.h` (Dauer des Ticks ohne Zeitfaktor).

### Ergänzungen der Integration (additiv)

- `tools/restta-scripts/c1m2-sieg.txt` aus dem Entwurf von `w8-c1m2` neu erzeugt (Weg über Knoten des Wegnetzes, Kameradrehung je Schritt, Formation, Zieltext je Loch, Rückholzone am Nachbarknoten MDoor mit Formation Circle, Ruf über command_14, Nachbesprechung, Übersicht und Besprechung C1M3), Stand im Kopf.
- Entscheidungen 13.32 bis 13.40 in architektur.md (Festlegungen der Pakete und der Integration).

### Offen nach Welle 8

- Kampagnensieg im Lauf: Am letzten Loch von C1M2 töten Krieger (35 Gesundheit) im Nahkampf Soldat um Soldat, je etwa 4 s, ohne dass das Team sie rechtzeitig tötet. Ursachen im Lauf nicht bis zum Ende getrennt: kein Trennen der Einheiten (Bugs stehen auf ihrem Opfer), keine Vergeltung auf Schaden (`fn_4a5280`/0x219 nicht gelesen), Granaten des Leutnants mit Radius 15 m auch gegen Bugs im eigenen Team, Mindestabstand der Gewehre (1,25 bzw. 1,5 m) für das Opfer selbst. Ohne Sieg liefen Rückholzone am Knoten (Ready, `command_14`), ret-in, Nachbesprechung nach einem Sieg, `inplay.plt` mit C1M3 und Besprechung C1M3 im echten Lauf nie; belegt nur in den Tests von `w8-rueckholung`, `w8-hud`, `w8-c1m2` und `w8-nachbesprechung`.
- ENDGAME im Durchlauf: "Schaden 592" bei 0 Toten (Welle 7: 0). Im Bild schießt das Strike-Team auf ein großes Objekt am Bildrand oben rechts; vermutet ist die Randtoleranz aus 13.40 (b), die Ziele mit großem Radius jetzt sichtbar macht. Nicht untersucht.
- Zieltext C1M2: "There are 6 Bugholes left" nach dem DropShip, obwohl die Karte fünf Löcher hat und das Skript 5 zählt (`missions/c1m2` hat sechs Wanzenloch-Dateien); nach dem ersten Loch stimmt die Zahl (4). Ursache nicht untersucht.
- Kamera-Einhänger der Sequenzen (13.28) nicht verbunden: kein Lauf belegt die Freigabe; Landungsschiffe und Rückholboot fliegen außerhalb des Bildes.
- Sequenzklassen ohne Umsetzung (C2M3Terran, FlareEffect2, ssc1m4TRUCKDROPIN), Anlegen von Türen und Owen in C1M6 (ohne 0x93d bleibt C1M6 in Zustand 0xe), `c1m4_sse_attach`/`detach` (Transporter fahren nicht sichtbar), Truck-Knopf als Quelle der Sonderbefehle in C1M4, Stimme 0x3a/0x3b beim Ruf, Sperren der Kanten im Wegnetz bei Lock/Unlock, UnitAwake für C1M3, Marken ohne eigene Art (`c1m6_*`, `c1m7_*`, `c1m1c_zone_icon`).
- Picker trifft Strukturen nicht als Befehlsziel (Verbindung 4 der Vorbereitung); die Löcher fallen ohne Befehl.
- Wünsche der Pakete an gemeinsame Header: `WeaponState` mit Höchstvorrat und aktivem Platz, `MissionResult::result_line` und Werte je Soldat (Neustarts, Löcher, Fänge, Erfahrung), `FrontEnd::launch_unchecked`, eigene Art für das Binden an eine Komponente einer laufenden Sequenz, Quelle "gezeigt, aber gesperrt" der Sonderbefehle.
- Befunde der Pakete für architektur.md 16 (Zeitbasis der Sequenzen, Tabelle 0x5b8620, +8 zählt Terraner, Klassen 0xd8/0xd9/0xac/0xad/0xb0/0xba, Rückholboot 0x518d70, 0x935 ohne Absender, Ergebnistext nur im Endbildschirm 0x530d80) stehen in den Berichten (`work/welle8.json` des Haupt-Checkouts) und sind noch nicht eingetragen.
- Offene Fragen: Entscheidungen 13.27 bis 13.40.

## Vorschlag Welle 9: Meilenstein 7 "Kampagne spielbar" schließen

Ziel: der Kampagnensieg im echten Lauf per `--script` ohne Cheats (zuerst C1M2), danach Nachbesprechung, `inplay.plt` mit C1M3 und Besprechung C1M3 im Bild; alle übrigen Teile des Kriteriums sind belegt. Der Engpass ist der Kampf aus der Nähe, nicht Sequenzen, Rückholung oder HUD.

Architektur-Schritt vor Welle 9 (kein Paket):

- Header einfrieren: Trennen der Einheiten (Abstoßung in `mission/move`, wie das Original Einheiten auseinanderschiebt; am Original belegen), Schadensmeldung an das Opfer (Nachricht 0x219, Vergeltung) als Ereignis oder Feld in `game/units/unit.h`, `WeaponState` mit Höchstvorrat und aktivem Platz.
- Testrahmen "Gefecht mit echten Systemen": Bewegung, Bug-KI, Waffen und Geschosse eines Einsatzes ohne Fenster über eine feste Zahl Ticks (wie `--sweep`), mit Saat, damit ein Gefecht am Loch C1M2 als Test läuft und nicht nur im Lauf.
- Entscheidungen 13.27 bis 13.40 klären; Befunde der Welle 8 in architektur.md 16.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w9-trennen` | Einheiten schieben sich auseinander (Original lesen: Lauf- und Kollisionsteil von UNIMAN), Bugs halten im Nahkampf Abstand, Formation ohne Stapel | `mission/move.*`, Tests | zwölf Soldaten und drei Krieger auf engem Raum: kein Paar näher als die Summe der Radien nach 1 s |
| `w9-gefecht` | Vergeltung auf Schaden (0x219), Zielwahl der Soldaten gegen Bugs im Nahkampf, Explosive nicht auf Ziele neben eigenen Leuten (am Original belegen), Rücknahme der Notlösungen aus 13.40, wo das Original es anders macht | `game/weapons*`, `game/projectiles*`, Tests | Gefechtstest am Loch 2 von C1M2 mit echten Systemen: Leutnant lebt, Loch fällt |
| `w9-gefecht-test` | Test-Einhänger aus dem Architektur-Schritt: Einsatz ohne Fenster mit allen Systemen von `MissionSystems` über N Ticks, Befehle aus einer Liste | `app/mission_systems*` (nur Test-Einhänger), `tests/app/test_mission_fight.cpp` | C1M2 vom Start bis "Unit entering SS6" im Test |
| `w9-skripte-c2` | Missionsskripte C2M1 bis C2M7 (Klassen 15 bis 21) mit den gemeinsamen Ereignissen | `mission/scripts/c2m*`, Tests | jedes Skript bis Sieg im Test |
| `w9-skripte-c3` | Missionsskripte C3M1 bis C3M7 und ENDGAME (Klassen 22 bis 29) | `mission/scripts/c3m*`, `endgame*`, Tests | wie oben |
| `w9-sequenzen-rest` | Kamera der Sequenzen mit belegter Freigabe (13.28), C2M3Terran, Türen und Owen in C1M6, Binden an Komponenten (`c1m4_sse_attach`) | `mission/sequence_*`, Tests | C1M6 im Test über Zustand 0xe hinaus, Kamerafahrt der Sequenz mit Freigabe im Lauf |

Unabhängig baubar: jedes Paket hängt nur an den Headern des Architektur-Schritts und an Welle 2 bis 8. Die Integration von Welle 9 spielt `c1m2-sieg.txt` bis zum Sieg (Logmarke SUCCESS, `objectives` mit Ausgang gewonnen, `shot` des Endbildschirms), dann Nachbesprechung, `inplay.plt` mit C1M3 (byte-gleich gelesen) und Besprechung C1M3, wiederholt Durchlauf und Meilenstein 4 bis 6 und prüft auf dem XP-Testrechner, sobald es wieder läuft.
