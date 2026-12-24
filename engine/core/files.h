// Dateischicht: Spielpfade relativ zu einer oder mehreren Wurzeln (Spielordner, später CD-Ersatz), Suche ohne
// Groß-/Kleinschreibung, ganze Dateien lesen und schreiben, Datenströme.
//
// Belege: Das Original öffnet jede Datei direkt per fopen mit Pfaden relativ zum Arbeitsverzeichnis, z.B.
// "units/st_promote.txt" (promote_table_load 0x4aff40) und "Locale/LocaleData.<ext>" (locale_load 0x4017e0), siehe
// docs/formate.md. Auf der Platte heißen die Dateien aber "locale/localedata.eng" (Installation D:/Games/stta/restta):
// unter Windows egal, unter Linux und macOS braucht es die Suche ohne Groß-/Kleinschreibung.
//
// Nicht threadsicher (Zwischenspeicher der Ordnerinhalte); Zugriffe aus einem Thread oder von außen sperren.
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::files {

// Spielpfad vereinheitlichen: '\' wird '/', doppelte '/' und "./" fallen weg, ".." nimmt den vorigen Teil weg
// (nie über die Wurzel hinaus), kein '/' am Anfang oder Ende. Laufwerksbuchstaben bleiben unangetastet.
std::string normalize(std::string_view path);

// Gleichheit ohne Groß-/Kleinschreibung, nur ASCII (Spieldateinamen sind ASCII).
bool iequals(std::string_view a, std::string_view b);

// Schlüssel der Überlagerung: normalize, dann ASCII klein.
std::string overlay_key(std::string_view path);

// Offene Datei der CRT, schließt mit fclose. Anlegen: FilePtr(std::fopen(...), &std::fclose).
// Ein eigener Zeigertyp statt decltype(&std::fclose): GCC verwirft dessen Attribute und bricht mit -Werror ab.
using FileCloser = int (*)(std::FILE*);
using FilePtr = std::unique_ptr<std::FILE, FileCloser>;

// Lesender Datenstrom auf einer nativen Datei (RAII). Für große Dateien (Ton, Video) statt read_all.
class Stream {
public:
    Stream() = default;
    explicit Stream(const std::string& native_path);
    ~Stream();
    Stream(Stream&& other) noexcept;
    Stream& operator=(Stream&& other) noexcept;
    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;

    bool is_open() const { return file_ != nullptr; }
    // Liest bis zu n Byte, gibt die Zahl der gelesenen zurück (weniger am Dateiende).
    size_t read(void* dst, size_t n);
    // Liest genau n Byte; false, wenn es weniger waren.
    bool read_exact(void* dst, size_t n);
    bool seek(int64_t offset);  // ab Dateianfang
    bool skip(int64_t offset);  // ab aktueller Stelle
    int64_t tell() const;
    int64_t size() const { return size_; }
    bool eof() const { return tell() >= size_; }
    void close();

private:
    FilePtr file_{nullptr, &std::fclose};
    int64_t size_ = 0;
};

class FileSystem {
public:
    FileSystem() = default;
    explicit FileSystem(std::string root) { add_root(std::move(root)); }

    // Wurzeln in Suchreihenfolge; die erste ist zugleich das Ziel beim Schreiben. Nativer Pfad, '/' oder '\' am Ende
    // optional.
    void add_root(std::string dir);
    const std::vector<std::string>& roots() const { return roots_; }

    // Nativer Pfad einer vorhandenen Datei oder eines Ordners (erste Wurzel, die passt), sonst leer. Unter Linux und
    // macOS in der Schreibung auf der Platte; unter Windows in der Schreibung der Anfrage (das System findet sie
    // direkt).
    std::optional<std::string> find(std::string_view path) const;
    bool exists(std::string_view path) const { return find(path).has_value(); }
    bool is_dir(std::string_view path) const;

    std::optional<std::vector<uint8_t>> read_all(std::string_view path) const;
    std::optional<std::string> read_text(
        std::string_view path) const;  // Bytes unverändert (Latin-1), kein Umbau von \r\n
    Stream open(std::string_view path) const;

    // Namen (wie auf der Platte) eines Ordners über alle Wurzeln, ohne doppelte (ohne Groß-/Kleinschreibung), sortiert.
    std::vector<std::string> list(std::string_view dir) const;

    // Schreibt in die erste Wurzel. Vorhandene Ordner und Dateien werden ohne Groß-/Kleinschreibung gefunden, fehlende
    // Ordner angelegt; neue Namen so geschrieben wie übergeben.
    bool write_all(std::string_view path, std::span<const uint8_t> data);
    bool write_text(std::string_view path, std::string_view text);

    // Überlagerung der Mods (mods/mod_set.h), gelesen vor allen Wurzeln; write_all und list sehen sie nicht.
    // Schlüssel: overlay_key(Spielpfad). files: native Datei je Pfad. set_content: Inhalt im Speicher (gepatchte
    // Tabelle), nur für read_all und read_text.
    void set_overlay(std::map<std::string, std::string> files) { overlay_ = std::move(files); }
    void set_content(std::string_view path, std::string data);

    // Zwischenspeicher der Ordnerinhalte leeren (nach Änderungen von außen).
    void clear_cache() const { cache_.clear(); }

private:
    std::optional<std::string> resolve_in(const std::string& root, const std::string& norm) const;
    const std::vector<std::pair<std::string, bool>>& entries(const std::string& native_dir) const;

    std::vector<std::string> roots_;
    std::map<std::string, std::string> overlay_;
    std::map<std::string, std::string> content_;
    mutable std::map<std::string, std::vector<std::pair<std::string, bool>>> cache_;
};

}  // namespace restta::files
