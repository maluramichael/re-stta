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

**Seit #4031 (Branch `entwurf-4031-ohne-deltas`):** Die 74 Zeilen kommen aus eigenen Formulierungen (`src/re/game/locale_own.h`), nicht mehr aus den Exes und nicht mehr aus dem Secret `RESTTA_LOCALE_B64`; `stta-re-locale.txt` bleibt als Überschreibung für Entwickler. Der Rest dieses Abschnitts beschreibt den Stand bis 0.3.2.

Die englische CD-Datei endet bei `line1001`, die Nvidia-Exe hat 1104 Zeilen fest eingebaut und fragt Texte bis 1103 ab. Ohne Fix bleibt unter anderem das Optionsmenü unbeschriftet. Ursache und Herleitung der Texte: `stta-community-patch/docs/fix-menuetexte.md` (gelesen, nichts übernommen außer der Methode).

- Die fehlenden Texte stehen als Literale in den älteren Exes: alle 74 in 1.0, 26 davon auch in 1.1, keiner nur in 1.1 (Suche mit `--map`, 05.12.2026). Im Repo steht nur die Zuordnung Zeile → (Stand, Adresse des Literals) in `tools/locale_extra_map.txt`, je Zeile eine Adresse für jede Exe mit dem Literal (100 Zeilen), keine Spieltexte.
- Setup (#3355): Liegt beim Build `RESTTA_SETUP_LOCALE` vor (lokal, Ausgabe von `gen_locale_extra.py`), steckt die Datei wie bisher im Setup und jede Fassung bekommt alle 74 Zeilen. Fehlt sie (GitHub, dort gibt es die Exes nicht), liest das Setup die Texte beim Installieren aus der Exe des Spielers: `locale_file` in `src/setup/setup.c` erkennt die Fassung am SHA256, `locale_extract` in `src/setup/patchcore.h` liest die C-Strings der passenden Zeilen über die Abschnittstabelle der PE-Datei und schreibt `stta-re-locale.txt`, die ins Manifest kommt (Deinstallation entfernt sie). Die Zuordnung steckt als RCDATA 1999 im Setup. Ergebnis je Fassung: 1.0 alle 74 Zeilen, 1.1 26, Nvidia-Stand keine (die Exe enthält die Literale nicht mehr; alle drei `localedata.eng` enden bei `line1001`). Ein so gebautes Setup ist für 1.1 und den Nvidia-Stand also schlechter als eines mit Datei. Darum bekommt der GitHub-Build die Datei aus dem Actions-Secret `RESTTA_LOCALE_B64` (Base64 der lokalen `stta-re-locale.txt`, Entscheidung 05.12.2026, `tools/build-setup.ps1`); ein Release ohne Secret bricht ab, nur Builds ohne Secret (Forks) lesen aus der Exe. Neu setzen nach einer Änderung der Zuordnung: `[Convert]::ToBase64String([IO.File]::ReadAllBytes("<Spielordner>/stta-re-locale.txt")) | gh secret set RESTTA_LOCALE_B64 -R maluramichael/re-stta`. Geprüft am 05.12.2026 an Kopien von `fresh10` und `fresh11` (Exe, D3D.dll, Schriften): 1.0 byte-gleich mit der Ausgabe von `gen_locale_extra.py`, 1.1 eine Teilmenge davon, nach der Deinstallation weg. Test: `test_patchcore` (kleine PE-Datei).
- `tools/gen_locale_extra.py` liest über diese Adressen die Texte aus den Exes (`stta-community-patch/work/v1.0`, `v1.1`) und schreibt `stta-re-locale.txt` (Format `lineN=Text`) in den Spielordner. Die Zuordnung wurde mit `--map` erzeugt: Jedes Literal der Liste des Community-Patches in seiner Exe gesucht; die ausgelesenen Texte stimmen mit dieser Liste überein (geprüft 28.11.2026).
- `locale_get_string` `0x401730` (`src/re/game/locale.cpp`): Ist eine Zeile ab 1002 leer oder `NULL`, kommt der Text aus `stta-re-locale.txt` neben `stta-re.dll` (beim ersten Bedarf geladen, Log-Zeile "Text-Fix: N Zeilen"). Steht in `localedata` Text, hat er Vorrang. Fehlt die Datei, verhält sich alles wie im Original.
- Geprüft im Spiel: Klick ins Optionsmenü (`STTA_RE_CLICK=554,445,400`), Rahmen und Einstellungen sind beschriftet. Gegenprobe mit `STTA_RE_OFF=locale_get_string`: unbeschriftet.

## Offen

- `ini_read_section` `0x403820` und der Aufrufer `0x401a70`/`0x401700` (Sprachwahl aus der Registry) nachbauen.
