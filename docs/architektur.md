# Architektur des Nachbaus (Stand 28.11.2026)

## Ziel

1. Eine lauffähige `stta.exe` aus eigenem Code, die das Spiel mit den Assets einer vorhandenen Installation startet. Ausgeliefert werden weder Assets noch Original-Exe noch fremde DLLs; der Spieler bringt seine Installation mit (Prüfung per SHA256).
2. Ein vollständig benanntes Ghidra-Projekt (`work/ghidra/re-stta.gpr`), das sich jederzeit per Skript aus dem Repo neu bauen lässt.

## Weg: Funktion für Funktion im laufenden Spiel ersetzen

Die Original-Exe hat keine Relocations und muss bei `0x400000` liegen. Deshalb läuft unser Code im Prozess der Original-Exe, bis nichts Originales mehr übrig ist:

- **`stta.exe` (src/launcher):** startet `StarshipTroopers.exe` angehalten, biegt den Einsprungpunkt (`0x54eb3a`) auf einen Stub um, der `stta-re.dll` lädt, die Originalbytes zurückschreibt und weiterspringt. Am Einsprungpunkt hat der Windows-Loader alle Importe aufgelöst, Spielcode lief noch nicht.
- **`stta-re.dll` (src/re):** ersetzt Originalfunktionen per 5-Byte-`JMP` auf den Nachbau (`RE_HOOK`), nur wenn die erwarteten Bytes am Original stimmen. Nachbauten rufen noch nicht nachgebaute Originalfunktionen über `re::orig<Signatur>(adresse)` und lesen Globals über `re::global<Typ>(adresse)`.
- **Gegenprobe:** `STTA_RE_OFF=all` (oder eine Komma-Liste von Funktionsnamen) lässt das Original laufen. Jede Änderung wird im echten Spiel geprüft (`tools/run.ps1`).
- **Endspiel:** Sind alle Funktionen der Exe nachgebaut, braucht der Launcher die Original-Exe nicht mehr; der Code wird als eigenständige Exe gelinkt. Für `D3D.dll` gibt es einen eigenen Weg (eigene DLL mit denselben `SPPD_*`-Exporten, später eine heutige Grafik-API). Achtung: Unter dgVoodoo wird `D3D.dll` verschoben geladen (`0x1340000` statt `0x10000000`, stta-community-patch/docs/testaufbau.md), Hooks in der DLL müssen relativ zur Ladeadresse rechnen.

Nicht gewählt: Matching-Decomp (byte-gleiches Rekompilat mit MSVC 6). Das wäre genauer, aber um ein Vielfaches teurer und für das Ziel nicht nötig. Einzelne schwierige Funktionen lassen sich trotzdem gegen MSVC 6 abgleichen (decomp.me bietet msvc6.0 bis 6.6).

## Regeln für Nachbauten

- Gleiche Aufrufkonvention und Signatur wie das Original (`__cdecl`, `__stdcall`, `__thiscall` aus dem Disassembly ablesen: `ret` vs. `ret N`, `ecx` als `this`).
- Speicher, den das Original freigibt, über die Original-Allokatoren holen (`heap_alloc`, CRT der Exe), nie über unsere CRT, solange gemischt wird. Ebenso Dateien (`FILE*` der Original-CRT).
- Strukturen mit `static_assert(sizeof(...))` und Offset-Kommentaren absichern.
- Gleitkomma in float rechnen, nicht in double: D3D7 stellt die x87-FPU des Hauptthreads auf 24 Bit Mantisse (Steuerwort `0x007f`, per Trace im Spiel gemessen am 28.11.2026), jede FPU-Operation des Originals rundet also auf float. Mit double gerechnete Frame-Zeiten haben den Ablauf geändert (Optionsmenü blieb schwarz, `frame_stats_update` `0x533d10`). Der Nachbau läuft mit SSE2, dort ist float-Arithmetik genau diese Rundung.
- Bewusste Abweichungen (Fehlerbehebungen) im Kommentar mit `ABWEICHUNG` markieren und begründen.
- Jede Funktion bekommt über sich `// FUNCTION: STTA 0xADRESSE` (reccmp-Syntax) und unter sich `RE_HOOK(0xADRESSE, name, "erste Bytes")`. `tools/progress.py --check` prüft beides.

## Vorbilder (Recherche 28.11.2026, Seiten gelesen)

| Projekt | Was wir übernehmen |
|---|---|
| [gta-reversed](https://github.com/gta-reversed/gta-reversed) (GTA SA) | Gleiches Muster: DLL in der Original-Exe, Hook-Registrierung je Modul, Hooks umschaltbar, Export des Stands |
| [isledecomp/reccmp](https://github.com/isledecomp/reccmp) (LEGO Island) | Annotationssyntax `// FUNCTION: STTA 0x...`; später Ghidra-Import von Namen und Typen aus unserem Build (`reccmp-ghidra-import`, braucht PDB) |
| [OpenRCT2](https://github.com/OpenRCT2/OpenRCT2/tree/643db7ae01) (Anfang 2014) | Zugriff auf Original-Globals über Adresse, bis das Subsystem portiert ist; in gut 2 Jahren war alles ersetzt |
| [OpenBarnyard](https://github.com/InfiniteC0re/OpenBarnyard), [OpenJPOG](https://github.com/AdventureT/OpenJPOG) (Blue Tongue, TOSHI) | Fortschritt aus einer Ghidra-Funktionsliste (CSV) gegen Marker im Code; Nachfolge-Engine desselben Studios, Formate teils verwandt (`.ppm`) |
| [ghidra-delinker-extension](https://github.com/boricj/ghidra-delinker-extension) | Möglicher Notausgang am Ende: Restfunktionen als COFF-Objekte exportieren und mitlinken (experimentell, ungetestet) |

Rechtliches: re3/reVC wurden per DMCA gesperrt. Wir liefern nur eigenen Code, keine Assets und keine Originaldateien; das Repo ist privat.
