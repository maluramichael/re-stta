# Engine-Subsystem Welt: Terrain, Kartenobjekte, Kugelbäume, Kamera, Sichtbarkeit, Kollision

Spezifikation für den Neubau (`docs/engine.md`, Meilenstein 5 "Trainingskarte sichtbar und begehbar"). Stand 30.11.2026, Nvidia-Stand. Belege: Adressen der Exe (`STTA 0x...`) und der `D3D.dll` (`D3D 0x...`) mit dem Namen aus dem Referenz-Build (`src/re/game/*.cpp`, `src/d3d/game/*.cpp`), Dateien der Installation `<game folder>`. Zahlen über alle 25 Karten wurden am 30.11.2026 mit eigenen Leseskripten gemessen (nicht eingecheckt, Vorgehen in Abschnitt 5).

Kennzeichnung: **belegt** = aus Code oder Datei nachgewiesen, **vermutet** = Schluss ohne vollständigen Beleg, **offen** = unbekannt.

## Teile

- [Zweck und Formate (1, 2)](welt-terrain/original.md): 1. Zweck und Grenzen; 2. Dateien der Installation und Formate
- [Verhalten des Originals (3)](welt-terrain/verhalten.md)
- [Umsetzung, Tests, Pakete (4 bis 7)](welt-terrain/umsetzung-und-tests.md): 4. Vorschlag für die saubere Umsetzung; 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
