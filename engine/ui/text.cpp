// Schrift-Layout und Zeichnen (ui/text.h), Paket w4-canvas.
//
// Belegt am Nachbau (Nvidia-Stand, Basis 0x400000; src/re/game/text_53.cpp, text_53_w151.cpp):
//
// Eine Zeile (glyphs_draw_538550 0x538550, string_draw_5386a0 0x5386a0):
// - je Byte die Glyphe (Tabelle font + 8 + c * 0x34), gezeichnet nur mit Kennung (+0x10) und Texturkennung (+0x38),
//   der Stift rückt immer um die Breite vor (+0x1c, auch ohne Bild). Länge per strlen: ein Nullbyte beendet den Text.
// - y ist die obere Kante: quad_submit_53a900 0x53a900 setzt die Ecken (x, y) bis (x + w, y + h) und liest vom Bild nur
//   Größe und UV. Glyphen verschiedener Höhe hängen also oben bündig, ohne Grundlinie.
// - Ausrichtung: rechts string_draw_minus_width_538730 0x538730 (x - Breite), mittig
//   string_draw_minus_scaled_width_5386e0 0x5386e0 (x - Breite * 0.5, Konstante 0x55c308 = 0.5; "scaled" heißt hier
//   nur die halbe Breite, keine Skalierung der Glyphen).
// - Skalierung gibt es nur in glyphs_draw_538dd0 0x538dd0 und string_glyphs_draw_minus_scaled_width_538e70 0x538e70
//   (nur Text im Einsatz, Aufrufer 0x4a67d0, 0x4abe30, 0x495ea0): Größe und Vorschub mal scale, jede Glyphe aber
//   senkrecht um y zentriert
//   (sprite_quad_clipped_scaled_53b680 0x53b680 zieht die halbe skalierte Höhe ab). Hier bleibt y auch skaliert die
//   obere Kante (ui/text.h); wer 0x538e70 nachbildet, rechnet die Mitte selbst (offen für die HUD-Pakete).
// - Schatten string_draw_with_shadow_538780 0x538780 (ebenso 0x5387f0 mittig, 0x538860 rechts): erst der Text mit
//   (x, y, z, Farbe), dann der Schatten bei (x - 1, y + 1) mit z + 0.5 (0x55c308) und Farbe 0xff000000. Das größere z
//   legt den Schatten hinter den Text; weil der HUD-Durchgang mit Tiefentest LEQUAL und Tiefe schreiben ohne Alphatest
//   zeichnet (render/blend_state.cpp, Mischart 8), verdecken auch die durchsichtigen Teile der Glyphenvierecke den
//   Schatten: sichtbar bleibt er nur außerhalb der Glyphenvierecke (unterste Zeile, linker Rand der ersten Glyphe).
//   Am Bild belegt: restta_menushot bildet das nach (Text auf Ebene 300, danach Schatten auf Ebene 250) und trifft die
//   Willkommenszeile des Screenshots gegenprobe-off-all-12s.png pixelgenau (Abweichung 0,000 im Textfeld, Hintergrund
//   0x262a33, Schatten nur in der Zeile unter den Glyphen). Der Wert 1.5 im Optionsmenü (options_sound_draw_52bf70
//   0x52bf70) ist das z, keine Schattengröße; 0xffcfe1ff ist die Textfarbe.
//   Seit Welle 6 (w6-oberflaeche, architektur.md 16) wie das Original: erst der Text, dann der Schatten bei
//   (x - 1, y + 1), unskaliert; die Teile des Schattens, die ein Viereck des Texts verdeckt, entfallen (Rechteck minus
//   Rechtecke, UV anteilig), statt über die Tiefe. Gleiches Bild, ohne dass ui die Ebene des Canvas kennen muss.
//   TextStyle::shadow_offset (eingefroren, "Versatz nach rechts unten", Vorgabe 1.5) wird nicht mehr gelesen: 1.5 ist
//   im Original das z, nicht der Versatz (Änderungswunsch an ui/text.h im Bericht).
//   Erweiterung: draw_block zeichnet den Schatten auf dieselbe Weise (0x538c40 kennt keinen Schatten), verdeckt von
//   allen Zeilen des Blocks.
//
// Kommas (Befund Welle 6, Abnahme 3.12.): Die Box ',' der Schrift FrontEnd zeigt in font.ppm den Punkt oben, die von
// "text blocks" unten (Test in tests/ui/test_text.cpp). Das Zeichnen hier entspricht 0x538550; die Apostrophe kamen
// von der Schriftwahl im Front End (Übersicht und Besprechung zeichnen im Original mit Schrift 1).
//
// Mehrzeilig (fn_538a30 0x538a30 je Zeile, Schleifen text_lines_draw_limited_538cd0 0x538cd0,
// repeat_538a30_until_done_538d30 0x538d30, text_draw_until_width_538c40 0x538c40):
// - Wörter liefert text_first_word_5389b0 0x5389b0: Leerzeichen davor werden übersprungen (also auch am Zeilenanfang
//   und mehrfach hintereinander), ein Wort endet an ' ' oder '\n'; ein '\n' vor dem nächsten Wort ist ein eigenes
//   Stück der Länge 0. Tabulator und '\r' gehören zum Wort.
// - Je Stück: Breite = Summe der Vorschübe (char_table_sum_5384f0 0x5384f0). Überlauf, wenn Abstände + Breite +
//   bisherige Summe > Zeilenbreite (Ganzzahlsumme gegen float); Abstände = Zahl der Wörter mal Breite des Leerzeichens
//   der Schrift (font + 0x69c = Glyphe 0x20, +0x1c). Geprüft wird vor allem anderen, auch bei '\n' und Farbcodes.
// - Ein '\n' beendet die Zeile (verbraucht). Ein Wort, das mit '^' beginnt, ist ein Farbcode: Farbe aus der Tabelle
//   0x5acee4 mit dem Zeichen dahinter als Index, das Wort selbst wird nicht gezeichnet und zählt keinen Abstand.
//   Tabelle (Index '0' bis '9', 0x5acfa4 bis 0x5acfc8): '0' ist die Zelle 0x5acfa4, in die 0x538c40 die Farbe des
//   Aufrufs schreibt (also Grundfarbe), '1' 0xffff0000, '2' 0xff00ff00, '3' 0xff0000ff, '4' 0xffffffff,
//   '5' 0xff000000, '6' 0xff9dc2ff, '7' 0xfffae59e, '8' 0xffff0000, '9' 0xfffae550. Die Missionstexte nutzen ^0, ^1,
//   ^7, ^8, ^9, stets als eigenes Wort ("^1 45"). Einfache Textzeilen (0x538550) deuten '^' nicht.
// - Zeilenende durch Überlauf mit mehr als einem Wort: Blocksatz, Abstand (Zeilenbreite - Summe) / (Wörter - 1)
//   (text_lines_draw_538950 0x538950). Sonst (letzte Zeile, '\n', ein Wort) Abstand = Breite des Leerzeichens
//   (text_lines_draw_spaced_5388d0 0x5388d0). Je Wort gilt die Farbe, die beim Einsammeln galt.
// - Zeilenhöhe = größte Glyphenhöhe der Schrift (Wort 0 der Tabelle, font_frames_copy_5383e0 0x5383e0): 0x538cd0
//   rückt y je Zeile um *font plus seinen float-Abstand vor, 0x538c40 um *font. 0x538c40 zeichnet eine Zeile nur,
//   solange bisherige Höhe + Zeilenhöhe < Grenze (echt kleiner).
#include "ui/text.h"

#include "assets/b2d.h"
#include "core/files.h"

#include <map>
#include <string>

namespace restta::ui {

namespace {

// Versatz des Schattens (string_draw_with_shadow_538780: x - 1, y + 1, unabhängig von der Skalierung).
constexpr float kShadowDx = 1.0f;
constexpr float kShadowDy = 1.0f;

// Farbcodes '0' bis '9' (Tabelle 0x5acee4, Index = Zeichen; '0' = Grundfarbe des Aufrufs).
constexpr Argb kCodeColours[10] = {0,          0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffffff,
                                   0xff000000, 0xff9dc2ff, 0xfffae59e, 0xffff0000, 0xfffae550};

std::string_view until_nul(std::string_view s) {
    const size_t p = s.find('\0');
    return p == std::string_view::npos ? s : s.substr(0, p);
}

const assets::Font& empty_font() {
    static const assets::Font f;
    return f;
}

int font_index(FontId id) {
    const int i = static_cast<int>(id);
    return i >= 0 && i < kFontCount ? i : -1;
}

// Ein Stück wie text_first_word_5389b0.
struct Token {
    size_t begin = 0, end = 0;  // Wort: [begin, end); Zeilenumbruch: das '\n' selbst
    bool newline = false;
};

bool next_token(std::string_view s, size_t pos, Token& t) {
    while (pos < s.size() && s[pos] == ' ') ++pos;
    if (pos >= s.size()) return false;
    if (s[pos] == '\n') {
        t = {pos, pos + 1, true};
        return true;
    }
    size_t e = pos;
    while (e < s.size() && s[e] != ' ' && s[e] != '\n') ++e;
    t = {pos, e, false};
    return true;
}

struct LaidWord {
    std::string_view text;
    int width = 0;
    Argb colour = 0;
};

struct LaidLine {
    std::string_view text;  // vom ersten bis zum letzten verbrauchten Stück (ohne '\n')
    std::vector<LaidWord> words;
    int total = 0;         // Summe der Wortbreiten
    bool justify = false;  // Überlauf mit mehr als einem Wort: Blocksatz
};

// Überlauf wie 0x538a30: Abstände + Breite + bisherige Summe > Zeilenbreite (Ganzzahlsumme gegen float).
bool overflows(int gaps, int width, int total, float max_w) {
    return static_cast<double>(gaps + width + total) > static_cast<double>(max_w);
}

// Breite eines Stücks (char_table_sum_5384f0); ein '\n' hat keine.
int token_width(const assets::Font& font, std::string_view s, const Token& t) {
    return t.newline ? 0 : font.text_width(s.substr(t.begin, t.end - t.begin));
}

// Farbe nach dem Farbcode word ('^' und Zeichen); base = Farbe des Aufrufs (Code '0').
Argb code_colour(std::string_view word, Argb colour, Argb base) {
    const char c = word.size() > 1 ? word[1] : '\0';
    // ABWEICHUNG: andere Zeichen als '0' bis '9' lesen im Original fremde Daten hinter der Tabelle als Farbe; hier
    // bleibt die Farbe. '^' allein ebenso (Original: Index 0, Zelle 0x5acee4).
    if (c >= '0' && c <= '9') return c == '0' ? base : kCodeColours[c - '0'];
    return colour;
}

// Was für alle Zeilen eines Texts gleich ist.
struct LayoutContext {
    const assets::Font& font;
    std::string_view s;  // Text bis zum ersten Nullbyte
    float max_w;
    Argb base;  // Farbe des Aufrufs (Code '0')
    int space;  // Breite des Leerzeichens der Schrift
};

// Eine Zeile wie fn_538a30 ab dem Stück t. pos (Ende des zuletzt verbrauchten Stücks) und colour laufen über die
// Zeilen weiter.
// ABWEICHUNG: Passt schon das erste Stück nicht, liefert 0x538a30 0 und der ganze Rest des Texts entfällt. Hier steht
// es allein in seiner Zeile (ragt über die Breite) und der Text geht weiter; geprüft wird darum erst vor dem nächsten
// Stück.
LaidLine lay_line(const LayoutContext& ctx, Token& t, size_t& pos, Argb& colour) {
    LaidLine line;
    int gaps = 0;
    bool overflow = false;
    const size_t first = t.begin;
    size_t last_end = t.begin;
    while (true) {
        const std::string_view word = ctx.s.substr(t.begin, t.end - t.begin);
        const int width = token_width(ctx.font, ctx.s, t);
        pos = t.end;
        if (t.newline) break;
        last_end = t.end;
        if (word[0] == '^') {
            colour = code_colour(word, colour, ctx.base);
        } else {
            line.words.push_back({word, width, colour});
            line.total += width;
            gaps += ctx.space;
        }
        if (!next_token(ctx.s, pos, t)) break;
        if (overflows(gaps, token_width(ctx.font, ctx.s, t), line.total, ctx.max_w)) {
            overflow = true;
            break;
        }
    }
    line.text = ctx.s.substr(first, last_end > first ? last_end - first : 0);
    line.justify = overflow && line.words.size() > 1;
    return line;
}

// Zeilen wie fn_538a30 nacheinander. base = Farbe des Aufrufs (Code '0').
std::vector<LaidLine> layout(const assets::Font& font, std::string_view text, float max_w, Argb base) {
    std::vector<LaidLine> lines;
    const LayoutContext ctx{font, until_nul(text), max_w, base, font.advance(' ')};
    Argb colour = base;
    size_t pos = 0;
    Token t;
    while (next_token(ctx.s, pos, t)) lines.push_back(lay_line(ctx, t, pos, colour));
    return lines;
}

// Eine Folge von Glyphen einer Schrift ab (x, y), y ist die obere Kante.
struct GlyphRun {
    int font = 0;  // Index in FontSet::Impl::fonts
    std::string_view text;
    float x = 0, y = 0;
    float scale = 1.0f;
    Argb colour = 0;
};

// UV des Teilrechtecks p eines Glyphenvierecks dst (anteilig).
RectF part_uv(const assets::Glyph& g, const RectF& dst, const RectF& p) {
    const float dw = dst.width(), dh = dst.height();
    return RectF{g.u + (p.x0 - dst.x0) / dw * g.du, g.v + (p.y0 - dst.y0) / dh * g.dv,
                 g.u + (p.x1 - dst.x0) / dw * g.du, g.v + (p.y1 - dst.y0) / dh * g.dv};
}

// p ohne t als höchstens vier Rechtecke (oben, unten, links, rechts) nach out.
void subtract(const RectF& p, const RectF& t, std::vector<RectF>& out) {
    RectF i;
    if (!intersect(p, t, &i)) {
        out.push_back(p);
        return;
    }
    if (p.y0 < i.y0) out.push_back({p.x0, p.y0, p.x1, i.y0});
    if (i.y1 < p.y1) out.push_back({p.x0, i.y1, p.x1, p.y1});
    if (p.x0 < i.x0) out.push_back({p.x0, i.y0, i.x0, i.y1});
    if (i.x1 < p.x1) out.push_back({i.x1, i.y0, p.x1, i.y1});
}

// Teile von dst, die kein Rechteck aus covered verdeckt.
std::vector<RectF> uncovered(const RectF& dst, const std::vector<RectF>& covered) {
    std::vector<RectF> parts(1, dst), next;
    for (const RectF& t : covered) {
        next.clear();
        for (const RectF& p : parts) subtract(p, t, next);
        parts.swap(next);
        if (parts.empty()) break;
    }
    return parts;
}

}  // namespace

struct FontSet::Impl {
    std::array<assets::Font, kFontCount> fonts{};
    std::array<std::array<TextureId, 256>, kFontCount> textures{};
    std::array<bool, kFontCount> set{};
    std::string file;       // von load gelesene Datei
    TextObserver observer;  // Debug-Schnittstelle (set_observer)

    // Stift über die Glyphen von run wie 0x538550: je Glyphe mit Bild fn(Textur, Glyphe, Viereck); der Stift rückt
    // immer um die Breite vor. Rückgabe: Stift am Ende.
    template <typename Fn>
    float each_glyph(const GlyphRun& run, Fn&& fn) const {
        const assets::Font& font = fonts[static_cast<size_t>(run.font)];
        float pen = run.x;
        for (const char ch : run.text) {
            const uint8_t c = static_cast<uint8_t>(ch);
            const assets::Glyph& g = font.glyphs[c];
            const TextureId tex = textures[static_cast<size_t>(run.font)][c];
            if (g.present && tex != kNoTexture) {
                fn(tex, g,
                   RectF{pen, run.y, pen + static_cast<float>(g.w) * run.scale,
                         run.y + static_cast<float>(g.h) * run.scale});
            }
            pen += static_cast<float>(g.w) * run.scale;
        }
        return pen;
    }

    // Glyphen einer Zeile zeichnen (0x538550); Rückgabe: Stift am Ende. covered (falls gesetzt) bekommt das Rechteck
    // jedes gezeichneten Vierecks (für den Schatten).
    float glyphs(Canvas& canvas, const GlyphRun& run, std::vector<RectF>* covered = nullptr) const {
        return each_glyph(run, [&](TextureId tex, const assets::Glyph& g, const RectF& dst) {
            canvas.quad(tex, dst, RectF{g.u, g.v, g.u + g.du, g.v + g.dv}, run.colour);
            if (covered) covered->push_back(dst);
        });
    }

    // Schatten wie string_draw_with_shadow_538780: dieselben Glyphen bei (x - 1, y + 1) hinter dem Text (run liegt
    // schon dort). Was die Vierecke des Texts verdecken (Tiefentest des HUD-Durchgangs, Kopf der Datei), wird nicht
    // gezeichnet: je Glyphe nur die Teilrechtecke außerhalb von covered, mit dem passenden Ausschnitt der UV.
    void shadow(Canvas& canvas, const GlyphRun& run, const std::vector<RectF>& covered) const {
        each_glyph(run, [&](TextureId tex, const assets::Glyph& g, const RectF& dst) {
            for (const RectF& p : uncovered(dst, covered)) canvas.quad(tex, p, part_uv(g, dst, p), run.colour);
        });
    }
};

namespace {

// Schriftdatei der Sprache, sonst die englische, sonst die der CD.
std::string font_path(const files::FileSystem& fs, std::string_view language_ext, Diagnostics* diag) {
    std::string path = assets::font_file_path(language_ext);
    if (fs.exists(path)) return path;
    // ABWEICHUNG (oberflaeche.md 7 Frage 1): Es gibt nur Fonts_eng und Fonts_ger. Das Original scheitert ohne Datei an
    // font_frames_copy_5383e0 (bt_fatal 0x5acfcc); hier gilt die englische Schrift, ohne sie (1.0 von CD) die Schrift
    // der CD.
    std::string other = assets::font_file_path("eng");
    if (!fs.exists(other)) other = assets::kCdFontPath;
    if (diag) diag->push_back({0, "font.fallback", "Schriftdatei " + path + " fehlt, " + other + " geladen"});
    return other;
}

// Texturkennungen der Glyphen, eine Anmeldung je Textur des Dokuments.
struct GlyphTextures {
    const assets::B2dDocument& doc;
    const TextureLookup& textures;
    std::map<int, TextureId> by_uid;

    TextureId of(const assets::Glyph& g) {
        if (!g.present) return kNoTexture;
        auto it = by_uid.find(g.texture_uid);
        if (it == by_uid.end()) {
            const assets::B2dTexture* t = doc.find_texture(g.texture_uid);
            const TextureId tid = (t && textures) ? textures(doc.texture_path(*t)) : kNoTexture;
            it = by_uid.emplace(g.texture_uid, tid).first;
        }
        return it->second;
    }
};

// Zeilenbeginn und Wortabstand einer Blockzeile.
struct LinePlacement {
    float x = 0;
    float gap = 0;
};

// Was für alle Zeilen eines Blocks gleich ist (draw_block).
struct BlockMetrics {
    float scale = 1.0f;
    float max_w = 0;  // Zeilenbreite ohne Skalierung
    float space = 0;  // Breite des Leerzeichens mit Skalierung
};

LinePlacement place_line(const LaidLine& line, const BlockMetrics& m, const RectF& box, TextAlign align) {
    const size_t n = line.words.size();
    LinePlacement at{box.x0, m.space};
    const float line_w =
        static_cast<float>(line.total) * m.scale + (n > 1 ? static_cast<float>(n - 1) * m.space : 0.0f);
    if (align == TextAlign::Left) {
        if (line.justify) {
            // ORIGINAL: Blocksatz wie 0x538a30 (float-Rechnung: Rest und Wortzahl - 1 je als float).
            const float rest = static_cast<float>(static_cast<double>(m.max_w) - static_cast<double>(line.total));
            at.gap = rest / static_cast<float>(n - 1) * m.scale;
        }
    } else if (align == TextAlign::Center) {
        at.x = box.x0 + (box.width() - line_w) * 0.5f;
    } else {
        at.x = box.x1 - line_w;
    }
    return at;
}

// Meldung einer gezeichneten Blockzeile ohne Text, Lage und Größe.
DrawnText block_report(const LaidLine& line, const TextStyle& style, float scale) {
    DrawnText d;
    d.font = style.font;
    d.align = style.align;
    d.colour = line.words.front().colour;  // nach Farbcodes die Farbe des ersten Worts
    d.scale = scale;
    d.block = true;
    return d;
}

// Wörter einer Zeile mit einem Leerzeichen dazwischen, ohne Farbcodes.
std::string joined_words(const LaidLine& line) {
    std::string joined;
    for (const LaidWord& w : line.words) {
        if (!joined.empty()) joined += ' ';
        joined.append(w.text);
    }
    return joined;
}

}  // namespace

FontSet::FontSet() : impl_(std::make_unique<Impl>()) {}
FontSet::~FontSet() = default;

Status FontSet::load(const files::FileSystem& fs, std::string_view language_ext, const TextureLookup& textures,
                     Diagnostics* diag) {
    std::string path = font_path(fs, language_ext, diag);
    auto doc = assets::load_b2d(fs, path, diag);
    if (!doc) return Error{"Schrift " + path + ": " + doc.error()};

    auto next = std::make_unique<Impl>();
    GlyphTextures glyph_textures{*doc, textures, {}};
    for (int i = 0; i < kFontCount; ++i) {
        auto font = assets::build_font(*doc, assets::kFontFrames[static_cast<size_t>(i)]);
        if (!font) return Error{font.error()};
        next->fonts[static_cast<size_t>(i)] = font.take();
        const assets::Font& f = next->fonts[static_cast<size_t>(i)];
        for (int c = 0; c < 256; ++c) {
            next->textures[static_cast<size_t>(i)][static_cast<size_t>(c)] =
                glyph_textures.of(f.glyphs[static_cast<size_t>(c)]);
        }
        next->set[static_cast<size_t>(i)] = true;
    }
    next->file = std::move(path);
    next->observer = std::move(impl_->observer);  // der Beobachter überlebt das Neuladen
    impl_ = std::move(next);
    return Ok{};
}

void FontSet::set_font(FontId id, const assets::Font& font, TextureId texture) {
    const int i = font_index(id);
    if (i < 0) return;
    impl_->fonts[static_cast<size_t>(i)] = font;
    for (size_t c = 0; c < 256; ++c)
        impl_->textures[static_cast<size_t>(i)][c] = font.glyphs[c].present ? texture : kNoTexture;
    impl_->set[static_cast<size_t>(i)] = true;
}

bool FontSet::loaded() const {
    for (const bool s : impl_->set)
        if (!s) return false;
    return true;
}

const std::string& FontSet::file() const {
    return impl_->file;
}

const assets::Font& FontSet::font(FontId id) const {
    const int i = font_index(id);
    // ABWEICHUNG: font_get_402d70 bricht bei Index >= 4 mit bt_fatal ab; hier eine leere Schrift.
    return i < 0 ? empty_font() : impl_->fonts[static_cast<size_t>(i)];
}

void FontSet::set_observer(TextObserver observer) {
    impl_->observer = std::move(observer);
}

TextureId FontSet::glyph_texture(FontId id, uint8_t c) const {
    const int i = font_index(id);
    return i < 0 ? kNoTexture : impl_->textures[static_cast<size_t>(i)][c];
}

int FontSet::width(FontId font_id, std::string_view text) const {
    return font(font_id).text_width(text);
}

int FontSet::line_height(FontId font_id) const {
    return font(font_id).max_h;
}

std::vector<std::string_view> FontSet::wrap(FontId font_id, std::string_view text, float max_width) const {
    std::vector<std::string_view> out;
    for (const LaidLine& l : layout(font(font_id), text, max_width, 0)) out.push_back(l.text);
    return out;
}

float FontSet::draw(Canvas& canvas, std::string_view text, float x, float y, const TextStyle& style) const {
    const int f = font_index(style.font);
    if (f < 0) return 0;
    const std::string_view s = until_nul(text);
    const float w = static_cast<float>(width(style.font, s)) * style.scale;
    float x0 = x;
    if (style.align == TextAlign::Center)
        x0 = x - w * 0.5f;  // 0x5386e0
    else if (style.align == TextAlign::Right)
        x0 = x - w;  // 0x538730
    std::vector<RectF> covered;
    impl_->glyphs(canvas, GlyphRun{f, s, x0, y, style.scale, style.colour}, style.shadow ? &covered : nullptr);
    if (style.shadow) {
        impl_->shadow(canvas, GlyphRun{f, s, x0 - kShadowDx, y + kShadowDy, style.scale, style.shadow_colour}, covered);
    }
    if (impl_->observer && !s.empty()) {
        DrawnText d;
        d.text = s;
        d.x = x0;
        d.y = y;
        d.width = w;
        d.height = static_cast<float>(font(style.font).max_h) * style.scale;
        d.font = style.font;
        d.align = style.align;
        d.colour = style.colour;
        d.scale = style.scale;
        impl_->observer(d);
    }
    return w;
}

float FontSet::draw_block(Canvas& canvas, std::string_view text, const RectF& box, const TextStyle& style) const {
    const int f = font_index(style.font);
    if (f < 0) return 0;
    const assets::Font& fnt = font(style.font);
    const float scale = style.scale;
    const float max_w = scale > 0 ? box.width() / scale : box.width();
    const std::vector<LaidLine> lines = layout(fnt, text, max_w, style.colour);
    const float lh = static_cast<float>(fnt.max_h) * scale;
    const float step = lh + style.line_spacing;
    const BlockMetrics metrics{scale, max_w, static_cast<float>(fnt.advance(' ')) * scale};

    float acc = 0;
    // Schatten erst nach allen Zeilen, damit auch die Vierecke der Zeile darunter ihn verdecken (wie die Tiefe).
    std::vector<RectF> covered;
    struct ShadowWord {
        std::string_view text;
        float x, y;
    };
    std::vector<ShadowWord> shadow_words;
    for (const LaidLine& line : lines) {
        // ORIGINAL: nur solange bisherige Höhe + Zeilenhöhe echt kleiner als die Höhe der Fläche (0x538c40).
        if (!(acc + lh < box.height())) break;
        const float y = box.y0 + acc;
        const LinePlacement at = place_line(line, metrics, box, style.align);
        const float gap = at.gap;
        const float line_x = at.x;
        float x = at.x;
        for (const LaidWord& w : line.words) {
            impl_->glyphs(canvas, GlyphRun{f, w.text, x, y, scale, w.colour}, style.shadow ? &covered : nullptr);
            if (style.shadow) shadow_words.push_back({w.text, x, y});
            x += static_cast<float>(w.width) * scale + gap;
        }
        if (impl_->observer && !line.words.empty()) {
            const std::string joined = joined_words(line);
            DrawnText d = block_report(line, style, scale);
            d.text = joined;
            d.x = line_x;
            d.y = y;
            d.width = x - gap - line_x;
            d.height = lh;
            impl_->observer(d);
        }
        acc += step;
    }
    for (const ShadowWord& w : shadow_words)
        impl_->shadow(canvas, GlyphRun{f, w.text, w.x - kShadowDx, w.y + kShadowDy, scale, style.shadow_colour},
                      covered);
    if (lines.empty()) return 0;
    return static_cast<float>(lines.size()) * lh + static_cast<float>(lines.size() - 1) * style.line_spacing;
}

}  // namespace restta::ui
