# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1: Kurzfassung, Zweck, Formate (0 bis 2)

Teil von [docs/engine/renderer.md](../renderer.md).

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
