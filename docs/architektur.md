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

## Plan: eigenständige stta.exe ohne Original-Image (#3175, Stand 30.11.2026)

Ausgangslage: Alle 3439 Funktionen der Exe sind per `RE_HOOK` ersetzt (`docs/frame.md`, Welle X), von der D3D.dll 507 von 575 (`docs/renderer.md`). Das Spiel läuft aber weiter im Prozess der Original-Exe bzw. mit `D3D_orig.dll`. Ziel der Karte: Das Spiel läuft mit `stta.exe` bis in eine Mission, ohne `StarshipTroopers.exe` und ohne `D3D_orig.dll` im Ordner.

### Feste Bedingung: das Adresslayout bleibt

Der Nachbau setzt Daten und Einsprünge an den Originaladressen voraus: 13132 verschiedene absolute Adressen im naked asm, 1136 `re::global`, 1401 `re::orig`, Aufrufe über die IAT (`call dword ptr ds:[0x55c...]`), Vtables und Funktionszeiger in `.data`. Darum wird nichts verschoben. `stta.exe` baut selbst ein Image an der Originaladresse:

- `0x400000` bis `0x871000` reservieren, bevor irgendetwas anderes den Bereich belegt (Messung zuerst, siehe Schritt 2).
- `.text` (`0x401000` bis `0x55bcac`): INT3, an jeder `RE_HOOK`-Adresse der JMP auf den Nachbau (dieselbe Liste wie heute in `install_all`).
- `.rdata` (`0x55c000`, 0x3b72 Byte) und `.data` (`0x560000`, 0x52000 Byte belegt, Rest bis 0x30b2f8 BSS) an der Originaladresse, BSS genullt.
- IAT bei `0x55c000` selbst befüllt: 175 Importe aus 11 DLLs (fmod.dll 39, KERNEL32 81, USER32 37, ADVAPI32 6, RPCRT4 4, ole32 3, je einer aus GDI32, WINMM, D3D.dll, DINPUT, SHLWAPI) per `LoadLibrary`/`GetProcAddress`.
- Danach `crt_entry_54eb3a` rufen, wie heute der Einsprungpunkt.

### Woher die Startwerte kommen

Die Karte sagt "Werte aus der Exe lesen und als eigene Definitionen anlegen". Dem stehen zwei Regeln entgegen: Das Repo ist öffentlich (CLAUDE.md: Spieltexte nur als kurze Belege), und `stta.exe` soll weitergebbar sein, der Spieler bringt seine Installation mit (Abschnitt "Ziel"). 328 KB Startwerte aus `.data` (Texte, Tabellen, Vtables) gehören darum weder ins Repo noch in die gebaute `stta.exe`.

Entscheidung: Ein Einrichtungsschritt wie `tools/setup_d3d.ps1` liest die Startwerte aus der vorhandenen Installation (SHA256-Prüfung der Nvidia-Exe und -DLL) und legt sie als `stta-image.bin` in den Spielordner (`.rdata`, `.data`, `.rsrc`, Importliste, für die DLL zusätzlich die Relocation-Tabelle). Zur Laufzeit braucht das Spiel dann weder Exe noch Original-DLL. Eigene Definitionen ersetzen die Startwerte Global für Global, wo es kein Spielinhalt ist (Konstanten, CRT-Tabellen, Vtables aus eigenen Funktionen); ein Zähler in `tools/progress.py` zeigt, wie viele Byte noch aus `stta-image.bin` kommen. Das weicht vom Kartentext ab und steht so im Kartenkommentar.

### Schritte

1. **Bestandsaufnahme: welcher Originalcode noch läuft.** Erledigt am 30.11. (`work/x_inventory.txt`): 469 Funktionen fehlten in der Ghidra-Liste (`docs/frame.md`, Nachtrag zu Welle X), sie werden wie bisher nachgebaut. Ohne Original-Image fehlen außerdem:
   - Filter- und `__except`-Blöcke, auf die Scope-Tabellen zeigen (`0x55ca30` in `entry`, `0x55cba8`, `0x55cbc0`, `0x55d038`, `0x55e940`); in Welle X laufen sie bewusst im Original.
   - Das `RtlUnwind`-Ziel `0x554380`, der Handler `0x554388` zwischen zwei Funktionen, der Endsprung von `0x550c50` auf `0x550c12`; in der D3D.dll der Sprung von `0x1001c450` in den Rumpf ab `0x1001c470`.
   - 371 Codeadressen in `src/re/game`, die keine Hook-Adresse sind (`work/x_textrefs.txt`, Stand 30.11.): Rückrufe auf Funktionen, die Ghidra nicht als eigene Funktion kennt (z.B. `0x4025f0`), Datentabellen im Codeabschnitt (z.B. Bytetabelle `0x421264`), zufällige Konstanten.
   - In den Daten 15 Zeiger auf Funktionsanfänge und rund 250 Werte, die mitten in Funktionen zeigen (`.rdata` 73, `.data` 177), noch nicht eingeteilt.
   Ergebnis: Liste je Adresse mit Art und Lösung (eigene Funktion in Ghidra anlegen und nachbauen, Datentabelle in `stta-image.bin` bzw. als Definition, Sprungziel als JMP-Stub im Image).
2. **Laufzeitprobe, noch mit Original-Exe:** Schalter `STTA_RE_STRICT=1` füllt nach `install_all` alle übrigen Bytes von `.text` mit INT3, ein Vectored Exception Handler loggt die Adresse. Läuft damit eine Mission, ist belegt, dass im Missionslauf kein Originalcode mehr läuft. Ausnahmepfade deckt nur Schritt 1 ab.
3. **Bereich reservieren, gemessen:** Kandidat ist das vorhandene Launcher-Muster. Eine kleine Wirts-Exe mit fester hoher Basis ohne ASLR wird angehalten gestartet, `0x400000` bis `0x871000` per `VirtualAllocEx` belegt und mit `VirtualQueryEx` geprüft, 20 Starts. Erst danach das Image bauen.
   Erledigt am 30.11. mit `tools/reserve_probe.cpp` (Ziel `reserve_probe`, Basis `0x20000000`, `/DYNAMICBASE:NO /FIXED`): Build-Rechner, Windows 11, 32-Bit-Prozess unter WOW64, 20 von 20 Durchgängen. Beim angehaltenen Start ist im ganzen Bereich keine Region belegt (`VirtualQueryEx`), `VirtualAllocEx(MEM_RESERVE)` liefert genau `0x400000`, das fortgesetzte Kind committet den Bereich selbst und liest Anfang und Ende zurück. Damit trägt das Launcher-Muster: Der Starter reserviert vor dem Fortsetzen, Lader und Heap des Kinds weichen danach von selbst aus. Nicht gemessen: Windows XP bis 8 (re-stta läuft ohnehin erst ab Vista, `docs/installer.md`).
4. **Modulidentität:** Im eigenen Image liefert `GetModuleHandleA(NULL)` den Wirt, nicht `0x400000`. Stellen einzeln entscheiden: hInstance für Fensterklasse und `Load*`-Ressourcen, `GetModuleFileNameA(NULL)` (Spielordner), das Lesen des PE-Kopfs (`0x554196` Linker-Version, `0x5541c3` Heap-Wahl), die CD-Prüfung `0x4012b0`. Ressourcen (`.rsrc`, 0x43d8 Byte) aus `stta-image.bin` oder als eigene, je nach Inhalt.
   Entschieden am 30.11.:
   - hInstance bleibt im eigenen Image der Wirt: Der selbst befüllte IAT-Eintrag `GetModuleHandleA` (`0x55c038`) liefert für `NULL` das echte Modul des Wirts und reicht Namen weiter (`0x550c50` fragt `"KERNEL32"`). `RegisterClassExA`, `CreateWindowExA` und `DirectInputCreateEx` (`input_setup.cpp`) bekommen so ein vom Lader geführtes Modul.
   - Ressourcen holt das Spiel an diesen Stellen über hInstance: `LoadStringA` 1 und 2 und `LoadIconA` 0x90 in `create_main_window` (`0x401fe0`), `LoadStringA` 1 in `0x485b40` und `0x485d00`, `LoadStringA` und `DialogBoxParamA` 0x94 in `0x486a00`, `DialogBoxParamA` 0x93 in `0x485260`, 0x91 in `0x486130`, 0x92 in `0x4852b0` und `0x486430`. Alle laufen jetzt über `re::resource_module()` (`src/re/hook.cpp`): im Hook-Betrieb hInstance der Exe (`0x5bc838`), im Image-Betrieb `stta-image.bin` als Datendatei-Modul (`LoadLibraryExA` mit `LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE`). Darum bleibt `stta-image.bin` eine gültige PE-Datei.
   - `GetModuleFileNameA(NULL)` (`0x531f90` btlog-Pfad, argv[0] in `crt_rest_1.cpp`, `0x5541c3`, `crt_55b.cpp`): Der Wirt liegt in beiden Aufbauten im Spielordner (`restta/stta.exe`, beim Spieler `StarshipTroopers.exe`), nur argv[0] trägt einen anderen Namen. Keine Änderung.
   - PE-Kopf (`0x554196` Linker-Version): `0x5541c3` gibt unter NT ab Version 5 vorher 1 zurück, der Kopf wird nie gelesen; selbst dann ergäbe Linker 14 des Wirts wie Linker 6 den Wert 3. Keine Änderung.
   - CD-Prüfung `0x4012b0`: liest nur Laufwerksbezeichnungen, kein Modulbezug.
   Geprüft im Hook-Betrieb: Hauptmenü nach 12 s, Gegenprobe `-Off all`, `check_hooks.py`.
   **Image-Betrieb, Stand 30.11. (seit dem Abend Standard, siehe unten):**
   - `stta.exe --make-image` ruft `re_make_image` in `stta-re.dll` (`src/re/image.cpp`): Nvidia-Exe lesen (SHA256 `e0a4c8ad...`), die Rümpfe aller 3940 per `RE_HOOK` ersetzten Funktionen mit 0xCC füllen (Bereiche aus `src/re/bodies.inc`, erzeugt von `ghidra/inventory.py`), Ergebnis als `stta-image.bin` in den Spielordner. Gelöscht werden 1 364 327 Byte, also alles, was `tools/progress.py` als nachgebaut zählt. Übrig bleiben Kopf, `.rdata`, `.data`, `.rsrc` und die Lücken in `.text`. Die Datei bleibt eine gültige PE-Datei.
   - Mit `STTA_IMAGE=1` startet `stta.exe` sich selbst als Wirt (`STTA_HOST=1`) angehalten, reserviert `0x400000..0x871000` und setzt fort. Der Wirt lädt `stta-re.dll`, `re_image_start` legt das Image an (Kopf und Abschnitte, BSS genullt), löst die 175 Importe selbst auf, trägt `stta-image.bin` als Ressourcen-Modul ein, setzt die Hooks ohne Bytevergleich (`install_all(..., true)`) und einen Vectored Exception Handler, der jedes ausgeführte 0xCC in `.text` mit Adresse loggt und den Prozess beendet. Danach springt der Wirt in `0x54eb3a`. `DllMain` setzt Hooks nur noch, wenn das Hauptmodul bei `0x400000` liegt.
   - `stta.exe` liegt dafür fest bei `0x20000000` (`/BASE /DYNAMICBASE:NO /FIXED`), ohne DEP und SafeSEH wie die Original-Exe, und ohne Manifest. Das Manifest war die einzige Hürde bis zum Menü: Das Spiel öffnet `HKLM\software\BTS\SPPD\v1.00.000\Display\General` mit Schreibrechten (`0x5318b0`), die Werte liegen beim Spieler im VirtualStore. Mit `requestedExecutionLevel` schaltet Windows die Registry-Virtualisierung ab, `0x5318b0` scheitert, `driver_open` gibt auf und das Spiel zeigt "Reinstall Required" (`0x401e50`).
   - Ergebnis auf dem Build-Rechner: Hauptmenü nach 12 s, Trainingseinsatz mit `-Mission` bei 95 s erreicht, kein 0xCC ausgeführt, einzige Ausnahme 0x406d1388 (Thread-Name des Systems). Screenshots `w27-image-20s.png`, `w27-image-mission-95s.png`. Hook-Betrieb und Gegenprobe `-Off all` laufen mit dem neuen Starter unverändert.
   - Ordner ohne Original-Exe (30.11.): Kopie `D:/Games/stta/restta-img` ohne `StarshipTroopers.exe` und `StarshipTroopers.orig.exe`, mit `stta-image.bin`. `tools/run.ps1 -Dir D:/Games/stta/restta-img -Image -Mission`: Trainingseinsatz bei 95 s (`w27-noexe-image-95s.png`), kein 0xCC ausgeführt. Der Hook-Betrieb meldet dort erwartungsgemäß die fehlende Exe. `D3D_orig.dll` liegt noch im Ordner (Schritt 5).
   - Image-Betrieb ist Standard (30.11.): `stta.exe` startet das Image, sobald `stta-image.bin` im Spielordner liegt. Hook-Betrieb erzwingen `STTA_IMAGE=0`, `STTA_RE_OFF` und `STTA_RE_POISON` (beide brauchen den Originalcode, `re_image_start` setzt alle Hooks). Regel als `launcher::use_image` in `src/launcher/mode.h`, Test in `tests/tests.cpp`. `tools/run.ps1` setzt mit `-Off`, `-Poison` und `-Hook` von selbst `STTA_IMAGE=0`.
   - Rückfall: Lässt sich `0x400000..0x871000` im Wirt nicht reservieren oder endet der Wirt mit `0xDEAD0002` (`re_image_start` gescheitert, noch kein Spielcode gelaufen), startet `stta.exe` den Hook-Betrieb über die Original-Exe und hebt das Log des Versuchs als `stta-re-image.log` auf. Das ist das Netz für Systeme, auf denen das Image nicht anläuft. `re_image_start` lädt das Ressourcen-Modul unter XP nur mit `LOAD_LIBRARY_AS_DATAFILE` (`LOAD_LIBRARY_AS_IMAGE_RESOURCE` gibt es erst ab Vista). Falle beim ersten Entwurf: Ein Sentinel `-1` im Exitcode löste den Rückfall auch aus, wenn `run.ps1` den Wirt hart beendet (Exitcode `0xFFFFFFFF`), danach lief eine zweite Spielinstanz im Hook-Betrieb.
   - Setup (30.11., `src/setup/setup.c`, `make_image`): Nach dem Einspielen trägt es `N stta-image.bin` in `sttafix-backup\files.txt` ein und ruft den installierten Starter mit `--make-image` auf. Die Deinstallation löscht das Image so mit, jede Neuinstallation (Aktualisierung) erzeugt ein Image passend zur neuen `stta-re.dll`. Scheitert der Schritt, meldet das Setup es und das Spiel startet über die Original-Exe. Geprüft an `restta-inst11`: Neuinstallation Rückgabe 0, "Prepared stta-image.bin.", Trainingseinsatz bei 95 s über den installierten Starter im Image (`w28-inst11-image-95s.png`), Deinstallation entfernt das Image und stellt die 1.1-Exe her (`9681f204...`).
   - Entwicklungsordner: `cmake --install` ersetzt `stta-re.dll`, nicht `stta-image.bin`. Nach einem Install `stta.exe --make-image` im Testordner ausführen (CLAUDE.md), sonst trifft ein entfernter Hook auf 0xCC (Exitcode `0xDEAD0003`, Adresse im Log).
   - XP (30.11., XP-Testrechner, XP SP3): `reserve_probe.exe 20` (jetzt mit `xp_thunks` und Subsystem 5.01 gelinkt, `check_xp.py` ok) meldet 20 von 20 Durchgängen ok, der Bereich `0x400000..0x871000` ist im angehaltenen Kind leer und lässt sich reservieren, committen und beschreiben, wie auf dem Build-Rechner. Ein ganzer Spiellauf im Image unter XP steht noch aus (der Desktop vom XP-Testrechner war für Spieltests bisher gesperrt, siehe `docs/installer.md`).
   - Offen: Schritt 5 (D3D.dll).
5. **D3D.dll:** dasselbe Schema relativ zu delta. Unsere `D3D.dll` legt ein Image der Original-DLL an beliebiger Adresse an (JMP-Stubs an jeder `D3D_HOOK`-Adresse, `.rdata`/`.data` aus `stta-image.bin`, Zeiger in den Daten per Relocation-Tabelle um delta verschoben, IAT selbst befüllt). Die Zellen funktionieren unverändert. Weil im eigenständigen Betrieb vor unserem Code nichts läuft, gilt das Argument aus Welle X dann auch für die 68 D3D-Reste (Startcode, Heap, SEH): 1:1 als naked asm mit Zellen, `_CRT_INIT`-Nachbau als Initialisierung. Die Exporte zeigen direkt auf die Nachbauten.
6. **Prüfung:** Testordner ohne `StarshipTroopers.exe` und ohne `D3D_orig.dll`, `stta-image.bin` vorhanden, `tools/run.ps1 -Mission`, Screenshot nach `~/.claude/screenshots/re-stta/`, Gegenprobe mit dem Original-Weg.

## Regeln für Nachbauten

- Gleiche Aufrufkonvention und Signatur wie das Original (`__cdecl`, `__stdcall`, `__thiscall` aus dem Disassembly ablesen: `ret` vs. `ret N`, `ecx` als `this`).
- Speicher, den das Original freigibt, über die Original-Allokatoren holen (`heap_alloc`, CRT der Exe), nie über unsere CRT, solange gemischt wird. Ebenso Dateien (`FILE*` der Original-CRT).
- Strukturen mit `static_assert(sizeof(...))` und Offset-Kommentaren absichern.
- Gleitkomma in float rechnen, nicht in double: D3D7 stellt die x87-FPU des Hauptthreads auf 24 Bit Mantisse (Steuerwort `0x007f`, per Trace im Spiel gemessen am 28.11.2026), jede FPU-Operation des Originals rundet also auf float. Mit double gerechnet weichen die Werte ab (Frame-Zeiten in `frame_stats_update` `0x533d10` per Trace verglichen). Der Nachbau läuft mit SSE2, dort ist float-Arithmetik genau diese Rundung.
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

Rechtliches: re3/reVC wurden per DMCA gesperrt. Wir liefern nur eigenen Code, keine Assets und keine Originaldateien; das Repo ist seit 29.11.2026 öffentlich (GitHub), darum gilt das ohne Ausnahme.
