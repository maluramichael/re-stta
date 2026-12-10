# Subsystem Ton, Musik, Sprache und Videos (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe` 0x400000, `D3D.dll` 0x10000000). Grundlage: Nachbau in `src/re/game/*.cpp` und `src/d3d/game/*.cpp` (Funktionen mit `// FUNCTION: STTA 0x...` bzw. `D3D 0x...`), Datenabschnitt der Exe im Testordner `D:/Games/stta/restta`, Dateien unter `sound/` und `fmv/` dort. v1.0 und v1.1 sind nicht verglichen.

Kennzeichnung: **belegt** heißt mit Adresse, Datei oder Messung an der Installation nachgewiesen. **Vermutet** heißt plausibel, aber nicht geprüft. Namen und Werte aus der FMOD-3-API stammen aus der Importtabelle der Exe (`objdump -p`), deren Bedeutung aus dem Gebrauch im Code; wo eine Aussage nur auf Kenntnis der FMOD-3-Dokumentation beruht, steht "Annahme".

## Teile

- [Zweck, Formate, Verhalten (1 bis 3)](ton-video/original.md): 1. Zweck und Grenzen; 2. Dateien und Formate; 3. Verhalten des Originals
- [Umsetzung, Tests, Pakete (4 bis 7)](ton-video/umsetzung-und-tests.md): 4. Umsetzung im Neubau; 5. Tests; 6. Arbeitspakete; 7. Offene Fragen
