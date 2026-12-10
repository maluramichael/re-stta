# Engine-Subsystem Welt: Terrain, Kartenobjekte, Kugelbäume, Kamera, Sichtbarkeit, Kollision

Spezifikation für den Neubau (`docs/engine.md`, Meilenstein 5 "Trainingskarte sichtbar und begehbar"). Stand 30.11.2026, Nvidia-Stand. Belege: Adressen der Exe (`STTA 0x...`) und der `D3D.dll` (`D3D 0x...`) mit dem Namen aus dem Nachbau (`src/re/game/*.cpp`, `src/d3d/game/*.cpp`), Dateien der Installation `D:/Games/stta/restta`. Zahlen über alle 25 Karten wurden am 30.11.2026 mit eigenen Leseskripten gemessen (nicht eingecheckt, Vorgehen in Abschnitt 5).

Kennzeichnung: **belegt** = aus Code oder Datei nachgewiesen, **vermutet** = Schluss ohne vollständigen Beleg, **offen** = unbekannt.

## Teile

- [Zweck, Formate, Verhalten (1 bis 3)](welt-terrain/original.md): 1. Zweck und Grenzen; 2. Dateien der Installation und Formate; 3. Verhalten des Originals
- [Umsetzung, Tests, Pakete (4 bis 7)](welt-terrain/umsetzung-und-tests.md): 4. Vorschlag für die saubere Umsetzung; 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
