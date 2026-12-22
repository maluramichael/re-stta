# Subsystem Lokalisierung (Nvidia-Stand)

Nachgebaut in `src/re/game/locale.cpp`, im Spiel geprüft am 28.11.2026 (Hauptmenü mit allen Texten über `stta.exe`). Beleg für jede Zeile: Disassembly per `uv run --no-project python -I ghidra/dump.py 0x401730 ...`.

## Daten

| Adresse | Name | Inhalt |
|---|---|---|
| `0x5ac3d0` | `g_locale_table` | 4 × `LocaleEntry` (16 Byte): `ext` (`"eng"`, `"ger"`, `"spa"`, `"fre"`), `name`, `line_count` (1104), `lines` (Zeigerpuffer vom Spiel-Heap) |
| `0x5b18a0` | `g_locale_index` | aktive Sprache, Index in die Tabelle |
| `0x869d3c` | `g_main_heap` | Heap, aus dem `heap_alloc` die Texte holt |

## Funktionen

| Adresse | Name | Was |
|---|---|---|
| `0x4017b0` | `locale_current_index` | liefert `g_locale_index` |
| `0x4017c0` | `locale_entry(i)` | `&g_locale_table[i]` |
| `0x4017d0` | `locale_current` | Eintrag der aktiven Sprache |
| `0x401730` | `locale_get_string(zeile)` | Text einer Zeile, ohne Bereichsprüfung; 212 Referenzen in der Exe |
| `0x401740` | `locale_get_string_offset(a, b)` | `locale_get_string(a + 1 + b)`; 26 Aufrufer, Tabellen in Menüs |
| `0x401760` | `locale_set_language(i)` | setzt Index, loggt, lädt; gibt vorherigen Index zurück, `-1` mit `bt_fatal` wenn die Datei fehlt |
| `0x4017e0` | `locale_load` | `Locale/LocaleData.<ext>` per `fopen("rt")` prüfen, Puffer `line_count * 4` Byte genullt holen, `ini_read_section(pfad, "LocaleStrings", locale_store_line, ...)` |
| `0x4018a0` | `locale_store_line` | Rückruf des INI-Lesers: Kopie jedes Werts in `lines[zähler++]`, stoppt bei `line_count` |
| `0x401910` | `locale_free` | alle Zeilen und den Puffer freigeben (auch über Thunk `0x401720`) |
| `0x401960` | `locale_find_by_ext(ext)` | Endung zu Index per `_strcmpi`, ohne Treffer 0 |

Genutzte, noch originale Funktionen: `bt_log` `0x531e00` (schreibt nur, wenn `0x5bc1bc == 1`), `bt_fatal` `0x531f30`, `heap_alloc` `0x532310`, `heap_alloc_zero` `0x5323e0`, `heap_free` `0x532420`, `ini_read_section` `0x403820`, CRT `sprintf` `0x54d687`, `fopen` `0x54d674`, `fclose` `0x54d5fe`.

## Befunde

- `locale_load` loggt am Ende die Soll-Zeilenzahl aus der Tabelle, nicht die gelesene (bestätigt stta-community-patch/docs/patches.md).
- Fehlende Zeilen werden zu leeren Strings, nicht zu `NULL`: Der INI-Leser liefert für fehlende Schlüssel den Standardwert (leerer String), `locale_store_line` speichert ihn (laut stta-community-patch/docs/patches.md, den INI-Leser selbst haben wir noch nicht nachgebaut). Ab Zeile 1002 stehen darum leere Strings (Ursache der fehlenden Menütexte, Fix im Community-Patch).
- Die Log-Zeile von `locale_set_language` endet ohne Zeilenumbruch und erwähnt eine Tastaturbelegung, die diese Funktion nicht ändert. Vermutung, nicht verifiziert: Der Aufrufer `0x401a70` stellt danach die Tastatur um.

## Text-Fix (ABWEICHUNG, #3096)

**Seit 0.3.3 (#4031):** Die 74 Zeilen kommen aus eigenen Formulierungen (`engine/game_data/locale_own.h`). The engine uses the same table (`LocaleTable::fill_own_texts`, RST-5734). Das Setup enthält keine Originaltexte und liest keine aus Spieldateien. `stta-re-locale.txt` bleibt als Überschreibung für Entwickler (`tools/gen_locale_extra.py`).

Die englische CD-Datei endet bei `line1001`, die Nvidia-Exe hat 1104 Zeilen fest eingebaut und fragt Texte bis 1103 ab. Ohne Fix bleibt unter anderem das Optionsmenü unbeschriftet. Ursache und Herleitung der Texte: `stta-community-patch/docs/fix-menuetexte.md` (gelesen, nichts übernommen außer der Methode).

- Die fehlenden Texte stehen als Literale in den älteren Exes: alle 74 in 1.0, 26 davon auch in 1.1, keiner nur in 1.1 (Suche mit `--map`, 05.12.2026). Im Repo steht nur die Zuordnung Zeile → (Stand, Adresse des Literals) in `tools/locale_extra_map.txt`, je Zeile eine Adresse für jede Exe mit dem Literal (100 Zeilen), keine Spieltexte.
- `tools/gen_locale_extra.py` liest über diese Adressen die Texte aus den Exes (`stta-community-patch/work/v1.0`, `v1.1`) und schreibt `stta-re-locale.txt` (Format `lineN=Text`) in den Spielordner. Die Zuordnung wurde mit `--map` erzeugt: Jedes Literal der Liste des Community-Patches in seiner Exe gesucht; die ausgelesenen Texte stimmen mit dieser Liste überein (geprüft 28.11.2026).
- `locale_get_string` `0x401730` (`src/re/game/locale.cpp`): Ist eine Zeile ab 1002 leer oder `NULL`, kommt der Text aus `stta-re-locale.txt` neben `stta-re.dll` (beim ersten Bedarf geladen, Log-Zeile "Text-Fix: N Zeilen"). Steht in `localedata` Text, hat er Vorrang. Fehlt die Datei, verhält sich alles wie im Original.
- Geprüft im Spiel: Klick ins Optionsmenü (`STTA_RE_CLICK=554,445,400`), Rahmen und Einstellungen sind beschriftet. Gegenprobe mit `STTA_RE_OFF=locale_get_string`: unbeschriftet.

## Offen

- `ini_read_section` `0x403820` und der Aufrufer `0x401a70`/`0x401700` (Sprachwahl aus der Registry) nachbauen.
