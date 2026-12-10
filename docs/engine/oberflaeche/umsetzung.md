# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau): Umsetzung (4)

Teil von [docs/engine/oberflaeche.md](../oberflaeche.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Kein Nachrichtensystem mit Nummern. Bildschirme und Widgets sind C++-Klassen mit virtuellen Methoden; Ereignisse sind ein `enum class`. Die Originalnummern stehen nur als Kommentar am Enum-Wert.
- Logische Koordinaten 640x480 für das Front End; die Grafik skaliert und setzt Ränder (wie `docs/renderer.md`, "Menü ohne Strecken"). Das HUD bekommt eine Ankerangabe je Rahmen (links, rechts, oben, unten), damit es bei echter Auflösung an den Rändern bleibt (offene Frage 2).
- Kein OpenGL in `engine/ui/`. Gezeichnet wird über eine schmale Schnittstelle der Grafik-2D-Schicht (Viereck mit Textur, UV, Farbe, Clip, Drehung). Damit ist die Oberfläche ohne Fenster testbar (Aufzeichnung der Zeichenaufrufe).
- Plattform nur über `engine/platform/platform.h` (Ereignisse `MouseMove`, `MouseDown`, `MouseUp`, `KeyDown`, `Text`). Maus in Fensterpixeln wird von der Grafikschicht in logische Koordinaten umgerechnet.
- Dateien nur über `engine/core/files.h`, Textzerlegung über `engine/core/text.h`.
- Feste Taktung 30 Hz: `tick()` je Logikschritt, `draw()` je Bild. Zeiten in Sekunden als `double` aus dem Takt, nicht aus der Uhr.

### 4.2 Module und Header

| Header | Inhalt |
|---|---|
| `engine/ui/profile_ini.h` | Leser mit der Semantik von `GetPrivateProfileString` (Abschnitte, Schlüssel ohne Groß-/Kleinschreibung, erstes Vorkommen, Anführungszeichen-Regel), auf `core/text.h` |
| `engine/ui/b2d.h` | B2D-Datenmodell und Parser, Rahmensuche, Boxsuche |
| `engine/ui/font.h` | Glyphentabelle aus einem B2D-Rahmen, Breite, Umbruch, Zeichnen über `Canvas` |
| `engine/ui/canvas.h` | Schnittstelle zur Grafik 2D (abstrakt), plus `RecordingCanvas` für Tests |
| `engine/ui/widget.h` | `Widget`, Baum, Treffertest, Hover und Fokus (`UiRoot`), `UiEvent` |
| `engine/ui/button.h`, `engine/ui/editbox.h` | Knopf mit Zustandsbildern und Klickverzögerung, Eingabefeld |
| `engine/ui/layout.h` | Bindung Rahmen zu Widgets: Bilder, Knöpfe aus `PB`, Namenstabellen zu Kennungen |
| `engine/ui/screen.h` | `Screen`, `ScreenManager` (Stapel/Baum, Ergebnis an den Eltern, Blende, Ladebildschirm) |
| `engine/ui/cursor.h` | Mauszeiger-Tabelle und Animation, Tooltips |
| `engine/ui/frontend/*.h` | Bildschirme des Front Ends (Hauptmenü, Training, Optionen, Laden/Speichern, neuer Zug, Kampagnenseiten, Ladebildschirm, Video) |
| `engine/ui/ingame/*.h` | Pause, Game Over, HUD, Taktikkarten, Einheitensymbole |

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/ui/b2d.h
namespace restta::ui {

struct B2dTexture {
    int uid = -1;             // UId (Verweisziel der Boxen), nicht der Abschnittsindex
    std::string path;         // aufgelöst relativ zum Ordner der B2D-Datei, normalisiert (core/files.h)
};

struct B2dBox {               // Zeile B<n>
    std::string name;
    int texture_uid = -1;     // -1: ohne Bild
    int id = 0;               // 100/101/102 bei Knopfrahmen, Zeichencode bei Schriften
    int x = 0, y = 0, w = 0, h = 0;   // linke obere Ecke im Rahmen, Pixel
    int tex_px = 0, tex_py = 0;       // Werkzeugangabe, vom Original nicht genutzt
    float u = 0, v = 0, du = 0, dv = 0;
};

struct B2dButton {            // Zeile PB<n>
    std::string control;      // Steuername, z.B. "GameOptions"
    std::string sprite_frame; // Rahmen mit den Zustandsbildern, " " = unsichtbar
    int flags = 0;            // in allen Dateien 0
    int x = 0, y = 0, w = 0, h = 0;
};

struct B2dFrame {
    std::string name;
    int width = 0, height = 0;
    std::vector<B2dBox> boxes;      // Dateireihenfolge
    std::vector<B2dButton> buttons;
    const B2dBox* box_by_id(int id) const;   // erstes Vorkommen
};

class B2dFile {
public:
    // Liest Text (Latin-1). base_dir: Spielpfad des Ordners der Datei, für die Texturpfade.
    static std::optional<B2dFile> parse(std::string_view text, std::string_view base_dir, std::string* error);
    static std::optional<B2dFile> load(const std::string& game_path);   // über core/files.h
    const B2dFrame* frame(std::string_view name) const;                 // ohne Groß-/Kleinschreibung
    const B2dTexture* texture(int uid) const;
    const std::vector<B2dFrame>& frames() const;
    const std::vector<B2dTexture>& textures() const;
};

}  // namespace restta::ui
```

```cpp
// engine/ui/canvas.h: was die Oberfläche von der Grafik 2D braucht
namespace restta::ui {

struct RectF { float x0, y0, x1, y1; };
using TextureId = uint32_t;   // 0 = keine Textur

class Canvas {
public:
    virtual ~Canvas() = default;
    virtual TextureId texture(const std::string& game_path) = 0;    // lädt .ppm einmal, Cache in gfx2d
    virtual void quad(TextureId tex, RectF dst, RectF uv, uint32_t argb) = 0;
    virtual void quad_rotated(TextureId tex, RectF dst, RectF uv, uint32_t argb, float angle, float px, float py) = 0;
    virtual void push_clip(RectF r) = 0;
    virtual void pop_clip() = 0;
    virtual void set_layer(int sort_key) = 0;   // Ebenen wie Tabelle 0x560990 (größer = weiter hinten, vermutet)
};

}  // namespace restta::ui
```

```cpp
// engine/ui/font.h
namespace restta::ui {

class Font {
public:
    // Aus einem Schriftrahmen: Box-Kennung = Zeichencode (0..255), Breite = Vorschub.
    static Font from_frame(const B2dFile& file, const B2dFrame& frame);
    int max_height() const;
    int advance(uint8_t c) const;             // 0 für fehlende Zeichen
    bool has_glyph(uint8_t c) const;
    int width(std::string_view s) const;      // Summe der Vorschübe
    // Umbruch an Leerzeichen auf max_width; Regel nach Arbeitspaket 4 (text_draw_until_width_538c40).
    std::vector<std::string_view> wrap(std::string_view s, int max_width) const;
    enum class Align { Left, Center, Right };
    void draw(Canvas& c, std::string_view s, float x, float y, uint32_t argb, Align a = Align::Left,
              float scale = 1.0f) const;
    void draw_shadow(Canvas& c, std::string_view s, float x, float y, uint32_t argb, uint32_t shadow, float offset) const;
};

enum class FontId { FrontEnd, TextBlocks, BigItalic, Verdana20 };   // Reihenfolge wie font_get_402d70
class FontSet {
public:
    bool load(std::string_view language_ext);   // Fonts/Fonts_<ext>.b2d, Ersatz siehe offene Fragen
    const Font& get(FontId id) const;
};

}  // namespace restta::ui
```

```cpp
// engine/ui/widget.h
namespace restta::ui {

enum class UiEvent {
    HoverEnter,     // Original 0x816
    HoverLeave,     // 0x817
    FocusGained,    // 0x813
    FocusLost,      // 0x814 (Ablehnung möglich, siehe Widget::release_focus)
    Pressed,        // 0x815
    Click,          // 0x823, nach der Klickverzögerung
    Hover,          // 0x821, Zeiger über einem Knopf (Auswahl in Listen)
    Submit, Cancel, // Eingabefeld: 0x8ab, 0x8a5/0x8ac
};

struct PointerEvent { float x, y; uint8_t buttons_down, buttons_pressed, buttons_released; };

class Widget {
public:
    virtual ~Widget() = default;
    int id = -1;                      // Kennung aus der Namenstabelle (+ Versatz)
    RectF rect{};                     // relativ zum Eltern, logische Pixel
    bool enabled = true;              // Original Bit 0 (gesperrt) invertiert
    bool visible = true;              // Original Bit 2 (aktiv)
    Widget* parent = nullptr;
    std::vector<std::unique_ptr<Widget>> children;   // hinten = oben

    virtual bool hit(float lx, float ly) const;      // Standard: Rechteck
    virtual void on_event(UiEvent, Widget* source) {}
    virtual bool release_focus(bool forced) { return true; }   // false = Fokus behalten (nur ohne Zwang)
    virtual void tick(double dt) {}
    virtual void draw(Canvas&, float ox, float oy) const {}
};

class UiRoot {   // ein Baum je Bildschirm oder Ebene
public:
    Widget* hit_test(float x, float y);              // von hinten, rekursiv, gesperrte/unsichtbare überspringen
    void pointer(const PointerEvent& e);             // Hover, Fokus, Pressed, Click wie Abschnitt 3.3
    void key(platform::Key k, bool down);
    void text(uint32_t codepoint);
    void tick(double dt);
    void draw(Canvas& c) const;
    Widget* focus() const;
    Widget* hover() const;
    std::function<void(Widget&, UiEvent)> on_widget_event;   // an den Bildschirm
};

}  // namespace restta::ui
```

```cpp
// engine/ui/screen.h
namespace restta::ui {

enum class ScreenKind { FrontEnd, MainMenu, NewPlatoon, LoadSave, MissionLoad, Campaign, Training, Video,
                        Options, Loading, Pause, GameOver /* ... */ };

class Screen {
public:
    virtual ~Screen() = default;
    virtual ScreenKind kind() const = 0;
    virtual void on_enter() {}                                  // Original Nachricht 1
    virtual void on_leave() {}                                  // Nachricht 2
    virtual void on_child_closed(ScreenKind child, int result) {}   // Nachricht 5
    virtual void on_widget(Widget& w, UiEvent e) {}
    virtual void tick(double dt) {}
    virtual void draw(Canvas& c) const {}
protected:
    void close(int result);            // Ausblende, danach Ergebnis an den Eltern (0x1014, 0x1016, 2, 5)
    Screen& open(std::unique_ptr<Screen> child);
    UiRoot ui;
};

class ScreenManager {
public:
    void set_root(std::unique_ptr<Screen> s);
    void tick(double dt);              // Blende, Schließen erst nach dem Tick (Warteschlange wie 0x5381f0)
    void draw(Canvas& c) const;
    void dispatch(const platform::Event& e);   // nur an den obersten Bildschirm
    struct Fade { double duration = 0.4; float target = 1.0f; };   // Werte belegt, Bedeutung vermutet
};

}  // namespace restta::ui
```

```cpp
// engine/ui/layout.h
namespace restta::ui {

struct NameId { const char* name; int id; };   // Tabellen wie 0x58bb28, als eigene Daten

// Baut aus einem Rahmen Bildwidgets (Boxen mit Textur) und Knöpfe (PB-Zeilen) unter parent, Ursprung origin.
// Knopf-Kennung = Tabelle[PB.control] + id_offset; unbekannte Steuernamen ergeben id -1 (wie name_table_lookup_4051e0).
void build_frame(Widget& parent, const B2dFile& file, const B2dFrame& frame, float origin_x, float origin_y,
                 std::span<const NameId> names, int id_offset, Canvas& canvas);

}  // namespace restta::ui
```

### 4.4 Datenfluss

```
Plattform-Ereignis -> ScreenManager::dispatch -> oberster Screen -> UiRoot::pointer/key/text
   -> Widget::on_event -> UiRoot::on_widget_event -> Screen::on_widget -> Spielzustand / open / close
Takt 30 Hz -> ScreenManager::tick -> Screen::tick -> UiRoot::tick (Klickverzögerung, Tastenwiederholung, Animation)
Bild -> ScreenManager::draw -> Screen::draw (Hintergrund, Texte) + UiRoot::draw -> Canvas -> Grafik 2D -> OpenGL 2.1
Laden -> B2dFile::load (core/files.h) -> Canvas::texture (Grafik 2D lädt .ppm)
```

Abhängigkeiten: `engine/ui` hängt von `core` (Dateien, Text, Log), `platform` (Ereignistypen), Grafik-2D-Schnittstelle (über `Canvas`), Lokalisierung (Textabfrage per Zeile) ab. Front-End- und Ingame-Bildschirme hängen zusätzlich von Spielstand, Kampagne, Optionen, Ton und Video ab; diese Abhängigkeiten nur in `engine/ui/frontend` und `engine/ui/ingame`, nicht im Kern.

XP und OpenGL 2.1: keine Anforderungen über `Canvas` hinaus; die Oberfläche braucht nur texturierte Vierecke mit Alpha, Scissor für Clips und eine Drehung (Matrix oder vorab gedrehte Ecken). Die B2D-Texturen sind quadratische Potenzen von 2 (16 bis 256, Abschnitt 2.3); Texturen anderer Größe (Videobilder, Profilbilder) sind Sache der Grafik-2D-Schicht.
