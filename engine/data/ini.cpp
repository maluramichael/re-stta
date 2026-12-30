// INI mit der Semantik von GetPrivateProfileStringA/IntA (Schnittstelle in data/ini.h).
//
// Regeln gemessen am 30.11.2026 unter Windows 11 (Differenztest engine/tests/data/test_ini.cpp), wo sie vom
// Kommentar in ini.h abweichen, steht das hier:
// - Zeilenende ist jedes '\r' und jedes '\n'. Ein Nullbyte, 0x1a oder ein BOM sind gewöhnliche Bytes.
// - Leerraum am Rand von Zeile, Schlüssel, Wert und Abschnittsname: jedes Byte <= 0x20 (auch 0x00, 0x01, 0x1a),
//   nicht 0x7f, 0x85, 0xa0, 0xff.
// - Zeile mit '[' am Anfang: Abschnitt, Name bis zum ersten ']' oder bis zum Zeilenende, Rest der Zeile zählt nicht.
// - Zeile mit ';' am Anfang: Kommentar ('#' nicht). Zeile ohne '=': zählt nicht. Zeilen vor dem ersten Abschnitt
//   zählen nicht.
// - Anführungszeichen: '"' oder '\'' am Anfang und dasselbe am Ende (mindestens 2 Zeichen) fallen weg, sonst nichts.
// - Doppelter Abschnitt: nur der erste wird durchsucht (seine Schlüssel), aufgezählt werden alle.
// - Abfrage: Abschnitts- und Schlüsselname nur um Leerzeichen gekürzt (' ', nicht '\t'), Vergleich ohne
//   Groß-/Kleinschreibung nur für ASCII.
// ABWEICHUNG: Windows liefert von Werten über 65535 Zeichen nur die Länge mod 65536; hier bleibt der Wert ganz.
// ABWEICHUNG: Ein leerer Abschnitts- oder Schlüsselname bringt GetPrivateProfileStringA zum Absturz; hier wird er wie
// jeder andere Name gesucht.
#include "data/ini.h"

#include <algorithm>
#include <numeric>
#include <string>
#include <utility>

namespace restta::data {

namespace {

bool ini_space(char c) {
    return static_cast<unsigned char>(c) <= 0x20;
}

std::string_view trim_ini(std::string_view s) {
    size_t b = 0;
    size_t e = s.size();
    while (b < e && ini_space(s[b])) ++b;
    while (e > b && ini_space(s[e - 1])) --e;
    return s.substr(b, e - b);
}

// Namen einer Abfrage: nur Leerzeichen fallen weg.
std::string_view trim_query(std::string_view s) {
    size_t b = 0;
    size_t e = s.size();
    while (b < e && s[b] == ' ') ++b;
    while (e > b && s[e - 1] == ' ') --e;
    return s.substr(b, e - b);
}

char ascii_lower(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

bool name_equal(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (ascii_lower(a[i]) != ascii_lower(b[i])) return false;
    }
    return true;
}

bool name_less(std::string_view a, std::string_view b) {
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                        [](char x, char y) { return ascii_lower(x) < ascii_lower(y); });
}

// Positions of items sorted by name, equal names in file order. Without it a lookup walks all of a file from outside
// and reading it key by key takes quadratic time.
template <typename T>
std::vector<uint32_t> index_by_name(const std::vector<T>& items, std::string_view T::* name) {
    std::vector<uint32_t> index(items.size());
    std::iota(index.begin(), index.end(), 0u);
    std::stable_sort(index.begin(), index.end(),
                     [&](uint32_t a, uint32_t b) { return name_less(items[a].*name, items[b].*name); });
    return index;
}

// The first match in file order; later items of the same name stay invisible.
template <typename T>
const T* find_by_name(const std::vector<T>& items, const std::vector<uint32_t>& index, std::string_view T::* name,
                      std::string_view wanted) {
    wanted = trim_query(wanted);
    const auto it = std::lower_bound(index.begin(), index.end(), wanted,
                                     [&](uint32_t i, std::string_view w) { return name_less(items[i].*name, w); });
    if (it == index.end() || !name_equal(items[*it].*name, wanted)) return nullptr;
    return &items[*it];
}

std::string_view unquote_ini(std::string_view v) {
    if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.back() == v.front())
        return v.substr(1, v.size() - 2);
    return v;
}

}  // namespace

struct Ini::Impl {
    struct Entry {
        std::string_view key;
        std::string_view value;  // getrimmt, Anführungszeichen entfernt
        int line = 0;            // 1-basiert, CR LF zählt einmal (line_of)
    };
    struct Section {
        std::string_view name;
        std::vector<Entry> entries;
        std::vector<uint32_t> by_key;  // index_by_name of entries
    };

    std::string text;
    std::vector<Section> sections;
    std::vector<uint32_t> by_name;  // index_by_name of sections

    const Section* find_section(std::string_view name) const {
        return find_by_name(sections, by_name, &Section::name, name);
    }

    const Entry* find_entry(std::string_view section, std::string_view key) const {
        const Section* s = find_section(section);
        return s ? find_by_name(s->entries, s->by_key, &Entry::key, key) : nullptr;
    }

    void parse() {
        const std::string_view all(text);
        Section* current = nullptr;
        size_t pos = 0;
        int line_no = 0;
        while (pos < all.size()) {
            size_t end = pos;
            while (end < all.size() && all[end] != '\r' && all[end] != '\n') ++end;
            const std::string_view line = trim_ini(all.substr(pos, end - pos));
            ++line_no;
            pos = end + 1;
            // CR LF ist ein Zeilenende; die leere Zeile dazwischen zählte für Schlüssel ohnehin nicht.
            if (end < all.size() && all[end] == '\r' && pos < all.size() && all[pos] == '\n') ++pos;
            if (line.empty() || line.front() == ';') continue;
            if (line.front() == '[') {
                std::string_view name = line.substr(1);
                if (const size_t close = name.find(']'); close != std::string_view::npos) name = name.substr(0, close);
                sections.push_back({trim_ini(name), {}, {}});
                current = &sections.back();
                continue;
            }
            const size_t eq = line.find('=');
            if (eq == std::string_view::npos || !current) continue;
            current->entries.push_back(
                {trim_ini(line.substr(0, eq)), unquote_ini(trim_ini(line.substr(eq + 1))), line_no});
        }
        by_name = index_by_name(sections, &Section::name);
        for (Section& s : sections) s.by_key = index_by_name(s.entries, &Entry::key);
    }
};

Ini::Ini() : impl_(std::make_unique<Impl>()) {}
Ini::~Ini() = default;
Ini::Ini(Ini&&) noexcept = default;
Ini& Ini::operator=(Ini&&) noexcept = default;

Ini Ini::parse(std::string_view text) {
    Ini ini;
    ini.impl_->text.assign(text.data(), text.size());
    ini.impl_->parse();
    return ini;
}

bool Ini::has_section(std::string_view section) const {
    return impl_ && impl_->find_section(section) != nullptr;
}

std::optional<std::string_view> Ini::get(std::string_view section, std::string_view key) const {
    if (!impl_) return std::nullopt;
    const Impl::Entry* e = impl_->find_entry(section, key);
    if (!e) return std::nullopt;
    return e->value;
}

int Ini::line_of(std::string_view section, std::string_view key) const {
    if (!impl_) return 0;
    const Impl::Entry* e = impl_->find_entry(section, key);
    return e ? e->line : 0;
}

std::string Ini::get_string(std::string_view section, std::string_view key, std::string_view def,
                            size_t max_len) const {
    std::string_view v;
    if (const auto found = get(section, key)) {
        v = *found;
    } else {
        // Vorgabe: Leerzeichen am Ende fallen weg (am Anfang nicht), keine Anführungszeichen-Regel.
        v = def;
        while (!v.empty() && v.back() == ' ') v.remove_suffix(1);
    }
    if (max_len == 0) return {};
    if (v.size() > max_len - 1) v = v.substr(0, max_len - 1);
    return std::string(v);
}

namespace {

// Wert einer Ziffer bis Basis 36 (Groß- und Kleinbuchstaben), sonst kInvalidDigit.
constexpr uint32_t kInvalidDigit = 0xffffffffu;

uint32_t digit_value(char c) {
    if (c >= '0' && c <= '9') return static_cast<uint32_t>(c - '0');
    if (c >= 'A' && c <= 'Z') return static_cast<uint32_t>(c - 'A' + 10);
    if (c >= 'a' && c <= 'z') return static_cast<uint32_t>(c - 'a' + 10);
    return kInvalidDigit;
}

// Basis aus dem Präfix 0x, 0o oder 0b ab i (nur klein); mit Präfix rückt i dahinter.
uint32_t int_base(const std::string& s, size_t& i) {
    if (i + 1 >= s.size() || s[i] != '0') return 10;
    uint32_t base = 10;
    if (s[i + 1] == 'x')
        base = 16;
    else if (s[i + 1] == 'o')
        base = 8;
    else if (s[i + 1] == 'b')
        base = 2;
    if (base != 10) i += 2;
    return base;
}

}  // namespace

int32_t Ini::get_int(std::string_view section, std::string_view key, int32_t def) const {
    // Wie GetPrivateProfileIntA: Text über einen Puffer von 256 Zeichen, leer -> def, sonst wie RtlCharToInteger mit
    // Basis 0: Bytes <= 0x20 überspringen, ein Vorzeichen, Präfix 0x/0o/0b (nur klein), Ziffern bis zur ersten
    // ungültigen, Überlauf mod 2^32. Nicht leer und keine Ziffer ergibt 0, nicht def.
    const std::string s = get_string(section, key, {}, 256);
    if (s.empty()) return def;
    size_t i = 0;
    while (i < s.size() && static_cast<unsigned char>(s[i]) <= 0x20) ++i;
    bool negative = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        negative = s[i] == '-';
        ++i;
    }
    const uint32_t base = int_base(s, i);
    uint32_t v = 0;
    for (; i < s.size(); ++i) {
        const uint32_t d = digit_value(s[i]);
        if (d >= base) break;  // auch ungültige Zeichen (kInvalidDigit)
        v = v * base + d;
    }
    return static_cast<int32_t>(negative ? 0u - v : v);
}

std::vector<std::string_view> Ini::sections() const {
    std::vector<std::string_view> out;
    if (!impl_) return out;
    out.reserve(impl_->sections.size());
    for (const auto& s : impl_->sections) out.push_back(s.name);
    return out;
}

std::vector<std::string_view> Ini::keys(std::string_view section) const {
    std::vector<std::string_view> out;
    if (!impl_) return out;
    if (const Impl::Section* s = impl_->find_section(section)) {
        out.reserve(s->entries.size());
        for (const auto& e : s->entries) out.push_back(e.key);
    }
    return out;
}

std::vector<std::string_view> Ini::values(std::string_view section) const {
    std::vector<std::string_view> out;
    if (!impl_) return out;
    if (const Impl::Section* s = impl_->find_section(section)) {
        out.reserve(s->entries.size());
        for (const auto& e : s->entries) out.push_back(e.value);
    }
    return out;
}

void Ini::for_each_line(std::string_view section, std::string_view prefix,
                        const std::function<bool(int, std::string_view)>& fn, int stop_after_missing) const {
    // ini_read_section 0x403820: Schlüssel prefix + n, Wert über einen Puffer von 1000 Zeichen.
    // stop_after_missing <= 0: Ende am ersten fehlenden Schlüssel (fn wird dafür nicht gerufen).
    // stop_after_missing > 0: ORIGINAL wie max != -1: jeder Wert mit 0 Zeichen (fehlend oder leer) zählt, der Zähler
    // wird nie zurückgesetzt (gesamt, nicht in Folge); erst wenn er stop_after_missing übersteigt, endet das Lesen,
    // vorher bekommt fn auch die leeren Werte.
    std::string key(prefix);
    const size_t base = key.size();
    int empty = 0;
    for (int n = 0;; ++n) {
        key.resize(base);
        key += std::to_string(n);
        const auto found = get(section, key);
        if (stop_after_missing <= 0 && !found) return;
        std::string_view v = found ? *found : std::string_view{};
        if (v.size() > 999) v = v.substr(0, 999);  // ORIGINAL: Puffer 1000 in 0x403820
        if (stop_after_missing > 0 && v.empty() && ++empty > stop_after_missing) return;
        if (!fn(n, v)) return;
    }
}

}  // namespace restta::data
