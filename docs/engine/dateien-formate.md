# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe`, 29.10.2001). Grundlage: `docs/formate.md`, `docs/locale.md`, `docs/start-und-schleife.md`, `docs/grundbibliothek.md`, der Referenz-Build in `src/re/game/*.cpp` und `src/d3d/game/*.cpp`, Strings direkt aus der Exe des Nvidia-Stands gelesen (Adresse jeweils angegeben), Dateien der Installation `<game folder>` (nur gelesen).

Kennzeichnung: **belegt** heißt Adresse im Code oder Datei als Beleg, **vermutet** heißt Schluss ohne vollständigen Beleg. Ohne Kennzeichnung gilt eine Aussage mit Adresse als belegt.

Schon vorhanden in der Engine (Grundlage-Agent, gelesen, nicht geändert): `engine/core/files.h` (`restta::files::FileSystem`, Wurzeln, Suche ohne Groß-/Kleinschreibung, `normalize`), `engine/core/text.h` (`LineReader`, `TokenReader`, `parse_*`), `engine/core/binary.h` (`BinaryReader`), `engine/platform/platform.h` (`list_dir`, `make_dir`, `exe_dir`). Diese Spezifikation baut darauf auf und schlägt die Schicht darüber vor.

## Teile

- [Zweck und Dateiformate (1, 2.1 bis 2.8)](dateien-formate/dateien.md): 1. Zweck und Grenzen; 2. Dateien der Installation und ihre Formate
- [Container, Konfiguration, Verhalten (2.9 bis 3.6)](dateien-formate/container-und-verhalten.md): 3. Verhalten des Originals
- [Umsetzung (4)](dateien-formate/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Datenfluss und Abhängigkeiten (4.3, 4.4)](dateien-formate/datenfluss.md)
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](dateien-formate/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete für parallele Bau-Agents; 7. Offene Fragen
