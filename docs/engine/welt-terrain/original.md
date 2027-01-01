# Engine-Subsystem Welt: Terrain, Kartenobjekte, Kugelbäume, Kamera, Sichtbarkeit, Kollision: Zweck, Formate, Verhalten (1 bis 3)

Teil von [docs/engine/welt-terrain.md](../welt-terrain.md).

## 1. Zweck und Grenzen

### Was das Subsystem im Original tut

Beim Start eines Einsatzes lädt der Missions-Controller (`fn_4edb00` `STTA 0x4edb00`, Kontext `0x5b7e90`) die Karte über `terrain_load_4efc80` `STTA 0x4efc80`:

- **Terrain**: Höhenfeld mit Oberflächentexturen je Zelle, Großtexturen je 8 x 8 Zellen, vorberechneten Eckpunktfarben und Randabblendung.
- **Kartenobjekte** ("Feature objects", Fehlertext `0x5ad57c` "...(powr: SPW_LoadFeatureObject)"): statische Modelle der Karte (Gebäude, Bäume, Brücken, Bug-Löcher, Wasser, Himmel) mit Instanzen, je Instanz Matrix und eigene Eckpunktfarben.
- **Kugelbäume**: eine Hierarchie von Hüllkugeln über alle Instanzen (`bounding_sphere_tree_build_54a750` `STTA 0x54a750`) und je Modell ein mitgelieferter Kugelbaum über seine Dreiecke (FOBJ-Knoten, `bsp_ray_walk_548dc0` `STTA 0x548dc0`). Die Namen `bsp_*` im Referenz-Build sind irreführend: Es gibt keine Teilungsebenen, nur Kugeln und eine Ebenenmaske der Sichtpyramide (Abschnitt 3.6).
- **Kamera**: Spielkamera (Ziel folgen, Kreisbahn, Grenzen, Bodenabstand), skriptgesteuerte Kamerafahrten, Kreisbahn-Kamera.
- **Sichtbarkeit**: Kegelstumpf-Test für Kartenobjekte und dynamische Objekte, Detailstufen nach Entfernung, adaptive Terrain-Auflösung in der `D3D.dll`.
- **Kollision und Abfragen**: Bodenhöhe, Bodennormale, Bodenfarbe, Strahltests gegen Terrain und Kartenobjekte, Objekte in einer Kugel.

### Grenzen (eigene Abgrenzung)

Zum Subsystem gehören: Lesen von `terrain.ter` und `dobjsample.dat`, die Laufzeitdaten von Terrain und Kartenobjekten, beide Kugelbäume, alle Geometrieabfragen (Höhe, Normale, Farbe, Strahl, Kugel), die Kamera (Zustand, Regeln, Fahrten, Projektion), die Sichtbarkeitsprüfung, der Aufbau der Terrain- und Objektnetze für OpenGL und deren Zeichnen.

Nachbarn (nicht Teil dieses Subsystems):

| Nachbar | Schnittstelle zur Welt |
|---|---|
| Grundlage (`engine/core`, `engine/platform`) | Dateischicht ohne Groß-/Kleinschreibung, Log, Mathematik (Vektor, Matrix, Quaternion), Testrahmen |
| Grafik (Meilenstein 2) | Texturen aus `.ppm` (P6, P7) laden, Textur-Handles, GL-Hilfen (Shader, VBO), Zustandsverwaltung |
| Modelle (`.pdo`, dynamische Objekte, Animation) | eigene Formate (`.pdo` ist **kein** POW-Container, Abschnitt 2.2); die Welt liefert Bodenhöhe und Bodenfarbe für deren Platzierung und Beleuchtung |
| Spiel (Einheiten, KI, Skripte) | ruft Abfragen der Welt; besitzt das Einheitenraster (`grid_visit_cells_4a6e40` `STTA 0x4a6e40`, Kopf `global_5b7ff4`), das Wegnetz (Lader `0x48c240` laut `docs/formate.md`; dass er `missions/<m>/bstarnetwork.txt` liest, ist vermutet), die Platzierung (`placement.txt`), Sichtkegel der Einheiten (`point_visible_45b250` `STTA 0x45b250`) |
| Eingabe | Kamerabefehle (Tasten, Maus); welche Eingaben die Kamerafelder schreiben, ist noch nicht belegt |
| Effekte und Licht | dynamische Lichter (`light_refresh_at_node_494480` `STTA 0x494480`, Beitrag je Eckpunkt `vertex_light_color_54ba30` `STTA 0x54ba30`), Schatten-Sprites (`sprites/effects/generic_shadow.ppm`, `0x585354`), auf Kartenobjekte projizierte Polygone (`object_nodes_collide_draw_54b680` `STTA 0x54b680`) |
| Oberfläche | taktische Karte (`tacmap_load_51d660` `STTA 0x51d660` aus `Interface/FrontEndTacMaps.b2d`), nutzt Kartengrenzen der Welt |
| Optionen | Terrain-Detailstufe (`terrain_lod_set_403070` `STTA 0x403070`), Registry-Werte `ObjectCull`, `ObjectRadius` |

Das Einheitenraster gehört zum Spiel, nicht zur Welt: Es verwaltet bewegliche Einheiten mit Flags (Masken wie `0x400000`), Radien wie 150 und 200 und Rückrufe der KI (`grid_visit_at_pos_50ca00` `STTA 0x50ca00`, `grid_visit_cells_at_30_4900c0` `STTA 0x4900c0`). Die Welt bietet nur das Kugelraster der Szene für dynamische Objekte (`objects_in_sphere_5441b0`, Abschnitt 3.7) als Abfrage an.

## 2. Dateien der Installation und Formate

### 2.1 Übersicht

| Pfad (Groß-/Kleinschreibung wie auf der Platte) | Anzahl, Größe | Leser im Original | Rolle |
|---|---|---|---|
| `export/terrain/<karte>/terrain.ter` | 25 Dateien, 181268 bis 2001576 Byte | `terrain_load_4efc80`, `fn_545d60` `STTA 0x545d60`, `fn_546480` `STTA 0x546480` | POW-Container: Terrain, Kartenobjekte, Materialien |
| `export/terrain/<karte>/dobjsample.dat` | 25 Dateien, 28.7 KB bis 193.5 KB | `terrain_load_4efc80` | Eckpunktfarben des Terrains |
| `export/terrain/<karte>/tsource/*.ppm` | 30 bis 231 je Karte | Texturlader über Gerät `+0x7c` | Oberflächen-, Groß- und Objekttexturen |
| `export/terrain/<karte>/tsource/mar%02d%02d128.ppm` | 12 bis 64 je Karte, je 49152 Byte (128 x 128 RGB) | `fn_543820` `STTA 0x543820`, Format `0x5ad254` | Großtextur je 8 x 8 Zellen |
| `export/terrain/<karte>/tsource/tcache/*.txf` | eine je Textur | `terrain_precache_4024e0` `STTA 0x4024e0` über Renderer `+0x90` | Texturcache der `D3D.dll` (vermutet, siehe 2.7) |
| `export/terrain/<karte>/tstamp.txt` | 268 Byte | `D3D.dll` (vermutet) | Kennung des Caches: `BTGUID`, `D3DGUID`, Pixelformate |

Die 25 Karten: `c1m1a`, `c1m1b`, `c1m1c`, `c1m1d`, `c1m2` bis `c1m7`, `c2m1` bis `c2m7`, `c3m1` bis `c3m7`, `endgame`. Der Code baut den Pfad als `"Export/Terrain/%s/terrain.ter"` (`0x585480`) und `"Export/Terrain/%s/dobjsample.dat"` (`0x58545c`), auf der Platte heißt der Ordner `export/terrain`. Das ist ein konkreter Beleg für die Dateischicht ohne Groß-/Kleinschreibung (`docs/engine.md`).

Herkunft des Kartennamens: `terrain_load_4efc80` liest ihn als `char*` aus Kontext `+0x9c` (`0x5b7f2c`). Wer ihn setzt, ist offen; die Ordnernamen entsprechen den Einsatznamen (vermutet: Kartenname = Einsatzname).

### 2.2 POW-Container (nur `terrain.ter`)

Reader: `pow_open_record_54cb50` `STTA 0x54cb50` (öffnen, alle Köpfe lesen, Daten überspringen), `pow_read_header_54c8b0` `STTA 0x54c8b0`, `pow_read_chunk_header_54c960` `STTA 0x54c960`, `pow_read_sub_entry_54ca60` `STTA 0x54ca60`, Daten bei Bedarf `pow_chunk_load_data_54ccd0` `STTA 0x54ccd0`. Suche: `chain_114_find_by_key_54cc00` (Block nach Kennung), `chain_find_by_key_54cc50` (Eintrag im Block), `field1c_or_zero_54cc40` (nächster Block gleicher Kennung), `field14_or_zero_54ccc0` (nächster Eintrag).

Eine Suche über alle Dateien der Installation (Kopf `+0x100` + 0x130 = Dateigröße) trifft genau die 25 `.ter`-Dateien. Andere POW-Dateien liefert das Spiel nicht aus; der Lader für dynamische Objekte über POW (`fn_5457f0` `STTA 0x5457f0`, Blöcke `DOBF`/`LDOB`/`LNOD`) wird mit den `.pdo`-Paketen nicht gebraucht (vermutet, Modelle-Subsystem prüft das).

Dateikopf, 0x130 Byte:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x000` | char[256] | Dateiname, z.B. `terrain.ter` | Datei |
| `0x100` | u32 | Länge des Rests = Dateigröße - 0x130 | alle 25 Dateien |
| `0x104` | u32 | Anzahl Blöcke | `pow_open_record_54cb50` (Schleife), alle 25 Dateien |
| `0x108` | u32 | Anzahl Einträge über alle Blöcke | alle 25 Dateien |
| `0x10c` bis `0x12f` | | Rest des Exporters (Zeiger, `0x128` wird übernommen, Bedeutung offen) | `pow_read_header_54c8b0` |

Blockkopf, 0x20 Byte, danach die Einträge des Blocks:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00`, `0x04` | u32 | Zeiger des Exporters, ohne Bedeutung | Datei |
| `0x08` | char[4] | Kennung (`TERR`, `FOBF`, `MATF`) | `pow_read_chunk_header_54c960` |
| `0x0c` | u32 | Länge aller Einträge samt Köpfen | alle 25 Dateien |
| `0x10` | u32 | Anzahl Einträge | `pow_open_record_54cb50` |
| `0x14` | u32 | Dateiposition des ersten Eintragskopfs | Datei |
| `0x18`, `0x1c` | | ohne Bedeutung in der Datei (im Speicher Listenzeiger) | |

Eintragskopf, 0x18 Byte, danach die Daten:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | u32 | ohne Bedeutung | |
| `0x04` | char[4] | Kennung (`TERI`, `TZFD`, `TSUR`, `FOBJ`, `FOBI`, `MATS`) | `pow_read_sub_entry_54ca60` |
| `0x08` | u32 | Länge der Daten | `pow_skip_chunk_data_54cb20`, `pow_chunk_load_data_54ccd0` |
| `0x0c` | u32 | Dateiposition der Daten (= Kopf + 0x18) | `pow_chunk_load_data_54ccd0` (fseek darauf) |
| `0x10`, `0x14` | | ohne Bedeutung | |

Aufbau jeder `terrain.ter` (alle 25 Dateien): ein Block `TERR` mit `TERI`, `TZFD`, `TSUR`; 3 (`c3m5`) bis 222 (`c2m3`) Blöcke `FOBF` mit je einem `FOBJ` je Teil und den `FOBI` der Instanzen; ein Block `MATF` mit allen `MATS`.

### 2.3 Block `TERR`

`TERI`, 0x30 Byte (`fn_545d60` kopiert Dword 4 bis 10 nach `info[0..6]`, Dword 11 ist die Materialanzahl):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | char[16] | Rest eines Exporterpfads (`z:/projects/star`), ohne Bedeutung | Datei |
| `0x10` | u32 | Unterteilungsstufe s, Zellkante = 2^s Gitterschritte; in allen Karten 2 | `terrain_load_4efc80` (`1 << info[0]`) |
| `0x14` | u32 | Zellen in x (`dx`, 30 bis 64) | `fn_544720` `STTA 0x544720` (`desc+4`) |
| `0x18` | u32 | Zellen in y (`dy`, 20 bis 64) | `fn_544720` (`desc+8`) |
| `0x1c` | u32 | Gitterschritt in cm (alle Karten 500) | `fn_544720` (`desc+0xc` mal 0.01) |
| `0x20`, `0x24`, `0x28` | i32 | Versatz x, y, z in cm (alle Karten 0) | `fn_544720` (`desc+0x10..0x18` mal 0.01) |
| `0x2c` | u32 | Anzahl Terrainmaterialien n = die ersten n `MATS` | `fn_545d60` (`n = src[11]`, Tabelle auf n begrenzt) |

`TZFD`: u32 Anzahl, danach so viele float Höhen in cm. Anzahl = (4·dx + 1)·(4·dy + 1) in allen Karten (Beleg Datei; Lesen `fn_545d60`, Skalierung 0.01 in `fn_544720`). Reihenfolge zeilenweise, x läuft innen (`fn_544720`: `k` zählt `x` innen, `y` außen). Höhen in allen Karten 0 bis 15874.5 cm.

`TSUR`: 0x18 Byte Kopf (Dword 5 bei `+0x14` = Anzahl, Rest ohne Bedeutung), danach je Zelle ein u32 (`fn_545d60` kopiert `faces+0x18`, Anzahl `faces+0x14`). Anzahl = dx·dy in allen Karten. Je Wert:

| Bits | Bedeutung | Beleg |
|---|---|---|
| 0 bis 28 | Index des Terrainmaterials (< `TERI+0x2c`) | `fn_545d60` (`*v & 0x1fffffff`), alle 25 Dateien |
| 29 bis 31 | Ausrichtung der Textur in der Zelle (8 Spiegelungen/Drehungen), siehe 3.2 | `grid_tables_init_543c70` `STTA 0x543c70`; in den Dateien kommen 0, 1, 2, 4, 6, 7 vor |

`fn_545d60` ersetzt den Index nach dem Laden durch das Textur-Handle (`*w = (*w & 0xe0000000) | idx`).

### 2.4 Block `MATF`, Einträge `MATS`

0x164 Byte je Eintrag in den gesehenen Dateien. Gelesen von `fn_545d60` und `fn_546480` (je 0x128 Byte Laufzeit-Eintrag).

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | u32 | Materialnummer (z.B. 0, 20) | `fn_546480` (`d-0x108`) |
| `0x04` | char[64] | Name (`_0.bmp`, `lightbox`) | Datei; kopiert als Teil von 0x104 Byte |
| `0x44` | 6 x u32 | drei Farben als `00RRGGBB` und weitere Werte (z.B. `7f7f7f`, `070707`, `ffffff`), Bedeutung vermutet: Umgebung, Eigenleuchten, Streufarbe | `fn_546480` kopiert 0x18 Byte |
| `0x5c` | u32 | Anzahl Texturverweise k | `fn_545d60`, `fn_546480` |
| `0x60` | k x 0x108 | je Verweis: i32 Art (1 = bevorzugt), char[260] Pfad relativ zum Kartenordner (`tsource/_0.ppm`) | `fn_546480` sucht Art 1 |

Eigenheit (belegt): Beide Lader kopieren nur den ersten Verweis (`memcpy ... 0x108`, egal wie groß k ist). Terrainzellen laden immer diesen ersten Pfad, Kartenobjekte suchen Art 1 unter k Einträgen, finden aber nur den ersten. Fehlt die Textur, nimmt `fn_545d60` das zuletzt geladene Handle und meldet `"POW ERROR: The terrain pow file [%s] has a missing texture!!!"` (`0x5ad4d0`). Die Pfade enden auf `.ppm`, die Namen bei `+0x04` auf `.bmp`.

`MATF` enthält Terrain- und Objektmaterialien zusammen (c1m1a: 26 `MATS`, davon 18 Terrain). Gesichtsflächen der Objekte verweisen mit ihrem Materialindex in dieselbe Tabelle (höchster Index über alle Karten 121).

### 2.5 Block `FOBF`: `FOBJ` und `FOBI`

Ein `FOBF` je Objektklasse der Karte. Gelesen von `fn_546480`, Modell je Teil von `model_data_load_546210` `STTA 0x546210`. Alle Längen und Indizes wurden über alle 25 Karten geprüft (2307 `FOBJ`, 2771 `FOBI`, keine Abweichung).

`FOBJ` (ein Teil eines Modells), Kopf 0x80 Byte:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | char[20] | Modellname (`c1m1Wall24`) | `fn_546480` (Suche `list_e4_find_slot_546140`) |
| `0x14` | char[20] | Klassenname (`Building`, `Tree`, `Sky`) | `fn_546480` (nach `+0x1c`), `feature_class_lookup_4f2070` |
| `0x28` | u32 | Kennzahl, in `FOBI` gleich; Bedeutung offen | `fn_546480` (nach `+0x30`) |
| `0x2c` | u32 | Anzahl Teile des Modells (1, 7 oder 8) | `fn_546480` (Feld zu `0x38` Byte je Teil) |
| `0x30` | u32 | Index dieses Teils | `fn_546480` (`rec+0x64 + r[0x30]*0x38`) |
| `0x34` | u32 | immer 0, Bedeutung offen | Datei |
| `0x3c` | 16 Byte | ohne Bedeutung (nicht initialisiert im Exporter) | Datei |
| `0x4c` | u32 | Eckpunkte nv | `model_data_load_546210` |
| `0x50` | u32 | Dreiecke nf | dto. |
| `0x54` | u32 | Indizes je Fläche (immer 3) | dto. (`stride3`) |
| `0x58` | u32 | UV-Sätze je Eckpunkt (immer 1) | dto. (`stride4 = n*8`) |
| `0x5c` | u32 | Knoten des Kugelbaums nn (immer 2·nf - 1) | dto., alle Dateien |
| `0x60` | 4 x f32 | Hüllkugel des Teils: Mitte, Radius (cm) | dto. (mal 0.01) |
| `0x70` | 4 x f32 | Hüllkugel des ganzen Modells (cm) | `fn_546480` (nach `rec+0x54..0x60`), `bounding_sphere_tree_build_54a750` |
| `0x80` | Daten | siehe unten | |

Daten ab `0x80` (Länge = 0x80 + nv·20 + nv·12 + nf·32 + nn·36, alle Dateien):

1. nv Eckpunkte: 3 x f32 Lage (cm), 2 x f32 UV.
2. nv Normalen: 3 x f32.
3. nf Flächen zu 32 Byte: i32 Materialindex in `MATF` (-1 = keine Textur, `fn_546480` setzt dann 0), 3 x f32 Flächennormale, u32 Flags (1 oder `0x80000001`, Bedeutung offen; vermutet Bit 31 doppelseitig oder Alpha), 3 x u32 Eckpunktindizes (< nv, alle Dateien).
4. nn Knoten zu 36 Byte (Kugelbaum über die Flächen):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | i32 | eigener Index | Datei (Wurzel = letzter Knoten, alle Dateien) |
| `0x04` | i32 | Flächenindex des Blatts, -1 bei innerem Knoten | `bsp_ray_walk_548dc0` |
| `0x08` | 3 x f32 | Kugelmitte (cm) | `bsp_ray_walk_548dc0`, `model_data_load_546210` (mal 0.01) |
| `0x14` | f32 | Radius (cm) | dto. |
| `0x18` | i32 | Elternindex, -1 an der Wurzel | Datei |
| `0x1c`, `0x20` | i32 | Kinder, -1 am Blatt | `bsp_ray_walk_548dc0` |

Die Suche beginnt am letzten Knoten (`fn_548fb0` `STTA 0x548fb0`: "ab Knoten +0x24 - 1"). Je Fläche ein Blatt (nn = 2·nf - 1 in allen Dateien).

`FOBI` (eine Instanz), Kopf 0xb4 Byte, Länge = 0xb4 + 4·(Summe nv über alle Teile) in allen Dateien:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `0x00` | char[20] | Modellname | `fn_546480` (Instanz `+8`) |
| `0x14` | char[20] | Klassenname | Datei |
| `0x28` | u32 | Kennzahl wie `FOBJ+0x28` | Datei |
| `0x2c` | u32 | Anzahl Teile | `fn_546480` (Schleife über `r+0x2c`) |
| `0x30` | u32 | Instanznummer | `fn_546480` (nach `+0x1c`, Meldung "Instance ID = %d") |
| `0x34` | 16 x f32 | Matrix Objekt nach Welt, Zeilenvektoren, Verschiebung in der 4. Zeile (`+0x64..+0x6c`, cm) | `fn_546480` (Verschiebung mal 0.01), `bounding_sphere_tree_build_54a750` (`vec3_transform` mit dieser Matrix) |
| `0x74` | 16 x f32 | Matrix Welt nach Objekt (Kehrmatrix) | `fn_546480`, `fn_548fb0` (Strahl ins Modell über `+0x6c` der Instanz) |
| `0xb4` | je Teil nv x u32 | Eckpunktfarben `0xAARRGGBB` (z.B. `0xffa7a69c`), vorberechnetes Licht je Instanz | `fn_546480` (nach Instanz `+0xc4`, je Teil `nv*4` Byte) |

Prüfungen beim Laden (belegt, `fn_546480`): größte Achslänge der Matrix wird Skalierung `+0xac` (Kehrwert `+0xb0`, 1 bei 0); weichen die Achslängen um mehr als 0.1 voneinander ab, Meldung `0x5ad5e0` "Feature instance has independent axis scaling"; nicht orthonormale Basis (`basis_orthonormal_check_53d470`) meldet `0x5ad57c`. Höchstens 500 Modelle (`idx >= 0x1f4` bricht ab).

Lage-Konvention gemessen (alle 25 Karten, 2567 Instanzen ohne `Sky`, `Fog`, `Water`, `Lava`, `Lava Skirt`, `Skirt`): Modellkugelmitte als Zeilenvektor (x, y, z, 1) mal `FOBI+0x34`, Ergebnis mal 0.01, landet bei 2555 Instanzen in [0, dx·20] x [0, dy·20]; der tiefste Eckpunkt jeder Instanz liegt im Median 0.31 m unter der Terrainhöhe an seiner Stelle (10 % bis 90 %: -3.5 m bis +3.7 m). Damit ist belegt: Eckpunkte in cm in Modellkoordinaten, Zeilenvektor-Matrix mit Verschiebung in der 4. Zeile, Welt in Metern nach Skalierung 0.01. Der 3 x 3-Teil von `FOBI+0x34` mal `FOBI+0x74` ist bei allen 2771 Instanzen die Einheitsmatrix (Toleranz 1e-3).

Klassenwerte: `feature_class_lookup_4f2070` `STTA 0x4f2070` trägt je Modell aus einer Tabelle der Exe (71 Einträge ab `0x5abd28`, Name 20 Zeichen, u32 Wert) ein Flagbyte nach Modell `+0x40` ein. Beispiele: `Building` `0xf7`, `Tree` `0x6a`, `Bridge` `0xfb`, `Sky` `0x40`, `Water` `0x00`, `Fog` `0x00`, `Skirt` `0xc0`, `Light Shaft` `0x20`. `tree_mask_collect_54a430` `STTA 0x54a430` verodert die Werte im Instanzbaum nach oben. Bit `0x40` wählt die Objekte für Strahltests (`global_5ad720_exchange(0x40)` direkt nach dem Laden, `tree_sphere_walk_549740` prüft die Maske `0x5ad720`). Die übrigen Bits sind offen.

### 2.6 `dobjsample.dat`

Text-Kopf `" %d %d "` (`0x5853cc`, `fscanf`), dann Breite·Höhe·3 Byte RGB (`fread`). Breite x Höhe = Gitterpunkte (4·dx + 1) x (4·dy + 1) in allen 25 Karten (c1m1a `121 81`). Der Lader liest höchstens so viele Punkte, wie das Gitter hat (`terrain_load_4efc80`). Fehlt die Datei, bekommen alle Punkte `0xff6d6f65` (`fn_544720`). Liegt ein Punkt außerhalb des Bildes, wird auf den letzten Rand-Punkt begrenzt.

### 2.7 Texturen und Cache

- `tsource/*.ppm`: Kopf `P6` (RGB) oder `P7` (laut Bytes 4 Kanäle), Laden ist Sache des Grafik-Subsystems. `*_l.ppm` haben ein Viertel der Pixel (vermutet: kleine Fassung für niedrige Texturstufe).
- `tsource/tcache/*.txf`, `tstamp.txt`: `tstamp.txt` nennt `D3DGUID` und `D3DPFSET(n)` (Pixelformate). Vermutet: Cache der `D3D.dll` für fertig umgewandelte Texturen, gefüllt über Renderer `+0x90` in `terrain_precache_4024e0` ("Cached [%d] textures.", `0x560720`). Die Engine ignoriert beide.

Weiter in [Verhalten des Originals (3)](verhalten.md).
