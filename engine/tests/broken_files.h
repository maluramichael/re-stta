// Broken files: a reader answers a damaged file with a value or with a Result error that says why, never with a crash,
// a read out of bounds, an exception or a huge allocation. The damage comes from fixed seeds, so a failure repeats;
// RESTTA_TEST_BROKEN_ROUNDS multiplies how often each input is damaged. The sanitizers find most (CI job sanitizers,
// tools/check.sh). Pattern: re-nfsu tests/test_broken_files.cpp.
#pragma once

#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace test::broken {

using Bytes = std::vector<uint8_t>;

// The error of a failed call, nullopt for a value.
using Answer = std::optional<std::string>;

template <typename T>
Answer answer(const restta::Result<T>& r) {
    return r ? Answer{} : Answer{r.error()};
}

// One reader. read also uses what it read, so that a value a consumer cannot take shows up. mend makes the damaged
// bytes of a format that checks itself (length word, checksum) pass its head again; words are pieces of a text
// format for the made-up blocks.
struct Format {
    std::function<Answer(std::span<const uint8_t>)> read;
    void (*mend)(Bytes&) = nullptr;
    std::vector<std::string_view> words;
};

// The length word of the formats with one (data/blob.h) says the size of the file.
void mend_size_word(Bytes& bytes);

Bytes bytes_of(std::string_view text);
std::string_view text_of(std::span<const uint8_t> bytes);

// (a) Blocks made up from a fixed seed: noise, small numbers and the words of the format.
void made_up(const Format& format);

// (b) valid must be read without error; then it is cut at every length, and damaged at places of a fixed seed.
void cut_and_damaged(const Format& format, const Bytes& valid);

// (c) The files of the game data (RESTTA_DATA, skipped without) whose name ends like one of suffixes, in the order of
// their paths: all must be read without error, sample of them (spread over the list) are damaged.
void game_files(const Format& format, std::initializer_list<std::string_view> suffixes, size_t sample);

}  // namespace test::broken
