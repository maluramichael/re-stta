# Verhalten des Originals (3)

Teil von [docs/engine/eingabe.md](../eingabe.md).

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

- Rohbewegung aus `DIMOUSESTATE`. Ist `g_mouse_accel` `0x5bc1d8` = 1, wird die Windows-Beschleunigung nachgebildet (`SPI_GETMOUSE` verdoppelt bzw. vervierfacht, `SPI_GETMOUSESPEED` * 0.1). `0x5bc1d8` liegt im nicht initialisierten Datenbereich (Wert 0 beim Laden) und hat im Referenz-Build keinen Schreiber; vermutet: im Original immer aus.
- Cursor = alter Cursor + Rohbewegung, geklemmt auf `[min, min + Größe - 1]`. Der Cursor bewegt sich also in Zählimpulsen der Maus, nicht in Pixeln des Desktops.
- Cursorbereich: Front End `0, 0, 640, 480` (`docs/eingabe.md`). Die Cursor-Wurzel setzt bei jeder Mausnachricht, wenn `0x5b1cd0` = 1, den Bereich auf `0, 0, Breite, Höhe` der Anzeige (`display_get` `0x402450` `+0x10`/`+0x14`, `set_4_fields_2ac_533820`, Zweig `L_479717`).
- Abweichung im Referenz-Build (Mausfix, `cursor.h`): Spielcursor folgt dem Windows-Cursor, abgebildet per `cursor_to_game`, in Engine und Referenz-Build durch die Mitte des Fensterpixels (+0,5, RST-5601). Die Rohbewegung `+0x294`/`+0x298` kommt weiter aus DirectInput, Kamera und Bildrand rechnen damit.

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

Andere Bildschirme (belegt, Kopfkommentare des Referenz-Builds):

| Bildschirm | Tasten | Beleg |
|---|---|---|
| Demo (`0xfb`) | Esc oder Leertaste ab: beenden (`0x404210`) | `demo_message_531420` |
| Videospieler im Interface (`0x32`) | Esc oder Leertaste ab | `entry_32_message_52d1a0` |
| Eintrag `0x2a` | Esc oder Leertaste los, Mausrad `+0x29c` | `entry_2a_message_51e550` |
| Eintrag `0x34` | Esc los | `entry_34_message_52b9f0` |
| Taktische Karten groß/klein (`0xc7`, `0xc6`) | F10 gehalten/los, Maus | `entry_c7_message_4f5a10`, `entry_c6_message_4f7c90` |

### 3.9 Maus im Einsatz (belegt, `input_update_47ed40`)

Reihenfolge je Frame:

1. `state_input_messages_47dfe0`: Sondermodus `st+0x50` = `0xf`: Rohbewegung als `0x252(dx, -dy)`, Rad als `0x254(1 oder 0, 0x14)`, Ziffernblock -/+ gehalten als `0x254(0 bzw. 1, 0)`, Linksklick `0x275(0, 1)`, Rechtsklick beendet den Modus (`reset_state_9_47df50`). Sondermodus `0x10`: Tasten links/rechts als `0x258(0x100 bzw. 4)`, Bewegung `0x257(dx, dy)`. In beiden Fällen Ende. Ziel `send_125_49ab80`. `0xf` ist das Zielfernrohr des MISt (belegt, RST-5681, `docs/engine/spielmechanik.md`), `0x10` vermutet direkte Steuerung (Fahren), offen.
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
