# Objekte und Einheiten (Spezifikation für den Neubau)

Subsystem der eigenen Engine (`docs/engine.md`, Meilenstein 6, Teile schon ab Meilenstein 1 und 5): Einheitentypen, Trooper, Bugs, Waffen, Ausrüstung, Beförderung, Schaden, Animation. Grundlage ist der Nvidia-Stand: der Referenz-Build in `src/re/game/*.cpp` (Funktionen mit `// FUNCTION: STTA 0xADRESSE`), die Docs `docs/objekte.md`, `docs/formate.md` und die Dateien der Installation `<game folder>`.

Kennzeichnung: **belegt** heißt, Adresse, Datei oder Referenz-Build zeigen es. **vermutet** heißt, es ist aus Daten oder Namen geschlossen, aber nicht im Code verfolgt. Zahlen und Tabellen aus der Exe sind mit ihrer Adresse genannt. Wo der Referenz-Build eine Funktion nur als naked asm 1:1 enthält, ist nur ihre Struktur beschrieben, die Einzelheiten sind im Spiel zu vergleichen.

Korrektur zu `docs/formate.md`: Dort steht, `0x495990` lese `ST_WeaponMods.txt` in anderer Form. Der Referenz-Build (`unit_db_attr_load_495990`, `src/re/game/text_49.cpp`) und der Dateiname bei `0x56b4b0` (`units/st_db_attr.txt`) zeigen: `0x495990` liest `st_db_attr.txt` (zweiter Lader, ohne bekannten Aufrufer). Der benutzte Lader ist `0x4b0980` (Aufruf aus `global_5b7b3c_reload_4aed70`).

## Teile

- [Zweck, Formate, Verhalten (1 bis 3)](objekte-einheiten/original.md): 1. Zweck und Grenzen; 2. Beteiligte Dateien und Formate; 3. Verhalten des Originals
- [Umsetzung (4)](objekte-einheiten/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](objekte-einheiten/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
