#include "core/files.h"

#include "platform/platform.h"

#include <algorithm>
#include <climits>

namespace restta::files {
namespace pf = restta::platform;

namespace {

char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

std::vector<std::string> split(const std::string& norm) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= norm.size() && !norm.empty()) {
        const size_t slash = norm.find('/', start);
        parts.push_back(norm.substr(start, slash == std::string::npos ? std::string::npos : slash - start));
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return parts;
}

std::string with_sep(std::string dir) {
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') dir += pf::kPathSep;
    return dir;
}

}  // namespace

bool iequals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (lower(a[i]) != lower(b[i])) return false;
    }
    return true;
}

std::string normalize(std::string_view path) {
    std::vector<std::string> parts;
    std::string cur;
    auto flush = [&] {
        if (cur.empty() || cur == ".") {
        } else if (cur == "..") {
            if (!parts.empty()) parts.pop_back();
        } else {
            parts.push_back(cur);
        }
        cur.clear();
    };
    for (char c : path) {
        if (c == '/' || c == '\\')
            flush();
        else
            cur += c;
    }
    flush();
    std::string out;
    for (const auto& p : parts) {
        if (!out.empty()) out += '/';
        out += p;
    }
    return out;
}

std::string overlay_key(std::string_view path) {
    std::string key = normalize(path);
    for (char& c : key) c = lower(c);
    return key;
}

// ---------------------------------------------------------------- Stream

Stream::Stream(const std::string& native_path) {
    file_ = std::fopen(native_path.c_str(), "rb");
    if (!file_) return;
    if (std::fseek(file_, 0, SEEK_END) == 0) size_ = std::ftell(file_);
    std::fseek(file_, 0, SEEK_SET);
}

Stream::~Stream() {
    close();
}

Stream::Stream(Stream&& other) noexcept : file_(other.file_), size_(other.size_) {
    other.file_ = nullptr;
    other.size_ = 0;
}

Stream& Stream::operator=(Stream&& other) noexcept {
    if (this != &other) {
        close();
        file_ = other.file_;
        size_ = other.size_;
        other.file_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

void Stream::close() {
    if (file_) std::fclose(file_);
    file_ = nullptr;
    size_ = 0;
}

size_t Stream::read(void* dst, size_t n) {
    return file_ && n ? std::fread(dst, 1, n, file_) : 0;
}

bool Stream::read_exact(void* dst, size_t n) {
    return read(dst, n) == n;
}

// Dateien des Spiels sind klein (unter 2 GB): long reicht für fseek/ftell auf allen Zielen.
bool Stream::seek(int64_t offset) {
    if (!file_ || offset < 0 || offset > size_ || offset > LONG_MAX) return false;
    return std::fseek(file_, static_cast<long>(offset), SEEK_SET) == 0;
}

bool Stream::skip(int64_t offset) {
    return seek(tell() + offset);
}

int64_t Stream::tell() const {
    return file_ ? std::ftell(file_) : 0;
}

// ---------------------------------------------------------------- FileSystem

void FileSystem::add_root(std::string dir) {
    roots_.push_back(with_sep(std::move(dir)));
}

const std::vector<std::pair<std::string, bool>>& FileSystem::entries(const std::string& native_dir) const {
    auto it = cache_.find(native_dir);
    if (it != cache_.end()) return it->second;
    std::vector<pf::DirEntry> raw;
    pf::list_dir(native_dir.empty() ? std::string(".") : native_dir, raw);
    std::vector<std::pair<std::string, bool>> list;
    list.reserve(raw.size());
    for (auto& e : raw) list.emplace_back(std::move(e.name), e.is_dir);
    std::sort(list.begin(),
              list.end());  // feste Reihenfolge, falls zwei Namen sich nur in der Schreibung unterscheiden
    return cache_.emplace(native_dir, std::move(list)).first->second;
}

std::optional<std::string> FileSystem::resolve_in(const std::string& root, const std::string& norm) const {
    if (norm.empty()) {
        if (pf::path_kind(root.empty() ? std::string(".") : root) == pf::PathKind::Dir) return root;
        return std::nullopt;
    }
    std::string direct = root + norm;
    if constexpr (pf::kPathSep != '/') std::replace(direct.begin(), direct.end(), '/', pf::kPathSep);
    if (pf::path_kind(direct) != pf::PathKind::None) return direct;  // Windows: immer hier fertig

    // Teil für Teil: erst genau, sonst ohne Groß-/Kleinschreibung im Ordnerinhalt.
    std::string cur = root;
    const auto parts = split(norm);
    for (size_t i = 0; i < parts.size(); ++i) {
        const bool last = i + 1 == parts.size();
        std::string next = cur + parts[i];
        if (pf::path_kind(next) == pf::PathKind::None) {
            const auto& list = entries(cur);
            auto hit = std::find_if(list.begin(), list.end(),
                                    [&](const auto& e) { return iequals(e.first, parts[i]) && (last || e.second); });
            if (hit == list.end()) return std::nullopt;
            next = cur + hit->first;
        }
        cur = last ? next : next + pf::kPathSep;
    }
    return cur;
}

std::optional<std::string> FileSystem::find(std::string_view path) const {
    const std::string norm = normalize(path);
    if (!overlay_.empty()) {
        const auto hit = overlay_.find(overlay_key(norm));
        if (hit != overlay_.end()) return hit->second;
    }
    for (const auto& root : roots_) {
        if (auto p = resolve_in(root, norm)) return p;
    }
    return std::nullopt;
}

bool FileSystem::is_dir(std::string_view path) const {
    const auto p = find(path);
    return p && pf::path_kind(*p) == pf::PathKind::Dir;
}

void FileSystem::set_content(std::string_view path, std::string data) {
    content_[overlay_key(path)] = std::move(data);
}

std::optional<std::vector<uint8_t>> FileSystem::read_all(std::string_view path) const {
    if (!content_.empty()) {
        const auto hit = content_.find(overlay_key(path));
        if (hit != content_.end()) return std::vector<uint8_t>(hit->second.begin(), hit->second.end());
    }
    const auto p = find(path);
    if (!p) return std::nullopt;
    Stream s(*p);
    if (!s.is_open()) return std::nullopt;
    std::vector<uint8_t> data(static_cast<size_t>(s.size()));
    if (!s.read_exact(data.data(), data.size())) return std::nullopt;
    return data;
}

std::optional<std::string> FileSystem::read_text(std::string_view path) const {
    auto data = read_all(path);
    if (!data) return std::nullopt;
    return std::string(data->begin(), data->end());
}

Stream FileSystem::open(std::string_view path) const {
    const auto p = find(path);
    return p ? Stream(*p) : Stream();
}

std::vector<std::string> FileSystem::list(std::string_view dir) const {
    std::vector<std::string> names;
    const std::string norm = normalize(dir);
    for (const auto& root : roots_) {
        const auto p = resolve_in(root, norm);
        if (!p || pf::path_kind(*p) != pf::PathKind::Dir) continue;
        for (const auto& e : entries(with_sep(*p))) {
            const bool dup =
                std::any_of(names.begin(), names.end(), [&](const auto& n) { return iequals(n, e.first); });
            if (!dup) names.push_back(e.first);
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

bool FileSystem::write_all(std::string_view path, std::span<const uint8_t> data) {
    if (roots_.empty()) return false;
    const auto parts = split(normalize(path));
    if (parts.empty()) return false;
    std::string cur = roots_.front();
    for (size_t i = 0; i < parts.size(); ++i) {
        const bool last = i + 1 == parts.size();
        std::string next = cur + parts[i];
        if (pf::path_kind(next) == pf::PathKind::None) {
            const auto& list = entries(cur);
            auto hit = std::find_if(list.begin(), list.end(),
                                    [&](const auto& e) { return iequals(e.first, parts[i]) && e.second != last; });
            if (hit != list.end()) {
                next = cur + hit->first;
            } else {
                cache_.erase(cur);  // neuer Eintrag in cur
                if (!last && !pf::make_dir(next)) return false;
            }
        }
        if (last) {
            std::FILE* f = std::fopen(next.c_str(), "wb");
            if (!f) return false;
            const bool ok = data.empty() || std::fwrite(data.data(), 1, data.size(), f) == data.size();
            return std::fclose(f) == 0 && ok;
        }
        cur = next + pf::kPathSep;
    }
    return false;
}

bool FileSystem::write_text(std::string_view path, std::string_view text) {
    return write_all(path, {reinterpret_cast<const uint8_t*>(text.data()), text.size()});
}

}  // namespace restta::files
