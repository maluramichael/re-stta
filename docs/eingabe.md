# Subsystem Eingabe BTINPUT (Nvidia-Stand)

Nachgebaut in `src/re/game/input.cpp` (Geräte anlegen, Abfrage pro Frame, Mausfix), `input_setup.cpp` (Auf- und Abbau), `cursor.h` (Abbildung, getestet). Im Spiel geprüft am 28.11.2026: Start, Hauptmenü, automatischer Klick auf das Optionssymbol öffnet das Optionsmenü (Screenshot `klick-optionen-20s.png`), sauberes Ende. Beleg je Funktion: `ghidra/dump.py <adresse>`.

## Ablauf

- `input_init` `0x533590` ("BTINPUT: Initialising...."): Geräteliste `0x5bc1e0` (3 Zeiger) und Anzahl `0x5bc1ec` leeren, Empfängerliste `0x5bc1f0` anlegen (`0x53bf30`), `0x5bc1f8 = 1`, `input_create_all`.
- `input_create_all` `0x532d90`: `DirectInputCreateEx(instanz, 0x700, IID_IDirectInput7, &0x5bc1dc)` über den Import-Thunk `0x559966` (einzige Funktion, die die Exe aus DINPUT.dll importiert), dann Maus und Tastatur.
- `input_create_mouse` `0x533180` / `input_create_keyboard` `0x5332f0`: über die vtable von IDirectInput7/IDirectInputDevice7: `CreateDeviceEx` (`+0x24`, GUIDs `0x55d090`/`0x55d080`, IID `0x55d0e0`), Gerätestruktur vom Spiel-Heap (Maus 700 Byte Typ 1, Tastatur `0x48c` Byte Typ 2), `GetDeviceInfo` (`+0x3c`, nach `+8`, ohne gesetztes `dwSize`), `GetCapabilities` (`+0xc`, nach `+0x24c`), `SetDataFormat` (`+0x2c`, `c_dfDIMouse` `0x55d050` / `c_dfDIKeyboard` `0x55d068`), `SetCooperativeLevel` (`+0x34`), registrieren (`0x533800`).
- `engine_init` ruft `input_init` schon vor dem Fenster auf: `SetCooperativeLevel` scheitert dann (Meldung im Log auch im Original), `create_main_window` baut die Eingabe danach neu auf.
- `input_poll` `0x533660` (pro Frame aus `game_frame`): Geräte lesen (`0x532e30`, noch original), dann für jeden Empfänger der Liste und jedes Gerät mit `typ & empfänger+0xc`: `0x5381c0(empfänger+0x10, 7, empfänger, gerät)`. Original zusätzlich: bei aktivem Fenster Windows-Cursor in die Fenstermitte (`SetCursorPos`), `SetCursor(nullptr)`.
- `input_shutdown` `0x5335e0`: DirectInput-Objekte freigeben (`0x532dd0`), Gerätestrukturen freigeben (Anzahl bleibt stehen), Empfänger freigeben (`0x533780`).

## Gerätestruktur (int-Indizes)

| Index / Offset | Inhalt |
|---|---|
| `[0]` | Typ: 1 Maus, 2 Tastatur (zugleich Bitmaske für Empfänger) |
| `+0x8` | DIDEVICEINSTANCE |
| `[0x9f]`, `[0xa0]`, `[0xa1]` | Maustasten: gedrückt, neu gedrückt, losgelassen (Bit 0 links) |
| `[0xa3]`, `[0xa4]` | Spielcursor x, y |
| `[0xab]`..`[0xae]` | Cursorbereich: min x, min y, Breite, Höhe (Front End 0, 0, 640, 480) |
| `+0x24c` | DIDEVCAPS |
| `+0x278` | IDirectInputDevice7* |
| Tastatur `+0x27c` | Index des aktuellen Puffers; `+0x280`/`+0x284` Zeiger auf aktuellen/vorigen; Puffer `+0x288`, `+0x388` (je 256 Byte) |

Feldindizes der Maus aus stta-community-patch/docs/testaufbau.md, bestätigt durch Trace (`STTA_RE_TRACE=mouse`: Cursor außerhalb des Fensters ergibt 0,479) und den Testklick.

## Abweichungen (Mausfix, wie im Community-Patch)

- Spielcursor folgt dem Windows-Cursor im Fenster (`cursor_to_game`), statt rohe DirectInput-Deltas mit Zeigerbeschleunigung zu rechnen.
- Kein `SetCursorPos` in die Fenstermitte.
- Kooperativer Modus: Maus nicht exklusiv + Vordergrund (6) statt exklusiv (5), Tastatur nicht exklusiv + Vordergrund + ohne Windows-Taste (`0x16`) statt `0x15`. Mit Startschalter `nonexclusive` wie im Original `0xA`.
- Kamera drehen nicht mehr viel zu schnell (#3316): Rechts ziehen dreht um 0.01 rad je DirectInput-Zählimpuls (`0x617`/`0x618`, `docs/engine/eingabe.md` 3.10), unabhängig von der Bildrate, aber abhängig von der Auflösung der Maus. Heutige Mäuse (1600 DPI und mehr) liefern bei gleicher Handbewegung ein Vielfaches der Impulse einer Maus von 2000 (rund 400 DPI). Die Zeigerbeschleunigung `g_mouse_accel` `0x5bc1d8` setzt niemand (liegt in `.bss`, kein Schreibzugriff im Code), sie ist also nicht die Ursache. `read_mouse` skaliert darum die Rohbewegung `+0x294`/`+0x298` und die Werte je Sekunde mit einem Faktor (`src/re/game/mouse_scale.h`, Rest über Frames, damit kleine Bewegungen nicht verloren gehen). Standard 25 %, einstellbar als DWORD `MouseSpeed` (Prozent, 1 bis 1000) unter `HKCU\Software\re-stta`, ins `stta-re.log` geschrieben ("Maus: Rohbewegung mal 25 %"). Wirkt auch auf den Bildrandschwenk (`0x61b`) und die Sondermodi, nicht auf den Spielcursor (folgt dem Windows-Cursor). Der Standard ist eine Annahme (Maus mit 1600 DPI), das Gefühl prüft nur eine echte Maus.
- Alt+Tab blendet das HUD nicht mehr aus (#3315): Tab losgelassen schickt im Einsatz `0x715` an das HUD (`st_user_input_47ca70`, `L_47cc42`, Tabelle in `docs/engine/eingabe.md` 3.8), das blendet alles außer Kompass und Infoleiste aus. Nach Alt+Tab stand nur noch der Kompass da (05.12.2026, Setup-Installation mit dgVoodoo im Fenster). `read_keyboard` ruft nach `GetDeviceState` `re::keys::sanitize` (`src/re/game/keys.h`): Solange Alt im aktuellen oder vorigen Stand gedrückt ist, gilt Tab in beiden Puffern als losgelassen, und das erste Lesen nach einer Pause ohne Fokus (`input_read_devices` bei `app_is_active() == 0`) setzt den vorigen Stand gleich dem aktuellen, damit außerhalb des Spiels gedrückte oder losgelassene Tasten keine Kante erzeugen. Geprüft im Hintergrund mit `STTA_RE_KEYS`: Tab allein (`0x0f,4300,3`) blendet das HUD aus wie beim Auftraggeber, Alt+Tab (`0x38,4300,12;0x0f,4304,4`) lässt es stehen (Screenshots `3315-tab-allein-95s.png`, `3315-alt-tab-fix-95s.png`). Ob das Original denselben Fehler hat, ist nicht geprüft.

## Testhilfen

- `STTA_RE_TRACE=mouse`: alle 60 Frames Windows- und Spielposition ins `stta-re.log`.
- `STTA_RE_KEYS=dik,frame[,frames][;...]` (`tools/run.ps1 -Keys`, #3315): Taste `dik` (DIK-Code, hex mit `0x`) ab dem `frame`-ten Lesen der Tastatur für `frames` Lesevorgänge (Standard 3) gedrückt. Läuft auch im Hintergrund-Modus, wo `Acquire` der Vordergrund-Tastatur scheitert: Dann liest `read_keyboard` ohne Gerät nur den Testzustand. Im Einsatz von `-Mission` liegt Frame 4300 bei etwa 84 s.
- `tools/run.ps1 -AltTab <s>` (braucht `-Focus`, nimmt also den Fokus): echtes Alt+Tab per `keybd_event`. Der Task-Umschalter nimmt dem Spiel den Fokus, bevor es Tab sieht; so ließ sich #3315 nicht nachstellen, darum `-Keys`.
- `STTA_RE_CLICK=x,y,frame[;x,y,frame...]`: Spielcursor auf x,y (relativ zum Cursorbereich), Linksklick im Frame `frame`; bei mehreren Klicks steht der Cursor jeweils auf dem nächsten ausstehenden. Optionsmenü im Hauptmenü: `554,445,400`. Training: `380,445,400` (erstes Symbol unten rechts) öffnet die Trainingsauswahl, auch im Hintergrund-Modus.
- Einsatz starten (#3162): `tools/run.ps1 -Mission` setzt `STTA_RE_CLICK=380,445,400;112,318,1100;563,458,1700;156,474,2400`, im Hintergrund-Modus: Training, Haken unter "Physical Fitness", Haken der Übersicht, Haken der Einsatzbesprechung. Der Einsatz läuft ab etwa 60 s (Screenshot bei 90 s: Trooper im Trainingsgelände, HUD). Geprüft am 28.11.2026 mit allen 141 Nachbauten und gegen `-Off` der neun Funktionen aus #3161 (gleiches Bild). `-Off all` geht hier nicht, weil der Testklick in der nachgebauten Eingabe sitzt. Der frühere Klick `101,302` lag knapp über dem Haken.
- Laufbefehl und Tastenmaske (#3166): `STTA_RE_CLICK` nimmt ein optionales viertes Feld, die Tastenmaske wie in Gerätefeld `0x9f` (1 links, Standard; 2 rechts; 4 Mitte). Im Einsatz lässt ein Linksklick auf den Boden den gewählten Trooper laufen (`300,300,4000`, gedrückt etwa 71 s nach Prozessstart); ein Rechtsklick auf den Boden bewirkt dort nichts Sichtbares. `tools/run.ps1 -Mission` enthält den Laufbefehl, der Trooper läuft ab etwa 72 s und steht ab etwa 90 s am Ziel.
- Klickweg im Code: Die Trainingsauswahl (Bildschirmart `0x31`, Handler `0x52a450`, angelegt von `0x52a3f0`) setzt bei Nachricht `0x821` (Maus drüber) die Auswahl, bei `0x823` (Klick) auf Schaltfläche `0x92` bis `0x96` startet sie über `0x404210` (Nachricht `0x1014`) die Ausblende und schließt sich bei `0x1016` mit der Schaltflächen-ID (`0x5381f0`). Der Elternbildschirm `0x22` (Federal Network, Handler `0x52abf0`) bekommt Nachricht 5 mit Art `0x31`: `0x92` zurück zu `0x23`, `0x93` bis `0x96` laden die Truppdatei aus dem String bei `0x58cab0` (training.plt) und den Einsatz aus der Tabelle bei `0x58bf4c + id*4` und öffnen Bildschirm `0x27`.
- Fokus (#3159): Ohne Fensterfokus zeichnet das Spiel nach einem Bildschirmwechsel (Hauptmenü zum Optionsmenü) nicht weiter, `PrintWindow` liefert dann ein fast schwarzes Bild (4184 Byte). Das gilt für originalen wie eigenen Code. Exe und D3D-Treiber importieren weder `GetActiveWindow` noch `SetForegroundWindow` (Importtabellen geprüft), die Pause kommt vermutlich aus dgVoodoo (nicht verifiziert).
- `tools/run.ps1` läuft standardmäßig im Hintergrund-Modus und nimmt dem Benutzer keinen Fokus: `LockSetForegroundWindow` vor dem Start (Windows hebt die Sperre bei Alt oder Klick selbst auf), `STTA_RE_BACKGROUND=1` öffnet das Fenster mit `SW_SHOWNOACTIVATE` und hält `app_set_active` auf 1 (`src/re/re.h`, `window.cpp`, `init.cpp`). Dazu biegt `stta-re.dll` die Importe `SetFocus` (wirkungslos) und `SetWindowPos` (mit `SWP_NOACTIVATE`) der Exe um (`dllmain.cpp`); ohne das holte sich das Fenster den Fokus, sobald eine Benutzereingabe die Sperre aufhob. Geprüft: 3 von 3 Läufen ohne Fokuswechsel. Damit sind Hauptmenü und alles bis zum ersten Bildschirmwechsel prüfbar. Für Klicktests über einen Bildschirmwechsel `-Focus` (holt das Fenster nach vorn, nimmt also den Fokus): 3 von 3 Läufen mit Optionsmenü, Klick etwa 10,1 s nach Prozessstart. Bilder kommen nur per `PrintWindow` vom Spielfenster, nie vom Bildschirm (die Bildschirmkopie `-Screen` ist seit 06.12.2026 entfernt). Bildgrößen: um 196 KB = Optionsmenü, um 636 KB = Hauptmenü. Seit 05.12.2026 (Vorgabe:Testläufe nur im Hintergrund, er arbeitet und spielt nebenher) zusätzlich: Fenster hinter allen anderen (HWND_BOTTOM nach ShowWindow in game_init), kein Ton (g_sound_enabled = 0 wie `sound 0`), und in der D3D.dll (d3d::background_mode, src/d3d/hook.h) nie Vollbild (+0x1a0 = 0 nach prefs_load und in display_apply_mode_100033b0), keine Einstellungen in die Registry (prefs_save_100059d0 kehrt sofort zurück, vorher schrieb jeder Testlauf Breite, Höhe und Vollbild in die Spielereinstellungen) und SetWindowPos beim Anpassen der Fenstergröße mit SWP_NOACTIVATE | SWP_NOZORDER (vermutlich der Fokusklau nach etwa 6 s, die Importtabelle der D3D.dll biegt dllmain.cpp nicht um). Geprüft: -Mission ohne Fokuswarnung, BTS-Werte vorher und nachher gleich.

## Leseroutine (nachgebaut, `input_read_devices` `0x532e30`)

Aufruf aus `input_poll`. Nur wenn `app_is_active()`. Je Gerät: `Acquire` (vtable `+0x1c`, bei Fehler Logzeile "failed to acquire [name:produkt]" und nächstes Gerät), `Poll` (`+0x64`), dann nach Art:

- Maus (Art 1): `GetDeviceState(16, DIMOUSESTATE)` (`+0x24`). Tasten nach `+0x27c` (Bit 0 links, Bit 1 rechts, Bit 2 Mitte), alter Stand nach `+0x288`, gedrückt `+0x280` = geändert & jetzt, losgelassen `+0x284` = geändert & vorher. Ist `0x5bc1d8` = 1, wird die Windows-Zeigerbeschleunigung nachgebildet: `SPI_GETMOUSE` (Schwellen und Stufe) verdoppelt bzw. vervierfacht den Rohschritt, `SPI_GETMOUSESPEED` skaliert mit Geschwindigkeit * 0.1. Position `+0x28c`/`+0x290` += Schritt, geklemmt auf den Cursorbereich (`+0x2ac`, `+0x2b0`, Breite `+0x2b4`, Höhe `+0x2b8`). Schritte nach `+0x294`..`+0x29c`, Schritte pro Sekunde als float nach `+0x2a0`..`+0x2a8` (Kehrwert der Zeit seit dem letzten Lesen, Zeitstempel `+0x4`).
- Tastatur (Art 2): Index `+0x27c` wechselt zwischen 0 und 1, aktueller Puffer `+0x288 + index * 256` nach `+0x280`, der andere nach `+0x284`, `GetDeviceState(256, aktuell)`. Danach der optionale Rückruf `+0x488(gerät)`, bei Erfolg Zeitstempel.
- Zeitstempel: `frame_start_seconds` `0x533ec0` = `0x5bc310` (timeGetTime am Frame-Anfang) * 0.001 als float.
- Geprüft: Hover und Tooltip am Schraubenschlüssel, Klick öffnet das Optionsmenü, sauberes Ende.

## Offen

- Verteilung `0x5381c0`, Listen-Hilfen `0x53bf30`/`0x53c140`/`0x53bf90`/`0x53c030`.
- Fehlertext `0x54ce20` liefert "Unrecognized error: <zufällige Zahl>" (vermutlich falsches Argument, nicht untersucht).
