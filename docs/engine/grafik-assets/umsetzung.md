# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau): Umsetzung (4)

Teil von [docs/engine/grafik-assets.md](../grafik-assets.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Module

```
engine/assets/            reine Logik, ohne OpenGL, ohne Plattformcode, alles testbar
  image.h/.cpp            PPM P6/P7 dekodieren, Mip-Kette auf der CPU
  profile_ini.h/.cpp      INI-Leser mit der Semantik von GetPrivateProfileString (B2D)
  b2d.h/.cpp              B2D-Dokument (T, F/D, B, PB)
  font.h/.cpp             Schrifttabelle aus einem B2D-Rahmen
  pow.h/.cpp              POW-Container (Blöcke, Einträge), MATS-Satz
  materials.h/.cpp        materials.dat
  anim_keys.h/.cpp        tset.dat, qtset.dat, gepackte Schlüssel
  pdo.h/.cpp              PDO-Modell (Indizes statt Zeiger)
engine/gfx/
  texture_registry.h/.cpp Name -> TextureId, Namensregeln, Zustände, Alpha-Flag; GPU über TextureBackend
  model_library.h/.cpp    Name -> geladenes Modell (einmal je Name), Material -> TextureId, Maßstab
engine/render/            (Renderer-Agent) gl_texture_backend.cpp implementiert gfx::TextureBackend
engine/tools/b2d_compose  Werkzeug: Rahmen eines B2D als Bild ausgeben (Vergleich ohne Spiel)
```

`profile_ini` kann auch nach `engine/core/` wandern, wenn andere Subsysteme (Optionen, Spielstand `.plt`) dieselbe Semantik brauchen; das klärt die Integration.

### 4.2 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/assets/image.h
namespace restta::assets {

enum class PixelFormat : uint8_t { rgb8, rgba8 };

struct Image {
    int width = 0;
    int height = 0;
    PixelFormat format = PixelFormat::rgb8;
    std::vector<uint8_t> pixels;  // Zeilen in Dateireihenfolge, oberste zuerst (= UV v 0), kein Zeilenabstand
    int channels() const { return format == PixelFormat::rgba8 ? 4 : 3; }
};

struct PpmHeader { bool alpha = false; int width = 0; int height = 0; int maxval = 0; size_t data_offset = 0; };

// Nur Kopf (für das Alpha-Flag beim Registrieren, wie texture_slot_register_10011060).
std::optional<PpmHeader> read_ppm_header(std::span<const uint8_t> data, std::string* error = nullptr);
// Ganz: P6 und P7 in der Form von pnm_load_1000ee60 (P7 ohne PAM-Kopf). Fehler bei maxval != 255,
// Breite/Höhe keine Zweierpotenz, zu wenig Daten.
std::optional<Image> decode_ppm(std::span<const uint8_t> data, std::string* error = nullptr);
// Stufenzahl wie 0x100105c0: (int)(ln(w) * 1.442695041) - 2, mindestens 0.
int original_mip_count(int width);
// Box-Filter 2x2, Stufe 1..count (Stufe 0 ist das Bild selbst). GL 2.1 hat kein glGenerateMipmap.
std::vector<Image> build_mips(const Image& base, int count);
Image to_rgba(const Image& img);  // P6 mit Alpha 255

}  // namespace restta::assets
```

```cpp
// engine/assets/profile_ini.h
namespace restta::assets {

// Semantik von GetPrivateProfileStringA: Abschnitte/Schlüssel ohne Groß-/Kleinschreibung, erster Treffer gilt,
// Wert getrimmt, umschließende Anführungszeichen nur entfernt, wenn der Wert mit '"' beginnt und endet,
// höchstens 0x3ff Zeichen (Puffer 0x400 in fn_53a030), Zeilen mit ';' sind Kommentar.
class ProfileIni {
public:
    explicit ProfileIni(std::string_view text);
    std::optional<std::string_view> get(std::string_view section, std::string_view key) const;
    int get_int(std::string_view section, std::string_view key, int fallback) const;  // wie GetPrivateProfileIntA
};

}  // namespace restta::assets
```

```cpp
// engine/assets/b2d.h
namespace restta::assets {

struct B2dTexture { int uid = -1; std::string path; };  // [T<n>]: F=, UId= ; path wie in der Datei

struct B2dBitmap {                 // B<n>= (13 Felder)
    std::string name;
    int texture_uid = -1;          // -1: ohne Textur
    int id = 0;                    // Zeichencode bzw. 100/101/102 bei Knopfrahmen
    int x = 0, y = 0;              // Lage im Rahmen
    int w = 0, h = 0;              // Größe in Bildschirmpixeln
    int src_x = 0, src_y = 0;      // Editorwerte, vom Original verworfen
    float u = 0, v = 0, du = 0, dv = 0;
};

struct B2dButton {                 // PB<n>= (7 Felder)
    std::string name, frame;
    int value = 0;
    int x = 0, y = 0, w = 0, h = 0;
};

struct B2dFrame {
    std::string name;              // D= "Name" w h
    int width = 0, height = 0;
    std::vector<B2dBitmap> bitmaps;  // Dateireihenfolge
    std::vector<B2dButton> buttons;
    const B2dBitmap* find_id(int id) const;          // erster in Dateireihenfolge
};

struct B2dDocument {
    std::vector<B2dTexture> textures;
    std::vector<B2dFrame> frames;
    const B2dFrame* find_frame(std::string_view name) const;  // ohne Groß-/Kleinschreibung
    const B2dTexture* find_texture(int uid) const;
};

// Folgen T<n>, F<n>, B<n>, PB<n> enden am ersten fehlenden Index bzw. an der ersten Zeile mit falscher Feldzahl.
std::optional<B2dDocument> parse_b2d(std::string_view text, std::string* error = nullptr);
// Texturpfad relativ zum Ordner der .b2d auflösen (".\Textures\x.ppm" -> "fonts/textures/x.ppm").
std::string b2d_resolve_path(std::string_view b2d_path, std::string_view texture_path);

}  // namespace restta::assets
```

```cpp
// engine/assets/font.h
namespace restta::assets {

struct Glyph {
    bool present = false;          // id != 0 und Textur vorhanden: wird gezeichnet
    int w = 0, h = 0;              // w ist auch der Vorschub
    float u = 0, v = 0, du = 0, dv = 0;
    int texture_uid = -1;
};

struct Font {
    int max_w = 0, max_h = 0;      // wie +4 / +0 der Tabelle aus 0x5383e0
    std::array<Glyph, 256> glyphs{};
    int advance(uint8_t c) const { return glyphs[c].w; }
    int text_width(std::string_view s) const;   // Summe der Vorschübe (0x5384b0)
};

// Rahmen frame aus doc; nullopt, wenn er fehlt (Original: fataler Fehler 0x5acfcc).
std::optional<Font> build_font(const B2dDocument& doc, std::string_view frame);
inline constexpr const char* kFontFrames[4] = {"FrontEnd", "text blocks", "BigItalicFont", "Verdana20PT"};

}  // namespace restta::assets
```

```cpp
// engine/assets/anim_keys.h, materials.h
namespace restta::assets {

struct PosKey { vec3 p; };
struct RotKey { vec4 q; float time; float inv_duration; };  // q = (x, y, z, w), Zeit in Ticks (4800/s)

inline uint32_t rot_index(uint32_t packed) { return packed & 0xffffu; }
inline uint32_t pos_index(uint32_t packed) { return packed >> 16; }

struct KeyPools {
    std::vector<PosKey> pos;   // tset.dat
    std::vector<RotKey> rot;   // qtset.dat
};
std::optional<KeyPools> load_key_pools(const files::FileSystem& fs, std::string* error = nullptr);
inline constexpr int kTicksPerSecond = 4800;

struct MaterialNames { std::vector<std::string> paths; };  // Index = Materialindex der PDO-Dreiecke
std::optional<MaterialNames> load_materials(const files::FileSystem& fs, std::string* error = nullptr);

}  // namespace restta::assets
```

```cpp
// engine/assets/pdo.h
namespace restta::assets {

struct PdoVertex { vec3 pos; vec3 normal; uint32_t colour = 0; float u = 0, v = 0; };
struct PdoTriangle { uint32_t material = 0; vec3 normal; uint32_t flags = 0; uint32_t v[3] = {}; };
inline constexpr uint32_t kTriDoubleSided = 0x1;

struct PdoNode {
    std::string name;
    uint32_t child_count = 0;
    uint32_t bone = 0;             // +0x04
    int parent = -1;               // -1 = Wurzel
    uint32_t kind = 0;             // +0x28: Bit 1 nicht animiert, 2 Anhängepunkt
    uint32_t flags = 0;            // +0x2c
    std::array<uint32_t, 31> raw{};  // ganzer Satz für noch offene Felder
    std::vector<PdoVertex> vertices;
    std::vector<PdoTriangle> triangles;
};

struct PdoLevel { uint32_t param = 0; std::vector<PdoNode> nodes; };  // Abschnitt, +4 = param
struct PdoTrack { std::vector<uint32_t> keys; };                     // gepackt, siehe anim_keys.h
struct PdoAnimation { std::string name; uint32_t rate = 0; uint32_t length_ticks = 0; std::vector<PdoTrack> tracks; };

struct PdoModel {
    std::string name;
    float radius = 0;
    vec3 extent;
    std::vector<PdoAnimation> animations;   // tracks.size() == Knotenzahl
    std::vector<PdoLevel> levels;           // nodes.size() == Knotenzahl
};

// Liest die Datei feldweise (kein memcpy in Strukturen), prüft jeden Offset gegen die Dateigröße und die
// erwartete Lage; Fehler statt Absturz bei kaputten Dateien.
std::optional<PdoModel> parse_pdo(std::span<const uint8_t> data, std::string* error = nullptr);
void apply_scale(PdoModel& m, float scale);   // Positionen, Radius, Ausdehnung wie 0x5340e0

}  // namespace restta::assets
```

```cpp
// engine/assets/pow.h
namespace restta::assets {

struct PowEntry { std::array<char, 4> tag{}; uint32_t offset = 0; uint32_t size = 0; };
struct PowBlock { std::array<char, 4> tag{}; std::vector<PowEntry> entries; };

class PowFile {
public:
    static std::optional<PowFile> parse(std::span<const uint8_t> data, std::string* error = nullptr);
    const std::vector<PowBlock>& blocks() const;
    std::vector<const PowBlock*> find_blocks(std::string_view tag) const;   // in Dateireihenfolge
    std::span<const uint8_t> entry_data(const PowEntry& e) const;
};

struct PowMaterial { std::string name; uint32_t colours[3] = {}; std::string texture_path; };  // MATS, Felder vorläufig
std::optional<PowMaterial> parse_mats(std::span<const uint8_t> entry);

}  // namespace restta::assets
```

```cpp
// engine/gfx/texture_registry.h
namespace restta::gfx {

using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0;   // IDs ab 1

// Vom Renderer implementiert (OpenGL 2.1). Bekommt RGBA8-Stufen, gibt einen eigenen Griff zurück.
class TextureBackend {
public:
    virtual ~TextureBackend() = default;
    virtual uintptr_t create(const assets::Image& base, std::span<const assets::Image> mips) = 0;
    virtual void destroy(uintptr_t handle) = 0;
};

struct TextureSettings {
    bool low_res_all = false;      // SPPD_SetLowResTextureState
    bool low_res_effects = true;   // SPPD_SetLowResEffectTextureState, Vorgabe wie SPPD_Create
    bool preload = true;           // SPPD_EnableTexturePreLoad, Vorgabe 1 (0x100284a8)
    bool mipmaps = true;           // AutoMipMap; Vorgabe offen
    bool fallback_to_full = true;  // Abweichung: fehlt <name>_l.ppm, die volle Datei nehmen
};

class TextureRegistry {
public:
    TextureRegistry(const files::FileSystem& fs, TextureBackend* backend);

    // Gegenstück zu SPPD_TextureGetID: Low-Res-Regel (strstr "effects" mit Groß-/Kleinschreibung auf dem
    // übergebenen Namen), Ersetzen, Entdoppeln ohne Groß-/Kleinschreibung, neue ID fortlaufend, Alpha-Flag aus
    // dem Dateikopf. Gibt auch bei fehlender Datei eine ID (wie das Original), die sich dann nicht laden lässt.
    TextureId get_id(std::string_view name);

    bool is_alpha(TextureId id) const;              // P7, entspricht Flag 0x10
    bool ensure_loaded(TextureId id);               // für den Renderer beim ersten Zeichnen
    uintptr_t backend_handle(TextureId id) const;   // 0 = nicht geladen oder fehlgeschlagen
    const std::string& resolved_path(TextureId id) const;

    // Schalter; geben den alten Wert zurück wie die SPPD-Exporte.
    bool set_low_res_all(bool on);
    bool set_low_res_effects(bool on);
    bool set_preload(bool on);
    void set_replace_extension(std::string_view compare, std::string_view replace);

    void purge();                                    // alle GPU-Objekte frei, IDs bleiben (SPPD_PurgeTextures, vermutet)
    void preload_dir(std::string_view dir);          // optional, statt SPPD_PreCacheTextures
};

// Detailstufe (Optionsfeld +0x10) auf Schalter abbilden wie 0x4edb00; models_low_res steuert ModelLibrary.
struct DetailFlags { bool effects_low_res; bool models_low_res; };
DetailFlags detail_flags(int option_detail);

}  // namespace restta::gfx
```

```cpp
// engine/gfx/model_library.h
namespace restta::gfx {

using ModelId = int32_t;   // -1 = keins

struct LoadedModel {
    assets::PdoModel model;                 // Materialindizes schon zu TextureId umgesetzt
    float scale = 1.0f;
};

class ModelLibrary {
public:
    ModelLibrary(const files::FileSystem& fs, TextureRegistry& textures, const assets::MaterialNames& materials);
    // Wie 0x5344a0: Name ohne Endung entscheidet; ".pow" und andere Endungen werden zu ".pdo"; ein Name wird nur
    // einmal geladen. models_low_res lädt die Texturen mit _l (g_5bca60).
    ModelId load(std::string_view path, float scale);
    ModelId find(std::string_view name) const;
    const LoadedModel* get(ModelId id) const;
    void set_models_low_res(bool on);
    void release(ModelId id);
    void release_all();
};

}  // namespace restta::gfx
```

### 4.3 Datenfluss

```
Start:   FileSystem ─► load_materials ─► MaterialNames
                    └► load_key_pools ─► KeyPools ─────────────► Objekte/Animation (Abtasten)
Menü:    "Fonts/Fonts_eng.b2d" ─► ProfileIni ─► parse_b2d ─► B2dDocument ─► build_font ─► Font ─► Oberfläche
                                                          └► T-Pfade ─► TextureRegistry::get_id ─► TextureId
Zeichnen: Renderer ─► ensure_loaded(id) ─► decode_ppm ─► build_mips ─► TextureBackend::create (GL)
Einsatz: ModelLibrary::load("export/pows/x.pow") ─► .pdo ─► parse_pdo ─► apply_scale ─► Material ─► get_id
         Terrain ─► PowFile ─► MATS ─► get_id
```

### 4.4 Hinweise für OpenGL 2.1 und XP

- Texturen als `GL_RGBA8` hochladen, `P6` vorher auf RGBA erweitern (`to_rgba`), `glPixelStorei(GL_UNPACK_ALIGNMENT, 1)` für Breiten 4 und 8.
- Mipmaps auf der CPU (`build_mips`) und `GL_TEXTURE_MAX_LEVEL` auf die Stufenzahl setzen (GL 1.2), sonst ist die Textur unvollständig, wenn weniger Stufen als bis 1 x 1 da sind. Alternative `GL_GENERATE_MIPMAP` (GL 1.4) erzeugt alle Stufen bis 1 x 1, das weicht in der Ferne leicht ab.
- Größte Textur ist 256 x 256, alle Zweierpotenzen: keine Erweiterung nötig, auch nicht für die GeForce 7800 unter XP.
- Speicher: alle 5558 Bilder voll entpackt sind 88,96 Mio. Pixel, als RGBA rund 340 MiB, mit Mipmaps rund 450 MiB (aus der Größenverteilung in 2.1). Darum verzögert laden wie das Original und Karten-Texturen beim Kartenwechsel freigeben (`purge`).
- Keine Datei wird direkt mit `fopen` geöffnet, nur über `files::FileSystem` (Groß-/Kleinschreibung unter Linux und macOS).

### 4.5 Abhängigkeiten

- braucht: `core/files.h`, `core/binary.h` (`BinaryReader`), `core/text.h` (`LineReader`, `parse_int`, `parse_float`), `core/math.h` (`vec3`, `vec4`), `core/log.h`.
- wird gebraucht von: Renderer (Backend, Alpha-Flag), Oberfläche (B2D, Schriften), Objekte (Modelle, Schlüssel), Terrain (POW, Texturen), Effekte (Texturen), Optionen (Detailstufe).
