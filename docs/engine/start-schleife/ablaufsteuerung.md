# Ablaufsteuerung, Pause, Herunterfahren (3.7 bis 3.12)

Teil von [docs/engine/start-schleife.md](../start-schleife.md).

### 3.7 Ablaufsteuerung der Wurzel (belegt, `0x4025f0`)

Parameter: Art 5 kommt mit `a = Kind` (Klasse in `Kind+0x0c`) und `b = Ergebnis`. Beim Front End ist `b` ein Wert, beim Einsatz ein Zeiger auf einen Wert (`[ebp]`). `0x5b191c` hält den laufenden Übergangsbildschirm.

| Ereignis | Bedingung | Aktion |
|---|---|---|
| Art 1 | | Start wie 3.1.3, erstes Kind `0x22` (mit `a = 4`, wenn Filme laufen sollen) |
| Art 5, Kind `0x22` (Front End) | `b = 0` | Art 2 an sich selbst (Programmende) |
| | `b = 1` | `change_resolution_640x480_402e80`: Anzeige auf Benutzerauflösung (Renderertabelle `+0x1c` mit Größe 0, Flags `0x40`, Log "Changing to user defined resolution of 640x480 for the game." mit festen Zahlen), zentrieren, `0xe13` an den Baum, warmlaufen, Übergang `0x3b(a = 0x22, b = 0)` |
| | sonst | nichts |
| Art 5, Kind 4 (Einsatz) | immer zuerst | Anzeige auf 640x480 (Flags `0x83`), zentrieren, `0xe13` an den Baum ("VRAM flush", "Purged") |
| | `*b = 4` | wie Front End mit `b = 1`: Benutzerauflösung und Übergang `0x3b(0x22, 0)` |
| | `*b = 3` | Übergang `0x3b(a = 4, b = b)`, `0x111a(1)` an ihn, Blende auf 1.0 in 4.0 s mit Rückmeldung an den Übergang |
| | `*b = 2` | ebenso mit `0x111a(2)` |
| | sonst | Übergang `0x3b(4, b)`, `0x1117(1)`, `0x1118(1)`, `0x1115("Returning To HQ....")`, Blende auf 1.0 in 0.4 s mit Rückmeldung |
| Art 5, Kind `0xfb` (Demo) | | neues Front End `0x22(0, 0)` |
| Art 8 (eigener Frame-Zeitgeber) | jeden Frame | aktuelle Zeit als `ctime`-Text nach `0x5b1a21` |
| Art `0x11` | | Log "Alt-F4 ...", Art 2 an sich selbst |
| Art `0xe13` | | Schriften neu laden |
| `0x1113` (Übergang ist eingeblendet), `a = 0x22` | | Einsatz-Task 4 anlegen, dann `0x1114` an den Übergang |
| `0x1113`, `a = 4` | `*b` = 0, 2, 3 | Front End `0x22(0, 0)`, dann `0x1114` an den Übergang |
| | `*b = 1` | `0x5bb1a4 = 1`: Front End `0x22(3, 0)`; sonst Index aus `index_by_name_59647c_4f0380(objekt+0xd8)` des Objekts aus `0x4af440(0x5bb1a8)`: Index `0x18` -> `0x22(0, 0)`, sonst `0x22(1, b)`; dann `0x1114` an den Übergang |
| | sonst | nur `0x1114` an den Übergang |
| `0x1114` (Übergang ist fertig), `a` = 4 oder `0xfb` | | `0x5b191c = 0`, Blende auf 1.0 in 0.4 s |
| `0x1114`, `a = 0x22` | | `0x5b191c = 0`, Welt fortsetzen (`unk_5b18a8_set(0)`), Sperre des Teilbaums `0x5b7e88` lösen, Blende auf 1.0 in 0.4 s, Tonstrom starten (`sound_stream_close_then_play_field_70_4f2300`) |
| Art 2 | | Ton schließen, Spielerdaten und Listen frei, vier Schriften frei, Zeitgeber und Ansicht weg, `quit_request`, Warteschlange leeren, `0x5b1b24 = 0` (kein Art 5, die Wurzel hat keinen Elter) |

Damit ergibt sich dieser Ablauf (Zustände als Klassen der Kinder der Wurzel; die Namen "Einsatz", "Demo" und die Bedeutung der Ergebniswerte sind *vermutet*):

```
Start -> FrontEnd(0x22, Filme ja/nein)
FrontEnd --Ergebnis 0--> Ende
FrontEnd --Ergebnis 1--> Übergang(von 0x22) --eingeblendet--> Einsatz(4) anlegen --> Übergang ausblenden --> Welt läuft
Einsatz --Ergebnis 4--> Übergang(von 0x22) --> neuer Einsatz
Einsatz --Ergebnis 0..3--> 640x480 --> Übergang(von 4, Text bzw. 0x111a) --eingeblendet--> FrontEnd(Modus aus Ergebnis) --> Übergang ausblenden
Demo(0xfb) --Ende--> FrontEnd
Alt-F4 (Art 0x11) oder Fenster zu --> Ende
```

Wer den Demo-Task `0xfb` anlegt und wer `0x1114` mit `a = 0xfb` schickt, ist offen; die Daten dafür fehlen in der Installation (2.1).

### 3.8 Blende, Task `0x3a` (belegt, `fadeblank_message_403b00`, Zeichnen `debug_overlay_draw_403e30`)

Zustand (im Datenblock): `+0x04` Ansicht, `+0x08` Zeicheneintrag, `+0x0c` Frame-Zeitgeber, `+0x10` Textur, `+0x14` Modus, `+0x18` Ziel der Rückmeldung, `+0x1c`, `+0x20` freie Werte des Auftraggebers, `+0x24` Ton folgt der Blende, `+0x28` aktueller Wert, `+0x2c` Zielwert, `+0x30` Dauer in Sekunden.

- Art 1: `0x5b1bb0` = Instanz (für alle erreichbar über `0x1013` bzw. `global_5b1bb0_get`), Vollbild-Ansicht auf Ebene 10.0, Zeitgeber jeden Frame, Blende aus, Ton folgt (`0x1017(1)`), `0xe13` an sich selbst.
- `0x1014(a = {modus, ziel, x, y}, b = {_, zielwert, dauer})`: übernimmt die vier Wörter; bei Modus 1 auch Zielwert und Dauer. Helfer: `input_dispatch_1014_p4_404210(ziel, x, y, zielwert, dauer)` startet (Modus 1), `input_dispatch_1014_zero_4041f0` stoppt (Modus 0).
- Art 8 (jeden Frame) bei Modus 1: Schritt = `frame_seconds_get / dauer`. Ist der Wert gleich dem Ziel: stoppen und, wenn ein Ziel angegeben war, `0x1016` mit einer Kopie von `{modus, ziel, x, y}` an das Ziel. Sonst Wert in Richtung Ziel um den Schritt bewegen und am Ziel festhalten. Danach Effekt-Gesamtlautstärke = Wert, wenn `+0x24` = 1, sonst 1.0.
- Zeichnen bei Modus 1 oder 2: `fadeblank.ppm` vollflächig mit Farbe `((1.0 - wert) * 255) << 24 | 0xffffff`. Wert 1.0 heißt also durchsichtig (Bild voll sichtbar), 0.0 schwarz.
- `0x1015`: liefert den Modus; `0x1017(a)`: setzt `+0x24`; `0x1018`: liefert `+0x24`; `0xe13`: Textur über die Renderertabelle `+0x7c` neu laden.
- Derselbe Zeichenrückruf zeichnet Testanzeigen: ohne `0x5d2230` den Text "Version expired...", mit `0x5b1bb8` = 1 Ton-Debug, mit `0x5b1bb4` = 1 FPS, Treiberzeilen, `SOUND_MEM`, `SCHED`.

### 3.9 Übergangsbildschirm, Task `0x3b` (belegt, `entry_3b_message_52c400`)

Nur das Protokoll gehört hierher; Aufbau und Aussehen (`Interface.b2d`) gehören dem UI-Nachbarn.

- Art 1 `(daten, a = herkunft, b = ergebnis)`: Herkunft nach `+0x18`, Ergebnis nach `+0x1c`, Zeitgeber jeden Frame, Laufzeit `+0x14` = 0, alle Tonströme schließen, Text leeren (`0x1115`), Blende auf 1.0 in 0.4 s mit Rückmeldung an sich selbst und `x = 0`.
- Art 8: Laufzeit += `frame_seconds_get`.
- `0x1016` (Blende fertig): bei `x = 1` -> `0x1114(herkunft, ergebnis)` an den Elter und Art 2 an sich selbst; sonst `0x1113(herkunft, ergebnis)` an den Elter.
- `0x1114` (vom Elter, neuer Zustand steht): Blende auf 0.0 in 0.4 s mit Rückmeldung, `x = 1`.
- `0x1115`/`0x1116`: Textzeile 1 bzw. 2 (je 256 Zeichen) setzen; `0x1117`/`0x1118`: Schalter `+0x228`/`+0x22c` tauschen (alter Wert zurück); `0x1119`: `+0x22c` lesen; `0x111a`: `+0x224` setzen.

Zusammen mit 3.7 (belegt): Übergang blendet ein (0.4 s), meldet `0x1113`, die Wurzel legt den neuen Zustand an (der Einsatz lädt dabei synchron und zeichnet mit dem kleinen Frame), meldet `0x1114`, der Übergang blendet aus (0.4 s), meldet `0x1114` und beendet sich, die Wurzel blendet die neue Szene ein (0.4 s).

### 3.10 Pause der Welt (belegt, `unk_5b18a8_set` `0x402470`)

`0x5b18a8` != 0 überspringt die Objektphasen und das Setzen des Zeitfaktors (3.4). Setzer: Wurzel (setzt 0 bei `0x1114` von `0x22`), Einsatz `0x4edb00`, Task `0x34` (`entry_34_message_52b9f0`), `enter_screen_52c360`, Task `0x21` (`entry_21_message_52d700`), `fn_530d80`, `obj24_unblock_and_queue_531390`. Wann welcher 1 setzt, ist offen (*vermutet*: Pausenmenü und Laden).

### 3.11 Herunterfahren (belegt)

`game_shutdown` `0x402100`: Log, Wurzel zerstören (falls noch da), Fenster verstecken, Anzeige freigeben, Treiber entladen, Fenster zerstören, Locale frei, die drei `EXPORT/Pows`-Pfade auf 0, Log "Game Deinitialisation successfull.". `engine_shutdown` `0x533aa0`: Eingabe beenden, Pools frei, Speicher frei, `CoUninitialize`.

### 3.12 Fehler des Originals, die der Neubau nicht übernimmt

| Fehler | Beleg | Neubau |
|---|---|---|
| Ordner mit Punkt im letzten Namen gilt als Datei, Spiel startet im falschen Ordner | `set_working_directory` `0x533b60` | Spielordner = Ordner der Exe, unverändert |
| `strstr("sound")` trifft andere Schalter | `0x401b10` | Schalter als ganze Wörter |
| Zeilen vor `debuglog` gehen verloren | `0x401b10` | Log von Anfang an |
| float-Zeit seit Systemstart, Auflösung sinkt mit der Laufzeit | `0x533d10` | double, Zeit ab Programmstart (ABWEICHUNG) |
| TSC-Division läuft über | `0x5348a3` | kein TSC, Profiler über `now_seconds` |
| Profiler-"Mittel" ist die letzte Messung | `0x534a20` | echtes Mittel oder nur letzte Messung, aber so benannt |
| `bt_fatal` kehrt ohne `debuglog` zurück und das Spiel läuft weiter | `0x531f30` | Fehler immer loggen, schwere Fehler beenden geordnet |
| Zwei Root-Kinder landen in `0x5b1900` | Root Art 1 | getrennte Felder |
