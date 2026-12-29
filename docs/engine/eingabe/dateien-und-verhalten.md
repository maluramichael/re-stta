# Neubau: Eingabe (Maus, Tastatur, Tastenbelegung, Kamerasteuerung): Zweck, Formate, Verhalten (1 bis 3)

Teil von [docs/engine/eingabe.md](../eingabe.md).

## 1. Zweck und Grenzen im Original

Die Eingabe des Originals hat vier Schichten:

1. **Geräteschicht BTINPUT** (`0x532d80` bis `0x533b40`): DirectInput 7, je ein Gerät Maus und Tastatur, Zustand einmal je Frame lesen, Kanten bilden, Spielcursor führen (belegt, `docs/eingabe.md`).
2. **Verteilung**: `input_poll` `0x533660` schickt je Frame Nachricht 7 mit dem Gerät an jeden eingetragenen Empfänger. Eingetragen ist genau einer: die Cursor-Wurzel `0x5b1c30` (Nachrichtenfunktion `fn_479580` `0x479580`), die Cursorbereich, Cursoranimation und Tooltip-Verzögerung pflegt und die Nachricht an den aktuellen Empfänger `0x5b1c4c` (aktiver Bildschirm) weiterreicht.
3. **Verbraucher**: Oberflächen-Bausteine (Schaltflächen, Texteingabe `text_field_keys_406ac0`), Bildschirme des Front Ends (Esc/Leertaste zum Überspringen), im Einsatz das Objekt `st_UserInput` (Nachrichtenfunktion `0x480d40`) mit Tastatur `st_user_input_47ca70` und Maus `input_update_47ed40`.
4. **Kamerasteuerung**: Kameraverwaltung "CameraState" (Nachrichtenfunktion `fn_47aba0` `0x47aba0`, Objekt über `global_5b7ecc_get` `0x4f0030`) und die aktuelle Kamera (Nachrichtenfunktion `fn_47b420` `0x47b420`).

### Abgrenzung für den Neubau

Zu diesem Subsystem gehören:

- Gerätezustand je Takt: Tasten (256 Codes wie DIK), Maustasten, Cursor in Spielkoordinaten, Rohbewegung, Mausrad, Kanten (gedrückt, losgelassen), Umschalt/Strg/Alt.
- Cursorbereich, Abbildung Fenster auf Spielkoordinaten, Tabelle der Cursorbilder (welches Bild, Hotspot, Animation), Tooltip-Verzögerung.
- Tastaturbelegung: Sprache (Englisch/Deutsch), Vertauschung Y/Z, Zeichentabellen für Texteingabe, Bearbeitungslogik eines Textfelds (Cursor, Markierung, Wiederholung).
- Tastenbelegung im Einsatz (welche Taste welche Spielaktion auslöst) und die Mausgesten im Einsatz (Klick, Aufziehen, Halten mit Formation, Rechts ziehen, Mitteltaste, Rad, Bildrand).
- Kamerasteuerung: Abstand, Zoomstufen, Modi, Orbit- und Blickwinkel, Voreinstellungen auf dem Ziffernblock, Bildrandschwenk.

Nachbarn (nicht hier):

| Nachbar | Was dort liegt | Schnittstelle zur Eingabe |
|---|---|---|
| Plattform (`engine/platform/`) | Fenster, Ereignisse, Scancodes, Fokus, Cursor des Systems | `platform::Event`, `platform::Key`, neu: relative Mausbewegung und Cursormodus (Abschnitt 4.2) |
| Oberfläche (Meilenstein 3) | Schaltflächenbaum, Treffer, Nachrichten `0x821` (Maus drüber), `0x823` (Klick) aus `0x405890`/`0x405a80` | bekommt `InputFrame`, nutzt `TextEdit`, fragt "Cursor über HUD?" |
| HUD und Befehle (Meilenstein 6) | Ausführung der HUD-Befehle (`fn_4a73d0` `0x4a73d0`, Nachrichten `0x715` bis `0x73e`), Auswahl, Bewegung, Angriff | bekommt Aktionen aus der Tastenbelegung (Abschnitt 3.8) |
| Welt (Meilenstein 5) | Strahl unter dem Cursor (`pick_under_cursor_47fc30`, `pick_ground_point_47fd70`, `vec3_from_screen_47fac0`), Gruppenmitte, Sichtmatrix, Gelände | liefert Treffer und Zielpunkte, übernimmt Kamerawinkel und Abstand |
| 2D-Grafik und Texturen | Laden von `.ppm`/`.txf`, Zeichnen des Cursors und des Auswahlrahmens (`drag_rect_draw_47f250`) | bekommt Cursorbild, Bildindex, Position |
| Missionsskripte | Kamerafahrten (`camera_control_setup_4f18b0`, `camera_control_update_4f1c20`, `camera_control_end_4f1bc0`), Sperre der Eingabe (`set_input_locked_52cfe0`) | setzen Kamera und sperren die Spielereingabe |
| Lokalisierung | aktive Sprache (`locale_current_index` `0x4017b0`, Index 1 = `ger`, `docs/locale.md`) | wählt Tastaturbelegung |

Nicht übernommen (Entwicklerwerkzeuge, vermutlich im Spiel nicht erreichbar, nicht geprüft): Editor "Edit(Green)/Edit(Red)" (Tabelleneintrag `0xd2`, `entry_d2_message_481da0`, WASD, R, C, F, N, Maus mit `SetCapture`), Modellbetrachter "Camera" (Eintrag `0x21`, `entry_21_message_52d700`, Pfeile mit Umschalt, S, P, R, A, W) und der Schalter mit Taste `/` (Abschnitt 3.8, letzte Zeilen).

## 2. Dateien der Installation und Formate

Es gibt **keine Datei mit Tastenbelegung**. Alle Tasten stehen fest im Code (Abschnitt 3.8). Gelesen in `<game folder>` am 30.11.2026:

| Pfad | Anzahl | Größe | Inhalt | Beleg |
|---|---|---|---|---|
| `sprites/cursor/*.ppm` | 40 | 649 200 Byte | Cursorbilder, Format P7 | Tabelle `0x565e98`, geladen von `load_cursor_sprites_47a190` |
| `sprites/cursor/tcache/*.txf` | 27 | 371 124 Byte | Texturcache derselben Bilder | Format beim Textur-Subsystem |
| `Readme.txt` | 1 | 27 549 Byte | Abschnitt "COMMON CAMERA & CONTROL QUESTIONS" (Zeilen 29 bis 52) und Kamerafrage (Zeilen 276 bis 284) | Text der Installation |
| Registry `HKLM\software\BTS\Stuff`, Wert `Options` | 1 | `0x3c` Byte | Spieloptionen; ein Eingabefeld ist nicht belegt | `options_defaults` `0x402f10`, `registry_read_struct` `0x5317f0` |

Die Tabelle 2.2 nennt 27 verschiedene `.ppm` der 40 (31 Einträge, einige doppelt); genau diese 27 haben eine `.txf` in `tcache`. Ohne Verweis in der Tabelle liegen die übrigen 13: `cursor.ppm`, `ingame.ppm`, `pointer.ppm`, `rotcur.ppm`, `zoomcur.ppm`, `camera.ppm`, `handcur.ppm`, `select2a.ppm`, `attac.ppm`, `artillery.ppm`, `microrockets.ppm`, `cantmove.ppm`, `command.ppm` (ob sie anderswo geladen werden: offen).

### 2.1 Cursorbilder (`.ppm`, Kennung `P7`)

Kopf als Text, danach Pixel. Belegt an `select2.ppm` (65 621 Byte), `hand.ppm` (4 179 Byte), `move2.ppm`, `attackground.ppm` (16 467 Byte), `cursor.ppm` (65 551 Byte):

| Teil | Inhalt | Beleg |
|---|---|---|
| Zeile 1 | `P7` | alle fünf Dateien |
| Zeile 2 (optional) | Kommentar `# File created by Blue Tongue Software's PPM Photoshop format plugin.` | fehlt in `cursor.ppm` |
| nächste Zeile | Breite und Höhe dezimal, z. B. `128 128`, `32 32`, `64 64` | |
| nächste Zeile | `255` | |
| Rest | Breite x Höhe x 4 Byte | 65 621 = 85 Byte Kopf + 128 x 128 x 4; 4 179 = 83 + 32 x 32 x 4 |

Reihenfolge der vier Kanäle: beim Textur-Subsystem zu klären (nicht hier untersucht).

### 2.2 Cursortabelle in der Exe (`0x565e98`, 31 Einträge zu `0x24` Byte)

Geladen von `load_cursor_sprites_47a190` (Renderer-Eintrag `+0x7c`, Ziel `0x5b1c30 + 0x20 + 4 * index`), Ende `0x5662f4`. Die Felder nach `+4` werden in den Nachbau-Funktionen nicht gelesen, die Deutung ist darum vermutet, die Werte sind belegt (Speicherauszug der Exe).

| Offset | Typ | Werte | Bedeutung |
|---|---|---|---|
| `+0x00` | `const char*` | Dateiname, z. B. `sprites/cursor/select2.ppm` | belegt |
| `+0x04` | int32 | 0 oder -16 | Hotspot x (vermutet: Bildmitte bei 32 Pixel Breite) |
| `+0x08` | int32 | 0, -12 oder -16 | Hotspot y (vermutet) |
| `+0x0c` | int32 | 1, 4 oder 8 | Anzahl Animationsbilder (vermutet; 8 bei den 128x128-Bildern) |
| `+0x10` | int32 | 0 | unbekannt |
| `+0x14` | float | 0.0 oder 0.5 | Startzeile im Bild (vermutet: zweiter Eintrag von `move2`/`select_active` beginnt bei v = 0.5) |
| `+0x18` | float | 0.0, 0.25 oder 0.5 | Breite eines Bildes in u (vermutet; 0.25 = 32 von 128 Pixel) |
| `+0x1c` | float | 0.0, 0.25 oder 0.5 | Höhe eines Bildes in v (vermutet) |
| `+0x20` | float | 0.1 oder 0.05 | Zeit je Animationsbild in Sekunden (vermutet) |

Einträge (Index: Datei): 0 select2, 1 hand, 2 und 3 move2, 4 attack2, 5 attack_cant, 6 und 7 select_active, 8 heal, 9 healno, 10 repair, 11 repair_cant, 12 retrieve, 13 retrieve_cant, 14 airstrike, 15 airstrike_cant, 16 attack2, 17 artillery_cant, 18 attack2, 19 microrockets_cant, 20 guard, 21 guard_cant, 22 medivac, 23 medivac_cant, 24 mind_control, 25 mind_control_cant, 26 lay_mine, 27 lay_mine_cant, 28 assignwaypoint, 29 assignwaypoint_cant, 30 attackground. Welcher Index wann gilt, entscheidet `mode_select_47e220` (Tabellen `0x566810` erlaubt, `0x566898` nicht erlaubt, je Kommando `+0x68`); das ist Spiellogik (Nachbar HUD und Befehle).

### 2.3 Zeichentabellen in der Exe (je 256 Byte, Index = Scancode)

Benutzt von `char_table_lookup_407010` (Belegt):

| Adresse | Sprache | Umschalt | Belegte Codes | Besonderheiten |
|---|---|---|---|---|
| `0x560c40` | nicht Deutsch | nein | 49, bis `0x39` | US-Belegung, Ziffern, `-=`, Buchstaben, `[];'`\,./`, `*` (`0x37`), Leertaste |
| `0x560d40` | nicht Deutsch | ja | 48 | US-Großbuchstaben und Sonderzeichen |
| `0x560e40` | Deutsch (Index 1) | nein | 49 | `0x0c` = ß, `0x1a` = ü, `0x27` = ö, `0x28` = ä (Latin-1) |
| `0x560f40` | Deutsch | ja | 49 | Ü, Ö, Ä, `!"§$%&/()=` nach deutscher Lage |

Die deutsche Tabelle legt y auf `0x15` und z auf `0x2c` wie die US-Tabelle; die Vertauschung Y/Z passiert vorher im Tastaturpuffer (Abschnitt 3.6). Für den Neubau werden eigene Tabellen nach den Standardbelegungen US und DE geschrieben (keine Spielinhalte).

Weiter in [Verhalten des Originals (3)](verhalten.md).
