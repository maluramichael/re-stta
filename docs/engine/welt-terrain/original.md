# Engine-Subsystem Welt: Terrain, Kartenobjekte, Kugelbäume, Kamera, Sichtbarkeit, Kollision: Zweck, Formate, Verhalten (1 bis 3)

Teil von [docs/engine/welt-terrain.md](../welt-terrain.md).

## 1. Zweck und Grenzen

### Was das Subsystem im Original tut

Beim Start eines Einsatzes lädt der Missions-Controller (`fn_4edb00` `STTA 0x4edb00`, Kontext `0x5b7e90`) die Karte über `terrain_load_4efc80` `STTA 0x4efc80`:

- **Terrain**: Höhenfeld mit Oberflächentexturen je Zelle, Großtexturen je 8 x 8 Zellen, vorberechneten Eckpunktfarben und Randabblendung.
- **Kartenobjekte** ("Feature objects", Fehlertext `0x5ad57c` "...(powr: SPW_LoadFeatureObject)"): statische Modelle der Karte (Gebäude, Bäume, Brücken, Bug-Löcher, Wasser, Himmel) mit Instanzen, je Instanz Matrix und eigene Eckpunktfarben.
- **Kugelbäume**: eine Hierarchie von Hüllkugeln über alle Instanzen (`bounding_sphere_tree_build_54a750` `STTA 0x54a750`) und je Modell ein mitgelieferter Kugelbaum über seine Dreiecke (FOBJ-Knoten, `bsp_ray_walk_548dc0` `STTA 0x548dc0`). Die Namen `bsp_*` im Nachbau sind irreführend: Es gibt keine Teilungsebenen, nur Kugeln und eine Ebenenmaske der Sichtpyramide (Abschnitt 3.6).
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

Kameraobjekt: global `0x5b7f18` (`global_5b7f18_get` `STTA 0x4f0090`), Lage `+0x18..+0x20`, Quaternion `+0x24`. Die Spielkamera ist ein Zustand mit eigenem Objekt (Feldnamen nach Nachbau):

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
