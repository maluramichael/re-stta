# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau): Zweck und Dateiformate (1, 2.1 bis 2.8)

Teil von [docs/engine/dateien-formate.md](../dateien-formate.md).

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

### 2.1 Bestand (Installation `<game folder>`, englische Nvidia-Fassung)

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

Fehlende Zeilen ab 1002 (bis 1103 abgefragt): Text-Fix des Referenz-Builds, Zeilen aus den Literalen der Exes 1.0/1.1, erzeugt von `tools/gen_locale_extra.py` als `stta-re-locale.txt` (Format `lineN=Text`, 74 Zeilen in der Testinstallation) im Spielordner (`docs/locale.md`, `src/re/game/locale.cpp`).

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

8 Zeilen zu 7 Zahlen, `fscanf("%f %f %f %f %f %f %f")`, Ziel Tabelle 9 x 7 float `0x5b7a00`, Zeile 0 bleibt 0. Fehlt die Datei, stürzt das Original ab (`fscanf` auf `NULL`, im Referenz-Build als ABWEICHUNG abgefangen). Bedeutung der Spalten offen (vermutet: Werte je Rang).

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

Eigener Zusatz der Engine (RST-6521): vor `[END]` steht `[MODDATA]` mit den Daten der Lua-Mods, aber nur wenn es welche gibt (Format in `engine/game_data/mod_data.h`, API in `docs/modding.md`). Das Original liest den Abschnitt nicht und schreibt ihn beim Speichern nicht zurück.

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
