# Renderer: SPPD-Schnittstelle der D3D.dll und Abbildung auf OpenGL 2.1: Verhalten des Originals (3)

Teil von [docs/engine/renderer.md](../renderer.md).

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
