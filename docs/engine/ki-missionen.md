# KI, Wegfindung und Missionen (Spezifikation für den Neubau)

Stand 30.11.2026, Grundlage: Nvidia-Stand der Exe (`StarshipTroopers.exe`, Basis `0x400000`), der Referenz-Build in `src/re/game/*.cpp`, `progress/nvidia-StarshipTroopers-functions.csv` und die Dateien der Installation `<game folder>`. Adressen beziehen sich auf den Nvidia-Stand. Funktionsnamen sind die des Referenz-Builds (Suffix = Adresse).

Kennzeichnung: **[B]** belegt (Code des Referenz-Builds, Strings der Exe oder Datei der Installation, Beleg steht dabei), **[V]** vermutet (geschlossen, nicht geprüft). Zählungen über Dateien stammen aus einem Lauf über alle 25 Missionsordner am 30.11.2026.

## Teile

- [Zweck, Formate, Verhalten (1 bis 3)](ki-missionen/original.md): 1. Zweck und Grenzen; 2. Dateien und Formate; 3. Verhalten des Originals
- [Umsetzung, Tests, Pakete (4 bis 7)](ki-missionen/umsetzung-und-tests.md): 4. Vorschlag für die Umsetzung; 5. Testideen; 6. Arbeitspakete für parallele Bau-Agents; 7. Offene Fragen
