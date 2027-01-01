# Engine-Subsystem Welt: Terrain, Kartenobjekte, Kugelbäume, Kamera, Sichtbarkeit, Kollision: Umsetzung, Tests, Pakete (4 bis 7)

Teil von [docs/engine/welt-terrain.md](../welt-terrain.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Koordinaten einmal festlegen (in `engine/world/units.h`): Meter, z nach oben, rechtshändig (x Ost, y Nord, vermutet, beim ersten Bild prüfen). Datei-cm werden beim Lesen mal 0.01 genommen. Matrizen der Datei sind Zeilenvektor-Matrizen (belegt durch die Messung in 2.5); die Engine speichert sie in ihrer eigenen Konvention (Spaltenvektoren für GL) und transponiert beim Lesen genau an einer Stelle.
- Parser feldweise (nie `memcpy` in Strukturen), jede Dateistruktur mit `static_assert` auf die Dateigröße der Rohsätze, wo sinnvoll.
- Keine globalen Zustände: eine `World`-Instanz je Einsatz.
- OpenGL 2.1 / GLSL 1.20: keine VAOs, keine Texture Arrays, keine Integer-Attribute, VBOs und IBOs erlaubt. 16-Bit-Indizes: das Terrain wird in Kacheln zu 8 x 8 Zellen geteilt (eine Großtextur, 33 x 33 = 1089 Punkte je Kachel); die größte Karte hat 66049 Punkte und passt nicht in 16 Bit.
- Für Meilenstein 5 ein statisches Terrainnetz in voller Auflösung (höchstens 131072 Dreiecke, für die 7800 GTX unkritisch) mit Kachel-Sichtprüfung. Die adaptive Auflösung der `D3D.dll` ist ein späteres, optionales Paket.
- Randabblendung und Entfernungsnebel als Nebelfaktor je Eckpunkt behalten (im Original Specular-Alpha, 3.2); die genaue Wirkung wird im Vergleich mit dem Original bestimmt.
- Rückrufe in den Skizzen als `std::function` oder Vorlagenparameter (C++20, `CMAKE_CXX_STANDARD 20` in `engine/CMakeLists.txt`); einen eigenen `FunctionRef` gibt es in der Grundlage nicht.
- Plattformcode nur über `engine/platform`, Dateien nur über `engine/core/files.h`, GL-Zugriff über die Hilfen des Grafik-Subsystems.

### 4.2 Module und Header

| Header | Inhalt |
|---|---|
| `engine/formats/pow.h` | POW-Container: Kopf, Blöcke, Einträge, Daten bei Bedarf; einziger Nutzer ist `terrain.ter` (gemeinsam mit Modelle abstimmen, falls dort doch POW auftaucht) |
| `engine/world/units.h` | Einheiten, Achsen, Umrechnung cm nach m, Konstanten (Gitterschritt, Zellkante) |
| `engine/world/terrain_file.h` | Parser `terrain.ter` und `dobjsample.dat` in reine Daten (`TerrainFile`, `FeatureFile`, `MaterialTable`) |
| `engine/world/heightfield.h` | Höhenfeld zur Laufzeit: Höhe, Normale, Farbe, Randabblendung, Grenzen, Strahltest mit Viererbaum |
| `engine/world/features.h` | Modelle, Teile, Instanzen, Klassenflags, Instanzflags, Namenssuche |
| `engine/world/sphere_tree.h` | Hüllkugelbaum über Instanzen (Aufbau durch paarweises Zusammenfassen), Abfragen Kugel, Strahl, Sichtpyramide mit Ebenenmaske |
| `engine/world/model_tree.h` | Strahltest gegen ein Modellteil über dessen Knoten aus der Datei, Dreieckstest |
| `engine/world/frustum.h` | Sichtpyramide aus Kamera, Kugel- und Kastentest mit Maske |
| `engine/world/camera.h` | Kamerazustand, Projektion, Spielkamera-Regeln, Skriptfahrt, Kreisbahn |
| `engine/world/terrain_mesh.h` | CPU-Aufbau der Terrainkacheln (Lage, Normale, Farbe, Alpha, zwei UV-Sätze), ohne GL, testbar |
| `engine/world/world_renderer.h` | GL-2.1-Zeichnen von Terrain, Kartenobjekten, Himmel |
| `engine/world/world.h` | Fassade: Laden einer Karte, Abfragen für Spiel und Effekte, Zeichnen |

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/formats/pow.h
namespace restta::pow {
struct Entry { char tag[5]; uint32_t size; uint32_t file_offset; };
struct Chunk { char tag[5]; std::vector<Entry> entries; };
class File {
public:
    bool open(const std::string& game_path);           // über core/files.h
    const std::vector<Chunk>& chunks() const;
    std::vector<const Chunk*> find(const char tag[4]) const;
    bool read(const Entry& e, std::vector<uint8_t>& out) const;
};
}

// engine/world/terrain_file.h
namespace restta::world {
struct Material {                 // MATS
    uint32_t id; std::string name; std::array<uint32_t, 6> colours; std::string texture;  // erster Verweis
};
struct TerrainFile {              // TERR + dobjsample.dat
    uint32_t level, cells_x, cells_y; float step_m; Vec3 offset_m; uint32_t terrain_materials;
    std::vector<float> heights_m;     // (4*cells_x+1)*(4*cells_y+1), x innen
    std::vector<uint32_t> surface;    // cells_x*cells_y, Bits 0..28 Material, 29..31 Ausrichtung
    std::vector<uint32_t> colours;    // 0xAARRGGBB je Gitterpunkt, leer ohne dobjsample.dat
};
struct ModelPart {                // FOBJ
    uint32_t index; std::vector<Vertex> verts; std::vector<Triangle> tris; std::vector<TreeNode> nodes;
    Sphere bounds;
};
struct Model { std::string name, cls; uint32_t key; Sphere bounds; std::vector<ModelPart> parts; };
struct Instance {                 // FOBI
    std::string name, cls; uint32_t id; Mat4 to_world, to_local; std::vector<std::vector<uint32_t>> colours;
};
struct MapFile { TerrainFile terrain; std::vector<Material> materials; std::vector<Model> models;
                 std::vector<std::pair<uint32_t, Instance>> instances; /* Modellindex, Instanz */ };
bool load_map_file(const std::string& map_name, MapFile& out, std::string& error);
}

// engine/world/heightfield.h
class Heightfield {
public:
    void build(const TerrainFile& f);
    bool height_at(float x, float y, float& z) const;           // false außerhalb, wie grid_tri_height_544540
    bool normal_at(float x, float y, Vec3& n) const;
    uint32_t colour_at(float x, float y) const;                  // bilinear wie grid_color_bilerp_544c60
    uint8_t edge_fade(int gx, int gy) const;
    Box bounds() const;                                          // wie camera_points_4f02a0
    bool raycast(const Ray& r, float max_t, Hit& hit) const;     // Viererbaum, nächster Treffer
};

// engine/world/sphere_tree.h
class SphereTree {
public:
    void build(std::span<const Sphere> leaves);                  // paarweise nächste zusammenfassen
    void visit_sphere(const Sphere& s, uint32_t mask, const std::function<bool(uint32_t leaf)>& cb) const;
    void visit_frustum(const Frustum& f, const std::function<void(uint32_t leaf, uint32_t plane_mask)>& cb) const;
    void visit_ray(const Ray& r, float max_t, uint32_t mask, const std::function<float(uint32_t leaf)>& cb) const;
    void set_leaf_mask(uint32_t leaf, uint32_t mask);           // Klassenflags, nach oben verodert
};

// engine/world/camera.h
struct Projection { float hfov_rad = 0.6981317f; float near_m = 1.0f; float far_m; float aspect; };
class Camera {
public:
    Vec3 position; Quat orientation; Projection proj;
    Mat4 view() const; Mat4 projection() const; Frustum frustum() const;
};
class GameCamera {               // Regeln aus camera_update_47bfa0
public:
    void set_target(const Vec3& centre, float spread);
    void rotate(float d_yaw, float d_pitch); void zoom(float d);   // Eingabe-Belegung kommt vom Nachbarn
    void update(float dt, const World& w, Camera& out);            // Abstand [15, 50], Boden + 2, Rand 15
};
class ScriptedCameraMove { /* Start, Ziel, Dauer, nlerp; Ende meldet an Spiel */ };

// engine/world/world.h
class World {
public:
    bool load(const std::string& map_name);                       // Ablauf 3.1, Fehler ins Log
    const Heightfield& terrain() const;
    float ground_height(const Vec3& p) const;                     // max(Gitter, Objekte), wie 0x5061e0
    bool ground_info(const Vec3& p, float& z, Vec3& n, uint32_t& colour) const;  // wie 0x488fd0
    bool raycast(const Ray& r, float max_t, Hit& hit, uint32_t class_mask = 0x40) const;
    uint32_t ground_colour(const Vec3& p, float radius) const;    // wie terrain_color_at_545150
    int find_feature(const std::string& name, const Vec3& near, NameKind kind) const;
    void set_feature_flags(int instance, uint32_t set, uint32_t clear);  // verbergen, ohne Kollision
    void draw(const Camera& cam, WorldRenderer& r) const;
};
```

### 4.4 Datenfluss

`core/files` liefert Bytes → `pow::File` → `load_map_file` (reine Daten) → `World::load`: `Heightfield::build`, Modelle und Instanzen, Klassenflags, `SphereTree::build`, Himmel einpassen, Texturen über das Grafik-Subsystem anfordern (Handles je Material und Großtextur) → `terrain_mesh` baut Kacheln → `WorldRenderer` lädt VBOs. Je Bild: Spiel/Eingabe → `GameCamera::update` → `Camera` → `Frustum` → Terrainkacheln und `SphereTree::visit_frustum` → Zeichnen (Himmel, Terrain, undurchsichtige Objekte, durchscheinende Klassen wie `Water`, `Fog`, `Light Shaft` zuletzt; Reihenfolge der durchscheinenden Klassen vermutet).

### 4.5 Abhängigkeiten

- braucht: `core/files.h`, `core/log.h`, Mathematik der Grundlage, Textur- und Shader-Hilfen des Grafik-Subsystems, Optionen (Detailstufe, `ObjectCull`).
- wird gebraucht von: Spiel (Höhe, Strahlen, Namenssuche, Flags), Modelle (Bodenhöhe, Bodenfarbe), Effekte (Strahlen, Projektion auf Objekte), Oberfläche (Kartengrenzen, Kamera für Weltkoordinaten der Maus).

## 5. Testideen

### 5.1 Ohne Spiel (Tests in `engine/tests/`, Spieldaten über `RESTTA_DATA`, ohne die Variable übersprungen)

Über alle 25 Karten, am 30.11.2026 mit eigenen Leseskripten gemessen und erfüllt (können so als Abnahme dienen):

- POW: Kopf `+0x100` + 0x130 = Dateigröße, `+0x104` = Blockzahl, `+0x108` = Summe der Einträge, Blocklänge = Summe aus 0x18 + Datenlänge, Eintragsdaten direkt hinter ihrem Kopf.
- `TZFD`-Anzahl = (4·dx + 1)(4·dy + 1); `dobjsample.dat` hat dieselben Maße; `TSUR`-Anzahl = dx·dy; jeder Index < `TERI+0x2c` ≤ Anzahl `MATS`; Anzahl `mar*.ppm` = ceil(dx/8)·ceil(dy/8).
- `FOBJ`: Länge nach Formel aus 2.5, Indizes < nv, nn = 2·nf - 1, letzter Knoten ist Wurzel (eigener Index, Eltern -1), jede Fläche hat genau ein Blatt, Kinder-Kugeln liegen in der Elternkugel (Toleranz 0.1 % plus 1 cm).
- `FOBI`: Länge = 0xb4 + 4·Summe nv; 3 x 3-Teil von Matrix mal Kehrmatrix = Einheit (Toleranz 1e-3); Lage wie in 2.5 gemessen (mindestens 99 % der Instanzen im Kartenbereich).
- Alle 1670 ersten Texturpfade der `MATS` zeigen auf vorhandene Dateien.
- Je Karte höchstens eine Instanz der Klasse `Sky` (6 Karten ohne), höchstens 500 Modelle.

Erwartung, nicht gemessen (erst nach dem Bau prüfen, nicht als harte Abnahme von W2): jede erwartete `mar%02d%02d128.ppm` existiert unter genau ihrem Namen; jeder Modellname einer `FOBI` hat ein `FOBJ` im selben `FOBF`.

Reine Logik mit erfundenen Daten:

- Höhe an Gitterpunkten = Datei-Höhe, zwischen Punkten auf der Dreiecksebene, Diagonale im Schachbrett; außerhalb der Grenzen false.
- UV-Ausrichtung: alle 8 Bitkombinationen gegen eine Tabelle aus der Regel in 3.2.
- Randabblendung: Rand 255, Abstand 9 → 25, Abstand ≥ 10 → 0.
- Kugelbaum: Aufbau auf festen Kugeln, jede Blattkugel in jedem Vorfahren, Abfragen gegen Brute Force.
- Strahl gegen Terrain und Modelle gegen Brute Force über alle Dreiecke.
- Sichtpyramide: Maskenlogik (1 löscht Bit, 0 verwirft, -1 behält).
- Kamera: Abstandsklemme [15, 50], Mindesthöhe 2, Rand 15, Skriptfahrt erreicht Ziel genau nach der Dauer.

### 5.2 Nur im Spiel und gegen das Original

- Bilder vergleichen: Original über den Referenz-Build-Starter (`tools/run.py --name ... --shots ...` im Haupt-Checkout, nur vom Auftraggeber oder der Integration freigegeben) und `restta.exe --map c1m1a` mit fest gesetzter Kamera (Lage und Quaternion aus dem Original-Log übernehmen, dafür im Referenz-Build eine Log-Zeile der Kamera je Sekunde vorsehen). Prüfen: Lage der Objekte, Drehung der Oberflächentexturen, Großtextur, Randabblendung, Himmel.
- Zahlen vergleichen: Für eine Liste von Punkten je Karte die Bodenhöhe im Original abfragen (Hook auf `grid_tri_height_544540` und `ground_height_max_5061e0` im Referenz-Build mit Ausgabe ins Log) und gegen `World::ground_height` stellen; Toleranz 1e-3 m.
- Strahltests: Sichtlinien-Ergebnisse (Treffer ja/nein, Trefferpunkt) an festen Strahlen gegen das Original.
- Kamera: Verhalten beim Folgen, Zoomgrenzen und Kartenrand per Screenshot-Reihe gegen das Original.
- Lauf auf dem XP-Testrechner (XP, 7800 GTX) für Bildrate und GL-2.1-Tauglichkeit der größten Karten (`c1m6`, `c2m3`).

## 6. Arbeitspakete

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| W1 | POW-Leser | `engine/formats/pow.h/.cpp`: Kopf, Blöcke, Einträge, Daten lesen, Fehler mit Meldung | S | Tests 5.1 (POW) über alle 25 `.ter` grün, ohne `RESTTA_DATA` übersprungen |
| W2 | Kartendatei-Parser | `terrain_file.h/.cpp`: `TERI`, `TZFD`, `TSUR`, `MATF`, `FOBF` (`FOBJ`, `FOBI`), `dobjsample.dat`, Einheiten in Meter | M | alle Invarianten aus 5.1 über 25 Karten grün; Ladezeit aller Karten im Test unter 2 s auf dem Build-Rechner |
| W3 | Höhenfeld und Abfragen | `heightfield.h/.cpp`: Höhe, Normale, Farbe bilinear, Randabblendung, Grenzen, Viererbaum, Strahltest | M | Logiktests 5.1 grün; Strahltest gegen Brute Force auf 3 echten Karten mit 10000 Zufallsstrahlen gleich |
| W4 | Kugelbaum | `sphere_tree.h/.cpp`: Aufbau durch Zusammenfassen der nächsten Paare, Masken, Kugel-, Strahl- und Pyramidenlauf | M | Logiktests grün; auf allen 25 Karten liegt jede Instanzkugel in ihren Vorfahren; Abfragen gleich Brute Force |
| W5 | Modell-Strahltest und Welt-Abfragen | `model_tree.h/.cpp`, Teile von `world.h`: Strahl ins Modell, Dreieckstest, `ground_height`, `ground_info`, `raycast` mit Klassenmaske, Instanzflags | M | Brute-Force-Vergleich über alle Instanzen einer Karte; Bodenhöhe auf der `Bridge`-Instanz von `c1m1a` liegt auf der Brücke, nicht auf dem Terrain darunter |
| W6 | Kamera | `camera.h/.cpp`, `frustum.h`: Projektion (40 Grad waagerecht), Ansicht, Pyramide, Spielkamera-Regeln, Skriptfahrt, Kreisbahn | L | Logiktests 5.1 grün; Pyramide aus bekannter Kamera trifft Testpunkte richtig |
| W7 | Terrainnetz (CPU) | `terrain_mesh.h/.cpp`: Kacheln zu 8 x 8 Zellen, Lage, Normale, Farbe, Alpha, UV Oberfläche mit 8 Ausrichtungen, UV Großtextur, 16-Bit-Indizes, Diagonale im Schachbrett | M | Tests: Punktzahl je Kachel, Indizes < 65536, UV-Tabelle, Diagonalen gleich `heightfield` |
| W8 | Terrain zeichnen | in `world_renderer`: VBO je Kachel, zwei Texturstufen (Großtextur und Oberfläche, Verrechnung nach Vergleich mit dem Original), Eckpunktfarbe, Randabblendung, Kachel-Sichtprüfung, GLSL 1.20 | L | `restta.exe --map c1m1a` zeigt das Terrain auf dem Build-Rechner und XP-Testrechner; Bild neben Original-Screenshot ohne verdrehte Kacheln, Großtextur ohne Sprünge an Zellgrenzen (prüft das v-Vorzeichen aus 3.2) |
| W9 | Kartenobjekte und Himmel zeichnen | Instanzen mit Instanzfarben und Materialtexturen, Sichtprüfung über W4, durchscheinende Klassen zuletzt, Himmel eingepasst | L | `c1m1a` und `c1m4` mit allen Objekten an der Stelle wie im Original-Screenshot; keine Lücken durch falsch verworfene Objekte |
| W10 | Welt-Fassade und Ansicht | `world.h/.cpp`: Ladeablauf 3.1 mit Log-Zeilen, Testansicht `--map <name>` mit freier Kamera und Spielkamera | M | alle 25 Karten laden ohne Fehler im Log; Meilenstein 5: Trainingskarte sichtbar, Kamera bewegbar, bleibt über dem Boden und im Kartenbereich |
| W11 | Adaptive Terrain-Auflösung (später) | Ein-/Ausschalten von Punkten nach Rauheit und Entfernung wie in der `D3D.dll`, Optionsstufen 0.64/0.72/0.83 | XL | Bildrate auf dem XP-Testrechner besser als W8 ohne sichtbare Risse; nur wenn W8 zu langsam ist |
| W12 | Licht und Projektionen auf Objekten (später, mit Effekte) | dynamische Lichter je Eckpunkt, Schatten- und Abziehbilder auf Terrain und Objekten | L | Vergleich mit Original-Screenshots bei Nacht-Einsätzen und Explosionen |

W1 bis W7 sind ohne GL und ohne einander baubar, sobald die Grundlage (Dateischicht, Mathematik, Testrahmen) steht; W2 nutzt W1 (Schnittstelle aus 4.3 reicht zum parallelen Bau). W8 und W9 brauchen das Grafik-Subsystem (Texturen, Shader).

## 7. Offene Fragen

1. Verrechnung der beiden Terraintexturen (Großtextur je 8 x 8 Zellen und Oberflächentextur je Zelle): belegt sind zwei Stapel je Feld (Großtextur mit Umgebungsfarbe, Oberfläche mit Weiß, 3.2); offen sind Reihenfolge, Mischmodus, Rolle der `dobjsample`-Farbe und das negative v-Vorzeichen der Großtextur-Tabelle gegenüber dem positiven Zellversatz. Beleg-Stellen: `terrain_fill_patch_dual_1000dc80` `D3D 0x1000dc80`, `terrain_fill_patch_clipped_1000d4a0` `D3D 0x1000d4a0`, `terrain_render_data_1000e6c0` `D3D 0x1000e6c0`, Alpha in `D3D 0x1000d970`.
2. Klassentabelle `0x5abd28` (71 Namen mit Flagbyte) liegt nur in der Exe. Einbetten (Spielinhalt im Repo) oder zur Laufzeit aus der vorhandenen `StarshipTroopers.exe` lesen (Datei liegt im Spielordner, Daten statt Code)? Empfehlung: zur Laufzeit lesen, mit einer kleinen eigenen Rückfalltabelle für Bit `0x40` (Strahltests); Entscheidung.
3. Bedeutung der Klassenbits außer `0x40` (z.B. `Building` `0xf7`, `Tree` `0x6a`, `Skirt` `0xc0`) und der Instanzflags außer Bit 2 und 4.
4. Ferne Ebene (Kontext `+0xf0`, `0x5b7f80`): geklärt, Sichtweite des Levels (Leveltabelle `+0x58`); der Himmel wird auf Sichtweite - 1 eingepasst (`0x4efe98`). Nahe Ebene 1.0 ist nur vermutet.
5. Herkunft des Kartennamens (Kontext `+0x9c`).
6. Eingaben der Spielkamera: welche Tasten und Mausbewegungen Winkel, Neigung, Entfernung und Lage ändern, mit welcher Geschwindigkeit; Zusammenspiel mit `camera_update_47bfa0`.
7. `FOBJ+0x28`, `FOBJ+0x2c` mit 7 oder 8 Teilen (Animationsbilder, Zerstörungsstufen oder Detailstufen?), Instanzfeld `+0xb8`, Flächenflag `0x80000001`.
8. Wozu dient die Kreisbahn-Kamera `orbit_camera_update_4ed6e0` (Aufrufer offen)?
9. `ObjectCull`/`ObjectRadius`: wo gelesen und mit welcher Wirkung?
10. Sortierschlüssel der Zeichenrückrufe aus `fn_4edb00` und damit die genaue Zeichenreihenfolge von Terrain, Objekten, Himmel und durchscheinenden Klassen.
11. Achsrichtung der Welt (x Ost, y Nord?) gegenüber Bildschirm und taktischer Karte; erst im Bildvergleich prüfbar.
12. Randabblendung und Entfernungsnebel: belegt ist das Specular-Alpha aus z mit Schwellen `0x100231cc`, `0x100231d0`, `0x100231b8` und die Kappung bei 255 - Randbyte (`D3D 0x1000d970`); offen sind Nebelfarbe, Nebelart (Eckpunkt- oder Tabellennebel, Einstellung über `SPPD_*`) und die Werte der drei Konstanten.

## 8. Visible cell borders in the tunnels of C1M7 (RST-3896, 2026-12-22): not a render bug

The floor of C1M7 shows straight edges with a brightness step every 20 m. They are in the original textures, the engine draws them as the original does. Nothing was changed.

- **Position:** the edges lie on the borders of the cells (surface texture, one per 20 m cell). The big textures (8 x 8 cells) continue without a step: mean difference across a border 0.7 of 255, the same as inside a texture.
- **Data:** the surface textures of neighbouring cells differ in brightness by about 10 to 14 % at places. Example cells (24,25) and (25,25), both material `_23`, orientation 0: strips along the common border average RGB 106/65/36 and 95/57/31. The picture of the engine near (505, 501) shows steps of 6 to 19 % that change from cell to cell.
- **Orientation:** `surface_uv` equals the table of `grid_tables_init_543c70` `STTA 0x543c70` (disassembly read again). Of eight readings of the bits it gives the best fit between neighbours (test `world: C1M7 surface textures fit best with the orientation of the original`).
- **Texture state:** blend modes 0 and 1 in `feature_set_render_state_100093a0` `D3D 0x100093a0` set CLAMP and linear filters, as `render/gl_terrain.cpp` does.
- **Footage of the original:** video `gZQKLqjU-1o` (mission "Royalty II" = C1M7) shows straight borders in the floor too, e.g. at 18:00. They stand out less there because the scene is darker and lit by the lamps of the squad. No comparison from the same camera position was made.
