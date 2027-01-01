# Texturen, Anzeige, Terrain, Video, Stubs (3.9 bis 3.13)

Teil von [docs/engine/renderer.md](../renderer.md).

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
- Fenster: Rückpuffer in Spielgröße, `Blt` in den Client-Bereich; Vollbild: Flip-Kette. Eigene Abweichung des Referenz-Builds (#3248): im Vollbild Menü 4:3 mittig mit schwarzem Rand (`d3d::letterbox_screen`, `src/d3d/letterbox.h`, `docs/renderer.md`).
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
