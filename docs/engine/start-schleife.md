# Neubau: Start, Hauptschleife, Spielzustände, Zeit

Spezifikation für die eigene Engine (`docs/engine.md`, Branch `engine`). Grundlage: `docs/start-und-schleife.md`, `docs/frame.md`, `docs/grundbibliothek.md`, `docs/eingabe.md`, `docs/objekte.md` und der 1:1-Nachbau in `src/re/game/*.cpp` (Nvidia-Stand, Exe-Basis `0x400000`). Adressen sind virtuelle Adressen der Nvidia-Exe, Namen wie in `symbols/nvidia-StarshipTroopers-code.txt`.

Kennzeichnung: **belegt** heißt Adresse oder Datei als Beleg, aus dem Maschinencode bzw. dem nachgebauten Code gelesen. *Vermutet* heißt Deutung ohne Beleg im Code (Name, Zusammenhang, Laufzeitbild). Deutungen stehen immer als "vermutet" da, auch wenn sie naheliegen.

Stand 30.11.2026. Nichts in diesem Dokument hängt an Adressen im Neubau; die Adressen sind nur Belege.

## Teile

- [Zweck und Formate (1, 2)](start-schleife/dateien.md): 1. Zweck und Grenzen; 2. Beteiligte Dateien und Formate
- [Verhalten des Originals (3)](start-schleife/verhalten.md): 3. Verhalten des Originals
- [Ablaufsteuerung, Pause, Herunterfahren (3.7 bis 3.12)](start-schleife/ablaufsteuerung.md)
- [Umsetzung (4)](start-schleife/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](start-schleife/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
