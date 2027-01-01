# Objekte und Einheiten (Spezifikation für den Neubau): Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/objekte-einheiten.md](../objekte-einheiten.md).

## 5. Testideen

Ohne Spiel (`engine/tests/`, mit Spieldateien nur bei gesetztem `RESTTA_DATA`):

- `parse_db_attr` gegen die Installation: 214 Sätze, alle Kennungen 0 bis 213 vorhanden; Stichproben Zeile 167 (ARM -5, HP -7.5, RANGE 30, Flags `0xea011009`, Verweis 0), Zeile 123 (STR 20, ACC 20, RANGE 80, HP 50, SPD 30, PSI 20, ARM 0).
- Parser-Randfälle mit synthetischem Text: `//` mitten in der Zeile, CRLF, Leerzeile beendet, Zeile mit 28 Feldern beendet, 8 Verweise (8. wird ignoriert), doppelte Kennung hängt Verweise an, Flagwert über `INT_MAX`.
- `parse_weapon_mods`: 2876 Zahlen, 48 Quellzeilen, 50 Zielspalten, `lookup` mit -1 ergibt 1.
- `parse_promote`: 8 Zeilen, Zeile 0 = 0, Zeile 1 = `10 10 10 10 0 10 0`; fehlende Datei ergibt Fehler statt Absturz.
- `level_for_experience`: Schwellen 0, 99, 100, 799, 800, 1039000, größer.
- `apply_ranks` und `debrief` mit festen Zahlen: HP += 2 je Stufe, Höchstzahl je Rang, Auszeichnungsfaktoren 1.2 nur einmal.
- `compute_hit`: Abfall bei Abstand 0, R/2, R, > R; SPD-Teiler; Flag `0x100`; Dauerschaden mit `frame_seconds`; Faktor -1; Unverwundbarkeit.
- `apply_hit`: Panzerung 0, Panzerung reicht, Panzerung bricht, dARM = 0, NaN, Klemmen auf 0.
- `check_item`: alle sechs Tragfähigkeitszeilen, Kampfgeschirr, Spezialist, Rang zu niedrig mit und ohne Schalter.
- `parse_unit_value`/`format_unit_value`: Rundlauf mit der Beispielzeile aus `inplay.plt` (nur im Test mit `RESTTA_DATA`, nicht eingecheckt); Ausgabe mit `%f`-Formatierung wie `0x56d974`.
- Zufall: MSVC-LCG mit Startwert 1 gegen die ersten Werte, die `crt_rand_54e0bf` liefert (Formel belegt im Referenz-Build); Rekrut mit festem Startwert hat Faktor 0.96 bis 1.05.
- Animation mit synthetischen Spuren: Umlauf, Klemmen, Ereignisse in (alt, t], Rückwärtslauf, Länge 0 ohne Hänger.
- Modellnamen: Typ 156 Rang 0 Tragepunkt 4 ergibt `h3_wcc1...` (Zuordnung Bit zu `hN` vermutet, vorher Tabelle `0x49b7d0` auslesen); Trooper männlich/weiblich.

Nur im Spiel:

- Zustandsautomat der Animation und Ereignisrückrufe (Original nur als naked asm), Tod, Verwundung, Bergung, Nachschub, Effekte.
- Zeitverhalten bei verschiedenen Bildraten.

Vergleich mit dem Original:

- Der Referenz-Build `src/re` ist funktionsgenau und ersetzt im Vergleich das Original. Im Referenz-Build Ein- und Ausgaben protokollieren (nur in einem Vergleichszweig, nicht in der Engine): `fn_4a5280` (Quelle, Ziel, Abstand, dHP, dARM), `float_pair_step_4a5660`, `promote_apply_levels_4ae720`, `block_5c_copy_scaled_4b04e0`, `anim_seek`. Die Protokolle werden Testvektoren für die Engine-Tests (mit Toleranz wegen 24-Bit-FPU).
- Spielstand-Rundlauf: `.plt` aus dem Original laden, in der Engine speichern, Prüfsumme und Zeilen vergleichen.
- Gleicher `srand`-Startwert in Referenz-Build und Engine: gleiche Rekruten (Namen, Gesichter, Werte).
- Szenenvergleich wie in `docs/objekte.md` (Bilder bei festen Zeiten), sobald Welt und Modelle stehen.

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| E1 | Typkatalog | `unit_types.h/.cpp`: Tabelle der 214 Typen aus `0x58e9f0` als Engine-Tabelle, erzeugt mit einem Werkzeug unter `tools/` aus der Nvidia-Exe (Werkzeug liest nur, Ergebnis mit Quellenadressen), `find_type`, `category`, `common_hardpoints` | S | Tests: 214 Einträge, `find_type` ohne Groß-/Kleinschreibung, Stichproben 122/156/203; Entscheidung zu Frage 1 liegt vor |
| E2 | Attributtabelle | `attr_table.h/.cpp`, Parser nach 2.2 | M | Tests aus Abschnitt 5 grün, mit und ohne `RESTTA_DATA` |
| E3 | Waffenfaktoren | `weapon_mods.h/.cpp` | S | Tests aus Abschnitt 5 grün |
| E4 | Fortschritt | `progression.h/.cpp`: Stufentabelle, Höchstzahlen, `st_promote`, `apply_ranks`, `debrief` | M | Tests mit festen Zahlen; Abweichungen zum Original im Code markiert |
| E5 | Soldat und Spielstandzeile | `soldier.h/.cpp`, `core/random.h` falls nötig, `make_soldier`, `effective_stats`, Codec der `Unit%d`-Zeile | M | Rundlauf mit der Zeile aus `inplay.plt`; LCG-Test |
| E6 | Ausrüstung | `loadout.h/.cpp`: Tragfähigkeit, Prüfung, Eintragen, Vorgaben, Aufrüstungen | M | Tests für alle Tragfähigkeitszeilen und Aufrüstpaare; baut gegen E1/E2-Schnittstellen mit Testdaten |
| E7 | Schaden | `damage.h/.cpp`: `compute_hit`, `apply_hit`, `low_health` | M | Tests aus Abschnitt 5; Testvektoren aus dem Referenz-Build, sobald vorhanden |
| E8 | Animationswiedergabe | `anim_player.h/.cpp`, `anim_states.h`: Spuren, Ereignisse, Breakpoints, Sprite-Blätter gegen `TrackSource` | L | Tests mit synthetischen Spuren; später Idle-Animation des Troopers im Training sichtbar |
| E9 | Modellnamen | `model_names.h/.cpp`: Dateinamen nach 2.6 | S | Tests; jeder erzeugte Name existiert in `export/pows` (mit `RESTTA_DATA`) |
| E10 | Laufzeiteinheit | `unit.h/.cpp`: Einheit, Fabrik mit Kindern, Takt, Schaden über typisierte Aufrufe, Zustandsautomat der Animation | XL | Trainingseinsatz: Trooper erscheint mit Waffe, läuft animiert, Bug nimmt Schaden und stirbt; Vergleich mit Original-Szene |

E1 bis E9 sind unabhängig baubar (E6, E7, E10 gegen Schnittstellen mit Testdaten oder Fälschungen). E10 braucht Objektsystem, Modelle und KI und gehört in die Integration.

## 7. Offene Fragen

1. **Tabellen aus der Exe** (Typkatalog, Stufentabelle, Höchstzahlen, Tragfähigkeit, Aufrüstungen, Animationsnamen, Konstanten): als kleine Engine-Tabellen mit Quellenadresse einchecken (Empfehlung), oder zur Laufzeit aus der `StarshipTroopers.exe` der Installation lesen (adressgebunden, je Stand verschieden)? Die Typnamen sind Bezeichner, die die `.plt` braucht. Entscheidung.
2. Stimmen Typkatalog und `units/*.txt` zwischen v1.0, v1.1 und Nvidia überein? Für Spielstände aus älteren Ständen wichtig; nicht geprüft.
3. Wer baut die Parser der `units/*.txt`: der Agent für Meilenstein 1 (Dateien) oder dieses Subsystem? Vorschlag: dieses Subsystem (E2 bis E5), M1 liefert nur die Dateischicht.
4. Wann ruft das Original `weapon_mods_load_495d00` auf (kein Aufrufer in Ghidra)?
5. Bedeutung der Spalten Operator, Experience Value, RU, NHR, NHL, INT, GNT, ABILITY, ARRIVAL und des Feldes `+8` der Stufentabelle (12 bis 50).
6. Leser der `Unit%d`-Zeile im Original (Gegenstück zu `0x4afa00`) und Bedeutung der Flagbits `+0x44` außer 2 und 4.
7. Auslöser der Zustände 2 in `+0xac`/`+0xb0`/`+0xb4` (Auszeichnungen) und Herkunft von `+0x78` (Abschüsse?).
8. Laufzeiteinheit: wo genau werden Attributwerte in das Objekt kopiert (Versatz `+0x40` vermutet), und was ist der Maximalwert `+0x25c`/`+0x268` der Steuerung?
9. Warum nutzt `low_health_notify_42c760` für Anzüge der Stufen 0 und 1 und für Bugs die Panzerung, für die übrigen Typen die Gesundheit? Bewusst oder Fehler des Originals?
10. Verhalten bei Fehlern des Originals übernehmen oder beheben: zweite Vorgabewaffe aus `+0x10` statt `+0x14` (3.4), Hänger bei Animationslänge 0 (3.8), Absturz ohne `st_promote.txt`. Vorschlag: Absturz und Hänger beheben, Spielregeln (Vorgabewaffe) wie im Original, beides im Code markiert.
11. Waffen: Feuerrate, Verbrauch (AMMO), Magazine (NumClips, NumHarnessClips), Nachladen und Geschossflug stehen nur im Klassencode (3.10, naked asm). Lesen oder im Spiel messen?
12. Rückstoß, Effektnachrichten und `0x219`-Behandlung je Klasse liegen im Klassencode (großteils naked asm); deren Regeln (Tod, Verwundung, Bergung durch Sanitäter) müssen vor E10 aus dem Referenz-Build gelesen oder im Spiel beobachtet werden.
