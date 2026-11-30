// Zwischenspeicher für ganze Textdateien (Schnittstelle und Belege in data/text_cache.h).
#include "data/text_cache.h"

#include <utility>

namespace restta::data {

std::string TextCache::key(std::string_view game_path, std::string_view base_dir) {
    std::string joined;
    if (!base_dir.empty()) {
        joined.assign(base_dir);
        joined += '/';
    }
    joined += game_path;
    std::string k = files::normalize(joined);
    for (char& c : k)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');  // nur ASCII, Spieldateinamen sind ASCII
    return k;
}

const std::string* TextCache::get(std::string_view game_path, std::string_view base_dir) {
    std::string k = key(game_path, base_dir);
    if (k.empty()) return nullptr;
    if (auto it = entries_.find(k); it != entries_.end()) return &it->second;
    // Wie 0x487470: fehlt die Datei, bleibt nichts zurück (kein Merken des Fehlschlags).
    auto text = fs_->read_text(k);
    if (!text) return nullptr;
    return &entries_.emplace(std::move(k), std::move(*text)).first->second;
}

}  // namespace restta::data
