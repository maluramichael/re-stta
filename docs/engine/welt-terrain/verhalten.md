# Verhalten des Originals (3)

Teil von [docs/engine/welt-terrain.md](../welt-terrain.md).

## 3. Verhalten des Originals

### 3.1 Ladeablauf (belegt, `terrain_load_4efc80` und Aufrufer `fn_4edb00`)

1. `terrain_precache_4024e0("Export/Terrain/<karte>")`: Log ">> Begin terrain precaching...", Renderer `+0x90`, Dauer im Log.
2. `terrain_load_4efc80(0x5b7e90)`:
   1. Log `"Loading terrain: [%s]...\n"`, Arbeitsspeicher 6000000 Byte (`STMISCONT_TerrainLoadMem`) für die Rohdaten.
   2. POW öffnen, sonst Abbruch `"Fail to open terrain POW file [%s]!"`.
   3. `fn_545d60`: `TERI`, `TZFD`, `TSUR`, Materialtabelle, Oberflächentexturen laden (Gerät `+0x7c`). Ohne `TERR` Meldung `"Fail to find the terrain: %s \n(powr: SPW_LoadTerrainData)"`.
   4. `dobjsample.dat` lesen.
   5. `fn_546480`: Modelle und Instanzen nach Szene (`+0x84` des Kontexts, global `0x5b7f14`), Texturen der Modelle laden.
   6. Instanz-Kugelbaum bauen (`sphere_tree_build_and_store_54a970`, Wurzel nach Szene `+0xec`), sonst Abbruch `"Fail to initialise the terrain feature tree for [%s]!"`.
   7. Himmel einpassen (`vertex_array_recenter_scale_4efa50`, 3.5).
   8. Terrain-Laufzeitdaten bauen (`fn_544720`, Großtexturen über `fn_543820`) und beim Renderer anmelden (Tabelle `+0xc8` = `SPPD_InitTerrain`).
3. `feature_class_lookup_4f2070`, `tree_mask_collect_field_ec_54a480`, Strahlmaske `0x40`, Terrain-Detailstufe aus den Optionen (`terrain_lod_set_403070`: Stufe 0, 1, 2 ergibt 0.64, 0.72, 0.83 aus `0x560790`, `0x560794`, `0x560798`, Log `"MISSCONT: Setting Terrain LOD to %d."`).

Zeichenrückrufe der Ansicht, Reihenfolge der Anmeldung in `fn_4edb00` (belegt; die Sortierschlüssel von `sorted_entry_add_38_535c60` sind nicht ausgewertet): `return_1_402d00`, Terrain-Vorbereitung (`terrain_render_setup_get`, Export `SPPD_TERRAIN_RenderTerrainDataSetup` `D3D 0x1000e230`), Licht (`light_refresh_at_node_494480`), Terrain zeichnen (`SPPD_TERRAIN_RenderTerrainData` `D3D 0x1000e6c0`), Kartenobjekte (`bsp_render_begin_54c710` `STTA 0x54c710`), dynamische Objekte (`scene_cull_profiled_540b50` `STTA 0x540b50`), Editor-Ansicht des Wegnetzes (`netnode_editor_draw_48d000`), Glühsprites (`view_nodes_draw_539b50`).

### 3.2 Terrain-Laufzeitdaten (belegt, `fn_544720`)

Einheiten: alle Längen der Datei mal 0.01 (`0x55c31c`), also Meter (vermutet, passt zu Einheitengrößen). z zeigt nach oben (Bodenstrahlen laufen von z = 600 bzw. 1000 nach unten, 3.7).

| Größe | Wert | Beleg (Feld der Terrainstruktur, global `0x860a00`) |
|---|---|---|
| Gitterschritt g | 500 · 0.01 = 5.0 | `+0x1da8`, Kehrwert `+0x1dac` |
| Zellkante c | 4 · g = 20.0 | `+0x1db0` (`0x55c3b0` = 4.0), Kehrwert `+0x1db4` |
| halbe Zellkante | 10.0 | `+0x1db8` |
| halbe Kartengröße | dx · c / 2, dy · c / 2 | `0x86278c`, `0x862790` |
| Gitterpunkte | (4·dx + 1) x (4·dy + 1), höchstens 257 x 257 = 66049 | `+0x1d9c`, `+0x1da0`, `+0x1da4` |
| Weltbereich | x in [0, dx·20], y in [0, dy·20] plus Versatz `TERI+0x20..0x28` | `grid_tri_height_544540` (Grenzprüfung) |

Gitterpunkt (16 Byte im Original):

| Feld | Inhalt | Beleg |
|---|---|---|
| Höhe | `TZFD[k]` · 0.01 | `fn_544720` |
| Rauheit | Betrag der Abweichung vom Mittel der Nachbarn mal 0.5, stufenweise mit Schritt 1, 2, 4 | `terrain_roughness_543140` `STTA 0x543140` |
| Detailflag | `0xa0` an Punkten mit (x mod 4, y mod 4) = (0, 0) oder (2, 2), sonst 0 | `fn_544720` (Grundnetz der adaptiven Auflösung) |
| Randabblendung | 255 am Rand; innen bei Abstand d < 10 Punkten zum nächsten Rand 255 · (1 - 0.1·d), mindestens 1; sonst 0 | `fn_544720` |
| Farbe | `0xff000000 | RGB` aus `dobjsample.dat` | `fn_544720` |

Je Zelle (dx·dy Stück, 0x74 Byte): Lage, Oberflächenwert aus `TSUR`, Großtextur `tsource/mar%02d%02d128.ppm` mit (x >> 3, y >> 3), Großtextur-UV-Versatz ((x & 7) · 0.125, (y & 7) · 0.125), Höhen-Min/Max des 4 x 4-Blocks (`grid_min_max_543e20`), Randflags (`grid_cell_init_5434c0`). Darüber ein Viererbaum bis 1 x 1 (`grid_downsample_until_1x1_543bd0`, Wurzel `0x860a18`), genutzt für Strahltests (3.7) und die Sichtprüfung in der `D3D.dll`.

Dreiecke: je Gitterquadrat zwei, die Diagonale wechselt im Schachbrettmuster (`grid_build_table_normals_5427a0` `STTA 0x5427a0`, `grid_patch_ray_hit_549af0` `STTA 0x549af0`). Flächennormalen beider Dreiecke liegen je Quadrat vor (`+0x1dd0`, 24 Byte).

Oberflächen-UV je Zelle (belegt, `grid_tables_init_543c70`, zweite Tabelle ab `+0x1718`, 8 x 25 Paare): Für Punkt (Zeile m, Spalte n) des 5 x 5-Punktblocks einer Zelle ist M = m · 0.25, N = n · 0.25 (`0x55c418`). Grundwert X = N, Y = M. Bit 29 gesetzt: X = 1 - M, Y = N (Drehung). Danach Bit 31: X = 1 - X; Bit 30: Y = 1 - Y. Ausgabe u = X, v = 1 - Y.

Großtextur-UV (belegt, erste Tabelle ab `+0x145c`, 5 x 5 Einträge zu 0x1c Byte): je Punkt (Zeile i, Spalte j) u-Schritt j · 0.03125 (`0x55ca10`), v-Schritt i · (-0.03125) (`0x55ca14`), Lageversatz (j - 2) · g und (i - 2) · g, Gitterindex i · Gitterbreite + j, Maske (1 << j) + (1 << (i + 5)). Die Zelle selbst trägt den Versatz ((x & 7) · 0.125, (y & 7) · 0.125) (`fn_543820`). Eine Großtextur (128 x 128 Pixel) deckt damit 8 x 8 Zellen. Das negative Vorzeichen in v gegenüber dem positiven Zellversatz ist nicht aufgelöst (offene Frage 1); die D3D-Seite addiert "UV aus der Quelle plus `[0x100bb280]`/`[0x100bb29c]`" (`D3D 0x1000d970`), welche Zellfelder dort stehen, ist nicht geprüft.

Zeichnen in der `D3D.dll` (belegt): `terrain_fill_patch_dual_1000dc80` `D3D 0x1000dc80` schreibt jedes Feld in zwei Stapel, einen für die Großtextur der Zelle (`[patch+0x20]`) und einen für die Oberflächentextur (`[patch+0x1c] & 0x1fffffff`). Je Eckpunkt (`D3D 0x1000d970`): Stapel 1 mit Großtextur-UV und Farbe = Umgebungsfarbe des Terrains (`0x1002847c`), Stapel 2 mit Oberflächen-UV aus der Ausrichtungstabelle und Farbe `0xffffffff`; in beiden ein Specular-Alpha aus der Tiefe z (über einer Schwelle `0x100231cc`: (1 - z) · `0x100231d0`, sonst `0x100231b8`), bei Randabblendung höchstens 255 - Randbyte. Unter D3D7 ist das Specular-Alpha der Eckpunktnebel (vermutet: Terrain blendet mit der Entfernung und zum Kartenrand hin in den Nebel). Wie die beiden Stapel gemischt werden (Reihenfolge, Mischmodus, Rolle der `dobjsample`-Farbe), ist offen. Adaptive Auflösung: Punkte werden je Bild nach Rauheit und Entfernung zur Kamera ein- und ausgeschaltet (`terrain_cell_update_10013c00`, `terrain_cell_toggle_10013d40`, `terrain_cell_propagate_100139b0`, Abstandstest `point_distance_test_10013b80` mit Faktor `+0x1dd4` aus Optionsstufe und Kamera). Umgebungsfarbe des Terrains `SPPD_SetTerrainAmbientColour` `D3D 0x1000e8d0`, beim Init `0xffffffff`.

### 3.3 Kartenobjekte zur Laufzeit (belegt, `fn_546480`)

- Modell (Tabelle `0x869d5c`, 0x70 Byte je Eintrag, höchstens 500): Name, Klasse, Teile, Hüllkugel, Liste der Instanzen, Klassenflags `+0x40`.
- Instanz (0xd0 Byte): Name `+8`, Nummer `+0x1c`, Flags `+0x20`, Matrizen `+0x2c` und `+0x6c`, Skalierung `+0xac`, Modell `+0xb4`, Teil-/Detailwahl `+0xb8`, Farben je Teil `+0xc4`.
- Instanzflags: Bit 2 schließt von Strahl- und Bodenabfragen aus (`fn_548fb0`, `ground_height_objects_488fd0`, `obj_sphere_walk2_549650`); Bit 4 wird von Missionsskripten gesetzt und gelöscht, um Objekte zu verbergen (`c2m2_hide_objects_visit_grid_4c4650` `STTA 0x4c4650`, vermutet: ausgeblendet).
- Suche für Skripte (belegt): nächste Instanz zu einer Lage nach Klassen- oder Modellname ohne Groß-/Kleinschreibung (`tree_nearest_by_name1c_54a9a0` `STTA 0x54a9a0`), nach Instanzname (`tree_nearest_by_name8_54ac60`), Rückruf für alle Treffer (`tree_call_by_name1c_54abb0`), Suche per Schlüssel (`tree_find_by_key_54a3b0`).
- Klassen mit zerstörtem Gegenstück liegen als eigene Klassen vor (`Bridge`/`Bridge Damaged`, `Building`/`Building Damaged`, `Bug Hole`/`BugHoleClosed`); das Umschalten steuert das Spiel (vermutet über die Flags oben).

### 3.4 Kamera (belegt, soweit nicht anders gekennzeichnet)

Kameraobjekt: global `0x5b7f18` (`global_5b7f18_get` `STTA 0x4f0090`), Lage `+0x18..+0x20`, Quaternion `+0x24`. Die Spielkamera ist ein Zustand mit eigenem Objekt (Feldnamen nach Referenz-Build):

- `camera_update_47bfa0` `STTA 0x47bfa0`, je Bild: Schwerpunkt und Ausdehnung der Auswahl (`centroid_or_cleanup_47c470`, z plus 2.0), Entfernung = größter Abstand geteilt durch Sichtfeldwerte des Geräts, geklemmt auf [15, 50] (`list_max_dist_47c670`), Neigung aus dem Mittelvektor (`camera_pitch_from_list_47c3f0`). Mit Bit 0 in `+0xc` Winkel dem Ziel nachführen (`camera_angles_to_target_47c230`, `camera_follow_step_47c050`, bis zu fünf Schritte mit Zeitanteil `frame_seconds_avg`), sonst Kreisbahn um das Ziel (`orbit_pos_47c790`, Versatz `orbit_target_offset_47bd50`). Danach Begrenzung (`clamp_xy_camera_points_47c310`), Mindesthöhe 2.0 über dem Boden (`obj_raise_to_ground_47c390`, `0x55c358`), Übernahme ins Kameraobjekt (`camera_apply_view_47be00`).
- Kartengrenzen für die Kamera (`camera_points_4f02a0` `STTA 0x4f02a0`): min = Terrainversatz, max = (Gitterpunkte x · g, Gitterpunkte y · g, z + 1000) plus Versatz. Das reicht einen Gitterschritt über den letzten Punkt hinaus (c1m1a: 121 · 5 = 605, Terrain endet bei 600); die Engine übernimmt das bewusst oder klemmt auf 600, Entscheidung beim Bildvergleich. `clamp_to_camera_42fd80` klemmt Punkte mit Rand 15.0 (`0x55c4e4`) in diesen Bereich.
- Skriptkamera (`camera_control_setup_4f18b0`, `camera_control_flag1_set_4f19e0`, `camera_control_update_4f1c20`, `camera_control_end_4f1bc0`, `camera_control_timer_4f3950`): Fahrt von Start nach Ziel entlang der normierten Richtung über die Dauer `0x5b8600`, Drehung per nlerp zur Zielquaternion, Eingabesperre während der Fahrt, Nachrichten an Oberfläche und Missionsskript (`0x636`, `0x62c`, `0x931`, ...), Ende "MC: Camera Control End".
- Kreisbahn-Kamera (`orbit_camera_update_4ed6e0` `STTA 0x4ed6e0`): Winkel wächst um `frame_seconds_avg` · 0.05, Radius pendelt zwischen 76 und 170. Wofür sie benutzt wird, ist offen.
- Projektion (belegt in `fn_4edb00`): waagerechtes Sichtfeld 0.6981317 rad (`0x3f32b8c2` = 40 Grad), senkrechtes daraus über das Seitenverhältnis der Anzeige (`atan_ratio_tan_tan_535640` `STTA 0x535640`). Ferne Ebene = Kontext `+0xf0` (`0x5b7f80`) = Sichtweite des Levels (Leveltabelle `+0x58`, 100 bis 1200 m). Nahe Ebene vermutet 1.0 (Argument `0x3f800000` im selben Aufruf, Zuordnung nicht geprüft).

- Landungsflug (belegt): Das Landungsschiff führt die Kamera (`CameraLock`/`CameraTrack`, je Bild Lage des Modells + Versatz). Beim Öffnen der Tür legt das Missionsskript auf Nachricht `0x92c` die Klasse `SSDropShipLeave` (`0xf4`, `ssdropship_leave_message_50f730`) an: Sie setzt das Tempo der Sequenz auf 0 (`0x51cbf0`), schickt je 0,8 s (`0x55c330`) eine Einheit aus dem Schiff, wartet danach 2 s (`0x55c358`) und gibt beim Ende das Tempo zurück, schickt `0xc1a` an das Schiff (Folgen aus, `+0x90` = 0), gibt Kamera und Eingabe frei und setzt die Kamera auf den Trupp. Den Start des Schiffs sieht man darum in der Spielansicht; die Sequenzkamera kommt nie über den Kartenrand. Die Engine hält nur die Kamera für dieselbe Zeit fest (`mission/sequence_commands.cpp`, `disembark`); Abweichung: die Sequenz läuft weiter und der Trupp steht schon.

Eingaben, die Winkel und Entfernung der Spielkamera ändern (Drehen, Zoomen, Schwenken), sind noch nicht belegt.

### 3.5 Himmel (belegt, `vertex_array_recenter_scale_4efa50` und `bounding_sphere_tree_build_54a750`)

Die Instanz der Klasse `Sky` (`0x5ad724`) kommt nicht in den Instanzbaum, sondern nach `0x5c7dc4`. Beim Laden: Eckpunkt mit der größten z bekommt UV (1/128, 1/128) (`0x3c000000`), ebenso alle Eckpunkte von Flächen, deren Eckpunkte alle diese UV hatten (vermutet: Naht am Pol vermeiden). Dann werden alle Eckpunkte auf die Mitte (Kugelmitte x, y, kleinstes z) verschoben und so skaliert, dass der weiteste Punkt bei (ferne Ebene - 1) liegt. 19 Karten haben genau eine `Sky`-Instanz, 6 keine (`c1m1a`, `c1m1b`, `c1m1d`, `c1m7`, `c3m1`, `c3m7`; Messung über die `FOBI`-Klassennamen), die Engine muss beide Fälle können. Gezeichnet wird der Himmel getrennt am Ende des Objektlaufs (`bsp_render_walk_54aeb0`, "zeichnet die Stapel von 0x5c7dc4"). Ob er der Kamera folgt, ist offen.

### 3.6 Sichtbarkeit

- **Kartenobjekte** (belegt): `bsp_render_begin_54c710` setzt Kameramatrizen, `bsp_render_walk_54aeb0` holt die Ebenen der Sichtpyramide vom Gerät und läuft ab der Wurzel `bsp_node_walk_54adc0` `STTA 0x54adc0` mit Maske (1 << Ebenenzahl) - 1. Je Knoten und gesetztem Bit k: `plane_side_54ad60` liefert 1 (ganz innen, Bit löschen), 0 (ganz außen, Zweig verwerfen) oder -1 (schneidet, Bit bleibt). Blätter: `bsp_leaf_process_54bc90` mit Detailstufe nach Entfernung (`level_by_threshold_535860` `STTA 0x535860`, 7 Stufen, Schwellen `0x55c9dc` bis `0x55c9cc`), Eckpunktfarbe plus Lichter, Ebenentest je Fläche.
- **Dynamische Objekte** (belegt): `objects_frustum_cull_540ce0` `STTA 0x540ce0`: Kugel (Mitte, Radius `+0xcc`) vor allen Ebenen; `fn_540eb0` wählt bis zu 4 Lichter je Objekt und die Detailstufe. Registry `ObjectCull` (Vorgabe 157.0, mit Quadrat nach `0x5c6b90`/`0x5c6b94`) und `ObjectRadius` (Vorgabe 4.0 nach `0x5c6b98`) werden in `fn_4edb00` gesetzt; wo sie gelesen werden, ist offen (vermutet: Entfernungsgrenze und Mindestradius).
- **Terrain** (belegt): Sichtprüfung und Auflösung in der `D3D.dll` je 4 x 4-Feld (3.2).

### 3.7 Abfragen und Kollision (belegt)

| Abfrage | Original | Regel |
|---|---|---|
| Höhe am Punkt (x, y) | `grid_tri_height_544540` `STTA 0x544540` (43 Aufrufer) | Gitterquadrat floor(x/g), floor(y/g); Dreieck nach Lage im Quadrat und Schachbrett; Höhe aus der Ebene. 0 (kein Treffer) außerhalb [0, dx·c] x [0, dy·c] |
| Normale am Punkt | `grid_tri_vec3_543f60` `STTA 0x543f60` | Normale des getroffenen Dreiecks |
| Bodenhöhe mit Objekten | `ground_height_max_5061e0`, `ground_height_max_50ba30` | max(Gitterhöhe, Strahl von z = 600 nach unten, Länge 1000, gegen Kartenobjekte) |
| Bodenhöhe, Normale, Farbe für Objekte | `ground_height_objects_488fd0` `STTA 0x488fd0` | Strahl von z = 1000 senkrecht nach unten gegen alle Objekte ohne Instanz-Bit 2; höherer Treffer gewinnt; sonst Gitternormale und Gitterfarbe |
| Punkt auf Boden heben | `height_raise_z_4fc030` | Strahl von z + 6 nach unten, Länge 1e6 |
| Strahl gegen Kartenobjekte | `ray_sphere_tree_trace_549420` `STTA 0x549420`, `ray_sphere_tree_trace_out_549500`, `fn_5492c0` | Instanzbaum mit Maske `0x40`; je Instanz Strahl in Objektkoordinaten, Modellbaum (`bsp_ray_walk_548dc0`) bis zum Blatt, Dreieckstest Möller-Trumbore (`ray_triangle_hit_549880`), nächster Treffer gewinnt; Normale über `triangle_hit_normal_5491a0` |
| Strahl gegen Terrain | `ray_vs_bounds_54a280` `STTA 0x54a280`, `fn_549ee0`, `grid_patch_ray_hit_549af0` | Viererbaum mit Kästen aus Höhen-Min/Max, je 4 x 4-Feld 32 Dreiecke, nächster Treffer |
| Dynamische Objekte in Kugel | `objects_in_sphere_5441b0` `STTA 0x5441b0` | Kugeltest gegen Mitte `+0x28`, Radius `+0x70`; ab Radius 20 über die ganze Liste, sonst über die Zellen der Szene |
| Bodenfarbe für Einheiten | `terrain_color_at_545150` `STTA 0x545150` | über dem Gitter (Höhe + r > z) bilinear aus den Eckpunktfarben (`grid_color_bilerp_544c60`), sonst Mittel der Objektfarben im Radius, sonst Standardfarbe |

Zahlenverhalten: Das Original rechnet in x87 mit 24-Bit-Genauigkeit unter D3D7 (`docs/architektur.md`). Für die Engine genügt float; Abfragen am Gitterrand und Gleichheitsvergleiche (Dreieckswahl auf der Diagonale) sollen aber dieselbe Seite wählen wie das Original (Testidee 5.2).

### 3.8 Zeitverhalten

Terrain und Kartenobjekte sind nach dem Laden statisch, außer Instanzflags (Skripte) und Licht. Kamera und Sichtprüfung laufen je Bild; die Spiellogik tickt mit 30 Hz (`docs/start-und-schleife.md`), Kamerarechnungen nutzen den gemittelten Bildschritt `frame_seconds_avg`. Ladezeit des Terrains steht im Original-Log (`btlog.log`, Zeilen aus 3.1).
