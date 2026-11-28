# re-stta

Kompletter Reverse von Starship Troopers: Terran Ascendancy (PC, Blue Tongue / Hasbro Interactive, 2000, englische Fassung). Ziel: eine lauffähige Exe aus eigenem Code, die das Spiel mit den Assets einer vorhandenen Installation startet, und ein vollständig benanntes Ghidra-Projekt. Weg: `stta.exe` lädt die Original-Exe und ersetzt ihre Funktionen Stück für Stück durch Nachbauten (`docs/architektur.md`), Stand in `docs/fortschritt.md`.

Privat (eigener Server), weil hier Analysen der Exe liegen. Keine Spieldateien, keine Exe einchecken.

## Ausgangslage

- Community-Patch [stta-community-patch](https://github.com/maluramichael/stta-community-patch), lokal `D:\development\projects\re\stta-community-patch`: `docs/` erklärt die gefundenen Ursachen (Menütexte aus `localedata.eng`, Zeitmessung, Maus), mit Adressen und Hashes.
- Ghidra-Projekte für drei Stände liegen dort in `work/ghidra/` (nicht im Repo): `v1.0`, `v1.1` und `nvidia`, je `StarshipTroopers` und `D3D`.
- Laufzeit-Analyse dort mit Frida, Tests auf dem XP-Testrechner (Windows XP) und mit dgVoodoo2 unter Windows 11.

## Aufbau

- `ghidra/`: Skripte, die das Ghidra-Projekt reproduzierbar aufbauen und Symbole exportieren und importieren (Anleitung in `CLAUDE.md`).
- `symbols/`: Symbollisten (`Name 0xADRESSE f|l`) je Stand und Modul, Hauptbasis ist der Nvidia-Patch.
- `src/`, `tests/`, `tools/`: Launcher, Nachbau-DLL, Tests, Test- und Fortschrittsskripte. Bauen und Testen: `CLAUDE.md`.
- `progress/`: Funktionslisten aus Ghidra, Grundlage der Fortschrittsmessung.
- `docs/start.md`: was schon benannt ist und was fehlt.
- `docs/`: Notizen je Subsystem (Renderer `D3D.dll`, Eingabe, Missionen, Dateiformate).

Tickets: Kanboard-Board "RE STTA".
