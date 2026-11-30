# Neubau: Eingabe (Maus, Tastatur, Tastenbelegung, Kamerasteuerung)

Spezifikation für den Neubau in `engine/` (Branch `engine`, #3251). Grundlage: `docs/eingabe.md` (Geräteschicht BTINPUT), der 1:1-Nachbau in `src/re/game/*.cpp` und die Exe des Nvidia-Stands (`D:/Games/stta/restta/StarshipTroopers.exe`, SHA-1 `1e1ae372967b745f863bbb544d4cc2052ed85501`, gleich `stta-community-patch/work/nvidia`). Adressen gelten für den Nvidia-Stand. Funktionsnamen wie im Nachbau (`symbols/nvidia-StarshipTroopers-code.txt`, `progress/nvidia-StarshipTroopers-functions.csv`). Sprungmarken `L_xxxxxx` im naked asm des Nachbaus tragen die Adresse des Originalbefehls und dienen hier als Beleg für einzelne Zweige.

Bits: "Bit n" ist die Bitnummer (Bit 0 = Wert 1, Bit 2 = Wert 4), "Bit `0x..`" oder "Wert `0x..`" ist der Maskenwert.

Kennzeichnung: **belegt** heißt aus Code oder Datei gelesen, mit Adresse. **Vermutet** heißt Deutung ohne Beleg im Code; das steht dann ausdrücklich da.

Hinweis zum Namen `input_dispatch` (`0x5381c0`): Das ist nicht Eingabe-spezifisch, sondern das allgemeine Nachrichtensenden `message_deliver(ziel, nullptr, art, a, b)` mit rund 650 Aufrufern (`docs/frame.md`). Hier heißt es "Nachricht senden".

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

Es gibt **keine Datei mit Tastenbelegung**. Alle Tasten stehen fest im Code (Abschnitt 3.8). Gelesen in `D:/Games/stta/restta` am 30.11.2026:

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

## 3. Verhalten des Originals

### 3.1 Geräte und Abfrage (belegt, `docs/eingabe.md`)

- `input_init` `0x533590` legt DirectInput 7 an (`input_create_all` `0x532d90`), Maus (`input_create_mouse` `0x533180`, Typ 1) und Tastatur (`input_create_keyboard` `0x5332f0`, Typ 2). Die Geräteliste hat Platz für 3; Code greift teils über den Index zu: `input_device_at(0)` = Maus (`0x480d40`), `input_device_at(1)` = Tastatur (`input_flags_dispatch_47ec40`, `input_state_select_47e910`). Die Reihenfolge der Anlage ist also Teil des Verhaltens.
- Kooperativer Modus Standard: Maus exklusiv + Vordergrund (5), Tastatur exklusiv + Vordergrund + ohne Windows-Taste (`0x15`); Startschalter `nonexclusive` (`input_set_exclusive` `0x532d80`, Global `0x5ac65c`, Vorgabe 1): beide `0xA` (nicht exklusiv + Hintergrund).
- Je Frame einmal `input_poll` `0x533660` aus `game_frame` `0x402240` (vor den Logikphasen, `docs/start-und-schleife.md`). Ein Frame hat variable Länge, es gibt keinen festen Eingabetakt.
- Gelesen wird nur bei aktivem Fenster (`app_is_active` `0x533b10`, gesetzt aus `WM_ACTIVATE` in `window.cpp`). Je Gerät `Acquire`, `Poll`, `GetDeviceState`.
- Nach dem Lesen setzt das Original den Windows-Cursor in die Fenstermitte (`SetCursorPos`) und versteckt ihn (`SetCursor(nullptr)`). Der Spielcursor ist ein eigenes Sprite.

### 3.2 Gerätezustand (belegt)

Byte-Offsets der Gerätestruktur (Index x 4 aus `docs/eingabe.md`; bestätigt durch die Zugriffe in `input_update_47ed40`, `input_flags_dispatch_47ec40`, `input_state_select_47e910`, `state_input_messages_47dfe0`):

| Offset | Maus | Tastatur |
|---|---|---|
| `+0x00` | Typ 1 | Typ 2 |
| `+0x04` | Zeitstempel des letzten Lesens (float s) | ebenso |
| `+0x27c` | Tasten jetzt (Bit 0 links, 1 rechts, 2 Mitte) | Index des aktuellen Puffers |
| `+0x280` | gedrückt seit letztem Frame | Zeiger auf aktuellen 256-Byte-Puffer |
| `+0x284` | losgelassen seit letztem Frame | Zeiger auf vorigen Puffer |
| `+0x288` | Tasten im vorigen Frame | Puffer 0 (256 Byte), danach Puffer 1 bei `+0x388` |
| `+0x28c`, `+0x290` | Cursor x, y | |
| `+0x294`, `+0x298`, `+0x29c` | Rohbewegung x, y, Rad z dieses Frames (DirectInput-Zählimpulse) | |
| `+0x2a0` bis `+0x2a8` | dieselben als float je Sekunde | |
| `+0x2ac` bis `+0x2b8` | Cursorbereich: min x, min y, Breite, Höhe | |
| `+0x488` | | Rückruf nach dem Lesen (Y/Z-Tausch) |

Tastenabfragen (alle mit Index `& 0xff`, belegt):

| Funktion | Rückgabe |
|---|---|
| `table280_bit7_533480(dev, k)` | Taste gehalten: `aktuell[k] >> 7` |
| `table_280_not_284_5334d0(dev, k)` | gerade gedrückt: `(aktuell[k] ^ vorig[k]) & aktuell[k]` ungleich 0 |
| `table_284_not_280_5334a0(dev, k)` | gerade losgelassen: `(aktuell[k] ^ vorig[k]) & vorig[k]` ungleich 0 |
| `table280_284_clear_533500(dev, k)` | Taste in beiden Puffern auf 0 |
| `table280_byte_533550`, `byte_table280_set` `0x533570` | Byte lesen, schreiben (nur für den Y/Z-Tausch) |
| `shift_down_533860` | `0x2a` oder `0x36` gehalten |
| `ctrl_down_533890` | `0x1d` oder `0x9d` |
| `alt_down_5338d0` | `0x38` oder `0xb8` |

Folge (belegt aus der Puffer-Logik): Ein Drücken und Loslassen innerhalb eines Frames geht verloren, weil nur Momentaufnahmen verglichen werden. Die meisten Spielbefehle reagieren auf **Loslassen** (67 Aufrufer von `0x5334a0` gegen 47 von `0x5334d0`, CSV).

### 3.3 Mausbewegung und Cursor (belegt)

- Rohbewegung aus `DIMOUSESTATE`. Ist `g_mouse_accel` `0x5bc1d8` = 1, wird die Windows-Beschleunigung nachgebildet (`SPI_GETMOUSE` verdoppelt bzw. vervierfacht, `SPI_GETMOUSESPEED` * 0.1). `0x5bc1d8` liegt im nicht initialisierten Datenbereich (Wert 0 beim Laden) und hat im Nachbau keinen Schreiber; vermutet: im Original immer aus.
- Cursor = alter Cursor + Rohbewegung, geklemmt auf `[min, min + Größe - 1]`. Der Cursor bewegt sich also in Zählimpulsen der Maus, nicht in Pixeln des Desktops.
- Cursorbereich: Front End `0, 0, 640, 480` (`docs/eingabe.md`). Die Cursor-Wurzel setzt bei jeder Mausnachricht, wenn `0x5b1cd0` = 1, den Bereich auf `0, 0, Breite, Höhe` der Anzeige (`display_get` `0x402450` `+0x10`/`+0x14`, `set_4_fields_2ac_533820`, Zweig `L_479717`).
- Abweichung im Nachbau (Mausfix, `cursor.h`): Spielcursor folgt dem Windows-Cursor, abgebildet per `cursor_to_game`. Die Rohbewegung `+0x294`/`+0x298` kommt weiter aus DirectInput, Kamera und Bildrand rechnen damit.

### 3.4 Verteilung und Cursor-Wurzel (belegt)

- Einziger Empfänger der Eingabe: `input_listener_add_533730(1, 3, objekt)`, Maske 3 (Maus und Tastatur), Ziel das eigene Objekt der Cursor-Wurzel (Daten ab `0x5b1c30`), eingetragen von `fn_479580` bei Nachricht 1 (Anlage, Zweig `L_4795aa`); `0x533730` hat laut CSV nur diesen einen Aufrufer. `input_poll` sendet je Gerät mit passendem Typ Nachricht 7 (`a` = Empfänger, `b` = Gerät).
- `fn_479580` bei Nachricht 7: Maus (Typ 1) setzt Cursorbereich (oben), merkt vorige Position und Tasten (`0x5b1ce4`, `0x5b1ce8`, `0x5b1ce0`) und neue (`0x5b1cd8`, `0x5b1cdc`, `0x5b1cec`), startet die Cursoranimation (`timed_state_init_47a000`); Tastatur (Typ 2) startet `timed_state_3_begin_47a120`. Beides nur, wenn `0x5b1cd4` = 1. Danach Weitergabe von (7, Gerät) an den aktuellen Empfänger `0x5b1c4c`.
- `fn_479580` bei Nachricht 8 (Takt, Zweig `L_4797ca`), **Tooltip-Verzögerung**: Haben sich Cursor x, y und Tasten seit der letzten Mausnachricht nicht geändert, wächst `0x5b1c48` um die Framezeit; über 0.15 s (`0x55c5c0`) wird der Tooltip sichtbar (`0x5b1e0c` = 1, Deckkraft `0x5b1eac` = 0), danach steigt die Deckkraft um Framezeit x 10 (`0x55c3ec`) bis 1.0. Jede Änderung setzt Zeit und Sichtbarkeit zurück (`L_47988b`).

### 3.5 Texteingabe (belegt, `text_field_keys_406ac0`)

- Beim Anlegen eines Textfelds (`entry_c4_message_407060`, Schleife `L_40714f`) werden alle 256 Tasten in beiden Puffern gelöscht, damit eine gehaltene Taste nicht sofort tippt.
- Je Frame alle Codes 0 bis 255: neu gedrückt (`0x5334d0`) wird zur Eingabe und zur "gehaltenen Taste" (`+0x320`) mit Zeit -0.3 s; losgelassen löscht sie. Solange sie gehalten wird, wächst die Zeit um die Framezeit; über 0.03 s (`0x55c328`) wiederholt sie sich und die Zeit fängt bei 0 an. Erste Wiederholung also nach 0.33 s, danach höchstens einmal je Frame.
- Enter (`0x1c`) oder Ziffernblock-Enter (`0x9c`): Nachricht `0x8ab` an das Ziel des Felds (bestätigen). Esc (`0x01`): `0x8a5` an das Feld, `0x8ac` an das Ziel (abbrechen).
- Links `0xcb`/`0x4b`, rechts `0xcd`/`0x4d`, Pos1 `0xc7`/`0x47`, Ende `0xcf`/`0x4f` bewegen den Cursor `+0x324`; ohne Umschalt folgt der Anker `+0x328` (Markierung). Rücktaste `0x0e` und Entf `0xd3`/`0x53` löschen Markierung oder ein Zeichen. Die Ziffernblock-Codes zählen dabei mit; vermutet, nicht geprüft: DirectInput meldet sie unabhängig vom NumLock als Position.
- Zeichen: nur wenn beide Tabellen (mit und ohne Umschalt) für den Code ein Zeichen haben, Strg nicht gehalten ist und Platz ist (Grenze `+0x32c`, Puffer `+0x14`); eine Markierung wird ersetzt; Umschalt wählt die Tabelle.
- Befund: `char_table_lookup_407010` rechnet mit `char` mit Vorzeichen; Codes ab `0x80` lesen vor der Tabelle. Wirkt nicht, weil dort jeweils die obere, leere Hälfte der vorigen Tabelle liegt und die Prüfung beider Tabellen dann 0 ergibt (Tabellen in 2.3 hintereinander im Speicher).

### 3.6 Sprache und Tastaturlage (belegt bis auf die Deutung)

- Tasten sind Positionscodes (DIK = Scancode Satz 1, erweiterte Tasten mit `0x80`). Hotkeys liegen also auf derselben Stelle der Tastatur, unabhängig von der Beschriftung.
- Deutsch (Index 1): Rückruf `input_swap_keys_2c_15_401a90` am Tastaturgerät (`+0x488`, gesetzt mit `field488_set_from_flag_401ad0(1)`) tauscht nach jedem Lesen die Bytes für `0x2c` und `0x15` im aktuellen Puffer (nur bei Sprache 1). So wirkt die mit "Y" beschriftete deutsche Taste wie Y.
- An: `field488_set_from_flag_401ad0(1)` in der Nachrichtenfunktion des Federal Network `0x52abf0` (nach `L_52ae67`); aus: `(0)` in `0x52abf0` (`L_52ae89`) und in `sub_401700` `0x401700`. Wann genau welcher Zweig läuft: offen.
- Vermutet, nicht geprüft: Der Tausch ist für die Namenseingabe im Interface gedacht (deutsche Zeichentabelle setzt den Tausch voraus, siehe 2.3); im Einsatz liegen die Befehle Y (`0x15`) und Z (`0x2c`) dann auf den beschrifteten deutschen Tasten, falls der Tausch noch an ist.

### 3.7 Einsatz: Eingangsweg (belegt)

`st_UserInput` (Nachrichtenfunktion `0x480d40`, Tabelleneintrag `0xd1`) bekommt Nachricht 7 (Zweig `L_480ef0`):

- Tastatur (Typ 2): `st_user_input_47ca70(st, gerät)`.
- Maus (Typ 1) und Gerät 0: Cursor nach `st+0x48`/`st+0x4c`, dann `input_update_47ed40(st, gerät)`, danach Nachbearbeitung je Kommando `st+0x68` (z. B. `0x26e`).

### 3.8 Tastenbelegung im Einsatz (belegt, `st_user_input_47ca70`)

Ablauf je Frame in fester Reihenfolge. **Vorrang**: Ab dem Block "Befehle" (A) wird höchstens eine Taste je Frame ausgewertet; der erste Treffer sendet und kehrt zurück. Strg, Umschalt, Alt werden am Anfang gelesen (`ctrl_down_533890`, `shift_down_533860`, `alt_down_5338d0`). "los" = losgelassen (`0x5334a0`), "ab" = gedrückt (`0x5334d0`), "hält" = gehalten (`0x533480`). Ziele: Mission `0x5b7e88` (`global_5b7e88_get` `0x4effd0`), Kamera `0x5b7ecc`, HUD `0x5b7f08` (`global_5b7f08_thunk_4a71c0`), Welt `0x5b7ec4`.

Vorspann (alle Zeilen werden geprüft, keine Rückkehr außer wo genannt):

| Taste (DIK) | Kante | Bedingung | Wirkung | Beleg |
|---|---|---|---|---|
| `/` (`0x35`) | los | `0x58cd38`-Tabelle[4] = 1 oder `st[0]` Bit `0x40` aus | Schalter `st[0]` Wert `0x2`: an sendet `0x124` ("Computer") an Welt und das Ergebnis als `0x63b` an Kamera; aus sendet `0x11b` | Anfang bis `L_47cb15`; Deutung als Entwicklerfunktion vermutet |
| Esc (`0x01`) | los | `st[0]` Bit `0x200` | `0x934` an Mission, Rückkehr | `L_47cb15` |
| Leertaste (`0x39`) | los | Kommando `st+0x68` = `0x1e` | "Cancel command" (`state_reset_47ca20`, `obj_5b7f08_clear1d14`) | `L_47cb4e` |
| Esc | los | | `0x934` an Mission; dann bei Kommando `st+0x68` mit Eintrag 0 in Bytetabelle `0x47da84` (Index Kommando - 2, 0 bis `0x1f`) "Cancel command", sonst `0x925` an Mission | `L_47cb7b`; Deutung `0x934` = Sequenz überspringen (Empfänger `0x4ecc50` Endsequenz) belegt, `0x925` = Spielmenü vermutet |
| Ziffernblock - (`0x4a`) | ab / los | | `st[0]` Bit `0x80` setzen / löschen (gehalten) | `L_47cbec`, `L_47cc01` |
| Ziffernblock + (`0x4e`) | ab / los | | `st[0]` Bit `0x100` setzen / löschen | `L_47cc16`, `L_47cc2c` |
| | | Zustand `st+0x50` = `0xf` oder `0x10` | Rückkehr (Sondermodi, siehe 3.9) | `L_47cc42` |
| Tab (`0x0f`) | los | | `0x715` an HUD | `L_47cc42` |
| Leertaste | los | | `0x62c` an Kamera (Gruppe zentrieren) | `L_47cc6b` |
| Ziffernblock-Enter (`0x9c`) | los | | `0x62d` an Kamera (dynamischer Abstand) | `L_47cc91` |
| Ziffernblock - | ab | | `0x62e` an Kamera (Zoomstufe weiter weg) | `L_47ccba` |
| Ziffernblock + | ab | | `0x62f` an Kamera (Zoomstufe näher) | `L_47cce0` |
| Umschalt | jeden Frame | | `0x630(gehalten ? 1 : 0)` an Kamera | `L_47cd06` |
| Ziffernblock 1 bis 9 (`0x4f 0x50 0x51 0x4b 0x4c 0x4d 0x47 0x48 0x49`) | ab | | `0x631(n)` an Kamera, n = 1 bis 9 | `L_47cd06` bis `L_47ce84` |

Befehle (erster Treffer gewinnt, danach Rückkehr). `0x727(a, b)` an das HUD: b ist ein Befehlsbit (`1 << b`), a = 1 drückt die zugehörige HUD-Schaltfläche (Nachricht `0x81f` an Schaltfläche `+0x1d20 + 4b`), a = 0 führt den Befehl direkt aus, jeweils nur wenn das Bit für die Auswahl erlaubt ist (HUD-Zweig `0x4a7d30`). Welcher Befehl welches Bit ist: offen (HUD-Subsystem).

| Taste | Strg | Alt | sonst | Beleg |
|---|---|---|---|---|
| A `0x1e` | `0x727(0, 13)` | | `0x727(1, 2)` | `L_47ce84` |
| B `0x30` | | | `0x727(1, 10)` | `L_47ced6` |
| D `0x20` | | | `0x727(0, 9)` | `L_47cf04` |
| E `0x12` | `0x727(0, 2)` | | `0x727(0, 14)` | `L_47cf32` |
| F `0x21` | | | `0x727(0, 16)` | `L_47cf84` |
| G `0x22` | `0x727(1, 3)` | | `0x727(1, 4)` | `L_47cfb2` |
| H `0x23` | `0x727(0, 7)` | | `0x727(0, 0)` und `0x727(0, 1)` | `L_47d003` |
| I `0x17` | | | `0x727(1, 5)` | `L_47d06c` |
| J `0x24` | | | `0x727(0, 10)` und `0x727(0, 5)` | `L_47d09a` |
| K `0x25` | | | `0x727(0, 3)` | `L_47d0df` |
| L `0x26` | | | `0x727(0, 6)` | `L_47d10d` |
| M `0x32` | | | `0x727(1, 0)` | `L_47d13b` |
| N `0x31` | | | `0x727(0, 8)` | `L_47d169` |
| O `0x18` | | | Klang `0x3b` (`sound_play_slot_plain_4f4870`), `0x72c(1)` an HUD | `L_47d197` |
| P `0x19` | `0x727(1, 8)` | | `0x727(1, 6)` | `L_47d1c1` |
| Q `0x10` | | | `0x727(0, 11)` und `0x727(0, 4)` | `L_47d212` |
| R `0x13` | `0x727(0, 12)` | `0x727(1, 11)` | `0x727(1, 9)` | `L_47d257` |
| S `0x1f` | | | `0x727(1, 1)` | `L_47d2cc` |
| U `0x16` | | | `0x727(1, 7)` | `L_47d2fa` |
| W `0x11` | | | `0x73e` an HUD (`dispatch_73e_4ae2c0`) | `L_47d328` |
| Y `0x15` | | | `0x727(0, 15)` | `L_47d344` |
| 1 bis 9 (`0x02` bis `0x0a`) | `0x71b(n, 0)` | `0x71c(n, 0)` | `0x71a(n, Umschalt)` | `L_47d372` bis `L_47d6dc`; Alt hat Vorrang vor Strg |
| F1 bis F8 (`0x3b` bis `0x42`) | | | `0x731(0 bis 7)` | `L_47d6ea` bis `L_47d7ac` |
| `^`/Gravis (`0x29`) | | | `0x725` | `L_47d7c9` |
| V `0x2f`, C `0x2e`, X `0x2d`, Z `0x2c` | | | `0x728(0)`, `(1)`, `(2)`, `(3)` | `L_47d7e6` bis `L_47d83d` |

Danach ohne Rückkehr:

| Taste | Wirkung | Beleg |
|---|---|---|
| F10 `0x44` los | Taktische Karte weiterschalten, wenn `input_dispatch_1718_530d00` nicht 1 und `st+0x5c` Bit `0x40` aus: Zustand aus `0x4f78d0` (groß), `0x4f59c0` (klein), `0x4f9f00` (Zeitgeber), Klang `0x3b`, Log "st_UserInput(None->Timer)", "(BIG->Small)", "(BIG->Timer)", "(Timer->BIG)", "(SMALL->Timer)" (`0x568f2c` bis `0x568f9c`), danach `st+0x5c` Bit `0x80` | `L_47d85a` bis `L_47d942` |
| F9 `0x43` los | `0x732(1, 1)` an HUD, Rückkehr | `L_47d955` |
| F11 `0x57` los | Klang `0x3b`, `0x734(1, 0)` an HUD | `L_47d972` |
| Einfg `0xd2` los mit Strg | Namens-Osterei (`name_easter_egg_47c840`) | `L_47d9a4` |
| Pfeile `0xc8 0xd0 0xcb 0xcd` gehalten, nur mit `st[0]` Wert `0x2` (Schalter `/`) | Objekt aus `0x122` an Welt: `+0x84` -= / += 1.0, `+0x88` -= / += 1.0 je Frame; vorher beide auf 0 | `L_47d9c0` bis `L_47da73` |

Aus `Readme.txt` (Text der Installation, Zeilen 29 bis 52 und 276 bis 284) bestätigt: Leertaste richtet die Kamera auf die beste Gruppe, jeder Druck wählt die nächste; Ziffernblock-Enter schaltet den dynamischen Abstand ein; Umschalt + rechte Maustaste + Bewegung dreht die Kamera ("look around"); linke Maustaste auf Gelände halten zeigt die Formation, Bewegen dreht sie.

Andere Bildschirme (belegt, Kopfkommentare des Nachbaus):

| Bildschirm | Tasten | Beleg |
|---|---|---|
| Demo (`0xfb`) | Esc oder Leertaste ab: beenden (`0x404210`) | `demo_message_531420` |
| Videospieler im Interface (`0x32`) | Esc oder Leertaste ab | `entry_32_message_52d1a0` |
| Eintrag `0x2a` | Esc oder Leertaste los, Mausrad `+0x29c` | `entry_2a_message_51e550` |
| Eintrag `0x34` | Esc los | `entry_34_message_52b9f0` |
| Taktische Karten groß/klein (`0xc7`, `0xc6`) | F10 gehalten/los, Maus | `entry_c7_message_4f5a10`, `entry_c6_message_4f7c90` |

### 3.9 Maus im Einsatz (belegt, `input_update_47ed40`)

Reihenfolge je Frame:

1. `state_input_messages_47dfe0`: Sondermodus `st+0x50` = `0xf`: Rohbewegung als `0x252(dx, -dy)`, Rad als `0x254(1 oder 0, 0x14)`, Ziffernblock -/+ gehalten als `0x254(0 bzw. 1, 0)`, Linksklick `0x275(0, 1)`, Rechtsklick beendet den Modus (`reset_state_9_47df50`). Sondermodus `0x10`: Tasten links/rechts als `0x258(0x100 bzw. 4)`, Bewegung `0x257(dx, dy)`. In beiden Fällen Ende. Ziel `send_125_49ab80`. Was die Modi sind: vermutet direkte Steuerung (Zielen/Fahren), offen.
2. Cursor über HUD oder Kartenansicht (`point_hit_47f430`, nutzt `0x4f5900`, `0x4a72b0`, `0x4f7790`)? Wenn nicht: Ziel unter dem Cursor bestimmen (`hover_target_update_47dce0`, `pick_under_cursor_47fc30`, Reichweite 1000).
3. `input_state_select_47e910` (Auswahl und Ziehen), Felder in `st+0x5c`:
   - Links ab, nicht über HUD, rechts nicht gehalten oder Umschalt, kein Objekt unter dem Cursor (`+0x104` = 0, `+0x108` = 1), kein Kommando oder Kommando 1/2, HUD-Auswahl vorhanden (`obj_5b7f08_field30`): Ziehen beginnt (Bit 1, Wert 2), Startpunkt Welt `+0x114` aus `+0xf8`, Startpunkt Bildschirm `+0x120`/`+0x124`; `+0x60` = 1.4, wenn Kommando 1 oder 2 oder Alt gehalten (Formation mit Ausrichtung). Mit rechts gehalten und Umschalt zusätzlich Bit `0x10000`.
   - Links los: Ziehen endet. Ist `+0x60` < 0.4 und kein Rahmen offen: einfacher Zielpunkt (`copy_pos_47efe0`). Mit Rahmen: `screen_rect_update_47f090`; Rahmenfläche bis 16 (`0x55c568`) gilt als Klick (`rect_click_apply_47f4d0`: Auswahl, Angriff `0x264`, Bewegung `0x266`/`0x283`, Wegpunkte bis 8), größer als Rahmenauswahl (`screen_rect_select_47fe40`, bis 50 Objekte, Strg ergänzt).
   - Rechts ab: ist Wert `0x8` gesetzt und `0x4` nicht, dann `0x4` setzen, `0x10` löschen, Cursor nach `+0x120`/`+0x124`. Rechts los: `0x4` löschen, bei `0x8` auch `0x10` löschen und Cursor merken. Bedeutung von `0x8`: offen.
   - Mitte ab: `0x727(0, 16)` an HUD (wie Taste F).
   - Bit `0x200` = rechte Taste gehalten.
4. Kommando gewählt? Zeigermodus wählen (`state_select_47e0f0`, `mode_select_47e220`, `mode_set_47e8a0`) und damit das Cursorbild (Tabelle 2.2).
5. `input_flags_dispatch_47ec40` (Kamera mit Maustasten):
   - links und rechts gehalten, keine Umschalttaste, `st+0x5c` Bit 0 aus: `0x626(&dy)` an Kamera (Abstand über senkrechte Bewegung).
   - nur links: Rahmengröße nachführen (`size_state_47f010`).
   - nur rechts: `0x627(&dx, &dy)` an Kamera (drehen).
6. Bildrand: Wenn `st[0]` Bit 0 gesetzt, weder links noch rechts gehalten und Cursor auf einer Randzeile oder -spalte der Anzeige (y <= 0, y >= Höhe - 1, x <= 0, x >= Breite - 1, gegen `display_get`): `0x62a(&dx, &dy)` an Kamera. Wer Bit 0 in `st[0]` setzt: offen.
7. Mausrad: `send_626_by_sign_47ece0`: Rad z > 0 sendet `0x626(-10)`, z < 0 `0x626(+10)`, 0 nichts.

### 3.10 Kamerasteuerung (belegt, `fn_47aba0` und `fn_47b420`)

Kameraverwaltung "CameraState" (Daten über `+0x2c` -> `+8`, Feld `+0x00` = Schalter, `+0x34` = aktuelle Kamera, `+0x38` = Abstand, `+0x10` = Liste der Gruppen):

| Nachricht | Wirkung | Beleg |
|---|---|---|
| 8 (Takt) | ohne Bit `0x20`: Gruppen bilden (`collect_cluster_dispatch_47ab10`); Liste altern (`list_expire_47a670`) | Anfang |
| `0x626(&v)` | Bit 0 an: `0x616(&v)` an die Kamera; sonst Abstand += v, geklemmt auf [15, 50] (`clamp_float_47b3f0`), Bit 2 aus | `L_47acfd` |
| `0x627(&dx, &dy)` | Bits 0 und 3 aus: `0x617` (Orbit), sonst `0x618` (Blick); Bit 4 aus | `L_47ad6d` |
| `0x628`, `0x629` | `0x619`, `0x61a` an die Kamera (Winkel setzen; Sender unbekannt) | `L_47ad5a`, `L_47ad36` |
| `0x62a(&dx, &dy)` | Bit 0 an, Abstand 0, `0x614(1)` an die Kamera (`dispatch_614_47a770`), dann `0x61b(&dx, &dy)` | `L_47ad9e` |
| `0x62b(obj)` | Gruppe des Objekts zur aktuellen machen | `L_47add4` |
| `0x62c` (Leertaste) | Bit 0 an: Bit 0 aus, Abstand 7.5, `0x614(0)`; sonst Gruppen neu bilden und zur nächsten Gruppe wechseln (am Ende wieder die erste; ohne Gruppe neue anlegen), `0x614(0)` | `L_47ae07` |
| `0x62d` (Ziffernblock-Enter) | Bit 2 an (dynamischer Abstand) | `L_47aeaf` |
| `0x62e`, `0x62f` (Ziffernblock -, +) | Zoomstufe +1 (bis 3) bzw. -1 (bis 1), Abstand = 15, 32.5, 50 (`set_value_by_class_47a730`), Bit 2 aus. Stufe aus Abstand: unter 23.75 = 1, über 41.25 = 3, sonst 2 (`value_class_47a6f0`) | `L_47aeba`, `L_47aecb` |
| `0x630(s)` (Umschalt) | Bit 3 = s, Bit 4 aus | `L_47aeef` |
| `0x631(n)` (Ziffernblock) | `0x61c(n)` an die Kamera, Bit 4 aus | `L_47af10` |
| `0x632` | Bit 4 umschalten | `L_47af32` |
| `0x633` bis `0x641` | weitere 15 Fälle (u. a. `0x61d`, Bits 1 und 5, `0x63b`) für Skripte und Sondermodi | Sprungtabelle `0x47b348`, nicht ausgewertet |

Aktuelle Kamera (Objekt mit Zielpunkt `+0x10..+0x18`, Gierwinkel `+0x1c`, Nickwinkel `+0x20`, Blicknicken `+0x44`, Blickgieren `+0x4c`):

| Nachricht | Wirkung | Beleg |
|---|---|---|
| `0x613` | Zielpunkt und Winkel setzen | Anfang |
| `0x614(a)` | a ungleich 0: Zielpunkt aus Merkpunkt `+0x28..+0x30`, Bit 0 aus | `L_47b4e9` |
| `0x615` | Kamera fortschreiben (`camera_update_47bfa0`: Folgen, Orbit, Höhe über Grund, Ausrichtung auf Ziele) | `L_47b52d` |
| `0x616(&v)` | Ziel z -= v (Höhe im freien Modus) | `L_47b510` |
| `0x617(&dx, &dy)` | Nicken += dy x 0.01 (`0x55c31c`), geklemmt [0, π/2]; Gieren -= dx x 0.01, auf einen Umlauf gefaltet (`float_range_wrap_47bce0`); Ziel nachführen (`orbit_target_offset_47bd50`) | `L_47b53b` |
| `0x618(&dx, &dy)` | Blicknicken -= dy x 0.01, geklemmt [0, π]; Blickgieren -= dx x 0.01, gefaltet | `L_47b5a3` |
| `0x619(&w)`, `0x61a(&w)` | Nicken bzw. Gieren = w | `L_47b5eb`, `L_47b60a` |
| `0x61b(&dx, &dy)` | Schwenk: vorwärts um Framezeit x dy x -3 (`0x55c778`), seitwärts um Framezeit x dx x 3 (`0x55c340`), Framezeit gekappt auf 0.07 s (`frame_seconds_capped`, `0x55c77c`) | `L_47b629` |
| `0x61c(n)` | Voreinstellung: Grundwinkel aus der mittleren Richtung der Gruppe (`list_avg_vec3_47bb20`, Arkuskosinus von x/Länge, negiert bei y < 0), dann Gieren = Grund + Versatz, Nicken = 0.5; Versatz je n: 1 = 3π/4, 2 = π, 3 = 5π/4, 4 = π/2, 5 = π mit Nicken π/2 (Draufsicht), 6 = 3π/2, 7 = π/4, 8 = 0, 9 = 7π/4 | `L_47b67a` bis `L_47b7f7`, Konstanten `0x55c774`, `0x55c338`, `0x55c770`, `0x55c3c0`, `0x55c76c`, `0x55c5b0`, `0x55c768` |
| `0x61d` bis `0x625` | Skript- und Sonderfälle | Sprungtabelle `0x47bafc`, nicht ausgewertet |

Vermutete Deutung von Schalter Bit 0: "freie Kamera", ausgelöst durch Bildrandschwenk, beendet durch Leertaste. Belegt sind nur die Bitwechsel.

Zahlen zum Zeitverhalten (belegt): Rad und Zoomstufen springen ohne Glättung; Drehen und Schwenk hängen an der Rohbewegung je Frame, der Schwenk zusätzlich an der Framezeit. Bildrandschwenk geschieht nur, solange die Maus gegen den Rand bewegt wird (Bewegung 0 ergibt 0). Drehgeschwindigkeit 0.01 rad je Zählimpuls, also abhängig von der Auflösung der Maus.

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Ein Modul `engine/input/` ohne Betriebssystem-Code. Plattformteile (Rohbewegung, Cursor verstecken, Fokus) nur über `engine/platform/platform.h`.
- Takt statt Frame: Die Engine tickt fest mit 30 Hz (`engine/main.cpp`). Die Eingabe sammelt alle Ereignisse zwischen zwei Takten und bildet daraus genau eine Momentaufnahme `InputFrame`. Kanten gehen dabei nicht verloren: Drücken und Loslassen im selben Takt ergeben beide Kanten (Abweichung zum Original, bewusst; die Logik "erst los, dann Befehl" bleibt gleich).
- Codes bleiben DIK-Positionen (`platform::Key`, bereits so in `platform.h`). Die Belegung wird als Tabelle im Code geführt (Abschnitt 3.8), nicht als verstreute `if`-Kette; Reihenfolge und "erster Treffer gewinnt" bleiben.
- Kamerasteuerung als reine Rechnung (Winkel, Abstand, Modi), ohne OpenGL. Die Welt wendet das Ergebnis an.
- XP und OpenGL 2.1 berühren die Eingabe nur über die Plattform: Rohbewegung per Raw Input (`RegisterRawInputDevices`, `WM_INPUT`, ab XP vorhanden; `check_xp.py` prüft die Importe), unter SDL2 relative Mausbewegung.

### 4.2 Plattform: benötigte Ergänzungen (Wunsch an den Plattform-Agenten)

```cpp
// engine/platform/platform.h (Ergänzung)
enum class EventType { /* ... */ MouseDelta };  // dx, dy: Rohbewegung in Zählimpulsen (WM_INPUT / SDL xrel), auch am Bildrand
enum class CursorMode {
    Normal,    // Systemcursor sichtbar (Fenster, Menüs ohne eigenen Cursor)
    Hidden,    // Systemcursor versteckt, Position weiter absolut (Front End mit Spielcursor)
    Captured,  // versteckt und im Fenster gehalten, MouseDelta läuft weiter (Einsatz, Bildrandschwenk wie im Original)
};
class Window {
public:
    void set_cursor_mode(CursorMode mode);
    // ...
};
```

### 4.3 Header und Kernschnittstellen (Skizze)

`engine/input/input_frame.h`: Gerätezustand je Takt.

```cpp
namespace restta::input {
using platform::Key;

enum Mod : uint8_t { ModShift = 1, ModCtrl = 2, ModAlt = 4 };

struct Rect { int x = 0, y = 0, w = 640, h = 480; };

struct MouseFrame {
    int x = 0, y = 0;          // Spielcursor, immer in [area.x, area.x + area.w - 1] usw.
    int dx = 0, dy = 0;        // Rohbewegung seit dem letzten Takt (Zählimpulse, wie +0x294/+0x298)
    int wheel = 0;             // Rasten, positiv vom Benutzer weg (Original: Vorzeichen von +0x29c)
    uint8_t buttons = 0;       // platform::MouseButton-Bits wie +0x27c
    uint8_t pressed = 0;       // wie +0x280
    uint8_t released = 0;      // wie +0x284
};

class InputFrame {
public:
    bool down(Key k) const;
    bool pressed(Key k) const;   // wie table_280_not_284_5334d0
    bool released(Key k) const;  // wie table_284_not_280_5334a0
    uint8_t mods() const;        // aus down(): Shift 0x2a/0x36, Ctrl 0x1d/0x9d, Alt 0x38/0xb8
    const MouseFrame& mouse() const;
    const std::vector<uint32_t>& text() const;  // Zeichen aus platform Text, falls genutzt (Abschnitt 7)
    double dt() const;           // Taktlänge in Sekunden
};

class InputSampler {
public:
    void set_layout(Layout layout);                          // Deutsch: Y/Z-Tausch wie 0x401a90, wenn eingeschaltet
    void set_yz_swap(bool on);                               // wie field488_set_from_flag_401ad0
    void set_cursor_area(const Rect& area);                  // wie set_4_fields_2ac_533820
    void set_view(int client_w, int client_h, const Rect* letterbox);
    void on_event(const platform::Event& e);                 // alle Ereignisse zwischen zwei Takten
    InputFrame end_tick(double dt);                          // Momentaufnahme mit Kanten, setzt Sammelwerte zurück
    void clear_keys();                                       // wie table280_284_clear_533500 für alle 256 Codes
};
}  // namespace restta::input
```

`engine/input/cursor.h`: Abbildung, Cursorbilder, Tooltip-Zeit.

```cpp
namespace restta::input {
// Fensterpunkt auf Spielcursor; Ergebnis immer im Bereich (wie re::cursor_to_game, src/re/game/cursor.h).
Point window_to_game(int cx, int cy, int client_w, int client_h, const Rect& area);

struct CursorSprite {          // ein Eintrag der Tabelle 0x565e98
    const char* file;          // z. B. "sprites/cursor/select2.ppm"
    int hotspot_x, hotspot_y;  // +0x04, +0x08
    int frames;                // +0x0c
    float v_start, u_size, v_size, frame_seconds;  // +0x14..+0x20 (Deutung vermutet)
};
enum class CursorId : uint8_t { Select, Hand, Move, MoveB, Attack, AttackCant, /* ... 31 Einträge */ AttackGround };
const CursorSprite& cursor_sprite(CursorId id);

class HoverTimer {             // fn_479580 Nachricht 8
public:
    void on_mouse(const MouseFrame& m);  // Änderung von x, y oder Tasten setzt zurück
    void tick(double dt);                // > 0.15 s: sichtbar, Deckkraft + dt * 10 bis 1
    bool visible() const;
    float alpha() const;
};
}
```

`engine/input/keyboard_layout.h` und `engine/input/text_edit.h`: Sprache und Textfeld.

```cpp
namespace restta::input {
enum class Layout { English, German };  // aus locale: Index 1 = German
// Latin-1-Zeichen für Positionscode und Umschalt; 0 = kein Zeichen (wie char_table_lookup_407010)
uint8_t char_for(Layout layout, Key key, bool shift);
void swap_yz(std::array<bool, 256>& keys);  // wie input_swap_keys_2c_15_401a90

enum class TextEditResult { None, Confirm, Cancel };  // 0x8ab bzw. 0x8a5/0x8ac
class TextEdit {
public:
    explicit TextEdit(int max_len);                     // Grenze wie +0x32c
    TextEditResult update(const InputFrame& in, Layout layout);  // Wiederholung 0.3 s + 0.03 s, Pfeile, Pos1, Ende, Rücktaste, Entf
    const std::string& text() const;                    // Latin-1
    int cursor() const;
    int anchor() const;
};
}
```

`engine/input/bindings.h`: Tastenbelegung als Daten.

```cpp
namespace restta::input {
enum class Trigger : uint8_t { Pressed, Released, Held };
enum class Action : uint16_t {
    CameraCenterGroup, CameraDynamicDistance, CameraZoomOut, CameraZoomIn, CameraShift, CameraPreset,
    HudCommand,        // a = Schaltfläche drücken (1) oder direkt (0), b = Befehlsbit
    SquadSelect, SquadAssign, SquadAlt,  // 0x71a / 0x71b / 0x71c, Parameter n und Umschalt
    HudSlot,           // 0x731(n)
    Formation,         // 0x728(n)
    HudToggle, HudMessage, Escape, CancelCommand, TacMapCycle, /* ... */
};
struct Binding {
    Key key;
    Trigger trigger;
    uint8_t mods_required;   // z. B. ModCtrl
    Action action;
    int16_t a, b;
    bool stop_after;         // erster Treffer beendet die Auswertung (Block "Befehle")
};
// Standardbelegung exakt wie st_user_input_47ca70, in derselben Reihenfolge (Abschnitt 3.8).
std::span<const Binding> default_mission_bindings();

class BindingEvaluator {
public:
    // Ruft sink für jede ausgelöste Aktion in Tabellenreihenfolge; beachtet stop_after.
    void evaluate(const InputFrame& in, std::span<const Binding> table, const std::function<void(const Binding&)>& sink) const;
};
}
```

Hinweis zu `std::span`: nur wenn der Compiler C++20 hat; sonst Zeiger und Anzahl. Beim XP-Build (`v141_xp` oder neuer mit `xp_thunks`) die verfügbare Sprachversion prüfen.

`engine/input/mission_input.h`: Eingabe im Einsatz (Ersatz für `st_UserInput`).

```cpp
namespace restta::input {
struct MissionContext {         // vom Spiel bereitgestellt
    int command;                // wie st+0x68
    int special_mode;           // wie st+0x50 (0xf, 0x10)
    bool cursor_over_hud;       // point_hit_47f430
    bool edge_scroll_enabled;   // st[0] Bit 0 (Herkunft offen)
    int screen_w, screen_h;     // display_get +0x10/+0x14
};
class MissionSink {             // Spiel und HUD implementieren das
public:
    virtual ~MissionSink() = default;
    virtual void action(const Binding& b, uint8_t mods) = 0;
    virtual void click(int x, int y, Mod mods) = 0;                         // rect_click_apply_47f4d0
    virtual void drag_select(const Rect& r, Mod mods) = 0;                  // screen_rect_select_47fe40
    virtual void formation_drag(int x0, int y0, int x, int y, bool active) = 0;  // +0x60 = 1.4
    virtual void special_mode_input(const MouseFrame& m, uint8_t held_bits) = 0; // state_input_messages_47dfe0
};
class MissionInput {
public:
    void update(const InputFrame& in, const MissionContext& ctx, MissionSink& game, CameraControl& camera);
};
}
```

`engine/input/camera_control.h`: Kamerasteuerung (Ersatz für "CameraState" und die Nachrichten `0x614` bis `0x61c`).

```cpp
namespace restta::input {
struct CameraPose {             // Übergabe an die Welt
    Vec3 target;                // Zielpunkt
    float yaw = 0, pitch = 0;   // Orbit (+0x1c, +0x20)
    float look_yaw = 0, look_pitch = 0;  // Blick (+0x4c, +0x44)
    float distance = 32.5f;     // 15..50 (0 im freien Modus)
};
class CameraWorld {             // von der Welt bereitgestellt
public:
    virtual ~CameraWorld() = default;
    virtual bool group_direction(int group, Vec3& out) const = 0;  // list_avg_vec3_47bb20
    virtual int next_group(int current) = 0;                       // Gruppen bilden und weiterschalten
    virtual void follow(CameraPose& pose, double dt) = 0;          // camera_update_47bfa0
};
class CameraControl {
public:
    void wheel(int notches);                 // 0x626(-10 * notches): Abstand oder Höhe
    void drag_zoom(int dy);                  // beide Tasten: 0x626(dy)
    void drag_rotate(int dx, int dy);        // 0x627 -> Orbit oder Blick je nach Umschalt
    void edge_pan(int dx, int dy, double dt);// 0x62a -> freier Modus, Schwenk mit Faktor 3
    void center_next_group();                // 0x62c
    void dynamic_distance();                 // 0x62d
    void zoom_step(int dir);                 // 0x62e / 0x62f, Stufen 15 / 32.5 / 50
    void set_shift(bool held);               // 0x630
    void preset(int n);                      // 0x631 / 0x61c, n = 1..9
    void tick(double dt, CameraWorld& world);
    const CameraPose& pose() const;
    bool free_mode() const;                  // Bit 0
    bool dynamic() const;                    // Bit 2
};
}
```

### 4.4 Datenfluss

```
platform::Window::pump  ->  Event (Key, Text, MouseMove, MouseDelta, Buttons, Wheel, Focus)
        |
InputSampler::on_event (Y/Z-Tausch, Cursorbereich, Kanten sammeln)
        |  je Takt (30 Hz)
InputFrame
        |-- Oberfläche: Treffer, Schaltflächen, TextEdit, HoverTimer, Cursorbild
        |-- Front-End-Bildschirme: Esc / Leertaste
        '-- MissionInput (nur im Einsatz, nicht bei gesperrter Eingabe durch Skripte)
               |-- BindingEvaluator -> MissionSink::action (HUD, Auswahl) und CameraControl
               |-- Mausgesten -> MissionSink (Klick, Rahmen, Formation) und CameraControl
               '-- CameraControl::tick -> CameraPose -> Welt (Sichtmatrix, Renderer)
```

Abhängigkeiten: `input` hängt nur von `platform` (Typen), `core/log` und einer kleinen Vektorstruktur (`core` Mathematik) ab. Oberfläche, Spiel und Welt hängen von `input` ab, nicht umgekehrt; Rückwege nur über die Schnittstellen `MissionSink` und `CameraWorld`.

### 4.5 Entscheidungen mit Begründung

- **Cursor**: Im Front End absolut (Systemcursor versteckt, Spielcursor folgt dem Systemcursor, wie der Mausfix). Im Einsatz `Captured`, damit Rohbewegung am Rand weiterläuft und Bildrandschwenk und Drehen wie im Original funktionieren. Der Spielcursor bewegt sich dann aus der Rohbewegung mit einem Skalierungsfaktor (Vorschlag: 1.0 = Original, Option). Entscheidung (Abschnitt 7).
- **Kanten je Takt statt je Frame** (oben).
- **Belegung als Tabelle**: macht Prüfung gegen das Original zeilenweise möglich und erlaubt später eine Datei zum Umbelegen, ohne Verhalten zu ändern.
- **Keine DirectInput-Nachbildung**: Raw Input für Bewegung, Fensternachrichten für Tasten (Scancodes aus `lParam`, schon in `win32.cpp`).

## 5. Testideen

Ohne Spiel (in `engine/tests/`, ohne `RESTTA_DATA`):

- Kanten: Folgen von Ereignissen je Takt (ab, los, ab+los im selben Takt, gehalten über Takte) gegen erwartete `pressed`/`released`/`down`. Fokusverlust lässt alles los.
- Umschalt/Strg/Alt aus beiden Seiten (`0x2a`/`0x36`, `0x1d`/`0x9d`, `0x38`/`0xb8`).
- Cursorabbildung: Ecken, Rand, Größen 0 und 1, Letterbox (Testfälle aus `tests/tests.cpp` des Nachbaus für `cursor_to_game` übernehmen, als eigene Fälle neu geschrieben).
- Y/Z-Tausch nur bei Deutsch und eingeschaltet.
- Zeichentabellen: jede belegte Taste beider Sprachen mit und ohne Umschalt; Codes ab `0x80` ergeben 0.
- TextEdit: Wiederholung (erste nach 0.33 s, dann je 0.03 s, höchstens einmal je Takt), Pfeile, Pos1/Ende auch über Ziffernblock, Markierung mit Umschalt, Ersetzen der Markierung, Rücktaste am Anfang, Entf am Ende, Grenze, Strg blockt Zeichen, Enter/Esc-Ergebnis.
- Belegung: für jede Zeile aus 3.8 ein Fall (Taste, Kante, Modifikatoren -> Aktion mit a, b); Vorrang (Alt vor Strg bei Ziffern, Strg vor sonst bei Buchstaben); nur ein Befehl je Takt; Esc mit Kommando-Tabelle `0x47da84` (alle 32 Einträge).
- Mausgesten: Klick gegen Rahmen (Fläche 16), Formation (Alt oder Kommando 1/2, Schwelle 0.4), rechts gehalten blockiert Ziehen ohne Umschalt, Mitte = Befehl 16, Rad-Vorzeichen (-10/+10), Bildrand (vier Ränder, keine Taste gehalten, Bewegung 0 ergibt nichts).
- Kamera: Abstand [15, 50] beim Rad, Zoomstufen 15/32.5/50 und Klassen bei 23.75/41.25, Nicken [0, π/2], Blicknicken [0, π], Gieren gefaltet, Voreinstellungen 1 bis 9 mit Versatz und Nicken 0.5 bzw. π/2, Schwenk mit Faktor ±3 und gekappter Taktzeit 0.07 s, Bitwechsel bei Leertaste/Bildrand/Umschalt.
- HoverTimer: 0.15 s, Deckkraft-Anstieg 10/s, Rücksetzen bei Bewegung oder Taste.
- Cursortabelle: 31 Einträge, Dateinamen; mit `RESTTA_DATA` prüfen, dass jede Datei über die Dateischicht gefunden wird und der P7-Kopf zur Größe passt (Breite x Höhe x 4 + Kopf = Dateigröße).

Nur im Spiel:

- Gefühl von Drehen, Zoom und Schwenk mit echter Maus (Auflösung moderner Mäuse), Bildrandschwenk im Vollbild und im Fenster, Cursoranimation und Hotspots, Tooltip-Verzögerung, Texteingabe von Namen (Deutsch mit Umlauten), Fokuswechsel (Alt+Tab) ohne hängende Tasten, XP auf dem XP-Testrechner (Raw Input, kein Fokusklau beim Testlauf).

Vergleich gegen das Original:

- Gegenprobe mit dem Nachbau über `tools/run.ps1` im Haupt-Checkout: `STTA_RE_CLICK` setzt Klicks (auch rechts und Mitte über das vierte Feld), `STTA_RE_TRACE=mouse` protokolliert Cursor. Gleiche Klickfolge in `restta.exe` über einen eigenen Testschalter (Vorschlag: `--click x,y,takt[,maske]` mit derselben Syntax) und Screenshots vergleichen.
- Tasten: für den Vergleich fehlt im Nachbau ein Tastenschalter. Vorschlag für einen späteren Auftrag im Haupt-Checkout: `STTA_RE_KEY=dik,frame` analog zu `STTA_RE_CLICK` (setzt das Byte im Tastaturpuffer). Damit Kamera-Voreinstellungen, Zoomstufen und Leertaste per Screenshot im Trainingseinsatz (`tools/run.ps1 -Mission`) vergleichen.
- Kamerazahlen: Trace der Kameraverwaltung (Abstand `+0x38`, Schalter `+0x00`) und der Kamera (`+0x1c`, `+0x20`) im Nachbau gegen `CameraPose` bei gleicher Eingabefolge.

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Fertig, wenn |
|---|---|---|---|---|
| E1 | Plattform: Rohbewegung und Cursormodus | `EventType::MouseDelta`, `Window::set_cursor_mode` in `win32.cpp` (Raw Input, `ClipCursor`, `ShowCursor`) und `sdl2.cpp` (relative Maus); Absprache mit dem Plattform-Agenten | M | Testprogramm zeigt Deltas auch am Rand; `check_xp.py` für `restta.exe` passt; Lauf auf dem Build-Rechner im Fenster und Vollbild |
| E2 | InputSampler und InputFrame | `input_frame.h/.cpp`: Kanten je Takt, Modifikatoren, Rad in Rasten, Rohbewegung, Cursorbereich, `clear_keys`, Fokusverlust | M | Tests aus Abschnitt 5 (Kanten, Modifikatoren, Cursor) grün; keine Abhängigkeit außer `platform`-Typen |
| E3 | Cursor: Abbildung, Bildtabelle, HoverTimer | `cursor.h/.cpp`: `window_to_game`, Tabelle der 31 Cursorbilder als eigene Daten, `HoverTimer` | S | Tests grün; mit `RESTTA_DATA` werden alle 31 Dateien gefunden und der P7-Kopf passt |
| E4 | Tastaturlage und Textfeld | `keyboard_layout.h/.cpp` (US, DE, Y/Z-Tausch), `text_edit.h/.cpp` | M | alle TextEdit- und Tabellentests grün; Verhalten Zeile für Zeile gegen `text_field_keys_406ac0` abgehakt |
| E5 | Tastenbelegung | `bindings.h/.cpp`: `Action`, Standardtabelle aus 3.8 in Originalreihenfolge, `BindingEvaluator` | M | ein Test je Tabellenzeile, Vorrangtests, Esc-Tabelle mit 32 Einträgen |
| E6 | Kamerasteuerung | `camera_control.h/.cpp`: Verwaltung (Abstand, Stufen, Schalter, Gruppenwechsel über `CameraWorld`) und Kamera (Orbit, Blick, Voreinstellungen, Schwenk) | L | Kamera-Tests aus Abschnitt 5 grün; Welt-Agent bestätigt die Schnittstelle `CameraWorld`/`CameraPose` |
| E7 | Einsatz-Eingabe | `mission_input.h/.cpp`: Ablauf aus 3.9 (Sondermodi, HUD-Treffer, Ziehen, Formation, Kamera über Maustasten, Bildrand, Rad) und Aufruf der Belegung | L | Tests mit synthetischen `InputFrame`-Folgen und Attrappen für `MissionSink`/`CameraControl` grün |
| E8 | Testschalter und Vergleich | `--click` und `--key` in `restta.exe` (gleiche Syntax wie `STTA_RE_CLICK`), Vergleichsanleitung; Vorschlag `STTA_RE_KEY` für den Nachbau als eigenes Ticket | S | Klick auf das Optionssymbol (`554,445,400` im Original) öffnet in `restta.exe` dasselbe Menü, sobald die Oberfläche steht |

E2 bis E6 sind unabhängig voneinander baubar (nur Typen aus `platform.h`). E7 braucht die Schnittstellen aus E2, E5, E6 (Header reichen). E1 und E8 berühren Dateien anderer Agenten und brauchen Absprache.

## 7. Offene Fragen

1. Bedeutung der HUD-Befehlsbits `0x727(a, b)` für b = 0 bis 16 und der Nachrichten `0x715`, `0x71a`, `0x71b`, `0x71c`, `0x725`, `0x728`, `0x72c`, `0x731`, `0x732`, `0x734`, `0x73e`: zu klären bei der Analyse des HUD-Handlers `fn_4a73d0` `0x4a73d0` (Sprungtabelle `0x4a8fc8`) und im Spiel. Erst dann bekommen die `Action`-Werte sprechende Namen.
2. Wer setzt `st[0]` Bit 0 (Bildrandschwenk erlaubt) und Bit `0x200` (Esc nur an Mission)? Wer setzt Schalter Bit 0 der Kameraverwaltung außer dem Bildrand (`0x633` bis `0x641`)?
3. Sondermodi `st+0x50` = `0xf` und `0x10` (`state_input_messages_47dfe0`): welche Spielsituation (Vermutung: direkte Steuerung, Zielen oder Fahren)?
4. Y/Z-Tausch: in welchen Bildschirmen genau aktiv (Zweige in `0x52abf0`), gilt er auch im Einsatz? Für den Neubau: Hotkeys strikt nach Position oder nach Beschriftung?
5. Mausfix im Neubau: Spielcursor absolut (Systemcursor) oder aus Rohbewegung wie das Original? Wie wird die Drehgeschwindigkeit (0.01 rad je Zählimpuls) an heutige Mäuse angepasst (Option, Standardwert)?
6. Texteingabe: eigene Scancode-Tabellen wie das Original (nur US und DE, keine anderen Belegungen) oder Zeichen aus dem System (`EventType::Text`) gefiltert auf den Zeichensatz der Schrift?
7. Soll die Belegung über eine Datei änderbar sein (z. B. `restta-keys.ini` im Spielordner)? Das Original kennt das nicht.
8. Spieloptionen `Options` (`0x3c` Byte): gibt es ein Feld für Maus oder Kamera (z. B. `+0x28` = 1.0)? Leser der Felder noch nicht ausgewertet.
9. `g_mouse_accel` `0x5bc1d8`: wirklich nie gesetzt (Suche in der ganzen Exe nach Schreibzugriffen)?
10. Nicht verwendete Cursorbilder (`cursor.ppm`, `ingame.ppm`, `rotcur.ppm`, `zoomcur.ppm`, `camera.ppm` usw.): lädt sie eine andere Stelle (Front End, HUD)?
11. Welche Tasten wirken im Front End außerhalb von Textfeldern und Überspringen (z. B. Esc in Menüs über den Schaltflächenbaum)? Gehört zur Oberflächen-Spezifikation, Abstimmung nötig.
