# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau): Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/dateien-formate.md](../dateien-formate.md).

## 5. Testideen

### Ohne Spiel (Unit-Tests in `engine/tests/`, kleine selbst geschriebene Beispieltexte, keine Spieltexte)

- `Ini`: Groß-/Kleinschreibung, Trimmen, Anführungszeichen, erster Treffer, `;`-Zeilen, Zeile ohne `=`, `\r\n` und `\n`, Binärrest am Ende, Kürzung auf 999 Zeichen, `get_int` mit `-1`, `+3`, `12abc`.
- `for_each_line`: Ende am ersten leeren Wert (Rückruf-Regel), Abbruch nach mehr als 10 fehlenden Schlüsseln.
- Missionstext: `.`-Zeile wird Absatz, führendes und abschließendes `\n`.
- `scan_i32_wrap`: `3758161984` ergibt `0xE0000040`; `scan_quoted`.
- `st_db_attr`: Kopfzeile mit `//` übersprungen, Zeile mit 28 Feldern beendet, doppelte Kennung überschreibt, Kennung außerhalb 0..213 abgelehnt.
- Waffenmodifikationen: Werte über Zeilengrenzen, fehlender Wert ergibt Fehler.
- Spielstand: selbst gebauter Spielstand rund (`write_platoon` -> `parse_platoon` -> gleich), Prüfsumme an einem kleinen Puffer von Hand gerechnet, alle `PlatoonError`-Fälle, `l2` mit Zeilenumbruch im Wert, leere `Unit%d=`, `[UPGRADES]` mit Lücke.
- POW: synthetische Datei (Kopf, zwei Blöcke gleicher Kennung, Einträge) mit `BinaryReader`; zu kurze Datei, Eintrag außerhalb.
- `GameOptions::from_blob`/`to_blob` rund, falsche Kennung ergibt `nullopt`.
- `CommandLine`: `sounddevice 2` setzt nicht `sound` (bewusste Abweichung vom `strstr` des Originals, als Test dokumentiert).

### Mit Spieldateien (Tests lesen `RESTTA_DATA`, überspringen sich ohne)

- Alle 14 `.b2d`, 4 `localedata.*`, 50 `missiontext.*`, 24 `interface.txt`, `sounddef.txt` parsen ohne Fehler.
- `localedata.eng`: 1104 Zeilen, Zeile 1001 nicht leer, ab 1002 leer, mit Overlay 74 Zeilen ergänzt.
- `st_db_attr.txt`: 214 Zeilen, Kennungen 0..213 lückenlos.
- `st_weaponmods.txt`: 48 x 51 + 214 + 214 Werte, nichts übrig.
- `inplay.plt`, `training.plt`: Prüfsumme 295877 bzw. 75129 (Werte vom 30.11.), GUID passt, Namen gelesen; `write_platoon(parse_platoon(x))` ergibt byte-gleich `x`, wenn der Zeitstempel übernommen wird (wichtigster Vergleich mit dem Original: `%f`-Ausgabe, Reihenfolge, `\r\n`).
- `terrain.ter` aller 25 Missionen: Kopf, Blöcke und Einträge passen genau in die Dateigröße.
- `tset.dat`, `qtset.dat`, `materials.dat`: Längenwort gleich Dateigröße.
- Alle Pfade aus 2.2 (`Locale/LocaleData.eng`, `units/ST_WeaponMods.txt`, `FMV/Starship Troopers.avi`, `.\MISSIONS\C1M7\Zim_Data.txt`) über `FileSystem` gefunden, unter Windows und in einer POSIX-Kopie mit Kleinbuchstaben.

### Gegen das Original

- Differenztest INI (nur Windows): jede INI-Datei der Installation und eine Sammlung von Randfällen; für jeden Abschnitt und Schlüssel `Ini::get_string` gegen `GetPrivateProfileStringA` vergleichen.
- Differenztest Zahlen (nur Windows): `scan_*` gegen `sscanf` der MSVC-CRT, besonders Überlauf bei `%d`.
- Spielstand: Mit dem Referenz-Build (`stta.exe`, `tools/run.py`) einen Zug speichern; dieselbe Datei mit dem Neubau lesen und wieder schreiben, byte-gleich bis auf den Zeitstempel. Umgekehrt einen vom Neubau geschriebenen Zug im Referenz-Build laden (Spielstandliste zeigt ihn, keine Meldung "checksum invalid").
- Optionen: Registry-Wert `Options` aus dem VirtualStore lesen und mit `GameOptions::from_blob` deuten, gegen das Optionsmenü des Referenz-Builds (Screenshot) prüfen.
- Locale: Texte, die der Referenz-Build im Hauptmenü zeigt, gegen `LocaleTable::line` an den Zeilen aus `docs/locale.md`.

## 6. Arbeitspakete für parallele Bau-Agents

Jedes Paket arbeitet gegen Puffer (Parser) und braucht nur die vorhandenen `core/`-Header; Glue zum Laden über `FileSystem` liefert jedes Paket selbst. Reihenfolge egal, außer bei P9 (braucht P1 für `Ini`).

| Nr | Titel | Umfang | Größe | Fertig, wenn |
|---|---|---|---|---|
| P1 | INI-Leser | `data/ini.h/.cpp` mit `Ini`, `for_each_line`; Tests; Differenztest gegen `GetPrivateProfileStringA` unter Windows | M | Unit-Tests grün; alle INI-Dateien der Installation (`.b2d`, `localedata.*`, `missiontext.*`, `interface.txt`, `sounddef.txt`, `.plt`) liefern unter Windows für jeden Schlüssel denselben Wert wie die API |
| P2 | CRT-Leseregeln | `data/scan.h/.cpp` (`scan_i32_wrap`, `scan_float`, `scan_quoted`, `scan_word`, `text_mode`) | S | Tests grün, Differenztest gegen MSVC-`sscanf` für 10000 Zufallseingaben und die Grenzfälle aus 5. gleich |
| P3 | Locale und Missionstexte | `game_data/locale.h/.cpp`, `mission_text`; Overlay `stta-re-locale.txt` | M | Tests mit `RESTTA_DATA`: 1104 Zeilen, Overlay ergänzt 74, alle 50 Missionstexte gelesen, `split_colon` wie `0x51e040` |
| P4 | Einheitentabellen | `game_data/unit_tables.h/.cpp` für `st_db_attr`, `st_weaponmods`, `st_promote` | M | Tests mit `RESTTA_DATA`: 214 Attributzeilen, 48 x 51 + 2 x 214 Waffenwerte, 8 x 7 Beförderungswerte; Spaltenzuordnung als Test gegen eine Stichprobe von Hand |
| P5 | Spielstand | `game_data/platoon_file.h/.cpp`: lesen, schreiben, Prüfsumme, Slot-Pfade, `PlatoonError` | L | `inplay.plt` und `training.plt` rund byte-gleich (mit übernommenem Zeitstempel); alle Fehlerfälle getestet; ein mit dem Referenz-Build gespeicherter Zug lädt, ein vom Neubau geschriebener lädt im Referenz-Build |
| P6 | Binärcontainer | `data/pow.h/.cpp`, `data/blob.h/.cpp`, `pdo_path_for` | S | alle 25 `terrain.ter` und die drei `.dat` sowie alle 322 `.pdo` (Längenwort) ohne Fehler, Summen der Längen passen zur Dateigröße |
| P7 | Konfiguration | `config/options.h`, `settings.h`, `command_line.h`; eigene Einstellungsdatei; Standardwerte wie `options_defaults` `0x402f10` | M | Tests: Blob rund, Kennung geprüft, Kommandozeile mit Wortgrenzen; Einstellungen überleben Neustart |
| P8 | Altwerte aus der Registry | `config/legacy_registry.h` + Win32-Teil in `platform/` (nur lesend, VirtualStore und WOW6432Node beachten) | S | auf dem Build-Rechner liest es `Options`, `CurrentLocale`, Anzeige-Werte wie `bts_read` des Setups; unter POSIX leer, baut |
| P9 | Missions-Auswahl | `game_data/mission_interface.h/.cpp` | S | alle 24 `interface.txt` gelesen; `.\MISSIONS\C1M7\Zim_Data.txt` relativ zum Spielordner gefunden (der Zwischenspeicher `TextCache` ist entfernt, nur sein Test hat ihn benutzt) |
| P10 | Datenprüfung als Werkzeug | Testprogramm oder `restta --check-data`: läuft P1 bis P9 über eine Installation und meldet fehlende oder fehlerhafte Dateien | S | Lauf auf dem Build-Rechner und XP-Testrechner meldet nur die erwarteten Lücken (leere `localedata.ger/.fre/.spa`) |

## 7. Offene Fragen

1. **Typnamen der 214 Einheitentypen**: Die Tabelle `0x58e9f0` liegt in der Exe. Spielstand und `interface.txt` brauchen die Namen. Als eigene Tabelle (Bezeichner, keine Spieltexte) in den Quelltext des Einheiten-Subsystems schreiben, oder zur Laufzeit aus der `StarshipTroopers.exe` der Installation lesen? Das zweite bindet an einen Exe-Stand und streift die Regel "kein Code aus der Exe".
2. **Wo speichert der Neubau Einstellungen?** Vorschlag: eigene Datei im Spielordner (z.B. `restta.ini`), Registry nur lesend als Erstbefüllung. Name der Datei und ob der Neubau Änderungen zusätzlich in die Registry zurückschreibt (damit das Original sie sieht), entscheidet der Auftraggeber.
3. **Spielstände im VirtualStore**: Liegt das Spiel unter `Program Files` und lief das Original ohne Adminrechte, liegen `platoons/*.plt` des Spielers vermutlich in `%LOCALAPPDATA%\VirtualStore\...` (Windows-Verhalten, an einer echten Installation nicht geprüft). Soll der Neubau dort zusätzlich suchen, und wohin schreibt er?
4. **Text-Fix**: Bleibt die Datei `stta-re-locale.txt` (erzeugt von `tools/gen_locale_extra.py`) die Quelle für Zeilen 1002 bis 1103, auch für den Neubau und auf Linux/macOS (wo die Exes 1.0/1.1 fehlen)?
5. **Originalfehler nachbilden oder beheben?** Kandidaten: Absturz ohne `st_promote.txt`, fehlende Bereichsprüfung der Kennung in `st_db_attr.txt`, Überlauf des 10000-Byte-Puffers der Missionstexte, `strstr`-Schalter der Kommandozeile, Locale-Log mit Soll-Zeilenzahl. Vorschlag: beheben und im Code als ABWEICHUNG markieren, Dateiformat aber unverändert lesen und schreiben.
6. **Bedeutung offener Felder**: Optionen `+0x10`, `+0x14`, `+0x1c`, `+0x28`, `+0x38`; Spalten von `st_promote.txt` und `st_weaponmods.txt`; Ganzzahlfelder der Einheitenzeile im Spielstand; was mit den 8 Beziehungswerten aus `st_db_attr.txt` geschieht (im Lader nicht gespeichert, vielleicht nutzt sie `unit_db_attr_load_495990`). Das klären die Nachbarn beim Bauen, hier bleiben die Felder roh.
7. **CD als zweite Wurzel**: Nur nötig für Minimalinstallationen, deren Ton, Musik, Videos oder Texturen auf der CD bleiben. Soll der Neubau das unterstützen (Laufwerk mit Label `Troopers` suchen, Install-Optionen auswerten) oder eine vollständige Installation voraussetzen?
8. **Zeitstempel und Byte-Gleichheit**: Muss `write_platoon` exakt `ctime()`-Format und `%f`-Ausgabe der MSVC-CRT treffen (für Vergleiche wichtig, für das Original beim Laden egal, da `l2` nie gelesen wird)?
9. **`.b2d`-Zuständigkeit**: Dieses Subsystem liefert nur `Ini`; die Deutung (`[Tn]`, `[Fn]`, `B<n>`, `PB<n>`) gehört der Oberfläche. Passt diese Grenze für den Oberflächen-Agenten?
10. **Kodierung**: Texte bleiben Bytes in Windows-1252. Braucht die Schrift-Ausgabe (Oberfläche) eine Umsetzung, oder bildet die Schrift `.b2d` die Bytes direkt ab?
