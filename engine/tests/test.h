// Kleiner Testrahmen ohne externes Paket.
//
//   TEST(name) { CHECK(a == b); CHECK_EQ(a, b); CHECK_NEAR(x, y, eps); REQUIRE(p); }
//   Tests mit Spieldateien: const std::string dir = test::data_dir(); if (dir.empty()) SKIP("RESTTA_DATA fehlt");
//
// CHECK zählt einen Fehler und läuft weiter, REQUIRE bricht den Test ab. Aufruf: restta_tests [Teil des Namens].
#pragma once

#include <cmath>
#include <sstream>
#include <string>

namespace test {

using Fn = void (*)();
struct Registrar {
    Registrar(const char* name, const char* file, Fn fn);
};

// Fehler melden (Datei, Zeile, Text); zählt für den laufenden Test.
void fail(const char* file, int line, const std::string& what);
struct Abort {};  // von REQUIRE geworfen
struct Skip {     // von SKIP geworfen
    std::string reason;
};

// Spielordner aus RESTTA_DATA (mit '/' am Ende) oder leer.
std::string data_dir();
// Folder of the repository (mit '/' am Ende), found upwards from the test program: __FILE__ is relative where the
// compile cache is on (cmake/ReCache.cmake).
std::string repo_dir();
// Frischer leerer Arbeitsordner für einen Test (unter dem Temp-Ordner des Systems), mit '/' am Ende.
std::string temp_dir(const char* name);

template <typename T>
std::string show(const T& v) {
    if constexpr (requires(std::ostream& o) { o << v; }) {
        std::ostringstream s;
        s << v;
        return s.str();
    } else {
        return "?";
    }
}

// Ort und Text eines Vergleichs, wie CHECK_EQ ihn übergibt.
struct Where {
    const char* expr;
    const char* file;
    int line;
};

template <typename A, typename B>
void check_eq(const A& a, const B& b, const Where& where) {
    if (!(a == b)) fail(where.file, where.line, std::string(where.expr) + ": " + show(a) + " != " + show(b));
}

}  // namespace test

// TEST braucht Makros: je Test ein eindeutiger Name aus __LINE__ und eine statische Anmeldung beim Laden.
#define TEST_CAT2(a, b) a##b
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): zweite Ebene, damit __LINE__ vor dem ## eingesetzt wird
#define TEST_CAT(a, b) TEST_CAT2(a, b)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): Name und Anmeldung je Test, als Funktion nicht möglich
#define TEST(name)                                                                                             \
    static void TEST_CAT(test_fn_, __LINE__)();                                                                \
    static const test::Registrar TEST_CAT(test_reg_, __LINE__)(name, __FILE__, &TEST_CAT(test_fn_, __LINE__)); \
    static void TEST_CAT(test_fn_, __LINE__)()

#define CHECK(expr) ((expr) ? (void)0 : test::fail(__FILE__, __LINE__, "CHECK(" #expr ")"))
#define REQUIRE(expr)                                             \
    do {                                                          \
        if (!(expr)) {                                            \
            test::fail(__FILE__, __LINE__, "REQUIRE(" #expr ")"); \
            throw test::Abort{};                                  \
        }                                                         \
    } while (0)
// Vergleich in einer Funktion: Parameter halten auch Temporäre (z.B. *optional) bis zum Ende des Aufrufs.
#define CHECK_EQ(a, b) test::check_eq((a), (b), test::Where{"CHECK_EQ(" #a ", " #b ")", __FILE__, __LINE__})
#define CHECK_NEAR(a, b, eps)                                                                                \
    do {                                                                                                     \
        const double test_a_ = (a), test_b_ = (b);                                                           \
        if (!(std::fabs(test_a_ - test_b_) <= (eps)))                                                        \
            test::fail(__FILE__, __LINE__,                                                                   \
                       "CHECK_NEAR(" #a ", " #b "): " + test::show(test_a_) + " != " + test::show(test_b_)); \
    } while (0)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): throw-Ausdruck, steht wie CHECK und REQUIRE als Anweisung im Test
#define SKIP(reason)   \
    throw test::Skip { \
        reason         \
    }
