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

## Offen

- `ini_read_section` `0x403820` und der Aufrufer `0x401a70`/`0x401700` (Sprachwahl aus der Registry) nachbauen.
