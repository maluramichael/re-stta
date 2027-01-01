# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe` Basis `0x400000`, `D3D.dll` Basis `0x10000000`). Grundlage: Referenz-Build in `src/re/game/*.cpp` (Marker `// FUNCTION: STTA 0x...`) und `src/d3d/game/*.cpp` (Marker `// FUNCTION: D3D 0x...`), Strings und Konstanten aus `StarshipTroopers.exe` und `D3D_orig.dll` im Testordner, Messungen an allen Dateien der Installation `<game folder>` (Skripte nur lokal, nicht eingecheckt).

Kennzeichnung: **belegt** heißt mit Adresse, String oder Messung an der Installation nachgewiesen. **Vermutet** heißt plausibel, aber nicht geprüft. "Daten" als Beleg heißt: an allen Dateien der Installation gemessen, Zahlen stehen dabei.

## Teile

- [Zweck und Formate (1, 2)](grafik-assets/dateien.md): 1. Zweck und Grenzen; 2. Dateien der Installation
- [Verhalten des Originals (3)](grafik-assets/verhalten.md): 3. Verhalten des Originals
- [Umsetzung (4)](grafik-assets/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Kernschnittstellen (4.2)](grafik-assets/schnittstellen.md)
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](grafik-assets/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
