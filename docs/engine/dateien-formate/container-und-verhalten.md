# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau): Container, Konfiguration, Verhalten (2.9 bis 3.6)

Teil von [docs/engine/dateien-formate.md](../dateien-formate.md).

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

Alle Schlüssel werden mit `RegCreateKeyExA` und Zugriff `0x2001f` (Lesen und Schreiben) geöffnet, also angelegt, falls sie fehlen. Unter Windows ab Vista landen die Werte eines Spielers ohne Adminrechte im VirtualStore (`HKCU\Software\Classes\VirtualStore\MACHINE\SOFTWARE\[WOW6432Node\]BTS\...`, so liest sie auch `bts_read` in `src/setup/setup.c`). Der Starter des Referenz-Builds speichert eigene Werte unter `HKCU\Software\re-stta` (`NoMovies`, `docs/archiv/installer-hook-nachbau.md`).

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
- `set_working_directory` `0x533b60` nimmt den letzten Pfadteil nur ohne Punkt als Ordner (Originalfehler mit Ordnern wie `STTA v1.1`, im Referenz-Build behoben, `docs/start-und-schleife.md`).
- CD: `cd_check` `0x4012b0` sucht ein CD-Laufwerk mit Volume-Label `Troopers`. Sind Install-Optionen gesetzt, bekommen Ton (`sound_set_cd_path` `0x4f4130`), Musik (`0x4f4150`), Video (`0x52d0b0`) und Texturen (`install_option_cdtexture` `0x4010f0`, `SPPD_SetL4Path` des Treibers) die CD-Wurzel als Präfix. Ohne Install-Option kommt alles aus dem Spielordner. Der Referenz-Build startet seit #3247 ohne CD.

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
