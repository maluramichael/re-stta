# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe`, Basis 0x400000, MD5 `1e9e6dcbc359de814ab4956b254bb993`, gleich der Datei in `stta-community-patch/work/nvidia`). Grundlage: Referenz-Build in `src/re/game/*.cpp` (Funktionen mit `// FUNCTION: STTA 0x...`), `docs/frame.md`, `docs/eingabe.md`, `docs/objekte.md`, `docs/locale.md`, `docs/renderer.md`, Datenabschnitt der Exe (Strings und Tabellen per Skript gelesen) und die Dateien der Installation `<game folder>`.

Kennzeichnung: **belegt** heißt mit Adresse, Datei oder Zählung an der Installation nachgewiesen. **Vermutet** heißt plausibel, aber nicht geprüft. Viele Bildschirm-Handler sind im Referenz-Build nur als naked asm 1:1 vorhanden (`text_w24_*.cpp`, `text_w23_*.cpp`); ihre Logik ist dort nicht in Worte gefasst. Was hier über sie steht, stammt aus Aufruflisten, Konstanten und Strings und ist entsprechend markiert.

Originalcodes (Nachrichtennummern, Tabellenkennungen, Offsets) stehen nur als Beleg. Der Neubau bekommt eigene Namen und Strukturen (Regel aus `docs/engine.md`).

## Teile

- [Zweck und Formate (1, 2)](oberflaeche/dateien.md): 1. Zweck und Grenzen; 2. Dateien der Installation und Formate
- [Verhalten des Originals (3)](oberflaeche/verhalten.md): 3. Verhalten des Originals
- [Optionsmenü](oberflaeche/optionen.md): Schraubenschlüssel des Hauptmenüs, Original und Engine
- [Umsetzung (4)](oberflaeche/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](oberflaeche/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete für parallele Bau-Agents; 7. Offene Fragen
