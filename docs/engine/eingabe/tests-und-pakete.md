# Neubau: Eingabe (Maus, Tastatur, Tastenbelegung, Kamerasteuerung): Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/eingabe.md](../eingabe.md).

## 5. Testideen

Ohne Spiel (in `engine/tests/`, ohne `RESTTA_DATA`):

- Kanten: Folgen von Ereignissen je Takt (ab, los, ab+los im selben Takt, gehalten über Takte) gegen erwartete `pressed`/`released`/`down`. Fokusverlust lässt alles los.
- Umschalt/Strg/Alt aus beiden Seiten (`0x2a`/`0x36`, `0x1d`/`0x9d`, `0x38`/`0xb8`).
- Cursorabbildung: Ecken, Rand, Größen 0 und 1, Letterbox (Testfälle aus `tests/tests.cpp` des Referenz-Builds für `cursor_to_game` übernehmen, als eigene Fälle neu geschrieben).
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

- Gegenprobe mit dem Referenz-Build über `tools/run.py` im Haupt-Checkout: `STTA_RE_CLICK` setzt Klicks (auch rechts und Mitte über das vierte Feld), `STTA_RE_TRACE=mouse` protokolliert Cursor. Gleiche Klickfolge in `restta.exe` über einen eigenen Testschalter (Vorschlag: `--click x,y,takt[,maske]` mit derselben Syntax) und Screenshots vergleichen.
- Tasten: für den Vergleich fehlt im Referenz-Build ein Tastenschalter. Vorschlag für einen späteren Auftrag im Haupt-Checkout: `STTA_RE_KEY=dik,frame` analog zu `STTA_RE_CLICK` (setzt das Byte im Tastaturpuffer). Damit Kamera-Voreinstellungen, Zoomstufen und Leertaste per Screenshot im Trainingseinsatz (`tools/run.py --mission`) vergleichen.
- Kamerazahlen: Trace der Kameraverwaltung (Abstand `+0x38`, Schalter `+0x00`) und der Kamera (`+0x1c`, `+0x20`) im Referenz-Build gegen `CameraPose` bei gleicher Eingabefolge.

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
| E8 | Testschalter und Vergleich | `--click` und `--key` in `restta.exe` (gleiche Syntax wie `STTA_RE_CLICK`), Vergleichsanleitung; Vorschlag `STTA_RE_KEY` für den Referenz-Build als eigenes Ticket | S | Klick auf das Optionssymbol (`554,445,400` im Original) öffnet in `restta.exe` dasselbe Menü, sobald die Oberfläche steht |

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
