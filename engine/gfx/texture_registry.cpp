// Texturregister (Schnittstelle und Belege in gfx/texture_registry.h).
#include "gfx/texture_registry.h"

#include "core/files.h"
#include "core/log.h"

#include <utility>

namespace restta::gfx {

namespace {

char lower_ascii(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

// Zerlegung wie _splitpath, soweit sie hier zählt: Ordner (mit Laufwerk, bis einschließlich des letzten '/' oder
// '\'), Name, Endung (ab dem letzten '.' im letzten Pfadteil, mit Punkt).
struct PathParts {
    std::string_view dir;
    std::string_view fname;
    std::string_view ext;
};

PathParts split_path(std::string_view path) {
    PathParts p;
    const size_t sep = path.find_last_of("/\\:");
    const size_t start = sep == std::string_view::npos ? 0 : sep + 1;
    p.dir = path.substr(0, start);
    const std::string_view file = path.substr(start);
    const size_t dot = file.rfind('.');
    if (dot == std::string_view::npos) {
        p.fname = file;
    } else {
        p.fname = file.substr(0, dot);
        p.ext = file.substr(dot);
    }
    return p;
}

// Kopf lesen, ohne das ganze Bild zu laden: erst ein Anfangsstück, nur wenn der Kopf darin nicht endet (sehr langer
// Kommentar) die ganze Datei. Der Kopf mit Kommentar des Photoshop-Plugins ist rund 85 Byte lang.
Result<assets::PpmHeader> read_header(const files::FileSystem& fs, const std::string& path) {
    constexpr size_t kPrefix = 1024;
    files::Stream s = fs.open(path);
    if (!s.is_open()) return Error{"nicht lesbar"};
    std::vector<uint8_t> buf(kPrefix);
    buf.resize(s.read(buf.data(), buf.size()));
    auto h = assets::read_ppm_header(buf);
    if (h || static_cast<int64_t>(buf.size()) >= s.size()) return h;
    s.close();
    const auto all = fs.read_all(path);
    if (!all) return Error{"nicht lesbar"};
    return assets::read_ppm_header(*all);
}

}  // namespace

std::string low_res_name(std::string_view name) {
    const PathParts p = split_path(name);
    std::string out;
    out.reserve(name.size() + 2);
    out.append(p.dir).append(p.fname).append("_l").append(p.ext);  // "_l" ist der String 0x100286c0
    return out;
}

std::string texture_key(std::string_view name) {
    // tex_paths_find_10011b70: _fullpath relativ zum Arbeitsverzeichnis (Spielordner), klein (0x10022ad0), '/' zu
    // '\', Ordner per strcmpi und Dateiname per strnicmp verglichen. Hier gleichwertig: normalisierter Spielpfad,
    // klein. ABWEICHUNG: Das Original vergleicht und speichert Dateinamen nur bis 0x28 Zeichen (strncpy/strnicmp),
    // längere Namen mit gleichem Anfang fielen zusammen; hier zählt der ganze Name. Der längste Dateiname der
    // Installation hat 30 Zeichen, die Grenze wirkt also nie. Ein ".." über den Spielordner hinaus bleibt
    // (files::normalize) an der Wurzel, das Original verließe den Ordner.
    std::string key = files::normalize(name);
    for (char& c : key) c = lower_ascii(c);
    return key;
}

TextureRegistry::TextureRegistry(const files::FileSystem& fs, TextureBackend* backend, TextureSettings settings)
    : fs_(fs), backend_(backend), settings_(settings) {}

TextureRegistry::Names TextureRegistry::apply_rules(std::string_view name) const {
    Names n;
    n.full_name = std::string(name);
    // Schritt 2 (texture_get_id_10011450): "alle" (owner+0x1b8) oder "Effekte" (owner+0x1bc) und der übergebene Name
    // enthält "effects" (strstr mit Groß-/Kleinschreibung, String 0x100286c4).
    const bool low =
        settings_.low_res_all || (settings_.low_res_effects && name.find("effects") != std::string_view::npos);
    n.name = low ? low_res_name(name) : n.full_name;

    // Schritt 3: nur bei nicht leerer Ersatzzeichenkette (0x100bb96c). Der Dateiname ohne Endung wird klein
    // geschrieben (0x10022ad0) und darin die Vergleichszeichenkette (0x100bb868) unverändert gesucht (strstr, eine
    // leere trifft also den Anfang); an der Fundstelle wird die Ersatzzeichenkette ohne Nullbyte eingesetzt und der
    // Pfad mit dem kleinen Namen neu gebaut. Ohne Treffer bleibt der Pfad wie er ist.
    const auto replace = [this](std::string& path) {
        if (replace_.empty()) return;
        const PathParts p = split_path(path);
        std::string fname(p.fname);
        for (char& c : fname) c = lower_ascii(c);
        const size_t hit = fname.find(compare_);
        if (hit == std::string::npos) return;
        for (size_t i = 0; i < replace_.size(); ++i) {
            // ABWEICHUNG: Das Original schreibt über das Nullbyte hinaus, der Name endete dann im Zufall des Stapels;
            // hier wird der Name verlängert.
            if (hit + i < fname.size())
                fname[hit + i] = replace_[i];
            else
                fname.push_back(replace_[i]);
        }
        path = std::string(p.dir) + fname + std::string(p.ext);
    };
    replace(n.name);
    replace(n.full_name);
    return n;
}

std::string TextureRegistry::resolve_name(std::string_view name) const {
    return apply_rules(name).name;
}

TextureId TextureRegistry::lookup(const std::string& name) const {
    const auto it = keys_.find(texture_key(name));
    return it == keys_.end() ? kNoTexture : it->second;
}

TextureId TextureRegistry::find(std::string_view name) const {
    if (name.empty()) return kNoTexture;
    return lookup(apply_rules(name).name);
}

TextureId TextureRegistry::get_id(std::string_view name) {
    // ABWEICHUNG: Ein leerer Name ergäbe im Original über _fullpath einen Eintrag für den Spielordner selbst; hier
    // keine Kennung.
    if (name.empty()) return kNoTexture;
    const Names n = apply_rules(name);
    TextureId id = lookup(n.name);
    if (id == kNoTexture) {
        // Anlegen (tex_paths_find_10011b70 mit create, texture_slot_register_10011060): nächste Kennung, Zustand 3,
        // Alpha-Flag, wenn der Kopf "P7" ist. Fehlt die Datei, gibt es trotzdem eine Kennung.
        TextureInfo e;
        e.name = n.name;
        if (fs_.exists(n.name)) {
            e.source = n.name;
        } else if (settings_.fallback_to_full && n.full_name != n.name && fs_.exists(n.full_name)) {
            // ABWEICHUNG: Fallback auf die volle Datei (TextureSettings::fallback_to_full); das Alpha-Flag kommt dann
            // aus deren Kopf statt (wie im Original) fehlen.
            e.source = n.full_name;
        }
        if (!e.source.empty()) {
            e.file_found = true;
            if (const auto h = read_header(fs_, e.source); h) {
                e.alpha = h->alpha;
                e.width = h->width;
                e.height = h->height;
            }
        }
        entries_.push_back(std::move(e));
        id = static_cast<TextureId>(entries_.size());
        keys_.emplace(texture_key(n.name), id);
    }
    // Schritt 5: mit Vorladen (0x100284a8 == 1) sofort laden, bei jedem Aufruf (bei geladenen ohne Wirkung).
    if (settings_.preload) ensure_loaded(id);
    return id;
}

const TextureInfo* TextureRegistry::info(TextureId id) const {
    return valid(id) ? &entries_[id - 1] : nullptr;
}

bool TextureRegistry::is_alpha(TextureId id) const {
    return valid(id) && entries_[id - 1].alpha;
}

TextureState TextureRegistry::state(TextureId id) const {
    return valid(id) ? entries_[id - 1].state : TextureState::Failed;
}

const std::string& TextureRegistry::resolved_path(TextureId id) const {
    static const std::string empty_path;
    return valid(id) ? entries_[id - 1].name : empty_path;
}

BackendHandle TextureRegistry::backend_handle(TextureId id) const {
    return valid(id) && entries_[id - 1].state == TextureState::Ready ? entries_[id - 1].handle : 0;
}

bool TextureRegistry::has_mipmaps(TextureId id) const {
    return valid(id) && entries_[id - 1].state == TextureState::Ready && entries_[id - 1].mip_levels > 0;
}

bool TextureRegistry::load(TextureInfo& e) {
    // texture_slot_load_10010f40: Zustand 3 bis 0 in einem Zug. Hier ohne Cache und Oberfläche: Datei lesen,
    // dekodieren, Mip-Kette (AutoMipMap, Stufenzahl wie texture_surface_from_memory_100105c0), hochladen.
    // ABWEICHUNG: Ein Fehlschlag lässt das Original in Zustand 3, es versucht es beim nächsten Zeichnen wieder
    // (fopen je Texturwechsel); hier Failed mit einer Logzeile, neuer Versuch erst nach unload/force_load/purge.
    if (e.source.empty()) {
        log::warn("Textur fehlt: %s", e.name.c_str());
        e.state = TextureState::Failed;
        return false;
    }
    const auto data = fs_.read_all(e.source);
    if (!data) {
        log::warn("Textur nicht lesbar: %s", e.source.c_str());
        e.state = TextureState::Failed;
        return false;
    }
    auto img = assets::decode_ppm(*data);
    if (!img) {
        log::warn("Textur %s: %s", e.source.c_str(), img.error().c_str());
        e.state = TextureState::Failed;
        return false;
    }
    std::vector<assets::Image> mips;
    if (settings_.mipmaps) mips = assets::build_mips(*img, assets::original_mip_count(img->width));
    const BackendHandle h = backend_->create(*img, mips);
    if (!h) {
        log::warn("Textur %s: Backend lehnt ab", e.source.c_str());
        e.state = TextureState::Failed;
        return false;
    }
    e.handle = h;
    e.width = img->width;
    e.height = img->height;
    e.alpha = img->format == assets::PixelFormat::Rgba8;
    e.mip_levels = static_cast<int>(mips.size());
    e.state = TextureState::Ready;
    return true;
}

bool TextureRegistry::ensure_loaded(TextureId id) {
    if (!valid(id)) return false;
    TextureInfo& e = entries_[id - 1];
    if (e.state == TextureState::Ready) return true;
    if (e.state == TextureState::Failed || !backend_) return false;
    return load(e);
}

bool TextureRegistry::force_load(TextureId id) {
    // ABWEICHUNG: force_texture_l2_10003080 prüft nur id != 0 und greift sonst ungeprüft in die Tabelle; hier wird
    // jede ungültige Kennung abgewiesen. Was 0x10010c00 dort mit leeren Pixeln genau anlegt, ist offen; hier wird
    // wie beim ersten Zeichnen geladen.
    if (!valid(id) || !backend_) return false;
    TextureInfo& e = entries_[id - 1];
    if (e.state == TextureState::Ready) return false;
    return load(e);
}

bool TextureRegistry::set_low_res_all(bool on) {
    return std::exchange(settings_.low_res_all, on);
}
bool TextureRegistry::set_low_res_effects(bool on) {
    return std::exchange(settings_.low_res_effects, on);
}
bool TextureRegistry::set_preload(bool on) {
    return std::exchange(settings_.preload, on);
}
bool TextureRegistry::set_mipmaps(bool on) {
    return std::exchange(settings_.mipmaps, on);
}
bool TextureRegistry::set_fallback_to_full(bool on) {
    return std::exchange(settings_.fallback_to_full, on);
}

void TextureRegistry::unload(TextureId id) {
    if (!valid(id)) return;
    TextureInfo& e = entries_[id - 1];
    if (e.state == TextureState::Ready && backend_) backend_->destroy(e.handle);
    e.handle = 0;
    e.mip_levels = 0;
    // Streaming-Texturen haben keine Datei: nach dem Freigeben nicht wieder ladbar.
    e.state = e.streaming ? TextureState::Failed : TextureState::Registered;
}

TextureId TextureRegistry::create_streaming(std::string_view name, int width, int height) {
    if (!backend_ || name.empty() || width <= 0 || height <= 0) return kNoTexture;
    const std::string key = texture_key(name);
    if (keys_.contains(key)) return kNoTexture;
    const StreamingTexture s = backend_->create_streaming(width, height);
    if (!s.handle) {
        log::warn("Streaming-Textur %.*s (%dx%d): Backend lehnt ab", static_cast<int>(name.size()), name.data(), width,
                  height);
        return kNoTexture;
    }
    TextureInfo e;
    e.name = std::string(name);
    e.state = TextureState::Ready;
    e.alpha = false;
    e.width = width;
    e.height = height;
    e.handle = s.handle;
    e.streaming = true;
    e.u_max = s.u_max;
    e.v_max = s.v_max;
    entries_.push_back(std::move(e));
    const TextureId id = static_cast<TextureId>(entries_.size());
    keys_.emplace(key, id);
    return id;
}

bool TextureRegistry::update_streaming(TextureId id, std::span<const uint8_t> rgba) {
    if (!valid(id) || !backend_) return false;
    const TextureInfo& e = entries_[id - 1];
    if (!e.streaming || e.state != TextureState::Ready) return false;
    if (rgba.size() != static_cast<size_t>(e.width) * static_cast<size_t>(e.height) * 4u) return false;
    return backend_->update_rgba(e.handle, rgba);
}

void TextureRegistry::unload_all() {
    for (TextureId id = 1; id <= entries_.size(); ++id) unload(id);
}

void TextureRegistry::purge() {
    // purge_textures_100032d0: texture_table_free_10011390, dann texture_table_create_10011240 (Zähler wieder 1).
    unload_all();
    entries_.clear();
    keys_.clear();
}

int TextureRegistry::preload_registered(std::string_view dir) {
    std::string prefix = texture_key(dir);
    if (!prefix.empty()) prefix.push_back('/');
    int ready = 0;
    for (TextureId id = 1; id <= entries_.size(); ++id) {
        const std::string key = texture_key(entries_[id - 1].name);
        if (key.compare(0, prefix.size(), prefix) != 0) continue;
        if (ensure_loaded(id)) ++ready;
    }
    return ready;
}

DetailFlags detail_flags(int option_detail) {
    // fn_4edb00 (Nvidia-Stand, naked asm in src/re/game/text_w24_9.cpp): Fall 0 übergibt 1, 1, 1; Fall 1 0, 1, 1;
    // Fall 2 0, 0, 0 an +0x98, global_5b86bc_exchange und global_5bca60_exchange.
    DetailFlags f;
    switch (option_detail) {
        case 0:
            f = {true, true, true, true};
            break;
        case 1:
            f = {true, false, true, true};
            break;
        case 2:
            f = {true, false, false, false};
            break;
        default:
            break;  // ORIGINAL: nichts setzen
    }
    return f;
}

}  // namespace restta::gfx
