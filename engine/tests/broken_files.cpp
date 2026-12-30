// Harness of the broken-file tests (broken_files.h).
#include "broken_files.h"

#include "test.h"

#include "core/binary.h"
#include "platform/platform.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <fstream>
#include <iterator>
#include <new>
#include <random>
#include <stdexcept>

namespace test::broken {
namespace {

// The largest single allocation one call may ask for. A reader keeps a few times the file (parsed records are bigger
// than stored ones, vectors grow by doubling), so this only trips when it believes a size written in the file.
constexpr size_t kCapFloor = size_t{1} << 20;
constexpr size_t kCapFactor = 64;

// The limit of the running call, 0: none. Per thread, so that only the reader under test is held to it.
size_t& cap_now() {
    thread_local size_t cap = 0;
    return cap;
}

struct AllocationCap {
    explicit AllocationCap(size_t bytes) { cap_now() = bytes; }
    ~AllocationCap() { cap_now() = 0; }
    AllocationCap(const AllocationCap&) = delete;
    AllocationCap& operator=(const AllocationCap&) = delete;
    AllocationCap(AllocationCap&&) = delete;
    AllocationCap& operator=(AllocationCap&&) = delete;
};

using Rng = std::mt19937;  // the same sequence with every compiler

size_t below(Rng& rng, size_t limit) {
    return limit == 0 ? 0 : rng() % limit;
}

constexpr std::array<uint32_t, 11> kNasty = {0,      1,       2,          0x7f,       0xff,      0x7fff,
                                             0xffff, 0x10000, 0x7fffffff, 0x80000000, 0xffffffff};
constexpr std::array<std::string_view, 12> kNastyText = {
    "-1",    "0",   "2147483647", "-2147483648", "4294967295", "99999999999999999999",
    "1e999", "nan", "\"",         "[",           "=",          "\r\n"};

int rounds(int normal) {
    const char* text = std::getenv("RESTTA_TEST_BROKEN_ROUNDS");
    return text ? normal * std::atoi(text) : normal;
}

// Overwrites a value of 1, 2 or 4 bytes with one that is likely to hurt: a limit, a random one or a neighbour.
void change_value(Bytes& bytes, Rng& rng) {
    if (bytes.empty()) return;
    static constexpr std::array<size_t, 3> kWidths = {1, 2, 4};
    const size_t at = below(rng, bytes.size());
    const size_t width = std::min(kWidths[below(rng, kWidths.size())], bytes.size() - at);
    uint32_t value = 0;
    std::memcpy(&value, bytes.data() + at, width);
    switch (below(rng, 3)) {
        case 0:
            value = kNasty[below(rng, kNasty.size())];
            break;
        case 1:
            value = static_cast<uint32_t>(rng());
            break;
        default:
            value += static_cast<uint32_t>(below(rng, 9)) - 4u;
            break;
    }
    std::memcpy(bytes.data() + at, &value, width);
}

bool is_digit(uint8_t c) {
    return c >= '0' && c <= '9';
}

// A change a text file can have: a number replaced by a hurting one, a piece inserted, cut out or repeated.
void change_text(Bytes& bytes, const Format& format, Rng& rng) {
    const size_t at = below(rng, bytes.size() + 1);
    const auto pos = bytes.begin() + static_cast<std::ptrdiff_t>(at);
    const size_t length = below(rng, 64) + 1;
    const size_t end_at = std::min(bytes.size(), at + length);
    const auto end = bytes.begin() + static_cast<std::ptrdiff_t>(end_at);
    const std::string_view insert = below(rng, 2) == 0 || format.words.empty()
                                        ? kNastyText[below(rng, kNastyText.size())]
                                        : format.words[below(rng, format.words.size())];
    switch (below(rng, 4)) {
        case 0: {
            const auto first = std::find_if(pos, bytes.end(), is_digit);
            const auto last = std::find_if_not(first, bytes.end(), is_digit);
            const auto rest = bytes.erase(first, last);
            bytes.insert(rest, insert.begin(), insert.end());
            break;
        }
        case 1:
            bytes.insert(pos, insert.begin(), insert.end());
            break;
        case 2:
            bytes.erase(pos, end);
            break;
        default: {
            const Bytes piece(pos, end);
            bytes.insert(bytes.begin() + static_cast<std::ptrdiff_t>(below(rng, bytes.size() + 1)), piece.begin(),
                         piece.end());
            break;
        }
    }
}

Bytes damaged(const Bytes& original, const Format& format, Rng& rng) {
    Bytes bytes = original;
    for (size_t n = below(rng, 4) + 1; n > 0; --n) {
        if (!format.words.empty() && below(rng, 2) == 0)
            change_text(bytes, format, rng);
        else
            change_value(bytes, rng);
    }
    if (below(rng, 8) == 0) bytes.resize(below(rng, bytes.size() + 1));
    if (format.mend && below(rng, 4) != 0) format.mend(bytes);
    return bytes;
}

std::string hex(const Bytes& bytes) {
    constexpr size_t kShown = 256;
    if (bytes.size() > kShown) return {};
    std::string out = ": ";
    char two[3];
    for (const uint8_t b : bytes) {
        std::snprintf(two, sizeof two, "%02x", b);
        out += two;
    }
    return out;
}

// Calls readers and reports what is neither a value nor an error with a message, the first few times.
class Judge {
public:
    void read(const Format& format, const Bytes& bytes, const std::string& what) {
        std::string problem;
        try {
            const AllocationCap cap(kCapFloor + bytes.size() * kCapFactor);
            const Answer a = format.read(bytes);
            if (a && a->empty()) problem = "an error without a message";
        } catch (const std::bad_alloc&) {
            problem = "asks for memory the file cannot justify";
        } catch (const std::length_error&) {
            problem = "asks for memory the file cannot justify";
        } catch (const std::exception& e) {
            problem = std::string("throws: ") + e.what();
        }
        if (!problem.empty())
            report(what + " (" + std::to_string(bytes.size()) + " bytes" + hex(bytes) + ") " + problem);
    }

    void report(const std::string& text) {
        constexpr int kReports = 5;
        if (++failures_ <= kReports) test::fail(__FILE__, __LINE__, text);
    }

    bool given_up() const { return failures_ > 0; }

private:
    int failures_ = 0;
};

Bytes noise(Rng& rng, size_t size, const Format& format) {
    Bytes bytes;
    bytes.reserve(size + 64);
    const size_t kind = below(rng, format.words.empty() ? 2 : 3);
    while (bytes.size() < size) {
        if (kind == 0) {
            bytes.push_back(static_cast<uint8_t>(rng()));
        } else if (kind == 1) {
            // Small numbers, so that counts pass and offsets sometimes fit.
            const uint32_t value =
                below(rng, 4) == 0 ? kNasty[below(rng, kNasty.size())] : static_cast<uint32_t>(below(rng, 200));
            bytes.resize(bytes.size() + 4);
            restta::store_le32(bytes.data() + bytes.size() - 4, value);
        } else {
            const std::string_view word = below(rng, 8) == 0 ? kNastyText[below(rng, kNastyText.size())]
                                                             : format.words[below(rng, format.words.size())];
            bytes.insert(bytes.end(), word.begin(), word.end());
            if (below(rng, 3) == 0) bytes.push_back('\n');
        }
    }
    bytes.resize(size);
    return bytes;
}

bool ends_like(std::string_view path, std::string_view suffix) {
    if (path.size() < suffix.size()) return false;
    const std::string_view tail = path.substr(path.size() - suffix.size());
    return std::equal(tail.begin(), tail.end(), suffix.begin(), [](char a, char b) {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        return lower(a) == lower(b);
    });
}

void find_files(const std::string& dir, std::initializer_list<std::string_view> suffixes,
                std::vector<std::string>& out) {
    std::vector<restta::platform::DirEntry> entries;
    if (!restta::platform::list_dir(dir, entries)) return;
    for (const auto& e : entries) {
        const std::string path = dir + e.name;
        if (e.is_dir)
            find_files(path + "/", suffixes, out);
        else if (std::any_of(suffixes.begin(), suffixes.end(), [&](auto s) { return ends_like(path, s); }))
            out.push_back(path);
    }
}

Bytes read_all(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

}  // namespace

void mend_size_word(Bytes& bytes) {
    if (bytes.size() >= 4) restta::store_le32(bytes.data(), static_cast<uint32_t>(bytes.size()));
}

Bytes bytes_of(std::string_view text) {
    return {text.begin(), text.end()};
}

std::string_view text_of(std::span<const uint8_t> bytes) {
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

void made_up(const Format& format) {
    Judge judge;
    Rng rng(0x5ba7u);
    for (int round = 0; round < rounds(600) && !judge.given_up(); ++round) {
        Bytes bytes = noise(rng, below(rng, 1024), format);
        if (format.mend && round % 2 == 0) format.mend(bytes);
        judge.read(format, bytes, "made-up round " + std::to_string(round));
    }
}

void cut_and_damaged(const Format& format, const Bytes& valid) {
    const Answer whole = format.read(valid);
    if (whole) {
        test::fail(__FILE__, __LINE__, "the valid input is refused: " + *whole);
        return;
    }
    Judge judge;
    for (size_t length = 0; length < valid.size() && !judge.given_up(); ++length) {
        Bytes cut(valid.begin(), valid.begin() + static_cast<std::ptrdiff_t>(length));
        judge.read(format, cut, "cut at " + std::to_string(length));
        if (!format.mend) continue;
        format.mend(cut);
        judge.read(format, cut, "cut at " + std::to_string(length) + ", mended");
    }
    Rng rng(0x17e5u);
    for (int round = 0; round < rounds(1500) && !judge.given_up(); ++round)
        judge.read(format, damaged(valid, format, rng), "damaged round " + std::to_string(round));
}

void game_files(const Format& format, std::initializer_list<std::string_view> suffixes, size_t sample) {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    std::vector<std::string> paths;
    find_files(dir, suffixes, paths);
    std::sort(paths.begin(), paths.end());
    if (paths.empty()) SKIP("keine passende Datei in RESTTA_DATA");
    for (const std::string& path : paths) {
        const Bytes bytes = read_all(path);
        if (const Answer a = format.read(bytes)) test::fail(__FILE__, __LINE__, path + " is refused: " + *a);
    }
    const size_t count = std::min(sample, paths.size());
    Judge judge;
    Rng rng(0x9e31u);
    for (size_t i = 0; i < count && !judge.given_up(); ++i) {
        const std::string& path = paths[i * paths.size() / count];
        const Bytes original = read_all(path);
        for (int round = 0; round < rounds(40) && !judge.given_up(); ++round)
            judge.read(format, damaged(original, format, rng), path + " round " + std::to_string(round));
    }
}

}  // namespace test::broken

// The test program's own operator new, so that one call of a reader has a limit (AllocationCap). Under
// AddressSanitizer its max_allocation_size_mb is the limit (CI job sanitizers), and it brings its own operators.
#if !defined(__SANITIZE_ADDRESS__)
// The analyzer does not see that these operators belong together and reports a use after free (Windows lint).
// NOLINTBEGIN(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory,misc-new-delete-overloads,clang-analyzer-cplusplus.NewDelete)
void* operator new(std::size_t size) {
    const std::size_t cap = test::broken::cap_now();
    if (cap != 0 && size > cap) throw std::bad_alloc();
    if (void* p = std::malloc(size == 0 ? 1 : size)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, std::size_t /*size*/) noexcept {
    std::free(p);
}
// NOLINTEND(cppcoreguidelines-no-malloc,cppcoreguidelines-owning-memory,misc-new-delete-overloads,clang-analyzer-cplusplus.NewDelete)
#endif
