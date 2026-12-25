# re-stta

Kompletter Reverse von Starship Troopers: Terran Ascendancy (PC, englisch, Blue Tongue / Hasbro Interactive, 2000). **Ziel: eine lauffähige Exe aus eigenem Code, die das Spiel mit den Assets einer vorhandenen Installation startet, und ein vollständig benanntes Ghidra-Projekt.** Weg und Regeln für Nachbauten: `docs/architektur.md`. Stand: `docs/fortschritt.md`.

Produkt ist die eigene Engine (`engine/`, auf `master`, kein Branch `engine`; `docs/engine.md`). Plattformen, Linux-Build (WSL) und wie man eine Plattform belegt: `docs/platforms.md`. Der Nachbau (`src/re`, `src/d3d`) ist Referenz und Test-Orakel. Das Setup installiert seit 0.4.0 die Engine (RST-5470, RST-5473); die Releases bis 0.3.4 lieferten den Nachbau.

Releases: `tools/release.ps1`, Text in `tools/release-notes.md`, was der Engine noch fehlt in `docs/release-gaps.md`.

**No code of the original in this repository** (RST-4031, a listing requirement of public catalogues): no assembly listing of a function, no code or table copied from the exe (the few bytes a hook expects at its address only identify it), no picture made from game data as a shipped asset. A function that cannot be written in C++ stays out: without `RE_HOOK` it runs from the player's own exe, and callers reach it by `re::orig`. Small x87 helpers that express one calculation are fine.

## Original: the Ghidra repository

The analysis of the original lives in its own private repository `re-stta-ghidra`, cloned next to this one (details: `docs/ghidra.md`).

- Before guessing how the original behaves, look it up there: `uv run tools/ghidra.py find <0xaddress|name>`.
- Write what you find out back at once (`tools/ghidra.py name` / `comment`, structs in `types/`, mark guesses with `assumption:`), then add a summary with the address to `docs/` here.
- It is the only Ghidra project of this game (RST-5687). The function list for `tools/progress.py` and the image comes from it: `uv run --no-project python -I tools/inventory.py` (`docs/ghidra.md`).
- Never in this repository: Ghidra projects or archives (`*.gpr`, `*.rep`, `*.gar`), decompiled code, original game files.

## Stände

| Stand | Exe-Basis | DLL-Basis | Rolle |
|---|---|---|---|
| `nvidia` (Nvidia-Patch, 29.10.2001) | `0x400000` | `0x10000000` | **Hauptbasis**: alle Benennungen und Doku zuerst hier |
| `v1.1` (Patch 1.1, 21.11.2000) | `0x400000` | `0x10000000` | Vergleich |
| `v1.0` (CD, 13.10.2000) | `0x400000` | `0x10000000` | Vergleich, enthält noch viele Menütexte als Literale |

Hashes aller Dateien: `stta-community-patch/docs/dateien.md`. Die Patches sind komplette Neukompilate, Adressen unterscheiden sich zwischen den Ständen fast überall.

## Pfade

Ordner dieses Rechners stehen nie im Repo. `<game folder>` und `<games folder>` in Doku und Beispielen stehen für sie. Build, Hook und Skripte lesen `STTA_GAME_DIR` (Ziel von `cmake --install`, `tools/run.ps1`) und `RESTTA_DATA` (Spieldaten für Tests und Autopilot) aus der Umgebung oder aus der nicht eingecheckten Datei `.local/paths.env` (Zeilen `NAME=Ordner`, `tools/local-path.ps1`; ein Worktree liest die des Hauptordners). Ohne sie: nichts wird installiert, Autopilot und Datentests werden mit Meldung übersprungen.

- Grundlage (nur lesen): `../stta-community-patch`
  - `docs/`: Ursachen, Adressen, Hashes
  - `work/ghidra/<stand>_<modul>.gpr`: die sechs Ghidra-Projekte der Patch-Arbeit (nur mit `-readOnly` öffnen)
  - `work/v1.0`, `work/v1.1`, `work/nvidia`: die Exes und DLLs
- Ghidra 12.1.4: `<ghidra>/support/analyzeHeadless.bat`
- Ghidra 12.1.4 lehnt Projektpfade mit einem Element ab, das mit `.` beginnt ("Path element starting with '.' is not permitted").
- Rohausgaben und Logs der Skripte: `work/raw/`, `work/logs/` (gitignored)
- Funktionsliste: `tools/inventory.py` mit `tools/ExportFunctionList.java` (liest `../re-stta-ghidra`)
- Symbole: `symbols/<stand>-<modul>.txt` (+ `-fid.txt`, `-code.txt` aus dem Code)
- Nachbau: `src/launcher` (stta.exe), `src/re` (stta-re.dll, Nachbauten in `src/re/game`), `tests/`, `tools/`. Rund 80 % der Funktionen sind als C++ nachgebaut, der Rest läuft aus der Exe des Spielers (RST-4031)
- Fortschritt: `progress/<stand>-<modul>-functions.csv` (`tools/inventory.py`), `docs/fortschritt.md`
- Doku je Subsystem: `docs/`

## Nachbau bauen und im Spiel testen

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32   # einmalig
cmake --build build --config Release && build/Release/re_tests.exe
pwsh tools/setup_d3d.ps1                                  # einmalig: Original-D3D.dll als D3D_orig.dll sichern
uv run --no-project python -I tools/gen_locale_extra.py   # einmalig: fehlende Menütexte aus den Exes 1.0/1.1 (docs/locale.md)
uv run --no-project python -I tools/gen_d3d_def.py        # nach jeder Änderung an // EXPORT in src/d3d
cmake --install build --config Release                    # stta.exe, stta-re.dll, eigene D3D.dll in das Installationsziel; ein lokales Nachziehskript unter .local/ läuft danach, wenn vorhanden
<installationsziel>/stta.exe --make-image                # nach jedem Install: stta-image.bin und stta-d3d-image.bin passend zu stta-re.dll und D3D.dll
pwsh tools/run.ps1 -Name <name> -Shots '10,16' -Close     # Spiel über stta.exe im Hintergrund (kein Fokusklau), Screenshots, Logs; im eigenen Image, wenn stta-image.bin da ist (-Hook: Original-Exe)
pwsh tools/run.ps1 -Name <name> -Focus ...                # nur für Klicktests über einen Bildschirmwechsel (nimmt den Fokus)
pwsh tools/run.ps1 -Name <name>-orig -Off all             # Gegenprobe: alle Nachbauten aus
```

Setup für Spieler: `build/src/setup/Release/restta-setup.exe` (baut mit, installiert die Engine; Payload und Tests in `docs/installer.md`). Nur an Kopien testen (`<games folder>/restta-inst11`), nie an `fresh10`/`fresh11` oder Ordnern der Community-Patch-Arbeit.

- Testordner des Nachbaus `<game folder>`: Kopie von `nvidia-dgv` (Nvidia-Stand mit dgVoodoo im Fenster) ohne die `dinput.dll` des Community-Patches. Andere Ordner unter `<games folder>` gehören der Community-Patch-Arbeit, nicht anfassen.
- ISO nur für die Gegenprobe (`-Off`, `-Original`) nötig, der Nachbau startet seit #3247 ohne CD (CD-Prüfung `0x4012b0`): `Mount-DiskImage (Resolve-Path ../stta-community-patch/work/src/troopers.iso)`. Registry-Werte sind gesetzt (stta-community-patch/tools/set-registry.ps1, nur lesen und nutzen).
- `stta-re.log` im Spielordner: welche Funktionen ersetzt wurden. Ohne Mausfix des Community-Patches ist der Spielcursor im Fenster unbrauchbar; für Screenshots reicht das.
- Screenshots nach `~/.claude/screenshots/re-stta/`, nie löschen.

## Rezept: eine Funktion nachbauen

1. Auswahl: `progress/nvidia-StarshipTroopers-functions.csv` (Adresse, Byte, Name, Aufrufer, aufgerufene Funktionen). Subsystemweise vorgehen, Blätter (Funktionen ohne nicht nachgebaute Aufrufe) zuerst: `uv run --no-project python -I tools/progress.py --blaetter 30` zeigt sie, zuerst die mit den meisten nachgebauten Aufrufern.
2. Lesen: in `re-stta-ghidra` `uv run tools/ghidra.py find 0xADRESSE`, neue Namen und Funde dort zurückschreiben. `find` zeigt Disassembly, Decompilat, Aufrufer und Callees; `ghidra/dump.py <adresse>` in Quellkommentaren meint diesen Aufruf. Strings im `.data` per Disassembly-Kommentar oder Ghidra.
3. Schreiben in `src/re/game/<subsystem>.cpp`: `// FUNCTION: STTA 0xADRESSE`, Funktion mit identischer Aufrufkonvention, `RE_HOOK(0xADRESSE, name, "erste 6 bis 12 Bytes")`. Originale Helfer als `auto* const name = re::orig<Signatur>(0x...)`, Globals als `T& g_name = re::global<T>(0x...)`, damit `tools/progress.py` die Namen findet.
4. Prüfen: Build, `re_tests`, `tools/run.ps1` (Log: "ersetzt", Spiel kommt bis zum betroffenen Bildschirm), Gegenprobe mit `-Off <name>`. Reine Rechenlogik in einen Header und in `tests/tests.cpp` testen.
5. Abschließen: `uv run --no-project python -I tools/progress.py` (schreibt `symbols/...-code.txt`, `docs/fortschritt.md`, Verlauf, Kurve und README-Status, meldet Widersprüche), neue Namen mit `tools/ghidra.py name` nach `re-stta-ghidra`, dann `tools/inventory.py`, Subsystem-Doku in `docs/<subsystem>.md` ergänzen, committen.

## Symbolformat

Eine Zeile pro Symbol, `Name 0xADRESSE f|l` (f = Funktion, l = Stelle/Variable), nach Adresse sortiert, keine Kommentare, keine Leerzeilen. Je Stand und Modul zwei Dateien:

- `symbols/<stand>-<modul>.txt`: belegt. Namen aus der Datei selbst (Exporte, `entry`, Ressourcen, von Ghidra entmangelte Exportnamen) und von Hand vergebene Namen. Import als `USER_DEFINED`.
- `symbols/<stand>-<modul>-fid.txt`: Bibliotheksfunktionen (MSVC-CRT), die Ghidras Function ID per Hash zugeordnet hat. Starkes Indiz, kein Beleg aus der Datei, darum getrennt. Import als `ANALYSIS`.

Die Listen sind ein Abzug aus der Zeit des Nachbaus; neue Namen stehen nur noch in `re-stta-ghidra`. `-code.txt` erzeugt `tools/progress.py` aus dem Code, `-fid.txt` liest es für den CRT-Anteil.

## Regeln

- Basisbranch `master`, direkt darauf arbeiten, gerade History ohne Merge-Commits. Nur eigene Dateien per Pfad committen (`git add <pfade>`, nie `-A` oder `.`). Pushen ist die Auslieferung, ein Deploy gibt es nicht. Öffentlich heißt: nichts einchecken, was nicht jeder sehen darf (auch keine Rechnernamen, lokalen Pfade, internen Adressen; Lokales gehört in `CLAUDE.local.md` oder `.local/`), Spieltexte nur als kurze Belege.
- Gemeinsamer Code: anvil (`github.com/maluramichael/anvil`), per FetchContent auf festem Tag in `cmake/anvil.cmake`, nie auf master und nie im Projekt geändert (Änderungen gehören nach anvil). Tag heben: `uv run --no-project python -I tools/anvil_bump.py --to <tag> --cmd "pwsh -File tools/check.ps1 -Full"` (Tag bewusst wählen: v0.5.0 ist fehlerhaft getaggt, ohne den Fix der Mausumrechnung; bei Menü-Änderungen F10 mit `restta_menushot --internal-menu <Reiter>` ansehen); lokal gegen einen Checkout: `-DFETCHCONTENT_SOURCE_DIR_ANVIL=<pfad>`.
- Fortschritt bei jedem Push: `tools/progress.py` schreibt `progress/verlauf.csv`, `docs/fortschritt.svg` und den Statusblock der README. Der Hook `.githooks/pre-push` lässt einen Push mit veraltetem Stand nicht durch (einschalten je Klon: `git config core.hooksPath .githooks`). Meldet er "Fortschritt veraltet": die genannten Dateien committen, erneut pushen.
- On a Mac: `docs/macos.md` (build, tests, autopilot, what the hook checks there, what needs Windows). `tools/check.sh` takes the place of `tools/check.ps1`.
- Sauberer Code (Handbuch 35): `uv run --no-project python -I tools/sauber.py` listet Funde mit Auftrag (Schichten aus `docs/architecture.md`, `src/*/game/` ausgenommen), der Pre-Push ruft `--gate` (Sperrklinke gegen `.sauber-basis.json`, Zahlen dürfen nur sinken; Basis erneuern mit `--update` nach Abbau, in eigenem Commit). Selbsttest: `uv run --no-project python -m unittest tools/test_sauber.py`. `RE_CHECK_SKIP=1` überspringt check.ps1 und das Gate, die CI holt das Gate nicht nach.
- Mods: nur noch die der Engine (`docs/modding.md`, Test `mods: Schnittstelle`). Die Schnittstelle des Nachbaus endete mit 0.4.0. Setup und Deinstallation löschen nie Dateien, die nicht im eigenen Manifest stehen (`FederationWar/`).
- README und `docs/modding.md` englisch (GitHub), alles andere in `docs/` bleibt deutsch.
- Nie einchecken: Spieldateien, Exes, DLLs, Speicherabbilder, Ghidra-Projektordner (`*.gpr`, `*.rep`), Zugangsdaten. `.gitignore` deckt das ab, vor jedem Commit `git status` prüfen.
- Fremden Code nur lesen, nichts kopieren. Belegt und vermutet immer trennen; nur Belegtes kommt in `symbols/`.
- Andere Repos nur lesen. In `stta-community-patch` arbeiten andere Sessions: dort nichts ändern, die Ghidra-Projekte in `work/ghidra/` nur mit `-readOnly` öffnen.
- Doku: Index `docs/README.md` (neue Datei dort eintragen), ein Thema je Datei, höchstens etwa 300 Zeilen (sonst Index-Datei plus Teile im gleichnamigen Unterordner), abgeschlossene Protokolle nach `docs/archiv/`.
- Ergebnisse je Subsystem als Markdown in `docs/` (Deutsch, echte Umlaute, keine Em-Dashes), jede Aussage mit Adresse und Beleg.
- Python nur über `uv run --no-project python -I`.


## graphify

This project has a knowledge graph at graphify-out/ with god nodes, community structure, and cross-file relationships.

Rules:
- For codebase questions, first run `graphify query "<question>"` when graphify-out/graph.json exists. Use `graphify path "<A>" "<B>"` for relationships and `graphify explain "<concept>"` for focused concepts. These return a scoped subgraph, usually much smaller than GRAPH_REPORT.md or raw grep output.
- If graphify-out/wiki/index.md exists, use it for broad navigation instead of raw source browsing.
- Read graphify-out/GRAPH_REPORT.md only for broad architecture review or when query/path/explain do not surface enough context.
- After modifying code, run `graphify update .` to keep the graph current (AST-only, no API cost).
