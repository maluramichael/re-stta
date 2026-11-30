# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1

Spezifikation für den Neubau (Branch `engine`, Plan in `docs/engine.md`). Stand 30.11.2026. Quellen: der 1:1-Nachbau der Renderer-DLL in `src/d3d/game/*.cpp` (Marker `// FUNCTION: D3D 0x...`), die Exe-Seite in `src/re/game/*.cpp` (Marker `// FUNCTION: STTA 0x...`), `docs/renderer.md`, `docs/frame.md`, `docs/objekte.md`, die Nvidia-Binärdateien (`stta-community-patch/work/nvidia/StarshipTroopers.exe`, `D3D.dll`, je nur gelesen) und die Installation `D:/Games/stta/restta`.

Kennzeichnung: **Belegt** heißt, die Aussage steht so im Nachbau oder in den Bytes der Datei (Adresse angegeben). **Vermutet** heißt, sie folgt aus Namen, Gebrauch oder Rechnung, ist aber nicht direkt gezeigt. D3D-Konstanten (Render-States, Texturstufen, Blendfaktoren, FVF) sind gegen `d3dtypes.h` aus dem Windows SDK 10.0.26100 geprüft, nicht geraten.

## 0. Kurzfassung

- Die Exe zeichnet nichts selbst. Alles Zeichnen läuft über 60 Funktionen der `D3D.dll` (Präfix `SPPD_`), die `display_create` `STTA 0x5351e0` per `GetProcAddress` in eine Tabelle holt. Die DLL rechnet Transformation, Clipping, Projektion, Nebel und Beleuchtung selbst auf der CPU (x87, float) und übergibt Direct3D 7 nur fertige Bildschirmvertices (FVF `0x1c4` = `XYZRHW | DIFFUSE | SPECULAR | TEX1`).
- Gezeichnet wird in 13 festen Durchgängen ("Feature-Typen") mit je eigener Mischart; einer davon ist nach Tiefe sortiert (durchscheinend), einer ist die Bildschirmebene (HUD).
- Der Neubau übernimmt das als C++-Bibliothek `engine/render/` ohne Funktionstabelle: reine Rechenteile (Projektion, Nebel, Clipping, Licht, Sortierung, Namensregeln der Texturen, PPM) testbar ohne GL, darüber eine dünne OpenGL-2.1-Schicht, die nur noch rastert.
- Die Funktionstabelle in `docs/renderer.md` hat Lücken und neun falsche Zeilen (Liste am Ende von 3.1); die richtige steht in 3.1 (aus den Slotnummern von `display_create`).

## 1. Zweck und Grenzen im Original

### 1.1 Was der Renderer tut (belegt)

| Aufgabe | Exporte | Beleg |
|---|---|---|
| Anzeige anlegen, Modus wechseln, freigeben | `SPPD_Create`, `SPPD_Modify`, `SPPD_Destroy`, `SPPD_GetDefaultMode`, `SPPD_GetDisplayMode`, `SPPD_DoesSupport32BitTextures` | `D3D 0x10003110`, `0x100033f0`, `0x10003390`, `0x10003530`, `0x10003f00`, `0x10003f80` |
| Bildrahmen | `SPPD_BeginScene` (zeigt vorher das letzte Bild), `SPPD_EndScene`, `SPPD_ClearScreen` | `0x10003620`, `0x10003670`, `0x100035a0` |
| Zustand der Ansicht (Kamera, Tiefenbereich, Nebel, Clip-Ebenen) | `SPPD_SetRenderState`, `SPPD_GetRenderState`, `SPPD_GetSystemRenderState`, `SPPD_VPGet`, `SPPD_VPSet` | `0x10003810`, `0x10003d80`, `0x10003db0`, `0x10003770`, `0x10003800` |
| Polygone in sechs Arten | `SPPD_RenderFVFPolygon`, `...Alpha`, `...Additive`, `...Layer`, `...NearBlend`, `...Physical` | `0x1000ad80`, `0x1000b970`, `0x1000a5e0`, `0x1000b400`, `0x1000b440`, `0x1000a450` |
| Linien | `SPPD_RenderLine`, `SPPD_RenderLineV` | `0x1000a220`, `0x1000a050` |
| Modelle (Dreiecksnetze mit Licht) | `SPPD_RenderNode` | `0x1000ccf0` |
| Gesammeltes abschicken | `SPPD_Flush`, `SPPD_FlushNoHud`, `SPPD_FlushAlpha`, `SPPD_FlushHUD`, `SPPD_EnableLayer` | `0x10003e10`, `0x10003de0`, `0x10003e70`, `0x10003e40`, `0x100030e0` |
| Texturen | `SPPD_TextureGetID`, `SPPD_SetTextureComparisonExtension`, `SPPD_SetTextureReplaceExtension`, `SPPD_EnableTexturePreLoad`, `SPPD_SetLowResTextureState`, `SPPD_SetLowResEffectTextureState`, `SPPD_ForceTextureL2`, `SPPD_PurgeTextures`, `SPPD_PreCacheTextures`, `SPPD_PreCacheCount`, `SPPD_SetL4Path` | `0x10011450`, `0x10011660`, `0x10011690`, `0x100116c0`, `0x10002fb0`, `0x10002f90`, `0x10003080`, `0x100032d0`, `0x10003730`, `0x10003750`, `0x10002fd0` |
| Terrain (Unterteilung und Zeichnen) | `SPPD_InitTerrain`, `SPPD_UninitTerrain`, `SPPD_SetTerrainAmbientColour`, `SPPD_TERRAIN_RenderTerrainDataSetup`, `SPPD_TERRAIN_RenderTerrainData` | `0x1000e850`, `0x10009390`, `0x1000e8d0`, `0x1000e230`, `0x1000e6c0` |
| Videobild | `SPPD_CreateVideoFrame`, `SPPD_UpdateVideoFrame`, `SPPD_DestroyVideoFrame`, `SPPD_StreamSurfacePlay/Stop/Restore/Pause` | `0x10002f70`, `0x10003000`, `0x10003010`, `0x10003020` bis `0x10003060`, Rumpf `0x10015250` |
| Treiberverwaltung | `SPPD_DriverInfo`, `SPPD_GUID`, `SPPD_Configure`, `SPPD_GetRequirements`, `SPPD_GetLastErrorString`, `SPPD_GetDebugInfo` | `0x10003ea0`, Daten `0x10026ee0`, `0x10002f50`, `0x100033a0`, `0x10003ec0`, `0x10002220` |

### 1.2 Was er nicht tut

- Keine Szenenverwaltung, keine Kamera, keine Sichtbarkeitsprüfung von Objekten: das macht die Exe (`views_render` `STTA 0x5361e0`, `view_draw` `STTA 0x5363c0`, `objects_frustum_cull_540ce0`, `bsp_render_walk_54aeb0`) und übergibt fertige Polygone im Sichtraum oder Bildschirmraum.
- Keine Dateiformate außer Texturen (`.ppm`) und dem eigenen Texturcache (`.txf`). Modelle (`.pdo`), Terrain (`.ter`, `.pow`), Schriften (`.b2d`) liest die Exe.
- Kein Ton. Video ist ein Grenzfall: die DLL öffnet die AVI über DirectShow (`video_stream_open_10015250` legt `AMMultiMediaStream` an) und schreibt Bilder in eine Oberfläche.

### 1.3 Grenze im Neubau und Nachbarn

Der Neubau-Renderer (`engine/render/`) umfasst: GL-Kontextnutzung, Texturen samt Namensregeln, Zeichendurchgänge und Mischarten, Projektion, Nebel, Clipping, Licht für Modelle, Linien, Bildschirmebene, Anzeige-Modus und Briefkasten (4:3 im 16:9-Fenster), Statistik. Nicht dazu:

| Nachbar | Spezifikation | Was der Renderer von dort braucht / dorthin liefert |
|---|---|---|
| Plattform (`engine/platform/platform.h`) | Gerüst | Fenster, GL-Kontext, `gl_proc`, Vollbild, Fenstergröße; Liste der Bildschirmmodi (fehlt noch, siehe 7) |
| Dateien (`engine/core/files.h`) | `docs/engine/dateien-formate.md` | `FileSystem::find/read_all` für `.ppm`, Suche ohne Groß-/Kleinschreibung, CD-Ersatz als zusätzliche Wurzel (ersetzt `SPPD_SetL4Path`) |
| Ablauf und Ansichten | `docs/engine/start-schleife.md` | ruft `begin_frame/end_frame`, zeichnet die Ansichten in fester Reihenfolge, Moduswechsel 640x480 / Benutzerauflösung |
| Welt, Terrain, Kamera | `docs/engine/welt-terrain.md` | liefert Kameramatrix, Projektion (Sichtfeld 40 Grad, nahe Ebene 1), Clip-Ebenen; Terrain-Unterteilung (im Original in der DLL, siehe 3.11) baut der Terrain-Teil und reicht zweischichtige Stapel herein |
| Modelle (`.pdo`) | `docs/engine/objekte-einheiten.md` | liefert Dreiecksnetze (`MeshView`, 4.3) und Lichter; der Renderer kennt das Dateiformat nicht |
| Oberfläche, Schrift, Sprites | (eigene Spezifikation) | zeichnet über `submit_screen_polygon`, `submit_polygon` mit den Tiefenebenen aus 3.3 |
| Effekte (Triebwerke, Strahlen) | (eigene Spezifikation) | über `submit_polygon` mit Pass `Additive`/`Alpha` |
| Video | `docs/engine/ton-video.md` | dekodiert Indeo 5 (`IV50` in allen drei AVI, siehe 2.4) und lädt RGB-Bilder über `update_texture_rgb` hoch |
| Optionen | `docs/engine/dateien-formate.md` | Auflösung, Vollbild, Texturen niedrig (`_l`), Terrain-Detailstufe |

## 2. Dateien der Installation und Formate

Gezählt am 30.11.2026 in `D:/Games/stta/restta` (Skript über alle Dateien, nur lesend).

| Datei(en) | Anzahl, Größe | Rolle | im Neubau |
|---|---|---|---|
| `D3D.dll` (Original, im Testordner als `D3D.dll.original`) | 1, 208 896 Byte | der Treiber, 74 Exporte | entfällt, nur Referenz |
| `**/*.ppm` | 5558 Dateien, 263,6 MB | alle Texturen | gelesen |
| `**/tcache/*.txf` | 375 Dateien, 34 MB | vom Treiber erzeugter Cache in Geräteformat | entfällt |
| `**/tstamp.txt` | 2 (`export/terrain/c1m1a`, `c1m2`) | Gerätebeschreibung zum Cache | entfällt |
| `fmv/*.avi` | 3 (3,9 MB, 2,4 MB, 24,0 MB) | Videos, Videostrom `IV50` | Nachbar Video |

Ordner mit den meisten Texturen: `export/pows/tsource` (1218), `sprites/effects` (239), `export/terrain/<karte>/tsource` (je 44 bis 231), `common/textures` (155), `interface/textures` (152), `common/profileicons/male` (146), `hud/textures` (67), `fonts/textures` (3).

### 2.1 Texturen `.ppm`

Statistik über alle 5558 Dateien (belegt durch Auszählung):

| Merkmal | Wert |
|---|---|
| Magie `P6` (3 Kanäle) | 4864 |
| Magie `P7` (4 Kanäle) | 694 |
| Maxwert | immer 255 |
| Größen | 128x128 (3001), 64x64 (1199), 32x32 (767), 256x256 (520), 16x16 (48), 8x8 (13), 4x4 (10) |
| keine Zweierpotenz | 0 |
| Kommentarzeile `#` im Kopf | 859 (z. B. `common/profileicons/*/pifl_*.ppm`: `# File created by Blue Tongue Software...`) |
| Dateigröße = Kopf + Breite x Höhe x Kanäle | alle 5558 |

Aufbau (belegt, Leser `pnm_load_1000ee60` `D3D 0x1000ee60`, Kopf `pnm_read_header_p6_1000ed80` / `pnm_read_header_p7_1000edf0`, Zeichen `pnm_read_char_1000ec50`, Zahlen `pnm_read_int_1000ecc0`):

| Teil | Inhalt | Beleg |
|---|---|---|
| Magie | `P6` oder `P7`, zwei Zeichen | `0x1000ed80`, `0x1000edf0`; erst `P6` versucht, sonst zurückspulen und `P7` |
| Breite, Höhe, Maxwert | drei Dezimalzahlen, getrennt durch Leerraum; `#` leitet einen Kommentar bis Zeilenende ein | `0x1000ec50`, `0x1000ecc0` |
| Trenner | genau ein Leerraumzeichen nach dem Maxwert (das erste Nicht-Ziffernzeichen beendet die Zahl) | `0x1000ecc0` |
| Pixel | Zeilen von oben nach unten, je Pixel 3 Byte (R, G, B) bzw. 4 Byte (R, G, B, A) | `0x1000ee60`, Kanalfolge über `convert_rgb24_1000f410` / `convert_rgb32_1000f270` (erstes Byte in die höchsten Farbbits, viertes in Alpha) |

- `P7` ist hier ein eigenes Format von Blue Tongue, nicht das PAM-Format von Netpbm (kein `WIDTH`/`TUPLTYPE`-Kopf). Belegt: Kopf wie `P6`, 4 Kanäle (`0x1000ee60` setzt `channels = 4`), Beispiel `export/pows/tsource/targetgreen_alpha.ppm` beginnt mit `P7\n128 128\n255\n`.
- Werte werden mit `maxval / 255` skaliert (Konstante `0x100231fc` = 1/255 als float); bei Maxwert 255 also unverändert.
- Zeilenreihenfolge: `pnm_load` legt die Zeilen von unten nach oben ab, `convert_rgb24/32` liest sie wieder von unten. Im Geräteformat liegt die erste Dateizeile also oben (Zeile 0 der Oberfläche), Texturkoordinate v = 0 trifft die erste Dateizeile. Für OpenGL heißt das: Dateizeilen in Dateireihenfolge hochladen und UV unverändert übernehmen (Herleitung, im Bildvergleich bestätigen).
- Alpha-Kennung: `texture_slot_register_10011060` öffnet beim Anmelden die Datei und setzt Flag `0x10` im Tabelleneintrag, wenn der Kopf `P7` ist. Dieses Flag schickt Polygone und Modell-Dreiecke in den sortierten Durchgang (3.5, 3.6, 3.8).
- Zweierpotenz ist Pflicht: `texture_surface_from_memory_100105c0` meldet sonst einen Fehler und liefert -1.

### 2.2 Texturcache `tcache/*.txf` und `tstamp.txt` (entfällt)

Der Treiber setzt jede `.ppm` beim ersten Gebrauch in das Pixelformat des Geräts um und legt das Ergebnis als `<ordner>/tcache/<name>.txf` ab (`texture_cache_update_txf_1000f5a0`, `texture_cache_convert_1000fd10`, Endung `"txf"` bei `0x10028400`, Ordner `"tcache"` bei `0x10028404`). `tstamp.txt` beschreibt das Gerät (`BTGUID`, `D3DGUID`, `D3DPFSETSIZE`, `D3DPFSET(i)` als Hex, Schreiber `texture_cache_desc_write_10008920`); passt sie nicht mehr, wird der Cache neu gebaut (`precache_textures_10008e80`).

- Belegt: alle 375 `.txf` haben eine `.ppm` im übergeordneten Ordner; Größe z. B. 16 476 Byte = Kopf 0x2c + 0x30 + 64 x 64 x 4.
- Folgerung: Der Neubau liest nur `.ppm`, schreibt nichts in den Spielordner und ignoriert `tcache`. `SPPD_PreCacheTextures`/`SPPD_PreCacheCount` werden zu einem optionalen Vorladen (4.2).

### 2.3 Registry statt Datei (entfällt)

Anzeige-Einstellungen liegen im Original in `HKLM\software\BTS\SPPD\v1.00.000\Display\<SPPD_GUID>\Preferences` ("Full Screen", "Width", "Height", Farbtiefe, Gerät, "Z Depth", "Palette", "AutoMipMap", GUIDs von DirectDraw und D3D; `prefs_save_100059d0`, `prefs_load_10005cc0`). Die Treiberwahl unter `...\Display\General`, Wert `Driver` (`docs/renderer.md`). Im Neubau: eigene Konfiguration des Nachbarn Optionen; Vorgaben des Originals: Vollbild, 640 x 480, 16 Bit, Texturen 32 Bit, Z 16 Bit (`driver_create_10007020`).

### 2.4 Formate der Nachbarn (nur Hinweis)

- `export/pows/*.pdo` (Modelle), `export/terrain/<karte>/terrain.ter` und `.pow`, `fonts/*.b2d`, `common/*.b2d`: liest die Exe, nicht der Renderer.
- `fmv/*.avi`: RIFF-Kopf nennt `vids IV50` (Indeo Video 5) in allen drei Dateien, dazu je eine Tonspur `auds`. Dekodieren ist Sache des Nachbarn Video.

## 3. Verhalten des Originals

### 3.1 Treiber und Funktionstabelle

Ablauf (belegt, `docs/renderer.md`, `src/re/game/renderer.cpp`): `driver_enumerate` `STTA 0x401500` findet `d3d.dll` im Arbeitsordner, `driver_open` `STTA 0x4013e0` lädt sie und holt `SPPD_TERRAIN_RenderTerrainData`/`...Setup` direkt, `display_create` `STTA 0x5351e0` (Nachbau `src/re/game/text_53.cpp`) holt 60 weitere Funktionen in eine Tabelle von 0x42 Zeigern, setzt Platz 0 bis 5 auf 0, fragt `SPPD_GetRequirements` (Größe des Treiberblocks, fest `0x3bc`) und `SPPD_GetDefaultMode`, kopiert die Tabelle an den Anfang des Treiberblocks und ruft `SPPD_Create(ansicht, fenster)`. Zugriff überall über `[[obj+0x74]+8]` (`renderer_table` `STTA 0x402460`).

Die Exe nennt genau 64 `SPPD_`-Namen (Zeichenketten in der Exe gezählt): die 60 der Tabelle, `SPPD_Configure`, `SPPD_GUID`, `SPPD_TERRAIN_RenderTerrainData`, `SPPD_TERRAIN_RenderTerrainDataSetup`. **Nie benutzt** werden damit (belegt): `SPPD_MaterialGet`, `SPPD_MaterialDestroy`, `SPPD_MaterialDestroyByName`, `SPPD_D3D_DestroyAllMaterials` und die sechs gemangelten `SPPD_RenderNode*`-Exporte (vier davon ruft `SPPD_RenderNode` intern, die beiden `...NCVB` niemand).

Tabelle (belegt: Slotnummern aus `k_sppd_imports_w177` in `display_create`, Namen über die String-Adressen aus der Exe gelesen). Aufrufer der Exe: "R" = im Exe-Nachbau als Tabellenaufruf belegt; "K" = Kandidat aus einer Bytesuche nach `call [reg+disp32]` bzw. dem Muster `mov r,[r+0x74]; mov r,[r+8]; call [r+disp8]` in `.text` (vermutet, andere Objekte mit gleichem Versatz möglich).

| Slot | Offset | Name | D3D-Adresse | Verhalten (Kurz) | Aufrufer der Exe |
|---|---|---|---|---|---|
| 6 | `+0x18` | `SPPD_Create` | `0x10003110` | Treiber anlegen, 13 Durchgänge, Texturtabelle | R `display_create` `0x5351e0` |
| 7 | `+0x1c` | `SPPD_Modify` | `0x100033f0` | Modus setzen, Gerät neu anlegen | R `game_init` (640x480, Flags `0x83`), `0x402e80`, `text_52.cpp` (`p+0x68`) |
| 8 | `+0x20` | `SPPD_Destroy` | `0x10003390` | Treiber freigeben | R `release_slot20_534d20` |
| 9 | `+0x24` | `SPPD_SetBackground` | `0x10003610` | Stub, -1 | |
| 10 | `+0x28` | `SPPD_MaterialTouch` | `0x10003610` | Stub, -1 | |
| 11 | `+0x2c` | `SPPD_MaterialUntouch` | `0x10003610` | Stub, -1 | |
| 12 | `+0x30` | `SPPD_EnableLayer` | `0x100030e0` | Durchgang ein/aus (Feld `+0xc`) | K `entry_d2_message_481da0` |
| 13 | `+0x34` | `SPPD_DrawIndexedPrimitive` | `0x10003610` | Stub, -1 | |
| 14 | `+0x38` | `SPPD_BeginScene` | `0x10003620` | Bild zeigen, Szene beginnen | R `view_call_3c_38_534cd0` |
| 15 | `+0x3c` | `SPPD_EndScene` | `0x10003670` | alles abschicken, Szene beenden | R `view_call_3c_38_534cd0` |
| 16 | `+0x40` | `SPPD_Flush` | `0x10003e10` | alle unsortierten Durchgänge | R `text_51.cpp:2166`, K `entry_c3_message_405c90` |
| 17 | `+0x44` | `SPPD_FlushNoHud` | `0x10003de0` | wie Flush ohne HUD | R `view_draw` (nach jedem Rückruf), K `fn_4a90f0` |
| 18 | `+0x48` | `SPPD_FlushAlpha` | `0x10003e70` | sortierter Durchgang | R `view_draw` (je Knoten), K `entry_f3_message_52deb0` |
| 19 | `+0x4c` | `SPPD_FlushHUD` | `0x10003e40` | nur HUD | R `view_draw` (je Knoten), K `entry_f3_message_52deb0` |
| 20 | `+0x50` | `SPPD_PreRender` | `0x10003800` | Stub, 1 | |
| 21 | `+0x54` | `SPPD_PostRender` | `0x10003610` | Stub, -1 | |
| 22 | `+0x58` | `SPPD_ClearScreen` | `0x100035a0` | Ziel/Z/Stencil löschen | offen |
| 23 | `+0x5c` | `SPPD_DriverInfo` | `0x10003ea0` | Beschreibungstext | |
| 24 | `+0x60` | `SPPD_GetLastErrorString` | `0x10003ec0` | Zeiger auf Fehlertext | |
| 25 | `+0x64` | `SPPD_VPGet` | `0x10003770` | Zeichenzustand der Ansicht (13 Dwords) | über `view_create` `0x535ab0` nach Ansicht `+0x50`, gerufen in `view_draw` |
| 26 | `+0x68` | `SPPD_VPSet` | `0x10003800` | Stub, 1 | Ansicht `+0x54`, gerufen in `view_draw` |
| 27 | `+0x6c` | `SPPD_GetRequirements` | `0x100033a0` | `0x3bc` | R `display_create` |
| 28 | `+0x70` | `SPPD_GetDefaultMode` | `0x10003530` | Modus aus Registry | R `display_create`, auch statisch importiert (IAT `0x55c01c`) |
| 29 | `+0x74` | `SPPD_SetRenderState` | `0x10003810` | Ansichtszustand setzen | R `terrain_lod_set_403070`, `msg_35fff_404040`, `send_cmd_35fff_4cdac0`, `send_35fff_table` (`0x51d490`, `0x52c2a0`, `0x5239f0`, `0x52ce00`) |
| 30 | `+0x78` | `SPPD_GetRenderState` | `0x10003d80` | 0x18 Dwords lesen | R `terrain_lod_set_403070`, `draw_line_3d_4a61c0`, K Strahl-/Pick-Funktionen (`screen_ray_query_47eed0` u. a.) |
| 31 | `+0x7c` | `SPPD_TextureGetID` | `0x10011450` | Name zu Textur-ID | R über 10 Stellen (Sprites, Cursor, Schrift, Effekte) |
| 32 | `+0x80` | `SPPD_SetTextureComparisonExtension` | `0x10011660` | Suchteil für Namensersatz | K `entry_27_message_529420` |
| 33 | `+0x84` | `SPPD_SetTextureReplaceExtension` | `0x10011690` | Ersatzteil | K `entry_27_message_529420` |
| 34 | `+0x88` | `SPPD_EnableTexturePreLoad` | `0x100116c0` | sofort laden ein/aus | R `fn_53a030` (aus, danach zurück) |
| 35 | `+0x8c` | `SPPD_GetSystemRenderState` | `0x10003db0` | 0x200 Dwords lesen (Ebenen, Matrizen) | K `objects_frustum_cull_540ce0`, `scene_cull_profiled_540b50`, `bsp_render_walk_54aeb0` u. a. |
| 36 | `+0x90` | `SPPD_PreCacheTextures` | `0x10003730` | Cache eines Ordners pflegen | R `terrain_precache_4024e0`, K `sprite_project_quad_53ee70` |
| 37 | `+0x94` | `SPPD_PreCacheCount` | `0x10003750` | `.ppm` zählen | |
| 38 | `+0x98` | `SPPD_SetLowResEffectTextureState` | `0x10002f90` | `_l` für Effekte | K `fn_4edb00` (3x) |
| 39 | `+0x9c` | `SPPD_SetLowResTextureState` | `0x10002fb0` | `_l` für alle | R `spw_object_file_load_5344a0`, K `terrain_load_4efc80` |
| 40 | `+0xa0` | `SPPD_SetL4Path` | `0x10002fd0` | Texturquelle (CD) | R `install_option_cdtexture` `0x4010f0` |
| 41 | `+0xa4` | `SPPD_UpdateVideoFrame` | `0x10003000` | Videobild holen | K `entry_32_message_52d1a0` |
| 42 | `+0xa8` | `SPPD_CreateVideoFrame` | `0x10002f70` | Video öffnen | K `entry_32_message_52d1a0` |
| 43 | `+0xac` | `SPPD_DestroyVideoFrame` | `0x10003010` | Video schließen | K `entry_32_message_52d1a0` |
| 44 | `+0xb0` | `SPPD_StreamSurfacePlay` | `0x10003020` | abspielen | K `entry_32_message_52d1a0` |
| 45 | `+0xb4` | `SPPD_StreamSurfaceStop` | `0x10003040` | anhalten | |
| 46 | `+0xb8` | `SPPD_StreamSurfaceRestore` | `0x10003050` | Oberfläche wiederherstellen | K `entry_32_message_52d1a0` |
| 47 | `+0xbc` | `SPPD_StreamSurfacePause` | `0x10003060` | liefert immer 0 | |
| 48 | `+0xc0` | `SPPD_ForceTextureL2` | `0x10003080` | Textur neu hochladen | |
| 49 | `+0xc4` | `SPPD_PurgeTextures` | `0x100032d0` | alle Texturen verwerfen | K `fn_4edb00` |
| 50 | `+0xc8` | `SPPD_InitTerrain` | `0x1000e850` | Terrain anmelden | R `text_4e.cpp:2877`, K `terrain_load_4efc80` |
| 51 | `+0xcc` | `SPPD_UninitTerrain` | `0x10009390` | leer | |
| 52 | `+0xd0` | `SPPD_SetTerrainAmbientColour` | `0x1000e8d0` | Terrainfarbe | R `text_4f.cpp:786` (`0xff000000 | v·0x10101`), K `pulse_color_4fbfb0`, `strike_stop_4fbf20`, `entry_1b_message_4e3ee0` |
| 53 | `+0xd4` | `SPPD_RenderFVFPolygon` | `0x1000ad80` | Polygon, Nebel | R `quad_submit` (`text_53.cpp`), K 32 Stellen (Sprites, Quads, Gitter, BSP-Blätter) |
| 54 | `+0xd8` | `SPPD_RenderFVFPolygonAlpha` | `0x1000b970` | Polygon, sortiert | R `quad_submit` (Knotenflag `0x800000`), K `fn_4d2d30` |
| 55 | `+0xdc` | `SPPD_RenderFVFPolygonLayer` | `0x1000b400` | Polygon in Durchgang n | K `batch_draw_triangles_54b4b0` (3x) |
| 56 | `+0xe0` | `SPPD_RenderFVFPolygonNearBlend` | `0x1000b440` | sortiert, Nähe blendet | K `bsp_leaf_process_54bc90` (2x) |
| 57 | `+0xe4` | `SPPD_RenderLine` | `0x1000a220` | Linie aus Weltkoordinaten | R `draw_line_3d_4a61c0`, K `link_draw_48cd60`, `draw_marker_quad_label_48c810` |
| 58 | `+0xe8` | `SPPD_RenderLineV` | `0x1000a050` | Linie im Sichtraum | K `snooper_hud_draw_41eed0`, `panel_draw_46a9c0`, `drag_rect_draw_47f250` |
| 59 | `+0xec` | `SPPD_RenderFVFPolygonPhysical` | `0x1000a450` | Bildschirmpolygon (HUD) | R `quad_rotated_draw_53aa40`, K 36 Stellen (Panels, HUD, Quads) |
| 60 | `+0xf0` | `SPPD_RenderFVFPolygonAdditive` | `0x1000a5e0` | additiv | R `quad_submit` (Knotenflag `0x100000`), K 60 Stellen (Triebwerke, Strahlen, Explosionen, Glühen) |
| 61 | `+0xf4` | `SPPD_RenderNode` | `0x1000ccf0` | Modell | K `spw_instance_draw_recursive_541200` |
| 62 | `+0xf8` | `SPPD_RenderFeatureNode` | `0x10009390` | leer | |
| 63 | `+0xfc` | `SPPD_GetDebugInfo` | `0x10002220` | Zählerblock | K `debug_overlay_draw_403e30` |
| 64 | `+0x100` | `SPPD_GetDisplayMode` | `0x10003f00` | i-ter Modus | R `text_52.cpp` (2x), K `options_video_menu_init_527f60`, `display_mode_has_32_528460` |
| 65 | `+0x104` | `SPPD_DoesSupport32BitTextures` | `0x10003f80` | 32-Bit-Texturen da? | R `renderer_call_104` (`small.cpp`) |

Abweichungen von der Tabelle in `docs/renderer.md` (dort aus Stapelversätzen geschätzt; alle übrigen Zeilen stimmen):

| Offset | dort | richtig |
|---|---|---|
| `+0x18` | fehlt ("Einträge vor `+0x1c` vermutet") | `SPPD_Create`; Plätze 0 bis 5 (`+0x00` bis `+0x14`) sind 0 |
| `+0x5c` | fehlt | `SPPD_DriverInfo` |
| `+0x70` | fehlt | `SPPD_GetDefaultMode` |
| `+0x90` | `SPPD_RenderFVFPolygon` | `SPPD_PreCacheTextures` |
| `+0x98` | `SPPD_RenderNode` | `SPPD_SetLowResEffectTextureState` |
| `+0xcc` | doppelt `SetTerrainAmbientColour` / `UninitTerrain` | `SPPD_UninitTerrain` |
| `+0xd0` | fehlt | `SPPD_SetTerrainAmbientColour` |
| `+0xd4` | fehlt | `SPPD_RenderFVFPolygon` |
| `+0xd8` | `SPPD_RenderFVFPolygonAdditive` | `SPPD_RenderFVFPolygonAlpha` |
| `+0xe4` | `SPPD_PreCacheTextures` | `SPPD_RenderLine` |
| `+0xf0` | `SPPD_RenderFVFPolygonAlpha` | `SPPD_RenderFVFPolygonAdditive` |
| `+0xf4` | `SPPD_RenderLine` | `SPPD_RenderNode` |
| `+0x108` | `SPPD_SetLowResEffectTextureState` | gibt es nicht; die Tabelle hat 0x42 Plätze, der letzte belegte ist `+0x104` | Unabhängig bestätigt durch `quad_submit` (`0xd4`/`0xd8`/`0xf0` mit Polygonargumenten), `draw_line_3d_4a61c0` (`0x78` dann `0xe4` mit zwei Punkten und Farbe), `terrain_lod_set_403070` (`0x78` lesen, `0x74` schreiben), `display_mode_has_32_528460` (`0x100`). `docs/renderer.md` wird hier nicht geändert; die Korrektur gehört beim Merge dorthin.

### 3.2 Ablauf eines Bildes

Belegt aus `views_render` `STTA 0x5361e0` (`docs/frame.md`), `view_draw` `STTA 0x5363c0` (`src/re/game/frame.cpp`), `display_create` und den DLL-Funktionen:

1. `display_create` hängt an die Wurzelansicht zwei sortierte Rückrufe: `0x534cd0` mit Schlüssel 0 (läuft vor `view_draw`) und `0x534d00` mit Schlüssel `0x80000000` (danach, prüft nur, ob es eine Tabelle gibt).
2. `0x534cd0` (`view_call_3c_38_534cd0`) ruft **erst `SPPD_EndScene`, dann `SPPD_BeginScene`**. Damit endet das vorige Bild am Anfang des neuen:
   - `SPPD_EndScene` `0x10003670`: unsortierte Durchgänge (`0x10009eb0`, darin auch HUD), sortierter Durchgang (`0x10009f70`), HUD noch einmal (`0x10009dc0` auf `+0x164`, ist dann leer), `SetTexture(0, 0)`, alle aufgeschobenen Linien der Liste `+0x170` als `D3DPT_LINESTRIP` mit 2 Vertices, `IDirect3DDevice7::EndScene`, Zuhörer (`+0x28`), Debugzähler schreiben und Zählersatz wechseln.
   - `SPPD_BeginScene` `0x10003620`: verlorene Oberflächen wiederherstellen (`0x10004280`), **Bild zeigen** (`0x10004300` → `present_10004110`: Vollbild `Flip` mit `DDFLIP_WAIT`, Fenster `Blt` in den Client-Bereich und Warten auf `GetBltStatus`), Zuhörer (`+0x24`), `IDirect3DDevice7::BeginScene`.
3. `view_draw` je Szenenknoten (rekursiv über Kinder): Zeichenzustand über `SPPD_VPGet` (Ansicht `+0x50`) holen; ist Bit 0 von Zustand `+0x2c` gesetzt, laufen die Zeichenrückrufe des Knotens und **nach jedem `SPPD_FlushNoHud`**; danach `SPPD_VPSet` (Ansicht `+0x54`, liefert nur 1). **Am Ende jedes Knotens**, auch wenn nichts sichtbar war: `SPPD_FlushAlpha`, dann `SPPD_FlushHUD`.
4. Ein Löschen je Bild ist nicht belegt: die Aufrufer von `SPPD_ClearScreen` sind offen; `create_surfaces_10005040` und `present_10004110` leeren die Oberflächen nur beim Anlegen bzw. nach Verlust (`clear_surfaces_10004430`).

Folgen (belegt durch die Reihenfolge, Wirkung vermutet): Das Bild eines Frames erscheint erst beim `BeginScene` des nächsten Frames, also mit einem Frame Verzögerung gegenüber dem Zeichnen. Die Durchsichtigen eines Knotens werden vor dessen HUD-Teilen und vor den Inhalten der nachfolgenden Knoten gezeichnet; Knotenreihenfolge ist Zeichenreihenfolge.

FPU: Die Render-Phase läuft mit einfacher Genauigkeit (`fpu_set_render_mode` `STTA 0x533f80`, `docs/frame.md`); alle Rechnungen der DLL sind float mit x87-Zwischenwerten.

### 3.3 Ansichtszustand (`SPPD_SetRenderState`)

Die Exe übergibt einen Block aus 0x18 Dwords; der Treiber hält einen Systemzustand aus 0x200 Dwords (`0x100baa80`), dessen erste 0x18 Dwords gleich aufgeteilt sind (belegt, `set_render_state_10003810`, Konstanten `kRs*` in `src/d3d/game/d3d_00.cpp`).

| Index | Inhalt (Block der Exe) | Maskenbit in `[0]` | Beleg |
|---|---|---|---|
| 0 | Maske/Flags | | |
| 1 | nahe Ebene `near` | `0x01` | Fogterme `fog_terms_x87`, Nebeltest `render_node` (`0x100baa84`) |
| 2 | ferne Ebene `far` | `0x02` | dieselben (`0x100baa88`) |
| 3 | Tiefe vorn `zmin` | `0x04` | Fogterme |
| 4 | Tiefe hinten `zmax` | `0x08` | Fogterme |
| 5 | Maßstab x | `0x10` | Projektion `vp[0]` |
| 6 | Maßstab y | `0x20` | `vp[1]` |
| 7 | Mitte x (Bildschirm) | `0x40` | `vp[2]` |
| 8 | Mitte y | `0x80` | `vp[3]` |
| 9, 10 | Zeiger auf Modell- und Kameramatrix (je 16 float), 0 = Einheitsmatrix | `0x100` | Kopie nach `kRsMatrixModel`/`kRsMatrixView` |
| 11, 12, 13 | Anzahl Clip-Ebenen, Zeiger Normalen, Zeiger Punkte (je 3 float; Platz für 32) | `0x200` | `kRsPlane*` |
| 14 | Wert zu den Ebenen (Bedeutung offen) | bei `0x303` | |
| 15 bis 18 | vier Werte, immer übernommen (Bedeutung offen) | | |
| 19 | Wert (Bedeutung offen) | `0x400` | |
| 20 | Farbe ARGB: RGB mit `0x800`, Alpha mit `0x1000` | `0x800`, `0x1000` | |
| 21 | float, Vorgabe 0.72 (`0x3f3851ec`); Terrain-Detailstufe | `0x2000` (mit `0x400000`) | `terrain_lod_set_403070` setzt nur ihn (Maske `0x402000`); Verwendung in `terrain_render_setup_1000e230` |
| 22 | Nebelfarbe, sofort `SetRenderState(FOGCOLOR)` | wenn `0x4000` fehlt | `set_render_state_10003810` |
| 23 | (Systemzustand) Zeiger auf das Ansichtsobjekt des Aufrufs | | |

Schalter in `rs[0]` (belegt): `0x4000`/`0x10000` wählen RGB aus Index 20 bzw. Weiß, `0x8000`/`0x20000` Alpha aus Index 20 bzw. `0xff`; `0x100000`/`0x200000`/`0x400000` setzen `rs[21]` auf 0, 1.0 bzw. 0.72; `0x40000`/`0x80000` schließen sich aus. `rs[0] & 0x40000` schaltet in allen Durchgängen Drahtgitter (`FILLMODE` 2) und Textur aus (`feature_set_render_state_100093a0`, `bucket_draw_fans_10009c80`): ein Debugmodus.

Abgeleitet (belegt): `fog_terms_x87` rechnet aus (a, b, c, d) = (near, far, zmin, zmax) `rs[24] = (d - c)·b/(b - a)`, `rs[25] = c + rs[24]`, `rs[26] = a·rs[24]`. Mit Maske `0x303` werden Kameraposition und Ebenen mit der Modellmatrix umgerechnet; am Ende `0x10039fc0` = Kameramatrix · (-Position) der Kamera aus Ansicht `+0x54` (Typ `0xbc`, Position `+0x158` im Objekt hinter `+8`).

**Tiefenebenen der Ansichten** (belegt: Tabelle `0x560990`, 10 Einträge zu 20 Byte, Zugriff `table_560990_entry` `STTA 0x403600`; Aufrufer setzen damit Index 1 bis 4 und Maske `0x35fff`, Maßstab 1.0/1.0, Mitte aus dem Ansichtsobjekt `+0x14`/`+0x18`, keine Ebenen, Einheitsmatrizen):

| Eintrag | near | far | zmin | zmax | 5. Wert | Aufrufer (belegt) |
|---|---|---|---|---|---|---|
| 0 | 1 | 2 | 0.001 | 0.009 | 1100 | `send_35fff_table560990_0_52c2a0` |
| 1 | 1 | 2 | 0.009 | 0.03 | 1000 | `msg_35fff_404040` |
| 2 | 1 | 2 | 0.04 | 0.07 | 900 | `text_47.cpp:1939`, `text_w23_2.cpp:694` |
| 3 | 1 | 2 | 0.08 | 0.14 | 300 | `send_35fff_table560990_3_52ce00` |
| 4 | 1 | 2 | 0.08 | 0.16 | 300 | `send_cmd_35fff_4cdac0` |
| 5 | 1 | 2 | 0.17 | 0.19 | 200 | |
| 6 | 1 | 500 | 0.2 | 0.9999 | 100 | |
| 7 | 1 | 2 | 0.08 | 0.19 | 300 | `send_35fff_table560990_7_51d490` |
| 8 | 1 | 525 | 0.2 | 0.7 | 200 | |
| 9 | 1 | 2 | 0.75 | 0.9999 | 100 | `send_35fff_table560990_9_5239f0` |

Vermutet: Jede Bildschirmebene (Menüs, Tooltips, HUD-Teile) bekommt ein eigenes Stück des Z-Puffers, vorn die obersten; Einträge 6 und 8 mit fernem Wert 500/525 sind 3D-Ansichten (Einsatz, Vorschau). Der 5. Wert ist vermutlich eine Sortierpriorität der Ansicht (`text_47.cpp:502` liest ihn). Die 3D-Kamera des Einsatzes setzt ihren Zustand über einen anderen Weg (Sichtfeld 40 Grad, nahe Ebene vermutet 1.0, `docs/engine/welt-terrain.md` 3.4); welcher Aufruf das ist, ist offen.

### 3.4 Projektion, Tiefe, Nebel

Belegt (`x87_project_screen`, `x87_project_vertex`, `x87_project_bias`, `x87_project_fog`, `x87_project_additive`, `x87_physical_vertex` in `src/d3d/game/d3d_08.cpp`; Konstanten aus der DLL gelesen: `0x100231c0` = -1.0, `0x100231c4` = 0.5, `0x100231b4` = 1.0, `0x100231b8` = 255.0, `0x100231c8` = 333.331, `0x100231cc` = 0.997, `0x100231d0` = 84999.4):

Für einen Punkt (x, y, z) im Sichtraum:

```
w      = -1 / z                      // Blick entlang -z, sichtbare Punkte haben z < 0
sx     = rs[5] · x · w + rs[7]
sy     = rs[6] · y · w + rs[8]       // Bildschirmpixel, y nach unten (Direct3D)
depth  = rs[25] - rs[26] · w         // = zmin + (zmax - zmin) · far·(d - near) / ((far - near)·d), d = -z
rhw    = w
```

- `depth` ist also die übliche perspektivische Z-Puffer-Tiefe, auf [zmin, zmax] abgebildet (Herleitung aus `fog_terms_x87`).
- **Tiefenvorspannung** (`render_polygon_biased_1000aa00`): Durchgang mit Mischart 2 zieht 0.0003 (`0x399d4952`) von `depth` ab, Mischart 7 zieht 0.0001 (`0x38d1b717`) ab, jeweils nicht unter 0. Zusätzlich setzt der Durchgang `ZBIAS` (3.5).
- **Nebel je Vertex** (`x87_project_fog`, `render_node_1000ccf0`, `record_fill_dual_1000d970`): `depth > 0.997`: Faktor `f = (1 - depth) · 84999.4`, sonst `f = 255`; abgeschnitten wie `__ftol`. Der Wert geht als Alpha der Specular-Farbe (`f << 24`, RGB 0) an Direct3D, das ihn als Vertex-Nebel nutzt (`FOGENABLE` 1, `FOGTABLEMODE` 0 = keine Tabelle, `set_default_render_states_100058d0`). 255 heißt kein Nebel, 0 volle Nebelfarbe.
- Zahlenbeispiel (Rechnung, nicht im Spiel gemessen): Mit Eintrag 6 (near 1, far 500, z 0.2 bis 0.9999) setzt der Nebel bei `depth = 0.997` ein, das ist eine Entfernung von etwa 178 Einheiten, und erreicht bei 500 den Faktor 8.
- **Additive Polygone** bekommen keinen Nebel (Specular `0xff000000`), sondern ihre Farbe wird bei `depth > 0.997` mit `(1 - depth) · 333.331` gegen Schwarz geblendet (`additive_vertex`, `x87_project_additive`). Grund vermutet: Nebelfarbe auf additive Flächen würde aufhellen statt verblassen.
- **Polygone ohne Nebel**: Bit 31 in der Eckenzahl von `SPPD_RenderFVFPolygon` und `...Alpha` schaltet den Nebel ab (Specular `0xff000000`).
- **Modelle**: Nebel je Knoten statt je Vertex: Entfernung `d = -m[14]` (z der Knotenmatrix); `d ≤ near`: 255; `d > far`: 0; sonst wie oben aus `depth(d)` (`render_node_1000ccf0`). Ohne Flag 4 in `node+0x2c` wird zusätzlich über `node+0x78` ausgeblendet (`d - node+0x78` gegen near/far, Alpha `0x10039fcc`).
- **Bildschirmpolygone** (`x87_physical_vertex`): `sx = trunc(x) - 0.5`, `sy = trunc(y) - 0.5`, `w = +1/z` (Konstante `0x100231b4` = +1.0 statt -1.0, z also positiv), `depth = rs[25] - rs[26] · w`, `rhw = w`. Das -0.5 legt die Pixelmitte nach Direct3D-7-Regel; in OpenGL entspricht `trunc(x)` ohne Versatz derselben Pixelkante (Herleitung, im Bildvergleich prüfen).

Clipping (belegt): Polygone werden vor der Projektion an den Ebenen aus `rs[11..13]` geschnitten, deren Bit in `planes` gesetzt ist (`clip_polygon_10001320`, Sutherland-Hodgman; Abstand `n · p - d` über `plane_dist_x87`, innen heißt Abstand ≥ 0, NaN zählt als außen; Farben als float mitgeschnitten, alle Texturpaare aus dem ersten Paar interpoliert; bleiben höchstens 2 Ecken, fällt das Polygon weg). Linien: `clip_line_10001000`. Modell-Dreiecke: `clip_mesh_face_10001b40`. `planes = -1` heißt alle Ebenen (z. B. `quad_submit`). Direct3D selbst schneidet nicht (`CLIPPING` 0).

### 3.5 Die 13 Zeichendurchgänge

`SPPD_Create` legt 13 Durchgänge an (belegt, `display_create_10003110`, `feature_create_10009870`), jeder mit 0x400 Fächern zu 0x20 Byte. Die Liste `+0x118` ist nach Schlüssel aufsteigend sortiert (`list_insert_sorted`), so laufen auch die Flushes. Index für `SPPD_EnableLayer` und `SPPD_RenderFVFPolygonLayer` ist `(Feld - 0x13c) / 4`.

| Index | Feld | Schlüssel | Flags | Mischart | Cull | Nutzer (belegt, sonst vermutet) |
|---|---|---|---|---|---|---|
| 0 | `+0x13c` | 5 | `0x3000001` | 1 | CW | Terrain, erster Stapel (`terrain_fill_patch_dual_1000dc80`) |
| 1 | `+0x140` | 10 | `0x2000002` | 2 | CW | über Layer |
| 2 | `+0x144` | 15 | `0x2000000` | 0 | CW | Terrain, zweiter Stapel |
| 3 | `+0x148` | 20 | `0x2000007` | 7 | CW | über Layer |
| 4 | `+0x14c` | 25 | `0x2000003` | 3 | CW | über Layer |
| 5 | `+0x150` | 50 | `0x1000001` | 1 | aus | über Layer; sein Feld `+0xc` (EnableLayer 5) schaltet Mischart 0 auf Multiplikation |
| 6 | `+0x154` | 100 | `2` | 2 | aus | über Layer |
| 7 | `+0x158` | 200 | `0` | 0 | aus | über Layer |
| 8 | `+0x15c` | 600 | `3` | 3 | aus | `SPPD_RenderFVFPolygonAdditive` |
| 9 | `+0x160` | 400 | `0x60506` | 6 (SRCALPHA, INVSRCALPHA) | aus | `SPPD_RenderFVFPolygon`, Modell-Dreiecke ohne Alpha (`render_tri_batch_1000bec0`, `render_tri_clipped_batch_1000c410`) |
| 10 | `+0x164` | 800 | `8` | 8 | aus | `SPPD_RenderFVFPolygonPhysical` (HUD) |
| 11 | `+0x168` | 500 | `7` | 7 | aus | über Layer |
| 12 | `+0x16c` | 700 | `0x4060506` | 6, **sortiert** | aus | `SPPD_RenderFVFPolygonAlpha`, `...NearBlend`, Dreiecke mit `P7`-Textur oder "AlwaysAlpha" |

Flagbedeutung (belegt): `& 0xff` Mischart, Bytes 1 und 2 bei Mischart 6 die Blendfaktoren, `0x1000000` Freigaberückruf beim Batchwechsel, `0x2000000` Rückseiten weg (`CULLMODE` = `D3DCULL_CW`, sonst `D3DCULL_NONE`), `0x4000000` sortiert.

Gerätezustand je Mischart (belegt: `feature_set_render_state_100093a0`; Werte gegen `d3dtypes.h` geprüft). Gemeinsam: Stufe 1 aus (`COLOROP` = `DISABLE`), Stufe 0 `ALPHAOP` = `MODULATE`, `COLOROP` bleibt auf der Direct3D-Vorgabe (laut SDK-Doku `MODULATE` für Stufe 0, nicht im Code gesetzt), `FOGCOLOR` = `rs[22]`.

| Mischart | SRCBLEND / DESTBLEND | ZWRITE | ZBIAS | Adressierung | MIN / MAG / MIP | Besonderheit |
|---|---|---|---|---|---|---|
| 0 | ONE / ZERO, mit aktivem Index 5 DESTCOLOR / ZERO | 1 | 0 | CLAMP | LINEAR / LINEAR / LINEAR | |
| 1 | ONE / ZERO | 1 | 0 | CLAMP | LINEAR / LINEAR / LINEAR | |
| 2 | ONE / ONE | 0 | 1 | CLAMP | LINEAR / LINEAR / LINEAR | Tiefe - 0.0003 |
| 3 | ONE / ONE | 0 | 16 | CLAMP | LINEAR / LINEAR / LINEAR | |
| 6 | aus den Flags (bei allen Nutzern SRCALPHA / INVSRCALPHA) | 1 | 0 | WRAP | LINEAR / LINEAR / LINEAR | Nebelfarbe je Kanal quadriert: `c' = (c/255)²·255` |
| 7 | SRCALPHA / INVSRCALPHA | 0 | 15 | WRAP | LINEAR / LINEAR / LINEAR | Tiefe - 0.0001 |
| 8 | SRCALPHA / INVSRCALPHA | 1 | 0 | CLAMP | POINT / POINT / NONE | Bildschirmebene, keine Filterung |

Grundzustand des Geräts (belegt, `set_default_render_states_100058d0`): `FOGENABLE` 1, `FOGTABLEMODE` 0, `FOGCOLOR` `0xca6138`, `FOGSTART` 0.0, `FOGEND` 0.3, `FOGDENSITY` 0.3, `ALPHABLENDENABLE` 1 (immer, auch bei ONE/ZERO), `CULLMODE` NONE, `ZENABLE` 1 nur mit Z-Puffer-fähigem Gerät, `ZWRITEENABLE` 1, `ZFUNC` LESSEQUAL, `ZBIAS` 0, `CLIPPING` 0, `LIGHTING` 0, `EXTENTS` 0. Kein Alphatest. Mipmaps nur, wenn "AutoMipMap" an ist (`texture_surface_from_memory_100105c0`), gefüllt per `Blt` je Stufe (`copy_to_attached_surface_10010540`).

Abschicken (belegt):

- Unsortierte Durchgänge: je Knoten (Fach = Textur-ID) ein oder mehrere Vertexpuffer (`vertex_buffer_create_100090f0`, FVF `0x1c4`, 32 Byte je Vertex) mit 16-Bit-Indizes, gezeichnet als Dreiecksliste per `DrawIndexedPrimitiveVB` (`node_draw_batches_10009b00`). Batchgröße 1000 Vertices / 3000 Indizes (Modelle, Polygone), 0x100 / 0x300 (Terrain). Reicht der Platz nicht, wird erst der ganze unsortierte Teil abgeschickt und neu versucht (`features_flush_opaque_10009eb0`). Innerhalb eines Durchgangs ist die Reihenfolge die der ersten Nutzung eines Fachs im Bild (Liste `+0x34`). Polygone werden als Fächer in Dreiecke zerlegt (`fan_indices`).
- Sortierter Durchgang (Schlüssel 700): jedes Polygon wird ein eigener Datensatz in Speicherblöcken (`chunk_alloc_1000cff0`, 0xe2a0 Byte je Block), einsortiert in eines von 0x400 Fächern: Wert `s = (Summe(-z)/n - near) · k` mit `k` = Feld `+0x18` des Objekts hinter Kamera `+8` (vermutet 1/(far - near)), Fach = `round(0x400 · s)`, höchstens 0x3ff (`bucket_insert_sorted_1000d040`); im Fach vor dem ersten Eintrag mit kleinerem `s`. Gezeichnet von Fach 0x3ff abwärts, je Datensatz `DrawPrimitive(TRIANGLEFAN)`, Textur nur bei Wechsel gesetzt (`bucket_draw_fans_10009c80`, `feature_flush_sorted_10009e30`). Ergebnis: Maler-Reihenfolge von fern nach nah.
- Ausgeschaltete Durchgänge (`+0xc` = 0 über `SPPD_EnableLayer`) zeichnen beim Flush nicht, ihre gesammelten Batches werden verworfen (`feature_flush_10009dc0`: ohne `+0xc` nur `vertex_batch_detach_10009a60`; sortiert entsprechend `feature_flush_sorted_10009e30`).
- `SPPD_Flush` = alle unsortierten inklusive HUD; `SPPD_FlushNoHud` = ohne Schlüssel 800; `SPPD_FlushAlpha` = nur sortierte; `SPPD_FlushHUD` = nur Schlüssel 800.
- Texturen werden erst beim Zeichnen bereitgestellt, wenn sie noch nicht geladen sind (`texture_slot_load_10010f40` in `bucket_draw_fans`/`node_draw_batches`).

Mischart 0 und Index 5 (belegt): Mischart 0 nimmt `DESTCOLOR` statt `ONE`, solange Durchgang 5 eingeschaltet ist (`+0xc` von `+0x150`, `SPPD_EnableLayer(.., 5, 1)`). Alle Durchgänge starten eingeschaltet (`feature_create`: `+0xc = 1`), **Mischart 0 multipliziert also im Normalfall** (`DESTCOLOR` / `ZERO`); `ONE` / `ZERO` gilt nur, wenn die Exe Durchgang 5 ausschaltet. Vermutet: Der zweite Terrainstapel (Index 2, Mischart 0) wird so mit dem ersten multipliziert (Großtextur mal Oberflächentextur); welcher Stapel welche Textur trägt, ist offen (siehe auch `docs/engine/welt-terrain.md` 3.2).

### 3.6 Polygon-Exporte

Vertexformat aller Polygon-Exporte (belegt, `clip_polygon_10001320`, `TlVert` in `text_53.cpp`): Abstand `ntex · 8 + 0x14` Byte.

| Offset | Typ | Inhalt |
|---|---|---|
| `+0x00` | u32 | ungenutzt |
| `+0x04` | u32 | Farbe ARGB (Bytes B, G, R, A im Speicher) |
| `+0x08` | 3 x float | Position (Sichtraum; bei `Physical` Bildschirmpixel und Tiefe) |
| `+0x14` | ntex x (2 x float) | Texturkoordinaten u, v; gezeichnet wird nur das erste Paar |

Signaturen (belegt aus dem Nachbau; `display` = Ansichtsobjekt, `count` Bit 31 = ohne Nebel, `tex` = Textur-ID, `planes` = Bitmaske der Clip-Ebenen):

| Export | Argumente | Durchgang | Besonderheit |
|---|---|---|---|
| `RenderFVFPolygon` | `(display, verts, count, ntex, tex, p6, planes)` | 9 | Textur mit Flag `0x10` (`P7`): alles an `...Alpha` |
| `RenderFVFPolygonAlpha` | `(display, verts, count, ntex, tex, p6, planes)` | 12 sortiert | |
| `RenderFVFPolygonNearBlend` | `(display, verts, count, ntex, tex, p6, planes, near, scale)` | 12 sortiert | Farbe für z ≥ `near` mit `(z - Ebenenpunkt.z) · scale` über `colour_scale_alpha_10015bf0` gemischt (Bezug auf Punkt 0 der Ebenen `0x100badf4`/`0x100baf74`; Wirkung vermutet: Nähe blendet aus) |
| `RenderFVFPolygonAdditive` | `(display, verts, count, ntex, tex, p6, planes)` | 8 | kein Nebel, Fernausblendung 3.4 |
| `RenderFVFPolygonLayer` | `(display, index, verts, count, ntex, tex, p7, planes)` | `index` 0..12 | Tiefenvorspannung nach Mischart |
| `RenderFVFPolygonPhysical` | `(display, verts, count, ntex, tex)` | 10 HUD | kein Clipping, kein Nebel |

`p6`/`p7` werden vom Treiber nicht gelesen (belegt: Parameter im Nachbau unbenutzt). Typischer Aufruf: `quad_submit` mit 4 Ecken, `ntex = 1`, `p6 = 0`, `planes = -1`.

### 3.7 Linien

Belegt (`render_line_1000a220`, `render_line_view_1000a050`, `line_emit`): `SPPD_RenderLine(display, p0, p1, c0, c1)` mit Punkten in Weltkoordinaten (erst mit der Kameramatrix `kRsMatrixView` umgerechnet), `SPPD_RenderLineV` mit Punkten im Sichtraum. `c0`, `c1` zeigen auf 4 Byte Farbe (B, G, R, A); ohne `c1` beide Enden `c0`. Schneiden an allen Ebenen, projizieren, Specular `0xff000000`, keine Textur. Ist eine Szene offen (`+0x1b4`), wird sofort gezeichnet (`LINELIST`, bei `RenderLine` vorher `SRCBLEND` ONE, `DESTBLEND` ZERO, `ZBIAS` 2), sonst aufgeschoben bis `EndScene`. Die Linie landet damit zeitlich vor den gesammelten Polygonen desselben Bildes.

### 3.8 Modelle (`SPPD_RenderNode`)

Belegt (`render_node_1000ccf0` und Unterfunktionen in `src/d3d/game/d3d_0b.cpp`):

- Aufruf `(display, node, m, ambient, planes, p6, lights, nlights)`: `m` = Modell-zu-Sicht-Matrix (16 float, Translation in `m[12..14]`, Zeilenvektor-Konvention wie `vec3_transform` `STTA 0x53c760`; im Speicher dieselbe Reihenfolge wie eine OpenGL-Spaltenmatrix), `ambient` = 4 float Grundfarbe (`0x10039fd0`), `lights` = Feld von `nlights` Zeigern auf Lichter.
- Augpunkt im Modellraum aus `m` (`vec3_transform_transposed_scaled_10015db0` auf `m+0x30`), Lichtrichtungen ebenso (`licht+0x34` nach `licht+0x40`).
- Knotenfelder, die der Treiber liest (Layout `tag_spw_dobjnode` sonst offen): `+0x2c` Flags (Bit 4: keine Entfernungsausblendung), `+0x34` Vertexzahl, `+0x38` Dreieckszahl, `+0x64` Vertexfeld (0x24 Byte je Vertex, Position bei `+0`, `+4`, `+8` belegt, Rest vermutet Normale und UV), `+0x68` Dreiecksfeld, `+0x78` Ausblendentfernung.
- Dreieck (0x24 Byte): `+0x00` Textur-/Material-ID, `+0x04` Flächennormale (3 float), `+0x10` Flags (Bit 0: beidseitig), `+0x14`, `+0x18`, `+0x1c` Vertexindizes (int).
- Rückseitentest auf der CPU: ohne Bit 0 nur, wenn `Normale · (Auge - Eckpunkt0) > 0` (`render_tri_batch_1000bec0`).
- Farbe je Vertex aus der Normalen (`light_colour_for_normal_1000bd90`): Grundfarbe, minus `d·k` bei abgewandter Richtung `0x10039fa8` (vermutet: Gegenlicht/Schatten), plus je Licht mit `L·n > 0` dessen Beitrag `d · L+0x5c · Farbe(L+0xa0..a8)`, Kanäle mal 255 geklemmt. Specular-Alpha = Nebel des Knotens.
- Wahl der Variante: mit Clip-Ebenen `...Clipped`, ohne `...NonClipped`; mit Ausblendung `...AlwaysAlpha` (Alpha `0x10039fcc` in jeder Vertexfarbe, sortiert). In beiden Varianten (`render_node_non_clipped_1000c9b0`: `0x1000c0d0`/`0x1000bec0`, `render_node_clipped_1000ca10`: `0x1000c610`/`0x1000c410`) geht ein Dreieck mit `P7`-Textur (Flag `0x10`) in den sortierten Durchgang, sonst in Durchgang 9.
- Vertex-Zwischenspeicher je Bild: gleiche Vertices eines Batches werden nur einmal umgerechnet (Stempel `0x10039fb8`, Tabelle `0x10039fd8`, 0x10000 Einträge).

### 3.9 Texturen

Belegt (`texture_get_id_10011450`, `tex_paths_*`, `texture_slot_*` in `src/d3d/game/d3d_0e.cpp`):

- **`SPPD_TextureGetID(display, name, &id, create)`**: Name ist ein Pfad relativ zum Spielordner, z. B. `sprites/effects/smoky.ppm` (`text_47.cpp:1118`). Ablauf:
  1. Ist "niedrig für alle" (`+0x1b8`) an, oder "niedrig für Effekte" (`+0x1bc`) an und der Name enthält `effects` (`0x100286c4`, Groß-/Kleinschreibung beachtet): `_l` (`0x100286c0`) an den Dateinamen vor der Endung (`airexplode.ppm` → `airexplode_l.ppm`; 119 solche Dateien in `sprites/effects`).
  2. Ist eine Ersatz-Endung gesetzt (`SPPD_SetTextureReplaceExtension`, Puffer `0x100bb96c`): im kleingeschriebenen Dateinamen das erste Vorkommen der Vergleichsendung (`SPPD_SetTextureComparisonExtension`, `0x100bb868`) zeichenweise mit der Ersatzendung überschreiben (ohne Nullbyte, also gleich lang gedacht).
  3. Eintrag suchen oder mit `create` anlegen (`tex_paths_find_10011b70`: Ordner und Dateiname getrennt gehasht, ohne Groß-/Kleinschreibung, `/` → `\`); neue ID fortlaufend ab 0.
  4. Mit Vorladen (`0x100284a8`, Vorgabe 1) sofort laden.
  Rückgabe 1 oder -1, `id` vorher 0.
- Vorgaben nach `SPPD_Create`: "niedrig für alle" = 0, "niedrig für Effekte" = **1** (`display_create_10003110`). Ob das Spiel Effekte im Normalfall niedrig lädt, hängt an `fn_4edb00` (setzt `+0x98`, naked asm, Wert offen).
- `SPPD_SetLowResTextureState(display, v)` gibt den alten Wert zurück; `spw_object_file_load_5344a0` schaltet es beim Laden von Objektdateien an, wenn die Option `0x5bca60` gesetzt ist, und danach zurück (belegt, `text_53.cpp:7653`), `terrain_load_4efc80` ebenso (Kandidat).
- `SPPD_EnableTexturePreLoad(v)`: aus = erst beim ersten Zeichnen laden; `fn_53a030` lädt Objektbeschreibungen mit ausgeschaltetem Vorladen.
- Zustände eines Tabelleneintrags (12 Byte: Bits 0..1 Zustand, Bit 4 Alpha, Namenszeiger, Oberfläche): 3 = nur angemeldet, 2 = Pixel im Speicher (umgesetzt über `.txf`), 1 = Oberfläche angelegt, 0 = bereit (`texture_slot_load_10010f40`, `texture_slot_unload_10010e80`).
- `SPPD_ForceTextureL2(display, id)`: Textur im Zustand 2 oder 3 neu anlegen; `SPPD_PurgeTextures(display)`: alles abschicken, Texturtabelle verwerfen, `EvictManagedTextures`, neue leere Tabelle (alle IDs ungültig).
- `SPPD_SetL4Path(display, pfad)`: Quellordner der `.ppm` (CD bei Install-Option `CDTexture`, `install_option_cdtexture` `STTA 0x4010f0`).
- Verlorene Oberflächen (Alt+Tab im Vollbild) werden beim Zeichnen neu geladen (`IsLost` = `DDERR_SURFACELOST`).
- Grenzfall: Ein unsortierter Durchgang hat 0x400 Fächer und adressiert das Fach mit der Textur-ID ohne Prüfung (`type_bucket` in `d3d_08.cpp`). IDs ab 0x400 würden über das Feld hinaus schreiben (vermutet; ob das Spiel so viele Texturen anmeldet, offen).

### 3.10 Anzeige, Modus, Bildschirmebene

- `SPPD_Modify(display, mode, create_arg, flags)` (belegt, `modify_100033f0`): Standardmodus lesen; Felder von `mode` (Breite, Höhe, Tiefe, Gerät, Vollbild) nach Bits `0x01` bis `0x10` übernehmen; ohne `0x20`: Breite, Höhe und Kehrwerte als float nach Ansicht `+0x10/+0x14/+0x18/+0x1c`, Treiber neu anlegen; mit `0x80` danach den Standardmodus wieder in die Registry. Front End: `game_init` setzt 640 x 480 mit Flags `0x83`.
- `SPPD_GetDisplayMode(display, i, out, nur_markierte)`: i-ter Modus der sortierten Liste (Tiefe, Breite, Höhe; `display_mode_compare_10006670`); das Optionsmenü baut daraus die Auflösungsliste.
- `SPPD_DoesSupport32BitTextures`: Prüfung der Texturformate des Geräts.
- Fenster: Rückpuffer in Spielgröße, `Blt` in den Client-Bereich; Vollbild: Flip-Kette. Eigene Abweichung des Nachbaus (#3248): im Vollbild Menü 4:3 mittig mit schwarzem Rand (`d3d::letterbox_screen`, `src/d3d/letterbox.h`, `docs/renderer.md`).
- `SPPD_ClearScreen(vp, obj)`: Flags aus `vp+0x34` (`0x20` Farbe, `0x10` Z, `0x40` Stencil), Farbe `vp+0x58`, Z = 1.0.
- `SPPD_VPGet(out, ansicht, rect, offset)` liefert 13 Dwords (`vp_get_10003770`): Breite, Höhe, [2] ungesetzt, x = rect.x0 + offset.x, y = rect.y0 + offset.y, offset (2), rect (4), 1 (Bit 0: zeichnen), Display-Kontext. Das ist genau der Zeichenzustand von `view_draw` (0x34 Byte).

### 3.11 Terrain im Treiber (gehört im Neubau zum Terrain-Teil)

Belegt: `SPPD_InitTerrain(display, t)` meldet die Terrainstruktur der Exe an (Zellen 0x74 Byte ab `[t+0x1dd8]`, `t+0x1d94` Spalten, `t+0x1d98` Zeilen; Nvidia-Stand mit Knotenzahl bei `0x1da4`), setzt die Umgebungsfarbe auf `0xffffffff`. `SPPD_TERRAIN_RenderTerrainDataSetup(view, p2)` holt Kamera und Ansicht, lädt einmal eine Kugeltextur, baut ein 5x5-Gitter, prüft den Viererbaum gegen das Sichtvolumen (`terrain_tree_cull_10014430`, `sphere_list_cull_10016c60`) und berechnet den Detailfaktor `t+0x1dd4 = 0.5^(rs[21]·11 - 1) · Kamera+0xa8 · 2.7474775` (Konstanten als double bei `0x100231e0` = 1.0, `0x100231e8` = 11.0, `0x100231f0` = 0.5, float bei `0x100231d8`). `SPPD_TERRAIN_RenderTerrainData()` unterteilt sichtbare Felder adaptiv (`patch_edge_subdivide_*`, `terrain_cell_*`) und schreibt je Feld zwei Stapel (Durchgänge 0 und 2, 3.5): einen mit UV plus Versatz und der Umgebungsfarbe `0x1002847c`, einen mit zweiten UV und Farbe Weiß; Nebel je Vertex wie 3.4 (`record_fill_dual_1000d970`, bei Byte 9 des Vertex ≠ 0 höchstens `0xff - Byte 9`). `SPPD_SetTerrainAmbientColour(c)` (nur Farbe, gibt die alte zurück) nutzt die Exe für Blitz- und Pulseffekte.

Im Neubau: Unterteilung, Sichtprüfung und Detailstufe baut der Terrain-Teil (`docs/engine/welt-terrain.md`); der Renderer bietet einen zweischichtigen Stapel mit Umgebungsfarbe und Nebel (4.3, `submit_terrain_batch`).

### 3.12 Video

Belegt: `SPPD_CreateVideoFrame` → `video_stream_open_10015250` (DirectShow `AMMultiMediaStream`, eigener Thread `stream_surface_thread_10015040`), `SPPD_UpdateVideoFrame` → `video_frame_update_10015580` (Bild in eine Oberfläche, Blit `video_frame_blit_entry_10014cb0`), `SPPD_StreamSurfacePlay/Stop/Restore`, `Pause` liefert immer 0. Aufrufer ist der Filmbildschirm `entry_32_message_52d1a0` (Kandidat). Im Neubau dekodiert der Nachbar Video; der Renderer stellt nur eine Streaming-Textur (`update_texture_rgb`).

### 3.13 Stubs und Entfallendes

| Was | Warum es entfällt | Beleg |
|---|---|---|
| `SetBackground`, `MaterialTouch/Untouch`, `DrawIndexedPrimitive`, `PostRender` (-1), `PreRender`, `VPSet` (1), `RenderFeatureNode`, `UninitTerrain` (leer) | tun nichts | `0x10003610`, `0x10003800`, `0x10009390` |
| `Configure` (Dialoge `0x65` bis `0x69`), DirectDraw-/D3D-Aufzählung, Registry | GL und eigene Konfiguration | `configure_*`, `prefs_*`; das Spiel ruft `SPPD_Configure` nie (`docs/renderer.md`) |
| `GetRequirements`, `DriverInfo`, `GUID`, `GetLastErrorString` | keine austauschbare DLL mehr | |
| Texturcache `.txf`, `tstamp.txt`, `PreCacheCount` | `.ppm` direkt, 2.2 | |
| 8-Bit-Paletten und Farbquantisierer (NeuQuant, `colour_net_*`, `image_quantize_8bit_1000f0c0`) | RGBA8 immer | |
| 16-Bit-Texturformate, `DoesSupport32BitTextures` | GL 2.1 hat RGBA8 | liefert im Neubau immer 1 |
| `MaterialGet/Destroy*`, `DestroyAllMaterials`, `RenderNode*NCVB` | von der Exe nie geholt | 3.1 |
| Debug-Infoblock (`nt`, `nat`, `tt`, `nab`, `nvb`, `GetDebugInfo`) | durch eigene Zähler ersetzt | `debug_info_print_stats_10002190` |

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Keine Funktionstabelle, keine Treiber-DLL, keine Adressen: Spielcode ruft `restta::render::Renderer` direkt.
- Die Vertex-Pipeline des Originals bleibt auf der CPU (Umrechnung, Clipping, Projektion, Nebel, Licht): gleiche Mathematik wie das Original, testbar ohne GL, und sie braucht keine Shader-Funktionen über GLSL 1.20. GL rastert nur noch.
- Bis zu 32 Clip-Ebenen (Platz im Systemzustand) passen nicht in GL-Clip-Ebenen (in 2.1 garantiert 6); deshalb CPU-Clipping wie im Original. Ohne Ebenen schneidet die GL-Hardware ohnehin am Sichtvolumen.
- OpenGL 2.1 / GLSL 1.20 und Windows XP: nur Funktionen bis 2.1, alles über 1.1 über `platform::gl_proc`. Keine FBOs (erst 3.0 bzw. `GL_EXT_framebuffer_object`; nur mit Prüfung und Ersatzweg). Briefkasten über `glViewport` und `glScissor`. Mipmaps auf der CPU (Kastenfilter) oder `GL_GENERATE_MIPMAP` (Kern seit 1.4), nicht `glGenerateMipmap` (3.0). VBOs (Kern 1.5) mit `GL_STREAM_DRAW`, Inhalt je Bild neu.
- float wie im Original; Ergebnisse dürfen in der letzten Stelle abweichen (x87-Zwischenwerte), Tests vergleichen mit Toleranz.

### 4.2 Module und Header unter `engine/render/`

| Header | Inhalt | hängt ab von |
|---|---|---|
| `render/gl_api.h` | GL-2.1-Funktionszeiger (Shader, Programme, Uniforms, Attribute, VBO), Laden über `platform::gl_proc`, Versionsprüfung, Fehlerlog | `platform/gl.h`, `platform/platform.h` |
| `render/ppm.h` | PPM-Leser `P6`/`P7` (Kommentare, Maxwert, Zweierpotenz-Prüfung), Ergebnis RGBA8 in Dateizeilenfolge, Alpha-Kennung | nur Standardbibliothek |
| `render/mipmap.h` | Mip-Kette auf der CPU (2x2-Mittel) | |
| `render/texture_names.h` | Namensregeln: `_l`-Suffix, Vergleichs-/Ersatzendung, Normierung, Schlüssel ohne Groß-/Kleinschreibung | |
| `render/textures.h` | `TextureRegistry`: Name → ID, Zustände (angemeldet, geladen, hochgeladen), Vorladen, Alpha-Flag, Purge, Neuladen, Streaming-Textur | `core/files.h`, `ppm.h`, `gl_api.h` |
| `render/scene_state.h` | `ViewParams` (die 0x18 Dwords mit Namen), `DepthLayer`-Tabelle (3.3), abgeleitete Terme | `core/math.h` |
| `render/projection.h` | `project()`, `depth()`, `fog_factor()`, `additive_fade()`, `screen_vertex()`, Tiefenvorspannung | `scene_state.h` |
| `render/clip.h` | Polygon- und Linienclipping an Ebenen (Farbe und UV mitgeschnitten), bis 32 Ebenen | `core/math.h` |
| `render/lighting.h` | Vertexfarbe aus Normale, Grundfarbe, Lichtern; Rückseitentest | `core/math.h` |
| `render/passes.h` | `enum class Pass` (13 Werte), Tabelle `PassDesc` (Schlüssel, Mischart, Cull, Sortierung), `BlendMode`-Beschreibung als GL-Zustand | |
| `render/draw_queue.h` | Sammeln je Pass und Textur, sortierter Pass mit 0x400 Fächern, Flush-Arten | `passes.h` |
| `render/gl_backend.h` | Zustandsabbild Mischart → GL, Shaderpaar, Streaming-VBO, Zeichnen der Warteschlangen, Linien, Löschen | `gl_api.h`, `draw_queue.h` |
| `render/display.h` | logische Größe (640x480 bzw. Benutzermodus), Briefkasten-Rechteck, Modusliste, Vollbild | `platform/platform.h` |
| `render/renderer.h` | Fassade für das Spiel (4.3) | alle obigen |
| `render/stats.h` | Zähler je Bild (Dreiecke, Batches, Texturwechsel) für das Debug-Overlay | |

Shaderpaar (GLSL 1.20, Beschreibung, keine Implementierung): Attribute Bildschirmposition (x, y in Pixeln der logischen Fläche), `depth`, `rhw`, Farbe RGBA, Nebelfaktor, UV. Der Vertex-Shader rechnet `ndc = (2·x/W - 1, 1 - 2·y/H, 2·depth - 1)` und setzt `gl_Position = vec4(ndc, 1.0) / rhw`, damit GL perspektivisch korrekt interpoliert wie Direct3D bei `XYZRHW` (eine affine Interpolation wäre falsch). Der Fragment-Shader: `texel · farbe`, dann `mix(nebelfarbe, rgb, nebel)`; ohne Textur eine 1x1-Textur in Weiß. Die Bildschirmebene (Pass HUD) bekommt `rhw = 1/z` wie in `x87_physical_vertex`; bei gleicher Tiefe aller Ecken eines Polygons ist die Interpolation dann affin wie im Original.

Mischart → GL (Herleitung aus 3.5):

| Mischart | `glBlendFunc` | `glDepthMask` | Tiefenversatz | Wrap | Filter |
|---|---|---|---|---|---|
| 0 | `GL_ONE, GL_ZERO`, mit Pass 5 aktiv `GL_DST_COLOR, GL_ZERO` | true | 0 | `GL_CLAMP_TO_EDGE` | `GL_LINEAR_MIPMAP_LINEAR` / `GL_LINEAR` |
| 1 | `GL_ONE, GL_ZERO` | true | 0 | `GL_CLAMP_TO_EDGE` | wie 0 |
| 2 | `GL_ONE, GL_ONE` | false | `depth - 0.0003`, dazu `ZBIAS 1` | `GL_CLAMP_TO_EDGE` | wie 0 |
| 3 | `GL_ONE, GL_ONE` | false | `ZBIAS 16` | `GL_CLAMP_TO_EDGE` | wie 0 |
| 6 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | true | 0 | `GL_REPEAT` | wie 0, Nebelfarbe quadriert |
| 7 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | false | `depth - 0.0001`, dazu `ZBIAS 15` | `GL_REPEAT` | wie 0 |
| 8 | `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` | true | 0 | `GL_CLAMP_TO_EDGE` | `GL_NEAREST` / `GL_NEAREST`, keine Mipmaps |

- `ZBIAS` (D3D7: ganzzahlig 0 bis 16, Wirkung treiberabhängig) wird zu `glPolygonOffset(0, -k)` (Annahme, im Bildvergleich abstimmen).
- `GL_CLAMP_TO_EDGE` ist Kern seit 1.2; Direct3D-`CLAMP` entspricht ihm.
- Rückseiten: Direct3D `CULL_CW` entfernt Dreiecke, die auf dem Bildschirm im Uhrzeigersinn laufen. Die Abbildung `ndc.y = 1 - 2·y/H` lässt jeden Punkt an seiner Stelle auf dem Bildschirm, die sichtbare Windung bleibt also gleich (Beispiel A(320,50), B(500,400), C(140,400): Kreuzprodukt in y-unten-Koordinaten +126000, nach `y' = H - y` -126000, beide Male "im Uhrzeigersinn"). Daher `glFrontFace(GL_CCW)` mit `glCullFace(GL_BACK)`, die GL-Vorgabe (Herleitung, Test mit genau diesem Dreieck in R1).
- Tiefentest `GL_LEQUAL`, Löschwert 1.0; `glDepthRange(0, 1)`.
- `rs[0] & 0x40000` (Drahtgitter, ohne Textur) als Debugschalter `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)`.
- Halbes Pixel: Direct3D-7-Bildschirmkoordinate `sx` entspricht OpenGL-Fensterkoordinate `sx + 0.5` (Pixelmitten auf ganzen bzw. halben Werten); im Vertex-Shader oder beim Abbilden ausgleichen.

### 4.3 Kernschnittstelle (Skizze)

```cpp
// engine/render/scene_state.h
namespace restta::render {

// Ansichtszustand, Felder wie der 0x18-Dword-Block von SPPD_SetRenderState (D3D 0x10003810), mit Namen.
struct ViewParams {
    float near_z = 1.0f, far_z = 2.0f;      // [1], [2]
    float depth_min = 0.0f, depth_max = 1.0f; // [3], [4]: Ausschnitt des Z-Puffers
    float scale_x = 1.0f, scale_y = 1.0f;   // [5], [6]
    float center_x = 0.0f, center_y = 0.0f; // [7], [8]: Bildschirmpixel
    mat4 model, view;                       // [9], [10]
    std::vector<Plane> clip_planes;         // [11..13], höchstens 32
    uint32_t colour = 0xffffffff;           // [20]
    float terrain_detail = 0.72f;           // [21]
    uint32_t fog_colour = 0x00ca6138;       // [22], Vorgabe aus set_default_render_states_100058d0
    bool wireframe = false;                 // rs[0] & 0x40000
};

// Tabelle 0x560990 (10 Einträge): Tiefenebenen der Bildschirmansichten.
struct DepthLayer { float near_z, far_z, depth_min, depth_max; int priority; };
std::span<const DepthLayer> depth_layers();

// Aus ViewParams abgeleitet (fog_terms_x87): depth = depth_bias_a - depth_bias_b * w.
struct ProjectionTerms { float k, a, b; };
ProjectionTerms derive_terms(const ViewParams& v);

}  // namespace restta::render

// engine/render/projection.h
namespace restta::render {

struct ScreenVertex { float x, y, depth, rhw; uint32_t colour; uint8_t fog; float u, v; };

ScreenVertex project(const ViewParams& v, const ProjectionTerms& t, vec3 view_pos);  // 3.4
uint8_t fog_factor(float depth);            // > 0.997: (1 - depth) * 84999.4, sonst 255
float additive_fade(float depth);           // > 0.997: (1 - depth) * 333.331, sonst 1
float biased_depth(float depth, BlendMode m);  // Mischart 2: -0.0003, 7: -0.0001, nicht unter 0
ScreenVertex screen_vertex(const ProjectionTerms& t, vec3 pixel_pos);  // Physical: trunc, Tiefe aus z

}  // namespace restta::render

// engine/render/passes.h
namespace restta::render {

enum class Pass : uint8_t {  // Reihenfolge = Schlüssel aufsteigend (3.5)
    TerrainBase,  // Schlüssel 5
    Layer10, TerrainDetail /*15*/, Layer20, Layer25, Modulate50 /*Index 5*/, Layer100, Layer200,
    World /*400*/, Layer500, Additive /*600*/, AlphaSorted /*700*/, Hud /*800*/,
};
enum class BlendMode : uint8_t { Opaque0 = 0, Opaque1 = 1, Add2 = 2, Add3 = 3, Alpha6 = 6, Alpha7 = 7, Hud8 = 8 };
struct PassDesc { uint16_t key; BlendMode blend; bool cull_cw; bool sorted; uint8_t layer_index; };
const PassDesc& pass_desc(Pass p);
Pass pass_from_layer_index(int index);  // Index 0..12 wie SPPD_EnableLayer / RenderFVFPolygonLayer

}  // namespace restta::render

// engine/render/textures.h
namespace restta::render {

using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0xffffffff;

struct TextureNameRules {
    bool low_res_all = false;      // SPPD_SetLowResTextureState
    bool low_res_effects = true;   // SPPD_SetLowResEffectTextureState, Vorgabe nach SPPD_Create
    std::string compare_ext, replace_ext;  // SPPD_SetTextureComparison/ReplaceExtension
};
std::string apply_name_rules(std::string_view name, const TextureNameRules& r);  // 3.9 Schritte 1 und 2

class TextureRegistry {
public:
    explicit TextureRegistry(const files::FileSystem& fs);
    TextureId get_id(std::string_view name, bool create = true);  // wie SPPD_TextureGetID, Regeln angewandt
    bool has_alpha(TextureId id) const;                           // P7
    void set_preload(bool on);
    void ensure_uploaded(TextureId id);                           // spätestens beim Zeichnen
    void reload(TextureId id);                                    // SPPD_ForceTextureL2
    void purge();                                                 // SPPD_PurgeTextures: alle IDs ungültig
    TextureId create_streaming(int width, int height);           // Videobild
    void update_rgb(TextureId id, const uint8_t* rgb, int stride);
    TextureNameRules& rules();
};

}  // namespace restta::render

// engine/render/renderer.h
namespace restta::render {

struct PolyVertex { vec3 pos; uint32_t colour; float u, v; };  // ARGB wie D3DCOLOR
enum class PolyKind { World, WorldNoFog, Alpha, AlphaNoFog, Additive };
struct NearBlend { float near_z, scale; };

struct MeshView {                   // aus dem Modell-Subsystem, ohne Dateiformat
    std::span<const vec3> positions;
    std::span<const MeshTriangle> triangles;  // Textur, Flächennormale, beidseitig, drei Indizes
    std::span<const vec3> vertex_normals;     // falls vorhanden (Layout im Original vermutet)
    std::span<const vec2> uvs;
    float fade_distance = 0; bool no_fade = false;
};
struct Light { vec3 direction; float intensity; vec4 colour; };

class Renderer {
public:
    bool init(platform::Window& window, const files::FileSystem& fs);
    void shutdown();

    // Anzeige
    void set_logical_size(int w, int h);       // 640x480 Front End, sonst Benutzermodus (SPPD_Modify)
    std::vector<DisplayMode> display_modes() const;
    void begin_frame();                        // entspricht EndScene des Vorgängers + Present + BeginScene
    void end_frame();                          // Flush aller Pässe, Linien, swap
    void clear(bool colour, bool depth, uint32_t argb);

    // Ansicht
    void set_view(const ViewParams& v);        // SPPD_SetRenderState
    const ViewParams& view() const;            // SPPD_GetRenderState
    void enable_pass(Pass p, bool on);         // SPPD_EnableLayer

    // Zeichnen (Punkte im Sichtraum, außer submit_screen_polygon)
    void submit_polygon(PolyKind k, std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask);
    void submit_polygon_layer(Pass p, std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask);
    void submit_polygon_near_blend(std::span<const PolyVertex> v, TextureId t, uint32_t clip_mask, NearBlend nb);
    void submit_screen_polygon(std::span<const PolyVertex> v, TextureId t);  // HUD, Pixel + Tiefe
    void draw_line_world(vec3 a, vec3 b, uint32_t ca, uint32_t cb);
    void draw_line_view(vec3 a, vec3 b, uint32_t ca, uint32_t cb);
    void draw_mesh(const MeshView& m, const mat4& model_view, vec4 ambient,
                   std::span<const Light> lights, uint32_t clip_mask, bool always_alpha);
    void submit_terrain_batch(std::span<const TerrainVertex> v, std::span<const uint16_t> idx,
                              TextureId base, TextureId detail);  // Pässe TerrainBase und TerrainDetail
    void set_terrain_ambient(uint32_t argb);  // SPPD_SetTerrainAmbientColour

    // Abschicken
    void flush(bool include_hud);              // SPPD_Flush / SPPD_FlushNoHud
    void flush_alpha();                        // SPPD_FlushAlpha
    void flush_hud();                          // SPPD_FlushHUD

    TextureRegistry& textures();
    const FrameStats& stats() const;
};

}  // namespace restta::render
```

### 4.4 Datenfluss

1. Start: Plattform öffnet Fenster und GL-Kontext; `Renderer::init` lädt GL-Funktionen, baut das Shaderpaar, die 1x1-Weißtextur und die Pässe. Logische Größe 640 x 480 (Front End).
2. Laden: Spielcode und Nachbarn melden Texturen per Name an (`get_id`); mit Vorladen liest `ppm.h` über `core/files` sofort und lädt hoch, sonst beim ersten Zeichnen.
3. Je Bild (Ablauf vom Nachbarn Start/Schleife): `begin_frame`; je Ansicht in Reihenfolge `set_view` (Tiefenebene oder 3D-Kamera), dann Zeichenaufrufe der Knoten mit `flush(false)` nach jedem Rückruf und `flush_alpha` + `flush_hud` je Knoten (wie `view_draw`); `end_frame` schickt den Rest und tauscht die Puffer.
4. Innen: Zeichenaufruf → CPU: Clipping (`clip.h`) → Projektion, Nebel, Licht (`projection.h`, `lighting.h`) → Warteschlange je Pass und Textur bzw. Sortierfach (`draw_queue.h`) → beim Flush `gl_backend.h`: Zustand je Mischart, Streaming-VBO, `glDrawElements(GL_TRIANGLES)` bzw. je sortiertem Polygon ein Fächer.

Unterschied zum Original, gewollt: Das Bild wird am Ende des eigenen Frames gezeigt statt am Anfang des nächsten (eine Frame weniger Verzögerung). Inhalt und Reihenfolge innerhalb des Bildes bleiben gleich.

### 4.5 Abhängigkeiten

- braucht: `platform/platform.h` (Fenster, `gl_proc`, Größe, Vollbild; neu: Liste der Bildschirmmodi), `platform/gl.h`, `core/files.h`, `core/math.h` (`mat4` spaltenweise; die Matrizen des Originals passen ohne Umrechnung, 4.3), `core/log.h`.
- wird gebraucht von: Ablauf/Ansichten, Oberfläche und Schrift, Effekte, Modelle, Terrain, Video, Debug-Overlay.

## 5. Testideen

### 5.1 Ohne Spiel (in `engine/tests/`, Spieldaten über `RESTTA_DATA`, sonst übersprungen)

- PPM: kleine Puffer im Test selbst (P6, P7, Kommentar im Kopf, Kommentar zwischen Zahlen, Maxwert 255, falsche Magie, zu kurze Daten, keine Zweierpotenz). Mit `RESTTA_DATA`: alle 5558 Dateien lesen; Zahlen aus 2.1 (4864 P6, 694 P7, 859 mit Kommentar, nur Zweierpotenzen) müssen herauskommen.
- Namensregeln: `sprites/effects/smoky.ppm` mit Effekte-niedrig → `sprites/effects/smoky_l.ppm`; `interface/x.ppm` bleibt; alle-niedrig hängt überall an; Ersatzendung wird im kleingeschriebenen Namen an der ersten Fundstelle eingesetzt; mit `RESTTA_DATA` prüfen, dass zu jeder `_l`-Anfrage aus `sprites/effects` eine Datei existiert.
- Projektion: `derive_terms` für alle 10 Tiefenebenen; `depth(near) = depth_min`, `depth(far) = depth_max`; Zahlenbeispiel Eintrag 6: Nebelbeginn bei Entfernung ≈ 178.3; `fog_factor(0.997) = 255`, `fog_factor(0.9999) = 8`; `additive_fade` stetig bei 0.997; Vorspannung nicht unter 0.
- Clipping: Quadrat gegen eine Ebene, gegen vier Ebenen eines Sichtvolumens, ganz außen (0 Ecken), Interpolation von Farbe und UV, Linie halb außen.
- Licht: Grundfarbe ohne Licht, ein Licht frontal und abgewandt, Klemmen auf 255, Rückseitentest mit und ohne beidseitig.
- Sortierung: Fachberechnung (`round(0x400·s)`, höchstens 0x3ff), Reihenfolge fern nach nah, gleiche Werte stabil.
- Pass-Tabelle: Schlüssel aufsteigend, Index 0..12 wie `SPPD_EnableLayer`, Mischart je Pass wie 3.5.
- Vergleich mit dem Original ohne Spiel: dieselben Formeln einmal mit x87-Inline-Assembler (nur Testcode unter Win32, wie `fog_terms_x87`) und einmal in C++ rechnen; Abweichung höchstens 1 ulp bzw. 1 im Byte.

### 5.2 Nur im Spiel bzw. mit GL

- Rauchtest GL: Fenster, ein Dreieck je Mischart, Tiefentest, Rückseiten (bekannte Windung), Briefkasten bei 16:9; auf dem Build-Rechner und XP-Testrechner (XP, GeForce 7800 GTX, GL 2.1.2).
- Hauptmenü: Hintergrund, Schrift, Tooltips in der richtigen Ebene (Tiefenebenen 0 bis 5).
- Einsatz: Nebelgrenze, additive Triebwerke ohne Aufhellung in der Ferne, durchsichtige Objekte nach Tiefe, HUD scharf (Punktfilter).

### 5.3 Gegen das Original vergleichen

- **Aufzeichnen und Abspielen** (stärkster Weg): Die vorhandene Weiterleitungs-`D3D.dll` (`src/d3d/forward.cpp`, Sprung-Thunks vor jeden Export) kann jeden `SPPD_*`-Aufruf mit Argumenten und den referenzierten Vertexdaten in eine Datei schreiben, während das Original-Spiel läuft. Ein Abspielwerkzeug füttert denselben Strom in den neuen Renderer (Fenster außerhalb des Bildschirms) und speichert Bilder; verglichen wird mit Screenshots desselben Frames aus `tools/run.ps1`. Damit lassen sich Mischarten, Nebel, Sortierung und Projektion Bild für Bild prüfen, ohne dass das restliche Spiel schon nachgebaut ist.
- Zahlenvergleich: `SPPD_GetSystemRenderState` (0x200 Dwords) im laufenden Original mitschreiben und mit `derive_terms` vergleichen.
- Gegenprobe wie bisher: Screenshots aus dem Original (`tools/run.ps1 -Off all`) und dem Neubau an denselben Stellen; Abweichungen erst bei Halbpixel, Filter und `ZBIAS` suchen.

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| R1 | GL-2.1-Grundlage | `gl_api.h`: Funktionszeiger, Version, Shaderpaar laden, 1x1-Weißtextur, Streaming-VBO, Zustandswechsel je Mischart (Tabelle 4.2), Briefkasten über Viewport/Scissor | M | Testprogramm zeichnet je Mischart ein Dreieck, das Rückseiten-Testdreieck aus 4.2 verschwindet mit Cull und erscheint ohne; läuft auf dem Build-Rechner und XP-Testrechner (Log nennt 2.1.2), `check_xp.py` passt, keine GL-Funktion über 2.1 ohne Prüfung |
| R2 | PPM-Leser und Mipmaps | `ppm.h`, `mipmap.h`, Tests 5.1 | S | Tests grün; mit `RESTTA_DATA` alle 5558 Dateien gelesen, Statistik wie 2.1 |
| R3 | Texturnamen und Registry | `texture_names.h` (rein, getestet), `textures.h` mit Zuständen, Vorladen, Purge, Neuladen, Alpha-Flag, Streaming-Textur | M | Namenstests grün; Registry lädt ein Menübild über `core/files` und zeigt es im Testfenster |
| R4 | Ansichtszustand, Projektion, Nebel | `scene_state.h`, `projection.h`, Tiefenebenen-Tabelle | S | Tests 5.1 (Zahlen aus 3.3 und 3.4) grün, x87-Vergleich unter Win32 |
| R5 | Clipping | `clip.h`: Polygon (Farbe, UV), Linie, bis 32 Ebenen | M | Tests 5.1 grün, keine Allokation je Aufruf |
| R6 | Pässe und Warteschlange | `passes.h`, `draw_queue.h`, sortierter Pass mit 0x400 Fächern, Flush-Arten wie 3.5 | L | Tests für Pass-Tabelle und Sortierung grün; Testszene mit überlappenden Alpha-Quads zeigt Maler-Reihenfolge |
| R7 | Polygone, Linien, HUD | `submit_polygon*`, `submit_screen_polygon`, `draw_line_*` auf R4 bis R6 | M | Testszene: Weltquad mit Nebel, additives Quad mit Fernausblendung, HUD-Quad scharf; Bild gegen Erwartung |
| R8 | Modelle | `lighting.h`, `draw_mesh` (Rückseitentest, Licht, Nebel je Knoten, Ausblendung, Alpha-Weg) gegen `MeshView` | L | Lichttests grün; ein Modell aus dem Modell-Subsystem (oder Testwürfel) erscheint beleuchtet; Schnittstelle mit dem Modell-Agenten abgestimmt |
| R9 | Anzeige und Modi | `display.h`: logische Größe, 640x480 Front End, Benutzerauflösung, Vollbild, Modusliste (Plattform-Erweiterung beantragen) | M | Wechsel Fenster/Vollbild und 640x480/Benutzermodus ohne Neustart; Mausrechteck stimmt (an Eingabe-Agent) |
| R10 | Terrain-Stapel | `submit_terrain_batch`, Umgebungsfarbe, Multiplikation über Pass 5 | S | zwei Texturen auf einem Testgitter, Umgebungsfarbe wirkt; Unterteilung kommt vom Terrain-Agenten |
| R11 | Aufzeichnung und Abspielen | Aufzeichner in der Weiterleitungs-DLL (Haupt-Checkout, eigener Auftrag), Dateiformat, Abspieler `tools/` gegen `Renderer`, Bildvergleich | L | Ein aufgezeichnetes Menübild und ein Einsatzbild werden abgespielt; Pixelabweichung gemessen und im Log |
| R12 | Statistik und Debug | `stats.h`, Drahtgittermodus, Zähler je Pass | S | Overlay-Werte plausibel (Dreiecke, Batches, Texturwechsel) |

Reihenfolge: R2, R4, R5 sofort parallel (rein); R1 parallel dazu; R3 nach R1+R2; R6 nach R1; R7 nach R4 bis R6; R8 und R10 nach R7; R9 nach R1; R11 jederzeit, nützt ab R7.

## 7. Offene Fragen

1. Welcher Aufruf setzt den Ansichtszustand der 3D-Kamera im Einsatz (Maßstab, Mitte, Ebenen, Matrizen)? Die belegten `SetRenderState`-Aufrufer setzen nur Tiefenebenen der 2D-Ansichten und die Terrain-Detailstufe. Kandidat: Kamera-/Ansichtsfunktionen um `fn_4edb00` und `view_create` `0x535ab0`.
2. Vorzeichen von Maßstab y in der 3D-Kamera: zeigt y im Sichtraum nach oben oder unten? Für das Cull-Mapping in 4.2 ist es egal (dort zählt die Windung auf dem Bildschirm), für die Kamera-Matrix des Neubaus nicht.
3. Wird `SPPD_EnableLayer(5, ...)` im Einsatz an- oder ausgeschaltet (Kandidat `entry_d2_message_481da0`), und welcher Terrainstapel trägt Großtextur bzw. Oberflächentextur? Davon hängt ab, ob das Terrain multipliziert oder überschrieben wird.
4. Welche Werte setzt `fn_4edb00` für "Effekte niedrig" (`+0x98`) bei normalen Optionen? Ohne Aufruf lädt das Original Effekte mit `_l`.
5. Wer ruft `SPPD_ClearScreen`, und wird überhaupt je Bild gelöscht? Falls nicht, deckt der Himmel/das Terrain alles ab, und Menüs malen über das alte Bild.
6. Feld `+0x18` des Kameraobjekts (Sortierfaktor des Alpha-Passes) und `+0xa8` (Terrain-Detail): Wert und Herkunft.
7. Indizes 14 bis 19 des Ansichtszustands: Bedeutung offen.
8. Vollständiges Layout `tag_spw_dobjnode` und Vertexsatz (0x24 Byte): mit dem Modell-Agenten klären (Normale und UV-Lage).
9. Lichtstruktur: Felder `+0x34`, `+0x40`, `+0x5c`, `+0xa0..+0xa8` belegt im Gebrauch, Herkunft (Exe-Seite) offen; `0x10039fa8` (Gegenrichtung) und `0x100ba008` (dessen Stärke, aus Kamera `+0x148`) offen.
10. Werden je Einsatz mehr als 0x400 Textur-IDs angemeldet (Fachüberlauf im Original)? Zählen mit der Aufzeichnung (R11).
11. Mipmaps: War "AutoMipMap" bei den Spielern üblicherweise an (Vorgabe im Dialog 0x65: `+0x1a4 = 1`)? Davon hängt ab, ob der Neubau standardmäßig mit Mipmaps filtert.
12. `ZBIAS`-Werte 1, 2, 15, 16 auf `glPolygonOffset` abbilden: Faktor nur per Bildvergleich bestimmbar.
13. Plattform: Liste der Bildschirmmodi fehlt in `platform.h`; Antrag an den Plattform-Agenten (Breite, Höhe, Farbtiefe; unter XP `EnumDisplaySettings`).
