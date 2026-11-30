# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe`, 29.10.2001). Grundlage: `docs/formate.md`, `docs/locale.md`, `docs/start-und-schleife.md`, `docs/grundbibliothek.md`, der 1:1-Nachbau in `src/re/game/*.cpp` und `src/d3d/game/*.cpp`, Strings direkt aus der Exe des Nvidia-Stands gelesen (Adresse jeweils angegeben), Dateien der Installation `D:/Games/stta/restta` (nur gelesen).

Kennzeichnung: **belegt** heißt Adresse im Code oder Datei als Beleg, **vermutet** heißt Schluss ohne vollständigen Beleg. Ohne Kennzeichnung gilt eine Aussage mit Adresse als belegt.

Schon vorhanden in der Engine (Grundlage-Agent, gelesen, nicht geändert): `engine/core/files.h` (`restta::files::FileSystem`, Wurzeln, Suche ohne Groß-/Kleinschreibung, `normalize`), `engine/core/text.h` (`LineReader`, `TokenReader`, `parse_*`), `engine/core/binary.h` (`BinaryReader`), `engine/platform/platform.h` (`list_dir`, `make_dir`, `exe_dir`). Diese Spezifikation baut darauf auf und schlägt die Schicht darüber vor.

## 1. Zweck und Grenzen

### Was das Subsystem im Original tut

Das Original hat keine zentrale Dateischicht. Jeder Lader öffnet seine Datei selbst mit `fopen` der statisch gelinkten CRT (`crt_fopen` `0x54d674`, 22 Aufrufer laut `progress/nvidia-StarshipTroopers-functions.csv`), mit Pfaden relativ zum Arbeitsverzeichnis (`set_working_directory` `0x533b60`, aus `engine_init` `0x533910` mit `getcwd`). Daneben gibt es drei weitere Zugriffswege:

- INI-Dateien über die Windows-API `GetPrivateProfileStringA` / `GetPrivateProfileIntA` (Importzeiger `0x55c08c` / `0x55c0a8`), teils über den Abschnittsleser `ini_read_section` `0x403820`.
- Ganze Dateien per `CreateFileA`/`ReadFile` (`file_read_all_4872d0`) mit einem Namens-Zwischenspeicher (`find_or_load_by_name_487470`).
- Registry unter `HKLM\software\BTS\...` für Optionen, Sprache, Install-Optionen und Anzeige.

Dieses Subsystem fasst für den Neubau zusammen:

1. **Dateizugriff**: Spielpfade auflösen (Groß-/Kleinschreibung, `\` und `/`, `.\`), Spielordner und optional CD als Quelle, Schreibziel für Spielstände.
2. **Allgemeine Leser**: INI mit der Semantik von `GetPrivateProfileStringA`, Zeilen- und Zahlenleser mit dem Verhalten der MSVC-CRT (`fscanf`, `sscanf`, Textmodus), Binärcontainer (POW-Container, Dateien mit Längenwort).
3. **Konkrete Formate**, die nicht klar einem Fachsubsystem gehören: Locale-Texte, Missionstexte, Einheitentabellen (`units/*.txt`), Spielstand `.plt` samt Prüfsumme, Missions-Auswahl `interface.txt`.
4. **Konfiguration**: Optionen (0x3c-Byte-Struktur), Sprache, Anzeige-Einstellungen, Install-Optionen, Startschalter der Kommandozeile, Registry-Werte als Quelle unter Windows.

### Nachbarn (nicht Teil dieses Subsystems)

| Nachbar | Bekommt von hier | Formate, die er selbst deutet |
|---|---|---|
| Grundbibliothek (Log, Speicher) | nichts; Log `restta.log` statt `btlog.log` (`log_create`, `docs/grundbibliothek.md`) | |
| Grafik / Oberfläche | Pfadauflösung, INI-Leser für `.b2d` | `.b2d` (INI-artige 2D-Beschreibung: Texturen `[Tn]`, Rahmen `[Fn]` mit `D=`, `B<n>=`, `PB<n>=`; Lader `b2d_ini_load_404e50`, `fn_53a030`, Schriften `fonts_load_402dc0`), `.ppm` (Kennung `P7`), Farbcodes `^0`, `^1` in Texten |
| Renderer | Anzeige-Einstellungen aus der Konfiguration | Texturcache `tcache/*.txf`, `tstamp.txt` (D3D-GUIDs), beides vom D3D-Treiber erzeugt; der Neubau braucht sie vermutlich nicht |
| Welt (Terrain, Modelle) | POW-Container, Längenwort-Dateien, ganze Dateien | Inhalt von `terrain.ter`, `dobjsample.dat`, `export/pows/*.pdo`, `tset.dat`, `qtset.dat`, `materials.dat` |
| Ton | Pfade (auch CD), INI-Leser, Lautstärken aus den Optionen | `sound/sounddef.txt` (Abschnitt `SoundEffectRunTimeBindingData`, `File0` bis `File811`, `"%d,%d,%f,%f,%d"` `0x585fc0`, Lader `sound_init_4f3ab0`), `.wav` |
| Video | Pfade (auch CD), Schalter `nomovies` | `fmv/*.avi` |
| Spiel (Einheiten, Missionen, KI, Skripte) | Einheitentabellen, Spielstand, Missionstexte, `interface.txt`, Textdatei-Zwischenspeicher | `placement.txt` (`placement_file_import_487a90`), `bstarnetwork.txt` (`fn_48c240`), `bh_*.txt`, `*_data.txt`, `*stats.txt`, `formations.txt`, `export/sse/*.sse` |
| Einheiten-Typregister | Typnamen als Text; Auflösung Name -> Index macht der Nachbar | Tabelle der 214 Einheitentypen `0x58e9f0` (32 Byte je Eintrag, erster Name `ST_UNIT_TYPE_AMMO_ENERGY_CELL`, `unit_type_entry` `0x49b770`, Suche `unit_type_index_by_name_49b890` mit `_strcmpi`) |
| Eingabe | Sprache (Tastaturbelegung je Sprache, `field488_set_from_flag_401ad0` aus `0x401700`) | |

## 2. Dateien der Installation und ihre Formate

### 2.1 Bestand (Installation `D:/Games/stta/restta`, englische Nvidia-Fassung)

| Ordner | Dateien | Größe | Inhalt (Hauptformate) |
|---|---|---|---|
| `locale/` | 4 (+ `localedata.eng.orig`, Kopie) | 92 KB | `localedata.<ext>` |
| `units/` | 3 | 45 KB | `st_db_attr.txt` (23744 B), `st_promote.txt` (201 B), `st_weaponmods.txt` (18672 B) |
| `platoons/` | 2 | 12 KB | `inplay.plt` (4727 B), `training.plt` (1185 B); Spielplätze `sg0.plt` bis `sg10.plt` entstehen beim Speichern |
| `missions/` | 428 in 25 Ordnern (`c1m1a` bis `c3m7`, `endgame`) | 4.7 MB | `interface.txt` (24), `missiontext.eng`/`.ger` (je 25), `placement.txt` (23), `bstarnetwork.txt` (25), `bh_*.txt` (rund 235), `*_data.txt`, `*stats.txt`, `rhino_N.txt`, `brain*.txt` |
| `export/` | 5279 | 280 MB | `pows/*.pdo` (322), `pows/{tset,qtset,materials}.dat`, `terrain/<m>/terrain.ter` (25), `dobjsample.dat`, `tsource/tcache/*.ppm`, `sse/<m>/*.sse` (135) |
| `common/`, `game/`, `hud/`, `interface/`, `fonts/`, `sprites/` | 443 / 13 / 91 / 242 / 8 / 384 | 82 MB | `.b2d` (14 gesamt), `.ppm` (5558 gesamt), `.txf` (375) |
| `sound/` | 1051 | 159 MB | `.wav` (1050), `sounddef.txt` |
| `fmv/` | 3 | 31 MB | `.avi` |
| Wurzel | | | `formations.txt` (13300 B, 423 Zeilen), Exe, DLLs |

Endungen über alles: 5558 `.ppm`, 1050 `.wav`, 388 `.txt`, 375 `.txf`, 322 `.pdo`, 135 `.sse`, 28 `.dat`, 26 `.eng`, 25 `.ter`, 25 `.ger`, 14 `.b2d`, 3 `.avi`, 2 `.plt`. Es gibt keine Archivdateien: Jede Ressource ist eine eigene Datei. Mit "Paket" sind hier die Containerformate POW und PDO gemeint (Abschnitt 2.9).

### 2.2 Pfade, wie das Original sie verwendet

Belegt aus den Strings der Exe (Adressen der Nvidia-Exe):

| Adresse | Pfad im Code | Name auf der Platte |
|---|---|---|
| `0x560358` | `Locale/LocaleData.%s` | `locale/localedata.eng` |
| `0x56b4b0` | `units/st_db_attr.txt` | gleich |
| `0x56b4c8` | `units/ST_WeaponMods.txt` | `units/st_weaponmods.txt` |
| `0x56dc9c` | `units/st_promote.txt` | gleich |
| `0x58af0c` | `missions/%s/missiontext.%s` | gleich |
| `0x58cb80` | `missions/%s/interface.txt` | gleich |
| `0x56a6dc`, `0x569098`, `0x564640` | `missions/%s/placement.txt`, `.../bstarnetwork.txt`, `missions/%s/bh_%s.txt` | gleich |
| `0x58b760` ... `0x58b698` | `platoons/sg0.plt` ... `platoons/sg10.plt` (Tabelle `0x58b66c`, 11 Zeiger) | |
| `0x58b8ec`, `0x58cab0` | `platoons/inplay.plt`, `platoons/training.plt` | gleich |
| `0x5608f0` | `Fonts/Fonts_%s.b2d` | `fonts/Fonts_eng.b2d` |
| `0x58caf4`, `0x56665c`, `0x5851e4` | `Interface/Interface.b2d`, `common/common.b2d`, `Game/Game.b2d` | `interface/...`, `game/game.b2d` |
| `0x585480`, `0x58545c` | `Export/Terrain/%s/terrain.ter`, `.../dobjsample.dat` | `export/terrain/...` |
| `0x5603bc` u.a. | `tset.dat`, `qtset.dat`, `materials.dat` (WinMain setzt `EXPORT/Pows/...`, `docs/start-und-schleife.md`) | `export/pows/...` |
| `0x58cf10` | `FMV/Starship Troopers.avi` | `fmv/starship troopers.avi` |
| `0x586038` | `sound/sounddef.txt` | gleich |
| `0x56b880` | `formations.txt` | gleich |
| viele | `Export/Pows/<name>.pow` | nur `export/pows/<name>.pdo` (Endung wird ersetzt, 2.9) |

Pfade in Datendateien sind noch uneinheitlicher, z.B. `F .\MISSIONS\C1M7\Zim_Data.txt` in `missions/c1m7/placement.txt` (Datei heißt `zim_data.txt`) und `F=".\Textures\ingame1.ppm"` bzw. `"..\INTERFACE\textures\multiplay5.ppm"` in `game/game.b2d` (relativ zum Ordner der `.b2d`; `b2d_ini_load_404e50` setzt dafür vorübergehend das Arbeitsverzeichnis um). **Folge für den Neubau** (belegt): Großschreibung beliebig, `\` und `/` gemischt, `.\` und `..\` relativ zu einer Basis. `files::normalize` deckt das ab, wenn der Aufrufer die Basis voranstellt.

### 2.3 INI-Dateien (Semantik von `GetPrivateProfileStringA`)

Gelesen über die Windows-API: `localedata.*`, `missiontext.*`, `interface.txt` (alle über `ini_read_section` `0x403820`), Spielstände `.plt` (`fn_4af440`, `ini_uuid_check_4af3b0`), `.b2d` (`b2d_ini_load_404e50`, Importzeiger `0x55c08c`), `sound/sounddef.txt` (`sound_init_4f3ab0`).

`ini_read_section(pfad, abschnitt, rückruf, ctx, user, max)` `0x403820` (`src/re/game/ini.cpp`):

1. Für `n = 0, 1, 2, ...`: Schlüssel `line<n>` (`snprintf("line%d")`), Wert per `GetPrivateProfileStringA(abschnitt, schlüssel, "", wert, 1000, pfad)`.
2. Liefert die API 0 Zeichen und ist `max != -1`, zählt ein Zähler leerer Werte hoch; bei mehr als 10 endet das Lesen.
3. Sonst (und auch bei leerem Wert) `rückruf(wert, ctx, user)`; liefert der Rückruf 0, endet das Lesen.

Zustand in Globals (`0x5b1b2c` max, `0x5b1bac` leere Werte, `0x5b1ba8` Zeile), nicht wiedereintrittsfest. Werte sind auf 999 Zeichen begrenzt (Puffer 1000).

Verhalten von `GetPrivateProfileStringA`, auf das sich die Dateien verlassen (Windows-Verhalten laut API-Dokumentation, **im Neubau per Differenztest gegen die API zu prüfen**, siehe 5.):

- Abschnitts- und Schlüsselnamen ohne Groß-/Kleinschreibung (`[objectives]` in `missiontext.eng`, gesucht wird `Objectives` `0x58aedc`; belegt durch funktionierende Briefings).
- Leerraum um Schlüssel und Wert fällt weg; ein Wert in passenden Anführungszeichen verliert sie (`Name="NoName"` ergibt `NoName`).
- Erster Treffer gilt; Zeilen ohne `=` und Kommentarzeilen mit `;` (Kopf der `.b2d` und von `sounddef.txt`) werden übergangen.
- Fehlt der Schlüssel, kommt der Standardwert (überall `""`, `0x5b188c`).
- Binärer Rest nach der letzten Zeile stört nicht (Spielstand: 4 Byte Prüfsumme hinter `[END]\r\n`).

### 2.4 Locale `locale/localedata.<ext>`

| Eigenschaft | Wert | Beleg |
|---|---|---|
| Sprachen | Tabelle `g_locale_table` `0x5ac3d0`, 4 Einträge zu 16 Byte: `ext`, `name`, `line_count`, `lines`; Reihenfolge `eng`, `ger`, `spa`, `fre` | `docs/locale.md`, Bytes bei `0x5ac3d0` |
| Zeilenzahl | `line_count` = 1104 (`0x450`) für alle vier | Bytes bei `0x5ac3d8` usw. |
| Abschnitt | `[LocaleStrings]` (`0x560310`), Schlüssel `line0` ... | Datei, `locale_load` `0x4017e0` |
| Kodierung | Bytes Windows-1252, z.B. `0x92` (rechtes Hochkomma) in `line642` von `localedata.eng` | Datei |
| Zeilenende | `\r\n` | Datei |
| Inhalt der englischen Fassung | 1002 Schlüssel `line0` bis `line1001`, letzte Zeile 1003 der Datei; `localedata.ger/.fre/.spa` sind leere Rümpfe (9929 B, alle Werte leer) | Datei |
| Platzhalter | `%s` (3x), `%d` (2x) in `localedata.eng`; Formatierung durch den Aufrufer, z.B. Text `0x42e` mit `obj+0x50`, `obj+0x90`, Zahl in `platoon_files_list_5264f0` | Datei, Code |

Fehlende Zeilen ab 1002 (bis 1103 abgefragt): Text-Fix des Nachbaus, Zeilen aus den Literalen der Exes 1.0/1.1, erzeugt von `tools/gen_locale_extra.py` als `stta-re-locale.txt` (Format `lineN=Text`, 74 Zeilen in der Testinstallation) im Spielordner (`docs/locale.md`, `src/re/game/locale.cpp`).

### 2.5 Missionstexte `missions/<m>/missiontext.<ext>`

INI, Abschnitte (Datei klein geschrieben, Suche ohne Groß-/Kleinschreibung): `Objectives` `0x58aedc`, `Briefing` `0x58aed0`, `DeBriefing` `0x58aec4`, `Story` `0x58aebc`, `Time` `0x58aeb4`; Schlüssel `line0` ... Beispiel `missions/c1m7/missiontext.eng`: Abschnitte in den Zeilen 1, 5, 22, 33, 42, 38 Werte insgesamt. Texte enthalten Farbcodes `^0`, `^1` (Deutung: Schrift-Subsystem). Eine Zeile `.` steht für einen leeren Absatz (siehe 3.3). `missiontext.ger` gibt es für alle Missionen, Umlaute kommen darin nicht vor (keine Bytes über 0x7f, geprüft c1m7).

### 2.6 Einheitentabellen `units/`

#### `st_db_attr.txt` (Lader `fn_4b0980`, Aufruf aus `global_5b7b3c_reload_4aed70`)

Text, Modus `"rb"` (`0x560a74`), 215 Zeilen: eine Kopfzeile `// Type,Operator,RANK,...` und 214 Datenzeilen mit Kennung 0 bis 213. Je Zeile 29 bis 31 Felder (169 Zeilen mit 29, 40 mit 30, 5 mit 31).

Leseregeln (belegt, `fn_4b0980`):

1. Zeile zeichenweise per `fgetc` (`0x54e4e8`) bis `\n` oder Dateiende in einen Puffer (2048 Byte auf dem Stapel, ohne Grenzprüfung).
2. Kennung per `sscanf(" %d")` (`0x56b4ac`). Enthält die Zeile irgendwo `//` (`strstr`, `0x563db0`), wird sie übersprungen.
3. Leere Zeile: Ende. Sonst `sscanf` mit dem Format `0x56b428` (37 Umwandlungen); weniger als 29 (`0x1d`) Treffer: Ende.
4. Ist die Kennung neu (ungleich der vorigen, Start -1): Zeile `kennung` der Tabelle belegen: `+0` Kennung, `+4`, `+8` = 0, Listenköpfe `+0x84`, `+0x8c` leer, `+0x94` = Feld 29. Dann 30 Dwords nach `+0xc`. Gleiche Kennung wie die Vorzeile: nur die 30 Dwords überschreiben.
5. Tabelle: 214 Zeilen zu `0x9c` Byte (`0x8268` Byte, genullt, Pool `0x869f38`). Keine Bereichsprüfung der Kennung.

Format `0x56b428`: `" %d    %d %d %d %d %d %d %f %d         %f %f %f %f %f %f %f %f %f     %f %f %f %f %f %f %f %f %f %f   %d   %d %d %d %d %d %d %d %d"`.

Spalten laut Kopfzeile der Datei und Zuordnung zur Tabellenzeile. Die Zuordnung ist aus der Push-Reihenfolge vor dem `sscanf` abgeleitet (Stapelziele relativ zum Rahmen, kopiert wird der Bereich `[esp+0x3c, esp+0xb4)` nach `+0xc`): **belegt aus dem Maschinencode, im Spiel noch nicht gegengeprüft**.

| Nr | Spalte | Typ | Zeile | Bemerkung |
|---|---|---|---|---|
| 1 | Type | int | `+0x00` | Kennung, zugleich Zeilenindex |
| - | | | `+0x0c`, `+0x10` | aus Stapelplätzen ohne `sscanf`-Ziel (vermutet: undefiniert bzw. Rest der Vorzeile) |
| 2 | Operator | int | `+0x14` | |
| 3 | RANK | int | `+0x18` | |
| 4 | Grade Needed | int | `+0x1c` | |
| - | | | `+0x20` | immer -1 (`mov [esp+0x50], -1` nach dem `sscanf`) |
| 5 | Experience Value | int | `+0x24` | |
| 6 | NumClips | int | `+0x28` | |
| 7 | NumHarnessClips | int | `+0x2c` | |
| 8 | ContextSensitiveValue | float | `+0x30` | |
| 9 | Class | int | `+0x34` | |
| 10 bis 18 | ACC, MOR, ARM, HP, RANGE, PSI, SPD, STR, AMMO | float | `+0x38` bis `+0x58` | |
| 19 bis 28 | MASS, FORCE, SIZE, RU, NHR, NHL, INT, GNT, ABILITY, ARRIVAL | float | `+0x5c` bis `+0x80` | |
| 29 | Relationships (Bitmaske) | `%d` | `+0x94` | Werte bis 4268295682 (über `INT_MAX`), siehe unten |
| 30 bis 37 | Relationships 1 bis 8 | int | nicht gespeichert | Ziele `esp+0x1c` bis `esp+0x38` liegen außerhalb des kopierten Bereichs |

Zahlen über `INT_MAX` mit `%d`: Die MSVC-CRT prüft beim Einlesen keinen Überlauf (vermutet, nicht am laufenden Original geprüft); das Bitmuster bleibt dann erhalten. Der Neubau liest Spalte 29 als `uint32`.

Zweiter Lader `unit_db_attr_load_495990` (879 Byte, öffnet dieselbe Datei, `0x56b4b0` mit Modus `"rb"`), ohne bekannten Aufrufer: vermutlich Editor- oder Altcode.

#### `st_weaponmods.txt` (Lader `weapon_mods_load_495d00`, ohne bekannten Aufrufer in Ghidra)

Leerraum-getrennte Zahlen, Modus `"r"` (`0x560a78`). Nach jedem Wert überspringt `file_skip_whitespace_495e00` Zeichen 10, 9, 32, 13.

| Teil | Anzahl | Format | Ziel |
|---|---|---|---|
| 1 | 48 Zeilen zu 51 Werten | `%f` (`0x569208`) | `0x5cb020`, Zeilenlänge `0xcc` |
| 2 | 214 | `%d` (`0x5610d4`) | `0x5cd9c0` |
| 3 | 214 | `%d` | `0x5cd660` |

Datei: 48 Zeilen mit 51 Feldern, 428 Zeilen mit einem Wert, 3 leere Zeilen (geprüft). Rückgabe 0 bei fehlender Datei oder fehlendem Wert, Bedeutung der Achsen offen (vermutet: Waffenart x Zielart).

#### `st_promote.txt` (Lader `promote_table_load` `0x4aff40`)

8 Zeilen zu 7 Zahlen, `fscanf("%f %f %f %f %f %f %f")`, Ziel Tabelle 9 x 7 float `0x5b7a00`, Zeile 0 bleibt 0. Fehlt die Datei, stürzt das Original ab (`fscanf` auf `NULL`, im Nachbau als ABWEICHUNG abgefangen). Bedeutung der Spalten offen (vermutet: Werte je Rang).

### 2.7 Spielstand `platoons/*.plt`

Schreiber `fn_4afa00` (Modus `"wt"` `0x56dc60`, also `\r\n`), Leser `fn_4af440`, Prüfung `ini_uuid_check_4af3b0`, Prüfsumme `file_append_checksum` `0x403470` / `file_verify_checksum` `0x403550`.

Aufbau (Formatstrings des Schreibers, Adressen):

| Zeile | Format | Adresse | Feld im Zug | Leser |
|---|---|---|---|---|
| `[Info]` | | `0x56dbd0` | | |
| `l0=` ... `l3=` | Kommentarkopf, `l2="// Auto-Generated on %s"` mit `ctime()` | `0x56db6c` ... `0x56dac0` | | ungelesen |
| `Name="%s"` | Spielstandname | `0x56dab4` | `+0x10` (64 Byte) | `[Info] Name`, Vorgabe `UnNamed` (`0x56d7c4`) |
| `[GUID]` / `guid=%s` | Formatkennung, `UuidToString` ohne Klammern, klein | `0x56daac`, `0x56daa0` | Konstante `0x55c830` | muss gleich sein |
| `[Platoon]` | | `0x56da94` | | |
| `LtName="%s"` | Name des Leutnants | `0x56da84` | `+0x50` (64) | Pflicht |
| `PlatoonName="%s"` | Zugname | `0x56da70` | `+0x90` (64) | Pflicht |
| `Profile=%d` | | `0x56da64` | `+0xd4` | `GetPrivateProfileIntA`, Vorgabe -1 = Fehler |
| `Insignia=%d` | | `0x56da54` | `+0xd0` | wie oben |
| `CurrentLevel="%s"` | Missionsname, z.B. `C1M1A` | `0x56da40` | `+0xd8` (bis `+0x158`) | Pflicht |
| `UP=%d` | Upgrade-Punkte (Logzeile `0x56d70c`) | `0x56da38` | `+0x158` | -1 = Fehler |
| `Unit%d=` | leerer Platz | `0x56d968` | Plätze `+0x164`, 57 Zeiger | |
| `Unit%d="%s" %d %f x7 %d x5 %s x7 %d x8` | Einheit | `0x56d974` | siehe unten | `sscanf` `0x56d6a8`, genau 29 Felder |
| `[UPGRADES]` | | `0x56d95c` | | |
| `unit%d=%s` | Typname jedes freigeschalteten Typs, fortlaufend ab 0 | `0x56d950` | `+0x248` (214 Flags) | bis zum ersten fehlenden Schlüssel, höchstens 214 |
| `[END]` | | `0x56d948` | | |
| 4 Byte | Prüfsumme, int32 little endian | | | |

GUID `0x55c830`: Bytes `be 92 d1 b7 ee d3 26 41 a5 f1 5e 00 45 ff 98 97`, als Text `b7d192be-d3ee-4126-a5f1-5e0045ff9897` (so in beiden Spielständen der Installation).

Einheitenzeile (Schreiber `fn_4afa00`, Einheit `u`):

| Feld | Typ | Quelle im Schreiber | Bedeutung |
|---|---|---|---|
| 1 | `"%s"` | `u+0` | Name (Leser: `"%[^"]"`) |
| 2 | `%d` | `u+0x44` | Flags, beim Schreiben auf `& 0x21a` maskiert |
| 3 bis 9 | `%f` | `u+0x5c` bis `u+0x74` | 7 Werte (vermutet: Eigenschaften wie ACC, MOR usw.) |
| 10 bis 14 | `%d` | `u+0x54`, `u+0x78`, `u+0x7c`, `u+0x80`, `u+0x84` | offen |
| 15 bis 17 | `%s` | Typnamen `u+0x48`, `u+0x4c`, `u+0x50` | "nonsuit", "suit", "specialist" (Meldung `0x56d644`); `NULL` (`0x56da1c`) für -1 |
| 18 bis 21 | `%s` | Typnamen `u+0x88` bis `u+0x94` | vermutet: Ausrüstung (in den Spielständen steht hier die Waffe) |
| 22 bis 29 | `%d` | `u+0x98` bis `u+0xb4` | offen |

Regeln beim Schreiben (belegt): leerer Spielstandname wird `NoName` (`0x56d474`), leerer Leutnant `LtName`, leerer Zug `PlatName` (`0x56d460`), jeweils mit Meldung "ARGH! ..." (`0x56dc14`, `0x56dbf4`, `0x56dbd8`). Leerer Platz, Flag 4 in `u+0x44` oder leerer Name ergibt `Unit%d=`. Bei den Plätzen 54 bis 56 wird ein fehlender Grundtyp (`u+0x48 == -1`) vor dem Schreiben aus `table_592488_field4_of_84_4aeab0(u) + 0x74` ergänzt.

Prüfsumme: Summe aller Bytes der Datei als vorzeichenlose Bytes in einem `int32` (`checksum_bytes` `0x403450`), nach dem Schließen mit `"ab"` angehängt; vorher `_chmod(pfad, 0x180)`. Geprüft am 30.11.2026 mit eigenem Skript: `inplay.plt` 4727 B, Summe 295877, `training.plt` 1185 B, Summe 75129, beide stimmen mit dem gespeicherten Wert. Beide Dateien haben 75 Zeilenenden `\r\n`; die Zeile `l2` enthält das `\n` aus `ctime()`, die Datei hat darum eine Zeile, die nur aus `"` besteht.

### 2.8 Missions-Auswahl `missions/<m>/interface.txt` (Lader `mission_interface_file_read_52b5d0`)

INI mit fünf Abschnitten, jeweils `line<n>`:

| Abschnitt | Adresse | Zeile | Rückruf | Wirkung auf Eintrag `p + typ * 0x1c` |
|---|---|---|---|---|
| `bugs` | `0x58cb58` | Typname | `briefing_set_0_52b6d0` | Flag bei `+0` |
| `tech` | `0x58cb50` | `"%s %d"` (`0x58cc24`): Typ, Zahl | `briefing_unit_line_52b720` | `+4` = 1, `+8` = Zahl |
| `mandatory` | `0x58cb44` | `"%s %d"` | `briefing_read_mandatory_52b7a0` | `+0xc` = 1, `+0x10` = Zahl; weiblicher Typ (Flag 2 in `+0x94` der Typtabelle) gibt Meldung `0x58cc74` |
| `excluded` | `0x58cb38` | Typname | `briefing_set_14_52b850` | Flag bei `+0x14` |
| `visitors` | `0x58cb2c` | Typname | `briefing_set_18_52b8a0` | Flag bei `+0x18` |

Gelesen mit `max = -1`; jeder Rückruf liefert 0 bei leerer Zeile, der Abschnitt endet also an der ersten fehlenden Zeile. Unbekannter Typname: `bt_fatal` und Ende des Abschnitts. Vorher werden die 214 Einträge zu `0x1c` Byte an `+0`, `+4`, `+0xc`, `+0x14` genullt.

### 2.9 Binärcontainer ("Pakete")

#### POW-Container (`pow_open_record_54cb50`, genutzt von `terrain_load_4efc80` für `terrain.ter`)

Alle Werte little endian. Geprüft am Kopf von `export/terrain/c1m1a/terrain.ter` (205056 B).

Dateikopf, 0x130 Byte (`pow_read_header_54c8b0`):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x000` | char[256] | Name, z.B. `terrain.ter` | Datei |
| `0x100` | u32 | Länge der Daten nach dem Kopf (`0x31fd0` = 205056 - 0x130) | Datei |
| `0x104` | u32 | Anzahl Blöcke (70) | Schleife in `0x54cb50` |
| `0x108` | u32 | vermutet: Anzahl Einträge über alle Blöcke (175) | Datei |
| `0x10c` ... `0x127` | | gelesen, nicht übernommen (in der Datei Zeigerreste) | `0x54c8b0` |
| `0x128` | u32 | Kopflänge `0x130` | Datei, `alloc_named_record_54c820` setzt denselben Wert |
| `0x12c` | u32 | im Speicher Heap-Zeiger | |

Blockkopf, 0x20 Byte (`pow_read_chunk_header_54c960`):

| Offset | Typ | Bedeutung |
|---|---|---|
| `0x00`, `0x04` | u32 | im Speicher Verkettung (in der Datei Zeigerreste) |
| `0x08` | char[4] | Kennung, z.B. `TERR` |
| `0x0c` | u32 | Länge des Blocks (vermutet, `0xa318` in c1m1a) |
| `0x10` | u32 | Anzahl Einträge im Block |
| `0x14` | u32 | vermutet: Dateiposition |
| `0x18`, `0x1c` | | im Speicher: Eintragsliste, nächster Block gleicher Kennung |

Eintragskopf, 0x18 Byte (`pow_read_sub_entry_54ca60`), danach direkt die Daten:

| Offset | Typ | Bedeutung |
|---|---|---|
| `0x04` | char[4] | Kennung, z.B. `TERI` |
| `0x08` | u32 | Datenlänge (zum Überspringen, `pow_skip_chunk_data_54cb20`) |
| `0x0c` | u32 | Dateiposition der Daten (`pow_chunk_load_data_54ccd0` springt dorthin; `0x168` = Kopf + Blockkopf + Eintragskopf) |
| `0x00`, `0x10`, `0x14` | | im Speicher: Verkettung, Datenpuffer |

Ablauf: Kopf lesen, dann je Block den Blockkopf und je Eintrag Eintragskopf lesen und die Daten überspringen. Daten werden erst bei Bedarf geladen (`0x54ccd0`, einmal je Eintrag). Blöcke gleicher Kennung sind verkettet (Suche `chain_114_find_by_key_54cc00`).

#### Dateien mit Längenwort (`file_load_sized_534780`, `file_load_sized_strict_5346f0`)

`u32 gesamtlänge` (inklusive dieser 4 Byte), danach `gesamtlänge - 4` Byte Nutzdaten. `tset.dat`: Wort `0x14410` = 82960 = Dateigröße (geprüft). Geladen in `loaded_block_5bc1cc_set_534020` / `..._534060` / `..._5340a0` (WinMain setzt `tset.dat`, `qtset.dat`, `materials.dat`).

#### PDO (`spw_object_file_load_5344a0`, "SPW_PACKDOBJ_LoadObjectFile")

Aufrufer übergeben `Export/Pows/<name>.pow`; der Lader zerlegt den Pfad (`_splitpath`), sucht zuerst einen schon geladenen Typ gleichen Namens (`spw_find_type_by_name_5456e0`) und öffnet sonst denselben Pfad mit Endung `pdo` (`0x5aca0c`). Rahmen: `u32 länge` (inklusive), danach ein Speicherabbild, in dem Zeiger als Versatz zum Blockanfang stehen; `spw_type_build_5340e0` verschiebt sie um die Ladeadresse. Kopf ab `+4`: Name (`brain` in `export/pows/brain.pdo`), Zahlen ab `+0x18`, Gruppen ab `+0x44` zu `0x24` Byte. Höchstens 700 Typen (`g_spw_types`, Suche von 699 abwärts). Deutung des Inhalts gehört der Welt (Modelle, Animationen). Fehltext `0x5ac9d4`.

### 2.10 Ganze Textdateien mit Zwischenspeicher

`find_or_load_by_name_487470(name)`: Eintrag 0x118 Byte in der Liste `0x5b2450`, Suche nach dem Namen per `strncmp(…, 0x104)` (Groß-/Kleinschreibung zählt), sonst Datei ganz lesen (`file_read_all_4872d0`, `CreateFileA` mit `FILE_SHARE_READ`), Länge `+0x110`, Daten `+0x114`, Name `+0xc`. Nutzer: Bug-Löcher `missions/<m>/bh_<name>.txt` (`send_300_mission_text_43cf10`, Nachricht `0x12c` an das Ziel), Einheitendateien aus `F`-Zeilen der `placement.txt` (vermutet über `0x487560`). Freigabe `free_lists_4873d0`. Inhalte (`id = 1`, `bug_type = warrior 100`, `SetDormant= TRUE`, `AddWeapon= "..."`) deutet der jeweilige Empfänger; die Schlüssel stehen als Strings in der Exe (`0x563d94` `bug_type`, `0x56afc0` `SetDormant`, `0x56b050` `AddWeapon`).

### 2.11 Konfiguration

#### Registry (Original)

| Schlüssel unter `HKLM\software` | Wert | Typ | Lesen / Schreiben | Beleg |
|---|---|---|---|---|
| `BTS\Stuff` | `Options` | REG_BINARY, 0x3c Byte | `registry_read_struct` `0x5317f0` / `registry_set_binary_bts_531740` (über `options_registry_save_402f70`) | `src/re/game/options.cpp`, `text_53.cpp` |
| `BTS\Locale` | `CurrentLocale` | REG_SZ (`eng`, `ger`, `fre`, `spa`) | `locale_registry_read_4019a0` | `text_40.cpp`, Strings `0x560380`, `0x560370` |
| `BTS\InstallOptions` | `CDSound`, `CDMusic`, `CDVideo`, `CDTexture` | REG_DWORD | `install_option_read` `0x401030` | `docs/start-und-schleife.md` |
| `BTS\SPPD\v1.00.000\Display\General` | `Driver` | REG_SZ (GUID) | `registry_driver_guid_read_5318b0` | `text_53.cpp`, Strings `0x5ac450`, `0x5ac474`, `0x5ac46c` |
| `BTS\SPPD\v1.00.000\Display\<Treiber-GUID>\Preferences` | `Full Screen`, `Width`, `Height`, `BPP`, `TBPP`, `Z Depth`, `Palette`, `AutoMipMap` (DWORD), `DirectDraw`, `D3D Driver` (GUID-Text) | | D3D.dll, `src/d3d/game/d3d_04.cpp` (Strings `0x10027c5c` ...) | |

Alle Schlüssel werden mit `RegCreateKeyExA` und Zugriff `0x2001f` (Lesen und Schreiben) geöffnet, also angelegt, falls sie fehlen. Unter Windows ab Vista landen die Werte eines Spielers ohne Adminrechte im VirtualStore (`HKCU\Software\Classes\VirtualStore\MACHINE\SOFTWARE\[WOW6432Node\]BTS\...`, so liest sie auch `bts_read` in `src/setup/setup.c`). Der Starter des Nachbaus speichert eigene Werte unter `HKCU\Software\re-stta` (`NoMovies`, `docs/installer.md`).

#### Optionsstruktur (0x3c Byte, Global `0x5b18b0`, `options_get` `0x402fd0`)

| Offset | Typ | Standard (`options_defaults` `0x402f10`) | Bedeutung | Beleg |
|---|---|---|---|---|
| `0x00` | GUID | `{EAA64F58-035E-4EFA-824B-908DA8B8D911}` (Bytes `0x55c2f8`) | Kennung; passt sie nicht, gelten die Standardwerte | `options_read` `0x402f90`, `uuid_equal` `0x403a00` |
| `0x10` | int | 2 | offen | |
| `0x14` | int | 1 | offen | |
| `0x18` | int | 2 | Ton-Entfernungsstufe: 0, 1, 2 ergibt Faktor 0.3, 0.6, 1.0 | `text_4f.cpp` (Nachricht 8, `0x3e99999a` usw.) |
| `0x1c` | int | 2 | `!= 0` setzt Global `0x56078c` (Bedeutung offen) | `options_apply_56078c_403040` |
| `0x20` | int | 1 | Tonqualität: 0 = 22000 Hz / Mixer 4, 2 = 48000 / 8, sonst 44100 / 8 | `sound_init_4f3ab0` |
| `0x24` | int | 1 | 0 = nur Software-Ton (`0x5baf30`) | `options_apply` `0x402fe0` |
| `0x28` | float | 1.0 | nach `0x5b92ac` (offen) | `sound_init_4f3ab0` |
| `0x2c`, `0x30`, `0x34` | float | 1.0, 0.3, 0.8 | drei Lautstärken (vermutet: Effekte, Musik, Sprache), im Optionsmenü als `0x2c + 4 * i` angezeigt | `options_sound_draw_52bf70`, `docs/frame.md` |
| `0x38` | | unberührt | offen | |

Ablauf: `options_read` liest den Registry-Wert; fehlt er oder passt die Kennung nicht, Standardwerte und sofort zurückschreiben (`0x402f70`). Das Optionsmenü kopiert seine Arbeitskopie zurück, schreibt sie in die Registry und wendet sie an (`options_apply_reinit_5286b0`).

#### Kommandozeile (`game_winmain` `0x401b10`, `docs/start-und-schleife.md`)

Prüfung per `strstr` auf der ganzen Kommandozeile, ohne Wortgrenzen: `sound %d`, `sounddevice %d`, `soundsoftwareonly`, `soundsetlatency %d`, `nonexclusive`, `nomovies`, `debuglog`, `cbugeye`. Achtung (belegt): `strstr("sound")` trifft auch `sounddevice` usw.

## 3. Verhalten des Originals

### 3.1 Wurzeln, Arbeitsverzeichnis, CD

- Wurzel ist das Arbeitsverzeichnis beim Start (`engine_init` `0x533910` -> `set_working_directory(getcwd())`). Einige Lader bilden absolute Pfade daraus (`working_dir_copy_533c60`: Arbeitsverzeichnis + `_fullpath`), z.B. der Spielstandleser.
- `set_working_directory` `0x533b60` nimmt den letzten Pfadteil nur ohne Punkt als Ordner (Originalfehler mit Ordnern wie `STTA v1.1`, im Nachbau behoben, `docs/start-und-schleife.md`).
- CD: `cd_check` `0x4012b0` sucht ein CD-Laufwerk mit Volume-Label `Troopers`. Sind Install-Optionen gesetzt, bekommen Ton (`sound_set_cd_path` `0x4f4130`), Musik (`0x4f4150`), Video (`0x52d0b0`) und Texturen (`install_option_cdtexture` `0x4010f0`, `SPPD_SetL4Path` des Treibers) die CD-Wurzel als Präfix. Ohne Install-Option kommt alles aus dem Spielordner. Der Nachbau startet seit #3247 ohne CD.

### 3.2 Locale

1. `game_init` `0x401e70`: zuerst `0x401700` (Sprache 0 = `eng`, Tastatur mit Flag 0), dann `0x401a70`: `locale_registry_read_4019a0` liest `CurrentLocale`, `locale_find_by_ext` `0x401960` (Vergleich per `_strcmpi`, ohne Treffer 0), `locale_set_language`.
2. `locale_set_language(i)` `0x401760`: Index setzen, Log ("Keyboard mapping also changed", ohne Zeilenumbruch), `locale_load`; scheitert es, `bt_fatal("[LOCALE]: Can't open locale file!!")` und -1, sonst der vorige Index.
3. `locale_load` `0x4017e0`: Datei mit `fopen("rt")` nur auf Vorhandensein prüfen, Puffer `line_count * 4` genullt, `ini_read_section(..., "LocaleStrings", locale_store_line, ..., -1)`; `locale_store_line` `0x4018a0` kopiert jeden Wert (auch leere) und stoppt bei `line_count`. Ergebnis: genau 1104 Zeilen, fehlende sind `""`. Log meldet die Soll-, nicht die gelesene Zahl.
4. Zugriff: `locale_get_string(n)` `0x401730` ohne Bereichsprüfung (212 Referenzen), `locale_get_string_offset(a, b)` = Zeile `a + 1 + b` `0x401740`. `locale_split_colon_51e040`: Text bis zum ersten `:` als Name, danach Beschreibung; fehlt `:` bei nichtleerem Text, Meldung `0x58ae7c`.
5. Sprachwechsel lädt auch die Schriften neu (`fonts_load_402dc0`: `Fonts/Fonts_<ext>.b2d`, Rahmen `FrontEnd`, `text blocks`, `BigItalicFont`, `Verdana20PT`).

### 3.3 Missionstexte

`mission_text_load_51e130(mission)`: Pfad `missions/<m>/missiontext.<ext der aktiven Sprache>`, Log `0x58aee8`, Block mit 5 Zeigern. Je Abschnitt: Puffer 10000 Byte leeren, `ini_read_section(..., max = 10)` mit Rückruf `path_append_nonempty_4038f0`: leerer Wert beendet den Abschnitt, sonst wird `"\n"` angehängt und danach der Wert, außer er ist genau `.` (dann nur `"\n"`). Zum Schluss noch ein `"\n"`, Kopie auf den Heap. Folge: Text beginnt mit `\n`, endet mit `\n`, kein Längenschutz beim Anhängen (Original überläuft bei mehr als 10000 Byte, vermutet nie erreicht).

### 3.4 Einheitentabellen

`global_5b7b3c_reload_4aed70` (Aufrufer `fn_4025f0`, vermutet beim Spielstart): alte Tabelle freigeben, `promote_table_load`, `fn_4b0980` (Ergebnis nach `0x5b7b3c`), `unit_type_icons_load_4b08e0`; jeder Fehler ergibt 0. `weapon_mods_load_495d00` hat keinen bekannten Aufrufer (Ghidra); vermutet wird sie über einen Zeiger aufgerufen, nicht belegt.

### 3.5 Spielstände

- Laufender Zug: Pfad im Global `0x5bb1a8` (`global_5bb1a8_set` `0x52b910`): `platoons/inplay.plt` in der Kampagne (`text_w24_11.cpp`), `platoons/training.plt` im Training (`text_w24_12.cpp`).
- Missionsende: `replace_field18_by_field304_51fce0` räumt den Zug auf (`slots_swap_best_count6_all_4b0850`, `copy_next_name_d8_4b1700`, `slots164_free_unrevalidated_4b1600`) und schreibt ihn mit `fn_4afa00` in den laufenden Pfad.
- Spielplätze: `platoon_files_list_5264f0` geht bei jedem Anzeigen der Liste alle 11 Dateien `sg0` bis `sg10` durch: `file_exists`, `ini_uuid_check_4af3b0`, dann ganzer Lesevorgang `fn_4af440`, um Name (`+0x10`), Leutnant, Zug und Missionswert zu zeigen; ungültige Plätze erscheinen leer bzw. mit Text `0x42c`/`0x42d`. Laden und Speichern eines Platzes kopiert über `fn_4af440`/`fn_4afa00` (`text_w24_11.cpp`).
- Lesen `fn_4af440(name)`, Reihenfolge der Prüfungen (belegt, Meldungen):
  1. `ini_uuid_check_4af3b0`: Prüfsumme (`0x56d890` "The platoon checksum is invalid ..."), dann GUID vorhanden (`0x56d830`), dann GUID gleich `0x55c830` (`0x56d7cc` "old format"). Alle Meldungen über `bt_fatal`.
  2. `platoon_new_4aedc0`, dann `Name`, `LtName`, `PlatoonName`, `Profile`, `Insignia`, `CurrentLevel`, `UP`; ein fehlender Wert gibt den Zug frei und liefert 0 (ohne Meldung).
  3. `Unit0` bis `Unit56`: leerer Wert lässt den Platz frei; sonst `unit_new_4aef70` und `sscanf` mit 29 Feldern, sonst `0x56d55c` und Abbruch. Typnamen über `unit_type_index_by_name_49b890`; alle drei Grundtypen -1: `0x56d644`, nur der erste: `0x56d5e0` (Meldung, kein Abbruch). `+0x58` aus `table_56cca8_by_threshold_4ae580`.
  4. `[UPGRADES]`: `unit0`, `unit1`, ... bis zum ersten fehlenden, höchstens 214; unbekannter Typ: `0x56d50c` und Abbruch.
- Schreiben: siehe 2.7; danach `_chmod`, Prüfsumme anhängen, Log `0x56d910` mit der Summe.
- Zeitverhalten: Jeder `GetPrivateProfileStringA`-Aufruf liest die Datei neu (Windows-Verhalten). `b2d_ini_load_404e50` misst deshalb die INI-Zeit und loggt sie (`[B2D]`). Der Neubau parst jede Datei einmal.

### 3.6 Fehlerverhalten

`bt_fatal` `0x531f30` (Grundbibliothek) meldet und bricht je nach Aufrufer ab oder läuft weiter; die meisten Lader geben danach 0 zurück. Fehlende Dateien: Locale -> Abbruch, Einheitentabellen -> 0 (Spielstart scheitert vermutet), `st_promote.txt` -> Absturz, Missionstexte -> leere Texte (die API liefert `""`), `interface.txt` -> leere Auswahl.

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Schichten

```
platform/  (Win32 | POSIX)      list_dir, make_dir, exe_dir, Registry nur Windows
core/      files.h, text.h, binary.h      (vorhanden, Grundlage)
data/      ini.h, scan.h, pow.h, blob.h, text_cache.h        (neu, formatneutral)
game_data/ locale.h, mission_text.h, mission_interface.h, unit_tables.h, platoon_file.h   (neu, Spielformate)
config/    options.h, settings.h, command_line.h, legacy_registry.h   (neu)
```

Regeln:

- Jeder Parser arbeitet auf `std::string_view` bzw. `std::span<const uint8_t>` und kennt kein Dateisystem. Laden über `files::FileSystem` ist eine dünne Funktion daneben. So sind alle Parser ohne Spiel testbar und unabhängig baubar.
- Keine Adressen, keine Spiegelstrukturen des Speicherlayouts. Ergebnisse sind benannte Strukturen; wo ein Dateiformat feste Größen vorgibt (POW-Köpfe), liest `BinaryReader` feldweise.
- Typnamen (`ST_UNIT_TYPE_*`) bleiben in den Daten Text. Die Auflösung Name -> Index macht der Aufrufer mit dem Typregister des Einheiten-Subsystems (Schnittstelle `UnitTypeLookup` unten). Damit hängt dieses Subsystem nicht an der Spiellogik.
- Fehler: kein Abbruch im Parser. Rückgabe `std::optional` bzw. `Result` mit Fehlertext; die Originalmeldungen stehen als Kennung im Fehler, damit das Spiel sie wie das Original zeigen kann.
- Kein `std::filesystem` (unter XP mit dem v141_xp-Laufzeitumfeld nicht sicher, nicht verifiziert): Dateiwege nur über `core/files.h` und `platform/`.
- Zahlen schreiben und lesen ohne Gebietsschema (`%f` unter Linux/macOS mit deutschem Gebietsschema würde ein Komma schreiben): eigene Formatierung bzw. `parse_float` aus `core/text.h`.
- Zeilenende beim Schreiben von `.plt` immer `\r\n`, auch unter Linux und macOS, damit das Original die Datei lesen kann und die Prüfsumme gleich bleibt.

### 4.2 Schnittstellen (Skizzen, keine Implementierung)

`engine/data/ini.h`: INI mit der Semantik von `GetPrivateProfileStringA`.

```cpp
namespace restta::data {

// Einmal geparste INI-Datei. Abschnitte und Schlüssel ohne Groß-/Kleinschreibung, erster Treffer gilt,
// Wert getrimmt und ohne umschließende Anführungszeichen, Zeilen ohne '=' und mit ';' am Anfang zählen nicht.
class Ini {
public:
    static Ini parse(std::string_view text);  // toleriert Binärrest am Ende (Spielstand)

    bool has_section(std::string_view section) const;
    std::optional<std::string_view> get(std::string_view section, std::string_view key) const;
    // Wie GetPrivateProfileStringA: fehlender Schlüssel -> def; Ergebnis auf max_len - 1 Zeichen gekürzt.
    std::string get_string(std::string_view section, std::string_view key, std::string_view def = {},
                           size_t max_len = 1000) const;
    // Wie GetPrivateProfileIntA: führende Ziffern (mit Vorzeichen), sonst def.
    int32_t get_int(std::string_view section, std::string_view key, int32_t def) const;

    // line0, line1, ... wie ini_read_section 0x403820: fn(wert) bis fn false liefert. stop_after_empty > 0:
    // Ende nach so vielen fehlenden Schlüsseln (Original: mehr als 10 bei max != -1).
    void for_each_line(std::string_view section, const std::function<bool(std::string_view)>& fn,
                       int stop_after_empty = -1) const;
};

}  // namespace restta::data
```

`engine/data/scan.h`: Leseregeln der MSVC-CRT, wo die Formate davon abhängen.

```cpp
namespace restta::data {

// Zahl wie scanf %d der MSVC-CRT: Leerraum überspringen, Vorzeichen, Ziffern; Überlauf ohne Fehler, Bitmuster
// mod 2^32 (vermutet, Test gegen sscanf der CRT unter Windows).
bool scan_i32_wrap(std::string_view& in, uint32_t& out);
bool scan_float(std::string_view& in, float& out);           // wie %f, gerundet auf float
bool scan_quoted(std::string_view& in, std::string& out);    // wie "%[^"]" mit umschließenden Anführungszeichen
bool scan_word(std::string_view& in, std::string& out);      // wie %s

// Textmodus der CRT ("rt", "r"): \r\n -> \n. Ob 0x1A als Dateiende wirkt, ist für keine Spieldatei nötig (keine enthält es).
std::string text_mode(std::string_view raw);

}  // namespace restta::data
```

`engine/data/pow.h`, `engine/data/blob.h`:

```cpp
namespace restta::data {

struct PowEntry { std::array<char, 4> tag; uint32_t size; uint32_t offset; };
struct PowChunk { std::array<char, 4> tag; uint32_t size; uint32_t offset; std::vector<PowEntry> entries; };

class PowFile {
public:
    static std::optional<PowFile> parse(std::span<const uint8_t> file);  // Kopf 0x130, Blockköpfe 0x20, Einträge 0x18
    std::string_view name() const;
    const std::vector<PowChunk>& chunks() const;
    std::vector<const PowChunk*> find(std::string_view tag) const;      // alle Blöcke einer Kennung, in Dateireihenfolge
    std::span<const uint8_t> data(const PowEntry& e) const;             // Ausschnitt, Grenzen geprüft
};

// Datei mit Längenwort (u32 Gesamtlänge inklusive Wort): tset.dat, qtset.dat, materials.dat, .pdo.
std::optional<std::span<const uint8_t>> sized_payload(std::span<const uint8_t> file);

// ".pow"-Pfad des Codes -> ".pdo"-Datei (wie spw_object_file_load_5344a0).
std::string pdo_path_for(std::string_view pow_path);

}  // namespace restta::data
```

`engine/data/text_cache.h`:

```cpp
namespace restta::data {

// Ganze Dateien nach Spielpfad zwischenspeichern (wie find_or_load_by_name_487470). Schlüssel ist der normalisierte
// Pfad ohne Groß-/Kleinschreibung (Original: exakter Vergleich; Abweichung bewusst, weil Datendateien die Schreibweise mischen).
class TextCache {
public:
    explicit TextCache(const files::FileSystem& fs);
    const std::string* get(std::string_view game_path, std::string_view base_dir = {});  // nullptr, wenn sie fehlt
    void clear();  // Missionswechsel
};

}  // namespace restta::data
```

`engine/game_data/locale.h`:

```cpp
namespace restta::game_data {

enum class Language { English, German, Spanish, French };  // Reihenfolge wie g_locale_table 0x5ac3d0
std::string_view language_ext(Language l);                  // "eng", "ger", "spa", "fre"
std::optional<Language> language_from_ext(std::string_view ext);  // ohne Groß-/Kleinschreibung

class LocaleTable {
public:
    static constexpr int kLineCount = 1104;
    // Liest Locale/LocaleData.<ext>, Abschnitt LocaleStrings, genau kLineCount Zeilen (fehlende leer).
    static std::optional<LocaleTable> load(const files::FileSystem& fs, Language l);
    static LocaleTable parse(std::string_view ini_text);
    // Ergänzung leerer Zeilen ab 1002 aus der Text-Fix-Datei (Format lineN=Text), vorhandener Text hat Vorrang.
    void apply_overlay(std::string_view overlay_text, int first_line = 1002);

    std::string_view line(int n) const;               // außerhalb des Bereichs leer (Original: ohne Prüfung)
    std::string_view line(int base, int offset) const; // = line(base + 1 + offset), locale_get_string_offset
    // Name und Beschreibung am ersten ':' (locale_split_colon_51e040).
    std::pair<std::string_view, std::string_view> split_colon(int n) const;
};

struct MissionText {
    std::string objectives, briefing, debriefing, story, time;  // je mit führendem und abschließendem '\n'
};
std::optional<MissionText> load_mission_text(const files::FileSystem& fs, std::string_view mission, Language l);
MissionText parse_mission_text(std::string_view ini_text);

}  // namespace restta::game_data
```

`engine/game_data/unit_tables.h`:

```cpp
namespace restta::game_data {

struct UnitAttributes {          // eine Zeile aus units/st_db_attr.txt
    int32_t type = -1;
    int32_t operator_ = 0, rank = 0, grade_needed = 0, experience_value = 0, num_clips = 0, num_harness_clips = 0;
    float context_sensitive_value = 0;
    int32_t unit_class = 0;
    float acc = 0, mor = 0, arm = 0, hp = 0, range = 0, psi = 0, spd = 0, str = 0, ammo = 0;
    float mass = 0, force = 0, size = 0, ru = 0, nhr = 0, nhl = 0, intel = 0, gnt = 0, ability = 0, arrival = 0;
    uint32_t relationship_mask = 0;
    std::array<int32_t, 8> relationships{};   // gelesen, im Original nicht gespeichert
};

struct UnitTables {
    static constexpr int kTypeCount = 214;
    std::array<std::optional<UnitAttributes>, kTypeCount> attributes;
    std::array<std::array<float, 51>, 48> weapon_mods{};
    std::array<int32_t, kTypeCount> weapon_mod_a{}, weapon_mod_b{};   // Ziele 0x5cd9c0, 0x5cd660 im Original
    std::array<std::array<float, 7>, 9> promotion{};                  // Zeile 0 bleibt 0
};

std::optional<std::vector<UnitAttributes>> parse_unit_attributes(std::string_view text);
bool parse_weapon_mods(std::string_view text, UnitTables& out);
bool parse_promotion(std::string_view text, UnitTables& out);
std::optional<UnitTables> load_unit_tables(const files::FileSystem& fs);

}  // namespace restta::game_data
```

`engine/game_data/platoon_file.h`:

```cpp
namespace restta::game_data {

// Auflösung der Typnamen, bereitgestellt vom Einheiten-Subsystem (Tabelle 0x58e9f0 im Original).
struct UnitTypeLookup {
    virtual ~UnitTypeLookup() = default;
    virtual std::optional<int> index_of(std::string_view name) const = 0;  // ohne Groß-/Kleinschreibung
    virtual std::string_view name_of(int index) const = 0;
};

struct SavedUnit {
    std::string name;
    uint32_t flags = 0;
    std::array<float, 7> values{};
    std::array<int32_t, 5> ints_a{};
    std::array<std::string, 7> type_names;   // nonsuit, suit, specialist, 4 x Ausrüstung; "NULL" = keiner
    std::array<int32_t, 8> ints_b{};
};

struct PlatoonFile {
    static constexpr int kSlots = 57;
    std::string save_name, lieutenant, platoon_name, current_level;
    int32_t profile = -1, insignia = -1, upgrade_points = -1;
    std::array<std::optional<SavedUnit>, kSlots> units;
    std::vector<std::string> upgrades;       // Typnamen in Dateireihenfolge
};

enum class PlatoonError { Missing, BadChecksum, NoGuid, OldFormat, MissingField, BadUnitLine, BadUpgrade };

uint32_t platoon_checksum(std::span<const uint8_t> bytes);   // Byte-Summe, mod 2^32
bool platoon_checksum_ok(std::span<const uint8_t> file);
std::variant<PlatoonFile, PlatoonError> parse_platoon(std::span<const uint8_t> file);
// Erzeugt die Datei samt \r\n und angehängter Prüfsumme; Zeitstempel wie ctime() ("Mon Nov 30 15:55:49 2026\n").
std::vector<uint8_t> write_platoon(const PlatoonFile& p, std::string_view ctime_text);

std::string_view save_slot_path(int slot);   // 0..10 -> "platoons/sg<n>.plt"
inline constexpr std::string_view kInPlayPath = "platoons/inplay.plt";
inline constexpr std::string_view kTrainingPath = "platoons/training.plt";

}  // namespace restta::game_data
```

`engine/game_data/mission_interface.h`:

```cpp
namespace restta::game_data {

struct MissionInterface {
    std::vector<std::string> bugs, excluded, visitors;                  // Typnamen
    std::vector<std::pair<std::string, int>> tech, mandatory;           // Typname, Zahl
};
MissionInterface parse_mission_interface(std::string_view ini_text);   // je Abschnitt bis zur ersten leeren Zeile

}  // namespace restta::game_data
```

`engine/config/options.h`, `settings.h`, `command_line.h`, `legacy_registry.h`:

```cpp
namespace restta::config {

struct GameOptions {                  // Inhalt des Registry-Werts "Options" (0x3c Byte), benannt
    int32_t unknown_10 = 2, unknown_14 = 1;
    int32_t sound_distance_level = 2;  // 0, 1, 2
    int32_t flag_1c = 2;
    int32_t sound_quality = 1;         // 0 = 22 kHz, 1 = 44.1 kHz, 2 = 48 kHz
    int32_t hardware_sound = 1;
    float volume_28 = 1.0f, volume_effects = 1.0f, volume_music = 0.3f, volume_speech = 0.8f;  // Zuordnung vermutet
    uint32_t unknown_38 = 0;
    static std::optional<GameOptions> from_blob(std::span<const uint8_t, 0x3c> blob);  // prüft die Kennung
    std::array<uint8_t, 0x3c> to_blob() const;
};

struct DisplaySettings { bool fullscreen = false; int width = 640, height = 480, bpp = 16; };

struct Settings {                     // eigene Datei im Spielordner, z.B. restta.ini (Name offen)
    GameOptions options;
    std::string language = "eng";
    DisplaySettings display;
    bool no_movies = false;
    bool cd_sound = false, cd_music = false, cd_video = false, cd_texture = false;
    static Settings load(const files::FileSystem& fs);       // fehlt die Datei: Standardwerte, dann Altwerte
    bool save(files::FileSystem& fs) const;
};

struct CommandLine {                  // Schalter wie game_winmain 0x401b10, aber mit Wortgrenzen
    std::optional<int> sound, sound_device, sound_latency;
    bool sound_software_only = false, non_exclusive = false, no_movies = false, debug_log = false, cbugeye = false;
    int frames = 0;                   // Testschalter der Engine (--frames N)
    static CommandLine parse(int argc, char** argv);
};

// Nur unter Windows mit Inhalt: Werte des Originals lesen (VirtualStore zuerst, dann HKLM), nie schreiben.
struct LegacyValues {
    std::optional<std::array<uint8_t, 0x3c>> options;
    std::optional<std::string> current_locale;
    std::optional<DisplaySettings> display;
    std::optional<uint32_t> cd_sound, cd_music, cd_video, cd_texture;
};
LegacyValues read_legacy_registry();   // Implementierung in platform/ (win32: Registry, sonst leer)

}  // namespace restta::config
```

Plattformteil: `platform/platform.h` bekommt eine Funktion `bool registry_read(Hive, std::string_view key, std::string_view value, std::vector<uint8_t>& out)` (Win32 über `RegOpenKeyExW` nur lesend, POSIX liefert immer false). Lesend reicht: Der Neubau schreibt seine Einstellungen nicht mehr in die Registry, damit er unter XP ohne Adminrechte und unter Linux/macOS gleich arbeitet (Entscheidung offen, siehe 7.).

### 4.3 Datenfluss

```
Start: CommandLine::parse -> Settings::load (Datei, sonst LegacyValues, sonst Standard)
     -> FileSystem: Wurzel exe_dir (Spielordner), optional CD-Wurzel nur für sound/, fmv/, Texturen
     -> LocaleTable::load(Sprache) + apply_overlay(stta-re-locale.txt) -> Oberfläche, Spiel
     -> load_unit_tables -> Einheiten-Subsystem (Typregister liefert UnitTypeLookup zurück)
Menü Spielstände: für 0..10 parse_platoon(read_all(save_slot_path(i))) -> Liste
Missionsstart: load_mission_text, parse_mission_interface, TextCache (bh_*, *_data) -> Missionen, Briefing
Missionsende: write_platoon -> write_all(kInPlayPath | kTrainingPath)
Optionsmenü: Settings::save
```

### 4.4 Abhängigkeiten

- Braucht: `core/files.h`, `core/text.h`, `core/binary.h`, `platform/` (Registry lesen), Log (`platform::log`).
- Wird gebraucht von: Oberfläche (Locale, Schrift-Pfade, `.b2d` über `Ini`), Ton (Optionen, `sounddef.txt` über `Ini`, CD-Pfade), Video (`no_movies`, Pfade), Welt (`PowFile`, `sized_payload`, `pdo_path_for`), Spiel (Einheitentabellen, Spielstand, Missionstexte, `interface.txt`, `TextCache`), Renderer (Anzeige-Einstellungen).
- OpenGL: keine Berührung. XP: nur Win32-APIs, die XP hat (`RegOpenKeyExW`, `FindFirstFileW` in `platform/`), kein `std::filesystem`.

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
- Spielstand: Mit dem Nachbau (`stta.exe`, `tools/run.ps1`) einen Zug speichern; dieselbe Datei mit dem Neubau lesen und wieder schreiben, byte-gleich bis auf den Zeitstempel. Umgekehrt einen vom Neubau geschriebenen Zug im Nachbau laden (Spielstandliste zeigt ihn, keine Meldung "checksum invalid").
- Optionen: Registry-Wert `Options` aus dem VirtualStore lesen und mit `GameOptions::from_blob` deuten, gegen das Optionsmenü des Nachbaus (Screenshot) prüfen.
- Locale: Texte, die der Nachbau im Hauptmenü zeigt, gegen `LocaleTable::line` an den Zeilen aus `docs/locale.md`.

## 6. Arbeitspakete für parallele Bau-Agents

Jedes Paket arbeitet gegen Puffer (Parser) und braucht nur die vorhandenen `core/`-Header; Glue zum Laden über `FileSystem` liefert jedes Paket selbst. Reihenfolge egal, außer bei P9 (braucht P1 für `Ini`).

| Nr | Titel | Umfang | Größe | Fertig, wenn |
|---|---|---|---|---|
| P1 | INI-Leser | `data/ini.h/.cpp` mit `Ini`, `for_each_line`; Tests; Differenztest gegen `GetPrivateProfileStringA` unter Windows | M | Unit-Tests grün; alle INI-Dateien der Installation (`.b2d`, `localedata.*`, `missiontext.*`, `interface.txt`, `sounddef.txt`, `.plt`) liefern unter Windows für jeden Schlüssel denselben Wert wie die API |
| P2 | CRT-Leseregeln | `data/scan.h/.cpp` (`scan_i32_wrap`, `scan_float`, `scan_quoted`, `scan_word`, `text_mode`) | S | Tests grün, Differenztest gegen MSVC-`sscanf` für 10000 Zufallseingaben und die Grenzfälle aus 5. gleich |
| P3 | Locale und Missionstexte | `game_data/locale.h/.cpp`, `mission_text`; Overlay `stta-re-locale.txt` | M | Tests mit `RESTTA_DATA`: 1104 Zeilen, Overlay ergänzt 74, alle 50 Missionstexte gelesen, `split_colon` wie `0x51e040` |
| P4 | Einheitentabellen | `game_data/unit_tables.h/.cpp` für `st_db_attr`, `st_weaponmods`, `st_promote` | M | Tests mit `RESTTA_DATA`: 214 Attributzeilen, 48 x 51 + 2 x 214 Waffenwerte, 8 x 7 Beförderungswerte; Spaltenzuordnung als Test gegen eine Stichprobe von Hand |
| P5 | Spielstand | `game_data/platoon_file.h/.cpp`: lesen, schreiben, Prüfsumme, Slot-Pfade, `PlatoonError` | L | `inplay.plt` und `training.plt` rund byte-gleich (mit übernommenem Zeitstempel); alle Fehlerfälle getestet; ein mit dem Nachbau gespeicherter Zug lädt, ein vom Neubau geschriebener lädt im Nachbau |
| P6 | Binärcontainer | `data/pow.h/.cpp`, `data/blob.h/.cpp`, `pdo_path_for` | S | alle 25 `terrain.ter` und die drei `.dat` sowie alle 322 `.pdo` (Längenwort) ohne Fehler, Summen der Längen passen zur Dateigröße |
| P7 | Konfiguration | `config/options.h`, `settings.h`, `command_line.h`; eigene Einstellungsdatei; Standardwerte wie `options_defaults` `0x402f10` | M | Tests: Blob rund, Kennung geprüft, Kommandozeile mit Wortgrenzen; Einstellungen überleben Neustart |
| P8 | Altwerte aus der Registry | `config/legacy_registry.h` + Win32-Teil in `platform/` (nur lesend, VirtualStore und WOW6432Node beachten) | S | auf dem Build-Rechner liest es `Options`, `CurrentLocale`, Anzeige-Werte wie `bts_read` des Setups; unter POSIX leer, baut |
| P9 | Missions-Auswahl und Textdatei-Zwischenspeicher | `game_data/mission_interface.h/.cpp`, `data/text_cache.h/.cpp` | S | alle 24 `interface.txt` gelesen; `TextCache` findet `.\MISSIONS\C1M7\Zim_Data.txt` relativ zum Spielordner |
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
