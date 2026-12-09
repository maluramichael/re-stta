# Objekte und Einheiten (Spezifikation für den Neubau)

Subsystem der eigenen Engine (`docs/engine.md`, Meilenstein 6, Teile schon ab Meilenstein 1 und 5): Einheitentypen, Trooper, Bugs, Waffen, Ausrüstung, Beförderung, Schaden, Animation. Grundlage ist der Nvidia-Stand: der 1:1-Nachbau in `src/re/game/*.cpp` (Funktionen mit `// FUNCTION: STTA 0xADRESSE`), die Docs `docs/objekte.md`, `docs/formate.md` und die Dateien der Installation `D:/Games/stta/restta`.

Kennzeichnung: **belegt** heißt, Adresse, Datei oder Nachbau zeigen es. **vermutet** heißt, es ist aus Daten oder Namen geschlossen, aber nicht im Code verfolgt. Zahlen und Tabellen aus der Exe sind mit ihrer Adresse genannt. Wo der Nachbau eine Funktion nur als naked asm 1:1 enthält, ist nur ihre Struktur beschrieben, die Einzelheiten sind im Spiel zu vergleichen.

Korrektur zu `docs/formate.md`: Dort steht, `0x495990` lese `ST_WeaponMods.txt` in anderer Form. Der Nachbau (`unit_db_attr_load_495990`, `src/re/game/text_49.cpp`) und der Dateiname bei `0x56b4b0` (`units/st_db_attr.txt`) zeigen: `0x495990` liest `st_db_attr.txt` (zweiter Lader, ohne bekannten Aufrufer). Der benutzte Lader ist `0x4b0980` (Aufruf aus `global_5b7b3c_reload_4aed70`).

## 1. Zweck und Grenzen

### Im Original

Das Subsystem beschreibt, **was** eine Einheit ist und **wie** sie im Kampf Werte verliert und gewinnt und wie sie animiert wird:

1. **Typkatalog**: 214 Einheitentypen (Munition, Bugs, Kulissenobjekte, Geschosse, Anzüge, Terraner, Waffen, Technik, Fahrzeug). Tabelle in der Exe bei `0x58e9f0` (`unit_type_entry` `0x49b770`).
2. **Werte je Typ**: `units/st_db_attr.txt` (Lader `0x4b0980`), Schadensfaktoren `units/st_weaponmods.txt` (Lader `weapon_mods_load_495d00`), Beförderungswerte `units/st_promote.txt` (Lader `promote_table_load` `0x4aff40`).
3. **Soldaten des Platoons** (Satz `0xbc` Byte, `unit_new_4aef70`): Name, Typen, Werte, Erfahrung, Stufe, Rang, Ausrüstung, Auszeichnungen. Gespeichert als `Unit%d=`-Zeile im Spielstand (`0x4afa00`).
4. **Ausrüstungsregeln**: Anzug, Spezialisierung, Waffen, Technik, Aufrüstungen (`row_check_4b1050`, `row_slot_set_4b1180`, `unit_slot_assign_4aeec0`, Tabelle `0x56d318`).
5. **Erfahrung und Beförderung** nach dem Einsatz (`slots_add_score_promote_51fad0`, `promote_apply_levels_4ae720`, Stufentabelle `0x56ccb8`).
6. **Schaden** zwischen Laufzeitobjekten (`fn_4a5280`, Logtext "[InflictDamage]"), Panzerung und Gesundheit (`float_pair_step_4a5660`), Meldung bei wenig Leben (`low_health_notify_42c760`).
7. **Animation**: 30 benannte Animationszustände (`anim_name_index_427990`), Zustandsautomat der Einheit (`unit_anim_state_update_4213a0`, `unit_anim_event_cb_420a00`), Wiedergabe von Spuren und Ereignissen (`anim_update` `0x5366e0`, `anim_seek` `0x54ce40`, `spw_animate_object` `0x5422a0`, `docs/objekte.md`).
8. **Laufzeiteinheit**: Anlegen aus dem Pool mit Kindern (Waffe, Munition) (`uniman_create_unit_497420`), Takt (`unit_tick_433970`), Nachschub (`unit_refill_in_range_46d0d0`), Verwundete (`wounded_pow_load_42bef0`).

### Grenze und Nachbarn

| Nachbar | Was dort liegt | Schnittstelle zu diesem Subsystem |
|---|---|---|
| Objektsystem (Kern) | Objektliste, die fünf Objektphasen, aufgeschobene Aufrufe, Szenenbaum `view_draw` (`docs/objekte.md`, laufen schon im Hauptmenü) | Einheiten sind Objekte; Animationsereignisse landen in der Aufschubliste (Phase e) |
| Dateien (M1) | Dateischicht `core/files.h`, Spielordner, Groß-/Kleinschreibung, INI-Rahmen und Prüfsumme der `.plt` (`file_verify_checksum` `0x403550`) | Dieses Subsystem liefert die Parser der drei `units/*.txt` und den Codec der `Unit%d`-Zeile als reine Funktionen auf Text |
| Modelle (M5) | `.pdo`-Dateien in `export/pows` (Pfadformat mit `.pow`), Skelett, Spuren, Breakpoints, Zeichnen (`spw_load_dynamic_object_type_547010`, `pow_*`) | Liefert Spuren, Knochen und Ereignislisten an die Animationswiedergabe; dieses Subsystem bildet nur Dateinamen und wählt Animationen |
| Befehle und KI (M6) | Befehlsliste und -ausführung (`unit_command_update_424f70`, `unit_order_step_41fce0`), Zielsuche (`pick_target_435180` u. a.), Wege, Formationen (`formations.txt`: Abschnitte wie `[ Launch_V ]` mit `Count`, `Offset[i]`, `Orientation[i]`) | KI ruft Schaden, Animation, Waffen; dieses Subsystem stellt Werte und Zustände bereit |
| Missionen | Missionsskripte `c?m?_*`, Bug-Löcher (`missions/<cXmY>/bh_*.txt`, `bughole_text_parse_43b990`), Platzierung | erzeugen Einheiten über die Fabrik dieses Subsystems |
| Oberfläche | Platoon-, Ausrüstungs- und Beförderungsbildschirme, HUD, Einheitensymbole (`unit_type_icons_load_4b08e0`) | lesen Soldaten, Katalog, Regeln |
| Ton, Effekte | Einheitenstimmen (`unit_state_sound_421ec0`), Treffer- und Explosionseffekte (Nachrichten `0x1c13` bis `0x1c15`), Gibs, Spuren | werden über Ereignisse dieses Subsystems ausgelöst |
| Welt | Terrain, Kollision, Strahltests (`ray_hit_any_497050`) | Positionen und Abstände für Schaden |

## 2. Beteiligte Dateien und Formate

### 2.1 Übersicht (Installation `D:/Games/stta/restta`, gemessen am 30.11.2026)

| Pfad | Größe (Byte) | Inhalt | Lader im Original |
|---|---|---|---|
| `units/st_db_attr.txt` | 23744 | 215 Zeilen (1 Kopf, 214 Datensätze), CRLF | `0x4b0980` (benutzt), `0x495990` (ohne Aufrufer) |
| `units/st_weaponmods.txt` | 18672 | 479 Zeilen, 2876 Zahlen, CRLF | `weapon_mods_load_495d00` (in Ghidra ohne Aufrufer, `docs/formate.md`) |
| `units/st_promote.txt` | 201 | 9 Zeilen (8 mit Werten), CRLF | `promote_table_load` `0x4aff40` |
| `platoons/*.plt` | z. B. `inplay.plt` 4727, `training.plt` 1185 | Spielstand, `Unit%d`-Zeilen | Schreiber `0x4afa00`, Prüfung `0x4af3b0` |
| `export/pows/*.pdo` | 326 Einträge, 70 MB (darin auch `tsource/`, `materials.dat`, `qtset.dat`, `tset.dat`) | Modelle und Animationen (Nachbar Modelle) | `spw_load_dynamic_object_type_547010` |
| `formations.txt` | 13300 | Formationen (Nachbar KI) | nicht in diesem Subsystem |

Spieldateien kommen nie ins Repo; Tests lesen sie über `RESTTA_DATA`.

### 2.2 `units/st_db_attr.txt`

Lexik (belegt, `0x4b0980` und Nachbau `0x495990`):

- Datei im Modus `"rb"` (`0x560a74`), Zeilen werden zeichenweise bis `\n` gelesen (Puffer 2048 Byte). Das `\r` bleibt in der Zeile und wird von `sscanf` als Leerraum übergangen.
- Zeilen, die `//` enthalten (`strstr`, Text bei `0x563db0`), werden übersprungen, egal wo `//` steht. Die Kopfzeile beginnt mit `// Type,Operator,...` und benennt die Spalten.
- Eine leere Zeile beendet das Lesen. Ebenso eine Zeile mit weniger als 29 Treffern (`got < 0x1d`) im Format `0x56b428`.
- Format `0x56b428` (36 Umwandlungen): `%d` x 7, `%f`, `%d`, `%f` x 19, `%d`, `%d` x 7. Also höchstens **7** Verweise je Zeile, obwohl die Kopfzeile "first 8 used only" sagt.
- Die erste Spalte ist die Typkennung (0 bis 213), sie ist zugleich Index in den Typkatalog. Kommt dieselbe Kennung in mehreren Zeilen vor, wird der Satz nur beim ersten Mal angelegt; jede Zeile überschreibt die Werte und hängt ihre Verweise an (Vergleich mit der vorigen Kennung, `prev`).
- Die Flagspalte steht mit Werten bis 4268374528 in der Datei, gelesen als `%d`. Die Werte liegen unter 2^32 und sind als Bitmuster (uint32) gemeint. Der Neubau liest sie mit `strtoul`. Wie die alte MSVC-CRT `%d` bei Überlauf behandelt, ist nicht geprüft (vermutet: Rechnung modulo 2^32, gleiches Bitmuster).

Satz im Speicher (0x9c Byte, 214 Sätze = 0x8268 Byte, belegt aus `0x495990`/`0x4b0980` und den Lesern):

| Offset | Typ | Spalte (Kopfzeile) | Bedeutung | Beleg |
|---|---|---|---|---|
| `+0x00` | int | Type | Kennung = Typindex | `0x495990` |
| `+0x04`, `+0x08` | int | | 0 beim Anlegen | `0x495990` |
| `+0x0c`, `+0x10` | int | | nie von `sscanf` beschrieben (im Original Stapelreste) | `0x495990` |
| `+0x14` | int | Operator | 1, 2 oder 4 (Anzüge 2, Munition 4); Bedeutung offen | Daten |
| `+0x18` | int | RANK | Ausbaustufe 0/1 (`_0`/`_1`); `+1` geht in den Modellnamen | `pow_path_numbered_49b7f0` |
| `+0x1c` | int | Grade Needed | Mindeststufe (1 bis 50) zum Ausrüsten | `row_check_4b1050` |
| `+0x20` | int | | immer -1 (Feld 5 des Satzes) | `0x495990` |
| `+0x24` | int | Experience Value | Erfahrungswert (Bugs: 3 bis 250); Verwendung offen | Daten |
| `+0x28` | int | NumClips | Magazine | Daten, vermutet |
| `+0x2c` | int | NumHarnessClips | Magazine mit Kampfgeschirr | Daten, vermutet |
| `+0x30` | float | ContextSensitiveValue | bei Munition Preis je Einheit beim Nachschub | `unit_refill_in_range_46d0d0` |
| `+0x34` | int | Class | bei Anzügen Stufe 0/1/2, wählt die Tragfähigkeitszeile | `table_row_for_object_4b0ff0` |
| `+0x38` | float | ACC | Treffsicherheit (Soldatenwert 2) | `copy_fields_38_to_block_4b1430` |
| `+0x3c` | float | MOR | Moral, wird nicht in den Soldaten kopiert | Daten |
| `+0x40` | float | ARM | Panzerung; bei Waffen Schaden an der Panzerung (negativ) | `0x4b1430`, `fn_4a5280` |
| `+0x44` | float | HP | Gesundheit; bei Waffen Schaden an der Gesundheit (negativ) | ebenda |
| `+0x48` | float | RANGE | Reichweite; Waffen: Radius des Schadensabfalls | `fn_4a5280`, Logtext `0x56bc34` |
| `+0x4c` | float | PSI | Psi | `0x4b1430` |
| `+0x50` | float | SPD | Tempo; Waffen: Teiler des Schadens je Treffer | `fn_4a5280` |
| `+0x54` | float | STR | Stärke; Waffen: Rückstoß beim Ziel | `fn_4a5280` |
| `+0x58` | float | AMMO | Munitionsverbrauch (Waffen negativ) | Daten, vermutet |
| `+0x5c` | float | MASS | Masse | vermutet |
| `+0x60` | float | FORCE | Kraft | vermutet |
| `+0x64` | float | SIZE | Größe | vermutet |
| `+0x68` | float | RU | | offen |
| `+0x6c`, `+0x70` | float | NHR, NHL | Drehraten? (Bugs 9.42 / 11.2) | vermutet |
| `+0x74`..`+0x80` | float | INT, GNT, ABILITY, ARRIVAL | | offen |
| `+0x84` | Liste | Relationships | Verweise auf Kindtypen (Waffe des Bugs, Munition der Waffe, Geschoss der Munition) | `0x495990`, `uniman_create_unit_497420` (Kinder aus `+0x84`) |
| `+0x8c` | Liste | | leer angelegt | `0x495990` |
| `+0x94` | uint32 | (Flagspalte vor den Verweisen) | Typflags, siehe unten | `row_check_4b1050`, `unit_slot_assign_4aeec0`, `fn_4a5280` |
| `+0x98` | int | | Klassenkennung aus dem Typkatalog `+0x04` | `0x495990` Ende |

Beleg der Wertzuordnung durch Datenfluss: Soldat `Unit1` in `platoons/inplay.plt` (Typ 123) hat die sieben Werte `19.4 19.4 77.6 48.5 29.1 19.4 0.0`. Zeile 123 hat STR 20, ACC 20, RANGE 80, HP 50, SPD 30, PSI 20, ARM 0. `0x4b1430` kopiert genau in dieser Reihenfolge, `0x4b04e0` skaliert mit `(105 - rand() % 10) * 0.01` (`0x55c840` = 105.0, `0x55c370` = 0.01), hier 0.97. Damit sind die Kopfnamen ACC, ARM, HP, RANGE, PSI, SPD, STR durch den Code bestätigt.

Beleg der Verweise durch Daten: Bug Typ 15 verweist auf 144 (Klaue), Waffe 167 auf Munition 0, Munition 2 auf Geschoss 80.

Typflags `+0x94` (Bits, soweit belegt oder aus den Daten geschlossen):

| Bit | Bedeutung | Beleg |
|---|---|---|
| `0x1` | mit `0x8` zusammen: vom Spieler ausrüstbar (`(f & 9) == 9`) | `row_check_4b1050` |
| `0x4` | Anzug: Typ geht nach Soldat `+0x4c` | `unit_slot_assign_4aeec0` |
| `0x8` | Waffe (Quelle von Schaden) | `fn_4a5280` (`src+0x18 & 0x88`) |
| `0x10` | Spezialist: Typ geht nach Soldat `+0x50`, Tragfähigkeitszeile `0x56d300` | `0x4aeec0`, `0x4b0ff0` |
| `0x40` | Munition | vermutet (alle Munitionszeilen) |
| `0x80` | Geschoss (Quelle von Schaden) | `fn_4a5280` |
| `0x100` | Schaden sofort (nicht je Sekunde oder je Schuss geteilt) | `fn_4a5280` |
| `0x400` | bei Quelle und Ziel gesetzt: Kennzeichen im Schadenssatz | `fn_4a5280`, Bedeutung offen |
| `0x800`, `0x1000`, `0x2000` | bei Quelle und Ziel gesetzt: Effektnachrichten `0x1c15`, `0x1c14`, `0x1c13` (Flamme, Funken, ...) | `fn_4a5280`, `flame_unit_on_message_46c1e0` (vermutet Flamme) |
| `0x10000` | Terraner (Ziel); mit Spielschalter `+0x80` Bit `0x40` unverwundbar | `fn_4a5280`, Daten |
| `0x20000` | Arachniden (Ziel); mit Schalter Bit `0x80` unverwundbar | ebenda |
| übrige hohe Bits | offen | |

Beispiel (gekürzt, nur Beleg): `167 1 0 0 0 5 10 0 0 0 0 -5 -7.5 30 0 0 0 -5 20 0 1.1 ... 3925938185 0` (Waffe: ARM -5, HP -7.5, RANGE 30, SPD 0, Flags `0xea011009`, Verweis Munition 0).

### 2.3 `units/st_weaponmods.txt`

Belegt aus `weapon_mods_load_495d00`:

- Modus `0x560a78`; Zahlen per `fscanf` (`%f` bei `0x569208`, `%d` bei `0x5610d4`), nach jeder Zahl Leerraum überspringen (`file_skip_whitespace_495e00`: `\n`, `\t`, Leerzeichen, `\r`; stoppt am EOF).
- Abschnitt 1: 48 Zeilen zu 51 float nach `0x5cb020` (Zeile 0xcc Byte). Zeile = Schadensart der Quelle, Spalte = Rüstungsart des Ziels.
- Abschnitt 2: 214 int nach `0x5cd9c0`: Zeile je Quelltyp, -1 = keine.
- Abschnitt 3: 214 int nach `0x5cd660`: Spalte je Zieltyp, -1 = keine.
- Rückgabe 0, sobald eine Zahl fehlt. In der Datei stehen drei Leerzeilen zwischen den Abschnitten, das ist durch das Überspringen abgedeckt.

Aus den Daten (Installation): 48 Quelltypen haben eine Zeile (u. a. Waffen 156 bis 200, Geschosse 80 bis 87, Zielscheiben 42 bis 44), 50 Zieltypen eine Spalte (Bugs 13 bis 27, Anzüge 92 bis 109, Terraner 116 bis 127 u. a.). Spalte 14 wird von keinem Typ benutzt. Werte sind Faktoren wie 0.33, 0.5, 1, 1.5, 2, 3, 4, 5.

### 2.4 `units/st_promote.txt`

Belegt aus `promote_table_load` (`src/re/game/files.cpp`): Modus `"rt"`, 8 mal `fscanf("%f %f %f %f %f %f %f")` in die Tabelle `0x5b7a00` (9 x 7 float), Zeile 0 bleibt 0. Fehlt die Datei, stürzt das Original ab (Nachbau: Meldung "Error reading promotion file!" und 0).

Bedeutung (belegt über `promote_apply_levels_4ae720`): Zeile r = Zuwachs der sieben Soldatenwerte beim Erreichen von Rang r (1 bis 8). Spaltenreihenfolge wie der Soldatenblock `+0x5c`: STR, ACC, RANGE, HP, SPD, PSI, ARM. Beispiel Zeile 1: `10 10 10 10 0 10 0`.

### 2.5 Soldat im Spielstand (`Unit%d`-Zeile)

Den INI-Rahmen und die Prüfsumme liest und schreibt das Subsystem Dateien (`docs/formate.md`). Die Zeile selbst gehört hierher. Belegt aus dem Schreiber `0x4afa00` (Format `0x56d974`):

```
Unit%d="%s" %d %f %f %f %f %f %f %f %d %d %d %d %d %s %s %s %s %s %s %s %d %d %d %d %d %d %d %d
```

| Nr | Wert | Soldat-Offset | Bedeutung |
|---|---|---|---|
| 1 | Name | `+0x00` | bis 63 Zeichen (`strncpy64_4aef50`) |
| 2 | Flags | `+0x44` | beim Schreiben auf `& 0x21a` maskiert; `0x2` tot, `0x4`: Platz wird leer geschrieben |
| 3..9 | 7 float | `+0x5c..+0x74` | STR, ACC, RANGE, HP, SPD, PSI, ARM |
| 10 | int | `+0x54` | Rang (0 bis 8) |
| 11 | int | `+0x78` | Zähler, vermutet Abschüsse (Auszeichnung ab 21) |
| 12 | int | `+0x7c` | Erfahrung |
| 13 | int | `+0x80` | Zahl der Einsätze |
| 14 | int | `+0x84` | Gesicht, Index in Tabelle `0x592488` (20 Byte je Eintrag, `+4` = weiblich) |
| 15..17 | Typname | `+0x48`, `+0x4c`, `+0x50` | Grundtyp, Anzug, Spezialist; -1 wird `NULL` (`0x56da1c`) |
| 18..21 | Typname | `+0x88..+0x94` | Ausrüstung: zwei Waffenplätze, zwei Technikplätze |
| 22..29 | 8 int | `+0x98..+0xb4` | Auszeichnungen und Merker (siehe 3.5) |

Leere oder ungültige Plätze werden als `Unit%d=` geschrieben (`0x56d968`). Es gibt 57 Plätze (`pl+0x164`, 0x39). Plätze 54 bis 56 ohne Grundtyp bekommen beim Schreiben `116 + weiblich` (Typ 116/117, Kampfingenieur). `[UPGRADES]` listet `unit%d=<Typname>` für jeden Typ, dessen Merker in `pl+0x248` 1 ist. `UP=%d` ist `pl+0x158` (Aufrüstpunkte, siehe 3.4). Der Leser der Zeile ist im Nachbau noch nicht gefunden (offen).

### 2.6 Dateinamen der Modelle (Nachbar Modelle)

Belegt aus `pow_path_by_unit_type_49b850` (Format `0x56b980` `"%s/%s%s%s.pow"`) und `pow_path_numbered_49b7f0` (Format `0x56b960` `"%s/%s_%s%d%s%S.pow"`, Ordner `0x56b974` `"Export/POWs"`). Auf der Platte heißen die Dateien `.pdo` (Umsetzung offen, Nachbar Modelle). Muster in `export/pows` (vermutet aus Namen):

- Trooper: `t<kürzel><ma|fe><hsetup|manims|wounded>`, z. B. `tcapmahsetup`, `tcapfemanims`, `tmedicmamwounded`; Kürzel aus Typkatalog `+0x08`.
- Waffen: `h<n>_<kürzel><rang+1><h|m>[l|r]`, z. B. `h1_wlr1h`, `h4_wcc2hl`; `h<n>` aus dem Tragepunktbit (Tabelle `0x49b7d0`), `l`/`r` bei zwei Waffen.
- Bugs: eigene Namen (`cwarm`, `crwarm`, `ccham`, `hopper`, `tanker`, ...), Zuordnung nicht im Typkatalog (`+0x08` leer).

### 2.7 Tabellen, die nur in der Exe stehen

Diese Daten braucht der Neubau, sie liegen aber nicht in einer Spieldatei:

| Adresse | Inhalt | Form |
|---|---|---|
| `0x58e9f0` | Typkatalog, 214 x 32 Byte | `+0x00` Name (`ST_UNIT_TYPE_...`, Schlüssel in `.plt`), `+0x04` Klassenkennung, `+0x08` Modellkürzel, `+0x0c` Tragepunktbits, `+0x10` Vorgabewaffe, `+0x14` zweite Vorgabewaffe, `+0x18`/`+0x1c` Vorgabetechnik (je Typindex oder -1) |
| `0x56ccb8` | Stufentabelle, 50 x 16 Byte | `+0` Stufe 1..50, `+4` Erfahrungsschwelle, `+8` Wert 12..50 (offen), `+0xc` Rang 0..8 |
| `0x56cfd8` | Höchstzahl je Rang (int) | Rang 0: 57, 1: 6, 2: 3, 3: 3, 4 bis 6: je 1, 7 und 8: 0 (belegt als Bytes; ob 7/8 wirklich 0 bedeutet, offen) |
| `0x56d288` bis `0x56d300` | Tragfähigkeit, 6 Zeilen x 6 int | `[0]` Höchstzahl Gegenstände, `[1..4]` Plätze je Tragepunktbit 0..3, `[5]` 1 = zweite Waffe gleich der ersten |
| `0x56d318` | Aufrüstungen, 14 x 12 Byte | (Grundtyp, aufgerüsteter Typ, Kosten in UP), z. B. (156, 157, 55) |
| `0x5632dc` u. a. | 30 Animationsnamen (Zeigerliste in `anim_name_index_427990`) | `null`, `idle`, `passive`, `stealthwalk`, ... `firing`, `handsignal`, `pullrope` |
| Konstanten | `0x55c398` = 1.2 (Auszeichnungsfaktor), `0x55c4cc` = -0.5 (Abfall), `0x55c840` = 105, `0x55c370` = 0.01, `0x55c32c` = 0.2 (wenig Leben), `0x55ca0c` = 4800 (Breakpoint-Tempo) | |

Kategorien des Typkatalogs (aus den Namen, belegt durch Auslesen von `0x58e9f0`): 0 bis 12 Munition, 13 bis 28 Bugs, 29 bis 71 Kulisse (`PE_`), 72 bis 91 Geschosse, 92 bis 109 Anzüge (Command, Marauder, Scout je Stufe 0 bis 2, männlich und weiblich), 110 bis 142 Terraner, 143 bis 200 Waffen (195/196 Technik dazwischen), 201 Fahrzeug, 202 Kamera, 203 bis 209 Technik, 210 Munition, 211 bis 213 Terraner.

Klassenkennung `+0x04` ist der Index in die Klassentabelle `0x869f3c` (Rückruf und Größe der Steuerdaten, `table_entry_set_537960`). Beleg: die Registrierungen `0xec` (Rückruf `0x469b30`), `0xed` (`0x468020`), `0xee` (`0x459ea0`), `0xf0` (`0x4759f0`) passen zu den Kennungen von Sniper, Shotgun, Luftschlag und Twin50/80 im Katalog.

## 3. Verhalten des Originals

### 3.1 Laden

- `global_5b7b3c_reload_4aed70`: alte Attributtabelle freigeben, `promote_table_load`, Attributtabelle `0x4b0980`, Symbole `unit_type_icons_load_4b08e0`; 1 bei Erfolg (belegt).
- Nach dem Lesen trägt `0x4b0980` in jeden der 214 Sätze `+0x98` = Katalog `+0x04` ein (belegt, `0x495990` gleich).
- Wann `weapon_mods_load_495d00` läuft, ist offen (kein Aufrufer in Ghidra; vermutet Aufruf über Zeiger beim Spielstart).

### 3.2 Wirksamer Typ eines Soldaten

`last_not_minus1_of3_at48_4aea90`: der letzte der drei Typen `+0x50`, `+0x4c`, `+0x48`, der nicht -1 ist, sonst `+0x48` (belegt). Also Spezialist vor Anzug vor Grundtyp.

### 3.3 Soldaten anlegen

- `unit_new_4aef70`: 0xbc Byte, Name aus `0x56afd4`, `+0x48` = 122 (MI), `+0x4c`/`+0x50` = -1, Gesicht 22, Rang 0; dann Werte kopieren mit Zufallsfaktor (`0x4b04e0`, Modus 1), Stufe zurücksetzen (`0x4ae7b0`), Platz zuweisen mit Typ 122 (belegt).
- `unit_new_named_4aeff0(typ, rang, gesicht, name)`: wie oben, übernimmt die Angaben (belegt).
- Zufallsrekrut `random_name_entry_add_4b0320`: Geschlecht `rand() % 2` (`0x4b0230`, vermutet aus dem Namen), Typ 122 + Geschlecht, Gesicht männlich `rand() % 60 + 22`, weiblich `rand() % 22 + 84` (`random_range_4b0250`, belegt), Name zufällig (`0x4b0280`).
- `unit_slot_assign_4aeec0(ctx, soldat, typ)`: Flags des Typs `0x10` setzen Spezialist, `0x4` Anzug (Spezialist -1), sonst Grundtyp (Anzug und Spezialist -1). Fehlt der Grundtyp: 122 bzw. 123 je nach Geschlecht des Gesichts. Dann Vorgaben aus dem Katalog (`0x4b04c0`) und Ausrüstung prüfen (`slots88_revalidate_4b1560`) (belegt).
- Werteblock `0x4b04e0`: STR, ACC, RANGE, HP, SPD, PSI, ARM aus der Attributzeile des **Grundtyps**, alle mal `s`; `s = (105 - rand() % 10) * 0.01` bei Modus 1, sonst 1 (belegt).
- Anzug und Spezialist addieren ihren Block erst beim Lesen dazu (`add_slot_block_4b1470`: 7 Werte plus Block von `+0x50`, sonst `+0x4c`; belegt).

### 3.4 Ausrüstung

- Vorgaben (`unit_apply_type_rows_4b0420`, `0x4b0490`): Waffenplätze `+0x88`/`+0x8c` leeren, dann Katalog `+0x10` als Waffe 0 und, wenn Katalog `+0x14` nicht -1 ist, **ebenfalls Katalog `+0x10`** als Waffe 1 (Fehler des Originals, im Nachbau so markiert; ohne Wirkung, weil `+0x14` im Katalog überall -1 ist). Technik `+0x90`/`+0x94` = Katalog `+0x18`/`+0x1c` (belegt).
- Tragfähigkeitszeile `table_row_for_object_4b0ff0`: Spezialist `0x56d300`; Anzug `0x56d2b8 + Class * 24` (Class aus der Attributzeile des Anzugs); sonst mit Kampfgeschirr (Typ 203 in der Ausrüstung) `0x56d2a0`, ohne `0x56d288` (belegt).
- Prüfung `row_check_4b1050(soldat, gegenstand)`: -1, wenn `(flags & 9) != 9`, wenn Flag `0x10` ohne Spezialist, wenn die Tragepunktbits von wirksamem Typ und Gegenstand nichts gemeinsam haben (`unit_type_flags_and_49b780`) oder die Zeile für das höchste gemeinsame Bit 0 Plätze hat. 2, wenn die Plätze die Höchstzahl `[0]` übersteigen. Sonst 0, außer der Schalter `table_58cd38_get4(3)` ist aus und die Stufe des Soldaten (`*(+0x58)`) liegt unter Grade Needed: dann 1 (belegt).
- Eintragen `row_slot_set_4b1180`: nur bei Prüfung 0. Zeilenwert 1: Platz `+0x88 + idx * 4` setzen (vorher beide Plätze leeren, wenn die erste Waffe mehr als einen Platz belegt). Zeilenwert 2: Waffe 0 setzen, Waffe 1 gleich oder -1 je nach Zeile `[5]`. Sonst Meldung "Too many slots" (`0x56dcb8`) (belegt).
- Aufrüstungen: Tabelle `0x56d318`; frei, wenn `UP >= Kosten` oder der Schalter gesetzt ist (`table_entry_match_4b1830`). `entry_56d318_matches_4b17e0` wählt je nach Merker `pl+0x248` den aufgerüsteten oder den Grundtyp (belegt).
- Waffenmodell `unit_weapon_model_load_42d7d0`: passen Waffe und Einheit nicht (`0x49b780` = 0), Meldung "Unit/Weapon Combination Error"; Pfad über `0x49b7f0` (belegt).

### 3.5 Erfahrung, Stufe, Rang, Beförderung

- Stufe zur Erfahrung `table_56cca8_by_threshold_4ae580`: letzter Eintrag der Stufentabelle mit Schwelle ≤ Erfahrung (belegt). Schwellen 0, 100, 200, ... 6000 (Stufe 20), danach bis 1039000 (Stufe 50).
- Rang zur Stufe: Feld `+0xc` (0 bis 8). Rang 1 ab Stufe 7 (800), Rang 2 ab Stufe 10, ... Rang 8 ab Stufe 45 (belegt aus der Tabelle).
- `promote_apply_levels_4ae720(soldat, ziel)`: solange Rang `+0x54` < ziel: Rang + 1, Zeile Rang von `st_promote` auf die sieben Werte addieren; danach `+0x58` = Stufeneintrag zur Erfahrung (belegt).
- Nach dem Einsatz `slots_add_score_promote_51fad0`, je Teilnehmer (21 Plätze ab `+0x1f4`, nicht tot):
  1. Einsatzpunkte = bisherige Punkte + 100; Erfahrung += Einsatzpunkte.
  2. HP-Wert `+0x68` += 2 x (Stufe neu - Stufe alt).
  3. Liegt der Zielrang über dem aktuellen (`table_field_c_gt_field54_4ae600`): vom Zielrang abwärts den ersten Rang suchen, dessen Höchstzahl (`0x56cfd8`) im Platoon noch nicht erreicht ist (`slots_count_lt_limit_4ae650`), befördern (`0x4ae720`) und Anzug entfernen (`unit_reset_field4c_notify_4b1390`: `+0x4c` = -1, Platz neu zuweisen).
  4. `+0x78` += Zähler aus dem Einsatz (vermutet Abschüsse), Einsätze `+0x80` += 1.
  5. Bestimmte Einsätze (Namen bei `0x58b2d8`, `0x58b2d0`, `0x58b2c8`) setzen `+0x98`, `+0x9c`, `+0xa0` auf 1.
  6. Einmalig: `+0x78` > 20: STR x 1.2, `+0xa4` = 1. Einsätze > 10: ACC, HP, RANGE x 1.2, `+0xa8` = 1.
  7. Zustand 2 in `+0xac`/`+0xb0`/`+0xb4` wird 1, bei `+0xb0` zusätzlich HP x 1.2 (belegt; Auslöser der 2 offen).

### 3.6 Nachschub

`unit_refill_in_range_46d0d0` (belegt, Zusammenfassung des Nachbaus): Einheiten derselben Seite im Umkreis (Abstand² < (Radius `+0xa4` + 4.5)²) mit Flag `0x10000` bekommen je Waffe Munition bis zum Bedarf (Nachricht `0x261`), begrenzt durch das Guthaben `+0x36c` / Preis (Attribut `+0x30` des Munitionstyps). Wechsel in/aus Reichweite spielt Ton `0x321`.

### 3.7 Schaden

`fn_4a5280(quelle, ziel, abstand, ort, richtung, normale)` (belegt; der dritte Parameter ist ein Abstand zum Explosionszentrum, Logtext `0x56bc34`):

1. Ohne Steuerung beim Ziel (`+0xcc`) 0. Quelle ohne Flag `0x88` (Waffe oder Geschoss): Logzeile `0x56bc90`, 0. Ziel mit `0x88`: 0. Nachricht `0x21a` an das Ziel ungleich 0 (Ziel lehnt ab): 0.
2. Abfall: Reichweite R = Quelle `+0x88`. R ≤ 0: f = 1. Sonst Abstand auf R klemmen (Logzeile), f = 1 - 0.5 * Abstand / R.
3. Faktor m = `mods[zeile[quelltyp]][spalte[zieltyp]]`, 1 wenn Zeile oder Spalte negativ.
4. dHP = m * Quelle `+0x84` * f, dARM = m * Quelle `+0x80` * f (Werte der Attributzeile: HP, ARM; bei Waffen negativ).
5. Ohne Flag `0x100`: SPD (`+0x90`) > 0: beide durch SPD teilen; sonst beide mal `frame_seconds_avg` (Dauerschaden).
6. Außer bei Unverwundbarkeit (Spielschalter `+0x80` Bit `0x40` und Ziel `0x10000`, Bit `0x80` und Ziel `0x20000`): auf das Ziel anwenden (`float_pair_step_4a5660`, Schritt 8).
7. Rückstoß = f * STR (`+0x94`) * Richtung; Richtung ohne Angabe normiert (Ziel - Quelle); Normale ohne Angabe (0, 0, 1). Gemeinsame Bits `0x800`/`0x1000`/`0x2000` lösen `0x1c15`/`0x1c14`/`0x1c13` aus; dann Nachricht `0x219` an das Ziel (Kennung der Quelle, Schadenssatz), deren Ergebnis zurückgegeben wird.
8. `float_pair_step_4a5660(ziel, {dHP, dARM}, 0)`: Panzerung P = `+0x80`, Gesundheit G = `+0x84`. P ≤ 0: G += dHP. Sonst: dARM = 0 (oder NaN): nichts. t = -P / dARM; P += dARM; ist P danach ≤ 0: G += dHP; sonst bei t < 1: G += t * dHP. Danach G und P auf ≥ 0 klemmen.

Wenig Leben `low_health_notify_42c760` (belegt): einmal je Einheit (Merker `+0x2c` Bit `0x800`), wenn Panzerung/Max (`+0x268`) unter 0.2 fällt; für die Typen der Menge `id_in_set_41f9f0` (u. a. 96, 97, 102, 103, 108 bis 115, 120 bis 128, 132, 135 bis 142, 211 bis 213) zählt Gesundheit/Max (`+0x25c`). Meldung `0x283` mit 8. Bei negativem Schaden zusätzlich mit 10 % Wahrscheinlichkeit `0x283` mit `0x8000`.

NaN und 0/0: Das Original vergleicht in der Form `!(x >= 0.2)`, `!(R > 0)`, `!(P > 0)` (x87 `FCOMP`, ungeordnet zählt als wahr). Ein NaN-Verhältnis (z. B. Panzerung 0 bei Maximum 0) meldet darum sofort "wenig Leben", ein NaN-Reichweitenwert ergibt f = 1. Der Neubau behält genau diese Vergleichsformen bei (`compute_hit`, `apply_hit`, `low_health`) und testet sie. Ob Maximum 0 mit den Spieldaten vorkommt, ist offen (Herkunft von `+0x268`/`+0x25c` nicht verfolgt).

Tod, Verwundung und Bergung laufen über Nachrichten an die Steuerung (`0x219` und folgende) im Klassencode; im Nachbau großteils naked asm (`unit_event_cb_4207c0`, `wound_events_init_42bfd0`), Einzelheiten offen.

### 3.8 Animation

- Zustände: 30 Namen (Tabelle in 2.7). `anim_name_index_427990` sucht ohne Groß-/Kleinschreibung (belegt).
- Zustandsautomat `unit_anim_state_update_4213a0` (naked asm, nur Struktur): Richtung zum Ziel, Zustand `+0x3c` (25 Fälle, Tabelle `0x421de4`) und Folgezustand `+0x38` (29 Fälle, `0x421e48`) wählen die Animationen `+0xa8`/`+0xa4` und das Tempo; Töne über `unit_state_sound_421ec0`.
- Ereignisse: `events_insert_all_4212e0` trägt für bis zu 210 Spuren je zwei Ereignisse mit Rückruf `unit_anim_event_cb_420a00` ein, bei Spur `0x3a`, `0x80`, `0xc6` eins mit Schlüssel 12.0. Der Rückruf wertet `ereignis % 70` aus (Bytetabelle `0x421264`) und wählt die nächste Animation (naked asm, nur Struktur).
- Wiedergabe (belegt, nachgebaut und geprüft, Einzelheiten in `docs/objekte.md`):
  - `anim_update` `0x5366e0`: Zeit t = alt + dt * Tempo, klemmen (Bit 12) oder umlaufen; Ereignisse im Intervall (alt, t] in die Aufschubliste des Ziels. Länge 0 hängt im Original (Neubau: abfangen).
  - `anim_seek` `0x54ce40`: Schlüssel je Kanal vorwärts suchen, Zeiten uint32, exakter Vergleich.
  - `spw_animate_object` `0x5422a0`: Breakpoint-Spuren, Position += `frame_seconds_avg` * 4800 * Tempo; Überblendung über Fortschritt `+0xe8` (Zeitfaktor * Tempo, bis 1.0).
  - `sprite_anim_step` `0x536900`: Sprite-Blätter (Bild += Tempo bzw. Zeit * Tempo * 30).
- Zeitbasis (belegt, `docs/frame.md`): Objektzeit dt = `g_time_scale` (= Bild-ms / 30) * Objektfaktor `+0x64`. Das Spiel tickt mit 30 Hz.

### 3.9 Laufzeiteinheit

- `uniman_create_unit_497420` (naked asm, Struktur belegt): Einheit aus dem freien Pool, nach Beschreibung (Typ, Besitzer, Position, Zielliste) füllen; mit Flag `0x80000` Szenenknoten; Kinder aus der Verweisliste `+0x84` des Typs (Nachricht `0x113`): so bekommt ein Bug seine Klaue, eine Waffe ihre Munition. Leerer Pool: Statistik ins Log, dann Absturz wie im Original.
- Werte der Laufzeiteinheit (vermutet aus den Lesern, nicht beim Anlegen verfolgt): Flags `+0x18` = Attribut `+0x94`, Typ `+0x1c`, Position `+0x20`, ab `+0x40` die Attributwerte mit Versatz `+0x40` (ARM `+0x80`, HP `+0x84`, RANGE `+0x88`, PSI `+0x8c`, SPD `+0x90`, STR `+0x94`), Steuerung `+0xcc`.
- Takt `unit_tick_433970` (Struktur): Zustand prüfen, Abklingzeiten fortschreiben, Lebensanzeige über dem Objekt, dann Befehlsfolge (`0x4336d0`, `0x435240`, `0x43d560`, `0x43d7e0`).
- `spawn_three_troopers_4b2db0` als Beispiel einer Fabrikfunktion: Vorlage Typ 122, Versätze (0, 0), (2.5, 0), (2.5, 2.5), Gesundheit halbiert, Animation `0xac`/`0xb9` per Zufall (belegt).

### 3.10 Waffen feuern

Das Feuern liegt im Klassencode je Waffenart. Die Rückrufe sind über die Klassenkennung des Katalogs erreichbar und im Nachbau nur als naked asm 1:1 vorhanden; beschrieben ist hier nur, was Kopfkommentare und Registrierungen zeigen:

| Kennung | Typ (Katalog) | Rückruf | Größe Steuerdaten | Hinweise aus dem Nachbau |
|---|---|---|---|---|
| `0xec` | 192 Sniper | `0x469b30` | `0x1b4` | Texte `sprites/effects/sight.ppm`, `sprites/effects/sniper_frame` (Zielfernrohr) |
| `0xed` | 188/189 Shotgun | `0x468020` | `0x16c` | `draw_beam_quad_467c50`, Mündungsfeuer `sprites/effects/muzzlf03.ppm` |
| `0xee` | 143 Luftschlag | `0x459ea0` | `0x540` | Logtext `[Airstrike_Destroying]`, Modell `Export/Pows/grenade.pow` |
| `0xf0` | 198/199 Twin50/80 | `0x4759f0` | `0x1c4` | Modell `Export/Pows/Twin50.pow`, Knochen `swivel` |
| `0xea` | 197 Mikroraketen | `0x454b10` | `0x2a4` | |

Belegt sind außerdem: Schaden je Treffer über `fn_4a5280` (3.7), mit SPD als Teiler je Schuss oder Dauerschaden je Sekunde bei SPD 0; Munition als Kindobjekt der Waffe (Verweise, 3.9); Nachschub nach Preis (3.6); die Animationszustände `firing`, `reload`, `changeweapon` (2.7). Offen: Feuerrate und Abklingzeit, Verbrauch je Schuss (Spalte AMMO, bei Waffen negativ), Magazine (NumClips, NumHarnessClips), Nachladen, Anlegen der Geschosse (Typen 72 bis 91) und ihr Flug. Diese Regeln müssen vor E10 aus den Rückrufen gelesen oder im Spiel gemessen werden.

### 3.11 Zahlen, Zufall, Rechengenauigkeit

- Zufall: MSVC-`rand` (`crt_rand_54e0bf`): `seed = seed * 0x343fd + 0x269ec3`, Ergebnis `(seed >> 16) & 0x7fff`; `srand` `0x54e0b5` (belegt).
- Das Original rechnet unter D3D7 mit 24-Bit-FPU (`docs/architektur.md`, `docs/objekte.md`). Der Neubau rechnet in float mit SSE; Vergleiche mit dem Original brauchen Toleranzen.

### 3.12 Befund C3M4: Granate im Team (Welle 7)

Befund C3M4 (Durchlauf Welle 7: elf Soldaten tot in 10 s, 26 Schadensereignisse, zusammen 733,2, kein Bug im Bild): Nachgestellt mit restta (Stand Vorbereitung Welle 8, --mission C3M4 --seed 1, Debug "weapons" nach 90 Bildern): der Leutnant (Einheit 67, Granatwerfer 160) zielt auf einen Bauwagen ST_UNIT_TYPE_PE_CONSTRUCTION_VEHICLE der Partei Computer (Einheit 49, Platzierung "P ... 2", 73 m entfernt), "schüsse 3", "treffer 25", "tote 11". Die Granate flog gerade aus 1.2 m Höhe und traf den nächsten Kameraden der Keilform als Einheitenkreis (0.5 + 0.1 m), Explosion mit RANGE 15 der Granate 80 (HP -50, ARM -30, Flag 0x100: ungeteilt) mitten im Team. Im Original fliegt die Granate im Bogen (0x453ec0) und prüft im Flug nur Karte und Kartenobjekte, nicht Einheiten. Plasma-Bugs waren nicht beteiligt (sechs auf der Karte, alle über 300 m entfernt) und machen im Original keinen Schaden (Klasse 0xac hat keinen Fall für 0x23b, die Kugel der Klasse 0xad ruft fn_4a5280 nie). Die Zielwahl selbst ist wie im Original: der Bauwagen (Typ 0x37, Klasse 0xbc antwortet auf 0x21c immer 0) ist ein gültiges Ziel. Korrektur: Bogenflug, Test in test_weapons_combat.cpp mit den Werten der Installation (kein Schaden am Team in 10 s). 

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Alles in diesem Subsystem außer dem Zeichnen ist reine Logik: keine OpenGL-, keine Plattformaufrufe. Es gehört in die Bibliothek `restta_core` (wie die Tests) und läuft damit unverändert auf XP, Linux und macOS.
- Dateien nur über `core/files.h` (Grundlage). Parser arbeiten auf `std::string_view` mit dem Dateiinhalt, damit Tests ohne Dateisystem laufen.
- Keine Strukturen per `memcpy` aus Dateien; Felder einzeln lesen. Laufzeitobjekte haben benannte Felder statt Offsets.
- Die Nachrichtenkennungen des Originals (`0x219`, `0x21a`, `0x283`, `0x1c13` bis `0x1c15`, `0x113`, ...) werden zu typisierten Aufrufen oder Ereignissen. Jede Stelle nennt im Kommentar die alte Kennung als Beleg.
- Tabellen aus der Exe (2.7): Empfehlung sind eigene, kleine Tabellen der Engine mit Quellenadresse im Kommentar, damit die Engine keine Daten aus der Original-Exe liest. Entscheidung offen (Frage 1 in Abschnitt 7).
- Gemeinsame Typen aus der Grundlage: `restta::vec3` und `restta::mat4` aus `core/math.h`, Log `core/log.h`, Dateien `core/files.h`. `Random` aus `core/random.h` (neu, gibt es in der Grundlage noch nicht). C++20 laut `engine/CMakeLists.txt`, `std::span` ist also erlaubt.
- Zufall über eine Schnittstelle; ein Backend bildet MSVC-`rand` nach, damit Vergleichsläufe mit gleichem Startwert gleiche Rekruten liefern.

### 4.2 Module und Header

```
engine/core/random.h               Zufallsquelle (MSVC-LCG und freie Quelle), falls die Grundlage keine hat
engine/game/units/unit_types.h     Typkatalog (TypeId, Kategorie, Klassenkennung, Modellkürzel, Tragepunkte, Vorgaben)
engine/game/units/attr_table.h     st_db_attr.txt: Satz, Flags, Parser
engine/game/units/weapon_mods.h    st_weaponmods.txt: Faktortabelle, Parser
engine/game/units/progression.h    Stufentabelle, Rang, Höchstzahlen, st_promote.txt, Beförderung, Auszeichnungen
engine/game/units/soldier.h        Soldat des Platoons, Werteblock, Codec der Unit%d-Zeile
engine/game/units/loadout.h        Ausrüstungsprüfung, Tragfähigkeit, Aufrüstungen, Vorgaben
engine/game/units/damage.h         Schadensberechnung, Panzerung/Gesundheit, wenig Leben
engine/game/units/unit.h           Laufzeiteinheit, Fabrik, Kinder, Takt-Schnittstelle
engine/game/anim/anim_states.h     30 Animationszustände, Namen, Auswahlregeln der Einheit
engine/game/anim/anim_player.h     Spur-Wiedergabe, Ereignisse, Breakpoints (gegen eine abstrakte Spurquelle)
engine/game/units/model_names.h    Dateinamen der Modelle aus Typ, Geschlecht, Tragepunkt, Stufe
```

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/game/units/unit_types.h
namespace restta::units {

using TypeId = int16_t;               // 0..213, -1 = keiner
constexpr int kTypeCount = 214;       // 0xd6, Schleifen in 0x49b890, 0x4b0980

enum class Category : uint8_t { Ammo, Bug, Prop, Projectile, Suit, Terran, Weapon, Tech, Vehicle, Other };

struct UnitType {
    const char* name;          // Schlüssel in .plt, Katalog +0x00
    uint16_t class_id;         // Klassenkennung, Katalog +0x04
    const char* model;         // Modellkürzel, Katalog +0x08 ("" = keins)
    uint32_t hardpoints;       // Tragepunktbits 0..3, Katalog +0x0c
    TypeId default_weapon[2];  // Katalog +0x10, +0x14
    TypeId default_tech[2];    // Katalog +0x18, +0x1c
};

const UnitType& unit_type(TypeId id);
TypeId find_type(std::string_view name);          // ohne Groß-/Kleinschreibung, -1 (0x49b890)
Category category(TypeId id);
uint32_t common_hardpoints(TypeId a, TypeId b);    // 0x49b780

}  // namespace restta::units
```

```cpp
// engine/game/units/attr_table.h
namespace restta::units {

enum AttrFlag : uint32_t {
    kFlagPlayerItem = 0x1, kFlagSuit = 0x4, kFlagWeapon = 0x8, kFlagSpecialist = 0x10,
    kFlagAmmo = 0x40, kFlagProjectile = 0x80, kFlagInstantDamage = 0x100, kFlagMark400 = 0x400,
    kFlagFx800 = 0x800, kFlagFx1000 = 0x1000, kFlagFx2000 = 0x2000,
    kFlagTerran = 0x10000, kFlagArachnid = 0x20000,
};

struct Stats {                 // Spalten ACC..ARRIVAL, Reihenfolge der Datei
    float acc, mor, arm, hp, range, psi, spd, str, ammo;
    float mass, force, size, ru, nhr, nhl, intel, gnt, ability, arrival;
};

struct AttrRecord {
    TypeId id = -1;
    int operator_kind = 0, rank = 0, grade_needed = 0, experience_value = 0;
    int num_clips = 0, num_harness_clips = 0;
    float context_value = 0;   // Munition: Preis (0x46d0d0)
    int class_index = 0;       // Anzüge: Stufe für die Tragfähigkeit (0x4b0ff0)
    Stats stats{};
    uint32_t flags = 0;
    std::vector<TypeId> links; // Kindtypen, je Zeile höchstens 7
};

struct AttrTable {
    std::array<AttrRecord, kTypeCount> rows{};
    std::array<bool, kTypeCount> present{};
    const AttrRecord& operator[](TypeId id) const;
};

struct ParseError { int line = 0; std::string message; };

// Regeln wie 0x4b0980: "//"-Zeilen überspringen, Ende bei Leerzeile oder < 29 Feldern, gleiche Kennung hängt Verweise an.
bool parse_db_attr(std::string_view text, AttrTable& out, ParseError* err = nullptr);

}  // namespace restta::units
```

```cpp
// engine/game/units/weapon_mods.h
namespace restta::units {

struct WeaponMods {
    std::array<std::array<float, 51>, 48> factor{};
    std::array<int16_t, kTypeCount> source_row{};  // -1 = keine Zeile (0x5cd9c0)
    std::array<int16_t, kTypeCount> target_col{};  // -1 = keine Spalte (0x5cd660)
    float lookup(TypeId source, TypeId target) const;  // 1.0, wenn eins fehlt (0x4a5280)
};

bool parse_weapon_mods(std::string_view text, WeaponMods& out, ParseError* err = nullptr);

}  // namespace restta::units
```

```cpp
// engine/game/units/progression.h
namespace restta::units {

struct LevelEntry { int level; int xp_threshold; int value8; int rank; };  // 0x56ccb8

const LevelEntry& level_for_experience(int xp);    // 0x4ae580
int rank_limit(int rank);                          // 0x56cfd8

struct PromoteTable { std::array<std::array<float, 7>, 9> rows{}; };  // Zeile 0 = 0
bool parse_promote(std::string_view text, PromoteTable& out, ParseError* err = nullptr);

struct Soldier;
struct Platoon;
void apply_ranks(Soldier& s, int target_rank, const PromoteTable& t);  // 0x4ae720

struct MissionTally { int score = 0; int kills = 0; };  // je Teilnehmer, Bedeutung von kills vermutet
// Nach dem Einsatz wie 0x51fad0; mission_name für die drei Sonderauszeichnungen.
void debrief(Platoon& p, std::span<Soldier*> squad, std::span<MissionTally> tally,
             std::string_view mission_name, const PromoteTable& t);

}  // namespace restta::units
```

```cpp
// engine/game/units/soldier.h
namespace restta::units {

enum class SoldierStat : uint8_t { Str, Acc, Range, Hp, Spd, Psi, Arm, Count };  // Block +0x5c

struct Soldier {
    std::string name;                   // höchstens 63 Zeichen
    uint32_t flags = 0;                 // +0x44: 2 = tot
    TypeId base = 122, suit = -1, specialist = -1;   // +0x48, +0x4c, +0x50
    int rank = 0;                       // +0x54
    std::array<float, 7> stats{};       // SoldierStat-Reihenfolge
    int kills = 0, experience = 0, missions = 0, face = 22;
    std::array<TypeId, 2> weapons{-1, -1};
    std::array<TypeId, 2> tech{-1, -1};
    std::array<int, 8> awards{};        // +0x98..+0xb4
    TypeId effective_type() const;      // 0x4aea90
};

struct Platoon {
    std::array<std::unique_ptr<Soldier>, 57> slots;  // pl+0x164
    int upgrade_points = 0;                          // UP, pl+0x158
    std::array<bool, kTypeCount> upgraded{};         // [UPGRADES], pl+0x248
};

Soldier make_soldier(TypeId type, int rank, int face, std::string_view name, const AttrTable&, Random& rng);
std::string format_unit_value(const Soldier& s);                 // Teil nach "UnitN=" (0x56d974)
bool parse_unit_value(std::string_view v, Soldier& out);         // Gegenstück, "NULL" = -1
std::array<float, 7> effective_stats(const Soldier&, const AttrTable&);  // 0x4b1470

}  // namespace restta::units
```

```cpp
// engine/game/units/loadout.h
namespace restta::units {

enum class EquipCheck : int8_t { NotApplicable = -1, Ok = 0, RankTooLow = 1, TooMany = 2 };  // 0x4b1050

struct LoadoutRules { bool ignore_rank = false; };  // Schalter table_58cd38_get4(3)

EquipCheck check_item(const Soldier& s, TypeId item, const AttrTable&, const LoadoutRules&);
bool equip_weapon(Soldier& s, TypeId item, int slot, const AttrTable&, const LoadoutRules&);   // 0x4b1180
void apply_defaults(Soldier& s, const AttrTable&);                // 0x4b04c0
void assign_type(Soldier& s, TypeId type, const AttrTable&);      // 0x4aeec0
TypeId upgraded_variant(const Platoon& p, TypeId base);           // 0x56d318, 0x4b17e0
bool upgrade_available(const Platoon& p, TypeId base, const LoadoutRules&);  // 0x4b1830

}  // namespace restta::units
```

```cpp
// engine/game/units/damage.h
namespace restta::units {

struct Vitals { float armor = 0, health = 0, armor_max = 0, health_max = 0; };

struct DamageSource {
    TypeId type; uint32_t flags; float hp, arm, range, spd, str;  // aus der Attributzeile
    vec3 position;
};

struct DamageHit {
    float d_health = 0, d_armor = 0;    // nach Faktor, Abfall, Teiler
    vec3 push{}, at{}, dir{}, normal{0, 0, 1};
    bool mark400 = false;
    uint32_t fx_bits = 0;               // gemeinsame Bits 0x800/0x1000/0x2000
};

struct Invulnerability { bool terrans = false, arachnids = false; };

// Rechnung wie 0x4a5280 ohne Seiteneffekte; false, wenn kein Schaden entsteht.
bool compute_hit(const DamageSource& src, TypeId target_type, uint32_t target_flags, float distance,
                 const vec3* at, const vec3* dir, const vec3* normal, const WeaponMods& mods,
                 float frame_seconds, DamageHit& out);
void apply_hit(Vitals& v, float d_health, float d_armor);   // 0x4a5660
bool low_health(const Vitals& v, bool uses_health);          // Schwelle 0.2, 0x42c760

}  // namespace restta::units
```

```cpp
// engine/game/anim/anim_player.h
namespace restta::anim {

enum class State : uint8_t { Null, Idle, Passive, StealthWalk, /* ... 30 wie 0x427990 */ Count };
State state_from_name(std::string_view name);   // ohne Groß-/Kleinschreibung

// Abstrakte Spurquelle, gefüllt vom Subsystem Modelle (.pdo); Tests nutzen synthetische Spuren.
struct TrackSource {
    virtual ~TrackSource() = default;
    virtual int track_count() const = 0;
    virtual int track_by_name(std::string_view name) const = 0;
    virtual uint32_t track_length(int track) const = 0;
    virtual std::span<const struct Key> keys(int track, int channel) const = 0;
    virtual std::span<const struct Event> events(int track) const = 0;
};

struct PlayerState { int track = -1; float time = 0, speed = 1; bool clamp = false, frozen = false; };

// Ein Schritt wie anim_update/anim_seek; Ereignisse in (alt, neu] (mit Umlauf) gehen an sink.
void advance(PlayerState& p, const TrackSource& src, float dt, const std::function<void(const Event&)>& sink);

}  // namespace restta::anim
```

```cpp
// engine/game/units/unit.h
namespace restta::units {

class Unit {   // Laufzeiteinheit
public:
    TypeId type() const;
    uint32_t flags() const;
    vec3 position() const;
    Vitals& vitals();
    Unit* parent() const;
    std::span<Unit* const> children() const;     // Waffe, Munition (Verweise +0x84)
    anim::PlayerState& anim();
    // Ersatz für die Nachrichten an die Steuerung +0xcc:
    virtual bool accepts_damage(const Unit& src) const;   // 0x21a
    virtual int on_damage(const Unit& src, const DamageHit& hit);  // 0x219
    virtual void on_notify(uint32_t bits);                // 0x283 (8 = wenig Leben, 0x8000 = Schmerz)
    virtual void tick(float dt);                          // 0x433970
};

struct SpawnDesc { TypeId type; int owner; vec3 pos; vec3 dir; const Soldier* soldier = nullptr; };

class UnitFactory {
public:
    Unit* spawn(const SpawnDesc& d);   // 0x497420, legt Kinder aus den Verweisen an
    void despawn(Unit* u);
};

}  // namespace restta::units
```

### 4.4 Datenfluss

```
Start:     files -> parse_db_attr / parse_weapon_mods / parse_promote -> UnitData (unveränderlich)
Platoon:   .plt (Dateien) -> parse_unit_value -> Soldier -> loadout/progression -> format_unit_value -> .plt
Einsatz:   Mission/Platzierung -> UnitFactory::spawn(Soldier oder Typ) -> Unit (+ Kinder)
Kampf:     KI/Befehle -> Waffe feuert -> compute_hit -> apply_hit -> on_damage/on_notify -> KI, Ton, Effekte
Animation: KI/Zustand -> anim::State -> Spur der Modelle -> advance -> Ereignisse -> Objektsystem (Aufschub)
Ende:      Missionsergebnis -> debrief -> Soldier
```

### 4.5 Abhängigkeiten

- Benötigt: `core/files.h`, `core/log.h`, Mathematik (vec3, Matrix), Zufall, Objektsystem (Takt, Aufschubliste), Modelle (Spurquelle, Knochen, Zeichnen).
- Wird benutzt von: KI und Befehle, Missionen, Oberfläche (Platoon, Ausrüstung, HUD), Ton, Effekte, Spielstand.
- OpenGL 2.1 und XP: Das Subsystem zeichnet nicht selbst. Kein `std::thread`, keine Abhängigkeit von neueren Windows-APIs; nur Standardbibliothek. Plattformcode nur über `engine/platform`, hier nicht nötig.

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
- Zufall: MSVC-LCG mit Startwert 1 gegen die ersten Werte, die `crt_rand_54e0bf` liefert (Formel belegt im Nachbau); Rekrut mit festem Startwert hat Faktor 0.96 bis 1.05.
- Animation mit synthetischen Spuren: Umlauf, Klemmen, Ereignisse in (alt, t], Rückwärtslauf, Länge 0 ohne Hänger.
- Modellnamen: Typ 156 Rang 0 Tragepunkt 4 ergibt `h3_wcc1...` (Zuordnung Bit zu `hN` vermutet, vorher Tabelle `0x49b7d0` auslesen); Trooper männlich/weiblich.

Nur im Spiel:

- Zustandsautomat der Animation und Ereignisrückrufe (Original nur als naked asm), Tod, Verwundung, Bergung, Nachschub, Effekte.
- Zeitverhalten bei verschiedenen Bildraten.

Vergleich mit dem Original:

- Der Nachbau `src/re` ist funktionsgenau und ersetzt im Vergleich das Original. Im Nachbau Ein- und Ausgaben protokollieren (nur in einem Vergleichszweig, nicht in der Engine): `fn_4a5280` (Quelle, Ziel, Abstand, dHP, dARM), `float_pair_step_4a5660`, `promote_apply_levels_4ae720`, `block_5c_copy_scaled_4b04e0`, `anim_seek`. Die Protokolle werden Testvektoren für die Engine-Tests (mit Toleranz wegen 24-Bit-FPU).
- Spielstand-Rundlauf: `.plt` aus dem Original laden, in der Engine speichern, Prüfsumme und Zeilen vergleichen.
- Gleicher `srand`-Startwert in Nachbau und Engine: gleiche Rekruten (Namen, Gesichter, Werte).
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
| E7 | Schaden | `damage.h/.cpp`: `compute_hit`, `apply_hit`, `low_health` | M | Tests aus Abschnitt 5; Testvektoren aus dem Nachbau, sobald vorhanden |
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
12. Rückstoß, Effektnachrichten und `0x219`-Behandlung je Klasse liegen im Klassencode (großteils naked asm); deren Regeln (Tod, Verwundung, Bergung durch Sanitäter) müssen vor E10 aus dem Nachbau gelesen oder im Spiel beobachtet werden.
