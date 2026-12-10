# Eigene STTA-Engine (Branch `engine`, #3251): Welle 6

Teil von [docs/engine.md](../engine.md).

## Vorbereitung Welle 6 (3.12.)

Architektur-Schritt vor elf parallelen Paketen. Ziel der Welle ist Meilenstein 6 nach dem Kriterium der Schleife: ein geskripteter Lauf (`--script` mit `click`, `drag`, `key`, keine Cheats) durch das Training C1M1A bis zum Sieg, belegt durch die Logmarke "C1M1A: Mission completed" und ein Bild des Endbildschirms; Einheiten bewegen sich auf Befehl, Waffen schießen, Bugs handeln per KI. Zehn Pakete tragen den Meilenstein, `w6-indeo` beginnt Meilenstein 7. Aufträge mit vollständigem Text: `work/welle6.json` im Haupt-Checkout (nicht im Repo); Übersicht, Dateien und Verbindungen der Integration in `docs/engine/architektur.md` 14. Eingearbeitet ist die Rückmeldung der Abnahme vom 3.12.: Startschalter `--mission` (Paket `w6-zusammenbau`), `drag` statt `--drag` (erledigt), Kommas als Fehler beim Zeichnen der Glyphe in `ui/text.cpp` (Paket `w6-oberflaeche`), HUD-Ebenen melden sich bei der Debug-Schnittstelle an (Paket `w6-hud` liefert die Ebene, die Integration hängt sie über `DebugConsole::add_layer_source` an). Meilenstein 5 prüft die Abnahme mit; der Lauf `tools/restta-scripts/c1m1a.txt` ist nach diesem Schritt unverändert grün.

### Zielkette von C1M1A (Grundlage für den Umfang)

Gelesen am Nachbau (`src/re/game/text_4e.cpp`: `c1m1a_message_4e6b20`, `c1m1a_update_4e7680`, `fn_4e7bd0`, `c1m1a_begin_mission_4e7ab0`, `c1m1a_next_objective_4e8710`, `c1m1a_player_failed_objective_4e8680`, `c1m1a_player_stopped_4e83f0`, `c1m1a_get_rmb_event_4e8480`) und an den Logzeilen der Exe. Das Training ist eine Kette von Zielen im Feld `+0x48`; fast jeder Schritt wartet auf das Ende eines Sprechkopf-Dialogs (Sequenzen SS1 bis SS14, Logzeilen "C1M1A: Play SSn dialogue" und "C1M1A: End dialog C1M1A_Dialogue_SSn", Definitionen STTH_DEF ab `0x57a728`, je 24 Byte).

| Ziel `+0x48` | wartet auf | Auslöser | Paket |
|---|---|---|---|
| 0 | Anlegen: "C1M1A: Begin mission", Knoten "SS1", Sonderfigur (HUD `0x71d`), Major Reid, Skriptfahrt der Kamera (`camera_control_setup_4f18b0`, 10 s), Zieltext Locale `0x261 + 1` | Skript, Einheiten, Kamera | `w6-missionsskript`, `w6-einsatzeinheiten` |
| 1 | Zeitzähler `+0x40` über 1 s, dann Dialog SS1; dessen Ende schaltet weiter | Zeit, Dialogende (13.11) | `w6-missionsskript`, `w6-ton-einsatz` |
| 2 | Umsehen mit der rechten Maustaste (Bit `0x8000`, `c1m1a_get_rmb_event_4e8480`), dann Dialog (Ereignis `0x200`) | Geste, `GameEvent::CameraRotated` | `w6-hud`, `w6-missionsskript` |
| 3, 5, 7 | Bewegen (Bit `0x10000`), dann Anhalten: Geschwindigkeit unter der Grenze (`speed_sq_below_limit_4e83a0`) bzw. "Stop pressed"; zu spät: Fehlversuch | Befehle, Bewegung, Stop-Knopf | `w6-bewegung`, `w6-hud` |
| 4, 6, 8 | Schießstand: Klappziele (Typen `0x2a`, `0x2c`, Nachrichten `0x23b`, `0x241`), Verhaltensmodi Stealth, Aggressive, Berserk (Ereignisse `0x200000`, `0x400000`, `0x800000`), Treffer zählen (`send_255_equals_4e88e0`) | Waffen, Modusknöpfe | `w6-waffen`, `w6-hud` |
| 9 | Arbeiter-Bug im Käfig (`c1m1_bugcage.pow`, `c1m1a_respawn_worker_bug_4e8c30`) getötet ("Worker bug killed"), Dialog SS8 (Ereignis `0x100`), dessen Ende löst Ereignis `0x80000000` aus: "C1M1A: Mission completed", 0x924 mit 1 | Waffen, Bug | `w6-waffen`, `w6-bugs` |
| 10, 11 | Fehlversuch: unter zwei Fehlversuchen Ziel 11 (Wiederholen, altes Ziel nach `+0x50`), sonst 10 | | `w6-missionsskript` |

Folgen für den Umfang: Kritisch sind Einheiten (anlegen, zeichnen, wählen), Bewegen und Anhalten, Verhaltensmodi, Waffen gegen Zielscheiben und den Arbeiter-Bug, Dialogende und HUD-Knöpfe. Wanzenlöcher und die übrige Bug-KI braucht C1M1A nur für den Arbeiter-Bug; sie kommen in dieser Welle mit, sind aber nachrangig, ebenso die Einheiten aller 25 Einsätze und die Front-End-Nacharbeit außer den Kommas. Ob eine Welle für den Sieg reicht, ist offen: Bleibt die Kette hängen, schließt Welle 7 zuerst diese Lücken (architektur.md 14, Danach).

### Eingefrorene Header und Ergänzungen (architektur.md 7)

| Header | Inhalt | Umsetzung |
|---|---|---|
| `game/units/unit.h` | `Unit`, `UnitList`, Flags, Aufträge, Waffenplätze, `Heading` für Zwischenbilder | fertig (nur Header, Test `tests/game/test_unit_list.cpp`) |
| `game/events.h` | `GameEvent`, `EventQueue` (Leser mit eigenem Zeiger, zwei Ticks) | fertig (nur Header) |
| `mission/commands.h` | `Command`, `CommandSink`, `apply_command`, `DirectCommandSink` | fertig (nur Header) |
| `mission/script.h` | `MissionScript`, `ScriptHost`, `MissionStatus`, `SpawnRequest`, `DialogueDef` | `w6-missionsskript` |
| `mission/mission_task.h` (Ergänzung) | `MissionOutcome::LieutenantDead` (Ergebnis 3, Logzeile `0x584ee0`), `MissionHost::add_tick`, `set_loading_text`, `begin_end_fade`, `end_fade_done` mit Vorgaben | Task: fertig; Engine-Seite `w6-zusammenbau` |
| `mission/level_table.h` (Ergänzung) | `level_colour` (+0x24), `view_distance` (+0x58), alle 25 Zeilen mit Datentest gegen die Exe; `app::mission_view_settings` nimmt sie | fertig |
| `world/world.h` (Ergänzung) | `kInstanceHidden = 0x4` (vorher `0x10`, passte zu keiner Stelle) | fertig |
| `world/camera.h` (Ergänzung) | `GameCamera::Member`, `set_members` (Kameragruppen), Kommentar zur fernen Ebene korrigiert | `w6-einsatzeinheiten` |
| `core/debug_commands.h` (Ergänzung) | `Registry::add_target`, `resolve_target`, `targets` (Klickziele "art:name") | fertig (Test); Befehle `w6-zusammenbau` |
| `ui/frontend/front_end.h` (Ergänzung) | `FrontEndHost::write_platoon` | Engine-Seite `w6-zusammenbau`, Aufruf `w6-oberflaeche` |

### Entscheidungen 13.11 bis 13.14 (vom Orchestrator gesetzt, Bestätigung offen)

- 13.11: Ein Sprechkopf-Dialog endet nach der Länge seines Sprachsamples (WAV-Kopf), gleich ob ein Tongerät offen ist; ohne Datei 3 s.
- 13.12: Saat des Zufalls je Einsatz über `--seed N`, sonst aus der Uhrzeit wie das Original; Prüfläufe mit `--seed`.
- 13.13: Debug-Befehle der Pakete lesen nur; Prüfläufe ändern Zustand nur über `click`, `drag`, `key`; Klickziele liefern nur Bildschirmpunkte.
- 13.14: Spielstände nach `platoons/` im Spielordner, mit `--settings` daneben, bei gesperrtem Spielordner im Benutzerordner; dieser Ort wird zuerst gelesen.

### Weitere Festlegungen

- Modulkarte (architektur.md 2): `game` darf seit Welle 6 die Welt abfragen und Einheiten über `render/mesh_draw` und `SceneSink` zeichnen, `ai` darf die Welt abfragen; Wanzenlöcher liegen in `mission/bugholes` (sie lesen `mission/bughole_file.h`); Gesten der Maus liegen in `ui/ingame` statt `input/mission_gestures.h`.
- Debug-Befehle je Paket mit festen Namen (ein später angemeldeter Name verdeckt einen früheren): `units`, `unit` und Klickziel `unit:` (`w6-einsatzeinheiten`), `orders`, `path` (`w6-bewegung`), `weapons` (`w6-waffen`), `bugs` (`w6-bugs`), `objectives` (`w6-missionsskript`), `hud` (`w6-hud`), `sounds` (`w6-ton-einsatz`), Klickziel `world:` und Erweiterung von `state` (`w6-zusammenbau`).
- Gerüst des Abnahmelaufs: `tools/restta-scripts/c1m1a-sieg.txt` (`--mission C1M1A --seed 1`, wartet auf "C1M1A: Mission completed"); die Integration trägt Klickpunkte und Knöpfe ein.
- `app/mission_scene` bereitet `w6-zusammenbau` vor (Besitz von `UnitList`, `EventQueue`, `MsvcRand`, Phasengerüst); die Systeme der übrigen Pakete steckt die Integration ein (architektur.md 14, Verbindungen).
- Bauen: `w6-zusammenbau` und `w6-oberflaeche` bauen nur `restta_tests`, weil `restta` die Dateien beider braucht (`app/engine.cpp` bindet Front End und Schrift ein); den Lauf mit `--mission` prüft die Integration.

### Prüfung (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release), die zwölf Engine-Ziele: 0 Warnungen und 0 Fehler in `engine/`. `restta_tests` ohne `RESTTA_DATA` 890 ok, 0 Fehler, 108 übersprungen; mit `RESTTA_DATA=D:/Games/stta/restta` 998 ok, 0 Fehler, 0 übersprungen (neu: Header der Welle 6, `UnitList`, `EventQueue`, `apply_command`, Klickziele, Sichtweite und Levelfarbe gegen die Exe). `tools/check_xp.py` für alle zwölf Exes: XP ok.
- Meilenstein 5 unverändert: `tools/restta-scripts/c1m1a.txt` (Kopie mit eigenen Bildnamen `welle6-vorbereitung-*.png`) mit `--background --data D:/Games/stta/restta --settings <Temp>`: Exit 0, Einsatz C1M1A läuft, Zählungen wie nach Welle 5 (Start 3 Kacheln, 17 Kartenobjekte, Abstand 32,5; nach `KpPlus` 15,0), Bild gleich dem Stand von Welle 5. Spielordner danach ohne neue Datei.
- Trockenbau aller elf `RESTTA_ONLY`-Ausdrücke (je eigener Ordner, danach gelöscht): 11 von 11 ohne Warnung, `restta_tests` ohne und mit Daten grün. Linkproben (vorübergehende Testdateien, danach gelöscht) für die Pakete, die Welt, Wegnetz und Missionsdateien brauchen (`w6-bewegung`, `w6-waffen`, `w6-bugs`, `w6-missionsskript`, `w6-einsatzeinheiten`): 5 von 5 gelinkt und gelaufen. Maschinell geprüft: keine Datei in zwei Paketen, kein Ausdruck trifft eine Quelle eines anderen Welle-6-Pakets (auch nicht künftige Dateien unter den Präfixen `ui/ingame/`, `ui/frontend/`, `mission/scripts/`), jeder trifft die eigenen.
- Andere Systeme und XP-Testrechner nicht gebaut bzw. nicht gelaufen (ausgesetzt, 30.11. und 2.12.).

## Welle 6 (3.12.)

Elf Pakete parallel gebaut (Liste und Dateien: `docs/engine/architektur.md` Abschnitt 14), alle elf fertig, integriert von einem Agenten. Unfertige Pakete gibt es keine. Zusammengesteckt sind alle zehn Pakete für Meilenstein 6 in `app/mission_systems.h/.cpp`; `w6-indeo` (Meilenstein 7) ist eine Bibliothek mit Werkzeug, einen Filmspieler gibt es noch nicht. **Meilenstein 6 ist erreicht:** Das Skript `tools/restta-scripts/c1m1a-sieg.txt` spielt das Training C1M1A mit `--mission C1M1A --seed 1` nur über `click`, `drag` und `key` von der Landung bis "C1M1A: Mission completed" und `>[MISSIONCONTROLLER] ... SUCCESS!!`, danach steht die Nachbesprechung im Bild. Der Soldat läuft auf Befehl über das Wegnetz, die Smart Rifle feuert auf Klappziele und tötet den Arbeiter-Bug, Bugs handeln per KI. Einschränkung: Zielwahl und Angriff der Bugs sind nur in Tests belegt, im Lauf nicht beobachtet. In C1M1A gibt es nur den Arbeiter-Bug, der nach der Regel der KI nicht kämpft; in C1M3 wandern 17 Bugs per KI mit eigenen Aufträgen.

| Paket | Ergebnis |
|---|---|
| `w6-einheit` | `UnitDrawer`: Modell je Typ (Soldaten über `anims_rule`, Bugs feste Modelle), Animation je `UnitAnim` aus den Namenslisten der Exe (`unit_anim_table`, Soldaten `0x561884`, 14 Bug-Klassen), Lage über `yaw + pi/2` (`0x420980`), Detailstufe wie `fn_540eb0`, Waffe am Punkt "p", Auswahlring, Debug `unitdraw`, Werkzeug `restta_unitshot` |
| `w6-einsatzeinheiten` | Einheiten anlegen wie `fn_4edb00` Schritte 5 bis 8 (Platzierung, Kartenobjekte mit Klappzielen, Wanzenlöcher an Typ-9-Knoten, Strike-Team aus Zugplätzen 36 bis 56), `land_strike_team` (Formation Launch_V), Kameragruppen, Debug `units`, `unit`, Klickziel `unit:`; alle 25 Einsätze ohne Fehler |
| `w6-bewegung` | Wegsuche wie `fn_48b3c0` (12858 Suchen auf allen 25 Netzen gegen Breitensuche und Dijkstra), Route, Steuern wie `0x49c720`/`0x49c880`, Formationen, `UnitArrived`, `UnitStopped`, Debug `orders`, `path` |
| `w6-waffen` | Ausrüsten, Feuern mit `attack_check_flags_42d650`, Zielwahl nach Modus, Smart Rifle, Leichtgewehr, Werfer, Klaue, Klappziele (Klasse `0xf7`), Geschosse und Schaden, Debug `weapons` |
| `w6-bugs` | Bug-KI (Zielwahl `0x423260`, Zustände `0x4361e0`, Wandern), Wanzenlöcher nach `bh_*.txt` (318 Löcher aller Einsätze), Debug `bugs` |
| `w6-missionsskript` | `MissionController` (ScriptHost), Registrierung je Klasse, Skript C1M1A nach `0x4e6b20`/`0x4e7680`/`0x4e7bd0` mit 13 STTH_DEF und 58 wörtlichen Logmarken, Debug `objectives` |
| `w6-hud` | HUD aus `hud/hud.b2d` (22 Rahmen, 59 Knöpfe), Befehls- und Modusknöpfe, Zielzeile, Kompass, Sprechkopf-Rahmen, Gesten (Klick wählt, Rahmen, Rechtsklick befiehlt, Umsehen), Debug `hud`, Werkzeug `restta_hudshot` |
| `w6-ton-einsatz` | Sprechkopf-Abläufe (`audio/voice`, Ende nach Sprachlänge plus 0,25 s Ausblenden), Hörer an der Kamera, Ladegruppen, Musik des Levels, Brücke Ereignisse zu Effekten (`app/mission_audio`), Debug `sounds` |
| `w6-oberflaeche` | Kommas (Ursache Schriftwahl, nicht `text.cpp`), Besprechung `0x29` und Strike Team `0x2b`, Tooltips, Versionszeile, Ladegruppe 8 im Front End, Züge schreiben (`training.plt`, `inplay.plt`), Schatten wie das Original |
| `w6-zusammenbau` | `--mission NAME`, `--seed N`, Ladetexte der zehn Abschnitte, Schlussblende, Tick ohne Pause, Eingabe über `InputTask::deliver`, Spielstände nach 13.14, Klickziel `world:`, `state` im Einsatz, Texturen nach dem Einsatz frei |
| `w6-indeo` (M7) | Indeo-5-Dekoder: alle 2575 Bilder der drei Videos, bitgleich zu libavcodec auf allen Bildern mit Inhalt, 1,3 bis 1,6 ms je Bild; Werkzeug `restta_movieshot` |

### Prüfung der Integration (Build-Rechner, 3.12.)

- Voller Build ohne `RESTTA_ONLY` in `build/` (VS 2022, Win32, Release) mit `--clean-first`, die 15 Engine-Ziele `restta`, `restta_tests`, `restta_gltest`, `restta_platformtest`, `restta_b2d_compose`, `restta_texview`, `restta_scenetest`, `restta_menushot`, `restta_soundtest`, `restta_terrainshot`, `restta_mapshot`, `restta_modelshot`, `restta_unitshot`, `restta_hudshot`, `restta_movieshot`: 0 Warnungen (`/W4`), 0 Fehler; ebenso der letzte inkrementelle Build nach den beiden letzten Korrekturen (Tooltip, Marken aus Create).
- `restta_tests` ohne `RESTTA_DATA`: 1079 ok, 0 Fehler, 135 übersprungen. Mit `RESTTA_DATA=D:/Games/stta/restta`: 1214 ok, 0 Fehler, 0 übersprungen.
- `tools/check_xp.py D:/development/projects/re/re-stta/work/xp` für alle 15 Exes: XP ok.
- Meilenstein 6: `restta.exe --background --settings <Temp>/restta.ini --mission C1M1A --seed 1 --script tools/restta-scripts/c1m1a-sieg.txt` im Testordner: Exit 0. Logmarken in dieser Reihenfolge: "Einsatz geladen: C1M1A, 10 Schritte, 0.36 s", "Klappziele Typ 44 bei Nähe gesperrt: 6", "Typ 42 ... gesperrt: 6", "C1M1A: Dropship landed", "Strike-Team abgesetzt: 1 Einheiten bei (201.8, 280.0, 9.6), Formation Launch_V", Dialoge SS1, SS2, SS9, SS3, SS4, SS9, SS3, SS5, SS10, SS3, SS7, SS9, SS14, SS8 (dieselbe Folge wie der Test `mission: C1M1A Ablauf ...`), "Player stopped" dreimal, "Stealth mode", "Aggressive mode", "Berserk mode", "C1M1A: Worker bug killed ID=15" (163,1 s), "C1M1A: Mission completed" (186,2 s), `>[MISSIONCONTROLLER] ... SUCCESS!!`, ">Exiting mission controller<", ">Purging all texture data...", "Ende, Exit-Code 0". Kein Fehlversuch, keine Zeile "außerhalb des Wegnetzes". `weapons` zwischen den blauen Klappzielen (Aggressive, im Stand): 41 Schüsse, 39 Treffer; nach dem Tod des Arbeiter-Bugs: 154 Schüsse, 141 Treffer, 13 Fehlschüsse, 1 Toter. `sounds` während SS1: Ton 65, 2 Stimmen (Musik 10 und Sprache), Ladegruppe `0x04000000`, Hörer an der Kamera.
- Meilenstein 5 (Kopie von `tools/restta-scripts/c1m1a.txt` mit Bildnamen `welle6-m5-*`): Exit 0, Hauptmenü über Training bis C1M1A nur mit `click NAME`; Start (Bild 185, 32,5 m): 3 Kacheln, 8192 Dreiecke, 9 Kartenobjekte, 173 Polygone im Renderer; nach `drag` (Gieren 3,142 auf 1,942) und `key KpPlus` (Bild 214, 15 m): 10240 Dreiecke, 13 Kartenobjekte, 284 Polygone; die Bilder sind sichtbar verschieden (Soldat groß, anderer Ausschnitt).
- Meilenstein 4: `restta.exe --frames 400 --click 389,445,150 --settings <Temp>/restta.ini`: "Tonsystem: 44100 Hz, 2 Kanäle, gestartet", "Tonsystem: 12 Effekte der Ladegruppe 0x8 geladen" (Front End), "Musik 6 gestartet", beim Klick auf Training "Effekt 55 abgespielt", "Effekt 56 abgespielt", "Musik 6: 224476 Frames geliefert" (5,1 s), Exit 0. Im Einsatz: "Ton des Einsatzes: Ladegruppe 0x04000000, 14 Effekte geladen". Angehört hat niemand.
- Bug-KI im Lauf: `--mission C1M3 --seed 1`, nach 300 Bildern `bugs`: 18 Bugs unter der KI, 17 im Zustand "wandert" (4 davon mit laufendem Move-Auftrag der KI), der Arbeiter-Bug "ruht"; `orders`: 4 Einheiten mit Auftrag; 9 Wanzenlöcher angelegt.
- Spielordner nach allen Läufen ohne neue Dateien (Liste vorher und nachher gleich). Nicht gelaufen: XP-Testrechner, Linux, macOS (ausgesetzt).

### Screenshots und Logs

Unter `~/.claude/screenshots/re-stta/3251/` (nicht im Repo), alle aus `shot` (Rückpuffer, 640x480):

| Datei | zu sehen | fehlt oder falsch |
|---|---|---|
| `welle6-c1m1a-start.png` | nach der Landung (Bild 84): Soldat Johnny mit Smart Rifle auf dem Gras bei SS1, Kamera folgt ihm (32,5 m), Hallenwand oben; HUD: Strike-Team-Leiste rechts unten, Kompass rechts, Zielzeile (Locale-Zeile 611), leerer Sprechkopf-Rahmen rechts oben | Kamerafahrt des Skripts (nicht verbunden), Gesicht im Platz der Leiste |
| `welle6-c1m1a-ss1-sprechkopf.png` | während SS1 (Bild 104), gleich wie das Startbild | Sprechkopf ohne Gesicht und Beschriftung (die Sprache läuft laut `sounds`) |
| `welle6-c1m1a-ss2-bewegung.png` | Soldat gewählt (grüner Ring) auf dem Weg nach SS2, Kamera gedreht und auf 50 m; links die Befehlsknöpfe (rot) und Modusknöpfe | |
| `welle6-c1m1a-aggressive-feuer.png` | Soldat steht zwischen den blauen Klappzielen, gelbe Leuchtspur der Smart Rifle zum Ziel; Zielzeile des Ziels 6 (Locale-Zeile 616) | Klappziele selbst unsichtbar (`unitdraw`: `ohne_modell: 12`), nur die Sockel der Karte |
| `welle6-c1m1a-berserk-kaefig.png` | Berserk, Soldat auf der Rampe vor dem Käfig (`c1m1_bugcage.pow`), Zielzeile des Ziels 8 (Locale-Zeile 618) | Arbeiter-Bug im Käfig verdeckt |
| `welle6-c1m1a-ss8-ziellinie.png` | Soldat an der Ziellinie SS8 hinter dem Käfig, der tote Arbeiter-Bug liegt im Käfig; Zielzeile des Ziels 9 (Locale-Zeile 619) | |
| `welle6-c1m1a-endbildschirm.png` | Endbildschirm nach Sieg und Schlussblende: Nachbesprechung mit dem Erfolgstext (zwei Zeilen, `texts`), Strike-Team-Leiste | linke Hälfte schwarz; Leiste zeigt "12/12" und zwölf Gesichter statt des einen Trainingssoldaten (vermutlich der Kampagnenzug) |
| `welle6-m5-hauptmenue.png` bis `welle6-m5-einsatzbesprechung.png` | Menüweg bis zur Besprechung: Besprechung jetzt mit Karte `tacmap_C1M1A`, Text in Schrift 1, Strike Team 1/1 mit Typsymbol | |
| `welle6-m5-c1m1a-start.png`, `-gedreht.png`, `-kpplus.png` | Karte über den Menüweg: Start, gedreht, 15 m (Soldat groß mit Waffe) | |
| `welle6-c1m1a-sieg-restta.log`, `welle6-c1m1a-sieg-debug_out.txt` | Log und Ausgabe aller Debug-Befehle des Laufs für Meilenstein 6 | |
| `welle6-m5-restta.log`, `welle6-m5-debug_out.txt`, `welle6-m4-restta.log`, `welle6-bugs-c1m3-restta.log`, `welle6-bugs-c1m3-debug_out.txt` | Läufe für Meilenstein 5, 4 und die Bug-KI | |

### Behobene Brüche

- Die Systeme der Pakete waren nirgends zusammengesteckt (die Szene hatte nur Einhängestellen). Neu `app/mission_systems.h/.cpp` (`MissionSystems`): Ladeschritte Wegnetz, Verwaltung (Attribute, Waffenwerte, Formationen, Missionsdateien, Bewegung, Geschosse, Waffen, Bug-KI, Modellbibliothek je Einsatz, Zeichner), Ton, Objekte (Platzierung, Kartenobjekte, Knoten, Wanzenlöcher), Strike-Team (Zug, Waffen aus der Ausrüstung, Kampfwerte aus dem Werteblock, Kameragruppen, HUD, Gesten, Debug `units`), Skript (Steuerung, Ladegruppe, Create); Phasen A bis E; Zeichnen der Einheiten und Geschosse; HUD in der Ebene Oberfläche; Weltabfragen unter dem Zeiger (`WorldPicker` über die zuletzt gezeichnete Ansicht und `World::raycast`).
- `EngineMissionScene` (`app/mission_scene.h`): Einhänger für die Eingabe (`add_input_hook`), Empfänger der Belegung statt nur Debug-Log (`set_action_sink`, sonst wirkten V, C, X, Z nie), `attach` für die Systeme (Abbau vor Welt und Laufzeitzustand), `level()`, `world() const`.
- Skriptmarken ohne Empfänger: C1M1A sendet `launch_v`, `poptarget_23b`, `poptarget_241`, `cage_open`, `cage_close`, `WeaponSystem` hört auf `poptarget.raise`/`poptarget.enable`, die Landung setzt niemand um. Brücke `bridge_signals` in Phase D (Entscheidung 16 i). Ohne sie stand das Team bei (0, 0).
- Marken aus Create gingen verloren: Ereignisse der Ladeschritte tragen Tick 0, der erste `EventQueue::begin_tick` des Einsatzes verwirft sie. Folge: Die roten Klappziele blieben freigegeben und wurden auf dem Weg nach SS5 abgeschossen. Behoben, indem die Brücke direkt nach Create einmal läuft; danach "gesperrt: 6" für beide Farben im Log.
- `MissionRuntime::status` blieb leer (Steuerung hat einen eigenen Stand): Phase D kopiert `MissionController::status_view()`, damit `outcome()` den Sieg meldet und `state` Ziel und Dialog zeigt.
- Ladegruppe 8 doppelt: Engine lud sie beim Öffnen des Tons vor, das Front End lädt und gibt sie seit `w6-oberflaeche` selbst frei. Vorladen entfernt; Logzeile "Tonsystem: 44100 Hz, 2 Kanäle, gestartet".
- "Musik N: ... Frames geliefert" fehlte im Menüweg, weil das Front End die Ströme beim Ende von `0x22` schließt, bevor `close_audio` sie sieht: Zeile jetzt auch in `FrontEndHost::stop_music`. Neu je Effekt des Front Ends "Effekt N abgespielt".
- Tooltip "Launch Team!" blieb im Einsatz am Zeiger stehen: wird beim Anlegen der Szene geleert.
- Doppelte Logzeile zur Ladegruppe des Einsatzes entfernt (`MissionAudio` schreibt sie selbst).

### Ergänzungen der Integration (additiv)

- Debug-Schnittstelle: `state` hat im Einsatz die Zeile `dialog` (laufender Sprechkopf aus `MissionStatus::dialogue`, sonst `-`), damit ein Skript auf das Ende von SS3 und SS9 warten kann, die mehrmals vorkommen (`waitfor log` findet alle Zeilen seit dem Start). Neuer Befehl `nodes [NOTIZ|alle]` (Knoten des Wegnetzes mit Lage, Schaltern, Region; nur lesen). Das HUD ist eine Ebene der Debug-Schnittstelle (`click agg_1`, `ui`).
- Klickfolge des Abnahmelaufs: Kamera mit `key KpMinus` auf 50 m und per `drag ... right` in Laufrichtung gedreht, damit `world:X,Y` im Bild liegt; Zwischenpunkte, wo das Ziel zu weit weg ist.

### Offen nach Welle 6

- Sprechkopf ohne Gesicht und Beschriftung (`MissionStatus` trägt `DialogueDef` nicht, Wunsch `w6-hud`); Plätze der Strike-Team-Leiste ohne Gesicht und Rang.
- Klappziele, Wanzenlöcher und andere Strukturen ohne Modell (`unitdraw`: `ohne_modell: 12` in C1M1A); Käfig nur mit Animation Special/Idle (vermutet).
- Kamerafahrten der Skripte (`camera_move`, `camera_release`) sind nicht verbunden (die Steuerung beendet sie nach der Dauer, die Kamera folgt der Spielfigur); die Sperre der Eingabe während der Fahrt (`set_input_enabled`) wirkt darum nie; `camera_yaw`, `mouse_look`, `event_icon`, `poptarget_242` ohne Wirkung.
- Effekte zu Ereignissen (Schuss, Treffer, Tod) ohne Regeln, die Waffen sind stumm.
- Allgemein: Ereignisse aus Ladeschritten (Tick 0) verwirft der erste `begin_tick`; die Brücke umgeht das nur für die Skriptmarken. Gehört in die Vorbereitung von Welle 7 (z.B. `MissionRuntime::begin_tick` beim Start auf den Tick der Szene setzen).
- Nachbesprechung nach dem Training zeigt "12/12" und zwölf Gesichter statt des Trainingszugs.
- In Einsätzen ohne Landung im Skript (C1M2, C1M3 und weitere) steht das Strike-Team bei (0, 0, Bodenhöhe) außerhalb der Karte; Start der übrigen Einsätze fehlt (Risiko für Meilenstein 7).
- Bug-Daten der Platzierung (`configure_bug`) nicht verbunden (Zuordnung Index zu Einheit fehlt in `mission/units`); Lichter der Karte nicht an den Einheiten (festes Licht im Sichtraum wie `restta_unitshot`).
- Bewegung außerhalb des Wegnetzes fährt geradeaus (Entscheidung 16 b), im Abnahmelauf nicht mehr nötig.
- Angriff der Bugs im Lauf nicht beobachtet (nur Tests), C1M1A hat keinen kämpfenden Bug.
- Änderungswünsche der Pakete an eingefrorenen Headern und Spezifikationen (in den Berichten, nicht umgesetzt): `ai/formation_file.h` Suche ohne Groß-/Kleinschreibung, `world/camera.h` Zustand für die kopierte Gruppenliste, `game/events.h` eigene Arten statt `ScriptSignal` und Kommentar zu `0x93a` ("Stop pressed"), `mission/script.h` `DialogueDef` als Zeilenfolge und Konstanten für `hud_enabled`, `mission/level_table.h` (`+0x70`, `+0x74`, `+0x90`, `+0x94`, `alert_bugs`, `bug_limit`), `assets/pdo.h` (`extent` ist die Mitte der Hüllkugel), `Unit` (Trefferrichtung, Todesvariante, Panzerung), `ui/text.h` (`shadow_offset`, gedrehte Zeile), `SoundSystem` (Dialog-Bus, Ende-Empfänger, Spalten 2 und 4), `MissionHost::purge_textures`, Modulkarte (`mission/units.cpp` bindet `render/projection.h` ein). Befunde für architektur.md 16 aus allen elf Berichten (u. a. `send_255_equals_4e88e0` ist der Verhaltensmodus, kein Trefferzähler; `0x93a` ist "Stop pressed"; Formationsknöpfe sind Verhaltensmodi).
- Offene Fragen: Entscheidungen 13.11 bis 13.16.

## Vorschlag Welle 7: Meilenstein 7 "Kampagne spielbar"

Ziel: alle 25 Einsätze laden und laufen je mindestens 300 Ticks ohne Absturz (Testschalter, Log je Einsatz); Sieg führt in den nächsten Einsatz bzw. die Kampagnenseite; `.plt`-Spielstände werden im echten Ablauf geschrieben und byte-gleich wieder gelesen; Besprechungen mit Karte, Text und Zugplätzen; Videos über den eigenen Indeo-5-Dekoder (Intro-Filme und ein Missionsfilm als Bild belegt).

Architektur-Schritt vor Welle 7 (kein Paket):

- Ereignisse der Ladeschritte: `MissionRuntime` beginnt mit dem Tick der Szene, oder `EventQueue` behält Ereignisse mit Tick 0 bis zum ersten Leser; Test.
- Header einfrieren: Filmspieler (`video/movie_player.h`: AVI über `AviFile`, `Indeo5Decoder`, Ton über `audio/wav.h` mit `fmt` für einzelne Blöcke, Streaming-Textur), Einsatzstart je Level (`mission/start_positions.h`: Landung bzw. Startplatz des Strike-Teams), Durchlauf aller Einsätze (`--sweep`), Kampagnenablauf nach dem Ausgang (`game/flow.h`, Tabelle 3.7), `MissionStatus` mit Sprechkopf (`DialogueDef`) und offener Formationsleiste.
- Eingefrorene Header nachführen (Wünsche aus Welle 6, Liste "Offen nach Welle 6"), Befunde der elf Berichte in architektur.md 16, Entscheidungen 13.11 bis 13.16 klären.

| Paket | Inhalt | Dateien (unter `engine/`, Vorschlag) | Abnahme |
|---|---|---|---|
| `w7-film` | Filmspieler (T T11): AVI-Ton (MS ADPCM, `coefs[32][2]` gegen `audio::adpcm::Coef`), Bild über `Indeo5Decoder` in eine Streaming-Textur, Takt nach `strh`, Abbruch per Taste; Filmzustände der Wurzel statt Überspringen (13.3 aufheben) | `video/movie_player.*`, `game/flow.cpp` (Filmzustände), Tests | Intro-Filme laufen beim Start, `--shot` während Hasbro-, Bluetongue- und Intro-Film; ein Missionsfilm |
| `w7-einsatzstart` | Startplätze und Landungen aller 25 Einsätze (Skripte und Platzierung lesen, Strike-Team nicht mehr bei 0, 0), Kamera-Startpose | `mission/start_positions.*`, `mission/units.cpp`, Tests | alle 25 Einsätze: Strike-Team im Wegnetz, Datentest |
| `w7-durchlauf` | Testschalter `--sweep` (alle 25 Einsätze nacheinander je 300 Ticks, Log je Einsatz mit Einheiten, Fehlern, Bildzählung), Absturzschutz je Einsatz | `app/command_line.*`, `app/sweep.*`, Tests | Lauf über alle 25 Einsätze Exit 0, je Einsatz eine Logzeile |
| `w7-kampagne` | Ablauf nach dem Ausgang (Sieg: nächster Einsatz bzw. Kampagnenseite, Niederlage, Neustart), Nachbesprechung mit dem richtigen Zug, Beförderung und Debriefing-Punkte (K P6, `0x4b18f0`), `.plt` im echten Ablauf schreiben und lesen | `game/flow.*`, `ui/frontend/*`, `game/units/promote*`, Tests | Sieg in C1M1A führt nach C1M1B; geschriebener Spielstand byte-gleich wieder gelesen |
| `w7-skripte-training` | Skripte C1M1B, C1M1C, C1M1D (K P11 bis P13) nach dem Muster von C1M1A | `mission/scripts/*`, Tests | jedes Skript läuft mit Attrappen bis zum Sieg (Test) |
| `w7-skripte-kampagne` | Missionsskripte der Kampagne, zuerst die Ziele und Ausgänge (K P14 bis P34), soweit für Laden und Laufen nötig | `mission/scripts/*`, Tests | alle Skripte registriert, Create ohne Fehler |
| `w7-strukturen` | Modelle der Strukturen (Klappziele, Wanzenlöcher, Geschütze), Käfig-Animation am Klassencode `0x473b10`, Lichter der Karte an den Einheiten | `game/units/unit_draw.*`, `game/units/unit_anim_table.*`, Tests | Klappziele sichtbar, `ohne_modell: 0` in C1M1A |
| `w7-hud-ton` | Sprechkopf mit Gesicht und Beschriftung, Gesichter und Ränge in der Leiste, Effekte zu Schuss, Treffer und Tod (Regeln aus den Waffendaten), Kamerafahrten der Skripte mit Eingabesperre | `ui/ingame/*`, `app/mission_audio.*`, `app/mission_systems.*`, Tests | Bild des Sprechkopfs mit Gesicht; `sounds` zählt Effekte beim Schuss |
| `w7-besprechung` | Besprechungen aller Einsätze mit Karte, Text, Zugplätzen und Xenograph, Kampagnenseite | `ui/frontend/*`, Tests | Bild je Kapitel gegen das Original |

Unabhängig baubar: jedes Paket hängt nur an den eingefrorenen Headern und an Welle 2 bis 6; `w7-durchlauf` testet gegen eine Attrappe des Einsatzstarts. Die Integration von Welle 7 fährt `--sweep` über alle 25 Einsätze, C1M1A bis zur Kampagnenseite, und zeigt die Filme per `--shot`.
