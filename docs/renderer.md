# Subsystem Renderer-Schnittstelle: Exe zu D3D.dll (Nvidia-Stand)

Nachgebaut in `src/re/game/renderer.cpp` (Treiber öffnen, Zugriff auf Anzeige und Funktionstabelle, Install-Option `CDTexture`). Im Spiel geprüft am 28.11.2026: Start, Hauptmenü, sauberes Ende. Beleg: `ghidra/dump.py 0x401500 0x4013e0 0x5351e0 0x402450 0x402460 0x4010f0`.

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

## Plan: eigene D3D.dll

1. Neues CMake-Ziel `d3d` (Ausgabe `D3D.dll`), das alle 74 Exporte des Originals anbietet. Zuerst als Weiterleitung an die umbenannte Original-DLL (`D3D_orig.dll`), damit das Spiel unverändert läuft.
2. Exporte einzeln nachbauen und gegen das Original prüfen (umschaltbar wie `STTA_RE_OFF`). Reihenfolge: die Verwaltungsfunktionen (`SPPD_DriverInfo`, `SPPD_GUID`, `SPPD_Configure`, `SPPD_GetDefaultMode`, `SPPD_GetRequirements`), dann Szene (`BeginScene`/`EndScene`/`Flush*`), Materialien und Texturen, zuletzt Terrain und Polygone.
3. Danach Wechsel auf eine heutige Grafik-API; damit entfiele dgVoodoo. Unter dgVoodoo wird die Original-DLL verschoben geladen (`0x1340000` statt `0x10000000`). Für die eigene DLL ist das egal, für Hooks in die Original-DLL müsste man relativ zur Ladeadresse rechnen.

## Offen

- `display_create` `0x5351e0` nachbauen; dabei die Tabelle als Struktur mit `static_assert` festlegen und die Einträge vor `+0x1c` klären.
- `driver_enumerate` `0x401500`, `driver_load` `0x531a30`, gespeicherte Treiber-GUID `0x5318b0` (Registry `SPPD/v1.00.000/Display/General`, Wert `Driver`, siehe stta-community-patch/docs/testaufbau.md).
