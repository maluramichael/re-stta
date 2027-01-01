# Subsystem Renderer-Schnittstelle: Exe zu D3D.dll (Nvidia-Stand)

Umgesetzt in `src/re/game/renderer.cpp` (Treiber öffnen, Zugriff auf Anzeige und Funktionstabelle, Install-Option `CDTexture`). Im Spiel geprüft am 28.11.2026: Start, Hauptmenü, sauberes Ende. Beleg: `ghidra/dump.py 0x401500 0x4013e0 0x5351e0 0x402450 0x402460 0x4010f0`.

## Treiber-Architektur ("SPPD")

Die Exe linkt `D3D.dll` nicht fest, sie behandelt sie als austauschbaren Treiber:

1. `driver_enumerate` `0x401500`: `FindFirstFileA("*.dll")` im Arbeitsordner; nur `d3d.dll` (ohne Groß-/Kleinschreibung) wird mit `LoadLibraryExA` geladen und nach `SPPD_DriverInfo`, `SPPD_GUID` und `SPPD_Configure` gefragt. Liefert `SPPD_DriverInfo(puffer, 0x100)` 1, kommt ein Eintrag (0x214 Byte: Dateiname, Beschreibung, GUID) in eine Liste, danach `FreeLibrary`. Die GUID des Treibers geht an den Aufrufer.
2. `driver_open` `0x4013e0` (aus `game_init`): gespeicherte GUID lesen (`0x5318b0`), Treiber suchen, mit `0x531a30` laden, `SPPD_TERRAIN_RenderTerrainData` und `...Setup` per `GetProcAddress` nach `0x5b1890`/`0x5b1894`. Fehlermeldungen: "Unable to find the Blue Tongue D3D driver!", "There was an error loading driver file!", "This driver does not support terrains rendering!".
3. `display_create` `0x5351e0(fenster, modul)` (1108 Byte, noch original): holt 57 Funktionen per `GetProcAddress` in eine Funktionstabelle und legt das Anzeige-Objekt an, gespeichert in `g_display` `0x5b18a4`.
4. Zugriff: `display_get` `0x402450` liefert `g_display`, `renderer_table` `0x402460` liefert `g_display->[+0x74]->[+0x8]`, die Tabelle. Aufrufer u.a. `0x4024e0`, `0x402e80`, `0x403070`, `0x47a190` (über 40 Stellen laut Ghidra).

Die statische Importtabelle der Exe nennt nur `SPPD_GetDefaultMode` (IAT `0x55c01c`). Die Exe ruft die DLL-Funktionen also fast nur über die Tabelle auf. Für einen eigenen Renderer reicht deshalb eine DLL mit denselben Exporten, Hooks in der DLL sind nicht nötig.

## Funktionstabelle

Offsets relativ zum Tabellenanfang, abgeleitet aus den Stack-Offsets in `display_create` (Basis `ESP+0x14`). Bestätigt durch zwei unabhängige Aufrufe: `+0x1c` = `SPPD_Modify` (`game_init` stellt damit das Front End auf 640x480, Argumente `(display, &{w, h}, fenster, 0x83)`) und `+0xa0` = `SPPD_SetL4Path` (`install_option_cdtexture`, Argumente `(display, pfad)`). Die Tabelle beginnt vermutlich mit weiteren Einträgen vor `+0x1c`. Bei `+0xcc` stehen im Disassembly zwei Namen; dort verschiebt ein `PUSH` den Stack, die Zuordnung ist dort unsicher.

| Offset | Funktion |
|---|---|
| `+0x1c` | `SPPD_Modify` |
| `+0x20` | `SPPD_Destroy` |
| `+0x24` | `SPPD_SetBackground` |
| `+0x28` | `SPPD_MaterialTouch` |
| `+0x2c` | `SPPD_MaterialUntouch` |
| `+0x30` | `SPPD_EnableLayer` |
| `+0x34` | `SPPD_DrawIndexedPrimitive` |
| `+0x38` | `SPPD_BeginScene` |
| `+0x3c` | `SPPD_EndScene` |
| `+0x40` | `SPPD_Flush` |
| `+0x44` | `SPPD_FlushNoHud` |
| `+0x48` | `SPPD_FlushAlpha` |
| `+0x4c` | `SPPD_FlushHUD` |
| `+0x50` | `SPPD_PreRender` |
| `+0x54` | `SPPD_PostRender` |
| `+0x58` | `SPPD_ClearScreen` |
| `+0x60` | `SPPD_GetLastErrorString` |
| `+0x64` | `SPPD_VPGet` |
| `+0x68` | `SPPD_VPSet` |
| `+0x6c` | `SPPD_GetRequirements` |
| `+0x74` | `SPPD_SetRenderState` |
| `+0x78` | `SPPD_GetRenderState` |
| `+0x7c` | `SPPD_TextureGetID` |
| `+0x80` | `SPPD_SetTextureComparisonExtensi` |
| `+0x84` | `SPPD_SetTextureReplaceExtension` |
| `+0x88` | `SPPD_EnableTexturePreLoad` |
| `+0x8c` | `SPPD_GetSystemRenderState` |
| `+0x90` | `SPPD_RenderFVFPolygon` |
| `+0x94` | `SPPD_PreCacheCount` |
| `+0x98` | `SPPD_RenderNode` |
| `+0x9c` | `SPPD_SetLowResTextureState` |
| `+0xa0` | `SPPD_SetL4Path` |
| `+0xa4` | `SPPD_UpdateVideoFrame` |
| `+0xa8` | `SPPD_CreateVideoFrame` |
| `+0xac` | `SPPD_DestroyVideoFrame` |
| `+0xb0` | `SPPD_StreamSurfacePlay` |
| `+0xb4` | `SPPD_StreamSurfaceStop` |
| `+0xb8` | `SPPD_StreamSurfaceRestore` |
| `+0xbc` | `SPPD_StreamSurfacePause` |
| `+0xc0` | `SPPD_ForceTextureL2` |
| `+0xc4` | `SPPD_PurgeTextures` |
| `+0xc8` | `SPPD_InitTerrain` |
| `+0xcc` | `SPPD_SetTerrainAmbientColour` |
| `+0xcc` | `SPPD_UninitTerrain` |
| `+0xd8` | `SPPD_RenderFVFPolygonAdditive` |
| `+0xdc` | `SPPD_RenderFVFPolygonLayer` |
| `+0xe0` | `SPPD_RenderFVFPolygonNearBlend` |
| `+0xe4` | `SPPD_PreCacheTextures` |
| `+0xe8` | `SPPD_RenderLineV` |
| `+0xec` | `SPPD_RenderFVFPolygonPhysical` |
| `+0xf0` | `SPPD_RenderFVFPolygonAlpha` |
| `+0xf4` | `SPPD_RenderLine` |
| `+0xf8` | `SPPD_RenderFeatureNode` |
| `+0xfc` | `SPPD_GetDebugInfo` |
| `+0x100` | `SPPD_GetDisplayMode` |
| `+0x104` | `SPPD_DoesSupport32BitTextures` |
| `+0x108` | `SPPD_SetLowResEffectTextureState` |

## Gemeinsame Strukturen

- Terrain-Struktur: Die Exe übergibt sie an `SPPD_InitTerrain`. Im Nvidia-Stand ist sie um 4 Byte größer (Feld `0x1da4` = Knotenanzahl für die Bereichsprüfung), Nvidia-Exe und Nvidia-DLL gehören darum zusammen (stta-community-patch/docs/patches.md).
- `tag_spw_dobjnode`: Parametertyp der sechs `SPPD_RenderNode*`-Exporte (Name aus den gemangelten Exporten), Layout offen.

## Eigene D3D.dll

Stand 28.11.2026: Das CMake-Ziel `d3d` baut eine `D3D.dll` mit allen 74 Exporten des Originals, gleiche Namen und Ordinalzahlen (verglichen mit der Exporttabelle des Originals). Das Spiel läuft damit bis ins Hauptmenü und endet sauber, auch mit `STTA_D3D_OFF=all` (Gegenprobe).

- **Eigene Exporte** stehen in `src/d3d/d3d.cpp` mit `// EXPORT: name`: `SPPD_GUID` (Datum, `{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}`), `SPPD_DriverInfo` (Text "Direct3D-DX7 (v1.000.00a)", im Original String-Ressource 1), `SPPD_GetRequirements` (fest `0x3bc`).
- **Alle übrigen** sind Sprung-Thunks aus `src/d3d/forward.cpp`. Beim ersten Aufruf laden sie `D3D_orig.dll` (die umbenannte Original-DLL), lösen alle Zeiger auf und springen ins Original. Register und Stapel bleiben unberührt.
- `tools/gen_d3d_def.py` erzeugt `d3d.def` und `forward.cpp` aus der Exporttabelle des Originals und den `// EXPORT`-Markern. Gründe für die Bauweise:
  - Echte DEF-Weiterleitungen (`name=D3D_orig.name`) löst der x86-Linker für undekorierte Namen nicht auf (LNK2001, auch im Minimalbeispiel).
  - Ein Alias auf gemangelte Namen wird in DEF-Datei und `/EXPORT` am `@` abgeschnitten. Die sechs `SPPD_RenderNode*`-Thunks haben deshalb ihre echte C++-Signatur (`void __cdecl f(tag_spw_dobjnode*, float*[, unsigned long])`).
- Einrichtung: `uv run --no-project python -I tools/setup_d3d.py` prüft die Original-DLL im Testordner (SHA256), sichert sie als `D3D.dll.original` und legt sie als `D3D_orig.dll` ab. Die CMake-Installation bricht ab, wenn `D3D_orig.dll` fehlt.

### C++-Fassungen in der Original-DLL (D3D_HOOK)

Stand 30.11.2026: 573 von 575 Funktionen der Original-DLL laufen als eigener Code (`src/d3d/game`, Bauweise in `src/d3d/hook.h`, Prüfung `tools/check_d3d_hooks.py`).

- Seit 30.11. (#3175 Schritt 5) legt unsere `D3D.dll` die Original-DLL selbst an, wenn `stta-d3d-image.bin` da ist (`src/d3d/hook.cpp`, `map_dll`, Ablauf und Wahl in `docs/architektur.md`, Schritt 5). Ohne Image, mit `STTA_IMAGE=0` oder `STTA_D3D_OFF` lädt sie `D3D_orig.dll` wie vorher per `LoadLibraryA`, damit Hook-Betrieb und Gegenproben auch unter XP auf dem geprüften Weg bleiben. Erste Fassung (5a, `4a3624c`) legte auch `D3D_orig.dll` selbst an: Abschnitte kopieren, Relocations um delta, Importe auflösen, dann wie vorher erst den Startcode der DLL (`entry` `0x100185c3` mit `DLL_PROCESS_ATTACH`), danach die Hooks. Am Ende ruft unser `DllMain` den Startcode mit `DLL_PROCESS_DETACH` statt `FreeLibrary`. Exporte der Original-DLL holt `d3d::orig_export` aus der Exporttabelle (`GetProcAddress` kennt das Modul nicht), auch in den erzeugten Sprung-Thunks (`tools/gen_d3d_def.py`). Belege: TLS-Verzeichnis leer, `_CRT_INIT` `0x1001850b` behandelt nur `reason` 0 und 1 (single-threaded CRT, Thread-Meldungen fehlen ohne Folgen), hInstance (`0x10037ee8`, gesetzt von `DllMain` `0x10003ed0`) lesen nur `SPPD_Configure` (Dialoge `0x65` bis `0x69`) und `SPPD_DriverInfo`; `FindResourceA(basis, 0x65, RT_DIALOG)` findet den Dialog auch in der selbst angelegten DLL (Log). Geprüft auf dem Build-Rechner: Image- und Hook-Betrieb bis in den Trainingseinsatz, die DLL lag dabei verschoben (delta ungleich 0) und alle 507 Bytevergleiche passten, also stimmen Abschnitte und Relocations mit dem Windows-Lader überein; Gegenprobe `STTA_D3D_OFF=all` (0 von 507) ebenfalls bis in den Einsatz. Den Einrichtungsdialog `SPPD_Configure` ruft das Spiel nie; geprüft am 30.11. mit `tests/d3d_configure_probe.cpp` (#3175): mit gelöschtem D3D-`.text` dieselbe Dialogfolge und dasselbe Ergebnis wie das Original (Dialoge 0x65 bis 0x67, im Fenster -1 nach "no hardware capable devices"; 0x68, 0x69 und die Modussortierung liefen in beiden nicht).
- Hooks rechnen relativ zur Ladeadresse von `D3D_orig.dll` (unter dgVoodoo verschoben). Absolute Adressen in naked asm laufen über Zellen mit Adresse + delta. Die Zellen füllt `fill_va()` aus der C++-Hülle oder, für naked-Fassungen mit Registerkonvention ohne Hülle, eine per `D3D_INIT` registrierte Funktion, die nach dem Laden der DLL und vor dem Setzen der Hooks läuft (`src/d3d/hook.cpp`, `install_all`).
- Die großen x87-Treiberfunktionen (`0x1000f5a0`, `0x1000fd10`, `0x10011f10`, `0x10014430`, `0x10014cb0`, `0x10016d20`) sind naked asm Befehl für Befehl, je Funktion gegen die DLL verglichen (`src/d3d/game/d3d_d5_*.cpp`). `0x10015250` (Videostrom über AMMultiMediaStream) ist C++.
- Die CRT der DLL ab `0x10017000` steht in `src/d3d/game/crt_d3d_0.cpp` bis `crt_d3d_4.cpp`. 105 Funktionen gleichen bis auf Adressen einem CRT-Ersatz der Exe (Bytevergleich mit ausmaskierten Relocations und Call-Zielen) und sind von dort übernommen. Die DLL hat ihren eigenen Heap, ihre eigene Dateitabelle und Locale: C++-Fassungen greifen darauf über `d3d::global`/`d3d::orig` zu, nie über die Laufzeit von unserer DLL.
- Seit #3175 (30.11. abends) sind auch Startcode und Laufzeitkern umgesetzt: `entry` `0x100185c3`, `_CRT_INIT` `0x1001850b`, `DllMain` `0x10003ed0`, die Innenseiten der eigenen Exporte und drei Import-Thunks (`src/d3d/game/crt_d3d_entry.cpp`), Fließkomma-Init, Exit-Pfade, Umgebung, Kommandozeile, Handles und Multibyte-Tabellen (`crt_d3d_5.cpp`), Heap samt Small-Block-Heap und Regionen (`crt_d3d_6.cpp`), `_chkstk`, SEH und Unwinding, Kern von pow (`crt_d3d_7.cpp`). Gegenstücke im Referenz-Build der Exe fand `work/crt_fuzzy.py` (Ähnlichkeit der maskierten Bytes); maßgeblich war die DLL-Disassembly, naked asm Befehl für Befehl gegen die DLL verglichen. `0x100214c8` (3 Byte) ist ein Fragment: Der Hook prüft nur die Bytes, die Zelle des einzigen Aufrufers zeigt auf den C++-Ersatz (`src/d3d/hook.cpp` patcht Fragmente unter 5 Byte nicht, `tools/check_d3d_hooks.py` erlaubt sie nur in voller Funktionslänge). Original bleiben `0x1001c1ce` und `0x1001c378`: x87-Fragmente, nur aus Code ohne Ghidra-Funktion (`0x1001c08e`, `0x1001c0c1`) erreicht, gehören zu den Lücken. Geprüft: Build-Rechner Image-, Hook-Betrieb und `STTA_D3D_OFF=all` bis in den Trainingseinsatz mit sauberem Ende, XP-Testrechner (XP) im Image-Betrieb bis in den Einsatz mit sauberem Ende, im Image kein Treffer auf gelöschten Originalcode.

Nächste Schritte:

1. Exporte nach und nach umsetzen, jeweils `// EXPORT: name` setzen und `tools/gen_d3d_def.py` laufen lassen.
2. Exporte einzeln umsetzen und gegen das Original prüfen (umschaltbar wie `STTA_RE_OFF`). Reihenfolge: die Verwaltungsfunktionen (`SPPD_DriverInfo`, `SPPD_GUID`, `SPPD_Configure`, `SPPD_GetDefaultMode`, `SPPD_GetRequirements`), dann Szene (`BeginScene`/`EndScene`/`Flush*`), Materialien und Texturen, zuletzt Terrain und Polygone.
3. Danach Wechsel auf eine heutige Grafik-API; damit entfiele dgVoodoo. Unter dgVoodoo wird die Original-DLL verschoben geladen (`0x1340000` statt `0x10000000`). Für die eigene DLL ist das egal, für Hooks in die Original-DLL müsste man relativ zur Ladeadresse rechnen.

## Menü ohne Strecken (Abweichung, #3248)

Das Front End verlangt fest 640x480 (`SPPD_Modify`), im Vollbild streckt der Monitor das auf 16:9. Auf Wunsch (30.11.2026) behält unsere D3D.dll dann die Desktop-Auflösung bei und zeigt das Bild mittig in 4:3 mit schwarzem Rand:

- `d3d::letterbox_screen` (`src/d3d/game/d3d_04.cpp`): nur im Vollbild (`+0x1a0 == 1`), wenn der verlangte Modus kleiner ist als der Desktop (`EnumDisplaySettingsA`, `ENUM_REGISTRY_SETTINGS`), ein anderes Seitenverhältnis hat und die Desktop-Auflösung in der Farbtiefe `+0x1cc` in der Modusliste `ctx+0x388` steht. Die Entscheidung steht bei jedem Wechsel in `stta-d3d.log` ("Menü mit Rand: ...").
- `set_display_mode_10005000` setzt dann die Desktop-Auflösung, `create_surfaces_10005040` legt wie im Fenster einen Vorderpuffer ohne Flip-Kette und einen Rückpuffer in Spielgröße an, `present_10004110` kopiert ihn per `Blt` in das Rechteck aus `d3d::letterbox` (`src/d3d/letterbox.h`, getestet in `tests/tests.cpp`).
- Mausfix: `input_poll` (`src/re/game/input.cpp`) holt das Rechteck über den Export `restta_letterbox` der D3D.dll und rechnet den Cursor darauf um.
- Einsätze in der gewählten Auflösung (gleiches Seitenverhältnis wie der Desktop) laufen unverändert über die Flip-Kette. Fensterbetrieb (dgVoodoo auf dem Build-Rechner) bleibt unverändert. `STTA_D3D_OFF` schaltet mit den C++-Fassungen auch den Rand ab.
- Geprüft auf dem XP-Testrechner (XP, Desktop 1920x1080, Spiel auf Full HD): Hauptmenü und Briefing mittig 4:3, Testklicks treffen, Einsatz in 1920x1080.

## Offen

- `display_create` `0x5351e0` umsetzen; dabei die Tabelle als Struktur mit `static_assert` festlegen und die Einträge vor `+0x1c` klären.
- `driver_enumerate` `0x401500`, `driver_load` `0x531a30`, gespeicherte Treiber-GUID `0x5318b0` (Registry `SPPD/v1.00.000/Display/General`, Wert `Driver`, siehe stta-community-patch/docs/testaufbau.md).
