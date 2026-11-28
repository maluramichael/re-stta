# re-stta

Kompletter Reverse von Starship Troopers: Terran Ascendancy (PC, englisch, Blue Tongue / Hasbro Interactive, 2000). Ziel: `StarshipTroopers.exe` und `D3D.dll` nach und nach verstehen, Funktionen benennen und dokumentieren, langfristig so weit, dass sich das Spiel tiefgreifend reparieren oder in Teilen nachbauen lässt.

## Stände

| Stand | Exe-Basis | DLL-Basis | Rolle |
|---|---|---|---|
| `nvidia` (Nvidia-Patch, 29.10.2001) | `0x400000` | `0x10000000` | **Hauptbasis**: alle Benennungen und Doku zuerst hier |
| `v1.1` (Patch 1.1, 21.11.2000) | `0x400000` | `0x10000000` | Vergleich |
| `v1.0` (CD, 13.10.2000) | `0x400000` | `0x10000000` | Vergleich, enthält noch viele Menütexte als Literale |

Hashes aller Dateien: `stta-community-patch/docs/dateien.md`. Die Patches sind komplette Neukompilate, Adressen unterscheiden sich zwischen den Ständen fast überall.

## Pfade

- Grundlage (nur lesen): `D:/development/projects/re/stta-community-patch`
  - `docs/`: Ursachen, Adressen, Hashes
  - `work/ghidra/<stand>_<modul>.gpr`: die sechs Ghidra-Projekte der Patch-Arbeit (nur mit `-readOnly` öffnen)
  - `work/v1.0`, `work/v1.1`, `work/nvidia`: die Exes und DLLs
- Ghidra 12.1.4: `C:/tools/ghidra_12.1.4_PUBLIC/support/analyzeHeadless.bat`
- Eigene Ghidra-Projekte: `work/ghidra/` (gitignored). Nicht `.local/`: Ghidra 12.1.4 lehnt Projektpfade mit einem Element ab, das mit `.` beginnt ("Path element starting with '.' is not permitted").
- Rohausgaben und Logs der Skripte: `work/raw/`, `work/logs/` (gitignored)
- Skripte: `ghidra/` (Python-Treiber und Ghidra-Skripte in Java)
- Symbole: `symbols/<stand>-<modul>.txt`
- Doku je Subsystem: `docs/`

## Projekt neu bauen

```sh
uv run --no-project python -I ghidra/export_symbols.py   # Symbole aus den Community-Patch-Projekten -> symbols/
uv run --no-project python -I ghidra/import_binary.py    # eigenes Projekt work/ghidra/re-stta.gpr (Ordner /nvidia) aus dem Nvidia-Stand, Symbole importiert
```

Details und Optionen: `--help` der beiden Skripte.

## Symbolformat

Eine Zeile pro Symbol, `Name 0xADRESSE f|l` (f = Funktion, l = Stelle/Variable), nach Adresse sortiert, keine Kommentare, keine Leerzeilen. Je Stand und Modul zwei Dateien:

- `symbols/<stand>-<modul>.txt`: belegt. Namen aus der Datei selbst (Exporte, `entry`, Ressourcen, von Ghidra entmangelte Exportnamen) und von Hand vergebene Namen. Import als `USER_DEFINED`.
- `symbols/<stand>-<modul>-fid.txt`: Bibliotheksfunktionen (MSVC-CRT), die Ghidras Function ID per Hash zugeordnet hat. Starkes Indiz, kein Beleg aus der Datei, darum getrennt. Import als `ANALYSIS`.

Nicht exportiert: Ghidra-Standardnamen (`FUN_`, `DAT_`, `LAB_`, `s_...`), switch/case-Labels der Analyse, Labels im künstlichen TEB-Block (`tdb`), `Ordinal_N` neben einem Exportnamen. Filterlogik und Test: `ghidra/export_symbols.py`, `ghidra/test_export_symbols.py` (`uv run --no-project python -I ghidra/test_export_symbols.py`).

Geprüft am 28.11.2026 gegen Ghidra 12.1.4: Das Format ist genau das von `ImportSymbolsScript.py` (Zeile per Whitespace geteilt, `Name Adresse [f|l]`, Adresse mit oder ohne `0x`, weitere Spalten ignoriert). Das Skript liegt in 12.1.4 aber nur noch in der Jython-Extension (`Extensions/Ghidra/..._Jython.zip`, `@runtime Jython`), die hier nicht installiert ist, und es fragt die Datei per `askFile` ab. Darum importiert `ghidra/ImportSymbols.java` dasselbe Format headless und ohne Extension (Argumente `datei[@QUELLE]`). Probelauf am Nvidia-Projekt: alle 174 Zeilen beider Module ohne Fehler (nach frischer Analyse schon vorhanden), neue Namen werden angelegt bzw. Funktionen umbenannt, Adressen außerhalb des Programms als Fehler gemeldet. Grenzen des Formats, die beide Importwege teilen: Namen dürfen keine Leerzeichen enthalten, Kommentarzeilen gibt es nicht, Namensräume (`Klasse::Methode`) gehen verloren, der Import setzt alles in den globalen Namensraum.

Befund beim ersten Export: Die sechs Projekte des Community-Patches enthalten keinen von Hand vergebenen Namen. Was dort erkannt wurde, steht nur in dessen `docs/` (Übersicht in `docs/start.md`).

## Regeln

- Privates Repo auf dem Server (`git@server:maluramichael/re-stta.git`), Basisbranch `master`, direkt darauf arbeiten. Nur eigene Dateien per Pfad committen (`git add <pfade>`, nie `-A` oder `.`). Pushen zum Server ist die Auslieferung, ein Deploy gibt es nicht.
- Nie einchecken: Spieldateien, Exes, DLLs, Speicherabbilder, Ghidra-Projektordner (`*.gpr`, `*.rep`), Zugangsdaten. `.gitignore` deckt das ab, vor jedem Commit `git status` prüfen.
- Fremden Code nur lesen, nichts kopieren. Belegt und vermutet immer trennen; nur Belegtes kommt in `symbols/`.
- Andere Repos nur lesen. In `stta-community-patch` arbeiten andere Sessions: dort nichts ändern, die Ghidra-Projekte in `work/ghidra/` nur mit `-readOnly` öffnen.
- Ergebnisse je Subsystem als Markdown in `docs/` (Deutsch, echte Umlaute, keine Em-Dashes), jede Aussage mit Adresse und Beleg.
- Python nur über `uv run --no-project python -I`.
- Fallen auf dem Build-Rechner: Bash läuft über einen rtk-Hook, der Backslashes in Heredocs auswertet (`\b` wird Steuerzeichen). Windows-Pfade mit Vorwärtsschrägstrichen schreiben oder Dateien mit dem Write-Werkzeug anlegen.

Tickets: Kanboard-Board "RE STTA".
